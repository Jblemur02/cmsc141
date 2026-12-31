// Six animals on the same ground. What each is for, how the first two are won, and that there is never more than one of any of them.
//   test_mounts courses | ways | won | kept | odd      (all five without an argument)
#include "ab/Fx.h"
#include "ab/Going.h"
#include "rig.h"
#include <cstring>
#include <queue>
#include <unordered_map>
using namespace ab;

static double D(float v) { return static_cast<double>(v); }
static const char* Name(Mount m) { return GetMount(m).name; }
static Mount M(int i) { return static_cast<Mount>(i); }

/** A rider: gets up by the one key and steers along points through the Pad. */
struct Rider : Rig
{
	Rider() { g.NewGame(); g.SkipIntro(); g.view = {}; g.duel.boss = {}; Calm(); }
	/** Ground laid over whatever is there: the desert is not on this map, but the going comes to the rules as a tag. */
	uint32_t floor = 0;
	void Tick(Pad p = {}, float dt = 1.f / 60.f) { Rig::Tick(p, dt); if (g.stride.grounded) { g.stride.floorTags |= floor; } }
	/** No encounters, no tide: only the ground counts. */
	void Calm() { g.tideLeft = 1e9f; }
	void Safe() { g.duel.hero.hp = g.duel.hero.MaxHp(g.book); g.duel.hero.invuln = 1.f; g.duel.ClearFoes(); g.tideLeft = 1e9f; }
	bool Up(Mount m, const Vec3& at, float yaw)
	{
		g.prog.mounts |= 1u << static_cast<int>(m); g.prog.mount = m;
		Teleport(at, yaw);
		for (int i = 0; i < 40; ++i) { Safe(); Tick(); }
		for (int n = 0; n < 3 && !g.Riding(); ++n)
		{
			if (!g.steed.Near(g.stride.pos)) { Pad p; p.mount = true; Tick(p); for (int i = 0; i < 240 && g.steed.state != Ride::Waiting; ++i) { Safe(); Tick(); } }
			for (int i = 0; i < 300 && !g.steed.Near(g.stride.pos); ++i) { Pad p; p.move = Norm(Flat(g.steed.pos - g.stride.pos)); Safe(); Tick(p); }
			Pad p; p.mount = true; Tick(p);
			for (int i = 0; i < 40; ++i) { Safe(); Tick(); }
		}
		return g.Riding() && g.stride.Riding() && g.steed.who == m;
	}
	/** Straight to a standing start: rides back to the first point first. */
	struct Run_ { bool there = false; float time = 0.f, way = 0.f, top = 0.f, near = 1e9f, high = -1e9f; Vec3 end; };
	Run_ Follow(const std::vector<Vec3>& line, float seconds, bool sprint = true, bool leap = false, float near = 420.f)
	{
		Run_ out;
		size_t i = 0;
		const float from = time;
		Vec3 was = g.stride.pos;
		float jumped = -9.f;
		while (time - from < seconds)
		{
			while (i < line.size() && Dist2D(line[i], g.stride.pos) < (i + 1 == line.size() ? 230.f : near)) { ++i; }
			if (i >= line.size()) { out.there = true; break; }
			Pad p;
			p.move = Norm(Flat(line[i] - g.stride.pos));
			const float off = std::fabs(Wrap180(DirYaw(p.move) - g.stride.yaw));
			p.sprint = sprint && off < 24.f;
			if (leap && g.Riding() && g.stride.grounded && g.stride.Pace() > 420.f && time - jumped > 0.5f)
			{
				// A rider jumps when something stands in the way that is not too high.
				const float z = g.stride.pos.z, reach = Clamp(g.stride.Pace() * 0.36f, 240.f, 640.f);
				const Vec3 ahead = YawDir(g.stride.yaw);
				const RayHit h = world.Ray(g.stride.pos + Vec3(0.f, 0.f, 95.f), g.stride.pos + Vec3(0.f, 0.f, 95.f) + ahead * reach);
				if (h.hit && h.normal.z < 0.7f && !world.Ray({g.stride.pos.x, g.stride.pos.y, z + 330.f}, Vec3(g.stride.pos.x, g.stride.pos.y, z + 330.f) + ahead * (reach + 200.f)).hit) { p.jump = p.jumpHeld = true; jumped = time; }
			}
			if (time - jumped < 0.3f) { p.jumpHeld = true; }
			Safe(); Tick(p);
			out.way += Dist2D(was, g.stride.pos); was = g.stride.pos;
			out.top = std::max(out.top, Len2D(g.stride.vel)); out.near = std::min(out.near, Dist2D(g.stride.pos, line.back())); out.high = std::max(out.high, g.stride.pos.z);
			if (g.phase != Phase::Play) { break; }
		}
		out.time = time - from; out.end = g.stride.pos;
		return out;
	}
	/** Average speed over the middle of a straight line, from a flying start. */
	float Pace(Mount m, const Vec3& a, const Vec3& b)
	{
		const Vec3 dir = Norm(Flat(b - a));
		if (!Up(m, a, DirYaw(dir))) { return -1.f; }
		const float len = Dist2D(a, b);
		float t0 = -1.f, t1 = -1.f;
		for (int i = 0; i < 60 * 60; ++i)
		{
			const float at = Dot(g.stride.pos - a, dir);
			if (at > len * 0.35f && t0 < 0.f) { t0 = time; }
			if (at > len * 0.92f) { t1 = time; break; }
			Pad p; p.move = Norm(Flat(a + dir * (at + 900.f) - g.stride.pos)); p.sprint = true;
			Safe(); g.footing.wind = 1.f; Tick(p);
			if (!g.Riding()) { return -2.f; }
		}
		return t1 > 0.f ? len * 0.57f / (t1 - t0) : -3.f;
	}
	void Off() { if (g.Riding()) { Pad p; p.slideHeld = true; for (int i = 0; i < 90; ++i) { Tick(p); } p = {}; p.mount = true; Tick(p); for (int i = 0; i < 40; ++i) { Tick(); } } }
};

/** A level field with one kind of ground all over, big enough to ride a ring of `r`. */
static bool Field(const World& w, Going want, float r, float x0, float x1, float y0, float y1, Vec3& out)
{
	for (float x = x0; x < x1; x += 1500.f)
	{
		for (float y = y0; y < y1; y += 1500.f)
		{
			const float z = World::Height(x, y);
			if (z < 60.f) { continue; }
			bool ok = true;
			for (int i = 0; i < 36 && ok; ++i)
			{
				const Vec3 p = Vec3(x, y, 0.f) + YawDir(10.f * static_cast<float>(i)) * (r * (i % 3 == 0 ? 1.06f : i % 3 == 1 ? 1.f : 0.94f));
				const float h = World::Height(p.x, p.y);
				ok = std::fabs(h - z) < r * 0.10f && GoingAt({p.x, p.y, h}, 0u, -1e9f) == want && World::WaterAt(p.x, p.y) < h - 20.f && w.Free({p.x, p.y, h + 70.f}, 60.f, 150.f);
			}
			if (ok) { out = {x, y, z}; return true; }
		}
	}
	return false;
}

/** The same ground for all six. */
static void Courses()
{
	Rider r;
	// 1. The longest straight piece of road.
	{
		Vec3 a, b;
		float longest = 0.f;
		for (const std::vector<Vec3>& way : r.world.roads) { for (size_t i = 0; i + 1 < way.size(); ++i) { const float d = Dist2D(way[i], way[i + 1]); if (d > longest) { longest = d; a = way[i]; b = way[i + 1]; } } }
		a = OnLand(Mix(a, b, 0.05f).x / kM, Mix(a, b, 0.05f).y / kM); b = Mix(a, b, 0.94f);
		float v[kMounts];
		for (int i = 0; i < kMounts; ++i) { v[i] = r.Pace(M(i), a, b); std::printf("  road     %-8s %5.0f cm/s\n", Name(M(i)), D(v[i])); }
		for (int i = 1; i < kMounts; ++i) { CHECKM(v[i] > 1200.f && v[0] > v[i] * 1.02f, "%s beats Sable on a road: %.0f to %.0f", Name(M(i)), D(v[i]), D(v[0])); }
	}
	// 2 and 3. Shallows and mud, laid end to end where the sea is deep and nothing else stands.
	const float x0 = -1900.f * kM, y0 = -300.f * kM;
	CHECKM(World::Height(x0, y0) < -300.f, "the test sea is %.0f deep", D(World::Height(x0, y0)));
	for (int i = 0; i < 9; ++i)
	{
		r.world.PutAt(Piece::Shoal, {x0 + 3300.f * static_cast<float>(i), y0, -42.f}, 0.f);
		r.world.PutAt(Piece::MudBank, {x0 + 2700.f * static_cast<float>(i), y0 + 9000.f, 20.f}, 0.f);
	}
	// 4. A scree face against nothing, with a landing on top. 5. A fallen tree on a firm field.
	const Vec3 face(x0, y0 + 20000.f, 60.f);
	r.world.PutAt(Piece::Scree, face, 0.f);
	r.world.PutAt(Piece::Skerry, face + Vec3(1540.f, 1260.f, 1800.f), 0.f);
	r.world.PutAt(Piece::Skerry, face + Vec3(-1560.f, -1700.f, 0.f), 0.f);
	r.world.BuildSolids();
	for (const bool mud : {false, true})
	{
		const Vec3 a(x0, y0 + (mud ? 9000.f : 0.f), mud ? 20.f : -38.f), b = a + Vec3(mud ? 21600.f : 26400.f, 0.f, 0.f);
		float v[kMounts];
		for (int i = 0; i < kMounts; ++i) { v[i] = r.Pace(M(i), a, b); std::printf("  %-8s %-8s %5.0f cm/s\n", mud ? "mud" : "shallows", Name(M(i)), D(v[i])); }
		const float best = GetMount(Mount::Rill).gallop;
		CHECKM(v[2] > best * 0.93f, "Rill slows to %.0f", D(v[2]));
		for (int i = 0; i < kMounts; ++i) { if (i != 2) { CHECKM(v[i] > 200.f && v[i] < v[2] * 0.62f, "%s: %.0f, Rill %.0f", Name(M(i)), D(v[i]), D(v[2])); } }
	}
	// Up the loose face.
	{
		const auto At = [&](float x, float y, float z) { return face + Vec3(x, y, z); };
		const std::vector<Vec3> way = {At(-560.f, -1000.f, 30.f), At(-560.f, 1060.f, 600.f), At(-540.f, 1300.f, 600.f), At(0.f, 1300.f, 600.f), At(0.f, -1060.f, 1200.f), At(20.f, -1300.f, 1200.f), At(560.f, -1300.f, 1200.f), At(560.f, 1060.f, 1800.f), At(1300.f, 1300.f, 1800.f)};
		for (int i = 0; i < kMounts; ++i)
		{
			const int no = r.Said(NoteKind::Denied, "will not go on");
			CHECK(r.Up(M(i), At(-1100.f, -1900.f, 10.f), 60.f));
			const Rider::Run_ run = r.Follow(way, 40.f, false, false, 200.f);
			const float up = run.high - face.z;
			std::printf("  scree    %-8s climbs %5.0f cm in %4.1f s, refused %d\n", Name(M(i)), D(up), D(run.time), r.Said(NoteKind::Denied, "will not go on") - no);
			if (M(i) == Mount::Slate) { CHECKM(run.there && up > 1750.f && run.time < 30.f, "Slate got %.0f up in %.1f s", D(up), D(run.time)); }
			else { CHECKM(!run.there && up < 260.f && r.Said(NoteKind::Denied, "will not go on") > no, "%s went %.0f up", Name(M(i)), D(up)); }
			r.Off();
		}
		// Ren gets there too, only slower.
		r.Teleport(At(-1100.f, -1900.f, 10.f), 60.f); r.Run(0.5f);
		const Rider::Run_ foot = r.Follow(way, 60.f, true, false, 120.f);
		std::printf("  scree    on foot  climbs %5.0f cm in %4.1f s\n", D(foot.high - face.z), D(foot.time));
		CHECK(foot.there);
	}
	// Ninety seconds of galloping on sand and on firm ground.
	{
		Vec3 sand;
		const bool found = Field(r.world, Going::Firm, 5000.f, -150000.f, 150000.f, -150000.f, 150000.f, sand);
		CHECKM(found, "no level field");
		r.floor = ST_Sand;
		float far[kMounts] = {}, last[kMounts] = {};
		for (int i = 0; i < kMounts && found; ++i)
		{
			const Vec3 at = sand + Vec3(5000.f, 0.f, 0.f);
			CHECK(r.Up(M(i), {at.x, at.y, World::Height(at.x, at.y) + 4.f}, 90.f));
			r.g.footing.Fresh();
			const float t0 = r.time;
			Vec3 was = r.g.stride.pos;
			while (r.time - t0 < 90.f && r.g.Riding())
			{
				const float a = DirYaw(r.g.stride.pos - sand);
				const Vec3 to = sand + YawDir(a + 14.f) * 5000.f;
				Pad p; p.move = Norm(Flat(to - r.g.stride.pos)); p.sprint = true;
				r.Safe(); r.Tick(p);
				const float step = Dist2D(was, r.g.stride.pos); was = r.g.stride.pos;
				far[i] += step; if (r.time - t0 > 60.f) { last[i] += step / 30.f; }
			}
			CHECKM(r.g.Riding(), "%s lost the rider", Name(M(i)));
			std::printf("  sand     %-8s %5.0f m in 90 s, %4.0f cm/s in the last thirty, wind %.2f\n", Name(M(i)), D(far[i] / kM), D(last[i]), D(r.g.footing.wind));
			r.Off();
		}
		const int f = static_cast<int>(Mount::Flint);
		r.floor = 0;
		CHECKM(far[f] > far[0] * 1.45f, "Flint %.0f, Sable %.0f", D(far[f]), D(far[0]));
		CHECKM(last[f] > GetMount(Mount::Flint).gallop * 0.92f, "Flint tires: %.0f", D(last[f]));
		for (int i = 0; i < kMounts; ++i) { if (i != f) { CHECKM(far[f] > far[i] * 1.12f, "%s goes %.0f m on sand, Flint %.0f", Name(M(i)), D(far[i] / kM), D(far[f] / kM)); } }
	}
	// A beach is sand without any tag, so a desert only has to be painted as one.
	{
		int beach = 0, right = 0;
		for (float x = -1200.f; x < -600.f; x += 7.f) { for (float y = 100.f; y < 700.f; y += 7.f) { const Vec3 p = OnLand(x, y); if (p.z > 30.f && p.z < 130.f) { ++beach; right += GoingAt(p, 0u, -1e9f) == Going::Sand ? 1 : 0; } } }
		CHECKM(beach > 30 && right > beach / 2, "%d of %d beach points are sand", right, beach);
	}
	// A guard with his back to the road, and one who looks down it.
	{
		Vec3 field;
		CHECK(Field(r.world, Going::Firm, 5000.f, -150000.f, 150000.f, -150000.f, 150000.f, field));
		const auto Down = [](const Vec3& p) { return Vec3(p.x, p.y, World::Height(p.x, p.y) + 4.f); };
		// He keeps his post and his eyes on one side. A man with nothing to guard would stroll in a circle.
		const auto Sentry = [&](const Vec3& at, float yaw) { const int id = r.g.duel.AddFoe(Foe::Watchman, at, yaw, -1); Fighter& f = *r.g.duel.Find(id); f.beat = {f.pos}; f.faces = yaw; return id; };
		float heard[kMounts];
		for (int i = 0; i < kMounts; ++i)
		{
			CHECK(r.Up(M(i), Down(field - Vec3(4400.f, 0.f, 0.f)), 0.f));
			r.g.duel.ClearFoes();
			const Vec3 post = Down(field + Vec3(1500.f, 260.f, 0.f));
			const int id = Sentry(post, 0.f);
			heard[i] = 0.f;
			for (int k = 0; k < 900; ++k)
			{
				const Fighter* f = r.g.duel.Find(id);
				if (!f || f->aware || f->doubt > 0.35f) { heard[i] = f ? Dist2D(f->pos, r.g.stride.pos) : 1e9f; break; }
				if (r.g.stride.pos.x > post.x - 150.f) { break; }
				Pad p; p.move = Norm(Flat(Vec3(field.x + 4000.f, field.y, 0.f) - r.g.stride.pos)); p.sprint = true;
				r.g.sky.rain = r.g.sky.rumble = 0.f;     // rain and thunder drown hooves, and each of the six is to be heard in the same air
				r.g.duel.hero.hp = r.g.duel.hero.MaxHp(r.g.book); r.Tick(p);
			}
			std::printf("  guard    %-8s is noticed from behind at %5.0f cm\n", Name(M(i)), D(heard[i]));
			r.g.duel.ClearFoes(); r.Off();
		}
		const int v = static_cast<int>(Mount::Veil);
		CHECKM(heard[0] > 900.f && heard[v] < heard[0] * 0.5f, "Veil %.0f, Sable %.0f", D(heard[v]), D(heard[0]));
		for (int i = 0; i < kMounts; ++i) { if (i != v) { CHECKM(heard[v] < heard[i], "%s is quieter than Veil", Name(M(i))); } }
		// In full view quiet feet do not help.
		CHECK(r.Up(Mount::Veil, Down(field - Vec3(3000.f, 0.f, 0.f)), 0.f));
		r.g.duel.ClearFoes();
		const int id = Sentry(Down(field + Vec3(1200.f, 0.f, 0.f)), 180.f);
		float seen = 0.f;
		for (int k = 0; k < 900 && seen <= 0.f; ++k)
		{
			const Fighter* f = r.g.duel.Find(id);
			if (!f) { break; }
			if (f->aware || f->doubt > 0.35f) { seen = Dist2D(f->pos, r.g.stride.pos); }
			Pad p; p.move = Norm(Flat(f->pos - r.g.stride.pos)); r.g.duel.hero.hp = r.g.duel.hero.MaxHp(r.g.book); r.Tick(p);
		}
		std::printf("  guard    Veil in full view raises suspicion at %.0f cm\n", D(seen));
		CHECKM(seen > 700.f, "he saw nothing until %.0f", D(seen));
	}
}

/** Plans a way for a horse from cell to cell: room for its girth, no steep steps, no narrow trunks. */
static std::vector<Vec3> Round(const World& w, const Vec3& a, const Vec3& b)
{
	constexpr float kCell = 300.f;
	struct Node { Vec3 pos; int from; float cost; bool done; };
	std::vector<Node> nodes;
	std::unordered_map<int64_t, int> at;
	const auto Key = [](const Vec3& p) { return (static_cast<int64_t>(std::lround(p.x / kCell)) << 24) ^ (static_cast<int64_t>(std::lround(p.y / kCell)) & 0xFFFFFF); };
	using Item = std::pair<float, int>;
	std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
	nodes.push_back({a, -1, 0.f, false}); at[Key(a)] = 0; open.push({Dist2D(a, b), 0});
	while (!open.empty() && nodes.size() < 60000)
	{
		const int i = open.top().second; open.pop();
		if (nodes[static_cast<size_t>(i)].done) { continue; }
		nodes[static_cast<size_t>(i)].done = true;
		const Node n = nodes[static_cast<size_t>(i)];
		if (Dist2D(n.pos, b) < 450.f)
		{
			std::vector<Vec3> out{b};
			for (int k = i; k >= 0; k = nodes[static_cast<size_t>(k)].from) { out.push_back(nodes[static_cast<size_t>(k)].pos); }
			std::reverse(out.begin(), out.end());
			return out;
		}
		for (int d = 0; d < 8; ++d)
		{
			const Vec3 dir = YawDir(45.f * static_cast<float>(d));
			Vec3 q(std::round((n.pos.x + dir.x * kCell * (d % 2 ? 1.414f : 1.f)) / kCell) * kCell, std::round((n.pos.y + dir.y * kCell * (d % 2 ? 1.414f : 1.f)) / kCell) * kCell, 0.f);
			bool ok = true;
			float z = n.pos.z, hard = 0.f;
			for (int s = 1; s <= 3 && ok; ++s)
			{
				const Vec3 p = Mix(n.pos, q, static_cast<float>(s) / 3.f);
				const RayHit h = w.Ray({p.x, p.y, z + 120.f}, {p.x, p.y, z - 300.f});
				ok = h.hit && std::fabs(h.pos.z - z) < 80.f && !(h.tags & (ST_Trail | ST_Scree)) && h.normal.z > 0.72f && w.Free({p.x, p.y, h.pos.z + 75.f}, 70.f, 150.f);
				hard += std::fabs(h.pos.z - z); z = h.pos.z;
			}
			if (!ok) { continue; }
			q.z = z;
			const float cost = n.cost + Dist2D(q, n.pos) + hard * 1.5f;
			const auto was = at.find(Key(q));
			if (was != at.end()) { Node& o = nodes[static_cast<size_t>(was->second)]; if (o.done || o.cost <= cost) { continue; } o.cost = cost; o.from = i; o.pos = q; open.push({cost + Dist2D(q, b), was->second}); continue; }
			at[Key(q)] = static_cast<int>(nodes.size()); open.push({cost + Dist2D(q, b), static_cast<int>(nodes.size())}); nodes.push_back({q, i, cost, false});
		}
	}
	return {};
}
/** Real ground: every short way against the way round, for the one it is made for and for Sable. */
struct Passage { const char* name; Mount who; std::vector<Vec3> by; std::vector<Vec3> round; bool only; };
static void Ways()
{
	Rider r;
	const auto L = [](float x, float y) { return OnLand(x, y); };
	// Logs first: the same leap for all six, at every fallen tree, from both sides.
	{
		int logs = 0;
		for (const Placement& log : r.world.items)
		{
			if (log.piece != Piece::FallenTree) { continue; }
			++logs;
			const Vec3 d = YawDir(log.yaw), side = YawRight(log.yaw);
			for (const float s : {1.f, -1.f})
			{
				const auto At = [&](float x) { const Vec3 p = log.pos + d * (x * s) + side * 60.f; return L(p.x / kM, p.y / kM); };
				std::printf("  fallen tree at %.0f, %.0f:", D(log.pos.x / kM), D(log.pos.y / kM));
				for (int i = 0; i < kMounts; ++i)
				{
					CHECK(r.Up(M(i), At(-1700.f), DirYaw(d * s)));
					(void)r.Follow({At(-900.f), At(900.f)}, 7.f, true, true, 200.f);
					const float past = Dot(r.g.stride.pos - log.pos, d * s), aside = Dot(r.g.stride.pos - log.pos, side);
					std::printf(" %s %s", Name(M(i)), past > 300.f && std::fabs(aside) < 640.f ? "over" : "stopped");
					if (M(i) == Mount::Bracken) { CHECKM(past > 300.f && r.g.Riding(), "Bracken stops %.0f past, %.0f aside", D(past), D(aside)); }
					else { CHECKM(past < 0.f || std::fabs(aside) > 640.f, "%s gets over: %.0f past, %.0f aside", Name(M(i)), D(past), D(aside)); }
					r.Off();
				}
				std::printf("\n");
			}
		}
		CHECK(logs >= 2);
	}
	std::vector<Passage> ways;
	{
		Passage a; a.name = "long cedar over the Court road"; a.who = Mount::Bracken; a.only = true;
		a.by = {L(518.f, 916.f), L(518.f, 904.f), Vec3(518.f, 896.f, 118.7f) * kM, Vec3(518.f, 868.f, 118.f) * kM, Vec3(518.f, 840.f, 117.f) * kM, L(518.f, 832.f), L(518.f, 818.f)};
		a.round = Round(r.world, L(518.f, 916.f), L(518.f, 818.f));
		ways.push_back(a);
		Passage b; b.name = "long cedar over the shrine road"; b.who = Mount::Bracken; b.only = true;
		b.by = {L(156.f, 741.3f), L(168.f, 743.3f), Vec3(176.f, 744.6f, 80.8f) * kM, Vec3(202.3f, 748.8f, 80.f) * kM, Vec3(229.f, 753.2f, 79.2f) * kM, L(238.f, 754.7f), L(250.f, 756.6f)};
		b.round = Round(r.world, L(156.f, 741.3f), L(250.f, 756.6f));
		ways.push_back(b);
	}
	const auto Marks = [&](float x0, float x1, float y0, float y1)
	{
		// The bars themselves, in order.
		std::vector<Vec3> out;
		for (const Placement& p : r.world.items) { if ((p.piece == Piece::Shoal || p.piece == Piece::MudBank) && p.pos.x > x0 * kM && p.pos.x < x1 * kM && p.pos.y > y0 * kM && p.pos.y < y1 * kM) { out.push_back(p.pos); } }
		return out;
	};
	{
		Passage a; a.name = "drowned causeway"; a.who = Mount::Rill; a.only = false;
		a.by = {L(-1199.f, 344.f)};
		for (const Vec3& v : Marks(-1230.f, -1080.f, 340.f, 600.f)) { a.by.push_back(v); }
		a.by.insert(a.by.begin() + 4, Vec3(-1202.f * kM + 640.f, 470.f * kM - 500.f, 150.f));
		a.by.push_back(L(-1099.f, 567.f)); a.by.push_back(L(-1090.f, 572.f));
		ways.push_back(a);
		Passage b; b.name = "salt bars"; b.who = Mount::Rill; b.only = false;
		b.by = {L(-978.f, 308.f)};
		for (const Vec3& v : Marks(-1000.f, -940.f, 310.f, 480.f)) { b.by.push_back(v); }
		b.by.push_back(L(-971.f, 474.f)); b.by.push_back(L(-970.f, 484.f));
		ways.push_back(b);
	}
	for (Passage& w : ways)
	{
		float t[2] = {}, back[2] = {};
		for (const bool home : {false, true})
		{
			std::vector<Vec3> by = w.by;
			if (home) { std::reverse(by.begin(), by.end()); }
			for (int k = 0; k < 2; ++k)
			{
				const Mount m = k ? Mount::Sable : w.who;
				CHECK(r.Up(m, by[0], DirYaw(by[1] - by[0])));
				const Rider::Run_ run = r.Follow(by, 90.f, true, true, 300.f);
				(home ? back : t)[k] = run.there && r.g.Riding() ? run.time : -1.f;
				if (!run.there || !r.g.Riding()) { std::printf("    %s ends at %.1f, %.1f, %.1f, riding %d\n", Name(m), D(run.end.x / kM), D(run.end.y / kM), D(run.end.z / kM), r.g.Riding()); }
				r.Off();
			}
		}
		std::printf("  %-32s %-8s %5.1f s, back %5.1f s. Sable %5.1f s, back %5.1f s\n", w.name, Name(w.who), D(t[0]), D(back[0]), D(t[1]), D(back[1]));
		CHECKM(t[0] > 0.f && back[0] > 0.f, "%s cannot use the %s", Name(w.who), w.name);
		if (!w.only) { CHECKM(t[1] > t[0] * 1.45f && back[1] > back[0] * 1.45f, "Sable is as fast over the %s", w.name); continue; }
		CHECKM(t[1] < 0.f && back[1] < 0.f, "Sable crosses the %s", w.name);
		CHECK(!w.round.empty());
		if (w.round.empty()) { continue; }
		CHECK(r.Up(Mount::Sable, w.round[0], DirYaw(w.round[1] - w.round[0])));
		const Rider::Run_ run = r.Follow(w.round, 200.f, true, false, 380.f);
		std::printf("  %-32s Sable %5.1f s over %.0f m\n", "  the way round", D(run.time), D(run.way / kM));
		CHECKM(run.there && run.time > t[0] * 1.6f, "the way round takes %.1f s, there %d, ends at %.0f, %.0f", D(run.time), run.there, D(run.end.x / kM), D(run.end.y / kM));
		r.Off();
	}
	// The sea closes both of the wolf's ways again. There is a word of warning, and nobody drowns: the wolf waits on dry ground.
	{
		const std::vector<Vec3>& by = ways[2].by;
		CHECK(r.Up(Mount::Rill, by[0], DirYaw(by[1] - by[0])));
		(void)r.Follow({by[1], by[2]}, 30.f, true, false, 300.f);
		CHECK(r.g.Riding() && r.g.footing.on == Going::Shallow);
		const int warned = r.Said(NoteKind::Hint, "tide is turning");
		r.g.tideLeft = 21.f;
		for (int i = 0; i < 90; ++i) { r.Rig::Tick(); }
		CHECKM(r.Said(NoteKind::Hint, "tide is turning") == warned + 1, "no word of the tide");
		for (int i = 0; i < 60 * 30; ++i) { r.g.duel.ClearFoes(); r.Rig::Tick(); }
		CHECK(r.g.tideHigh); CHECKM(!r.g.stride.Riding() && r.g.phase == Phase::Play && r.g.duel.hero.hp > 0.f, "the tide leaves her in the saddle");
		CHECKM(!r.g.steed.Out() || r.g.steed.pos.z > World::WaterAt(r.g.steed.pos.x, r.g.steed.pos.y) - 160.f, "the wolf is under water");
		r.g.tideLeft = 0.f; r.Rig::Tick(); CHECK(!r.g.tideHigh);
	}
	// On foot nobody is shut out of either bank: the trunks can be climbed over, the shoals waded.
	for (const Passage& w : ways)
	{
		r.Teleport(w.by[0], DirYaw(w.by[1] - w.by[0])); r.Run(0.4f);
		std::vector<Vec3> by = w.by;
		const float from = r.time;
		size_t i = 0;
		while (i < by.size() && r.time - from < 120.f)
		{
			if (Dist2D(by[i], r.g.stride.pos) < 260.f) { ++i; continue; }
			Pad p; p.move = Norm(Flat(by[i] - r.g.stride.pos)); p.sprint = true;
			const RayHit h = r.world.Ray(r.g.stride.pos + Vec3(0.f, 0.f, 90.f), r.g.stride.pos + Vec3(0.f, 0.f, 90.f) + p.move * 130.f);
			static int beat = 0; ++beat;
			p.jumpHeld = true; p.jump = h.hit && h.normal.z < 0.5f && beat % 20 == 0;
			r.Safe(); r.Tick(p);
		}
		std::printf("  %-32s on foot %5.1f s\n", w.name, D(i >= by.size() ? r.time - from : -1.f));
		CHECKM(i >= by.size(), "no way on foot over the %s, %s in phase %d, act %d, point %zu, stopped at %.1f, %.1f, %.1f", w.name, GaitName(r.g.stride.gait), static_cast<int>(r.g.phase), static_cast<int>(r.g.duel.hero.act), i, D(r.g.stride.pos.x / kM), D(r.g.stride.pos.y / kM), D(r.g.stride.pos.z / kM));
	}
}

static bool Reload(Rig& r) { const std::string t = r.g.SaveText(); std::string e; const bool ok = r.g.LoadGame(t, "", e) && r.g.SaveText() == t; r.Run(0.2f); return ok; }
/** Never two of one kind, and never more than one that belongs to her. */
static bool Single(const Rig& r) { return !(r.g.steed.Out() && r.g.guest.Out() && r.g.steed.who == r.g.guest.who); }
/** Stands still until the animal has come and offers a hand. */
static bool Befriend(Rig& r, Mount m, float* took = nullptr)
{
	const float t0 = r.time;
	while (r.time - t0 < 40.f && r.g.prompt.verb != Verb::Greet) { r.g.duel.ClearFoes(); r.Tick(); if (!Single(r)) { return false; } }
	if (took) { *took = r.time - t0; }
	return r.Press(Verb::Greet) && r.g.prog.Has(m);
}

static void Won()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.g.view = {};
	Game& g = r.g;
	const auto Layer1 = [&](Layer l) { return r.world.layers.test(static_cast<size_t>(l)); };
	// ---- Bracken ----
	{
		CHECK(!g.prog.Has(Mount::Bracken) && Layer1(Layer::SnareSet) && !Layer1(Layer::SnareCut));
		CHECKM(r.Touch("woodward", Verb::Talk), "cannot talk to the woodward"); CHECK(g.quests.Active("snare"));
		CHECK(!g.quests.Markers("snare").empty());
		const Vec3 stag = r.world.FindThing("snare-stag")->pos;
		// There by foot from the shrine, not by magic.
		r.Teleport(r.world.FindThing("shrine-cedar")->pos + Vec3(300.f, 0.f, 40.f)); r.Run(0.3f);
		CHECKM(r.Walk(stag, 260.f, 700.f), "no way up to the snare, stopped at %.0f, %.0f", D(g.stride.pos.x / kM), D(g.stride.pos.y / kM));
		r.Run(1.f);
		CHECKM(g.guest.Out() && g.guest.who == Mount::Bracken && Dist2D(g.guest.pos, stag) < 60.f, "the stag is not in the snare");
		CHECK(r.Clear(200.f)); r.Run(1.f);
		CHECKM(g.quests.Current("snare") && g.quests.Current("snare")->goal == Goal::Use, "step: %s", g.quests.Line("snare").c_str());
		CHECK(Reload(r));
		for (int i = 1; i <= 3; ++i) { CHECKM(r.Touch("snare-rope-" + std::to_string(i), Verb::Use, true), "cannot reach rope %d", i); r.Run(0.3f); if (i == 2) { CHECK(Reload(r)); CHECK(g.prog.quests["snare"].got.size() == 2); } }
		CHECK(Layer1(Layer::SnareCut) && !Layer1(Layer::SnareSet));
		CHECK(Reload(r)); CHECK(Layer1(Layer::SnareCut) && !Layer1(Layer::SnareSet) && !g.prog.Has(Mount::Bracken));
		r.Teleport(stag + YawDir(100.f) * 900.f); r.Run(1.f);
		CHECK(g.guest.Out() && g.guest.who == Mount::Bracken && g.meet.free);
		// Running at him does no good.
		{
			const Vec3 was = g.guest.pos;
			for (int i = 0; i < 130; ++i) { Pad p; p.move = Norm(Flat(g.guest.pos - g.stride.pos)); p.sprint = true; r.Tick(p); }
			CHECKM(g.prompt.verb != Verb::Greet, "he lets her run up to him"); CHECKM(Dist2D(was, g.guest.pos) > 120.f || r.Said(NoteKind::Hint, "shies") > 0, "he does not shy");
		}
		float took = 0.f;
		const float xp = static_cast<float>(g.prog.xp + g.prog.level * 100000);
		CHECKM(Befriend(r, Mount::Bracken, &took), "he does not come, trust %.2f, %.0f cm off", D(g.meet.trust), D(Dist2D(g.guest.pos, g.stride.pos)));
		std::printf("  Bracken comes in %.1f s\n", D(took));
		r.Run(0.2f);
		CHECK(g.quests.Done("snare") && g.prog.mount == Mount::Bracken && static_cast<float>(g.prog.xp + g.prog.level * 100000) > xp && !g.guest.Out());
		CHECK(g.steed.Out() && g.steed.who == Mount::Bracken && r.Said(NoteKind::Title, "Bracken") >= 1 && r.saves > 0);
		for (int i = 0; i < 200 && !g.steed.Near(g.stride.pos); ++i) { Pad p; p.move = Norm(Flat(g.steed.pos - g.stride.pos)); r.Tick(p); }
		Pad p; p.mount = true; r.Tick(p); r.Run(0.7f); CHECK(g.Riding() && g.steed.who == Mount::Bracken);
		CHECK(Reload(r)); CHECK(g.prog.Has(Mount::Bracken) && g.prog.mount == Mount::Bracken && g.quests.Done("snare") && Layer1(Layer::SnareCut) && !g.guest.Out());
		r.Teleport(stag + Vec3(500.f, 0.f, 60.f)); r.Run(2.f); CHECKM(!g.guest.Out(), "a second stag stands in the snare");
		CHECK(r.Touch("woodward", Verb::Talk));
	}
	// ---- Rill ----
	{
		CHECK(Layer1(Layer::BeaconDark) && !Layer1(Layer::BeaconLit));
		CHECKM(r.Touch("beacon-keeper", Verb::Talk), "cannot talk to the keeper's widow"); CHECK(g.quests.Active("beacon"));
		CHECKM(r.Touch("beacon-oil", Verb::Use, true), "cannot walk to the oil"); CHECK(Reload(r));
		const Vec3 wolf = r.world.FindThing("beacon-wolf")->pos;
		// At high water nobody lights it.
		while (!g.tideHigh) { r.Tick(); }
		g.tideLeft = 1e9f;
		CHECK(r.Touch("beacon-fire", Verb::Use)); CHECK(r.Said(NoteKind::Denied, "over the wick") == 1 && !Layer1(Layer::BeaconLit));
		r.Teleport(r.world.FindThing("beacon-oil")->pos + Vec3(200.f, 0.f, 60.f)); g.tideLeft = 0.f; r.Tick(); CHECK(!g.tideHigh); g.tideLeft = 1e9f; r.Run(0.5f);
		CHECKM(r.Walk(wolf, 200.f, 500.f), "no wading out to the rock, stopped at %.0f, %.0f, %.0f", D(g.stride.pos.x / kM), D(g.stride.pos.y / kM), D(g.stride.pos.z));
		r.Run(1.f); CHECKM(g.guest.Out() && g.guest.who == Mount::Rill, "no wolf on the rock");
		CHECKM(r.Touch("beacon-fire", Verb::Use, true), "no way up to the beacon, stopped at %.1f, %.1f, %.1f", D(g.stride.pos.x / kM), D(g.stride.pos.y / kM), D(g.stride.pos.z / kM));
		r.Run(0.3f); CHECK(Layer1(Layer::BeaconLit) && !Layer1(Layer::BeaconDark)); CHECK(Reload(r)); CHECK(Layer1(Layer::BeaconLit));
		r.Teleport(wolf + YawDir(250.f) * 700.f); r.Run(1.f);
		float took = 0.f;
		CHECKM(Befriend(r, Mount::Rill, &took), "she does not come, trust %.2f, %.0f cm off", D(g.meet.trust), D(Dist2D(g.guest.pos, g.stride.pos)));
		std::printf("  Rill comes in %.1f s\n", D(took));
		CHECK(g.quests.Done("beacon") && g.prog.mount == Mount::Rill && g.steed.who == Mount::Rill);
		bool stop = false;
		for (const Stop& s : g.Stops()) { stop = stop || std::string(s.id) == "outer-pier"; }
		CHECKM(stop, "the outer pier did not open");
		CHECK(Reload(r)); CHECK(g.prog.Has(Mount::Rill) && g.prog.Has(Mount::Bracken) && g.prog.Has(Mount::Sable) && !g.prog.Has(Mount::Flint));
	}
	// ---- The three of the second shore: the meeting and the reward stand ready for their quests ----
	{
		for (const Mount m : {Mount::Flint, Mount::Slate, Mount::Veil})
		{
			r.Teleport(OnLand(300.f, 100.f), 90.f); r.Run(0.5f); r.Clear(60.f);
			const Vec3 at = OnLand(300.f, 111.f);
			g.Introduce(m, at, 200.f);
			CHECK(g.meet.On() && g.guest.Out() && g.guest.who == m && !g.prog.Has(m));
			float took = 0.f;
			CHECKM(Befriend(r, m, &took), "%s does not come, trust %.2f, %.0f cm off", Name(m), D(g.meet.trust), D(Dist2D(g.guest.pos, g.stride.pos)));
			std::printf("  %s comes in %.1f s\n", Name(m), D(took));
			CHECK(!g.meet.On() && g.prog.mount == m && g.steed.who == m && Single(r));
			r.Run(3.f);
		}
		CHECK(Reload(r)); for (int i = 0; i < kMounts; ++i) { CHECK(g.prog.Has(M(i))); }
		// Without a scene the reward alone is enough, and it can be given only once.
		Rig q; q.g.NewGame(); q.g.SkipIntro(); q.g.view = {}; q.g.Grant(Mount::Veil); CHECK(q.g.prog.Has(Mount::Veil) && q.Said(NoteKind::Title, "Veil") == 0); q.Run(0.1f); CHECK(q.Said(NoteKind::Title, "Veil") == 1 && q.saves > 0);
		q.g.Introduce(Mount::Veil, q.g.stride.pos, 0.f); CHECK(!q.g.meet.On() && !q.g.guest.Out());
	}
}

/** Chooses on the wheel: the sector of a mount, or the one that dismisses. */
static void Choose(Rig& r, int sector)
{
	const float a = 2.f * kPi * static_cast<float>(sector) / static_cast<float>(Game::kSectors);
	Pad p; p.wheel = 2; p.pointX = std::sin(a) * 200.f; p.pointY = std::cos(a) * 200.f;
	r.Tick(p); CHECKM(r.g.wheelPick == sector, "picked %d, wanted %d, phase %d, act %d", r.g.wheelPick, sector, static_cast<int>(r.g.phase), static_cast<int>(r.g.duel.hero.act)); r.Tick();
}
static void Kept()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.g.view = {};
	Game& g = r.g;
	Cast cast;
	for (int i = 0; i < kMounts; ++i) { g.prog.mounts |= 1u << i; }
	r.Teleport(OnLand(300.f, 100.f), 90.f); r.Run(0.6f); r.Clear(60.f);
	const auto Watch = [&](float s)
	{
		int most = 0;
		bool single = true;
		for (float t = 0.f; t < s; t += 1.f / 60.f)
		{
			r.Tick(); cast.Tick(1.f / 60.f, g);
			int n = 0;
			// His own. Travellers on the road may have horses as well.
			for (const std::unique_ptr<Body>& b : cast.bodies) { n += b->steed && b->seen && b->key < Cast::kRoadKey ? 1 : 0; }
			most = std::max(most, n); single = single && Single(r);
		}
		CHECKM(single, "two of one animal"); return most;
	};
	// One after another. Each one that is called sends the last one away, on its own feet.
	for (int i = 0; i < kMounts; ++i)
	{
		Choose(r, i);
		CHECKM(g.steed.who == M(i) && g.prog.mount == M(i), "%s was not called", Name(M(i)));
		if (i > 0) { CHECKM(g.guest.Out() && g.guest.who == M(i - 1) && g.guest.state == Ride::Leaving, "%s did not leave", Name(M(i - 1))); }
		const int most = Watch(3.2f);
		CHECKM(most <= 2, "%d animals", most); CHECKM(!g.guest.Out(), "%s never left", Name(g.guest.who));
		CHECKM(g.steed.state == Ride::Waiting, "%s did not arrive", Name(M(i)));
		CHECKM(Dist2D(g.steed.pos, g.stride.pos) < 1200.f, "%s stands %.0f away", Name(M(i)), D(Dist2D(g.steed.pos, g.stride.pos)));
	}
	// Changing one's mind at once: the one on its way out turns round. No third body, no twin.
	Choose(r, 0); Watch(0.3f); Choose(r, 5); CHECK(g.steed.who == Mount::Veil && g.guest.who == Mount::Sable); CHECK(Watch(0.5f) <= 2); Watch(3.f);
	// In the saddle: the wheel changes mounts there too, when they stand.
	const auto Up = [&]
	{
		for (int k = 0; k < 3 && !g.Riding(); ++k)
		{
			for (int i = 0; i < 300 && !g.steed.Near(g.stride.pos); ++i) { Pad p; p.move = Norm(Flat(g.steed.pos - g.stride.pos)); r.Tick(p); }
			Pad p; p.mount = true; r.Tick(p); r.Run(0.7f);
			for (int i = 0; i < 240 && !g.Riding() && g.steed.state != Ride::Waiting; ++i) { r.Tick(); }
		}
		return g.Riding();
	};
	CHECK(Up()); Choose(r, 1); Watch(3.5f); CHECK(!g.Riding() && g.steed.who == Mount::Bracken && g.steed.state == Ride::Waiting);
	// Saved in the saddle.
	CHECK(Up()); CHECK(Reload(r)); CHECK(!g.Riding() && !g.stride.Riding() && g.prog.mount == Mount::Bracken && !g.guest.Out());
	Choose(r, 2); Watch(3.f); CHECK(Up() && g.steed.who == Mount::Rill);
	// Travel from the saddle.
	r.Teleport(OnLand(0.f, -60.f), 90.f); r.Run(0.5f); CHECK(!g.Riding() && !g.stride.Riding() && !g.guest.Out() && g.prog.mount == Mount::Rill);
	Choose(r, 2); Watch(3.2f); CHECK(Up() && g.steed.who == Mount::Rill);
	// Death in the saddle.
	r.g.duel.hero.invuln = 0.f; r.g.stride.landDamage = 99999.f; r.Run(0.5f); CHECK(g.phase == Phase::Dead && !g.Riding() && !g.stride.Riding()); r.Run(5.f);
	for (int i = 0; i < 900 && g.phase != Phase::Play; ++i) { r.Tick(); }
	CHECKM(g.phase == Phase::Play && !g.Riding() && !g.stride.Riding(), "phase %d", static_cast<int>(g.phase)); CHECK(g.prog.Has(Mount::Rill) && Single(r));
	// A bell's arena, with every one of them.
	const Arena& a = r.world.arenas[0];
	for (int i = 0; i < kMounts; ++i)
	{
		g.duel.EndBoss(); g.duel.ClearFoes(); g.prog.mount = M(i);
		r.Teleport(a.gate, DirYaw(a.pos - a.gate)); r.Run(0.6f);
		if (g.duel.boss.Active()) { CHECKM(false, "the fight began at the gate"); break; }
		Choose(r, i); for (int k = 0; k < 240 && g.steed.state != Ride::Waiting; ++k) { r.Tick(); }
		CHECKM(Up(), "%s cannot be mounted at the gate", Name(M(i)));
		for (int k = 0; k < 900 && !g.duel.boss.Active(); ++k) { Pad p; p.move = Norm(Flat(a.pos - g.stride.pos)); r.Tick(p); }
		CHECKM(g.duel.boss.Active() && !g.Riding() && !g.stride.Riding(), "%s rode into the arena", Name(M(i)));
		CHECKM(Dist2D(g.steed.pos, a.pos) > a.radius || !g.steed.Out(), "%s is in the arena", Name(M(i)));
		const int no = r.Said(NoteKind::Denied, "cannot come"); Pad p; p.mount = true; r.Tick(p); r.Tick(); CHECK(r.Said(NoteKind::Denied, "cannot come") == no + 1);
	}
	// A new game knows only Sable. Older saves are read in Odd.
	{
		Rig q; q.g.NewGame(); q.g.SkipIntro(); q.g.view = {};
		CHECK(q.g.prog.Has(Mount::Sable) && !q.g.prog.Has(Mount::Bracken));
		CHECK(Reload(q)); CHECK(q.g.prog.Has(Mount::Sable));
	}
	// Dismissing.
	g.duel.EndBoss(); g.duel.ClearFoes(); r.Teleport(OnLand(300.f, 100.f), 90.f); r.Run(0.6f); r.Clear(60.f);
	Choose(r, 3); Watch(3.f); CHECK(g.steed.who == Mount::Flint && g.steed.state == Ride::Waiting); Choose(r, Game::kDismiss); Watch(3.f); CHECK(!g.steed.Out() && !g.guest.Out());
}

/** Things done in the wrong order, at the wrong moment, or by someone who tries to get round the rules. */
static void Odd()
{
	Rider r;
	Game& g = r.g;
	g.prog.mounts = (1u << kMounts) - 1u;
	Vec3 field;
	CHECK(Field(r.world, Going::Firm, 5000.f, -150000.f, 150000.f, -150000.f, 150000.f, field));
	const auto Ring = [&] { const float a = DirYaw(g.stride.pos - field); Pad p; p.move = Norm(Flat(field + YawDir(a + 14.f) * 5000.f - g.stride.pos)); p.sprint = true; r.Safe(); r.Tick(p); };
	const auto Change = [&](Mount m)
	{
		for (int i = 0; i < 90; ++i) { Pad p; p.slideHeld = true; r.Safe(); r.Tick(p); }
		Choose(r, static_cast<int>(m));
		for (int i = 0; i < 260 && g.steed.state != Ride::Waiting; ++i) { r.Safe(); r.Tick(); }
		for (int i = 0; i < 300 && !g.steed.Near(g.stride.pos); ++i) { Pad p; p.move = Norm(Flat(g.steed.pos - g.stride.pos)); r.Safe(); r.Tick(p); }
		Pad p; p.mount = true; r.Tick(p); for (int i = 0; i < 40; ++i) { r.Safe(); r.Tick(); }
		return g.Riding() && g.steed.who == m;
	};
	// Each has its own breath. A blown horse does not blow the next one, and is still short of breath when she is called back.
	{
		const Vec3 at = field + Vec3(5000.f, 0.f, 0.f);
		CHECK(r.Up(Mount::Sable, {at.x, at.y, World::Height(at.x, at.y) + 4.f}, 90.f));
		g.footing.wind = 0.05f;
		for (int i = 0; i < 60 * 12 && !g.footing.spent; ++i) { Ring(); }
		CHECKM(g.footing.spent && g.Riding(), "Sable still has %.2f", D(g.footing.wind));
		CHECK(Change(Mount::Flint));
		CHECKM(!g.footing.spent && g.footing.wind > 0.99f, "Flint comes with Sable's breath: %.2f", D(g.footing.wind));
		const float t0 = r.time;
		while (r.time - t0 < 8.f && g.stride.Pace() < 1500.f) { Ring(); }
		CHECKM(r.time - t0 < 3.2f, "Flint gallops only after %.1f s", D(r.time - t0));
		CHECK(Change(Mount::Sable));
		CHECKM(g.footing.wind > 0.3f && g.footing.wind < 0.97f, "Sable's breath after standing apart: %.2f", D(g.footing.wind));
		g.footing.wind = 0.f; g.footing.spent = true;
		r.Teleport(field, 0.f); r.Tick(); CHECKM(g.footing.wind > 0.99f && !g.footing.spent, "a journey does not rest her");
	}
	// Won while she sits on another. The seat stays under her, and the new one comes when it is called.
	{
		CHECK(r.Up(Mount::Sable, field, 0.f));
		g.prog.mounts &= ~(1u << static_cast<int>(Mount::Flint));
		g.Introduce(Mount::Flint, field + Vec3(700.f, 0.f, 0.f), 180.f); r.Tick(); CHECK(g.guest.Out() && g.guest.who == Mount::Flint);
		g.Grant(Mount::Flint);
		int split = 0;
		for (int i = 0; i < 240; ++i) { Pad p; p.move = {1.f, 0.f, 0.f}; r.Safe(); r.Tick(p); split += g.Riding() != g.stride.Riding() ? 1 : 0; }
		CHECKM(split == 0 && g.Riding() && g.steed.who == Mount::Sable, "%d frames without a seat", split);
		CHECK(!g.guest.Out() && !g.meet.On() && g.prog.Has(Mount::Flint));
		CHECK(Change(Mount::Flint));
		r.Off();
	}
	// An animal that was introduced waits through a journey and a death, does not keep others from being met, and comes back into sight.
	{
		g.prog.mounts = 1u; g.prog.mount = Mount::Sable;
		const Vec3 at = OnLand(300.f, 111.f), stag = r.world.FindThing("snare-stag")->pos;
		r.Teleport(OnLand(300.f, 95.f), 90.f); r.Run(0.6f); r.Clear(60.f);
		g.Introduce(Mount::Flint, at, 200.f); r.Tick(); CHECK(g.guest.Out() && g.guest.who == Mount::Flint);
		r.Teleport(stag + YawDir(100.f) * 1500.f); r.Run(1.2f);
		CHECKM(g.guest.Out() && g.guest.who == Mount::Bracken, "Flint keeps the stag out of his snare");
		r.Teleport(OnLand(300.f, 95.f), 90.f); r.Run(1.2f);
		CHECKM(g.guest.Out() && g.guest.who == Mount::Flint && Dist2D(g.guest.pos, at) < 60.f, "Flint is gone after a journey");
		g.duel.hero.invuln = 0.f; g.stride.landDamage = 99999.f; r.Run(0.5f); CHECK(g.phase == Phase::Dead);
		for (int i = 0; i < 1500 && g.phase != Phase::Play; ++i) { r.Tick(); }
		r.Teleport(OnLand(300.f, 95.f), 90.f); r.Run(1.2f); CHECKM(g.guest.Out() && g.guest.who == Mount::Flint, "Flint is gone after a death");
		// He is as solid as any horse: she cannot walk through him.
		float near = 1e9f;
		for (int i = 0; i < 500; ++i) { g.meet.trust = 0.f; Pad p; p.move = Norm(Flat(g.guest.pos - g.stride.pos)) * 0.45f; r.Tick(p); near = std::min(near, Dist2D(g.guest.pos, g.stride.pos)); }
		CHECKM(near < 200.f && near > 45.f, "she comes within %.0f cm of his middle", D(near));
		CHECK(Befriend(r, Mount::Flint)); r.Run(3.f);
		r.Teleport(OnLand(300.f, 95.f), 90.f); r.Run(1.2f); CHECKM(!g.guest.Out(), "a second Flint waits"); CHECK(Reload(r)); r.Run(1.f); CHECK(!g.guest.Out());
	}
	// Sent off or won, an animal keeps its body: it neither blinks out nor starts to stand anew.
	{
		g.prog.mounts = (1u << kMounts) - 1u;
		r.Teleport(OnLand(300.f, 100.f), 90.f); r.Run(0.6f); r.Clear(60.f);
		Cast cast;
		const auto Faint = [&](Mount m) { float low = 1.f; bool any = false; for (const std::unique_ptr<Body>& b : cast.bodies) { if (b->steed && b->seen && b->look == LookOf(m)) { any = true; low = std::min(low, b->fade); } } return any ? low : -1.f; };
		Choose(r, 0); for (int i = 0; i < 200; ++i) { r.Tick(); cast.Tick(1.f / 60.f, g); }
		CHECK(Faint(Mount::Sable) > 0.99f);
		Choose(r, 2);
		float low = 1.f;
		for (int i = 0; i < 60; ++i) { r.Tick(); cast.Tick(1.f / 60.f, g); low = std::min(low, Faint(Mount::Sable)); }
		CHECKM(low > 0.99f && g.guest.who == Mount::Sable, "Sable fades to %.2f when she is sent off", D(low));
		CHECKM(Faint(Mount::Rill) > 0.99f, "Rill does not come into sight");
		r.Run(3.f);
	}
	// One that cannot come does not cost her the one that is there.
	{
		g.prog.mounts = (1u << kMounts) - 1u;
		r.Teleport(OnLand(300.f, 100.f), 90.f); r.Run(0.6f); r.Clear(60.f);
		Choose(r, 0); r.Run(3.2f); CHECK(g.steed.who == Mount::Sable && g.steed.state == Ride::Waiting);
		g.trial.id = "trial-somewhere"; g.trial.limit = 100.f;
		const int no = r.Said(NoteKind::Denied, "cannot come");
		Choose(r, 2); CHECKM(r.Said(NoteKind::Denied, "cannot come") == no + 1 && g.steed.Out() && g.steed.who == Mount::Sable && !g.guest.Out(), "Sable leaves although Rill cannot come");
		g.trial = Trial();
	}
	// Horses stop before a long trunk by themselves. They do not need its boughs in the way for that.
	for (const Mount m : {Mount::Sable, Mount::Flint})
	{
		const std::vector<std::vector<Vec3>> ends = {{OnLand(518.f, 916.f), OnLand(518.f, 904.f), Vec3(518.f, 890.f, 118.6f) * kM}, {OnLand(156.f, 741.3f), OnLand(168.f, 743.3f), Vec3(182.f, 745.5f, 80.6f) * kM}};
		for (const std::vector<Vec3>& by : ends)
		{
			CHECK(r.Up(m, by[0], DirYaw(by[1] - by[0])));
			const int no = r.Said(NoteKind::Denied, "will not go on");
			int on = 0;
			for (int i = 0; i < 60 * 7; ++i) { Pad p; p.move = Norm(Flat((i < 90 ? by[1] : by[2]) - g.stride.pos)); p.sprint = i < 120; r.Safe(); r.Tick(p); on += g.stride.floorTags & ST_Trail ? 1 : 0; }
			CHECKM(on == 0 && r.Said(NoteKind::Denied, "will not go on") > no, "%s stands on the trunk for %d frames", Name(m), on);
			r.Off();
		}
	}
	// The loose face again, for a rider who keeps leaping. Whoever ends up there gets off again.
	{
		const Vec3 face(-1900.f * kM, -300.f * kM + 20000.f, 60.f);
		r.world.PutAt(Piece::Scree, face, 0.f);
		r.world.PutAt(Piece::Skerry, face + Vec3(1540.f, 1260.f, 1800.f), 0.f);
		r.world.PutAt(Piece::Skerry, face + Vec3(-1560.f, -1700.f, 0.f), 0.f);
		r.world.BuildSolids();
		const auto At = [&](float x, float y, float z) { return face + Vec3(x, y, z); };
		const std::vector<Vec3> way = {At(-560.f, -1000.f, 30.f), At(-560.f, 1060.f, 600.f), At(-540.f, 1300.f, 600.f), At(0.f, 1300.f, 600.f), At(0.f, -1060.f, 1200.f), At(20.f, -1300.f, 1200.f), At(560.f, -1300.f, 1200.f), At(560.f, 1060.f, 1800.f), At(1300.f, 1300.f, 1800.f)};
		for (int m = 0; m < kMounts; ++m)
		{
			if (M(m) == Mount::Slate) { continue; }
			CHECK(r.Up(M(m), At(-1100.f, -1900.f, 10.f), 60.f));
			size_t i = 0;
			float high = 0.f;
			const float t0 = r.time;
			for (int k = 0; r.time - t0 < 45.f && i < way.size(); ++k)
			{
				if (Dist2D(way[i], g.stride.pos) < 200.f) { ++i; continue; }
				Pad p; p.move = Norm(Flat(way[i] - g.stride.pos)); p.jump = p.jumpHeld = k % 30 == 0; r.Safe(); r.Tick(p); high = std::max(high, g.stride.pos.z - face.z);
			}
			std::printf("  scree    %-8s leaping gets %5.0f cm up in %4.1f s\n", Name(M(m)), D(high), D(r.time - t0));
			CHECKM(high < 640.f, "%s leaps %.0f up the scree", Name(M(m)), D(high));
			// Set down in the middle of it, she may still come down again.
			while (!g.stride.grounded) { r.Tick(); } g.stride.pos = At(-560.f, 200.f, 400.f); g.stride.vel = {}; for (int k = 0; k < 40; ++k) { r.Safe(); r.Tick(); }
			CHECK((g.stride.floorTags & ST_Scree) != 0u && g.Riding());
			const float t1 = r.time;
			while (r.time - t1 < 20.f && (g.stride.floorTags & ST_Scree)) { Pad p; p.move = Norm(Flat(At(-560.f, -1700.f, 0.f) - g.stride.pos)); r.Safe(); r.Tick(p); }
			CHECKM(!(g.stride.floorTags & ST_Scree) && g.Riding() && g.stride.pos.z < face.z + 60.f, "%s is stuck on the scree at %.0f", Name(M(m)), D(g.stride.pos.z - face.z));
			r.Off();
		}
		// Called by someone who stands on it: only the ram waits on loose ground.
		for (const Mount m : {Mount::Sable, Mount::Slate})
		{
			g.prog.mount = m; r.Teleport(At(-560.f, 60.f, 420.f), 90.f); r.Run(0.5f);
			Pad p; p.mount = true; r.Tick(p); for (int i = 0; i < 260 && g.steed.state != Ride::Waiting; ++i) { r.Safe(); r.Tick(); }
			const RayHit h = r.world.Ray(g.steed.pos + Vec3(0.f, 0.f, 120.f), g.steed.pos - Vec3(0.f, 0.f, 120.f));
			CHECKM(g.steed.Out() && h.hit && ((h.tags & ST_Scree) != 0u) == (m == Mount::Slate), "%s waits on the wrong ground", Name(m));
		}
	}
	// The places where two of them wait are no notes to read, so nothing shines there.
	{
		Cast cast; Effects fx;
		const auto Gold = [&](const Vec3& at)
		{
			r.Teleport(at + Vec3(900.f, 0.f, 60.f)); r.Run(0.3f); cast.Tick(1.f / 60.f, g); fx.Tick(1.f / 60.f, g, cast); fx.Build(at + Vec3(900.f, 0.f, 200.f), {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, g);
			int n = 0;
			for (const FxVertex& v : fx.quads[0]) { n += Dist(v.p, at + Vec3(0.f, 0.f, 60.f)) < 45.f && v.c.r > 2.f && v.c.b < v.c.g ? 1 : 0; }
			return n;
		};
		CHECKM(Gold(r.world.FindThing("note-far-bank")->pos) > 0, "an unread note does not shine");
		for (const char* id : {"snare-stag", "beacon-wolf"}) { CHECKM(Gold(r.world.FindThing(id)->pos) == 0, "%s shines like a note", id); }
	}
	// Rain stands on the paving, and a hoof can be heard in it.
	{
		Vec3 a, b;
		const auto Paved = [](const Vec3& p) { return StuffAt({p.x, p.y, World::Height(p.x, p.y)}, 0u, -1e9f) == Stuff::Stone; };
		for (const std::vector<Vec3>& road : r.world.roads) { for (size_t i = 0; i + 1 < road.size(); ++i) { if (World::RegionAt(road[i]) == Region::Crownreach && Paved(road[i]) && Paved(Mix(road[i], road[i + 1], 0.3f)) && Dist2D(road[i], road[i + 1]) > Dist2D(a, b)) { a = road[i]; b = road[i + 1]; } } }
		CHECK(r.Up(Mount::Sable, OnLand(Mix(a, b, 0.2f).x / kM, Mix(a, b, 0.2f).y / kM), DirYaw(b - a)));
		Cast cast;
		int wet = 0, dry = 0;
		for (int i = 0; i < 180; ++i) { Pad p; p.move = Norm(Flat(b - a)); r.Safe(); r.Tick(p); cast.Tick(1.f / 60.f, g); for (const Cast::Hoof& h : cast.hooves) { wet += h.on == Stuff::Water ? 1 : 0; dry += h.on == Stuff::Stone ? 1 : 0; } }
		CHECKM(g.duel.raining && wet > 8 && dry == 0, "raining %d, %d wet steps, %d dry", g.duel.raining, wet, dry);
		r.Off();
	}
	// A save from before there were other mounts, and one that names a mount she does not own.
	{
		const std::string now = g.SaveText();
		std::string body = now.substr(now.find('\n') + 1);
		const auto Cut = [&](const char* key) { const size_t i = body.find(std::string("\"") + key + "\":"); if (i == std::string::npos) { return false; } size_t e = body.find(',', i); body.erase(i, e - i + 1); return true; };
		CHECK(Cut("mounts") && Cut("mount") && Cut("called"));
		const auto Load = [&](int version) { char h[64]; std::snprintf(h, sizeof(h), "AFTERBELL-SAVE %d %08x\n", version, Checksum(body)); std::string e; return g.LoadGame(h + body, "", e); };
		CHECK(Load(3)); CHECK(g.prog.mounts == 1u && g.prog.mount == Mount::Sable && !g.Riding() && !g.guest.Out());
		body.insert(1, "\"mounts\":1022,\"mount\":\"dragon\",");
		CHECK(Load(4)); CHECKM(g.prog.mounts == (1u << kMounts) - 1u && g.prog.mount == Mount::Sable, "mounts %u", g.prog.mounts);
	}
}

int main(int argc, char** argv)
{
	const char* part = argc > 1 ? argv[1] : "";
	const auto Is = [&](const char* p) { return !*part || !std::strcmp(part, p); };
	if (Is("courses")) { Courses(); }
	if (Is("ways")) { Ways(); }
	if (Is("won")) { Won(); }
	if (Is("kept")) { Kept(); }
	if (Is("odd")) { Odd(); }
	return Done("mounts");
}
