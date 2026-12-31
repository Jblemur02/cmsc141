#include "AbMovement.h"
#include "AbConvert.h"
#include "AbHost.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"

UAbMovement::UAbMovement()
{
	MaxStepHeight = 46.f;
	SetWalkableFloorAngle(ab::kWalkAngle);
	GravityScale = 0.f;                 // the rules integrate gravity
	bOrientRotationToMovement = false;
	bUseControllerDesiredRotation = false;
	bMaintainHorizontalGroundVelocity = true;
	bEnablePhysicsInteraction = false;
	bCanWalkOffLedges = true;
	bUseSeparateBrakingFriction = false;
	NavAgentProps.bCanCrouch = false;
	MaxSimulationIterations = 4;
}

FVector UAbMovement::Feet() const { return UpdatedComponent->GetComponentLocation() - FVector(0.0, 0.0, CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()); }

void UAbMovement::Place(const FVector& NewFeet, bool bTeleport)
{
	const FVector At = NewFeet + FVector(0.0, 0.0, CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + kGap);
	UpdatedComponent->SetWorldLocation(At, false, nullptr, bTeleport ? ETeleportType::TeleportPhysics : ETeleportType::None);
	if (bTeleport) { bJustTeleported = true; bForceNextFloorCheck = true; }
}

void UAbMovement::Resize(float Height)
{
	UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	const float Old = Capsule->GetUnscaledCapsuleHalfHeight(), Half = FMath::Max(Height * 0.5f, Capsule->GetUnscaledCapsuleRadius());
	if (FMath::IsNearlyEqual(Old, Half, 0.1f)) { return; }
	// The feet stay where they are. The rules only stand up again after checking for headroom.
	Capsule->SetCapsuleHalfHeight(Half, true);
	UpdatedComponent->SetWorldLocation(UpdatedComponent->GetComponentLocation() + FVector(0.0, 0.0, Half - Old));
	bForceNextFloorCheck = true;
}

void UAbMovement::Steer()
{
	const ab::Stride& S = UAbHost::Get(this)->Core().Game.stride;
	const bool bNative = S.gait == ab::Gait::Ground || S.gait == ab::Gait::Slide || S.gait == ab::Gait::Roll || S.gait == ab::Gait::Ride;
	if (bNative && S.grounded) { if (MovementMode != MOVE_Walking) { SetMovementMode(MOVE_Walking); } }
	else if (MovementMode != MOVE_Custom || CustomMovementMode != static_cast<uint8>(S.gait)) { SetMovementMode(MOVE_Custom, static_cast<uint8>(S.gait)); }
}

void UAbMovement::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Moved = FVector::ZeroVector;
	UAbHost* Host = UAbHost::Get(this);
	if (!Host || !Host->Ready() || !HasValidData()) { return; }
	ab::Game& G = Host->Core().Game;
	ab::Stride& S = G.stride;

	// A new game, a load or fast travel put the hero somewhere between two steps.
	if (G.placed)
	{
		G.placed = false;
		Resize(S.height);
		if (FVector::Dist(Feet(), AbTo::Vec(S.pos)) > 15000.0) { Host->AwaitGround(); }
		Place(AbTo::Vec(S.pos), true);
		Velocity = FVector::ZeroVector;
	}
	if (Host->Holding()) { Velocity = FVector::ZeroVector; return; }

	const float Step = FMath::Min(DeltaTime, 0.05f);
	Host->Advance(Step);
	if (Host->Holding()) { return; }        // the step opened a journey

	Resize(S.height);
	CharacterOwner->SetActorRotation(FRotator(0.f, S.yaw, 0.f));
	const FVector Before = Feet();
	bLanded = false;
	if (G.placed)
	{
		// Vaults, pull-ups, swings and warps follow an exact path that the rules have already cleared.
		G.placed = false;
		if (MovementMode != MOVE_Custom || CustomMovementMode != static_cast<uint8>(S.gait)) { SetMovementMode(MOVE_Custom, static_cast<uint8>(S.gait)); }
		const double Jump = FVector::Dist(Before, AbTo::Vec(S.pos));
		Place(AbTo::Vec(S.pos), Jump > 400.0);
		if (Jump > 15000.0) { Host->AwaitGround(); }
		Velocity = Step > 0.f ? (Feet() - Before) / Step : FVector::ZeroVector;
		Moved = Feet() - Before;
		// A warp ends on its feet, so a floor there must count at once. Scripted moves decide for themselves, and a raft is a floor only the rules know.
		if (!S.Scripted() && G.Aboard() < 0) { S.grounded = FindLanding(12.f); }
		return;
	}
	Intent = AbTo::Vec((S.vel + G.HeroExtra()) * G.duel.MotionScale());
	Steer();
	Super::TickComponent(Step, TickType, ThisTickFunction);

	const bool bWalking = MovementMode == MOVE_Walking && CurrentFloor.IsWalkableFloor();
	S.grounded = bWalking || bLanded;
	FVector Now = Feet();
	if (S.grounded)
	{
		Now.Z -= FMath::Clamp(static_cast<double>(CurrentFloor.GetDistanceToFloor()), 0.0, 3.0);
		S.floorNormal = AbFrom::Vec(CurrentFloor.HitResult.ImpactNormal);
		S.floorTags = Host->Core().Probe.FloorTags(CurrentFloor.HitResult);
	}
	else { S.floorTags = 0; }
	// A cell that has not streamed in yet must never drop the hero through the ground.
	const float Land = Host->Core().Map.MeshHeight(static_cast<float>(Now.X), static_cast<float>(Now.Y));
	if (Now.Z < Land - 80.f)
	{
		Now.Z = Land + 5.f;
		Place(Now, true);
		S.vel.z = 0.f;
		UE_LOG(LogAfterbell, Verbose, TEXT("The hero was lifted back to the ground at %s"), *Now.ToCompactString());
	}
	S.pos = AbFrom::Vec(Now);
	Moved = Now - Before;
}

void UAbMovement::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	// Montages with root motion keep the velocity that Character Movement gave them.
	if (HasAnimRootMotion() || CurrentRootMotion.HasOverrideVelocity()) { return; }
	Velocity = FVector(Intent.X, Intent.Y, IsMovingOnGround() ? 0.0 : Intent.Z);
}

void UAbMovement::HandleImpact(const FHitResult& Hit, float TimeSlice, const FVector& MoveDelta)
{
	Super::HandleImpact(Hit, TimeSlice, MoveDelta);
	UAbHost* Host = UAbHost::Get(this);
	if (!Host || !Host->Ready() || !Hit.IsValidBlockingHit()) { return; }
	// Speed into a wall is lost. Speed along it is kept.
	ab::Vec3& V = Host->Core().Game.stride.vel;
	const ab::Vec3 N = AbFrom::Vec(Hit.Normal);
	if (IsMovingOnGround())
	{
		if (N.z >= ab::kWalkZ) { return; }
		const ab::Vec3 Side = ab::Norm(ab::Flat(N));
		const float Into = ab::Dot(ab::Flat(V), Side);
		if (Into < 0.f) { V -= Side * Into; }
	}
	else
	{
		const float Into = ab::Dot(V, N);
		if (Into < 0.f) { V -= N * Into; }
	}
}

bool UAbMovement::FindLanding(float Reach)
{
	FindFloor(UpdatedComponent->GetComponentLocation(), CurrentFloor, false);
	return CurrentFloor.IsWalkableFloor() && CurrentFloor.GetDistanceToFloor() <= Reach;
}

void UAbMovement::PhysCustom(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME) { return; }
	const ab::Stride& S = UAbHost::Get(this)->Core().Game.stride;
	bJustTeleported = false;
	Velocity = Intent;
	FVector Left = Velocity * DeltaTime;
	for (int32 I = 0; I < 4 && Left.SizeSquared() > 0.0004; ++I)
	{
		FHitResult Hit(1.f);
		SafeMoveUpdatedComponent(Left, UpdatedComponent->GetComponentQuat(), true, Hit);
		if (!Hit.IsValidBlockingHit()) { break; }
		HandleImpact(Hit, DeltaTime, Left);
		Left *= 1.f - Hit.Time;
		const double Into = FVector::DotProduct(Left, Hit.Normal);
		if (Into < 0.0) { Left -= Hit.Normal * Into; }
	}
	if ((S.vel.z <= 0.f && !S.OnWall()) || S.gait == ab::Gait::Swim) { bLanded = FindLanding(3.f + kGap); }
}
