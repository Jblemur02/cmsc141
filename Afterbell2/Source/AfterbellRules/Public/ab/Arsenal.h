#pragma once
#include "ab/Tables.h"

namespace ab
{
/** How a weapon is come by. */
enum class Found : uint8_t { Start, Core, Trophy, Outpost, Quest, Hunt, Commission, Cache, Marksman, Trial };
/** One line of the catalogue of 150. */
struct ArmEntry
{
	const char* number;    // "W012"
	const char* id;        // "dockhands_friend", also the id in WeaponDef and in saves
	const char* name;
	const char* family;    // "Cudgel"
	Region region;
	const char* source;    // "Lantern Quay"
	Found found;
	int rarity;            // 0 common to 4 legendary
	bool ranged;
	const char* signature;
};
/** What every weapon of a kind has in common, measured against the one it is carried and swung like. */
struct FamilyDef
{
	const char* name;
	Weapon kin;            // one of the first thirteen
	float reach, pace, force;
	const char* sound;
	int hands;             // as in WeaponDef
	float stance;
};
AFTERBELLRULES_API const ArmEntry& GetArm(Weapon w);
AFTERBELLRULES_API const FamilyDef& GetFamily(Weapon w);
/** The weapon of the first thirteen whose grip and carry this one shares. */
AFTERBELLRULES_API Weapon KinOf(Weapon w);
/** Weapon::Count when nothing has that id. */
AFTERBELLRULES_API Weapon FindArm(const std::string& id);
/** Adds the 137 weapons after the first thirteen to the table. */
void AddArms(std::vector<WeaponDef>& w);
} // namespace ab
