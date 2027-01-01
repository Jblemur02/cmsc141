// Every quest there is, played by somebody who has not read the plan: many at once and in any order, the wrong thing first, off to the other end of the world in the middle of a step, beaten, saved, loaded and
// thrown back to the last save the game itself has made. By day and by night, in the rain and at both tides, before the ending and after either of the two. Whatever he does, every quest has to come to its end, and to pay once.
// parts: plain keep take
#include "whole.h"
using namespace ab;
using namespace whole;

namespace
{
struct Stranger : Chapter
{
	uint32_t dice = 1u;
	bool quiet = false;                            // no tricks, only the steps
	std::map<std::string, int> tries, lost;
	int Roll(int n) { dice = dice * 1664525u + 1013904223u; return static_cast<int>((dice >> 12) % static_cast<uint32_t>(std::max(n, 1))); }
	Vec3 Of(const std::string& id) const { const Thing* t = world.FindThing(id); return t ? t->pos : Vec3(); }

	/** Both shores behind him, and the main line at whatever end it is to have. */
	void Grown(Ending e)
	{
		g.NewGame(); g.SkipIntro(); g.view = {}; d.invincible = true;
		g.prog.bosses = (1u << kBosses) - 1u; g.prog.bells = (1u << kRegions) - 1u;
		if (e == Ending::None) { g.prog.bosses &= ~(1u << static_cast<int>(Boss::LastFerryman)); }
		for (const char* f : {"crossed", "far-gates", "ledger-home"}) { g.prog.facts.insert(f); }
		for (const char* n : {"note-torn-list", "note-manifest"}) { g.prog.notes.insert(n); }
		QuestSave& m = g.prog.quests[mainline::kMain];
		const QuestDef& main = *g.quests.Def(mainline::kMain);
		m.step = static_cast<int>(main.steps.size()) - 1; m.at = main.steps.back().id;
		if (e != Ending::None) { g.prog.ending = e; m.done = true; }
		else { m.step = g.quests.StepOf(main, "ferryman"); m.at = "ferryman"; }
		std::string why; const bool ok = g.LoadGame(g.SaveText(), "", why); CHECKM(ok, "%s", why.c_str()); Run(1.f); CHECK(Reload());
		CHECK(e == Ending::None ? g.quests.Active(mainline::kMain) : g.quests.Done(mainline::kMain) && !g.quests.Active("boat-owes"));
	}
	bool Fall()
	{
		d.invincible = false; d.hero.hp = 0.f; d.hero.act = Act::Dead; d.hero.t = 0.f; d.events.push_back({Ev::HeroDown, g.stride.pos, {}, 0, 0, 0.f, "fall"});
		for (int i = 0; i < 900 && g.phase == Phase::Play; ++i) { Tick(); }
		for (int i = 0; i < 900 && g.phase == Phase::Dead; ++i) { Tick(); }
		d.invincible = true; Run(0.3f);
		return g.phase == Phase::Play;
	}
	void Weather()
	{
		g.SetHour(static_cast<float>(Roll(24)));
		if (Roll(2)) { g.tideLeft = 0.f; Run(0.1f); }
	}
	/** Half of what a step asks for, or the wrong half. */
	void Half(const std::string& quest)
	{
		const QuestStep* now = g.quests.Current(quest);
		if (!now) { return; }
		const QuestStep s = *now;
		const auto Any = [&]() -> std::string { return s.targets.empty() ? std::string() : s.targets[static_cast<size_t>(Roll(static_cast<int>(s.targets.size())))]; };
		const auto Later = [this](float sec) { const float end = time + sec; return [this, end] { return time > end; }; };
		switch (s.goal)
		{
		case Goal::Use: case Goal::Order: case Goal::Hunt: Touch(Any(), Verb::Use); break;
		case Goal::Trail: { const std::string id = Any(); if (!id.empty()) { Touch(id, Verb::Use); } if (!s.to.empty()) { Touch(s.to, Verb::Use); } if (!s.foes.empty()) { for (const Encounter& e : world.encounters) { if (e.id == s.foes[0]) { Near(e.pos, e.radius + 200.f); Run(2.f); } } } break; }
		case Goal::Talk: Near(Of(s.targets[0]), 260.f); break;
		case Goal::Clear: for (const Encounter& e : world.encounters) { if (e.id == s.targets[0]) { Near(e.pos, e.radius + 200.f); Run(2.f); } } break;
		case Goal::Carry: { const std::string id = Any(); if (g.quests.hands.empty() && Touch(id, Verb::Lift)) { Go(Of(s.to), 2.f + static_cast<float>(Roll(4))); if (Roll(2) && g.prompt.verb == Verb::Drop) { Press(Verb::Drop); } } break; }
		case Goal::Decide:
		{
			const ChoiceDef* c = g.quests.Choice(s.choice);
			if (!s.targets.empty()) { Touch(s.targets[0], Verb::Lift); Run(0.5f); }
			if (c && Touch(c->side[Roll(2)].target, Verb::Decide)) { g.Answer(false); Run(0.2f); CHECKM(g.quests.Chosen(s.choice).empty(), "%s was decided by a no", s.choice.c_str()); }
			break;
		}
		case Goal::Escort: Near(Of(s.who), 300.f); Beside([&] { return Of(s.who); }, 30.f, Later(4.f + static_cast<float>(Roll(20)))); break;
		case Goal::Defend: Near(s.at, 300.f); Stand(s.at, 30.f, Later(3.f + static_cast<float>(Roll(20)))); break;
		case Goal::Herd: Near(s.way[0] + Norm(Flat(s.way[0] - s.way[1])) * 1500.f, 100.f); if (Mount()) { Drive(quest, s, 40.f, Later(5.f + static_cast<float>(Roll(25)))); } break;
		case Goal::Wait: Near(s.at, std::max(200.f, s.reach * 0.3f)); break;
		case Goal::Deliver: { const QuestDef* def = g.quests.Def(quest); Touch(s.who.empty() ? def->giver : s.who, Verb::Talk); if (Roll(2)) { Run(s.seconds + 2.f); CHECKM(g.quests.timed != quest, "%s: the clock does not stop", quest.c_str()); } break; }
		case Goal::Trial: for (const SourceDef& o : g.quests.sources) { if (o.id == quest && Touch(o.stone, Verb::Trial)) { Run(1.f + static_cast<float>(Roll(6))); } } break;
		case Goal::Befriend: Near(g.quests.Def(quest)->stands, 700.f); { Pad p; p.sprint = true; p.move = Norm(Flat(g.quests.Def(quest)->stands - g.stride.pos)); for (int i = 0; i < 90; ++i) { Tick(p); } } break;
		default: break;
		}
	}
	/** What comes between. He is somewhere else afterwards, and the quest is where it was or further. */
	void Between(const std::string& quest)
	{
		const QuestSave was = *g.quests.State(quest);
		const int what = Roll(6);
		const char* names[] = {"a reload", "a crash", "a fall", "a journey", "a ride", "nothing"};
		bool ok = true;
		if (what == 0) { ok = Reload(); }
		// What the game has saved by itself may be a second and a half old, and no older than that when a step was finished.
		else if (what == 1) { Run(0.1f); ok = slot.empty() || Crash(); }
		else if (what == 2) { ok = Fall(); }
		else if (what == 3) { const Region r = static_cast<Region>(Roll(kRegions)); Teleport(world.FindThing(std::string("shrine-") + RegionWord(r))->pos + Vec3(260.f, 0.f, 40.f)); Run(4.f + static_cast<float>(Roll(14))); }
		else if (what == 4) { Mount(); Go(g.stride.pos + YawDir(static_cast<float>(Roll(360))) * 3000.f, 4.f); if (g.Riding()) { Pad p; p.mount = true; Tick(p); Run(1.f); } }
		const QuestSave* now = g.quests.State(quest);
		CHECKM(ok, "%s: %s goes wrong", quest.c_str(), names[what]);
		CHECKM(now && now->step >= was.step && (now->step > was.step || now->done || now->got.size() >= was.got.size() || was.got.empty()), "%s: after %s it is at step %d with %zu instead of %d with %zu", quest.c_str(), names[what], now ? now->step : -1, now ? now->got.size() : 0u, was.step, was.got.size());
	}
	/** The way in: spoken to, taken off a board, found, or come by itself. */
	bool Open(const std::string& quest)
	{
		const QuestDef* q = g.quests.Def(quest);
		if (g.quests.State(quest)) { return true; }
		if (!q->begins.empty()) { Run(0.3f); return g.quests.State(quest); }
		if (g.quests.Loose(*q)) { const QuestStep& first = q->steps[0]; Touch(first.targets.empty() || Roll(3) == 0 ? first.to.empty() ? first.targets.back() : first.to : first.targets[static_cast<size_t>(Roll(static_cast<int>(first.targets.size())))], Verb::Use); Run(0.2f); return g.quests.State(quest); }
		const Thing* by = world.FindThing(q->giver);
		// Two smiths only come back to their forge when the place is free. How that is done is played in test_camp.
		for (const Outpost& o : world.outposts) { if (q->giver.rfind("freed-" + o.id + "-", 0) == 0 && g.prog.freed.insert(o.id).second) { std::printf("  %s: %s is freed first\n", quest.c_str(), o.id.c_str()); Reload(); } }
		for (int k = 0; k < 9 && !g.quests.State(quest); ++k) { Touch(q->giver, by && by->kind == ThingKind::Relic ? Verb::Use : Verb::Talk); Run(0.2f); }
		return g.quests.State(quest);
	}
	/** One step of a quest, disturbed. False when it did not go on. */
	bool One(const std::string& quest)
	{
		if (!quiet) { Weather(); if (Roll(3)) { Half(quest); if (g.quests.Active(quest)) { Between(quest); } } }
		if (!g.quests.Active(quest)) { return g.quests.Done(quest); }
		// He has slept on it, and nobody is after him any more.
		if (d.hero.drawn) { Pad p; p.ranged = true; Tick(p); Run(0.6f); }
		if (Foes()) { Clear(60.f); g.duel.ClearFoes(Duel::kEveryone); if (!g.quests.Active(quest)) { return g.quests.Done(quest); } }
		// What he still has in his hands from another errand stays here, on the ground, wherever that is. He has to find it again.
		if (!g.quests.hands.empty() && (g.quests.handsFor != quest || quest == "two-crews")) { for (int k = 0; k < 10 && !g.quests.hands.empty(); ++k) { if (g.prompt.verb == Verb::Place || g.prompt.verb == Verb::Decide) { Near(g.stride.pos, 900.f); } Press(Verb::Drop); Run(0.3f); } if (!g.quests.hands.empty()) { CHECKM(false, "he cannot put down '%s': '%s'", g.quests.hands.c_str(), g.prompt.text.c_str()); Where(*this); } }
		if (quest == "roof-key" || quest == "blind-spirit" || quest == "tide-lamps") { return Old(*this, quest); }
		if (!g.quests.Active(quest)) { return g.quests.Done(quest); }
		// The fire on the reef and the far wicks are only to be reached while the sea is out.
		if (quest == "beacon" || (quest == "three-wicks" && At(quest) == "out")) { while (g.tideHigh || g.tideLeft < 60.f) { Tick(); } }
		const QuestStep hunt = *g.quests.Current(quest);
		if (!hunt.hunted.empty()) { for (const std::string& sign : hunt.targets) { if (!g.quests.State(quest)->got.count(sign)) { Touch(sign, Verb::Use); } } g.prog.hunted.insert(hunt.hunted); g.quests.Tidy(); Run(0.5f); return g.quests.Done(quest); } // the duel on the road is played in test_roads
		const std::string at = At(quest) + "/" + std::to_string(Got(quest));
		const auto Same = [&] { return g.quests.Active(quest) && at == At(quest) + "/" + std::to_string(Got(quest)); };
		// Whoever guards it may only have noticed him now. They go first, and then he reaches for it again.
		if (!Next(*this, quest) && Same() && (!Foes() || !Clear(90.f) || !Next(*this, quest)) && Same()) { return false; }
		return true;
	}
	void All(uint32_t seed, Ending e)
	{
		dice = seed * 7919u + 13u;
		Grown(e);
		for (const ChoiceDef& c : g.quests.choices) { sides[c.id] = Roll(2); }
		std::vector<std::string> left;
		for (const QuestDef& q : g.quests.defs) { if (q.kind != QuestKind::Main && q.part.empty()) { left.push_back(q.id); } }
		const size_t all = left.size();
		// A dozen in his journal at any time.
		std::vector<std::string> open;
		std::map<std::string, int> stuck;
		std::set<std::string> gone;
		for (int turn = 0; turn < 9000 && (!left.empty() || !open.empty()); ++turn)
		{
			if (!left.empty() && (open.size() < 12u || Roll(4) == 0))
			{
				const size_t k = static_cast<size_t>(Roll(static_cast<int>(left.size())));
				const std::string id = left[k]; const QuestDef* q = g.quests.Def(id);
				const bool held = !g.quests.State(id) && ((!q->when.empty() && !g.quests.Holds(q->when)) || (!q->begins.empty() && !g.quests.Holds(q->begins)));
				if (held) { if (open.empty() && ++stuck[id] > 40) { gone.insert(id); left.erase(left.begin() + static_cast<std::ptrdiff_t>(k)); } }
				else if (Open(id)) { open.push_back(id); left.erase(left.begin() + static_cast<std::ptrdiff_t>(k)); if (!quiet && Roll(3) == 0) { Between(id); } }
				else if (++stuck[id] > 5) { CHECKM(false, "%s cannot be begun: '%s'", id.c_str(), g.prompt.text.c_str()); Where(*this); left.erase(left.begin() + static_cast<std::ptrdiff_t>(k)); }
				if (!held || open.empty()) { continue; }
			}
			if (open.empty()) { continue; }
			const size_t k = static_cast<size_t>(Roll(static_cast<int>(open.size())));
			const std::string id = open[k];
			if (!g.quests.Done(id) && !One(id)) { if (++stuck[id] > 4) { CHECKM(false, "%s stays at '%s' %d: %s", id.c_str(), At(id).c_str(), Got(id), g.quests.Line(id).c_str()); Where(*this); open.erase(open.begin() + static_cast<std::ptrdiff_t>(k)); } else { std::printf("  %s: once more at '%s' %d\n", id.c_str(), At(id).c_str(), Got(id)); Where(*this); } }
			if (g.quests.Done(id)) { open.erase(std::remove(open.begin(), open.end(), id), open.end()); }
		}
		CHECKM(left.empty() && open.empty(), "%zu never begun, %zu never ended", left.size(), open.size());
		Run(1.f); CHECK(Reload());
		int done = 0;
		for (const QuestDef& q : g.quests.defs)
		{
			if (q.kind == QuestKind::Main || !q.part.empty()) { continue; }
			if (gone.count(q.id)) { std::printf("  %s was never to be had: '%s'\n", q.id.c_str(), q.when.c_str()); continue; }
			int paid = 0; for (const Note& n : said) { paid += n.kind == NoteKind::QuestDone && n.a == q.name ? 1 : 0; }
			CHECKM(g.quests.Done(q.id) && paid == 1, "%s has paid %d times", q.id.c_str(), paid);
			if (q.gift != Weapon::Count) { CHECKM(g.prog.Owns(q.gift), "%s: no %s", q.id.c_str(), GetWeapon(q.gift).name); }
			done += g.quests.Done(q.id) ? 1 : 0;
		}
		for (const ChoiceDef& c : g.quests.choices) { CHECKM(g.quests.Chosen(c.id, c.side[sides[c.id]].id), "%s is '%s'", c.id.c_str(), g.quests.Chosen(c.id).c_str()); }
		std::printf("  seed %u: %d of %zu done in %.0f min of game time, %d deaths, level %d, %d silver\n", seed, done, all, D(time / 60.f), g.prog.deaths, g.prog.level + 1, g.prog.wardrobe.silver);
	}
};
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const std::string what = argc > 1 ? argv[1] : "all";
	const struct { const char* name; Ending end; uint32_t seed; } runs[] = {{"plain", Ending::None, 3u}, {"keep", Ending::KeepMemories, 13u}, {"take", Ending::TakeSister, 24u}};
	for (const auto& k : runs)
	{
		if (what != "all" && what != k.name) { continue; }
		// Any other seed by hand: test_stranger keep 77
		static Stranger r; r.quiet = argc > 3; r.All(argc > 2 ? static_cast<uint32_t>(std::atoi(argv[2])) : k.seed, k.end);
	}
	return Done("stranger");
}
