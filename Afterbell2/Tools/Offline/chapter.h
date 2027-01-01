#pragma once
// Plays quests for the tests of the chapters, through the keys a player has. `Step` does whatever the current step of a quest asks for, and `Play` goes on until it is done.
// What it does not know how to do is the interesting part of a chapter, and that is for its own test: getting something wrong, coming back later, looking at what has changed.
#include "mainline.h"
#include "saves.h"
#include <functional>
#include <map>
#include <set>

struct Chapter : Rig
{
	using Rig::Rig;
	bool weak = true;                              // whoever attacks falls at one blow. The fights themselves are measured elsewhere
	std::map<std::string, int> sides;              // which side of a choice to take, by its id. The first, if it is not in here
	std::function<void()> also;                    // called every frame while it plays, to look at something

	void Fresh(const ab::Vec3& at) { g.NewGame(); g.SkipIntro(); g.view = {}; d.invincible = true; g.quests.Learn("hint-hands"); g.quests.Learn("hint-fragile"); Teleport(at); Run(0.5f); said.clear(); }
	/** Saved, loaded, and exactly the same as before. */
	bool Reload() { const bool ok = SavesBack(g); d.invincible = true; Run(0.3f); return ok; }
	/** From the last save the game itself asked for, as after a crash. */
	bool Crash() { std::string e; const bool ok = g.LoadGame(slot, "", e); d.invincible = true; Run(0.3f); return ok; }
	void Begin(const std::string& quest) { g.quests.Start(quest); g.prog.tracked = quest; Run(0.2f); }
	int Got(const std::string& quest) { const ab::QuestSave* s = g.quests.State(quest); return s ? static_cast<int>(s->got.size()) : -1; }
	/** The step a quest is at, or "done", or nothing. */
	std::string At(const std::string& quest) const { const ab::QuestStep* s = g.quests.Current(quest); return s ? s->id : g.quests.Done(quest) ? "done" : ""; }
	bool Told(const std::string& what) const { for (const ab::Note& n : said) { if (n.b.find(what) != std::string::npos || n.a.find(what) != std::string::npos) { return true; } } return false; }
	/** How many of an encounter are out and standing. */
	int Out(const std::string& encounter) const { int n = 0; for (const ab::Fighter& f : g.duel.foes) { n += f.Alive() && f.encounter >= 0 && f.encounter < static_cast<int>(world.encounters.size()) && world.encounters[static_cast<size_t>(f.encounter)].id == encounter ? 1 : 0; } return n; }
	bool Shown(const std::string& thing) const { const int i = world.ThingIndex(thing); return i >= 0 && g.ThingShown(static_cast<size_t>(i)); }
	bool On(ab::Layer l) const { return world.layers.test(static_cast<size_t>(l)); }
	void Weaken() { for (ab::Fighter& f : d.foes) { if (f.kind != ab::Foe::Dummy) { f.hp = std::min(f.hp, 1.f); } } }
	/** What somebody says when he is spoken to now. */
	std::string Says(const std::string& who) { const size_t at = said.size(); if (!Touch(who, ab::Verb::Talk)) { return {}; } Tick(); for (size_t i = at; i < said.size(); ++i) { if (said[i].kind == ab::NoteKind::Talk) { return said[i].b; } } return {}; }
	/** On foot, or in the saddle, in a straight line, for some seconds or until something is so. */
	bool Go(const ab::Vec3& to, float seconds, const std::function<bool()>& there = {}, float slow = 1.f) { for (float t = 0.f; t < seconds; t += 1.f / 60.f) { if (there ? there() : Dist2D(g.stride.pos, to) < 60.f) { return true; } ab::Pad p; p.move = ab::Norm(ab::Flat(to - g.stride.pos)) * slow; Tick(p); if (also) { also(); } } return false; }
	/** Whistles, waits for the animal, walks up to it and gets on. */
	bool Mount() { for (int k = 0; k < 5 && !g.Riding(); ++k) { if (!g.steed.Near(g.stride.pos)) { ab::Pad p; p.mount = true; Tick(p); Run(3.f); Go(g.steed.pos, 6.f, [&] { return g.steed.Near(g.stride.pos); }); } ab::Pad p; p.mount = true; Tick(p); Run(1.f); } return g.Riding(); }
	/** What every step owes the player: a line in the journal, and a place on the map and the compass. */
	bool Marked(const std::string& quest) const { return !g.quests.Line(quest).empty() && !g.quests.Markers(quest).empty(); }
	/** Somewhere to stand near a place, a little way off, and never inside something. */
	void Near(const ab::Vec3& at, float off = 400.f)
	{
		using namespace ab;
		for (int n = 0; n < 32; ++n) { const Vec3 q = at + YawDir(22.5f * static_cast<float>(n)) * (n < 16 ? off : off * 0.5f); const float z = world.Ground(q + Vec3(0.f, 0.f, 150.f), 500.f); if (z > -1e8f && std::fabs(z - at.z) < 300.f && World::WaterAt(q.x, q.y) < z + 40.f && world.Free({q.x, q.y, z + 14.f}, 32.f, 164.f)) { Teleport({q.x, q.y, z}, DirYaw(at - q)); Run(0.3f); return; } }
		Teleport(at); Run(0.3f);
	}
	/** Beside somebody who walks, dealing with whoever is after him. */
	bool Beside(const std::function<ab::Vec3()>& him, float seconds, const std::function<bool()>& until)
	{
		using namespace ab;
		for (float t = 0.f; t < seconds && !until(); t += 1.f / 60.f)
		{
			if (also) { also(); }
			if (Foes()) { if (weak) { Weaken(); } Fight(); continue; }
			Pad p; const Vec3 off = Flat(him() - g.stride.pos);
			if (Len(off) > 380.f) { p.move = Norm(off) * (Len(off) > 700.f ? 1.f : 0.5f); p.sprint = Len(off) > 1500.f; }
			Tick(p);
		}
		return until();
	}
	/** Fights whoever comes until something is so. */
	bool Stand(const ab::Vec3& at, float seconds, const std::function<bool()>& until)
	{
		using namespace ab;
		for (float t = 0.f; t < seconds && !until(); t += 1.f / 60.f)
		{
			if (also) { also(); }
			if (Foes()) { if (weak) { Weaken(); } Fight(); continue; }
			Pad p; const Vec3 off = Flat(at - g.stride.pos); if (Len(off) > 200.f) { p.move = Norm(off) * (Len(off) > 600.f ? 1.f : 0.4f); } Tick(p);
		}
		return until();
	}
	/** Rides behind the herd, seen from the pen, and then slowly forward. */
	bool Drive(const std::string& quest, const ab::QuestStep& s, float seconds, const std::function<bool()>& until)
	{
		using namespace ab;
		const Vec3 pen = s.way.back();
		const float reach = s.reach;
		const auto Mid = [&] { Vec3 m; int n = 0; const auto it = g.quests.runs.find(quest); if (it != g.quests.runs.end()) { for (const Vec3& p : it->second.pos) { if (Dist2D(p, pen) > reach) { m += p; ++n; } } } return n ? m * (1.f / static_cast<float>(n)) : pen; };
		for (float t = 0.f; t < seconds && !until(); t += 1.f / 60.f)
		{
			if (also) { also(); }
			const Vec3 mid = Mid(), way = Norm(Flat(pen - mid)), me = g.stride.pos;
			const float behind = -Dot(me - mid, way), side = Dot(me - mid, YawRight(DirYaw(way)));
			const Vec3 to = behind < 300.f ? mid - way * 1300.f + YawRight(DirYaw(way)) * (side > 0.f ? 1700.f : -1700.f) : mid - way * 800.f;
			Pad p; const Vec3 off = Flat(to - me); p.move = Norm(off) * Clamp(Len(off) / 700.f, 0.25f, 1.f); Tick(p);
		}
		return until();
	}
	/** Looks at a point, as the camera does it. */
	void Look(const ab::Vec3& at) { const ab::Vec3 d = ab::Norm(at - g.lens.eye); g.lens.yaw = ab::DirYaw(d); g.lens.pitch = std::asin(ab::Clamp(d.z, -1.f, 1.f)) / ab::kDeg; }
	/** Steps up to the stone of a weapon source and runs its course until it is won, lost or out of time. */
	bool Course(const std::string& quest)
	{
		using namespace ab;
		const SourceDef* s = nullptr;
		for (const SourceDef& o : g.quests.sources) { if (o.id == quest) { s = &o; } }
		if (!s || s->stone.empty() || !Touch(s->stone, Verb::Trial) || g.trial.source != quest) { return false; }
		const float end = time + s->seconds + 2.f;
		if (s->kind == Found::Marksman)
		{
			Go(s->mark, 3.f);
			if (!IsRanged(d.hero.Current())) { Pad p; p.ranged = true; Tick(p); Run(0.4f); }
			for (int k = 0; time < end && g.trial.On(); ++k)
			{
				const RangedDef& r = GetRanged(d.hero.Current());
				size_t next = 0; int least = 1000;
				for (size_t i = 0; i < s->targets.size(); ++i) { if (!g.trial.down[i] && s->targets[i].order < least) { least = s->targets[i].order; next = i; } }
				const float gap = Dist(s->targets[next].at, g.stride.pos), fly = gap / std::max(r.speed * d.hero.mods.speed, 100.f);
				// Against the wind by as much as it will carry the shot.
				const Vec3 side = s->rule == "wind" ? YawRight(DirYaw(s->targets[0].at - s->mark)) * (0.5f * 460.f * fly * fly * g.CourseWay()) : Vec3();
				Look(TargetAt(s->targets[next], g.trial.t + fly) - side);
				Pad p; p.guard = true;
				const AimState& a = d.hero.aim;
				p.lightHeld = d.hero.act == Act::Reload ? false : Pulls(r.style) ? !(a.pull >= 1.f && a.full > 0.25f && (a.steady > 0.85f || a.full > 2.2f)) && a.recover <= 0.f : a.raise >= 1.f && a.recover <= 0.f && k % 30 > 26;
				p.reload = d.WantsLoading() && r.style != Style::Sling;     // on a sling that key picks another kind of stone
				Tick(p); if (also) { also(); }
			}
		}
		else if (s->how == TrialKind::Puzzle)
		{
			while (time < end && g.trial.On())
			{
				if (g.trial.tune.empty() || g.trial.shown < g.trial.tune.size()) { Tick(); continue; }
				const int lamp = g.trial.tune[std::min(g.trial.played, g.trial.tune.size() - 1)];
				Go(s->course[static_cast<size_t>(lamp) + 1], 12.f, [&] { return !g.trial.On() || (g.prompt.verb == Verb::Touch && g.prompt.thing == lamp); });
				Pad p; p.interact = true; Tick(p); Run(0.1f);
			}
		}
		else if (s->how == TrialKind::Fight) { Stand(s->mark, s->seconds + 2.f, [&] { return !g.trial.On(); }); }
		else { while (time < end && g.trial.On()) { const Vec3 to = g.trial.course[g.trial.mark]; const size_t was = g.trial.mark; if (!Walk(to, end - time, s->how == TrialKind::Climb ? 160.f : 400.f)) { break; } Go(to, 3.f, [&] { return !g.trial.On() || g.trial.mark != was; }, 0.5f); if (g.trial.On() && g.trial.mark == was) { break; } } }
		Run(0.3f);
		return g.prog.trials.count(s->stone) > 0;
	}
	/** Does what the current step asks for. True when it is behind him. */
	bool Step(const std::string& quest)
	{
		using namespace ab;
		const QuestStep* now = g.quests.Current(quest);
		if (!now) { return false; }
		const QuestStep s = *now;
		const QuestDef* def = g.quests.Def(quest);
		const auto Over = [&] { const QuestStep* n = g.quests.Current(quest); return n != now; };
		const auto Got_ = [&](const std::string& what) { const QuestSave* k = g.quests.State(quest); return k && k->got.count(what) > 0; };
		const auto Pos = [&](const std::string& thing) { const Thing* t = world.FindThing(thing); return t ? t->pos : Vec3(); };
		switch (s.goal)
		{
		case Goal::Reach: Near(s.enter < Region::Count ? World::Centre(s.enter) : s.at, std::max(300.f, s.reach + 300.f)); if (!Over()) { Walk(s.at, 60.f, std::max(120.f, s.reach * 0.6f)); } break;
		case Goal::Talk: case Goal::Guide: for (const std::string& t : s.targets) { for (int k = 0; k < 6 && !Over(); ++k) { Touch(t, Verb::Talk); Run(0.2f); } } break;
		case Goal::Use: case Goal::Order: for (const std::string& t : s.targets) { if (!Over() && !Got_(t)) { Touch(t, Verb::Use); Run(0.3f); } } break;
		case Goal::Read: for (const std::string& t : s.targets) { for (int k = 0; k < 4 && !Over() && !g.prog.notes.count(t); ++k) { Touch(t, Verb::Read); Run(0.2f); } } break;
		case Goal::Clear: for (const std::string& t : s.targets) { for (const Encounter& e : world.encounters) { if (e.id == t) { Near(e.pos, e.radius + 300.f); Stand(e.pos, 180.f, Over); } } } break;
		case Goal::Slay: for (const Boss b : {s.boss, s.also}) { if (b < Boss::Count && !g.prog.Has(b)) { mainline::Win(*this, b); } } break;
		case Goal::Deliver: if (def && g.quests.timed != quest) { Touch(s.who.empty() ? def->giver : s.who, Verb::Talk); Run(0.2f); } Touch(s.targets[0], Verb::Talk); break;
		case Goal::Decide:
		{
			const ChoiceDef* c = g.quests.Choice(s.choice);
			if (!c) { break; }
			const auto it = sides.find(s.choice);
			const int side = it == sides.end() ? 0 : it->second;
			if (!s.targets.empty() && g.quests.hands != s.targets[0]) { if (!Touch(s.targets[0], Verb::Lift)) { break; } }
			Near(Pos(c->side[side].target), 180.f); if (!Press(Verb::Decide) && !Touch(c->side[side].target, Verb::Decide)) { break; }
			g.Answer(true); Run(0.3f);
			break;
		}
		case Goal::Carry:
			for (const std::string& t : s.targets)
			{
				if (Over() || Got_(t)) { continue; }
				if (g.quests.hands != t && !Touch(t, Verb::Lift)) { break; }
				Run(0.3f); Near(Pos(s.to), 500.f);
				if (!Go(Pos(s.to), 30.f, [&] { return g.prompt.verb == Verb::Place; }, 0.7f)) { Near(Pos(s.to), 130.f); }
				Press(Verb::Place); Run(0.3f);
			}
			break;
		case Goal::Escort: Near(Pos(s.who), 300.f); Beside([&] { return Pos(s.who); }, 600.f, Over); break;
		case Goal::Hunt:
			for (const std::string& t : s.targets) { if (!Got_(t)) { Touch(t, Verb::Use); Run(0.3f); } }
			for (const Encounter& e : world.encounters) { if (!s.foes.empty() && e.id == s.foes[0]) { Near(e.pos, e.radius + 400.f); Stand(e.pos, 180.f, Over); } }
			break;
		case Goal::Trail:
			for (const std::string& t : s.targets) { if (!Got_(t) && !Over()) { Touch(t, Verb::Use); Run(0.3f); } }
			for (const Encounter& e : world.encounters) { if (!s.foes.empty() && e.id == s.foes[0]) { Near(e.pos, e.radius + 400.f); Stand(e.pos, 180.f, Over); } }
			if (!s.to.empty())
			{
				// A box that only opens at a certain hour. The hour is his to wait for.
				if (const Thing* box = world.FindThing(s.to)) { for (int h = 0; h < 48 && g.quests.Asleep(*box); ++h) { g.prog.hour = std::fmod(g.prog.hour + 1.f, 24.f); Near(box->pos, 200.f); Run(h % 2 ? 6.f : 0.5f); } }
				Touch(s.to, Verb::Use); Run(0.3f);
			}
			break;
		case Goal::Trial: for (int k = 0; k < 3 && !Over(); ++k) { Course(quest); } break;
		case Goal::Defend: Near(s.at, 300.f); Stand(s.at, 400.f, Over); break;
		case Goal::Herd: { const Vec3 back = s.way[0] + Norm(Flat(s.way[0] - s.way[1])) * 1500.f; Near(back, 100.f); if (Mount()) { Drive(quest, s, 600.f, Over); } if (g.Riding()) { Pad p; p.mount = true; Tick(p); Run(1.f); } break; }
		case Goal::Wait:
			// Whoever stands there to be talked to comes first, so he looks for a place a little further off.
			for (const float share : {0.2f, 0.45f, 0.7f}) { if (Over()) { break; } if (s.reach > 0.f) { Near(s.at, s.reach * share); } if (Press(Verb::Sit)) { for (int i = 0; i < 60 * 30 && !Over(); ++i) { Tick(); } } }
			break;
		case Goal::Parts: for (const std::string& p : s.targets) { if (g.quests.Active(p)) { Play(p); } } break;
		default: break;                            // races, bells, spirits and the end of the story are played by the tests that know them
		}
		for (int i = 0; i < 90 && !Over(); ++i) { Tick(); }
		return Over();
	}
	/** Goes on until the quest is done, or until it has come to a step. Begins it with its giver if it has not begun. */
	bool Play(const std::string& quest, const std::string& until = "")
	{
		using namespace ab;
		const QuestDef* def = g.quests.Def(quest);
		if (!def) { return false; }
		const Thing* by = def->giver.empty() ? nullptr : world.FindThing(def->giver);
		if (!g.quests.State(quest) && by) { for (int k = 0; k < 6 && !g.quests.State(quest); ++k) { Touch(def->giver, by->kind == ThingKind::Relic ? Verb::Use : Verb::Talk); Run(0.2f); } }
		if (!g.quests.State(quest) && g.quests.Loose(*def)) { const QuestStep& first = def->steps[0]; Touch(first.targets.empty() ? first.to : first.targets[0], Verb::Use); Run(0.3f); }
		for (int k = 0; k < 40 && g.quests.Active(quest); ++k)
		{
			if (!until.empty() && At(quest) == until) { return true; }
			const std::string at = At(quest);
			CHECKM(Marked(quest) || g.quests.Current(quest)->goal == Goal::Parts || g.quests.Current(quest)->goal == Goal::Wait, "%s, %s: no line or no place on the map", quest.c_str(), at.c_str());
			if (!Step(quest)) { std::printf("  %s stays at %s: '%s'\n", quest.c_str(), at.c_str(), g.quests.Line(quest).c_str()); return false; }
			CHECKM(Reload(), "%s: after %s a reload changes something", quest.c_str(), at.c_str());
		}
		return g.quests.Done(quest) && until.empty();
	}
};
