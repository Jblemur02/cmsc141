// The path of Reach in a fight: a steadied aim, a buckle, a throw over cover, a blade called back, bells, ties and plates, and a step between two shots.
#include "ReachRun.h"
#include "ab/SignCall.h"

namespace ab
{
namespace
{
constexpr float kBuckleWide = 15.f;      // how near the line has to pass
constexpr float kBankHold = 0.92f;       // what a plate leaves of the speed
constexpr float kLatchTurn = 30.f, kFoeTurn = 17.f;   // degrees it is helped onto a latch and onto a body
bool Blade(Style s) { return s == Style::Thrown || s == Style::Chakram; }
float Beside(const Vec3& p, const Vec3& on, const Vec3& dir) { const Vec3 to = p - on; return Len(to - dir * Dot(to, dir)); }
/** The start of a flight that takes `t` seconds to `to` and falls by `fall`. */
Vec3 Throw(const Vec3& from, const Vec3& to, float t, float fall) { return (to - from) * (1.f / t) + Vec3(0.f, 0.f, 0.5f * fall * t); }
} // namespace

bool ReachRun::Lined(Duel& d, float dt, const HeroInput& in)
{
	AimState& a = d.hero.aim;
	if (!in.aim || a.hip || a.raise < 1.f || !d.Has(Ability::SightLine)) { a.held = 0.f; return false; }
	const bool was = a.held >= kLineUp;
	a.held += dt;
	if (!was && a.held >= kLineUp) { d.Emit(Ev::Reach, d.Muzzle(in), YawDir(in.aimYaw), static_cast<int>(ReachCue::Lined)); }
	return a.held >= kLineUp;
}

void ReachRun::Arc(const Duel& d, const HeroInput& in, Shot& s)
{
	const RangedDef& r = GetRanged(s.arm);
	if (!Blade(r.style) || !d.Has(Ability::ShallowArc)) { return; }
	int over = -1;
	d.SightPoint(in, s.pos, true, &over);
	const Fighter* f = d.Find(over);
	if (!f) { return; }
	// Only over what he can see past: the head has to be in sight.
	const Vec3 eye = Len(in.eye) > 1.f ? in.eye : s.pos, head = f->pos + Vec3(0.f, 0.f, f->height * 0.94f), to = f->pos + Vec3(0.f, 0.f, f->height * 0.70f);
	const float far = Dist(s.pos, to), speed = Len(s.vel);
	if (far > r.reach || speed < 1.f || !d.Clear(eye, head)) { return; }
	const auto Lands = [&](Shot t, float step) { Duel::Contact c; for (int i = 0; i < 60; ++i) { if (d.Advance(t, step, c, true)) { return c.foe == over; } } return false; };
	if (Lands(s, std::max(far / speed, 0.05f) / 20.f)) { return; }
	for (const float high : {50.f, 85.f, 125.f, 175.f, 235.f})
	{
		Shot t = s;
		const float time = far / speed * 1.15f + 0.012f * std::sqrt(high);
		t.fall = 8.f * high / (time * time);
		t.vel = Throw(s.pos, to, time, t.fall);
		t.arched = true;
		if (!Lands(t, time / 24.f)) { continue; }
		s = t;
		return;
	}
}

void ReachRun::Loosed(Duel& d, const HeroInput& in)
{
	Hero& h = d.hero;
	h.aim.held = 0.f;
	const RangedDef& r = GetRanged(h.Current());
	const Vec3 right = YawRight(in.aimYaw);
	const float side = Dot(Flat(in.move), right), since = std::min(h.sinceDodge, h.sinceRoll);
	// Long enough to raise the weapon and draw it once after the dodge, and not for a second shot.
	if (!d.Has(Ability::VolleyStep) || in.mounted || in.airborne || in.traversing || std::fabs(side) < 0.35f || h.aim.stepped || since > 0.95f + r.raise + r.draw) { return; }
	h.aim.stepped = true;
	const Vec3 way = right * (side > 0.f ? 1.f : -1.f);
	h.push = way * 1750.f;
	h.invuln = std::max(h.invuln, 0.10f);
	d.Emit(Ev::Reach, h.pos, way, static_cast<int>(ReachCue::Step));
}

// --- Bodies ----------------------------------------------------------------------------------------------------------
Vec3 ReachRun::BuckleAt(const Fighter& f) { return f.pos + YawDir(f.yaw) * (f.radius * 0.8f) + YawRight(f.yaw) * -12.f + Vec3(0.f, 0.f, f.height * 0.74f); }
bool ReachRun::Strapped(const Duel& d, const Fighter& f) { return d.Has(Ability::Pinpoint) && SignCall::Shielded(f) && f.Alive() && f.act != Act::Dormant && f.strap <= 0.f && f.bare <= 0.f && !f.Open(); }
bool ReachRun::Buckle(const Duel& d, const Shot& s, const Fighter& f)
{
	if (!Strapped(d, f) || s.lure || s.home || s.echo || std::fabs(Wrap180(DirYaw(Flat(-s.vel)) - f.yaw)) >= 70.f) { return false; }
	return Beside(BuckleAt(f), s.touch, Norm(s.vel)) < kBuckleWide + s.radius * 0.25f;
}
void ReachRun::Unbuckle(Duel& d, const Shot& s, Fighter& f)
{
	if (!Buckle(d, s, f)) { return; }
	f.bare = f.IsBoss() ? kUnbuckledBoss : kUnbuckled;
	f.strap = f.bare + (f.IsBoss() ? 9.f : 3.f);
	d.Emit(Ev::Reach, BuckleAt(f), YawDir(f.yaw), static_cast<int>(ReachCue::Buckle), f.id, f.bare);
}

bool ReachRun::Diving(const Fighter& f)
{
	if (f.act != Act::Attack || !f.mv || f.mv->strikes.empty()) { return false; }
	// A leap is short. A long charge runs along the ground, and no arrow stops that.
	const bool leap = f.mv->clip == Clip::Plunge || (f.mv->clip == Clip::Charge && f.mv->total < 1.6f && f.kind == Foe::Hound);
	return leap && f.t > f.mv->FirstHit() * 0.35f && f.t < f.mv->LastHit();
}
void ReachRun::Ground(Duel& d, const Shot& s, Fighter& f, bool dived)
{
	if (!dived || s.echo || !d.Has(Ability::Skyward) || !f.Alive() || f.Open() || f.act == Act::Dormant) { return; }
	d.FoeEnter(f, Act::Reel, f.IsBoss() ? 1.0f : 1.5f);
	f.cool = std::max(f.cool, 0.6f);
	if (!f.giant) { f.push = Norm(Flat(s.vel)) * (f.IsBoss() ? 260.f : 480.f); }
	d.Emit(Ev::Reach, f.pos + Vec3(0.f, 0.f, f.height * 0.6f), Norm(s.vel), static_cast<int>(ReachCue::Dive), f.id);
}

void ReachRun::Pass(Duel& d, Shot& s, const Fighter& f, bool opened)
{
	if (!opened || !s.charged || s.lane || s.home || s.echo || s.pierce > 0 || !d.Has(Ability::ClearLane)) { return; }
	s.lane = true; s.pierce = 1;
	d.Emit(Ev::Reach, s.pos, Norm(s.vel), static_cast<int>(ReachCue::Lane), f.id);
}

const char* ReachRun::Hint(const Duel& d, const Shot& s, const Fighter& f)
{
	if (Buckle(d, s, f)) { return "On the buckle"; }
	if (d.Has(Ability::Skyward) && Diving(f)) { return "Brings it down"; }
	if (d.Has(Ability::ClearLane) && f.Open() && s.charged && !s.lane && s.pierce <= 0) { return "Goes through"; }
	return s.banked ? "Off the plate" : s.arched ? "Over the cover" : "";
}

// --- What hangs in the world --------------------------------------------------------------------------------------------
bool ReachRun::Bounce(const Duel& d, Shot& s, const Vec3& a, const Vec3& b, const RayHit& wall, Vec3& at, Vec3& normal)
{
	if (s.banked || !s.charged || s.home || s.lure || d.spots.empty() || !d.Has(Ability::BankShot)) { return false; }
	for (const ReachSpot& p : d.spots)
	{
		if (p.kind != SpotKind::Plate) { continue; }
		const float from = Dot(a - p.pos, p.face), to = Dot(b - p.pos, p.face);
		if (from < 0.f || to >= 0.f) { continue; }
		const Vec3 meet = Mix(a, b, from / std::max(from - to, 1e-4f)), off = meet - p.pos;
		if (std::fabs(off.z) > p.tall || std::fabs(Dot(off, YawRight(DirYaw(p.face)))) > p.wide || (wall.hit && Dist(a, meet) > wall.dist + 1.f)) { continue; }
		const Vec3 v = s.vel - p.face * (2.f * Dot(s.vel, p.face)), out = Norm(v);
		const float speed = Len(s.vel) * kBankHold;
		// A disc would turn home behind the plate. Struck like this it spins as on the first metre.
		s.flown = GetRanged(s.arm).style == Style::Chakram ? 0.f : s.flown + Dist(a, meet);
		s.pos = meet + p.face * 2.f; s.vel = out * speed; s.banked = true; s.last = -1;
		// What he meant to reach is nearer to the line than anything else, and the plate was hung for the latch.
		Vec3 mark;
		float least = kLatchTurn;
		bool found = false;
		const auto Off = [&](const Vec3& q) { return std::acos(Clamp(Dot(Norm(q - s.pos), out), -1.f, 1.f)) / kDeg; };
		for (const ReachSpot& q : d.spots) { if (q.kind == SpotKind::Latch && !q.done && Dist(q.pos, s.pos) < 3200.f && Off(q.pos) < least && d.Clear(s.pos, q.pos + Norm(s.pos - q.pos) * 6.f)) { least = Off(q.pos); mark = q.pos; found = true; } }
		if (!found)
		{
			least = kFoeTurn;
			for (const Fighter& f : d.foes)
			{
				if (!f.Alive() || f.act == Act::Dormant || (f.hidden && f.reveal <= 0.f && !f.aware)) { continue; }
				const Vec3 q = f.pos + Vec3(0.f, 0.f, f.height * 0.6f);
				if (Dist(q, s.pos) > 3200.f || Off(q) >= least || !d.Clear(s.pos, q)) { continue; }
				least = Off(q); mark = q; found = true;
			}
		}
		if (found) { s.vel = Throw(s.pos, mark, std::max(Dist(s.pos, mark) / std::max(speed, 1.f), 0.02f), s.fall); }
		at = meet; normal = p.face;
		return true;
	}
	return false;
}

/** The first bell, tie or latch on this stretch that the shot can do something to. */
const ReachSpot* ReachRun::Nearest(const Duel& d, const Shot& s, const Vec3& from, const Vec3& to, Vec3& at)
{
	if (d.spots.empty() || s.home) { return nullptr; }
	const ReachSpot* best = nullptr;
	float first = 1e9f;
	for (const ReachSpot& p : d.spots)
	{
		if (p.done || p.kind == SpotKind::Plate) { continue; }
		if (p.kind == SpotKind::Bell ? !d.Has(Ability::BellRinger) : p.kind == SpotKind::Tie ? s.lure || !d.Has(Ability::CutCord) : !s.banked) { continue; }
		Vec3 c1, c2;
		if (SegSeg(from, to, p.pos, p.pos + Vec3(0.f, 0.f, 0.1f), c1, c2) > p.radius + s.radius * 0.5f) { continue; }
		const float gone = Dist(from, c1);
		if (gone < first) { first = gone; best = &p; at = c1; }
	}
	return best;
}

bool ReachRun::Shows(const Duel& d, const Shot& s, const Vec3& from, Foresight& out)
{
	Vec3 at;
	const ReachSpot* p = Nearest(d, s, from, s.pos, at);
	if (!p) { return false; }
	out.land = at; out.foe = -1; out.why = "";
	out.fate = p->kind == SpotKind::Bell ? Fate::Lure : Fate::Hit;
	out.hint = p->kind == SpotKind::Bell ? "Rings the bell" : p->kind == SpotKind::Tie ? "Cuts the tie" : "Opens the locker";
	return true;
}

bool ReachRun::Meets(Duel& d, Shot& s, const Vec3& from)
{
	Vec3 at;
	const ReachSpot* p = Nearest(d, s, from, s.pos, at);
	if (!p) { return false; }
	const int n = static_cast<int>(p - d.spots.data());
	const ReachSpot spot = *p;
	d.spots[static_cast<size_t>(n)].done = true;
	const Vec3 dir = Norm(s.vel);
	d.spotHits.push_back({spot.kind, spot.id, spot.pos, dir, s.arm});
	d.Emit(Ev::Reach, spot.pos, dir, static_cast<int>(spot.kind == SpotKind::Bell ? ReachCue::Bell : spot.kind == SpotKind::Tie ? ReachCue::Tie : ReachCue::Latch), spot.id);
	s.landed = true;
	if (spot.kind == SpotKind::Tie) { return false; }     // straight through it, and on
	if (spot.kind == SpotKind::Bell)
	{
		// Everybody who does not know where he is goes to see who rang it, and a search that has begun goes there first.
		d.noises.push_back({spot.pos, kBellHeard, true});
		for (Fighter& f : d.foes) { if (f.Alive() && !f.aware && !f.errand && f.mind == Mind::Search && Dist2D(f.pos, spot.pos) < kBellHeard) { f.lead = f.goal = spot.pos; f.idle = 0.f; } }
	}
	s.pos = at;
	if (s.infused) { d.Kindle(s, nullptr, at); s.infused = false; }
	if (GetRanged(s.arm).style == Style::Chakram) { s.home = true; s.last = -1; s.serial = d.nextSerial++; s.pierce = 9; s.fall = 0.f; s.vel = s.vel * -1.f; return true; }
	s.life = 0.f;
	if (s.echo || s.lure || !GetAmmo(s.ammo).recover) { return true; }
	// It falls at the foot of the thing.
	Vec3 down = at - Norm(Flat(dir)) * 40.f;
	const float g = d.probe ? d.probe->Ground(down, 1500.f) : 0.f;
	if (g > -1e8f) { down.z = g + 3.f; }
	d.Leave(s, down, YawDir(DirYaw(dir) + 70.f), nullptr, false, 130.f);
	return true;
}

void ReachRun::Crash(Duel& d, const Vec3& at)
{
	Strike k;
	k.shape = Shape::Disc; k.reach = 170.f; k.damage = 95.f; k.guard = 90.f; k.push = 420.f; k.flags = SF_Heavy | SF_Spirit;
	const uint32_t serial = d.nextSerial++;
	for (size_t i = 0; i < d.foes.size(); ++i)
	{
		Fighter& f = d.foes[i];
		if (!f.Alive() || f.act == Act::Dormant || Dist2D(f.pos, at) > 150.f + f.radius || std::fabs(f.pos.z - at.z) > 220.f) { continue; }
		if (d.HurtFoe(f, k, at, serial, 0, false, 1.f, 1.f) && f.Alive() && !f.IsBoss() && !f.Open()) { d.FoeEnter(f, Act::Reel, 1.8f); }
	}
	d.noises.push_back({at, 2600.f, true});
	d.Emit(Ev::Reach, at, {0.f, 0.f, 1.f}, static_cast<int>(ReachCue::Crash));
}

// --- Return Flight -----------------------------------------------------------------------------------------------------
const Stuck* ReachRun::Missed(const Duel& d)
{
	if (!Blade(GetRanged(d.hero.Current()).style) || !d.Has(Ability::ReturnFlight)) { return nullptr; }
	for (const Shot& s : d.shots) { if (s.back && s.life > 0.f) { return nullptr; } }     // one at a time
	for (size_t i = d.lodged.size(); i-- > 0;)
	{
		const Stuck& k = d.lodged[i];
		if (k.missed && k.id != 0 && k.foe < 0 && Blade(GetRanged(k.arm).style) && Dist(k.pos, d.hero.pos) < kCallReach && d.quiver->Of(k.ammo) < d.Room(k.ammo)) { return &k; }
	}
	return nullptr;
}
void ReachRun::CallBack(Duel& d)
{
	const Stuck* k = Missed(d);
	if (!k) { return; }
	const RangedDef& r = GetRanged(k->arm);
	Shot s;
	s.id = d.nextId++; s.serial = d.nextSerial++; s.hero = true; s.arm = k->arm; s.ammo = k->ammo;
	s.origin = k->origin; s.pos = k->pos - k->dir * 14.f + Vec3(0.f, 0.f, k->pos.z < k->origin.z ? 10.f : 0.f);
	// It is no longer a throw: a cut in passing, with nothing of a full pull in it.
	s.pull = 0.5f; s.damage = r.damage * 0.6f; s.guard = d.RangedGuard(r.guard * 0.6f); s.push = r.push;
	s.radius = 8.f; s.life = 6.f; s.pierce = 9; s.home = s.back = s.along = true;
	s.vel = Norm(s.origin - s.pos) * d.ShotSpeed(r.speed * d.hero.mods.speed);
	d.Emit(Ev::Reach, k->pos, Norm(s.vel), static_cast<int>(ReachCue::Call), static_cast<int>(s.ammo));
	d.lodged.erase(d.lodged.begin() + (k - d.lodged.data()));
	d.newShots.push_back(s);
}
/** Where a blade on its way home heads for: back along its flight to where it was thrown, and from there to the hand. */
Vec3 ReachRun::Way(const Duel& d, Shot& s)
{
	const Vec3 hand = d.hero.pos + Vec3(0.f, 0.f, 125.f);
	if (!s.along) { return hand; }
	if (Dist(s.pos, s.origin) < 140.f || Dist(s.pos, hand) < 220.f || Dot(s.origin - s.pos, s.vel) < 0.f) { s.along = false; return hand; }
	return s.origin;
}
void ReachRun::Caught(Duel& d, const Shot& s)
{
	if (s.back && s.ammo != Ammo::None) { d.Fill(s.ammo, 1); }
}
} // namespace ab
