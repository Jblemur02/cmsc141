// The sets of both shores at two and four pieces, the look of armor, and sums on the page against what happens in play.
#include "rig.h"
#include <cmath>
using namespace ab;

namespace
{
struct Fit : Rig
{
	Fit(ArmorSet s, int n) { g.NewGame(); g.SkipIntro(); Run(0.2f); d.ClearFoes(); Dress(s, n); }
	Wardrobe& W() { return g.prog.wardrobe; }
	/** Bare perks, so that only the set itself is measured. */
	void Dress(ArmorSet s, int n)
	{
		for (int i = 0; i < kGearSlots; ++i) { W().worn[i] = -1; }
		for (Traits& t : W().arms) { t = Traits(); t.rarity = Rarity::Common; }
		for (int i = 0; i < n; ++i) { W().Grant(s, static_cast<GearSlot>(i)); W().Wear(s, static_cast<GearSlot>(i)); W().armor[static_cast<int>(s)][i] = Traits(); W().armor[static_cast<int>(s)][i].rarity = Rarity::Common; }
	}
	void Put(const Vec3& to, float yaw) { Teleport(to, yaw); for (int i = 0; i < 20; ++i) { Tick(); } d.ClearFoes(); }
	Fighter& Foe_(float ahead, float right, Foe kind = Foe::Watchman)
	{
		const Vec3 p = d.hero.pos + YawDir(d.hero.yaw) * ahead + YawRight(d.hero.yaw) * right;
		Fighter& f = *d.Find(d.AddFoe(kind, p, DirYaw(d.hero.pos - p), -1));
		f.hp = f.maxHp = 5000.f; f.cool = 99.f;
		return f;
	}
	void Blow(float dmg, float guard, int flags, Fighter* by, float push = 0.f, Shape shape = Shape::Arc) { Strike s; s.shape = shape; s.damage = dmg; s.guard = guard; s.push = push; s.flags = static_cast<uint16_t>(flags); d.hero.invuln = 0.f; d.Hit(s, by ? by->pos : d.hero.pos + YawDir(d.hero.yaw) * 120.f, by); }
	void Guard(float parry) { d.hero.act = Act::Guard; d.hero.t = 0.f; d.hero.parryT = parry; }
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
const Vec3 Road() { return OnLand(300.f, 100.f); }

void Riverglass()
{
	// The first shallow place on the map that can be walked through.
	Fit m(ArmorSet::Riverglass, 0);
	Vec3 ford; bool found = false;
	for (float x = -1400.f; x < 1400.f && !found; x += 12.f)
	{
		for (float y = -1400.f; y < 1400.f && !found; y += 12.f)
		{
			bool all = true;
			for (int k = 0; k < 6 && all; ++k)
			{
				const Vec3 p = OnLand(x, y + 2.f * static_cast<float>(k));
				const float deep = m.g.WaterLevel(p) - World::Height(p.x, p.y);
				all = deep > 40.f && deep < 85.f && m.world.Free(p + Vec3(0.f, 0.f, 20.f), 34.f, 150.f) && std::fabs(m.world.Ground(p + Vec3(0.f, 0.f, 200.f), 900.f) - World::Height(p.x, p.y)) < 20.f;
			}
			if (all) { found = true; ford = OnLand(x, y); }
		}
	}
	CHECKM(found, "%s", "there is a ford somewhere");
	const auto Wade = [&ford](int n)
	{
		Fit f(ArmorSet::Riverglass, n);
		f.Put(ford, 90.f);
		float most = 0.f;
		for (int i = 0; i < 40; ++i) { Pad p; p.move = {0.f, 1.f, 0.f}; f.Tick(p); if (i > 20 && f.d.hero.wading) { most = std::max(most, f.d.noise / f.W().Loudness()); } }
		return most;
	};
	const float splash = Wade(1), quiet = Wade(2);
	CHECKM(splash > 100.f && std::fabs(quiet / splash - 0.5f) < 0.02f, "wading carries %.0f and %.0f cm", splash, quiet);
	// Four pieces: once out of the water, one burn is put out by itself.
	for (const int n : {3, 4})
	{
		Fit f(ArmorSet::Riverglass, n);
		HeroInput in;
		f.d.hero.wading = true; for (int i = 0; i < 10; ++i) { f.d.Step(1.f / 60.f, in); }
		f.d.hero.wading = false;
		for (int i = 0; i < 60; ++i) { f.d.Step(1.f / 60.f, in); }
		f.Blow(5.f, 0.f, SF_Fire | SF_Chant, nullptr);
		f.d.scorching = true; f.Foe_(150.f, 0.f); f.Blow(5.f, 0.f, SF_Chant, &f.d.foes[0]);
		const float first = f.d.hero.burn;
		f.d.hero.act = Act::Free; f.Blow(5.f, 0.f, SF_Chant, &f.d.foes[0]);
		const float second = f.d.hero.burn;
		CHECKM(n == 4 ? first < 0.01f && second > 1.f : first > 1.f, "with %d pieces the first burn is %.1f and the second %.1f", n, first, second);
	}
}
void Dunehide()
{
	float took[2];
	for (int k = 0; k < 2; ++k)
	{
		Fit f(ArmorSet::Dunehide, 1 + k); f.Put(Road(), 90.f);
		Pad p; p.mount = true; f.Tick(p);
		for (int i = 0; i < 260 && f.g.steed.state != Ride::Waiting; ++i) { f.Tick(); }
		for (int i = 0; i < 400 && !f.g.steed.Near(f.g.stride.pos); ++i) { Pad q; q.move = Norm(Flat(f.g.steed.pos - f.g.stride.pos)); f.Tick(q); }
		f.Tick(p);
		took[k] = 0.f; while (f.d.hero.warping && took[k] < 2.f) { f.Tick({}, 1.f / 120.f); took[k] += 1.f / 120.f; }
	}
	CHECKM(took[0] > 0.3f && took[1] < took[0] * 0.72f, "up in %.2f s and %.2f s", took[0], took[1]);
	// A cord round the horse's legs, and a sidestep.
	for (const int n : {3, 4})
	{
		Fit f(ArmorSet::Dunehide, n); f.Put(Road(), 90.f);
		CHECK(f.Mounted());
		Pad p; p.sprint = true; for (int i = 0; i < 90; ++i) { p.move = YawDir(f.g.stride.yaw); f.Tick(p); }
		const float free = f.g.stride.Pace();
		f.d.hero.snare = 3.f;
		for (int i = 0; i < 60; ++i) { p.move = YawDir(f.g.stride.yaw); f.Tick(p); }
		const float tied = f.g.stride.Pace();
		CHECKM(tied < free * 0.5f && f.d.hero.snare > 0.f, "a tether slows the horse from %.0f to %.0f", free, tied);
		p.dodge = true; p.move = YawRight(f.g.stride.yaw); f.Tick(p); p.dodge = false; f.Tick(p);
		CHECKM((f.d.hero.snare <= 0.f) == (n == 4), "%d pieces, %.2f s of tether left after a sidestep", n, f.d.hero.snare);
	}
	// And slingers do throw one, at riders only.
	for (const bool riding : {false, true})
	{
		Fit f(ArmorSet::Dunehide, 0);
		HeroInput in; in.mounted = riding;
		Fighter& s = f.Foe_(600.f, 0.f, Foe::Slinger); s.cool = 0.f; s.aware = true;
		bool cord = false; float snared = 0.f;
		for (int i = 0; i < 600; ++i) { f.d.Step(1.f / 60.f, in); f.d.hero.hp = 100.f; for (const Shot& b : f.d.shots) { cord = cord || b.tether; } snared = std::max(snared, f.d.hero.snare); }
		CHECKM(cord == riding && (snared > 0.f) == riding, "%s: cord %d, held %.1f s", riding ? "on a horse" : "on foot", cord, snared);
	}
}
void FaultIron()
{
	float push[2];
	for (int k = 0; k < 2; ++k) { Fit f(ArmorSet::FaultIron, 1 + k); f.Blow(5.f, 0.f, 0, nullptr, 100.f); push[k] = Len(f.d.hero.push) / f.W().Poise(); }
	CHECKM(std::fabs(push[1] / push[0] - 0.55f) < 0.02f, "thrown %.0f and %.0f", push[0], push[1]);
	for (const int n : {3, 4})
	{
		Fit f(ArmorSet::FaultIron, n); f.Put(Road(), 90.f);
		const int by = f.Foe_(500.f, 0.f).id;
		f.d.Find(by)->act = Act::Reel; f.d.Find(by)->hold = 9.f;
		f.Guard(0.1f); f.Blow(10.f, 10.f, SF_Low, f.d.Find(by), 0.f, Shape::Ring);
		f.Run(1.f);
		const Fighter* e = f.d.Find(by);
		CHECKM((e->maxHp - e->hp > 10.f) == (n == 4), "%d pieces send back %.1f damage", n, e->maxHp - e->hp);
		// A plain cut is no ground wave.
		Fit c(ArmorSet::FaultIron, 4); c.Put(Road(), 90.f); const int id = c.Foe_(500.f, 0.f).id; c.d.Find(id)->act = Act::Reel; c.d.Find(id)->hold = 9.f; c.Guard(0.1f); c.Blow(10.f, 10.f, 0, c.d.Find(id)); c.Run(1.f);
		CHECK(c.d.Find(id)->hp == c.d.Find(id)->maxHp);
	}
}
void Thorncoat()
{
	float held[2];
	for (int k = 0; k < 2; ++k)
	{
		Fit f(ArmorSet::Thorncoat, 1 + k); f.Put(Road(), 90.f); HeroInput in;
		Shot b; b.pos = f.d.hero.pos + YawDir(90.f) * 300.f + Vec3(0.f, 0.f, 100.f); b.vel = YawDir(90.f) * -1700.f; b.life = 1.f; b.damage = 5.f; b.radius = 16.f; b.id = 9001; b.serial = 900001u; b.tether = true;
		f.d.shots.push_back(b);
		held[k] = 0.f; for (int i = 0; i < 60; ++i) { f.d.Step(1.f / 60.f, in); held[k] = std::max(held[k], f.d.hero.snare); }
	}
	CHECKM(held[0] > 2.f && std::fabs(held[1] / held[0] - 0.5f) < 0.02f, "held for %.2f s and %.2f s", held[0], held[1]);
	// Held on foot means slow on foot.
	{ Fit f(ArmorSet::Thorncoat, 0); f.Put(Road(), 90.f); Pad p; p.move = {0.f, 1.f, 0.f}; for (int i = 0; i < 40; ++i) { f.Tick(p); } const float free = Len2D(f.g.stride.vel); f.d.hero.snare = 2.f; for (int i = 0; i < 40; ++i) { f.Tick(p); } CHECKM(Len2D(f.g.stride.vel) < free * 0.7f, "%.0f and %.0f", free, Len2D(f.g.stride.vel)); }
	for (const int n : {3, 4})
	{
		Fit f(ArmorSet::Thorncoat, n); f.Put(Road(), 90.f);
		const int a = f.Foe_(150.f, 0.f).id, b = f.Foe_(300.f, 260.f).id;
		f.Guard(0.1f); f.Blow(5.f, 5.f, 0, f.d.Find(a)); f.Run(0.12f);
		Pad p; p.light = true; f.Tick(p);
		bool held = false; for (int i = 0; i < 45; ++i) { f.Tick(); held = held || f.d.Find(b)->act == Act::Reel; }
		CHECKM(held == (n == 4), "%d pieces, the second foe is %s", n, held ? "held" : "free");
	}
}
void Prism()
{
	float cost[2];
	for (int k = 0; k < 2; ++k)
	{
		Fit f(ArmorSet::PrismMail, 1 + k); f.Put(Road(), 90.f);
		Fighter& e = f.Foe_(900.f, 0.f); Strike s; s.shape = Shape::Shot; s.damage = 10.f; s.guard = 20.f; s.speed = 1700.f; s.shots = 1;
		Pad p; p.guard = true; f.Tick(p); f.Run(0.f); for (int i = 0; i < 30; ++i) { f.Tick(p); }
		const float was = f.d.hero.guard;
		Shot b; b.pos = f.d.hero.pos + YawDir(f.d.hero.yaw) * 300.f + Vec3(0.f, 0.f, 100.f); b.vel = YawDir(f.d.hero.yaw) * -1700.f; b.life = 1.f; b.damage = 10.f; b.guard = 20.f; b.radius = 16.f; b.from = e.id; b.id = 9001; b.serial = 900001u;
		f.d.shots.push_back(b);
		float low = was; for (int i = 0; i < 30; ++i) { f.Tick(p); low = std::min(low, f.d.hero.guard); }
		cost[k] = was - low;
	}
	CHECKM(cost[0] > 10.f && std::fabs(cost[1] / cost[0] - 0.4f) < 0.03f, "a dart costs %.1f and %.1f guard", cost[0], cost[1]);
	for (const int n : {3, 4})
	{
		Fit f(ArmorSet::PrismMail, n); f.Put(Road(), 90.f);
		const int e = f.Foe_(900.f, 0.f).id, h = f.Foe_(700.f, 500.f, Foe::Veiled).id;
		f.d.Find(h)->hidden = true; f.d.Find(h)->reveal = 0.f;
		Shot b; b.pos = f.d.hero.pos + YawDir(f.d.hero.yaw) * 160.f + Vec3(0.f, 0.f, 100.f); b.vel = YawDir(f.d.hero.yaw) * -1700.f; b.life = 1.f; b.damage = 10.f; b.guard = 5.f; b.radius = 16.f; b.from = e; b.id = 9001; b.serial = 900001u;
		f.d.shots.push_back(b);
		Pad p; p.guard = true; for (int i = 0; i < 8; ++i) { f.Tick(p); }
		CHECKM((f.d.Find(h)->reveal > 1.f) == (n == 4), "%d pieces, seen for %.1f s", n, f.d.Find(h)->reveal);
	}
}
void Crossing()
{
	float took[2];
	for (int k = 0; k < 2; ++k)
	{
		Fit f(ArmorSet::CrossingRobes, 1 + k);
		f.d.allies.push_back({77, f.d.hero.pos + Vec3(100.f, 0.f, 0.f), 0.f});
		took[k] = 0.f; while (f.d.allies[0].hp <= 0.f && took[k] < 9.f) { f.d.allies[0].pos = f.d.hero.pos + Vec3(100.f, 0.f, 0.f); HeroInput in; f.d.Step(1.f / 60.f, in); took[k] += 1.f / 60.f; }
	}
	CHECKM(took[0] > 2.8f && took[0] < 3.2f && std::fabs(took[1] / took[0] - 0.5f) < 0.04f, "on its feet after %.1f and %.1f s", took[0], took[1]);
	// Thanks hold off what the guard would have paid for.
	for (const int n : {3, 4})
	{
		Fit f(ArmorSet::CrossingRobes, n);
		f.d.Thanks();
		f.Guard(0.f); const float was = f.d.hero.guard; f.Blow(5.f, 20.f, 0, nullptr);
		CHECKM((f.d.hero.guard >= was) == (n == 4), "%d pieces, a block costs %.1f", n, was - f.d.hero.guard);
	}
	// And a real rescue gives them.
	Fit f(ArmorSet::CrossingRobes, 4);
	const Encounter* e = nullptr;
	for (const Encounter& x : f.world.encounters) { if (x.rescue && x.region == Region::Crownreach) { e = &x; break; } }
	for (const Encounter& x : f.world.encounters) { if (!e && x.rescue) { e = &x; } }
	CHECK(e != nullptr);
	if (!e) { return; }
	f.d.invincible = true;
	f.Teleport(e->pos + Vec3(0.f, 0.f, 0.f), 0.f); f.Run(0.3f);
	CHECK(!f.d.allies.empty());
	for (Fighter& x : f.d.foes) { x.hp = 0.f; x.act = Act::Dead; x.t = 0.f; }
	f.Run(0.2f);
	CHECKM(f.g.prog.rescued.count(e->id) == 1 && f.d.hero.shield > 6.f, "after %s the shield lasts %.1f s", e->id.c_str(), f.d.hero.shield);
}

/** Every number on the page has to be the one she feels. */
void Sums()
{
	const auto Fresh = [](int set) { Fit f(ArmorSet::Kilnplate, 0); if (set >= 0) { for (int g = 0; g < kGearSlots; ++g) { f.W().Grant(static_cast<ArmorSet>(set), static_cast<GearSlot>(g)); f.W().Wear(static_cast<ArmorSet>(set), static_cast<GearSlot>(g)); } } return f.g.SaveText(); };
	const auto With = [](Fit& f, const std::string& text) { std::string err; f.g.LoadGame(text, "", err); f.Run(0.2f); f.d.ClearFoes(); f.Put(Road(), 90.f); };
	for (int s = -1; s < kSets; ++s)
	{
		const std::string text = Fresh(s);
		Fit f(ArmorSet::Kilnplate, 0); With(f, text);
		const Tally t = f.W().Sum(f.d.hero.Current());
		const float was = f.d.hero.hp;
		f.Blow(20.f, 0.f, 0, nullptr, 100.f);
		const float took = (was - f.d.hero.hp) / 20.f, push = Len(f.d.hero.push) / 220.f;
		Fit r(ArmorSet::Kilnplate, 0); With(r, text);
		Pad p; p.move = {0.f, 1.f, 0.f}; float loud = 0.f; for (int i = 0; i < 40; ++i) { r.Tick(p); if (i > 20) { loud = std::max(loud, r.d.noise); } }
		const char* n = s < 0 ? "nothing" : GetSet(static_cast<ArmorSet>(s)).name;
		CHECKM(std::fabs(took - (1.f - t.protection)) < 0.005f, "%s: the page says %.3f of a blow, she takes %.3f", n, 1.f - t.protection, took);
		CHECKM(std::fabs(push - t.push) < 0.01f, "%s: the page says %.3f, she is thrown %.3f", n, t.push, push);
		static float bare = 0.f; if (s < 0) { bare = loud; }
		CHECKM(std::fabs(loud / bare - t.noise) < 0.01f, "%s: the page says %.3f, she is heard at %.3f", n, t.noise, loud / bare);
	}
}
void Looks()
{
	Fit f(ArmorSet::Kilnplate, 4);
	f.W().Grant(ArmorSet::HighSilk, GearSlot::Head);
	const Tally was = f.W().Sum(Weapon::Refrain);
	CHECK(f.W().Shown(GearSlot::Head) == static_cast<int>(ArmorSet::Kilnplate));
	CHECK(!f.g.Pretend(GearSlot::Chest, static_cast<int>(ArmorSet::HighSilk)));      // not owned
	CHECK(f.g.Pretend(GearSlot::Head, static_cast<int>(ArmorSet::HighSilk)) && f.W().Shown(GearSlot::Head) == static_cast<int>(ArmorSet::HighSilk));
	const Tally now = f.W().Sum(Weapon::Refrain);
	CHECKM(was.protection == now.protection && was.noise == now.noise && was.push == now.push && f.W().Four(ArmorSet::Kilnplate), "%s", "only the look has changed");
	Fit g(ArmorSet::Kilnplate, 0); std::string err;
	CHECK(g.g.LoadGame(f.g.SaveText(), "", err) && g.W().Shown(GearSlot::Head) == static_cast<int>(ArmorSet::HighSilk));
	f.W().Doff(GearSlot::Head); CHECK(f.W().Shown(GearSlot::Head) == -1);
	CHECK(f.g.Pretend(GearSlot::Head, -1) && f.W().look[0] == -1);
	int marks[4] = {}; for (int r = 0; r <= kTopRank; ++r) { ++marks[Wardrobe::Fittings(r)]; }
	CHECKM(marks[0] == 3 && marks[1] == 3 && marks[2] == 4 && marks[3] == 1, "%s", "fittings change at 3, 6 and 10");
}

/** The bonuses of the first shore that nothing else measures: a takedown from a roof, walls, landings and shattered ice. */
void Homeland()
{
	const ArmorSet heron = ArmorSet::NightHeron, moss = ArmorSet::Mossweave, snow = ArmorSet::Snowmantle, silk = ArmorSet::HighSilk;
	const auto Fall = [](Fit& f, float high) { f.g.stride.pos.z += high; f.g.stride.vel = {}; f.g.stride.grounded = false; f.walk.s = f.g.stride; for (int i = 0; i < 400; ++i) { f.Tick(); if (f.g.stride.grounded && i > 5) { break; } } };
	// Night Heron: down on a guard from above, and a lure is back in the bag.
	const auto Drop = [&heron](int n)
	{
		Fit f(heron, n); f.Put(Road(), 0.f);
		Fighter& g = f.Foe_(150.f, 0.f); g.aware = false; g.hp = g.maxHp = 40.f; const int id = g.id;
		f.g.lures = 1;
		f.g.stride.pos.z += 420.f; f.g.stride.vel = {}; f.g.stride.grounded = false; f.walk.s = f.g.stride; f.d.hero.pos = f.g.stride.pos;
		for (int i = 0; i < 90; ++i) { Pad p; p.takedown = f.g.mark.way == Way::Above; f.Tick(p); }
		CHECKM(!f.d.Find(id) || !f.d.Find(id)->Alive(), "%s", "she came down on him");
		return f.g.lures;
	};
	{ const int three = Drop(3), four = Drop(4); CHECKM(three == 1 && four == 2, "lures after a takedown from above: %d with three pieces, %d with four", three, four); }

	// Mossweave and High Silk at a wall. The first one near the start that can be climbed will do.
	Vec3 at; float side = 0.f; bool known = false;
	const auto Hold = [](Fit& r, const Vec3& p, float y) { r.Put(p, y); Pad q; q.move = YawDir(y); q.jump = true; r.Tick(q); q.jump = false; q.jumpHeld = true; for (int i = 0; i < 70 && r.g.stride.gait != Gait::Climb; ++i) { r.Tick(q); } return r.g.stride.gait == Gait::Climb; };
	{
		Fit r(moss, 0);
		for (int k = 0; k < 160 && !known; ++k)
		{
			const Vec3 from = OnLand(-40.f + 9.f * static_cast<float>(k % 14), -90.f + 14.f * static_cast<float>(k / 14)) + Vec3(0.f, 0.f, 120.f);
			if (!r.world.Free(from, 34.f, 170.f)) { continue; }
			for (float y = 0.f; y < 360.f && !known; y += 90.f)
			{
				const RayHit h = r.world.Ray(from, from + YawDir(y) * 700.f);
				if (!h.hit || std::fabs(h.normal.z) > 0.1f || Dot(h.normal, YawDir(y)) > -0.95f || !r.world.Ray(from + Vec3(0.f, 0.f, 260.f), from + Vec3(0.f, 0.f, 260.f) + YawDir(y) * 760.f).hit) { continue; }
				const Vec3 p = h.pos + h.normal * 60.f - Vec3(0.f, 0.f, 110.f);
				if (Hold(r, p, y)) { at = p; side = y; known = true; }
			}
		}
	}
	CHECKM(known, "%s", "there is a wall to climb near the start");
	const auto Spent = [&](int n) { Fit r(moss, n); if (!Hold(r, at, side)) { return -1.f; } const float was = r.g.stride.grip; r.Run(3.f); return r.g.stride.gait == Gait::Climb ? was - r.g.stride.grip : -1.f; };
	{ const float one = Spent(1), two = Spent(2); CHECKM(one > 0.f && std::fabs(two / one - 1.f / 1.35f) < 0.03f, "grip spent in three seconds: %.3f, and %.3f in two pieces", one, two); }
	const auto Kick = [&](int n) { Fit r(silk, n); if (!Hold(r, at, side)) { return -1.f; } r.Run(0.3f); Pad p; p.jump = true; r.Tick(p); r.Tick(); return r.d.hero.dive; };
	{ const float three = Kick(3), four = Kick(4); CHECKM(three == 0.f && four > 2.f, "the diving cut is ready for %.1f s after a kick with three pieces, %.1f s with four", three, four); }

	// High Silk: a long fall costs less, and a short one is not heard as far.
	const auto Hurt = [&](int n) { Fit r(silk, n); r.Put(Road(), 0.f); Fall(r, 1200.f); r.Tick(); return r.d.hero.MaxHp(r.g.book) - r.d.hero.hp; };
	{ const float one = Hurt(1), two = Hurt(2); CHECKM(one > 5.f && std::fabs(two / one - 0.6f) < 0.04f, "twelve metres down: %.1f, and %.1f in two pieces", one, two); }
	const auto Doubt = [&](int n)
	{
		Fit r(silk, n); r.Put(Road(), 0.f);
		Vec3 p = r.g.stride.pos + Vec3(400.f, 0.f, 0.f); p.z = r.world.Ground(p + Vec3(0.f, 0.f, 200.f), 900.f);
		const int id = r.d.AddFoe(Foe::Watchman, p, 0.f, 0); r.d.Find(id)->beat = {p}; r.d.Find(id)->faces = 0.f;
		Fall(r, 260.f); r.Tick(); r.Tick();
		return r.d.Find(id)->doubt;
	};
	{ const float one = Doubt(1), two = Doubt(2); CHECKM(one > 0.3f && two < 0.3f, "a guard with his back turned: doubt %.2f, and %.2f in two pieces", one, two); }

	// Mossweave: after a landing on a pole or a bough her next steps make no sound.
	const auto Steps = [&](int n)
	{
		Fit r(moss, n);
		for (const Placement& q : r.world.items)
		{
			if (q.piece != Piece::BeamPole) { continue; }
			const Vec3 dir = YawDir(q.yaw), spot = q.pos + dir * 150.f + Vec3(0.f, 0.f, 12.f);
			if (!r.world.Free(spot, 30.f, 320.f)) { continue; }
			r.Put(spot, q.yaw); r.d.ClearFoes();
			Fall(r, 120.f);
			if (!r.g.stride.grounded || !(r.g.stride.floorTags & ST_Beam)) { continue; }
			float most = 0.f; Pad p; p.move = dir * -1.f;
			for (int i = 0; i < 20; ++i) { r.Tick(p); if (r.g.stride.grounded) { most = std::max(most, r.d.noise); } }
			return most;
		}
		return -1.f;
	};
	{ const float three = Steps(3), four = Steps(4); CHECKM(three > 50.f && four == 0.f, "steps along a pole carry %.0f cm with three pieces, %.0f with four", three, four); }

	// Snowmantle: ice that shatters under a heavy cut gives guard back.
	const auto Shatter = [&](int n)
	{
		Fit r(snow, n); r.Put(Road(), 0.f); Fighter& f = r.Foe_(150.f, 0.f); f.chill = 9.f; const int id = f.id;
		float low = 1e9f, best = 0.f;
		for (int i = 0; i < 90; ++i) { r.d.hero.guardDelay = 9.f; Pad p; p.heavy = i == 0; if (r.d.Find(id)->chill > 0.f) { r.d.hero.guard = 10.f; } r.Tick(p); low = std::min(low, r.d.hero.guard); if (r.d.Find(id)->chill <= 0.f) { best = std::max(best, r.d.hero.guard); break; } }
		return best;
	};
	{ const float three = Shatter(3), four = Shatter(4); CHECKM(three < 14.f && four > three + 25.f, "guard after shattered ice: %.0f with three pieces, %.0f with four", three, four); }
}
} // namespace
int main() { Homeland(); Riverglass(); Dunehide(); FaultIron(); Thorncoat(); Prism(); Crossing(); Sums(); Looks(); return Done("sets"); }
