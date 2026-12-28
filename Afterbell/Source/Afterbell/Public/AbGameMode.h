#pragma once
#include "GameFramework/GameModeBase.h"
#include "AbGameMode.generated.h"

/** Puts the hero, the controller and a stage into any map, so an empty level is already playable. */
UCLASS()
class AFTERBELL_API AAbGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AAbGameMode();
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot) override;
	virtual void StartPlay() override;
};
