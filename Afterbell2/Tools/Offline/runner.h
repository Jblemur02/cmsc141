// A body with Ren's rules and a very simple head: it runs at a point, jumps when the floor ends and climbs when told to.
#pragma once
#include "check.h"
#include "host.h"
#include "nav.h"
#include <cstring>
using namespace ab;
inline SkillGraph graph;
inline World* W = nullptr;

struct Runner
{
	Walker walk;
	SkillBook book;
	StrideInput in;
	float time = 0.f, damage = 0.f, top = -1e9f;
	float deep = 700.f;              // how far down she must see a floor before she jumps
	float tide = 0.f;                // how high the sea stands over its low mark
	int used[static_cast<int>(Gait::Count)] = {};
	int steps[static_cast<int>(Step::Count)] = {};
	bool log = false;
	Gait last = Gait::Ground;

	explicit Runner(const Vec3& at, float yaw = 0.f) { walk.world = W; book.Bind(&graph); walk.s.Bind(&book, W); walk.s.anchors = W->anchors; walk.s.Reset(at, yaw); }
	void Give(Ability a) { std::vector<std::string> ids; for (const SkillNode& n : graph.Nodes()) { if (n.ability == a) { ids = book.SaveIds(); (void)ids; } } const SkillRoute r = book.CheapestRoute(graph.NodeOf(a), 12); for (const int i : r.order) { book.Buy(i, 12, 999); } }
	void Tick(float dt = 1.f / 60.f)
	{
		in.water = World::WaterAt(walk.s.pos.x, walk.s.pos.y);
		if (tide > 0.f && in.water < 1.f) { in.water += tide * World::TideShare(walk.s.pos.x, walk.s.pos.y); }
		if (World::Height(walk.s.pos.x, walk.s.pos.y) > in.water) { in.water = -1e9f; }
		walk.s.Tick(dt, in);
		walk.Move(dt);
		time += dt;
		++used[static_cast<int>(walk.s.gait)];
		for (const StepEvent& e : walk.s.events) { ++steps[static_cast<int>(e.type)]; }
		walk.s.events.clear();
		damage += walk.s.landDamage; walk.s.landDamage = 0.f;
		top = std::max(top, walk.s.pos.z);
		if (log && walk.s.gait != last) { std::printf("  %6.2fs %-8s (%.1f, %.1f, %.1f) v %.0f\n", time, GaitName(walk.s.gait), walk.s.pos.x / 100, walk.s.pos.y / 100, walk.s.pos.z / 100, Len(walk.s.vel)); }
		last = walk.s.gait;
		in.jump = in.drop = in.dash = in.hook = false;
	}
	/** Heads for a point. Jumps over gaps and at walls, climbs when `climb` is set. */
	bool Go(const Vec3& goal, float seconds, float reach, bool sprint = true, bool jumpy = false, bool climb = false, float zReach = 320.f)
	{
		const float end = time + seconds;
		float stuck = 0.f, hung = 0.f, back = 0.f;
		Vec3 was;
		while (time < end)
		{
			const Vec3 p = walk.s.pos;
			if (Dist2D(p, goal) < reach && std::fabs(p.z - goal.z) < zReach && !walk.s.Scripted()) { return true; }
			const Vec3 d = Norm(Flat(goal - p));
			in.move = d; in.sprint = sprint; in.jumpHeld = true; in.aimYaw = DirYaw(d); in.aimPitch = 0.f;
			stuck = Len2D(walk.s.vel) < 90.f && !walk.s.Busy() ? stuck + 1.f / 60.f : 0.f;
			// Pressed against a corner in mid air: let go of it for a moment.
			hung = walk.s.gait == Gait::Air && Dist(p, was) < 1.f ? hung + 1.f / 60.f : 0.f; was = p;
			if (hung > 0.4f) { back = 0.3f; }
			if ((back -= 1.f / 60.f) > 0.f) { in.move = -d; }
			if (walk.s.gait == Gait::Ground)
			{
				if (jumpy)
				{
					// Jump when the roof is about to end.
					const float g = W->Ground(p + d * 130.f + Vec3(0.f, 0.f, 60.f), 320.f);
					if (g < -1e8f || g < p.z - 190.f) { in.jump = W->Ground(p + d * 130.f + Vec3(0.f, 0.f, 60.f), deep) > -1e8f || W->Ground(p + d * 420.f, deep) > -1e8f; }
				}
				if (jumpy && goal.z - p.z > 110.f && Dist2D(p, goal) < 420.f && std::fmod(time, 0.4f) < 0.02f) { in.jump = true; }
				if (stuck > 0.12f && (climb || jumpy)) { in.jump = true; }
				if (stuck > 0.5f) { in.move = Norm(d + YawRight(DirYaw(d)) * (std::fmod(time, 4.f) < 2.f ? 1.3f : -1.3f)); }
			}
			else if (walk.s.gait == Gait::Climb || walk.s.gait == Gait::Ledge) { in.move = -walk.s.wall; in.sprint = false; }
			else if (walk.s.gait == Gait::Air && climb && walk.s.vel.z < 100.f) { in.sprint = false; }
			if (walk.s.gait == Gait::Air && walk.s.vel.z < -900.f && W->Ground(p, 190.f) > -1e8f) { in.drop = true; }
			Tick();
		}
		return false;
	}
	bool Follow(const Vec3& goal, float seconds)
	{
		Nav nav{*W};
		std::vector<Vec3> path;
		if (!nav.Path(walk.s.pos, goal, path, 200.f, 200000)) { return false; }
		const float end = time + seconds;
		size_t i = 0;
		float held = 0.f, aside = 0.f, hand = 1.f;
		Vec3 was;
		while (time < end)
		{
			while (i < path.size() && Dist2D(path[i], walk.s.pos) < 130.f) { ++i; }
			if (i >= path.size()) { return true; }
			in.move = Norm(Flat(path[i] - walk.s.pos)); in.sprint = true; in.jumpHeld = false;
			// Something the path did not know of, a stone under water perhaps: a step to the side, then to the other.
			if (Dist2D(walk.s.pos, was) > 25.f) { was = walk.s.pos; held = 0.f; } else if ((held += 1.f / 60.f) > 0.5f) { held = 0.f; aside = 0.6f; hand = -hand; }
			if ((aside -= 1.f / 60.f) > 0.f) { in.move = YawDir(DirYaw(in.move) + 85.f * hand); }
			Tick();
		}
		return false;
	}
	void Print(const char* n) const { std::printf("%-22s %5.1f s, highest %.0f m, fall damage %.0f:", n, time, top / 100.f, damage); for (int i = 0; i < static_cast<int>(Gait::Count); ++i) { if (used[i]) { std::printf(" %s %.1f", GaitName(static_cast<Gait>(i)), used[i] / 60.f); } } std::printf("\n"); }
};
