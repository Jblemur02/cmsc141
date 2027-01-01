// Bows, crossbows, muskets and everything thrown: the pull, the aim, the reload, the flight and what is left in the wall.
#include "RangedBoss.h"
#include "ReachRun.h"
#include "ab/ArmSheet.h"

namespace ab
{
namespace
{
constexpr float kLeast = 0.30f;     // a string pulled less than this lets nothing fly
constexpr float kFull = 0.98f;
constexpr float kGallop = 1300.f;
constexpr size_t kStuckMost = 40;
Vec3 Look(float yaw, float pitch) { return YawDir(yaw) * std::cos(pitch * kDeg) + Vec3(0.f, 0.f, std::sin(pitch * kDeg)); }
Vec3 Turn(const Vec3& v, float yaw) { return YawDir(yaw) * v.x + YawRight(yaw) * v.y + Vec3(0.f, 0.f, v.z); }
/** The start of a flight that passes through `to`. Beyond `reach` it is aimed as if that were the distance, and so it drops short. */
Vec3 Launch(const Vec3& from, const Vec3& to, float full, float speed, float fall, float reach)
{
	Vec3 d = to - from;
	const float far = Len(d);
	if (far > reach) { d = d * (reach / far); }
	const float x = Len2D(d);
	if (fall < 1.f || x < 1.f) { return Norm(d) * speed; }
	const float v2 = full * full, root = v2 * v2 - fall * (fall * x * x + 2.f * d.z * v2);
	const float rise = root > 0.f ? std::atan((v2 - std::sqrt(root)) / (fall * x)) : 40.f * kDeg;
	return (Norm(Flat(d)) * std::cos(rise) + Vec3(0.f, 0.f, std::sin(rise))) * speed;
}
Strike Touchless(float damage, float guard, float push)
{
	Strike s;
	s.shape = Shape::Disc; s.reach = 100.f; s.damage = damage; s.guard = guard; s.push = push; s.flags = SF_Spirit;
	return s;
}
} // namespace

int Duel::Fill(Ammo a, int n, int upTo)
{
	int& c = quiver->Of(a);
	const int add = std::clamp(std::min(upTo, Room(a)) - c, 0, std::max(n, 0));
	c += add;
	return add;
}

void Duel::RangedRest()
{
	const float ride = hero.aim.sinceGallop, away = hero.aim.away;
	const int tally = hero.aim.tally, clean = hero.aim.clean, row = hero.aim.row;
	const bool pressed = hero.aim.pressed;
	hero.aim = AimState();
	hero.aim.sinceGallop = ride; hero.aim.away = away; hero.aim.tally = tally; hero.aim.clean = clean; hero.aim.row = row; hero.aim.pressed = pressed;
}

void Duel::DrawRanged(bool on)
{
	EndAwaken(false);
	hero.drawn = on;
	HeroEnter(Act::Free, 0.f);
	hero.combo = 0;
	want = Want::None;
	RangedRest();
	Emit(Ev::Swap, hero.pos, {}, static_cast<int>(hero.Current()));
}

/** Runs before everything else she does in a slice, and takes the presses that belong to the weapon. */
void Duel::RangedPress(float dt, HeroInput& in)
{
	AimState& a = hero.aim;
	a.recover = std::max(0.f, a.recover - dt);
	a.away = std::max(0.f, a.away - dt);
	a.sinceShot += dt; a.sinceRoll += dt; a.sinceGallop += dt; a.sinceBrake += dt; a.noteT += dt;
	const bool gallop = in.mounted && in.pace > kGallop;
	if (gallop && !a.galloped) { a.sinceGallop = 0.f; a.fresh = true; }
	a.galloped = gallop;
	if (in.mounted && in.braking && in.pace > 60.f) { a.sinceBrake = 0.f; }
	if (hero.act == Act::Dead) { return; }
	if (!in.loose) { a.pressed = false; }          // let go while she was thrown about, too

	if (in.ranged) { rangedWant = 0.30f; }
	if (rangedWant > 0.f)
	{
		rangedWant -= dt;
		const bool done = hero.act == Act::Attack && hero.mv && hero.t >= hero.mv->LastHit();
		if (hero.act == Act::Free || hero.act == Act::Guard || hero.act == Act::Aim || hero.act == Act::Reload || done || hero.Past(0.24f))
		{
			rangedWant = 0.f;
			if (hero.ranged == Weapon::Count) { Emit(Ev::Deny, hero.pos, {}, 0, 0, 0.f, "no ranged weapon"); }
			else { DrawRanged(!hero.drawn); }
		}
	}

	const Weapon w = hero.Current();
	const RangedDef& d = GetRanged(w);
	const bool up = hero.act == Act::Aim, loading = hero.act == Act::Reload;
	if (d.style == Style::None) { if (a.raise > 0.f || a.pressed) { RangedRest(); a.pressed = false; } return; }
	if (!up && !loading) { a.pull = a.full = a.held = 0.f; a.ring = a.tap = false; if (!(a.rolled && a.sinceRoll < 0.8f)) { a.raise = std::max(0.f, a.raise - dt * 6.f); a.steady = 0.f; } }
	RangedCall c{*this, in, d, w};
	const RangedSign& sign = Sign(w);

	if (in.shoulder) { quiver->left = !quiver->left; }
	if (in.reload) { reloadWant = 0.25f; }
	if (reloadWant > 0.f)
	{
		reloadWant -= dt;
		if (sign.reload && !loading && sign.reload(c)) { reloadWant = 0.f; }
		else if ((hero.act == Act::Free || hero.act == Act::Guard || up) && !in.traversing) { reloadWant = 0.f; StartReload(in); }
	}
	if (hero.act == Act::Aim && in.cast)
	{
		// The power goes into the next shot instead of out of her hand.
		const int n = static_cast<int>(hero.element);
		if (hero.elementCool[n] > 0.f) { Emit(Ev::Deny, hero.pos, {}, n, 0, hero.elementCool[n], "element"); }
		else { hero.elementCool[n] = ElementCooldown(hero.element); hero.infuse = kInfuseTime; hero.infused = hero.element; Emit(Ev::Infuse, Muzzle(in), Look(in.aimYaw, in.aimPitch), n); }
		in.cast = false;
	}
	if (hero.act == Act::Aim && in.echo && sign.echo && sign.echo(c)) { in.echo = false; }

	const bool ask = in.aim || in.loose;
	if (ask || hero.act == Act::Aim || hero.act == Act::Reload)
	{
		in.light = in.lightHeld = in.heavy = in.heavyHeld = in.guard = in.guardHeld = false;
		if (want == Want::Light || want == Want::Heavy) { want = Want::None; }
	}
	if (in.traversing && (hero.act == Act::Aim || hero.act == Act::Reload)) { HeroEnter(Act::Free, 0.f); }
	const bool kept = a.rolled && a.sinceRoll < 0.8f;
	const bool ready = hero.act == Act::Free || hero.act == Act::Guard || hero.Past(kept ? 0.24f : 0.34f);
	if (ask && ready && !in.traversing)
	{
		if (in.mounted && !d.mounted)
		{
			if (!a.blocked) { a.blocked = true; Emit(Ev::Deny, hero.pos, {}, 0, 0, 0.f, "saddle"); }
		}
		else
		{
			HeroEnter(Act::Aim, 1e9f);
			a.hip = !in.aim;
			if (kept) { a.raise = 1.f; }
		}
	}
	if (!ask) { a.blocked = false; }
	if (hero.act == Act::Aim && !ask && a.pull <= 0.f && !a.tap && a.sinceShot > 0.16f) { HeroEnter(Act::Free, 0.f); }
}

void Duel::StartReload(const HeroInput& in)
{
	const Weapon w = hero.Current();
	const RangedDef& d = GetRanged(w);
	const uint8_t left = quiver->undone[static_cast<int>(w)];
	if (d.style == Style::Sling) { hero.aim.load = 0.f; hero.aim.span = 0.9f; }     // another kind of stone from the bag
	else if (d.stages == 0 || left == 0) { ReachRun::CallBack(*this); return; }
	else if (quiver->Of(d.ammo) < 1) { Emit(Ev::Dry, hero.pos + Vec3(0.f, 0.f, 120.f), {}, static_cast<int>(w), 1, 0.f, "empty"); return; }
	else if (in.mounted && !d.mounted) { Emit(Ev::Deny, hero.pos, {}, 0, 0, 0.f, "saddle"); return; }
	HeroEnter(Act::Reload, 1e9f);
	hero.aim.load = 0.f; hero.aim.pull = hero.aim.full = 0.f; hero.aim.steady = 0.f; hero.aim.tap = false;
}

/** A dodge while the weapon is out. A bolt that nobody holds falls from its groove. */
void Duel::RangedDodge(const HeroInput& in, bool side, bool aiming)
{
	const Weapon w = hero.Current();
	const RangedDef& d = GetRanged(w);
	AimState& a = hero.aim;
	const float steady = a.steady;
	const bool ring = a.ring;
	RangedCall c{*this, in, d, w};
	c.side = side;
	const bool keep = Sign(w).dodge && Sign(w).dodge(c);
	a.pull = a.full = a.load = 0.f; a.tap = a.ring = false;
	a.rolled = keep && aiming;
	a.stepped = false;
	if (a.rolled) { a.sinceRoll = 0.f; a.steady = steady; a.ring = ring; }
	uint8_t& left = quiver->undone[static_cast<int>(w)];
	if (d.style == Style::Crossbow && left == 0 && !keep)
	{
		left = 1;
		Emit(Ev::Stick, hero.pos + Vec3(0.f, 0.f, 20.f), {0.f, 0.f, 1.f}, static_cast<int>(Ammo::Bolt), 3, 0.f, "unseated");
	}
}

Vec3 Duel::Muzzle(const HeroInput& in) const
{
	const float up = in.mounted ? 232.f : in.crouched ? 92.f : 140.f, side = quiver->left ? -14.f : 14.f;
	const Vec3 chest = hero.pos + Vec3(0.f, 0.f, up), at = chest + YawRight(in.aimYaw) * side + YawDir(in.aimYaw) * 52.f;
	return Clear(chest, at) ? at : chest;
}

/** The point under the reticle: a foe, the first wall, or far away. With assistance a near miss is drawn onto the foe. */
Vec3 Duel::SightPoint(const HeroInput& in, const Vec3& muzzle, bool assisted, int* found) const
{
	const Vec3 dir = Look(in.aimYaw + hero.aim.yaw, in.aimPitch + hero.aim.pitch), eye = Len(in.eye) > 1.f ? in.eye : muzzle;
	float far = 14000.f;
	const RayHit h = probe ? probe->Ray(eye, eye + dir * far) : RayHit();
	const Vec3 wall = h.hit ? h.pos : eye + dir * far;
	if (h.hit) { far = h.dist; }
	const float help = assisted ? 2.4f * assist * (hero.aim.hip ? 1.6f : 1.f) : 0.f;
	Vec3 best = wall;
	float nearest = 1e9f, least = help;
	bool direct = false;
	if (found) { *found = -1; }
	// The things of an arena that a shot can break or that will stop it. Whoever stands in front of one is nearer.
	Vec3 thing;
	if (const float depth = FarShot::Sight(*this, eye, dir, muzzle, far, thing); depth < nearest) { nearest = depth; direct = true; best = thing; }
	// Beside something that hangs in the air he looks at that and not at the sky behind it.
	float beside = 350.f;
	for (const Vec3& m : hung)
	{
		const float depth = Dot(m - eye, dir), gap = Dist(m, eye + dir * depth);
		if (depth > 200.f && depth < far + 60.f && gap < beside) { beside = gap; nearest = depth; direct = true; best = eye + dir * std::min(depth, far); }
	}
	for (const Fighter& f : foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || (f.hidden && f.reveal <= 0.f && !f.aware)) { continue; }
		Vec3 c1, c2;
		const Vec3 low = f.pos + Vec3(0.f, 0.f, f.radius * 0.6f), high = f.pos + Vec3(0.f, 0.f, f.height - f.radius * 0.6f);
		const float gap = SegSeg(eye, eye + dir * 14000.f, low, high, c1, c2) - f.radius;
		const float depth = Dot(c1 - eye, dir);
		if (Dot(c2 - muzzle, dir) < 10.f) { continue; }
		if (gap <= 0.f)
		{
			// Behind a wall he is still what she points at, and the reticle says that it is blocked.
			if (depth < nearest) { nearest = depth; direct = true; best = depth < far + f.radius ? c1 : wall; if (found) { *found = f.id; } }
			continue;
		}
		const float off = std::atan2(gap, std::max(depth, 1.f)) / kDeg;
		if (direct || off >= least || depth > 7000.f || !Clear(muzzle, c2)) { continue; }
		least = off; best = c2;
		if (found) { *found = f.id; }
	}
	return best;
}

/** One shot as it would leave now. `real` is false while only the reticle asks. */
Shot Duel::Make(const HeroInput& in, float pull, bool real)
{
	const Weapon w = hero.Current();
	const RangedDef& d = GetRanged(w);
	const AimState& a = hero.aim;
	const bool full = pull >= kFull;
	Shot s;
	s.hero = true; s.arm = w; s.ammo = d.ammo; s.pull = pull; s.fall = d.fall; s.radius = 8.f; s.life = 3.5f; s.push = d.push; s.serial = nextSerial;
	s.prime = full && a.steady >= 0.6f && !a.hip;
	s.planted = full && Len2D(in.move) < 0.1f && !in.airborne && !in.mounted;
	s.heavy = d.style == Style::Musket || (d.style == Style::Greatbow && full);
	s.pierce = d.style == Style::Greatbow && !full ? 0 : d.pierce;
	s.lure = d.style == Style::Sling && quiver->lure;
	const float push = Pulls(d.style) ? 0.35f + 0.65f * pull : 1.f;
	s.damage = d.damage * push * (full ? 1.f + d.steady * a.steady : 1.f);
	s.guard = RangedGuard(d.guard * push);
	s.charged = full && !a.hip && (Pulls(d.style) || a.steady >= 0.6f);
	if (s.prime)
	{
		s.damage *= ModValue(ModEffect::FinisherDamage, 1.f);
		s.mend = ModValue(ModEffect::GuardOnFinisher, 0.f);
		s.gain = ModValue(ModEffect::ChargeOnKill, 0.f) > 0.f ? 1 : 0;
	}
	if (hero.infuse > 0.f && !s.lure) { s.infused = true; s.element = hero.infused; }
	const Vec3 muzzle = Muzzle(in), look = Look(in.aimYaw + a.yaw, in.aimPitch + a.pitch);
	Vec3 to = SightPoint(in, muzzle, true, nullptr);
	if (Dot(to - muzzle, look) < 60.f) { to = muzzle + look * 400.f; }
	const float top = ShotSpeed(d.speed * hero.mods.speed);
	s.pos = s.origin = muzzle;
	s.vel = Launch(muzzle, to, top, top * (Pulls(d.style) ? 0.45f + 0.55f * pull : 1.f), d.fall, d.reach);
	ReachRun::Arc(*this, in, s);
	if (Sign(w).loose)
	{
		RangedCall c{*this, in, d, w};
		c.shot = &s; c.real = real; c.at = muzzle;
		Sign(w).loose(c);
	}
	return s;
}

void Duel::Loose(const HeroInput& in, float pull)
{
	AimState& a = hero.aim;
	const Weapon w = hero.Current();
	const RangedDef& d = GetRanged(w);
	if (a.hip) { a.yaw += rng.R(-0.7f, 0.7f) * a.spread; a.pitch += rng.R(-0.5f, 0.5f) * a.spread; }
	hero.yaw = in.aimYaw;
	Shot s = Make(in, pull, true);
	s.id = nextId++; s.serial = nextSerial++;
	if (d.ammo != Ammo::None) { quiver->Of(d.ammo) = std::max(0, quiver->Of(d.ammo) - 1); }
	if (d.stages > 0) { quiver->undone[static_cast<int>(w)] = static_cast<uint8_t>(d.stages); }
	if (s.infused) { hero.infuse = 0.f; }
	const Vec3 dir = Norm(s.vel);
	Emit(Ev::Loose, s.pos, dir, static_cast<int>(w), static_cast<int>(d.style), pull, s.lure ? "lure" : "");
	noises.push_back({hero.pos, d.report, false, d.style == Style::Musket});
	if (d.style == Style::Musket) { Emit(Ev::Report, s.pos, dir, static_cast<int>(w), 1, d.report); hero.push = hero.push - YawDir(in.aimYaw) * (in.mounted ? 0.f : 130.f); }
	if (d.style == Style::Chakram) { a.away = 4.f; }
	FarShot::Loosed(*this, s);

	if (hero.Awake(Weapon::HushBow) && w == Weapon::HushBow && pull >= kFull)
	{
		// The arrow goes up and comes down as a volley on whatever she was looking at.
		int id = -1;
		Vec3 at = SightPoint(in, s.pos, true, &id);
		if (const Fighter* f = Find(id)) { at = f->pos; }
		else if (Dist2D(at, hero.pos) > 5000.f) { at = hero.pos + YawDir(in.aimYaw) * 3000.f; }
		if (probe) { const float g = probe->Ground(at + Vec3(0.f, 0.f, 80.f), 2400.f); if (g > -1e8f) { at.z = g; } }
		SilentRain(at, &s);
	}
	else
	{
		const bool full = pull >= kFull;
		const auto Again = [&](float wait, float share, bool echo) { Shot e = s; e.id = nextId++; e.serial = nextSerial++; e.wait = wait; e.damage *= share; e.guard *= share; e.echo = echo; e.ammo = Ammo::None; e.infused = e.ring = false; e.gain = 0; e.mend = 0.f; newShots.push_back(e); };
		if (full && !s.lure && hero.Awake(Weapon::Refrain)) { Again(0.24f, 0.5f, true); Emit(Ev::EchoSpawn, hero.pos, dir, -1, 0, 0.24f); }
		if (s.prime && hero.masteryDone[static_cast<int>(w)] && hero.altFinisher[static_cast<int>(w)] && w != Weapon::LedgerBow) { Again(0.10f, 0.45f, false); }
		shots.push_back(s);
	}
	a.recover = d.recover;
	if (Throws(d.style)) { a.row = a.sinceShot < 0.9f ? std::min(a.row + 1, 3) : 1; a.recover *= 1.f - 0.22f * static_cast<float>(a.row - 1); }
	a.sinceShot = 0.f; a.pull = a.full = 0.f; a.steady *= 0.25f; a.ring = a.rolled = a.fresh = false;
	ReachRun::Loosed(*this, in);
}

/** One slice with the weapon up, or with both hands busy loading it. */
void Duel::AimTick(float dt, const HeroInput& in)
{
	const Weapon w = hero.Current();
	const RangedDef& d = GetRanged(w);
	AimState& a = hero.aim;
	const RangedSign& sign = Sign(w);
	const float pace = in.mounted ? Clamp01(in.pace / 1900.f) : Clamp01(Len2D(in.move));
	if (d.style == Style::None) { HeroEnter(Act::Free, 0.f); return; }
	a.look = in.aimPitch;
	if (hero.act == Act::Reload)
	{
		hero.control = in.mounted ? 1.f : std::max(0.32f, d.control * 0.75f);
		if (in.aim) { hero.yaw += Clamp(Wrap180(in.aimYaw - hero.yaw), -540.f * dt, 540.f * dt); }
		else if (Len2D(in.move) > 0.3f) { hero.yaw += Clamp(Wrap180(DirYaw(in.move) - hero.yaw), -420.f * dt, 420.f * dt); }
		uint8_t& left = quiver->undone[static_cast<int>(w)];
		const int i = std::clamp(d.stages - static_cast<int>(left), 0, 3);
		a.part = i;
		if (d.stages > 0) { a.span = d.stage[i] * hero.mods.reload * (in.mounted ? 1.f + 0.35f * pace : 1.f) * (hero.chill > 0.f ? 1.2f : 1.f); }
		if (a.load <= 0.f) { Emit(Ev::Load, hero.pos + Vec3(0.f, 0.f, in.mounted ? 200.f : 115.f), YawDir(hero.yaw), static_cast<int>(w), i, static_cast<float>(left), d.part[i]); }
		a.load += dt;
		if (a.load < a.span) { return; }
		a.load = 0.f;
		if (d.stages == 0) { quiver->lure = !quiver->lure; }
		else if (--left > 0) { return; }
		Emit(Ev::Load, hero.pos + Vec3(0.f, 0.f, in.mounted ? 200.f : 115.f), YawDir(hero.yaw), static_cast<int>(w), 9, 0.f, "Ready");
		HeroEnter(in.aim ? Act::Aim : Act::Free, in.aim ? 1e9f : 0.f);
		a.raise = in.aim ? 0.4f : 0.f; a.hip = false;
		return;
	}

	hero.control = in.mounted ? 1.f : a.pull > 0.4f ? d.control * 0.85f : d.control;
	hero.yaw += Clamp(Wrap180(in.aimYaw - hero.yaw), -900.f * dt, 900.f * dt);
	if (in.aim) { a.hip = false; }
	RangedCall c{*this, in, d, w};
	c.dt = dt;
	if (in.mounted) { c.rate = 1.f - 0.35f * pace; c.sway = 1.4f + 0.9f * pace; }
	if (sign.draw) { sign.draw(c); }

	a.raise = std::min(1.f, a.raise + dt / std::max(d.raise * (a.hip ? 0.7f : 1.f), 0.02f));
	const bool press = in.loose && !a.pressed, up = a.raise >= 1.f && a.recover <= 0.f;
	a.pressed = in.loose;
	const bool some = d.ammo == Ammo::None ? a.away <= 0.f : quiver->Of(d.ammo) > 0;
	const float pullRate = c.rate * (hero.chill > 0.f ? 0.85f : 1.f) / std::max(d.draw * hero.mods.draw, 0.02f);
	if (Pulls(d.style))
	{
		if (press && !some) { Emit(Ev::Dry, Muzzle(in), {}, static_cast<int>(w), 1, 0.f, "empty"); }
		if (a.blocked && !in.loose) { a.blocked = false; }
		if (up && some && !a.blocked && (in.loose || a.tap))
		{
			if (a.pull <= 0.f) { Emit(Ev::Nock, Muzzle(in), Look(in.aimYaw, in.aimPitch), static_cast<int>(w), static_cast<int>(d.style)); }
			a.pull = std::min(1.f, a.pull + dt * pullRate);
		}
		if (a.pull >= 1.f) { a.full += dt; }
		// Letting go of the aim with the string still held lets it down without a shot.
		if (a.pull > 0.f && !a.hip && !in.aim && in.loose) { a.pull = a.full = 0.f; a.blocked = true; a.tap = false; }
		else if (a.pull > 0.f && !in.loose)
		{
			if (a.pull >= kLeast) { a.tap = false; Loose(in, a.pull); }
			else { a.tap = true; }
		}
		else if (press && !up && some) { a.tap = true; }
	}
	else if (Throws(d.style))
	{
		if (press) { if (some) { a.tap = true; } else { Emit(Ev::Dry, Muzzle(in), {}, static_cast<int>(w), 1, 0.f, d.ammo == Ammo::None ? "away" : "empty"); } }
		if (a.tap && !some) { a.tap = false; }
		if (a.tap && up)
		{
			if (a.pull <= 0.f) { Emit(Ev::Nock, Muzzle(in), Look(in.aimYaw, in.aimPitch), static_cast<int>(w), static_cast<int>(d.style)); }
			a.pull = std::min(1.f, a.pull + dt * pullRate);
			if (a.pull >= 1.f) { a.tap = false; Loose(in, 1.f); }
		}
		else if (!a.tap) { a.pull = 0.f; }
	}
	else
	{
		if (press) { a.tap = true; }
		if (a.tap && a.raise >= 1.f)
		{
			a.tap = false;
			if (!some) { Emit(Ev::Dry, Muzzle(in), {}, static_cast<int>(w), 1, 0.f, "empty"); }
			else if (quiver->undone[static_cast<int>(w)] > 0) { Emit(Ev::Dry, Muzzle(in), {}, static_cast<int>(w), 0, 0.f, "unloaded"); if (a.sinceShot > 0.3f) { StartReload(in); return; } }
			else if (a.recover <= 0.f) { Loose(in, 1.f); }
		}
	}

	// The reticle: wide while she walks or has only just raised it, small once a full pull is held still.
	const bool set = Pulls(d.style) ? a.pull >= kFull : a.raise >= 1.f;
	const bool still = pace < 0.1f && !in.airborne, lined = ReachRun::Lined(*this, dt, in);
	if (set && lined) { a.steady = std::max(a.steady, kLined); }
	if (set && (still || c.firm || lined)) { a.steady = std::min(1.f, a.steady + dt / std::max(d.settle * c.settle, 0.02f)); }
	else if (!still && !c.firm) { a.steady = std::max(0.f, a.steady - dt * 1.8f); }
	if (Pulls(d.style) && a.full > 4.f) { a.steady = std::min(a.steady, Clamp01(1.f - (a.full - 4.f) * 0.5f)); }   // arms tire
	const float wide = AimSway(d.sway * hero.mods.sway) * c.sway * (1.f + 0.9f * (in.mounted || lined ? 0.f : pace)) * (a.hip ? 2.4f : 1.f) * (in.airborne && !c.firm ? 1.5f : 1.f) * (in.crouched ? 0.8f : 1.f);
	const float spread = wide * (1.f - 0.86f * a.steady);
	a.spread = c.snap ? std::min(a.spread, spread) : Damp(a.spread, spread, a.spread <= 0.f ? 1e3f : 9.f, dt);
	a.wave += dt;
	a.yaw = a.spread * (0.75f * std::sin(a.wave * 1.9f) + 0.25f * std::sin(a.wave * 4.3f + 0.6f));
	a.pitch = a.spread * 0.65f * (0.7f * std::sin(a.wave * 2.6f + 1.3f) + 0.3f * std::sin(a.wave * 5.1f));
}

/** Moves a shot by one slice. True when it touched a body or a wall, and then it is left at that point. */
bool Duel::Advance(Shot& s, float dt, Contact& c, bool seenOnly) const
{
	const Vec3 a = s.pos;
	Vec3 b = a + s.vel * dt - Vec3(0.f, 0.f, 0.5f * s.fall * dt * dt);
	s.vel.z -= s.fall * dt;
	const Vec3 dir = Norm(b - a);
	RayHit h = probe ? probe->Ray(a, b) : RayHit();
	if (ReachRun::Bounce(*this, s, a, b, h, c.pos, c.normal)) { c.banked = true; return false; }
	if (h.hit && s.through > 0)
	{
		// A screen, a door leaf or a curtain has a back as well. A wall is thicker than her arrow is long.
		const Vec3 far = h.pos + dir * 60.f;
		const RayHit back = probe->Ray(far, h.pos + dir * 0.5f);
		if (back.hit && back.dist > 14.f && back.dist < 59.f && Dot(back.normal, dir) > 0.2f)
		{
			--s.through;
			c.passed = true; c.pos = h.pos; c.normal = h.normal;
			s.pos = back.pos + dir * 2.f; s.flown += Dist(s.pos, a);
			return false;
		}
	}
	if (h.hit) { b = h.pos; }
	float first = 1e9f;
	for (const Fighter& f : foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || f.id == s.last || (seenOnly && f.hidden && f.reveal <= 0.f && !f.aware)) { continue; }
		Vec3 c1, c2;
		if (SegSeg(a, b, f.pos + Vec3(0.f, 0.f, f.radius * 0.5f), f.pos + Vec3(0.f, 0.f, std::max(f.height - f.radius * 0.5f, f.radius)), c1, c2) > s.radius + f.radius) { continue; }
		const float at = Dist(a, c1);
		if (at < first) { first = at; c.foe = f.id; c.pos = Mix(c1, c2, 0.35f); s.touch = c1; }
	}
	if (c.foe >= 0) { s.flown += first; s.pos = c.pos; c.normal = -dir; return true; }
	s.flown += Dist(a, b);
	s.pos = b;
	if (h.hit) { c.wall = true; c.pos = h.pos; c.normal = h.normal; }
	return h.hit;
}

/** What comes with an impact besides the blow itself. `Kindle`, `Shock` and `React` do it, and the reticle has to know. */
void Duel::Besides(const Shot& s, const Fighter& f, bool plate, float& damage, float& guard) const
{
	const bool strong = f.IsBoss() || f.elite;
	const float each = strong ? 1.f : 0.f, crack = Mul(Stat::GuardDamage);
	damage = guard = 0.f;
	if (GetRanged(s.arm).style == Style::Sling && !plate) { guard += 12.f * each; }
	if (s.heavy && !s.echo && f.react <= 0.f) { guard += f.burn > 0.f ? 12.f : f.chill > 0.f ? (f.IsBoss() ? 24.f : 35.f) : 0.f; }
	if (!s.infused) { return; }
	switch (s.element)
	{
	case Element::Lightning: damage += 12.f; guard += 10.f * crack + 10.f * each; break;
	case Element::Stone: damage += 4.f; guard += 30.f * crack; break;
	case Element::Wind: guard += 16.f * each; break;
	case Element::Water: guard += 8.f * each; break;
	case Element::Wood: guard += 14.f * each; break;
	default: break;
	}
}

Duel::Verdict Duel::Judge(const Shot& s, const Fighter& f) const
{
	Verdict v;
	if (s.lure) { v.fate = Fate::Lure; return v; }
	// A dust copy looks like the Oracle through the sights as well.
	if (f.kind == Foe::Copy) { if (const Fighter* b = Find(boss.fighter)) { return Judge(s, *b); } }
	if (f.kind == Foe::Singer) { if (!boss.Active() || boss.order[boss.breath % 4] != f.mvIndex || f.act != Act::Charge) { v.fate = Fate::Turned; v.why = "Out of turn"; } return v; }
	const RangedDef& d = GetRanged(s.arm);
	const bool buckle = ReachRun::Buckle(*this, s, f), front = std::fabs(Wrap180(DirYaw(Flat(-s.vel)) - f.yaw)) < 70.f && f.bare <= 0.f && !buckle, open = f.Open(), fresh = Unaware(f);
	const bool plate = f.kind == Foe::Bulwark && front && !s.heavy && !open;
	float ward = 1.f, hold = 1.f;
	bool opens = false;
	if (plate) { v.scale = s.echo ? 1.f : d.armour / 0.35f; ward = s.echo ? 1.f : 0.35f; v.why = "Plate"; }
	else if (fresh) { v.scale = 1.5f; }
	if (f.IsBoss() && !open)
	{
		if (f.boss == Boss::SilkWidow && boss.hanging) { ward = 0.35f; hold = 0.5f; v.why = "She hangs from her web"; }
		else if (f.boss == Boss::KeelEater && boss.chained) { ward = 0.45f; v.why = "The chain holds it"; }
		else if (f.boss == Boss::SnowMarshal) { ward = front ? 0.10f : 1.25f; hold = front ? 0.6f : 1.f; v.why = front ? "The shield turns it" : ""; }
		else if (f.boss == Boss::MuteChoir) { ward = 0.12f; hold = 0.3f; v.why = "The hymn protects him"; }
		else if (f.boss == Boss::GateSculptor) { ward = f.act == Act::Reel ? 1.3f : 0.30f; v.why = f.act == Act::Reel ? "" : "Wait for the hammer to stick"; }
		else if (f.boss == Boss::GlassDancer && f.reveal <= 0.f) { ward = 1.5f; opens = true; }
		else if (f.boss >= Boss::LockWarden) { ward = FarShot::Ward(*this, f, s, hold, opens, v.why); }
		if (!opens && FarShot::Beyond(*this, f)) { ward *= 0.25f; hold *= 0.25f; v.why = "Too far off. Come closer"; }
	}
	if (f.caged > 0.f) { ward *= 1.3f; }
	float more = 0.f, crack = 0.f;
	Besides(s, f, plate, more, crack);
	const float g = s.guard * hold * (s.echo ? Mul(Stat::EchoGuardDamage) : Mul(Stat::GuardDamage)) + crack;
	const float every = ward * (1.f - 0.04f * static_cast<float>(hero.fear)) * (f.split > 0.f ? 1.2f : 1.f) * (open ? 1.4f : 1.f);
	v.damage = s.damage * v.scale * every * (s.echo ? Mul(Stat::EchoDamage) : Mul(s.heavy ? Stat::HeavyDamage : Stat::LightDamage)) * (f.act == Act::Reload ? kReloadHurt : 1.f) * (gear ? gear->Bite(s.arm) : 1.f) + more * every;
	v.share = Clamp01(v.damage / std::max(f.hp, 1.f));
	if (fresh && !plate && !buckle && !f.elite && !f.giant && !s.echo && d.quiet > 0.f && s.pull >= 0.8f && s.flown <= d.quiet) { v.fate = Fate::Quiet; v.damage = f.hp; v.share = 1.f; return v; }
	if (fresh && f.elite && d.quiet > 0.f) { v.why = "Too strong for a quiet hit"; }
	if (f.kind == Foe::Dummy) { v.fate = Fate::Hit; return v; }
	if (v.damage >= f.hp) { v.fate = Fate::Kill; }
	else if ((g >= f.guard && !open) || opens) { v.fate = Fate::Break; }
	else if (ward < 1.f) { v.fate = Fate::Turned; }
	return v;
}

/** Flies the shot ahead of time, so that the reticle can say what will come of it. */
void Duel::Foresee(const HeroInput& in)
{
	foresight = Foresight();
	const AimState& a = hero.aim;
	if (hero.act != Act::Aim && hero.act != Act::Reload) { return; }
	const Weapon w = hero.Current();
	const RangedDef& d = GetRanged(w);
	if (d.style == Style::None) { return; }
	const Vec3 muzzle = Muzzle(in);
	int over = -1;
	foresight.mark = foresight.land = SightPoint(in, muzzle, true, &over);
	foresight.foe = over;
	if (d.ammo == Ammo::None ? a.away > 0.f : quiver->Of(d.ammo) < 1) { foresight.fate = Fate::Empty; return; }
	if (quiver->undone[static_cast<int>(w)] > 0 || hero.act == Act::Reload) { foresight.fate = Fate::Unloaded; return; }
	Shot s = Make(in, Pulls(d.style) && a.pull > 0.f ? a.pull : 1.f, false);
	Contact c;
	// A disc turns round at the end of its reach. Everything else flies on and drops.
	const bool disc = d.style == Style::Chakram;
	for (int i = 0; i < 80 && s.flown < d.reach * (disc ? 1.f : 1.8f); ++i) { const Vec3 was = s.pos; const bool met = Advance(s, 1.f / 40.f, c, true); if (ReachRun::Shows(*this, s, was, foresight)) { return; } if (!s.lure && FarShot::Shows(*this, s, was, foresight)) { return; } if (met) { break; } }
	if (const Fighter* f = disc ? Find(c.foe) : nullptr) { if (s.flown > d.reach + s.radius + f->radius) { c.foe = -1; } }
	foresight.land = s.pos;
	if (const Fighter* f = Find(c.foe))
	{
		const Verdict v = Judge(s, *f);
		foresight.fate = v.fate; foresight.foe = c.foe; foresight.why = v.why;
		foresight.share = v.share; foresight.hint = ReachRun::Hint(*this, s, *f);
	}
	else if (s.lure) { foresight.fate = Fate::Lure; }
	else if (over >= 0) { foresight.fate = c.wall ? Fate::Cover : Fate::Far; if (d.fall > 1.f && s.flown > d.reach) { foresight.fate = Fate::Far; } }
}

/** What an element does at the end of a flight: one impact, one effect. */
void Duel::Kindle(const Shot& s, Fighter* f, const Vec3& at)
{
	const Vec3 dir = Norm(s.vel);
	const int n = static_cast<int>(s.element), id = f ? f->id : -1;
	const uint32_t serial = nextSerial++;
	if (s.element != Element::Lightning) { Emit(Ev::Burst, at, dir, n, id, 90.f); }
	else { Emit(Ev::Bolt, at - dir * 90.f, dir * 90.f, 0, id); }
	if (!f) { return; }
	const bool boss_ = f->IsBoss();
	switch (s.element)
	{
	case Element::Lightning:
	{
		const bool soaked = Soaked(*f);
		HurtFoe(*f, Touchless(12.f, 10.f, 40.f), hero.pos, serial, 0, false, 1.f, 1.f);
		Shock(*f, 0.5f, 10.f);
		Arc(*f, soaked ? 3 : 1, 12.f, 9.f);
		break;
	}
	case Element::Fire: if (f->Alive()) { f->burn = std::max(f->burn, f->wet > 0.f ? 2.f : 5.f); } break;
	case Element::Frost: if (f->Alive()) { f->chill = std::max(f->chill, boss_ ? 3.f : 5.f); f->burn = 0.f; } break;
	case Element::Wind: Shock(*f, 0.6f, 16.f); if (!f->giant && !boss_) { f->push = Norm(Flat(dir)) * 620.f; } break;
	case Element::Water: if (f->Alive()) { f->wet = std::max(f->wet, 8.f); f->burn = 0.f; Shock(*f, 0.25f, 8.f); } break;
	case Element::Stone: HurtFoe(*f, Touchless(4.f, 30.f, 60.f), hero.pos, serial, 0, false, 1.f, 1.f); break;
	case Element::Wood: if (f->Alive() && !boss_ && !f->elite && !f->Open()) { FoeEnter(*f, Act::Reel, 1.4f); } else { Shock(*f, 0.3f, 14.f); } break;
	case Element::Light: f->reveal = std::max(f->reveal, 8.f); f->mark = std::max(f->mark, 6.f); break;
	default: break;
	}
}

/** The projectile stays where it is until she comes for it. */
void Duel::Leave(const Shot& s, const Vec3& at, const Vec3& dir, Fighter* f, bool quiet, float reach)
{
	Stuck k;
	k.id = nextId++; k.ammo = s.ammo; k.arm = s.arm; k.pos = at; k.dir = dir; k.reach = reach; k.quiet = quiet; k.missed = !f; k.origin = s.origin;
	if (f)
	{
		k.foe = f->id;
		const Vec3 off = at - f->pos;
		k.off = {Dot(off, YawDir(f->yaw)), Dot(off, YawRight(f->yaw)), off.z};
		k.yaw = Wrap180(DirYaw(dir) - f->yaw);
	}
	lodged.push_back(k);
	if (lodged.size() > kStuckMost) { lodged.erase(lodged.begin()); }
}

void Duel::ShotLands(Shot& s, Fighter& f, const Contact& c)
{
	const RangedDef& d = GetRanged(s.arm);
	const Vec3 dir = Norm(s.vel), back = f.pos - Norm(Flat(s.vel)) * 220.f;
	const Verdict v = Judge(s, f);
	const bool strong = f.elite || f.IsBoss(), windup = f.act == Act::Attack && f.mv && f.t < f.mv->FirstHit(), opened = f.Open(), aware = f.aware, post = f.kind == Foe::Dummy;
	const bool infused = s.infused, quiet = v.fate == Fate::Quiet, plate = f.kind == Foe::Bulwark && v.why[0] == 'P';
	const bool dived = ReachRun::Diving(f);
	bool landed = true;
	s.landed = true;
	ReachRun::Unbuckle(*this, s, f);
	striking = s.arm; landing = s.id;
	if (quiet)
	{
		f.keep = true; f.asleep = d.blunt;
		Kill(f, false);
		hitStop = std::max(hitStop, 0.03f);
		Emit(Ev::Slay, c.pos, dir, f.id, 0, 1.f, d.blunt ? "knock" : "shot");
	}
	else
	{
		Strike k;
		k.damage = s.damage; k.guard = s.guard; k.push = s.push; k.flags = static_cast<uint16_t>(SF_Thrust | (s.heavy ? SF_Heavy : 0));
		const uint64_t mine = (static_cast<uint64_t>(s.serial) << 6) | 63u;
		const float bite = s.echo ? 1.f : AnswerBite(mine);
		landed = HurtFoe(f, k, back, s.serial, 0, s.echo, v.scale * bite, bite);
		if (landed && !s.echo) { Answered(mine, c.pos, dir, f.id); }
		// A stone to an unprotected head leaves a man swaying.
		if (d.style == Style::Sling && !plate) { Shock(f, 0.9f, 12.f); }
	}
	const bool killed = !f.Alive();
	if (landed || f.giant) { ReachRun::Ground(*this, s, f, dived); }     // what a giant carries stops the arrow, and not the jolt
	if (landed) { ReachRun::Pass(*this, s, f, opened); }
	if (infused) { Kindle(s, &f, c.pos); s.infused = false; }
	if (!s.echo && !post)
	{
		if (killed && (s.prime || quiet)) { Emit(Ev::MasteryKill, f.pos, {}, static_cast<int>(s.arm)); GainCharge(s.gain); HealUp(ModValue(ModEffect::HealOnKill, 0.f)); }
		if (strong && windup) { Emit(Ev::EliteCounter, f.pos, {}, static_cast<int>(s.arm), f.id); }
		if (landed && s.prime && s.mend > 0.f) { GuardUp(s.mend); }
		if (landed && s.prime && ModValue(ModEffect::ParryCharge, 0.f) > 0.f && ++primes % 3 == 0) { GainCharge(1); }     // nobody parries with a bow
		if (landed && s.pull >= kFull && PlainTrial(s.arm)) { TrialMark(s.arm, ++fullRow); }
	}
	float reach = 130.f;
	if (Sign(s.arm).impact && !s.back)
	{
		const HeroInput none;
		RangedCall call{*this, none, d, s.arm};
		call.shot = &s; call.foe = &f; call.at = c.pos; call.normal = c.normal; call.killed = killed; call.quiet = quiet; call.opened = opened; call.broke = !opened && !killed && f.Open(); call.wasAware = aware;
		Sign(s.arm).impact(call);
		reach = call.reach;
	}
	striking = Weapon::Count; landing = -1;
	s.last = f.id;
	if (landed && s.life > 0.f && s.pierce-- > 0) { s.damage *= 0.75f; s.guard *= 0.75f; return; }
	if (d.style == Style::Chakram) { if (!s.home) { s.home = true; s.serial = nextSerial++; s.pierce = 9; s.fall = 0.f; } return; }
	s.life = 0.f;
	if (s.echo || infused || !GetAmmo(s.ammo).recover) { return; }
	Emit(Ev::Stick, c.pos, c.normal, static_cast<int>(s.ammo), landed ? 1 : 3, 0.f);
	if (landed) { Leave(s, c.pos, dir, &f, quiet, reach); }
	else
	{
		// Turned aside: it lies at his feet.
		Vec3 at = f.pos - Norm(Flat(s.vel)) * (f.radius + 30.f);
		const float g = probe ? probe->Ground(at + Vec3(0.f, 0.f, 90.f), 400.f) : at.z;
		if (g > -1e8f) { at.z = g; }
		Leave(s, at + Vec3(0.f, 0.f, 3.f), YawDir(DirYaw(dir) + 70.f), nullptr, false, reach);
	}
}

void Duel::FlyShot(Shot& s, float dt)
{
	if (s.wait > 0.f) { s.wait -= dt; s.life += dt; return; }
	const RangedDef& d = GetRanged(s.arm);
	const bool disc = d.style == Style::Chakram;
	if (s.home)
	{
		// Back to the hand that threw it.
		const float most = ShotSpeed(d.speed * hero.mods.speed);
		const Vec3 to = ReachRun::Way(*this, s) - s.pos;
		if (!s.along && (Len(to) < 60.f + most * dt || (s.back && s.life < 0.1f))) { s.life = 0.f; hero.aim.away = std::min(hero.aim.away, 0.02f); ReachRun::Caught(*this, s); Emit(Ev::Pick, s.pos, {}, static_cast<int>(s.ammo), 0, 0.f, "caught"); return; }
		const float yaw = DirYaw(s.vel), off = Wrap180(DirYaw(to) - yaw);
		s.vel = Look(yaw + Clamp(off, -2000.f * dt, 2000.f * dt), std::fabs(off) > 60.f ? 0.f : std::atan2(to.z, Len2D(to)) / kDeg) * std::min(most, Len(s.vel) + (std::fabs(off) < 40.f ? 5200.f : 0.f) * dt);
	}
	else if (disc && !s.arched) { s.vel = Norm(s.vel) * (ShotSpeed(d.speed * hero.mods.speed) * (1.f - 0.65f * Smooth(0.6f, 1.f, s.flown / d.reach))); }     // it hangs before it turns
	Contact c;
	const Vec3 from = s.pos;
	const bool met = Advance(s, dt, c, false);
	if (!s.lure && FarShot::Meets(*this, s, from)) { return; }     // something of the arena stood nearer
	if (ReachRun::Meets(*this, s, from)) { return; }
	if (c.banked) { Emit(Ev::Reach, c.pos, c.normal, static_cast<int>(ReachCue::Bank)); }
	if (met)
	{
		if (c.foe >= 0 && !s.lure) { ShotLands(s, *Find(c.foe), c); return; }
		if (s.lure)
		{
			s.life = 0.f; s.pos = c.pos;
			noises.push_back({s.pos + c.normal * 14.f, 1250.f, true});
			Emit(Ev::Clack, s.pos, c.normal, c.foe);
		}
		else
		{
			// A miss is heard by whoever stands near it.
			noises.push_back({c.pos + c.normal * 14.f, d.style == Style::Musket ? 1100.f : d.style == Style::Sling ? 760.f : d.style == Style::Tube ? 320.f : 640.f});
			Emit(Ev::Stick, c.pos, c.normal, static_cast<int>(s.ammo), GetAmmo(s.ammo).recover && !s.infused && !s.echo ? 0 : 3, 0.f);
			const bool spentFire = s.infused;
			if (s.infused) { Kindle(s, nullptr, c.pos); s.infused = false; }
			if (disc && !s.home) { s.home = true; s.last = -1; s.serial = nextSerial++; s.pierce = 9; s.fall = 0.f; s.pos = c.pos + c.normal * 8.f; s.vel = c.normal * d.speed; }
			else
			{
				s.life = 0.f;
				// A disc that meets a wall on its way back drops there, unless she finds the spare first.
				if (!s.echo && !spentFire && (disc || GetAmmo(s.ammo).recover) && !FarShot::Owed(*this, s)) { Leave(s, c.pos - Norm(s.vel) * (disc ? 6.f : 0.f), Norm(s.vel), nullptr, false, 130.f); }
			}
		}
		if (Sign(s.arm).impact && !s.back)
		{
			const HeroInput none;
			RangedCall call{*this, none, d, s.arm};
			call.shot = &s; call.at = c.pos; call.normal = c.normal;
			if (s.lure) { call.foe = Find(c.foe); }
			Sign(s.arm).impact(call);
		}
		return;
	}
	if (c.passed) { Emit(Ev::Stick, c.pos, c.normal, static_cast<int>(s.ammo), 2, 0.f); }
	if (disc && !s.home && s.flown > d.reach) { s.home = true; s.last = -1; s.serial = nextSerial++; s.pierce = 9; s.fall = 0.f; }
}

/** Arrows in fallen bodies and in walls come back to whoever walks past them. */
void Duel::StuckTick(float dt)
{
	for (Stuck& k : lodged)
	{
		k.t += dt;
		const Fighter* f = k.foe >= 0 ? Find(k.foe) : nullptr;
		if (k.foe >= 0 && !f)
		{
			// The body is gone. What stuck in it lies on the ground.
			k.foe = -1;
			const float g = probe ? probe->Ground(k.pos + Vec3(0.f, 0.f, 60.f), 500.f) : k.pos.z;
			if (g > -1e8f) { k.pos.z = g + 4.f; }
		}
		if (f)
		{
			// He falls over, and the arrow with him.
			const float down = f->Alive() ? 0.f : Smooth(0.f, 0.6f, f->t);
			k.pos = f->pos + Turn({k.off.x, k.off.y, Lerp(k.off.z, std::min(k.off.z, 34.f), down)}, f->yaw);
			k.dir = YawDir(f->yaw + k.yaw);
			if (f->Alive()) { continue; }
		}
		if (k.t < 0.3f || hero.act == Act::Dead || Dist2D(k.pos, hero.pos) > k.reach || k.pos.z < hero.pos.z - 130.f || k.pos.z > hero.pos.z + 270.f) { continue; }
		if (k.ammo == Ammo::None) { hero.aim.away = 0.f; }
		else if (Fill(k.ammo, 1) == 0) { continue; }
		Emit(Ev::Pick, k.pos, {}, static_cast<int>(k.ammo), quiver->Of(k.ammo), 0.f, k.quiet ? "quiet" : "");
		if (Sign(k.arm).pick)
		{
			const HeroInput none;
			RangedCall call{*this, none, GetRanged(k.arm), k.arm};
			call.at = k.pos; call.quiet = k.quiet;
			Sign(k.arm).pick(call);
		}
		k.id = 0;
	}
	lodged.erase(std::remove_if(lodged.begin(), lodged.end(), [](const Stuck& k) { return k.id == 0; }), lodged.end());
}

/** A musketeer's turn. False when he should do what every other foe does: keep his distance and wait. */
bool Duel::Marksman(Fighter& f, float dt, float dist)
{
	const FoeDef& d = GetFoe(f.kind);
	if (d.moves.size() < 2) { return false; }
	const Vec3 to = Flat(hero.pos - f.pos);
	if (dist < 270.f && f.aware)
	{
		// Too near to load or to aim: he swings the stock, then gives ground.
		if (f.cool <= 0.f && std::fabs(hero.pos.z - f.pos.z) < 180.f && !hidingHero) { FoeBegin(f, d.moves[1], 1); return true; }
		f.yaw += Clamp(Wrap180(DirYaw(to) - f.yaw), -320.f * dt, 320.f * dt);
		f.vel = Norm(to) * (-d.speed * 0.75f);
		return true;
	}
	if (f.spent)
	{
		FoeEnter(f, Act::Reload, kFoeReload);
		Emit(Ev::Load, f.pos + Vec3(0.f, 0.f, 120.f), YawDir(f.yaw), -1, 0, 4.f, "soldier");
		return true;
	}
	if (!f.aware || f.cool > 0.f || dist > 2900.f || std::fabs(hero.pos.z - f.pos.z) > 1500.f || hidingHero) { return false; }
	FoeBegin(f, d.moves[0], 0);
	return true;
}
} // namespace ab
