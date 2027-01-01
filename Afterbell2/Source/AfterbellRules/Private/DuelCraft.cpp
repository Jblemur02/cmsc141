// What a tool does to somebody in a fight.
#include "ab/Duel.h"

namespace ab
{
bool Duel::Trip(Fighter& f)
{
	if (!f.Alive() || f.IsBoss() || f.giant || f.airborne || f.Open() || f.act == Act::Dormant || f.kind == Foe::Dummy || f.kind == Foe::Singer || f.kind == Foe::Copy) { return false; }
	Root(f, 2.6f, 45.f);
	// He falls the way he was running.
	f.push = Norm(Flat(f.vel), YawDir(f.yaw)) * 260.f;
	Emit(Ev::GuardBreak, f.pos, {}, f.id);
	// Whoever goes down over a wire knows that somebody has laid it.
	if (!f.aware) { Warn(f.encounter, f.pos, 0.5f); }
	return true;
}
} // namespace ab
