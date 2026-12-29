#include "AbStage.h"
#include "AbConvert.h"
#include "AbData.h"
#include "AbHero.h"
#include "AbHost.h"
#include "AbTile.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

UAbLateTick::UAbLateTick() { PrimaryComponentTick.bCanEverTick = true; PrimaryComponentTick.TickGroup = TG_PostUpdateWork; }
void UAbLateTick::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (AAbStage* Stage = Cast<AAbStage>(GetOwner())) { Stage->Late(DeltaTime); }
}

AAbStage::AAbStage()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-13.f, 130.f, 0.f));
	Sun->Intensity = 7.f;
	Sun->bAtmosphereSunLight = true;
	Air = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Air"));
	Air->SetupAttachment(RootComponent);
	Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("Sky"));
	Sky->SetupAttachment(RootComponent);
	Sky->SetMobility(EComponentMobility::Movable);
	Sky->bRealTimeCapture = true;
	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(RootComponent);
	Fog->FogHeightFalloff = 0.06f;
	Clouds = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("Clouds"));
	Clouds->SetupAttachment(RootComponent);
	Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Grade"));
	Grade->SetupAttachment(RootComponent);
	Grade->bUnbound = true;
	FPostProcessSettings& P = Grade->Settings;
	P.bOverride_AutoExposureMinBrightness = true; P.AutoExposureMinBrightness = 0.5f;
	P.bOverride_AutoExposureMaxBrightness = true; P.AutoExposureMaxBrightness = 4.f;
	P.bOverride_BloomIntensity = true; P.BloomIntensity = 0.55f;
	P.bOverride_VignetteIntensity = true; P.VignetteIntensity = 0.25f;

	FarLand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FarLand"));
	FarLand->SetupAttachment(RootComponent);
	FarLand->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	FarLand->SetCastShadow(false);
	Scarves = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Scarves"));
	Scarves->SetupAttachment(RootComponent);
	Scarves->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprites = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Sprites"));
	Sprites->SetupAttachment(RootComponent);
	Sprites->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprites->SetCastShadow(false);
	CreateDefaultSubobject<UAbLateTick>(TEXT("LateTick"));
#if WITH_EDITORONLY_DATA
	bIsSpatiallyLoaded = false;        // always present, whatever is streamed
#endif
}

void AAbStage::BeginPlay()
{
	Super::BeginPlay();
	SetActorTransform(FTransform::Identity);       // figures and effects are placed in world space
	Host = UAbHost::Get(this);
	if (!Host) { return; }
	Host->Enter(GetWorld());
	Book = Host->Catalogue();
	if (!Book) { return; }
	if (Book->FarLand) { FarLand->SetStaticMesh(Book->FarLand); }
	Falloff = NewObject<USoundAttenuation>(this);
	Falloff->Attenuation.bAttenuate = true;
	Falloff->Attenuation.bSpatialize = true;
	Falloff->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	Falloff->Attenuation.AttenuationShapeExtents = FVector(500.0, 0.0, 0.0);
	Falloff->Attenuation.FalloffDistance = Book->Presentation ? Book->Presentation->HearingRange : 4500.f;
	for (int32 I = 0; I < 6; ++I)
	{
		UAudioComponent* Voice = NewObject<UAudioComponent>(this);
		Voice->bAutoActivate = false; Voice->bAllowSpatialization = false; Voice->bIsUISound = true;
		Voice->SetupAttachment(RootComponent);
		Voice->RegisterComponent();
		Voices.Add(Voice);
	}
	Ambience.Voice = &Voices[0]; Music.Voice = &Voices[2]; Rush.Voice = &Voices[4];
}

// ---- Shapes ----

UStaticMeshComponent* AAbStage::Take(UStaticMesh* Mesh, uint8 Veil, bool bShadow)
{
	UStaticMeshComponent* C = Spare.Num() > 0 ? Spare.Pop() : nullptr;
	if (!C)
	{
		C = NewObject<UStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(RootComponent);
		C->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		C->SetCanEverAffectNavigation(false);
		C->RegisterComponent();
		Pool.Add(C);
	}
	C->EmptyOverrideMaterials();
	C->SetStaticMesh(Mesh);
	if (Veil > 0 && Book->VeilMaterials.IsValidIndex(Veil - 1)) { for (int32 I = 0; I < C->GetNumMaterials(); ++I) { C->SetMaterial(I, Book->VeilMaterials[Veil - 1]); } }
	C->SetCustomPrimitiveDataFloat(0, 1.f);
	C->SetCastShadow(bShadow);
	C->SetVisibility(true);
	return C;
}
void AAbStage::Give(UStaticMeshComponent* Shape) { if (Shape) { Shape->SetVisibility(false); Spare.Add(Shape); } }

void AAbStage::Dolls()
{
	const ab::Cast& Troupe = Host->Core().Troupe;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const AAbHero* Hero = PC ? Cast<AAbHero>(PC->GetPawn()) : nullptr;
	const bool bOwnHero = Hero && Hero->HasOwnMesh();
	const auto Mesh = [](const TArray<TObjectPtr<UStaticMesh>>& From, int32 I) { return From.IsValidIndex(I) ? From[I].Get() : nullptr; };
	constexpr int32 Slots = ab::kJoints + 3;
	for (FDoll& D : Cast_) { D.bSeen = false; }
	for (const std::unique_ptr<ab::Body>& Ptr : Troupe.bodies)
	{
		const ab::Body& B = *Ptr;
		if (B.key == ab::Cast::kHeroKey && bOwnHero) { continue; }
		FDoll* D = Cast_.FindByPredicate([&B](const FDoll& Each) { return Each.Key == B.key; });
		if (!D) { D = &Cast_.AddDefaulted_GetRef(); D->Key = B.key; D->Parts.Init(nullptr, Slots); D->Falls = B.anim.footfalls; }
		D->bSeen = true;
		const int32 Look = static_cast<int32>(B.look), Main = static_cast<int32>(B.main), Off = static_cast<int32>(B.off);
		const uint8 Veil = static_cast<uint8>(B.veil);
		const ab::FigureDef& Def = ab::GetFigure(B.look);
		const bool bHalo = B.halo || Def.halo;
		if (D->Look != Look || D->Veil != Veil || D->bShadow != B.shadow || D->Main != Main || D->Off != Off || D->bHalo != bHalo)
		{
			for (UStaticMeshComponent*& C : D->Parts) { Give(C); C = nullptr; }
			const auto Put = [&](int32 Slot, UStaticMesh* M) { if (M) { D->Parts[Slot] = Take(M, Veil, B.shadow); } };
			for (int32 J = 0; J < ab::kJoints; ++J) { Put(J, Mesh(Book->Joints, Look * ab::kJoints + J)); }
			Put(ab::kJoints, Mesh(Book->Gear, Main));
			Put(ab::kJoints + 1, Mesh(Book->Gear, Off));
			if (bHalo) { Put(ab::kJoints + 2, Mesh(Book->Gear, static_cast<int32>(ab::Gear::Halo))); }
			D->Look = Look; D->Veil = Veil; D->bShadow = B.shadow; D->Main = Main; D->Off = Off; D->bHalo = bHalo; D->Fade = -1.f;
		}
		static constexpr ab::Joint Hands[3] = {ab::Joint::Grip, ab::Joint::GripL, ab::Joint::Back};
		for (int32 I = 0; I < Slots; ++I)
		{
			UStaticMeshComponent* C = D->Parts[I];
			if (!C) { continue; }
			const ab::Frame3 F = B.anim.World(I < ab::kJoints ? static_cast<ab::Joint>(I) : Hands[I - ab::kJoints]);
			C->SetWorldTransform(FTransform(AbTo::Quat(F.m), AbTo::Vec(F.pos), FVector(Def.scale)));
			if (!FMath::IsNearlyEqual(D->Fade, B.fade, 0.004f)) { C->SetCustomPrimitiveDataFloat(0, B.fade); }
		}
		D->Fade = B.fade;
		if (B.anim.footfalls != D->Falls)
		{
			D->Falls = B.anim.footfalls;
			const ab::Game& G = Host->Core().Game;
			if (B.key == ab::Cast::kHeroKey)
			{
				const ab::Stride& S = G.stride;
				Play(ab::Footfall(ab::World::RegionAt(S.pos), S.floorTags, ab::Len2D(S.vel), G.WaterLevel(S.pos) > S.pos.z), AbTo::Vec(S.pos));
			}
			else if (ab::Dist2D(B.pose.pos, G.stride.pos) < 1800.f)
			{
				ab::Heard H = ab::Footfall(ab::World::RegionAt(B.pose.pos), 0u, ab::Len2D(B.pose.vel), false);
				H.volume *= 0.5f;
				Play(H, AbTo::Vec(B.pose.pos));
			}
		}
	}
	for (int32 I = Cast_.Num() - 1; I >= 0; --I)
	{
		if (Cast_[I].bSeen) { continue; }
		for (UStaticMeshComponent* C : Cast_[I].Parts) { Give(C); }
		Cast_.RemoveAtSwap(I);
	}
}

void AAbStage::Props()
{
	for (FProp& P : Loose) { P.bSeen = false; }
	for (const ab::Model& M : Host->Core().Troupe.models)
	{
		FProp* P = Loose.FindByPredicate([&M](const FProp& Each) { return Each.Key == M.key && Each.bGear == M.gear; });
		if (!P) { P = &Loose.AddDefaulted_GetRef(); P->Key = M.key; P->bGear = M.gear; }
		P->bSeen = true;
		if (!P->Shape || P->Mesh != M.mesh || P->Veil != static_cast<uint8>(M.veil))
		{
			Give(P->Shape);
			P->Mesh = M.mesh; P->Veil = static_cast<uint8>(M.veil);
			const TArray<TObjectPtr<UStaticMesh>>& From = M.gear ? Book->Gear : Book->Pieces;
			UStaticMesh* Mesh = From.IsValidIndex(M.mesh) ? From[M.mesh].Get() : nullptr;
			P->Shape = Mesh ? Take(Mesh, P->Veil, true) : nullptr;
		}
		if (P->Shape) { P->Shape->SetWorldTransform(FTransform(AbTo::Rot(M.rot), AbTo::Vec(M.pos), AbTo::Vec(M.scale))); }
	}
	for (int32 I = Loose.Num() - 1; I >= 0; --I) { if (!Loose[I].bSeen) { Give(Loose[I].Shape); Loose.RemoveAtSwap(I); } }
}

void AAbStage::Cloth()
{
	ab::MeshPart Part;
	for (const std::unique_ptr<ab::Body>& B : Host->Core().Troupe.bodies)
	{
		if (!ab::GetFigure(B->look).scarf || B->veil != ab::Veil::None) { continue; }
		for (const ab::Ribbon& R : B->anim.scarf) { ab::Cast::Cloth(R, Part); }
	}
	TArray<FVector> Points, Normals;
	TArray<FVector2D> UV;
	const int32 N = static_cast<int32>(Part.pos.size());
	Points.Reserve(N); Normals.Reserve(N); UV.Reserve(N);
	for (int32 I = 0; I < N; ++I)
	{
		const size_t K = static_cast<size_t>(I);
		Points.Add(AbTo::Vec(Part.pos[K])); Normals.Add(AbTo::Vec(Part.nrm[K])); UV.Add(FVector2D(Part.uv[K].x, Part.uv[K].y));
	}
	static const TArray<FVector2D> NoUV;
	static const TArray<FLinearColor> NoColour;
	static const TArray<FProcMeshTangent> NoTangent;
	if (N != ScarfPoints)
	{
		TArray<int32> Faces;
		for (const uint32_t I : Part.idx) { Faces.Add(static_cast<int32>(I)); }
		ScarfPoints = N;
		if (N == 0) { Scarves->ClearAllMeshSections(); return; }
		Scarves->CreateMeshSection_LinearColor(0, Points, Faces, Normals, UV, NoUV, NoUV, NoUV, NoColour, NoTangent, false);
		const int32 Teal = static_cast<int32>(ab::Mat::ClothTeal);
		if (Book->KitMaterials.IsValidIndex(Teal)) { Scarves->SetMaterial(0, Book->KitMaterials[Teal]); }
	}
	else if (N > 0) { Scarves->UpdateMeshSection_LinearColor(0, Points, Normals, UV, NoUV, NoUV, NoUV, NoColour, NoTangent); }
}

// ---- Frame ----

void AAbStage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Host || !Host->Ready() || !Book) { return; }
	FAbCore& C = Host->Core();
	if (!Host->Holding() && C.Game.phase != ab::Phase::Title)
	{
		const float Step = FMath::Min(DeltaSeconds, 0.05f);
		C.Troupe.Tick(Step, C.Game);
		C.Fx.Tick(Step, C.Game, C.Troupe);
		Cues();
	}
	Dolls();
	Props();
	Cloth();
	Mood(DeltaSeconds);
	Loops(DeltaSeconds);
	Fallback();
}

void AAbStage::Late(float DeltaSeconds)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!Host || !PC || !PC->PlayerCameraManager) { return; }
	if (Host->Ready() && Book)
	{
		FAbCore& C = Host->Core();
		const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
		const FRotationMatrix View(PC->PlayerCameraManager->GetCameraRotation());
		C.Fx.Build(AbFrom::Vec(Eye), AbFrom::Vec(View.GetUnitAxis(EAxis::Y)), AbFrom::Vec(View.GetUnitAxis(EAxis::Z)), C.Game);
		for (int32 Sheet = 0; Sheet < 3; ++Sheet)
		{
			// Every sheet keeps a fixed number of quads. Unused ones collapse to a point, which avoids rebuilding buffers.
			const std::vector<ab::FxVertex>& Q = C.Fx.quads[Sheet];
			const int32 Total = static_cast<int32>(ab::Effects::kQuads[Sheet]) * 4, Used = FMath::Min(static_cast<int32>(Q.size()), Total);
			TArray<FVector> Points;
			TArray<FVector2D> UV, Power;
			TArray<FLinearColor> Colours;
			Points.SetNumUninitialized(Total); UV.SetNumZeroed(Total); Power.SetNumZeroed(Total); Colours.SetNumZeroed(Total);
			for (int32 I = 0; I < Used; ++I)
			{
				const ab::FxVertex& V = Q[static_cast<size_t>(I)];
				// Vertex colours hold 0..1, so brightness beyond that travels in the second UV set.
				const float Top = FMath::Max(FMath::Max3(V.c.r, V.c.g, V.c.b), 1.f);
				Points[I] = AbTo::Vec(V.p); UV[I] = FVector2D(V.uv.x, V.uv.y); Power[I] = FVector2D(Top, 0.0);
				Colours[I] = FLinearColor(V.c.r / Top, V.c.g / Top, V.c.b / Top, FMath::Clamp(V.c.a, 0.f, 1.f));
			}
			for (int32 I = Used; I < Total; ++I) { Points[I] = Eye; }
			static const TArray<FVector2D> NoUV;
			static const TArray<FVector> NoNormal;
			static const TArray<FProcMeshTangent> NoTangent;
			if (!bSpritesReady)
			{
				TArray<int32> Faces;
				Faces.Reserve(Total / 4 * 6);
				for (int32 I = 0; I < Total; I += 4) { Faces.Append({I, I + 1, I + 2, I, I + 2, I + 3}); }
				Sprites->CreateMeshSection_LinearColor(Sheet, Points, Faces, NoNormal, UV, Power, NoUV, NoUV, Colours, NoTangent, false, false);
				if (Book->EffectMaterials.IsValidIndex(Sheet)) { Sprites->SetMaterial(Sheet, Book->EffectMaterials[Sheet]); }
			}
			else { Sprites->UpdateMeshSection_LinearColor(Sheet, Points, NoNormal, UV, Power, NoUV, NoUV, Colours, NoTangent, false); }
		}
		bSpritesReady = true;
	}
	Host->Finish(DeltaSeconds, AAbCameraManager::Aspect(PC));
	if (Host->Ready())
	{
		std::vector<const char*>& Clicks = Host->Core().Screens.sounds;
		for (const char* Id : Clicks) { ab::Heard H; H.sound = ab::FindSound(Id); H.flat = true; Play(H, FVector::ZeroVector); }
		Clicks.clear();
	}
}

// ---- Sound ----

float AAbStage::Volume(bool bMusic) const { const ab::Prefs& P = Host->Core().Prefs; return P.Get(ab::Opt::Master) * P.Get(bMusic ? ab::Opt::Music : ab::Opt::Effects); }

void AAbStage::Play(const ab::Heard& Heard, const FVector& At)
{
	USoundWave* Wave = Book && Book->Sounds.IsValidIndex(Heard.sound) ? Book->Sounds[Heard.sound].Get() : nullptr;
	const float Loud = Heard.volume * Volume(false);
	if (!Wave || Loud < 0.005f) { return; }
	if (Heard.flat) { UGameplayStatics::PlaySound2D(this, Wave, Loud, Heard.pitch); }
	else { UGameplayStatics::PlaySoundAtLocation(this, Wave, At, FRotator::ZeroRotator, Loud, Heard.pitch, 0.f, Falloff); }
}

void AAbStage::Cues()
{
	const ab::Game& G = Host->Core().Game;
	for (const ab::Event& E : G.events)
	{
		Play(ab::Hear(E, G.duel), AbTo::Vec(E.pos));
		if (!Book->Presentation) { continue; }
		if (const TObjectPtr<UNiagaraSystem>* Extra = Book->Presentation->Extra.Find(UAbHost::EventName(E.type)))
		{
			if (*Extra) { UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, *Extra, AbTo::Vec(E.pos), AbTo::Vec(E.dir).Rotation()); }
		}
	}
	for (const ab::StepEvent& E : G.steps) { Play(ab::Hear(E), AbTo::Vec(E.pos)); }
}

void AAbStage::Loop(FLoop& Channel, int32 Sound, float Loud, float DeltaSeconds, float Rate)
{
	if (!Channel.Voice) { return; }
	if (Sound != Channel.Sound)
	{
		// The new loop starts on the free voice while the old one fades out.
		Channel.bSecond = !Channel.bSecond; Channel.Sound = Sound; Channel.Volume = 0.f;
		UAudioComponent* Voice = Channel.Voice[Channel.bSecond ? 1 : 0];
		UAudioComponent* Other = Channel.Voice[Channel.bSecond ? 0 : 1];
		if (Other->IsPlaying()) { Other->FadeOut(1.f / Rate, 0.f); }
		Voice->Stop();
		if (Book->Sounds.IsValidIndex(Sound)) { Voice->SetSound(Book->Sounds[Sound]); Voice->SetVolumeMultiplier(0.001f); Voice->Play(); }
	}
	Channel.Volume = FMath::FInterpConstantTo(Channel.Volume, Loud, DeltaSeconds, Rate);
	UAudioComponent* Voice = Channel.Voice[Channel.bSecond ? 1 : 0];
	if (Voice->IsPlaying()) { Voice->SetVolumeMultiplier(FMath::Max(Channel.Volume, 0.001f)); }
}

void AAbStage::Loops(float DeltaSeconds)
{
	const ab::Game& G = Host->Core().Game;
	const bool bTitle = G.phase == ab::Phase::Title;
	const ab::Vec3 P = bTitle ? Host->Core().Map.start : G.stride.pos;
	const ab::Score S = ab::ScoreFor(ab::World::RegionAt(P), bTitle, G.duel.boss.Active(), G.duel.InFight(), FMath::Max(P.z - ab::World::Height(P.x, P.y), 0.f));
	Loop(Ambience, S.ambience, S.ambienceVolume * Volume(false), DeltaSeconds, 0.5f);
	Loop(Music, S.music, S.musicVolume * Volume(true), DeltaSeconds, 0.6f);
	static const int32 SlideLoop = ab::FindSound("slide_loop"), RushLoop = ab::FindSound("rush_loop");
	const bool bPlay = !Host->Holding();
	const float Speed = ab::Len(G.stride.vel);
	const bool bSlide = bPlay && G.stride.gait == ab::Gait::Slide;
	const float Wind = bPlay && !G.stride.grounded ? FMath::Clamp((Speed - 700.f) / 1400.f, 0.f, 0.8f) : 0.f;
	Loop(Rush, bSlide ? SlideLoop : RushLoop, (bSlide ? FMath::Clamp(Speed / 1200.f, 0.2f, 0.8f) : Wind) * Volume(false), DeltaSeconds, 4.f);
}

// ---- Sky and world ----

void AAbStage::Mood(float DeltaSeconds)
{
	const ab::Game& G = Host->Core().Game;
	const ab::Vec3 P = G.phase == ab::Phase::Title ? Host->Core().Map.start : G.stride.pos;
	const float NewTide = FMath::FInterpTo(Tide, G.tideHigh ? ab::kTideRise : 0.f, DeltaSeconds, 0.6f);
	if (!FMath::IsNearlyEqual(NewTide, Tide, 0.01f)) { Tide = NewTide; Host->SetTide(Tide); FarLand->SetCustomPrimitiveDataFloat(0, Tide); }
	const UAbPresentation* Show = Book->Presentation;
	const int32 Region = static_cast<int32>(ab::World::RegionAt(P));
	if (!Show || !Show->Regions.IsValidIndex(Region)) { return; }
	const FAbRegionLook& L = Show->Regions[Region];
	const float K = 1.f - FMath::Exp(-3.f * DeltaSeconds / FMath::Max(Show->FadeSeconds, 0.1f));
	SunTint = FMath::Lerp(SunTint, L.Sun, K);
	Sun->SetLightColor(SunTint);
	Sun->SetIntensity(FMath::Lerp(Sun->Intensity, L.SunLux, K));
	Sun->SetWorldRotation(FQuat::Slerp(Sun->GetComponentQuat(), FRotator(L.SunPitch, L.SunYaw, 0.f).Quaternion(), K));
	Sky->SetIntensity(FMath::Lerp(Sky->Intensity, L.SkyBrightness, K));
	Fog->SetFogDensity(FMath::Lerp(Fog->FogDensity, L.FogDensity, K));
	Tint = FMath::Lerp(Tint, L.Fog, K);
	Fog->SetFogInscatteringColor(Tint);
	Grade->Settings.bOverride_WhiteTemp = true;
	Grade->Settings.WhiteTemp = FMath::Lerp(Grade->Settings.WhiteTemp, L.Warmth, K);
}

void AAbStage::Fallback()
{
	// The baked map already holds every square. This only serves an empty test map: it builds the squares near the hero as she goes.
	const ab::Game& G = Host->Core().Game;
	if (GetWorld()->IsPartitionedWorld() || (Host->HasTiles() && Built.Num() == 0)) { return; }
	const FIntPoint Mid = AAbTile::At(G.phase == ab::Phase::Title ? Host->Core().Map.start : G.travelling ? G.travelTo : G.stride.pos);
	int32 Budget = Built.Contains(AAbTile::Index(Mid.X, Mid.Y)) ? 2 : 200;
	for (int32 R = 0; R <= 3; ++R)
	{
		for (int32 X = Mid.X - R; X <= Mid.X + R; ++X)
		{
			for (int32 Y = Mid.Y - R; Y <= Mid.Y + R; ++Y)
			{
				if (FMath::Max(FMath::Abs(X - Mid.X), FMath::Abs(Y - Mid.Y)) != R || X < 0 || Y < 0 || X >= ab::kTiles || Y >= ab::kTiles) { continue; }
				if (Built.Contains(AAbTile::Index(X, Y))) { continue; }
				if (Budget-- <= 0) { return; }
				Built.Add(AAbTile::Index(X, Y));
				for (int32 L = 0; L < ab::kLayers; ++L)
				{
					AAbTile* Tile = GetWorld()->SpawnActorDeferred<AAbTile>(AAbTile::StaticClass(), FTransform(AAbTile::Corner(X, Y)));
					if (!Tile->Build(*Book, Host->Core().Map, X, Y, static_cast<uint8>(L))) { Tile->Destroy(); continue; }
					Tile->FinishSpawning(FTransform(AAbTile::Corner(X, Y)));
				}
			}
		}
	}
}
