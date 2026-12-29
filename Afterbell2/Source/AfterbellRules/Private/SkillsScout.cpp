#include "ab/Duel.h"

// Scout: hearing, hiding and leaving. Being seen at all is in DuelStealth.cpp.
namespace ab
{
void Duel::CutShort(int encounter, float seconds) { for (Fighter& f : foes) { if (f.encounter == encounter && f.Alive()) { f.search = seconds; } } }

/** Twin Shadow: one ordinary foe close to the last, whichever way he faces, as long as he suspects nothing. */
SlayMark Duel::TwinTarget() const
{
	SlayMark best;
	float low = 460.f;
	for (const Fighter& f : foes)
	{
		if (!f.Alive() || f.aware || f.elite || f.IsBoss() || f.mind != Mind::Calm || f.act != Act::Free || f.kind == Foe::Dummy || f.kind == Foe::Singer || f.kind == Foe::Copy || (f.hidden && f.reveal <= 0.f)) { continue; }
		const float d = Dist2D(f.pos, hero.pos);
		if (d >= low || std::fabs(f.pos.z - hero.pos.z) > 110.f || !Clear(hero.pos + Vec3(0.f, 0.f, 90.f), f.pos + Vec3(0.f, 0.f, 120.f))) { continue; }
		low = d;
		best = {f.id, Way::Behind, true, true};
	}
	return best;
}
} // namespace ab
