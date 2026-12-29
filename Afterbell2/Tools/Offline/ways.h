#pragma once
// Follows roads and walks over the exact collision model, the way a rider, a cart or somebody on foot would.
#include "ab/World.h"
#include <cstdio>
#include <string>
#include <vector>

/** Everything that quests can put up stands at the same time, so a way that is clear now is clear on every day of the story. */
inline void ShowAll(ab::World& w) { for (int i = 0; i < ab::kLayers; ++i) { w.SetLayer(static_cast<ab::Layer>(i), true); } }

/**
 * Takes a cart along a road and returns the places where it gets stuck. A cart, a horse with a rider or two men side by side need 2.4 m of free width
 * and 2.2 m of height. They may use the middle five metres and move over by 40 cm for every half metre, so a free lane must lead on to the next one.
 * With `deck` the way runs over a bridge and the ground is looked for under the last step instead of on the land.
 */
inline std::vector<ab::Vec3> Stuck(const ab::World& w, const std::vector<ab::Vec3>& road, bool deck = false)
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
				if (g > -1e8f && w.Free({q.x, q.y, g + 55.f}, 62.f, 165.f) && (j == 0 || std::fabs(g - before[o]) < 45.f)) { open |= 1u << o; }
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
