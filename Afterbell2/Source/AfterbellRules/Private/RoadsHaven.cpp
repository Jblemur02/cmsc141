#include "ab/Roads.h"
#include <functional>
#include <queue>

// Where somebody hurt may be found, how he gets to a safe place from there, and the bare hooks beside the roads where a
// light can be hung for him. All of it is worked out from the map, like everything else about the roads.
namespace ab
{
namespace
{
constexpr float kLegs = 130.f * kM;          // how far he goes over open land at the end of a road
/** Room for a post, a box and a few people, on level ground and on nobody's way. */
bool Clearing(const World& w, Vec3& p, float yaw, Vec3& box)
{
	if (!Traffic::Stand(w, p) || std::fabs(p.z - w.MeshHeight(p.x, p.y)) > 30.f) { return false; }
	for (int k = 0; k < 10; ++k)
	{
		Vec3 q = p + YawDir(36.f * static_cast<float>(k)) * 260.f;
		if (!Traffic::Stand(w, q) || std::fabs(q.z - p.z) > 55.f || std::fabs(q.z - w.MeshHeight(q.x, q.y)) > 30.f) { return false; }
	}
	box = p + YawRight(yaw) * 170.f;
	return Traffic::Stand(w, box);
}
/** Whether something solid stands near enough to hide behind from the road. */
bool Shelter(const World& w, const Vec3& p)
{
	for (float r = 300.f; r < 1400.f; r += 200.f)
	{
		for (int k = 0; k < 16; ++k)
		{
			Vec3 q = p + YawDir(22.5f * static_cast<float>(k)) * r;
			if (!Traffic::Stand(w, q)) { continue; }
			const RayHit h = w.Ray(q + Vec3(0.f, 0.f, 95.f), p + Vec3(0.f, 0.f, 90.f));
			if (h.hit && h.dist < 250.f) { return true; }
		}
	}
	return false;
}
} // namespace

float Traffic::WayOver(const Vec3& from, const Vec3& to, std::vector<Vec3>& out) const
{
	out.clear();
	const auto Long = [&out] { float l = 0.f; for (size_t i = 0; i + 1 < out.size(); ++i) { l += Dist2D(out[i], out[i + 1]); } return std::max(l, 1.f); };
	if (Dist2D(from, to) < 50.f * kM && Thread(*world, from, to, 120.f, out)) { return Long(); }
	const int gate = Knot(to);
	if (!Route(from, gate, out)) { out.clear(); return 0.f; }
	// From where he lies to the road, and from the road to the door.
	std::vector<Vec3> leg;
	if (out.size() > 1 && !Walkable(*world, out[0], out[1]) && Dist2D(out[0], out[1]) < kLegs && Thread(*world, out[0], out[1], 120.f, leg)) { out.insert(out.begin() + 1, leg.begin() + 1, leg.end()); }
	if (Dist2D(out.back(), to) > 60.f)
	{
		if (Dist2D(out.back(), to) > kLegs || !Thread(*world, out.back(), to, 120.f, leg)) { out.clear(); return 0.f; }
		out.insert(out.end(), leg.begin() + 1, leg.end());
	}
	return Long();
}

void Traffic::PlanHavens(const World& w)
{
	havens.clear(); calls.assign(kRegions, {});
	if (knots.empty()) { return; }
	// How far it is by road to everywhere from the places that have been given a number.
	using Item = std::pair<float, int>;
	const auto Spread = [this](std::vector<float>& from)
	{
		std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
		for (size_t k = 0; k < from.size(); ++k) { if (from[k] < 1e17f) { open.push({from[k], static_cast<int>(k)}); } }
		while (!open.empty())
		{
			const auto [c, i] = open.top();
			open.pop();
			if (c > from[static_cast<size_t>(i)]) { continue; }
			for (const Link& l : links[static_cast<size_t>(i)]) { const float n = c + l.len; if (n < from[static_cast<size_t>(l.to)]) { from[static_cast<size_t>(l.to)] = n; open.push({n, l.to}); } }
		}
	};
	// To the nearest shrine that a road leads to.
	std::vector<float> cost(knots.size(), 1e18f);
	for (const Thing& t : w.things)
	{
		if (t.kind != ThingKind::Shrine) { continue; }
		const Vec3 door = t.pos + YawDir(t.yaw) * 260.f;
		const int k = Knot(door);
		const float d = Dist2D(knots[static_cast<size_t>(k)], door);
		std::vector<Vec3> leg;
		if (d > kLegs || (d > 60.f && !Thread(w, knots[static_cast<size_t>(k)], door, 120.f, leg)) || d >= cost[static_cast<size_t>(k)]) { continue; }
		cost[static_cast<size_t>(k)] = d;
	}
	Spread(cost);
	const auto Wide = [&](const Vec3& p, float camp, float foes, float ring)
	{
		for (const Outpost& o : w.outposts) { if (Dist2D(o.pos, p) < o.radius + camp) { return false; } }
		for (const Encounter& e : w.encounters) { if (Dist2D(e.pos, p) < foes) { return false; } }
		for (const Arena& a : w.arenas) { if (Dist2D(a.pos, p) < a.radius + ring) { return false; } }
		return true;
	};
	for (int r = 0; r < kRegions; ++r)
	{
		const Region region = static_cast<Region>(r);
		if (!Settled(w, region)) { continue; }
		const std::string id = GetRegion(region).id;
		// Somebody hurt does not get far, so he is found at most a few minutes from help.
		std::vector<Call>& mine = calls[static_cast<size_t>(r)];
		std::vector<int> there;
		const auto Seek = [&](const std::function<bool(size_t)>& fits, bool stone)
		{
			const size_t had = mine.size();
			for (size_t l = 0; l < lanes.size() && mine.size() < had + 3; ++l)
			{
				const Lane& q = lanes[l];
				if (q.region != region || q.ridge || q.loop) { continue; }
				size_t hint = 0;
				for (float s = 20.f * kM, last = -1e9f; s < q.Length() - 20.f * kM && mine.size() < had + 3; s += 10.f * kM)
				{
					if (s < last + 30.f * kM) { continue; }
					const Vec3 p = Along(q.way, q.at, s, hint);
					const int k = Knot(p);
					if (World::RegionAt(p) != region || Dist2D(knots[static_cast<size_t>(k)], p) > 15.f * kM || !fits(static_cast<size_t>(k)) || InRest(p, 15.f * kM) || !Wide(p, 65.f * kM, 85.f * kM, 40.f * kM) || (stone && !Shelter(w, p))) { continue; }
					mine.push_back({static_cast<int>(l), s, stone}); there.push_back(k); last = s;
				}
			}
		};
		const auto Within = [&](float most) { return [&cost, &there, most](size_t k) { return cost[k] > 110.f * kM && cost[k] <= most && std::count(there.begin(), there.end(), static_cast<int>(k)) == 0; }; };
		// Best where there is something to crawl behind.
		for (const float most : {260.f * kM, 420.f * kM}) { if (mine.size() < 2) { Seek(Within(most), true); } }
		for (const float most : {240.f * kM, 320.f * kM, 400.f * kM, 1100.f * kM}) { if (mine.size() < 2) { Seek(Within(most), false); } }
		// The light hangs where it saves those people most of the way, and not where they are found.
		std::vector<float> gain(knots.size(), 0.f), least(knots.size(), 1e18f);
		for (const int c : there)
		{
			std::vector<float> walk(knots.size(), 1e18f);
			walk[static_cast<size_t>(c)] = 0.f; Spread(walk);
			for (size_t k = 0; k < knots.size(); ++k) { gain[k] += std::max(0.f, cost[static_cast<size_t>(c)] - std::max(walk[k], 80.f * kM)); least[k] = std::min(least[k], walk[k]); }
		}
		std::vector<std::pair<float, int>> order;
		for (size_t k = 0; k < knots.size(); ++k) { if (World::RegionAt(knots[k]) == region && cost[k] > 90.f * kM && cost[k] < 900.f * kM && least[k] > 20.f * kM) { order.push_back({std::fabs(cost[k] - 200.f * kM) * 0.1f - gain[k] + (least[k] < 45.f * kM ? 1e7f : 0.f), static_cast<int>(k)}); } }
		std::sort(order.begin(), order.end());
		const size_t before = havens.size();
		float best = 0.f;
		for (size_t n = 0; n < order.size() && havens.size() == before; ++n)
		{
			const Vec3& at = knots[static_cast<size_t>(order[n].second)];
			if (!Wide(at, 60.f * kM, 60.f * kM, 40.f * kM) || InRest(at, 10.f * kM)) { continue; }
			for (int k = 0; k < 24; ++k)
			{
				const float turn = 45.f * static_cast<float>(k) + 11.f * static_cast<float>(k / 8);
				Haven h;
				h.id = "haven-" + id; h.region = region; h.pos = at + YawDir(turn) * ((7.f + 2.f * static_cast<float>(k / 8)) * kM); h.yaw = turn + 180.f;
				h.pos.z = w.MeshHeight(h.pos.x, h.pos.y);
				if (World::RegionAt(h.pos) != region || !Clearing(w, h.pos, h.yaw, h.box) || !Walkable(w, at, h.pos + YawDir(h.yaw) * 150.f)) { continue; }
				if (std::any_of(w.things.begin(), w.things.end(), [&h](const Thing& t) { return Dist2D(t.pos, h.pos) < 14.f * kM; }) || std::any_of(clues.begin(), clues.end(), [&h](const Clue& c) { return Dist2D(c.pos, h.pos) < 14.f * kM; })) { continue; }
				havens.push_back(h); best = gain[static_cast<size_t>(order[n].second)];
				break;
			}
		}
		// Where it saves nobody anything yet, there are others further out whom it does.
		if (havens.size() > before && best <= 0.f)
		{
			std::vector<float> walk(knots.size(), 1e18f);
			walk[static_cast<size_t>(Knot(havens.back().pos))] = 0.f; Spread(walk);
			Seek([&](size_t k) { return walk[k] > 45.f * kM && walk[k] < 260.f * kM && cost[k] > walk[k] + 30.f * kM && cost[k] < 1100.f * kM; }, false);
		}
		Party p;
		p.id = id + "-wounded"; p.band = Band::Wounded; p.region = region;
		parties.push_back(p);
	}
}

/** Somebody hurt is out every second night, in half of the regions at a time, and never twice running in the same place. */
void Traffic::Waylay(Party& p, Rng& dice) const
{
	const std::vector<Call>& from = calls[static_cast<size_t>(p.region)];
	p.on = !from.empty();
	if (!p.on) { return; }
	const Call& c = from[(static_cast<size_t>(std::max(night, 0)) / 2u + static_cast<size_t>(dice.I(2))) % from.size()];
	p.lane = c.lane; p.at = c.at; p.way = 1; p.duty = (night + static_cast<int>(p.region)) % 2 == 0 ? Duty::Halt : Duty::Gone;
	Vec3 dir;
	p.pos = Spot(p, p.at, &dir); p.yaw = DirYaw(dir);
}
} // namespace ab
