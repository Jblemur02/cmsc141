#pragma once
// Ren in front of the things that want a tool. Everything goes in through the Pad, at any number of pictures per second.
#include "ab/Cast.h"
#include "ab/Fx.h"
#include "rig.h"
using namespace ab;

inline double D(float v) { return static_cast<double>(v); }
struct Hands : Rig
{
	float step = 1.f / 60.f;
	int snaps = 0, heard[3] = {};         // lines that went, sounds from a place, gates that began to move

	void Learn(Ability a) { for (const int i : g.book.CheapestRoute(g.graph.NodeOf(a), kAllBosses).order) { g.book.Buy(i, kAllBosses, 1); } CHECK(g.book.Has(a)); }
	void Learn(Stat s) { for (size_t i = 0; i < g.graph.Nodes().size(); ++i) { const int n = static_cast<int>(i); if (g.graph.At(n).stat == s && !g.graph.At(n).isAbility) { for (const int k : g.book.CheapestRoute(n, kAllBosses).order) { g.book.Buy(k, kAllBosses, 1); } } } CHECK(g.book.Mul(s) > 1.05f); }
	/** A new game with nobody in the way: every camp is free already, unless it is wanted. */
	void Fresh(bool camps = false)
	{
		g.NewGame(); g.SkipIntro(); g.view = {}; g.roaming = false; g.prog.night = 3; d.invincible = true;
		if (!camps) { for (const Outpost& o : world.outposts) { g.prog.freed.insert(o.id); } Load(); }
		said.clear(); snaps = 0; heard[0] = heard[1] = 0; step = 1.f / 60.f;
	}
	/** A night at a shrine, and back again. */
	void Sleep() { const Vec3 at = g.stride.pos; const float yaw = g.stride.yaw; for (const Thing& t : world.things) { if (t.kind == ThingKind::Shrine) { CHECK(Touch(t.id, Verb::Rest)); break; } } g.atShrine.clear(); Teleport(at, yaw); For(0.2f); }
	void Hold(Weapon w) { if (IsTrophy(w)) { g.prog.bosses |= 1u << (static_cast<int>(w) - 1); } else { g.prog.Grant(w); } g.atShrine = "here"; CHECKM(w == Weapon::Refrain || g.Equip(0, w), "%s", GetWeapon(w).name); if (w == Weapon::Refrain) { g.Equip(0, w); } g.atShrine.clear(); For(0.4f); CHECKM(d.hero.Current() == w, "%s is in hand", GetWeapon(d.hero.Current()).name); }
	void Load() { std::string err; CHECK(g.LoadGame(g.SaveText(), "", err)); g.view = {}; d.invincible = true; }
	void Step(Pad p = {})
	{
		Tick(p, step);
		for (const Event& e : g.events) { snaps += e.type == Ev::Snap ? 1 : 0; heard[0] += e.type == Ev::PropHit && e.tag == std::string_view("place") ? 1 : 0; heard[1] += e.type == Ev::Worked && e.b == 2 ? 1 : 0; }
		g.events.clear();
	}
	void For(float s, const Pad& p = {}) { for (float t = 0.f; t < s; t += step) { Step(p); } }
	size_t Of(CraftKind k, int n = 0) const { for (size_t i = 0; i < world.crafts.size(); ++i) { if (world.crafts[i].kind == k && n-- == 0) { return i; } } CHECK(false); return 0; }
	size_t Named(const std::string& id) const { for (size_t i = 0; i < world.crafts.size(); ++i) { if (world.crafts[i].id == id) { return i; } } CHECKM(false, "%s is missing", id.c_str()); return 0; }
	const Craftwork& C(size_t i) const { return world.crafts[i]; }
	CraftRun::State& S(size_t i) { return g.craft.works[i]; }
	/** On firm ground at most `far_` from a point, as near as there is room. The side `yaw` is tried first. */
	bool Beside(const Vec3& at, float yaw, float near_ = 90.f, float far_ = 250.f)
	{
		for (float r = near_; r <= far_; r += 20.f)
		{
			for (int k = 0; k < 16; ++k)
			{
				const Vec3 q = at + YawDir(yaw + 22.5f * static_cast<float>(k % 2 ? -(k + 1) / 2 : k / 2)) * r;
				const float z = world.Ground(q + Vec3(0.f, 0.f, 120.f), 300.f);
				if (z < -1e8f || std::fabs(z - at.z) > 120.f || z < World::WaterAt(q.x, q.y) - 30.f || !world.Free({q.x, q.y, z + 14.f}, 36.f, 164.f)) { continue; }
				Teleport({q.x, q.y, z}, DirYaw(at - q)); g.lens.yaw = DirYaw(at - q);
				For(0.2f);
				return true;
			}
		}
		return false;
	}
	/** In front of it, with its prompt showing. */
	bool Front(size_t i, float yaw)
	{
		if (!Beside(g.craft.works[i].at, yaw, 90.f, C(i).reach - 15.f)) { return false; }
		return About(i);
	}
	bool Front(size_t i) { return Front(i, C(i).yaw); }
	bool About(size_t i) const { const int n = static_cast<int>(i); return (g.prompt.verb == Verb::Craft && g.prompt.thing == n) || (g.prompt.verb == Verb::Asleep && g.prompt.thing == -1000 - n); }
	bool Ready(size_t i) const { return About(i) && g.prompt.verb == Verb::Craft; }
	void E() { Pad p; p.interact = true; Step(p); }
	void Look(const Vec3& at) { const Vec3 to = at - g.lens.eye; g.lens.yaw = DirYaw(to); g.lens.pitch = std::atan2(to.z, Len2D(to)) / kDeg; }
	/** Straight for it, jumping at what is in the way when `hop`. Seconds, or -1. */
	float Go(const Vec3& to, float seconds, float reach, bool hop = false)
	{
		const float start = time;
		float stuck = 0.f;
		while (time < start + seconds)
		{
			const Stride& s = g.stride;
			if (Dist2D(s.pos, to) < reach && std::fabs(s.pos.z - to.z) < 120.f && s.grounded) { return time - start; }
			Pad p;
			p.move = Norm(Flat(to - s.pos)); p.sprint = Dist2D(s.pos, to) > 260.f; p.jumpHeld = hop;
			g.lens.yaw = DirYaw(p.move);
			stuck = Len2D(s.vel) < 90.f && !s.Busy() ? stuck + step : 0.f;
			if (s.gait == Gait::Climb || s.gait == Gait::Ledge) { p.move = -s.wall; p.sprint = false; }
			else if (hop && s.gait == Gait::Ground && stuck > 0.12f) { p.jump = true; }
			else if (s.gait == Gait::Air && s.vel.z < 100.f) { p.sprint = false; }
			Step(p);
		}
		return -1.f;
	}
};
