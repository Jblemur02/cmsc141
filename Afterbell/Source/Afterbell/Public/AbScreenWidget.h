#pragma once
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "ab/Canvas.h"
#include "AbScreenWidget.generated.h"

struct FStandaloneCompositeFont;

/** Measures text with the same fonts and shaping that draw it. */
class FAbRuler final : public ab::Canvas::Ruler
{
public:
	const class UAbScreenWidget* Owner = nullptr;
	virtual float Width(std::string_view S, float Size, ab::Face F) const override;
};

/**
 * Paints the whole interface. The rules lay everything out as meshes, text and one map picture on a page 1080 units tall,
 * so this widget only turns those commands into Slate elements. The skill map lists only the nodes in view.
 */
UCLASS()
class AFTERBELL_API UAbScreenWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	/** `Size` is in page units, the height of the text box in pixels at 1080p. */
	FSlateFontInfo Font(ab::Face Face, float Size) const;

private:
	UPROPERTY() TObjectPtr<class UTexture2D> White;
	FSlateBrush WhiteBrush, MapBrush;
	TSharedPtr<FStandaloneCompositeFont> Fonts[3];
	FAbRuler Ruler;
};
