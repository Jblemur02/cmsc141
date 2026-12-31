// Every one of the 150 weapons fights for a minute against a guard, an elite and a guardian who all fight back, in hands that know the basics:
// they come closer, strike in rows, parry what they see coming and step aside from the rest. Nothing breaks, nobody stands about for good, and a guardian leaves no phase out.
//   test_arms_minute [part parts]
#include "far.h"
using namespace ab;

namespace
{
constexpr float kStep = 1.f / 60.f;
const char* const kWho[] = {"guard", "elite", "guardian"};
struct Result { int kills = 0, phases = 0; float lazy = 0.f, dealt = 0.f; };

struct Bout : Yard
{
	Rng r;
	int foe = -1, who;
	float idle = 0.f, dead = 0.f, seen = -1.f, up = 0.f;
	Vec3 stood;
	Act act = Act::Free;
	uint32_t serial = 0;
	Result tally;
	int phase = 0;
	bool good = true;
	const bool shoots;

	Bout(Weapon w, int whom) : Yard(w, 31u), r(400u + static_cast<uint32_t>(whom)), who(whom), shoots(IsRanged(w)) { Next(); }
	void Next()
	{
		d.ClearFoes(7); d.hero.pos = {}; dead = idle = 0.f;
		if (who == 2)
		{
			if (d.boss.Active()) { d.StandDown(); }
			d.StartBoss(Boss::Bellkeeper, {600.f, 0.f, 0.f}, 180.f, {}, 1400.f, false); foe = d.boss.fighter;
			// Small enough that a minute sees all of him.
			Of(foe).maxHp *= 0.6f; Of(foe).hp = Of(foe).maxHp; phase = d.boss.phase; tally.phases = std::max(tally.phases, 1);
		}
		else { foe = Put(who == 0 ? Foe::Watchman : Foe::Bulwark, shoots ? 900.f : 400.f, 0.f, true, true); }
		whole[foe] = Of(foe).hp; stood = Of(foe).pos;
	}
	/** Seconds until his next blow falls, or 9. */
	float Coming() { const Fighter& f = Of(foe); if (f.act != Act::Attack || !f.mv) { return 9.f; } for (const Strike& s : f.mv->strikes) { if (s.t0 > f.t && s.shape != Shape::Shot) { return s.t0 - f.t; } } return 9.f; }
	void Hands()
	{
		Fighter* f = d.Find(foe);
		const Hero& h = d.hero;
		in.move = {}; in.lock = foe;
		if (!f || !f->Alive()) { in.aim = in.loose = in.heavyHeld = in.guardHeld = false; return; }
		const Vec3 to = Norm(Flat(f->pos - h.pos));
		const float gap = Dist2D(f->pos, h.pos), when = Coming(), u = r.R(0.f, 1.f);
		for (int& n : d.bag.count) { n = std::max(n, 6); }
		if (shoots)
		{
			if (!h.drawn) { in.ranged = true; }
			far::PointAt(*this, foe); in.aim = true;
			if (when < 0.3f && gap < 420.f) { in.move = YawRight(DirYaw(to)) * (u < 0.5f ? 1.f : -1.f); in.dodge = u < 0.4f; }
			else if (gap < 450.f) { in.move = to * -1.f; }
			if (Pulls(GetRanged(arm).style)) { in.loose = !(h.aim.pull >= 0.999f && u < 0.2f); }
			else { if (d.quiver->undone[static_cast<int>(arm)] > 0 && h.act != Act::Reload) { in.reload = true; } in.loose = !in.loose && u < 0.3f; }
			return;
		}
		if (up > 0.f) { up -= kStep; if (up <= 0.f) { in.guardHeld = false; } return; }
		if (in.heavyHeld) { if (h.act == Act::Charge && h.t < 0.7f && when > 0.5f) { return; } in.heavyHeld = false; return; }
		if (when < 0.14f && gap < 520.f) { if (u < 0.55f) { in.guard = in.guardHeld = true; up = 0.3f; } else { in.move = u < 0.8f ? YawRight(DirYaw(to)) : to * -1.f; in.dodge = true; } return; }
		const float want = f->radius + 60.f + Clamp(GetWeapon(arm).light[0].strikes[0].reach * 0.45f, 50.f, 150.f);
		if (gap > want) { in.move = to; in.sprinting = gap > 600.f; } else { in.sprinting = false; }
		if (gap > want + 90.f) { return; }
		if (u < 0.10f) { in.light = true; } else if (u < 0.13f) { in.heavy = in.heavyHeld = true; } else if (u < 0.134f && h.charges > 0) { in.echo = true; } else if (u < 0.137f) { in.sheathe = true; }
	}
	void Go()
	{
		const char* const name = GetArm(arm).name;
		for (int i = 0; i < 3600 && good; ++i)
		{
			Hands(); Tick();
			d.hero.hp = std::max(d.hero.hp, 60.f);
			if (log.size() > 4000) { log.clear(); }
			const Hero& h = d.hero;
			if (!std::isfinite(h.pos.x + h.pos.y + h.pos.z + h.hp + h.guard + h.yaw)) { CHECKM(false, "%s loses him", name); good = false; }
			const Fighter* f = d.Find(foe);
			if (who == 2 && f && d.boss.Active())
			{
				if (d.boss.phase > phase + 1) { CHECKM(false, "%s: the guardian goes from %d to %d", name, phase, d.boss.phase); good = false; }
				phase = d.boss.phase; tally.phases = std::max(tally.phases, phase + 1);
			}
			// Read before he is counted as fallen: one musket ball is enough for a guard.
			if (f) { tally.dealt = std::max(tally.dealt, Lost(foe)); }
			if (!f || !f->Alive() || (who == 2 && !d.boss.Active()))
			{
				if (dead <= 0.f)
				{
					++tally.kills;
					// He falls in his last phase and not before.
					if (who == 2) { CHECKM(phase == 1, "%s: the guardian falls in phase %d", name, phase); }
				}
				if ((dead += kStep) > 3.f) { Next(); }
				continue;
			}
			// Somebody who neither walks nor strikes nor falls nor gets up again is stuck.
			if (f->act != act || Dist2D(f->pos, stood) > 30.f || f->serial != serial) { idle = 0.f; act = f->act; stood = f->pos; serial = f->serial; }
			else { idle += kStep; }
			tally.lazy = std::max(tally.lazy, idle);
			if (idle > 9.f) { CHECKM(false, "%s: a %s has been stuck in act %d for nine seconds", name, kWho[who], static_cast<int>(f->act)); good = false; }
		}
	}
};
} // namespace

int main(int argc, char** argv)
{
	const int part = argc > 2 ? std::atoi(argv[1]) : 0, parts = argc > 2 ? std::atoi(argv[2]) : 1;
	std::printf("  %-22s %8s %8s %14s   longest rest\n", "kills in a minute", "guards", "elites", "guardians");
	int phases = 0, falls = 0, ran = 0;
	for (int i = 0; i < kWeapons; ++i)
	{
		if (i % parts != part) { continue; }
		const Weapon w = static_cast<Weapon>(i);
		Result t[3];
		for (int who = 0; who < 3; ++who) { Bout b(w, who); b.Go(); t[who] = b.tally; CHECKM(b.tally.dealt > 0.f, "%s never hurts a %s", GetArm(w).name, kWho[who]); }
		std::printf("  %-22s %8d %8d %3d, phase %d   %.1f %.1f %.1f s\n", GetArm(w).name, t[0].kills, t[1].kills, t[2].kills, t[2].phases, static_cast<double>(t[0].lazy), static_cast<double>(t[1].lazy), static_cast<double>(t[2].lazy));
		CHECKM(t[0].kills > 0, "%s does not beat one guard in a minute", GetArm(w).name);
		++ran; phases += t[2].phases == 2 ? 1 : 0; falls += t[2].kills > 0 ? 1 : 0;
	}
	std::printf("  %d weapons: %d saw both phases, with %d the guardian fell\n", ran, phases, falls);
	return Done("arms_minute");
}
