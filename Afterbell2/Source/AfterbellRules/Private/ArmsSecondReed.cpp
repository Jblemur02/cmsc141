// Reed Delta: seven weapons for river mist, rice water and flood locks. Millrace, the eighth, is in ArmsExamples.cpp.
#include "ArmsSecond.h"

namespace ab
{
using namespace second;
namespace
{
// ---- Blue Spindle: a riposte leaves a dye mark visible through river mist ----

bool Dyed(const Fighter& f) { return f.mark > 0.f && f.reveal > 0.f; }
/** The point goes back the way his blow came. The dye runs down the thread meanwhile. */
void SpindleParry(MeleeCall& c) { if (c.foe) { c.Arm(2.f); } }
/** The first thrust after a parry is the riposte. A man with dye on him is found through any mist: thrusts go all the way to him. */
void SpindleSwing(MeleeCall& c)
{
	if (c.plunge) { return; }
	if (c.Armed()) { c.move->id = "spindle_riposte"; }
	const Fighter* f = c.foe && c.foe->Alive() ? c.foe : c.Nearest(c.Ren().pos, 700.f, Dyed);
	if (!f || !Dyed(*f) || std::fabs(Side(c, f->pos)) > 30.f) { return; }
	const float gap = Dist2D(f->pos, c.Ren().pos) - f->radius - c.Ren().radius;
	if (gap > 160.f && gap < 700.f) { c.move->lunge = std::max(c.move->lunge, gap - 60.f); }
}
void SpindleHit(MeleeCall& c)
{
	if (!c.Armed() || !In(c, "spindle_riposte")) { return; }
	const float lasts = c.Mod(30.f);
	c.Reveal(*c.foe, lasts); c.Mark(*c.foe, lasts);
	Done(c, c.at, c.foe);
}
void SpindleLook(Forge& f)
{
	// A spinner's whorl for a guard, wound full of blue, and the needle that grows out of it.
	f.Grip(-10.f, 5.f, 1.2f);
	f.Dish(f.wood, 7.f, 0.f, 9.5f, 2.4f);
	f.Flat(Mat::ClothBlue, {{8.f, 2.f}, {15.f, 7.5f}, {24.f, 8.5f}, {34.f, 5.5f}, {42.f, 1.6f}, {42.f, -1.6f}, {34.f, -5.5f}, {24.f, -8.5f}, {15.f, -7.5f}, {8.f, -2.f}}, 3.2f);
	f.Bands(12.f, 36.f, 5, 5.4f, Mat::PorcelainBlue);
	f.Blade({40.f, f.Reach() - 40.f, 0.f, 1.1f, 0.5f, 0.f, 0.5f, Tip::Point, true});
	f.Rope({-10.f, 0.f, 0.f}, {-22.f, -14.f, 0.f}, 5.f, 0.6f, Mat::ClothBlue);
	f.Knob(f.metal, {-11.f, 0.f, 0.f}, 2.4f);
}

// ---- Lockjaw: catch a retreating guard and turn them toward a closing gate ----

/** On his way away from Ren: backing off, thrown back by the last blow, or running for the bell. */
bool Leaving(const SignCall& c, const Fighter& f) { return f.Alive() && Dot(f.vel + f.push, Norm(Flat(f.pos - c.Ren().pos))) > 90.f; }
void JawTick(MeleeCall& c)
{
	const Fighter* f = c.Nearest(c.Ren().pos, 220.f * c.Mod(1.f));
	if (f && f->kind != Foe::Dummy && Leaving(c, *f)) { c.Arm(0.20f); }
}
void JawSwing(MeleeCall& c) { if (c.Armed() && !c.plunge) { for (Strike& s : c.move->strikes) { s.reach *= c.Mod(1.f); } } }
/** Asked before the blow, because the blow itself throws him back. */
void JawStrike(MeleeCall& c) { c.Mem().foe = Leaving(c, *c.foe) ? c.foe->id : -1; }
/** The hook goes round his neck: he is pulled back in and stands with his back to Ren. */
void JawHit(MeleeCall& c)
{
	if (c.Mem().foe != c.foe->id || c.killed) { return; }
	c.Mem().foe = -1;
	Fighter& f = *c.foe;
	if (c.Trip(f, 0.9f))
	{
		WorldThing gate;
		if (c.Ask("gate", f.pos, 700.f, gate)) { c.Use(gate, Norm(Flat(gate.pos - f.pos))); c.Push(f, gate.pos - f.pos, 1500.f); f.yaw = DirYaw(gate.pos - f.pos); }
		else { c.Pull(f, 150.f); f.yaw = DirYaw(f.pos - c.Ren().pos); }
	}
	else { c.Bare(f, 0.9f); c.Stagger(f, 0.f, 10.f); }      // nobody turns a strong man round, but his shield goes with the hook
	Done(c, f.pos + Vec3(0.f, 0.f, 120.f), &f);
}
void JawLook(Forge& f)
{
	// The key of a sluice: a flat bar with an upper and a lower jaw, and teeth in both.
	const float r = f.Reach();
	f.Grip(-9.f, 7.f, 1.6f);
	f.Guard(GuardKind::Square, 8.f, 4.5f);
	f.Flat(f.metal, {{8.f, 2.6f}, {r - 30.f, 3.6f}, {r - 30.f, -3.6f}, {8.f, -2.6f}}, 1.4f);
	f.Flat(f.metal, {{r - 32.f, 3.f}, {r - 24.f, 15.f}, {r - 8.f, 19.f}, {r + 1.f, 11.f}, {r - 9.f, 12.f}, {r - 18.f, 8.f}, {r - 22.f, -1.f}}, 1.5f);
	f.Flat(f.metal, {{r - 32.f, -3.f}, {r - 25.f, -11.f}, {r - 13.f, -14.f}, {r - 5.f, -7.f}, {r - 14.f, -7.f}, {r - 20.f, -4.f}, {r - 22.f, 1.f}}, 1.5f);
	for (const float x : {20.f, 30.f, 40.f}) { f.Spike(f.metal, {x, -2.6f, 0.f}, {x + 1.f, -8.f, 0.f}, 1.8f); }
	f.Hoop(f.metal, -13.f, 0.f, 4.4f, 1.f);
	f.Tassel(-13.f, 14.f);
}

// ---- Egret: standing still in water primes a sudden two-step thrust ----

/** A bird that does not move is a bird that will strike. On a wet street he has to set his feet first, behind the guard, and it takes twice as long. */
void EgretTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	const float went = Dist2D(c.Ren().pos, m.at), wet = Wet(c);
	m.at = c.Ren().pos;
	const bool calm = Still(c) && went < 4.f && ((c.Water() && c.Ren().act == Act::Free) || (wet > 0.f && c.Ren().act == Act::Guard));
	if (calm) { m.value = std::min(1.f, m.value + c.dt * wet / 0.6f); }
	else if (c.Ren().act != Act::Attack) { m.value = std::max(0.f, m.value - c.dt * 2.f); }
	if (calm && m.value >= 1.f) { c.Arm(1.1f); }
}
void EgretSwing(MeleeCall& c)
{
	if (!c.Armed() || c.plunge) { return; }
	Move& m = *c.move;
	const float force = c.heavy ? 1.5f : 1.f, slow = c.heavy ? 1.25f : 1.f, f = c.def.light[0].strikes[0].damage;
	Recast(m, "egret_step", Clip::Thrust, 0.86f * slow, 0.62f * slow, 340.f + 180.f * c.Mod(1.f));
	m.strikes = {ThrustOf(0.10f * slow, 0.20f * slow, 350.f, 42.f, f * 1.12f * force, 14.f * force, SF_None, 30.f), ThrustOf(0.34f * slow, 0.46f * slow, 430.f, 48.f, f * 1.5f * force, 22.f * force, SF_Heavy, 380.f)};
	c.Mem().value = 0.f;
	Done(c, Ahead(c, 120.f, 110.f), c.foe);
}
void EgretLook(Forge& f)
{
	// A long neck in an S, a white head, the crest behind it and the beak in front.
	const float r = f.Reach();
	f.Pole(-78.f, r - 62.f, 1.9f, 3);
	f.Flat(Mat::Ivory, {{r - 66.f, 2.f}, {r - 52.f, 5.f}, {r - 42.f, 12.f}, {r - 30.f, 13.f}, {r - 24.f, 8.f}, {r - 30.f, 3.f}, {r - 40.f, 3.f}, {r - 50.f, -3.f}, {r - 66.f, -2.f}}, 1.8f);
	f.Blade({r - 30.f, 30.f, -5.f, 3.2f, 0.7f, 0.f, 0.8f, Tip::Point, true, 0, 0.f, 6.f});
	f.Streamer(r - 36.f, 10.f, 34.f, 4.f, Mat::Ivory);
	f.Streamer(r - 42.f, 6.f, 26.f, 3.f, f.trim);
	f.Head(HeadKind::Spike, -78.f, 6.f, -1.f);
}

// ---- Teeth of the Weir: brace in water to divert an incoming surge to either side ----

/** The butt goes into the river bed. Whoever stands in water and does not move is a weir. */
void WeirTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	const float wet = Wet(c);
	const bool braced = wet > 0.f && c.Ren().act == Act::Guard && Still(c);
	m.value = braced ? std::min(1.f, m.value + c.dt * wet / 0.22f) : 0.f;
	if (m.value < 1.f) { return; }
	c.Arm(0.20f);
	WorldThing surge;
	if (m.clock[0] <= 0.f && c.Ask("surge", c.Ren().pos, 500.f, surge) && c.Use(surge, YawRight(c.Ren().yaw) * (m.step % 2 ? -1.f : 1.f))) { m.clock[0] = 1.f; ++m.step; Done(c, Ahead(c, 120.f, 60.f)); }
}
/** To the side he leans to, and otherwise to each in turn. */
Vec3 WeirSide(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	const Vec3 right = YawRight(c.Ren().yaw);
	const float lean = Dot(c.in.move, right);
	return right * (std::fabs(lean) > 0.05f ? (lean > 0.f ? 1.f : -1.f) : ++m.step % 2 ? 1.f : -1.f);
}
bool WeirBlock(MeleeCall& c)
{
	if (!c.Armed()) { return false; }
	const Vec3 side = WeirSide(c);
	c.blow->push = 0.f; c.blow->guard *= 0.5f;
	if (c.foe && !c.shot)
	{
		// Whatever came at him goes on past him, with the man behind it.
		c.Stagger(*c.foe, 0.8f, 18.f);
		c.Push(*c.foe, side + c.dir * 0.5f, 1300.f * c.Mod(1.f));
	}
	Done(c, Ahead(c, 90.f, 90.f), c.foe);
	return false;
}
/** A wave along the ground breaks on the teeth and runs on as two small ones, left and right of him. */
bool WeirIncoming(MeleeCall& c)
{
	if (!c.Armed() || !(c.shot->wave || (c.shot->flags & SF_Wave))) { return false; }
	const float speed = Len(c.shot->vel), yaw = DirYaw(-c.shot->vel);
	for (const float a : {-70.f, 70.f})
	{
		Shot s;
		s.wave = true; s.pos = Ahead(c, 40.f); s.vel = YawDir(yaw + a) * std::max(speed, 700.f); s.life = 0.7f; s.pierce = 99; s.radius = 80.f; s.damage = 12.f; s.guard = 16.f; s.push = 420.f;
		c.Send(s);
	}
	Done(c, Ahead(c, 90.f, 60.f), c.foe);
	return true;
}
void WeirLook(Forge& f)
{
	// Five stakes on a beam, woven together at the foot.
	const float r = f.Reach();
	f.Pole(-74.f, r - 30.f, 2.2f, 2);
	f.Flat(f.wood, {{r - 34.f, 23.f}, {r - 27.f, 23.f}, {r - 27.f, -23.f}, {r - 34.f, -23.f}}, 2.6f);
	for (int i = -2; i <= 2; ++i) { const float y = 10.f * static_cast<float>(i), l = i ? 22.f - 2.f * std::fabs(static_cast<float>(i)) : 29.f; f.Spike(f.metal, {r - 28.f, y, 0.f}, {r - 28.f + l, y * 1.06f, 0.f}, 2.f); }
	for (const float x : {r - 22.f, r - 17.f}) { f.Rope({x, -20.f, 0.f}, {x, 20.f, 0.f}, 1.5f, 1.f); }
	f.Tassel(r - 36.f, 18.f, f.trim);
}

// ---- Rainsong: sweep a puddle into a fine spray that wets a group ----

/** The puddle has to run full again: soon in a river, slowly in the rain. The ribs drip when the next stroke is one that would take it up. */
void RainsongTick(MeleeCall& c)
{
	const Hero& h = c.Ren();
	if (Wet(c) <= 0.f || c.Mem().clock[0] > 0.f) { return; }
	if (h.act == Act::Charge || (h.act == Act::Attack && !h.heavyMove && h.combo == 2)) { c.Arm(0.60f); }
}
void RainsongSwing(MeleeCall& c)
{
	c.Mem().step = 0;
	if (!c.Armed() || c.plunge || !(c.heavy || c.combo == 3)) { return; }
	c.move->id = "rainsong_spray"; c.Mem().step = 1;
}
/** Everybody in front of him gets it in the face. A burning man is put out by it, a wet one is ready for lightning. */
void RainsongCut(MeleeCall& c)
{
	if (c.Mem().step != 1) { return; }
	c.Mem().step = 0;
	const float far = 420.f * c.Mod(1.f);
	int n = 0;
	const Fighter* first = nullptr;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || f.kind == Foe::Copy || Dist2D(f.pos, c.Ren().pos) > far + f.radius || std::fabs(Side(c, f.pos)) > 80.f || !c.Seen(f)) { continue; }
		c.Wet(f, 10.f); f.burn = 0.f;
		c.Daze(f, 1.f);
		n += f.kind == Foe::Dummy ? 0 : 1;
		if (!first) { first = &f; }
	}
	c.GoOff(Ahead(c, 170.f, 100.f), first);
	c.Trial(n);
	c.Mem().clock[0] = c.Water() ? 3.f : 5.f;
}
void RainsongLook(Forge& f)
{
	// The ribs of a paper umbrella without its paper, and a drop at the end of each.
	const float r = f.Reach();
	f.Grip(-9.f, 4.f, 1.4f);
	f.Dish(f.metal, 4.f, 0.f, 3.6f, 1.4f);
	for (int i = -3; i <= 3; ++i)
	{
		const float a = 24.f * static_cast<float>(i) * kDeg, l = r - 3.f - 3.f * static_cast<float>(i & 1);
		const Vec3 tip{4.f + (l - 4.f) * std::cos(a), l * std::sin(a), 0.f};
		f.Spike(f.wood, {4.f, 0.f, 0.f}, tip, 1.1f);
		f.Knob(Mat::PorcelainBlue, tip, 2.2f);
	}
	f.Flat(f.trim, {{8.f, 0.f}, {13.f, 13.f}, {19.f, 11.f}, {21.f, 5.f}, {22.f, 0.f}, {21.f, -5.f}, {19.f, -11.f}, {13.f, -13.f}}, 0.5f);
	f.Tassel(-10.f, 12.f, Mat::PorcelainBlue);
}

// ---- Rice Knife: cut tall grass to leave a concealed crouch path for an ally ----

const GroundMark* Swathe(const SignCall& c, const Vec3& at)
{
	for (const GroundMark& g : c.duel.marks) { if (g.arm == Weapon::RiceKnife && g.hides && g.Holds(at)) { return &g; } }
	return nullptr;
}
void RiceTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.clock[0] <= 0.f && (c.in.crouched || c.Ren().act == Act::Charge) && !c.in.mounted && !c.in.airborne) { c.Arm(0.20f); }
	// Whoever goes along the path behind him is not found there by a blow either.
	for (Ally& a : c.duel.allies)
	{
		if (a.hp <= 0.f || !Swathe(c, a.pos)) { continue; }
		if (m.foe == a.id) { a.hp = std::max(a.hp, m.value); }
		m.foe = a.id; m.value = a.hp;
		return;
	}
	m.foe = -1;
}
void RiceSwing(MeleeCall& c)
{
	c.Mem().step = 0;
	if (!c.Armed() || c.plunge) { return; }
	c.move->id = "rice_reap"; c.Mem().step = 1;
	for (Strike& s : c.move->strikes) { s.a0 *= 1.2f; s.a1 *= 1.2f; s.flags |= SF_Low; }
}
/** What stood there lies there, and leans together over the path. Nobody sees a crouching man in it, and whoever wades in goes slowly. */
void RiceCut(MeleeCall& c)
{
	if (c.Mem().step != 1) { return; }
	c.Mem().step = 0; c.Mem().clock[0] = 2.5f;
	const Vec3 from = c.Ren().pos - YawDir(c.Ren().yaw) * 60.f, to = Ahead(c, 380.f);
	WorldThing grass;
	const bool tall = c.Ask("grass", Ahead(c, 160.f), 260.f, grass) && c.Use(grass, YawDir(c.Ren().yaw));
	GroundMark& g = c.Line(from, to, 85.f, c.Mod(12.f) * (tall ? 2.f : 1.f));
	g.hides = g.slows = true; g.high = 130.f;
	c.GoOff(Mix(from, to, 0.5f) + Vec3(0.f, 0.f, 40.f), c.hits > 0 ? c.foe : nullptr);
}
void RiceKill(MeleeCall& c) { if (c.way != Way::None && Swathe(c, c.Ren().pos)) { c.Trial(++c.Mem().kept); } }
void RiceLook(Forge& f)
{
	// Straight, short and ugly, with a saw's edge at a right angle to the handle.
	const float r = f.Reach();
	f.Pole(-16.f, r - 20.f, 2.1f, 1);
	f.Grip(-14.f, 6.f, 2.3f);
	f.Flat(f.metal, {{r - 26.f, -3.f}, {r - 10.f, -4.f}, {r - 3.f, 8.f}, {r - 4.f, 26.f}, {r - 9.f, 42.f}, {r - 11.f, 25.f}, {r - 15.f, 10.f}, {r - 26.f, 3.f}}, 0.9f);
	for (int i = 0; i < 6; ++i) { const float y = 10.f + 5.f * static_cast<float>(i); f.Spike(f.metal, {r - 13.5f + 0.12f * y, y, 0.f}, {r - 19.f + 0.12f * y, y + 2.f, 0.f}, 1.2f); }
	f.Bands(r - 28.f, r - 20.f, 3, 2.8f, f.wrap);
	f.Rope({-16.f, 0.f, 0.f}, {-30.f, -4.f, 0.f}, 5.f);
}

// ---- Twin Banks: a timed offhand strike interrupts a second attacker during a duel ----

/** Somebody else is about to strike while he is busy with the first. The offhand club hums for as long as there is time. */
void BanksTick(MeleeCall& c)
{
	const Fighter* one = c.duel.Find(c.in.lock);
	if (!one || !one->Alive()) { one = c.Nearest(c.Ren().pos, 330.f); }
	if (!one || !one->aware || c.in.mounted) { return; }
	for (const Fighter& f : c.duel.foes)
	{
		const float left = Until(f);
		if (f.id == one->id || !f.Alive() || left < 0.08f || left > 0.62f || Dist2D(f.pos, c.Ren().pos) - f.radius > 300.f) { continue; }
		c.Mem().foe = f.id;
		c.Arm(0.10f);
		return;
	}
}
void BanksSwing(MeleeCall& c)
{
	const Fighter* f = c.duel.Find(c.Mem().foe);
	if (!c.Armed() || c.plunge || !f || !f->Alive()) { return; }
	const float at = Side(c, f->pos), side = at < 0.f ? -1.f : 1.f;
	c.move->id = "banks_apart";
	c.move->strikes.insert(c.move->strikes.begin(), ArcOf(0.05f, 0.12f, at - side * 28.f, at + side * 28.f, 310.f, 10.f, 24.f, SF_None, 200.f));
	c.Mem().step = 1;
}
void BanksHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.step != 1 || c.foe->id != m.foe || !In(c, "banks_apart")) { return; }
	m.step = 0; m.foe = -1;
	if (!c.killed && !c.Disarm(*c.foe, c.Mod(1.5f))) { c.Stagger(*c.foe, 0.f, 10.f); }
	Done(c, c.at, c.foe);
}
void BanksLook(Forge& f)
{
	// One bank of the river: high and steep on this side, washed out on the other, with two posts still in it.
	const float r = f.Reach();
	f.Grip(-10.f, 8.f, 2.f);
	f.Flat(f.wood, {{8.f, 2.4f}, {24.f, 3.f}, {32.f, 9.f}, {r - 10.f, 10.f}, {r, 4.f}, {r - 1.f, -3.f}, {r - 22.f, -7.f}, {24.f, -3.f}, {8.f, -2.4f}}, 3.6f);
	f.Bands(28.f, r - 10.f, 3, 5.2f, f.metal);
	for (const float x : {40.f, 56.f}) { f.Spike(f.metal, {x, 8.f, 0.f}, {x + 1.f, 16.f, 0.f}, 1.8f); }
	f.Pommel(-12.f, 3.f, HeadKind::Block);
	f.Rope({-12.f, 0.f, 0.f}, {14.f, -3.f, 0.f}, 8.f);
}
} // namespace

void ArmsReed(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::BlueSpindle);
		s.sign.parry = SpindleParry; s.sign.swing = SpindleSwing; s.sign.hit = SpindleHit;
		s.look = SpindleLook;
		s.accent.own = true;
		s.accent.trail = {0.5f, 1.2f, 4.2f}; s.accent.broad = 0.30f; s.accent.linger = 0.30f; s.accent.shed = Shed::Drops;
		s.accent.impact[0] = {"hit_reed", 0.80f, 1.45f}; s.accent.impact[1] = {"hit_water", 0.35f, 1.40f};
		s.accent.ready = {"string_pull", 0.55f, 1.50f}; s.accent.off = {"splash", 0.60f, 1.60f};
		s.accent.glow = {0.8f, 1.9f, 6.2f};
		s.accent.habit = {7.f, 1.8f, {2.f, 0.f, 3.f}, {0.f, 0.f, 360.f}, 1};
		s.accent.windup = {-5.f, -12.f, 0.f};
		s.trial.text = "Dye four ripostes into foes in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "Cast On";
		s.trial.mods[0] = {"Fast Blue", "The dye stays for 90 seconds", ModEffect::Sign, 90.f};
		s.trial.mods[1] = {"Slip Knot", "The cut after a dyed riposte is 30% quicker", ModEffect::SignHaste, 1.30f};
	}
	{
		ArmSheet& s = b.Of(Weapon::Lockjaw);
		s.sign.tick = JawTick; s.sign.swing = JawSwing; s.sign.strike = JawStrike; s.sign.hit = JawHit; s.sign.asks = "gate";
		s.look = JawLook;
		s.accent.own = true;
		s.accent.trail = {2.6f, 2.0f, 1.0f}; s.accent.broad = 0.34f; s.accent.linger = 0.14f; s.accent.shed = Shed::Drops;
		s.accent.impact[0] = {"hit_bronze", 0.80f, 0.92f}; s.accent.impact[1] = {"latch", 0.40f, 0.80f};
		s.accent.ready = {"clack", 0.40f, 1.05f}; s.accent.off = {"gates", 0.45f, 1.55f};
		s.accent.habit = {6.5f, 1.4f, {5.f, 0.f, 8.f}, {-26.f, 18.f, 60.f}, 2};
		s.accent.windup = {4.f, 16.f, 3.f};
		s.trial.text = "Hook four foes on their way back in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "Low Water Mark";
		s.trial.mods[0] = {"Long Bar", "The hook finds a retreating foe 40% further off", ModEffect::Sign, 1.40f};
		s.trial.mods[1] = {"Sluice Pin", "Every foe it turns round gives back 9 guard", ModEffect::SignGuard, 9.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::Egret);
		s.sign.tick = EgretTick; s.sign.swing = EgretSwing;
		s.look = EgretLook;
		s.accent.own = true;
		s.accent.trail = {2.8f, 3.0f, 3.0f}; s.accent.broad = 0.18f; s.accent.linger = 0.22f; s.accent.shed = Shed::Drops;
		s.accent.impact[0] = {"hit_bronze", 0.70f, 1.32f}; s.accent.impact[1] = {"hit_reed", 0.45f, 0.95f};
		s.accent.ready = {"gather", 0.45f, 1.40f}; s.accent.off = {"splash", 0.75f, 1.10f};
		s.accent.glow = {3.6f, 3.9f, 4.2f};
		s.accent.habit = {9.f, 2.4f, {0.f, 0.f, 6.f}, {-14.f, 0.f, 0.f}, 1};
		s.accent.windup = {-12.f, 0.f, 0.f};
		s.trial.text = "Strike four times with the two-step thrust in one fight, unhurt"; s.trial.goal = 4; s.trial.finisher = "White on Water";
		s.trial.mods[0] = {"Long Legs", "The second step goes twice as far", ModEffect::Sign, 2.f};
		s.trial.mods[1] = {"Cold Feet", "The two-step thrust gives back 12 guard", ModEffect::SignGuard, 12.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::TeethOfTheWeir);
		s.sign.tick = WeirTick; s.sign.block = WeirBlock; s.sign.incoming = WeirIncoming; s.sign.asks = "surge";
		s.look = WeirLook;
		s.accent.own = true;
		s.accent.trail = {0.9f, 2.2f, 1.9f}; s.accent.broad = 0.24f; s.accent.linger = 0.18f; s.accent.shed = Shed::Drops;
		s.accent.impact[0] = {"hit_wood", 0.85f, 0.88f}; s.accent.impact[1] = {"hit_bronze", 0.40f, 1.20f};
		s.accent.ready = {"grip_low", 0.60f, 0.85f}; s.accent.off = {"wave", 0.70f, 1.10f};
		s.accent.habit = {7.5f, 1.4f, {0.f, 0.f, -7.f}, {6.f, 0.f, 0.f}, 1};
		s.accent.windup = {-8.f, -8.f, 0.f};
		s.trial.text = "Turn five blows aside while braced in water in one fight, unhurt"; s.trial.goal = 5; s.trial.finisher = "Spring Flood";
		s.trial.mods[0] = {"Wide Stakes", "Whoever is turned aside goes half as far again", ModEffect::Sign, 1.50f};
		s.trial.mods[1] = {"Silt", "A blow turned aside gives back 12 guard", ModEffect::SignGuard, 12.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::Rainsong);
		s.sign.tick = RainsongTick; s.sign.swing = RainsongSwing; s.sign.cut = RainsongCut;
		s.look = RainsongLook;
		s.accent.own = true;
		s.accent.trail = {1.0f, 2.3f, 3.0f}; s.accent.broad = 0.85f; s.accent.linger = 0.32f; s.accent.shed = Shed::Drops;
		s.accent.impact[0] = {"hit_water", 0.75f, 1.25f}; s.accent.impact[1] = {"hit_paper", 0.45f, 1.05f};
		s.accent.ready = {"splash", 0.30f, 1.90f}; s.accent.off = {"wave", 0.55f, 1.75f};
		s.accent.glow = {1.4f, 3.0f, 4.2f};
		s.accent.habit = {5.f, 1.2f, {0.f, 4.f, 2.f}, {0.f, 22.f, 0.f}, 3};
		s.accent.windup = {0.f, -20.f, 6.f};
		s.trial.text = "Wet three foes with one sweep"; s.trial.goal = 3; s.trial.finisher = "Ink in the Gutter";
		s.trial.mods[0] = {"Long Ribs", "The spray carries 40% further", ModEffect::Sign, 1.40f};
		s.trial.mods[1] = {"Shake Dry", "The swing after the spray is 30% quicker", ModEffect::SignHaste, 1.30f};
	}
	{
		ArmSheet& s = b.Of(Weapon::RiceKnife);
		s.sign.tick = RiceTick; s.sign.swing = RiceSwing; s.sign.cut = RiceCut; s.sign.kill = RiceKill; s.sign.asks = "grass";
		s.look = RiceLook;
		s.accent.own = true;
		s.accent.trail = {1.7f, 2.6f, 0.9f}; s.accent.broad = 0.50f; s.accent.linger = 0.20f; s.accent.shed = Shed::Leaves;
		s.accent.impact[0] = {"hit_steel", 0.70f, 1.18f}; s.accent.impact[1] = {"hit_reed", 0.55f, 1.20f};
		s.accent.ready = {"dry", 0.35f, 1.30f}; s.accent.off = {"swing_light", 0.80f, 0.70f};
		s.accent.habit = {6.f, 1.3f, {3.f, 0.f, -4.f}, {-20.f, 0.f, 30.f}, 2};
		s.accent.windup = {12.f, -14.f, 0.f};
		s.trial.text = "Take three foes by surprise out of a swathe"; s.trial.goal = 3; s.trial.finisher = "Second Harvest";
		s.trial.mods[0] = {"Wet Stone", "A swathe stands for 25 seconds", ModEffect::Sign, 25.f};
		s.trial.mods[1] = {"Bent Back", "The cut after a swathe is 30% quicker", ModEffect::SignHaste, 1.30f};
	}
	{
		ArmSheet& s = b.Of(Weapon::TwinBanks);
		s.sign.tick = BanksTick; s.sign.swing = BanksSwing; s.sign.hit = BanksHit;
		s.look = BanksLook;
		s.accent.own = true;
		s.accent.trail = {2.2f, 1.7f, 0.9f}; s.accent.broad = 0.40f; s.accent.linger = 0.10f; s.accent.shed = Shed::None;
		s.accent.impact[0] = {"hit_wood", 0.95f, 1.12f}; s.accent.impact[1] = {"knock", 0.40f, 0.70f};
		s.accent.ready = {"knock", 0.55f, 1.35f}; s.accent.off = {"deepknock", 0.80f, 1.10f};
		s.accent.glow = {3.4f, 2.5f, 1.0f};
		s.accent.habit = {5.5f, 1.0f, {6.f, 0.f, 3.f}, {0.f, 30.f, 0.f}, 2};
		s.accent.windup = {6.f, 0.f, 8.f};
		s.trial.text = "Interrupt four second attackers in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "Both Shores";
		s.trial.mods[0] = {"Low Banks", "Whoever is interrupted cannot strike for 3 seconds", ModEffect::Sign, 3.f};
		s.trial.mods[1] = {"Ferryman's Share", "Every second interruption gives an echo charge", ModEffect::SignCharge, 2.f};
	}
}
} // namespace ab
