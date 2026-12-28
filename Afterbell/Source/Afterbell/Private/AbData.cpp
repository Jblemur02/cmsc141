#include "AbData.h"
#include "AbConvert.h"
#include "AbHitWindow.h"
#include "Animation/AnimMontage.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraSystem.h"
#include "Sound/SoundWave.h"
#include "WorldPartition/DataLayer/DataLayerAsset.h"
#include "ab/Skills.h"
#include "ab/Tables.h"

void UAbTuning::Apply() const
{
	ab::Tuning& T = ab::Tune();
	T.inputBuffer = InputBuffer;
	T.parryWindow = ParryWindow;
	T.dodgeInvuln = DodgeInvuln;
	T.guardBreakStagger = GuardBreakStagger;
	T.maxCharges = MaxCharges;
	T.awakenTime = AwakenTime;
	T.pincerTime = PincerTime;
	T.blueShiftMax = BlueShiftMax;
	T.hitStopLight = HitStopLight;
	T.hitStopHeavy = HitStopHeavy;
	T.hitStopParry = HitStopParry;
	T.heroHealth = HeroHealth;
	T.heroGuard = HeroGuard;
	T.guardRegen = GuardRegen;
	T.guardRegenDelay = GuardRegenDelay;
	T.healCharges = HealCharges;
	T.healAmount = HealAmount;
	T.halfDrawWindow = HalfDrawWindow;
	T.dodgeDistance = DodgeDistance;
	T.bossHealth = BossHealth;
	T.bossPosture = BossPosture;
	T.bossPause = BossPause;
	T.runSpeed = RunSpeed;
	T.sprintSpeed = SprintSpeed;
	T.sprintAccel = SprintAccel;
	T.jumpSpeed = JumpSpeed;
	T.gravity = Gravity;
	T.jumpBuffer = JumpBuffer;
	T.edgeGrace = EdgeGrace;
	T.gripSeconds = GripSeconds;
	T.wallRunSeconds = WallRunSeconds;
	T.wallRunSpeed = WallRunSpeed;
	T.airDashSpeed = AirDashSpeed;
	T.airDashTime = AirDashTime;
	T.cloudWalkTime = CloudWalkTime;
	T.cloudWalkSpeed = CloudWalkSpeed;
	T.climbSpeed = ClimbSpeed;
	T.shimmySpeed = ShimmySpeed;
	T.slideTime = SlideTime;
	T.slideSpeed = SlideSpeed;
	T.camDistance = CamDistance;
	T.camPivot = CamPivot;
	T.camVerticalFov = CamVerticalFov;
	T.camSpeedFov = CamSpeedFov;
}
void UAbTuning::Fill()
{
	const ab::Tuning T;
	InputBuffer = T.inputBuffer;
	ParryWindow = T.parryWindow;
	DodgeInvuln = T.dodgeInvuln;
	GuardBreakStagger = T.guardBreakStagger;
	MaxCharges = T.maxCharges;
	AwakenTime = T.awakenTime;
	PincerTime = T.pincerTime;
	BlueShiftMax = T.blueShiftMax;
	HitStopLight = T.hitStopLight;
	HitStopHeavy = T.hitStopHeavy;
	HitStopParry = T.hitStopParry;
	HeroHealth = T.heroHealth;
	HeroGuard = T.heroGuard;
	GuardRegen = T.guardRegen;
	GuardRegenDelay = T.guardRegenDelay;
	HealCharges = T.healCharges;
	HealAmount = T.healAmount;
	HalfDrawWindow = T.halfDrawWindow;
	DodgeDistance = T.dodgeDistance;
	BossHealth = T.bossHealth;
	BossPosture = T.bossPosture;
	BossPause = T.bossPause;
	RunSpeed = T.runSpeed;
	SprintSpeed = T.sprintSpeed;
	SprintAccel = T.sprintAccel;
	JumpSpeed = T.jumpSpeed;
	Gravity = T.gravity;
	JumpBuffer = T.jumpBuffer;
	EdgeGrace = T.edgeGrace;
	GripSeconds = T.gripSeconds;
	WallRunSeconds = T.wallRunSeconds;
	WallRunSpeed = T.wallRunSpeed;
	AirDashSpeed = T.airDashSpeed;
	AirDashTime = T.airDashTime;
	CloudWalkTime = T.cloudWalkTime;
	CloudWalkSpeed = T.cloudWalkSpeed;
	ClimbSpeed = T.climbSpeed;
	ShimmySpeed = T.shimmySpeed;
	SlideTime = T.slideTime;
	SlideSpeed = T.slideSpeed;
	CamDistance = T.camDistance;
	CamPivot = T.camPivot;
	CamVerticalFov = T.camVerticalFov;
	CamSpeedFov = T.camSpeedFov;
}

void UAbAttack::Apply() const
{
	const std::string Key = AbFrom::Str(Id.ToString());
	for (ab::Move* M : ab::AllMoves())
	{
		if (Key != M->id) { continue; }
		M->total = FMath::Max(Length, 0.05f); M->chainAt = ChainAt; M->cancelAt = CancelAt; M->lunge = Lunge;
		TArray<FAbStrikeWindow> Use = Windows;
		if (Montage)
		{
			// The animation is the authority on time. Damage still comes from the list above.
			TArray<FFloatRange> Marks;
			UAbHitWindow::Collect(Montage, Marks);
			if (Marks.Num() == Use.Num()) { for (int32 I = 0; I < Use.Num(); ++I) { Use[I].Start = Marks[I].GetLowerBoundValue(); Use[I].End = Marks[I].GetUpperBoundValue(); } }
			else { UE_LOG(LogAfterbell, Warning, TEXT("%s has %d hit windows but its montage marks %d. The montage is ignored for timing."), *GetName(), Use.Num(), Marks.Num()); }
		}
		for (int32 I = 0; I < Use.Num() && I < static_cast<int32>(M->strikes.size()); ++I)
		{
			ab::Strike& S = M->strikes[static_cast<size_t>(I)];
			S.t0 = FMath::Max(Use[I].Start, 0.f); S.t1 = FMath::Max(Use[I].End, S.t0 + 0.01f); S.damage = Use[I].Damage; S.guard = Use[I].GuardDamage;
		}
		return;
	}
	UE_LOG(LogAfterbell, Warning, TEXT("%s: the rules have no attack called %s"), *GetName(), *Id.ToString());
}

void UAbWeapon::Apply(int32 Index) const
{
	if (Index < 0 || Index >= ab::kWeapons) { return; }
	ab::WeaponDef& W = ab::EditWeapon(static_cast<ab::Weapon>(Index));
	W.mods[0].value = FirstModifier; W.mods[1].value = SecondModifier; W.trialGoal = FMath::Max(TrialGoal, 1);
	for (const UAbAttack* A : Attacks) { if (A) { A->Apply(); } }
}

void UAbFoe::Apply(int32 Index) const
{
	if (bBoss && Index >= 0 && Index < ab::kBosses)
	{
		ab::BossDef& B = ab::EditBoss(static_cast<ab::Boss>(Index));
		B.health = Health; B.guard = Guard; B.speed = Speed; B.preferred = PreferredRange; B.pause = PauseBetweenAttacks;
	}
	else if (!bBoss && Index >= 0 && Index < static_cast<int32>(ab::Foe::Count))
	{
		ab::FoeDef& F = ab::EditFoe(static_cast<ab::Foe>(Index));
		F.health = Health; F.guard = Guard; F.speed = Speed; F.preferred = PreferredRange; F.pause = PauseBetweenAttacks;
	}
	for (const UAbAttack* A : Attacks) { if (A) { A->Apply(); } }
}

bool UAbSkillMap::Import(const FString& Json, FString& OutError)
{
	ab::SkillGraph Graph;
	std::string Error;
	if (!Graph.Load(AbFrom::Str(Json), Error)) { OutError = AbTo::Str(Error); return false; }
	Nodes.Reset(static_cast<int32>(Graph.Nodes().size()));
	for (const ab::SkillNode& N : Graph.Nodes())
	{
		FAbSkillNode& Out = Nodes.AddDefaulted_GetRef();
		Out.Id = AbTo::Name(N.id); Out.School = AbTo::Name(Graph.Info(N.school).name); Out.Tier = N.tier; Out.bAbility = N.isAbility;
		Out.Name = FText::FromString(AbTo::Str(N.name)); Out.Effect = FText::FromString(AbTo::Str(N.effect)); Out.Gate = FText::FromString(AbTo::Str(N.gateText));
		Out.Position = FVector2D(N.x, N.y);
		for (const int L : N.links) { Out.Links.Add(L == ab::kOrigin ? FName(TEXT("origin")) : AbTo::Name(Graph.At(L).id)); }
	}
	LinkCount = static_cast<int32>(Graph.Edges().size());
	Source = Json;
	return true;
}

void UAbPresentation::Fill()
{
	Regions.SetNum(ab::kRegions);
	const auto Set = [this](ab::Region R, FLinearColor Sun, float Lux, float Pitch, float Yaw, FLinearColor Fog, float Density, float Sky, float Warm)
	{
		FAbRegionLook& L = Regions[static_cast<int32>(R)];
		L.Sun = Sun; L.SunLux = Lux; L.SunPitch = Pitch; L.SunYaw = Yaw; L.Fog = Fog; L.FogDensity = Density; L.SkyBrightness = Sky; L.Warmth = Warm;
	};
	Set(ab::Region::Crownreach, FLinearColor(1.f, 0.66f, 0.36f), 7.f, -13.f, 130.f, FLinearColor(0.40f, 0.27f, 0.19f), 0.010f, 1.f, 6200.f);
	Set(ab::Region::CedarVale, FLinearColor(1.f, 0.82f, 0.56f), 6.f, -24.f, 118.f, FLinearColor(0.24f, 0.31f, 0.27f), 0.020f, 1.f, 6700.f);
	Set(ab::Region::DrownedHarbor, FLinearColor(0.92f, 0.72f, 0.58f), 4.5f, -9.f, 150.f, FLinearColor(0.20f, 0.29f, 0.32f), 0.022f, 0.9f, 7100.f);
	Set(ab::Region::AshSteps, FLinearColor(1.f, 0.48f, 0.26f), 4.f, -11.f, 160.f, FLinearColor(0.23f, 0.13f, 0.10f), 0.026f, 0.7f, 5600.f);
	Set(ab::Region::WhiteCrown, FLinearColor(0.86f, 0.90f, 1.f), 8.f, -18.f, 105.f, FLinearColor(0.46f, 0.52f, 0.60f), 0.018f, 1.2f, 7600.f);
	Set(ab::Region::HangingCourt, FLinearColor(1.f, 0.74f, 0.52f), 8.5f, -8.f, 135.f, FLinearColor(0.50f, 0.36f, 0.34f), 0.006f, 1.2f, 6400.f);
}

void UAbCatalogue::Apply() const
{
	if (Tuning) { Tuning->Apply(); }
	for (int32 I = 0; I < Weapons.Num(); ++I) { if (Weapons[I]) { Weapons[I]->Apply(I); } }
	for (int32 I = 0; I < Bosses.Num(); ++I) { if (Bosses[I]) { Bosses[I]->Apply(I); } }
	for (int32 I = 0; I < Foes.Num(); ++I) { if (Foes[I]) { Foes[I]->Apply(I); } }
}
