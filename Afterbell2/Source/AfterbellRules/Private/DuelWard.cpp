#include "ab/Duel.h"

namespace ab
{
/** Steadfast: whoever takes a blow beside somebody who is hurt finds that he can stand a little longer. For five seconds, and then he has to find his breath again. */
float Duel::BesideHurt()
{
	if (!Has(Ability::Steadfast)) { return 1.f; }
	const bool beside = std::any_of(allies.begin(), allies.end(), [this](const Ally& a) { return Dist(a.pos, hero.pos) < 360.f && (a.limps || a.hp <= 0.f || a.hp < a.full * 0.6f); });
	if (!beside) { return 1.f; }
	if (steadfast <= 0.f && steadRest <= 0.f) { steadfast = 5.f; steadRest = 12.f; Emit(Ev::Deflect, hero.pos + Vec3(0.f, 0.f, 120.f), YawDir(hero.yaw)); }
	return steadfast > 0.f ? 0.5f : 1.f;
}
} // namespace ab
