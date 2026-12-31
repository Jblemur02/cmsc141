#include "ab/World.h"
#include "FarLand.h"
#include "Sites.h"
#include <array>
#include <iterator>

// The land. One analytic height function, so the same ground exists offline, in the editor bake and in tests.
namespace ab
{
namespace
{
struct AnchorPoint { float x, y, h, rough; };
// Metres. Heights are the calm land before noise; rough is the mountain amplitude around it.
constexpr AnchorPoint kAnchors[] = {
	{0.f, 0.f, 8.f, 2.f}, {-180.f, -160.f, 21.f, 5.f}, {180.f, -160.f, 22.f, 5.f}, {0.f, -330.f, 40.f, 30.f}, {330.f, -30.f, 26.f, 14.f},
	{-330.f, 60.f, 9.f, 12.f}, {0.f, 420.f, 22.f, 30.f}, {260.f, 520.f, 70.f, 60.f}, {250.f, 900.f, 62.f, 26.f}, {120.f, 1150.f, 96.f, 60.f},
	{480.f, 1180.f, 130.f, 80.f}, {-300.f, 700.f, 46.f, 40.f}, {-700.f, 620.f, 40.f, 46.f}, {-1250.f, 250.f, 3.f, 3.f}, {-1000.f, 60.f, 16.f, 20.f},
	{-1200.f, -350.f, 34.f, 44.f}, {-760.f, -420.f, 60.f, 60.f}, {-650.f, -1050.f, 90.f, 90.f}, {350.f, -1150.f, 120.f, 18.f}, {420.f, -1560.f, 330.f, 130.f},
	{60.f, -760.f, 86.f, 60.f}, {760.f, -980.f, 170.f, 90.f}, {720.f, -380.f, 120.f, 90.f}, {900.f, 120.f, 130.f, 90.f}, {1500.f, -250.f, 262.f, 26.f},
	{1800.f, -300.f, 480.f, 170.f}, {1720.f, 320.f, 430.f, 170.f}, {1250.f, -760.f, 330.f, 150.f}, {960.f, 640.f, 150.f, 22.f}, {1140.f, 880.f, 286.f, 30.f},
	{1400.f, 1100.f, 340.f, 140.f}, {760.f, 1500.f, 210.f, 130.f}, {-300.f, 1500.f, 120.f, 100.f}, {-1100.f, 1300.f, 60.f, 80.f}, {-1300.f, -1400.f, 90.f, 110.f}};

struct RiverPoint { float x, y, half; };
constexpr RiverPoint kRiver[] = {{900.f, 455.f, 18.f}, {760.f, 420.f, 20.f}, {540.f, 300.f, 24.f}, {380.f, 226.f, 25.f}, {270.f, 214.f, 25.f}, {170.f, 226.f, 44.f},
	{0.f, 245.f, 72.f}, {-200.f, 256.f, 60.f}, {-500.f, 250.f, 48.f}, {-800.f, 320.f, 52.f}, {-1050.f, 420.f, 80.f}, {-1300.f, 520.f, 170.f}};

struct RoadPoint { float x, y, z; };
struct Road { float half; int n; const RoadPoint* p; };
constexpr RoadPoint kToAsh[] = {{0.f, -205.f, 22.6f}, {0.f, -262.f, 25.4f}, {60.f, -480.f, 44.f}, {150.f, -700.f, 78.f}, {250.f, -900.f, 104.f}, {330.f, -1050.f, 120.f}, {350.f, -1150.f, 120.f}};
constexpr RoadPoint kToWhite[] = {{205.f, -100.f, 17.2f}, {262.f, -100.f, 18.f}, {480.f, -90.f, 48.f}, {700.f, -60.f, 92.f}, {900.f, -150.f, 134.f}, {1120.f, -150.f, 184.f}, {1300.f, -250.f, 232.f}, {1420.f, -240.f, 260.f}, {1500.f, -250.f, 262.f}};
constexpr RoadPoint kToBridge[] = {{262.f, -100.f, 18.f}, {300.f, 20.f, 14.f}, {300.f, 120.f, 9.f}, {300.f, 182.f, 5.f}};
constexpr RoadPoint kToCedar[] = {{300.f, 252.f, 5.f}, {290.f, 330.f, 16.f}, {230.f, 480.f, 40.f}, {180.f, 640.f, 54.f}, {210.f, 780.f, 60.f}, {250.f, 900.f, 62.f}};
constexpr RoadPoint kToHarbor[] = {{-205.f, 100.f, 5.2f}, {-280.f, 110.f, 5.f}, {-520.f, 130.f, 9.f}, {-820.f, 200.f, 11.f}, {-1050.f, 240.f, 6.f}, {-1180.f, 250.f, 3.4f}, {-1250.f, 250.f, 3.2f}};
constexpr RoadPoint kCedarCourt[] = {{250.f, 900.f, 62.f}, {430.f, 900.f, 80.f}, {620.f, 830.f, 104.f}, {800.f, 720.f, 132.f}, {940.f, 640.f, 150.f}};
constexpr RoadPoint kCourtUp[] = {{940.f, 640.f, 150.f}, {1060.f, 600.f, 176.f}, {1180.f, 660.f, 206.f}, {1230.f, 780.f, 238.f}, {1180.f, 890.f, 268.f}, {1100.f, 900.f, 290.f}, {1070.f, 896.f, 298.f}};
constexpr RoadPoint kCourtWhite[] = {{940.f, 640.f, 150.f}, {1080.f, 460.f, 168.f}, {1230.f, 280.f, 200.f}, {1360.f, 60.f, 238.f}, {1460.f, -120.f, 260.f}, {1500.f, -250.f, 262.f}};
constexpr RoadPoint kAshWhite[] = {{350.f, -1150.f, 120.f}, {357.f, -1117.f, 120.f}, {420.f, -1112.f, 121.f}, {520.f, -1080.f, 138.f}, {760.f, -960.f, 172.f}, {980.f, -780.f, 206.f}, {1180.f, -560.f, 236.f}, {1380.f, -380.f, 258.f}, {1500.f, -250.f, 262.f}};
constexpr RoadPoint kHarborAsh[] = {{-1250.f, 250.f, 3.2f}, {-1240.f, 60.f, 8.f}, {-1150.f, -200.f, 26.f}, {-900.f, -480.f, 54.f}, {-560.f, -760.f, 78.f}, {-160.f, -960.f, 98.f}, {150.f, -1100.f, 116.f}, {350.f, -1150.f, 120.f}};
template <int N> constexpr Road MakeRoad(float half, const RoadPoint (&p)[N]) { return {half, N, p}; }
constexpr Road kRoads[] = {MakeRoad(5.f, kToAsh), MakeRoad(5.f, kToWhite), MakeRoad(5.f, kToBridge), MakeRoad(5.f, kToCedar), MakeRoad(5.f, kToHarbor), MakeRoad(4.5f, kCedarCourt),
	MakeRoad(5.f, kCourtUp), MakeRoad(4.5f, kCourtWhite), MakeRoad(4.5f, kAshWhite), MakeRoad(4.5f, kHarborAsh)};

struct Pad { float x, y, z, r, soft; };
constexpr Pad kPads[] = {
	{150.f, -40.f, 13.6f, 21.f, 8.f},                                               // Silk Widow's bazaar court
	{250.f, 900.f, 62.f, 60.f, 40.f}, {340.f, 1010.f, 74.f, 30.f, 26.f}, {130.f, 1040.f, 92.f, 27.f, 22.f}, // Cedar Vale
	{-1250.f, 250.f, 3.2f, 90.f, 50.f}, {-1290.f, 330.f, 4.f, 26.f, 14.f},          // Drowned Harbor
	{350.f, -1150.f, 120.f, 84.f, 50.f}, {430.f, -1260.f, 134.f, 27.f, 24.f}, {235.f, -1235.f, 128.f, 27.f, 22.f}, // The Ash Steps
	{1500.f, -250.f, 262.f, 70.f, 50.f}, {1420.f, -360.f, 258.f, 30.f, 24.f}, {1625.f, -190.f, 276.f, 34.f, 30.f}, // White Crown
	{940.f, 640.f, 150.f, 46.f, 40.f}, {1070.f, 896.f, 298.f, 18.f, 26.f},          // below the Hanging Court
	{450.f, 470.f, 70.f, 34.f, 40.f}, {690.f, 560.f, 104.f, 34.f, 40.f}};           // the colossi

float City(float x, float y)
{
	const float w = std::max(std::max(std::fabs(x) - 236.f, 0.f), std::max(std::max(-240.f - y, y - 152.f), 0.f));
	return 1.f - Smooth(0.f, 70.f, w);
}
float CityHeight(float y) { return Lerp(25.f, 2.6f, Smooth(-250.f, 150.f, y) * 0.3f + Clamp01((y + 250.f) / 400.f) * 0.7f); }

/** Distance from a point to a polyline segment, with the position along it. */
template <class P> float SegDist(const P& a, const P& b, float x, float y, float& t)
{
	const float dx = b.x - a.x, dy = b.y - a.y;
	t = Clamp01(((x - a.x) * dx + (y - a.y) * dy) / (dx * dx + dy * dy));
	const float ex = x - (a.x + dx * t), ey = y - (a.y + dy * t);
	return std::sqrt(ex * ex + ey * ey);
}
constexpr float kCanalX = 70.f, kCanalHalf = 6.f;
constexpr int kPools = 4;
constexpr float kPoolEnd[kPools] = {-8.f, 44.f, 92.f, 170.f};
constexpr float kPoolStart = -62.f;
float PoolLevel(int i) { return i == kPools - 1 ? 0.f : CityHeight(kPoolEnd[i]) - 1.4f; }
int PoolAt(float x, float y)
{
	if (std::fabs(x - kCanalX) > kCanalHalf || y < kPoolStart || y > kPoolEnd[kPools - 1]) { return -1; }
	for (int i = 0; i < kPools; ++i) { if (y < kPoolEnd[i]) { return i; } }
	return kPools - 1;
}
float Land(float x, float y, bool terraced);
/** Every garrison keeps the height its middle had before anybody dug there, as far as its side road can climb to it. */
float Terrace(int i);
/** Nearest point of any road, at the road's own height, and the way from there to the yard. */
struct Side { float x0, y0, z0, x1, y1, z1; };
const Side& SideRoad(int i);
Side NearRoad(int k);
float Terrace(int i)
{
	static const std::array<float, kShoreSpots> t = [] { std::array<float, kShoreSpots> v{}; for (int k = 0; k < kShoreSpots; ++k) { const Side s = NearRoad(k); const float most = 0.42f * std::hypot(s.x1 - s.x0, s.y1 - s.y0); v[static_cast<size_t>(k)] = std::clamp(Land(Spot(k).x, Spot(k).y, false), s.z0 - most, s.z0 + most); } return v; }();
	return t[static_cast<size_t>(i)];
}
float CoastLine(float y) { return -1395.f + 90.f * std::sin(y * 0.0042f + 0.6f) - 0.00006f * y * y; }
Side NearRoad(int k)
{
	const SiteSpot& s = Spot(k);
	float best = 1e9f, nx = 0.f, ny = 0.f, nz = 0.f, half = 5.f;
	for (const Road& r : kRoads)
	{
		for (int n = 0; n + 1 < r.n; ++n)
		{
			float at;
			const float d = SegDist(r.p[n], r.p[n + 1], s.x, s.y, at);
			if (d < best) { best = d; nx = Lerp(r.p[n].x, r.p[n + 1].x, at); ny = Lerp(r.p[n].y, r.p[n + 1].y, at); nz = Lerp(r.p[n].z, r.p[n + 1].z, at); half = r.half; }
		}
	}
	const float dx = (s.x - nx) / best, dy = (s.y - ny) / best, edge = SpotRadius(s.size) - 1.f;
	return {nx + dx * half, ny + dy * half, nz, s.x - dx * edge, s.y - dy * edge, nz};
}
const Side& SideRoad(int i)
{
	static const std::array<Side, kShoreSpots> t = [] { std::array<Side, kShoreSpots> v{}; for (int k = 0; k < kShoreSpots; ++k) { v[static_cast<size_t>(k)] = NearRoad(k); v[static_cast<size_t>(k)].z1 = Terrace(k); } return v; }();
	return t[static_cast<size_t>(i)];
}

float Land(float x, float y, bool terraced)
{
	float sum = 0.f, h = 0.f, rough = 0.f;
	for (const AnchorPoint& a : kAnchors)
	{
		const float d2 = (x - a.x) * (x - a.x) + (y - a.y) * (y - a.y) + 900.f, w = 1.f / (d2 * std::sqrt(d2));
		sum += w; h += w * a.h; rough += w * a.rough;
	}
	h /= sum; rough /= sum;
	// Ridged mountains over rolling ground.
	const float n = Fbm(x * 0.0052f + 11.f, y * 0.0052f + 7.f, 5, 21u);
	const float ridge = 1.f - std::fabs(2.f * Fbm(x * 0.0031f + 3.f, y * 0.0031f, 4, 57u) / 0.94f - 1.f);
	h += rough * ((n - 0.47f) * 0.9f + (ridge * ridge - 0.62f) * 1.5f);
	h = std::max(h, 1.8f + (n - 0.4f) * 3.f);
	// Rim of the world.
	const float rim = std::max(std::fabs(x), std::fabs(y));
	if (x > -1300.f) { h += Smooth(1820.f, 2040.f, rim) * 190.f * (0.6f + n); }
	if (y > 1790.f && x > 600.f && x < 1160.f) { h = std::min(h, FarCleft(x, y)); }

	// Sea and river.
	const float coast = CoastLine(y);
	h = Lerp(h, -9.f, Smooth(coast + 46.f, coast - 40.f, x));
	float best = 1e9f, half = 30.f;
	for (size_t i = 0; i + 1 < std::size(kRiver); ++i)
	{
		float t;
		const float d = SegDist(kRiver[i], kRiver[i + 1], x, y, t), w = Lerp(kRiver[i].half, kRiver[i + 1].half, t);
		if (d - w < best - half) { best = d; half = w; }
	}
	const float valley = 2.6f + (n - 0.45f) * 2.f;
	h = Lerp(std::min(h, valley + std::max(0.f, best - half - 16.f) * 0.9f), h, Smooth(half + 20.f, half + 130.f, best));
	h = Lerp(-7.f, h, Smooth(half - 12.f, half + 6.f, best));

	const float city = City(x, y);
	if (city > 0.f && best > half - 14.f) { h = Lerp(h, CityHeight(y), city * Smooth(half - 12.f, half + 4.f, best)); }

	float camp = 0.f;
	if (terraced)
	{
		for (int i = 0; i < kShoreSpots; ++i)
		{
			const SiteSpot& s = Spot(i);
			const float r = SpotRadius(s.size), dx = std::fabs(x - s.x), dy = std::fabs(y - s.y);
			if (dx > r + 24.f || dy > r + 24.f) { continue; }
			const float k = 1.f - Smooth(r, r + 24.f, std::sqrt(dx * dx + dy * dy));
			h = Lerp(h, Terrace(i), k); camp = std::max(camp, k);
		}
	}

	// Roads win over the land, except where bridges carry them.
	float wall = 0.f, rz = 0.f, beside = 1e9f;
	for (const Road& r : kRoads)
	{
		for (int i = 0; i + 1 < r.n; ++i)
		{
			const RoadPoint &a = r.p[i], &b = r.p[i + 1];
			if (x < std::min(a.x, b.x) - 40.f || x > std::max(a.x, b.x) + 40.f || y < std::min(a.y, b.y) - 40.f || y > std::max(a.y, b.y) + 40.f) { continue; }
			float t;
			const float d = SegDist(a, b, x, y, t), w = 1.f - Smooth(r.half + 1.f, r.half + 26.f, d);
			// Soft maximum so that joins between segments and roads stay level.
			const float ww = w * w * w + (w > 0.98f ? 4.f : 0.f);
			rz += ww * Lerp(a.z, b.z, t); wall += ww; beside = std::min(beside, d - r.half);
		}
	}
	if (wall > 0.f)
	{
		// A garrison keeps its level yard right up to the edge of the road.
		const float k = Clamp01(std::cbrt(std::min(wall, 1.f))) * (1.f - camp * Smooth(2.f, 14.f, beside));
		h = Lerp(h, rz / wall, k * (city > 0.999f ? 0.f : 1.f));
	}
	if (terraced)
	{
		for (int i = 0; i < kShoreSpots; ++i)
		{
			const Side& s = SideRoad(i);
			if (x < std::min(s.x0, s.x1) - 18.f || x > std::max(s.x0, s.x1) + 18.f || y < std::min(s.y0, s.y1) - 18.f || y > std::max(s.y0, s.y1) + 18.f) { continue; }
			struct P { float x, y; };
			float t;
			const float d = SegDist(P{s.x0, s.y0}, P{s.x1, s.y1}, x, y, t);
			h = Lerp(Lerp(s.z0, s.z1, t), h, Smooth(3.4f, 18.f, d));
		}
	}
	for (const Pad& p : kPads)
	{
		const float d = std::sqrt((x - p.x) * (x - p.x) + (y - p.y) * (y - p.y));
		if (d < p.r + p.soft) { h = Lerp(p.z, h, Smooth(p.r, p.r + p.soft, d)); }
	}
	return h;
}
} // namespace

constexpr float kStrait = 200.f; // metres in which the rim of the first shore falls to the sea

float World::Height(float cx, float cy)
{
	const float x = cx / kM, y = cy / kM;
	// The rim of the first shore falls to the strait within two hundred metres.
	constexpr float shore = kFarShore / kM;
	if (y >= shore + kStrait) { return FarHeight(x, y) * kM; }
	const float h = y <= shore ? Land(x, y, true) : Lerp(Land(x, y, true), FarHeight(x, y), Smooth(shore, shore + kStrait, y));
	const int pool = PoolAt(x, y);
	return (pool >= 0 ? std::min(h, PoolLevel(pool) - 2.1f) : h) * kM;
}

Lane SpotLane(int i)
{
	if (i >= kShoreSpots) { return FarLane(i - kShoreSpots); }
	const Side& s = SideRoad(i); return {Vec3(s.x0, s.y0, s.z0) * kM, Vec3(s.x1, s.y1, s.z1) * kM};
}

void RoadLines(std::vector<std::vector<Vec3>>& out)
{
	for (const Road& r : kRoads)
	{
		std::vector<Vec3> line;
		for (int i = 0; i < r.n; ++i) { line.push_back(Vec3(r.p[i].x, r.p[i].y, r.p[i].z) * kM); }
		out.push_back(std::move(line));
	}
	FarRoads(out);
}

float World::WaterAt(float cx, float cy)
{
	if (cy > kFarShore) { return FarWater(cx / kM, cy / kM) * kM; }
	const int pool = PoolAt(cx / kM, cy / kM);
	return pool >= 0 ? PoolLevel(pool) * kM : 0.f;
}

bool World::Flow(const Vec3& p, Vec3& dir)
{
	const float x = p.x / kM, y = p.y / kM;
	if (p.y > kFarShore) { return FarFlow(x, y, dir); }
	float best = 10.f;
	for (size_t i = 0; i + 1 < std::size(kRiver); ++i)
	{
		float t;
		const float d = SegDist(kRiver[i], kRiver[i + 1], x, y, t) - Lerp(kRiver[i].half, kRiver[i + 1].half, t);
		if (d < best) { best = d; dir = Norm(Vec3(kRiver[i + 1].x - kRiver[i].x, kRiver[i + 1].y - kRiver[i].y, 0.f)); }
	}
	return best < 10.f;
}

Vec3 World::Centre(Region r)
{
	if (FarShore(r)) { return FarCentre(r) * kM; }
	constexpr float c[kShoreRegions][3] = {{0.f, 0.f, 8.f}, {250.f, 900.f, 62.f}, {-1250.f, 250.f, 3.2f}, {350.f, -1150.f, 120.f}, {1500.f, -250.f, 262.f}, {960.f, 880.f, 300.f}};
	const float* v = c[static_cast<int>(r)];
	return Vec3(v[0], v[1], v[2]) * kM;
}
Region World::RegionAt(const Vec3& p)
{
	// The Court floats over Cedar Vale and White Crown, so height decides there.
	if (Dist2D(p, Centre(Region::HangingCourt)) < 420.f * kM) { return Region::HangingCourt; }
	if (p.y > kFarShore) { return FarRegion(p.x / kM, p.y / kM); }
	Region best = Region::Crownreach;
	float d = 1e12f;
	for (int i = 0; i < kShoreRegions; ++i)
	{
		const float e = Dist2D(p, Centre(static_cast<Region>(i))) - (i == 0 ? 160.f * kM : 0.f);
		if (e < d) { d = e; best = static_cast<Region>(i); }
	}
	return best;
}

Mat World::GroundMat(float cx, float cy, float cz, float up)
{
	const float x = cx / kM, y = cy / kM, z = cz / kM;
	if (cy > kFarShore + kStrait * kM) { return FarGround(x, y, z, up); }
	const float n = Fbm(x * 0.03f, y * 0.03f, 3, 91u);
	if (City(x, y) > 0.97f) { return Mat::Cobble; }
	for (const Road& r : kRoads)
	{
		for (int i = 0; i + 1 < r.n; ++i)
		{
			const RoadPoint &a = r.p[i], &b = r.p[i + 1];
			if (x < std::min(a.x, b.x) - 8.f || x > std::max(a.x, b.x) + 8.f || y < std::min(a.y, b.y) - 8.f || y > std::max(a.y, b.y) + 8.f) { continue; }
			float t;
			if (SegDist(a, b, x, y, t) < r.half - 1.2f + n) { return z > 236.f ? Mat::Snow : Mat::Earth; }
		}
	}
	// Bare trodden ground inside a garrison.
	for (int i = 0; i < kShoreSpots; ++i)
	{
		const SiteSpot& s = Spot(i);
		const float r = SpotRadius(s.size) - 5.f + n * 7.f;
		if ((x - s.x) * (x - s.x) + (y - s.y) * (y - s.y) < r * r) { return Mat::Earth; }
		const Side& l = SideRoad(i);
		struct P { float x, y; };
		float t;
		if (SegDist(P{l.x0, l.y0}, P{l.x1, l.y1}, x, y, t) < 2.2f + n) { return z > 236.f ? Mat::Snow : Mat::Earth; }
	}
	const float dAsh = std::sqrt((x - 380.f) * (x - 380.f) + (y + 1260.f) * (y + 1260.f));
	const bool ash = dAsh < 420.f + n * 160.f;
	if (up < 0.78f) { return ash ? Mat::Basalt : Mat::Rock; }
	if (z < 1.6f) { return Mat::Sand; }
	if (z > 215.f + n * 60.f && !ash) { return Mat::Snow; }
	if (ash) { return n > 0.52f ? Mat::Basalt : Mat::Earth; }
	return n > 0.60f ? Mat::Earth : Mat::Grass;
}

Vec3 OnLand(float mx, float my, float lift) { return {mx * kM, my * kM, World::Height(mx * kM, my * kM) + lift * kM}; }

float World::GridAt(int ix, int iy) const
{
	constexpr int nx = kLandRows * (kTileVerts - 1) + 1, ny = kLandCols * (kTileVerts - 1) + 1;
	ix = std::clamp(ix, 0, nx - 1);
	iy = std::clamp(iy, 0, ny - 1);
	if (grid.empty()) { grid.assign(static_cast<size_t>(nx) * static_cast<size_t>(ny), 1e9f); }
	float& v = grid[static_cast<size_t>(iy) * static_cast<size_t>(nx) + static_cast<size_t>(ix)];
	if (v > 1e8f) { v = Height(kMapSouth + static_cast<float>(ix) * kGrid, kMapWest + static_cast<float>(iy) * kGrid); }
	return v;
}

float World::MeshHeight(float x, float y) const
{
	const float fx = (x - kMapSouth) / kGrid, fy = (y - kMapWest) / kGrid;
	const int ix = static_cast<int>(std::floor(fx)), iy = static_cast<int>(std::floor(fy));
	const float tx = fx - static_cast<float>(ix), ty = fy - static_cast<float>(iy);
	const float a = GridAt(ix, iy), b = GridAt(ix + 1, iy), c = GridAt(ix, iy + 1), d = GridAt(ix + 1, iy + 1);
	// Split along the (1,0)-(0,1) diagonal, as the tile mesh does.
	return tx + ty <= 1.f ? a + (b - a) * tx + (c - a) * ty : d + (c - d) * (1.f - tx) + (b - d) * (1.f - ty);
}

static int64_t CellKey(int x, int y) { return (static_cast<int64_t>(x) << 32) ^ static_cast<uint32_t>(y); }
constexpr float kCell = 8.f * kM;

void World::BuildSolids()
{
	solids.clear();
	cells.clear();
	const auto Add = [this](const Hull& h, const Placement& p, int item)
	{
		solids.push_back({h.Moved(p.pos, p.yaw, p.scale), p.layer, item});
		const Hull& m = solids.back().hull;
		for (int x = static_cast<int>(std::floor(m.lo.x / kCell)); x <= static_cast<int>(std::floor(m.hi.x / kCell)); ++x)
			{
				for (int y = static_cast<int>(std::floor(m.lo.y / kCell)); y <= static_cast<int>(std::floor(m.hi.y / kCell)); ++y) { cells[CellKey(x, y)].push_back(static_cast<int>(solids.size()) - 1); }
			}
	};
	for (size_t i = 0; i < items.size(); ++i) { for (const Hull& h : GetPiece(items[i].piece).solids) { Add(h, items[i], static_cast<int>(i)); } }
	for (const Placement& p : giants) { for (const Hull& h : GetPiece(p.piece).solids) { Add(h, p, -1); } }
	seen.assign(solids.size(), 0u);
}

template <class F> void World::Near(const Vec3& lo, const Vec3& hi, F&& f) const
{
	++stamp;
	for (int x = static_cast<int>(std::floor(lo.x / kCell)); x <= static_cast<int>(std::floor(hi.x / kCell)); ++x)
	{
		for (int y = static_cast<int>(std::floor(lo.y / kCell)); y <= static_cast<int>(std::floor(hi.y / kCell)); ++y)
		{
			const auto it = cells.find(CellKey(x, y));
			if (it == cells.end()) { continue; }
			for (const int i : it->second)
			{
				const size_t k = static_cast<size_t>(i);
				if (seen[k] == stamp) { continue; }
				seen[k] = stamp;
				const Solid& s = solids[k];
				if (!layers.test(static_cast<size_t>(s.layer)) || s.hull.lo.x > hi.x || s.hull.hi.x < lo.x || s.hull.lo.y > hi.y || s.hull.hi.y < lo.y || s.hull.lo.z > hi.z || s.hull.hi.z < lo.z) { continue; }
				f(s);
			}
		}
	}
	for (const Shift& m : loose)
	{
		if (m.mute || m.lo.x > hi.x || m.hi.x < lo.x || m.lo.y > hi.y || m.hi.y < lo.y || m.lo.z > hi.z || m.hi.z < lo.z) { continue; }
		for (const Solid& s : m.solids) { f(s); }
	}
}

void World::SetLoose(int key, Piece p, const Vec3& cm, float yaw, const Vec3& scale)
{
	const auto it = std::find_if(loose.begin(), loose.end(), [key](const Shift& m) { return m.key == key; });
	if (it != loose.end() && it->piece == p && it->yaw == yaw && Dist(it->pos, cm) < 0.01f && Dist(it->scale, scale) < 0.0001f) { return; }
	Shift m{key, p, cm, yaw, scale, it != loose.end() && it->mute, {1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}, {}};
	for (const Hull& h : GetPiece(p).solids)
	{
		m.solids.push_back({h.Moved(cm, yaw, scale), Layer::Always, -1});
		const Hull& now = m.solids.back().hull;
		m.lo = {std::min(m.lo.x, now.lo.x), std::min(m.lo.y, now.lo.y), std::min(m.lo.z, now.lo.z)};
		m.hi = {std::max(m.hi.x, now.hi.x), std::max(m.hi.y, now.hi.y), std::max(m.hi.z, now.hi.z)};
	}
	if (it != loose.end()) { *it = std::move(m); } else { loose.push_back(std::move(m)); }
}
void World::DropLoose(int key) { loose.erase(std::remove_if(loose.begin(), loose.end(), [key](const Shift& m) { return m.key == key; }), loose.end()); }
void World::MuteLoose(int from, int to, bool mute) { for (Shift& m : loose) { if (m.key >= from && m.key <= to) { m.mute = mute; } } }
int World::LooseUnder(const Vec3& feet) const
{
	for (const Shift& m : loose)
	{
		if (m.mute || feet.x < m.lo.x - 30.f || feet.x > m.hi.x + 30.f || feet.y < m.lo.y - 30.f || feet.y > m.hi.y + 30.f || feet.z < m.lo.z || feet.z > m.hi.z + 25.f) { continue; }
		for (const Solid& s : m.solids) { Vec3 n; const float t = s.hull.Sweep(feet + Vec3(0.f, 0.f, 50.f), feet - Vec3(0.f, 0.f, 20.f), 30.f, 0.f, n); if (t >= 0.f && t <= 1.f) { return m.key; } }
	}
	return -1;
}

float World::Reach(const Vec3& a, const Vec3& b, float radius) const
{
	const Vec3 low(0.f, 0.f, radius);
	const RayHit h = Sweep(a - low, b - low, radius, radius * 2.f);
	return h.hit ? Clamp01(h.dist / std::max(Dist(a, b), 1.f)) : 1.f;
}

RayHit World::Sweep(const Vec3& a, const Vec3& b, float radius, float height) const
{
	RayHit out;
	const float tall = std::max(0.f, height - 2.f * radius), len = Dist(a, b);
	const Vec3 up(0.f, 0.f, radius), g(radius + 1.f, radius + 1.f, 1.f);
	const Vec3 lo = Vec3(std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)) - g;
	const Vec3 hi = Vec3(std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z) + height) + g;
	float best = 2.f;
	Near(lo, hi, [&](const Solid& s)
	{
		Vec3 n;
		const float t = s.hull.Sweep(a + up, b + up, radius, tall, n);
		if (t >= 0.f && t < best) { best = t; out.normal = n; out.tags = s.hull.tags; }
	});
	// Terrain: march in steps shorter than a grid cell, then refine.
	const int steps = std::max(1, static_cast<int>(len / 80.f));
	const auto Under = [this, &a, &b](float t) { const Vec3 p = Mix(a, b, t); return p.z - MeshHeight(p.x, p.y); };
	if (Under(0.f) >= -0.5f)
	{
		for (int i = 1; i <= steps; ++i)
		{
			const float t = static_cast<float>(i) / static_cast<float>(steps), v = Under(t);
			if (static_cast<float>(i - 1) / static_cast<float>(steps) > best) { break; }
			if (v < 0.f)
			{
				float lo2 = static_cast<float>(i - 1) / static_cast<float>(steps), hi2 = t;
				for (int k = 0; k < 14; ++k) { const float m = (lo2 + hi2) * 0.5f; if (Under(m) < 0.f) { hi2 = m; } else { lo2 = m; } }
				if (lo2 < best)
				{
					best = lo2;
					const Vec3 p = Mix(a, b, lo2);
					out.normal = Norm({MeshHeight(p.x - 60.f, p.y) - MeshHeight(p.x + 60.f, p.y), MeshHeight(p.x, p.y - 60.f) - MeshHeight(p.x, p.y + 60.f), 120.f});
					out.tags = ST_Rough;
				}
				break;
			}
		}
	}
	if (best <= 1.f) { out.hit = true; out.pos = Mix(a, b, best); out.dist = len * best; }
	return out;
}

RayHit World::Ray(const Vec3& a, const Vec3& b) const { return Sweep(a, b, 0.f, 0.f); }

bool World::Free(const Vec3& feet, float radius, float height) const
{
	if (feet.z < MeshHeight(feet.x, feet.y) - 12.f) { return false; }
	bool ok = true;
	const Vec3 g(radius, radius, 0.f);
	Near(feet - g, feet + g + Vec3(0.f, 0.f, height), [&](const Solid& s)
	{
		Vec3 n;
		// Standing on something is not a collision.
		if (ok && s.hull.Depth(feet + Vec3(0.f, 0.f, radius), radius, std::max(0.f, height - 2.f * radius), n) > 3.f) { ok = false; }
	});
	return ok;
}

float World::Ground(const Vec3& from, float drop) const
{
	const RayHit h = Sweep(from, from - Vec3(0.f, 0.f, drop), 0.f, 0.f);
	return h.hit ? h.pos.z : -1e9f;
}

Vec3 World::Resolve(const Vec3& feet, float radius, float height) const
{
	Vec3 p = feet;
	for (int k = 0; k < 4; ++k)
	{
		float worst = 0.05f;
		Vec3 push;
		const Vec3 g(radius, radius, 0.f);
		Near(p - g, p + g + Vec3(0.f, 0.f, height), [&](const Solid& s)
		{
			Vec3 n;
			const float d = s.hull.Depth(p + Vec3(0.f, 0.f, radius), radius, std::max(0.f, height - 2.f * radius), n);
			if (d > worst) { worst = d; push = n * d; }
		});
		if (worst <= 0.05f) { break; }
		p += push;
	}
	p.z = std::max(p.z, MeshHeight(p.x, p.y));
	return p;
}

const Thing* World::FindThing(const std::string& id) const { const int i = ThingIndex(id); return i < 0 ? nullptr : &things[static_cast<size_t>(i)]; }
int World::ThingIndex(const std::string& id) const
{
	for (size_t i = 0; i < things.size(); ++i) { if (things[i].id == id) { return static_cast<int>(i); } }
	return -1;
}

int World::Put(Piece p, float x, float y, float yaw, float lift, const Vec3& scale, Layer layer) { return PutAt(p, OnLand(x, y, lift), yaw, scale, layer); }
int World::PutAt(Piece p, const Vec3& cm, float yaw, const Vec3& scale, Layer layer)
{
	items.push_back({p, cm, yaw, scale, layer, building});
	return static_cast<int>(items.size()) - 1;
}
Thing& World::AddThing(ThingKind k, const std::string& id, const std::string& name, Region r, const Vec3& pos, float yaw, const std::string& text)
{
	Thing t;
	t.id = id; t.name = name; t.text = text; t.kind = k; t.region = r; t.pos = pos; t.yaw = yaw;
	things.push_back(std::move(t));
	return things.back();
}
void World::MoveThing(int i, const Vec3& pos, float yaw, std::vector<Vec3> path)
{
	if (i < 0 || i >= static_cast<int>(things.size())) { return; }
	Thing& t = things[static_cast<size_t>(i)];
	moved.emplace(i, t);
	t.pos = pos; t.yaw = yaw; t.path = std::move(path);
}
void World::ReturnThing(int i)
{
	const auto it = moved.find(i);
	if (it == moved.end()) { return; }
	things[static_cast<size_t>(i)] = std::move(it->second);
	moved.erase(it);
}
const char* LayerName(Layer l)
{
	static const char* names[static_cast<int>(Layer::Own)] = {"Always", "RoofShut", "RoofOpen", "DocksDark", "DocksLit", "TideHigh", "FurnaceBlocked", "FurnaceClear", "ChoirLost", "ChoirFound",
		"BridgeFallen", "BridgeRaised", "CourtSealed", "CourtOpen", "CityBefore", "CityForgets", "FerryGone", "Mill", "MillFixed", "BrazierCold", "BrazierLit", "SnareSet", "SnareCut", "BeaconDark", "BeaconLit",
		"CrossingShut", "CrossingOpen", "StillwaterShut", "StillwaterOpen", "CityRemembers"};
	const int i = static_cast<int>(l), own = i - static_cast<int>(Layer::Own);
	if (own < 0) { return names[i]; }
	// "OchreExpanse4". The map script cuts the label of a square at its first underscore, so there must be none in here.
	static const std::vector<std::string> theirs = []
	{
		std::vector<std::string> v;
		for (int r = 0; r < kRegions; ++r)
		{
			std::string word;
			for (const char c : std::string(GetRegion(static_cast<Region>(r)).name)) { if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) { word += c; } }
			for (int k = 0; k < kOwn; ++k) { v.push_back(word + std::to_string(k)); }
		}
		return v;
	}();
	return theirs[static_cast<size_t>(own)].c_str();
}
} // namespace ab
