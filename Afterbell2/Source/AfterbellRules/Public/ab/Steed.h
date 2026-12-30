#pragma once
#include "ab/World.h"

namespace ab
{
/** The animals that answer a whistle. Sable comes to every player at once, the others are earned. */
enum class Mount : uint8_t { Sable, Bracken, Rill, Flint, Slate, Veil, Count };
constexpr int kMounts = static_cast<int>(Mount::Count);
struct MountDef
{
	const char* id;
	const char* name;
	const char* text;      // what sets it apart
	const char* where;     // how it is earned
	float canter, gallop;  // cm/s without and with the sprint key
	float turn;            // share of Sable's turning
	float jump;            // cm/s upward
	float seat;            // height of the saddle
};
AFTERBELLRULES_API const MountDef& GetMount(Mount m);

enum class Ride : uint8_t { Away, Coming, Waiting, Ridden, Leaving };

/**
 * A mount that is not being ridden: it arrives, stands and leaves on its own feet. While it is ridden the
 * traversal brain owns the pair and this only copies where they are.
 */
class AFTERBELLRULES_API Steed
{
public:
	static constexpr float kReach = 270.f;       // how close Ren must stand to mount
	static constexpr float kGirth = 62.f;
	static constexpr float kTall = 215.f;

	Mount who = Mount::Sable;
	Ride state = Ride::Away;
	Vec3 pos, vel;
	float yaw = 0.f, t = 0.f;                    // t: time in the state
	Vec3 goal;                                   // where it is heading or standing
	bool marked = false;                         // the goal is out of reach from here, so the interface points at it
	float turn = 0.f;                            // degrees per second, for the lean
	float haste = 1.f;                           // how much faster it answers than its own pace

	void Reset() { state = Ride::Away; vel = {}; t = 0.f; marked = false; turn = 0.f; }
	/** Finds standing room near `at`, off any floor with a tag of `shun`. `reach` is false when Ren has to climb down or walk round to it. */
	static bool FindSpot(const World& w, const IWorldProbe& p, const Vec3& at, float facing, float water, Vec3& out, bool& reach, uint32_t shun = 0u);
	/** Room for the whole animal, level enough, dry, and under open sky. */
	static bool Stands(const World& w, const IWorldProbe& p, const Vec3& at, float water, float& z, uint32_t shun = 0u);
	/** Sends the animal to `spot` from somewhere the camera is not looking. It arrives within three seconds. */
	void Come(const World& w, const IWorldProbe& p, const Vec3& spot, float cameraYaw, float water, bool mark);
	/** Runs on for a moment after Ren has left the saddle, then waits. */
	void Halt(const Vec3& at, float facing, const Vec3& speed);
	void Wait(const Vec3& at, float facing);
	/** A few steps at a walk, for an animal that is making up its mind. No more than four metres. */
	void Stroll(const Vec3& to, float pace) { goal = to; cruise = pace; marked = runs = false; late = 0.f; Enter(Ride::Coming); }
	void Leave();
	void Tick(float dt, const World& w, const IWorldProbe& p, const Vec3& hero);
	bool Near(const Vec3& hero) const { return (state == Ride::Waiting || (state == Ride::Coming && t > 0.4f)) && Dist2D(hero, pos) < kReach && std::fabs(hero.z - pos.z) < 130.f; }
	bool Out() const { return state != Ride::Away; }

private:
	void Enter(Ride r) { state = r; t = 0.f; }
	float cruise = 1200.f, facing = 0.f, far_ = 0.f, late = 0.f;
	bool runs = false;                           // on its own after a jump from the saddle: it stops where something stands in the way
};
} // namespace ab
