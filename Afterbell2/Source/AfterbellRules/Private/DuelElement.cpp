#include "ab/Duel.h"

namespace ab
{
namespace
{
constexpr float kNeedle = 2200.f, kNeedleCone = 14.f, kLeap = 650.f, kReactGap = 1.5f;
Strike Spirit(Shape shape, float a, float reach, float damage, float guard, int flags, float push)
{
	Strike s;
	s.shape = shape; s.a0 = shape == Shape::Arc ? -a : 0.f; s.a1 = shape == Shape::Arc ? a : 0.f; s.reach = reach; s.damage = damage; s.guard = guard;
	s.flags = static_cast<uint16_t>(flags | SF_Spirit); s.push = push; s.z0 = -160.f; s.z1 = 340.f;
	return s;
}
Vec3 Middle(const Fighter& f) { return f.pos + Vec3(0.f, 0.f, std::min(f.height * 0.6f, 190.f)); }
} // namespace

bool Duel::Soaked(const Fighter& f) const
{
	if (f.wet > 0.f) { return true; }
	return raining && (!probe || !probe->Ray(f.pos + Vec3(0.f, 0.f, f.height + 20.f), f.pos + Vec3(0.f, 0.f, 3600.f)).hit);
}

/** Interrupts an ordinary foe. Guardians lose posture instead, so no power can hold them still. */
void Duel::Shock(Fighter& f, float seconds, float bossGuard)
{
	if (!f.Alive() || f.Open() || f.act == Act::Dormant || f.kind == Foe::Singer || f.kind == Foe::Copy) { return; }
	if (f.IsBoss() || f.elite)
	{
		f.guard -= bossGuard;
		if (f.guard > 0.f) { return; }
		f.guard = 0.f;
		if (f.IsBoss()) { ExposeBoss(f, 2.8f, "Posture broken"); }
		else { FoeEnter(f, Act::GuardBroken, 1.5f); }
		Emit(Ev::GuardBreak, f.pos, {}, f.id);
		Broke(f);
	}
	else if (f.act != Act::Reel && f.act != Act::Suspended && f.act != Act::Lifted) { FoeEnter(f, Act::Stagger, seconds); }
}

/** Lightning leaves a soaked body for the nearest others it can see, each of them once. */
void Duel::Arc(const Fighter& from, int count, float damage, float guard)
{
	const int origin = from.id;
	const Vec3 at = Middle(from);
	std::vector<std::pair<float, int>> near_;
	for (const Fighter& f : foes)
	{
		if (f.id == origin || !f.Alive() || f.act == Act::Dormant || f.kind == Foe::Copy || (f.hidden && f.reveal <= 0.f && !f.aware)) { continue; }
		const float d = Dist(Middle(f), at);
		if (d < kLeap * (1.f + Perk(PerkKind::FarLeap)) && Clear(at, Middle(f))) { near_.push_back({d, f.id}); }
	}
	std::sort(near_.begin(), near_.end());
	count += static_cast<int>(Perk(PerkKind::MoreLeaps));
	for (size_t i = 0; i < near_.size() && i < static_cast<size_t>(count); ++i)
	{
		Fighter* f = Find(near_[i].second);
		Emit(Ev::Bolt, at, Middle(*f) - at, 1, f->id);
		HurtFoe(*f, Spirit(Shape::Disc, 0.f, 100.f, damage * (1.f + Perk(PerkKind::StormHeat)), guard, SF_None, 60.f), at, nextSerial++, 0, false, Mul(Stat::ElementImpact), Mul(Stat::ElementImpact));
		Shock(*f, 0.45f, 12.f * Mul(Stat::ElementImpact));
	}
}

/** What a heavy cut does to a burning, chilled or charged body. One reaction per foe in a second and a half. */
void Duel::React(Fighter& f, bool heavy)
{
	if (!heavy || f.react > 0.f || !f.Alive()) { return; }
	const float force = Mul(Stat::ElementImpact);
	if (f.burn > 0.f)
	{
		f.react = kReactGap; f.burn = 0.f; f.fanned = false;
		const float wide = 260.f * (1.f + Perk(PerkKind::WideFire));
		Emit(Ev::Burst, Middle(f), {}, static_cast<int>(Element::Fire), f.id, wide);
		const int self = f.id;
		const bool rain = Can(PerkKind::RainInHand);
		const Strike s = Spirit(Shape::Disc, 0.f, wide, 20.f * (1.f + Perk(PerkKind::FireHeat)), 16.f, SF_Fire, 420.f);
		const uint32_t serial = nextSerial++;
		for (Fighter& o : foes) { if (o.id != self && o.Alive() && o.act != Act::Dormant && Dist(o.pos, f.pos) < wide + o.radius && Clear(Middle(f), Middle(o))) { HurtFoe(o, s, f.pos, serial, 0, false, force, force); if (rain) { o.wet = std::max(o.wet, 6.f); } } }
		if (rain) { f.wet = std::max(f.wet, 6.f); }
		f.guard -= 12.f * force;
	}
	else if (f.chill > 0.f)
	{
		f.react = kReactGap; f.chill = 0.f;
		f.guard -= (f.IsBoss() ? 24.f : 35.f) * force * (1.f + Perk(PerkKind::DeepFrost));
		if (Can(PerkKind::RainInHand)) { for (Fighter& o : foes) { if (o.Alive() && Dist(o.pos, f.pos) < 260.f + o.radius) { o.wet = std::max(o.wet, 6.f); } } }
		if (Four(ArmorSet::Snowmantle)) { GuardUp(hero.MaxGuard(*book) * 0.35f); }
		Emit(Ev::Burst, Middle(f), {}, static_cast<int>(Element::Frost), f.id, 160.f);
	}
	else if (hero.infuse > 0.f && (hero.infused == Element::Lightning || knack.second == Element::Lightning) && Soaked(f))
	{
		f.react = kReactGap;
		Arc(f, 1, 12.f, 8.f);
	}
	else { ReactFar(f); }
}

/** What a cast leaves on the blade does to one cut. The only place that knows it: the far shore's four are in DuelPowers.cpp. */
void Duel::Edge(Element e, Fighter& f, float& dmg, float& guard)
{
	switch (e)
	{
	case Element::Lightning: dmg *= 1.12f; break;
	case Element::Fire: dmg *= 1.08f; Kindle(f, 2.f); break;
	case Element::Frost: Cool(f, 2.f); break;
	case Element::Wind: guard *= 1.25f; break;
	default: EdgeFar(e, f, dmg, guard); break;
	}
}

void Duel::CastElement(const HeroInput& in)
{
	const Element e = hero.element;
	const int n = static_cast<int>(e);
	if (hero.elementCool[n] > 0.f) { Emit(Ev::Deny, hero.pos, {}, n, 0, hero.elementCool[n], "element"); return; }
	const bool deep = hero.elementDepth[n] > 0, other = wantOther && hero.elementOther[n];
	if (!CastFits(e, other, in)) { return; }
	hero.elementCool[n] = ElementCooldown(e);
	const float force = Mul(Stat::ElementImpact);
	BeforeCast(e);
	hero.infuse = InfuseTime(); hero.infused = e;

	// Aim: the locked foe, else whatever the camera looks at.
	const Vec3 chest = hero.pos + Vec3(0.f, 0.f, in.mounted ? 210.f : 125.f);
	float wide = e == Element::Lightning ? kNeedleCone : 40.f, range = e == Element::Lightning ? kNeedle : 620.f;
	Span(e, other, wide, range);
	Fighter* aim = Find(lockId);
	if (aim && (!aim->Alive() || Dist(aim->pos, hero.pos) > range + aim->radius || !Clear(chest, Middle(*aim)))) { aim = nullptr; }
	if (!aim)
	{
		float low = 1e9f;
		for (Fighter& f : foes)
		{
			if (!f.Alive() || f.act == Act::Dormant || (f.hidden && f.reveal <= 0.f && !f.aware)) { continue; }
			const Vec3 to = Middle(f) - chest;
			const float d = Len(to), off = std::fabs(Wrap180(DirYaw(to) - in.aimYaw)) - std::atan2(f.radius, std::max(d, 1.f)) / kDeg;
			if (d > range || off > wide || std::fabs(to.z) > d * 0.7f + 120.f || !Clear(chest, Middle(f))) { continue; }
			const float score = d + std::max(off, 0.f) * 60.f;
			if (score < low) { low = score; aim = &f; }
		}
	}
	const float yaw = aim ? DirYaw(aim->pos - hero.pos) : in.aimYaw;
	if (!in.mounted) { HeroEnter(Act::Cast, in.airborne ? 0.30f : 0.42f); hero.yaw = yaw; }
	const Vec3 hand = chest + YawDir(yaw) * 46.f;
	Emit(Ev::Cast, hand, YawDir(yaw), n, aim ? aim->id : -1, range, GetElement(e).cast);
	if (CastPower(e, other, deep, aim ? aim->id : -1, hand, yaw, in)) { AfterCast(e, in); return; }
	const uint32_t serial = nextSerial++;

	switch (e)
	{
	case Element::Lightning:
	{
		if (!aim)
		{
			// Nothing in sight: it strikes the surface under the reticle, where a bronze switch may be waiting.
			Vec3 end = Lode(hand, in);
			if (Dist(end, hand) > kNeedle) { end = hand + Norm(end - hand) * kNeedle; }
			const RayHit h = probe ? probe->Ray(hand, end + Norm(end - hand) * 12.f) : RayHit();
			Emit(Ev::Bolt, hand, (h.hit ? h.pos : end) - hand, 0, -1);
			break;
		}
		const bool soaked = Soaked(*aim);
		const int id = aim->id;
		if (aim->kind != Foe::Dummy) { ++castHits; }
		Emit(Ev::Bolt, hand, Middle(*aim) - hand, 0, id);
		HurtFoe(*aim, Spirit(Shape::Disc, 0.f, 100.f, 22.f * (1.f + Perk(PerkKind::StormHeat)), 18.f, SF_None, 90.f), hero.pos, serial, 0, false, force, force);
		Shock(*aim, 0.60f, 12.f * force);
		// Conductor: a primed bolt leaps from a dry foe too, and once more from a wet one.
		const bool primed = knack.primed > 0.f;
		if (soaked || primed) { Arc(*Find(id), (deep ? 3 : 2) + (soaked && primed ? 1 : 0), 14.f, 10.f); knack.primed = 0.f; }
		break;
	}
	case Element::Fire: case Element::Frost: case Element::Wind:
	{
		const Strike s = e == Element::Fire ? Spirit(Shape::Arc, 70.f, deep ? 500.f : 420.f, 18.f * (1.f + Perk(PerkKind::FireHeat)), 14.f, SF_Fire, 160.f)
			: e == Element::Frost ? Spirit(Shape::Arc, 42.f, deep ? 640.f : 560.f, 12.f, 16.f, SF_Frost, 40.f) : Spirit(Shape::Arc, 58.f, deep ? 760.f : 650.f, 8.f, 18.f, SF_Gale, 520.f * (1.f + Perk(PerkKind::WindPush)));
		bool felt = false;
		for (Fighter& f : foes)
		{
			if (!f.Alive() || f.act == Act::Dormant || !Touch(s, hero.pos, yaw, 0.f, 1.f, 1.f, f.pos, f.radius, f.height) || !Clear(chest, Middle(f))) { continue; }
			felt = felt || f.kind != Foe::Dummy;
			HurtFoe(f, s, hero.pos, serial, 0, false, force, force);
			if (!f.Alive()) { continue; }
			if (e == Element::Fire) { Kindle(f, f.wet > 0.f ? 2.f : deep ? 7.f : 5.f); }
			else if (e == Element::Frost) { Cool(f, (f.IsBoss() ? 3.f : deep ? 7.f : 5.f) * (1.f + Perk(PerkKind::FrostHold))); }
			else { Shock(f, 0.55f, 14.f * force); Fan(f, YawDir(yaw)); }
		}
		if (felt) { ++castHits; }
		if (e == Element::Wind)
		{
			// Ordinary arrows and stones go back where they came from.
			for (Shot& p : shots)
			{
				if (p.hero || p.wave || p.chain || p.spirit || Dist(p.pos, chest) > s.reach + 120.f || std::fabs(Wrap180(DirYaw(p.pos - chest) - yaw)) > 75.f) { continue; }
				const Fighter* by = Find(p.from);
				const float speed = std::max(Len(p.vel), 900.f) * 1.15f;
				p.vel = (by && by->Alive() ? Norm(Middle(*by) - p.pos) : Norm(-p.vel)) * speed;
				p.hero = true; p.life = 2.f; p.serial = nextSerial++;
				Emit(Ev::Deflect, p.pos, Norm(p.vel));
			}
		}
		break;
	}
	default: break;
	}
	AfterCast(e, in);
}

/** Ren starts this one from a horse's back, so the leap begins high. */
bool Duel::SaddleStrike(int id, float pace)
{
	Fighter* f = Find(id);
	if (!f || !f->Alive() || hero.act == Act::Dead) { return false; }
	const Vec3 dir = Norm(Flat(f->pos - hero.pos), YawDir(hero.yaw));
	Vec3 land = f->pos - dir * (f->radius + hero.radius + 62.f);
	if (probe)
	{
		const float z = probe->Ground(land + Vec3(0.f, 0.f, 150.f), 420.f);
		if (z < -1e8f || !probe->Free({land.x, land.y, z + 12.f}, 30.f, 170.f) || !Clear(hero.pos + Vec3(0.f, 0.f, 200.f), land + Vec3(0.f, 0.f, 160.f))) { return false; }
		land.z = z;
	}
	const bool flies = Has(Ability::FlyingExit);
	const float span = Clamp(Dist(land, hero.pos) / 1700.f, 0.24f, flies ? 0.72f : 0.52f), rush = flies ? 1.f + 0.5f * Smooth(300.f, 1900.f, pace) : 1.f;
	Move m = GetWeapon(hero.Current()).heavy;
	m.id = "saddle_strike"; m.lunge = 0.f; m.clip = Clip::HeavyDown; m.total = span + 0.55f; m.chainAt = span + 0.32f; m.cancelAt = span + 0.36f;
	Strike s;
	s.t0 = span - 0.03f; s.t1 = span + 0.10f; s.a0 = 70.f; s.a1 = -70.f; s.reach = 290.f; s.damage = 46.f * rush; s.guard = 40.f * rush; s.push = 300.f; s.flags = SF_Heavy;
	m.strikes = {s};
	const int keep = lockId;
	lockId = id;
	HeroBegin(m, HeroInput(), true, false);
	lockId = keep;
	hero.yaw = DirYaw(dir);
	hero.warping = true; hero.warpFrom = hero.pos + Vec3(0.f, 0.f, 90.f); hero.warpTo = land; hero.warpT = 0.f; hero.warpSpan = span; hero.warpArc = 70.f;
	hero.invuln = std::max(hero.invuln, span);
	return true;
}
} // namespace ab
