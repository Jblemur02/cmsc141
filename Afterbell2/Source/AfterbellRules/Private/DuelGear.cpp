#include "ab/Duel.h"

// What worn things do in a fight beyond changing a number: named effects of legendary items, and the sets of the far shore.
namespace ab
{
namespace
{
constexpr float kDry = 12.f;       // seconds that armor stays wet after the water
constexpr float kShield = 8.f;     // seconds that a freed spirit's thanks hold
constexpr float kRaise = 3.f;      // seconds by a fallen spirit until it stands again
constexpr float kTread = 1150.f;   // pace at which a horse knocks people down
Strike Round(float reach, float damage, float guard, int flags, float push)
{
	Strike s;
	s.shape = Shape::Disc; s.reach = reach; s.damage = damage; s.guard = guard; s.flags = static_cast<uint16_t>(flags); s.push = push; s.z0 = -120.f; s.z1 = 320.f;
	return s;
}
bool Ordinary(const Fighter& f) { return f.Alive() && !f.IsBoss() && !f.elite && !f.giant && f.act != Act::Dormant && f.kind != Foe::Dummy && f.kind != Foe::Singer && f.kind != Foe::Copy; }
} // namespace

/** Holds an ordinary foe to the spot. Guardians and elites lose posture instead. */
void Duel::Root(Fighter& f, float seconds, float bossGuard)
{
	if (!Ordinary(f)) { Shock(f, 0.f, bossGuard); return; }
	FoeEnter(f, Act::Reel, seconds);
	f.push = {};
}

void Duel::Snare(float seconds) { hero.snare = std::max(hero.snare, seconds * (Two(ArmorSet::Thorncoat) ? 0.5f : 1.f)); }

/** A low wave along the ground from her own hand. `now` when nobody is walking the list of shots. */
void Duel::Wave(const Vec3& at, const Vec3& dir, float damage, float guard, float radius, bool now)
{
	Shot w;
	w.id = nextId++; w.hero = true; w.wave = true; w.pos = at; w.vel = dir * 1150.f; w.life = 0.9f; w.pierce = 99;
	w.radius = radius; w.damage = damage; w.guard = guard; w.serial = nextSerial++; w.push = 300.f;
	(now ? shots : newShots).push_back(w);
	Emit(Ev::Wave, at, w.vel);
}

void Duel::GearTick(float dt, const HeroInput& in)
{
	hero.snare = std::max(0.f, hero.snare - dt); hero.shield = std::max(0.f, hero.shield - dt);
	hero.flow = std::max(0.f, hero.flow - dt); hero.twice = std::max(0.f, hero.twice - dt);
	hero.damp = hero.wading && Four(ArmorSet::Riverglass) ? kDry : std::max(0.f, hero.damp - dt);
	OldTick(dt);

	if (const float far = Perk(PerkKind::Unmask); far > 0.f)
	{
		for (Fighter& f : foes)
		{
			if (!f.Alive() || !f.hidden || f.IsBoss() || f.act == Act::Dormant || Dist(f.pos, hero.pos) > far) { continue; }
			if (f.reveal <= 0.f) { Emit(Ev::Reveal, f.pos, {}, f.id); }
			f.reveal = std::max(f.reveal, 0.5f);
		}
	}
	// A horse at full stretch goes through people, not round them.
	const bool charge = in.mounted && in.pace > kTread && Can(PerkKind::Trample);
	const uint32_t serial = charge ? nextSerial++ : 0u;
	for (Fighter& f : foes)
	{
		f.trod = std::max(0.f, f.trod - dt);
		if (!charge || f.trod > 0.f || !Ordinary(f) || std::fabs(f.pos.z - hero.pos.z) > 150.f) { continue; }
		const Vec3 to = Flat(f.pos - hero.pos), fwd = YawDir(hero.yaw);
		const float ahead = Dot(to, fwd), side = std::fabs(Dot(to, YawRight(hero.yaw)));
		if (ahead < -60.f || ahead > 190.f || side > 75.f + f.radius) { continue; }
		f.trod = 2.5f;
		if (HurtFoe(f, Round(200.f, 10.f, 30.f, SF_Spirit, 420.f), hero.pos, serial, 0, false, 1.f, 1.f) && f.Alive()) { FoeEnter(f, Act::Reel, 1.6f); }
	}
	steadfast = std::max(0.f, steadfast - dt); steadRest = std::max(0.f, steadRest - dt);
	// A spirit that has fallen gets up again when somebody stays with it.
	for (Ally& a : allies)
	{
		if (a.hp > 0.f || a.hunted) { a.raise = 0.f; continue; }     // for whoever is hunted it takes more than company. GameWards.cpp
		if (Dist(a.pos, hero.pos) > 230.f || hero.act == Act::Attack || hero.act == Act::Stagger || hero.act == Act::GuardBroken) { a.raise = std::max(0.f, a.raise - dt * 0.5f); continue; }
		a.raise += dt * (Two(ArmorSet::CrossingRobes) ? 2.f : 1.f) * Mul(Stat::RescueSpeed);
		if (a.raise < kRaise) { continue; }
		a.raise = 0.f; a.hp = 40.f;
		GainCharge(1);
		Emit(Ev::HealDone, a.pos, {}, hero.heals, 2);
		Thanks();
	}
}

/** Somebody Ren has saved stands between her and the next few blows. */
void Duel::Thanks() { if (Four(ArmorSet::CrossingRobes)) { hero.shield = kShield; Emit(Ev::Wave, hero.pos, {}, 2); } }

/** After a cut from her own hand has landed. `open` tells whether the foe's guard was already broken. */
void Duel::GearCut(Fighter& f, const Strike& s, bool open)
{
	OldCut(f);
	const bool heavy = (s.flags & SF_Heavy) != 0;
	if (heavy)
	{
		if (hero.weighed != hero.serial) { hero.weighed = hero.serial; GuardUp(Perk(PerkKind::HeavyGuard)); }
		if (const float wide = open ? Perk(PerkKind::Shockwave) : 0.f; wide > 0.f)
		{
			for (Fighter& o : foes) { if (o.id != f.id && o.Alive() && o.act != Act::Dormant && Dist(o.pos, f.pos) < wide + o.radius) { Shock(o, 0.9f, 20.f); } }
			Emit(Ev::Wave, f.pos, {}, 2);
		}
		if (Can(PerkKind::Drag) && Ordinary(f))
		{
			const Vec3 dir = Flat(hero.pos - f.pos);
			FoeEnter(f, Act::Reel, 0.8f);
			f.push = Norm(dir) * std::min(std::max(Len2D(dir) - 90.f, 0.f) * 6.f, 3200.f);
			Emit(Ev::Chain, hero.pos, f.pos, f.id, 1);
		}
	}
	else if (hero.twice > 0.f && f.Alive())
	{
		hero.twice = 0.f;
		Later l;
		l.t = 0.13f; l.hero = true; l.target = f.id; l.pos = hero.pos; l.yaw = hero.yaw; l.serial = nextSerial++; l.tag = "twice"; l.clip = Clip::SlashL;
		l.strike = Round(150.f, s.damage, s.guard, SF_None, s.push);
		later.push_back(l);
	}
	if (hero.countering && Four(ArmorSet::Thorncoat))
	{
		// The riposte pulls a thorn round the nearest other foe.
		Fighter* near_ = nullptr;
		float best = 500.f;
		for (Fighter& o : foes) { if (o.id != f.id && o.Alive() && o.act != Act::Dormant && o.act != Act::Reel && Dist(o.pos, f.pos) < best) { best = Dist(o.pos, f.pos); near_ = &o; } }
		if (near_) { Root(*near_, 1.6f, 16.f); Emit(Ev::Chain, f.pos, near_->pos, near_->id, 1); hero.countering = false; }
	}
}

void Duel::GearParry(const Strike& s, Fighter* by, const Shot* shot)
{
	OldParry();
	if (by && !shot && by->Alive() && Can(PerkKind::Returned))
	{
		Later l;
		l.t = 0.32f; l.hero = true; l.echo = true; l.target = by->id; l.pos = hero.pos; l.yaw = hero.yaw; l.serial = nextSerial++; l.tag = "answer"; l.clip = Clip::SlashR;
		l.strike = Round(140.f, s.damage, std::max(s.guard, 12.f), SF_None, 80.f);
		later.push_back(l);
		Emit(Ev::EchoSpawn, hero.pos, YawDir(hero.yaw), by->id, 0, 0.32f);
	}
	if (shot && !shot->wave && Four(ArmorSet::PrismMail))
	{
		for (Fighter& f : foes) { if (f.Alive() && f.hidden && !f.IsBoss() && Dist(f.pos, hero.pos) < 1500.f) { if (f.reveal <= 0.f) { Emit(Ev::Reveal, f.pos, {}, f.id); } f.reveal = std::max(f.reveal, 6.f); } }
	}
	// Whatever came along the ground goes back along it.
	const bool ground = shot ? shot->wave : s.shape == Shape::Ring || (s.flags & (SF_Low | SF_Wake | SF_Wave)) != 0 || (s.shape == Shape::Disc && (s.flags & SF_Heavy));
	if (ground && Four(ArmorSet::FaultIron)) { Wave(hero.pos + YawDir(hero.yaw) * 90.f, YawDir(hero.yaw), 24.f, 40.f, 110.f, false); }
}

/** Whether a shot that has just met a foe goes on by itself: to the next one, or not at all because it holds this one fast. */
bool Duel::FliesOn(Shot& s, Fighter& f, bool hit)
{
	if (!hit) { return false; }
	if (f.Alive() && Ordinary(f) && f.act != Act::Reel && Can(PerkKind::Pin)) { Root(f, Perk(PerkKind::Pin), 0.f); }
	const bool next = (!f.Alive() && s.skips < 3 && Can(PerkKind::NextMark)) || (s.skips < 1 && Can(PerkKind::Skip));
	if (!next) { return false; }
	const Fighter* to = nullptr;
	float best = 1200.f;
	for (const Fighter& o : foes)
	{
		if (o.id == f.id || !o.Alive() || o.act == Act::Dormant || (o.hidden && o.reveal <= 0.f)) { continue; }
		const float d = Dist(o.pos, f.pos);
		if (d < best && Clear(s.pos, o.pos + Vec3(0.f, 0.f, o.height * 0.55f))) { best = d; to = &o; }
	}
	if (!to) { return false; }
	++s.skips;
	s.vel = Norm(to->pos + Vec3(0.f, 0.f, to->height * 0.55f) - s.pos) * std::max(Len(s.vel), 900.f);
	s.life = std::max(s.life, best / std::max(Len(s.vel), 1.f) + 0.2f);
	Emit(Ev::Deflect, s.pos, Norm(s.vel));
	return true;
}

void Duel::Quake(const Vec3& at, float radius)
{
	bool any = false;
	for (Fighter& f : foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || Dist(f.pos, at) > radius + f.radius) { continue; }
		Rouse(f);
		Shock(f, 0.9f, 20.f);
		if (Ordinary(f)) { f.push = Norm(Flat(f.pos - at)) * 380.f; }
		any = true;
	}
	if (any) { Emit(Ev::Wave, at, {}, 2); }
}
} // namespace ab
