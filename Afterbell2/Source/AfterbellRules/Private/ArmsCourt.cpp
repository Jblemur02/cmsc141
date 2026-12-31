// The Hanging Court: a ribbon that steers a fall, a hook on a tether, a fan for dust, a staff for narrow beams, a pike that springs
// back and a hammer that is heard one floor down.
#include "ArmsFirst.h"

namespace ab
{
namespace
{
/** These three live from the falling cut, so whoever carries one can make it. Without Rainfall it is only a part of one. */
bool Falling(MeleeCall& c)
{
	if (c.button != Button::Heavy || !c.in.airborne) { return false; }
	const bool lent = c.Fall();
	c.Mem().count = lent ? 1 : 0;
	return lent;
}
void Lent(MeleeCall& c, float part) { if (c.plunge && c.Mem().count == 1) { c.power *= part; } }

// ---- Kite Tail: a falling attack redirects once toward a ledge within reach ----

/** The nearest higher ground that way, from two paces on to seven. */
bool Ledge(const SignCall& c, const Vec3& way, Vec3& out)
{
	const Hero& h = c.Ren();
	const float here = c.Floor(h.pos + Vec3(0.f, 0.f, 30.f), 1600.f);
	for (float d = 140.f; d <= 720.f; d += 40.f)
	{
		const Vec3 p = h.pos + way * d;
		const float g = c.Floor(p + Vec3(0.f, 0.f, 120.f), 1600.f);
		if (g < -1e8f || g < here + 60.f || g > h.pos.z + 40.f || c.Trace(h.pos + Vec3(0.f, 0.f, 90.f), p + Vec3(0.f, 0.f, 90.f)).hit) { continue; }
		out = p + way * 40.f; out.z = g;
		return true;
	}
	return false;
}
/** Once in a fall the wind takes the ribbon. The stick says where to: a ledge before a foe, and a foe before nothing. */
void KiteFall(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	Hero& h = c.Ren();
	if (m.step == 0)
	{
		const Fighter* f = c.duel.Find(c.in.lock);
		const bool stick = Len2D(c.in.move) > 0.4f;
		if (!stick && !(f && f->Alive() && Dist2D(f->pos, h.pos) > 150.f)) { return; }
		const Vec3 way = stick ? Norm(Flat(c.in.move)) : Norm(Flat(f->pos - h.pos));
		const float reach = Pick(c, 1, 760.f);
		if (!Ledge(c, way, m.at))
		{
			const Fighter* g = nullptr;
			float best = reach;
			for (const Fighter& k : c.duel.foes) { const Vec3 to = Flat(k.pos - h.pos); if (k.Alive() && k.act != Act::Dormant && Dot(Norm(to), way) > 0.75f && Len2D(to) < best && c.Seen(k)) { best = Len2D(to); g = &k; } }
			if (!g) { return; }
			m.at = g->pos - Norm(Flat(g->pos - h.pos)) * (g->radius + h.radius + 10.f);
			m.foe = g->id;
		}
		else { m.foe = -1; }
		m.step = 1; m.clock[0] = 0.65f;
		c.GoOff(h.pos + Vec3(0.f, 0.f, 100.f), c.duel.Find(m.foe));
	}
	if (m.step != 1) { return; }
	const Vec3 to = Flat(m.at - h.pos);
	if (Len2D(to) < 45.f || m.clock[0] <= 0.f) { m.step = 2; h.push.x = h.push.y = 0.f; return; }
	c.Steer(to, std::min(1700.f, 500.f + Len2D(to) * 5.f));
	h.push.z = 60.f;                          // it hangs in the air while the ribbon pulls
}
void KiteCut(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.plunge) { return; }
	if (m.step > 0 && c.hits > 0 && m.foe >= 0) { TrialRow(c, c.foe); }
	m.step = 0;
}
void KiteSwing(MeleeCall& c) { Lent(c, 0.8f); }
/** What floats in does not fall so hard. */
void KiteStrike(MeleeCall& c) { if (c.plunge && c.Mem().step > 0) { c.blow->damage *= 0.75f; } }
bool KitePress(MeleeCall& c) { if (c.button == Button::Heavy && c.in.airborne) { c.Mem().step = 0; } return Falling(c); }
/** In the air the ribbon already pulls. */
void KiteTick(MeleeCall& c) { Gleam(c, c.in.airborne && !c.in.traversing && !c.in.mounted && c.Mem().step == 0 && c.Ren().act != Act::Attack && c.Floor(c.Ren().pos + Vec3(0.f, 0.f, 20.f), 70.f) < -1e8f); }
void KiteLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-10.f, 7.f, 1.4f);
	f.Guard(GuardKind::Ring, 9.f, 4.f);
	// A narrow blade that is already half a ribbon, and a tail with bows in it.
	std::vector<Vec2> top, low;
	for (int i = 0; i <= 26; ++i) { const float u = static_cast<float>(i) / 26.f, x = Lerp(12.f, r, u), y = 9.f * std::sin(u * kPi * 2.6f) * (0.35f + 0.65f * u), w = 2.4f * (1.f - 0.65f * u); top.push_back({x, y + w}); low.push_back({x, y - w}); }
	for (size_t k = low.size(); k-- > 0;) { top.push_back(low[k]); }
	f.metal = Mat::Gold;
	f.Flat(f.metal, top, 0.4f);
	for (int i = 0; i < 4; ++i)
	{
		const float x = 40.f + 24.f * static_cast<float>(i), u = (x - 12.f) / (r - 12.f), y = 9.f * std::sin(u * kPi * 2.6f) * (0.35f + 0.65f * u);
		f.Flat(i % 2 ? Mat::ClothTeal : Mat::RobeRed, {{x, y}, {x - 6.f, y + 8.f}, {x + 6.f, y + 8.f}, {x, y}, {x + 6.f, y - 8.f}, {x - 6.f, y - 8.f}}, 0.35f);
	}
	f.Streamer(-9.f, -1.f, 34.f, 3.f, Mat::ClothTeal);
}

// ---- Winch Key: a turning strike operates a distant marked crank through a tether ----

void WinchTick(MeleeCall& c)
{
	const Hero& h = c.Ren();
	const bool ready = h.act == Act::Charge && !c.in.airborne && c.Mem().clock[0] <= 0.f;
	const Fighter* f = ready ? c.Nearest(h.pos, 320.f, [](const Fighter& g) { return g.act == Act::Attack; }) : nullptr;
	WorldThing t;
	Gleam(c, f || (ready && c.Ask("crank", h.pos + YawDir(h.yaw) * 700.f, 900.f, t)));
}
/** The plain heavy goes all the way round him, with the hook let out on its line. */
void WinchSwing(MeleeCall& c)
{
	if (!c.heavy || c.finisher || c.plunge || c.mounted) { return; }
	Move& m = *c.move;
	Strike s = m.strikes.back();
	const float t0 = m.strikes.front().t0;
	s.shape = Shape::Arc; s.t0 = t0 - 0.04f; s.t1 = t0 + 0.16f; s.a0 = 175.f; s.a1 = -175.f; s.reach = 285.f * Pick(c, 1, 1.f); s.inner = 0.f; s.z0 = 0.f; s.z1 = 220.f;
	m.id = "winch_turn"; m.clip = Clip::Spin; m.total += 0.08f;
	m.strikes = {s};
	c.Mem().foe = -1;
}
void WinchStrike(MeleeCall& c) { if (In(c, "winch_turn")) { c.Mem().foe = c.foe->act == Act::Attack ? c.foe->id : -1; } }
/** Whose weapon is out loses it: the line winds round the shaft, and Ren goes on turning. */
void WinchHit(MeleeCall& c)
{
	if (!In(c, "winch_turn") || c.killed || c.Mem().foe != c.foe->id) { return; }
	if (!Took(*c.foe, c.Disarm(*c.foe, 3.f))) { return; }
	c.Slow(*c.foe, 1.5f);
	c.Tell(Ev::Chain, c.Ren().pos + Vec3(0.f, 0.f, 110.f), c.foe->pos + Vec3(0.f, 0.f, 110.f), c.foe->id, 1);
	c.GoOff(c.at, c.foe); TrialRow(c, c.foe);
}
void WinchCut(MeleeCall& c)
{
	WorldThing t;
	if (!In(c, "winch_turn") || !c.Ask("crank", c.Ren().pos + c.dir * 700.f, 900.f, t) || !c.Use(t, c.dir)) { return; }
	c.Line(c.Ren().pos + c.dir * 60.f, t.pos, 6.f, 0.8f);
	c.GoOff(t.pos);
}
void WinchLook(Forge& f)
{
	const float r = f.Reach();
	f.metal = Mat::Steel;
	// The handle of a winch, bent twice, and a hook where the lock would be.
	f.b.Tube(f.wood, {-9.f, 0.f, 0.f}, {8.f, 0.f, 0.f}, 1.9f, 1.9f, 10, false, true);
	f.b.Tube(f.trim, {8.f, 1.f, 0.f}, {8.f, -15.f, 0.f}, 1.5f, 1.5f, 9, false, true);
	f.b.Tube(f.trim, {8.f, -14.f, 0.f}, {26.f, -14.f, 0.f}, 1.5f, 1.5f, 9, false, true);
	Edge e; e.from = 24.f; e.length = r - 40.f; e.wide = 2.2f; e.end = 1.9f; e.side = -13.f; e.tip = Tip::Square;
	f.Blade(e);
	f.Place([](Forge& p) { p.Head(HeadKind::Hook, 0.f, 28.f); }, r - 18.f, -13.f, 0.f);
	f.Dish(f.trim, 26.f, -14.f, 6.5f, 2.5f);
	f.Teeth(f.trim, 26.f, -14.f, 6.5f, 8, 3.f);
	f.Rope({26.f, -20.f, 0.f}, {r - 22.f, -16.f, 0.f}, 9.f, 0.6f, Mat::Rope);
}

// ---- Crown of Dust: a low gust exposes pressure plates beneath loose debris ----

void DustTick(MeleeCall& c) { const Hero& h = c.Ren(); Gleam(c, c.Mem().clock[0] <= 0.f && !c.in.airborne && (h.act == Act::Charge || c.in.crouched)); }
void DustSwing(MeleeCall& c) { c.Mem().step = c.heavy && !c.plunge && !c.mounted && !c.finisher && (c.held >= 0.30f || c.in.crouched) ? 1 : 0; }
/** Held back a little, or from a crouch, the heavy stroke goes along the ground. Dust flies into eyes, and what lay under it can be seen. */
void DustCut(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.step != 1) { return; }
	m.step = 0;
	const Vec3 from = c.Ren().pos;
	WorldThing t;
	if (c.Ask("plate", from + c.dir * 300.f, 380.f, t) && c.Use(t, c.dir)) { c.GoOff(t.pos); }
	if (m.clock[0] > 0.f) { return; }
	m.clock[0] = 4.f;
	c.Play("gather", from + c.dir * 120.f, 0.8f);
	for (int i = 0; i < 3; ++i) { c.Patch(from + c.dir * (170.f + 150.f * static_cast<float>(i)), 60.f + 30.f * static_cast<float>(i), 0.8f + 0.2f * static_cast<float>(i)); }
	Fighter* first = nullptr;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || Gap(c, f) > 560.f || OffAim(c, f.pos) > 42.f) { continue; }
		const bool veiled = f.hidden && f.reveal <= 0.5f;
		if (veiled) { c.Reveal(f, 7.f); }
		const bool blind = c.Daze(f, Pick(c, 1, 2.2f));
		if (blind) { c.Slow(f, 2.2f); }
		if (Took(f, blind) || veiled) { first = first ? first : &f; TrialRow(c, &f); }
	}
	if (first) { c.GoOff(first->pos + Vec3(0.f, 0.f, 60.f), first); }
}
void DustLook(Forge& f)
{
	const float r = f.Reach();
	// Half open, and the rim is a crown: six tall points with a jewel on each and nothing between them.
	std::vector<Vec2> o{{3.f, -2.5f}};
	for (int i = 0; i <= 10; ++i) { const float a = (-50.f + 10.f * static_cast<float>(i)) * kDeg, d = (i % 2 ? 0.52f : 1.f) * (r + 7.f); o.push_back({3.f + std::cos(a) * d, std::sin(a) * d}); }
	o.push_back({3.f, 2.5f});
	f.Flat(Mat::Sand, o, 0.35f);
	for (int i = 0; i < 6; ++i) { const float a = (-50.f + 20.f * static_cast<float>(i)) * kDeg; f.b.Tube(Mat::Gold, {1.f, 0.f, 0.f}, {3.f + std::cos(a) * (r + 6.f), std::sin(a) * (r + 6.f), 0.f}, 1.2f, 0.7f, 7, false, true); f.Knob(i % 2 ? Mat::Gold : Mat::PorcelainBlue, {3.f + std::cos(a) * (r + 7.f), std::sin(a) * (r + 7.f), 0.f}, 2.2f); }
	f.Knob(f.trim, {1.f, 0.f, 0.f}, 3.f);
	f.Tassel(-1.f, 15.f, Mat::ClothTeal);
}

// ---- Archwalker: a balanced guard lets Ren turn and counter on a narrow beam ----

bool Narrow(const SignCall& c) { return (c.Under() & (ST_Beam | ST_Wire)) != 0; }
/** Standing still behind the staff he feels the ground with his feet. On a beam that takes no time at all. */
void ArchTick(MeleeCall& c)
{
	Hero& h = c.Ren();
	SignMemory& m = c.Mem();
	if (h.act != Act::Guard || Len2D(c.in.move) > 0.2f || c.in.mounted || c.in.airborne) { m.value = 0.f; return; }
	m.value += c.dt;
	if (m.value < 0.30f && !Narrow(c)) { return; }
	if (m.clock[0] <= 0.f) { c.Arm(0.25f); }
	// Whoever comes from behind finds him turned round.
	const Fighter* f = c.Nearest(h.pos, 360.f, [](const Fighter& g) { return SignCall::Winding(g) && g.t > g.mv->FirstHit() - 0.22f; });
	if (!f || OffAim(c, f->pos) < 60.f) { return; }
	h.yaw = DirYaw(f->pos - h.pos);
	c.GuardFor(0.35f);
	m.foe = f->id; m.clock[1] = 0.6f;
	c.Play("whirl", h.pos + Vec3(0.f, 0.f, 120.f), 1.4f);
}
bool ArchBlock(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.value < 0.30f && !Narrow(c) && m.clock[1] <= 0.f) { return false; }
	c.blow->push = 0.f;                       // nothing takes him off a beam
	m.clock[0] = Pick(c, 1, 0.9f); m.foe = c.foe ? c.foe->id : -1;
	c.Arm(m.clock[0]);
	return false;
}
/** One end has just stopped a blow. The other is already on its way round. */
bool ArchPress(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if ((c.button != Button::Light && c.button != Button::Heavy) || m.clock[0] <= 0.f || c.in.airborne || c.in.mounted || !CanBegin(c)) { return false; }
	Move t = c.def.light[2];
	t.id = "arch_turn"; t.clip = Clip::Spin; t.total = 0.66f; t.chainAt = 0.44f; t.cancelAt = 0.40f; t.lunge = 0.f;
	const float bite = c.def.light[2].strikes[0].damage;
	t.strikes = {ArcOf(0.12f, 0.24f, -150.f, 40.f, 300.f, bite * 0.85f, 16.f, SF_None, 120.f), ArcOf(0.24f, 0.36f, 40.f, 230.f, 300.f, bite * 0.85f, 16.f, SF_None, 260.f)};
	if (!c.Swing(t, false)) { return false; }
	m.clock[0] = 0.f;
	const Fighter* f = c.duel.Find(m.foe);
	c.GoOff(c.Ren().pos + Vec3(0.f, 0.f, 120.f), f); TrialRow(c, f);
	return true;
}
void ArchLook(Forge& f)
{
	const float r = f.Reach();
	// A pole for a rope walker: long, light, and with a weight at each end that is a little arch.
	f.Pole(-r + 12.f, r - 12.f, 1.6f, 5);
	for (const float d : {-1.f, 1.f})
	{
		std::vector<Vec2> o;
		const float x = d * (r - 13.f);
		for (int i = 0; i <= 12; ++i) { const float a = kPi * static_cast<float>(i) / 12.f; o.push_back({x + d * std::sin(a) * 15.f, std::cos(a) * 15.f}); }
		for (int i = 12; i >= 0; --i) { const float a = kPi * static_cast<float>(i) / 12.f; o.push_back({x + d * std::sin(a) * 9.5f, std::cos(a) * 9.5f}); }
		f.Flat(f.back, o, 1.8f);
		f.b.Tube(f.back, {x, -13.f, 0.f}, {x, 13.f, 0.f}, 1.5f, 1.5f, 8, false, true);      // the springers
		f.Knob(f.trim, {x, 0.f, 0.f}, 3.4f);
	}
	f.Bands(-12.f, 12.f, 4, 2.4f, f.wrap);
	f.Streamer(-r + 26.f, -1.f, 16.f, 2.6f, Mat::ClothTeal);
	f.Streamer(r - 26.f, -1.f, 16.f, 2.6f, Mat::ClothTeal);
}

// ---- Sky Measure: an aerial thrust plants the tip and springs Ren safely backward ----

bool SkyPress(MeleeCall& c) { return Falling(c); }
void SkyTick(MeleeCall& c) { Gleam(c, c.in.airborne && !c.in.traversing && !c.in.mounted && (c.Ren().act == Act::Free || c.Ren().act == Act::Charge) && c.Floor(c.Ren().pos + Vec3(0.f, 0.f, 20.f), 70.f) < -1e8f); }
/** The shaft bends, and then it does not want to be bent any more. Whoever leans against it with the stick stays where he is. */
void SkyCut(MeleeCall& c)
{
	if (!c.plunge || Dot(Flat(c.in.move), c.dir) > 0.5f || !c.Step(c.Ren().pos - c.dir * Pick(c, 1, 430.f), 0.42f, 120.f)) { return; }
	c.Grace(0.48f);
	c.Mem().clock[0] = 1.3f;
	c.Play("string_deep", c.at, 1.1f);
	c.GoOff(c.Ren().pos + c.dir * 70.f, c.hits > 0 ? c.foe : nullptr);
	if (c.hits > 0) { TrialRow(c, c.foe); }
}
/** With all of that between them, the first thrust afterwards measures the whole distance back. */
void SkySwing(MeleeCall& c)
{
	Lent(c, 0.8f);
	if (c.Mem().clock[0] <= 0.f || c.plunge || c.mounted || c.heavy) { return; }
	c.Mem().clock[0] = 0.f;
	c.move->id = "sky_return"; c.move->lunge += 260.f; c.power *= 1.5f;
	for (Strike& s : c.move->strikes) { if (s.shape == Shape::Thrust) { s.reach *= 1.15f; } }
}
void SkyLook(Forge& f)
{
	const float r = f.Reach();
	// Longer than anybody needs, with a mark at every span and a blue pennant for the wind.
	f.b.Tube(f.wood, {-104.f, 0.f, 0.f}, {r - 26.f, 0.f, 0.f}, 2.1f, 1.3f, 10, false, true);
	for (int i = 0; i < 9; ++i) { const float x = -84.f + 23.f * static_cast<float>(i); f.Flat(i % 3 ? f.trim : Mat::Gold, {{x, -3.4f}, {x + 2.f, -3.4f}, {x + 2.f, i % 3 ? 3.4f : 8.f}, {x, i % 3 ? 3.4f : 8.f}}, 2.4f); }
	f.metal = Mat::Steel;
	f.Flat(f.metal, {{r - 28.f, -1.8f}, {r - 16.f, -3.4f}, {r + 4.f, 0.f}, {r - 16.f, 3.4f}, {r - 28.f, 1.8f}}, 1.1f);
	f.Dish(f.trim, r - 34.f, 0.f, 6.5f, 1.8f, 1.6f);
	f.Flat(Mat::ClothTeal, {{r - 42.f, -1.5f}, {r - 70.f, -1.5f}, {r - 88.f, -14.f}, {r - 66.f, -11.f}, {r - 54.f, -20.f}, {r - 46.f, -10.f}}, 0.3f);
	f.Knob(f.trim, {-106.f, 0.f, 0.f}, 3.6f);
}

// ---- Falling Seal: a plunge lands a second pulse on the floor immediately below ----

bool SealPress(MeleeCall& c) { return Falling(c); }
void SealSwing(MeleeCall& c) { Lent(c, 0.45f); }
void SealFall(MeleeCall& c) { c.Arm(0.25f); }
/** Through the boards and on to whoever is down there. Where there is only earth, the earth gives it back. */
void SealCut(MeleeCall& c)
{
	if (!c.plunge) { return; }
	const Vec3 here = c.Ren().pos;
	const float below = c.Floor(here - Vec3(0.f, 0.f, 60.f), 700.f);
	const bool storey = below > -1e8f && below < here.z - 120.f;
	const Vec3 at = storey ? Vec3(here.x, here.y, below) : here;
	const float wide = Pick(c, 1, 300.f), bite = c.def.plunge.strikes.empty() ? 30.f : c.def.plunge.strikes.back().damage;
	c.Ring(at, nullptr, storey ? 0.18f : 0.5f, wide, bite * (storey ? 0.8f : 0.22f) * (c.Mem().count == 1 ? 0.7f : 1.f), storey ? 26.f : 4.f, "falling");
	GroundMark& m = c.Patch(here, wide * 0.5f, 1.1f);
	m.shines = true;
	const Fighter* f = c.Nearest(at, wide);
	c.GoOff(at + Vec3(0.f, 0.f, 20.f), f);
	if (f) { TrialRow(c, f); }
}
void SealHammerLook(Forge& f)
{
	const float r = f.Reach();
	f.Pole(-46.f, r - 22.f, 2.3f, 3);
	// A stamp the size of a bucket, with its sign cut into the face, and a ring to hang it up by.
	f.Flat(f.back, {{r - 34.f, -13.f}, {r - 8.f, -13.f}, {r - 8.f, 13.f}, {r - 34.f, 13.f}}, 9.f);
	f.Flat(f.trim, {{r - 27.f, -20.f}, {r - 15.f, -20.f}, {r - 15.f, -13.f}, {r - 27.f, -13.f}}, 7.f);
	f.Flat(Mat::RobeRed, {{r - 30.f, 13.f}, {r - 12.f, 13.f}, {r - 10.f, 20.f}, {r - 32.f, 20.f}}, 8.f);
	for (int i = 0; i < 3; ++i) { const float x = r - 28.f + 6.5f * static_cast<float>(i); f.Flat(Mat::RobeRed, {{x, 20.f}, {x + 3.4f, 20.f}, {x + 3.4f, 24.f}, {x, 24.f}}, 6.f); }
	f.Hoop(f.trim, r - 2.f, 0.f, 7.5f, 1.4f);
	f.Tassel(-46.f, 20.f, Mat::RobeRed);
}
} // namespace

void ArmsCourt(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::KiteTail);
		s.sign.fall = KiteFall; s.sign.cut = KiteCut; s.sign.press = KitePress; s.sign.tick = KiteTick; s.sign.swing = KiteSwing; s.sign.strike = KiteStrike;
		s.look = KiteLook;
		Light(s, {1.4f, 3.0f, 3.0f}, 0.90f, 0.34f, Shed::Petals, {1.4f, 3.8f, 3.8f});
		Sounds(s, {"hit_wind", 0.80f, 1.55f}, {"hit_steel", 0.40f, 1.65f}, {}, {"hook", 0.35f, 1.50f}, {"swing_light", 0.90f, 1.40f});
		Manner(s, {5.f, 2.4f, {0.f, 5.f, 7.f}, {18.f, 22.f, 0.f}, 1}, {0.f, -25.f, 7.f});         // writes something in the air
		Trials(s, "Land six redirected falls on a foe in one fight without being hurt", 6, "Loose End", {"Long string", "The fall can be redirected 30% further", ModEffect::Sign, 990.f}, {"Updraught", "A redirected fall gives back 14 guard", ModEffect::SignGuard, 14.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::WinchKey);
		s.sign.tick = WinchTick; s.sign.swing = WinchSwing; s.sign.strike = WinchStrike; s.sign.hit = WinchHit; s.sign.cut = WinchCut; s.sign.asks = "crank";
		s.look = WinchLook;
		Light(s, {3.0f, 2.6f, 1.2f}, 0.40f, 0.17f, Shed::Glints, {4.2f, 3.6f, 1.2f});
		Sounds(s, {"hit_steel", 0.80f, 1.02f}, {"winding", 0.25f, 1.60f}, {}, {"winding", 0.45f, 1.80f}, {"clatter", 0.85f, 1.05f});
		Manner(s, {6.5f, 1.8f, {3.f, 0.f, 3.f}, {0.f, 0.f, 70.f}, 3}, {0.f, -28.f, 0.f});         // winds nothing in particular
		Trials(s, "Wind five weapons out of their hands in one fight without being hurt", 5, "Full Turn", {"Let out", "The turning strike reaches 25% further", ModEffect::Sign, 1.25f}, {"Ratchet", "Every third weapon taken gives an echo charge", ModEffect::SignCharge, 3.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::CrownOfDust);
		s.sign.tick = DustTick; s.sign.swing = DustSwing; s.sign.cut = DustCut; s.sign.asks = "plate";
		s.look = DustLook;
		Light(s, {3.4f, 2.8f, 1.6f}, 0.95f, 0.30f, Shed::Sand, {4.6f, 3.6f, 1.6f});
		Sounds(s, {"hit_wind", 0.75f, 0.85f}, {"hit_paper", 0.45f, 0.95f}, {}, {"gather", 0.45f, 1.40f}, {"gale", 0.70f, 1.20f});
		Manner(s, {6.f, 2.f, {2.f, -4.f, 6.f}, {20.f, 0.f, 30.f}, 2}, {-6.f, -12.f, -6.f});       // fans himself
		Trials(s, "Blow dust into eight pairs of eyes in one fight without being hurt", 8, "Bare Floor", {"Finer dust", "Dust in the eyes lasts 3.5 seconds", ModEffect::Sign, 3.5f}, {"Swept clean", "The gust gives back 14 guard", ModEffect::SignGuard, 14.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::Archwalker);
		s.sign.tick = ArchTick; s.sign.block = ArchBlock; s.sign.press = ArchPress;
		s.look = ArchLook;
		Light(s, {2.4f, 2.9f, 3.0f}, 0.20f, 0.20f, Shed::Glints, {2.8f, 3.8f, 4.0f});
		Sounds(s, {"hit_wood", 0.80f, 1.02f}, {"hit_porcelain", 0.40f, 0.90f}, {}, {"slip", 0.40f, 1.75f}, {"whirl", 0.80f, 1.20f});
		Manner(s, {8.f, 2.4f, {0.f, 7.f, 3.f}, {0.f, 0.f, 22.f}, 2}, {0.f, -8.f, 12.f});            // finds his balance, left and right
		Trials(s, "Turn and counter five blows in one fight without being hurt", 5, "Midspan", {"Sure foot", "The counter waits for 1.6 seconds", ModEffect::Sign, 1.6f}, {"Counterweight", "The counter gives back 14 guard", ModEffect::SignGuard, 14.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::SkyMeasure);
		s.sign.press = SkyPress; s.sign.tick = SkyTick; s.sign.cut = SkyCut; s.sign.swing = SkySwing;
		s.look = SkyLook;
		Light(s, {1.6f, 2.4f, 4.0f}, 0.16f, 0.14f, Shed::Glints, {1.8f, 3.0f, 5.4f});
		Sounds(s, {"hit_steel", 0.75f, 1.24f}, {"hit_string", 0.35f, 1.10f}, {}, {"string_pull", 0.40f, 1.40f}, {"string_deep", 0.90f, 0.75f});
		Manner(s, {9.f, 1.6f, {0.f, 0.f, 6.f}, {32.f, 0.f, 0.f}, 1}, {11.f, -5.f, 0.f});          // sights along it
		Trials(s, "Spring back from five falling thrusts in one fight without being hurt", 5, "One Span More", {"Whippy", "The spring carries him 35% further back", ModEffect::Sign, 580.f}, {"Plumb line", "The spring gives back 16 guard", ModEffect::SignGuard, 16.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::FallingSeal);
		s.sign.press = SealPress; s.sign.swing = SealSwing; s.sign.fall = SealFall; s.sign.cut = SealCut;
		s.look = SealHammerLook;
		Light(s, {4.0f, 1.2f, 1.0f}, 0.36f, 0.18f, Shed::Petals, {5.6f, 1.3f, 1.0f});
		Sounds(s, {"hit_iron", 0.95f, 0.70f}, {"hit_wax", 0.45f, 0.85f}, {}, {"cage", 0.40f, 1.40f}, {"ground", 0.95f, 0.70f});
		Manner(s, {8.f, 1.4f, {0.f, 0.f, -5.f}, {-20.f, 0.f, 0.f}, 2}, {13.f, -4.f, 0.f});        // stamps something, twice
		Trials(s, "Let the second pulse find a foe four times in one fight, unhurt", 4, "Countersigned", {"Wide margin", "The second pulse reaches 30% further", ModEffect::Sign, 390.f}, {"In triplicate", "Every third pulse gives an echo charge", ModEffect::SignCharge, 3.f});
	}
}
} // namespace ab
