#include "ab/Cast.h"

// Everybody who shares the road with Ren: riders and their horses, farmers, merchants and their carts, the keepers
// of the lamps, and what a named hunter leaves behind him.
namespace ab
{
namespace
{
// Shares of the keys from kRoadKey on. Each group on the road has room for eight people.
constexpr int kKeeper = 10000, kUnder = 20000, kPulls = 50000, kLoad = 150000, kFlame = 200000, kClue = 340000, kHook = 341000;
} // namespace

/** A horse that is not hers, from the same stock as the caravan horse Flint. Returns it as it stands this frame, so that somebody can sit on it. */
const HorseRig& Cast::Horse(int key, int rider, const Vec3& pos, float yaw, const Vec3& vel, float dt, const Game& g)
{
	Body& b = Take(key, LookOf(Mount::Flint));
	if (!b.steed) { b.steed = std::make_unique<HorseRig>(); b.steed->Reset(Mount::Flint); }
	HorseInput in;
	in.pos = pos; in.yaw = yaw; in.ridden = rider != 0;
	in.pace = Dot(Flat(vel), YawDir(yaw)); in.side = Dot(Flat(vel), YawRight(yaw));
	in.turn = b.fresh || dt <= 0.f ? 0.f : Clamp(Wrap180(yaw - b.pose.yaw) / dt, -140.f, 140.f);
	in.minding = rider == 0 && Dist2D(g.stride.pos, pos) < 900.f; in.mind = g.stride.pos + Vec3(0.f, 0.f, 150.f);
	b.steed->Tick(dt, in, g.probe);
	b.pose.pos = pos; b.pose.yaw = yaw; b.pose.vel = vel; b.rider = rider;
	b.fade = Approach(b.fresh ? 0.f : b.fade, 1.f, dt * 4.f);
	for (const HorseRig::Fall& f : b.steed->falls)
	{
		const float water = g.WaterLevel(f.pos);
		const Stuff on = StuffAt(f.pos, 0u, water);
		hooves.push_back({f.pos, f.force, Len2D(vel), g.duel.raining || water > f.pos.z, on == Stuff::Stone && g.duel.raining ? Stuff::Water : on, Mount::Flint});
	}
	return *b.steed;
}

/** A light in somebody's left hand. */
void Cast::Torch(const Body& b)
{
	const Vec3 hand = b.fresh ? b.pose.pos + Vec3(0.f, 0.f, 90.f) : b.anim.World(Joint::HandL).pos + b.pose.vel * 0.016f;
	models.push_back({kRoadKey + kFlame + b.key % 100000, false, static_cast<int>(Piece::Torch), hand - Vec3(0.f, 0.f, 34.f), {0.f, b.pose.yaw, 0.f}, {0.36f, 0.36f, 0.36f}, Veil::None});
	lights.push_back(hand + Vec3(0.f, 0.f, 58.f));
}

void Cast::Strangers(float dt, const Game& g)
{
	const Vec3 me = g.stride.pos;
	const float reach = kFar * 1.4f;
	const bool dark = g.sky.Dark();
	const auto Model_ = [this](int key, Piece p, const Vec3& at, const Rot& r, const Vec3& s) { models.push_back({kRoadKey + key, false, static_cast<int>(p), at, r, s, Veil::None}); };

	// Riders sit on their horses as those are this frame.
	for (const Fighter& f : g.duel.foes)
	{
		if (!f.mounted || Dist2D(f.pos, me) > reach) { continue; }
		Body& b = Take(kFoeKey + f.id, LookOf(f.kind));
		b.pose.horse = &Horse(kRoadKey + kUnder + f.id % 30000, b.key, f.pos, f.yaw, f.vel, dt, g);
		b.pose.gait = Gait::Ride; b.pose.gaitT = 1.f; b.pose.grounded = true; b.pose.armed = false;
	}
	for (const Party& p : g.roads.parties)
	{
		if (!dark || !p.out || !GetBand(p.band).light) { continue; }
		for (const Member& m : p.men) { const Fighter* f = m.fighter >= 0 ? g.duel.Find(m.fighter) : nullptr; if (f && f->Alive() && !f->aware) { if (const Body* b = Find(kFoeKey + f->id)) { Torch(*b); } break; } }
	}

	const auto Walk = [&](const Passer& q, int key, bool light)
	{
		if (Dist2D(q.pos, me) > reach) { return; }
		Body& b = Take(key, static_cast<Look>(static_cast<int>(Look::Town0) + std::clamp(q.look, 0, 5)));
		b.pose.pos = q.pos; b.pose.armed = false; b.pose.yaw = q.yaw;
		b.pose.vel = b.fresh ? Vec3() : DampV(b.pose.vel, Flat(q.vel), 8.f, dt);
		b.pose.low = q.mood == Passer::Mood::Cower;
		const float turn = Wrap180(DirYaw(me - q.pos) - q.yaw), near = Dist2D(q.pos, me);
		b.pose.talking = q.party >= 0 && g.barter == q.party && key < kRoadKey + kKeeper && near < 400.f;
		b.pose.look = near < 800.f && std::fabs(turn) < 110.f ? Clamp(turn, -65.f, 65.f) : 0.f;
		b.pose.act = Act::Free;
		if (const float lies = q.party >= 0 && key < kRoadKey + kKeeper ? g.Lies(kParties + q.party) : -1.f; lies >= 0.f) { b.pose.act = Act::Dead; b.pose.t = lies; b.pose.low = false; b.pose.look = 0.f; }
		if (light) { Torch(b); }
	};
	for (const Passer& q : g.passers) { Walk(q, kRoadKey + (q.party % 1200) * 8 + q.man % 8, q.light && dark); }
	for (size_t i = 0; i < g.keepers.size(); ++i) { Walk(g.keepers[i], kRoadKey + kKeeper + g.keepers[i].party % 9000, true); }

	// The hooks beside the roads: a post with an arm, a box at its foot, and when a light hangs there, those who have come to it.
	for (size_t i = 0; i < g.roads.havens.size(); ++i)
	{
		const Traffic::Haven& h = g.roads.havens[i];
		if (Dist2D(h.pos, me) > reach * 1.6f) { continue; }
		const int key = kHook + static_cast<int>(i) * 8, guests = g.Guests(h);
		const bool lit = g.Hung(h);
		const Vec3 arm = YawDir(h.yaw);
		Model_(key, Piece::BeamPole, h.pos, {88.f, h.yaw, 0.f}, {0.95f, 0.8f, 0.8f});
		Model_(key + 1, Piece::BeamPole, h.pos + Vec3(0.f, 0.f, 236.f) - arm * 12.f, {0.f, h.yaw, 0.f}, {0.24f, 0.5f, 0.5f});
		Model_(key + (lit ? 2 : 3), lit ? Piece::LampLit : Piece::Rope, h.pos + arm * 62.f + Vec3(0.f, 0.f, lit ? 150.f : 190.f), {0.f, h.yaw, 0.f}, lit ? Vec3(0.55f, 0.55f, 0.55f) : Vec3(0.05f, 0.5f, 0.5f));
		const bool open = g.prog.facts.count(h.id + "-box") > 0;
		Model_(key + (open ? 4 : 5), open ? Piece::ChestOpen : Piece::Chest, h.box, {0.f, h.yaw, 0.f}, {0.7f, 0.7f, 0.7f});
		if (lit) { lights.push_back(h.pos + arm * 62.f + Vec3(0.f, 0.f, 205.f)); }
		for (int k = 0; lit && k < guests; ++k)
		{
			Passer q; q.party = -1; q.look = (static_cast<int>(i) + k * 2) % 6; q.pos = h.pos + YawDir(h.yaw + 110.f + 50.f * static_cast<float>(k)) * 150.f; q.yaw = DirYaw(h.pos - q.pos); q.mood = k == 1 ? Passer::Mood::Stand : Passer::Mood::Cower;
			const float z = g.probe->Ground(q.pos + Vec3(0.f, 0.f, 110.f), 300.f); if (z > -1e8f) { q.pos.z = z; }
			Walk(q, kRoadKey + kKeeper + 9000 + static_cast<int>(i) * 4 + k, false);
		}
	}

	for (const Cart& c : g.carts)
	{
		if (Dist2D(c.pos, me) > reach) { continue; }
		const int n = c.id % 20000;
		const Vec3 ahead = YawDir(c.yaw), side = YawRight(c.yaw);
		const auto Low = [&](Vec3 p) { const float z = g.probe->Ground(p + Vec3(0.f, 0.f, 130.f), 420.f); if (z > -1e8f) { p.z = z; } return p; };
		if (c.kind == Cart::Kind::Loose) { Horse(kRoadKey + kPulls + n, 0, c.pos, c.yaw, c.vel, dt, g); continue; }
		if (c.kind == Cart::Kind::Pack)
		{
			const HorseRig& h = Horse(kRoadKey + kPulls + n, 0, c.pos, c.yaw, c.vel, dt, g);
			const Vec3 seat = GetShape(h.Who()).seat;
			for (int i = 0; i < 2; ++i) { const float s = i ? 1.f : -1.f; Model_(kLoad + n * 4 + i, Piece::Sacks, h.On(HB::Loin, seat + Vec3(-22.f, s * 34.f, -44.f)), {0.f, c.yaw, s * 62.f}, {0.62f, 0.44f, 0.62f}); }
			Model_(kLoad + n * 4 + 2, Piece::Sacks, h.On(HB::Loin, seat + Vec3(-20.f, 0.f, -2.f)), {0.f, c.yaw + 90.f, 0.f}, {0.5f, 0.42f, 0.5f});
			continue;
		}
		const Party* p = c.party >= 0 && c.party < static_cast<int>(g.roads.parties.size()) ? &g.roads.parties[static_cast<size_t>(c.party)] : nullptr;
		const bool covered = p && (p->band == Band::Merchant || p->band == Band::Caravan);
		if (c.kind == Cart::Kind::Broken)
		{
			// It lies on one side where a wheel used to be, and what was on it lies beside it.
			Model_(kLoad + n * 4, Piece::Cart, c.pos + side * 20.f - Vec3(0.f, 0.f, 26.f), {-7.f, c.yaw, 27.f}, {1.f, 1.f, 1.f});
			if (!c.empty) { Model_(kLoad + n * 4 + 1, Piece::Sacks, Low(c.pos + side * 175.f - ahead * 40.f), {0.f, c.yaw + 50.f, 0.f}, {0.7f, 0.7f, 0.7f}); }
			Model_(kLoad + n * 4 + 2, Piece::Litter, Low(c.pos - side * 130.f + ahead * 70.f) + Vec3(0.f, 0.f, 2.f), {0.f, c.yaw * 3.f, 0.f}, {1.f, 1.f, 1.f});
			continue;
		}
		const float nose = covered ? 200.f : 170.f, tail = covered ? 170.f : 110.f, reins = covered ? 335.f : 262.f;
		const float up = Low(c.pos + ahead * nose).z, down = Low(c.pos - ahead * tail).z;
		Model_(kLoad + n * 4, covered ? Piece::CoveredCart : Piece::Cart, {c.pos.x, c.pos.y, Lerp(down, up, tail / (nose + tail))}, {std::atan2(up - down, nose + tail) / kDeg, c.yaw, 0.f}, {1.f, 1.f, 1.f});
		Horse(kRoadKey + kPulls + n, 0, Low(c.pos + ahead * reins), c.yaw, c.vel, dt, g);
	}

	// A board nailed to a post, or a stone that somebody sharpened something on. Tracks are drawn on the ground.
	for (size_t i = 0; i < g.roads.clues.size(); ++i)
	{
		const Traffic::Clue& c = g.roads.clues[i];
		if (c.kind > 1 || Dist2D(c.pos, me) > kFar || !g.ClueShown(c)) { continue; }
		const int key = kClue + static_cast<int>(i) * 4;
		const float yaw = 57.f * static_cast<float>(i);
		if (c.kind == 1) { Model_(key, Piece::Rock, c.pos + YawDir(yaw) * 95.f, {0.f, yaw, 0.f}, {0.62f, 0.62f, 0.95f}); continue; }
		const Vec3 post = c.pos + YawDir(yaw) * 70.f;
		Model_(key, Piece::BeamPole, post, {88.f, yaw, 0.f}, {0.62f, 0.6f, 0.6f});
		Model_(key + 1, Piece::Slab, post - YawDir(yaw) * 7.f + Vec3(0.f, 0.f, 142.f), {90.f, yaw + 180.f, 0.f}, {0.14f, 0.19f, 0.10f});
	}
}
} // namespace ab
