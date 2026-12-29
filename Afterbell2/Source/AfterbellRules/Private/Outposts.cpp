#include "ab/World.h"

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
	float x = 0.f, y = 0.f, yaw = 0.f;

	Vec3 At(float f, float r, float lift = 0.f) const
	{
		const Vec3 p = YawDir(yaw) * f + YawRight(yaw) * r;
		return OnLand(x + p.x, y + p.y, lift);
	}
	int Put(Piece p, float f, float r, float turn = 0.f, float lift = 0.f)
	{
		const Vec3 a = At(f, r);
		return w.Put(p, a.x / kM, a.y / kM, yaw + turn, lift);
	}
	void Man(Foe foe, Role role, const Vec3& post, float faces, std::vector<Vec3> beat = {}) { o.guards.push_back({foe, role, post, faces, std::move(beat)}); }
	void Folk(const char* tag, const char* name, const Vec3& at, float faces, int look, const char* text)
	{
		Thing& t = w.AddThing(ThingKind::Resident, "freed-" + o.id + "-" + tag, name, o.region, at, faces, text);
		t.look = look; t.camp = static_cast<int>(w.outposts.size());
	}
	void Done() { w.outposts.push_back(std::move(o)); }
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
		s.Folk("ferrier", "Dockhand Bo", s.At(-1.f, 12.f), 90.f, 4, "Boats before noon, no questions after. Take the one with the green lantern if you are in a hurry.");
		s.Folk("smith", "Smith Anwei", s.At(-34.f, -5.f), 0.f, 1, "They left their whetstones. I left them an invoice. Bring me salvage and I will put it to use.");
		s.Done();
	}
}
} // namespace ab
