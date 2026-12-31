#include "FarHands.h"

// The road between the shores: 43 spans from the Sculptor's yard to the first levee. He shut it with a gate, and three spans have fallen into the strait.
namespace ab
{
void FarCrossing(World& w)
{
	Settler s(w, Region::HangingCourt, 3301u);
	const auto Heading = [](int i) { return DirYaw(Crossing(std::min(i + 1, kCrossing - 1)).pos - Crossing(std::min(i, kCrossing - 2)).pos); };
	for (int i = 0; i < kCrossing; ++i)
	{
		const Vec3 a = Crossing(i).pos;
		w.building = World::RegionAt(a);
		const float turn = i ? Wrap180(Heading(i) - Heading(i - 1)) : 0.f, yaw = Heading(i) - turn * 0.5f;
		// Piers in lengths of 20 m, each a little stouter than the one above it.
		const float ground = std::max(FarHeight(a.x / kM, a.y / kM), -9.f) * kM;
		if (i && i < kCrossing - 2) { int n = 0; for (float z = a.z - 172.f; z > ground - 200.f; z -= 1960.f, ++n) { const float k = 1.f + 0.05f * static_cast<float>(n); s.PutAt(Piece::CrossingPier, {a.x, a.y, z}, yaw, {k, k, 1.f}); } }
		if (i && i < kCrossing - 1 && i % 2 == 0) { for (const float k : {-1.f, 1.f}) { s.PutAt(Piece::LanternPost, a + YawRight(yaw) * (k * 232.f), yaw + (k > 0.f ? -90.f : 90.f)); } }
		if (i + 1 == kCrossing) { continue; }
		if (Crossing(i).broken)
		{
			s.PutAt(Piece::CrossingStub, a, Heading(i)); s.PutAt(Piece::CrossingStump, Crossing(i + 1).pos, Heading(i) + 180.f);
			continue;
		}
		const Vec3 b = Crossing(i + 1).pos;
		s.PutAt(a.z - b.z > 400.f ? Piece::CrossingSlope : Piece::CrossingSpan, (a + b) * 0.5f, Heading(i), {Dist2D(a, b) / 4032.f, 1.f, 1.f});
	}
	// The gate stands on the third pier, in sight of the yard. Its two leaves are carved shut until he is beaten.
	{
		const Vec3 at = Crossing(3).pos;
		const float yaw = Heading(3);
		w.building = Region::HangingCourt;
		s.PutAt(Piece::CrossingGate, at, yaw);
		for (const float k : {-1.f, 1.f})
		{
			s.PutAt(Piece::CrossingLeaf, at + YawRight(yaw) * (k * 258.f), k > 0.f ? yaw + 180.f : yaw, {1.f, 1.f, 1.f}, Layer::CrossingShut);
			s.PutAt(Piece::CrossingLeaf, at + YawRight(yaw) * (k * 240.f) + YawDir(yaw) * 60.f, yaw - 90.f, {1.f, 1.f, 1.f}, Layer::CrossingOpen);
		}
		s.land = Region::HangingCourt;
		s.Discovery("note-crossing-gate", "Chalk on the gate", at - YawDir(yaw) * 420.f + YawRight(yaw) * 190.f + Vec3(0.f, 0.f, 12.f), "Measured twice, cut once. Opens for nobody while I am standing. The last line has a small drawing of a chisel, smiling.");
	}
	// The break. Between the stubs hang the masons' cradles: one to jump down to and walk a rope from, one that still runs, and two to jump between.
	w.building = s.land = Region::ReedDelta;
	const int k = 34;
	struct Hole { Vec3 up, low, dir; float yaw = 0.f; };
	const auto Gap = [](int i) { Hole g; const Vec3 a = Crossing(i).pos, b = Crossing(i + 1).pos; g.dir = Norm(Flat(b - a)); g.yaw = DirYaw(g.dir); g.up = a + g.dir * 1300.f - Vec3(0.f, 0.f, 284.f); g.low = b - g.dir * 1300.f + Vec3(0.f, 0.f, 284.f); return g; };
	const auto Cradle = [&](const Vec3& deck, float yaw, float top) { s.PutAt(Piece::LiftCar, deck, yaw); s.PutAt(Piece::LiftRope, {deck.x, deck.y, top}, 0.f, {1.f, 1.f, (top - deck.z - 500.f) / 1000.f}); };
	const auto Cable = [](const Vec3& up, const Vec3& low) { return (up.z + low.z) * 0.5f + 944.f; };
	{
		const Hole g = Gap(k);
		// Level with the lower stub, so the rope runs flat. Going back up, the broken end is rough enough to climb.
		const Vec3 car = {g.up.x + g.dir.x * 250.f, g.up.y + g.dir.y * 250.f, g.low.z - 6.f};
		Cradle(car, g.yaw, Cable(g.up, g.low));
		const Vec3 from = car + g.dir * 215.f, to = g.low + g.dir * 20.f;
		s.PutAt(Piece::Rope, {(from.x + to.x) * 0.5f, (from.y + to.y) * 0.5f, g.low.z + 4.f}, g.yaw, {Dist2D(from, to) / 2000.f, 1.f, 1.f});
	}
	{
		const Hole g = Gap(k + 1);
		Carrier c;
		c.id = "cradle-crossing"; c.name = "Masons' cradle"; c.region = Region::ReedDelta; c.car = Piece::LiftCar;
		c.path = {g.up + g.dir * 226.f, g.low - g.dir * 226.f}; c.yaw = g.yaw; c.speed = 170.f; c.half = {220.f, 200.f, 0.f}; c.rope = Cable(g.up, g.low);
		w.carriers.push_back(c);
	}
	{
		const Hole g = Gap(k + 2);
		Cradle(g.up + g.dir * 262.f - Vec3(0.f, 0.f, 110.f), g.yaw, Cable(g.up, g.low));
		Cradle(g.low - g.dir * 400.f - Vec3(0.f, 0.f, -90.f), g.yaw, Cable(g.up, g.low));
	}
	// Lit bells for whoever has the hook.
	for (int i = k; i <= k + 3; ++i) { const Vec3 a = Crossing(i).pos + Vec3(0.f, 0.f, 620.f); s.PutAt(Piece::BellAnchor, a); w.anchors.push_back(a); }
	{
		const Vec3 a = Crossing(k + 1).pos, side = YawRight(Heading(k + 1));
		s.Hidden(a + side * 170.f, "On a pier of the broken crossing, with the sea on both sides");
		s.Discovery("note-crossing", "Tally board of the crossing", Crossing(k + 2).pos - side * 180.f + Vec3(0.f, 0.f, 10.f), "Masons paid: 41. Masons owed: 41. Spans owed: 3. Below it, in another hand: come and collect.");
	}
	s.FightAt("crossing-watch", "Watch on the crossing", (Crossing(22).pos + Crossing(23).pos) * 0.5f, {Foe::Halberdier, Foe::Slinger, Foe::Slinger}, 18.f);
	s.FightAt("crossing-end", "Toll takers", (Crossing(39).pos + Crossing(40).pos) * 0.5f, {Foe::Bulwark, Foe::Halberdier, Foe::Hound}, 18.f);
	Route r{"broken-crossing", "The Broken Crossing", {}};
	for (int i = k - 1; i <= k + 4; ++i) { r.way.push_back(Crossing(i).pos); }
	w.routes.push_back(r);
}
} // namespace ab
