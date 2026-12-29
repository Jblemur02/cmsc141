// Every armor effect has to change something that can be measured.
#include "rig.h"
#include <cmath>
using namespace ab;

namespace
{
struct Fit : Rig
{
	Fit() { g.NewGame(); g.SkipIntro(); Run(0.2f); d.ClearFoes(); }
	Wardrobe& W() { return g.prog.wardrobe; }
	void Dress(ArmorSet s, int n) { for (int i = 0; i < kGearSlots; ++i) { W().worn[i] = -1; } for (int i = 0; i < n; ++i) { W().Grant(s, static_cast<GearSlot>(i)); W().Wear(s, static_cast<GearSlot>(i)); } }
	void Warp(const Vec3& to, float yaw) { Vec3 p = to; p.z = world.Ground(to + Vec3(0.f, 0.f, 200.f), 900.f); g.stride.Reset(p, yaw); walk.s = g.stride; d.hero.pos = p; }
	void Strike_(float dmg, int flags, Fighter* by, float push = 0.f) { Strike s; s.damage = dmg; s.guard = 10.f; s.push = push; s.flags = static_cast<uint16_t>(flags); d.hero.invuln = 0.f; d.Hit(s, by ? by->pos : d.hero.pos + YawDir(d.hero.yaw) * 100.f, by); }
};

void Ranks()
{
	Wardrobe w;
	CHECK(w.Protection() == 0.f && w.Loudness() == 1.f && w.Poise() == 1.f);
	CHECK(w.Grant(ArmorSet::NightHeron, GearSlot::Head) && !w.Grant(ArmorSet::NightHeron, GearSlot::Head));
	CHECK(w.worn[0] == 0 && !w.Wear(ArmorSet::Kilnplate, GearSlot::Head));
	CHECK(!w.Raise(ArmorSet::NightHeron, GearSlot::Head));
	Cost all;
	for (int r = 1; r <= kTopRank; ++r) { const Cost c = RankCost(r); all.silver += c.silver; all.salvage += c.salvage; all.ingots += c.ingots; }
	w.silver = all.silver; w.salvage = all.salvage; w.ingots = all.ingots;
	const float before = w.Protection();
	int n = 0; while (w.Raise(ArmorSet::NightHeron, GearSlot::Head)) { ++n; }
	CHECKM(n == kTopRank && w.silver == 0 && w.salvage == 0 && w.ingots == 0, "%d ranks, %d %d %d left", n, w.silver, w.salvage, w.ingots);
	CHECKM(std::fabs(w.Protection() / before - 1.3f) < 0.001f, "three in a hundred a rank: %.3f", w.Protection() / before);
	for (int s = 0; s < kSets; ++s) { Wardrobe k; for (int g = 0; g < kGearSlots; ++g) { k.Grant(static_cast<ArmorSet>(s), static_cast<GearSlot>(g)); } CHECKM(k.Count(static_cast<ArmorSet>(s)) == 4 && k.Protection() > 0.05f && k.Protection() < 0.3f, "%s protects %.3f", GetSet(static_cast<ArmorSet>(s)).name, k.Protection()); }
}
void Blows()
{
	const auto Hurt = [](ArmorSet s, int n, int flags) { Fit f; f.Dress(s, n); const float was = f.d.hero.hp; f.Strike_(20.f, flags, nullptr); return was - f.d.hero.hp; };
	const float bare = Hurt(ArmorSet::Kilnplate, 0, 0), plate = Hurt(ArmorSet::Kilnplate, 4, 0), fire = Hurt(ArmorSet::Kilnplate, 4, SF_Fire), one = Hurt(ArmorSet::Kilnplate, 1, SF_Fire);
	CHECKM(bare == 20.f && plate < 17.f && plate > 12.f, "%.1f and %.1f", bare, plate);
	CHECKM(fire < plate * 0.65f && one > 18.f, "fire %.1f, with one piece %.1f", fire, one);
	// A better edge bites deeper.
	const auto Bite = [](int rank) { Fit f; f.W().edge[0] = static_cast<int8_t>(rank); const int id = f.d.AddFoe(Foe::Bulwark, f.d.hero.pos + YawDir(f.d.hero.yaw) * 150.f, 0.f, -1); f.d.Find(id)->act = Act::Exposed; f.d.Find(id)->hold = 9.f; Pad p; p.light = true; f.Tick(p); f.Run(0.6f); const Fighter* e = f.d.Find(id); return e->maxHp - e->hp; };
	const float dull = Bite(0), sharp = Bite(10);
	CHECKM(dull > 1.f && std::fabs(sharp / dull - 1.3f) < 0.02f, "%.2f and %.2f", dull, sharp);
	// Fire and cold linger, and the right coat halves them.
	for (const bool hot : {true, false})
	{
		float left[2];
		for (int k = 0; k < 2; ++k) { Fit f; f.Dress(hot ? ArmorSet::Kilnplate : ArmorSet::Snowmantle, k * 2); f.d.scorching = hot; f.d.freezing = !hot; const int id = f.d.AddFoe(Foe::Watchman, f.d.hero.pos + YawDir(f.d.hero.yaw) * 150.f, 0.f, -1); f.Strike_(5.f, hot ? SF_Chant : 0, f.d.Find(id)); left[k] = hot ? f.d.hero.burn : f.d.hero.chill; }
		CHECKM(left[0] > 2.f && left[1] > 0.f && left[1] < left[0] * 0.55f, "%s %.1f and %.1f", hot ? "burn" : "chill", left[0], left[1]);
	}
	{ Fit f; f.d.hero.burn = 3.f; f.d.hero.hp = 4.f; f.Run(3.5f); CHECKM(f.d.hero.hp >= 1.f && f.d.hero.burn == 0.f, "embers leave %.1f", f.d.hero.hp); }
	{
		float push[2];
		for (int k = 0; k < 2; ++k) { Fit f; f.Dress(ArmorSet::Kilnplate, k * 4); f.Strike_(5.f, 0, nullptr, 100.f); push[k] = Len(f.d.hero.push); }
		CHECKM(push[1] < push[0] * 0.6f, "thrown %.0f and %.0f", push[0], push[1]);
	}
}
void Parries()
{
	const auto Parry = [](ArmorSet s, int n, bool wet, int flags, Fit& f) { f.Dress(s, n); f.d.raining = wet; const int id = f.d.AddFoe(Foe::Watchman, f.d.hero.pos + YawDir(f.d.hero.yaw) * 150.f, 0.f, -1); f.d.hero.act = Act::Guard; f.d.hero.parryT = 0.1f; f.d.hero.infuse = 0.f; f.Strike_(9.f, flags, f.d.Find(id)); return id; };
	{ Fit f; const int id = Parry(ArmorSet::ReefGuard, 4, true, 0, f); CHECK(f.d.Find(id)->chill > 3.f); }
	{ Fit f; const int id = Parry(ArmorSet::ReefGuard, 4, false, 0, f); CHECK(f.d.Find(id)->chill == 0.f); }
	{ Fit f; const int id = Parry(ArmorSet::ReefGuard, 3, true, 0, f); CHECK(f.d.Find(id)->chill == 0.f); }
	{ Fit f; Parry(ArmorSet::Kilnplate, 4, false, SF_Heavy, f); CHECK(f.d.hero.infuse > 3.f && f.d.hero.infused == Element::Fire); }
	{ Fit f; Parry(ArmorSet::Kilnplate, 4, false, 0, f); CHECK(f.d.hero.infuse == 0.f); }
}
void Steps()
{
	const auto Walk = [](ArmorSet s, int n, bool low) { Fit f; f.Dress(s, n); f.Warp({2000.f, -11900.f, 1900.f}, 90.f); f.Run(0.3f); if (low) { Pad q; q.slide = true; f.Tick(q); } Pad p; p.move = {0.f, 1.f, 0.f}; float most = 0.f; for (int i = 0; i < 50; ++i) { f.Tick(p); if (i > 20) { most = std::max(most, f.d.noise); } } return most; };
	const float bare = Walk(ArmorSet::NightHeron, 0, true), heron = Walk(ArmorSet::NightHeron, 2, true), plate = Walk(ArmorSet::Kilnplate, 4, false), run = Walk(ArmorSet::Kilnplate, 0, false);
	CHECKM(bare > 50.f && heron < bare * 0.6f, "crouching carries %.0f and %.0f cm", bare, heron);
	CHECKM(plate > run * 1.3f, "running carries %.0f and in plate %.0f cm", run, plate);
	// Water holds her back.
	const auto Wade = [](int n) { Fit f; f.Dress(ArmorSet::ReefGuard, n); StrideInput in; Stride& s = f.g.stride; s.vel = {}; for (int i = 0; i < 60; ++i) { in.move = {1.f, 0.f, 0.f}; in.water = s.pos.z + 110.f; in.wade = f.W().Two(ArmorSet::ReefGuard) ? 0.85f : 0.5f; s.grounded = true; s.Tick(1.f / 60.f, in); } return Len2D(s.vel); };
	const float slow = Wade(0), quick = Wade(2);
	CHECKM(slow > 100.f && quick > slow * 1.5f, "wading %.0f and %.0f", slow, quick);
}
void Smith()
{
	Fit f;
	f.W().silver = 900; f.W().salvage = 90; f.W().ingots = 9;
	f.W().Grant(ArmorSet::NightHeron, GearSlot::Head);
	f.Warp({2000.f, 4000.f, 1900.f}, 0.f);
	CHECK(!f.g.AtSmith() && !f.g.Raise(ArmorSet::NightHeron, GearSlot::Head) && !f.g.Hone(Weapon::Refrain));
	const Thing* s = f.world.FindThing("smith-oru");
	CHECK(s != nullptr);
	if (s) { f.Warp(s->pos + Vec3(150.f, 0.f, 0.f), 0.f); }
	CHECK(f.g.AtSmith() && f.g.Raise(ArmorSet::NightHeron, GearSlot::Head) && f.g.Hone(Weapon::Refrain));
	CHECK(!f.g.Hone(Weapon::TollGlaive));
	// And all of it is still there after a save.
	Fit g; std::string err;
	CHECKM(g.g.LoadGame(f.g.SaveText(), "", err), "%s", err.c_str());
	CHECK(g.W().silver == f.W().silver && g.W().salvage == f.W().salvage && g.W().ingots == f.W().ingots && g.W().rank[0][0] == 1 && g.W().worn[0] == 0 && g.W().worn[1] == -1 && g.W().edge[0] == 1);
}
} // namespace
int main() { Ranks(); Blows(); Parries(); Steps(); Smith(); return Done("gear"); }
