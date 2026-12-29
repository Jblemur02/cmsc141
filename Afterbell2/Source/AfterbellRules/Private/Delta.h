// The first six guardians of the far shore and what they leave behind: shared by the tables, the fight and the figures.
#pragma once
#include "ab/Duel.h"
#include "ab/Figure.h"

namespace ab
{
inline bool DeltaBoss(Boss b) { return b >= Boss::LockWarden && b <= Boss::CaveListener; }
inline bool DeltaWeapon(Weapon w) { return w >= Weapon::SluiceFork && w <= Weapon::HollowPicks; }
/** Things in their arenas, cleared with the fight. Cage and Ridge belong to her weapons and end by themselves. */
inline bool DeltaProps(PropKind k) { return k >= PropKind::Basket && k <= PropKind::Rubble; }
/** The noise of a fallen stone hides everything this near to it. */
constexpr float kRubbleNoise = 520.f;
/** Adds the six guardians in the order of the enumeration. */
void AddDeltaBosses(std::vector<BossDef>& b);
/** Fills in one of the six trophies. False for every other weapon. */
bool DeltaArm(Weapon w, WeaponDef& d);
/** Adds the last cut of a mastered finisher to `m`. False for every other weapon. */
bool DeltaAlt(Weapon w, Move& m);
} // namespace ab
