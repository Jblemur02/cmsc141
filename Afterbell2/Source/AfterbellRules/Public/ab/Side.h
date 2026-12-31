#pragma once
#include "ab/Canvas.h"
#include "ab/Figure.h"

namespace ab
{
/** The outline of a weapon's own model, seen from its side. Icons are drawn from it, and it tells two weapons apart. */
struct SideView
{
	float from = 0.f, step = 1.f;    // the first column along the weapon, and how far to the next, in cm
	std::vector<std::vector<Vec2>> runs;   // in every column the stretches that are covered: x to y across the weapon
	Vec2 lo, hi;
};
/** Made once for each weapon, when somebody asks for it. */
AFTERBELLRULES_API const SideView& SideOf(Weapon w);
AFTERBELLRULES_API SideView SideOf(const KitMesh& m, float step = 0.f);
/** How much of the two outlines together only one of them has: 0 for the same, 1 for nothing in common. Hands on hands, and hairs do not count. */
AFTERBELLRULES_API float Unlike(const SideView& a, const SideView& b);
/** Draws a weapon into this box, lying with its tip to the right. Pairs show both. */
AFTERBELLRULES_API void DrawArm(Canvas& c, Weapon w, float x, float y, float wide, float high, const Ink& ink);
} // namespace ab
