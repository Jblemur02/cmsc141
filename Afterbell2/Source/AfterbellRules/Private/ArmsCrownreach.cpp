// Crownreach: a cudgel for runners, a customs blade, a greatsword that is planted, a watchman's spear and ten nails.
#include "ArmsFirst.h"

namespace ab
{
namespace
{
// ---- Dockhand's Friend: a low swing knocks a runner off balance before the alarm ----

void FriendTick(MeleeCall& c) { Gleam(c, c.in.crouched && c.Mem().clock[0] <= 0.f && c.Nearest(c.Ren().pos, 280.f)); }
/** Crouched he strikes at the legs. */
void FriendSwing(MeleeCall& c)
{
	if (!c.in.crouched || c.heavy || c.plunge || c.mounted) { return; }
	c.move->id = "dockhand_low";
	for (Strike& s : c.move->strikes) { s.reach *= 1.15f; s.flags |= SF_Low; }
}
/** Asked before the blow, because whoever is struck forgets his errand. */
void FriendStrike(MeleeCall& c) { if (In(c, "dockhand_low")) { c.Mem().foe = c.foe->errand || c.foe->march || c.foe->role == Role::Runner ? c.foe->id : -1; } }
/** A man at a run cannot catch himself. Anybody else stumbles, and then watches his feet for a while. */
void FriendHit(MeleeCall& c)
{
	if (c.killed || !In(c, "dockhand_low")) { return; }
	const bool ran = c.Mem().foe == c.foe->id;
	if (!ran && c.Mem().clock[0] > 0.f) { return; }
	c.Mem().clock[0] = 2.6f; c.Mem().foe = -1;
	if (!Took(*c.foe, c.Trip(*c.foe, ran ? Pick(c, 1, 2.2f) : 0.8f))) { return; }
	c.GoOff(c.foe->pos, c.foe);
	if (ran) { TrialEver(c, c.foe); }
}
void FriendLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-11.f, 7.f, 1.7f);
	f.Pole(7.f, r - 12.f, 2.3f, 2);
	// The knot of the root it was cut from, bound with an iron from a barrel.
	f.Knob(f.wood, {r - 7.f, 3.f, 0.f}, 7.5f);
	f.Knob(f.wood, {r - 13.f, -5.f, 0.f}, 5.f);
	f.Knob(f.wood, {r - 1.f, -3.f, 0.f}, 4.4f);
	f.Hoop(f.metal, r - 18.f, 0.f, 3.4f, 0.8f, true);
	f.Rope({-11.f, 0.f, 0.f}, {-25.f, -7.f, 0.f}, 4.f);
	f.Hoop(Mat::Rope, -28.f, -8.f, 4.f, 0.8f);
}

// ---- Customs Blade: a thrust after a block slips past a raised light shield ----

/** Every block opens the gap for a moment. */
bool CustomsBlock(MeleeCall& c) { c.Arm(Pick(c, 1, 1.4f)); return false; }
bool CustomsPress(MeleeCall& c)
{
	if (!c.Armed() || c.button != Button::Light || c.in.airborne || c.in.mounted || !CanBegin(c)) { return false; }
	Move m = c.def.light[1];
	m.id = "customs_thrust"; m.clip = Clip::Thrust; m.total = 0.54f; m.chainAt = 0.34f; m.cancelAt = 0.30f; m.lunge = 190.f;
	m.strikes = {ThrustOf(0.10f, 0.20f, 280.f, 40.f, c.def.light[1].strikes[0].damage * 1.25f, 16.f, SF_None, 90.f)};
	if (!c.Swing(m, false)) { return false; }
	Spend(c);
	return true;
}
void CustomsStrike(MeleeCall& c) { if (In(c, "customs_thrust")) { c.bare = true; } }
/** Past the rim, and the man behind it turns the shield to see what happened. */
void CustomsHit(MeleeCall& c)
{
	if (!In(c, "customs_thrust") || c.hits != 1) { return; }
	c.GoOff(c.at, c.foe);
	if (!c.killed && c.Bare(*c.foe, 0.7f)) { TrialRow(c, c.foe); }
	else if (c.killed && SignCall::Shielded(*c.foe)) { TrialRow(c, c.foe); }
}
void CustomsLook(Forge& f)
{
	const float r = f.Reach();
	f.metal = Mat::Steel;
	f.Grip(-9.f, 8.f, 1.4f);
	f.Guard(GuardKind::Bow, 9.f, 6.f);
	Edge e; e.from = 9.f; e.length = r - 9.f; e.bend = 15.f; e.wide = 2.2f; e.end = 3.6f; e.belly = 0.6f; e.tip = Tip::Clip;
	f.Blade(e);
	// The brass rule along the back: what is longer than this pays duty.
	f.Flat(f.trim, {{12.f, -2.0f}, {52.f, -6.2f}, {52.f, -9.4f}, {12.f, -4.6f}}, 0.7f);
	for (int i = 0; i < 5; ++i) { const float x = 16.f + 8.f * static_cast<float>(i); f.Flat(f.trim, {{x, -4.4f}, {x + 1.4f, -4.4f}, {x + 1.4f, i % 2 ? -11.f : -13.f}, {x, i % 2 ? -11.f : -13.f}}, 0.5f); }
	f.Head(HeadKind::Block, -12.f, 4.2f);
}

// ---- Lion's Answer: plant the blade after a heavy to stop an incoming charge ----

/** The weight is still going down. Whoever keeps it going drives the point into the ground. */
void LionCut(MeleeCall& c) { if (c.heavy && !c.plunge) { c.Arm(0.95f); } }
bool LionPress(MeleeCall& c)
{
	if (!c.Armed() || c.button != Button::Guard || c.in.airborne || c.in.mounted) { return false; }
	const float stands = Pick(c, 1, 1.8f);
	Move m = c.def.light[0];
	m.id = "lion_plant"; m.clip = Clip::Plunge; m.total = stands; m.chainAt = 0.30f; m.cancelAt = 0.30f; m.lunge = 0.f;
	m.strikes = {DiscOf(0.08f, 0.14f, 50.f, 1.f, 0.f, 0.f, SF_None, 0.f)};      // the point in the stones. It strikes nobody
	if (!c.Swing(m, false)) { return false; }
	Spend(c);
	c.Mem().clock[0] = stands; c.Mem().foe = -1;
	c.Play("land_hard", c.Ren().pos + YawDir(c.Ren().yaw) * 60.f, 1.1f);
	return true;
}
/** Behind it he stands like a post, for as long as the button is down. */
void LionTick(MeleeCall& c)
{
	if (!In(c, "lion_plant")) { return; }
	if (!c.in.guardHeld && c.Ren().t > 0.25f) { c.Stop(); return; }
	c.GuardFor(0.12f); c.Walk(0.f);
	Gleam(c, c.Mem().foe < 0);
	for (Fighter& f : c.duel.foes)
	{
		if (f.id == c.Mem().foe || !Rushing(c, f) || Gap(c, f) > 150.f || OffAim(c, f.pos) > 60.f) { continue; }
		c.Mem().foe = f.id;
		// His own weight does it. A guardian only stops.
		c.Stagger(f, 1.1f, 26.f); c.Push(f, f.pos - c.Ren().pos, 420.f);
		c.GoOff(f.pos + Vec3(0.f, 0.f, 90.f), &f); TrialRow(c, &f);
		c.Hurt(f, 26.f, f.IsBoss() ? 0.f : 30.f, false);
		return;
	}
}
bool LionBlock(MeleeCall& c) { if (In(c, "lion_plant")) { c.blow->push = 0.f; c.blow->guard *= 0.5f; } return false; }
void LionLook(Forge& f)
{
	const float r = f.Reach();
	f.metal = Mat::Steel;
	f.Grip(-28.f, 7.f, 1.8f);
	f.Guard(GuardKind::Wings, 7.f, 21.f);
	Edge e; e.from = 8.f; e.length = r - 8.f; e.wide = 4.6f; e.end = 6.0f; e.both = true; e.tip = Tip::Round; e.thick = 0.7f;
	f.Blade(e);
	// Two claws where the hand can go further up.
	for (const float d : {-1.f, 1.f}) { f.Flat(f.metal, {{24.f, d * 3.f}, {30.f, d * 3.f}, {38.f, d * 13.f}, {27.f, d * 9.f}}, 0.7f); }
	f.Dish(f.trim, -33.f, 0.f, 5.4f, 3.f);
	f.Teeth(f.trim, -33.f, 0.f, 5.4f, 9, 5.f, 14.f);
}

// ---- Watchman's Rest: a braced point checks the first mounted attacker to reach it ----

/** Still, on his guard, the butt against his heel. After half a breath the point is set, and it is set for one. */
void RestTick(MeleeCall& c)
{
	Hero& h = c.Ren();
	SignMemory& m = c.Mem();
	if (h.act != Act::Guard || Len2D(c.in.move) > 0.2f || c.in.mounted || m.clock[0] > 0.f) { m.value = 0.f; return; }
	m.value += c.dt;
	if (m.value < 0.45f) { return; }
	c.Arm(0.25f);
	Fighter* first = nullptr;
	float best = Pick(c, 1, 210.f);
	for (Fighter& f : c.duel.foes) { if (Rushing(c, f) && OffAim(c, f.pos) < 38.f && Gap(c, f) < best) { best = Gap(c, f); first = &f; } }
	if (!first) { return; }
	Fighter& f = *first;
	m.clock[0] = 2.4f; m.value = 0.f;
	// Nobody rides on this side of the river yet. Whoever comes as fast as a horse falls like a rider.
	const bool rides = f.kind == Foe::Hound || Len2D(f.vel) > 480.f;
	c.Stagger(f, 0.7f, 22.f);
	if (rides) { c.Trip(f, 1.7f); } else { c.Pin(f, 1.5f); }
	c.GoOff(f.pos + Vec3(0.f, 0.f, 110.f), &f); TrialRow(c, &f);
	c.Hurt(f, 24.f, f.IsBoss() ? 0.f : 24.f, false);
}
void RestLook(Forge& f)
{
	const float r = f.Reach();
	f.metal = Mat::Steel;
	f.Pole(-96.f, r - 34.f, 2.f, 4);
	Edge e; e.from = r - 34.f; e.length = 34.f; e.wide = 2.4f; e.end = 2.0f; e.belly = 2.2f; e.both = true;
	f.Blade(e);
	// The crosspiece that keeps a horse at its end of the shaft, and the foot it stands on.
	f.Flat(f.trim, {{r - 44.f, -17.f}, {r - 38.f, -17.f}, {r - 36.f, -3.f}, {r - 36.f, 3.f}, {r - 38.f, 17.f}, {r - 44.f, 17.f}, {r - 41.f, 0.f}}, 0.9f);
	f.Head(HeadKind::Lantern, r - 78.f, 6.f);
	f.Spike(f.metal, {-96.f, 0.f, 0.f}, {-116.f, 0.f, 0.f}, 2.2f);
	f.Hoop(f.metal, -92.f, 0.f, 4.6f, 0.8f, true);
	f.Streamer(r - 48.f, -2.f, 26.f, 5.f, f.wrap);
}

// ---- Ten Nails: alternate hands to build a staggering fifth punch ----

/** Light is the left hand, heavy the right. The fifth blow in a row that came from the other hand has all ten nails in it. */
Move Fist(const MeleeCall& c, bool fifth)
{
	const float hand = c.def.light[0].strikes[0].damage;
	Move m = c.def.light[0];
	m.clip = Clip::Punch;
	if (fifth)
	{
		m.id = "nail_fifth"; m.total = 0.66f; m.chainAt = 0.46f; m.cancelAt = 0.42f; m.lunge = 150.f;
		m.strikes = {ThrustOf(0.15f, 0.25f, 200.f, 66.f, hand * 2.1f, 34.f, SF_Heavy, 380.f)};
		return m;
	}
	m.id = "nail_right"; m.total = 0.44f; m.chainAt = 0.27f; m.cancelAt = 0.25f; m.lunge = 90.f;
	m.strikes = {ThrustOf(0.10f, 0.19f, 180.f, 56.f, hand * 1.35f, 10.f, SF_None, 60.f)};
	return m;
}
bool Right(MeleeCall& c) { const bool fifth = c.Mem().count >= 4; c.Mem().clock[1] = 0.f; return c.Swing(Fist(c, fifth), fifth); }
bool NailPress(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (c.button != Button::Heavy || m.step != 1 || m.clock[0] <= 0.f || c.in.airborne || c.in.mounted) { return false; }
	if (CanBegin(c)) { return Right(c); }
	if (c.Ren().act != Act::Attack) { return false; }
	m.clock[1] = 0.28f;                      // a little early: it comes as soon as the left is back
	return true;
}
void NailTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.clock[1] > 0.f && CanBegin(c)) { Right(c); }
	if (m.clock[0] <= 0.f) { m.count = m.step = 0; }
}
void NailSwing(MeleeCall& c) { if (!c.heavy && !c.plunge && !c.mounted && c.Mem().count >= 4 && c.Mem().step == 2) { *c.move = Fist(c, true); c.heavy = true; } }
void NailHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (In(c, "nail_fifth"))
	{
		if (!c.killed) { c.Stagger(*c.foe, Pick(c, 1, 1.3f), 22.f); }
		if (c.hits == 1) { m.count = m.step = 0; c.GoOff(c.at, c.foe); TrialRow(c, c.foe); }
		return;
	}
	if (c.hits != 1 || c.plunge || c.mounted) { return; }
	const int hand = In(c, "nail_right") ? 2 : c.heavy ? 0 : 1;
	m.count = hand == 0 ? 0 : hand != m.step && m.clock[0] > 0.f ? m.count + 1 : 1;
	m.step = hand; m.clock[0] = 1.1f;
	if (m.count >= 4) { c.Arm(1.1f); } else if (m.count > 1) { c.Play("knock", c.at, 1.f + 0.14f * static_cast<float>(m.count)); }
}
void NailLook(Forge& f)
{
	const float r = f.Reach();
	f.Hoop(f.wrap, 0.f, 0.f, 6.4f, 1.8f);
	f.Flat(f.metal, {{4.f, -9.f}, {16.f, -10.f}, {20.f, -6.f}, {20.f, 6.f}, {16.f, 10.f}, {4.f, 9.f}, {7.f, 0.f}}, 2.2f);
	// Five of the ten, one for each finger.
	for (int i = 0; i < 5; ++i) { const float y = -8.f + 4.f * static_cast<float>(i); f.Knob(f.trim, {18.f, y, 0.f}, 1.9f); f.Spike(Mat::Steel, {18.f, y, 0.f}, {r - (i % 4 ? 0.f : 3.f), y * 1.15f, 0.f}, 1.1f); }
	f.Flat(f.wrap, {{-3.f, -6.f}, {-20.f, -7.f}, {-20.f, 7.f}, {-3.f, 6.f}}, 1.6f);
	f.Bands(-18.f, -8.f, 2, 7.f, f.trim);
}
} // namespace

void ArmsCrownreach(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::DockhandsFriend);
		s.sign.tick = FriendTick; s.sign.swing = FriendSwing; s.sign.strike = FriendStrike; s.sign.hit = FriendHit;
		s.look = FriendLook;
		Light(s, {1.9f, 1.6f, 1.1f}, 0.35f, 0.12f, Shed::None, {2.6f, 1.7f, 0.8f});
		Sounds(s, {"hit_wood", 0.95f, 0.90f}, {"knock", 0.35f, 0.80f}, {}, {"grab", 0.40f, 1.20f}, {"land_hard", 0.60f, 1.30f});
		Manner(s, {6.5f, 1.2f, {0.f, 0.f, 4.f}, {35.f, 0.f, 0.f}, 3}, {4.f, -16.f, 0.f});      // taps it into his palm
		Trials(s, "Bring down four runners before they reach the bell", 4, "Last Round", {"Wet planks", "A runner stays down for three seconds", ModEffect::Sign, 3.f}, {"Up again", "The swing after a stumble is 25% faster", ModEffect::SignHaste, 1.25f});
	}
	{
		ArmSheet& s = b.Of(Weapon::CustomsBlade);
		s.sign.block = CustomsBlock; s.sign.press = CustomsPress; s.sign.strike = CustomsStrike; s.sign.hit = CustomsHit;
		s.look = CustomsLook;
		Light(s, {2.8f, 2.4f, 1.6f}, 0.50f, 0.13f, Shed::Glints, {4.2f, 3.0f, 1.0f});
		Sounds(s, {"hit_steel", 0.85f, 1.08f}, {"hit_coin", 0.45f, 0.90f}, {}, {"hit_coin", 0.35f, 1.40f}, {"latch", 0.60f, 1.60f});
		Manner(s, {7.5f, 1.4f, {6.f, -4.f, 5.f}, {-20.f, 30.f, 0.f}, 1}, {-6.f, -12.f, 5.f});      // holds it out as if to measure something
		Trials(s, "Slip the thrust past four raised shields in one fight without being hurt", 4, "Duty Paid", {"Office hours", "The gap after a block stays open for 2.4 seconds", ModEffect::Sign, 2.4f}, {"Counterfoil", "The thrust gives back 12 guard", ModEffect::SignGuard, 12.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::LionsAnswer);
		s.sign.cut = LionCut; s.sign.press = LionPress; s.sign.tick = LionTick; s.sign.block = LionBlock;
		s.look = LionLook;
		Light(s, {3.8f, 2.6f, 0.9f}, 0.55f, 0.20f, Shed::Sparks, {5.0f, 3.0f, 0.7f});
		Sounds(s, {"hit_steel", 1.f, 0.72f}, {"finish_bronze", 0.35f, 0.90f}, {"land_hard", 0.25f, 0.85f}, {"grip_low", 0.60f, 0.90f}, {"finish_steel", 0.80f, 0.70f});
		Manner(s, {9.f, 2.4f, {0.f, 0.f, -9.f}, {-38.f, 0.f, 0.f}, 1}, {8.f, -20.f, 0.f});         // rests the point on the ground
		Trials(s, "Stop three charges with the planted blade in one fight without being hurt", 3, "Roar", {"Deep root", "He can stand behind the planted blade for three seconds", ModEffect::Sign, 3.f}, {"Pride", "Every third charge he stops gives an echo charge", ModEffect::SignCharge, 3.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::WatchmansRest);
		s.sign.tick = RestTick;
		s.look = RestLook;
		Light(s, {3.4f, 2.5f, 1.3f}, 0.24f, 0.13f, Shed::None, {4.4f, 2.7f, 0.9f});
		Sounds(s, {"hit_wood", 0.85f, 1.12f}, {"hit_steel", 0.50f, 1.18f}, {}, {"knock", 0.50f, 0.70f}, {"hit_iron", 0.80f, 1.30f});
		Manner(s, {8.5f, 1.8f, {0.f, 4.f, -3.f}, {14.f, 0.f, 0.f}, 1}, {5.f, -10.f, 0.f});         // leans on it
		Trials(s, "Check four attackers on the braced point in one fight without being hurt", 4, "Change of Guard", {"Long reach", "The point catches them 90 cm sooner", ModEffect::Sign, 300.f}, {"Second watch", "Every third check gives an echo charge", ModEffect::SignCharge, 3.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::TenNails);
		s.sign.press = NailPress; s.sign.tick = NailTick; s.sign.swing = NailSwing; s.sign.hit = NailHit;
		s.look = NailLook;
		Light(s, {3.2f, 2.0f, 1.4f}, 0.90f, 0.08f, Shed::Sparks, {4.8f, 2.2f, 0.9f});
		Sounds(s, {"hit_iron", 0.70f, 1.62f}, {"kick", 0.60f, 1.10f}, {"clack", 0.20f, 1.90f}, {"clack", 0.55f, 0.80f}, {"finish_iron", 0.85f, 1.15f});
		Manner(s, {5.5f, 0.9f, {9.f, -7.f, 3.f}, {0.f, -30.f, 40.f}, 2}, {6.f, -26.f, 0.f});       // knocks the nails together
		Trials(s, "Land the fifth punch five times in one fight without being hurt", 5, "Full House", {"Clinched", "The fifth punch staggers for two seconds", ModEffect::Sign, 2.f}, {"Knuckled under", "The fifth punch gives back 14 guard", ModEffect::SignGuard, 14.f});
	}
}
} // namespace ab
