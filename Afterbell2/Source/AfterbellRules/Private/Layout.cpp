#include "ab/World.h"
#include "ab/FarPlan.h"
#include "ab/Sources.h"
#include "FarLand.h"
#include <cstdio>

// Where everything stands. Coordinates in this file are metres: X north, Y east, matching the map screen.
namespace ab
{
namespace
{
struct Box2 { float x0, x1, y0, y1; bool Has(float x, float y, float grow = 0.f) const { return x > x0 - grow && x < x1 + grow && y > y0 - grow && y < y1 + grow; } };
bool Blocked(const std::vector<Box2>& list, float x, float y, float grow) { for (const Box2& b : list) { if (b.Has(x, y, grow)) { return true; } } return false; }

/** Ridge height above the origin, in metres, for standing things on roofs. */
float TopOf(Piece p)
{
	switch (p)
	{
	case Piece::HouseLow: return 6.2f; case Piece::HouseTall: return 9.6f; case Piece::HouseTower: return 12.5f; case Piece::TeaHouse: return 9.92f;
	case Piece::FlatRoofHall: return 4.5f; case Piece::Hall: return 13.2f; case Piece::BellTower: return 55.4f; case Piece::Terrace: return 0.f;
	case Piece::TowerRuin: return 17.8f; case Piece::Island: return 0.f; default: return 0.f;
	}
}

struct Maker
{
	World& w;
	Rng rng;
	std::vector<Box2> keep;   // areas that must stay clear

	Vec3 Top(int item, float dx = 0.f, float dy = 0.f, float dz = 0.f) const
	{
		const Placement& p = w.items[static_cast<size_t>(item)];
		const Vec3 o = YawDir(p.yaw) * (dx * kM) + YawRight(p.yaw) * (dy * kM);
		return p.pos + o + Vec3(0.f, 0.f, (TopOf(p.piece) * p.scale.z + dz) * kM);
	}
	/** A row of houses along Y. `face` is the yaw of their fronts. */
	void Row(float x, float face, float y0, float y1, float pitch, float tallness)
	{
		int n = 0;
		for (float y = y0; y <= y1; y += pitch, ++n)
		{
			const float r = rng.F(), jitter = rng.R(-0.5f, 0.5f);
			if (Blocked(keep, x, y, 5.f)) { continue; }
			const Piece p = r < 0.48f - tallness * 0.3f ? Piece::HouseLow : r < 0.84f - tallness * 0.2f ? Piece::HouseTall : Piece::HouseTower;
			const int item = w.Put(p, x + jitter * 0.6f, y, face, 0.f, {1.14f, 1.14f, 1.14f});
			if (p != Piece::HouseLow && rng.P(0.55f))
			{
				// A projecting bar over the lane, under the skirt roof.
				const Vec3 at = w.items[static_cast<size_t>(item)].pos + YawDir(face) * 500.f + Vec3(0.f, 0.f, p == Piece::HouseTall ? 540.f : 575.f);
				w.PutAt(Piece::BeamPole, at, face);
				w.bars.push_back(at + YawDir(face) * 240.f);
			}
		}
	}
	void Forest(float cx, float cy, float r, int count, bool maples)
	{
		for (int i = 0; i < count; ++i)
		{
			const float a = rng.R(0.f, 360.f), d = r * std::sqrt(rng.F());
			const float x = cx + d * std::cos(a * kDeg), y = cy + d * std::sin(a * kDeg), s = rng.R(0.75f, 1.3f);
			if (!Clear(x, y, 5.f)) { continue; }
			w.Put(maples && rng.P(0.3f) ? Piece::Maple : rng.P(0.7f) ? Piece::Cedar : Piece::CedarSmall, x, y, rng.R(0.f, 360.f), 0.f, {s, s, s * rng.R(0.9f, 1.15f)});
		}
	}
	bool Clear(float x, float y, float road) const
	{
		if (Blocked(keep, x, y, 2.f)) { return false; }
		const Vec3 p(x * kM, y * kM, 0.f);
		for (const std::vector<Vec3>& r : w.roads) { for (size_t i = 0; i + 1 < r.size(); ++i) { Vec3 a, b; if (SegSeg(p, p, Flat(r[i]), Flat(r[i + 1]), a, b) < (road + 3.f) * kM) { return false; } } }
		const float h = World::Height(p.x, p.y);
		if (h < 90.f) { return false; }
		const Vec3 n = Norm({World::Height(p.x - 150.f, p.y) - World::Height(p.x + 150.f, p.y), World::Height(p.x, p.y - 150.f) - World::Height(p.x, p.y + 150.f), 300.f});
		return n.z > 0.72f;
	}
	void Fight(const char* id, const char* name, const Vec3& at, std::vector<Foe> foes, float radius = 14.f, bool rescue = false, std::vector<Vec3> path = {})
	{
		w.encounters.push_back({id, name, w.building, at, radius * kM, std::move(foes), std::move(path), rescue});
	}
	void Hidden(const Vec3& at, const char* where)
	{
		int n = 0;
		for (const Thing& t : w.things) { n += t.kind == ThingKind::HiddenShrine ? 1 : 0; }
		w.PutAt(Piece::HiddenShrine, at, rng.R(0.f, 360.f));
		char id[24];
		std::snprintf(id, sizeof(id), "hidden-%02d", n + 1);
		w.AddThing(ThingKind::HiddenShrine, id, "Hidden shrine", w.building, at, 0.f, where);
	}
	void Travel(const char* id, const char* name, float x, float y, float yaw)
	{
		w.Put(Piece::Shrine, x, y, yaw);
		w.AddThing(ThingKind::Shrine, id, name, w.building, OnLand(x, y, 0.44f), yaw).reach = 340.f;
		// Practice target beside every shrine.
		w.AddThing(ThingKind::Relic, std::string(id) + "-dummy", "Practice target", w.building, OnLand(x, y) + YawDir(yaw + 100.f) * 700.f, yaw, "dummy").reach = 0.f;
	}
	/** Where an element is woken. `text` carries its id. */
	void Source(const char* id, const char* name, Element e, Piece p, float x, float y, float yaw, float reach, Layer layer = Layer::Always)
	{
		w.Put(p, x, y, yaw, 0.f, {1.f, 1.f, 1.f}, layer);
		w.AddThing(ThingKind::Source, id, name, w.building, OnLand(x, y), yaw, GetElement(e).id).reach = reach;
	}
	void Look(const char* id, const char* name, const Vec3& at, bool platform = true) { if (platform) { w.PutAt(Piece::Lookout, at); } w.AddThing(ThingKind::Lookout, id, name, w.building, at + Vec3(0.f, 0.f, platform ? 20.f : 0.f)).reach = 300.f; }
	void Bell(const char* id, const char* name, float x, float y) { w.Put(Piece::RegionBell, x, y, 0.f); w.AddThing(ThingKind::RegionBell, id, name, w.building, OnLand(x, y, 0.4f)).reach = 460.f; }
	void Person(const char* id, const char* name, float x, float y, int look, const char* text, std::vector<Vec3> path = {})
	{
		Thing& t = w.AddThing(ThingKind::Resident, id, name, w.building, OnLand(x, y), rng.R(0.f, 360.f), text);
		t.look = look; t.path = std::move(path);
	}
	void SetArena(Boss b, float x, float y, float r, float yaw, float gx, float gy, float lift = 0.f)
	{
		Arena& a = w.arenas[static_cast<int>(b)];
		a.boss = b; a.pos = OnLand(x, y, lift); a.radius = r * kM; a.yaw = yaw; a.gate = OnLand(gx, gy, 0.1f);
	}
	void Discovery(const char* id, const char* name, const Vec3& at, const char* text) { w.AddThing(ThingKind::Discovery, id, name, w.building, at, 0.f, text); }
	void Trial(const char* id, const char* name, float x, float y, const char* rule) { w.Put(Piece::Column, x, y, 0.f, 0.f, {0.4f, 0.4f, 0.25f}); w.AddThing(ThingKind::TrialStone, id, name, w.building, OnLand(x + 1.2f, y), 0.f, rule); }

	void Crownreach();
	void Cedar();
	void Harbor();
	void Ash();
	void White();
	void Court();
	void Wilds();
	/** Stone towers in the mist round each region, well away from roads, buildings and one another. */
	void Giants()
	{
		Rng r(515u);
		for (int tries = 0; tries < 4000 && w.giants.size() < 84; ++tries)
		{
			const float x = r.R(-1250.f, 1950.f), y = r.R(-1900.f, 1900.f), k = r.R(0.55f, 1.25f), wide = 34.f * k;
			const Vec3 at = OnLand(x, y);
			if (at.z < 500.f || at.z > 21000.f) { continue; }
			if (y > 1800.f && std::fabs(x - 930.f) < 140.f) { continue; } // the cleft in the rim, where the aqueduct leaves
			const Vec3 p = Flat(at);
			bool ok = true;
			for (const std::vector<Vec3>& road : w.roads) { for (size_t i = 0; ok && i + 1 < road.size(); ++i) { Vec3 a, b; ok = SegSeg(p, p, Flat(road[i]), Flat(road[i + 1]), a, b) > (wide + 34.f) * kM; } }
			for (size_t i = 0; ok && i < w.items.size(); ++i) { ok = Dist2D(w.items[i].pos, at) > (wide + (w.items[i].piece == Piece::Cedar || w.items[i].piece == Piece::CedarSmall || w.items[i].piece == Piece::Maple || w.items[i].piece == Piece::Rock ? 2.f : 60.f)) * kM; }
			for (size_t i = 0; ok && i < w.things.size(); ++i) { ok = Dist2D(w.things[i].pos, at) > (wide + 40.f) * kM; }
			for (size_t i = 0; ok && i < w.encounters.size(); ++i) { ok = Dist2D(w.encounters[i].pos, at) > (wide + 40.f) * kM; }
			for (size_t i = 0; ok && i < w.routes.size(); ++i) { for (const Vec3& q : w.routes[i].way) { ok = ok && Dist2D(q, at) > (wide + 40.f) * kM; } }
			for (size_t i = 0; ok && i < w.giants.size(); ++i) { ok = Dist2D(w.giants[i].pos, at) > (wide + 34.f * w.giants[i].scale.x + 60.f) * kM; }
			if (ok) { w.giants.push_back({Piece::Karst, at - Vec3(0.f, 0.f, 800.f), r.R(0.f, 360.f), {k, k, k * r.R(0.8f, 1.25f)}, Layer::Always, World::RegionAt(at)}); }
		}
	}
};

void Maker::Crownreach()
{
	w.building = Region::Crownreach;
	keep = {{-7.5f, 7.5f, -240.f, 160.f}, {59.f, 81.f, -70.f, 160.f}, {-49.f, -41.f, -230.f, 150.f}, {-125.f, -115.f, -230.f, 150.f}, {126.f, 134.f, -200.f, 150.f},
		{-240.f, 240.f, -105.f, -95.f}, {-240.f, 240.f, 31.f, 38.f}, {-240.f, 240.f, 96.f, 104.f}, {-240.f, 240.f, 138.f, 160.f}, // streets
		{-84.f, -56.f, -56.f, -24.f},                    // bell tower
		{-33.f, -17.f, 54.f, 70.f}, {-35.f, -15.f, 77.f, 93.f},   // tea house and the flat hall
		{-22.f, 22.f, -132.f, -106.f}, {126.f, 174.f, -64.f, -16.f}, {192.f, 218.f, -18.f, 14.f}, {-198.f, -150.f, -40.f, 0.f}, {138.f, 226.f, -220.f, -128.f}};
	// Street rows. Fronts face the lane they stand on.
	Row(14.f, 180.f, -212.f, 134.f, 11.9f, 0.4f);
	Row(52.f, 0.f, -58.f, 134.f, 12.3f, 0.2f);
	Row(-14.f, 0.f, -212.f, 134.f, 11.9f, 0.3f);
	Row(-35.f, 180.f, -210.f, 134.f, 11.7f, 0.1f);
	Row(-55.f, 0.f, -210.f, 134.f, 12.4f, 0.3f);
	Row(-108.f, 180.f, -206.f, 132.f, 12.6f, 0.6f);
	Row(-133.f, 0.f, -206.f, 132.f, 12.2f, 0.7f);
	Row(88.f, 180.f, -56.f, 134.f, 12.0f, 0.3f);
	Row(119.f, 0.f, -190.f, 134.f, 12.4f, 0.4f);
	Row(141.f, 180.f, -190.f, 134.f, 12.8f, 0.6f);
	Row(172.f, 0.f, -190.f, 134.f, 13.0f, 0.7f);
	Row(-172.f, 180.f, -200.f, 132.f, 13.0f, 0.7f);
	Row(-200.f, 0.f, -200.f, 132.f, 13.4f, 0.7f);
	Row(205.f, 180.f, -190.f, 134.f, 13.4f, 0.7f);
	Row(52.f, 180.f, -200.f, -72.f, 12.2f, 0.5f);
	Row(88.f, 0.f, -200.f, -72.f, 12.6f, 0.5f);
	Row(-77.f, 180.f, -210.f, 134.f, 12.2f, 0.4f);
	Row(-92.f, 0.f, -208.f, 134.f, 12.5f, 0.5f);
	Row(-150.f, 180.f, -206.f, 134.f, 12.8f, 0.6f);
	Row(-186.f, 0.f, -206.f, 134.f, 12.8f, 0.7f);
	Row(-217.f, 180.f, -206.f, 134.f, 13.2f, 0.7f);
	Row(157.f, 180.f, -190.f, 134.f, 12.8f, 0.7f);
	Row(188.f, 0.f, -190.f, 134.f, 12.8f, 0.7f);
	Row(220.f, 180.f, -190.f, 134.f, 13.2f, 0.8f);
	Row(103.f, 180.f, -204.f, 134.f, 12.4f, 0.5f);
	Row(33.f, 0.f, -206.f, -62.f, 12.4f, 0.5f);
	Row(70.f, 180.f, -206.f, -72.f, 12.4f, 0.6f);
	// The old palace steps up the north-west corner.
	const float steps[3][3] = {{168.f, -152.f, 3.f}, {184.f, -168.f, 8.f}, {200.f, -190.f, 15.f}};
	for (const auto& q : steps) { for (int k = -1; k <= 1; ++k) { w.PutAt(Piece::Terrace, OnLand(q[0] + 14.f * static_cast<float>(k), q[1] - 13.f * static_cast<float>(k), q[2]), 0.f, {1.1f, 1.1f, 2.f}); } }
	w.PutAt(Piece::Hall, OnLand(168.f, -152.f, 3.f), 45.f); w.PutAt(Piece::Pagoda, OnLand(203.f, -194.f, 15.f), 45.f, {1.25f, 1.25f, 1.25f}); w.PutAt(Piece::HouseTower, OnLand(184.f, -176.f, 8.f), 45.f, {1.2f, 1.2f, 1.2f});

	// Ren wakes on this roof. A fixed house, so the opening never changes.
	const int home = w.Put(Piece::HouseTall, 20.f, -119.f, 180.f);
	w.start = Top(home, 0.f, 0.f, 0.05f);
	w.startYaw = 90.f;
	const int next = w.Put(Piece::HouseLow, -18.f, -121.f, 0.f);
	(void)next;

	const int tower = w.Put(Piece::BellTower, -70.f, -40.f);
	const int tea = w.Put(Piece::TeaHouse, -25.f, 62.f, 0.f);
	const int hall = w.Put(Piece::FlatRoofHall, -25.f, 85.f, 0.f);
	// Tea house discovery sits inside, on the floor.
	const Vec3 inTea = w.items[static_cast<size_t>(tea)].pos + Vec3(180.f, -330.f, 24.f);

	// Canal Row. The canal was filled in long ago: awnings on the west side, and trees and lamps down the middle, where the boats used to lie.
	for (int i = 0; i < 16; ++i)
	{
		const float y = -56.f + 12.2f * static_cast<float>(i);
		if ((y > 27.f && y < 42.f) || (y > 92.f && y < 108.f) || y > 134.f) { continue; }        // the cross streets stay open
		if (i % 2) { w.Put(Piece::LanternPost, 70.f, y, i % 4 == 1 ? 0.f : 180.f); }
		else { const float k = 1.05f + 0.07f * static_cast<float>(i * 5 % 4); w.Put(Piece::Maple, 70.f + (i % 4 ? 0.8f : -0.8f), y, 77.f * static_cast<float>(i), 0.f, {k, k, k}); }
	}
	w.Put(Piece::CrateStack, 78.6f, -14.f, 20.f); w.Put(Piece::Cart, 77.6f, 52.f, 84.f); w.Put(Piece::CrateStack, 78.4f, 82.f, -65.f);
	for (int i = 0; i < 13; ++i)
	{
		const float y = -48.f + 13.5f * static_cast<float>(i);
		if ((y > 28.f && y < 40.f) || y > 134.f) { continue; }
		w.Put(i % 2 ? Piece::StallBlue : Piece::Stall, 61.2f, y, 0.f, 0.f, {1.f, 1.5f, 1.f});
	}
	// Market street.
	for (int i = 0; i < 15; ++i)
	{
		const float y = -92.f + 15.2f * static_cast<float>(i), s = i % 2 ? 1.f : -1.f;
		if ((y > 28.f && y < 41.f) || (y > 93.f && y < 107.f) || y > 134.f) { continue; }
		w.Put(i % 3 ? Piece::Stall : Piece::StallBlue, s * 5.6f, y, s > 0.f ? 180.f : 0.f);
		w.Put(Piece::LanternPost, -s * 6.8f, y + 6.f, s > 0.f ? 0.f : 180.f);
		if (i % 4 == 1) { w.Put(Piece::Banner, -s * 7.2f, y + 2.f, s > 0.f ? 0.f : 180.f); }
		if (i % 3 != 1) { w.Put(Piece::SerpentBanner, s * 7.75f, y + 4.2f, s > 0.f ? 180.f : 0.f, 4.6f); }
		if (i % 5 == 2) { w.Put(Piece::Cart, s * 2.6f, y + 6.f, 80.f); }
	}
	for (const float y : {-70.f, -15.f, 48.f, 92.f}) { w.Put(Piece::Rope, 0.f, y, 0.f, 8.6f, {1.05f, 1.f, 1.f}); }
	for (const float y : {-82.f, 10.f, 74.f}) { w.Put(Piece::Rope, 71.f, y, 0.f, 8.2f, {0.95f, 1.f, 1.f}); }
	for (int i = 0; i < 26; ++i)
	{
		const float lane = i % 2 ? -45.f : -120.f, y = -190.f + 12.7f * static_cast<float>(i);
		w.Put(i % 3 ? Piece::LanternPost : Piece::Crate, lane + (i % 4 < 2 ? 3.2f : -3.2f), y, i % 4 < 2 ? 180.f : 0.f);
	}
	// Courtyards between the rows.
	for (int i = 0; i < 22; ++i)
	{
		const float x = 33.f, y = -56.f + 8.6f * static_cast<float>(i);
		if (Blocked(keep, x, y, 3.f)) { continue; }
		w.Put(i % 3 == 0 ? Piece::Maple : i % 3 == 1 ? Piece::Barrel : Piece::Crate, x, y, rng.R(0.f, 360.f), 0.f, i % 3 == 0 ? Vec3(1.2f, 1.2f, 1.2f) : Vec3(1.f, 1.f, 1.f));
	}
	// Walls and gates.
	w.Put(Piece::GateArch, 0.f, -235.f, 90.f);
	w.Put(Piece::GateArch, 235.f, -100.f, 0.f);
	w.Put(Piece::GateArch, -235.f, 100.f, 180.f);
	// Stone guardians watch the road in front of each gate, and the way down to the ferry.
	for (const float side : {-1.f, 1.f})
	{
		w.Put(Piece::Lion, side * 9.6f, -226.6f, 90.f); w.Put(Piece::Lion, side * 9.6f, -243.4f, -90.f);
		w.Put(Piece::Lion, 243.4f, -100.f + side * 9.6f, 0.f); w.Put(Piece::Lion, 226.6f, -100.f + side * 9.6f, 180.f);
		w.Put(Piece::Lion, -243.4f, 100.f + side * 9.6f, 180.f); w.Put(Piece::Lion, -226.6f, 100.f + side * 9.6f, 0.f);
		w.Put(Piece::Lion, side * 8.6f, 147.5f, -90.f);
	}
	for (int i = 0; i < 7; ++i)
	{
		const float d = 32.f + 32.f * static_cast<float>(i);
		if (d < 230.f) { w.Put(Piece::GateWall, d, -235.f, 90.f); w.Put(Piece::GateWall, -d, -235.f, 90.f); }
	}
	for (int i = 0; i < 12; ++i)
	{
		const float y = -219.f + 32.f * static_cast<float>(i);
		if (std::fabs(y + 100.f) > 30.f && y < 150.f) { w.Put(Piece::GateWall, 235.f, y + (y > -100.f ? 9.f : -9.f), 0.f); }
		if (std::fabs(y - 100.f) > 30.f && y < 150.f) { w.Put(Piece::GateWall, -235.f, y + (y > 100.f ? 9.f : -5.f), 180.f); }
	}
	// Docks and the ferry gate.
	w.Put(Piece::ArenaDeck, 0.f, 172.f, 0.f, 0.18f);
	SetArena(Boss::Bellkeeper, 0.f, 172.f, 15.5f, -90.f, 0.f, 140.f);
	w.arenas[0].pos.z = World::Height(0.f, 172.f * kM) + 20.f;
	w.Put(Piece::Torii, 0.f, 152.f, 90.f, 0.f, {1.6f, 1.6f, 1.6f});
	for (int i = 0; i < 6; ++i)
	{
		const float x = -150.f + 48.f * static_cast<float>(i) + (i > 2 ? 24.f : 0.f);
		w.PutAt(Piece::Pier, {x * kM, 176.f * kM, 190.f}, 90.f);
		w.PutAt(Piece::Junk, {(x + 7.f) * kM, 188.f * kM, 40.f}, 90.f + rng.R(-6.f, 6.f), {0.8f, 0.8f, 0.8f});
		w.Put(Piece::Bollard, x - 3.f, 160.f); w.Put(Piece::LanternPost, x + 3.f, 158.f, 90.f);
		w.Put(Piece::Crate, x - 5.f, 156.f, 20.f); w.Put(Piece::Barrel, x - 6.4f, 157.f);
	}
	w.ferryFrom = Vec3(6.f, 212.f, 0.2f) * kM;
	w.ferryTo = Vec3(-420.f, 262.f, 0.2f) * kM;
	w.Put(Piece::Bridge, 300.f, 217.f, 90.f, 0.f, {1.18f, 1.f, 1.f});
	w.items.back().pos.z = 490.f;

	Travel("shrine-crownreach", "Upper Market Shrine", 0.f, -116.f, 90.f);
	Bell("bell-crownreach", "Bell of Crownreach", -36.f, 152.f);
	Look("look-tower", "Belfry of Crownreach", w.items[static_cast<size_t>(tower)].pos + Vec3(230.f, -230.f, 5541.f), false);
	Look("look-gate", "North Gate", w.items[static_cast<size_t>(w.Put(Piece::FlatRoofHall, 205.f, -2.f, 180.f))].pos + Vec3(0.f, 0.f, 450.f));

	// Silk Widow's bazaar: a court ringed by posts that hold her web.
	SetArena(Boss::SilkWidow, 150.f, -40.f, 17.f, 180.f, 130.f, -40.f);
	for (int i = 0; i < 8; ++i) { const Vec3 p = Vec3(150.f, -40.f, 0.f) + YawDir(22.5f + 45.f * static_cast<float>(i)) * 20.f; if (i != 3 && i != 4) { w.Put(Piece::Stall, p.x, p.y, 45.f * static_cast<float>(i) + 202.5f); } }
	w.Put(Piece::Rope, 150.f, -40.f, 30.f, 9.f, {1.9f, 1.f, 1.f}); w.Put(Piece::Rope, 150.f, -40.f, 100.f, 9.6f, {1.9f, 1.f, 1.f});

	// The courier's roof entrance: an old hall whose skylight opens after the race.
	const int court = w.Put(Piece::FlatRoofHall, -170.f, -20.f, 0.f);
	const Vec3 roof = w.items[static_cast<size_t>(court)].pos + Vec3(0.f, 0.f, 450.f);
	w.PutAt(Piece::Crate, roof + Vec3(300.f, 0.f, 0.f), 0.f, {2.2f, 2.2f, 1.4f}, Layer::RoofShut);
	w.PutAt(Piece::BellAnchor, roof + Vec3(300.f, 0.f, 900.f), 0.f, {1.f, 1.f, 1.f}, Layer::RoofOpen);
	w.PutAt(Piece::Rope, roof + Vec3(-1000.f - 700.f, 300.f, 500.f), 0.f, {1.f, 1.f, 1.f}, Layer::RoofOpen);
	w.PutAt(Piece::Stairs, w.items[static_cast<size_t>(court)].pos + Vec3(0.f, -940.f, 20.f), 90.f, {0.9f, 0.7f, 1.06f}, Layer::RoofOpen);

	// Encounters, one per route, plus the lanes.
	Fight("market-watch", "Market watch", OnLand(0.f, 46.f), {Foe::Watchman, Foe::Watchman, Foe::Halberdier}, 13.f, false, {OnLand(0.f, 26.f), OnLand(0.f, 70.f)});
	Fight("canal-slingers", "Slingers on Canal Row", OnLand(61.f, 62.f), {Foe::Slinger, Foe::Hound, Foe::Slinger}, 13.f);
	Fight("roof-veiled", "Veiled on the tiles", w.items[static_cast<size_t>(hall)].pos + Vec3(0.f, 0.f, 452.f), {Foe::Veiled, Foe::Watchman}, 9.f);
	Fight("lane-husks", "Husks in the lane", OnLand(-45.f, -150.f), {Foe::Husk, Foe::Husk, Foe::Husk}, 12.f);
	Fight("north-lane", "North lane patrol", OnLand(130.f, 66.f), {Foe::Watchman, Foe::Bulwark}, 12.f, false, {OnLand(130.f, 48.f), OnLand(130.f, 86.f)});
	Fight("west-lane", "West lane patrol", OnLand(-120.f, 14.f), {Foe::Halberdier, Foe::Watchman, Foe::Hound}, 12.f, false, {OnLand(-120.f, -10.f), OnLand(-120.f, 60.f)});
	Fight("lost-weaver", "A cornered spirit", OnLand(-120.f, -170.f), {Foe::Hound, Foe::Husk}, 12.f, true);

	Discovery("note-tea", "A cup still warm", inTea + Vec3(0.f, 0.f, 6.f), "Two cups on the low table. One is yours. The other has not been touched in seven years.");
	Discovery("note-canal", "Paper boats", OnLand(61.6f, 118.f), "The canal was filled in before you were born. Children still leave paper boats on the stones for the dead. One has your sister's name in a hand you know: your own.");
	Discovery("note-belfry", "The bell rope", Top(tower, -1.f, 1.6f, 0.02f), "The rope is frayed at shoulder height. Someone rang this bell alone, for a long time.");

	// The first roadside brazier outside the walls.
	Source("source-fire", "Roadside brazier", Element::Fire, Piece::Brazier, 288.f, -8.f, 20.f, 330.f, Layer::BrazierCold);
	w.Put(Piece::BrazierLit, 288.f, -8.f, 20.f, 0.f, {1.f, 1.f, 1.f}, Layer::BrazierLit);

	Hidden(inTea + Vec3(-430.f, 0.f, 0.f), "Behind the tea house screens");
	Hidden(OnLand(33.f, -30.f), "In the maple courtyard north of the market");
	Hidden(Top(tower, 2.6f, 2.6f, 0.02f), "At the very top of the bell tower");
	Hidden(Top(home, -1.4f, 0.f, 0.f), "On the roof where you woke");
	Hidden(Top(hall, 6.6f, 4.4f, 0.f), "Among crates on the flat-roofed hall");
	Hidden(OnLand(79.f, 120.f), "Behind the stalls of Canal Row, where the far bank used to be");
	Hidden(OnLand(-228.f, -226.f), "In the south-west corner of the wall");
	Hidden(w.items[static_cast<size_t>(court)].pos + Vec3(-500.f, 350.f, 450.f), "Beyond the courier's rooftop");
	Hidden(OnLand(226.f, 142.f), "Where the north wall meets the river");
	Hidden(OnLand(150.f, -78.f), "Behind the bazaar stalls");
	Hidden(OnLand(-96.f, -40.f), "In the shadow of the bell tower");
	Hidden(Vec3((-150.f) * kM, 183.f * kM, 204.f), "At the end of the southernmost pier");

	Person("pell", "Pell, courier", -12.f, -103.f, 3, "Bet you a roof key I reach the ferry gate first. Blue flags mark the way.");
	Person("asha", "Asha, lamp-keeper", 5.f, 102.f, 1, "Three of my cats went up at the bell and never came down. Look on the tiles.");
	Person("old-ferry-hand", "Old ferry hand", 14.f, 150.f, 2, "The Bellkeeper raises an elbow before he cuts. Taps twice before he thrusts. When the bell hums low, jump.");
	Person("captain", "Captain Ivo", 210.f, -92.f, 4, "My own watch has turned. Clear the north lane and I will leave the gate stores open.");
	Person("sen", "Sen, grandmother", -40.f, -98.f, 2, "Your sister used to steal my plums. I left the window open tonight.");
	for (int i = 0; i < 44; ++i)
	{
		// Residents walk loops on real streets, inside the lamps and round the carts and the trial stone.
		static constexpr float lanes[6] = {-2.6f, 2.2f, -45.f, -120.f, 130.f, 81.f};
		const float aside = i == 2 ? 0.8f : i == 6 || i == 36 ? 1.6f : i == 13 || i == 19 ? -1.8f : 0.f;
		const float x = lanes[i % 6] + aside, y0 = -86.f + 5.1f * static_cast<float>(i), y1 = Clamp(y0 + 24.f + static_cast<float>(i % 5) * 7.f, -90.f, 134.f);
		char id[24];
		std::snprintf(id, sizeof(id), "crowd-%02d", i);
		Thing& t = w.AddThing(ThingKind::Resident, id, i % 11 == 10 ? "Street cat" : "Resident", Region::Crownreach, OnLand(x, Clamp(y0, -90.f, 130.f)), 90.f);
		t.look = i % 11 == 10 ? 20 : i % 6;
		t.path = {OnLand(x, Clamp(y0, -90.f, 130.f)), OnLand(x + 0.8f, y1)};
		t.reach = 160.f;
	}
	Trial("trial-rooftops", "Rooftop trial", -8.f, -128.f, "race");
	Trial("trial-yard", "Duelling yard", -45.f, -60.f, "waves");
	for (const Vec3& p : {OnLand(8.f, 134.f), OnLand(-45.f, 20.f), OnLand(80.f, 36.f)}) { w.AddThing(ThingKind::Supply, "supply-" + std::to_string(w.things.size()), "Healing herbs", Region::Crownreach, p); }
	int cats = 0;
	for (const int item : {home, tea, hall}) { char id[16]; std::snprintf(id, sizeof(id), "cat-%d", ++cats); w.AddThing(ThingKind::Relic, id, "Asha's cat", Region::Crownreach, Top(item, item == hall ? -5.f : item == home ? 1.2f : 0.f, 0.f, 0.02f), 0.f, "cat").look = 20; }

	w.routes.push_back({"market", "Follow the market street", {w.start, OnLand(0.f, -100.f), OnLand(0.f, -40.f), OnLand(0.f, 20.f), OnLand(0.f, 80.f), OnLand(0.f, 140.f), w.arenas[0].pos}});
	w.routes.push_back({"canal", "Vault the awnings on Canal Row", {w.start, OnLand(30.f, -100.f), OnLand(61.f, -70.f), OnLand(61.f, 0.f), OnLand(61.f, 70.f), OnLand(61.f, 136.f), w.arenas[0].pos}});
	w.routes.push_back({"tower", "Climb the tower, leap the roofs", {w.start, OnLand(-45.f, -98.f), OnLand(-58.f, -40.f), Top(tower), Top(hall), OnLand(-24.f, 139.f), w.arenas[0].pos}});
	for (int i = 0; i < 9; ++i) { const Vec3 a = OnLand(-60.f + 15.f * static_cast<float>(i % 3), -20.f + 19.f * static_cast<float>(i), 17.f); if (i % 2 == 0) { w.PutAt(Piece::BellAnchor, a); w.anchors.push_back(a); } }

	// The far bank: lamplit houses on piles, for the skyline from the docks.
	for (int i = 0; i < 12; ++i) { const float x = -150.f + 27.f * static_cast<float>(i), y = 336.f + 6.f * std::sin(static_cast<float>(i) * 1.7f); w.Put(i % 3 == 0 ? Piece::HouseTower : i % 3 == 1 ? Piece::HouseTall : Piece::TeaHouse, x, y, -90.f); w.Put(Piece::LanternPost, x + 9.f, y - 12.f, -90.f); }

	// The city after the last choice. Dark lamps and empty banners stand where the feast would be.
	for (int i = 0; i < 9; ++i) { const float y = -86.f + 26.f * static_cast<float>(i); w.Put(Piece::Lamp, 3.4f, y, 0.f, 0.f, {0.6f, 0.6f, 0.6f}, Layer::CityForgets); w.Put(Piece::LampLit, 3.4f, y, 0.f, 0.f, {0.6f, 0.6f, 0.6f}, Layer::CityBefore); }
}

void Maker::Cedar()
{
	w.building = Region::CedarVale;
	keep = {{215.f, 285.f, 870.f, 930.f}, {305.f, 375.f, 978.f, 1042.f}, {98.f, 162.f, 1008.f, 1072.f}};
	Travel("shrine-cedar", "Cedar Shrine", 250.f, 886.f, 180.f);
	Bell("bell-cedar", "Bell of the Vale", 272.f, 918.f);
	w.Put(Piece::TeaHouse, 226.f, 916.f, 90.f); w.Put(Piece::HouseLow, 262.f, 860.f, 180.f); w.Put(Piece::HouseLow, 223.f, 861.f, 0.f); w.Put(Piece::Pagoda, 292.f, 878.f, 180.f);
	for (int i = 0; i < 7; ++i) { const float t = static_cast<float>(i); w.Put(Piece::Torii, 250.f + 12.f * t, 932.f + 9.5f * t, 38.f); }
	for (int i = 0; i < 6; ++i) { const float t = static_cast<float>(i); w.Put(Piece::Torii, 232.f - 14.f * t, 936.f + 15.f * t, 133.f); }

	SetArena(Boss::AntlerKing, 340.f, 1010.f, 24.f, -135.f, 312.f, 978.f);
	for (int i = 0; i < 5; ++i) { const Vec3 d = YawDir(20.f + 72.f * static_cast<float>(i)); w.Put(Piece::DeadTree, 340.f + d.x * 26.f, 1010.f + d.y * 26.f, 70.f * static_cast<float>(i), 0.f, {1.2f, 1.2f, 1.2f}); }
	SetArena(Boss::MothOracle, 130.f, 1040.f, 20.f, 0.f, 152.f, 1014.f);
	for (int i = 0; i < 8; ++i) { const Vec3 d = YawDir(22.5f + 45.f * static_cast<float>(i)); if (i != 7) { w.Put(Piece::Lamp, 130.f + d.x * 23.f, 1040.f + d.y * 23.f, 0.f); } }

	// Cliffside shrines: crags with shrines on their shoulders.
	const float crag[7][4] = {{150.f, 950.f, 30.f, 1.f}, {180.f, 1110.f, 200.f, 1.2f}, {420.f, 960.f, 150.f, 1.f}, {400.f, 1080.f, 220.f, 1.1f}, {300.f, 800.f, 80.f, 0.9f}, {90.f, 860.f, 10.f, 1.1f}, {480.f, 860.f, 260.f, 0.8f}};
	for (int i = 0; i < 7; ++i)
	{
		const float s = crag[i][3];
		const int c = w.Put(Piece::Cliff, crag[i][0], crag[i][1], crag[i][2], 0.f, {s, s, s});
		if (i < 5) { Hidden(w.items[static_cast<size_t>(c)].pos + YawDir(crag[i][2]) * (-160.f * s) + Vec3(0.f, 0.f, 2389.f * s), "On the crown of a crag above the cedars"); }
		if (i == 1) { Look("look-cedar", "Heron Crag", w.items[static_cast<size_t>(c)].pos + YawDir(crag[i][2]) * (-160.f * s) + YawRight(crag[i][2]) * 330.f + Vec3(0.f, 0.f, 2384.f * s)); }
		w.Put(Piece::Waterfall, crag[i][0] + 9.f, crag[i][1] + 6.f, crag[i][2], 23.f * s, {0.5f, 0.5f, 0.8f * s});
		w.Put(Piece::Boulder, crag[i][0] - 14.f, crag[i][1] + 12.f, 33.f * static_cast<float>(i));
	}
	Hidden(OnLand(250.f, 846.f), "Behind the woodcutters' huts");
	Hidden(OnLand(203.f, 700.f), "Beside the vale road, under a leaning cedar");
	Hidden(OnLand(300.f, 268.f), "Under the eastern foot of the river bridge");
	Hidden(OnLand(130.f, 1068.f), "Behind the Oracle's ring");
	Hidden(OnLand(516.f, 880.f), "By the milestone on the Court road");

	Source("source-wind", "Wind chimes of the vale", Element::Wind, Piece::WindChimes, 266.f, 880.f, 60.f, 330.f);

	Person("tam", "Tam, blind-guide", 258.f, 896.f, 1, "A spirit has lost the shrine bell. It cannot see you, but it hears. Whistle, and keep close.");
	Person("orla", "Orla, miller", 214.f, 662.f, 3, "The rope over the gorge gave way. Bring me the hook from the crag and I will string it again.");
	Person("hunter", "Vale hunter", 246.f, 872.f, 4, "There is a hound out there with nine bells on its collar. Follow fresh prints and end it.");
	Person("cedar-monk", "Cedar monk", 256.f, 910.f, 2, "The king charges what it hates. Stand before a dead tree and be hated.");
	constexpr float past[8] = {0.f, 0.f, 0.f, 0.8f, 8.7f, -0.8f, 0.3f, 0.f}; // round a cedar here and a crag there
	for (int i = 0; i < 8; ++i) { char id[24]; std::snprintf(id, sizeof(id), "deer-%02d", i); Thing& t = w.AddThing(ThingKind::Resident, id, "Deer", w.building, OnLand(200.f + 24.f * static_cast<float>(i) + past[i], 770.f + 12.f * static_cast<float>(i % 3)), 0.f); t.look = 21; t.reach = 0.f; t.path = {t.pos, OnLand(210.f + 24.f * static_cast<float>(i) + past[i], 800.f)}; }
	Thing& blind = w.AddThing(ThingKind::LostSpirit, "blind-spirit", "Blind spirit", w.building, OnLand(196.f, 760.f), 0.f, "guide");
	blind.path = {OnLand(250.f, 880.f)};
	w.AddThing(ThingKind::Relic, "mill-hook", "Iron rope hook", w.building, OnLand(158.f, 962.f), 0.f, "hook");
	w.Put(Piece::HouseLow, 226.f, 650.f, 90.f);
	w.Put(Piece::Rope, 200.f, 660.f, 0.f, 9.f, {1.f, 1.f, 1.f}, Layer::MillFixed);
	w.Put(Piece::BridgeSpan, 120.f, 660.f, 0.f, 1.5f, {1.f, 0.6f, 1.f}, Layer::MillFixed);
	Discovery("note-cedar", "Antler scrapes", OnLand(330.f, 964.f), "The bark is torn at twice your height. Every dead tree in the ring leans the same way.");

	Fight("vale-hounds", "Hounds on the road", OnLand(212.f, 560.f), {Foe::Hound, Foe::Hound, Foe::Hound}, 16.f);
	Fight("vale-slingers", "Poachers", OnLand(196.f, 730.f), {Foe::Slinger, Foe::Watchman, Foe::Slinger}, 15.f);
	Fight("vale-veiled", "Shapes between trees", OnLand(410.f, 902.f), {Foe::Veiled, Foe::Veiled}, 15.f);
	Fight("vale-chanters", "Chanting ring", OnLand(186.f, 1000.f), {Foe::Chanter, Foe::Husk, Foe::Husk}, 15.f);
	Fight("nine-bells", "Nine Bells", OnLand(450.f, 1010.f), {Foe::Bulwark, Foe::Hound, Foe::Hound}, 16.f);
	Fight("lost-child", "A spirit in the brush", OnLand(300.f, 940.f), {Foe::Hound, Foe::Husk}, 12.f, true);
	Trial("trial-cedar", "Trial of the Vale", 262.f, 936.f, "waves");
	Trial("trial-crags", "Crag race", 236.f, 940.f, "race");
	for (int i = 0; i < 3; ++i) { w.AddThing(ThingKind::Supply, "supply-" + std::to_string(w.things.size()), "Healing herbs", w.building, OnLand(210.f + 40.f * static_cast<float>(i), 846.f + 60.f * static_cast<float>(i % 2))); }
}

void Maker::Harbor()
{
	w.building = Region::DrownedHarbor;
	keep = {{-1330.f, -1170.f, 180.f, 350.f}};
	Travel("shrine-harbor", "Tidewall Shrine", -1204.f, 262.f, 0.f);
	Bell("bell-harbor", "Bell of the Drowned Harbor", -1226.f, 232.f);
	Source("source-frost", "Stillwater basin", Element::Frost, Piece::FrostBasin, -1194.f, 270.f, 0.f, 340.f);
	// The flooded fortress.
	SetArena(Boss::PorcelainRegent, -1290.f, 330.f, 22.f, -90.f, -1284.f, 298.f);
	w.Put(Piece::ArenaStone, -1290.f, 330.f, 0.f, 0.08f, {1.35f, 1.35f, 1.f});
	w.arenas[static_cast<int>(Boss::PorcelainRegent)].pos.z += 8.f;
	for (int i = 0; i < 9; ++i) { const Vec3 d = YawDir(-60.f + 40.f * static_cast<float>(i)); if (i != 0 && i != 8) { w.Put(Piece::ArchRuin, -1290.f + d.x * 27.f, 330.f + d.y * 27.f, 40.f * static_cast<float>(i) - 60.f); } }
	w.Put(Piece::GateArch, -1254.f, 288.f, 90.f, -1.f, {0.7f, 0.7f, 0.7f});
	const int ruins[4] = {w.Put(Piece::TowerRuin, -1320.f, 250.f, 20.f), w.Put(Piece::TowerRuin, -1300.f, 372.f, 140.f), w.Put(Piece::TowerRuin, -1338.f, 316.f, 75.f), w.Put(Piece::TowerRuin, -1216.f, 330.f, 260.f)};
	SetArena(Boss::KeelEater, -1372.f, 196.f, 17.f, 0.f, -1330.f, 200.f);
	w.PutAt(Piece::ArenaDeck, Vec3(-1372.f, 196.f, 2.2f) * kM);
	w.arenas[static_cast<int>(Boss::KeelEater)].pos.z = 222.f;
	w.PutAt(Piece::Pier, Vec3(-1347.f, 196.f, 2.2f) * kM); w.PutAt(Piece::Pier, Vec3(-1330.f, 196.f, 2.3f) * kM);
	// Sunken fleet and working quays.
	const float wreck[6][3] = {{-1420.f, 250.f, 30.f}, {-1448.f, 160.f, 100.f}, {-1400.f, 110.f, 60.f}, {-1500.f, 210.f, 200.f}, {-1388.f, 330.f, 150.f}, {-1470.f, 300.f, 10.f}};
	for (int i = 0; i < 6; ++i)
	{
		const Vec3 p = Vec3(wreck[i][0], wreck[i][1], i % 2 ? 0.6f : 1.2f) * kM;
		w.PutAt(i == 3 ? Piece::Junk : Piece::JunkWreck, p, wreck[i][2], {1.2f, 1.2f, 1.2f});
	}
	for (int i = 0; i < 3; ++i) { w.PutAt(Piece::Pier, Vec3(-1400.f - 18.f * static_cast<float>(i), 214.f + 6.f * static_cast<float>(i), 1.5f) * kM, 8.f, {1.05f, 0.7f, 1.f}); }
	for (int i = 0; i < 5; ++i)
	{
		// Lamps on the tide line. Their wicks only show at low water.
		const Vec3 p = OnLand(-1322.f + 4.f * static_cast<float>(i % 2), 168.f + 22.f * static_cast<float>(i) - (i == 4 ? 14.f : 0.f));
		char id[16];
		std::snprintf(id, sizeof(id), "dock-lamp-%d", i + 1);
		w.PutAt(Piece::Lamp, p, 0.f, {1.f, 1.f, 1.f}, Layer::DocksDark);
		w.PutAt(Piece::LampLit, p, 0.f, {1.f, 1.f, 1.f}, Layer::DocksLit);
		w.AddThing(ThingKind::Lamp, id, "Dock lamp", w.building, p + Vec3(90.f, 0.f, 0.f), 0.f, "tide");
	}
	w.PutAt(Piece::Pier, Vec3(-1330.f, 300.f, 2.6f) * kM, 90.f, {1.f, 1.f, 1.f}, Layer::DocksLit);
	const Piece homes[3] = {Piece::HouseLow, Piece::HouseTall, Piece::HouseLow};
	for (int i = 0; i < 10; ++i) { const float a = static_cast<float>(i); w.Put(homes[i % 3], -1186.f - 3.f * static_cast<float>(i % 2), 190.f + 13.f * a - (i > 4 ? 0.f : 6.f), 180.f); }
	for (int i = 0; i < 5; ++i) { w.Put(homes[(i + 1) % 3], -1240.f - 13.f * static_cast<float>(i), 190.f, 90.f); w.Put(Piece::LanternPost, -1236.f - 13.f * static_cast<float>(i), 198.f, 270.f); }
	for (int i = 0; i < 14; ++i) { w.Put(i % 2 ? Piece::Crate : Piece::Barrel, -1250.f - 4.f * static_cast<float>(i % 5), 206.f + 7.f * static_cast<float>(i), 20.f * static_cast<float>(i)); }
	Look("look-harbor", "Broken Tide Tower", w.items[static_cast<size_t>(ruins[0])].pos + YawDir(20.f) * -140.f + Vec3(0.f, 0.f, 1530.f));

	for (int i = 1; i < 4; ++i) { Hidden(w.items[static_cast<size_t>(ruins[i])].pos + YawDir(w.items[static_cast<size_t>(ruins[i])].yaw) * 300.f + Vec3(0.f, 0.f, 1000.f), "On the broken floor of a drowned tower"); }
	Hidden(OnLand(-1196.f, 174.f), "Behind the fishers' houses");
	Hidden(OnLand(-1290.f, 356.f), "Under the arch behind the Regent's court");
	Hidden(OnLand(-1080.f, 262.f), "Beside the river road");
	Hidden(OnLand(-1236.f, 40.f), "On the coast road south of the harbor");
	Hidden(OnLand(-520.f, 144.f), "Where the river road bends");
	Hidden(Vec3(-1418.f * kM, 220.f * kM, 166.f), "On the crooked jetty among the wrecks");
	Hidden(OnLand(-1262.f, 262.f), "In the middle of the drowned plaza");

	Person("mara", "Mara, dockmaster", -1236.f, 214.f, 3, "Light the five tide lamps while the water is out. When the sea comes back it takes the flame.");
	Person("net-mender", "Net mender", -1222.f, 206.f, 2, "Three name boards are still out there on the wrecks. The families would pay to bury something.");
	Person("harbor-boy", "Harbor boy", -1210.f, 246.f, 5, "She has six arms! Three pairs! Break one pair before she throws again.");
	for (int i = 0; i < 9; ++i) { char id[24]; std::snprintf(id, sizeof(id), "dockhand-%02d", i); Thing& t = w.AddThing(ThingKind::Resident, id, i % 4 == 3 ? "Gull" : "Dockhand", w.building, OnLand(-1200.f - 6.f * static_cast<float>(i) + (i == 4 ? 3.2f : i == 5 ? -1.2f : 0.f), 204.f + 5.f * static_cast<float>(i)), 0.f); t.look = i % 4 == 3 ? 22 : i % 6; t.path = {t.pos, t.pos + Vec3(0.f, 1600.f, 0.f)}; t.path[1].z = World::Height(t.path[1].x, t.path[1].y); t.reach = 160.f; }
	const Vec3 boards[3] = {OnLand(-1312.f, 232.f), Vec3(-1398.f, 214.2f, 1.66f) * kM, OnLand(-1318.f, 284.f)};
	for (int i = 0; i < 3; ++i) { char id[16]; std::snprintf(id, sizeof(id), "board-%d", i + 1); w.AddThing(ThingKind::Relic, id, "Ship's name board", w.building, boards[i], 0.f, "board"); }
	Discovery("note-harbor", "Water line", OnLand(-1240.f, 300.f), "Salt marks the fortress wall in rings. The highest is fresh.");

	Fight("harbor-husks", "The drowned watch", OnLand(-1262.f, 226.f), {Foe::Husk, Foe::Husk, Foe::Halberdier}, 14.f);
	Fight("harbor-bulwark", "Tidewall guard", OnLand(-1240.f, 310.f), {Foe::Bulwark, Foe::Slinger}, 14.f);
	Fight("river-road", "River road ambush", OnLand(-660.f, 156.f), {Foe::Watchman, Foe::Hound, Foe::Slinger}, 16.f);
	Fight("coast-road", "Coast road husks", OnLand(-1160.f, -160.f), {Foe::Husk, Foe::Chanter, Foe::Husk}, 16.f);
	Fight("lost-sailor", "A drowned sailor", OnLand(-1200.f, 300.f), {Foe::Husk, Foe::Veiled}, 12.f, true);
	Trial("trial-harbor", "Trial of the Tide", -1218.f, 276.f, "waves");
	for (int i = 0; i < 3; ++i) { w.AddThing(ThingKind::Supply, "supply-" + std::to_string(w.things.size()), "Healing herbs", w.building, OnLand(-1230.f - 16.f * static_cast<float>(i), 202.f + 30.f * static_cast<float>(i))); }
	for (int i = 0; i < 4; ++i) { const Vec3 a = Vec3(-1360.f - 26.f * static_cast<float>(i), 228.f + 8.f * static_cast<float>(i), 15.f) * kM; w.PutAt(Piece::BellAnchor, a); w.anchors.push_back(a); }
}

void Maker::Ash()
{
	w.building = Region::AshSteps;
	keep = {{270.f, 440.f, -1235.f, -1065.f}, {400.f, 462.f, -1292.f, -1228.f}, {205.f, 266.f, -1264.f, -1204.f}};
	Travel("shrine-ash", "Cinder Shrine", 350.f, -1126.f, 90.f);
	Bell("bell-ash", "Bell of the Ash Steps", 322.f, -1134.f);
	// Stepped city: retaining blocks climb away from the plaza, joined by stairs.
	for (int i = 0; i < 4; ++i)
	{
		const float up = 4.f * static_cast<float>(i + 1), x = 372.f + 20.3f * static_cast<float>(i);
		for (int k = 0; k < 3; ++k)
		{
			const float y = -1180.f + 21.f * static_cast<float>(k);
			const Vec3 at((x + 6.f) * kM, y * kM, (120.f + up) * kM);
			w.PutAt(Piece::Terrace, at, 0.f, {1.f, 1.05f, 1.f}); // side by side without a slot to fall into
			if (i > 1) { w.PutAt(Piece::Terrace, at - Vec3(0.f, 0.f, 900.f), 0.f, {1.f, 1.05f, 1.f}); } // the ground stays level while the steps climb: the upper ones stand on a second block
			if (k != 1) { w.PutAt(k == 0 ? (i % 2 ? Piece::HouseTall : Piece::HouseTower) : Piece::HouseLow, at + Vec3(280.f, k == 0 ? -250.f : 280.f, -30.f), 180.f); }
			else { w.PutAt(Piece::LanternPost, at + Vec3(-300.f, 480.f, 0.f), 0.f); }
		}
		w.PutAt(Piece::Stairs, Vec3((x - 8.1f) * kM, -1159.f * kM, (120.f + up - 4.f) * kM), 0.f, {1.f, 1.f, 1.f});
	}
	// Three furnaces, each with a stair-served platform beside it.
	const float furn[3][3] = {{306.f, -1206.f, 40.f}, {300.f, -1092.f, -40.f}, {396.f, -1090.f, 200.f}};
	for (int i = 0; i < 3; ++i)
	{
		const float yaw = furn[i][2];
		const int f = w.Put(Piece::Furnace, furn[i][0], furn[i][1], yaw);
		const Vec3 base = w.items[static_cast<size_t>(f)].pos, d = YawDir(yaw + 180.f), s = YawRight(yaw + 180.f);
		// Two flights and two landings reach the vent wheel at 8 m.
		w.PutAt(Piece::Stairs, base + d * 1100.f - s * 800.f, yaw + 90.f + 180.f, {1.f, 0.7f, 1.f});
		w.PutAt(Piece::Terrace, base + d * 1100.f + s * 100.f + Vec3(0.f, 0.f, 404.f), yaw, {0.26f, 0.5f, 1.f});
		w.PutAt(Piece::Stairs, base + d * 1100.f + s * 990.f + Vec3(0.f, 0.f, 402.f), yaw + 90.f + 180.f, {1.f, 0.7f, 1.f});
		w.PutAt(Piece::Terrace, base + d * 980.f + s * 1700.f + Vec3(0.f, 0.f, 806.f), yaw, {0.6f, 0.32f, 1.f});
		const Vec3 vent = base + d * 760.f + s * 1700.f + Vec3(0.f, 0.f, 806.f);
		w.PutAt(Piece::Winch, vent, yaw, {0.8f, 0.8f, 0.8f});
		char id[16];
		std::snprintf(id, sizeof(id), "vent-%d", i + 1);
		w.AddThing(ThingKind::Vent, id, "Furnace vent", w.building, vent + d * 150.f, yaw);
		w.Put(Piece::Chimney, furn[i][0] + 16.f, furn[i][1] - 12.f);
	}
	SetArena(Boss::KilnSaint, 430.f, -1260.f, 22.f, 130.f, 406.f, -1228.f);
	w.Put(Piece::ArenaStone, 430.f, -1260.f, 0.f, 0.06f, {1.35f, 1.35f, 1.f});
	w.arenas[static_cast<int>(Boss::KilnSaint)].pos.z += 6.f;
	for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(60.f * static_cast<float>(i) + 170.f); if (i != 5) { w.Put(Piece::Chimney, 430.f + d.x * 29.f, -1260.f + d.y * 29.f, 0.f, 0.f, {1.1f, 1.1f, 0.8f}); } }
	SetArena(Boss::GlassDancer, 235.f, -1235.f, 16.f, 60.f, 254.f, -1204.f);
	w.Put(Piece::MirrorFloor, 235.f, -1235.f, 15.f, 0.1f, {1.2f, 1.2f, 1.f});
	w.arenas[static_cast<int>(Boss::GlassDancer)].pos.z += 12.f;
	const Piece homes[4] = {Piece::HouseTall, Piece::HouseLow, Piece::HouseTower, Piece::HouseLow};
	for (int i = 0; i < 9; ++i) { w.Put(homes[i % 4], 296.f + 13.f * static_cast<float>(i % 5), i < 5 ? -1176.f : -1108.f, i < 5 ? 90.f : -90.f); }
	for (int i = 0; i < 6; ++i) { w.Put(Piece::Rail, 340.f + 0.f * static_cast<float>(i), -1220.f + 10.f * static_cast<float>(i), 90.f); w.Put(Piece::Cart, 341.f, -1214.f + 19.f * static_cast<float>(i % 3), 90.f); }
	const int lava = w.Put(Piece::LavaSheet, kLavaX, kLavaY);
	Rng stones(5441u);
	// Boulders it has pushed aside: every few steps one on each bank, bigger round the pool.
	for (const MeshPart& m : GetPiece(Piece::LavaSheet).parts)
	{
		constexpr size_t cols = 9;
		for (size_t row = 4; (row + 1) * cols <= m.pos.size(); row += 5)
		{
			for (size_t bank : {size_t(0), cols - 1})
			{
				const Vec3 edge = m.pos[row * cols + bank], mid = m.pos[row * cols + cols / 2], at = w.items[static_cast<size_t>(lava)].pos + edge + Norm(Flat(edge - mid)) * stones.R(40.f, 160.f);
				const bool pool = row * cols > m.pos.size() * 9 / 10;
				const float s = stones.R(0.30f, 0.62f) + (pool ? 0.25f : 0.f);
				if (stones.P(0.75f)) { w.Put(stones.P(0.4f) ? Piece::Boulder : Piece::Rock, at.x / kM, at.y / kM, stones.R(0.f, 360.f), -0.25f, {s, s, s * 0.85f}); }
			}
		}
	}
	w.Put(Piece::Cart, 318.f, -1156.f, 10.f, 0.f, {1.6f, 1.6f, 1.6f}, Layer::FurnaceBlocked); w.Put(Piece::Crate, 318.f, -1160.f, 30.f, 0.f, {1.8f, 1.8f, 1.6f}, Layer::FurnaceBlocked);
	w.Put(Piece::LampLit, 318.f, -1158.f, 0.f, 0.f, {1.f, 1.f, 1.f}, Layer::FurnaceClear); w.Put(Piece::Rope, 330.f, -1118.f, 90.f, 8.f, {1.f, 1.f, 1.f}, Layer::FurnaceClear);

	const Vec3 topTerrace((372.f + 60.9f + 6.f) * kM, -1159.f * kM, 136.f * kM);
	Look("look-ash", "Upper Step", topTerrace + Vec3(500.f, 500.f, 0.f));
	Hidden(topTerrace + Vec3(700.f, -600.f, 0.f), "On the highest step of the city");
	Hidden(Vec3(398.3f * kM, -1184.f * kM, 128.f * kM) + Vec3(-700.f, -500.f, 0.f), "On the second step, behind a tower house");
	Hidden(OnLand(286.f, -1150.f), "At the south edge of the plaza");
	Hidden(OnLand(332.f, -1196.f), "Behind the ore tracks");
	Hidden(OnLand(430.f, -1230.f), "On the lip of the Saint's crucible");
	Hidden(OnLand(214.f, -1214.f), "Behind the mirrors");
	Hidden(OnLand(206.f, -800.f), "By the ash road, half buried");
	Hidden(OnLand(-560.f, -752.f), "On the lonely road between sea and fire");
	Hidden(OnLand(760.f, -946.f), "On the high road to White Crown");

	Person("foreman", "Foreman Dace", 340.f, -1134.f, 4, "The furnaces will blow. Open three vents, then get my people out of the lower streets.");
	Person("smith", "Smith Ketil", 360.f, -1110.f, 3, "Three husks stole my hammer team's tools. They are camped by the ore tracks.");
	Person("ash-widow", "Soot-marked widow", 366.f, -1140.f, 2, "The Saint floods his own floor when the vents stay shut. Break a vent before it climbs to your knees.");
	const float ev[4][2] = {{290.f, -1168.f}, {336.f, -1190.f}, {380.f, -1108.f}, {286.f, -1116.f}};
	for (int i = 0; i < 4; ++i) { char id[16]; std::snprintf(id, sizeof(id), "evacuee-%d", i + 1); Thing& t = w.AddThing(ThingKind::Evacuee, id, "Trapped worker", w.building, OnLand(ev[i][0], ev[i][1]), 0.f, "Go? Go where? ...The shrine. Yes."); t.path = {OnLand(352.f, -1120.f)}; t.look = i; }
	for (int i = 0; i < 6; ++i) { char id[24]; std::snprintf(id, sizeof(id), "miner-%02d", i); const float x = i == 5 ? 358.5f : 334.f + 7.f * static_cast<float>(i); Thing& t = w.AddThing(ThingKind::Resident, id, "Miner", w.building, OnLand(x, -1146.f + 3.f * static_cast<float>(i % 3)), 0.f); t.look = i % 6; t.path = {t.pos, OnLand(x, -1130.f)}; t.reach = 160.f; }
	Discovery("note-ash", "A sealed ledger", OnLand(312.f, -1130.f), "Ore out, coin in, names struck through. The last page lists the furnaces as staff.");

	Fight("ash-road", "Ash road raiders", OnLand(110.f, -600.f), {Foe::Halberdier, Foe::Slinger, Foe::Watchman}, 16.f);
	Fight("tool-thieves", "Tool thieves", OnLand(340.f, -1206.f), {Foe::Husk, Foe::Bulwark, Foe::Husk}, 14.f);
	Fight("upper-step", "Step wardens", Vec3((372.f + 40.6f + 6.f) * kM, -1159.f * kM, 132.f * kM), {Foe::Halberdier, Foe::Chanter}, 9.f);
	Fight("lost-miner", "A smothered spirit", OnLand(388.f, -1120.f), {Foe::Husk, Foe::Chanter}, 12.f, true);
	Fight("high-road", "High road hounds", OnLand(860.f, -880.f), {Foe::Hound, Foe::Hound, Foe::Halberdier}, 16.f);
	Trial("trial-ash", "Trial of Cinders", 362.f, -1154.f, "waves");
	for (int i = 0; i < 3; ++i) { w.AddThing(ThingKind::Supply, "supply-" + std::to_string(w.things.size()), "Healing herbs", w.building, OnLand(306.f + 30.f * static_cast<float>(i), -1140.f)); }
}

void Maker::White()
{
	w.building = Region::WhiteCrown;
	keep = {{1450.f, 1560.f, -305.f, -195.f}, {1386.f, 1454.f, -394.f, -326.f}, {1586.f, 1664.f, -230.f, -150.f}};
	Travel("shrine-white", "Snowbound Shrine", 1500.f, -262.f, 90.f);
	Bell("bell-white", "Bell of White Crown", 1478.f, -230.f);
	SetArena(Boss::SnowMarshal, 1420.f, -360.f, 25.f, 45.f, 1450.f, -326.f);
	for (int i = 0; i < 7; ++i) { const Vec3 d = YawDir(80.f + 45.f * static_cast<float>(i)); w.Put(Piece::Column, 1420.f + d.x * 28.f, -360.f + d.y * 28.f, 0.f, 0.f, {1.f, 1.f, i % 2 ? 0.5f : 1.f}); }
	// The buried monastery: the choir sings in its forecourt.
	w.Put(Piece::Monastery, 1662.f, -190.f, 180.f, -1.2f);
	SetArena(Boss::MuteChoir, 1625.f, -190.f, 20.f, 180.f, 1592.f, -204.f);
	for (const float s : {-1.f, 1.f}) { for (int i = 0; i < 3; ++i) { w.Put(Piece::Lamp, 1608.f + 14.f * static_cast<float>(i), -190.f + s * 23.f); } }
	w.Put(Piece::Pagoda, 1530.f, -212.f, 200.f); w.Put(Piece::TeaHouse, 1536.f, -280.f, 90.f); w.Put(Piece::HouseTall, 1473.f, -299.f, 137.f); w.Put(Piece::HouseLow, 1466.f, -262.f, 0.f); w.Put(Piece::HouseLow, 1510.f, -298.f, 90.f); w.Put(Piece::HouseTower, 1490.f, -298.f, 90.f);
	for (int i = 0; i < 30; ++i)
	{
		const float a = rng.R(0.f, 360.f), d = rng.R(20.f, 62.f);
		Vec3 p = Vec3(1500.f, -250.f, 0.f) * kM + YawDir(a) * (d * kM);
		if (std::fabs(p.x / kM - 1500.f) <= 9.f || std::fabs(p.y / kM + 250.f) <= 6.f) { continue; }
		// The village keeps its roads open: whatever the wind lays there is cleared to the side.
		for (const std::vector<Vec3>& r : w.roads) { for (size_t k = 0; k + 1 < r.size(); ++k) { Vec3 on, b; const float off = SegSeg(Flat(r[k]), Flat(r[k + 1]), p, p, on, b); if (off < 3.5f * kM && off > 1.f) { p = on + (p - on) * (6.f * kM / off); } } }
		w.Put(Piece::SnowDrift, p.x / kM, p.y / kM, a, -0.1f, {rng.R(0.6f, 1.4f), 1.f, rng.R(0.5f, 1.f)});
	}
	const float crag[5][3] = {{1560.f, -350.f, 40.f}, {1400.f, -170.f, 160.f}, {1690.f, -280.f, 210.f}, {1580.f, -110.f, 300.f}, {1350.f, -320.f, 90.f}};
	for (int i = 0; i < 5; ++i)
	{
		const int c = w.Put(Piece::Cliff, crag[i][0], crag[i][1], crag[i][2]);
		const Vec3 top = w.items[static_cast<size_t>(c)].pos + YawDir(crag[i][2]) * -160.f + Vec3(0.f, 0.f, 2389.f);
		if (i < 3) { Hidden(top, "On a frozen crag above the pass"); }
		if (i == 3) { Look("look-white", "Choir Crag", top - Vec3(0.f, 0.f, 5.f)); }
	}
	Hidden(OnLand(1540.f, -296.f), "Behind the pilgrims' rest");
	Hidden(OnLand(1478.f, -290.f), "Between the snowed-in houses");
	Hidden(OnLand(1608.f, -160.f), "Under the drift beside the monastery");
	Hidden(OnLand(1120.f, -134.f), "By a cairn on the pass road");
	Hidden(OnLand(1360.f, 78.f), "Where two mountain roads part");
	Hidden(OnLand(1392.f, -340.f), "Behind the Marshal's broken columns");

	Person("abbess", "Abbess Lin", 1512.f, -236.f, 2, "Five of my bell choir walked into the snow and did not come back. Listen for them. They will not stop singing.");
	Person("porter", "Pass porter", 1490.f, -244.f, 3, "Take this bread down to the cairn while it is warm. The path-keeper has not eaten in two days.");
	Person("path-keeper", "Path-keeper", 1126.f, -142.f, 4, "Bread! Still warm! You ran the whole pass?");
	const float ch[5][2] = {{1440.f, -210.f}, {1546.f, -320.f}, {1590.f, -250.f}, {1385.f, -290.f}, {1520.f, -170.f}};
	for (int i = 0; i < 5; ++i) { char id[16]; std::snprintf(id, sizeof(id), "chorister-%d", i + 1); Thing& t = w.AddThing(ThingKind::Chorister, id, "Lost chorister", w.building, OnLand(ch[i][0], ch[i][1]), 0.f, "I can still hear the bell. Was that you?"); t.path = {OnLand(1484.f, -236.f)}; t.look = 1; }
	for (int i = 0; i < 6; ++i) { char id[24]; std::snprintf(id, sizeof(id), "pilgrim-%02d", i); Thing& t = w.AddThing(ThingKind::Resident, id, "Pilgrim", w.building, OnLand(1492.f + 4.f * static_cast<float>(i), -240.f + 3.f * static_cast<float>(i % 3)), 0.f); t.look = i % 6; t.path = {t.pos, OnLand(1492.f + 4.f * static_cast<float>(i), -222.f)}; t.reach = 160.f; }
	w.Put(Piece::LampLit, 1484.f, -224.f, 0.f, 0.f, {1.f, 1.f, 1.f}, Layer::ChoirFound); w.Put(Piece::Lamp, 1484.f, -224.f, 0.f, 0.f, {1.f, 1.f, 1.f}, Layer::ChoirLost);
	w.PutAt(Piece::BellAnchor, OnLand(1540.f, -330.f, 20.f), 0.f, {1.f, 1.f, 1.f}, Layer::ChoirFound); w.anchors.push_back(OnLand(1540.f, -330.f, 20.f));
	Discovery("note-white", "Breath on glass", OnLand(1528.f, -230.f), "Someone has written the order of the hymn in frost: low, high, middle, and the one who only breathes.");

	Fight("pass-ambush", "Pass ambush", OnLand(700.f, -62.f), {Foe::Slinger, Foe::Halberdier, Foe::Hound}, 16.f);
	Fight("white-wardens", "Snow wardens", OnLand(1470.f, -310.f), {Foe::Bulwark, Foe::Halberdier}, 15.f);
	Fight("white-chanters", "False choir", OnLand(1570.f, -216.f), {Foe::Chanter, Foe::Chanter, Foe::Husk}, 15.f);
	Fight("white-veiled", "Tracks without feet", OnLand(1300.f, 170.f), {Foe::Veiled, Foe::Veiled, Foe::Hound}, 16.f);
	Fight("lost-pilgrim", "A frozen pilgrim", OnLand(1440.f, -236.f), {Foe::Husk, Foe::Husk}, 12.f, true);
	Trial("trial-white", "Trial of Frost", 1490.f, -272.f, "waves");
	for (int i = 0; i < 3; ++i) { w.AddThing(ThingKind::Supply, "supply-" + std::to_string(w.things.size()), "Healing herbs", w.building, OnLand(1476.f + 24.f * static_cast<float>(i), -254.f)); }
}

void Maker::Court()
{
	w.building = Region::HangingCourt;
	keep = {{900.f, 985.f, 600.f, 690.f}, {1046.f, 1096.f, 874.f, 920.f}};
	const auto At = [](float x, float y, float z) { return Vec3(x, y, z) * kM; };
	// One straight walkable spine: raised bridge, forecourt, the Sculptor's yard, then the night quay.
	for (int i = 0; i < 2; ++i) { w.PutAt(Piece::BridgeSpan, At(1034.f - 40.f * static_cast<float>(i), 893.f, 298.f), 0.f, {1.f, 1.f, 1.f}, Layer::BridgeRaised); }
	w.PutAt(Piece::BridgeSpan, At(1012.f, 800.f, 236.f), 60.f, {1.f, 1.f, 1.f}, Layer::BridgeFallen);
	w.PutAt(Piece::Island, At(954.f, 893.f, 298.f), 22.5f, {2.2f, 2.2f, 2.2f});
	w.PutAt(Piece::Stairs, At(929.6f, 893.f, 298.f), 180.f);
	w.PutAt(Piece::Island, At(907.f, 893.f, 302.f), 22.5f, {2.0f, 2.0f, 2.0f});
	w.PutAt(Piece::Stairs, At(884.6f, 893.f, 302.f), 180.f);
	w.PutAt(Piece::Island, At(851.f, 893.f, 306.f), 22.5f, {3.2f, 3.2f, 2.6f});
	w.PutAt(Piece::Seal, At(975.f, 893.f, 298.f), 0.f, {1.f, 1.f, 1.f}, Layer::CourtSealed);

	Arena& s = w.arenas[static_cast<int>(Boss::GateSculptor)];
	s.boss = Boss::GateSculptor; s.pos = At(907.f, 893.f, 302.02f); s.radius = 1650.f; s.yaw = 0.f; s.gate = At(940.f, 893.f, 298.1f);
	Arena& f = w.arenas[static_cast<int>(Boss::LastFerryman)];
	f.boss = Boss::LastFerryman; f.pos = At(851.f, 893.f, 306.02f); f.radius = 2300.f; f.yaw = 0.f; f.gate = At(912.f, 893.f, 302.1f);
	w.PutAt(Piece::Ferry, At(812.f, 893.f, 305.4f), 90.f, {1.2f, 1.2f, 1.2f});
	for (int i = 0; i < 10; ++i) { const Vec3 d = YawDir(18.f + 36.f * static_cast<float>(i)); if (std::fabs(d.y) > 0.32f) { w.PutAt(Piece::Column, At(851.f, 893.f, 306.f) + d * 2850.f, 0.f, {1.f, 1.f, i % 3 ? 1.f : 0.5f}); } }
	for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(30.f + 60.f * static_cast<float>(i)); if (std::fabs(d.y) > 0.4f) { w.PutAt(Piece::Column, At(907.f, 893.f, 302.f) + d * 1800.f, 0.f, {0.8f, 0.8f, 0.7f}); } }

	// Loose islands: ruins for the skyline and shrines for those who climb, leap or fly.
	const float loose[9][5] = {{955.f, 936.f, 303.f, 1.5f, 0.f}, {935.f, 852.f, 294.f, 1.4f, 1.f}, {892.f, 940.f, 312.f, 1.6f, 1.f}, {880.f, 842.f, 318.f, 1.8f, 0.f}, {830.f, 948.f, 330.f, 2.2f, 2.f},
		{800.f, 850.f, 326.f, 2.0f, 2.f}, {910.f, 972.f, 340.f, 1.4f, 1.f}, {985.f, 858.f, 286.f, 1.2f, 0.f}, {770.f, 915.f, 346.f, 2.6f, 2.f}};
	int isle[9];
	for (int i = 0; i < 9; ++i)
	{
		const Vec3 at = At(loose[i][0], loose[i][1], loose[i][2]);
		isle[i] = w.PutAt(Piece::Island, at, 47.f * static_cast<float>(i), {loose[i][3], loose[i][3], loose[i][3]});
		if (loose[i][4] == 1.f) { w.PutAt(Piece::TowerRuin, at + Vec3(-300.f, 200.f, 0.f), 30.f * static_cast<float>(i), {0.9f, 0.9f, 0.9f}); }
		if (loose[i][4] == 2.f) { w.PutAt(Piece::Pagoda, at + Vec3(-200.f, 0.f, 0.f), 25.f * static_cast<float>(i)); w.PutAt(Piece::ArchRuin, at + Vec3(900.f, 500.f, 0.f), 70.f); }
	}
	const float hops[7][3] = {{955.f, 924.f, 300.f}, {948.f, 868.f, 296.f}, {908.f, 921.f, 307.f}, {895.f, 864.f, 310.f}, {862.f, 934.f, 320.f}, {838.f, 852.f, 316.f}, {900.f, 955.f, 326.f}};
	for (int i = 0; i < 7; ++i) { w.PutAt(Piece::Island, At(hops[i][0], hops[i][1], hops[i][2]), 60.f * static_cast<float>(i), {0.45f, 0.45f, 0.45f}); const Vec3 a = At(hops[i][0], hops[i][1], hops[i][2] + 11.f); w.PutAt(Piece::BellAnchor, a); w.anchors.push_back(a); }

	// Below: the broken aqueduct and the winches that raise the bridge.
	Travel("shrine-court", "Aqueduct Shrine", 940.f, 654.f, -90.f);
	Bell("bell-court", "Bell under the Court", 922.f, 663.f);
	const float winch[3][3] = {{926.f, 622.f, 40.f}, {951.7f, 616.6f, 130.f}, {972.f, 652.f, 200.f}};
	for (int i = 0; i < 3; ++i) { char id[16]; std::snprintf(id, sizeof(id), "winch-%d", i + 1); w.Put(Piece::Winch, winch[i][0], winch[i][1], winch[i][2], 0.f, {1.2f, 1.2f, 1.2f}); w.AddThing(ThingKind::Winch, id, "Bridge winch", w.building, OnLand(winch[i][0], winch[i][1] + 1.9f), winch[i][2]); }
	for (int i = 0; i < 16; ++i)
	{
		const float x = 620.f + 40.f * static_cast<float>(i), g = World::Height(x * kM, 566.f * kM) / kM;
		if (g > 172.f || g < 96.f || i == 5 || i == 9 || i == 10) { continue; }
		w.PutAt(Piece::Aqueduct, At(x, 566.f, 146.f), 0.f);
		if (g < 142.f)
		{
			// The pillar stands 17 m from the middle of its span, and its foot reaches the lowest ground below it.
			float low = g;
			for (int k = 0; k < 9; ++k) { low = std::min(low, World::Height((x - 17.f + 3.6f * static_cast<float>(k / 3 - 1)) * kM, (566.f + 3.2f * static_cast<float>(k % 3 - 1)) * kM) / kM); }
			w.PutAt(Piece::Terrace, At(x - 17.f, 566.f, 143.f), 0.f, {0.36f, 0.32f, (143.f - low + 4.f) / 9.f});
		}
	}
	w.Put(Piece::ArchRuin, 958.f, 664.f, 30.f); w.Put(Piece::ArchRuin, 916.f, 634.f, 100.f); w.Put(Piece::HouseLow, 968.f, 636.f, 150.f);
	Look("look-court", "Bridge Head", At(1062.f, 906.f, 298.f));

	Hidden(w.items[static_cast<size_t>(isle[0])].pos + Vec3(300.f, -300.f, 0.f), "On an island north of the forecourt");
	Hidden(w.items[static_cast<size_t>(isle[1])].pos + Vec3(500.f, -500.f, 0.f), "On an island south of the forecourt");
	Hidden(w.items[static_cast<size_t>(isle[3])].pos + Vec3(300.f, 300.f, 0.f), "Over the Sculptor's yard");
	Hidden(w.items[static_cast<size_t>(isle[4])].pos + Vec3(700.f, -900.f, 0.f), "Beside a pagoda in the sky");
	Hidden(OnLand(912.f, 668.f), "Below the aqueduct");
	Hidden(OnLand(1232.f, 790.f), "On the climb to the bridge head");
	Hidden(OnLand(640.f, 838.f), "On the old Court road");
	Hidden(At(955.f, 893.f, 298.f) + Vec3(-800.f, 1500.f, 0.f), "At the edge of the forecourt");

	Person("mason", "Mason's ghost", 946.f, 632.f, 2, "We built the bridge to be raised from below, so no one above could leave. Three winches. All of them stiff.");
	Person("scribe", "Scribe of the Court", 930.f, 646.f, 1, "Three names were carved out of the ruins and dropped. Find them, and I will set them back.");
	const Vec3 names[3] = {OnLand(962.f, 668.f), OnLand(1080.f, 598.f), At(1060.f, 886.f, 298.f)};
	for (int i = 0; i < 3; ++i) { char id[16]; std::snprintf(id, sizeof(id), "name-%d", i + 1); w.AddThing(ThingKind::Relic, id, "Carved name", w.building, names[i], 0.f, "name"); }
	for (int i = 0; i < 4; ++i) { char id[24]; std::snprintf(id, sizeof(id), "shade-%02d", i); Thing& t = w.AddThing(ThingKind::Resident, id, "Wandering spirit", w.building, OnLand(926.f + 9.f * static_cast<float>(i), 634.f), 0.f); t.look = 23; t.path = {t.pos, OnLand(926.f + 9.f * static_cast<float>(i), 648.f)}; t.reach = 160.f; }
	Discovery("note-court", "A child's drawing", At(955.f, 893.f, 298.05f) + Vec3(900.f, -900.f, 0.f), "Two figures on a roof. One is colored in. The other is only an outline.");

	Fight("court-road", "Court road sentries", OnLand(800.f, 716.f), {Foe::Halberdier, Foe::Halberdier, Foe::Slinger}, 16.f);
	Fight("bridge-guard", "Bridge guard", OnLand(1180.f, 886.f), {Foe::Bulwark, Foe::Chanter, Foe::Veiled}, 16.f);
	Fight("lost-mason", "An unnamed spirit", OnLand(960.f, 606.f), {Foe::Veiled, Foe::Husk}, 12.f, true);
	Trial("trial-court", "Trial of the Span", 932.f, 662.f, "waves");
	w.AddThing(ThingKind::Supply, "supply-" + std::to_string(w.things.size()), "Healing herbs", w.building, OnLand(950.f, 660.f));
}

void Maker::Wilds()
{
	w.building = Region::Crownreach;
	// The seated colossi across the river, with cliffs and falls between them.
	w.Put(Piece::Statue, 450.f, 470.f, 222.f, -2.f, {1.35f, 1.35f, 1.35f});
	w.Put(Piece::Statue, 690.f, 560.f, 215.f, -2.f, {1.1f, 1.1f, 1.1f});
	const float crag[10][4] = {{500.f, 430.f, 200.f, 2.2f}, {540.f, 500.f, 230.f, 2.6f}, {420.f, 530.f, 210.f, 2.3f}, {600.f, 470.f, 220.f, 2.0f}, {380.f, 420.f, 190.f, 1.5f}, {740.f, 520.f, 200.f, 2.2f}, {650.f, 620.f, 230.f, 2.4f}, {780.f, 600.f, 210.f, 1.8f}, {-90.f, 420.f, 170.f, 1.6f}, {60.f, 470.f, 190.f, 1.9f}};
	for (const auto& c : crag)
	{
		w.Put(Piece::Cliff, c[0], c[1], c[2], -2.f, {c[3], c[3], c[3]});
		w.Put(Piece::Waterfall, c[0] + 11.f * c[3] * std::cos(c[2] * kDeg), c[1] + 11.f * c[3] * std::sin(c[2] * kDeg) + 5.f, c[2], 20.f * c[3], {0.8f, 0.9f, 0.7f * c[3]});
	}
	// Water covers every tile that dips below sea level. The lake and the river of the second shore stand higher and have only their baked panes.
	for (int ix = 0; ix < kLandRows; ++ix)
	{
		for (int iy = 0; iy < kLandCols; ++iy)
		{
			const float cx = (static_cast<float>(ix) + 0.5f) * kTile + kMapSouth, cy = (static_cast<float>(iy) + 0.5f) * kTile + kMapWest;
			bool wet = false;
			for (int k = 0; k < 144 && !wet; k += cy > kFarShore ? 5 : 1) { wet = World::Height(cx + (static_cast<float>(k % 12) - 5.5f) * kTile / 12.f, cy + (static_cast<float>(k / 12) - 5.5f) * kTile / 12.f) < 0.f; }
			if (wet) { w.building = World::RegionAt({cx, cy, 0.f}); w.PutAt(Piece::WaterSheet, {cx, cy, 0.f}); }
		}
	}
	keep = {{-242.f, 242.f, -245.f, 190.f}, {-1345.f, -1165.f, 170.f, 390.f}, {262.f, 470.f, -1300.f, -1060.f}, {205.f, 266.f, -1264.f, -1204.f}, {1380.f, 1690.f, -400.f, -130.f},
		{205.f, 300.f, 846.f, 945.f}, {300.f, 380.f, 970.f, 1050.f}, {95.f, 165.f, 1005.f, 1075.f}, {895.f, 990.f, 595.f, 695.f}, {1046.f, 1100.f, 870.f, 925.f}, {395.f, 505.f, 415.f, 520.f}, {645.f, 735.f, 515.f, 600.f}};
	w.building = Region::CedarVale;
	Forest(250.f, 930.f, 330.f, 2600, true);
	Forest(-100.f, 720.f, 420.f, 1500, false);
	Forest(560.f, 640.f, 300.f, 900, false);
	w.building = Region::Crownreach;
	Forest(60.f, 380.f, 210.f, 620, true);
	Forest(330.f, -240.f, 260.f, 620, false);
	Forest(-350.f, -60.f, 260.f, 560, true);
	w.building = Region::AshSteps;
	Forest(60.f, -620.f, 300.f, 380, false);
	w.building = Region::DrownedHarbor;
	Forest(-900.f, 60.f, 330.f, 700, false);
	w.building = Region::WhiteCrown;
	Forest(1250.f, -260.f, 380.f, 700, false);
	w.building = Region::HangingCourt;
	Forest(1000.f, 560.f, 300.f, 520, false);
	for (int i = 0; i < 1500; ++i)
	{
		const float x = rng.R(-1500.f, 1850.f), y = rng.R(-1700.f, 1600.f);
		if (Blocked(keep, x, y, 4.f) || World::Height(x * kM, y * kM) < 100.f || !Clear(x, y, 5.f)) { continue; }
		w.building = World::RegionAt(OnLand(x, y));
		const float s = rng.R(0.7f, 2.2f);
		w.Put(rng.P(0.22f) ? Piece::Boulder : Piece::Rock, x, y, rng.R(0.f, 360.f), 0.f, {s, s, s * rng.R(0.7f, 1.1f)});
	}
}
} // namespace

void World::Build()
{
	items.clear(); things.clear(); moved.clear(); marks.clear(); works.clear(); crafts.clear(); loose.clear(); encounters.clear(); bars.clear(); anchors.clear(); routes.clear(); roads.clear(); giants.clear(); carriers.clear();
	RoadLines(roads);
	// A guardian without an arena yet waits, out of reach, on the ground that was levelled for it.
	for (int i = 0; i < kBosses; ++i) { Arena& a = arenas[i]; a = Arena(); a.boss = static_cast<Boss>(i); a.pos = a.gate = Centre(GetBoss(a.boss).region); }
	for (int i = 0; i < kFarPlots; ++i) { const FarPlot& p = Plot(i); if (p.kind == PlotKind::Arena) { Arena& a = arenas[p.boss]; a.pos = p.pos; a.radius = p.radius; a.yaw = p.yaw; a.gate = p.gate; } }
	Maker m{*this, Rng{2207u}, {}};
	m.Crownreach();
	m.Cedar();
	m.Harbor();
	m.Ash();
	m.White();
	m.Court();
	m.Wilds();
	FarCrossing(*this); FarDelta(*this); FarOchre(*this); FarBasalt(*this);
	BuildOutposts();
	FarForts(*this);
	BuildMarks();
	m.Giants();
	FarOrchard(*this); FarMirror(*this); FarStillwater(*this);
	BuildRanged();
	BuildByways();
	FarWild(*this); // last, so that no reeds come up through a floor
	StoryPlaces(*this);
	PlacesCrownreach(*this); PlacesCedar(*this); PlacesHarbor(*this); PlacesAsh(*this); PlacesWhite(*this); PlacesCourt(*this);
	PlacesDelta(*this); PlacesOchre(*this); PlacesBasalt(*this); PlacesOrchard(*this); PlacesMirror(*this); PlacesStillwater(*this);
	BuildCraft();
	Furnish(*this);
	Racks(*this);
	BuildReach();
	for (const Layer l : {Layer::Always, Layer::RoofShut, Layer::DocksDark, Layer::FurnaceBlocked, Layer::ChoirLost, Layer::BridgeFallen, Layer::CourtSealed, Layer::CityBefore, Layer::Mill, Layer::CrossingShut, Layer::StillwaterShut, Layer::SnareSet, Layer::BeaconDark}) { SetLayer(l, true); }
	for (int r = 0; r < kRegions; ++r) { for (int k = 0; k < kOwn / 2; ++k) { SetLayer(LayerOf(static_cast<Region>(r), k), true); } }
}
} // namespace ab
