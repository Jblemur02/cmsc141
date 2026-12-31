// The quests of the Reed Delta and the Ochre Expanse, played with the player's keys: every step, both sides of each decision, a death and a reload in the middle, and what is there afterwards.
// parts: market terraces sandals paces widow elder cart roadend basket hunts smiths boxes marks trials
#include "ab/Cast.h"
#include "chapter.h"
#include <cstring>
#include <functional>
#include <set>
using namespace ab;

namespace
{
struct South : Chapter
{
	/** Asks somebody for his errand, one press for each thing he has to say. */
	bool Ask(const char* who, const char* quest, int least = 3)
	{
		CHECKM(Shown(who), "%s is not there", who);
		int lines = 0; for (; lines < 6 && !g.quests.State(quest); ++lines) { if (!Touch(who, Verb::Talk)) { return false; } Run(0.2f); }
		CHECKM(lines >= least && g.quests.Active(quest), "%s gives %s after %d lines", who, quest, lines);
		g.prog.tracked = quest;
		return g.quests.Active(quest);
	}
	/** From the raft to a place beside the water, with a run and a jump when it goes by. */
	bool Leap(const Vec3& to, float seconds)
	{
		for (float t = 0.f; t < seconds; t += 1.f / 60.f)
		{
			const int on = g.Aboard(); Pad p; const Vec3 off = Flat(to - g.stride.pos);
			if (on < 0) { if (g.stride.gait != Gait::Swim && g.stride.grounded && Len(off) < 400.f) { return true; } p.move = Norm(off); p.jumpHeld = !g.stride.grounded; p.jump = g.stride.gait == Gait::Swim && Len(off) < 250.f; Tick(p); continue; }
			const Game::Car& car = g.cars[static_cast<size_t>(on)]; const Vec3 way = Norm(Flat(car.vel), {1.f, 0.f, 0.f});
			const float ahead = Dot(off, way);
			if (ahead < 120.f && ahead > -200.f) { p.move = Norm(off); p.jump = p.jumpHeld = Dist2D(g.stride.pos, car.pos) > 90.f; }
			Tick(p);
		}
		return false;
	}
	/** In a straight line, over whatever stands on the beam, and out of the water again if he falls in. */
	bool Dash(const Vec3& to, float seconds, float near_, float pace = 1.f)
	{
		for (float t = 0.f; t < seconds; t += 1.f / 60.f)
		{
			const Vec3 off = Flat(to - g.stride.pos), way = Norm(off);
			if (Len(off) < near_ && std::fabs(g.stride.pos.z - to.z) < 200.f) { return true; }
			Pad p; p.move = way * pace; p.sprint = pace >= 1.f;
			for (const Placement& i : world.items) { if (i.piece == Piece::Lamp && Dist(i.pos, g.stride.pos) < 210.f && Dot(Flat(i.pos - g.stride.pos), way) > 0.f) { p.jump = g.stride.grounded; p.jumpHeld = true; } }
			if (g.stride.gait == Gait::Swim) { p.jump = p.jumpHeld = true; }
			Tick(p);
		}
		return false;
	}
	/** Beaten, and back at the last place of rest. What the quest knew it still knows. */
	bool Die(const char* quest)
	{
		const std::string at = At(quest); const int got = Got(quest);
		d.invincible = false;
		for (int i = 0; i < 60 && g.phase == Phase::Play; ++i) { g.duel.hero.hp = std::min(g.duel.hero.hp, 0.5f); g.duel.hero.invuln = 0.f; Strike s; s.damage = 50.f; s.guard = 50.f; s.flags = SF_Unblockable; g.duel.Hit(s, g.stride.pos + Vec3(100.f, 0.f, 0.f), nullptr); Tick(); }
		const bool dead = g.phase == Phase::Dead; for (int i = 0; i < 900 && g.phase == Phase::Dead; ++i) { Tick(); }
		d.invincible = true; Run(0.5f);
		if (!dead || At(quest) != at || Got(quest) != got) { std::printf("  dead %d, from %s with %d to %s with %d\n", dead ? 1 : 0, at.c_str(), got, At(quest).c_str(), Got(quest)); }
		return dead && g.phase == Phase::Play && At(quest) == at && Got(quest) == got;
	}
	/** All the lines somebody has now. */
	std::set<std::string> Lines(const char* who) { std::set<std::string> all; for (int i = 0; i < 5; ++i) { const std::string s = Says(who); if (!s.empty()) { all.insert(s); } } return all; }
	bool Tells(const char* who, const char* what) { for (const std::string& s : Lines(who)) { if (s.find(what) != std::string::npos) { return true; } } return false; }
	/** A few things for sale that are only there on one side of a decision. */
	bool Sells(const char* who, const char* what) const { for (const StallGood& s : g.quests.goods) { if (s.stall == who && s.name.find(what) != std::string::npos && g.quests.Holds(s.when)) { return true; } } return false; }
	Vec3 Pos(const char* id) const { const Thing* t = world.FindThing(id); return t ? t->pos : Vec3(); }
	/** From the quay onto a lantern raft and up the river, with a jump for every weir. */
	bool Raft(const std::function<bool()>& there)
	{
		std::vector<Vec3> weirs; for (const Placement& i : world.items) { if (i.piece == Piece::BeamPole && i.region == Region::ReedDelta && std::fabs(i.pos.z - World::WaterAt(i.pos.x, i.pos.y) - 94.f) < 20.f && World::WaterAt(i.pos.x, i.pos.y) > World::Height(i.pos.x, i.pos.y)) { weirs.push_back(i.pos); } }
		const auto Next = [&](float most) { int best = -1; for (size_t i = 0; i < g.cars.size(); ++i) { if (world.carriers[static_cast<size_t>(g.cars[i].carrier)].id != "lantern-line") { continue; } const float off = Dist2D(g.cars[i].pos + g.cars[i].vel * 0.5f, g.stride.pos); if (off < most) { most = off; best = static_cast<int>(i); } } return best; };
		for (float t = 0.f; t < 40.f && g.Aboard() < 0; t += 1.f / 60.f) { Pad p; const int i = Next(260.f); if (i >= 0) { p.move = Norm(Flat(g.cars[static_cast<size_t>(i)].pos + g.cars[static_cast<size_t>(i)].vel * 0.4f - g.stride.pos)); } Tick(p); }
		CHECKM(g.Aboard() >= 0, "%s", "he gets onto no raft");
		for (float t = 0.f; t < 200.f && !there(); t += 1.f / 60.f)
		{
			Pad p; const int on = g.Aboard();
			if (on >= 0)
			{
				const Game::Car& car = g.cars[static_cast<size_t>(on)]; const Vec3 way = Norm(Flat(car.vel), {1.f, 0.f, 0.f}), back = car.pos - way * 90.f - g.stride.pos;
				p.move = Len2D(back) > 40.f ? Norm(Flat(back)) * 0.5f : Vec3();
				for (const Vec3& b : weirs) { const float ahead = Dot(Flat(b - g.stride.pos), way); if (ahead > 0.f && ahead < 150.f && Dist2D(b, g.stride.pos) < 700.f) { p.jump = p.jumpHeld = true; } }
			}
			else if (!g.stride.grounded && g.stride.gait == Gait::Air) { p.jumpHeld = true; const int i = Next(1e9f); p.move = Norm(Flat(g.cars[static_cast<size_t>(i)].vel)) * 0.6f; }
			Tick(p);
		}
		return there();
	}
};

/** "Water for the Market", once for each side of the river. */
void Gates(South& r, int side)
{
	Game& g = r.g;
	const char* const id[] = {"market", "terraces"};
	const Vec3 yard = r.Pos("miller");
	r.Fresh(yard + Vec3(300.f, 300.f, 0.f));
	const auto L = [](int k) { return LayerOf(Region::ReedDelta, k); };
	CHECK(r.On(L(0)) && r.On(L(1)) && r.On(L(3)) && !r.On(L(4)) && !r.On(L(5)));
	const std::set<std::string> before = r.Lines("loy");
	r.Teleport(r.Pos("source-water") + Vec3(-160.f, 0.f, 30.f)); r.Run(0.4f); CHECKM(g.prompt.verb == Verb::Asleep && g.prompt.text.find("The race is dry") != std::string::npos, "at the race: '%s'", g.prompt.text.c_str());
	CHECK(r.Ask("miller", "delta-water") && r.At("delta-water") == "raft" && r.Marked("delta-water"));
	CHECK(r.Tells("miller", "The rafts do not stop"));
	r.Teleport(Vec3(191.f, 2899.8f, 1.2f) * kM, 180.f); CHECK(r.Reload());
	CHECKM(r.Raft([&] { return r.At("delta-water") == "wheels"; }), "the raft ends at %.0f %.0f", g.stride.pos.x / 100, g.stride.pos.y / 100);
	// Off the raft, out of the river, and up to the gates on foot.
	const float t0 = r.time;
	CHECKM(r.Leap(r.Pos("gate-wheel-low"), 20.f), "he comes off the raft at %.1f %.1f %.1f", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100);
	CHECKM(r.Walk(r.Pos("gate-wheel-low"), 60.f, 200.f) && r.Press(Verb::Use), "no way to the low wheel from %.1f %.1f %.1f", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100); r.Run(2.6f);
	const Vec3 boards = g.stride.pos;
	CHECK(r.Got("delta-water") == 1 && r.Reload() && r.Got("delta-water") == 1);
	// Up the bank. Whoever keeps the river to himself lives up there, and objects.
	r.Near(OnLand(226.f, 3186.f), 900.f); r.Run(1.f); CHECKM(r.Out("delta-sluice") == 3 && r.Stand(OnLand(226.f, 3186.f), 90.f, [&] { return r.Out("delta-sluice") == 0; }), "%d of them stand", r.Out("delta-sluice"));
	r.Teleport(boards); r.Run(2.5f);
	CHECKM(r.Walk(r.Pos("gate-wheel-west"), 120.f, 200.f) && r.Press(Verb::Use), "no way to the west wheel from %.1f %.1f %.1f", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100); r.Run(0.5f);
	CHECKM(r.Got("delta-water") == 2 && r.Die("delta-water"), "%s", "a death takes the wheels back");
	CHECK(r.Tells("sluice-boy", "They will hear it"));
	CHECK(r.Touch("gate-wheel-east", Verb::Use)); r.Run(0.5f); std::printf("  from the raft to the wheels %.0f s\n", r.time - t0);
	CHECK(r.At("delta-water") == "hold" && r.Reload());
	// They come, he is beaten in the second wave, and the first one stays won.
	const auto Wave = [&](int n) { return r.Stand(OnLand(296.f, 3213.f), 120.f, [&] { return r.Got("delta-water") >= n || r.At("delta-water") != "hold"; }); };
	r.Near(r.Pos("sluice-boy"), 300.f); r.Run(2.f); CHECKM(Wave(1), "the first wave: %zu there", g.duel.foes.size());
	r.Run(5.f); CHECKM(!g.duel.foes.empty() && r.Die("delta-water"), "%d waves kept", r.Got("delta-water"));
	r.Near(r.Pos("sluice-boy"), 300.f); CHECK(Wave(2) && r.Reload()); r.Near(r.Pos("sluice-boy"), 300.f); CHECK(Wave(3)); r.Run(1.f);
	CHECKM(r.At("delta-water") == "which", "he is at %s", r.At("delta-water").c_str());
	// Asked once, and it can be left alone.
	CHECK(r.Tells("sluice-boy", "The beam is split") && r.Tells("miller", "I have to live here") && r.Reload());
	const char* const wheel[] = {"gate-wheel-east", "gate-wheel-west"};
	CHECK(r.Touch(wheel[side], Verb::Decide) && g.asking.side == side); g.Answer(false); r.Run(0.2f); CHECK(g.quests.Chosen("delta-gates").empty());
	CHECK(r.Touch(wheel[side], Verb::Decide)); g.Answer(true); r.Run(0.5f);
	CHECK(g.quests.Chosen("delta-gates") == id[side] && r.Crash() && g.quests.Chosen("delta-gates") == id[side] && !r.Touch(wheel[1 - side], Verb::Decide));
	CHECK(r.At("delta-water") == "home" && r.Touch("miller", Verb::Talk)); r.Run(0.5f); CHECK(g.quests.Done("delta-water") && r.Reload());
	// What stays.
	CHECK(!r.On(L(3)) && r.On(L(0)) == (side == 1) && r.On(L(1)) == (side == 0) && r.On(L(4)) == (side == 0) && r.On(L(5)) == (side == 1));
	CHECK(r.Sells("loy", "eel") == (side == 0) && r.Sells("ama", "Rice cake") == (side == 1));
	r.Teleport(OnLand(-1130.f, 3490.f)); r.Run(1.f);
	const char* const loy[] = {"Come back when it is dark", "I sell by touch"}, * const ama[] = {"We ate the seed rice", "Do you see that green"}, * const eel[] = {"Four hundred and six", "They did not look back"}, * const boy[] = {"The east gate is up", "The west gate is up"};
	CHECK(r.Tells("loy", loy[side]) && r.Tells("ama", ama[side]) && r.Tells("eel-boy", eel[side]) && r.Tells("sluice-boy", boy[side]));
	for (const std::string& s : r.Lines("loy")) { CHECKM(!before.count(s), "still says: %s", s.c_str()); }
	if (side == 0) { g.SetHour(23.f); CHECK(r.Tells("loy", "I sold eleven")); g.SetHour(12.f); }
	r.Teleport(r.Pos("source-water") + Vec3(-160.f, 0.f, 30.f)); r.Run(0.4f); CHECKM(r.Press(Verb::Wake) && g.prog.Has(Element::Water), "at the race: '%s'", g.prompt.text.c_str());
	r.Teleport(OnLand(236.f, 3180.f)); r.Run(3.f); CHECKM(r.Out("delta-sluice") == 0, "%d of them are back at the sluice", r.Out("delta-sluice"));
	CHECK(r.Reload());
}
void Market(South& r) { Gates(r, 0); }
void Terraces(South& r) { Gates(r, 1); }

void Sandals(South& r)
{
	Game& g = r.g;
	const char* q = "delta-sandals";
	r.Fresh(r.Pos("mill-girl") + Vec3(-300.f, 0.f, 0.f)); g.SetHour(10.f);
	CHECK(!r.Shown("basko") && !r.Shown("sandal-1") && !r.Shown("sandal-wheel"));
	CHECK(r.Ask("mill-girl", q) && r.At(q) == "wheel" && r.Tells("mill-girl", "Not that spoke"));
	r.Near(r.Pos("mill-girl"), 300.f); CHECKM(r.Walk(r.Pos("sandal-wheel"), 60.f, 220.f) && r.Press(Verb::Use), "no way to the wheel, from %.1f %.1f %.1f", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100); r.Run(0.5f);
	CHECK(r.At(q) == "trail" && r.Told("Nobody has ever stood in it") && r.Reload());
	r.Near(r.Pos("sandal-1"), 900.f); CHECK(r.Walk(r.Pos("sandal-1"), 60.f, 150.f) && r.Press(Verb::Use)); r.Run(0.4f);
	CHECK(r.Walk(r.Pos("sandal-2"), 60.f, 150.f) && r.Press(Verb::Use)); r.Run(0.4f); CHECK(r.Got(q) == 2 && r.Die(q) && r.Reload() && r.Got(q) == 2);
	r.Near(r.Pos("sandal-3"), 900.f); CHECK(r.Walk(r.Pos("sandal-3"), 60.f, 150.f) && r.Press(Verb::Use)); r.Run(0.4f);
	// He waits for the night.
	CHECK(r.At(q) == "night" && !r.Shown("basko")); r.Near(OnLand(206.f, 3006.f), 300.f); CHECK(r.Reload() && r.At(q) == "night" && r.Press(Verb::Sit)); r.Run(1.f);
	CHECK(r.At(q) == "ask"); r.Run(2.f); CHECK(r.Shown("basko") && r.Reload());
	CHECK(r.Step(q) && r.At(q) == "sack" && r.Told("They come in pairs") && r.Tells("basko", "They would like that"));
	// Home with the sack: put down on the way, lost by a death, taken up again where it lay.
	CHECK(r.Touch("sandal-sack", Verb::Lift) && g.quests.hands == "sandal-sack"); CHECK(r.Go(OnLand(222.f, 3006.f), 12.f) && r.Press(Verb::Drop)); r.Run(0.3f); CHECK(r.Reload() && r.Touch("sandal-sack", Verb::Lift));
	CHECK(r.Die(q) && g.quests.hands.empty() && r.Touch("sandal-sack", Verb::Lift));
	r.Teleport(OnLand(286.f, 2868.f)); r.Run(0.3f); CHECKM(g.quests.hands == "sandal-sack" && r.Walk(r.Pos("mill-girl"), 60.f, 150.f) && r.Press(Verb::Place), "he stands at %.1f %.1f with '%s'", g.stride.pos.x / 100, g.stride.pos.y / 100, g.quests.hands.c_str()); r.Run(0.5f);
	CHECK(g.quests.Done(q) && g.prog.Owns(Weapon::Millrace) && r.Reload() && g.prog.Owns(Weapon::Millrace) && r.On(LayerOf(Region::ReedDelta, 7)));
	g.SetHour(23.f); CHECK(r.Tells("basko", "All six lit")); g.SetHour(12.f); CHECK(r.Tells("basko", "no right foot") && r.Tells("mill-girl", "They walk all day"));
}

void Paces(South& r)
{
	Game& g = r.g;
	const char* q = "delta-paces";
	r.Fresh(r.Pos("levee-clerk") + Vec3(-300.f, 0.f, 0.f)); g.SetHour(9.f);
	CHECK(!r.Shown("heron-ghost") && !r.Shown("clay-1") && r.On(LayerOf(Region::ReedDelta, 2)) && !r.On(LayerOf(Region::ReedDelta, 6)));
	CHECK(r.Ask("levee-clerk", q) && r.At(q) == "clay" && r.Tells("levee-clerk", "with your heel"));
	r.Near(r.Pos("clay-1"), 500.f); CHECK(r.Walk(r.Pos("clay-1"), 60.f, 150.f) && r.Press(Verb::Lift)); r.Run(0.3f);
	CHECKM(r.Walk(r.Pos("levee-leak"), 90.f, 180.f) && r.Press(Verb::Place), "he stands at %.1f %.1f with '%s'", g.stride.pos.x / 100, g.stride.pos.y / 100, g.quests.hands.c_str()); r.Run(0.3f);
	CHECK(r.Got(q) == 1 && r.Touch("clay-2", Verb::Lift) && r.Die(q) && r.Reload() && r.Got(q) == 1 && r.Step(q) && r.At(q) == "night");
	CHECK(!r.Shown("heron-ghost")); r.Near(OnLand(566.f, 2726.f), 300.f); CHECK(r.Reload() && r.Press(Verb::Sit)); r.Run(1.f); CHECK(r.At(q) == "keeper");
	r.Run(2.f); CHECK(r.Shown("heron-ghost") && r.Step(q) && r.Told("too tired to explain") && r.Tells("heron-ghost", "face down"));
	// The board lies in the water: in after it, and out again with it.
	r.Near(OnLand(590.f, 2716.f), 200.f); CHECKM(r.Go(r.Pos("heron-board"), 30.f, [&] { return g.prompt.verb == Verb::Lift; }) && r.Press(Verb::Lift), "he is at %.1f %.1f %.1f", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100);
	r.Run(0.3f); CHECK(r.Go(OnLand(592.f, 2717.f), 30.f) || r.Walk(OnLand(590.f, 2716.f), 40.f)); CHECK(r.Press(Verb::Drop)); r.Run(0.3f); CHECK(r.Reload() && r.Touch("heron-board", Verb::Lift));
	CHECKM(r.Walk(r.Pos("levee-leak"), 90.f, 180.f) && r.Press(Verb::Place), "he stands at %.1f %.1f with '%s'", g.stride.pos.x / 100, g.stride.pos.y / 100, g.quests.hands.c_str()); r.Run(0.4f);
	CHECK(r.At(q) == "book" && r.Tells("heron-ghost", "It hangs straight") && r.Step(q) && g.quests.Done(q) && r.Told("With a capital letter") && r.Reload());
	CHECK(!r.On(LayerOf(Region::ReedDelta, 2)) && r.On(LayerOf(Region::ReedDelta, 6)) && !r.Shown("clay-1"));
	{ bool open = false; for (const Stop& s : g.Stops()) { open = open || std::string(s.id) == "heron-stretch"; } CHECKM(open, "%s", "nobody can travel to the Heron stretch"); }
	g.SetHour(12.f); r.Run(1.f); CHECK(!r.Shown("heron-ghost") && r.Tells("levee-clerk", "Nobody spoke")); g.SetHour(23.f); r.Run(1.f); CHECK(r.Shown("heron-ghost"));
}
/** Stands still until the animal has come, and then puts out a hand. */
bool Meet(South& r, Mount m)
{
	Game& g = r.g;
	for (float t = 0.f; t < 60.f && !g.prog.Has(m); t += 1.f / 60.f) { Pad p; if (g.prompt.verb == Verb::Greet) { p.interact = true; } r.Tick(p); }
	return g.prog.Has(m);
}

/** "Nine Drivers", once for each of the two who could have the ledger. */
void Ledger(South& r, int side)
{
	Game& g = r.g;
	const char* q = "nine-drivers"; const char* const id[] = {"widow", "elder"}; const char* const who[] = {"zeynab", "idris"};
	const auto L = [](int k) { return LayerOf(Region::OchreExpanse, k); };
	r.Fresh(r.Pos("zeynab") + Vec3(300.f, 0.f, 0.f)); g.SetHour(11.f);
	CHECK(r.On(L(0)) && r.On(L(1)) && !r.On(L(4)) && !r.On(L(5)) && !r.Shown("caravan-hand") && !r.Shown("sefu") && !r.Shown("drivers-ledger"));
	const std::set<std::string> before = r.Lines("idris");
	CHECK(r.Ask("zeynab", q) && r.At(q) == "flags" && r.Marked(q) && r.Tells("zeynab", "Read the knot"));
	// Down the hill to the first mast on foot, and from there each flag shows the next one.
	r.Teleport(OnLand(-1166.f, 3412.f)); CHECK(r.Walk(r.Pos("driver-flag-1"), 60.f, 160.f) && r.Press(Verb::Use)); r.Run(0.6f); CHECK(r.Told("Two knots, pulled tight") && !g.prints.empty());
	CHECK(r.Out("ochre-nine") == 0); CHECK(r.Walk(r.Pos("driver-flag-2"), 60.f, 160.f) && r.Press(Verb::Use)); r.Run(0.6f); CHECK(r.Got(q) == 2 && r.Die(q) && r.Reload());
	r.Near(r.Pos("driver-flag-2"), 300.f); CHECK(r.Walk(r.Pos("driver-flag-3"), 60.f, 160.f) && r.Press(Verb::Use)); r.Run(0.6f); CHECK(r.Got(q) == 3 && r.Told("Three knots"));
	const Vec3 camp = OnLand(-1340.f, 3138.f);
	for (int i = 0; i < 60 * 40 && !r.Out("ochre-nine"); ++i) { Pad p; p.move = Norm(Flat(camp - g.stride.pos)); r.Tick(p); }
	CHECKM(r.Out("ochre-nine") == 4 && r.Die(q), "%d of them are out", r.Out("ochre-nine"));
	r.Near(camp, 1700.f); r.Run(0.6f); CHECKM(r.Out("ochre-nine") > 0 && r.Stand(camp, 120.f, [&] { return r.At(q) != "flags"; }), "%d of them stand", r.Out("ochre-nine")); r.Run(1.f);
	CHECK(r.At(q) == "cart" && r.Reload() && r.Tells("zeynab", "under the seat"));
	r.Near(r.Pos("nine-cart"), 600.f); CHECK(r.Walk(r.Pos("nine-cart"), 60.f, 230.f) && r.Press(Verb::Use)); r.Run(0.5f); CHECK(r.At(q) == "herd" && r.Told("three hundred") && r.Reload());
	// The seven, over the pan. Half way he is thrown off his feet, and they stand where he left them.
	{
		const QuestStep s = *g.quests.Current(q);
		r.Near(s.way[0] + Norm(Flat(s.way[0] - s.way[1])) * 1500.f, 100.f); CHECK(r.Mount());
		const float t0 = r.time;
		const auto Mid = [&] { Vec3 m; const auto it = g.quests.runs.find(q); if (it == g.quests.runs.end() || it->second.pos.empty()) { return s.way[0]; } for (const Vec3& p : it->second.pos) { m += p; } return m * (1.f / static_cast<float>(it->second.pos.size())); };
		CHECKM(r.Drive(q, s, 240.f, [&] { return Dist2D(Mid(), s.way[1]) < 11000.f; }), "after %.0f s they are %.0f m from the pen", r.time - t0, Dist2D(Mid(), s.way[1]) / 100);
		const Vec3 half = Mid(); CHECK(r.Reload()); r.Run(0.3f); CHECKM(Dist2D(Mid(), half) < 1200.f, "after a reload they stand %.0f m off", Dist2D(Mid(), half) / 100);
		if (g.Riding()) { Pad p; p.mount = true; r.Tick(p); r.Run(1.f); } CHECK(r.Die(q));
		r.Near(Mid() + Norm(Flat(Mid() - s.way[1])) * 1500.f, 100.f); r.Run(0.5f); CHECKM(Dist2D(Mid(), s.way[1]) < 15000.f, "after his death they stand %.0f m from the pen", Dist2D(Mid(), s.way[1]) / 100);
		CHECK(r.Mount() && r.Drive(q, s, 300.f, [&] { return r.At(q) != "herd"; })); std::printf("  the herd takes %.0f s\n", r.time - t0);
		if (g.Riding()) { Pad p; p.mount = true; r.Tick(p); r.Run(1.f); }
	}
	CHECKM(r.At(q) == "flint" && !g.prog.Has(Mount::Flint), "he is at %s", r.At(q).c_str());
	r.Teleport(OnLand(-1219.f, 3352.f) + Vec3(-900.f, -500.f, 0.f)); r.Run(1.f); CHECK(r.Reload()); r.Run(1.f); CHECKM(Meet(r, Mount::Flint), "the horse is %.1f m away, trust %.2f", Dist2D(g.guest.pos, g.stride.pos) / 100, g.meet.trust); r.Run(1.f);
	CHECK(r.At(q) == "whom" && r.Reload() && r.Tells("zeynab", "Who is in it") && r.Tells("idris", "Count them"));
	// The book in his hands, two people, and nobody else to ask.
	CHECK(!r.Touch(who[side], Verb::Decide)); CHECK(r.Touch("drivers-ledger", Verb::Lift) && r.Die(q) && g.quests.hands.empty() && r.Touch("drivers-ledger", Verb::Lift));
	CHECK(r.Go(OnLand(-1196.f, 3374.f), 20.f) && g.quests.hands == "drivers-ledger");
	r.Teleport(r.Pos("zeynab") + Vec3(-700.f, 500.f, 0.f)); r.Run(0.3f); CHECKM(r.Walk(r.Pos(who[side]), 40.f, 90.f) && r.Press(Verb::Decide) && g.asking.side == side, "at %.1f %.1f with '%s' it says '%s' of %s", g.stride.pos.x / 100, g.stride.pos.y / 100, g.quests.hands.c_str(), g.prompt.text.c_str(), g.prompt.thing >= 0 ? r.world.things[static_cast<size_t>(g.prompt.thing)].id.c_str() : "-"); g.Answer(false); r.Run(0.2f); CHECK(g.quests.Chosen("ochre-ledger").empty() && g.quests.hands == "drivers-ledger");
	CHECK(r.Press(Verb::Decide)); g.Answer(true); r.Run(0.6f); CHECK(g.quests.Chosen("ochre-ledger") == id[side] && g.quests.Done(q) && r.Crash() && g.quests.Chosen("ochre-ledger") == id[side] && g.quests.hands.empty() && r.Reload());
	// What stays.
	CHECK(!r.On(L(0)) && !r.On(L(1)) && r.On(L(4)) == (side == 0) && r.On(L(5)) == (side == 1));
	CHECK(r.Sells("zeynab", "salve") == (side == 0) && r.Sells("idris", "Soup leaves") == (side == 1));
	r.Teleport(OnLand(-1300.f, 3250.f)); r.Run(1.5f); g.SetHour(11.f);
	const char* const zeynab[] = {"One price for everybody", "He thinks I do not know"}, * const idris[] = {"at me. That is fair", "I have sold the chain"}, * const hand[] = {"at the end of the road", "packs our bread"}, * const raker[] = {"paid us for the salt", "so much salt"};
	CHECK(r.Shown("caravan-hand") && r.Shown("caravan-boy") && r.Shown("sefu"));
	CHECK(r.Tells("zeynab", zeynab[side]) && r.Tells("idris", idris[side]) && r.Tells("caravan-hand", hand[side]) && r.Tells("ochre-folk-04", raker[side]));
	for (const std::string& s : r.Lines("idris")) { CHECKM(!before.count(s), "still says: %s", s.c_str()); }
	{ const Vec3 stands = g.ThingPos(static_cast<size_t>(r.world.ThingIndex("zeynab"))); CHECKM(Dist2D(stands, side ? OnLand(-1151.f, 3443.6f) : OnLand(-1141.5f, 3469.f)) < 150.f, "she stands at %.0f %.0f", stands.x / 100, stands.y / 100); }
	r.Near(OnLand(-1400.f, 3580.f), 900.f); r.Run(1.f); CHECK(r.Out("ochre-caravan") == 0);
}
void Widow(South& r) { Ledger(r, 0); }
void Elder(South& r) { Ledger(r, 1); }

/** The end of the deed, without playing it again. */
void Opened(South& r, const char* side)
{
	Game& g = r.g;
	r.Fresh(r.Pos("zeynab") + Vec3(300.f, 0.f, 0.f)); g.SetHour(11.f); r.Begin("nine-drivers");
	g.prog.quests["nine-drivers"].step = static_cast<int>(g.quests.Def("nine-drivers")->steps.size()) - 1;
	r.sides["ochre-ledger"] = !std::strcmp(side, "elder"); CHECK(r.Step("nine-drivers") && g.quests.Chosen("ochre-ledger") == side); r.Run(1.f);
}

void FirstCart(South& r)
{
	Game& g = r.g;
	const char* q = "first-cart";
	Opened(r, "widow");
	r.Teleport(OnLand(-1300.f, 3250.f)); r.Run(1.5f); CHECK(r.Ask("sefu", q) && r.At(q) == "walk" && r.Tells("sefu", "left wheel"));
	const QuestStep s = *g.quests.Current(q);
	const auto Him = [&] { return r.Pos("sefu"); };
	r.Near(Him(), 300.f); const float t0 = r.time; const auto Along = [&] { return g.quests.State(q)->along; };
	{ bool cart = false; r.also = [&] { for (const Game::Extra& e : g.extras) { cart = cart || e.cart == Piece::CoveredCart; } }; CHECKM(r.Beside(Him, 200.f, [&] { return Along() >= 3; }), "he is at milestone %d", Along()); r.also = {}; CHECKM(cart, "%s", "no cart rolls behind him"); }
	CHECK(r.Reload()); CHECKM(Along() == 3 && Dist2D(Him(), s.way[3]) < 900.f, "after a reload he waits %.0f m from the milestone", Dist2D(Him(), s.way[3]) / 100);
	r.Near(Him(), 300.f); CHECK(r.Beside(Him, 200.f, [&] { return Along() >= 4; }) && r.Die(q)); CHECK(Along() >= 4);
	r.Near(Him(), 300.f); int first = 0, second = 0; r.also = [&] { first = std::max(first, r.Out("first-cart-1")); second = std::max(second, r.Out("first-cart-2")); };
	CHECKM(r.Beside(Him, 500.f, [&] { return r.At(q) != "walk"; }), "he is at milestone %d", Along()); r.also = {};
	CHECKM(first == 3 && second == 3, "%d and %d lie in wait", first, second); std::printf("  the cart takes %.0f s\n", r.time - t0);
	CHECK(r.At(q) == "part" && r.Reload() && !g.prog.Owns(Weapon::RoadCarbine)); CHECK(r.Touch("sefu", Verb::Talk)); r.Run(0.5f);
	CHECK(g.quests.Done(q) && g.prog.Owns(Weapon::RoadCarbine) && r.Reload() && g.prog.Owns(Weapon::RoadCarbine));
	r.Teleport(OnLand(-1300.f, 3250.f)); r.Run(1.5f); CHECK(r.Tells("sefu", "Zeynab counted the bolts") && Dist2D(Him(), OnLand(-1149.5f, 3460.5f)) < 300.f);
	r.Near(OnLand(-1080.f, 3194.f), 500.f); r.Run(1.f); CHECK(r.Out("first-cart-2") == 0);
}

void RoadEnd(South& r)
{
	Game& g = r.g;
	const char* q = "road-end";
	r.Fresh(r.Pos("halima") + Vec3(300.f, 0.f, 0.f)); g.SetHour(12.f);
	CHECK(r.Ask("halima", q) && r.At(q) == "cloths" && r.Tells("halima", "The split one last"));
	r.Teleport(OnLand(-1262.f, 3524.f)); CHECK(r.Walk(r.Pos("mast-tall"), 60.f, 160.f) && r.Press(Verb::Use)); r.Run(0.5f); CHECK(r.Got(q) == 1);
	// The wrong one next, and it all comes down.
	CHECK(r.Walk(r.Pos("mast-split"), 60.f, 160.f) && r.Press(Verb::Use)); r.Run(0.5f); CHECK(r.Got(q) == 0 && r.Told("quite clear about the order"));
	CHECK(r.Touch("mast-tall", Verb::Use)); r.Run(0.5f); CHECK(r.Touch("mast-lean", Verb::Use)); r.Run(0.5f); CHECK(r.Got(q) == 2 && r.Die(q) && r.Reload() && r.Got(q) == 2 && r.Touch("mast-split", Verb::Use)); r.Run(0.5f);
	CHECK(r.At(q) == "wind" && r.Told("thirty notches"));
	r.Near(OnLand(-1343.f, 3448.f), 300.f); g.wind = {}; r.Run(0.2f); CHECK(r.Reload()); if (r.At(q) == "wind") { CHECK(r.Press(Verb::Sit)); } r.Run(6.f); CHECKM(r.At(q) == "end", "he is at %s", r.At(q).c_str());
	CHECK(r.Walk(OnLand(-1388.f, 3422.f), 60.f, 500.f)); r.Run(0.5f); CHECK(r.At(q) == "lance" && r.Reload());
	CHECK(r.Walk(r.Pos("road-lance"), 30.f, 150.f) && r.Press(Verb::Lift)); r.Run(0.3f); CHECK(r.Go(OnLand(-1372.f, 3430.f), 20.f) && r.Press(Verb::Drop)); r.Run(0.3f); CHECK(r.Reload() && r.Touch("road-lance", Verb::Lift) && r.Die(q) && r.Touch("road-lance", Verb::Lift));
	r.Teleport(OnLand(-1256.f, 3528.f)); r.Run(0.3f); CHECK(g.quests.hands == "road-lance" && r.Walk(r.Pos("halima"), 60.f, 150.f) && r.Press(Verb::Place)); r.Run(0.5f);
	CHECK(g.quests.Done(q) && g.prog.Owns(Weapon::LongRoad) && r.On(LayerOf(Region::OchreExpanse, 7)) && r.Reload() && g.prog.Owns(Weapon::LongRoad));
	CHECK(r.Tells("halima", "It stops at nothing")); g.SetHour(6.f); r.Teleport(OnLand(-1130.f, 3300.f)); r.Run(1.5f); { const Vec3 at = g.ThingPos(static_cast<size_t>(r.world.ThingIndex("halima"))); CHECKM(Dist2D(at, OnLand(-1384.f, 3426.f)) < 150.f, "in the morning she is at %.0f %.0f", at.x / 100, at.y / 100); }
}

void Basket(South& r)
{
	Game& g = r.g;
	const char* q = "one-for-us";
	r.Fresh(r.Pos("maro") + Vec3(300.f, 0.f, 0.f)); g.SetHour(12.f);
	CHECK(r.Ask("maro", q) && r.At(q) == "baskets" && r.Tells("maro", "carrying soup") && !r.On(LayerOf(Region::OchreExpanse, 6)));
	// The first one breaks when somebody hits him, and another stands where it stood.
	CHECK(r.Touch("salt-1", Verb::Lift)); r.Run(0.4f); { r.d.invincible = false; g.duel.hero.invuln = 0.f; Strike s; s.damage = 5.f; s.reach = 300.f; g.duel.Hit(s, g.stride.pos + Vec3(100.f, 0.f, 0.f), nullptr); r.Run(1.f); r.d.invincible = true; } CHECKM(g.quests.hands.empty() && r.Told("Salt again") && r.Shown("salt-1"), "in his hands: '%s'", g.quests.hands.c_str());
	CHECK(r.Touch("salt-1", Verb::Lift)); r.Run(0.3f); CHECKM(r.Walk(r.Pos("salt-scale"), 60.f, 180.f) && r.Press(Verb::Place), "he stands at %.1f %.1f with '%s'", g.stride.pos.x / 100, g.stride.pos.y / 100, g.quests.hands.c_str()); r.Run(0.3f);
	CHECK(r.Got(q) == 1 && r.Touch("salt-2", Verb::Lift) && r.Die(q) && r.Reload() && r.Got(q) == 1 && r.Step(q) && r.At(q) == "scale");
	CHECK(r.Tells("maro", "Bread first") && r.Touch("weight-small", Verb::Use)); r.Run(0.4f); CHECK(r.Got(q) == 0 && r.Told("thirty-nine"));
	CHECK(r.Touch("weight-bread", Verb::Use)); r.Run(0.4f); CHECK(r.Reload() && r.Got(q) == 1 && r.Touch("weight-small", Verb::Use)); r.Run(0.4f); CHECK(r.Touch("weight-big", Verb::Use)); r.Run(0.4f);
	CHECK(r.At(q) == "tally" && r.Tells("maro", "look like forty") && g.quests.Done(q) && r.Reload() && r.On(LayerOf(Region::OchreExpanse, 6)));
	{ bool open = false; for (const Stop& s : g.Stops()) { open = open || std::string(s.id) == "rakers-rest"; } CHECK(open); }
	CHECK(r.Sells("maro", "basket made of salt") && r.Tells("maro", "A lamp!"));
}

// ---- The other ways to a weapon --------------------------------------------------------------------------------------

/** It is his, it stays his, and a second look pays nothing. */
void Won(South& r, const char* q, Weapon w)
{
	CHECKM(r.g.quests.Done(q) && r.g.prog.Owns(w) && r.Told(std::string(GetWeapon(w).name) + " is yours"), "%s: %s is not his, he is at %s", q, GetWeapon(w).name, r.At(q).c_str());
	CHECKM(r.Reload() && r.g.prog.Owns(w) && r.g.quests.Done(q), "%s is lost by a reload", GetWeapon(w).name);
}

/** The paper, the signs one after another, and the end of whoever is on the paper. He is beaten once on the way. */
void Hunted(South& r, const std::string& q, Weapon w, const char* first, const char* second, const char* twist)
{
	Game& g = r.g;
	r.Fresh(r.Pos((q + "-board").c_str()) + Vec3(0.f, 200.f, 0.f)); r.said.clear();
	CHECK(!g.quests.State(q) && r.Touch(q + "-board", Verb::Use)); r.Run(0.3f); CHECK(g.quests.Active(q) && r.Told("Wanted: ") && r.Marked(q));
	CHECK(r.Touch(q + "-sign-1", Verb::Use) && r.Told(first)); r.Run(0.3f); CHECK(r.Got(q) == 1 && r.Reload() && r.Got(q) == 1 && r.Die(q.c_str()));
	CHECK(g.quests.Line(q).find(first) != std::string::npos);
	CHECK(r.Touch(q + "-sign-2", Verb::Use) && r.Told(second)); r.Run(0.3f);
	const SourceDef* s = nullptr; for (const SourceDef& o : g.quests.sources) { if (o.id == q) { s = &o; } } CHECK(s != nullptr); if (!s) { return; }
	for (const Encounter& e : r.world.encounters)
	{
		if (e.id != s->encounter) { continue; }
		r.Near(e.pos, e.radius + 900.f); r.Run(1.f); CHECKM(r.Out(e.id) == static_cast<int>(e.foes.size()), "%d of them are there", r.Out(e.id));
		r.Go(e.pos, 20.f, [&] { return r.Told(twist); }); CHECKM(r.Told(twist), "%s: nobody says anything", q.c_str()); CHECK(r.Die(q.c_str()));
	}
	CHECK(r.Play(q)); Won(r, q.c_str(), w);
}
void Hunts(South& r)
{
	Hunted(r, "weir-teeth", Weapon::TeethOfTheWeir, "along the beam of the weir", "toward the smoke", "only the livers");
	// Over the beam on foot, as the trail goes.
	r.Teleport(OnLand(198.f, 2962.f)); r.Run(0.5f);
	for (const Vec3& p : {Vec3(193.f, 2964.7f, 1.1f), Vec3(181.f, 2970.f, 1.1f), Vec3(169.f, 2975.3f, 1.1f), Vec3(166.f, 2978.f, 1.4f)}) { CHECKM(r.Dash(p * kM, 20.f, 30.f, 0.45f), "on the beam he gets to %.1f %.1f %.1f", r.g.stride.pos.x / 100, r.g.stride.pos.y / 100, r.g.stride.pos.z / 100); }
	Hunted(r, "grey-pack", Weapon::DuneWolf, "South, into the dunes", "a little east", "do this the other way");
}

void Smiths(South& r)
{
	Game& g = r.g;
	r.Fresh(r.Pos("smith-delta") + Vec3(200.f, 200.f, 0.f)); r.said.clear();
	CHECK(!r.Shown("rainsong-want-1") && r.Ask("smith-delta", "rainsong", 2) && r.Told("since the wedding") && g.quests.Markers("rainsong").size() == 3);
	CHECK(r.Touch("rainsong-want-1", Verb::Use)); r.Run(0.3f); CHECK(r.Got("rainsong") == 1 && r.Reload() && r.Got("rainsong") == 1 && !r.Shown("rainsong-want-1") && r.Die("rainsong"));
	// The kite is on the roof, and only somebody who is on the roof can take it.
	r.Teleport(OnLand(224.f, 2895.f)); r.Run(0.3f); CHECK(g.prompt.verb != Verb::Use);
	CHECK(r.Play("rainsong") && r.Told("Not at me")); Won(r, "rainsong", Weapon::Rainsong); CHECK(r.Tells("smith-delta", "good kite"));
	r.Fresh(r.Pos("smith-ochre") + Vec3(200.f, -200.f, 0.f)); r.said.clear();
	CHECK(r.Out("ochre-brass") == 0 && r.Ask("smith-ochre", "left-step") && r.Told("it is polish"));
	// Whoever has the bell is there for as long as it is wanted. Beaten once, and then not.
	r.Near(OnLand(-1195.f, 3120.f), 1700.f); r.Run(1.f); CHECKM(r.Out("ochre-brass") == 3, "%d of them have the bell", r.Out("ochre-brass")); CHECK(r.Die("left-step"));
	r.Near(OnLand(-1195.f, 3120.f), 1500.f); CHECK(r.Stand(OnLand(-1195.f, 3120.f), 120.f, [&] { return r.Out("ochre-brass") == 0; })); CHECK(r.Touch("left-step-want-3", Verb::Use)); r.Run(0.3f); CHECK(r.Got("left-step") == 1 && r.Reload());
	CHECK(r.Play("left-step") && r.Told("Now it is an argument")); Won(r, "left-step", Weapon::BrassMirage); CHECK(r.Tells("smith-ochre", "off a plate"));
}

void Boxes(South& r)
{
	Game& g = r.g;
	r.Fresh(OnLand(320.f, 3122.f)); g.SetHour(12.f); r.Run(0.3f); r.said.clear();
	CHECK(!g.quests.State("rice-knife") && r.Touch("rice-knife-sign-1", Verb::Use) && r.Told("AFTER THE LAST HEN")); r.Run(0.3f); CHECK(g.quests.Active("rice-knife") && r.Reload() && r.Die("rice-knife"));
	g.SetHour(12.f); r.Near(r.Pos("rice-knife-cache"), 130.f); r.Run(0.3f); CHECKM(g.prompt.verb == Verb::Asleep, "by day it says '%s'", g.prompt.text.c_str());
	CHECK(r.Play("rice-knife") && r.Told("three small owls")); Won(r, "rice-knife", Weapon::RiceKnife);
	// Stumbled over, without a sign.
	r.Fresh(OnLand(320.f, 3122.f)); g.SetHour(23.f); r.Run(0.3f); r.said.clear(); CHECK(r.Touch("rice-knife-cache", Verb::Use)); r.Run(0.3f); CHECK(g.quests.Done("rice-knife") && g.prog.Owns(Weapon::RiceKnife));
	r.Fresh(OnLand(-1170.f, 3410.f)); r.said.clear(); CHECK(r.Touch("sandglass-sign-1", Verb::Use) && r.Told("runs sideways")); r.Run(0.3f); CHECK(r.Reload() && r.Die("sandglass"));
	CHECK(r.Touch("sandglass-sign-2", Verb::Use) && r.Told("WHEN NOTHING MOVES")); r.Run(0.3f); CHECK(r.Got("sandglass") == 2);
	// Shut in the wind, open when it drops.
	bool shut = false; for (int k = 0; k < 40 && !shut; ++k) { r.Near(r.Pos("sandglass-cache"), 150.f); r.Run(4.f); shut = g.prompt.verb == Verb::Asleep && g.prompt.text.find("calm") != std::string::npos; } CHECKM(shut, "%s", "it is never shut");
	CHECK(r.Play("sandglass")); Won(r, "sandglass", Weapon::Sandglass);
}

/** Shot at from the stone: given up once, and then won. */
void Shot(South& r, const char* q, const char* keeper, const char* asks, const char* after, Weapon w)
{
	Game& g = r.g;
	r.Fresh(r.Pos(keeper) + Vec3(200.f, 200.f, 0.f)); r.said.clear();
	CHECK(r.Ask(keeper, q, 2) && r.Told(asks) && r.Reload());
	const std::string stone = std::string(q) + "-stone";
	CHECK(r.Touch(stone, Verb::Trial) && g.trial.On()); r.Run(1.f); CHECKM(r.Die(q) && !g.trial.On() && !g.quests.Done(q), "%s goes on after his death", q); CHECK(r.Reload());
	const float t0 = r.time;
	// The course over the river is run straight, because the beam is no road for somebody who plans his steps.
	const SourceDef* s = nullptr; for (const SourceDef& o : g.quests.sources) { if (o.id == q) { s = &o; } } CHECK(s != nullptr); if (!s) { return; }
	if (s->how == TrialKind::Race && s->kind == Found::Trial) { CHECK(r.Touch(stone, Verb::Trial)); while (g.trial.On()) { const size_t was = g.trial.mark; if (!r.Dash(g.trial.course[was], 20.f, 60.f) && g.trial.mark == was) { break; } r.Tick(); } r.Run(0.5f); }
	else { CHECK(r.Play(q)); } std::printf("  %s takes %.0f s\n", q, r.time - t0); Won(r, q, w); CHECK(r.Tells(keeper, after));
}
void Marks(South& r)
{
	Shot(r, "sleeping-bird", "fenna", "a difficult year", "third float", Weapon::Kingfisher);
	Shot(r, "six-jars", "rafiq", "exercise for the donkey", "a jar in the air", Weapon::Oasis);
}
void Trials(South& r)
{
	Shot(r, "both-banks", "joss", "round his net pole", "I think it was a compliment", Weapon::TwinBanks);
	Shot(r, "three-shifts", "kaveh", "hold your hat", "the noon shift off", Weapon::ShadeSeeker);
}
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const std::pair<const char*, void (*)(South&)> parts[] = {{"market", Market}, {"terraces", Terraces}, {"sandals", Sandals}, {"paces", Paces}, {"widow", Widow}, {"elder", Elder}, {"cart", FirstCart}, {"roadend", RoadEnd}, {"basket", Basket}, {"hunts", Hunts}, {"smiths", Smiths}, {"boxes", Boxes}, {"marks", Marks}, {"trials", Trials}};
	for (const auto& [name, part] : parts) { if (!std::strcmp(what, "all") || !std::strcmp(what, name)) { static South r; const float t0 = r.time; part(r); std::printf("  %s: %.0f s of play\n", name, r.time - t0); } }
	return Done("south");
}
