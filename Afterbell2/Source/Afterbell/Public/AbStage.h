#pragma once
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "AbData.h"
#include "ab/Sound.h"
#include "ab/World.h"
#include "AbStage.generated.h"

class AAbStage;
class AAbTile;
class UAbBodyMesh;
class USkeletalMesh;
class UAbCatalogue;
class UAbHost;
class UAudioComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UPostProcessComponent;
class UProceduralMeshComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class USoundAttenuation;
class UStaticMesh;
class UStaticMeshComponent;
class UVolumetricCloudComponent;

/** Runs after the camera is final, so effects face it and the interface lines up with the picture. */
UCLASS()
class UAbLateTick : public UActorComponent
{
	GENERATED_BODY()
public:
	UAbLateTick();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
};

/**
 * Shows what the rules decided: figures, loose models, cloth, effects, sound, sky and weather mood, and the state of world layers.
 * One per map. The setup script places it, and the game mode adds one if a map has none.
 */
UCLASS()
class AFTERBELL_API AAbStage : public AActor
{
	GENERATED_BODY()
public:
	AAbStage();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	void Late(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category="Sky") TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY(VisibleAnywhere, Category="Sky") TObjectPtr<USkyAtmosphereComponent> Air;
	UPROPERTY(VisibleAnywhere, Category="Sky") TObjectPtr<USkyLightComponent> Sky;
	UPROPERTY(VisibleAnywhere, Category="Sky") TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY(VisibleAnywhere, Category="Sky") TObjectPtr<UVolumetricCloudComponent> Clouds;
	UPROPERTY(VisibleAnywhere, Category="Sky") TObjectPtr<UPostProcessComponent> Grade;
	/** A low, coarse copy of the whole land that never unloads, so distance is never empty. */
	UPROPERTY(VisibleAnywhere, Category="World") TObjectPtr<UStaticMeshComponent> FarLand;

private:
	struct FDoll
	{
		int32 Key = 0, Look = -1, Main = -1, Off = -1, Falls = 0;
		uint8 Veil = 255;
		float Fade = -1.f;
		bool bHalo = false, bShadow = true, bSeen = false, bAsleep = false;
		UAbBodyMesh* Skin = nullptr;              // the modelled body, if this look has one
		UAbBodyMesh* Worn[4] = {};                // what it wears on head, arms, feet and chest
		int8 Dress[4] = {-1, -1, -1, -1}, Fitting[4] = {};
		TArray<UStaticMeshComponent*> Parts;      // one per joint, then main hand, off hand, halo
	};
	struct FProp { int32 Key = 0, Mesh = -1; bool bGear = false, bSeen = false, bAsleep = false; uint8 Veil = 255; UStaticMeshComponent* Shape = nullptr; };
	struct FLoop { TObjectPtr<UAudioComponent>* Voice = nullptr; int32 Sound = -1; float Volume = 0.f; bool bSecond = false; };

	UStaticMeshComponent* Take(UStaticMesh* Mesh, uint8 Veil, bool bShadow);
	void Give(UStaticMeshComponent* Shape);
	UAbBodyMesh* TakeBody(USkeletalMesh* Mesh, uint8 Veil, bool bShadow);
	void GiveBody(UAbBodyMesh* Shape);
	void Dolls();
	void Props();
	/** A weapon that is put away stops glowing, and wakes when it is drawn. This and the next two in AbStageThin.cpp */
	void Lull(UStaticMeshComponent* Shape, bool bAsleep) const;
	/** The bow in Ren's hand, bent as far as it is drawn. */
	void Bend();
	/** Posts and signs between the camera and Ren are shown by a stand-in that can thin out. */
	void Thin();
	void Cloth();
	void Weave(UProceduralMeshComponent* Sheet, int32& Had, const ab::MeshPart& Part, UMaterialInterface* Look);
	/** Skirts, sashes and tails that hang from armor. */
	void Drapery();
	void Storm();
	void Cues();
	void Mood(float DeltaSeconds);
	void Weather(const FAbRegionLook& L, const FVector& Eye, float K);
	void Mountains();
	void Dressing(const FVector& Eye);
	void Lamps(const FVector& Eye, float DeltaSeconds);
	void Loops(float DeltaSeconds);
	void Loop(FLoop& Channel, int32 Sound, float Volume, float DeltaSeconds, float Rate);
	void Play(const ab::Heard& Heard, const FVector& At);
	void Fallback();
	float Volume(bool bMusic) const;

	UPROPERTY() TObjectPtr<UAbHost> Host;
	UPROPERTY() TObjectPtr<const UAbCatalogue> Book;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Scarves;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Reins;
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Hung;  // one for each fabric that is in sight
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Stave;
	UPROPERTY() TObjectPtr<UPointLightComponent> Spark;            // lightning
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sprites;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pool;     // every shape ever made, so none is collected
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Voices;
	UPROPERTY() TObjectPtr<USoundAttenuation> Falloff;
	TArray<UStaticMeshComponent*> Spare;
	UPROPERTY() TArray<TObjectPtr<UAbBodyMesh>> Skins;
	TArray<UAbBodyMesh*> SpareSkins;
	TArray<FDoll> Cast_;
	TArray<FProp> Loose;
	struct FThin { int32 Item = -1, Instance = -1; TWeakObjectPtr<AAbTile> Tile; UStaticMeshComponent* Shape = nullptr; bool bSeen = false; };
	TArray<FThin> Thinned;
	int32 StaveTurn = -1, StaveGear = -1, StaveParts = 0;
	FLoop Ambience, Music, Rush;
	static constexpr int32 Fabrics = 8;
	int32 ScarfPoints = 0, ReinPoints = 0, HungPoints[Fabrics] = {};
	bool bSpritesReady = false;
	float Tide = 0.f;
	// The light itself keeps only 8 bits a channel, too coarse to fade in small steps.
	FLinearColor SunTint = FLinearColor::White;
	FLinearColor Tint = FLinearColor(0.40f, 0.27f, 0.19f);
	/** The painted sky, then rain and snow. All three follow the camera. */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Heaven;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Ground;   // every set of small things ever made
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lights;
	struct FPatch { FIntPoint At; TArray<UInstancedStaticMeshComponent*> Sets; };
	/** Post is the lamp's place in the rules, when it is one that a keeper lights. */
	struct FLamp { FVector Pos; float Reach = 0.f; bool bRed = true, bSoul = false; uint8 Layer = 0; int32 Post = -1; };
	static constexpr int32 Carried = 4;    // the last lamps of the list walk about in somebody's hand
	struct FBulb { int32 Lamp = -1; float Power = 0.f; bool bKeep = false; };
	TArray<UInstancedStaticMeshComponent*> SpareGround;
	TArray<FPatch> Patches;
	TArray<FLamp> AllLamps;
	TArray<FBulb> Bulbs;
	std::vector<ab::Placement> Laid;
	FAbRegionLook Now;              // the weather as it stands now, on its way to the region's own
	float Shelter = 0.f, LampClock = 0.f, SkyPower = 1.f;
	TSet<int32> Built;               // squares made by the fallback, as layer * 1024 + index
};
