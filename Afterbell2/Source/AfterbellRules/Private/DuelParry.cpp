#include "ab/Duel.h"

// When a parry counts. It counts when it was pressed in time, whatever he was doing, and the foe shows when that is.
namespace ab
{
/** How long the next press after a hasty one turns blows, and how soon after the last press it has to come to be hasty. */
constexpr float kHastyWindow = 0.10f, kHasty = 0.24f;
constexpr float kGlintGap = 0.16f;      // blows closer together than this share one flash

/** Hurt, thrown off his feet or dead, he has no hand free. In the middle of a swing, a draught or a step he has. */
bool Duel::MayTurn() const
{
	switch (hero.act)
	{
	case Act::Dead: case Act::Stagger: case Act::GuardBroken: case Act::Lifted: case Act::Suspended: case Act::Slay: case Act::Held: case Act::Aim: case Act::Reload: return false;
	default: return true;
	}
}

/** The guard key has gone down. The window runs from here, not from the moment his guard is up. */
void Duel::GuardPressed()
{
	const bool hasty = hero.sinceGuard < kHasty * (1.f - Perk(PerkKind::QuickHands)) && hero.sinceParry > 0.5f;
	const float full = Tune().parryWindow + Tune().parryExtra + Perk(PerkKind::WideParry);
	guardSpan = hasty ? std::min(kHastyWindow, full) : full;
	hero.sinceGuard = 0.f;
	if (MayTurn()) { hero.parryT = guardSpan; }
}

/** A blow is there. If he has no answer to it yet he still has a moment: what the eye sees at the very end reaches the hand after the end. */
void Duel::Land(const Strike& s, const Vec3& from, Fighter* by, Shot* shot)
{
	if (invincible || hero.act == Act::Dead) { return; }
	const bool answered = hero.invuln > 0.f || !MayTurn() || (!(s.flags & SF_Unblockable) && (hero.act == Act::Guard || signGuard > 0.f || hero.parryT > 0.f));
	if (answered || Tune().parryGrace <= 0.f) { HurtHero(s, from, by, shot); return; }
	Owed o;
	o.s = s; o.from = from; o.by = by ? by->id : -1; o.blow = blowNow; o.left = Tune().parryGrace;
	if (shot) { o.shot = true; o.bolt = *shot; shot->life = 0.f; }
	owed.push_back(o);
}

void Duel::OwedTick(float dt)
{
	for (size_t i = 0; i < owed.size();)
	{
		Owed& o = owed[i];
		o.left -= dt;
		const bool turns = !(o.s.flags & SF_Unblockable) && (hero.parryT > 0.f || signGuard > 0.f) && MayTurn();
		if (o.left > 0.f && hero.invuln <= 0.f && !turns) { ++i; continue; }
		Owed now = o;
		owed.erase(owed.begin() + static_cast<std::ptrdiff_t>(i));
		Fighter* by = now.by >= 0 ? Find(now.by) : nullptr;
		if (now.by >= 0 && !now.shot && (!by || !by->Alive())) { continue; }      // he was quicker
		blowNow = now.blow;
		late = Tune().parryGrace - std::max(now.left, 0.f);
		HurtHero(now.s, now.from, by, now.shot ? &now.bolt : nullptr);
		blowNow = 0; late = 0.f;
		if (now.shot && now.bolt.life > 0.f) { newShots.push_back(now.bolt); }    // sent back
	}
}

/** How much of a parry's shock reaches a guardian. A pillar on the back takes most of it, and so does a high tide. */
float Duel::Shock(const Fighter& f) const
{
	if (!f.IsBoss()) { return 1.f; }
	if (f.boss == Boss::PillarBearer) { return 0.45f; }
	return f.boss == Boss::ReefKnight && delta.mode != 2 ? 0.35f : 1.f;
}

/** The time in the move at which one of its blows gets to him, if both stay as they are. */
float Duel::BlowAt(const Fighter& f, const Strike& s) const
{
	const float gap = Dist2D(hero.pos, f.pos), far_ = std::min(gap, std::max(s.reach * 0.75f, f.radius + hero.radius));
	Vec3 at = f.pos + YawDir(DirYaw(hero.pos - f.pos)) * far_;
	at.z = hero.pos.z;
	for (int i = 0; i < 12; ++i)
	{
		const float p = static_cast<float>(i) / 12.f;
		if (Touch(s, f.pos, f.yaw, p, p + 1.f / 12.f, 1.f, at, hero.radius, hero.height)) { return Lerp(s.t0, s.t1, p); }
	}
	return s.shape == Shape::Arc ? (s.t0 + s.t1) * 0.5f : s.t0;
}

/** A flash runs along the weapon the same time before every blow: pale for one that can be turned, red for one that cannot. */
void Duel::Glints(Fighter& f)
{
	const Move& m = *f.mv;
	if (f.glintOf != f.serial) { f.glintOf = f.serial; f.glints = 0; }
	if (!f.aware && !f.IsBoss()) { return; }
	float last = -9.f;
	for (size_t i = 0; i < m.strikes.size() && i < 32; ++i)
	{
		const Strike& s = m.strikes[i];
		if (s.shape == Shape::Shot || s.damage <= 0.f) { continue; }      // nothing comes that a blade could meet
		const uint32_t bit = 1u << i;
		const bool joined = s.t0 - last < kGlintGap;
		last = s.t0;
		if (f.glints & bit) { continue; }
		const float at = BlowAt(f, s);
		if (f.t < at - Tune().glintLead) { return; }
		f.glints |= bit;
		if (joined || f.t > at || Dist2D(hero.pos, f.pos) > s.reach + m.lunge + 300.f) { continue; }
		Emit(Ev::Glint, f.pos + Vec3(0.f, 0.f, f.height * 0.66f) + YawDir(f.yaw) * (f.radius + 26.f), YawDir(f.yaw), f.id, (s.flags & SF_Unblockable) ? 1 : 0, at - f.t);
	}
}
} // namespace ab
