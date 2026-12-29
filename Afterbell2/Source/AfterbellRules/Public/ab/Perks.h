#pragma once
#include "ab/Tables.h"
#include <string>
#include <string_view>

namespace ab
{
enum class Rarity : uint8_t { Common, Uncommon, Rare, Epic, Legendary, Count };
constexpr int kRarities = static_cast<int>(Rarity::Count);
struct RarityDef
{
	const char* id;
	const char* name;
	int pips;                        // how many marks its symbol carries, so that color is never needed to read it
	int salvage;                     // what a find of this tier breaks into
	int price;                       // what a trader asks, or 0 where none is sold
};
AFTERBELLRULES_API const RarityDef& GetRarity(Rarity r);

/** Where a perk may live. The four armor slots come first, in the order of GearSlot. */
enum class Home : uint8_t
{
	Head, Bracers, Boots, Chest, Charm, Saddle, Pouch,
	Blades, Knives, Polearms, Heavy, Chains, Shields, Bows, Crossbows, Muskets, Thrown, Count
};
constexpr int kHomes = static_cast<int>(Home::Count);

enum class PerkKind : uint8_t
{
	None,
	Tracks, Overlooked, Nerve, Unmask, Opener, LastTrail, SecondLook,                                  // headgear
	SteadyDraw, QuickHands, SteadyHeart, BackOnGuard, Riposte, WideParry, Returned,                    // bracers
	SoftLanding, Grip, SureFall, QuickStep, SoftSteps, HardLanding,                                    // boots
	Footing, Temper, Warded, Unshaken, ThickHide, LastPlate,                                           // chest
	WideFire, DeepFrost, LongCharge, FarLeap, MoreLeaps, QuickBreath, RainInHand,                      // charms
	FireHeat, FrostHold, StormHeat, WindPush,                                                          // what a plain charm does
	LightRein, LongGallop, SaddleEdge, DeepBags, HighGirth, CloseAtHeel, Trample,                      // saddles
	StoneLoop, QuickStopper, PickingHand, StrongHerb, FifthDose, WalkingDose, CleanWater,              // pouches
	KeenLight, HeavyHand, Sunder, LongReach, QuickWind, Unseen, FirmGuard, Shove,                      // weapons
	KeenShot, ShotGuard, FastShot, QuickReload,                                                        // anything that looses
	KillHeal, Finishers, Openings, HeavyGuard, Pierce, ReloadGuard,
	Flow, DoubleCut, GroundWave, Shockwave, Drag, Turtle, NextMark, Pin, TimedReload, Skip,            // named effects of weapons
	Count
};
constexpr int kPerks = static_cast<int>(PerkKind::Count);
enum class PerkTier : uint8_t { Base, Minor, Major, Legend };
struct PerkDef
{
	const char* id;
	const char* name;
	const char* text;                // # stands for the value
	PerkTier tier;
	float value;                     // what one of them adds
	float show;                      // multiplier for the number in the text
};
AFTERBELLRULES_API const PerkDef& GetPerk(PerkKind k);
/** The sentence with its number filled in. `value` replaces the usual one, for the base function of a find. */
AFTERBELLRULES_API std::string PerkLine(PerkKind k, float value = -1.f);

struct PerkPool
{
	const char* name;                // "Blades"
	const char* deed;                // what its trial asks for
	int goal[kRarities];             // how much of it, by the tier wanted
	PerkKind minor[6];               // None ends the list
	PerkKind major[4];
	PerkKind legend;
};
AFTERBELLRULES_API const PerkPool& GetPool(Home h);
AFTERBELLRULES_API bool Allowed(Home h, PerkKind k);

/** What sets one item apart from others of its kind. Rank is kept elsewhere: the two never touch. */
struct Traits
{
	Rarity rarity = Rarity::Count;   // Count while nobody has looked at it yet
	PerkKind perk[3] = {PerkKind::None, PerkKind::None, PerkKind::None}; // two minor, one major
	PerkKind legend = PerkKind::None;
	uint16_t deed = 0;               // progress in the trial for the next tier
	bool Set() const { return rarity != Rarity::Count; }
	bool Has(PerkKind k) const { return k != PerkKind::None && (perk[0] == k || perk[1] == k || perk[2] == k || legend == k); }
};
/** A stable number for an item. The same item in the same game always rolls the same perks. */
AFTERBELLRULES_API uint32_t ItemKey(std::string_view id, uint32_t seed);
/** Perks an item starts with. `named` replaces the pool's named effect. */
AFTERBELLRULES_API Traits Roll(Home h, uint32_t key, Rarity r, PerkKind named = PerkKind::None);
/** The perks a smith offers for the next tier: two, or the one named effect at the last step. Returns how many. */
AFTERBELLRULES_API int Offer(Home h, uint32_t key, const Traits& t, PerkKind out[2], PerkKind named = PerkKind::None);
/** Puts back what a damaged save broke. Leaves sound traits alone. */
AFTERBELLRULES_API void Mend(Traits& t, Home h, uint32_t key, Rarity base, PerkKind named = PerkKind::None);
AFTERBELLRULES_API int DeedGoal(Home h, const Traits& t);

/** One row of the weapon catalog, made by Tools/make_gear_table.py. */
struct ArmDef { const char* id; const char* key; const char* family; const char* region; const char* source; Home home; Rarity base; };
AFTERBELLRULES_API int ArmCount();
AFTERBELLRULES_API const ArmDef& ArmAt(int i);
/** By catalog number, by id or by name: "W010", "toll_glaive" and "Toll Glaive" are the same weapon. Null when unknown. */
AFTERBELLRULES_API const ArmDef* FindArm(std::string_view id);
AFTERBELLRULES_API const ArmDef* ArmOf(Weapon w);
AFTERBELLRULES_API Home HomeOf(Weapon w);

enum class FindKind : uint8_t { Charm, Saddle, Pouch, Count };
struct FindDef { const char* id; const char* name; FindKind kind; PerkKind base; float value; };
AFTERBELLRULES_API int FindCount();
AFTERBELLRULES_API const FindDef& GetFind(int i);
inline Home HomeOf(FindKind k) { return static_cast<Home>(static_cast<int>(Home::Charm) + static_cast<int>(k)); }
} // namespace ab
