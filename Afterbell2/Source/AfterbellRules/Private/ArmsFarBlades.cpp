// Throwing knives and discs: what each does that no other does.
#include "ArmsFar.h"

namespace ab
{
using namespace Far;
namespace
{
/** The blade that has just been left where this throw ended, or null. */
Stuck* Left(RangedCall& c)
{
	std::vector<Stuck>& all = c.duel.lodged;
	return !all.empty() && all.back().arm == c.weapon && all.back().foe < 0 && Dist(all.back().pos, c.at) < 20.f ? &all.back() : nullptr;
}

// ---- Gutter Star: a missed throw rings against stone to lure one investigator ----

constexpr float kRings = 1500.f;
bool Listens(const Fighter& f) { return SignCall::Movable(f) && f.dazed <= 0.f && f.act != Act::Reel && !(f.act == Act::Attack && f.mv && f.t > f.mv->FirstHit() * 0.7f); }
void StarTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	if (s && s->foe < 0 && c.Nearest(s->land, kRings, Listens)) { Ready(c); }
}
void StarImpact(RangedCall& c)
{
	if (Twin(c) || c.foe) { return; }
	// Only one goes to look. The others know that sound, and stay where they are.
	Fighter* f = c.Nearest(c.at, kRings * c.Mod(1.f), Listens);
	std::vector<Noise>& all = c.duel.noises;
	if (c.real && !all.empty() && Dist(all.back().pos, c.at) < 40.f) { all.pop_back(); }
	c.Play("bell", c.at, 2.1f);
	if (!f || !LookThere(c, *f, c.at, 2.4f)) { return; }
	c.GoOff(c.at, f);
	if (f->kind != Foe::Dummy) { c.Trial(++c.Mem().row); }
}

// ---- Flotsam: blades that land in water float and mark the current ----

constexpr int kFloat = 1, kFlow = 2;
void FlotTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	if (s && s->foe < 0 && s->land.z < c.Ren().pos.z + 60.f && OverWater(c, s->land)) { Ready(c); }
	// They go where the water goes, and the line behind them says which way that is.
	for (GroundMark& m : c.duel.marks)
	{
		WorldThing flow;
		if (m.arm != c.weapon || m.kind != kFloat || !c.Ask("current", m.a, 260.f, flow)) { continue; }
		const Vec3 step = Norm(Flat(flow.dir)) * (70.f * c.dt);
		m.a += step; m.b += step;
	}
}
void FlotImpact(RangedCall& c)
{
	if (Twin(c) || c.foe || c.normal.z < 0.5f || !OverWater(c, c.at)) { return; }
	GroundMark& g = c.Patch(c.at, 230.f, 20.f);
	g.kind = kFloat;
	const Vec3 at = g.a;
	if (Stuck* k = Left(c)) { k->reach = 480.f; k->pos.z = at.z + 4.f; k->dir = YawDir(DirYaw(k->dir)); }     // flat on the water, and back to him by itself
	c.Play("splash", c.at, 1.5f);
	WorldThing flow;
	if (!c.Ask("current", c.at, 260.f, flow)) { return; }
	GroundMark& l = c.Line(at, at + Norm(Flat(flow.dir)) * 700.f, 12.f, 20.f);
	l.kind = kFlow; Show(l);
	c.GoOff(at);
}
void FlotCross(RangedCall& c)
{
	const float seconds = 7.f * c.Mod(1.f);
	c.Mark(*c.foe, seconds); c.Reveal(*c.foe, seconds);
	c.Wet(*c.foe, seconds); c.Slow(*c.foe, 1.5f);
	c.GoOff(c.at, c.foe);
	if (Body(c)) { c.Trial(++c.Mem().row); }
}

// ---- Air Loom: twin throws draw a trip line between two valid anchor points ----

constexpr float kSpan = 1100.f;
void LoomImpact(RangedCall& c)
{
	if (Twin(c)) { return; }
	SignMemory& m = c.Mem();
	WorldThing hook;
	const bool ring = c.Ask("anchor", c.at, 160.f, hook) && c.Use(hook);
	const Vec3 at = ring ? hook.pos : c.at;
	const float far = Dist(m.at, at);
	const Vec3 lift(0.f, 0.f, 12.f);
	if (!c.Armed() || far < 140.f || far > kSpan * c.Mod(1.f) * (ring ? 1.6f : 1.f) || c.Trace(m.at + lift, at + lift).hit) { m.at = at; c.Arm(7.f); c.Play("string_pull", at, 1.4f); return; }
	const auto Low = [&c](Vec3 p) { const float g = c.Floor(p + Vec3(0.f, 0.f, 20.f), 500.f); if (g > -1e8f) { p.z = g + 24.f; } return p; };
	GroundMark& l = c.Line(Low(m.at), Low(at), 24.f, 14.f);
	l.most = 3; l.kind = 1;
	c.GoOff(Mix(m.at, at, 0.5f), c.foe);
}
void LoomCross(RangedCall& c)
{
	if (!c.Trip(*c.foe, 1.7f)) { c.Stagger(*c.foe, 0.6f, 0.f); }
	c.Play("string_loose", c.at, 0.7f);
	if (Body(c)) { c.Trial(++c.Mem().row); }
}

// ---- Black Glass: a missed blade fractures into a brief noisy patch underfoot ----

void GlassTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	if (s && s->foe < 0 && s->land.z < c.Ren().pos.z + 60.f && c.Nearest(s->land, 600.f)) { Ready(c); }
}
void GlassImpact(RangedCall& c)
{
	if (Twin(c) || c.foe) { return; }
	if (Left(c)) { c.duel.lodged.pop_back(); }      // nothing is left of it to pick up
	GroundMark& g = c.Patch(c.at + c.normal * 24.f, 185.f, 6.f * c.Mod(1.f));
	g.kind = 1; g.slows = true;
	c.Play("finish_glass", c.at, 1.2f);
	c.GoOff(c.at, c.Nearest(c.at, 600.f));
}
void GlassCross(RangedCall& c)
{
	c.Sound(c.at, 1000.f);           // he is heard, and so is where he is
	c.Play("hit_glass", c.at, 0.9f);
	c.Reveal(*c.foe, 3.f);
	c.Hurt(*c.foe, 5.f, 10.f, false);
	if (Body(c)) { c.Trial(++c.Mem().row); }
}

// ---- Mourner: a quiet hit on an alarm rope delays the next bell strike ----

bool Runs(const Fighter& f) { return f.errand || f.role == Role::Runner; }
void MournTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	const Fighter* f = s ? c.duel.Find(s->foe) : nullptr;
	WorldThing rope;
	if (f ? f->unarmed <= 0.f && (Runs(*f) || !f->aware || std::fabs(Wrap180(DirYaw(c.Ren().pos - f->pos) - f->yaw)) > 95.f) : s && c.Ask("alarm_rope", s->land, 140.f, rope)) { Ready(c); }
}
void MournImpact(RangedCall& c)
{
	if (Twin(c)) { return; }
	if (!c.foe)
	{
		WorldThing rope;
		if (!c.duel.InFight() && c.Ask("alarm_rope", c.at, 140.f, rope) && c.Use(rope)) { c.GoOff(c.at); }
		return;
	}
	Fighter& f = *c.foe;
	const bool unseen = !c.wasAware || c.quiet || std::fabs(Wrap180(DirYaw(-Flat(c.shot->vel)) - f.yaw)) > 95.f, runs = Runs(f);
	if (!unseen && !runs) { return; }
	if (runs)
	{
		// The rope has to wait, for him and for the next one who would run.
		for (Fighter& g : c.duel.foes) { if (g.Alive() && g.encounter == f.encounter && Runs(g)) { g.errand = false; c.Pin(g, 6.f * c.Mod(1.f)); } }
	}
	if (f.Alive() && !c.Disarm(f, (runs ? 6.f : 2.4f) * c.Mod(1.f)) && !runs) { return; }
	c.Play("bell", c.at, 0.45f);
	c.GoOff(c.at, &f);
	if (Body(c)) { c.Trial(++c.Mem().row); }
}

// ---- Paper Crane: a folded blade circles a marked spot before descending ----

constexpr float kRing = 165.f, kUp = 330.f, kWait = 2.2f, kFall = 1.f;     // it circles while its life runs from the one to the other
constexpr uint32_t kCircles = 1u, kDives = 2u;
Vec3 CraneSpot(const RangedCall& c) { const Fighter* f = c.Mem().foe >= 0 ? c.duel.Find(c.Mem().foe) : nullptr; return f && f->Alive() ? f->pos : c.Mem().at; }
void CraneLoose(RangedCall& c)
{
	if (!c.Armed()) { return; }
	c.shot->mark = kCircles; c.shot->fall = 0.f;
	c.shot->life = kWait;
	if (c.real) { c.Mem().armed = 0.f; }
}
void CraneTick(RangedCall& c)
{
	Flying(c, [&c](Shot& s) {
		if (!(s.mark & kCircles) || s.ammo == Ammo::None) { return; }
		const Vec3 spot = CraneSpot(c), out = Flat(s.pos - spot);
		const float r = Len2D(out);
		if (r > kRing * 1.8f && s.flown < c.def.reach * 1.5f) { s.life = kWait; }
		s.fall = 0.f;
		if (s.life > kFall)
		{
			// Round and round, over their heads, while they look up at it.
			const Vec3 round = YawRight(DirYaw(out)), in = Norm(out) * (kRing - r);
			const float near_ = Clamp01(1.f - (r - kRing) / 500.f);
			s.vel = round * (950.f * near_) + in * Lerp(12.f, 6.f, near_) + Vec3(0.f, 0.f, (spot.z + kUp - s.pos.z) * 7.f);
			const float speed = Len(s.vel);
			if (speed > 2400.f) { s.vel = s.vel * (2400.f / speed); }
			return;
		}
		Fighter* f = c.Nearest(spot, 460.f * c.Mod(1.f));
		s.mark = kDives;
		s.vel = Norm((f ? Chest(*f) : spot) - s.pos) * 2700.f; s.damage *= 1.15f * c.Mod(1.f, ModEffect::SignForce); s.guard *= 1.5f; s.life = 1.f;     // from the side it has just come round to, which is seldom that of his shield
		c.GoOff(s.pos, f);
	});
}
void CraneImpact(RangedCall& c)
{
	if (Twin(c)) { return; }
	if (c.shot->mark & kDives) { if (Body(c)) { c.Trial(++c.Mem().row); } return; }
	// One crane at a time: while it is up there the others are only paper.
	for (const Shot& s : c.duel.shots) { if (s.hero && s.arm == c.weapon && (s.mark & kCircles)) { return; } }
	SignMemory& m = c.Mem();
	m.at = c.at; m.foe = c.foe && !c.killed ? c.foe->id : -1;
	c.Arm(8.f);
	Show(c.Patch(c.foe ? c.foe->pos : c.at, kRing, 1.2f));
}

// ---- Potter's Wheel: catch the returning disc on time to throw it again instantly ----

const Shot* Homing(const RangedCall& c) { for (const Shot& s : c.duel.shots) { if (s.hero && s.arm == c.weapon && s.home && !s.echo && s.wait <= 0.f && s.life > 0.f) { return &s; } } return nullptr; }
void WheelTick(RangedCall& c)
{
	SignMemory& m = c.Mem();
	const Shot* s = Homing(c);
	if (s && m.step == 0 && Dist(s->pos, c.Ren().pos + Vec3(0.f, 0.f, 125.f)) < c.def.speed * 0.2f * c.Mod(1.f)) { m.step = 1; c.Arm(0.3f * c.Mod(1.f)); }
	if (c.Aim().away > 0.02f || m.step == 0) { return; }
	if (m.step == 2 && Aims(c))
	{
		// It never stops turning: from the hand that caught it straight into the next throw.
		AimState& a = c.Aim();
		a.away = a.recover = 0.f; a.raise = a.pull = 1.f; a.tap = true;
		m.step = 0; m.value = 1.f;
		c.GoOff(c.Ren().pos + Vec3(0.f, 0.f, 125.f));
		if (c.duel.InFight()) { c.Trial(++m.row); }
	}
	else { m.step = 0; c.Fade(); }     // he has it, and it has stopped turning
}
void WheelDraw(RangedCall& c)
{
	SignMemory& m = c.Mem();
	const bool press = c.in.loose && !c.Aim().pressed;
	if (!press || c.Aim().sinceShot < 0.2f) { return; }
	if (c.Armed() && m.step == 1) { m.step = 2; c.Aim().pressed = true; c.Play("clack", c.Ren().pos + Vec3(0.f, 0.f, 125.f), 1.5f); }     // the press is for the catch
	else if (m.step == 0 && Homing(c)) { m.step = 3; }     // too early: this one is only caught
}

// ---- Blue Vein: the disc slides along frozen ground beneath a high guard ----

constexpr uint32_t kSlides = 1u, kFelt = 2u, kUnder = 4u;
void VeinTick(RangedCall& c)
{
	const Foresight* p = Sight(c);
	if (p && p->foe < 0 && p->land.z < c.Ren().pos.z + 20.f && Dist2D(p->land, c.Ren().pos) < 900.f) { Ready(c); }
	Flying(c, [&c](Shot& s) {
		if (!(s.mark & kSlides) || s.home) { return; }
		const float g = c.Floor(s.pos + Vec3(0.f, 0.f, 50.f), 220.f);
		if (g > -1e8f) { s.pos.z = g + 13.f; s.vel.z = 0.f; }
		// The shield is up where the last disc came from. Once cut he holds it low for a moment, and the next one has to wait for that.
		for (Fighter& f : c.duel.foes)
		{
			if (!f.Alive() || !SignCall::Shielded(f) || Dist2D(f.pos, s.pos) >= f.radius + 90.f) { continue; }
			if (!(s.mark & kUnder)) { if (c.Mem().clock[1] > 0.f) { continue; } s.mark |= kUnder; c.Mem().clock[1] = 3.5f; }
			c.Bare(f, 0.1f);
		}
	});
}
void VeinLoose(RangedCall& c) { if (c.real) { c.Mem().dir = Norm(Flat(c.shot->vel)); } }
void VeinImpact(RangedCall& c)
{
	Shot& s = *c.shot;
	if (s.echo) { return; }
	if (!c.foe)
	{
		if (c.normal.z < 0.6f || (s.mark & kSlides)) { return; }
		// On snow and ice it runs as far as it flies. Elsewhere it has only the rime under its own edge.
		s.mark |= kSlides; s.home = false; s.pierce = std::max(s.pierce, 2); s.pos = c.at + Vec3(0.f, 0.f, 13.f); s.vel = c.Mem().dir * c.def.speed;
		if (!c.Snow()) { s.flown = std::max(s.flown, c.def.reach * (1.f - 0.45f * c.Mod(1.f))); }
		c.Play("slide", c.at, 1.4f);
		return;
	}
	if (!(s.mark & kSlides) || s.home || !c.foe->Alive()) { return; }
	c.Slow(*c.foe, 1.8f);            // cut at the ankles
	c.Chill(*c.foe, 2.f);
	if (!(s.mark & kFelt)) { s.mark |= kFelt; c.GoOff(c.at, c.foe); }
	if (Body(c)) { c.Trial(++c.Mem().row); }
}

// ---- Sun Disk: bounce daylight from the disc to blind one pursuing archer ----

bool Bow(const Fighter& f) { return SignCall::Shoots(f) && f.aware && f.dazed <= 0.f && SignCall::Movable(f); }
bool Lit(const RangedCall& c, const Vec3& p) { return !c.Rain() && !c.Snow() && !c.Trace(p, p + Vec3(0.f, 0.f, 5000.f)).hit; }
void SunTick(RangedCall& c)
{
	if (Aims(c) && c.Aim().away <= 0.f && c.Sun() && c.Nearest(c.Ren().pos, 2800.f, Bow)) { Ready(c); }
	Flying(c, [&c](Shot& s) {
		if ((s.mark & 1u) || s.flown < 120.f || !Lit(c, s.pos)) { return; }
		Fighter* best = nullptr;
		float least = 2600.f;
		for (Fighter& f : c.duel.foes)
		{
			if (!f.Alive() || f.act == Act::Dormant || !Bow(f) || Dist(f.pos, s.pos) >= least) { continue; }
			const Vec3 eye = f.pos + Vec3(0.f, 0.f, f.height * 0.86f);
			if (c.Trace(s.pos, eye).hit) { continue; }
			least = Dist(f.pos, s.pos); best = &f;
		}
		if (!best || !c.Daze(*best, 3.6f * c.Mod(1.f))) { return; }
		s.mark |= 1u;                    // one for each throw
		Show(c.Line(s.pos, best->pos + Vec3(0.f, 0.f, best->height * 0.8f), 10.f, 0.4f));
		c.GoOff(best->pos + Vec3(0.f, 0.f, best->height * 0.86f), best);
		c.Trial(++c.Mem().row);
	});
}

// ---- Moon Pool: throw across still water to split the returning disc's reflection ----

void MoonTick(RangedCall& c)
{
	if (Aims(c) && c.Aim().away <= 0.f && !c.Rain() && OverWater(c, c.Ren().pos + YawDir(c.in.aimYaw) * 500.f)) { Ready(c); }
	const Vec3 hand = c.Ren().pos + Vec3(0.f, 0.f, 125.f);
	Flying(c, [&](Shot& s) {
		const Vec3 to = hand - s.pos;
		if (s.mark & kSent)
		{
			// A picture swings wide of the real one, and it cannot be caught: it is gone before it reaches his hand.
			if (Len(to) < 200.f) { s.landed = true; s.life = 0.f; return; }
			// On its way it bends to whoever stands beside the line and has not felt it yet.
			const Vec3 way = Norm(Flat(to));
			float yaw = DirYaw(to) + (s.mark & 1u ? 30.f : -30.f) * Clamp01((Len2D(to) - 200.f) / 800.f), least = 650.f, up = to.z * 1.5f;
			for (const Fighter& f : c.duel.foes)
			{
				const Vec3 on = Flat(f.pos - s.pos);
				if (f.Alive() && f.act != Act::Dormant && f.id != s.last && Len2D(on) < least && Dot(Norm(on), way) > 0.35f) { least = Len2D(on); yaw = DirYaw(on); up = (Chest(f).z - s.pos.z) * 5.f; }
			}
			s.flown = 0.f;
			const float now = DirYaw(s.vel);
			s.vel = YawDir(now + Clamp(Wrap180(yaw - now), -420.f * c.dt, 420.f * c.dt)) * (c.def.speed * 0.85f) + Vec3(0.f, 0.f, up);
			return;
		}
		if (!s.home || (s.mark & 1u)) { return; }
		s.mark |= 1u;
		if (c.Rain() || (!OverWater(c, s.pos) && !OverWater(c, Mix(s.pos, hand, 0.4f)))) { return; }
		const uint32_t n = c.Mod(1.f) > 1.f ? 2u : 1u;             // a second one with "Two moons"
		for (uint32_t i = 0; i < n; ++i)
		{
			Shot r = s;
			r.home = false; r.mark = kSent | i; r.damage *= 0.5f; r.guard *= 0.5f; r.life = 2.4f; r.last = -1; r.pierce = 9; r.fall = 0.f; r.infused = false; r.gain = 0; r.mend = 0.f; r.prime = false;
			r.vel = YawDir(DirYaw(to) + (i ? 45.f : -45.f)) * c.def.speed;
			c.Send(r);
		}
		c.GoOff(s.pos);
	});
}
void MoonImpact(RangedCall& c) { if ((c.shot->mark & kSent) && Body(c)) { c.Trial(++c.Mem().row); } }
} // namespace

void Far::Blades(ArmBook& b)
{
	{ RangedSign& r = b.Of(Weapon::GutterStar).shot; r.tick = StarTick; r.impact = StarImpact; }
	{ RangedSign& r = b.Of(Weapon::Flotsam).shot; r.tick = FlotTick; r.impact = FlotImpact; r.cross = FlotCross; r.asks = "current"; }
	{ RangedSign& r = b.Of(Weapon::AirLoom).shot; r.impact = LoomImpact; r.cross = LoomCross; r.asks = "anchor"; }
	{ RangedSign& r = b.Of(Weapon::BlackGlass).shot; r.tick = GlassTick; r.impact = GlassImpact; r.cross = GlassCross; }
	{ RangedSign& r = b.Of(Weapon::Mourner).shot; r.tick = MournTick; r.impact = MournImpact; r.asks = "alarm_rope"; }
	{ RangedSign& r = b.Of(Weapon::PaperCrane).shot; r.tick = CraneTick; r.loose = CraneLoose; r.impact = CraneImpact; }
	{ RangedSign& r = b.Of(Weapon::PottersWheel).shot; r.tick = WheelTick; r.draw = WheelDraw; }
	{ RangedSign& r = b.Of(Weapon::BlueVein).shot; r.tick = VeinTick; r.loose = VeinLoose; r.impact = VeinImpact; }
	{ RangedSign& r = b.Of(Weapon::SunDisk).shot; r.tick = SunTick; }
	{ RangedSign& r = b.Of(Weapon::MoonPool).shot; r.tick = MoonTick; r.impact = MoonImpact; r.asks = "reflection"; }
}
} // namespace ab
