// parts: lay names_a names_b orchard
// The Orchard of Names and the Mirror Coast, played from a clean slot with the keys a player has: every quest to its end, every choice both ways, left in the middle and taken up again.
#include "chapter.h"
#include "ab/Cast.h"
#include "ab/Marks.h"
#include <cstring>
using namespace ab;

namespace
{
/** Where people stand and where things lie: on the ground, dry, with room for somebody in front of them. */
void Lay()
{
	Rig r;
	int seen = 0;
	const auto Check = [&](const std::string& who, const Vec3& p, float high)
	{
		const float z = r.world.Ground(p + Vec3(0.f, 0.f, 90.f), 400.f);
		CHECKM(z > -1e8f && std::fabs(z - p.z) < 90.f, "%s hangs in the air at (%.1f, %.1f, %.2f), the ground is at %.2f", who.c_str(), static_cast<double>(p.x / kM), static_cast<double>(p.y / kM), static_cast<double>(p.z / kM), static_cast<double>(z / kM));
		CHECKM(high < 1.f || r.world.Free({p.x, p.y, z + 14.f}, 30.f, high), "%s stands inside something at (%.1f, %.1f)", who.c_str(), static_cast<double>(p.x / kM), static_cast<double>(p.y / kM));
		bool room = false;
		for (int i = 0; i < 16 && !room; ++i) { const Vec3 q = p + YawDir(22.5f * static_cast<float>(i)) * 110.f; const float g = r.world.Ground(q + Vec3(0.f, 0.f, 90.f), 400.f); room = std::fabs(g - p.z) < 110.f && r.world.Free({q.x, q.y, g + 14.f}, 32.f, 164.f); }
		CHECKM(room, "nobody can stand before %s at (%.1f, %.1f)", who.c_str(), static_cast<double>(p.x / kM), static_cast<double>(p.y / kM));
		++seen;
	};
	bool ours = false;
	for (const Thing& t : r.world.things)
	{
		ours = ours || t.id == "source-wood";
		if (!ours || (t.region != Region::OrchardOfNames && t.region != Region::MirrorCoast)) { continue; }
		if (t.id.rfind("freed-", 0) == 0 || t.id.rfind("hidden-", 0) == 0) { continue; }
		Check(t.id, t.pos, t.kind == ThingKind::Resident ? 164.f : 0.f);
	}
	for (const FolkPlace& p : r.g.quests.folk.places) { const Thing* t = r.world.FindThing(p.who); if (t && (t->region == Region::OrchardOfNames || t->region == Region::MirrorCoast)) { Check(p.who + " while " + p.when, p.pos, 164.f); } }
	std::printf("  %d places looked at\n", seen);
	int soil = 0;
	for (const WorkMark& m : r.world.marks) { soil += m.kind == MarkKind::Root && m.field.empty() ? 1 : 0; }
	CHECKM(soil >= 3, "%d roots wait for soil", soil);
}

/** Goes up to whoever is left of an encounter and strikes. They fall at one blow; how they fight is measured elsewhere. */
bool Fell(Chapter& c, const char* encounter, const std::function<bool()>& over, float seconds = 90.f)
{
	Game& g = c.g; const Encounter* e = nullptr;
	for (const Encounter& x : c.world.encounters) { if (x.id == encounter) { e = &x; } }
	if (!e) { return false; }
	c.Near(e->pos, e->radius + 200.f);
	for (float t = 0.f; t < seconds && !over(); t += 1.f / 60.f)
	{
		c.Weaken();
		const Fighter* him = nullptr; float near = 1e9f;
		for (const Fighter& f : g.duel.foes) { if (f.Alive() && f.kind != Foe::Dummy && Dist2D(f.pos, g.stride.pos) < near) { him = &f; near = Dist2D(f.pos, g.stride.pos); } }
		Pad p; const Vec3 to = him ? him->pos : e->pos;
		if (near > 170.f || !him) { p.move = Norm(Flat(to - g.stride.pos)) * (Dist2D(to, g.stride.pos) > 120.f ? 1.f : 0.f); } else { p.move = Norm(Flat(to - g.stride.pos)) * 0.3f; p.light = static_cast<int>(t * 60.f) % 22 == 0; }
		c.Tick(p);
	}
	return over();
}

/** The deed of the Orchard, to one of its two ends. */
void Names(int side)
{
	Chapter c; Game& g = c.g; const char* const q = "four-hundred-lines";
	const Layer sick = LayerOf(Region::OrchardOfNames, 0), well = LayerOf(Region::OrchardOfNames, 4), took = LayerOf(Region::OrchardOfNames, side == 0 ? 5 : 6), other = LayerOf(Region::OrchardOfNames, side == 0 ? 6 : 5);
	c.sides["last-line"] = side;
	c.Fresh(OnLand(1290.f, 3590.f));
	CHECK(c.On(sick) && !c.On(well) && !c.On(LayerOf(Region::OrchardOfNames, 5)) && !c.On(LayerOf(Region::OrchardOfNames, 6)) && c.Shown("wax-1") && !c.Shown("well-woman") && !c.Shown("bas-kuiper"));
	CHECK(!c.Touch("source-wood", Verb::Wake)); CHECKM(g.prompt.verb == Verb::Asleep, "at the well the prompt is '%s'", g.prompt.text.c_str());
	CHECK(c.Play(q, "tablets"));
	// One of them, a reload, a fall from the roots, and the other four.
	CHECK(c.Touch("tablet-loos", Verb::Use)); c.Run(0.3f); CHECK(c.Got(q) == 1 && c.Reload() && c.Got(q) == 1 && !c.Shown("tablet-loos") && c.Shown("tablet-ferrer"));
	CHECK(c.Crash() && c.Got(q) == 1 && c.At(q) == "tablets");
	CHECK(c.Play(q, "wax") && !c.Shown("wax-1"));
	// He runs away from them once, and dies once. They wait.
	const Encounter* e = nullptr; for (const Encounter& x : c.world.encounters) { e = x.id == "orchard-register" ? &x : e; }
	CHECK(e != nullptr); if (!e) { return; }
	c.Near(e->pos, 900.f); c.Run(1.f); CHECKM(c.Out("orchard-register") == 4, "%d of them are out", c.Out("orchard-register"));
	CHECK(c.Crash() && c.At(q) == "wax");
	CHECK(Fell(c, "orchard-register", [&] { return c.At(q) != "wax"; })); c.Run(0.5f);
	CHECK(c.At(q) == "graft" && c.Shown("well-woman") && c.Out("orchard-register") == 0);
	// The tablet in his hands, dropped, saved, and fetched again. Then he says no the first time he is asked.
	CHECK(c.Touch("tablet-graft", Verb::Lift)); c.Run(0.3f); CHECK(g.quests.hands == "tablet-graft");
	CHECK(c.Reload()); CHECK(c.At(q) == "graft" && g.quests.Chosen("last-line").empty());
	if (g.quests.hands != "tablet-graft") { CHECK(c.Touch("tablet-graft", Verb::Lift)); c.Run(0.3f); }
	c.Near(g.ThingPos(static_cast<size_t>(c.world.ThingIndex(side == 0 ? "well-woman" : "row-weaver"))), 160.f); if (g.prompt.verb != Verb::Decide) { c.Go(g.ThingPos(static_cast<size_t>(c.world.ThingIndex(side == 0 ? "well-woman" : "row-weaver"))), 4.f, [&] { return g.prompt.verb == Verb::Decide; }, 0.5f); }
	CHECK(c.Press(Verb::Decide)); g.Answer(false); c.Run(0.3f); CHECK(g.quests.Chosen("last-line").empty() && c.At(q) == "graft");
	CHECK(c.Play(q, "aloud") && g.quests.Chosen("last-line") == (side == 0 ? "found" : "stayed") && c.On(took) && !c.On(other));
	CHECK(c.Play(q, "lynx")); CHECK(g.prog.hour > 17.f && g.prog.hour < 20.5f);
	// The lynx comes to whoever stands still.
	{
		const QuestDef* d = g.quests.Def(q); c.Near(d->stands, 1000.f); g.duel.ClearFoes(-1);
		for (int i = 0; i < 60 * 60 && g.prompt.verb != Verb::Greet; ++i) { c.Tick(); }
		CHECK(c.Press(Verb::Greet)); c.Run(0.5f);
		CHECKM(g.quests.Done(q) && g.prog.Has(Mount::Veil), "the lynx does not come, it is %.0f cm away", static_cast<double>(Dist2D(g.guest.pos, g.stride.pos)));
	}
	CHECK(c.Reload() && c.On(well) && !c.On(sick) && c.On(took) && g.quests.Quiet("orchard-wax-men"));
	// What is left of it: the well gives its element, somebody stands somewhere else under another name, and at least three people talk about it.
	CHECK(c.Touch("source-wood", Verb::Wake)); c.Run(0.5f); CHECK(g.prog.Has(Element::Wood));
	const Thing& a = *c.world.FindThing("well-woman"); const Thing& b = *c.world.FindThing("row-weaver");
	CHECKM(g.quests.Name(a) == (side == 0 ? "Ilka Marren" : "Linde, new to the book") && g.quests.Name(b) == (side == 0 ? "Ruth, at the well" : "Ilka Marren, weaver"), "they are called %s and %s", g.quests.Name(a).c_str(), g.quests.Name(b).c_str());
	g.prog.hour = 11.f; std::set<std::string> said;
	for (const char* who : {"well-woman", "row-weaver", "register-keeper", "bas-kuiper", "orchard-folk-00"}) { const std::string s = c.Says(who); CHECKM(s.size() > 20, "%s says '%s'", who, s.c_str()); said.insert(s); std::printf("  %s: %s\n", who, s.c_str()); }
	CHECK(said.size() == 5);
	g.prog.hour = 18.4f; c.Run(0.2f); CHECK(c.Says("register-keeper").find("Line one") == 0);
}

/** The two small ones of the Orchard. */
void Grove()
{
	{
		Chapter c; Game& g = c.g; c.Fresh(OnLand(1290.f, 3600.f));
		CHECK(c.Play("last-fan", "leaves")); CHECK(c.Touch("leaf-red", Verb::Use)); c.Run(0.3f); CHECK(c.Got("last-fan") == 1 && c.Crash() && c.Got("last-fan") == 1);
		CHECK(c.Play("last-fan", "ribs"));
		// He lays them as anybody would, from the bud on, and it does not close. The old man still knows why.
		CHECK(c.Touch("rib-bud", Verb::Use)); c.Run(0.3f); CHECK(c.Told("Her year did not begin") && c.Got("last-fan") == 0);
		CHECK(c.Says("fan-maker").find("October") != std::string::npos);
		CHECK(c.Touch("rib-red", Verb::Use)); c.Run(0.3f); CHECK(c.Got("last-fan") == 1 && c.Reload() && c.Got("last-fan") == 1);
		CHECK(c.Touch("rib-green", Verb::Use)); c.Run(0.3f); CHECK(c.Got("last-fan") == 0);
		CHECK(c.Play("last-fan", "wind")); CHECK(c.Crash() && c.At("last-fan") == "wind");
		CHECK(c.Play("last-fan")); CHECK(g.prog.Owns(Weapon::MemoryLeaf) && c.On(LayerOf(Region::OrchardOfNames, 7)) && c.Reload());
		CHECK(c.Says("fan-maker").find("Have we met") == std::string::npos);
	}
	{
		Chapter c; Game& g = c.g; c.Fresh(OnLand(1436.f, 3204.f));
		CHECK(c.Play("what-deer-eat", "drive") && !c.Shown("pen-deer-1")); c.Run(4.f); CHECKM(c.Crash() && c.At("what-deer-eat") == "drive", "after a crash it is at %s", c.At("what-deer-eat").c_str());
		CHECK(c.Play("what-deer-eat", "strings") && c.Shown("pen-deer-1") && c.Shown("pen-deer-3"));
		CHECK(c.Play("what-deer-eat")); CHECK(g.quests.Done("what-deer-eat") && c.Reload());
		std::printf("  Joost: %s\n  a deer: %s\n", c.Says("sapling-boy").c_str(), c.Says("pen-deer-2").c_str());
	}
}
} // namespace

int main(int argc, char** argv)
{
	const std::string part = argc > 1 ? argv[1] : "";
	const auto Now = [&](const char* name) { return part.empty() || part == name; };
	if (Now("lay")) { Lay(); }
	if (Now("names_a")) { Names(0); }
	if (Now("names_b")) { Names(1); }
	if (Now("orchard")) { Grove(); }
	return Done("north");
}
