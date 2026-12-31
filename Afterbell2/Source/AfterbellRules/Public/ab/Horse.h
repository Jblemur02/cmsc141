#pragma once
#include "ab/Steed.h"
#include <array>

namespace ab
{
/**
 * Bones of a four-legged mount. Trunk, neck, head and tail run along X. Leg bones hang along -Z to the next
 * joint with X to the front. The same list serves the horse, the stag, the wolf, the ram and the lynx: on a paw the
 * cannon is the hand, the pastern the ball of the foot and the hoof the toes. Builds.cpp has the numbers of each.
 */
enum class HB : uint8_t
{
	Pelvis, Loin, Chest, Neck1, Neck2, Neck3, Head, Jaw, EarL, EarR, Mane1, Mane2, Mane3, Mane4, Tail1, Tail2, Tail3, Tail4, Tail5,
	ScapulaL, HumerusL, RadiusL, CannonL, PasternL, HoofL, ScapulaR, HumerusR, RadiusR, CannonR, PasternR, HoofR,
	FemurL, TibiaL, ShankL, AnkleL, HindL, FemurR, TibiaR, ShankR, AnkleR, HindR, Count
};
constexpr int kHorseBones = static_cast<int>(HB::Count);
AFTERBELLRULES_API const char* HorseBoneName(int i);

/** Where the joints of a standing animal are, in cm from the ground under its middle. Sides are given for the right. */
struct HorseShape
{
	Vec3 pelvis{-52.f, 0.f, 131.f}, loin{-12.f, 0.f, 134.f}, chest{28.f, 0.f, 126.f};
	Vec3 neck[3] = {{50.f, 0.f, 133.f}, {67.f, 0.f, 155.f}, {81.f, 0.f, 176.f}};
	Vec3 head{92.f, 0.f, 196.f}, muzzle{134.f, 0.f, 150.f}, jaw{101.f, 0.f, 183.f}, ear{87.f, 5.f, 205.f};
	Vec3 mane[4] = {{36.f, 0.f, 168.f}, {50.f, 0.f, 180.f}, {64.f, 0.f, 192.f}, {78.f, 0.f, 203.f}};
	Vec3 dock{-93.f, 0.f, 143.f};
	float tail = 24.f;             // length of one of its five links
	// Shoulder blade, shoulder, elbow, knee, fetlock, coffin joint, toe.
	Vec3 fore[7] = {{24.f, 11.f, 152.f}, {60.f, 19.f, 111.f}, {40.f, 18.f, 89.f}, {43.f, 15.f, 51.f}, {43.f, 14.f, 21.5f}, {52.f, 14.f, 8.5f}, {62.f, 14.f, 0.f}};
	// Hip, stifle, hock, fetlock, coffin joint, toe.
	Vec3 hind[6] = {{-58.f, 16.f, 121.f}, {-44.f, 21.f, 90.f}, {-73.f, 15.f, 58.f}, {-70.f, 14.f, 22.5f}, {-60.f, 14.f, 8.5f}, {-50.f, 14.f, 0.f}};
	Vec3 seat{2.f, 0.f, 163.f}, stirrup{14.f, 34.f, 92.f}, bit{126.f, 6.f, 156.f}, horn{26.f, 0.f, 172.f};
	Vec3 hold{17.f, 13.f, 17.f};   // the right fist, counted from the horn: over the withers, or down in a ruff. The left one mirrors it, far enough away that they do not touch
	bool collar = false;           // no bridle: the reins are tied to a collar, and `bit` is its ring
};
AFTERBELLRULES_API const HorseShape& GetShape(Mount m);

/** What the animal is doing this frame. */
struct HorseInput
{
	Vec3 pos;                      // on the ground between its feet
	float yaw = 0.f, pace = 0.f;   // cm/s along its own heading
	float turn = 0.f, rise = 0.f;  // degrees and cm per second
	float side = 0.f;              // cm/s to its right
	bool grounded = true, braking = false, ridden = false;
	bool minding = false;          // looks at `mind`
	Vec3 mind;
	float beat = -1.f;             // the share of a stride to keep to, or less than nothing for its own
};

/** Moves a mount's skeleton: four beats at a walk, two at a trot, three at a canter, four again at a gallop. */
class AFTERBELLRULES_API HorseRig
{
public:
	struct Fall { Vec3 pos; float force; int foot; };
	std::array<Frame3, kHorseBones> bones;   // from the ground under its middle, X forward
	std::vector<Fall> falls;                 // hooves that came down in the last Tick, in the world
	float phase = 0.f;                       // share of a stride, 0 when the left hind lands

	void Reset(Mount m);
	void Tick(float dt, const HorseInput& in, const IWorldProbe* probe = nullptr);
	/** Up on the hind legs for a second. */
	void Rear() { if (rear <= 0.f) { rear = 1.25f; } }
	Mount Who() const { return who; }
	Frame3 World(HB b) const { return Place() * bones[static_cast<size_t>(b)]; }
	/** A point given for the standing animal, carried along by a bone. World space. */
	Vec3 On(HB b, const Vec3& standing) const { return World(b).Apply(Standing(who)[static_cast<size_t>(b)].Inv(standing)); }
	Frame3 Place() const { return {Mat3::From({0.f, facing, 0.f}), at}; }
	/** The skeleton at rest, which the body is modelled around. */
	static const std::array<Frame3, kHorseBones>& Standing(Mount m);
	/** Share of the stride each foot spends on the ground at this pace, and the ground one stride covers. */
	static float Duty(float pace, Mount m = Mount::Sable);
	static float Reach(float pace, Mount m = Mount::Sable);
	/** Share of the stride at which the leading fore hoof lands. */
	static float Lead(float pace, Mount m = Mount::Sable);
	/** How far feet slid while they carried weight in the last Tick, in cm. For the tests. */
	float slid = 0.f;

private:
	struct Trunk { float bob = 0.f, pitch = 0.f, roll = 0.f, flex = 0.f, fore = 0.f; };
	struct Foot { Vec3 toe; float hoof = 0.f, sink = 0.f; };
	void Solve(const Trunk& t, const Foot (&f)[4], const float (&neck)[4], const Vec3& look, float ears, float jaw);
	Frame3& B(HB b) { return bones[static_cast<size_t>(b)]; }

	Mount who = Mount::Sable;
	bool fresh = true;
	Vec3 at;
	float facing = 0.f, clock = 0.f, rear = 0.f, air = 0.f, squash = 0.f, squashV = 0.f, brake = 0.f, lean = 0.f, slope = 0.f, drop[4] = {}, fell = 0.f, up = 0.f, tuck = 0.f, bend = 0.f, gaze = 0.f, nod = 0.f;
	float mane[4] = {}, maneV[4] = {}, go = 0.f, skew = 0.f;
	Vec3 tail[6], was[6], planted[4];
	bool down[4] = {};
};
} // namespace ab
