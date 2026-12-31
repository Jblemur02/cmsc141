#pragma once
#include "ab/Steed.h"
#include "ab/Stride.h"

namespace ab
{
/** What a hoof, a paw or a boot stands on. Tagged floors say so themselves, open land is read from its cover. */
enum class Going : uint8_t { Firm, Road, Shallow, Mud, Sand, Scree, Snow, Trail, Count };
constexpr int kGoings = static_cast<int>(Going::Count);
AFTERBELLRULES_API const char* GoingName(Going g);
/** The ground at `p`. `tags` are those of the floor stood on, `water` the surface height there or far below. */
AFTERBELLRULES_API Going GoingAt(const Vec3& p, uint32_t tags, float water);

/** What a foot lands on, for the ear and the eye. */
enum class Stuff : uint8_t { Stone, Wood, Soft, Snow, Sand, Mud, Water, Count };
AFTERBELLRULES_API Stuff StuffAt(const Vec3& p, uint32_t tags, float water);

/** What a mount makes of the world. Everything that sets one apart from another in play is here or in its MountDef. */
struct Habit
{
	float pace[kGoings];             // share of its best speed on each kind of ground. 0: it will not set foot there
	float steep;                     // how much of its speed a climb of 45 degrees takes away
	float ford;                      // water this deep (cm) slows it to a wade
	float tire;                      // how fast a gallop spends its wind. 0: never
	float loud;                      // share of a horse's noise
	const char* gift;                // the wheel's one line on what it is for
};
AFTERBELLRULES_API const Habit& HabitOf(Mount m);
/** Tags of the floors it will not set foot on. */
AFTERBELLRULES_API uint32_t ShyOf(Mount m);
/** Pace of someone on foot. */
AFTERBELLRULES_API float FootPace(Going g);
/** Says no, and who would say yes. */
AFTERBELLRULES_API const char* Refusal(Going g);

/** Reads the ground under a ridden mount, spends and restores its wind, and tells the traversal brain what it can do there. */
class AFTERBELLRULES_API Footing
{
public:
	Going on = Going::Firm;
	float wind = 1.f;                // breath left to the animal that is out, 0 to 1
	bool spent = false;              // blown: no gallop until it has got some of it back

	/** Seconds a gallop lasts on open ground, and how long standing takes to restore it all. */
	static constexpr float kWind = 48.f;
	static constexpr float kRest = 16.f;
	/** All six rested: after a journey, a death or a loaded game. */
	void Fresh() { *this = Footing(); }
	/** How hard it breathes, 0 to 1, once per breath. Below 0 in between. */
	float Breathe(float dt, float pace, float gallop);
	void Tick(float dt, Mount m, bool riding, const Stride& s, StrideInput& in);

private:
	/** Puts the breath of the animal that was out aside and takes up that of `m`. The five others rest. */
	void Take(Mount m, float dt);
	float look = 0.f, puff = 0.f;
	Mount whose = Mount::Sable;
	float winds[kMounts] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
	bool blown[kMounts] = {};
};
} // namespace ab
