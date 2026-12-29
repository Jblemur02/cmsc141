// The Orchard of Names, the Mirror Coast and Stillwater: the three ways to cross them, and every hidden place reached on foot, by hand or by a leap.
#include "runner.h"
using namespace ab;

namespace
{
bool talk = false;
const char* only = "";
const char* what = "";

const Route* RouteOf(const char* id) { for (const Route& r : W->routes) { if (r.id == id) { return &r; } } return nullptr; }

void Roots()
{
	const Route* r = RouteOf("trial-roots");
	CHECKM(r && r->way.size() == 7, "%s", "the way of roots has seven marks");
	if (!r) { return; }
	Runner n(r->way[0] + Vec3(0.f, 0.f, 20.f), 104.f); n.log = talk;
	bool ok = true;
	for (size_t i = 1; i + 1 < r->way.size() && ok; ++i) { ok = n.Go(r->way[i], 20.f, 160.f, true, true); if (talk) { std::printf("mark %zu %d at %.1f %.1f %.1f\n", i, ok, n.walk.s.pos.x / 100, n.walk.s.pos.y / 100, n.walk.s.pos.z / 100); } }
	CHECKM(ok, "the roots end at (%.0f, %.0f, %.0f)", n.walk.s.pos.x / 100, n.walk.s.pos.y / 100, n.walk.s.pos.z / 100);
	const float up = r->way[1].z - r->way[0].z;
	CHECKM(up > 700.f && n.steps[static_cast<int>(Step::Jump)] >= 1, "a leap over the cut, %d jumps, %.0f cm up", n.steps[static_cast<int>(Step::Jump)], up);
	const float t0 = n.time;
	ok = ok && n.Go(r->way.back(), 90.f, 260.f, false, false, true, 140.f);
	CHECKM(ok, "the tree is climbed to (%.0f, %.0f, %.0f) of %.0f", n.walk.s.pos.x / 100, n.walk.s.pos.y / 100, n.walk.s.pos.z / 100, r->way.back().z / 100);
	CHECKM(n.steps[static_cast<int>(Step::Slip)] == 0, "a new climber gets up without a skill: %d slips", n.steps[static_cast<int>(Step::Slip)]);
	if (talk) { std::printf("tree in %.0f s\n", n.time - t0); }
	n.Print("way of roots");
}

void Cliffs()
{
	const Route* r = RouteOf("trial-cliffs");
	CHECKM(r && r->way.size() > 10, "%s", "the cliff path has its marks");
	if (!r) { return; }
	// Every gallery is a point on the way, then the flags beyond the last one.
	std::vector<Vec3> line = {r->way[0]};
	for (const Placement& p : W->items) { if (p.piece == Piece::CliffWalk) { line.push_back(p.pos); } }
	const size_t decks = line.size();
	for (const Placement& p : W->items) { if (p.piece == Piece::Quay && p.region == Region::MirrorCoast && Dist2D(p.pos, line.back()) < 1100.f) { line.push_back(p.pos - YawDir(p.yaw) * (50.f * p.scale.x)); } }
	const size_t stones = line.size() - decks;
	size_t flags = 0;
	for (size_t i = 1; i < r->way.size(); ++i) { bool hung = false; for (const Vec3& q : line) { hung = hung || Dist(q, r->way[i]) < 60.f; } if (!hung) { line.push_back(r->way[i]); } else { ++flags; } }
	CHECKM(flags >= 6 && stones > 15, "%zu flags on the way, %zu stones", flags, stones);
	// The same body on the same path, with the water out and with the water in.
	float took[2] = {0.f, 0.f}, swum[2] = {0.f, 0.f};
	for (const int high : {0, 1})
	{
		Runner n(line[0] + Vec3(0.f, 0.f, 20.f), DirYaw(line[1] - line[0])); n.log = talk; n.tide = high ? kTideRise : 0.f;
		bool ok = true;
		for (size_t i = 1; i < line.size() && ok; ++i)
		{
			if (high && i >= decks && i < decks + stones)
			{
				// The stones are a trap for a swimmer. She keeps to the open water beside them.
				const Vec3 aside = YawDir(DirYaw(line[decks + stones - 1] - line[decks]) + 90.f) * 1100.f;
				if (i % 8 == decks % 8) { ok = n.Go(line[i] + aside, 30.f, 200.f, true, false, false, 400.f); }
				continue;
			}
			// Before a drop nobody runs.
			const bool calm = line[i].z < n.walk.s.pos.z - 250.f;
			// Beyond the sand the ground is open, and she looks for the way up to the door. Inside, the old stair winds up along the wall, with two steps gone.
			if (i + 1 == line.size())
			{
				const Placement* ruin = nullptr;
				for (const Placement& p : W->items) { if (p.piece == Piece::LighthouseRuin && Dist2D(p.pos, line[i]) < 900.f) { ruin = &p; } }
				for (int k = 0; ruin && ok && k < 21; ++k) { if (k == 13 || k == 14) { continue; } const float z = 66.f + 42.f * static_cast<float>(k), a = ruin->yaw + 70.f + 13.f * static_cast<float>(k); ok = n.Go(ruin->pos + YawDir(a) * (Lerp(520.f, 400.f, z / 2200.f) - 150.f) + Vec3(0.f, 0.f, z), 12.f, 45.f, false, k == 12 || k == 15, true, 60.f); if (talk && !ok) { std::printf("step %d\n", k); } }
			}
			ok = ok && i + 2 == line.size() ? n.Follow(line[i], 90.f) : ok && n.Go(line[i], 40.f, i + 1 < line.size() ? 170.f : 130.f, !calm, !calm, true);
			if (talk) { std::printf("mark %zu %d at %.1f %.1f %.1f of %.1f %.1f %.1f, %.0f s\n", i, ok, n.walk.s.pos.x / 100, n.walk.s.pos.y / 100, n.walk.s.pos.z / 100, line[i].x / 100, line[i].y / 100, line[i].z / 100, n.time); }
		}
		CHECKM(ok, "the cliff path with the water %s ends at (%.0f, %.0f, %.0f)", high ? "in" : "out", n.walk.s.pos.x / 100, n.walk.s.pos.y / 100, n.walk.s.pos.z / 100);
		CHECKM(n.damage < 60.f, "the drops cost %.0f health", n.damage);
		took[high] = n.time; swum[high] = static_cast<float>(n.used[static_cast<int>(Gait::Swim)]) / 60.f;
		n.Print(high ? "cliff path, high" : "cliff path, low");
	}
	CHECKM(swum[0] < 0.1f && swum[1] > 3.f && took[1] > took[0] + 3.f, "low water %.0f s with %.1f swimming, high water %.0f s with %.1f", took[0], swum[0], took[1], swum[1]);
}
/** Over the archives: up the outside of a tower, four roofs, the lintel of the street gate, a bar over a gap too wide to jump, and up the last tower. */
void Roofs()
{
	const Route* r = RouteOf("trial-roofs");
	CHECKM(r && r->way.size() == 11, "%s", "the archive roofs have eleven marks");
	if (!r) { return; }
	// Once as she comes, once with the skill that turns a bar into a swing.
	for (const bool skilled : {false, true})
	{
		Runner n(r->way[0] + Vec3(0.f, 0.f, 20.f), DirYaw(r->way[1] - r->way[0])); n.log = talk;
		n.deep = 1000.f; if (skilled) { n.Give(Ability::BeamSwing); }
		bool ok = true;
		for (size_t i = 1; i < r->way.size() && ok; ++i)
		{
			const bool climb = i == 1 || i + 1 == r->way.size();
			if (!climb) { const bool beam = i == 5 || i == 6; ok = n.Go(r->way[i], 30.f, beam ? 90.f : 200.f, !beam, true, i != 6, beam ? 34.f : 260.f); }
			else
			{
				// A tower has a gallery at every floor, open on one side only. She walks round to the opening below, and up she goes.
				const Placement* tower = nullptr;
				for (const Placement& p : W->items) { if (p.piece == Piece::ArchiveTower && Dist2D(p.pos, r->way[i]) < 700.f) { tower = &p; } }
				for (int f = i == 1 ? 0 : 1; tower && ok && f < (i == 1 ? 2 : 4); ++f)
				{
					const float top = 555.f + 500.f * static_cast<float>(f), side = f < 3 ? 90.f * static_cast<float>(f + 1) : 270.f;
					if (f > 0 && i == 1) { ok = n.Go(tower->pos + YawDir(tower->yaw + side) * 440.f + Vec3(0.f, 0.f, top - 500.f), 12.f, 60.f, false, false, false, 200.f); }
					if (f > 1) { ok = n.Go(tower->pos + YawDir(tower->yaw + side) * 370.f + Vec3(0.f, 0.f, top - 500.f), 12.f, 60.f, false, false, false, 200.f); }
					ok = ok && n.Go({tower->pos.x, tower->pos.y, tower->pos.z + top}, 40.f, 640.f, f == 1 && i > 1, f == 1 && i > 1, true, 90.f);
					if (talk) { std::printf("floor %d %d at %.1f %.1f %.1f\n", f, ok, n.walk.s.pos.x / 100, n.walk.s.pos.y / 100, n.walk.s.pos.z / 100); }
				}
				ok = ok && tower && n.Go(r->way[i], 12.f, 130.f, false, false, false, 120.f);
			}
			if (talk) { std::printf("mark %zu %d at %.1f %.1f %.1f of %.1f %.1f %.1f, %.0f s\n", i, ok, n.walk.s.pos.x / 100, n.walk.s.pos.y / 100, n.walk.s.pos.z / 100, r->way[i].x / 100, r->way[i].y / 100, r->way[i].z / 100, n.time); }
		}
		CHECKM(ok, "the roofs%s end at (%.0f, %.0f, %.0f)", skilled ? " with a swing" : "", n.walk.s.pos.x / 100, n.walk.s.pos.y / 100, n.walk.s.pos.z / 100);
		CHECKM((n.used[static_cast<int>(Gait::Swing)] > 0) == skilled, "swinging for %d ticks", n.used[static_cast<int>(Gait::Swing)]);
		CHECKM(n.steps[static_cast<int>(Step::Slip)] == 0 && n.damage < 40.f, "%d slips, %.0f health lost", n.steps[static_cast<int>(Step::Slip)], n.damage);
		n.Print(skilled ? "archive roofs, swing" : "archive roofs");
	}
}
/** From somewhere on the ground beside it, with nothing but hands, feet and a jump. */
bool Reach(const Vec3& goal, std::string& how)
{
	// Every road can be walked from every other, which test_far proves. So the way begins at the nearest one.
	const auto Road = [](const Vec3& p) { Vec3 at; float best = 1e12f; for (const std::vector<Vec3>& r : W->roads) { for (size_t i = 0; i + 1 < r.size(); ++i) { Vec3 a, b; const float d = SegSeg(Flat(p), Flat(p), Flat(r[i]), Flat(r[i + 1]), a, b); if (d < best) { best = d; at = b; } } } return OnLand(at.x / 100.f, at.y / 100.f); };
	const auto Near = [&goal](const Vec3& p) { return Dist2D(p, goal) < 170.f && std::fabs(p.z - goal.z) < 90.f; };
	Nav nav{*W};
	std::vector<Vec3> way;
	if (nav.Path(Road(goal), goal, way, 150.f, 90000) && !way.empty() && Near(way.back())) { how = "on foot"; return true; }
	for (const float r : {500.f, 900.f, 1400.f, 2000.f, 6000.f, 9000.f, 14000.f})
	{
		for (int i = 0; i < 12; ++i)
		{
			Vec3 p = goal + YawDir(30.f * static_cast<float>(i)) * r;
			p.z = W->Ground({p.x, p.y, World::Height(p.x, p.y) + 120.f}, 400.f);
			if (p.z < -1e8f || p.z > goal.z + 200.f || p.z < World::WaterAt(p.x, p.y) - 60.f || (r > 5000.f && p.z > goal.z + 400.f) || !W->Free(p + Vec3(0.f, 0.f, 24.f), 34.f, 140.f)) { continue; }
			Runner n(p + Vec3(0.f, 0.f, 10.f), DirYaw(goal - p));
			if (!n.Go(goal, r > 5000.f ? 120.f : 60.f, 170.f, r > 1000.f, true, true, 90.f) || !Near(n.walk.s.pos)) { continue; }
			// And the place she set out from can be walked to.
			Nav there{*W};
			std::vector<Vec3> road;
			if (there.Path(Road(p), p, road, 150.f, 90000)) { how = "by hand from " + std::to_string(static_cast<int>(r)) + " cm, yaw " + std::to_string(30 * i) + ", " + std::to_string(static_cast<int>(n.time)) + " s"; return true; }
		}
	}
	return false;
}
void Hidden()
{
	const Region mine[] = {Region::OrchardOfNames, Region::MirrorCoast, Region::StillwaterReach};
	const size_t want[] = {10, 7, 6};
	for (int k = 0; k < 3; ++k)
	{
		if (*what && std::strcmp(what, GetRegion(mine[k]).name)) { continue; }
		size_t n = 0;
		for (const Thing& t : W->things)
		{
			if (t.kind != ThingKind::HiddenShrine || t.region != mine[k]) { continue; }
			++n;
			std::string how;
			// The bough and the like are reached from the regional way, whose top the routes above have climbed.
			const Vec3* top = nullptr;
			for (const Route& r : W->routes) { if (Dist2D(r.way.back(), t.pos) < 3000.f && std::fabs(r.way.back().z - t.pos.z) < 900.f) { top = &r.way.back(); } }
			bool ok = false;
			if (top) { Nav nav{*W}; nav.cell = 40.f; std::vector<Vec3> way; ok = nav.Path(*top, t.pos, way, 120.f, 200000) && std::fabs(way.back().z - t.pos.z) < 90.f; how = "from the end of the way"; }
			ok = ok || Reach(t.pos, how);
			CHECKM(ok, "%s at (%.0f, %.0f, %.0f): %s", t.id.c_str(), t.pos.x / 100, t.pos.y / 100, t.pos.z / 100, t.text.c_str());
			if (talk && ok) { std::printf("%-18s %s\n", t.id.c_str(), how.c_str()); }
		}
		CHECKM(n == want[k], "%s has %zu hidden shrines", GetRegion(mine[k]).name, n);
	}
}
} // namespace

int main(int argc, char** argv)
{
	talk = argc > 1; only = argc > 2 ? argv[2] : ""; what = argc > 3 ? argv[3] : "";
	std::string err;
	if (!graph.Load(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills.json"), err)) { std::puts(err.c_str()); return 1; }
	World world; world.Build(); world.BuildSolids(); W = &world;
	const auto On = [](const char* n) { return !*only || !std::strcmp(only, n); };
	if (On("roots")) { Roots(); }
	if (On("cliffs")) { Cliffs(); }
	if (On("roofs")) { Roofs(); }
	if (On("hidden")) { Hidden(); }
	return Done("farlands");
}
