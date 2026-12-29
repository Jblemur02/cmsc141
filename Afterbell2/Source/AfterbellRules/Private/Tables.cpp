#include "ab/Arsenal.h"
#include <deque>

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
Move Plunge(const char* id, float r, float dmg, float guard)
{
	return Mv(id, Clip::Plunge, 0.62f, 0.45f, 0.62f, 0.f, {DiscS(0.02f, 0.14f, 40.f, r, dmg, guard, SF_Heavy | SF_Finisher)});
}

std::vector<WeaponDef> MakeWeapons()
{
	const int H = SF_Heavy, F = SF_Heavy | SF_Finisher;
	std::vector<WeaponDef> w;
	w.push_back({"refrain", "Refrain", "Second Voice", "A narrow sword that remembers the last thing it said.",
		"Land three pincers in one fight without being hit", 3, "Two Voices",
		{Mv("refrain_l1", Clip::SlashR, 0.46f, 0.25f, 0.24f, 70.f, {Arc(0.11f, 0.20f, 80.f, -70.f, 205.f, 20.f, 9.f)}),
			Mv("refrain_l2", Clip::SlashL, 0.46f, 0.25f, 0.24f, 70.f, {Arc(0.11f, 0.20f, -80.f, 70.f, 205.f, 21.f, 9.f)}),
			Mv("refrain_l3", Clip::SlashDown, 0.62f, 0.44f, 0.36f, 110.f, {Arc(0.18f, 0.30f, 60.f, -60.f, 225.f, 30.f, 15.f, SF_Finisher, 240.f)})},
		Mv("refrain_h", Clip::HeavyDown, 0.92f, 0.78f, 0.92f, 130.f, {Arc(0.40f, 0.52f, 40.f, -40.f, 240.f, 52.f, 28.f, H, 320.f)}),
		Mv("refrain_f", Clip::Thrust, 0.86f, 0.70f, 0.86f, 240.f, {Thr(0.28f, 0.40f, 300.f, 45.f, 60.f, 34.f, F, 420.f)}),
		Plunge("refrain_p", 190.f, 58.f, 36.f),
		{{"Held Breath", "Perfect parries store one more cut in every third exchange", ModEffect::ParryCharge, 3.f},
			{"Clear Tone", "Finishers restore 14 guard", ModEffect::GuardOnFinisher, 14.f}}, "steel", 18.f, 1});
	w.push_back({"toll_glaive", "Toll Glaive", "Golden Hour", "The Bellkeeper's glaive. Its halo opens into a crescent and sends low waves through a crowd.",
		"Catch three foes in one sweep", 3, "Evening Bell",
		{Mv("glaive_l1", Clip::SlashR, 0.62f, 0.38f, 0.36f, 60.f, {Arc(0.18f, 0.32f, 105.f, -95.f, 330.f, 23.f, 13.f)}),
			Mv("glaive_l2", Clip::SlashL, 0.60f, 0.37f, 0.35f, 60.f, {Arc(0.16f, 0.30f, -105.f, 95.f, 330.f, 24.f, 13.f)}),
			Mv("glaive_l3", Clip::Spin, 0.84f, 0.62f, 0.52f, 80.f, {Arc(0.24f, 0.48f, 180.f, -180.f, 340.f, 33.f, 20.f, SF_Finisher, 280.f)})},
		Mv("glaive_h", Clip::HeavySweep, 1.10f, 0.94f, 1.10f, 90.f, {Arc(0.48f, 0.66f, 130.f, -130.f, 370.f, 56.f, 36.f, H, 380.f)}),
		Mv("glaive_f", Clip::HeavySweep, 1.06f, 0.88f, 1.06f, 120.f, {Arc(0.38f, 0.58f, 150.f, -150.f, 390.f, 66.f, 44.f, F, 460.f)}),
		Plunge("glaive_p", 260.f, 60.f, 42.f),
		{{"Wide Water", "Golden Hour waves are half again as wide", ModEffect::WideWave, 1.5f},
			{"Clean Sweep", "A sweep that is never answered restores 18 guard", ModEffect::GuardOnCleanSweep, 18.f}}, "bronze", 40.f, 2});
	w.push_back({"spindle_knives", "Spindle Knives", "Red Loom", "The Silk Widow's blades. Wire between them trips anyone who follows.",
		"Trip three pursuers in one Red Loom", 3, "Last Stitch",
		{Mv("knives_l1", Clip::SlashR, 0.32f, 0.17f, 0.16f, 60.f, {Arc(0.07f, 0.13f, 70.f, -50.f, 160.f, 13.f, 6.f)}),
			Mv("knives_l2", Clip::SlashL, 0.32f, 0.17f, 0.16f, 60.f, {Arc(0.07f, 0.13f, -70.f, 50.f, 160.f, 13.f, 6.f)}),
			Mv("knives_l3", Clip::Punch, 0.50f, 0.34f, 0.28f, 120.f, {Thr(0.10f, 0.15f, 170.f, 45.f, 14.f, 7.f), Thr(0.19f, 0.25f, 185.f, 45.f, 16.f, 9.f, SF_Finisher)})},
		Mv("knives_h", Clip::Spin, 0.70f, 0.56f, 0.70f, 150.f, {Arc(0.24f, 0.32f, 160.f, -160.f, 180.f, 22.f, 12.f, H), Arc(0.36f, 0.44f, 160.f, -160.f, 180.f, 24.f, 14.f, H)}),
		Mv("knives_f", Clip::Throw, 0.72f, 0.56f, 0.72f, 60.f, {ShotS(0.22f, 2, 14.f, 2600.f, 30.f, 16.f, F)}),
		Plunge("knives_p", 150.f, 50.f, 26.f),
		{{"Tight Weave", "Kills with a finisher return one echo charge", ModEffect::ChargeOnKill, 1.f},
			{"Quick Hands", "Heavy attacks wind up 25% faster", ModEffect::FasterHeavy, 0.75f}}, "wire", 0.f, 3});
	w.push_back({"briar_spear", "Briar Spear", "Wild Hunt", "Cut from the Antler King's crown. A thrust becomes a rush you can steer.",
		"Pin two small foes in one rush", 2, "Root and Branch",
		{Mv("spear_l1", Clip::Thrust, 0.50f, 0.30f, 0.27f, 80.f, {Thr(0.14f, 0.22f, 320.f, 34.f, 20.f, 9.f)}),
			Mv("spear_l2", Clip::Thrust, 0.48f, 0.29f, 0.26f, 80.f, {Thr(0.13f, 0.21f, 320.f, 34.f, 20.f, 9.f)}),
			Mv("spear_l3", Clip::SlashR, 0.70f, 0.50f, 0.42f, 60.f, {Arc(0.20f, 0.34f, 95.f, -95.f, 310.f, 30.f, 17.f, SF_Finisher, 300.f)})},
		Mv("spear_h", Clip::Thrust, 0.96f, 0.82f, 0.96f, 260.f, {Thr(0.42f, 0.56f, 380.f, 45.f, 54.f, 30.f, H, 420.f)}),
		Mv("spear_f", Clip::SlashUp, 0.90f, 0.74f, 0.90f, 160.f, {Thr(0.30f, 0.42f, 360.f, 50.f, 62.f, 34.f, F | SF_Launch, 220.f)}),
		Plunge("spear_p", 180.f, 66.f, 34.f),
		{{"Long Thorn", "Reach grows by 15%", ModEffect::Reach, 1.15f},
			{"Sap", "Kills with a finisher restore 8 health", ModEffect::HealOnKill, 8.f}}, "wood", 55.f, 2});
	w.push_back({"dust_fans", "Dust Fans", "Pale Veil", "The Moth Oracle's wings, folded. They trade closeness for wind and show what hides.",
		"Reveal three hidden foes", 3, "Open Wing",
		{Mv("fans_l1", Clip::SlashR, 0.40f, 0.22f, 0.20f, 50.f, {Arc(0.09f, 0.18f, 100.f, -60.f, 185.f, 16.f, 7.f)}),
			Mv("fans_l2", Clip::SlashL, 0.40f, 0.22f, 0.20f, 50.f, {Arc(0.09f, 0.18f, -100.f, 60.f, 185.f, 16.f, 7.f)}),
			Mv("fans_l3", Clip::Spin, 0.62f, 0.44f, 0.36f, 40.f, {Arc(0.16f, 0.34f, 180.f, -180.f, 210.f, 26.f, 14.f, SF_Finisher, 260.f)})},
		Mv("fans_h", Clip::Cast, 0.86f, 0.70f, 0.86f, 0.f, {ShotS(0.36f, 3, 16.f, 1900.f, 20.f, 10.f, H)}),
		Mv("fans_f", Clip::Cast, 0.86f, 0.70f, 0.86f, -80.f, {ShotS(0.30f, 5, 14.f, 2100.f, 17.f, 9.f, F)}),
		Plunge("fans_p", 260.f, 44.f, 30.f),
		{{"Lift", "Spirit arts recover 20% faster while this is drawn", ModEffect::ArtHaste, 1.2f},
			{"Fold", "Counters deal 25% more", ModEffect::CounterDamage, 1.25f}}, "wind", -10.f, 3});
	w.push_back({"regent_swords", "Regent Swords", "Sixfold", "Two of the Porcelain Regent's six. The other four still follow.",
		"Land twelve ghost-blade hits in one Sixfold", 12, "Court Dismissed",
		{Mv("regent_l1", Clip::SlashR, 0.48f, 0.27f, 0.25f, 70.f, {Arc(0.11f, 0.18f, 90.f, -50.f, 215.f, 12.f, 6.f), Arc(0.17f, 0.24f, -90.f, 50.f, 215.f, 11.f, 6.f)}),
			Mv("regent_l2", Clip::SlashL, 0.48f, 0.27f, 0.25f, 70.f, {Arc(0.11f, 0.18f, -90.f, 50.f, 215.f, 12.f, 6.f), Arc(0.17f, 0.24f, 90.f, -50.f, 215.f, 11.f, 6.f)}),
			Mv("regent_l3", Clip::Overhead, 0.70f, 0.52f, 0.44f, 100.f, {Arc(0.20f, 0.30f, 45.f, -45.f, 230.f, 32.f, 20.f, SF_Finisher, 260.f)})},
		Mv("regent_h", Clip::HeavySweep, 0.98f, 0.84f, 0.98f, 120.f, {Arc(0.40f, 0.50f, 110.f, -60.f, 240.f, 27.f, 16.f, H), Arc(0.50f, 0.60f, -110.f, 60.f, 240.f, 28.f, 18.f, H, 320.f)}),
		Mv("regent_f", Clip::Overhead, 0.96f, 0.80f, 0.96f, 160.f, {Arc(0.32f, 0.44f, 70.f, -70.f, 260.f, 66.f, 42.f, F, 420.f)}),
		Plunge("regent_p", 200.f, 60.f, 38.f),
		{{"Lower Arms", "Finishers deal 18% more", ModEffect::FinisherDamage, 1.18f},
			{"Upper Arms", "Sixfold blades deal 25% more", ModEffect::AwakenDamage, 1.25f}}, "porcelain", 0.f, 3});
	w.push_back({"anchor_axe", "Anchor Axe", "Undertow", "Torn from the Keel Eater's jaw. Its chain brings small things to you, and you to large ones.",
		"Ride the chain to a giant and strike it", 1, "Drag Under",
		{Mv("axe_l1", Clip::SlashR, 0.72f, 0.46f, 0.43f, 80.f, {Arc(0.24f, 0.36f, 95.f, -65.f, 245.f, 30.f, 19.f)}),
			Mv("axe_l2", Clip::SlashL, 0.70f, 0.45f, 0.42f, 80.f, {Arc(0.22f, 0.34f, -95.f, 65.f, 245.f, 31.f, 19.f)}),
			Mv("axe_l3", Clip::Overhead, 0.96f, 0.74f, 0.62f, 110.f, {DiscS(0.36f, 0.46f, 170.f, 130.f, 44.f, 32.f, SF_Finisher)})},
		Mv("axe_h", Clip::HeavyDown, 1.24f, 1.08f, 1.24f, 140.f, {DiscS(0.60f, 0.72f, 190.f, 170.f, 74.f, 54.f, H, 460.f)}),
		Mv("axe_f", Clip::Spin, 1.20f, 1.02f, 1.20f, 60.f, {Arc(0.42f, 0.60f, 180.f, -180.f, 280.f, 44.f, 30.f, F), Arc(0.62f, 0.80f, 180.f, -180.f, 280.f, 46.f, 34.f, F, 480.f)}),
		Plunge("axe_p", 230.f, 80.f, 60.f),
		{{"Barnacle", "Finishers restore 16 guard", ModEffect::GuardOnFinisher, 16.f},
			{"Ballast", "Finishers deal 20% more", ModEffect::FinisherDamage, 1.2f}}, "iron", 35.f, 2});
	w.push_back({"cinder_maul", "Cinder Maul", "Heartfire", "The Kiln Saint's hammer. It keeps every blow you block and gives them back late.",
		"Release an eruption that holds 100 blocked force", 100, "Banked Coals",
		{Mv("maul_l1", Clip::SlashR, 0.80f, 0.52f, 0.48f, 60.f, {Arc(0.28f, 0.40f, 90.f, -70.f, 230.f, 34.f, 24.f)}),
			Mv("maul_l2", Clip::SlashL, 0.78f, 0.51f, 0.47f, 60.f, {Arc(0.26f, 0.38f, -90.f, 70.f, 230.f, 35.f, 24.f)}),
			Mv("maul_l3", Clip::Overhead, 1.02f, 0.80f, 0.68f, 80.f, {DiscS(0.42f, 0.52f, 150.f, 160.f, 50.f, 40.f, SF_Finisher)})},
		Mv("maul_h", Clip::HeavyDown, 1.36f, 1.18f, 1.36f, 90.f, {DiscS(0.68f, 0.80f, 170.f, 210.f, 84.f, 66.f, H, 520.f)}),
		Mv("maul_f", Clip::HeavyDown, 1.24f, 1.08f, 1.24f, 120.f, {DiscS(0.52f, 0.64f, 180.f, 230.f, 90.f, 70.f, F, 560.f)}),
		Plunge("maul_p", 290.f, 88.f, 70.f),
		{{"Bellows", "Heavy attacks wind up 20% faster", ModEffect::FasterHeavy, 0.8f},
			{"White Heat", "Heartfire eruptions deal 30% more", ModEffect::AwakenDamage, 1.3f}}, "stone", 25.f, 2});
	w.push_back({"shard_rapier", "Shard Rapier", "Prism", "The Glass Dancer's point. Every dodge leaves someone else standing there.",
		"Swap with a decoy and strike from behind", 1, "Curtain Call",
		{Mv("rapier_l1", Clip::Thrust, 0.36f, 0.20f, 0.18f, 80.f, {Thr(0.09f, 0.15f, 250.f, 26.f, 16.f, 6.f)}),
			Mv("rapier_l2", Clip::Thrust, 0.36f, 0.20f, 0.18f, 80.f, {Thr(0.09f, 0.15f, 250.f, 26.f, 17.f, 6.f)}),
			Mv("rapier_l3", Clip::Thrust, 0.56f, 0.40f, 0.33f, 150.f, {Thr(0.12f, 0.16f, 260.f, 26.f, 13.f, 6.f), Thr(0.19f, 0.23f, 260.f, 26.f, 13.f, 6.f), Thr(0.26f, 0.31f, 280.f, 28.f, 16.f, 8.f, SF_Finisher)})},
		Mv("rapier_h", Clip::Thrust, 0.78f, 0.64f, 0.78f, 320.f, {Thr(0.32f, 0.44f, 310.f, 34.f, 50.f, 22.f, H, 260.f)}),
		Mv("rapier_f", Clip::Thrust, 0.80f, 0.66f, 0.80f, 380.f, {Thr(0.26f, 0.38f, 330.f, 38.f, 62.f, 26.f, F, 300.f)}),
		Plunge("rapier_p", 140.f, 62.f, 28.f),
		{{"Facet", "Counters deal 30% more", ModEffect::CounterDamage, 1.3f},
			{"Refraction", "Kills with a finisher return one echo charge", ModEffect::ChargeOnKill, 1.f}}, "glass", 70.f, 1});
	w.push_back({"frost_shield", "Frost Shield", "Winter Gate", "The Snow Marshal's wall. It opens into a gate that sends arrows home.",
		"Redirect three projectiles in one Winter Gate", 3, "Shut the Pass",
		{Mv("shield_l1", Clip::Punch, 0.52f, 0.32f, 0.29f, 80.f, {Arc(0.14f, 0.23f, 70.f, -50.f, 180.f, 20.f, 14.f)}),
			Mv("shield_l2", Clip::SlashL, 0.52f, 0.32f, 0.29f, 80.f, {Arc(0.14f, 0.23f, -80.f, 60.f, 185.f, 21.f, 14.f)}),
			Mv("shield_l3", Clip::Charge, 0.72f, 0.54f, 0.44f, 220.f, {Thr(0.20f, 0.36f, 170.f, 80.f, 30.f, 28.f, SF_Finisher, 420.f)})},
		Mv("shield_h", Clip::Overhead, 0.98f, 0.84f, 0.98f, 100.f, {DiscS(0.46f, 0.56f, 130.f, 150.f, 48.f, 46.f, H, 420.f)}),
		Mv("shield_f", Clip::Charge, 0.96f, 0.80f, 0.96f, 380.f, {Thr(0.28f, 0.50f, 190.f, 95.f, 56.f, 58.f, F, 620.f)}),
		Plunge("shield_p", 220.f, 58.f, 56.f),
		{{"Packed Snow", "Finishers restore 22 guard", ModEffect::GuardOnFinisher, 22.f},
			{"Whiteout", "Counters deal 25% more", ModEffect::CounterDamage, 1.25f}}, "ice", -25.f, 1});
	w.push_back({"hush_bow", "Hush Bow", "Silent Rain", "Strung by the Mute Choir. A charged shot comes down later, somewhere else.",
		"Hit three foes with one falling volley", 3, "Rest Mark",
		{Mv("bow_l1", Clip::Bow, 0.52f, 0.34f, 0.28f, -20.f, {ShotS(0.20f, 1, 0.f, 3600.f, 17.f, 6.f)}),
			Mv("bow_l2", Clip::Bow, 0.50f, 0.33f, 0.27f, -20.f, {ShotS(0.19f, 1, 0.f, 3600.f, 17.f, 6.f)}),
			Mv("bow_l3", Clip::SlashUp, 0.62f, 0.46f, 0.36f, 90.f, {Arc(0.16f, 0.26f, 80.f, -80.f, 200.f, 28.f, 16.f, SF_Finisher, 420.f)})},
		Mv("bow_h", Clip::Bow, 0.96f, 0.80f, 0.96f, 0.f, {ShotS(0.52f, 1, 0.f, 5200.f, 50.f, 24.f, H)}),
		Mv("bow_f", Clip::Bow, 0.90f, 0.74f, 0.90f, -160.f, {ShotS(0.34f, 3, 7.f, 4200.f, 24.f, 12.f, F)}),
		Plunge("bow_p", 170.f, 48.f, 28.f),
		{{"Downpour", "Silent Rain deals 25% more", ModEffect::AwakenDamage, 1.25f},
			{"Soft Step", "Kills with a finisher restore 8 health", ModEffect::HealOnKill, 8.f}}, "string", 80.f, 2});
	w.push_back({"mason_staff", "Mason Staff", "Stone Path", "The Gate Sculptor's rule. It raises the ground where you need ground.",
		"Land a plunge from a raised pillar", 1, "Keystone",
		{Mv("staff_l1", Clip::SlashR, 0.50f, 0.30f, 0.27f, 60.f, {Arc(0.13f, 0.23f, 100.f, -80.f, 280.f, 19.f, 12.f)}),
			Mv("staff_l2", Clip::Thrust, 0.48f, 0.30f, 0.27f, 80.f, {Thr(0.13f, 0.21f, 310.f, 40.f, 20.f, 12.f)}),
			Mv("staff_l3", Clip::Spin, 0.76f, 0.56f, 0.46f, 60.f, {Arc(0.20f, 0.42f, 180.f, -180.f, 285.f, 30.f, 22.f, SF_Finisher, 300.f)})},
		Mv("staff_h", Clip::HeavyDown, 1.04f, 0.88f, 1.04f, 80.f, {DiscS(0.50f, 0.60f, 220.f, 150.f, 54.f, 44.f, H, 380.f)}),
		Mv("staff_f", Clip::HeavyDown, 1.04f, 0.88f, 1.04f, 100.f, {DiscS(0.42f, 0.52f, 230.f, 190.f, 62.f, 54.f, F | SF_Launch, 200.f)}),
		Plunge("staff_p", 260.f, 72.f, 56.f),
		{{"Plumb Line", "Reach grows by 12%", ModEffect::Reach, 1.12f},
			{"Capstone", "Finishers deal 18% more", ModEffect::FinisherDamage, 1.18f}}, "stone", 45.f, 2});
	w.push_back({"oar_of_night", "Oar of Night", "Return Tide", "The Ferryman's oar. It remembers where you stood, and can put you back once.",
		"Rewind eight metres and land the returning cut", 1, "Far Shore",
		{Mv("oar_l1", Clip::SlashR, 0.64f, 0.40f, 0.37f, 70.f, {Arc(0.19f, 0.32f, 110.f, -90.f, 320.f, 26.f, 15.f)}),
			Mv("oar_l2", Clip::SlashL, 0.62f, 0.39f, 0.36f, 70.f, {Arc(0.17f, 0.30f, -110.f, 90.f, 320.f, 27.f, 15.f)}),
			Mv("oar_l3", Clip::Overhead, 0.88f, 0.66f, 0.54f, 120.f, {Arc(0.28f, 0.42f, 70.f, -70.f, 340.f, 40.f, 26.f, SF_Finisher, 320.f)})},
		Mv("oar_h", Clip::HeavySweep, 1.12f, 0.96f, 1.12f, 120.f, {Arc(0.50f, 0.68f, 140.f, -140.f, 360.f, 64.f, 42.f, H, 420.f)}),
		Mv("oar_f", Clip::HeavySweep, 1.10f, 0.92f, 1.10f, 160.f, {Arc(0.36f, 0.50f, 120.f, -120.f, 360.f, 38.f, 24.f, F), Arc(0.60f, 0.76f, -140.f, 140.f, 370.f, 44.f, 30.f, F, 480.f)}),
		Plunge("oar_p", 270.f, 74.f, 48.f),
		{{"Undertide", "Return Tide's cut deals 40% more", ModEffect::AwakenDamage, 1.4f},
			{"Slack Water", "Every third perfect parry stores an extra cut", ModEffect::ParryCharge, 3.f}}, "water", 30.f, 2});
	AddArms(w);
	return w;
}

std::vector<BossDef> MakeBosses()
{
	const int U = SF_Unblockable, H = SF_Heavy;
	std::vector<BossDef> b;
	b.push_back({"bellkeeper", "The Bellkeeper", "Who tolls for the ferry", Region::Crownreach,
		"A raised elbow means two diagonal cuts. Two taps warn of a thrust. A low bell and a widening ring call the sweep: dodge through it.",
		1000.f, 140.f, 60.f, 260.f, 330.f, false, 300.f, 1.05f,
		{{Mv("bell_cuts", Clip::SlashDown, 1.90f, 0.f, 0.f, 260.f, {Arc(0.70f, 0.86f, 100.f, -60.f, 390.f, 15.f, 26.f), Arc(1.18f, 1.34f, -100.f, 60.f, 400.f, 16.f, 28.f)}, Cue::RaisedElbow, 200.f), 0.f, 560.f, 3.f, 0},
			{Mv("bell_thrust", Clip::Thrust, 1.60f, 0.f, 0.f, 420.f, {Thr(0.80f, 0.94f, 420.f, 48.f, 20.f, 34.f)}, Cue::TwoTaps, 220.f), 220.f, 900.f, 2.f, 0},
			{Mv("bell_sweep", Clip::HeavySweep, 2.20f, 0.f, 0.f, 80.f, {Arc(1.10f, 1.34f, 170.f, -170.f, 460.f, 28.f, 60.f, U | H, 520.f)}, Cue::LowBell, 150.f), 0.f, 480.f, 1.6f, 0},
			{Mv("bell_step", Clip::Overhead, 1.70f, 0.f, 0.f, 520.f, {DiscS(0.90f, 1.02f, 180.f, 190.f, 22.f, 38.f)}, Cue::Crouch, 200.f), 420.f, 1100.f, 1.4f, 1}}});
	b.push_back({"silk_widow", "The Silk Widow", "Mender of the bazaar roofs", Region::Crownreach,
		"She hangs from four web anchors and heals while they hold. Cut them to bring her down.",
		1050.f, 120.f, 70.f, 230.f, 420.f, false, 420.f, 0.95f,
		{{Mv("widow_rake", Clip::SlashR, 1.40f, 0.f, 0.f, 220.f, {Arc(0.52f, 0.64f, 90.f, -70.f, 300.f, 14.f, 18.f), Arc(0.80f, 0.92f, -90.f, 70.f, 300.f, 14.f, 18.f)}, Cue::DrawBack), 0.f, 460.f, 3.f, 0},
			{Mv("widow_needles", Clip::Throw, 1.50f, 0.f, 0.f, -120.f, {ShotS(0.70f, 5, 9.f, 1700.f, 12.f, 12.f)}, Cue::Fan), 300.f, 1600.f, 2.4f, 0},
			{Mv("widow_drop", Clip::Plunge, 1.90f, 0.f, 0.f, 500.f, {DiscS(1.05f, 1.18f, 60.f, 230.f, 24.f, 40.f, U | H)}, Cue::Dive, 260.f), 200.f, 1100.f, 1.5f, 0},
			{Mv("widow_net", Clip::Cast, 1.70f, 0.f, 0.f, 0.f, {RingS(0.90f, 1.50f, 100.f, 620.f, 60.f, 14.f, 24.f, SF_Low)}, Cue::RaisedArms), 0.f, 600.f, 1.2f, 1}}});
	b.push_back({"antler_king", "The Antler King", "The wood that walks", Region::CedarVale,
		"His charge cannot turn once it starts. Stand before a dead tree and step aside.",
		1250.f, 200.f, 95.f, 330.f, 380.f, true, 380.f, 1.1f,
		{{Mv("antler_toss", Clip::SlashUp, 1.50f, 0.f, 0.f, 140.f, {Arc(0.66f, 0.82f, 70.f, -70.f, 380.f, 18.f, 28.f)}, Cue::DrawBack), 0.f, 480.f, 3.f, 0},
			{Mv("antler_charge", Clip::Charge, 3.00f, 0.f, 0.f, 0.f, {Thr(1.10f, 2.70f, 190.f, 110.f, 28.f, 55.f, U | H, 720.f)}, Cue::Scrape, 130.f), 380.f, 2600.f, 2.8f, 0},
			{Mv("antler_stomp", Clip::HeavyDown, 1.80f, 0.f, 0.f, 0.f, {RingS(0.90f, 1.40f, 60.f, 560.f, 70.f, 18.f, 30.f, SF_Low)}, Cue::Stomp), 0.f, 520.f, 1.6f, 0},
			{Mv("antler_roots", Clip::Raise, 2.00f, 0.f, 0.f, 0.f, {DiscS(1.00f, 1.15f, 420.f, 260.f, 20.f, 30.f, U | H)}, Cue::RaisedArms), 260.f, 900.f, 1.2f, 1}}});
	b.push_back({"moth_oracle", "The Moth Oracle", "Who dreams for the blind", Region::CedarVale,
		"Only the true Oracle casts a shadow. Striking a copy scatters blinding dust.",
		1400.f, 140.f, 60.f, 240.f, 380.f, false, 640.f, 0.95f,
		{{Mv("moth_dust", Clip::Cast, 1.60f, 0.f, 0.f, 0.f, {ShotS(0.80f, 7, 12.f, 1000.f, 9.f, 10.f, SF_Spirit)}, Cue::Fan), 200.f, 1800.f, 3.f, 0},
			{Mv("moth_wing", Clip::Spin, 1.80f, 0.f, 0.f, 260.f, {Arc(0.62f, 0.86f, 150.f, -150.f, 330.f, 18.f, 24.f), Arc(1.06f, 1.24f, -120.f, 120.f, 340.f, 18.f, 24.f)}, Cue::DrawBack), 0.f, 460.f, 3.2f, 0},
			{Mv("moth_scream", Clip::Raise, 2.10f, 0.f, 0.f, 0.f, {RingS(1.10f, 1.70f, 80.f, 760.f, 400.f, 18.f, 34.f, SF_Spirit | SF_Fear)}, Cue::Inhale), 0.f, 800.f, 1.3f, 0},
			{Mv("moth_dive", Clip::Plunge, 1.80f, 0.f, 0.f, 700.f, {Thr(0.95f, 1.15f, 260.f, 80.f, 22.f, 36.f, H)}, Cue::Dive), 400.f, 1500.f, 1.4f, 1}}});
	b.push_back({"porcelain_regent", "The Porcelain Regent", "Six hands, one crown", Region::DrownedHarbor,
		"Three pairs of arms. Break a pair between volleys. A heavy sweep or a clean parry staggers the lower arms.",
		1600.f, 180.f, 130.f, 520.f, 260.f, true, 520.f, 1.15f,
		{{Mv("regent_volley", Clip::Raise, 2.30f, 0.f, 0.f, 120.f, {Arc(0.80f, 0.96f, 80.f, -40.f, 640.f, 18.f, 26.f), Arc(1.22f, 1.38f, -80.f, 40.f, 640.f, 18.f, 26.f), Arc(1.64f, 1.80f, 60.f, -60.f, 660.f, 24.f, 32.f)}, Cue::RaisedArms, 150.f), 0.f, 820.f, 3.f, 0},
			{Mv("regent_cross", Clip::HeavySweep, 1.80f, 0.f, 0.f, 200.f, {Arc(0.90f, 1.06f, 130.f, -130.f, 600.f, 27.f, 38.f, H)}, Cue::RaisedElbow, 140.f), 0.f, 700.f, 2.f, 0},
			{Mv("regent_pin", Clip::Overhead, 1.90f, 0.f, 0.f, 260.f, {DiscS(1.00f, 1.14f, 420.f, 190.f, 32.f, 44.f, U | H)}, Cue::Flash, 180.f), 260.f, 900.f, 1.4f, 0},
			{Mv("regent_tide", Clip::Spin, 2.20f, 0.f, 0.f, 0.f, {RingS(1.10f, 1.80f, 120.f, 900.f, 80.f, 18.f, 30.f, SF_Low)}, Cue::LowBell, 60.f), 0.f, 900.f, 1.3f, 1}}});
	b.push_back({"keel_eater", "The Keel Eater", "What the fleet fed", Region::DrownedHarbor,
		"It circles on an old anchor chain. Jump the wake, then break the chain while it rests.",
		1300.f, 200.f, 150.f, 380.f, 520.f, true, 640.f, 1.25f,
		{{Mv("keel_wake", Clip::Spin, 2.00f, 0.f, 0.f, 0.f, {RingS(0.95f, 1.75f, 120.f, 1100.f, 85.f, 20.f, 40.f, SF_Low | SF_Wake)}, Cue::Dive, 60.f), 0.f, 1400.f, 2.6f, 0},
			{Mv("keel_bite", Clip::Thrust, 1.60f, 0.f, 0.f, 520.f, {Thr(0.78f, 0.98f, 430.f, 120.f, 24.f, 42.f, H)}, Cue::DrawBack, 180.f), 200.f, 1200.f, 2.6f, 0},
			{Mv("keel_tail", Clip::HeavySweep, 1.70f, 0.f, 0.f, 0.f, {Arc(0.82f, 1.04f, 160.f, -60.f, 560.f, 18.f, 30.f)}, Cue::RaisedElbow, 120.f), 0.f, 640.f, 2.f, 0},
			{Mv("keel_breach", Clip::Plunge, 2.40f, 0.f, 0.f, 900.f, {DiscS(1.45f, 1.60f, 100.f, 340.f, 30.f, 50.f, U | H)}, Cue::Crouch, 160.f), 500.f, 2000.f, 1.2f, 1}}});
	b.push_back({"kiln_saint", "The Kiln Saint", "Keeper of the last fire", Region::AshSteps,
		"The forge heats as you fight. Strike the three vents before the floor ignites.",
		1600.f, 240.f, 120.f, 420.f, 270.f, true, 420.f, 1.2f,
		{{Mv("kiln_hammer", Clip::HeavyDown, 1.80f, 0.f, 0.f, 180.f, {DiscS(0.95f, 1.08f, 280.f, 220.f, 26.f, 46.f)}, Cue::RaisedArms, 150.f), 0.f, 620.f, 3.f, 0},
			{Mv("kiln_sweep", Clip::HeavySweep, 1.60f, 0.f, 0.f, 120.f, {Arc(0.78f, 0.96f, 120.f, -100.f, 470.f, 20.f, 34.f)}, Cue::RaisedElbow, 150.f), 0.f, 560.f, 2.4f, 0},
			{Mv("kiln_embers", Clip::Cast, 1.70f, 0.f, 0.f, 0.f, {ShotS(0.85f, 5, 16.f, 1200.f, 12.f, 14.f)}, Cue::Inhale, 200.f), 400.f, 1800.f, 1.8f, 0},
			{Mv("kiln_brand", Clip::Overhead, 2.20f, 0.f, 0.f, 240.f, {DiscS(1.20f, 1.34f, 300.f, 260.f, 34.f, 60.f, U | H)}, Cue::Flash, 140.f), 0.f, 700.f, 1.3f, 1}}});
	b.push_back({"glass_dancer", "The Glass Dancer", "Last night, every night", Region::AshSteps,
		"You cannot see her on the mirror floor, only where her feet land. Strike there.",
		1300.f, 130.f, 55.f, 230.f, 560.f, false, 330.f, 0.85f,
		{{Mv("dancer_flurry", Clip::Thrust, 1.70f, 0.f, 0.f, 320.f, {Thr(0.58f, 0.66f, 300.f, 36.f, 10.f, 14.f), Thr(0.84f, 0.92f, 300.f, 36.f, 10.f, 14.f), Thr(1.14f, 1.24f, 330.f, 40.f, 15.f, 20.f)}, Cue::DrawBack, 300.f), 0.f, 620.f, 3.f, 0},
			{Mv("dancer_pirouette", Clip::Spin, 1.50f, 0.f, 0.f, 200.f, {Arc(0.62f, 0.88f, 180.f, -180.f, 300.f, 16.f, 22.f)}, Cue::RaisedArms, 240.f), 0.f, 420.f, 2.f, 0},
			{Mv("dancer_leap", Clip::Plunge, 1.60f, 0.f, 0.f, 760.f, {Thr(0.88f, 1.04f, 280.f, 60.f, 22.f, 34.f, U | H)}, Cue::Flash, 280.f), 400.f, 1400.f, 1.5f, 0},
			{Mv("dancer_shards", Clip::Cast, 1.50f, 0.f, 0.f, -260.f, {ShotS(0.72f, 7, 11.f, 1900.f, 9.f, 9.f)}, Cue::Fan, 260.f), 250.f, 1600.f, 1.4f, 1}}});
	b.push_back({"snow_marshal", "The Snow Marshal", "Who held the pass too long", Region::WhiteCrown,
		"His shield stops everything from the front. Slip the charge and strike his flank.",
		1250.f, 190.f, 85.f, 290.f, 360.f, false, 640.f, 1.0f,
		{{Mv("marshal_bash", Clip::Punch, 1.40f, 0.f, 0.f, 200.f, {Arc(0.62f, 0.76f, 60.f, -60.f, 290.f, 17.f, 38.f)}, Cue::DrawBack, 170.f), 0.f, 420.f, 3.f, 0},
			{Mv("marshal_charge", Clip::Charge, 2.60f, 0.f, 0.f, 0.f, {Thr(1.00f, 2.00f, 180.f, 95.f, 26.f, 60.f, U | H, 700.f)}, Cue::Scrape, 110.f), 240.f, 2400.f, 3.4f, 0},
			{Mv("marshal_spear", Clip::Thrust, 1.60f, 0.f, 0.f, 240.f, {Thr(0.72f, 0.82f, 400.f, 44.f, 15.f, 22.f), Thr(1.08f, 1.18f, 420.f, 44.f, 17.f, 24.f)}, Cue::TwoTaps, 190.f), 180.f, 720.f, 2.4f, 0},
			{Mv("marshal_quake", Clip::HeavyDown, 1.90f, 0.f, 0.f, 0.f, {RingS(1.00f, 1.55f, 80.f, 700.f, 75.f, 20.f, 32.f, SF_Low)}, Cue::Stomp, 100.f), 0.f, 620.f, 1.4f, 1}}});
	b.push_back({"mute_choir", "The Mute Choir", "Four throats, one breath", Region::WhiteCrown,
		"Four singers breathe in turn. Strike each one as it inhales, in order, to break the hymn.",
		1400.f, 160.f, 70.f, 300.f, 240.f, false, 900.f, 1.3f,
		{{Mv("choir_note", Clip::Cast, 1.70f, 0.f, 0.f, 0.f, {ShotS(0.90f, 3, 14.f, 1300.f, 11.f, 16.f, SF_Spirit)}, Cue::Inhale, 200.f), 200.f, 2200.f, 3.f, 0},
			{Mv("choir_bow", Clip::Bow, 1.60f, 0.f, 0.f, 0.f, {ShotS(0.85f, 1, 0.f, 3000.f, 17.f, 26.f)}, Cue::DrawBack, 240.f), 500.f, 2600.f, 2.f, 0},
			{Mv("choir_wail", Clip::Raise, 2.10f, 0.f, 0.f, 0.f, {RingS(1.10f, 1.80f, 80.f, 820.f, 400.f, 15.f, 36.f, SF_Spirit | SF_Fear)}, Cue::RaisedArms, 100.f), 0.f, 760.f, 1.5f, 0},
			{Mv("choir_strike", Clip::SlashR, 1.40f, 0.f, 0.f, 180.f, {Arc(0.62f, 0.78f, 100.f, -80.f, 330.f, 18.f, 26.f)}, Cue::RaisedElbow, 200.f), 0.f, 420.f, 2.2f, 0}}});
	b.push_back({"gate_sculptor", "The Gate Sculptor", "Who left the bridge unfinished", Region::HangingCourt,
		"He works on moving slabs. Cross to him while his hammer is stuck in the stone.",
		1900.f, 260.f, 140.f, 500.f, 260.f, true, 460.f, 1.2f,
		{{Mv("sculptor_hammer", Clip::HeavyDown, 2.50f, 0.f, 0.f, 200.f, {DiscS(1.05f, 1.18f, 340.f, 260.f, 28.f, 52.f)}, Cue::RaisedArms, 140.f), 0.f, 760.f, 3.2f, 0},
			{Mv("sculptor_chisel", Clip::Thrust, 1.60f, 0.f, 0.f, 260.f, {Thr(0.80f, 0.92f, 520.f, 60.f, 22.f, 34.f)}, Cue::TwoTaps, 170.f), 200.f, 900.f, 2.2f, 0},
			{Mv("sculptor_slab", Clip::Cast, 1.90f, 0.f, 0.f, 0.f, {ShotS(0.95f, 3, 12.f, 1500.f, 18.f, 30.f)}, Cue::Stomp, 200.f), 500.f, 2400.f, 2.f, 0},
			{Mv("sculptor_quake", Clip::HeavyDown, 2.40f, 0.f, 0.f, 0.f, {RingS(1.10f, 1.80f, 100.f, 900.f, 80.f, 22.f, 36.f, SF_Low), RingS(1.45f, 2.10f, 100.f, 900.f, 80.f, 22.f, 36.f, SF_Low)}, Cue::Crouch, 60.f), 0.f, 900.f, 1.4f, 1}}});
	b.push_back({"last_ferryman", "The Last Ferryman", "He has waited for you both", Region::HangingCourt,
		"He borrows every lesson you have learned and pairs them in ways you have not seen.",
		2300.f, 240.f, 75.f, 300.f, 400.f, false, 360.f, 0.9f,
		{{Mv("ferry_elbow_thrust", Clip::SlashDown, 2.00f, 0.f, 0.f, 420.f, {Arc(0.66f, 0.80f, 100.f, -60.f, 400.f, 18.f, 28.f), Thr(1.24f, 1.36f, 460.f, 48.f, 24.f, 36.f)}, Cue::RaisedElbow, 210.f), 0.f, 700.f, 3.f, 0},
			{Mv("ferry_taps_ring", Clip::Thrust, 2.30f, 0.f, 0.f, 260.f, {Thr(0.74f, 0.86f, 440.f, 48.f, 20.f, 32.f), RingS(1.30f, 1.90f, 80.f, 800.f, 80.f, 18.f, 28.f, SF_Low)}, Cue::TwoTaps, 210.f), 0.f, 820.f, 2.4f, 0},
			{Mv("ferry_bell_volley", Clip::HeavySweep, 2.60f, 0.f, 0.f, 120.f, {Arc(1.00f, 1.22f, 170.f, -170.f, 470.f, 28.f, 56.f, U | H, 460.f), ShotS(1.70f, 5, 14.f, 1700.f, 12.f, 12.f, SF_Spirit)}, Cue::LowBell, 150.f), 0.f, 620.f, 1.8f, 0},
			{Mv("ferry_charge_cut", Clip::Charge, 2.60f, 0.f, 0.f, 900.f, {Thr(0.95f, 1.35f, 220.f, 80.f, 22.f, 36.f, H), Arc(1.70f, 1.90f, 150.f, -150.f, 420.f, 22.f, 34.f)}, Cue::Scrape, 150.f), 420.f, 1800.f, 2.f, 1},
			{Mv("ferry_dark", Clip::Raise, 2.80f, 0.f, 0.f, 0.f, {RingS(1.20f, 1.90f, 90.f, 900.f, 80.f, 20.f, 30.f, SF_Low), DiscS(2.05f, 2.18f, 0.f, 330.f, 32.f, 60.f, U | H)}, Cue::Inhale, 80.f), 0.f, 900.f, 1.4f, 2}}});
	// The far shore. Each borrows the cuts of a guardian of the first shore until its own fight is written.
	struct Borrowed { const char* id; const char* name; const char* title; Region region; const char* lesson; Boss from; };
	const Borrowed others[] = {
		{"lock_warden", "The Lock Warden", "Who sells the river by the hour", Region::ReedDelta, "He shuts one gate as he opens another. Stand in the gap between them and his guard is behind the water.", Boss::SnowMarshal},
		{"basket_maker", "The Basket Maker", "Who weaves whatever is missing", Region::ReedDelta, "Only one of her figures leaves a wake in the reeds. The others are baskets.", Boss::SilkWidow},
		{"sand_auditor", "The Sand Auditor", "Every grain accounted for", Region::OchreExpanse, "The hand he raises before a volley tells you how it will fall.", Boss::MothOracle},
		{"copper_herdsman", "The Copper Herdsman", "Who lost only one", Region::OchreExpanse, "Ride around the stampede. Close on foot when the herd has passed.", Boss::AntlerKing},
		{"pillar_bearer", "The Pillar Bearer", "Who will not put it down", Region::BasaltMarch, "The cracks widen before they burst. Step between them.", Boss::KilnSaint},
		{"cave_listener", "The Cave Listener", "Who has never seen you", Region::BasaltMarch, "It strikes at footsteps. Falling rubble is louder than you are.", Boss::KeelEater},
		{"graftmother", "The Graftmother", "Whose orchard remembers", Region::OrchardOfNames, "One root is lit. Cut it before it reaches her and she cannot mend.", Boss::AntlerKing},
		{"wax_notary", "The Wax Notary", "Signed, sealed and kept", Region::OrchardOfNames, "The seal on his chest matches his stance. Break the right one and the deed is void.", Boss::PorcelainRegent},
		{"lensmaker", "The Lensmaker", "Who sold the sunrise", Region::MirrorCoast, "The light turns with the reflector. Stand in its shadow.", Boss::GlassDancer},
		{"reef_knight", "The Reef Knight", "Who swore to the low tide", Region::MirrorCoast, "When the water draws back you can see the foot he stands on.", Boss::Bellkeeper},
		{"archivist", "The Archivist", "Who has read you already", Region::StillwaterReach, "He copies the last thing you did. Catch the page before he finishes it.", Boss::LastFerryman},
		{"keeper_of_fares", "The Keeper of Fares", "One coin each way", Region::StillwaterReach, "Watch which hand closes on the coin. The empty one is the way in.", Boss::PorcelainRegent}};
	static std::deque<std::string> keep;
	for (const Borrowed& r : others)
	{
		BossDef d = b[static_cast<size_t>(r.from)];
		d.id = r.id; d.name = r.name; d.title = r.title; d.region = r.region; d.lesson = r.lesson; d.built = false;
		for (BossMove& m : d.moves) { keep.push_back(std::string(r.id) + "_" + m.move.id); m.move.id = keep.back().c_str(); }
		b.push_back(std::move(d));
	}
	return b;
}

std::vector<FoeDef> MakeFoes()
{
	const int U = SF_Unblockable, H = SF_Heavy;
	std::vector<FoeDef> f;
	f.push_back({"watchman", "Ferry Watchman", 95.f, 50.f, 38.f, 180.f, 340.f, true, false, false, 190.f, 1.5f, 40,
		{Mv("watch_cut", Clip::SlashR, 1.20f, 0.f, 0.f, 120.f, {Arc(0.55f, 0.68f, 80.f, -60.f, 210.f, 10.f, 16.f)}, Cue::DrawBack), Mv("watch_double", Clip::SlashL, 1.60f, 0.f, 0.f, 160.f, {Arc(0.60f, 0.72f, -80.f, 60.f, 210.f, 9.f, 14.f), Arc(0.98f, 1.10f, 80.f, -60.f, 210.f, 11.f, 16.f)}, Cue::RaisedElbow)}});
	f.push_back({"halberdier", "Gate Halberdier", 130.f, 70.f, 40.f, 190.f, 300.f, true, false, false, 300.f, 1.7f, 55,
		{Mv("halberd_thrust", Clip::Thrust, 1.40f, 0.f, 0.f, 160.f, {Thr(0.68f, 0.80f, 330.f, 36.f, 13.f, 20.f)}, Cue::TwoTaps), Mv("halberd_sweep", Clip::HeavySweep, 1.70f, 0.f, 0.f, 80.f, {Arc(0.86f, 1.02f, 120.f, -100.f, 320.f, 16.f, 26.f, H)}, Cue::RaisedElbow)}});
	f.push_back({"slinger", "Rooftop Slinger", 70.f, 35.f, 36.f, 175.f, 320.f, true, false, false, 1000.f, 1.9f, 45,
		{Mv("sling_shot", Clip::Throw, 1.40f, 0.f, 0.f, 0.f, {ShotS(0.75f, 1, 0.f, 1700.f, 10.f, 14.f)}, Cue::DrawBack, 260.f)}});
	f.push_back({"chanter", "Ash Chanter", 80.f, 40.f, 36.f, 180.f, 240.f, true, false, false, 900.f, 2.4f, 70,
		{Mv("chant_burst", Clip::Cast, 2.60f, 0.f, 0.f, 0.f, {ShotS(1.80f, 5, 15.f, 1200.f, 11.f, 12.f, SF_Spirit | SF_Chant)}, Cue::Chant, 220.f)}});
	f.push_back({"hound", "Lantern Hound", 60.f, 25.f, 40.f, 110.f, 620.f, true, false, false, 240.f, 1.2f, 35,
		{Mv("hound_leap", Clip::Charge, 1.10f, 0.f, 0.f, 340.f, {Thr(0.50f, 0.70f, 120.f, 45.f, 9.f, 14.f)}, Cue::Crouch, 260.f)}});
	f.push_back({"bulwark", "Bronze Bulwark", 320.f, 150.f, 60.f, 230.f, 240.f, false, true, false, 260.f, 1.5f, 160,
		{Mv("bulwark_slam", Clip::HeavyDown, 1.80f, 0.f, 0.f, 120.f, {DiscS(0.98f, 1.10f, 190.f, 180.f, 22.f, 40.f)}, Cue::RaisedArms, 170.f), Mv("bulwark_sweep", Clip::HeavySweep, 1.80f, 0.f, 0.f, 90.f, {Arc(0.92f, 1.08f, 130.f, -120.f, 300.f, 20.f, 34.f, U | H, 420.f)}, Cue::LowBell, 150.f), Mv("bulwark_jab", Clip::Punch, 1.20f, 0.f, 0.f, 120.f, {Thr(0.58f, 0.70f, 230.f, 50.f, 13.f, 22.f)}, Cue::TwoTaps, 200.f)}});
	f.push_back({"veiled", "Veiled Knife", 85.f, 40.f, 36.f, 178.f, 480.f, true, false, true, 170.f, 1.6f, 65,
		{Mv("veiled_stab", Clip::Thrust, 1.10f, 0.f, 0.f, 220.f, {Thr(0.52f, 0.62f, 190.f, 32.f, 14.f, 18.f)}, Cue::Flash, 280.f)}});
	f.push_back({"husk", "River Husk", 45.f, 20.f, 36.f, 170.f, 260.f, true, false, false, 150.f, 1.6f, 20,
		{Mv("husk_claw", Clip::SlashR, 1.20f, 0.f, 0.f, 90.f, {Arc(0.60f, 0.74f, 70.f, -70.f, 170.f, 7.f, 10.f)}, Cue::DrawBack)}});
	f.push_back({"singer", "Choir Singer", 120.f, 40.f, 45.f, 230.f, 0.f, false, false, false, 0.f, 99.f, 0, {}});
	f.push_back({"moth_copy", "Dust Copy", 1.f, 1.f, 60.f, 240.f, 300.f, false, false, false, 600.f, 2.6f, 0, {}});
	f.push_back({"dummy", "Practice Post", 100000.f, 100000.f, 40.f, 190.f, 0.f, false, false, false, 0.f, 99.f, 0, {}});
	f.push_back({"boss", "Boss", 1000.f, 100.f, 60.f, 250.f, 300.f, false, true, false, 300.f, 1.f, 0, {}});
	return f;
}
} // namespace

WeaponDef& EditWeapon(Weapon w) { static std::vector<WeaponDef> t = MakeWeapons(); return t[static_cast<size_t>(w)]; }
const WeaponDef& GetWeapon(Weapon w) { return EditWeapon(w); }
BossDef& EditBoss(Boss b) { static std::vector<BossDef> t = MakeBosses(); return t[static_cast<size_t>(b)]; }
const BossDef& GetBoss(Boss b) { return EditBoss(b); }
FoeDef& EditFoe(Foe f) { static std::vector<FoeDef> t = MakeFoes(); return t[static_cast<size_t>(f)]; }
const FoeDef& GetFoe(Foe f) { return EditFoe(f); }
std::vector<Move*> AllMoves()
{
	std::vector<Move*> all;
	for (int i = 0; i < kWeapons; ++i) { WeaponDef& w = EditWeapon(static_cast<Weapon>(i)); for (Move& m : w.light) { all.push_back(&m); } all.push_back(&w.heavy); all.push_back(&w.finisher); all.push_back(&w.plunge); }
	for (int i = 0; i < kBosses; ++i) { for (BossMove& m : EditBoss(static_cast<Boss>(i)).moves) { all.push_back(&m.move); } }
	for (int i = 0; i <= static_cast<int>(Foe::Copy); ++i) { for (Move& m : EditFoe(static_cast<Foe>(i)).moves) { all.push_back(&m); } }
	return all;
}
Tuning& Tune() { static Tuning t; return t; }

const RegionDef& GetRegion(Region r)
{
	static const RegionDef t[kRegions] = {
		{"crownreach", "Crownreach", "Capital rooftops, canals and the ferry gate", "Race a courier to find a roof entrance", {Boss::Bellkeeper, Boss::SilkWidow}},
		{"cedar_vale", "Cedar Vale", "Old-growth wilderness and cliffside shrines", "Guide a blind spirit by sound", {Boss::AntlerKing, Boss::MothOracle}},
		{"drowned_harbor", "Drowned Harbor", "A flooded fortress and sunken fleet", "Relight the docks at low tide", {Boss::PorcelainRegent, Boss::KeelEater}},
		{"ash_steps", "The Ash Steps", "A volcanic mining city", "Climb the furnaces and evacuate the lower streets", {Boss::KilnSaint, Boss::GlassDancer}},
		{"white_crown", "White Crown", "Snowbound passes and a buried monastery", "Find the missing bell choir", {Boss::SnowMarshal, Boss::MuteChoir}},
		{"hanging_court", "The Hanging Court", "Floating ruins above a broken aqueduct", "Raise the old bridge from below", {Boss::GateSculptor, Boss::LastFerryman}},
		{"reed_delta", "Reed Delta", "Levees, rice gates and a market that opens at night", "Mend the rice gates and bring back the night market", {Boss::LockWarden, Boss::BasketMaker}},
		{"ochre_expanse", "Ochre Expanse", "Salt flats and long caravan roads", "Recover the caravan ledger and gather a lost herd", {Boss::SandAuditor, Boss::CopperHerdsman}},
		{"basalt_march", "Basalt March", "Quarries cut along a fault that still moves", "Shore up the quarry and free the caravan inside", {Boss::PillarBearer, Boss::CaveListener}},
		{"orchard_of_names", "Orchard of Names", "Root bridges between trees that carry names", "Restore the village register", {Boss::Graftmother, Boss::WaxNotary}},
		{"mirror_coast", "Mirror Coast", "Cliff roads, beacon towers and bright water", "Rebuild the light tower and reunite two crews", {Boss::Lensmaker, Boss::ReefKnight}},
		{"stillwater_reach", "Stillwater Reach", "The lake at the end of the ferry line", "Find the first manifest and who paid the fare", {Boss::Archivist, Boss::KeeperOfFares}}};
	return t[static_cast<int>(r)];
}

const ElementDef& GetElement(Element e)
{
	static const ElementDef t[kElements] = {
		{"lightning", "Lightning", "Storm Needle", "A narrow bolt at a foe in sight. From a wet target it leaps to two more. Bronze draws it.", "Yours from the start", 6.f,
			"Storm Spear", "A thrown bolt that goes through everyone on its line."},
		{"fire", "Fire", "Cinder Wake", "A burning crescent. A heavy cut against a burning foe bursts outward.", "The first roadside brazier outside Crownreach", 6.f,
			"Ember Road", "A line of fire that burns on where it lies."},
		{"frost", "Frost", "Stillwater", "A cone of cold that slows, and longer on wet skin. A heavy cut shatters a chilled guard.", "The harbor shrine", 6.f,
			"Glass Wall", "A thin wall of ice. It chills whoever strikes it, and does not last."},
		{"wind", "Wind", "Hollow Gale", "A gust that turns arrows, throws light foes and carries a fire on. In the air it lifts you once.", "The wind chimes of Cedar Vale", 6.f,
			"Low Tower", "A standing vortex that draws foes to its middle."},
		{"water", "Water", "Floodgate", "A low surge. It soaks foes, puts out fires and pushes the light ones back. Lightning goes further in the wet.", "A mill wheel in the Reed Delta", 6.f,
			"Sinkwater", "A shallow whirlpool that pulls foes in and leaves them soaked."},
		{"stone", "Stone", "Rampart", "A wall on firm ground. Arrows, blows and charges stop at it. The first charge to meet it stops for good.", "A quarry lift in the Basalt March", 6.f,
			"Faultline", "A narrow crack that runs along the ground and opens under what it meets."},
		{"wood", "Wood", "Green Thread", "Binds one foe where it stands, or draws down a root that hangs too high. Fire burns the binding away.", "A well in the Orchard of Names", 6.f,
			"Low Thorns", "A knee-high hedge. Foes walk round it, or bleed."},
		{"light", "Light", "First Dawn", "Shows what hides and what is not there. Spirits cannot bear it. In the dark it shows Ren as well.", "A lamp tower on the Mirror Coast", 6.f,
			"Second Self", "A silhouette that walks on alone. Foes go after it."}};
	return t[static_cast<int>(e)];
}

const ArtDef& GetArt(int index)
{
	static const ArtDef t[10] = {
		{Ability::Lantern, "Send a wisp ahead. It lights hidden tracks and marks a foe.", 8.f, 1800.f, 260.f, 6.f},
		{Ability::Tether, "Bind two nearby minor foes. One pulls the other off balance.", 14.f, 1000.f, 600.f, 10.f},
		{Ability::DuskFan, "Three short-range spirit blades.", 7.f, 700.f, 60.f, 16.f},
		{Ability::HollowShell, "Leave a decoy that becomes mist when struck.", 16.f, 0.f, 900.f, 0.f},
		{Ability::SaltCircle, "A ward that slows ordinary projectiles.", 20.f, 0.f, 420.f, 0.f},
		{Ability::Hush, "Interrupt a chanting enemy before the spell resolves.", 12.f, 1400.f, 120.f, 8.f},
		{Ability::GraveLight, "Consume a spirit mark to restore a little health.", 15.f, 1400.f, 0.f, 12.f},
		{Ability::FallingStar, "A plunging bolt at a visible surface, called from above.", 18.f, 2600.f, 320.f, 46.f},
		{Ability::Chime, "Detonate nearby spirit marks in sequence.", 16.f, 1600.f, 240.f, 26.f},
		{Ability::BlackSun, "Spend a full set of echo charges to hold lesser foes in the air for three seconds.", 40.f, 0.f, 900.f, 10.f}};
	return t[index < 0 ? 0 : (index > 9 ? 9 : index)];
}
} // namespace ab
