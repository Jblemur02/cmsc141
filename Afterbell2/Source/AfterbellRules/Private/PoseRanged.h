#pragma once
#include "ab/Figure.h"

namespace ab
{
inline bool HeldLikeBow(Style s) { return s == Style::Shortbow || s == Style::Bow || s == Style::Longbow || s == Style::Greatbow; }
/** Models of everything that is loosed, fired or thrown. False when `g` is none of them. */
bool MakeRanged(Gear g, Builder& b);
/** Where a crossbow holds its string, where a barrel ends and where a disc turns, measured from the hand. */
Vec3 NutOf();
float MuzzleOf(Gear g);
Vec3 BoreOf(Gear musket);
Vec3 DiscCentre();
Vec3 CradleOf(Gear sling);
float LengthOf(Gear projectile);
Gear PouchOf(Ammo a);

/** How each family is carried in the hand when nothing is happening, and at a run. */
void CarryRanged(Stance& s, Style st, bool soldier);
void RunRanged(Stance& s, Style st, float w, float swing);
/** At the shoulder, at the ear, over the head or in the middle of loading. `go` is how much the legs are walking. */
void AimPose(Stance& s, const PoseInput& in, float clock, float go);
/** Where it hangs when it is put away. `hip` measures from the pelvis instead of the chest. */
Frame3 StowRanged(Style st, bool& hip);
Frame3 StowPouch(Gear g, bool& hip);
} // namespace ab
