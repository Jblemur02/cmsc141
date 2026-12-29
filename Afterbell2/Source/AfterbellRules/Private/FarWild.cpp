#include "FarLand.h"
#include "Sites.h"
#include "ab/FarPlan.h"

// Reed beds. They are real pieces and not dressing, because somebody who crouches in one is out of sight.
namespace ab
{
namespace
{
struct Marsh { Region region; float x0, x1, y0, y1, water, low, high, thin; uint32_t seed; }; // metres; reeds stand from `low` to `high` over the water
constexpr Marsh kMarshes[] = {{Region::ReedDelta, -520.f, 780.f, 2300.f, 3240.f, 0.f, -0.42f, 0.95f, 0.555f, 811u}, {Region::StillwaterReach, -480.f, 860.f, 4900.f, 6060.f, 28.f, -0.40f, 0.70f, 0.50f, 812u}};
constexpr float kApart = 4.6f;

bool Taken(float x, float y)
{
	const Vec3 at(x * kM, y * kM, 0.f);
	for (int i = 0; i < kFarPlots; ++i) { if (Dist2D(Plot(i).pos, at) < Plot(i).radius + 300.f) { return true; } }
	for (int i = kShoreSpots; i < kSpots; ++i) { if (std::hypot(Spot(i).x - x, Spot(i).y - y) < 1.2f * SpotRadius(Spot(i).size) + 3.f) { return true; } }
	return FarTread(x, y, 0.5f) != Mat::Count;
}
/** Whether something was built over this spot. Nobody has reeds in the parlour. */
bool Built(const std::vector<Placement>& items, const std::vector<size_t>& near_, float x, float y)
{
	for (const size_t k : near_)
	{
		const Placement& i = items[k];
		const Vec3 d = Vec3(x * kM, y * kM, 0.f) - Flat(i.pos);
		if (std::fabs(d.x) > 2400.f || std::fabs(d.y) > 2400.f) { continue; }
		const KitMesh& m = GetPiece(i.piece);
		const float u = Dot(d, YawDir(i.yaw)) / i.scale.x, v = Dot(d, YawRight(i.yaw)) / i.scale.y;
		if (u > m.lo.x - 40.f && u < m.hi.x + 40.f && v > m.lo.y - 40.f && v < m.hi.y + 40.f) { return true; }
	}
	return false;
}
} // namespace

void FarWild(World& w)
{
	for (const Marsh& m : kMarshes)
	{
		Rng r(m.seed);
		w.building = m.region;
		std::vector<size_t> houses;
		for (size_t i = 0; i < w.items.size(); ++i) { if (w.items[i].region == m.region && w.items[i].piece != Piece::Reeds && !GetPiece(w.items[i].piece).solids.empty()) { houses.push_back(i); } }
		for (float x0 = m.x0; x0 < m.x1; x0 += kApart)
		{
			for (float y0 = m.y0; y0 < m.y1; y0 += kApart)
			{
				const float x = x0 + r.F() * kApart, y = y0 + r.F() * kApart, yaw = r.R(0.f, 360.f), size = r.R(0.85f, 1.2f), luck = r.F();
				// Beds with clear water between them, thinner towards their edges.
				const float bed = Fbm(x * 0.021f, y * 0.021f, 3, m.seed);
				if (bed < m.thin || luck > 0.35f + 8.f * (bed - m.thin)) { continue; }
				const Lie l = FarLie(x, y);
				if (l.h < m.water + m.low || l.h > m.water + m.high || std::fabs(l.water - m.water) > 0.1f || Taken(x, y) || Built(w.items, houses, x, y)) { continue; }
				w.Put(Piece::Reeds, x, y, yaw, 0.f, {size, size, size});
			}
		}
	}
	w.building = Region::Crownreach;
}
} // namespace ab
