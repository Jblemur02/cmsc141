#pragma once
#include "ab/Stride.h"

namespace ab
{
/** What the player can adjust. */
struct ViewOptions
{
	float sensitivity = 1.f, padSensitivity = 1.f, shake = 1.f, motionBlur = 0.3f, fov = 62.f; // fov is vertical, in degrees
	bool invertY = false, holdPrompts = true, slowParry = false;
	float aimSpeed = 0.7f, aimAssist = 0.5f;         // share of the turning speed while she aims, and 0..1
	bool leftShoulder = false;
};

struct LensInput
{
	Vec3 feet, vel;
	float turn = 0.f, look = 0.f;    // manual input this frame, in degrees
	Gait gait = Gait::Ground;
	bool sprinting = false, grounded = true, crouched = false;
	bool hasHold = false;
	Vec3 hold;                       // next handhold while climbing
	const Fighter* target = nullptr;
	float pace = 0.f;                // 0 standing to 1 at a full gallop, only while riding
	float aim = 0.f;                 // 0..1, a ranged weapon on its way to the shoulder
	float zoom = 1.f;                // of the field of view, once it is there
	float still = 0.f;               // 1 just after a perfect dodge, while everybody else is slow
	bool left = false;               // the shoulder to look over
};

/** The chase camera. It owns yaw and pitch, so nothing recentres it unless the player locks on. */
class AFTERBELLRULES_API Lens
{
public:
	float yaw = 90.f, pitch = -8.f;
	float distance = 420.f, fov = 62.f;
	float drawn = 0.f;               // how far it has closed in for that
	Vec3 pivot, eye;
	float trauma = 0.f, saddle = 0.f;              // 0..1, squared into shake
	float aim = 0.f, shoulder = 1.f;               // how near it has come, and the side it looks past: -1 left, 1 right

	void Snap(const Vec3& feet, float facing);
	void Tick(float dt, const LensInput& in, const IWorldProbe& probe, const ViewOptions& opt);
	void Shake(float amount) { trauma = std::min(1.f, trauma + amount); }
	Vec3 Forward() const { return YawDir(yaw) * std::cos(pitch * kDeg) + Vec3(0.f, 0.f, std::sin(pitch * kDeg)); }
	/** Unreal cameras take a horizontal angle, so the vertical one is converted for the current window shape. */
	static float Horizontal(float vertical, float aspect) { return 2.f * std::atan(std::tan(vertical * 0.5f * kDeg) * aspect) / kDeg; }
	float ShakeYaw() const;
	float ShakePitch() const;
	float ShakeRoll() const;

private:
	float height = 150.f, ahead = 0.f, wide = 0.f, back = 420.f, clock = 0.f, manual = 9.f;
	Vec3 lead;
};

/** Target choice: visible foes near the middle of the screen first, then close ones. */
class AFTERBELLRULES_API LockOn
{
public:
	int id = -1, lost = -1;          // lost: a guardian who hid while she was locked, taken up again when she shows
	float hidden = 0.f;              // seconds without a clear view

	void Toggle(const Duel& d, const Lens& cam, const IWorldProbe& probe);
	void Cycle(const Duel& d, const Lens& cam, const IWorldProbe& probe, int direction);
	void Release() { id = lost = -1; hidden = 0.f; }
	void Tick(float dt, const Duel& d, const Lens& cam, const IWorldProbe& probe, const Vec3& hero);
	static bool Visible(const Fighter& f, const Vec3& eye, const IWorldProbe& probe);
	int Best(const Duel& d, const Lens& cam, const IWorldProbe& probe) const;
};
} // namespace ab
