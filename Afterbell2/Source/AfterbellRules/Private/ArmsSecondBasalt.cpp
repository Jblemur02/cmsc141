// Basalt March: eight weapons for quarries, ravines and hammer works.
#include "ArmsSecond.h"

namespace ab
{
using namespace second;
namespace
{
// ---- Quarry Tooth: an anchored hit stops Ren sliding down a loose incline ----

/** The tooth sits in whatever it struck. Until it comes out nothing moves him, neither a slope nor a blow. */
void ToothSeat(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	m.at = c.Ren().pos; m.step = 1;
	c.Arm(c.Mod(2.5f));
	WorldThing slope;
	if (c.Ask("scree", c.Ren().pos, 200.f, slope) && c.Use(slope)) { Holds(c, c.Ren().pos); }
}
void ToothHit(MeleeCall& c) { if (c.heavy && !c.plunge && c.hits == 1) { ToothSeat(c); } }
void ToothWall(MeleeCall& c) { if (c.heavy) { ToothSeat(c); } }
void ToothTick(MeleeCall& c)
{
	if (!c.Armed() || c.Mem().step != 1) { return; }
	if (Dist2D(c.Ren().pos, c.Mem().at) > 120.f) { c.Mem().step = 0; c.Fade(); return; }
	c.Ren().push = {};
	c.GuardFor(0.04f);
}
/** From the spot, without a step: the rope to the tooth is short. */
void ToothSwing(MeleeCall& c) { if (c.Armed() && !c.plunge && !c.heavy) { c.move->lunge = 0.f; } }
bool ToothBlock(MeleeCall& c)
{
	if (!c.Armed()) { return false; }
	c.blow->push = 0.f; c.blow->guard *= 0.75f;
	if (c.foe && !c.shot) { c.Stagger(*c.foe, 0.35f, 10.f); }
	Holds(c, c.at, c.foe);
	return false;
}
void ToothLook(Forge& f)
{
	// One long tooth, no second point: a block of basalt holds it down from behind.
	const float r = f.Reach();
	f.Pole(-34.f, r - 14.f, 2.6f, 2);
	f.Grip(-30.f, -8.f, 2.9f);
	f.Flat(f.metal, {{r - 22.f, 0.f}, {r - 6.f, 0.f}, {r - 5.f, 12.f}, {r - 10.f, 26.f}, {r - 20.f, 38.f}, {r - 16.f, 24.f}, {r - 18.f, 11.f}}, 2.4f);
	f.Flat(f.wood, {{r - 24.f, -1.f}, {r - 3.f, -1.f}, {r - 1.f, -17.f}, {r - 14.f, -21.f}, {r - 27.f, -14.f}}, 7.f);
	f.Bands(r - 34.f, r - 26.f, 2, 3.4f, f.trim);
	f.Rope({-34.f, 0.f, 0.f}, {-6.f, -3.f, 0.f}, 11.f, 0.9f);
}

// ---- Trip Hammer: tap heavy on the rebound to repeat a strike at half reach ----

void TripCut(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (c.plunge || (c.hits == 0 && m.clock[1] <= 0.f)) { return; }
	const Strike& s = c.Ren().riposte >= 0 ? c.def.heavy.strikes.back() : c.Ren().mv->strikes.back();      // a riposte swings the whole head as well
	if (!In(c, "trip_again")) { m.step = 0; m.value = s.damage * c.power; m.dir = {s.guard, 0.f, 0.f}; }
	if (m.step < static_cast<int>(c.Mod(2.f))) { c.Arm(0.36f); }
}
/** It beats down and not away, so whoever was struck is still there for the next one. */
void TripStrike(MeleeCall& c) { if (c.heavy) { c.blow->push *= 0.25f; } }
void TripWall(MeleeCall& c) { c.Mem().clock[1] = 0.5f; }
/** The head is already on its way up. A touch, and it falls once more, near his feet and a little lighter. */
bool TripPress(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (c.button != Button::Heavy || !c.Armed()) { return false; }
	++m.step;
	const float left = m.step == 1 ? 0.50f : 0.38f;
	Move again = c.def.heavy;
	Recast(again, "trip_again", Clip::HeavyDown, 0.72f, 0.58f, 20.f);
	again.strikes = {DiscOf(0.22f, 0.32f, 85.f, 105.f, m.value * left, m.dir.x * left, SF_Heavy, 140.f)};
	if (!c.Swing(again, true)) { return false; }
	Done(c, Ahead(c, 95.f, 40.f), c.duel.Find(c.in.lock));
	return true;
}
void TripLook(Forge& f)
{
	// A forge hammer on a tilting beam: the tail that the cam strikes sticks out behind.
	const float r = f.Reach();
	f.Pole(-40.f, r - 16.f, 2.6f, 2);
	f.Grip(-34.f, -4.f, 2.9f);
	f.Flat(f.wood, {{r - 34.f, -5.f}, {r - 2.f, -5.f}, {r - 2.f, 5.f}, {r - 34.f, 5.f}}, 7.f);
	f.Flat(f.metal, {{r - 20.f, 5.f}, {r + 2.f, 5.f}, {r + 4.f, 24.f}, {r - 22.f, 24.f}}, 9.f);
	f.Flat(f.trim, {{r - 22.f, 24.f}, {r + 4.f, 24.f}, {r + 3.f, 28.f}, {r - 21.f, 28.f}}, 8.f);
	f.Flat(f.back, {{r - 30.f, -5.f}, {r - 22.f, -5.f}, {r - 40.f, -30.f}, {r - 48.f, -26.f}}, 4.f);
	f.Hoop(f.metal, r - 28.f, 0.f, 8.f, 2.f);
}

// ---- Rift Line: cast across a marked fissure to pull a portable bridge latch ----

/** So many centimetres towards a place. He slides a sixth of his speed. */
bool Slide(SignCall& c, Fighter& f, const Vec3& to, float cm) { return c.Push(f, to - f.pos, std::max(cm, 0.f) * 6.f); }
void RiftJoin(MeleeCall& c, Fighter& a, Fighter& b)
{
	const float gap = std::max(Dist2D(a.pos, b.pos) - a.radius - b.radius, 0.f);
	const bool both = SignCall::Movable(a) && SignCall::Movable(b);
	const Vec3 from = a.pos;
	// The harm first: a blow that lands takes away whatever was moving him.
	c.Hurt(a, 12.f, 14.f, false); c.Hurt(b, 12.f, 14.f, false);
	for (Fighter* f : {&a, &b})
	{
		const bool goes = SignCall::Movable(*f);
		if (!f->Alive()) { continue; }
		if (!goes) { c.Stagger(*f, 0.f, 12.f); continue; }
		c.Trip(*f, 1.0f);
		Slide(c, *f, f == &a ? b.pos : from, both ? gap * 0.5f : gap);
	}
}
/** The first cast makes the line fast. The second one, at somebody else, brings the two together. */
void RiftHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.heavy || c.plunge || c.hits > 1) { return; }
	Fighter* one = c.Armed() ? c.duel.Find(m.foe) : nullptr;
	if (one && one->Alive() && one->id != c.foe->id && Dist2D(one->pos, c.foe->pos) < 1200.f)
	{
		Fighter* const two = c.foe;
		m.foe = -1;
		c.Lift();
		Done(c, Mix(one->pos, two->pos, 0.5f) + Vec3(0.f, 0.f, 100.f), two);
		RiftJoin(c, *one, *two);
		return;
	}
	if (c.killed) { return; }
	if (one == c.foe) { c.Pull(*c.foe, 220.f); }
	m.foe = c.foe->id;
	c.Lift();
	c.Line(c.Ren().pos, c.foe->pos, 5.f, c.Mod(6.f)).high = 20.f;
	c.Arm(c.Mod(6.f));
}
void RiftTick(MeleeCall& c)
{
	if (!c.Armed() || c.Mem().foe < 0) { return; }
	const Fighter* f = c.duel.Find(c.Mem().foe);
	if (!f || !f->Alive() || Dist2D(f->pos, c.Ren().pos) > 1500.f) { c.Lift(); c.Fade(); return; }
	for (GroundMark& g : c.duel.marks) { if (g.arm == c.weapon) { g.a = c.Ren().pos; g.b = f->pos; } }
}
/** Into a wall with nobody near, and the line takes him there, over whatever lies between. */
void RiftWall(MeleeCall& c)
{
	if (!c.heavy || c.hits > 0 || Dist2D(c.at, c.Ren().pos) < 260.f || c.Nearest(c.Ren().pos, 300.f)) { return; }
	const Vec3 at = c.at + c.normal * 75.f;
	if (c.Step(Vec3(at.x, at.y, c.Ren().pos.z), 0.34f, 60.f)) { Done(c, c.at); }
}
void RiftCut(MeleeCall& c)
{
	WorldThing latch;
	if (!c.heavy || c.hits > 0 || !c.Ask("latch", Ahead(c, 320.f), 420.f, latch) || !c.Use(latch, Norm(Flat(c.Ren().pos - latch.pos)))) { return; }
	c.Line(c.Ren().pos, latch.pos, 5.f, 0.8f);
	Done(c, latch.pos);
}
void RiftLook(Forge& f)
{
	// A coil on the arm, a barbed iron dart, and the line between them drawn tight.
	const float far = f.Reach() * 0.62f;
	for (const float r : {8.f, 11.f, 14.f}) { f.Hoop(Mat::Rope, -4.f, 0.f, r, 1.3f); }
	f.Grip(-6.f, 6.f, 1.8f);
	f.Rope({8.f, 5.f, 0.f}, {far - 30.f, 0.f, 0.f}, 3.f, 1.f);
	f.Flat(f.metal, {{far - 32.f, 2.f}, {far - 20.f, 3.4f}, {far - 26.f, 13.f}, {far - 8.f, 4.f}, {far + 6.f, 0.f}, {far - 8.f, -4.f}, {far - 26.f, -13.f}, {far - 20.f, -3.4f}, {far - 32.f, -2.f}}, 2.2f);
	f.Hoop(f.trim, far - 34.f, 0.f, 4.f, 1.2f);
}

// ---- Anvil Song: a strike on a weapon in mid-swing disrupts the enemy's stance ----

/** The blade hums with the one that is coming. It hums for as long as there is time to meet it. */
void AnvilTick(MeleeCall& c)
{
	const Fighter* f = c.Nearest(c.Ren().pos, 330.f, [](const Fighter& g) { return Until(g) < 0.42f || SignCall::Swinging(g); });
	if (f && std::fabs(Side(c, f->pos)) < 90.f) { c.Arm(0.10f); }
}
void AnvilClash(MeleeCall& c)
{
	Fighter& f = *c.foe;
	c.blow->guard += 24.f * c.Mod(1.f);
	// A guardian strikes on. His blow meets the flat of the sword instead of Ren.
	if (!c.Disarm(f, 0.9f)) { c.Stagger(f, 0.f, 6.f); c.GuardFor(0.35f); }
	Done(c, c.at, &f);
}
void AnvilLook(Forge& f)
{
	// A slab with a square end, a waist like an anvil and a fuller that glows.
	const float r = f.Reach();
	f.Grip(-26.f, 6.f, 2.f);
	f.Pommel(-28.f, 4.6f, HeadKind::Block);
	f.Flat(f.back, {{7.f, 17.f}, {13.f, 13.f}, {13.f, -13.f}, {7.f, -17.f}}, 4.f);
	f.Flat(f.metal, {{12.f, 8.f}, {24.f, 5.f}, {38.f, 5.f}, {52.f, 9.f}, {r, 10.f}, {r, -10.f}, {52.f, -9.f}, {38.f, -5.f}, {24.f, -5.f}, {12.f, -8.f}}, 1.7f);
	f.Flat(f.trim, {{28.f, 1.f}, {r - 10.f, 1.6f}, {r - 10.f, -1.6f}, {28.f, -1.f}}, 2.6f);
}

// ---- Liftmaster: curl the free end around a low rail to launch a high kick ----

/** Something for the free end to go round: a rail, a post, a shield, or a guard that already hangs low. */
void LiftWound(MeleeCall& c) { if (!In(c, "lift_kick")) { c.Arm(1.1f); } }
void LiftHit(MeleeCall& c)
{
	const Fighter& f = *c.foe;
	if (!c.killed && f.kind != Foe::Dummy && !f.Open() && (c.turned || SignCall::Shielded(f) || f.guard < f.maxGuard * 0.5f)) { LiftWound(c); }
}
void LiftCut(MeleeCall& c)
{
	const Vec3 low = c.Ren().pos + Vec3(0.f, 0.f, 50.f);
	WorldThing post;
	const RayHit rail = c.Trace(low, low + YawDir(c.Ren().yaw) * 250.f);
	if (c.Ask("post", Ahead(c, 130.f), 260.f, post) && c.Use(post, YawDir(c.Ren().yaw))) { LiftWound(c); }
	else if (rail.hit && std::fabs(rail.normal.z) < 0.5f) { LiftWound(c); }
}
/** The chain holds, he does not: up over it, and the foot arrives first. */
bool LiftPress(MeleeCall& c)
{
	if ((c.button != Button::Light && c.button != Button::Heavy) || !c.Armed()) { return false; }
	Fighter* f = c.duel.Find(c.in.lock);
	const float far = 460.f * c.Mod(1.f);
	if (!f || !f->Alive() || Dist2D(f->pos, c.Ren().pos) > far + f->radius) { f = c.Nearest(c.Ren().pos, far); }
	if (!f || c.in.mounted || c.in.airborne) { return false; }
	const float gap = Dist2D(f->pos, c.Ren().pos) - f->radius - c.Ren().radius;
	if (gap > 70.f) { c.Step(f->pos - Norm(Flat(f->pos - c.Ren().pos)) * (f->radius + c.Ren().radius + 24.f), 0.20f, 85.f); }
	Move kick = c.def.light[2];
	const float force = c.def.light[2].strikes[0].damage;
	Recast(kick, "lift_kick", Clip::SlashUp, 0.66f, 0.50f, 0.f);
	kick.strikes = {DiscOf(0.19f, 0.28f, 80.f, 110.f, force * 1.2f, 30.f, SF_Launch, 60.f)};
	if (!c.Swing(kick, false)) { return false; }
	Done(c, f->pos + Vec3(0.f, 0.f, 130.f), f);
	return true;
}
void LiftLook(Forge& f)
{
	// Two thirds of a staff, a swivel, and four short links with a counterweight.
	const float r = f.Reach();
	f.Pole(-70.f, r - 48.f, 2.3f, 4);
	f.Dish(f.metal, r - 46.f, 0.f, 5.f, 3.f);
	f.Chain({r - 42.f, 0.f, 0.f}, {r - 12.f, 24.f, 0.f}, -7.f, 5.f);
	f.Flat(f.wood, {{r - 18.f, 22.f}, {r - 2.f, 18.f}, {r + 4.f, 32.f}, {r - 10.f, 38.f}}, 8.f);
	f.Flat(f.metal, {{-80.f, 6.f}, {-68.f, 6.f}, {-68.f, -6.f}, {-80.f, -6.f}}, 6.f);
	f.Hoop(f.trim, -30.f, 0.f, 4.4f, 1.f, true);
}

// ---- Stone Heart: kneel to shelter an ally from falling rubble, sacrificing movement ----

constexpr float kUnder = 300.f;      // how near a friend has to be to fit under the shield
/** A guard held still for a moment becomes a knee on the ground. From then on his feet stay there until he lets go. */
void HeartTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	const Hero& h = c.Ren();
	if (h.act != Act::Guard || c.in.mounted) { m.step = 0; m.foe = -1; return; }
	if (m.step == 0 && (h.sinceGuard < 0.40f || !Still(c))) { return; }
	m.step = 1;
	c.Walk(0.f);
	c.Arm(0.15f);
	// He turns the shield to whoever strikes next, wherever that one stands.
	const Fighter* f = c.Nearest(h.pos, 420.f, [](const Fighter& g) { return Until(g) < 0.5f; });
	if (f) { c.Ren().yaw += Clamp(Side(c, f->pos), -900.f * c.dt, 900.f * c.dt); }
	WorldThing fall;
	if (m.clock[0] <= 0.f && c.Ask("rubble", h.pos, 450.f, fall) && c.Use(fall, {0.f, 0.f, 1.f})) { m.clock[0] = 1.f; Holds(c, h.pos + Vec3(0.f, 0.f, 170.f)); }
	for (Ally& a : c.duel.allies)
	{
		if (a.hp <= 0.f || Dist2D(a.pos, h.pos) > kUnder * c.Mod(1.f)) { continue; }
		if (m.foe == a.id && a.hp < m.value)
		{
			// The blow was meant for the friend. The shield has it now.
			c.Ren().guard = std::max(1.f, c.Ren().guard - (m.value - a.hp) * 0.5f);
			a.hp = m.value;
			c.Tell(Ev::Block, a.pos + Vec3(0.f, 0.f, 110.f), YawDir(h.yaw), -1, 2);
			Holds(c, a.pos + Vec3(0.f, 0.f, 120.f), c.Nearest(a.pos, 500.f));
		}
		m.foe = a.id; m.value = a.hp;
		return;
	}
	m.foe = -1;
}
bool HeartBlock(MeleeCall& c)
{
	if (c.Mem().step != 1) { return false; }
	c.blow->push = 0.f; c.blow->guard *= 0.5f;
	if (c.foe && !c.shot)
	{
		c.Stagger(*c.foe, 0.7f, 20.f);
		if (SignCall::Movable(*c.foe)) { c.Hurt(*c.foe, 9.f, 0.f, false); }      // there is no riposte after a block, but he has run onto the spike
	}
	Holds(c, c.at, c.foe);
	return false;
}
void HeartLook(Forge& f)
{
	// A door of basalt with a spike to kneel behind, and one red vein in it.
	const float r = f.Reach();
	f.Flat(f.wood, {{r * 1.1f, 12.f}, {r * 0.85f, 19.f}, {-r * 0.9f, 19.f}, {-r * 1.15f, 9.f}, {-r * 1.45f, 0.f}, {-r * 1.15f, -9.f}, {-r * 0.9f, -19.f}, {r * 0.85f, -19.f}, {r * 1.1f, -12.f}}, 4.f);
	f.Flat(f.metal, {{r * 0.95f, 4.f}, {-r * 1.1f, 4.f}, {-r * 1.1f, -4.f}, {r * 0.95f, -4.f}}, 6.f);
	f.Flat(f.trim, {{r * 0.4f, 1.f}, {r * 0.1f, 8.f}, {-r * 0.1f, 6.f}, {-r * 0.5f, 13.f}, {-r * 0.4f, 9.f}, {-r * 0.1f, 2.f}, {r * 0.1f, 3.f}}, 7.f);
	for (const float x : {0.7f, -0.6f}) { for (const float y : {-13.f, 13.f}) { f.Knob(f.metal, {r * x, y, 2.f}, 2.6f); } }
}

// ---- Fault Reader: strike the ground to reveal hollow walls and concealed tunnels ----

/** Drawn back for long enough, the fork begins to hum. Only then the ground answers. */
void FaultHold(MeleeCall& c) { if (c.heavy && c.held > 0.35f && c.Ren().act == Act::Charge && c.Mem().clock[0] <= 0.f && !c.in.airborne) { c.Arm(0.30f); } }
void FaultSwing(MeleeCall& c) { c.Mem().step = c.heavy && !c.plunge && c.Armed() ? 1 : 0; }
void FaultCut(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.step != 1) { return; }
	m.step = 0; m.clock[0] = 3.5f;
	const Vec3 at = Ahead(c, 200.f);
	int n = 0;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || f.kind == Foe::Copy || Dist2D(f.pos, at) > 1500.f * c.Mod(1.f) || std::fabs(f.pos.z - at.z) > 900.f) { continue; }
		c.Reveal(f, 9.f);
		n += f.kind == Foe::Dummy ? 0 : 1;
	}
	WorldThing wall;
	if (c.Ask("hollow", at, 1500.f * c.Mod(1.f), wall) && c.Use(wall)) { c.Line(at, wall.pos, 12.f, 6.f).shines = true; }
	// What it found it also reaches: the note runs through the ground and comes up under whoever is awake and near.
	Fighter* f = c.Nearest(at, 800.f, [](const Fighter& g) { return g.aware && g.kind != Foe::Dummy; });
	if (f) { c.Ring(f->pos, f, 0.55f, 140.f, 20.f, 26.f, "fault_note"); }
	c.GoOff(at + Vec3(0.f, 0.f, 20.f), f);
	c.Trial(n);
}
void FaultLook(Forge& f)
{
	// Two long tines and a stem. The collar is where the listener lays his ear.
	const float r = f.Reach();
	f.Pole(-72.f, r - 66.f, 2.f, 2);
	f.Dish(f.trim, r - 64.f, 0.f, 6.f, 4.f);
	f.Flat(f.metal, {{r - 66.f, 4.f}, {r - 56.f, 13.f}, {r - 1.f, 13.f}, {r - 1.f, 7.5f}, {r - 52.f, 7.5f}, {r - 57.f, 0.f}, {r - 52.f, -7.5f}, {r - 1.f, -7.5f}, {r - 1.f, -13.f}, {r - 56.f, -13.f}, {r - 66.f, -4.f}}, 3.f);
	f.Dish(f.wood, -74.f, 0.f, 6.f, 5.f);
}

// ---- Column Break: a broad sweep knocks fragments from an existing stone pillar ----

/** Stone within the sweep: a wall, a pillar, or a man who wears about as much of it. */
void BreakTick(MeleeCall& c)
{
	if (c.Mem().clock[0] > 0.f || c.in.mounted) { return; }
	const Hero& h = c.Ren();
	const Fighter* f = c.Nearest(h.pos, 260.f, [](const Fighter& g) { return SignCall::Armoured(g); });
	bool stone = f && f->aware;
	const Vec3 from = h.pos + Vec3(0.f, 0.f, 115.f);
	for (const float a : {0.f, 40.f, -40.f, 80.f, -80.f}) { if (!stone) { const RayHit wall = c.Trace(from, from + YawDir(h.yaw + a) * 290.f); stone = wall.hit && wall.normal.z < 0.6f; } }
	if (stone) { c.Arm(0.20f); }
}
void BreakSwing(MeleeCall& c) { c.Mem().step = c.Armed() && !c.plunge && (c.heavy || c.combo == 3) ? 1 : 0; }
void BreakFly(MeleeCall& c, const Vec3& from, const Vec3& out, int skip)
{
	SignMemory& m = c.Mem();
	m.step = 0; m.clock[0] = 2.2f;
	std::vector<const Fighter*> near;
	for (const Fighter& f : c.duel.foes) { if (f.Alive() && f.act != Act::Dormant && f.id != skip && f.kind != Foe::Copy && Dist2D(f.pos, from) < 900.f) { near.push_back(&f); } }
	std::sort(near.begin(), near.end(), [&from](const Fighter* a, const Fighter* b) { return Dist2D(a->pos, from) < Dist2D(b->pos, from); });
	const int n = 4 + static_cast<int>(c.Mod(0.f));
	for (int i = 0; i < n; ++i)
	{
		// Whoever stands near gets one each before anybody gets a second. The rest goes wide.
		const bool aimed = !near.empty() && i < static_cast<int>(near.size()) * 2;
		const Fighter* f = aimed ? near[static_cast<size_t>(i) % near.size()] : nullptr;
		Shot s;
		s.pos = from + out * 24.f + Vec3(0.f, 0.f, 6.f * static_cast<float>(i % 3));
		s.vel = f ? Norm(f->pos + Vec3(0.f, 0.f, f->height * 0.55f) - s.pos) * 1700.f : YawDir(DirYaw(out) + 26.f * (static_cast<float>(i) - 0.5f * static_cast<float>(n - 1))) * 1500.f;
		s.damage = 11.f; s.guard = 13.f; s.radius = 13.f; s.life = 0.65f; s.push = 160.f;
		c.Send(s);
	}
	Done(c, from, near.empty() ? nullptr : near[0]);
}
void BreakWall(MeleeCall& c)
{
	if (c.Mem().step != 1) { return; }
	WorldThing cover;
	if (c.Ask("cover", c.at, 260.f, cover)) { c.Use(cover, c.dir); }
	BreakFly(c, c.at, c.normal, -1);
}
void BreakHit(MeleeCall& c) { if (c.Mem().step == 1 && c.heavy && SignCall::Armoured(*c.foe)) { BreakFly(c, c.foe->pos + c.dir * (c.foe->radius + 20.f) + Vec3(0.f, 0.f, 120.f), c.dir, c.foe->id); } }
void BreakLook(Forge& f)
{
	// A drum of a column on a pole, fluted, with the iron pin still in it.
	const float r = f.Reach();
	f.Pole(-84.f, r - 24.f, 2.3f, 3);
	f.Flat(f.wood, {{r - 30.f, 25.f}, {r - 4.f, 25.f}, {r - 4.f, -17.f}, {r - 30.f, -17.f}}, 13.f);
	for (const float y : {-13.f, -3.f, 7.f, 17.f}) { f.Flat(f.back, {{r - 32.f, y - 1.5f}, {r - 2.f, y - 1.5f}, {r - 2.f, y + 1.5f}, {r - 32.f, y + 1.5f}}, 14.f); }
	f.Head(HeadKind::Spike, r - 4.f, 11.f);
	f.Spike(f.metal, {r - 17.f, -17.f, 0.f}, {r - 20.f, -34.f, 0.f}, 3.4f);
	f.Pommel(-86.f, 4.f, HeadKind::Block);
}
} // namespace

void ArmsBasalt(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::QuarryTooth);
		s.sign.hit = ToothHit; s.sign.wall = ToothWall; s.sign.tick = ToothTick; s.sign.swing = ToothSwing; s.sign.block = ToothBlock; s.sign.asks = "scree";
		s.look = ToothLook;
		s.accent.own = true;
		s.accent.trail = {1.6f, 1.6f, 1.7f}; s.accent.broad = 0.26f; s.accent.linger = 0.12f; s.accent.shed = Shed::Sparks;
		s.accent.impact[0] = {"hit_iron", 0.90f, 1.16f}; s.accent.impact[1] = {"hit_flint", 0.45f, 0.85f};
		s.accent.ready = {"stick", 0.65f, 0.75f}; s.accent.off = {"block", 0.55f, 0.80f};
		s.accent.glow = {3.8f, 1.6f, 0.8f};
		s.accent.habit = {7.f, 1.2f, {0.f, 0.f, -8.f}, {-22.f, 0.f, 0.f}, 1};
		s.accent.windup = {-16.f, -8.f, 0.f};
		s.trial.text = "Stand fast against five blows at anchor in one fight, unhurt"; s.trial.goal = 5; s.trial.finisher = "Bedrock";
		s.trial.mods[0] = {"Deep Seat", "The tooth holds for 4 seconds", ModEffect::Sign, 4.f};
		s.trial.mods[1] = {"Loose Stone", "A blow taken at anchor gives back 14 guard", ModEffect::SignGuard, 14.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::TripHammer);
		s.sign.cut = TripCut; s.sign.wall = TripWall; s.sign.strike = TripStrike; s.sign.press = TripPress;
		s.look = TripLook;
		s.accent.own = true;
		s.accent.trail = {3.8f, 1.7f, 0.7f}; s.accent.broad = 0.48f; s.accent.linger = 0.10f; s.accent.shed = Shed::Sparks;
		s.accent.impact[0] = {"hit_iron", 1.00f, 0.74f}; s.accent.impact[1] = {"clack", 0.45f, 0.62f};
		s.accent.ready = {"clack", 0.70f, 0.90f}; s.accent.off = {"knock", 0.90f, 0.62f};
		s.accent.glow = {5.2f, 2.2f, 0.8f};
		s.accent.habit = {5.f, 1.5f, {0.f, 0.f, 7.f}, {9.f, 0.f, 0.f}, 3};
		s.accent.windup = {-10.f, -14.f, 0.f};
		s.trial.text = "Repeat eight strikes on the rebound in one fight without being hurt"; s.trial.goal = 8; s.trial.finisher = "Night Shift";
		s.trial.mods[0] = {"Third Cam", "A strike can be repeated three times", ModEffect::Sign, 3.f};
		s.trial.mods[1] = {"Oiled Pivot", "Repeated strikes hit 15% harder", ModEffect::SignForce, 1.15f};
	}
	{
		ArmSheet& s = b.Of(Weapon::RiftLine);
		s.sign.hit = RiftHit; s.sign.tick = RiftTick; s.sign.wall = RiftWall; s.sign.cut = RiftCut; s.sign.asks = "latch";
		s.look = RiftLook;
		s.accent.own = true;
		s.accent.trail = {1.9f, 1.8f, 1.6f}; s.accent.broad = 0.11f; s.accent.linger = 0.24f; s.accent.shed = Shed::None;
		s.accent.impact[0] = {"hit_wire", 0.75f, 1.02f}; s.accent.impact[1] = {"hit_flint", 0.40f, 1.25f};
		s.accent.ready = {"string_deep", 0.55f, 1.15f}; s.accent.off = {"hook", 0.75f, 0.95f};
		s.accent.glow = {4.4f, 2.0f, 0.9f};
		s.accent.habit = {6.5f, 1.8f, {2.f, 6.f, 0.f}, {0.f, 0.f, 360.f}, 2};
		s.accent.windup = {-8.f, -26.f, 0.f};
		s.trial.text = "Pull four pairs of foes together in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "Both Sides";
		s.trial.mods[0] = {"Tarred Line", "The line holds for 12 seconds", ModEffect::Sign, 12.f};
		s.trial.mods[1] = {"Short Fall", "Foes thrown together take 40% more", ModEffect::SignForce, 1.40f};
	}
	{
		ArmSheet& s = b.Of(Weapon::AnvilSong);
		s.sign.tick = AnvilTick; s.sign.clash = AnvilClash;
		s.look = AnvilLook;
		s.accent.own = true;
		s.accent.trail = {3.0f, 2.2f, 1.6f}; s.accent.broad = 0.72f; s.accent.linger = 0.15f; s.accent.shed = Shed::Sparks;
		s.accent.impact[0] = {"hit_steel", 1.00f, 0.72f}; s.accent.impact[1] = {"hit_iron", 0.45f, 1.30f};
		s.accent.ready = {"arc", 0.30f, 0.70f}; s.accent.off = {"bell", 0.75f, 1.70f};
		s.accent.glow = {5.4f, 3.0f, 1.4f};
		s.accent.habit = {9.f, 1.6f, {0.f, 0.f, -9.f}, {-8.f, 0.f, 0.f}, 1};
		s.accent.windup = {-6.f, -20.f, 5.f};
		s.trial.text = "Strike four weapons in mid-swing in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "Last Note";
		s.trial.mods[0] = {"Hard Face", "A struck weapon shakes its owner's guard twice as much", ModEffect::Sign, 2.f};
		s.trial.mods[1] = {"Upstroke", "The swing after a clash is 30% quicker", ModEffect::SignHaste, 1.30f};
	}
	{
		ArmSheet& s = b.Of(Weapon::Liftmaster);
		s.sign.hit = LiftHit; s.sign.wall = LiftWound; s.sign.cut = LiftCut; s.sign.press = LiftPress; s.sign.asks = "post";
		s.look = LiftLook;
		s.accent.own = true;
		s.accent.trail = {2.4f, 2.2f, 2.0f}; s.accent.broad = 0.36f; s.accent.linger = 0.14f; s.accent.shed = Shed::None;
		s.accent.impact[0] = {"hit_wire", 0.80f, 0.70f}; s.accent.impact[1] = {"knock", 0.45f, 0.95f};
		s.accent.ready = {"winding", 0.50f, 1.60f}; s.accent.off = {"kick", 0.90f, 1.05f};
		s.accent.glow = {3.6f, 3.0f, 2.2f};
		s.accent.habit = {7.f, 1.7f, {0.f, 0.f, 4.f}, {0.f, 0.f, 200.f}, 1};
		s.accent.windup = {4.f, -16.f, 0.f};
		s.trial.text = "Kick four foes off a rail or a guard in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "Top Landing";
		s.trial.mods[0] = {"Long Drop", "The kick carries him 40% further", ModEffect::Sign, 1.40f};
		s.trial.mods[1] = {"Counterweight", "Every kick gives back 12 guard", ModEffect::SignGuard, 12.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::StoneHeart);
		s.sign.tick = HeartTick; s.sign.block = HeartBlock; s.sign.asks = "rubble";
		s.look = HeartLook;
		s.accent.own = true;
		s.accent.trail = {1.3f, 1.2f, 1.3f}; s.accent.broad = 0.80f; s.accent.linger = 0.10f; s.accent.shed = Shed::Sand;
		s.accent.impact[0] = {"hit_stone", 1.00f, 0.82f}; s.accent.impact[1] = {"deepknock", 0.35f, 1.20f};
		s.accent.ready = {"ground", 0.45f, 1.25f}; s.accent.off = {"block", 0.70f, 0.62f};
		s.accent.glow = {4.8f, 1.4f, 0.7f};
		s.accent.habit = {10.f, 1.4f, {0.f, 0.f, -9.f}, {5.f, 0.f, 0.f}, 1};
		s.accent.windup = {8.f, 10.f, 0.f};
		s.trial.text = "Take six blows on one knee in one fight without being hurt"; s.trial.goal = 6; s.trial.finisher = "Buried Upright";
		s.trial.mods[0] = {"Broad Back", "Friends are sheltered from twice as far away", ModEffect::Sign, 2.f};
		s.trial.mods[1] = {"Ballast Stone", "Every blow taken on one knee gives back 8 guard", ModEffect::SignGuard, 8.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::FaultReader);
		s.sign.hold = FaultHold; s.sign.swing = FaultSwing; s.sign.cut = FaultCut; s.sign.asks = "hollow";
		s.look = FaultLook;
		s.accent.own = true;
		s.accent.trail = {2.0f, 2.6f, 2.8f}; s.accent.broad = 0.52f; s.accent.linger = 0.28f; s.accent.shed = Shed::None;
		s.accent.impact[0] = {"hit_bronze", 0.75f, 1.46f}; s.accent.impact[1] = {"bell", 0.35f, 1.35f};
		s.accent.ready = {"arc", 0.35f, 1.20f}; s.accent.off = {"ground", 0.80f, 1.70f};
		s.accent.glow = {2.6f, 3.8f, 4.4f};
		s.accent.habit = {8.f, 1.4f, {0.f, 0.f, 5.f}, {6.f, 0.f, 0.f}, 6};
		s.accent.windup = {-9.f, 6.f, 0.f};
		s.trial.text = "Find four foes with one note through the ground"; s.trial.goal = 4; s.trial.finisher = "Hollow Ground";
		s.trial.mods[0] = {"Low Pitch", "The note carries twice as far", ModEffect::Sign, 2.f};
		s.trial.mods[1] = {"Answering Stone", "The note that comes up strikes 40% harder", ModEffect::SignForce, 1.40f};
	}
	{
		ArmSheet& s = b.Of(Weapon::ColumnBreak);
		s.sign.tick = BreakTick; s.sign.swing = BreakSwing; s.sign.wall = BreakWall; s.sign.hit = BreakHit; s.sign.asks = "cover";
		s.look = BreakLook;
		s.accent.own = true;
		s.accent.trail = {1.8f, 1.4f, 1.2f}; s.accent.broad = 0.30f; s.accent.linger = 0.20f; s.accent.shed = Shed::Sand;
		s.accent.impact[0] = {"hit_stone", 1.00f, 1.02f}; s.accent.impact[1] = {"crack", 0.40f, 0.80f};
		s.accent.ready = {"clatter", 0.45f, 0.75f}; s.accent.off = {"rockfall", 0.60f, 1.45f};
		s.accent.glow = {4.6f, 2.2f, 1.2f};
		s.accent.habit = {9.f, 1.8f, {0.f, 0.f, -6.f}, {-7.f, 0.f, 0.f}, 1};
		s.accent.windup = {-4.f, -28.f, 0.f};
		s.trial.text = "Break fragments from stone or armour five times in one fight"; s.trial.goal = 5; s.trial.finisher = "Fallen Order";
		s.trial.mods[0] = {"Loose Drum", "Three more fragments fly", ModEffect::Sign, 3.f};
		s.trial.mods[1] = {"Coarse Grain", "Fragments hit 35% harder", ModEffect::SignForce, 1.35f};
	}
}
} // namespace ab
