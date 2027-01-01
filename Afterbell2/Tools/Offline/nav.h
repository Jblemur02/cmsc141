#pragma once
// A* over standable ground, using the same collision model as the walker. No jumping, climbing or swimming.
#include "ab/World.h"
#include <cstdint>
#include <queue>
#include <unordered_map>
#include <vector>

struct Nav
{
	const ab::World& w;
	float cell = 100.f;
	float rise = 0.92f;        // the steepest way it takes. A walker slides on some of what this allows; 0.6 is safe for him
	int expanded = 0;
	ab::Vec3 best;             // closest point reached, for failure reports
	float bestDist = 1e9f;

	struct Node { ab::Vec3 pos; int64_t from; float g; bool done; };
	static int64_t Key(int x, int y, int z) { return (static_cast<int64_t>(x + 4096 * 4) << 40) ^ (static_cast<int64_t>(y + 4096 * 4) << 16) ^ static_cast<int64_t>(z + 512); }

	bool Next(const ab::Vec3& p, int dx, int dy, ab::Vec3& out) const
	{
		using namespace ab;
		const float cx = (std::round(p.x / cell) + static_cast<float>(dx)) * cell, cy = (std::round(p.y / cell) + static_cast<float>(dy)) * cell;
		const float z = w.Ground({cx, cy, p.z + 78.f}, 330.f);
		if (z < -1e8f || z < World::WaterAt(cx, cy) - 100.f) { return false; }
		const float run = cell * (dx && dy ? 1.414f : 1.f);
		if (z - p.z > std::max(48.f, run * rise)) { return false; }
		out = {cx, cy, z};
		if (!w.Free(out + Vec3(0.f, 0.f, 30.f), 28.f, 148.f)) { return false; }
		// Nothing thin between the two cells.
		return !w.Ray(p + Vec3(0.f, 0.f, 88.f), out + Vec3(0.f, 0.f, 88.f)).hit;
	}
	bool Path(const ab::Vec3& a, const ab::Vec3& b, std::vector<ab::Vec3>& out, float reach = 170.f, int limit = 900000)
	{
		using namespace ab;
		std::unordered_map<int64_t, Node> nodes;
		using Item = std::pair<float, int64_t>;
		std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
		const auto K = [this](const Vec3& p) { return Key(static_cast<int>(std::round(p.x / cell)), static_cast<int>(std::round(p.y / cell)), static_cast<int>(std::floor(p.z / 150.f))); };
		Vec3 s = a;
		s.z = w.Ground(a + Vec3(0.f, 0.f, 60.f), 900.f);
		nodes[K(s)] = {s, 0, 0.f, false};
		open.push({Dist(s, b), K(s)});
		expanded = 0; bestDist = 1e9f;
		while (!open.empty() && expanded < limit)
		{
			const int64_t k = open.top().second;
			open.pop();
			Node& n = nodes[k];
			if (n.done) { continue; }
			n.done = true;
			++expanded;
			const Vec3 p = n.pos;
			const float g = n.g, d = Dist(p, b);
			if (d < bestDist) { bestDist = d; best = p; }
			if (Dist2D(p, b) < reach && std::fabs(p.z - b.z) < 130.f)
			{
				out.clear();
				for (int64_t i = k; i != 0; i = nodes[i].from) { out.push_back(nodes[i].pos); if (nodes[i].from == i) { break; } }
				std::reverse(out.begin(), out.end());
				return true;
			}
			for (int i = 0; i < 9; ++i)
			{
				const int dx = i % 3 - 1, dy = i / 3 - 1;
				Vec3 q;
				if ((!dx && !dy) || !Next(p, dx, dy, q)) { continue; }
				const int64_t qk = K(q);
				const float ng = g + Dist(p, q) + std::max(0.f, p.z - q.z - 100.f);
				const auto it = nodes.find(qk);
				if (it != nodes.end() && it->second.g <= ng) { continue; }
				nodes[qk] = {q, k, ng, false};
				open.push({ng + Dist(q, b) * 1.4f, qk});
			}
		}
		return false;
	}
};

/** The closest point on any drawn road. Every road can be walked from every other, so a way across a country may begin there. */
inline ab::Vec3 NearestRoad(const ab::World& w, const ab::Vec3& p)
{
	using namespace ab;
	Vec3 at = p;
	float best = 1e12f;
	for (const std::vector<Vec3>& road : w.roads)
	{
		for (size_t i = 0; i + 1 < road.size(); ++i)
		{
			const Vec3 a = Flat(road[i]), d = Flat(road[i + 1]) - a, q = a + d * Clamp01(Dot(Flat(p) - a, d) / std::max(Dot(d, d), 1.f));
			const float l = Dist2D(q, p);
			if (l < best && World::WaterAt(q.x, q.y) < World::Height(q.x, q.y) + 60.f) { best = l; at = OnLand(q.x / kM, q.y / kM); }
		}
	}
	return at;
}
