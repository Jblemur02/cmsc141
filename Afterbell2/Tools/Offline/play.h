// The whole game on an open road, played with the player's keys.
#pragma once
#include "ab/Cast.h"
#include "ab/Fx.h"
#include "bout.h"
#include "rig.h"

namespace bout
{
struct Play : Rig
{
	Prefs prefs; Controls controls; Hands hands; Cast cast; Effects fx;
	/** On an open, level stretch of road, looking along it. */
	Play()
	{
		g.NewGame(); g.SkipIntro();
		for (const Ability a : {Ability::ThreadStep}) { for (const int i : g.book.CheapestRoute(g.graph.NodeOf(a), 12).order) { g.book.Buy(i, 12, 1); } }
		for (const std::vector<Vec3>& line : world.roads)
		{
			for (size_t i = 0; i + 1 < line.size(); ++i)
			{
				const Vec3 way = Norm(Flat(line[i + 1] - line[i])); const Vec3 a = OnLand(line[i].x / kM, line[i].y / kM); bool open = true;
				for (int k = -8; k < 24 && open; ++k)
				{
					const Vec3 q = a + way * (100.f * static_cast<float>(k)); const float z = world.Ground(q + Vec3(0.f, 0.f, 110.f), 220.f);
					open = z > -1e8f && std::fabs(z - a.z) < 45.f && world.Free({q.x, q.y, z + 30.f}, 70.f, 150.f);
				}
				if (!open) { continue; }
				Teleport(a, DirYaw(way)); g.duel.ClearFoes(); for (int k = 0; k < 20; ++k) { Tick(); }
				if (!g.duel.foes.empty()) { continue; }
				g.lens.yaw = DirYaw(way); return;
			}
		}
		CHECKM(false, "no open road");
	}
	int Quads() { fx.Build(g.lens.eye, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, g); size_t n = 0; for (const auto& q : fx.quads) { n += q.size(); } return static_cast<int>(n / 4); }
	/** One frame with these keys down, through the player's own settings. */
	void Keys(std::initializer_list<Bind> down, float ahead = 1.f)
	{
		bool was[static_cast<int>(Bind::Count)] = {};
		for (int i = 0; i < static_cast<int>(Bind::Count); ++i) { was[i] = hands.down[i]; hands.down[i] = hands.hit[i] = false; }
		for (const Bind k : down) { const int i = static_cast<int>(k); hands.down[i] = true; hands.hit[i] = !was[i]; }
		hands.moveY = ahead;
		if (g.TimeScale() <= 0.f) { return; }
		const Pad p = controls.Read(1.f / 60.f, hands, g, prefs);
		Tick(p);
	}
	int Foe1(float ahead, float aside) { const int id = d.AddFoe(Foe::Watchman, g.stride.pos + YawDir(g.lens.yaw) * ahead + YawRight(g.lens.yaw) * aside, g.lens.yaw + 180.f, 1); Fighter& f = *d.Find(id); f.aware = true; f.cool = 99.f; return id; }
};
} // namespace bout
