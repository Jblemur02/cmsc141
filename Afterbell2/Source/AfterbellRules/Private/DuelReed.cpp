// Reed Delta, Ochre Expanse and Basalt March: what six guardians do to their arenas, and what their weapons do when awake.
// Every guardian shrugs off most of a blow until the player has used what the arena offers. Then he stands open for a while.
#include "RangedBoss.h"
#include "Reed.h"
#include <cstring>

namespace ab
{
namespace
{
Strike Blow(float r, float dmg, float guard, int flags, float push = 260.f)
{
	Strike s;
	s.shape = Shape::Disc; s.reach = r; s.damage = dmg; s.guard = guard;
	s.flags = static_cast<uint16_t>(flags); s.push = push; s.z0 = -120.f; s.z1 = 260.f;
	return s;
}
bool Doing(const Fighter& f, const char* id) { return f.act == Act::Attack && f.mv && std::strcmp(f.mv->id, id) == 0; }
/** The five volleys of the Auditor, by the only thing they share: they leave from the bow. */
bool Volley(const Move& m) { return !m.strikes.empty() && m.strikes[0].shape == Shape::Shot; }

constexpr float kGateBand = 48.f, kGateOpen = 300.f;
constexpr float kSurgeSpeed = 800.f, kSurgeWait = 0.75f, kSurgeHeight = 64.f;
constexpr float kCrackHalf = 18.f, kCrackReach = 1150.f;
constexpr int kMostKnocks = 8;
} // namespace

bool Duel::ReedBegin(Fighter& f, const char* id)
{
	const std::vector<BossMove>& all = GetBoss(f.boss).moves;
	for (size_t i = 0; i < all.size(); ++i) { if (std::strcmp(all[i].move.id, id) == 0) { FoeBegin(f, all[i].move, static_cast<int>(i)); return true; } }
	return false;
}

/** A marked place where something lands `delay` seconds from now. The mark shrinks as it falls. */
void Duel::ReedOmen(const Vec3& at, float radius, float delay, float damage, float guard, int flags, int from, const char* tag)
{
	// `order` is what falls: thorns, arrows or stone. `hp` keeps the whole delay, so the mark knows how far along it is.
	AddProp(PropKind::Omen, at, radius, 10.f, delay, delay + 0.05f, tag[0] == 's' ? 2 : tag[0] == 'a' ? 1 : 0);
	props.back().t = delay;
	Later l;
	l.t = delay; l.from = from; l.pos = at; l.serial = nextSerial++; l.tag = tag;
	l.strike = Blow(radius, damage, guard, flags);
	later.push_back(l);
}

void Duel::ReedStart()
{
	reed = ReedFight();
	const Fighter* f = Find(boss.fighter);
	reed.ear = hero.pos;
	if (!f) { return; }
	if (boss.id == Boss::SandAuditor) { reed.need = 3; }
	if (boss.id == Boss::CopperHerdsman)
	{
		for (int i = 0; i < 7; ++i) { AddProp(PropKind::Beast, f->pos + YawDir(f->yaw + 80.f + 33.f * static_cast<float>(i)) * 270.f, 85.f, 150.f, 1.f, 1e9f, i); props.back().yaw = f->yaw; }
	}
}

void Duel::ReedInput(float dt, const HeroInput& in)
{
	reed.riding = in.mounted;
	if (!boss.Active() || boss.id != Boss::CaveListener) { return; }
	// The host measures how loud her steps are. Without one they are taken from what she is told to do.
	float loud = in.noise;
	if (loud <= 0.f && Len2D(in.move) > 0.1f) { loud = in.crouched ? 70.f : in.sprinting ? 950.f : 460.f * Len2D(in.move); }
	if (hero.act == Act::Attack || hero.act == Act::Awaken || hero.act == Act::Cast) { loud = std::max(loud, 1100.f); }
	if (hero.act == Act::Dodge || hero.act == Act::Roll) { loud = std::max(loud, 800.f); }
	reed.masked = false;
	for (const Prop& p : props) { reed.masked = reed.masked || (p.kind == PropKind::Rubble && p.life > 0.f && Dist2D(p.pos, hero.pos) < kRubbleNoise); }
	reed.loud = reed.masked ? 0.f : loud;
	(void)dt;
}

/** Stones, baskets and standing cattle take up room. They shove, and they are never a wall: nobody can be shut in by them. */
void Duel::ReedCrowd()
{
	if (hero.warping || reed.riding || hero.act == Act::Dead || hero.act == Act::Dodge || hero.act == Act::Roll) { return; }
	for (const Prop& p : props)
	{
		const bool solid = (p.kind == PropKind::Rubble && p.open && p.life > 0.4f) || (p.kind == PropKind::Basket && p.alive) || (p.kind == PropKind::Beast && reed.stage != 2);
		const Vec3 off = Flat(hero.pos - p.pos);
		const float in = p.radius + hero.radius - Len2D(off);
		if (!solid || in <= 0.f || hero.pos.z > p.pos.z + p.height * 0.8f) { continue; }
		const Vec3 n = Norm(off, YawRight(p.yaw));
		const float room = std::min(in * 14.f, 460.f), has = Dot(Flat(hero.push), n);
		if (has < room) { hero.push += n * (room - has); }
	}
}

void Duel::ReedRules(Fighter& f, float dt)
{
	reed.t += dt;
	ReedCrowd();
	switch (boss.id)
	{
	case Boss::LockWarden: ReedLocks(f, dt); break;
	case Boss::BasketMaker: ReedBaskets(f, dt); break;
	case Boss::SandAuditor: ReedVolleys(f); break;
	case Boss::CopperHerdsman: ReedHerd(f, dt); break;
	case Boss::PillarBearer: ReedCracks(f, dt); break;
	case Boss::CaveListener: ReedStones(f, dt); break;
	default: break;
	}
	// None of them leaves the circle, however long the leap.
	const Vec3 out = Flat(f.pos - boss.centre);
	if (Len2D(out) > boss.radius * 0.93f && Dot(out, f.vel) > 0.f) { const Vec3 n = Norm(out); f.vel -= n * Dot(f.vel, n); }
}

// ---- The Lock Warden

/**
 * 0 fight, 1 he crosses to the far side, 2 the gates close, 3 a shut gate comes on as a wave.
 * Whoever stands on his side of the water when it shuts has nothing between the two of them.
 */
void Duel::ReedLocks(Fighter& f, float dt)
{
	ReedFight& d = reed;
	const auto Quiet = [&](float pause) { d.locks.clear(); d.stage = 0; d.t = 0.f; d.wait = pause; };
	const float pause = boss.phase > 0 ? 6.5f : 8.f;
	if ((d.stage == 1 || d.stage == 2) && !Doing(f, "lock_turn") && !Doing(f, "lock_wheel")) { Quiet(pause); }
	if (d.stage == 0)
	{
		if (!f.Open()) { d.wait -= dt; }
		if (d.wait > 0.f || f.act != Act::Free || !ReedBegin(f, "lock_turn")) { return; }
		// The place within reach that leaves the most room between them, without running her over.
		float best = -1e9f;
		for (int i = 0; i < 16; ++i)
		{
			Vec3 p = f.pos + YawDir(22.5f * static_cast<float>(i)) * 1200.f;
			const Vec3 off = Flat(p - boss.centre);
			if (Len2D(off) > boss.radius * 0.80f) { p = boss.centre + Norm(off) * (boss.radius * 0.80f); }
			Vec3 c1, c2;
			const float near_ = SegSeg(Flat(f.pos), Flat(p), Flat(hero.pos), Flat(hero.pos) + Vec3(0.f, 0.f, 1.f), c1, c2);
			const float score = Dist2D(p, hero.pos) - (near_ < 190.f ? 700.f : 0.f);
			if (score > best) { best = score; d.spot = p; }
		}
		d.stage = 1; d.t = 0.f;
		return;
	}
	if (d.stage == 1)
	{
		const Vec3 go = Flat(d.spot - f.pos);
		if (Len2D(go) > 30.f) { f.vel = Norm(go) * 1200.f; }
		if (f.t < 1.10f) { return; }
		const Vec3 to = Flat(hero.pos - f.pos), n = Norm(to, YawDir(f.yaw));
		const float dist = std::max(Len2D(to), 1.f);
		const int count = boss.phase > 0 && dist > 760.f ? 2 : 1;
		const float first = rng.P(0.5f) ? 1.f : -1.f;
		for (int i = 0; i < count; ++i)
		{
			ReedFight::Lock k;
			k.yaw = DirYaw(n);
			k.mid = f.pos + n * std::max(dist * (count > 1 ? (i ? 0.34f : 0.67f) : 0.50f), 140.f);
			k.side = (i ? -first : first) * rng.R(210.f, 400.f);
			if (Dist2D(k.mid + YawRight(k.yaw) * k.side, boss.centre) > boss.radius * 0.72f) { k.side = -k.side; }
			// Long enough to run there from where she stands, with a second to spare. The second gate waits for the first.
			const Vec3 door = k.mid + YawRight(k.yaw) * k.side;
			const float run = Dist2D(hero.pos, i ? d.locks[0].mid + YawRight(k.yaw) * d.locks[0].side : door) + (i ? Dist2D(d.locks[0].mid + YawRight(k.yaw) * d.locks[0].side, door) : 0.f);
			k.full = k.left = std::max(run / Tune().runSpeed + (boss.phase > 0 ? 1.0f : 1.3f), 2.1f + 0.9f * static_cast<float>(i));
			k.gap = kGateOpen;
			d.locks.push_back(k);
		}
		ReedBegin(f, "lock_wheel");
		Emit(Ev::Floor, d.locks[0].mid, n, f.id, 1, d.locks.back().full, "The gates are closing");
		boss.line = "The gates are closing"; boss.lineT = 2.f;
		d.stage = 2; d.t = 0.f; d.span = d.locks.back().full;
		return;
	}
	if (d.stage == 2)
	{
		f.vel = {};
		bool inside = true;
		for (size_t i = 0; i < d.locks.size(); ++i)
		{
			ReedFight::Lock& k = d.locks[i];
			k.left -= dt;
			k.gap = kGateOpen * Clamp01(k.left / k.full);
			const Vec3 n = YawDir(k.yaw);
			const float ahead = Dot(Flat(hero.pos - k.mid), n), aside = Dot(Flat(hero.pos - k.mid), YawRight(k.yaw)) - k.side;
			if (ahead > 0.f) { inside = false; }
			// The leaves of the gate are not a wall to hang on. They throw back whoever touches them.
			if (std::fabs(ahead) < kGateBand && std::fabs(aside) > k.gap && !hero.warping && hero.act != Act::Dead)
			{
				if (Dot(hero.push, n) * (ahead < 0.f ? -1.f : 1.f) < 500.f) { Emit(Ev::Wave, hero.pos, n, 3); }
				hero.push = n * (ahead < 0.f ? -1300.f : 1300.f);
			}
		}
		if (inside)
		{
			const float open = boss.phase > 0 ? 5.2f : 4.6f;
			Quiet(pause);
			ExposeBoss(f, open, "You are inside the lock");
			return;
		}
		for (size_t i = 0; i < d.locks.size(); ++i)
		{
			const ReedFight::Lock k = d.locks[i];
			if (k.left > 0.f || Dot(Flat(hero.pos - k.mid), YawDir(k.yaw)) < 0.f) { continue; }
			// Shut in her face. The water behind it has to go somewhere.
			d.locks.assign(1, k);
			d.stage = 3; d.t = 0.f; d.surge = 0.f; d.wet = false; ++d.rounds;
			f.guard = f.maxGuard;
			f.hp = std::min(f.maxHp, f.hp + f.maxHp * 0.02f);
			FoeEnter(f, Act::Free, 0.f);
			f.cool = 1.4f;
			boss.line = "The gate is shut. Jump the water"; boss.lineT = 1.8f;
			Emit(Ev::Telegraph, k.mid, YawDir(k.yaw), f.id, static_cast<int>(Cue::Dive), kSurgeWait, "surge");
			return;
		}
		return;
	}
	if (d.locks.empty()) { Quiet(pause); return; }
	ReedFight::Lock& k = d.locks[0];
	if (d.t < kSurgeWait) { return; }
	const Vec3 n = YawDir(k.yaw);
	const float before = d.surge;
	d.surge += kSurgeSpeed * dt;
	const float ahead = Dot(Flat(hero.pos - k.mid), n);
	if (!d.wet && ahead > before - 40.f && ahead < d.surge + 40.f && hero.pos.z < boss.centre.z + kSurgeHeight)
	{
		d.wet = true;
		Strike s = Blow(100.f, 14.f, 26.f, SF_Low | SF_Wake, 320.f);
		HurtHero(s, hero.pos - n * 60.f, nullptr, nullptr);
	}
	if (d.surge > boss.radius * 2.f) { Quiet(pause - 1.5f); }
}

// ---- The Basket Maker

/** 0 fight, 1 she weaves, 2 she is one of the baskets. */
void Duel::ReedBaskets(Fighter& f, float dt)
{
	ReedFight& d = reed;
	const auto Out = [&](float pause)
	{
		for (Prop& p : props) { if (p.kind == PropKind::Basket && p.alive) { p.life = std::min(p.life, p.id == d.truth ? 0.01f : 0.35f); p.open = false; } }
		f.hidden = false; f.aware = true;
		d.truth = -1; d.wrong = false; d.stage = 0; d.t = 0.f; d.wait = pause;
	};
	const float pause = boss.phase > 0 ? 6.5f : 8.5f;
	if (d.stage == 0)
	{
		if (!f.Open()) { d.wait -= dt; }
		if (d.wait <= 0.f && f.act == Act::Free && ReedBegin(f, "basket_weave")) { d.stage = 1; d.t = 0.f; }
		return;
	}
	if (d.stage == 1)
	{
		if (!Doing(f, "basket_weave")) { d.stage = 0; d.wait = 3.f; return; }
		if (f.t < 1.08f) { return; }
		const int n = boss.phase > 0 ? 6 : 4, real = rng.I(n);
		const float turn = rng.R(0.f, 360.f), r = std::min(boss.radius * 0.45f, 900.f);
		for (int i = 0; i < n; ++i)
		{
			const float a = turn + 360.f * static_cast<float>(i) / static_cast<float>(n);
			const int id = AddProp(PropKind::Basket, boss.centre + YawDir(a) * r, f.radius, f.height, 1.f, 1e9f, i);
			props.back().open = i == real; props.back().t = a;
			if (i == real) { d.truth = id; f.pos = props.back().pos; f.warped = true; }
		}
		FoeEnter(f, Act::Free, 0.f);
		f.hidden = true; f.reveal = 0.f; f.aware = false;
		boss.line = "Only one leaves a wake"; boss.lineT = 2.6f;
		Emit(Ev::Reveal, boss.centre, {}, -1, n, 0.f, "Only one leaves a wake");
		d.stage = 2; d.t = 0.f; d.span = boss.phase > 0 ? 9.f : 10.f; stepT = 0.f;
		return;
	}
	if (d.wrong) { ReedOmen(d.spot, 240.f, 0.85f, 15.f, 30.f, SF_Heavy, f.id, "thorns"); }
	if (f.Open() || !f.hidden) { Out(pause); return; }
	// They glide round the middle. In the second half every other one goes against the rest, and all of them stop to listen.
	const bool halt = boss.phase > 0 && std::fmod(d.t, 2.0f) > 1.35f;
	const float base = std::min(boss.radius * 0.45f, 900.f), pace = boss.phase > 0 ? 460.f : 340.f;
	for (Prop& p : props)
	{
		if (p.kind != PropKind::Basket || !p.alive) { continue; }
		const float way = boss.phase > 0 && p.order % 2 ? -1.f : 1.f;
		if (!halt) { p.t += way * pace / base / kDeg * dt; }
		const float r = base * (1.f + 0.30f * std::sin(d.t * 0.9f + 1.7f * static_cast<float>(p.order)));
		const Vec3 was = p.pos;
		p.pos = boss.centre + YawDir(p.t) * (halt ? Dist2D(was, boss.centre) : Damp(Dist2D(was, boss.centre), r, 3.f, dt));
		const float g = probe ? probe->Ground(p.pos + Vec3(0.f, 0.f, 150.f), 500.f) : boss.centre.z;
		p.pos.z = g > -1e8f ? g : boss.centre.z;
		if (Dist2D(was, p.pos) > 0.1f) { p.yaw = DirYaw(p.pos - was); }
		if (p.id == d.truth) { f.pos = p.pos; f.yaw = p.yaw; f.warped = true; }
	}
	f.vel = {};
	stepT += dt;
	if (!halt && stepT > 0.13f) { stepT = 0.f; Emit(Ev::Footstep, f.pos, YawDir(f.yaw), f.id, 1, 0.f, "wake"); }
	if (d.t < d.span && !d.wrong) { return; }
	// One guess. After a wrong one, or none, she comes out of the right basket at a leap.
	boss.line = d.wrong ? "Only thorns in that one" : "You looked too long"; boss.lineT = 1.8f;
	Out(pause);
	f.guard = f.maxGuard;
	f.yaw = DirYaw(hero.pos - f.pos);
	ReedBegin(f, "basket_spring");
}

/** Her cuts against the baskets. The true one is the Basket Maker herself, so only the others answer here. */
bool Duel::ReedProp(Prop& p, const Strike& s, const Vec3& from, float yaw, uint32_t serial, float p0, float p1, float reachMul)
{
	if (!p.alive || p.id == reed.truth || reed.stage != 2 || reed.wrong || p.lastHit == serial || !Touch(s, from, yaw, p0, p1, reachMul, p.pos, p.radius, p.height)) { return false; }
	p.lastHit = serial; p.alive = false; p.life = 0.f;
	hitStop = std::max(hitStop, 0.03f);
	const Vec3 at = p.pos;
	Emit(Ev::PropBroken, at, {}, p.id, static_cast<int>(p.kind), 0.f, "basket");
	// Whoever strikes is still going through the list of things here, so the thorns are put into it by ReedBaskets.
	reed.wrong = true; reed.spot = at;
	return true;
}

// ---- The Sand Auditor

/** Low arrows fly along the ground and rain falls where she stood. Everything else is aimed like any other shot. */
bool Duel::ReedShoot(Fighter& f, const Strike& s)
{
	if (f.boss != Boss::SandAuditor || !f.mv) { return false; }
	if (s.flags & SF_Low)
	{
		Strike low = s;
		low.damage *= f.hitScale;
		const Vec3 muzzle = f.pos + Vec3(0.f, 0.f, 38.f) + YawDir(f.yaw) * (f.radius + 20.f);
		// Along the ground under her, never up at her: whoever is in the air when they pass is safe.
		const float under = probe ? probe->Ground(hero.pos + Vec3(0.f, 0.f, 60.f), 900.f) : boss.centre.z;
		const Vec3 aim = Vec3(hero.pos.x, hero.pos.y, (under > -1e8f ? under : boss.centre.z) + 38.f) - muzzle;
		Fire(low, muzzle, DirYaw(aim), std::atan2(aim.z, std::max(Len2D(aim), 1.f)) / kDeg, false, f.id, f.serial);
		return true;
	}
	if (std::strcmp(f.mv->id, "audit_rain") != 0) { return false; }
	Emit(Ev::Volley, hero.pos, {}, f.id);
	ReedOmen(hero.pos, 150.f, 0.95f, s.damage * f.hitScale, s.guard, s.flags, f.id, "arrows");
	return true;
}

/** Counts the volleys she comes through unhurt. He can bear only so many before he has to add it all up again. */
void Duel::ReedVolleys(Fighter& f)
{
	ReedFight& d = reed;
	d.need = boss.phase > 0 ? 4 : 3;
	if (f.Open()) { d.clean = 0; d.entries.clear(); return; }
	if (f.act == Act::Attack && f.mv && f.serial != d.volley && Volley(*f.mv))
	{
		d.volley = f.serial;
		d.entries.push_back({clock, clock + f.mv->LastHit() + 1.15f});
	}
	if (d.entries.empty() || clock < d.entries[0].due) { return; }
	const bool unhurt = brokeT > clock - d.entries[0].began;
	d.entries.erase(d.entries.begin());
	if (!unhurt)
	{
		if (d.clean > 0) { boss.line = "An error, in his favor"; boss.lineT = 1.6f; }
		d.clean = 0;
		f.guard = std::min(f.maxGuard, f.guard + f.maxGuard * 0.25f);
		return;
	}
	++d.clean;
	Emit(Ev::Mark, f.pos + Vec3(0.f, 0.f, f.height), {}, f.id, d.clean, static_cast<float>(d.need), "entry");
	if (d.clean < d.need) { return; }
	d.clean = 0; d.entries.clear();
	ExposeBoss(f, boss.phase > 0 ? 6.0f : 5.4f, "His sum does not close");
}

// ---- The Copper Herdsman

/** 0 the herd stands round him, 1 he calls it, 2 it runs, 3 it comes home. */
void Duel::ReedHerd(Fighter& f, float dt)
{
	ReedFight& d = reed;
	d.trampled -= dt;
	const float pause = boss.phase > 0 ? 5.f : 6.5f;
	int beasts = 0;
	for (const Prop& p : props) { beasts += p.kind == PropKind::Beast ? 1 : 0; }
	if (boss.phase > 0 && beasts < 10) { AddProp(PropKind::Beast, f.pos - YawDir(f.yaw) * (260.f + 40.f * static_cast<float>(beasts)), 85.f, 150.f, 1.f, 1e9f, beasts); ++beasts; }

	const auto Trot = [&](Prop& p, const Vec3& to, float most)
	{
		const Vec3 go = Flat(to - p.pos);
		const float far_ = Len2D(go), v = std::min(most, far_ * 4.f);
		p.hp = Damp(p.hp, v, 8.f, dt);                    // how fast it runs, for the legs
		if (far_ < 4.f) { p.hp = 0.f; return; }
		p.pos += Norm(go) * (v * dt);
		p.yaw += Clamp(Wrap180(DirYaw(go) - p.yaw), -420.f * dt, 420.f * dt);
		const float g = probe ? probe->Ground(p.pos + Vec3(0.f, 0.f, 150.f), 500.f) : boss.centre.z;
		p.pos.z = g > -1e8f ? g : boss.centre.z;
	};
	const auto Home = [&]
	{
		// On his flanks and behind him, so that his own reach stays clear.
		float most = 0.f;
		for (Prop& p : props)
		{
			if (p.kind != PropKind::Beast) { continue; }
			const float a = f.yaw + 75.f + 210.f * static_cast<float>(p.order) / static_cast<float>(std::max(beasts - 1, 1));
			const Vec3 slot = f.pos + YawDir(a) * (265.f + 45.f * static_cast<float>(p.order % 2));
			most = std::max(most, Dist2D(slot, p.pos));
			Trot(p, slot, d.stage == 3 ? 1250.f : 620.f);
		}
		return most;
	};

	if (d.stage == 0)
	{
		Home();
		if (!f.Open()) { d.wait -= dt; }
		if (d.wait > 0.f || f.act != Act::Free || !ReedBegin(f, "herd_call")) { return; }
		const Vec3 off = Flat(hero.pos - boss.centre);
		d.spot = boss.centre - Norm(off, YawDir(f.yaw)) * (boss.radius * 0.62f);
		d.stage = 1; d.t = 0.f;
		return;
	}
	if (d.stage == 1)
	{
		if (!Doing(f, "herd_call")) { d.stage = 0; d.wait = 3.f; Home(); return; }
		if (Dist2D(d.spot, f.pos) > 40.f) { f.vel = Norm(Flat(d.spot - f.pos)) * 760.f; }
		Home();
		if (f.t < 1.32f) { return; }
		d.columns.clear();
		const float to = DirYaw(hero.pos - f.pos);
		for (int i = 0; i < (boss.phase > 0 ? 2 : 1); ++i)
		{
			ReedFight::Column c;
			c.yaw = to + (boss.phase > 0 ? (i ? 52.f : -52.f) : 0.f);
			c.pos = f.pos + YawDir(c.yaw) * 220.f;
			c.pace = 420.f;
			d.columns.push_back(c);
		}
		ReedBegin(f, "herd_lean");
		boss.line = "The herd is out"; boss.lineT = 1.8f;
		Emit(Ev::Floor, f.pos, YawDir(to), f.id, 2, 0.f, "The herd is out");
		// Long enough to go round it at a gallop on any ground, and only just on foot.
		d.span = Clamp(3.6f + boss.radius * 2.f / 1100.f, 6.2f, 9.f);
		d.stage = 2; d.t = 0.f; d.trampled = 0.45f;
		return;
	}
	if (d.stage == 3)
	{
		if (Home() < 160.f || d.t > 3.2f) { d.stage = 0; d.t = 0.f; d.wait = pause; }
		return;
	}
	if (f.act == Act::Attack) { f.vel = {}; }
	// The leaders turn after her, but a herd at a run needs room for it.
	for (size_t i = 0; i < d.columns.size(); ++i)
	{
		ReedFight::Column& c = d.columns[i];
		c.pace = std::min(c.pace + 700.f * dt, 1050.f);
		const Vec3 off = Flat(c.pos - boss.centre);
		const bool edge = Len2D(off) > boss.radius * 0.88f && Dot(off, YawDir(c.yaw)) > 0.f;
		const Vec3 aim = edge ? boss.centre : hero.pos;
		const float rate = edge ? 190.f : (d.t < 1.5f ? 68.f : 42.f);    // called out tight, so that whoever stands still has them on her
		if (edge) { c.pace = std::max(c.pace - 2200.f * dt, 520.f); }
		c.yaw += Clamp(Wrap180(DirYaw(aim - c.pos) - c.yaw), -rate * dt, rate * dt);
		c.pos += YawDir(c.yaw) * (c.pace * dt);
		if (c.trail.empty() || Dist2D(c.trail.back(), c.pos) > 25.f) { c.trail.push_back(c.pos); if (c.trail.size() > 60) { c.trail.erase(c.trail.begin()); } }
	}
	const int n = static_cast<int>(d.columns.size());
	for (Prop& p : props)
	{
		if (p.kind != PropKind::Beast || n < 1) { continue; }
		const ReedFight::Column& c = d.columns[static_cast<size_t>(p.order % n)];
		// Two abreast, each pair where the pair in front has just been.
		const int place = p.order / n, row = place / 2;
		const size_t back = static_cast<size_t>(row * 7);
		const Vec3 at = c.trail.size() > back ? c.trail[c.trail.size() - 1 - back] : (c.trail.empty() ? c.pos : c.trail.front());
		const Vec3 ahead = c.trail.size() > back + 1 ? Norm(Flat(at - c.trail[c.trail.size() - 2 - back]), YawDir(c.yaw)) : YawDir(c.yaw);
		Trot(p, at + YawRight(DirYaw(ahead)) * (place % 2 ? 78.f : -78.f), 1500.f);
		if (d.trampled > 0.f || Dist2D(p.pos, hero.pos) > p.radius + hero.radius || hero.pos.z > p.pos.z + p.height * 0.75f) { continue; }
		d.trampled = 0.95f;
		HurtHero(Blow(100.f, 18.f * f.hitScale, 40.f, SF_Unblockable | SF_Heavy, 620.f), p.pos, nullptr, nullptr);
	}
	if (d.t < d.span) { return; }
	d.stage = 3; d.t = 0.f; d.columns.clear();
	if (Doing(f, "herd_lean")) { FoeEnter(f, Act::Free, 0.f); f.cool = 0.9f; }
}

// ---- The Pillar Bearer

/** 0 fight, 1 he drags the pillar, 2 the first cracks widen, 3 a second set opens where the first gaps were. */
void Duel::ReedCracks(Fighter& f, float dt)
{
	ReedFight& d = reed;
	const float pause = boss.phase > 0 ? 6.5f : 8.f;
	const auto Open = [&](float turn, float span)
	{
		for (int i = 0; i < 6; ++i)
		{
			AddProp(PropKind::Crack, d.spot, kCrackReach, 1.5f, 1.f, span + 0.5f, i);
			props.back().yaw = turn + 60.f * static_cast<float>(i); props.back().t = span;
		}
		d.t = 0.f; d.span = span;
		Emit(Ev::Telegraph, d.spot, {}, f.id, static_cast<int>(Cue::Scrape), span, "cracks");
	};
	if (d.stage > 0 && !Doing(f, "bearer_crack"))
	{
		for (Prop& p : props) { if (p.kind == PropKind::Crack && p.open) { p.life = 0.f; } }
		d.stage = 0; d.wait = pause;
	}
	if (d.stage == 0)
	{
		if (!f.Open()) { d.wait -= dt; }
		if (d.wait > 0.f || f.act != Act::Free || (Dist2D(hero.pos, f.pos) > 1000.f && d.wait > -5.f)) { return; }
		if (ReedBegin(f, "bearer_crack")) { d.stage = 1; d.t = 0.f; d.stood = 0.f; }
		return;
	}
	if (d.stage == 1)
	{
		if (f.t < 1.22f) { return; }
		d.spot = f.pos + YawDir(f.yaw) * 190.f;
		d.stage = 2;
		boss.line = "Step between the cracks"; boss.lineT = 1.6f;
		Open(rng.R(0.f, 60.f), 1.55f);
		return;
	}
	float turn = 0.f;
	for (Prop& p : props) { if (p.kind == PropKind::Crack && p.open) { p.height = Lerp(1.5f, kCrackHalf, Clamp01(d.t / (d.span * 0.85f))); if (p.order == 0) { turn = p.yaw; } } }
	if (d.t < d.span) { return; }
	// They burst. Only the ground between two of them holds.
	const Vec3 to = Flat(hero.pos - d.spot);
	const float dist = Len2D(to), wide = kCrackHalf + (dist > hero.radius ? std::asin(Clamp01(hero.radius / dist)) / kDeg * 0.5f : 90.f);
	bool caught = false;
	for (Prop& p : props)
	{
		if (p.kind != PropKind::Crack || !p.open) { continue; }
		p.open = false; p.life = 0.45f;
		caught = caught || (dist < kCrackReach && std::fabs(Wrap180(DirYaw(to) - p.yaw)) < wide);
	}
	Emit(Ev::Eruption, d.spot, {}, 0, 2, kCrackReach, "cracks");
	if (caught && hero.pos.z < d.spot.z + 260.f) { HurtHero(Blow(100.f, 23.f * f.hitScale, 46.f, SF_Unblockable | SF_Heavy, 420.f), d.spot, nullptr, nullptr); }
	else if (dist < kCrackReach * 0.80f) { d.stood += 1.f; }
	if (d.stage == 2 && boss.phase > 0) { d.stage = 3; boss.line = "And again"; boss.lineT = 0.9f; Open(turn + 30.f, 1.30f); return; }
	const bool all = d.stood > (d.stage == 3 ? 1.5f : 0.5f);
	d.stage = 0; d.t = 0.f; d.wait = pause;
	if (all) { ExposeBoss(f, boss.phase > 0 ? 5.6f : 4.8f, "The pillar sinks and he will not let go"); return; }
	FoeEnter(f, Act::Free, 0.f);
	f.cool = 0.9f;
}

// ---- The Cave Listener

/** 0 it hunts, 1 it roars, 2 the roof is coming down and the stones are still loud. */
void Duel::ReedStones(Fighter& f, float dt)
{
	ReedFight& d = reed;
	const float dist = Dist2D(hero.pos, f.pos);
	const Prop* near_ = nullptr;
	for (const Prop& p : props) { if (p.kind == PropKind::Rubble && p.life > 0.3f && (!near_ || Dist2D(p.pos, f.pos) < Dist2D(near_->pos, f.pos))) { near_ = &p; } }
	d.silent += dt;
	if (d.loud * 2.2f > dist && hero.act != Act::Dead) { d.ear = hero.pos; d.silent = 0.f; }
	else if (near_ && d.silent > 0.25f) { d.ear = near_->pos; }
	FarShot::Hear(*this, f);
	// The click comes back from whatever stands in its way.
	if (Doing(f, "listener_click") && f.t > 1.40f && f.t - dt <= 1.40f && !d.masked) { d.ear = hero.pos; d.silent = 0.f; Emit(Ev::Reveal, hero.pos, {}, f.id, 0, 0.f, "It has your shape"); boss.line = "It has your shape"; boss.lineT = 1.2f; }

	const float pause = boss.phase > 0 ? 5.5f : 7.f;
	const auto Fall = [&](int n, const Vec3& round, bool on)
	{
		for (int i = 0; i < n; ++i)
		{
			Vec3 at = round;
			if (!on || i > 0) { at += YawDir(rng.R(0.f, 360.f)) * rng.R(260.f, 480.f); }
			const Vec3 off = Flat(at - boss.centre);
			if (Len2D(off) > boss.radius * 0.84f) { at = boss.centre + Norm(off) * (boss.radius * 0.84f); }
			const float g = probe ? probe->Ground(at + Vec3(0.f, 0.f, 150.f), 500.f) : boss.centre.z;
			at.z = g > -1e8f ? g : boss.centre.z;
			const float delay = 1.30f + 0.22f * static_cast<float>(i);
			ReedOmen(at, 165.f, delay, 17.f * f.hitScale, 34.f, SF_Unblockable | SF_Heavy, f.id, "stones");
			// It lies there grinding and settling after it has landed.
			AddProp(PropKind::Rubble, at, 78.f, 110.f, 1.f, delay + (boss.phase > 0 ? 3.4f : 4.8f), i);
			props.back().open = false; props.back().t = delay;
		}
	};
	for (Prop& p : props) { if (p.kind == PropKind::Rubble && !p.open && (p.t -= dt) <= 0.f) { p.open = true; Emit(Ev::Eruption, p.pos, {}, 0, 3, 165.f, "stones"); } }
	if (d.stage == 0)
	{
		if (!f.Open()) { d.wait -= dt; }
		if (d.wait <= 0.f && f.act == Act::Free && ReedBegin(f, "listener_roar")) { d.stage = 1; d.t = 0.f; }
		return;
	}
	if (d.stage == 1)
	{
		if (!Doing(f, "listener_roar")) { d.stage = 0; d.wait = 3.f; return; }
		if (f.t < 1.14f) { return; }
		Fall(3, hero.pos, true);
		boss.line = "The falling stone is louder than you"; boss.lineT = 2.2f;
		d.stage = 2; d.t = 0.f; d.rounds = 0;
		return;
	}
	// In the second half the roof comes down twice, and the second time somewhere else.
	if (boss.phase > 0 && d.rounds == 0 && d.t > 2.6f && !f.Open())
	{
		d.rounds = 1;
		const Vec3 off = Flat(boss.centre - hero.pos);
		Fall(2, hero.pos + Norm(off, YawDir(f.yaw)) * 760.f, true);
	}
	if (!near_ && d.t > 2.f) { d.stage = 0; d.wait = pause; }
}

// ---- Shared by all six

/** Where a guardian walks when it is not where she is. True when nothing else may move him. */
bool Duel::ReedWalk(Fighter& f, float dt)
{
	ReedFight& d = reed;
	if (f.boss == Boss::BasketMaker && d.stage == 2) { return true; }
	if (f.boss == Boss::SandAuditor && f.cool <= 0.f && Dist2D(hero.pos, f.pos) - f.radius > 420.f)
	{
		// He never signs the same way twice in three entries, so no single answer carries her through a sum.
		int pick = -1;
		float most = 0.f;
		const std::vector<BossMove>& all = GetBoss(f.boss).moves;
		for (size_t i = 0; i < all.size(); ++i)
		{
			if (!Volley(all[i].move) || static_cast<int>(i) == d.last[0] || static_cast<int>(i) == d.last[1]) { continue; }
			const float w = all[i].weight * rng.R(0.2f, 1.f);
			if (w > most) { most = w; pick = static_cast<int>(i); }
		}
		if (pick >= 0) { d.last[1] = d.last[0]; d.last[0] = pick; FoeBegin(f, all[static_cast<size_t>(pick)].move, pick); return true; }
	}
	if (f.boss != Boss::CaveListener) { return false; }
	const BossDef& def = GetBoss(f.boss);
	const Vec3 to = Flat(d.ear - f.pos);
	const float dist = Len2D(to);
	if (dist > 40.f) { f.yaw += Clamp(Wrap180(DirYaw(to) - f.yaw), -150.f * dt, 150.f * dt); }
	if (dist - f.radius > def.preferred * 0.5f) { f.vel = Norm(to) * def.speed; }
	else if (d.silent > 1.5f) { f.yaw += std::sin(clock * 1.9f) * 80.f * dt; }
	if (f.cool > 0.f) { return true; }
	bool noisy = false;
	for (const Prop& p : props) { noisy = noisy || (p.kind == PropKind::Rubble && p.life > 0.3f); }
	if (d.silent > 2.6f && !noisy) { ReedBegin(f, "listener_click"); }
	else { BossChoose(f, dist); }
	return true;
}

/** The Listener turns its cuts to the last sound, not to her. */
void Duel::ReedAim(const Fighter& f, Vec3& to, float& dist) const
{
	if (f.boss != Boss::CaveListener) { return; }
	to = Flat(reed.ear - f.pos);
	if (Len2D(to) < 30.f) { to = YawDir(f.yaw) * 30.f; }
	dist = Len2D(to);
}

void Duel::ReedAfter(Fighter& f, const Move& m)
{
	if (f.boss == Boss::SandAuditor && Volley(m) && boss.phase > 0 && ++reed.rounds % 2 == 1) { f.cool = 0.03f; } // two entries on one line
	if (f.boss != Boss::CaveListener || reed.silent < 0.6f || std::strcmp(m.id, "listener_roar") == 0) { return; }
	for (const Prop& p : props)
	{
		if (p.kind != PropKind::Rubble || !p.open || Dist2D(p.pos, f.pos) > 520.f) { continue; }
		FoeEnter(f, Act::Reel, 1.3f);
		boss.line = "Its picks are in the rock"; boss.lineT = 1.3f;
		return;
	}
}

/** Stone from below throws a shield up, and then its front is as good as its back. */
bool Duel::ReedBare(Fighter& f, const Strike& s)
{
	if ((s.flags & SF_Wave) && f.bare <= 0.f && (f.kind == Foe::Bulwark || f.role == Role::Shield || (f.boss == Boss::SnowMarshal && !f.Open())))
	{
		f.bare = 4.f;
		f.guard -= 40.f;
		TrialMark(Weapon::BasaltRam, ++trialCount);
	}
	return f.bare > 0.f;
}

/** What a guardian does to a blow while he is not open, and what a cage adds to it. */
void Duel::ReedBite(Fighter& f, const Strike& s, bool echo, float& dmg, float& g, bool& deflect, const char*& why)
{
	if (f.caged > 0.f && !(s.flags & SF_Chain)) { dmg *= 1.3f; }
	if (!f.IsBoss() || !ReedBoss(f.boss) || f.Open()) { return; }
	const bool hand = !echo && !(s.flags & SF_Chain);
	switch (f.boss)
	{
	case Boss::LockWarden: dmg *= 0.42f; g *= 0.8f; why = "The water in front of him takes it"; break;
	case Boss::BasketMaker:
		if (reed.stage == 2)
		{
			dmg *= 1.5f;
			f.hidden = false; f.aware = true;
			ExposeBoss(f, boss.phase > 0 ? 5.4f : 4.8f, "The wake gave her away");
			break;
		}
		dmg *= 0.45f; g *= 0.8f; why = "Most of her is reed";
		break;
	case Boss::SandAuditor: dmg *= 0.45f; g *= 0.6f; why = "He writes the blow off"; break;
	case Boss::CopperHerdsman:
		if (reed.stage < 2) { dmg *= 0.25f; g *= 0.4f; deflect = true; why = "A copper flank takes it"; }
		else if (reed.riding) { dmg *= 0.35f; g *= 0.4f; deflect = true; why = striking == Weapon::Count ? "He turns the saddle cut aside. Get down" : "He sees a rider's shot coming. Get down"; }
		else if (!FarShot::Near(*this, f)) { dmg *= 0.35f; g *= 0.4f; why = "Lost in the dust. Come closer"; }
		else if (hand) { ExposeBoss(f, Clamp(reed.span - reed.t + 1.6f, 3.4f, 5.6f), "The herd has left him"); }
		break;
	case Boss::PillarBearer: dmg *= 0.29f; g *= 0.55f; deflect = true; why = "The pillar takes it"; break;
	case Boss::CaveListener:
		if (reed.masked && hand && FarShot::Near(*this, f) && !FarShot::Powder(*this)) { ExposeBoss(f, boss.phase > 0 ? 5.2f : 4.6f, "It never heard you"); }
		else { dmg *= 0.42f; g *= 0.7f; why = "It heard that coming"; }
		break;
	default: break;
	}
}

// ---- The six weapons

/** Cuts that are drawn differently while the weapon is awake. */
void Duel::ReedMove(Move& m, bool heavy) const
{
	if (!hero.Awake(Weapon::LedgerBow) || heavy) { return; }
	// More arrows than can hit. The rest are owed.
	for (Strike& s : m.strikes) { if (s.shape == Shape::Shot) { s.damage *= 0.85f; s.shots = 3; s.spread = 10.f; } }
}

/** The cut is complete: what each awakening adds to it. */
void Duel::ReedCut(const Vec3& fwd)
{
	const bool big = hero.heavyMove || hero.finisherMove;
	const float more = ModValue(ModEffect::AwakenDamage, 1.f);
	if (hero.Awake(Weapon::SluiceFork) && big)
	{
		Shot s;
		s.id = nextId++; s.hero = true; s.wave = true; s.pos = hero.pos + fwd * 130.f; s.vel = fwd * 980.f; s.life = 1.55f; s.pierce = 99;
		s.radius = 135.f * ModValue(ModEffect::WideWave, 1.f); s.damage = hero.heavyMove ? 32.f : 20.f; s.guard = 24.f; s.serial = nextSerial++; s.push = 420.f; s.flags = SF_Wake;
		shots.push_back(s);
		Emit(Ev::Wave, s.pos, fwd, 3);
	}
	if (hero.Awake(Weapon::ReedWhip) && big)
	{
		Fighter* f = Find(lastHitFoe);
		// A trap that is still shut is not woven twice.
		if (f && f->Alive() && Dist2D(f->pos, hero.pos) < 720.f && (f->caged <= 0.f || f->id != reedArms.cageFoe))
		{
			for (Prop& p : props) { if (p.id == reedArms.cage) { p.life = 0.f; } }
			if (Fighter* old = Find(reedArms.cageFoe)) { old->caged = 0.f; }
			f->caged = f->IsBoss() ? 2.2f : 3.4f;
			reedArms.cageFoe = f->id; reedArms.cageHits = 0; reedArms.cageT = 0.4f;
			reedArms.cage = AddProp(PropKind::Cage, f->pos, f->radius + 62.f, std::min(f->height + 30.f, 330.f), 1.f, f->caged, f->id);
			if (!f->IsBoss()) { FoeEnter(*f, Act::Reel, f->elite ? 1.9f : f->caged); }
			Emit(Ev::Chain, hero.pos, f->pos, f->id, 2, 0.f, "cage");
		}
	}
	if (hero.Awake(Weapon::LedgerBow) && hero.heavyMove) { ReedCall(); }
	if (hero.Awake(Weapon::HerdCrook) && hero.heavyMove)
	{
		Fighter* f = Find(lockId);
		if (!f || !f->Alive() || Dist2D(f->pos, hero.pos) - f->radius > 720.f) { f = Find(PickTarget(hero.pos, hero.yaw, 720.f)); }
		if (f)
		{
			Emit(Ev::Chain, hero.pos, f->pos, f->id, 1, 0.f, "crook");
			// The harder it was coming, the harder it goes.
			const bool swinging = f->act == Act::Attack && f->mv, charging = reedArms.rush == f->id || (swinging && f->t < f->mv->LastHit());
			if (f->IsBoss() || f->giant)
			{
				HurtFoe(*f, Blow(100.f, (charging ? 40.f : 24.f) * more, 36.f, SF_Heavy | SF_Chain, 0.f), hero.pos, nextSerial++, 0, false, 1.f, 1.f);
				if (f->Alive() && !f->Open()) { f->yaw = Wrap180(f->yaw + 140.f); f->chargeYaw = f->yaw; if (swinging && f->t < f->mv->FirstHit()) { FoeEnter(*f, Act::Reel, 0.7f); } }
			}
			else
			{
				ReedArms::Driven& r = reedArms.driven;
				r.id = f->id; r.t = 1.1f; r.met.clear(); r.dir = fwd;
				r.force = (charging ? 48.f : 32.f) * more;
				FoeEnter(*f, Act::Reel, 1.3f);
			}
		}
	}
	if (hero.Awake(Weapon::BasaltRam) && hero.heavyMove)
	{
		// One serial for the whole ridge: it throws each foe up once, wherever it meets it.
		const uint32_t serial = nextSerial++;
		for (int i = 0; i < 7; ++i)
		{
			const float at = 0.05f + 0.065f * static_cast<float>(i);
			Later l;
			l.t = at; l.hero = true; l.pos = hero.pos + fwd * (190.f + 150.f * static_cast<float>(i)); l.yaw = hero.yaw; l.serial = serial; l.tag = "earthline";
			l.strike = Blow(130.f, 42.f * more, 34.f, SF_Heavy | SF_Wave | SF_Launch, 160.f);
			later.push_back(l);
			AddProp(PropKind::Ridge, l.pos, 80.f, 90.f + 14.f * static_cast<float>(i), 1.f, at + 1.5f, i);
			props.back().yaw = hero.yaw; props.back().t = at;
		}
	}
}

/** One of her hits has landed, by whatever way. */
void Duel::ReedLanded(Fighter& f, const Strike& s, const Vec3& dir, uint32_t serial, bool echo)
{
	if (s.flags & SF_Chain) { return; }
	if ((s.flags & SF_Wake) && !(s.flags & SF_Low))
	{
		f.wet = std::max(f.wet, 6.f);
		if (f.light && !f.IsBoss() && f.hp > 0.f)
		{
			if (reedArms.wave != serial) { reedArms.wave = serial; reedArms.floated = 0; }
			FoeEnter(f, Act::Lifted, 2.1f);
			if (f.afloat <= 0.f) { f.keel = f.pos.z; }
			f.afloat = 2.1f; f.drift = dir * 330.f;
			TrialMark(Weapon::SluiceFork, ++reedArms.floated);
		}
		return;
	}
	if (echo || (s.flags & SF_Spirit)) { return; }
	if (f.caged > 0.f && f.id == reedArms.cageFoe) { TrialMark(Weapon::ReedWhip, ++reedArms.cageHits); }
	if (hero.Awake(Weapon::HollowPicks) && hero.act == Act::Attack)
	{
		if (reedArms.knockFoe != f.id && reedArms.knocks > 0) { ReedKnock(); }
		reedArms.knockFoe = f.id;
		reedArms.knocks = std::min(reedArms.knocks + 1, kMostKnocks);
		// A full count answers at once. Short of that it waits for the next blow.
		reedArms.knockT = reedArms.knocks >= kMostKnocks ? 0.28f : 1.05f;
		Emit(Ev::Mark, f.pos + Vec3(0.f, 0.f, 20.f), {}, f.id, reedArms.knocks, static_cast<float>(kMostKnocks), "knock");
	}
}

/** Every knock that is still in the rock comes out. */
void Duel::ReedKnock()
{
	const Fighter* f = Find(reedArms.knockFoe);
	const int n = reedArms.knocks;
	reedArms.knocks = 0; reedArms.knockFoe = -1; reedArms.knockT = 0.f;
	if (n < 2 || !f) { return; }
	Later l;
	l.t = 0.01f; l.hero = true; l.pos = f->pos; l.yaw = hero.yaw; l.serial = nextSerial++; l.tag = "eknock";
	const float k = static_cast<float>(n);
	l.strike = Blow(140.f + 18.f * k, (6.f + 11.f * k) * ModValue(ModEffect::AwakenDamage, 1.f), 6.f * k, SF_Heavy | SF_Chain | (n >= 6 ? SF_Launch : 0), 380.f);
	later.push_back(l);
	TrialMark(Weapon::HollowPicks, n);
}

void Duel::ReedMiss(const Shot& s)
{
	if (!hero.Awake(Weapon::LedgerBow) || s.wave || s.spirit || s.echo) { return; }
	ReedArms::Debt b;
	b.pos = s.pos; b.ammo = s.infused ? Ammo::None : s.ammo;
	if (reedArms.debts.size() >= 12) { ReedDrop(b); return; }      // the page is full
	// It hangs where it stopped, but never so far off that nobody could see it come back.
	const Vec3 off = Flat(s.pos - hero.pos);
	b.from = hero.pos + Norm(off, YawDir(hero.yaw)) * std::min(Len2D(off), 1500.f);
	b.from.z = hero.pos.z + 150.f + 26.f * static_cast<float>(reedArms.debts.size() % 4);
	b.pos = b.was = b.from;
	reedArms.debts.push_back(b);
	Emit(Ev::Mark, b.from, {}, -1, static_cast<int>(reedArms.debts.size()), 12.f, "debt");
}

/** All that is owed, at once, on whoever is in front of her. */
void Duel::ReedCall()
{
	const Fighter* f = Find(foresight.foe >= 0 ? foresight.foe : lockId);
	if (!f || !f->Alive()) { f = Find(PickTarget(hero.pos, hero.yaw, 2600.f)); }
	if (!f) { return; }
	int n = 0;
	reedArms.settled = 0;
	for (ReedArms::Debt& b : reedArms.debts)
	{
		if (b.loose) { continue; }
		b.loose = true; b.target = f->id; b.t = -0.06f * static_cast<float>(n++);
		b.span = 0.42f + Dist(b.from, f->pos) / 3600.f;
	}
	if (n > 0) { Emit(Ev::Volley, f->pos, {}, -1, n, 0.f, "debt"); }
}

/** An arrow out of the book that nobody is left to pay for. */
void Duel::ReedDrop(const ReedArms::Debt& b)
{
	if (!GetAmmo(b.ammo).recover) { return; }
	Shot s;
	s.arm = Weapon::LedgerBow; s.ammo = b.ammo; s.vel = b.pos - b.from;
	FarShot::Down(*this, s, b.pos);
}

/** The awakening is over. `call` sends home what is still owed. */
void Duel::ReedRest(bool call)
{
	if (call && hero.act != Act::Dead) { ReedCall(); }
	ReedKnock();
	for (Prop& p : props) { if (p.kind == PropKind::Cage) { p.life = std::min(p.life, 0.05f); } }
	if (Fighter* f = Find(reedArms.cageFoe)) { f->caged = 0.f; }
	reedArms.cage = reedArms.cageFoe = -1;
	for (size_t i = reedArms.debts.size(); i-- > 0;) { if (!reedArms.debts[i].loose) { ReedDrop(reedArms.debts[i]); reedArms.debts.erase(reedArms.debts.begin() + static_cast<std::ptrdiff_t>(i)); } }
}

/** Whatever the weapons have set going, awake or not. */
void Duel::ReedTick(float dt)
{
	for (Prop& p : props)
	{
		if (p.kind == PropKind::Ridge) { p.t -= dt; }
		if (p.kind != PropKind::Omen || p.t <= 0.f || (p.t -= dt * LagOf(true)) > 0.f) { continue; }
		p.life = 0.f;
		if (p.order != 2) { Emit(Ev::Eruption, p.pos, {}, 0, 0, p.radius, p.order ? "arrows" : "thorns"); }
	}
	for (Fighter& f : foes)
	{
		f.bare = std::max(0.f, f.bare - dt); f.strap = std::max(0.f, f.strap - dt); f.caged = std::max(0.f, f.caged - dt);
		if (f.caged > 0.f) { f.vel = {}; f.push.x = f.push.y = 0.f; }
		if (f.afloat <= 0.f) { continue; }
		f.afloat -= dt;
		if (f.act != Act::Lifted) { f.afloat = 0.f; continue; }
		// It rides at the height of a door and bobs, instead of falling.
		const float ride = f.keel + 165.f + 22.f * std::sin(f.afloat * 5.f);
		f.push = f.drift + Vec3(0.f, 0.f, Clamp((ride - f.pos.z) * 6.f, -260.f, 620.f));
		f.drift = f.drift * std::exp(-0.9f * dt);
	}
	ReedArms& a = reedArms;
	if (a.knocks > 0 && (a.knockT -= dt) <= 0.f) { ReedKnock(); }
	// Whoever was coming at her when the crook went out. Its own cut may have stopped them by the time it closes.
	if (!hero.Awake(Weapon::HerdCrook) || hero.act != Act::Attack || !hero.heavyMove || !hero.mv) { a.rush = -1; }
	else if (hero.t < hero.mv->FirstHit())
	{
		const Fighter* f = Find(lockId);
		if (!f) { f = Find(PickTarget(hero.pos, hero.yaw, 720.f)); }
		if (f && f->act == Act::Attack && f->mv && f->t < f->mv->LastHit()) { a.rush = f->id; }
	}
	if (a.cageFoe >= 0)
	{
		Fighter* f = Find(a.cageFoe);
		if (!f || !f->Alive() || f->caged <= 0.f) { a.cageFoe = -1; for (Prop& p : props) { if (p.id == a.cage) { p.life = std::min(p.life, 0.1f); } } }
		else
		{
			for (Prop& p : props) { if (p.id == a.cage) { p.pos = f->pos; } }
			if ((a.cageT -= dt) <= 0.f) { a.cageT = 0.4f; HurtFoe(*f, Blow(100.f, 6.f * ModValue(ModEffect::AwakenDamage, 1.f), 7.f, SF_Chain, 0.f), f->pos + YawRight(f->yaw) * 40.f, nextSerial++, 0, false, 1.f, 1.f); }    // from all round, so no shield is in its way
		}
	}
	if (a.driven.id >= 0)
	{
		Fighter* f = Find(a.driven.id);
		a.driven.t -= dt;
		if (!f || !f->Alive() || a.driven.t <= 0.f) { a.driven.id = -1; }
		else
		{
			Fighter* mate = nullptr;
			for (Fighter& g : foes)
			{
				if (g.id == f->id || !g.Alive() || g.act == Act::Dormant || (g.hidden && g.reveal <= 0.f) || Dist(g.pos, f->pos) > 1400.f || std::find(a.driven.met.begin(), a.driven.met.end(), g.id) != a.driven.met.end()) { continue; }
				if (!mate || Dist2D(g.pos, f->pos) < Dist2D(mate->pos, f->pos)) { mate = &g; }
			}
			if (mate) { a.driven.dir = Norm(Flat(mate->pos - f->pos), a.driven.dir); }
			f->push = a.driven.dir * (f->light ? 1250.f : 820.f);
			f->yaw = DirYaw(a.driven.dir);
			if (mate && Dist2D(mate->pos, f->pos) < mate->radius + f->radius + 30.f)
			{
				a.driven.met.push_back(mate->id);
				a.driven.t = std::max(a.driven.t, 0.55f);
				const float force = a.driven.force;
				const int other = mate->id, self = f->id;
				if (HurtFoe(*mate, Blow(100.f, force, 44.f, SF_Heavy | SF_Chain, 300.f), f->pos, nextSerial++, 0, false, 1.f, 1.f)) { TrialMark(Weapon::HerdCrook, ++trialCount); }
				if (Fighter* g = Find(other)) { if (g->Alive() && !g->IsBoss()) { FoeEnter(*g, Act::Reel, 0.9f); } }
				if (Fighter* g = Find(self)) { HurtFoe(*g, Blow(100.f, force * 0.5f, 20.f, SF_Heavy | SF_Chain, 0.f), g->pos - a.driven.dir * 40.f, nextSerial++, 0, false, 1.f, 1.f); if (g->Alive()) { FoeEnter(*g, Act::Reel, 1.1f); } }
			}
		}
	}
	for (size_t i = 0; i < a.debts.size(); ++i)
	{
		ReedArms::Debt& b = a.debts[i];
		if (!b.loose) { continue; }
		b.t += dt;
		if (b.t < 0.f) { continue; }
		Fighter* f = Find(b.target);
		if (!f || !f->Alive()) { b.t = b.span + 1.f; ReedDrop(b); continue; }
		const Vec3 to = f->pos + Vec3(0.f, 0.f, std::min(f->height * 0.55f, 170.f));
		const float k = Clamp01(b.t / b.span);
		b.was = b.pos;
		b.pos = Mix(b.from, to, k) + Vec3(0.f, 0.f, 4.f * k * (1.f - k) * (180.f + 0.16f * Dist(b.from, to)));
		if (k < 1.f) { continue; }
		b.t = b.span + 1.f;
		const Vec3 from = b.from, at = b.pos;
		const Ammo ammo = b.ammo;
		striking = Weapon::LedgerBow;
		// The last one can end the fight, and that clears the list: nothing below looks at `b` again.
		if (HurtFoe(*f, Blow(100.f, 17.f * ModValue(ModEffect::AwakenDamage, 1.f), 7.f, SF_Chain, 60.f), from, nextSerial++, 0, false, 1.f, 1.f)) { TrialMark(Weapon::LedgerBow, ++a.settled); }
		striking = Weapon::Count;
		// A real arrow stays in him like any other, and can be pulled out again.
		if (GetAmmo(ammo).recover) { Shot s; s.arm = Weapon::LedgerBow; s.ammo = ammo; Leave(s, at, Norm(at - from), f, false, 130.f); }
	}
	a.debts.erase(std::remove_if(a.debts.begin(), a.debts.end(), [](const ReedArms::Debt& b) { return b.loose && b.t > b.span; }), a.debts.end());
}
} // namespace ab
