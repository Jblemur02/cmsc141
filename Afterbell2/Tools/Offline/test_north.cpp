// parts: lay names_a names_b orchard crews_a crews_b coast arms_orchard arms_mirror
// The Orchard of Names and the Mirror Coast, played from a clean slot with the keys a player has: every quest to its end, every choice both ways, left in the middle and taken up again.
#include "chapter.h"
#include "ab/Cast.h"
#include "ab/Marks.h"
#include "ab/Sources.h"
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
/** How often a piece is drawn from where he stands, and how far it has turned. */
int Seen(Chapter& c, Piece p, float* yaw = nullptr) { static Cast cast; int n = 0; cast.Tick(1.f / 60.f, c.g); for (const Model& m : cast.models) { if (!m.gear && m.mesh == static_cast<int>(p)) { ++n; if (yaw) { *yaw = m.rot.yaw; } } } return n; }

/** Hands full, along a line, on foot. True when it is still whole at the end of it. */
bool Bear(Chapter& c, const std::string& what, const std::vector<Vec3>& way)
{
	for (const Vec3& p : way)
	{
		if (!c.Go(p, 40.f, [&] { return Dist2D(c.g.stride.pos, p) < 90.f && std::fabs(c.g.stride.pos.z - p.z) < 260.f; }, 0.8f)) { std::printf("  stuck at (%.1f, %.1f, %.2f) on the way to (%.1f, %.1f, %.2f), in his hands: '%s'\n", static_cast<double>(c.g.stride.pos.x / kM), static_cast<double>(c.g.stride.pos.y / kM), static_cast<double>(c.g.stride.pos.z / kM), static_cast<double>(p.x / kM), static_cast<double>(p.y / kM), static_cast<double>(p.z / kM), c.g.quests.hands.c_str()); return false; }
		if (c.g.quests.hands != what) { std::printf("  lost it before (%.1f, %.1f)\n", static_cast<double>(p.x / kM), static_cast<double>(p.y / kM)); return false; }
	}
	return true;
}

/** The deed of the Mirror Coast, to one of its two ends. */
void Crews(int side)
{
	Chapter c; Game& g = c.g; const char* const q = "two-crews"; const Region land = Region::MirrorCoast;
	c.sides["one-lamp"] = side;
	c.Fresh(OnLand(1580.f, 4712.f));
	CHECK(c.On(LayerOf(land, 0)) && !c.On(LayerOf(land, 4)) && Seen(c, Piece::LensHead) == 0 && Seen(c, Piece::LightSweep) == 0 && !c.Shown("small-cook"));
	c.Near(c.world.FindThing("source-light")->pos, 130.f); c.Run(0.3f); CHECKM(g.prompt.verb == Verb::Asleep, "at the lamp the prompt is '%s'", g.prompt.text.c_str());
	CHECK(c.Play(q, "stones"));
	// Too late once, away in the middle once, and then along the cliff in earnest: every step of it, with the water coming.
	const Vec3 her = c.world.FindThing("skipper-jorunn")->pos;
	CHECK(c.Touch("mate-tobin", Verb::Talk)); c.Run(0.2f); CHECK(g.quests.timed == q);
	for (int i = 0; i < 60 * 125 && g.quests.timed == q; ++i) { c.Tick(); }
	CHECK(g.quests.timed.empty() && c.Told("under water again") && c.At(q) == "stones");
	CHECK(c.Reload() && c.At(q) == "stones" && g.quests.timed.empty());
	if (g.tideHigh) { for (int i = 0; i < 60 * 70 && g.tideHigh; ++i) { c.Tick(); } }
	CHECK(c.Touch("mate-tobin", Verb::Talk)); c.Run(0.2f);
	if (side == 0)
	{
		std::vector<Vec3> line; for (const Route& r : c.world.routes) { if (std::string(r.id) == "trial-cliffs") { line = r.way; } }
		std::vector<Vec3> way = {line[0]};
		for (const Placement& p : c.world.items) { if (p.piece == Piece::CliffWalk && p.pos.y > 512000.f) { way.push_back(p.pos); } }
		for (const Placement& p : c.world.items) { if (p.piece == Piece::Quay && p.region == land && Dist2D(p.pos, way.back()) < 1100.f) { way.push_back(p.pos - YawDir(p.yaw) * (50.f * p.scale.x)); } }
		bool ok = true; size_t at = 0;
		// On the straights he runs.
		for (; at < way.size() && ok; ++at)
		{
			float still = 0.f, spent = 0.f; Vec3 mark = g.stride.pos; ok = false;
			while (!ok && spent < 14.f)
			{
				const Vec3 off = Flat(way[at] - g.stride.pos); Pad j; j.move = Norm(off); j.sprint = Len(off) > 350.f; still += 1.f / 60.f; spent += 1.f / 60.f;
				if (still > 0.7f) { if (Dist(mark, g.stride.pos) < 40.f) { j.jump = j.jumpHeld = true; } mark = g.stride.pos; still = 0.f; }
				c.Tick(j); ok = Dist2D(g.stride.pos, way[at]) < (at + 1 < way.size() ? 130.f : 320.f);
			}
		}
		std::printf("  %zu of %zu marks along the cliff, %.0f s of %.0f\n", at, way.size(), static_cast<double>(g.quests.clock), static_cast<double>(g.quests.limit));
		CHECKM(ok && g.quests.timed == q, "the way along the cliff ends at (%.1f, %.1f, %.2f)", static_cast<double>(g.stride.pos.x / kM), static_cast<double>(g.stride.pos.y / kM), static_cast<double>(g.stride.pos.z / kM));
	}
	c.Near(her, 300.f); CHECK(c.Touch("skipper-jorunn", Verb::Talk)); c.Run(0.4f);
	CHECK(c.At(q) == "lens" && c.Reload() && c.At(q) == "lens");
	CHECK(Dist2D(g.ThingPos(static_cast<size_t>(c.world.ThingIndex("skipper-jorunn"))), OnLand(1590.f, 4706.f)) < 900.f);
	// Dropped: broken, and it lies where it lay. Then up the stair with it, on foot and with care.
	const Vec3 frame = c.world.FindThing("lens-frame")->pos, foot = OnLand(1604.f, 4699.4f);
	CHECK(c.Touch("lens-foot", Verb::Lift)); c.Run(0.4f); CHECK(g.quests.hands == "lens-foot");
	const std::vector<Vec3> stair = {OnLand(1592.f, 4698.f), foot, frame + Vec3(0.f, -330.f, -60.f)};
	// Off the gallery with it, eight metres down onto the grass.
	CHECK(Bear(c, "lens-foot", stair)); { Pad p; p.move = {-1.f, 0.f, 0.f}; for (int i = 0; i < 150; ++i) { c.Tick(p); } }
	CHECK(g.quests.hands.empty() && c.Told("splinters") && c.Got(q) == 0 && Dist2D(c.world.FindThing("lens-foot")->pos, OnLand(1584.f, 4704.4f)) < 60.f);
	CHECK(c.Touch("lens-foot", Verb::Lift)); c.Run(0.4f);
	CHECK(Bear(c, "lens-foot", {OnLand(1592.f, 4698.f), foot, frame + Vec3(0.f, -330.f, -60.f), frame + Vec3(0.f, -120.f, 0.f)})); CHECK(c.Press(Verb::Place)); c.Run(0.3f); CHECK(c.Got(q) == 1 && c.Crash() && c.Got(q) == 1);
	// The one below the edge of the cliff: down the wreckers' stair with empty hands and up again with full ones.
	{
		std::vector<Vec3> way; Vec3 stair, slab;
		for (const Placement& p : c.world.items) { if (p.pos.x < 165000.f || p.pos.y > 476000.f || p.pos.y < 470000.f) { continue; } if (p.piece == Piece::CliffWalk) { way.push_back(p.pos); } if (p.piece == Piece::Stairs) { stair = p.pos; } if (p.piece == Piece::Slab && p.pos.z > 10000.f && p.pos.x > slab.x) { slab = p.pos; } }
		CHECK(way.size() == 4 && stair.x > 0.f && slab.x > 0.f);
		std::vector<Vec3> down = {OnLand(1658.f, 4712.f), slab, stair + Vec3(0.f, 0.f, 200.f)}; down.insert(down.end(), way.begin(), way.end());
		c.Teleport(OnLand(1650.f, 4712.f)); c.Run(0.3f); bool ok = true; for (const Vec3& p : down) { ok = ok && c.Go(p, 20.f, [&] { return Dist2D(g.stride.pos, p) < 90.f; }, 0.7f); }
		CHECKM(ok && g.stride.pos.z < 9800.f && g.stride.pos.z > 9600.f, "the gallery ends for him at (%.1f, %.1f, %.2f)", static_cast<double>(g.stride.pos.x / kM), static_cast<double>(g.stride.pos.y / kM), static_cast<double>(g.stride.pos.z / kM));
		CHECK(c.Go(c.world.FindThing("lens-belt")->pos, 20.f, [&] { return g.prompt.verb == Verb::Lift; }, 0.6f) && c.Press(Verb::Lift)); c.Run(0.4f); CHECK(g.quests.hands == "lens-belt");
		std::vector<Vec3> up(down.rbegin(), down.rend()); up.push_back(OnLand(1625.f, 4703.f)); up.push_back(foot); up.push_back(frame + Vec3(0.f, -330.f, -60.f)); up.push_back(frame + Vec3(0.f, -120.f, 0.f));
		CHECK(Bear(c, "lens-belt", up)); CHECK(c.Press(Verb::Place)); c.Run(0.3f); CHECK(c.Got(q) == 2);
	}
	CHECK(c.Touch("lens-cap", Verb::Lift)); c.Run(0.4f);
	CHECK(Bear(c, "lens-cap", {OnLand(1595.5f, 4728.f), OnLand(1595.f, 4712.f), OnLand(1594.f, 4700.f), foot, frame + Vec3(0.f, -330.f, -60.f), frame + Vec3(0.f, -120.f, 0.f)})); CHECK(c.Press(Verb::Place)); c.Run(0.5f);
	CHECK(c.At(q) == "wreckers" && Seen(c, Piece::LensHead) == 1);
	c.Run(1.f); CHECK(c.Crash() && c.At(q) == "wreckers");
	CHECK(Fell(c, "mirror-tower", [&] { return c.At(q) != "wreckers"; })); c.Run(8.f);
	CHECK(c.Play(q, "oil") && g.quests.Holds("night"));
	CHECK(c.Touch("last-oil", Verb::Lift)); c.Run(0.4f);
	CHECK(Bear(c, "last-oil", {OnLand(1595.f, 4712.f), foot, frame + Vec3(0.f, -330.f, -60.f)}));
	const char* const which = side == 0 ? "lamp-harbor" : "lamp-sea"; const Vec3 burner = c.world.FindThing(which)->pos;
	CHECK(c.Go(burner, 10.f, [&] { return g.prompt.verb == Verb::Decide && g.prompt.thing == c.world.ThingIndex(which); }, 0.5f) && c.Press(Verb::Decide)); g.Answer(false); c.Run(0.3f); CHECK(c.At(q) == "oil" && g.quests.Chosen("one-lamp").empty());
	CHECK(c.Reload() && c.At(q) == "oil");
	CHECK(c.Play(q) && g.quests.Chosen("one-lamp") == (side == 0 ? "harbor" : "sea"));
	CHECK(c.On(LayerOf(land, 4)) && !c.On(LayerOf(land, 0)) && c.On(LayerOf(land, side == 0 ? 5 : 6)) && !c.On(LayerOf(land, side == 0 ? 6 : 5)) && g.quests.Quiet("mirror-wreckers") && c.Reload());
	// The light goes round at night and stands dark by day, and it is seen from three regions.
	{
		g.prog.hour = 23.f; c.Run(0.2f); float a = 0.f, b = 0.f; const int now = Seen(c, Piece::LightSweep, &a); for (int i = 0; i < 60; ++i) { c.Tick(); Seen(c, Piece::LightSweep, &b); }
		CHECKM(now == 1 && std::fabs(Wrap180(b - a) - 9.f) < 1.f, "%d lights, turned by %.1f degrees in a second", now, static_cast<double>(Wrap180(b - a)));
		for (const Region r : {Region::OrchardOfNames, Region::StillwaterReach, Region::MirrorCoast})
		{
			Vec3 at; float near = 1e9f;
			for (float x = 200.f; x < 1800.f; x += 20.f) { for (float y = 3300.f; y < 5600.f; y += 20.f) { const Vec3 p = OnLand(x, y); if (World::RegionAt(p) != r || World::WaterAt(p.x, p.y) > p.z - 10.f) { continue; } const float far_ = std::fabs(Dist2D(p, frame) - 100000.f); if (far_ < near) { near = far_; at = p; } } }
			c.Teleport(at); c.Run(0.2f);
			CHECKM(Seen(c, Piece::LightSweep) == 1, "from %s, %.0f m away, there is no light", RegionWord(r), static_cast<double>(Dist2D(at, frame) / kM)); std::printf("  from %s it is %.0f m\n", RegionWord(r), static_cast<double>(Dist2D(at, frame) / kM));
		}
		c.Teleport(OnLand(1580.f, 4712.f)); g.prog.hour = 12.f; c.Run(0.2f); CHECK(Seen(c, Piece::LightSweep) == 0 && Seen(c, Piece::LensHead) == 1);
	}
	CHECK(c.Touch("source-light", Verb::Wake)); c.Run(0.5f); CHECK(g.prog.Has(Element::Light));
	std::set<std::string> said;
	for (const char* who : {"tower-keeper", "skipper-jorunn", "skipper-bertil", "ships-boy", "small-cook", "mirror-folk-00"}) { const std::string s = c.Says(who); CHECKM(s.size() > 20, "%s says '%s'", who, s.c_str()); said.insert(s); std::printf("  %s: %s\n", who, s.c_str()); }
	CHECK(said.size() == 6);
}

/** The two small ones of the coast. */
void Coast()
{
	{
		Chapter c; Game& g = c.g; c.Fresh(OnLand(1620.f, 5120.f));
		CHECK(c.Play("key-without-door", "mirrors"));
		// Towards the light from the sun, as one would think, and it runs away. Then as the old man did it.
		CHECK(c.Touch("crank-west", Verb::Use)); c.Run(0.3f); CHECK(c.Got("key-without-door") == 0 && c.Told("runs off over the grass"));
		CHECK(c.Says("sail-mender").find("began at the light") != std::string::npos);
		CHECK(c.Touch("crank-door", Verb::Use)); c.Run(0.3f); CHECK(c.Got("key-without-door") == 1 && c.Crash() && c.Got("key-without-door") == 1);
		CHECK(c.Play("key-without-door")); CHECK(g.prog.Owns(Weapon::LighthouseKey) && c.On(LayerOf(Region::MirrorCoast, 7)) && c.Reload());
		std::printf("  Sidonie: %s\n", c.Says("sail-mender").c_str());
	}
	{
		Chapter c; Game& g = c.g; c.Fresh(OnLand(1296.f, 4846.f));
		CHECK(c.Play("close-shave", "trail")); CHECK(c.Touch("shave-1", Verb::Use)); c.Run(0.4f); CHECK(c.Got("close-shave") == 1 && c.Reload() && c.Shown("shave-2") && !c.Shown("shave-3"));
		CHECK(c.Touch("shave-2", Verb::Use)); c.Run(0.4f); CHECK(c.Touch("shave-3", Verb::Use)); c.Run(0.4f);
		CHECK(Fell(c, "mirror-barber", [&] { return c.At("close-shave") != "trail"; })); c.Run(0.5f);
		// Across the wood and through the gate with a sheet of glass. The first one does not survive a fall.
		CHECK(c.Touch("barber-mirror", Verb::Lift)); c.Run(0.4f); c.Teleport(g.stride.pos + Vec3(0.f, 0.f, 1500.f)); c.Run(2.5f); CHECK(g.quests.hands.empty() && c.Got("close-shave") <= 0 && c.Told("sprung from edge to edge"));
		CHECK(c.Crash() && c.At("close-shave") == "glass");
		CHECK(c.Play("close-shave")); CHECK(g.quests.Done("close-shave") && !g.quests.Stock("barber").empty() && c.Reload());
		std::printf("  Barnabas: %s\n", c.Says("barber").c_str());
	}
}
/** The other five weapons of a region: hunted, made to order, dug out, shot for and won. Each is begun, left in the middle, taken up again and paid once. */
void Arms(Region land)
{
	struct Way { const char* quest; Weapon prize; const char* first; };
	const bool north = land == Region::OrchardOfNames;
	const Way ways[5] = {north ? Way{"hooked-moon", Weapon::PrunersMoon, "hooked-moon-sign-1"} : Way{"foam-foot", Weapon::FoamRunner, "foam-foot-sign-1"},
		north ? Way{"honeycomb", Weapon::Honeycomb, "honeycomb-want-1"} : Way{"silver-thread", Weapon::SilverThread, "silver-thread-want-1"},
		north ? Way{"seed-vault", Weapon::SeedVault, "seed-vault-sign-1"} : Way{"moon-pool", Weapon::MoonPool, "moon-pool-sign-1"},
		north ? Way{"mourner", Weapon::Mourner, ""} : Way{"gulls-luck", Weapon::GullsLuck, ""}, north ? Way{"last-basket", Weapon::BloodPlum, ""} : Way{"far-shore", Weapon::FarShore, ""}};
	static Chapter c; Game& g = c.g;
	{ const std::vector<std::string> bad = SourceFaults(g.quests, c.world); int n = 0; for (const std::string& f : bad) { for (const Way& w : ways) { if (f.rfind(w.quest, 0) == 0) { std::printf("  %s\n", f.c_str()); ++n; } } } CHECK(n == 0); }
	for (const Way& w : ways)
	{
		c.Fresh(World::Centre(land)); const float from = c.time;
		// The smiths work where nobody shouts at them any more.
		for (size_t i = 0; i < c.world.outposts.size(); ++i) { const Outpost& o = c.world.outposts[i]; if (o.region == land) { g.prog.freed.insert(o.id); g.roads.Free(static_cast<int>(i), g.prog.freed, g.prog.hunted, g.prog.rescued); } }
		c.Run(0.2f);
		const QuestDef* d = g.quests.Def(w.quest); CHECKM(d != nullptr, "%s", w.quest); if (!d) { continue; }
		if (*w.first)
		{
			if (!d->giver.empty() && d->giver.find("-board") != std::string::npos) { CHECK(c.Touch(d->giver, Verb::Use)); c.Run(0.3f); } else if (!d->giver.empty()) { for (int k = 0; k < 6 && !g.quests.Active(w.quest); ++k) { CHECK(c.Touch(d->giver, Verb::Talk)); c.Run(0.2f); } }
			CHECKM(c.Touch(w.first, Verb::Use), "%s cannot be reached", w.first); c.Run(0.3f);
			CHECKM(g.quests.Active(w.quest) && c.Got(w.quest) == 1 && c.Marked(w.quest) && c.Crash() && c.Got(w.quest) == 1, "%s is lost in the middle", w.quest);
		}
		CHECKM(c.Play(w.quest) && g.prog.Owns(w.prize), "%s: %s is not his", w.quest, GetWeapon(w.prize).name);
		CHECKM(c.Reload() && g.quests.Done(w.quest) && g.prog.Owns(w.prize), "%s is lost with the save", w.quest);
		std::printf("  %-14s %-15s %.0f s\n", w.quest, GetWeapon(w.prize).name, static_cast<double>(c.time - from));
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
	if (Now("crews_a")) { Crews(0); }
	if (Now("crews_b")) { Crews(1); }
	if (Now("coast")) { Coast(); }
	if (Now("arms_orchard")) { Arms(Region::OrchardOfNames); }
	if (Now("arms_mirror")) { Arms(Region::MirrorCoast); }
	return Done("north");
}
