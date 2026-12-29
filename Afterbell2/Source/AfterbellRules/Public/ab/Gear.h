#pragma once
#include "ab/Tables.h"

namespace ab
{
/** In the order in which a region's four outposts award them. */
enum class GearSlot : uint8_t { Head, Bracers, Boots, Chest, Count };
constexpr int kGearSlots = static_cast<int>(GearSlot::Count);
enum class Weight : uint8_t { Light, Medium, Heavy };
/** One armor set for each region, in the order of the regional directory. */
enum class ArmorSet : uint8_t { NightHeron, Mossweave, ReefGuard, Kilnplate, Snowmantle, HighSilk, Riverglass, Dunehide, FaultIron, Thorncoat, PrismMail, CrossingRobes, Count };
constexpr int kSets = static_cast<int>(ArmorSet::Count);
constexpr int kTopRank = 10;

struct SetDef { const char* id; const char* name; Weight weight; const char* two; const char* four; const char* piece[kGearSlots]; };
AFTERBELLRULES_API const SetDef& GetSet(ArmorSet s);
AFTERBELLRULES_API const char* SlotName(GearSlot s);
AFTERBELLRULES_API const char* WeightName(Weight w);

/** What a rank costs. Ingots are only asked for at the ranks that change how a piece looks. */
struct Cost { int silver = 0, salvage = 0, ingots = 0; };
AFTERBELLRULES_API Cost RankCost(int rank);

/** Everything Ren owns and wears. */
struct AFTERBELLRULES_API Wardrobe
{
	int8_t rank[kSets][kGearSlots];                 // -1 while the piece is not owned
	int8_t worn[kGearSlots];                        // the set worn in each slot, or -1
	int8_t edge[kWeapons];                      // rank of each weapon
	int silver = 0, salvage = 0, ingots = 0;

	Wardrobe();
	bool Owns(ArmorSet s, GearSlot g) const { return rank[static_cast<int>(s)][static_cast<int>(g)] >= 0; }
	/** False when it is already owned: named pieces are never granted twice. */
	bool Grant(ArmorSet s, GearSlot g);
	bool Wear(ArmorSet s, GearSlot g);
	void Doff(GearSlot g) { worn[static_cast<int>(g)] = -1; }
	int Count(ArmorSet s) const;
	bool Two(ArmorSet s) const { return Count(s) >= 2; }
	bool Four(ArmorSet s) const { return Count(s) >= 4; }
	bool CanRaise(ArmorSet s, GearSlot g) const;
	bool Raise(ArmorSet s, GearSlot g);
	bool CanHone(Weapon w) const;
	bool Hone(Weapon w);
	float Bite(Weapon w) const { return 1.f + 0.03f * static_cast<float>(edge[static_cast<int>(w)]); }
	/** Share of a blow that one piece takes, or everything worn. */
	static float Guard(ArmorSet s, GearSlot g, int rank);
	float Protection() const;
	/** Heavier pieces keep her on her feet. */
	float Poise() const;
	/** How far her steps carry against bare cloth. */
	float Loudness() const;
};
} // namespace ab
