#pragma once
// A journal as full as it will ever be: forty-five quests, some done, a decision among them, and the main line in the step that has parts.
#include "ab/Game.h"

inline std::vector<const char*> ManyQuests(ab::Game& g)
{
	using namespace ab;
	g.quests.Learn("crossed");
	for (size_t i = 0; i < g.quests.defs.size(); ++i) { if (g.quests.defs[i].part.empty()) { g.quests.Start(g.quests.defs[i].id); } }
	// As many as there will be, and every name twice however many real ones there are by then, with names as long as they get, some done, and one with a choice behind it.
	const std::vector<const char*> names = {"Water for the Market", "Nine Drivers", "Two Hands' Width", "Four Hundred Lines", "Two Crews", "Who Paid", "The Widow's Second Kettle and Its Lid", "A Letter for Nobody"};
	for (int i = 0; i < 16 || g.quests.defs.size() < 45u + 3u; ++i)
	{
		QuestDef q; q.id = "page-" + std::to_string(i); q.name = names[static_cast<size_t>(i) % names.size()]; q.giver = "asha"; q.region = static_cast<Region>((i * 5 + 6) % kRegions); q.kind = i % 5 ? QuestKind::Side : QuestKind::Deed;
		for (int k = 0; k < 5; ++k) { QuestStep one; one.goal = Goal::Reach; one.at = {1000.f * static_cast<float>(i), 500.f, 0.f}; one.text = k % 2 ? "Bring the seal back to whoever has the better right to it" : "Follow the tow path to the third gate and turn the wheel until the water stands at the mark"; q.steps.push_back(one); }
		q.change = "The lamps of the market burn every night, and the other bank says so.";
		g.quests.defs.push_back(q);
	}
	ChoiceDef c; c.id = "page-water"; c.quest = "page-0"; c.title = "Two gates can hold, not three";
	c.question = "There is water for the market street and the eel beds, or for the upper terraces and next year's rice. The third wheel is cracked, and nobody will cast another before winter.";
	c.side[0] = {"market", "asha", "Turn the market wheel", "The eel beds fill and the stalls light up again. The upper terraces stay dry this year, and the families there will know why.", "", {}, {}, {}, {}, ""};
	c.side[1] = {"terraces", "sen", "Turn the wheel of the upper terraces", "The seed rice is saved. The market stays dark, and its people move on to the next town.", "", {}, {}, {}, {}, ""};
	g.quests.choices.push_back(c);
	for (int i = 0; i < 29; ++i) { const std::string id = "page-" + std::to_string(i); if (!g.quests.Def(id)) { continue; } g.quests.Start(id); g.prog.quests[id].step = i % 5; if (i % 3 == 0) { g.prog.quests[id].done = true; } }
	g.prog.chosen["page-water"] = "market";
	// In the middle of the main line, in the step that has parts.
	{ QuestSave& m = g.prog.quests["last-ferry"]; m.step = g.quests.StepOf(*g.quests.Def("last-ferry"), "archive"); m.at = "archive"; }
	for (const char* part : {"list-index", "list-roof", "list-boat"}) { g.quests.Start(part); }
	g.prog.tracked = "last-ferry"; g.notes.clear(); g.quests.notes.clear();
	return names;
}
