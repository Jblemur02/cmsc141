// Reed Delta, Ochre Expanse and Basalt March: six guardians and the six weapons they leave.
#include "Delta.h"

namespace ab
{
namespace
{
Strike Arc(float t0, float t1, float a0, float a1, float reach, float dmg, float guard, int flags = 0, float push = 120.f)
{
	Strike s;
	s.t0 = t0; s.t1 = t1; s.a0 = a0; s.a1 = a1; s.reach = reach; s.damage = dmg; s.guard = guard;
	s.flags = static_cast<uint16_t>(flags); s.push = push;
	return s;
}
Strike Thr(float t0, float t1, float len, float half, float dmg, float guard, int flags = 0, float push = 180.f)
{
	Strike s;
	s.shape = Shape::Thrust; s.t0 = t0; s.t1 = t1; s.reach = len; s.width = half; s.damage = dmg; s.guard = guard;
	s.flags = static_cast<uint16_t>(flags | SF_Thrust); s.push = push;
	return s;
}
Strike RingS(float t0, float t1, float r0, float r1, float z1, float dmg, float guard, int flags = 0, float push = 350.f)
{
	Strike s;
	s.shape = Shape::Ring; s.t0 = t0; s.t1 = t1; s.inner = r0; s.reach = r1; s.width = 70.f; s.z1 = z1;
	s.damage = dmg; s.guard = guard; s.flags = static_cast<uint16_t>(flags); s.push = push;
	return s;
}
Strike DiscS(float t0, float t1, float ahead, float r, float dmg, float guard, int flags = SF_Heavy, float push = 300.f)
{
	Strike s;
	s.shape = Shape::Disc; s.t0 = t0; s.t1 = t1; s.a0 = ahead; s.reach = r; s.damage = dmg; s.guard = guard;
	s.flags = static_cast<uint16_t>(flags); s.push = push;
	return s;
}
Strike ShotS(float t0, int n, float spread, float speed, float dmg, float guard, int flags = 0)
{
	Strike s;
	s.shape = Shape::Shot; s.t0 = t0; s.t1 = t0 + 0.02f; s.shots = n; s.spread = spread; s.speed = speed;
	s.damage = dmg; s.guard = guard; s.flags = static_cast<uint16_t>(flags); s.reach = 3000.f; s.push = 80.f;
	return s;
}
Move Mv(const char* id, Clip clip, float total, float chainAt, float cancelAt, float lunge, std::vector<Strike> s, Cue cue = Cue::None, float turn = 300.f)
{
	Move m;
	m.id = id; m.clip = clip; m.cue = cue; m.total = total; m.chainAt = chainAt; m.cancelAt = cancelAt; m.lunge = lunge;
	m.turn = turn; m.strikes = std::move(s);
	return m;
}
/** A guardian's move is never cut short, so it needs neither of the two cancel times. */
Move Bm(const char* id, Clip clip, Cue cue, float total, float lunge, float turn, std::vector<Strike> s) { return Mv(id, clip, total, 0.f, 0.f, lunge, std::move(s), cue, turn); }
Move Plunge(const char* id, float r, float dmg, float guard)
{
	return Mv(id, Clip::Plunge, 0.62f, 0.45f, 0.62f, 0.f, {DiscS(0.02f, 0.14f, 40.f, r, dmg, guard, SF_Heavy | SF_Finisher)});
}

const std::vector<WeaponDef>& Trophies()
{
	const int H = SF_Heavy, F = SF_Heavy | SF_Finisher;
	static const std::vector<WeaponDef> t = {
		{"sluice_fork", "Sluice Fork", "High Water", "The Lock Warden's trident. Heavy cuts send a wall of water down the lane, and light foes float in it.",
			"Float three foes with one wall of water", 3, "Low Water",
			{Mv("sluice_fork_l1", Clip::Thrust, 0.50f, 0.31f, 0.28f, 90.f, {Thr(0.14f, 0.22f, 300.f, 52.f, 20.f, 11.f)}),
				Mv("sluice_fork_l2", Clip::SlashL, 0.54f, 0.34f, 0.31f, 60.f, {Arc(0.15f, 0.26f, -95.f, 75.f, 290.f, 21.f, 12.f)}),
				Mv("sluice_fork_l3", Clip::Thrust, 0.74f, 0.54f, 0.46f, 130.f, {Thr(0.20f, 0.28f, 310.f, 52.f, 14.f, 9.f), Thr(0.36f, 0.46f, 330.f, 56.f, 19.f, 13.f, SF_Finisher, 280.f)})},
			Mv("sluice_fork_h", Clip::HeavySweep, 1.06f, 0.90f, 1.06f, 90.f, {Arc(0.46f, 0.62f, 125.f, -125.f, 320.f, 55.f, 38.f, H, 380.f)}),
			Mv("sluice_fork_f", Clip::Thrust, 0.98f, 0.82f, 0.98f, 220.f, {Thr(0.34f, 0.48f, 360.f, 64.f, 65.f, 40.f, F | SF_Launch, 160.f)}),
			Plunge("sluice_fork_p", 240.f, 68.f, 48.f),
			{{"Open Sluice", "The wall of water is 40% wider", ModEffect::WideWave, 1.4f},
				{"Toll Paid", "Finishers restore 14 guard", ModEffect::GuardOnFinisher, 14.f}}, "water", 50.f, 2},
		{"reed_whip", "Reed Whip", "Fish Trap", "What the Basket Maker wove with. Heavy cuts coil it into a cage round the last thing it touched.",
			"Cut a caged foe six times before the trap opens", 6, "Closed Lid",
			{Mv("reed_whip_l1", Clip::SlashR, 0.56f, 0.34f, 0.31f, 40.f, {Arc(0.17f, 0.27f, 75.f, -60.f, 390.f, 17.f, 8.f)}),
				Mv("reed_whip_l2", Clip::SlashL, 0.54f, 0.33f, 0.30f, 40.f, {Arc(0.16f, 0.26f, -75.f, 60.f, 390.f, 17.f, 8.f)}),
				Mv("reed_whip_l3", Clip::Thrust, 0.74f, 0.54f, 0.44f, 30.f, {Thr(0.24f, 0.32f, 520.f, 30.f, 30.f, 14.f, SF_Finisher, -140.f)})},
			Mv("reed_whip_h", Clip::Overhead, 1.00f, 0.86f, 1.00f, 30.f, {Thr(0.46f, 0.55f, 560.f, 46.f, 50.f, 30.f, H, 300.f)}),
			Mv("reed_whip_f", Clip::Spin, 1.06f, 0.88f, 1.06f, 40.f, {Arc(0.34f, 0.56f, 180.f, -180.f, 430.f, 58.f, 34.f, F, 260.f)}),
			Plunge("reed_whip_p", 230.f, 58.f, 34.f),
			{{"Green Reed", "Reach grows by 15%", ModEffect::Reach, 1.15f},
				{"Tight Weave", "The cage cuts 40% deeper", ModEffect::AwakenDamage, 1.4f}}, "reed", -16.f, 1},
		{"ledger_bow", "Ledger Bow", "Debt", "The Sand Auditor's bow. It writes down every arrow that misses and collects them all at once.",
			"Settle five missed arrows on one foe", 5, "Paid in Full",
			{Mv("ledger_bow_l1", Clip::Bow, 0.58f, 0.38f, 0.31f, -10.f, {ShotS(0.23f, 1, 0.f, 3400.f, 19.f, 8.f)}),
				Mv("ledger_bow_l2", Clip::Bow, 0.56f, 0.37f, 0.30f, -10.f, {ShotS(0.22f, 1, 0.f, 3400.f, 19.f, 8.f)}),
				Mv("ledger_bow_l3", Clip::Bow, 0.74f, 0.54f, 0.44f, -40.f, {ShotS(0.30f, 2, 5.f, 3400.f, 16.f, 9.f, SF_Finisher)})},
			Mv("ledger_bow_h", Clip::Bow, 1.06f, 0.90f, 1.06f, 0.f, {ShotS(0.56f, 5, 9.f, 3800.f, 15.f, 9.f, H)}),
			Mv("ledger_bow_f", Clip::Bow, 0.96f, 0.80f, 0.96f, -140.f, {ShotS(0.38f, 1, 0.f, 5400.f, 62.f, 34.f, F)}),
			Plunge("ledger_bow_p", 170.f, 50.f, 30.f),
			{{"Compound Interest", "Collected arrows deal 30% more", ModEffect::AwakenDamage, 1.3f},
				{"Petty Cash", "Every third perfect parry stores an extra cut", ModEffect::ParryCharge, 3.f}}, "string", 66.f, 2},
		{"herd_crook", "Herd Crook", "Roundup", "The Copper Herdsman's crook. Heavy cuts hook a foe and send its charge back into its friends.",
			"Drive three foes into their friends in one Roundup", 3, "Gate Closed",
			{Mv("herd_crook_l1", Clip::SlashR, 0.52f, 0.32f, 0.29f, 60.f, {Arc(0.14f, 0.25f, 100.f, -80.f, 290.f, 20.f, 12.f)}),
				Mv("herd_crook_l2", Clip::SlashL, 0.56f, 0.34f, 0.31f, 40.f, {Arc(0.16f, 0.27f, -110.f, 60.f, 305.f, 21.f, 13.f, 0, -150.f)}),
				Mv("herd_crook_l3", Clip::Spin, 0.80f, 0.60f, 0.50f, 50.f, {Arc(0.22f, 0.44f, 180.f, -180.f, 295.f, 31.f, 22.f, SF_Finisher, 280.f)})},
			Mv("herd_crook_h", Clip::HeavySweep, 1.02f, 0.86f, 1.02f, 70.f, {Arc(0.44f, 0.60f, 135.f, -115.f, 330.f, 54.f, 42.f, H, -200.f)}),
			Mv("herd_crook_f", Clip::HeavySweep, 1.06f, 0.88f, 1.06f, 100.f, {Arc(0.38f, 0.56f, -145.f, 145.f, 335.f, 64.f, 52.f, F, 440.f)}),
			Plunge("herd_crook_p", 240.f, 66.f, 52.f),
			{{"Long Arm", "Reach grows by 12%", ModEffect::Reach, 1.12f},
				{"Hard Drive", "A driven foe hits its friends 35% harder", ModEffect::AwakenDamage, 1.35f}}, "bronze", 30.f, 2},
		{"basalt_ram", "Basalt Ram", "Faultline", "A length of what the Pillar Bearer carried. Heavy cuts drive a ridge of stone forward that throws shields up.",
			"Throw up three shields in one Faultline", 3, "Dropped Load",
			{Mv("basalt_ram_l1", Clip::Thrust, 0.74f, 0.48f, 0.44f, 120.f, {Thr(0.25f, 0.35f, 225.f, 62.f, 32.f, 24.f, 0, 340.f)}),
				Mv("basalt_ram_l2", Clip::SlashL, 0.78f, 0.51f, 0.47f, 60.f, {Arc(0.26f, 0.38f, -92.f, 72.f, 235.f, 34.f, 25.f)}),
				Mv("basalt_ram_l3", Clip::HeavyDown, 1.02f, 0.80f, 0.68f, 80.f, {DiscS(0.41f, 0.51f, 150.f, 165.f, 49.f, 42.f, SF_Finisher)})},
			Mv("basalt_ram_h", Clip::Thrust, 1.28f, 1.10f, 1.28f, 360.f, {Thr(0.56f, 0.76f, 230.f, 84.f, 80.f, 72.f, H, 620.f)}),
			Mv("basalt_ram_f", Clip::Overhead, 1.28f, 1.10f, 1.28f, 110.f, {DiscS(0.54f, 0.66f, 185.f, 240.f, 91.f, 74.f, F, 560.f)}),
			Plunge("basalt_ram_p", 300.f, 90.f, 74.f),
			{{"Sure Footing", "Heavy attacks wind up 20% faster", ModEffect::FasterHeavy, 0.8f},
				{"Deep Quarry", "The ridge deals 30% more", ModEffect::AwakenDamage, 1.3f}}, "stone", 8.f, 2},
		{"hollow_picks", "Hollow Picks", "Deep Knock", "The Cave Listener's two hands. Each knock waits in the rock, and all of them answer together.",
			"Let eight knocks answer at once", 8, "Third Knock",
			{Mv("hollow_picks_l1", Clip::SlashR, 0.40f, 0.23f, 0.21f, 70.f, {Arc(0.11f, 0.18f, 70.f, -45.f, 185.f, 15.f, 8.f)}),
				Mv("hollow_picks_l2", Clip::SlashL, 0.40f, 0.23f, 0.21f, 70.f, {Arc(0.11f, 0.18f, -70.f, 45.f, 185.f, 15.f, 8.f)}),
				Mv("hollow_picks_l3", Clip::Overhead, 0.60f, 0.43f, 0.36f, 90.f, {Thr(0.15f, 0.20f, 200.f, 50.f, 14.f, 10.f), Thr(0.25f, 0.31f, 205.f, 50.f, 19.f, 14.f, SF_Finisher)})},
			Mv("hollow_picks_h", Clip::HeavyDown, 0.90f, 0.76f, 0.90f, 140.f, {Thr(0.40f, 0.50f, 220.f, 56.f, 50.f, 38.f, H)}),
			Mv("hollow_picks_f", Clip::Overhead, 0.94f, 0.78f, 0.94f, 180.f, {Thr(0.28f, 0.34f, 230.f, 60.f, 30.f, 20.f, F), Thr(0.42f, 0.50f, 240.f, 60.f, 35.f, 26.f, F, 360.f)}),
			Plunge("hollow_picks_p", 190.f, 66.f, 46.f),
			{{"Long Echo", "Deep Knock deals 25% more", ModEffect::AwakenDamage, 1.25f},
				{"Marrow", "Kills with a finisher restore 8 health", ModEffect::HealOnKill, 8.f}}, "flint", -4.f, 3}};
	return t;
}
} // namespace

bool DeltaArm(Weapon w, WeaponDef& d)
{
	if (!DeltaWeapon(w)) { return false; }
	d = Trophies()[static_cast<size_t>(w) - static_cast<size_t>(Weapon::SluiceFork)];
	return true;
}

bool DeltaAlt(Weapon w, Move& m)
{
	const float end = m.LastHit(), dmg = m.strikes.empty() ? 0.f : m.strikes.back().damage;
	const int F = SF_Heavy | SF_Finisher;
	float more = 0.24f;
	switch (w)
	{
	// The fork is dragged back through the same lane.
	case Weapon::SluiceFork: m.strikes.push_back(Arc(end + 0.16f, end + 0.30f, -120.f, 120.f, 340.f, dmg * 0.6f, 28.f, F, 420.f)); more = 0.28f; break;
	// The end of the whip comes down in the middle of the circle it drew.
	case Weapon::ReedWhip: m.strikes.push_back(Thr(end + 0.16f, end + 0.24f, 560.f, 50.f, dmg * 0.7f, 26.f, F, 120.f)); break;
	case Weapon::LedgerBow: m.strikes.push_back(ShotS(end + 0.18f, 5, 8.f, 4200.f, dmg * 0.22f, 10.f, F)); more = 0.30f; break;
	case Weapon::HerdCrook: m.strikes.push_back(Arc(end + 0.18f, end + 0.32f, 130.f, -130.f, 330.f, dmg * 0.6f, 30.f, F, -260.f)); more = 0.30f; break;
	case Weapon::BasaltRam: m.strikes.push_back(DiscS(end + 0.20f, end + 0.30f, 60.f, 330.f, dmg * 0.55f, 44.f, F, 520.f)); more = 0.28f; break;
	case Weapon::HollowPicks: m.strikes.push_back(DiscS(end + 0.14f, end + 0.22f, 130.f, 170.f, dmg * 1.1f, 34.f, F, 380.f)); break;
	default: return false;
	}
	m.total += more; m.chainAt += more; m.cancelAt += more;
	return true;
}

void AddDeltaBosses(std::vector<BossDef>& b)
{
	const int U = SF_Unblockable, H = SF_Heavy, L = SF_Low;
	b.push_back({"lock_warden", "The Lock Warden", "Who sells the river by the hour", Region::ReedDelta,
		"He raises water gates between you and closes them. Slip through the gap before it shuts, and he has nothing left to stand behind. A gate that shuts comes at you as a wave: jump it.",
		1500.f, 260.f, 65.f, 275.f, 340.f, false, 330.f, 1.05f,
		{{Bm("lock_tines", Clip::Thrust, Cue::TwoTaps, 1.90f, 380.f, 200.f, {Thr(0.72f, 0.82f, 430.f, 52.f, 13.f, 22.f), Thr(1.14f, 1.26f, 470.f, 56.f, 17.f, 28.f)}), 0.f, 760.f, 3.f, 0},
			{Bm("lock_sweep", Clip::HeavySweep, Cue::RaisedElbow, 1.90f, 80.f, 170.f, {Arc(0.92f, 1.12f, 150.f, -130.f, 440.f, 23.f, 42.f, H, 380.f)}), 0.f, 480.f, 2.4f, 0},
			{Bm("lock_spill", Clip::HeavyDown, Cue::Stomp, 1.90f, 0.f, 90.f, {RingS(0.98f, 1.58f, 80.f, 860.f, 78.f, 16.f, 30.f, L | SF_Wake)}), 0.f, 880.f, 1.6f, 0},
			{Bm("lock_bar", Clip::Overhead, Cue::Crouch, 1.90f, 420.f, 200.f, {DiscS(1.02f, 1.16f, 200.f, 210.f, 26.f, 46.f, U | H)}), 280.f, 1100.f, 1.5f, 0},
			{Bm("lock_jet", Clip::Cast, Cue::Fan, 1.70f, 0.f, 220.f, {ShotS(0.86f, 3, 9.f, 1700.f, 12.f, 14.f, SF_Wake)}), 420.f, 2600.f, 2.0f, 0},
			{Bm("lock_undertow", Clip::Spin, Cue::LowBell, 2.50f, 60.f, 120.f, {Arc(0.84f, 1.04f, -150.f, 150.f, 430.f, 18.f, 28.f), RingS(1.45f, 2.05f, 80.f, 900.f, 78.f, 16.f, 30.f, L | SF_Wake)}), 0.f, 700.f, 2.0f, 1},
			{Bm("lock_turn", Clip::Raise, Cue::RaisedArms, 1.45f, 0.f, 200.f, {DiscS(1.12f, 1.22f, 0.f, 150.f, 6.f, 10.f, 0)}), 0.f, 0.f, 0.f, 0},
			{Bm("lock_wheel", Clip::Raise, Cue::Scrape, 6.00f, 0.f, 90.f, {}), 0.f, 0.f, 0.f, 0}}});
	b.push_back({"basket_maker", "The Basket Maker", "Who weaves whatever is missing", Region::ReedDelta,
		"She hides among baskets woven in her own shape. Only one of them leaves a wake on the ground. Strike that one. You get one try: the others are packed with thorns, and she leaps out at you.",
		1450.f, 270.f, 55.f, 225.f, 430.f, false, 380.f, 0.95f,
		{{Bm("basket_lash", Clip::SlashR, Cue::DrawBack, 1.70f, 120.f, 260.f, {Arc(0.64f, 0.78f, 95.f, -70.f, 500.f, 14.f, 18.f), Arc(1.06f, 1.20f, -95.f, 70.f, 500.f, 15.f, 20.f)}), 0.f, 560.f, 3.f, 0},
			{Bm("basket_snap", Clip::Thrust, Cue::TwoTaps, 1.50f, 60.f, 240.f, {Thr(0.76f, 0.86f, 680.f, 40.f, 19.f, 30.f)}), 240.f, 820.f, 2.4f, 0},
			{Bm("basket_coil", Clip::Overhead, Cue::RaisedArms, 1.90f, 0.f, 220.f, {DiscS(1.04f, 1.18f, 380.f, 210.f, 24.f, 40.f, U | H)}), 160.f, 760.f, 1.6f, 0},
			{Bm("basket_skim", Clip::Spin, Cue::Crouch, 1.80f, 0.f, 60.f, {RingS(0.92f, 1.42f, 80.f, 700.f, 72.f, 14.f, 24.f, L)}), 0.f, 640.f, 1.5f, 0},
			{Bm("basket_darts", Clip::Throw, Cue::Fan, 1.50f, 0.f, 260.f, {ShotS(0.72f, 5, 10.f, 1800.f, 10.f, 11.f)}), 380.f, 2400.f, 2.0f, 0},
			{Bm("basket_dance", Clip::Spin, Cue::RaisedElbow, 2.50f, 260.f, 240.f, {Arc(0.62f, 0.76f, 120.f, -90.f, 460.f, 12.f, 16.f), Arc(1.02f, 1.16f, -120.f, 90.f, 460.f, 12.f, 16.f), Arc(1.48f, 1.66f, 180.f, -180.f, 480.f, 18.f, 26.f, H)}), 0.f, 560.f, 2.2f, 1},
			{Bm("basket_weave", Clip::Raise, Cue::Inhale, 1.25f, 0.f, 200.f, {DiscS(1.10f, 1.18f, 0.f, 170.f, 5.f, 10.f, 0)}), 0.f, 0.f, 0.f, 0},
			{Bm("basket_spring", Clip::Plunge, Cue::Dive, 1.80f, 760.f, 260.f, {DiscS(1.04f, 1.18f, 60.f, 240.f, 25.f, 44.f, U | H)}), 0.f, 0.f, 0.f, 0}}});
	b.push_back({"sand_auditor", "The Sand Auditor", "Every grain accounted for", Region::OchreExpanse,
		"His hand tells you how the volley will fall. Crouched: low, so jump. Raised: from above, so keep moving. Spread: a fan, so guard. Two taps: one after another, so guard. A flash: one bolt, so step aside. Come through three volleys unhurt and his sum no longer closes.",
		1450.f, 230.f, 55.f, 240.f, 400.f, false, 760.f, 0.95f,
		{{Bm("audit_low", Clip::Bow, Cue::Crouch, 1.80f, 0.f, 220.f, {ShotS(0.96f, 7, 9.f, 1500.f, 14.f, 20.f, L | U)}), 200.f, 5200.f, 2.4f, 0},
			{Bm("audit_rain", Clip::Bow, Cue::RaisedArms, 2.40f, 0.f, 220.f, {ShotS(0.90f, 1, 0.f, 1500.f, 15.f, 24.f, U), ShotS(1.30f, 1, 0.f, 1500.f, 15.f, 24.f, U), ShotS(1.70f, 1, 0.f, 1500.f, 15.f, 24.f, U)}), 200.f, 5200.f, 2.4f, 0},
			{Bm("audit_fan", Clip::Bow, Cue::Fan, 1.70f, 0.f, 220.f, {ShotS(0.90f, 7, 12.f, 1500.f, 11.f, 14.f)}), 200.f, 5200.f, 2.4f, 0},
			{Bm("audit_column", Clip::Bow, Cue::TwoTaps, 2.20f, 0.f, 240.f, {ShotS(0.92f, 1, 0.f, 1900.f, 9.f, 12.f), ShotS(1.16f, 1, 0.f, 1900.f, 9.f, 12.f), ShotS(1.40f, 1, 0.f, 1900.f, 9.f, 12.f), ShotS(1.64f, 1, 0.f, 1900.f, 9.f, 12.f)}), 200.f, 5200.f, 2.4f, 0},
			{Bm("audit_nail", Clip::Bow, Cue::Flash, 1.70f, 0.f, 260.f, {ShotS(1.02f, 1, 0.f, 2600.f, 25.f, 44.f, U | H)}), 200.f, 5200.f, 2.0f, 0},
			{Bm("audit_stave", Clip::SlashR, Cue::DrawBack, 1.45f, 120.f, 220.f, {Arc(0.66f, 0.80f, 100.f, -80.f, 330.f, 15.f, 24.f, 0, 360.f)}), 0.f, 330.f, 2.4f, 0},
			{Bm("audit_dune", Clip::HeavyDown, Cue::Stomp, 1.80f, -760.f, 100.f, {RingS(0.86f, 1.26f, 60.f, 560.f, 74.f, 13.f, 22.f, L)}), 0.f, 420.f, 2.6f, 0}}});
	b.push_back({"copper_herdsman", "The Copper Herdsman", "Who lost only one", Region::OchreExpanse,
		"His herd takes every blow meant for him. When he calls the stampede it leaves him bare. Ride wide round it, come at him from behind, then get down: a cut from the saddle only glances off the crook.",
		1750.f, 250.f, 70.f, 265.f, 320.f, false, 360.f, 1.05f,
		{{Bm("herd_hook", Clip::SlashR, Cue::DrawBack, 1.50f, 160.f, 220.f, {Arc(0.68f, 0.82f, 110.f, -80.f, 420.f, 19.f, 28.f)}), 0.f, 500.f, 3.f, 0},
			{Bm("herd_prod", Clip::Thrust, Cue::TwoTaps, 1.60f, 460.f, 200.f, {Thr(0.80f, 0.92f, 460.f, 50.f, 19.f, 30.f)}), 200.f, 1000.f, 2.2f, 0},
			{Bm("herd_bell", Clip::Raise, Cue::LowBell, 1.90f, 0.f, 90.f, {RingS(0.98f, 1.55f, 80.f, 800.f, 76.f, 18.f, 28.f, L)}), 0.f, 760.f, 1.6f, 0},
			{Bm("herd_brand", Clip::HeavyDown, Cue::Flash, 1.80f, 60.f, 200.f, {DiscS(1.04f, 1.18f, 300.f, 220.f, 26.f, 44.f, U | H)}), 120.f, 720.f, 1.5f, 0},
			{Bm("herd_whirl", Clip::HeavySweep, Cue::RaisedElbow, 2.10f, 160.f, 180.f, {Arc(0.84f, 1.00f, 150.f, -150.f, 420.f, 19.f, 28.f), Arc(1.34f, 1.52f, -150.f, 150.f, 430.f, 22.f, 32.f, H)}), 0.f, 520.f, 2.0f, 0},
			{Bm("herd_toss", Clip::Throw, Cue::Fan, 1.60f, 0.f, 220.f, {ShotS(0.86f, 3, 13.f, 1500.f, 13.f, 16.f)}), 420.f, 3600.f, 2.0f, 0},
			{Bm("herd_call", Clip::Raise, Cue::Chant, 1.70f, 0.f, 200.f, {DiscS(1.34f, 1.44f, 0.f, 160.f, 6.f, 10.f, 0)}), 0.f, 0.f, 0.f, 0},
			{Bm("herd_lean", Clip::Raise, Cue::None, 9.00f, 0.f, 60.f, {}), 0.f, 0.f, 0.f, 0}}});
	b.push_back({"pillar_bearer", "The Pillar Bearer", "Who will not put it down", Region::BasaltMarch,
		"When he drags the pillar, the floor is about to crack. The cracks widen before they burst. Stand close, between two of them, and the pillar sinks with him still holding it.",
		1950.f, 340.f, 140.f, 440.f, 250.f, true, 430.f, 1.15f,
		{{Bm("bearer_drop", Clip::HeavyDown, Cue::RaisedArms, 2.00f, 160.f, 140.f, {DiscS(1.02f, 1.16f, 320.f, 240.f, 26.f, 48.f)}), 0.f, 700.f, 3.f, 0},
			{Bm("bearer_swing", Clip::HeavySweep, Cue::RaisedElbow, 1.90f, 60.f, 130.f, {Arc(0.94f, 1.14f, 140.f, -120.f, 540.f, 21.f, 40.f, H, 460.f)}), 0.f, 600.f, 2.4f, 0},
			{Bm("bearer_stamp", Clip::HeavyDown, Cue::Stomp, 1.90f, 0.f, 60.f, {RingS(1.00f, 1.55f, 80.f, 820.f, 80.f, 17.f, 30.f, L)}), 0.f, 760.f, 1.6f, 0},
			{Bm("bearer_shove", Clip::Thrust, Cue::DrawBack, 1.70f, 480.f, 160.f, {Thr(0.84f, 1.00f, 480.f, 110.f, 21.f, 38.f, H, 460.f)}), 240.f, 1000.f, 2.2f, 0},
			{Bm("bearer_fall", Clip::Plunge, Cue::Crouch, 2.40f, 900.f, 150.f, {DiscS(1.40f, 1.55f, 60.f, 330.f, 28.f, 54.f, U | H)}), 560.f, 2800.f, 2.0f, 0},
			{Bm("bearer_mill", Clip::Spin, Cue::LowBell, 2.60f, 200.f, 110.f, {Arc(0.90f, 1.12f, 170.f, -170.f, 520.f, 18.f, 32.f), Arc(1.55f, 1.80f, -170.f, 170.f, 540.f, 21.f, 40.f, H)}), 0.f, 620.f, 2.0f, 1},
			{Bm("bearer_crack", Clip::HeavyDown, Cue::Scrape, 5.20f, 0.f, 120.f, {DiscS(1.20f, 1.32f, 190.f, 180.f, 22.f, 44.f, U | H)}), 0.f, 0.f, 0.f, 0}}});
	b.push_back({"cave_listener", "The Cave Listener", "Who has never seen you", Region::BasaltMarch,
		"It strikes at what it hears. When the roof comes down, step clear of the stones and then in among them: nothing you do there can be heard. It will come to the noise. Hit it from inside.",
		1700.f, 340.f, 120.f, 340.f, 430.f, true, 380.f, 1.0f,
		{{Bm("listener_rake", Clip::SlashR, Cue::DrawBack, 1.70f, 220.f, 220.f, {Arc(0.64f, 0.78f, 100.f, -70.f, 400.f, 15.f, 22.f), Arc(1.02f, 1.16f, -100.f, 70.f, 400.f, 16.f, 24.f)}), 0.f, 480.f, 3.f, 0},
			{Bm("listener_pick", Clip::HeavyDown, Cue::RaisedArms, 1.75f, 60.f, 190.f, {DiscS(0.96f, 1.08f, 260.f, 190.f, 24.f, 42.f, U | H)}), 0.f, 560.f, 2.0f, 0},
			{Bm("listener_lunge", Clip::Thrust, Cue::Crouch, 1.80f, 860.f, 200.f, {Thr(0.90f, 1.10f, 340.f, 90.f, 21.f, 36.f, H, 420.f)}), 340.f, 2000.f, 2.4f, 0},
			{Bm("listener_sweep", Clip::HeavySweep, Cue::RaisedElbow, 1.75f, 40.f, 150.f, {Arc(0.86f, 1.06f, 165.f, -165.f, 430.f, 18.f, 32.f)}), 0.f, 460.f, 2.0f, 0},
			{Bm("listener_drum", Clip::HeavyDown, Cue::Stomp, 1.90f, 0.f, 80.f, {RingS(0.98f, 1.52f, 80.f, 780.f, 78.f, 16.f, 28.f, L)}), 0.f, 740.f, 1.4f, 0},
			{Bm("listener_flurry", Clip::Thrust, Cue::TwoTaps, 2.40f, 420.f, 220.f, {Thr(0.70f, 0.80f, 380.f, 70.f, 12.f, 16.f), Thr(1.08f, 1.18f, 390.f, 70.f, 12.f, 16.f), Thr(1.50f, 1.62f, 410.f, 76.f, 17.f, 26.f)}), 0.f, 620.f, 2.2f, 1},
			{Bm("listener_click", Clip::Raise, Cue::Inhale, 2.10f, 0.f, 90.f, {RingS(1.05f, 1.70f, 80.f, 1500.f, 400.f, 12.f, 30.f, SF_Spirit)}), 0.f, 0.f, 0.f, 0},
			{Bm("listener_roar", Clip::Raise, Cue::Chant, 1.70f, 0.f, 120.f, {DiscS(1.16f, 1.26f, 0.f, 220.f, 8.f, 14.f, 0, 420.f)}), 0.f, 0.f, 0.f, 0}}});
}
} // namespace ab
