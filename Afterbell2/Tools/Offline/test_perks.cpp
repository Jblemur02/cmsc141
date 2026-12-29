// Every perk and every named effect, measured with it and without it. One that has no measurement fails the last check.
#include "rig.h"
#include <cmath>
#include <functional>
using namespace ab;

namespace
{
std::string gSkills;
constexpr float kFrame = 1.f / 60.f;

/** The trophies of this shore cover six families. The others borrow a weapon and answer to a name from the catalog. */
struct Arm { Weapon w; const char* id; };
Arm ArmFor(Home h)
{
	switch (h)
	{
	case Home::Knives: return {Weapon::SpindleKnives, "spindle_knives"};
	case Home::Polearms: return {Weapon::BriarSpear, "briar_spear"};
	case Home::Heavy: return {Weapon::AnchorAxe, "anchor_axe"};
	case Home::Chains: return {Weapon::TollGlaive, "reed_whip"};
	case Home::Shields: return {Weapon::FrostShield, "frost_shield"};
	case Home::Bows: return {Weapon::HushBow, "hush_bow"};
	case Home::Crossbows: return {Weapon::HushBow, "watch_crossbow"};
	case Home::Muskets: return {Weapon::HushBow, "gate_musket"};
	case Home::Thrown: return {Weapon::HushBow, "courier_knives"};
	default: return {Weapon::Refrain, "refrain"};
	}
}
/** Puts on one thing that carries this perk and nothing else, or the same thing without it. */
Weapon Dress(Wardrobe& w, PerkKind k, bool on, Home h)
{
	// Nothing else she carries has a say.
	for (Traits& o : w.arms) { o = Traits(); o.rarity = Rarity::Common; }
	Traits t;
	t.rarity = Rarity::Epic;
	const PerkTier tier = GetPerk(k).tier;
	if (on) { if (tier == PerkTier::Legend) { t.rarity = Rarity::Legendary; t.legend = k; } else { t.perk[tier == PerkTier::Major ? 2 : 0] = k; } }
	if (h <= Home::Chest)
	{
		w.Grant(ArmorSet::HighSilk, static_cast<GearSlot>(h));
		w.Wear(ArmorSet::HighSilk, static_cast<GearSlot>(h));
		w.armor[static_cast<int>(ArmorSet::HighSilk)][static_cast<int>(h)] = t;
		return Weapon::Refrain;
	}
	if (h <= Home::Pouch)
	{
		uint32_t id = 0;
		int def = 0;
		// A kind whose own function is not the one being measured.
		for (int i = 0; i < FindCount(); ++i) { if (HomeOf(GetFind(i).kind) == h && GetFind(i).base != k) { def = i; } }
		w.Gain(def, Rarity::Common, &id);
		w.FindById(id)->traits = t;
		w.HangUp(id, h == Home::Charm ? Peg::CharmLeft : h == Home::Saddle ? Peg::Saddle : Peg::Pouch);
		return Weapon::Refrain;
	}
	const Arm a = ArmFor(h);
	EditWeapon(a.w).id = a.id;
	w.arms[static_cast<int>(a.w)] = t;
	return a.w;
}

/** A fight on a flat field with one perk. */
struct Field : Bench
{
	Wardrobe w;
	int watch = -1;             // whose guard is followed, because it comes back by itself
	float low = 0.f;
	Field(PerkKind k, bool on, Home h)
	{
		std::string err;
		graph.Load(gSkills, err);
		book.Bind(&graph);
		d.Reset(3);
		d.Bind(&book, &world);
		d.gear = &w;
		const Weapon a = Dress(w, k, on, h);
		d.hero.slots[0] = d.hero.slots[1] = a;
		d.Rest();
	}
	/** Somebody sturdy who does not hit back unless told to. */
	Fighter& Foe_(const Vec3& at, Foe kind = Foe::Watchman, bool aware = true)
	{
		Fighter& f = *d.Find(d.AddFoe(kind, at, DirYaw(d.hero.pos - at), 3));
		f.hp = f.maxHp = 5000.f; f.guard = f.maxGuard = 5000.f; f.cool = 99.f; f.aware = aware; f.beat = {at}; f.faces = f.yaw;
		return f;
	}
	void Light() { in.light = true; for (int i = 0; i < 33; ++i) { Tick(); if (const Fighter* f = d.Find(watch)) { low = std::min(low, f->guard); } } }
	void Heavy(float held = 0.f) { in.heavy = true; in.heavyHeld = held > 0.f; Run(held + 0.02f); in.heavyHeld = false; Run(1.1f); }
	void Finish() { for (int i = 0; i < 2; ++i) { in.light = true; Run(0.42f); } in.heavy = true; Run(1.2f); }
	/** A blow from the front that lands now. */
	void Blow(float dmg, int flags, Fighter* by = nullptr, float guard = 10.f, float push = 0.f) { Strike s; s.damage = dmg; s.guard = guard; s.push = push; s.flags = static_cast<uint16_t>(flags); d.Hit(s, by ? by->pos : d.hero.pos + YawDir(d.hero.yaw) * 120.f, by); }
	void Guard(float parry = 0.f) { d.hero.act = Act::Guard; d.hero.t = 0.f; d.hero.parryT = parry; }
};
float Lost(const Fighter& f) { return f.maxHp - f.hp; }

/** The whole game with one perk. */
struct Walk_ : Rig
{
	Walk_(PerkKind k, bool on, Home h, bool alone = true) { g.NewGame(); g.SkipIntro(); if (alone) { Run(0.2f); d.ClearFoes(); } Dress(g.prog.wardrobe, k, on, h); }
	void Put(const Vec3& to, float yaw = 0.f) { Teleport(to, yaw); for (int i = 0; i < 20; ++i) { Tick(); } d.ClearFoes(); }
	/** Dropped from a height onto open ground. */
	void Drop(float high) { g.stride.pos.z += high; g.stride.vel = {}; g.stride.grounded = false; walk.s = g.stride; for (int i = 0; i < 400; ++i) { Tick(); if (g.stride.grounded && i > 5) { break; } } Tick(); }
	bool Mounted()
	{
		Pad p; p.mount = true; Tick(p);
		for (int i = 0; i < 260 && g.steed.state != Ride::Waiting; ++i) { Tick(); }
		for (int i = 0; i < 400 && !g.steed.Near(g.stride.pos); ++i) { Pad q; q.move = Norm(Flat(g.steed.pos - g.stride.pos)); Tick(q); }
		Tick(p);
		Run(0.8f);
		return g.Riding() && g.stride.Riding();
	}
};
const Vec3 kRoad(300.f, 100.f, 0.f);
Vec3 Road() { return OnLand(kRoad.x, kRoad.y); }

struct Case { PerkKind kind; Home home; const char* what; std::function<float(bool)> measure; float least, most; bool ratio; };
std::vector<Case> gCases;
bool gSeen[kPerks][kHomes];

void Ratio(PerkKind k, Home h, const char* what, std::function<float(bool)> f, float want, float slack = 0.015f) { gCases.push_back({k, h, what, std::move(f), want - slack, want + slack, true}); }
void More(PerkKind k, Home h, const char* what, std::function<float(bool)> f, float least, float most) { gCases.push_back({k, h, what, std::move(f), least, most, false}); }

void Headgear()
{
	const Home H = Home::Head;
	More(PerkKind::Tracks, H, "prints on the north lane", [](bool on) { Walk_ r(PerkKind::Tracks, on, Home::Head, false); r.d.invincible = true; r.Teleport(OnLand(130.f, 100.f), 0.f); r.Run(1.f); return static_cast<float>(r.g.prints.size()); }, 8.f, 80.f);
	Ratio(PerkKind::Overlooked, H, "doubt a second", [](bool on) { Field f(PerkKind::Overlooked, on, Home::Head); f.Foe_({600.f, 0.f, 0.f}, Foe::Watchman, false); f.in.seen = 1.f; f.Tick(); return f.d.Sees(f.d.foes[0]); }, 1.f / 1.12f);
	Ratio(PerkKind::Nerve, H, "seconds of fear", [](bool on) { Field f(PerkKind::Nerve, on, Home::Head); f.Blow(1.f, SF_Fear); float t = 0.f; while (f.d.hero.fear > 0 && t < 20.f) { f.Tick(); t += kFrame; } return t; }, 0.6f);
	More(PerkKind::Unmask, H, "a hidden foe seen from eight metres", [](bool on) { Field f(PerkKind::Unmask, on, Home::Head); const int id = f.Foe_({800.f, 0.f, 0.f}, Foe::Veiled).id; const int far = f.Foe_({1400.f, 0.f, 0.f}, Foe::Veiled).id; f.d.Find(id)->hidden = f.d.Find(far)->hidden = true; f.d.Find(id)->act = f.d.Find(far)->act = Act::Reel; f.d.Find(id)->hold = f.d.Find(far)->hold = 9.f; f.Run(0.3f); return (f.d.Find(id)->reveal > 0.f ? 1.f : 0.f) + (f.d.Find(far)->reveal > 0.f ? 10.f : 0.f); }, 1.f, 1.f);
	Ratio(PerkKind::Opener, H, "first cut from the dark", [](bool on) { Field f(PerkKind::Opener, on, Home::Head); const int id = f.Foe_({150.f, 0.f, 0.f}, Foe::Watchman, false).id; f.in.seen = 0.f; f.Light(); return Lost(*f.d.Find(id)); }, 1.40f);
	More(PerkKind::SecondLook, H, "seconds until a guard knows", [](bool on) { Field f(PerkKind::SecondLook, on, Home::Head); const int id = f.Foe_({700.f, 0.f, 0.f}, Foe::Watchman, false).id; f.in.seen = 1.f; float t = 0.f; while (!f.d.Find(id)->aware && t < 30.f) { f.Tick(); t += kFrame; } return t; }, 1.4f, 9.f);
	More(PerkKind::LastTrail, H, "marks behind the last man of a patrol", [](bool on)
	{
		Walk_ r(PerkKind::LastTrail, on, Home::Head, false);
		r.d.invincible = true;
		r.Teleport(OnLand(0.f, 58.f), 0.f);
		std::vector<int> ids;
		for (int i = 0; i < 400 && ids.size() < 3; ++i) { r.Tick(); ids.clear(); for (const Fighter& f : r.d.foes) { if (f.encounter >= 0 && f.encounter < kCamps && r.world.encounters[static_cast<size_t>(f.encounter)].id == "market-watch" && f.Alive()) { ids.push_back(f.id); } } }
		if (ids.size() < 3) { return -1.f; }
		// Two fall. The third is an ordinary man.
		int left = 0;
		for (const int id : ids) { Fighter* f = r.d.Find(id); f->aware = true; if (f->title || f->elite || left > 0) { f->hp = 0.1f; f->act = Act::Free; Strike s; s.damage = 1.f; f->hp = 0.f; f->act = Act::Dead; f->t = 1.f; } else { ++left; f->cool = 99.f; } }
		size_t most = 0;
		for (int i = 0; i < 300; ++i) { r.Tick(); most = std::max(most, r.g.prints.size()); }
		return static_cast<float>(most);
	}, 6.f, 60.f);
}

void Bracers()
{
	const Home H = Home::Bracers;
	Ratio(PerkKind::SteadyDraw, H, "sway", [](bool on) { Field f(PerkKind::SteadyDraw, on, Home::Bracers); return f.w.DrawSway(Weapon::HushBow); }, 0.75f);
	More(PerkKind::QuickHands, H, "parry window of a second press", [](bool on) { Field f(PerkKind::QuickHands, on, Home::Bracers); f.in.guardHeld = true; f.Tick(); f.in.guardHeld = false; f.Run(0.17f); f.in.guardHeld = true; f.Tick(); return f.d.ParryLeft(); }, 0.05f, 0.2f);
	More(PerkKind::SteadyHeart, H, "guard after a parry", [](bool on) { Field f(PerkKind::SteadyHeart, on, Home::Bracers); f.d.hero.guard = 10.f; f.Guard(0.1f); Fighter& e = f.Foe_({150.f, 0.f, 0.f}); f.Blow(10.f, 0, &e); return f.d.hero.guard; }, 11.9f, 12.1f);
	Ratio(PerkKind::BackOnGuard, H, "seconds until guard returns", [](bool on) { Field f(PerkKind::BackOnGuard, on, Home::Bracers); f.in.guardHeld = true; f.Run(0.3f); f.Blow(5.f, 0, nullptr, 30.f); const float at = f.d.hero.guard; float t = 0.f; while (f.d.hero.guard <= at && t < 3.f) { f.Tick(); t += kFrame; } return t; }, 0.70f, 0.03f);
	Ratio(PerkKind::Riposte, H, "a counter", [](bool on) { Field f(PerkKind::Riposte, on, Home::Bracers); const int id = f.Foe_({150.f, 0.f, 0.f}).id; f.d.hero.sinceParry = 0.f; f.Light(); return Lost(*f.d.Find(id)); }, 1.20f);
	More(PerkKind::WideParry, H, "parry window", [](bool on) { Field f(PerkKind::WideParry, on, Home::Bracers); f.in.guardHeld = true; f.Tick(); return f.d.ParryLeft(); }, 0.029f, 0.031f);
	More(PerkKind::Returned, H, "what the attacker takes back", [](bool on) { Field f(PerkKind::Returned, on, Home::Bracers); const int id = f.Foe_({150.f, 0.f, 0.f}).id; f.Guard(0.1f); f.Blow(20.f, 0, f.d.Find(id)); f.Run(0.6f); return Lost(*f.d.Find(id)); }, 15.f, 30.f);
}

void Boots()
{
	const Home H = Home::Boots;
	More(PerkKind::SoftLanding, H, "whether a guard with his back turned hears her land", [](bool on)
	{
		Walk_ r(PerkKind::SoftLanding, on, Home::Boots); r.Put(Road());
		Vec3 at = r.g.stride.pos + Vec3(400.f, 0.f, 0.f); at.z = r.world.Ground(at + Vec3(0.f, 0.f, 200.f), 900.f);
		const int id = r.d.AddFoe(Foe::Watchman, at, 0.f, 0);
		r.d.Find(id)->beat = {at}; r.d.Find(id)->faces = 0.f;
		r.Drop(260.f); r.Tick();
		return r.d.Find(id)->doubt > 0.3f ? 0.f : 1.f;
	}, 1.f, 1.f);
	Ratio(PerkKind::SureFall, H, "a fall of twelve metres", [](bool on) { Walk_ r(PerkKind::SureFall, on, Home::Boots); r.Put(Road()); r.Drop(1200.f); return r.d.hero.MaxHp(r.g.book) - r.d.hero.hp; }, 0.75f, 0.04f);
	Ratio(PerkKind::QuickStep, H, "seconds between dodges", [](bool on) { Field f(PerkKind::QuickStep, on, Home::Boots); f.in.dodge = true; f.Tick(); float t = 0.f; while (!f.d.DodgeReady() && t < 2.f) { f.Tick(1.f / 120.f); t += 1.f / 120.f; } return t; }, 0.85f, 0.03f);
	Ratio(PerkKind::SoftSteps, H, "how far a run carries", [](bool on) { Walk_ r(PerkKind::SoftSteps, on, Home::Boots); r.Put(Road(), 90.f); Pad p; p.move = {0.f, 1.f, 0.f}; float most = 0.f; for (int i = 0; i < 40; ++i) { r.Tick(p); if (i > 20) { most = std::max(most, r.d.noise); } } return most; }, 0.75f);
	More(PerkKind::HardLanding, H, "a guard thrown off his feet by her landing", [](bool on)
	{
		Walk_ r(PerkKind::HardLanding, on, Home::Boots); r.Put(Road());
		Vec3 at = r.g.stride.pos + Vec3(250.f, 0.f, 0.f); at.z = r.world.Ground(at + Vec3(0.f, 0.f, 200.f), 900.f);
		const int id = r.d.AddFoe(Foe::Watchman, at, 180.f, 0);
		r.d.Find(id)->cool = 99.f;
		r.Drop(700.f); r.Tick(); r.Tick();
		return r.d.Find(id)->act == Act::Stagger ? 1.f : 0.f;
	}, 1.f, 1.f);
	Ratio(PerkKind::Grip, H, "grip spent on a wall", [](bool on)
	{
		Walk_ r(PerkKind::Grip, on, Home::Boots);
		static Vec3 at; static float yaw = 0.f; static bool known = false;
		const auto Hold = [&r](const Vec3& p, float y) { r.Put(p, y); Pad q; q.move = YawDir(y); q.jump = true; r.Tick(q); q.jump = false; q.jumpHeld = true; for (int i = 0; i < 70 && r.g.stride.gait != Gait::Climb; ++i) { r.Tick(q); } return r.g.stride.gait == Gait::Climb; };
		if (!known)
		{
			for (int k = 0; k < 160 && !known; ++k)
			{
				const Vec3 from = OnLand(-40.f + 9.f * static_cast<float>(k % 14), -90.f + 14.f * static_cast<float>(k / 14)) + Vec3(0.f, 0.f, 120.f);
				if (!r.world.Free(from, 34.f, 170.f)) { continue; }
				for (float y = 0.f; y < 360.f && !known; y += 90.f)
				{
					const RayHit h = r.world.Ray(from, from + YawDir(y) * 700.f);
					if (!h.hit || std::fabs(h.normal.z) > 0.1f || Dot(h.normal, YawDir(y)) > -0.95f || !r.world.Ray(from + Vec3(0.f, 0.f, 260.f), from + Vec3(0.f, 0.f, 260.f) + YawDir(y) * 760.f).hit) { continue; }
					const Vec3 p = h.pos + h.normal * 60.f - Vec3(0.f, 0.f, 110.f);
					if (Hold(p, y)) { at = p; yaw = y; known = true; }
				}
			}
		}
		if (!known || !Hold(at, yaw)) { return -1.f; }
		const float was = r.g.stride.grip;
		r.Run(3.f);
		return r.g.stride.gait == Gait::Climb ? was - r.g.stride.grip : -1.f;
	}, 0.80f, 0.03f);
}

void Chest()
{
	const Home H = Home::Chest;
	const auto Took = [](PerkKind k, bool on, int flags) { Field f(k, on, Home::Chest); const float was = f.d.hero.hp; f.Blow(20.f, flags); return was - f.d.hero.hp; };
	Ratio(PerkKind::Footing, H, "how hard a blow throws her", [](bool on) { Field f(PerkKind::Footing, on, Home::Chest); f.Blow(5.f, 0, nullptr, 0.f, 100.f); return Len(f.d.hero.push); }, 0.85f);
	Ratio(PerkKind::Temper, H, "seconds of burning", [](bool on) { Field f(PerkKind::Temper, on, Home::Chest); f.d.hero.burn = 3.f; float t = 0.f; while (f.d.hero.burn > 0.f) { f.Tick(); t += kFrame; } return t; }, 0.70f);
	Ratio(PerkKind::Warded, H, "a blow of fire", [Took](bool on) { return Took(PerkKind::Warded, on, SF_Fire); }, 0.88f);
	Ratio(PerkKind::ThickHide, H, "a heavy blow", [Took](bool on) { return Took(PerkKind::ThickHide, on, SF_Heavy); }, 0.90f);
	Ratio(PerkKind::Unshaken, H, "seconds of stagger", [](bool on) { Field f(PerkKind::Unshaken, on, Home::Chest); f.Blow(5.f, 0); return f.d.hero.hold; }, 0.75f);
	More(PerkKind::LastPlate, H, "foes thrown back when her guard breaks", [](bool on)
	{
		Field f(PerkKind::LastPlate, on, Home::Chest);
		const int a = f.Foe_({150.f, 0.f, 0.f}).id, b = f.Foe_({0.f, 250.f, 0.f}).id, c = f.Foe_({0.f, -900.f, 0.f}).id;
		f.d.hero.guard = 5.f; f.Guard(); f.Blow(5.f, 0, f.d.Find(a), 40.f);
		float n = 0.f; for (const int id : {a, b, c}) { n += f.d.Find(id)->act == Act::Stagger ? 1.f : 0.f; }
		return n;
	}, 2.f, 2.f);
}

/** Casts at one foe in front of her. */
void Cast(Field& f, Element e) { f.d.hero.element = e; f.in.cast = true; f.Tick(); f.in.cast = false; f.Tick(); }
void Charms()
{
	const Home H = Home::Charm;
	More(PerkKind::WideFire, H, "a second foe caught by the burst", [](bool on) { Field f(PerkKind::WideFire, on, Home::Charm); f.Foe_({150.f, 0.f, 0.f}); const int id = f.Foe_({150.f, 330.f, 0.f}).id; f.d.foes[0].burn = 9.f; f.Heavy(); return Lost(*f.d.Find(id)) > 1.f ? 1.f : 0.f; }, 1.f, 1.f);
	More(PerkKind::DeepFrost, H, "guard broken by shattered ice", [](bool on) { Field f(PerkKind::DeepFrost, on, Home::Charm); f.Foe_({150.f, 0.f, 0.f}); f.d.foes[0].chill = 9.f; f.d.foes[0].maxGuard = f.d.foes[0].guard = 1000.f; const float was = 1000.f; f.in.heavy = true; float low = was; for (int i = 0; i < 90; ++i) { f.Tick(); low = std::min(low, f.d.foes[0].guard); } return was - low; }, 8.f, 9.5f);
	More(PerkKind::LongCharge, H, "seconds an element stays on the blade", [](bool on) { Field f(PerkKind::LongCharge, on, Home::Charm); f.Foe_({300.f, 0.f, 0.f}); Cast(f, Element::Fire); return f.d.hero.infuse; }, 1.49f, 1.51f);
	const auto Leaps = [](PerkKind k, bool on, float gap) { Field f(k, on, Home::Charm); f.Foe_({300.f, 0.f, 0.f}).wet = 9.f; std::vector<int> ids; for (int i = 0; i < 4; ++i) { ids.push_back(f.Foe_(Vec3(300.f, 0.f, 0.f) + YawDir(90.f * static_cast<float>(i)) * (gap * (i == 2 ? 0.4f : 1.f))).id); } f.in.lock = f.d.foes[0].id; Cast(f, Element::Lightning); float n = 0.f; for (const int id : ids) { n += Lost(*f.d.Find(id)) > 1.f ? 1.f : 0.f; } return n; };
	More(PerkKind::FarLeap, H, "foes reached across a gap of seven metres", [Leaps](bool on) { return Leaps(PerkKind::FarLeap, on, 740.f); }, 1.f, 1.f);
	More(PerkKind::MoreLeaps, H, "foes reached close together", [Leaps](bool on) { return Leaps(PerkKind::MoreLeaps, on, 300.f); }, 1.f, 1.f);
	Ratio(PerkKind::QuickBreath, H, "seconds until fire returns", [](bool on) { Field f(PerkKind::QuickBreath, on, Home::Charm); f.Foe_({300.f, 0.f, 0.f}); f.d.hero.element = Element::Fire; f.in.cast = true; f.Tick(); f.in.cast = false; float t = 0.f; while (f.d.hero.elementCool[static_cast<int>(Element::Fire)] > 0.f) { f.Tick(); t += kFrame; } return t; }, 0.88f);
	More(PerkKind::RainInHand, H, "foes left soaked by a burst", [](bool on) { Field f(PerkKind::RainInHand, on, Home::Charm); f.Foe_({150.f, 0.f, 0.f}); f.Foe_({150.f, 200.f, 0.f}); f.d.foes[0].burn = 9.f; f.Heavy(); return (f.d.foes[0].wet > 0.f ? 1.f : 0.f) + (f.d.foes[1].wet > 0.f ? 1.f : 0.f); }, 2.f, 2.f);
	// What each plain charm does by itself.
	const auto Plain = [](const char* id, bool on, const std::function<float(Field&)>& run) { Field f(PerkKind::None, false, Home::Charm); f.w.finds.clear(); f.w.hung[0] = 0; for (int i = 0; on && i < FindCount(); ++i) { if (std::string(GetFind(i).id) == id) { uint32_t n = 0; f.w.Gain(i, Rarity::Common, &n); f.w.HangUp(n, Peg::CharmLeft); } } f.Foe_({300.f, 0.f, 0.f}); return run(f); };
	Ratio(PerkKind::FireHeat, H, "fire cast", [Plain](bool on) { return Plain("ash-bead", on, [](Field& f) { f.d.hero.element = Element::Fire; f.in.cast = true; f.Tick(); return Lost(f.d.foes[0]); }); }, 1.10f);
	Ratio(PerkKind::StormHeat, H, "lightning cast", [Plain](bool on) { return Plain("storm-coil", on, [](Field& f) { Cast(f, Element::Lightning); return Lost(f.d.foes[0]); }); }, 1.10f);
	Ratio(PerkKind::FrostHold, H, "seconds of chill", [Plain](bool on) { return Plain("frost-knot", on, [](Field& f) { Cast(f, Element::Frost); return f.d.foes[0].chill; }); }, 1.15f);
	Ratio(PerkKind::WindPush, H, "how hard wind throws", [Plain](bool on) { return Plain("wind-reed", on, [](Field& f) { f.d.hero.element = Element::Wind; f.in.cast = true; f.Tick(1.f / 120.f); return Len(f.d.foes[0].push); }); }, 1.12f);
}

void Saddles()
{
	const Home H = Home::Saddle;
	Ratio(PerkKind::LongGallop, H, "gallop", [](bool on) { Walk_ r(PerkKind::LongGallop, on, Home::Saddle); r.Put(Road(), 90.f); if (!r.Mounted()) { return -1.f; } float most = 0.f; Pad p; p.sprint = true; for (int i = 0; i < 240; ++i) { p.move = YawDir(r.g.stride.yaw); r.Tick(p); most = std::max(most, r.g.stride.Pace()); } return most; }, 1.05f);
	Ratio(PerkKind::LightRein, H, "degrees turned at a canter", [](bool on) { Walk_ r(PerkKind::LightRein, on, Home::Saddle); r.Put(Road(), 90.f); if (!r.Mounted()) { return -1.f; } Pad p; for (int i = 0; i < 60; ++i) { p.move = YawDir(r.g.stride.yaw); r.Tick(p); } const float was = r.g.stride.yaw; float turned = 0.f, last = was; for (int i = 0; i < 30; ++i) { p.move = YawDir(r.g.stride.yaw + 90.f); r.Tick(p); turned += Wrap180(r.g.stride.yaw - last); last = r.g.stride.yaw; } return turned; }, 1.12f, 0.04f);
	Ratio(PerkKind::SaddleEdge, H, "a cut from the saddle", [](bool on) { Field f(PerkKind::SaddleEdge, on, Home::Saddle); const int id = f.Foe_({180.f, 0.f, 0.f}).id; f.in.mounted = true; f.in.light = true; f.Run(0.5f); return Lost(*f.d.Find(id)); }, 1.15f);
	More(PerkKind::DeepBags, H, "places in the bag", [](bool on) { Field f(PerkKind::DeepBags, on, Home::Saddle); return static_cast<float>(f.w.BagRoom()); }, 4.f, 4.f);
	Ratio(PerkKind::HighGirth, H, "how high the horse jumps", [](bool on) { Walk_ r(PerkKind::HighGirth, on, Home::Saddle); r.Put(Road(), 90.f); if (!r.Mounted()) { return -1.f; } const float from = r.g.stride.pos.z; float top = 0.f; Pad p; p.jump = p.jumpHeld = true; r.Tick(p); for (int i = 0; i < 60; ++i) { Pad q; q.jumpHeld = true; r.Tick(q); top = std::max(top, r.g.stride.pos.z - from); } return top; }, 1.12f, 0.03f);
	Ratio(PerkKind::CloseAtHeel, H, "seconds from the whistle to the horse", [](bool on) { Walk_ r(PerkKind::CloseAtHeel, on, Home::Saddle); r.Put(Road(), 90.f); Pad p; p.mount = true; r.Tick(p); float t = 0.f; while (r.g.steed.state == Ride::Coming && t < 5.f) { r.Tick(); t += kFrame; } return t; }, 0.72f, 0.10f);
	More(PerkKind::Trample, H, "a foe ridden down", [](bool on) { Field f(PerkKind::Trample, on, Home::Saddle); const int id = f.Foe_({150.f, 20.f, 0.f}).id; f.in.mounted = true; f.in.pace = 1700.f; f.Run(0.1f); return f.d.Find(id)->act == Act::Reel && Lost(*f.d.Find(id)) > 5.f ? 1.f : 0.f; }, 1.f, 1.f);
}

void Pouches()
{
	const Home H = Home::Pouch;
	const auto Dose = [](Field& f, float until) { f.d.hero.hp = 20.f; f.in.heal = true; f.Tick(); float t = 0.f; while (!f.seen[Ev::HealDone] && t < until) { f.Tick(1.f / 120.f); t += 1.f / 120.f; } return t; };
	More(PerkKind::StoneLoop, H, "stones after a rest", [](bool on) { Walk_ r(PerkKind::StoneLoop, on, Home::Pouch); r.g.lures = r.g.LureRoom(); r.Run(0.2f); int n = 0; for (int i = 0; i < 8; ++i) { const int was = r.g.lures; Pad p; p.lure = true; r.Tick(p); n += r.g.lures < was ? 1 : 0; } return static_cast<float>(n); }, 1.f, 1.f);
	Ratio(PerkKind::QuickStopper, H, "seconds until a dose works", [Dose](bool on) { Field f(PerkKind::QuickStopper, on, Home::Pouch); return Dose(f, 2.f); }, 0.80f, 0.02f);
	Ratio(PerkKind::PickingHand, H, "seconds until a stone is found", [](bool on) { Walk_ r(PerkKind::PickingHand, on, Home::Pouch); r.g.lures = 0; float t = 0.f; while (r.g.lures == 0 && t < 30.f) { r.Tick(); t += kFrame; } return t; }, 0.70f, 0.01f);
	Ratio(PerkKind::StrongHerb, H, "health a dose gives", [Dose](bool on) { Field f(PerkKind::StrongHerb, on, Home::Pouch); Dose(f, 2.f); return f.d.hero.hp - 20.f; }, 1.10f);
	More(PerkKind::FifthDose, H, "doses after a rest", [](bool on) { Walk_ r(PerkKind::FifthDose, on, Home::Pouch); r.g.phase = Phase::Dead; r.g.phaseT = 9.f; r.Tick(); r.Run(0.1f); return static_cast<float>(r.d.hero.heals); }, 1.f, 1.f);
	More(PerkKind::WalkingDose, H, "share of a walk while healing", [](bool on) { Field f(PerkKind::WalkingDose, on, Home::Pouch); f.in.move = {1.f, 0.f, 0.f}; f.in.heal = true; f.Tick(); const float at = f.d.hero.pos.x; f.Run(0.4f); return (f.d.hero.pos.x - at) / (Tune().runSpeed * 0.4f); }, 0.4f, 0.7f);
	More(PerkKind::CleanWater, H, "troubles a dose washes off", [Dose](bool on) { Field f(PerkKind::CleanWater, on, Home::Pouch); f.d.hero.burn = f.d.hero.chill = f.d.hero.snare = 9.f; f.d.hero.fear = 3; f.d.hero.guard = 1.f; f.d.hero.guardDelay = 9.f; Dose(f, 2.f); return (f.d.hero.burn <= 0.f ? 1.f : 0.f) + (f.d.hero.chill <= 0.f ? 1.f : 0.f) + (f.d.hero.snare <= 0.f ? 1.f : 0.f) + (f.d.hero.fear == 0 ? 1.f : 0.f) + (f.d.hero.guard > 90.f ? 1.f : 0.f); }, 5.f, 5.f);
}

void Weapons()
{
	for (int i = static_cast<int>(Home::Blades); i < kHomes; ++i)
	{
		const Home h = static_cast<Home>(i);
		const PerkPool& pool = GetPool(h);
		const auto Each = [h](PerkKind k)
		{

			const auto Hurt = [k, h](bool on, const std::function<void(Field&)>& act, const std::function<void(Fighter&)>& set = {}) { Field f(k, on, h); const int id = f.Foe_({150.f, 0.f, 0.f}).id; if (set) { set(*f.d.Find(id)); } act(f); return Lost(*f.d.Find(id)); };
			const auto Guard = [k, h](bool on, const std::function<void(Field&)>& act) { Field f(k, on, h); const int id = f.Foe_({150.f, 0.f, 0.f}).id; Fighter& e = *f.d.Find(id); e.guard = e.maxGuard = 100.f; f.low = 100.f; f.watch = id; act(f); return 100.f - f.low; };
			switch (k)
			{
			case PerkKind::KeenLight: Ratio(k, h, "a light attack", [Hurt](bool on) { return Hurt(on, [](Field& f) { f.Light(); }); }, 1.06f); break;
			case PerkKind::HeavyHand: Ratio(k, h, "a heavy attack", [Hurt](bool on) { return Hurt(on, [](Field& f) { f.Heavy(); }); }, 1.08f); break;
			case PerkKind::Sunder: Ratio(k, h, "guard a cut breaks", [Guard](bool on) { return Guard(on, [](Field& f) { f.Light(); }); }, 1.12f); break;
			case PerkKind::LongReach: More(k, h, "centimetres of reach", [k, h](bool on) { float far = 0.f; for (float at = 160.f; at < 640.f; at += 2.f) { Field f(k, on, h); f.Foe_({at, 0.f, 0.f}); f.d.foes[0].radius = 1.f; f.d.hero.yaw = 0.f; Move m = GetWeapon(f.d.hero.Current()).light[0]; f.in.light = true; f.Tick(); f.d.hero.custom.lunge = 0.f; f.d.hero.vel = {}; f.Run(0.5f); if (Lost(f.d.foes[0]) > 0.f) { far = at; } } return far; }, 6.f, 30.f); break;
			case PerkKind::QuickWind: Ratio(k, h, "seconds until a heavy lands", [k, h](bool on) { Field f(k, on, h); f.Foe_({150.f, 0.f, 0.f}); f.in.heavy = true; float t = 0.f; while (Lost(f.d.foes[0]) <= 0.f && t < 3.f) { f.Tick(1.f / 120.f); t += 1.f / 120.f; } return t; }, 0.92f, 0.03f); break;
			case PerkKind::Unseen: Ratio(k, h, "a cut from behind", [Hurt](bool on) { return Hurt(on, [](Field& f) { f.Light(); }, [](Fighter& e) { e.yaw = 0.f; e.act = Act::Stagger; e.hold = 9.f; }); }, 1.10f); break;
			case PerkKind::FirmGuard: Ratio(k, h, "guard a block costs", [k, h](bool on) { Field f(k, on, h); f.Guard(); f.Blow(5.f, 0, nullptr, 20.f); return 100.f - f.d.hero.guard; }, 0.88f); break;
			case PerkKind::Shove: Ratio(k, h, "how hard a cut pushes", [k, h](bool on) { Field f(k, on, h); f.Foe_({150.f, 0.f, 0.f}); f.in.light = true; float most = 0.f; for (int n = 0; n < 60; ++n) { f.Tick(1.f / 120.f); most = std::max(most, Len(f.d.foes[0].push)); } return most; }, 1.25f); break;
			case PerkKind::KeenShot: Ratio(k, h, "a shot", [Hurt](bool on) { return Hurt(on, [](Field& f) { f.Light(); }); }, 1.06f); break;
			case PerkKind::ShotGuard: Ratio(k, h, "guard a shot breaks", [Guard](bool on) { return Guard(on, [](Field& f) { f.Light(); }); }, 1.15f); break;
			case PerkKind::FastShot: Ratio(k, h, "speed of a shot", [k, h](bool on) { Field f(k, on, h); f.in.light = true; float v = 0.f; for (int n = 0; n < 60; ++n) { f.Tick(); for (const Shot& s : f.d.shots) { v = std::max(v, Len(s.vel)); } } return v; }, 1.12f); break;
			case PerkKind::SteadyDraw: Ratio(k, h, "sway", [k, h](bool on) { Field f(k, on, h); return f.w.DrawSway(f.d.hero.Current()); }, 0.75f); break;
			case PerkKind::QuickReload: Ratio(k, h, "share of a reload", [k, h](bool on) { Field f(k, on, h); return f.w.ReloadTime(f.d.hero.Current()); }, 0.88f); break;
			case PerkKind::ReloadGuard: More(k, h, "guard a reload gives back", [k, h](bool on) { Field f(k, on, h); f.d.hero.guard = 20.f; f.d.Reloaded(f.d.hero.Current(), false); return f.d.hero.guard; }, 9.9f, 10.1f); break;
			case PerkKind::TimedReload: More(k, h, "guard a reload on the beat gives back", [k, h](bool on) { Field f(k, on, h); f.d.hero.guard = 20.f; f.d.Reloaded(f.d.hero.Current(), false); const float off = f.d.hero.guard; f.d.Reloaded(f.d.hero.Current(), true); return off > 20.f ? -1.f : f.d.hero.guard; }, 34.9f, 35.1f); break;
			case PerkKind::KillHeal: More(k, h, "health from a kill", [k, h](bool on) { Field f(k, on, h); f.Foe_({150.f, 0.f, 0.f}).hp = 1.f; f.d.hero.hp = 50.f; f.Light(); return f.d.hero.hp; }, 3.9f, 4.1f); break;
			case PerkKind::Finishers: Ratio(k, h, "a finisher", [k, h](bool on) { Field f(k, on, h); f.Foe_({150.f, 0.f, 0.f}); for (int n = 0; n < 2; ++n) { f.in.light = true; f.Run(0.42f); } const float was = Lost(f.d.foes[0]); f.d.foes[0].pos = {150.f, 0.f, 0.f}; f.in.heavy = true; f.Run(1.2f); return Lost(f.d.foes[0]) - was; }, 1.15f); break;
			case PerkKind::Openings: Ratio(k, h, "a cut on a broken guard", [Hurt](bool on) { return Hurt(on, [](Field& f) { f.Light(); }, [](Fighter& e) { e.act = Act::GuardBroken; e.hold = 9.f; }); }, 1.12f); break;
			case PerkKind::HeavyGuard: More(k, h, "guard from a heavy that lands", [k, h](bool on) { Field f(k, on, h); f.Foe_({150.f, 0.f, 0.f}); f.Foe_({150.f, 60.f, 0.f}); f.d.hero.guard = 20.f; f.d.hero.guardDelay = 99.f; f.Heavy(); return f.d.hero.guard; }, 4.9f, 5.1f); break;
			case PerkKind::Pierce: More(k, h, "foes one shot goes through", [k, h](bool on) { Field f(k, on, h); for (int n = 0; n < 4; ++n) { f.Foe_({300.f + 160.f * static_cast<float>(n), 0.f, 0.f}); } f.in.light = true; f.Run(0.9f); float n = 0.f; for (const Fighter& e : f.d.foes) { n += Lost(e) > 0.f ? 1.f : 0.f; } return n; }, 1.f, 1.f); break;
			case PerkKind::Flow: More(k, h, "a finisher straight after one that kills", [k, h](bool on) { Field f(k, on, h); f.Foe_({150.f, 0.f, 0.f}); for (int n = 0; n < 2; ++n) { f.in.light = true; f.Run(0.42f); } f.d.foes[0].hp = 1.f; f.d.foes[0].pos = {150.f, 0.f, 0.f}; f.in.heavy = true; f.Run(1.3f); f.Foe_({150.f, 0.f, 0.f}); f.in.heavy = true; f.Tick(); f.Tick(); return f.d.hero.finisherMove && f.d.hero.act == Act::Attack ? 1.f : 0.f; }, 1.f, 1.f); break;
			case PerkKind::DoubleCut: Ratio(k, h, "a light after a slipped blow", [k, h](bool on) { Field f(k, on, h); f.Foe_({150.f, 0.f, 0.f}); f.d.hero.invuln = 0.1f; f.Blow(5.f, 0, &f.d.foes[0]); f.in.light = true; f.Run(0.8f); return Lost(f.d.foes[0]); }, 2.f, 0.02f); break;
			case PerkKind::GroundWave: More(k, h, "a foe ten metres off when she lets go", [k, h](bool on) { Field f(k, on, h); Fighter& e = f.Foe_({980.f, 0.f, 0.f}); e.act = Act::Stagger; e.hold = 9.f; f.Heavy(1.0f); return Lost(f.d.foes[0]) > 5.f ? 1.f : 0.f; }, 1.f, 1.f); break;
			case PerkKind::Shockwave: More(k, h, "foes staggered beside one with a broken guard", [k, h](bool on) { Field f(k, on, h); f.Foe_({150.f, 0.f, 0.f}); const int a = f.Foe_({150.f, 380.f, 0.f}).id; f.d.foes[0].act = Act::GuardBroken; f.d.foes[0].hold = 9.f; f.in.heavy = true; bool got = false; for (int n = 0; n < 90; ++n) { f.Tick(); got = got || f.d.Find(a)->act == Act::Stagger; } return got && Lost(*f.d.Find(a)) <= 0.f ? 1.f : 0.f; }, 1.f, 1.f); break;
			case PerkKind::Drag: More(k, h, "centimetres nearer after a heavy", [k, h](bool on) { Field f(k, on, h); const float far = GetWeapon(f.d.hero.Current()).heavy.strikes[0].reach; f.Foe_({far, 0.f, 0.f}); f.in.heavy = true; f.Tick(); f.d.hero.custom.lunge = 0.f; f.Run(1.2f); return -Dist2D(f.d.foes[0].pos, f.d.hero.pos); }, 60.f, 600.f); break;
			case PerkKind::Turtle: More(k, h, "a blow in the back that is blocked", [k, h](bool on) { Field f(k, on, h); f.Guard(); f.d.hero.yaw = 0.f; Strike s; s.damage = 10.f; s.guard = 10.f; f.d.Hit(s, f.d.hero.pos - Vec3(150.f, 0.f, 0.f), nullptr); return f.d.hero.hp >= 100.f ? 1.f : 0.f; }, 1.f, 1.f); break;
			case PerkKind::NextMark: More(k, h, "a second foe shot by the arrow that killed the first", [k, h](bool on) { Field f(k, on, h); f.Foe_({300.f, 0.f, 0.f}).hp = 1.f; f.Foe_({500.f, 420.f, 0.f}); f.in.light = true; f.Run(1.2f); return Lost(f.d.foes.back()) > 0.f ? 1.f : 0.f; }, 1.f, 1.f); break;
			case PerkKind::Pin: More(k, h, "seconds a bolt holds a foe", [k, h](bool on) { Field f(k, on, h); f.Foe_({300.f, 0.f, 0.f}); f.in.light = true; float t = 0.f; for (int n = 0; n < 240; ++n) { f.Tick(); t += f.d.foes[0].act == Act::Reel ? kFrame : 0.f; } return t; }, 1.2f, 1.6f); break;
			case PerkKind::Skip: More(k, h, "a second foe hit by one throw", [k, h](bool on) { Field f(k, on, h); f.Foe_({300.f, 0.f, 0.f}); f.Foe_({400.f, 400.f, 0.f}); f.in.light = true; f.Run(1.2f); return Lost(f.d.foes[0]) > 0.f && Lost(f.d.foes[1]) > 0.f ? 1.f : 0.f; }, 1.f, 1.f); break;
			default: break;
			}

		};
		for (const PerkKind k : pool.minor) { if (k != PerkKind::None) { Each(k); } }
		for (const PerkKind k : pool.major) { if (k != PerkKind::None) { Each(k); } }
		Each(pool.legend);
	}
}
} // namespace

int main(int argc, char** argv)
{
	gSkills = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Data/Afterbell-Skills.json");
	Headgear(); Bracers(); Boots(); Chest(); Charms(); Saddles(); Pouches(); Weapons();
	std::vector<const char*> ids;
	for (int i = 0; i < kWeapons; ++i) { ids.push_back(GetWeapon(static_cast<Weapon>(i)).id); }
	for (const Case& c : gCases)
	{
		gSeen[static_cast<int>(c.kind)][static_cast<int>(c.home)] = true;
		const char* name = GetPerk(c.kind).name;
		if (argc > 1 && std::string(argv[1]) != GetPerk(c.kind).id) { continue; }
		const float off = c.measure(false), on = c.measure(true);
		for (int i = 0; i < kWeapons; ++i) { EditWeapon(static_cast<Weapon>(i)).id = ids[static_cast<size_t>(i)]; }
		const float got = c.ratio ? on / off : on - off;
		CHECKM((!c.ratio || off > 0.0001f) && got >= c.least - 0.0005f && got <= c.most + 0.0005f, "%s on %s: %s, %.3f without and %.3f with, want %s %.3f to %.3f", name, GetPool(c.home).name, c.what, off, on, c.ratio ? "ratio" : "difference", c.least, c.most);
		if (argc > 1) { std::printf("%s on %s: %s, %.3f without, %.3f with\n", name, GetPool(c.home).name, c.what, off, on); }
	}
	// Nothing in any pool may go unmeasured, and nothing may sit in a pool it has no business in.
	for (int h = 0; h < kHomes; ++h)
	{
		const PerkPool& p = GetPool(static_cast<Home>(h));
		int minor = 0, major = 0;
		for (const PerkKind k : p.minor) { if (k == PerkKind::None) { continue; } ++minor; CHECKM(GetPerk(k).tier == PerkTier::Minor && gSeen[static_cast<int>(k)][h], "%s on %s is not measured", GetPerk(k).name, p.name); }
		for (const PerkKind k : p.major) { if (k == PerkKind::None) { continue; } ++major; CHECKM(GetPerk(k).tier == PerkTier::Major && gSeen[static_cast<int>(k)][h], "%s on %s is not measured", GetPerk(k).name, p.name); }
		CHECKM(GetPerk(p.legend).tier == PerkTier::Legend && gSeen[static_cast<int>(p.legend)][h], "%s on %s is not measured", GetPerk(p.legend).name, p.name);
		CHECKM(minor >= 3 && major >= 2, "%s has %d minor and %d major perks", p.name, minor, major);
	}
	for (int k = 1; k < kPerks; ++k) { bool any = false; for (const auto& h : gSeen[k]) { any = any || h; } CHECKM(any, "%s is measured nowhere", GetPerk(static_cast<PerkKind>(k)).name); }
	CHECK(!Allowed(Home::Boots, PerkKind::QuickReload) && !Allowed(Home::Bows, PerkKind::LongGallop) && !Allowed(Home::Boots, PerkKind::None));
	return Done("perks");
}
