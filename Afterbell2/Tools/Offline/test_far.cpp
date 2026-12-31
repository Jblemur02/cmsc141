// The second shore: its edges, its roads, the ground made ready for others, the way there, and what it costs.
#include "check.h"
#include "ab/FarPlan.h"
#include "ab/World.h"
#include "../../Source/AfterbellRules/Private/FarLand.h"
#include "../../Source/AfterbellRules/Private/Sites.h"
#include <algorithm>
#include <chrono>
#include <map>
#include <queue>
#include <set>
using namespace ab;

namespace
{
using Line = std::vector<Vec3>;
double D(float v) { return static_cast<double>(v); }
float High(float x, float y) { return World::Height(x * kM, y * kM) / kM; }
float Wet(float x, float y) { return World::WaterAt(x * kM, y * kM) / kM; }
const char* Name(Region r) { return GetRegion(r).name; }
/** Nearest place on a line, flat, in centimetres. */
float Near(const Line& way, const Vec3& p, Vec3& at)
{
	float best = 1e12f;
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const Vec3 a = way[i], d = way[i + 1] - a;
		const float t = Clamp01(((p.x - a.x) * d.x + (p.y - a.y) * d.y) / std::max(d.x * d.x + d.y * d.y, 1.f)), e = Dist2D(a + d * t, p);
		if (e < best) { best = e; at = a + d * t; }
	}
	return best;
}
std::vector<Line> FarOnly() { std::vector<Line> all, far; RoadLines(all); for (const Line& l : all) { if (l.front().y > kFarShore) { far.push_back(l); } } return far; }

void Edges()
{
	// Nobody walks off the map: along every side of the far half lies water deeper than a man, and so does the strait.
	float shallow = 1e9f; Vec3 where;
	const auto Try = [&](float x, float y) { const float d = Wet(x, y) - High(x, y); if (d < shallow) { shallow = d; where = {x, y, 0.f}; } };
	for (float t = 2250.f; t <= 6140.f; t += 5.f) { Try(-2044.f, t); Try(2044.f, t); }
	for (float x = -2044.f; x <= 2044.f; x += 5.f) { Try(x, 6140.f); Try(x, 2262.f); }
	std::printf("  the edge and the strait are at least %.1f m deep (%.0f, %.0f)\n", D(shallow), D(where.x), D(where.y));
	CHECKM(shallow > 5.f, "%.1f m of water at %.0f, %.0f", D(shallow), D(where.x), D(where.y));
}

/** Where the ground is meant to stand sheer: lava columns, stacks in the sea, the feet of the arches. */
bool Sheer(float x, float y) { if (x > 1590.f && High(x, y) > 0.f && (High(x + 70.f, y) < 0.f || High(x - 70.f, y) < 0.f)) { return true; } for (int i = 0; i < kFarArches; ++i) { if (std::hypot(x - Arch(i).pos.x / kM, y - Arch(i).pos.y / kM) < 45.f) { return true; } } return false; }
/** The lava columns stand sheer, and so do the two shafts that the quarry lifts were cut through its benches for. */
bool Columns(float x, float y) { if (std::fabs(x - kDropX) < 12.f && y > kDropTop - 4.f && y < kDropEnd + 1.f) { return true; } for (const Vec2 c : {Vec2{-1330.f, 4330.f}, Vec2{-1180.f, 5030.f}, Vec2{-1770.f, 4640.f}, Vec2{-1650.f, 5180.f}, Vec2{-640.f, 4500.f}}) { if (std::hypot(x - c.x, y - c.y) < 127.f) { return true; } } return false; }
void Seams()
{
	// No tears: between two points a few millimetres apart the ground may not jump. Only the lava columns and the lift shafts stand sheer.
	int torn = 0, needles = 0, holes = 0, points = 0;
	Vec3 worst;
	for (float y = 2252.f; y < 6140.f; y += 3.7f)
	{
		for (float x = -2040.f; x < 2040.f; x += 3.7f)
		{
			const float here = High(x, y);
			if (here < -8.f) { continue; }
			++points;
			const bool columns = Columns(x, y);
			for (int d = 0; d < 2; ++d)
			{
				float ax = x, ay = y, bx = x + (d ? 0.f : 3.7f), by = y + (d ? 3.7f : 0.f), ha = here, hb = High(bx, by);
				if (std::fabs(ha - hb) < 0.7f || columns) { continue; }
				for (int i = 0; i < 9; ++i) { const float mx = (ax + bx) * 0.5f, my = (ay + by) * 0.5f, hm = High(mx, my); if (std::fabs(hm - ha) > std::fabs(hb - hm)) { bx = mx; by = my; hb = hm; } else { ax = mx; ay = my; ha = hm; } }
				if (std::fabs(ha - hb) > 0.7f) { ++torn; worst = {ax, ay, ha - hb}; }
			}
			if (points % 2 || columns || here < 1.f) { continue; }
			// A needle stands clear of everything round it, a hole lies below everything.
			float hi = -1e9f, lo = 1e9f;
			for (int k = 0; k < 8; ++k) { const Vec3 o = YawDir(45.f * static_cast<float>(k)) * 9.f; const float h = High(x + o.x, y + o.y); hi = std::max(hi, h); lo = std::min(lo, h); }
			needles += here - hi > 5.5f && !Sheer(x, y); holes += lo - here > 5.5f;
		}
	}
	std::printf("  %d points of land: %d tears, %d needles, %d holes\n", points, torn, needles, holes);
	CHECKM(torn <= 3, "%d tears, one at %.1f, %.1f of %.2f m", torn, D(worst.x), D(worst.y), D(worst.z));
	CHECKM(needles == 0 && holes == 0, "%d needles and %d holes", needles, holes);
}

void Roads(const std::vector<Line>& roads)
{
	float length = 0.f, steepest = 0.f, off = 0.f, tilt = 0.f, narrow = -1e9f, dry = 1e9f;
	Vec3 offAt, tiltAt, dryAt;
	int loose = 0;
	for (size_t r = 0; r < roads.size(); ++r)
	{
		const Line& way = roads[r];
		for (size_t i = 0; i + 1 < way.size(); ++i)
		{
			const Vec3 a = way[i], b = way[i + 1], side = Vec3(-(b - a).y, (b - a).x, 0.f) * (1.f / std::max(Dist2D(a, b), 1.f));
			const float d = Dist2D(a, b), grade = std::fabs(b.z - a.z) / std::max(d, 1.f);
			length += d;
			steepest = std::max(steepest, grade);
			CHECKM(d > 100.f && grade <= 0.30f, "road %d, piece %d: %.0f cm long at a grade of %.2f", static_cast<int>(r), static_cast<int>(i), D(d), D(grade));
			for (float t = 0.f; t < d; t += 150.f)
			{
				const Vec3 p = Mix(a, b, t / d);
				const float mid = World::Height(p.x, p.y);
				if (std::fabs(mid - p.z) > off) { off = std::fabs(mid - p.z); offAt = p * 0.01f; }
				if (mid - World::WaterAt(p.x, p.y) < dry) { dry = mid - World::WaterAt(p.x, p.y); dryAt = p * 0.01f; }
				// Two metres to either side is still road: level enough for a horse to walk abreast of another.
				for (const float s : {-200.f, 200.f}) { const float h = World::Height(p.x + side.x * s, p.y + side.y * s); if (std::fabs(h - mid) / 200.f > tilt) { tilt = std::fabs(h - mid) / 200.f; tiltAt = p * 0.01f; } narrow = std::max(narrow, World::WaterAt(p.x + side.x * s, p.y + side.y * s) - h); }
			}
		}
		// Both ends meet another road, a bridge, the aqueduct or the yard they lead to.
		for (const Vec3& end : {way.front(), way.back()})
		{
			bool met = Dist(end, Crossing(kCrossing - 1).pos) < 100.f;
			for (int s = 0; s < kFarSpans; ++s) { met = met || Dist(end, Span(s).from) < 30.f || Dist(end, Span(s).to) < 30.f; }
			for (int p = 0; p < kFarPlots; ++p) { met = met || Dist(end, Plot(p).gate) < 600.f; }
			for (int c = kShoreSpots; c < kSpots; ++c) { met = met || Dist(end, SpotLane(c).from) < 600.f; }
			for (int p = 0; p < kFarPlots; ++p) { met = met || (Plot(p).kind == PlotKind::Arena && Dist2D(end, Plot(p).pos) < Plot(p).radius + 2500.f && std::fabs(end.z - Plot(p).pos.z) < 150.f); }
			for (size_t o = 0; o < roads.size() && !met; ++o) { Vec3 at; if (o != r) { met = Near(roads[o], end, at) < 30.f && std::fabs(at.z - end.z) < 30.f; } }
			if (!met) { ++loose; std::printf("  road %d ends alone at %.0f, %.0f\n", static_cast<int>(r), D(end.x / kM), D(end.y / kM)); }
		}
	}
	std::printf("  %d roads, %.1f km: grade at most %.2f, ground within %.0f cm of the plan, tilt at most %.2f, never lower than %.0f cm over the water\n", static_cast<int>(roads.size()), D(length / 100000.f), D(steepest), D(off), D(tilt), D(dry));
	// Where two roads come together at a narrow angle the ground takes the mean of both.
	CHECKM(off < 125.f, "the ground lies %.0f cm off a road at %.0f, %.0f", D(off), D(offAt.x), D(offAt.y));
	CHECKM(tilt < 0.42f, "a road tilts by %.2f at %.0f, %.0f", D(tilt), D(tiltAt.x), D(tiltAt.y));
	CHECKM(dry > 20.f && narrow < 0.f, "a road lies %.0f cm over the water at %.0f, %.0f, its edge %.0f cm below", D(dry), D(dryAt.x), D(dryAt.y), D(narrow));
	CHECKM(loose == 0, "%d loose ends", loose);
	// The trails are for feet, but still for feet and not for hands.
	std::vector<Line> trails; FarTrails(trails);
	CHECK(trails.size() == static_cast<size_t>(2 * (kRegions - kShoreRegions)));
	for (const Line& t : trails)
	{
		float up = 0.f;
		for (size_t i = 0; i + 1 < t.size(); ++i) { up = std::max(up, std::fabs(t[i + 1].z - t[i].z) / std::max(Dist2D(t[i], t[i + 1]), 1.f)); CHECKM(std::fabs(World::Height(t[i].x, t[i].y) - t[i].z) < 120.f, "a trail lies %.0f cm off the ground at %.0f, %.0f", D(World::Height(t[i].x, t[i].y) - t[i].z), D(t[i].x / kM), D(t[i].y / kM)); }
		float nearest = 1e9f; Vec3 at; for (const Line& r : roads) { nearest = std::min(nearest, Near(r, t.front(), at)); }
		CHECKM(up < 0.45f && nearest < 900.f, "a trail climbs at %.2f and starts %.0f cm from a road", D(up), D(nearest));
	}
}

void Bridges(const std::vector<Line>& roads)
{
	std::set<std::string> ids;
	for (int i = 0; i < kFarSpans; ++i)
	{
		const FarSpan& s = Span(i);
		CHECKM(ids.insert(s.id).second && World::RegionAt((s.from + s.to) * 0.5f) == s.region, "%s", s.id);
		int ends = 0;
		for (const Line& r : roads) { for (const Vec3& e : {r.front(), r.back()}) { ends += Dist(e, s.from) < 30.f || Dist(e, s.to) < 30.f; } }
		CHECKM(ends >= 2, "%s joins %d roads", s.id, ends);
		CHECKM(std::fabs(World::Height(s.from.x, s.from.y) - s.from.z) < 40.f && std::fabs(World::Height(s.to.x, s.to.y) - s.to.z) < 40.f, "%s does not rest on its banks: %.0f and %.0f cm", s.id, D(World::Height(s.from.x, s.from.y) - s.from.z), D(World::Height(s.to.x, s.to.y) - s.to.z));
		CHECKM(std::fabs(s.to.z - s.from.z) / Dist2D(s.from, s.to) < 0.16f, "%s is steep", s.id);
		// Under it there is something to cross, as deep as the table says.
		float gap = 0.f, clear = 1e9f;
		for (float t = 0.f; t <= 1.f; t += 0.02f) { const Vec3 p = Mix(s.from, s.to, t); const float under = p.z - std::max(World::Height(p.x, p.y), World::WaterAt(p.x, p.y)); gap = std::max(gap, under); if (t > 0.25f && t < 0.75f) { clear = std::min(clear, under); } }
		CHECKM(std::fabs(gap - s.height) < 120.f && gap > 150.f && clear > 100.f, "%s stands %.1f m high, not %.1f, and has %.1f m clear", s.id, D(gap / kM), D(s.height / kM), D(clear / kM));
	}
	for (int i = 0; i < kFarArches; ++i)
	{
		// Both feet stand well over the ground between them.
		const FarArch& a = Arch(i); const Vec3 side = YawRight(a.yaw) * (a.gap * 0.5f + 800.f);
		const float mid = World::Height(a.pos.x, a.pos.y), l = World::Height(a.pos.x + side.x, a.pos.y + side.y), r = World::Height(a.pos.x - side.x, a.pos.y - side.y);
		CHECKM(std::min(l, r) > mid + 0.4f * a.height, "%s has feet of %.1f and %.1f m", a.id, D((l - mid) / kM), D((r - mid) / kM));
	}
}

void Plots(const std::vector<Line>& roads)
{
	std::set<std::string> ids, names;
	const auto Rough = [](const Vec3& c, float r) { float most = 0.f; for (int k = 0; k < 90; ++k) { const Vec3 p = c + YawDir(137.5f * static_cast<float>(k)) * (r * std::sqrt(static_cast<float>(k) / 90.f)); most = std::max(most, std::fabs(World::Height(p.x, p.y) - c.z)); } return most; };
	for (int i = 0; i < kFarPlots; ++i)
	{
		const FarPlot& p = Plot(i);
		const Region region = static_cast<Region>(kShoreRegions + i / 6);
		constexpr PlotKind kinds[6] = {PlotKind::Arena, PlotKind::Arena, PlotKind::Shrine, PlotKind::Bell, PlotKind::Lookout, PlotKind::Lookout};
		CHECKM(ids.insert(p.id).second && names.insert(p.name).second && p.kind == kinds[i % 6] && p.region == region && World::RegionAt(p.pos) == region, "%s is out of place", p.id);
		const float rough = Rough(p.pos, p.radius);
		CHECKM(rough < 25.f, "%s is %.0f cm off level", p.id, D(rough));
		CHECKM(p.pos.z > World::WaterAt(p.pos.x, p.pos.y) + 40.f, "%s is wet", p.id);
		if (p.kind == PlotKind::Arena)
		{
			const Boss b = GetRegion(region).bosses[i % 6];
			CHECKM(p.boss == static_cast<int>(b) && &PlotOf(b) == &p && GetBoss(b).region == region, "%s belongs to another guardian", p.id);
			CHECKM(p.radius >= 2400.f && p.radius <= 3200.f, "%s is %.0f m across", p.id, D(p.radius / 50.f));
			// Room: for most of the way round, ten metres further out the ground is still within reach.
			int open = 0; for (int k = 0; k < 36; ++k) { const Vec3 q = p.pos + YawDir(10.f * static_cast<float>(k)) * (p.radius + 600.f); open += std::fabs(World::Height(q.x, q.y) - p.pos.z) < 350.f; }
			CHECKM(open >= 20, "%s has %d of 36 sides open", p.id, open);
		}
		else { CHECK(p.boss == -1); }
		// The way in starts at a road.
		float best = 1e9f; Vec3 at; for (const Line& r : roads) { Vec3 q; const float d = Near(r, p.gate, q); if (d < best) { best = d; at = q; } }
		CHECKM(best < (p.kind == PlotKind::Lookout ? 900.f : 500.f), "the way to %s starts %.0f cm from a road", p.id, D(best));
		CHECKM(std::fabs(Wrap180(DirYaw(p.gate - p.pos) - p.yaw)) < 1.f, "%s looks the wrong way", p.id);
		if (p.kind != PlotKind::Lookout) { const float run = std::max(Dist2D(p.pos, p.gate) - p.radius, 100.f), rise = std::fabs(p.gate.z - p.pos.z); CHECKM(rise / run < 0.32f || rise < 60.f, "the way to %s climbs %.1f m in %.0f", p.id, D(rise / kM), D(run / kM)); }
		// Nothing overlaps.
		for (int k = 0; k < i; ++k) { CHECKM(Dist2D(p.pos, Plot(k).pos) > p.radius + Plot(k).radius + 300.f, "%s and %s overlap", p.id, Plot(k).id); }
		for (int k = kShoreSpots; k < kSpots; ++k) { const SiteSpot& s = Spot(k); CHECKM(std::hypot(s.x * kM - p.pos.x, s.y * kM - p.pos.y) > p.radius + SpotRadius(s.size) * kM + 300.f, "%s and %s overlap", p.id, s.id); }
	}
	// A lookout should see something: over a hundred degrees of horizon at the least, four hundred metres out.
	for (int i = 0; i < kFarPlots; ++i)
	{
		const FarPlot& p = Plot(i);
		if (p.kind != PlotKind::Lookout) { continue; }
		int low = 0;
		for (int k = 0; k < 72; ++k) { bool free = true; const Vec3 d = YawDir(5.f * static_cast<float>(k)); for (float r = 2500.f; r < 40000.f && free; r += 1500.f) { const Vec3 q = p.pos + d * r; free = World::Height(q.x, q.y) < p.pos.z + 170.f + 0.03f * r; } low += free; }
		CHECKM(low >= 20, "%s sees %d of 72 directions", p.id, low);
	}

	// Four garrisons in every region, from a lookout to a fortress, on level ground at the end of a side road.
	CHECK(kSpots - kShoreSpots == 4 * (kRegions - kShoreRegions));
	std::map<std::string, int> seen;
	for (int i = 0; i < kSpots; ++i)
	{
		const SiteSpot& s = Spot(i);
		for (const char* t : {s.id, s.name, s.trader, s.smith}) { CHECKM(++seen[t] == 1, "%s is used twice", t); }
		if (i < kShoreSpots) { continue; }
		const int k = i - kShoreSpots;
		const Vec3 c = OnLand(s.x, s.y);
		CHECKM(s.region == static_cast<Region>(kShoreRegions + k / 4) && s.size == static_cast<Camp>(k % 4) && World::RegionAt(c) == s.region, "%s is out of place", s.id);
		CHECKM(Rough(c, SpotRadius(s.size) * kM) < 25.f && c.z > World::WaterAt(c.x, c.y) + 60.f, "%s is %.0f cm off level, %.0f over the water", s.id, D(Rough(c, SpotRadius(s.size) * kM)), D(c.z - World::WaterAt(c.x, c.y)));
		const Lane l = SpotLane(i);
		float best = 1e9f; for (const Line& r : roads) { Vec3 q; best = std::min(best, Near(r, l.from, q)); }
		CHECKM(best < 500.f && std::fabs(l.to.z - c.z) < 60.f, "the lane of %s starts %.0f cm from a road and ends %.0f off the yard", s.id, D(best), D(l.to.z - c.z));
		const float run = std::max(Dist2D(l.from, l.to), 1.f);
		CHECKM(run < 600.f || std::fabs(l.to.z - l.from.z) / run < 0.32f, "the lane of %s climbs at %.2f", s.id, D(std::fabs(l.to.z - l.from.z) / run));
		for (float t = 0.f; t <= 1.f; t += 0.05f) { const Vec3 p = Mix(l.from, l.to, t); const float h = World::Height(p.x, p.y); CHECKM(std::fabs(h - p.z) < 70.f && h > World::WaterAt(p.x, p.y) + 10.f, "the lane of %s lies %.0f cm off the ground", s.id, D(h - p.z)); }
		for (int o = kShoreSpots; o < i; ++o) { const SiteSpot& b = Spot(o); CHECKM(std::hypot(s.x - b.x, s.y - b.y) > SpotRadius(s.size) + SpotRadius(b.size) + 20.f, "%s and %s overlap", s.id, b.id); }
	}
}

/** Roads, lanes and bridges as one net, walked from the end of the aqueduct. */
void Reached(const std::vector<Line>& roads)
{
	std::vector<Line> all = roads;
	for (int i = 0; i < kFarSpans; ++i) { all.push_back({Span(i).from, Span(i).to}); }
	const size_t n = all.size();
	std::vector<float> way(n, 1e12f);
	const Vec3 land = Crossing(kCrossing - 1).pos;
	std::vector<char> done(n, 0);
	std::queue<size_t> next;
	for (size_t i = 0; i < n; ++i) { if (Dist(all[i].front(), land) < 100.f || Dist(all[i].back(), land) < 100.f) { done[i] = 1; next.push(i); } }
	CHECK(!next.empty());
	while (!next.empty())
	{
		const size_t i = next.front(); next.pop();
		for (size_t k = 0; k < n; ++k)
		{
			if (done[k]) { continue; }
			Vec3 at; bool met = false;
			for (const Vec3& e : {all[i].front(), all[i].back()}) { met = met || (Near(all[k], e, at) < 30.f && std::fabs(at.z - e.z) < 40.f); }
			for (const Vec3& e : {all[k].front(), all[k].back()}) { met = met || (Near(all[i], e, at) < 30.f && std::fabs(at.z - e.z) < 40.f); }
			if (met) { done[k] = 1; next.push(k); }
		}
	}
	CHECKM(std::count(done.begin(), done.end(), 0) == 0, "%d roads cannot be reached", static_cast<int>(std::count(done.begin(), done.end(), 0)));
	std::map<Region, float> length;
	for (const Line& r : roads) { for (size_t i = 0; i + 1 < r.size(); ++i) { length[World::RegionAt(r[i])] += Dist2D(r[i], r[i + 1]) / 100000.f; } }
	for (int r = kShoreRegions; r < kRegions; ++r)
	{
		const Region region = static_cast<Region>(r);
		const Vec3 c = World::Centre(region);
		float best = 1e9f; for (const Line& l : roads) { Vec3 at; best = std::min(best, Near(l, c, at)); }
		CHECKM(best < 4500.f && std::fabs(c.z - World::Height(c.x, c.y)) < 30.f && length[region] > 3.f, "%s: %.0f m to a road, %.1f km of road", Name(region), D(best / kM), D(length[region]));
	}
}

/** How much of it there is: dry land, and what a walker can reach from the landing without climbing or swimming. */
void Area()
{
	constexpr float step = 6.f;
	constexpr int nx = static_cast<int>(4096.f / step), ny = static_cast<int>(3896.f / step);
	const auto X = [](int i) { return -2045.f + step * static_cast<float>(i); };
	const auto Y = [](int j) { return 2246.f + step * static_cast<float>(j); };
	std::vector<float> h(static_cast<size_t>(nx * ny)), w(h.size());
	std::vector<char> in(h.size(), 0);
	const auto At = [](int i, int j) { return static_cast<size_t>(j * nx + i); };
	for (int j = 0; j < ny; ++j) { for (int i = 0; i < nx; ++i) { h[At(i, j)] = High(X(i), Y(j)); w[At(i, j)] = Wet(X(i), Y(j)); } }
	std::queue<std::pair<int, int>> next;
	const auto Enter = [&](const Vec3& p) { const int i = static_cast<int>(std::lround((p.x / kM + 2045.f) / step)), j = static_cast<int>(std::lround((p.y / kM - 2246.f) / step)); for (int a = -1; a <= 1; ++a) { for (int b = -1; b <= 1; ++b) { const size_t k = At(i + a, j + b); if (!in[k] && w[k] - h[k] < 1.f) { in[k] = 1; next.push({i + a, j + b}); } } } };
	const auto Fill = [&]
	{
		while (!next.empty())
		{
			const auto [i, j] = next.front(); next.pop();
			for (int a = -1; a <= 1; ++a)
			{
				for (int b = -1; b <= 1; ++b)
				{
					if ((a == 0) == (b == 0) || i + a < 0 || j + b < 0 || i + a >= nx || j + b >= ny) { continue; }
					const size_t k = At(i + a, j + b);
					// A man walks up 45 degrees, slides down anything, and wades to the chest.
					if (in[k] || w[k] - h[k] > 1.f || h[k] - h[At(i, j)] > step) { continue; }
					in[k] = 1; next.push({i + a, j + b});
				}
			}
		}
	};
	Enter(Crossing(kCrossing - 1).pos); Fill();
	const auto Count = [&] { return std::count(in.begin(), in.end(), 1); };
	const long alone = static_cast<long>(Count());
	// The same again with the bridges built.
	for (int turn = 0; turn < kFarSpans; ++turn) { for (int i = 0; i < kFarSpans; ++i) { const auto Has = [&](const Vec3& p) { return in[At(static_cast<int>(std::lround((p.x / kM + 2045.f) / step)), static_cast<int>(std::lround((p.y / kM - 2246.f) / step)))] != 0; }; if (Has(Span(i).from) || Has(Span(i).to)) { Enter(Span(i).from); Enter(Span(i).to); Fill(); } } }
	std::map<Region, float> dry, walk;
	const float cell = step * step / 1e6f;
	for (int j = 0; j < ny; ++j) { for (int i = 0; i < nx; ++i) { const size_t k = At(i, j); if (h[k] > w[k]) { const Region r = World::RegionAt({X(i) * kM, Y(j) * kM, 0.f}); dry[r] += cell; walk[r] += in[k] ? cell : 0.f; } } }
	float all = 0.f, most = 0.f;
	for (int r = kShoreRegions; r < kRegions; ++r) { const Region at = static_cast<Region>(r); all += dry[at]; most += walk[at]; std::printf("  %-18s %.2f km2 dry, %.2f km2 on foot\n", Name(at), D(dry[at]), D(walk[at])); CHECKM(dry[at] > 0.9f && walk[at] > 0.8f * dry[at], "%s has %.2f km2, %.2f on foot", Name(at), D(dry[at]), D(walk[at])); }
	std::printf("  %.1f km2 dry, %.1f km2 on foot; %.1f km2 before any bridge stands\n", D(all), D(most), D(static_cast<float>(alone) * cell));
	CHECKM(most > 9.f, "%.1f km2", D(most));
}

void TheCrossing()
{
	const Arena sculptor = [] { World w; w.Build(); return w.arenas[static_cast<int>(kCrossingOpens)]; }();
	const Vec3 first = Crossing(0).pos, last = Crossing(kCrossing - 1).pos;
	CHECKM(World::RegionAt(first) == Region::HangingCourt && Dist2D(first, sculptor.pos) < 12000.f && std::fabs(first.z - sculptor.pos.z) < 400.f, "it starts %.0f m from the Sculptor's yard and %.1f m off its floor", D(Dist2D(first, sculptor.pos) / kM), D((first.z - sculptor.pos.z) / kM));
	CHECKM(World::RegionAt(last) == Region::ReedDelta && std::fabs(last.z - World::Height(last.x, last.y)) < 60.f, "it ends %.0f cm off the ground", D(last.z - World::Height(last.x, last.y)));
	int broken = 0, runs = 0; float steepest = 0.f, length = 0.f, turn = 0.f, clear = 1e9f;
	for (int i = 0; i + 1 < kCrossing; ++i)
	{
		const Vec3 a = Crossing(i).pos, b = Crossing(i + 1).pos;
		const float d = Dist2D(a, b);
		length += d; steepest = std::max(steepest, (a.z - b.z) / d);
		CHECKM(std::fabs(d - 4034.f) < 60.f && b.z <= a.z + 1.f, "span %d is %.0f cm long", i, D(d));
		if (i) { turn = std::max(turn, std::fabs(Wrap180(DirYaw(b - a) - DirYaw(a - Crossing(i - 1).pos)))); }
		broken += Crossing(i).broken; runs += Crossing(i).broken && !Crossing(i - 1).broken;
		// The masonry hangs eight metres under the deck. It stays clear of the land all the way, except where it comes down on the levee.
		for (float t = 0.f; t < 1.f && i + 2 < kCrossing; t += 0.05f) { const Vec3 p = Mix(a, b, t), s = YawRight(DirYaw(b - a)) * 300.f; for (const float k : {-1.f, 0.f, 1.f}) { clear = std::min(clear, p.z - 840.f - World::Height(p.x + s.x * k, p.y + s.y * k)); } }
		if (Crossing(i).broken) { CHECKM(World::Height(a.x, a.y) < -300.f && World::Height(b.x, b.y) < -300.f, "span %d breaks over land", i); }
	}
	std::printf("  the aqueduct: %d spans, %.0f m, grade at most %.2f, bends at most %.1f degrees, %.1f m clear, %d spans down\n", kCrossing - 1, D(length / kM), D(steepest), D(turn), D(clear / kM), broken);
	CHECKM(steepest < 0.25f && turn < 14.f, "grade %.2f, bend %.1f", D(steepest), D(turn));
	CHECKM(clear > 0.f, "the ground stands %.1f m into the masonry", D(-clear / kM));
	CHECKM(broken == 3 && runs == 1, "%d spans down in %d places", broken, runs);
	CHECK(kCrossingOpens == Boss::GateSculptor);
}

void Water()
{
	// The lake is level, deep, and leaves the island alone; the river only ever falls on its way to the sea.
	int lake = 0; float deepest = 0.f;
	for (float x = -400.f; x < 700.f; x += 7.f) { for (float y = 5000.f; y < 5950.f; y += 7.f) { const float w = Wet(x, y); if (w > 27.9f && w < 28.1f && High(x, y) < w) { ++lake; deepest = std::max(deepest, w - High(x, y)); } } }
	CHECKM(static_cast<float>(lake) * 49.f / 1e6f > 0.25f && deepest > 8.f, "%.2f km2 of lake, %.1f m deep", D(static_cast<float>(lake) * 49.f / 1e6f), D(deepest));
	float level = 1e9f; int rises = 0, found = 0;
	for (float y = 5100.f; y > 3000.f; y -= 6.f) { float deep = 0.f, w = 0.f; for (float x = -250.f; x < 650.f; x += 3.f) { const float at = Wet(x, y), d = at - High(x, y); if (d > deep && d > 1.5f) { deep = d; w = at; } } if (deep > 0.f) { ++found; rises += w > level + 0.3f; level = std::min(level, w); } }
	CHECKM(found > 330 && rises == 0 && level < 0.5f, "the river: %d of 350 rows, %d rises, ends at %.1f m", found, rises, D(level));
	// Water on the rice steps is held on every side: whoever walks away from it meets the bank before the ground falls below its level.
	int hang = 0, rice = 0;
	for (float x = -350.f; x < 760.f; x += 2.3f)
	{
		for (float y = 3040.f; y < 3520.f; y += 2.3f)
		{
			const float w = Wet(x, y);
			if (w < 1.5f || High(x, y) >= w || High(x, y) < w - 0.6f) { continue; }
			++rice; bool open = false;
			for (int d = 0; d < 4 && !open; ++d) { for (float t = 0.25f; t < 4.f; t += 0.25f) { const float px = x + (d == 0 ? t : d == 1 ? -t : 0.f), py = y + (d == 2 ? t : d == 3 ? -t : 0.f), h = High(px, py); if (h > w - 0.06f) { break; } if (Wet(px, py) < w - 0.05f) { open = true; break; } } }
			hang += open;
		}
	}
	std::printf("  rice water: %d points, %d with an open side\n", rice, hang);
	CHECKM(rice > 8000 && static_cast<float>(hang) < 0.03f * static_cast<float>(rice), "%d of %d points of rice water have an open side", hang, rice);
}

void Ground()
{
	// Every region has a ground of its own.
	std::map<Region, std::map<Mat, int>> share; std::map<Region, int> all;
	for (float x = -2030.f; x < 2040.f; x += 11.f)
	{
		for (float y = 2260.f; y < 6130.f; y += 11.f)
		{
			const float h = High(x, y);
			if (h < Wet(x, y)) { continue; }
			const float up = Norm({High(x - 1.f, y) - High(x + 1.f, y), High(x, y - 1.f) - High(x, y + 1.f), 2.f}).z;
			const Region r = World::RegionAt({x * kM, y * kM, 0.f});
			++share[r][World::GroundMat(x * kM, y * kM, h * kM, up)]; ++all[r];
		}
	}
	const auto Of = [&](Region r, Mat m) { return static_cast<float>(share[r][m]) / static_cast<float>(std::max(all[r], 1)); };
	CHECKM(Of(Region::ReedDelta, Mat::Mud) > 0.08f && Of(Region::ReedDelta, Mat::Grass) > 0.4f, "the delta: %.2f mud", D(Of(Region::ReedDelta, Mat::Mud)));
	CHECKM(Of(Region::OchreExpanse, Mat::Salt) > 0.08f && Of(Region::OchreExpanse, Mat::RedEarth) > 0.3f && Of(Region::OchreExpanse, Mat::Sand) > 0.1f && Of(Region::OchreExpanse, Mat::RedRock) > 0.02f, "the desert: %.2f salt, %.2f red earth, %.2f sand, %.2f red rock", D(Of(Region::OchreExpanse, Mat::Salt)), D(Of(Region::OchreExpanse, Mat::RedEarth)), D(Of(Region::OchreExpanse, Mat::Sand)), D(Of(Region::OchreExpanse, Mat::RedRock)));
	CHECKM(Of(Region::BasaltMarch, Mat::Basalt) > 0.5f, "the march: %.2f basalt", D(Of(Region::BasaltMarch, Mat::Basalt)));
	CHECKM(Of(Region::OrchardOfNames, Mat::Grass) > 0.4f && Of(Region::OrchardOfNames, Mat::StoneMoss) > 0.03f && Of(Region::OrchardOfNames, Mat::Cobble) > 0.005f, "the orchard: %.3f mossy walls, %.3f old streets", D(Of(Region::OrchardOfNames, Mat::StoneMoss)), D(Of(Region::OrchardOfNames, Mat::Cobble)));
	CHECKM(Of(Region::MirrorCoast, Mat::Rock) > 0.2f && Of(Region::MirrorCoast, Mat::Salt) > 0.02f, "the coast: %.2f rock, %.2f salt", D(Of(Region::MirrorCoast, Mat::Rock)), D(Of(Region::MirrorCoast, Mat::Salt)));
	CHECKM(Of(Region::StillwaterReach, Mat::Grass) > 0.5f && Of(Region::StillwaterReach, Mat::Sand) > 0.01f, "the lake: %.2f sand", D(Of(Region::StillwaterReach, Mat::Sand)));
	const auto Range = [](Region r) { float lo = 1e9f, hi = -1e9f; for (float x = -2030.f; x < 2040.f; x += 23.f) { for (float y = 2260.f; y < 6130.f; y += 23.f) { if (World::RegionAt({x * kM, y * kM, 0.f}) == r) { const float h = High(x, y); lo = std::min(lo, h); hi = std::max(hi, h); } } } return Vec2{lo, hi}; };
	CHECKM(Range(Region::MirrorCoast).y > 90.f && Range(Region::BasaltMarch).y > 140.f, "%.0f and %.0f m high", D(Range(Region::MirrorCoast).y), D(Range(Region::BasaltMarch).y));
	// The quarry: a man at the rim looks a long way down.
	CHECKM(High(-1080.f, 4420.f) - High(-950.f, 4715.f) > 60.f, "the quarry is %.0f m deep", D(High(-1080.f, 4420.f) - High(-950.f, 4715.f)));
}

void Dressed()
{
	World w, again; w.Build(); again.Build(); w.BuildSolids();
	CHECK(w.items.size() == again.items.size() && w.giants.size() == again.giants.size());
	std::vector<Line> roads = FarOnly();
	int reeds = 0, blocked = 0, astray = 0; std::map<Region, int> beds;
	for (size_t i = 0; i < w.items.size(); ++i)
	{
		const Placement& p = w.items[i];
		if (Dist(p.pos, again.items[i].pos) > 0.01f) { CHECKM(false, "item %d differs from one build to the next", static_cast<int>(i)); break; }
		if (p.pos.y < kFarShore || p.piece != Piece::Reeds) { continue; }
		++reeds; ++beds[World::RegionAt(p.pos)];
		Vec3 at; for (const Line& r : roads) { blocked += Near(r, p.pos, at) < 230.f; }
		astray += World::WaterAt(p.pos.x, p.pos.y) - p.pos.z > 60.f;
	}
	std::printf("  %d reed beds: %d in the delta, %d at the lake\n", reeds, beds[Region::ReedDelta], beds[Region::StillwaterReach]);
	CHECKM(beds[Region::ReedDelta] > 500 && beds[Region::StillwaterReach] > 60 && blocked == 0 && astray == 0, "%d stand on a road, %d in deep water", blocked, astray);
	// Every guardian waits on its own ground. A floor of flags or planks may lift it by a hand's width.
	for (int i = 0; i < kFarPlots; ++i) { const FarPlot& p = Plot(i); if (p.boss >= 0) { const Arena& a = w.arenas[p.boss]; CHECKM(Dist2D(a.pos, p.pos) < 1.f && a.pos.z - p.pos.z >= 0.f && a.pos.z - p.pos.z < 10.f && a.radius == p.radius && Dist(a.gate, p.gate) < 1.f, "%s has its arena elsewhere", p.id); } }
	// Small things lie by the ground: none on the roads' water, few on salt, many in the grass.
	const auto Lay = [&](float x, float y) { std::vector<Placement> out; for (int i = -2; i <= 2; ++i) { for (int k = -2; k <= 2; ++k) { w.Dress(static_cast<int>(std::floor(x * kM / kDress)) + i, static_cast<int>(std::floor(y * kM / kDress)) + k, out); } } return static_cast<int>(out.size()); };
	const int salt = Lay(-1150.f, 3130.f), grass = Lay(1200.f, 3250.f), rock = Lay(-1900.f, 4700.f);
	CHECKM(salt < 60 && grass > 1200 && rock > 60, "%d on salt, %d in the orchard, %d on the lava shelf", salt, grass, rock);
}

void Speed()
{
	double near = 1e9, far = 1e9; volatile float sink = 0.f;
	for (int turn = 0; turn < 6; ++turn)
	{
		for (int side = 0; side < 2; ++side)
		{
			int n = 0; float sum = 0.f;
			const auto t0 = std::chrono::steady_clock::now();
			for (float x = -2000.f; x < 2000.f; x += 23.7f) { for (float y = side ? 2300.f : -2000.f; y < (side ? 6100.f : 2000.f); y += 25.3f) { sum += High(x, y); ++n; } }
			const double each = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / n;
			sink = sink + sum; double& best = side ? far : near; best = std::min(best, each);
		}
	}
	std::printf("  height: %.0f ns on the first shore, %.0f ns on the second\n", near, far);
	CHECKM(far < 2.2 * near, "%.0f ns against %.0f", far, near);
}
} // namespace

int main()
{
	const std::vector<Line> roads = FarOnly();
	Speed(); Edges(); Seams(); Roads(roads); Bridges(roads); Plots(roads); Reached(roads); Area(); TheCrossing(); Water(); Ground(); Dressed();
	return Done("far");
}
