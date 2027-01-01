#include "ab/Duel.h"
#include "SignRun.h"

// Getting out of the way: the roll, and the dodge that was pressed at the last moment.
namespace ab
{
namespace
{
/** Rolling again without a breath in between helps less each time: a shorter share of the untouchable moment, and longer on the knees. */
constexpr float kTired[3] = {1.f, 0.30f / 0.42f, 0.20f / 0.42f};
constexpr float kTiredRest = 0.10f;
/** He comes out of a roll as fast as he went in for this share of it, and has no way left on him when his feet are down. */
constexpr float kRollEven = 0.50f;
constexpr float kRollEdge = 120.f;     // a drop that he does not roll over
} // namespace

/** What stays behind where he was, for those who have learned to leave it. */
void Duel::LeaveShape()
{
	if (Has(Ability::MuteStep)) { AddProp(PropKind::Decoy, hero.pos, 34.f, 180.f, 1.f, 1.3f, 1); Emit(Ev::EchoSpawn, hero.pos, YawDir(hero.yaw), -1); }
	if (hero.Awake(Weapon::ShardRapier))
	{
		prismDecoy = AddProp(PropKind::Decoy, hero.pos, 34.f, 180.f, 1.f, 3.0f, 2);
		Emit(Ev::EchoSpawn, hero.pos, YawDir(hero.yaw), -1);
	}
}

/** `second` comes out of a quick step, which has done everything already that a weapon or a skill hangs on a dodge. */
void Duel::HeroRoll(const HeroInput& in, bool second)
{
	const Tuning& T = Tune();
	const Vec3 dir = Len2D(in.move) > 0.2f ? Norm(Flat(in.move)) : YawDir(hero.yaw);
	const bool side = std::fabs(Dot(dir, YawRight(hero.yaw))) > 0.6f, aiming = hero.act == Act::Aim;
	hero.clean = T.perfectDodge; hero.left = hero.pos;
	float dash = 1.f, grace = 0.f;
	if (!second && SignRun::Dodge(*this, in, dir, dash, grace)) { dodgeCool = 0.62f; return; }
	hero.rolls = hero.sinceRoll < T.rollBreath ? std::min(hero.rolls + 1, 2) : 0;
	HeroEnter(Act::Roll, T.rollTime + T.rollRest + kTiredRest * static_cast<float>(hero.rolls));
	hero.tumble = dir;
	hero.push = {0.f, 0.f, std::min(hero.push.z, 0.f)};
	hero.invuln = std::max(hero.invuln, T.rollInvuln * kTired[hero.rolls] + grace);
	hero.sinceDodge = hero.sinceRoll = 0.f;
	hero.custom.id = "";
	if (!second)
	{
		if (IsRanged(hero.Current())) { RangedDodge(in, side, aiming); }
		LeaveShape();
	}
	Emit(Ev::Tumble, hero.pos, dir, 0, hero.rolls);
}

void Duel::RollTick(float dt)
{
	const float span = Tune().rollTime;
	hero.control = 0.f;
	hero.sinceRoll = 0.f;
	if (hero.t < span)
	{
		const float full = Tune().rollDistance / (span * (kRollEven + (1.f - kRollEven) * 0.5f));
		const float speed = full * (1.f - Smooth(kRollEven, 1.f, hero.t / span));
		// Off a wall or a pier he would go only on his own feet.
		const float floor = probe ? probe->Ground(hero.pos + hero.tumble * (hero.radius + speed * 0.034f) + Vec3(0.f, 0.f, 60.f), 60.f + kRollEdge) : hero.pos.z;
		hero.vel = floor > -1e8f ? hero.tumble * speed : Vec3();
	}
	// He turns into the way he rolls at once, and back to the foe he keeps an eye on while he gets up.
	const float up = span * 0.86f;
	if (hero.t < up) { hero.yaw += Wrap180(DirYaw(hero.tumble) - hero.yaw) * (1.f - std::exp(-26.f * dt)); }
	else if (const Fighter* f = Find(lockId); f && f->Alive()) { hero.yaw += Wrap180(DirYaw(HeroTarget() - hero.pos) - hero.yaw) * std::min(1.f, dt / std::max(hero.hold - hero.t, dt)); }
	if (hero.t >= hero.hold) { HeroEnter(Act::Free, 0.f); }
}

float Duel::ShotLag(const Shot& s) const
{
	if (s.hero) { return 1.f; }
	const Fighter* f = Find(s.from);
	return f ? Lag(*f) : LagOf(false);
}

/** A blow or a shot has gone past him. When he dodged at the very last moment everybody else goes slowly for a moment. */
void Duel::Slipped(const Strike& s, const Vec3& dir, Fighter* by, Shot* shot)
{
	if (hero.riposte >= 0) { return; }     // he is not getting out of the way, he is on his way to somebody
	const Tuning& T = Tune();
	const uint64_t blow = shot ? (static_cast<uint64_t>(shot->serial) << 6) | 63u : blowNow;
	const bool perfect = hero.clean > 0.f && (blow == 0 || blow != hero.slipped);
	Emit(Ev::Dodged, hero.pos, dir, by ? by->id : -1, perfect ? 2 : 0);     // 2: the greater event speaks for it
	if (by && !shot) { by->evaded = true; }
	if (Can(PerkKind::DoubleCut)) { hero.twice = 3.f; }
	if (perfect)
	{
		hero.clean = 0.f; hero.slipped = blow;
		hero.invuln = std::max(hero.invuln, T.perfectInvuln);
		hero.loose = true; hero.answer = T.answerTime; hero.answered = 0;
		// He owes no breath for this one, whatever he does next.
		dodgeCool = 0.f; hero.rolls = 0; hero.sinceRoll = 9.f;
		lag = T.lagTime; lagBoss = T.lagBossTime;
		GuardUp((book ? hero.MaxGuard(*book) : 100.f) * T.perfectGuard);
		hero.fox = Four(ArmorSet::Shirabi);
		Emit(Ev::PerfectDodge, hero.left, YawDir(hero.yaw), by ? by->id : -1, shot ? 1 : 0, T.lagTime);
	}
	SignRun::Evade(*this, s, by, shot);
}

/** His blow has landed. If it was the answer to a perfect dodge it is paid now, however many it reached. */
void Duel::Answered(uint64_t blow, const Vec3& at, const Vec3& dir, int foe)
{
	if (hero.answer <= 0.f) { return; }
	hero.answer = 0.f; hero.answered = blow;
	Emit(Ev::Answer, at, dir, foe);
}
} // namespace ab
