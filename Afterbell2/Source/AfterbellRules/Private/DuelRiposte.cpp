#include "ab/Duel.h"
#include "SignRun.h"

// The riposte: whoever has been parried stands open for a moment, and one blow answers it.
namespace ab
{
namespace
{
constexpr float kEasier = 0.30f;       // with the wider parry of the settings the moment lasts this much longer
constexpr float kWorth = 0.305f;       // seconds of quick cuts
constexpr float kStand = 45.f;         // the gap he leaves between himself and the foe

/** What a weapon does best in one committed blow: go in with the point, come down, or sweep. */
Clip Manner(const WeaponDef& w)
{
	bool point = w.finisher.clip == Clip::Thrust || w.heavy.clip == Clip::Thrust, falls = false;
	for (const Move& m : w.light) { point = point || m.clip == Clip::Thrust || m.clip == Clip::Punch; }
	for (const Move* m : {&w.heavy, &w.finisher, &w.light[2]}) { falls = falls || m->clip == Clip::HeavyDown || m->clip == Clip::Overhead || m->clip == Clip::SlashDown; }
	return point ? Clip::Thrust : falls ? Clip::HeavyDown : Clip::SlashR;
}
bool Strong(const Fighter& f) { return f.IsBoss() || f.elite || f.giant; }
} // namespace

float Duel::OpenSpan(const Fighter& f) const { return (Strong(f) ? Tune().openBossTime : Tune().openTime) + (Tune().parryExtra > 0.f ? kEasier : 0.f); }

/** His own blow has been turned. A guardian ends the row of blows he has begun, because his fight hangs on it. Everybody else is out of it, unless something is coming that no blade can stop. */
void Duel::StandOpen(Fighter& f)
{
	if (!f.Alive() || f.kind == Foe::Copy || f.kind == Foe::Singer) { return; }
	f.opened = OpenSpan(f);
	if (f.act == Act::Reel || f.Open()) { f.hold = std::max(f.hold, f.t + f.opened); return; }
	if (f.IsBoss() || f.act != Act::Attack || !f.mv) { return; }
	for (const Strike& s : f.mv->strikes) { if (s.t0 > f.t && (s.flags & SF_Unblockable)) { return; } }
	FoeEnter(f, Act::Reel, f.opened);
}

/** Whoever a riposte would go to, for the eye. Whether the way is free is asked when he goes. */
const Fighter* Duel::OpenFoe() const
{
	const Fighter* best = nullptr;
	if (IsRanged(hero.Current()) || hero.act == Act::Dead || saddled) { return best; }
	for (const Fighter& f : foes)
	{
		if (f.opened <= 0.f || !f.Alive() || Dist2D(f.pos, hero.pos) - f.radius > Tune().riposteReach) { continue; }
		if (!best || f.sinceParried < best->sinceParried) { best = &f; }
	}
	return best;
}

/** Where he would stand to strike this foe. False when a wall, a drop, or somebody's raised cover is in between. */
bool Duel::Lunge(const Fighter& f, Vec3& stand) const
{
	const float gap = Dist2D(f.pos, hero.pos), way = gap - f.radius - hero.radius - kStand;
	if (gap - f.radius > Tune().riposteReach || std::fabs(f.pos.z - hero.pos.z) > 170.f) { return false; }
	if (!Clear(hero.pos + Vec3(0.f, 0.f, 110.f), f.pos + Vec3(0.f, 0.f, std::min(110.f, f.height * 0.5f)))) { return false; }
	stand = hero.pos;
	if (way < 12.f) { return true; }
	const Vec3 to = Norm(Flat(f.pos - hero.pos));
	const int n = std::clamp(static_cast<int>(way / 25.f) + 1, 1, 40);
	for (int i = 1; i <= n; ++i)
	{
		Vec3 p = hero.pos + to * (way * static_cast<float>(i) / static_cast<float>(n));
		const float floor = probe ? probe->Ground(Vec3(p.x, p.y, stand.z + 110.f), 330.f) : stand.z;
		if (std::fabs(floor - stand.z) > 60.f) { return false; }
		p.z = floor;
		if (probe && !probe->Free(p + Vec3(0.f, 0.f, 24.f), 26.f, 130.f)) { return false; }
		if (!Clear(stand + Vec3(0.f, 0.f, 90.f), p + Vec3(0.f, 0.f, 90.f))) { return false; }
		if (boss.Active() && Dist2D(p, boss.centre) > boss.radius) { return false; }
		stand = p;
	}
	return true;
}

/** What the weapon does with its quick cuts in a moment: the measure of its riposte. By the first cut alone, a dagger's would be half of a hammer's. */
void Duel::Worth(const WeaponDef& w, float& damage, float& guard)
{
	float span = 0.f;
	damage = guard = 0.f;
	for (const Move& cut : w.light)
	{
		span += cut.chainAt;
		for (const Strike& s : cut.strikes) { const float times = s.shape == Shape::Shot ? static_cast<float>(std::max(s.shots, 1)) : 1.f; damage += s.damage * times; guard += s.guard * times; }
	}
	damage *= kWorth / std::max(span, 0.3f); guard *= kWorth / std::max(span, 0.3f);
}

/** Light or heavy, it is the same blow. It goes to the one he parried last, wherever he looks. */
bool Duel::RiposteStart(const HeroInput& in)
{
	if (in.airborne || in.mounted || hero.warping || IsRanged(hero.Current())) { return false; }
	Fighter* foe = nullptr;
	Vec3 stand;
	for (Fighter& f : foes)
	{
		Vec3 at;
		if (f.opened <= 0.f || !f.Alive() || (foe && f.sinceParried >= foe->sinceParried) || !Lunge(f, at)) { continue; }
		foe = &f; stand = at;
	}
	if (!foe) { return false; }

	const WeaponDef& w = GetWeapon(hero.Current());
	const bool quick = Has(Ability::ReturnStroke);     // inside his reach and out again
	const float way = Dist2D(stand, hero.pos), span = way > 1.f ? Clamp(way / 1900.f, 0.08f, 0.20f) : 0.f;
	Strike blow;
	blow.t0 = std::max(0.15f, span + 0.05f); blow.t1 = blow.t0 + 0.07f;
	Worth(w, blow.damage, blow.guard);
	blow.guard *= Tune().riposteGuard; blow.push = 360.f;
	Move m = w.light[0];
	m.id = quick ? "return_stroke" : "riposte"; m.clip = Manner(w); m.cue = Cue::None; m.lunge = 0.f;
	blow.reach = kStand + hero.radius + foe->radius * 2.f + 60.f;
	if (m.clip == Clip::Thrust) { blow.shape = Shape::Thrust; blow.width = 60.f; }
	else { blow.shape = Shape::Arc; blow.a0 = m.clip == Clip::HeavyDown ? 35.f : 100.f; blow.a1 = m.clip == Clip::HeavyDown ? -35.f : -85.f; }
	m.total = blow.t1 + (quick ? 0.24f : 0.36f); m.chainAt = m.cancelAt = blow.t1 + (quick ? 0.10f : 0.18f);
	m.strikes = {blow};

	const int id = foe->id;
	const float bite = RiposteBite(*foe);
	HeroEnter(Act::Attack, m.total);
	hero.custom = m; hero.mv = &hero.custom;
	hero.heavyMove = hero.finisherMove = hero.furrow = finisherLanded = false;
	hero.power = hero.rate = 1.f;
	hero.countering = true; hero.serial = nextSerial++;
	hero.yaw = DirYaw(foe->pos - hero.pos);
	// What hangs on a swing of this weapon may add to the blow. Its shape and its time stay as they are.
	const int looks = lockId;
	lockId = id;
	SignRun::Swing(*this, in);
	lockId = looks;
	if (hero.act != Act::Attack) { HeroEnter(Act::Attack, m.total); hero.countering = true; }
	if (!hero.custom.strikes.empty())
	{
		// What the signature puts on top counts like in any answer to a parry, and in one blow. Only the weapon's own share is multiplied.
		float all = 0.f;
		for (const Strike& s : hero.custom.strikes) { if (s.shape != Shape::Shot) { all += s.damage; } }
		m.strikes[0].damage += std::max(0.f, all - blow.damage) * 1.25f / bite;
		m.strikes[0].flags = hero.custom.strikes[0].flags & (SF_Fire | SF_Frost | SF_Wind);
	}
	m.id = hero.custom.id;
	hero.custom = m; hero.mv = &hero.custom; hero.hold = m.total;
	hero.heavyMove = hero.finisherMove = signWait = false; hero.rate = 1.f;
	hero.combo = 1;
	hero.riposte = id; hero.paid = false;
	hero.clean = 0.f; hero.sinceParry = 9.f;
	for (Fighter& f : foes) { f.opened = 0.f; }
	hero.push = {0.f, 0.f, std::min(hero.push.z, 0.f)};
	if (span > 0.f) { hero.warping = true; hero.warpFrom = hero.pos; hero.warpTo = stand; hero.warpT = 0.f; hero.warpSpan = span; hero.warpArc = 0.f; }
	Emit(Ev::Swing, hero.pos, YawDir(hero.yaw), static_cast<int>(m.clip), 1, m.FirstHit(), m.id);
	return true;
}

float Duel::RiposteBite(const Fighter& f) const { return Strong(f) ? Tune().riposteBossBite : Tune().riposteBite; }

/** It has landed. A common foe with little left in him does not get up from it. */
void Duel::Riposted(Fighter& f, float before)
{
	hero.paid = true;
	const Vec3 dir = Norm(Flat(f.pos - hero.pos), YawDir(hero.yaw)), at = f.pos - dir * f.radius + Vec3(0.f, 0.f, std::min(125.f, f.height * 0.62f));
	const bool elite = f.elite;
	if (!Strong(f))
	{
		if (f.Alive() && f.kind != Foe::Dummy && before <= f.maxHp * Tune().riposteKill) { Kill(f, false); }
		if (f.act == Act::Reel) { f.hold = std::max(f.hold, f.t + 0.45f); }
	}
	hitStop = std::max(hitStop, Tune().hitStopRiposte);
	Emit(Ev::Riposte, at, dir, f.id, f.Alive() ? 0 : 1, before - f.hp);
	if (elite) { Emit(Ev::EliteCounter, f.pos, {}, static_cast<int>(hero.Current()), f.id); }
}
} // namespace ab
