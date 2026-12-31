#pragma once
#include "Arms.h"

namespace ab
{
/** The weapons of the second shore, a file for each region. ArmsSecond(ArmBook&) calls them. */
void ArmsReed(ArmBook& b);
void ArmsOchre(ArmBook& b);
void ArmsBasalt(ArmBook& b);
void ArmsOrchard(ArmBook& b);
void ArmsMirror(ArmBook& b);
void ArmsStill(ArmBook& b);

/** What several of them need. All of it is built from the verbs of SignCall. */
namespace second
{
/** He is in the swing with this name. */
inline bool In(const MeleeCall& c, const char* id) { const Hero& h = c.Ren(); return h.act == Act::Attack && h.mv && std::string_view(h.mv->id) == id; }
inline Vec3 Ahead(const SignCall& c, float cm, float up = 0.f) { return c.Ren().pos + YawDir(c.Ren().yaw) * cm + Vec3(0.f, 0.f, up); }
/** How wet it is under his feet: a river or a pool counts in full, a street in the rain half. */
inline float Wet(const SignCall& c) { return c.Water() ? 1.f : c.Rain() ? 0.5f : 0.f; }
inline bool Strong(const Fighter& f) { return f.elite || f.IsBoss(); }
/** Seconds until his blow comes down, or something large while he is not winding up. */
inline float Until(const Fighter& f) { return SignCall::Winding(f) ? f.mv->FirstHit() - f.t : 99.f; }
/** He is saying or reading a spell. */
inline bool Casting(const Fighter& f) { return SignCall::Winding(f) && (f.mv->cue == Cue::Chant || f.mv->cue == Cue::Inhale || f.mv->clip == Clip::Cast); }
/** Where somebody stands against the way Ren looks: 0 ahead, 90 to his right. */
inline float Side(const SignCall& c, const Vec3& at) { return Wrap180(DirYaw(at - c.Ren().pos) - c.Ren().yaw); }
inline bool Still(const SignCall& c) { return Len2D(c.in.move) < 0.1f && !c.in.airborne && !c.in.mounted; }
/** It goes off, and counts towards the trial of the weapon: how often in one fight, unhurt. */
inline void Done(SignCall& c, const Vec3& at, const Fighter* f = nullptr)
{
	const int before = c.Mem().off;
	c.GoOff(at, f);
	if (c.Mem().off > before) { c.Trial(c.Mem().off); }
}
/** The same for something that holds on afterwards, a stance or an anchor. */
inline void Holds(SignCall& c, const Vec3& at, const Fighter* f = nullptr)
{
	const float left = c.Mem().armed, whole = c.Mem().armedFor;
	Done(c, at, f);
	c.Mem().armed = left; c.Mem().armedFor = whole;
}
/** The blow is cast anew: a new name, a new picture and the times that go with it. */
inline void Recast(Move& m, const char* id, Clip clip, float total, float chain, float lunge)
{
	m.id = id; m.clip = clip; m.total = total; m.chainAt = chain; m.cancelAt = std::min(m.cancelAt, chain); m.lunge = lunge;
}
} // namespace second
} // namespace ab
