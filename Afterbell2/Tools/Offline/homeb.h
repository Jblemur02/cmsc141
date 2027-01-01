#pragma once
// What the tests of the Ash Steps, White Crown and the Hanging Court have in common.
#include "chapter.h"

struct Shore : Chapter
{
	/** The save of somebody who did the deed before there was a choice after it. */
	void Old(const char* deed, const char* after, const ab::Vec3& at)
	{
		Fresh(at);
		const ab::QuestDef* d = g.quests.Def(deed);
		g.quests.Start(deed); ab::QuestSave& s = g.prog.quests[deed]; s.done = true; s.step = static_cast<int>(d->steps.size());
		for (const ab::Layer l : d->on) { world.layers.set(static_cast<size_t>(l)); }
		g.prog.quests.erase(after);
		CHECKM(!g.quests.State(after), "%s runs before anything was loaded", after);
		CHECK(Reload_());
		CHECKM(g.quests.Active(after), "%s is not offered to an old save", after);
		g.prog.tracked = after; Run(0.3f);
	}
	/** Beaten where he stands, and up again at the last shrine. */
	void Die()
	{
		using namespace ab;
		d.invincible = false;
		if (!Foes()) { d.AddFoe(Foe::Watchman, g.stride.pos + Vec3(180.f, 0.f, 0.f), 180.f, 900, 1.f); }
		for (int i = 0; i < 60 * 60 && g.phase == Phase::Play; ++i) { g.duel.hero.hp = std::min(g.duel.hero.hp, 0.5f); Tick(); }
		CHECK(g.phase == Phase::Dead);
		for (int i = 0; i < 600 && g.phase == Phase::Dead; ++i) { Tick(); }
		d.invincible = true; CHECK(g.phase == Phase::Play); Run(0.5f);
	}
	/** Dies in the middle of a step and finds it as far as it was. */
	void DieAt(const char* quest) { const std::string at = At(quest); Die(); CHECKM(At(quest) == at, "after his death %s is at '%s' and not at '%s'", quest, At(quest).c_str(), at.c_str()); CHECK(Reload()); CHECKM(At(quest) == at, "%s is lost after a death and a reload", quest); }
	bool Stands(const char* who, float x, float y) { const int i = world.ThingIndex(who); const bool so = i >= 0 && Shown(who) && ab::Dist2D(g.ThingPos(static_cast<size_t>(i)), ab::Vec3(x, y, 0.f) * ab::kM) < 250.f; if (!so && i >= 0) { const ab::Vec3 p = g.ThingPos(static_cast<size_t>(i)); std::printf("  %s: %s at %.1f %.1f\n", who, Shown(who) ? "stands" : "is gone", p.x / 100.f, p.y / 100.f); } return so; }
	/** Whether somebody says one of his lines about something, if he is asked often enough. */
	bool Speaks(const char* who, const char* of) { for (int k = 0; k < 6; ++k) { const std::string s = Says(who); if (s.find(of) != std::string::npos) { return true; } if (k == 5) { std::printf("  %s says '%s'\n", who, s.c_str()); } Run(0.3f); } return false; }
	/** Brings what he holds to where it belongs, on foot the whole way, and puts it down there. The way leads over these places. */
	bool Bring(const char* to, const std::vector<ab::Vec3>& way = {})
	{
		using namespace ab;
		for (const Vec3& p : way) { if (!Go(p, 40.f)) { std::printf("  stopped at %.1f %.1f on the way to %.1f %.1f\n", g.stride.pos.x / 100.f, g.stride.pos.y / 100.f, p.x / 100.f, p.y / 100.f); return false; } }
		const Vec3 at = g.ThingPos(static_cast<size_t>(world.ThingIndex(to)));
		if (Dist2D(g.stride.pos, at) > 400.f && !Walk(at, 120.f, 300.f)) { return false; }
		if (g.quests.hands.empty()) { std::printf("  his hands are empty at %.1f %.1f\n", g.stride.pos.x / 100.f, g.stride.pos.y / 100.f); return false; }
		if (!Go(at, 10.f, [&] { return g.prompt.verb == Verb::Place; }, 0.6f)) { return false; }
		const bool so = Press(Verb::Place); Run(0.3f); return so;
	}
	/** Everybody has moved to where he belongs only when nobody was looking. */
	void Away(const ab::Vec3& to) { Teleport(to + ab::Vec3(20000.f, 0.f, 0.f)); Run(0.5f); Teleport(to); Run(0.5f); }

private:
	bool Reload_() { const std::string t = g.SaveText(); std::string e; const bool ok = g.LoadGame(t, "", e); d.invincible = true; Run(0.3f); return ok; }
};
