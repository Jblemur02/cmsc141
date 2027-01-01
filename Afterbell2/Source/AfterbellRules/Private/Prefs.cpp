#include "ab/Prefs.h"
#include "ReachRun.h"
#include "ab/RangedSign.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace ab
{
const OptDef& GetOpt(Opt o)
{
	static const OptDef t[kOpts] = {
		{"sens", "Mouse sensitivity", "How far the camera turns for the same mouse movement.", OptGroup::Camera, 1.f, 0.2f, 3.f, 0.1f, {}},
		{"psens", "Stick sensitivity", "How fast the right stick turns the camera.", OptGroup::Camera, 1.f, 0.2f, 3.f, 0.1f, {}},
		{"invert", "Invert vertical look", "Push up to look down.", OptGroup::Camera, 0.f, 0.f, 1.f, 1.f, {"Off", "On"}},
		{"fov", "Field of view", "Vertical angle in degrees. 62 is the intended framing.", OptGroup::Camera, 62.f, 50.f, 80.f, 1.f, {}},
		{"shake", "Camera shake", "Zero turns it off.", OptGroup::Camera, 1.f, 0.f, 1.5f, 0.1f, {}},
		{"blur", "Motion blur", "Zero turns it off.", OptGroup::Camera, 0.3f, 0.f, 1.f, 0.1f, {}},
		{"flash", "Soft flashes", "Removes the bright flash of a perfect parry and of gunpowder. Sparks, smoke and sound stay.", OptGroup::Comfort, 0.f, 0.f, 1.f, 1.f, {"Off", "On"}},
		{"text", "Text size", "Scales all interface text.", OptGroup::Comfort, 1.f, 0.9f, 1.3f, 0.05f, {}},
		{"prompts", "Key hints", "Show the buttons beside prompts and arts.", OptGroup::Comfort, 1.f, 0.f, 1.f, 1.f, {"Off", "On"}},
		{"parry", "Wider parry", "Adds 100 ms to the parry window. Useful when playing through a browser.", OptGroup::Comfort, 0.f, 0.f, 1.f, 1.f, {"Off", "On"}},
		{"master", "Master volume", "", OptGroup::Sound, 0.9f, 0.f, 1.f, 0.05f, {}},
		{"music", "Music", "", OptGroup::Sound, 0.7f, 0.f, 1.f, 0.05f, {}},
		{"effects", "Effects and ambience", "", OptGroup::Sound, 1.f, 0.f, 1.f, 0.05f, {}},
		{"quality", "Overall quality", "High and Epic use Lumen lighting. Low and Medium keep every combat cue.", OptGroup::Graphics, 2.f, 0.f, 3.f, 1.f, {"Low", "Medium", "High", "Epic"}},
		{"scale", "Render scale", "Percent of the window resolution drawn before upscaling.", OptGroup::Graphics, 100.f, 50.f, 100.f, 5.f, {}},
		{"window", "Window", "", OptGroup::Graphics, 1.f, 0.f, 2.f, 1.f, {"Full screen", "Borderless", "Windowed"}},
		{"vsync", "Vertical sync", "Off keeps input delay lowest.", OptGroup::Graphics, 0.f, 0.f, 1.f, 1.f, {"Off", "On"}},
		{"cap", "Frame rate limit", "", OptGroup::Graphics, 1.f, 0.f, 4.f, 1.f, {"30", "60", "120", "144", "None"}},
		{"weather", "Weather particles", "Snow, ash and leaves. Combat cues are never reduced.", OptGroup::Graphics, 1.f, 0.f, 1.f, 0.1f, {}},
		{"captions", "Captions for sounds", "Writes down hoofbeats, bells, howling and other sounds that warn of somebody on the road.", OptGroup::Comfort, 0.f, 0.f, 1.f, 1.f, {"Off", "On"}},
		{"bearings", "Direction of sounds", "Marks the direction of those sounds round the middle of the screen.", OptGroup::Comfort, 0.f, 0.f, 1.f, 1.f, {"Off", "On"}},
		{"aimspeed", "Aiming speed", "How far the view turns while a bow or a musket is up, as a share of the normal speed.", OptGroup::Camera, 0.7f, 0.2f, 1.5f, 0.05f, {}},
		{"shoulder", "Aiming shoulder", "The side the view starts on. The heavy attack key changes sides while a ranged weapon is out.", OptGroup::Camera, 0.f, 0.f, 1.f, 1.f, {"Right", "Left"}},
		{"assist", "Aim assist", "Draws a near miss onto a foe, slows the stick over one, and turns to a locked foe as the weapon comes up.", OptGroup::Comfort, 1.f, 0.f, 2.f, 1.f, {"Off", "Light", "Full"}},
		{"bright", "Brightness", "Lightens or darkens the world. The interface stays as it is.", OptGroup::Graphics, 1.f, 0.4f, 1.6f, 0.1f, {}}};
	return t[static_cast<int>(o)];
}
const BindDef& GetBind(Bind b)
{
	static const BindDef t[kBinds] = {
		{"forward", "Move forward", "W", "", "Left stick"}, {"back", "Move back", "S", "", "Left stick"}, {"left", "Move left", "A", "", "Left stick"}, {"right", "Move right", "D", "", "Left stick"},
		{"sprint", "Sprint, wall run", "LeftShift", "Gamepad_LeftThumbstick", ""}, {"jump", "Jump, climb, fly", "SpaceBar", "Gamepad_FaceButton_Bottom", ""},
		{"slide", "Crouch, slide, drop", "LeftControl", "", "Dodge at a sprint, or with guard"}, {"dodge", "Dodge, air dash", "C", "Gamepad_FaceButton_Right", ""},
		{"light", "Light attack, riposte, loose", "LeftMouseButton", "Gamepad_RightShoulder", ""}, {"guard", "Guard, parry, aim", "RightMouseButton", "Gamepad_LeftShoulder", ""},
		{"lock", "Lock on", "MiddleMouseButton", "Gamepad_RightThumbstick", ""}, {"heavy", "Heavy attack, other shoulder", "F", "Gamepad_RightTrigger", ""},
		{"echo", "Spend a charge", "E", "Gamepad_LeftTrigger", ""}, {"awaken", "Awaken", "Q", "", "Guard and charge together"},
		{"swap", "Swap weapon", "X", "Gamepad_FaceButton_Top", ""}, {"interact", "Interact, reload", "R", "Gamepad_FaceButton_Left", ""},
		{"heal", "Heal", "H", "", "Interact, out of reach"},
		{"art1", "Spirit art 1", "One", "Gamepad_DPad_Up", ""}, {"art2", "Spirit art 2", "Two", "Gamepad_DPad_Right", ""}, {"art3", "Spirit art 3", "Three", "Gamepad_DPad_Down", ""}, {"art4", "Spirit art 4", "Four", "Gamepad_DPad_Left", ""},
		{"skills", "Skill map", "K", "", "From the pause menu"}, {"map", "Map", "M", "Gamepad_Special_Left", ""}, {"pause", "Pause", "Escape", "Gamepad_Special_Right", ""},
		{"sheathe", "Sheathe", "Y", "", "Guard and swap together"}, {"next", "Next target", "MouseScrollUp", "", "Flick the right stick"}, {"prev", "Previous target", "MouseScrollDown", "", "Flick the right stick"},
		{"mount", "Mount. Hold to choose", "V", "", "Guard and interact together"}, {"element", "Element. Hold to choose", "T", "", "Guard and heavy together"},
		{"takedown", "Takedown. Hold to spare", "G", "", "Interact at his back, heavy when riding"}, {"lure", "Throw a stone", "B", "", "Guard and lock on together"},
		{"gear", "Gear", "I", "", "From the pause menu"}, {"ranged", "Ranged weapon", "Z", "", "Guard, then sprint"},
		{"reload", "Reload, whatever stands near", "N", "", "Interact while aiming"}, {"journal", "Journal", "J", "", "From the pause menu"},
		{"roll", "Roll", "LeftAlt", "", "Dodge twice"}};
	return t[static_cast<int>(b)];
}
std::string KeyLabel(const std::string& key)
{
	static const struct { const char* a; const char* b; } t[] = {
		{"LeftMouseButton", "LMB"}, {"RightMouseButton", "RMB"}, {"MiddleMouseButton", "MMB"}, {"ThumbMouseButton", "Mouse 4"}, {"ThumbMouseButton2", "Mouse 5"}, {"MouseScrollUp", "Wheel up"}, {"MouseScrollDown", "Wheel down"},
		{"SpaceBar", "Space"}, {"LeftShift", "Shift"}, {"RightShift", "R Shift"}, {"LeftControl", "Ctrl"}, {"RightControl", "R Ctrl"}, {"LeftAlt", "Alt"}, {"RightAlt", "R Alt"}, {"Escape", "Esc"},
		{"One", "1"}, {"Two", "2"}, {"Three", "3"}, {"Four", "4"}, {"Five", "5"}, {"Six", "6"}, {"Seven", "7"}, {"Eight", "8"}, {"Nine", "9"}, {"Zero", "0"},
		{"Gamepad_FaceButton_Bottom", "A"}, {"Gamepad_FaceButton_Right", "B"}, {"Gamepad_FaceButton_Left", "X"}, {"Gamepad_FaceButton_Top", "Y"}, {"Gamepad_LeftShoulder", "LB"}, {"Gamepad_RightShoulder", "RB"},
		{"Gamepad_LeftTrigger", "LT"}, {"Gamepad_RightTrigger", "RT"}, {"Gamepad_LeftThumbstick", "L3"}, {"Gamepad_RightThumbstick", "R3"}, {"Gamepad_Special_Left", "View"}, {"Gamepad_Special_Right", "Menu"},
		{"Gamepad_DPad_Up", "D-pad up"}, {"Gamepad_DPad_Right", "D-pad right"}, {"Gamepad_DPad_Down", "D-pad down"}, {"Gamepad_DPad_Left", "D-pad left"}};
	for (const auto& e : t) { if (key == e.a) { return e.b; } }
	return key;
}

void Prefs::Reset() { for (int i = 0; i < kOpts; ++i) { value[i] = GetOpt(static_cast<Opt>(i)).def; } }
void Prefs::ResetKeys() { for (int i = 0; i < kBinds; ++i) { key[i] = GetBind(static_cast<Bind>(i)).key; pad[i] = GetBind(static_cast<Bind>(i)).pad; } }
void Prefs::Set(Opt o, float v)
{
	const OptDef& d = GetOpt(o);
	if (!std::isfinite(v)) { return; }
	value[static_cast<int>(o)] = Clamp(d.lo + std::round((v - d.lo) / d.step) * d.step, d.lo, d.hi);
}
void Prefs::Rebind(Bind b, const std::string& name, bool gamepad)
{
	if (name.empty() || (name.rfind("Gamepad_", 0) == 0) != gamepad) { return; }
	std::string* set = gamepad ? pad : key;
	std::string& mine = set[static_cast<int>(b)];
	if (gamepad && mine.empty()) { return; }          // combinations stay as they are
	for (int i = 0; i < kBinds; ++i) { if (set[i] == name) { set[i] = mine; } }
	mine = name;
}
void Prefs::Apply(ViewOptions& v) const
{
	v.sensitivity = Get(Opt::Sensitivity); v.padSensitivity = Get(Opt::PadSensitivity); v.shake = Get(Opt::Shake); v.motionBlur = Get(Opt::MotionBlur); v.fov = Get(Opt::Fov);
	v.invertY = On(Opt::InvertY); v.holdPrompts = On(Opt::HoldPrompts); v.slowParry = On(Opt::SlowParry);
	v.aimSpeed = Get(Opt::AimSpeed); v.aimAssist = Get(Opt::AimAssist) * 0.5f; v.leftShoulder = On(Opt::Shoulder);
	Tune().parryExtra = On(Opt::SlowParry) ? 0.100f : 0.f;
}
std::string Prefs::Encode() const
{
	std::string s;
	char b[64];
	for (int i = 0; i < kOpts; ++i) { const OptDef& d = GetOpt(static_cast<Opt>(i)); if (value[i] != d.def) { std::snprintf(b, sizeof(b), "%s=%.3f;", d.id, static_cast<double>(value[i])); s += b; } }
	for (int i = 0; i < kBinds; ++i)
	{
		const BindDef& d = GetBind(static_cast<Bind>(i));
		if (key[i] != d.key) { s += std::string("k.") + d.id + "=" + key[i] + ";"; }
		if (pad[i] != d.pad) { s += std::string("p.") + d.id + "=" + pad[i] + ";"; }
	}
	return s;
}
void Prefs::Decode(std::string_view text)
{
	Reset(); ResetKeys();
	while (!text.empty())
	{
		const size_t end = std::min(text.find(';'), text.size());
		const std::string_view item = text.substr(0, end);
		text.remove_prefix(std::min(end + 1, text.size()));
		const size_t eq = item.find('=');
		if (eq == std::string_view::npos || eq + 1 >= item.size()) { continue; }
		const std::string_view name = item.substr(0, eq);
		const std::string v(item.substr(eq + 1));
		if (name.size() > 2 && name[1] == '.' && (name[0] == 'k' || name[0] == 'p'))
		{
			bool clean = v.size() < 40;
			for (const char c : v) { clean = clean && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'); }
			if (!clean) { continue; }
			for (int i = 0; i < kBinds; ++i) { if (name.substr(2) == GetBind(static_cast<Bind>(i)).id) { (name[0] == 'k' ? key : pad)[i] = v; } }
			continue;
		}
		for (int i = 0; i < kOpts; ++i) { if (name == GetOpt(static_cast<Opt>(i)).id) { char* stop = nullptr; const float f = std::strtof(v.c_str(), &stop); if (stop != v.c_str()) { Set(static_cast<Opt>(i), f); } } }
	}
	// An action added since these keys were chosen may want a key that is already taken. The player's choice wins.
	static const char* spare[] = {"Y", "N", "U", "O", "I", "J", "L", "Comma", "Period", "Semicolon", "Five", "Six", "Seven", "Eight", "Nine"};
	for (int i = 0; i < kBinds; ++i)
	{
		if (key[i] != GetBind(static_cast<Bind>(i)).key || std::count(std::begin(key), std::end(key), key[i]) < 2) { continue; }
		for (const char* k : spare) { if (!std::count(std::begin(key), std::end(key), std::string(k))) { key[i] = k; break; } }
	}
	// Two actions on one key would make one of them unreachable, so a damaged set falls back.
	for (int i = 0; i < kBinds; ++i) { for (int k = i + 1; k < kBinds; ++k) { if (key[i] == key[k] || (!pad[i].empty() && pad[i] == pad[k])) { ResetKeys(); return; } } }
}

Pad Controls::Read(float dt, const Hands& h, const Game& g, const Prefs& p)
{
	const bool aiming = g.Aiming(), armed = IsRanged(g.duel.hero.Current());
	const auto on = [&](Bind b) { return h.down[static_cast<int>(b)]; };
	const auto hit = [&](Bind b) { const int i = static_cast<int>(b); return h.hit[i] || (h.down[i] && !was[i]); };
	Pad out;
	float x = h.moveX + (on(Bind::Right) ? 1.f : 0.f) - (on(Bind::Left) ? 1.f : 0.f), y = h.moveY + (on(Bind::Forward) ? 1.f : 0.f) - (on(Bind::Back) ? 1.f : 0.f);
	const float l = std::sqrt(x * x + y * y);
	if (l > 1.f) { x /= l; y /= l; }
	if (l > 0.12f) { out.move = YawDir(g.lens.yaw) * y + YawRight(g.lens.yaw) * x; }

	const float inv = p.On(Opt::InvertY) ? -1.f : 1.f;
	const auto curve = [](float v) { return v * (0.35f + 0.65f * v * v); };
	out.turn = h.mouseX * 0.09f * p.Get(Opt::Sensitivity) + curve(h.lookX) * 210.f * dt * p.Get(Opt::PadSensitivity);
	out.look = (h.mouseY * 0.09f * p.Get(Opt::Sensitivity) + curve(h.lookY) * 150.f * dt * p.Get(Opt::PadSensitivity)) * inv;
	if (aiming)
	{
		// Finer while she aims, and finer still for a stick that has found somebody.
		const float fine = p.Get(Opt::AimSpeed) * (h.gamepad && g.duel.foresight.foe >= 0 ? 1.f - 0.22f * p.Get(Opt::AimAssist) : 1.f);
		out.turn *= fine; out.look *= fine;
	}

	out.sprint = on(Bind::Sprint);
	out.jump = hit(Bind::Jump); out.jumpHeld = on(Bind::Jump);
	out.slide = hit(Bind::Slide); out.slideHeld = on(Bind::Slide);
	out.dodge = hit(Bind::Dodge); out.roll = hit(Bind::Roll);
	out.light = hit(Bind::Light); out.lightHeld = on(Bind::Light);
	out.heavy = hit(Bind::Heavy); out.heavyHeld = on(Bind::Heavy);
	out.guard = on(Bind::Guard); out.lock = hit(Bind::Lock);
	out.echo = hit(Bind::Echo); out.echoHeld = on(Bind::Echo);
	out.awaken = hit(Bind::Awaken); out.swap = hit(Bind::Swap); out.sheathe = hit(Bind::Sheathe);
	out.heal = hit(Bind::Heal); out.interact = hit(Bind::Interact);
	for (int i = 0; i < 4; ++i) { if (hit(static_cast<Bind>(static_cast<int>(Bind::Art1) + i))) { out.art = i; } }
	out.takedown = hit(Bind::Takedown); out.takedownHeld = on(Bind::Takedown); out.lure = hit(Bind::Lure);
	out.ranged = hit(Bind::Ranged); out.reload = hit(Bind::Reload);
	out.cycle = (hit(Bind::CycleNext) ? 1 : 0) - (hit(Bind::CyclePrev) ? 1 : 0);
	// A tap acts on release, holding opens the wheel.
	const auto Hold = [&](bool down, bool press, float& held, bool& tap, int wheel)
	{
		if (press) { held = 0.f; }
		else if (down && held >= 0.f) { held += dt; }
		if (down) { if (held >= kWheelHold) { out.wheel = wheel; } return; }
		if (held >= 0.f) { tap = held < kWheelHold; held = -1.f; }
	};
	const bool chord = h.gamepad && on(Bind::Guard), callPad = chord && !aiming && on(Bind::Interact), castPad = chord && on(Bind::Heavy);
	// One of the two at a time: whichever was down first has his hands, and the other is not heard until it is let go.
	const bool casting = elementHeld >= 0.f && (on(Bind::Element) || castPad);
	Hold(on(Bind::Mount) || callPad, !casting && (hit(Bind::Mount) || (callPad && hit(Bind::Interact))), mountHeld, out.mount, 2);
	const bool calling = mountHeld >= 0.f || out.mount;
	Hold(on(Bind::Element) || castPad, !calling && (hit(Bind::Element) || (castPad && hit(Bind::Heavy))), elementHeld, out.cast, 1);
	if (out.cast) { out.mount = false; }
	if (callPad) { out.interact = false; }
	if (castPad)
	{
		out.heavy = out.heavyHeld = false;
		// A third button, while both are still down, asks for the second form.
		if (hit(Bind::Jump) && !calling) { out.cast = out.castOther = true; out.wheel = 0; elementHeld = -1.f; }
		out.jump = out.jumpHeld = false;
	}
	if (out.cast && !h.gamepad && on(Bind::Guard)) { out.castOther = true; }
	if (out.wheel != 0) { out.pointX = h.mouseX + h.lookX * 900.f * dt; out.pointY = -h.mouseY - h.lookY * 900.f * dt; out.turn = out.look = 0.f; }
	if (h.gamepad && g.steed.state == Ride::Ridden && out.heavy) { out.takedown = true; out.heavy = false; }
	if (h.gamepad)
	{
		const bool wall = g.stride.OnWall(), slides = out.sprint && g.stride.gait == Gait::Ground && Len2D(g.stride.vel) > 450.f && !g.duel.InFight();
		if (out.dodge && (wall || slides || (chord && !g.duel.InFight()))) { out.dodge = false; out.slide = true; }
		if (chord && hit(Bind::Sprint)) { out.ranged = true; out.sprint = false; }
		if (aiming)
		{
			// Aiming with the left hand on the guard button, the usual pairs would throw stones and call horses.
			if (out.lock) { out.lock = false; out.shoulder = true; }
			if (out.interact) { out.interact = false; out.reload = true; }
		}
		if (chord && out.lock && !g.duel.InFight()) { out.lock = false; out.lure = true; }
		if (out.interact && g.mark.way != Way::None && g.prompt.verb == Verb::None) { out.interact = false; out.takedown = true; }
		// With nothing in reach the button heals. It loads an empty gun, or calls a missed blade back, once there is nothing left to heal.
		const Hero& hero = g.duel.hero;
		const bool well = hero.heals <= 0 || hero.hp >= hero.MaxHp(g.book) - 0.5f;
		// In a fight his own wounds come before a word to somebody else. Only somebody who lies there comes first.
		if (out.interact && g.prompt.verb == Verb::Ward && g.duel.InFight() && g.prompt.thing != static_cast<int>(Ability::SecondChance) && hero.heals > 0 && hero.hp < hero.MaxHp(g.book) * 0.5f) { out.interact = false; out.heal = true; }
		if (armed && out.interact && g.prompt.verb == Verb::None && well && (g.prog.quiver.undone[static_cast<int>(hero.Current())] > 0 || ReachRun::Missed(g.duel))) { out.interact = false; out.reload = true; }
		out.takedownHeld = out.takedownHeld || (on(Bind::Interact) && g.duel.hero.act == Act::Slay);
		if (on(Bind::Dodge) && (wall || g.stride.gait == Gait::Slide)) { out.slideHeld = true; }
		if (out.guard && out.echo && !(aiming && Sign(g.duel.hero.Current()).echo)) { out.awaken = true; out.echo = false; }
		if (out.guard && out.swap) { out.sheathe = true; out.swap = false; }
		if (out.interact && g.prompt.verb == Verb::None) { out.interact = false; out.heal = true; }
		const bool flick = g.lock.id >= 0 && std::fabs(h.lookX) > 0.75f;
		if (flick && !flicked) { out.cycle = h.lookX > 0.f ? 1 : -1; }
		if (std::fabs(h.lookX) < 0.35f) { flicked = false; }
		else if (flick) { flicked = true; }
	}
	for (int i = 0; i < kBinds; ++i) { was[i] = h.down[i]; }
	return out;
}
} // namespace ab
