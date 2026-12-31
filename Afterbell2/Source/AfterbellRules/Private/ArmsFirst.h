#pragma once
#include "Arms.h"
#include <string_view>

namespace ab
{
// The forty melee weapons of the first shore, a file for each region. Every one stands together there: what it does, its model, its sounds and its trial.
void ArmsCrownreach(ArmBook& b);
void ArmsCedarVale(ArmBook& b);
void ArmsHarbor(ArmBook& b);
void ArmsAsh(ArmBook& b);
void ArmsSnow(ArmBook& b);
void ArmsCourt(ArmBook& b);

// ---- What several of them ask.
/** The swing he is in has this name. */
inline bool In(const SignCall& c, const char* id) { const Move* m = c.duel.hero.mv; return m && c.duel.hero.act == Act::Attack && std::string_view(m->id) == id; }
/** How many degrees a place lies off the way he looks. */
inline float OffAim(const SignCall& c, const Vec3& p) { return std::fabs(Wrap180(DirYaw(p - c.duel.hero.pos) - c.duel.hero.yaw)); }
/** How many degrees Ren stands off the way this one looks. */
inline float OffFace(const SignCall& c, const Fighter& f) { return std::fabs(Wrap180(DirYaw(c.duel.hero.pos - f.pos) - f.yaw)); }
/** Room between two bodies. */
inline float Gap(const SignCall& c, const Fighter& f) { return Dist2D(c.duel.hero.pos, f.pos) - f.radius - c.duel.hero.radius; }
/** A blow could begin now: he is idle, on his guard, past the hit of a heavy, or where one light may follow another. */
bool CanBegin(const SignCall& c);
/** Whoever comes on at more than a walk: in a charge, in a leap, or running straight at him. */
bool Rushing(const SignCall& c, const Fighter& f);
/** The number of his first or second modifier while it is the chosen one, or `none`. Two of one weapon may both be ModEffect::Sign. */
float Pick(const SignCall& c, int which, float none);
/** One more towards the trial, in this fight and unhurt. A practice post does not count. */
void TrialRow(MeleeCall& c, const Fighter* f);
/** One more towards the trial, ever. */
void TrialEver(MeleeCall& c, const Fighter* f, int n = 1);
/** A verb that a guardian or an elite only pays for with posture has still done something. */
inline bool Took(const Fighter& f, bool done) { return done || (f.Alive() && (f.IsBoss() || f.elite) && f.act != Act::Held && f.act != Act::Dormant); }
/** Ground with water standing on it: he wades, it rains, or it is the harbor, where the tide never quite dries. */
inline bool Damp(const SignCall& c) { return c.Water() || c.Rain() || c.On(Region::DrownedHarbor); }
/** Snow in the air or underfoot. */
inline bool Snowy(const SignCall& c) { return c.Snow() || c.On(Region::WhiteCrown); }
/** Lights the blade for as long as this keeps being true: call it every slice. */
inline void Gleam(MeleeCall& c, bool while_) { if (while_) { c.Arm(0.25f); } }
/** The moment is used up. Nothing is told, because something else has just been seen. */
inline void Spend(SignCall& c) { c.Mem().armed = 0.f; }
/** `n` splinters fly from a place, `spread` degrees from the first to the last, and are spent after `reach` cm. */
void Splinters(SignCall& c, const Vec3& at, const Vec3& dir, int n, float spread, float damage, float reach, int flags = SF_None);

// ---- The row, written as a list.
void Trials(ArmSheet& s, const char* text, int goal, const char* finisher, const Modifier& a, const Modifier& b);
void Light(ArmSheet& s, const Hue& trail, float broad, float linger, Shed shed, const Hue& glow);
void Sounds(ArmSheet& s, const SoundLayer& first, const SoundLayer& second, const SoundLayer& third, const SoundLayer& ready, const SoundLayer& off);
void Manner(ArmSheet& s, const ArmHabit& habit, const Vec3& windup);
} // namespace ab
