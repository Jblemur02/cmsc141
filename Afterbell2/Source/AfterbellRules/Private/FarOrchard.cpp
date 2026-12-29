#include "FarField.h"

// The Orchard of Names. A city was left standing, and somebody planted a tree in it for everyone who had lived there.
namespace ab
{
namespace
{
using House = FarField::House;

/** The old city keeps its own compass: `u` runs up the long avenue, `v` along the wide one that crosses it. */
constexpr float kCityX = 1290.f, kCityY = 3560.f, kCityYaw = 14.f;
Vec2 City(float u, float v) { constexpr float c = 0.9703f, s = 0.2419f; return {kCityX + u * c - v * s, kCityY + u * s + v * c}; }
Vec3 InCity(float u, float v, float lift = 0.f) { const Vec2 p = City(u, v); return OnLand(p.x, p.y, lift); }

House AnyHouse(Rng& r, float lived)
{
	const float k = r.F();
	if (r.P(0.16f)) { return {Piece::Count, 5.f, 4.f, 1.f}; }                 // nothing is left of this one
	if (!r.P(lived)) { return {Piece::TreeHouse, 5.4f, 4.9f, 1.f}; }
	return k < 0.44f ? House{Piece::HouseLow, 6.2f, 5.4f, 1.f} : k < 0.86f ? House{Piece::HouseTall, 6.4f, 5.7f, 1.f} : House{Piece::HouseTower, 5.6f, 5.6f, 1.f};
}

void Bridges(FarField& f)
{
	// The way of roots: up from the avenue, over the streets, and into the great tree. The tops all lie at one height, whatever the ground does.
	const Vec2 post[5] = {City(-3.f, -38.f), City(20.f, -22.f), City(24.f, 10.5f), City(52.f, 14.f), City(80.f, 17.5f)};
	const float top = 6970.f;
	const auto Lift = [&](const Vec2& p, float over) { return (top - over) / kM - FarHeight(p.x, p.y); };
	const auto Yaw = [](const Vec2& a, const Vec2& b) { return std::atan2(b.y - a.y, b.x - a.x) / kDeg; };
	const Vec2 foot = City(-3.f, -41.6f);
	f.w.Put(Piece::RootRamp, foot.x, foot.y, kCityYaw + 90.f, Lift(foot, 800.f));
	for (const Vec2& p : post) { f.w.Put(Piece::RootColumn, p.x, p.y, 40.f * p.x, Lift(p, 800.f)); f.Keep(p.x, p.y, 7.5f); }
	const auto Span = [&](const Vec2& a, const Vec2& b, float from, float to)
	{
		const float d = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y)), mid = (from + d - to) * 0.5f, k = (d - from - to) / 24.f;
		const Vec2 c{a.x + (b.x - a.x) * mid / d, a.y + (b.y - a.y) * mid / d};
		f.w.PutAt(Piece::RootBridge, {c.x * kM, c.y * kM, top - 2.f}, Yaw(a, b), {k, 1.f, 1.f});
		for (float t = 0.f; t < d; t += 5.f) { f.Keep(a.x + (b.x - a.x) * t / d, a.y + (b.y - a.y) * t / d, 3.6f); }
	};
	Span(post[0], post[1], 1.9f, 1.9f); Span(post[1], post[2], 1.9f, 1.9f); Span(post[2], post[3], 1.9f, 1.9f);
	// The fourth has broken in the middle, a leap wide.
	const float gap = 28.2f;
	Span(post[3], post[4], 1.9f, gap * 0.5f + 2.3f); Span(post[4], post[3], 1.9f, gap * 0.5f + 2.3f);

	const Vec2 tree = City(87.f, 46.f);
	Span(post[4], tree, 1.9f, 6.4f);
	const float in = Yaw(tree, post[4]);
	// The second shelf grows a little to the left of where the last bridge meets the bark.
	const int great = f.w.Put(Piece::GreatTree, tree.x, tree.y, Wrap180(in - 128.f - 34.f));
	f.Keep(tree.x, tree.y, 17.f);
	const Vec3 fork = f.Above(great, 0.f, 0.f, 29.25f);
	f.Look("look-orchard-crown", "Crown of the Great Tree", f.Above(great, -2.4f, 0.f, 29.27f), false);
	// The bough that grows level: seven eighths of the way out along it.
	const float a = 124.86f, t = 0.70f; const Vec3 d = Norm(YawDir(a) + Vec3(0.f, 0.f, 0.16f)), root = YawDir(a) * 330.f + Vec3(0.f, 0.f, 2860.f);
	const Vec3 on = root + d * (2300.f * t) + YawRight(a) * (std::sin(t * 3.1f + 2.f) * 150.f) + Vec3(0.f, 0.f, 60.f * std::sin(t * 2.2f) + Lerp(118.f, 26.f, std::pow(t, 0.8f)) - 6.f);
	f.Hidden(f.Above(great, on.x / kM, on.y / kM, on.z / kM), "At the end of the level bough, high in the great tree");
	f.Discovery("note-tablets", "Tablets without names", f.Above(great, -1.0f, 2.6f, 0.06f), "Every tablet that could not be read was hung in here. Somebody has begun again at the first one, with a finer brush.");

	std::vector<Vec3> way;
	way.push_back(InCity(-3.f, -57.f));
	for (const Vec2& p : post) { way.push_back({p.x * kM, p.y * kM, top}); }
	way.push_back(fork);
	f.w.routes.push_back({"trial-roots", "Cross the root bridges", way});
	const Vec2 stone = City(4.5f, -60.f);
	f.Trial("trial-roots", "The way of roots", stone.x, stone.y, "race");
	f.Discovery("note-broken-root", "A cut root", {post[3].x * kM, post[3].y * kM, top}, "The fourth bridge did not break. It was sawn, from this side, by somebody who then had to climb down.");
}

void OldCity(FarField& f)
{
	// Streets as lines in the city's own compass. The last number is how much of the street is lived in.
	struct Street { float u0, v0, u1, v1, lived; };
	constexpr Street kStreets[] = {
		{2.f, -172.f, 2.f, -10.f, 0.42f}, {2.f, 56.f, 2.f, 172.f, 0.50f},
		{60.f, -152.f, 60.f, -56.f, 0.12f}, {60.f, 100.f, 60.f, 172.f, 0.30f},
		{-60.f, -154.f, -60.f, 18.f, 0.45f}, {-60.f, 100.f, -60.f, 172.f, 0.22f},
		{-118.f, -140.f, -118.f, -4.f, 0.24f}, {-118.f, 4.f, -118.f, 90.f, 0.30f},
		{-175.f, -40.f, -175.f, 146.f, 0.05f}, {116.f, 6.f, 116.f, 60.f, 0.20f}, {112.f, 100.f, 112.f, 158.f, 0.10f}, {176.f, 6.f, 176.f, 168.f, 0.05f},
		{-170.f, 1.f, -124.f, 1.f, 0.10f}, {-112.f, 1.f, -66.f, 1.f, 0.35f}, {-54.f, 1.f, -10.f, 1.f, 0.55f}, {122.f, 1.f, 172.f, 1.f, 0.08f}, {180.f, 1.f, 212.f, 1.f, 0.f},
		{-54.f, 46.f, -10.f, 46.f, 0.60f}, {124.f, 46.f, 170.f, 46.f, 0.10f}, {-172.f, 78.f, -122.f, 78.f, 0.05f},
		{-172.f, 136.f, -122.f, 136.f, 0.05f}, {-112.f, 134.f, -66.f, 134.f, 0.20f}, {-54.f, 142.f, -8.f, 142.f, 0.30f}, {8.f, 142.f, 54.f, 142.f, 0.40f}, {66.f, 138.f, 108.f, 138.f, 0.16f}, {120.f, 142.f, 172.f, 142.f, 0.05f},
		{66.f, 90.f, 110.f, 90.f, 0.24f}, {8.f, 90.f, 54.f, 90.f, 0.50f}, {120.f, 92.f, 172.f, 92.f, 0.05f},
		{-172.f, -45.f, -124.f, -45.f, 0.05f}, {-112.f, -45.f, -66.f, -45.f, 0.35f}, {-54.f, -45.f, -10.f, -45.f, 0.50f},
		{-165.f, -91.f, -122.f, -91.f, 0.05f}, {-112.f, -91.f, -66.f, -91.f, 0.24f}, {-54.f, -91.f, -10.f, -91.f, 0.30f},
		{-156.f, -139.f, -124.f, -139.f, 0.f}, {-112.f, -139.f, -66.f, -139.f, 0.10f}, {-54.f, -139.f, -10.f, -139.f, 0.14f}};
	// Weavers' Row, where the sap is pressed. Three sheds, their carts, and what has been set out to cool.
	const float press[3][3] = {{-88.f, -24.f, -76.f}, {-88.f, 24.f, 90.f}, {-32.f, 24.f, 180.f}};
	for (const auto& q : press) { const Vec2 p = City(q[0], q[1]); if (f.Fits(p.x, p.y, kCityYaw + q[2], 5.4f, 4.4f)) { f.Raise(Piece::SapPress, p.x, p.y, kCityYaw + q[2], 5.4f, 4.4f); } }
	for (int i = 0; i < 9; ++i) { const Vec2 p = City(-88.f + 9.f * static_cast<float>(i % 3 - 1), (i < 5 ? -24.f : 24.f) + 8.f * static_cast<float>(i % 2 ? 1 : -1)); if (f.Wild(p.x, p.y, 0.8f)) { f.Put(i % 3 == 0 ? Piece::Cart : i % 3 == 1 ? Piece::Pots : Piece::Barrel, p.x, p.y, 47.f * static_cast<float>(i)); } }

	int n = 0;
	for (const Street& s : kStreets)
	{
		const Vec2 a = City(s.u0, s.v0), b = City(s.u1, s.v1);
		const size_t before = f.built.size();
		for (const float side : {1.f, -1.f}) { f.Row(a, b, side, 1.5f, 1.4f, [&](Rng& r) { return AnyHouse(r, s.lived * 1.5f); }); }
		// An empty lot gets a tree with a name on it. Where people live there is a lamp by the door.
		for (size_t i = before; i < f.built.size(); ++i)
		{
			const FarField::Plan p = f.built[i]; const Vec3 out = YawDir(p.yaw) * (p.hx + 1.4f), aside = YawRight(p.yaw) * (p.hy * 0.8f);
			if (s.lived > 0.2f && ++n % 3 == 0 && !f.Laid(p.x + out.x + aside.x, p.y + out.y + aside.y)) { f.Put(n % 2 ? Piece::Barrel : Piece::Pots, p.x + out.x + aside.x, p.y + out.y + aside.y, 30.f * static_cast<float>(n)); }
		}
	}
	// Lamps still burn along the two avenues, on the side people walk.
	for (int i = 0; i < 24; ++i) { const float v = -168.f + 14.f * static_cast<float>(i), side = i % 2 ? 1.f : -1.f; if (std::fabs(v) < 9.f || (v > -64.f && v < -34.f) || v > 158.f) { continue; } const Vec2 p = City(2.f + side * 6.4f, v); if (f.Wild(p.x, p.y, -0.4f) || f.Laid(p.x, p.y)) { f.Put(Piece::LanternPost, p.x, p.y, kCityYaw + (side > 0.f ? 180.f : 0.f)); } }
	for (const float u : {-150.f, -132.f, -100.f, -84.f, -44.f, -26.f, 128.f, 146.f, 164.f, 192.f}) { const float side = static_cast<int>(u) % 4 ? 1.f : -1.f; const Vec2 p = City(u, 1.f + side * 5.f); f.Put(Piece::LanternPost, p.x, p.y, kCityYaw + (side > 0.f ? -90.f : 90.f)); }

	// The market at the crossing: what is grown here, and what is written here.
	const float stall[7][3] = {{15.5f, 16.5f, 180.f}, {15.5f, 22.5f, 180.f}, {15.5f, 10.5f, 180.f}, {-7.5f, 14.f, 0.f}, {-7.5f, 20.f, 0.f}, {-7.5f, 28.f, 0.f}, {-7.5f, 34.f, 0.f}};
	for (int i = 0; i < 7; ++i) { const Vec2 p = City(stall[i][0], stall[i][1]); f.Put(i % 3 ? Piece::Stall : Piece::StallBlue, p.x, p.y, kCityYaw + stall[i][2]); f.Keep(p.x, p.y, 2.4f); }
	for (const Vec3& q : {Vec3{46.f, 32.f, 90.f}, Vec3{46.f, 24.f, 90.f}, Vec3{28.f, 41.f, 0.f}}) { const Vec2 p = City(q.x, q.y); f.Put(Piece::NameWall, p.x, p.y, kCityYaw + q.z + 90.f); f.Keep(p.x, p.y, 3.5f); }
	{ const Vec2 a = City(6.f, 40.f), b = City(-5.f, 9.f), c = City(10.f, -8.f); f.Put(Piece::Cart, a.x, a.y, 40.f); f.Put(Piece::CoveredCart, b.x, b.y, 110.f); f.Put(Piece::Cart, c.x, c.y, 200.f); f.Keep(a.x, a.y, 2.f); f.Keep(b.x, b.y, 2.4f); f.Keep(c.x, c.y, 2.f); }
	{ const Vec2 p = City(29.f, 24.f); f.Discovery("note-register", "The village register", OnLand(p.x, p.y), "Four hundred lines, and the last forty are empty. In the margin of each stands the same word: planted."); }

	// The court of the Wax Notary: writs on boards all round, and nothing in the middle.
	const FarPlot& court = FarField::PlotAt("wax-notary");
	for (int i = 0; i < 12; ++i)
	{
		const float a = 30.f * static_cast<float>(i) + 15.f; if (std::fabs(Wrap180(a - court.yaw)) < 34.f) { continue; }
		const Vec3 p = court.pos + YawDir(a) * (court.radius + 190.f);
		f.w.PutAt(i % 3 == 1 ? Piece::Column : Piece::NameWall, OnLand(p.x / kM, p.y / kM), Wrap180(a + 180.f), i % 3 == 1 ? Vec3(1.f, 1.f, 0.8f) : Vec3(1.f, 1.f, 1.f));
	}
	for (const float s : {-1.f, 1.f}) { const Vec3 p = court.pos + YawDir(court.yaw + s * 24.f) * (court.radius + 260.f); f.w.PutAt(Piece::Lion, OnLand(p.x / kM, p.y / kM), court.yaw); const Vec3 q = court.pos + YawDir(court.yaw + s * 60.f) * (court.radius - 130.f); f.w.PutAt(Piece::Torch, OnLand(q.x / kM, q.y / kM)); const Vec3 t = court.pos + YawDir(court.yaw + s * 130.f) * (court.radius - 130.f); f.w.PutAt(Piece::Torch, OnLand(t.x / kM, t.y / kM)); }

	// Trees of the city: one for a name, planted wherever the ground would take it, thicker away from the crossing.
	for (float u = -196.f; u < 214.f; u += 9.f)
	{
		for (float v = -176.f; v < 178.f; v += 9.f)
		{
			const float a = f.rng.R(0.f, 9.f), b = f.rng.R(0.f, 9.f), luck = f.rng.F(), size = f.rng.R(0.8f, 1.25f), turn = f.rng.R(0.f, 360.f); const Vec2 p = City(u + a, v + b);
			const float far = Clamp01((std::fabs(u) + std::fabs(v)) / 240.f);
			if (luck > 0.16f + 0.34f * far || !f.Wild(p.x, p.y, 2.6f)) { continue; }
			f.Put(luck < 0.11f ? Piece::FruitTree : Piece::NameTree, p.x, p.y, turn, 0.f, size);
		}
	}
}

/** A ring of trees round the Grafting Terrace, and behind it the one she takes her cuttings from. */
void Terrace(FarField& f)
{
	const FarPlot& p = FarField::PlotAt("graftmother");
	const float back = Wrap180(p.yaw + 180.f);
	{ const Vec3 q = p.pos + YawDir(back) * (p.radius + 900.f); f.w.PutAt(Piece::GreatTree, OnLand(q.x / kM, q.y / kM, -0.4f), p.yaw, {0.5f, 0.5f, 0.46f}); f.Keep(q.x / kM, q.y / kM, 10.f); }
	for (int i = 0; i < 20; ++i)
	{
		const float a = 18.f * static_cast<float>(i), off = std::fabs(Wrap180(a - p.yaw)); if (off < 24.f || off > 150.f) { continue; }
		const Vec3 q = p.pos + YawDir(a) * (p.radius + 330.f);
		f.w.PutAt(i % 2 ? Piece::NameTree : Piece::FruitTree, OnLand(q.x / kM, q.y / kM), 77.f * static_cast<float>(i), {1.2f, 1.2f, 1.2f});
	}
	// Roots break out of the terrace on both sides and dive again. They lie outside the ring where she fights.
	for (const float s : {-1.f, 1.f}) { for (const float a : {52.f, 104.f}) { const Vec3 q = p.pos + YawDir(p.yaw + s * a) * (p.radius + 260.f); f.w.PutAt(Piece::RootBridge, OnLand(q.x / kM, q.y / kM, 0.2f), Wrap180(p.yaw + s * a + 90.f), {0.55f, 1.f, 1.9f}); } }
	for (const float s : {-1.f, 1.f}) { const Vec3 q = p.pos + YawDir(p.yaw + s * 17.f) * (p.radius + 150.f); f.w.PutAt(Piece::NameWall, OnLand(q.x / kM, q.y / kM), Wrap180(p.yaw + s * 60.f)); const Vec3 t = p.pos + YawDir(p.yaw + s * 80.f) * (p.radius - 120.f); f.w.PutAt(Piece::Torch, OnLand(t.x / kM, t.y / kM)); }
	f.Discovery("note-grafts", "A graft with two names", p.gate + Vec3(0.f, 0.f, -10.f), "Two branches on one stem, tied with grey hair. The tablet has been turned over and used again.");
}

void Country(FarField& f)
{
	// The hamlet at the Lychgate, where the road up from the desert comes in.
	const auto Farm = [](Rng& r) { return r.P(0.6f) ? House{Piece::HouseLow, 6.2f, 5.4f, 1.f} : House{Piece::TreeHouse, 5.4f, 4.9f, 1.f}; };
	f.Row({1062.f, 2902.f}, {1118.f, 2969.f}, 1.f, 4.5f, 5.f, Farm); f.Row({1062.f, 2902.f}, {1118.f, 2969.f}, -1.f, 4.5f, 5.f, Farm);
	f.Row({1060.f, 2904.f}, {1057.f, 2959.f}, 1.f, 4.5f, 6.f, Farm); f.Row({1074.f, 3010.f}, {1070.f, 3058.f}, -1.f, 4.5f, 8.f, Farm);
	const FarPlot& bell = FarField::PlotAt("orchard-bell");
	{ const Vec3 g = Mix(bell.pos, bell.gate, 0.86f); f.w.PutAt(Piece::Torii, OnLand(g.x / kM, g.y / kM), bell.yaw); }
	for (const float s : {-1.f, 1.f}) { const Vec3 g = Mix(bell.pos, bell.gate, 0.8f) + YawRight(bell.yaw) * (s * 560.f); f.w.PutAt(Piece::NameWall, OnLand(g.x / kM, g.y / kM), Wrap180(bell.yaw)); }
	for (int i = 0; i < 9; ++i) { const float a = 40.f * static_cast<float>(i); if (std::fabs(Wrap180(a - bell.yaw)) < 45.f) { continue; } const Vec3 q = bell.pos + YawDir(a) * (bell.radius + 320.f); f.w.PutAt(Piece::NameTree, OnLand(q.x / kM, q.y / kM), 50.f * a); }
	f.Put(Piece::Cart, 1066.f, 2914.f, 60.f); f.Put(Piece::Stall, 1082.f, 2918.f, 50.f); f.Put(Piece::Barrel, 1080.f, 2914.f);

	// Pickers' yards along the terrace road: a press, two sheds and rows of trees that somebody still prunes.
	struct Yard { float x, y, yaw; int across, along; };
	constexpr Yard kYards[] = {{1236.f, 3052.f, 38.f, 5, 7}, {1372.f, 3250.f, 80.f, 5, 6}, {1420.f, 2742.f, 5.f, 4, 8}, {1764.f, 3020.f, 20.f, 4, 6}, {1770.f, 3260.f, 8.f, 4, 7}, {1100.f, 3330.f, 78.f, 4, 7}, {1392.f, 3900.f, 40.f, 4, 6}, {1130.f, 3720.f, 60.f, 4, 5}};
	int yard = 0;
	for (const Yard& y : kYards)
	{
		const Vec3 u = YawDir(y.yaw), v = YawRight(y.yaw);
		const Vec2 shed{y.x - u.x * 4.f * static_cast<float>(y.along) - u.x * 8.f, y.y - u.y * 4.f * static_cast<float>(y.along) - u.y * 8.f};
		const float face = f.ToRoad(shed.x, shed.y);
		if (f.Fits(shed.x, shed.y, face, 5.4f, 4.4f) && FarField::Rough(shed.x, shed.y, face, 5.4f, 4.4f) < 1.6f) { f.Raise(yard % 2 ? Piece::HouseLow : Piece::SapPress, shed.x, shed.y, face, 5.4f, 4.4f); f.Herbs(shed.x + YawDir(face).x * 8.5f, shed.y + YawDir(face).y * 8.5f); }
		for (int i = 0; i < y.along; ++i) { for (int k = 0; k < y.across; ++k) { const float a = 8.f * (static_cast<float>(i) - 0.5f * static_cast<float>(y.along - 1)), b = 8.f * (static_cast<float>(k) - 0.5f * static_cast<float>(y.across - 1)); const float x = y.x + u.x * a + v.x * b, z = y.y + u.y * a + v.y * b; if (f.Wild(x, z, 2.f)) { f.Put(Piece::FruitTree, x, z, f.rng.R(0.f, 360.f), 0.f, f.rng.R(0.85f, 1.15f)); } } }
		++yard;
	}
	// Two boats lie in the grass at the seaward end, with saplings in them.
	for (const Vec3& q : {Vec3{1742.f, 2700.f, 30.f}, Vec3{1735.f, 2712.f, 115.f}}) { if (f.Wild(q.x, q.y, 2.f)) { f.Put(Piece::Skiff, q.x, q.y, q.z); f.Put(Piece::NameTree, q.x, q.y, q.z, 0.f, 0.55f); f.Keep(q.x, q.y, 3.f); } }

	// Wild growth: blossom on the slopes, cedars at the edge, maples in the coombs.
	f.Grow(960.f, 1840.f, 2560.f, 4040.f, 12.5f, 0.42f, 4101u, [&](float x, float y, float luck)
	{
		if (!f.Wild(x, y, 3.2f)) { return false; }
		const float h = FarHeight(x, y), slope = std::max(std::fabs(FarHeight(x + 1.5f, y) - h), std::fabs(FarHeight(x, y + 1.5f) - h));
		if (h < 6.f || slope > 1.3f) { return false; }
		const bool edge = x > 1760.f || x < 1010.f || y < 2660.f;
		const Piece p = edge && luck < 0.4f ? (luck < 0.2f ? Piece::Cedar : Piece::CedarSmall) : luck < 0.07f ? Piece::Maple : luck < 0.26f ? Piece::FruitTree : luck < 0.285f ? Piece::DeadTree : Piece::NameTree;
		f.Put(p, x, y, 1440.f * luck, 0.f, 0.8f + 0.55f * f.rng.F());
		return true;
	});
	f.Grow(960.f, 1840.f, 2560.f, 4040.f, 34.f, 0.36f, 4102u, [&](float x, float y, float luck)
	{
		if (!f.Wild(x, y, 3.f) || FarHeight(x, y) < 1.f) { return false; }
		f.Put(luck < 0.3f ? Piece::Boulder : Piece::Rock, x, y, 1440.f * luck, 0.f, 0.7f + 0.7f * f.rng.F());
		return true;
	});
}

void Secrets(FarField& f)
{
	{ const FarPlot& a = FarField::PlotAt("orchard-look1"); f.Look("look-orchard-sea", "Seaward Terrace", a.pos); const FarPlot& b = FarField::PlotAt("orchard-look2"); f.Look("look-orchard-roof", "Roof Garden", b.pos); }
	// A school with a flat roof, a root that goes nowhere, a house with a tree for a roof.
	{ const Vec2 p = City(-146.f, 24.f); const float yaw = kCityYaw - 90.f; f.Rough(p.x, p.y, yaw, 8.f, 5.8f); f.Raise(Piece::FlatRoofHall, p.x, p.y, yaw, 8.4f, 6.2f); f.Hidden(f.Above(static_cast<int>(f.w.items.size()) - 1, 5.6f, 3.2f, 4.5f), "On the flat roof of the school, at the south end of the old city"); }
	{ const float x = 1486.f, y = 3372.f; f.Put(Piece::RootColumn, x, y, 20.f); f.Keep(x, y, 5.f); f.Hidden(OnLand(x, y, 8.0f), "On a root that climbs out of the slope and goes nowhere, west of the chapel"); }
	{ const Vec2 p = City(146.f, 117.f); f.Raise(Piece::TreeHouse, p.x, p.y, kCityYaw, 5.4f, 4.9f); f.Hidden(f.Above(static_cast<int>(f.w.items.size()) - 1, 1.6f, -2.2f, 0.32f), "In a house with a tree for a roof, on a street with nobody left in it"); }
	{ const Vec2 p = City(-84.f, 44.f); f.Hidden(OnLand(p.x, p.y), "Behind the sap press on Weavers' Row"); }
	// Five trees in a ring. Four have their tablets, and the fifth waits.
	{ const float x = 1222.f, y = 3190.f; for (int i = 0; i < 5; ++i) { const Vec3 d = YawDir(72.f * static_cast<float>(i)) * 6.4f; f.Put(Piece::NameTree, x + d.x, y + d.y, 72.f * static_cast<float>(i) + 180.f, 0.f, 1.1f); } f.Keep(x, y, 9.f); f.Hidden(OnLand(x, y), "In a ring of five trees on the hill above the western road"); }
	{ const float x = 1512.f, y = 3148.f; f.Hidden(OnLand(x, y), "On the crown of Roll-Call Hill, where the terraces end"); }
	{ const float x = 1740.f, y = 3118.f; f.Hidden(OnLand(x, y), "Beyond the high terrace road, on the way down to the sea"); }
	{ const float x = 1052.f, y = 3862.f; f.Hidden(OnLand(x, y), "In the wood under the far road, south-east of the city"); }
	{ const float x = 1737.f, y = 2706.f; f.Keep(x, y, 2.f); f.Hidden(OnLand(x, y), "Between two boats that lie in the grass above the sea, with trees where their masts were"); }
	f.Discovery("note-nineteen", "Nineteen beds", OnLand(1528.f, 3800.f), "A bill for nineteen beds, paid in full. Delivery to Briar Manor. Nobody signed for them.");
	f.Discovery("note-lychgate", "Words over a gate", FarField::PlotAt("orchard-bell").gate, "LEAVE YOUR NAME AND TAKE A TREE. Under it, smaller and later: in that order.");
	{ const Vec2 p = City(-6.f, 52.f); f.Trial("trial-orchard", "Trial of the Orchard", p.x, p.y, "waves"); }
}

void Company(FarField& f)
{
	f.Fight("orchard-pickers", "Pickers who do not stop", OnLand(1300.f, 2694.f), {Foe::Husk, Foe::Husk, Foe::Watchman}, 14.f);
	f.Fight("orchard-windfall", "Hounds under the windfall", OnLand(1690.f, 3236.f), {Foe::Hound, Foe::Hound, Foe::Hound}, 14.f);
	f.Fight("orchard-cart", "A cart stopped on the avenue", OnLand(1262.f, 3118.f), {Foe::Watchman, Foe::Slinger, Foe::Halberdier}, 14.f, true);
	f.Fight("orchard-bailiffs", "Bailiffs on the Lychgate road", OnLand(1036.f, 3396.f), {Foe::Halberdier, Foe::Watchman, Foe::Watchman}, 14.f, false, {OnLand(1038.f, 3370.f), OnLand(1030.f, 3428.f)});
	f.Fight("orchard-north-streets", "Whoever was left in the north streets", InCity(146.f, 24.f), {Foe::Husk, Foe::Husk, Foe::Chanter}, 13.f);
	f.Fight("orchard-wax-men", "Wax men at the south gate", InCity(-176.f, 30.f), {Foe::Copy, Foe::Husk, Foe::Copy}, 13.f);
	f.Fight("orchard-far-road", "Pruners on the far road", OnLand(1146.f, 3856.f), {Foe::Watchman, Foe::Bulwark, Foe::Chanter}, 14.f, false, {OnLand(1131.f, 3833.f), OnLand(1182.f, 3892.f)});
}
// --- The four garrisons -----------------------------------------------------------------------------------------------
/** A hedge of roots, taller than a man and as good as a ladder to somebody with gloves. */
void Hedge(FarCamp& c, const Vec2& a, const Vec2& b)
{
	const float len = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y)), turn = std::atan2(b.y - a.y, b.x - a.x) / kDeg;
	const int n = std::max(1, static_cast<int>(std::lround(len / 20.f)));
	const Vec3 size(len / static_cast<float>(n) / 23.f, 1.f, 1.f);
	for (int i = 0; i < n; ++i) { const float k = (static_cast<float>(i) + 0.5f) / static_cast<float>(n); for (int j = 0; j < 3; ++j) { c.Put(Piece::RootBridge, Lerp(a.x, b.x, k), Lerp(a.y, b.y, k), turn + (j == 1 ? 180.f : 0.f), 0.05f + 0.78f * static_cast<float>(j), size); } }
}

void PlumBlind(FarField& f)
{
	// A root bent up over the orchard, and a man on it who counts. The ramp behind him was easier than a ladder.
	FarCamp c(f, "plum-blind");
	c.Put(Piece::RootColumn, 2.f, -12.f); c.Put(Piece::RootRamp, -0.9f, -12.f);
	c.Archer(2.f, -12.f, 8.02f, 0.f);
	c.Store(-7.f, 14.f, -90.f, c.plain, c.heavy);
	c.Alarm(-15.f, -3.f, -9.f, -1.f);
	for (const Vec2& p : {Vec2{12.f, 8.f}, Vec2{12.f, 15.f}, Vec2{5.f, 16.f}, Vec2{11.f, -7.f}, Vec2{18.f, -11.f}, Vec2{-6.f, -6.f}, Vec2{-13.f, -8.f}, Vec2{-19.f, 6.f}, Vec2{-18.f, 13.f}}) { c.Put(Piece::FruitTree, p.x, p.y, 31.f * p.x); }
	c.Crates({{9.f, 4.5f, 15.f}, {-1.f, -4.5f, -30.f}, {-12.f, 5.f, 50.f}}); c.Put(Piece::Pots, 7.5f, 6.f); c.Put(Piece::Sacks, 0.5f, -5.5f); c.Put(Piece::Cart, 13.f, -13.5f, 70.f);
	c.Line(Piece::Fence, {18.f, 6.f}, {18.f, 14.f}, 6.f); c.Line(Piece::Fence, {-20.f, -10.f}, {-20.f, 2.f}, 6.f); c.Line(Piece::Fence, {-3.f, 21.f}, {8.f, 21.f}, 6.f);
	c.Lights({{17.f, 4.f}, {-3.f, 5.f}, {-12.f, -5.5f}});
	c.Hide({{21.f, -8.f}, {20.f, 17.f}, {12.f, 18.5f}, {-21.f, -13.f}, {-22.f, 9.f}, {-15.5f, 17.f}, {8.f, -10.f}, {-8.f, -9.f}});
	c.Stand(c.plain, 17.f, -2.5f, 0.f); c.Stand(c.heavy, 17.f, 1.5f, 0.f);
	c.Walk(c.odd, {{12.f, 0.f}, {1.f, 0.f}, {-6.f, 2.f}, {-15.f, 3.f}, {-6.f, 2.f}, {1.f, 0.f}});
	c.Lead({{-3.f, -1.f}, {5.f, -3.5f}, {5.f, 4.f}, {-3.f, 4.f}});
	c.o.spare = c.At(2.f, -8.6f, 0.05f); c.Banner(14.f, 4.5f); c.Stall(4.f, 1.f);
	c.Done("Plums, plum wine, plum stones. The stones are for people who come back and want to count something.", {-7.f, 8.5f}, "Hooks, shears, long knives. They pruned with the wrong ones. Bring me silver and I will show you.", {7.f, 1.f}, "He called my name from up there every evening. I live under the hill. I heard it every time.", {{21.f, 0.f}, {10.f, 0.f}});
}
void SapHouse(FarField& f)
{
	// Two open sheds with their fires lit, and a root over the back fence. Between the vats there is always somebody stirring.
	FarCamp c(f, "sap-house");
	c.Put(Piece::SapPress, 3.f, -17.f, 90.f); c.Put(Piece::SapPress, 0.f, 18.f, -90.f);
	c.Put(Piece::RootColumn, -13.f, -8.f); c.Put(Piece::RootRamp, -13.f, -10.9f, 90.f); c.Archer(-13.f, -8.f, 8.02f, 0.f);
	c.Tower(15.f, 15.f, -90.f);
	c.Store(-17.f, 7.f, 0.f, c.plain, c.heavy);
	c.Alarm(8.f, -8.5f, 4.f, -8.f, 90.f);
	c.Crates({{12.f, 6.5f, 10.f}, {-5.f, -5.f, -20.f}, {2.f, 11.2f, 35.f}, {17.f, -9.f, 0.f}, {-20.f, -4.f, 80.f}, {9.f, 21.f, 20.f}});
	for (const Vec2& p : {Vec2{10.f, 11.f}, Vec2{-8.f, 13.f}, Vec2{-6.f, -14.f}, Vec2{12.f, -15.f}, Vec2{-9.f, -21.f}}) { c.Put(p.x > 0.f ? Piece::Pots : Piece::Barrel, p.x, p.y, 40.f * p.y); }
	c.Put(Piece::CoveredCart, 17.f, 7.f, 25.f); c.Put(Piece::Cart, -3.f, 25.f, 100.f); c.Put(Piece::NameTree, -22.f, -14.f); c.Put(Piece::NameTree, 21.f, -14.f); c.Put(Piece::FruitTree, -10.f, 23.f); c.Put(Piece::FruitTree, 9.f, -23.f);
	c.Line(Piece::Fence, {-24.f, -9.f}, {-24.f, 13.f}, 6.f); c.Line(Piece::Fence, {6.f, 25.f}, {18.f, 21.f}, 6.f); c.Line(Piece::Fence, {-4.f, -24.f}, {6.f, -24.f}, 6.f);
	c.Lights({{21.f, -5.5f}, {21.f, 4.f}, {-11.8f, 1.5f}, {5.f, 11.f}});
	c.Hide({{24.f, -11.f}, {23.f, 11.f}, {-26.f, -4.f}, {-25.f, 16.f}, {-1.f, -24.5f}, {13.f, -22.f}, {-17.f, -14.f}, {-6.f, 24.f}, {-17.f, 15.f}});
	for (const float side : {-3.f, 1.5f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 21.f, side, 0.f); }
	c.Pair(c.plain, c.odd, {{14.f, 0.f}, {2.f, 1.f}, {-6.f, 0.f}, {2.f, 1.f}});
	c.Walk(c.plain, {{-2.f, 9.f}, {-9.f, 9.f}, {-9.f, -3.f}, {-9.f, 9.f}});
	c.Stand(c.heavy, 6.f, -12.f, 90.f, Role::Shield);
	c.Lead({{-5.f, -1.f}, {4.f, -4.f}, {5.f, 5.f}, {-4.f, 4.f}});
	c.o.spare = c.At(4.5f, 20.5f, 0.35f); c.Banner(18.f, -7.5f); c.Stall(1.f, 2.f);
	c.Done("Sap by the jar. The clear ones only. I will not sell the other kind, and I will not say which street it was.", {-11.f, 7.f}, "They cooked for speed and scorched the coppers. Let me see your edge. No, I will not cook that.", {7.f, 2.f}, "It smells of plums and of somewhere I used to live.", {{25.f, 0.f}, {12.f, 0.f}});
}
void RootChapel(FarField& f)
{
	// A chapel without a roof. The walls keep people out in front, and the roots go over them behind.
	FarCamp c(f, "root-chapel");
	c.Put(Piece::TreeHouse, -12.f, 0.f, 0.f, 0.f, {1.9f, 1.9f, 1.35f});
	c.Strongbox(c.At(-17.2f, -3.f, 0.41f), 0.f);
	c.Line(Piece::Wall, {24.f, -20.f}, {24.f, -5.f}, 8.f); c.Line(Piece::Wall, {24.f, 5.f}, {24.f, 20.f}, 8.f);
	c.Line(Piece::Wall, {22.f, -23.f}, {4.f, -23.f}, 8.f); c.Line(Piece::Wall, {-3.f, -23.f}, {-9.f, -23.f}, 8.f);
	c.Line(Piece::Wall, {22.f, 23.f}, {-2.f, 23.f}, 8.f); c.Line(Piece::Wall, {-25.f, -11.f}, {-25.f, 8.f}, 8.f);
	c.Put(Piece::RootColumn, 14.f, -15.f); c.Put(Piece::RootColumn, -12.f, -16.f); c.Put(Piece::RootRamp, -14.9f, -16.f);
	{ const Vec3 a = c.At(-12.f, -16.f), b = c.At(14.f, -15.f); const float top = 0.5f * (a.z + b.z) + 798.f; f.w.PutAt(Piece::RootBridge, {(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, top}, DirYaw(b - a), {0.925f, 1.f, 1.f}); }
	c.Archer(14.f, -15.f, 8.02f, 0.f); c.Tower(16.5f, 16.5f, -90.f);
	c.Man(c.heavy, Role::Shield, c.At(-15.f, 2.8f, 0.41f), 0.f); c.Stand(c.plain, 0.5f, -4.f, 0.f);
	c.Alarm(4.f, 11.f, 2.f, 7.5f, 180.f);
	c.Put(Piece::HouseLow, -10.f, 17.f, -90.f); c.Put(Piece::NameWall, 12.f, -7.f, 180.f); c.Put(Piece::NameWall, 6.f, -17.f, 90.f);
	c.Crates({{16.f, 6.5f, -20.f}, {-1.f, 5.5f, 40.f}, {8.f, 18.f, 0.f}, {-17.f, 24.f, 70.f}, {3.f, -10.f, 30.f}});
	for (const Vec2& p : {Vec2{18.f, -19.f}, Vec2{1.f, 19.f}, Vec2{-22.f, -14.f}, Vec2{9.f, 7.f}}) { c.Put(Piece::NameTree, p.x, p.y, 60.f * p.x); }
	c.Put(Piece::CoveredCart, 28.f, 8.f, 15.f); c.Put(Piece::Scaffold, 13.f, 25.2f, 90.f);
	c.Lights({{26.f, -5.5f}, {26.f, 5.5f}, {-1.f, -5.8f}, {-19.f, 9.f}, {5.f, -20.f}});
	c.Hide({{29.f, -12.f}, {28.f, 17.f}, {0.5f, -26.f}, {-14.f, -21.f}, {-28.f, 4.f}, {-27.f, 14.f}, {-3.f, 25.f}, {7.f, 26.f}, {17.3f, 21.5f}, {8.f, -12.f}});
	for (const float side : {-3.f, 3.f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 21.f, side, 0.f); c.Stand(c.plain, -20.f, 13.f + side * 0.6f, 180.f); }
	c.Pair(c.plain, c.odd, {{16.f, 0.f}, {5.f, 1.f}, {1.f, 1.f}, {5.f, 1.f}}); c.Pair(c.plain, c.odd, {{10.f, 11.f}, {0.f, 13.f}, {-2.f, 9.5f}, {0.f, 13.f}});
	c.Stand(c.heavy, 9.f, -3.5f, 0.f, Role::Shield); c.Stand(Foe::Chanter, 6.f, 4.f, -20.f);
	c.Lead({{2.f, -2.f}, {8.f, -10.f}, {-3.f, -11.5f}, {2.f, -2.f}});
	c.o.spare = c.At(9.5f, -19.2f, 0.05f); c.Banner(26.f, -8.f); c.Stall(7.f, 0.5f);
	c.Done("Candles, bread, and a seat out of the rain, as soon as somebody builds one.", {-1.f, -7.f}, "The hinges were good. The doors rotted off them. Ask me what I think of iron and wood.", {11.f, 2.f}, "I was married in there. There was a roof then, and no tree. I would not know which to miss.", {{28.f, 0.f}, {17.f, 0.f}});
}
void BriarManor(FarField& f)
{
	// A house behind a hedge that somebody wove by hand. Three arches lead through it, and only one of them was meant to.
	FarCamp c(f, "briar-manor");
	c.Put(Piece::GateArch, 30.f, 0.f, 0.f, 0.f, {0.55f, 0.55f, 0.55f});
	Hedge(c, {30.f, -9.6f}, {30.f, -27.f}); Hedge(c, {30.f, 9.6f}, {30.f, 27.f});
	Hedge(c, {28.f, -30.f}, {7.f, -30.f}); Hedge(c, {0.f, -30.f}, {-27.f, -30.f});
	Hedge(c, {28.f, 30.f}, {-16.f, 30.f}); Hedge(c, {-33.f, -27.f}, {-33.f, 15.f});
	c.Put(Piece::Hall, -18.f, 0.f);
	c.Put(Piece::HouseTall, 12.f, -21.f, 90.f); c.Put(Piece::HouseLow, 13.f, 21.f, -90.f);
	c.Tower(23.f, -14.f, 0.f); c.Tower(-23.f, 22.f, 180.f);
	c.Put(Piece::RootColumn, 23.f, 14.f); c.Archer(23.f, 14.f, 8.02f, 0.f);
	c.Store(-19.f, -20.f, 0.f, c.plain, c.heavy);
	c.Alarm(0.f, 17.f, -1.f, 12.f, -90.f);
	c.Crates({{16.f, -8.f, 10.f}, {15.f, 9.f, -25.f}, {-1.f, -11.f, 45.f}, {-8.f, -27.f, 0.f}, {-10.f, 13.5f, 20.f}, {-28.f, 12.f, 80.f}, {4.f, 26.f, 15.f}, {25.f, -21.f, 50.f}});
	for (const Vec2& p : {Vec2{17.f, -13.f}, Vec2{8.f, 11.f}, Vec2{-2.f, 23.f}, Vec2{-9.f, 23.f}, Vec2{-9.f, -14.f}, Vec2{-29.f, -13.f}, Vec2{-29.f, 3.f}}) { c.Put(Piece::FruitTree, p.x, p.y, 23.f * p.x); }
	for (const float side : {-1.f, 1.f}) { c.Put(Piece::Lion, 35.f, side * 7.5f); c.Put(Piece::LanternPost, -3.f, side * 5.f); }
	c.Put(Piece::CoveredCart, 39.f, 11.f, 10.f); c.Put(Piece::Cart, 6.f, -15.f, 30.f);
	c.Lights({{37.f, -6.f}, {37.f, 6.f}, {4.f, -26.f}, {-20.f, 27.f}, {-3.f, 9.f}, {9.f, -12.f}});
	c.Hide({{39.f, -14.f}, {37.f, 19.f}, {3.5f, -34.f}, {-14.f, -34.f}, {-36.f, -6.f}, {-37.f, 9.f}, {-22.f, 33.f}, {12.f, 34.f}, {24.f, 25.f}, {-14.f, -11.5f}, {-31.f, 20.f}, {18.f, -26.5f}});
	for (const float side : {-3.f, 3.f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 37.f, side * 1.2f, 0.f); c.Stand(c.plain, 24.f, side * 1.4f, 0.f); }
	c.Stand(c.plain, 3.5f, -27.f, -90.f); c.Stand(c.plain, -21.5f, 27.5f, 90.f);
	c.Pair(c.plain, c.odd, {{17.f, 0.f}, {6.f, 0.f}, {-2.f, 0.f}, {6.f, 0.f}}); c.Pair(c.plain, c.plain, {{4.f, -10.f}, {-5.f, -13.f}, {-6.f, -22.f}, {-5.f, -13.f}}); c.Pair(c.odd, c.plain, {{4.f, 9.f}, {-6.f, 11.f}, {-15.f, 14.f}, {-6.f, 11.f}});
	c.Stand(c.heavy, -2.f, 4.f, 0.f, Role::Shield); c.Stand(Foe::Bulwark, -2.f, -3.f, 0.f, Role::Shield); c.Stand(Foe::Chanter, 7.f, -6.f, 0.f);
	c.Lead({{1.f, -2.f}, {11.f, -9.f}, {12.f, 5.f}, {1.f, 6.f}});
	c.o.spare = c.At(16.f, -26.f, 0.05f); c.Banner(26.f, -8.f); c.Stall(9.f, 0.f);
	c.Done("I have made up all nineteen beds. Nobody has to say how many are needed.", {-13.f, -20.f}, "I cut them a door every spring, and every autumn it had closed. Iron, now, stays where you leave it.", {12.f, 3.f}, "They set a place for me every night. I thought that was kindness, the first year.", {{41.f, 0.f}, {30.f, 0.f}, {18.f, 0.f}});
}
} // namespace

void FarOrchard(World& w)
{
	FarField f(w, Region::OrchardOfNames, 9001u, "orchard");
	f.Travel("shrine-orchard", "Crossroads Shrine", "orchard-shrine");
	f.Bell("bell-orchard", "Lychgate Bell", "orchard-bell");
	f.Keep(1304.f, 3594.f, 7.f);                                      // beside the shrine, level and empty: room for a well
	Bridges(f);
	Secrets(f);
	OldCity(f);
	Terrace(f);
	Company(f);
	PlumBlind(f); SapHouse(f); RootChapel(f); BriarManor(f);
	Country(f);
	f.Folk({"Name keeper", "Sap drawer", "Gardener"}, {{1255.f, 3560.f, 1270.f, 3550.f}, {1345.f, 3699.f, 1310.f, 3693.f}, {1198.f, 3473.f, 1191.f, 3445.f}, {1213.f, 3542.f, 1236.f, 3534.f},
		{1232.f, 3486.f, 1253.f, 3494.f}, {1329.f, 3394.f, 1323.f, 3416.f}, {1371.f, 3695.f, 1381.f, 3682.f}, {1169.f, 3573.f, 1153.f, 3606.f}});
}
} // namespace ab
