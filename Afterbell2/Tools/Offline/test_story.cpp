// The whole game: every deed and side quest, twelve guardians, the finale, both endings and free roam after.
//   test_story quests | story | keep
#include "mainline.h"
#include <cstring>
using namespace ab;

/** At night the watch above a terrace wall does not see her until she stands right under it, where nobody can reach anybody. She walks off until they lose her. */
static void Leave(Rig& r)
{
	for (int turn = 0; turn < 30 && !r.g.SafeGround(); ++turn)
	{
		Vec3 from = r.g.stride.pos;
		float close = 1e9f;
		for (const Fighter& f : r.d.foes) { const float d = Dist(f.pos, r.g.stride.pos); if (f.Alive() && f.aware && d < close) { close = d; from = f.pos; } }
		Pad p; p.move = YawDir(DirYaw(r.g.stride.pos - from) + 47.f * static_cast<float>(turn % 5 - 2)); p.sprint = true;
		for (int k = 0; k < 120 && !r.g.SafeGround(); ++k) { r.Tick(p); }
	}
}
static void Begin(Rig& r) { r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; }
static bool Reload(Rig& r) { const std::string t = r.g.SaveText(); std::string e; const bool ok = r.g.LoadGame(t, "", e) && r.g.SaveText() == t; r.Run(0.2f); return ok; }

/** Every quest, started by talking and finished by doing. Reloads in the middle of each one. */
static void Quests(Rig& r, bool walkAll)
{
	Game& g = r.g;
	const auto Give = [&](const char* giver, const char* quest) { CHECKM(r.Touch(giver, Verb::Talk), "cannot talk to %s", giver); CHECKM(g.quests.Active(quest) || g.quests.Done(quest), "%s did not start", quest); };
	const auto Finished = [&](const char* quest) { for (int i = 0; i < 5; ++i) { r.Tick(); } CHECKM(g.quests.Done(quest), "%s is stuck on: %s", quest, g.quests.Line(quest).c_str()); };
	const auto Far = [&](const char* id) { r.Clear(120.f); CHECKM(r.Touch(id, Verb::Use), "cannot use %s", id); };

	// Crownreach.
	Give("pell", "roof-key");
	const float t0 = r.time;
	bool ran = true;
	while (g.quests.timed == "roof-key" && ran) { const Vec3 flag = g.quests.course[g.quests.mark]; ran = r.Walk(flag, 60.f, 400.f); if (Dist2D(g.stride.pos, flag) < 700.f && g.quests.mark < g.quests.course.size() && Dist2D(g.quests.course[g.quests.mark], flag) < 1.f) { r.Tick(); } }
	std::printf("  courier race %.1f s\n", static_cast<double>(r.time - t0));
	if (g.prog.quests["roof-key"].step == 0) { r.Clear(120.f); Give("pell", "roof-key"); while (g.quests.timed == "roof-key") { if (!r.Walk(g.quests.course[g.quests.mark], 60.f, 400.f)) { break; } } }
	CHECKM(g.prog.quests["roof-key"].step == 1, "race: step %d", g.prog.quests["roof-key"].step);
	CHECK(r.world.layers.test(static_cast<size_t>(Layer::RoofOpen)));
	CHECK(Reload(r));
	CHECKM(r.Walk(OnLand(-170.f, -20.f, 4.7f), 200.f, 450.f), "no walk up to the courier's roof, stopped at %.0f %.0f %.0f", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100);
	Finished("roof-key");
	Give("asha", "three-cats"); Far("cat-1"); Far("cat-2"); CHECK(Reload(r)); CHECK(g.prog.quests["three-cats"].got.size() == 2); Far("cat-3"); Finished("three-cats");
	CHECK(g.quests.ExtraHeals() == 1);
	Give("captain", "north-watch"); r.Teleport(OnLand(130.f, 40.f)); r.Run(1.f); CHECK(r.Clear(200.f)); Finished("north-watch"); CHECK(g.quests.Quiet("west-lane"));

	// Cedar Vale.
	Give("tam", "blind-spirit");
	r.Teleport(g.quests.spirit + Vec3(300.f, 0.f, 60.f)); r.Run(0.5f);
	{
		// Lead it home along a walkable line, whistling every few metres.
		Nav nav{r.world};
		std::vector<Vec3> path;
		CHECK(nav.Path(g.quests.spirit, r.world.FindThing("shrine-cedar")->pos, path, 600.f));
		const float end = r.time + 240.f;
		for (size_t i = 14; r.time < end && !path.empty() && g.quests.Active("blind-spirit");)
		{
			const Vec3 at = path[std::min(i, path.size() - 1)];
			if (r.Foes()) { r.Clear(120.f); continue; }
			if (Dist2D(g.stride.pos, at) > 150.f && !r.Walk(at, 30.f, 120.f)) { ++i; continue; }
			if (g.prompt.verb != Verb::Whistle && i + 1 < path.size()) { ++i; r.Tick(); continue; } // someone stands here to be spoken to: whistle a few steps further on
			r.Press(Verb::Whistle);
			for (int k = 0; k < 400 && Dist2D(g.quests.spirit, at) > 300.f && g.quests.calling > 0.f; ++k) { r.Tick(); }
			if (Dist2D(g.quests.spirit, at) < 420.f) { i += 14; }
		}
		Finished("blind-spirit");
	}
	Give("orla", "mill-rope"); Far("mill-hook"); Finished("mill-rope"); CHECK(r.world.layers.test(static_cast<size_t>(Layer::MillFixed)));
	Give("hunter", "nine-bells"); r.Teleport(r.world.FindThing("hunter")->pos); r.Teleport(g.quests.Markers("nine-bells")[0] + Vec3(900.f, 0.f, 300.f)); r.Run(1.f); CHECK(r.Clear(300.f)); Finished("nine-bells");

	// Drowned Harbor: the lamps go out with the tide, so the first try is made to fail.
	while (g.tideHigh || g.tideLeft < 60.f) { r.Tick(); }
	Give("mara", "tide-lamps"); Far("dock-lamp-1");
	CHECK(g.prog.quests["tide-lamps"].got.size() == 1);
	for (int i = 0; i < 60 * 110 && !g.tideHigh; ++i) { r.Tick(); }
	CHECK(g.tideHigh && g.prog.quests["tide-lamps"].got.empty());
	CHECK(r.Touch("dock-lamp-2", Verb::Use) && g.prog.quests["tide-lamps"].got.empty());
	for (int i = 0; i < 60 * 70 && g.tideHigh; ++i) { r.Tick(); }
	const float low = r.time;
	for (int i = 1; i <= 5; ++i) { const std::string id = "dock-lamp-" + std::to_string(i); CHECKM(r.Touch(id, Verb::Use, i > 1 || walkAll), "cannot reach %s on foot", id.c_str()); }
	std::printf("  five lamps in %.0f s of a 100 s low tide\n", static_cast<double>(r.time - low));
	Finished("tide-lamps");
	Give("net-mender", "name-boards"); Far("board-1"); Far("board-2"); Far("board-3"); Finished("name-boards");

	// Ash Steps.
	Give("foreman", "lower-streets"); Far("vent-1"); Far("vent-2"); Far("vent-3"); CHECK(g.prog.quests["lower-streets"].step == 1); CHECK(Reload(r));
	for (int i = 1; i <= 4; ++i) { Far(("evacuee-" + std::to_string(i)).c_str()); }
	Finished("lower-streets");
	Give("smith", "stolen-tools"); r.Teleport(OnLand(340.f, -1190.f)); r.Run(1.f); CHECK(r.Clear(200.f)); Finished("stolen-tools");

	// White Crown.
	Give("abbess", "bell-choir"); for (int i = 1; i <= 5; ++i) { Far(("chorister-" + std::to_string(i)).c_str()); }
	Finished("bell-choir");
	Give("porter", "warm-bread");
	CHECKM(r.Road(1, r.world.FindThing("path-keeper")->pos, 100.f), "the bread run");
	std::printf("  bread run %.0f s of %.0f\n", static_cast<double>(g.quests.clock), static_cast<double>(g.quests.limit));
	CHECK(r.Press(Verb::Talk)); Finished("warm-bread");

	// The Hanging Court.
	Give("mason", "old-bridge"); Far("winch-1"); Far("winch-2"); Far("winch-3"); Finished("old-bridge"); CHECK(r.world.layers.test(static_cast<size_t>(Layer::BridgeRaised)));
	Give("scribe", "three-names"); Far("name-1"); Far("name-2"); Far("name-3"); Finished("three-names");
	CHECK(r.Said(NoteKind::QuestDone, "") == 14);
	const std::vector<Stop> stops = g.Stops();
	CHECKM(stops.size() == 4, "%zu stops", stops.size());
	// A fight can lead him under a roof with a foe on it, whom nobody here can reach. Then he goes back to the stop, out of its sight, and walks off until the rest of them lose him.
	for (const Stop& s : stops) { const Vec3 here = g.stride.pos; r.Clear(60.f); if (Dist2D(here, g.stride.pos) > 1000.f) { r.Teleport(here); } r.Run(6.f); Leave(r); CHECKM(g.Travel(s.id), "cannot travel to %s", s.id); r.Tick(); r.Run(1.f); CHECKM(g.stride.grounded && Dist2D(g.stride.pos, s.pos) < 700.f, "%s drops you %.0f cm away", s.id, Dist2D(g.stride.pos, s.pos)); }
	const int xp = g.prog.level * 100000 + g.prog.xp;
	g.quests.Start("three-cats"); r.Touch("asha", Verb::Talk); r.Run(0.5f);
	CHECK(g.prog.level * 100000 + g.prog.xp == xp);
}

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);   // Windows ends the program when the size is 0
	const char* what = argc > 1 ? argv[1] : "all";
	const auto Want = [what](const char* n) { return !std::strcmp(what, "all") || !std::strcmp(what, n); };
	if (Want("quests")) { Rig r; Begin(r); r.d.invincible = true; Quests(r, true); r.d.invincible = false; }
	if (Want("story"))
	{
		// A typical first run: one guardian per region plus two more, some side work, then the Court.
		Rig r;
		Begin(r);
		Game& g = r.g;
		const char* shrines[] = {"shrine-crownreach", "shrine-cedar", "shrine-harbor", "shrine-ash", "shrine-white", "shrine-court"};
		const char* bells[] = {"bell-crownreach", "bell-cedar", "bell-harbor", "bell-ash", "bell-white"};
		const Boss path[] = {Boss::Bellkeeper, Boss::PorcelainRegent, Boss::AntlerKing, Boss::KilnSaint, Boss::SnowMarshal, Boss::SilkWidow, Boss::MuteChoir};
		CHECK(r.Touch("bell-crownreach", Verb::Asleep) && g.prog.bells == 0);
		CHECK(!g.BossReady(Boss::GateSculptor) && !g.BossReady(Boss::LastFerryman));
		r.d.invincible = true;
		Quests(r, false);
		r.d.invincible = false;
		for (const char* s : shrines) { CHECK(r.Touch(s, Verb::Rest)); g.atShrine.clear(); r.Run(0.5f); r.Clear(60.f); }
		int hidden = 0;
		// Lookouts and notes of the first shore only: the second shore comes after this ending.
		for (const Thing& t : r.world.things) { if (t.pos.y > kFarShore) { continue; } if (t.kind == ThingKind::HiddenShrine && hidden < 22) { r.Clear(60.f); if (r.Touch(t.id, Verb::Pray)) { ++hidden; } } if (t.kind == ThingKind::Lookout || t.kind == ThingKind::Discovery) { r.Clear(60.f); r.Touch(t.id, t.kind == ThingKind::Lookout ? Verb::Survey : Verb::Read); } }
		CHECKM(hidden == 22, "%d hidden shrines", hidden);
		for (const Boss b : path)
		{
			CHECKM(r.Beat(b, 12), "%s undefeated after 12 tries", GetBoss(b).name);
			CHECK(g.prog.Owns(TrophyOf(b)));
			// Spend points the way a player might: straight at useful abilities.
			for (const Ability a : {Ability::DrawCut, Ability::Lantern, Ability::Sidewinder, Ability::ReturnStroke, Ability::SecondBreath, Ability::BlueShift, Ability::ThreadStep, Ability::CloudWalk, Ability::LastWord}) { if (!g.book.Has(a) && g.book.CheapestRoute(g.graph.NodeOf(a), g.prog.BossCount()).legal && g.book.CheapestRoute(g.graph.NodeOf(a), g.prog.BossCount()).Cost() <= g.Unspent()) { g.BuyRoute(g.graph.NodeOf(a)); } }
			r.Run(5.f);
			const int reg = static_cast<int>(GetBoss(b).region);
			if (!g.prog.Rung(static_cast<Region>(reg))) { CHECKM(r.Touch(bells[reg], Verb::Ring), "cannot ring %s", bells[reg]); const int n = g.prog.OuterBells(); CHECKM(r.Said(NoteKind::Title, n < 5 ? std::to_string(n) + " of 5 bells answer." : "It can be heard across the river.") == 1, "bell %d is not counted", n); }
			CHECK(Reload(r));
		}
		CHECKM(g.book.Has(Ability::ThreadStep) && g.book.Has(Ability::CloudWalk), "flight should be affordable by six victories");
		CHECK(g.prog.OuterBells() == 5 && g.BossReady(Boss::GateSculptor) && !g.BossReady(Boss::LastFerryman));
		CHECK(!r.world.layers.test(static_cast<size_t>(Layer::CourtSealed)));
		r.Teleport(r.world.FindThing("shrine-court")->pos + Vec3(300.f, 0.f, 0.f));
		CHECKM(r.Beat(Boss::GateSculptor, 12), "the Sculptor stands");
		CHECK(Reload(r));
		// The first shore ends here now, with as many points as it always had. Nobody waits on the far floor of the Court yet.
		const int near_ = g.prog.Points();
		std::printf("  the first shore ends at level %d with %d points earned, %.0f min of play, %d deaths\n", g.prog.level + 1, near_, g.prog.seconds / 60.0, g.prog.deaths);
		CHECKM(near_ >= 150 && near_ <= 200, "%d points at the end of the first shore", near_);
		r.d.invincible = true;
		mainline::FarHalf(r);
		r.d.invincible = false;
		CHECKM(r.Beat(Boss::LastFerryman, 16), "the Ferryman stands");
		CHECK(g.choosing && mainline::At(r, "answer"));
		const int points = g.prog.Points();
		std::printf("  ending reached at level %d with %d points earned, %.0f min of play, %d deaths\n", g.prog.level + 1, points, g.prog.seconds / 60.0, g.prog.deaths);
		// The main line goes on over the aqueduct: seven more guardians and the Ferryman, at a trophy and a level or two each, and nothing else done over there.
		CHECKM(points >= near_ + 8 * 6 && points <= near_ + 8 * 11, "%d points at the ending, %d of them on the first shore", points, near_);
		g.Choose(Ending::TakeSister);
		r.Run(1.f);
		CHECK(g.quests.Done("last-ferry") && r.world.layers.test(static_cast<size_t>(Layer::CityForgets)) && !r.world.layers.test(static_cast<size_t>(Layer::CityBefore)));
		CHECK(r.Touch("sen", Verb::Talk) && r.Said(NoteKind::Talk, "Have we met?") == 1);
		g.Choose(Ending::KeepMemories);
		CHECK(g.prog.ending == Ending::TakeSister);
		CHECK(Reload(r) && r.world.layers.test(static_cast<size_t>(Layer::CityForgets)));
		// Free roam: the remaining guardians, a rematch and a repeatable trial.
		CHECKM(r.Beat(Boss::MothOracle, 12), "the Oracle stands after the ending");
		r.Run(5.f);
		CHECKM(r.Beat(Boss::LastFerryman, 16, true), "Ferryman rematch");
		CHECK(!g.choosing);
		const int lv = g.prog.level;
		for (int i = 0; i < 2; ++i) { CHECK(r.Touch("trial-yard", Verb::Trial)); const float end = r.time + 260.f; while (g.trial.On() && r.time < end) { if (r.Foes()) { r.Fight(); } else { r.Tick(); } if (g.phase == Phase::Dead) { r.Run(4.f); r.Touch("trial-yard", Verb::Trial); } } }
		CHECKM(g.prog.level >= lv + 2, "two trials moved level %d to %d", lv, g.prog.level);
	}
	if (Want("keep"))
	{
		// The other answer, and races.
		Rig r;
		Begin(r);
		for (int b = 0; b < kBosses; ++b) { r.g.prog.AwardBoss(static_cast<Boss>(b)); }
		r.g.prog.bells = 31u;
		r.g.quests.Beaten(Boss::LastFerryman);
		r.g.choosing = true;
		r.g.Choose(Ending::KeepMemories);
		r.Run(0.5f);
		CHECK(r.world.layers.test(static_cast<size_t>(Layer::CityBefore)) && r.world.layers.test(static_cast<size_t>(Layer::FerryGone)) && r.Said(NoteKind::Ending, "every word") == 1);
		CHECK(r.Touch("trial-crags", Verb::Trial));
		while (r.g.trial.On()) { if (!r.Walk(r.g.trial.course[r.g.trial.mark], 75.f, 350.f)) { r.Tick(); } r.Tick(); }
		CHECKM(r.g.prog.trials.count("trial-crags") == 1, "crag race");
		CHECK(r.Touch("trial-rooftops", Verb::Trial));
		r.Run(121.f);
		CHECK(!r.g.trial.On() && r.Said(NoteKind::Denied, "Out of time") >= 1);
	}
	return Done("story");
}
