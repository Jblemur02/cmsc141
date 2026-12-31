// Ochre Expanse: six weapons for dry wells, saddles, sand and a low sun.
#include "ArmsSecond.h"

namespace ab
{
using namespace second;
namespace
{
/** Loose sand under him: the expanse is made of it. Dry ground anywhere gives a little dust. */
float Dust(const SignCall& c) { return c.Water() || c.Rain() || c.Snow() ? 0.f : c.On(Region::OchreExpanse) ? 1.f : 0.6f; }

// ---- Well Diver: pull a hanging bucket down as a moving piece of cover ----

constexpr int kBucket = 1;           // GroundMark::kind of what hangs on the chain
bool Hangs(const Fighter& f) { return SignCall::Movable(f) && f.kind != Foe::Dummy; }
bool Bucket(MeleeCall& c, WorldThing& out) { return c.Ask("bucket", Ahead(c, 220.f), 320.f, out); }
/** While he draws back, the chain says whether there is something at the other end that would come. */
void DiverHold(MeleeCall& c)
{
	if (!c.heavy || c.Ren().act != Act::Charge) { return; }
	const Fighter* f = c.Nearest(c.Ren().pos, 400.f, Hangs);
	WorldThing pail;
	if ((f && std::fabs(Side(c, f->pos)) < 50.f) || Bucket(c, pail)) { c.Arm(0.25f); }
}
void DiverCover(MeleeCall& c, const Fighter* f)
{
	for (GroundMark& g : c.duel.marks) { if (g.arm == c.weapon) { g.life = 0.f; } }
	GroundMark& g = c.Patch(Ahead(c, 85.f), 80.f, c.Mod(5.f));
	g.stops = true; g.kind = kBucket; g.high = 230.f;
	Done(c, Ahead(c, 90.f, 110.f), f);
}
void DiverHit(MeleeCall& c)
{
	if (!c.heavy || c.plunge || c.killed || !Hangs(*c.foe) || c.hits > 1) { return; }
	c.Trip(*c.foe, 1.1f);
	c.Pull(*c.foe, 320.f);
	DiverCover(c, c.foe);
}
void DiverCut(MeleeCall& c) { WorldThing pail; if (c.heavy && c.hits == 0 && Bucket(c, pail) && c.Use(pail, -YawDir(c.Ren().yaw))) { DiverCover(c, nullptr); } }
/** What hangs on the chain swings along between him and whoever shoots. */
void DiverTick(MeleeCall& c)
{
	for (GroundMark& g : c.duel.marks)
	{
		if (g.arm != c.weapon || g.kind != kBucket) { continue; }
		Vec3 way = YawDir(c.Ren().yaw);
		float near = 1400.f;
		for (const Fighter& f : c.duel.foes) { const float d = Dist2D(f.pos, c.Ren().pos); if ((SignCall::Shoots(f) || f.kind == Foe::Chanter) && f.Alive() && SignCall::Winding(f) && d < near) { near = d; way = Norm(Flat(f.pos - c.Ren().pos)); } }
		for (const Shot& s : c.duel.shots) { const Vec3 to = Flat(s.pos - c.Ren().pos); if (!s.hero && Len2D(to) < 1600.f && Dot(to, s.vel) < 0.f) { way = Norm(to); break; } }
		g.a = g.b = DampV(g.a, c.Ren().pos + way * 85.f, 16.f, c.dt);
	}
}
void DiverLook(Forge& f)
{
	// A sickle at one end of a well chain, the bucket at the other.
	f.Grip(-10.f, 8.f, 1.6f);
	f.Blade({6.f, 36.f, -26.f, 2.6f, 0.8f, 1.4f});
	f.Chain({-10.f, 0.f, 0.f}, {68.f, -26.f, 0.f}, 14.f, 4.f);
	f.Flat(f.wood, {{70.f, -12.f}, {94.f, -15.f}, {94.f, -37.f}, {70.f, -40.f}}, 11.f);
	for (const float x : {75.f, 88.f}) { f.Flat(f.metal, {{x, -11.f}, {x + 3.f, -11.f}, {x + 3.f, -41.f}, {x, -41.f}}, 12.f); }
	f.Hoop(f.metal, 66.f, -26.f, 9.f, 1.f);
}

// ---- Caravan Guard: a mounted block opens a returning slash to the opposite side ----

/** The blow came from one side of the horse. The other side is where the blade is now. On foot the turn is shorter. */
bool CaravanBlock(MeleeCall& c)
{
	const Vec3 from = c.shot ? c.shot->pos : c.foe ? c.foe->pos : c.Ren().pos - c.dir * 100.f;
	c.Mem().step = Side(c, from) < 0.f ? -1 : 1;
	c.Arm(c.in.mounted ? 2.5f : 1.3f);
	return false;
}
void CaravanSwing(MeleeCall& c)
{
	if (!c.Armed() || c.plunge) { return; }
	Move& m = *c.move;
	const float side = static_cast<float>(c.Mem().step), k = c.in.mounted ? 1.f + 0.5f * Smooth(500.f, 1900.f, c.in.pace) : 1.f, force = c.def.light[1].strikes[0].damage;
	const float at = m.LastHit(), reach = (c.in.mounted ? 350.f : 250.f) * c.Mod(1.f);
	m.id = "caravan_return";
	m.strikes.push_back(ArcOf(at + 0.05f, at + 0.17f, -side * 20.f, -side * 190.f, reach, force * 1.35f * k, 24.f * k, SF_None, 340.f));
	m.total += 0.16f; m.chainAt += 0.14f; m.cancelAt += 0.14f;
	Done(c, Ahead(c, 60.f, c.in.mounted ? 220.f : 120.f), c.foe);
}
void CaravanLook(Forge& f)
{
	// Broad and heavy at the point, with a saddle maker's bow over the hand.
	const float r = f.Reach();
	f.Grip(-9.f, 7.f, 1.6f);
	f.Guard(GuardKind::Bow, 7.f, 7.f);
	f.Blade({4.f, r - 4.f, 19.f, 2.4f, 4.4f, 1.f, 0.5f, Tip::Clip});
	f.Flat(f.trim, {{26.f, -3.5f}, {44.f, -6.f}, {46.f, -4.f}, {27.f, -1.5f}}, 1.2f);
	f.Tassel(-11.f, 20.f, Mat::ClothRed);
	f.Tassel(-9.f, 13.f, f.trim);
}

// ---- Long Road: build momentum on horseback and spend it on a single pass ----

/** A second and a half of gallop is all the weight the lance can carry. A run on foot brings half of that: enough for one long step, not for a ride through a whole row of men. */
void RoadTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	const float went = Dist2D(c.Ren().pos, m.at);
	m.at = c.Ren().pos;
	const bool rides = c.in.mounted && c.in.pace > 500.f, runs = !c.in.mounted && c.in.sprinting && Len2D(c.in.move) > 0.5f && went < 200.f;
	const float cap = c.in.mounted ? 1.f : 0.5f;
	if (rides) { m.value = std::min(1.f, m.value + c.dt * c.in.pace / 1900.f / 1.5f * c.Mod(1.f)); }
	else if (runs) { m.value = std::max(m.value, std::min(cap, m.value + c.dt * 0.62f * c.Mod(1.f))); }
	else if (c.Ren().act != Act::Attack) { m.value = std::max(0.f, m.value - c.dt * 1.2f); }
	if (m.value >= cap - 0.01f) { c.Arm(0.45f); }
}
/** All of it goes into one thrust that does not stop at the first man. */
void RoadSwing(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.Armed() || c.plunge) { return; }
	const float v = m.value, f = c.def.heavy.strikes.back().damage;
	Move& p = *c.move;
	if (c.in.mounted)
	{
		Recast(p, "long_road_pass", Clip::Charge, 0.66f, 0.56f, 0.f);
		p.strikes = {ThrustOf(0.05f, 0.42f, 420.f, 80.f, f * (0.55f + 0.75f * v), 24.f + 36.f * v, SF_Heavy, 500.f + 600.f * v)};
	}
	else
	{
		Recast(p, "long_road_pass", Clip::Charge, 0.80f, 0.60f, 560.f);
		p.strikes = {ThrustOf(0.14f, 0.46f, 330.f, 62.f, f * 1.3f, 60.f, SF_Heavy, 350.f)};
	}
	m.value = 0.f;
	c.GoOff(Ahead(c, 160.f, c.in.mounted ? 190.f : 110.f), c.foe);
}
void RoadHit(MeleeCall& c)
{
	if (!In(c, "long_road_pass")) { return; }
	if (!c.killed) { c.Trip(*c.foe, 1.1f); }
	if (c.foe->kind != Foe::Dummy) { c.Trial(++c.Mem().row); }
}
void RoadLook(Forge& f)
{
	// The long shaft, the cone that covers the hand, the grapper behind it and a pennant for the dust.
	const float r = f.Reach();
	f.Pole(-52.f, r - 16.f, 2.4f, 4);
	f.Flat(f.metal, {{10.f, 3.f}, {14.f, 17.f}, {18.f, 17.f}, {46.f, 3.f}, {46.f, -3.f}, {18.f, -17.f}, {14.f, -17.f}, {10.f, -3.f}}, 6.f);
	f.Head(HeadKind::Spike, r - 16.f, 16.f);
	f.Flat(Mat::ClothRed, {{r - 22.f, -2.f}, {r - 54.f, -2.f}, {r - 78.f, -16.f}, {r - 58.f, -14.f}, {r - 66.f, -26.f}, {r - 24.f, -12.f}}, 0.4f);
	f.Dish(f.trim, -52.f, 0.f, 4.f, 2.f);
}

// ---- Dune Wolf: a dodge through sand hides the direction of a follow-up leap ----

bool WolfDodge(MeleeCall& c)
{
	const float dust = Dust(c);
	if (dust <= 0.f || c.in.mounted) { return false; }
	c.Mem().step = c.side;
	GroundMark& g = c.Patch(c.Ren().pos, 170.f * dust, 1.2f * dust);
	g.high = 150.f;
	c.Arm(1.3f * dust * c.Mod(1.f));
	return false;
}
/** He comes out of the dust where he is not looked for: at the side he leans to, or right over the man. */
bool WolfPress(MeleeCall& c)
{
	if (c.button != Button::Light || !c.Armed() || c.in.mounted) { return false; }
	Fighter* f = c.duel.Find(c.in.lock);
	if (!f || !f->Alive() || Dist2D(f->pos, c.Ren().pos) > 640.f) { f = c.Nearest(c.Ren().pos, 600.f); }
	if (!f || !c.Seen(*f)) { return false; }
	const float lean = Dot(c.in.move, YawRight(c.Ren().yaw)), side = std::fabs(lean) > 0.3f ? (lean > 0.f ? 1.f : -1.f) : static_cast<float>(c.Mem().step);
	if (!c.Round(*f, side == 0.f ? 165.f : 115.f * side, 0.22f, 80.f)) { return false; }
	const Vec3 land = c.Ren().warpTo;
	Move m = c.def.light[2];
	const float force = c.def.light[0].strikes[0].damage;
	Recast(m, "dune_wolf_leap", Clip::Overhead, 0.60f, 0.44f, 0.f);
	m.strikes = {ThrustOf(0.23f, 0.29f, 170.f, 80.f, force * 1.6f, 13.f, SF_None, 20.f), ThrustOf(0.31f, 0.38f, 180.f, 80.f, force * 1.6f, 15.f, SF_None, 160.f)};
	c.Daze(*f, 0.7f);
	if (!c.Swing(m, false)) { return false; }
	c.Ren().yaw = DirYaw(f->pos - land);
	Done(c, land + Vec3(0.f, 0.f, 90.f), f);
	return true;
}
void WolfLook(Forge& f)
{
	// Three claws on a bar over the knuckles, the middle one longest, and fur at the wrist.
	const float r = f.Reach();
	f.Flat(f.wrap, {{-7.f, 7.f}, {5.f, 8.f}, {5.f, -8.f}, {-7.f, -7.f}}, 2.4f);
	for (int i = -1; i <= 1; ++i)
	{
		const float y = 6.f * static_cast<float>(i), l = i ? r - 9.f : r - 2.f;
		f.Flat(f.metal, {{3.f, y - 1.8f}, {l * 0.55f, y - 3.4f + 1.f}, {l, y + 6.f}, {l * 0.62f, y + 1.8f}, {3.f, y + 1.8f}}, 1.f);
	}
	f.Bands(-6.f, 4.f, 2, 3.4f, f.metal);
	f.Streamer(-6.f, -5.f, 13.f, 9.f, Mat::Fur);
}

// ---- Brass Mirage: a sunlit parry projects a false guard stance for one beat ----

/** The disc catches the sun while a blow is on its way. That is the moment. */
void MirageTick(MeleeCall& c)
{
	if (c.Ren().act != Act::Guard && c.Ren().act != Act::Free) { return; }
	const Fighter* f = c.Nearest(c.Ren().pos, 480.f, [](const Fighter& g) { return Until(g) < 0.45f; });
	if (f && c.Sun()) { c.Arm(0.12f); }
}
/** Where he stood somebody still stands, in bronze light, with the shield up. Everybody near looks at that one. */
void MirageParry(MeleeCall& c)
{
	if (!c.Sun()) { return; }
	const float beat = c.Mod(1.4f);
	GroundMark& g = c.Patch(Ahead(c, 30.f), 55.f, beat);
	g.shines = true; g.high = 180.f;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || !f.aware || Dist2D(f.pos, c.Ren().pos) > 620.f) { continue; }
		const bool strong = Strong(f);
		// A strong one is not fooled for long, but his weight is on the wrong foot.
		if (!strong) { if (c.Daze(f, beat) && f.kind != Foe::Dummy) { c.Trial(++c.Mem().row); } }
		else if (&f == c.foe) { c.Stagger(f, 0.f, 10.f); c.Bare(f, beat); }
	}
	c.GoOff(c.at, c.foe);
}
void MirageLook(Forge& f)
{
	// A sun half over the horizon: a polished half disc, seven rays, and the flat bar he holds it by. From afar nobody can say how high it stands.
	const float r = f.Reach();
	const auto Half = [](float out, float foot) { std::vector<Vec2> o; for (int i = 0; i <= 14; ++i) { const float a = kPi * static_cast<float>(i) / 14.f; o.push_back({foot + out * std::sin(a), -out * std::cos(a)}); } return o; };
	f.Flat(f.metal, Half(r * 0.62f, 0.f), 3.2f);
	f.Flat(Mat::Mirror, Half(r * 0.44f, 2.f), 4.6f);
	f.Flat(f.wood, {{-r * 0.16f, -r * 1.02f}, {0.f, -r * 1.02f}, {0.f, r * 1.02f}, {-r * 0.16f, r * 1.02f}}, 3.6f);
	for (int i = 0; i < 7; ++i)
	{
		const float a = kPi * (0.09f + 0.82f * static_cast<float>(i) / 6.f), in = r * 0.66f, out = r * (i % 2 ? 0.92f : 1.06f), c = -std::cos(a), n = std::sin(a), half = 2.3f;
		f.Flat(f.trim, {{in * n + half * c, in * c - half * n}, {out * n, out * c}, {in * n - half * c, in * c + half * n}}, 2.4f);
	}
	for (const float y : {-0.82f, 0.82f}) { f.Knob(f.trim, {-r * 0.08f, r * y, 2.f}, 2.4f); }
}

// ---- Sandglass: a clean dodge returns Ren to his last footprint on command ----

bool GlassDodge(MeleeCall& c)
{
	// The place he leaves now. After a clean dodge the old one stands until it has run out.
	if (!c.Armed()) { c.Mem().at = c.Ren().pos; }
	return false;
}
void GlassEvade(MeleeCall& c)
{
	if (c.Armed()) { return; }
	SignMemory& m = c.Mem();
	m.foe = c.foe ? c.foe->id : -1;
	GroundMark& g = c.Patch(m.at, 34.f, c.Mod(3.f));
	g.shines = true; g.high = 40.f;
	c.Arm(c.Mod(3.f));
}
/** Dodge without a direction: the glass is turned over. With a direction it is an ordinary dodge. */
bool GlassPress(MeleeCall& c)
{
	if (c.button != Button::Dodge || !c.Armed() || Len2D(c.in.move) > 0.2f) { return false; }
	SignMemory& m = c.Mem();
	const Vec3 left = c.Ren().pos;
	if (!c.Step(m.at, 0.15f, 30.f)) { return false; }
	c.Stop();
	c.Grace(0.32f);
	Done(c, left + Vec3(0.f, 0.f, 90.f), c.duel.Find(m.foe));
	// Whoever was about to strike him there strikes at sand. A strong man does not lose sight of him, only his balance.
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || !f.aware || f.act == Act::Dormant || Dist2D(f.pos, left) > 440.f) { continue; }
		if (Strong(f)) { c.Bare(f, 0.9f); c.Stagger(f, 0.f, 30.f); } else { c.Daze(f, 0.6f); }
	}
	c.Lift();
	return true;
}
void GlassLook(Forge& f)
{
	// The grip is the hourglass. The blade is what ran out of it.
	const float r = f.Reach();
	f.Flat(Mat::Ice, {{-15.f, 7.f}, {-9.f, 5.5f}, {-3.f, 1.4f}, {3.f, 5.5f}, {9.f, 7.f}, {9.f, -7.f}, {3.f, -5.5f}, {-3.f, -1.4f}, {-9.f, -5.5f}, {-15.f, -7.f}}, 5.f);
	f.Flat(Mat::Sand, {{-15.f, 6.f}, {-10.f, 4.8f}, {-10.f, -4.8f}, {-15.f, -6.f}}, 5.6f);
	for (const float x : {-18.f, 9.f}) { f.Flat(f.wood, {{x, 9.f}, {x + 3.f, 9.f}, {x + 3.f, -9.f}, {x, -9.f}}, 9.f); }
	for (const float y : {-7.8f, 7.8f}) { f.Spike(f.metal, {-16.f, y, 0.f}, {10.f, y, 0.f}, 0.8f); }
	f.Blade({12.f, r - 12.f, 0.f, 3.6f, 1.2f, -1.6f, 0.5f, Tip::Point, true});
}
} // namespace

void ArmsOchre(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::WellDiver);
		s.sign.hold = DiverHold; s.sign.hit = DiverHit; s.sign.cut = DiverCut; s.sign.tick = DiverTick; s.sign.asks = "bucket";
		s.look = DiverLook;
		s.accent.own = true;
		s.accent.trail = {2.6f, 1.9f, 1.1f}; s.accent.broad = 0.28f; s.accent.linger = 0.18f; s.accent.shed = Shed::Sand;
		s.accent.impact[0] = {"hit_wire", 0.80f, 0.84f}; s.accent.impact[1] = {"hit_wood", 0.40f, 1.30f};
		s.accent.ready = {"winding", 0.45f, 1.25f}; s.accent.off = {"cage", 0.60f, 1.40f};
		s.accent.habit = {7.f, 1.8f, {4.f, 3.f, -3.f}, {-10.f, 0.f, 25.f}, 2};
		s.accent.windup = {-6.f, -22.f, 0.f};
		s.trial.text = "Take cover behind four foes on the chain in one fight, unhurt"; s.trial.goal = 4; s.trial.finisher = "Bottom of the Well";
		s.trial.mods[0] = {"Full Bucket", "The cover hangs on the chain for 8 seconds", ModEffect::Sign, 8.f};
		s.trial.mods[1] = {"Wet Rope", "The swing after the pull is 30% quicker", ModEffect::SignHaste, 1.30f};
	}
	{
		ArmSheet& s = b.Of(Weapon::CaravanGuard);
		s.sign.block = CaravanBlock; s.sign.swing = CaravanSwing;
		s.look = CaravanLook;
		s.accent.own = true;
		s.accent.trail = {3.4f, 1.6f, 0.8f}; s.accent.broad = 0.62f; s.accent.linger = 0.16f; s.accent.shed = Shed::None;
		s.accent.impact[0] = {"hit_steel", 0.90f, 0.95f}; s.accent.impact[1] = {"hit_coin", 0.30f, 0.90f};
		s.accent.ready = {"clatter", 0.40f, 1.35f}; s.accent.off = {"swing_heavy", 0.80f, 1.45f};
		s.accent.glow = {4.2f, 2.0f, 0.9f};
		s.accent.habit = {8.f, 1.6f, {0.f, 5.f, 6.f}, {25.f, 20.f, 0.f}, 1};
		s.accent.windup = {5.f, -18.f, -4.f};
		s.trial.text = "Answer five blocked blows with a returning slash in one fight"; s.trial.goal = 5; s.trial.finisher = "Last Wagon";
		s.trial.mods[0] = {"Outrider", "The returning slash reaches 30% further", ModEffect::Sign, 1.30f};
		s.trial.mods[1] = {"Toll Paid", "Every returning slash restores 12 guard", ModEffect::SignGuard, 12.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::LongRoad);
		s.sign.tick = RoadTick; s.sign.swing = RoadSwing; s.sign.hit = RoadHit;
		s.look = RoadLook;
		s.accent.own = true;
		s.accent.trail = {3.2f, 2.5f, 1.4f}; s.accent.broad = 0.12f; s.accent.linger = 0.42f; s.accent.shed = Shed::Sand;
		s.accent.impact[0] = {"hit_steel", 0.85f, 0.78f}; s.accent.impact[1] = {"crack", 0.35f, 1.15f};
		s.accent.ready = {"hoof_a", 0.70f, 1.25f}; s.accent.off = {"surge", 0.60f, 1.35f};
		s.accent.habit = {8.5f, 2.f, {0.f, 0.f, 9.f}, {16.f, 0.f, 0.f}, 1};
		s.accent.windup = {-14.f, -6.f, 0.f};
		s.trial.text = "Run down four foes in full passes in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "End of the Road";
		s.trial.mods[0] = {"Fresh Horse", "Momentum builds half as fast again", ModEffect::Sign, 1.50f};
		s.trial.mods[1] = {"Lance Rest", "Every pass gives back 15 guard", ModEffect::SignGuard, 15.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::DuneWolf);
		s.sign.dodge = WolfDodge; s.sign.press = WolfPress;
		s.look = WolfLook;
		s.accent.own = true;
		s.accent.trail = {2.9f, 2.2f, 1.3f}; s.accent.broad = 0.70f; s.accent.linger = 0.08f; s.accent.shed = Shed::Sand;
		s.accent.impact[0] = {"hit_steel", 0.75f, 1.38f}; s.accent.impact[1] = {"hit_sap", 0.40f, 0.80f};
		s.accent.ready = {"dry", 0.45f, 0.85f}; s.accent.off = {"slide", 0.65f, 1.45f};
		s.accent.habit = {4.5f, 0.9f, {5.f, -3.f, -4.f}, {-18.f, 0.f, 20.f}, 2};
		s.accent.windup = {10.f, -10.f, 6.f};
		s.trial.text = "Leap out of the dust at five foes in one fight without being hurt"; s.trial.goal = 5; s.trial.finisher = "Pack of One";
		s.trial.mods[0] = {"Loose Sand", "The dust covers him twice as long", ModEffect::Sign, 2.f};
		s.trial.mods[1] = {"Second Winter", "Every third leap gives an echo charge", ModEffect::SignCharge, 3.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::BrassMirage);
		s.sign.tick = MirageTick; s.sign.parry = MirageParry;
		s.look = MirageLook;
		s.accent.own = true;
		s.accent.trail = {4.2f, 3.0f, 0.9f}; s.accent.broad = 0.55f; s.accent.linger = 0.26f; s.accent.shed = Shed::Glints;
		s.accent.impact[0] = {"hit_bronze", 0.90f, 1.18f}; s.accent.impact[1] = {"hit_coin", 0.35f, 0.75f};
		s.accent.ready = {"mark", 0.45f, 1.85f}; s.accent.off = {"reveal", 0.65f, 1.30f};
		s.accent.glow = {5.6f, 4.2f, 1.4f};
		s.accent.habit = {6.f, 1.5f, {3.f, 0.f, 2.f}, {0.f, 28.f, 0.f}, 1};
		s.accent.windup = {-3.f, 14.f, 0.f};
		s.trial.text = "Fool six foes with a false stance in one fight without being hurt"; s.trial.goal = 6; s.trial.finisher = "High Noon";
		s.trial.mods[0] = {"Long Shadow", "The false stance holds for 2.5 seconds", ModEffect::Sign, 2.5f};
		s.trial.mods[1] = {"Fresh Polish", "Every false stance gives back 12 guard", ModEffect::SignGuard, 12.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::Sandglass);
		s.sign.dodge = GlassDodge; s.sign.evade = GlassEvade; s.sign.press = GlassPress;
		s.look = GlassLook;
		s.accent.own = true;
		s.accent.trail = {3.4f, 3.0f, 2.0f}; s.accent.broad = 0.45f; s.accent.linger = 0.36f; s.accent.shed = Shed::Sand;
		s.accent.impact[0] = {"hit_glass", 0.60f, 1.30f}; s.accent.impact[1] = {"hit_steel", 0.55f, 1.44f};
		s.accent.ready = {"dry", 0.40f, 1.75f}; s.accent.off = {"rewind", 0.65f, 1.40f};
		s.accent.glow = {5.0f, 4.2f, 2.4f};
		s.accent.habit = {7.5f, 1.6f, {2.f, 0.f, 4.f}, {92.f, 0.f, 90.f}, 1};
		s.accent.windup = {-6.f, 10.f, 0.f};
		s.trial.text = "Step back into his own footprint four times in one fight, unhurt"; s.trial.goal = 4; s.trial.finisher = "Turned Over";
		s.trial.mods[0] = {"Slow Sand", "The footprint stays for 5 seconds", ModEffect::Sign, 5.f};
		s.trial.mods[1] = {"Narrow Neck", "The cut after the way back is 35% quicker", ModEffect::SignHaste, 1.35f};
	}
}
} // namespace ab
