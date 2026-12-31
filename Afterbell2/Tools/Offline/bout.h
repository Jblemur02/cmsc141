// One blow at a time on the bench, thrown when a test says so.
#pragma once
#include "check.h"
#include "sim.h"

namespace bout
{
using namespace ab;
inline std::string gJson;
inline float gStep = 1.f / 120.f;
inline double D(float v) { return static_cast<double>(v); }
/** A blow that reaches everywhere. */
inline Strike Round(float at, uint16_t flags = 0, float lasts = 0.05f) { Strike s; s.t0 = at; s.t1 = at + lasts; s.shape = Shape::Disc; s.reach = 1400.f; s.damage = 20.f; s.guard = 20.f; s.flags = flags; return s; }
inline Move Blow(std::vector<Strike> strikes, float total = 1.4f) { Move m; m.id = "test"; m.clip = Clip::SlashR; m.total = total; m.strikes = std::move(strikes); return m; }

struct Ring : Bench
{
	uint32_t swings = 5000;
	explicit Ring(std::initializer_list<Ability> have = {})
	{
		std::string err;
		graph.Load(gJson, err); book.Bind(&graph);
		for (const Ability a : have) { for (const int i : book.CheapestRoute(graph.NodeOf(a), 12).order) { book.Buy(i, 12, 1); } }
		d.Reset(3); d.Bind(&book, &world); d.Rest();
		in.lock = -1;
	}
	int Put(Foe k, float x, float y = 0.f) { const int id = d.AddFoe(k, {x, y, 0.f}, 180.f, 1); Fighter& f = *d.Find(id); f.aware = true; f.cool = 99.f; return id; }
	/** The foe begins this blow now. */
	void Swings(int id, const ab::Move& m) { Fighter& f = *d.Find(id); f.act = Act::Attack; f.mv = &m; f.t = 0.f; f.hold = m.total; f.serial = ++swings; f.cool = 99.f; }
	void Go(float s) { Run(s, gStep); }
	int N(Ev e) const { const auto i = seen.find(e); return i == seen.end() ? 0 : i->second; }
	const Event* Last(Ev e) const { const Event* at = nullptr; for (const Event& x : log) { if (x.type == e) { at = &x; } } return at; }
	void Step(const Vec3& way = {0.f, 1.f, 0.f}) { in.dodge = true; in.move = way; Tick(gStep); in.move = {}; }
	void Roll(const Vec3& way = {0.f, 1.f, 0.f}) { in.roll = true; in.move = way; Tick(gStep); in.move = {}; }
	/** This foe strikes, and is parried `lead` seconds after the guard went up. The guard is down again afterwards. */
	bool Parry(int id, const ab::Move& m, float lead = 0.08f)
	{
		const int was = N(Ev::Parry);
		d.hero.yaw = DirYaw(d.Find(id)->pos - d.hero.pos);
		Swings(id, m); Go(m.FirstHit() - lead); in.guardHeld = true;
		for (int k = 0; k < 60 && N(Ev::Parry) == was; ++k) { Tick(gStep); }
		in.guardHeld = false;
		return N(Ev::Parry) > was;
	}
};
} // namespace bout
