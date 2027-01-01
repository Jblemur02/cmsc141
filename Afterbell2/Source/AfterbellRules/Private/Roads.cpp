#include "ab/Roads.h"
#include <queue>

// Who travels, and by which way. Everything here is worked out from the map by rule, so a region that is added later
// gets its patrols, dens and merchants without anybody placing them.
namespace ab
{
namespace
{
constexpr float kPace = 5.f * kM;            // between two points of a way
constexpr float kReach = 380.f * kM;         // how far a camp's patrols go
constexpr float kRestRoom = 100.f * kM;      // round a shrine
constexpr float kWatchRoom = 45.f * kM;      // round the beat of a street watch
constexpr float kWidth = 40.f, kTall = 120.f, kFoot = 50.f;   // the space a walker needs

/** Nobody makes his way or his den so close to the end of the map. */
bool AtEdge(const Vec3& p) { constexpr float rim = 148.f * kM; return p.x < kMapSouth + rim || p.x > kMapNorth - rim || p.y < kMapWest + rim || p.y > kMapEast - rim; }
/** The one place in each region where something happens tonight. */
bool Happening(const Party& p) { return p.id.size() > 6 && p.id.compare(p.id.size() - 6, 6, "-event") == 0; }
uint32_t Dice(int a, int b, int c) { return static_cast<uint32_t>(Hash2(a * 7 + c, b * 13 + 5, 4021u) * 16000000.f) + static_cast<uint32_t>(c); }
} // namespace

const BandDef& GetBand(Band b)
{
	static const BandDef defs[kBands] = {
		{"patrol", "a patrol", "Walking the road", 135.f, true, false, true},
		{"scouts", "scouts", "Looking for tracks", 165.f, true, false, false},
		{"courier", "a courier", "Riding with orders", 430.f, true, false, false},
		{"archers", "archers", "Watching the high ground", 125.f, true, false, false},
		{"escort", "a guarded cart", "Bringing up stores", 115.f, true, false, true},
		{"guns", "a gun party", "Closing the road", 120.f, true, false, true},
		{"ambush", "robbers", "Waiting beside the road", 120.f, true, false, false},
		{"pack", "a pack", "Hunting", 190.f, true, true, false},
		{"wisps", "restless spirits", "Circling a grave", 85.f, true, true, false},
		{"hunter", "a hunter", "Keeping a territory", 120.f, true, false, false},
		{"relief", "a search party", "Looking for the stranger", 260.f, true, false, true},
		{"merchant", "a merchant", "Selling along the road", 125.f, false, false, true},
		{"caravan", "a caravan", "Going to market", 110.f, false, false, false},
		{"traveller", "a traveler", "Going home", 120.f, false, false, false},
		{"walkers", "farmers", "Going to the fields", 120.f, false, false, true},
		{"wounded", "somebody hurt", "Looking for a safe place", 120.f, false, false, false}};
	return defs[static_cast<int>(b)];
}

void Traffic::Measure(const std::vector<Vec3>& way, std::vector<float>& at)
{
	at.assign(way.size(), 0.f);
	for (size_t i = 1; i < way.size(); ++i) { at[i] = at[i - 1] + Dist2D(way[i - 1], way[i]); }
}
Vec3 Traffic::Along(const std::vector<Vec3>& way, const std::vector<float>& at, float s, size_t& hint, Vec3* dir)
{
	if (way.empty()) { return {}; }
	if (way.size() == 1) { return way[0]; }
	hint = std::min(hint, way.size() - 2);
	while (hint + 2 < way.size() && s > at[hint + 1]) { ++hint; }
	while (hint > 0 && s < at[hint]) { --hint; }
	if (dir) { *dir = Norm(Flat(way[hint + 1] - way[hint])); }
	return Mix(way[hint], way[hint + 1], Clamp01((s - at[hint]) / std::max(at[hint + 1] - at[hint], 1.f)));
}
Vec3 Traffic::Spot(const Party& p, float at, Vec3* dir) const
{
	size_t hint = p.hint;
	if (!p.trail.empty()) { return Along(p.trail, p.trailAt, at, hint, dir); }
	if (p.lane < 0) { return p.pos; }
	const Lane& l = lanes[static_cast<size_t>(p.lane)];
	const float len = std::max(l.Length(), 1.f);
	if (l.loop) { at = std::fmod(std::fmod(at, len) + len, len); }
	return Along(l.way, l.at, at, hint, dir);
}
int Traffic::Find(const std::string& id) const
{
	for (size_t i = 0; i < parties.size(); ++i) { if (parties[i].id == id) { return static_cast<int>(i); } }
	return -1;
}
bool Traffic::Settled(const World& w, Region r) { return std::any_of(w.things.begin(), w.things.end(), [r](const Thing& t) { return t.region == r; }); }
bool Traffic::InRest(const Vec3& p, float more) const
{
	return std::any_of(rests.begin(), rests.end(), [&](const Rest& r) { return Dist2D(r.pos, p) < r.radius + more; });
}

// ---- Feet on the ground ----

bool Traffic::Stand(const World& w, Vec3& p)
{
	const float z = w.Ground({p.x, p.y, std::max(p.z, w.MeshHeight(p.x, p.y)) + 130.f}, 500.f);
	if (z < -1e8f || z < World::WaterAt(p.x, p.y) - 20.f) { return false; }
	p.z = z;
	return w.Free(p + Vec3(0.f, 0.f, kFoot), kWidth, kTall);
}
bool Traffic::Walkable(const World& w, const Vec3& a, const Vec3& b)
{
	const float len = Dist2D(a, b);
	const int n = std::max(1, static_cast<int>(len / 100.f + 0.5f));
	float last = a.z;
	for (int i = 1; i <= n; ++i)
	{
		Vec3 p = Mix(a, b, static_cast<float>(i) / static_cast<float>(n));
		p.z = w.Ground({p.x, p.y, last + 75.f}, 260.f);
		if (p.z < -1e8f || std::fabs(p.z - last) > 78.f || p.z < World::WaterAt(p.x, p.y) - 20.f || !w.Free(p + Vec3(0.f, 0.f, kFoot), kWidth, kTall)) { return false; }
		last = p.z;
	}
	return std::fabs(last - b.z) < 60.f;
}

namespace
{
/** Follows a rough line and steps aside where something stands on it. Stops where nobody could go on. Returns the share that worked. */
float Comb(const World& w, const std::vector<Vec3>& line, float room, std::vector<Vec3>& out)
{
	std::vector<float> at;
	Traffic::Measure(line, at);
	out.clear();
	if (line.size() < 2 || at.back() < 1.f) { return 0.f; }
	size_t hint = 0;
	float before = 0.f, s = 0.f;
	int missed = 0;
	const int n = static_cast<int>(room / 120.f);
	for (int k = 0;; ++k)
	{
		s = std::min(static_cast<float>(k) * kPace, at.back());
		Vec3 dir;
		const Vec3 mid = Traffic::Along(line, at, s, hint, &dir), side(-dir.y, dir.x, 0.f);
		Vec3 best;
		float bestOff = 0.f, low = 1e9f;
		std::vector<std::pair<float, float>> tries;
		for (int i = -n; i <= n; ++i) { const float o = static_cast<float>(i) * 120.f; tries.push_back({std::fabs(o) * 0.45f + std::fabs(o - before) * 0.55f, o}); }
		std::sort(tries.begin(), tries.end());
		for (const auto& [score, o] : tries)
		{
			Vec3 p = mid + side * o;
			if (!Traffic::Stand(w, p) || (!out.empty() && !Traffic::Walkable(w, out.back(), p))) { continue; }
			best = p; bestOff = o; low = score;
			break;
		}
		if (low < 1e8f) { out.push_back(best); before = bestOff; missed = 0; }
		else if (out.empty() || ++missed > 3) { break; }
		if (s >= at.back()) { return missed > 0 ? 0.99f : 1.f; }
	}
	return s / at.back();
}
} // namespace

bool Traffic::Thread(const World& w, const Vec3& from, const Vec3& to, float cell, std::vector<Vec3>& out)
{
	if (Comb(w, {from, to}, 240.f, out) >= 1.f) { return true; }
	// A small search over standing places. Each one is tried once.
	const float span = Dist2D(from, to) + 3000.f;
	const int n = std::min(static_cast<int>(span / cell), 60), wide = 2 * n + 1;
	const Vec3 mid = Mix(from, to, 0.5f);
	const auto Id = [&](const Vec3& p) { const int x = static_cast<int>(std::lround((p.x - mid.x) / cell)) + n, y = static_cast<int>(std::lround((p.y - mid.y) / cell)) + n; return x < 0 || y < 0 || x >= wide || y >= wide ? -1 : y * wide + x; };
	std::vector<float> cost(static_cast<size_t>(wide * wide), 1e9f), high(cost.size(), -2e9f);
	std::vector<int> back(cost.size(), -1);
	using Item = std::pair<float, int>;
	std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
	const int a = Id(from), b = Id(to);
	if (a < 0 || b < 0) { return false; }
	cost[static_cast<size_t>(a)] = 0.f; high[static_cast<size_t>(a)] = from.z;
	open.push({0.f, a});
	const auto At = [&](int i) { return Vec3(mid.x + static_cast<float>(i % wide - n) * cell, mid.y + static_cast<float>(i / wide - n) * cell, high[static_cast<size_t>(i)]); };
	while (!open.empty())
	{
		const auto [f, i] = open.top();
		open.pop();
		if (i == b) { break; }
		const Vec3 p = At(i);
		for (int k = 0; k < 8; ++k)
		{
			static const int dx[8] = {1, 1, 0, -1, -1, -1, 0, 1}, dy[8] = {0, 1, 1, 1, 0, -1, -1, -1};
			const int x = i % wide + dx[k], y = i / wide + dy[k];
			if (x < 0 || y < 0 || x >= wide || y >= wide) { continue; }
			const size_t j = static_cast<size_t>(y * wide + x);
			const float step = (k % 2 ? 1.4142f : 1.f) * cell, c = cost[static_cast<size_t>(i)] + step;
			if (c >= cost[j]) { continue; }
			if (high[j] < -1.5e9f)
			{
				Vec3 q(mid.x + static_cast<float>(x - n) * cell, mid.y + static_cast<float>(y - n) * cell, 0.f);
				q.z = w.Ground({q.x, q.y, p.z + 130.f}, 420.f);
				high[j] = q.z > -1e8f && q.z > World::WaterAt(q.x, q.y) - 20.f && w.Free(q + Vec3(0.f, 0.f, kFoot), kWidth, kTall) ? q.z : -1e9f;
			}
			if (high[j] < -1e8f || std::fabs(high[j] - p.z) > step * 0.62f) { continue; }
			cost[j] = c; back[j] = i;
			open.push({c + Dist2D(At(static_cast<int>(j)), to), static_cast<int>(j)});
		}
	}
	if (cost[static_cast<size_t>(b)] > 1e8f) { return false; }
	out.clear();
	for (int i = b; i != a && i >= 0; i = back[static_cast<size_t>(i)]) { out.push_back(At(i)); }
	out.push_back(from);
	std::reverse(out.begin(), out.end());
	return true;
}

// ---- The network ----

int Traffic::Knot(const Vec3& p) const
{
	int best = -1;
	float low = 1e18f;
	for (size_t i = 0; i < knots.size(); ++i) { const Vec3 d = knots[i] - p; const float s = d.x * d.x + d.y * d.y + d.z * d.z * 4.f; if (s < low) { low = s; best = static_cast<int>(i); } }
	return best;
}

void Traffic::Survey(const World& w)
{
	knots.clear(); links.clear(); gates.clear();
	const auto Join = [this](int a, int b) { const float d = Dist2D(knots[static_cast<size_t>(a)], knots[static_cast<size_t>(b)]); links[static_cast<size_t>(a)].push_back({b, d}); links[static_cast<size_t>(b)].push_back({a, d}); };
	std::vector<std::pair<int, size_t>> ends;
	for (size_t r = 0; r < w.roads.size(); ++r)
	{
		// A road can be cut by a gap, a fallen bridge or a heap of stones. Then it goes on behind it.
		std::vector<Vec3> rest = w.roads[r];
		while (rest.size() > 1)
		{
			std::vector<Vec3> good;
			std::vector<float> at;
			Measure(rest, at);
			const float share = Comb(w, rest, 480.f, good);
			const int first = static_cast<int>(knots.size());
			if (good.size() > 1)
			{
				for (const Vec3& p : good) { knots.push_back(p); links.push_back({}); if (static_cast<int>(knots.size()) - 1 > first) { Join(static_cast<int>(knots.size()) - 2, static_cast<int>(knots.size()) - 1); } }
				ends.push_back({first, r}); ends.push_back({static_cast<int>(knots.size()) - 1, r});
			}
			if (share >= 0.99f) { break; }
			const float from = share * at.back() + 10.f * kM;
			if (from > at.back() - 20.f * kM) { break; }
			size_t hint = 0;
			std::vector<Vec3> next{Along(rest, at, from, hint)};
			for (size_t i = 0; i < rest.size(); ++i) { if (at[i] > from + 1.f) { next.push_back(rest[i]); } }
			rest.swap(next);
		}
	}
	for (const auto& [i, r] : ends)
	{
		// Roads that share a corner are one network.
		int best = -1;
		float low = 45.f * kM;
		for (size_t k = 0; k < knots.size(); ++k)
		{
			const int at = static_cast<int>(k);
			if (std::abs(at - i) < 12 || std::any_of(links[static_cast<size_t>(i)].begin(), links[static_cast<size_t>(i)].end(), [at](const Link& l) { return l.to == at; })) { continue; }
			const float d = Dist2D(knots[k], knots[static_cast<size_t>(i)]);
			if (d < low && (d < 3.f * kM || Walkable(w, knots[static_cast<size_t>(i)], knots[k]))) { low = d; best = at; }
		}
		if (best >= 0) { Join(i, best); }
	}
	for (const Outpost& o : w.outposts) { gates.push_back(knots.empty() || o.road.empty() ? -1 : Knot(o.road[0])); }
}

bool Traffic::WayTo(const Vec3& from, int camp, std::vector<Vec3>& out) const
{
	out.clear();
	if (camp < 0 || camp >= static_cast<int>(gates.size()) || gates[static_cast<size_t>(camp)] < 0 || !Route(from, gates[static_cast<size_t>(camp)], out)) { return false; }
	const Outpost& o = world->outposts[static_cast<size_t>(camp)];
	for (size_t i = 0; i < o.road.size() && i < 2; ++i) { out.push_back(o.road[i]); }
	return out.size() > 1;
}

/** From knot to knot, the shortest way there is. */
bool Traffic::Route(const Vec3& from, int b, std::vector<Vec3>& out) const
{
	const int a = Knot(from);
	if (a < 0 || b < 0) { return false; }
	std::vector<float> cost(knots.size(), 1e18f);
	std::vector<int> back(knots.size(), -1);
	using Item = std::pair<float, int>;
	std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
	cost[static_cast<size_t>(b)] = 0.f;
	open.push({0.f, b});
	while (!open.empty())
	{
		const auto [c, i] = open.top();
		open.pop();
		if (i == a) { break; }
		if (c > cost[static_cast<size_t>(i)]) { continue; }
		for (const Link& l : links[static_cast<size_t>(i)])
		{
			// They go round a shrine when there is another way.
			const float n = c + l.len * (InRest(knots[static_cast<size_t>(l.to)]) ? 5.f : 1.f);
			if (n < cost[static_cast<size_t>(l.to)]) { cost[static_cast<size_t>(l.to)] = n; back[static_cast<size_t>(l.to)] = i; open.push({n, l.to}); }
		}
	}
	if (cost[static_cast<size_t>(a)] > 1e17f) { return false; }
	out.push_back(from);
	for (int i = a; i >= 0; i = back[static_cast<size_t>(i)]) { if (Dist2D(out.back(), knots[static_cast<size_t>(i)]) > 60.f) { out.push_back(knots[static_cast<size_t>(i)]); } }
	return true;
}

int Traffic::NearestCamp(const Vec3& from, const std::set<std::string>& freed, float* gap) const
{
	if (knots.empty()) { return -1; }
	std::vector<float> cost(knots.size(), 1e18f);
	using Item = std::pair<float, int>;
	std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
	const int a = Knot(from);
	cost[static_cast<size_t>(a)] = 0.f;
	open.push({0.f, a});
	while (!open.empty())
	{
		const auto [c, i] = open.top();
		open.pop();
		if (c > cost[static_cast<size_t>(i)]) { continue; }
		for (size_t g = 0; g < gates.size(); ++g) { if (gates[g] == i && !freed.count(world->outposts[g].id)) { if (gap) { *gap = c; } return static_cast<int>(g); } }
		for (const Link& l : links[static_cast<size_t>(i)]) { const float n = c + l.len; if (n < cost[static_cast<size_t>(l.to)]) { cost[static_cast<size_t>(l.to)] = n; open.push({n, l.to}); } }
	}
	return -1;
}

// ---- Ways ----

int Traffic::AddLane(const std::string& id, Region r, int camp, bool ridge, bool loop, std::vector<Vec3> way)
{
	Lane l;
	l.id = id; l.region = r; l.camp = camp; l.ridge = ridge; l.loop = loop;
	if (loop && !way.empty()) { way.push_back(way.front()); }
	l.way = std::move(way);
	Measure(l.way, l.at);
	lanes.push_back(std::move(l));
	return static_cast<int>(lanes.size()) - 1;
}

/** Open country, away from roads, people and places that belong to someone. */
bool Traffic::Wild(const World& w, const Vec3& p, float room) const
{
	if (AtEdge(p) || InRest(p, room * 0.4f)) { return false; }
	for (const Outpost& o : w.outposts) { if (Dist2D(o.pos, p) < o.radius + room) { return false; } }
	for (const Arena& a : w.arenas) { if (Dist2D(a.pos, p) < a.radius + room * 0.6f) { return false; } }
	for (const Encounter& e : w.encounters) { if (Dist2D(e.pos, p) < room) { return false; } }
	for (const Thing& t : w.things) { if ((t.kind == ThingKind::Resident || t.kind == ThingKind::RegionBell || t.kind == ThingKind::TrialStone) && t.look < 20 && Dist2D(t.pos, p) < room) { return false; } }
	float road = 1e9f;
	for (const Vec3& k : knots) { road = std::min(road, Dist2D(k, p)); }
	return road > room && (knots.empty() || road < room * 3.f);      // near enough to be met, far enough to be left alone
}

bool Traffic::Loop(const World& w, const Vec3& centre, float radius, std::vector<Vec3>& out) const
{
	std::vector<Vec3> ring;
	for (int i = 0; i <= 14; ++i)
	{
		const float a = 360.f * static_cast<float>(i % 14) / 14.f;
		const Vec3 p = centre + YawDir(a) * (radius * (0.8f + 0.4f * Hash2(static_cast<int>(centre.x * 0.01f) + i % 14, static_cast<int>(centre.y * 0.01f), 77u)));
		ring.push_back({p.x, p.y, w.MeshHeight(p.x, p.y)});
	}
	if (Comb(w, ring, 480.f, out) < 1.f || out.size() < 6 || !Walkable(w, out.back(), out.front())) { return false; }
	return true;
}

/** A way out over open land that ends on high ground. */
bool Traffic::Ridge(const World& w, const Vec3& from, const Vec3& home, float skip, uint32_t dice, std::vector<Vec3>& out) const
{
	constexpr int half = 34, wide = 2 * half + 1;
	constexpr float cell = 12.f * kM;
	std::vector<float> high(static_cast<size_t>(wide * wide)), cost(high.size(), 1e9f);
	std::vector<uint8_t> shut(high.size(), 0u);
	std::vector<int> back(high.size(), -1);
	const auto At = [&](int i) { return Vec3(from.x + static_cast<float>(i % wide - half) * cell, from.y + static_cast<float>(i / wide - half) * cell, high[static_cast<size_t>(i)]); };
	for (int i = 0; i < wide * wide; ++i)
	{
		const size_t k = static_cast<size_t>(i);
		const Vec3 p = At(i);
		high[k] = World::Height(p.x, p.y);
		const Vec3 q = {p.x, p.y, high[k]};
		if (AtEdge(p) || high[k] < World::WaterAt(p.x, p.y) + 60.f || (Dist2D(q, home) < skip && Dist2D(q, from) > 30.f * kM) || InRest(q)) { shut[k] = 1u; continue; }
		for (const Outpost& o : w.outposts) { if (Dist2D(o.pos, q) < o.radius + 12.f * kM && Dist2D(q, from) > 25.f * kM) { shut[k] = 1u; } }
		for (const Arena& a : w.arenas) { if (Dist2D(a.pos, q) < a.radius + 25.f * kM) { shut[k] = 1u; } }
	}
	const int start = half * wide + half;
	std::vector<Vec3> kept;
	for (int go = 0; go < 9; ++go)
	{
		std::fill(cost.begin(), cost.end(), 1e9f); std::fill(back.begin(), back.end(), -1);
		using Item = std::pair<float, int>;
		std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
		cost[static_cast<size_t>(start)] = 0.f;
		open.push({0.f, start});
		int goal = -1;
		float best = -1e9f;
		while (!open.empty())
		{
			const auto [c, i] = open.top();
			open.pop();
			if (c > cost[static_cast<size_t>(i)]) { continue; }
			const int x = i % wide, y = i / wide;
			if (c > 230.f * kM && c < 430.f * kM && x > 3 && y > 3 && x < wide - 4 && y < wide - 4)
			{
				// Higher than what lies round it, and a little chance, so camps do not all send people to one hill.
				float round = 0.f;
				for (int k = 0; k < 8; ++k) { const Vec3 o = YawDir(45.f * static_cast<float>(k)) * 4.f; round += high[static_cast<size_t>((y + static_cast<int>(o.y)) * wide + x + static_cast<int>(o.x))]; }
				const float score = high[static_cast<size_t>(i)] - round / 8.f + 900.f * Hash2(x, y, dice) + c * 0.012f;
				if (score > best) { best = score; goal = i; }
			}
			for (int k = 0; k < 8; ++k)
			{
				static const int dx[8] = {1, 1, 0, -1, -1, -1, 0, 1}, dy[8] = {0, 1, 1, 1, 0, -1, -1, -1};
				const int nx = x + dx[k], ny = y + dy[k];
				if (nx < 0 || ny < 0 || nx >= wide || ny >= wide) { continue; }
				const size_t j = static_cast<size_t>(ny * wide + nx);
				const float step = (k % 2 ? 1.4142f : 1.f) * cell, rise = std::fabs(high[j] - high[static_cast<size_t>(i)]) / step;
				if (shut[j] || rise > 0.42f) { continue; }
				const float n = c + step * (1.f + rise * 2.f);
				if (n < cost[j]) { cost[j] = n; back[j] = i; open.push({n, static_cast<int>(j)}); }
			}
		}
		if (goal < 0) { break; }
		std::vector<Vec3> line;
		for (int i = goal; i >= 0; i = back[static_cast<size_t>(i)]) { line.push_back(At(i)); }
		std::reverse(line.begin(), line.end());
		line[0] = from;
		// Corners are rounded off, so nobody marches on a chessboard.
		for (int k = 0; k < 2; ++k)
		{
			std::vector<Vec3> soft{line.front()};
			for (size_t i = 0; i + 1 < line.size(); ++i) { soft.push_back(Mix(line[i], line[i + 1], 0.25f)); soft.push_back(Mix(line[i], line[i + 1], 0.75f)); }
			soft.push_back(line.back());
			line.swap(soft);
		}
		for (Vec3& p : line) { p.z = w.MeshHeight(p.x, p.y); }
		std::vector<Vec3> found;
		const float share = Comb(w, line, 480.f, found);
		std::vector<float> at;
		Measure(found, at);
		if (!found.empty() && (kept.empty() || at.back() > HeadOn(kept, kept.front()))) { kept = found; }
		if (share >= 1.f) { break; }
		// Something steep or solid lies there. Another way, then.
		const Vec3 stop = found.empty() ? line.front() : found.back();
		int hit = -1;
		float low = 1e18f;
		for (int i = 0; i < wide * wide; ++i) { const Vec3 p = At(i); const float d = Dist2D(p, stop + Norm(Flat(line.back() - stop)) * (cell * 0.6f)); if (i != start && !shut[static_cast<size_t>(i)] && d < low) { low = d; hit = i; } }
		if (hit < 0) { break; }
		shut[static_cast<size_t>(hit)] = 1u;
	}
	out = kept;
	return !out.empty() && HeadOn(out, out.front()) > 150.f * kM;
}
float Traffic::HeadOn(const std::vector<Vec3>& way, const Vec3& p) const
{
	float len = 0.f;
	Vec3 last = p;
	for (const Vec3& q : way) { len += Dist2D(q, last); last = q; }
	return len;
}

void Traffic::Plan(const World& w)
{
	world = &w;
	lanes.clear(); parties.clear(); errands.clear(); rests.clear(); clues.clear(); graves.clear(); arrived.clear();
	alert.assign(w.outposts.size(), 0.f);
	for (const Thing& t : w.things) { if (t.kind == ThingKind::Shrine) { rests.push_back({t.pos, kRestRoom}); } }
	// A few streets have a watch of their own. Nobody else patrols there.
	for (const Encounter& e : w.encounters)
	{
		if (e.path.size() < 2) { continue; }
		Vec3 mid;
		float far = 0.f;
		for (const Vec3& p : e.path) { mid += p * (1.f / static_cast<float>(e.path.size())); }
		for (const Vec3& p : e.path) { far = std::max(far, Dist2D(p, mid)); }
		rests.push_back({mid, far + kWatchRoom});
	}
	Survey(w);

	const auto Slot = [this](const std::string& id, Band b, Region r, int camp, int lane, bool extra = false)
	{
		Party p;
		p.id = id; p.band = b; p.region = r; p.camp = camp; p.lane = lane; p.extra = extra;
		parties.push_back(p);
	};
	const auto Belongs = [&](const Vec3& p) { for (const Arena& a : w.arenas) { if (Dist2D(a.pos, p) < a.radius + 40.f * kM) { return true; } } return InRest(p); };
	for (size_t c = 0; c < w.outposts.size(); ++c)
	{
		const Outpost& o = w.outposts[c];
		const int camp = static_cast<int>(c), gate = gates[c];
		int ways = 0;
		Vec3 out = o.road.empty() ? o.pos : o.road[0];
		if (gate >= 0)
		{
			for (const Link& l : links[static_cast<size_t>(gate)])
			{
				// Along the road from the camp's turning, straight on at every fork, until somebody else's peace begins.
				std::vector<int> seen{gate};
				std::vector<Vec3> way;
				if (!Belongs(knots[static_cast<size_t>(gate)])) { way.push_back(knots[static_cast<size_t>(gate)]); }
				int from = gate, at = l.to;
				float len = 0.f;
				while (len < kReach)
				{
					const Vec3& p = knots[static_cast<size_t>(at)];
					if (Belongs(p)) { if (!way.empty()) { break; } }
					else { way.push_back(p); }
					len += Dist2D(knots[static_cast<size_t>(from)], p);
					seen.push_back(at);
					const Vec3 dir = Norm(Flat(p - knots[static_cast<size_t>(from)]));
					int next = -1;
					float best = -0.2f;
					for (const Link& n : links[static_cast<size_t>(at)]) { if (std::find(seen.begin(), seen.end(), n.to) != seen.end()) { continue; } const float k = Dot(dir, Norm(Flat(knots[static_cast<size_t>(n.to)] - p))); if (k > best) { best = k; next = n.to; } }
					if (next < 0) { break; }
					from = at; at = next;
				}
				if (way.size() > 1 && HeadOn(way, way.front()) > 90.f * kM) { AddLane(o.id + "-road-" + std::to_string(++ways), o.region, camp, false, false, way); if (Dist2D(way.front(), out) < 60.f * kM) { out = way.front(); } }
			}
		}
		std::vector<Vec3> high;
		if (Stand(w, out) && Ridge(w, out, o.pos, o.radius + 12.f * kM, static_cast<uint32_t>(c) * 31u + 7u, high)) { AddLane(o.id + "-ridge", o.region, camp, true, false, high); }
		Slot(o.id + "-watch-1", Band::Patrol, o.region, camp, -1);
		Slot(o.id + "-watch-2", Band::Patrol, o.region, camp, -1, true);
		Slot(o.id + "-relief", Band::Relief, o.region, camp, -1);
		Slot(o.id + "-cart", Band::Merchant, o.region, camp, -1);
	}

	for (int r = 0; r < kRegions; ++r)
	{
		const Region region = static_cast<Region>(r);
		if (!Settled(w, region)) { continue; }
		const std::string id = GetRegion(region).id;
		const Vec3 centre = World::Centre(region);
		// Roads for people: every long stretch of this region, straight through the places of rest.
		int count = 0;
		std::vector<Vec3> run;
		const auto Close = [&] { if (run.size() > 1 && HeadOn(run, run.front()) > 140.f * kM) { AddLane(id + "-way-" + std::to_string(++count), region, -1, false, false, run); } run.clear(); };
		for (size_t k = 0; k < knots.size(); ++k)
		{
			const bool on = World::RegionAt(knots[k]) == region;
			const bool joined = !run.empty() && std::any_of(links[k].begin(), links[k].end(), [k](const Link& l) { return l.to == static_cast<int>(k) - 1; });
			if (!run.empty() && (!on || !joined)) { Close(); }
			if (on) { run.push_back(knots[k]); }
		}
		Close();

		// Dens in the wild. A few hundred places are looked at, in the same order every time.
		int dens = 0;
		std::vector<Vec3> taken;
		int hunting = -1;
		Vec3 lair;
		for (int go = 0; go < 1400 && (dens < 2 || hunting < 0); ++go)
		{
			const float far = (60.f + 640.f * Hash2(go, r, 611u)) * kM, room = go < 500 ? 105.f * kM : go < 750 ? 70.f * kM : 40.f * kM;
			Vec3 p = centre + YawDir(360.f * Hash2(go, r, 612u)) * far;
			if (World::RegionAt(p) != region || std::any_of(taken.begin(), taken.end(), [&p](const Vec3& q) { return Dist2D(p, q) < 170.f * kM; }) || !Wild(w, p, room)) { continue; }
			p.z = w.MeshHeight(p.x, p.y);
			const float wide = (go >= 750 ? 20.f : hunting < 0 && dens > 0 ? 42.f : 30.f) * kM;
			bool flat = true;
			for (int k = 0; k < 8 && flat; ++k) { const Vec3 q = p + YawDir(45.f * static_cast<float>(k)) * wide; const float h = w.MeshHeight(q.x, q.y); flat = std::fabs(h - p.z) < wide * 0.42f && h > World::WaterAt(q.x, q.y) + 60.f; }
			std::vector<Vec3> ring;
			if (!flat || !Loop(w, p, wide, ring)) { continue; }
			taken.push_back(p);
			// The first den belongs to a pack, the second place to the hunter, and the third to another pack.
			if (dens > 0 && hunting < 0) { hunting = AddLane(id + "-lair", region, -1, true, true, ring); lair = p; }
			else { ++dens; Slot(id + "-pack-" + std::to_string(dens), Band::Pack, region, -1, AddLane(id + "-den-" + std::to_string(dens), region, -1, true, true, ring)); }
		}
		// Spirits keep to the small shrines that people forgot. Where there is none in a quiet place they have a grave of their own.
		int rites = 0;
		const auto Rite = [&](const Vec3& at, bool grave)
		{
			std::vector<Vec3> ring;
			for (const float wide : {16.f, 11.f, 21.f, 27.f})
			{
				if (!Loop(w, at, wide * kM, ring)) { continue; }
				taken.push_back(at);
				++rites;
				if (grave) { graves.push_back(at); }
				Slot(id + "-wisps-" + std::to_string(rites), Band::Wisps, region, -1, AddLane(id + "-rite-" + std::to_string(rites), region, -1, true, true, ring));
				return true;
			}
			return false;
		};
		const auto Apart = [&](const Vec3& at, float gap) { return std::none_of(taken.begin(), taken.end(), [&at, gap](const Vec3& q) { return Dist2D(at, q) < gap; }); };
		for (const Thing& t : w.things)
		{
			if (t.kind != ThingKind::HiddenShrine || rites >= 2 || World::RegionAt(t.pos) != region || InRest(t.pos, 20.f * kM)) { continue; }
			if (std::fabs(t.pos.z - w.MeshHeight(t.pos.x, t.pos.y)) > 150.f || !Apart(t.pos, 120.f * kM)) { continue; }
			bool lone = true;
			for (const Vec3& k : knots) { lone = lone && Dist2D(k, t.pos) > 10.f * kM; }
			for (const Outpost& o : w.outposts) { lone = lone && Dist2D(o.pos, t.pos) > o.radius + 45.f * kM; }
			for (const Encounter& e : w.encounters) { lone = lone && Dist2D(e.pos, t.pos) > 65.f * kM; }
			for (const Arena& a : w.arenas) { lone = lone && Dist2D(a.pos, t.pos) > a.radius + 25.f * kM; }
			if (lone) { Rite(t.pos, false); }
		}
		for (int go = 0; go < 500 && rites < 1; ++go)
		{
			Vec3 p = centre + YawDir(360.f * Hash2(go, r, 712u)) * ((60.f + 560.f * Hash2(go, r, 711u)) * kM);
			if (World::RegionAt(p) != region || !Apart(p, 120.f * kM) || !Wild(w, p, 60.f * kM)) { continue; }
			p.z = w.MeshHeight(p.x, p.y);
			if (p.z > World::WaterAt(p.x, p.y) + 80.f) { Rite(p, true); }
		}
		if (hunting >= 0)
		{
			Slot(id + "-hunter", Band::Hunter, region, -1, hunting);
			// The way in is told in three steps: a warning beside the nearest road, marks on the way, fresh tracks at the edge.
			Vec3 road = lair + YawDir(DirYaw(centre - lair)) * (230.f * kM);
			const int k = Knot(lair);
			if (k >= 0 && Dist2D(knots[static_cast<size_t>(k)], lair) < 600.f * kM) { road = knots[static_cast<size_t>(k)]; }
			const Vec3 in = Norm(Flat(lair - road));
			const float gap = Dist2D(lair, road);
			for (int c = 0; c < 3; ++c)
			{
				const float s = c == 0 ? 6.f * kM : c == 1 ? gap * 0.5f : gap - 75.f * kM;
				Vec3 best = road;
				for (int n = 0; n < 60; ++n)
				{
					Vec3 q = road + in * s + YawDir(47.f * static_cast<float>(n)) * (0.7f * kM * static_cast<float>(n));
					q.z = w.MeshHeight(q.x, q.y);
					if (Stand(w, q) && std::fabs(q.z - w.MeshHeight(q.x, q.y)) < 40.f) { best = q; break; }
				}
				clues.push_back({id + "-clue-" + std::to_string(c + 1), region, c, best, DirYaw(road - lair)});
			}
		}
		Slot(id + "-trader", Band::Merchant, region, -1, -1);
		Slot(id + "-folk", Band::Walkers, region, -1, -1);
		Slot(id + "-event", Band::Ambush, region, -1, -1);

		// A region without outposts still has people on patrol, on its longest roads and between its dens.
		int routes = 0, bands = 0;
		for (const Lane& l : lanes) { routes += l.region == region && !l.loop && l.camp >= 0 ? 1 : 0; }
		for (const Party& p : parties) { bands += p.region == region && p.band == Band::Patrol ? 1 : 0; }
		for (int k = 0; routes < 3 && k < 40; ++k)
		{
			Vec3 p = centre + YawDir(360.f * Hash2(k, r, 811u)) * (400.f * kM * Hash2(k, r, 812u));
			p.z = w.MeshHeight(p.x, p.y);
			std::vector<Vec3> high;
			if (World::RegionAt(p) != region || !Stand(w, p) || !Ridge(w, p, p, 0.f, static_cast<uint32_t>(k + 100 * r), high)) { continue; }
			AddLane(id + "-ridge-" + std::to_string(++routes), region, -1, true, false, high);
		}
		for (; bands < 3; ++bands) { Slot(id + "-watch-" + std::to_string(bands + 1), Band::Patrol, region, -1, -1); }
	}
	PlanHavens(w);
}

// ---- Tonight ----

void Traffic::Fill(Party& p, Band b, Rng& dice)
{
	p.band = b;
	p.men.clear();
	const auto Add = [&p](Foe f, Role r = Role::Watch, bool rider = false) { Member m; m.foe = f; m.role = r; m.rider = rider; p.men.push_back(m); };
	const auto Person = [&p, &dice](int look = -1) { Member m; m.foe = Foe::Count; m.look = look >= 0 ? look : dice.I(6); p.men.push_back(m); };
	switch (b)
	{
	case Band::Patrol: Add(Foe::Halberdier); for (int n = 2 + dice.I(2); n > 0; --n) { Add(Foe::Watchman); } break;
	case Band::Scouts: Add(Foe::Watchman, Role::Runner); Add(Foe::Watchman); if (dice.P(0.5f)) { Add(Foe::Slinger, Role::Archer); } break;
	case Band::Courier: Add(Foe::Watchman, Role::Runner, true); Add(Foe::Halberdier, Role::Watch, true); break;
	case Band::Archers: Add(Foe::Slinger, Role::Archer); Add(Foe::Slinger, Role::Archer); Add(Foe::Watchman, Role::Runner); if (dice.P(0.4f)) { Add(Foe::Slinger, Role::Archer); } break;
	case Band::Escort: Add(Foe::Halberdier); Add(Foe::Bulwark, Role::Shield); Add(Foe::Watchman); Add(Foe::Slinger, Role::Archer); if (dice.P(0.4f)) { Add(Foe::Watchman); } break;
	case Band::Guns: Add(Foe::Halberdier); Add(Foe::Slinger, Role::Musket); Add(Foe::Slinger, Role::Musket); if (dice.P(0.5f)) { Add(Foe::Watchman); } break;
	case Band::Relief: Add(Foe::Halberdier); Add(Foe::Watchman); Add(Foe::Watchman); break;
	case Band::Ambush: Add(Foe::Halberdier); Add(Foe::Watchman); Add(Foe::Slinger, Role::Archer); if (dice.P(0.5f)) { Add(Foe::Watchman); } break;
	case Band::Pack: for (int n = 3 + dice.I(3); n > 0; --n) { Add(Foe::Hound, Role::None); } break;
	case Band::Wisps: Add(Foe::Chanter, Role::None); Add(Foe::Veiled, Role::None); if (dice.P(0.5f)) { Add(Foe::Husk, Role::None); } break;
	case Band::Hunter:
	{
		// One in each region, with company that suits the land.
		static const Foe lead[] = {Foe::Halberdier, Foe::Hound, Foe::Bulwark, Foe::Husk, Foe::Slinger, Foe::Veiled}, with[] = {Foe::Watchman, Foe::Hound, Foe::Husk, Foe::Husk, Foe::Watchman, Foe::Chanter};
		const size_t r = static_cast<size_t>(p.region) % 6u;
		Add(lead[r], Role::Captain); Add(with[r]); Add(with[r]);
		break;
	}
	case Band::Merchant: Person(); if (dice.P(0.4f)) { Person(); } break;
	case Band::Caravan: Person(); Person(); Add(Foe::Watchman); Add(Foe::Watchman); Add(Foe::Halberdier); break;
	case Band::Traveller: Person(); Add(Foe::Hound, Role::None); Add(Foe::Hound, Role::None); if (dice.P(0.5f)) { Add(Foe::Hound, Role::None); } break;
	case Band::Wounded: Person(); Add(Foe::Hound, Role::None); Add(Foe::Hound, Role::None); if (dice.P(0.4f)) { Add(Foe::Watchman, Role::None); } break;
	case Band::Walkers: Person(); Person(); if (dice.P(0.5f)) { Person(); } break;
	default: break;
	}
}

void Traffic::Deal(int forNight, const std::set<std::string>& freed, const std::set<std::string>& hunted, const std::set<std::string>& rescued)
{
	night = forNight;
	static const Band kinds[] = {Band::Patrol, Band::Courier, Band::Archers, Band::Escort, Band::Scouts, Band::Guns};
	constexpr int many = 6;
	for (int r = 0; r < kRegions; ++r)
	{
		const Region region = static_cast<Region>(r);
		Rng deck(Dice(forNight, r, 17));
		int order[many];
		for (int i = 0; i < many; ++i) { order[i] = i; }
		for (int i = many - 1; i > 0; --i) { std::swap(order[i], order[deck.I(i + 1)]); }
		int next = 0;
		// First patrols of every camp, then the second ones, so freeing a camp does not take one kind off the roads.
		for (int pass = 0; pass < 2; ++pass)
		{
			for (size_t i = 0; i < parties.size(); ++i)
			{
				Party& p = parties[i];
				if (p.region != region || p.extra != (pass == 1)) { continue; }
				const bool watch = GetBand(p.band).foes && !GetBand(p.band).beasts && p.band != Band::Hunter && p.band != Band::Relief && !Happening(p);
				const Band drawn = watch ? kinds[order[next++ % many]] : p.band;
				// Whoever is in the world stays who he is, and so does everyone who was dealt already.
				if (p.out || p.turn == forNight || (p.on && p.band == Band::Relief && p.duty != Duty::Gone)) { continue; }
				// His group waits for a messenger, or he would come back to other men than he left.
				if (std::any_of(errands.begin(), errands.end(), [i](const Errand& e) { return e.party == static_cast<int>(i); })) { continue; }
				Rng dice(Dice(forNight, static_cast<int>(i), 91));
				const bool loose = p.camp >= 0 && freed.count(world->outposts[static_cast<size_t>(p.camp)].id) > 0;
				Band b = p.band;
				bool on = true;
				if (watch) { b = drawn; on = !(p.extra && loose); }
				else if (b == Band::Relief) { on = false; }
				else if (b == Band::Hunter) { on = !hunted.count(p.id); }
				else if (p.camp >= 0) { on = loose; }      // merchants come once the road is safe
				else if (Happening(p))
				{
					static const Band what[] = {Band::Ambush, Band::Traveller, Band::Caravan};
					b = what[(forNight + r) % 3];
					if (b == Band::Traveller)
					{
						bool left = false;
						for (int k = 1; k <= 3; ++k) { left = left || !rescued.count("road-" + std::string(GetRegion(region).id) + "-" + std::to_string(k)); }
						if (!left) { b = Band::Caravan; }
					}
				}
				Fill(p, b, dice);
				p.on = on; p.turn = forNight; p.duty = Duty::Walk; p.wait = 0.f; p.trail.clear(); p.trailAt.clear(); p.told = 0u; p.hint = 0; p.shy = p.sent = false; p.held = p.spent = 0.f; p.seen = {};
				if (b == Band::Wounded) { Waylay(p, dice); continue; }
				const bool event = b == Band::Ambush || b == Band::Traveller || b == Band::Caravan;
				if (!GetBand(b).beasts && b != Band::Hunter)
				{
					// The night chooses the way, so the same road is not watched by the same men twice.
					std::vector<int> fit, any;
					for (size_t l = 0; l < lanes.size(); ++l)
					{
						const Lane& q = lanes[l];
						if (q.region != region || q.loop) { continue; }
						const bool people = !GetBand(b).foes && !event;
						if (people ? (p.camp >= 0 ? q.camp != p.camp || q.ridge : q.camp >= 0) : event ? q.ridge : p.camp >= 0 ? q.camp != p.camp : q.camp >= 0 && q.camp != p.camp) { continue; }
						any.push_back(static_cast<int>(l));
						const bool road = b == Band::Courier || b == Band::Escort || b == Band::Guns, hill = b == Band::Scouts || b == Band::Archers;
						if ((road && q.ridge) || (hill && !q.ridge)) { continue; }
						fit.push_back(static_cast<int>(l));
					}
					// Where the camp has no road of its own its merchant takes the roads of the region.
					if (any.empty() && p.camp >= 0 && !GetBand(b).foes) { for (size_t l = 0; l < lanes.size(); ++l) { if (lanes[l].region == region && !lanes[l].loop && lanes[l].camp < 0 && !lanes[l].ridge) { fit.push_back(static_cast<int>(l)); } } any = fit; }
					// On every third night they swap the roads for the hills.
					if (fit.empty() || (forNight % 3 == 2 && b != Band::Courier && b != Band::Escort && GetBand(b).foes)) { fit = any; }
					p.lane = fit.empty() ? -1 : fit[static_cast<size_t>(forNight + (p.extra ? 1 : 0) + static_cast<int>(i)) % fit.size()];
				}
				if (p.lane < 0) { p.on = false; continue; }
				const Lane& l = lanes[static_cast<size_t>(p.lane)];
				p.way = dice.P(0.5f) ? 1 : -1;
				p.at = l.Length() * (event ? 0.35f + 0.4f * dice.F() : dice.F());
				if (event)
				{
					p.duty = Duty::Halt;
					// Not where the road belongs to a camp or a shrine.
					for (int k = 0; k < 20; ++k)
					{
						const Vec3 at = Spot(p, p.at);
						const bool near = InRest(at, 60.f * kM) || std::any_of(world->outposts.begin(), world->outposts.end(), [&at](const Outpost& o) { return Dist2D(o.pos, at) < o.radius + 70.f * kM; }) || std::any_of(world->encounters.begin(), world->encounters.end(), [&at](const Encounter& e) { return Dist2D(e.pos, at) < 90.f * kM; });
						if (!near) { break; }
						p.at = std::fmod(p.at + 31.f * kM, l.Length());
					}
				}
				Vec3 dir;
				p.pos = Spot(p, p.at, &dir); p.yaw = DirYaw(dir * static_cast<float>(p.way));
			}
		}
	}
}

void Traffic::Step(Party& p, float dt)
{
	if (p.duty == Duty::Gone || p.duty == Duty::Halt) { return; }
	if (p.wait > 0.f) { p.wait -= dt; if (p.duty == Duty::Search && p.wait <= 0.f) { p.duty = Duty::Walk; p.way = -1; p.wait = 0.f; } return; }
	if (p.lane < 0 && p.trail.empty()) { p.duty = Duty::Gone; return; }
	const float len = Length(p);
	p.at += static_cast<float>(p.way) * GetBand(p.band).pace * dt;
	const Lane* lane = p.trail.empty() ? &lanes[static_cast<size_t>(p.lane)] : nullptr;
	if (lane && lane->loop) { p.at = std::fmod(p.at + len, std::max(len, 1.f)); }
	else if (p.at >= len || p.at <= 0.f)
	{
		p.at = Clamp(p.at, 0.f, len);
		if (p.duty == Duty::Seek) { p.duty = Duty::Search; p.wait = 40.f; }
		else if (!lane) { p.duty = Duty::Gone; }
		// At the end of the way they rest, and then they come back.
		else { p.way = p.at <= 0.f ? 1 : -1; p.wait = 25.f + static_cast<float>((p.id.size() * 7u + static_cast<size_t>(night)) % 40u); }
	}
	Vec3 dir;
	p.pos = Along(lane ? lane->way : p.trail, lane ? lane->at : p.trailAt, p.at, p.hint, &dir);
	p.yaw = DirYaw(dir * static_cast<float>(p.way));
}

float Traffic::Nearest(const Party& p, const Vec3& to) const
{
	if (p.trail.empty() && p.lane < 0) { return 0.f; }
	const std::vector<Vec3>& way = p.trail.empty() ? lanes[static_cast<size_t>(p.lane)].way : p.trail;
	const std::vector<float>& at = p.trail.empty() ? lanes[static_cast<size_t>(p.lane)].at : p.trailAt;
	size_t best = 0;
	for (size_t i = 1; i < way.size(); ++i) { if (Dist2D(way[i], to) < Dist2D(way[best], to)) { best = i; } }
	return at.empty() ? 0.f : at[best];
}

bool Traffic::Homeward(const Party& p, const Vec3& from, int camp, std::vector<Vec3>& out) const
{
	std::vector<Vec3> lead;
	Vec3 start = from;
	if (p.trail.empty() && p.lane >= 0 && lanes[static_cast<size_t>(p.lane)].ridge && !lanes[static_cast<size_t>(p.lane)].loop)
	{
		const Lane& l = lanes[static_cast<size_t>(p.lane)];
		const float s = Nearest(p, from);
		for (size_t i = l.way.size(); i-- > 0;) { if (l.at[i] <= s) { lead.push_back(l.way[i]); } }
		start = l.way.front();
	}
	if (!WayTo(start, camp, out)) { return false; }
	if (!lead.empty()) { lead.insert(lead.begin(), from); lead.insert(lead.end(), out.begin(), out.end()); out.swap(lead); }
	return true;
}

bool Traffic::Relieve(int camp, const Vec3& to, int turn)
{
	for (size_t i = 0; i < parties.size(); ++i)
	{
		Party& p = parties[i];
		if (p.camp != camp || p.band != Band::Relief) { continue; }
		if (p.on || p.out) { return false; }
		std::vector<Vec3> way;
		if (!WayTo(to, camp, way)) { return false; }
		// The roads may lead there all the same, right round the bay. Nobody sends help that would arrive next week.
		float all = 0.f; for (size_t k = 0; k + 1 < way.size(); ++k) { all += Dist2D(way[k], way[k + 1]); }
		if (all > 200000.f) { return false; }
		std::reverse(way.begin(), way.end());
		p.turn = turn < 0 ? night : turn;
		Rng dice(Dice(p.turn, static_cast<int>(i), 91));
		Fill(p, Band::Relief, dice);
		p.trail = way; Measure(p.trail, p.trailAt);
		p.on = true; p.duty = Duty::Seek; p.at = 1.f; p.way = 1; p.wait = 0.f; p.seen = to; p.pos = way.front(); p.hint = 0; p.shy = p.sent = false; p.told = 0u;
		return true;
	}
	return false;
}

void Traffic::Recall(size_t i, const std::string& band, const std::string& lane, int turn)
{
	Party& p = parties[i];
	Band b = p.band;
	for (int k = 0; k < kBands; ++k) { if (band == GetBand(static_cast<Band>(k)).id) { b = static_cast<Band>(k); } }
	Rng dice(Dice(turn, static_cast<int>(i), 91));
	Fill(p, b, dice);
	for (size_t k = 0; k < lanes.size(); ++k) { if (lanes[k].id == lane) { p.lane = static_cast<int>(k); } }
	p.on = true; p.turn = turn; p.duty = Duty::Walk; p.way = 1; p.wait = p.at = 0.f; p.trail.clear(); p.trailAt.clear(); p.told = 0u; p.hint = 0; p.shy = p.sent = false; p.held = p.spent = 0.f; p.seen = {};
}

void Traffic::Free(int camp, const std::set<std::string>& freed, const std::set<std::string>& hunted, const std::set<std::string>& rescued)
{
	for (Party& p : parties)
	{
		if (p.camp != camp || p.out) { continue; }
		if (p.extra || p.band == Band::Relief) { p.on = false; }
		if (p.band == Band::Merchant) { p.turn = -1; }
	}
	errands.erase(std::remove_if(errands.begin(), errands.end(), [camp](const Errand& e) { return e.camp == camp && e.fighter < 0; }), errands.end());
	Deal(night, freed, hunted, rescued);
}

void Traffic::Tick(float dt)
{
	arrived.clear();
	for (float& a : alert) { a = std::max(0.f, a - dt); }
	for (Party& p : parties)
	{
		if (!p.on || p.out) { continue; }
		if (p.held > 0.f) { p.held -= dt; continue; }      // they wait round the bend
		Step(p, dt);
	}
	for (size_t i = 0; i < errands.size();)
	{
		Errand& e = errands[i];
		if (e.fighter < 0) { e.s += e.pace * dt; e.pos = Along(e.way, e.at, e.s, e.hint); }
		if (e.Left() <= 0.f && e.fighter < 0) { arrived.push_back(e); errands.erase(errands.begin() + static_cast<std::ptrdiff_t>(i)); continue; }
		++i;
	}
}
} // namespace ab
