// Drowned Harbor: a cutlass for shallow water, a pick with tar on it, a dart on a rope, claws, a lead on a line, a wet whip and a door
// that walks.
#include "ArmsFirst.h"

namespace ab
{
namespace
{
// ---- Rust Tide: a heavy cut through shallow water sprays the nearest archer ----

Fighter* Archer(const MeleeCall& c)
{
	Fighter* f = c.Nearest(c.Ren().pos, 1900.f, SignCall::Shoots);
	return f && c.Seen(*f) ? f : nullptr;
}
bool Shallow(const MeleeCall& c) { return Damp(c) && !c.in.airborne && !c.in.mounted; }
void TideTick(MeleeCall& c) { const Hero& h = c.Ren(); Gleam(c, Shallow(c) && (h.act == Act::Charge || (h.act == Act::Attack && h.combo >= 2 && !h.heavyMove)) && Archer(c)); }
/** The flat of the blade throws a sheet of water as far as a bow carries. Wet strings are slack and wet powder is mud. */
void TideCut(MeleeCall& c)
{
	Fighter* f = c.heavy && Shallow(c) ? Archer(c) : nullptr;
	if (!f) { return; }
	const Vec3 from = c.Ren().pos, way = Norm(Flat(f->pos - from), c.dir);
	c.Line(from + way * 90.f, from + way * std::min(520.f, Dist2D(f->pos, from)), 26.f, 3.5f);
	c.Play("splash", f->pos, 0.9f);
	c.Wet(*f, 8.f);
	c.Stagger(*f, 0.5f, 0.f);
	if (!Took(*f, c.Disarm(*f, Pick(c, 1, 3.f)))) { return; }
	c.Daze(*f, 1.2f);
	c.GoOff(f->pos + Vec3(0.f, 0.f, 130.f), f); TrialRow(c, f);
}
void TideLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-9.f, 7.f, 1.6f);
	f.Guard(GuardKind::Cup, 7.f, 8.f);
	f.metal = Mat::Bronze;
	// Eaten away along the edge, but there was plenty of it.
	Edge e; e.from = 9.f; e.length = r - 9.f; e.bend = 11.f; e.wide = 3.4f; e.end = 5.2f; e.belly = 1.2f; e.tip = Tip::Clip; e.teeth = 7; e.thick = 0.6f;
	f.Blade(e);
	f.Hoop(f.metal, r - 12.f, -11.f, 2.4f, 0.7f);
	f.Rope({-10.f, 0.f, 0.f}, {7.f, 8.f, 0.f}, 7.f, 0.8f);
}

// ---- Tar Heel: pin an enemy shield to the wet deck for a short opening ----

void HeelTick(MeleeCall& c) { const Hero& h = c.Ren(); const Fighter* f = h.act == Act::Charge && !c.in.airborne ? c.Nearest(h.pos, 260.f, SignCall::Shielded) : nullptr; Gleam(c, f && OffAim(c, f->pos) < 60.f); }
/** The point goes over the rim and down. In the wet the planks hold it, on dry stones it is out again at once. */
void HeelHit(MeleeCall& c)
{
	if (!c.heavy || c.plunge || c.killed || !SignCall::Shielded(*c.foe) || c.Mem().clock[0] > 0.f) { return; }
	const float held = Damp(c) ? Pick(c, 1, 1.9f) : 0.7f;
	c.Mem().clock[0] = held + 1.6f;
	c.Bare(*c.foe, held);
	if (SignCall::Movable(*c.foe)) { c.Pin(*c.foe, held); }
	const Vec3 at = c.foe->pos + Norm(Flat(c.Ren().pos - c.foe->pos)) * (c.foe->radius + 26.f);
	c.Patch(at, 44.f, held + 0.5f);
	c.GoOff(at, c.foe); TrialRow(c, c.foe);
}
void HeelLook(Forge& f)
{
	const float r = f.Reach();
	f.Pole(-44.f, r - 4.f, 2.2f, 3);
	// One long claw for the shield and a hoof to stamp with.
	f.metal = Mat::ArmorDark;
	f.Head(HeadKind::Pick, r - 6.f, 33.f);
	f.Head(HeadKind::Block, r - 7.f, 6.f);
	f.Flat(f.metal, {{r - 13.f, -5.f}, {r, -5.f}, {r + 3.f, -17.f}, {r - 5.f, -20.f}, {r - 14.f, -17.f}}, 2.4f);
	f.Knob(Mat::Ink, {r - 14.f, 27.f, 0.f}, 3.2f);
	f.Knob(Mat::Ink, {r - 10.f, 21.f, 0.f}, 2.6f);
	f.Bands(-30.f, -10.f, 3, 2.9f, Mat::Rope);
}

// ---- Harbor Rope: catch a departing skiff and draw Ren to its rail ----

constexpr float kCast = 1000.f;
void RopeTick(MeleeCall& c) { Gleam(c, c.Ren().act == Act::Charge && c.Ren().t > 0.35f && !c.in.airborne); }
/** A heavy that was wound up long enough is not swung but thrown, and the whole rope goes after it. */
void RopeSwing(MeleeCall& c)
{
	c.Mem().foe = -1;
	if (!c.heavy || c.finisher || c.plunge || c.mounted || c.held < 0.35f) { return; }
	Move& m = *c.move;
	const Strike was = m.strikes.back();
	m.id = "harbor_cast"; m.clip = Clip::Throw; m.lunge = 0.f; m.total = 0.90f; m.chainAt = 0.70f; m.cancelAt = 0.72f;
	m.strikes = {ThrustOf(0.24f, 0.38f, Pick(c, 1, kCast), 34.f, was.damage, was.guard, SF_Heavy, 0.f)};
	const Fighter* f = c.foe && c.foe->Alive() ? c.foe : c.duel.Find(c.duel.PickTarget(c.Ren().pos, c.Ren().yaw, kCast));
	if (f) { c.Mem().foe = f->id; c.Ren().yaw = DirYaw(f->pos - c.Ren().pos); }
}
/** One dart, one catch. */
void RopeStrike(MeleeCall& c) { if (In(c, "harbor_cast") && (c.hits > 0 || (c.Mem().foe >= 0 && c.Mem().foe != c.foe->id))) { c.spare = true; } }
/** A light foe comes to him. With anybody heavier he goes himself. */
void RopeHit(MeleeCall& c)
{
	if (!In(c, "harbor_cast") || c.killed) { return; }
	const float far_ = Gap(c, *c.foe);
	if (far_ < 90.f) { return; }
	const Vec3 way = Norm(Flat(c.foe->pos - c.Ren().pos), c.dir);
	bool came = false;
	if (c.foe->light && SignCall::Movable(*c.foe)) { came = c.Pull(*c.foe, 900.f); if (came) { c.Trip(*c.foe, 0.8f); } }
	else { came = c.Step(c.foe->pos - way * (c.foe->radius + c.Ren().radius + 60.f), 0.16f + far_ / 2600.f, 34.f); if (came) { c.GuardFor(0.5f); } }
	if (!came) { return; }
	c.Line(c.Ren().pos + way * 40.f, c.foe->pos, 8.f, 0.5f);
	c.GoOff(c.foe->pos + Vec3(0.f, 0.f, 100.f), c.foe); TrialRow(c, c.foe);
}
void RopeMiss(MeleeCall& c)
{
	if (!In(c, "harbor_cast")) { return; }
	WorldThing t;
	if (!c.Ask("skiff", c.Ren().pos + c.dir * 600.f, 700.f, t) || !c.Use(t, c.dir)) { return; }
	c.Step(t.pos, 0.55f, 60.f);
	c.GoOff(t.pos);
}
void RopeLook(Forge& f)
{
	const float r = f.Reach();
	f.Hoop(Mat::Rope, -8.f, -9.f, 9.f, 2.1f);
	f.Hoop(Mat::Rope, -4.f, -11.f, 7.5f, 1.8f);
	f.Grip(-3.f, 6.f, 1.5f);
	f.Rope({6.f, 0.f, 0.f}, {r - 38.f, -3.f, 0.f}, 11.f, 1.3f);
	// The dart is a boathook without its pole.
	f.b.Tube(f.metal, {r - 40.f, -3.f, 0.f}, {r - 22.f, -3.f, 0.f}, 2.f, 2.4f, 10, false, true);
	f.Spike(f.metal, {r - 22.f, -3.f, 0.f}, {r + 4.f, -3.f, 0.f}, 2.4f);
	f.Place([](Forge& p) { p.Head(HeadKind::Hook, 0.f, 17.f); }, r - 24.f, -2.f, 118.f);
	f.Hoop(f.trim, r - 40.f, -3.f, 3.f, 0.7f);
}

// ---- Crab Claws: hook an elite's raised guard open with a crossing chop ----

void ClawSwing(MeleeCall& c) { c.Mem().foe = -1; c.Mem().step = 0; }
void ClawTick(MeleeCall& c)
{
	const Fighter* f = c.Ren().act == Act::Charge && c.Mem().clock[0] <= 0.f && !c.in.airborne ? c.Nearest(c.Ren().pos, 260.f) : nullptr;
	Gleam(c, f && (f->elite || SignCall::Shielded(*f)));
}
/** The first axe hooks the guard from the left and the second from the right. Between them it comes open. */
void ClawHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.heavy || c.finisher || c.plunge || c.killed || m.clock[0] > 0.f || m.step == 1) { return; }
	if (m.foe != c.foe->id) { if (m.foe < 0) { m.foe = c.foe->id; } return; }
	m.step = 1;
	const bool grand = c.foe->elite || c.foe->IsBoss();
	if (!grand && !SignCall::Shielded(*c.foe)) { c.Disarm(*c.foe, 0.8f); return; }
	m.clock[0] = 1.8f;
	c.Bare(*c.foe, Pick(c, 1, 1.3f));
	// He cannot bring it back at once, whatever he had in mind.
	c.Stagger(*c.foe, 0.6f, 24.f);
	if (!c.foe->IsBoss() && c.foe->act == Act::Attack && SignCall::Winding(*c.foe)) { c.foe->t = std::max(0.f, c.foe->t - 0.35f); }
	c.GoOff(c.at, c.foe); TrialRow(c, c.foe);
}
void ClawLook(Forge& f)
{
	const float r = f.Reach();
	f.Pole(-20.f, r - 16.f, 1.9f, 1);
	f.Bands(-14.f, 8.f, 4, 2.6f, f.wrap);
	// A crab's pincer in iron: a big finger that bends in and a small one that meets it.
	f.metal = Mat::ArmorDark;
	f.Flat(Mat::RobeRed, {{r - 30.f, -4.f}, {r - 22.f, -11.f}, {r - 8.f, -13.f}, {r + 4.f, -6.f}, {r + 6.f, 3.f}, {r - 1.f, -1.f}, {r - 10.f, -3.f}, {r - 16.f, 3.f}}, 1.9f);
	f.Flat(f.metal, {{r - 30.f, 3.f}, {r - 16.f, 4.f}, {r - 13.f, 12.f}, {r - 4.f, 18.f}, {r + 4.f, 15.f}, {r - 3.f, 25.f}, {r - 18.f, 25.f}, {r - 28.f, 15.f}}, 1.7f);
	f.Knob(f.trim, {r - 24.f, 0.f, 0.f}, 4.2f);
}

// ---- Sounding Lead: delay the return swing by holding heavy through the first pass ----

/** Every heavy goes out and comes back. */
void LeadSwing(MeleeCall& c)
{
	c.Mem().value = 0.f; c.Mem().foe = -1;
	if (!c.heavy || c.plunge || c.mounted || c.move->strikes.empty()) { return; }
	Move& m = *c.move;
	float bite = 0.f, guard = 0.f, reach = 0.f;
	int flags = SF_Heavy;
	for (const Strike& s : m.strikes) { bite += s.damage; guard += s.guard; reach = std::max(reach, s.shape == Shape::Disc ? s.a0 + s.reach : s.reach); flags |= s.flags & SF_Finisher; }
	reach = std::min(reach, 300.f);
	const float t0 = m.strikes.front().t0;
	m.id = "lead_two"; m.clip = Clip::HeavySweep; m.total = t0 + 0.86f; m.chainAt = t0 + 0.62f; m.cancelAt = m.total;
	m.strikes = {ArcOf(t0, t0 + 0.14f, 110.f, -110.f, reach, bite * 0.56f, guard * 0.6f, flags, 60.f), ArcOf(t0 + 0.34f, t0 + 0.47f, -110.f, 110.f, reach * 1.08f, bite * 0.64f, guard * 0.6f, flags, 320.f)};
}
bool Between(const MeleeCall& c) { const Hero& h = c.Ren(); return In(c, "lead_two") && h.t > h.mv->strikes[0].t0 && h.t < h.mv->strikes[1].t0 - 0.05f; }
/** The button is his while the lead is out there, and no other heavy may come of it. */
bool LeadPress(MeleeCall& c) { return c.button == Button::Heavy && Between(c); }
void LeadHold(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.heavy || !Between(c) || c.Ren().t < c.Ren().mv->strikes[0].t1 + 0.02f || m.value >= Pick(c, 1, 1.2f)) { return; }
	if (m.value <= 0.f) { c.Play("whirl", c.Ren().pos + Vec3(0.f, 0.f, 190.f), 0.8f); }
	m.value += c.dt;
	c.Wait();
	if (m.value >= 0.25f) { c.Arm(0.6f); }
}
/** Let go, it comes back with everything it has gathered up there. Whoever used the time for a blow of his own has his arms up. */
bool Returns(const MeleeCall& c) { return In(c, "lead_two") && c.Mem().value >= 0.25f && c.Ren().t >= c.Ren().mv->strikes[1].t0 - 0.02f; }
void LeadStrike(MeleeCall& c)
{
	if (!Returns(c)) { return; }
	c.Mem().foe = c.foe->act == Act::Attack ? c.foe->id : c.Mem().foe;
	c.blow->damage *= 1.f + 0.9f * std::min(1.f, c.Mem().value); c.blow->guard *= 2.f;
}
void LeadHit(MeleeCall& c)
{
	if (!Returns(c)) { return; }
	if (!c.killed && c.Mem().foe == c.foe->id) { c.Trip(*c.foe, 1.5f); TrialRow(c, c.foe); }
	if (c.Armed()) { c.GoOff(c.at, c.foe); }
}
void LeadLook(Forge& f)
{
	const float r = f.Reach();
	f.Pole(-20.f, 38.f, 2.1f, 2);
	f.Bands(-14.f, 14.f, 5, 2.8f, Mat::Rope);
	f.Hoop(f.metal, 40.f, 0.f, 3.4f, 0.9f);
	// A line with the marks of the fathoms, and the lead at the end of it.
	f.Rope({43.f, 0.f, 0.f}, {r - 27.f, -14.f, 0.f}, 9.f, 0.9f);
	for (int i = 0; i < 3; ++i) { const float x = 54.f + 11.f * static_cast<float>(i); f.Flat(i % 2 ? Mat::ClothRed : Mat::ClothCream, {{x, -9.f}, {x + 3.f, -9.f}, {x + 4.f, -19.f}, {x - 1.f, -19.f}}, 0.4f); }
	f.metal = Mat::ArmorDark;
	f.Place([](Forge& p) { p.b.Tube(p.metal, {0.f, 0.f, 0.f}, {30.f, 0.f, 0.f}, 3.4f, 8.f, 14, false, true); p.Hoop(p.metal, -3.f, 0.f, 3.2f, 0.9f); p.b.Tube(Mat::Sand, {29.f, 0.f, 0.f}, {31.f, 0.f, 0.f}, 6.f, 5.f, 12, false, true); }, r - 27.f, -14.f, -8.f);
}

// ---- Eelgrass: lash a wet foe to draw a second nearby swimmer to the surface ----

Fighter* Second(const MeleeCall& c, const Fighter& first) { Fighter* g = c.Nearest(first.pos, 700.f, [](const Fighter& f) { return f.kind != Foe::Copy && f.kind != Foe::Dummy && f.kind != Foe::Singer; }, first.id); return g && Dist2D(g->pos, c.Ren().pos) > 230.f ? g : nullptr; }
void EelTick(MeleeCall& c)
{
	const Fighter* f = c.Mem().clock[0] <= 0.f && !c.in.mounted ? c.Nearest(c.Ren().pos, 440.f) : nullptr;
	Gleam(c, f && c.duel.Soaked(*f) && Second(c, *f));
}
/** The last cut of a row wets whoever it strikes: the weed never dries. On somebody wet a light lash runs on through the water. */
void EelHit(MeleeCall& c)
{
	const bool wet = c.duel.Soaked(*c.foe);
	if ((c.heavy || c.finisher) && !c.killed) { c.Wet(*c.foe, 8.f); }
	if (!wet || c.heavy || c.plunge || c.Mem().clock[0] > 0.f) { return; }
	Fighter* g = Second(c, *c.foe);
	if (!g) { return; }
	c.Mem().clock[0] = 1.8f;
	c.Reveal(*g, 6.f);
	const bool came = c.Pull(*g, Pick(c, 1, 420.f));
	if (!Took(*g, came)) { return; }
	if (came) { c.Trip(*g, 1.f); }
	c.Wet(*g, 6.f);
	c.Line(c.foe->pos, g->pos, 9.f, 0.7f);
	c.Play("splash", g->pos, 1.25f);
	c.GoOff(g->pos + Vec3(0.f, 0.f, 60.f), g); TrialRow(c, g);
}
void EelLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-12.f, 9.f, 1.8f);
	f.Hoop(f.trim, -14.f, 0.f, 3.f, 0.8f);
	// Three blades of weed instead of one thong, each with a mind of its own.
	for (int i = 0; i < 3; ++i)
	{
		const float end = r - 6.f - 34.f * static_cast<float>(i), side = 11.f - 13.f * static_cast<float>(i);
		std::vector<Vec2> top, low;
		for (int k = 0; k <= 22; ++k)
		{
			const float u = static_cast<float>(k) / 22.f, x = Lerp(9.f, end, u), y = side * std::sin(u * kPi * 0.5f) + 5.f * std::sin(u * 9.f + 1.7f * static_cast<float>(i)) * u, w = (3.4f - 0.5f * static_cast<float>(i)) * std::sin(std::min(1.f, 0.12f + u) * kPi * 0.94f) + 0.35f;
			top.push_back({x, y + w}); low.push_back({x, y - w});
		}
		for (size_t k = low.size(); k-- > 0;) { top.push_back(low[k]); }
		f.Flat(i == 1 ? Mat::ClothTeal : Mat::StoneMoss, top, 0.5f);
	}
}

// ---- Sea Wall: advance under guard through surf that usually knocks Ren down ----

/** Behind this one he does not stand, he walks. */
void WallTick(MeleeCall& c)
{
	Hero& h = c.Ren();
	SignMemory& m = c.Mem();
	if (h.act != Act::Guard || c.in.airborne || c.in.mounted) { return; }
	const Vec3 ahead = YawDir(h.yaw);
	const bool on = Dot(Flat(c.in.move), ahead) > 0.45f;
	c.Walk(on ? 0.95f : 0.6f);
	WorldThing t;
	if (m.clock[1] <= 0.f && c.Ask("surge", h.pos + ahead * 160.f, 420.f, t) && c.Use(t, ahead)) { m.clock[1] = 1.5f; c.GuardFor(0.6f); c.GoOff(h.pos + ahead * 80.f); }
	if (!on) { return; }
	Gleam(c, m.clock[0] <= 0.f);
	Fighter* f = m.clock[0] <= 0.f ? c.Nearest(h.pos + ahead * 60.f, 34.f) : nullptr;
	if (!f || OffAim(c, f->pos) > 55.f) { return; }
	const bool grand = f->elite || f->IsBoss();
	m.clock[0] = grand ? 2.6f : 0.8f;
	const bool goes = c.Push(*f, ahead, Pick(c, 1, 1100.f));
	if (!Took(*f, goes)) { return; }
	if (goes && !grand) { c.Trip(*f, 0.5f); }
	c.GoOff(f->pos + Vec3(0.f, 0.f, 90.f), f); TrialRow(c, f);
}
/** Nothing that comes through the air or over the ground moves him back. */
bool WallBlock(MeleeCall& c)
{
	if (c.Ren().act != Act::Guard) { return false; }
	c.blow->push = 0.f;
	const bool wave = (c.shot && c.shot->wave) || (c.blow->flags & (SF_Wave | SF_Wake)) != 0;
	if (wave) { c.GoOff(c.at, c.foe); TrialRow(c, c.foe); }
	return wave;
}
/** A wave breaks on it, also one that no guard would hold. */
bool WallIncoming(MeleeCall& c)
{
	if (!c.shot->wave || c.Ren().act != Act::Guard || OffAim(c, c.at) > 80.f) { return false; }
	c.Play("wave", c.at, 0.9f);
	c.GoOff(c.at, c.foe); TrialRow(c, c.foe);
	return true;
}
void WallLook(Forge& f)
{
	// A piece of the breakwater: six piles of six heights, two iron straps round them, and barnacles along the foot.
	const float top[6] = {36.f, 52.f, 43.f, 57.f, 47.f, 31.f}, low[6] = {-32.f, -36.f, -33.f, -38.f, -32.f, -28.f};
	for (int i = 0; i < 6; ++i)
	{
		const float y = -22.5f + 9.f * static_cast<float>(i);
		f.Flat(i % 2 ? Mat::DeadBark : f.wood, {{low[i], y - 4.2f}, {top[i] - 5.f, y - 4.2f}, {top[i], y - 1.6f}, {top[i], y + 1.6f}, {top[i] - 5.f, y + 4.2f}, {low[i], y + 4.2f}}, i % 2 ? 3.6f : 3.f);
		f.Knob(Mat::Ivory, {low[i] + 3.f + 2.f * static_cast<float>(i % 3), y - 2.f, 3.4f}, 1.7f);
		f.Knob(Mat::Ivory, {low[i] + 7.f, y + 2.f, 3.4f}, 1.4f);
	}
	for (const float x : {-20.f, 18.f}) { f.Flat(f.metal, {{x, -28.f}, {x + 5.f, -28.f}, {x + 5.f, 28.f}, {x, 28.f}}, 4.6f); for (const float y : {-20.f, 0.f, 20.f}) { f.Knob(f.trim, {x + 2.5f, y, 4.6f}, 2.f); } }
	f.Hoop(f.trim, 0.f, 0.f, 7.f, 1.5f);
	f.Knob(f.trim, {0.f, 0.f, 4.f}, 4.4f);
}
} // namespace

void ArmsHarbor(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::RustTide);
		s.sign.tick = TideTick; s.sign.cut = TideCut;
		s.look = TideLook;
		Light(s, {1.4f, 2.2f, 2.4f}, 0.55f, 0.18f, Shed::Drops, {1.2f, 2.8f, 3.4f});
		Sounds(s, {"hit_steel", 0.80f, 0.78f}, {"hit_water", 0.50f, 1.30f}, {"clatter", 0.20f, 0.75f}, {"splash", 0.40f, 1.70f}, {"splash", 0.95f, 0.85f});
		Manner(s, {7.f, 1.1f, {3.f, 5.f, -4.f}, {-34.f, 0.f, 0.f}, 1}, {0.f, -17.f, 8.f});      // shakes the water off
		Trials(s, "Spray four archers in one fight without being hurt", 4, "Spring Tide", {"Brackish", "A wet archer cannot shoot for five seconds", ModEffect::Sign, 5.f}, {"High water", "Every third spray gives an echo charge", ModEffect::SignCharge, 3.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::TarHeel);
		s.sign.tick = HeelTick; s.sign.hit = HeelHit;
		s.look = HeelLook;
		Light(s, {1.3f, 1.2f, 1.6f}, 0.32f, 0.17f, Shed::Ink, {2.4f, 1.8f, 3.2f});
		Sounds(s, {"hit_iron", 0.90f, 0.98f}, {"hit_sap", 0.55f, 0.80f}, {}, {"grip_low", 0.55f, 1.30f}, {"deepknock", 0.90f, 0.90f});
		Manner(s, {8.f, 1.4f, {0.f, 3.f, -5.f}, {-24.f, 0.f, 90.f}, 1}, {9.f, 5.f, 0.f});        // scrapes the tar off
		Trials(s, "Pin four shields in one fight without being hurt", 4, "Caulked", {"Thicker tar", "In the wet a shield stays down for three seconds", ModEffect::Sign, 3.f}, {"Good footing", "Every pinned shield gives back 14 guard", ModEffect::SignGuard, 14.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::HarborRope);
		s.sign.tick = RopeTick; s.sign.swing = RopeSwing; s.sign.strike = RopeStrike; s.sign.hit = RopeHit; s.sign.miss = RopeMiss; s.sign.asks = "skiff";
		s.look = RopeLook;
		Light(s, {2.6f, 2.4f, 1.9f}, 0.16f, 0.10f, Shed::Drops, {3.4f, 2.9f, 1.8f});
		Sounds(s, {"hit_steel", 0.65f, 1.20f}, {"hit_string", 0.50f, 0.70f}, {}, {"winding", 0.50f, 1.00f}, {"string_pull", 0.90f, 0.90f});
		Manner(s, {5.f, 2.f, {0.f, 5.f, 4.f}, {0.f, 0.f, 95.f}, 3}, {0.f, -14.f, -5.f});         // spins the dart beside him
		Trials(s, "Close six gaps with the rope in one fight without being hurt", 6, "Cast Off", {"More rope", "The dart flies 30% further", ModEffect::Sign, 1300.f}, {"Hand over hand", "The cut after a catch is 25% faster", ModEffect::SignHaste, 1.25f});
	}
	{
		ArmSheet& s = b.Of(Weapon::CrabClaws);
		s.sign.swing = ClawSwing; s.sign.tick = ClawTick; s.sign.hit = ClawHit;
		s.look = ClawLook;
		Light(s, {3.6f, 1.4f, 1.0f}, 0.38f, 0.13f, Shed::Drops, {4.6f, 1.6f, 1.0f});
		Sounds(s, {"hit_iron", 0.80f, 1.28f}, {"hit_coral", 0.45f, 1.05f}, {}, {"clack", 0.60f, 0.62f}, {"guard_break", 0.70f, 0.85f});
		Manner(s, {6.f, 1.f, {5.f, -5.f, 2.f}, {0.f, -26.f, 0.f}, 3}, {4.f, 0.f, -8.f});         // clicks them together
		Trials(s, "Hook four elite guards open in one fight without being hurt", 4, "Sidestep", {"Old crab", "The guard stays open for two seconds", ModEffect::Sign, 2.f}, {"Hard shell", "Hooking a guard open gives back 16 guard", ModEffect::SignGuard, 16.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::SoundingLead);
		s.sign.swing = LeadSwing; s.sign.press = LeadPress; s.sign.hold = LeadHold; s.sign.strike = LeadStrike; s.sign.hit = LeadHit;
		s.look = LeadLook;
		Light(s, {1.6f, 1.9f, 2.8f}, 0.30f, 0.23f, Shed::Drops, {2.0f, 2.6f, 4.2f});
		Sounds(s, {"hit_iron", 1.f, 0.62f}, {"hit_string", 0.35f, 0.90f}, {"splash", 0.15f, 1.20f}, {"whirl", 0.60f, 1.40f}, {"deepknock", 1.f, 0.62f});
		Manner(s, {6.5f, 2.4f, {0.f, 2.f, -5.f}, {0.f, 17.f, 0.f}, 2}, {0.f, -19.f, 5.f});       // lets it swing and counts
		Trials(s, "Catch four foes in the middle of a blow with a delayed return, unhurt", 4, "By the Deep Nine", {"Ten fathoms", "The return can be held for two seconds", ModEffect::Sign, 2.f}, {"Good ground", "A delayed return gives back 12 guard", ModEffect::SignGuard, 12.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::Eelgrass);
		s.sign.tick = EelTick; s.sign.hit = EelHit;
		s.look = EelLook;
		Light(s, {0.8f, 2.8f, 1.6f}, 0.44f, 0.24f, Shed::Drops, {0.7f, 3.8f, 1.9f});
		Sounds(s, {"hit_water", 0.70f, 1.55f}, {"hit_reed", 0.50f, 0.75f}, {}, {"slip", 0.45f, 1.40f}, {"rewind", 0.60f, 0.80f});
		Manner(s, {5.5f, 2.2f, {0.f, 4.f, 3.f}, {12.f, 24.f, 0.f}, 1}, {-4.f, -13.f, 0.f});      // waves it as a current would
		Trials(s, "Draw five others in along the water in one fight without being hurt", 5, "Undertow", {"Longer roots", "The second one is drawn 50% further", ModEffect::Sign, 630.f}, {"Backwater", "The lash after it is 25% faster", ModEffect::SignHaste, 1.25f});
	}
	{
		ArmSheet& s = b.Of(Weapon::SeaWall);
		s.sign.tick = WallTick; s.sign.block = WallBlock; s.sign.incoming = WallIncoming; s.sign.asks = "surge";
		s.look = WallLook;
		Light(s, {1.6f, 2.3f, 2.8f}, 0.60f, 0.16f, Shed::Drops, {1.8f, 3.0f, 4.0f});
		Sounds(s, {"hit_wood", 1.f, 0.52f}, {"hit_iron", 0.60f, 0.72f}, {"splash", 0.20f, 0.70f}, {"grip_low", 0.60f, 0.70f}, {"wave", 0.90f, 0.75f});
		Manner(s, {9.f, 1.8f, {0.f, 0.f, -8.f}, {0.f, 0.f, 0.f}, 1}, {6.f, -8.f, 0.f});          // sets it down
		Trials(s, "Walk down six foes in one fight without being hurt", 6, "High and Dry", {"Rising water", "Whoever he walks into is pushed 50% further", ModEffect::Sign, 1650.f}, {"Breakwater", "Every third foe walked down gives an echo charge", ModEffect::SignCharge, 3.f});
	}
}
} // namespace ab
