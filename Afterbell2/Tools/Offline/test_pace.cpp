// What one frame of the rules costs in the heaviest places: the game itself, the figures, the effects and the page, each by its own processor time, so that a busy machine does not count.
#include "ab/Cast.h"
#include "ab/Fx.h"
#include "ab/Screens.h"
#include "rig.h"
#include "type.h"
#include <ctime>
using namespace ab;

namespace
{
constexpr int kStages = 5;
const char* const kStage[kStages] = {"game", "figures", "effects", "page", "walking"};
double Now() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return static_cast<double>(t.tv_sec) * 1e3 + static_cast<double>(t.tv_nsec) * 1e-6; }

struct Place : Rig
{
	Cast cast; Effects fx; Screens s; Prefs prefs; UiInput none; TypeRuler ruler{AB_ROOT};
	std::vector<double> spent[kStages], whole;
	Place() { g.NewGame(); g.SkipIntro(); g.view = {}; Run(0.3f); s.Home(Page::None); d.invincible = true; }
	void Frame(const Pad& p, bool counts)
	{
		const float dt = 1.f / 60.f;
		double at[kStages + 1]; at[0] = Now();
		g.Tick(dt, p); at[1] = Now();
		if (!g.placed) { walk.s = g.stride; walk.Move(dt * g.duel.MotionScale(), g.HeroExtra()); g.stride.pos = walk.s.pos; g.stride.vel = walk.s.vel; g.stride.grounded = walk.s.grounded; g.stride.floorNormal = walk.s.floorNormal; g.stride.floorTags = walk.s.floorTags; }
		const double walked = Now() - at[1]; at[1] = Now();
		if (g.travelling) { g.Arrive(); }
		const double a = Now(); cast.Tick(dt, g); const double b = Now(); fx.Tick(dt, g, cast); fx.Build(g.lens.eye, YawRight(g.lens.yaw), {0.f, 0.f, 1.f}, g); const double c = Now();
		s.Frame(dt, g, prefs, none, 16.f / 9.f, &ruler); const double e = Now();
		g.events.clear(); g.steps.clear(); g.wantSave = false;
		if (!counts) { return; }
		const double parts[kStages] = {at[1] - at[0] - walked, b - a, c - b, e - c, walked};
		for (int i = 0; i < kStages; ++i) { spent[i].push_back(parts[i]); }
		whole.push_back(parts[0] + parts[1] + parts[2] + parts[3]);
	}
	static double Of(std::vector<double> v, double share) { std::sort(v.begin(), v.end()); return v.empty() ? 0. : v[static_cast<size_t>(share * static_cast<double>(v.size() - 1))]; }
	double Report(const char* name)
	{
		std::printf("  %-34s %6.2f ms, %5.2f in the slowest twentieth, %5.2f at worst;", name, Of(whole, 0.5), Of(whole, 0.95), Of(whole, 1.));
		for (int i = 0; i < kStages; ++i) { std::printf("  %s %.2f/%.2f", kStage[i], Of(spent[i], 0.5), Of(spent[i], 0.95)); }
		std::printf("   (%zu foes, %zu bodies, %zu models, %zu words)\n", d.foes.size(), cast.bodies.size(), cast.models.size(), s.canvas.cmds.size());
		const double all = Of(whole, 0.95); for (std::vector<double>& v : spent) { v.clear(); } whole.clear(); return all;
	}
	void Look(float seconds, const Vec3& to, bool runs)
	{
		for (int i = 0; i < static_cast<int>(seconds * 60.f); ++i) { Pad p; p.turn = 0.8f; if (runs) { p.move = Norm(Flat(to - g.stride.pos)); p.sprint = true; } d.hero.hp = 100.f; Frame(p, i > 60); }
	}
};
} // namespace

int main()
{
	Place r; double most = 0.;
	r.Teleport(OnLand(2.8f, -84.f), 90.f); r.g.SetHour(19.2f);
	for (int i = 0; i < 300; ++i) { r.Frame({}, false); }
	r.Look(25.f, OnLand(2.8f, 60.f), true); most = std::max(most, r.Report("the capital at evening"));
	for (const QuestDef& q : r.g.quests.defs) { r.g.quests.Start(q.id); }
	r.Look(10.f, OnLand(2.8f, -84.f), true); most = std::max(most, r.Report("with every quest begun")); int on = 0; for (const auto& q : r.g.prog.quests) { on += q.second.step >= 0; } std::printf("  %zu quests in the book, %d begun\n", r.g.quests.defs.size(), on);
	r.g.sky.rain = 1.f; r.Look(10.f, OnLand(2.8f, -84.f), true); most = std::max(most, r.Report("and in the rain"));
	{ // The largest garrison, every one of them awake.
		const Outpost* big = nullptr; for (const Outpost& o : r.world.outposts) { if (!big || o.guards.size() > big->guards.size()) { big = &o; } }
		r.Teleport(OnLand(big->pos.x / kM, big->pos.y / kM), 0.f);
		for (int i = 0; i < 120; ++i) { r.Frame({}, false); }
		for (Fighter& f : r.d.foes) { f.aware = true; }
		r.d.noises.push_back({r.g.stride.pos, 9000.f, false, false});
		for (int i = 0; i < 900; ++i) { Pad p; p.turn = 0.6f; p.light = i % 24 == 0; p.guard = i % 70 > 50; for (Fighter& f : r.d.foes) { f.aware = true; f.hp = std::max(f.hp, 40.f); } r.d.hero.hp = 100.f; r.Frame(p, i > 30); }
		most = std::max(most, r.Report((big->name + " in alarm").c_str()));
	}
	{ // The landing where the lantern rafts pass.
		for (const Carrier& c : r.world.carriers)
		{
			if (c.id != "lantern-line") { continue; }
			r.g.SetHour(20.5f); Vec3 at = c.path[0]; r.Teleport({at.x, at.y, at.z + 40.f}, 0.f);
			for (int i = 0; i < 200; ++i) { r.Frame({}, false); }
			r.Look(12.f, c.path[c.path.size() / 2], true);
		}
		most = std::max(most, r.Report("among the lantern rafts"));
	}
	{ // A guardian with everything he has.
		r.Teleport(r.world.arenas[0].gate); for (int i = 0; i < 900 && !r.d.boss.Active(); ++i) { Pad p; p.move = Norm(Flat(r.world.arenas[0].pos - r.g.stride.pos)); r.Frame(p, false); }
		for (int i = 0; i < 1200; ++i) { Pad p; p.light = i % 20 == 0; r.d.hero.hp = 100.f; r.Frame(p, true); }
		most = std::max(most, r.Report("the first guardian"));
	}
	CHECKM(most < 4.0, "%.2f ms in nineteen of twenty frames", most);
	return Done("pace");
}
