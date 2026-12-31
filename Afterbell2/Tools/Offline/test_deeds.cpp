// The kinds of step a quest can have, each of them won, failed and taken up again after a reload, on an empty plain. Then two decisions and what they leave behind.
// Last, every quest in the game is read by a checker that knows which ids, conditions and lengths there are.
//   test_deeds carry | order | escort | hunt | defend | herd | wait | choice | folk | places | play | check
#include "../../Source/AfterbellRules/Private/QuestKit.h"
#include "ab/Cast.h"
#include "ab/Sound.h"
#include "chapter.h"
#include <cstring>
#include <functional>
#include <set>
using namespace ab;

namespace
{
/** A flat piece of the salt pan, a hundred metres to every side, with nothing on it. */
Vec3 P(float north, float east) { return OnLand(-1200.f + north, 2880.f + east); }

/** Quests that nobody plays: one for each kind of step. */
void Bench(QuestLog& q, const World&)
{
	using namespace kit;
	const auto Add = [&q](const char* id, std::vector<QuestStep> steps, const char* giver = "") { QuestDef d; d.id = id; d.name = "A trial of one thing"; d.giver = giver; d.region = Region::OchreExpanse; d.steps = std::move(steps); d.change = "It is done."; d.thanks = "That was it."; q.defs.push_back(d); };
	Add("try-carry", {Carry("bring", "Bring the jar and the box to the table", {"try-jar", "try-box"}, "try-table", true, "In pieces. There is another jar where that one stood."), Go("after", "Go on", P(90.f, 0.f), 500.f)});
	Add("try-order", {Order("order", "Turn the three wheels, the small one first", {"try-wheel-1", "try-wheel-2", "try-wheel-3"}, "The wheels fall back.")});
	QuestStep walk = Escort("walk", "Walk with the driver to the well", "try-walker", {P(-60.f, 0.f), P(-30.f, 0.f), P(0.f, 0.f), P(30.f, 0.f), P(60.f, 0.f)}, {"try-ambush"}, "He has run back to the last milestone. He is waiting there.");
	walk.behind = Piece::Cart;
	Add("try-escort", {walk});
	Add("try-hunt", {Hunt("hunt", "Follow the signs of the lame dog", {"try-sign-1", "try-sign-2", "try-sign-3"}, "try-quarry", "It got away.")});
	Add("try-defend", {Defend("hold", "Hold the well", P(0.f, 0.f), 2200.f, {{Foe::Watchman, Foe::Watchman}, {Foe::Hound, Foe::Watchman}, {Foe::Halberdier, Foe::Watchman}}, "try-keeper", "The well is lost for now. They will be back.")});
	Add("try-herd", {Herd("herd", "Drive the mules into the pen", 5, {P(-60.f, 0.f), P(60.f, 0.f)}, 900.f, 0, "The mules have gone back to the grass.")});
	int n = 0;
	for (const char* until : {"low-tide", "high-tide", "dusk", "night", "dawn", "calm", "wind"}) { ++n; Add((std::string("try-wait-") + until).c_str(), {Wait("wait", "Wait for it", until, P(0.f, 0.f), 700.f)}); }
	Add("try-water", {Decide("which", "Turn one of the two wheels", "try-gates")});
	Add("try-letter", {Decide("whom", "Give the letter to one of the two", "try-hand", "try-page")});
	Add("try-ask", {Go("go", "Go to the well", P(60.f, 0.f), 500.f)}, "try-owner");
	q.folk.Say("try-owner", "at:try-ask=go", {"Still here? The well is that way."});
	{ QuestStep tell; tell.goal = Goal::Talk; tell.id = "tell"; tell.text = "Tell the child"; tell.targets = {"try-child"}; Add("try-tell", {tell}); }
	q.folk.Say("try-child", "at:try-tell=tell", {"Nothing looked back? Then who was singing?"});
	Add("try-gift", {Carry("give", "Bring the box to the keeper", {"try-box"}, "try-keeper")});
	q.folk.Say("try-keeper", "done:try-gift", {"For me? It rattles."});
	// Two quests that nobody gives: one that its giver keeps to himself, and one that begins with something he learns.
	Add("try-later", {Go("go", "Go to the well again", P(60.f, 0.f), 500.f)}, "try-owner"); q.defs.back().when = "done:try-ask fact:try-rain";
	Add("try-found", {Wait("wait", "Wait for the letter", "fact:try-letter", {}, 0.f)}); q.defs.back().begins = "fact:try-warning"; q.defs.back().on = {LayerOf(Region::CedarVale, 7)}; q.defs.back().off = {LayerOf(Region::CedarVale, 0)};
	q.folk.Lock("try-stone", "done:try-found", "The stone is cold. Somebody has to bring a letter first");
	q.folk.Sound("done:try-found", P(0.f, 0.f), "winch", 4.f, 3000.f);
	q.folk.Turn("done:try-found", Piece::Winch, P(0.f, 6.f), 30.f, 90.f, true); q.folk.Turn("", Piece::Winch, P(0.f, 9.f), 30.f, 45.f);
	Add("try-again", {Hunt("hunt", "Follow the same two men", {"try-sign-1"}, "try-ambush", "Gone.")});
	// A real corner, the only one on the game's roads that nobody walking by feel gets round: the step up to the shrine in the Vale.
	Add("try-corner", {Escort("walk", "Walk with the driver to the shrine", "try-walker", {OnLand(225.f, 825.f), OnLand(250.f, 900.f)}, {}, "Hurt.")});
	q.folk.Ask("try-ask", {"You have the look of somebody who asks.", "My well is dry. It was wet when I bought it.", "Go and look down it. Tell me what looks back."});

	ChoiceDef c; c.id = "try-gates"; c.quest = "try-water"; c.title = "Two gates can hold, not three"; c.question = "There is water for the market or for the terraces. Not for both.";
	c.side[0] = {"market", "try-wheel-1", "Turn the market wheel", "The stalls light up again. The terraces stay dry this year.", "The wheel turns. Somewhere below, a lamp is lit.", {Layer::CityRemembers}, {Layer::Mill}, {"try-pack"}, {"try-thieves"}, "try-stop"};
	c.side[1] = {"terraces", "try-wheel-2", "Turn the wheel of the terraces", "The seed rice is saved. The market stays dark.", "The wheel turns. Uphill, a child shouts.", {Layer::CityForgets}, {Layer::CityBefore}, {}, {"try-pilgrims"}, ""};
	q.choices.push_back(c);
	ChoiceDef l; l.id = "try-hand"; l.quest = "try-letter"; l.title = "One letter"; l.question = "It is addressed to both of them.";
	l.side[0] = {"keeper", "try-keeper", "Give it to the keeper", "He will read it aloud.", "He reads it twice.", {}, {}, {}, {}, ""};
	l.side[1] = {"walker", "try-walker", "Give it to the driver", "He will not read it at all.", "He puts it in his hat.", {}, {}, {}, {}, ""};
	q.choices.push_back(l);
	q.stopDefs.push_back({"try-stop", "The try stop", P(40.f, 40.f), 0.f});
	q.folk.Say("try-keeper", "chose:try-gates=market", {"Water in the street. My feet are wet and I am not complaining.", "The other bank does not wave any more."});
	q.folk.Say("try-keeper", "chose:try-gates=terraces", {"Dark again tonight. I sell by touch."});
	q.folk.Say("try-keeper", "night", {"Mind the well. It does not mind you."});
	q.folk.Say("try-keeper", "", {"Nothing in it but sky.", "I count the buckets. It passes the day."});
	q.folk.Say("try-walker", "chose:try-gates=market", {"They have moved my pitch to the lit side."});
	q.folk.Say("try-walker", "chose:try-gates=terraces", {"Rice next year, they say. I asked about this year."});
	q.folk.Say("try-walker", "", {"I walk. The cart follows."});
	q.folk.Say("try-child", "chose:try-gates=market", {"I counted the lamps. Eleven, and one that is only the moon."});
	q.folk.Say("try-child", "chose:try-gates=terraces", {"Uncle is back on the terrace. He sings to the rice. It does not help."});
	q.folk.Say("try-child", "", {"Is it always this flat?"});
	q.folk.Stand("try-child", "chose:try-gates=terraces", P(20.f, -70.f), 90.f);
	q.folk.Only("try-guest", "chose:try-gates=market");
	q.folk.Call("try-walker", "chose:try-gates=market", "The driver with a pitch");
	q.goods.push_back({"try-keeper", "chose:try-gates=market", "herbs", "Eel in vinegar, good for wounds", 9});
	q.goods.push_back({"try-keeper", "chose:try-gates=terraces", "stones", "Dry clay, thrown by children", 3});
}

struct Try : Chapter
{
	Try()
	{
		const auto Lay = [this](const char* id, const char* name, const Vec3& at, const char* look) { world.AddThing(ThingKind::Relic, id, name, Region::OchreExpanse, at, 0.f, look); };
		Lay("try-jar", "the jar", P(-20.f, 0.f), "jar"); Lay("try-box", "the box", P(-20.f, 8.f), "box"); Lay("try-table", "the table", P(20.f, 0.f), "table");
		for (int i = 1; i <= 3; ++i) { Lay(("try-wheel-" + std::to_string(i)).c_str(), "a wheel", P(0.f, 12.f * static_cast<float>(i)), "wheel"); Lay(("try-sign-" + std::to_string(i)).c_str(), "Prints", P(-80.f + 40.f * static_cast<float>(i), 20.f), "tracks"); }
		Lay("try-page", "the letter", P(-10.f, -10.f), "page");
		world.AddThing(ThingKind::Source, "try-stone", "A cold stone", Region::OchreExpanse, P(-40.f, 60.f), 0.f, GetElement(Element::Fire).id);
		const auto Folk = [this](const char* id, const char* name, const Vec3& at) { world.AddThing(ThingKind::Resident, id, name, Region::OchreExpanse, at, 180.f, "..."); };
		Folk("try-keeper", "The well keeper", P(2.f, 2.f)); Folk("try-walker", "A driver", P(-60.f, 0.f)); Folk("try-child", "A child", P(20.f, 30.f)); Folk("try-guest", "A lamp seller", P(20.f, 36.f)); Folk("try-owner", "The owner of a well", P(-30.f, 50.f));
		const auto Wait = [this](const char* id, const Vec3& at, std::vector<Foe> foes) { Encounter e; e.id = e.name = id; e.region = Region::OchreExpanse; e.pos = at; e.foes = std::move(foes); world.encounters.push_back(e); };
		Wait("try-ambush", P(17.f, 9.f), {Foe::Watchman, Foe::Watchman}); Wait("try-quarry", P(75.f, 20.f), {Foe::Hound});
		Wait("try-pack", P(-60.f, -40.f), {Foe::Hound, Foe::Hound}); Wait("try-thieves", P(60.f, -40.f), {Foe::Watchman}); Wait("try-pilgrims", P(60.f, 50.f), {Foe::Dummy});
		// A bed of reeds to lie down in. The game counts them when it is set up.
		Placement bed; bed.piece = Piece::Reeds; bed.pos = P(-40.f, -30.f); world.items.push_back(bed);
		std::string error; CHECK(g.Setup(&world, &world, ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), error));
		g.quests.more.push_back(Bench);
		Fresh();
	}
	void Fresh() { Chapter::Fresh(P(-40.f, -20.f)); }
	/** What every step owes the player: a line in the journal, and a place on the map and the compass. */
	void Shown(const char* quest) { CHECKM(Marked(quest), "%s: line '%s', %zu markers", quest, g.quests.Line(quest).c_str(), g.quests.Markers(quest).size()); }
};

void Carrying(Try& r)
{
	Game& g = r.g;
	r.Begin("try-carry"); r.Shown("try-carry");
	const Vec3 jar = r.world.FindThing("try-jar")->pos;
	const auto Pace = [&] { r.Teleport(P(-60.f, -20.f)); r.Run(0.3f); const Vec3 a = g.stride.pos; for (int i = 0; i < 180; ++i) { Pad p; p.move = {1.f, 0.f, 0.f}; p.sprint = true; r.Tick(p); } return Dist2D(a, g.stride.pos) / 3.f; };
	const float empty = Pace();
	CHECK(r.Touch("try-jar", Verb::Lift) && g.quests.hands == "try-jar");
	const float full = Pace();
	CHECKM(full < empty * 0.55f && full > 200.f && g.quests.hands == "try-jar", "%.0f cm/s with the jar and %.0f without", full, empty);
	// Seen in his hands, and nowhere else. Both of them are at it, and not where they hang when he carries nothing.
	const auto Pose = [&](Cast& c) { r.Run(0.5f); for (int i = 0; i < 90; ++i) { r.Tick(); c.Tick(1.f / 60.f, g); } return c.Find(Cast::kHeroKey); };
	const auto Ahead = [&](const Body* b, Joint j) { return b ? Dot(b->anim.World(j).pos - g.stride.pos, YawDir(g.stride.yaw)) : -1e9f; };
	Cast c; const Body* b = Pose(c); Vec3 item; int n = 0;
	for (const Model& m : c.models) { if (m.key >= Cast::kGhostKey - 480000 && m.key < Cast::kGhostKey - 479990) { item = m.pos; ++n; } }
	const float left = Ahead(b, Joint::HandL), right = Ahead(b, Joint::HandR);
	CHECKM(n > 0 && b && b->pose.bears && !g.ThingShown(static_cast<size_t>(r.world.ThingIndex("try-jar"))), "%d pieces in his hands", n);
	CHECKM(b && Dist2D(item, b->anim.World(Joint::HandL).pos) < 45.f && Dist2D(item, b->anim.World(Joint::HandR).pos) < 45.f && left > 18.f && right > 18.f, "his hands are %.0f and %.0f cm ahead of him, and it is %.0f cm from the left one", left, right, b ? Dist2D(item, b->anim.World(Joint::HandL).pos) : -1.f);
	const Vec3 there = g.quests.Markers("try-carry")[0]; CHECK(Dist2D(there, r.world.FindThing("try-table")->pos) < 50.f);
	// Set down on the way, and still there after a reload.
	CHECK(r.Press(Verb::Drop) && g.quests.hands.empty()); r.Run(0.2f);
	{ Cast e; const Body* o = Pose(e); CHECKM(o && !o->pose.bears && std::max(Ahead(o, Joint::HandL), Ahead(o, Joint::HandR)) < std::min(left, right), "empty, they are %.0f and %.0f cm ahead", Ahead(o, Joint::HandL), Ahead(o, Joint::HandR)); }
	const Vec3 lies = r.world.FindThing("try-jar")->pos;
	CHECKM(Dist2D(lies, g.stride.pos) < 150.f && Dist2D(lies, jar) > 1000.f && r.Reload() && Dist2D(r.world.FindThing("try-jar")->pos, lies) < 20.f && Dist2D(g.quests.Markers("try-carry")[0], lies) < 20.f, "%s", "the jar does not lie where he left it");
	// Both of them set down in two places are both still there, and the one that breaks does not take the other along.
	CHECK(r.Touch("try-box", Verb::Lift)); r.Teleport(P(-50.f, 25.f)); r.Run(0.3f); CHECK(r.Press(Verb::Drop)); r.Run(0.2f); const Vec3 other = r.world.FindThing("try-box")->pos;
	CHECKM(Dist2D(other, P(-50.f, 25.f)) < 150.f && r.Reload() && Dist2D(r.world.FindThing("try-box")->pos, other) < 20.f && Dist2D(r.world.FindThing("try-jar")->pos, lies) < 20.f, "%s", "of two things only one lies where he left it");
	// A hard fall breaks it, and there is another where it stood.
	CHECK(r.Touch("try-jar", Verb::Lift)); r.said.clear();
	r.Teleport(g.stride.pos + Vec3(0.f, 0.f, 1500.f)); r.Run(2.5f);
	CHECKM(g.quests.hands.empty() && r.Told("In pieces") && Dist2D(r.world.FindThing("try-jar")->pos, jar) < 20.f && r.Got("try-carry") == 0, "%s", "the fall does not break it");
	CHECK(g.phase == Phase::Play && r.Reload() && Dist2D(r.world.FindThing("try-box")->pos, other) < 20.f);
	CHECKM(Dist2D(r.world.FindThing("try-jar")->pos, jar) < 20.f, "%s", "after a load the new one lies where the broken one was set down");
	// The saddle: it is put down, not dropped.
	CHECK(r.Touch("try-jar", Verb::Lift)); r.said.clear();
	for (int k = 0; k < 4 && !g.Riding(); ++k) { Pad p; p.mount = true; r.Tick(p); r.Run(2.f); if (g.steed.Out() && !g.Riding()) { r.Go(g.steed.pos, 6.f, [&] { return g.steed.Near(g.stride.pos); }); } }
	CHECKM(g.Riding() && g.quests.hands.empty() && !r.Told("In pieces"), "%s", "both hands are full, and he rides"); { Pad p; p.mount = true; r.Tick(p); r.Run(1.f); }
	// From the saddle he gets down to take it. A thing to carry is nothing that can be used from up there.
	CHECK(r.Touch("try-jar", Verb::Lift) && r.Press(Verb::Drop)); r.Run(0.3f); { Pad p; for (int k = 0; k < 4 && !g.Riding(); ++k) { p.mount = true; r.Tick(p); r.Run(2.f); if (g.steed.Out() && !g.Riding()) { r.Go(g.steed.pos, 6.f, [&] { return g.steed.Near(g.stride.pos); }); } } }
	{ const Vec3 it = r.world.FindThing("try-jar")->pos; r.Go(it, 20.f, [&] { return Dist2D(g.stride.pos, it) < 170.f; }, 0.4f); r.Run(0.5f); } CHECKM(g.Riding() && g.prompt.verb == Verb::Lift, "in the saddle the prompt is '%s'", g.prompt.text.c_str());
	CHECK(r.Press(Verb::Lift)); r.Run(0.5f); CHECK(!g.Riding() && g.quests.hands == "try-jar");
	// No short cut over the map with it, and none back to a guardian.
	g.prog.shrines.insert("shrine-ochre"); g.prog.AwardBoss(Boss::Bellkeeper); g.prog.wardrobe.claims.insert("boss-bellkeeper");
	for (int k = 0; k < 2; ++k)
	{
		if (g.quests.hands.empty()) { CHECK(r.Touch("try-jar", Verb::Lift)); r.Run(0.2f); } const Vec3 from = g.stride.pos;
		CHECK(k ? g.Rematch(Boss::Bellkeeper) : g.Travel("shrine-ochre")); r.Run(0.5f);
		CHECKM(Dist2D(from, g.stride.pos) > 10000.f && g.quests.hands.empty() && Dist2D(r.world.FindThing("try-jar")->pos, from) < 500.f, "%.0f m away, with '%s' in his hands", Dist2D(from, g.stride.pos) / 100, g.quests.hands.c_str());
	}
	// One blow is enough.
	r.Teleport(P(-40.f, -20.f)); r.Run(0.5f);
	CHECK(r.Touch("try-jar", Verb::Lift)); r.said.clear();
	{ r.d.invincible = false; const int foe = r.d.AddFoe(Foe::Watchman, g.stride.pos + Vec3(200.f, 0.f, 0.f), 180.f, 900, 1.f); for (int i = 0; i < 60 * 20 && !g.quests.hands.empty(); ++i) { r.Tick(); } CHECKM(g.quests.hands.empty() && r.Told("In pieces") && Dist2D(r.world.FindThing("try-jar")->pos, jar) < 20.f, "%s", "a blow does not break it"); if (Fighter* f = r.d.Find(foe)) { f->hp = 0.f; } r.d.ClearFoes(900); r.d.invincible = true; r.Run(6.f); }
	// Over deep water it is not lost, and does not lie on the bottom.
	CHECK(r.Touch("try-jar", Verb::Lift)); { Vec3 sea; for (float e = 0.f; e < 3000.f && Len2D(sea) < 1.f; e += 20.f) { if (World::Height(0.f, 14000.f + e * 100.f) < -600.f) { sea = {0.f, 14000.f + e * 100.f, 0.f}; } } r.Teleport(sea); }
	r.Run(1.f); CHECK(g.stride.gait == Gait::Swim && g.quests.hands == "try-jar"); r.said.clear();
	CHECK(r.Press(Verb::Drop)); r.Run(0.2f); CHECKM(r.Told("carried it back") && Dist2D(r.world.FindThing("try-jar")->pos, jar) < 20.f, "%s", "it is at the bottom of the strait"); r.Teleport(P(-40.f, -20.f)); r.Run(1.f);
	// On foot with the stick, all the way.
	CHECK(r.Touch("try-jar", Verb::Lift) && r.Go(r.world.FindThing("try-table")->pos, 40.f, [&] { return g.prompt.verb == Verb::Place; }) && r.Press(Verb::Place));
	r.Run(0.2f); CHECKM(r.Got("try-carry") == 1 && r.Reload() && r.Got("try-carry") == 1 && !g.ThingShown(static_cast<size_t>(r.world.ThingIndex("try-jar"))), "%d on the table", r.Got("try-carry"));
	CHECK(g.quests.Line("try-carry").find("(1/2)") != std::string::npos);
	CHECK(r.Touch("try-box", Verb::Lift));
	r.Teleport(r.world.FindThing("try-table")->pos + Vec3(150.f, 0.f, 0.f)); CHECK(r.Press(Verb::Place)); r.Run(0.2f);
	CHECK(g.quests.Current("try-carry") && g.quests.Current("try-carry")->id == "after");
	// Given to a person, and he has something to say about it.
	r.Fresh(); r.Begin("try-gift"); CHECK(r.Touch("try-box", Verb::Lift)); r.said.clear();
	r.Teleport(r.world.FindThing("try-keeper")->pos + Vec3(120.f, 0.f, 0.f)); CHECK(r.Press(Verb::Place)); r.Run(0.2f); CHECK(g.quests.Done("try-gift") && r.Told("It rattles"));
	// No wall with full hands. A house in Crownreach that he climbs without is the measure.
	const auto Climbs = [&](const Vec3& from, const Vec3& way) { r.Teleport(from, DirYaw(way)); r.Run(0.2f); bool up = false; for (int i = 0; i < 150; ++i) { Pad p; p.move = way; p.jump = i % 40 == 20; p.jumpHeld = true; r.Tick(p); up = up || g.stride.gait == Gait::Climb || g.stride.gait == Gait::Ledge || g.stride.gait == Gait::Mantle; } return up; };
	r.Fresh(); r.Begin("try-gift"); int walls = 0;
	for (float north = -100.f; north < 100.f && walls < 2; north += 20.f)
	{
		for (const float side : {90.f, -90.f})
		{
			const Vec3 from = OnLand(north, 0.f), way = YawDir(side);
			if (!r.world.Ray(from + Vec3(0.f, 0.f, 120.f), from + way * 1200.f + Vec3(0.f, 0.f, 120.f)).hit || !Climbs(from, way)) { continue; }
			++walls; r.Teleport(P(-40.f, -20.f)); CHECK(r.Touch("try-box", Verb::Lift)); const bool up = Climbs(from, way);
			CHECKM(!up && g.quests.hands == "try-box", "with the box he %s at %.0f m", up ? "climbs" : "does not climb, but has lost it", north); r.Teleport(P(-40.f, -20.f)); r.Run(0.2f); r.Press(Verb::Drop); r.Run(0.2f);
		}
	}
	CHECKM(walls > 0, "%s", "no wall to try it on");
	std::printf("  %.0f cm/s with full hands, %.0f without. %d walls\n", full, empty, walls);
}

void Ordering(Try& r)
{
	Game& g = r.g;
	r.Begin("try-order"); r.Shown("try-order");
	CHECK(r.Touch("try-wheel-1", Verb::Use) && r.Got("try-order") == 1); r.said.clear();
	CHECK(r.Touch("try-wheel-3", Verb::Use)); r.Run(0.2f); CHECKM(r.Got("try-order") == 0 && r.Told("fall back"), "%d after a wrong one", r.Got("try-order"));
	CHECK(r.Touch("try-wheel-1", Verb::Use) && r.Touch("try-wheel-2", Verb::Use) && r.Reload() && r.Got("try-order") == 2);
	// The letter somebody has set down beside a wheel hides the wheel only from the side where it lies.
	r.Begin("try-letter"); const Vec3 wheel = r.world.FindThing("try-wheel-3")->pos;
	CHECK(r.Touch("try-page", Verb::Lift)); r.Teleport(wheel + Vec3(-160.f, 0.f, 0.f), 0.f); r.Run(0.2f); CHECK(r.Press(Verb::Drop)); r.Run(0.3f);
	const Vec3 page = r.world.FindThing("try-page")->pos;
	r.Teleport(wheel + Vec3(80.f, 0.f, 0.f)); r.Run(0.3f); CHECKM(g.prompt.verb == Verb::Use, "at the wheel the prompt is '%s', and the letter lies %.0f cm away", g.prompt.text.c_str(), Dist2D(page, g.stride.pos));
	r.Teleport(wheel + Vec3(20.f, 0.f, 0.f)); r.Run(0.3f); CHECKM(Dist2D(page, g.stride.pos) < 228.f && g.prompt.verb == Verb::Use, "on the wheel the prompt is '%s', and the letter lies %.0f cm away", g.prompt.text.c_str(), Dist2D(page, g.stride.pos));
	r.Teleport(page); r.Run(0.3f); CHECKM(g.prompt.verb == Verb::Lift, "on the letter the prompt is '%s'", g.prompt.text.c_str());
	CHECK(r.Touch("try-wheel-3", Verb::Use) && g.quests.Done("try-order"));
}

void Escorting(Try& r)
{
	Game& g = r.g;
	r.Begin("try-escort"); r.Shown("try-escort");
	const auto Him = [&] { return r.world.FindThing("try-walker")->pos; };
	const auto Along = [&] { return g.quests.State("try-escort")->along; };
	const auto Beside = [&](float seconds, const std::function<bool()>& until) { for (float t = 0.f; t < seconds; t += 1.f / 60.f) { if (until()) { return true; } Pad p; const Vec3 off = Flat(Him() + Vec3(-300.f, 200.f, 0.f) - g.stride.pos); if (Len(off) > 150.f) { p.move = Norm(off) * (Len(off) > 500.f ? 1.f : 0.5f); } r.Tick(p); } return until(); };
	// Far away he waits, however long it takes.
	r.Teleport(P(-60.f, 40.f)); r.Run(0.3f); const Vec3 first = Him(); r.Run(6.f);
	CHECKM(Dist2D(first, Him()) < 30.f, "he has gone %.0f cm on his own", Dist2D(first, Him()));
	r.Teleport(P(-60.f, 3.f));
	const float t0 = r.time;
	CHECKM(Beside(40.f, [&] { return Along() >= 2; }), "he comes as far as milestone %d", Along());
	const float speed = 6000.f / (r.time - t0);
	CHECKM(Dist2D(g.quests.Markers("try-escort")[0], Him()) < 100.f, "%s", "the marker is not where he is");
	// The cart rolls behind him, and he is drawn walking.
	{ r.Tick(); Cast c; c.Tick(1.f / 60.f, g); bool cart = false; for (const Model& m : c.models) { cart = cart || (m.mesh == static_cast<int>(Piece::Cart) && !m.gear && Dist2D(m.pos, Him()) < 500.f); } CHECK(cart && c.Find(Cast::kThingKey + r.world.ThingIndex("try-walker"))); }
	// Taken up again in the middle: from the last milestone, not from the beginning.
	CHECKM(r.Crash() && Along() == 2, "the last save has him at milestone %d", Along());
	CHECK(r.Reload() && Along() == 2); r.Run(0.3f); CHECKM(Dist2D(Him(), P(0.f, 0.f)) < 400.f, "after a reload he stands at (%.1f, %.1f)", Him().x / 100 + 1200.f, Him().y / 100 - 2880.f);
	// Ren falls beside him on the way. Whoever comes back finds him at the milestone, and not standing where he was seen last with nothing more to say.
	r.Teleport(P(-3.f, 3.f)); { const int foe = r.d.AddFoe(Foe::Watchman, P(-9.f, 3.f), 0.f, 900, 1.f); CHECK(Beside(10.f, [&] { return Dist2D(Him(), P(0.f, 0.f)) > 250.f; })); r.d.invincible = false; for (int i = 0; i < 60 * 60 && g.phase == Phase::Play; ++i) { g.duel.hero.hp = std::min(g.duel.hero.hp, 0.5f); r.Tick(); if (Fighter* f = r.d.Find(foe)) { f->hp = 50.f; } } }
	{ const float off = Dist2D(Him(), P(0.f, 0.f)); for (int i = 0; i < 600 && g.phase == Phase::Dead; ++i) { r.Tick(); } r.d.invincible = true; r.Tick(); r.Tick(); CHECKM(off > 200.f && Along() == 2 && Dist2D(Him(), P(0.f, 0.f)) < 60.f && Dist2D(Him(), g.quests.Markers("try-escort")[0]) < 60.f, "he was seen %.1f m from the milestone, and now %.1f m", off / 100, Dist2D(Him(), P(0.f, 0.f)) / 100); }
	// Two men behind a rise want the cart. Nobody helps him, so he runs, is hurt, and goes back, and the quest stays.
	r.said.clear();
	r.Teleport(P(-3.f, 3.f));
	bool ran = false; float worst = 100.f;
	for (int i = 0; i < 60 * 90 && !r.Told("last milestone"); ++i) { r.Tick(); for (const Ally& a : g.duel.allies) { if (a.hunted) { worst = std::min(worst, a.hp); } } ran = ran || Dist2D(Him(), P(0.f, 0.f)) > 500.f; if (i < 60 * 8) { Pad p; p.move = Norm(Flat(Him() + Vec3(-300.f, 200.f, 0.f) - g.stride.pos)) * 0.5f; r.Tick(p); } }
	CHECKM(r.Told("last milestone") && ran && worst < 60.f, "nobody hurts him: %.0f left", worst);
	CHECK(g.quests.Active("try-escort") && Along() == 2);
	for (int i = 0; i < 600; ++i) { r.Tick(); if (Dist2D(Him(), P(0.f, 0.f)) < 300.f) { break; } }
	// They came for him. When Ren lies in the reeds and nobody can see Ren, they do not go and look, but stay with him.
	const auto Upon = [&] { bool one = false; for (const Fighter& f : g.duel.foes) { one = one || (f.Alive() && f.aware && f.encounter >= 0 && Dist2D(f.pos, Him()) < 900.f); } return one; };
	r.Teleport(P(-3.f, 3.f)); r.Run(1.f); r.said.clear(); CHECK(Beside(30.f, Upon));
	r.Teleport(P(-40.f, -30.f)); r.Run(0.3f); { Pad p; p.slide = true; r.Tick(p); } r.Run(0.5f); CHECK(g.covered);
	const float alone = r.time; for (int i = 0; i < 60 * 25 && !r.Told("last milestone"); ++i) { r.Tick(); }
	CHECKM(r.Told("last milestone") && g.covered, "for %.0f s they leave him alone", r.time - alone);
	r.Teleport(P(0.f, 3.f)); for (int i = 0; i < 600; ++i) { r.Tick(); if (Dist2D(Him(), P(0.f, 0.f)) < 300.f) { break; } }
	// This time Ren does something about it.
	CHECK(r.Out("try-ambush") == 2 || (r.Teleport(P(0.f, 3.f)), r.Run(1.f), true));
	const auto Fought = [&] { if (r.Foes()) { r.Weaken(); r.Fight(); } return g.quests.Done("try-escort"); };
	CHECKM(Beside(120.f, Fought), "he does not arrive: milestone %d, %d in his way", Along(), r.Out("try-ambush"));
	CHECK(g.duel.allies.empty() && r.Reload() && g.quests.Done("try-escort"));
	// The same two men may be wanted by another quest as well.
	CHECK(g.quests.Held("try-ambush")); r.Begin("try-again"); CHECK(g.quests.Held("try-ambush") && r.Touch("try-sign-1", Verb::Use) && !g.quests.Held("try-ambush"));
	// They come for the quest, and go with it.
	r.Teleport(P(-30.f, 9.f)); r.Run(1.f); const int here = r.Out("try-ambush"); g.prog.quests.erase("try-again"); r.Run(1.f); CHECKM(here == 2 && r.Out("try-ambush") == 0, "%d wait by the road, and %d of them with nobody left to wait for", here, r.Out("try-ambush"));
	// What hurt him heals on the road, and no corner holds him for ever.
	r.Fresh(); r.Begin("try-corner"); r.Teleport(OnLand(225.f, 822.f)); r.Run(0.3f);
	for (Ally& a : g.duel.allies) { a.hp = 40.f; }
	float t1 = 0.f, health = 0.f; for (; t1 < 90.f && g.quests.Active("try-corner"); t1 += 1.f / 60.f) { g.stride.pos = Him() + Vec3(-160.f, 0.f, 10.f); g.stride.vel = {}; g.placed = true; r.Tick(); for (const Ally& a : g.duel.allies) { if (a.hunted) { health = a.hp; } } }
	CHECKM(g.quests.Done("try-corner") && t1 < 60.f, "after %.0f s he stands %.1f m from the shrine", t1, Dist2D(Him(), OnLand(250.f, 900.f)) / 100); CHECKM(health > 90.f, "he arrives with %.0f of 100", health);
	std::printf("  the corner takes him %.0f s\n", t1);
	std::printf("  he walks %.0f cm/s, and was down to %.0f of 100 before he ran\n", speed, worst);
}

void Hunting(Try& r)
{
	Game& g = r.g;
	r.Begin("try-hunt"); r.Shown("try-hunt");
	// The quarry is not there before its last sign has been read, and no sign before the one that points to it.
	r.Teleport(P(70.f, 10.f)); r.Run(1.f); CHECK(r.Out("try-quarry") == 0);
	const auto Seen = [&](const char* id) { return g.ThingShown(static_cast<size_t>(r.world.ThingIndex(id))); };
	CHECK(Seen("try-sign-1") && !Seen("try-sign-2") && !Seen("try-sign-3"));
	CHECK(g.prints.empty() && r.Touch("try-sign-1", Verb::Use)); r.Run(1.f);
	int towards = 0; const Vec3 a = r.world.FindThing("try-sign-1")->pos, b = r.world.FindThing("try-sign-2")->pos;
	for (const Vec3& p : g.prints) { towards += Dist2D(p, a) < 3600.f && Dist2D(p, b) < Dist2D(a, b) ? 1 : 0; }
	CHECKM(towards >= 5 && Seen("try-sign-2") && Dist2D(g.quests.Markers("try-hunt")[0], a) < 100.f, "%d prints lead on", towards);
	CHECK(r.Reload() && r.Got("try-hunt") == 1 && Seen("try-sign-2"));
	CHECK(r.Touch("try-sign-2", Verb::Use) && r.Touch("try-sign-3", Verb::Use) && r.Got("try-hunt") == 3);
	r.Teleport(P(55.f, 20.f)); r.Run(0.6f); CHECK(r.Out("try-quarry") == 1 && Dist2D(g.quests.Markers("try-hunt")[0], P(75.f, 20.f)) < 100.f);
	// Beaten by it, he finds everything he knew still known, and the quarry where it was.
	r.d.invincible = false; g.duel.hero.hp = 0.5f; for (int i = 0; i < 60 * 30 && g.phase == Phase::Play; ++i) { Pad p; p.move = Norm(Flat(P(75.f, 20.f) - g.stride.pos)); r.Tick(p); g.duel.hero.hp = std::min(g.duel.hero.hp, 0.5f); }
	CHECK(g.phase == Phase::Dead); r.Run(6.f); r.d.invincible = true;
	CHECK(g.phase == Phase::Play && r.Got("try-hunt") == 3 && g.quests.Active("try-hunt"));
	r.Teleport(P(55.f, 20.f)); r.Run(0.6f); CHECK(r.Out("try-quarry") == 1);
	r.Weaken(); for (int i = 0; i < 60 * 60 && !g.quests.Done("try-hunt"); ++i) { r.Weaken(); r.Fight(); }
	CHECK(g.quests.Done("try-hunt"));
}

void Defending(Try& r)
{
	Game& g = r.g;
	r.Begin("try-defend"); r.Shown("try-defend");
	const auto Alive = [&] { int n = 0; for (const Fighter& f : g.duel.foes) { n += f.Alive() && f.encounter < 0 ? 1 : 0; } return n; };   // the pack beyond the well minds its own business
	r.Run(5.f); CHECK(Alive() == 0);                             // nobody comes before he is there
	const auto Wave = [&](int n) { for (int i = 0; i < 60 * 90 && r.Got("try-defend") < n && g.quests.Active("try-defend"); ++i) { r.Weaken(); if (Alive()) { r.Fight(); } else { r.Tick(); } } };
	r.Teleport(P(3.f, 0.f)); r.Run(4.f); CHECKM(Alive() == 2 && r.Told("They are coming"), "%d come", Alive());
	Wave(1); CHECK(r.Got("try-defend") == 1 && g.quests.Line("try-defend").find("(1/3)") != std::string::npos);
	// Walking away gives it up, but not the wave that is won.
	r.said.clear(); r.Teleport(P(60.f, 0.f)); r.Run(8.f);
	CHECKM(r.Told("lost for now") && Alive() == 0 && r.Got("try-defend") == 1, "%d waves kept, %d still there", r.Got("try-defend"), Alive());
	r.Teleport(P(3.f, 0.f)); r.Run(4.f); CHECK(Alive() == 2 && r.Reload() && r.Got("try-defend") == 1);
	r.Teleport(P(3.f, 0.f)); r.Run(4.f); CHECKM(Alive() == 2, "%d come after a reload", Alive());
	// Travelling away and back in the middle of a wave beats nobody.
	r.Teleport(P(5.f, 0.f)); r.Run(4.f); CHECKM(Alive() == 2 && r.Got("try-defend") == 1, "%d waves are won by travelling", r.Got("try-defend"));
	// The keeper has to live. When nobody stands in front of him, he does not.
	r.said.clear(); r.Teleport(P(28.f, 0.f)); const float left = r.time;
	const int other = r.d.AddFoe(Foe::Dummy, P(50.f, 50.f), 0.f, 900, 1.f);   // somebody who has nothing to do with it, and is still there when it is over
	int upon = 0; for (int i = 0; i < 60 * 150 && !r.Told("lost for now"); ++i) { for (Fighter& f : r.d.foes) { f.hp = std::max(f.hp, 50.f); } r.Tick(); if (i == 60 * 15) { for (const Fighter& f : g.duel.foes) { upon += f.encounter < 0 && Dist2D(f.pos, P(2.f, 2.f)) < 600.f ? 1 : 0; } } }
	CHECKM(upon == 2, "%d of two are after the keeper, and Ren stands nearer to them", upon);
	CHECKM(r.Told("lost for now") && r.Got("try-defend") == 1 && Alive() == 0, "%s", "the keeper cannot be hurt"); CHECK(r.d.Find(other)); const float lasts = r.time - left;
	CHECKM(lasts > 20.f && lasts < 60.f, "alone the keeper lasts %.0f s", lasts);
	r.Teleport(P(3.f, 0.f)); r.Run(4.f); Wave(2); CHECK(r.Got("try-defend") == 2);
	// Beaten himself, he finds two waves won and the third still to come, and it is told to him again.
	r.Run(4.f); CHECK(Alive() == 2); r.d.invincible = false; for (int i = 0; i < 60 * 60 && g.phase == Phase::Play; ++i) { g.duel.hero.hp = std::min(g.duel.hero.hp, 0.5f); r.Tick(); }
	CHECK(g.phase == Phase::Dead); for (int i = 0; i < 600 && g.phase == Phase::Dead; ++i) { r.said.clear(); r.Tick(); }
	r.d.invincible = true; CHECK(g.phase == Phase::Play && Alive() == 0 && r.Got("try-defend") == 2);
	r.Teleport(P(3.f, 0.f)); r.Run(4.f); CHECKM(Alive() == 2 && r.Told("They are coming"), "%d come after his death", Alive());
	Wave(3); r.Run(0.5f); CHECKM(g.quests.Done("try-defend") && g.duel.allies.empty(), "%d waves, and it is not over", r.Got("try-defend"));
	std::printf("  alone the keeper lasts %.0f s\n", lasts);
}

void Herding(Try& r)
{
	Game& g = r.g;
	r.Begin("try-herd"); r.Shown("try-herd");
	const Vec3 pen = P(60.f, 0.f), grass = P(-60.f, 0.f);
	const auto Mid = [&] { Vec3 m; int n = 0; for (const Game::Extra& e : g.extras) { if (e.mule >= 0 && Dist2D(e.pos, pen) > 900.f) { m += e.pos; ++n; } } return n ? m * (1.f / static_cast<float>(n)) : pen; };
	const auto Mount = [&] { for (int k = 0; k < 5 && !g.Riding(); ++k) { if (!g.steed.Near(g.stride.pos)) { Pad p; p.mount = true; r.Tick(p); r.Run(3.f); r.Go(g.steed.pos, 6.f, [&] { return g.steed.Near(g.stride.pos); }); } Pad p; p.mount = true; r.Tick(p); r.Run(1.f); } return g.Riding(); };
	/** Behind them, seen from the pen, and then slowly forward. */
	const auto Drive = [&](float seconds, const std::function<bool()>& until)
	{
		for (float t = 0.f; t < seconds && !until(); t += 1.f / 60.f)
		{
			const Vec3 mid = Mid(), way = Norm(Flat(pen - mid)), me = g.stride.pos;
			const float behind = -Dot(me - mid, way), side = Dot(me - mid, YawRight(DirYaw(way)));
			Vec3 to = mid - way * 800.f;
			if (behind < 300.f) { to = mid - way * 1300.f + YawRight(DirYaw(way)) * (side > 0.f ? 1700.f : -1700.f); }
			Pad p; const Vec3 off = Flat(to - me); p.move = Norm(off) * Clamp(Len(off) / 700.f, 0.25f, 1.f); r.Tick(p);
		}
		return until();
	};
	r.Teleport(P(-75.f, 5.f)); r.Run(0.5f);
	CHECKM(g.extras.size() == 5 && Dist2D(Mid(), grass) < 900.f, "%zu mules", g.extras.size());
	{ Cast c; c.Tick(1.f / 60.f, g); int n = 0; for (const auto& b : c.bodies) { n += b->steed && b->seen ? 1 : 0; } CHECKM(n >= 5, "%d of them are seen", n); }
	// On foot they hardly mind him. That is what the saddle is for.
	const Vec3 was = Mid(); r.Go(Mid(), 10.f, [] { return false; }, 0.6f); const float foot = Dist2D(was, Mid()); CHECKM(foot < 900.f, "on foot he moves them %.0f cm in ten seconds", foot);
	CHECK(Mount());
	CHECKM(Drive(60.f, [&] { return Dist2D(Mid(), pen) < 7000.f; }), "after a minute they are still %.0f m from the pen", Dist2D(Mid(), pen) / 100);
	const Vec3 half = Mid();
	CHECK(r.Reload()); r.Run(0.3f); CHECKM(g.extras.size() == 5 && Dist2D(Mid(), half) < 900.f, "after a reload they stand %.0f m from where they were", Dist2D(Mid(), half) / 100);
	// Left alone they go home, which is the grass and not the pen.
	r.said.clear(); r.Teleport(P(-1.f, 0.f) + Vec3(0.f, 20000.f, 0.f)); r.Run(14.f);
	CHECK(r.Told("gone back to the grass") && g.quests.Active("try-herd"));
	r.Teleport(P(-75.f, 5.f)); r.Run(0.5f); CHECKM(Dist2D(Mid(), grass) < 900.f, "%s", "they are not where they came from");
	CHECK(Mount());
	const float t0 = r.time;
	const bool some = Drive(150.f, [&] { return r.Got("try-herd") >= 2; }); CHECKM(some, "%d in the pen", r.Got("try-herd"));
	const int in_ = r.Got("try-herd"); CHECK(r.Reload() && (in_ <= r.Got("try-herd") || g.quests.Done("try-herd")));
	if (!g.quests.Done("try-herd")) { r.Teleport(Mid() + Norm(Flat(Mid() - pen)) * 1200.f); r.Run(0.3f); CHECK(Mount()); CHECKM(Drive(150.f, [&] { return g.quests.Done("try-herd"); }), "%d in the pen", r.Got("try-herd")); }
	const float all = r.time - t0;
	// Whoever is in stays in: one that has been pushed out walks back by himself.
	r.Fresh(); r.Begin("try-herd"); g.quests.State("try-herd")->got.insert("head-0"); CHECK(r.Reload()); r.Teleport(P(-90.f, -60.f)); r.Run(0.2f);
	{ QuestRun& run = g.quests.runs["try-herd"]; CHECK(run.pos.size() == 5 && Dist2D(run.pos[0], pen) < 900.f); run.pos[0] = pen + Vec3(1800.f, 0.f, 0.f); r.Run(12.f); CHECKM(Dist2D(run.pos[0], pen) < 900.f && r.Got("try-herd") == 1, "he stands %.0f cm from the middle of the pen", Dist2D(run.pos[0], pen)); }
	std::printf("  %.0f s from the grass to the pen, %d mules in at the reload. On foot they moved %.0f cm in ten seconds\n", all, in_, foot);
}

void Waiting(Try& r)
{
	Game& g = r.g;
	for (const char* until : {"low-tide", "high-tide", "dusk", "night", "dawn", "calm", "wind"})
	{
		const std::string quest = std::string("try-wait-") + until, u = until;
		r.Fresh();
		// First a moment at which it is not so yet.
		g.SetHour(u == "dusk" || u == "night" ? 12.f : u == "dawn" ? 23.f : 12.f);
		if (u == "low-tide") { for (int i = 0; i < 60 * 600 && !g.tideHigh; ++i) { r.Tick(); } }
		const auto Blow = [&] { if (u == "calm") { for (int i = 0; i < 60 * 60 && g.quests.gust < 0.4f; ++i) { r.Tick(); } } if (u == "wind") { for (int i = 0; i < 60 * 60 && g.quests.gust > 0.04f; ++i) { r.Tick(); } } };
		Blow();
		r.Begin(quest.c_str()); r.Shown(quest.c_str());
		CHECKM(g.quests.Active(quest), "%s is over before it begins", until);
		CHECK(r.Reload()); if (u == "low-tide") { for (int i = 0; i < 60 * 600 && !g.tideHigh; ++i) { r.Tick(); } }
		// Somewhere else it can be as late as it likes.
		r.Run(1.f); CHECK(g.quests.Active(quest));
		if (u == "dusk" || u == "night" || u == "dawn") { const float was = g.Hour(); g.SetHour(u == "dusk" ? 19.f : u == "night" ? 22.f : 6.f); r.Run(0.5f); CHECKM(g.quests.Active(quest), "%s has come for him forty metres away", until); g.SetHour(was); r.Tick(); }
		// Beside the keeper there is somebody to talk to. That he could sit down here as well does not come first.
		Blow(); r.Teleport(P(2.f, 0.8f)); r.Tick(); CHECKM(g.quests.Done(quest) || g.prompt.verb == Verb::Talk, "%s: beside the keeper the prompt is '%s'", until, g.prompt.text.c_str());
		Blow(); r.Teleport(P(-3.f, 0.f)); r.Tick();
		if (g.quests.Done(quest)) { continue; }                       // it came by itself, which is allowed
		CHECKM(r.Press(Verb::Sit), "%s: he cannot sit down for it, the prompt is '%s'", until, g.prompt.text.c_str());
		const float t0 = r.time; for (int i = 0; i < 60 * 20 && !g.quests.Done(quest); ++i) { r.Tick(); }
		CHECKM(g.quests.Done(quest), "%s does not come in 20 s", until);
		std::printf("  %-9s %.1f s after he sits down\n", until, r.time - t0);
	}
}

/** What there is to see and hear on the plain. */
struct Scene { std::set<std::string> lines, goods, foes, people, stops; std::string layers, line, name; Vec3 child; };
Scene Look(Try& r)
{
	Game& g = r.g; Scene s;
	for (const char* who : {"try-keeper", "try-walker", "try-child"}) { const size_t at = r.said.size(); CHECKM(r.Touch(who, Verb::Talk), "%s does not talk", who); r.Tick(); for (size_t i = at; i < r.said.size(); ++i) { if (r.said[i].kind == NoteKind::Talk) { s.lines.insert(r.said[i].b); } } g.LeaveStall(); }
	for (const StallGood& i : g.quests.Stock("try-keeper")) { s.goods.insert(i.name + " " + std::to_string(i.price)); }
	for (const Vec3& at : {P(-60.f, -40.f), P(60.f, -40.f), P(60.f, 50.f)}) { r.Teleport(at + Vec3(0.f, 3000.f, 0.f)); r.Run(0.5f); for (const char* e : {"try-pack", "try-thieves", "try-pilgrims"}) { if (r.Out(e) > 0) { s.foes.insert(e); } } r.d.ClearFoes(-1); }
	for (const char* who : {"try-keeper", "try-walker", "try-child", "try-guest"}) { if (g.ThingShown(static_cast<size_t>(r.world.ThingIndex(who)))) { s.people.insert(who); } }
	for (const Stop& t : g.Stops()) { s.stops.insert(t.id); }
	s.layers = r.world.layers.to_string(); s.name = g.quests.Name(*r.world.FindThing("try-walker")); s.child = r.world.FindThing("try-child")->pos;
	return s;
}

void Choosing(Try& r)
{
	Game& g = r.g;
	r.Begin("try-water"); r.Shown("try-water"); CHECK(g.quests.Markers("try-water").size() == 2);
	const std::string before = g.SaveText(); std::string error;
	const Scene none = Look(r);
	Scene after[2];
	const char* const wheel[] = {"try-wheel-1", "try-wheel-2"}, * const side[] = {"market", "terraces"};
	for (int k = 0; k < 2; ++k)
	{
		CHECK(g.LoadGame(before, "", error)); r.d.invincible = true; r.Run(0.3f); r.said.clear();
		// He takes hold of the wheel and is asked. No answer, and no for an answer, leave everything as it was, and so does walking away.
		CHECK(r.Touch(wheel[k], Verb::Decide) && g.asking.choice == "try-gates" && g.asking.side == k && g.quests.Chosen("try-gates").empty());
		CHECK(r.Reload() && g.asking.choice.empty() && g.quests.Active("try-water"));
		CHECK(r.Touch(wheel[k], Verb::Decide)); g.Answer(false); r.Run(0.2f); CHECK(g.asking.choice.empty() && g.quests.Chosen("try-gates").empty() && r.world.layers.to_string() == none.layers);
		CHECK(r.Touch(wheel[k], Verb::Decide)); r.Teleport(P(-60.f, 0.f)); r.Run(0.3f); CHECK(g.asking.choice.empty());
		CHECK(r.Touch(wheel[k], Verb::Decide)); g.Answer(true); r.Run(0.3f);
		CHECKM(g.quests.Chosen("try-gates") == side[k] && g.quests.Chosen("try-gates", side[k]) && g.quests.Holds(std::string("chose:try-gates=") + side[k]) && g.quests.Done("try-water") && r.Told("The wheel turns"), "'%s' is chosen", g.quests.Chosen("try-gates").c_str());
		if (k == 1) { r.Run(2.5f); CHECKM(Dist2D(r.world.FindThing("try-child")->pos, P(20.f, 30.f)) < 100.f, "%s", "the child is gone before his eyes"); }
		// It cannot be taken back.
		CHECKM(r.Crash() && g.quests.Chosen("try-gates") == side[k], "%s", "the last save has not heard of it");
		CHECK(!r.Touch(wheel[1 - k], Verb::Decide)); g.quests.Decide("try-gates", 1 - k); CHECK(g.quests.Chosen("try-gates") == side[k]);
		CHECK(r.Reload() && g.quests.Chosen("try-gates") == side[k]);
		r.Teleport(P(-90.f, -90.f)); r.Run(1.5f);                  // nobody changes his place while he looks
		after[k] = Look(r);
	}
	const Scene &a = after[0], &b = after[1];
	const auto Same = [](const std::set<std::string>& x, const std::set<std::string>& y) { int n = 0; for (const std::string& i : x) { n += y.count(i) ? 1 : 0; } return n; };
	CHECKM(a.lines.size() == 3 && b.lines.size() == 3 && Same(a.lines, b.lines) == 0 && Same(a.lines, none.lines) == 0 && Same(b.lines, none.lines) == 0, "%zu and %zu lines, %d the same", a.lines.size(), b.lines.size(), Same(a.lines, b.lines));
	CHECKM(none.goods.empty() && a.goods.size() == 1 && b.goods.size() == 1 && a.goods != b.goods, "%zu and %zu things on the stall", a.goods.size(), b.goods.size());
	CHECKM(a.layers != b.layers && a.layers != none.layers && b.layers != none.layers, "%s", "the same layers");
	CHECKM(none.foes == std::set<std::string>({"try-pack"}) && a.foes == std::set<std::string>({"try-thieves"}) && b.foes == std::set<std::string>({"try-pack", "try-pilgrims"}), "%zu, %zu and %zu groups on the road", none.foes.size(), a.foes.size(), b.foes.size());
	CHECK(a.people.count("try-guest") && !b.people.count("try-guest") && !none.people.count("try-guest"));
	CHECK(a.stops.count("try-stop") && !b.stops.count("try-stop") && a.name != b.name && Dist2D(a.child, b.child) > 5000.f && Dist2D(b.child, P(20.f, -70.f)) < 100.f);
	// The other kind: one thing, and two people who could have it.
	for (int k = 0; k < 2; ++k)
	{
		CHECK(g.LoadGame(before, "", error)); r.Run(0.3f); r.said.clear(); r.Begin("try-letter"); r.Shown("try-letter");
		const size_t page = static_cast<size_t>(r.world.ThingIndex("try-page")); CHECKM(g.ThingShown(page), "%s", "nobody can see the letter");
		const char* const who[] = {"try-keeper", "try-walker"}, * const id[] = {"keeper", "walker"};
		CHECK(!r.Touch(who[k], Verb::Decide));                      // with empty hands there is nothing to decide
		CHECK(r.Touch("try-page", Verb::Lift) && r.Reload() && g.quests.hands.empty() && r.Touch("try-page", Verb::Lift));
		CHECK(g.quests.Markers("try-letter").size() == 2 && !g.ThingShown(page) && r.Press(Verb::Drop)); r.Run(0.2f); CHECK(g.ThingShown(page) && r.Touch("try-page", Verb::Lift)); r.Run(0.2f);
		r.Teleport(r.world.FindThing(who[k])->pos + Vec3(120.f, 0.f, 0.f)); CHECK(r.Press(Verb::Decide) && g.asking.side == k); g.Answer(true); r.Run(0.2f);
		CHECK(g.quests.Chosen("try-hand") == id[k] && g.quests.hands.empty() && g.quests.Done("try-letter") && r.Told(k ? "in his hat" : "reads it twice"));
	}
}

void Speaking(Try& r)
{
	Game& g = r.g;
	const auto Say = [&](const char* who) { const size_t at = r.said.size(); CHECK(r.Touch(who, Verb::Talk)); r.Tick(); for (size_t i = at; i < r.said.size(); ++i) { if (r.said[i].kind == NoteKind::Talk) { return r.said[i].b; } } return std::string(); };
	// Three sentences, one for each press, and only then the quest. Whoever walks away begins again.
	CHECK(Say("try-owner").rfind("You have the look", 0) == 0 && g.quests.Talking("try-owner") && !g.quests.State("try-ask"));
	CHECK(Say("try-owner").rfind("My well", 0) == 0 && Say("try-child") == "Is it always this flat?");
	CHECK(Say("try-owner").rfind("You have the look", 0) == 0 && Say("try-owner").rfind("My well", 0) == 0 && !g.quests.State("try-ask"));
	CHECK(Say("try-owner").rfind("Go and look", 0) == 0 && g.quests.Active("try-ask") && !g.quests.Talking("try-owner"));
	// In the middle of it he has a line of his own, and so has somebody who is only being told something.
	{ const std::string mid = Say("try-owner"); CHECKM(mid == "Still here? The well is that way.", "in the middle he says '%s'", mid.c_str()); }
	r.Begin("try-tell"); { const std::string told = Say("try-child"); CHECKM(told.rfind("Nothing looked back", 0) == 0 && g.quests.Done("try-tell"), "told, she says '%s'", told.c_str()); }
	r.Teleport(P(60.f, 0.f)); r.Run(0.3f); CHECK(g.quests.Done("try-ask"));
	// Afterwards two lines take turns, and at night a third one comes in between and the others are not lost.
	const std::string one = Say("try-keeper"), two = Say("try-keeper"), three = Say("try-keeper"); CHECKM(one != two && one == three, "'%s', '%s', '%s'", one.c_str(), two.c_str(), three.c_str());
	g.SetHour(23.f); std::set<std::string> night; std::string last; for (int i = 0; i < 6; ++i) { const std::string now = Say("try-keeper"); CHECK(now != last); last = now; night.insert(now); }
	CHECKM(night.size() == 3, "%zu lines at night", night.size());
}

/** What a chapter can leave in a place without a line of code of its own. */
void Staying(Try& r)
{
	Game& g = r.g;
	const Layer first = LayerOf(Region::CedarVale, 0), last = LayerOf(Region::CedarVale, 7);
	CHECK(static_cast<int>(LayerOf(Region::StillwaterReach, kOwn - 1)) == kLayers - 1 && std::string(LayerName(last)) == "CedarVale7");
	{ std::set<std::string> names; bool plain = true; for (int i = 0; i < kLayers; ++i) { const std::string n = LayerName(static_cast<Layer>(i)); names.insert(n); plain = plain && n.find('_') == std::string::npos; } CHECK(plain && static_cast<int>(names.size()) == kLayers); }
	const auto On = [&](Layer l) { return r.world.layers.test(static_cast<size_t>(l)); };
	const auto Beats = [&] { int n = 0; for (int i = 0; i < 60 * 12; ++i) { r.Tick(); for (const Event& e : g.events) { n += e.type == Ev::PropHit && std::string(e.tag) == "place" && e.a == FindSound("winch") && Hear(e, g.duel).sound == FindSound("winch") ? 1 : 0; } } return n; };
	Cast c; const auto Angle = [&](int i) { for (const Model& m : c.models) { if (m.key == Cast::kGhostKey - 490000 - (static_cast<int>(g.quests.folk.wheels.size()) - 2 + i)) { return i ? m.rot.yaw : m.rot.roll; } } return -999.f; };
	const auto Turned = [&](int i) { c.Tick(1.f / 60.f, g); const float a = Angle(i); for (int k = 0; k < 30; ++k) { r.Tick(); c.Tick(1.f / 60.f, g); } return a < -900.f ? -999.f : Wrap180(Angle(i) - a); };
	r.Teleport(P(0.f, -8.f)); r.Tick();
	CHECK(On(first) && !On(last) && Beats() == 0);
	{ const float still = Turned(0), goes = Turned(1); CHECKM(still == 0.f && std::fabs(goes - 22.5f) < 1.f, "the wheels turn %.1f and %.1f degrees", still, goes); }
	// The stone says why it sleeps, and does nothing. It wakes as soon as the quest is done.
	r.Teleport(P(-40.f, 58.6f)); r.Run(0.3f); CHECKM(g.prompt.verb == Verb::Asleep && g.prompt.text.rfind("The stone is cold", 0) == 0, "at the stone the prompt is '%s'", g.prompt.text.c_str());
	CHECK(r.Press(Verb::Asleep) && !g.prog.Has(Element::Fire) && r.Told("The stone is cold"));
	// It begins on its own with what he learns, waits for something that can only be learnt, and changes the place for good.
	CHECK(!g.quests.State("try-found")); g.quests.Learn("try-warning"); r.Run(1.2f); CHECK(g.quests.Active("try-found") && g.prompt.verb != Verb::Sit); r.Shown("try-found");
	r.Run(2.f); CHECK(g.quests.Active("try-found")); g.quests.Learn("try-letter"); r.Run(1.2f); CHECK(g.quests.Done("try-found") && !On(first) && On(last));
	CHECK(r.Reload() && !On(first) && On(last));
	r.Teleport(P(-40.f, 58.6f)); r.Run(0.3f); CHECKM(r.Press(Verb::Wake) && g.prog.Has(Element::Fire), "%s", "the stone does not wake");
	r.Teleport(P(0.f, -8.f)); r.Tick(); { const int n = Beats(); CHECKM(n == 3, "%d sounds in twelve seconds", n); }
	{ const float now = Turned(0); CHECKM(std::fabs(now - 45.f) < 1.5f, "the wheel turns %.1f degrees in half a second", now); }
	r.Teleport(P(0.f, -45.f)); r.Tick(); CHECK(Beats() == 0);
	// Somebody with two errands keeps the second to himself until it is time.
	g.quests.Start("try-ask"); r.Teleport(P(60.f, 0.f)); r.Run(0.3f); CHECK(g.quests.Done("try-ask"));
	CHECK(r.Touch("try-owner", Verb::Talk) && !g.quests.State("try-later")); g.quests.Learn("try-rain"); CHECK(r.Touch("try-owner", Verb::Talk) && g.quests.Active("try-later"));
}

/** What plays the chapters for their tests, on every kind of step there is, with both sides of a decision and people who object. */
void Playing(Try& r)
{
	Game& g = r.g;
	for (const char* quest : {"try-carry", "try-order", "try-escort", "try-hunt", "try-defend", "try-herd", "try-wait-night", "try-wait-calm", "try-ask", "try-tell", "try-gift"})
	{
		r.Fresh(); const float t0 = r.time; if (g.quests.Def(quest)->giver.empty()) { r.Begin(quest); }
		CHECKM(r.Play(quest) && g.quests.Done(quest), "%s cannot be played", quest);
		std::printf("  %-14s %4.0f s\n", quest, r.time - t0);
	}
	for (int side = 0; side < 2; ++side) { r.Fresh(); r.sides["try-gates"] = r.sides["try-hand"] = side; r.Begin("try-water"); CHECK(r.Play("try-water")); r.Begin("try-letter"); CHECK(r.Play("try-letter")); CHECK(g.quests.Chosen("try-gates") == (side ? "terraces" : "market") && g.quests.Chosen("try-hand") == (side ? "walker" : "keeper")); }
	// It says so when something cannot be done, and does not pretend.
	r.Fresh(); r.Begin("try-found"); CHECK(!r.Play("try-found") && r.At("try-found") == "wait");
}

// --- The checker -----------------------------------------------------------------------------------------------------

/** Reads every quest, choice, stall and line, and says what is wrong with them. */
int Faults(const QuestLog& q, const World& w, bool tell)
{
	int n = 0;
	const auto Bad = [&](const std::string& where, const std::string& what) { ++n; if (tell) { std::printf("  %s: %s\n", where.c_str(), what.c_str()); } };
	std::set<std::string> fights, camps, names, facts = {"crossed", "far-gates", "ledger-home", "try-rain", "try-letter", "try-warning"};
	for (const Encounter& e : w.encounters) { fights.insert(e.id); }
	for (const Outpost& o : w.outposts) { camps.insert(o.id); }
	const auto Thing_ = [&](const std::string& where, const std::string& id) { if (!w.FindThing(id)) { Bad(where, "there is no thing '" + id + "'"); } };
	const auto Fight = [&](const std::string& where, const std::string& id) { if (!fights.count(id)) { Bad(where, "there is no encounter '" + id + "'"); } };
	const auto Text = [&](const std::string& where, const std::string& s, size_t most)
	{
		if (s.empty()) { Bad(where, "says nothing"); }
		if (s.size() > most) { Bad(where, "is " + std::to_string(s.size()) + " letters long: " + s); }
		for (const char c : s) { if (static_cast<unsigned char>(c) > 126 || static_cast<unsigned char>(c) < 32) { Bad(where, "has a letter the fonts do not have"); break; } }
	};
	for (const FolkRule& r : q.folk.rules) { if (!r.once.empty()) { facts.insert(r.once); } }
	for (const QuestDef& d : q.defs) { for (const QuestStep& s : d.steps) { if (!s.fact.empty()) { facts.insert(s.fact); } } }
	const auto When = [&](const std::string& where, const std::string& when)
	{
		for (size_t i = 0; i < when.size();)
		{
			size_t end = when.find(' ', i); if (end == std::string::npos) { end = when.size(); }
			std::string word = when.substr(i, end - i); i = end + 1;
			if (!word.empty() && word[0] == '!') { word.erase(0, 1); }
			const size_t colon = word.find(':'), eq = word.find('=');
			const std::string kind = word.substr(0, colon), of = colon == std::string::npos ? "" : word.substr(colon + 1, eq == std::string::npos ? std::string::npos : eq - colon - 1), is = eq == std::string::npos ? "" : word.substr(eq + 1);
			bool good = false;
			if (kind == "done" || kind == "active") { good = q.Def(of) != nullptr; }
			else if (kind == "past" || kind == "at") { const QuestDef* d = q.Def(of); good = d && q.StepOf(*d, is) >= 0; }
			else if (kind == "chose") { const ChoiceDef* c = q.Choice(of); good = c && c->Side(is); }
			else if (kind == "open") { good = q.Choice(of) != nullptr; }
			else if (kind == "freed") { good = camps.count(of) > 0; }
			else if (kind == "beaten") { for (int b = 0; b < kBosses; ++b) { good = good || of == GetBoss(static_cast<Boss>(b)).id; } }
			else if (kind == "rung") { for (int r = 0; r < kRegions; ++r) { good = good || of == RegionWord(static_cast<Region>(r)); } }
			else if (kind == "note") { const Thing* t = w.FindThing(of); good = t && t->kind == ThingKind::Discovery; }
			else if (kind == "fact") { good = facts.count(of) > 0; }
			else if (kind == "ending") { good = of == "none" || of == "any" || of == "take" || of == "keep"; }
			else { good = colon == std::string::npos && (word == "night" || word == "dusk" || word == "dawn" || word == "rain" || word == "tide" || word == "low-tide" || word == "high-tide" || word == "calm" || word == "wind"); }
			if (!good) { Bad(where, "nothing is ever '" + word + "'"); }
		}
	};
	const auto Who = [&](const std::string& where, const std::string& id)
	{
		if (!id.empty() && id[0] == '@') { bool good = false; for (int r = 0; r < kRegions; ++r) { good = good || id.substr(1) == RegionWord(static_cast<Region>(r)); } if (!good) { Bad(where, "there is no region '" + id + "'"); } return; }
		if (!camps.count(id)) { Thing_(where, id); }
	};
	// Her name stands where the rule of the story allows it, and nowhere else: when it is known, and never after the answer that takes it.
	const auto Name = [&](const std::string& where, const std::string& id, const std::string& when, const std::string& s) { if (s.find("Rika") != std::string::npos && id != "note-manifest" && (when.find("note:note-manifest") == std::string::npos && id != "note-ledger" ? true : when.find("ending:keep") == std::string::npos)) { Bad(where, "says her name too early: " + s); } };

	for (const QuestDef& d : q.defs)
	{
		const std::string here = "quest " + d.id;
		if (!names.insert(d.id).second) { Bad(here, "is there twice"); }
		if (d.id.size() > 48) { Bad(here, "has an id that is too long to be saved"); }
		Text(here, d.name, 40); if (d.steps.empty() || d.steps.size() > 31) { Bad(here, "has " + std::to_string(d.steps.size()) + " steps"); }
		if (!d.giver.empty()) { Thing_(here, d.giver); }
		if (!d.part.empty() && !q.Def(d.part)) { Bad(here, "is part of nothing"); }
		if (!d.change.empty()) { Text(here, d.change, 170); Name(here, "", "", d.change); } if (!d.thanks.empty()) { Text(here, d.thanks, 170); Name(here, "", "", d.thanks); }
		When(here, d.when); When(here, d.begins); if (!d.begins.empty() && !d.giver.empty()) { Bad(here, "begins on its own and has a giver"); }
		if (!d.stop.empty()) { bool good = false; for (const Stop& s : q.stopDefs) { good = good || d.stop == s.id; } if (!good) { Bad(here, "opens a stop that is not there"); } }
		for (const std::string& e : d.quiet) { Fight(here, e); }
		std::set<std::string> steps;
		for (const QuestStep& s : d.steps)
		{
			const std::string at = here + ", step " + (s.id.empty() ? "'" + std::string(s.text) + "'" : s.id);
			Text(at, s.text, 130); Name(at, "", "", s.text);
			if (!s.id.empty() && !steps.insert(s.id).second) { Bad(at, "is there twice"); }
			if (s.goal >= Goal::Decide && s.goal != Goal::Befriend && s.id.empty()) { Bad(at, "has no id, and a save would lose it"); }
			for (const std::string& t : s.targets) { if (s.goal == Goal::Clear) { Fight(at, t); } else if (s.goal == Goal::Parts) { const QuestDef* p = q.Def(t); if (!p || p->part.empty()) { Bad(at, "has a part that is not one: " + t); } } else if (s.goal == Goal::Befriend) { if (d.mount < 0 || t != GetMount(static_cast<Mount>(d.mount)).id) { Bad(at, "there is no animal '" + t + "'"); } } else { Thing_(at, t); } }
			for (const std::string& e : s.foes) { Fight(at, e); }
			if (!s.who.empty()) { Thing_(at, s.who); } if (!s.to.empty()) { Thing_(at, s.to); }
			if (!s.trouble.empty()) { Text(at, s.trouble, 130); }
			if (s.goal == Goal::Decide && !q.Choice(s.choice)) { Bad(at, "there is no choice '" + s.choice + "'"); }
			if (s.goal == Goal::Read) { for (const std::string& t : s.targets) { const Thing* k = w.FindThing(t); if (k && k->kind != ThingKind::Discovery) { Bad(at, t + " is not something to read"); } } }
			if ((s.goal == Goal::Escort || s.goal == Goal::Herd) && s.way.size() < 2) { Bad(at, "leads nowhere"); }
			if (s.goal == Goal::Escort) { for (size_t i = 0; i + 1 < s.way.size(); ++i) { if (Dist2D(s.way[i], s.way[i + 1]) > 9000.f) { Bad(at, "has " + std::to_string(static_cast<int>(Dist2D(s.way[i], s.way[i + 1]) / 100)) + " m without a place to try again from"); } } }
			for (const Vec3& p : s.way) { const float g = w.Ground(p + Vec3(0.f, 0.f, 150.f), 600.f); if (g < -1e8f || std::fabs(g - p.z) > 150.f || World::WaterAt(p.x, p.y) > g + 30.f) { Bad(at, "goes over no ground"); } }
			if (s.goal == Goal::Defend && (s.waves.empty() || s.reach < 500.f)) { Bad(at, "has nothing to defend"); }
			if (s.goal == Goal::Wait) { if (s.until.empty()) { Bad(at, "waits for nothing"); } When(at, s.until); }
		}
	}
	for (const ChoiceDef& c : q.choices)
	{
		const std::string here = "choice " + c.id;
		if (!q.Def(c.quest)) { Bad(here, "belongs to no quest"); }
		Text(here, c.title, 44); Text(here, c.question, 220); Name(here, "", "", c.title + c.question);
		if (c.side[0].id == c.side[1].id || c.side[0].id.empty() || c.side[1].id.empty()) { Bad(here, "has only one side"); }
		std::set<std::string> speak;
		for (const ChoiceSide& s : c.side)
		{
			const std::string at = here + ", " + s.id;
			Thing_(at, s.target); Text(at, s.act, 44); Text(at, s.text, 170); if (!s.said.empty()) { Text(at, s.said, 170); } Name(at, "", "", s.act + s.text + s.said);
			for (const std::string& e : s.quiet) { Fight(at, e); } for (const std::string& e : s.wake) { Fight(at, e); }
			if (!s.stop.empty()) { bool good = false; for (const Stop& t : q.stopDefs) { good = good || s.stop == t.id; } if (!good) { Bad(at, "opens a stop that is not there"); } }
			std::set<std::string> who; for (const FolkRule& r : q.folk.rules) { if (r.when.find("chose:" + c.id + "=" + s.id) != std::string::npos) { who.insert(r.who); } }
			if (c.quest.rfind("try-", 0) != 0 && who.size() < 3) { Bad(at, "is spoken of by " + std::to_string(who.size()) + " people, and it takes three"); }
		}
	}
	for (const FolkRule& r : q.folk.rules) { const std::string here = "line of " + r.who; Who(here, r.who); When(here, r.when); if (r.lines.empty()) { Bad(here, "is none"); } for (const std::string& l : r.lines) { Text(here, l, 170); Name(here, r.who, r.when, l); } }
	for (const FolkRule& r : q.folk.hails) { Who("hail of " + r.who, r.who); When("hail of " + r.who, r.when); for (const std::string& l : r.lines) { Text("hail of " + r.who, l, 110); Name("hail of " + r.who, "", r.when, l); } }
	for (const FolkTalk& t : q.folk.talks) { const std::string here = "exchange about " + t.about; if (!q.Def(t.about) && !w.FindThing(t.about)) { Bad(here, "is about nothing"); } When(here, t.when); if (t.lines.empty() || t.lines.size() > 4) { Bad(here, "has " + std::to_string(t.lines.size()) + " lines"); } for (const std::string& l : t.lines) { Text(here, l, 170); Name(here, t.about, t.when, l); } if (t.when.find("ending:take") != std::string::npos) { for (const std::string& l : t.lines) { if (l.find("Rika") != std::string::npos) { Bad(here, "still has her name"); } } } }
	for (const FolkPlace& p : q.folk.places) { Thing_("place of " + p.who, p.who); When("place of " + p.who, p.when); const float g = w.Ground(p.pos + Vec3(0.f, 0.f, 150.f), 600.f); if (g < -1e8f || std::fabs(g - p.pos.z) > 60.f || !w.Free({p.pos.x, p.pos.y, g + 14.f}, 30.f, 164.f)) { Bad("place of " + p.who, "is no place to stand"); } }
	for (const FolkGuest& g : q.folk.guests) { Thing_("guest " + g.who, g.who); When("guest " + g.who, g.when); }
	for (const FolkName& f : q.folk.names) { Thing_("name of " + f.who, f.who); When("name of " + f.who, f.when); Text("name of " + f.who, f.name, 34); }
	for (const FolkLock& l : q.folk.locks) { Thing_("lock on " + l.who, l.who); When("lock on " + l.who, l.when); Text("lock on " + l.who, l.say, 80); }
	for (const FolkSound& f : q.folk.sounds) { When("sound " + f.sound, f.when); if (FindSound(f.sound) < 0) { Bad("sound " + f.sound, "is not in the bank"); } }
	for (const FolkWheel& f : q.folk.wheels) { When("a wheel", f.when); }
	for (const StallGood& g : q.goods) { const std::string here = "stall of " + g.stall; Thing_(here, g.stall); When(here, g.when); Text(here, g.name, 60); if (g.price < 0) { Bad(here, "pays people to take it"); } if (!Game::Known(g.ware)) { Bad(here, "sells '" + g.ware + "', and nobody knows what that is"); } }
	for (const std::string& f : SourceFaults(q, w)) { Bad("weapon", f); }
	return n;
}

/** One of everything that can be wrong. */
void Broken(QuestLog& q, const World& w)
{
	using namespace kit;
	Bench(q, w);
	QuestDef d; d.id = "bad"; d.name = "Bad"; d.steps = {Use("a", "Use it", {"no-such-thing"}), Clear("a", "Clear it", "no-such-fight"), Decide("c", "Decide", "no-such-choice"), Wait("w", "Wait", "pancakes", {}, 100.f)};
	q.defs.push_back(d);
	q.folk.Say("nobody-at-all", "", {"Hm."}); q.folk.Say("try-keeper", "done:no-quest", {"Hm."}); q.folk.Say("try-keeper", "chose:try-gates=river", {"Hm."}); q.folk.Say("try-keeper", "snowing", {"Hm."});
	q.folk.Say("try-keeper", "", {std::string(200, 'x')}); q.folk.Say("try-keeper", "", {"Rika was here."}); q.folk.Say("try-keeper", "at:last-ferry=nowhere", {"Hm."});
	q.folk.Ask("try-ask", {"1", "2", "3", "4", "5"});
	q.folk.Lock("no-such-stone", "", "Shut"); q.folk.Sound("", P(0.f, 0.f), "no-such-sound", 3.f, 900.f); d.id = "worse"; d.when = "done:nothing"; q.defs.push_back(d);
	ChoiceDef c; c.id = "lonely"; c.quest = "bad"; c.title = "T"; c.question = "Q"; c.side[0] = {"a", "try-wheel-1", "Act", "Text", "", {}, {}, {}, {}, ""}; c.side[1] = {"b", "try-wheel-2", "Act", "Text", "", {}, {}, {}, {}, ""};
	q.choices.push_back(c);
}

void Checking()
{
	{
		Rig r; r.g.NewGame();
		const int n = Faults(r.g.quests, r.world, true);
		CHECKM(n == 0, "%d things are wrong with the quests", n);
		std::printf("  %zu quests, %zu choices, %zu rules for what is said, %zu exchanges\n", r.g.quests.defs.size(), r.g.quests.choices.size(), r.g.quests.folk.rules.size(), r.g.quests.folk.talks.size());
	}
	// The checker itself: the plain has no fault, and everything wrong below is found.
	Try r; CHECK(Faults(r.g.quests, r.world, true) == 0);
	r.g.quests.more = {Broken}; r.g.NewGame();
	const int n = Faults(r.g.quests, r.world, false); CHECKM(n >= 19, "only %d of the faults are found", n);
}
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const std::pair<const char*, void (*)(Try&)> parts[] = {{"carry", Carrying}, {"order", Ordering}, {"escort", Escorting}, {"hunt", Hunting}, {"defend", Defending}, {"herd", Herding}, {"wait", Waiting}, {"choice", Choosing}, {"folk", Speaking}, {"places", Staying}, {"play", Playing}};
	for (const auto& [name, part] : parts) { if (!std::strcmp(what, "all") || !std::strcmp(what, name)) { static Try r; r.Fresh(); part(r); } }
	if (!std::strcmp(what, "all") || !std::strcmp(what, "check")) { Checking(); }
	return Done("deeds");
}
