// Ren runs the three opening routes, plus single moves, on the real map.
#include "runner.h"
#include <cstdlib>
#include <functional>
#include <cstring>
using namespace ab;
int main(int argc, char** argv)
{
	const bool log = argc > 1 && !std::strcmp(argv[1], "log");
	std::string err;
	if (!graph.Load(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), err)) { std::puts(err.c_str()); return 1; }
	World world;
	world.Build();
	world.BuildSolids();
	W = &world;
	const Vec3 docks = world.arenas[0].pos;

	// The opening roof is safe to stand on.
	{ Runner r(world.start, 90.f); for (int i = 0; i < 120; ++i) { r.Tick(); } CHECKM(r.walk.s.grounded && Dist(r.walk.s.pos, world.start) < 120.f, "start drifts %.0f cm", Dist(r.walk.s.pos, world.start)); }
	// Route 1: drop to the market street and run.
	{
		Runner r(world.start, 90.f); r.log = log;
		bool ok = r.Go(OnLand(7.f, -110.f), 8.f, 200.f);
		ok = ok && r.Follow(docks, 90.f);
		r.Print("market street");
		CHECKM(ok && r.time < 75.f && r.damage < 60.f, "market route: %d in %.0f s, damage %.0f", ok, r.time, r.damage);
	}
	// Route 2: along the canal, over the awnings.
	{
		Runner r(world.start, 90.f); r.log = log;
		bool ok = r.Go(OnLand(7.f, -110.f), 8.f, 200.f) && r.Follow(OnLand(60.3f, -66.f), 40.f);
		CHECKM(ok, "canal route could not reach the canal head");
		float onCloth = 0.f;
		for (int i = 0; i < 13 && ok; ++i)
		{
			const float y = -48.f + 13.5f * static_cast<float>(i);
			if ((y > 28.f && y < 40.f) || y > 134.f) { continue; }
			// Hop onto each awning by its counter, then leap to the next.
			const Vec3 top = OnLand(60.3f, y, 2.4f);
			ok = r.Go(top, 7.f, 170.f, true, true, true);
			if (r.walk.s.pos.z > top.z - 80.f) { onCloth += 1.f; }
		}
		ok = ok && r.Go(OnLand(60.3f, 138.f), 8.f, 250.f, true, true) && r.Follow(docks, 30.f);
		r.Print("canal awnings");
		std::printf("  awnings touched: %.0f\n", onCloth);
		CHECKM(ok && onCloth >= 6.f, "canal route: %d, %0.f awnings", ok, onCloth);
	}
	// Route 3: climb the bell tower by hand, leap down across the roofs.
	{
		Runner r(world.start, 90.f); r.log = log;
		const Vec3 belfry = world.routes[2].way[3];
		bool ok = r.Go(OnLand(7.f, -110.f), 8.f, 200.f) && r.Follow(OnLand(-58.f, -40.f), 60.f);
		CHECKM(ok, "tower route could not reach the tower foot");
		const float t0 = r.time;
		ok = ok && r.Go(belfry + Vec3(260.f, 0.f, 0.f), 150.f, 300.f, false, false, true, 110.f) && r.walk.s.pos.z > belfry.z - 200.f;
		std::printf("  tower climbed in %.0f s, grip slips %d\n", r.time - t0, r.steps[static_cast<int>(Step::Slip)]);
		CHECKM(ok, "tower climb ends at %.0f of %.0f m", r.walk.s.pos.z / 100, belfry.z / 100);
		CHECKM(r.steps[static_cast<int>(Step::Slip)] == 0, "base grip is too short for the tower");
		// Down again by the roofs: east along the houses to the flat hall, then the docks.
		const Vec3 hall = world.routes[2].way[4];
		if (ok)
		{
			r.damage = 0.f;
			ok = r.Go(hall, 60.f, 500.f, true, true, true);
			CHECKM(ok, "roof run stops at (%.0f, %.0f, %.0f)", r.walk.s.pos.x / 100, r.walk.s.pos.y / 100, r.walk.s.pos.z / 100);
			ok = ok && r.Go(OnLand(-24.f, 139.f), 40.f, 400.f, true, true, true) && r.Follow(docks, 40.f);
			CHECKM(ok, "roof run misses the docks at (%.0f, %.0f, %.0f)", r.walk.s.pos.x / 100, r.walk.s.pos.y / 100, r.walk.s.pos.z / 100);
			CHECKM(r.damage < 100.f, "the way down costs %.0f health", r.damage);
		}
		r.Print("bell tower");
	}
	// Skills change what the body can do. Each is tried on a small rig built from the same collision model.
	{
		World rig;
		rig.PutAt(Piece::GateWall, {0.f, 0.f, 200000.f});       // a 14 m wall in the sky, on a floor of its own
		rig.PutAt(Piece::ArenaDeck, {0.f, 0.f, 200000.f}, 0.f, {4.f, 4.f, 1.f});
		rig.PutAt(Piece::GateWall, {960.f, 0.f, 200000.f});
		rig.PutAt(Piece::BeamPole, {-2200.f, 0.f, 200330.f}, 0.f);
		rig.PutAt(Piece::Crate, {-3500.f, 0.f, 200000.f});
		rig.PutAt(Piece::Rope, {-3000.f, 2500.f, 200400.f});
		rig.BuildSolids();
		World* keep = W;
		W = &rig;
		const float floor = 200002.f;
		const auto Try = [&](const char* what, Vec3 at, float yaw, std::initializer_list<Ability> skills, const std::function<void(Runner&)>& run) { Runner r({at.x, at.y, floor}, yaw); for (const Ability a : skills) { r.Give(a); CHECKM(r.book.Has(a), "%s: skill not granted", what); } run(r); return r; };
		const auto RunUp = [](Runner& r, const Vec3& dir, float s) { for (int i = 0; i < static_cast<int>(s * 60.f); ++i) { r.in.move = dir; r.in.sprint = true; r.Tick(); } };
		const auto Ticks = [](Runner& r, int n) { for (int i = 0; i < n; ++i) { r.Tick(); } };

		// Jump height, buffer and edge grace.
		Runner j = Try("jump", {-5000.f, -3000.f, 0.f}, 0.f, {}, [&](Runner& r) { r.in.jump = r.in.jumpHeld = true; Ticks(r, 60); });
		CHECKM(j.top - floor > 105.f && j.top - floor < 140.f, "jump rises %.0f cm", j.top - floor);
		// Wall run with and without Sidewinder.
		const auto WallRun = [&](Runner& r) { RunUp(r, {0.f, 1.f, 0.f}, 0.8f); r.in.jump = r.in.jumpHeld = true; r.in.move = Norm({0.25f, 1.f, 0.f}); Ticks(r, 110); };
		Runner a1 = Try("wall run", {-352.f, -1400.f, 0.f}, 90.f, {}, WallRun), a2 = Try("wall run", {-352.f, -1400.f, 0.f}, 90.f, {Ability::Sidewinder}, WallRun);
		CHECKM(a1.used[static_cast<int>(Gait::WallRun)] == 0, "wall run without the skill");
		CHECKM(a2.used[static_cast<int>(Gait::WallRun)] > 50, "wall run lasts %d ticks", a2.used[static_cast<int>(Gait::WallRun)]);
		// One air dash per jump, back after landing. Flight needs Cloud Walk and lasts three seconds.
		const auto Dash = [&](Runner& r) { r.in.move = {-1.f, 0.f, 0.f}; r.in.jump = r.in.jumpHeld = true; Ticks(r, 14); r.in.dash = true; Ticks(r, 16); r.in.dash = true; r.in.aimYaw = 180.f; Ticks(r, 300); };
		Runner d1 = Try("dash", {-5200.f, -3500.f, 0.f}, 180.f, {}, Dash), d2 = Try("dash", {-900.f, -3500.f, 0.f}, 180.f, {Ability::ThreadStep}, Dash), d3 = Try("dash", {-900.f, -3500.f, 0.f}, 180.f, {Ability::CloudWalk}, Dash);
		CHECKM(d1.steps[static_cast<int>(Step::Dash)] == 0, "dash without the skill");
		CHECKM(d2.steps[static_cast<int>(Step::Dash)] == 1, "%d dashes in one jump", d2.steps[static_cast<int>(Step::Dash)]);
		CHECKM(d2.used[static_cast<int>(Gait::Cloud)] == 0 && std::abs(d3.used[static_cast<int>(Gait::Cloud)] - 180) < 4, "flight lasts %d ticks", d3.used[static_cast<int>(Gait::Cloud)]);
		// Swinging needs Beam Swing. Without it Ren hangs on.
		const auto Bar = [&](Runner& r) { RunUp(r, {1.f, 0.f, 0.f}, 0.5f); r.in.jump = r.in.jumpHeld = true; Ticks(r, 70); };
		Runner b1 = Try("bar", {-2760.f, 0.f, 0.f}, 0.f, {}, Bar), b2 = Try("bar", {-2760.f, 0.f, 0.f}, 0.f, {Ability::BeamSwing}, Bar);
		CHECKM(b1.used[static_cast<int>(Gait::Swing)] == 0 && b1.used[static_cast<int>(Gait::Ledge)] > 0, "bar without the skill: swing %d hang %d", b1.used[static_cast<int>(Gait::Swing)], b1.used[static_cast<int>(Gait::Ledge)]);
		CHECKM(b2.used[static_cast<int>(Gait::Swing)] > 10, "bar with the skill: swing %d", b2.used[static_cast<int>(Gait::Swing)]);
		// Vaulting a crate, and the higher vault from Spring Heel.
		const auto Vault = [&](Runner& r) { for (int i = 0; i < 90; ++i) { r.in.move = {1.f, 0.f, 0.f}; r.in.sprint = true; if (r.walk.s.gait == Gait::Vault) { r.in.jump = true; } r.Tick(); } };
		Runner v1 = Try("vault", {-4300.f, 0.f, 0.f}, 0.f, {}, Vault), v2 = Try("vault", {-4300.f, 0.f, 0.f}, 0.f, {Ability::SpringHeel}, Vault);
		CHECKM(v1.steps[static_cast<int>(Step::Vault)] == 1, "crate vaults: %d", v1.steps[static_cast<int>(Step::Vault)]);
		CHECKM(v2.top > v1.top + 40.f, "Spring Heel %.0f against %.0f", v2.top - floor, v1.top - floor);
		// Wall kicks climb the gap between two facing walls.
		Runner k = Try("kick", {480.f, 0.f, 0.f}, 0.f, {}, [&](Runner& r) { float way = 1.f; r.in.jump = true; for (int i = 0; i < 260; ++i) { r.in.move = {way, 0.f, 0.f}; r.in.sprint = true; r.in.jumpHeld = true; const float gap = way > 0.f ? 660.f - r.walk.s.pos.x : r.walk.s.pos.x - 300.f; if (r.walk.s.gait == Gait::Air && gap < 74.f) { r.in.jump = true; way = -way; } r.Tick(); } });
		CHECKM(k.steps[static_cast<int>(Step::WallKick)] >= 3 && k.top - floor > 260.f, "%d kicks reach %.0f cm", k.steps[static_cast<int>(Step::WallKick)], k.top - floor);
		// Corners: climb sideways all the way round the end of a wall.
		Runner c = Try("corner", {-345.f, 1450.f, 0.f}, 0.f, {}, [&](Runner& r) { r.in.move = {1.f, 0.f, 0.f}; r.in.jump = r.in.jumpHeld = true; Ticks(r, 40); for (int i = 0; i < 420; ++i) { const Vec3 n = r.walk.s.wall; r.in.move = Vec3(n.y, -n.x, 0.f); r.walk.s.grip = 1.f; r.Tick(); if (r.walk.s.wall.x > 0.9f) { break; } } });
		CHECKM(c.walk.s.wall.x > 0.9f && c.walk.s.gait == Gait::Climb, "corner climb ends in %s with wall (%.1f, %.1f)", GaitName(c.walk.s.gait), c.walk.s.wall.x, c.walk.s.wall.y);
		// Grip runs out, and the grip stat stretches it.
		const auto Hang = [&](Runner& r) { r.in.move = {1.f, 0.f, 0.f}; r.in.jump = true; Ticks(r, 20); r.time = 0.f; r.in.move = {}; while (r.walk.s.gait == Gait::Climb && r.time < 60.f) { r.Tick(); } };
		Runner g1 = Try("grip", {-345.f, 0.f, 0.f}, 0.f, {}, Hang), g2 = Try("grip", {-345.f, 0.f, 0.f}, 0.f, {Ability::CloudWalk}, Hang);
		CHECKM(g1.time > 20.f && g1.time < 32.f && g2.time > g1.time * 1.05f, "still grip %.0f s, trained %.0f s", g1.time, g2.time);
		// Slides pass under a waist-high gap; standing does not fit.
		Runner s = Try("slide", {-5200.f, 3000.f, 0.f}, 0.f, {}, [&](Runner& r) { RunUp(r, {1.f, 0.f, 0.f}, 0.8f); r.in.drop = true; r.Tick(); });
		CHECKM(s.walk.s.gait == Gait::Slide && s.walk.s.height < 100.f, "slide gives %s", GaitName(s.walk.s.gait));
		// Falls hurt, rolls help, Safe Descent helps more.
		const auto Fall = [&](bool roll) { return [&, roll](Runner& r) { r.walk.s.pos.z += 1100.f; r.walk.s.grounded = false; for (int i = 0; i < 200 && !(r.walk.s.grounded && i > 10); ++i) { if (roll && r.walk.s.pos.z - floor < 160.f) { r.in.drop = true; } r.Tick(); } r.Tick(); }; };
		Runner f1 = Try("fall", {-5000.f, 1200.f, 0.f}, 0.f, {}, Fall(false)), f2 = Try("fall", {-5000.f, 1200.f, 0.f}, 0.f, {}, Fall(true)), f3 = Try("fall", {-5000.f, 1200.f, 0.f}, 0.f, {Ability::SafeDescent}, Fall(true));
		CHECKM(f1.damage > 5.f && f2.damage < f1.damage && f3.damage < f2.damage, "11 m fall: %.0f, rolled %.0f, Safe Descent %.0f", f1.damage, f2.damage, f3.damage);
		W = keep;
	}
	return Done("routes");
}
