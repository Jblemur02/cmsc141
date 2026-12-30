#pragma once
#include "ab/World.h"

namespace ab
{
/** Where the garrisons sit. The land is levelled under each one, so the terrain and the layout read the same table. */
struct SiteSpot
{
	const char* id; const char* name;
	Region region; Camp size;
	float x, y;                // metres
	const char* story;
	const char* trader; const char* smith;
};
constexpr int kSpots = 47, kShoreSpots = 23; // those of the first shore come first
const SiteSpot& Spot(int i);
/** Level ground in metres, by size. */
constexpr float SpotRadius(Camp c) { return c == Camp::Lookout ? 23.f : c == Camp::Supply ? 27.f : c == Camp::Checkpoint ? 31.f : 39.f; }
/** The side road of a garrison: from the edge of the nearest road to the edge of its yard. */
struct Lane { Vec3 from, to; };
Lane SpotLane(int i);
/** The same for the garrisons of the second shore, counted from the first of them. */
Lane FarLane(int camp);
} // namespace ab
