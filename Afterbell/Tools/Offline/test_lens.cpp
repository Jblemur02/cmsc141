// The chase camera and lock-on, on a flat arena with a few walls.
#include "check.h"
#include "sim.h"
#include "ab/Lens.h"
#include "ab/World.h"
using namespace ab;

/** FlatWorld blocks by cylinder. The camera also needs the sphere sweep. */
struct Room : FlatWorld
{
	float Reach(const Vec3& a, const Vec3& b, float r) const override
	{
		float best = 1.f;
		const float len = Dist(a, b);
		for (int i = 1; i <= 64; ++i)
		{
			const float t = static_cast<float>(i) / 64.f;
			const Vec3 p = Mix(a, b, t);
			for (const auto& w : walls) { if (Dist2D(p, w.first) < w.second + r) { best = std::min(best, t - 1.f / 64.f); } }
			if (p.z < r) { best = std::min(best, t - 1.f / 64.f); }
		}
		return len > 0.f ? std::max(0.f, best) : 1.f;
	}
};

int main()
{
	ViewOptions opt;
	const float dt = 1.f / 60.f;
	{ // Numbers from the brief.
		Room w; Lens c; c.Snap({}, 0.f);
		LensInput in;
		for (int i = 0; i < 240; ++i) { c.Tick(dt, in, w, opt); }
		CHECKM(std::fabs(c.distance - 420.f) < 2.f && std::fabs(c.pivot.z - 150.f) < 1.f && std::fabs(c.fov - 62.f) < 0.1f, "%.0f %.0f %.1f", c.distance, c.pivot.z, c.fov);
		CHECKM(std::fabs(Lens::Horizontal(62.f, 16.f / 9.f) - 93.8f) < 0.5f, "horizontal %.2f", Lens::Horizontal(62.f, 16.f / 9.f));
		CHECK(std::fabs(Lens::Horizontal(62.f, 1.f) - 62.f) < 0.01f);
		in.vel = {900.f, 0.f, 0.f}; in.sprinting = true;
		for (int i = 0; i < 240; ++i) { c.Tick(dt, in, w, opt); }
		CHECKM(std::fabs(c.fov - 68.f) < 0.3f, "fast fov %.1f", c.fov);
	}
	{ // Nothing recentres the view, on the ground or in the middle of a jump.
		Room w; Lens c; c.Snap({}, 35.f);
		LensInput in; in.vel = {-500.f, 700.f, 300.f}; in.gait = Gait::Air; in.grounded = false;
		for (int i = 0; i < 300; ++i) { in.feet += in.vel * dt; in.feet.z = 100.f; c.Tick(dt, in, w, opt); }
		CHECK(std::fabs(c.yaw - 35.f) < 0.01f);
		const Vec3 lead = Flat(c.pivot - in.feet);
		CHECKM(Dot(lead, Norm(Flat(in.vel))) > 80.f, "looks ahead %.0f cm", Dot(lead, Norm(Flat(in.vel))));
	}
	{ // A wall behind pulls the camera in quickly and lets it out slowly. It never ends up inside.
		Room w; Lens c; c.Snap({}, 0.f);
		LensInput in;
		for (int i = 0; i < 60; ++i) { c.Tick(dt, in, w, opt); }
		w.walls.push_back({{-260.f, 0.f, 0.f}, 60.f});
		int inFrames = 0, outFrames = 0;
		while (c.distance > 190.f && inFrames < 200) { c.Tick(dt, in, w, opt); ++inFrames; CHECK(w.Free(c.eye, 5.f, 10.f)); }
		w.walls.clear();
		while (c.distance < 400.f && outFrames < 600) { c.Tick(dt, in, w, opt); ++outFrames; }
		CHECKM(inFrames < 8 && outFrames > 30 && outFrames < 200, "in %d out %d frames", inFrames, outFrames);
	}
	{ // Frame rate does not change where the camera settles.
		float d[2]; int k = 0;
		for (const float step : {1.f / 30.f, 1.f / 144.f}) { Room w; Lens c; c.Snap({}, 0.f); LensInput in; in.vel = {800.f, 0.f, 0.f}; in.sprinting = true; for (float t = 0.f; t < 0.5f; t += step) { in.feet += in.vel * step; c.Tick(step, in, w, opt); } d[k++] = c.fov; }
		CHECKM(std::fabs(d[0] - d[1]) < 0.35f, "%.2f against %.2f", d[0], d[1]);
	}
	{ // Shake is scaled by the host and always dies away.
		Room w; Lens c; c.Snap({}, 0.f); c.Shake(0.8f); LensInput in; float top = 0.f;
		for (int i = 0; i < 60; ++i) { c.Tick(dt, in, w, opt); top = std::max(top, std::fabs(c.ShakeYaw())); }
		CHECK(top > 0.1f && c.ShakeYaw() == 0.f);
	}
	{ // Lock-on: near the middle first, cycling both ways, and the foe stays framed.
		Room w; Lens c; c.Snap({}, 0.f);
		Duel d; d.Reset(1); SkillGraph g; SkillBook b; b.Bind(&g); d.Bind(&b, &w);
		const int left = d.AddFoe(Foe::Watchman, {700.f, -400.f, 0.f}, 180.f, 1), mid = d.AddFoe(Foe::Watchman, {1100.f, 60.f, 0.f}, 180.f, 1), right = d.AddFoe(Foe::Watchman, {700.f, 420.f, 0.f}, 180.f, 1);
		for (Fighter& f : d.foes) { f.aware = true; }
		LockOn l;
		l.Toggle(d, c, w); CHECKM(l.id == mid, "%d", l.id);
		l.Cycle(d, c, w, 1); CHECK(l.id == right);
		l.Cycle(d, c, w, 1); CHECK(l.id == left);
		l.Cycle(d, c, w, -1); CHECK(l.id == right);
		LensInput in; in.target = d.Find(right);
		for (int i = 0; i < 180; ++i) { c.Tick(dt, in, w, opt); l.Tick(dt, d, c, w, {}); }
		CHECKM(std::fabs(Wrap180(DirYaw(d.Find(right)->pos - c.eye) - c.yaw)) < 6.f, "foe sits %.1f degrees off", Wrap180(DirYaw(d.Find(right)->pos - c.eye) - c.yaw));
		// Short cover is forgiven, a long one is not.
		w.walls.push_back({Mix({}, d.Find(right)->pos, 0.6f), 130.f});
		for (int i = 0; i < 60; ++i) { l.Tick(dt, d, c, w, {}); } CHECK(l.id == right);
		const std::vector<std::pair<Vec3, float>> kept = w.walls; w.walls.clear(); l.Tick(dt, d, c, w, {}); w.walls = kept;
		for (int i = 0; i < 100; ++i) { l.Tick(dt, d, c, w, {}); } CHECK(l.id == right);
		for (int i = 0; i < 80; ++i) { l.Tick(dt, d, c, w, {}); } CHECK(l.id == -1);
		w.walls.clear(); l.Toggle(d, c, w); CHECK(l.id >= 0); l.Toggle(d, c, w); CHECK(l.id == -1);
		l.id = mid; l.Tick(dt, d, c, w, {-9000.f, 0.f, 0.f}); CHECK(l.id == -1);
	}
	{ // Giants push the camera back.
		Room w; Lens c; c.Snap({}, 0.f); Duel d; d.Reset(1); SkillGraph g; SkillBook b; b.Bind(&g); d.Bind(&b, &w);
		const int id = d.AddFoe(Foe::Watchman, {700.f, 0.f, 0.f}, 180.f, 1); LensInput in; in.target = d.Find(id);
		for (int i = 0; i < 200; ++i) { c.Tick(dt, in, w, opt); }
		const float small = c.distance; d.Find(id)->giant = true; d.Find(id)->height = 620.f; d.Find(id)->radius = 160.f;
		for (int i = 0; i < 300; ++i) { c.Tick(dt, in, w, opt); }
		CHECKM(c.distance > small + 120.f, "%.0f to %.0f", small, c.distance);
	}
	{ // In the real city: sweep the hero along the roofs and roads and never see through a wall.
		World w; w.Build(); w.BuildSolids(); Lens c; int bad = 0, n = 0; float close = 0.f;
		for (const auto& road : w.roads) { c.Snap(OnLand(road[0].x / kM, road[0].y / kM, 0.1f), 0.f); for (size_t i = 0; i < road.size(); i += 2) { LensInput in; in.feet = OnLand(road[i].x / kM, road[i].y / kM, 0.1f); in.turn = 3.f; for (int k = 0; k < 6; ++k) { c.Tick(dt, in, w, opt); } ++n; bad += !w.Free(c.eye, 4.f, 8.f) || w.Reach(in.feet + Vec3(0.f, 0.f, 120.f), c.eye, 4.f) < 0.98f; close += c.distance < 150.f ? 1.f : 0.f; } }
		CHECKM(bad == 0, "%d of %d views blocked", bad, n);
		std::printf("  %d views on the roads, %.0f%% closer than 1.5 m\n", n, 100.f * close / static_cast<float>(std::max(n, 1)));
	}
	return Done("lens");
}
