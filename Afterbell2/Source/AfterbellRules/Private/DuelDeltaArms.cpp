// The six trophies of the Orchard, the Mirror Coast and Stillwater: what each becomes while it is awake.
#include "DuelDelta.h"

namespace ab
{
namespace
{
constexpr int kMostShards = 10;
constexpr float kThornBeat = 0.6f;

Strike DeltaBlow(Shape shape, float reach, float dmg, float guard, int flags, float push)
{
	Strike s;
	s.shape = shape; s.reach = reach; s.damage = dmg; s.guard = guard; s.flags = static_cast<uint16_t>(flags); s.push = push; s.z0 = -120.f; s.z1 = 320.f;
	return s;
}
/** One blow that belongs to an awakening, not to a swing. Says how many foes felt it. */
template <class Hurt> int DeltaLand(const Strike& s, Duel& d, const Hurt& hurt)
{
	(void)s;
	int n = 0;
	for (Fighter& f : d.foes) { if (f.Alive() && f.act != Act::Dormant && hurt(f)) { ++n; } }
	return n;
}
} // namespace

/** The last beat of the learned finisher, added to it. */
bool FarB::Finisher(Weapon w, Move& m)
{
	if (!Mine(w)) { return false; }
	const float end = m.LastHit(), dmg = m.strikes.back().damage;
	const int F = SF_Heavy | SF_Finisher;
	Strike s;
	switch (w)
	{
	case Weapon::PruningHook: s = DeltaBlow(Shape::Arc, 275.f, dmg * 0.75f, 24.f, F, -300.f); s.a0 = 170.f; s.a1 = -170.f; s.t0 = end + 0.14f; s.t1 = end + 0.28f; break;
	case Weapon::SealBlade: s = DeltaBlow(Shape::Disc, 190.f, dmg * 0.8f, 40.f, F, 420.f); s.a0 = 150.f; s.t0 = end + 0.17f; s.t1 = end + 0.27f; break;
	case Weapon::SunLance: s = DeltaBlow(Shape::Thrust, 560.f, dmg * 0.6f, 30.f, F | SF_Thrust, 420.f); s.width = 52.f; s.t0 = end + 0.18f; s.t1 = end + 0.30f; break;
	case Weapon::CoralBuckler: s = DeltaBlow(Shape::Shot, 1600.f, dmg * 0.9f, 26.f, F, 240.f); s.shots = 1; s.speed = 2300.f; s.t0 = end + 0.14f; s.t1 = end + 0.16f; break;
	case Weapon::QuillSaber: s = DeltaBlow(Shape::Thrust, 330.f, dmg * 0.8f, 24.f, F | SF_Thrust, 340.f); s.width = 44.f; s.t0 = end + 0.13f; s.t1 = end + 0.22f; break;
	default: s = DeltaBlow(Shape::Disc, 270.f, dmg * 0.7f, 42.f, F, 420.f); s.t0 = end + 0.18f; s.t1 = end + 0.29f; break;
	}
	m.strikes.push_back(s);
	m.total += 0.24f; m.chainAt += 0.24f; m.cancelAt += 0.24f;
	return true;
}

void FarB::Wake(Duel& d) { d.arms = DeltaArms(); }
void FarB::Sleep(Duel& d)
{
	for (Prop& p : d.props) { if (p.kind == PropKind::Thorn || (p.kind == PropKind::Trace && p.order == 0)) { p.life = std::min(p.life, 0.35f); } }
	d.arms = DeltaArms();
}

/** Every hit of a swing passes here while one of the six is awake. */
void FarB::Pierce(Duel& d, Fighter& f, const Strike& s, float dealt)
{
	if (d.hero.awake <= 0.f || !Mine(d.hero.awakeWeapon)) { return; }
	switch (d.hero.awakeWeapon)
	{
	case Weapon::PruningHook: if ((s.flags & SF_Heavy) && s.push < 0.f) { d.arms.pierced = f.id; } break;
	case Weapon::SunLance: d.arms.pierced = f.id; break;
	case Weapon::SealBlade:
		if (!(s.flags & SF_Heavy)) { break; }
		if (d.arms.stamp <= 0.f) { d.Emit(Ev::Mark, d.hero.pos, {}, -1, 0, 0.f, "stamp"); }
		d.arms.stamp = std::max(d.arms.stamp, Clamp(std::max(dealt, s.damage), 40.f, 110.f));
		break;
	default: break;
	}
}

/** A cut is complete. */
void FarB::Cut(Duel& d, const HeroInput& in)
{
	Hero& h = d.hero;
	if (d.boss.Active() && d.boss.id == Boss::Archivist && d.delta.mode != 1 && h.mv && !h.mv->strikes.empty() && std::string_view(h.mv->id) != d.delta.last[0].id)
	{
		d.delta.last[1] = std::move(d.delta.last[0]);
		d.delta.last[0] = *h.mv;
	}
	if (h.awake <= 0.f || !Mine(h.awakeWeapon)) { return; }
	const Vec3 fwd = YawDir(h.yaw);
	const float more = d.ModValue(ModEffect::AwakenDamage, 1.f);
	const bool big = h.heavyMove || h.finisherMove;
	switch (h.awakeWeapon)
	{
	case Weapon::PruningHook:
	{
		// New Growth. What the hook holds is dragged in, and thorns close behind it.
		Fighter* f = h.heavyMove ? d.Find(d.arms.pierced) : nullptr;
		d.arms.pierced = -1;
		if (!f || !f->Alive()) { break; }
		const Vec3 dir = Norm(Flat(f->pos - h.pos), fwd);
		Vec3 at = h.pos + dir * 190.f;
		if (f->light) { d.FoeEnter(*f, Act::Reel, 1.0f); f->push = dir * -std::min(std::max(0.f, Dist2D(f->pos, h.pos) - 170.f) * 6.2f, 4200.f); }
		else { at = f->pos - dir * (f->radius * 0.5f); }
		at.z = h.pos.z;
		d.AddProp(PropKind::Thorn, at, 165.f, 190.f, 1.f, std::min(std::max(h.awake, 2.f), 6.f));
		d.props.back().yaw = DirYaw(dir); d.props.back().t = 0.f;
		d.Emit(Ev::Eruption, at, {}, -1, 0, 165.f, "thorns");
		break;
	}
	case Weapon::SunLance:
	{
		Fighter* f = big ? d.Find(d.arms.pierced) : nullptr;
		if (!f || !f->Alive() || Dist2D(f->pos, h.pos) > 1500.f) { break; }
		// Noon. The last one on the point is the lens: the light goes through him and does not stop there.
		const float yaw = DirYaw(f->pos - h.pos);
		Strike s = DeltaBlow(Shape::Thrust, 1900.f, (h.heavyMove ? 38.f : 24.f) * more, 20.f, SF_Heavy | SF_Thrust, 240.f);
		s.width = 52.f;
		const uint32_t serial = d.nextSerial++;
		const int n = DeltaLand(s, d, [&](Fighter& g) { return d.Touch(s, h.pos, yaw, 0.f, 1.f, 1.f, g.pos, g.radius, g.height) && d.Clear(h.pos + Vec3(0.f, 0.f, 120.f), g.pos + Vec3(0.f, 0.f, 110.f)) && d.HurtFoe(g, s, h.pos, serial, 0, false, 1.f, 1.f); });
		for (Prop& p : d.props) { if (p.alive) { d.StrikeProp(p, s, h.pos, yaw, serial, 0.f, 1.f, 1.f); } }
		const Vec3 from = h.pos + Vec3(0.f, 0.f, 125.f) + YawDir(yaw) * 60.f, to = from + YawDir(yaw) * 1840.f;
		d.AddProp(PropKind::Trace, from, 40.f, 10.f, 1.f, 0.38f, 1);
		d.props.back().home = to; d.props.back().yaw = yaw;
		d.Emit(Ev::Volley, from, YawDir(yaw), n, 0, 0.f, "noon");
		if (n > 0) { d.TrialMark(Weapon::SunLance, n); }
		break;
	}
	case Weapon::QuillSaber:
	{
		if (!big) { break; }
		if (h.heavyMove) { Redraw(d); }
		for (Prop& p : d.props) { if (p.id == d.arms.trace) { p.life = std::min(p.life, 0.1f); } }
		d.arms.trace = d.AddProp(PropKind::Trace, h.pos, 330.f, 110.f, 1.f, std::min(h.awake, 5.f), 0);
		d.props.back().yaw = h.yaw;
		d.Emit(Ev::Mark, h.pos + fwd * 200.f, {}, -1, 0, 0.f, "trace");
		break;
	}
	case Weapon::BalanceScales:
	{
		if (!h.heavyMove) { break; }
		const float g = h.guard * 0.5f;
		if (g < 8.f) { d.Emit(Ev::Deny, h.pos, {}, 0, 0, 0.f, "nothing to weigh"); break; }
		// Equal Weight. Half of what holds her up goes into the ground, and the ground gives the same back.
		h.guard -= g; h.guardDelay = std::max(h.guardDelay, Tune().guardRegenDelay);
		const Strike s = DeltaBlow(Shape::Disc, 240.f + g * 4.f, g * 1.5f * more, g * 1.4f, SF_Heavy, 200.f + g * 8.f);
		const Vec3 at = h.pos + fwd * 120.f;
		const uint32_t serial = d.nextSerial++;
		const int n = DeltaLand(s, d, [&](Fighter& f) { return d.Touch(s, at, h.yaw, 0.f, 1.f, 1.f, f.pos, f.radius, f.height) && d.HurtFoe(f, s, h.pos, serial, 0, false, 1.f, 1.f); });
		for (Prop& p : d.props) { if (p.alive) { d.StrikeProp(p, s, at, h.yaw, serial, 0.f, 1.f, 1.f); } }
		d.Emit(Ev::Wave, at, {}, 4, n, s.reach, "weight");
		if (n > 0) { d.TrialMark(Weapon::BalanceScales, static_cast<int>(g + 0.5f)); }
		break;
	}
	default: break;
	}
	(void)in;
}

/** Marginalia: the line in the air turns until it points where she faces now, and cuts everything it passes. */
void FarB::Redraw(Duel& d)
{
	Prop* p = nullptr;
	for (Prop& q : d.props) { if (q.id == d.arms.trace && q.alive && q.life > 0.f) { p = &q; } }
	d.arms.trace = -1;
	if (!p) { return; }
	const Hero& h = d.hero;
	const float turn = Wrap180(h.yaw - p->yaw), wide = std::fabs(turn), sign = turn < 0.f ? -1.f : 1.f;
	Strike s = DeltaBlow(Shape::Arc, 480.f, (24.f + 46.f * std::min(wide / 90.f, 1.4f)) * d.ModValue(ModEffect::AwakenDamage, 1.f), 16.f + 18.f * std::min(wide / 90.f, 1.4f), SF_Heavy, 200.f);
	s.a0 = -10.f * sign; s.a1 = turn + 10.f * sign;
	const Vec3 from = p->pos; const float yaw = p->yaw;
	p->order = 2; p->home = from; p->t = turn; p->life = 0.42f; p->radius = 480.f;
	const uint32_t serial = d.nextSerial++;
	const int n = DeltaLand(s, d, [&](Fighter& f) { return d.Touch(s, from, yaw, 0.f, 1.f, 1.f, f.pos, f.radius, f.height) && d.HurtFoe(f, s, from, serial, 0, false, 1.f, 1.f); });
	for (Prop& q : d.props) { if (q.alive) { d.StrikeProp(q, s, from, yaw, serial, 0.f, 1.f, 1.f); } }
	d.Emit(Ev::Swing, from, YawDir(h.yaw), static_cast<int>(Clip::HeavySweep), 1, wide, "redraw");
	if (n > 0) { d.TrialMark(Weapon::QuillSaber, static_cast<int>(wide + 0.5f)); }
}

/** The awakening button once more. */
void FarB::Again(Duel& d)
{
	if (d.hero.Awake(Weapon::QuillSaber)) { Redraw(d); }
	else if (d.hero.Awake(Weapon::CoralBuckler)) { d.arms.held = 9.f; }   // lets the shards go without lowering the guard
}

void FarB::Parry(Duel& d, Fighter* by, const Vec3& from, Shot* shot)
{
	if (d.hero.Awake(Weapon::CoralBuckler)) { d.arms.shards = std::min(d.arms.shards + 1, kMostShards); d.arms.shardForce += shot ? shot->damage : 14.f; }
	if (!d.hero.Awake(Weapon::SealBlade) || d.arms.stamp <= 0.f) { return; }
	// Signet: the parry turns the blade over, and the blow it was keeping comes down.
	Later l;
	l.t = 0.10f; l.hero = true; l.target = by ? by->id : -1; l.pos = by ? d.hero.pos : from; l.yaw = DirYaw(from - d.hero.pos); l.serial = d.nextSerial++; l.tag = "countersign"; l.clip = Clip::HeavyDown;
	l.strike = DeltaBlow(Shape::Disc, 230.f, d.arms.stamp * 1.5f * d.ModValue(ModEffect::AwakenDamage, 1.f), 48.f, SF_Heavy, 460.f);
	d.later.push_back(l);
	d.arms.stamp = 0.f;
	d.TrialMark(Weapon::SealBlade, ++d.arms.count);
}

/** Breakwater. True when the shield has swallowed it and nothing is left to pay for. */
bool FarB::Block(Duel& d, const Strike& s, Shot* shot)
{
	if (!d.hero.Awake(Weapon::CoralBuckler)) { return false; }
	d.arms.shards = std::min(d.arms.shards + 1, kMostShards);
	d.arms.shardForce += shot ? s.damage : s.damage * 0.5f;
	if (!shot) { return false; }
	shot->life = 0.f;
	d.Emit(Ev::Block, d.hero.pos + Vec3(0.f, 0.f, 120.f), {}, -1, 1, 0.f, "shard");
	return true;
}

void FarB::Release(Duel& d, const HeroInput& in)
{
	const Fighter* f = d.Find(d.lockId);
	if (!f || !f->Alive()) { f = d.Find(d.PickTarget(d.hero.pos, in.aimYaw, 2000.f)); }
	const float yaw = f ? DirYaw(f->pos - d.hero.pos) : in.aimYaw;
	const int n = d.arms.shards;
	Strike s = DeltaBlow(Shape::Shot, 2600.f, std::max(12.f, d.arms.shardForce / static_cast<float>(n) * 2.f) * d.ModValue(ModEffect::AwakenDamage, 1.f), 10.f, SF_None, 160.f);
	s.shots = n; s.spread = n > 1 ? std::min(6.f, 40.f / static_cast<float>(n)) : 0.f; s.speed = 2600.f;
	const float pitch = f ? std::atan2(f->pos.z + f->height * 0.5f - (d.hero.pos.z + 115.f), std::max(Dist2D(f->pos, d.hero.pos), 1.f)) / kDeg : 0.f;
	const size_t old = d.shots.size();
	d.Fire(s, d.hero.pos + Vec3(0.f, 0.f, 115.f) + YawDir(yaw) * 45.f, yaw, pitch, true, 0, d.nextSerial++);
	for (size_t i = old; i < d.shots.size(); ++i) { d.shots[i].pierce = 4; }
	d.Emit(Ev::Volley, d.hero.pos, YawDir(yaw), n, 0, 0.f, "shards");
	d.arms.count += n; d.arms.shards = 0; d.arms.shardForce = 0.f; d.arms.held = 0.f;
	d.TrialMark(Weapon::CoralBuckler, d.arms.count);
}

void FarB::Awake(Duel& d, float dt, const HeroInput& in)
{
	if (d.hero.Awake(Weapon::CoralBuckler))
	{
		// What the reef has taken goes back when she lowers it, or when it is full.
		if (d.arms.shards > 0) { d.arms.held = d.hero.act == Act::Guard ? d.arms.held : d.arms.held + dt; }
		if (d.arms.shards > 0 && (d.arms.held > 0.12f || d.arms.shards >= kMostShards) && d.hero.act != Act::Stagger && d.hero.act != Act::GuardBroken) { Release(d, in); }
		return;
	}
	if (!d.hero.Awake(Weapon::PruningHook)) { return; }
	const uint32_t beat = 0x40000000u + static_cast<uint32_t>(d.clock / kThornBeat);   // however many hedges she grows, one prick a beat
	const float stop = d.hitStop;
	for (size_t i = 0; i < d.props.size(); ++i)
	{
		if (d.props[i].kind != PropKind::Thorn) { continue; }
		d.props[i].t += dt;
		const Prop p = d.props[i];
		if (p.t < 0.18f) { continue; }
		for (Shot& s : d.shots) { if (!s.hero && s.life > 0.f && Dist2D(s.pos, p.pos) < p.radius && s.pos.z < p.pos.z + p.height) { s.life = 0.f; d.Emit(Ev::Block, s.pos, -Norm(s.vel), -1, 3); } }
		for (Fighter& f : d.foes)
		{
			if (!f.Alive() || f.act == Act::Dormant || f.act == Act::Held || Dist2D(f.pos, p.pos) > p.radius + f.radius * 0.7f || std::fabs(f.pos.z - p.pos.z) > 200.f) { continue; }
			const Strike s = DeltaBlow(Shape::Disc, p.radius, 11.f * d.ModValue(ModEffect::AwakenDamage, 1.f), 9.f, SF_Spirit, 0.f);
			if (!d.HurtFoe(f, s, d.hero.pos, beat, 0, false, 1.f, 1.f) || !f.Alive()) { continue; }
			if (f.light && f.act != Act::Lifted && f.act != Act::Suspended) { d.FoeEnter(f, Act::Reel, 0.75f); }
			if (std::find(d.arms.thorned.begin(), d.arms.thorned.end(), f.id) != d.arms.thorned.end()) { continue; }
			d.arms.thorned.push_back(f.id);
			d.TrialMark(Weapon::PruningHook, static_cast<int>(d.arms.thorned.size()));
		}
	}
	d.hitStop = stop;      // thorns do not stop the world
}
} // namespace ab
