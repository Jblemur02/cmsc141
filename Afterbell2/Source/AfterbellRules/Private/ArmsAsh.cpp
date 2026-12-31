// The Ash Steps: a hammer that keeps its heat, a whip for open fires, a cleaver for raised stone, tongs, a pair of flints, a mace that
// rings, a needle in the smoke, and a line nobody should cross.
#include "ArmsFirst.h"

namespace ab
{
namespace
{
// ---- Clinker: hits against armor build heat for a short venting blast ----

constexpr int kHot = 6;
/** Plate, shields, the big ones and every guardian. Cloth takes the heat along with it. */
bool Plated(const Fighter& f) { return SignCall::Armoured(f) || f.IsBoss(); }
void ClinkTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.clock[0] <= 0.f && m.count > 0) { m.count = 0; c.Fade(); }        // it goes cold in his hands
}
/** Lights put one in, heavies two. When it is full, the next heavy lets everything out at once. */
void ClinkHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (c.heavy && m.count >= kHot)
	{
		m.count = 0; m.clock[0] = 0.f;
		const Vec3 at = c.at;
		Fighter* const f = c.foe;
		c.GoOff(at, f); TrialRow(c, f);
		c.Patch(f->pos, 150.f, 1.2f).shines = true;
		if (!c.killed) { c.Burn(*f, 2.f); }
		c.Blast(f->pos, Pick(c, 1, 260.f), 24.f, 20.f, 480.f);
		return;
	}
	if (!Plated(*c.foe) || c.plunge) { return; }
	m.count = std::min(kHot, m.count + (c.heavy ? 2 : 1)); m.clock[0] = 7.f;
	if (m.count >= kHot) { c.Arm(7.f); } else { c.Play("clack", c.at, 0.70f + 0.16f * static_cast<float>(m.count)); }
}
void ClinkLook(Forge& f)
{
	const float r = f.Reach();
	f.Pole(-40.f, r - 14.f, 2.2f, 2);
	// A head with a grate in it, and what glows behind the grate.
	f.Flat(f.metal, {{r - 26.f, -14.f}, {r - 2.f, -17.f}, {r - 2.f, 17.f}, {r - 26.f, 14.f}}, 7.f);
	for (int i = 0; i < 4; ++i) { const float y = -9.f + 6.f * static_cast<float>(i); f.Flat(Mat::Lava, {{r - 21.f, y - 1.3f}, {r - 7.f, y - 1.3f}, {r - 7.f, y + 1.3f}, {r - 21.f, y + 1.3f}}, 7.6f); }
	// The chimney.
	f.b.Tube(f.metal, {r - 2.f, 0.f, 0.f}, {r + 9.f, 0.f, 0.f}, 4.6f, 3.4f, 12, false, false);
	f.Hoop(f.trim, r + 9.f, 0.f, 3.6f, 0.8f, true);
	f.Flat(f.trim, {{r - 16.f, 16.f}, {r - 6.f, 17.f}, {r - 8.f, 25.f}, {r - 13.f, 25.f}}, 4.f);
}

// ---- Furnace Tongue: crack the tip through flame to lengthen its next sweep ----

/** Somebody who burns is a fire like any other, and so is Ren. */
void TongueArm(MeleeCall& c) { if (!c.Armed()) { c.Arm(3.5f); } }
void TongueHit(MeleeCall& c)
{
	if (In(c, "furnace_long")) { if (!c.killed) { c.Burn(*c.foe, 2.f); } return; }
	if (c.foe->burn > 0.f || c.Ren().burn > 0.f) { TongueArm(c); }
	// The heavy crack is fast enough to strike a light of its own.
	else if (c.heavy && !c.killed) { c.Burn(*c.foe, 3.f); }
}
void TongueCut(MeleeCall& c)
{
	WorldThing t;
	if (!In(c, "furnace_long") && c.Ask("flame", c.Ren().pos + c.dir * 280.f, 160.f, t) && t.on && c.Use(t, c.dir)) { TongueArm(c); }
}
void TongueSwing(MeleeCall& c)
{
	if (!c.Armed() || c.heavy || c.plunge || c.mounted) { return; }
	Move& m = *c.move;
	const Strike was = m.strikes.back();
	const float reach = std::max(c.def.light[0].strikes[0].reach, c.def.light[1].strikes[0].reach) * Pick(c, 1, 1.5f);
	m.id = "furnace_long"; m.clip = Clip::HeavySweep; m.total = std::max(m.total, 0.74f); m.chainAt = std::max(m.chainAt, 0.50f); m.cancelAt = std::max(m.cancelAt, 0.46f);
	m.strikes = {ArcOf(0.17f, 0.32f, 105.f, -105.f, reach, was.damage, was.guard, SF_Fire, 90.f)};
	c.GoOff(c.Ren().pos + YawDir(c.Ren().yaw) * 200.f + Vec3(0.f, 0.f, 100.f), c.foe);
	if (c.duel.InFight()) { TrialRow(c, c.foe); }
}
void TongueLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-13.f, 10.f, 1.9f);
	f.Guard(GuardKind::Cup, 9.f, 5.5f);
	// Flat links on a wire, and they grow hotter to the end.
	const int n = 11;
	for (int i = 0; i < n; ++i)
	{
		const float u = static_cast<float>(i) / static_cast<float>(n - 1), x = Lerp(15.f, r - 22.f, u), y = -10.f * std::sin(u * kPi * 1.6f), w = 4.6f - 2.0f * u;
		f.Flat(i < 6 ? f.metal : i < 9 ? Mat::RobeRed : Mat::Lava, {{x - 5.5f, y - w * 0.4f}, {x, y - w}, {x + 6.5f, y - w * 0.3f}, {x + 6.5f, y + w * 0.3f}, {x, y + w}, {x - 5.5f, y + w * 0.4f}}, 0.8f);
	}
	Vec3 last{10.f, 0.f, 0.f};
	for (int i = 1; i <= 24; ++i) { const float u = static_cast<float>(i) / 24.f; const Vec3 p{Lerp(10.f, r - 16.f, u), -10.f * std::sin((Lerp(10.f, r - 16.f, u) - 15.f) / (r - 37.f) * kPi * 1.6f), 0.f}; f.b.Tube(f.metal, last, p, 0.8f, 0.8f, 6, false, false); last = p; }
	// The tongue, split at the tip.
	f.Flat(Mat::Lava, {{r - 18.f, 7.f}, {r - 10.f, 5.f}, {r, 13.f}, {r - 6.f, 9.f}, {r + 3.f, 4.f}, {r - 8.f, 1.f}, {r - 18.f, 2.f}}, 0.8f);
	f.Knob(f.trim, {-14.f, 0.f, 0.f}, 3.f);
}

// ---- Slag Splitter: a perfect heavy cuts an enemy's newly raised stone cover ----

/** The hilt flashes after 0.70 seconds and for 0.20. */
void SplitTick(MeleeCall& c) { const Hero& h = c.Ren(); Gleam(c, h.act == Act::Charge && !c.in.airborne && h.t > 0.55f && h.t < 0.88f); }
void SplitSwing(MeleeCall& c) { c.Mem().step = c.heavy && c.perfect && !c.plunge ? 1 : 0; if (c.Mem().step == 1) { c.power *= 1.15f; } }
void SplitStrike(MeleeCall& c) { if (c.Mem().step == 1) { c.bare = true; } }
/** Let go on the flash it does not stop at stone, and what it cuts flies on. */
void SplitHit(MeleeCall& c)
{
	if (c.Mem().step != 1 || c.hits != 1) { return; }
	if (!c.killed)
	{
		c.Bare(*c.foe, Pick(c, 1, 1.5f));
		if (SignCall::Movable(*c.foe)) { c.Trip(*c.foe, 0.6f); }
	}
	const Vec3 way = c.dir;
	c.GoOff(c.at, c.foe); TrialRow(c, c.foe);
	// It is the ones behind him who get the splinters.
	Splinters(c, c.foe->pos + way * (c.foe->radius + 40.f) + Vec3(0.f, 0.f, 100.f), way, 5, 70.f, 8.f, 420.f);
}
void SplitWall(MeleeCall& c)
{
	if (c.Mem().step != 1 || c.hits > 0) { return; }
	const Vec3 off = c.dir - c.normal * (2.f * Dot(c.dir, c.normal));
	c.GoOff(c.at);
	Splinters(c, c.at + c.normal * 24.f, Norm(Flat(off + c.normal), c.normal), 6, 100.f, 9.f, 520.f);
}
void SplitCut(MeleeCall& c)
{
	WorldThing t;
	if (c.Mem().step == 1 && c.Ask("cover", c.Ren().pos + c.dir * 170.f, 190.f, t) && c.Use(t, c.dir)) { c.GoOff(t.pos); }
}
void SplitLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-18.f, 9.f, 1.8f);
	// A slab of iron with a corner knocked off, and slag that never came away from the back of it.
	f.Guard(GuardKind::Square, 9.f, 7.f);
	f.Flat(f.metal, {{8.f, -6.f}, {r - 5.f, -9.f}, {r, -2.f}, {r - 1.f, 12.f}, {r - 14.f, 15.f}, {r - 18.f, 11.f}, {r - 24.f, 15.5f}, {20.f, 13.f}, {14.f, 7.f}, {8.f, 5.f}}, 1.3f);
	f.Flat(Mat::Steel, {{20.f, 13.f}, {r - 24.f, 15.5f}, {r - 25.f, 12.5f}, {22.f, 10.f}}, 1.0f);
	f.Flat(Mat::Steel, {{r - 1.f, 12.f}, {r - 14.f, 15.f}, {r - 14.f, 12.f}, {r - 1.f, 9.f}}, 1.0f);
	for (int i = 0; i < 6; ++i) { f.Knob(i % 3 == 1 ? Mat::Lava : Mat::Basalt, {22.f + 10.f * static_cast<float>(i), -8.6f - (i % 2 ? 1.6f : 0.f), 0.f}, i % 2 ? 4.4f : 3.4f); }
	f.Hoop(f.trim, -20.f, 0.f, 3.6f, 1.f);
}

// ---- Tongs of Mercy: catch a burning projectile and snuff it to clear Ren's burn ----

/** Fire, and in the ash also what a chanter throws: it sets whatever it touches alight. */
bool Burning(const MeleeCall& c, const Shot& s) { return !s.hero && ((s.flags & SF_Fire) || (c.duel.scorching && (s.flags & SF_Chant))); }
bool Ready(const Hero& h) { return h.act == Act::Free || h.act == Act::Guard || h.act == Act::Attack || h.act == Act::Charge; }
void TongsTick(MeleeCall& c)
{
	bool comes = c.Ren().burn > 0.f && c.Nearest(c.Ren().pos, 260.f, [](const Fighter& f) { return f.burn > 0.f; });
	for (const Shot& s : c.duel.shots) { comes = comes || (Burning(c, s) && Dist(s.pos, c.Ren().pos) < 1100.f && Dot(s.vel, c.Ren().pos - s.pos) > 0.f); }
	Gleam(c, comes && Ready(c.Ren()));
}
void Snuff(MeleeCall& c, const Vec3& at, const Fighter* f)
{
	c.Ren().burn = 0.f;
	c.Heal(Pick(c, 1, 3.f));
	c.GoOff(at, f); TrialEver(c, f);
}
bool TongsIncoming(MeleeCall& c)
{
	if (!Burning(c, *c.shot) || !Ready(c.Ren()) || OffAim(c, c.at) > 100.f || Dist(c.at, c.Ren().pos + Vec3(0.f, 0.f, 100.f)) > 170.f) { return false; }
	c.Play("dry", c.at, 1.4f);
	Snuff(c, c.at, c.foe);
	return true;
}
/** A heavy pinch puts out whoever burns, before the fire can burst, and takes everything it still had for him. */
void TongsStrike(MeleeCall& c)
{
	if (!c.heavy || c.foe->burn <= 0.f) { return; }
	c.Mem().value = c.foe->burn; c.Mem().foe = c.foe->id;
	c.foe->burn = 0.f;
}
void TongsHit(MeleeCall& c)
{
	if (!c.heavy || c.killed || c.Mem().value <= 0.f || c.Mem().foe != c.foe->id) { return; }
	const float left = c.Mem().value;
	c.Mem().value = 0.f;
	Snuff(c, c.at, c.foe);
	c.Hurt(*c.foe, std::min(24.f, left * (c.foe->IsBoss() ? 3.2f : 4.8f) * 1.2f), 8.f, false);
}
void TongsLook(Forge& f)
{
	const float r = f.Reach();
	f.Hoop(f.wrap, 0.f, 0.f, 6.f, 1.7f);
	f.Flat(f.wrap, {{-3.f, -5.f}, {-15.f, -6.f}, {-15.f, 6.f}, {-3.f, 5.f}}, 1.5f);
	// Two jaws that almost meet, flat at the ends like a smith's.
	for (const float d : {-1.f, 1.f})
	{
		Vec3 last{4.f, d * 4.f, 0.f};
		for (int i = 1; i <= 8; ++i) { const float u = static_cast<float>(i) / 8.f; const Vec3 p{4.f + (r - 12.f) * u, d * (4.f + 11.f * std::sin(u * kPi)), 0.f}; f.b.Tube(f.metal, last, p, 1.9f, 1.8f, 8, false, i == 8); last = p; }
		f.Flat(f.metal, {{r - 10.f, d * 1.2f}, {r + 2.f, d * 1.2f}, {r + 2.f, d * 5.8f}, {r - 10.f, d * 5.f}}, 2.4f);
	}
	f.Knob(f.trim, {5.f, 0.f, 0.f}, 3.4f);
}

// ---- Flint Chorus: crossing the blades throws sparks that disrupt nearby illusions ----

bool Untrue(const Fighter& f) { return SignCall::Double(f) || SignCall::Ghostly(f); }
void FlintTick(MeleeCall& c) { const Hero& h = c.Ren(); Gleam(c, h.act == Act::Charge && !c.in.airborne && c.Nearest(h.pos, 700.f, Untrue)); }
/** The heavy stroke crosses them. A likeness does not survive the light, and nothing hidden stays so. */
void FlintCut(MeleeCall& c)
{
	if (!c.heavy || c.plunge) { return; }
	const Vec3 at = c.Ren().pos + c.dir * 80.f + Vec3(0.f, 0.f, 120.f);
	Splinters(c, at, c.dir, 5, 80.f, 1.5f, 260.f);
	const float wide = Pick(c, 1, 700.f);
	int torn = 0;
	const Fighter* first = nullptr;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || !Untrue(f) || Dist(f.pos, c.Ren().pos) > wide) { continue; }
		if (SignCall::Double(f)) { c.Grace(0.05f); c.Hurt(f, 5.f, 0.f, false); ++torn; continue; }
		if (f.hidden && f.reveal <= 0.5f) { ++torn; }
		else if (f.act == Act::Attack && SignCall::Winding(f)) { ++torn; }
		else { continue; }
		first = first ? first : &f;
		c.Reveal(f, 7.f); c.Stagger(f, 0.8f, 8.f);
	}
	if (torn == 0) { return; }
	c.GoOff(at, first); TrialEver(c, nullptr, torn);
}
void FlintLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-10.f, 6.f, 1.4f);
	f.Guard(GuardKind::Ring, 9.f, 6.f);
	// Steel along the edge and knapped flint along the back.
	f.metal = Mat::Steel;
	Edge e; e.from = 9.f; e.length = r - 9.f; e.bend = 24.f; e.wide = 1.9f; e.end = 2.4f; e.tip = Tip::Clip;
	f.Blade(e);
	for (int i = 0; i < 7; ++i)
	{
		const float u = 0.16f + 0.11f * static_cast<float>(i), x = 9.f + (r - 9.f) * u, y = -24.f * u * u - 1.6f;
		f.Flat(i % 2 ? Mat::Basalt : Mat::Ivory, {{x - 4.2f, y}, {x + 4.2f, y - 1.5f}, {x + 2.4f, y - 6.4f}, {x - 1.6f, y - 5.2f}}, 0.9f);
	}
	f.Tassel(-10.f, 12.f, Mat::RobeRed);
}

// ---- Foundry Bell: ring a metal shield to send a warning pulse through smoke ----

void FoundryTick(MeleeCall& c)
{
	const Hero& h = c.Ren();
	const Fighter* f = h.act == Act::Charge && c.Mem().clock[0] <= 0.f && !c.in.airborne ? c.Nearest(h.pos, 260.f, SignCall::Armoured) : nullptr;
	Gleam(c, f && OffAim(c, f->pos) < 60.f);
}
/** Metal on metal. Everybody near is seen for a while, through smoke and through walls, and those who stand close hear nothing else. */
void FoundryHit(MeleeCall& c)
{
	if (!c.heavy || c.plunge || c.hits != 1 || !Plated(*c.foe) || c.Mem().clock[0] > 0.f) { return; }
	c.Mem().clock[0] = 3.5f;
	const Vec3 at = c.foe->pos;
	for (Fighter& f : c.duel.foes)
	{
		const float far_ = Dist(f.pos, at);
		if (!f.Alive() || f.act == Act::Dormant || far_ > 2600.f) { continue; }
		c.Reveal(f, Pick(c, 1, 10.f));
		if (far_ > 520.f || SignCall::Double(f)) { continue; }
		c.Slow(f, 2.5f);
		if (f.id != c.foe->id && SignCall::Movable(f)) { c.Daze(f, 1.4f); }
	}
	c.Tell(Ev::Wave, at, {}, 2);
	if (!c.killed) { c.Stagger(*c.foe, 0.7f, 14.f); }
	c.GoOff(c.at, c.foe); TrialRow(c, c.foe);
}
void FoundryLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-12.f, 12.f, 1.8f);
	f.Pole(12.f, r - 24.f, 2.f, 1);
	// The bell is the head. It hangs mouth outward and has a crack that was cast shut.
	f.trim = Mat::Bronze;
	f.Head(HeadKind::Bell, r - 26.f, 21.f);
	f.Hoop(f.metal, r - 26.f, 0.f, 4.6f, 1.2f, true);
	f.Flat(Mat::Gold, {{r - 15.f, 8.f}, {r - 11.f, 9.f}, {r - 9.f, 12.f}, {r - 5.f, 13.f}, {r - 5.f, 10.f}, {r - 10.f, 7.f}}, 11.f);
	f.Hoop(f.trim, -16.f, 0.f, 4.2f, 1.1f);
	f.Knob(f.trim, {-22.f, 0.f, 0.f}, 2.4f);
}

// ---- Smoke Needle: a lunge from smoke leaves a false silhouette at its origin ----

constexpr int kSmoke = 1, kFalse = 2;
/** His own, a screen he stands behind, or anything else that hides him. */
bool InSmoke(const SignCall& c)
{
	if (c.in.covered) { return true; }
	for (const GroundMark& m : c.duel.marks) { if ((m.hides || (m.arm == c.weapon && m.kind == kSmoke)) && m.Holds(c.Ren().pos, 40.f)) { return true; } }
	return false;
}
void Puff(MeleeCall& c, const Vec3& from, const Vec3& to)
{
	if (c.Mem().clock[0] > 0.f) { return; }
	c.Mem().clock[0] = 1.2f;
	GroundMark& m = c.Line(from, to, 110.f, Pick(c, 1, 2.4f));
	m.kind = kSmoke; m.hides = true;
	c.Play("cloud", from, 1.2f);
}
/** A step back draws a curtain of smoke after him, all the way. */
bool NeedleDodge(MeleeCall& c) { if (c.back && !c.in.airborne) { Puff(c, c.Ren().pos, c.Ren().pos + c.dir * 400.f); } return false; }
void NeedleEvade(MeleeCall& c) { Puff(c, c.Ren().pos, c.Ren().pos + Norm(Flat(c.Ren().push + c.Ren().vel), YawDir(c.Ren().yaw) * -1.f) * 160.f); }
void NeedleTick(MeleeCall& c) { Gleam(c, !c.in.airborne && !c.in.mounted && InSmoke(c)); }
/** The lunge comes out of it, and everybody goes on watching the man who is still standing there. */
void NeedleSwing(MeleeCall& c)
{
	if (!c.heavy || c.plunge || c.mounted || !InSmoke(c)) { return; }
	Move& m = *c.move;
	m.lunge += 260.f; c.power *= 1.25f;
	const Vec3 here = c.Ren().pos;
	c.Tell(Ev::EchoSpawn, here, YawDir(c.Ren().yaw), -1, 1, 1.8f);
	GroundMark& shape = c.Patch(here, 46.f, 2.2f);
	shape.kind = kFalse; shape.shines = true;
	Fighter* sees = nullptr;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || !f.aware || Dist(f.pos, here) > 1500.f) { continue; }
		const bool fooled = c.Daze(f, f.id == c.duel.PickTarget(here, c.Ren().yaw, 700.f) ? 1.2f : 2.2f);
		if (fooled) { f.lead = here; }
		if (!sees && Took(f, fooled)) { sees = &f; }
	}
	if (sees) { c.GoOff(here + Vec3(0.f, 0.f, 100.f), sees); TrialRow(c, sees); }
}
void NeedleLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-10.f, 6.f, 1.2f);
	f.Guard(GuardKind::Swept, 7.f, 9.f);
	// The blade is thin, black, and has rings along it like breath on a cold day.
	f.metal = Mat::Ink;
	Edge e; e.from = 4.f; e.length = r - 4.f; e.wide = 1.3f; e.end = 0.7f; e.both = true; e.thick = 0.6f;
	f.Blade(e);
	for (int i = 0; i < 4; ++i) { const float x = 26.f + 17.f * static_cast<float>(i), q = 5.6f - 1.1f * static_cast<float>(i); f.Hoop(Mat::ClothGrey, x, i % 2 ? -1.6f : 1.6f, q, 0.7f); }
	f.Streamer(-9.f, -1.f, 24.f, 3.2f, Mat::ClothGrey);
}

// ---- Redline: draw a glowing line that erupts when a charging foe crosses it ----

void Erupt(MeleeCall& c, Fighter& f)
{
	const Vec3 at = f.pos;
	c.GoOff(at + Vec3(0.f, 0.f, 40.f), &f); TrialRow(c, &f);
	c.Play("fire", at, 0.8f);
	c.Burn(f, 2.f);
	c.Stagger(f, 1.f, 16.f);
	c.Blast(at, 200.f, Pick(c, 1, 26.f), 22.f, 420.f);
}
/** The heavy stroke drags the point across the stones in front of him. Two lines can be hot at once. */
void LineCut(MeleeCall& c)
{
	if (!c.heavy || c.plunge || c.mounted || c.in.airborne) { return; }
	int mine = 0;
	for (const GroundMark& m : c.duel.marks) { mine += m.arm == c.weapon ? 1 : 0; }
	for (GroundMark& m : c.duel.marks) { if (mine >= 2 && m.arm == c.weapon) { m.life = 0.f; break; } }       // the oldest goes out
	const Vec3 mid = c.Ren().pos + c.dir * 250.f, side = YawRight(c.Ren().yaw);
	GroundMark& m = c.Line(mid - side * 210.f, mid + side * 210.f, 26.f, 9.f);
	m.shines = true;
	c.Mem().step = 1;
	c.Arm(9.f);
}
/** Whoever walks over it warms his feet. Whoever runs does not come far. */
void LineCross(MeleeCall& c)
{
	if (!Rushing(c, *c.foe)) { return; }
	c.mark->life = 0.f;
	Erupt(c, *c.foe);
}
/** Somebody who has walked over it once can still come running. */
void LineTick(MeleeCall& c)
{
	for (GroundMark& m : c.duel.marks)
	{
		if (m.arm != c.weapon || m.life <= 0.f) { continue; }
		for (const int id : m.met)
		{
			Fighter* f = c.duel.Find(id);
			if (!f || !f->Alive() || !Rushing(c, *f) || !m.Holds(f->pos, f->radius * 0.5f)) { continue; }
			m.life = 0.f;
			Erupt(c, *f);
			return;                          // the marks may be others now
		}
	}
	// It stops glowing when the last line has gone out.
	bool any = false;
	for (const GroundMark& m : c.duel.marks) { any = any || (m.arm == c.weapon && m.life > 0.f); }
	if (!any && c.Mem().step == 1) { c.Mem().step = 0; c.Fade(); }
}
void LineLook(Forge& f)
{
	const float r = f.Reach();
	f.Pole(-88.f, r - 36.f, 2.3f, 3);
	// An axe, a beak and a spike, and a red groove through all three.
	f.metal = Mat::ArmorDark;
	f.Flat(f.metal, {{r - 40.f, 2.f}, {r - 26.f, 2.f}, {r - 16.f, 21.f}, {r - 25.f, 28.f}, {r - 41.f, 28.f}, {r - 50.f, 21.f}}, 1.5f);
	f.Flat(f.metal, {{r - 39.f, -2.f}, {r - 28.f, -2.f}, {r - 36.f, -23.f}}, 1.8f);
	f.Spike(f.metal, {r - 36.f, 0.f, 0.f}, {r, 0.f, 0.f}, 2.6f);
	f.Flat(Mat::Lava, {{r - 36.f, 7.f}, {r - 30.f, 7.f}, {r - 26.f, 22.f}, {r - 40.f, 22.f}}, 1.8f);
	f.Flat(Mat::Lava, {{r - 78.f, -2.9f}, {r - 44.f, -2.9f}, {r - 44.f, 2.9f}, {r - 78.f, 2.9f}}, 1.2f);
	f.Spike(f.metal, {-88.f, 0.f, 0.f}, {-104.f, 0.f, 0.f}, 2.4f);
}
} // namespace

void ArmsAsh(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::Clinker);
		s.sign.tick = ClinkTick; s.sign.hit = ClinkHit;
		s.look = ClinkLook;
		Light(s, {4.6f, 1.7f, 0.5f}, 0.34f, 0.17f, Shed::Embers, {6.0f, 2.0f, 0.4f});
		Sounds(s, {"hit_iron", 0.95f, 0.80f}, {"clack", 0.50f, 0.95f}, {}, {"latch", 0.65f, 0.75f}, {"fire", 0.95f, 0.85f});
		Manner(s, {7.f, 1.2f, {4.f, -4.f, 6.f}, {30.f, 0.f, 0.f}, 1}, {9.f, 8.f, 0.f});           // blows on the grate
		Trials(s, "Vent the heat four times in one fight without being hurt", 4, "Tap the Furnace", {"Wide chimney", "The blast reaches 30% further", ModEffect::Sign, 340.f}, {"Slow cooling", "Every third blast gives an echo charge", ModEffect::SignCharge, 3.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::FurnaceTongue);
		s.sign.hit = TongueHit; s.sign.cut = TongueCut; s.sign.swing = TongueSwing; s.sign.asks = "flame";
		s.look = TongueLook;
		Light(s, {5.2f, 1.5f, 0.3f}, 0.38f, 0.22f, Shed::Embers, {6.6f, 1.7f, 0.3f});
		Sounds(s, {"hit_wire", 0.70f, 1.10f}, {"fire", 0.25f, 1.60f}, {}, {"fire", 0.40f, 1.50f}, {"swing_heavy", 0.90f, 0.80f});
		Manner(s, {6.f, 1.4f, {0.f, 6.f, 0.f}, {-20.f, 20.f, 0.f}, 2}, {0.f, -23.f, -5.f});       // flicks it over the ground
		Trials(s, "Swing the long sweep six times in one fight without being hurt", 6, "Bellows", {"Long tongue", "The long sweep reaches 75% further instead of 50%", ModEffect::Sign, 1.75f}, {"Draught", "The cut after a long sweep is 25% faster", ModEffect::SignHaste, 1.25f});
	}
	{
		ArmSheet& s = b.Of(Weapon::SlagSplitter);
		s.sign.tick = SplitTick; s.sign.swing = SplitSwing; s.sign.strike = SplitStrike; s.sign.hit = SplitHit; s.sign.wall = SplitWall; s.sign.cut = SplitCut; s.sign.asks = "cover";
		s.look = SplitLook;
		Light(s, {3.4f, 1.9f, 1.0f}, 0.70f, 0.18f, Shed::Sparks, {5.6f, 2.8f, 0.9f});
		Sounds(s, {"hit_iron", 1.f, 0.92f}, {"hit_stone", 0.60f, 1.10f}, {}, {"clack", 0.55f, 1.15f}, {"rockfall", 0.90f, 1.20f});
		Manner(s, {8.f, 1.3f, {0.f, 0.f, -6.f}, {-18.f, 0.f, 25.f}, 1}, {11.f, -12.f, 0.f});      // looks along the edge
		Trials(s, "Land five perfect heavies in one fight without being hurt", 5, "Two Halves", {"Clean break", "A split guard stays open for 2.5 seconds", ModEffect::Sign, 2.5f}, {"Ringing arms", "A split gives back 14 guard", ModEffect::SignGuard, 14.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::TongsOfMercy);
		s.sign.tick = TongsTick; s.sign.incoming = TongsIncoming; s.sign.strike = TongsStrike; s.sign.hit = TongsHit;
		s.look = TongsLook;
		Light(s, {3.0f, 1.2f, 0.7f}, 0.85f, 0.10f, Shed::Smoke, {5.4f, 1.8f, 0.6f});
		Sounds(s, {"hit_iron", 0.65f, 1.45f}, {"clatter", 0.40f, 1.60f}, {}, {"grab", 0.45f, 0.75f}, {"dry", 0.80f, 0.85f});
		Manner(s, {6.f, 1.f, {6.f, -5.f, 0.f}, {0.f, -14.f, 60.f}, 2}, {-3.f, -21.f, 0.f});       // opens and closes them
		Trials(s, "Snuff ten fires with the tongs", 10, "Quenched", {"Soft leather", "A snuffed fire heals nine health instead of three", ModEffect::Sign, 9.f}, {"Cool hands", "A snuffed fire gives back 20 guard", ModEffect::SignGuard, 20.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::FlintChorus);
		s.sign.tick = FlintTick; s.sign.cut = FlintCut;
		s.look = FlintLook;
		Light(s, {4.4f, 3.2f, 1.6f}, 0.48f, 0.12f, Shed::Sparks, {6.0f, 4.0f, 1.6f});
		Sounds(s, {"hit_steel", 0.80f, 1.34f}, {"hit_flint", 0.55f, 1.10f}, {}, {"hit_flint", 0.45f, 1.60f}, {"finish_flint", 0.85f, 1.05f});
		Manner(s, {5.f, 0.9f, {7.f, -7.f, 5.f}, {0.f, -40.f, 0.f}, 2}, {0.f, -11.f, -9.f});       // strikes them together
		Trials(s, "Burn away twelve likenesses and hidden foes with the sparks", 12, "Final Chorus", {"Dry tinder", "The sparks reach 50% further", ModEffect::Sign, 1050.f}, {"Refrain", "Every third time the sparks tell, he gains an echo charge", ModEffect::SignCharge, 3.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::FoundryBell);
		s.sign.tick = FoundryTick; s.sign.hit = FoundryHit;
		s.look = FoundryLook;
		Light(s, {3.6f, 2.4f, 0.9f}, 0.32f, 0.20f, Shed::Smoke, {5.0f, 3.2f, 1.0f});
		Sounds(s, {"hit_bronze", 0.95f, 0.70f}, {"bell", 0.35f, 0.90f}, {}, {"bell", 0.30f, 1.25f}, {"bell", 1.f, 0.55f});
		Manner(s, {8.5f, 2.f, {0.f, 0.f, 8.f}, {0.f, 22.f, 0.f}, 2}, {5.f, -17.f, 0.f});          // lets it ring once, twice
		Trials(s, "Ring five shields or breastplates in one fight without being hurt", 5, "Shift Change", {"Long echo", "Those it finds stay in sight for 25 seconds", ModEffect::Sign, 25.f}, {"Deaf already", "A ring gives back 14 guard", ModEffect::SignGuard, 14.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::SmokeNeedle);
		s.sign.dodge = NeedleDodge; s.sign.evade = NeedleEvade; s.sign.tick = NeedleTick; s.sign.swing = NeedleSwing;
		s.look = NeedleLook;
		Light(s, {1.5f, 1.5f, 1.7f}, 0.22f, 0.26f, Shed::Smoke, {2.6f, 2.6f, 3.2f});
		Sounds(s, {"hit_glass", 0.60f, 0.90f}, {"hit_paper", 0.35f, 1.30f}, {}, {"cloud", 0.45f, 1.55f}, {"cloud", 0.85f, 0.75f});
		Manner(s, {7.f, 1.5f, {-4.f, 6.f, 3.f}, {15.f, -20.f, 0.f}, 1}, {-9.f, -6.f, 0.f});       // wipes the soot off
		Trials(s, "Leave a false silhouette behind five times in one fight, unhurt", 5, "Not Here", {"Wet straw", "The smoke stays for four seconds", ModEffect::Sign, 4.f}, {"Second thought", "The cut after the lunge is 25% faster", ModEffect::SignHaste, 1.25f});
	}
	{
		ArmSheet& s = b.Of(Weapon::Redline);
		s.sign.cut = LineCut; s.sign.cross = LineCross; s.sign.tick = LineTick;
		s.look = LineLook;
		Light(s, {5.6f, 0.9f, 0.5f}, 0.28f, 0.21f, Shed::Embers, {7.0f, 0.9f, 0.5f});
		Sounds(s, {"hit_iron", 0.90f, 1.08f}, {"ground", 0.35f, 1.25f}, {}, {"arc", 0.45f, 0.75f}, {"thunder", 0.70f, 1.30f});
		Manner(s, {9.f, 1.7f, {0.f, 0.f, -7.f}, {-30.f, 26.f, 0.f}, 1}, {7.f, -24.f, 0.f});       // draws a short one in the dust
		Trials(s, "Let four charges end on the line in one fight without being hurt", 4, "Past the Line", {"Double red", "The line erupts with 50% more force", ModEffect::Sign, 39.f}, {"Held ground", "Every third eruption gives an echo charge", ModEffect::SignCharge, 3.f});
	}
}
} // namespace ab
