// The player's half of a fight: buffer, chains, defence, pincer, awakenings and spirit arts.
#include "DuelDelta.h"
#include "Reed.h"
#include "SignRun.h"

namespace ab
{
namespace
{
Strike MakeDisc(float t0, float t1, float ahead, float r, float dmg, float guard, int flags, float push = 260.f)
{
	Strike s;
	s.shape = Shape::Disc; s.t0 = t0; s.t1 = t1; s.a0 = ahead; s.reach = r; s.damage = dmg; s.guard = guard;
	s.flags = static_cast<uint16_t>(flags); s.push = push; s.z0 = -120.f; s.z1 = 320.f;
	return s;
}
Strike MakeArc(float t0, float t1, float a0, float a1, float r, float dmg, float guard, int flags, float push = 220.f)
{
	Strike s;
	s.t0 = t0; s.t1 = t1; s.a0 = a0; s.a1 = a1; s.reach = r; s.damage = dmg; s.guard = guard;
	s.flags = static_cast<uint16_t>(flags); s.push = push;
	return s;
}
Strike MakeThrust(float t0, float t1, float len, float half, float dmg, float guard, int flags, float push = 260.f)
{
	Strike s;
	s.shape = Shape::Thrust; s.t0 = t0; s.t1 = t1; s.reach = len; s.width = half; s.damage = dmg; s.guard = guard;
	s.flags = static_cast<uint16_t>(flags | SF_Thrust); s.push = push;
	return s;
}
} // namespace

/** Mastery finishers extend the learned one instead of replacing it, so the rhythm the player knows still holds. */
Move Duel::AltFinisher(Weapon w)
{
	Move m = GetWeapon(w).finisher;
	const float end = m.LastHit();
	const float dmg = m.strikes.back().damage;
	if (ReedAlt(w, m) || FarB::Finisher(w, m)) { return m; }
	switch (KinOf(w))
	{
	case Weapon::Refrain: case Weapon::ShardRapier: case Weapon::BriarSpear:
		m.strikes.push_back(MakeThrust(end + 0.14f, end + 0.24f, 380.f, 60.f, dmg * 0.7f, 20.f, SF_Heavy | SF_Finisher)); break;
	case Weapon::TollGlaive: case Weapon::OarOfNight: case Weapon::MasonStaff: case Weapon::RegentSwords:
		m.strikes.push_back(MakeArc(end + 0.16f, end + 0.32f, -160.f, 160.f, 400.f, dmg * 0.65f, 26.f, SF_Heavy | SF_Finisher)); break;
	case Weapon::SpindleKnives: case Weapon::DustFans: case Weapon::HushBow:
	{
		Strike s = m.strikes.back();
		s.t0 = end + 0.12f; s.t1 = s.t0 + 0.02f; s.shots += 2; s.spread += 6.f; s.damage *= 0.7f;
		m.strikes.push_back(s);
		break;
	}
	default: m.strikes.push_back(MakeDisc(end + 0.18f, end + 0.30f, 120.f, 300.f, dmg * 0.65f, 34.f, SF_Heavy | SF_Finisher)); break;
	}
	m.total += 0.22f; m.chainAt += 0.22f; m.cancelAt += 0.22f;
	return m;
}

float Duel::ModValue(ModEffect e, float none) const
{
	const Weapon w = hero.Current();
	const int m = hero.modifier[static_cast<int>(w)];
	if (m < 1) { return none; }
	const Modifier& mod = GetWeapon(w).mods[m - 1];
	return mod.effect == e ? mod.value : none;
}

void Duel::GainCharge(int n) { hero.charges = std::min(hero.charges + n, Tune().maxCharges); }

void Duel::TrialMark(Weapon w, int value) { Emit(Ev::Trial, hero.pos, {}, static_cast<int>(w), value); }

float Duel::HeroMoveReach() const
{
	const Move& m = GetWeapon(hero.Current()).light[0];
	return m.strikes.empty() || m.strikes[0].shape == Shape::Shot ? 900.f : m.strikes[0].reach * (1.f + Perk(PerkKind::LongReach));
}

int Duel::PickTarget(const Vec3& from, float yaw, float range, int skip) const
{
	int best = -1;
	float bestScore = 1e9f;
	for (const Fighter& f : foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || f.id == skip || (f.hidden && f.reveal <= 0.f)) { continue; }
		const float d = Dist(f.pos, from) - f.radius;
		if (d > range) { continue; }
		const float off = std::fabs(Wrap180(DirYaw(f.pos - from) - yaw));
		const float score = d + off * range * 0.012f;
		if (score < bestScore) { bestScore = score; best = f.id; }
	}
	return best;
}

Vec3 Duel::HeroTarget() const
{
	const Fighter* f = Find(lockId);
	if (f && f->Alive()) { return f->pos; }
	f = Find(PickTarget(hero.pos, hero.yaw, 420.f));
	return f ? f->pos : hero.pos + YawDir(hero.yaw) * 300.f;
}

void Duel::HeroEnter(Act a, float hold)
{
	hero.act = a;
	hero.t = 0.f;
	hero.hold = hold;
	hero.mv = nullptr;
	if (a != Act::Attack) { hero.countering = false; plunging = false; }
	// Whoever strikes out of a perfect dodge does not go on sliding away from the man he strikes.
	if (hero.loose && a != Act::Free && a != Act::Dodge && a != Act::Roll) { hero.push = hero.push * 0.25f; }
	hero.loose = false; hero.riposte = -1;
}

bool Duel::HeroBegin(const Move& m, const HeroInput& in, bool heavy, bool finisher, float power, float rate)
{
	const Fighter* f = Find(lockId);
	if (!f || !f->Alive()) { f = Find(PickTarget(hero.pos, Len2D(in.move) > 0.3f ? DirYaw(in.move) : hero.yaw, HeroMoveReach() + 260.f)); }
	if (f && f->Alive()) { hero.yaw = DirYaw(f->pos - hero.pos); }
	else if (Len2D(in.move) > 0.3f) { hero.yaw = DirYaw(in.move); }
	FarB::Aim(*this, in.move);
	const bool counter = hero.sinceParry < 0.6f;
	HeroEnter(Act::Attack, m.total);
	hero.custom = m;
	ReedMove(hero.custom, heavy);
	hero.mv = &hero.custom;
	hero.heavyMove = heavy;
	hero.finisherMove = finisher;
	hero.power = power;
	hero.rate = rate;
	hero.countering = counter;
	hero.serial = nextSerial++;
	hero.furrow = false;
	finisherLanded = false;
	SignRun::Swing(*this, in);
	const Move& now = hero.custom;
	Emit(Ev::Swing, hero.pos, YawDir(hero.yaw), static_cast<int>(now.clip), hero.heavyMove ? 1 : 0, now.FirstHit() / hero.rate, now.id);
	return true;
}

void Duel::HeroDodge(const HeroInput& in)
{
	const Vec3 dir = Len2D(in.move) > 0.2f ? Norm(Flat(in.move)) : YawDir(hero.yaw) * -1.f;
	const bool side = std::fabs(Dot(dir, YawRight(hero.yaw))) > 0.6f;
	if (Has(Ability::SlipGuard) && hero.act == Act::Guard && in.guardHeld)
	{
		slipT = 0.20f;
		hero.push = dir * 900.f;
		hero.invuln = std::max(hero.invuln, 0.10f);
		hero.sinceDodge = 0.f;
		return;
	}
	const bool afterSlash = hero.combo > 0 && hero.comboT < 0.6f, aiming = hero.act == Act::Aim;
	float dash = 1.f, grace = 0.f;
	hero.clean = Tune().perfectDodge; hero.left = hero.pos; hero.sinceStep = 0.f;
	if (SignRun::Dodge(*this, in, dir, dash, grace)) { return; }
	HeroEnter(Act::Dodge, 0.42f);
	hero.push = dir * (Tune().dodgeDistance / 0.28f * dash);
	hero.invuln = Tune().dodgeInvuln + grace;
	hero.sinceDodge = 0.f;
	hero.custom.id = side && afterSlash ? "side" : "";
	if (IsRanged(hero.Current())) { RangedDodge(in, side, aiming); }
	LeaveShape();
}

bool Duel::Pincer(const HeroInput& in)
{
	const float range = 900.f * Mul(Stat::EchoReach);
	Fighter* f = Find(lockId);
	if (!f || !f->Alive() || Dist(f->pos, hero.pos) - f->radius > range) { f = Find(PickTarget(hero.pos, in.aimYaw, range)); }
	if (!f) { Emit(Ev::Deny, hero.pos, {}, 0, 0, 0.f, "no target"); return false; }
	if (in.airborne && !Has(Ability::HighNote)) { Emit(Ev::Deny, hero.pos, {}, 0, 0, 0.f, "needs High Note"); return false; }

	// Dash to the first free place around the target, starting directly behind it. A full circle of walls costs nothing.
	const float ring = f->radius + hero.radius + 95.f;
	const float back = DirYaw(f->pos - hero.pos);
	const float tries[5] = {0.f, 45.f, -45.f, 85.f, -85.f};
	bool found = false;
	Vec3 spot;
	for (const float a : tries)
	{
		Vec3 p = f->pos + YawDir(back + a) * ring;
		if (in.airborne) { p.z = f->pos.z + f->height + 40.f; }
		else
		{
			const float g = probe ? probe->Ground(p + Vec3(0.f, 0.f, 90.f), 260.f) : f->pos.z;
			if (g < f->pos.z - 170.f || g > f->pos.z + 170.f) { continue; }
			p.z = g;
		}
		if (probe && (!probe->Free(p + Vec3(0.f, 0.f, 6.f), hero.radius, hero.height) || !Clear(f->pos + Vec3(0.f, 0.f, 110.f), p + Vec3(0.f, 0.f, 110.f)))) { continue; }
		spot = p;
		found = true;
		break;
	}
	if (!found) { Emit(Ev::PincerBlocked, hero.pos, {}, f->id); return false; }

	--hero.charges;
	echoHome = hero.pos;
	echoHomeSafe = !in.airborne;
	pincerTarget = f->id;
	pincerLate = 0.f;
	counterAt = -1.f;
	pincerHeld = Has(Ability::BlueShift) && in.echoHeld ? 1 : 0;
	const Vec3 from = hero.pos;
	HeroEnter(Act::Pincer, Tune().pincerTime + 0.16f);
	hero.serial = nextSerial++;
	hero.warping = true;
	hero.warpFrom = from;
	hero.warpTo = spot;
	hero.warpT = 0.f;
	hero.warpSpan = Tune().pincerTime * 0.75f;
	hero.invuln = std::max(hero.invuln, Tune().pincerTime);
	hero.yaw = DirYaw(f->pos - spot);
	Emit(Ev::PincerStart, from, f->pos - from, f->id, 0, Tune().pincerTime);
	Emit(Ev::EchoSpawn, from, Norm(f->pos - from), f->id, 0, Tune().pincerTime);
	SignRun::Pincer(*this, 0, f, nullptr);
	return true;
}

void Duel::StartAwaken()
{
	hero.charges = 0;
	hero.awakeWeapon = hero.Current();
	const bool mastered = hero.masteryDone[static_cast<int>(hero.awakeWeapon)];
	hero.awakeMax = Tune().awakenTime + (mastered ? 3.f : 0.f);
	hero.awake = hero.awakeMax;
	hero.invuln = std::max(hero.invuln, 0.35f);
	longRest = false;
	resonant = Has(Ability::ResonantGuard);
	cuts.clear();
	trialCount = 0;
	tideSet = hero.awakeWeapon == Weapon::OarOfNight;
	tideUsed = false;
	tide = hero.pos;
	wireLast = -1;
	prismDecoy = -1;
	FarB::Wake(*this);
	HeroEnter(Act::Awaken, 0.42f);
	if (tideSet) { AddProp(PropKind::TideMark, hero.pos, 40.f, 180.f, 1.f, hero.awakeMax); }
	if (hero.awakeWeapon == Weapon::FrostShield) { AddProp(PropKind::Barrier, hero.pos + YawDir(hero.yaw) * 160.f, 210.f, 260.f, 1.f, hero.awakeMax); }
	Emit(Ev::AwakenStart, hero.pos, YawDir(hero.yaw), static_cast<int>(hero.awakeWeapon), 0, hero.awakeMax, GetWeapon(hero.awakeWeapon).awakening);
	SignRun::Stance(*this, hero.awakeWeapon, true);
}

void Duel::EndAwaken(bool chorus)
{
	if (hero.awake <= 0.f) { return; }
	const Weapon w = hero.awakeWeapon;
	hero.awake = 0.f;
	hero.awakeWeapon = Weapon::Count;
	resonant = false;
	ReedRest(w == Weapon::LedgerBow);
	for (Prop& p : props) { if (p.kind == PropKind::Barrier || p.kind == PropKind::WireAnchor || p.kind == PropKind::TideMark || p.kind == PropKind::Pillar) { p.life = std::min(p.life, 0.05f); } }
	FarB::Sleep(*this);
	if (chorus)
	{
		float at = 0.12f;
		for (const Cut& c : cuts)
		{
			const WeaponDef& d = GetWeapon(c.w);
			const Move& m = c.kind < 3 ? d.light[c.kind] : (c.kind == 3 ? d.heavy : d.finisher);
			Later l;
			l.t = at; l.hero = true; l.echo = true; l.from = 0; l.target = lockId; l.pos = hero.pos; l.yaw = hero.yaw;
			l.strike = m.strikes.back(); l.clip = m.clip; l.serial = nextSerial++; l.tag = "chorus";
			later.push_back(l);
			at += 0.20f;
		}
	}
	cuts.clear();
	Emit(Ev::AwakenEnd, hero.pos, {}, static_cast<int>(w), chorus ? 1 : 0);
	SignRun::Stance(*this, w, false);
}

void Duel::SilentRain(const Vec3& at, const Shot* from)
{
	AddProp(PropKind::RainMark, at, 240.f, 10.f, 1.f, 1.2f);
	volleySerial = nextSerial++;
	volleyFoes.clear();
	for (int k = 0; k < 3; ++k)
	{
		Later l;
		l.t = 0.65f + 0.16f * static_cast<float>(k); l.hero = true; l.pos = at; l.serial = volleySerial; l.window = k; l.tag = "rain";
		l.arm = Weapon::HushBow;
		if (from && from->infused && k == 0) { l.infused = true; l.element = from->element; }
		l.strike = MakeDisc(0.f, 0.f, 0.f, 260.f, 26.f * ModValue(ModEffect::AwakenDamage, 1.f), 12.f, SF_Heavy);
		later.push_back(l);
	}
	Emit(Ev::Volley, at);
}

void Duel::HeroStrikes(float t0, float t1)
{
	if (!hero.mv) { return; }
	const Move& m = *hero.mv;
	const float reachMul = ModValue(ModEffect::Reach, 1.f) * (1.f + Perk(PerkKind::LongReach));
	const bool riposte = hero.riposte >= 0;     // meant for one foe, and does not miss
	if (riposte && (hero.paid || t0 > m.LastHit())) { hero.paid = true; return; }
	for (size_t i = 0; i < m.strikes.size(); ++i)
	{
		const Strike& s = m.strikes[i];
		if (t1 < s.t0 || t0 > s.t1) { continue; }
		const bool first = t0 <= s.t0;
		if (s.shape == Shape::Shot)
		{
			if (!first || t1 <= s.t0) { continue; }
			const Fighter* f = Find(lockId);
			float pitch = in_pitch;
			if (f && f->Alive()) { pitch = std::atan2(f->pos.z + f->height * 0.55f - (hero.pos.z + 120.f), std::max(Dist2D(f->pos, hero.pos), 1.f)) / kDeg; }
			if (hero.Awake(Weapon::HushBow) && hero.heavyMove)
			{
				// Silent Rain: the shot leaves the string and falls as a volley on the marked point.
				SilentRain(f && f->Alive() ? f->pos : aim_point);
				continue;
			}
			Fire(s, hero.pos + Vec3(0.f, 0.f, 120.f) + YawDir(hero.yaw) * 45.f, hero.yaw, pitch, true, 0, hero.serial, false, hero.power);
			continue;
		}
		const float span = std::max(s.t1 - s.t0, 0.001f);
		const float p0 = Clamp01((t0 - s.t0) / span), p1 = Clamp01((t1 - s.t0) / span);
		const uint32_t swing = hero.serial;
		for (Fighter& f : foes)
		{
			if (!f.Alive() || f.act == Act::Dormant) { continue; }
			if (riposte ? f.id != hero.riposte : !Touch(s, hero.pos, hero.yaw, p0, p1, reachMul, f.pos, f.radius, f.height)) { continue; }
			if (!riposte && !Clear(hero.pos + Vec3(0.f, 0.f, 110.f), f.pos + Vec3(0.f, 0.f, std::min(110.f, f.height * 0.5f)))) { continue; }
			const float hpBefore = f.hp;
			const bool open = f.act == Act::GuardBroken, wasOpen = f.Open(), aware = f.aware;
			float dmg = hero.power;
			if (hero.countering) { dmg *= (riposte ? RiposteBite(f) : 1.25f) * Mul(Stat::CounterDamage) * ModValue(ModEffect::CounterDamage, 1.f) * (1.f + Perk(PerkKind::Riposte)); }
			if (hero.finisherMove) { dmg *= ModValue(ModEffect::FinisherDamage, 1.f) * (1.f + Perk(PerkKind::Finishers)); }
			Strike blow = s;
			const bool fresh = SignRun::Strike(*this, f, blow, dmg, static_cast<int>(i));
			if (hero.serial != swing) { return; }     // the signature has begun another swing
			if (!fresh && !riposte) { continue; }
			const uint64_t mine = (static_cast<uint64_t>(swing) << 6) | static_cast<uint64_t>(i);
			const float bite = AnswerBite(mine);
			const Vec3 there = f.pos;
			const float guardBefore = f.guard;
			bool landed = HurtFoe(f, blow, hero.pos, hero.serial, static_cast<int>(i), false, dmg * bite, bite);
			if (riposte) { landed = landed || f.hp < hpBefore || f.guard < guardBefore; Riposted(f, hpBefore); }
			if (landed) { Answered(mine, Mix(hero.pos, there, 0.75f) + Vec3(0.f, 0.f, 110.f), Norm(Flat(there - hero.pos)), f.id); }
			SignRun::Hit(*this, f, blow, !landed, hpBefore, wasOpen, aware);
			if (hero.serial != swing) { return; }
			if (!landed) { continue; }
			finisherLanded = finisherLanded || (s.flags & SF_Finisher) != 0;
			GearCut(f, s, open);
			FarB::Pierce(*this, f, s, hpBefore - f.hp);
			lastHitFoe = f.id;
			if (f.hp < hpBefore) { ++chainHits; }
			if (s.flags & SF_Heavy)
			{
				heavyHitFoe = f.id;
				sinceHeavyHit = 0.f;
				if (Has(Ability::RivenSteel) && open && f.Alive())
				{
					Later l;
					l.t = 0.22f; l.hero = true; l.target = f.id; l.pos = hero.pos; l.yaw = hero.yaw; l.serial = nextSerial++; l.tag = "hilt"; l.clip = Clip::Punch;
					l.strike = MakeDisc(0.f, 0.f, 0.f, 200.f, 24.f, 10.f, SF_None);
					later.push_back(l);
				}
				if (hero.countering && f.elite) { Emit(Ev::EliteCounter, f.pos, {}, static_cast<int>(hero.Current()), f.id); }
				if (plungePillar && plunging) { TrialMark(Weapon::MasonStaff, 1); plungePillar = false; }
				if (hero.Current() == Weapon::AnchorAxe && f.giant && staffPillarT < 1.6f && hero.awakeWeapon == Weapon::AnchorAxe) { TrialMark(Weapon::AnchorAxe, 1); }
			}
			if (hero.Current() == Weapon::ShardRapier && prismSwap < 1.2f && std::fabs(Wrap180(DirYaw(hero.pos - f.pos) - f.yaw)) > 100.f) { TrialMark(Weapon::ShardRapier, 1); }
			if (sweepSerial != hero.serial) { sweepSerial = hero.serial; sweepFoes.clear(); }
			if (std::find(sweepFoes.begin(), sweepFoes.end(), f.id) == sweepFoes.end()) { sweepFoes.push_back(f.id); }
			if (hero.Current() == Weapon::TollGlaive && s.shape == Shape::Arc) { TrialMark(Weapon::TollGlaive, static_cast<int>(sweepFoes.size())); }
		}
		if (riposte) { return; }
		for (Prop& p : props)
		{
			if (p.alive && StrikeProp(p, s, hero.pos, hero.yaw, hero.serial * 8u + static_cast<uint32_t>(i), p0, p1, reachMul)) { lastHitFoe = -1; ++signHits; }
		}
		SignRun::Wall(*this, s, p1);
		if (hero.serial != swing) { return; }
	}
}

void Duel::AwakenTick(float dt, const HeroInput& in)
{
	if (hero.awake <= 0.f) { return; }
	hero.awake -= dt;
	if (hero.awake <= 0.f) { hero.awake = 0.001f; EndAwaken(false); return; }
	FarB::Awake(*this, dt, in);
	if (hero.awakeWeapon == Weapon::FrostShield)
	{
		for (Prop& p : props)
		{
			if (p.kind != PropKind::Barrier || !p.alive) { continue; }
			p.pos = DampV(p.pos, hero.pos + YawDir(in.aimYaw) * 170.f, 9.f, dt);
			p.yaw = in.aimYaw;
			for (Shot& s : shots)
			{
				if (s.hero || Dist2D(s.pos, p.pos) > 200.f || std::fabs(s.pos.z - p.pos.z - 120.f) > 180.f) { continue; }
				const Fighter* f = Find(s.from);
				const Vec3 to = f && f->Alive() ? Norm(f->pos + Vec3(0.f, 0.f, f->height * 0.5f) - s.pos) : -Norm(s.vel);
				s.hero = true; s.vel = to * Len(s.vel) * 1.3f; s.damage *= 2.4f; s.life = 3.f; s.serial = nextSerial++;
				Emit(Ev::Deflect, s.pos, to);
				TrialMark(Weapon::FrostShield, ++trialCount);
			}
		}
	}
	if (hero.awakeWeapon == Weapon::SpindleKnives)
	{
		// Pursuers that cross a wire between two anchors are tripped once per wire.
		for (size_t i = 0; i < props.size(); ++i)
		{
			if (props[i].kind != PropKind::WireAnchor || !props[i].alive || props[i].order == 0) { continue; }
			const Prop* mate = nullptr;
			for (const Prop& q : props) { if (q.id == props[i].order && q.alive) { mate = &q; } }
			if (!mate) { continue; }
			for (Fighter& f : foes)
			{
				if (!f.Alive() || f.act == Act::Reel || f.act == Act::Exposed) { continue; }
				Vec3 c1, c2;
				const Vec3 up(0.f, 0.f, 30.f);
				if (SegSeg(props[i].pos + up, mate->pos + up, f.pos, f.pos + Vec3(0.f, 0.f, 100.f), c1, c2) > f.radius + 14.f) { continue; }
				Strike s = MakeDisc(0.f, 0.f, 0.f, 80.f, 14.f, f.IsBoss() ? 30.f : 90.f, SF_None, 0.f);
				if (HurtFoe(f, s, props[i].pos, 900000u + static_cast<uint32_t>(props[i].id), 0, true, ModValue(ModEffect::AwakenDamage, 1.f), 1.f) && f.Alive())
				{
					if (!f.IsBoss()) { FoeEnter(f, Act::Reel, 1.6f); }
					TrialMark(Weapon::SpindleKnives, ++trialCount);
				}
			}
		}
	}
	if (hero.awakeWeapon == Weapon::DustFans)
	{
		for (Fighter& f : foes)
		{
			if (f.Alive() && f.hidden && f.reveal <= 0.f && Dist(f.pos, hero.pos) < 900.f)
			{
				f.reveal = 6.f;
				Emit(Ev::Reveal, f.pos, {}, f.id);
				TrialMark(Weapon::DustFans, ++trialCount);
			}
		}
	}
	if (hero.act == Act::Rush)
	{
		// Wild Hunt: the thrust keeps going and can be steered. Small foes are pinned on the point.
		if (Len2D(in.move) > 0.2f) { hero.yaw += Clamp(Wrap180(DirYaw(in.move) - hero.yaw), -170.f * dt, 170.f * dt); }
		const Strike s = MakeThrust(0.f, 1.f, 210.f, 70.f, 30.f * ModValue(ModEffect::AwakenDamage, 1.f), 26.f, SF_Heavy, 60.f);
		for (Fighter& f : foes)
		{
			if (!f.Alive() || !Touch(s, hero.pos, hero.yaw, 0.f, 1.f, 1.f, f.pos, f.radius, f.height)) { continue; }
			if (HurtFoe(f, s, hero.pos, hero.serial, 0, false, 1.f, 1.f) && f.light && f.Alive())
			{
				FoeEnter(f, Act::Reel, 1.2f);
				TrialMark(Weapon::BriarSpear, ++trialCount);
			}
			if (f.act == Act::Reel && f.light) { f.push = YawDir(hero.yaw) * 1150.f; }
		}
	}
}

void Duel::CastArt(int art, const HeroInput& in)
{
	const ArtDef& d = GetArt(art);
	if (!Has(d.ability) || hero.artCool[art] > 0.f) { Emit(Ev::Deny, hero.pos, {}, art, 0, 0.f, "art not ready"); return; }
	const float power = Mul(Stat::ArtDamage), radius = d.radius * Mul(Stat::ArtRadius);
	Fighter* aim = Find(lockId);
	if (!aim || !aim->Alive()) { aim = Find(PickTarget(hero.pos, in.aimYaw, d.range > 0.f ? d.range : 900.f)); }
	const auto refuse = [&](const char* why) { Emit(Ev::Deny, hero.pos, {}, art, 0, 0.f, why); };
	const uint32_t serial = nextSerial++;

	switch (d.ability)
	{
	case Ability::Lantern:
		for (Fighter& f : foes)
		{
			if (f.Alive() && f.hidden && Dist(f.pos, hero.pos) < d.range * 0.6f) { f.reveal = 7.f; Emit(Ev::Reveal, f.pos, {}, f.id); }
		}
		if (aim) { aim->mark = 12.f; aim->reveal = 7.f; aim->aware = true; Emit(Ev::Mark, aim->pos, {}, aim->id); }
		break;
	case Ability::Tether:
	{
		Fighter* a = nullptr;
		Fighter* b = nullptr;
		for (Fighter& f : foes)
		{
			if (!f.Alive() || !f.light || Dist(f.pos, hero.pos) > d.range) { continue; }
			if (!a) { a = &f; }
			else if (!b && Dist(f.pos, a->pos) < radius) { b = &f; }
		}
		if (!a || !b) { refuse("needs two minor foes"); return; }
		const Vec3 mid = Mix(a->pos, b->pos, 0.5f);
		for (Fighter* f : {a, b})
		{
			const Strike s = MakeDisc(0.f, 0.f, 0.f, 100.f, d.damage, 60.f, SF_Spirit, 0.f);
			HurtFoe(*f, s, f->pos, serial, 0, false, power, 1.f);
			if (f->Alive()) { FoeEnter(*f, Act::Reel, 1.8f); f->push = Flat(mid - f->pos) * 3.2f; }
		}
		break;
	}
	case Ability::DuskFan:
	{
		Strike s;
		s.shape = Shape::Shot; s.shots = 3; s.spread = 16.f; s.speed = 1900.f; s.damage = d.damage; s.guard = 10.f; s.flags = SF_Spirit; s.reach = d.range;
		const float yaw = aim ? DirYaw(aim->pos - hero.pos) : in.aimYaw;
		Fire(s, hero.pos + Vec3(0.f, 0.f, 110.f), yaw, 0.f, true, 0, serial, false, power);
		break;
	}
	case Ability::HollowShell: AddProp(PropKind::Decoy, hero.pos, 34.f, 180.f, 1.f, 6.f, 0); break;
	case Ability::SaltCircle: AddProp(PropKind::SaltWard, hero.pos, radius, 300.f, 1.f, 8.f); break;
	case Ability::Hush:
	{
		Fighter* best = nullptr;
		for (Fighter& f : foes)
		{
			if (f.Alive() && f.act == Act::Attack && f.mv && (f.mv->cue == Cue::Chant || f.mv->cue == Cue::Inhale) && f.t < f.mv->FirstHit() && Dist(f.pos, hero.pos) < d.range) { best = &f; }
		}
		if (!best) { best = aim; }
		if (!best) { refuse("no target"); return; }
		const bool chanting = best->act == Act::Attack && best->mv && (best->mv->cue == Cue::Chant || best->mv->cue == Cue::Inhale) && best->t < best->mv->FirstHit();
		HurtFoe(*best, MakeDisc(0.f, 0.f, 0.f, 100.f, d.damage, chanting ? 40.f : 12.f, SF_Spirit, 0.f), hero.pos, serial, 0, false, power, 1.f);
		if (chanting && best->Alive()) { FoeEnter(*best, Act::Reel, best->IsBoss() ? 0.9f : 2.0f); }
		break;
	}
	case Ability::GraveLight:
	{
		Fighter* best = nullptr;
		for (Fighter& f : foes) { if (f.Alive() && f.mark > 0.f && Dist(f.pos, hero.pos) < d.range) { best = &f; } }
		if (!best) { refuse("needs a spirit mark"); return; }
		best->mark = 0.f;
		HealUp(d.damage * Mul(Stat::Healing) * power);
		break;
	}
	case Ability::FallingStar:
	{
		Later l;
		l.t = 0.7f; l.hero = true; l.pos = aim ? aim->pos : in.aimPoint; l.serial = serial; l.tag = "star";
		l.strike = MakeDisc(0.f, 0.f, 0.f, radius, d.damage * power, 40.f, SF_Spirit | SF_Heavy);
		later.push_back(l);
		break;
	}
	case Ability::Chime:
	{
		int n = 0;
		for (Fighter& f : foes)
		{
			if (!f.Alive() || f.mark <= 0.f || Dist(f.pos, hero.pos) > d.range) { continue; }
			f.mark = 0.f;
			Later l;
			l.t = 0.1f + 0.15f * static_cast<float>(n++); l.hero = true; l.pos = f.pos; l.serial = nextSerial++; l.tag = "chime";
			l.strike = MakeDisc(0.f, 0.f, 0.f, radius, d.damage * power, 24.f, SF_Spirit);
			later.push_back(l);
		}
		if (n == 0) { refuse("needs a spirit mark"); return; }
		break;
	}
	case Ability::BlackSun:
		if (hero.charges < Tune().maxCharges) { refuse("needs a full set of charges"); return; }
		hero.charges = 0;
		for (Fighter& f : foes) { if (f.Alive() && f.light && Dist(f.pos, hero.pos) < radius) { FoeEnter(f, Act::Suspended, 3.f); } }
		break;
	default: return;
	}
	hero.artCool[art] = d.cooldown / Mul(Stat::ArtCooldown);
	HeroEnter(Act::Cast, 0.38f);
	Emit(Ev::Art, hero.pos, aim ? aim->pos : in.aimPoint, art, aim ? aim->id : -1, radius);
}

/** Starts whatever is waiting in the input buffer, if the current state allows it. */
void Duel::HeroStart(const HeroInput& in)
{
	if (want == Want::None || in.traversing) { return; }
	const WeaponDef& w = GetWeapon(hero.Current());
	const bool attacking = hero.act == Act::Attack && hero.mv;
	const bool chain = attacking && !hero.heavyMove && hero.t >= hero.mv->chainAt;
	const bool lightCancel = attacking && !hero.heavyMove && hero.t >= hero.mv->cancelAt;
	const bool idle = hero.act == Act::Free || hero.act == Act::Guard || hero.act == Act::Aim || hero.act == Act::Reload || hero.Past(0.24f);
	bool used = false;

	if (in.mounted && want != Want::Element && want != Want::Heal && want != Want::Swap)
	{
		// From the saddle there is one cut: a wide one, on the side the foe is, that carries the horse's speed.
		if (want != Want::Light && want != Want::Heavy) { want = Want::None; return; }
		if (hero.act != Act::Free && !chain) { return; }
		const Move& from = w.light[hero.combo % 2];
		Move m = from;
		m.id = "ride_cut"; m.lunge = 0.f; m.total = 0.52f; m.chainAt = 0.36f; m.cancelAt = 0.34f; m.clip = hero.combo % 2 ? Clip::SlashL : Clip::SlashR;
		const float swift = (1.f + 0.5f * Smooth(500.f, 1900.f, in.pace)) * (1.f + Perk(PerkKind::SaddleEdge));
		m.strikes = {MakeArc(0.10f, 0.26f, hero.combo % 2 ? -85.f : 85.f, hero.combo % 2 ? 85.f : -85.f, 310.f * Mul(Stat::MountedReach), 26.f * swift, 20.f * swift, SF_None, 320.f)};
		// Stirrup Cut: on the beat of the hooves the blade goes over the rim of a shield instead of into it.
		if (want == Want::Light && onBeat && Has(Ability::StirrupCut)) { m.id = "stirrup_cut"; m.strikes[0].guard *= 1.4f; }
		HeroBegin(m, in, false, false);
		hero.combo = hero.combo + 1;
		want = Want::None;
		return;
	}
	if ((want == Want::Light || want == Want::Heavy) && (idle || chain || lightCancel) && RiposteStart(in)) { want = Want::None; return; }
	switch (want)
	{
	case Want::Element:
		if (!idle && !lightCancel && hero.act != Act::Charge) { return; }
		if (plunging) { return; }
		CastElement(in);
		used = true;
		break;
	case Want::Light:
		if (attacking && hero.finisherMove && hero.heavyMove && hero.t >= hero.mv->LastHit() && Has(Ability::Turnstile))
		{
			const int next = PickTarget(hero.pos, hero.yaw + 180.f, 520.f, lastHitFoe);
			if (next >= 0)
			{
				const int keep = lockId;
				lockId = next;
				used = HeroBegin(w.light[0], in, false, false, 1.3f);
				lockId = keep;
				hero.combo = 1;
				Emit(Ev::Art, hero.pos, {}, -1, next, 0.f, "Turnstile");
				break;
			}
		}
		if (!idle && !chain) { return; }
		if (hero.act == Act::Dodge && hero.custom.id[0] == 's' && Has(Ability::Crosswind))
		{
			Move m = w.light[1];
			m.id = "crosswind"; m.lunge = 40.f; m.total = 0.6f; m.chainAt = 0.42f; m.cancelAt = 0.36f; m.clip = Clip::Spin;
			m.strikes = {MakeArc(0.14f, 0.28f, -130.f, 130.f, std::max(w.light[0].strikes[0].shape == Shape::Shot ? 230.f : w.light[0].strikes[0].reach, 220.f) * 1.2f, 30.f, 16.f, SF_None)};
			used = HeroBegin(m, in, false, false);
			hero.combo = 2;
			break;
		}
		if (in.sprinting && Has(Ability::DrawCut) && hero.combo == 0)
		{
			Move m = w.light[0];
			m.id = "draw_cut"; m.lunge = 360.f; m.total = 0.56f; m.chainAt = 0.34f; m.cancelAt = 0.30f;
			m.strikes = {MakeArc(0.10f, 0.24f, 110.f, -90.f, 250.f, 32.f, 16.f, SF_None)};
			used = HeroBegin(m, in, false, false);
			hero.combo = 1;
			break;
		}
		if (hero.sinceParry < 0.5f && Has(Ability::ReturnStroke) && !in.airborne)
		{
			Move m = w.light[0];
			m.id = "return_stroke"; m.lunge = 160.f; m.total = 0.48f; m.chainAt = 0.28f; m.cancelAt = 0.26f; m.clip = Clip::Punch;
			m.strikes = {MakeThrust(0.07f, 0.16f, 190.f, 60.f, 34.f, 24.f, SF_None)};
			used = HeroBegin(m, in, false, false);
			hero.combo = 1;
			break;
		}
		{
			const int c = hero.combo % 3;
			if (c == 0) { chainHits = 0; cleanChain = true; }
			used = HeroBegin(w.light[c], in, false, c == 2);
			hero.combo = c + 1;
		}
		break;
	case Want::Heavy:
		if (!idle && !chain) { return; }
		if (in.airborne)
		{
			if (!Has(Ability::Rainfall)) { used = true; Emit(Ev::Deny, hero.pos, {}, 0, 0, 0.f, "needs Rainfall"); break; }
			plungePillar = staffPillarT < 3.f;
			HeroEnter(Act::Charge, 9.f);
			plunging = true;
			hero.push = {0.f, 0.f, 0.f};
			used = true;
			break;
		}
		if (hero.sinceDodge < 0.5f && in.heavyHeld && Has(Ability::LongMeasure))
		{
			Move m = w.heavy;
			m.id = "long_measure"; m.lunge = 420.f; m.clip = Clip::Thrust; m.total = 0.88f; m.chainAt = 0.74f; m.cancelAt = 0.88f;
			m.strikes = {MakeThrust(0.24f, 0.40f, 360.f, 44.f, w.heavy.strikes.back().damage * 1.1f, 26.f, SF_Heavy)};
			used = HeroBegin(m, in, true, false);
			break;
		}
		if ((hero.combo >= 2 && hero.comboT < 0.6f) || hero.flow > 0.f)
		{
			const int i = static_cast<int>(hero.Current());
			hero.flow = 0.f;
			float rate = 1.f / (ModValue(ModEffect::FasterHeavy, 1.f) * (1.f - Perk(PerkKind::QuickWind)));
			if (borrowed > 0.f) { rate *= 1.8f; borrowed = 0.f; }
			used = HeroBegin(hero.masteryDone[i] && hero.altFinisher[i] ? AltFinisher(hero.Current()) : w.finisher, in, true, true, 1.f, rate);
			hero.combo = 0;
			break;
		}
		HeroEnter(Act::Charge, 1.5f);
		chargeT = 0.f;
		if (const Fighter* f = Find(lockId)) { hero.yaw = DirYaw(f->pos - hero.pos); }
		used = true;
		break;
	case Want::Dodge:
		if (in.airborne) { used = true; break; }
		if (tumble == 1 && ((lastPincer < 0.6f && Has(Ability::Reprise) && echoHomeSafe) || (hero.act == Act::Guard && in.guardHeld && Has(Ability::SlipGuard)))) { tumble = 0; }     // those two answer the same key
		if (tumble > 0 && !hero.warping && !plunging && (idle || lightCancel || hero.act == Act::Charge || hero.act == Act::Heal || hero.act == Act::Dodge))
		{
			HeroRoll(in, hero.act == Act::Dodge);
			used = true;
			break;
		}
		if (tumble > 0 || !(idle || lightCancel || hero.act == Act::Charge || hero.act == Act::Heal) || (hero.act == Act::Dodge && !hero.loose) || plunging) { return; }
		if (lastPincer < 0.6f && Has(Ability::Reprise) && echoHomeSafe)
		{
			hero.warping = true; hero.warpFrom = hero.pos; hero.warpTo = echoHome; hero.warpT = 0.f; hero.warpSpan = 0.14f;
			hero.invuln = 0.2f;
			lastPincer = 9.f;
			HeroEnter(Act::Dodge, 0.24f);
			Emit(Ev::Rewind, hero.pos, echoHome - hero.pos, 0, 0, 0.f, "Reprise");
			used = true;
			break;
		}
		if (dodgeCool > 0.f) { return; }
		HeroDodge(in);
		dodgeCool = 0.62f * (1.f - Perk(PerkKind::QuickStep));
		used = true;
		break;
	case Want::Echo:
		if (!idle && !lightCancel) { return; }
		if (hero.charges < 1) { Emit(Ev::Deny, hero.pos, {}, 0, 0, 0.f, "no charge"); used = true; break; }
		Pincer(in);
		used = true;
		break;
	case Want::Awaken:
		if (!idle && !lightCancel) { return; }
		if (hero.awake > 0.f)
		{
			if (hero.Awake(Weapon::Refrain) && Has(Ability::FullChorus) && !cuts.empty()) { EndAwaken(true); }
			else if (hero.Awake(Weapon::OarOfNight) && tideSet && !tideUsed)
			{
				const float d = Dist(hero.pos, tide);
				tideUsed = true;
				hero.warping = true; hero.warpFrom = hero.pos; hero.warpTo = tide; hero.warpT = 0.f; hero.warpSpan = 0.22f;
				hero.invuln = 0.35f;
				Emit(Ev::Rewind, hero.pos, tide - hero.pos, 1, 0, d, "Return Tide");
				Move m = w.finisher;
				m.id = "return_tide"; m.lunge = 0.f; m.total = 0.8f; m.chainAt = 0.7f; m.cancelAt = 0.8f;
				m.strikes = {MakeArc(0.20f, 0.38f, 170.f, -170.f, 430.f, 74.f * ModValue(ModEffect::AwakenDamage, 1.f), 50.f, SF_Heavy | SF_Finisher, 460.f)};
				HeroBegin(m, in, true, true);
				rewindT = d >= 800.f ? 0.f : 9.f;
				for (Prop& p : props) { if (p.kind == PropKind::TideMark) { p.life = 0.05f; } }
			}
			else if (hero.Awake(Weapon::LedgerBow)) { ReedCall(); }
			else { FarB::Again(*this); }
			used = true;
			break;
		}
		if (hero.charges < Tune().maxCharges) { Emit(Ev::Deny, hero.pos, {}, 0, 0, 0.f, "needs three charges"); used = true; break; }
		StartAwaken();
		used = true;
		break;
	case Want::Swap:
		if (!idle && !lightCancel && !(attacking && hero.t >= hero.mv->LastHit())) { return; }
		if (hero.drawn) { DrawRanged(false); return; }
		if (hero.slots[0] == hero.slots[1]) { used = true; break; }
		EndAwaken(false);
		hero.active ^= 1;
		HeroEnter(Act::Free, 0.f);
		hero.combo = 0;
		Emit(Ev::Swap, hero.pos, {}, static_cast<int>(hero.Current()));
		used = true;
		break;
	case Want::Heal:
		if (!idle) { return; }
		if (hero.heals < 1) { Emit(Ev::Deny, hero.pos, {}, 0, 0, 0.f, "no healing left"); used = true; break; }
		HeroEnter(Act::Heal, 1.05f);
		hero.rate = 0.f;
		Emit(Ev::HealStart, hero.pos);
		used = true;
		break;
	case Want::Art:
		if (!idle && !lightCancel) { return; }
		if (wantArt >= 0 && wantArt < 4 && hero.arts[wantArt] >= 0) { CastArt(hero.arts[wantArt], in); }
		used = true;
		break;
	case Want::Sheathe:
		if (Has(Ability::QuietEnd) && cleanChain && chainHits >= 3 && hero.comboT < 1.2f && Find(lastHitFoe) && Find(lastHitFoe)->Alive())
		{
			Later l;
			l.t = 0.55f; l.hero = true; l.clean = true; l.target = lastHitFoe; l.pos = hero.pos; l.yaw = hero.yaw; l.serial = nextSerial++; l.tag = "quiet"; l.clip = Clip::SlashR;
			l.strike = MakeDisc(0.f, 0.f, 0.f, 200.f, 62.f, 40.f, SF_Heavy);
			later.push_back(l);
			chainHits = 0;
			hero.combo = 0;
			HeroEnter(Act::Sheathe, 0.45f);
		}
		used = true;
		break;
	default: used = true; break;
	}
	if (used) { want = Want::None; }
}

void Duel::HeroTick(float dt, const HeroInput& in)
{
	hero.comboT += dt; hero.sinceGuard += dt; hero.sinceParry += dt; hero.sinceDodge += dt; hero.sinceStep += dt; hero.sinceRoll += dt;
	sinceHeavyHit += dt; sinceEchoHit += dt; lastPincer += dt; prevParryT += dt; prismSwap += dt; staffPillarT += dt; rewindT += dt; brokeT += dt;
	hero.invuln = std::max(0.f, hero.invuln - dt); hero.clean = std::max(0.f, hero.clean - dt); hero.answer = std::max(0.f, hero.answer - dt);
	hero.parryT -= dt; slipT -= dt; borrowed -= dt; dodgeCool -= dt;
	hero.push = hero.push * std::exp(-(hero.act == Act::Dodge ? 3.2f : 7.f) * dt);
	in_yaw = in.aimYaw; in_pitch = in.aimPitch; aim_point = in.aimPoint;
	const float artRate = ModValue(ModEffect::ArtHaste, 1.f);
	for (float& c : hero.artCool) { c = std::max(0.f, c - dt * artRate); }
	for (float& c : hero.elementCool) { c = std::max(0.f, c - dt * Mul(Stat::ElementRecovery)); }
	hero.infuse = std::max(0.f, hero.infuse - dt); hero.glow = std::max(0.f, hero.glow - dt);
	const float shed = 1.f / (1.f - Perk(PerkKind::Temper));
	hero.dive = std::max(0.f, hero.dive - dt); hero.chill = std::max(0.f, hero.chill - dt * shed);
	if (hero.burn > 0.f)
	{
		// Fire wears her down but does not finish her. Water puts it out at once.
		hero.burn = hero.wading ? 0.f : std::max(0.f, hero.burn - dt * shed);
		if (hero.act != Act::Dead && !invincible) { hero.hp = std::max(1.f, hero.hp - 3.f * dt); }
	}
	if (hero.fear > 0 && (fearT -= dt * Mul(Stat::StatusRecovery) / (1.f - Perk(PerkKind::Nerve))) <= 0.f) { --hero.fear; fearT = 7.f; }
	if (hero.act == Act::Dead) { hero.vel = {}; hero.control = 0.f; return; }
	GearTick(dt, in);

	hero.guardDelay -= dt;
	if (hero.guardDelay <= 0.f && hero.act != Act::GuardBroken)
	{
		const float slow = hero.act == Act::Guard ? 0.35f : 1.f;
		GuardUp(Tune().guardRegen * Mul(Stat::GuardRegen) * slow * (1.f - 0.12f * static_cast<float>(hero.fear)) * dt);
	}
	AwakenTick(dt, in);

	// Defence is read straight from the held button so that it never waits behind a queued attack.
	const bool pressed = in.guardHeld && !wasGuard;
	wasGuard = in.guardHeld;
	guardWant = pressed ? Tune().inputBuffer : guardWant - dt;
	if (pressed && !in.traversing) { GuardPressed(); }
	const bool lightCancel = hero.act == Act::Attack && hero.mv && !hero.heavyMove && hero.t >= hero.mv->cancelAt;
	const bool halfDraw = hero.act == Act::Charge && !plunging && Has(Ability::HalfDraw);
	if (hero.act == Act::GuardBroken && pressed && Has(Ability::LastThread) && !lastThread)
	{
		lastThread = true;
		HeroEnter(Act::Dodge, 0.42f);
		hero.push = YawDir(hero.yaw) * -1500.f;
		hero.invuln = 0.4f;
		hero.guard = 25.f;
	}
	else if (in.guardHeld && !in.traversing && !in.airborne && (hero.act == Act::Free || lightCancel || halfDraw || hero.Past(0.26f)))
	{
		const bool fresh = guardWant > 0.f;
		HeroEnter(Act::Guard, 0.f);
		hero.parryT = std::max(fresh ? guardSpan : 0.f, hero.parryT);
		if (fresh) { hero.sinceGuard = 0.f; }
		guardWant = 0.f;
	}
	else if (hero.act == Act::Guard && !in.guardHeld) { HeroEnter(Act::Free, 0.f); }

	if (in.light) { want = Want::Light; wantT = Tune().inputBuffer; onBeat = in.beat; }
	if (in.heavy) { want = Want::Heavy; wantT = Tune().inputBuffer; if (hero.act == Act::Pincer && counterAt < 0.f) { counterAt = hero.t; } }
	if (in.dodge || in.roll)
	{
		want = Want::Dodge; wantT = Tune().inputBuffer;
		// The same key again, before the step has run out or while the next one is not ready, is a roll. So it is out of a sprint.
		tumble = in.roll ? 2 : in.sprinting || hero.sinceStep < Tune().rollPress || dodgeCool > Tune().inputBuffer ? 1 : 0;
	}
	if (in.echo) { want = Want::Echo; wantT = Tune().inputBuffer; }
	if (in.awaken) { want = Want::Awaken; wantT = Tune().inputBuffer; }
	if (in.swap) { want = Want::Swap; wantT = Tune().inputBuffer; }
	if (in.sheathe) { want = Want::Sheathe; wantT = Tune().inputBuffer; }
	if (in.cast)
	{
		const int n = static_cast<int>(hero.element);
		if (hero.elementCool[n] > Tune().inputBuffer) { Emit(Ev::Deny, hero.pos, {}, n, 0, hero.elementCool[n], "element"); }
		else { want = Want::Element; wantT = Tune().inputBuffer; wantOther = in.castOther; }
	}
	if (in.art >= 0) { want = Want::Art; wantArt = in.art; wantT = Tune().inputBuffer; }
	if (in.heal)
	{
		if (hero.act == Act::Heal && Has(Ability::SteadyHand) && hero.t > 0.25f && hero.t < 0.50f) { hero.rate = 1.f; }
		else { want = Want::Heal; wantT = Tune().inputBuffer; }
	}
	lightHold = in.lightHeld ? lightHold + dt : 0.f;
	if (in.slay && (hero.act == Act::Free || hero.act == Act::Guard || Chained())) { SlayStart(in); }
	HeroStart(in);
	// A cut that was asked for during a roll waits until his feet are down.
	const bool waits = hero.act == Act::Roll && (want == Want::Light || want == Want::Heavy);
	if (want != Want::None && !waits && (wantT -= dt) <= 0.f) { want = Want::None; }

	hero.vel = {};
	hero.control = 0.f;
	const float t0 = hero.t;
	hero.t += dt * (hero.act == Act::Attack ? (signWait ? 0.f : hero.rate) : hero.act == Act::Heal && gear ? 1.f / gear->HealTime() : 1.f);
	switch (hero.act)
	{
	case Act::Slay: SlayTick(dt, in); break;
	case Act::Free:
		hero.control = 1.f;
		if (hero.comboT > 0.55f) { hero.combo = 0; }
		if (lockId >= 0 && !in.sprinting && !in.traversing) { hero.yaw = DirYaw(HeroTarget() - hero.pos); }
		break;
	case Act::Guard:
		hero.control = 0.45f;
		hero.yaw += Clamp(Wrap180(DirYaw(HeroTarget() - hero.pos) - hero.yaw), -540.f * dt, 540.f * dt);
		break;
	case Act::Attack:
	{
		const Move& m = *hero.mv;
		hero.comboT = 0.f;
		const float last = std::max(m.LastHit(), 0.05f);
		if (hero.t < last)
		{
			float speed = m.lunge / last * hero.rate;
			const Fighter* f = Find(hero.riposte >= 0 ? hero.riposte : lockId);
			if (hero.riposte >= 0 && !hero.paid) { hero.invuln = std::max(hero.invuln, 0.05f); }     // nothing touches him until it has landed
			if (!f || !f->Alive()) { f = Find(PickTarget(hero.pos, hero.yaw, 500.f)); }
			if (f && speed > 0.f && Dist2D(f->pos, hero.pos) < f->radius + hero.radius + 55.f) { speed = 0.f; }
			if (f && hero.t < m.FirstHit() && delta.aim < 0) { hero.yaw += Clamp(Wrap180(DirYaw(f->pos - hero.pos) - hero.yaw), -420.f * dt, 420.f * dt); }
			hero.vel = YawDir(hero.yaw) * speed;
		}
		HeroStrikes(t0, hero.t);
		if (!hero.mv || hero.act != Act::Attack) { break; }

		const float lastHit = hero.mv->LastHit();
		if (t0 < lastHit && hero.t >= lastHit)
		{
			// The cut is complete. Transformations hang off this one moment.
			const int kind = hero.heavyMove ? (hero.finisherMove ? 4 : 3) : std::max(0, hero.combo - 1) % 3;
			if (hero.awake > 0.f) { cuts.push_back({hero.Current(), kind}); if (cuts.size() > 3) { cuts.erase(cuts.begin()); } }
			const Vec3 fwd = YawDir(hero.yaw);
			FarB::Cut(*this, in);
			if (hero.Awake(Weapon::Refrain) && !hero.heavyMove && hero.finisherMove)
			{
				Later l;
				l.t = 0.24f; l.hero = true; l.echo = true; l.target = lockId; l.pos = hero.pos; l.yaw = hero.yaw; l.strike = hero.mv->strikes.back();
				l.clip = hero.mv->clip; l.serial = nextSerial++; l.tag = "second_voice";
				later.push_back(l);
				Emit(Ev::EchoSpawn, hero.pos, fwd, lockId, 0, 0.24f);
			}
			if (hero.Awake(Weapon::RegentSwords))
			{
				for (int k = 0; k < 4; ++k)
				{
					Later l;
					l.t = 0.10f + 0.08f * static_cast<float>(k); l.hero = true; l.echo = true; l.target = lockId; l.pos = hero.pos;
					l.yaw = hero.yaw; l.strike = MakeArc(0.f, 0.f, 70.f, -70.f, 300.f, 9.f * ModValue(ModEffect::AwakenDamage, 1.f), 5.f, SF_None, 40.f);
					l.clip = k % 2 ? Clip::SlashL : Clip::SlashR; l.serial = nextSerial++; l.tag = "sixfold";
					later.push_back(l);
				}
			}
			if (hero.Awake(Weapon::TollGlaive) && (hero.heavyMove || hero.finisherMove))
			{
				Shot s;
				s.id = nextId++; s.hero = true; s.wave = true; s.pos = hero.pos + fwd * 120.f; s.vel = fwd * 1250.f; s.life = 0.95f; s.pierce = 99;
				s.radius = 105.f * ModValue(ModEffect::WideWave, 1.f); s.damage = hero.heavyMove ? 34.f : 24.f; s.guard = 26.f; s.serial = nextSerial++; s.push = 340.f;
				shots.push_back(s);
				Emit(Ev::Wave, s.pos, fwd);
			}
			if (hero.Awake(Weapon::SpindleKnives))
			{
				const int id = AddProp(PropKind::WireAnchor, hero.pos + fwd * 60.f, 10.f, 60.f, 1.f, hero.awake, wireLast > 0 ? wireLast : 0);
				wireLast = id;
			}
			if (hero.Awake(Weapon::DustFans) && !hero.heavyMove)
			{
				Strike s;
				s.shape = Shape::Shot; s.shots = hero.finisherMove ? 3 : 1; s.spread = 12.f; s.speed = 2300.f; s.damage = 17.f; s.guard = 8.f; s.reach = 1500.f;
				Fire(s, hero.pos + Vec3(0.f, 0.f, 110.f), hero.yaw, 0.f, true, 0, nextSerial++, false, 1.f);
			}
			if (hero.Awake(Weapon::BriarSpear) && hero.heavyMove)
			{
				HeroEnter(Act::Rush, 1.15f);
				hero.serial = nextSerial++;
				trialCount = 0;
				break;
			}
			if (hero.Awake(Weapon::AnchorAxe) && hero.heavyMove)
			{
				Fighter* f = Find(lockId);
				if (!f || !f->Alive()) { f = Find(PickTarget(hero.pos, hero.yaw, 1500.f)); }
				if (f && Dist2D(f->pos, hero.pos) < 1500.f)
				{
					Emit(Ev::Chain, hero.pos, f->pos, f->id, f->light ? 1 : 0);
					const Vec3 dir = Norm(Flat(f->pos - hero.pos));
					if (f->light)
					{
						FoeEnter(*f, Act::Reel, 1.1f);
						f->push = dir * -std::min(Dist2D(f->pos, hero.pos) * 6.5f, 5200.f);
					}
					else
					{
						hero.warping = true; hero.warpFrom = hero.pos; hero.warpT = 0.f; hero.warpSpan = 0.26f;
						hero.warpTo = f->pos - dir * (f->radius + hero.radius + 70.f);
						staffPillarT = 0.f;
					}
				}
			}
			if (hero.Awake(Weapon::CinderMaul) && hero.heavyMove && hero.stored > 5.f)
			{
				Later l;
				l.t = 0.65f; l.hero = true; l.pos = hero.pos + fwd * 180.f; l.yaw = hero.yaw; l.serial = nextSerial++; l.tag = "eruption";
				l.strike = MakeDisc(0.f, 0.f, 0.f, 330.f, (24.f + hero.stored * 1.1f) * ModValue(ModEffect::AwakenDamage, 1.f), 40.f + hero.stored * 0.4f, SF_Heavy, 500.f);
				later.push_back(l);
				TrialMark(Weapon::CinderMaul, static_cast<int>(hero.stored));
				hero.stored = 0.f;
			}
			if (hero.Awake(Weapon::ShardRapier) && hero.heavyMove)
			{
				for (Prop& p : props)
				{
					if (p.id != prismDecoy || !p.alive) { continue; }
					const Vec3 here = hero.pos;
					hero.warping = true; hero.warpFrom = here; hero.warpTo = p.pos; hero.warpT = 0.f; hero.warpSpan = 0.08f;
					p.pos = here;
					hero.invuln = std::max(hero.invuln, 0.2f);
					prismSwap = 0.f;
					Emit(Ev::DecoySwap, here, hero.warpTo - here);
					prismDecoy = -1;
				}
			}
			if (hero.Awake(Weapon::MasonStaff) && hero.heavyMove)
			{
				AddProp(PropKind::Pillar, hero.pos + fwd * 190.f, 75.f, 260.f, 3.f, 7.f);
				staffPillarT = 0.f;
				Emit(Ev::Wave, hero.pos + fwd * 190.f, {}, 1);
			}
			ReedCut(fwd);
			if (hero.heavyMove && hero.finisherMove && finisherLanded)
			{
				cleanEnds += cleanChain ? 1 : 0;
				GuardUp(ModValue(ModEffect::GuardOnFinisher, 0.f));
				if (rewindT < 1.2f) { TrialMark(Weapon::OarOfNight, 1); rewindT = 9.f; }
			}
			if (hero.Current() == Weapon::TollGlaive && hero.heavyMove && finisherLanded && brokeT > 1.f) { GuardUp(ModValue(ModEffect::GuardOnCleanSweep, 0.f)); }
			if (!hero.heavyMove && hero.combo == 3 && chainHits >= 3 && Has(Ability::ClearMind) && hero.fear > 0) { --hero.fear; }
			if (hero.furrow) { hero.furrow = false; Wave(hero.pos + fwd * 120.f, fwd, 26.f, 22.f, 90.f, true); }
			SignRun::Cut(*this, in);
			if (hero.heavyMove && hero.t >= lastHit) { hero.combo = 0; }
		}
		if (hero.act == Act::Attack && hero.combo == 2 && !hero.heavyMove && Has(Ability::RisingEdge) && lightHold > 0.24f && hero.t >= hero.mv->chainAt)
		{
			Move up = GetWeapon(hero.Current()).light[1];
			up.id = "rising_edge"; up.clip = Clip::SlashUp; up.total = 0.62f; up.chainAt = 0.40f; up.cancelAt = 0.36f; up.lunge = 90.f;
			up.strikes = {MakeArc(0.12f, 0.24f, 35.f, -35.f, 230.f, 24.f, 18.f, SF_Launch, 40.f)};
			HeroBegin(up, in, false, false);
			hero.combo = 1;
			lightHold = 0.f;
			break;
		}
		if (hero.mv && hero.t >= hero.mv->total) { HeroEnter(Act::Free, 0.f); }
		break;
	}
	case Act::Charge:
		if (plunging)
		{
			hero.push.z = -2400.f;
			if (!in.airborne || in.landing)
			{
				const Move m = GetWeapon(hero.Current()).plunge;
				const float power = 1.f + Clamp01(-in.fallSpeed / 2600.f) * 0.6f;
				hero.push = {};
				HeroBegin(m, in, true, true, power);
				plunging = true;
			}
			break;
		}
		chargeT += dt;
		hero.control = 0.2f;
		if (lockId >= 0) { hero.yaw += Clamp(Wrap180(DirYaw(HeroTarget() - hero.pos) - hero.yaw), -360.f * dt, 360.f * dt); }
		if (chargeT >= 0.70f && chargeT - dt < 0.70f) { Emit(Ev::Art, hero.pos, {}, -1, 0, 0.f, "flash"); }
		if (!in.heavyHeld || chargeT > 1.4f)
		{
			const bool flash = chargeT >= 0.70f && chargeT <= 0.90f;
			float power = 1.f + 0.8f * Smooth(0.15f, 0.9f, chargeT);
			float rate = (1.f + Smooth(0.f, 0.5f, chargeT) * 0.5f) / (ModValue(ModEffect::FasterHeavy, 1.f) * (1.f - Perk(PerkKind::QuickWind)));
			if (borrowed > 0.f) { rate *= 1.8f; borrowed = 0.f; }
			signFlash = flash;
			HeroBegin(GetWeapon(hero.Current()).heavy, in, true, false, power, rate);
			hero.furrow = chargeT >= 0.88f && Can(PerkKind::GroundWave);
			if (flash && Has(Ability::LastWord)) { hero.custom.id = "last_word"; hero.power *= 1.2f; }
		}
		break;
	case Act::Roll: RollTick(dt); break;
	case Act::Dodge: if (hero.t >= hero.hold) { HeroEnter(Act::Free, 0.f); } hero.control = 0.25f; break;
	case Act::Heal:
		hero.control = hero.rate > 0.f ? 0.65f : Perk(PerkKind::WalkingDose);
		if (t0 < 0.70f && hero.t >= 0.70f)
		{
			const float had = hero.hp;
			--hero.heals;
			HealUp(Tune().healAmount * Mul(Stat::Healing) * (1.f + Perk(PerkKind::StrongHerb)) * (Two(ArmorSet::Hachisu) ? 1.25f : 1.f));
			if (Can(PerkKind::CleanWater)) { hero.burn = hero.chill = hero.snare = 0.f; hero.fear = 0; GuardUp(hero.MaxGuard(*book)); }
			Emit(Ev::HealDone, hero.pos, {}, hero.heals, 0, hero.hp - had);
		}
		if (hero.t >= hero.hold) { HeroEnter(Act::Free, 0.f); }
		break;
	case Act::Pincer:
	{
		Fighter* f = Find(pincerTarget);
		const float T = Tune().pincerTime;
		if (f && f->Alive()) { hero.yaw = DirYaw(f->pos - hero.pos); }
		if (pincerHeld == 1)
		{
			pincerLate += dt;
			if (!in.echoHeld || pincerLate >= Tune().blueShiftMax) { pincerHeld = 2; pincerLate = std::max(pincerLate, T); }
		}
		const bool heroLands = t0 < T && hero.t >= T;
		bool echoLands = heroLands && pincerHeld == 0;
		if (pincerHeld == 2) { echoLands = hero.t >= pincerLate; if (echoLands) { pincerHeld = 3; } }
		int landed = 0;
		const uint32_t dash = hero.serial;
		if (heroLands && f && f->Alive())
		{
			const bool air = in.airborne;
			if (HurtFoe(*f, MakeDisc(0.f, 0.f, 0.f, 200.f, 26.f, 16.f, SF_None, 0.f), hero.pos, hero.serial, 0, false, air ? 1.3f : 1.f, 1.f)) { ++landed; pincerFirst = true; }
			else { pincerFirst = false; }
			lastHitFoe = f->id;
			Emit(Ev::Swing, hero.pos, YawDir(hero.yaw), static_cast<int>(Clip::SlashR), 0, 0.f, "pincer");
			SignRun::Pincer(*this, 1, f, nullptr);
		}
		if (echoLands)
		{
			// Split Beat sends the stored cut at a second foe near the line of sight.
			Fighter* g = f;
			if (Has(Ability::SplitBeat))
			{
				const int other = PickTarget(echoHome, in.aimYaw, 700.f * Mul(Stat::EchoReach), pincerTarget);
				if (Fighter* o = Find(other)) { if (std::fabs(Wrap180(DirYaw(o->pos - echoHome) - in.aimYaw)) < 40.f) { g = o; } }
			}
			Strike stored = MakeDisc(0.f, 0.f, 0.f, 200.f, 28.f, 18.f, SF_None, 0.f);
			SignRun::Pincer(*this, 2, g, &stored);
			if (g && g->Alive())
			{
				Emit(Ev::EchoHit, g->pos, Norm(g->pos - echoHome), g->id);
				if (HurtFoe(*g, stored, echoHome, nextSerial++, 0, true, 1.f, 1.f))
				{
					++landed;
					if (g == f && pincerFirst)
					{
						if (Has(Ability::Aftertone)) { GuardUp(16.f); }
						TrialMark(Weapon::Refrain, ++pincerRun);
					}
				}
			}
			lastPincer = 0.f;
		}
		if (hero.serial != dash) { break; }
		// Counterpoint: a heavy cut on the beat of the echo. The first press counts, so hammering the key does not find it.
		if (Has(Ability::Counterpoint) && std::fabs(hero.t - counterAt) < 0.18f && echoHitFoe == pincerTarget && sinceEchoHit < 0.12f && f && f->Alive())
		{
			counterAt = 99.f; want = Want::None;
			Emit(Ev::Swing, hero.pos, YawDir(hero.yaw), static_cast<int>(Clip::HeavyDown), 0, 0.f, "pincer");
			(void)HurtFoe(*f, MakeDisc(0.f, 0.f, 0.f, 200.f, 14.f, 16.f, SF_Heavy, 0.f), hero.pos, nextSerial++, 0, false, 1.f, 1.f);
			if (hero.serial != dash) { break; }
		}
		if (hero.t >= hero.hold && pincerHeld != 1 && pincerHeld != 2) { HeroEnter(Act::Free, 0.f); hero.combo = 0; lastPincer = 0.f; }
		if (hero.t > T + 1.4f) { HeroEnter(Act::Free, 0.f); }
		break;
	}
	case Act::Aim: case Act::Reload: AimTick(dt, in); break;
	case Act::Rush:
		hero.vel = YawDir(hero.yaw) * 1150.f;
		if (hero.t >= hero.hold) { HeroEnter(Act::Free, 0.f); }
		break;
	default:
		if (hero.t >= hero.hold) { HeroEnter(Act::Free, 0.f); }
		break;
	}
	if (hero.warping)
	{
		hero.warpT += dt;
		if (hero.warpT >= hero.warpSpan) { hero.warping = false; hero.warpArc = 0.f; }
	}
}

void Duel::HurtHero(const Strike& s, const Vec3& from, Fighter* by, Shot* shot)
{
	if (hero.act == Act::Dead || invincible) { return; }
	const bool unblock = (s.flags & SF_Unblockable) != 0;
	const Vec3 dir = Norm(Flat(hero.pos - from));
	if (hero.invuln > 0.f) { Slipped(s, dir, by, shot); return; }
	const bool facing = std::fabs(Wrap180(DirYaw(from - hero.pos) - hero.yaw)) < 105.f || Can(PerkKind::Turtle);
	const bool guarding = (hero.act == Act::Guard || signGuard > 0.f) && facing;
	// What he can see in front of the camera he can turn, even when he stands with his side to it.
	const bool turning = hero.parryT > 0.f && (signGuard > 0.f || MayTurn()) && (facing || std::fabs(Wrap180(DirYaw(from - hero.pos) - in_yaw)) < 75.f);
	Fighter* const sender = by;

	if (turning && !unblock)
	{
		if (hero.act == Act::Attack || hero.act == Act::Charge)
		{
			// His own swing gives way to it.
			hero.yaw = DirYaw(from - hero.pos);
			HeroEnter(wasGuard ? Act::Guard : Act::Free, 0.f);
		}
		hero.sinceParry = 0.f;
		hero.guard = std::max(hero.guard, 0.f);
		GuardUp(hero.MaxGuard(*book) * 0.40f + Perk(PerkKind::SteadyHeart));
		GainCharge(1);
		++parryRow;
		if (++parryCount % 3 == 0) { GainCharge(ModValue(ModEffect::ParryCharge, 0.f) > 0.f ? 1 : 0); }
		hero.parryT = std::max(hero.parryT, 0.08f); // two arms of one volley can arrive together
		hitStop = std::max(hitStop, Tune().hitStopParry);
		Emit(Ev::Parry, Mix(hero.pos, from, 0.4f) + Vec3(0.f, 0.f, 120.f), dir, by ? by->id : -1, hero.charges);
		if (Has(Ability::SecondBreath) && !secondBreath && hero.hp < hero.MaxHp(*book) * 0.3f) { secondBreath = true; HealUp(16.f * Mul(Stat::Healing)); Emit(Ev::HealDone, hero.pos, {}, hero.heals, 1); }
		if ((s.flags & SF_Heavy) && Has(Ability::BorrowedForce)) { borrowed = 3.f; }
		if (hero.Awake(Weapon::CinderMaul)) { hero.stored = std::min(hero.stored + s.damage * 1.5f, 160.f); }
		FarB::Parry(*this, by, from, shot);
		if ((s.flags & SF_Heavy) && Four(ArmorSet::Kilnplate)) { hero.infuse = std::max(hero.infuse, 4.f); hero.infused = Element::Fire; Emit(Ev::Burn, hero.pos + Vec3(0.f, 0.f, 130.f), {}, -1); }
		const bool turned = Charged(shot);
		if (by && !shot && Four(ArmorSet::ReefGuard) && (raining || hero.wading)) { by->chill = std::max(by->chill, by->IsBoss() ? 2.f : 4.f); }
		GearParry(s, by, shot);
		if (shot)
		{
			if (turned) { }
			else if (Has(Ability::Interception) && !shot->spirit)
			{
				shot->hero = true; shot->vel = -shot->vel * 1.35f; shot->damage *= 2.2f; shot->life = 3.f; shot->serial = nextSerial++;
				Emit(Ev::Deflect, shot->pos, Norm(shot->vel));
			}
			else { shot->life = 0.f; }
			by = nullptr;
		}
		if (by && by->Alive())
		{
			by->sinceParried = 0.f;
			const bool other = lastParried >= 0 && lastParried != by->id && prevParryT < 4.f;
			lastParried = by->id;
			prevParryT = 0.f;
			by->guard -= (by->IsBoss() ? 26.f : 45.f) * Mul(Stat::GuardDamage) * Shock(*by);
			if (boss.Active() && by->id == boss.fighter && boss.id == Boss::PorcelainRegent) { RegentArm(parryArm, 0.34f, *by); }
			if ((s.flags & SF_Thrust) && Len2D(input_move) > 0.4f && Has(Ability::Redirection) && by->height < 270.f)
			{
				by->yaw = DirYaw(by->pos - hero.pos);
				FoeEnter(*by, Act::Reel, 1.3f);
			}
			else if (by->guard <= 0.f)
			{
				by->guard = 0.f;
				FoeEnter(*by, by->IsBoss() ? Act::Exposed : Act::GuardBroken, by->IsBoss() ? 2.8f : 1.6f);
				Emit(Ev::GuardBreak, by->pos, dir, by->id);
				Broke(*by);
			}
			else if (!by->IsBoss() && !by->elite) { FoeEnter(*by, Act::Reel, 0.85f); }
			else if (by->mv && by->t >= by->mv->strikes.back().t0) { FoeEnter(*by, Act::Reel, 0.55f); }
			if (other && Has(Ability::BellMetal))
			{
				for (Fighter& f : foes)
				{
					if (f.Alive() && !f.IsBoss() && Dist(f.pos, hero.pos) < 520.f) { FoeEnter(f, Act::Stagger, 1.1f); }
				}
				Emit(Ev::Wave, hero.pos, {}, 2);
			}
			StandOpen(*by);
		}
		if (parryRow >= 3 && Has(Ability::StillWater))
		{
			parryRow = 0;
			Shot w;
			w.id = nextId++; w.hero = true; w.wave = true; w.pos = hero.pos + YawDir(hero.yaw) * 90.f; w.vel = YawDir(hero.yaw) * 1100.f; w.life = 0.8f; w.pierce = 99;
			w.radius = 130.f; w.damage = 18.f; w.guard = 90.f; w.serial = nextSerial++; w.push = 260.f;
			newShots.push_back(w);
			Emit(Ev::Wave, w.pos, w.vel);
		}
		SignRun::Parry(*this, s, dir, sender, shot);
		return;
	}
	parryRow = 0;
	cleanChain = false;
	if (guarding && !unblock)
	{
		if (FarB::Block(*this, s, shot)) { return; }
		Strike blow = s;
		if (SignRun::Block(*this, blow, dir, by, shot)) { return; }
		if (resonant && hero.awake > 0.f && !(s.flags & SF_Heavy))
		{
			resonant = false;
			Emit(Ev::EchoSpawn, hero.pos + YawDir(hero.yaw) * 70.f, YawDir(hero.yaw), -1);
			Emit(Ev::Block, hero.pos, dir, by ? by->id : -1);
			return;
		}
		hero.guard -= GuardCost(blow.guard, shot != nullptr) * BesideHurt();
		++blocks;
		hero.guardDelay = Tune().guardRegenDelay * (1.f - Perk(PerkKind::BackOnGuard));
		if (hero.Awake(Weapon::CinderMaul) || hero.Current() == Weapon::CinderMaul) { hero.stored = std::min(hero.stored + s.damage * 1.5f, 160.f); }
		if (shot) { shot->life = 0.f; }
		const bool rooted = Has(Ability::IronRoot) && Len2D(input_move) < 0.1f && !(s.flags & SF_Heavy);
		if (!rooted) { hero.push = dir * blow.push * 1.6f * (1.f - Perk(PerkKind::Footing)) * (Two(ArmorSet::FaultIron) ? 0.55f : 1.f); }
		if (hero.guard <= 0.f)
		{
			hero.guard = 0.f;
			brokeT = 0.f;
			HeroEnter(Act::GuardBroken, Tune().guardBreakStagger * (1.f - Perk(PerkKind::Unshaken)) / Mul(Stat::PoiseRecovery));
			Emit(Ev::GuardBreak, hero.pos, dir, 0);
			if (const float wide = Perk(PerkKind::LastPlate); wide > 0.f)
			{
				for (Fighter& f : foes) { if (f.Alive() && f.act != Act::Dormant && Dist(f.pos, hero.pos) < wide + f.radius) { Shock(f, 0.9f, 20.f); if (!f.IsBoss() && !f.giant) { f.push = Norm(Flat(f.pos - hero.pos)) * 900.f; } } }
				Emit(Ev::Wave, hero.pos, {}, 2);
			}
		}
		else { Emit(Ev::Block, hero.pos + Vec3(0.f, 0.f, 120.f), dir, by ? by->id : -1, 0, blow.guard); }
		return;
	}
	if (saddled && CatchFlank(s, from, by, shot)) { return; }

	float dmg = s.damage;
	if (gear) { dmg *= 1.f - gear->Protection(); }
	if ((s.flags & SF_Fire) && Two(ArmorSet::Kilnplate)) { dmg *= 0.6f; }
	if (s.flags & (SF_Fire | SF_Frost | SF_Spirit | SF_Chant)) { dmg *= 1.f - Perk(PerkKind::Warded); }
	if (s.flags & SF_Heavy) { dmg *= 1.f - Perk(PerkKind::ThickHide); }
	if (scorching && (s.flags & (SF_Fire | SF_Chant)))
	{
		// Riverglass still wet from the water puts the first one out.
		if (hero.damp > 0.f) { hero.damp = 0.f; }
		else { hero.burn = std::max(hero.burn, Two(ArmorSet::Kilnplate) ? 1.5f : 3.f); }
	}
	if (shot ? shot->tether : by && by->mv && (std::string_view(by->mv->id) == "widow_net" || std::string_view(by->mv->id) == "antler_roots")) { Snare(2.4f); }
	if (freezing && by && !(s.flags & SF_Fire)) { hero.chill = std::max(hero.chill, Two(ArmorSet::Snowmantle) ? 1.f : 2.6f); }
	if (hero.act == Act::GuardBroken) { dmg *= 1.2f; }
	if (hero.awake > 0.f) { dmg *= 0.85f; }
	if (hero.act == Act::Reload) { dmg /= std::max(hero.mods.guard, 0.1f); }
	hero.hp -= dmg;
	for (Fighter& f : foes) { f.opened = 0.f; }     // the moment is gone
	SignRun::Broken(*this);
	pincerRun = 0; fullRow = 0;
	brokeT = 0.f;
	if (shot) { shot->life = 0.f; }
	if (s.flags & SF_Fear) { hero.fear = std::min(hero.fear + 1, 5); fearT = 7.f; Emit(Ev::Fear, hero.pos, {}, hero.fear); }
	hero.push = dir * s.push * 2.2f * (gear ? gear->Poise() : 1.f) * (1.f - Perk(PerkKind::Footing)) * (Two(ArmorSet::FaultIron) ? 0.55f : 1.f);
	hitStop = std::max(hitStop, Tune().hitStopLight);
	if (hero.hp <= 0.f && Has(Ability::LastCrossing) && !hero.lastCrossingUsed)
	{
		hero.lastCrossingUsed = true;
		hero.hp = 1.f;
		hero.invuln = 1.2f;
		Emit(Ev::LastCrossing, hero.pos);
	}
	Emit(Ev::HeroHit, hero.pos + Vec3(0.f, 0.f, 110.f), dir, by ? by->id : -1, 0, dmg);
	if (hero.hp <= 0.f)
	{
		hero.hp = 0.f;
		EndAwaken(false);
		HeroEnter(Act::Dead, 0.f);
		SignRun::Forget(*this, false);
		Emit(Ev::HeroDown, hero.pos, dir);
		return;
	}
	const bool braced = hero.act == Act::Reload && hero.mods.guard >= 1.5f && !(s.flags & SF_Heavy);
	if (hero.act != Act::Awaken && hero.act != Act::Rush && !braced && !Unmoved(s)) { HeroEnter(Act::Stagger, ((s.flags & SF_Heavy) ? 0.55f : 0.34f) * (1.f - Perk(PerkKind::Unshaken)) / Mul(Stat::PoiseRecovery)); hero.combo = 0; }
	hero.invuln = std::max(hero.invuln, 0.32f - late);     // from when the blow came, or the next one of a row would find him still safe
}
} // namespace ab
