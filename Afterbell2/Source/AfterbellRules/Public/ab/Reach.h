#pragma once
#include "ab/Ranged.h"
#include <string>

namespace ab
{
/** What hangs or stands in the world for a shot: an alarm bell, the tie of a hanging load, a bronze plate, and the latch a shot off that plate reaches. */
enum class SpotKind : uint8_t { Bell, Tie, Plate, Latch };
struct ReachSpot
{
	SpotKind kind = SpotKind::Bell;
	int id = -1;                     // the host's own number for it
	Vec3 pos;
	float radius = 40.f;
	Vec3 face{1.f, 0.f, 0.f};        // a plate looks this way
	float wide = 0.f, tall = 0.f;    // half its width and height
	bool done = false;               // rung, cut or opened a moment ago
};
struct ReachHit { SpotKind kind = SpotKind::Bell; int id = -1; Vec3 pos, dir; Weapon arm = Weapon::Count; };

/** A watch bell, a hoist or a plate with its locker, as they stand in the world. ReachPlaces.cpp lays them. */
struct ReachMark
{
	std::string id, name;
	SpotKind kind = SpotKind::Bell;  // Latch never: a locker belongs to its plate
	Region region = Region::Crownreach;
	Vec3 pos;
	float yaw = 0.f;
	Vec3 spot;                       // what has to be hit
	Vec3 box, latch;                 // where the supplies come to lie or stand, and the disc in the locker
	float boxYaw = 0.f;
	Vec3 stand;                      // from here it can be done on foot
	int silver = 0, scrap = 0, lots = 0;
};
/** What the game keeps of each of them, and of the alarm bells of the outposts. */
struct ReachState
{
	struct One { bool on = false, down = false, got = false; float t = 0.f; };
	std::vector<One> marks;
	std::vector<float> rung;         // seconds until a bell of an outpost swings freely again
	uint32_t told = 0u;
};

/** What an ability of this path has just done. `a` of Ev::Reach, in the order of the abilities; the two last are the world's own. */
enum class ReachCue : uint8_t { Lined, Buckle, Arc, Call, Bell, Tie, Step, Dive, Bank, Lane, Latch, Crash };

/** Seconds the aim has to be held, how steady it is from then on, and how long a buckle hangs loose. */
constexpr float kLineUp = 0.7f, kLined = 0.72f, kUnbuckled = 4.5f, kUnbuckledBoss = 2.f;
/** How far a bell is heard by men who do not know that he is there. */
constexpr float kBellHeard = 3800.f;
/** A blade that lies farther away than this does not come back. */
constexpr float kCallReach = 4500.f;
/** The tie of a load above the ground, the foot of the load, and the fall from there in seconds. */
constexpr float kTieHigh = 430.f, kLoadHigh = 260.f, kLoadFalls = 0.73f;
} // namespace ab
