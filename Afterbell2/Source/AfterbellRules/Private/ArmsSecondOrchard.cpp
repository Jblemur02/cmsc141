// The Orchard of Names: seven weapons for blossom, thorns and names that are not one's own.
// Nothing here is made of Mat::Leaf or Mat::Maple: those are cut out of a picture and leave holes in anything solid.
#include "ArmsSecond.h"

namespace ab
{
using namespace second;
namespace
{
// ---- Plum Rain: aerial cuts scatter petals that briefly obscure the landing ----

/** Every cut in the air shakes the tree. The petals come down with him. */
void PlumSwing(MeleeCall& c) { if (c.plunge || c.in.airborne) { c.Mem().value = std::min(c.Mem().value + 1.f, 3.f); c.Arm(3.f); } }
void PlumTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	const Hero& h = c.Ren();
	if (m.value <= 0.f || c.in.airborne || (h.act == Act::Attack && h.mv && h.mv == &c.def.plunge && h.t < h.mv->FirstHit() + 0.04f)) { return; }
	const float many = m.value;
	m.value = 0.f;
	GroundMark& g = c.Patch(h.pos, 190.f + 30.f * many, c.Mod(3.f));
	g.hides = true; g.high = 230.f;
	Done(c, h.pos + Vec3(0.f, 0.f, 140.f), c.Nearest(h.pos, 300.f));
	// Nobody who stands in it sees where he came down. A strong man guesses, with his shield on the wrong side.
	for (Fighter& f : c.duel.foes) { if (f.Alive() && f.act != Act::Dormant && Dist2D(f.pos, h.pos) < 340.f + f.radius) { if (Strong(f)) { c.Bare(f, 0.9f); c.Stagger(f, 0.f, 10.f); } else { c.Daze(f, 0.9f); } } }
}
void PlumLook(Forge& f)
{
	// A bough that somebody has put an edge on. It still blooms.
	const float r = f.Reach();
	f.Grip(-9.f, 5.f, 1.4f);
	f.Flat(Mat::Bark, {{4.f, 2.4f}, {15.f, 1.4f}, {22.f, 6.f}, {30.f, 5.f}, {30.f, 1.5f}, {24.f, 0.f}, {16.f, -3.4f}, {4.f, -2.2f}}, 2.8f);
	f.Blade({24.f, r - 24.f, 9.f, 2.2f, 1.f, 1.f});
	for (const Vec2 at : {Vec2(14.f, 5.f), Vec2(20.f, -5.f), Vec2(27.f, 9.f)}) { for (int i = 0; i < 5; ++i) { const float a = 72.f * static_cast<float>(i) * kDeg; f.Knob(Mat::ClothCream, {at.x + 2.4f * std::cos(a), at.y + 2.4f * std::sin(a), 1.f}, 1.8f); } f.Knob(Mat::ClothRed, {at.x, at.y, 2.4f}, 1.1f); }
}

// ---- Sap Tap: a thrust into a vine draws sap that slows the next enemy hit ----

void SapWet(MeleeCall& c) { c.Mem().step = 0; c.Arm(8.f); }
/** Green wood runs sooner than a man does: three light points, or one deep one. */
void SapHit(MeleeCall& c)
{
	if (c.foe->kind == Foe::Dummy || c.Armed() || c.plunge) { return; }
	if (c.heavy) { SapWet(c); return; }
	if (++c.Mem().step >= 3) { SapWet(c); }
}
void SapCut(MeleeCall& c)
{
	WorldThing vine;
	if (!c.Armed() && c.Ask("vine", Ahead(c, 190.f), 240.f, vine) && c.Use(vine, YawDir(c.Ren().yaw))) { SapWet(c); }
}
/** It drips from the point. The next man who lifts his arm lifts it through resin. */
void SapTick(MeleeCall& c)
{
	if (!c.Armed()) { return; }
	Fighter* f = c.Nearest(c.Ren().pos, 520.f, [](const Fighter& g) { return SignCall::Winding(g) && g.t < 0.12f; });
	if (!f) { return; }
	if (!c.Slow(*f, 2.5f * c.Mod(1.f))) { c.Stagger(*f, 0.f, 14.f); }
	Done(c, f->pos + Vec3(0.f, 0.f, 120.f), f);
}
void SapLook(Forge& f)
{
	// A tap: a spout below the point, a cup on it, and the drop that has not fallen yet.
	const float r = f.Reach();
	f.Pole(-82.f, r - 34.f, 2.f, 4);
	f.Blade({r - 34.f, 34.f, 0.f, 3.f, 0.8f, 1.6f, 0.8f, Tip::Point, true});
	f.Flat(f.wood, {{r - 48.f, 0.f}, {r - 42.f, 0.f}, {r - 38.f, -13.f}, {r - 44.f, -15.f}}, 3.f);
	f.Dish(f.metal, r - 41.f, -18.f, 6.f, 4.f);
	f.Knob(Mat::SpiritGold, {r - 41.f, -23.f, 0.f}, 2.8f);
	f.Rope({r - 60.f, 2.f, 0.f}, {r - 36.f, 2.f, 0.f}, -6.f, 0.9f, Mat::StoneMoss);
}

// ---- Briar Rose: hold a snared target in place at the cost of Ren's movement ----

void RoseLoose(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (Fighter* f = c.duel.Find(m.foe)) { if (f->Alive() && SignCall::Movable(*f)) { f->pinned = 0.f; } }
	m.foe = -1; m.step = 0; m.clock[0] = 1.6f;
	c.Lift(); c.Fade();
}
void RoseHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (c.killed || c.plunge || m.clock[0] > 0.f || m.step == 2 || c.foe->kind == Foe::Dummy) { return; }
	m.foe = c.foe->id; m.step = 1;
	c.Arm(0.45f);
}
/** Whoever keeps the button down after a hit keeps the thorns in. Neither of them goes anywhere. */
void RoseHold(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	Fighter* f = c.duel.Find(m.foe);
	if (c.heavy || m.step == 0 || c.held < 0.16f || c.in.mounted) { return; }
	if (!f || !f->Alive() || Dist2D(f->pos, c.Ren().pos) > 640.f) { RoseLoose(c); return; }
	if (m.step == 1)
	{
		m.step = 2; m.value = c.Mod(4.f); m.clock[1] = 0.f;
		c.Lift();
		c.Line(c.Ren().pos, f->pos, 6.f, m.value + 0.2f).high = 30.f;
		if (!SignCall::Movable(*f))
		{
			// Too strong to be held. It costs him his footing, and Ren nothing.
			c.Stagger(*f, 0.f, 30.f);
			Done(c, f->pos + Vec3(0.f, 0.f, 90.f), f);
			RoseLoose(c);
			m.clock[0] = 3.f;
			return;
		}
		Done(c, f->pos + Vec3(0.f, 0.f, 90.f), f);
	}
	m.value -= c.dt;
	if (m.value <= 0.f) { RoseLoose(c); return; }
	c.Arm(0.12f);
	c.Pin(*f, 0.10f);
	if (m.clock[1] <= 0.f) { m.clock[1] = 0.45f; c.Hurt(*f, 10.f, 8.f, false); }
}
void RoseTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.step != 2) { return; }
	const Fighter* f = c.duel.Find(m.foe);
	if (!f || !f->Alive() || !c.Armed() || c.Ren().act == Act::Dodge || c.Ren().act == Act::Roll) { RoseLoose(c); return; }
	c.Walk(0.f);
	for (GroundMark& g : c.duel.marks) { if (g.arm == c.weapon) { g.a = c.Ren().pos; g.b = f->pos; } }
}
void RoseLook(Forge& f)
{
	// A cane with its thorns on, a rose for a guard and a tip that never learned to be straight.
	const float r = std::min(f.Reach(), 120.f);
	f.Grip(-10.f, 6.f, 1.8f);
	for (int i = 0; i < 6; ++i) { const float a = 60.f * static_cast<float>(i) * kDeg; f.Knob(Mat::ClothRed, {9.f + 1.5f * std::cos(a), 5.f * std::cos(a), 5.f * std::sin(a)}, 3.4f); }
	const Vec3 p[5] = {{10.f, 0.f, 0.f}, {r * 0.32f, 13.f, 0.f}, {r * 0.55f, -7.f, 0.f}, {r * 0.78f, 12.f, 0.f}, {r, -4.f, 0.f}};
	for (int i = 0; i < 4; ++i)
	{
		f.Rope(p[i], p[i + 1], 0.f, 1.9f - 0.3f * static_cast<float>(i), Mat::StoneMoss);
		for (int k = 1; k < 4; ++k) { const Vec3 at = Mix(p[i], p[i + 1], 0.25f * static_cast<float>(k)); const float s = (k + i) & 1 ? 1.f : -1.f; f.Spike(f.metal, at, at + Vec3(-3.f, 7.f * s, 0.f), 1.3f); }
	}
	f.Streamer(20.f, 4.f, 12.f, 7.f, Mat::StoneMoss);
}

// ---- Memory Leaf: a fan parry reveals the real attacker among magical doubles ----

void LeafParry(MeleeCall& c)
{
	Fighter* f = c.foe;
	if (!f || !f->Alive()) { return; }
	SignMemory& m = c.Mem();
	m.foe = f->id;
	c.Reveal(*f, c.Mod(8.f)); c.Mark(*f, c.Mod(8.f));
	c.Arm(4.f);
	// The others forget whose memory they are, for as long as the leaf is in the air.
	for (Fighter& d : c.duel.foes) { if (d.id != f->id && d.Alive() && (d.kind == Foe::Copy || (d.kind == f->kind && !Strong(d) && Dist2D(d.pos, f->pos) < 700.f))) { c.Daze(d, 1.2f); } }
}
/** The next stroke of the fan sends the leaf. It knows the way, whatever stands in between. */
void LeafSwing(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	Fighter* f = c.duel.Find(m.foe);
	if (!c.Armed() || c.plunge) { return; }
	if (!f || !f->Alive()) { c.Fade(); return; }
	m.foe = -1;
	c.Ring(f->pos, f, 0.32f, 90.f, 17.f, 16.f, "memory_leaf");
	Done(c, f->pos + Vec3(0.f, 0.f, 150.f), f);
}
void LeafLook(Forge& f)
{
	// One leaf, folded along the middle, with the names in its veins.
	const float r = f.Reach();
	f.Grip(-10.f, 4.f, 1.3f);
	f.Flat(Mat::ClothRed, {{4.f, 2.f}, {8.f, 13.f}, {15.f, 11.f}, {14.f, 26.f}, {24.f, 18.f}, {r - 8.f, 21.f}, {r - 9.f, 10.f}, {r + 1.f, 0.f}, {r - 9.f, -10.f}, {r - 8.f, -21.f}, {24.f, -18.f}, {14.f, -26.f}, {15.f, -11.f}, {8.f, -13.f}, {4.f, -2.f}}, 0.7f);
	for (const float a : {-58.f, -30.f, 0.f, 30.f, 58.f}) { f.Spike(f.metal, {4.f, 0.f, 0.f}, {4.f + (r - 10.f) * std::cos(a * kDeg), (r - 10.f) * std::sin(a * kDeg), 0.f}, 1.5f); }
	f.Knob(Mat::Gold, {4.f, 0.f, 0.f}, 2.4f);
}

// ---- Pruner's Moon: sever a healing tether to pass a small heal to a nearby ally ----

/** A chanter's thread hangs in the air while the prayer lasts. In anybody else the crook has to find it first. */
bool Threaded(const Fighter& f) { return f.kind == Foe::Chanter && Casting(f); }
void MoonTick(MeleeCall& c)
{
	const Fighter* f = c.Nearest(c.Ren().pos, 330.f, Threaded);
	if (f) { c.Mem().foe = f->id; c.Arm(0.12f); }
}
void MoonHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	Fighter& f = *c.foe;
	if (c.plunge || f.kind == Foe::Dummy) { return; }
	const bool open = Threaded(f) || (c.Armed() && m.foe == f.id);
	if (!open) { if (c.heavy && !c.killed && m.clock[0] <= 0.f) { m.foe = f.id; c.Arm(5.f); } return; }
	m.foe = -1; m.clock[0] = 1.5f;
	if (!c.killed) { if (!c.Disarm(f, 0.6f)) { c.Stagger(f, 0.f, 10.f); } }
	const float n = 7.f * c.Mod(1.f);
	Ally* near = nullptr;
	for (Ally& a : c.duel.allies) { if (a.hp > 0.f && Dist2D(a.pos, c.Ren().pos) < 1200.f && (!near || Dist2D(a.pos, c.Ren().pos) < Dist2D(near->pos, c.Ren().pos))) { near = &a; } }
	if (near) { near->hp += n * 2.f; c.Play("heal", near->pos + Vec3(0.f, 0.f, 120.f)); }
	else { c.Heal(n); }
	Done(c, c.at, &f);
}
void MoonLook(Forge& f)
{
	// A crook on a short pole, thin as the moon on its second day, with a cord to pull.
	const float r = f.Reach();
	f.Pole(-30.f, r - 26.f, 1.9f, 3);
	f.Place([](Forge& g) { g.Blade({0.f, 44.f, 26.f, 2.4f, 0.5f, 3.f}); }, r - 30.f, -2.f, 28.f);
	f.Blade({r - 28.f, 14.f, -7.f, 1.7f, 0.4f});
	f.Rope({r - 24.f, 6.f, 0.f}, {-22.f, -3.f, 0.f}, 7.f, 0.6f, Mat::ClothRed);
	f.Knob(Mat::Ivory, {-31.f, 0.f, 0.f}, 3.f);
}

// ---- Honeycomb: a charged swing leaves a sticky patch on an enemy shield ----

void HoneyHold(MeleeCall& c) { if (c.heavy && c.held > 0.40f && c.Ren().act == Act::Charge) { c.Arm(0.30f); } }
void HoneySwing(MeleeCall& c) { c.Mem().step = c.Armed() && c.heavy && !c.plunge ? 1 : 0; }
/** It sticks where it lands. A shield cannot be lifted out of it, and an arm only slowly. */
void HoneyHit(MeleeCall& c)
{
	if (c.Mem().step != 1) { return; }
	c.Mem().step = 0;
	Fighter& f = *c.foe;
	if (!c.killed)
	{
		const float sticks = c.Mod(4.f);
		if (SignCall::Shielded(f)) { c.Bare(f, sticks); }
		if (!c.Slow(f, sticks)) { c.Stagger(f, 0.f, 10.f); }
		c.Stagger(f, 0.f, 12.f);
	}
	Done(c, c.at, &f);
}
void HoneyLook(Forge& f)
{
	// Seven cells, all with wax over them, one of them running out.
	const float r = f.Reach();
	f.Pole(-12.f, r - 28.f, 2.3f, 1);
	f.Grip(-12.f, 8.f, 2.4f);
	const float cell = 7.6f;
	for (int i = 0; i < 7; ++i)
	{
		const float a = 60.f * static_cast<float>(i) * kDeg, d = i == 6 ? 0.f : cell * 1.72f;
		const float x = r - 21.f + d * std::cos(a), y = d * std::sin(a);
		std::vector<Vec2> hex;
		for (int k = 0; k < 6; ++k) { hex.push_back({x + cell * std::cos((30.f + 60.f * static_cast<float>(k)) * kDeg), y - cell * std::sin((30.f + 60.f * static_cast<float>(k)) * kDeg)}); }
		f.Flat(i == 6 ? Mat::SpiritGold : i & 1 ? f.metal : Mat::Gold, hex, i == 6 ? 15.f : 11.f);
	}
	f.Streamer(r - 30.f, -14.f, 10.f, 4.f, Mat::SpiritGold);
}

// ---- Blood Plum: sheathing after a perfect dodge draws an arc behind Ren ----

void BloodEvade(MeleeCall& c) { if (c.foe) { c.Mem().foe = c.foe->id; c.Arm(2.5f); } }
/** He turns his back on the man and puts the sword away. It goes through whoever stands behind him first. */
bool BloodPress(MeleeCall& c)
{
	if (c.button != Button::Sheathe || !c.Armed() || c.in.mounted) { return false; }
	const Fighter* f = c.duel.Find(c.Mem().foe);
	if (!f || !f->Alive() || Dist2D(f->pos, c.Ren().pos) > 700.f) { f = c.Nearest(c.Ren().pos, 420.f); }
	if (!f) { return false; }
	Move m = c.def.light[2];
	const float force = c.def.heavy.strikes.back().damage, reach = 340.f * c.Mod(1.f);
	Recast(m, "plum_sheathe", Clip::HeavySweep, 0.70f, 0.50f, 0.f);
	m.strikes = {ArcOf(0.10f, 0.22f, 100.f, 260.f, reach, force * 1.5f, 48.f, SF_Heavy, 260.f)};
	if (!c.Swing(m, true)) { return false; }
	c.Ren().yaw = DirYaw(c.Ren().pos - f->pos);
	Done(c, c.Ren().pos - YawDir(c.Ren().yaw) * 110.f + Vec3(0.f, 0.f, 110.f), f);
	return true;
}
void BloodLook(Forge& f)
{
	// The scabbard is part of it: a red one, held along the back of the blade.
	const float r = f.Reach();
	f.Grip(-13.f, 5.f, 1.5f);
	f.Guard(GuardKind::Disc, 6.f, 6.f);
	f.Blade({4.f, r - 4.f, 27.f, 1.8f, 1.2f});
	f.Flat(f.metal, {{1.f, 1.f}, {5.f, 1.f}, {9.f, -12.f}, {5.f, -12.f}}, 2.8f);
	f.Place([r](Forge& g) { g.Blade({0.f, r - 34.f, 16.f, 3.f, 2.6f, 0.f, 2.2f, Tip::Square}, Mat::ClothRed); }, 4.f, -9.f, -10.f);
	f.Knob(Mat::ClothRed, {3.f, -9.f, 0.f}, 3.4f);
	f.Tassel(0.f, 18.f, Mat::ClothRed);
}
} // namespace

void ArmsOrchard(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::PlumRain);
		s.sign.swing = PlumSwing; s.sign.tick = PlumTick;
		s.look = PlumLook;
		s.accent.own = true;
		s.accent.trail = {4.2f, 1.6f, 2.4f}; s.accent.broad = 0.38f; s.accent.linger = 0.26f; s.accent.shed = Shed::Petals;
		s.accent.impact[0] = {"hit_steel", 0.60f, 1.52f}; s.accent.impact[1] = {"hit_paper", 0.45f, 1.40f};
		s.accent.ready = {"gather", 0.35f, 1.80f}; s.accent.off = {"cloud", 0.60f, 1.35f};
		s.accent.glow = {5.2f, 2.2f, 3.2f};
		s.accent.habit = {5.f, 1.3f, {4.f, 0.f, 6.f}, {0.f, 0.f, 360.f}, 1};
		s.accent.windup = {-4.f, 18.f, 5.f};
		s.trial.text = "Come down in petals five times in one fight without being hurt"; s.trial.goal = 5; s.trial.finisher = "Windfall";
		s.trial.mods[0] = {"Late Bloom", "The petals hang for 6 seconds", ModEffect::Sign, 6.f};
		s.trial.mods[1] = {"Light Bough", "The cut after a landing is 30% quicker", ModEffect::SignHaste, 1.30f};
	}
	{
		ArmSheet& s = b.Of(Weapon::SapTap);
		s.sign.hit = SapHit; s.sign.cut = SapCut; s.sign.tick = SapTick; s.sign.asks = "vine";
		s.look = SapLook;
		s.accent.own = true;
		s.accent.trail = {3.0f, 2.2f, 0.6f}; s.accent.broad = 0.20f; s.accent.linger = 0.40f; s.accent.shed = Shed::Drops;
		s.accent.impact[0] = {"hit_sap", 0.80f, 1.10f}; s.accent.impact[1] = {"hit_wood", 0.40f, 1.45f};
		s.accent.ready = {"dry", 0.40f, 0.62f}; s.accent.off = {"grip_low", 0.75f, 0.60f};
		s.accent.glow = {4.8f, 3.4f, 0.8f};
		s.accent.habit = {8.f, 1.8f, {0.f, 4.f, 0.f}, {-24.f, 8.f, 0.f}, 1};
		s.accent.windup = {-7.f, 8.f, -4.f};
		s.trial.text = "Slow five blows with sap in one fight without being hurt"; s.trial.goal = 5; s.trial.finisher = "Slow Season";
		s.trial.mods[0] = {"Thick Resin", "Sap clings twice as long", ModEffect::Sign, 2.f};
		s.trial.mods[1] = {"Full Cup", "Every third slowed blow gives an echo charge", ModEffect::SignCharge, 3.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::BriarRose);
		s.sign.hit = RoseHit; s.sign.hold = RoseHold; s.sign.tick = RoseTick;
		s.look = RoseLook;
		s.accent.own = true;
		s.accent.trail = {3.4f, 0.8f, 1.2f}; s.accent.broad = 0.16f; s.accent.linger = 0.30f; s.accent.shed = Shed::Petals;
		s.accent.impact[0] = {"hit_reed", 0.85f, 0.88f}; s.accent.impact[1] = {"hit_flint", 0.35f, 1.42f};
		s.accent.ready = {"string_pull", 0.50f, 0.75f}; s.accent.off = {"grip_low", 0.80f, 1.10f};
		s.accent.glow = {4.6f, 1.1f, 1.6f};
		s.accent.habit = {7.f, 2.0f, {3.f, 0.f, -5.f}, {0.f, 0.f, 45.f}, 2};
		s.accent.windup = {4.f, -30.f, 0.f};
		s.trial.text = "Hold four foes in the thorns in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "Hedge Law";
		s.trial.mods[0] = {"Old Wood", "A snare holds for up to 6 seconds", ModEffect::Sign, 6.f};
		s.trial.mods[1] = {"Barbs", "The thorns bite 50% harder", ModEffect::SignForce, 1.50f};
	}
	{
		ArmSheet& s = b.Of(Weapon::MemoryLeaf);
		s.sign.parry = LeafParry; s.sign.swing = LeafSwing;
		s.look = LeafLook;
		s.accent.own = true;
		s.accent.trail = {3.8f, 1.4f, 0.6f}; s.accent.broad = 0.90f; s.accent.linger = 0.22f; s.accent.shed = Shed::Leaves;
		s.accent.impact[0] = {"hit_paper", 0.80f, 0.86f}; s.accent.impact[1] = {"hit_wood", 0.35f, 1.62f};
		s.accent.ready = {"mark", 0.50f, 1.20f}; s.accent.off = {"echo_hit", 0.50f, 1.60f};
		s.accent.glow = {5.4f, 2.4f, 1.0f};
		s.accent.habit = {8.5f, 1.8f, {0.f, 0.f, 5.f}, {18.f, 0.f, 90.f}, 1};
		s.accent.windup = {3.f, 16.f, -6.f};
		s.trial.text = "Send five leaves after the real attacker in one fight, unhurt"; s.trial.goal = 5; s.trial.finisher = "True Name";
		s.trial.mods[0] = {"Pressed Leaf", "The real attacker stays marked for 20 seconds", ModEffect::Sign, 20.f};
		s.trial.mods[1] = {"Autumn Edge", "The leaf cuts 40% deeper", ModEffect::SignForce, 1.40f};
	}
	{
		ArmSheet& s = b.Of(Weapon::PrunersMoon);
		s.sign.tick = MoonTick; s.sign.hit = MoonHit;
		s.look = MoonLook;
		s.accent.own = true;
		s.accent.trail = {3.0f, 3.0f, 2.2f}; s.accent.broad = 0.34f; s.accent.linger = 0.28f; s.accent.shed = Shed::Leaves;
		s.accent.impact[0] = {"hit_steel", 0.65f, 1.28f}; s.accent.impact[1] = {"hit_string", 0.45f, 1.35f};
		s.accent.ready = {"string_pull", 0.45f, 1.20f}; s.accent.off = {"string_loose", 0.80f, 1.40f};
		s.accent.glow = {2.4f, 4.4f, 2.4f};
		s.accent.habit = {9.5f, 1.8f, {0.f, 0.f, 8.f}, {30.f, 0.f, 0.f}, 1};
		s.accent.windup = {9.f, 12.f, 0.f};
		s.trial.text = "Sever five threads in one fight without being hurt"; s.trial.goal = 5; s.trial.finisher = "Winter Pruning";
		s.trial.mods[0] = {"Clean Cut", "A severed thread heals half as much again", ModEffect::Sign, 1.50f};
		s.trial.mods[1] = {"Dead Wood", "Every severed thread gives back 10 guard", ModEffect::SignGuard, 10.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::Honeycomb);
		s.sign.hold = HoneyHold; s.sign.swing = HoneySwing; s.sign.hit = HoneyHit;
		s.look = HoneyLook;
		s.accent.own = true;
		s.accent.trail = {4.0f, 2.5f, 0.5f}; s.accent.broad = 0.56f; s.accent.linger = 0.34f; s.accent.shed = Shed::Drops;
		s.accent.impact[0] = {"hit_wax", 0.95f, 0.90f}; s.accent.impact[1] = {"hit_bronze", 0.45f, 0.72f};
		s.accent.ready = {"grip_low", 0.55f, 1.30f}; s.accent.off = {"hit_sap", 0.85f, 0.62f};
		s.accent.glow = {5.6f, 3.6f, 0.6f};
		s.accent.habit = {7.5f, 1.4f, {3.f, 0.f, -6.f}, {-14.f, 0.f, 40.f}, 1};
		s.accent.windup = {-5.f, -16.f, 8.f};
		s.trial.text = "Stick five foes fast in one fight without being hurt"; s.trial.goal = 5; s.trial.finisher = "Full Comb";
		s.trial.mods[0] = {"Old Honey", "It sticks for 8 seconds", ModEffect::Sign, 8.f};
		s.trial.mods[1] = {"Wax Cap", "Every foe it sticks to gives back 12 guard", ModEffect::SignGuard, 12.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::BloodPlum);
		s.sign.evade = BloodEvade; s.sign.press = BloodPress;
		s.look = BloodLook;
		s.accent.own = true;
		s.accent.trail = {4.4f, 0.5f, 0.9f}; s.accent.broad = 0.44f; s.accent.linger = 0.38f; s.accent.shed = Shed::Petals;
		s.accent.impact[0] = {"hit_steel", 0.85f, 1.08f}; s.accent.impact[1] = {"hit_sap", 0.35f, 1.40f};
		s.accent.ready = {"clack", 0.45f, 1.70f}; s.accent.off = {"swing_heavy", 0.85f, 1.20f};
		s.accent.glow = {5.6f, 0.8f, 1.2f};
		s.accent.habit = {10.f, 2.0f, {-4.f, -4.f, -6.f}, {-30.f, 0.f, 0.f}, 1};
		s.accent.windup = {5.f, 24.f, 0.f};
		s.trial.text = "Draw five arcs behind him in one fight without being hurt"; s.trial.goal = 5; s.trial.finisher = "Stone and Fruit";
		s.trial.mods[0] = {"Long Sleeve", "The arc behind him reaches 30% further", ModEffect::Sign, 1.30f};
		s.trial.mods[1] = {"Second Pressing", "Every second arc gives an echo charge", ModEffect::SignCharge, 2.f};
	}
}
} // namespace ab
