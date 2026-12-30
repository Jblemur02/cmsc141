#include "FarField.h"

// Stillwater Reach. A lake of folded boats, the hall where the return ferry was called, and the street of archives that kept the lists.
namespace ab
{
namespace
{
using House = FarField::House;
constexpr float kLakeX = 150.f, kLakeY = 5450.f, kLake = 28.f;       // the middle of the lake and its level

/** The shore from the lake's middle in one direction: how far to the first dry ground `over` metres above the water. */
float Shore(float a, float over)
{
	const Vec3 d = YawDir(a);
	float r = 330.f;
	while (r > 100.f && FarHeight(kLakeX + d.x * r, kLakeY + d.y * r) > kLake + over) { r -= 1.f; }
	return r + 1.f;
}
Vec2 OnLake(float a, float r) { const Vec3 d = YawDir(a); return {kLakeX + d.x * r, kLakeY + d.y * r}; }
bool Afloat(float x, float y) { return FarHeight(x, y) < kLake - 0.9f && FarWater(x, y) > kLake - 0.5f; }

House CallersRow(Rng& r)
{
	const float k = r.F();
	return k < 0.12f ? House{Piece::Count, 5.f, 5.f, 1.f} : k < 0.52f ? House{Piece::HouseLow, 6.2f, 5.4f, 1.f} : k < 0.84f ? House{Piece::HouseTall, 5.6f, 5.6f, 1.f} : House{Piece::TeaHouse, 7.4f, 7.4f, 1.f};
}
House Strand(Rng& r)
{
	const float k = r.F();
	return k < 0.2f ? House{Piece::Count, 4.f, 5.f, 1.f} : k < 0.65f ? House{Piece::LakeHouse, 6.6f, 4.2f, 1.f} : House{Piece::HouseLow, 6.2f, 5.4f, 1.f};
}

/** The three bridges of the reach. The one on the fell goes down in broad steps, because the far bank is six metres lower. */
void Bridges(FarField& f)
{
	for (int i = 0; i < kFarSpans; ++i)
	{
		const FarSpan& s = Span(i);
		if (s.region != Region::StillwaterReach) { continue; }
		const float run = Dist2D(s.from, s.to), fall = s.to.z - s.from.z, yaw = DirYaw(s.to - s.from);
		const int n = std::max(static_cast<int>(run / 1000.f + 0.5f), static_cast<int>(std::ceil(std::fabs(fall) / 40.f)));
		for (int k = 0; k < n; ++k)
		{
			const float t = (static_cast<float>(k) + 0.5f) / static_cast<float>(n);
			f.w.PutAt(Piece::Causeway, Mix(s.from, s.to, t) + Vec3(0.f, 0.f, 1.f), yaw, {(run / static_cast<float>(n) + 4.f) / 1000.f, 1.f, s.height > 1100.f ? 1.9f : 1.f});
		}
		const Vec3 side = YawRight(yaw) * 330.f;
		for (const Vec3& end : {s.from - YawDir(yaw) * 120.f, s.to + YawDir(yaw) * 120.f}) { for (const float k : {-1.f, 1.f}) { const Vec3 p = end + side * k; f.w.PutAt(Piece::LanternPost, OnLand(p.x / kM, p.y / kM), yaw); } }
	}
}

/** The island: fare gates, the floor where the last crowd stood, the hall, and a berth with a boat that has nobody to take. */
void ReturnFerry(FarField& f)
{
	const FarPlot& pad = FarField::PlotAt("keeper-of-fares");
	const float x = pad.pos.x / kM, y = pad.pos.y / kM;
	f.Put(Piece::FareGate, 187.f, 5452.3f, 8.f); f.Keep(187.f, 5452.f, 5.f);
	for (const float s : {-1.f, 1.f})
	{
		// Railings from the gates to the water, so that everybody had to pay.
		for (int i = 0; i < 6; ++i) { const float at = 5.6f + 4.f * static_cast<float>(i); const Vec3 v = YawRight(8.f) * (s * (at + 2.f)); const float px = 187.f + v.x - 0.35f * static_cast<float>(i), py = 5452.3f + v.y; if (FarHeight(px, py) > kLake + 0.6f) { f.Put(Piece::Fence, px, py, 8.f); } }
		f.Put(Piece::Lion, 192.f, 5453.f + s * 7.4f, 8.f);
		f.Put(Piece::SerpentBanner, 181.f, 5451.5f + s * 5.6f, 8.f);
	}
	const int hall = f.Put(Piece::Terminal, x - 47.f, y, 0.f); f.Keep(x - 47.f, y, 26.f); f.built.push_back({x - 47.f, y, 0.f, 12.f, 24.f});
	f.Discovery("note-fares", "The board of names", f.Above(hall, 5.6f, 0.f, 0.94f), "It stopped at a name with four letters. The first is R. Somebody has scratched the others off with a coin.");
	f.Discovery("note-hands", "A clock without hands", f.Above(hall, -6.2f, -17.f, 0.94f), "The hands are in the drawer below it, wrapped in a receipt. They were paid for.");
	// Behind the hall two long piers and one boat. The other berths have ropes, and the ropes are cut.
	const float back = x - 47.f - 11.f;
	for (const float s : {-1.f, 1.f})
	{
		for (int i = 0; i < 3; ++i) { f.w.PutAt(Piece::Pier, Vec3(back - 12.f - 17.4f * static_cast<float>(i), y + s * 13.f, kLake + 0.55f) * kM, 0.f, {1.f, 1.1f, 1.f}); }
		for (int i = 0; i < 4; ++i) { f.w.PutAt(Piece::Bollard, Vec3(back - 8.f - 12.f * static_cast<float>(i), y + s * 10.9f, kLake + 1.2f) * kM); }
		f.w.PutAt(Piece::LampLit, Vec3(back - 54.f, y + s * 13.f, kLake + 1.2f) * kM, 180.f);
	}
	f.w.PutAt(Piece::Ferry, Vec3(back - 36.f, y + 6.6f, kLake) * kM, 180.f);
	f.Discovery("note-berth", "Berth four", Vec3(back - 26.f, y + 13.f, kLake + 0.69f) * kM, "Return. Departs when full. Under the board a row of tally strokes, one short.");
	f.w.AddThing(ThingKind::Berth, "return-ferry", "The return ferry", f.region, Vec3(back - 36.f, y + 11.5f, kLake + 0.69f) * kM, 180.f, "shrine-court").reach = 260.f;
	// What the queue left. The benches are worn on one side only.
	for (int i = 0; i < 26; ++i)
	{
		const float a = f.rng.R(0.f, 360.f), r = f.rng.R(33.f, 58.f); const Vec3 d = YawDir(a);
		const float px = x + d.x * r, py = y + d.y * r * 0.82f, luck = f.rng.F();
		if (!f.Wild(px, py, 2.4f) || FarHeight(px, py) < kLake + 1.6f) { continue; }
		f.Put(luck < 0.24f ? Piece::Sacks : luck < 0.42f ? Piece::Cart : luck < 0.62f ? Piece::PageLines : luck < 0.8f ? Piece::Pots : Piece::Bollard, px, py, a + 90.f); f.Keep(px, py, 2.6f);
	}
	for (int i = 0; i < 12; ++i) { const float a = pad.yaw + 30.f * static_cast<float>(i) + 15.f; const Vec3 p = pad.pos + YawDir(a) * (pad.radius + 170.f); f.w.PutAt(i % 3 == 1 ? Piece::Torch : Piece::LanternPost, OnLand(p.x / kM, p.y / kM), Wrap180(a + 180.f)); }
	f.w.PutAt(Piece::Maple, OnLand(x - 6.f, y - 47.f), 40.f, {1.3f, 1.3f, 1.3f}); f.Keep(x - 6.f, y - 47.f, 5.f);
	f.w.PutAt(Piece::DeadTree, OnLand(x + 12.f, y + 46.f), 200.f, {1.2f, 1.2f, 1.2f}); f.Keep(x + 12.f, y + 46.f, 4.f);
}
/** Nobody knows how many. A clerk counted for eleven years and then folded one himself. */
void Boats(FarField& f)
{
	// Two lines of lamps lead out from the berth. That was the way home.
	for (int i = 0; i < 13; ++i) { for (const float s : {-1.f, 1.f}) { const Vec2 p = OnLake(205.f + 2.2f * static_cast<float>(i), 128.f + 15.f * static_cast<float>(i)); const Vec3 v = YawRight(214.f) * (s * 9.f); if (Afloat(p.x + v.x, p.y + v.y)) { f.w.PutAt(Piece::LakeLamp, Vec3(p.x + v.x, p.y + v.y, kLake) * kM, 40.f * static_cast<float>(i)); } } }
	for (int i = 0; i < 9; ++i) { for (const float s : {-1.f, 1.f}) { const float px = 226.f + 11.f * static_cast<float>(i), py = 5459.f - 0.6f * static_cast<float>(i) + s * 11.f; if (Afloat(px, py)) { f.w.PutAt(Piece::LakeLamp, Vec3(px, py, kLake) * kM, 70.f * static_cast<float>(i)); } } }
	// One great barge lies where the lamps end. It is folded from a single sheet.
	const Vec2 out{268.f, 5628.f};
	{ const Vec3 at = Vec3(out.x, out.y, kLake) * kM; f.w.PutAt(Piece::PaperBarge, at, 62.f, {1.5f, 1.5f, 1.5f}); f.Hidden(at + Vec3(0.f, 0.f, 33.f), "On the great paper barge, far out on the eastern water. It is only a swim"); f.Keep(out.x, out.y, 12.f); }
	for (int i = 0; i < 15; ++i)
	{
		const Vec2 p = OnLake(f.rng.R(0.f, 360.f), 90.f + 150.f * f.rng.F());
		if (!Afloat(p.x, p.y) || std::fabs(p.y - 5457.f) < 12.f) { continue; }
		bool clear = true; for (const FarField::Ring& k : f.keep) { clear = clear && (k.x - p.x) * (k.x - p.x) + (k.y - p.y) * (k.y - p.y) > (k.r + 14.f) * (k.r + 14.f); }
		if (clear) { const float k = f.rng.R(0.7f, 1.2f); f.w.PutAt(Piece::PaperBarge, Vec3(p.x, p.y, kLake) * kM, f.rng.R(0.f, 360.f), {k, k, k}); f.Keep(p.x, p.y, 8.f); }
	}
	for (float gx = -80.f; gx < 460.f; gx += 13.f)
	{
		for (float gy = 5180.f; gy < 5740.f; gy += 13.f)
		{
			// They drift together, and they drift towards the hall.
			const float px = gx + f.rng.R(0.f, 13.f), py = gy + f.rng.R(0.f, 13.f), luck = f.rng.F(), turn = f.rng.R(0.f, 360.f);
			const float d = std::sqrt((px - kLakeX) * (px - kLakeX) + (py - kLakeY) * (py - kLakeY)), want = 0.62f - d / 520.f + 1.5f * (Fbm(px * 0.017f, py * 0.017f, 3, 77u) - 0.5f);
			if (luck > want || !Afloat(px, py) || (std::fabs(py - 5457.f) < 6.f && px > 215.f && px < 322.f)) { continue; }
			if (std::fabs(py - kLakeY) < 9.f && px < 84.f && px > 20.f) { continue; }
			const float k = 0.7f + 0.7f * f.rng.F(); f.w.PutAt(Piece::PaperBoats, Vec3(px, py, kLake) * kM, turn, {k, k, k});
		}
	}
}

/** Callers' Row: the town that grew out of the queue, from the shrine to the head of the spit. */
void CallersTown(FarField& f)
{
	f.steep = 2.7f; f.settle = 0.7f;                                  // the shore goes down in terraces, and the houses stand on their edges
	const Vec2 road[] = {{425.f, 5140.f}, {435.5f, 5174.7f}, {450.f, 5208.f}, {471.7f, 5258.f}, {486.f, 5297.8f}, {510.8f, 5366.f}, {519.3f, 5401.f}, {520.f, 5440.f}};
	for (int i = 0; i < 7; ++i) { for (const float side : {1.f, -1.f}) { f.Row(road[i], road[i + 1], side, 3.6f, 3.f, CallersRow); } }
	f.Row({519.f, 5476.f}, {520.f, 5522.f}, 1.f, 3.6f, 4.f, CallersRow); f.Row({519.f, 5476.f}, {520.f, 5522.f}, -1.f, 3.6f, 4.f, CallersRow); f.Row({417.f, 5134.f}, {352.f, 5098.f}, 1.f, 4.f, 6.f, CallersRow); f.Row({417.f, 5134.f}, {352.f, 5098.f}, -1.f, 4.f, 6.f, CallersRow);
	const size_t homes = f.built.size();
	// Stilt houses stand in the shallows, each with a boat that is not made of paper.
	for (float a = -52.f; a < 40.f; a += 5.2f)
	{
		if (std::fabs(a - 1.f) < 7.f) { continue; }
		const float r = Shore(a, 0.5f); const Vec2 p = OnLake(a, r - 1.f);
		if (!f.Wild(p.x, p.y, 5.f) && FarHeight(p.x, p.y) > kLake + 0.4f) { continue; }
		f.w.PutAt(Piece::LakeHouse, Vec3(p.x, p.y, kLake + 0.55f) * kM, a + f.rng.R(-6.f, 6.f)); f.built.push_back({p.x, p.y, a, 6.6f, 4.4f});
		const Vec2 q = OnLake(a + 1.9f, r - 9.f); f.w.PutAt(Piece::Pier, Vec3(q.x, q.y, kLake + 0.25f) * kM, a, {0.8f, 0.7f, 1.f});
		const Vec2 s = OnLake(a + 2.9f, r - 13.f); f.w.PutAt(Piece::Skiff, Vec3(s.x, s.y, kLake) * kM, a + 90.f + f.rng.R(-14.f, 14.f));
	}
	for (size_t i = 0; i < homes; ++i)
	{
		const FarField::Plan p = f.built[i]; if (p.x < 330.f) { continue; }
		const Vec3 u = YawDir(p.yaw), v = YawRight(p.yaw);
		const float bx = p.x - u.x * (p.hx + 4.4f), by = p.y - u.y * (p.hx + 4.4f), sx = p.x + u.x * (p.hx + 1.8f) + v.x * p.hy, sy = p.y + u.y * (p.hx + 1.8f) + v.y * p.hy;
		if (i % 2 == 0 && f.Wild(bx, by, 3.f) && FarField::Rough(bx, by, p.yaw, 2.f, 4.f) < 1.4f) { f.Put(Piece::PageLines, bx, by, p.yaw); f.Keep(bx, by, 4.f); }
		if (i % 3 && !f.Laid(sx, sy)) { f.Put(i % 3 == 1 ? Piece::Barrel : Piece::Sacks, sx, sy, 70.f * static_cast<float>(i)); }
	}
	// The queue itself: rails that fold back and forth before the spit, worn bright at hand height, and stalls that sold supper to people who waited.
	for (int i = 0; i < 4; ++i) { const float px = 511.f - 3.2f * static_cast<float>(i); for (int k = 0; k < 3; ++k) { f.Put(Piece::Fence, px, 5470.f + 4.f * static_cast<float>(k) + (i % 2 ? 1.6f : 0.f), 0.f); } }
	f.Keep(506.f, 5474.f, 9.f);
	for (const Vec3& s : {Vec3{512.f, 5446.f, 40.f}, Vec3{505.f, 5447.5f, 10.f}, Vec3{526.f, 5452.f, -90.f}, Vec3{526.f, 5436.f, -90.f}}) { f.Put(s.z > 0.f ? Piece::Stall : Piece::StallBlue, s.x, s.y, s.z + 180.f * (s.z > 0.f ? 0.f : 1.f)); }
	f.Put(Piece::CoveredCart, 524.f, 5462.f, 100.f); f.Put(Piece::Cart, 430.f, 5146.f, 210.f); f.Put(Piece::Cart, 497.f, 5452.f, 190.f);
	for (const Vec2& p : {Vec2{430.f, 5152.f}, Vec2{444.f, 5187.f}, Vec2{457.f, 5234.f}, Vec2{474.f, 5276.f}, Vec2{493.f, 5330.f}, Vec2{510.f, 5380.f}, Vec2{515.f, 5425.f}, Vec2{523.f, 5445.f}, Vec2{478.f, 5459.f}, Vec2{440.f, 5468.f}, Vec2{400.f, 5469.f}, Vec2{362.f, 5464.f}}) { f.Put(Piece::LanternPost, p.x, p.y, f.ToRoad(p.x, p.y)); }
	f.Discovery("note-queue", "A token from the queue", OnLand(503.f, 5478.f), "Number 4,117. On the back, in a child's hand: we moved up two today.");
	f.Trial("trial-stillwater", "Trial of Stillwater Reach", 452.f, 5164.f, "waves");
}
/** The people round the Strandline Bell mend nets and will not say what the nets are for. */
void Strandline(FarField& f)
{
	f.Row({-232.f, 5462.f}, {-176.f, 5630.f}, -1.f, 4.f, 6.f, Strand); f.Row({-226.f, 5470.f}, {-176.f, 5630.f}, 1.f, 4.f, 8.f, Strand); f.Row({-214.f, 5434.f}, {-180.f, 5386.f}, 1.f, 4.f, 6.f, Strand);
	f.Put(Piece::Cart, -226.f, 5456.f, 130.f); f.Put(Piece::StallBlue, -230.4f, 5437.6f, 61.f); f.Put(Piece::LanternPost, -233.f, 5449.f, 90.f); f.Put(Piece::LanternPost, -205.f, 5432.f, 200.f); f.Put(Piece::WindChimes, -206.f, 5488.f);
	for (float a = 148.f; a < 214.f; a += 9.4f)
	{
		const float r = Shore(a, 0.5f); const Vec2 p = OnLake(a, r - 1.f), q = OnLake(a + 2.6f, r - 9.f), s = OnLake(a - 2.4f, r + 3.f);
		f.w.PutAt(Piece::LakeHouse, Vec3(p.x, p.y, kLake + 0.55f) * kM, a + f.rng.R(-7.f, 7.f)); f.built.push_back({p.x, p.y, a, 6.6f, 4.4f});
		f.w.PutAt(Piece::Pier, Vec3(q.x, q.y, kLake + 0.25f) * kM, a, {0.8f, 0.7f, 1.f});
		if (f.Wild(s.x, s.y, 2.f)) { f.Put(Piece::Skiff, s.x, s.y, a + 60.f); f.Keep(s.x, s.y, 3.f); }
	}
}

/** The street of lists, from the Reading Terrace to the strand, and the way over its roofs. */
void Archives(FarField& f)
{
	const Vec2 line[] = {{-30.f, 5130.f}, {-64.7f, 5172.3f}, {-86.9f, 5201.1f}, {-115.5f, 5281.2f}, {-149.4f, 5338.9f}, {-176.2f, 5379.5f}, {-205.7f, 5425.7f}};
	const auto On = [&line](float s) { for (int i = 0; i < 6; ++i) { const float dx = line[i + 1].x - line[i].x, dy = line[i + 1].y - line[i].y, n = std::sqrt(dx * dx + dy * dy); if (s <= n || i == 5) { return Vec2{line[i].x + dx * s / n, line[i].y + dy * s / n}; } s -= n; } return line[6]; };
	// A building at `s` metres down the street, `off` metres out. Uphill is the right hand.
	const auto Set = [&](Piece p, float s, float off, float hx, float hy, float turn = 0.f)
	{
		const Vec2 a = On(s - 16.f), b = On(s + 16.f), m = On(s); const float run = DirYaw({b.x - a.x, b.y - a.y, 0.f}); const Vec3 r = YawRight(run) * off;
		return f.Raise(p, m.x + r.x, m.y + r.y, run + (off > 0.f ? -90.f : 90.f) + turn, hx, hy);
	};
	const auto Roof = [&](int i, float x, float y) { return f.Above(i, x, y, 7.95f); };
	// Every gallery of a tower is railed on three sides. The openings go round: right, back, left. The first tower opens to the roofs, the last one from them.
	const int first = Set(Piece::ArchiveTower, 24.f, 13.f, 4.9f, 4.9f, -90.f);
	const int a1 = Set(Piece::Archive, 47.f, 15.f, 8.9f, 15.f), a2 = Set(Piece::Archive, 82.f, 15.f, 8.9f, 15.f), a3 = Set(Piece::Archive, 115.5f, 15.f, 8.9f, 15.f);
	const int b1 = Set(Piece::Archive, 117.f, -15.f, 8.9f, 15.f), b2 = Set(Piece::Archive, 158.5f, -15.f, 8.9f, 15.f), b3 = Set(Piece::Archive, 193.f, -15.f, 8.9f, 15.f);
	const int last = Set(Piece::ArchiveTower, 217.5f, -13.f, 4.9f, 4.9f, -90.f);
	// The far side of the street, which nobody has to climb.
	Set(Piece::Archive, 151.5f, 15.f, 8.9f, 15.f); Set(Piece::Archive, 187.f, 15.f, 8.9f, 15.f); Set(Piece::Archive, 82.f, -15.f, 8.9f, 15.f);
	const auto Between = [&](int i, int k) { return Mix(f.w.items[static_cast<size_t>(i)].pos, f.w.items[static_cast<size_t>(k)].pos, 0.5f); };
	// A gate over the street, a few steps short of the two doors. Its lintel lies on both roofs.
	Vec3 lintel[2];
	{
		const Vec3 m = Between(a3, b1) - YawRight(f.w.items[static_cast<size_t>(a3)].yaw) * 750.f, ground = OnLand(m.x / kM, m.y / kM); const float up = f.w.items[static_cast<size_t>(a3)].pos.z + 790.f - ground.z, yaw = f.w.items[static_cast<size_t>(b1)].yaw - 90.f;
		f.w.PutAt(Piece::Torii, ground, yaw, {1.6f, 2.55f, (up + 66.f) / 548.f});
		for (const int k : {0, 1}) { lintel[k] = ground + YawRight(yaw) * (k ? -850.f : 850.f) + Vec3(0.f, 0.f, up + 70.f); }
		if (Dist2D(lintel[1], f.w.items[static_cast<size_t>(a3)].pos) < Dist2D(lintel[0], f.w.items[static_cast<size_t>(a3)].pos)) { std::swap(lintel[0], lintel[1]); }
		lintel[0] = lintel[0] + Norm(lintel[0] - lintel[1]) * 380.f - Vec3(0.f, 0.f, 66.f);        // on the roof, in line with it
	}
	// Two old columns with a split trunk between them, where the lists were hung to dry. The gap under it is too wide for a jump.
	{
		const Vec3 m = Between(b1, b2), ground = OnLand(m.x / kM, m.y / kM), out = YawDir(f.w.items[static_cast<size_t>(b1)].yaw);
		const float up = std::max(f.w.items[static_cast<size_t>(b1)].pos.z, f.w.items[static_cast<size_t>(b2)].pos.z) + 790.f + 215.f;
		for (const float s : {-1.f, 1.f})
		{
			const Vec3 foot = ground + out * (s * 680.f); f.w.PutAt(Piece::Column, OnLand(foot.x / kM, foot.y / kM), 0.f, {0.75f, 0.75f, (up - ground.z) / 730.f});
			f.w.PutAt(Piece::BeamPole, {ground.x, ground.y, up}, DirYaw(out * s), {2.12f, 4.6f, 2.4f});
		}
		f.w.bars.push_back({ground.x, ground.y, up});
	}
	std::vector<Vec3> way = {f.Above(first, 0.f, 7.2f, 0.f)};
	way[0] = OnLand(way[0].x / kM, way[0].y / kM);
	way.push_back(f.Above(first, -4.1f, 0.f, 10.55f));
	way.push_back(Roof(a1, 4.4f, 0.f)); way.push_back(Roof(a2, 4.4f, 0.f)); way.push_back(lintel[0]); way.push_back(lintel[1]); way.push_back(Roof(b1, 4.4f, 0.f)); way.push_back(Roof(b2, 4.4f, 0.f)); way.push_back(Roof(b3, 4.4f, 0.f));
	way.push_back(f.Above(last, 0.f, 0.f, 20.55f));
	f.w.routes.push_back({"trial-roofs", "Take the archive roofs", way});
	f.Trial("trial-roofs", "The clerk's short cut", way[0].x / kM + 7.f, way[0].y / kM + 8.f, "race");
	f.Hidden(f.Above(first, 0.f, 0.f, 20.52f), "In the counting room on top of the first archive tower");
	f.Discovery("note-count", "The count", way.back() + Vec3(120.f, 90.f, 4.f), "Boats, year by year. The number goes up by one on days when nobody left. In the margin: so somebody did.");
	f.Discovery("note-lists", "A list without a heading", OnLand(On(82.f).x, On(82.f).y), "Nine hundred names in one hand. Every name has a price except the last, which has a question mark.");
	for (const Vec3& p : {Vec3{38.f, -8.f, 0.f}, Vec3{52.f, -9.f, 0.f}, Vec3{56.f, -20.f, 0.f}, Vec3{40.f, -21.f, 0.f}}) { const Vec2 m = On(p.x); const Vec3 r = YawRight(129.f) * p.y; if (f.Wild(m.x + r.x, m.y + r.y, 2.6f)) { f.Put(Piece::PageLines, m.x + r.x, m.y + r.y, 129.f + p.x); f.Keep(m.x + r.x, m.y + r.y, 4.f); } }
	for (const float s : {36.f, 66.f, 100.f, 139.f, 175.f, 210.f}) { const Vec2 m = On(s); const Vec3 r = YawRight(120.f) * 3.9f; f.Put(Piece::LanternPost, m.x + r.x, m.y + r.y, 30.f); }
	for (const Vec3& p : {Vec3{64.f, 4.6f, 20.f}, Vec3{101.f, -4.8f, 200.f}, Vec3{176.f, 4.7f, 80.f}}) { const Vec2 m = On(p.x); const Vec3 r = YawRight(118.f) * p.y; f.Put(p.x > 170.f ? Piece::CoveredCart : Piece::Cart, m.x + r.x, m.y + r.y, 118.f + p.z); }
}
/** The Reading Terrace: shelves of wet paper in the wind, and two towers that look down on whoever reads. */
void Terrace(FarField& f)
{
	const FarPlot& t = FarField::PlotAt("archivist"); const Vec2 c{t.pos.x / kM, t.pos.y / kM};
	for (int i = 0; i < 20; ++i)
	{
		const float a = t.yaw + 18.f * static_cast<float>(i); if (i < 2 || i > 18) { continue; }
		const Vec3 d = YawDir(a); const float r = t.radius / kM + (i % 2 ? 2.6f : 1.6f), x = c.x + d.x * r, y = c.y + d.y * r;
		if (f.Laid(x + d.x * 2.f, y + d.y * 2.f)) { continue; }
		f.Put(i % 4 == 0 ? Piece::Column : i % 2 ? Piece::PageLines : Piece::Torch, x, y, Wrap180(a + 180.f), -0.2f, i % 4 == 0 ? 0.9f : 1.f);
	}
	for (const float s : {-1.f, 1.f}) { const Vec3 d = YawDir(t.yaw + 180.f + s * 38.f); const float r = t.radius / kM + 10.f, x = c.x + d.x * r, y = c.y + d.y * r; if (f.Fits(x, y, t.yaw, 4.9f, 4.9f, 0.f) || FarField::Rough(x, y, t.yaw, 4.9f, 4.9f) < 5.f) { f.Raise(Piece::ArchiveTower, x, y, t.yaw, 4.9f, 4.9f, 0.86f); } }
}
void Country(FarField& f)
{
	const FarPlot& a = FarField::PlotAt("lake-look1"); f.Look("look-gap", "Pilgrims' Gap", a.pos);
	const FarPlot& b = FarField::PlotAt("lake-look2"); f.Look("look-last-hill", "Last Hill", b.pos);
	f.Discovery("note-gap", "Scratched at the top of the pass", OnLand(a.pos.x / kM - 6.f, a.pos.y / kM - 7.f), "First sight of the lake. Under it, in many hands, the number of days since. The longest is nineteen years.");
	{ const Vec2 p = FarField::Even(50.f, 4788.f, 6.f, 24.6f, 33.f); f.Hidden(OnLand(p.x, p.y), "Under the high end of the Fell Bridge, beside the water"); f.Keep(p.x, p.y, 5.f); }
	{ const Vec2 p = FarField::Even(446.f, 4968.f, 12.f, 60.f, 130.f); f.Hidden(OnLand(p.x, p.y), "On the shelf of the northern scarp, straight above the archive smoke"); f.Keep(p.x, p.y, 5.f); }
	{ const Vec2 p = FarField::Even(-352.f, 4996.f, 9.f, 90.f, 140.f); f.Hidden(OnLand(p.x, p.y), "Behind the wall road, where it comes over the fell and the lake is not yet to be seen"); for (int i = 0; i < 3; ++i) { const Vec3 d = YawDir(120.f * static_cast<float>(i) + 70.f) * 5.8f; f.Put(Piece::Boulder, p.x + d.x, p.y + d.y, 80.f * static_cast<float>(i)); f.Keep(p.x + d.x, p.y + d.y, 3.6f); } f.Keep(p.x, p.y, 5.f); }
	{ const Vec2 p = FarField::Even(66.f, 5772.f, 9.f, 28.6f, 34.f); f.Hidden(OnLand(p.x, p.y), "On the east strand, between three boats that nobody came back for"); for (int i = 0; i < 3; ++i) { const Vec3 d = YawDir(120.f * static_cast<float>(i) + 20.f) * 5.f; f.Put(Piece::Skiff, p.x + d.x, p.y + d.y, 120.f * static_cast<float>(i) + 105.f); f.Keep(p.x + d.x, p.y + d.y, 3.f); } f.Keep(p.x, p.y, 5.f); }
	const auto Steep = [](float x, float y, float h) { return std::max(std::fabs(FarHeight(x + 1.5f, y) - h), std::fabs(FarHeight(x, y + 1.5f) - h)); };
	// Reeds in the shallows, all the way round. Where the bank was dug away for boats it is too deep for them.
	const std::vector<size_t> stands = SolidItems(f.w, Region::StillwaterReach);
	for (float at = 0.f; at < 360.f; at += 1.7f)
	{
		const float luck = f.rng.F(), r = Shore(at, f.rng.R(-0.5f, 0.5f)); const Vec2 p = OnLake(at, r);
		if (luck > 0.62f || std::fabs(Wrap180(at - 1.f)) < 3.f || FarHeight(p.x, p.y) < kLake - 0.55f) { continue; }
		if (!BuiltOver(f.w, stands, p.x, p.y)) { f.w.PutAt(Piece::Reeds, OnLand(p.x, p.y), 1440.f * luck, {1.f, 1.f, 1.f}); }
	}
	// Red maples by the water, cedars on the slopes, bare trees above the wind.
	f.Grow(-520.f, 1010.f, 4680.f, 5960.f, 17.f, 0.47f, 4301u, [&](float x, float y, float luck)
	{
		if (!f.Wild(x, y, 3.f)) { return false; }
		const float h = FarHeight(x, y); if (Steep(x, y, h) > 1.3f) { return false; }
		f.Put(h < 44.f && luck < 0.32f ? Piece::Maple : h > 105.f && luck < 0.4f ? Piece::DeadTree : luck < 0.22f ? Piece::CedarSmall : Piece::Cedar, x, y, 1440.f * luck, 0.f, 0.66f + 0.5f * f.rng.F());
		return true;
	});
	f.Grow(-520.f, 1010.f, 4680.f, 5960.f, 32.f, 0.42f, 4302u, [&](float x, float y, float luck)
	{
		if (!f.Wild(x, y, 3.f)) { return false; }
		f.Put(luck < 0.4f ? Piece::Boulder : Piece::Rock, x, y, 1440.f * luck, -0.1f, 0.7f + 0.9f * f.rng.F());
		return true;
	});
	for (const Vec2& p : {Vec2{446.f, 5120.f}, Vec2{-196.f, 5350.f}, Vec2{250.f, 5830.f}, Vec2{-60.f, 4850.f}, Vec2{300.f, 5060.f}, Vec2{540.f, 5560.f}}) { if (f.Wild(p.x, p.y, 1.f)) { f.Herbs(p.x, p.y); } }
}
void Company(FarField& f)
{
	f.Fight("lake-collectors", "Collectors on the shore road", OnLand(487.f, 5612.f), {Foe::Watchman, Foe::Halberdier, Foe::Slinger}, 14.f, true);
	f.Fight("lake-queue", "The end of the queue", OnLand(262.f, 5076.f), {Foe::Husk, Foe::Husk, Foe::Husk, Foe::Singer}, 14.f);
	f.Fight("lake-readers", "Readers who were not asked", OnLand(-214.f, 4933.f), {Foe::Veiled, Foe::Veiled, Foe::Chanter}, 14.f);
	f.Fight("lake-fell", "Fell road", OnLand(330.f, 4836.f), {Foe::Halberdier, Foe::Slinger, Foe::Halberdier}, 14.f, false, {OnLand(300.f, 4808.f), OnLand(380.f, 4880.f)});
	f.Fight("lake-gap", "Toll on the pass", OnLand(980.f, 4822.f), {Foe::Bulwark, Foe::Halberdier, Foe::Slinger}, 14.f);
	f.Fight("lake-hounds", "Hounds above the strand", OnLand(120.f, 5852.f), {Foe::Hound, Foe::Hound, Foe::Hound}, 14.f);
	f.Fight("lake-echoes", "Two who came back", OnLand(-292.f, 5074.f), {Foe::Copy, Foe::Copy}, 12.f);
}
// --- The four garrisons -----------------------------------------------------------------------------------------------
void ReedLookout(FarField& f)
{
	// A counting house on legs in a bed of reeds. There is hardly a wall here, and hardly a place where one can be seen.
	FarCamp c(f, "reed-lookout"); c.odd = Foe::Veiled;
	const int hut = c.Put(Piece::LakeHouse, -7.f, -6.f, 0.f);
	c.Man(c.far, Role::Archer, f.Above(hut, 2.9f, 1.8f, 2.42f), 0.f);
	c.Store(-9.f, 11.f, -50.f, c.plain, c.heavy);
	c.Alarm(3.f, 8.f, 1.f, 5.f, -90.f);
	for (const Vec3& p : {Vec3{14.f, -9.f, 60.f}, Vec3{12.f, 12.f, -60.f}, Vec3{-15.f, 2.f, 0.f}, Vec3{4.f, -14.f, 100.f}}) { c.Put(Piece::PageLines, p.x, p.y, p.z); }
	c.Crates({{8.f, 4.f, 15.f}, {-1.f, -9.f, -30.f}, {-2.f, 14.f, 50.f}});
	c.Put(Piece::Skiff, 10.f, -5.5f, 40.f); c.Put(Piece::Skiff, -17.f, -11.f, 80.f); c.Put(Piece::Barrel, 0.f, -3.f); c.Put(Piece::Pots, -4.f, 4.f); c.Put(Piece::Sacks, 7.f, 11.f);
	for (int i = 0; i < 7; ++i) { c.Put(Piece::Bollard, 17.f - 0.4f * static_cast<float>(i), -5.f - 1.5f * static_cast<float>(i)); }
	c.Lights({{16.f, 4.5f}, {16.f, -3.5f}, {-4.f, 0.5f}});
	c.Hide({{20.f, -7.f}, {19.f, 9.f}, {11.f, -13.f}, {6.f, -18.f}, {-3.f, -17.f}, {-13.f, -17.f}, {-20.f, -6.f}, {-20.f, 5.f}, {-15.f, 15.f}, {-3.f, 19.f}, {8.f, 17.f}, {6.f, -7.f}, {-12.f, 3.f}, {2.f, 12.5f}});
	c.Stand(c.plain, 17.f, -1.5f, 0.f); c.Stand(c.heavy, 17.f, 2.5f, 0.f);
	c.Walk(c.odd, {{11.f, 0.f}, {3.f, 1.f}, {-3.f, 9.f}, {3.f, 1.f}});
	c.Lead({{4.f, -3.f}, {-1.f, 1.5f}, {-8.f, 3.5f}, {-1.f, 1.5f}});
	c.o.spare = f.Above(hut, 3.f, -1.9f, 2.42f); c.Banner(14.f, 5.f); c.Stall(6.f, 0.f);
	c.Done("Paper, folded and flat. The folded costs less, because somebody has already thought about it.", {-9.f, 4.f}, "Pins, buckles, small springs. I made his pencil sharpener too. It wore out before he did.", {9.f, 2.f}, "He showed me the last page. The count is right. I did it again behind him and it had gone up by one.", {{21.f, 0.f}, {11.f, 0.f}});
}
void PilgrimPens(FarField& f)
{
	// Pens for people, six of them, with a lane between. The rails are waist high. Nobody had to be kept in.
	FarCamp c(f, "pilgrim-pens"); c.odd = Foe::Veiled;
	for (const float side : {-1.f, 1.f})
	{
		for (int i = 0; i < 3; ++i)
		{
			const float at = 13.f - 12.5f * static_cast<float>(i), in = side * 5.f, out = side * 15.f;
			c.Put(Piece::Fence, at + 1.8f, in, 90.f); c.Put(Piece::Fence, at + 1.8f, out, 90.f); c.Put(Piece::Fence, at - 4.2f, out, 90.f);
			for (const float r : {side * 8.f, side * 12.f}) { c.Put(Piece::Fence, at + 4.8f, r, 0.f, 0.f, {1.f, 0.66f, 1.f}); if (i == 2) { c.Put(Piece::Fence, at - 7.3f, r, 0.f, 0.f, {1.f, 0.66f, 1.f}); } }
			for (int k = 0; k < 6; ++k) { c.Put(Piece::Bollard, at + 2.6f - 2.6f * static_cast<float>(k % 3), side * (k < 3 ? 8.2f : 11.4f)); }
		}
	}
	c.Put(Piece::HouseLow, -22.f, 9.f, 0.f); c.Tower(21.f, -10.f, 0.f); c.Tower(-22.f, -15.f, 180.f);
	c.Store(-23.f, -3.f, 0.f, c.plain, c.heavy);
	c.Alarm(-13.5f, 0.f, -10.f, 0.f, 0.f);
	c.Crates({{20.f, 9.f, 20.f}, {2.f, 17.5f, 0.f}, {-9.f, -17.5f, 90.f}, {-17.f, 14.f, 40.f}, {12.f, 10.f, 15.f}, {0.f, -10.f, 60.f}});
	c.Put(Piece::CoveredCart, 22.f, 15.f, 80.f); c.Put(Piece::Cart, -13.f, 19.f, 10.f); c.Put(Piece::Barrel, 18.f, 7.f); c.Put(Piece::Sacks, -16.f, -6.5f); c.Put(Piece::Pots, 9.f, -16.5f);
	c.Lights({{24.f, -4.5f}, {24.f, 4.5f}, {6.5f, 0.f}, {-17.f, 5.f}});
	c.Hide({{27.f, -9.f}, {26.f, 11.f}, {15.f, -19.f}, {0.f, -20.f}, {-14.f, -21.f}, {-29.f, -8.f}, {-29.f, 5.f}, {-18.f, 21.f}, {-3.f, 20.f}, {12.f, 20.f}, {7.f, 12.f}, {-6.f, -12.f}});
	for (const float side : {-2.5f, 2.5f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 24.5f, side, 0.f); }
	c.Pair(c.plain, c.odd, {{17.f, -1.f}, {8.f, -1.5f}, {-3.f, -1.5f}, {8.f, -1.5f}});
	c.Walk(c.plain, {{17.f, 18.5f}, {4.f, 20.f}, {-9.f, 18.5f}, {4.f, 20.f}});
	c.Stand(Foe::Bulwark, -8.f, 2.f, 0.f, Role::Shield);
	c.Lead({{12.f, 1.5f}, {0.f, 1.5f}, {-9.f, 1.5f}, {0.f, 1.5f}});
	c.o.spare = c.At(-17.f, 9.f, 0.06f); c.Banner(21.f, -5.f); c.Stall(4.f, 0.f);
	c.Done("Soup. I cooked for the ferry. I still make enough for the ferry.", {-17.f, 2.f}, "I drove eleven thousand of those stakes. I pull one a day now, and I burn it.", {15.f, 0.f}, "Forty-one. That was my mother's, in the third pen. There is a forty-one in every pen. I have stood at all six.", {{28.f, 0.f}, {15.f, 0.f}});
}
void LedgerHall(FarField& f)
{
	// The hall fills the yard from side to side. Past it there is a way round, a way over, and a way for those who pay.
	FarCamp c(f, "ledger-hall"); c.odd = Foe::Veiled;
	const int hall = c.Put(Piece::Archive, -9.f, 0.f, 0.f);
	c.Put(Piece::FareGate, 25.f, 0.f, 0.f);
	c.Line(Piece::Wall, {25.f, -5.f}, {23.f, -21.f}, 8.f); c.Line(Piece::Wall, {25.f, 5.f}, {23.f, 21.f}, 8.f);
	c.Line(Piece::Wall, {19.f, -24.f}, {4.f, -25.f}, 8.f); c.Line(Piece::Wall, {19.f, 24.f}, {-12.f, 25.f}, 8.f);
	c.Line(Piece::Fence, {-26.f, -17.f}, {-27.f, -3.f}, 6.f);
	c.Man(c.far, Role::Archer, f.Above(hall, 5.f, -10.f, 7.96f), 0.f); c.Man(c.far, Role::Archer, f.Above(hall, -4.4f, 4.f, 7.96f), 180.f);
	c.Tower(15.f, 17.f, -90.f);
	c.Put(Piece::Scaffold, -4.f, 16.6f, 90.f); c.Put(Piece::CrateStack, -8.f, -17.2f, 10.f);
	c.Store(-21.5f, 13.f, 180.f, c.plain, c.heavy);
	c.Alarm(8.f, -11.f, 8.f, -6.f, 0.f);
	c.Crates({{18.f, -7.f, 10.f}, {16.f, 7.5f, -25.f}, {6.f, 10.f, 40.f}, {4.f, -18.f, 0.f}, {-22.f, -8.f, 70.f}, {-24.f, 4.f, 20.f}});
	for (const Vec3& p : {Vec3{11.f, 14.f, 30.f}, Vec3{15.f, -16.f, -40.f}, Vec3{-22.f, -14.f, 10.f}}) { c.Put(Piece::PageLines, p.x, p.y, p.z); }
	c.Put(Piece::Cart, 9.f, 19.f, 100.f); c.Put(Piece::CoveredCart, 29.f, -10.f, 20.f); c.Put(Piece::Sacks, 2.f, 6.f); c.Put(Piece::Pots, 2.f, -5.f); c.Put(Piece::Barrel, 13.f, 13.f);
	for (const float s : {-1.f, 1.f}) { c.Put(Piece::Lion, 28.f, 6.5f * s); }
	c.Lights({{28.f, -5.f}, {28.f, 5.f}, {3.f, 3.f}, {3.f, -8.f}, {-19.f, 5.f}});
	c.Hide({{30.f, -14.f}, {30.f, 13.f}, {11.f, -28.f}, {-4.f, -26.f}, {-18.f, -21.f}, {-30.f, -10.f}, {-30.f, 6.f}, {-23.f, 22.f}, {-4.f, 28.f}, {12.f, 27.5f}, {18.f, 20.f}, {-19.f, -3.f}});
	for (const float side : {-3.f, 3.f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 28.5f, side, 0.f); }
	c.Stand(c.plain, -4.f, -22.f, -90.f); c.Stand(c.plain, -26.f, 1.f, 180.f);
	c.Pair(c.plain, c.plain, {{19.f, 1.f}, {9.f, 1.f}, {8.f, 6.f}, {9.f, 1.f}}); c.Pair(c.heavy, c.odd, {{-20.f, -4.f}, {-20.f, 3.f}, {-22.f, 8.f}, {-20.f, 3.f}});
	c.Stand(Foe::Bulwark, 2.8f, -1.5f, 0.f, Role::Shield);
	c.Lead({{5.f, 1.5f}, {13.f, -1.f}, {13.f, -10.f}, {13.f, -1.f}});
	c.o.spare = f.Above(hall, -5.f, -3.f, 7.96f); c.Banner(22.f, -6.f); c.Stall(12.f, 4.f);
	c.Done("Copies, a coin a page. If you find your own name, the first copy is free. Do not ask for the second.", {-21.f, -11.f}, "Every book had a clasp and every clasp had a key. The keys are all the same key. I made it.", {17.f, -3.f}, "I read the last book. My name goes in on a Tuesday and out on the Monday before.", {{32.f, 0.f}, {20.f, 0.f}, {12.f, 0.f}});
}
void PerimeterWall(FarField& f)
{
	// Fourteen metres of dressed stone towards the lake. Towards the road there is a rope, some poles and a cart.
	FarCamp c(f, "perimeter-wall"); c.odd = Foe::Veiled;
	const Vec3 lake = Norm(Vec3((kLakeX - c.spot.x), (kLakeY - c.spot.y), 0.f));
	const float m = Dot(YawRight(c.yaw), lake) > 0.f ? 1.f : -1.f;      // the side on which the lake lies
	c.Line(Piece::GateWall, {33.f, 34.f * m}, {2.f, 36.f * m}, 31.f);
	for (const float w : {16.f, -16.f}) { c.Put(Piece::GateWall, w, 36.f * m, 90.f); }
	c.Tower(-1.f, 27.f * m, -90.f * m); c.Tower(21.f, -13.f * m, 0.f);
	c.Put(Piece::Scaffold, 26.f, 31.f * m, 90.f); c.Put(Piece::Scaffold, 19.f, 31.f * m, 90.f); c.Put(Piece::Scaffold, -24.f, 31.f * m, 90.f);
	c.Archer(-15.f, 36.f * m, 14.05f, 90.f * m);
	// The unfinished sides: stakes, a course or two of stone, and what was going to be next.
	for (int i = 0; i < 6; ++i) { c.Put(Piece::Wall, 33.f, (6.5f + 8.f * static_cast<float>(i % 3)) * (i < 3 ? 1.f : -1.f), 0.f, i % 2 ? -1.7f : -1.f); }
	for (int i = 0; i < 7; ++i) { c.Put(Piece::Bollard, 29.f - 9.f * static_cast<float>(i), -32.f * m); }
	for (const float w : {24.f, 6.f, -20.f}) { c.Put(Piece::Wall, w, -31.f * m, 90.f, -1.9f); }
	c.Line(Piece::Fence, {-33.f, -20.f * m}, {-33.f, -4.f * m}, 6.f); c.Line(Piece::Fence, {-33.f, 6.f * m}, {-32.f, 24.f * m}, 6.f);
	c.Put(Piece::Hall, -18.f, 2.f * m); c.Put(Piece::HouseLow, 8.f, -21.f * m, 90.f * m); c.Put(Piece::HouseTall, -14.f, -22.f * m, 90.f * m);
	c.Store(11.f, 19.f * m, -90.f * m, c.plain, c.heavy);
	c.Alarm(3.f, -9.f * m, 3.f, -4.f * m, 90.f);
	c.Crates({{15.f, -7.f, 10.f}, {14.f, 8.f, -25.f}, {-1.f, 13.f, 45.f}, {-7.f, -28.f * m, 0.f}, {-3.f, -15.f * m, 20.f}, {-29.f, 13.f * m, 80.f}, {23.f, 14.f * m, 15.f}, {25.f, -22.f * m, 50.f}, {-10.f, 27.f * m, 5.f}});
	for (const Vec3& p : {Vec3{29.f, 24.f, 10.f}, Vec3{26.f, 22.f, 60.f}, Vec3{29.f, -19.f, 100.f}, Vec3{-26.f, -27.f, 30.f}, Vec3{-28.f, -25.f, 80.f}}) { c.Put(Piece::LooseSlab, p.x, p.y * m, p.z, 0.f, {1.6f, 1.6f, 3.f}); }
	c.Put(Piece::Winch, 30.f, 27.f * m, 30.f); c.Put(Piece::Cart, 27.f, -9.f * m, 120.f); c.Put(Piece::CoveredCart, 39.f, 11.f, 10.f); c.Put(Piece::Cart, 7.f, 11.f * m, 30.f);
	c.Put(Piece::Sacks, 1.f, 9.f * m); c.Put(Piece::Pots, -3.f, -7.f); c.Put(Piece::Barrel, 16.f, 13.f * m);
	c.Lights({{37.f, -5.f}, {37.f, 5.f}, {18.f, 4.f}, {-2.f, 7.5f}, {-2.f, -20.f * m}, {-27.f, 18.f * m}});
	c.Hide({{39.f, -14.f}, {38.f, 18.f}, {15.f, -36.f * m}, {-2.f, -35.f * m}, {-22.f, -35.f * m}, {-38.f, -12.f * m}, {-38.f, 1.f * m}, {-37.f, 15.f * m}, {-34.f, 29.f * m}, {13.f, -28.f * m}, {-9.f, 21.f * m}, {27.f, 7.f * m}, {-27.f, -14.f * m}});
	for (const float side : {-3.f, 3.f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 36.5f, side * 1.2f, 0.f); c.Stand(c.plain, 24.f, side * 1.4f, 0.f); }
	c.Stand(c.plain, -13.f, -31.f * m, -90.f * m); c.Stand(c.plain, -35.f, 1.f * m, 180.f);
	c.Pair(c.plain, c.odd, {{18.f, 0.f}, {8.f, 0.f}, {1.f, 2.f}, {8.f, 0.f}}); c.Pair(c.plain, c.plain, {{0.f, -13.f * m}, {-5.f, -20.f * m}, {-5.f, -25.f * m}, {-5.f, -20.f * m}}); c.Pair(c.odd, c.plain, {{2.f, 17.f * m}, {-7.f, 17.f * m}, {-19.f, 20.f * m}, {-7.f, 17.f * m}});
	c.Stand(c.heavy, -2.f, 4.f, 0.f, Role::Shield); c.Stand(Foe::Bulwark, -2.f, -3.f, 0.f, Role::Shield); c.Stand(Foe::Chanter, 9.f, -7.f * m, 0.f);
	c.Lead({{1.f, 0.f}, {12.f, -5.f}, {12.f, 5.f}, {0.f, 6.f}});
	c.o.spare = c.At(-24.f, 36.f * m, 14.04f); c.Banner(28.f, -6.f); c.Stall(9.f, 3.f);
	c.Done("My husband had the gate on the lake side. There is no gate on the lake side. He had it for six years.", {-5.f, 12.f * m}, "Best wall I ever laid. I asked them which way was out. They took a day to answer.", {15.f, 2.f}, "On still nights you can hear knocking from the lake side, low down. It is quite patient.", {{41.f, 0.f}, {30.f, 0.f}});
}
} // namespace

void FarStillwater(World& w)
{
	FarField f(w, Region::StillwaterReach, 9003u, "lake");
	f.Travel("shrine-stillwater", "Paper Boat Shrine", "lake-shrine");
	f.Bell("bell-stillwater", "Strandline Bell", "lake-bell");
	Bridges(f);
	ReturnFerry(f);
	Archives(f);
	Terrace(f);
	Company(f);
	ReedLookout(f); PilgrimPens(f); LedgerHall(f); PerimeterWall(f);
	CallersTown(f);
	Strandline(f);
	Boats(f);
	Country(f);
	f.Folk({"Page drier", "Fare clerk", "Boat folder"}, {{375.f, 5291.f, 361.f, 5282.f}, {471.f, 5242.f, 460.f, 5258.f}, {465.f, 5340.f, 446.f, 5323.f}, {355.f, 5103.f, 341.f, 5110.f},
		{420.f, 5319.f, 393.f, 5315.f}, {451.f, 5224.f, 445.f, 5195.f}, {490.f, 5298.5f, 476.f, 5276.f}, {345.f, 5240.f, 328.f, 5229.f}});
}
} // namespace ab
