// How weapons are found: the five ways that every region uses, played through in the real game, and all of the rules once more on a course of our own.
// parts: faults bounty commission cache marksman trial rules
#include "chapter.h"
#include "../../Source/AfterbellRules/Private/SourceKit.h"
#include <cstring>

using namespace ab;

namespace
{
double D(float v) { return static_cast<double>(v); }
int Silver(const Chapter& c) { return c.g.prog.wardrobe.silver; }

/** Everything that the regions have declared so far. */
void Checked()
{
	static Chapter c; c.g.NewGame();
	const std::vector<std::string> faults = SourceFaults(c.g.quests, c.world);
	for (const std::string& f : faults) { std::printf("  %s\n", f.c_str()); }
	CHECKM(faults.empty(), "%zu things are wrong with the ways weapons are found", faults.size());
	std::printf("  %zu weapons are found by a bounty, a commission, a box or a trial\n", c.g.quests.sources.size());
	CHECK(c.g.quests.sources.size() >= 5);
}

/** A weapon that was won is his, once, and stays his. Whatever is done or loaded afterwards pays nothing more. */
void Paid(Chapter& c, const char* quest, Weapon w)
{
	CHECKM(c.g.prog.Owns(w) && c.g.quests.Done(quest), "%s: %s is not his", quest, GetWeapon(w).name);
	CHECKM(c.Told(std::string(GetWeapon(w).name) + " is yours"), "%s: nobody has said so", quest);
	CHECK(c.Reload());
	const int silver = Silver(c);
	c.said.clear();
	c.Touch("shrine-crownreach", Verb::Rest); c.Run(0.5f);
	CHECKM(Silver(c) == silver && !c.Told(GetWeapon(w).name), "%s: the shrine gives %s again", quest, GetWeapon(w).name);
	// Lost, as in a save from before it paid with a weapon: a shrine has it.
	c.g.prog.arms.reset(static_cast<size_t>(w)); for (int s = 0; s < 3; ++s) { if (c.g.prog.Slot(s) == w) { c.g.prog.Slot(s) = s == 0 ? Weapon::Refrain : Weapon::Count; } }
	c.Run(1.f); c.Touch("shrine-crownreach", Verb::Rest); c.Run(0.5f);
	CHECKM(c.g.prog.Owns(w), "%s: no shrine brings %s back", quest, GetWeapon(w).name);
}

void Bounties()
{
	static Chapter c; c.Fresh(OnLand(0.f, -100.f));
	CHECK(c.Shown("watchmans-rest-board") && !c.g.quests.State("watchmans-rest"));
	CHECK(c.Touch("watchmans-rest-board", Verb::Use)); c.Run(0.3f);
	CHECK(c.g.quests.Active("watchmans-rest") && c.Told("Wanted: Halmar") && !c.Shown("watchmans-rest-board"));
	CHECK(c.Marked("watchmans-rest") && c.Reload());
	// He is one of the named hunters of the roads. Beaten there, he is beaten here.
	Party* him = nullptr;
	for (Party& p : c.g.roads.parties) { if (p.band == Band::Hunter && p.region == Region::Crownreach) { him = &p; } }
	CHECK(him != nullptr); if (!him) { return; }
	c.d.invincible = true;
	for (int k = 0; k < 4 && !c.g.quests.Done("watchmans-rest"); ++k)
	{
		// He only turns up for somebody who comes from far enough away.
		c.Near(him->pos + Vec3(0.f, 12000.f, 0.f), 300.f); c.Run(1.f);
		for (int s = 0; s < 45 && !him->out; ++s) { c.Go(him->pos, 1.f, [&] { return him->out; }); }
		c.Go(him->pos, 45.f, [&] { return c.Foes(); });
		c.Stand(him->pos, 60.f, [&] { return c.g.quests.Done("watchmans-rest"); });
	}
	CHECKM(c.Told("Forty-two"), "he says nothing when it begins");
	Paid(c, "watchmans-rest", Weapon::WatchmansRest);
	// Beaten before the paper was read: it pays at once.
	c.Fresh(OnLand(0.f, -100.f)); c.g.prog.hunted.insert("crownreach-hunter");
	CHECK(c.Touch("watchmans-rest-board", Verb::Use)); c.Run(0.3f);
	CHECK(c.g.quests.Done("watchmans-rest") && c.g.prog.Owns(Weapon::WatchmansRest));
}

void Commissions()
{
	static Chapter c; c.Fresh(OnLand(0.f, -100.f));
	CHECK(!c.Shown("ten-nails-want-1"));
	CHECK(c.Touch("smith-oru", Verb::Talk)); CHECK(c.Told("Bring me ten boat nails")); c.Run(0.2f);
	CHECK(c.Touch("smith-oru", Verb::Talk)); c.Run(0.2f);
	CHECK(c.At("ten-nails") == "find" && c.g.quests.Markers("ten-nails").size() == 3 && c.Shown("ten-nails-want-2"));
	CHECK(c.Touch("ten-nails-want-3", Verb::Use)); c.Run(0.3f);
	CHECK(c.Got("ten-nails") == 1 && !c.Shown("ten-nails-want-3") && c.Reload() && c.Got("ten-nails") == 1);
	CHECK(c.Play("ten-nails"));
	CHECK(c.Told("Hold out your hands"));
	Paid(c, "ten-nails", Weapon::TenNails);
}

void Caches()
{
	static Chapter c; c.Fresh(OnLand(0.f, -100.f));
	c.g.prog.hour = 13.f; c.Run(0.2f);
	CHECK(!c.g.quests.State("gutter-star") && c.Shown("gutter-star-sign-1"));
	CHECK(c.Touch("gutter-star-sign-1", Verb::Use)); c.Run(0.3f);
	CHECK(c.g.quests.Active("gutter-star") && c.Got("gutter-star") == 1 && c.Told("One ray is longer"));
	CHECK(c.g.quests.Line("gutter-star").find("points down the lane") != std::string::npos);
	const Vec3 seen = c.g.quests.Markers("gutter-star")[0];
	CHECKM(Dist(seen, c.world.FindThing("gutter-star-sign-1")->pos) < 1.f, "the marker knows more than he does");
	CHECK(c.Touch("gutter-star-sign-2", Verb::Use)); c.Run(0.3f); CHECK(c.Reload() && c.Got("gutter-star") == 2);
	// Not by day.
	c.g.prog.hour = 13.f; c.Near(c.world.FindThing("gutter-star-cache")->pos, 130.f); c.Run(0.3f);
	CHECKM(c.g.prompt.verb == Verb::Asleep && c.g.prompt.text.find("night") != std::string::npos, "by day it says '%s'", c.g.prompt.text.c_str());
	c.g.prog.hour = 22.f; c.Run(0.5f);
	CHECK(c.Touch("gutter-star-cache", Verb::Use)); c.Run(0.3f);
	Paid(c, "gutter-star", Weapon::GutterStar);
	CHECK(!c.Shown("gutter-star-sign-1") && !c.Shown("gutter-star-cache"));
	// Stumbled over, without a single sign.
	c.Fresh(OnLand(0.f, -100.f)); c.g.prog.hour = 23.f; c.Run(0.2f);
	CHECK(c.Touch("gutter-star-cache", Verb::Use)); c.Run(0.3f);
	CHECK(c.g.quests.Done("gutter-star") && c.g.prog.Owns(Weapon::GutterStar));
}

void Marks()
{
	static Chapter c; c.Fresh(OnLand(0.f, -100.f));
	// Whoever has nothing that flies is lent a bow, and it is not his.
	CHECK(c.g.prog.ranged == Weapon::Count);
	CHECK(c.Play("roof-sparrow"));
	CHECK(c.Told("A bow is lent to you") && !c.g.prog.Owns(Weapon::StreetShortbow) && c.g.trial.loan == Weapon::Count);
	Paid(c, "roof-sparrow", Weapon::RoofSparrow);
	// Again, for the fun of it: nothing more comes out of it, and it takes his own arrows back to what he had.
	const int silver = Silver(c); const Ammo arrow = GetRanged(Weapon::RoofSparrow).ammo;
	c.g.prog.quiver.Of(arrow) = 5; c.said.clear();
	CHECK(c.Course("roof-sparrow"));
	CHECKM(Silver(c) == silver && !c.Told("is yours") && c.g.prog.quiver.Of(arrow) <= 5, "won again it pays %d silver, and %d arrows are left", Silver(c) - silver, c.g.prog.quiver.Of(arrow));
	// Every kind that flies can do it.
	for (const Weapon w : {Weapon::YewLongbow, Weapon::WatchCrossbow, Weapon::CourierKnives, Weapon::ShepherdsSling, Weapon::GateMusket, Weapon::PottersWheel, Weapon::StreetShortbow})
	{
		c.Fresh(OnLand(0.f, -100.f)); c.g.prog.Grant(w); c.g.prog.ranged = c.d.hero.ranged = w;
		bool won = false; float took = 0.f;
		for (int k = 0; k < 3 && !won; ++k) { const float at = c.time; won = c.Course("roof-sparrow"); took = c.time - at; }
		CHECKM(won && c.g.quests.Done("roof-sparrow"), "%s cannot do it", GetWeapon(w).name);
		std::printf("  %s: %.0f s\n", GetWeapon(w).name, D(took));
	}
	// Whoever walks off has lost, and may begin again.
	c.Fresh(OnLand(0.f, -100.f)); CHECK(c.Touch("roof-sparrow-stone", Verb::Trial)); c.Go(OnLand(2.f, -30.f), 6.f, [&] { return !c.g.trial.On(); });
	CHECK(!c.g.trial.On() && c.Told("You left the mark") && !c.g.prog.trials.count("roof-sparrow-stone"));
	CHECK(c.d.hero.ranged == Weapon::Count);
}

void Trials()
{
	static Chapter c; c.Fresh(OnLand(250.f, 900.f));
	CHECK(c.Touch("root-and-branch-stone", Verb::Trial)); c.Run(1.4f);
	for (int k = 0; k < 600 && (c.g.trial.tune.empty() || c.g.trial.shown < c.g.trial.tune.size()); ++k) { c.Tick(); }
	CHECK(c.g.trial.tune.size() == 3);
	// The wrong lamp: he is shown it again, and nothing else is lost.
	const SourceDef* s = c.g.Course(); CHECK(s != nullptr); if (!s) { return; }
	const int wrong = (c.g.trial.tune[0] + 1) % 5;
	c.Go(s->course[static_cast<size_t>(wrong) + 1], 8.f, [&] { return c.g.prompt.verb == Verb::Touch && c.g.prompt.thing == wrong; });
	CHECK(c.Press(Verb::Touch)); c.Run(0.1f);
	CHECK(c.g.trial.On() && c.g.trial.shown == 0 && c.Told("Not that one"));
	for (int k = 0; k < 60 * 110 && c.g.trial.On(); ++k) { c.Tick(); }
	CHECK(c.Told("Out of time") && !c.g.prog.trials.count("root-and-branch-stone"));
	CHECK(c.Play("root-and-branch"));
	Paid(c, "root-and-branch", Weapon::RootAndBranch);
}

// ---- Every rule, on a course of our own ----------------------------------------------------------------------------

/** The level clearing by the shrine of the Vale. */
Vec3 P(float x, float y, float up = 0.f) { return OnLand(240.f + x, 876.f + y, up); }
void Benches(QuestLog& q, const World& w)
{
	using namespace kit;
	constexpr Region here = Region::CedarVale;
	Bounty(q, w, "own-hunt", here, Weapon::VelvetAntler, "Own Hunt", "Wanted: somebody.", P(-14.f, 4.f), {{P(-10.f, 8.f), "It went east."}, {P(-6.f, 12.f), "It went on."}}, "own-lair", "It was never alone.");
	Commission(q, w, "own-work", here, Weapon::TimberDebt, "Own Work", "woodward", {{"a wedge", P(-4.f, 4.f), "lies"}, {"resin", P(-2.f, 6.f), "cut"}, {"a stolen haft", P(16.f, -14.f), "guarded:own-thieves"}}, "That will do.");
	Cache(q, w, "own-box", here, Weapon::NestThief, "Own Box", {{P(-12.f, -2.f), "A nest, drawn in chalk."}}, P(-12.f, -8.f), "still");
	const float up = 3.f;
	Marksman(q, w, "own-order", here, Weapon::HindsLeap, "Own Order", "bowyer", P(0.f, -4.f), {{P(12.f, 4.f, up), {}, 0.f, 2}, {P(12.f, -4.f, up), {}, 0.f, 1}, {P(12.f, -12.f, up), {}, 0.f, 3}}, 40.f, "order");
	Marksman(q, w, "own-quiet", here, Weapon::HindsLeap, "Own Quiet", "bowyer", P(-4.f, -4.f), {{P(10.f, 4.f, up), {}, 0.f, 0}, {P(10.f, -4.f, up), {}, 0.f, 0}, {P(10.f, -12.f, up), {}, 0.f, 0}}, 40.f, "silent");
	Marksman(q, w, "own-wind", here, Weapon::HindsLeap, "Own Wind", "bowyer", P(-8.f, -4.f), {{P(8.f, 4.f, up), {}, 0.f, 0}, {P(8.f, -4.f, up), {}, 0.f, 0}, {P(8.f, -12.f, up), {}, 0.f, 0}}, 40.f, "wind");
	RegionTrial(q, w, "own-fight", here, Weapon::RootAndBranch, "Own Fight", "tam", TrialKind::Fight, {P(6.f, 0.f)}, "own-ring", 120.f);
	RegionTrial(q, w, "own-race", here, Weapon::RootAndBranch, "Own Race", "tam", TrialKind::Race, {P(-6.f, -10.f), P(4.f, -10.f), P(12.f, 0.f), P(0.f, 8.f)}, "", 40.f);
	RegionTrial(q, w, "own-climb", here, Weapon::RootAndBranch, "Own Climb", "tam", TrialKind::Climb, {P(-8.f, 10.f), P(0.f, 12.f), P(6.f, 10.f), P(10.f, 6.f)}, "", 40.f);
}
void Lair(World& w)
{
	w.encounters.push_back({"own-lair", "The Own Beast", Region::CedarVale, OnLand(300.f, 905.f), 1400.f, {Foe::Hound}, {}, false});
	w.encounters.push_back({"own-thieves", "Own thieves", Region::CedarVale, P(16.f, -14.f), 900.f, {Foe::Watchman}, {}, false});
	w.encounters.push_back({"own-ring", "Own ring", Region::CedarVale, P(6.f, 0.f), 1400.f, {Foe::Husk, Foe::Husk, Foe::Watchman, Foe::Husk}, {}, false});
	QuestLog q; Benches(q, w); Furnish(w, q.sources);
}
void Rules()
{
	static Chapter c(Lair);
	c.g.quests.more = {Benches}; c.weak = true;
	c.Fresh(P(-10.f, 0.f));
	int faults = 0;
	for (const std::string& f : SourceFaults(c.g.quests, c.world)) { if (f.find("given twice") == std::string::npos && f.rfind("own-", 0) == 0) { std::printf("  %s\n", f.c_str()); ++faults; } }
	CHECK(faults == 0);
	// The quarry is only out while the hunt is on, and signs may be passed by.
	c.Near(OnLand(300.f, 905.f), 1500.f); c.Run(1.f); CHECK(c.Out("own-lair") == 0);
	CHECK(c.Touch("own-hunt-board", Verb::Use)); c.Run(0.3f);
	CHECK(c.Touch("own-hunt-sign-1", Verb::Use)); c.Run(0.2f); CHECK(c.Told("It went east.") && c.g.quests.Line("own-hunt").rfind("It went east.", 0) == 0);
	CHECK(c.g.quests.Markers("own-hunt").size() == 1 && Dist(c.g.quests.Markers("own-hunt")[0], P(-10.f, 8.f)) < 1.f);
	c.Near(OnLand(300.f, 905.f), 1500.f); c.Run(1.f); CHECKM(c.Out("own-lair") == 1, "%d of the quarry are out", c.Out("own-lair"));
	c.Stand(OnLand(300.f, 905.f), 60.f, [&] { return c.g.quests.Done("own-hunt"); });
	CHECK(c.g.quests.Done("own-hunt") && c.Told("It was never alone.") && c.g.prog.Owns(Weapon::VelvetAntler));
	c.Teleport(OnLand(-300.f, 0.f)); c.Run(1.f); c.Near(OnLand(300.f, 905.f), 1500.f); c.Run(1.f); CHECK(c.Out("own-lair") == 0);
	// Whoever holds what the smith wants is out as long as he wants it.
	c.Near(P(16.f, -14.f), 700.f); c.Run(0.5f); CHECK(c.Out("own-thieves") == 0);
	CHECK(c.Play("own-work") && c.Told("That will do.") && c.g.prog.Owns(Weapon::TimberDebt));
	CHECK(c.Play("own-box") && c.g.prog.Owns(Weapon::NestThief));
	// In their order, and a wrong one hangs them all up again.
	c.Fresh(P(-10.f, 0.f)); c.g.quests.more = {Benches};
	int reset = 0;
	CHECK(c.Course("own-order") && c.g.quests.Done("own-order"));
	CHECK(c.Touch("own-order-stone", Verb::Trial)); c.Go(P(0.f, -4.f), 2.f);
	{
		Pad draw; if (!IsRanged(c.d.hero.Current())) { draw.ranged = true; c.Tick(draw); c.Run(0.4f); }
		for (int k = 0; k < 600 && c.g.trial.On() && !reset; ++k) { c.Look(P(12.f, -12.f, 3.f)); Pad p; p.guard = true; const AimState& a = c.d.hero.aim; p.lightHeld = !(a.pull >= 1.f && a.full > 0.25f) && a.recover <= 0.f; c.Tick(p); reset += c.Told("Not that one yet") ? 1 : 0; }
	}
	CHECKM(reset > 0, "the third mark counts as the first");
	for (int k = 0; k < 60 * 45 && c.g.trial.On(); ++k) { c.Tick(); }
	// Without a sound: a gun is left at home, and a bow is lent for it. The third miss ends it.
	c.Fresh(P(-10.f, 0.f)); c.g.prog.Grant(Weapon::GateMusket); c.g.prog.ranged = c.d.hero.ranged = Weapon::GateMusket;
	CHECK(c.Course("own-quiet")); CHECK(c.Told("Yours can be heard") && c.g.prog.ranged == Weapon::GateMusket && c.d.hero.ranged == Weapon::GateMusket);
	c.said.clear(); CHECK(c.Touch("own-quiet-stone", Verb::Trial)); c.Go(P(-4.f, -4.f), 2.f);
	{
		if (!IsRanged(c.d.hero.Current())) { Pad draw; draw.ranged = true; c.Tick(draw); c.Run(0.4f); }
		for (int k = 0; k < 1500 && c.g.trial.On(); ++k) { c.Look(P(-20.f, 10.f, 1.f)); Pad p; p.guard = true; const AimState& a = c.d.hero.aim; p.lightHeld = !(a.pull >= 1.f && a.full > 0.1f) && a.recover <= 0.f; c.Tick(p); }
	}
	CHECKM(c.Told("Three misses"), "it goes on after three misses");
	CHECK(c.Course("own-wind"));
	for (const char* id : {"own-fight", "own-race", "own-climb"}) { c.Fresh(P(-10.f, 0.f)); CHECKM(c.Play(id) && c.g.prog.Owns(Weapon::RootAndBranch), "%s", id); }
	// The foes of a trial are nowhere else.
	c.Fresh(P(6.f, 0.f)); c.Run(1.f); CHECK(c.Out("own-ring") == 0);
}

/** One of everything that can be wrong with a call, so that the checker is worth something. */
void Wrong(QuestLog& q, const World& w)
{
	using namespace kit;
	constexpr Region here = Region::CedarVale;
	Bounty(q, w, "bad-hunt", here, Weapon::TenNails, "Bad", "Wanted.", P(0.f, 0.f), {{P(1.f, 1.f), "One."}}, "nobody", "");
	Commission(q, w, "bad-work", here, Weapon::TimberDebt, "Bad", "nobody-at-all", {{"air", P(0.f, 0.f, 9.f), "stolen"}, {"a thing with far too long a name for a prompt", P(2.f, 0.f), "lies"}}, "Hm.");
	Cache(q, w, "bad-box", here, Weapon::NestThief, "Bad", {}, P(3.f, 0.f), "pancakes");
	Marksman(q, w, "bad-marks", here, Weapon::HindsLeap, "Bad", "tam", P(0.f, 0.f), {{P(1.f, 0.f, 2.f), {}, 0.f, 1}, {P(90.f, 0.f, 2.f), {}, 0.f, 1}, {P(0.f, 9.f, -8.f), {}, 0.f, 1}}, 5.f, "order");
	RegionTrial(q, w, "bad-race", here, Weapon::HindsLeap, "Bad", "tam", TrialKind::Race, {P(0.f, 0.f), P(5.f, 0.f)}, "", 5.f);
	RegionTrial(q, w, "bad-lamps", here, Weapon::RootAndBranch, "Bad", "tam", TrialKind::Puzzle, {P(0.f, 0.f), P(5.f, 0.f)}, "", 50.f);
}
void Faulty()
{
	Checked();
	static Rig r([](World& w) { QuestLog q; Wrong(q, w); Furnish(w, q.sources); });
	r.g.quests.more = {Wrong}; r.g.NewGame();
	size_t n = 0;
	for (const std::string& f : SourceFaults(r.g.quests, r.world)) { n += f.rfind("bad-", 0) == 0 ? 1 : 0; }
	CHECKM(n >= 20, "only %zu of the faults are found", n);
}
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const std::pair<const char*, void (*)()> parts[] = {{"faults", Faulty}, {"bounty", Bounties}, {"commission", Commissions}, {"cache", Caches}, {"marksman", Marks}, {"trial", Trials}, {"rules", Rules}};
	for (const auto& [name, part] : parts) { if (!std::strcmp(what, "all") || !std::strcmp(what, name)) { part(); } }
	return Done("sources");
}
