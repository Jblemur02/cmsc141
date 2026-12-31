// White Crown: an ice axe to climb by, a buckler with a hearth in it, a halberd for snow, a staff that remembers, a hare, a cold blade
// and a pair of patient hands.
#include "ArmsFirst.h"

namespace ab
{
namespace
{
// ---- Crustbreaker: a climbing strike creates a temporary foothold on marked ice ----

/** The pick sticks: in ice, in a wall, or in somebody big enough to stand on. */
void CrustStick(MeleeCall& c, const Vec3& at, const Vec3& way, int who)
{
	c.Mem().at = at; c.Mem().dir = way; c.Mem().foe = who;
	c.Arm(Pick(c, 1, 1.1f));
}
void CrustHit(MeleeCall& c)
{
	if (!c.heavy || c.killed || c.hits != 1 || In(c, "crust_fall") || !(c.foe->elite || c.foe->IsBoss())) { return; }
	CrustStick(c, c.at, c.dir, c.foe->id);
}
void CrustWall(MeleeCall& c)
{
	if (c.mounted) { return; }
	WorldThing t;
	if (c.Ask("ice", c.at, 160.f, t) && c.Use(t, c.normal)) { c.GoOff(c.at); }
	CrustStick(c, c.at, -c.normal, -1);
}
/** Dodge takes him up along the haft, over whatever comes. An attack from up there falls with his whole weight. */
bool CrustPress(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	Hero& h = c.Ren();
	if (c.in.mounted) { return false; }
	if (c.button == Button::Dodge && c.Armed() && !c.in.airborne)
	{
		if (h.act == Act::Attack && h.mv && h.t < h.mv->LastHit()) { return false; }
		if (Dist2D(m.at, h.pos) > 420.f || !c.Step(h.pos - m.dir * 130.f, 0.46f, 130.f)) { return false; }
		c.Stop();
		c.Grace(0.50f);
		m.clock[0] = 1.1f;
		const Fighter* f = c.duel.Find(m.foe);
		c.GoOff(m.at, f); TrialRow(c, f);
		return true;
	}
	if ((c.button != Button::Light && c.button != Button::Heavy) || m.clock[0] <= 0.f) { return false; }
	m.clock[0] = 0.f;
	Move fall = c.def.heavy;
	fall.id = "crust_fall"; fall.clip = Clip::Overhead; fall.total = 0.78f; fall.chainAt = 0.58f; fall.cancelAt = 0.60f; fall.lunge = 300.f;
	fall.strikes = {DiscOf(0.17f, 0.27f, 130.f, 150.f, c.def.heavy.strikes.back().damage * 1.1f, 30.f, SF_Heavy, 200.f)};
	return c.Swing(fall, true);
}
void CrustLook(Forge& f)
{
	const float r = f.Reach();
	f.Pole(-14.f, r - 8.f, 1.8f, 1);
	f.Grip(-12.f, 12.f, 2.f);
	f.metal = Mat::Steel;
	// A drooping pick with teeth on one side, a broad adze on the other, and a spike in the heel.
	f.Flat(f.metal, {{r - 3.f, 0.f}, {r - 2.f, 10.f}, {r - 6.f, 21.f}, {r - 15.f, 31.f}, {r - 13.f, 22.f}, {r - 16.f, 21.f}, {r - 11.f, 15.f}, {r - 14.f, 13.f}, {r - 9.f, 8.f}, {r - 11.f, 0.f}}, 0.9f);
	f.Flat(f.metal, {{r - 11.f, 0.f}, {r - 3.f, 0.f}, {r + 1.f, -13.f}, {r - 14.f, -15.f}}, 1.1f);
	f.Spike(f.metal, {-14.f, 0.f, 0.f}, {-25.f, 0.f, 0.f}, 1.7f);
	f.Rope({-10.f, 0.f, 0.f}, {r * 0.52f, 0.f, 0.f}, 9.f, 0.7f, f.wrap);
}

// ---- Hearthguard: blocking an icy hit releases warmth around an escorted traveler ----

/** Frost in the blow, snow in the air, or cold already in his bones. */
bool Icy(const MeleeCall& c) { return (c.blow && (c.blow->flags & SF_Frost)) || c.Snow() || c.Ren().chill > 0.f || (c.foe && c.foe->chill > 0.f); }
void Kindle(MeleeCall& c, float seconds)
{
	// Round the one he brings along, when there is somebody.
	const Ally* friend_ = nullptr;
	float near_ = 900.f;
	for (const Ally& a : c.duel.allies) { if (a.hp > 0.f && Dist(a.pos, c.Ren().pos) < near_) { near_ = Dist(a.pos, c.Ren().pos); friend_ = &a; } }
	const Vec3 at = friend_ ? friend_->pos : c.Ren().pos;
	for (GroundMark& m : c.duel.marks) { if (m.arm == c.weapon) { m.life = 0.f; } }
	c.Patch(at, 280.f, seconds).shines = true;
	c.Mem().count = 0; c.Mem().clock[0] = 1.5f;
	c.GoOff(at + Vec3(0.f, 0.f, 60.f), c.foe); TrialRow(c, c.foe);
}
/** An ordinary blow warms the boss of it a little. Three of them are as good as one that was cold. */
void HearthTake(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.clock[0] > 0.f) { return; }
	if (Icy(c)) { Kindle(c, Pick(c, 1, 6.f)); return; }
	m.clock[1] = 12.f;
	if (++m.count >= 3) { Kindle(c, 3.5f); } else if (m.count == 2) { c.Arm(12.f); }
}
bool HearthBlock(MeleeCall& c) { HearthTake(c); return false; }
void HearthParry(MeleeCall& c) { HearthTake(c); }
void HearthTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.clock[1] <= 0.f) { m.count = 0; }
	Gleam(c, m.clock[0] <= 0.f && c.Ren().act == Act::Guard && (c.Snow() || c.Ren().chill > 0.f));
	for (const GroundMark& k : c.duel.marks)
	{
		if (k.arm != c.weapon || k.life <= 0.f) { continue; }
		if (k.Holds(c.Ren().pos)) { c.Ren().chill = 0.f; c.Guard(14.f * c.dt); }
		for (Ally& a : c.duel.allies) { if (a.hp > 0.f && k.Holds(a.pos)) { a.hp = std::min(60.f, a.hp + 5.f * c.dt); } }
		for (Fighter& f : c.duel.foes) { if (f.Alive() && f.chill > 0.f && k.Holds(f.pos)) { f.chill = 0.f; } }
	}
}
void HearthLook(Forge& f)
{
	// The front of a small stove, up to the flue: an arch of iron on two feet, and the grate behind which it burns.
	const auto Arch = [](float out, float foot, float top)
	{
		std::vector<Vec2> o{{foot, -out}};
		for (int i = 0; i <= 12; ++i) { const float a = kPi * static_cast<float>(i) / 12.f; o.push_back({top + out * std::sin(a), -out * std::cos(a)}); }
		o.push_back({foot, out});
		return o;
	};
	f.Flat(f.wood, Arch(20.f, -24.f, 4.f), 3.f);
	f.Flat(Mat::ArmorDark, Arch(12.f, -16.f, 2.f), 4.4f);
	for (int i = 0; i < 4; ++i) { const float x = -11.f + 6.5f * static_cast<float>(i); f.Flat(Mat::Lava, {{x, -8.f}, {x + 3.f, -8.f}, {x + 3.f, 8.f}, {x, 8.f}}, 5.f); }
	for (const float x : {-22.f, 5.f}) { f.Flat(f.metal, {{x, -21.5f}, {x + 4.f, -21.5f}, {x + 4.f, 21.5f}, {x, 21.5f}}, 3.8f); }
	for (const float y : {-17.f, 11.f}) { f.Flat(f.metal, {{-24.f, y}, {-24.f, y + 6.f}, {-31.f, y + 8.f}, {-31.f, y - 2.f}}, 3.f); }
	f.Flat(f.metal, {{23.f, -5.f}, {38.f, -5.f}, {38.f, -8.f}, {42.f, -8.f}, {42.f, 8.f}, {38.f, 8.f}, {38.f, 5.f}, {23.f, 5.f}}, 3.f);
	f.Knob(f.trim, {0.f, 15.5f, 3.f}, 2.2f);
}

// ---- Drift Gate: a sweeping butt strike pushes a snow bank into a charging line ----

Fighter* Coming(const MeleeCall& c, float reach)
{
	Fighter* best = nullptr;
	for (Fighter& f : c.duel.foes) { if (Rushing(c, f) && Gap(c, f) < reach && OffAim(c, f.pos) < 60.f) { reach = Gap(c, f); best = &f; } }
	return best;
}
void DriftTick(MeleeCall& c) { const Act a = c.Ren().act; Gleam(c, (a == Act::Free || a == Act::Guard || a == Act::Charge) && !c.in.airborne && !c.in.mounted && c.Mem().clock[0] <= 0.f && Coming(c, 1100.f)); }
void DriftSwing(MeleeCall& c)
{
	if (!c.heavy || c.finisher || c.plunge || c.mounted || c.in.airborne) { return; }
	c.move->id = "drift_butt"; c.move->clip = Clip::HeavySweep;
}
/** The butt goes round low and takes the ground with it: a bank of snow, or half as long a one of dust and gravel. */
void DriftCut(MeleeCall& c)
{
	if (!In(c, "drift_butt")) { return; }
	const Vec3 mid = c.Ren().pos + c.dir * 300.f, side = YawRight(c.Ren().yaw);
	const bool snow = Snowy(c);
	c.Lift();
	c.Line(mid - side * 240.f, mid + side * 240.f, 60.f, snow ? Pick(c, 1, 8.f) : 3.f).slows = true;
	c.Mem().clock[0] = 0.6f;
	bool first = true;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || Gap(c, f) > 620.f || Gap(c, f) < 60.f || OffAim(c, f.pos) > 55.f) { continue; }
		const bool runs = Rushing(c, f);
		if (!runs && !snow) { continue; }
		if (!Took(f, c.Push(f, f.pos - c.Ren().pos, runs ? 1100.f : 500.f))) { continue; }
		if (!runs) { continue; }
		c.Trip(f, 1.5f);
		if (f.elite || f.IsBoss()) { c.Stagger(f, 0.8f, 14.f); }
		if (first) { c.GoOff(f.pos + Vec3(0.f, 0.f, 40.f), &f); first = false; }
		TrialRow(c, &f);
	}
}
/** Whoever runs into the bank afterwards is up to his knees in it. */
void DriftCross(MeleeCall& c)
{
	if (!Rushing(c, *c.foe) || !Took(*c.foe, c.Trip(*c.foe, 1.1f))) { return; }
	c.GoOff(c.foe->pos, c.foe); TrialRow(c, c.foe);
}
void DriftLook(Forge& f)
{
	const float r = f.Reach();
	f.Pole(-92.f, r - 40.f, 2.4f, 4);
	f.metal = Mat::Steel;
	// Up here a halberd. Down there a snow shovel, and nobody laughs twice.
	Edge e; e.from = r - 46.f; e.length = 46.f; e.wide = 3.f; e.end = 2.f; e.tip = Tip::Point; e.both = true;
	f.Blade(e);
	f.Flat(f.metal, {{r - 46.f, 2.f}, {r - 34.f, 2.f}, {r - 28.f, 17.f}, {r - 38.f, 22.f}, {r - 52.f, 19.f}}, 1.1f);
	f.Flat(Mat::Steel, {{-86.f, -4.f}, {-92.f, -13.f}, {-112.f, -15.f}, {-117.f, 0.f}, {-112.f, 15.f}, {-92.f, 13.f}, {-86.f, 4.f}}, 1.1f);
	f.Flat(Mat::Ice, {{-105.f, -10.f}, {-113.f, -10.f}, {-115.f, 0.f}, {-113.f, 10.f}, {-105.f, 10.f}}, 1.4f);
	f.Streamer(r - 50.f, -2.f, 18.f, 4.f, f.wrap);
}

// ---- Lost Verse: a note from a bell shrine summons the last patrol's footprints ----

constexpr int kPrints = 5;
/** The first note after a rest, or beside a shrine, or when the staff has been quiet for a while. */
void VerseTick(MeleeCall& c) { Gleam(c, c.Mem().clock[0] <= 0.f && !c.in.airborne && !c.in.mounted && (c.duel.InFight() || c.Ren().act == Act::Charge)); }
/** They come out from under him and go where he looks, one after the other, and whoever stands in their way is walked over. */
void VerseCut(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.heavy || c.plunge || c.mounted || m.clock[0] > 0.f) { return; }
	WorldThing bell;
	const bool shrine = c.Ask("shrine_bell", c.Ren().pos, 1200.f, bell) && c.Use(bell);
	const bool fresh = m.step == 0 || shrine;
	m.step = 1;
	m.clock[0] = shrine ? 3.f : Pick(c, 1, 11.f);
	const Vec3 side = YawRight(c.Ren().yaw);
	const Fighter* near_ = c.Nearest(c.Ren().pos + c.dir * 300.f, 420.f);
	c.Lift();
	for (int i = 0; i < kPrints; ++i)
	{
		const Vec3 at = c.Ren().pos + c.dir * (120.f + 125.f * static_cast<float>(i)) + side * (i % 2 ? 26.f : -26.f);
		c.Patch(at, 24.f, 4.f);
		c.Ring(at, nullptr, 0.10f + 0.13f * static_cast<float>(i), 80.f, 9.f, 9.f, "verse");
	}
	// Where a patrol went last can be read back to where it is now.
	for (Fighter& f : c.duel.foes) { if (f.Alive() && f.act != Act::Dormant && Dist(f.pos, c.Ren().pos) < (fresh ? 7000.f : 2500.f)) { c.Reveal(f, fresh ? 16.f : 7.f); } }
	c.GoOff(c.Ren().pos + c.dir * 90.f, near_);
	if (near_) { TrialRow(c, near_); }
}
void VerseLook(Forge& f)
{
	const float r = f.Reach();
	f.Pole(-r * 0.9f, r - 26.f, 1.9f, 2);
	// A frame like a page, with one line of chimes missing in the middle.
	f.metal = Mat::Bronze;
	f.b.Tube(f.wood, {r - 28.f, -20.f, 0.f}, {r - 28.f, 20.f, 0.f}, 1.7f, 1.7f, 9, false, true);
	f.b.Tube(f.wood, {r - 1.f, -20.f, 0.f}, {r - 1.f, 20.f, 0.f}, 1.5f, 1.5f, 9, false, true);
	f.b.Tube(f.wood, {r - 28.f, 0.f, 0.f}, {r - 1.f, 0.f, 0.f}, 1.2f, 1.2f, 8, false, true);
	for (const float y : {-18.f, -12.f, -6.f, 6.f, 18.f}) { const float l = 12.f + 0.45f * (18.f + y) * 0.7f; f.b.Tube(f.metal, {r - 1.f, y, 0.f}, {r - 3.f - l, y, 0.f}, 1.6f, 1.6f, 9, false, true); }
	f.Spike(f.metal, {r - 1.f, 0.f, 0.f}, {r + 6.f, 0.f, 0.f}, 1.5f);
	f.Flat(Mat::ClothCream, {{-r * 0.9f + 4.f, -2.f}, {-r * 0.9f + 9.f, -2.f}, {-r * 0.9f + 14.f, -18.f}, {-r * 0.9f + 3.f, -16.f}}, 0.4f);
}

// ---- White Hare: a backstep on snow leads into a sliding return thrust ----

bool HareDodge(MeleeCall& c)
{
	if (!c.back || c.in.airborne) { return false; }
	const bool snow = Snowy(c);
	c.Mem().step = snow ? 2 : 1;
	if (snow) { c.dash = 1.25f; }
	c.Arm(Pick(c, 1, 1.0f));
	return false;
}
/** Back the way he came, and lower. On snow it is twice as far and nobody has seen the turn. */
bool HareReturn(MeleeCall& c)
{
	const bool snow = c.Mem().step == 2;
	c.Mem().clock[0] = 0.f;
	Move m = c.def.light[2];
	m.id = "hare_return"; m.clip = Clip::Thrust; m.total = 0.58f; m.chainAt = 0.38f; m.cancelAt = 0.34f; m.lunge = snow ? 760.f : 420.f;
	m.strikes = {ThrustOf(0.07f, 0.27f, c.def.light[2].strikes[0].reach + 30.f, 40.f, c.def.light[2].strikes[0].damage * (snow ? 1.35f : 1.05f), 16.f, SF_Low, 160.f)};
	if (!c.Swing(m, false)) { return false; }
	if (snow) { c.Grace(0.24f); }
	c.GoOff(c.Ren().pos + Vec3(0.f, 0.f, 40.f), c.duel.Find(c.in.lock));
	return true;
}
bool HarePress(MeleeCall& c)
{
	if (!c.Armed() || c.button != Button::Light || c.in.airborne || c.in.mounted) { return false; }
	if (CanBegin(c)) { return HareReturn(c); }
	if (c.Ren().act != Act::Dodge) { return false; }
	c.Mem().clock[0] = 0.3f;                 // pressed while his heels still slide
	return true;
}
void HareTick(MeleeCall& c) { if (c.Mem().clock[0] > 0.f && CanBegin(c)) { HareReturn(c); } }
void HareHit(MeleeCall& c)
{
	if (!In(c, "hare_return") || c.hits != 1) { return; }
	// Whoever came after him runs into it.
	if (!c.killed && c.foe->act == Act::Attack && SignCall::Winding(*c.foe)) { c.Stagger(*c.foe, 0.6f, 10.f); }
	TrialRow(c, c.foe);
}
void HareLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-9.f, 5.f, 1.5f);
	f.metal = Mat::Steel;
	// Two long ears for a guard, laid back, and a short tail.
	for (const float d : {-1.f, 1.f}) { f.Flat(f.back, {{6.f, d * 2.f}, {8.f, d * 5.f}, {2.f, d * 11.f}, {-9.f, d * 14.f}, {-14.f, d * 12.f}, {-5.f, d * 8.f}, {2.f, d * 3.f}}, 1.0f); }
	Edge e; e.from = 4.f; e.length = r - 4.f; e.bend = -5.f; e.wide = 2.9f; e.end = 1.3f; e.belly = 1.1f;
	f.Blade(e);
	f.Knob(Mat::Fur, {-11.f, 0.f, 0.f}, 3.8f);
	f.Knob(Mat::RobeRed, {8.5f, 0.f, 1.2f}, 1.1f);
}

// ---- Cold Forged: hold a guard in snowfall to sheath the blade in brittle ice ----

/** Snow does it in a breath, rain takes three. In the dry it is only a guard. */
void ColdTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.step == 1) { if (!c.Armed()) { m.step = 0; m.value = 0.f; } return; }
	const float per = c.Snow() ? 1.f / Pick(c, 1, 1.1f) : (c.Rain() || c.Water()) ? 0.32f : 0.f;
	if (c.Ren().act != Act::Guard || per <= 0.f) { m.value = std::max(0.f, m.value - c.dt * 0.5f); return; }
	m.value += per * c.dt;
	if (m.value < 1.f) { return; }
	m.step = 1;
	c.Play("frost", c.Ren().pos + Vec3(0.f, 0.f, 130.f), 1.1f);
	c.Arm(25.f);
}
/** The sheath makes it longer. */
void ColdSwing(MeleeCall& c) { if (c.Mem().step == 1 && c.Armed()) { for (Strike& s : c.move->strikes) { s.reach *= 1.15f; } } }
/** It breaks on the first body it meets, and the pieces fly on. */
void ColdHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.step != 1 || !c.Armed()) { return; }
	m.step = 0; m.value = 0.f;
	const Vec3 at = c.foe->pos;
	c.GoOff(c.at, c.foe); TrialRow(c, c.foe);
	if (!c.killed) { c.Stagger(*c.foe, 0.5f, 10.f); }
	c.Blast(at, 190.f, 26.f, 14.f, 120.f);
	// The cold comes last: a burst would have used it up again.
	for (Fighter& f : c.duel.foes) { if (f.Alive() && f.act != Act::Dormant && Dist(f.pos, at) < 260.f) { c.Chill(f, 4.f); } }
	Splinters(c, at + c.dir * 60.f + Vec3(0.f, 0.f, 110.f), c.dir, 4, 60.f, 7.f, 520.f, SF_Frost);
}
void ColdLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-26.f, 7.f, 1.8f);
	f.Guard(GuardKind::Square, 7.f, 13.f);
	// Never ground: the hammer marks are still on it. It is half a blade, and the other half is ice that does not melt.
	f.metal = Mat::Steel;
	std::vector<Vec2> o;
	for (int i = 0; i <= 10; ++i) { const float x = 6.f + (r - 12.f) * static_cast<float>(i) / 10.f; o.push_back({x, 6.5f + (i % 2 ? 1.5f : -0.6f)}); }
	o.push_back({r + 2.f, 3.f}); o.push_back({r - 10.f, -1.f}); o.push_back({6.f, -1.f});
	f.Flat(f.metal, o, 0.9f);
	f.Flat(Mat::Ice, {{8.f, 0.f}, {r - 14.f, 0.f}, {r - 26.f, -4.f}, {8.f, -5.f}}, 1.5f);
	const float out[5] = {-22.f, -13.f, -19.f, -11.f, -15.f};
	for (int i = 0; i < 5; ++i) { const float x = 13.f + 12.5f * static_cast<float>(i); f.Flat(Mat::Ice, {{x - 4.f, -2.f}, {x + 6.f, -2.f}, {x + 13.f, out[i]}}, 1.5f); }
	f.Head(HeadKind::Block, -29.f, 4.6f);
}

// ---- Quiet Summit: a caught punch becomes a shoulder throw on sloping terrain ----

/** Which way the ground falls under him, and how steeply: 0 on the flat. */
Vec3 Downhill(const SignCall& c)
{
	const Vec3 p = c.Ren().pos + Vec3(0.f, 0.f, 90.f);
	const float n = c.Floor(p + Vec3(110.f, 0.f, 0.f), 260.f), s = c.Floor(p - Vec3(110.f, 0.f, 0.f), 260.f), e = c.Floor(p + Vec3(0.f, 110.f, 0.f), 260.f), w = c.Floor(p - Vec3(0.f, 110.f, 0.f), 260.f);
	if (std::min(std::min(n, s), std::min(e, w)) < -1e8f) { return {}; }
	const Vec3 way((s - n) / 220.f, (w - e) / 220.f, 0.f);
	return Len2D(way) > 0.08f ? way : Vec3();
}
/** He keeps hold of the wrist for a moment. */
void SummitParry(MeleeCall& c)
{
	if (!c.foe || c.shot || (c.blow->flags & (SF_Heavy | SF_Unblockable)) || Gap(c, *c.foe) > 190.f) { return; }
	c.Mem().foe = c.foe->id;
	c.Arm(1.0f);
}
/** The throw is his answer to the parry. There is no riposte after it. */
void Closed(MeleeCall& c) { for (Fighter& f : c.duel.foes) { f.opened = 0.f; } }
bool SummitPress(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.Armed() || (c.button != Button::Light && c.button != Button::Heavy) || c.in.airborne || c.in.mounted) { return false; }
	Fighter* f = c.duel.Find(m.foe);
	if (!f || !f->Alive() || Gap(c, *f) > 260.f) { return false; }
	const float hand = c.def.light[2].strikes[0].damage;
	const Vec3 way = Norm(Flat(f->pos - c.Ren().pos), YawDir(c.Ren().yaw)), down = Downhill(c);
	const bool steep = Len2D(down) > 0.f;
	Move t = c.def.light[2];
	t.total = 0.70f; t.chainAt = 0.48f; t.cancelAt = 0.44f; t.lunge = 0.f;
	if (!SignCall::Movable(*f))
	{
		// Too heavy for that. The hip stays, and the palm goes in under the ribs.
		t.id = "summit_palm"; t.clip = Clip::Punch;
		t.strikes = {ThrustOf(0.14f, 0.24f, 210.f, 60.f, hand * 1.8f, 30.f, SF_Heavy, 60.f)};
		if (!c.Swing(t, false)) { return false; }
		Closed(c);
		c.GoOff(f->pos + Vec3(0.f, 0.f, 110.f), f); TrialRow(c, f);
		return true;
	}
	t.id = "summit_throw"; t.clip = Clip::Overhead;
	t.strikes = {DiscOf(0.16f, 0.26f, 40.f, 210.f, hand * 1.5f, 20.f, SF_None, 0.f)};
	if (!c.Swing(t, false)) { return false; }
	Closed(c);
	c.Round(*f, 180.f, 0.18f, 10.f);         // he turns in under the arm. Against a wall he throws from where he stands
	// Down the slope if there is one, otherwise to where Ren was standing.
	const Vec3 to = steep ? Norm(down) : way * -1.f;
	c.Trip(*f, 0.6f);                        // he hangs over the shoulder until the turn is done
	m.dir = to; m.count = steep ? 1 : 0;
	c.GoOff(f->pos + Vec3(0.f, 0.f, 120.f), f); TrialRow(c, f);
	return true;
}
/** Now he lets go. */
void SummitHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!In(c, "summit_throw") || c.killed || c.foe->id != m.foe) { return; }
	const bool steep = m.count == 1;
	c.Trip(*c.foe, steep ? 2.6f : 1.6f);
	c.Push(*c.foe, m.dir, steep ? Pick(c, 1, 3000.f) : 1900.f);
	m.step = 1; m.clock[0] = 0.28f;
}
/** Where he comes down there is little room for anybody else. */
void SummitTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.step != 1 || m.clock[0] > 0.f) { return; }
	m.step = 0;
	const Fighter* f = c.duel.Find(m.foe);
	if (!f) { return; }
	c.Play("land_hard", f->pos, 1.f);
	c.Blast(f->pos, 150.f, m.count == 1 ? 22.f : 14.f, 24.f, 260.f, f->id);
}
void SummitLook(Forge& f)
{
	const float r = f.Reach();
	// Round padded mitts. Over the knuckles a plate cut like the ridge above the monastery: three peaks, the middle one white.
	std::vector<Vec2> o;
	for (int i = 0; i < 20; ++i) { const float a = 2.f * kPi * static_cast<float>(i) / 20.f; o.push_back({6.f + 14.f * std::cos(a), 14.5f * std::sin(a)}); }
	f.Flat(Mat::ClothCream, o, 4.4f);
	f.Flat(f.wrap, {{-6.f, -7.f}, {-6.f, 7.f}, {-17.f, 10.f}, {-17.f, -10.f}}, 3.4f);
	f.Hoop(Mat::Fur, -17.f, 0.f, 9.5f, 2.6f, true);
	f.Flat(Mat::Steel, {{13.f, -15.f}, {r - 7.f, -11.f}, {15.f, -6.f}, {r, 0.f}, {15.f, 6.f}, {r - 9.f, 12.f}, {12.f, 15.f}, {9.f, 0.f}}, 2.6f);
	f.Flat(Mat::Snow, {{r - 7.f, -2.8f}, {r, 0.f}, {r - 7.f, 2.8f}, {r - 9.f, 0.f}}, 3.0f);
	f.Streamer(-16.f, -9.f, 15.f, 3.f, Mat::RobeRed);
}
} // namespace

void ArmsSnow(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::Crustbreaker);
		s.sign.hit = CrustHit; s.sign.wall = CrustWall; s.sign.press = CrustPress; s.sign.asks = "ice";
		s.look = CrustLook;
		Light(s, {1.8f, 3.0f, 3.8f}, 0.28f, 0.12f, Shed::Snow, {2.0f, 3.8f, 5.2f});
		Sounds(s, {"hit_ice", 0.85f, 1.00f}, {"stick", 0.55f, 1.00f}, {}, {"stick", 0.65f, 1.35f}, {"grip_low", 0.80f, 1.60f});
		Manner(s, {7.f, 1.f, {0.f, 0.f, 5.f}, {30.f, 0.f, 0.f}, 2}, {-8.f, -10.f, 0.f});        // knocks the ice off his boots
		Trials(s, "Climb over the next blow five times in one fight without being hurt", 5, "Avalanche", {"Good placement", "The pick holds for two seconds", ModEffect::Sign, 2.f}, {"Second pick", "The climb gives back 14 guard", ModEffect::SignGuard, 14.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::Hearthguard);
		s.sign.block = HearthBlock; s.sign.parry = HearthParry; s.sign.tick = HearthTick;
		s.look = HearthLook;
		Light(s, {4.2f, 2.2f, 0.9f}, 0.70f, 0.15f, Shed::Embers, {5.8f, 2.8f, 0.9f});
		Sounds(s, {"hit_bronze", 0.75f, 1.35f}, {"hit_wood", 0.45f, 1.18f}, {}, {"latch", 0.45f, 0.95f}, {"fire", 0.60f, 1.20f});
		Manner(s, {8.f, 1.8f, {-6.f, -4.f, 4.f}, {0.f, 0.f, 0.f}, 1}, {3.f, -15.f, 0.f});        // warms his fingers on it
		Trials(s, "Release the warmth four times in one fight without being hurt", 4, "Open Door", {"Well stoked", "After an icy blow the warmth lasts ten seconds", ModEffect::Sign, 10.f}, {"Good company", "The warmth starts with 16 guard at once", ModEffect::SignGuard, 16.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::DriftGate);
		s.sign.tick = DriftTick; s.sign.swing = DriftSwing; s.sign.cut = DriftCut; s.sign.cross = DriftCross;
		s.look = DriftLook;
		Light(s, {2.6f, 3.0f, 3.6f}, 0.30f, 0.20f, Shed::Snow, {3.0f, 3.8f, 5.0f});
		Sounds(s, {"hit_steel", 0.90f, 0.90f}, {"hit_wood", 0.40f, 0.70f}, {"slide", 0.15f, 1.40f}, {"slide", 0.45f, 1.20f}, {"rockfall", 0.70f, 0.80f});
		Manner(s, {8.f, 1.6f, {0.f, 0.f, -6.f}, {-22.f, 0.f, 0.f}, 2}, {4.f, -26.f, 0.f});       // clears a place to stand
		Trials(s, "Bury five who are charging in one fight without being hurt", 5, "Closed Pass", {"Deep winter", "On snow the bank lies for 14 seconds", ModEffect::Sign, 14.f}, {"Clear road", "Every third one buried gives an echo charge", ModEffect::SignCharge, 3.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::LostVerse);
		s.sign.tick = VerseTick; s.sign.cut = VerseCut; s.sign.asks = "shrine_bell";
		s.look = VerseLook;
		Light(s, {2.2f, 2.6f, 3.4f}, 0.36f, 0.25f, Shed::Snow, {2.4f, 3.0f, 4.6f});
		Sounds(s, {"hit_bronze", 0.70f, 1.60f}, {"hit_wood", 0.45f, 0.86f}, {"bell", 0.15f, 1.60f}, {"bell", 0.35f, 1.80f}, {"bell", 0.80f, 1.10f});
		Manner(s, {7.f, 2.f, {0.f, 0.f, 4.f}, {0.f, 0.f, 45.f}, 3}, {-4.f, -13.f, 4.f});          // lets the chimes ring out
		Trials(s, "Let the footprints find somebody four times in one fight, unhurt", 4, "The Missing Line", {"By heart", "The verse comes back after seven seconds", ModEffect::Sign, 7.f}, {"Refrain", "The verse gives back 16 guard", ModEffect::SignGuard, 16.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::WhiteHare);
		s.sign.dodge = HareDodge; s.sign.press = HarePress; s.sign.tick = HareTick; s.sign.hit = HareHit;
		s.look = HareLook;
		Light(s, {3.4f, 3.5f, 3.8f}, 0.85f, 0.10f, Shed::Snow, {4.0f, 4.2f, 5.0f});
		Sounds(s, {"hit_steel", 0.70f, 1.52f}, {"hit_ice", 0.35f, 1.55f}, {}, {"slide", 0.40f, 1.70f}, {"dash", 0.80f, 1.20f});
		Manner(s, {4.5f, 0.6f, {0.f, 0.f, 5.f}, {-25.f, 0.f, 0.f}, 2}, {-5.f, 12.f, 0.f});        // a twitch, and another
		Trials(s, "Land six return thrusts in one fight without being hurt", 6, "Gone to Ground", {"Fresh tracks", "The return waits for two seconds", ModEffect::Sign, 2.f}, {"Hind legs", "The cut after the return is 25% faster", ModEffect::SignHaste, 1.25f});
	}
	{
		ArmSheet& s = b.Of(Weapon::ColdForged);
		s.sign.tick = ColdTick; s.sign.swing = ColdSwing; s.sign.hit = ColdHit;
		s.look = ColdLook;
		Light(s, {1.6f, 2.8f, 4.4f}, 0.62f, 0.19f, Shed::Snow, {1.6f, 3.4f, 6.0f});
		Sounds(s, {"hit_steel", 0.95f, 0.62f}, {"hit_ice", 0.50f, 0.72f}, {}, {"frost", 0.50f, 1.40f}, {"hit_glass", 0.90f, 0.70f});
		Manner(s, {9.f, 1.6f, {0.f, 0.f, 7.f}, {12.f, 0.f, 35.f}, 1}, {12.f, -8.f, 0.f});         // wipes the rime off the flat
		Trials(s, "Break four sheaths of ice in one fight without being hurt", 4, "Black Ice", {"Hard frost", "In snow the sheath grows in half the time", ModEffect::Sign, 0.55f}, {"Cold iron", "A broken sheath gives back 14 guard", ModEffect::SignGuard, 14.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::QuietSummit);
		s.sign.parry = SummitParry; s.sign.press = SummitPress; s.sign.tick = SummitTick; s.sign.hit = SummitHit;
		s.look = SummitLook;
		Light(s, {2.6f, 2.8f, 3.4f}, 0.80f, 0.12f, Shed::Snow, {3.6f, 3.8f, 5.0f});
		Sounds(s, {"hit_stone", 0.70f, 1.50f}, {"kick", 0.45f, 0.80f}, {}, {"grab", 0.60f, 0.90f}, {"land_hard", 0.95f, 0.80f});
		Manner(s, {10.f, 2.6f, {-4.f, -6.f, 6.f}, {25.f, 0.f, 0.f}, 1}, {5.f, 24.f, 0.f});         // folds his hands and breathes
		Trials(s, "Throw five foes in one fight without being hurt", 5, "No Echo", {"Thin air", "On a slope a throw carries 40% further", ModEffect::Sign, 4200.f}, {"Stillness", "Every third throw gives an echo charge", ModEffect::SignCharge, 3.f});
	}
}
} // namespace ab
