#pragma once
// What the common driver of chapter.h does not know: a lens that must not fall, a race over the roofs, a spirit that follows a whistle. For the tests that play every quest there is.
#include "chapter.h"
#include <cstring>

namespace whole
{
using namespace ab;
inline double D(float v) { return static_cast<double>(v); }

/** Where he is and who is about, when something does not go on. */
inline void Where(Chapter& r)
{
	const Vec3 me = r.g.stride.pos; int n = 0; const Hero& h = r.d.hero;
	std::printf("  %s in hand (%d of two, %s), doing %d for %.1f s, moving in way %d, %s\n", GetWeapon(h.Current()).name, h.active + 1, h.drawn ? "drawn" : "not drawn", static_cast<int>(h.act), D(h.t), static_cast<int>(r.g.stride.gait), r.g.Riding() ? "riding" : "on foot");
	std::printf("  he is offered '%s' (%d); %s, %s, %s\n", r.g.prompt.text.c_str(), static_cast<int>(r.g.prompt.verb), r.g.duel.InFight() ? "in a fight" : "no fight", r.g.tideHigh ? "high water" : "low water", r.g.trial.On() ? "in a trial" : "no trial");
	std::printf("  he stands at (%.1f, %.1f, %.2f) at %.1f o'clock with '%s' in his hands\n", D(me.x / kM), D(me.y / kM), D(me.z / kM), D(r.g.prog.hour), r.g.quests.hands.c_str());
	for (const Fighter& f : r.d.foes) { if (f.Alive() && f.kind != Foe::Dummy && ++n < 9) { std::printf("    %s of %s at (%.1f, %.1f, %.2f), %s, %.0f left\n", f.Name(), f.encounter >= 0 && f.encounter < static_cast<int>(r.world.encounters.size()) ? r.world.encounters[static_cast<size_t>(f.encounter)].id.c_str() : "nobody", D(f.pos.x / kM), D(f.pos.y / kM), D(f.pos.z / kM), f.aware ? "awake" : "asleep", D(f.hp)); } }
}
/** Puts an encounter down, one after the other, wherever they stand. */
inline bool Fell(Chapter& r, const std::string& encounter, const std::function<bool()>& over, float seconds = 120.f)
{
	const Encounter* e = nullptr; for (const Encounter& x : r.world.encounters) { e = x.id == encounter ? &x : e; }
	if (!e) { return false; }
	// With a blade in his hand, and round whatever stands between them. A tree is no reason to give up.
	if (r.d.hero.drawn) { Pad p; p.ranged = true; r.Tick(p); r.Run(0.6f); }
	r.Near(e->pos, e->radius + 200.f); float best = 1e9f, since = r.time;
	for (float t = 0.f; t < seconds && !over(); t += 1.f / 60.f)
	{
		r.Weaken(); const Fighter* him = nullptr; float near = 1e9f;
		for (const Fighter& f : r.d.foes) { const float d = Dist2D(f.pos, r.g.stride.pos); if (f.Alive() && f.kind != Foe::Dummy && d < near && (f.aware || (f.encounter >= 0 && &r.world.encounters[static_cast<size_t>(f.encounter) % r.world.encounters.size()] == e))) { him = &f; near = d; } }
		if (near < best - 50.f || near < 200.f) { best = near; since = r.time; }
		if (r.time - since > 9.f) { r.Near(him ? him->pos : e->pos, 260.f); best = 1e9f; since = r.time; continue; }
		Pad p; const Vec3 to = him ? him->pos : e->pos; const float far_ = Dist2D(to, r.g.stride.pos);
		p.move = Norm(Flat(to - r.g.stride.pos)) * (him && near < 170.f ? 0.3f : far_ > 120.f ? 1.f : 0.f); p.light = him && near < 170.f && static_cast<int>(t * 60.f) % 22 == 0; r.Tick(p);
	}
	return over();
}
/** Along marked points with something in his hands that must not fall. */
inline bool Bear(Chapter& r, const std::string& what, const std::vector<Vec3>& way)
{
	for (const Vec3& p : way) { if (!r.Go(p, 40.f, [&] { return Dist2D(r.g.stride.pos, p) < 90.f && std::fabs(r.g.stride.pos.z - p.z) < 260.f; }, 0.8f) || r.g.quests.hands != what) { return false; } }
	return true;
}
/** The lens of the Mirror Coast, three times up the stair of the tower. How one gets down to the second part and back is played in test_north. */
inline bool Lens(Chapter& r)
{
	const Vec3 frame = r.world.FindThing("lens-frame")->pos, foot = OnLand(1604.f, 4699.4f);
	for (const char* part : {"lens-foot", "lens-belt", "lens-cap"})
	{
		if (!r.Touch(part, Verb::Lift)) { return false; }
		r.Run(0.4f); if (std::strcmp(part, "lens-foot") || Dist2D(r.g.stride.pos, foot) > 6000.f) { r.Teleport(OnLand(1595.5f, 4712.f)); r.Run(0.3f); }
		if (!Bear(r, part, {std::strcmp(part, "lens-foot") ? OnLand(1594.f, 4700.f) : OnLand(1592.f, 4698.f), foot, frame + Vec3(0.f, -330.f, -60.f), frame + Vec3(0.f, -120.f, 0.f)}) || !r.Press(Verb::Place)) { return false; }
		r.Run(0.4f);
	}
	return true;
}
/** One step. What the common driver knows is left to it, and the few that are a matter of the place are done here. */
inline bool Next(Chapter& r, const std::string& quest)
{
	Game& g = r.g; const QuestStep* now = g.quests.Current(quest); if (!now) { return g.quests.Done(quest); } const QuestStep s = *now; const std::string at = s.id;
	const auto Over = [&] { return g.quests.Current(quest) != now; };
	if (at == "lens") { return Lens(r) && Over(); }
	if (quest == "delta-water" && at == "hold") { r.Near(r.world.FindThing("sluice-boy")->pos, 300.f); return r.Stand(OnLand(296.f, 3213.f), 300.f, Over); }
	if (s.goal == Goal::Clear) { return Fell(r, s.targets[0], Over); }
	if ((s.goal == Goal::Hunt || s.goal == Goal::Trail) && !s.foes.empty())
	{
		for (const std::string& sign : s.targets) { if (!Over() && !g.quests.State(quest)->got.count(sign)) { r.Touch(sign, Verb::Use); r.Run(0.3f); } }
		return Over() || Fell(r, s.foes[0], Over);
	}
	if (s.goal == Goal::Trial)
	{
		// A race is run straight from flag to flag, over a beam or through a gate where somebody who plans his steps would go round.
		for (const SourceDef& o : g.quests.sources) { if (o.id == quest && o.kind == Found::Trial && o.how == TrialKind::Race && r.Touch(o.stone, Verb::Trial)) { while (g.trial.On()) { const size_t was = g.trial.mark; if (!r.Go(g.trial.course[was], 20.f, [&] { return !g.trial.On() || g.trial.mark != was; }, 1.f)) { break; } } r.Run(0.5f); } }
		if (Over()) { return true; }
	}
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
inline bool Old(Chapter& r, const std::string& quest)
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
inline bool Do(Chapter& r, const std::string& quest)
{
	const QuestDef* d = r.g.quests.Def(quest);
	if (!d) { return false; }
	if (!d->begins.empty()) { r.Run(0.5f); CHECKM(r.g.quests.State(quest), "%s does not begin by itself", quest.c_str()); }
	else if (!r.g.quests.State(quest)) { CHECKM(r.g.quests.Holds(d->when), "%s: its giver keeps it to himself, '%s'", quest.c_str(), d->when.c_str()); for (int k = 0; k < 6 && !r.g.quests.State(quest); ++k) { const Thing* by = r.world.FindThing(d->giver); r.Touch(d->giver, by && by->kind == ThingKind::Relic ? Verb::Use : Verb::Talk); r.Run(0.2f); } }
	const bool ok = Old(r, quest);
	CHECKM(ok && r.g.quests.Done(quest), "%s stops at '%s': %s", quest.c_str(), r.At(quest).c_str(), r.g.quests.Line(quest).c_str());
	return ok;
}
} // namespace whole
