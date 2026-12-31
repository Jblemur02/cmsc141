#pragma once
#include "ab/Game.h"

namespace ab
{
enum class Opt : uint8_t
{
	Sensitivity, PadSensitivity, InvertY, Fov, Shake, MotionBlur,
	SoftFlash, TextScale, HoldPrompts, SlowParry,
	Master, Music, Effects,
	Quality, RenderScale, WindowMode, VSync, FrameCap, Weather,
	Captions, Bearings,
	AimSpeed, Shoulder, AimAssist, Brightness, Count
};
constexpr int kOpts = static_cast<int>(Opt::Count);
enum class OptGroup : uint8_t { Camera, Comfort, Sound, Graphics, Count };
struct OptDef
{
	const char* id;
	const char* label;
	const char* help;
	OptGroup group;
	float def, lo, hi, step;
	const char* names[6];            // choices, when the first is set
};
AFTERBELLRULES_API const OptDef& GetOpt(Opt o);

enum class Bind : uint8_t
{
	Forward, Back, Left, Right, Sprint, Jump, Slide, Dodge, Light, Guard, Lock, Heavy, Echo, Awaken, Swap, Interact, Heal,
	Art1, Art2, Art3, Art4, Skills, Map, Pause, Sheathe, CycleNext, CyclePrev, Mount, Element, Takedown, Lure, Gear, Ranged, Reload, Journal, Roll, Count
};
constexpr int kBinds = static_cast<int>(Bind::Count);
/** Key names are Unreal's FKey names. An empty gamepad name means a combination covers it, described in `padHint`. */
struct BindDef { const char* id; const char* label; const char* key; const char* pad; const char* padHint; };
AFTERBELLRULES_API const BindDef& GetBind(Bind b);
/** Short label for a key: "LMB", "Shift", "RT". */
AFTERBELLRULES_API std::string KeyLabel(const std::string& key);

/** Everything a player can set. One line of text, so it fits in any settings store. */
struct AFTERBELLRULES_API Prefs
{
	float value[kOpts];
	std::string key[kBinds], pad[kBinds];
	Prefs() { Reset(); ResetKeys(); }
	void Reset();
	void ResetKeys();
	float Get(Opt o) const { return value[static_cast<int>(o)]; }
	bool On(Opt o) const { return Get(o) > 0.5f; }
	void Set(Opt o, float v);
	/** Gives a key to an action. Whoever had it takes the old key, so nothing is ever left unbound. */
	void Rebind(Bind b, const std::string& name, bool gamepad);
	void Apply(ViewOptions& v) const;
	std::string Encode() const;
	/** Unknown or broken entries are skipped and keep their defaults. */
	void Decode(std::string_view text);
};

/** Raw device state for one frame, in bindings rather than keys. */
struct Hands
{
	bool down[kBinds] = {};
	bool hit[kBinds] = {};           // pressed at any time since the last frame, even if already released
	float moveX = 0.f, moveY = 0.f;  // stick, right and forward
	float mouseX = 0.f, mouseY = 0.f; // mouse travel in counts
	float lookX = 0.f, lookY = 0.f;  // stick
	bool gamepad = false;            // last device used
};
/** Turns device state into intent. Handles the few gamepad combinations in one tested place. */
class AFTERBELLRULES_API Controls
{
public:
	Pad Read(float dt, const Hands& h, const Game& g, const Prefs& p);
	void Release() { for (bool& b : was) { b = true; } mountHeld = elementHeld = -1.f; }   // after a menu, so held keys do not fire
	static constexpr float kWheelHold = 0.24f;           // seconds before a held key opens its wheel

private:
	bool was[kBinds] = {};
	float mountHeld = -1.f, elementHeld = -1.f;
	bool flicked = false;
};
} // namespace ab
