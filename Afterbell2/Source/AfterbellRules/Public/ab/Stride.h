#pragma once
#include "ab/Duel.h"

namespace ab
{
enum class Mount : uint8_t;   // in Steed.h
/** How Ren is moving. Walking and falling use the engine's own movement, the rest are custom modes. */
enum class Gait : uint8_t { Ground, Air, Slide, Roll, Vault, Climb, Ledge, Mantle, WallRun, Swing, Dash, Cloud, Hook, Swim, Ride, Count };
constexpr float kWalkAngle = 50.f, kWalkZ = 0.6428f; // steepest ground that can be walked
AFTERBELLRULES_API const char* GaitName(Gait g);

struct StrideInput
{
	Vec3 move;                      // world direction, 0..1
	float aimYaw = 0.f, aimPitch = 0.f;
	bool sprint = false, jump = false, jumpHeld = false, drop = false, dropHeld = false, dash = false, hook = false, guardHeld = false;
	float control = 1.f;            // share of input that combat allows
	float runScale = 1.f;
	float gripScale = 1.f, wade = 0.5f, landScale = 1.f;   // what she wears: longer holds, pace in deep water, softer falls
	float sneak = 1.f;                                     // and how fast he goes when he goes low
	bool canTraverse = true;        // false while an attack or stagger owns the body
	float water = -1e9f;            // surface height here
	bool stand = false;             // something she does needs a straight back
	Vec3 wind;                      // gusts, applied in the air
	float crowd = 1e9f;             // the fastest a mount may go among people
	bool loose = false;             // earth, grass, sand or snow under the hooves
	float ways[4] = {};             // for Rein Check: headings of roads she could take from here, best first
	int wayCount = 0;
	float going = 1.f;              // share of a mount's pace that this ground leaves it
	float ford = 75.f;              // water this deep (cm) slows it to a wade
	float steep = 0.f;              // how much of its pace a climb of 45 degrees takes away
	bool spent = false;             // out of breath: no gallop
	uint32_t shy = 0u;              // floors it refuses to step onto
};

enum class Step : uint8_t { Jump, Land, HardLand, Roll, PerfectRoll, Vault, Grab, PullUp, Drop, WallKick, WallRun, Dash, Cloud, Hook, Swing, Slide, Splash, GripLow, Slip, Hoof, Call, Mount, Dismount, Rear, Balk, Shy, Breath, Count };
struct StepEvent { Step type; Vec3 pos; float v = 0.f; };

/** What the skills of Rider do with the gait at the moment. */
struct Reins
{
	float soft = 0.f, spur = 0.f, clean = 0.f, spill = 0.f;  // Soft Hand, Spur, the moment after a clean landing and the speed it cost
	float stop = 0.f, spin = 0.f;                            // Heel Turn: a stop that may still become one, and the turn itself
	float pivot = 0.f, way = 0.f, asked = 0.f;               // Rein Check: time left, the heading it wants, and what the rider asked for before
	float under = 0.f;                                       // Low Branch: how long to stay down
	bool low = false, ran = false, fast = false;
	float nimble = 1.f, cap = 1e9f, least = 0.f, rate = 0.f; // what this frame does to turning, to top and lowest speed and to the change of speed
};

/**
 * The traversal brain. The host writes position, velocity and floor contact, calls Tick, then moves the
 * capsule by `vel`. When `Scripted()` is true the capsule follows `pos` directly, without collision.
 */
class AFTERBELLRULES_API Stride
{
public:
	Vec3 pos, vel;                  // feet
	float yaw = 0.f;
	bool grounded = true;
	Vec3 floorNormal{0.f, 0.f, 1.f};
	uint32_t floorTags = 0;

	Gait gait = Gait::Ground;
	float t = 0.f, hold = 0.f;      // time in gait and its length
	float grip = 1.f;               // 0..1 for the meter
	Vec3 wall;                      // outward normal of the surface in use
	Vec3 ledge;                     // the grabbed edge, or the next handhold while climbing
	bool hasHold = false;
	float height = 180.f;
	float landDamage = 0.f;         // set on hard landings, cleared by the host
	bool braced = false;            // Anchor
	bool crouched = false;          // low and quiet, until she runs, jumps or strikes
	std::vector<StepEvent> events;
	std::vector<Vec3> anchors;      // lit bells for Sky Hook

	void Bind(const SkillBook* b, const IWorldProbe* p) { book = b; probe = p; }
	void Reset(const Vec3& at, float facing);
	void Tick(float dt, const StrideInput& in);
	bool Scripted() const { return gait == Gait::Vault || gait == Gait::Mantle || gait == Gait::Swing; }
	bool OnWall() const { return gait == Gait::Climb || gait == Gait::Ledge || gait == Gait::WallRun; }
	/** Gaits that own the body, so combat input waits. */
	bool Busy() const { return Scripted() || gait == Gait::Climb || gait == Gait::Ledge || gait == Gait::Hook || gait == Gait::Swim; }
	bool Airborne() const { return gait == Gait::Air || gait == Gait::Dash || gait == Gait::Cloud || gait == Gait::WallRun || gait == Gait::Hook; }
	float GripSeconds() const { return Tune().gripSeconds * (book ? book->Mul(Stat::Grip) : 1.f); }
	float CloudLeft() const { return gait == Gait::Cloud ? hold - t : 0.f; }
	bool DashReady() const { return !dashed; }
	/** Into the saddle. The host keeps moving one capsule, which now stands for the horse. */
	void Saddle(const Vec3& at, float facing, float canter, float gallop, float turn, float jump, const Vec3& speed = {}, Mount who = static_cast<Mount>(0));
	/** Out of it, on foot at `pos` with `speed` left over. A running dismount rolls. */
	void Unsaddle(const Vec3& at, float facing, const Vec3& speed);
	/** A gust underfoot, once per landing. False when it is spent or Ren is not in the air. */
	bool Lift(float speed);
	bool Riding() const { return gait == Gait::Ride; }
	/** Horse speed along its own heading, and how fast it is turning in degrees per second. */
	float Pace() const { return pace; }
	float veer = 0.f, veerT = 0.f;
	float Turning() const { return turnRate; }
	bool Braking() const { return braking; }
	Reins reins;
	/** Share of a stride, 0 when the left hind lands. The mount's skeleton keeps to it, so what is seen is what counts. */
	float beat = 0.f;
	Mount back = static_cast<Mount>(0);   // whose stride it is
	/** The same for the skeleton, or less than nothing while no hoof is down. */
	float HoofBeat() const { return grounded && airT <= 0.f ? beat : -1.f; }
	/** Seconds to the nearest fall of the leading fore hoof, before or after now. Large when she does not canter. */
	float OffBeat() const;
	/** True when nothing a horse could pass is left within `reach` ahead. */
	bool Shut(float heading, float reach) const;

private:
	bool Has(Ability a) const { return book && book->Has(a); }
	float Mul(Stat s) const { return book ? book->Mul(s) : 1.f; }
	void Enter(Gait g, float length = 0.f) { gait = g; t = 0.f; hold = length; if (g != Gait::Ground) { crouched = false; } }
	void Emit(Step s, float v = 0.f) { events.push_back({s, pos, v}); }
	void GroundTick(float dt, const StrideInput& in);
	void AirTick(float dt, const StrideInput& in);
	void ClimbTick(float dt, const StrideInput& in);
	void LedgeTick(float dt, const StrideInput& in);
	void WallRunTick(float dt, const StrideInput& in);
	void Script(float dt, const StrideInput& in);
	float Veer(float heading, float reach) const;
	bool Way(float heading, float reach) const;
	bool Hangs(const Vec3& at) const;
	StrideInput Rein(float dt, const StrideInput& in);
	void Hoofbeat(float dt, float side);
	bool Trail(const Vec3& dir, float ahead, float& off) const;
	void FindTrail(float dt, const Vec3& move, bool on);
	void RideTick(float dt, const StrideInput& in);
	void Land(const StrideInput& in);
	bool TryVault(const StrideInput& in, const Vec3& dir);
	bool TryLedge(const Vec3& dir, float extra);
	bool TryClimb(const Vec3& dir);
	bool TryWallRun(const StrideInput& in);
	bool TryBar(const Vec3& dir);
	bool TryHook(const StrideInput& in);
	bool TopOut(float up, float along = 0.f);
	bool Eave();
	bool FindTop(const Vec3& at, const Vec3& into, float lo, float hi, Vec3& edge) const;
	void Warp(const Vec3& to, float arc, float seconds, Gait g);

	const SkillBook* book = nullptr;
	const IWorldProbe* probe = nullptr;
	float jumpT = 9.f, offT = 9.f, rollT = 9.f, noGrab = 0.f, sprintT = 0.f, wallT = 0.f;
	bool dashed = false, clouded = false, lifted = false, cornered = false, springy = false;
	enum class Ends : uint8_t { Ground, Climb, Ledge } ends = Ends::Ground;
	int kicks = 0;
	Vec3 lastWall, from, to, bar;
	float arcH = 0.f, exitSpeed = 0.f, fallV = 0.f, stall = 0.f;
	Vec3 lastAir;
	float pace = 0.f, turnRate = 0.f, hopDir = 0.f, sideT = 0.f, airT = 0.f, rideCanter = 1080.f, rideGallop = 1950.f, rideTurn = 1.f, rideJump = 730.f, rideFall = 0.f;
	bool braking = false;
	float balkT = 0.f;
	Vec3 firm;                       // the last ground the mount trusted
	bool firmKnown = false;
	// The narrow way ahead: a point on its middle, its direction, and for how long that still holds.
	Vec3 trailAt, trailDir;
	float trailT = 0.f, trailLook = 0.f;
};
} // namespace ab
