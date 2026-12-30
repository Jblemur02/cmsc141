// The small things on the ground keep out of floors, off roads and out of the places where people walk and fight.
#include "check.h"
#include "../../Source/AfterbellRules/Private/Sites.h"
#include "ab/FarPlan.h"
#include "ab/World.h"
#include <cstdlib>
#include <map>
#include <string>
using namespace ab;

namespace
{
/** How far a floor of this kind lies over a point on the ground, in centimetres: 0 when there is none within half a metre. */
float Cover(const Placement& p, const Vec3& at)
{
	const KitMesh& k = GetPiece(p.piece);
	const Vec3 d = at - p.pos;
	const Vec3 q(Dot(d, YawDir(p.yaw)) / p.scale.x, Dot(d, YawRight(p.yaw)) / p.scale.y, d.z / p.scale.z);
	float top = 0.f;
	for (const MeshPart& m : k.parts)
	{
		for (size_t t = 0; t + 2 < m.idx.size(); t += 3)
		{
			const Vec3 &a = m.pos[m.idx[t]], &b = m.pos[m.idx[t + 1]], &c = m.pos[m.idx[t + 2]];
			if (m.nrm[m.idx[t]].z < 0.9f) { continue; }
			const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
			if (std::fabs(area) < 1e-3f) { continue; }
			const float u = ((q.x - a.x) * (c.y - a.y) - (q.y - a.y) * (c.x - a.x)) / area, v = ((b.x - a.x) * (q.y - a.y) - (b.y - a.y) * (q.x - a.x)) / area;
			if (u < 0.f || v < 0.f || u + v > 1.f) { continue; }
			const float z = (a.z + (b.z - a.z) * u + (c.z - a.z) * v - q.z) * p.scale.z;
			if (z < 50.f) { top = std::max(top, z); }
		}
	}
	return top;
}
} // namespace

int main()
{
	World w;
	w.Build(); w.BuildSolids();
	std::vector<Placement> lies;
	const auto Lay = [&](const Vec3& lo, const Vec3& hi)
	{
		lies.clear();
		for (int x = static_cast<int>(std::floor(lo.x / kDress)); x <= static_cast<int>(std::floor(hi.x / kDress)); ++x) { for (int y = static_cast<int>(std::floor(lo.y / kDress)); y <= static_cast<int>(std::floor(hi.y / kDress)); ++y) { w.Dress(x, y, lies); } }
	};
	const auto Rubbish = [](Piece p) { return p != Piece::Gravel && p != Piece::LooseSlab; };

	// Nothing comes up through a floor, on either shore. The rim of a round floor may brush the grass beside it.
	int floors = 0, under = 0, seen = 0;
	std::map<std::string, int> where;
	for (const Placement& p : w.items)
	{
		const bool floor = p.piece == Piece::ArenaStone || p.piece == Piece::ArenaDeck || p.piece == Piece::MirrorFloor || p.piece == Piece::Armory || p.piece == Piece::FlatRoofHall || p.piece == Piece::HouseLow || p.piece == Piece::TeaHouse || p.piece == Piece::Boardwalk;
		if (!floor) { continue; }
		++floors;
		const KitMesh& k = GetPiece(p.piece);
		const float reach = std::max({-k.lo.x, k.hi.x, -k.lo.y, k.hi.y}) * std::max(p.scale.x, p.scale.y);
		Lay(p.pos - Vec3(reach, reach, 0.f), p.pos + Vec3(reach, reach, 0.f));
		int in = 0;
		for (const Placement& d : lies) { ++seen; in += Cover(p, d.pos) > 1.f ? 1 : 0; }
		under += in;
		if (in > 0) { where[std::string(k.id) + (p.pos.y > kFarShore ? " beyond the strait" : "")] += in; }
	}
	for (const auto& e : where) { std::printf("  %s: %d\n", e.first.c_str(), e.second); }
	CHECKM(floors > 250 && under * 500 < seen, "%d floors, %d of %d things come through one", floors, under, seen);

	// Beyond the strait the roads and the crossings carry no grass, no weeds and no rubbish, and neither do the arenas and the yards of the garrisons.
	const auto Clean = [&](const std::string& name, const Vec3& a, const Vec3& b, float half)
	{
		const Vec3 g(half, half, 0.f);
		Lay(Vec3(std::min(a.x, b.x), std::min(a.y, b.y), 0.f) - g, Vec3(std::max(a.x, b.x), std::max(a.y, b.y), 0.f) + g);
		int bad = 0;
		Vec3 at, p, q;
		for (const Placement& d : lies) { if (Rubbish(d.piece) && SegSeg(Flat(d.pos), Flat(d.pos), Flat(a), Flat(b), p, q) < half) { ++bad; at = d.pos; } }
		CHECKM(bad == 0, "%d tufts and scraps on %s, one at (%.1f, %.1f) m", bad, name.c_str(), at.x / kM, at.y / kM);
		return static_cast<int>(lies.size());
	};
	int looked = 0;
	for (size_t k = 0; k < w.roads.size(); ++k) { if (w.roads[k][0].y > kFarShore) { for (size_t i = 0; i + 1 < w.roads[k].size(); ++i) { looked += Clean("road " + std::to_string(k), w.roads[k][i], w.roads[k][i + 1], 180.f); } } }
	CHECKM(looked > 100000, "%d things near the roads", looked);
	for (int i = 0; i < kFarPlots; ++i) { const FarPlot& p = Plot(i); if (p.kind == PlotKind::Arena) { Clean(p.name, p.pos, p.pos, p.radius - 520.f); } }
	int yards = 0;
	for (const Outpost& o : w.outposts) { if (o.pos.y > kFarShore) { ++yards; Clean(o.name, o.pos, o.pos, SpotRadius(o.size) * kM - 520.f); } }
	CHECKM(yards >= 20, "%d garrisons", yards);
	// In the open middle of a paved court only loose stones lie about. What the wind brings gathers along the walls.
	int paved = 0, middle = 0;
	for (const Outpost& o : w.outposts)
	{
		if (o.pos.y < kFarShore) { continue; }
		const float r = SpotRadius(o.size) * kM + 6000.f;
		Lay(o.pos - Vec3(r, r, 0.f), o.pos + Vec3(r, r, 0.f));
		for (const Placement& d : lies)
		{
			const float slope = Norm({w.MeshHeight(d.pos.x - 100.f, d.pos.y) - w.MeshHeight(d.pos.x + 100.f, d.pos.y), w.MeshHeight(d.pos.x, d.pos.y - 100.f) - w.MeshHeight(d.pos.x, d.pos.y + 100.f), 200.f}).z;
			if (World::GroundMat(d.pos.x, d.pos.y, d.pos.z, slope) != Mat::Cobble) { continue; }
			++paved; middle += Rubbish(d.piece) && w.Free(d.pos + Vec3(0.f, 0.f, 16.f), 85.f, 170.f) ? 1 : 0;
		}
	}
	CHECKM(paved > 40 && middle == 0, "%d things on paved courts, %d tufts and scraps in the middle of them", paved, middle);
	// And yet the wild land beside them is not bare.
	Lay(PlotOf(Boss::KeeperOfFares).pos - Vec3(30000.f, 30000.f, 0.f), PlotOf(Boss::KeeperOfFares).pos + Vec3(30000.f, 30000.f, 0.f));
	int tufts = 0;
	for (const Placement& d : lies) { tufts += d.piece == Piece::GrassTuft ? 1 : 0; }
	CHECKM(tufts > 8000, "%d tufts of grass in Stillwater", tufts);
	return Done("litter");
}
