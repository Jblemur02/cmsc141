// The Orchard of Names, the Mirror Coast and Stillwater: the three ways to cross them, the tide, the trials, and every hidden place reached on foot, by hand or by a leap.
// Usage: test_farlands [talk [roots|cliffs|roofs|hidden|tide|trials|places|ferry|folk [part of a region's name]]]
#include "runner.h"
#include "rig.h"
#include <set>
#include "ab/Cast.h"
using namespace ab;

namespace
{
bool talk = false;
const char* only = "";
const char* what = "";

const Route* RouteOf(const char* id) { for (const Route& r : W->routes) { if (std::string(r.id) == id) { return &r; } } return nullptr; }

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
	// The wreckers have a gallery of their own under the lighthouse, further south. It is no part of this way.
	for (const Placement& p : W->items) { if (p.piece == Piece::CliffWalk && p.pos.y > 512000.f) { line.push_back(p.pos); } }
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
	CHECKM(r && r->way.size() == 10, "%s", "the archive roofs have ten marks");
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
			if (!climb) { const bool beam = i == 4 || i == 5; ok = n.Go(r->way[i], 30.f, beam ? 90.f : 200.f, !beam, true, i != 5, beam ? 34.f : 260.f); }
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
		if (!std::strstr(GetRegion(mine[k]).name, what)) { continue; }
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
/** The sea on the pans keeps its hours in the game itself: it rises, a swimmer floats, it says so, and it turns back for a duel. */
void Tides(Rig& r)
{
	Game& g = r.g;
	const Arena* ring = nullptr;
	for (const Arena& a : r.world.arenas) { if (a.boss == Boss::ReefKnight) { ring = &a; } }
	CHECK(ring != nullptr); if (!ring) { return; }
	// A pan outside the ring, bare at low water.
	Vec3 pan;
	for (int i = 0; i < 72 && Len2D(pan) < 1.f; ++i)
	{
		const Vec3 q = ring->pos + YawDir(5.f * static_cast<float>(i)) * (ring->radius + 1600.f); const Vec3 at = OnLand(q.x / kM, q.y / kM);
		if (World::TideShare(at.x, at.y) > 0.99f && World::WaterAt(at.x, at.y) > at.z - 40.f && World::WaterAt(at.x, at.y) < at.z + 30.f && r.world.Ground(at + Vec3(0.f, 0.f, 200.f), 400.f) < at.z + 20.f) { pan = at; }
	}
	CHECKM(Len2D(pan) > 1.f, "%s", "a pan beside the ring");
	r.Teleport(pan); r.Run(0.5f);
	const float low = g.WaterLevel(pan);
	CHECKM(!g.tideHigh && low - pan.z < 40.f && g.stride.gait != Gait::Swim, "low water stands %.0f cm deep", low - pan.z);
	const size_t from = r.said.size();
	for (int i = 0; i < 60 * 130 && !g.tideHigh; ++i) { r.Tick(); }
	r.Run(1.f);
	const float high = g.WaterLevel(pan);
	CHECKM(g.tideHigh && std::fabs(high - low - kTideRise) < 1.f, "the sea rose by %.0f cm", high - low);
	CHECKM(g.stride.gait == Gait::Swim, "gait %d in %.0f cm of water", static_cast<int>(g.stride.gait), high - g.stride.pos.z);
	int told = 0; for (size_t i = from; i < r.said.size(); ++i) { told += r.said[i].a == "The tide is in" ? 1 : 0; }
	CHECKM(told == 1, "told of the tide %d times", told);
	// The lake of Stillwater and the streets of Saltglass do not move.
	CHECK(std::fabs(g.WaterLevel(OnLand(100.f, 5650.f)) - World::WaterAt(100.f * kM, 5650.f * kM)) < 0.1f);
	CHECK(World::WaterAt(1290.f * kM, 4870.f * kM) + kTideRise * World::TideShare(1290.f * kM, 4870.f * kM) < World::Height(1290.f * kM, 4870.f * kM));
	// The guardian of the Low-Water Ring is met on wet sand, whatever the hour.
	r.Teleport(ring->pos); r.Run(0.3f);
	if (!g.duel.boss.Active()) { g.duel.StartBoss(Boss::ReefKnight, ring->pos + Vec3(600.f, 0.f, 0.f), 180.f, ring->pos, ring->radius, false); }    // until his own fight is written, the duel is opened by hand
	r.Run(0.4f);
	CHECKM(g.duel.boss.Active() && !g.tideHigh, "fighting %d at %s water", g.duel.boss.Active(), g.tideHigh ? "high" : "low");
	const float left = g.tideLeft; for (int i = 0; i < 60 * 4 && g.duel.boss.Active(); ++i) { g.duel.hero.hp = 100.f; r.Tick(); }
	CHECKM(!g.tideHigh && g.tideLeft >= std::min(left, 20.f) - 5.f, "%.0f s of low water left", g.tideLeft);
}
/** The six stones that start a trial. Three of them measure the regional ways, and every flag can be claimed. */
void Trials(Rig& r)
{
	Game& g = r.g;
	for (const char* id : {"trial-roots", "trial-cliffs", "trial-roofs"})
	{
		const Thing* t = r.world.FindThing(id); const Route* way = RouteOf(id);
		CHECKM(t && way && t->text == "race" && Dist2D(t->pos, way->way[0]) < 1500.f, "%s stands at its start", id);
		if (!t || !way) { continue; }
		CHECKM(r.Touch(id, Verb::Trial) && g.trial.On(), "%s does not begin", id);
		CHECKM(g.trial.race && g.trial.course.size() == way->way.size() - 1 && Dist(g.trial.course.back(), way->way.back()) < 1.f, "%s has %zu flags", id, g.trial.course.size());
		const float limit = g.trial.limit;
		for (size_t i = 1; i < way->way.size(); ++i) { if (!g.trial.On()) { break; } CHECKM(g.trial.mark >= i - 1, "%s stops at flag %zu of %zu", id, g.trial.mark, i); r.Teleport(way->way[i] + Vec3(0.f, 0.f, 10.f)); r.Run(0.05f); }
		CHECKM(!g.trial.On() && g.prog.trials.count(id) == 1, "%s is won", id);
		if (talk) { std::printf("%-14s %2zu flags, %.0f s allowed\n", id, way->way.size() - 1, limit); }
	}
	for (const char* id : {"trial-orchard", "trial-mirror", "trial-stillwater"})
	{
		const Thing* t = r.world.FindThing(id);
		CHECKM(t != nullptr, "%s", id); if (!t) { continue; }
		CHECKM(r.Touch(id, Verb::Trial) && g.trial.On(), "%s does not begin", id);
		int waves = 0; size_t most = 0;
		for (int i = 0; i < 60 * 40 && g.trial.On(); ++i)
		{
			size_t alive = 0; for (const Fighter& f : g.duel.foes) { alive += f.Alive() && f.kind != Foe::Dummy ? 1u : 0u; }
			if (alive > 0) { most = std::max(most, alive); waves = std::max(waves, g.trial.wave); for (Fighter& f : g.duel.foes) { if (f.kind == Foe::Dummy) { continue; } CHECKM(Dist2D(f.pos, t->pos) < 1500.f, "%s sends a foe %.0f m away", id, Dist2D(f.pos, t->pos) / 100.f); f.hp = 0.f; } g.duel.ClearFoes(-1); }
			r.Tick();
		}
		CHECKM(waves == 3 && most == 3 && g.prog.trials.count(id) == 1, "%s: %d waves of %zu", id, waves, most);
	}
}
/** The boat at Stillwater waits for two fares, says how many are owed, and then lands below the Hanging Court. */
void Ferry(Rig& r)
{
	Game& g = r.g;
	const Region lake = Region::StillwaterReach;
	const Thing* t = r.world.FindThing("return-ferry"); const Thing* home = r.world.FindThing("shrine-court");
	CHECK(t && home); if (!t || !home) { return; }
	Nav nav{r.world}; std::vector<Vec3> way;
	CHECKM(nav.Path(NearestRoad(r.world, t->pos), t->pos, way, 200.f, 120000), "%s", "the berth can be walked to");
	for (int paid = 0; paid < 2; ++paid)
	{
		const size_t from = r.said.size();
		CHECKM(r.Touch("return-ferry", Verb::Use) && Dist2D(g.stride.pos, t->pos) < 400.f, "the boat leaves with %d fares", paid);
		bool told = false; for (size_t i = from; i < r.said.size(); ++i) { told = told || r.said[i].b.find(paid ? "One fare" : "Two fares") != std::string::npos; }
		CHECKM(told, "%d fares paid, and it does not say so", paid);
		g.prog.AwardBoss(GetRegion(lake).bosses[paid]);
	}
	CHECK(r.Touch("return-ferry", Verb::Use));
	r.Run(0.3f);
	CHECKM(Dist2D(g.stride.pos, home->pos) < 600.f && std::fabs(g.stride.pos.z - home->pos.z) < 200.f && World::RegionAt(g.stride.pos) == Region::HangingCourt, "landed at (%.0f, %.0f, %.0f)", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100);
	CHECK(r.saves > 0 && Dist2D(g.prog.safe, g.stride.pos) < 300.f);
}
/** Everything one can kneel at, climb, read or ring in the three lands, by the game's own rules, and all of it again after loading. */
void Places(Rig& r)
{
	Game& g = r.g;
	int prayed = 0, seen = 0, notes = 0;
	for (const char* id : {"shrine-orchard", "shrine-mirror", "shrine-stillwater"})
	{
		CHECKM(r.Touch(id, Verb::Rest) && g.atShrine == id && g.prog.shrines.count(id), "cannot rest at %s", id);
		g.atShrine.clear(); r.Run(0.3f); r.Clear(60.f);
	}
	for (const Thing& t : r.world.things)
	{
		if (t.region < Region::OrchardOfNames || t.camp >= 0) { continue; }
		if (t.kind != ThingKind::HiddenShrine && t.kind != ThingKind::Lookout && t.kind != ThingKind::Discovery && t.kind != ThingKind::RegionBell) { continue; }
		r.Clear(60.f);
		// One of them is dry only while the tide is out.
		for (int i = 0; i < 60 * 70 && g.tideHigh && World::TideShare(t.pos.x, t.pos.y) > 0.5f; ++i) { r.Tick(); }
		if (t.kind == ThingKind::HiddenShrine) { const int before = g.prog.Points(); CHECKM(r.Touch(t.id, Verb::Pray) && g.prog.hidden.count(t.id) && g.prog.Points() > before, "%s gives nothing", t.id.c_str()); ++prayed; CHECKM(!r.Touch(t.id, Verb::Pray), "%s gives twice", t.id.c_str()); }
		if (t.kind == ThingKind::Lookout) { CHECKM(r.Touch(t.id, Verb::Survey) && g.prog.lookouts.count(t.id) && g.MapSeen(t.pos + Vec3(20000.f, 0.f, 0.f)), "%s shows nothing", t.id.c_str()); ++seen; }
		// The first manifest is a page of the main line: it is not on the press before the archive has been searched.
		if (t.id == "note-manifest") { CHECKM(!r.Touch(t.id, Verb::Read) && !g.prog.notes.count(t.id), "%s lies there too early", t.id.c_str()); continue; }
		if (t.kind == ThingKind::Discovery) { CHECKM(r.Touch(t.id, Verb::Read), "%s cannot be read", t.id.c_str()); ++notes; }
		if (t.kind == ThingKind::RegionBell)
		{
			CHECKM(r.Touch(t.id, Verb::Asleep) && !g.prog.Rung(t.region), "%s rings too early", t.id.c_str());
			g.prog.AwardBoss(GetRegion(t.region).bosses[0]); r.Run(0.2f);
			CHECKM(r.Touch(t.id, Verb::Ring) && g.prog.Rung(t.region), "%s does not ring", t.id.c_str());
			// The bells of the shore are counted without the one at Stillwater, which waits for all the others.
			int others = 0; for (const Thing& b : r.world.things) { others += b.kind == ThingKind::RegionBell && FarShore(b.region) && b.region != Region::StillwaterReach ? 1 : 0; }
			const std::string said = std::to_string(g.prog.FarBells()) + " of " + std::to_string(others) + " bells answer on this shore.";
			CHECKM(r.Said(NoteKind::Title, said) > 0, "nobody says '%s' at %s", said.c_str(), t.id.c_str());
		}
	}
	std::printf("  %d shrines, %d lookouts, %d notes\n", prayed, seen, notes);
	CHECK(prayed == 23 && seen >= 6 && notes >= 9);
	std::string error; CHECKM(g.LoadGame(g.SaveText(), "", error), "%s", error.c_str());     // pays the finds these guardians owe, once
	const std::string text = g.SaveText();
	CHECKM(g.LoadGame(text, "", error) && g.SaveText() == text, "%s", error.c_str()); r.Run(0.3f);
	CHECK(static_cast<int>(g.prog.hidden.size()) == prayed && static_cast<int>(g.prog.lookouts.size()) == seen && g.prog.FarBells() == 2 && g.prog.Rung(Region::StillwaterReach));
	CHECKM(g.prog.safe.y > kFarShore && World::RegionAt(g.stride.pos) >= Region::OrchardOfNames, "loaded at (%.0f, %.0f)", g.stride.pos.x / 100, g.stride.pos.y / 100);
	// From the last bell on the lake back to the first shrine of the Orchard.
	for (const char* id : {"shrine-orchard", "shrine-mirror", "shrine-stillwater"})
	{
		CHECKM(g.Travel(id), "cannot travel to %s", id); r.Tick(); r.Run(0.5f);
		CHECKM(g.stride.grounded && Dist2D(g.stride.pos, r.world.FindThing(id)->pos) < 700.f, "%s drops one at (%.0f, %.0f)", id, g.stride.pos.x / 100, g.stride.pos.y / 100);
	}
}
/** Somebody lives in every land over there, and speaks of it and not of the city on the first shore. */
void Townsfolk(Rig& r)
{
	std::map<std::string, std::set<Region>> heard;
	for (int k = 0; k < kRegions; ++k)
	{
		const Region land = static_cast<Region>(k);
		int folk = 0, spoke = 0; std::set<std::string> lines;
		for (const Thing& t : r.world.things)
		{
			if (t.kind != ThingKind::Resident || t.region != land || t.camp >= 0 || t.look >= 20 || !t.text.empty() || r.g.quests.ByGiver(t.id)) { continue; }
			++folk;
			if (folk > 8) { continue; }
			r.Clear(60.f);
			// Those who walk may step out of reach just as he speaks. Then he speaks again.
			bool told = false;
			for (int tries = 0; tries < 6 && !told; ++tries)
			{
				const size_t from = r.said.size();
				if (!r.Touch(t.id, Verb::Talk)) { r.Run(1.5f); continue; }
				r.Tick();
				for (size_t i = from; i < r.said.size() && !told; ++i) { if (r.said[i].kind == NoteKind::Talk && r.said[i].a == t.name) { told = true; lines.insert(r.said[i].b); heard[r.said[i].b].insert(FarShore(land) ? land : Region::Crownreach); } }
			}
			spoke += told ? 1 : 0;
		}
		if (talk) { std::printf("  %s: %d people, %d of them talk, %zu things to say\n", GetRegion(land).name, folk, spoke, lines.size()); }
		CHECKM(spoke == std::min(folk, 8), "%s: %d people, only %d of them talk", GetRegion(land).name, folk, spoke);      // wherever on their way they are met
		CHECKM(!FarShore(land) || (folk >= 6 && lines.size() >= 3), "%s: %d people, %zu things to say", GetRegion(land).name, folk, lines.size());
	}
	// She is seen for the whole of a long walk by somebody who stands beyond the end of it, and not only while she is near home.
	const int id = r.world.ThingIndex("delta-folk-00"); const std::vector<Vec3>& way = r.world.things[static_cast<size_t>(id)].path;
	const Vec3 off = way[1] + Norm(Flat(way[1] - way[0])) * 5000.f;
	Cast cast; int near_ = 0, seen = 0;
	r.Teleport(OnLand(off.x / kM, off.y / kM));
	for (int i = 0; i < 60 * 150; ++i)
	{
		r.Tick();
		if (i % 60 || Dist2D(r.g.ThingWay(static_cast<size_t>(id)), r.g.stride.pos) > Cast::kFar - 200.f) { continue; }
		cast.Tick(1.f / 60.f, r.g); ++near_;
		seen += cast.Find(Cast::kThingKey + id) ? 1 : 0;
	}
	CHECKM(near_ > 60 && seen == near_, "in sight for %d of %d seconds", seen, near_);
	// The lantern rafts are seen from the hills, more than a kilometre away, and do not go out while they drift off.
	{
		int off = 0, lost = 0;
		r.Teleport(OnLand(-778.f, 3004.f)); r.Tick(); cast.Tick(1.f / 60.f, r.g);
		for (const Game::Car& car : r.g.cars)
		{
			if (r.world.carriers[static_cast<size_t>(car.carrier)].id != "lantern-line") { continue; }
			const float d = Dist2D(car.pos, r.g.stride.pos);
			if (d > 155000.f) { continue; }
			bool drawn = false;
			for (const Model& m : cast.models) { drawn = drawn || (!m.gear && m.mesh == static_cast<int>(Piece::LanternRaft) && Dist2D(m.pos, car.pos) < 200.f); }
			off += d > 70000.f ? 1 : 0; lost += drawn ? 0 : 1;
		}
		CHECKM(off > 0 && lost == 0, "%d rafts far off, %d of them not drawn", off, lost);
	}
	for (const auto& l : heard) { CHECKM(l.second.size() == 1, "said in %zu lands: %s", l.second.size(), l.first.c_str()); }
	// A deer crosses a hump on its hooves, near her and far from her, and not through the hill.
	const size_t deer = static_cast<size_t>(r.world.ThingIndex("deer-01")); const Vec3 lawn = r.world.things[deer].path[0];
	for (const float away : {20.f, 72.f})
	{
		r.Teleport(OnLand(lawn.x / kM, lawn.y / kM - away));
		float low = 0.f, high = 0.f;
		for (int i = 0; i < 60 * 45; ++i) { r.Tick(); if (i % 6 == 0) { const Vec3 at = r.g.ThingPos(deer); const float h = World::Height(at.x, at.y); low = std::min(low, at.z - h); high = std::max(high, at.z - h); } }
		CHECKM(low > -25.f && high < 45.f, "the deer walks %.0f cm in the ground and %.0f cm over it, seen from %.0f m", -low, high, away);
	}
}
} // namespace

int main(int argc, char** argv)
{
	talk = argc > 1; only = argc > 2 ? argv[2] : ""; what = argc > 3 ? argv[3] : "";
	std::string err;
	if (!graph.Load(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), err)) { std::puts(err.c_str()); return 1; }
	static Rig rig; W = &rig.world;
	const auto On = [](const char* n) { return !*only || !std::strcmp(only, n); };
	if (On("roots")) { Roots(); }
	if (On("cliffs")) { Cliffs(); }
	if (On("roofs")) { Roofs(); }
	if (On("hidden")) { Hidden(); }
	// Each of these begins its own game, so that none inherits a fight from the one before it.
	const auto Fresh = [&](const char* n, void (*part)(Rig&)) { if (On(n)) { rig.g.NewGame(); rig.Run(8.f); part(rig); } };
	Fresh("tide", Tides); Fresh("trials", Trials); Fresh("places", Places); Fresh("ferry", Ferry); Fresh("folk", Townsfolk);
	return Done("farlands");
}
