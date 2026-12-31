#pragma once
#include "ab/Tables.h"

namespace ab
{
/** The time of day and the weather over it. Both follow from the time played, so a reload finds the same sky. */
struct AFTERBELLRULES_API Sky
{
	float rain = 0.f;                    // 0 dry, 1 a downpour
	float day = 1.f;                     // 0 in the dark, 1 in daylight
	double wash = 0.0;                   // the age of the ground: runs with time, and faster in the rain. A float would stop after a few days
	float rumble = 0.f;                  // seconds of thunder left, which cover other sounds
	float next = 9.f;                    // until the next clap in heavy rain
	Vec3 strike;                         // where the lightning came down, while its thunder is on the way
	float away = 0.f;                    // and how far off
	bool snowy = false;                  // it falls as snow here

	static constexpr float kHour = 120.f;   // seconds in an hour of the day
	static constexpr float kDusk = 18.f;
	static constexpr float kDawn = 6.f;
	static constexpr float kHeavy = 0.6f;   // people look for a roof
	static float RainOver(Region r, double seconds);
	static float Daylight(float hour);
	bool Heavy() const { return rain >= kHeavy && !snowy; }
	bool Dark() const { return day < 0.45f; }
};
} // namespace ab
