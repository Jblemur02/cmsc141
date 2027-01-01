#include "AbHero.h"
#include "AbConvert.h"
#include "AbData.h"
#include "AbHost.h"
#include "AbMovement.h"
#include "AbTags.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "MotionWarpingComponent.h"

AAbHero::AAbHero(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UAbMovement>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;
	GetCapsuleComponent()->InitCapsuleSize(34.f, 90.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetRelativeLocation(FVector(0.0, 0.0, -90.0));

	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(GetCapsuleComponent());
	Arm->SetUsingAbsoluteLocation(true);
	Arm->SetUsingAbsoluteRotation(true);
	Arm->bUsePawnControlRotation = false;
	Arm->bEnableCameraLag = false;
	Arm->bDoCollisionTest = true;       // catches scenery placed by hand, the rules already avoid the city
	Arm->ProbeSize = 10.f;
	Arm->ProbeChannel = ECC_Camera;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;
	Warping = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("Warping"));
}

void AAbHero::BeginPlay()
{
	Super::BeginPlay();
	// Tick after the step, so tags, targets and the camera arm belong to this frame.
	AddTickPrerequisiteComponent(GetCharacterMovement());
}

bool AAbHero::HasOwnMesh() const { return GetMesh() && GetMesh()->GetSkeletalMeshAsset() != nullptr; }

void AAbHero::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UAbHost* Host = UAbHost::Get(this);
	if (!Host || !Host->Ready()) { return; }
	const ab::Game& G = Host->Core().Game;
	const FVector Step = CastChecked<UAbMovement>(GetCharacterMovement())->LastStep();
	const FVector Pivot = AbTo::Vec(G.lens.pivot) + Step, Eye = AbTo::Vec(G.lens.eye) + Step;
	const FVector Along = Pivot - Eye;
	Arm->SetWorldLocationAndRotation(Pivot, Along.IsNearlyZero() ? FRotator(G.lens.pitch, G.lens.yaw, 0.f) : Along.Rotation());
	Arm->TargetArmLength = static_cast<float>(Along.Size());
	if (Host->Holding()) { return; }
	Tags();
	WarpTargets();
}

void AAbHero::Tags()
{
	const ab::Game& G = UAbHost::Get(this)->Core().Game;
	const ab::Hero& H = G.duel.hero;
	State.Reset();
	State.AddTag(AbTags::Act(static_cast<uint8>(H.act)));
	State.AddTag(AbTags::Gait(static_cast<uint8>(G.stride.gait)));
	if (H.awake > 0.f) { State.AddTag(AbTags::State_Awakened); }
	if (H.invuln > 0.f) { State.AddTag(AbTags::State_Invulnerable); }
	if (G.duel.InFight()) { State.AddTag(AbTags::State_InFight); }
	if (Gait != static_cast<uint8>(G.stride.gait)) { Gait = static_cast<uint8>(G.stride.gait); OnGait(AbTags::Gait(Gait)); }

	if (H.act != ab::Act::Attack || !H.mv) { Serial = 0; return; }
	if (H.serial == Serial) { return; }
	Serial = H.serial;
	const FName Id = AbTo::Name(H.mv->id);
	UAnimMontage* Montage = nullptr;
	if (const UAbCatalogue* Book = UAbHost::Get(this)->Catalogue())
	{
		for (const UAbWeapon* W : Book->Weapons) { if (W) { for (const UAbAttack* A : W->Attacks) { if (A && A->Id == Id) { Montage = A->Montage; } } } }
	}
	if (Montage && HasOwnMesh()) { PlayAnimMontage(Montage, H.rate); }
	OnAttack(Id, Montage);
}

void AAbHero::WarpTargets()
{
	const ab::Game& G = UAbHost::Get(this)->Core().Game;
	const ab::Stride& S = G.stride;
	const auto Face = [](const ab::Vec3& Out) { return FRotator(0.f, ab::DirYaw(Out * -1.f), 0.f); };
	switch (S.gait)
	{
	case ab::Gait::Ledge: case ab::Gait::Climb: case ab::Gait::Mantle:
		Warping->AddOrUpdateWarpTargetFromLocationAndRotation(TEXT("Ledge"), AbTo::Vec(S.ledge), Face(S.wall)); break;
	case ab::Gait::Vault:
		Warping->AddOrUpdateWarpTargetFromLocationAndRotation(TEXT("Vault"), AbTo::Vec(S.ledge), FRotator(0.f, S.yaw, 0.f)); break;
	default: break;
	}
	const ab::Fighter* Foe = G.duel.Find(G.lock.id);
	if (G.duel.hero.finisherMove && Foe)
	{
		const ab::Vec3 To = ab::Norm(ab::Flat(Foe->pos - S.pos));
		Warping->AddOrUpdateWarpTargetFromLocationAndRotation(TEXT("Finisher"), AbTo::Vec(Foe->pos - To * (Foe->radius + 70.f)), FRotator(0.f, ab::DirYaw(To), 0.f));
	}
	else { Warping->RemoveWarpTarget(TEXT("Finisher")); }
}

AAbCameraManager::AAbCameraManager()
{
	bUseClientSideCameraUpdates = false;
	ViewPitchMin = -89.f; ViewPitchMax = 89.f;
}

static TAutoConsoleVariable<float> CVarAbFov(TEXT("ab.Fov"), 0.f, TEXT("Vertical field of view in degrees for close pictures. 0 leaves it to the game."), ECVF_Cheat);

float AAbCameraManager::Aspect(const APlayerController* Controller)
{
	int32 X = 0, Y = 0;
	if (Controller) { Controller->GetViewportSize(X, Y); }
	return X > 0 && Y > 0 ? static_cast<float>(X) / static_cast<float>(Y) : 16.f / 9.f;
}

void AAbCameraManager::UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime)
{
	Super::UpdateViewTarget(OutVT, DeltaTime);      // the spring arm has placed the camera
	UAbHost* Host = UAbHost::Get(this);
	if (!Host || !Host->Ready()) { return; }
	const ab::Game& G = Host->Core().Game;
	FMinimalViewInfo& View = OutVT.POV;
	const float Shape = Aspect(PCOwner);
	const bool bTitle = G.phase == ab::Phase::Title;
	// On the gear page the camera stands before him, so that he is seen in the window of the page.
	ab::Vec3 Before;
	float Turn = 0.f, Tilt = 0.f, Wide = 50.f;
	const bool bMirror = !bTitle && Host->Core().Screens.Mirror(G, Before, Turn, Tilt, Wide);
	if (bMirror) { View.Location = AbTo::Vec(Before); View.Rotation = FRotator(Tilt, Turn, 0.f); View.FOV = ab::Lens::Horizontal(Wide, Shape); }
	else if (bTitle)
	{
		ab::Vec3 Eye;
		float Yaw = 0.f, Pitch = 0.f;
		ab::Screens::TitleView(GetWorld()->GetTimeSeconds(), Host->Core().Map, Eye, Yaw, Pitch);
		View.Location = AbTo::Vec(Eye); View.Rotation = FRotator(Pitch, Yaw, 0.f); View.FOV = ab::Lens::Horizontal(50.f, Shape);
	}
	else
	{
		View.Rotation = FRotator(G.lens.pitch + G.lens.ShakePitch() * G.view.shake, G.lens.yaw + G.lens.ShakeYaw() * G.view.shake, G.lens.ShakeRoll() * G.view.shake);
		View.FOV = ab::Lens::Horizontal(CVarAbFov.GetValueOnGameThread() > 1.f ? CVarAbFov.GetValueOnGameThread() : G.lens.fov, Shape);
	}
	if (bTitle != bWasTitle || bMirror != bWasMirror) { SetGameCameraCutThisFrame(); bWasTitle = bTitle; bWasMirror = bMirror; }
	View.bConstrainAspectRatio = false;
	View.PostProcessBlendWeight = 1.f;
	View.PostProcessSettings.bOverride_MotionBlurAmount = true;
	View.PostProcessSettings.MotionBlurAmount = bTitle || bMirror ? 0.f : G.view.motionBlur * 0.6f;
}
