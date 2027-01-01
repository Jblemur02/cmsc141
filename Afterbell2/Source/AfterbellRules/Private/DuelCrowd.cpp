// Several foes at once: who may strike while somebody else does.
#include "ab/Duel.h"

namespace ab
{
namespace
{
constexpr float kApart = 0.42f;      // a guard has to come down and go up again, and the eye has to get from one weapon to the next
}

float Duel::Coming(const Fighter& f, bool* red) const
{
	float first = 9.f;
	const auto Is = [&](float at, bool unblockable) { if (at >= 0.f && at < first) { first = at; if (red) { *red = unblockable; } } };
	for (const Shot& q : shots)
	{
		const float speed = Len(q.vel);
		if (!q.hero && q.from == f.id && speed > 1.f && Dot(q.vel, hero.pos - q.pos) > 0.f) { Is(Dist2D(q.pos, hero.pos) / speed, (q.flags & SF_Unblockable) != 0); }
	}
	if (f.act != Act::Attack || !f.mv) { return first; }
	for (const Strike& s : f.mv->strikes)
	{
		if (s.damage <= 0.f) { continue; }
		const float gap = Dist2D(hero.pos, f.pos); const bool shot = s.shape == Shape::Shot;
		if (shot && s.t0 < f.t) { continue; }
		if (shot || gap < s.reach + f.mv->lunge + 300.f) { Is(shot ? s.t0 + gap / std::max(s.speed, 1.f) - f.t : BlowAt(f, s) - f.t, (s.flags & SF_Unblockable) != 0); }
	}
	return first;
}

bool Duel::Room(const Fighter& f, const Move& m) const
{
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

bool Duel::ComesDown(const Fighter& f) const
{
	// Nobody can strike over such a height, and a fight must not hang between a roof and the street for good.
	const float high = f.pos.z - hero.pos.z;
	return f.aware && f.act == Act::Free && f.cool < -2.5f && !f.IsBoss() && f.kind != Foe::Dummy && !f.errand && GetFoe(f.kind).preferred < 500.f && high > 220.f && high < 900.f && Dist2D(f.pos, hero.pos) < 4000.f;
}
} // namespace ab
