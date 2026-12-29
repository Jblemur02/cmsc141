#pragma once
#include "ab/World.h"

namespace ab
{
/** A flat or gently falling piece of a water surface. Corners in cm: (x, y), (x + size, y), (x, y + size), (x + size, y + size). */
struct Pane { Vec3 p[4]; Vec3 n{0.f, 0.f, 1.f}; };
/**
 * The water of one square of land that starts at (x0, y0), in panes of 8 m where all is level and of 2 m elsewhere.
 * Panes that touch share their corners, so a river that falls along its course has no steps, and where a bank is lower than the water behind it the surface dips into the ground.
 */
AFTERBELLRULES_API std::vector<Pane> WaterPanes(const World& w, float x0, float y0);
} // namespace ab
