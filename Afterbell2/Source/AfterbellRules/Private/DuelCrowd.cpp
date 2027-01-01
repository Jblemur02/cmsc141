// Several foes at once: who may strike while somebody else does.
#include "ab/Duel.h"
#include <cstdlib>

namespace ab
{
namespace
{
constexpr float kApart = 0.42f;      // a guard has to come down and go up again, and the eye has to get from one weapon to the next
}

float Duel::Coming(const Fighter& f, bool* red) const
{
	if (f.act != Act::Attack || !f.mv) { return 9.f; }
	for (const Strike& s : f.mv->strikes)
	{
		if (s.shape == Shape::Shot || s.damage <= 0.f) { continue; }
		const float at = BlowAt(f, s) - f.t;
		if (at < 0.f || Dist2D(hero.pos, f.pos) > s.reach + f.mv->lunge + 300.f) { continue; }
		if (red) { *red = (s.flags & SF_Unblockable) != 0; }
		return at;
	}
	return 9.f;
}

bool Duel::Room(const Fighter& f, const Move& m) const
{
	if (std::getenv("AB_NOROOM")) { return true; }   // TEMP
	// A missile is met when it arrives, and a blow when the weapon gets there.
	const auto When = [this](const Fighter& g, const Strike& s) { return s.shape == Shape::Shot ? s.t0 + Dist2D(hero.pos, g.pos) / std::max(s.speed, 1.f) : BlowAt(g, s); };
	for (const Strike& mine : m.strikes)
	{
		if (mine.damage <= 0.f) { continue; }
		const float at = When(f, mine);
		for (const Shot& q : shots)
		{
			const float speed = Len(q.vel);
			if (!q.hero && speed > 1.f && Dot(q.vel, hero.pos - q.pos) > 0.f && std::fabs(Dist2D(q.pos, hero.pos) / speed - at) < kApart) { return false; }
		}
		for (const Fighter& g : foes)
		{
			if (g.id == f.id || g.act != Act::Attack || !g.mv) { continue; }
			for (const Strike& other : g.mv->strikes) { if (other.damage > 0.f && When(g, other) > g.t && std::fabs(When(g, other) - g.t - at) < kApart) { return false; } }
		}
	}
	return true;
}
} // namespace ab
