#pragma once
// How the western regions of the second shore are furnished. Metres, like Layout.cpp.
#include "ab/World.h"
#include "ab/FarPlan.h"
#include "FarLand.h"
#include "Sites.h"
#include <cstdio>

namespace ab
{
struct Settler
{
	World& w;
	Region land;
	Rng rng;
	std::vector<Vec3> taken;      // x, y and radius of what already stands here, in metres

	Settler(World& world, Region r, uint32_t seed) : w(world), land(r), rng(seed) { w.building = r; }
	~Settler() { w.building = Region::Crownreach; }
	Settler(const Settler&) = delete;
	Settler& operator=(const Settler&) = delete;

	static Vec3 On(float x, float y, float lift = 0.f) { return OnLand(x, y, lift); }
	/** The ground or the water on it, whichever is higher, in metres. */
	static float Level(float x, float y) { return std::max(World::Height(x * kM, y * kM), World::WaterAt(x * kM, y * kM)) / kM; }
	static bool Wet(float x, float y) { return World::WaterAt(x * kM, y * kM) > World::Height(x * kM, y * kM); }
	static float Up(float x, float y) { return Norm({FarHeight(x - 1.5f, y) - FarHeight(x + 1.5f, y), FarHeight(x, y - 1.5f) - FarHeight(x, y + 1.5f), 3.f}).z; }

	void Mark(Piece p, const Vec3& at, float s) { const KitMesh& k = GetPiece(p); taken.push_back({at.x / kM, at.y / kM, Len2D(k.hi - k.lo) * 0.42f * s / kM}); }
	int Put(Piece p, float x, float y, float yaw = 0.f, float lift = 0.f, float s = 1.f, Layer l = Layer::Always) { return PutAt(p, On(x, y, lift), yaw, {s, s, s}, l); }
	int PutAt(Piece p, const Vec3& at, float yaw = 0.f, const Vec3& s = {1.f, 1.f, 1.f}, Layer l = Layer::Always) { Mark(p, at, std::max(s.x, s.y)); return w.PutAt(p, at, yaw, s, l); }
	/** Something that floats: `lift` is measured from the water. */
	int Float(Piece p, float x, float y, float yaw, float lift = 0.f, float s = 1.f) { return PutAt(p, Vec3(x, y, World::WaterAt(x * kM, y * kM) / kM + lift) * kM, yaw, {s, s, s}); }
	/** Room for something of radius `r`: off the roads, clear of plots, garrisons and everything that stands. */
	bool Open(float x, float y, float r) const
	{
		if (World::RegionAt({x * kM, y * kM, 0.f}) != land) { return false; }
		for (const Vec3& t : taken) { if (std::hypot(t.x - x, t.y - y) < t.z + r) { return false; } }
		for (int i = 0; i < kFarPlots; ++i) { if (std::hypot(Plot(i).pos.x / kM - x, Plot(i).pos.y / kM - y) < Plot(i).radius / kM + r + 3.f) { return false; } }
		for (int i = kShoreSpots; i < kSpots; ++i) { if (std::hypot(Spot(i).x - x, Spot(i).y - y) < SpotRadius(Spot(i).size) + 5.f + r) { return false; } }
		for (int i = 0; i < 9; ++i) { const Vec3 d = YawDir(45.f * static_cast<float>(i)) * (i < 8 ? r : 0.f); if (FarTread(x + d.x, y + d.y, 0.5f) != Mat::Count) { return false; } }
		return true;
	}
	/** A pinch of scenery: `count` tries inside a circle, on ground no steeper than `up`. */
	void Scatter(Piece p, float cx, float cy, float r, int count, float s0, float s1, float room, float up = 0.86f, float sink = 0.f, bool wet = false)
	{
		for (int i = 0; i < count; ++i)
		{
			const float a = rng.R(0.f, 360.f), d = r * std::sqrt(rng.F()), x = cx + d * std::cos(a * kDeg), y = cy + d * std::sin(a * kDeg), s = rng.R(s0, s1), yaw = rng.R(0.f, 360.f);
			if (Wet(x, y) != wet || Up(x, y) < up || !Open(x, y, room * s)) { continue; }
			PutAt(p, On(x, y, -sink * s), yaw, {s, s, s * rng.R(0.9f, 1.12f)});
		}
	}

	void Fight(const char* id, const char* name, float x, float y, std::vector<Foe> foes, float radius = 14.f, bool rescue = false, std::vector<Vec3> path = {}) { FightAt(id, name, On(x, y), std::move(foes), radius, rescue, std::move(path)); }
	void FightAt(const char* id, const char* name, const Vec3& at, std::vector<Foe> foes, float radius = 14.f, bool rescue = false, std::vector<Vec3> path = {}) { w.encounters.push_back({id, name, land, at, radius * kM, std::move(foes), std::move(path), rescue}); }
	void Hidden(const Vec3& at, const char* where)
	{
		int n = 0;
		for (const Thing& t : w.things) { n += t.kind == ThingKind::HiddenShrine ? 1 : 0; }
		PutAt(Piece::HiddenShrine, at, rng.R(0.f, 360.f));
		char id[24];
		std::snprintf(id, sizeof(id), "hidden-%02d", n + 1);
		w.AddThing(ThingKind::HiddenShrine, id, "Hidden shrine", land, at, 0.f, where);
	}
	void Travel(const char* id, const char* name, const FarPlot& p)
	{
		const float x = p.pos.x / kM, y = p.pos.y / kM;
		Put(Piece::Shrine, x, y, p.yaw);
		w.AddThing(ThingKind::Shrine, id, name, land, On(x, y, 0.44f), p.yaw).reach = 340.f;
		w.AddThing(ThingKind::Relic, std::string(id) + "-dummy", "Practice target", land, On(x, y) + YawDir(p.yaw + 100.f) * 700.f, p.yaw, "dummy").reach = 0.f;
	}
	void Bell(const char* id, const FarPlot& p) { Put(Piece::RegionBell, p.pos.x / kM, p.pos.y / kM, p.yaw); w.AddThing(ThingKind::RegionBell, id, p.name, land, p.pos + Vec3(0.f, 0.f, 40.f)).reach = 460.f; }
	void Look(const char* id, const FarPlot& p) { PutAt(Piece::Lookout, p.pos, p.yaw); w.AddThing(ThingKind::Lookout, id, p.name, land, p.pos + Vec3(0.f, 0.f, 20.f)).reach = 300.f; }
	Thing& Person(const char* id, const char* name, const Vec3& at, int look, const char* text, std::vector<Vec3> path = {})
	{
		Thing& t = w.AddThing(ThingKind::Resident, id, name, land, at, rng.R(0.f, 360.f), text);
		t.look = look; t.path = std::move(path);
		return t;
	}
	void Discovery(const char* id, const char* name, const Vec3& at, const char* text) { w.AddThing(ThingKind::Discovery, id, name, land, at, 0.f, text); }
	void Trial(const char* id, const char* name, float x, float y, const char* rule) { Put(Piece::Column, x, y, 0.f, 0.f, 0.4f); w.items.back().scale.z = 0.25f; w.AddThing(ThingKind::TrialStone, id, name, land, On(x + 1.2f, y), 0.f, rule); }
	void Herbs(const Vec3& at) { w.AddThing(ThingKind::Supply, "supply-" + std::to_string(w.things.size()), "Healing herbs", land, at); }
	const FarPlot& Find(const char* id) const { for (int i = 0; i < kFarPlots; ++i) { if (std::string(Plot(i).id) == id) { return Plot(i); } } return Plot(0); }
	const FarSpan& Gap(const char* id) const { for (int i = 0; i < kFarSpans; ++i) { if (std::string(Span(i).id) == id) { return Span(i); } } return Span(0); }
	void Ring(const FarPlot& p)
	{
		Arena& a = w.arenas[p.boss];
		a.boss = static_cast<Boss>(p.boss); a.pos = p.pos; a.radius = p.radius; a.yaw = p.yaw; a.gate = p.gate;
	}
	/** Height of the highest solid part of a piece above a point of its own floor plan, in centimetres. */
	static float Topmost(Piece p, float x, float y)
	{
		float top = -1e6f;
		for (const Hull& h : GetPiece(p).solids)
		{
			float hi = 1e6f, lo = -1e6f;
			for (const Plane& q : h.planes)
			{
				const float left = q.d - q.n.x * x - q.n.y * y;
				if (q.n.z > 0.001f) { hi = std::min(hi, left / q.n.z); } else if (q.n.z < -0.001f) { lo = std::max(lo, left / q.n.z); } else if (left < 0.f) { hi = -1e6f; }
			}
			if (hi > lo && hi < 9e5f) { top = std::max(top, hi); }
		}
		return top;
	}
	/** The same spot in the world, for an item that stands already. `x` and `y` are in metres in its own axes. */
	Vec3 On(int item, float x, float y, float lift = 0.f) const
	{
		const Placement& i = w.items[static_cast<size_t>(item)];
		return i.pos + YawDir(i.yaw) * (x * kM * i.scale.x) + YawRight(i.yaw) * (y * kM * i.scale.y) + Vec3(0.f, 0.f, Topmost(i.piece, x * kM, y * kM) * i.scale.z + lift);
	}
	/** A street of planks laid over soft ground, `rows` walks wide, level in lengths of 8 m. */
	void Street(float x0, float y0, float x1, float y1, int rows, float least = -9.f)
	{
		const Vec3 a(x0, y0, 0.f), b(x1, y1, 0.f), d = Norm(b - a), side(-d.y, d.x, 0.f);
		const float length = Len(b - a), yaw = DirYaw(d);
		const int n = std::max(1, static_cast<int>(length / 7.9f + 0.5f));
		const float each = length / static_cast<float>(n);
		for (int i = 0; i < n; ++i)
		{
			const Vec3 mid = a + d * (each * (static_cast<float>(i) + 0.5f));
			float z = least;
			for (float t = -0.5f; t < 0.6f; t += 0.25f) { for (float u = -0.5f; u < 0.6f; u += 0.25f) { const Vec3 q = mid + d * (t * each) + side * (u * 2.9f * static_cast<float>(rows)); z = std::max(z, FarHeight(q.x, q.y) - 0.06f); } }
			for (int k = 0; k < rows; ++k) { const Vec3 q = mid + side * (2.88f * (static_cast<float>(k) - 0.5f * static_cast<float>(rows - 1))); PutAt(Piece::Boardwalk, Vec3(q.x, q.y, z + 0.1f + (i % 2 ? 0.012f : 0.f)) * kM, (i + k) % 2 ? yaw : yaw + 180.f, {each / 7.98f, 1.f, 1.f}); }
		}
	}
	/** Calls `f(x, y, heading)` along both sides of every road of this region, `every` metres apart and `off` metres from its middle, in turn left and right. */
	template <class F> void AlongRoads(float every, float off, F f)
	{
		for (const std::vector<Vec3>& road : w.roads)
		{
			if (road.empty() || road[0].y < kFarShore) { continue; }
			float left = every * 0.5f;
			int n = 0;
			for (size_t i = 0; i + 1 < road.size(); ++i)
			{
				const Vec3 a = road[i] * (1.f / kM), b = road[i + 1] * (1.f / kM), d = Norm(Flat(b - a));
				const float l = Len2D(b - a);
				for (; left < l; left += every, ++n)
				{
					const float s = n % 2 ? 1.f : -1.f;
					const Vec3 p = a + d * left + YawRight(DirYaw(d)) * (s * off);
					if (World::RegionAt(p * kM) == land && FarTread(p.x, p.y, 0.5f) == Mat::Count && Up(p.x, p.y) > 0.9f) { f(p.x, p.y, DirYaw(d) + (s > 0.f ? -90.f : 90.f)); }
				}
				left -= l;
			}
		}
	}
	/** Nobody's place: away from people and their ways, from fights, notes, shrines and flags. */
	bool Quiet(float x, float y, float r) const
	{
		const Vec3 a(x * kM, y * kM, 0.f);
		for (const Thing& t : w.things) { if (t.region != land) { continue; } if (Dist2D(t.pos, a) < (r + 4.f) * kM) { return false; } for (size_t i = 0; i + 1 < t.path.size(); ++i) { Vec3 p, q; if (SegSeg(a, a, Flat(t.path[i]), Flat(t.path[i + 1]), p, q) < (r + 2.f) * kM) { return false; } } }
		for (const Encounter& e : w.encounters) { if (e.region == land && Dist2D(e.pos, a) < (r + 9.f) * kM) { return false; } }
		for (const Route& u : w.routes) { for (const Vec3& p : u.way) { if (Dist2D(p, a) < (r + 9.f) * kM) { return false; } } }
		return true;
	}
	/** What lies beside the roads: calls `f(x, y, heading)` at uneven distances on both sides, wherever there is room for `room` metres. */
	template <class F> void Verge(float every, float room, F f)
	{
		for (const float off : {room + 5.f, room + 9.f, room + 15.f})
		{
			AlongRoads(every, off, [&](float x, float y, float yaw)
			{
				const Vec3 p = Vec3(x, y, 0.f) + YawRight(yaw) * rng.R(-0.4f * every, 0.4f * every);
				if (rng.P(0.62f) && !Wet(p.x, p.y) && Open(p.x, p.y, room) && Quiet(p.x, p.y, room)) { f(p.x, p.y, yaw); }
			});
		}
	}
	/** Planks from bank to bank: two walks side by side, as wide as the road, with lamps along the rail. */
	void Planks(const FarSpan& s, float lampEvery = 0.f)
	{
		const Vec3 d = Norm(Flat(s.to - s.from)), side(-d.y, d.x, 0.f);
		const float length = Dist2D(s.from, s.to) + 300.f, yaw = DirYaw(d);
		const int n = static_cast<int>(std::ceil(length / 800.f));
		for (int i = 0; i < n; ++i)
		{
			const float at = -150.f + length * (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
			const Vec3 p = s.from + d * at + Vec3(0.f, 0.f, (s.to.z - s.from.z) * Clamp01(at / Dist2D(s.from, s.to)) + (i % 2 ? 1.5f : 0.f));
			for (const float k : {-1.f, 1.f}) { PutAt(Piece::Boardwalk, p + side * (k * 144.f), k > 0.f ? yaw : yaw + 180.f, {length / static_cast<float>(n) / 798.f, 1.f, 1.f}); }
			if (lampEvery > 0.f && i % static_cast<int>(lampEvery) == 0) { PutAt(Piece::LanternPost, p + side * ((i / static_cast<int>(lampEvery)) % 2 ? 262.f : -262.f), yaw + ((i / static_cast<int>(lampEvery)) % 2 ? -90.f : 90.f)); }
		}
	}
};
} // namespace ab
