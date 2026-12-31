// The first shore, part one: what there is to do in Crownreach, the Cedar Vale and the Drowned Harbor besides the deeds, played with the keys a player has.
// Every quest is begun by its giver, lost once and loaded once in the middle of every kind of step, and looked at again when it is over.
// parts: street seal
#include "chapter.h"
#include <cstring>
using namespace ab;

namespace
{
struct Shore : Chapter
{
	Shore() { std::string error; CHECK(g.Setup(&world, &world, ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), error)); }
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
		if ((s->goal == Goal::Use || s->goal == Goal::Order || s->goal == Goal::Hunt) && s->targets.size() > 1) { CHECKM(Touch(s->targets[0], Verb::Use), "%s: cannot use %s", quest.c_str(), s->targets[0].c_str()); Run(0.3f); }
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
	CHECKM(r.Told("Do not say up") && g.prompt.verb == Verb::Decide, "%s", "Pell does not ask for his seal");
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
		CHECK(!r.On(LayerOf(Region::Crownreach, 4)) && !r.On(LayerOf(Region::Crownreach, 5)) && !r.Shown("joss") && !g.quests.Quiet("market-watch"));
		CHECK(r.Whole("pells-seal", "whose"));
		// Asked back once, and no is an answer.
		r.Near(r.Of(side ? "captain" : "pell").pos, 180.f); CHECK(r.Press(Verb::Decide)); r.Run(0.2f); g.Answer(false); r.Run(0.3f);
		CHECK(r.At("pells-seal") == "whose" && g.quests.Chosen("pell-seal").empty());
		CHECK(r.Whole("pells-seal") && g.quests.Chosen("pell-seal", side ? "captain" : "pell"));
		for (int again = 0; again < 2; ++again)
		{
			CHECK(r.On(LayerOf(Region::Crownreach, 4)) == (side == 0) && r.On(LayerOf(Region::Crownreach, 5)) == (side == 1));
			CHECK(r.Shown("joss") == (side == 1) && g.quests.Quiet("market-watch") == (side == 1));
			CHECK(r.Reload());
		}
		CHECK(side ? r.Speaks("captain", "Three are home") : r.Speaks("captain", "nothing to close them with"));
		CHECK(r.Speaks("sen", side ? "three loaves" : "he still owes me a pot"));
		CHECK(r.Speaks("old-ferry-hand", "post for the boats") == (side == 0) && r.Speaks("quartermaster", "Three more bowls") == (side == 1));
		if (side) { CHECK(r.Speaks("joss", "It is yellow")); }
	}
	CHECK(r.Whole("blank-stone"));
	CHECKM(g.prog.Owns(Weapon::SealCutter) && r.Shown("note-childs-seal") && r.On(LayerOf(Region::Crownreach, 6)) && Dist2D(r.Of("nao").pos, OnLand(2.f, -57.f)) < 100.f, "%s", "the bench is not what it was made to be");
	CHECK(r.Touch("note-childs-seal", Verb::Read) && r.Told("The fourth has a mistake in it") && r.Speaks("nao", "Nine of them gave me onions") && r.Speaks("toma", "Three strokes smooth") && r.Speaks("fruit-seller", "onions for eleven houses"));
}
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const std::pair<const char*, void (*)(Shore&)> parts[] = {{"street", Street}, {"seal", Seal}};
	for (const auto& [name, part] : parts) { if (!std::strcmp(what, "all") || !std::strcmp(what, name)) { static Shore r; part(r); } }
	return Done("homea");
}
