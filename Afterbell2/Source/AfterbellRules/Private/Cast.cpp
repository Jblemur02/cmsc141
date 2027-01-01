#include "ab/Cast.h"
#include "ab/East.h"

namespace ab
{
const Body* Cast::Find(int key) const
{
	for (const std::unique_ptr<Body>& b : bodies) { if (b->key == key) { return b.get(); } }
	return nullptr;
}
Body& Cast::Take(int key, Look look)
{
	for (const std::unique_ptr<Body>& b : bodies)
	{
		if (b->key != key) { continue; }
		if (b->look != look) { b->look = look; b->anim.Reset(look); b->fresh = true; }
		b->seen = true;
		return *b;
	}
	bodies.push_back(std::make_unique<Body>());
	Body& b = *bodies.back();
	b.key = key; b.look = look; b.seen = true;
	b.anim.Reset(look);
	return b;
}

void Cast::Ghost(const Game& g, const Event& e)
{
	const Fighter* f = g.duel.Find(e.a);
	const bool foe = e.b == 1 && f;
	if (foe && Dist2D(f->pos, g.stride.pos) > kFar) { return; }
	const Look look = foe ? (f->IsBoss() ? LookOf(f->boss) : LookOf(f->kind)) : Look::Ren;
	Body& b = Take(kGhostKey + ghosts++, look);
	const float hit = e.v > 0.05f ? e.v : 0.f;
	b.veil = foe ? Veil::Gold : Veil::Echo;
	b.left = hit > 0.f ? hit + 0.28f : 0.45f;
	b.shadow = false; b.fade = 0.75f;
	if (foe) { b.pose = PoseOf(*f, &g.duel.boss); }
	else
	{
		const Weapon w = g.duel.hero.Current();
		b.pose = PoseOf(g.duel.hero, g.stride);
		b.ghost = GetWeapon(w).light[2];
		b.Clothe(g.prog.wardrobe);
	}
	if (foe && f->mv) { b.ghost = *f->mv; }
	b.pose.pos = e.pos; b.pose.yaw = Len2D(e.dir) > 0.01f ? DirYaw(e.dir) : b.pose.yaw; b.pose.vel = {};
	b.pose.gait = Gait::Ground; b.pose.grounded = true; b.pose.armed = true;
	b.pose.move = nullptr; b.pose.act = Act::Free;
	if (hit > 0.f && !b.ghost.strikes.empty()) { b.pose.act = Act::Attack; b.pose.move = &b.ghost; b.pose.t = std::max(0.f, b.ghost.FirstHit() - hit); b.pose.hold = b.ghost.total; }
	b.main = b.pose.main; b.off = b.pose.off;
}

/** Poses one animal. Gives back its skeleton when Ren sits on it. */
const HorseRig* Cast::Animal(float dt, const Game& g, const Steed& s, int key)
{
	const Vec3 me = g.stride.pos;
	const bool own = key == kSteedKey, ridden = own && g.stride.Riding() && s.state == Ride::Ridden;
	Body& b = Take(key, LookOf(s.who));
	if (!b.steed) { b.steed = std::make_unique<HorseRig>(); b.steed->Reset(s.who); }
	if (b.steed->Who() != s.who) { b.steed->Reset(s.who); }
	HorseInput in;
	in.pos = ridden ? me : s.pos; in.yaw = ridden ? g.stride.yaw : s.yaw; in.ridden = ridden;
	const Vec3 v = ridden ? g.stride.vel : s.vel;
	in.pace = Dot(Flat(v), YawDir(in.yaw)); in.side = Dot(Flat(v), YawRight(in.yaw)); in.rise = v.z;
	in.turn = ridden ? g.stride.Turning() : s.turn; in.grounded = !ridden || g.stride.grounded; in.braking = ridden && g.stride.Braking();
	if (ridden) { in.beat = g.stride.HoofBeat(); }
	in.minding = !ridden && Dist2D(me, in.pos) < 1500.f; in.mind = me + Vec3(0.f, 0.f, 160.f);
	for (const StepEvent& e : g.steps) { if (e.type == (own ? Step::Rear : Step::Shy)) { b.steed->Rear(); } }
	b.steed->Tick(dt, in, g.probe);
	b.pose.pos = in.pos; b.pose.yaw = in.yaw; b.pose.vel = v; b.fade = Approach(b.fresh ? 0.f : b.fade, 1.f, dt * 6.f);
	for (const HorseRig::Fall& f : b.steed->falls)
	{
		const float water = g.WaterLevel(f.pos);
		const Stuff on = StuffAt(f.pos, ridden ? g.stride.floorTags : 0u, water);
		hooves.push_back({f.pos, f.force, Len2D(v), g.duel.raining || water > f.pos.z, on == Stuff::Stone && g.duel.raining ? Stuff::Water : on, s.who});      // rain stands on paving
	}
	return ridden ? b.steed.get() : nullptr;
}

void Cast::Redress(const Game& g, float dt)
{
	for (const std::unique_ptr<Body>& b : bodies)
	{
		if (b->key != kHeroKey) { continue; }
		b->Clothe(g.prog.wardrobe);
		// What hangs from it hangs at once, and stirs a little while he looks at himself. He stands, however fast he was.
		if (dt > 0.f) { PoseInput still = b->pose; still.vel = {}; b->cloth.Tick(dt, b->dress, b->fitting, b->anim, still); }
	}
}

void Cast::Tick(float dt, const Game& g)
{
	for (const std::unique_ptr<Body>& b : bodies) { b->seen = false; }
	models.clear(); hooves.clear(); lights.clear();
	const Vec3 me = g.stride.pos;

	// Whoever is sent off, or won, only changes places with the other one. The body goes along, so nothing blinks.
	{
		Body *a = nullptr, *b = nullptr;
		for (const std::unique_ptr<Body>& p : bodies) { if (p->key == kSteedKey) { a = p.get(); } else if (p->key == kGuestKey) { b = p.get(); } }
		const auto Fits = [](const Body* p, const Steed& s) { return p && s.Out() && p->look == LookOf(s.who); };
		if ((Fits(a, g.guest) || Fits(b, g.steed)) && !Fits(a, g.steed) && !Fits(b, g.guest)) { if (a) { a->key = kGuestKey; } if (b) { b->key = kSteedKey; } }
	}
	// The animals first, because the rider sits on a back as it is this frame.
	const HorseRig* under = g.steed.Out() ? Animal(dt, g, g.steed, kSteedKey) : nullptr;
	if (g.guest.Out() && Dist2D(g.guest.pos, me) < kFar) { Animal(dt, g, g.guest, kGuestKey); }
	{
		Body& b = Take(kHeroKey, Look::Ren);
		b.pose = PoseOf(g.duel.hero, g.stride);
		b.pose.horse = under; b.pose.loaded = g.load >= 0; b.pose.bears = !g.quests.hands.empty(); b.pose.low = b.pose.low || g.helping >= 0;
		b.main = b.pose.main; b.off = b.pose.off; b.awake = g.duel.hero.awake;
		b.halo = g.duel.hero.Awake(Weapon::TollGlaive);
		b.Clothe(g.prog.wardrobe);
		b.pose.vel = g.stride.vel + g.duel.hero.vel;
	}

	// The ferry leaves with her aboard and waits above the clouds until it is answered.
	const Vec3 way = g.world->ferryTo - g.world->ferryFrom, boat = g.Ferry();
	if (!g.world->layers.test(static_cast<size_t>(Layer::FerryGone)) && Len2D(way) > 1.f && g.Clock() < 170.0 && !g.prog.Has(Boss::Bellkeeper))
	{
		const float yaw = DirYaw(way), bob = 9.f * std::sin(static_cast<float>(std::fmod(g.Clock(), 1000.0)) * 0.9f);
		models.push_back({kSisterKey, false, static_cast<int>(Piece::Ferry), boat + Vec3(0.f, 0.f, bob), {0.f, yaw, 0.f}, {1.f, 1.f, 1.f}, Veil::None});
		Body& b = Take(kSisterKey, Look::Sister);
		b.pose = PoseInput();
		b.pose.pos = boat - YawDir(yaw) * 640.f + Vec3(0.f, 0.f, bob + 62.f); b.pose.yaw = DirYaw(me - boat); b.pose.talking = g.phase == Phase::Intro; b.pose.armed = false;
	}

	for (const Fighter& f : g.duel.foes)
	{
		if (Dist2D(f.pos, me) > kFar * 1.4f) { continue; }
		const ArmorSet old = WornBy(g, f);
		Body& b = Take(kFoeKey + f.id, old != ArmorSet::Count ? Look::Ren : f.IsBoss() ? LookOf(f.boss) : LookOf(f.kind));
		if (old != ArmorSet::Count) { for (int i = 0; i < kGearSlots; ++i) { b.dress[i] = static_cast<int8_t>(old); b.fitting[i] = 2; } }
		b.pose = PoseOf(f, &g.duel.boss); b.pace = g.duel.Lag(f);
		b.main = b.pose.main; b.off = b.pose.off; b.shadow = f.shadow;
		b.veil = f.kind == Foe::Copy ? Veil::Violet : Veil::None;
		const float want = f.act == Act::Dead ? (f.keep ? (f.stowed ? 0.25f : 1.f) : Clamp01(1.6f - f.t)) : (f.hidden && f.reveal <= 0.f ? (f.boss == Boss::BasketMaker ? 0.f : 0.10f) : 1.f);
		b.fade = Approach(b.fresh ? want : b.fade, want, dt * 5.f);
	}

	Strangers(dt, g);
	EastModels(g, models);

	// What changes in an outpost: the strongbox, the flag, the spare key and the stall.
	for (size_t i = 0; i < g.world->outposts.size(); ++i)
	{
		const Outpost& o = g.world->outposts[i];
		if (Dist2D(o.pos, me) > kFar * 2.f + o.radius) { continue; }
		const int key = kGhostKey - 300000 + static_cast<int>(i) * 8;
		const bool free = g.prog.freed.count(o.id) > 0, open = g.prog.looted.count(o.id) > 0;
		const auto Show = [&](int k, Piece p, const Vec3& at, float yaw, float s) { models.push_back({key + k, false, static_cast<int>(p), at, {0.f, yaw, 0.f}, {s, s, s}, Veil::None}); };
		Show(open ? 1 : 0, open ? Piece::ChestOpen : Piece::Chest, o.chest, o.chestYaw, 1.f);
		if (free) { Show(2, Piece::SerpentBanner, o.banner + Vec3(0.f, 0.f, 610.f), o.bannerYaw, 1.6f); Show(3, Piece::Stall, o.stand, o.standYaw, 1.f); }
		else { Show(4, Piece::Banner, o.banner, o.bannerYaw, 1.f); }
		if (!free && !open && !g.prog.keys.count(o.id)) { Show(5, Piece::Chest, o.spare, 40.f, 0.24f); }
		// The weapon of the place hangs across a rack of its own, and the rack stays when it is gone.
		if (o.arm == Weapon::Count) { continue; }
		Item(kGhostKey - 570000 + static_cast<int>(i) * 4, "rack", o.rack, o.rackYaw);
		if (g.prog.racks.count(o.id)) { continue; }
		const KitMesh& arm = GetGear(static_cast<Gear>(o.arm));
		const Vec3 mid((arm.lo.x + arm.hi.x) * 0.5f, 0.f, 0.f);
		const float high = std::max(84.f, (arm.hi.y - arm.lo.y) * 0.5f + 16.f);
		models.push_back({key + 6, true, static_cast<int>(o.arm), o.rack + Vec3(0.f, 0.f, high) + YawDir(o.rackYaw) * 12.f - YawRight(o.rackYaw) * mid.x, {0.f, o.rackYaw + 90.f, 72.f}, {1.f, 1.f, 1.f}, Veil::None});
	}

	// People, animals and spirits. The nearest ones win when a square is crowded.
	std::vector<std::pair<float, int>> close;
	for (size_t i = 0; i < g.world->things.size(); ++i)
	{
		const Thing& t = g.world->things[i];
		if (!Near(t, me, kFar + 3000.f) || !g.ThingShown(i)) { continue; }
		const float d = Dist2D(g.ThingWay(i), me);
		switch (t.kind)
		{
		case ThingKind::Resident: case ThingKind::LostSpirit: case ThingKind::Evacuee: case ThingKind::Chorister: if (d < kFar) { close.push_back({d, static_cast<int>(i)}); } break;
		case ThingKind::Relic:
			if (t.text == "cat") { if (d < kFar) { close.push_back({d, static_cast<int>(i)}); } }
			else if (t.text == "hook") { models.push_back({kThingKey + static_cast<int>(i), true, static_cast<int>(Gear::Hook), t.pos + Vec3(0.f, 0.f, 24.f), {-70.f, t.yaw, 0.f}, {1.f, 1.f, 1.f}, Veil::None}); }
			else if (t.text == "case") { models.push_back({kThingKey + static_cast<int>(i), false, static_cast<int>(Piece::Chest), t.pos, {0.f, t.yaw, 0.f}, {0.62f, 0.62f, 0.62f}, Veil::None}); }
			else if (t.text == "stave") { models.push_back({kThingKey + static_cast<int>(i), false, static_cast<int>(Piece::DeadTree), t.pos + Vec3(0.f, 0.f, 14.f), {-78.f, t.yaw, 0.f}, {0.24f, 0.24f, 0.24f}, Veil::None}); }
			else if (t.text != "dummy") { Item(kGhostKey - 520000 + static_cast<int>(i) * 4, t.text, t.pos, t.yaw); }
			break;
		case ThingKind::Supply: models.push_back({kThingKey + static_cast<int>(i), false, static_cast<int>(Piece::CedarSmall), t.pos, {0.f, static_cast<float>(i * 67 % 360), 0.f}, {0.16f, 0.16f, 0.09f}, Veil::None}); break;
		default: break;
		}
	}
	std::sort(close.begin(), close.end());
	if (close.size() > static_cast<size_t>(kMostThings)) { close.resize(static_cast<size_t>(kMostThings)); }
	for (const std::pair<float, int>& c : close)
	{
		const size_t i = static_cast<size_t>(c.second);
		const Thing& t = g.world->things[i];
		Body& b = Take(kThingKey + c.second, LookOf(t));
		const Vec3 p = g.ThingPos(i);
		const Vec3 v = b.fresh || dt <= 0.f ? Vec3() : (p - b.last) * (1.f / dt);
		b.last = p;
		b.pose.pos = p; b.pose.armed = false;
		b.pose.vel = Len2D(v) > 700.f ? Vec3() : DampV(b.pose.vel, Flat(v), 8.f, dt);
		const bool moves = Len2D(b.pose.vel) > 25.f;
		b.pose.yaw = moves ? DirYaw(b.pose.vel) : i < g.folk.size() && g.folk[i].mood != Folk::Mood::Stroll ? g.folk[i].yaw : t.yaw;
		const float turn = Wrap180(DirYaw(me - p) - b.pose.yaw);
		b.pose.talking = g.prompt.thing == c.second && g.prompt.verb == Verb::Talk;
		if (b.pose.talking && !moves) { b.pose.yaw += Clamp(turn, -60.f, 60.f); }
		b.pose.look = c.first < 700.f && std::fabs(turn) < 110.f ? Clamp(turn, -65.f, 65.f) : 0.f;
		b.pose.act = Act::Free;
		if (const float lies = g.LiesThing(c.second); lies >= 0.f) { b.pose.act = Act::Dead; b.pose.t = lies; b.pose.vel = {}; b.pose.look = 0.f; }
		b.veil = t.kind == ThingKind::LostSpirit || t.look == 23 ? Veil::Pale : Veil::None;
		b.shadow = b.veil == Veil::None;
		b.fade = b.veil == Veil::Pale ? 0.7f : 1.f;
	}

	Story(dt, g);
	for (const Event& e : g.events)
	{
		if (e.type == Ev::EchoSpawn) { Ghost(g, e); }
		// What the blow went through: he himself, still standing there for as long as the others are slow.
		if (e.type == Ev::PerfectDodge) { Event shape = e; shape.a = -1; shape.b = 0; shape.v = 0.f; Ghost(g, shape); bodies.back()->left = e.v; }
	}

	Fieldworks(g);
	Reaches(g);
	Courses(g);
	Craft(g);
	// Props that the duel creates.
	for (const Prop& p : g.duel.props)
	{
		if (!p.alive || p.life <= 0.f || Dist2D(p.pos, me) > kFar) { continue; }
		Piece piece = Piece::Count;
		Veil veil = Veil::None;
		switch (p.kind)
		{
		case PropKind::WebAnchor: piece = Piece::Barrel; veil = Veil::Pale; break;
		case PropKind::DeadTree: piece = Piece::DeadTree; break;
		case PropKind::ChainLink: piece = Piece::Bollard; veil = p.open ? Veil::Gold : Veil::None; break;
		case PropKind::Vent: piece = Piece::Chimney; break;
		case PropKind::Slab: piece = Piece::Slab; break;
		case PropKind::Pillar: piece = Piece::Column; break;
		case PropKind::Barrier: piece = Piece::Wall; veil = Veil::Echo; break;
		case PropKind::Decoy: case PropKind::TideMark:
		{
			Body& b = Take(kGhostKey - 1 - p.id, Look::Ren);
			if (b.fresh) { b.pose = PoseOf(g.duel.hero, g.stride); b.pose.act = Act::Free; b.pose.move = nullptr; b.pose.gait = Gait::Ground; b.pose.grounded = true; b.pose.vel = {}; }
			b.pose.pos = p.pos; b.main = b.pose.main; b.off = b.pose.off; b.Clothe(g.prog.wardrobe);
			b.veil = Veil::Echo; b.shadow = false; b.fade = 0.55f * Clamp01(p.life * 3.f);
			break;
		}
		default: break;
		}
		if (piece == Piece::Count) { continue; }
		const KitMesh& k = GetPiece(piece);
		const float wide = std::max(std::max(k.hi.x, -k.lo.x), 1.f), deep = std::max(std::max(k.hi.y, -k.lo.y), 1.f), tall = std::max(k.hi.z, 1.f);
		Vec3 s(p.radius / wide, p.radius / deep, p.height / tall);
		if (piece == Piece::DeadTree) { const float u = p.height / tall; s = {u, u, u}; }
		if (piece == Piece::Slab) { s.z = 1.4f; }
		if (piece == Piece::Wall) { s = {0.4f, p.radius / deep, p.height / tall}; }
		Vec3 at = p.pos;
		if (piece == Piece::Slab) { at.z += 12.f; }
		models.push_back({kGhostKey - 100000 + p.id, false, static_cast<int>(piece), at, {0.f, p.yaw, 0.f}, s, veil});
	}
	// Rafts, lifts and the ropes that hold them.
	for (size_t i = 0; i < g.cars.size(); ++i)
	{
		const Game::Car& car = g.cars[i];
		const Carrier& c = g.world->carriers[static_cast<size_t>(car.carrier)];
		if (Dist2D(car.pos, me) > 160000.f || !g.world->layers.test(static_cast<size_t>(c.layer))) { continue; } // two dozen lights at most, and a lantern on the river is seen from the hills
		models.push_back({kGhostKey - 400000 + static_cast<int>(i) * 2, false, static_cast<int>(c.car), car.pos, {0.f, car.yaw, 0.f}, {1.f, 1.f, 1.f}, Veil::None});
		if (c.rope > 0.f) { models.push_back({kGhostKey - 400000 + static_cast<int>(i) * 2 + 1, false, static_cast<int>(Piece::LiftRope), {car.pos.x, car.pos.y, c.rope}, {}, {1.f, 1.f, std::max(0.05f, (c.rope - car.pos.z - 505.f) / 1000.f)}, Veil::None}); }
	}
	// The flags of the salt road turn to the coming wind, hang while it is calm and stream when it blows.
	const float turn = 1.f - std::exp(-1.8f * dt), lift = 1.f - std::exp(-3.2f * dt);
	vane += Wrap180(g.WindYaw() - vane) * turn; stream += (g.WindForce() - stream) * lift;
	for (size_t i = 0; i < g.masts.size(); ++i)
	{
		if (Dist2D(g.masts[i].pos, me) > 90000.f) { continue; }
		const float sway = 3.f * std::sin(static_cast<float>(g.Clock()) * (1.1f + 2.6f * stream) + static_cast<float>(i));
		models.push_back({kGhostKey - 410000 + static_cast<int>(i), false, static_cast<int>(Piece::WindFlag), g.masts[i].pos, {-46.f + 50.f * stream + sway, vane + sway * 1.6f, 0.f}, g.masts[i].scale, Veil::None});
	}
	Delta(g);
	Reed(g);

	for (size_t i = 0; i < bodies.size();)
	{
		Body& b = *bodies[i];
		if (b.key >= kGhostKey) { b.seen = b.left > 0.f; b.left -= dt; b.pose.t += dt; if (b.left < 0.25f) { b.fade = std::min(b.fade, std::max(b.left, 0.f) * 3.f); } }
		if (!b.seen) { b.fade -= dt * 3.f; if (b.fade <= 0.f || b.key == kSisterKey) { bodies[i] = std::move(bodies.back()); bodies.pop_back(); continue; } }
		if (b.steed) { b.fresh = false; ++i; continue; }
		// Whoever is on his way out of the picture may have lost the horse under him: it can go first, and its bones with it.
		if (b.pose.horse && std::none_of(bodies.begin(), bodies.end(), [&b](const std::unique_ptr<Body>& o) { return o->steed.get() == b.pose.horse; })) { b.pose.horse = nullptr; }
		b.anim.Tick(dt * b.pace, b.pose, b.key == kHeroKey || Dist2D(b.pose.pos, me) < 2500.f ? g.probe : nullptr);
		if (b.look == Look::Ren) { b.cloth.Tick(dt * b.pace, b.dress, b.fitting, b.anim, b.pose); }
		b.fresh = false;
		++i;
	}

	Ranged(dt, g);

	// What holds the Keel Eater: a chain from every post that still stands to the iron round his chest. When a post breaks its chain drops and lies there.
	const Fighter* keel = nullptr;
	for (const Fighter& f : g.duel.foes) { if (f.IsBoss() && f.boss == Boss::KeelEater && f.act != Act::Dead) { keel = &f; } }
	const Body* bound = keel && g.duel.boss.chained ? Find(kFoeKey + keel->id) : nullptr;
	for (Shackle& s : shackles) { s.seen = false; }
	for (const Prop& p : g.duel.props)
	{
		if (p.kind != PropKind::ChainLink || p.life <= 0.f) { continue; }
		Shackle* s = nullptr;
		for (Shackle& each : shackles) { if (each.post == p.id) { s = &each; } }
		const float low = p.pos.z + 7.f;
		if (bound && p.alive)
		{
			if (!s) { shackles.push_back({}); s = &shackles.back(); s->post = p.id; }
			const Frame3 chest = bound->anim.World(Joint::Chest);
			s->from = p.pos + Vec3(0.f, 0.f, p.height * 0.62f);
			const Vec3 to = s->from - chest.pos, side = Norm(Vec3(Dot(to, chest.m.x) / 21.f, Dot(to, chest.m.y) / 27.f, 0.f), {1.f, 0.f, 0.f});
			s->ring = chest.Apply(Vec3(side.x * 21.f, side.y * 27.f, 16.f) * GetFigure(bound->look).scale);
			s->t = 0.f; s->seen = true;
			Chain(s->from, s->ring, std::max(Len(s->ring - s->from) * 1.04f, 1000.f), p.pos.z, kGhostKey - 150000 + p.order * 64, models);
		}
		else if (s && s->t < kChainLies)
		{
			s->t += dt; s->seen = true;
			const float fall = 490.f * s->t * s->t;
			const Vec3 a(s->from.x, s->from.y, p.alive ? s->from.z : std::max(low, s->from.z - fall)), b(s->ring.x, s->ring.y, std::max(low, s->ring.z - fall));
			Chain(a, b, std::max(Len(s->ring - s->from) * 1.04f, 1000.f), p.pos.z, kGhostKey - 150000 + p.order * 64, models);
		}
	}
	shackles.erase(std::remove_if(shackles.begin(), shackles.end(), [](const Shackle& s) { return !s.seen; }), shackles.end());

	// Reins run past the neck to her hands, or lie over it when nobody holds them.
	for (const std::unique_ptr<Body>& p : bodies)
	{
		if (!p->steed) { continue; }
		const Body* rider = under == p->steed.get() ? Find(kHeroKey) : p->rider ? Find(p->rider) : nullptr;
		// Both hands on a bow: the reins lie on the neck.
		if (rider && (rider->pose.act == Act::Aim || rider->pose.act == Act::Reload) && rider->pose.aim.style != Style::Thrown) { rider = nullptr; }
		for (int i = 0; i < 2; ++i) { Rein(*p->steed, i, rider ? &rider->anim : nullptr, rider && rider->pose.armed, p->rein[i]); }
	}
}
void Cast::Rein(const HorseRig& h, int i, const Animator* rider, bool armed, Ribbon& r)
{
	const HorseShape& s = GetShape(h.Who());
	const float side = i ? 1.f : -1.f;
	const Vec3 bit = h.On(s.collar ? HB::Neck1 : HB::Head, {s.bit.x, side * s.bit.y, s.bit.z});
	const Vec3 end = rider ? rider->Rein(i == 0 || armed) : h.On(HB::Chest, s.horn + Vec3(-3.f, side * 1.5f, 2.f));
	// From a collar they run straight back, from a bit they go round the neck.
	const Vec3 past = s.collar ? (bit + end) * 0.5f - Vec3(0.f, 0.f, rider ? 3.f : 7.f) : h.On(HB::Neck2, Mix(s.neck[1], s.neck[2], 0.4f) + Vec3(0.f, side * 15.f, rider ? 2.f : -7.f)), pull = past * 2.f - (bit + end) * 0.5f;
	r.width = 2.2f; r.p.resize(13);
	for (size_t k = 0; k < r.p.size(); ++k) { const float t = static_cast<float>(k) / 12.f, u = 1.f - t; r.p[k] = bit * (u * u) + pull * (2.f * u * t) + end * (t * t); }
}

void Cast::Chain(const Vec3& from, const Vec3& to, float length, float floor, int key, std::vector<Model>& out)
{
	const float span = Len(to - from);
	if (span < 1.f) { return; }
	// A shallow arc is longer than its chord by 8/3 of the sag squared over the span.
	const float sag = std::sqrt(std::max(length - span, 0.f) * span * 0.375f);
	constexpr float kScale = 1.7f, kRun = kChainRun * kScale;
	constexpr int kFine = 64;
	const float low = floor + 7.f;
	Vec3 last = from, at = from;
	float left = kRun;
	int n = 0;
	const auto Lay = [&](const Vec3& a, const Vec3& b) { const Vec3 d = b - a; out.push_back({key + n, true, static_cast<int>(Gear::AnchorChain), a, {std::atan2(d.z, Len2D(d)) / kDeg, DirYaw(d), 0.f}, {Len(d) / kChainRun, kScale, kScale}, Veil::None}); ++n; };
	for (int i = 1; i <= kFine && n < 40; ++i)
	{
		const float t = static_cast<float>(i) / static_cast<float>(kFine);
		Vec3 next = Mix(from, to, t); next.z = std::max(next.z - 4.f * sag * t * (1.f - t), std::min(low, next.z));
		while (Len(next - at) >= left && n < 40) { at = at + Norm(next - at) * left; Lay(last, at); last = at; left = kRun; }
		left -= Len(next - at); at = next;
	}
	if (Len(to - last) > 12.f && n < 40) { Lay(last, to); }
}

void Cast::Cloth(const Ribbon& r, MeshPart& out)
{
	const size_t n = r.p.size();
	if (n < 2) { return; }
	// A strap is two points wide. Cloth gets a crease across it, a curve between its links and a torn end.
	const size_t cols = r.fold > 0.f ? 7 : 2, fine = r.fold > 0.f ? 3 : 1, rows = (n - 1) * fine + 1;
	const uint32_t base = static_cast<uint32_t>(out.pos.size()), wide = static_cast<uint32_t>(cols);
	Vec3 side(0.f, 1.f, 0.f), before = r.p[0];
	float along = 0.f;
	for (size_t i = 0; i < rows; ++i)
	{
		const size_t k = std::min(i / fine, n - 2);
		const float f = static_cast<float>(i - k * fine) / static_cast<float>(fine), t = static_cast<float>(i) / static_cast<float>(rows - 1);
		const Vec3 &b = r.p[k], &c = r.p[k + 1], a = k > 0 ? r.p[k - 1] : b, d = k + 2 < n ? r.p[k + 2] : c;
		const Vec3 at = (b * 2.f + (c - a) * f + (a * 2.f - b * 5.f + c * 4.f - d) * (f * f) + (b * 3.f - a - c * 3.f + d) * (f * f * f)) * 0.5f;
		const Vec3 dir = Norm((c - a) + (a * 2.f - b * 5.f + c * 4.f - d) * (2.f * f) + (b * 3.f - a - c * 3.f + d) * (3.f * f * f), Norm(c - b, {0.f, 0.f, -1.f}));
		// Cloth hangs with its width level, so it reads from behind and from the side.
		Vec3 s = Cross(dir, Vec3(0.f, 0.f, 1.f));
		if (Len(s) < 0.2f) { s = side; }
		const float keep = std::pow(0.6f, 1.f / static_cast<float>(fine));
		side = Norm(side * keep + Norm(s) * (Dot(s, side) < 0.f ? keep - 1.f : 1.f - keep));
		const float w = r.width * (r.fold > 0.f ? 0.45f + 0.75f * std::sqrt(t) - 0.28f * t * t * t : 0.75f + 0.45f * t) * 0.5f;
		const Vec3 nrm = Norm(Cross(dir, side));
		along += Dist(at, before); before = at;
		for (size_t j = 0; j < cols; ++j)
		{
			const float u = 2.f * static_cast<float>(j) / static_cast<float>(cols - 1) - 1.f, tear = r.fold > 0.f ? std::pow(t, 9.f) * (6.f * std::sin(static_cast<float>(j) * 2.4f + r.width) + (j % 2 ? 5.f : -4.f)) : 0.f;
			const float bend = r.fold * (std::sin(u * 3.6f + t * 5.f + r.width) + 0.55f * std::sin(u * 7.5f - t * 9.f)) * (0.35f + 0.65f * t);
			out.pos.push_back(at + side * (u * w * (1.f - 0.05f * std::fabs(bend))) + nrm * bend + dir * tear);
			out.nrm.push_back(nrm); out.uv.push_back({(u + 1.f) * w / 40.f, along / 40.f});
		}
		if (i + 1 < rows)
		{
			for (uint32_t j = 0; j + 1 < wide; ++j) { const uint32_t q = base + static_cast<uint32_t>(i) * wide + j; for (const uint32_t v : {q, q + 1, q + wide, q + wide, q + 1, q + wide + 1}) { out.idx.push_back(v); } }
		}
	}
	if (r.fold <= 0.f) { return; }
	// The creases turn the light.
	const auto P = [&](size_t i, size_t j) -> const Vec3& { return out.pos[base + i * cols + j]; };
	for (size_t i = 0; i < rows; ++i)
	{
		for (size_t j = 0; j < cols; ++j)
		{
			Vec3& v = out.nrm[base + i * cols + j];
			const Vec3 made = Norm(Cross(P(std::min(i + 1, rows - 1), j) - P(i > 0 ? i - 1 : 0, j), P(i, std::min(j + 1, cols - 1)) - P(i, j > 0 ? j - 1 : 0)), v);
			v = Dot(made, v) < 0.f ? -made : made;
		}
	}
}
} // namespace ab
