#pragma once
// Follows roads and walks over the exact collision model, the way a rider, a cart or somebody on foot would.
#include "ab/World.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

/** Everything that quests can put up stands at the same time, so a way that is clear now is clear on every day of the story. */
inline void ShowAll(ab::World& w) { for (int i = 0; i < ab::kLayers; ++i) { w.SetLayer(static_cast<ab::Layer>(i), true); } }

/** Everything that is drawn on the layers that are on, whether or not one can bump into it: the collision model knows nothing of ropes, sacks and snowdrifts. Leaves and water do not count. */
struct Drawn
{
	std::unordered_map<int, std::vector<const ab::Placement*>> cells;
	static int Key(const ab::Vec3& p) { return static_cast<int>(std::floor(p.x / 1000.f)) * 4096 + static_cast<int>(std::floor(p.y / 1000.f)); }

	explicit Drawn(const ab::World& w)
	{
		using namespace ab;
		for (const Placement& p : w.items)
		{
			if (!w.layers.test(static_cast<size_t>(p.layer))) { continue; }
			const KitMesh& k = GetPiece(p.piece);
			const float r = std::max({-k.lo.x, k.hi.x, -k.lo.y, k.hi.y}) * 1.42f * std::max(p.scale.x, p.scale.y) + 100.f;
			for (float x = std::floor((p.pos.x - r) / 1000.f); x <= std::floor((p.pos.x + r) / 1000.f); x += 1.f)
			{
				for (float y = std::floor((p.pos.y - r) / 1000.f); y <= std::floor((p.pos.y + r) / 1000.f); y += 1.f) { cells[Key(Vec3(x + 0.5f, y + 0.5f, 0.f) * 1000.f)].push_back(&p); }
			}
		}
	}
	/** The piece that reaches into an upright body between `lo` and `hi` over its feet, or nothing. */
	const char* Touch(const ab::Vec3& feet, float wide, float lo, float hi) const
	{
		using namespace ab;
		const auto cell = cells.find(Key(feet));
		if (cell == cells.end()) { return nullptr; }
		for (const Placement* p : cell->second)
		{
			const KitMesh& k = GetPiece(p->piece);
			const Vec3 d = feet - p->pos, at(Dot(d, YawDir(p->yaw)) / p->scale.x, Dot(d, YawRight(p->yaw)) / p->scale.y, d.z / p->scale.z);
			const Vec3 a = at + Vec3(-wide, -wide, lo), b = at + Vec3(wide, wide, hi);
			if (a.x > k.hi.x || b.x < k.lo.x || a.y > k.hi.y || b.y < k.lo.y || a.z > k.hi.z || b.z < k.lo.z) { continue; }
			for (const MeshPart& m : k.parts)
			{
				if (m.mat == Mat::Leaf || GetMat(m.mat).pattern == Pattern::Foliage || GetMat(m.mat).pattern == Pattern::Water) { continue; }
				for (size_t i = 0; i + 2 < m.idx.size(); i += 3)
				{
					const Vec3 &u = m.pos[m.idx[i]], &v = m.pos[m.idx[i + 1]], &t = m.pos[m.idx[i + 2]];
					if (std::min({u.x, v.x, t.x}) > b.x || std::max({u.x, v.x, t.x}) < a.x || std::min({u.y, v.y, t.y}) > b.y || std::max({u.y, v.y, t.y}) < a.y || std::min({u.z, v.z, t.z}) > b.z || std::max({u.z, v.z, t.z}) < a.z) { continue; }
					// Points spread over the triangle, close enough together that none can slip past a body.
					const int n = std::min(40, 1 + static_cast<int>(std::max({Dist(u, v), Dist(v, t), Dist(u, t)}) / 10.f));
					for (int q = 0; q <= n; ++q)
					{
						for (int r = 0; q + r <= n; ++r)
						{
							const Vec3 x = u + (v - u) * (static_cast<float>(q) / static_cast<float>(n)) + (t - u) * (static_cast<float>(r) / static_cast<float>(n));
							if (Len2D(x - at) < wide && x.z > a.z && x.z < b.z) { return k.id; }
						}
					}
				}
			}
		}
		return nullptr;
	}
	/** What a person or an animal walks through on its way, or nothing. */
	std::string Through(const ab::World& w, const ab::Thing& t) const
	{
		using namespace ab;
		const Vec3 from = t.path.size() > 1 ? t.path[0] : t.pos, to = t.path.size() > 1 ? t.path[1] : t.pos;
		const bool small = t.look == 20 || t.look == 22;
		const int n = std::max(1, static_cast<int>(Dist2D(from, to) / 15.f));
		char s[160];
		for (int k = 0; k <= n; ++k)
		{
			const Vec3 q = Mix(from, to, static_cast<float>(k) / static_cast<float>(n));
			const float g = w.Ground({q.x, q.y, std::max(q.z, World::Height(q.x, q.y)) + 160.f}, 500.f);
			if (const char* id = Touch({q.x, q.y, g}, small ? 8.f : 16.f, small ? 14.f : 40.f, small ? 26.f : 160.f)) { std::snprintf(s, sizeof(s), "walks through a %s at (%.1f, %.1f) m", id, q.x / 100.f, q.y / 100.f); return s; }
		}
		return {};
	}
};

/**
 * Takes a cart along a road and returns the places where it gets stuck. A cart, a horse with a rider or two men side by side need 2.4 m of free width
 * and 2.2 m of height. They may use the middle five metres and move over by 40 cm for every half metre, so a free lane must lead on to the next one.
 * With `deck` the way runs over a bridge and the ground is looked for under the last step instead of on the land. With `drawn` nothing that is only drawn may lie in the lane either.
 */
inline std::vector<ab::Vec3> Stuck(const ab::World& w, const std::vector<ab::Vec3>& road, bool deck = false, const Drawn* drawn = nullptr)
{
	using namespace ab;
	constexpr int kLanes = 11, kWide = 4;
	std::vector<Vec3> out;
	float before[kLanes] = {}, mid = 0.f;
	for (size_t i = 0; i + 1 < road.size(); ++i)
	{
		const int n = std::max(1, static_cast<int>(Dist2D(road[i], road[i + 1]) / 50.f));
		const Vec3 across = YawRight(DirYaw(road[i + 1] - road[i]));
		unsigned at = 255u;
		for (int j = 0; j <= n; ++j)
		{
			const Vec3 p = Mix(road[i], road[i + 1], static_cast<float>(j) / static_cast<float>(n));
			unsigned open = 0u;
			for (int o = 0; o < kLanes; ++o)
			{
				const Vec3 q = p + across * (40.f * static_cast<float>(o - kLanes / 2));
				const float g = w.Ground({q.x, q.y, (deck && j > 0 ? mid : World::Height(q.x, q.y)) + 170.f}, 600.f);
				if (g > -1e8f && w.Free({q.x, q.y, g + 55.f}, 62.f, 165.f) && (j == 0 || std::fabs(g - before[o]) < 45.f) && !(drawn && drawn->Touch({q.x, q.y, g}, 60.f, 40.f, 215.f))) { open |= 1u << o; }
				before[o] = g;
			}
			mid = before[kLanes / 2];
			unsigned cart = 0u;
			for (int s = 0; s + kWide <= kLanes; ++s) { if (((open >> s) & 15u) == 15u) { cart |= 1u << s; } }
			at = (at | at << 1 | at >> 1) & cart;
			if (at == 0u) { out.push_back({p.x, p.y, before[kLanes / 2]}); at = 255u; }
		}
	}
	return out;
}

/** What is wrong with the way of a person or an animal, or nothing. Nobody climbs a step above the shin, passes through a wall or a lamp, or stands in water above the knee, at either tide. */
inline std::string Trouble(const ab::World& w, const ab::Thing& t)
{
	using namespace ab;
	const Vec3 from = t.path.size() > 1 ? t.path[0] : t.pos, to = t.path.size() > 1 ? t.path[1] : t.pos;
	const bool deer = t.look == 21, small = t.look == 20 || t.look == 22;
	const float wide = deer ? 45.f : small ? 20.f : 30.f, tall = deer ? 115.f : small ? 30.f : 144.f, shin = 34.f;
	const int n = std::max(1, static_cast<int>(Dist2D(from, to) / 20.f));
	float last = 0.f;
	char s[160];
	for (int k = 0; k <= n; ++k)
	{
		// The same question the game asks for the ground under them.
		const Vec3 q = Mix(from, to, static_cast<float>(k) / static_cast<float>(n));
		const float g = w.Ground({q.x, q.y, std::max(q.z, World::Height(q.x, q.y)) + 160.f}, 500.f), low = World::WaterAt(q.x, q.y), high = low + kTideRise * World::TideShare(q.x, q.y);
		const char* what = g < -1e8f ? "has no ground" : g < low ? "stands in the water" : g < high - 45.f ? "is drowned by the tide" : !w.Free({q.x, q.y, g + shin}, wide, tall) ? "walks through something"
			: k > 0 && std::fabs(g - last) > shin ? "jumps up a step" : nullptr;
		if (what) { std::snprintf(s, sizeof(s), "%s at (%.1f, %.1f) m", what, q.x / 100.f, q.y / 100.f); return s; }
		last = g;
	}
	return {};
}
