// The whole game by keys, from an empty slot to the end of the epilogue: the main line, the first errand of every region and the twelve decisions. Once with the first side of each and once with the other.
// What is asked at the end is what stays: in the world, on people's tongues, on the map, in the journal and in the save.
// parts: one other
#include "chapter.h"
#include <cstring>
using namespace ab;

namespace
{
double D(float v) { return static_cast<double>(v); }

/** Where he is and who is about, when something does not go on. */
void Where(Chapter& r)
{
	const Vec3 me = r.g.stride.pos; int n = 0;
	std::printf("  he stands at (%.1f, %.1f, %.2f) at %.1f o'clock with '%s' in his hands\n", D(me.x / kM), D(me.y / kM), D(me.z / kM), D(r.g.prog.hour), r.g.quests.hands.c_str());
	for (const Fighter& f : r.d.foes) { if (f.Alive() && f.kind != Foe::Dummy && ++n < 9) { std::printf("    %s of %s at (%.1f, %.1f, %.2f), %s, %.0f left\n", f.Name(), f.encounter >= 0 && f.encounter < static_cast<int>(r.world.encounters.size()) ? r.world.encounters[static_cast<size_t>(f.encounter)].id.c_str() : "nobody", D(f.pos.x / kM), D(f.pos.y / kM), D(f.pos.z / kM), f.aware ? "awake" : "asleep", D(f.hp)); } }
}
/** Puts an encounter down, one after the other, wherever they stand. */
bool Fell(Chapter& r, const std::string& encounter, const std::function<bool()>& over, float seconds = 120.f)
{
	const Encounter* e = nullptr; for (const Encounter& x : r.world.encounters) { e = x.id == encounter ? &x : e; }
	if (!e) { return false; }
	r.Near(e->pos, e->radius + 200.f);
	for (float t = 0.f; t < seconds && !over(); t += 1.f / 60.f)
	{
		r.Weaken(); const Fighter* him = nullptr; float near = 1e9f;
		for (const Fighter& f : r.d.foes) { const float d = Dist2D(f.pos, r.g.stride.pos); if (f.Alive() && f.kind != Foe::Dummy && d < near) { him = &f; near = d; } }
		Pad p; const Vec3 to = him ? him->pos : e->pos; const float far_ = Dist2D(to, r.g.stride.pos);
		p.move = Norm(Flat(to - r.g.stride.pos)) * (him && near < 170.f ? 0.3f : far_ > 120.f ? 1.f : 0.f); p.light = him && near < 170.f && static_cast<int>(t * 60.f) % 22 == 0; r.Tick(p);
	}
	return over();
}
/** Along marked points with something in his hands that must not fall. */
bool Bear(Chapter& r, const std::string& what, const std::vector<Vec3>& way)
{
	for (const Vec3& p : way) { if (!r.Go(p, 40.f, [&] { return Dist2D(r.g.stride.pos, p) < 90.f && std::fabs(r.g.stride.pos.z - p.z) < 260.f; }, 0.8f) || r.g.quests.hands != what) { return false; } }
	return true;
}
/** The lens of the Mirror Coast, three times up the stair of the tower. How one gets down to the second part and back is played in test_north. */
bool Lens(Chapter& r)
{
	const Vec3 frame = r.world.FindThing("lens-frame")->pos, foot = OnLand(1604.f, 4699.4f);
	for (const char* part : {"lens-foot", "lens-belt", "lens-cap"})
	{
		if (!r.Touch(part, Verb::Lift)) { return false; }
		r.Run(0.4f); if (std::strcmp(part, "lens-foot")) { r.Teleport(OnLand(1595.5f, 4712.f)); r.Run(0.3f); }
		if (!Bear(r, part, {std::strcmp(part, "lens-foot") ? OnLand(1594.f, 4700.f) : OnLand(1592.f, 4698.f), foot, frame + Vec3(0.f, -330.f, -60.f), frame + Vec3(0.f, -120.f, 0.f)}) || !r.Press(Verb::Place)) { return false; }
		r.Run(0.4f);
	}
	return true;
}
/** One step. What the common driver knows is left to it, and the few that are a matter of the place are done here. */
bool Next(Chapter& r, const std::string& quest)
{
	Game& g = r.g; const QuestStep* now = g.quests.Current(quest); const QuestStep s = *now; const std::string at = s.id;
	const auto Over = [&] { return g.quests.Current(quest) != now; };
	if (at == "lens") { return Lens(r) && Over(); }
	if (quest == "delta-water" && at == "hold") { r.Near(r.world.FindThing("sluice-boy")->pos, 300.f); return r.Stand(OnLand(296.f, 3213.f), 300.f, Over); }
	if (s.goal == Goal::Clear) { return Fell(r, s.targets[0], Over); }
	if (s.goal == Goal::Befriend)
	{
		// Standing still, a little way off, and a greeting when it is close enough.
		const std::vector<Vec3> marks = g.quests.Markers(quest);
		for (const float off : {260.f, 900.f}) { if (Over() || marks.empty()) { break; } r.Near(marks[0], off); for (int i = 0; i < 60 * 90 && !Over(); ++i) { Pad p; p.interact = g.prompt.verb == Verb::Greet; r.Tick(p); } }
		return Over();
	}
	return r.Step(quest);
}
/** Those of the first shore that ask for more than a hand: a race over the roofs, a spirit that follows a whistle, and lamps that only burn while the tide is out. */
bool Old(Chapter& r, const std::string& quest)
{
	Game& g = r.g;
	if (quest == "roof-key")
	{
		for (int k = 0; k < 4 && g.prog.quests[quest].step == 0; ++k) { r.Clear(60.f); r.Touch("pell", Verb::Talk); while (g.quests.timed == quest) { if (!r.Walk(g.quests.course[std::min(g.quests.mark, g.quests.course.size() - 1)], 60.f, 400.f)) { break; } r.Tick(); } }
		return g.prog.quests[quest].step == 1 && r.Walk(OnLand(-170.f, -20.f, 4.7f), 200.f, 450.f) && (r.Run(0.3f), g.quests.Done(quest));
	}
	if (quest == "blind-spirit")
	{
		r.Teleport(g.quests.spirit + Vec3(300.f, 0.f, 60.f)); r.Run(0.5f);
		Nav nav{r.world}; std::vector<Vec3> path;
		if (!nav.Path(g.quests.spirit, r.world.FindThing("shrine-cedar")->pos, path, 600.f)) { return false; }
		const float end = r.time + 240.f;
		for (size_t i = 14; r.time < end && !path.empty() && g.quests.Active(quest);)
		{
			const Vec3 at = path[std::min(i, path.size() - 1)];
			if (r.Foes()) { r.Clear(120.f); continue; }
			if (Dist2D(g.stride.pos, at) > 150.f && !r.Walk(at, 30.f, 120.f)) { ++i; continue; }
			if (g.prompt.verb != Verb::Whistle && i + 1 < path.size()) { ++i; r.Tick(); continue; }
			r.Press(Verb::Whistle);
			for (int k = 0; k < 400 && Dist2D(g.quests.spirit, at) > 300.f && g.quests.calling > 0.f; ++k) { r.Tick(); }
			if (Dist2D(g.quests.spirit, at) < 420.f) { i += 14; }
		}
		return g.quests.Done(quest);
	}
	if (quest == "tide-lamps") { while (g.tideHigh || g.tideLeft < 60.f) { r.Tick(); } }
	for (int k = 0; k < 40 && g.quests.Active(quest); ++k)
	{
		const std::string at = r.At(quest); CHECKM(r.Marked(quest) || g.quests.Current(quest)->goal == Goal::Wait, "%s, %s: no line or no place on the map", quest.c_str(), at.c_str());
		if (!Next(r, quest)) { std::printf("  %s stays at '%s'\n", quest.c_str(), at.c_str()); Where(r); return false; }
		CHECK(r.Reload());
	}
	return g.quests.Done(quest);
}
/** Begins it the way it begins, with whoever gives it or by itself, and plays it to its end. */
bool Do(Chapter& r, const std::string& quest)
{
	const QuestDef* d = r.g.quests.Def(quest);
	if (!d) { return false; }
	if (!d->begins.empty()) { r.Run(0.5f); CHECKM(r.g.quests.State(quest), "%s does not begin by itself", quest.c_str()); }
	else if (!r.g.quests.State(quest)) { CHECKM(r.g.quests.Holds(d->when), "%s: its giver keeps it to himself, '%s'", quest.c_str(), d->when.c_str()); for (int k = 0; k < 6 && !r.g.quests.State(quest); ++k) { const Thing* by = r.world.FindThing(d->giver); r.Touch(d->giver, by && by->kind == ThingKind::Relic ? Verb::Use : Verb::Talk); r.Run(0.2f); } }
	const bool ok = Old(r, quest);
	CHECKM(ok && r.g.quests.Done(quest), "%s stops at '%s': %s", quest.c_str(), r.At(quest).c_str(), r.g.quests.Line(quest).c_str());
	return ok;
}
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
