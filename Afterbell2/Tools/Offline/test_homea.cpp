// The first shore, part one: what there is to do in Crownreach, the Cedar Vale and the Drowned Harbor besides the deeds, played with the keys a player has.
// Every quest is begun by its giver, lost once and loaded once in the middle of every kind of step, and looked at again when it is over.
// parts: street seal spirit reed oil wicks antlers debt nest hinds pinch lead eelgrass bottles wall
#include "ab/Sound.h"
#include "chapter.h"
#include <cstring>
using namespace ab;

namespace
{
struct Shore : Chapter
{
	const Thing& Of(const std::string& id) const { const Thing* t = world.FindThing(id); static const Thing none; CHECKM(t, "there is no %s", id.c_str()); return t ? *t : none; }
	/** Loses a fight where he stands, and comes back at the last place that was safe. */
	bool Dies()
	{
		d.invincible = false;
		const int foe = d.AddFoe(Foe::Watchman, g.stride.pos + Vec3(200.f, 0.f, 0.f), 180.f, 900, 1.f);
		for (int i = 0; i < 60 * 40 && g.phase == Phase::Play; ++i) { g.duel.hero.hp = std::min(g.duel.hero.hp, 0.5f); if (Fighter* f = d.Find(foe)) { f->aware = true; } Tick(); }
		const bool lost = g.phase != Phase::Play;
		for (int i = 0; i < 60 * 20 && g.phase != Phase::Play; ++i) { Tick(); }
		d.invincible = true; Run(0.5f);
		return lost && g.phase == Phase::Play;
	}
	/** The first half of a step, as far as there is one. */
	void Begun(const std::string& quest)
	{
		const QuestStep* s = g.quests.Current(quest);
		if (!s) { return; }
		if ((s->goal == Goal::Use || s->goal == Goal::Order || s->goal == Goal::Hunt) && s->targets.size() > 1) { std::string first; for (const std::string& t : s->targets) { if (first.empty() && !g.quests.State(quest)->got.count(t)) { first = t; } } CHECKM(Touch(first, Verb::Use), "%s: cannot use %s", quest.c_str(), first.c_str()); Run(0.3f); }
		if (s->goal == Goal::Escort) { const std::string who = s->who; const Vec3 from = Of(who).pos; Near(from, 300.f); Beside([&] { return world.FindThing(who)->pos; }, 40.f, [&] { return g.quests.State(quest)->along > 0; }); }
		if (s->goal == Goal::Defend) { const Vec3 at = s->at; Near(at, 300.f); Stand(at, 6.f, [] { return false; }); }
		if (s->goal == Goal::Carry) { const std::string what = s->targets[0]; CHECKM(Touch(what, Verb::Lift), "%s: cannot lift %s", quest.c_str(), what.c_str()); Run(0.5f); }
	}
	/** Every step of a quest, up to one of them. Once for each kind he is beaten in the middle of it, and once the machine goes off. */
	bool Whole(const std::string& quest, const std::string& until = "")
	{
		const QuestDef* def = g.quests.Def(quest);
		if (!def) { CHECKM(false, "there is no %s", quest.c_str()); return false; }
		if (!g.quests.State(quest) && !def->giver.empty()) { for (int k = 0; k < 6 && !g.quests.State(quest); ++k) { Touch(def->giver, Verb::Talk); Run(0.2f); } }
		CHECKM(g.quests.State(quest), "%s does not begin", quest.c_str());
		for (int k = 0; k < 20 && g.quests.Active(quest) && (until.empty() || At(quest) != until); ++k)
		{
			const std::string at = At(quest);
			const QuestStep s = *g.quests.Current(quest);
			CHECKM(Marked(quest), "%s, %s: no line or no place on the map", quest.c_str(), at.c_str());
			if (s.goal != Goal::Talk && lost.insert(s.goal).second)
			{
				Begun(quest);
				if (At(quest) != at) { continue; }
				const int got = Got(quest), along = g.quests.State(quest)->along;
				CHECKM(Dies() && At(quest) == at && Got(quest) == got && g.quests.State(quest)->along == along, "%s, %s: after a lost fight it stands at %s with %d of %d", quest.c_str(), at.c_str(), At(quest).c_str(), Got(quest), got);
				CHECKM(Crash() && At(quest) == at && Got(quest) == got, "%s, %s: after a crash it stands at %s with %d of %d", quest.c_str(), at.c_str(), At(quest).c_str(), Got(quest), got);
			}
			if (!Step(quest)) { CHECKM(false, "%s stays at %s: '%s'", quest.c_str(), at.c_str(), g.quests.Line(quest).c_str()); return false; }
			CHECKM(Reload(), "%s: after %s a reload changes something", quest.c_str(), at.c_str());
		}
		return until.empty() ? g.quests.Done(quest) : At(quest) == until;
	}
	/** What somebody says in so many talks, one after the other. */
	bool Speaks(const std::string& who, const std::string& what, int talks = 5) { for (int k = 0; k < talks; ++k) { if (Says(who).find(what) != std::string::npos) { return true; } } return false; }
	/** A save from before there was a choice: the deed is done, and nothing else is known. */
	void Old(const std::string& deed, const Vec3& at) { Fresh(at); QuestSave s; s.done = true; g.prog.quests[deed] = s; const std::string t = g.SaveText(); std::string e; CHECK(g.LoadGame(t, "", e)); d.invincible = true; Run(0.5f); CHECK(Reload()); }
	/** Turns the clock. */
	void Hour(float h) { g.prog.hour = h; Run(0.5f); }
	/** Up something steep with his hands, as anybody would: at it, and jump. */
	bool Climb(const Vec3& from, const Vec3& to, float seconds)
	{
		Teleport(from); Run(0.3f);
		for (float t = 0.f; t < seconds && !(Dist2D(to, g.stride.pos) < 150.f && std::fabs(to.z - g.stride.pos.z) < 250.f && g.stride.grounded); t += 1.f / 60.f) { Pad p; p.move = Norm(Flat(to - g.stride.pos)); p.jumpHeld = true; p.jump = std::fmod(t, 0.8f) < 0.02f; Tick(p); }
		return Dist2D(to, g.stride.pos) < 200.f && std::fabs(to.z - g.stride.pos.z) < 300.f;
	}
	/** How often a place makes this sound within so many seconds. */
	int Rings(const char* sound, float seconds)
	{
		const int want = FindSound(sound); int n = 0;
		for (float t = 0.f; t < seconds; t += 1.f / 60.f) { Tick(); for (const Event& e : g.events) { n += e.type == Ev::PropHit && e.a == want && std::string(e.tag) == "place" ? 1 : 0; } }
		return n;
	}
	/**
	 * A weapon with a source of its own, from the first word to the hand. In the middle he is beaten once and the machine goes off once, and neither costs him what he had.
	 * `way` says how he gets at what can only be reached on foot and by hand; without it he is set down there.
	 */
	void Earn(const std::string& quest, Weapon w, const std::string& after, const std::function<void()>& way = nullptr)
	{
		const char* id = quest.c_str();
		const QuestDef* def = g.quests.Def(quest);
		CHECKM(def, "there is no %s", id); if (!def) { return; }
		const bool paper = def->giver == quest + "-board", loose = def->giver.empty();
		if (paper) { CHECKM(Touch(def->giver, Verb::Use), "%s: the notice cannot be taken", id); Run(0.3f); }
		else if (!loose) { for (int k = 0; k < 6 && !g.quests.State(quest); ++k) { Touch(def->giver, Verb::Talk); Run(0.2f); } }
		const QuestStep first = def->steps[0];
		if (first.goal == Goal::Trial) { CHECKM(Touch(first.targets[0], Verb::Trial) && g.trial.On(), "%s: the stone does nothing", id); Run(3.f); }
		else { CHECKM(Touch(first.targets[0], Verb::Use), "%s: %s does nothing", id, first.targets[0].c_str()); Run(0.3f); }
		CHECKM(g.quests.Active(quest) && Marked(quest), "%s has not begun, or has no place on the map", id);
		// Beaten where somebody can get at him, and not on top of a tower.
		if (first.goal != Goal::Trial) { Near(Of(loose ? first.targets[0] : def->giver).pos, 400.f); }
		const int got = Got(quest);
		CHECKM(Dies() && !g.trial.On() && g.quests.Active(quest) && Got(quest) == got, "%s: a lost fight costs him something", id);
		CHECKM(Crash() && g.quests.Active(quest) && Got(quest) == got && !g.prog.Owns(w), "%s: after a crash it is not where it was", id);
		if (way) { way(); }
		const bool played = Play(quest);
		if (!played && g.quests.State(quest)) { for (const std::string& t : first.targets) { std::printf("  %s %s\n", t.c_str(), g.quests.State(quest)->got.count(t) ? "has been seen to" : "is still to do"); } }
		CHECKM(played, "%s stays where it is: '%s'", id, g.quests.Line(quest).c_str());
		for (int again = 0; again < 2; ++again) { CHECKM(g.quests.Done(quest) && g.prog.Owns(w), "%s: %s is not his", id, GetWeapon(w).name); CHECK(Reload()); }
		if (!after.empty()) { CHECKM(Speaks(def->giver, after), "%s: %s has nothing to say about it", id, def->giver.c_str()); }
		if (paper || loose) { for (const std::string& t : first.targets) { CHECKM(!Shown(t), "%s: %s is still there", id, t.c_str()); } }
	}
	std::set<Goal> lost;
};

/** The first streets, from the roof on which he wakes to the box on the courier's hall, on foot. */
void Street(Shore& r)
{
	Game& g = r.g;
	g.NewGame(); g.SkipIntro(); g.view = {}; r.d.invincible = true; r.Run(0.5f); r.said.clear();
	const float t0 = r.time;
	CHECKM(r.Touch("note-ribbon", Verb::Read) && r.Told("I have a bet"), "%s", "the ribbon cannot be read");
	// Off the roof the way everybody goes: straight at the man who shouts.
	r.Go(r.Of("pell").pos, 6.f); CHECK(r.Walk(r.Of("pell").pos, 60.f, 200.f)); r.Run(0.5f);
	CHECKM(r.Told("Down here. I have a roof key"), "%s", "Pell does not call him");
	CHECK(r.Press(Verb::Talk) && g.quests.Active("roof-key"));
	while (g.quests.timed == "roof-key") { const Vec3 flag = g.quests.course[g.quests.mark]; if (!r.Walk(flag, 60.f, 400.f)) { break; } r.Tick(); }
	if (g.prog.quests["roof-key"].step == 0) { r.Clear(120.f); CHECK(r.Touch("pell", Verb::Talk)); while (g.quests.timed == "roof-key") { if (!r.Walk(g.quests.course[g.quests.mark], 60.f, 400.f)) { break; } r.Tick(); } }
	CHECKM(g.prog.quests["roof-key"].step == 1, "%s", "the race is not won");
	// Back through the market street, past the bench.
	CHECK(r.Walk(OnLand(1.f, -58.f), 120.f, 200.f)); r.Run(0.3f);
	CHECKM(r.Told("put your thumb on this"), "%s", "the seal-cutter does not call him");
	CHECK(!g.quests.Active("pells-seal"));
	CHECKM(r.Walk(OnLand(-170.f, -22.f, 4.7f), 200.f, 300.f), "%s", "no way up to the hall roof"); r.Run(0.3f);
	CHECKM(g.quests.Done("roof-key") && g.quests.Active("pells-seal") && g.prog.tracked == "pells-seal" && r.Shown("hall-box"), "%s", "the box on the roof does not begin anything");
	CHECK(r.Touch("hall-box", Verb::Use, true) && r.Told("the seal that went missing") && r.At("pells-seal") == "letters");
	for (int i = 1; i <= 3; ++i) { CHECK(r.Touch("hall-letter-" + std::to_string(i), Verb::Use, true)); }
	CHECK(r.At("pells-seal") == "whose" && r.Told("I have looked everywhere but up"));
	r.said.clear();
	CHECK(r.Walk(r.Of("pell").pos, 200.f, 200.f)); r.Run(0.5f);
	CHECKM(r.Told("Do not say up") && r.Go(r.Of("pell-bag").pos, 8.f, [&] { return g.prompt.verb == Verb::Decide; }), "%s", "Pell does not ask for his seal");
	CHECKM(r.Touch("pell", Verb::Talk), "%s", "nobody can talk to Pell while he waits for an answer");
	std::printf("  from the first roof to the first decision in %.0f s on foot\n", static_cast<double>(r.time - t0));
}

/** Pell's seal, both ways, out of a new game and out of an old one. */
void Seal(Shore& r)
{
	Game& g = r.g;
	for (int side = 0; side < 2; ++side)
	{
		r.Old("roof-key", r.Of("pell").pos + Vec3(300.f, 0.f, 0.f));
		CHECKM(g.quests.Active("pells-seal"), "%s", "an old save is not offered the seal");
		r.sides["pell-seal"] = side;
		CHECK(!r.On(LayerOf(Region::Crownreach, 4)) && !r.On(LayerOf(Region::Crownreach, 5)) && !r.Shown("emil") && !g.quests.Quiet("market-watch"));
		CHECK(r.Whole("pells-seal", "whose"));
		// Asked back once, and no is an answer.
		CHECK(r.Touch(side ? "captain" : "pell", Verb::Talk)); r.Near(r.Of(side ? "gate-book" : "pell-bag").pos, 130.f); CHECK(r.Press(Verb::Decide)); r.Run(0.2f); g.Answer(false); r.Run(0.3f);
		CHECK(r.At("pells-seal") == "whose" && g.quests.Chosen("pell-seal").empty());
		CHECK(r.Whole("pells-seal") && g.quests.Chosen("pell-seal", side ? "captain" : "pell"));
		for (int again = 0; again < 2; ++again)
		{
			CHECK(r.On(LayerOf(Region::Crownreach, 4)) == (side == 0) && r.On(LayerOf(Region::Crownreach, 5)) == (side == 1));
			CHECK(r.Shown("emil") == (side == 1) && g.quests.Quiet("market-watch") == (side == 1));
			CHECK(r.Reload());
		}
		CHECK(side ? r.Speaks("captain", "Three are home") : r.Speaks("captain", "nothing to close them with"));
		CHECK(r.Speaks("sen", side ? "three loaves" : "he still owes me a pot"));
		CHECK(r.Speaks("old-ferry-hand", "post for the boats") == (side == 0) && r.Speaks("quartermaster", "Three more bowls") == (side == 1));
		if (side) { CHECK(r.Speaks("emil", "It is yellow")); }
	}
	CHECK(r.Whole("blank-stone"));
	CHECKM(g.prog.Owns(Weapon::SealCutter) && r.Shown("note-childs-seal") && r.On(LayerOf(Region::Crownreach, 6)) && Dist2D(r.Of("nao").pos, OnLand(2.f, -57.f)) < 100.f, "%s", "the bench is not what it was made to be");
	CHECK(r.Touch("note-childs-seal", Verb::Read) && r.Told("The fourth has a mistake in it") && r.Speaks("nao", "Nine of them gave me onions") && r.Speaks("toma", "Three strokes smooth") && r.Speaks("fruit-seller", "onions for eleven houses"));
}
/** The blind spirit is home, and there is a cord to tie. */
void Spirit(Shore& r)
{
	Game& g = r.g;
	const Layer kept = LayerOf(Region::CedarVale, 4), gone = LayerOf(Region::CedarVale, 5);
	for (int side = 0; side < 2; ++side)
	{
		r.Old("blind-spirit", r.Of("tam").pos + Vec3(700.f, 0.f, 0.f)); r.Run(0.5f);
		CHECKM(r.Told("It has not sat down once") && !g.quests.State("spirit-road"), "%s", "Tam does not ask an old friend");
		r.sides["vale-spirit"] = side; r.lost.clear();
		CHECK(r.Whole("spirit-road", "cord"));
		// The cord in his hands, and both places to bring it to.
		CHECK(r.Touch("spirit-cord", Verb::Lift) && g.quests.Markers("spirit-road").size() == 2);
		r.Near(r.Of(side ? "cord-gate" : "cord-bell").pos, 180.f); CHECK(r.Press(Verb::Decide)); r.Run(0.2f); g.Answer(false); r.Run(0.3f);
		CHECK(r.At("spirit-road") == "cord" && g.quests.Chosen("vale-spirit").empty());
		CHECK(r.Whole("spirit-road") && g.quests.Chosen("vale-spirit", side ? "go" : "keep"));
		for (int again = 0; again < 2; ++again)
		{
			CHECK(r.On(kept) == (side == 0) && r.On(gone) == (side == 1) && r.Shown("road-spirit") == (side == 0) && r.Shown("fumi") == (side == 1) && r.Shown("wada") == (side == 1));
			CHECK(g.quests.Quiet("vale-veiled") && g.quests.Held("vale-shapes") == (side == 0));
			CHECK(r.Reload());
		}
		CHECK(r.Speaks("tam", side ? "It is a very big quiet" : "I can hear it wipe its feet") && r.Speaks("cedar-monk", side ? "I have not untied them" : "neither of us knew how to stop"));
		CHECK(r.Speaks("orla", side ? "It was humming" : "I told it the mill was shut"));
		if (side) { CHECK(r.Speaks("wada", "slept through eight") && !g.quests.Stock("fumi").empty()); r.Teleport(OnLand(366.f, 910.f)); r.Run(1.f); CHECK(r.Out("vale-shapes") == 2);
			r.Hour(19.9f); r.Teleport(OnLand(262.f, 910.f)); const int rung = r.Rings("bell", 9.4f * Sky::kHour); CHECKM(rung == 1, "the bell rings %d times in a night", rung); }
		else { CHECK(r.Speaks("road-spirit", "bows")); r.Hour(22.f); r.Teleport(OnLand(234.f, 866.f)); r.Run(1.f); const Vec3 a = r.Of("road-spirit").pos; r.Run(6.f); CHECKM(Dist2D(a, g.ThingPos(static_cast<size_t>(r.world.ThingIndex("road-spirit")))) > 200.f, "%s", "it does not walk the road at night"); }
	}
}

/** Three reeds, the last of them answered. */
void Reed(Shore& r)
{
	Game& g = r.g;
	r.Fresh(r.Of("isko").pos + Vec3(-1500.f, 0.f, 0.f)); CHECK(r.Walk(r.Of("isko").pos, 20.f, 250.f)); r.Run(0.5f);
	CHECK(r.Told("That is the one I mean"));
	for (int k = 0; k < 3; ++k) { CHECK(r.Touch("isko", Verb::Talk)); r.Run(0.2f); }
	CHECK(r.At("third-reed") == "set");
	// The wrong one first, and it says so.
	CHECK(r.Touch("reed-mid", Verb::Use) && r.Got("third-reed") == 0 && r.Told("they quarrel"));
	CHECK(r.Touch("reed-low", Verb::Use) && r.Got("third-reed") == 1);
	CHECKM(r.Climb(OnLand(285.f, 803.f), r.Of("reed-high").pos, 40.f), "the crag is not climbed: %.0f %.0f %.0f", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100);
	CHECK(r.Go(r.Of("reed-high").pos, 5.f, [&] { return g.prompt.verb == Verb::Use && g.prompt.thing == r.world.ThingIndex("reed-high"); }) && r.Press(Verb::Use) && r.Got("third-reed") == 2);
	CHECK(r.Reload() && r.Whole("third-reed"));
	for (int again = 0; again < 2; ++again) { CHECK(g.prog.Owns(Weapon::PilgrimsReed) && r.On(LayerOf(Region::CedarVale, 6)) && Dist2D(r.Of("isko").pos, OnLand(242.6f, 925.4f)) < 100.f); CHECK(r.Reload()); }
	CHECK(r.Speaks("isko", "It is a system") && r.Speaks("bowyer", "calls it an instrument"));
}
/** One cask, and two who could burn it. */
void Oil(Shore& r)
{
	Game& g = r.g;
	const Layer living = LayerOf(Region::DrownedHarbor, 4), dead = LayerOf(Region::DrownedHarbor, 5);
	r.Fresh(r.Of("mara").pos + Vec3(300.f, 0.f, 0.f));
	CHECKM(r.On(Layer::DocksDark) && !r.On(Layer::DocksLit), "%s", "the lamps burn before anybody has lit them");
	for (int side = 0; side < 2; ++side)
	{
		r.Old("tide-lamps", r.Of("mara").pos + Vec3(700.f, 0.f, 0.f));
		// She does not shout into a fight, and there may be somebody on the quay who wants one.
		for (int k = 0; k < 60 * 12 && !r.Told("We have to talk about oil"); ++k) { r.Tick(); }
		CHECKM(r.Told("We have to talk about oil") && r.On(Layer::DocksLit) && !r.On(Layer::DocksDark) && !r.On(living) && !r.On(dead), "%s", "an old save is not offered the oil");
		r.sides["harbor-oil"] = side; r.lost.clear();
		CHECK(!r.Shown("juro") && r.Whole("short-oil", "cask") && r.Shown("juro") && r.Speaks("juro", "Frying stops at nine"));
		// The cask on foot, from where it stands, and once set down on the way.
		CHECK(r.Touch("oil-cask", Verb::Lift)); const Vec3 to = r.Of(side ? "lamp-store" : "quay-light").pos;
		r.Go(to, 2.f); CHECK(r.Press(Verb::Drop)); r.Run(0.3f); CHECK(r.Reload() && r.Touch("oil-cask", Verb::Lift));
		CHECK(r.Go(to, 40.f, [&] { return g.prompt.verb == Verb::Decide; }) && r.Press(Verb::Decide)); r.Run(0.2f); g.Answer(false); r.Run(0.3f);
		CHECK(r.At("short-oil") == "cask" && g.quests.Chosen("harbor-oil").empty());
		CHECK(r.Whole("short-oil") && g.quests.Chosen("harbor-oil", side ? "dead" : "living"));
		for (int again = 0; again < 2; ++again)
		{
			CHECK(r.On(living) == (side == 0) && r.On(dead) == (side == 1) && r.On(Layer::DocksLit) == (side == 1) && r.On(Layer::DocksDark) == (side == 0));
			CHECK(r.Shown("juro") == (side == 0) && r.Shown("gesa") == (side == 1) && g.quests.Quiet("harbor-husks") == (side == 1));
			CHECK(r.Reload());
		}
		// The pier that came with the lamps is there either way.
		{ const Vec3 pier(-133000.f, 30000.f, 400.f); CHECKM(r.world.Ground(pier, 400.f) > 220.f, "%s", "the new pier has gone with the lamps"); }
		CHECK(r.Speaks("mara", side ? "It was wasted on paper" : "It takes one breath") && r.Speaks("dockhand-00", side ? "It is a scandal" : "I can see how old my coat is"));
		if (side) { CHECK(r.Speaks("gesa", "tied it to the post") && r.Speaks("harbor-boy", "He was called Biscuit")); }
		else { CHECK(r.Speaks("juro", "tastes of five boats") && r.Speaks("net-mender", "Torn nets") && !g.quests.Stock("juro").empty()); }
	}
	// A new game after a choice: nothing of it is left.
	g.NewGame(); g.SkipIntro(); r.Run(0.5f);
	CHECK(r.On(Layer::DocksDark) && !r.On(Layer::DocksLit) && !r.On(living) && !r.On(dead));
}

/** A lamp over the flats, a swim, and high water. */
void Wicks(Shore& r)
{
	Game& g = r.g;
	r.Fresh(r.Of("sabo").pos + Vec3(1300.f, 0.f, 0.f)); CHECK(r.Walk(r.Of("sabo").pos, 20.f, 250.f)); r.Run(0.5f);
	CHECK(r.Told("Steady hands"));
	for (int k = 0; k < 3; ++k) { CHECK(r.Touch("sabo", Verb::Talk)); r.Run(0.2f); }
	CHECK(r.At("three-wicks") == "flame");
	while (g.tideHigh || g.tideLeft < 60.f) { r.Tick(); }
	// Dropped, and there is another. Then all the way on foot, over the flats.
	CHECK(r.Touch("wick-lamp", Verb::Lift)); r.said.clear(); r.Teleport(g.stride.pos + Vec3(0.f, 0.f, 1500.f)); r.Run(2.5f);
	CHECK(g.quests.hands.empty() && r.Told("Sabo is lighting another") && r.At("three-wicks") == "flame");
	CHECK(r.Touch("wick-lamp", Verb::Lift));
	const float t0 = r.time;
	CHECKM(r.Go(r.Of("wick-red").pos, 60.f, [&] { return g.prompt.verb == Verb::Place; }) && r.Press(Verb::Place), "the lamp is not brought over: he stands at %.0f %.0f", g.stride.pos.x / 100, g.stride.pos.y / 100); r.Run(0.3f);
	std::printf("  the lamp crosses the flats in %.0f s\n", static_cast<double>(r.time - t0));
	CHECK(r.At("three-wicks") == "out" && r.Reload());
	// Out through the water, and nowhere to stand.
	r.Teleport(OnLand(-1352.f, 230.f)); r.Run(0.3f);
	const Vec3 white = r.Of("wick-white").pos; float up = 0.f;
	for (float t = 0.f; t < 90.f && g.prompt.thing != r.world.ThingIndex("wick-white"); t += 1.f / 60.f) { Pad p; p.move = Norm(Flat(white - g.stride.pos)); p.jumpHeld = true; p.jump = std::fmod(t, 0.8f) < 0.02f; r.Tick(p); up = t; }
	CHECKM(g.prompt.thing == r.world.ThingIndex("wick-white") && r.Press(Verb::Use), "he does not get to the white wick: %.0f %.0f %.1f", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100); r.Run(0.3f);
	std::printf("  and swims out to the jetty in %.0f s\n", static_cast<double>(up));
	CHECK(r.Got("three-wicks") == 1 && !r.Shown("kaya") && r.Whole("three-wicks"));
	for (int again = 0; again < 2; ++again) { CHECK(g.prog.Owns(Weapon::Wicklighter) && r.On(LayerOf(Region::DrownedHarbor, 6)) && !r.On(LayerOf(Region::DrownedHarbor, 1)) && r.Shown("kaya")); CHECK(r.Reload()); }
	CHECK(r.Speaks("sabo", "He holds it like a fish") && r.Speaks("kaya", "There were eighty-eight") && r.Speaks("harbor-boy", "It is the not talking"));
}

void Antlers(Shore& r)
{
	r.Fresh(r.Of("velvet-antler-board").pos + Vec3(300.f, 0.f, 0.f));
	r.Earn("velvet-antler", Weapon::VelvetAntler, "", [&r]
	{
		// The trail on foot, from sign to sign, by what the signs say.
		for (int i = 1; i <= 3; ++i) { const std::string sign = "velvet-antler-sign-" + std::to_string(i); if (i > 1) { CHECKM(r.Go(r.Of(sign).pos, 60.f, [&] { return r.g.prompt.thing == r.world.ThingIndex(sign); }) && r.Press(Verb::Use), "no way to %s", sign.c_str()); r.Run(0.3f); } else { r.Teleport(r.Of(sign).pos); } }
	});
	CHECKM(r.Told("sets it down with great care"), "%s", "the man in the stag's head says nothing");
}
void Debt(Shore& r)
{
	r.Fresh(r.Of("etta").pos + Vec3(-1300.f, 0.f, 0.f)); CHECK(r.Walk(r.Of("etta").pos, 20.f, 250.f)); r.Run(0.5f);
	CHECKM(r.Told("You have not got the axe for it"), "%s", "the axe-smith does not call him");
	r.Earn("timber-debt", Weapon::TimberDebt, "twelve years of wood", [&r]
	{
		CHECKM(r.Climb(OnLand(143.f, 940.f), r.Of("timber-debt-want-3").pos, 60.f), "nobody gets up the crag: %.0f %.0f %.0f", r.g.stride.pos.x / 100, r.g.stride.pos.y / 100, r.g.stride.pos.z / 100);
		CHECKM(r.g.prompt.thing == r.world.ThingIndex("timber-debt-want-3") && r.Press(Verb::Use), "%s", "the whetstone cannot be reached from up there"); r.Run(0.3f);
		CHECK(r.Got("timber-debt") == 2);
	});
}
void Nest(Shore& r)
{
	r.Fresh(r.Of("nest-thief-sign-1").pos + Vec3(300.f, 0.f, 0.f));
	CHECK(!r.g.quests.State("nest-thief"));
	r.Earn("nest-thief", Weapon::NestThief, "", [&r]
	{
		for (int i = 2; i <= 3; ++i) { const std::string sign = "nest-thief-sign-" + std::to_string(i); CHECKM(r.Go(r.Of(sign).pos, 40.f, [&] { return r.g.prompt.thing == r.world.ThingIndex(sign); }) && r.Press(Verb::Use), "no way to %s", sign.c_str()); r.Run(0.3f); }
		const Vec3 nest = r.Of("nest-thief-cache").pos;
		CHECKM(r.Climb(OnLand(276.f, 878.f), nest, 60.f), "nobody gets up the pagoda: %.0f %.0f %.0f", r.g.stride.pos.x / 100, r.g.stride.pos.y / 100, r.g.stride.pos.z / 100);
	});
}
void Hinds(Shore& r)
{
	r.Fresh(r.Of("yuki").pos + Vec3(-300.f, 0.f, 0.f));
	r.Earn("hinds-leap", Weapon::HindsLeap, "I did not know where to look");
}
void Pinch(Shore& r)
{
	r.Fresh(r.Of("crab-claws-board").pos + Vec3(300.f, 0.f, 0.f));
	r.Earn("crab-claws", Weapon::CrabClaws, "", [&r]
	{
		for (int i = 2; i <= 3; ++i) { const std::string sign = "crab-claws-sign-" + std::to_string(i); CHECKM(r.Go(r.Of(sign).pos, 40.f, [&] { return r.g.prompt.thing == r.world.ThingIndex(sign); }) && r.Press(Verb::Use), "no way to %s", sign.c_str()); r.Run(0.3f); }
	});
	CHECKM(r.Told("But I am very quick"), "%s", "Old Pinch says nothing");
}
void Lead(Shore& r)
{
	r.Fresh(r.Of("ulla").pos + Vec3(-1300.f, 0.f, 0.f)); CHECK(r.Walk(r.Of("ulla").pos, 20.f, 250.f)); r.Run(0.5f);
	CHECKM(r.Told("How deep is it where you come from"), "%s", "the lead-caster does not call him");
	for (int k = 0; k < 6 && !r.g.quests.State("sounding-lead"); ++k) { r.Touch("ulla", Verb::Talk); r.Run(0.2f); }
	CHECKM(r.Climb(OnLand(-1312.f, 249.f), r.Of("sounding-lead-want-1").pos, 60.f), "nobody gets up the tower: %.0f %.0f %.0f", r.g.stride.pos.x / 100, r.g.stride.pos.y / 100, r.g.stride.pos.z / 100);
	r.Earn("sounding-lead", Weapon::SoundingLead, "The sea is tidying", [&r]
	{
		// The chain is taken from those who have it, after a fight.
		for (const Encounter& e : r.world.encounters) { if (e.id == "chain-men") { r.Near(e.pos, e.radius + 300.f); CHECK(r.Stand(e.pos, 90.f, [&] { return r.g.prog.cleared.count(e.id) > 0; })); } }
		CHECK(r.Touch("sounding-lead-want-2", Verb::Use)); r.Run(0.3f);
		// The sand lies under water for half of the time, and says so.
		while (!r.g.tideHigh || r.g.tideLeft < 10.f) { r.Tick(); }
		r.Near(r.Of("sounding-lead-want-3").pos, 130.f); r.Run(0.3f); CHECKM(r.g.prompt.verb != Verb::Use, "%s", "he digs under water");
		while (r.g.tideHigh || r.g.tideLeft < 60.f) { r.Tick(); }
	});
}
void Eelgrass(Shore& r)
{
	r.Fresh(r.Of("eelgrass-sign-1").pos + Vec3(300.f, 0.f, 0.f));
	r.Earn("eelgrass", Weapon::Eelgrass, "", [&r]
	{
		for (int i = 2; i <= 3; ++i) { const std::string sign = "eelgrass-sign-" + std::to_string(i); CHECKM(r.Go(r.Of(sign).pos, 40.f, [&] { return r.g.prompt.thing == r.world.ThingIndex(sign); }) && r.Press(Verb::Use), "no way to %s", sign.c_str()); r.Run(0.3f); }
		// High water, and nothing opens. Then low water, and it does.
		while (!r.g.tideHigh || r.g.tideLeft < 10.f) { r.Tick(); }
		r.Near(r.Of("eelgrass-cache").pos, 130.f); r.Run(0.3f);
		CHECKM(r.g.prompt.verb != Verb::Use, "%s", "the box opens under water");
	});
}
void Bottles(Shore& r)
{
	r.Fresh(r.Of("bero").pos + Vec3(300.f, 0.f, 0.f));
	r.Earn("flotsam", Weapon::Flotsam, "It was perfect");
}
void Wall(Shore& r)
{
	r.Fresh(r.Of("hollis").pos + Vec3(1300.f, 0.f, 0.f)); CHECK(r.Walk(r.Of("hollis").pos, 20.f, 250.f)); r.Run(0.5f);
	CHECKM(r.Told("That is me"), "%s", "the warden of the wall does not call him");
	r.Earn("sea-wall", Weapon::SeaWall, "I have hung a curtain");
	CHECKM(Dist2D(r.Of("hollis").pos, OnLand(-1230.f, 200.f)) < 100.f, "%s", "Hollis has not gone home");
}
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const std::pair<const char*, void (*)(Shore&)> parts[] = {{"street", Street}, {"seal", Seal}, {"spirit", Spirit}, {"reed", Reed}, {"oil", Oil}, {"wicks", Wicks},
		{"antlers", Antlers}, {"debt", Debt}, {"nest", Nest}, {"hinds", Hinds}, {"pinch", Pinch}, {"lead", Lead}, {"eelgrass", Eelgrass}, {"bottles", Bottles}, {"wall", Wall}};
	for (const auto& [name, part] : parts) { if (!std::strcmp(what, "all") || !std::strcmp(what, name)) { static Shore r; part(r); } }
	return Done("homea");
}
