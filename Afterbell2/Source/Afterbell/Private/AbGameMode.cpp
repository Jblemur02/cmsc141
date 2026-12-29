#include "AbGameMode.h"
#include "AbConvert.h"
#include "AbHero.h"
#include "AbHost.h"
#include "AbPlayerController.h"
#include "AbStage.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AAbGameMode::AAbGameMode()
{
	DefaultPawnClass = AAbHero::StaticClass();
	PlayerControllerClass = AAbPlayerController::StaticClass();
	HUDClass = nullptr;
	bStartPlayersAsSpectators = false;
}

void AAbGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	// A returning session, for example pressing Play twice in the editor, always starts at the title.
	if (const UAbHost* Host = UAbHost::Get(this)) { if (Host->Ready()) { Host->Core().Game.phase = ab::Phase::Title; Host->Core().Screens.Home(ab::Page::Title); } }
}

APawn* AAbGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	const UAbHost* Host = UAbHost::Get(this);
	const FVector At = Host && Host->Ready() ? AbTo::Vec(Host->Core().Map.start) + FVector(0.0, 0.0, 100.0) : FVector(0.0, 0.0, 5000.0);
	FActorSpawnParameters Params;
	Params.Instigator = GetInstigator();
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return GetWorld()->SpawnActor<APawn>(GetDefaultPawnClassForController(NewPlayer), FTransform(At), Params);
}

void AAbGameMode::StartPlay()
{
	if (!TActorIterator<AAbStage>(GetWorld())) { GetWorld()->SpawnActor<AAbStage>(); }
	Super::StartPlay();
}
