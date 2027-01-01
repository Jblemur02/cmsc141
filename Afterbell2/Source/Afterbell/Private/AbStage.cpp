#include "AbStage.h"
#include "AbBodyMesh.h"
#include "AbConvert.h"
#include "AbData.h"
#include "AbHero.h"
#include "AbHost.h"
#include "AbTile.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "ab/Armor.h"
#include "ab/Going.h"

static constexpr float kLift = 0.9f;             // stops of light over what the camera would choose under a pale sky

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
	P.bOverride_VignetteIntensity = true; P.VignetteIntensity = 0.12f;
	// The sky is far brighter than the streets under it. Local exposure lifts the streets without bleaching the clouds.
	P.bOverride_AutoExposureBias = true; P.AutoExposureBias = kLift;
	P.bOverride_LocalExposureHighlightContrastScale = true; P.LocalExposureHighlightContrastScale = 0.7f;
	P.bOverride_LocalExposureShadowContrastScale = true; P.LocalExposureShadowContrastScale = 0.65f;

	FarLand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FarLand"));
	FarLand->SetupAttachment(RootComponent);
	FarLand->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	FarLand->SetCastShadow(false);
	Scarves = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Scarves"));
	Scarves->SetupAttachment(RootComponent);
	Scarves->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Reins = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Reins"));
	Reins->SetupAttachment(RootComponent);
	Reins->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (int32 I = 0; I < Fabrics; ++I)
	{
		Hung.Add(CreateDefaultSubobject<UProceduralMeshComponent>(*FString::Printf(TEXT("Hung%d"), I)));
		Hung[I]->SetupAttachment(RootComponent);
		Hung[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Stave = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Stave"));
	Stave->SetupAttachment(RootComponent);
	Stave->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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
	// Distance takes the bright part of a sound first.
	Falloff->Attenuation.bAttenuateWithLPF = true;
	Falloff->Attenuation.LPFRadiusMin = 900.f; Falloff->Attenuation.LPFRadiusMax = Falloff->Attenuation.FalloffDistance;
	Falloff->Attenuation.LPFFrequencyAtMin = 20000.f; Falloff->Attenuation.LPFFrequencyAtMax = 2200.f;
	for (int32 I = 0; I < 6; ++I)
	{
		UAudioComponent* Voice = NewObject<UAudioComponent>(this);
		Voice->bAutoActivate = false; Voice->bAllowSpatialization = false; Voice->bIsUISound = true;
		Voice->SetupAttachment(RootComponent);
		Voice->RegisterComponent();
		Voices.Add(Voice);
	}
	// The painted sky takes the place of the engine's own air and clouds.
	const auto Follow = [this](UStaticMesh* Mesh)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(RootComponent);
		C->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->bAffectDistanceFieldLighting = false;
		C->SetStaticMesh(Mesh);
		C->RegisterComponent();
		Heaven.Add(C);
		return C;
	};
	if (Book->SkyDome && Book->Falling.Num() == 2)
	{
		Air->SetVisibility(false); Clouds->SetVisibility(false);
		Sun->SetAtmosphereSunLight(false);
		Follow(Book->SkyDome);
		// The cards all start at one point and are thrown round the camera by their material, so they need a fair size to be drawn at all.
		for (const TObjectPtr<UStaticMesh>& M : Book->Falling) { Follow(M)->SetBoundsScale(800.f); }
	}
	for (int32 I = 0; I < 26; ++I)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetMobility(EComponentMobility::Movable);
		L->SetupAttachment(RootComponent);
		L->IntensityUnits = ELightUnits::Candelas;
		L->SetIntensity(0.f);
		L->SetSourceRadius(14.f);
		L->SetCastShadows(false);
		L->SetVisibility(false);
		L->RegisterComponent();
		Lights.Add(L);
	}
	Bulbs.SetNum(Lights.Num());
	Spark = NewObject<UPointLightComponent>(this);
	Spark->SetMobility(EComponentMobility::Movable);
	Spark->SetupAttachment(RootComponent);
	Spark->IntensityUnits = ELightUnits::Candelas;
	Spark->SetIntensity(0.f);
	Spark->SetAttenuationRadius(2600.f);
	Spark->SetLightColor(FLinearColor(0.42f, 0.78f, 1.f));
	Spark->SetCastShadows(false);
	Spark->SetVisibility(false);
	Spark->RegisterComponent();
	const auto Note = [this](const ab::Placement& P)
	{
		const FTransform At(FRotator(0.f, P.yaw, 0.f), AbTo::Vec(P.pos), AbTo::Vec(P.scale));
		for (const ab::Glow& G : ab::GetPiece(P.piece).glows)
		{
			FLamp& L = AllLamps.AddDefaulted_GetRef();
			L.Pos = At.TransformPosition(AbTo::Vec(G.pos)); L.Reach = G.reach; L.bRed = G.red; L.bSoul = G.soul; L.Layer = static_cast<uint8>(P.layer);
		}
	};
	for (const ab::Placement& P : Host->Core().Map.items) { Note(P); }
	const std::vector<ab::Vec3>& Posts = Host->Core().Game.Lamps();
	for (FLamp& L : AllLamps)
	{
		double Best = FMath::Square(200.0);
		for (size_t I = 0; I < Posts.size(); ++I) { const double D = FVector::DistSquared(AbTo::Vec(Posts[I]), L.Pos); if (D < Best) { Best = D; L.Post = static_cast<int32>(I); } }
	}
	for (int32 I = 0; I < Carried; ++I) { FLamp& L = AllLamps.AddDefaulted_GetRef(); L.Pos = FVector(0.0, 0.0, -1.0e7); L.Reach = 1100.f; L.bRed = false; }
	Mountains();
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
void AAbStage::Give(UStaticMeshComponent* Shape) { if (Shape) { Shape->SetVisibility(false); Shape->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName); Spare.Add(Shape); } }

UAbBodyMesh* AAbStage::TakeBody(USkeletalMesh* Mesh, uint8 Veil, bool bShadow)
{
	// One that already wears this mesh costs nothing to put on again.
	int32 Pick = SpareSkins.IndexOfByPredicate([Mesh](const UAbBodyMesh* Each) { return Each->GetSkinnedAsset() == Mesh; });
	if (Pick == INDEX_NONE && SpareSkins.Num() > 16) { Pick = 0; }
	UAbBodyMesh* C = nullptr;
	if (Pick != INDEX_NONE) { C = SpareSkins[Pick]; SpareSkins.RemoveAt(Pick); }
	else
	{
		C = NewObject<UAbBodyMesh>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(RootComponent);
		C->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		C->SetCanEverAffectNavigation(false);
		C->bPerBoneMotionBlur = true;
		C->SetBoundsScale(1.6f);
		C->SetSkinnedAssetAndUpdate(Mesh);
		C->RegisterComponent();
		Skins.Add(C);
	}
	if (C->GetSkinnedAsset() != Mesh) { C->SetSkinnedAssetAndUpdate(Mesh); }
	C->EmptyOverrideMaterials();
	if (Veil > 0 && Book->VeilMaterials.IsValidIndex(Veil - 1)) { for (int32 I = 0; I < C->GetNumMaterials(); ++I) { C->SetMaterial(I, Book->VeilMaterials[Veil - 1]); } }
	C->SetCustomPrimitiveDataFloat(0, 1.f);
	C->SetCastShadow(bShadow);
	C->SetVisibility(true);
	return C;
}
void AAbStage::GiveBody(UAbBodyMesh* Shape) { if (Shape) { Shape->SetVisibility(false); SpareSkins.Add(Shape); } }

/** Hides the parts of a body that fail the question. All are set each time, because the shape may come from somebody who wore other things. */
template <class FAsk> static void ShowParts(UAbBodyMesh* Shape, const FAsk& Shows)
{
	const USkeletalMesh* Mesh = Cast<USkeletalMesh>(Shape->GetSkinnedAsset());
	if (!Mesh) { return; }
	const TArray<FSkeletalMaterial>& Slots = Mesh->GetMaterials();
	for (int32 I = 0; I < Slots.Num(); ++I)
	{
		const bool bShow = Shows(AbFrom::Str(Slots[I].MaterialSlotName.ToString()));
		for (int32 L = 0; L < Mesh->GetLODNum(); ++L) { Shape->ShowMaterialSection(I, INDEX_NONE, bShow, L); }
	}
}

void AAbStage::Dolls()
{
	const ab::Cast& Troupe = Host->Core().Troupe;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const AAbHero* Hero = PC ? Cast<AAbHero>(PC->GetPawn()) : nullptr;
	const bool bOwnHero = Hero && Hero->HasOwnMesh();
	const auto Mesh = [](const TArray<TObjectPtr<UStaticMesh>>& From, int32 I) { return From.IsValidIndex(I) ? From[I].Get() : nullptr; };
	constexpr int32 Slots = ab::kJoints + 3;
	static_assert(ab::kGearSlots == 4);
	// On the gear page the camera stands close before him, and nobody else may stand between the two.
	ab::Vec3 GlassEye;
	float GlassYaw = 0.f, GlassPitch = 0.f, GlassWide = 0.f;
	const bool bAlone = Host->Core().Screens.Mirror(Host->Core().Game, GlassEye, GlassYaw, GlassPitch, GlassWide);
	for (FDoll& D : Cast_) { D.bSeen = false; }
	for (const std::unique_ptr<ab::Body>& Ptr : Troupe.bodies)
	{
		const ab::Body& B = *Ptr;
		if (B.key == ab::Cast::kHeroKey && bOwnHero) { continue; }
		if (bAlone && B.key != ab::Cast::kHeroKey && B.key != ab::Cast::kSteedKey) { continue; }
		FDoll* D = Cast_.FindByPredicate([&B](const FDoll& Each) { return Each.Key == B.key; });
		if (!D) { D = &Cast_.AddDefaulted_GetRef(); D->Key = B.key; D->Parts.Init(nullptr, Slots); D->Falls = B.anim.footfalls; }
		D->bSeen = true;
		const int32 Look = static_cast<int32>(B.look), Main = static_cast<int32>(B.main), Off = static_cast<int32>(B.off);
		const uint8 Veil = static_cast<uint8>(B.veil);
		const ab::FigureDef& Def = ab::GetFigure(B.look);
		const bool bHalo = B.halo || Def.halo;
		if (D->Look != Look || D->Veil != Veil || D->bShadow != B.shadow || D->Main != Main || D->Off != Off || D->bHalo != bHalo || FMemory::Memcmp(D->Dress, B.dress, sizeof(D->Dress)) != 0 || FMemory::Memcmp(D->Fitting, B.fitting, sizeof(D->Fitting)) != 0)
		{
			for (UStaticMeshComponent*& C : D->Parts) { Give(C); C = nullptr; }
			GiveBody(D->Skin); D->Skin = nullptr;
			for (UAbBodyMesh*& C : D->Worn) { GiveBody(C); C = nullptr; }
			if (Book->Bodies.IsValidIndex(Look) && Book->Bodies[Look]) { D->Skin = TakeBody(Book->Bodies[Look], Veil, B.shadow); }
			if (D->Skin && B.look == ab::Look::Ren)
			{
				// A piece that cannot be loaded leaves him in his own clothes there.
				int8 Seen[4];
				for (int32 I = 0; I < ab::kGearSlots; ++I)
				{
					const int32 Piece = B.dress[I] * ab::kGearSlots + I;
					USkeletalMesh* Own = B.dress[I] >= 0 && Book->Armor.IsValidIndex(Piece) ? Book->Armor[Piece].LoadSynchronous() : nullptr;
					Seen[I] = Own ? B.dress[I] : int8(-1);
					if (!Own) { continue; }
					D->Worn[I] = TakeBody(Own, Veil, B.shadow);
					ShowParts(D->Worn[I], [&B, I](const std::string& Part) { return ab::ArmorShows(Part, B.fitting[I]); });
				}
				ShowParts(D->Skin, [&Seen](const std::string& Part) { return ab::RenShows(Part, Seen); });
			}
			const auto Put = [&](int32 Slot, UStaticMesh* M) { if (M) { D->Parts[Slot] = Take(M, Veil, B.shadow); } };
			for (int32 J = 0; J < ab::kJoints; ++J) { Put(J, Mesh(Book->Joints, Look * ab::kJoints + J)); }
			Put(ab::kJoints, Mesh(Book->Gear, Main));
			Put(ab::kJoints + 1, Mesh(Book->Gear, Off));
			if (bHalo) { Put(ab::kJoints + 2, Mesh(Book->Gear, static_cast<int32>(ab::Gear::Halo))); }
			D->Look = Look; D->Veil = Veil; D->bShadow = B.shadow; D->Main = Main; D->Off = Off; D->bHalo = bHalo; D->Fade = -1.f; D->bAsleep = false;
			FMemory::Memcpy(D->Dress, B.dress, sizeof(D->Dress)); FMemory::Memcpy(D->Fitting, B.fitting, sizeof(D->Fitting));
		}
		// With the camera backed against a wall, Ren thins out rather than filling the picture.
		float Shown = B.fade;
		if (B.key == ab::Cast::kHeroKey && PC && PC->PlayerCameraManager)
		{
			const FVector Eye = PC->PlayerCameraManager->GetCameraLocation(), At = AbTo::Vec(B.pose.pos);
			const double Away = FVector::Dist(Eye, FVector(At.X, At.Y, FMath::Clamp(Eye.Z, At.Z + 20.0, At.Z + 165.0)));
			Shown *= FMath::Clamp(static_cast<float>((Away - 48.0) / 70.0), 0.f, 1.f);
		}
		if (D->Skin)
		{
			std::array<ab::Frame3, ab::kGiantBones> Own;
			if (Def.giant) { B.anim.Bones(Own); }
			else if (!B.steed)
			{
				std::array<ab::Frame3, ab::kBones> Few;
				for (int32 I = 0; I < ab::kMainBones; ++I) { Few[static_cast<size_t>(I)] = B.anim.World(static_cast<ab::Joint>(I)); }
				ab::HalfBones(Few);
				std::copy(Few.begin(), Few.end(), Own.begin());
			}
			const int32 Count = B.steed ? ab::kHorseBones : Def.giant ? ab::kGiantBones : ab::kBones;
			// The component stands at the feet without a turn of its own, and every bone is measured from there.
			const FVector Feet = AbTo::Vec(B.pose.pos);
			static_assert(ab::kGiantBones >= ab::kBones && ab::kGiantBones >= ab::kHorseBones);
			FTransform Pose[ab::kGiantBones + 1];
			for (int32 I = 0; I < Count; ++I) { const ab::Frame3 F = B.steed ? B.steed->World(static_cast<ab::HB>(I)) : Own[static_cast<size_t>(I)]; Pose[I + 1] = FTransform(AbTo::Quat(F.m), (AbTo::Vec(F.pos) - Feet) / Def.scale); }
			const auto Place = [&](UAbBodyMesh* Shape)
			{
				Shape->SetWorldTransform(FTransform(FQuat::Identity, Feet, FVector(Def.scale)));
				Shape->Pose(MakeArrayView(Pose, Count + 1));
				if (!FMath::IsNearlyEqual(D->Fade, Shown, 0.004f)) { Shape->SetCustomPrimitiveDataFloat(0, Shown); }
			};
			Place(D->Skin);
			// What he wears hangs from the same bones.
			for (UAbBodyMesh* C : D->Worn) { if (C) { Place(C); } }
		}
		static constexpr ab::Joint Hands[3] = {ab::Joint::Grip, ab::Joint::GripL, ab::Joint::Back};
		for (int32 I = 0; I < Slots; ++I)
		{
			UStaticMeshComponent* C = D->Parts[I];
			if (!C) { continue; }
			const ab::Frame3 F = B.anim.World(I < ab::kJoints ? static_cast<ab::Joint>(I) : Hands[I - ab::kJoints]);
			C->SetWorldTransform(FTransform(AbTo::Quat(F.m), AbTo::Vec(F.pos), FVector(Def.scale)));
			if (!FMath::IsNearlyEqual(D->Fade, Shown, 0.004f)) { C->SetCustomPrimitiveDataFloat(0, Shown); }
		}
		D->Fade = Shown;
		if (UStaticMeshComponent* Held = D->Parts[ab::kJoints])
		{
			if (Veil == 0 && D->bAsleep != B.asleep) { D->bAsleep = B.asleep; Lull(Held, B.asleep); }
			// A bow that bends is shown by Bend.
			if (Held->IsVisible() == B.bent) { Held->SetVisibility(!B.bent); }
		}
		if (B.steed) { continue; }                // hooves and paws are heard in Cues
		if (B.anim.footfalls != D->Falls)
		{
			D->Falls = B.anim.footfalls;
			const ab::Game& G = Host->Core().Game;
			if (B.key == ab::Cast::kHeroKey)
			{
				const ab::Stride& S = G.stride;
				const float Water = G.WaterLevel(S.pos);
				Play(ab::Footfall(ab::World::RegionAt(S.pos), S.floorTags, ab::Len2D(S.vel), Water > S.pos.z, ab::StuffAt(S.pos, S.floorTags, Water), S.floorNormal.z), AbTo::Vec(S.pos));
			}
			else if (ab::Dist2D(B.pose.pos, G.stride.pos) < 1800.f)
			{
				const float Water = G.WaterLevel(B.pose.pos);
				ab::Heard H = ab::Footfall(ab::World::RegionAt(B.pose.pos), 0u, ab::Len2D(B.pose.vel), Water > B.pose.pos.z, ab::StuffAt(B.pose.pos, 0u, Water));
				H.volume *= 0.45f;
				Play(H, AbTo::Vec(B.pose.pos));
			}
		}
	}
	for (int32 I = Cast_.Num() - 1; I >= 0; --I)
	{
		if (Cast_[I].bSeen) { continue; }
		for (UStaticMeshComponent* C : Cast_[I].Parts) { Give(C); }
		GiveBody(Cast_[I].Skin);
		for (UAbBodyMesh* C : Cast_[I].Worn) { GiveBody(C); }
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
			P->Shape = Mesh ? Take(Mesh, P->Veil, true) : nullptr; P->bAsleep = false;
			// Gates, ice and raised walls stop the capsule as the baked town does.
			if (P->Shape && M.solid) { P->Shape->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName); }
		}
		if (P->Shape && P->Veil == 0 && P->bAsleep != M.asleep) { P->bAsleep = M.asleep; Lull(P->Shape, M.asleep); }
		if (P->Shape) { P->Shape->SetWorldTransform(FTransform(AbTo::Rot(M.rot), AbTo::Vec(M.pos), AbTo::Vec(M.scale))); }
	}
	for (int32 I = Loose.Num() - 1; I >= 0; --I) { if (!Loose[I].bSeen) { Give(Loose[I].Shape); Loose.RemoveAtSwap(I); } }
}

void AAbStage::Weave(UProceduralMeshComponent* Sheet, int32& Had, const ab::MeshPart& Part, UMaterialInterface* Look)
{
	TArray<FVector> Points, Normals;
	TArray<FVector2D> UV;
	TArray<FProcMeshTangent> Tangents;
	const int32 N = static_cast<int32>(Part.pos.size());
	Points.Reserve(N); Normals.Reserve(N); UV.Reserve(N); Tangents.Reserve(N);
	for (int32 I = 0; I < N; ++I)
	{
		const size_t K = static_cast<size_t>(I);
		const FVector Out = AbTo::Vec(Part.nrm[K]);
		Points.Add(AbTo::Vec(Part.pos[K])); Normals.Add(Out); UV.Add(FVector2D(Part.uv[K].x, Part.uv[K].y));
		// Any direction along the surface will do for the weave, but without one the light has nothing to go by.
		Tangents.Emplace(FVector::CrossProduct(Out, FMath::Abs(Out.Z) < 0.9 ? FVector::UpVector : FVector::ForwardVector).GetSafeNormal(), false);
	}
	static const TArray<FVector2D> NoUV;
	static const TArray<FLinearColor> NoColour;
	if (N != Had)
	{
		TArray<int32> Faces;
		for (const uint32_t I : Part.idx) { Faces.Add(static_cast<int32>(I)); }
		Had = N;
		if (N == 0) { Sheet->ClearAllMeshSections(); return; }
		Sheet->CreateMeshSection_LinearColor(0, Points, Faces, Normals, UV, NoUV, NoUV, NoUV, NoColour, Tangents, false);
	}
	else if (N > 0) { Sheet->UpdateMeshSection_LinearColor(0, Points, Normals, UV, NoUV, NoUV, NoUV, NoColour, Tangents); }
	if (N > 0 && Look && Sheet->GetMaterial(0) != Look) { Sheet->SetMaterial(0, Look); }
}

void AAbStage::Cloth()
{
	ab::MeshPart Teal, Hide;
	for (const std::unique_ptr<ab::Body>& B : Host->Core().Troupe.bodies)
	{
		for (const ab::Ribbon& R : B->rein) { ab::Cast::Cloth(R, Hide); }   // reins of a horse, or the string of a bow
		if (!ab::GetFigure(B->look).scarf || B->veil != ab::Veil::None || !ab::ScarfShows(B->dress)) { continue; }
		for (const ab::Ribbon& R : B->anim.scarf) { ab::Cast::Cloth(R, Teal); }
	}
	const auto Kit = [this](ab::Mat Look) { const int32 Slot = static_cast<int32>(Look); return Book->KitMaterials.IsValidIndex(Slot) ? Book->KitMaterials[Slot].Get() : nullptr; };
	Weave(Scarves, ScarfPoints, Teal, Kit(ab::Mat::ClothTeal));
	Weave(Reins, ReinPoints, Hide, Kit(ab::Mat::Leather));
	Drapery();
}

void AAbStage::Drapery()
{
	UMaterialInterface* Looks[Fabrics] = {};
	ab::MeshPart Parts[Fabrics];
	float Shown = 1.f;
	for (const std::unique_ptr<ab::Body>& B : Host->Core().Troupe.bodies)
	{
		if (B->cloth.hung.empty() || B->veil != ab::Veil::None) { continue; }
		const FDoll* D = Cast_.FindByPredicate([&B](const FDoll& Each) { return Each.Key == B->key; });
		if (!D) { continue; }
		if (B->key == ab::Cast::kHeroKey) { Shown = FMath::Max(D->Fade, 0.f); }
		for (const ab::Drape& R : B->cloth.hung)
		{
			// It is cut from the same cloth as the piece it hangs from.
			const UAbBodyMesh* Piece = D->Worn[static_cast<int32>(R.def->slot)];
			const USkeletalMesh* Mesh = Piece ? Cast<USkeletalMesh>(Piece->GetSkinnedAsset()) : nullptr;
			if (!Mesh) { continue; }
			UMaterialInterface* Look = nullptr;
			for (const FSkeletalMaterial& Slot : Mesh->GetMaterials()) { if (ab::SurfaceOf(AbFrom::Str(Slot.MaterialSlotName.ToString())) == R.def->cloth) { Look = Slot.MaterialInterface; break; } }
			int32 I = 0;
			while (I < Fabrics && Looks[I] && Looks[I] != Look) { ++I; }
			if (!Look || I == Fabrics) { continue; }
			Looks[I] = Look;
			R.Mesh(Parts[I]);
		}
	}
	for (int32 I = 0; I < Fabrics; ++I) { Weave(Hung[I], HungPoints[I], Parts[I], Looks[I]); Hung[I]->SetCustomPrimitiveDataFloat(0, Shown); }
}

/** A bolt or a musket lights the street for a moment, and everything that mirrors it. */
void AAbStage::Storm()
{
	ab::Vec3 At;
	bool bPowder = false;
	const float Power = Host->Core().Fx.Flash(At, &bPowder);
	Spark->SetVisibility(Power > 0.01f);
	if (Power <= 0.01f) { return; }
	Spark->SetWorldLocation(AbTo::Vec(At) + FVector(0.0, 0.0, 60.0));
	Spark->SetLightColor(bPowder ? FLinearColor(1.f, 0.62f, 0.28f) : FLinearColor(0.42f, 0.78f, 1.f));
	Spark->SetIntensity(Power * 260.f);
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
	else if (C.Game.phase != ab::Phase::Title) { C.Troupe.Redress(C.Game, FMath::Min(DeltaSeconds, 0.05f)); }
	// The world slows while an element is being picked.
	const float Rate = Host->Holding() ? 1.f : C.Game.TimeScale();
	if (!FMath::IsNearlyEqual(GetWorldSettings()->TimeDilation, Rate, 0.001f)) { UGameplayStatics::SetGlobalTimeDilation(this, Rate); }
	Dolls();
	Props();
	Cloth();
	Bend();
	Thin();
	Storm();
	Mood(DeltaSeconds);
	Loops(DeltaSeconds);
	Fallback();
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC && PC->PlayerCameraManager)
	{
		const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
		Dressing(Eye);
		Lamps(Eye, DeltaSeconds);
	}
}

void AAbStage::Late(float DeltaSeconds)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!Host || !PC || !PC->PlayerCameraManager) { return; }
	if (Host->Ready() && Book)
	{
		FAbCore& C = Host->Core();
		const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
		for (UStaticMeshComponent* H : Heaven) { H->SetWorldLocation(Eye); }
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

void AAbStage::Play(const ab::Heard& What, const FVector& At)
{
	const ab::Heard Heard = ab::Vary(What);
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
		// A blow is up to three sounds at once, which is what tells one weapon from the next.
		ab::Heard Heard[3];
		const int32 Count = ab::Layers(E, G.duel, Heard);
		for (int32 i = 0; i < Count; ++i) { Play(Heard[i], AbTo::Vec(E.pos)); }
		if (!Book->Presentation) { continue; }
		if (const TObjectPtr<UNiagaraSystem>* Extra = Book->Presentation->Extra.Find(UAbHost::EventName(E.type)))
		{
			if (*Extra) { UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, *Extra, AbTo::Vec(E.pos), AbTo::Vec(E.dir).Rotation()); }
		}
	}
	for (const ab::StepEvent& E : G.steps) { Play(ab::Hear(E), AbTo::Vec(E.pos)); }
	for (const ab::Cast::Hoof& H : Host->Core().Troupe.hooves)
	{
		Play(ab::Hoofbeat(H.who, H.on, H.speed, H.force), AbTo::Vec(H.pos));
	}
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
	// The region gives the light its colour and the hour its strength. Nights stay bright enough to ride by.
	const float Day = G.phase == ab::Phase::Title ? 1.f : G.sky.day, Dusk = 4.f * Day * (1.f - Day);
	SunTint = FMath::Lerp(SunTint, FMath::Lerp(FLinearColor(0.42f, 0.55f, 0.85f), FMath::Lerp(L.Sun, FLinearColor(1.f, 0.42f, 0.16f), 0.45f * Dusk), Day), K);
	Sun->SetLightColor(SunTint);
	Sun->SetIntensity(FMath::Lerp(Sun->Intensity, L.SunLux * FMath::Lerp(0.24f, 1.f, Day), K));
	Sun->SetWorldRotation(FQuat::Slerp(Sun->GetComponentQuat(), FRotator(L.SunPitch, L.SunYaw, 0.f).Quaternion(), K));
	SkyPower = FMath::Lerp(SkyPower, L.SkyBrightness * FMath::Lerp(0.46f, 1.f, Day), K);
	Sky->SetIntensity(SkyPower * (1.f + 2.2f * Host->Core().Fx.Lightning()));
	Fog->SetFogDensity(FMath::Lerp(Fog->FogDensity, L.FogDensity, K));
	Tint = FMath::Lerp(Tint, L.Fog * FMath::Lerp(0.28f, 1.f, Day), K);
	Fog->SetFogInscatteringColor(Tint);
	Grade->Settings.AutoExposureBias = kLift + 2.5f * (Host->Core().Prefs.Get(ab::Opt::Brightness) - 1.f);
	Grade->Settings.bOverride_WhiteTemp = true;
	Grade->Settings.WhiteTemp = FMath::Lerp(Grade->Settings.WhiteTemp, L.Warmth, K);
	Weather(L, AbTo::Vec(P), K);
}

void AAbStage::Weather(const FAbRegionLook& L, const FVector& Eye, float K)
{
	if (Heaven.Num() < 3 || !Book->Weather) { return; }
	const ab::Game& G = Host->Core().Game;
	const bool bTitle = G.phase == ab::Phase::Title;
	const float Dim = bTitle ? 1.f : FMath::Lerp(0.16f, 1.f, G.sky.day), Falls = bTitle ? 0.6f : G.sky.rain, Flare = 1.f + 3.f * Host->Core().Fx.Lightning();
	// Where it always rains a little, a front makes it pour. Elsewhere the front brings what falls at all.
	const float RainNow = G.sky.snowy ? L.Rain : FMath::Max(L.Rain * (0.35f + 0.75f * Falls), 0.9f * Falls), SnowNow = L.Snow * (0.45f + 0.9f * Falls);
	Now.SkyTop = FMath::Lerp(Now.SkyTop, L.SkyTop * Dim, K); Now.SkyLow = FMath::Lerp(Now.SkyLow, L.SkyLow * Dim, K); Now.SkyGlow = FMath::Lerp(Now.SkyGlow, L.SkyGlow * Dim, K);
	Now.Wet = FMath::Lerp(Now.Wet, FMath::Max(L.Wet, G.sky.snowy ? 0.f : 0.85f * Falls), K); Now.Puddle = FMath::Lerp(Now.Puddle, L.Puddle, K); Now.Wind = FMath::Lerp(Now.Wind, L.Wind, K);
	Now.Rain = FMath::Lerp(Now.Rain, RainNow, K); Now.Snow = FMath::Lerp(Now.Snow, SnowNow, K);
	// Under a roof the drops round the camera thin out.
	const bool bCovered = Host->Core().Map.Ray(AbFrom::Vec(Eye + FVector(0.0, 0.0, 160.0)), AbFrom::Vec(Eye + FVector(0.0, 0.0, 1800.0))).hit;
	Shelter = FMath::Lerp(Shelter, bCovered ? 1.f : 0.f, FMath::Min(K * 6.f, 1.f));
	Heaven[1]->SetVisibility(Now.Rain > 0.02f); Heaven[2]->SetVisibility(Now.Snow > 0.02f);
	Heaven[1]->SetCustomPrimitiveDataFloat(0, Now.Rain * FMath::Lerp(0.30f, 0.05f, Shelter));
	Heaven[2]->SetCustomPrimitiveDataFloat(0, Now.Snow * FMath::Lerp(0.85f, 0.10f, Shelter));
	if (UMaterialParameterCollectionInstance* W = GetWorld()->GetParameterCollectionInstance(Book->Weather))
	{
		W->SetScalarParameterValue(TEXT("Wet"), Now.Wet); W->SetScalarParameterValue(TEXT("Puddle"), Now.Puddle);
		W->SetScalarParameterValue(TEXT("Rain"), Now.Rain); W->SetScalarParameterValue(TEXT("Wind"), Now.Wind);
		W->SetVectorParameterValue(TEXT("SkyTop"), Now.SkyTop * Flare); W->SetVectorParameterValue(TEXT("SkyLow"), Now.SkyLow * Flare); W->SetVectorParameterValue(TEXT("SkyGlow"), Now.SkyGlow * Flare);
		const FVector Way = -Sun->GetForwardVector();
		W->SetVectorParameterValue(TEXT("SunWay"), FLinearColor(static_cast<float>(Way.X), static_cast<float>(Way.Y), static_cast<float>(Way.Z), 0.f));
	}
}

void AAbStage::Mountains()
{
	UStaticMesh* Mesh = Book->Pieces.IsValidIndex(static_cast<int32>(ab::Piece::Karst)) ? Book->Pieces[static_cast<int32>(ab::Piece::Karst)].Get() : nullptr;
	if (!Mesh) { return; }
	UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(this);
	Set->SetMobility(EComponentMobility::Static);
	Set->SetupAttachment(RootComponent);
	Set->SetStaticMesh(Mesh);
	Set->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Set->SetCanEverAffectNavigation(false);
	Set->RegisterComponent();
	TArray<FTransform> Where;
	for (const ab::Placement& P : Host->Core().Map.giants) { Where.Add(FTransform(FRotator(0.f, P.yaw, 0.f), AbTo::Vec(P.pos), AbTo::Vec(P.scale))); }
	Set->AddInstances(Where, false, true);
	Ground.Add(Set);
}

void AAbStage::Dressing(const FVector& Eye)
{
	// Four squares of dressing make one patch. One patch is made per frame, nearest first.
	constexpr int32 Reach = 3;
	constexpr double Wide = 2.0 * ab::kDress;
	const FIntPoint Mid(FMath::FloorToInt32(Eye.X / Wide), FMath::FloorToInt32(Eye.Y / Wide));
	const auto Off = [&Mid](const FIntPoint& P) { return FMath::Max(FMath::Abs(P.X - Mid.X), FMath::Abs(P.Y - Mid.Y)); };
	for (int32 I = Patches.Num() - 1; I >= 0; --I)
	{
		if (Off(Patches[I].At) <= Reach + 1) { continue; }
		for (UInstancedStaticMeshComponent* S : Patches[I].Sets) { S->ClearInstances(); S->SetVisibility(false); SpareGround.Add(S); }
		Patches.RemoveAtSwap(I);
	}
	for (int32 R = 0; R <= Reach; ++R)
	{
		for (int32 X = Mid.X - R; X <= Mid.X + R; ++X)
		{
			for (int32 Y = Mid.Y - R; Y <= Mid.Y + R; ++Y)
			{
				const FIntPoint At(X, Y);
				if (Off(At) != R || Patches.ContainsByPredicate([&At](const FPatch& P) { return P.At == At; })) { continue; }
				Laid.clear();
				for (int32 I = 0; I < 4; ++I) { Host->Core().Map.Dress(X * 2 + I % 2, Y * 2 + I / 2, Laid); }
				TMap<int32, TArray<FTransform>> Where;
				for (const ab::Placement& P : Laid) { Where.FindOrAdd(static_cast<int32>(P.piece)).Add(FTransform(FRotator(0.f, P.yaw, 0.f), AbTo::Vec(P.pos), AbTo::Vec(P.scale))); }
				FPatch& Patch = Patches.AddDefaulted_GetRef();
				Patch.At = At;
				for (const TPair<int32, TArray<FTransform>>& Kind : Where)
				{
					UStaticMesh* Mesh = Book->Pieces.IsValidIndex(Kind.Key) ? Book->Pieces[Kind.Key].Get() : nullptr;
					if (!Mesh) { continue; }
					UInstancedStaticMeshComponent* S = SpareGround.Num() > 0 ? SpareGround.Pop() : nullptr;
					if (!S)
					{
						S = NewObject<UInstancedStaticMeshComponent>(this);
						S->SetMobility(EComponentMobility::Movable);
						S->SetupAttachment(RootComponent);
						S->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
						S->SetCanEverAffectNavigation(false);
						S->bAffectDistanceFieldLighting = false;
						S->SetCullDistances(5500, 8500);
						S->RegisterComponent();
						Ground.Add(S);
					}
					S->SetStaticMesh(Mesh);
					S->SetVisibility(true);
					S->AddInstances(Kind.Value, false, true);
					Patch.Sets.Add(S);
				}
				return;
			}
		}
	}
}

void AAbStage::Lamps(const FVector& Eye, float DeltaSeconds)
{
	// The nearest lanterns light what is round them. A lamp gives up its light only after it has faded, so nothing pops.
	const std::vector<ab::Vec3>& Held = Host->Core().Troupe.lights;
	const int32 First = AllLamps.Num() - Carried;
	for (int32 I = 0; I < Carried; ++I) { AllLamps[First + I].Pos = I < static_cast<int32>(Held.size()) ? AbTo::Vec(Held[static_cast<size_t>(I)]) : FVector(0.0, 0.0, -1.0e7); }
	LampClock -= DeltaSeconds;
	if (LampClock <= 0.f)
	{
		LampClock = 0.25f;
		const auto& On = Host->Core().Map.layers;
		TArray<TPair<double, int32>> Near;
		for (int32 I = 0; I < AllLamps.Num(); ++I)
		{
			const double D = FVector::DistSquared(AllLamps[I].Pos, Eye);
			if (D < FMath::Square(6500.0) && On.test(AllLamps[I].Layer)) { Near.Emplace(D, I); }
		}
		Near.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
		if (Near.Num() > Bulbs.Num()) { Near.SetNum(Bulbs.Num()); }
		for (FBulb& B : Bulbs) { B.bKeep = Near.ContainsByPredicate([&B](const TPair<double, int32>& N) { return N.Value == B.Lamp; }); }
		for (const TPair<double, int32>& N : Near)
		{
			if (Bulbs.ContainsByPredicate([&N](const FBulb& B) { return B.Lamp == N.Value; })) { continue; }
			for (int32 I = 0; I < Bulbs.Num(); ++I)
			{
				if (Bulbs[I].bKeep || Bulbs[I].Power > 0.01f) { continue; }
				const FLamp& L = AllLamps[N.Value];
				Bulbs[I].Lamp = N.Value; Bulbs[I].bKeep = true;
				Lights[I]->SetWorldLocation(L.Pos);
				Lights[I]->SetAttenuationRadius(L.Reach);
				Lights[I]->SetLightColor(L.bSoul ? FLinearColor(0.10f, 0.72f, 1.f) : L.bRed ? FLinearColor(1.f, 0.09f, 0.03f) : FLinearColor(1.f, 0.46f, 0.16f));
				break;
			}
		}
	}
	const double Clock = GetWorld()->GetTimeSeconds();
	for (int32 I = 0; I < Bulbs.Num(); ++I)
	{
		FBulb& B = Bulbs[I];
		B.Power = FMath::FInterpConstantTo(B.Power, B.bKeep ? 1.f : 0.f, DeltaSeconds, 1.6f);
		Lights[I]->SetVisibility(B.Power > 0.01f);
		if (B.Power <= 0.01f || !AllLamps.IsValidIndex(B.Lamp)) { continue; }
		const float Flicker = 1.f + 0.06f * static_cast<float>(FMath::Sin(Clock * 9.0 + B.Lamp * 1.7) + FMath::Sin(Clock * 23.0 + B.Lamp));
		const FLamp& L = AllLamps[B.Lamp];
		if (B.Lamp >= First) { Lights[I]->SetWorldLocation(L.Pos); }
		const float Lit = L.Post >= 0 ? Host->Core().Game.LampGlow(static_cast<size_t>(L.Post)) : 1.f;
		Lights[I]->SetIntensity(B.Power * Flicker * Lit * L.Reach * 0.0055f);
	}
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
				if (FMath::Max(FMath::Abs(X - Mid.X), FMath::Abs(Y - Mid.Y)) != R || X < 0 || Y < 0 || X >= ab::kLandRows || Y >= ab::kLandCols) { continue; }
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
