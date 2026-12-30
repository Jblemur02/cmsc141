#include "ab/Panes.h"
#include <array>

namespace ab
{
std::vector<Pane> WaterPanes(const World& w, float x0, float y0)
{
	// Grid points of the square and one row round it, so that both sides of a border come to the same answer.
	constexpr int n = kTileVerts - 1, wide = n + 3;
	struct Spot { float ground = 0.f, level = 0.f, z = 0.f; bool wet = false; };
	std::vector<Spot> spots(static_cast<size_t>(wide * wide));
	const auto Of = [&spots](int i, int j) -> Spot& { return spots[static_cast<size_t>((j + 1) * wide + i + 1)]; };
	const auto Rise = [](float level, float x, float y) { return level < 1.f ? kTideRise * World::TideShare(x, y) : 0.f; }; // the harbor also needs panes over ground that only the high tide covers
	const bool far = y0 >= kFarShore;
	for (int j = -1; j <= n + 1; ++j)
	{
		for (int i = -1; i <= n + 1; ++i)
		{
			const float x = x0 + static_cast<float>(i) * kGrid, y = y0 + static_cast<float>(j) * kGrid;
			Spot& s = Of(i, j);
			s.ground = w.MeshHeight(x, y);
			if (far) { s.level = World::WaterAt(x, y); s.wet = s.ground < s.level + Rise(s.level, x, y); }
		}
	}
	if (far)
	{
		for (int j = 0; j <= n; ++j)
		{
			for (int i = 0; i <= n; ++i)
			{
				Spot& s = Of(i, j);
				if (s.wet) { s.z = s.level; continue; }
				// The surface runs on level into the bank. Where there is no bank it dips into the ground.
				float next = -1e9f;
				for (int v = -1; v <= 1; ++v) { for (int u = -1; u <= 1; ++u) { const Spot& o = Of(i + u, j + v); if (o.wet) { next = std::max(next, o.level); } } }
				s.z = next > s.ground ? s.ground - 4.f : next;
			}
		}
	}
	std::array<std::array<float, 4>, static_cast<size_t>(n * n)> corner{};
	std::array<bool, static_cast<size_t>(n * n)> open{};
	for (int j = 0; j < n; ++j)
	{
		for (int i = 0; i < n; ++i)
		{
			const size_t k = static_cast<size_t>(j * n + i);
			const Spot* const c[4] = {&Of(i, j), &Of(i + 1, j), &Of(i, j + 1), &Of(i + 1, j + 1)};
			if (far) { for (size_t q = 0; q < 4; ++q) { corner[k][q] = c[q]->z; open[k] = open[k] || c[q]->wet; } continue; }
			// The first shore has the sea and four level pools with weirs between them, so there every pane is flat.
			const float x = x0 + (static_cast<float>(i) + 0.5f) * kGrid, y = y0 + (static_cast<float>(j) + 0.5f) * kGrid, level = World::WaterAt(x, y), most = level + Rise(level, x, y);
			corner[k].fill(level);
			open[k] = w.MeshHeight(x, y) < most + 40.f || std::min(std::min(c[0]->ground, c[1]->ground), std::min(c[2]->ground, c[3]->ground)) < most;
		}
	}
	std::vector<Pane> out;
	const auto Lay = [&](int i, int j, int size, const std::array<float, 4>& z)
	{
		Pane p;
		for (int q = 0; q < 4; ++q) { p.p[q] = {x0 + static_cast<float>(i + (q % 2) * size) * kGrid, y0 + static_cast<float>(j + (q / 2) * size) * kGrid, z[static_cast<size_t>(q)]}; }
		const float fall = std::max(std::max(z[0], z[1]), std::max(z[2], z[3])) - std::min(std::min(z[0], z[1]), std::min(z[2], z[3]));
		// Gentle water mirrors like a level one, so no edges show. Only a real drop is lit as what it is.
		if (fall > 40.f) { p.n = Norm({(z[0] - z[1] + z[2] - z[3]) * 0.5f, (z[0] - z[2] + z[1] - z[3]) * 0.5f, static_cast<float>(size) * kGrid}); }
		out.push_back(p);
	};
	for (int j = 0; j < n; j += 4)
	{
		for (int i = 0; i < n; i += 4)
		{
			const std::array<float, 4>& first = corner[static_cast<size_t>(j * n + i)];
			bool all = true;
			for (int q = 0; q < 16; ++q) { const size_t k = static_cast<size_t>((j + q / 4) * n + i + q % 4); all = all && open[k]; for (const float z : corner[k]) { all = all && z == first[0]; } }
			if (all) { Lay(i, j, 4, first); continue; }
			for (int q = 0; q < 16; ++q) { const size_t k = static_cast<size_t>((j + q / 4) * n + i + q % 4); if (open[k]) { Lay(i + q % 4, j + q / 4, 1, corner[k]); } }
		}
	}
	return out;
}
} // namespace ab
