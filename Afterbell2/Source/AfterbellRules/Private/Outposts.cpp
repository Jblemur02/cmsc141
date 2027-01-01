#include "ab/World.h"
#include "Sites.h"
#include <algorithm>

// Guarded sites. Lantern Quay is laid out by hand, because it teaches the rest.
namespace ab
{
namespace
{
/** Puts one site together. Offsets are metres in the site's own frame: forward, then right. */
struct Site
{
	World& w;
	Outpost o;
	float x = 0.f, y = 0.f, yaw = 0.f, flip = 1.f;

	Vec3 At(float f, float r, float lift = 0.f) const
	{
		const Vec3 p = YawDir(yaw) * f + YawRight(yaw) * (r * flip);
		return OnLand(x + p.x, y + p.y, lift);
	}
	float Face(float turn) const { return Wrap180(yaw + turn * flip); }
	int Put(Piece p, float f, float r, float turn = 0.f, float lift = 0.f)
	{
		const Vec3 a = At(f, r);
		return w.Put(p, a.x / kM, a.y / kM, Face(turn), lift);
	}
	/** Pieces that run along their own right side, end to end from one point to another. */
	void Line(Piece p, float f0, float r0, float f1, float r1, float step)
	{
		const float len = std::sqrt((f1 - f0) * (f1 - f0) + (r1 - r0) * (r1 - r0));
		const int n = std::max(1, static_cast<int>(std::lround(len / step)));
		const float turn = std::atan2(r1 - r0, f1 - f0) / kDeg - 90.f;
		for (int i = 0; i < n; ++i) { const float k = (static_cast<float>(i) + 0.5f) / static_cast<float>(n); Put(p, Lerp(f0, f1, k), Lerp(r0, r1, k), turn); }
	}
	void Man(Foe foe, Role role, const Vec3& post, float faces, std::vector<Vec3> beat = {}) { o.guards.push_back({foe, role, post, faces, std::move(beat)}); }
	void Folk(const char* tag, const char* name, const Vec3& at, float faces, int look, const char* text)
	{
		Thing& t = w.AddThing(ThingKind::Resident, "freed-" + o.id + "-" + tag, name, o.region, at, faces, text);
		t.look = look; t.camp = static_cast<int>(w.outposts.size());
	}
	void Done() { w.outposts.push_back(std::move(o)); }

	// --- What every template shares ---------------------------------------------------------------------------------
	void Store(float f, float r, float turn)
	{
		Put(Piece::Armory, f, r, turn);
		const float a = turn * kDeg;
		o.chest = At(f - 1.5f * std::cos(a), r - 1.5f * std::sin(a), 0.12f); o.chestYaw = Face(turn);
		for (const float side : {-3.2f, 3.2f})
		{
			const Vec3 post = At(f + 6.f * std::cos(a) - side * std::sin(a), r + 6.f * std::sin(a) + side * std::cos(a));
			Man(side < 0.f ? Kind(0) : Kind(1), side < 0.f ? Role::Watch : Role::Shield, post, Face(turn));
		}
	}
	void Alarm(float f, float r, float runF, float runR)
	{
		Put(Piece::BellFrame, f, r);
		o.bell = At(f, r); o.rope = At(f + 2.2f, r);
		Man(Kind(0), Role::Runner, At(runF, runR), Face(0.f));
	}
	void Tower(float f, float r, float turn) { Put(Piece::WatchTower, f, r, turn); Man(Kind(2), Role::Archer, At(f, r) + Vec3(0.f, 0.f, 715.f), Face(0.f)); }
	std::vector<Vec3> Beat(std::initializer_list<Vec2> v, float aside = 0.f) const { std::vector<Vec3> b; for (const Vec2& p : v) { b.push_back(At(p.x + aside, p.y + aside)); } return b; }
	void Pair(std::initializer_list<Vec2> v) { for (const float side : {0.f, 1.3f}) { std::vector<Vec3> b = Beat(v, side); const Vec3 at = b[0]; Man(side > 0.f ? Kind(3) : Kind(0), Role::Watch, at, Face(0.f), std::move(b)); } }
	void Lead(std::initializer_list<Vec2> v) { std::vector<Vec3> b = Beat(v); const Vec3 at = b[0]; Man(Foe::Halberdier, Role::Captain, at, Face(0.f), std::move(b)); }
	void Cover(std::initializer_list<Vec2> v) { float t = 0.f; for (const Vec2& p : v) { Put(Piece::Reeds, p.x, p.y, t += 77.f); } }
	void Crates(std::initializer_list<Vec3> v) { for (const Vec3& p : v) { Put(Piece::CrateStack, p.x, p.y, p.z); } }
	Foe Kind(int slot) const
	{
		const Region r = o.region;
		if (slot == 1) { return Foe::Halberdier; }
		if (slot == 2) { return Foe::Slinger; }
		if (slot == 3) { return r == Region::AshSteps || r == Region::WhiteCrown ? Foe::Chanter : r == Region::HangingCourt ? Foe::Veiled : Foe::Watchman; }
		return r == Region::HangingCourt ? Foe::Halberdier : Foe::Watchman;
	}

	// --- The four sizes. The front looks at the road ----------------------------------------------------------------
	void Lookout()
	{
		Tower(3.f, -11.f, 90.f);
		Store(-13.f, 1.f, 0.f);
		Alarm(8.f, 11.f, 4.5f, 9.f);
		Crates({{9.f, -4.f, 15.f}, {0.f, 6.5f, -30.f}, {-6.f, -9.f, 50.f}, {13.f, 13.f, 5.f}});
		Put(Piece::CoveredCart, 14.f, 5.5f, 70.f);
		Line(Piece::Fence, -19.f, -9.f, -19.f, 9.f, 6.f); Line(Piece::Fence, -14.f, 18.f, 4.f, 18.f, 6.f); Line(Piece::Fence, -10.f, -18.f, -4.f, -18.f, 6.f);
		Put(Piece::Torch, 17.f, -5.5f); Put(Piece::Torch, -5.f, -5.f); Put(Piece::Torch, 4.f, 14.f);
		Cover({{20.f, -12.f}, {19.f, 13.f}, {-8.f, -20.f}, {-21.f, -4.f}, {-20.f, 13.f}, {1.f, 20.5f}, {-2.f, -14.5f}});
		for (const float side : {-3.f, 1.5f}) { Man(Kind(side < 0.f ? 0 : 1), Role::Watch, At(17.f, side), Face(0.f)); }
		{ std::vector<Vec3> b = Beat({{12.f, 1.f}, {1.f, 1.f}, {-5.f, 9.f}, {-15.f, 10.f}, {-5.f, 9.f}, {1.f, 1.f}}); const Vec3 at = b[0]; Man(Kind(3), Role::Watch, at, Face(0.f), std::move(b)); }
		Lead({{-4.f, -3.f}, {5.f, -4.f}, {5.f, 3.f}, {-4.f, 3.f}});
		o.spare = At(-17.5f, -5.5f, 0.05f); o.banner = At(11.f, -8.f); o.stand = At(4.f, 1.f);
	}
	void Supply()
	{
		Tower(13.f, -14.f, 90.f); Tower(-13.f, 16.f, 180.f);
		Store(-14.f, -5.f, 0.f);
		Alarm(4.f, 17.f, 0.f, 14.f);
		Crates({{10.f, -6.f, 10.f}, {2.f, -15.f, -20.f}, {-3.f, 8.f, 35.f}, {13.f, 12.f, 0.f}, {-6.f, -15.f, 80.f}, {-18.f, 5.f, 20.f}, {3.f, -8.5f, 60.f}});
		Put(Piece::CoveredCart, 16.f, 6.5f, 25.f); Put(Piece::CoveredCart, 5.f, 8.f, -60.f); Put(Piece::Cart, -1.f, -21.f, 100.f);
		Line(Piece::Fence, -23.f, -12.f, -23.f, 6.f, 6.f); Line(Piece::Fence, -10.f, 23.f, 14.f, 23.f, 6.f); Line(Piece::Fence, -14.f, -23.f, 10.f, -23.f, 6.f);
		Put(Piece::Torch, 21.f, -5.5f); Put(Piece::Torch, 21.f, 4.f); Put(Piece::Torch, -5.f, -9.f); Put(Piece::Torch, -8.f, 11.f);
		Cover({{24.f, -13.f}, {23.f, 14.f}, {-25.f, -6.f}, {-24.f, 11.f}, {4.f, -25.5f}, {2.f, 25.5f}, {-19.f, -13.f}, {-3.f, 19.f}});
		for (const float side : {-3.f, 1.5f}) { Man(Kind(side < 0.f ? 0 : 1), Role::Watch, At(21.f, side), Face(0.f)); }
		Pair({{15.f, 0.f}, {0.f, 2.f}, {-6.f, 2.f}, {0.f, 2.f}});
		{ std::vector<Vec3> b = Beat({{7.f, 1.f}, {7.f, -11.5f}, {-2.f, -11.5f}, {7.f, -11.5f}}); const Vec3 at = b[0]; Man(Kind(0), Role::Watch, at, Face(0.f), std::move(b)); }
		Man(Kind(1), Role::Shield, At(-9.f, 7.f), Face(20.f));
		Lead({{-5.f, -2.f}, {4.f, -3.f}, {4.f, 3.f}, {-5.f, 4.f}});
		o.spare = At(-20.5f, -8.f, 0.05f); o.banner = At(17.f, -8.5f); o.stand = At(1.f, 0.f);
	}
	void Checkpoint()
	{
		Line(Piece::Wall, 22.f, -23.f, 22.f, -6.f, 8.f); Line(Piece::Wall, 22.f, 6.f, 22.f, 23.f, 8.f);
		Line(Piece::Wall, -21.f, -23.f, -21.f, 7.f, 8.f); Line(Piece::Wall, -21.f, 15.f, -21.f, 23.f, 8.f);
		Line(Piece::Wall, -20.f, -23.f, 20.f, -23.f, 8.f); Line(Piece::Wall, -20.f, 23.f, 4.f, 23.f, 8.f); Line(Piece::Wall, 12.f, 23.f, 20.f, 23.f, 8.f);
		Tower(16.f, -16.f, 90.f); Tower(-14.f, 17.f, 180.f);
		Store(-14.f, -6.f, 0.f);
		Alarm(6.f, 16.f, 2.f, 13.f);
		Put(Piece::HouseLow, 1.f, -16.5f, 90.f);
		Crates({{12.f, -7.f, 15.f}, {13.f, 9.f, -20.f}, {-1.f, 4.5f, 40.f}, {-7.f, 10.f, 0.f}, {-17.f, 4.f, 70.f}, {17.f, 17.f, 30.f}});
		Put(Piece::CoveredCart, 26.f, 8.f, 15.f); Put(Piece::CoveredCart, -4.f, 19.f, 95.f);
		Put(Piece::Scaffold, -8.f, -25.f); Put(Piece::Torch, 24.f, -6.f); Put(Piece::Torch, 24.f, 6.f); Put(Piece::Torch, -8.f, -11.5f); Put(Piece::Torch, -19.f, 8.f);
		Cover({{28.f, -13.f}, {27.f, 16.f}, {-24.f, -9.f}, {-25.f, 5.f}, {-25.f, 18.f}, {5.f, -26.f}, {8.f, 26.f}, {-18.f, -14.f}, {10.f, 20.5f}});
		for (const float side : {-3.f, 3.f}) { Man(Kind(side < 0.f ? 0 : 1), Role::Watch, At(19.f, side), Face(0.f)); Man(Kind(0), Role::Watch, At(-18.f, 11.f + side * 0.6f), Face(180.f)); }
		Pair({{15.f, 1.f}, {3.f, 1.f}, {-5.f, 1.f}, {3.f, 1.f}}); Pair({{9.f, 5.f}, {2.f, 9.f}, {-11.f, 8.f}, {2.f, 9.f}});
		Man(Kind(1), Role::Shield, At(8.f, -3.f), Face(0.f));
		Man(Kind(3), Role::Watch, At(-6.f, 6.f), Face(-30.f));
		Lead({{-4.f, -3.f}, {6.f, -5.f}, {6.f, 3.f}, {-4.f, 1.f}});
		o.spare = At(-23.5f, -3.f, 0.05f); o.banner = At(24.5f, -8.f); o.stand = At(3.f, -5.f);
	}
	void Fortress()
	{
		{ const Vec3 a = At(28.f, 0.f); w.Put(Piece::GateArch, a.x / kM, a.y / kM, yaw, 0.f, {0.62f, 0.62f, 0.62f}); }
		for (const float side : {-1.f, 1.f}) { Line(Piece::Wall, 28.f, side * 10.4f, 28.f, side * 31.f, 8.f); }
		Line(Piece::Wall, -28.f, -31.f, 28.f, -31.f, 8.f); Line(Piece::Wall, -28.f, 31.f, -4.f, 31.f, 8.f); Line(Piece::Wall, 4.f, 31.f, 28.f, 31.f, 8.f);
		Line(Piece::Wall, -29.f, -31.f, -29.f, 9.f, 8.f); Line(Piece::Wall, -29.f, 17.f, -29.f, 31.f, 8.f);
		Tower(17.f, -22.f, 90.f); Tower(17.f, 22.f, -90.f); Tower(-21.f, 23.f, 180.f);
		Put(Piece::FlatRoofHall, -17.f, -2.f);
		Man(Kind(2), Role::Archer, At(-14.f, -4.f) + Vec3(0.f, 0.f, 520.f), Face(0.f));
		Store(1.f, -23.f, 90.f);
		Alarm(3.f, 21.f, -1.f, 18.f);
		Put(Piece::HouseLow, -13.f, -21.f, 90.f);
		Crates({{13.f, -9.f, 10.f}, {14.f, 10.f, -25.f}, {1.f, 9.f, 45.f}, {-5.f, -9.f, 0.f}, {-7.f, 14.f, 20.f}, {-24.f, 13.f, 80.f}, {9.f, 27.f, 15.f}, {21.f, -14.f, 50.f}});
		Put(Piece::CoveredCart, 6.f, 13.f, 30.f); Put(Piece::CoveredCart, 36.f, 12.f, 10.f); Put(Piece::CoveredCart, -10.f, 26.f, 90.f);
		Put(Piece::Scaffold, -2.f, -33.f); Put(Piece::Torch, 34.f, -7.f); Put(Piece::Torch, 34.f, 7.f); Put(Piece::Torch, -9.f, -9.f); Put(Piece::Torch, -9.f, 7.f); Put(Piece::Torch, 8.f, -17.f);
		Cover({{37.f, -14.f}, {35.f, 19.f}, {-33.f, -9.f}, {-33.f, 5.f}, {-33.f, 20.f}, {8.f, -34.f}, {-1.f, 34.f}, {-25.f, -12.f}, {-26.f, 6.f}, {21.f, 27.f}, {-3.f, 27.5f}});
		for (const float side : {-3.f, 3.f})
		{
			Man(Kind(side < 0.f ? 0 : 1), Role::Watch, At(35.5f, side * 1.3f), Face(0.f)); Man(Kind(0), Role::Watch, At(20.f, side * 1.6f), Face(0.f));
			Man(Kind(0), Role::Watch, At(-26.5f, 11.f + side * 0.7f), Face(180.f));
		}
		Pair({{15.f, 0.f}, {4.f, 0.f}, {-5.f, 0.f}, {4.f, 0.f}}); Pair({{9.f, -4.f}, {9.f, -13.f}, {-3.f, -13.f}, {9.f, -13.f}}); Pair({{9.f, 6.f}, {-3.f, 5.f}, {-10.f, 10.f}, {-3.f, 5.f}});
		Man(Kind(1), Role::Shield, At(-6.f, 4.f), Face(0.f)); Man(Foe::Bulwark, Role::Shield, At(3.f, -5.f), Face(0.f));
		Lead({{-6.f, -3.f}, {5.f, -8.f}, {10.f, 3.f}, {-3.f, 3.f}});
		o.spare = At(-31.5f, -3.f, 0.05f); o.banner = At(20.f, -11.f); o.stand = At(8.f, 0.f);
	}
	/** A few things that belong to the region and to nowhere else. */
	void Flavour(float k)
	{
		switch (o.region)
		{
		case Region::Crownreach: Put(Piece::Pots, 7.f * k, 7.f * k); Put(Piece::Sacks, -4.f * k, -6.f * k); Put(Piece::Pots, -1.f, 5.f * k); break;
		case Region::CedarVale: Put(Piece::DeadTree, 20.f * k, 21.f * k); Put(Piece::Sacks, 6.f * k, -5.f * k); Put(Piece::Torii, 31.f * k, 0.f); break;
		case Region::DrownedHarbor: Put(Piece::Barrel, 8.f * k, -6.f * k); Put(Piece::Barrel, 8.f * k + 0.9f, -6.f * k); Put(Piece::Sacks, 2.f, 5.f * k); break;
		case Region::AshSteps: Put(Piece::Chimney, -24.f * k, 21.f * k); Put(Piece::Brazier, 11.f * k, -1.f); Put(Piece::Sacks, 7.f * k, 6.f * k); break;
		case Region::WhiteCrown: Put(Piece::SnowDrift, 23.f * k, 19.f * k, 40.f); Put(Piece::SnowDrift, -23.f * k, -17.f * k, 110.f); Put(Piece::Boulder, 26.f * k, -19.f * k); break;
		default: Put(Piece::Column, 24.f * k, 19.f * k); Put(Piece::ArchRuin, -27.f * k, -15.f * k, 90.f); Put(Piece::Slab, 26.f * k, -14.f * k); break;
		}
	}
};
} // namespace

void World::BuildOutposts()
{
	outposts.clear();
	// One smith never left, so nobody has to win a quay before the first repair.
	AddThing(ThingKind::Resident, "smith-oru", "Smith Oru", Region::Crownreach, OnLand(-9.f, -112.f), 40.f, "Silver, salvage, and tell me who is after you. The last part changes how I set the rivets.").look = 3;
	{
		// Lantern Quay. North is forward and the river lies to the right.
		Site s{*this, {}, -150.f, 160.f, 0.f};
		Outpost& o = s.o;
		o.id = "lantern-quay"; o.name = "Lantern Quay"; o.region = Region::Crownreach; o.size = Camp::Lookout;
		o.story = "A ledger lies open on the crates. Every boat that left after the third bell is struck out, and the last name in it is your sister's.";
		o.pos = s.At(0.f, 0.f); o.radius = 58.f * kM;

		s.Put(Piece::Armory, -40.f, -6.f);
		o.chest = s.At(-41.5f, -6.f, 0.12f); o.chestYaw = 0.f;
		s.Put(Piece::BellFrame, 24.f, 3.f);
		o.bell = s.At(24.f, 3.f); o.rope = s.At(26.2f, 3.f);
		s.Put(Piece::WatchTower, -18.f, 7.f);
		s.Put(Piece::Scaffold, 7.f, -32.f);
		s.Put(Piece::CrateStack, -9.f, -9.f, 20.f); s.Put(Piece::CrateStack, 11.f, -7.f, -35.f); s.Put(Piece::CrateStack, 36.f, -2.f, 10.f); s.Put(Piece::CrateStack, -51.f, 4.f, 60.f);
		s.Put(Piece::CoveredCart, -24.f, -15.f, 78.f); s.Put(Piece::CoveredCart, 22.f, -14.f, 95.f);
		s.Put(Piece::Torch, -32.f, 2.f); s.Put(Piece::Torch, 18.f, -3.f);
		for (const Vec2& r : {Vec2{-13.f, 25.5f}, Vec2{-21.f, 26.5f}, Vec2{-32.f, 27.f}, Vec2{-34.5f, 26.f}, Vec2{-47.f, 27.f}, Vec2{21.f, 22.5f}, Vec2{23.5f, 22.f}, Vec2{33.f, 21.5f}, Vec2{39.5f, 21.8f}, Vec2{42.6f, 24.6f}, Vec2{58.f, 21.f}, Vec2{60.f, 20.f}}) { s.Put(Piece::Reeds, r.x, r.y, 47.f * r.x); }

		// The spare key lies in a boat between the piers.
		const Vec3 boat(-106.6f * kM, 188.2f * kM, 0.f);
		PutAt(Piece::Skiff, boat, 90.f);
		o.spare = boat + Vec3(0.f, -90.f, 22.f);
		o.banner = s.At(21.5f, -1.5f); o.bannerYaw = 0.f;
		o.road = {OnLand(-52.f, 146.f), OnLand(-80.f, 148.f), OnLand(-110.f, 150.f)};
		o.stand = s.At(1.f, -4.f); o.standYaw = 20.f;

		// The pair on the lower pier, an archer over the lane, the runner by his bell, two at the armory, the scout and the captain.
		const float pier = 190.f;
		for (const float side : {-1.2f, 1.2f})
		{
			const float px = (-102.f + side) * kM;
			s.Man(Foe::Watchman, Role::Watch, {px, 170.f * kM, pier}, 90.f, {{px, 169.f * kM, pier}, {px, 183.f * kM, pier}});
		}
		const Placement* roof = nullptr;
		for (const Placement& p : items) { if (p.piece == Piece::HouseLow && Dist2D(p.pos, {-172.f * kM, 125.f * kM, 0.f}) < 600.f) { roof = &p; } }
		s.Man(Foe::Slinger, Role::Archer, roof ? roof->pos + Vec3(0.f, 0.f, 740.f) : s.At(-18.f, 7.f, 7.2f), 70.f);
		s.Man(Foe::Watchman, Role::Runner, s.At(15.f, 1.f), 180.f);
		s.Man(Foe::Watchman, Role::Watch, s.At(-34.f, -9.2f), 0.f);
		s.Man(Foe::Halberdier, Role::Shield, s.At(-34.f, -2.8f), 0.f);
		s.Man(Foe::Watchman, Role::Watch, s.At(44.f, -12.f), 180.f, {s.At(44.f, -12.f), s.At(6.f, -16.f), s.At(-28.f, -11.f), s.At(-6.f, 11.f), s.At(38.f, 4.f)});
		s.Man(Foe::Halberdier, Role::Captain, s.At(-26.f, 5.f), 90.f, {s.At(-26.f, 3.f), s.At(-3.f, 5.f), s.At(-3.f, 15.f), s.At(-24.f, 13.f)});

		s.Folk("trader", "Quay trader", s.At(1.f, -5.6f), 0.f, 2, "The quay is ours again. Lamp oil, dried fish, news. The news is the cheap part.");
		s.Folk("ferrier", "Dockhand Kees", s.At(-1.f, 12.f), 90.f, 4, "Boats before noon, no questions after. Take the one with the green lantern if you are in a hurry.");
		s.Folk("smith", "Smith Anwei", s.At(-34.f, -5.f), 0.f, 1, "They left their whetstones. I left them an invoice. Bring me salvage and I will put it to use.");
		s.Done();
	}
	// The garrisons of the second shore have their ground and their roads, but nobody has laid them out yet.
	for (int i = 0; i < kShoreSpots; ++i)
	{
		const SiteSpot& spot = Spot(i);
		const Vec3 mid = OnLand(spot.x, spot.y);
		const float r = SpotRadius(spot.size);
		const Lane lane = SpotLane(i);
		// The front looks at the nearest road, and help comes along it.
		const std::vector<Vec3>* line = nullptr;
		Vec3 near_; size_t leg = 0; float best = 1e12f;
		for (const std::vector<Vec3>& road : roads)
		{
			for (size_t k = 0; k + 1 < road.size(); ++k) { Vec3 a, b; const float d = SegSeg(Flat(mid), Flat(mid), Flat(road[k]), Flat(road[k + 1]), a, b); if (d < best) { best = d; near_ = b; leg = k; line = &road; } }
		}
		Site s{*this, {}, spot.x, spot.y, DirYaw(near_ - mid)};
		s.flip = i % 2 ? -1.f : 1.f;
		Outpost& o = s.o;
		o.id = spot.id; o.name = spot.name; o.region = spot.region; o.size = spot.size; o.story = spot.story;
		o.pos = mid; o.radius = (r + 16.f) * kM;
		// Trees are felled round a garrison, and boulders are rolled away.
		items.erase(std::remove_if(items.begin(), items.end(), [&](const Placement& p)
		{
			const bool wild = p.piece == Piece::Cedar || p.piece == Piece::CedarSmall || p.piece == Piece::Maple || p.piece == Piece::DeadTree || p.piece == Piece::Rock || p.piece == Piece::Boulder || p.piece == Piece::SnowDrift || p.piece == Piece::LanternPost || p.piece == Piece::Fence;
			Vec3 a, b;
			return wild && (Dist2D(p.pos, mid) < (r + 4.f) * kM || SegSeg(Flat(p.pos), Flat(p.pos), Flat(lane.from), Flat(lane.to), a, b) < 5.5f * kM);
		}), items.end());
		float k = 1.f;
		switch (spot.size)
		{
		case Camp::Lookout: s.Lookout(); k = 0.8f; break;
		case Camp::Supply: s.Supply(); break;
		case Camp::Checkpoint: s.Checkpoint(); k = 1.15f; break;
		case Camp::Fortress: s.Fortress(); k = 1.45f; break;
		}
		s.Flavour(k);
		o.bannerYaw = s.Face(0.f); o.standYaw = s.Face(0.f);
		if (line)
		{
			// Sixty metres up the road, on whichever side the road goes on.
			Vec3 from = near_;
			for (const bool ahead : {true, false})
			{
				float left = 60.f * kM;
				Vec3 p = near_;
				for (size_t n = ahead ? leg + 1 : leg; left > 0.f; ahead ? ++n : --n)
				{
					const Vec3 to = (*line)[n]; const float d = Dist2D(p, to);
					if (d >= left) { p = Mix(p, to, left / d); left = 0.f; break; }
					p = to; left -= d;
					if ((ahead && n + 1 >= line->size()) || (!ahead && n == 0)) { break; }
				}
				if (Dist2D(p, near_) > Dist2D(from, near_) + 100.f) { from = p; }
			}
			o.road = {OnLand(from.x / kM, from.y / kM), OnLand(near_.x / kM, near_.y / kM), s.At(r * 0.95f, 0.f), s.At(r * 0.45f, 0.f), o.stand};
		}
		s.Folk("trader", spot.trader, o.stand + YawDir(o.standYaw) * -160.f, o.standYaw, 2 + i % 4, "They are gone, and the road is open. Take your time. Nobody here charges for sitting down.");
		s.Folk("smith", spot.smith, s.o.chest + YawDir(o.chestYaw) * 520.f, o.chestYaw, 1 + i % 5, "Good iron, badly kept. Bring me silver and salvage and I will put it right.");
		s.Folk("guest", "Traveler", s.At(6.f, i % 2 ? 2.f : 3.f), 40.f * static_cast<float>(i), 1 + (i + 2) % 5, "I walked round this place for a year. It is smaller than I thought.");
		s.Done();
	}
}
} // namespace ab
