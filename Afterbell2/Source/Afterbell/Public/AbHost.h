#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ab/Cast.h"
#include "ab/Fx.h"
#include "ab/Screens.h"
#include "ab/Spar.h"
#include "AbHost.generated.h"

class AAbTile;
class AActor;
class UAbCatalogue;
class UAbSaves;
class UWorld;
struct FHitResult;

/**
 * What the rules can feel of the world. The generated city is answered by the rules' own collision model, which also works
 * where nothing has streamed in. Scenery placed by hand in the editor is found with engine traces, and the nearer one wins.
 */
class FAbProbe final : public ab::IWorldProbe
{
public:
	const ab::World* Map = nullptr;
	TWeakObjectPtr<UWorld> World;
	virtual ab::RayHit Ray(const ab::Vec3& A, const ab::Vec3& B) const override;
	virtual bool Free(const ab::Vec3& Feet, float Radius, float Height) const override;
	virtual float Ground(const ab::Vec3& From, float Drop) const override;
	virtual float Reach(const ab::Vec3& A, const ab::Vec3& B, float Radius) const override;
	/** Tags of whatever the hero stands on. */
	uint32 FloorTags(const FHitResult& Hit) const;
	static bool Ours(const FHitResult& Hit);
	static bool Ours(const AActor* Actor);
};

/** Everything that makes up a running game. */
struct FAbCore
{
	ab::World Map;
	ab::Game Game;
	ab::Cast Troupe;
	ab::Effects Fx;
	ab::Screens Screens;
	ab::Prefs Prefs;
	ab::Controls Controls;
	ab::Pad Pad;
	ab::Hands Hands;
	ab::UiInput Ui;
	ab::Spar Spar;                   // developers only
	FAbProbe Probe;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAbCombatEvent, FName, Event, FVector, Location);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAbSimple, FName, What);

/** Owns the rules for as long as the program runs, and connects them to the engine. */
UCLASS()
class AFTERBELL_API UAbHost : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	static UAbHost* Get(const UObject* Context);

	/** False when the baked data is missing. `Problem` then says what to do. */
	bool Ready() const { return bReady; }
	const FString& Problem() const { return Trouble; }
	FAbCore& Core() const { return *Data; }
	const UAbCatalogue* Catalogue() const { return Assets; }
	bool Hosted() const { return bHosted; }

	/** Called by the map when play begins, so probes trace the right world. */
	void Enter(UWorld* World);
	/** True while the game should stand still: menus, loading, no data. */
	bool Holding() const;
	/** One step of the rules. Called by the hero's movement component before it moves. */
	void Advance(float DeltaTime);
	/** After the picture is final: interface, requests, saves. */
	void Finish(float DeltaTime, float Aspect);
	/** Measures text for the interface. Set by the widget while it exists. */
	const ab::Canvas::Ruler* Ruler = nullptr;
	/** Set by a test to play instead of the player. Called every frame after the real input was read. */
	TFunction<void(FAbCore&)> Pilot;

	void Register(AAbTile* Tile);
	/** Height of the harbor tide, for the water material. */
	void SetTide(float Rise);
	void Unregister(AAbTile* Tile);
	bool HasTiles() const { return Tiles.Num() > 0; }
	/** The loaded square that holds this place, or nothing. */
	AAbTile* TileAt(const ab::Vec3& Pos, uint8 Layer) const;
	/** True once the ground around the hero has streamed in. */
	bool GroundReady() const { return bGroundReady; }
	/** After a long jump across the map: stand still until the new surroundings are there. */
	void AwaitGround() { bGroundReady = false; Waited = 0.f; }

	/** Fires for every combat event, for Blueprint listeners. Names match the rules: Parry, EchoHit, AwakenStart and so on. */
	UPROPERTY(BlueprintAssignable, Category="Afterbell") FAbCombatEvent OnCombat;
	/** NewGame, Loaded, Died, BossDown, Travel, Title. */
	UPROPERTY(BlueprintAssignable, Category="Afterbell") FAbSimple OnGame;

	UFUNCTION(BlueprintPure, Category="Afterbell") float HealthShare() const;
	UFUNCTION(BlueprintPure, Category="Afterbell") int32 Level() const;
	UFUNCTION(BlueprintPure, Category="Afterbell") bool HasTrophy(int32 Boss) const;
	UFUNCTION(BlueprintPure, Category="Afterbell") bool SkillOwned(FName Id) const;
	static const TCHAR* EventName(ab::Ev E);

private:
	void Serve(const ab::Request& R);
	void ApplyPrefs();
	void SaveNow();
	void SyncLayers();
	void Stream(float DeltaTime);

	TUniquePtr<FAbCore> Data;
	UPROPERTY() TObjectPtr<UAbCatalogue> Assets;
	UPROPERTY() TObjectPtr<UAbSaves> Saves;
	UPROPERTY() TObjectPtr<AActor> Scout;     // streams a travel destination before the hero gets there
	TSet<TWeakObjectPtr<AAbTile>> Tiles;
	TWeakObjectPtr<UWorld> Where;
	FString Trouble;
	bool bReady = false, bHosted = false, bGroundReady = false, bSlotsStale = false;
	uint32 LayerStamp = 0;
	float Waited = 0.f, Tide = 0.f;
};
