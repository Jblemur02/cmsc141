#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "AbData.generated.h"

class UAnimMontage;
class UDataLayerAsset;
class UMaterialParameterCollection;
class UMaterialInterface;
class UNiagaraSystem;
class USoundWave;
class UStaticMesh;
class UTexture2D;

/** Timing and feel. Edit the asset and press Play: no recompile needed. */
UCLASS(BlueprintType)
class AFTERBELL_API UAbTuning : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float InputBuffer = 0.120f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float ParryWindow = 0.150f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float DodgeInvuln = 0.180f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float GuardBreakStagger = 0.70f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") int32 MaxCharges = 3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float AwakenTime = 8.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float PincerTime = 0.300f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float BlueShiftMax = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float HitStopLight = 0.045f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float HitStopHeavy = 0.085f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float HitStopParry = 0.075f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float HeroHealth = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float HeroGuard = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float GuardRegen = 22.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float GuardRegenDelay = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") int32 HealCharges = 4;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float HealAmount = 45.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float HalfDrawWindow = 0.090f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float DodgeDistance = 420.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float ParryGrace = 0.090f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float GlintLead = 0.30f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float PerfectDodge = 0.130f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float PerfectInvuln = 0.30f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float PerfectGuard = 0.20f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float LagTime = 0.80f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float LagBossTime = 0.50f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float LagPace = 0.25f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float AnswerTime = 1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float AnswerBite = 1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float RollDistance = 620.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float RollTime = 0.62f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float RollInvuln = 0.42f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float RollRest = 0.15f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float RollPress = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float RollBreath = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float OpenTime = 0.90f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float OpenBossTime = 0.60f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float RiposteReach = 400.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float RiposteBite = 2.6f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float RiposteBossBite = 1.8f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float RiposteGuard = 3.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float RiposteKill = 0.34f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float HitStopRiposte = 0.110f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float BossHealth = 2.2f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float BossPosture = 1.6f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float BossPause = 0.85f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float RunSpeed = 560.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float SprintSpeed = 900.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float SprintAccel = 1500.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float JumpSpeed = 640.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float Gravity = 1650.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float JumpBuffer = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float EdgeGrace = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float GripSeconds = 12.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float WallRunSeconds = 2.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float WallRunSpeed = 820.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float AirDashSpeed = 1900.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float AirDashTime = 0.20f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float CloudWalkTime = 3.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float CloudWalkSpeed = 1000.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float ClimbSpeed = 210.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float ShimmySpeed = 190.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float SlideTime = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float SlideSpeed = 1050.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera") float CamDistance = 420.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera") float CamPivot = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera") float CamVerticalFov = 62.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera") float CamSpeedFov = 6.f;
	void Apply() const;
	void Fill();
};

USTRUCT(BlueprintType)
struct FAbStrikeWindow
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack") float Start = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack") float End = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack") float Damage = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack") float GuardDamage = 0.f;
};

/**
 * One attack. The rules know it by Id. When a montage is set, its "Afterbell Hit Window" notify states replace the
 * window times here, so the animation decides when a blow can land.
 */
UCLASS(BlueprintType)
class AFTERBELL_API UAbAttack : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Attack") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack") float Length = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack") float ChainAt = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack") float CancelAt = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack") float Lunge = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack") TArray<FAbStrikeWindow> Windows;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Presentation") TObjectPtr<UAnimMontage> Montage;
	void Apply() const;
};

/** What a weapon becomes when it awakens. */
UCLASS(BlueprintType)
class AFTERBELL_API UAbTransformation : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Transformation") FName Weapon;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Transformation") FText Name;
	/** Optional extra effect at the grip while awake. The built-in effects always play. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Presentation") TObjectPtr<UNiagaraSystem> Effect;
};

UCLASS(BlueprintType)
class AFTERBELL_API UAbWeapon : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Weapon") FName Id;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Weapon") FText Name;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Weapon") FText Description;
	/** Light one to three, heavy, finisher, plunge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon") TArray<TObjectPtr<UAbAttack>> Attacks;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon") TObjectPtr<UAbTransformation> Transformation;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon") float FirstModifier = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon") float SecondModifier = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon") int32 TrialGoal = 3;
	void Apply(int32 Index) const;
};

/** A boss or an ordinary foe. */
UCLASS(BlueprintType)
class AFTERBELL_API UAbFoe : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Foe") FName Id;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Foe") FText Name;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Foe") bool bBoss = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Foe") float Health = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Foe") float Guard = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Foe") float Speed = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Foe") float PreferredRange = 200.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Foe") float PauseBetweenAttacks = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Foe") TArray<TObjectPtr<UAbAttack>> Attacks;
	void Apply(int32 Index) const;
};

USTRUCT(BlueprintType)
struct FAbEncounterRow
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Encounter") FName Id;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Encounter") FText Name;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter") FVector Location = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter") float Radius = 1400.f;
	/** Names from the foe table: watchman, halberdier, slinger, chanter, hound, bulwark, veiled, husk, singer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter") TArray<FName> Foes;
};
UCLASS(BlueprintType)
class AFTERBELL_API UAbEncounters : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter", meta=(TitleProperty="Id")) TArray<FAbEncounterRow> Rows;
};

USTRUCT(BlueprintType)
struct FAbSkillNode
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skill") FName Id;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skill") FName School;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skill") int32 Tier = 1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skill") bool bAbility = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skill") FText Name;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skill") FText Effect;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skill") FText Gate;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skill") FVector2D Position = FVector2D::ZeroVector;
	/** Neighbours by Id. "origin" is the free centre. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skill") TArray<FName> Links;
};
/** The imported progression graph. Saves refer to nodes by Id, never by position in this list. */
UCLASS(BlueprintType)
class AFTERBELL_API UAbSkillMap : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skill", meta=(TitleProperty="Id")) TArray<FAbSkillNode> Nodes;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Skill") int32 LinkCount = 0;
	/** The supplied file, unchanged. The rules read this copy, so the packaged game needs no loose file. */
	UPROPERTY() FString Source;
	/** Reads and validates the file. Fails with a reason unless it has 1,200 nodes, 738 links on each of the two charts, a free origin and only known gates. */
	bool Import(const FString& Json, FString& OutError);
};

USTRUCT(BlueprintType)
struct FAbRegionLook
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look") FLinearColor Sun = FLinearColor(1.f, 0.72f, 0.45f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look") float SunLux = 7.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look") float SunPitch = -14.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look") float SunYaw = 140.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look") FLinearColor Fog = FLinearColor(0.42f, 0.30f, 0.22f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look") float FogDensity = 0.012f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look") float SkyBrightness = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look") float Warmth = 6500.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sky") FLinearColor SkyTop = FLinearColor(0.44f, 0.50f, 0.53f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sky") FLinearColor SkyLow = FLinearColor(0.62f, 0.68f, 0.70f);
	/** Light round the place where the sun hides behind the clouds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sky") FLinearColor SkyGlow = FLinearColor(0.10f, 0.10f, 0.09f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather") float Wet = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather") float Puddle = 0.7f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather") float Rain = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather") float Snow = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather") float Wind = 0.5f;
};
UCLASS(BlueprintType)
class AFTERBELL_API UAbPresentation : public UDataAsset
{
	GENERATED_BODY()
public:
	/** Crownreach, Cedar Vale, Drowned Harbor, Ash Steps, White Crown, Hanging Court. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look") TArray<FAbRegionLook> Regions;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Look") float FadeSeconds = 5.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") float HearingRange = 4500.f;
	/** Optional Niagara systems played on top of the built-in effects. Keys are combat event names such as EchoSpawn, Parry or AwakenStart. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Effects") TMap<FName, TObjectPtr<UNiagaraSystem>> Extra;
	void Fill();
};

/** Every asset the game needs, held by real references so that nothing is lost in packaging. */
UCLASS(BlueprintType)
class AFTERBELL_API UAbCatalogue : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, Category="Rules") TObjectPtr<UAbTuning> Tuning;
	UPROPERTY(EditAnywhere, Category="Rules") TObjectPtr<UAbSkillMap> Skills;
	UPROPERTY(EditAnywhere, Category="Rules") TArray<TObjectPtr<UAbWeapon>> Weapons;
	UPROPERTY(EditAnywhere, Category="Rules") TArray<TObjectPtr<UAbFoe>> Bosses;
	UPROPERTY(EditAnywhere, Category="Rules") TArray<TObjectPtr<UAbFoe>> Foes;
	UPROPERTY(EditAnywhere, Category="Rules") TObjectPtr<UAbEncounters> Encounters;
	UPROPERTY(EditAnywhere, Category="Presentation") TObjectPtr<UAbPresentation> Presentation;

	UPROPERTY(VisibleAnywhere, Category="Baked") TArray<TObjectPtr<UStaticMesh>> Pieces;
	/** What each mesh was last made from, so that a repeat only makes what changed. */
	UPROPERTY() TMap<FName, uint32> Stamps;
	/** Shared numbers that every surface reads: rain, wetness, wind and the sky's colours. */
	UPROPERTY(EditAnywhere, Category="Baked") TObjectPtr<UMaterialParameterCollection> Weather;
	/** Sky, rain, snow. */
	UPROPERTY(EditAnywhere, Category="Baked") TArray<TObjectPtr<UMaterialInterface>> SkyMaterials;
	UPROPERTY(VisibleAnywhere, Category="Baked") TObjectPtr<UStaticMesh> SkyDome;
	/** Rain, snow. */
	UPROPERTY(VisibleAnywhere, Category="Baked") TArray<TObjectPtr<UStaticMesh>> Falling;
	/** Figure parts, one row of joints per look. Empty where a figure has no such part. */
	UPROPERTY(VisibleAnywhere, Category="Baked") TArray<TObjectPtr<UStaticMesh>> Joints;
	/** Modelled bodies, one per look. Empty for a look that is built from its joints. */
	UPROPERTY(VisibleAnywhere, Category="Baked") TArray<TObjectPtr<USkeletalMesh>> Bodies;
	/** What Ren can wear, one row of head, arms, feet and chest per set. Loaded when it is put on. */
	UPROPERTY(VisibleAnywhere, Category="Baked") TArray<TSoftObjectPtr<USkeletalMesh>> Armor;
	UPROPERTY(VisibleAnywhere, Category="Baked") TArray<TObjectPtr<UStaticMesh>> Gear;
	UPROPERTY(VisibleAnywhere, Category="Baked") TArray<TSoftObjectPtr<UStaticMesh>> Land;
	UPROPERTY(VisibleAnywhere, Category="Baked") TArray<TSoftObjectPtr<UStaticMesh>> Water;
	UPROPERTY(VisibleAnywhere, Category="Baked") TObjectPtr<UStaticMesh> FarLand;
	UPROPERTY(EditAnywhere, Category="Baked") TArray<TObjectPtr<UMaterialInterface>> KitMaterials;
	UPROPERTY(EditAnywhere, Category="Baked") TArray<TObjectPtr<UMaterialInterface>> BodyMaterials;
	/** Echo, Gold, Violet, Pale. */
	UPROPERTY(EditAnywhere, Category="Baked") TArray<TObjectPtr<UMaterialInterface>> VeilMaterials;
	/** Glow, Streak, Smoke. */
	UPROPERTY(EditAnywhere, Category="Baked") TArray<TObjectPtr<UMaterialInterface>> EffectMaterials;
	UPROPERTY(EditAnywhere, Category="Baked") TObjectPtr<UMaterialInterface> LandMaterial;
	UPROPERTY(EditAnywhere, Category="Baked") TArray<TObjectPtr<USoundWave>> Sounds;
	UPROPERTY(VisibleAnywhere, Category="Baked") TObjectPtr<UTexture2D> MapPicture;
	UPROPERTY(EditAnywhere, Category="World") TArray<TObjectPtr<UDataLayerAsset>> Layers;

	/** Writes the designer data into the rules. Called once before a game is set up. */
	void Apply() const;
};

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Afterbell"))
class AFTERBELL_API UAbSettings : public UDeveloperSettings
{
	GENERATED_BODY()
public:
	UPROPERTY(Config, EditAnywhere, Category="Afterbell") TSoftObjectPtr<UAbCatalogue> Catalogue;
};
