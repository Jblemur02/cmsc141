#pragma once
#include "ab/Gear.h"
#include "ab/Tables.h"
#include <string>
#include <vector>

/** Where the eight sets of the old schools lie. The table is in GameEast.cpp, and so is everything that hands them out. */
namespace ab
{
class World;
struct Progress;
struct Model;
class Game;
enum class EastWay : uint8_t
{
	Box,      // an old armor box that stands at `x`, `y`
	Freed,    // worn by the captain of an outpost, and left behind when the place is free
	Chest,    // in the strongbox of an outpost, beside what else is in it
	Guardian, // kept by one of the twelve
	Shrine,   // behind a hidden shrine, for whoever prays there
	Watch     // carried by a patrol, for whoever breaks it
};
struct EastPlace
{
	ArmorSet set = ArmorSet::Count;
	GearSlot slot = GearSlot::Head;
	EastWay way = EastWay::Box;
	const char* of = "";       // the outpost, the guardian, the words of the shrine, or the patrol
	const char* where = "";    // for the gear page
	float x = 0.f, y = 0.f, yaw = 0.f;
	int silver = 0;            // what a smith wants for it
};
constexpr int kEastPlaces = (kSets - kRegionSets) * kGearSlots;
AFTERBELLRULES_API const EastPlace& GetEast(int i);
AFTERBELLRULES_API const EastPlace& GetEast(ArmorSet s, GearSlot g);
/** Whether he has done what it takes. A box is opened by hand, so for that it is always false. */
AFTERBELLRULES_API bool EastDone(const EastPlace& p, const Progress& prog, const World& world);
struct Fighter;
/** The set of the old schools that one of the garrison wears, or Count. So a player has seen it before he owns it. */
AFTERBELLRULES_API ArmorSet WornBy(const Game& g, const Fighter& f);
/** The old armor boxes near Ren, for Cast. */
void EastModels(const Game& g, std::vector<Model>& out);
} // namespace ab
