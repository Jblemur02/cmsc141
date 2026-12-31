// Three weapons in full, as examples of how it is done: a swing that is turned round, a takedown that tells something,
// and a run that is saved up for the first cut. Each has its hooks, its look, its accent, and one has a trial of its own.
#include "Arms.h"

namespace ab
{
namespace
{
// ---- Pendulum: reverse a missed downward swing into an upward launch ----

bool Falls(const Move& m) { return m.clip == Clip::HeavyDown || m.clip == Clip::Overhead || m.clip == Clip::SlashDown || m.clip == Clip::Plunge; }
/** The head went past everybody. For half a second it still carries the whole blow. */
void PendulumMiss(MeleeCall& c)
{
	const Move* m = c.Ren().mv;
	if (!m || !Falls(*m) || m->strikes.empty()) { return; }
	c.Mem().value = m->strikes.back().damage * c.power;
	c.Arm(0.50f);
}
/** Either attack turns it round. Whatever else he does lets the head come to rest. */
bool PendulumPress(MeleeCall& c)
{
	if (!c.Armed() || (c.button != Button::Light && c.button != Button::Heavy)) { return false; }
	Move up = c.def.light[1];
	up.id = "pendulum_up"; up.clip = Clip::SlashUp; up.total = 0.78f; up.chainAt = 0.46f; up.cancelAt = 0.40f; up.lunge = 170.f;
	up.strikes = {ArcOf(0.15f, 0.29f, 40.f, -40.f, 330.f * c.Mod(1.f), std::max(c.Mem().value * 0.8f, 30.f), 38.f, SF_Heavy | SF_Launch, 40.f)};
	c.GoOff(c.Ren().pos + YawDir(c.Ren().yaw) * 90.f + Vec3(0.f, 0.f, 90.f));
	return c.Swing(up, true);
}
void PendulumHit(MeleeCall& c) { if (c.Ren().mv && c.Ren().mv->id == std::string_view("pendulum_up") && c.foe->kind != Foe::Dummy && !c.turned) { c.Trial(++c.Mem().row); } }
void PendulumLook(Forge& f)
{
	f.Pole(-48.f, 34.f, 2.1f, 3);
	f.Grip(-12.f, 12.f, 2.4f);
	f.Head(HeadKind::Crescent, -62.f, 15.f, -1.f);
	f.Chain({34.f, 0.f, 0.f}, {f.Reach() - 26.f, -4.f, 0.f}, 7.f, 4.2f);
	f.Dish(f.trim, f.Reach() - 12.f, -4.f, 15.f, 5.5f);
	f.Hoop(f.metal, f.Reach() - 12.f, -4.f, 15.5f, 1.3f);
	f.Spike(f.metal, {f.Reach() - 12.f, 10.f, 0.f}, {f.Reach() - 12.f, 24.f, 0.f}, 2.4f);
}

// ---- Seal Cutter: a silent takedown reveals which nearby guard carries the key ----

/** The captain of a post carries its key. Where nobody holds that rank it is whoever leads them. */
Fighter* Carrier(SignCall& c, const Fighter& near)
{
	Fighter* best = nullptr;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.id == near.id || f.IsBoss() || f.encounter != near.encounter || Dist(f.pos, near.pos) > 6000.f || !(f.role == Role::Captain || f.elite)) { continue; }
		if (!best || (f.role == Role::Captain && best->role != Role::Captain)) { best = &f; }
	}
	return best;
}
/** The seal in the pommel warms up behind somebody who knows. */
void SealTick(MeleeCall& c)
{
	const Fighter* f = c.in.crouched ? c.Nearest(c.Ren().pos, 260.f, [](const Fighter& g) { return !g.aware; }) : nullptr;
	const Fighter* who = f && c.duel.Unaware(*f) ? Carrier(c, *f) : nullptr;
	if (who && who->reveal <= 0.f) { c.Arm(0.25f); }
}
void SealKill(MeleeCall& c)
{
	Fighter* who = c.way != Way::None && !c.heard ? Carrier(c, *c.foe) : nullptr;
	if (!who) { return; }
	const bool known = who->reveal > 0.f;
	c.Reveal(*who, c.Mod(25.f));
	if (known) { return; }
	c.GoOff(c.foe->pos, c.foe);
	// A thread of light leaves the body in his direction.
	const Vec3 way = Norm(Flat(who->pos - c.foe->pos), YawDir(c.Ren().yaw));
	c.Line(c.foe->pos + way * 60.f, c.foe->pos + way * std::min(420.f, Dist2D(who->pos, c.foe->pos)), 14.f, 7.f);
	if (who->role == Role::Captain) { c.Trial(++c.Mem().kept); }
}
void SealLook(Forge& f)
{
	f.Grip(-7.f, 6.f, 1.3f);
	f.Guard(GuardKind::Square, 6.5f, 3.6f);
	f.metal = Mat::Steel;
	Edge e; e.from = 6.f; e.length = 40.f; e.wide = 2.1f; e.end = 1.8f; e.tip = Tip::Notch;
	f.Blade(e);
	// The stamp, with its cord and the wax still on it.
	f.Head(HeadKind::Block, -10.f, 4.6f);
	f.Dish(Mat::RobeRed, -14.f, 0.f, 4.8f, 1.6f);
	f.Tassel(-8.f, 15.f, Mat::ClothRed);
}

// ---- Millrace: move with a current to spin the blade before the opening hit ----

/** Eight paces through water set the wheels going, or sixteen along a street that runs with rain. A river that says where it flows gives twice as much to whoever goes with it. */
void MillraceTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	const Vec3 step = Flat(c.Ren().pos - m.at);
	const float went = Len2D(step);
	m.at = c.Ren().pos;
	if (went > 0.5f && went < 120.f && c.Ren().act != Act::Attack)
	{
		WorldThing flow;
		const bool with = c.Ask("current", c.Ren().pos, 150.f, flow) && Dot(Norm(step), flow.dir) > 0.3f;
		const float share = with ? 2.f : c.Water() ? 1.f : c.Rain() ? 0.5f : 0.f;
		m.value += went * share / 480.f;
		if (share > 0.f) { m.clock[0] = 1.2f; }
	}
	if (m.clock[0] <= 0.f) { m.value = 0.f; }
	if (m.value >= 1.f) { m.value = 1.f; c.Arm(6.f); }
}
/** The wheels are still turning when they arrive: the first cut bites three times and does not let go. */
void MillraceSwing(MeleeCall& c)
{
	if (!c.Armed() || c.plunge || c.move->strikes.empty() || c.move->strikes[0].shape == Shape::Shot) { return; }
	Move& m = *c.move;
	m.strikes[0].push = 20.f;
	const Strike first = m.strikes[0];
	const float longer = 0.22f;
	m.strikes.resize(1);
	for (int i = 0; i < 2; ++i)
	{
		Strike s = first;
		s.t0 = first.t1 + 0.03f + 0.11f * static_cast<float>(i); s.t1 = s.t0 + 0.08f; s.damage *= 1.6f; s.guard *= 1.8f; s.push = i ? 200.f : 20.f;
		if (i == 0) { std::swap(s.a0, s.a1); }
		m.strikes.push_back(s);
	}
	m.id = "millrace_roll"; m.total += longer; m.chainAt += longer; m.cancelAt += longer; m.lunge += 90.f;
	c.Mem().value = 0.f;
	c.GoOff(c.Ren().pos + YawDir(c.Ren().yaw) * 110.f + Vec3(0.f, 0.f, 110.f), c.foe);
}
/** Whatever turns climbs over the edge of a shield. */
void MillraceStrike(MeleeCall& c) { const Hero& h = c.Ren(); if (h.act == Act::Attack && h.mv && std::string(h.mv->id) == "millrace_roll") { c.bare = true; } }
void MillraceLook(Forge& f)
{
	const float x = 19.f, r = 15.f;
	f.Grip(-4.f, 5.f, 1.4f);
	f.Hoop(f.metal, x, 0.f, r, 1.2f);
	f.Dish(f.trim, x, 0.f, 4.5f, 2.2f);
	f.Teeth(f.metal, x, 0.f, r + 0.8f, 8, 5.2f, 16.f);
	// Spokes, and paddles of wood between them.
	for (int i = 0; i < 4; ++i) { f.Place([r](Forge& p) { p.Spike(p.metal, {0.f, 0.f, 0.f}, {r, 0.f, 0.f}, 0.9f); p.Flat(p.wood, {{r * 0.45f, 0.8f}, {r - 1.f, 0.8f}, {r - 1.f, 5.f}, {r * 0.45f, 3.f}}, 0.6f); }, x, 0.f, 90.f * static_cast<float>(i) + 20.f); }
}
} // namespace

void ArmsExamples(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::Pendulum);
		s.sign.miss = PendulumMiss; s.sign.press = PendulumPress; s.sign.hit = PendulumHit;
		s.look = PendulumLook;
		s.accent.own = true;
		s.accent.trail = {3.6f, 3.0f, 1.5f}; s.accent.broad = 0.62f; s.accent.linger = 0.24f; s.accent.shed = Shed::Glints;
		s.accent.impact[0] = {"hit_iron", 0.9f, 0.86f}; s.accent.impact[1] = {"bell", 0.30f, 0.62f}; s.accent.impact[2] = {"clack", 0.25f, 0.80f};
		s.accent.ready = {"clack", 0.60f, 1.50f}; s.accent.off = {"swing_heavy", 0.90f, 1.30f};
		s.accent.habit = {6.f, 2.6f, {0.f, 0.f, 0.f}, {0.f, 13.f, 0.f}, 2};
		s.accent.windup = {7.f, -9.f, 0.f};
		s.trial.text = "Launch four foes with the returning swing in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "Quarter Past";
		s.trial.mods[0] = {"Longer chain", "The returning swing reaches 25% further", ModEffect::Sign, 1.25f};
		s.trial.mods[1] = {"Escapement", "The returning swing gives back 12 guard", ModEffect::SignGuard, 12.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::SealCutter);
		s.sign.tick = SealTick; s.sign.kill = SealKill; s.sign.keep = true;
		s.look = SealLook;
		s.accent.own = true;
		s.accent.trail = {3.4f, 1.1f, 0.8f}; s.accent.broad = 0.80f; s.accent.linger = 0.11f;
		s.accent.impact[0] = {"hit_steel", 0.75f, 1.26f}; s.accent.impact[1] = {"hit_wax", 0.40f, 1.15f}; s.accent.impact[2] = {"hit_paper", 0.30f, 1.20f};
		s.accent.ready = {"knock", 0.35f, 1.60f}; s.accent.off = {"latch", 0.70f, 1.25f};
		s.accent.glow = {5.4f, 1.5f, 0.9f};
		s.accent.habit = {8.f, 0.9f, {4.f, -3.f, 7.f}, {10.f, 0.f, 180.f}, 1};
		s.accent.windup = {-4.f, -14.f, 0.f};
		s.trial.text = "Find three key bearers by a silent takedown"; s.trial.goal = 3; s.trial.finisher = "Broken Seal";
		s.trial.mods[0] = {"Clear impression", "Whoever carries the key stays in sight for 60 seconds", ModEffect::Sign, 60.f};
	}
	{
		// Its trial and its modifiers are the family's.
		ArmSheet& s = b.Of(Weapon::Millrace);
		s.sign.tick = MillraceTick; s.sign.swing = MillraceSwing; s.sign.strike = MillraceStrike; s.sign.asks = "current";
		s.look = MillraceLook;
		s.accent.own = true;
		s.accent.trail = {0.8f, 2.4f, 3.3f}; s.accent.broad = 0.95f; s.accent.linger = 0.20f; s.accent.shed = Shed::Drops;
		s.accent.impact[0] = {"hit_steel", 0.80f, 0.86f}; s.accent.impact[1] = {"hit_water", 0.45f, 1.10f}; s.accent.impact[2] = {"clack", 0.22f, 1.35f};
		s.accent.ready = {"splash", 0.45f, 1.45f}; s.accent.off = {"wave", 0.50f, 1.35f};
		s.accent.habit = {5.f, 1.6f, {3.f, 0.f, 3.f}, {0.f, 0.f, 90.f}, 1};
		s.accent.windup = {0.f, -18.f, 4.f};
	}
}
} // namespace ab
