#include "AbScreenWidget.h"
#include "AbConvert.h"
#include "AbData.h"
#include "AbHost.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "TextureResource.h"

static TAutoConsoleVariable<bool> CVarUiSrgb(TEXT("ab.UiSrgb"), true, TEXT("Send interface colours as sRGB bytes. Turn off if panels look too dark or washed out."));

static FColor Bytes(const ab::Ink& C, bool bSrgb)
{
	const auto B = [](float V) { return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(V, 0.f, 1.f) * 255.f)); };
	const FColor Raw(B(C.r), B(C.g), B(C.b), B(C.a));
	return bSrgb ? Raw : FLinearColor(Raw).ToFColor(false);
}

float FAbRuler::Width(std::string_view S, float Size, ab::Face F) const
{
	if (!Owner || !FSlateApplication::IsInitialized()) { return static_cast<float>(S.size()) * Size * 0.5f; }
	// Measured large and scaled down, so rounding never shifts the layout between resolutions.
	constexpr float Fine = 4.f;
	const TSharedRef<FSlateFontMeasure> Tape = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	return static_cast<float>(Tape->Measure(AbTo::Str(S), Owner->Font(F, Size), Fine).X) / Fine;
}

void UAbScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	static const TCHAR* Files[3] = {TEXT("AlegreyaSans-Regular.ttf"), TEXT("AlegreyaSans-Bold.ttf"), TEXT("Marcellus-Regular.ttf")};
	for (int32 I = 0; I < 3; ++I)
	{
		const FString Path = FPaths::ProjectContentDir() / TEXT("Afterbell/Fonts") / Files[I];
		if (!FPaths::FileExists(Path)) { UE_LOG(LogAfterbell, Error, TEXT("Missing font %s"), *Path); }
		Fonts[I] = MakeShared<FStandaloneCompositeFont>(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	}
	White = UTexture2D::CreateTransient(4, 4, PF_B8G8R8A8, TEXT("AbWhite"));
	if (White)
	{
		FTexture2DMipMap& Mip = White->GetPlatformData()->Mips[0];
		void* Data = Mip.BulkData.Lock(LOCK_READ_WRITE);
		FMemory::Memset(Data, 0xFF, 4 * 4 * 4);
		Mip.BulkData.Unlock();
		White->UpdateResource();
		WhiteBrush.SetResourceObject(White);
		WhiteBrush.ImageSize = FVector2D(4.0, 4.0);
	}
	if (const UAbHost* Host = UAbHost::Get(this)) { if (Host->Catalogue() && Host->Catalogue()->MapPicture) { MapBrush.SetResourceObject(Host->Catalogue()->MapPicture); MapBrush.ImageSize = FVector2D(1024.0, 1024.0); } }
}
void UAbScreenWidget::NativeConstruct() { Super::NativeConstruct(); Ruler.Owner = this; if (UAbHost* Host = UAbHost::Get(this)) { Host->Ruler = &Ruler; } }
void UAbScreenWidget::NativeDestruct() { if (UAbHost* Host = UAbHost::Get(this)) { if (Host->Ruler == &Ruler) { Host->Ruler = nullptr; } } Super::NativeDestruct(); }

FSlateFontInfo UAbScreenWidget::Font(ab::Face Face, float Size) const
{
	// Slate font sizes are points at 96 dots per inch, page units are pixels.
	return FSlateFontInfo(Fonts[static_cast<int32>(Face)], FMath::Max(Size * 0.75f, 1.f));
}

int32 UAbScreenWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	const UAbHost* Host = UAbHost::Get(this);
	if (!Host || !FSlateApplication::IsInitialized()) { return LayerId; }
	const FVector2f Page = FVector2f(AllottedGeometry.GetLocalSize());
	const float K = Page.Y / 1080.f;
	if (K <= 0.f) { return LayerId; }
	if (!Host->Ready())
	{
		FSlateDrawElement::MakeText(OutDrawElements, ++LayerId, AllottedGeometry.ToPaintGeometry(FVector2f(1800.f, 60.f), FSlateLayoutTransform(K, FVector2f(80.f, 500.f) * K)), Host->Problem(), Font(ab::Face::Body, 32.f));
		return LayerId;
	}
	FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer();
	const FSlateResourceHandle Blank = Renderer->GetResourceHandle(WhiteBrush);
	const FSlateRenderTransform& Turn = AllottedGeometry.GetAccumulatedRenderTransform();
	const bool bSrgb = CVarUiSrgb.GetValueOnAnyThread();
	const auto Corner = [&Turn, K](float X, float Y, float U, float V, const FColor& Ink)
	{
		FSlateVertex Out;
		FMemory::Memzero(Out);
		Out.Position = FVector2f(Turn.TransformPoint(FVector2f(X * K, Y * K)));
		Out.TexCoords[0] = U; Out.TexCoords[1] = V; Out.TexCoords[2] = 1.f; Out.TexCoords[3] = 1.f;
		Out.MaterialTexCoords = FVector2f(U, V);
		Out.Color = Ink;
		Out.SecondaryColor = FColor::White;
		return Out;
	};
	for (const ab::Canvas::Cmd& C : Host->Core().Screens.canvas.cmds)
	{
		++LayerId;
		switch (C.kind)
		{
		case ab::Canvas::Kind::Mesh:
		{
			if (C.i.empty()) { break; }
			TArray<FSlateVertex> Points;
			TArray<SlateIndex> Faces;
			Points.Reserve(static_cast<int32>(C.v.size())); Faces.Reserve(static_cast<int32>(C.i.size()));
			for (const ab::UiVertex& V : C.v) { Points.Add(Corner(V.x, V.y, 0.5f, 0.5f, Bytes(V.c, bSrgb))); }
			for (const uint32_t I : C.i) { Faces.Add(static_cast<SlateIndex>(I)); }
			FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, Blank, Points, Faces, nullptr, 0, 0);
			break;
		}
		case ab::Canvas::Kind::Map:
		{
			if (!MapBrush.GetResourceObject()) { break; }
			const FColor Ink = Bytes(C.ink, bSrgb);
			const TArray<FSlateVertex> Points = {Corner(C.x, C.y, C.u0, C.v0, Ink), Corner(C.x + C.w, C.y, C.u1, C.v0, Ink), Corner(C.x + C.w, C.y + C.h, C.u1, C.v1, Ink), Corner(C.x, C.y + C.h, C.u0, C.v1, Ink)};
			const TArray<SlateIndex> Faces = {0, 1, 2, 0, 2, 3};
			FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, Renderer->GetResourceHandle(MapBrush), Points, Faces, nullptr, 0, 0);
			break;
		}
		case ab::Canvas::Kind::Text:
		{
			const float X = C.x - (C.align == ab::Align::Centre ? C.w * 0.5f : C.align == ab::Align::Right ? C.w : 0.f);
			// Slate wants linear colour here, unlike the raw vertices above.
			const FLinearColor Ink = FLinearColor::FromSRGBColor(Bytes(C.ink, true));
			FSlateDrawElement::MakeText(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(FVector2f(C.w + 4.f, C.size * 1.4f), FSlateLayoutTransform(K, FVector2f(X * K, C.y * K))), AbTo::Str(C.text), Font(C.face, C.size), ESlateDrawEffect::None, Ink);
			break;
		}
		}
	}
	return LayerId;
}
