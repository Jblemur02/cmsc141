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
	T.parryGrace = ParryGrace;
	T.glintLead = GlintLead;
	T.perfectDodge = PerfectDodge;
	T.perfectInvuln = PerfectInvuln;
	T.perfectGuard = PerfectGuard;
	T.lagTime = LagTime;
	T.lagBossTime = LagBossTime;
	T.lagPace = LagPace;
	T.answerTime = AnswerTime;
	T.answerBite = AnswerBite;
	T.rollDistance = RollDistance;
	T.rollTime = RollTime;
	T.rollInvuln = RollInvuln;
	T.rollRest = RollRest;
	T.rollPress = RollPress;
	T.rollBreath = RollBreath;
	T.openTime = OpenTime;
	T.openBossTime = OpenBossTime;
	T.riposteReach = RiposteReach;
	T.riposteBite = RiposteBite;
	T.riposteBossBite = RiposteBossBite;
	T.riposteGuard = RiposteGuard;
	T.riposteKill = RiposteKill;
	T.hitStopRiposte = HitStopRiposte;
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
	ParryGrace = T.parryGrace;
	GlintLead = T.glintLead;
	PerfectDodge = T.perfectDodge;
	PerfectInvuln = T.perfectInvuln;
	PerfectGuard = T.perfectGuard;
	LagTime = T.lagTime;
	LagBossTime = T.lagBossTime;
	LagPace = T.lagPace;
	AnswerTime = T.answerTime;
	AnswerBite = T.answerBite;
	RollDistance = T.rollDistance;
	RollTime = T.rollTime;
	RollInvuln = T.rollInvuln;
	RollRest = T.rollRest;
	RollPress = T.rollPress;
	RollBreath = T.rollBreath;
	OpenTime = T.openTime;
	OpenBossTime = T.openBossTime;
	RiposteReach = T.riposteReach;
	RiposteBite = T.riposteBite;
	RiposteBossBite = T.riposteBossBite;
	RiposteGuard = T.riposteGuard;
	RiposteKill = T.riposteKill;
	HitStopRiposte = T.hitStopRiposte;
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
	struct FSky { FLinearColor Top, Low, Glow; };
	struct FAir { float Wet, Puddle, Rain, Snow, Wind; };
	const auto Set = [this](ab::Region R, FLinearColor Sun, float Lux, float Pitch, float Yaw, FLinearColor Fog, float Density, float Sky, float Warm, const FSky& S, const FAir& A)
	{
		FAbRegionLook& L = Regions[static_cast<int32>(R)];
		L.Sun = Sun; L.SunLux = Lux; L.SunPitch = Pitch; L.SunYaw = Yaw; L.Fog = Fog; L.FogDensity = Density; L.SkyBrightness = Sky; L.Warmth = Warm;
		L.SkyTop = S.Top; L.SkyLow = S.Low; L.SkyGlow = S.Glow; L.Wet = A.Wet; L.Puddle = A.Puddle; L.Rain = A.Rain; L.Snow = A.Snow; L.Wind = A.Wind;
	};
	using C = FLinearColor;
	// Rain over the capital, mist in the cedars, a drowned grey coast, embers under ash cloud, snowlight, and a clear cold evening above the clouds.
	Set(ab::Region::Crownreach, C(0.84f, 0.93f, 1.f), 1.5f, -34.f, 130.f, C(0.33f, 0.39f, 0.415f), 0.019f, 1.05f, 6700.f, {C(0.37f, 0.43f, 0.46f), C(0.60f, 0.67f, 0.69f), C(0.12f, 0.12f, 0.11f)}, {0.95f, 0.85f, 1.f, 0.f, 0.45f});
	Set(ab::Region::CedarVale, C(1.f, 0.95f, 0.84f), 2.2f, -30.f, 118.f, C(0.36f, 0.42f, 0.38f), 0.026f, 1.f, 6600.f, {C(0.38f, 0.44f, 0.43f), C(0.62f, 0.67f, 0.61f), C(0.40f, 0.34f, 0.22f)}, {0.65f, 0.45f, 0.f, 0.f, 0.35f});
	Set(ab::Region::DrownedHarbor, C(0.80f, 0.91f, 1.f), 1.2f, -24.f, 150.f, C(0.27f, 0.34f, 0.37f), 0.028f, 0.95f, 7000.f, {C(0.27f, 0.33f, 0.36f), C(0.48f, 0.56f, 0.58f), C(0.09f, 0.10f, 0.10f)}, {1.f, 1.f, 0.7f, 0.f, 0.9f});
	Set(ab::Region::AshSteps, C(1.f, 0.55f, 0.32f), 4.6f, -16.f, 160.f, C(0.30f, 0.17f, 0.11f), 0.026f, 1.7f, 6200.f, {C(0.15f, 0.12f, 0.12f), C(0.42f, 0.27f, 0.20f), C(0.90f, 0.34f, 0.12f)}, {0.15f, 0.f, 0.f, 0.f, 0.7f});
	Set(ab::Region::WhiteCrown, C(0.88f, 0.94f, 1.f), 2.6f, -26.f, 105.f, C(0.52f, 0.59f, 0.66f), 0.020f, 1.f, 7000.f, {C(0.46f, 0.55f, 0.64f), C(0.74f, 0.80f, 0.86f), C(0.30f, 0.30f, 0.28f)}, {0.30f, 0.f, 0.f, 1.f, 0.8f});
	Set(ab::Region::HangingCourt, C(1.f, 0.72f, 0.48f), 4.2f, -9.f, 135.f, C(0.46f, 0.40f, 0.42f), 0.008f, 1.5f, 6400.f, {C(0.17f, 0.25f, 0.42f), C(0.72f, 0.54f, 0.46f), C(1.90f, 1.05f, 0.50f)}, {0.20f, 0.10f, 0.f, 0.f, 0.6f});
	// Across the strait: warm marsh haze at dusk, a white sky over salt, slate and dust, blossom light, hard sun on the sea, and the still grey lake.
	Set(ab::Region::ReedDelta, C(1.f, 0.80f, 0.56f), 2.6f, -14.f, 95.f, C(0.44f, 0.42f, 0.36f), 0.024f, 1.05f, 6400.f, {C(0.36f, 0.42f, 0.48f), C(0.78f, 0.68f, 0.52f), C(0.90f, 0.56f, 0.26f)}, {0.70f, 0.55f, 0.f, 0.f, 0.40f});
	Set(ab::Region::OchreExpanse, C(1.f, 0.90f, 0.72f), 6.5f, -48.f, 140.f, C(0.62f, 0.50f, 0.36f), 0.012f, 1.25f, 5900.f, {C(0.34f, 0.46f, 0.60f), C(0.84f, 0.72f, 0.54f), C(0.70f, 0.50f, 0.28f)}, {0.f, 0.f, 0.f, 0.f, 0.80f});
	Set(ab::Region::BasaltMarch, C(0.92f, 0.94f, 1.f), 2.0f, -36.f, 120.f, C(0.28f, 0.30f, 0.33f), 0.020f, 1.f, 6900.f, {C(0.25f, 0.29f, 0.34f), C(0.50f, 0.52f, 0.54f), C(0.16f, 0.14f, 0.12f)}, {0.35f, 0.15f, 0.f, 0.f, 0.65f});
	Set(ab::Region::OrchardOfNames, C(1.f, 0.88f, 0.84f), 3.0f, -28.f, 110.f, C(0.50f, 0.44f, 0.46f), 0.018f, 1.1f, 6500.f, {C(0.46f, 0.52f, 0.62f), C(0.82f, 0.74f, 0.74f), C(0.60f, 0.40f, 0.36f)}, {0.40f, 0.20f, 0.f, 0.f, 0.35f});
	Set(ab::Region::MirrorCoast, C(1.f, 0.96f, 0.88f), 7.0f, -40.f, 75.f, C(0.52f, 0.60f, 0.66f), 0.010f, 1.2f, 6200.f, {C(0.22f, 0.42f, 0.62f), C(0.76f, 0.84f, 0.88f), C(0.80f, 0.70f, 0.50f)}, {0.30f, 0.20f, 0.f, 0.f, 0.85f});
	Set(ab::Region::StillwaterReach, C(0.86f, 0.90f, 1.f), 1.4f, -20.f, 100.f, C(0.40f, 0.44f, 0.48f), 0.030f, 1.f, 7100.f, {C(0.38f, 0.43f, 0.48f), C(0.64f, 0.68f, 0.71f), C(0.20f, 0.20f, 0.20f)}, {0.70f, 0.60f, 0.f, 0.f, 0.10f});
}

void UAbCatalogue::Apply() const
{
	if (Tuning) { Tuning->Apply(); }
	for (int32 I = 0; I < Weapons.Num(); ++I) { if (Weapons[I]) { Weapons[I]->Apply(I); } }
	for (int32 I = 0; I < Bosses.Num(); ++I) { if (Bosses[I]) { Bosses[I]->Apply(I); } }
	for (int32 I = 0; I < Foes.Num(); ++I) { if (Foes[I]) { Foes[I]->Apply(I); } }
}
