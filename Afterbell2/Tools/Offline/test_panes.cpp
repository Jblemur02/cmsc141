// The water that is drawn: it lies where the rules say, has no steps and leaves no edge hanging in the air.
#include "check.h"
#include "ab/Panes.h"
#include <map>
using namespace ab;

int main()
{
	World w;
	w.Build();
	// Height of the surface at every grid point it touches, and how many panes use each edge.
	std::map<std::pair<int, int>, float> at;
	std::map<std::pair<std::pair<int, int>, bool>, int> edges;
	int panes = 0, steps = 0, tilted = 0;
	std::vector<bool> seen(static_cast<size_t>(kLandRows * kLandCols), false);
	const auto Key = [](const Vec3& p) { return std::pair<int, int>(static_cast<int>(std::lround(p.x / kGrid)), static_cast<int>(std::lround(p.y / kGrid))); };
	float worst = 0.f;
	Vec3 where;
	for (int x = 0; x < kLandRows; ++x)
	{
		for (int y = 0; y < kLandCols; ++y)
		{
			const float x0 = kMapSouth + static_cast<float>(x) * kTile, y0 = kMapWest + static_cast<float>(y) * kTile;
			// The open sea is one level sheet. Look at the squares that hold rivers, fields, pools and shores.
			if (std::max(w.MeshHeight(x0, y0), w.MeshHeight(x0 + kTile * 0.5f, y0 + kTile * 0.5f)) < -800.f) { continue; }
			seen[static_cast<size_t>(x * kLandCols + y)] = true;
			for (const Pane& p : WaterPanes(w, x0, y0))
			{
				++panes; tilted += p.n.z < 0.999f ? 1 : 0;
				const std::pair<int, int> a = Key(p.p[0]);
				const int size = Key(p.p[1]).first - a.first;
				CHECK(size == 1 || size == 4);
				if (y0 < kFarShore) { continue; }
				for (const Vec3& c : p.p)
				{
					const auto got = at.emplace(Key(c), c.z);
					const float step = std::fabs(got.first->second - c.z);
					if (step > 0.01f) { ++steps; if (step > worst) { worst = step; where = c; } }
				}
				if (size == 4) { CHECK(p.p[0].z == p.p[1].z && p.p[0].z == p.p[2].z && p.p[0].z == p.p[3].z); }
				for (int k = 0; k < size; ++k)
				{
					++edges[{{a.first + k, a.second}, false}]; ++edges[{{a.first + k, a.second + size}, false}];
					++edges[{{a.first, a.second + k}, true}]; ++edges[{{a.first + size, a.second + k}, true}];
					// The long side of a wide pane passes the corners of narrow ones.
					if (size == 4) { for (const std::pair<int, int>& q : {std::pair<int, int>(a.first + k, a.second), std::pair<int, int>(a.first + k, a.second + 4), std::pair<int, int>(a.first, a.second + k), std::pair<int, int>(a.first + 4, a.second + k)}) { const float step = std::fabs(at.emplace(q, p.p[0].z).first->second - p.p[0].z); if (step > 0.01f) { ++steps; worst = std::max(worst, step); } } }
				}
			}
		}
	}
	CHECKM(panes > 100000 && steps == 0, "%d panes, %d corners that do not meet, worst %.1f cm at (%.0f, %.0f) m", panes, steps, worst, where.x / kM, where.y / kM);
	// An edge with water on one side only must lie in the ground from end to end.
	int rims = 0, hang = 0;
	float gap = 0.f;
	for (const auto& e : edges)
	{
		if (e.second > 1) { continue; }
		const std::pair<int, int> a = e.first.first;
		// Beyond the squares that were left out lies more sea.
		const auto Sea = [&seen](int gx, int gy)
		{
			constexpr int n = kTileVerts - 1;
			const int tx = static_cast<int>(std::floor(static_cast<float>(gx) / n - kMapSouth / kTile)), ty = static_cast<int>(std::floor(static_cast<float>(gy) / n - kMapWest / kTile));
			return tx < 0 || ty < 0 || tx >= kLandRows || ty >= kLandCols || !seen[static_cast<size_t>(tx * kLandCols + ty)];
		};
		if (Sea(a.first, a.second) || Sea(a.first - (e.first.second ? 1 : 0), a.second - (e.first.second ? 0 : 1))) { continue; }
		++rims;
		const std::pair<int, int> b(a.first + (e.first.second ? 0 : 1), a.second + (e.first.second ? 1 : 0));
		for (const std::pair<int, int>& q : {a, b})
		{
			const float x = static_cast<float>(q.first) * kGrid, y = static_cast<float>(q.second) * kGrid;
			if (y <= kFarShore) { continue; }
			const float over = at.count(q) ? at[q] - w.MeshHeight(x, y) : -1.f;
			if (over > 0.5f) { ++hang; if (over > gap) { gap = over; where = Vec3(x, y, 0.f); } }
		}
	}
	CHECKM(rims > 20000 && hang == 0, "%d edges of the water, %d hang in the air, worst %.0f cm at (%.0f, %.0f) m", rims, hang, gap, where.x / kM, where.y / kM);
	// The river falls all the way from the lake to the delta, and what is drawn is what she swims in.
	Rng r(77u);
	int river = 0, off = 0;
	for (int i = 0; i < 400000; ++i)
	{
		const float x = r.R(0.f, 340.f) * kM, y = r.R(2360.f, 5060.f) * kM, level = World::WaterAt(x, y), ground = w.MeshHeight(x, y);
		if (ground > level - 30.f || level < 5.f) { continue; }
		++river;
		const int i0 = static_cast<int>(std::floor(x / kGrid)), j0 = static_cast<int>(std::floor(y / kGrid));
		const float u = x / kGrid - static_cast<float>(i0), v = y / kGrid - static_cast<float>(j0);
		float z[4]; bool have = true;
		for (int q = 0; q < 4; ++q) { const auto f = at.find({i0 + q % 2, j0 + q / 2}); have = have && f != at.end(); z[q] = f != at.end() ? f->second : 0.f; }
		if (!have || std::fabs(Lerp(Lerp(z[0], z[1], u), Lerp(z[2], z[3], u), v) - level) > 25.f) { ++off; where = Vec3(x, y, level); }
	}
	CHECKM(river > 1500 && off * 100 < river, "%d of %d places in the river are drawn elsewhere, one at (%.0f, %.0f) m", off, river, where.x / kM, where.y / kM);
	std::printf("  %d panes, %d of them steep, %d rims, %d places in the river\n", panes, tilted, rims, river);
	return Done("panes");
}
