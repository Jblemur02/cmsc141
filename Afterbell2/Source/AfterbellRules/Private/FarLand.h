#pragma once
#include "ab/World.h"

namespace ab
{
/** The far shore, east of kFarShore. Metres in and out. World asks these for everything beyond the strait. */
float FarHeight(float x, float y);
/** Level of the water there. Zero is the sea. */
float FarWater(float x, float y);
Mat FarGround(float x, float y, float z, float up);
Vec3 FarCentre(Region r);
/** Adds its roads to the network, in centimetres. */
void FarRoads(std::vector<std::vector<Vec3>>& out);
} // namespace ab
