#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AbTour.generated.h"

struct FAbCore;
class UAbHost;

/**
 * Developers only: start the game with -AfterbellTour and it plays itself through the title, a new game, a run, a fight,
 * every region and every menu. It saves a picture of each stop in Saved/Tour, writes what it measured to the log, and quits.
 * It uses its own save folder. Shipping builds leave it out.
 */
UCLASS()
class UAbTour : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	static bool Wanted();
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& World) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	struct FStop
	{
		FString Name;
		float Seconds = 2.f;                              // game time before the picture, once everything has loaded
		TFunction<void(FAbCore&)> Enter;
		TFunction<void(FAbCore&, float)> Drive;           // the hero's input while waiting, given the seconds so far
	};
	void Plan();
	bool Settled() const;

	UPROPERTY() TObjectPtr<UAbHost> Host;
	TArray<FStop> Stops;
	int32 At = -1;
	float Spent = 0.f, Loading = 0.f, Slowest = 0.f;
	int32 Frames = 0;
	bool bEntered = false, bAsked = false;
};
