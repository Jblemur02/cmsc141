#pragma once
#include "GameFramework/CharacterMovementComponent.h"
#include "AbMovement.generated.h"

/**
 * Character Movement with the rules in charge. Walking, slides and rolls use the engine's walking mode, so steps, ramps and
 * floors behave as Unreal players expect. Everything else is a custom mode whose number is the gait: climbing, ledges,
 * wall runs, swings, dashes, cloud steps, the hook and swimming.
 */
UCLASS()
class AFTERBELL_API UAbMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()
public:
	UAbMovement();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
	virtual void HandleImpact(const FHitResult& Hit, float TimeSlice = 0.f, const FVector& MoveDelta = FVector::ZeroVector) override;
	/** How far the last step moved the feet, so the camera can follow in the same frame. */
	FVector LastStep() const { return Moved; }

protected:
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;

private:
	FVector Feet() const;
	void Place(const FVector& NewFeet, bool bTeleport);
	void Resize(float Height);
	void Steer();
	bool FindLanding(float Reach);
	/** Floor gap that the walking mode keeps on purpose. */
	static constexpr float kGap = 2.15f;
	FVector Intent = FVector::ZeroVector, Moved = FVector::ZeroVector;
	bool bLanded = false;
};
