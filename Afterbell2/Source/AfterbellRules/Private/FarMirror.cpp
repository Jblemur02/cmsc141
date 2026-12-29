#include "FarField.h"

// The Mirror Coast. White cliffs, salt pans that flood twice in every five minutes, and lights that nobody dares to light.
namespace ab
{
namespace
{
using House = FarField::House;
constexpr float kCoveX = 1430.f, kCoveY = 5420.f;        // the middle of the salt pans
Vec2 InCove(float a, float r) { const Vec3 d = YawDir(a); return {kCoveX + d.x * r, kCoveY + d.y * r}; }

House LimeStreet(Rng& r)
{
	const float k = r.F();
	return k < 0.16f ? House{Piece::Count, 5.f, 5.f, 1.f} : k < 0.30f ? House{Piece::HouseLow, 6.2f, 5.4f, 1.f} : House{Piece::LimeHouse, 5.f, 5.f, 1.f};
}

/** The cliff path: galleries down the western wall of the cove, over the sand, and up into the fallen light. */
void Cliffs(FarField& f)
{
	const auto Rock = [](float a, float z) { float r = 205.f; while (r < 300.f) { const Vec2 p = InCove(a, r); if (FarHeight(p.x, p.y) > z) { break; } r += 0.5f; } return r; };
	// What comes after each gallery: the next one a step lower, a missing one to jump, or a drop to a lower path.
	constexpr char kWay[] = "wwwwgwwdwwwwgwwdwwwgwdwwwgwdww";
	constexpr int kDecks = static_cast<int>(sizeof(kWay)) - 1;
	std::vector<Vec3> way;
	{ const Vec2 p = InCove(240.f, Rock(240.f, 36.2f) + 3.f); way.push_back(OnLand(p.x, p.y)); }
	// Where each gallery begins and ends: an angle, a height, and how far out the rock lets it hang.
	struct Hold { float a, r, z; };
	std::vector<Hold> from, to;
	float a = 242.5f, z = 35.4f;
	for (int i = 0; i < kDecks; ++i)
	{
		const char next = i + 1 < kDecks ? kWay[i + 1] : 'w';
		const auto Out = [&](float at) { float r = 999.f; for (float o = -1.6f; o < 1.7f; o += 0.4f) { r = std::min(r, Rock(at + o, z - 0.3f)); } return r - 1.7f; };
		const float wide = 7.7f / 250.f / kDeg;
		from.push_back({a, Out(a), z}); to.push_back({a + wide, Out(a + wide), z});
		a += wide * (next == 'g' ? 1.6f : 1.045f);
		z -= next == 'd' ? 5.6f : 0.42f;
	}
	// The rock has corners; carpenters do not like them. No hold lies much further out than the one before.
	for (int k = 0; k < 40; ++k) { for (size_t i = 0; i < from.size(); ++i) { from[i].r = std::min(from[i].r, to[i].r + 2.4f); to[i].r = std::min(to[i].r, from[i].r + 2.4f); if (i + 1 < from.size()) { const float slack = from[i + 1].z < to[i].z - 1.f ? 4.f : 0.5f; from[i + 1].r = std::min(from[i + 1].r, to[i].r + slack); to[i].r = std::min(to[i].r, from[i + 1].r + slack); } } }
	Vec2 last{};
	for (size_t i = 0; i < from.size(); ++i)
	{
		const Vec2 p = InCove(from[i].a, from[i].r), q = InCove(to[i].a, to[i].r), mid{(p.x + q.x) * 0.5f, (p.y + q.y) * 0.5f};
		const float yaw = std::atan2(q.y - p.y, q.x - p.x) / kDeg - 90.f, len = std::sqrt((q.x - p.x) * (q.x - p.x) + (q.y - p.y) * (q.y - p.y));
		const Vec3 at(mid.x * kM, mid.y * kM, from[i].z * kM);
		f.w.PutAt(Piece::CliffWalk, at, yaw, {1.f, (len + 0.1f) / 8.f, 1.f});
		if (i % 7 == 3) { f.w.PutAt(Piece::Pots, at - YawDir(yaw) * 82.f, 40.f * static_cast<float>(i)); }
		if (i + 1 == from.size() || kWay[i + 1] != 'w') { way.push_back(at); }
		last = q;
	}
	// Over the sand by the old mooring stones. When the tide is in they are a hand under water.
	const Vec2 shore = last, light{1618.f, 5296.f};
	const Vec2 bank{1593.f, 5331.f};
	const float d = std::sqrt((bank.x - shore.x) * (bank.x - shore.x) + (bank.y - shore.y) * (bank.y - shore.y));
	const int stones = static_cast<int>(d / 4.2f);
	for (int i = 1; i < stones; ++i) { const float k = static_cast<float>(i) / static_cast<float>(stones), bend = std::sin(k * 3.14159f) * -9.f; const float x = Lerp(shore.x, bank.x, k) + (bank.y - shore.y) / d * bend, y = Lerp(shore.y, bank.y, k) - (bank.x - shore.x) / d * bend; const float turn = DirYaw({bank.x - shore.x, bank.y - shore.y, 0.f}) + 9.f * std::sin(static_cast<float>(i) * 1.7f); f.w.PutAt(Piece::Quay, Vec3(x, y, 1.25f + 0.1f * std::sin(static_cast<float>(i) * 2.f)) * kM + YawDir(turn) * 105.f, turn, {2.1f, 0.27f, 0.5f}); f.Keep(x, y, 1.6f); if (i == stones / 2) { way.push_back({x * kM, y * kM, 135.f}); } }
	f.w.Put(Piece::LighthouseRuin, light.x, light.y, 150.f); f.Keep(light.x, light.y, 13.f); const int ruin = static_cast<int>(f.w.items.size()) - 1;
	way.push_back(OnLand(1596.f, 5333.f)); way.push_back(f.Above(ruin, 0.f, 0.f, 0.24f));
	{ const float up = 66.f + 42.f * 21.f, at = 70.f + 13.f * 21.f, r = Lerp(520.f, 400.f, Clamp01(up / 2200.f)) - 150.f; const Vec3 p = YawDir(at) * (r / kM); way.push_back(f.Above(ruin, p.x, p.y, up / kM)); }
	f.w.routes.push_back({"trial-cliffs", "Take the cliff path", way});
	f.Trial("trial-cliffs", "The keepers' way", way[0].x / kM - 5.f, way[0].y / kM - 7.f, "race");
	f.Discovery("note-tides", "A tide table with one entry", way[way.size() - 2] + Vec3(0.f, 0.f, 6.f), "Low water, high water, low water. Then, over the whole of the next page: it comes when he falls.");
}
void Lights(FarField& f)
{
	// The one light still whole stands dark on the eastern head. The others fell, and each lies towards the next.
	const int dark = f.w.Put(Piece::Lighthouse, 1684.f, 5166.f, 200.f); f.Keep(1684.f, 5166.f, 13.f);
	f.Hidden(f.Above(dark, 3.6f, 0.f, 34.12f), "On the gallery of the Dark Light, where the last keeper stood");
	f.Discovery("note-dark-light", "The keeper's last entry", OnLand(1673.f, 5160.f), "Oil for eleven years. Wick trimmed. I will not light it. Whatever comes to a light here comes from below.");
	f.w.Put(Piece::LighthouseRuin, 1742.f, 4084.f, 250.f); f.Keep(1742.f, 4084.f, 15.f);
	f.w.Put(Piece::LighthouseRuin, 1646.f, 4600.f, 20.f); f.Keep(1646.f, 4600.f, 15.f);
	const FarPlot& a = FarField::PlotAt("mirror-look1"); f.Look("look-gannet", "Gannet Head", a.pos);
	const FarPlot& b = FarField::PlotAt("mirror-look2"); f.Look("look-dark-light", "Dark Light", b.pos);
	// Out of the cove and over open water. The rock has one ledge that no wave reaches.
	{ const Vec2 p = FarField::Even(1738.f, 5381.f, 11.f, 2.6f, 26.f); f.Hidden(OnLand(p.x, p.y), "On the bare rock outside the cove. Only a swimmer gets there"); }
	f.Hidden(OnLand(1748.f, 4122.f), "On the last grass of Gannet Head, past the fallen light");
}

/** Saltglass, round the crossing by the Lamp Shrine: lime houses, drying yards, and mirrors waiting for a buyer. */
void Saltglass(FarField& f)
{
	const Vec2 cross{1290.f, 4870.f};
	const Vec2 out[] = {{1394.f, 4842.f}, {1278.f, 4775.f}, {1243.f, 4951.f}, {1200.f, 4902.f}};
	f.steep = 2.4f; f.settle = 0.6f;
	// The one lamp on the coast that is lit. It stands no higher than it must.
	{ const FarPlot& s = FarField::PlotAt("mirror-shrine"); const Vec3 p = s.pos + YawDir(s.yaw + 180.f) * 1500.f; f.w.Put(Piece::Lighthouse, p.x / kM, p.y / kM, s.yaw, -0.4f, {0.5f, 0.5f, 0.5f}); f.Keep(p.x / kM, p.y / kM, 7.f); }
	// Four houses hold the corners of the crossing, and the salt flags between them are swept every morning.
	for (const Vec3& h : {Vec3{1306.f, 4885.f, 215.f}, Vec3{1279.f, 4850.f, 40.f}, Vec3{1272.f, 4884.f, 330.f}}) { if (!f.Laid(h.x, h.y) && f.Fits(h.x, h.y, h.z, 5.4f, 4.8f, 0.6f)) { f.Raise(Piece::LimeHouse, h.x, h.y, h.z, 5.4f, 4.8f); } }
	for (int i = -4; i <= 4; ++i) { for (int k = -4; k <= 4; ++k) { if (i * i + k * k < 15) { const float x = cross.x + 4.f * static_cast<float>(i), y = cross.y + 4.f * static_cast<float>(k); if (FarField::Rough(x, y, 0.f, 2.f, 2.f) < 0.5f) { f.w.PutAt(Piece::Slab, Vec3(x, y, std::ceil(FarHeight(x, y) * 5.f) * 0.2f) * kM, 0.f); } } } }
	for (const Vec2& o : out) { for (const float side : {1.f, -1.f}) { f.Row(cross, o, side, 3.6f, 3.f, LimeStreet); } }
	f.Row({1243.f, 4951.f}, {1210.f, 5040.f}, 1.f, 4.f, 8.f, LimeStreet); f.Row({1278.f, 4775.f}, {1262.f, 4660.f}, -1.f, 4.f, 9.f, LimeStreet);
	f.Row({1322.f, 4846.f}, {1330.f, 4768.f}, 1.f, 2.5f, 4.f, LimeStreet); f.Row({1322.f, 4846.f}, {1330.f, 4768.f}, -1.f, 2.5f, 4.f, LimeStreet);
	f.Row({1356.f, 4834.f}, {1362.f, 4774.f}, 1.f, 2.5f, 4.f, LimeStreet); f.Row({1262.f, 4908.f}, {1300.f, 4970.f}, 1.f, 4.f, 5.f, LimeStreet); f.Row({1300.f, 4916.f}, {1330.f, 4968.f}, -1.f, 2.5f, 4.f, LimeStreet);
	// Back lanes, for whoever came later.
	f.Row({1286.f, 4872.f}, {1262.f, 4908.f}, 1.f, 17.f, 4.f, LimeStreet); f.Row({1312.f, 4866.f}, {1350.f, 4926.f}, 1.f, 3.f, 5.f, LimeStreet); f.Row({1312.f, 4866.f}, {1350.f, 4926.f}, -1.f, 3.f, 5.f, LimeStreet);
	f.Row({1284.f, 4838.f}, {1236.f, 4800.f}, 1.f, 3.f, 4.f, LimeStreet); f.Row({1284.f, 4838.f}, {1236.f, 4800.f}, -1.f, 3.f, 4.f, LimeStreet); f.Row({1262.f, 4880.f}, {1222.f, 4846.f}, 1.f, 3.f, 4.f, LimeStreet); f.Row({1262.f, 4880.f}, {1222.f, 4846.f}, -1.f, 3.f, 4.f, LimeStreet);
	const size_t homes = f.built.size();
	for (size_t i = 0; i < homes; ++i)
	{
		// Every yard has something set out to dry or to be looked into.
		const FarField::Plan p = f.built[i]; const Vec3 u = YawDir(p.yaw), v = YawRight(p.yaw);
		const float x = p.x - u.x * (p.hx + 4.6f), y = p.y - u.y * (p.hx + 4.6f), sx = p.x + u.x * (p.hx + 1.8f) + v.x * p.hy, sy = p.y + u.y * (p.hx + 1.8f) + v.y * p.hy;
		if (f.Wild(x, y, 3.6f) && FarField::Rough(x, y, p.yaw, 3.f, 3.f) < 1.2f) { f.Put(i % 3 == 0 ? Piece::SaltMirror : Piece::SaltCones, x, y, i % 3 == 0 ? 330.f : 60.f * static_cast<float>(i)); f.Keep(x, y, 3.4f); }
		if (i % 2 == 0 && !f.Laid(sx, sy)) { f.Put(i % 4 ? Piece::Sacks : Piece::Barrel, sx, sy, 70.f * static_cast<float>(i)); }
	}
	for (const Vec3& s : {Vec3{1301.f, 4858.f, 120.f}, Vec3{1304.f, 4879.f, 210.f}, Vec3{1280.f, 4880.f, 300.f}}) { f.Put(s.z > 200.f ? Piece::StallBlue : Piece::Stall, s.x, s.y, s.z); }
	f.Put(Piece::CoveredCart, 1282.f, 4860.f, 80.f); f.Put(Piece::Cart, 1310.f, 4866.f, 200.f);
	for (const Vec2& p : {Vec2{1297.f, 4874.f}, Vec2{1283.f, 4866.f}, Vec2{1331.f, 4852.f}, Vec2{1358.f, 4846.f}, Vec2{1291.f, 4836.f}, Vec2{1286.f, 4806.f}, Vec2{1272.f, 4893.f}, Vec2{1258.f, 4917.f}}) { f.Put(Piece::LanternPost, p.x, p.y, f.ToRoad(p.x, p.y)); }
	f.Discovery("note-saltglass", "A mirror returned", OnLand(1306.f, 4884.f), "Returned by the buyer. The likeness is good. It is also asleep, and the buyer was not.");
	f.Trial("trial-mirror", "Trial of the Mirror Coast", 1340.f, 4914.f, "waves");
	f.steep = 1.3f; f.settle = 0.22f;
}
/** The hamlet under the Cliff Bell, and the salt lift above the pans. */
void Hamlets(FarField& f)
{
	f.Row({1580.f, 4262.f}, {1508.f, 4285.f}, 1.f, 4.f, 6.f, LimeStreet); f.Row({1583.f, 4264.f}, {1592.f, 4344.f}, -1.f, 4.f, 6.f, LimeStreet); f.Row({1574.f, 4254.f}, {1500.f, 4192.f}, 1.f, 4.f, 9.f, LimeStreet);
	f.Put(Piece::Cart, 1572.f, 4268.f, 20.f); f.Put(Piece::Stall, 1588.f, 4252.f, 240.f); f.Put(Piece::LanternPost, 1573.f, 4263.f); f.Put(Piece::WindChimes, 1556.f, 4306.f);
	f.Row({1188.f, 5224.f}, {1194.f, 5130.f}, 1.f, 4.f, 6.f, LimeStreet); f.Row({1194.f, 5226.f}, {1262.f, 5214.f}, 1.f, 4.5f, 6.f, LimeStreet); f.Row({1184.f, 5240.f}, {1130.f, 5320.f}, -1.f, 4.f, 9.f, LimeStreet);
	for (const Vec3& q : {Vec3{1254.f, 5232.f, 60.f}, Vec3{1240.f, 5240.f, 60.f}}) { if (f.Wild(q.x, q.y, 2.f)) { f.Put(Piece::Winch, q.x, q.y, q.z); f.Keep(q.x, q.y, 3.f); } }
	for (const Vec2& p : {Vec2{1228.f, 5236.f}, Vec2{1220.f, 5244.f}, Vec2{1234.f, 5251.f}}) { if (f.Wild(p.x, p.y, 3.4f)) { f.Put(Piece::SaltCones, p.x, p.y, 3.f * p.x); f.Keep(p.x, p.y, 3.6f); } }
	f.Put(Piece::Cart, 1212.f, 5234.f, 80.f); f.Put(Piece::CoveredCart, 1200.f, 5236.f, 110.f); f.Put(Piece::LanternPost, 1196.f, 5222.f, 180.f);
}
/** Fields of mirrors on the heights. They used to throw the first light inland. */
void Mirrors(FarField& f)
{
	for (int i = 0; i < 9; ++i) { for (int k = 0; k < 3; ++k) { const float x = 1452.f + 15.f * static_cast<float>(k), y = 4604.f + 11.f * static_cast<float>(i); if (f.Wild(x, y, 2.f)) { f.Put(Piece::SaltMirror, x, y, 205.f + 2.f * static_cast<float>(i)); f.Keep(x, y, 3.f); } } }
	// Seven of them have been turned by hand. They all look at one stone.
	const Vec2 eye{1398.f, 4470.f};
	for (int i = 0; i < 7; ++i) { const float a = 51.4f * static_cast<float>(i) + 20.f, r = 17.f + 3.f * static_cast<float>(i % 3); const Vec3 d = YawDir(a); f.Put(Piece::SaltMirror, eye.x + d.x * r, eye.y + d.y * r, Wrap180(a + 180.f)); f.Keep(eye.x + d.x * r, eye.y + d.y * r, 3.f); }
	f.Hidden(OnLand(eye.x, eye.y), "Where seven mirrors look, in the hollow south of the Burning Glass");
	f.Keep(eye.x, eye.y, 9.f);
	// The Burning Glass: a ring that throws everything back at whoever stands in it.
	const FarPlot& g = FarField::PlotAt("lensmaker");
	for (int i = 0; i < 18; ++i)
	{
		const float a = g.yaw + 20.f * static_cast<float>(i); if (i < 2 || i > 16) { continue; }
		const Vec3 p = g.pos + YawDir(a) * (g.radius + 260.f);
		f.w.PutAt(i % 3 ? Piece::SaltMirror : Piece::Column, OnLand(p.x / kM, p.y / kM), Wrap180(a + 180.f), i % 3 ? Vec3(1.15f, 1.15f, 1.15f) : Vec3(1.2f, 1.2f, 0.9f));
	}
	{ const Vec3 p = g.pos - YawDir(g.yaw) * (g.radius + 1150.f); f.w.PutAt(Piece::SaltMirror, OnLand(p.x / kM, p.y / kM, -0.5f), g.yaw, {2.6f, 2.6f, 2.6f}); f.Keep(p.x / kM, p.y / kM, 9.f); }
	for (const float s : {-1.f, 1.f}) { const Vec3 p = g.pos + YawDir(g.yaw + s * 22.f) * (g.radius - 130.f); f.w.PutAt(Piece::Torch, OnLand(p.x / kM, p.y / kM)); const Vec3 q = g.pos + YawDir(g.yaw + s * 40.f) * (g.radius + 1000.f); if (f.Fits(q.x / kM, q.y / kM, g.yaw, 5.f, 5.f)) { f.Raise(Piece::LimeHouse, q.x / kM, q.y / kM, g.yaw, 5.f, 5.f); } }
}
/** The pans: salt raked into cones, mirrors set out to whiten, and boats that wait for the water. */
void Pans(FarField& f)
{
	// Broken arches round the ring where the knight keeps his hour.
	const FarPlot& ring = FarField::PlotAt("reef-knight");
	for (int i = 0; i < 9; ++i)
	{
		const float a = ring.yaw + 40.f * static_cast<float>(i); if (i == 0) { continue; }
		const Vec3 p = ring.pos + YawDir(a) * (ring.radius + (i % 3 == 0 ? 420.f : 330.f));
		if (i % 3 == 0) { f.w.PutAt(Piece::TideArcade, OnLand(p.x / kM, p.y / kM, -0.2f), Wrap180(a + 180.f)); } else { f.w.PutAt(Piece::Column, OnLand(p.x / kM, p.y / kM, -0.2f), 30.f * a, {1.f, 1.f, i % 2 ? 0.75f : 0.45f}); }
	}
	int n = 0;
	for (float gx = 1180.f; gx < 1680.f; gx += 13.f)
	{
		for (float gy = 5190.f; gy < 5660.f; gy += 13.f)
		{
			const float x = gx + f.rng.R(0.f, 13.f), y = gy + f.rng.R(0.f, 13.f), luck = f.rng.F(), h = FarHeight(x, y);
			const float d = std::sqrt((x - kCoveX) * (x - kCoveX) + (y - kCoveY) * (y - kCoveY));
			if (d > 212.f || h < 0.12f || h > 1.2f || f.Laid(x, y)) { continue; }
			bool clear = true; for (const FarField::Ring& k : f.keep) { clear = clear && (k.x - x) * (k.x - x) + (k.y - y) * (k.y - y) > (k.r + 4.f) * (k.r + 4.f); }
			if (!clear || luck > 0.34f) { continue; }
			++n;
			if (luck < 0.05f) { f.Put(Piece::Skiff, x, y, 900.f * luck * 7.f, 0.f, 1.f); } else if (luck < 0.11f) { f.Put(Piece::SaltMirror, x, y, 200.f + 300.f * luck, -0.1f, 0.8f); } else { f.Put(Piece::SaltCones, x, y, 1000.f * luck, -0.05f, 0.8f + 0.6f * f.rng.F()); }
			f.Keep(x, y, 3.f);
		}
	}
	// One place at the foot of the eastern wall is only dry when the water is out.
	{ const Vec2 p = InCove(112.f, 219.f); f.Hidden(OnLand(p.x, p.y), "At the foot of the eastern cliff in the cove, dry for a minute and a half at a time"); for (const float s : {-1.f, 1.f}) { const Vec2 q = InCove(112.f + s * 1.6f, 217.f); f.Put(Piece::Boulder, q.x, q.y, 50.f * s, -0.3f, 0.9f); f.Keep(q.x, q.y, 4.f); } }
	f.Discovery("note-pans", "Two lines scratched in the salt", OnLand(1372.f, 5338.f), "Do not look down at noon. Under it, in the same hand: it was not noon.");
}
void Country(FarField& f)
{
	{ const float x = 1140.f, y = 4560.f; f.Hidden(OnLand(x, y), "In the wood below the old coach road, where it bends back from the wind"); }
	{ const float x = 1020.f, y = 5158.f; f.Hidden(OnLand(x, y), "Under a boulder on the southern downs, by the road to the lake"); for (int i = 0; i < 3; ++i) { const Vec3 d = YawDir(120.f * static_cast<float>(i) + 40.f) * 5.6f; f.Put(Piece::Boulder, x + d.x, y + d.y, 70.f * static_cast<float>(i)); f.Keep(x + d.x, y + d.y, 3.6f); } }
	// Wind keeps everything low. Cedars only stand where the ground folds.
	f.Grow(830.f, 1860.f, 4010.f, 5780.f, 19.f, 0.50f, 4201u, [&](float x, float y, float luck)
	{
		if (!f.Wild(x, y, 3.f)) { return false; }
		const float h = FarHeight(x, y), slope = std::max(std::fabs(FarHeight(x + 1.5f, y) - h), std::fabs(FarHeight(x, y + 1.5f) - h));
		if (h < 8.f || slope > 1.3f) { return false; }
		f.Put(x > 1500.f || luck < 0.05f ? Piece::DeadTree : luck < 0.30f ? Piece::CedarSmall : Piece::Cedar, x, y, 1440.f * luck, 0.f, 0.6f + 0.4f * f.rng.F());
		return true;
	});
	f.Grow(830.f, 1860.f, 4010.f, 5780.f, 30.f, 0.40f, 4202u, [&](float x, float y, float luck)
	{
		if (!f.Wild(x, y, 3.f) || FarHeight(x, y) < 1.4f) { return false; }
		f.Put(luck < 0.45f ? Piece::Boulder : Piece::Rock, x, y, 1440.f * luck, -0.1f, 0.7f + 0.9f * f.rng.F());
		return true;
	});
}
void Company(FarField& f)
{
	f.Fight("mirror-wreckers", "Wreckers with no wreck", OnLand(1602.f, 4394.f), {Foe::Watchman, Foe::Slinger, Foe::Watchman}, 14.f, true);
	f.Fight("mirror-coach", "The coach road", OnLand(1204.f, 4478.f), {Foe::Halberdier, Foe::Watchman, Foe::Slinger}, 14.f, false, {OnLand(1190.f, 4456.f), OnLand(1240.f, 4552.f)});
	f.Fight("mirror-likeness", "Likenesses on the pans", OnLand(1540.f, 5414.f), {Foe::Copy, Foe::Copy, Foe::Copy}, 14.f);
	f.Fight("mirror-downs", "Hounds on the downs", OnLand(1068.f, 4960.f), {Foe::Hound, Foe::Hound, Foe::Watchman}, 14.f);
	f.Fight("mirror-heights", "Bulwark in the wind", OnLand(1520.f, 4950.f), {Foe::Bulwark, Foe::Slinger, Foe::Slinger}, 14.f);
	f.Fight("mirror-far-road", "Salt tax", OnLand(1106.f, 5470.f), {Foe::Halberdier, Foe::Halberdier, Foe::Bulwark}, 14.f, false, {OnLand(1106.f, 5440.f), OnLand(1118.f, 5505.f)});
}
// --- The four garrisons -----------------------------------------------------------------------------------------------
void TernRock(FarField& f)
{
	// Half a lighthouse on a cliff, and eight men who send signals to the other half.
	FarCamp c(f, "tern-rock"); c.odd = Foe::Slinger;
	c.Put(Piece::LighthouseRuin, -9.f, -7.f, 20.f, 0.f, {1.f, 1.f, 1.f});
	c.Tower(4.f, 13.f, -90.f);
	c.Store(-11.f, 12.f, -60.f, c.plain, c.heavy);
	c.Alarm(6.f, -10.f, 2.f, -8.f, 0.f);
	c.Crates({{10.f, 7.f, 15.f}, {2.f, 5.f, -30.f}, {-3.f, 17.f, 50.f}});
	for (const Vec3& p : {Vec3{13.f, -12.f, 200.f}, Vec3{17.f, 9.f, 150.f}, Vec3{-17.f, 1.f, 20.f}}) { c.Put(Piece::SaltMirror, p.x, p.y, p.z); }
	c.Line(Piece::Wall, {19.f, -14.f}, {19.f, -6.f}, 8.f); c.Line(Piece::Wall, {16.f, 14.f}, {9.f, 19.f}, 8.f);
	c.Put(Piece::Cart, 12.f, 12.f, 70.f); c.Put(Piece::Barrel, 3.f, 8.5f); c.Put(Piece::Sacks, 9.f, 4.5f); c.Put(Piece::Boulder, -19.f, -14.f, 30.f, 0.f, {0.7f, 0.7f, 0.7f}); c.Put(Piece::Boulder, 8.f, -20.f, 80.f, 0.f, {0.6f, 0.6f, 0.6f});
	c.Lights({{17.f, 4.5f}, {17.f, -4.5f}, {-4.f, 4.f}});
	c.Hide({{22.f, -9.f}, {21.f, 13.f}, {-20.f, 7.f}, {-18.f, 18.f}, {-1.f, -21.f}, {12.f, -17.f}, {-26.5f, -7.3f}, {5.f, 20.f}});
	c.Stand(c.plain, 18.f, -2.5f, 0.f); c.Stand(c.heavy, 18.f, 2.f, 0.f);
	c.Walk(c.odd, {{12.f, 0.f}, {2.f, 0.f}, {-3.f, 7.f}, {2.f, 0.f}});
	c.Lead({{6.f, -3.f}, {-1.f, -1.f}, {-2.f, -14.f}, {-1.f, -1.f}});
	c.o.spare = c.At(-10.f, -8.5f, 0.3f); c.Banner(16.f, 6.f); c.Stall(7.f, 1.f);
	c.Done("Glass, wick, lamp oil. The oil sells slowly here. You will hear why.", {-11.f, 4.f}, "Salt eats an edge in a week. I will show you what to rub on it.", {10.f, 2.5f}, "Every night they flashed a lamp at a light that fell down before I was born. Twice it answered.", {{22.f, 0.f}, {12.f, 0.f}});
}
void SilverDocks(FarField& f)
{
	// Quays and a crane on dry sand. They wait at them all the same, and they sweep them.
	FarCamp c(f, "silver-docks"); c.odd = Foe::Slinger;
	for (const float r : {-15.f, 15.f}) { c.Put(Piece::Pier, 3.f, r, 0.f, 0.f, {1.f, 1.3f, 1.f}); c.Put(Piece::Pier, -14.f, r, 0.f, 0.f, {1.f, 1.3f, 1.f}); }
	c.Put(Piece::Pier, -20.f, 0.f, 90.f, 0.f, {1.2f, 1.f, 1.f});
	c.Put(Piece::Winch, -13.f, 5.f, 0.f);
	c.Put(Piece::Skiff, 6.f, -20.5f, 8.f); c.Put(Piece::Skiff, -12.f, -20.5f, -4.f); c.Put(Piece::Skiff, -10.f, 20.f, 184.f); c.Put(Piece::Skiff, -26.f, 3.f, 90.f);
	c.Put(Piece::LimeHouse, 13.f, 16.f, -90.f); c.Tower(15.f, -13.f, 90.f); c.Tower(-23.f, -12.f, 0.f);
	c.Store(-9.f, -7.f, 0.f, c.plain, c.heavy);
	c.Alarm(10.f, 8.f, 7.f, 4.f, 180.f);
	for (const Vec2& p : {Vec2{8.f, -6.f}, Vec2{2.f, 7.5f}, Vec2{-17.f, 9.f}, Vec2{21.f, 9.f}}) { c.Put(Piece::SaltCones, p.x, p.y, 40.f * p.x); }
	c.Crates({{4.f, -14.5f, 0.f}, {-14.f, 14.5f, 90.f}, {-14.f, -15.f, 0.f}, {15.f, -6.f, 30.f}, {-4.f, 10.f, 60.f}});
	for (Placement* p : {&f.w.items[f.w.items.size() - 5], &f.w.items[f.w.items.size() - 4], &f.w.items[f.w.items.size() - 3]}) { p->pos.z += 66.f; }
	c.Put(Piece::CoveredCart, 20.f, -9.f, 20.f); c.Put(Piece::Barrel, 11.f, 11.f); c.Put(Piece::Pots, -5.f, 4.f);
	c.Lights({{23.f, -4.5f}, {23.f, 4.5f}, {0.f, -9.f}, {-9.f, 1.5f}});
	c.Hide({{26.f, -12.f}, {25.f, 13.f}, {13.f, -22.f}, {-2.f, -23.f}, {-21.f, -20.f}, {-29.f, -4.f}, {-24.f, 13.f}, {0.f, 23.f}, {12.f, 23.f}});
	for (const float side : {-3.f, 2.f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 23.f, side, 0.f); }
	c.Pair(c.plain, c.odd, {{17.f, 0.f}, {4.f, 0.f}, {-3.f, 4.f}, {4.f, 0.f}});
	c.Walk(c.plain, {{11.f, -19.f}, {-4.f, -19.5f}, {-20.f, -18.5f}, {-4.f, -19.5f}});
	c.Stand(Foe::Bulwark, -2.f, 17.f, 0.f, Role::Shield);
	c.Lead({{0.f, 2.f}, {8.f, -1.f}, {13.f, 3.f}, {8.f, -1.f}});
	c.o.spare = c.At(-14.f, 17.f, 0.74f); c.Banner(20.f, -5.5f); c.Stall(5.f, 2.5f);
	c.Done("Everything on this stall came by water, once. Nothing has since. The prices are from then.", {-2.f, -5.f}, "They sharpened boathooks. For boats. Look round you.", {9.f, 1.f}, "At high water the sea comes to the first bollard and stops. My father moored there. The rope is still on it.", {{25.f, 0.f}, {14.f, 0.f}});
}
void BeaconTower(FarField& f)
{
	// The beacon stands in the middle and is lit by day. The way to the top goes round it on the outside.
	FarCamp c(f, "beacon-tower"); c.odd = Foe::Slinger;
	const int tower = c.Put(Piece::Lighthouse, -4.f, 0.f, 180.f, 0.f, {0.6f, 0.6f, 0.6f});
	c.Man(c.far, Role::Archer, f.Above(tower, 4.4f, 0.f, 34.2f), 0.f);
	{ const Placement& t = f.w.items[static_cast<size_t>(tower)]; f.w.PutAt(Piece::BrazierLit, t.pos + Vec3(0.f, 0.f, 4080.f * 0.6f), 0.f); }
	c.Line(Piece::Wall, {25.f, -19.f}, {25.f, -5.f}, 8.f); c.Line(Piece::Wall, {25.f, 5.f}, {25.f, 19.f}, 8.f);
	c.Line(Piece::Wall, {21.f, -23.f}, {4.f, -25.f}, 8.f); c.Line(Piece::Wall, {-3.f, -25.f}, {-18.f, -20.f}, 8.f);
	c.Line(Piece::Wall, {21.f, 23.f}, {-10.f, 25.f}, 8.f);
	c.Line(Piece::Fence, {-26.f, -13.f}, {-28.f, -1.f}, 6.f); c.Line(Piece::Fence, {-27.f, 7.f}, {-22.f, 18.f}, 6.f);
	c.Put(Piece::LimeHouse, 14.f, -16.f, 90.f); c.Put(Piece::HouseLow, -18.f, -11.f, 45.f); c.Tower(13.f, 16.f, -90.f);
	c.Store(-17.f, 13.f, -40.f, c.plain, c.heavy);
	c.Alarm(8.f, -8.f, 9.f, -4.f, 0.f);
	c.Crates({{17.f, 6.5f, 10.f}, {5.f, 9.f, -40.f}, {-3.f, -13.f, 0.f}, {-4.f, 13.f, 20.f}, {19.f, -8.5f, 60.f}, {-24.f, 4.f, 80.f}});
	for (const Vec3& p : {Vec3{6.f, 18.f, 200.f}, Vec3{-10.f, 20.f, 190.f}, Vec3{1.f, -20.f, 10.f}}) { c.Put(Piece::SaltMirror, p.x, p.y, p.z); }
	c.Put(Piece::Cart, -12.f, -18.f, 120.f); c.Put(Piece::Sacks, 6.f, 7.5f); c.Put(Piece::Barrel, 10.f, -11.f); c.Put(Piece::CoveredCart, 29.f, 10.f, 15.f);
	c.Lights({{27.f, -6.f}, {27.f, 6.f}, {4.f, -7.f}, {-14.f, 3.f}, {9.f, 11.f}});
	c.Hide({{30.f, -13.f}, {29.f, 16.f}, {0.5f, -28.f}, {-22.f, -22.f}, {-31.f, -7.f}, {-30.f, 11.f}, {-14.f, 27.f}, {8.f, 27.f}, {19.f, 19.f}, {-22.f, -3.f}});
	for (const float side : {-3.f, 3.f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 27.f, side, 0.f); }
	c.Stand(c.plain, 0.5f, -23.f, -90.f); c.Stand(c.plain, -28.5f, 3.f, 180.f);
	c.Pair(c.plain, c.odd, {{19.f, 0.f}, {8.f, 2.f}, {6.f, 13.f}, {8.f, 2.f}}); c.Pair(c.plain, c.odd, {{-6.f, -11.f}, {-12.f, -7.f}, {-12.f, 7.f}, {-12.f, -7.f}});
	c.Stand(Foe::Bulwark, 5.f, -3.f, 0.f, Role::Shield); c.Stand(c.heavy, 4.f, 3.f, 0.f, Role::Shield);
	c.Lead({{12.f, 0.f}, {10.f, 8.f}, {-1.f, 10.f}, {10.f, 8.f}});
	c.o.spare = f.Above(tower, -4.4f, 0.f, 34.16f); c.Banner(24.f, -3.5f); c.Stall(14.f, 2.5f);
	c.Done("Lamp black, charcoal, sea coal. They burned it from sunrise and went to bed at dusk. I asked. They said dusk was the point.", {-9.f, 11.f}, "It is a good fire for steel. A pity about the hours.", {19.f, 3.f}, "If they light it by day, what do they not want to be seen putting out at night?", {{30.f, 0.f}, {20.f, 0.f}});
}
void TidalPalace(FarField& f)
{
	// A palace the sea walks through twice in every five minutes. Arcades run round the court, open below and broad on top.
	FarCamp c(f, "tidal-palace"); c.odd = Foe::Slinger;
	const int hall = c.Put(Piece::TideHall, -13.f, 0.f, 0.f);
	for (const float r : {-24.f, -12.f, 12.f, 24.f}) { c.Put(Piece::TideArcade, 29.f, r, 0.f); }
	for (const float w : {21.f, 9.f}) { c.Put(Piece::TideArcade, w, -31.f, -90.f); c.Put(Piece::TideArcade, w, 31.f, 90.f); }
	for (const float w : {-9.f, -21.f}) { c.Put(Piece::TideArcade, w, 31.f, 90.f); }
	c.Line(Piece::Wall, {-3.f, -31.f}, {-26.f, -28.f}, 8.f);
	c.Tower(20.f, -20.f, 90.f); c.Tower(-27.f, 21.f, 180.f); c.Archer(9.f, 31.f, 5.56f, 0.f);
	c.Man(c.far, Role::Archer, f.Above(hall, 12.2f, 0.f, 6.58f), 0.f);
	c.Strongbox(f.Above(hall, -10.5f, 0.f, 0.14f), 0.f);
	c.Man(c.heavy, Role::Shield, f.Above(hall, -6.f, -3.2f, 0.14f), 0.f); c.Man(c.plain, Role::Watch, f.Above(hall, -6.f, 3.2f, 0.14f), 0.f);
	c.Put(Piece::LimeHouse, 13.f, 21.f, -90.f); c.Put(Piece::HouseTall, 4.f, -20.f, 90.f);
	c.Alarm(12.f, 11.f, 9.f, 6.f, -135.f);
	for (const float s : {-1.f, 1.f}) { c.Put(Piece::Lion, 34.f, 7.5f * s); c.Put(Piece::Column, 17.f, 7.f * s); c.Put(Piece::Column, 5.5f, 11.f * s); }
	c.Put(Piece::SaltMirror, 23.f, 12.f, 200.f); c.Put(Piece::SaltMirror, -24.f, -17.f, 20.f); c.Put(Piece::SaltMirror, 20.f, -11.f, 170.f);
	c.Crates({{12.f, -10.f, 15.f}, {-3.f, 15.f, 40.f}, {-15.f, 20.f, 0.f}, {-15.f, -20.f, 60.f}, {24.f, 17.f, 30.f}, {1.f, -11.5f, 75.f}, {-31.f, 3.f, 10.f}});
	c.Put(Piece::Skiff, 36.f, 20.f, 40.f); c.Put(Piece::Skiff, -34.f, -12.f, 100.f); c.Put(Piece::Pots, 9.f, -11.f); c.Put(Piece::Barrel, -2.f, 17.5f);
	c.Lights({{35.f, -5.f}, {35.f, 5.f}, {4.f, 4.5f}, {4.f, -4.5f}, {-24.f, 13.f}, {8.f, 26.f}});
	c.Hide({{37.f, -15.f}, {38.f, 14.f}, {24.f, -36.f}, {3.f, -35.f}, {-20.f, -34.f}, {-37.f, -3.f}, {-34.f, 16.f}, {-15.f, 35.f}, {3.f, 35.f}, {26.f, 34.f}, {-31.f, -22.f}, {0.f, 26.f}});
	for (const float side : {-3.f, 3.f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 35.f, side, 0.f); c.Stand(c.plain, 22.f, side * 1.3f, 0.f); }
	c.Stand(c.plain, 1.f, -29.f, -90.f); c.Stand(c.plain, -32.f, 7.f, 180.f);
	c.Pair(c.plain, c.odd, {{16.f, 0.f}, {6.f, 0.f}, {7.f, -15.f}, {6.f, 0.f}}); c.Pair(c.plain, c.plain, {{0.f, 14.f}, {-10.f, 15.f}, {-20.f, 14.f}, {-10.f, 15.f}}); c.Pair(c.odd, c.plain, {{-4.f, -13.f}, {-14.f, -14.f}, {-20.f, -14.f}, {-14.f, -14.f}});
	c.Stand(Foe::Bulwark, 3.f, 2.f, 0.f, Role::Shield); c.Stand(c.heavy, 3.f, -2.f, 0.f, Role::Shield);
	c.Lead({{-2.5f, 0.5f}, {-12.f, 1.f}, {-12.f, -6.f}, {-4.f, -6.f}});
	c.o.spare = f.Above(hall, -12.5f, 8.7f, 6.6f); c.Banner(32.f, -8.f); c.Stall(11.f, 0.f);
	c.Done("Silver, by weight. It is cheaper wet. Do not ask me to look at it at noon.", {2.5f, 7.f}, "Twice a day my fire went out, and twice a day they shouted for it. The sea has better manners.", {16.f, -3.f}, "I scrubbed that floor for a year. At high water there is a second palace in it, upside down, and in that one somebody scrubs too.", {{38.f, 0.f}, {27.f, 0.f}, {17.f, 0.f}});
}
} // namespace

void FarMirror(World& w)
{
	FarField f(w, Region::MirrorCoast, 9002u, "mirror");
	f.Travel("shrine-mirror", "Lamp Shrine", "mirror-shrine");
	f.Keep(1604.f, 4720.f, 9.f);                                      // on the heights, seen from the whole coast: room for a tower
	f.Bell("bell-mirror", "Cliff Bell", "mirror-bell");
	Lights(f);
	Cliffs(f);
	Mirrors(f);
	Company(f);
	TernRock(f); SilverDocks(f); BeaconTower(f); TidalPalace(f);
	Saltglass(f);
	Hamlets(f);
	Pans(f);
	Country(f);
	f.Folk({"Lens grinder", "Lime burner", "Shell gatherer"}, {{1289.f, 4795.f, 1254.f, 4795.f}, {1310.f, 4780.f, 1345.f, 4786.f}, {1247.f, 4833.f, 1267.f, 4851.f}, {1240.f, 4906.f, 1248.f, 4921.f},
		{1323.f, 4860.f, 1352.f, 4851.f}, {1355.f, 4897.f, 1361.f, 4877.f}, {1302.f, 4828.f, 1294.f, 4853.f}, {1342.f, 4945.f, 1363.f, 4923.f}});
}
} // namespace ab
