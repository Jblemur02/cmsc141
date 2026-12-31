// What a choice leaves behind, as it is really seen, heard and said, and not as it stands in the tables: for both sides of every choice, before the ferry and after either end of it, always from a save that has
// been loaded. At least three people have to bring it up by themselves within a dozen short talks, nobody may speak of the side that was not taken, something has to stand there that does not stand there on the
// other side, and a place has to sound different to somebody who is standing in it.
// parts: before kept taken
#include "chapter.h"
#include "ab/Sound.h"
using namespace ab;

namespace
{
struct Side : Chapter
{
	/** Everything behind him, this choice made this way, and nothing else decided. */
	void Set(const ChoiceDef& c, int side, Ending e, float hour)
	{
		g.NewGame(); g.SkipIntro(); g.view = {}; d.invincible = true;
		g.prog.bosses = (1u << kBosses) - 1u; g.prog.bells = (1u << kRegions) - 1u;
		if (e == Ending::None) { g.prog.bosses &= ~(1u << static_cast<int>(Boss::LastFerryman)); }
		for (const char* f : {"crossed", "far-gates", "ledger-home"}) { g.prog.facts.insert(f); }
		for (const char* n : {"note-torn-list", "note-manifest"}) { g.prog.notes.insert(n); }
		const QuestDef& main = *g.quests.Def("last-ferry");
		QuestSave& m = g.prog.quests["last-ferry"]; m.step = static_cast<int>(main.steps.size()) - 1; m.at = main.steps.back().id;
		if (e == Ending::None) { m.step = g.quests.StepOf(main, "ferryman"); m.at = "ferryman"; }
		else { g.prog.ending = e; m.done = true; }
		QuestSave& s = g.prog.quests[c.quest]; s.step = static_cast<int>(g.quests.Def(c.quest)->steps.size()); s.done = true; g.prog.chosen[c.id] = c.side[side].id;
		// Nobody comes to a choice without what stands before it, and the people in that are the ones who live with it.
		for (const std::string& w : {g.quests.Def(c.quest)->when, g.quests.Def(c.quest)->begins})
		{
			if (w.rfind("done:", 0) != 0) { continue; }
			const QuestDef* first = g.quests.Def(w.substr(5, w.find(' ') - 5)); if (first) { QuestSave& p = g.prog.quests[first->id]; p.step = static_cast<int>(first->steps.size()); p.done = true; }
		}
		g.prog.hour = hour; std::string why; const bool ok = g.LoadGame(g.SaveText(), "", why); CHECKM(ok, "%s", why.c_str());
		d.invincible = true; Run(0.3f); g.prog.hour = hour; Run(1.f);
	}
	/** Whose own words, or whose being there at all, come from this side. */
	std::set<std::string> Speakers(const ChoiceDef& c, int side)
	{
		const std::string word = "chose:" + c.id + "=" + c.side[side].id, other = "chose:" + c.id + "=" + c.side[1 - side].id;
		std::set<std::string> who;
		for (size_t i = 0; i < world.things.size(); ++i)
		{
			const Thing& t = world.things[i];
			if (t.kind != ThingKind::Resident || !g.ThingShown(i)) { continue; }
			for (const FolkGuest& o : g.quests.folk.guests) { if (o.who == t.id && o.when.find(word) != std::string::npos) { who.insert(t.id); } }
			const std::string all = std::string("@") + RegionWord(t.region);
			for (int k = 0; k < 12; ++k)
			{
				const std::string say = g.quests.Speech(t);
				bool right = false, wrong = false, plain = false;
				for (const FolkRule& f : g.quests.folk.rules)
				{
					if ((f.who != t.id && f.who != all) || std::find(f.lines.begin(), f.lines.end(), say) == f.lines.end()) { continue; }
					right = right || f.when.find(word) != std::string::npos; wrong = wrong || f.when.find(other) != std::string::npos; plain = plain || f.when.find("chose:" + c.id) == std::string::npos;
				}
				if (right) { who.insert(t.id); }
				CHECKM(right || plain || !wrong, "%s=%s: %s speaks of the other side: '%s'", c.id.c_str(), c.side[side].id.c_str(), t.id.c_str(), say.c_str());
			}
		}
		return who;
	}
	/** The sounds that belong to this side and can be heard where they are, each at an hour at which it is there. */
	std::set<std::string> Heard(const ChoiceDef& c, int side)
	{
		const std::string word = "chose:" + c.id + "=" + c.side[side].id;
		std::set<std::string> all;
		const std::vector<FolkSound> sounds = g.quests.folk.sounds;
		for (const FolkSound& f : sounds)
		{
			if (f.when.find("chose:" + c.id + "=") == std::string::npos) { continue; }
			g.SetHour(f.when.find("!night") != std::string::npos ? 12.f : f.when.find("night") != std::string::npos ? 23.f : f.when.find("dusk") != std::string::npos ? 19.f : 12.f);
			Near(f.at, 300.f);
			bool rang = false; const int id = FindSound(f.sound);
			// What rings once a night has nine hours of its own; the rest comes within its own time.
			if (f.every > 120.f) { rang = g.quests.Holds(f.when); }
			for (float t = 0.f; t < f.every + 0.5f && f.every <= 120.f && !rang; t += 1.f / 60.f)
			{
				Tick();
				for (const Event& e : g.events) { rang = rang || (e.type == Ev::PropHit && e.tag == std::string_view("place") && e.a == id && Dist(e.pos, f.at) < 1.f); }
			}
			CHECKM(rang == (f.when.find(word) != std::string::npos), "%s=%s: '%s' is %s", c.id.c_str(), c.side[side].id.c_str(), f.sound.c_str(), rang ? "heard" : "not heard");
			if (rang) { all.insert(f.sound + " " + std::to_string(static_cast<int>(f.at.x)) + " " + std::to_string(static_cast<int>(f.at.y))); }
		}
		return all;
	}
	void All(Ending e, const char* when)
	{
		g.NewGame();
		const std::vector<ChoiceDef> choices = g.quests.choices;
		CHECKM(choices.size() >= 12u, "%zu choices", choices.size());
		for (const ChoiceDef& c : choices)
		{
			std::vector<char> shown[2]; std::set<std::string> heard[2]; size_t said_[2] = {0, 0};
			for (int side = 0; side < 2; ++side)
			{
				Set(c, side, e, 12.f);
				const std::set<std::string> who = Speakers(c, side); said_[side] = who.size();
				std::string names; for (const std::string& w : who) { names += names.size() < 120 ? w + " " : ""; }
				CHECKM(who.size() >= 3u, "%s, %s=%s: only %zu speak of it: %s", when, c.id.c_str(), c.side[side].id.c_str(), who.size(), names.c_str());
				Set(c, side, e, 23.f);
				CHECKM(!Speakers(c, side).empty(), "%s, %s=%s: at night nobody speaks of it", when, c.id.c_str(), c.side[side].id.c_str());
				for (const Placement& p : world.items) { shown[side].push_back(p.layer == Layer::Always || On(p.layer)); }
				heard[side] = Heard(c, side);
			}
			int only[2] = {0, 0};
			for (size_t i = 0; i < world.items.size(); ++i) { for (int k = 0; k < 2; ++k) { only[k] += shown[k][i] && !shown[1 - k][i] ? 1 : 0; } }
			CHECKM(only[0] >= 3 && only[1] >= 3, "%s: %d pieces stand there only on one side, %d only on the other", c.id.c_str(), only[0], only[1]);
			CHECKM(!heard[0].empty() && !heard[1].empty() && heard[0] != heard[1], "%s sounds the same on both sides (%zu, %zu)", c.id.c_str(), heard[0].size(), heard[1].size());
			std::printf("  %s, %-12s %zu and %zu speak of it, %d and %d pieces, %zu and %zu sounds\n", when, c.id.c_str(), said_[0], said_[1], only[0], only[1], heard[0].size(), heard[1].size());
		}
	}
};
} // namespace

int main(int argc, char** argv)
{
	const std::string what = argc > 1 ? argv[1] : "all";
	static Side r;
	if (what == "all" || what == "before") { r.All(Ending::None, "before the ferry"); }
	if (what == "all" || what == "kept") { r.All(Ending::KeepMemories, "when he is remembered"); }
	if (what == "all" || what == "taken") { r.All(Ending::TakeSister, "when nobody knows him"); }
	return Done("sides");
}
