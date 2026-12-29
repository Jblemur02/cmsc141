#include "FarHands.h"
#include <algorithm>

// The twelve garrisons of the Delta, the Expanse and the March. Each has a plan of its own, and three ways in that nobody watches at once.
namespace ab
{
namespace
{
/** Puts one garrison together. Offsets are metres in its own frame: forward, towards the road it watches, then right. */
struct Fort
{
	World& w;
	const SiteSpot& spot;
	int index;
	Outpost o;
	float yaw = 0.f;
	Foe plain = Foe::Watchman, heavy = Foe::Halberdier, odd = Foe::Veiled;

	Fort(World& world, const char* id) : w(world), spot(Named(id)), index(static_cast<int>(&spot - &Spot(0)))
	{
		const Vec3 mid = OnLand(spot.x, spot.y);
		yaw = DirYaw(SpotLane(index).from - mid);
		o.id = spot.id; o.name = spot.name; o.region = spot.region; o.size = spot.size; o.story = spot.story;
		o.pos = mid; o.radius = (SpotRadius(spot.size) + 16.f) * kM;
		if (o.region == Region::OchreExpanse) { odd = Foe::Chanter; }
		if (o.region == Region::BasaltMarch) { odd = Foe::Bulwark; }
	}
	static const SiteSpot& Named(const char* id) { for (int i = kShoreSpots; i < kSpots; ++i) { if (std::string(Spot(i).id) == id) { return Spot(i); } } return Spot(kShoreSpots); }

	Vec3 At(float f, float r, float lift = 0.f) const { const Vec3 p = YawDir(yaw) * f + YawRight(yaw) * r; return OnLand(spot.x + p.x, spot.y + p.y, lift); }
	int Put(Piece p, float f, float r, float turn = 0.f, float lift = 0.f, const Vec3& size = {1.f, 1.f, 1.f}) { return w.PutAt(p, At(f, r, lift), Wrap180(yaw + turn), size); }
	/** The top of something that stands already, at a point of its own floor plan. */
	Vec3 Top(int item, float x = 0.f, float y = 0.f) const
	{
		const Placement& i = w.items[static_cast<size_t>(item)];
		return i.pos + YawDir(i.yaw) * (x * kM * i.scale.x) + YawRight(i.yaw) * (y * kM * i.scale.y) + Vec3(0.f, 0.f, Settler::Topmost(i.piece, x * kM, y * kM) * i.scale.z + 2.f);
	}
	/** Pieces that run along their own right side, end to end. */
	void Line(Piece p, const Vec2& a, const Vec2& b, float step, float lift = 0.f, const Vec3& size = {1.f, 1.f, 1.f})
	{
		const float len = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y)), turn = std::atan2(b.y - a.y, b.x - a.x) / kDeg - 90.f;
		const int n = std::max(1, static_cast<int>(std::lround(len / step)));
		for (int i = 0; i < n; ++i) { const float k = (static_cast<float>(i) + 0.5f) / static_cast<float>(n); Put(p, Lerp(a.x, b.x, k), Lerp(a.y, b.y, k), turn, lift, size); }
	}
	void Man(Foe foe, Role role, const Vec3& post, float faces, std::vector<Vec3> beat = {}) { o.guards.push_back({foe, role, post, Wrap180(yaw + faces), std::move(beat)}); }
	void Stand(Foe foe, float f, float r, float faces, Role role = Role::Watch) { Man(foe, role, At(f, r), faces); }
	void Walk(Foe foe, std::initializer_list<Vec2> way, Role role = Role::Watch, float aside = 0.f)
	{
		std::vector<Vec3> beat;
		for (const Vec2& p : way) { beat.push_back(At(p.x + aside, p.y + aside)); }
		const Vec3 at = beat[0];
		const float faces = DirYaw(beat[1] - at) - yaw;
		Man(foe, role, at, faces, std::move(beat));
	}
	void Pair(std::initializer_list<Vec2> way, bool strange = false) { Walk(plain, way); Walk(strange ? odd : plain, way, Role::Watch, 1.3f); }
	void Lead(std::initializer_list<Vec2> way) { Walk(Foe::Halberdier, way, Role::Captain); }
	void Archer(const Vec3& post, float faces = 0.f) { Man(Foe::Slinger, Role::Archer, post, faces); }
	void Tower(float f, float r, float turn, float faces = 0.f) { Put(Piece::WatchTower, f, r, turn); Archer(At(f, r) + Vec3(0.f, 0.f, 715.f), faces); }
	/** The strong room with its chest and two guards at the door. */
	void Store(float f, float r, float turn)
	{
		Put(Piece::Armory, f, r, turn);
		const float c = std::cos(turn * kDeg), s = std::sin(turn * kDeg);
		o.chest = At(f - 1.5f * c, r - 1.5f * s, 0.12f); o.chestYaw = Wrap180(yaw + turn);
		for (const float side : {-3.2f, 3.2f}) { Stand(side < 0.f ? plain : heavy, f + 6.f * c - side * s, r + 6.f * s + side * c, turn, side < 0.f ? Role::Watch : Role::Shield); }
	}
	/** The alarm bell, and the man who runs for it. */
	void Alarm(float f, float r, float runF, float runR, float turn = 0.f)
	{
		Put(Piece::BellFrame, f, r, turn);
		const Vec3 at = At(f, r), out = YawDir(yaw + turn) * 220.f;
		o.bell = at; o.rope = OnLand((at.x + out.x) / kM, (at.y + out.y) / kM);
		Stand(plain, runF, runR, 0.f, Role::Runner);
	}
	void Hide(std::initializer_list<Vec2> beds) { float t = 0.f; for (const Vec2& p : beds) { Put(Piece::Reeds, p.x, p.y, t += 77.f); } }
	void Crates(std::initializer_list<Vec3> v) { for (const Vec3& p : v) { Put(Piece::CrateStack, p.x, p.y, p.z); } }
	void Lights(std::initializer_list<Vec2> v) { for (const Vec2& p : v) { Put(Piece::Torch, p.x, p.y); } }
	void Banner(float f, float r) { o.banner = At(f, r); o.bannerYaw = yaw; }
	void Stall(float f, float r, float turn = 0.f) { o.stand = At(f, r); o.standYaw = Wrap180(yaw + turn); }

	/** The people who come once it is free, and the way help comes. `gate` are the points that lead in from the lane. */
	void Done(const char* trader, const char* smith, const Vec2& smithAt, const char* guest, const Vec2& guestAt, std::initializer_list<Vec2> gate)
	{
		// Help comes from sixty metres up the road, on whichever side the road goes on.
		const Vec3 from = SpotLane(index).from;
		const std::vector<Vec3>* line = nullptr;
		Vec3 near_ = from; size_t leg = 0; float best = 1e12f;
		for (const std::vector<Vec3>& road : w.roads) { for (size_t k = 0; k + 1 < road.size(); ++k) { Vec3 a, b; const float d = SegSeg(Flat(from), Flat(from), Flat(road[k]), Flat(road[k + 1]), a, b); if (d < best) { best = d; near_ = b; leg = k; line = &road; } } }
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
		const auto Folk = [this](const char* tag, const char* name, const Vec3& at, float faces, int look, const char* text)
		{
			Thing& t = w.AddThing(ThingKind::Resident, "freed-" + o.id + "-" + tag, name, o.region, at, faces, text);
			t.look = look; t.camp = static_cast<int>(w.outposts.size());
		};
		Folk("trader", spot.trader, o.stand + YawDir(o.standYaw) * -160.f, o.standYaw, 2 + index % 4, trader);
		Folk("smith", spot.smith, At(smithAt.x, smithAt.y), o.chestYaw, 1 + index % 5, smith);
		Folk("guest", "Traveler", At(guestAt.x, guestAt.y), 40.f * static_cast<float>(index), 1 + (index + 2) % 5, guest);
		w.outposts.push_back(std::move(o));
	}
};

// --- The Delta: racks, hulls and stilts, and water on three sides ----------------------------------------------------
void EelRack(World& w)
{
	// Lanes between drying racks. Whoever knows the lanes is out of sight all the way to the eel house.
	Fort c(w, "eel-rack");
	c.Put(Piece::StiltHouse, -10.f, -12.f);
	c.Store(-11.f, 10.f, -90.f);
	for (const Vec3& p : {Vec3(11.f, -7.f, 90.f), Vec3(12.f, 8.f, 90.f), Vec3(3.f, -11.f, 90.f), Vec3(4.f, 12.f, 90.f), Vec3(-1.f, -16.f, 0.f), Vec3(17.f, -15.f, 20.f), Vec3(-20.f, 0.f, 0.f)}) { c.Put(Piece::NetRack, p.x, p.y, p.z); }
	c.Tower(6.f, -17.5f, 90.f);
	c.Alarm(-1.f, 17.f, 0.5f, 13.5f, -90.f);
	c.Put(Piece::Skiff, 15.f, 16.f, 70.f, 0.3f); c.Put(Piece::Skiff, -19.f, -9.f, 100.f, 0.3f);
	c.Crates({{8.f, 4.f, 15.f}, {-3.f, -5.f, 50.f}, {-18.f, 14.f, 0.f}}); c.Put(Piece::Barrel, 7.f, -4.f); c.Put(Piece::Barrel, 7.8f, -4.4f); c.Put(Piece::Pots, -5.f, -6.6f, 30.f, 0.f, {1.5f, 1.5f, 1.5f}); c.Put(Piece::Willow, -20.f, -15.f, 40.f);
	c.Lights({{17.f, -4.5f}, {-2.f, 4.5f}, {-15.f, -5.f}});
	c.Hide({{20.f, -10.f}, {20.f, 11.f}, {9.f, 18.f}, {-7.f, 19.f}, {-20.f, 7.f}, {-22.f, -4.f}, {-4.f, -20.f}, {13.f, -19.f}, {0.f, -8.f}});
	c.Stand(c.plain, 17.f, -2.5f, 0.f); c.Stand(c.heavy, 17.f, 1.5f, 0.f);
	c.Walk(c.odd, {{13.f, 0.f}, {3.f, 0.f}, {-4.f, -2.f}, {-15.f, -3.f}, {-4.f, -2.f}, {3.f, 0.f}});
	c.Lead({{-3.f, 0.f}, {4.f, -4.f}, {7.f, 1.f}, {2.f, 6.f}});
	c.o.spare = c.At(-17.4f, -9.f, 0.5f); c.Banner(14.f, -3.f); c.Stall(3.f, 2.f);
	c.Done("Eels, smoked or angry. Tell them at the hall that Tamsin is open again, and that she has kept a list.", "Nets are iron too, if you look at the hooks. Put your blade there. Mind the bucket, it bites.", {-11.f, 4.f}, "I hid between the racks for a day. After an hour you stop smelling them. After two they start to smell you.", {7.f, -1.5f}, {{21.f, -0.5f}, {9.f, -0.5f}});
}
void DyeBarges(World& w)
{
	// Three hulls on the slip, high enough to walk behind, and a dye house without walls.
	Fort c(w, "dye-barges");
	c.Put(Piece::ReedHall, -13.f, 7.f);
	c.Put(Piece::MarketBarge, 9.f, -15.f, 97.f, 0.62f); c.Put(Piece::MarketBarge, 10.f, 15.f, 76.f, 0.62f); c.Put(Piece::MarketBarge, -4.f, -21.f, 8.f, 0.62f);
	for (const Vec3& p : {Vec3(9.f, -18.f, 0.f), Vec3(9.f, -12.f, 0.f), Vec3(9.f, 12.f, 0.f), Vec3(11.f, 18.f, 0.f), Vec3(-7.f, -21.4f, 90.f), Vec3(-1.f, -20.6f, 90.f)}) { c.Put(Piece::BeamPole, p.x, p.y, p.z + 180.f, 0.1f, {0.9f, 2.4f, 2.4f}); }
	c.Store(-17.5f, -12.f, 0.f);
	c.Tower(18.f, -8.f, 90.f); c.Tower(-3.f, 23.f, 180.f);
	c.Alarm(1.f, 13.f, -1.f, 10.5f);
	for (const Vec3& p : {Vec3(3.f, -7.f, 2.3f), Vec3(1.f, -9.f, 1.9f), Vec3(13.f, 6.f, 2.1f), Vec3(-5.f, 5.f, 1.7f), Vec3(-22.f, 3.f, 2.f)}) { c.Put(Piece::Pots, p.x, p.y, 57.f * p.x, 0.f, {p.z, p.z, p.z}); }
	c.Put(Piece::NetRack, 15.f, -5.5f, 0.f, 0.f, {1.f, 0.55f, 1.f}); c.Put(Piece::NetRack, -22.f, -2.f);
	c.Crates({{14.f, 9.f, 10.f}, {-6.f, -8.f, -20.f}, {-19.f, 20.f, 35.f}, {20.f, 10.f, 80.f}}); c.Put(Piece::CoveredCart, 21.f, 7.f, 25.f); c.Put(Piece::Barrel, 5.f, 9.f); c.Put(Piece::Barrel, 5.9f, 9.3f);
	c.Line(Piece::Fence, {-25.f, -14.f}, {-25.f, -2.f}, 6.f); c.Line(Piece::Fence, {-12.f, 24.f}, {-24.f, 18.f}, 6.f);
	c.Lights({{21.f, -5.f}, {21.f, 4.f}, {-7.f, -4.f}, {-6.f, 14.f}});
	c.Hide({{24.f, -13.f}, {23.f, 13.f}, {-26.f, -6.f}, {-25.f, 9.f}, {4.f, -25.f}, {-11.f, -24.f}, {-13.f, 23.f}, {14.f, 22.f}, {-23.f, -18.f}, {4.f, -12.5f}});
	c.Stand(c.plain, 21.f, -3.f, 0.f); c.Stand(c.heavy, 21.f, 1.5f, 0.f);
	c.Pair({{17.f, 1.f}, {4.f, 1.f}, {-4.f, 0.f}, {4.f, 1.f}}, true);
	c.Walk(c.plain, {{4.f, -4.f}, {-6.f, -5.f}, {-8.f, -17.f}, {-6.f, -5.f}});
	c.Stand(c.heavy, 6.f, 5.f, 20.f, Role::Shield);
	c.Lead({{-3.f, -3.f}, {7.f, -5.f}, {8.f, 4.f}, {0.f, 5.f}});
	c.o.spare = c.At(-20.f, 3.f, 0.05f); c.Banner(17.5f, 6.f); c.Stall(1.f, 0.5f);
	c.Done("Blue, and more blue. The red comes back with the caravans. Do not wash it before the third day.", "Vats need hoops, swords need edges, and both need somebody who listens. Silver first.", {-12.f, -9.f}, "The barge at the back is mine. They wrote a tax on the hull in chalk. The rain has already paid half.", {6.f, 1.5f}, {{25.f, 0.f}, {12.f, 0.f}});
}
void FloodLocks(World& w)
{
	// An old sluice stands dry across the only way in. The wheel walk looks down on the road, and nobody looks up from it.
	Fort c(w, "flood-locks");
	const int gate = c.Put(Piece::SluiceGate, 23.f, 0.f);
	c.Archer(c.Top(gate, 0.f, -6.4f)); c.Tower(-17.f, 19.f, 180.f);
	c.Line(Piece::Wall, {23.f, -24.f}, {23.f, -8.f}, 8.f); c.Line(Piece::Wall, {23.f, 8.f}, {23.f, 24.f}, 8.f);
	c.Line(Piece::Wall, {21.f, -25.f}, {5.f, -25.f}, 8.f); c.Line(Piece::Wall, {-3.f, -25.f}, {-19.f, -25.f}, 8.f);
	c.Line(Piece::Wall, {21.f, 25.f}, {-3.f, 25.f}, 8.f);
	c.Line(Piece::Wall, {-23.f, -21.f}, {-23.f, 3.f}, 8.f); c.Line(Piece::Wall, {-23.f, 12.f}, {-23.f, 20.f}, 8.f);
	c.Put(Piece::StiltHouse, -12.f, -16.f); c.Put(Piece::StiltHouse, 4.f, 18.f, -90.f);
	c.Store(-15.f, -2.f, 0.f);
	c.Alarm(-7.f, 18.f, -5.f, 14.f);
	c.Put(Piece::MarketBarge, 10.f, -16.f, 90.f, 0.62f); c.Put(Piece::BeamPole, 11.4f, -18.f, 180.f, 0.1f, {0.9f, 2.4f, 2.4f}); c.Put(Piece::BeamPole, 11.4f, -13.f, 180.f, 0.1f, {0.9f, 2.4f, 2.4f});
	c.Put(Piece::LanternRaft, 15.f, 10.f, 15.f, 0.2f); c.Put(Piece::LanternRaft, 15.6f, 13.2f, -8.f, 0.2f); c.Put(Piece::LanternRaft, -1.f, -20.f, 60.f, 0.2f);
	c.Crates({{14.f, -7.f, 15.f}, {-1.f, 5.f, 40.f}, {-18.f, 9.6f, 70.f}, {17.f, 19.f, 30.f}, {0.f, -9.f, 5.f}}); c.Put(Piece::CoveredCart, 29.f, 10.f, 15.f); c.Put(Piece::NetRack, 7.f, 9.f, 90.f); c.Put(Piece::Scaffold, -8.f, 26.8f);
	c.Lights({{27.f, -8.5f}, {27.f, 8.5f}, {-8.f, -8.f}, {-20.f, 4.f}, {8.f, 6.f}});
	c.Hide({{29.f, -13.f}, {28.f, 17.f}, {-26.f, -9.f}, {-26.f, 6.f}, {1.f, -28.f}, {-14.f, -27.5f}, {-10.f, 28.f}, {-20.f, 24.f}, {17.f, -21.f}, {-19.f, -19.f}, {2.f, -14.f}});
	for (const float side : {-3.f, 3.f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 18.f, side, 0.f); c.Stand(c.plain, -20.f, 7.5f + side * 0.25f, 180.f); }
	c.Pair({{14.f, 1.f}, {3.f, 1.f}, {-4.f, 1.f}, {3.f, 1.f}}, true); c.Pair({{3.f, 7.f}, {-6.f, 7.f}, {-9.f, 10.f}, {-6.f, 7.f}});
	c.Stand(c.heavy, 9.f, -4.f, 0.f, Role::Shield); c.Stand(c.odd, 2.f, -20.f, -90.f);
	c.Lead({{-4.f, -3.f}, {5.f, -8.f}, {10.f, -1.f}, {3.f, 4.f}});
	c.o.spare = c.At(-1.f, -21.8f, 0.05f); c.Banner(25.5f, -9.5f); c.Stall(4.f, -3.f);
	c.Done("Passage is free, storage is not. I will hold your parcel for as long as nobody asks what is in it.", "The gate takes forty turns and a hammer. Your sword takes less. Hand me one of them.", {-8.f, 2.f}, "They let the paper through and sent me home. I folded myself a boat out of the form.", {8.f, 1.f}, {{29.f, 0.f}, {14.f, 0.f}});
}
void HeronFort(World& w)
{
	// The reed hall is the keep. Under it there is no wall at all, so everybody who sits in it watches a different side.
	Fort c(w, "heron-fort");
	c.Put(Piece::Torii, 30.f, 0.f, 0.f, 0.f, {1.3f, 1.3f, 1.3f});
	c.Line(Piece::Wall, {30.f, -30.f}, {30.f, -6.f}, 8.f); c.Line(Piece::Wall, {30.f, 6.f}, {30.f, 30.f}, 8.f);
	c.Line(Piece::Wall, {28.f, 31.f}, {4.f, 31.f}, 8.f); c.Line(Piece::Wall, {-4.f, 31.f}, {-28.f, 31.f}, 8.f);
	c.Line(Piece::Wall, {28.f, -31.f}, {12.f, -31.f}, 8.f); c.Line(Piece::Wall, {4.f, -31.f}, {-28.f, -31.f}, 8.f);
	c.Line(Piece::Wall, {-31.f, -29.f}, {-31.f, 3.f}, 8.f); c.Line(Piece::Wall, {-31.f, 12.f}, {-31.f, 28.f}, 8.f);
	c.Put(Piece::ReedHall, -14.f, -2.f, 0.f, 0.f, {1.25f, 1.25f, 1.25f});
	c.Tower(25.f, -10.f, 90.f); c.Tower(25.f, 10.f, -90.f); c.Tower(-26.f, 23.f, 180.f); c.Tower(-26.f, -24.f, 90.f);
	c.Store(3.f, -24.f, 90.f);
	c.Put(Piece::StiltHouse, 18.f, -21.f, 90.f); c.Put(Piece::StiltHouse, 17.f, 22.f, -90.f); c.Put(Piece::StiltHouse, -12.f, 24.f, -90.f);
	c.Alarm(6.f, 14.f, 5.f, 10.5f);
	c.Put(Piece::MarketBarge, 39.f, 15.f, 20.f, 0.62f); c.Put(Piece::Skiff, 36.f, -12.f, 120.f, 0.3f); c.Put(Piece::Skiff, 8.f, 27.f, 80.f, 0.3f);
	for (const Vec3& p : {Vec3(12.f, -10.f, 90.f), Vec3(13.f, 9.f, 90.f), Vec3(-3.f, 17.f, 0.f), Vec3(-24.f, -14.f, 0.f)}) { c.Put(Piece::NetRack, p.x, p.y, p.z); }
	c.Crates({{16.f, -6.f, 10.f}, {15.f, 6.f, -25.f}, {-1.f, 9.5f, 45.f}, {-2.f, -14.f, 0.f}, {-25.f, 13.f, 80.f}, {9.f, -28.f, 15.f}, {22.f, 27.f, 50.f}}); c.Put(Piece::CoveredCart, 8.f, 20.f, 100.f); c.Put(Piece::Scaffold, -12.f, -32.6f);
	c.Lights({{34.f, -6.f}, {34.f, 6.f}, {-4.f, -6.f}, {-4.f, 4.f}, {-28.f, 4.f}, {9.f, -19.f}, {4.f, 28.f}});
	c.Hide({{38.f, -8.f}, {36.f, 24.f}, {8.f, -35.f}, {-14.f, -35.f}, {-34.f, -8.f}, {-34.f, 15.f}, {0.f, 35.f}, {-20.f, 34.5f}, {-28.f, -15.f}, {24.f, -27.f}, {-22.f, 16.f}, {25.f, 17.f}, {-8.f, -21.f}});
	for (const float side : {-3.f, 3.f})
	{
		c.Stand(side < 0.f ? c.plain : c.heavy, 36.f, side * 1.3f, 0.f); c.Stand(c.plain, 21.f, side * 1.3f, 0.f);
		c.Stand(c.plain, -28.f, 7.5f + side * 0.4f, 180.f);
	}
	c.Pair({{15.f, 0.f}, {4.f, 0.f}, {-3.f, 0.f}, {4.f, 0.f}}, true); c.Pair({{8.f, -6.f}, {3.f, -14.f}, {-6.f, -18.f}, {3.f, -14.f}}); c.Pair({{8.f, 6.f}, {-4.f, 11.f}, {-6.f, 14.f}, {-4.f, 11.f}}, true);
	c.Stand(c.heavy, -5.f, 6.f, 0.f, Role::Shield); c.Stand(Foe::Bulwark, 1.f, -5.f, 0.f, Role::Shield);
	c.Lead({{-10.f, -3.f}, {4.f, -7.f}, {10.f, 4.f}, {-4.f, 3.f}});
	c.o.spare = c.At(8.f, 28.6f, 0.5f); c.Banner(27.5f, -6.f); c.Stall(10.f, 0.f);
	c.Done("Reeds by the bundle, thatch by the roof. The herons have moved back in. They charge nothing and take the fish.", "River glass takes an edge that iron only talks about. Bring me silver and hold still.", {3.f, -17.f}, "The hall has no walls, so they put guards where the walls should be. I counted. There was one wall too few.", {12.f, 2.f}, {{36.f, 0.f}, {20.f, 0.f}});
}

// --- The Expanse: canvas, stone caps and salt ------------------------------------------------------------------------
void DryWell(World& w)
{
	// Tents round a well that gives sand. The slinger sits on a stone cap that no ladder reaches.
	Fort c(w, "dry-well");
	c.Put(Piece::WellSweep, 1.f, 0.f, 90.f);
	c.Put(Piece::Tent, -10.f, -12.f, 40.f); c.Put(Piece::Tent, 5.f, 14.f, -90.f);
	c.Store(-15.f, 5.f, 0.f);
	const int cap = c.Put(Piece::Hoodoo, 9.f, -12.f, 30.f, 0.f, {0.62f, 0.62f, 0.62f}); c.Archer(c.Top(cap));
	c.Put(Piece::Hoodoo, 14.f, -17.f, 80.f, 0.f, {0.4f, 0.4f, 0.3f}); c.Put(Piece::Hoodoo, -17.f, -18.f, 0.f, 0.f, {0.8f, 0.8f, 0.9f});
	c.Alarm(-6.f, 16.f, -5.f, 12.5f);
	c.Put(Piece::Palm, -4.f, -5.f); c.Put(Piece::Palm, 12.f, 5.5f, 120.f, 0.f, {0.8f, 0.8f, 0.8f}); c.Put(Piece::CoveredCart, 14.f, 8.f, 60.f); c.Put(Piece::CoveredCart, -20.f, -6.f, 95.f);
	c.Crates({{12.f, -5.f, 15.f}, {-1.f, 7.f, -30.f}, {-17.f, 13.f, 50.f}}); c.Put(Piece::Pots, 4.f, -3.f, 0.f, 0.f, {1.4f, 1.4f, 1.4f}); c.Put(Piece::Sacks, -8.f, -2.f);
	c.Lights({{17.f, -5.f}, {-8.f, 11.f}, {-3.f, -13.f}});
	c.Hide({{20.f, -9.f}, {19.f, 12.f}, {-21.f, 4.f}, {-9.f, 21.f}, {8.f, 21.f}, {2.f, -18.f}, {-21.f, -12.f}, {7.f, -7.5f}});
	c.Stand(c.plain, 17.f, -2.5f, 0.f); c.Stand(c.heavy, 17.f, 1.5f, 0.f);
	c.Walk(c.odd, {{13.f, 0.f}, {6.f, 4.f}, {-4.f, 4.f}, {-5.f, -7.f}, {6.f, -5.f}});
	c.Lead({{-6.f, 1.f}, {-5.f, 8.f}, {-1.f, 4.f}, {-6.f, -2.f}});
	c.o.spare = c.At(-11.f, -13.f, 0.1f); c.Banner(14.f, -4.f); c.Stall(7.f, 1.5f);
	c.Done("Water, two coppers. Sand, free. I dug three fathoms further than they did, that is the whole secret.", "A bucket chain is only a sword that goes round. Bring silver, and do not drop anything down there.", {-9.f, 5.f}, "I drew that bucket every morning for a year. On the last day it was half a cup of water. They wrote down sand.", {10.f, 2.f}, {{21.f, -0.5f}, {11.f, -1.f}});
}
void SaltPens(World& w)
{
	// Pens, not walls. Salt is piled where there was no more fence, and a tent stands where the salt ran out.
	Fort c(w, "salt-pens");
	c.Store(-18.f, 0.f, 0.f);
	c.Put(Piece::ShadeSail, -1.f, 10.f);
	c.Line(Piece::Fence, {8.f, -23.f}, {8.f, -11.f}, 6.f); c.Line(Piece::Fence, {-8.f, -23.f}, {-8.f, -11.f}, 6.f); c.Line(Piece::Fence, {8.f, -23.f}, {-8.f, -23.f}, 6.f); c.Line(Piece::Fence, {8.f, -10.8f}, {2.f, -10.8f}, 6.f); c.Line(Piece::Fence, {-2.f, -10.8f}, {-8.f, -10.8f}, 6.f); c.Line(Piece::Fence, {0.f, -23.f}, {0.f, -17.f}, 6.f);
	c.Line(Piece::Fence, {-14.f, 22.f}, {-2.f, 24.f}, 6.f);
	for (const Vec3& p : {Vec3(15.f, -13.f, 1.2f), Vec3(14.f, 10.f, 1.1f), Vec3(-15.f, -13.f, 1.25f), Vec3(5.f, 22.f, 1.2f), Vec3(-15.f, 12.f, 1.f), Vec3(20.f, 14.f, 0.9f), Vec3(3.f, -13.6f, 0.7f)}) { c.Put(Piece::SaltHeap, p.x, p.y, 63.f * p.x, 0.f, {p.z, p.z, p.z}); }
	c.Tower(18.f, -7.f, 90.f); c.Tower(-10.f, 18.f, 180.f);
	c.Put(Piece::Tent, -21.f, -17.f, 60.f); c.Put(Piece::WindMast, 9.f, -5.f, 0.f, 0.f, {0.7f, 0.7f, 0.8f});
	c.Alarm(8.f, 13.f, 7.f, 9.5f, 180.f);
	c.Crates({{13.f, 5.f, 10.f}, {-9.f, -7.f, -20.f}, {-11.f, 9.f, 35.f}, {4.f, -20.f, 0.f}}); c.Put(Piece::Cart, 2.f, 19.f, 100.f); c.Put(Piece::CoveredCart, 20.f, 6.f, 25.f); c.Put(Piece::Sacks, 6.f, -7.f); c.Put(Piece::Pots, -5.f, -15.f, 0.f, 0.f, {1.3f, 1.3f, 1.3f});
	c.Lights({{21.f, -5.f}, {21.f, 3.6f}, {-11.f, -8.f}, {-8.f, 14.f}});
	c.Hide({{24.f, -11.f}, {24.f, 10.f}, {-25.f, -6.f}, {-24.f, 9.f}, {11.f, -21.f}, {-12.f, -23.f}, {10.f, 24.f}, {-6.f, -20.f}, {-22.f, 16.f}});
	c.Stand(c.plain, 21.f, -3.f, 0.f); c.Stand(c.heavy, 21.f, 1.5f, 0.f);
	c.Pair({{16.f, 0.f}, {4.f, 0.f}, {-7.f, 0.f}, {4.f, 0.f}});
	c.Walk(c.odd, {{10.f, -8.f}, {0.f, -7.f}, {0.f, -14.f}, {0.f, -7.f}});
	c.Stand(c.heavy, 9.f, 4.f, 0.f, Role::Shield);
	c.Lead({{-8.f, -3.f}, {5.f, -4.f}, {6.f, 3.f}, {-8.f, 3.f}});
	c.o.spare = c.At(-6.f, -21.6f, 0.05f); c.Banner(18.f, 5.f); c.Stall(1.f, 1.f);
	c.Done("Goats, rope, salt. One of the goats is not for sale. She outranks me.", "I cut seals for them for a year. Every one has a flaw that only I can see. Show me your blade.", {-11.f, 0.f}, "The harp is mine. They fed it for a month before anybody dared to ask.", {11.f, 1.f}, {{25.f, 0.f}, {13.f, 0.f}});
}
void CaravanArch(World& w)
{
	// A ring of wagons. Four are missing, and the captain has been told about three.
	Fort c(w, "caravan-arch");
	for (int i = 0; i < 26; ++i)
	{
		const float a = 360.f / 26.f * (static_cast<float>(i) + 0.5f);
		if (std::fabs(Wrap180(a)) < 14.f || i == 8 || i == 14 || i == 20) { continue; }
		c.Put(Piece::CoveredCart, 26.f * std::cos(a * kDeg), 26.f * std::sin(a * kDeg), a + 90.f + (i % 3 == 0 ? 12.f : -7.f), 0.f, {1.15f, 1.15f, 1.15f});
	}
	c.Store(-13.f, -9.f, 20.f);
	for (const Vec3& p : {Vec3(-4.f, 17.f, -80.f), Vec3(7.f, -17.f, 95.f), Vec3(-17.f, 9.f, -20.f)}) { c.Put(Piece::Tent, p.x, p.y, p.z); }
	const int one = c.Put(Piece::Hoodoo, 15.f, 15.f, 0.f, 0.f, {0.7f, 0.7f, 0.6f}), two = c.Put(Piece::Hoodoo, -4.f, -20.f, 70.f, 0.f, {0.62f, 0.62f, 0.7f});
	c.Archer(c.Top(one)); c.Archer(c.Top(two), -90.f);
	c.Put(Piece::ShadeSail, 6.f, 0.f, 90.f);
	c.Put(Piece::WindMast, -4.f, 6.f, 0.f, 0.f, {0.8f, 0.8f, 0.9f});
	c.Alarm(9.f, 11.f, 6.f, 10.f, 180.f);
	c.Put(Piece::BrazierLit, -5.f, 0.f);
	c.Crates({{15.f, -6.f, 15.f}, {-9.f, 4.f, -20.f}, {-1.f, -11.f, 40.f}, {-20.f, -2.f, 0.f}, {17.f, 7.f, 70.f}}); c.Put(Piece::Sacks, -3.f, -9.f); c.Put(Piece::Pots, 13.f, -10.f, 0.f, 0.f, {1.4f, 1.4f, 1.4f}); c.Put(Piece::Cart, -12.f, -19.f, 30.f); c.Put(Piece::Palm, -10.f, 21.f); c.Put(Piece::Palm, 19.f, -14.f, 90.f);
	c.Lights({{24.f, -6.5f}, {24.f, 6.5f}, {-8.f, -3.f}, {-20.f, 4.f}, {2.f, 12.f}});
	c.Hide({{29.f, -11.f}, {29.f, 13.f}, {-29.f, 1.f}, {-28.f, -13.f}, {-10.f, 28.f}, {5.f, 29.f}, {2.f, -29.f}, {-14.f, -27.f}, {-25.5f, 12.f}, {20.f, 20.f}, {14.f, -25.f}});
	for (const float side : {-3.f, 3.f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 22.f, side, 0.f); c.Stand(c.plain, -22.f, 3.f + side * 0.4f, 180.f); }
	c.Pair({{17.f, 0.f}, {6.f, 0.f}, {-2.f, -1.f}, {6.f, 0.f}}, true); c.Pair({{12.f, 8.f}, {1.f, 9.f}, {-8.f, 9.f}, {1.f, 9.f}});
	c.Stand(c.heavy, 14.f, -3.f, 0.f, Role::Shield); c.Stand(c.odd, -8.f, 1.f, 0.f);
	c.Lead({{-4.f, -5.f}, {5.f, -7.f}, {5.f, 5.5f}, {-4.f, 3.f}});
	c.o.spare = c.At(-11.5f, -18.f, 0.35f); c.Banner(24.5f, -9.f); c.Stall(2.f, -2.f);
	c.Done("Tents for sleeping, tents for trade, one tent for being angry in. That one is always booked.", "Wheels first, blades after. People stand still while they wait. Wagons do not.", {-7.f, -6.5f}, "I paid to pass under the arch. Then I paid to come back. Then I noticed the desert on both sides of it.", {10.f, -2.f}, {{27.f, 0.f}, {15.f, 0.f}});
}
void SunBastion(World& w)
{
	// Red rock is its gate and its best seat. Behind it two halls with flat roofs face each other over a yard.
	Fort c(w, "sun-bastion");
	const int gate = c.Put(Piece::RockArch, 30.f, 0.f, 0.f, 0.f, {0.42f, 0.42f, 0.42f});
	c.Archer(c.Top(gate, 0.f, -4.f)); c.Archer(c.Top(gate, 0.f, 4.f));
	c.Line(Piece::Wall, {30.f, -29.f}, {30.f, -13.f}, 8.f); c.Line(Piece::Wall, {30.f, 13.f}, {30.f, 29.f}, 8.f);
	c.Line(Piece::Wall, {28.f, 31.f}, {-4.f, 31.f}, 8.f); c.Line(Piece::Wall, {-12.f, 31.f}, {-28.f, 31.f}, 8.f);
	c.Line(Piece::Wall, {28.f, -31.f}, {4.f, -31.f}, 8.f); c.Line(Piece::Wall, {-4.f, -31.f}, {-28.f, -31.f}, 8.f);
	c.Line(Piece::Wall, {-31.f, -29.f}, {-31.f, -13.f}, 8.f); c.Line(Piece::Wall, {-31.f, -5.f}, {-31.f, 27.f}, 8.f);
	const int west = c.Put(Piece::FlatRoofHall, -4.f, -20.f), east = c.Put(Piece::FlatRoofHall, -2.f, 20.f);
	c.Archer(c.Top(west, 5.f, 3.f), 40.f); c.Archer(c.Top(east, -5.f, -3.f), -140.f);
	c.Store(-22.f, 4.f, 0.f);
	c.Put(Piece::WellSweep, 0.f, 0.f, -90.f);
	c.Alarm(-20.f, -10.f, -16.f, -9.f);
	for (const Vec3& p : {Vec3(20.f, -21.f, 60.f), Vec3(19.f, 22.f, -50.f)}) { c.Put(Piece::Tent, p.x, p.y, p.z); }
	c.Put(Piece::WindMast, 24.f, 14.f, 0.f, 0.f, {0.9f, 0.9f, 1.f}); c.Put(Piece::WindMast, -26.f, -22.f, 60.f, 0.f, {0.9f, 0.9f, 1.f}); c.Put(Piece::WindMast, -26.f, 22.f, 20.f, 0.f, {0.9f, 0.9f, 1.f});
	c.Put(Piece::Palm, 9.f, 9.f); c.Put(Piece::Palm, 8.f, -9.f, 100.f, 0.f, {0.85f, 0.85f, 0.85f}); c.Put(Piece::Palm, -12.f, 10.f, 200.f); c.Put(Piece::Scaffold, -10.f, 32.6f);
	c.Crates({{16.f, -9.f, 10.f}, {15.f, 10.f, -25.f}, {-13.f, -5.f, 45.f}, {-16.f, 14.f, 0.f}, {-27.f, -14.f, 80.f}, {12.f, 28.f, 15.f}, {9.f, -28.f, 50.f}}); c.Put(Piece::CoveredCart, 38.f, 11.f, 10.f); c.Put(Piece::CoveredCart, 10.f, 14.f, 30.f); c.Put(Piece::CoveredCart, -20.f, 25.f, 90.f); c.Put(Piece::Pots, 6.f, 4.5f, 0.f, 0.f, {1.5f, 1.5f, 1.5f});
	c.Lights({{35.f, -7.f}, {35.f, 7.f}, {5.f, -12.f}, {5.f, 12.f}, {-28.f, -9.f}, {-15.f, 8.f}, {-1.f, -28.f}});
	c.Hide({{39.f, -14.f}, {36.f, 21.f}, {0.f, -35.f}, {-16.f, -34.5f}, {-35.f, -8.f}, {-35.f, 6.f}, {-8.f, 35.f}, {14.f, 35.f}, {-26.f, 14.f}, {-17.f, -26.f}, {13.f, -20.f}, {24.f, 27.f}, {-14.f, 25.f}});
	for (const float side : {-3.f, 3.f})
	{
		c.Stand(side < 0.f ? c.plain : c.heavy, 37.f, side * 1.2f, 0.f); c.Stand(c.plain, 21.f, side * 1.4f, 0.f);
		c.Stand(c.plain, -28.f, -9.f + side * 0.45f, 180.f);
	}
	c.Pair({{17.f, 1.f}, {9.f, 4.f}, {-6.f, 4.f}, {9.f, 4.f}}, true); c.Pair({{12.f, -5.f}, {4.f, -7.f}, {-9.f, -7.f}, {4.f, -7.f}}); c.Pair({{12.f, 13.f}, {9.f, 22.f}, {9.f, 26.f}, {9.f, 22.f}}, true);
	c.Stand(c.heavy, -8.f, 1.f, 0.f, Role::Shield); c.Stand(Foe::Bulwark, 11.f, 0.f, 0.f, Role::Shield);
	c.Lead({{-9.f, 5.f}, {5.f, 6.f}, {8.f, -5.f}, {-10.f, -4.f}});
	c.o.spare = c.At(-16.f, -22.f, 0.05f); c.Banner(33.f, -9.f); c.Stall(14.f, 2.f);
	c.Done("Flags in red, and only in red. The wind reads no other colour. The big one is for the bastion, it is not for sale, how much?", "Dune hide turns a blade like a bad excuse. Bring me silver and I will show you the inside.", {-15.f, 4.f}, "They kept the wind in the third cell. I heard the captain question it. He did all the talking.", {17.f, 3.f}, {{37.f, 0.f}, {22.f, 0.f}});
}

// --- The March: black block, columns and cranes ----------------------------------------------------------------------
void LavaShelf(World& w)
{
	// Columns make a screen towards the road and a stair towards the sea.
	Fort c(w, "lava-shelf");
	for (const Vec3& p : {Vec3(13.f, -11.f, 20.f), Vec3(9.f, 13.f, 200.f), Vec3(-6.f, -17.f, 90.f), Vec3(-18.f, 13.f, 300.f)}) { c.Put(Piece::BasaltColumns, p.x, p.y, p.z, -0.3f, {0.8f, 0.8f, 0.62f}); }
	c.Put(Piece::QuarryHouse, -14.f, 1.f);
	c.Store(-1.f, -10.f, 90.f);
	const int block = c.Put(Piece::BlockStack, 13.f, 6.f, 30.f, 0.f, {1.f, 1.f, 1.2f}); c.Archer(c.Top(block, -0.2f, 0.2f));
	c.Put(Piece::BlockStack, 5.f, 6.f, 80.f); c.Put(Piece::BlockStack, -7.f, 9.f, 10.f); c.Put(Piece::BlockStack, 16.f, -5.5f, 5.f);
	c.Alarm(-5.f, 15.f, -3.f, 11.5f);
	c.Put(Piece::Boulder, -20.f, -9.f, 40.f, -0.8f, {0.5f, 0.5f, 0.5f}); c.Put(Piece::Boulder, 2.f, 20.f, 90.f, -0.8f, {0.45f, 0.45f, 0.45f}); c.Put(Piece::Skiff, -20.f, 6.f, 70.f, 0.3f);
	c.Crates({{9.f, -4.f, 15.f}, {-9.f, -7.f, -30.f}}); c.Put(Piece::Barrel, -8.6f, 4.4f); c.Put(Piece::Sacks, -9.f, -3.f); c.Put(Piece::Cart, 17.f, 12.f, 70.f);
	c.Lights({{17.f, -2.6f}, {-8.6f, 2.4f}, {4.f, -2.f}});
	c.Hide({{20.f, -9.f}, {20.f, 8.f}, {5.f, -17.f}, {-13.f, -13.f}, {-21.f, -3.f}, {-13.f, 18.f}, {10.f, 19.f}, {-2.f, 7.f}});
	c.Stand(c.plain, 18.f, 0.f, 0.f); c.Stand(c.heavy, 18.f, 3.f, 0.f);
	c.Walk(c.odd, {{13.f, 1.f}, {3.f, 1.f}, {-6.f, 4.f}, {-3.f, 12.f}, {-6.f, 4.f}, {3.f, 1.f}});
	c.Lead({{-5.f, -2.f}, {6.f, 0.f}, {8.f, 8.f}, {-4.f, 2.f}});
	c.o.spare = c.At(-18.6f, 5.5f, 0.5f); c.Banner(15.f, -3.f); c.Stall(4.f, 2.f);
	c.Done("Kelp, dried, and kelp, not yet dried. It keeps the chill off if you eat enough of it. Nobody has.", "Rivets hold this coast together. I have counted them from a boat. Let me see that edge.", {-1.f, -4.f}, "I sat in the second chair for a week. He never said a word. It was the best posting I ever had.", {9.f, 2.f}, {{21.f, 1.5f}, {11.f, 1.5f}});
}
void MalletWorks(World& w)
{
	// A yard of cut stone under one crane. The crane's arm reaches over the back wall, for the crane's own reasons.
	Fort c(w, "mallet-works");
	c.Put(Piece::Derrick, -6.f, 14.f, 150.f, 0.f, {0.8f, 0.8f, 0.8f});
	c.Put(Piece::QuarryHouse, -16.f, -14.f, 45.f); c.Put(Piece::QuarryHouse, 5.f, -19.f, 90.f);
	c.Store(-17.f, 1.f, 0.f);
	c.Tower(18.f, 9.f, -90.f);
	const int block = c.Put(Piece::BlockStack, 12.f, -9.f, 90.f, 0.f, {1.2f, 1.2f, 1.6f}); c.Archer(c.Top(block, -0.2f, 0.2f));
	for (const Vec3& p : {Vec3(9.f, 8.f, 20.f), Vec3(10.f, 14.f, 75.f), Vec3(4.f, 18.f, 0.f), Vec3(-2.f, -8.f, 60.f), Vec3(-19.f, 14.f, 0.f), Vec3(-13.f, 20.f, 80.f), Vec3(-6.f, -20.f, 10.f), Vec3(19.f, -14.f, 40.f)}) { c.Put(Piece::BlockStack, p.x, p.y, p.z); }
	c.Line(Piece::Rail, {14.f, 4.f}, {-6.f, 4.f}, 10.f); c.Put(Piece::Cart, 5.f, 4.f, 90.f);
	c.Alarm(-9.f, -7.f, -6.f, -4.5f);
	c.Crates({{15.f, -4.f, 10.f}, {-11.f, 7.f, 35.f}, {13.f, -20.f, 0.f}}); c.Put(Piece::Scaffold, -1.f, 24.f, 90.f); c.Put(Piece::CoveredCart, 22.f, 5.f, 25.f); c.Put(Piece::Pots, 2.f, -14.f); c.Put(Piece::Barrel, 8.f, -13.6f);
	c.Line(Piece::Fence, {-24.f, -8.f}, {-24.f, 10.f}, 6.f); c.Line(Piece::Fence, {-10.f, -24.f}, {2.f, -24.5f}, 6.f);
	c.Lights({{21.f, -5.f}, {21.f, 3.f}, {-10.f, 5.5f}, {1.f, 10.f}});
	c.Hide({{24.f, -11.f}, {24.f, 12.f}, {-26.f, -5.f}, {-25.f, 13.f}, {15.f, 21.f}, {-5.f, 25.f}, {11.f, -25.f}, {-22.f, -20.f}, {1.f, 14.f}});
	c.Stand(c.plain, 21.f, -3.f, 0.f); c.Stand(c.heavy, 21.f, 1.f, 0.f);
	c.Pair({{16.f, 0.f}, {5.f, 0.f}, {-6.f, 0.f}, {5.f, 0.f}}, true);
	c.Walk(c.plain, {{6.f, -5.f}, {4.f, -12.f}, {-7.f, -12.f}, {4.f, -12.f}});
	c.Stand(c.heavy, 4.f, 7.f, 20.f, Role::Shield);
	c.Lead({{-8.f, -2.f}, {3.f, -4.f}, {7.f, 1.5f}, {-8.f, 2.f}});
	c.o.spare = c.At(-15.f, 18.6f, 0.05f); c.Banner(17.f, 4.f); c.Stall(0.f, 1.f);
	c.Done("Block, rubble, dust. All the same stone. The price goes by how long you have to look at it.", "Four hundred heads and no handles. Give me a blade with a grip on it, I have missed the feeling.", {-10.f, 1.f}, "Four hundred mallets. I was sent here as a handle.", {9.f, 1.5f}, {{25.f, 0.f}, {13.f, 0.f}});
}
void SplitRavine(World& w)
{
	// The bridge guard. Its back is the fault itself, and half of its wall fell in last winter.
	Fort c(w, "split-ravine");
	c.Line(Piece::Wall, {23.f, -24.f}, {23.f, -8.f}, 8.f); c.Line(Piece::Wall, {23.f, 8.f}, {23.f, 24.f}, 8.f);
	c.Line(Piece::Wall, {21.f, 25.f}, {5.f, 25.f}, 8.f); c.Line(Piece::Wall, {-3.f, 25.f}, {-19.f, 25.f}, 8.f);
	c.Line(Piece::Wall, {21.f, -25.f}, {13.f, -25.f}, 8.f); c.Line(Piece::Wall, {-7.f, -25.f}, {-23.f, -25.f}, 8.f);
	c.Line(Piece::Wall, {-24.f, -23.f}, {-24.f, -7.f}, 8.f); c.Line(Piece::Wall, {-24.f, 7.f}, {-24.f, 23.f}, 8.f);
	for (const Vec3& p : {Vec3(23.f, -6.f, 0.f), Vec3(23.f, 6.f, 180.f), Vec3(-24.f, -5.f, 90.f)}) { c.Put(Piece::BasaltColumns, p.x, p.y, p.z, -0.3f, {0.5f, 0.5f, 0.55f}); }
	for (const Vec3& p : {Vec3(8.f, -25.f, 30.f), Vec3(2.f, -26.f, 70.f), Vec3(-3.f, -24.f, 110.f)}) { c.Put(Piece::Boulder, p.x, p.y, p.z, -0.9f, {0.34f, 0.34f, 0.34f}); }
	c.Put(Piece::QuarryHouse, -14.f, -17.f, 90.f); c.Put(Piece::QuarryHouse, 10.f, 17.f, -90.f); c.Put(Piece::QuarryHouse, 11.f, -17.f, 90.f);
	c.Store(-15.f, 6.f, 0.f);
	c.Tower(18.f, -10.f, 90.f); c.Tower(-18.f, 19.f, 180.f);
	c.Put(Piece::Derrick, -1.f, 19.f, 200.f, 0.f, {0.6f, 0.6f, 0.6f});
	c.Alarm(3.f, -15.f, 1.f, -11.5f, 90.f);
	for (const Vec3& p : {Vec3(14.f, -5.f, 90.f), Vec3(1.f, 9.f, 10.f), Vec3(-6.f, -9.f, 60.f), Vec3(-9.f, 15.f, 80.f)}) { c.Put(Piece::BlockStack, p.x, p.y, p.z); }
	c.Crates({{13.f, 7.f, -20.f}, {-19.f, -4.f, 70.f}, {17.f, 21.f, 30.f}}); c.Put(Piece::CoveredCart, 28.f, 9.f, 15.f); c.Put(Piece::Cart, -2.f, -17.f, 95.f); c.Put(Piece::Scaffold, -12.f, 26.6f);
	c.Lights({{26.f, -7.f}, {26.f, 7.f}, {-8.f, 0.f}, {-21.f, -4.f}, {6.f, -10.f}});
	c.Hide({{29.f, -12.f}, {28.f, 17.f}, {-28.f, -9.f}, {-28.f, 10.f}, {4.f, -29.f}, {1.f, 28.f}, {-15.f, 29.f}, {-20.f, -20.f}, {20.f, 15.f}, {5.f, -20.5f}});
	for (const float side : {-3.f, 3.f}) { c.Stand(side < 0.f ? c.plain : c.heavy, 26.f, side, 0.f); c.Stand(c.plain, -26.5f, side * 0.6f, 180.f); }
	c.Pair({{16.f, 0.f}, {4.f, 0.f}, {-6.f, -1.f}, {4.f, 0.f}}, true); c.Pair({{9.f, 6.f}, {-2.f, 5.f}, {-7.f, 10.f}, {-2.f, 5.f}});
	c.Stand(c.heavy, 9.f, -3.f, 0.f, Role::Shield); c.Stand(Foe::Chanter, -3.f, 2.f, 0.f);
	c.Lead({{-4.f, -3.f}, {5.f, -7.f}, {10.f, 2.f}, {-3.f, 4.f}});
	c.o.spare = c.At(-9.f, -22.8f, 0.05f); c.Banner(25.5f, -9.f); c.Stall(5.f, 3.f);
	c.Done("I walk the chains at night and sell rope by day. If anybody asks, those are two different people.", "Bolts for the bridge, bolts for you. The answer to both is silver.", {-9.f, 6.f}, "You shout your name over the fault, and it comes back. Last week mine came back older.", {8.f, 1.f}, {{28.f, 0.f}, {15.f, 0.f}});
}
void AnvilKeep(World& w)
{
	// One great block of basalt with a keep of columns round it. Whoever holds the anvil sees every gate, and is seen from each.
	Fort c(w, "anvil-keep");
	const int anvil = c.Put(Piece::BlockStack, -2.f, 0.f, 0.f, 0.f, {2.4f, 1.9f, 1.9f});
	for (int i = 0; i < 20; ++i)
	{
		// The outer ring is grown, not built. Where no column came up they put a wall, and at three places neither.
		const float a = 18.f * (static_cast<float>(i) + 0.5f), f = 31.f * std::cos(a * kDeg), r = 31.f * std::sin(a * kDeg);
		if (i == 0 || i == 19 || i == 6 || i == 11 || i == 14) { continue; }
		if (i % 3 == 0) { c.Put(Piece::BasaltColumns, f, r, a + 180.f, -0.4f, {1.f, 1.f, 0.8f}); }
		else { c.Put(Piece::Wall, f, r, a, 0.f, {1.f, 1.2f, 1.f}); }
	}
	for (const float side : {-1.f, 1.f}) { c.Put(Piece::BasaltColumns, 31.f, side * 9.f, side * 90.f, -0.4f, {0.9f, 0.9f, 1.1f}); }
	c.Tower(24.f, -14.f, 90.f); c.Tower(24.f, 14.f, -90.f); c.Tower(-23.f, 17.f, 180.f);
	c.Archer(c.Top(anvil, -0.2f, 0.2f));
	c.Store(-21.f, -3.f, 0.f);
	c.Put(Piece::QuarryHouse, 5.f, -20.f, 90.f); c.Put(Piece::QuarryHouse, -8.f, -21.f, 80.f); c.Put(Piece::QuarryHouse, 9.f, 21.f, -90.f); c.Put(Piece::FlatRoofHall, -7.f, 19.f, 90.f);
	c.Alarm(3.f, 12.f, 1.f, 9.f, 180.f);
	c.Put(Piece::Chimney, 15.f, -17.f, 0.f, 0.f, {0.5f, 0.5f, 0.6f}); c.Put(Piece::BrazierLit, 6.f, 5.f); c.Put(Piece::BrazierLit, 6.f, -5.f); c.Put(Piece::Scaffold, 0.f, -32.8f);
	for (const Vec3& p : {Vec3(14.f, -8.f, 90.f), Vec3(14.f, 8.f, 90.f), Vec3(-11.f, -10.f, 10.f), Vec3(-12.f, 8.f, 60.f), Vec3(18.f, 23.f, 40.f)}) { c.Put(Piece::BlockStack, p.x, p.y, p.z); }
	c.Crates({{18.f, -7.f, 10.f}, {-1.f, -10.f, 45.f}, {-27.f, 6.f, 80.f}, {-16.f, -14.f, 15.f}}); c.Put(Piece::CoveredCart, 38.f, 12.f, 10.f); c.Put(Piece::Cart, 10.f, 11.f, 30.f); c.Line(Piece::Rail, {25.f, 5.f}, {5.f, 5.f}, 10.f);
	c.Lights({{35.f, -6.f}, {35.f, 6.f}, {-13.f, -6.f}, {-8.f, 9.f}, {11.f, -14.f}, {-26.f, -12.f}});
	c.Hide({{39.f, -13.f}, {37.f, 18.f}, {-10.f, 34.f}, {12.f, 34.f}, {-35.f, -10.f}, {-34.f, 8.f}, {-14.f, -34.f}, {10.f, -34.f}, {-27.f, 10.f}, {-20.f, -17.f}, {3.f, 26.5f}, {21.f, -21.f}, {-26.f, -17.f}});
	for (const float side : {-3.f, 3.f})
	{
		c.Stand(side < 0.f ? c.plain : c.heavy, 36.f, side * 1.2f, 0.f); c.Stand(c.plain, 22.f, side * 1.3f, 0.f);
		c.Stand(c.plain, -27.f, -10.f + side * 0.5f, 200.f);
	}
	c.Pair({{17.f, 0.f}, {8.f, -1.f}, {8.f, -8.f}, {8.f, -1.f}}, true); c.Pair({{-9.f, -6.f}, {-10.f, 3.f}, {-3.f, 8.f}, {-10.f, 3.f}}); c.Pair({{9.f, 8.f}, {17.f, 14.f}, {17.f, 18.f}, {17.f, 14.f}});
	c.Stand(c.heavy, 7.4f, 2.4f, 0.f, Role::Shield); c.Stand(Foe::Bulwark, 7.4f, -2.4f, 0.f, Role::Shield);
	c.Lead({{-11.5f, -4.f}, {3.f, -8.f}, {10.f, 2.f}, {3.f, 8.f}});
	c.o.spare = c.At(-14.6f, -17.f, 0.05f); c.Banner(33.f, -6.f); c.Stall(11.f, 2.f);
	c.Done("Slate, by the roof or by the grave. Same stone, same price. I ask which only to be polite.", "It rings, did you hear? A hundred years it has waited for a decent hammer. Fault iron, if you have the silver.", {-14.f, -3.f}, "The general talked to the anvil every evening. On the last one it answered, and he walked off without his boots.", {15.f, 2.f}, {{37.f, 0.f}, {21.f, 0.f}});
}
} // namespace

void FarForts(World& w)
{
	w.building = Region::ReedDelta; EelRack(w); DyeBarges(w); FloodLocks(w); HeronFort(w);
	w.building = Region::OchreExpanse; DryWell(w); SaltPens(w); CaravanArch(w); SunBastion(w);
	w.building = Region::BasaltMarch; LavaShelf(w); MalletWorks(w); SplitRavine(w); AnvilKeep(w);
	w.building = Region::Crownreach;
}
} // namespace ab
