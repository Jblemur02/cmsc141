// Being seen, being heard, quiet takedowns, bodies and lures, on a flat field.
#include "check.h"
#include "sim.h"
using namespace ab;

namespace
{
std::string gJson;
void Init(Bench& b, std::initializer_list<Ability> have = {}, int bosses = 12)
{
	std::string err;
	b.graph.Load(gJson, err);
	b.book.Bind(&b.graph);
	for (const Ability a : have) { for (const int i : b.book.CheapestRoute(b.graph.NodeOf(a), bosses).order) { b.book.Buy(i, bosses, 1); } }
	b.d.Reset(3);
	b.d.Bind(&b.book, &b.world);
	b.d.Rest();
}
/** A guard at the origin who looks north, and Ren somewhere round him. */
struct Yard : Bench
{
	int id = -1;
	Yard(const Vec3& ren, Foe kind = Foe::Watchman, float facing = 0.f)
	{
		Init(*this);
		id = Add(kind, {}, facing);
		d.hero.pos = ren;
		in.crouched = true; in.seen = 0.45f;
	}
	int Add(Foe kind, const Vec3& at, float facing)
	{
		const int n = d.AddFoe(kind, at, facing, 7);
		Fighter& f = *d.Find(n);
		f.aware = false; f.home = at; f.beat = {at}; f.faces = facing;
		return n;
	}
	Fighter& G() { return *d.Find(id); }
	/** Seconds until he knows, or -1. */
	float Until(float most) { for (float t = 0.f; t < most; t += 1.f / 60.f) { Tick(); if (G().aware) { return t; } } return -1.f; }
};
}

int main()
{
	gJson = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	{
		Yard near({400.f, 0.f, 0.f}); near.in.crouched = false; near.in.seen = 1.f;
		Yard far({1300.f, 0.f, 0.f}); far.in.crouched = false; far.in.seen = 1.f;
		const float a = near.Until(10.f), b = far.Until(10.f);
		CHECKM(a > 0.05f && a < 0.8f, "%s", "a guard who looks at her from four meters knows at once");
		CHECKM(b > a * 1.8f, "%s", "at the edge of his sight it takes much longer");
	}
	{
		Yard y({-500.f, 0.f, 0.f}); y.in.crouched = false; y.in.seen = 1.f;
		CHECKM(y.Until(4.f) < 0.f, "%s", "nobody sees behind himself");
		Yard c({1100.f, 0.f, 0.f});
		CHECKM(c.Until(4.f) < 0.f, "%s", "crouching in poor light shortens his sight");
		Yard w({600.f, 0.f, 0.f}); w.in.seen = 1.f; w.world.walls.push_back({{300.f, 0.f, 0.f}, 90.f});
		CHECKM(w.Until(4.f) < 0.f, "%s", "nobody sees through a wall");
	}
	{
		Yard y({-140.f, 0.f, 0.f});
		CHECKM(y.d.SlayTarget(true, false, false, false).way == Way::Behind, "%s", "a takedown is offered behind an unaware guard");
		y.in.slay = true; y.Tick(); y.in.slay = false; y.Run(1.4f);
		CHECKM(!y.G().Alive() && !y.G().asleep, "%s", "one takedown is enough for an ordinary guard");
		CHECKM(y.d.hero.act == Act::Free, "%s", "and she is free again afterwards");
		y.Run(9.f);
		CHECKM(y.d.Find(y.id) != nullptr, "%s", "the body stays where it fell");
	}
	{
		Yard y({-140.f, 0.f, 0.f});
		y.in.slay = y.in.knock = true; y.Tick(); y.in.slay = false; y.Run(2.f);
		CHECKM(!y.G().Alive() && y.G().asleep, "%s", "holding the button only puts him to sleep");
	}
	{
		Yard y({140.f, 0.f, 0.f});
		CHECKM(y.d.SlayTarget(true, false, false, false).way == Way::None, "%s", "no takedown from the front in the open");
		CHECKM(y.d.SlayTarget(true, true, false, false).way == Way::Hidden, "%s", "but there is one out of the reeds");
		y.d.Rouse(y.G());
		CHECKM(y.d.SlayTarget(true, true, false, false).way == Way::None, "%s", "and none on a guard who knows");
	}
	{
		Yard y({-140.f, 0.f, 0.f});
		y.in.slay = true; y.Tick(); y.in.slay = false; y.Run(0.06f);
		y.in.dodge = true; y.Run(0.5f);
		CHECKM(y.G().Alive(), "%s", "a takedown can be called off early");
	}
	{
		Yard y({-140.f, 0.f, 0.f}, Foe::Bulwark);
		y.in.slay = true; y.Tick(); y.in.slay = false; y.Run(1.2f);
		CHECKM(y.G().Alive() && y.G().hp < y.G().maxHp * 0.6f && y.G().aware, "%s", "an elite survives, badly hurt and wide awake");
	}
	{
		Yard y({-3000.f, 0.f, 0.f}); y.in.seen = 0.f;
		y.d.Toss({-600.f, 500.f, 150.f}, {250.f, 0.f, 250.f});
		y.Run(2.f);
		CHECKM(y.G().mind == Mind::Curious && !y.G().aware, "%s", "a stone makes him look, not shout");
		const Vec3 at = y.G().lead;
		y.Run(6.f);
		CHECKM(Dist2D(at, {-385.f, 500.f, 0.f}) < 120.f && Dist2D(y.G().pos, at) < 260.f && Len2D(y.G().pos) > 250.f, "%s (%.0f %.0f, heard %.0f %.0f)", "he walks to where it fell", y.G().pos.x, y.G().pos.y, at.x, at.y);
		y.Run(26.f);
		CHECKM(y.G().mind == Mind::Calm && Dist2D(y.G().pos, {}) < 120.f, "%s", "and goes back to his post");
	}
	{
		Yard y({-140.f, 0.f, 0.f}); y.in.seen = 0.f;
		const int mate = y.Add(Foe::Watchman, {-900.f, 0.f, 0.f}, 0.f);
		y.in.slay = true; y.Tick(); y.in.slay = false;
		y.Run(1.2f);
		y.d.hero.pos = {-6000.f, 0.f, 0.f};
		y.Run(3.f);
		CHECKM(y.G().found, "%s", "a friend who looks that way finds the body");
		CHECKM(!y.d.Find(mate)->aware, "%s", "without knowing who did it");
	}
	{
		Yard y({500.f, 0.f, 0.f}); y.in.crouched = false; y.in.seen = 1.f;
		const int mate = y.Add(Foe::Watchman, {-500.f, 0.f, 0.f}, 180.f), away = y.Add(Foe::Watchman, {-5000.f, 0.f, 0.f}, 180.f);
		y.Until(5.f);
		CHECKM(y.d.Find(mate)->aware && !y.d.Find(away)->aware, "%s", "a shout reaches those near him and nobody else");
		y.d.hero.pos = {9000.f, 0.f, 0.f}; y.in.seen = 0.f; y.in.crouched = true;
		y.Run(9.f);
		CHECKM(!y.G().aware && y.G().mind == Mind::Search, "%s", "out of sight long enough, they search");
		y.Run(60.f);
		CHECKM(!y.G().aware && y.G().mind == Mind::Calm, "%s", "and in the end give up");
	}
	return Done("stealth");
}
