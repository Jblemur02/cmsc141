#pragma once
#include "Arms.h"

namespace ab
{
// The ranged weapons, spread over four files by what flies, one with their sounds and trials and one with their shapes.
namespace Far
{
void Bows(ArmBook& b);               // ArmsFarBows.cpp: shortbows, longbows and greatbows
void Bolts(ArmBook& b);              // ArmsFarBolts.cpp: crossbows, slings and the dart tube
void Blades(ArmBook& b);             // ArmsFarBlades.cpp: throwing knives and discs
void Voices(ArmBook& b);             // ArmsFarVoices.cpp: light, sound, habit and trial of each, the first eight included
void Looks(ArmBook& b);              // ArmsFarLooks.cpp: the shape of each

constexpr float kFull = 0.98f;       // the string all the way back
constexpr uint32_t kSent = 0x80000000u;   // in Shot::mark: sent by a signature, which must not send another

/** The second arrow of a stance or of the alternate shot. It flies and hurts, but a signature is asked only once for each pull. */
inline bool Twin(const RangedCall& c) { return c.shot->echo || (c.shot->ammo == Ammo::None && c.def.style != Style::Chakram && !(c.shot->mark & kSent)); }
/** Somebody to try it on, and not a practice post. */
inline bool Body(const RangedCall& c) { return c.foe && c.foe->kind != Foe::Dummy; }
inline Vec3 Chest(const Fighter& f) { return f.pos + Vec3(0.f, 0.f, f.height * 0.6f); }
inline bool Aims(const RangedCall& c) { return c.Ren().act == Act::Aim; }

/** Shows that it is ready, for as long as the moment lasts. Quiet for a breath after a shot, or it would ring twice for one. */
void Ready(RangedCall& c, float seconds = 0.45f);
/** What the reticle promises: where the flight ends, or null while nothing could fly. */
const Foresight* Sight(const RangedCall& c);
/** Water that mirrors: under this place, or the pool he stands in, or one that the world names. */
bool OverWater(const RangedCall& c, const Vec3& p);
/** What this weapon has left on the ground of this kind, the newest first. */
GroundMark* Mine(const RangedCall& c, int kind);
/** A line or a ring that is only there to be seen: nobody steps into it. */
inline void Show(GroundMark& m) { m.high = -1e4f; }
/** An ordinary foe turns to a place and goes to look: unaware he is curious, in a fight he has lost Ren for `seconds`. */
bool LookThere(RangedCall& c, Fighter& f, const Vec3& at, float seconds);
/** His own shots in the air that a signature may still do something with. */
template <class F> void Flying(RangedCall& c, F&& f)
{
	for (Shot& s : c.duel.shots) { if (s.hero && s.arm == c.weapon && s.life > 0.f && s.wait <= 0.f && !s.echo) { f(s); } }
}
/** How near the last stretch of a flight came to a foe or a post. */
float Passed(const Shot& s, const Vec3& foot, float high, float dt);
} // namespace Far
} // namespace ab
