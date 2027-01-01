#include "SignRun.h"

// Being seen, being heard, and what a careful hand can do before either happens.
namespace ab
{
namespace
{
constexpr float kNotice = 0.40f;   // doubt that makes a guard look twice
constexpr float kCommit = 0.16f;   // a takedown can be called off until here
constexpr float kMercy = 0.30f;    // still holding the button by now means a knockout
bool Takes(const Fighter& f) { return f.Alive() && !f.aware && !f.IsBoss() && f.kind != Foe::Singer && f.kind != Foe::Dummy && f.kind != Foe::Copy && f.act != Act::Dormant && !(f.hidden && f.reveal <= 0.f); }
} // namespace

bool Duel::Unaware(const Fighter& f) const { return Takes(f); }

float Duel::Sees(const Fighter& f) const
{
	if (hidingHero || seen <= 0.f || f.dazed > 0.f) { return 0.f; }
	const Vec3 to = hero.pos - f.pos;
	const float dist = Len2D(to), up = to.z;
	const float sight = f.role == Role::Archer || f.role == Role::Musket || f.kind == Foe::Slinger || f.kind == Foe::Musketeer ? 2300.f : f.role == Role::Captain ? 1900.f : 1500.f, reach = sight * seen * (f.mind == Mind::Calm ? 1.f : 1.25f);
	// People seldom look up.
	if (dist > reach || up < -1200.f || up > dist * 1.1f + 220.f) { return 0.f; }
	const float side = std::fabs(Wrap180(DirYaw(to) - f.yaw));
	float cone = side < 55.f ? 1.f : side < 95.f ? 0.35f : 0.f;
	if (dist < 150.f && seen > 0.7f) { cone = std::max(cone, 0.5f); }
	if (cone <= 0.f) { return 0.f; }
	const Vec3 eye = f.pos + Vec3(0.f, 0.f, f.height * 0.86f);
	if (Fogged(eye, hero.pos + Vec3(0.f, 0.f, 90.f))) { return 0.f; }
	if (!Clear(eye, hero.pos + Vec3(0.f, 0.f, ducked ? 55.f : 120.f)) && (ducked || !Clear(eye, hero.pos + Vec3(0.f, 0.f, 165.f)))) { return 0.f; }
	return cone * Lerp(3.6f, 0.42f, dist / reach) * (f.mind == Mind::Calm ? 1.f : 1.5f) / (1.f + Perk(PerkKind::Overlooked));
}

void Duel::Rouse(Fighter& f)
{
	if (f.aware) { return; }
	const auto Wake = [this](Fighter& g) { g.aware = true; g.doubt = 1.f; g.mind = Mind::Calm; g.mindT = g.lost = 0.f; g.cool = std::max(g.cool, 0.35f); if (g.lead.x == 0.f && g.lead.y == 0.f) { g.lead = hero.pos; } };
	Wake(f);
	f.lead = hero.pos;
	Emit(Ev::Spotted, f.pos + Vec3(0.f, 0.f, f.height), {}, f.id, f.encounter);
	// A shout carries further among people who share one small post than across a guarded yard.
	const float cry = f.role == Role::None ? 1400.f : 950.f;
	for (Fighter& g : foes)
	{
		if (g.id == f.id || g.encounter != f.encounter || !g.Alive() || g.aware || Dist(g.pos, f.pos) > cry) { continue; }
		g.lead = f.lead;
		Wake(g);
	}
}

void Duel::Warn(int encounter, const Vec3& at, float doubt)
{
	for (Fighter& g : foes)
	{
		if (g.encounter != encounter || !g.Alive() || g.aware) { continue; }
		g.lead = at; g.doubt = std::max(g.doubt, doubt); g.mind = Mind::Search; g.mindT = 0.f; g.goal = at;
	}
}

/** Walks towards a point and feels its way round small things. */
void Duel::Stroll(Fighter& f, const Vec3& to, float speed, float dt)
{
	const Vec3 d = Flat(to - f.pos);
	if (Dist2D(f.pos, f.was) > 0.6f) { f.stuck = 0.f; f.was = f.pos; }
	else if ((f.stuck += dt) > 0.35f) { f.stuck = 0.f; if (f.detour > 0.f) { f.strafe = -f.strafe; f.snag = std::min(f.snag + 1.f, 4.f); } f.detour = 0.9f; }
	f.snag = std::max(0.f, f.snag - 0.25f * dt);
	float course = DirYaw(d);
	// Whoever has a message to bring and is still caught turns away further each time, until he is out of the corner.
	if (f.detour > 0.f) { f.detour -= dt; course += (75.f + (f.errand ? 22.f * std::floor(f.snag) : 0.f)) * f.strafe; }
	const float off = Wrap180(course - f.yaw);
	f.yaw += Clamp(off, -260.f * dt, 260.f * dt);
	if (std::fabs(off) < 70.f) { f.vel = YawDir(f.yaw) * speed; }
}

/** One slice of an unaware foe. */
void Duel::Watch(Fighter& f, float dt)
{
	bool stir = false;
	f.mindT += dt;
	f.away = std::max(0.f, f.away - dt);
	const float see = f.away > 0.f ? 0.f : Sees(f);
	if (see > 0.f) { f.doubt += see * dt; f.lead = hero.pos; stir = true; }

	// Hooves, whistles, running feet. Walls swallow almost half of it.
	const auto Muffled = [&](const Vec3& at, float reach) { const float d = Dist2D(at, f.pos); return std::fabs(at.z - f.pos.z) > 800.f || d > reach || (d > reach * 0.55f && !Clear(f.pos + Vec3(0.f, 0.f, 150.f), at + Vec3(0.f, 0.f, 110.f))); };
	if (noise > 0.f && !hidingHero && !Muffled(hero.pos, noise))
	{
		const float d = Dist2D(hero.pos, f.pos), k = 1.f - d / noise;
		const bool loud = noise >= 1400.f || d < 170.f;
		const float cap = loud ? 1.f : 0.72f;
		if (f.doubt < cap) { f.doubt = std::min(cap, f.doubt + (loud ? 5.f : 0.5f + 2.2f * k) * dt); }
		f.lead = hero.pos; stir = true;
	}
	for (const Noise& n : heard)
	{
		if (n.shot)
		{
			// Powder is heard through walls, and nobody mistakes it for a cat. Whoever hears it goes there at once.
			const float d = Dist2D(n.pos, f.pos);
			if (d > n.reach || (d > n.reach * 0.7f && !Clear(f.pos + Vec3(0.f, 0.f, 150.f), n.pos + Vec3(0.f, 0.f, 110.f)))) { continue; }
			if (f.mind == Mind::Calm) { Emit(Ev::Doubt, f.pos + Vec3(0.f, 0.f, f.height), {}, f.id); }
			f.doubt = std::max(f.doubt, 0.8f); f.lead = f.goal = n.pos; f.mind = Mind::Search; f.mindT = f.idle = 0.f; stir = true;
			continue;
		}
		if (Muffled(n.pos, n.reach)) { continue; }
		f.doubt = std::max(f.doubt, 0.45f + 0.25f * (1.f - Dist2D(n.pos, f.pos) / n.reach));
		f.lead = n.pos; stir = true; f.baited = n.lure;
		if (f.mind == Mind::Curious) { f.mindT = std::min(f.mindT, 0.5f); }
	}
	// A friend on the ground.
	for (Fighter& g : foes)
	{
		if (g.Alive() || !g.keep || g.found || g.carried || g.stowed || g.encounter != f.encounter || g.t < 0.8f) { continue; }
		const Vec3 to = g.pos - f.pos;
		if (Len2D(to) > 1100.f || std::fabs(to.z) > 400.f || std::fabs(Wrap180(DirYaw(to) - f.yaw)) > 65.f || !Clear(f.pos + Vec3(0.f, 0.f, 150.f), g.pos + Vec3(0.f, 0.f, 40.f))) { continue; }
		g.found = true;
		f.doubt = std::max(f.doubt, 0.8f); f.lead = g.pos; f.mind = Mind::Curious; f.mindT = 0.4f; stir = true;
		Emit(Ev::Found, g.pos, {}, f.id, g.id);
	}
	if (f.doubt >= 1.f && !f.spared && Can(PerkKind::SecondLook)) { f.spared = true; f.away = 1.6f; f.doubt = 0.5f; f.mind = Mind::Curious; f.mindT = 0.f; f.idle = 0.f; f.lead = f.pos * 2.f - hero.pos; Emit(Ev::Doubt, f.pos + Vec3(0.f, 0.f, f.height), {}, f.id); }
	if (f.doubt >= 1.f && Vanish(f)) { return; }
	if (f.doubt >= 1.f) { Rouse(f); return; }
	if (!stir) { f.doubt = std::max(0.f, f.doubt - dt * (f.mind == Mind::Calm ? 0.30f : 0.08f)); }

	if (f.mind == Mind::Calm && f.doubt >= kNotice)
	{
		f.mind = Mind::Curious; f.mindT = 0.f; f.detour = f.stuck = 0.f;
		Emit(Ev::Doubt, f.pos + Vec3(0.f, 0.f, f.height), {}, f.id);
	}
	if (f.mind == Mind::Curious)
	{
		const Vec3 to = Flat(f.lead - f.pos);
		if (f.mindT < 0.9f) { f.yaw += Clamp(Wrap180(DirYaw(to) - f.yaw), -240.f * dt, 240.f * dt); return; }
		const bool stays = f.role == Role::Archer || f.role == Role::Musket || f.kind == Foe::Slinger;
		if (!stays && Len2D(to) > 120.f && f.mindT < 12.f) { Stroll(f, f.lead, 185.f, dt); f.idle = 0.f; return; }
		// Nobody here. A friend who only sleeps is shaken awake.
		for (Fighter& g : foes)
		{
			if (!g.asleep || g.Alive() || g.carried || Dist(g.pos, f.pos) > 190.f) { continue; }
			g.act = Act::Free; g.t = 0.f; g.hp = g.maxHp * 0.6f; g.asleep = g.found = false; g.doubt = 0.7f; g.mind = Mind::Search; g.mindT = 0.f; g.lead = g.goal = f.pos;
		}
		f.idle += dt;
		f.yaw += std::sin(f.idle * 2.1f) * 85.f * dt;
		if (f.idle > (stays ? 4.5f : 3.4f) * (f.baited ? Mul(Stat::ToolTime) : 1.f)) { f.mind = Mind::Calm; f.idle = 0.f; f.doubt = std::min(f.doubt, 0.22f); f.baited = false; }
		return;
	}
	if (f.march)
	{
		if (Dist2D(f.beat[f.leg], f.pos) > 170.f) { Stroll(f, f.beat[f.leg], 390.f, dt); return; }
		if (++f.leg < f.beat.size()) { return; }
		f.march = false; f.leg = 0; f.mind = Mind::Search; f.mindT = f.idle = 0.f; f.goal = f.lead;
		if (f.beat.size() > 2) { f.beat.erase(f.beat.begin(), f.beat.end() - 2); }
		return;
	}
	if (f.mind == Mind::Search)
	{
		if (f.mindT > f.search) { f.mind = Mind::Calm; f.doubt = std::min(f.doubt, 0.22f); f.idle = 0.f; f.search = 17.f; return; }
		if (f.role == Role::Archer || f.role == Role::Musket) { f.yaw += Clamp(Wrap180(DirYaw(f.lead - f.pos) + 40.f * std::sin(clock * 1.3f) - f.yaw), -200.f * dt, 200.f * dt); return; }
		if (Dist2D(f.goal, f.pos) < 110.f || (f.idle += dt) > 4.f) { f.goal = f.lead + YawDir(rng.R(0.f, 360.f)) * rng.R(180.f, 620.f); f.idle = 0.f; }
		Stroll(f, f.goal, 215.f, dt);
		return;
	}

	// Calm: a journey, a round, a post, or the slow circle of men with nothing to guard.
	if (f.pace > 0.f)
	{
		if (Dist2D(f.goal, f.pos) > 90.f) { Stroll(f, f.goal, f.pace, dt); return; }
		const float look = f.faces + 30.f * std::sin(clock * 0.5f + static_cast<float>(f.id));
		f.yaw += Clamp(Wrap180(look - f.yaw), -90.f * dt, 90.f * dt);
		return;
	}
	if (!f.beat.empty())
	{
		const Vec3& to = f.beat[f.leg % f.beat.size()];
		if (f.beat.size() > 1 && Dist2D(to, f.pos) > 55.f && (f.idle -= dt) < 0.f) { Stroll(f, to, 120.f, dt); if (f.idle < -26.f) { ++f.leg; f.idle = 0.f; } return; }
		if (f.beat.size() > 1 && Dist2D(to, f.pos) <= 55.f) { ++f.leg; f.idle = 2.6f; f.faces = f.yaw; return; }
		if (f.beat.size() == 1 && Dist2D(to, f.pos) > 70.f) { Stroll(f, to, 130.f, dt); return; }
		const float look = f.faces + 38.f * std::sin(clock * 0.55f + static_cast<float>(f.id));
		f.yaw += Clamp(Wrap180(look - f.yaw), -80.f * dt, 80.f * dt);
		return;
	}
	const float a = clock * 14.f + static_cast<float>(f.id * 57);
	const Vec3 post = f.home + YawDir(a) * 150.f - f.pos;
	if (Len2D(post) > 40.f && f.kind != Foe::Slinger) { f.yaw += Clamp(Wrap180(DirYaw(post) - f.yaw), -90.f * dt, 90.f * dt); f.vel = Norm(Flat(post)) * 85.f; }
}

SlayMark Duel::SlayTarget(bool crouched, bool hiding, bool airborne, bool hanging) const
{
	SlayMark best;
	float score = 1e9f;
	if ((hero.Busy() && !Chained()) || hero.warping) { return best; }
	for (const Fighter& f : foes)
	{
		if (!Takes(f)) { continue; }
		const Vec3 to = f.pos - hero.pos;
		const float d = Len2D(to), down = -to.z, gap = d - f.radius - hero.radius;
		Way way = Way::None;
		if (hanging) { if (d < 170.f && to.z > 40.f && to.z < 260.f) { way = Way::Ledge; } }
		else if (down > 150.f && down < 1300.f && d < (airborne ? 420.f : 340.f)) { way = Way::Above; }
		else if (!airborne && std::fabs(to.z) < 90.f && gap < 105.f)
		{
			const float behind = std::fabs(Wrap180(DirYaw(-to) - f.yaw));
			if (behind > 80.f) { way = Way::Behind; }
			else if (crouched && hiding) { way = Way::Hidden; }
		}
		if (way == Way::None) { continue; }
		const Vec3 face = lockId == f.id ? to : YawDir(hero.yaw);
		const float s = d + (way == Way::Above ? 0.f : 120.f * (1.f - Dot(Norm(Flat(to)), Norm(Flat(face)))));
		if (s >= score) { continue; }
		if (!Clear(hero.pos + Vec3(0.f, 0.f, hanging ? 190.f : 90.f), f.pos + Vec3(0.f, 0.f, f.height * 0.8f))) { continue; }
		if (way == Way::Above && probe && !probe->Free(f.pos - Norm(Flat(to), YawDir(f.yaw)) * 60.f + Vec3(0.f, 0.f, 30.f), 26.f, 130.f)) { continue; }
		score = s;
		best = {f.id, way, f.hp <= f.maxHp * (f.elite ? 0.55f : 1.f)};
	}
	return best.id < 0 && knack.twin > 0.f && !airborne && !hanging ? TwinTarget() : best;
}

void Duel::SlayStart(const HeroInput& in)
{
	if (in.mounted || (in.traversing && !in.hanging)) { return; }
	const SlayMark m = SlayTarget(in.crouched, in.covered, in.airborne, in.hanging);
	Fighter* f = Find(m.id);
	if (!f) { return; }
	hero.prey = m.id; hero.way = m.way; hero.gentle = false;
	knack.twinned = m.twin; knack.twin = 0.f;
	const Vec3 dir = m.way == Way::Behind ? YawDir(f->yaw) : Norm(Flat(f->pos - hero.pos), YawDir(hero.yaw));
	float span = m.twin ? 0.26f : 0.18f;
	if (m.way == Way::Ledge) { span = 0.f; }
	else
	{
		Vec3 to = f->pos - dir * (m.way == Way::Above ? 40.f : f->radius + 26.f);
		to.z = f->pos.z;
		if (m.way == Way::Above) { span = Clamp(Dist(to, hero.pos) / 1500.f, 0.24f, 0.62f); }
		if (probe && !probe->Free(to + Vec3(0.f, 0.f, 24.f), 22.f, 120.f)) { to = hero.pos + Vec3(0.f, 0.f, m.way == Way::Above ? f->pos.z - hero.pos.z : 0.f); }
		hero.warping = true; hero.warpFrom = hero.pos; hero.warpTo = to; hero.warpT = 0.f; hero.warpSpan = span; hero.warpArc = m.way == Way::Above ? 45.f : 0.f;
	}
	HeroEnter(Act::Slay, m.way == Way::Above ? span + 0.50f : 0.92f);
	hero.yaw = DirYaw(dir);
	hero.invuln = std::max(hero.invuln, hero.hold - 0.2f);
	FoeEnter(*f, Act::Held, hero.hold + 0.4f);
	want = Want::None;
}

void Duel::SlayTick(float dt, const HeroInput& in)
{
	Fighter* f = Find(hero.prey);
	if (hero.t >= kMercy && hero.t - dt < kMercy && in.knock && f && (hero.way == Way::Behind || hero.way == Way::Hidden) && f->hp <= f->maxHp * (f->elite ? 0.55f : 1.f))
	{
		hero.gentle = true;
		hero.hold += 0.55f; f->hold += 0.55f;
		hero.invuln = std::max(hero.invuln, hero.hold - hero.t - 0.2f);
	}
	const float bite = hero.way == Way::Above ? hero.warpSpan + 0.03f : hero.gentle ? 0.95f : 0.42f;
	hero.control = 0.f;
	if (hero.t < kCommit && hero.way != Way::Above && (in.dodge || in.guard))
	{
		// Second thoughts. He felt something, though.
		if (f && f->act == Act::Held) { FoeEnter(*f, Act::Free, 0.f); f->doubt = 0.85f; f->lead = hero.pos; }
		hero.prey = -1; hero.invuln = 0.f;
		HeroEnter(Act::Free, 0.f);
		return;
	}
	if (f && hero.t >= bite)
	{
		hero.prey = -1;
		const Vec3 dir = YawDir(hero.yaw);
		const bool whole = !f->elite || f->hp <= f->maxHp * 0.55f;
		if (whole)
		{
			f->asleep = hero.gentle; f->keep = true;
			if (Two(ArmorSet::Zakuro)) { knack.twin = 1.5f; }     // and the next, and the next
			else if (Has(Ability::TwinShadow) && !knack.twinned) { knack.twin = 1.f; }
			Kill(*f, false);
			if (hero.way == Way::Ledge) { f->pos = hero.pos + YawDir(hero.yaw) * -70.f; }
			SignRun::Kill(*this, *f, false, hero.way, hero.gentle);
		}
		else
		{
			f->hp -= f->maxHp * 0.55f; f->guard = 0.f;
			FoeEnter(*f, Act::Stagger, 1.5f);
			Rouse(*f);
			fightT = 5.f;
		}
		Emit(Ev::Slay, f->pos + Vec3(0.f, 0.f, 120.f), dir, f->id, static_cast<int>(hero.way), whole ? 1.f : 0.f, hero.gentle ? "knock" : "cut");
	}
	if (hero.t >= hero.hold) { hero.way = Way::None; HeroEnter(Act::Free, 0.f); }
}

void Duel::Toss(const Vec3& from, const Vec3& vel)
{
	Shot s;
	s.id = nextId++; s.hero = true; s.lure = true; s.pos = from; s.vel = vel; s.life = 4.f; s.radius = 6.f; s.serial = nextSerial++;
	shots.push_back(s);
	Emit(Ev::Toss, from, vel);
}
} // namespace ab
