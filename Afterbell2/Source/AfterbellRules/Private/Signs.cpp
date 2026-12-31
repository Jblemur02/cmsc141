// What a signature can do, and when it is asked. The signatures themselves are in the Arms*.cpp files.
#include "SignRun.h"

namespace ab
{
Strike ArcOf(float t0, float t1, float a0, float a1, float reach, float damage, float guard, int flags, float push)
{
	Strike s;
	s.t0 = t0; s.t1 = t1; s.a0 = a0; s.a1 = a1; s.reach = reach; s.damage = damage; s.guard = guard; s.flags = static_cast<uint16_t>(flags); s.push = push;
	return s;
}
Strike ThrustOf(float t0, float t1, float reach, float half, float damage, float guard, int flags, float push)
{
	Strike s = ArcOf(t0, t1, 0.f, 0.f, reach, damage, guard, flags | SF_Thrust, push);
	s.shape = Shape::Thrust; s.width = half;
	return s;
}
Strike DiscOf(float t0, float t1, float ahead, float radius, float damage, float guard, int flags, float push)
{
	Strike s = ArcOf(t0, t1, ahead, 0.f, radius, damage, guard, flags, push);
	s.shape = Shape::Disc; s.z0 = -120.f; s.z1 = 320.f;
	return s;
}

bool GroundMark::Holds(const Vec3& p, float extra) const
{
	const Vec3 way = Flat(b - a);
	const float l = Len2D(way), k = l > 1.f ? Clamp01(Dot(Flat(p - a), way) / (l * l)) : 0.f;
	const Vec3 at = Mix(a, b, k);
	return Dist2D(p, at) < wide + extra && p.z > at.z - 80.f && p.z < at.z + high;
}

namespace
{
constexpr int kMostMarks = 12;       // that one weapon can have on the ground
bool Bodiless(const Fighter& f) { return f.kind == Foe::Singer || f.kind == Foe::Copy || f.kind == Foe::Dummy; }
/** The trial of a family counts how often the signature goes off, unless the weapon has one of its own. */
bool Counts(Weapon w) { return SheetOf(w).trial.text == nullptr && static_cast<int>(w) > kBosses && !(IsRanged(w) && CoreIndex(w) >= 0) && !PlainTrial(w); }
} // namespace

// ---- Ready, and gone off ----

void SignCall::Tell(Ev e, const Vec3& pos, const Vec3& dir, int a, int b, float v, const char* tag) { if (real) { duel.Emit(e, pos, dir, a, b, v, tag); } }
void SignCall::Play(const char* sound, const Vec3& pos, float pitch) { Tell(Ev::Sign, pos, {}, static_cast<int>(weapon), static_cast<int>(Beat::Cue), pitch, sound); }
void SignCall::Sound(const Vec3& pos, float carries) { if (real) { duel.noises.push_back({pos, carries}); } }
void SignCall::Arm(float seconds)
{
	if (!real) { return; }
	SignMemory& m = Mem();
	if (m.armed <= 0.f) { Tell(Ev::Sign, Ren().pos + Vec3(0.f, 0.f, 120.f), YawDir(Ren().yaw), static_cast<int>(weapon), static_cast<int>(Beat::Ready), seconds); }
	m.armed = m.armedFor = std::max(seconds, 0.01f);
}
void SignCall::GoOff(const Vec3& at, const Fighter* f)
{
	if (!real) { return; }
	SignMemory& m = Mem();
	m.armed = 0.f;
	Tell(Ev::Sign, at, YawDir(Ren().yaw), static_cast<int>(weapon), static_cast<int>(Beat::Off), f ? static_cast<float>(f->id) : 0.f);
	// It only counts among people who fight back. Without a foe of its own somebody has to be there.
	bool counts = f && f->kind != Foe::Dummy;
	if (!f && duel.InFight()) { for (const Fighter& g : duel.foes) { counts = counts || (g.Alive() && g.aware && g.kind != Foe::Dummy && Dist(g.pos, Ren().pos) < 2000.f); } }
	if (!counts) { return; }
	++m.off;
	if (Counts(weapon)) { Trial(m.off); }
	if (Ren().Current() != weapon) { return; }
	Guard(duel.ModValue(ModEffect::SignGuard, 0.f));
	const int every = static_cast<int>(duel.ModValue(ModEffect::SignCharge, 0.f));
	if (every > 0 && m.off % every == 0) { Gain(1); }
	if (duel.ModValue(ModEffect::SignHaste, 1.f) > 1.f) { duel.signHaste = 2.f; }
}
void SignCall::Fade()
{
	if (!real || Mem().armed <= 0.f) { return; }
	Mem().armed = 0.f;
	Tell(Ev::Sign, Ren().pos + Vec3(0.f, 0.f, 120.f), {}, static_cast<int>(weapon), static_cast<int>(Beat::Faded));
}

// ---- Harm ----

void SignCall::Hurt(Fighter& f, float damage, float guard, bool echo)
{
	if (!real) { return; }
	Strike s = DiscOf(0.f, 0.f, 0.f, 100.f, damage, guard, SF_Spirit, 60.f);
	const uint32_t serial = duel.nextSerial++;
	const uint64_t mine = (static_cast<uint64_t>(serial) << 6) | 63u;
	const float bite = echo ? 1.f : duel.AnswerBite(mine);
	const Vec3 at = f.pos + Vec3(0.f, 0.f, std::min(110.f, f.height * 0.5f));
	if (duel.HurtFoe(f, s, duel.hero.pos, serial, 0, echo, Mod(1.f, ModEffect::SignForce) * bite, bite) && !echo) { duel.Answered(mine, at, Norm(Flat(at - duel.hero.pos)), f.id); }
}
int SignCall::Blast(const Vec3& pos, float radius, float damage, float guard, float push, int skip)
{
	if (!real) { return 0; }
	int n = 0;
	const Strike s = DiscOf(0.f, 0.f, 0.f, radius, damage, guard, SF_Spirit, push);
	const uint32_t serial = duel.nextSerial++;
	const float force = Mod(1.f, ModEffect::SignForce);
	for (Fighter& f : duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || f.id == skip || !duel.Touch(s, pos, 0.f, 0.f, 1.f, 1.f, f.pos, f.radius, f.height)) { continue; }
		if (!duel.Clear(pos + Vec3(0.f, 0.f, 60.f), f.pos + Vec3(0.f, 0.f, std::min(110.f, f.height * 0.5f)))) { continue; }
		duel.HurtFoe(f, s, pos, serial, 0, false, force, 1.f);
		++n;
	}
	return n;
}
void SignCall::Ring(const Vec3& pos, const Fighter* f, float after, float radius, float damage, float guard, const char* tag)
{
	if (!real) { return; }
	Later l;
	l.t = after; l.hero = true; l.echo = true; l.target = f ? f->id : -1; l.pos = f ? f->pos : pos; l.yaw = duel.hero.yaw; l.serial = duel.nextSerial++; l.tag = tag; l.clip = Clip::Ring;
	if (IsRanged(weapon)) { l.arm = weapon; } else { l.sign = weapon; }
	l.strike = DiscOf(0.f, 0.f, 0.f, radius, damage * Mod(1.f, ModEffect::SignForce), guard, SF_Heavy, 260.f); l.strike.z0 = -160.f;
	duel.later.push_back(l);
}
void SignCall::Send(Shot s)
{
	if (!real) { return; }
	s.id = duel.nextId++; s.serial = duel.nextSerial++; s.hero = true; s.ammo = Ammo::None; s.damage *= Mod(1.f, ModEffect::SignForce);
	s.arm = IsRanged(weapon) ? weapon : Weapon::Count;
	duel.newShots.push_back(s);
}
void SignCall::Stagger(Fighter& f, float seconds, float bossGuard) { if (real) { duel.Shock(f, seconds, bossGuard); } }

// ---- What can be done to a foe ----

bool SignCall::Movable(const Fighter& f) { return f.Alive() && !f.IsBoss() && !f.elite && !f.giant && !Bodiless(f) && f.act != Act::Dormant && f.act != Act::Held; }
bool SignCall::Allows(Fighter& f)
{
	if (Movable(f)) { return true; }
	if (real && f.Alive() && (f.IsBoss() || f.elite) && f.act != Act::Held) { duel.Shock(f, 0.f, kBossToll); }
	return false;
}
bool SignCall::Push(Fighter& f, const Vec3& dir, float speed)
{
	const bool heavy = f.Alive() && f.elite && !f.IsBoss() && !f.giant && f.act != Act::Held && f.act != Act::Dormant;
	if (!heavy && !Allows(f)) { return false; }
	if (real) { f.push = Norm(Flat(dir), YawDir(duel.hero.yaw)) * (heavy ? speed * 0.5f : speed); }
	return true;
}
bool SignCall::Pull(Fighter& f, float cm)
{
	const Vec3 to = Flat(duel.hero.pos - f.pos);
	const float room = Len2D(to) - f.radius - duel.hero.radius - 50.f;
	return Push(f, to, Clamp(room, 0.f, cm) * 6.f);
}
bool SignCall::Trip(Fighter& f, float seconds)
{
	if (!Allows(f)) { return false; }
	if (real) { duel.FoeEnter(f, Act::Reel, seconds); }
	return true;
}
bool SignCall::Disarm(Fighter& f, float seconds)
{
	if (!Allows(f)) { return false; }
	if (!real) { return true; }
	if (f.act == Act::Attack) { duel.FoeEnter(f, Act::Stagger, 0.45f); }
	if (f.kind == Foe::Musketeer) { f.spent = true; }
	f.unarmed = std::max(f.unarmed, seconds);
	return true;
}
bool SignCall::Pin(Fighter& f, float seconds)
{
	if (!Allows(f)) { return false; }
	if (real) { f.pinned = std::max(f.pinned, seconds); f.push = {}; }
	return true;
}
bool SignCall::Slow(Fighter& f, float seconds)
{
	if (!f.Alive() || f.IsBoss() || Bodiless(f)) { return false; }
	if (real) { f.slow = std::max(f.slow, seconds); }
	return true;
}
bool SignCall::Daze(Fighter& f, float seconds)
{
	if (!Allows(f)) { return false; }
	if (!real) { return true; }
	if (f.act == Act::Attack && f.mv && f.t < f.mv->FirstHit() - 0.12f) { duel.FoeEnter(f, Act::Stagger, 0.35f); }
	f.dazed = std::max(f.dazed, seconds);
	return true;
}
bool SignCall::Bare(Fighter& f, float seconds)
{
	if (!f.Alive() || !Shielded(f)) { return false; }
	if (real) { f.bare = std::max(f.bare, f.IsBoss() ? std::min(seconds, 0.9f) : seconds); }
	return true;
}
void SignCall::Mark(Fighter& f, float seconds) { if (real && f.Alive()) { f.mark = std::max(f.mark, seconds); Tell(Ev::Mark, f.pos, {}, f.id); } }
void SignCall::Reveal(Fighter& f, float seconds) { if (real && f.Alive()) { f.reveal = std::max(f.reveal, seconds); Tell(Ev::Reveal, f.pos, {}, f.id); } }
void SignCall::Burn(Fighter& f, float seconds) { if (real && f.Alive()) { duel.Rouse(f); f.burn = std::max(f.burn, f.IsBoss() ? std::min(seconds, 3.f) : seconds); } }
void SignCall::Chill(Fighter& f, float seconds) { if (real && f.Alive()) { f.chill = std::max(f.chill, f.IsBoss() ? std::min(seconds, 2.f) : seconds); } }
void SignCall::Wet(Fighter& f, float seconds) { if (real && f.Alive()) { f.wet = std::max(f.wet, seconds); } }

// ---- What can be asked about one ----

bool SignCall::Charging(const Fighter& f)
{
	if (f.act != Act::Attack || !f.mv || f.t > f.mv->LastHit()) { return false; }
	return f.mv->clip == Clip::Charge || (f.mv->lunge > 220.f && f.t > f.mv->FirstHit() * 0.45f);
}
Fighter* SignCall::Nearest(const Vec3& at, float reach, bool (*wanted)(const Fighter&), int skip) const
{
	Fighter* best = nullptr;
	for (Fighter& f : duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || f.id == skip || std::fabs(f.pos.z - at.z) > 400.f || (wanted && !wanted(f))) { continue; }
		const float d = Dist2D(f.pos, at) - f.radius;
		if (d < reach) { reach = d; best = &f; }
	}
	return best;
}
bool SignCall::Seen(const Fighter& f) const { return duel.Clear(duel.hero.pos + Vec3(0.f, 0.f, 150.f), f.pos + Vec3(0.f, 0.f, f.height * 0.7f)); }

// ---- Ren ----

bool SignCall::Step(const Vec3& to, float seconds, float arc)
{
	Hero& h = duel.hero;
	const float whole = Dist2D(to, h.pos);
	if (h.warping || h.act == Act::Dead || whole < 1.f) { return false; }
	const int n = std::clamp(static_cast<int>(whole / 25.f) + 1, 2, 60);
	Vec3 last = h.pos, good = h.pos;
	float floor = h.pos.z;
	for (int i = 1; i <= n; ++i)
	{
		const float k = static_cast<float>(i) / static_cast<float>(n);
		Vec3 p = h.pos + Flat(to - h.pos) * k;
		const float g = duel.probe ? duel.probe->Ground(Vec3(p.x, p.y, floor + 110.f), 330.f) : floor;
		const bool ground = g > floor - (arc > 0.f ? 160.f : 60.f) && g < floor + (arc > 0.f ? 100.f : 60.f);
		if (!ground && arc <= 0.f) { break; }          // an edge, or a step too high for his feet
		if (ground) { floor = g; }
		p.z = floor + arc * 4.f * k * (1.f - k);
		if (!duel.Clear(last + Vec3(0.f, 0.f, 90.f), p + Vec3(0.f, 0.f, 90.f))) { break; }
		if (duel.probe && !duel.probe->Free(p + Vec3(0.f, 0.f, 24.f), 26.f, 130.f)) { break; }
		if (duel.boss.Active() && Dist2D(p, duel.boss.centre) > duel.boss.radius) { break; }
		bool taken = false;
		for (const Fighter& f : duel.foes) { taken = taken || (f.Alive() && f.act != Act::Dormant && Dist2D(f.pos, p) < f.radius + h.radius && std::fabs(f.pos.z - floor) < f.height); }
		if (taken && arc <= 0.f && Dist2D(p, h.pos) > 40.f) { break; }
		last = p;
		if (ground && !taken) { good = Vec3(p.x, p.y, floor); }
	}
	if (Dist2D(good, h.pos) < 30.f) { return false; }
	if (!real) { return true; }
	h.warping = true; h.warpFrom = h.pos; h.warpTo = good; h.warpT = 0.f; h.warpSpan = std::max(seconds, 0.05f); h.warpArc = arc;
	return true;
}
bool SignCall::Round(const Fighter& f, float degrees, float seconds, float arc)
{
	if (duel.hero.warping || duel.hero.act == Act::Dead) { return false; }          // a pincer or another step has him
	const float ring = f.radius + duel.hero.radius + 60.f, here = DirYaw(duel.hero.pos - f.pos);
	// Straight there when nothing is in the way, otherwise a little nearer to where he stands.
	for (const float share : {1.f, 0.8f, 0.6f, 0.4f})
	{
		const Vec3 to = f.pos + YawDir(here - degrees * share) * ring;
		const Vec3 was = duel.hero.pos;
		if (!duel.Clear(f.pos + Vec3(0.f, 0.f, 110.f), to + Vec3(0.f, 0.f, 110.f))) { continue; }
		if (Step(to, seconds, std::max(arc, 1.f)) && Dist2D(real ? duel.hero.warpTo : to, to) < 45.f) { return true; }
		if (real) { duel.hero.warping = false; duel.hero.warpArc = 0.f; duel.hero.pos = was; }
	}
	return false;
}
void SignCall::GuardFor(float seconds) { if (real) { duel.signGuard = std::max(duel.signGuard, seconds); } }
void SignCall::Grace(float seconds) { if (real) { duel.hero.invuln = std::max(duel.hero.invuln, seconds); } }
void SignCall::Guard(float amount) { if (real && amount > 0.f) { duel.GuardUp(amount); } }
void SignCall::Heal(float amount) { if (real && amount > 0.f && duel.hero.act != Act::Dead) { duel.HealUp(amount); } }
bool SignCall::Pay(int charges)
{
	if (duel.hero.charges < charges) { return false; }
	if (real) { duel.hero.charges -= charges; }
	return true;
}
void SignCall::Gain(int charges) { if (real) { duel.GainCharge(charges); } }
void SignCall::Trial(int value) { if (real) { duel.TrialMark(weapon, value); } }
float SignCall::Mod(float none, ModEffect e) const { return duel.hero.Current() == weapon ? duel.ModValue(e, none) : none; }
float SignCall::Random(float a, float b) { return duel.rng.R(a, b); }

// ---- The ground and the world ----

GroundMark& SignCall::Line(const Vec3& a, const Vec3& b, float half, float seconds)
{
	std::vector<GroundMark>& all = duel.marks;
	int mine = 0;
	for (const GroundMark& m : all) { mine += m.arm == weapon ? 1 : 0; }
	if (mine >= kMostMarks) { all.erase(std::find_if(all.begin(), all.end(), [this](const GroundMark& m) { return m.arm == weapon; })); }
	GroundMark m;
	m.id = duel.nextId++; m.arm = weapon; m.a = a; m.b = b; m.wide = half; m.life = m.span = seconds;
	all.push_back(m);
	return all.back();
}
GroundMark& SignCall::Patch(const Vec3& at, float radius, float seconds)
{
	Vec3 p = at;
	if (duel.probe) { const float g = duel.probe->Ground(at + Vec3(0.f, 0.f, 60.f), 400.f); if (g > -1e8f) { p.z = g; } }
	return Line(p, p, radius, seconds);
}
void SignCall::Lift() { duel.marks.erase(std::remove_if(duel.marks.begin(), duel.marks.end(), [this](const GroundMark& m) { return m.arm == weapon; }), duel.marks.end()); }
bool SignCall::Sun() const { return !duel.raining && !duel.freezing && duel.Clear(duel.hero.pos + Vec3(0.f, 0.f, 190.f), duel.hero.pos + Vec3(0.f, 0.f, 5000.f)); }
uint32_t SignCall::Under() const
{
	if (!duel.probe) { return 0; }
	const RayHit h = duel.probe->Ray(duel.hero.pos + Vec3(0.f, 0.f, 40.f), duel.hero.pos - Vec3(0.f, 0.f, 60.f));
	return h.hit ? h.tags : 0u;
}
RayHit SignCall::Trace(const Vec3& from, const Vec3& to) const { return duel.probe ? duel.probe->Ray(from, to) : RayHit(); }
float SignCall::Floor(const Vec3& from, float drop) const { return duel.probe ? duel.probe->Ground(from, drop) : from.z; }
bool SignCall::Ask(const char* tag, const Vec3& at, float reach, WorldThing& out) const
{
	ThingAsk q;
	q.tag = tag; q.at = at; q.reach = reach; q.by = weapon;
	return duel.things && duel.things->Answer(q, out);
}
bool SignCall::Use(const WorldThing& t, const Vec3& dir)
{
	ThingAsk q;
	q.tag = t.tag; q.at = t.pos; q.by = weapon; q.act = true; q.id = t.id; q.dir = dir;
	WorldThing out = t;
	return real && duel.things && duel.things->Answer(q, out);
}

bool SignCall::Fall()
{
	Hero& h = duel.hero;
	const bool open = h.act == Act::Free || h.act == Act::Guard || (h.act == Act::Attack && h.mv && !h.heavyMove && h.t >= h.mv->chainAt);
	if (!in.airborne || in.mounted || in.traversing || h.warping || duel.plunging || !open || duel.Has(Ability::Rainfall)) { return false; }
	if (!real) { return true; }
	duel.HeroEnter(Act::Charge, 9.f);
	duel.plunging = true; duel.plungePillar = false;
	h.push = {};
	return true;
}

// ---- A melee weapon ----

bool MeleeCall::Swing(const Move& m, bool isHeavy, bool isFinisher, float times, float speed)
{
	// Out of a pincer only when the echo has had its turn. It ends fights with every weapon.
	const bool closing = duel.hero.act == Act::Pincer && duel.hero.t >= Tune().pincerTime && duel.pincerHeld != 1 && duel.pincerHeld != 2;
	if (!SignRun::Free(duel) && !closing) { return false; }
	const Move next = m;             // it may be the one he is in
	duel.plunging = false;
	duel.signAgain = true;
	duel.HeroBegin(next, in, isHeavy, isFinisher, times * Mod(1.f, ModEffect::SignForce), speed);
	duel.signAgain = false;
	return true;
}
void MeleeCall::Stop() { if (duel.hero.act == Act::Attack) { duel.HeroEnter(Act::Free, 0.f); } }
void MeleeCall::Wait() { duel.signWait = true; }
void MeleeCall::Walk(float share) { duel.hero.control = share; }
void MeleeCall::Steer(const Vec3& to, float speed) { const Vec3 d = Norm(Flat(to)); duel.hero.push.x = d.x * speed; duel.hero.push.y = d.y * speed; }

// ---- When it is asked ----

bool SignRun::Free(const Duel& d)
{
	switch (d.hero.act) { case Act::Free: case Act::Guard: case Act::Attack: case Act::Charge: case Act::Dodge: case Act::Sheathe: return !d.given.traversing; case Act::Roll: return d.hero.loose && !d.given.traversing; default: return false; }
}

void SignRun::ForgetOne(Duel& d, Weapon w)
{
	SignMemory& m = d.memory[static_cast<int>(w)];
	const int kept = m.kept;
	m = SignMemory();
	m.kept = kept;
}
void SignRun::Forget(Duel& d, bool all)
{
	for (int i = 0; i < kWeapons; ++i) { ForgetOne(d, static_cast<Weapon>(i)); if (all) { d.memory[i].kept = 0; } }
	d.marks.clear(); d.signClash.clear();
	d.signGuard = d.signHaste = d.signHeld[0] = d.signHeld[1] = 0.f; d.signHits = 0;
	d.signWall = d.signAgain = d.signWait = d.signFlash = d.signNoGuard = false;
	for (Fighter& f : d.foes) { f.pinned = f.dazed = f.unarmed = f.slow = 0.f; }
	if (all) { d.signHand = Weapon::Count; d.given = HeroInput(); }
}
void SignRun::Broken(Duel& d) { for (SignMemory& m : d.memory) { m.off = m.row = 0; } }

void SignRun::Before(Duel& d, HeroInput& in)
{
	Hero& h = d.hero;
	d.given = in;
	if (in.crouched) { for (const GroundMark& m : d.marks) { if (m.hides && m.Holds(h.pos)) { d.covered = in.covered = true; d.seen = std::min(d.seen, 0.1f); } } }
	const Weapon w = h.Current();
	const MeleeSign& s = MeleeOf(w);
	if (s.press && Free(d) && !in.traversing)
	{
		const auto Used = [&](Button b, bool heavy) { MeleeCall c(d, d.given, w); c.button = b; c.heavy = heavy; c.combo = h.combo; c.held = heavy ? d.signHeld[1] : d.signHeld[0]; return s.press(c); };
		if (in.light && Used(Button::Light, false)) { in.light = false; }
		if (in.heavy && Used(Button::Heavy, true)) { in.heavy = in.heavyHeld = false; }
		if (in.guardHeld && !d.wasGuard && !d.signNoGuard && Used(Button::Guard, false)) { d.signNoGuard = true; }
		if (in.dodge && Used(Button::Dodge, false)) { in.dodge = false; }
		if (in.sheathe && Used(Button::Sheathe, false)) { in.sheathe = false; }
	}
	if (s.echo && in.echo && Free(d) && !in.traversing) { MeleeCall c(d, d.given, w); if (s.echo(c)) { in.echo = in.echoHeld = false; } }
	// A guard that was used up stays used until the button comes up.
	d.signNoGuard = d.signNoGuard && in.guardHeld;
	if (d.signNoGuard) { in.guard = in.guardHeld = false; }
}

void SignRun::After(Duel& d, float dt, const HeroInput& in)
{
	Hero& h = d.hero;
	if (d.signWait) { h.vel = {}; }
	d.signWait = false;
	d.signGuard = std::max(0.f, d.signGuard - dt); d.signHaste = std::max(0.f, d.signHaste - dt);

	const Weapon w = h.Current();
	if (w != d.signHand)
	{
		const Weapon was = d.signHand;
		d.signHand = w;
		if (was < Weapon::Count)
		{
			const MeleeSign& old = MeleeOf(was);
			if (old.swap) { MeleeCall c(d, d.given, was); c.on = false; old.swap(c); }
			if (!SheetOf(was).sign.keep && !SheetOf(was).shot.keep) { ForgetOne(d, was); }
		}
		d.signHeld[0] = d.signHeld[1] = 0.f;
		if (MeleeOf(w).swap) { MeleeCall c(d, d.given, w); c.on = true; MeleeOf(w).swap(c); }
	}
	for (int i = 0; i < kWeapons; ++i)
	{
		SignMemory& m = d.memory[i];
		for (float& t : m.clock) { t = std::max(0.f, t - dt); }
		if (m.armed > 0.f && (m.armed -= dt) <= 0.f) { m.armed = 0.f; d.Emit(Ev::Sign, h.pos + Vec3(0.f, 0.f, 120.f), {}, i, static_cast<int>(Beat::Faded)); }
	}
	if (h.act != Act::Dead)
	{
		const MeleeSign& s = MeleeOf(w);
		for (int i = 0; i < 2; ++i)
		{
			const bool down = i ? in.heavyHeld : in.lightHeld;
			const float was = d.signHeld[i];
			if (down) { d.signHeld[i] += dt; } else { d.signHeld[i] = 0.f; }
			if (in.traversing || (!down && was <= 0.f)) { continue; }
			void (*hook)(MeleeCall&) = down ? s.hold : s.release;
			if (hook) { MeleeCall c(d, d.given, w); c.heavy = i == 1; c.held = down ? d.signHeld[i] : was; c.dt = dt; c.combo = h.combo; hook(c); }
		}
		if (s.fall && h.act == Act::Charge && d.plunging) { MeleeCall c(d, d.given, w); c.dt = dt; c.plunge = c.heavy = true; s.fall(c); }
		if (s.tick) { MeleeCall c(d, d.given, w); c.dt = dt; c.combo = h.combo; c.hits = d.signHits; s.tick(c); }
		if (IsRanged(w)) { const RangedSign& r = Sign(w); if (r.tick) { RangedCall c(d, d.given, GetRanged(w), w); c.dt = dt; r.tick(c); } }
	}
	Marks(d, dt);
}

void SignRun::Marks(Duel& d, float dt)
{
	for (size_t i = 0; i < d.marks.size(); ++i)
	{
		d.marks[i].life -= dt;
		if (d.marks[i].life <= 0.f) { continue; }
		const int id = d.marks[i].id;
		const Weapon w = d.marks[i].arm;
		const auto Here = [&d, id] { return std::find_if(d.marks.begin(), d.marks.end(), [id](const GroundMark& m) { return m.id == id; }); };
		for (size_t k = 0; k < d.foes.size(); ++k)
		{
			Fighter& f = d.foes[k];
			auto m = Here();
			if (m == d.marks.end() || static_cast<int>(m->met.size()) >= m->most) { break; }
			if (!f.Alive() || f.act == Act::Dormant || f.kind == Foe::Copy || !m->Holds(f.pos, f.radius * 0.5f)) { continue; }
			if (m->slows && !f.IsBoss()) { f.slow = std::max(f.slow, 0.25f); }
			if (std::find(m->met.begin(), m->met.end(), f.id) != m->met.end()) { continue; }
			m->met.push_back(f.id);
			const MeleeSign& s = MeleeOf(w);
			const RangedSign& r = Sign(w);
			if (!s.cross && !r.cross) { continue; }
			d.Emit(Ev::Sign, f.pos, {}, static_cast<int>(w), static_cast<int>(Beat::Crossed), static_cast<float>(f.id));
			// The hook may lay another mark or take this one up, so it works on a copy.
			GroundMark copy = *m;
			if (s.cross) { MeleeCall c(d, d.given, w); c.foe = &f; c.mark = &copy; c.at = f.pos; s.cross(c); }
			else { RangedCall c(d, d.given, GetRanged(w), w); c.foe = &f; c.mark = &copy; c.at = f.pos; r.cross(c); }
			m = Here();
			if (m != d.marks.end()) { *m = copy; }
		}
		const auto m = Here();
		if (m == d.marks.end()) { --i; continue; }
		if (static_cast<int>(m->met.size()) >= m->most) { m->life = 0.f; }
	}
	d.marks.erase(std::remove_if(d.marks.begin(), d.marks.end(), [](const GroundMark& m) { return m.life <= 0.f; }), d.marks.end());
}

void SignRun::Foe(Duel&, Fighter& f, float dt)
{
	if (f.pinned <= 0.f && f.dazed <= 0.f && f.unarmed <= 0.f && f.slow <= 0.f) { return; }
	if (f.IsBoss()) { f.pinned = f.dazed = f.unarmed = f.slow = 0.f; return; }
	if (f.slow > 0.f)
	{
		f.vel = f.vel * 0.55f;
		// The warning before a blow lasts longer. It never runs backwards over the blow itself.
		if (SignCall::Winding(f) && f.t < f.mv->FirstHit() - 0.05f) { f.t -= dt * 0.35f; }
	}
	if (f.pinned > 0.f) { f.vel = {}; }
	if (f.dazed > 0.f || f.unarmed > 0.f) { f.cool = std::max(f.cool, 0.15f); }
	for (float* t : {&f.pinned, &f.dazed, &f.unarmed, &f.slow}) { *t = std::max(0.f, *t - dt); }
}

// ---- Cutting ----

namespace
{
/** Everything a call says about the swing he is in. */
void Fill(MeleeCall& c)
{
	Hero& h = c.Ren();
	c.heavy = h.heavyMove; c.finisher = h.finisherMove; c.counter = h.countering; c.power = h.power; c.rate = h.rate; c.mounted = c.in.mounted; c.sprint = c.in.sprinting;
	c.combo = h.heavyMove ? 0 : std::max(0, h.combo - 1) % 3 + 1;
}
} // namespace

void SignRun::Swing(Duel& d, const HeroInput& in)
{
	Hero& h = d.hero;
	d.signHits = 0; d.signWall = false; d.signClash.clear(); d.signWait = false;
	const bool flash = d.signFlash;
	d.signFlash = false;
	if (d.signHaste > 0.f) { h.rate *= d.ModValue(ModEffect::SignHaste, 1.f); d.signHaste = 0.f; }
	const Weapon w = h.Current();
	const MeleeSign& s = MeleeOf(w);
	if (!s.swing || d.signAgain) { return; }
	MeleeCall c(d, in, w);
	Fill(c);
	c.combo = h.heavyMove ? 0 : h.combo % 3 + 1;
	c.move = &h.custom; c.plunge = d.plunging; c.held = d.signHeld[h.heavyMove ? 1 : 0]; c.perfect = flash;
	c.foe = d.Find(d.lockId);
	s.swing(c);
	if (h.mv != &h.custom) { return; }
	h.power = c.power; h.rate = c.rate; h.hold = h.custom.total; h.heavyMove = c.heavy;
}

bool SignRun::Strike(Duel& d, Fighter& f, ab::Strike& blow, float& times, int index)
{
	const uint64_t key = (static_cast<uint64_t>(d.hero.serial) << 6) | static_cast<uint64_t>(index & 63);
	if (std::find(f.hitBy.begin(), f.hitBy.end(), key) != f.hitBy.end()) { return false; }
	const Weapon w = d.hero.Current();
	const MeleeSign& s = MeleeOf(w);
	const uint32_t serial = d.hero.serial;
	if (s.clash && SignCall::Swinging(f) && std::find(d.signClash.begin(), d.signClash.end(), f.id) == d.signClash.end())
	{
		d.signClash.push_back(f.id);
		MeleeCall c(d, d.given, w);
		Fill(c);
		c.plunge = d.plunging; c.foe = &f; c.blow = &blow; c.hits = d.signHits; c.at = Mix(d.hero.pos, f.pos, 0.6f) + Vec3(0.f, 0.f, 120.f);
		s.clash(c);
	}
	if (s.strike)
	{
		MeleeCall c(d, d.given, w);
		Fill(c);
		c.plunge = d.plunging; c.foe = &f; c.blow = &blow; c.hits = d.signHits; c.power = times; c.wasAware = f.aware; c.at = Mix(d.hero.pos, f.pos, 0.75f) + Vec3(0.f, 0.f, std::min(120.f, f.height * 0.5f));
		s.strike(c);
		times = c.power;
		if (c.bare) { f.bare = std::max(f.bare, 0.02f); }
		if (c.spare) { f.hitBy.push_back(key); return false; }
	}
	return d.hero.serial == serial && f.Alive();
}

void SignRun::Hit(Duel& d, Fighter& f, const ab::Strike& blow, bool turned, float before, bool open, bool aware)
{
	++d.signHits;
	const Weapon w = d.hero.Current();
	const MeleeSign& s = MeleeOf(w);
	if (!s.hit) { return; }
	ab::Strike copy = blow;
	MeleeCall c(d, d.given, w);
	Fill(c);
	c.plunge = d.plunging; c.foe = &f; c.blow = &copy; c.hits = d.signHits; c.dealt = before - f.hp; c.killed = !f.Alive(); c.turned = turned; c.broke = !open && f.Open(); c.wasAware = aware;
	c.at = Mix(d.hero.pos, f.pos, 0.75f) + Vec3(0.f, 0.f, std::min(120.f, f.height * 0.5f)); c.dir = Norm(Flat(f.pos - d.hero.pos));
	s.hit(c);
}

void SignRun::Wall(Duel& d, const ab::Strike& k, float part)
{
	const Weapon w = d.hero.Current();
	const MeleeSign& s = MeleeOf(w);
	if (!s.wall || d.signWall || !d.probe || k.shape == Shape::Shot || k.shape == Shape::Ring) { return; }
	const Vec3 from = d.hero.pos + Vec3(0.f, 0.f, 115.f), way = YawDir(d.hero.yaw + (k.shape == Shape::Arc ? Lerp(k.a0, k.a1, part) : 0.f));
	const float reach = k.shape == Shape::Disc ? k.a0 + k.reach * 0.6f : k.reach * 0.85f;
	const RayHit h = d.probe->Ray(from, from + way * reach);
	if (!h.hit || h.normal.z > 0.6f) { return; }
	d.signWall = true;
	MeleeCall c(d, d.given, w);
	Fill(c);
	c.plunge = d.plunging; c.at = h.pos; c.normal = h.normal; c.dir = way; c.surface = h.tags; c.hits = d.signHits;
	s.wall(c);
}

void SignRun::Cut(Duel& d, const HeroInput& in)
{
	const Weapon w = d.hero.Current();
	const MeleeSign& s = MeleeOf(w);
	const uint32_t serial = d.hero.serial;
	const Fighter* last = d.Find(d.lastHitFoe);
	if (d.hero.heavyMove && d.hero.finisherMove && d.finisherLanded && !IsRanged(w) && last && last->kind != Foe::Dummy && PlainTrial(w))
	{
		// Until it has an art of its own its trial is three finishers in one fight.
		d.TrialMark(w, ++d.memory[static_cast<int>(w)].off);
	}
	for (void (*hook)(MeleeCall&) : {d.signHits == 0 && !d.signWall ? s.miss : nullptr, s.cut})
	{
		if (!hook || d.hero.serial != serial) { continue; }
		MeleeCall c(d, in, w);
		Fill(c);
		c.plunge = d.plunging; c.hits = d.signHits; c.dir = YawDir(d.hero.yaw); c.at = d.hero.pos + c.dir * 150.f; c.foe = d.Find(d.lastHitFoe);
		hook(c);
	}
}

// ---- Keeping them off ----

bool SignRun::Block(Duel& d, ab::Strike& blow, const Vec3& dir, Fighter* by, Shot* shot)
{
	const Weapon w = d.hero.Current();
	const MeleeSign& s = MeleeOf(w);
	if (!s.block) { return false; }
	MeleeCall c(d, d.given, w);
	c.foe = by; c.blow = &blow; c.shot = shot; c.dir = dir; c.at = d.hero.pos - dir * 60.f + Vec3(0.f, 0.f, 120.f); c.heavy = (blow.flags & SF_Heavy) != 0;
	if (!s.block(c)) { return false; }
	if (shot && !shot->hero) { shot->life = 0.f; }
	d.Emit(Ev::Block, c.at, dir, by ? by->id : -1, 0, 0.f);
	return true;
}
void SignRun::Parry(Duel& d, const ab::Strike& blow, const Vec3& dir, Fighter* by, Shot* shot)
{
	const Weapon w = d.hero.Current();
	const MeleeSign& s = MeleeOf(w);
	if (!s.parry) { return; }
	ab::Strike copy = blow;
	MeleeCall c(d, d.given, w);
	c.foe = by; c.blow = &copy; c.shot = shot; c.dir = dir; c.at = d.hero.pos - dir * 60.f + Vec3(0.f, 0.f, 120.f); c.heavy = (blow.flags & SF_Heavy) != 0;
	c.perfect = d.hero.sinceGuard < 0.5f * (Tune().parryWindow + Tune().parryExtra);
	s.parry(c);
}
bool SignRun::Dodge(Duel& d, const HeroInput& in, const Vec3& dir, float& dash, float& grace)
{
	const Weapon w = d.hero.Current();
	const MeleeSign& s = MeleeOf(w);
	if (!s.dodge) { return false; }
	MeleeCall c(d, in, w);
	const float right = Dot(dir, YawRight(d.hero.yaw));
	c.dir = dir; c.side = right > 0.6f ? 1 : right < -0.6f ? -1 : 0; c.back = Dot(dir, YawDir(d.hero.yaw)) < -0.6f; c.combo = d.hero.combo;
	const bool own = s.dodge(c);
	dash = c.dash; grace = c.grace;
	return own;
}
void SignRun::Evade(Duel& d, const ab::Strike& blow, Fighter* by, Shot* shot)
{
	const Weapon w = d.hero.Current();
	const MeleeSign& s = MeleeOf(w);
	if (!s.evade || d.hero.sinceDodge > 0.45f) { return; }     // he is untouchable for other reasons too
	ab::Strike copy = blow;
	MeleeCall c(d, d.given, w);
	c.foe = by; c.blow = &copy; c.shot = shot; c.at = d.hero.pos;
	s.evade(c);
}
bool SignRun::Incoming(Duel& d, Shot& shot)
{
	for (const GroundMark& m : d.marks) { if (m.stops && m.Holds(shot.pos)) { d.Emit(Ev::Block, shot.pos, Norm(shot.vel), -1, 3); return true; } }
	const Weapon w = d.hero.Current();
	const MeleeSign& s = MeleeOf(w);
	const Vec3 to = d.hero.pos + Vec3(0.f, 0.f, 100.f) - shot.pos;
	if (!s.incoming || d.hero.act == Act::Dead || Len(to) > 300.f || Dot(to, shot.vel) <= 0.f) { return false; }
	MeleeCall c(d, d.given, w);
	c.shot = &shot; c.foe = d.Find(shot.from); c.at = shot.pos; c.dir = Norm(shot.vel);
	return s.incoming(c);
}

// ---- Echo and end ----

void SignRun::Pincer(Duel& d, int part, Fighter*& f, ab::Strike* blow)
{
	const Weapon w = d.hero.Current();
	const MeleeSign& s = MeleeOf(w);
	if (!s.pincer) { return; }
	MeleeCall c(d, d.given, w);
	c.foe = f; c.blow = blow; c.at = f ? f->pos : d.hero.pos;
	s.pincer(c, part);
	if (part == 2 && c.foe && c.foe->Alive()) { f = c.foe; }
}
void SignRun::Stance(Duel& d, Weapon w, bool on)
{
	const MeleeSign& s = MeleeOf(w);
	if (!s.stance) { return; }
	MeleeCall c(d, d.given, w);
	c.on = on;
	s.stance(c);
}
void SignRun::Kill(Duel& d, Fighter& f, bool finisher, Way way, bool gentle)
{
	if (d.striking != Weapon::Count && IsRanged(d.striking)) { return; }
	const Weapon w = d.hero.Current();
	const MeleeSign& s = MeleeOf(w);
	if (!s.kill || d.signKill) { return; }        // what falls to the hook itself does not ask it again
	MeleeCall c(d, d.given, w);
	Fill(c);
	c.foe = &f; c.finisher = finisher; c.way = way; c.gentle = gentle; c.at = f.pos;
	for (const Fighter& g : d.foes) { c.heard = c.heard || (g.id != f.id && g.Alive() && !g.asleep && g.act != Act::Dormant && ((g.aware && Dist(g.pos, f.pos) < 2000.f) || (way == Way::None && Dist(g.pos, f.pos) < 1000.f))); }
	d.signKill = true;
	s.kill(c);
	d.signKill = false;
}
} // namespace ab
