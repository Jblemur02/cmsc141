// Crossbows, slings and the dart tube: what each does that no other does.
#include "ArmsFar.h"

namespace ab
{
using namespace Far;
namespace
{
// ---- Hind's Leap: a bolt fired just after a jump trails a visible tracking ribbon ----

constexpr int kRibbon = 1;
void HindTick(RangedCall& c)
{
	SignMemory& m = c.Mem();
	if (c.in.airborne) { c.Arm(1.0f * c.Mod(1.f)); }     // and for a second after his feet are down
	const Fighter* f = m.clock[0] > 0.f ? c.duel.Find(m.foe) : nullptr;
	if (!f || !f->Alive()) { m.clock[0] = 0.f; if (GroundMark* g = Mine(c, kRibbon)) { g->life = std::min(g->life, 0.1f); } return; }
	// The ribbon hangs on him and flutters after him, over walls as well.
	const Vec3 at = Chest(*f), tail = at - Norm(f->vel, YawDir(f->yaw)) * 150.f + Vec3(0.f, 0.f, 24.f * std::sin(c.duel.Now() * 5.f));
	if (GroundMark* g = Mine(c, kRibbon)) { g->a = at; g->b = tail; g->life = 0.3f; } else { GroundMark& n = c.Line(at, tail, 7.f, 0.6f); n.kind = kRibbon; n.life = 0.3f; Show(n); }
	Flying(c, [&](Shot& s) {
		if (!(s.mark & 2u)) { return; }
		// Every bolt after the first follows it, as far as a bolt can turn.
		const Vec3 to = at - s.pos;
		const float speed = Len(s.vel);
		if (Dot(Norm(to), Norm(s.vel)) < 0.86f) { return; }
		s.vel = Norm(Mix(Norm(s.vel), Norm(to), std::min(1.f, 16.f * c.dt))) * speed; s.fall = 0.f;
	});
}
void HindLoose(RangedCall& c)
{
	if (c.Mem().clock[0] > 0.f) { c.shot->mark |= 2u; }
	if (!c.Armed()) { return; }
	c.shot->mark |= 1u;
	c.GoOff(c.at);
}
void HindImpact(RangedCall& c)
{
	if (!(c.shot->mark & 1u) || Twin(c) || !c.foe || c.killed) { return; }
	SignMemory& m = c.Mem();
	m.foe = c.foe->id; m.clock[0] = 10.f * c.Mod(1.f);
	c.Reveal(*c.foe, m.clock[0]); c.Mark(*c.foe, m.clock[0]);
	if (Body(c)) { c.Trial(++m.row); }
}

// ---- Broadside: a bolt that catches a shield punches it into the next guard ----

void BroadTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	const Fighter* f = s ? c.duel.Find(s->foe) : nullptr;
	if (f && SignCall::Shielded(*f) && f->bare <= 0.f) { Ready(c); }
}
void BroadImpact(RangedCall& c)
{
	Fighter* f = c.foe;
	if (Twin(c) || !f || !f->Alive() || !SignCall::Shielded(*f) || f->bare > 0.f) { return; }
	const Vec3 way = Norm(Flat(c.shot->vel));
	if (std::fabs(Wrap180(DirYaw(-way) - f->yaw)) > 75.f) { return; }      // from behind there is no shield to catch
	c.Bare(*f, 2.3f * c.Mod(1.f));
	c.Stagger(*f, 0.5f, 6.f);
	c.Play("finish_wood", c.at, 0.8f);
	Fighter* next = nullptr;
	float least = 520.f;
	for (Fighter& g : c.duel.foes)
	{
		const Vec3 to = Flat(g.pos - f->pos);
		if (!g.Alive() || g.act == Act::Dormant || g.id == f->id || std::fabs(g.pos.z - f->pos.z) > 150.f || Dot(Norm(to), way) < 0.55f || Len2D(to) >= least) { continue; }
		least = Len2D(to); next = &g;
	}
	c.GoOff(c.at, f);
	if (!next) { return; }
	c.Hurt(*next, 24.f, 26.f, false);
	if (next->Alive()) { c.Push(*next, way, 900.f); c.Trip(*next, 1.2f); }
	Show(c.Line(f->pos + Vec3(0.f, 0.f, 90.f), next->pos + Vec3(0.f, 0.f, 90.f), 14.f, 0.35f));
	if (next->kind != Foe::Dummy) { c.Trial(++c.Mem().row); }
}

// ---- Hoarfang: a bolt into a chilled limb roots a lesser foe until struck ----

void HoarTick(RangedCall& c)
{
	SignMemory& m = c.Mem();
	const Foresight* s = Sight(c);
	const Fighter* seen = s ? c.duel.Find(s->foe) : nullptr;
	if (seen && seen->chill > 0.f && SignCall::Movable(*seen) && seen->pinned <= 0.f) { Ready(c); }
	Fighter* f = m.foe >= 0 ? c.duel.Find(m.foe) : nullptr;
	if (!f || !f->Alive() || f->pinned <= 0.f) { m.foe = -1; return; }
	if (f->hp < m.value - 0.5f && f->burn <= 0.f) { f->pinned = 0.f; m.foe = -1; c.Play("hit_ice", f->pos + Vec3(0.f, 0.f, 40.f), 1.2f); return; }    // the first blow breaks the ice
	m.value = f->hp;
}
void HoarImpact(RangedCall& c)
{
	Fighter* f = c.foe;
	if (Twin(c) || !f || !f->Alive()) { return; }
	const bool cold = f->chill > 0.f || c.Snow();
	c.Chill(*f, 4.f);                // the first bolt leaves rime on him, the second finds it
	if (!cold || f->pinned > 0.f || !c.Pin(*f, 10.f * c.Mod(1.f))) { return; }
	SignMemory& m = c.Mem();
	m.foe = f->id; m.value = f->hp;
	Show(c.Patch(f->pos, 60.f, 10.f * c.Mod(1.f)));
	c.GoOff(f->pos + Vec3(0.f, 0.f, 30.f), f);
	if (Body(c)) { c.Trial(++m.row); }
}

// ---- Oasis: pierce a marked cistern to wash enemies out of cover ----

constexpr float kWash = 330.f;
void OasisTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	if (!s || (s->foe >= 0 && s->fate != Fate::Cover)) { return; }
	WorldThing tank;
	if (c.Nearest(s->land, kWash - 40.f) || (c.Ask("cistern", s->land, 160.f, tank) && c.Nearest(s->land, kWash * 2.4f - 40.f))) { Ready(c); }
}
void OasisImpact(RangedCall& c)
{
	if (Twin(c)) { return; }
	if (c.foe) { c.Wet(*c.foe, 4.f); c.Play("splash", c.at, 1.4f); return; }     // it takes something hard to burst it
	WorldThing tank;
	const bool big = c.Ask("cistern", c.at, 160.f, tank) && c.Use(tank, Norm(c.shot->vel));
	const float reach = kWash * (big ? 2.4f : 1.f) * c.Mod(1.f);
	const Vec3 out = Flat(c.normal);
	int n = 0;
	Fighter* first = nullptr;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || Dist2D(f.pos, c.at) > reach + f.radius || std::fabs(f.pos.z - c.at.z) > 320.f) { continue; }
		c.Wet(f, 8.f);
		// Off the wall and into the open. From a burst on the ground, away from it.
		const Vec3 away = Norm(Flat(f.pos - c.at), out);
		const Vec3 open = Len2D(out) > 0.5f ? Norm(out + away * 0.5f + Norm(Flat(c.Ren().pos - f.pos)) * 0.8f) : away;
		if (c.Push(f, open, big ? 2200.f : 1500.f)) { ++n; first = first ? first : &f; if (SignCall::Movable(f)) { c.Stagger(f, 0.5f, 0.f); } }
	}
	c.Play("wave", c.at, big ? 0.8f : 1.2f);
	Show(c.Patch(c.at + c.normal * 20.f, big ? 260.f : 150.f, 2.5f));
	if (n > 0 || big) { c.GoOff(c.at, first); }
	if (n > 0 && first->kind != Foe::Dummy) { c.Trial(c.Mem().row += n); }
}

// ---- High Tension: a tether bolt briefly secures a moving lift at its current height ----

/** R ties the line to a bolt that is already seated, or takes it off again. */
bool TetherReload(RangedCall& c)
{
	if (c.Bag().undone[static_cast<int>(c.weapon)] > 0) { return false; }
	SignMemory& m = c.Mem();
	m.step = m.step ? 0 : 1;
	if (m.step) { c.Arm(); } else { c.Fade(); }
	c.Tell(Ev::Load, c.Ren().pos + Vec3(0.f, 0.f, 120.f), {}, static_cast<int>(c.weapon), 9, 0.f, m.step ? "Tether" : "Bolt");
	return true;
}
void TetherLoose(RangedCall& c)
{
	if (c.Mem().step != 1) { return; }
	c.shot->mark = 1u; c.shot->damage *= 0.6f;
	if (c.real) { c.Mem().step = 0; c.Mem().armed = 0.f; }
}
void TetherImpact(RangedCall& c)
{
	if (!(c.shot->mark & 1u) || Twin(c)) { return; }
	WorldThing lift;
	if (!c.foe) { if (c.Ask("lift", c.at, 240.f, lift) && c.Use(lift)) { c.GoOff(c.at); } return; }
	if (c.killed) { return; }
	const float seconds = 4.f * c.Mod(1.f);
	const Vec3 way = Norm(Flat(c.shot->vel));
	Vec3 peg = c.foe->pos + way * 210.f;
	const RayHit wall = c.Trace(c.at, c.at + way * 420.f);
	if (wall.hit) { peg = wall.pos; }
	const bool held = c.Pin(*c.foe, seconds);
	if (!held && !c.Slow(*c.foe, seconds)) { return; }
	Show(c.Line(peg, c.foe->pos + Vec3(0.f, 0.f, 80.f), 5.f, seconds));
	c.Play("string_deep", c.at, 0.7f);
	c.GoOff(c.at, c.foe);
	if (Body(c)) { c.Trial(++c.Mem().row); }
}

// ---- Nest Thief: scatter seed pods to draw wild creatures toward the impact ----

constexpr int kSeeds = 1;
bool Wild(const Fighter& f) { return f.kind == Foe::Hound; }
void NestTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	if (s && c.Nearest(s->land, 1800.f, Wild)) { Ready(c); }
}
void NestImpact(RangedCall& c)
{
	if (Twin(c)) { return; }
	GroundMark& g = c.Patch(c.at, 170.f, 4.5f * c.Mod(1.f));
	g.kind = kSeeds;
	const Vec3 at = g.a;
	int n = 0;
	Fighter* first = nullptr;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || !Wild(f) || Dist(f.pos, at) > 1900.f || !LookThere(c, f, at, 4.f * c.Mod(1.f))) { continue; }
		++n; first = first ? first : &f;
	}
	if (n > 0) { c.GoOff(at, first); c.Trial(c.Mem().row += n); }
}
/** Where there is nothing with four legs the birds come down, on whoever stands in it. */
void NestCross(RangedCall& c)
{
	if (Wild(*c.foe) || !c.Slow(*c.foe, 1.8f * c.Mod(1.f))) { return; }
	c.Play("whirl", c.at, 2.2f);
	if (Body(c)) { c.Trial(++c.Mem().row); }
	c.GoOff(c.at, c.foe);
}

// ---- Coal Finch: an ember skips across ash and ignites the first oil patch ----

void Skip(RangedCall& c, const Vec3& from, const Vec3& to, uint32_t left)
{
	Shot s;
	const Vec3 way = Flat(to - from);
	const float far = std::max(Len2D(way), 1.f), t = far / 1300.f;
	s.pos = from; s.vel = Norm(way) * 1300.f + Vec3(0.f, 0.f, 0.5f * 1400.f * t + (to.z - from.z) / t); s.fall = 1400.f;
	s.damage = 4.f; s.guard = 2.f; s.life = 1.4f; s.radius = 12.f; s.push = 20.f; s.mark = kSent | left;
	c.Send(s);
}
void FinchTick(RangedCall& c) { const Foresight* s = Sight(c); if (s && c.Nearest(s->land, 620.f, nullptr, s->foe)) { Ready(c); } }
void FinchImpact(RangedCall& c)
{
	if (Twin(c)) { return; }
	WorldThing oil;
	if (c.Ask("oil", c.at, 260.f, oil) && c.Use(oil)) { c.GoOff(oil.pos); }
	const bool ember = (c.shot->mark & kSent) != 0;
	if (ember && c.foe)
	{
		if (!c.killed) { c.Burn(*c.foe, 3.5f * c.Mod(1.f)); }
		c.GoOff(c.at, c.foe);
		if (Body(c)) { c.Trial(++c.Mem().row); }
		return;
	}
	// Once from a stone, and on ash twice more.
	const uint32_t left = ember ? c.shot->mark & 3u : c.On(Region::AshSteps) ? 3u : 1u;
	if (left == 0u) { return; }
	const Vec3 way = Norm(Flat(c.shot->vel)), from = c.at + c.normal * 14.f;
	const int skip = c.foe ? c.foe->id : -1;
	const Fighter* next = nullptr;
	float least = 700.f;
	for (const Fighter& f : c.duel.foes)
	{
		const Vec3 to = Flat(f.pos - c.at);
		if (!f.Alive() || f.act == Act::Dormant || f.id == skip || std::fabs(f.pos.z - c.at.z) > 260.f || Dot(Norm(to), way) < 0.2f || Len2D(to) >= least) { continue; }
		least = Len2D(to); next = &f;
	}
	Skip(c, c.foe ? from + way * (c.foe->radius * 2.f + 24.f) : from, next ? next->pos + Vec3(0.f, 0.f, 70.f) : from + way * 380.f, left - 1u);
	c.Play("crack", c.at, 1.8f);
}

// ---- Salt Wind: a burst of salt reveals the outlines of invisible spirits ----

void SaltTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	if (s && c.Nearest(s->land, 430.f, [](const Fighter& f) { return SignCall::Ghostly(f) && f.reveal <= 0.f; })) { Ready(c); }
	else if (Aims(c) && c.Nearest(c.Ren().pos, 700.f, [](const Fighter& f) { return f.hidden && f.reveal <= 0.f; })) { Ready(c); }     // the salt prickles
}
void SaltImpact(RangedCall& c)
{
	if (Twin(c)) { return; }
	const float reach = 460.f * c.Mod(1.f);
	int n = 0;
	Fighter* first = nullptr;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || !SignCall::Ghostly(f) || Dist(f.pos, c.at) > reach + f.radius) { continue; }
		if (f.IsBoss()) { c.Stagger(f, 0.f, 10.f); continue; }     // she is found by her steps, and by nothing else
		if (f.reveal <= 0.f) { ++n; first = first ? first : &f; }
		c.Reveal(f, 12.f);
		c.Stagger(f, 0.6f, 6.f);     // it stings what has no skin
	}
	Show(c.Patch(c.at + c.normal * 10.f, reach * 0.6f, 1.2f));
	if (n > 0) { c.GoOff(c.at, first); c.Trial(c.Mem().row += n); }
}

// ---- Seed Vault: a missed seed sprouts a temporary climbable vine on marked soil ----

void SeedTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	if (s && s->foe < 0 && s->land.z < c.Ren().pos.z + 200.f && c.Nearest(s->land, 700.f)) { Ready(c); }
}
void SeedImpact(RangedCall& c)
{
	if (Twin(c) || c.foe) { return; }
	WorldThing soil;
	if (c.Ask("soil", c.at, 260.f, soil) && c.Use(soil, c.normal)) { c.GoOff(soil.pos); return; }
	if (c.normal.z < 0.5f) { return; }
	GroundMark& g = c.Patch(c.at, 150.f, 12.f);
	g.kind = 1; g.most = 3;
	c.Play("hit_sap", c.at, 0.8f);
}
void SeedCross(RangedCall& c)
{
	if (!c.Pin(*c.foe, 2.6f * c.Mod(1.f))) { return; }
	Show(c.Line(c.foe->pos, c.foe->pos + YawDir(c.foe->yaw) * 30.f + Vec3(0.f, 0.f, 90.f), 9.f, 2.6f * c.Mod(1.f)));
	c.GoOff(c.foe->pos, c.foe);
	if (Body(c)) { c.Trial(++c.Mem().row); }
}

// ---- Gull's Luck: skip a stone over the surface to strike a floating target twice ----

constexpr uint32_t kSkips = 3u;
void GullTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	if (s && s->foe < 0 && s->land.z < c.Ren().pos.z + 60.f && OverWater(c, s->land)) { Ready(c); }
}
void GullImpact(RangedCall& c)
{
	if (Twin(c)) { return; }
	const uint32_t done = c.shot->mark & 7u;
	if (!c.foe)
	{
		if (c.normal.z < 0.6f || done >= kSkips || c.shot->vel.z < -0.9f * Len2D(c.shot->vel) || !OverWater(c, c.at)) { return; }
		Shot s;
		s.pos = c.at + Vec3(0.f, 0.f, 9.f); s.vel = Flat(c.shot->vel) * 0.9f + Vec3(0.f, 0.f, 230.f); s.fall = 900.f;
		s.damage = c.shot->damage * 0.65f; s.guard = c.shot->guard; s.push = c.shot->push; s.pull = c.shot->pull; s.life = 1.6f; s.radius = 14.f; s.mark = kSent | (done + 1u);     // the water keeps some of it, and the second blow brings it back
		// It keeps low and goes for whoever stands in front of it.
		for (const Fighter& f : c.duel.foes)
		{
			const Vec3 to = Flat(f.pos - s.pos);
			if (f.Alive() && f.act != Act::Dormant && Len2D(to) < 1600.f && Dot(Norm(to), Norm(Flat(s.vel))) > 0.95f) { s.vel = Norm(to) * Len2D(s.vel) + Vec3(0.f, 0.f, 230.f); break; }
		}
		c.Send(s);
		c.Play("splash", c.at, 1.2f + 0.15f * static_cast<float>(done));
		return;
	}
	if (done == 0u) { return; }
	// Up off the water into his ribs, and down again on his head.
	const float plate = SignCall::Shielded(*c.foe) && c.foe->bare <= 0.f && !c.foe->Open() ? 0.35f : 1.f;      // a helmet takes as much of a stone as a shield
	c.Ring(c.foe->pos, c.foe, 0.32f, 60.f, 4.5f * plate * c.Mod(1.f), 6.f, "gull");
	c.GoOff(c.at, c.foe);
	if (Body(c)) { c.Trial(++c.Mem().row); }
}

// ---- Minnow: a dart striking reeds imitates the sound of a wading scout ----

void MinnowTick(RangedCall& c)
{
	const Foresight* s = Sight(c);
	if (s && s->foe < 0 && c.Nearest(s->land, 1500.f)) { Ready(c); }
	SignMemory& m = c.Mem();
	if (m.count <= 0 || m.clock[0] > 0.f) { return; }
	// Step by step away from where it struck, and whoever hears it goes after it.
	--m.count; m.clock[0] = 0.8f;
	c.Play("splash", m.at, 1.35f);
	int n = 0, all = 0;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || Dist(f.pos, m.at) > (f.aware ? 1000.f : 1500.f) || (f.aware && n >= 2) || !LookThere(c, f, m.at, 1.4f)) { continue; }
		n += f.aware ? 1 : 0;
		all += f.kind == Foe::Dummy ? 0 : 1;
	}
	if (all > 0 && m.step == 1) { m.step = 0; c.Trial(++m.row); }     // each dart that somebody follows counts once
	Show(c.Patch(m.at, 40.f, 0.7f));
	m.at += m.dir * 230.f;
	const float g = c.Floor(m.at + Vec3(0.f, 0.f, 80.f), 400.f);
	if (g > -1e8f) { m.at.z = g; } else { m.count = 0; }
}
void MinnowImpact(RangedCall& c)
{
	if (Twin(c) || c.foe) { return; }
	SignMemory& m = c.Mem();
	WorldThing reeds;
	const bool real = c.Ask("grass", c.at, 220.f, reeds);
	m.at = c.at + c.normal * 20.f; m.count = static_cast<int>((real ? 6.f : 4.f) * c.Mod(1.f)); m.clock[0] = 0.f; m.step = 1;
	m.dir = Norm(Flat(c.at - c.Ren().pos) + YawRight(DirYaw(c.at - c.Ren().pos)) * (c.shot->id % 2 ? 400.f : -400.f));
	c.GoOff(m.at, c.Nearest(m.at, 1500.f));
}
} // namespace

void Far::Bolts(ArmBook& b)
{
	{ RangedSign& r = b.Of(Weapon::HindsLeap).shot; r.tick = HindTick; r.loose = HindLoose; r.impact = HindImpact; }
	{ RangedSign& r = b.Of(Weapon::Broadside).shot; r.tick = BroadTick; r.impact = BroadImpact; }
	{ RangedSign& r = b.Of(Weapon::Hoarfang).shot; r.tick = HoarTick; r.impact = HoarImpact; }
	{ RangedSign& r = b.Of(Weapon::Oasis).shot; r.tick = OasisTick; r.impact = OasisImpact; r.asks = "cistern"; }
	{ RangedSign& r = b.Of(Weapon::HighTension).shot; r.reload = TetherReload; r.loose = TetherLoose; r.impact = TetherImpact; r.asks = "lift"; }
	{ RangedSign& r = b.Of(Weapon::NestThief).shot; r.tick = NestTick; r.impact = NestImpact; r.cross = NestCross; }
	{ RangedSign& r = b.Of(Weapon::CoalFinch).shot; r.tick = FinchTick; r.impact = FinchImpact; r.asks = "oil"; }
	{ RangedSign& r = b.Of(Weapon::SaltWind).shot; r.tick = SaltTick; r.impact = SaltImpact; }
	{ RangedSign& r = b.Of(Weapon::SeedVault).shot; r.tick = SeedTick; r.impact = SeedImpact; r.cross = SeedCross; r.asks = "soil"; }
	{ RangedSign& r = b.Of(Weapon::GullsLuck).shot; r.tick = GullTick; r.impact = GullImpact; r.asks = "reflection"; }
	{ RangedSign& r = b.Of(Weapon::Minnow).shot; r.tick = MinnowTick; r.impact = MinnowImpact; r.asks = "grass"; }
}
} // namespace ab
