#include "ab/Duel.h"

// Rider: what the saddle allows once she has learned it. The gait itself is in Stride.cpp, the horse on her own feet in Steed.cpp.
namespace ab
{
/** Saddle Guard: a plain blow that only grazes her side is taken on the flat of the blade. Then it needs a moment. */
bool Duel::CatchFlank(const Strike& s, const Vec3& from, const Fighter* by, Shot* shot)
{
	if (!Has(Ability::SaddleGuard) || knack.flank > 0.f || (s.flags & (SF_Unblockable | SF_Heavy | SF_Spirit)) || hero.act == Act::GuardBroken || hero.act == Act::Awaken) { return false; }
	const float side = std::fabs(Wrap180(DirYaw(from - hero.pos) - saddleYaw)), cost = GuardCost(s.guard);
	if (side < 40.f || side > 140.f || hero.guard <= cost) { return false; }
	hero.guard -= cost;
	hero.guardDelay = Tune().guardRegenDelay;
	knack.flank = 4.f;
	if (shot) { shot->life = 0.f; }
	Emit(Ev::Block, hero.pos + Vec3(0.f, 0.f, 190.f), Norm(Flat(hero.pos - from)), by ? by->id : -1, 0, s.guard, "Saddle Guard");
	return true;
}
} // namespace ab
