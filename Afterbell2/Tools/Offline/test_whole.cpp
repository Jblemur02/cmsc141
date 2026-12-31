// The whole game by keys, from an empty slot to the end of the epilogue: the main line, the first errand of every region and the twelve decisions. Once with the first side of each and once with the other.
// What is asked at the end is what stays: in the world, on people's tongues, on the map, in the journal and in the save.
// parts: one other
#include "whole.h"
using namespace ab;
using namespace whole;

namespace
{
/** How many people stand on each other's feet, wherever they are now. Whoever is only read or picked up lies where it lies. */
int Crowded(Chapter& r, const char* when)
{
	std::vector<size_t> who; int n = 0;
	for (size_t i = 0; i < r.world.things.size(); ++i) { const Thing& t = r.world.things[i]; if ((t.kind == ThingKind::Resident || t.kind == ThingKind::Shrine || t.kind == ThingKind::TrialStone) && t.path.size() < 2 && r.g.ThingShown(i)) { who.push_back(i); } }
	for (size_t a = 0; a < who.size(); ++a) { for (size_t b = a + 1; b < who.size(); ++b) { const float gap = Dist(r.g.ThingPos(who[a]), r.g.ThingPos(who[b])); if (gap < 110.f) { ++n; std::printf("  %s: %s and %s stand %.0f cm apart\n", when, r.world.things[who[a]].id.c_str(), r.world.things[who[b]].id.c_str(), D(gap)); } } }
	return n;
}
/** What a decision has left behind, compared with what its table promises. */
void Stays(Chapter& r, const ChoiceDef& c, int side, const char* when)
{
	const QuestLog& q = r.g.quests;
	const ChoiceSide &took = c.side[side], &left = c.side[1 - side];
	CHECKM(q.Chosen(c.id, took.id) && q.Done(c.quest), "%s: '%s' is '%s'", when, c.id.c_str(), q.Chosen(c.id).c_str());
	const auto Has = [](const std::vector<Layer>& v, Layer l) { return std::find(v.begin(), v.end(), l) != v.end(); };
	const auto Watched = [&](Layer l) { for (const FolkSight& s : q.folk.sights) { if (s.layer == l) { return true; } } return false; };
	for (const Layer l : took.on) { CHECKM(r.On(l) || Watched(l), "%s, %s: what it brings is not there", when, c.id.c_str()); }
	for (const Layer l : took.off) { CHECKM(!r.On(l) || Watched(l), "%s, %s: what it takes away is still there", when, c.id.c_str()); }
	for (const Layer l : left.on) { if (!Has(took.on, l) && !Watched(l)) { CHECKM(!r.On(l), "%s, %s: the other side is there as well", when, c.id.c_str()); } }
	for (const std::string& e : took.quiet) { CHECKM(q.Quiet(e), "%s, %s: %s are still there", when, c.id.c_str(), e.c_str()); }
	if (!took.stop.empty()) { bool there = false; for (const Stop& s : r.g.Stops()) { there = there || took.stop == s.id; } CHECKM(there, "%s, %s: one cannot travel to %s", when, c.id.c_str(), took.stop.c_str()); }
	CHECKM(q.Line(c.quest).size() > 10, "%s: the journal has nothing to say about %s", when, c.quest.c_str());
	// Three people at least who talk of it, each side in words of its own.
	std::set<std::string> who[2];
	for (const FolkRule& f : q.folk.rules) { for (const int k : {0, 1}) { const std::string word = "chose:" + c.id + "=" + c.side[k].id; const size_t at = f.when.find(word); if (at != std::string::npos && (at == 0 || f.when[at - 1] == ' ')) { who[k].insert(f.who); } } }
	CHECKM(who[side].size() >= 3, "%s: %zu people talk about %s", when, who[side].size(), c.id.c_str());
}

void Play(int side)
{
	static Chapter r; Game& g = r.g;
	g.NewGame(); g.SkipIntro(); g.view = {}; r.d.invincible = true; g.SetHour(10.f); r.Run(0.5f);
	CHECK(g.prog.chosen.empty() && g.prog.stops.empty() && g.prog.level == 0);
	const std::vector<ChoiceDef> all = g.quests.choices;
	CHECKM(all.size() == 12, "%zu decisions", all.size());
	std::map<Region, const ChoiceDef*> of;
	for (const ChoiceDef& c : all) { r.sides[c.id] = side; const QuestDef* d = g.quests.Def(c.quest); if (d) { CHECKM(of.emplace(d->region, &c).second, "%s has two", GetRegion(d->region).name); } }
	CHECK(of.size() == 12); int crowd = Crowded(r, "at the start");
	const auto Main = [&](const char* until) { for (int k = 0; k < 40 && g.quests.Active(mainline::kMain) && r.At(mainline::kMain) != until; ++k) { const std::string at = r.At(mainline::kMain); CHECKM(mainline::Next(r, mainline::kMain), "the main line sticks at %s", at.c_str()); CHECK(r.Reload()); } CHECKM(r.At(mainline::kMain) == until, "it is at %s, not at %s", r.At(mainline::kMain).c_str(), until); };
	const auto Deed = [&](Region land)
	{
		static const std::map<Region, const char*> before = {{Region::Crownreach, "roof-key"}, {Region::CedarVale, "blind-spirit"}, {Region::DrownedHarbor, "tide-lamps"}, {Region::AshSteps, "lower-streets"}, {Region::WhiteCrown, "bell-choir"}, {Region::HangingCourt, "old-bridge"}};
		const auto old = before.find(land);
		if (old != before.end()) { Do(r, old->second); }
		const ChoiceDef& c = *of.at(land);
		if (Do(r, c.quest)) { Stays(r, c, side, "at once"); }
		CHECK(r.Reload());
	};
	Main("guardian"); Deed(Region::Crownreach);
	Main("bells"); for (const Region land : {Region::CedarVale, Region::DrownedHarbor, Region::AshSteps, Region::WhiteCrown}) { Deed(land); }
	Main("court"); Deed(Region::HangingCourt);
	Main("far-bells"); for (const Region land : {Region::ReedDelta, Region::OchreExpanse, Region::BasaltMarch, Region::OrchardOfNames, Region::MirrorCoast}) { Deed(land); }
	Main("manifest"); CHECKM(!mainline::Tells(r, mainline::kName), "%s", "her name is said before the manifest is read");
	Main("ferry-home"); Deed(Region::StillwaterReach);
	Main("answer");
	// He waits where he was beaten, whatever shrine one has slept at since.
	r.Teleport(r.world.arenas[static_cast<int>(Boss::LastFerryman)].pos + Vec3(300.f, 0.f, 20.f)); r.Run(0.5f);
	CHECKM(g.choosing, "%s", "the Ferryman does not ask"); g.SetHour(12.f);
	for (const ChoiceDef& c : all) { Stays(r, c, side, "before the ferry"); }
	const Ending e = side ? Ending::TakeSister : Ending::KeepMemories;
	g.Choose(e); r.Run(1.f);
	CHECK(r.Reload() && g.quests.Done(mainline::kMain) && g.prog.ending == e);
	for (int k = 0; k < 40 && g.quests.Active("boat-owes"); ++k) { CHECKM(mainline::Next(r, "boat-owes"), "the epilogue sticks at %s", r.At("boat-owes").c_str()); }
	// Everything he decided is still so, in the world he comes back to, by day and by night.
	for (const float hour : {12.f, 23.f}) { g.SetHour(hour); CHECK(r.Reload()); for (const ChoiceDef& c : all) { Stays(r, c, side, hour < 20.f ? "in the end" : "at night"); } crowd += Crowded(r, hour < 20.f ? "in the end" : "at night"); }
	CHECKM(crowd == 0, "%d pairs stand on each other's feet", crowd);
	for (const char* quest : {"roof-key", "blind-spirit", "tide-lamps", "lower-streets", "bell-choir", "old-bridge"}) { CHECKM(g.quests.Done(quest), "%s is not done", quest); }
	int done = 0, arms = 0; for (const QuestDef& d : g.quests.defs) { done += g.quests.Done(d.id) ? 1 : 0; } for (int i = 0; i < kWeapons; ++i) { arms += g.prog.Owns(static_cast<Weapon>(i)) ? 1 : 0; }
	std::printf("  side %d: %.0f min of game time, %d quests done, level %d, %d points, %d silver, %d salvage, %d weapons\n", side + 1, D(r.time / 60.f), done, g.prog.level + 1, g.prog.Points(), g.prog.wardrobe.silver, g.prog.wardrobe.salvage, arms);
	// And the slot itself opens for somebody else's hands: a second game that has never seen any of this.
	static Rig other; std::string why;
	CHECKM(other.g.LoadGame(g.SaveText(), "", why) && other.g.SaveText() == g.SaveText() && other.g.prog.chosen.size() == 12, "%s", why.c_str());
}
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const auto Want = [what](const char* n) { return !std::strcmp(what, "all") || !std::strcmp(what, n); };
	if (Want("one")) { Play(0); }
	if (Want("other")) { Play(1); }
	return Done("whole");
}
