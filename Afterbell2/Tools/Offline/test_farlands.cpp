// The Orchard of Names, the Mirror Coast and Stillwater: the three ways to cross them, and every hidden place reached on foot, by hand or by a leap.
#include "runner.h"
using namespace ab;

namespace
{
bool talk = false;
const char* only = "";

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

/** From somewhere on the ground beside it, with nothing but hands, feet and a jump. */
bool Reach(const Vec3& goal, const Vec3& from, std::string& how)
{
	const auto Near = [&goal](const Vec3& p) { return Dist2D(p, goal) < 170.f && std::fabs(p.z - goal.z) < 90.f; };
	Nav nav{*W};
	std::vector<Vec3> way;
	if (nav.Path(from, goal, way, 150.f, 400000) && !way.empty() && Near(way.back())) { how = "on foot"; return true; }
	for (const float r : {500.f, 900.f, 1400.f, 2000.f})
	{
		for (int i = 0; i < 12; ++i)
		{
			Vec3 p = goal + YawDir(30.f * static_cast<float>(i)) * r;
			p.z = W->Ground({p.x, p.y, World::Height(p.x, p.y) + 120.f}, 400.f);
			if (p.z < -1e8f || p.z > goal.z + 200.f || !W->Free(p + Vec3(0.f, 0.f, 24.f), 34.f, 140.f)) { continue; }
			Nav there{*W};
			std::vector<Vec3> road;
			if (!there.Path(from, p, road, 150.f, 400000)) { continue; }
			Runner n(p + Vec3(0.f, 0.f, 10.f), DirYaw(goal - p));
			if (n.Go(goal, 60.f, 170.f, r > 1000.f, true, true, 90.f) && Near(n.walk.s.pos)) { how = "by hand from " + std::to_string(static_cast<int>(r)) + " cm, yaw " + std::to_string(30 * i) + ", " + std::to_string(static_cast<int>(n.time)) + " s"; return true; }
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
		Vec3 home; size_t n = 0;
		for (const Thing& t : W->things) { if (t.kind == ThingKind::Shrine && t.region == mine[k]) { home = t.pos; } }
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
			ok = ok || Reach(t.pos, home, how);
			CHECKM(ok, "%s at (%.0f, %.0f, %.0f): %s", t.id.c_str(), t.pos.x / 100, t.pos.y / 100, t.pos.z / 100, t.text.c_str());
			if (talk && ok) { std::printf("%-18s %s\n", t.id.c_str(), how.c_str()); }
		}
		CHECKM(n == want[k], "%s has %zu hidden shrines", GetRegion(mine[k]).name, n);
	}
}
} // namespace

int main(int argc, char** argv)
{
	talk = argc > 1; only = argc > 2 ? argv[2] : "";
	std::string err;
	if (!graph.Load(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills.json"), err)) { std::puts(err.c_str()); return 1; }
	World world; world.Build(); world.BuildSolids(); W = &world;
	const auto On = [](const char* n) { return !*only || !std::strcmp(only, n); };
	if (On("roots")) { Roots(); }
	if (On("hidden")) { Hidden(); }
	return Done("farlands");
}
