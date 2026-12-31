// One long ride: from the shrine of the Hanging Court over the broken aqueduct, through all six lands of the second shore, to the berth of the return ferry.
// Usage: test_journey [talk]
#include "rig.h"
#include "ab/FarPlan.h"
#include <cstring>
#include <map>
using namespace ab;

namespace
{
bool talk = false;

/** The road network as a graph. Bridges close the gaps the roads leave for them. */
struct Net
{
	std::vector<Vec3> at;
	std::vector<std::vector<int>> next;

	explicit Net(const World& w)
	{
		const auto Lay = [this](const Vec3& a, const Vec3& b, int from)
		{
			const int n = std::max(1, static_cast<int>(Dist2D(a, b) / 400.f));
			for (int i = from < 0 ? 0 : 1; i <= n; ++i) { at.push_back(Mix(a, b, static_cast<float>(i) / static_cast<float>(n))); next.emplace_back(); const int k = static_cast<int>(at.size()) - 1; if (from >= 0 || i > 0) { Tie(k - 1, k); } }
			return static_cast<int>(at.size()) - 1;
		};
		for (const std::vector<Vec3>& r : w.roads) { int last = -1; for (size_t i = 0; i + 1 < r.size(); ++i) { last = Lay(r[i], r[i + 1], last); } }
		for (int i = 0; i < kFarSpans; ++i) { Lay(Span(i).from, Span(i).to, -1); }
		std::unordered_map<int64_t, std::vector<int>> cell;
		const auto Key = [](float x, float y) { return (static_cast<int64_t>(std::floor(x / 700.f)) << 32) ^ static_cast<int64_t>(static_cast<uint32_t>(static_cast<int>(std::floor(y / 700.f)))); };
		for (size_t i = 0; i < at.size(); ++i) { cell[Key(at[i].x, at[i].y)].push_back(static_cast<int>(i)); }
		for (size_t i = 0; i < at.size(); ++i) { for (int a = -1; a <= 1; ++a) { for (int b = -1; b <= 1; ++b) { const auto it = cell.find(Key(at[i].x + 700.f * static_cast<float>(a), at[i].y + 700.f * static_cast<float>(b))); if (it == cell.end()) { continue; } for (const int k : it->second) { if (k > static_cast<int>(i) && Dist2D(at[i], at[static_cast<size_t>(k)]) < 640.f && std::fabs(at[i].z - at[static_cast<size_t>(k)].z) < 160.f) { Tie(static_cast<int>(i), k); } } } } }
	}
	void Tie(int a, int b) { next[static_cast<size_t>(a)].push_back(b); next[static_cast<size_t>(b)].push_back(a); }
	int Near(const Vec3& p) const { int best = 0; for (size_t i = 0; i < at.size(); ++i) { if (Dist(at[i], p) < Dist(at[static_cast<size_t>(best)], p)) { best = static_cast<int>(i); } } return best; }
	/** The shortest way along the roads. Empty when there is none. */
	std::vector<Vec3> Way(const Vec3& a, const Vec3& b, const std::vector<Vec3>& shut = {}) const
	{
		const int s = Near(a), e = Near(b);
		std::vector<float> d(at.size(), 1e12f); std::vector<int> from(at.size(), -1);
		using Item = std::pair<float, int>;
		std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
		d[static_cast<size_t>(s)] = 0.f; open.push({0.f, s});
		while (!open.empty())
		{
			const Item i = open.top(); open.pop();
			if (i.second == e) { break; }
			if (i.first > d[static_cast<size_t>(i.second)]) { continue; }
			for (const int k : next[static_cast<size_t>(i.second)]) { if (std::any_of(shut.begin(), shut.end(), [&](const Vec3& g) { return Dist2D(g, at[static_cast<size_t>(k)]) < 900.f; })) { continue; } const float n = i.first + Dist(at[static_cast<size_t>(i.second)], at[static_cast<size_t>(k)]); if (n < d[static_cast<size_t>(k)]) { d[static_cast<size_t>(k)] = n; from[static_cast<size_t>(k)] = i.second; open.push({n, k}); } }
		}
		std::vector<Vec3> way;
		if (d[static_cast<size_t>(e)] > 1e11f) { return way; }
		for (int k = e; k >= 0; k = from[static_cast<size_t>(k)]) { way.push_back(at[static_cast<size_t>(k)]); }
		std::reverse(way.begin(), way.end());
		return way;
	}
};

struct Rider : Rig
{
	Rider() { g.NewGame(); g.SkipIntro(); Run(0.1f); }
	float ridden = 0.f, was = 0.f, lost = 0.f;
	std::map<Region, float> land;                                    // how far she rode in each
	/** The road is what this test is about, so nothing wakes up on it. */
	void Step(Pad p = {}) { const Vec3 a = g.stride.pos; Tick(p); d.ClearFoes(-1); if (g.Riding()) { const float s = Dist2D(a, g.stride.pos); ridden += s; land[World::RegionAt(a)] += s; } lost += std::max(0.f, was - d.hero.hp); was = d.hero.hp; }
	void Wait(float s) { for (float t = 0.f; t < s; t += 1.f / 60.f) { Step(); } }
	bool Up()
	{
		for (int turn = 0; turn < 3 && !g.Riding(); ++turn)
		{
			if (!g.steed.Near(g.stride.pos)) { Pad p; p.mount = true; Step(p); for (int i = 0; i < 260 && g.steed.state == Ride::Coming; ++i) { Step(); } }
			for (int i = 0; i < 400 && !g.steed.Near(g.stride.pos); ++i) { Pad p; p.move = Norm(Flat(g.steed.pos - g.stride.pos)); Step(p); }
			Pad p; p.mount = true; Step(p); Wait(1.f);
		}
		return g.Riding();
	}
	/** Rides along a line: she looks ahead and slows for bends. Says where it ends when it ends early. */
	bool Along(const std::vector<Vec3>& way, const char* what)
	{
		size_t i = 0; Vec3 mark = g.stride.pos; float next_ = time + 3.f; bool ok = !way.empty();
		while (i < way.size() && ok)
		{
			const Vec3 p = g.stride.pos;
			if (Dist2D(p, way[i]) < 420.f) { ++i; continue; }
			Pad in_; in_.move = Norm(Flat(way[i] - p)); in_.sprint = true;
			const float off = std::fabs(Wrap180(DirYaw(in_.move) - g.stride.yaw));
			float bend = 0.f; for (size_t k = i; k + 1 < way.size() && Dist2D(way[k], p) < 2200.f; ++k) { bend = std::max(bend, std::fabs(Wrap180(DirYaw(way[k + 1] - way[k]) - DirYaw(way[i] - p)))); }
			in_.sprint = off < 14.f && bend < 40.f;
			if (off > 50.f) { in_.move = in_.move * 0.45f; }
			Step(in_);
			ok = g.Riding() && g.phase == Phase::Play;
			if (time > next_) { ok = ok && Dist2D(mark, g.stride.pos) > 150.f; mark = g.stride.pos; next_ = time + 3.f; }
			if (talk && !ok) { std::printf("   %s: riding %d, act %d, at %.1f %.1f %.1f, mark %zu of %zu\n", what, g.Riding(), static_cast<int>(d.hero.act), g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100, i, way.size()); }
		}
		return ok;
	}
	/** On her own feet. `leap` jumps where the floor stops. */
	bool Foot(const Vec3& goal, float seconds, float reach, bool leap, bool sprint = true, float high = 260.f)
	{
		float stuck = 0.f;
		for (float t = 0.f; t < seconds; t += 1.f / 60.f)
		{
			const Vec3 p = g.stride.pos, way = Norm(Flat(goal - p));
			if (Dist2D(p, goal) < reach && std::fabs(p.z - goal.z) < high && !g.stride.Scripted()) { return true; }
			Pad in_; in_.move = leap || sprint ? way : way * 0.4f; in_.sprint = sprint; in_.jumpHeld = true;
			const Gait gait = g.stride.gait;
			if (gait == Gait::Climb || gait == Gait::Ledge) { in_.move = -g.stride.wall; in_.sprint = false; }
			else if (gait == Gait::Ground)
			{
				if (leap && world.Ground(p + way * 100.f + Vec3(0.f, 0.f, 60.f), 260.f) < -1e8f) { in_.jump = true; }
				stuck = Len2D(g.stride.vel) < 80.f ? stuck + 1.f / 60.f : 0.f;
				if (leap && stuck > 0.15f) { in_.jump = true; stuck = 0.f; }
			}
			Step(in_);
			if (g.phase != Phase::Play) { return false; }
		}
		return false;
	}
	const char* At() { static char b[80]; std::snprintf(b, sizeof(b), "(%.1f, %.1f, %.1f) %s", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100, GaitName(g.stride.gait)); return b; }
};
} // namespace

int main(int argc, char**)
{
	talk = argc > 1;
	static Rider r;
	const World& w = r.world;
	const Net net(w);
	// The state after the last bell of the first shore: five bells rung, the old bridge raised by the mason's winches, the Sculptor beaten.
	r.g.prog.bosses |= (1u << kShoreRegions * 2) - 1u; r.g.prog.bells = 31u; r.g.prog.quests["old-bridge"].done = true;
	std::string error; CHECKM(r.g.LoadGame(r.g.SaveText(), {}, error), "%s", error.c_str()); r.Wait(0.5f);
	const Thing* court = w.FindThing("shrine-court");
	CHECK(court != nullptr); if (!court) { return Done("journey"); }
	// Out of the Court. She whistles by the shrine.
	r.Teleport(court->pos + YawDir(court->yaw) * 260.f, court->yaw); r.Wait(0.5f);
	std::vector<Vec3> way;
	CHECKM(r.Up(), "no horse at the Court: %s", r.At());
	way = net.Way(r.g.stride.pos, OnLand(1070.f, 896.f));
	CHECKM(way.size() > 20 && r.Along(way, "court"), "from the shrine to the bridge head: %s", r.At());
	way.clear(); for (const Vec2& p : {Vec2{1050.f, 893.f}, Vec2{1000.f, 893.f}, Vec2{945.f, 893.f}, Vec2{930.f, 893.f}, Vec2{912.f, 896.f}, Vec2{921.f, 907.f}}) { way.push_back({p.x * kM, p.y * kM, 300.f * kM}); }
	CHECKM(r.Along(way, "yard"), "over the old bridge into the yard: %s", r.At());
	way.clear(); for (int i = 2; i <= 34; ++i) { way.push_back(Crossing(i).pos); }
	CHECKM(r.Along(way, "crossing"), "over the crossing as far as it goes: %s", r.At());
	// The broken stretch is for hands and feet.
	{ Pad p; p.mount = true; r.Step(p); r.Wait(1.f); CHECKM(!r.g.Riding(), "%s", "she gets down at the break"); }
	const auto Car = [&w](const Vec3& near_) { const Placement* best = nullptr; float d = 500.f; for (const Placement& i : w.items) { if (i.piece == Piece::LiftCar && Dist2D(i.pos, near_) < d) { d = Dist2D(i.pos, near_); best = &i; } } return best ? best->pos : near_; };
	const Vec3 a = Norm(Flat(Crossing(35).pos - Crossing(34).pos)), c = Norm(Flat(Crossing(37).pos - Crossing(36).pos));
	const Carrier* run = nullptr; for (const Carrier& q : w.carriers) { if (q.id == "cradle-crossing") { run = &q; } }
	CHECK(run != nullptr); if (!run) { return Done("journey"); }
	bool over = r.Foot(Crossing(34).pos + a * 300.f, 20.f, 150.f, false) && r.Foot(Car(Crossing(34).pos + a * 1550.f), 9.f, 120.f, false) && r.Foot(Crossing(35).pos - a * 500.f, 26.f, 200.f, false, false, 500.f) && r.Foot(Crossing(35).pos, 9.f, 200.f, true);
	CHECKM(over, "the first gap: %s", r.At());
	over = over && r.Foot(run->path[0], 9.f, 90.f, false); r.Wait(0.3f);
	CHECKM(over && r.Press(Verb::Use), "the brake of the cradle: %s", r.At()); r.Wait(12.f);
	over = over && r.Foot(Crossing(36).pos, 12.f, 200.f, true) && r.Foot(Car(Crossing(36).pos + c * 1560.f), 9.f, 120.f, false) && r.Foot(Car(Crossing(37).pos - c * 1700.f), 9.f, 140.f, true) && r.Foot(Crossing(37).pos, 12.f, 200.f, true) && r.Foot(Crossing(38).pos, 12.f, 200.f, true);
	CHECKM(over, "the other two gaps: %s", r.At());
	if (!over) { r.Teleport(Crossing(38).pos + Vec3(0.f, 0.f, 20.f), 90.f); r.Wait(0.5f); }
	// On the far side a whistle brings the horse, and there is no more getting down.
	CHECKM(r.Up(), "no horse beyond the break: %s", r.At());
	way.clear(); for (int i = 39; i < kCrossing; ++i) { way.push_back(Crossing(i).pos); }
	CHECKM(r.Along(way, "landing"), "down to the first levee: %s", r.At());
	// The gates to the lake are shut. The five lands round it can be reached without them, and in each he rings the bell when he is there.
	std::vector<Vec3> gates; for (const Placement& i : w.items) { if (i.layer == Layer::StillwaterShut) { gates.push_back(i.pos); } }
	const char* stops[] = {"shrine-delta", "shrine-ochre", "shrine-basalt", "shrine-orchard", "shrine-mirror", "return-ferry"};
	for (const char* s : stops)
	{
		const Thing* t = w.FindThing(s);
		CHECKM(t != nullptr, "%s", s); if (!t) { continue; }
		const bool open = w.layers.test(static_cast<size_t>(Layer::StillwaterOpen));
		CHECKM(open == (r.g.prog.FarBells() == 5) && open == (std::strcmp(s, "return-ferry") == 0), "%d bells and the gates are %s", r.g.prog.FarBells(), open ? "open" : "shut");
		const bool last = std::strcmp(s, "return-ferry") == 0;
		way = net.Way(r.g.stride.pos, t->pos, open ? std::vector<Vec3>() : gates);
		CHECKM(!way.empty(), "no road to %s from %s", s, r.At());
		const float t0 = r.time, d0 = r.ridden;
		const bool ok = r.Along(way, s);
		CHECKM(ok && (last || Dist2D(r.g.stride.pos, t->pos) < 6000.f), "the road to %s ends at %s, %.0f m short", s, r.At(), Dist2D(r.g.stride.pos, t->pos) / 100);
		if (talk) { std::printf("  %-16s %5.0f m in %4.0f s, %s\n", s, (r.ridden - d0) / 100, r.time - t0, r.At()); }
		if (!ok) { r.Teleport(OnLand(way.back().x / kM, way.back().y / kM), 0.f); r.Wait(0.5f); r.Up(); }
		if (!last) { r.g.prog.bells |= 1u << static_cast<int>(t->region); r.g.quests.Apply(r.world); r.Wait(0.2f); }
	}
	// The last steps, through the hall and out on the pier, are for people.
	{ Pad p; p.mount = true; r.Step(p); r.Wait(1.f); }
	// The hall belongs to the Keeper of Fares. Whoever has not beaten him does not get to the boat.
	CHECKM(!r.g.Riding() && !r.Walk(w.FindThing("return-ferry")->pos, 12.f, 150.f) && r.d.boss.Active() && r.d.boss.id == Boss::KeeperOfFares, "nobody stops him in the hall: %s", r.At());
	r.d.EndBoss(); r.g.prog.AwardBoss(Boss::KeeperOfFares); r.Wait(0.5f);
	CHECKM(!r.g.Riding() && r.Walk(w.FindThing("return-ferry")->pos, 90.f, 150.f), "from the saddle to the berth: %s", r.At());
	CHECKM(r.Press(Verb::Use), "the berth: %s", r.g.prompt.text.c_str());
	std::printf("  %.1f km in the saddle, %.0f s, %.0f health lost\n", r.ridden / 100000.f, r.time, r.lost);
	CHECKM(r.lost < 60.f, "the way costs %.0f health", r.lost);
	for (int k = kShoreRegions; k < kRegions; ++k) { CHECKM(r.land[static_cast<Region>(k)] > 40000.f, "%.0f m ridden in %s", r.land[static_cast<Region>(k)] / 100, GetRegion(static_cast<Region>(k)).name); }
	return Done("journey");
}
