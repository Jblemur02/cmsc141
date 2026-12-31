#pragma once
#include "ab/MeleeSign.h"
#include "ab/RangedSign.h"
#include <string>

namespace ab
{
struct Forge;                        // Private/Forge.h: what a model is hammered from

/** Light, as the effects use it: 1 is white paper, 4 glows. */
struct Hue { float r = 1.8f, g = 1.4f, b = 4.6f; };
/** What falls off the blade while it moves. */
enum class Shed : uint8_t { None, Sparks, Embers, Drops, Petals, Leaves, Snow, Sand, Ink, Glints, Smoke, Count };
/** One layer of a sound: any sound by its name in Sounds(). */
struct SoundLayer { const char* sound = ""; float volume = 1.f, pitch = 1.f; };
/** A small habit of the hand that holds it, repeated while he stands still. */
struct ArmHabit
{
	float every = 7.f, takes = 0.f;  // seconds from one to the next, and how long one takes. Nothing happens at 0
	Vec3 lift;                       // where the hand goes, in cm: forward, to his right, up
	Vec3 turn;                       // how the weapon turns in it, in degrees: tip up, tip to his right, roll of the edge
	int beats = 1;                   // how often within one: 1 a single flourish, 3 a tapping
};
/** How a weapon looks and sounds while it is used. */
struct Accent
{
	bool own = false;                // set by the colleague who made it, so that the list knows
	Hue trail;                       // of the cut
	float broad = 0.45f;             // share of the blade that leaves it, from the tip
	float linger = 0.16f;            // seconds until it is gone
	Shed shed = Shed::None;
	SoundLayer impact[3];                 // sounded together. An empty one is silent
	SoundLayer release;                   // over the string, the lock or the throw of its family when a shot leaves. Empty: nothing more
	SoundLayer ready, off;                // the signature waits, and goes off
	Hue glow;                        // on the blade while the signature waits
	ArmHabit habit;
	Vec3 windup;                     // degrees he leans, turns and tilts further back before a blow
};
/** The weapon's own trial. Without `text` the family's counts how often the signature goes off in one fight unhurt. */
struct OwnTrial
{
	const char* text = nullptr;
	int goal = 0;                    // MeleeCall::Trial(value) reports towards it
	const char* finisher = nullptr;  // name of the second finisher it opens
	Modifier mods[2] = {{nullptr, nullptr, ModEffect::Sign, 1.f}, {nullptr, nullptr, ModEffect::Sign, 1.f}};
};
/** Everything that makes one weapon different from every other. */
struct ArmSheet
{
	MeleeSign sign;                  // melee weapons
	RangedSign shot;                 // the ones for which IsRanged() is true. The coin sling is one of them
	void (*look)(Forge&) = nullptr;
	Accent accent;
	OwnTrial trial;
};
/** Built once. The functions that fill it only assign: they must not ask any table. */
struct ArmBook
{
	std::vector<ArmSheet> all{static_cast<size_t>(kWeapons)};
	ArmSheet& Of(Weapon w) { return all[static_cast<size_t>(w)]; }
};
/** What was filled in for this weapon, with the defaults of its family and region for the rest. Muting does not change it. */
AFTERBELLRULES_API const ArmSheet& SheetOf(Weapon w);

/** How far a weapon is from being finished. The list in Docs/Weapons.md, the weapon page and the tests all ask here. */
struct Cover
{
	enum class State : uint8_t { Transforms, Real, Waits, Missing } state = State::Missing;
	const char* asks = "";           // tag of the thing in the world it can use
	bool known = true;               // and the world has such things
	bool look = false, accent = false, trial = false;    // its own, or borrowed from the family
	bool Works() const { return state == State::Transforms || state == State::Real; }
};
AFTERBELLRULES_API Cover CoverOf(Weapon w);
/** What the game answers for, in GameArms.cpp. */
std::vector<std::string> ThingsKnown();
/** The tags that the world answers. Whoever builds another kind of thing adds it here. */
AFTERBELLRULES_API std::vector<std::string>& WorldTags();
/** One plain sentence for the weapon page. Empty when the signature simply works. */
AFTERBELLRULES_API const char* SignNote(Weapon w);

/** The whole list as a table, for Docs/Weapons.md. `tool_weapons` writes it there. */
AFTERBELLRULES_API std::string WeaponList();

/** Who fills what: melee of the first shore, melee of the second shore with the coin sling, and the ranged weapons that are not core. */
enum class Shelf : uint8_t { First, Second, Ranged, Count };
AFTERBELLRULES_API std::vector<Weapon> OnShelf(Shelf s);
/** True for a weapon that has no art of its own yet, nor a trial of its own: it counts finishers, or full shots. */
bool PlainTrial(Weapon w);
/** Writes the trial, the modifiers and the name of the second finisher into a weapon's own table. */
void SignTrial(Weapon w, WeaponDef& d);
} // namespace ab
