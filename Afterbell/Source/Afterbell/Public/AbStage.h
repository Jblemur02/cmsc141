#pragma once
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "ab/Sound.h"
#include "AbStage.generated.h"

class AAbStage;
class UAbCatalogue;
class UAbHost;
class UAudioComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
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
		bool bHalo = false, bShadow = true, bSeen = false;
		TArray<UStaticMeshComponent*> Parts;      // one per joint, then main hand, off hand, halo
	};
	struct FProp { int32 Key = 0, Mesh = -1; bool bGear = false, bSeen = false; uint8 Veil = 255; UStaticMeshComponent* Shape = nullptr; };
	struct FLoop { TObjectPtr<UAudioComponent>* Voice = nullptr; int32 Sound = -1; float Volume = 0.f; bool bSecond = false; };

	UStaticMeshComponent* Take(UStaticMesh* Mesh, uint8 Veil, bool bShadow);
	void Give(UStaticMeshComponent* Shape);
	void Dolls();
	void Props();
	void Cloth();
	void Cues();
	void Mood(float DeltaSeconds);
	void Loops(float DeltaSeconds);
	void Loop(FLoop& Channel, int32 Sound, float Volume, float DeltaSeconds, float Rate);
	void Play(const ab::Heard& Heard, const FVector& At);
	void Fallback();
	float Volume(bool bMusic) const;

	UPROPERTY() TObjectPtr<UAbHost> Host;
	UPROPERTY() TObjectPtr<const UAbCatalogue> Book;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Scarves;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sprites;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pool;     // every shape ever made, so none is collected
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Voices;
	UPROPERTY() TObjectPtr<USoundAttenuation> Falloff;
	TArray<UStaticMeshComponent*> Spare;
	TArray<FDoll> Cast_;
	TArray<FProp> Loose;
	FLoop Ambience, Music, Rush;
	int32 ScarfPoints = 0;
	bool bSpritesReady = false;
	float Tide = 0.f;
	// The light itself keeps only 8 bits a channel, too coarse to fade in small steps.
	FLinearColor SunTint = FLinearColor::White;
	FLinearColor Tint = FLinearColor(0.40f, 0.27f, 0.19f);
	TSet<int32> Built;               // squares made by the fallback, as layer * 1024 + index
};
