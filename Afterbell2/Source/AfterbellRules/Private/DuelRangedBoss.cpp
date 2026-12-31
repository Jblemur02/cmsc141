// Bows, bolts and matchlocks against the guardians, and what an arrow leaves behind when a fight ends.
#include "RangedBoss.h"
#include "DuelDelta.h"
#include "Reed.h"
#include "SignRun.h"

namespace ab
{
namespace
{
constexpr float kNear = 1200.f;          // a shot from farther off cannot use a moment that lasts one breath
constexpr float kGateHigh = 230.f;
constexpr float kAcross = 240.f;         // beyond this the answer to a wrong guess looks for her instead of falling where it was
constexpr float kLongShot = 0.25f;
constexpr float kArm = 250.f;

bool Shooting(const Duel& d) { return d.boss.hunt > 0.f && (d.hero.act == Act::Aim || d.hero.act == Act::Reload); }

enum class Meet : uint8_t { Nothing, Breaks, Stops, Page };
struct Contact { Meet what = Meet::Nothing; int prop = -1; Vec3 at; float dist = 1e9f; };

Meet What(const Duel& d, const Prop& p, const Vec3& dir)
{
	if (!p.alive || p.life <= 0.f) { return Meet::Nothing; }
	switch (p.kind)
	{
	case PropKind::WebAnchor: return Meet::Breaks;
	case PropKind::ChainLink: case PropKind::Vent: return p.open ? Meet::Breaks : Meet::Nothing;
	case PropKind::Basket: return d.reed.stage == 2 && !d.reed.wrong ? Meet::Breaks : Meet::Nothing;
	case PropKind::Root: case PropKind::SealStand: return p.open ? Meet::Breaks : Meet::Stops;
	case PropKind::AnchorFoot: return FarB::Target(d, p, p.pos - Norm(Flat(dir)) * 220.f) ? Meet::Breaks : Meet::Nothing;
	case PropKind::Page: return d.delta.mode == 1 ? Meet::Page : Meet::Nothing;
	case PropKind::Rubble: return p.open ? Meet::Stops : Meet::Nothing;
	case PropKind::Beast: case PropKind::SunLamp: case PropKind::Reflector: return Meet::Stops;
	default: return Meet::Nothing;
	}
}
/** What can be cut is met as wide as a blade meets it. The rest is only as thick as it looks. */
float Girth(const Prop& p, Meet m)
{
	if (m != Meet::Stops) { return p.radius; }
	return p.kind == PropKind::SunLamp ? 26.f : p.kind == PropKind::Beast ? p.radius * 0.85f : p.kind == PropKind::Rubble ? p.radius : p.radius * 0.7f;
}
/** Where a flight goes through an upright sheet. `aside` is measured along the right of `yaw`. */
bool Through(const Vec3& a, const Vec3& b, const Vec3& mid, float yaw, Vec3& at, float& aside)
{
	const float d0 = Dot(a - mid, YawDir(yaw)), d1 = Dot(b - mid, YawDir(yaw));
	if ((d0 > 0.f) == (d1 > 0.f)) { return false; }
	at = Mix(a, b, d0 / (d0 - d1));
	aside = Dot(at - mid, YawRight(yaw));
	return true;
}
/** The next thing on the way from `a` to `b` that lies farther along it than `past`. */
Contact Next(const Duel& d, const Vec3& a, const Vec3& b, float radius, float past)
{
	Contact c;
	const Vec3 dir = Norm(b - a);
	const auto Take = [&](Meet what, int prop, const Vec3& at) { const float dist = Dist(a, at); if (dist > past && dist < c.dist) { c.what = what; c.prop = prop; c.at = at; c.dist = dist; } };
	Vec3 at, c2;
	float aside = 0.f;
	for (size_t i = 0; i < d.props.size(); ++i)
	{
		const Prop& p = d.props[i];
		const Meet m = What(d, p, dir);
		if (m == Meet::Nothing) { continue; }
		if (p.kind == PropKind::Reflector) { if (Through(a, b, p.pos, p.yaw, at, aside) && std::fabs(aside) < p.radius && at.z < p.pos.z + p.height) { Take(m, static_cast<int>(i), at); } continue; }
		const float r = Girth(p, m), low = m == Meet::Stops ? std::min(r, p.height * 0.5f) : 0.f;
		if (SegSeg(a, b, p.pos + Vec3(0.f, 0.f, low), p.pos + Vec3(0.f, 0.f, p.height - low), at, c2) <= r + radius) { Take(m, static_cast<int>(i), at); }
	}
	if (d.boss.id != Boss::LockWarden || d.reed.stage != 2) { return c; }
	// The leaves of his gates throw her back, and they do not let an arrow by either. The gap does.
	for (const ReedFight::Lock& k : d.reed.locks) { if (Through(a, b, k.mid, k.yaw, at, aside) && std::fabs(aside - k.side) > k.gap && at.z < d.boss.centre.z + kGateHigh) { Take(Meet::Stops, -1, at); } }
	return c;
}
/** A point cuts a few strands. An edge goes through. */
float Bites(const Shot& s, const Prop& p)
{
	const Style style = GetRanged(s.arm).style;
	return p.kind == PropKind::Root && style != Style::Thrown && style != Style::Chakram ? 0.5f : 1.f;
}
bool Lies(const Shot& s) { return GetAmmo(s.ammo).recover && !s.infused && !s.echo; }
} // namespace

float FarShot::Reach(const Duel& d, const Fighter& f)
{
	float most = 0.f;
	for (const BossMove& m : GetBoss(f.boss).moves) { if (m.weight > 0.f && m.phase <= d.boss.phase && FarB::Allows(d, f, m)) { most = std::max(most, m.maxRange); } }
	return most;
}
bool FarShot::Beyond(const Duel& d, const Fighter& f) { return f.IsBoss() && d.boss.Active() && Dist2D(d.hero.pos, f.pos) - f.radius > Reach(d, f); }
bool FarShot::Near(const Duel& d, const Fighter& f) { return d.striking == Weapon::Count || Dist2D(d.hero.pos, f.pos) - f.radius < kNear; }
bool FarShot::Powder(const Duel& d) { return GetRanged(d.striking).style == Style::Musket; }

float FarShot::Ward(const Duel& d, const Fighter& f, const Shot& s, float& hold, bool& opens, const char*& why)
{
	const DeltaFight& z = d.delta;
	const bool near_ = Dist2D(d.hero.pos, f.pos) - f.radius < kNear, attack = f.act == Act::Attack && f.mv;
	const auto Doing = [&](const char* id) { return attack && std::string_view(f.mv->id) == id; };
	switch (f.boss)
	{
	case Boss::LockWarden: hold = 0.8f; why = "The water in front of him takes it"; return 0.42f;
	case Boss::BasketMaker: if (d.reed.stage == 2) { opens = true; return 1.5f; } hold = 0.8f; why = "Most of her is reed"; return 0.45f;
	case Boss::SandAuditor: hold = 0.6f; why = "He writes the blow off"; return 0.45f;
	case Boss::CopperHerdsman:
		if (d.reed.stage < 2) { hold = 0.4f; why = "A copper flank takes it"; return 0.25f; }
		if (d.reed.riding) { hold = 0.4f; why = "He sees a rider's shot coming. Get down"; return 0.35f; }
		if (!near_) { hold = 0.4f; why = "Lost in the dust. Come closer"; return 0.35f; }
		if (s.echo) { return 1.f; }
		opens = true; why = "The herd has left him";
		return 1.f;
	case Boss::PillarBearer: hold = 0.55f; why = "The pillar takes it"; return 0.29f;
	case Boss::CaveListener:
		if (d.reed.masked && !s.echo && near_ && GetRanged(s.arm).style != Style::Musket) { opens = true; why = "It never heard you"; return 1.f; }
		hold = 0.7f; why = "It heard that coming";
		return 0.42f;
	case Boss::Graftmother: if (z.lit > 0) { hold = 0.4f; why = "The root feeds her"; return 0.45f; } hold = 0.7f; return 0.7f;
	case Boss::WaxNotary: hold = 0.4f; why = "The deed holds"; return 0.35f;
	case Boss::Lensmaker: if (Doing("lens_noon")) { hold = 0.3f; why = "The glare hides him"; return 0.2f; } hold = 0.5f; return 0.42f;
	case Boss::ReefKnight: if (z.mode != 2) { hold = 0.3f; why = "The tide holds him up"; return 0.25f; } hold = 0.4f; why = "Strike the foot he stands on"; return 0.40f;
	case Boss::Archivist: if (Doing("arch_read")) { hold = 0.3f; why = "He is reading"; return 0.25f; } hold = 0.5f; return 0.42f;
	case Boss::KeeperOfFares:
		if (z.mode != 2) { hold = 0.5f; why = "The scales are even"; return 0.4f; }
		if (std::fabs(Wrap180(DirYaw(Flat(-s.vel)) - f.yaw)) < 28.f) { hold = 0.2f; why = "Choose a hand and go round to it"; return 0.12f; }
		why = "One guess";       // the sights know no more about the coin than she does
		return 1.2f;
	default: return 1.f;
	}
}

void FarShot::Turned(Duel& d, const Fighter& f, float& damage, float& guard, bool& deflect, const char*& why)
{
	if (d.striking == Weapon::Count || !f.IsBoss() || f.Open()) { return; }
	// Now he knows where they come from.
	if (Dist2D(d.hero.pos, f.pos) - f.radius > kArm) { d.boss.hunt = std::max(d.boss.hunt, 2.f); }
	if (!Beyond(d, f)) { return; }
	damage *= kLongShot; guard *= kLongShot; deflect = true;
	why = "Too far off. Come closer";
	d.boss.hunt = 3.f;
}

void FarShot::Watch(Duel& d, float dt)
{
	BossFight& b = d.boss;
	const Vec3 step = Flat(d.hero.pos - b.stood);
	b.hunt -= dt;
	b.stood = d.hero.pos;
	if (Len2D(step) > 200.f) { b.pace = {}; return; }      // set down somewhere else, not walked
	// The host moves her once a frame, and a frame is several steps long.
	b.pace += (step * (1.f / dt) - b.pace) * (1.f - std::exp(-9.f * dt));
}
Vec3 FarShot::Follow(const Duel& d, const Fighter& f)
{
	const Vec3 to = Flat(d.hero.pos - f.pos), dir = Norm(to);
	if (!f.IsBoss() || !Shooting(d) || Len2D(to) < f.radius + d.hero.radius + 60.f) { return {}; }
	return dir * Clamp(Dot(d.boss.pace, dir), 0.f, 420.f);
}
Vec3 FarShot::Lead(const Duel& d, const Fighter& f, float speed)
{
	if (!f.IsBoss() || !Shooting(d)) { return {}; }
	return d.boss.pace * std::min(Dist2D(d.hero.pos, f.pos) / std::max(speed, 1.f), 1.6f);
}

void FarShot::Down(Duel& d, const Shot& s, const Vec3& at)
{
	Vec3 on = at;
	const float g = d.probe ? d.probe->Ground(at + Vec3(0.f, 0.f, 60.f), 2400.f) : at.z;
	if (g > -1e8f) { on.z = g; } else { on = d.hero.pos; }       // over a drop it would be gone for good
	d.Leave(s, on + Vec3(0.f, 0.f, 3.f), YawDir(DirYaw(s.vel) + 70.f), nullptr, false, 130.f);
}

bool FarShot::Meets(Duel& d, Shot& s, const Vec3& from)
{
	const bool disc = GetRanged(s.arm).style == Style::Chakram;
	const Vec3 dir = Norm(s.pos - from), end = s.pos;
	const auto Home = [&](const Vec3& at) { s.home = true; s.last = -1; s.serial = d.nextSerial++; s.pierce = 9; s.fall = 0.f; s.pos = at - dir * 20.f; s.vel = -s.vel; };
	for (float past = -1.f;;)
	{
		const Contact c = Next(d, from, end, s.radius, past);
		if (c.what == Meet::Nothing) { return false; }
		past = c.dist;
		if (c.what == Meet::Page)
		{
			// Through the paper and on. What it said is nobody's any more.
			Prop& p = d.props[static_cast<size_t>(c.prop)];
			p.alive = false; p.life = 0.f;
			d.Emit(Ev::Mark, p.pos, {}, -1, ++d.delta.caught, 0.f, "page");
			continue;
		}
		if (c.what == Meet::Stops)
		{
			if (s.home) { continue; }
			d.noises.push_back({c.at - dir * 14.f, 640.f});
			d.Emit(Ev::Stick, c.at, -dir, static_cast<int>(s.ammo), 3, 0.f);
			if (d.boss.lineT <= 0.f && (c.prop < 0 || d.props[static_cast<size_t>(c.prop)].kind == PropKind::Beast)) { d.boss.line = c.prop < 0 ? "The gate takes it" : "A copper flank takes it"; d.boss.lineT = 1.2f; }
			if (disc) { Home(c.at); return true; }
			s.pos = c.at - dir * 16.f; s.life = 0.f;
			if (Lies(s) && !Owed(d, s)) { Down(d, s, s.pos); s.ammo = Ammo::None; }
			return true;
		}
		Prop& p = d.props[static_cast<size_t>(c.prop)];
		Strike k;
		k.shape = Shape::Disc; k.reach = 60.f; k.damage = s.damage * Bites(s, p); k.z0 = -300.f; k.z1 = 300.f;
		const size_t owes = d.later.size();
		if (!d.StrikeProp(p, k, c.at, 0.f, s.serial, 0.f, 1.f, 1.f)) { continue; }
		s.landed = true;
		// A wrong guess is answered where she stands. From across the arena it would cost nothing otherwise.
		const bool across = Dist2D(d.hero.pos, p.pos) > kAcross;
		if (across && p.kind == PropKind::Basket) { d.reed.spot = d.hero.pos; }
		if (across && p.kind == PropKind::SealStand && d.later.size() > owes) { d.later.back().pos = d.hero.pos; }
		if (const Fighter* f = d.Find(d.boss.fighter)) { if (!f->Open() && Beyond(d, *f)) { d.boss.hunt = 3.f; } }
		if (s.infused) { d.Kindle(s, nullptr, c.at); }
		if (disc) { if (s.home) { continue; } Home(c.at); return true; }
		s.pos = c.at; s.life = 0.f;
		if (!Lies(s)) { return true; }
		// It stays in whatever stands. Out of a thing that falls apart or walks away it falls.
		if (p.alive && (p.kind == PropKind::Root || p.kind == PropKind::WebAnchor || p.kind == PropKind::ChainLink || p.kind == PropKind::Vent)) { d.Leave(s, c.at, dir, nullptr, false, 130.f); }
		else { Down(d, s, c.at - dir * 16.f); }
		return true;
	}
}

bool FarShot::Shows(const Duel& d, const Shot& s, const Vec3& from, Foresight& out)
{
	Contact c = Next(d, from, s.pos, s.radius, -1.f);
	while (c.what == Meet::Page) { c = Next(d, from, s.pos, s.radius, c.dist); }
	if (c.what == Meet::Nothing) { return false; }
	out.land = c.at;
	if (c.what == Meet::Stops) { out.fate = Fate::Cover; return true; }
	// Every basket and every seal looks the same through the sights.
	const PropKind k = d.props[static_cast<size_t>(c.prop)].kind;
	out.fate = Fate::Hit; out.foe = -1; out.why = k == PropKind::Basket || k == PropKind::SealStand ? "One guess" : "";
	return true;
}

float FarShot::Sight(const Duel& d, const Vec3& eye, const Vec3& dir, const Vec3& muzzle, float far, Vec3& at)
{
	Contact c;
	for (float past = std::max(0.f, Dot(muzzle - eye, dir) + 10.f);;)
	{
		c = Next(d, eye, eye + dir * far, 0.f, past);
		if (c.what == Meet::Nothing) { return 1e9f; }
		if (c.what != Meet::Page && c.prop >= 0) { break; }       // paper is shot through, and a gate is looked through
		past = c.dist;
	}
	at = c.at;
	return c.dist;
}

void FarShot::Loosed(Duel& d, const Shot& s)
{
	if (!d.boss.Active() || d.boss.id != Boss::Archivist || d.delta.mode == 1) { return; }
	// He writes a shot down like any other cut, and he has a bow for it as well.
	Move m = GetWeapon(s.arm).light[0];
	if (m.strikes.empty() || (!d.delta.last[0].strikes.empty() && std::string_view(m.id) == d.delta.last[0].id)) { return; }
	m.strikes.resize(1);
	m.strikes[0].damage = s.damage; m.strikes[0].guard = s.guard; m.strikes[0].shots = 1; m.strikes[0].spread = 0.f;
	d.delta.last[1] = std::move(d.delta.last[0]);
	d.delta.last[0] = std::move(m);
}

void FarShot::Hear(Duel& d, const Fighter& f)
{
	for (const Noise& n : d.heard)
	{
		const float dist = Dist2D(n.pos, f.pos);
		if (dist < f.radius + 90.f) { continue; }          // its own body is no place to go to
		bool drowned = false;
		for (const Prop& p : d.props) { drowned = drowned || (p.kind == PropKind::Rubble && p.life > 0.f && Dist2D(p.pos, n.pos) < kRubbleNoise); }
		if (!n.shot && (drowned || n.reach * 2.2f < dist)) { continue; }
		d.reed.ear = n.pos; d.reed.silent = 0.f;
	}
}

bool FarShot::Owed(const Duel& d, const Shot& s) { return s.arm == Weapon::LedgerBow && !s.echo && d.hero.Awake(Weapon::LedgerBow); }

void FarShot::LedgerLoose(RangedCall& c)
{
	const Hero& h = c.duel.hero;
	Shot& s = *c.shot;
	const int w = static_cast<int>(Weapon::LedgerBow);
	const auto Beside = [&](float off, float share, float wait)
	{
		Shot e = s;
		const float across = Len2D(s.vel);
		e.vel = YawDir(DirYaw(s.vel) + off) * across + Vec3(0.f, 0.f, s.vel.z);
		e.damage *= share; e.guard *= share; e.wait = wait; e.prime = e.infused = false; e.mend = 0.f; e.gain = 0;
		c.Send(e);
	};
	// The learned finisher: five small arrows after the steady one.
	if (s.prime && h.masteryDone[w] && h.altFinisher[w]) { for (int i = -2; i <= 2; ++i) { Beside(8.f * static_cast<float>(i), 0.22f, 0.18f); } }
	if (!h.Awake(Weapon::LedgerBow)) { return; }
	if (s.prime) { if (c.real) { c.duel.ReedCall(); } return; }
	// More arrows than can hit. The rest are owed.
	s.damage *= 0.85f;
	Beside(-10.f, 1.f, 0.f); Beside(10.f, 1.f, 0.f);
}

void FarShot::Clear(Duel& d)
{
	for (Shot& s : d.shots)
	{
		if (s.life > 0.f && s.hero && s.arm != Weapon::Count)
		{
			if (s.id != d.landing && Lies(s)) { Down(d, s, s.pos); }
			if (GetRanged(s.arm).style == Style::Chakram) { d.hero.aim.away = std::min(d.hero.aim.away, 0.02f); }
		}
		if (s.id != d.landing) { s.ammo = Ammo::None; }
		s.life = 0.f; s.landed = true;
	}
	d.newShots.clear();
	d.later.clear();
}

/** A fight is lost or broken off. Nothing stays aimed or half loaded, and no key pressed in it is still waiting. */
void Duel::StandDown()
{
	FarShot::Clear(*this);
	if (hero.awake > 0.f) { EndAwaken(false); }
	for (const ReedArms::Debt& b : reedArms.debts) { if (b.ammo != Ammo::None) { Fill(b.ammo, 1); } }
	reedArms.debts.clear();
	if (hero.act == Act::Aim || hero.act == Act::Reload) { HeroEnter(Act::Free, 0.f); }
	hero.aim = AimState();
	hero.aim.pressed = hero.aim.blocked = true;      // a trigger that is still held has been held since before
	foresight = Foresight(); fullRow = 0;
	want = Want::None; rangedWant = reloadWant = 0.f; striking = Weapon::Count;
	lag = lagBoss = hero.clean = hero.answer = 0.f;
	noises.clear(); heard.clear(); shots.clear();
	SignRun::Forget(*this, false);
	for (const Stuck& k : lodged) { if (k.ammo != Ammo::None) { Fill(k.ammo, 1); } }
	lodged.clear();
}

/** The pouch as it was when the guardian drew his weapon, or as it is now where that is more. */
void Duel::Refund(Quiver& q) const
{
	for (int i = 0; i < kAmmos; ++i) { q.count[i] = std::max(q.count[i], packed.count[i]); }
	for (int i = 0; i < kWeapons; ++i) { q.undone[i] = std::min(q.undone[i], packed.undone[i]); }
}
} // namespace ab
