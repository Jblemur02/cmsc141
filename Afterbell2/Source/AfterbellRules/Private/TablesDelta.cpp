// Six guardians of the second shore and the arms they leave behind, as data. What the numbers cannot say is in DuelDelta.cpp.
#include "DuelDelta.h"

namespace ab
{
namespace
{
Strike DeltaArc(float t0, float t1, float a0, float a1, float reach, float dmg, float guard, int flags = 0, float push = 120.f)
{
	Strike s;
	s.t0 = t0; s.t1 = t1; s.a0 = a0; s.a1 = a1; s.reach = reach; s.damage = dmg; s.guard = guard;
	s.flags = static_cast<uint16_t>(flags); s.push = push;
	return s;
}
Strike DeltaThr(float t0, float t1, float len, float half, float dmg, float guard, int flags = 0, float push = 180.f)
{
	Strike s = DeltaArc(t0, t1, 0.f, 0.f, len, dmg, guard, flags | SF_Thrust, push);
	s.shape = Shape::Thrust; s.width = half;
	return s;
}
Strike DeltaRing(float t0, float t1, float r0, float r1, float dmg, float guard, int flags = SF_Low)
{
	Strike s = DeltaArc(t0, t1, 0.f, 0.f, r1, dmg, guard, flags, 320.f);
	s.shape = Shape::Ring; s.inner = r0; s.width = 70.f; s.z1 = 75.f;
	return s;
}
Strike DeltaDisc(float t0, float t1, float ahead, float r, float dmg, float guard, int flags = SF_Heavy, float push = 300.f)
{
	Strike s = DeltaArc(t0, t1, ahead, 0.f, r, dmg, guard, flags, push);
	s.shape = Shape::Disc;
	return s;
}
Strike DeltaShot(float t0, int n, float spread, float speed, float dmg, float guard, int flags = 0)
{
	Strike s = DeltaArc(t0, t0 + 0.02f, 0.f, 0.f, 3000.f, dmg, guard, flags, 80.f);
	s.shape = Shape::Shot; s.shots = n; s.spread = spread; s.speed = speed;
	return s;
}
/** The moment of a move whose effect is not a blow: the rules read its time and nobody is hurt by it. */
Strike DeltaMoment(float t0, float t1) { return DeltaDisc(t0, t1, 0.f, 1.f, 0.f, 0.f, SF_Spirit, 0.f); }
Move DeltaMv(const char* id, Clip clip, Cue cue, float total, float lunge, float turn, std::vector<Strike> s)
{
	Move m;
	m.id = id; m.clip = clip; m.cue = cue; m.total = total; m.chainAt = 0.f; m.cancelAt = 0.f; m.lunge = lunge; m.turn = turn; m.strikes = std::move(s);
	return m;
}
Move DeltaCut(const char* id, Clip clip, float total, float chainAt, float cancelAt, float lunge, std::vector<Strike> s)
{
	Move m = DeltaMv(id, clip, Cue::None, total, lunge, 300.f, std::move(s));
	m.chainAt = chainAt; m.cancelAt = cancelAt;
	return m;
}
void DeltaGuardian(std::vector<BossDef>& all, Boss who, const char* lesson, float health, float guard, float radius, float height, float speed, bool giant, float preferred, float pause, std::vector<BossMove> moves)
{
	BossDef& d = all[static_cast<size_t>(who)];
	d.lesson = lesson; d.health = health; d.guard = guard; d.radius = radius; d.height = height; d.speed = speed; d.giant = giant; d.preferred = preferred; d.pause = pause;
	d.moves = std::move(moves); d.built = true;
}
} // namespace

// A move with weight 0 is begun by its guardian's rule, never by chance.
void AddDeltaBosses(std::vector<BossDef>& b)
{
	const int U = SF_Unblockable, H = SF_Heavy;
	DeltaGuardian(b, Boss::Graftmother, "One root is lit. Cut it before the light reaches her, or she mends. Later she lights two, and windfalls take the ground you stand on.",
		1800.f, 260.f, 110.f, 400.f, 250.f, true, 400.f, 1.1f,
		{{DeltaMv("graft_shears", Clip::SlashDown, Cue::RaisedElbow, 1.95f, 180.f, 170.f, {DeltaArc(0.74f, 0.90f, 100.f, -60.f, 440.f, 16.f, 26.f), DeltaArc(1.24f, 1.40f, -100.f, 60.f, 450.f, 17.f, 28.f)}), 0.f, 520.f, 3.f, 0},
			{DeltaMv("graft_hook", Clip::Thrust, Cue::TwoTaps, 1.70f, 240.f, 190.f, {DeltaThr(0.86f, 1.00f, 560.f, 56.f, 20.f, 32.f)}), 200.f, 940.f, 2.4f, 0},
			{DeltaMv("graft_lash", Clip::HeavyDown, Cue::Stomp, 1.90f, 0.f, 90.f, {DeltaRing(0.96f, 1.56f, 90.f, 780.f, 17.f, 30.f)}), 0.f, 700.f, 1.6f, 0},
			{DeltaMv("graft_pips", Clip::Throw, Cue::Fan, 1.60f, 0.f, 220.f, {DeltaShot(0.82f, 5, 13.f, 1300.f, 10.f, 12.f)}), 340.f, 2400.f, 2.f, 0},
			{DeltaMv("graft_bough", Clip::Overhead, Cue::Flash, 2.10f, 200.f, 170.f, {DeltaDisc(1.16f, 1.30f, 320.f, 230.f, 29.f, 52.f, U | H)}), 60.f, 760.f, 1.3f, 0},
			{DeltaMv("graft_windfall", Clip::Raise, Cue::Chant, 1.90f, 0.f, 120.f, {DeltaMoment(0.90f, 0.95f)}), 0.f, 2600.f, 1.7f, 1}});

	DeltaGuardian(b, Boss::WaxNotary, "The mark above his hat is the clause he fights by. Break the stand that bears the same mark and the deed is void. Any other one burns you and binds him.",
		1500.f, 230.f, 58.f, 250.f, 350.f, false, 330.f, 0.95f,
		{{DeltaMv("notary_strike", Clip::SlashDown, Cue::RaisedElbow, 1.65f, 260.f, 230.f, {DeltaArc(0.60f, 0.74f, 100.f, -60.f, 340.f, 14.f, 22.f), DeltaArc(1.02f, 1.16f, -100.f, 60.f, 350.f, 15.f, 24.f)}), 0.f, 520.f, 3.f, 0},
			{DeltaMv("notary_point", Clip::Thrust, Cue::TwoTaps, 1.50f, 400.f, 230.f, {DeltaThr(0.74f, 0.86f, 420.f, 46.f, 19.f, 30.f)}), 180.f, 1000.f, 2.4f, 0},
			{DeltaMv("notary_stamp", Clip::Overhead, Cue::RaisedArms, 1.65f, 320.f, 190.f, {DeltaDisc(0.92f, 1.04f, 200.f, 190.f, 22.f, 40.f)}), 0.f, 760.f, 3.f, 0},
			{DeltaMv("notary_press", Clip::HeavyDown, Cue::Flash, 2.00f, 160.f, 170.f, {DeltaDisc(1.15f, 1.28f, 120.f, 290.f, 28.f, 50.f, U | H)}), 0.f, 520.f, 1.7f, 0},
			{DeltaMv("notary_writ", Clip::Cast, Cue::Fan, 1.60f, 0.f, 230.f, {DeltaShot(0.80f, 6, 10.f, 1400.f, 9.f, 11.f, SF_Spirit)}), 160.f, 2600.f, 2.6f, 0},
			{DeltaMv("notary_drip", Clip::Raise, Cue::Crouch, 1.80f, 0.f, 120.f, {DeltaRing(0.92f, 1.50f, 80.f, 660.f, 16.f, 28.f)}), 0.f, 620.f, 2.2f, 0},
			{DeltaMv("notary_decree", Clip::HeavySweep, Cue::LowBell, 2.10f, 80.f, 150.f, {DeltaArc(1.06f, 1.28f, 170.f, -170.f, 380.f, 26.f, 54.f, U | H, 460.f)}), 0.f, 420.f, 1.3f, 1}});

	DeltaGuardian(b, Boss::Lensmaker, "At noon the lamp burns everything it sees. Stand in the shadow of the reflector as it moves, and the light goes back into his own eyes.",
		1450.f, 320.f, 62.f, 255.f, 380.f, false, 420.f, 0.95f,
		{{DeltaMv("lens_cut", Clip::SlashR, Cue::DrawBack, 1.55f, 240.f, 230.f, {DeltaArc(0.58f, 0.70f, 90.f, -70.f, 330.f, 14.f, 20.f), DeltaArc(0.94f, 1.06f, -90.f, 70.f, 340.f, 15.f, 22.f)}), 0.f, 520.f, 3.f, 0},
			{DeltaMv("lens_rod", Clip::Thrust, Cue::TwoTaps, 1.50f, 340.f, 230.f, {DeltaThr(0.76f, 0.88f, 470.f, 44.f, 19.f, 30.f)}), 200.f, 980.f, 2.2f, 0},
			{DeltaMv("lens_sparks", Clip::Cast, Cue::Fan, 1.45f, 0.f, 240.f, {DeltaShot(0.74f, 3, 9.f, 2000.f, 11.f, 12.f, SF_Spirit)}), 340.f, 2600.f, 2.2f, 0},
			{DeltaMv("lens_burn", Clip::Overhead, Cue::Flash, 1.95f, 0.f, 200.f, {DeltaDisc(1.15f, 1.30f, 440.f, 210.f, 28.f, 50.f, U | H | SF_Fire)}), 200.f, 840.f, 1.5f, 0},
			{DeltaMv("lens_sweep", Clip::HeavySweep, Cue::Crouch, 2.10f, 0.f, 60.f, {[] { Strike s = DeltaArc(1.00f, 1.50f, 180.f, -180.f, 900.f, 16.f, 28.f, SF_Low | SF_Fire); s.z1 = 70.f; return s; }()}), 0.f, 900.f, 1.7f, 1},
			{DeltaMv("lens_noon", Clip::Raise, Cue::Inhale, 5.70f, 0.f, 120.f, {DeltaMoment(2.60f, 5.20f)}), 0.f, 9000.f, 0.f, 0}});

	DeltaGuardian(b, Boss::ReefKnight, "High water holds him up. When it draws back you can see the foot he stands on, behind him, chained to an anchor. Wait for that, go round and strike it.",
		1500.f, 300.f, 72.f, 285.f, 330.f, false, 330.f, 1.05f,
		{{DeltaMv("reef_cut", Clip::SlashR, Cue::RaisedElbow, 1.95f, 220.f, 190.f, {DeltaArc(0.76f, 0.92f, 110.f, -70.f, 380.f, 18.f, 30.f), DeltaArc(1.28f, 1.44f, -110.f, 70.f, 390.f, 19.f, 30.f)}), 0.f, 560.f, 3.f, 0},
			{DeltaMv("reef_point", Clip::Thrust, Cue::TwoTaps, 1.65f, 340.f, 200.f, {DeltaThr(0.84f, 0.97f, 450.f, 50.f, 20.f, 34.f)}), 180.f, 940.f, 2.f, 0},
			{DeltaMv("reef_shell", Clip::Punch, Cue::DrawBack, 1.40f, 160.f, 200.f, {DeltaArc(0.62f, 0.76f, 60.f, -60.f, 300.f, 15.f, 40.f)}), 0.f, 400.f, 2.f, 0},
			{DeltaMv("reef_spray", Clip::Throw, Cue::Fan, 1.60f, 0.f, 210.f, {DeltaShot(0.80f, 5, 12.f, 1500.f, 11.f, 12.f)}), 360.f, 2600.f, 2.2f, 0},
			{DeltaMv("reef_anchor", Clip::HeavyDown, Cue::Flash, 2.10f, 260.f, 170.f, {DeltaDisc(1.20f, 1.34f, 240.f, 235.f, 29.f, 54.f, U | H)}), 0.f, 640.f, 1.3f, 0},
			{DeltaMv("reef_wake", Clip::Spin, Cue::Dive, 2.00f, 0.f, 70.f, {DeltaRing(0.98f, 1.70f, 100.f, 980.f, 16.f, 28.f, SF_Low | SF_Wake)}), 0.f, 1000.f, 1.8f, 0},
			{DeltaMv("reef_breaker", Clip::Spin, Cue::Stomp, 3.10f, 0.f, 50.f, {DeltaRing(1.10f, 2.05f, 100.f, 1400.f, 16.f, 28.f, SF_Low | SF_Wake), DeltaRing(2.05f, 3.00f, 100.f, 1400.f, 16.f, 28.f, SF_Low | SF_Wake)}), 0.f, 9000.f, 0.f, 1}});

	DeltaGuardian(b, Boss::Archivist, "He writes down the last thing you did and does it to you, once for every page you leave him. Catch them all before he has read them and he loses his place.",
		1450.f, 320.f, 60.f, 250.f, 360.f, false, 380.f, 0.9f,
		{{DeltaMv("arch_quill", Clip::SlashL, Cue::RaisedElbow, 1.55f, 260.f, 230.f, {DeltaArc(0.58f, 0.70f, -90.f, 70.f, 340.f, 14.f, 20.f), DeltaArc(0.94f, 1.06f, 90.f, -70.f, 350.f, 15.f, 22.f)}), 0.f, 540.f, 3.f, 0},
			{DeltaMv("arch_stab", Clip::Thrust, Cue::TwoTaps, 1.80f, 360.f, 230.f, {DeltaThr(0.68f, 0.78f, 380.f, 42.f, 10.f, 14.f), DeltaThr(0.96f, 1.06f, 380.f, 42.f, 10.f, 14.f), DeltaThr(1.26f, 1.38f, 410.f, 46.f, 15.f, 22.f)}), 140.f, 860.f, 2.2f, 0},
			{DeltaMv("arch_leaves", Clip::Cast, Cue::Fan, 1.60f, 0.f, 230.f, {DeltaShot(0.80f, 7, 11.f, 1100.f, 9.f, 10.f, SF_Spirit)}), 240.f, 2600.f, 2.2f, 0},
			{DeltaMv("arch_ink", Clip::Raise, Cue::Crouch, 1.90f, 0.f, 100.f, {DeltaRing(0.96f, 1.58f, 90.f, 720.f, 16.f, 28.f)}), 0.f, 680.f, 1.5f, 0},
			{DeltaMv("arch_blot", Clip::Overhead, Cue::Flash, 2.00f, 160.f, 190.f, {DeltaDisc(1.12f, 1.26f, 320.f, 215.f, 28.f, 50.f, U | H)}), 80.f, 760.f, 1.4f, 0},
			{DeltaMv("arch_margin", Clip::HeavySweep, Cue::LowBell, 2.10f, 80.f, 150.f, {DeltaArc(1.08f, 1.30f, 170.f, -170.f, 390.f, 26.f, 54.f, U | H, 460.f)}), 0.f, 420.f, 1.2f, 1},
			{DeltaMv("arch_read", Clip::Raise, Cue::Chant, 5.60f, 0.f, 90.f, {DeltaMoment(5.20f, 5.25f)}), 0.f, 9000.f, 0.f, 0}});

	DeltaGuardian(b, Boss::KeeperOfFares, "Watch which hand closes on the coin. The other one is the way in: strike him from that side. Strike the coin and he gives change.",
		1650.f, 330.f, 105.f, 380.f, 270.f, true, 380.f, 1.1f,
		{{DeltaMv("fare_slap", Clip::HeavySweep, Cue::RaisedElbow, 1.95f, 200.f, 170.f, {DeltaArc(0.80f, 0.96f, 110.f, -60.f, 430.f, 17.f, 28.f), DeltaArc(1.30f, 1.46f, -110.f, 60.f, 440.f, 18.f, 28.f)}), 0.f, 520.f, 3.f, 0},
			{DeltaMv("fare_weight", Clip::HeavyDown, Cue::RaisedArms, 1.80f, 200.f, 170.f, {DeltaDisc(0.98f, 1.10f, 270.f, 220.f, 24.f, 44.f)}), 0.f, 620.f, 2.2f, 0},
			{DeltaMv("fare_coins", Clip::Throw, Cue::Fan, 1.60f, 0.f, 210.f, {DeltaShot(0.82f, 5, 10.f, 1600.f, 11.f, 12.f)}), 360.f, 2600.f, 2.f, 0},
			{DeltaMv("fare_ripple", Clip::HeavyDown, Cue::Stomp, 1.95f, 0.f, 90.f, {DeltaRing(1.00f, 1.62f, 100.f, 780.f, 17.f, 30.f)}), 0.f, 700.f, 1.6f, 0},
			{DeltaMv("fare_sweep", Clip::HeavySweep, Cue::LowBell, 2.20f, 60.f, 150.f, {DeltaArc(1.16f, 1.38f, 170.f, -170.f, 470.f, 27.f, 56.f, U | H, 500.f)}), 0.f, 480.f, 1.3f, 0},
			{DeltaMv("fare_tithe", Clip::Punch, Cue::TwoTaps, 1.95f, 360.f, 190.f, {DeltaThr(0.72f, 0.82f, 440.f, 60.f, 11.f, 16.f), DeltaThr(1.06f, 1.16f, 440.f, 60.f, 11.f, 16.f), DeltaThr(1.44f, 1.56f, 470.f, 60.f, 16.f, 24.f)}), 100.f, 860.f, 2.f, 1},
			{DeltaMv("fare_toll", Clip::Punch, Cue::DrawBack, 1.70f, 160.f, 260.f, {DeltaArc(0.86f, 1.00f, 120.f, -120.f, 430.f, 22.f, 40.f, H, 420.f)}), 0.f, 9000.f, 0.f, 0},
			{DeltaMv("fare_shuffle", Clip::Raise, Cue::Chant, 3.90f, 0.f, 120.f, {DeltaMoment(3.80f, 3.85f)}), 0.f, 9000.f, 0.f, 0}});
}

void AddDeltaArms(std::vector<WeaponDef>& w)
{
	const int H = SF_Heavy, F = SF_Heavy | SF_Finisher;
	const auto Arm = [&w](Weapon who, const char* text, const char* trial, int goal, const char* alt, const char* sound, float stance) -> WeaponDef&
	{
		WeaponDef& d = w[static_cast<size_t>(who)];
		d.text = text; d.trial = trial; d.trialGoal = goal; d.altFinisher = alt; d.sound = sound; d.stanceYaw = stance;
		return d;
	};
	{
		// Everything it does ends closer than it began: every cut pulls.
		WeaponDef& d = Arm(Weapon::PruningHook, "The Graftmother's hook on a short pole. It cuts on the way back, so whatever it touches comes nearer.",
			"Catch three foes on thorns in one New Growth", 3, "Hard Prune", "sap", -14.f);
		d.light[0] = DeltaCut("pruning_l1", Clip::SlashR, 0.50f, 0.28f, 0.26f, 60.f, {DeltaArc(0.13f, 0.23f, 105.f, -45.f, 225.f, 19.f, 9.f, 0, -90.f)});
		d.light[1] = DeltaCut("pruning_l2", Clip::SlashL, 0.48f, 0.27f, 0.25f, 60.f, {DeltaArc(0.12f, 0.22f, -105.f, 45.f, 225.f, 20.f, 9.f, 0, -90.f)});
		d.light[2] = DeltaCut("pruning_l3", Clip::SlashUp, 0.70f, 0.50f, 0.40f, 90.f, {DeltaThr(0.12f, 0.19f, 270.f, 42.f, 12.f, 8.f, 0, -220.f), DeltaArc(0.28f, 0.38f, 40.f, -40.f, 215.f, 20.f, 14.f, SF_Finisher, 200.f)});
		d.heavy = DeltaCut("pruning_h", Clip::Thrust, 0.96f, 0.80f, 0.96f, 60.f, {DeltaThr(0.38f, 0.52f, 390.f, 60.f, 44.f, 28.f, H, -760.f)});
		d.finisher = DeltaCut("pruning_f", Clip::HeavySweep, 0.98f, 0.80f, 0.98f, 100.f, {DeltaArc(0.26f, 0.38f, 130.f, -30.f, 260.f, 28.f, 18.f, H, -260.f), DeltaArc(0.50f, 0.62f, -120.f, 60.f, 250.f, 38.f, 24.f, F, 380.f)});
		d.plunge = DeltaCut("pruning_p", Clip::Plunge, 0.62f, 0.45f, 0.62f, 0.f, {DeltaDisc(0.02f, 0.14f, 40.f, 230.f, 54.f, 34.f, F, -200.f)});
		d.mods[0] = {"Long Pole", "Reach grows by 15%", ModEffect::Reach, 1.15f};
		d.mods[1] = {"Second Flush", "New Growth thorns deal 40% more", ModEffect::AwakenDamage, 1.4f};
	}
	{
		// Two cuts and a stamp. The pommel is the weapon, the blade gets it there.
		WeaponDef& d = Arm(Weapon::SealBlade, "The Notary's sword, with his seal for a pommel. It signs twice and stamps once.",
			"Answer two parries with a stamped blow in one Signet", 2, "In Triplicate", "wax", 22.f);
		d.light[0] = DeltaCut("seal_l1", Clip::SlashR, 0.44f, 0.24f, 0.22f, 70.f, {DeltaArc(0.10f, 0.19f, 75.f, -65.f, 205.f, 18.f, 8.f)});
		d.light[1] = DeltaCut("seal_l2", Clip::Thrust, 0.44f, 0.25f, 0.23f, 90.f, {DeltaThr(0.11f, 0.19f, 235.f, 34.f, 19.f, 8.f)});
		d.light[2] = DeltaCut("seal_l3", Clip::Punch, 0.64f, 0.46f, 0.38f, 100.f, {DeltaDisc(0.20f, 0.29f, 120.f, 115.f, 30.f, 26.f, SF_Finisher, 300.f)});
		d.heavy = DeltaCut("seal_h", Clip::Overhead, 0.98f, 0.82f, 0.98f, 110.f, {DeltaDisc(0.42f, 0.53f, 140.f, 135.f, 50.f, 42.f, H, 340.f)});
		d.finisher = DeltaCut("seal_f", Clip::Overhead, 1.00f, 0.82f, 1.00f, 180.f, {DeltaArc(0.22f, 0.32f, 60.f, -60.f, 235.f, 26.f, 14.f, H), DeltaDisc(0.48f, 0.58f, 140.f, 160.f, 42.f, 40.f, F, 420.f)});
		d.plunge = DeltaCut("seal_p", Clip::Plunge, 0.64f, 0.46f, 0.64f, 0.f, {DeltaDisc(0.02f, 0.14f, 40.f, 205.f, 58.f, 50.f, F)});
		d.mods[0] = {"Deep Impression", "Blows released by Signet deal 35% more", ModEffect::AwakenDamage, 1.35f};
		d.mods[1] = {"Countersign", "Counters deal 30% more", ModEffect::CounterDamage, 1.3f};
	}
	{
		// The longest reach of all and nothing beside the point.
		WeaponDef& d = Arm(Weapon::SunLance, "The Lensmaker's rod, as long as two people. Nothing beside the point is in danger and everything in front of it is.",
			"Strike three foes with one beam", 3, "High Sun", "glass", 66.f);
		d.light[0] = DeltaCut("sun_l1", Clip::Thrust, 0.62f, 0.38f, 0.34f, 70.f, {DeltaThr(0.19f, 0.28f, 410.f, 32.f, 26.f, 12.f)});
		d.light[1] = DeltaCut("sun_l2", Clip::Thrust, 0.60f, 0.37f, 0.33f, 90.f, {DeltaThr(0.18f, 0.27f, 430.f, 32.f, 27.f, 12.f)});
		d.light[2] = DeltaCut("sun_l3", Clip::SlashUp, 0.86f, 0.64f, 0.52f, 60.f, {DeltaArc(0.30f, 0.42f, 34.f, -34.f, 400.f, 38.f, 26.f, SF_Finisher | SF_Launch, 200.f)});
		d.heavy = DeltaCut("sun_h", Clip::Thrust, 1.12f, 0.94f, 1.12f, 340.f, {DeltaThr(0.50f, 0.64f, 460.f, 42.f, 62.f, 34.f, H, 420.f)});
		d.finisher = DeltaCut("sun_f", Clip::Thrust, 1.08f, 0.90f, 1.08f, 420.f, {DeltaThr(0.40f, 0.56f, 500.f, 48.f, 74.f, 40.f, F, 480.f)});
		d.plunge = DeltaCut("sun_p", Clip::Plunge, 0.66f, 0.48f, 0.66f, 0.f, {DeltaDisc(0.02f, 0.14f, 60.f, 165.f, 78.f, 36.f, F)});
		d.mods[0] = {"Burning Glass", "Noon beams deal 30% more", ModEffect::AwakenDamage, 1.3f};
		d.mods[1] = {"Long Shadow", "Reach grows by 10%", ModEffect::Reach, 1.1f};
	}
	{
		// Fists with a wall on one of them.
		WeaponDef& d = Arm(Weapon::CoralBuckler, "A round of living reef from the Knight's arm. Small enough to punch with, and it keeps what is thrown at it.",
			"Return six shards in one Breakwater", 6, "Neap Tide", "coral", -20.f);
		d.light[0] = DeltaCut("coral_l1", Clip::Punch, 0.38f, 0.21f, 0.19f, 70.f, {DeltaArc(0.09f, 0.16f, 50.f, -40.f, 165.f, 15.f, 10.f)});
		d.light[1] = DeltaCut("coral_l2", Clip::SlashL, 0.40f, 0.22f, 0.20f, 70.f, {DeltaArc(0.10f, 0.18f, -95.f, 50.f, 175.f, 16.f, 10.f)});
		d.light[2] = DeltaCut("coral_l3", Clip::Spin, 0.62f, 0.44f, 0.36f, 90.f, {DeltaArc(0.16f, 0.32f, 170.f, -170.f, 185.f, 25.f, 20.f, SF_Finisher, 300.f)});
		d.heavy = DeltaCut("coral_h", Clip::Punch, 0.84f, 0.68f, 0.84f, 260.f, {DeltaThr(0.34f, 0.46f, 185.f, 78.f, 42.f, 48.f, H, 480.f)});
		d.finisher = DeltaCut("coral_f", Clip::Overhead, 0.90f, 0.72f, 0.90f, 200.f, {DeltaThr(0.20f, 0.30f, 180.f, 70.f, 24.f, 26.f, H, 60.f), DeltaDisc(0.44f, 0.54f, 120.f, 170.f, 36.f, 40.f, F, 460.f)});
		d.plunge = DeltaCut("coral_p", Clip::Plunge, 0.60f, 0.42f, 0.60f, 0.f, {DeltaDisc(0.02f, 0.14f, 30.f, 215.f, 50.f, 50.f, F)});
		d.mods[0] = {"Spring Tide", "Breakwater shards deal 30% more", ModEffect::AwakenDamage, 1.3f};
		d.mods[1] = {"Slack Tide", "Every third perfect parry stores an extra cut", ModEffect::ParryCharge, 3.f};
	}
	{
		// Handwriting: long thin strokes, the third one crossing the first two.
		WeaponDef& d = Arm(Weapon::QuillSaber, "The Archivist's pen, sharpened once too often. Its cuts are long, light and easy to read back.",
			"Turn a traced cut through a right angle and land it", 90, "Errata", "paper", 28.f);
		d.light[0] = DeltaCut("quill_l1", Clip::SlashR, 0.42f, 0.23f, 0.21f, 80.f, {DeltaArc(0.10f, 0.20f, 100.f, -60.f, 235.f, 17.f, 7.f)});
		d.light[1] = DeltaCut("quill_l2", Clip::SlashL, 0.40f, 0.22f, 0.20f, 80.f, {DeltaArc(0.09f, 0.19f, -100.f, 60.f, 235.f, 18.f, 7.f)});
		d.light[2] = DeltaCut("quill_l3", Clip::SlashDown, 0.64f, 0.45f, 0.36f, 120.f, {DeltaArc(0.14f, 0.21f, 70.f, -70.f, 240.f, 14.f, 7.f), DeltaArc(0.27f, 0.36f, -70.f, 70.f, 250.f, 18.f, 11.f, SF_Finisher, 220.f)});
		d.heavy = DeltaCut("quill_h", Clip::SlashUp, 0.88f, 0.72f, 0.88f, 150.f, {DeltaArc(0.36f, 0.50f, 80.f, -80.f, 290.f, 46.f, 22.f, H, 240.f)});
		d.finisher = DeltaCut("quill_f", Clip::Spin, 0.94f, 0.76f, 0.94f, 200.f, {DeltaArc(0.24f, 0.38f, 150.f, -150.f, 280.f, 28.f, 15.f, H), DeltaArc(0.46f, 0.58f, -120.f, 120.f, 300.f, 34.f, 20.f, F, 320.f)});
		d.plunge = DeltaCut("quill_p", Clip::Plunge, 0.60f, 0.42f, 0.60f, 0.f, {DeltaDisc(0.02f, 0.14f, 40.f, 185.f, 54.f, 28.f, F)});
		d.mods[0] = {"Fine Nib", "Heavy attacks wind up 25% faster", ModEffect::FasterHeavy, 0.75f};
		d.mods[1] = {"Red Ink", "Redrawn cuts deal 35% more", ModEffect::AwakenDamage, 1.35f};
	}
	{
		// A beam with a dish at each end: what misses going out arrives coming back.
		WeaponDef& d = Arm(Weapon::BalanceScales, "The Keeper's scales on a short chain. One dish goes out, the other comes round to even it.",
			"Land an Equal Weight shockwave worth 40 guard", 40, "Paid in Full", "coin", 4.f);
		d.light[0] = DeltaCut("scales_l1", Clip::SlashR, 0.62f, 0.38f, 0.35f, 60.f, {DeltaArc(0.18f, 0.30f, 100.f, -70.f, 260.f, 24.f, 15.f)});
		d.light[1] = DeltaCut("scales_l2", Clip::SlashL, 0.60f, 0.37f, 0.34f, 60.f, {DeltaArc(0.17f, 0.29f, -100.f, 70.f, 260.f, 25.f, 15.f)});
		d.light[2] = DeltaCut("scales_l3", Clip::Spin, 0.86f, 0.64f, 0.52f, 60.f, {DeltaArc(0.22f, 0.34f, 180.f, 0.f, 265.f, 19.f, 12.f), DeltaArc(0.36f, 0.48f, 0.f, -180.f, 265.f, 21.f, 16.f, SF_Finisher, 280.f)});
		d.heavy = DeltaCut("scales_h", Clip::HeavyDown, 1.10f, 0.94f, 1.10f, 90.f, {DeltaDisc(0.52f, 0.63f, 200.f, 160.f, 58.f, 44.f, H, 400.f)});
		d.finisher = DeltaCut("scales_f", Clip::HeavySweep, 1.08f, 0.90f, 1.08f, 110.f, {DeltaArc(0.32f, 0.46f, 140.f, -140.f, 285.f, 32.f, 22.f, H), DeltaArc(0.56f, 0.70f, -140.f, 140.f, 285.f, 38.f, 28.f, F, 420.f)});
		d.plunge = DeltaCut("scales_p", Clip::Plunge, 0.66f, 0.48f, 0.66f, 0.f, {DeltaDisc(0.02f, 0.14f, 40.f, 245.f, 64.f, 52.f, F)});
		d.mods[0] = {"Tare", "Finishers restore 18 guard", ModEffect::GuardOnFinisher, 18.f};
		d.mods[1] = {"Heavy Thumb", "Equal Weight shockwaves deal 30% more", ModEffect::AwakenDamage, 1.3f};
	}
}
} // namespace ab
