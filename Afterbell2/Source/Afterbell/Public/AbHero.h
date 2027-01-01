#pragma once
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "GameplayTagAssetInterface.h"
#include "AbHero.generated.h"

class UAbMovement;
class UAnimMontage;
class UCameraComponent;
class UMotionWarpingComponent;
class USpringArmComponent;

/**
 * Ren's body in the engine: capsule, movement, spring arm, camera, state tags and motion-warping targets. The visible figure
 * is drawn by AAbStage from rigid parts. Assign a skeletal mesh here to replace it: attack montages then play on that mesh,
 * and their warp windows can use the Ledge, Vault and Finisher targets published below.
 */
UCLASS()
class AFTERBELL_API AAbHero : public ACharacter, public IGameplayTagAssetInterface
{
	GENERATED_BODY()
public:
	AAbHero(const FObjectInitializer& ObjectInitializer);
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const override { TagContainer = State; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Afterbell") TObjectPtr<USpringArmComponent> Arm;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Afterbell") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Afterbell") TObjectPtr<UMotionWarpingComponent> Warping;
	/** Exactly one State.Act and one State.Gait tag at a time, plus Awakened, InFight and Invulnerable when they apply. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Afterbell") FGameplayTagContainer State;

	/** The attack changed. Montage is empty unless one was assigned to the attack's data asset. */
	UFUNCTION(BlueprintImplementableEvent, Category="Afterbell") void OnAttack(FName Attack, UAnimMontage* Montage);
	UFUNCTION(BlueprintImplementableEvent, Category="Afterbell") void OnGait(FGameplayTag NewGait);
	/** True when a skeletal mesh replaces the built-in figure. */
	bool HasOwnMesh() const;

private:
	void Tags();
	void WarpTargets();
	uint32 Serial = 0;
	uint8 Gait = 255;
};

/** Turns the rules' camera into the final view: vertical angle to horizontal, shake, motion blur, and the title's slow look. */
UCLASS()
class AFTERBELL_API AAbCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()
public:
	AAbCameraManager();
	virtual void UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime) override;
	static float Aspect(const APlayerController* Controller);

private:
	bool bWasTitle = true, bWasMirror = false;
};
