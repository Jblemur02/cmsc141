#pragma once
#include "ab/Arsenal.h"

namespace ab
{
/** What a shot uses up. Stones lie everywhere, shot has to be bought. Chakrams use nothing: they come back. */
enum class Ammo : uint8_t { None, Arrow, Bolt, Knife, Stone, Shot, Dart, Count };
constexpr int kAmmos = static_cast<int>(Ammo::Count);
struct AmmoDef
{
	const char* id;
	const char* name;      // "Arrow"
	const char* plural;    // "Arrows"
	int capacity;          // before anything she wears
	int training;          // a shrine fills up to this many
	int lot, price;        // a bundle at a stall, and what it costs in silver
	bool recover;          // sticks where it lands and can be pulled out again
};
AFTERBELLRULES_API const AmmoDef& GetAmmo(Ammo a);

/** How a ranged weapon is held, drawn and aimed. */
enum class Style : uint8_t { None, Shortbow, Bow, Longbow, Greatbow, Crossbow, Musket, Sling, Thrown, Chakram, Tube, Count };
constexpr int kStyles = static_cast<int>(Style::Count);
struct RangedDef
{
	Style style = Style::None;
	Ammo ammo = Ammo::None;
	float raise = 0.2f;             // seconds to bring it up
	float draw = 0.f;               // seconds to a full pull. 0 fires at a touch
	float recover = 0.3f;           // seconds after a shot before the next pull
	float control = 0.6f;           // share of her walking speed while she aims
	float speed = 5000.f, fall = 800.f;   // cm/s at a full pull, and how fast the flight drops
	float reach = 5000.f;           // up to here it flies to the reticle, beyond that it falls short
	float damage = 30.f, guard = 12.f, push = 90.f;
	float steady = 0.f;             // share added by a full pull held still
	float sway = 1.4f, settle = 0.8f;     // degrees the aim wanders, and seconds until it rests
	float quiet = 3000.f;           // an unaware guard can be defeated without a sound up to here
	float report = 0.f;             // the shot itself is heard this far
	float armour = 0.35f;           // share of the damage that goes through plate
	int pierce = 0;                 // bodies it passes
	int stages = 0;                 // of the reload
	float stage[4] = {};
	const char* part[4] = {"", "", "", ""};
	bool mounted = false;           // can be used from the saddle
	bool blunt = false;             // puts to sleep instead of killing
};
/** Style::None for everything that is not fired or thrown. */
AFTERBELLRULES_API const RangedDef& GetRanged(Weapon w);
inline bool IsRanged(Weapon w) { return w != Weapon::Count && GetRanged(w).style != Style::None; }
/** The ranged slot takes every ranged weapon, the two others only trophies of that kind. */
inline bool FitsSlot(int slot, Weapon w) { return slot == 2 ? IsRanged(w) : (!IsRanged(w) || IsTrophy(w)); }
/** Drawn by hand: the pull decides how hard it hits. */
inline bool Pulls(Style s) { return s == Style::Shortbow || s == Style::Bow || s == Style::Longbow || s == Style::Greatbow || s == Style::Sling; }
inline bool Throws(Style s) { return s == Style::Thrown || s == Style::Chakram || s == Style::Tube; }
AFTERBELLRULES_API const char* StyleName(Style s);
/** One line on how the family is used, for the weapon menu. */
AFTERBELLRULES_API const char* StyleText(Style s);
/** The eight that every player can find first. -1 for the others. */
AFTERBELLRULES_API int CoreIndex(Weapon w);
constexpr int kCoreRanged = 8;
/** Sets the mastery trial and the two modifiers of a ranged weapon. */
void RangedTrial(Weapon w, WeaponDef& d);

/** What is in her pouches and what is in the barrels. Kept in the save, so nothing is ever loaded for free. */
struct Quiver
{
	int count[kAmmos] = {};
	uint8_t undone[kWeapons] = {};   // stages of the reload still missing. 0 is ready
	bool lure = false;               // the sling throws to be heard, not to hurt
	bool left = false;               // the shoulder she looks over
	int& Of(Ammo a) { return count[static_cast<int>(a)]; }
	int Of(Ammo a) const { return count[static_cast<int>(a)]; }
};

/** Multipliers that gear and skills may change. 1 leaves everything as it is. */
struct RangedMods
{
	float draw = 1.f;       // seconds of the pull
	float sway = 1.f;       // how far the aim wanders
	float speed = 1.f;      // of the projectile
	float reload = 1.f;     // seconds of every stage
	float guard = 1.f;      // damage taken during a reload is divided by it, and from 1.5 a light blow does not interrupt
	float capacity = 1.f;   // of every pouch
};

/** The state of the weapon in her hands. */
struct AimState
{
	float raise = 0.f;               // 0..1 on its way to the shoulder
	float pull = 0.f, full = 0.f;    // 0..1, and seconds at a full pull
	float steady = 0.f;              // 0..1
	float recover = 0.f;
	float spread = 0.f;              // degrees the reticle wanders now
	float yaw = 0.f, pitch = 0.f;    // where it has wandered to
	float wave = 0.f;
	float load = 0.f, span = 0.f;    // time into the stage of a reload, and its length
	float away = 0.f;                // seconds until a thrown disc is given up
	bool hip = false;                // loosed without looking along it
	bool ring = false;               // an echo charge waits in the barrel
	bool pressed = false, tap = false, blocked = false;
	int row = 0, tally = 0, clean = 0;   // throws in a row, and counts for the trials
	float sinceShot = 9.f, sinceRoll = 9.f, sinceGallop = 9.f, sinceBrake = 9.f;
	bool rolled = false, galloped = false;   // the bolt was kept through a roll, and the horse is at a gallop
	bool fresh = false;              // nothing loosed since the gallop began
	int note = 0; float noteT = 9.f; // one thing a signature wants to remember, and since when
	float look = 0.f;                // degrees above level that she looks
	int part = 0;                    // the stage of the reload she is at
	float held = 0.f;                // seconds the weapon has been looked along without a shot
	bool stepped = false;            // the step that a dodge allows has been taken
};
/** Seconds a soldier needs to load, and how much more a blow does to him meanwhile. */
constexpr float kFoeReload = 3.4f, kReloadHurt = 1.35f;

/** What a shot would do if it left now. */
enum class Fate : uint8_t { None, Empty, Unloaded, Far, Cover, Turned, Hit, Break, Kill, Quiet, Lure };
AFTERBELLRULES_API const char* FateText(Fate f);
/** The second place that has one, for the weapon page. Empty for most. */
AFTERBELLRULES_API const char* AlsoFrom(Weapon w);
struct Foresight
{
	Fate fate = Fate::None;
	int foe = -1;
	Vec3 mark;                       // the point under the reticle, wandering included
	Vec3 land;                       // where the flight ends
	float share = 0.f;               // of the health that is left
	const char* why = "";            // what resists
	const char* hint = "";           // what a learned skill does with it
};
} // namespace ab
