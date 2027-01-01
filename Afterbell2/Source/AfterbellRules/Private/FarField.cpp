#include "FarField.h"
#include <algorithm>
#include <cstring>
#include <cstdio>

namespace ab
{
FarField::FarField(World& world, Region r, uint32_t seed, const char* word) : w(world), region(r), rng(seed), tag(word)
{
	w.building = r;
	// Nothing grows and nobody builds on the yards that others were promised, nor on the ways to them.
	const auto Way = [this](const Vec3& a, const Vec3& b, float wide) { const float d = Dist2D(a, b); for (float t = 0.f; t <= d; t += 400.f) { const Vec3 p = Mix(a, b, d > 1.f ? t / d : 0.f); keep.push_back({p.x / kM, p.y / kM, wide}); } };
	for (int i = 0; i < kFarPlots; ++i) { const FarPlot& p = Plot(i); if (p.region == r) { keep.push_back({p.pos.x / kM, p.pos.y / kM, p.radius / kM + (p.kind == PlotKind::Arena ? 7.f : 2.5f)}); Way(p.gate, p.pos, 4.5f); } }
	for (int i = kShoreSpots; i < kSpots; ++i) { const SiteSpot& s = Spot(i); if (s.region == r) { keep.push_back({s.x, s.y, SpotRadius(s.size) + 5.f}); const Lane l = SpotLane(i); Way(l.from, l.to, 5.f); } }
}

bool FarField::Laid(float x, float y) const
{
	if (FarTread(x, y, 0.5f) != Mat::Count) { return true; }
	return region == Region::OrchardOfNames && World::GroundMat(x * kM, y * kM, FarHeight(x, y) * kM, 1.f) == Mat::Cobble;
}
float FarField::Rough(float x, float y, float yaw, float hx, float hy, float* top)
{
	const Vec3 u = YawDir(yaw), v = YawRight(yaw);
	float lo = 1e9f, hi = -1e9f;
	for (const float a : {-1.f, 0.f, 1.f}) { for (const float b : {-1.f, 0.f, 1.f}) { const float h = FarHeight(x + u.x * a * hx + v.x * b * hy, y + u.y * a * hx + v.y * b * hy); lo = std::min(lo, h); hi = std::max(hi, h); } }
	if (top) { *top = hi; }
	return hi - lo;
}
Vec2 FarField::Even(float x, float y, float r, float lo, float hi)
{
	Vec2 best{x, y}; float least = 1e9f;
	for (float a = -r; a <= r; a += 1.f) { for (float b = -r; b <= r; b += 1.f) { const float h = FarHeight(x + a, y + b); if (h < lo || h > hi) { continue; } const float k = Rough(x + a, y + b, 0.f, 1.3f, 1.3f); if (k < least) { least = k; best = {x + a, y + b}; } } }
	return best;
}
bool FarField::Fits(float x, float y, float yaw, float hx, float hy, float gap) const
{
	const Vec3 u = YawDir(yaw), v = YawRight(yaw);
	const float r = std::sqrt(hx * hx + hy * hy);
	for (const Ring& k : keep)
	{
		const float dx = k.x - x, dy = k.y - y;
		if (dx * dx + dy * dy > (r + k.r) * (r + k.r)) { continue; }
		const float a = std::max(0.f, std::fabs(dx * u.x + dy * u.y) - hx), b = std::max(0.f, std::fabs(dx * v.x + dy * v.y) - hy);
		if (a * a + b * b < k.r * k.r) { return false; }
	}
	for (const Plan& p : built)
	{
		const float dx = p.x - x, dy = p.y - y, reach = r + std::sqrt(p.hx * p.hx + p.hy * p.hy) + gap;
		if (dx * dx + dy * dy > reach * reach) { continue; }
		// Two rectangles are apart when one of their four axes says so.
		const Vec3 pu = YawDir(p.yaw), pv = YawRight(p.yaw);
		const auto Apart = [&](const Vec3& n) { const float d = std::fabs(dx * n.x + dy * n.y), mine = std::fabs(Dot(u, n)) * hx + std::fabs(Dot(v, n)) * hy, other = std::fabs(Dot(pu, n)) * p.hx + std::fabs(Dot(pv, n)) * p.hy; return d > mine + other + gap; };
		if (!Apart(u) && !Apart(v) && !Apart(pu) && !Apart(pv)) { return false; }
	}
	for (const float a : {-1.f, 0.f, 1.f}) { for (const float b : {-1.f, 0.f, 1.f}) { const float px = x + u.x * a * hx + v.x * b * hy, py = y + u.y * a * hx + v.y * b * hy; if (Laid(px, py) || FarHeight(px, py) < FarWater(px, py) + 0.4f) { return false; } } }
	return true;
}
bool FarField::Wild(float x, float y, float gap) const
{
	for (const Ring& k : keep) { const float dx = k.x - x, dy = k.y - y, r = k.r + gap; if (dx * dx + dy * dy < r * r) { return false; } }
	for (const Plan& p : built)
	{
		const float dx = x - p.x, dy = y - p.y; const Vec3 u = YawDir(p.yaw);
		const float a = std::max(0.f, std::fabs(dx * u.x + dy * u.y) - p.hx), b = std::max(0.f, std::fabs(-dx * u.y + dy * u.x) - p.hy);
		if (a * a + b * b < gap * gap) { return false; }
	}
	if (Laid(x, y)) { return false; }
	for (int i = 0; i < 4; ++i) { const Vec3 o = YawDir(90.f * static_cast<float>(i) + 20.f) * (gap + 1.f); if (Laid(x + o.x, y + o.y)) { return false; } }
	return FarHeight(x, y) > FarWater(x, y) + 0.35f;
}
int FarField::Raise(Piece p, float x, float y, float yaw, float hx, float hy, float size)
{
	float top = 0.f;
	Rough(x, y, yaw, hx, hy, &top);
	built.push_back({x, y, yaw, hx, hy});
	// On a hillside the floor is level with the highest corner, and the door may be left up in the air. Stone steps go down from it.
	const Vec3 out = YawDir(yaw);
	float run = 1.f, drop = 0.f;
	for (int i = 0; i < 4; ++i) { drop = top - FarHeight(x + out.x * (hx + run), y + out.y * (hx + run)); run = std::max(1.f, drop * 1.3f); }
	if (drop > 0.7f && p != Piece::ArchiveTower && p != Piece::LakeHouse)
	{
		const float s = run / 8.2f, far = hx - 0.1f + 4.f * s;
		w.PutAt(Piece::Stairs, Vec3(x + out.x * far, y + out.y * far, top - 4.04f * drop / 4.f) * kM, Wrap180(yaw + 180.f), {s, p == Piece::Archive ? 0.75f : 0.45f, drop / 4.f});
		built.push_back({x + out.x * far, y + out.y * far, yaw, run * 0.5f, 1.6f});
	}
	return Put(p, x, y, yaw, top - FarHeight(x, y), size);
}
int FarField::Row(const Vec2& a, const Vec2& b, float side, float from, float gap, const std::function<House(Rng&)>& pick)
{
	const float len = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y)), dx = (b.x - a.x) / len, dy = (b.y - a.y) / len;
	const float ox = -dy * side, oy = dx * side, yaw = std::atan2(-oy, -ox) / kDeg;
	int n = 0;
	House h = pick(rng);
	for (float t = h.hy; t < len - h.hy;)
	{
		// Find where the street ends and the ground settles.
		const float x = a.x + dx * t, y = a.y + dy * t;
		float d = from; bool found = false;
		for (; d < from + 11.f && !found; d += 0.8f) { const float px = x + ox * d, py = y + oy * d; found = !Laid(px, py) && std::fabs(FarHeight(px, py) - FarHeight(px + ox * 1.6f, py + oy * 1.6f)) < settle; }
		const float back = d + h.hx + rng.R(0.2f, 1.1f), cx = x + ox * back, cy = y + oy * back;
		if (found && Fits(cx, cy, yaw, h.hx, h.hy, gap * 0.5f) && Rough(cx, cy, yaw, h.hx, h.hy) < steep)
		{
			// An empty lot is `Piece::Count`: nothing goes there.
			if (h.piece != Piece::Count) { Raise(h.piece, cx, cy, yaw + rng.R(-1.5f, 1.5f), h.hx, h.hy, h.size); ++n; }
			t += h.hy + gap * rng.R(0.6f, 1.6f);
			h = pick(rng);
			t += h.hy;
		}
		else { t += 2.5f; }
	}
	return n;
}
void FarField::Grow(float x0, float x1, float y0, float y1, float apart, float thin, uint32_t seed, const std::function<bool(float, float, float)>& at)
{
	Rng r(seed);
	for (float gx = x0; gx < x1; gx += apart)
	{
		for (float gy = y0; gy < y1; gy += apart)
		{
			const float x = gx + r.F() * apart, y = gy + r.F() * apart, luck = r.F();
			const float dense = Fbm(x * 0.011f, y * 0.011f, 3, seed);
			if (dense < thin || luck > 0.25f + 5.f * (dense - thin) || FarRegion(x, y) != region) { continue; }
			at(x, y, luck);
		}
	}
}
float FarField::ToRoad(float x, float y) const
{
	const Vec3 p(x * kM, y * kM, 0.f);
	Vec3 near_ = p + Vec3(100.f, 0.f, 0.f); float best = 1e12f;
	for (const std::vector<Vec3>& r : w.roads) { for (size_t i = 0; i + 1 < r.size(); ++i) { if (std::fabs(r[i].x - p.x) > 60000.f || std::fabs(r[i].y - p.y) > 60000.f) { continue; } Vec3 a, b; const float d = SegSeg(p, p, Flat(r[i]), Flat(r[i + 1]), a, b); if (d < best) { best = d; near_ = b; } } }
	return DirYaw(near_ - p);
}

const FarPlot& FarField::PlotAt(const char* id) { for (int i = 0; i < kFarPlots; ++i) { if (!std::strcmp(Plot(i).id, id)) { return Plot(i); } } return Plot(0); }
void FarField::Travel(const char* id, const char* name, const char* plot)
{
	const FarPlot& p = PlotAt(plot);
	w.PutAt(Piece::Shrine, p.pos, p.yaw);
	w.AddThing(ThingKind::Shrine, id, name, region, p.pos + Vec3(0.f, 0.f, 44.f), p.yaw).reach = 340.f;
	const Vec3 aside = p.pos + YawDir(p.yaw + 100.f) * 620.f;
	w.AddThing(ThingKind::Relic, std::string(id) + "-dummy", "Practice target", region, OnLand(aside.x / kM, aside.y / kM), p.yaw, "dummy").reach = 0.f;
}
void FarField::Bell(const char* id, const char* name, const char* plot)
{
	const FarPlot& p = PlotAt(plot);
	w.PutAt(Piece::RegionBell, p.pos);
	w.AddThing(ThingKind::RegionBell, id, name, region, p.pos + Vec3(0.f, 0.f, 40.f)).reach = 460.f;
}
void FarField::Look(const char* id, const char* name, const Vec3& at, bool platform)
{
	if (platform) { w.PutAt(Piece::Lookout, at); }
	w.AddThing(ThingKind::Lookout, id, name, region, at + Vec3(0.f, 0.f, platform ? 20.f : 0.f)).reach = 300.f;
}
void FarField::Hidden(const Vec3& at, const char* where)
{
	w.PutAt(Piece::HiddenShrine, at, rng.R(0.f, 360.f));
	w.AddThing(ThingKind::HiddenShrine, std::string("hidden-") + tag + "-" + std::to_string(++shrines), "Hidden shrine", region, at, 0.f, where);
	keep.push_back({at.x / kM, at.y / kM, 2.4f});
}
/** People about their work, each up and down a line of their own. The ones with something to say come later. */
void FarField::Folk(const char* const (&names)[3], const float (&way)[8][4])
{
	for (int i = 0; i < 8; ++i)
	{
		char id[32];
		std::snprintf(id, sizeof(id), "%s-folk-%02d", tag, i);
		const Vec3 a = OnLand(way[i][0], way[i][1]), b = OnLand(way[i][2], way[i][3]);
		Thing& t = w.AddThing(ThingKind::Resident, id, names[i % 3], region, a, DirYaw(b - a));
		t.look = 1 + (i + 1) % 4; t.path = {a, b};
	}
}
void FarField::Trial(const char* id, const char* name, float x, float y, const char* rule)
{
	w.Put(Piece::Column, x, y, 0.f, 0.f, {0.4f, 0.4f, 0.25f});
	w.AddThing(ThingKind::TrialStone, id, name, region, OnLand(x + 1.2f, y), 0.f, rule);
	keep.push_back({x, y, 9.f});
}

namespace
{
const SiteSpot& SpotAt(const char* id) { for (int i = kShoreSpots; i < kSpots; ++i) { if (!std::strcmp(Spot(i).id, id)) { return Spot(i); } } return Spot(0); }
int SpotIndex(const SiteSpot& s) { int i = 0; while (i < kSpots - 1 && &Spot(i) != &s) { ++i; } return i; }
}
FarCamp::FarCamp(FarField& field, const char* id) : f(field), spot(SpotAt(id))
{
	const Lane l = SpotLane(SpotIndex(spot));
	const Vec3 mid = OnLand(spot.x, spot.y);
	yaw = DirYaw(l.from - mid);
	o.id = spot.id; o.name = spot.name; o.region = spot.region; o.size = spot.size; o.story = spot.story;
	o.pos = mid; o.radius = (SpotRadius(spot.size) + 16.f) * kM;
}
void FarCamp::Line(Piece p, const Vec2& a, const Vec2& b, float step)
{
	const float len = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y)), turn = std::atan2(b.y - a.y, b.x - a.x) / kDeg - 90.f;
	const int n = std::max(1, static_cast<int>(std::lround(len / step)));
	for (int i = 0; i < n; ++i) { const float k = (static_cast<float>(i) + 0.5f) / static_cast<float>(n); Put(p, Lerp(a.x, b.x, k), Lerp(a.y, b.y, k), turn); }
}
void FarCamp::Walk(Foe foe, std::initializer_list<Vec2> way, Role role, float aside)
{
	std::vector<Vec3> beat;
	for (const Vec2& p : way) { beat.push_back(At(p.x + aside, p.y + aside)); }
	const Vec3 at = beat[0];
	const float faces = beat.size() > 1 ? DirYaw(beat[1] - at) - yaw : 0.f;
	Man(foe, role, at, faces, std::move(beat));
}
void FarCamp::Store(float fw, float r, float turn, Foe a, Foe b)
{
	Put(Piece::Armory, fw, r, turn);
	const float c = std::cos(turn * kDeg), s = std::sin(turn * kDeg);
	o.chest = At(fw - 1.5f * c, r - 1.5f * s, 0.12f); o.chestYaw = Wrap180(yaw + turn);
	for (const float side : {-3.2f, 3.2f}) { Stand(side < 0.f ? a : b, fw + 6.f * c - side * s, r + 6.f * s + side * c, turn, side < 0.f ? Role::Watch : Role::Shield); }
}
void FarCamp::Alarm(float fw, float r, float runF, float runR, float turn)
{
	Put(Piece::BellFrame, fw, r, turn);
	const Vec3 at = At(fw, r), out = YawDir(yaw + turn) * 220.f;
	o.bell = at; o.rope = OnLand((at.x + out.x) / kM, (at.y + out.y) / kM);
	Stand(plain, runF, runR, 0.f, Role::Runner);
}
void FarCamp::Done(const char* trader, const Vec2& smithAt, const char* smith, const Vec2& guest, const char* said, std::initializer_list<Vec2> gate)
{
	// Help comes from sixty metres up the road, on whichever side the road goes on, then in by the gate.
	const Vec3 from = SpotLane(SpotIndex(spot)).from;
	const std::vector<Vec3>* line = nullptr;
	Vec3 near_ = from; size_t leg = 0; float best = 1e12f;
	for (const std::vector<Vec3>& road : f.w.roads) { for (size_t k = 0; k + 1 < road.size(); ++k) { Vec3 a, b; const float d = SegSeg(Flat(from), Flat(from), Flat(road[k]), Flat(road[k + 1]), a, b); if (d < best) { best = d; near_ = b; leg = k; line = &road; } } }
	Vec3 start = near_;
	for (const bool ahead : {true, false})
	{
		float left = 60.f * kM;
		Vec3 p = near_;
		for (size_t n = ahead ? leg + 1 : leg; line && left > 0.f; ahead ? ++n : --n)
		{
			const Vec3 to = (*line)[n]; const float d = Dist2D(p, to);
			if (d >= left) { p = Mix(p, to, left / d); left = 0.f; break; }
			p = to; left -= d;
			if ((ahead && n + 1 >= line->size()) || (!ahead && n == 0)) { break; }
		}
		if (Dist2D(p, near_) > Dist2D(start, near_) + 100.f) { start = p; }
	}
	o.road = {OnLand(start.x / kM, start.y / kM), OnLand(near_.x / kM, near_.y / kM)};
	for (const Vec2& p : gate) { o.road.push_back(At(p.x, p.y)); }
	o.road.push_back(o.stand);
	const auto Folk = [this](const char* id, const char* name, const Vec3& at, float faces, int look, const char* text) { Thing& t = f.w.AddThing(ThingKind::Resident, "freed-" + o.id + "-" + id, name, o.region, at, faces, text); t.look = look; t.camp = static_cast<int>(f.w.outposts.size()); };
	const int i = SpotIndex(spot);
	Folk("trader", spot.trader, o.stand + YawDir(o.standYaw) * -160.f, o.standYaw, 2 + i % 4, trader);
	Folk("smith", spot.smith, At(smithAt.x, smithAt.y), o.chestYaw, 1 + i % 5, smith);
	Folk("guest", "Traveler", At(guest.x, guest.y), 40.f * static_cast<float>(i), 1 + (i + 2) % 5, said);
	f.w.outposts.push_back(std::move(o));
}
} // namespace ab
