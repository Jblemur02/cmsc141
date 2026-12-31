// Shortbows, longbows and greatbows: what each does that no other bow does.
#include "ArmsFar.h"

namespace ab
{
using namespace Far;
namespace
{
// ---- Roof Sparrow: release during a rooftop roll recovery to steady the first shot ----

/** On a roof, a wall or a beam: within five steps the ground falls away. */
bool High(const RangedCall& c)
{
	for (const float yaw : {0.f, 90.f, 180.f, 270.f}) { if (c.Floor(c.Ren().pos + YawDir(yaw) * 480.f + Vec3(0.f, 0.f, 60.f), 330.f) < -1e8f) { return true; } }
	return false;
}
/** A roll in a fight and one out of a fall both count. The recovery begins when he is on his feet again. */
void SparrowTick(RangedCall& c)
{
	SignMemory& m = c.Mem();
	if (c.Ren().act == Act::Dodge || c.Ren().act == Act::Roll || (c.in.traversing && !c.in.hanging)) { m.step = 1; return; }
	if (m.step == 1 && !c.in.airborne) { m.step = 0; c.Arm((High(c) ? 2.f : 1.4f) * c.Mod(1.f)); }
}
void SparrowDraw(RangedCall& c) { if (c.Armed()) { c.rate = 1.9f; c.settle = 0.05f; c.firm = c.snap = true; } }
void SparrowLoose(RangedCall& c)
{
	if (!c.Armed()) { return; }
	c.shot->mark = 1u;
	c.GoOff(c.at);
}
void SparrowImpact(RangedCall& c) { if ((c.shot->mark & 1u) && !Twin(c) && Body(c)) { c.Trial(++c.Mem().row); } }

// ---- Wicklighter: a clean shot through a beacon flame lights the next signal ----

constexpr uint32_t kClean = 1u, kLit = 2u;
constexpr int kBeacon = 1;
void WickLoose(RangedCall& c) { c.shot->mark = c.shot->pull >= kFull ? kClean : 0u; }
/** A flame is a beacon of the world, the wick of an earlier arrow, or somebody who burns. */
void WickTick(RangedCall& c)
{
	Flying(c, [&c](Shot& s) {
		if (!(s.mark & kClean) || (s.mark & kLit)) { return; }
		bool lit = false;
		for (const GroundMark& m : c.duel.marks) { lit = lit || (m.arm == c.weapon && m.kind == kBeacon && Passed(s, m.a, 170.f, c.dt) < m.wide + 25.f); }
		WorldThing flame;
		if (!lit && c.Ask("flame", s.pos, 110.f, flame) && flame.on) { lit = true; c.Mem().foe = flame.id; }
		if (!lit) { return; }
		s.mark |= kLit;
		c.Play("fire", s.pos, 1.5f);
	});
	const Fighter* f = c.Nearest(c.Ren().pos, 3000.f, [](const Fighter& g) { return g.burn > 0.4f; });
	if (f || Mine(c, kBeacon)) { Ready(c, 0.5f); }
}
void WickImpact(RangedCall& c)
{
	Shot& s = *c.shot;
	if (Twin(c) || !(s.mark & kClean)) { return; }
	if (c.foe)
	{
		// Through a man who burns and out on the other side, alight.
		if (c.foe->burn > 0.f && s.pull >= kFull) { ++s.pierce; if (!(s.mark & kLit)) { s.mark |= kLit; c.Play("fire", c.at, 1.5f); } return; }
		if (!(s.mark & kLit) || c.killed) { return; }
		c.Burn(*c.foe, 3.5f * c.Mod(1.f));
		c.GoOff(c.at, c.foe);
		if (Body(c)) { c.Trial(++c.Mem().row); }
		return;
	}
	if (c.normal.z < 0.5f && !(s.mark & kLit)) { return; }
	WorldThing next;
	const bool signal = (s.mark & kLit) && c.Ask("flame", c.at, 180.f, next) && next.id != c.Mem().foe && c.Use(next, Norm(s.vel));
	if (signal) { c.GoOff(c.at); }
	if (!s.prime && !(s.mark & kLit)) { return; }
	// A steady arrow leaves its wick burning where it stands. The next one can fetch the fire there.
	GroundMark& m = c.Patch(c.at + c.normal * 6.f, 45.f, c.Rain() ? 7.f : 12.f);
	m.kind = kBeacon; m.shines = true;
}

// ---- Choir String: three evenly timed shots silence a chanting foe for one phrase ----

constexpr float kBeat = 0.17f, kPhrase = 2.8f;
void ChoirLoose(RangedCall& c)
{
	if (c.Armed()) { c.shot->mark = 1u; }
	if (!c.real) { return; }
	SignMemory& m = c.Mem();
	if (c.Armed()) { c.GoOff(c.at); m.step = 0; m.value = 0.f; return; }
	// The first is a note. The second sets the time, and the third has to keep it.
	const float gap = c.Aim().sinceShot;
	if (m.step >= 1 && gap < 2.4f) { m.step = 2; m.value = gap; c.Play("string_pull", c.at, 1.8f); } else { m.step = 1; }
}
void ChoirTick(RangedCall& c)
{
	SignMemory& m = c.Mem();
	if (m.step != 2 || c.Armed()) { return; }
	const float t = c.Aim().sinceShot;
	if (t > m.value - kBeat && t < m.value + kBeat) { c.Arm(m.value + kBeat - t); } else if (t >= m.value + kBeat) { m.step = 0; }
}
bool Sings(const Fighter& f) { return f.kind == Foe::Chanter || f.kind == Foe::Singer || f.boss == Boss::MuteChoir || (f.act == Act::Attack && f.mv && (f.mv->cue == Cue::Chant || f.mv->cue == Cue::Inhale)); }
void ChoirImpact(RangedCall& c)
{
	if (!(c.shot->mark & 1u) || Twin(c) || !c.foe || c.killed) { return; }
	const float phrase = kPhrase * c.Mod(1.f);
	if (!Sings(*c.foe)) { c.Slow(*c.foe, 1.6f); return; }     // nothing to silence, but he has lost the beat
	c.Disarm(*c.foe, phrase);
	c.Play("bell", c.at, 1.7f);
	if (Body(c)) { c.Trial(++c.Mem().row); }
}

// ---- Kingfisher: shoot a water reflection to mark the enemy casting it ----

/** Whose picture lies there: the look is thrown back up by the water, and whoever it meets is the one. */
Fighter* Caster(const RangedCall& c, const Vec3& at, const Vec3& way)
{
	if (way.z > -0.02f) { return nullptr; }
	const Vec3 up{way.x, way.y, -way.z};
	Fighter* best = nullptr;
	float least = 100.f;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant) { continue; }
		Vec3 p, q;
		const float d = SegSeg(at, at + up * 3200.f, f.pos + Vec3(0.f, 0.f, 20.f), f.pos + Vec3(0.f, 0.f, f.height), p, q) - f.radius;
		if (d < least) { least = d; best = &f; }
	}
	return best;
}
/** Rain makes a mirror of every street, a poor one: it holds a picture only near his feet. */
bool Mirrors(const RangedCall& c, const Vec3& p) { return OverWater(c, p) || (c.Rain() && Dist2D(p, c.Ren().pos) < 1600.f); }
void FisherTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	if (!s || s->foe >= 0 || s->land.z > c.Ren().pos.z + 60.f || !Mirrors(c, s->land)) { return; }
	const Vec3 eye = c.Ren().pos + Vec3(0.f, 0.f, 140.f);
	if (Caster(c, s->land, Norm(s->land - eye))) { Ready(c); }
}
void FisherImpact(RangedCall& c)
{
	if (Twin(c) || c.foe || c.normal.z < 0.6f || !Mirrors(c, c.at)) { return; }
	Fighter* f = Caster(c, c.at, Norm(c.shot->vel));
	c.Play("splash", c.at, 1.3f);
	if (!f) { return; }
	const bool fresh = f->mark <= 0.f;
	c.Mark(*f, 12.f * c.Mod(1.f)); c.Reveal(*f, 12.f * c.Mod(1.f));
	c.Bare(*f, 3.f);                 // seen from below, there is nothing in front of him
	Show(c.Line(c.at, Mix(c.at, f->pos, 0.94f), 10.f, 1.2f));
	c.GoOff(Chest(*f), f);
	if (fresh && f->kind != Foe::Dummy) { c.Trial(++c.Mem().row); }
}

// ---- Ternwing: a shot at the top of a jump briefly steadies midair aim ----

void TernTick(RangedCall& c)
{
	SignMemory& m = c.Mem();
	const float z = c.Ren().pos.z;
	if (!c.in.airborne) { if (m.step) { c.Fade(); } m.step = 0; m.at = c.Ren().pos; m.value = m.clock[0] = 0.f; return; }
	m.value += c.dt;
	if (z == m.at.z) { return; }     // the host moves him once a frame, and this is asked more often
	const float climb = (z - m.at.z) / std::max(m.value, 0.001f);
	m.at = c.Ren().pos; m.value = 0.f;
	if (climb > 260.f) { m.step = 1; }
	// He is on the ground again half a second after the top, so a longer moment has to begin on the way up.
	if (m.step == 1 && climb <= 260.f + 800.f * (c.Mod(1.f) - 1.f)) { m.step = 2; c.Arm(0.5f * c.Mod(1.f)); }
}
void TernDraw(RangedCall& c)
{
	if (!c.in.airborne || (!c.Armed() && c.Mem().clock[0] <= 0.f)) { return; }
	c.rate = 1.6f; c.settle = 0.04f; c.firm = c.snap = true;
}
void TernLoose(RangedCall& c)
{
	if (!c.in.airborne) { return; }
	if (c.Mem().clock[0] > 0.f) { c.shot->mark = 1u; }
	if (!c.Armed()) { return; }
	c.shot->mark = 1u;
	c.GoOff(c.at);
	if (c.real) { c.Mem().clock[0] = 1.1f; }      // still in the air, and still steady
}

// ---- Widow Pine: a shot from tree cover pins a lesser foe's cloak to wood ----

/** Something upright within arm's reach: a trunk, a post, a corner. Reeds and hedges hide him as well. */
bool Trunk(const RangedCall& c)
{
	if (c.in.covered) { return true; }
	const Vec3 chest = c.Ren().pos + Vec3(0.f, 0.f, 105.f);
	for (int i = 0; i < 8; ++i) { const RayHit h = c.Trace(chest, chest + YawDir(45.f * static_cast<float>(i)) * 150.f); if (h.hit && std::fabs(h.normal.z) < 0.5f) { return true; } }
	return false;
}
void PineTick(RangedCall& c) { if (Aims(c) && c.Aim().pull > 0.5f && Trunk(c)) { Ready(c, 0.3f); } }
void PineLoose(RangedCall& c) { if (c.shot->pull >= 0.8f && Trunk(c)) { c.shot->mark = 1u; } }
void PineImpact(RangedCall& c)
{
	if (!(c.shot->mark & 1u) || Twin(c) || !c.foe || c.killed) { return; }
	const Vec3 way = Norm(Flat(c.shot->vel));
	const RayHit wood = c.Trace(c.at, c.at + way * 260.f - Vec3(0.f, 0.f, 30.f));
	const float seconds = (wood.hit && std::fabs(wood.normal.z) < 0.6f ? 5.5f : 2.f) * c.Mod(1.f);     // into wood behind him, or only the hem into the ground
	if (!c.Pin(*c.foe, seconds)) { return; }
	Show(c.Line(c.foe->pos + Vec3(0.f, 0.f, 70.f), wood.hit ? wood.pos : c.foe->pos + way * 110.f, 7.f, seconds));
	c.Play("deepknock", c.at, 1.3f);
	c.GoOff(c.at, c.foe);
	if (Body(c)) { c.Trial(++c.Mem().row); }
}

// ---- Cinder Kite: a high shot rains embers over a small patch of ground ----

/** For the reticle, which only asks how it ends: an arrow that takes a way round comes down here. */
void FromAbove(Shot& s, const Vec3& at) { s.pos = at + Vec3(0.f, 0.f, 420.f); s.vel = {0.f, 0.f, -5200.f}; s.fall = 0.f; }

constexpr float kHigh = 24.f;
constexpr int kEmbers = 1, kSpot = 2;
/** The higher he aims, the nearer it comes down. */
Vec3 KiteSpot(const RangedCall& c)
{
	const float far = Lerp(3000.f, 450.f, Clamp01((c.in.aimPitch - kHigh) / 46.f));
	Vec3 p = c.Ren().pos + YawDir(c.in.aimYaw) * far;
	const float g = c.Floor(p + Vec3(0.f, 0.f, 500.f), 1600.f);
	if (g > -1e8f) { p.z = g; }
	return p;
}
void KiteLoose(RangedCall& c)
{
	if (c.in.aimPitch < kHigh || c.shot->pull < kFull) { return; }
	c.shot->mark = 1u; c.shot->fall = 1500.f;
	c.shot->vel = YawDir(c.in.aimYaw) * 700.f + Vec3(0.f, 0.f, 3200.f);
	if (!c.real) { FromAbove(*c.shot, KiteSpot(c)); return; }
	c.Mem().at = KiteSpot(c); c.Mem().step = 1; c.Mem().clock[0] = 0.95f;
	c.Mem().armed = 0.f;
}
void KiteTick(RangedCall& c)
{
	SignMemory& m = c.Mem();
	if (Aims(c) && c.in.aimPitch > kHigh && c.Aim().pull > 0.4f)
	{
		// A ring on the ground says where.
		Ready(c, 0.3f);
		const Vec3 p = KiteSpot(c);
		GroundMark* g = Mine(c, kSpot);
		if (!g) { GroundMark& n = c.Patch(p, 230.f, 0.4f); n.kind = kSpot; n.life = 0.2f; Show(n); } else { g->a = g->b = p; g->life = 0.2f; }
	}
	Flying(c, [](Shot& s) { if ((s.mark & 1u) && s.vel.z < 900.f) { s.landed = true; s.life = 0.f; } });    // it burns up in the clouds
	if (m.step == 1 && m.clock[0] <= 0.f)
	{
		m.step = 0; m.clock[1] = 0.f;
		GroundMark& g = c.Patch(m.at, 230.f, (c.Rain() || c.Snow() ? 3.f : 5.f) * c.Mod(1.f));
		g.kind = kEmbers; g.shines = true;
		const Vec3 at = g.a;
		c.Blast(at, 230.f, 20.f, 12.f, 60.f);
		c.GoOff(at, c.Nearest(at, 230.f));
	}
	if (m.clock[1] > 0.f) { return; }
	m.clock[1] = 0.5f;
	for (const GroundMark& g : c.duel.marks) { if (g.arm == c.weapon && g.kind == kEmbers) { for (Fighter& f : c.duel.foes) { if (f.Alive() && f.act != Act::Dormant && g.Holds(f.pos, f.radius * 0.5f)) { c.Burn(f, 1.6f); } } } }
}
void KiteCross(RangedCall& c) { if (c.mark->kind == kEmbers) { c.Burn(*c.foe, 1.6f); if (Body(c)) { c.Trial(++c.Mem().row); } } }

// ---- Updraft: fire into a wind column to curve a shot over parapet cover ----

/** Somebody in the line of his look with a wall between them, and open sky over that wall. */
Fighter* Behind(const RangedCall& c)
{
	const Vec3 eye = c.Ren().pos + Vec3(0.f, 0.f, 140.f);
	Fighter* best = nullptr;
	float least = 9.f;
	for (Fighter& f : c.duel.foes)
	{
		const float d = Dist2D(f.pos, eye), off = std::fabs(Wrap180(DirYaw(f.pos - eye) - c.in.aimYaw));
		if (!f.Alive() || f.act == Act::Dormant || d < 400.f || d > 5600.f || off >= least) { continue; }
		if (!c.Trace(eye, Chest(f)).hit) { continue; }
		const Vec3 head = f.pos + Vec3(0.f, 0.f, f.height + 6.f);
		if (c.Trace(head, head + Vec3(0.f, 0.f, 900.f)).hit) { continue; }
		least = off; best = &f;
	}
	return best;
}
void DraftTick(RangedCall& c)
{
	if (Aims(c) && c.Aim().pull > 0.5f && Behind(c)) { Ready(c, 0.3f); }
	Flying(c, [&c](Shot& s) {
		// A column of wind takes any arrow of it upwards.
		WorldThing wind;
		if (!s.mark && c.Ask("wind", s.pos, 160.f, wind)) { const Fighter* f = Behind(c); if (f) { s.mark = 1u | static_cast<uint32_t>(f->id) << 4; s.vel = Flat(s.vel) * 0.35f + Vec3(0.f, 0.f, 2100.f); s.fall = 2600.f; } else { s.mark = 2u; } }
		if (!(s.mark & 1u) || (s.mark & 2u) || s.vel.z > 0.f) { return; }
		Fighter* f = c.duel.Find(static_cast<int>(s.mark >> 4));
		s.mark |= 2u;
		if (!f || !f->Alive()) { return; }
		s.vel = Norm(Chest(*f) + f->vel * 0.12f - s.pos) * 5200.f; s.fall = 0.f;
		c.GoOff(s.pos, f);
	});
}
void DraftLoose(RangedCall& c)
{
	const Fighter* f = c.shot->pull < 0.8f ? nullptr : Behind(c);
	if (!f) { return; }
	if (!c.real) { FromAbove(*c.shot, f->pos); return; }
	// Up in front of the wall, and at the top of its rise it turns over.
	const Vec3 to = Flat(f->pos - c.shot->pos);
	const float up = 2100.f, fall = 2600.f;
	c.shot->mark = 1u | static_cast<uint32_t>(f->id) << 4;
	c.shot->vel = to * (0.8f * fall / up) + Vec3(0.f, 0.f, up); c.shot->fall = fall;
	c.Mem().armed = 0.f;
}
void DraftImpact(RangedCall& c) { if ((c.shot->mark & 2u) && (c.shot->mark & 1u) && !Twin(c) && Body(c)) { c.Stagger(*c.foe, 0.5f * c.Mod(1.f), 6.f); c.Trial(++c.Mem().row); } }

// ---- Rook's Nest: attach an audible decoy to a moving target's equipment ----

/** Half a pull is meant for the strap and not for the man: it hangs the nest on him, and he feels nothing. */
void RookLoose(RangedCall& c) { if (c.shot->pull < 0.8f) { c.shot->lure = true; } }
void RookImpact(RangedCall& c)
{
	Fighter* f = c.foe;
	if (!(c.shot->mark & 1u) || Twin(c) || !f || !f->Alive() || f->kind == Foe::Singer || f->kind == Foe::Copy) { return; }
	SignMemory& m = c.Mem();
	m.foe = f->id; m.clock[0] = 9.f * c.Mod(1.f); m.clock[1] = 0.f;
	c.GoOff(Chest(*f), f);
}
bool Moves(const Fighter& f) { return Len2D(f.vel) > 30.f; }
void RookTick(RangedCall& c)
{
	SignMemory& m = c.Mem();
	const Foresight* s = Sight(c);
	const Fighter* seen = s ? c.duel.Find(s->foe) : nullptr;
	if (seen && Moves(*seen) && m.clock[0] <= 0.f) { Ready(c); }
	// Whether he is on the move is asked a moment before the arrow stops him.
	Flying(c, [&c](Shot& a) { for (const Fighter& f : c.duel.foes) { if (f.Alive() && Moves(f) && Passed(a, f.pos, f.height, -c.dt * 2.f) < f.radius + a.radius + 6.f) { a.mark |= 1u; } } });
	Fighter* f = m.clock[0] > 0.f ? c.duel.Find(m.foe) : nullptr;
	if (!f || m.clock[1] > 0.f) { return; }
	if (!f->Alive()) { m.clock[0] = 0.f; return; }
	m.clock[1] = 1.5f;
	c.Play("hit_reed", Chest(*f), 0.62f); c.Play("clatter", Chest(*f), 0.8f);
	c.Sound(f->pos, 950.f);
	// In a fight his friends keep looking round for whoever is calling from among them.
	int n = 0;
	for (Fighter& g : c.duel.foes) { if (n < 2 && g.id != f->id && g.aware && g.dazed <= 0.f && SignCall::Movable(g) && Dist(g.pos, f->pos) < 750.f && c.Daze(g, 0.8f)) { ++n; } }
	if (n > 0 && f->kind != Foe::Dummy) { c.Trial(m.row += n); }
	if (f->IsBoss()) { c.Stagger(*f, 0.f, 3.f); }
}

// ---- Final Witness: a successful rescue primes a shot that knocks down a pursuer ----

/** Whoever stands over a friend, and is stopped before he has killed him, was a rescue. So is one that the world tells of. */
void WitnessTick(RangedCall& c)
{
	SignMemory& m = c.Mem();
	WorldThing saved;
	if (m.clock[1] <= 0.f && c.Ask("rescue", c.Ren().pos, 4000.f, saved)) { m.clock[1] = 20.f; if (c.Use(saved)) { c.Arm(60.f); return; } }
	const Ally* friend_ = nullptr;
	for (const Ally& a : c.duel.allies) { if (a.hp > 0.f && Dist(a.pos, c.Ren().pos) < 5000.f) { friend_ = &a; break; } }
	if (!friend_) { if (m.step == 1) { m.step = 0; m.foe = -1; c.Arm(60.f); } return; }     // led away, alive
	m.step = 1;
	const Fighter* f = m.foe >= 0 ? c.duel.Find(m.foe) : nullptr;
	if (f)
	{
		const bool stopped = !f->Alive() || f->act == Act::Reel || f->act == Act::GuardBroken || f->act == Act::Exposed || Dist2D(f->pos, friend_->pos) > 700.f;
		if (stopped) { m.foe = -1; c.Arm(30.f * c.Mod(1.f)); }
		return;
	}
	if (m.foe >= 0) { m.foe = -1; }
	const Fighter* near_ = c.Nearest(friend_->pos, 330.f, [](const Fighter& g) { return g.aware && g.act != Act::Reel && g.act != Act::GuardBroken; });
	if (near_) { m.foe = near_->id; }
}
void WitnessLoose(RangedCall& c)
{
	if (!c.Armed() || c.shot->pull < 0.8f) { return; }
	c.shot->mark = 1u;
	if (c.real) { c.Mem().armed = 0.f; }
}
void WitnessImpact(RangedCall& c)
{
	if (!(c.shot->mark & 1u) || Twin(c) || !c.foe || c.killed) { return; }
	if (!c.Trip(*c.foe, 2.4f)) { c.Stagger(*c.foe, 1.1f, 8.f); }
	c.Push(*c.foe, c.foe->pos - c.Ren().pos, 500.f);
	c.GoOff(c.at, c.foe);
	if (Body(c)) { c.Trial(++c.Mem().row); }
}

// ---- Shade Seeker: an arrow crossing into shadow bursts into a revealing flare ----

/** The low sun of these shores stands in the northwest. Roofs and crowns give shade in any weather, and under it people do too. */
bool Shaded(const RangedCall& c, const Vec3& p)
{
	if (c.Trace(p + Vec3(0.f, 0.f, 4.f), p + Vec3(0.f, 0.f, 4000.f)).hit) { return true; }
	if (c.Rain() || c.Snow()) { return false; }
	const Vec3 away = YawDir(130.f);
	const float slope = 0.27f;
	if (c.Trace(p - away * 6.f, p - away * 3500.f + Vec3(0.f, 0.f, 3500.f * slope)).hit) { return true; }
	for (const Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || !f.shadow) { continue; }
		const Vec3 d = p - f.pos;
		const float along = Dot(d, away);
		if (along > f.radius + 12.f && std::fabs(Dot(d, YawRight(130.f))) < f.radius && d.z < f.height - along * slope) { return true; }
	}
	return false;
}
void ShadeLoose(RangedCall& c) { if (c.shot->pull >= 0.8f) { c.shot->mark = Shaded(c, c.at) ? 5u : 1u; } }
void ShadeTick(RangedCall& c)
{
	if (const Foresight* s = Sight(c)) { if (c.Aim().pull > 0.5f && Shaded(c, s->land + Vec3(0.f, 0.f, 8.f) - YawDir(c.in.aimYaw) * 14.f)) { Ready(c, 0.4f); } }
	Flying(c, [&c](Shot& s) {
		if (!(s.mark & 1u) || (s.mark & 2u) || s.ammo == Ammo::None) { return; }
		const bool dark = Shaded(c, s.pos);
		if (s.mark & 4u) { if (!dark) { s.mark &= ~4u; } return; }      // loosed in the shade: it has to come out first
		if (!dark) { return; }
		// The head bursts and the shaft flies on.
		s.mark |= 2u;
		Fighter* first = nullptr;
		for (Fighter& f : c.duel.foes)
		{
			if (!f.Alive() || f.act == Act::Dormant || Dist(f.pos, s.pos) > 800.f) { continue; }
			c.Reveal(f, 9.f * c.Mod(1.f));
			first = first ? first : &f;
			if (Dist(f.pos, s.pos) < 420.f && f.aware && SignCall::Movable(f)) { c.Daze(f, 1.5f); }
		}
		GroundMark& m = c.Patch(s.pos, 260.f, 6.f);
		m.shines = true; m.kind = 1;
		c.GoOff(s.pos, first);
	});
}
void ShadeCross(RangedCall& c) { c.Reveal(*c.foe, 6.f); }
void ShadeImpact(RangedCall& c) { if ((c.shot->mark & 2u) && !Twin(c) && Body(c)) { c.Trial(++c.Mem().row); } }

// ---- Far Shore: a fully drawn signal shot calls a friendly ferry to a marked pier ----

constexpr float kSignal = 28.f, kAnswer = 4200.f;
/** Whom the ferry shall answer: the one he has his eye on, or the ground in front of him. */
Vec3 ShoreSpot(const RangedCall& c, int& id)
{
	id = -1;
	float least = 24.f;
	for (const Fighter& f : c.duel.foes)
	{
		const float off = std::fabs(Wrap180(DirYaw(f.pos - c.Ren().pos) - c.in.aimYaw)), d = Dist2D(f.pos, c.Ren().pos);
		if (f.Alive() && f.act != Act::Dormant && d < 4500.f && off < least) { least = off; id = f.id; }
	}
	if (const Fighter* f = c.duel.Find(id)) { return f->pos; }
	Vec3 p = c.Ren().pos + YawDir(c.in.aimYaw) * 1800.f;
	const float g = c.Floor(p + Vec3(0.f, 0.f, 400.f), 1500.f);
	if (g > -1e8f) { p.z = g; }
	return p;
}
void ShoreLoose(RangedCall& c)
{
	if (c.in.aimPitch < kSignal || c.shot->pull < kFull) { return; }
	c.shot->mark = 1u; c.shot->fall = 1500.f; c.shot->vel = YawDir(c.in.aimYaw) * 500.f + Vec3(0.f, 0.f, 3400.f);
	int id = -1;
	const Vec3 spot = ShoreSpot(c, id);
	if (!c.real) { FromAbove(*c.shot, spot); return; }
	SignMemory& m = c.Mem();
	m.at = spot; m.foe = id; m.step = 1; m.clock[0] = 1.5f; m.armed = 0.f;
	c.Play("whistle", c.at, 0.8f);
	Show(c.Patch(m.at, 150.f, 1.6f));
}
void ShoreTick(RangedCall& c)
{
	SignMemory& m = c.Mem();
	if (Aims(c) && c.in.aimPitch > kSignal && c.Aim().pull >= kFull) { Ready(c, 0.3f); }
	Flying(c, [&](Shot& s) {
		if (!(s.mark & kSent)) { if ((s.mark & 1u) && s.vel.z < 700.f) { s.landed = true; s.life = 0.f; } return; }
		// They shoot at a man who walks, so each holds a little ahead of him until the last few steps.
		const Fighter* f = c.duel.Find(m.foe);
		if (!f || !f->Alive() || Dist(f->pos, s.pos) < 380.f) { return; }
		const Vec3 lane = YawRight(DirYaw(s.vel)) * ((static_cast<float>(s.mark & 15u) - 4.f) * 11.f);
		s.vel = Norm(Chest(*f) + Flat(f->vel) * (Dist(f->pos, s.pos) / kAnswer) + lane - s.pos) * kAnswer;
	});
	if (m.step != 1 || m.clock[0] > 0.f) { return; }
	m.step = 0;
	WorldThing pier;
	const bool called = c.Ask("pier", m.at, 6000.f, pier) && c.Use(pier, Norm(c.Ren().pos - pier.pos));
	const Fighter* f = c.duel.Find(m.foe);
	const Vec3 at = f && f->Alive() ? Chest(*f) + Flat(f->vel) * (2300.f / kAnswer) : m.at + Vec3(0.f, 0.f, 90.f);     // where he will be when they arrive
	if (called) { c.Play("bell", pier.pos, 0.6f); }
	// The people on the ferry answer from the side, all at once and low over the field.
	const float line = DirYaw(at - c.Ren().pos);
	Vec3 from = at + YawRight(line) * 2300.f + Vec3(0.f, 0.f, 420.f);
	if (c.Trace(at, from).hit) { const Vec3 other = at - YawRight(line) * 2300.f + Vec3(0.f, 0.f, 420.f); if (!c.Trace(at, other).hit) { from = other; } else { from = at - YawDir(line) * 1500.f + Vec3(0.f, 0.f, 1300.f); } }
	const int n = static_cast<int>(c.Mod(7.f));
	for (int i = 0; i < n; ++i)
	{
		const float k = static_cast<float>(i) - 0.5f * static_cast<float>(n - 1);
		const Vec3 lane = YawDir(line) * (k * 17.f) + Vec3(0.f, 0.f, c.Random(-20.f, 20.f));
		Shot s;
		s.pos = from + YawDir(line) * (k * 95.f); s.vel = Norm(at + lane - s.pos) * kAnswer; s.damage = 15.f; s.guard = 8.f; s.life = 1.4f; s.radius = 8.f; s.wait = 0.03f * std::fabs(k); s.push = 60.f; s.mark = kSent | static_cast<uint32_t>(std::min(i + 1, 15));
		c.Send(s);
	}
	c.Play("volley", from, 1.2f);
	c.GoOff(at, f);
}
void ShoreImpact(RangedCall& c)
{
	SignMemory& m = c.Mem();
	if (!(c.shot->mark & kSent) || !Body(c) || m.clock[2] > 0.f) { return; }
	m.clock[2] = 0.8f;               // one answer is one, however many arrows of it arrive
	c.Trial(++m.row);
}
} // namespace

void Far::Bows(ArmBook& b)
{
	{ RangedSign& r = b.Of(Weapon::RoofSparrow).shot; r.tick = SparrowTick; r.draw = SparrowDraw; r.loose = SparrowLoose; r.impact = SparrowImpact; }
	{ RangedSign& r = b.Of(Weapon::Wicklighter).shot; r.loose = WickLoose; r.tick = WickTick; r.impact = WickImpact; r.asks = "flame"; }
	{ RangedSign& r = b.Of(Weapon::ChoirString).shot; r.loose = ChoirLoose; r.tick = ChoirTick; r.impact = ChoirImpact; }
	{ RangedSign& r = b.Of(Weapon::Kingfisher).shot; r.tick = FisherTick; r.impact = FisherImpact; r.asks = "reflection"; }
	{ RangedSign& r = b.Of(Weapon::Ternwing).shot; r.tick = TernTick; r.draw = TernDraw; r.loose = TernLoose; r.impact = SparrowImpact; }
	{ RangedSign& r = b.Of(Weapon::WidowPine).shot; r.tick = PineTick; r.loose = PineLoose; r.impact = PineImpact; }
	{ RangedSign& r = b.Of(Weapon::CinderKite).shot; r.tick = KiteTick; r.loose = KiteLoose; r.cross = KiteCross; }
	{ RangedSign& r = b.Of(Weapon::Updraft).shot; r.tick = DraftTick; r.loose = DraftLoose; r.impact = DraftImpact; r.asks = "wind"; }
	{ RangedSign& r = b.Of(Weapon::RooksNest).shot; r.tick = RookTick; r.loose = RookLoose; r.impact = RookImpact; }
	{ RangedSign& r = b.Of(Weapon::FinalWitness).shot; r.tick = WitnessTick; r.loose = WitnessLoose; r.impact = WitnessImpact; r.asks = "rescue"; }
	{ RangedSign& r = b.Of(Weapon::ShadeSeeker).shot; r.tick = ShadeTick; r.loose = ShadeLoose; r.impact = ShadeImpact; r.cross = ShadeCross; }
	{ RangedSign& r = b.Of(Weapon::FarShore).shot; r.tick = ShoreTick; r.loose = ShoreLoose; r.impact = ShoreImpact; r.asks = "pier"; }
}
} // namespace ab
