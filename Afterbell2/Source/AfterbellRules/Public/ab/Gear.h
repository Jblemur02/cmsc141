#pragma once
#include "ab/Perks.h"
#include <set>
#include <string>
#include <vector>

namespace ab
{
/** In the order in which a region's four outposts award them. */
enum class GearSlot : uint8_t { Head, Bracers, Boots, Chest, Count };
constexpr int kGearSlots = static_cast<int>(GearSlot::Count);
enum class Weight : uint8_t { Light, Medium, Heavy };
/** One armor set for each region, in the order of the regional directory, and then the eight of the old schools: two samurai, a ronin, two shinobi, an oni, a fox and a warrior monk. */
enum class ArmorSet : uint8_t
{
	NightHeron, Mossweave, ReefGuard, Kilnplate, Snowmantle, HighSilk, Riverglass, Dunehide, FaultIron, Thorncoat, PrismMail, CrossingRobes,
	Benikura, Tsukihara, Nagare, Sumikage, Zakuro, Onigara, Shirabi, Hachisu, Count
};
constexpr int kSets = static_cast<int>(ArmorSet::Count);
constexpr int kRegionSets = static_cast<int>(ArmorSet::Benikura);   // those that the outposts give
inline bool OldSchool(ArmorSet s) { return s >= ArmorSet::Benikura && s < ArmorSet::Count; }
constexpr int kTopRank = 10;

struct SetDef { const char* id; const char* name; Weight weight; const char* two; const char* four; const char* piece[kGearSlots]; };
AFTERBELLRULES_API const SetDef& GetSet(ArmorSet s);
AFTERBELLRULES_API const char* SlotName(GearSlot s);
AFTERBELLRULES_API const char* WeightName(Weight w);

/** What a rank costs. Ingots are only asked for at the ranks that change how a piece looks. */
struct Cost { int silver = 0, salvage = 0, ingots = 0; };
AFTERBELLRULES_API Cost RankCost(int rank);

/** A charm, saddle or pouch. Each one is its own thing, with a number that is never used twice. */
struct Find
{
	uint32_t id = 0;
	uint8_t def = 0;                 // GetFind(def)
	int8_t rank = 0;
	bool locked = false;             // never salvaged
	bool stashed = false;            // at the shrines, not in the bag
	Traits traits;
	std::string from;                // "leader", or the name of the strongbox, guardian or stall it came from
	const FindDef& Def() const { return GetFind(def); }
	/** What its base function is worth at this rank. A place in a bag is whole, so a bag grows by one place a rank. */
	float Value() const { return Def().base == PerkKind::DeepBags ? Def().value + static_cast<float>(rank) : Def().value * (1.f + 0.03f * static_cast<float>(rank)); }
};
/** Where a find is worn. */
enum class Peg : uint8_t { CharmLeft, CharmRight, Saddle, Pouch, Count };
constexpr int kPegs = static_cast<int>(Peg::Count);
AFTERBELLRULES_API const char* PegName(Peg h);
inline FindKind KindOf(Peg h) { return h == Peg::Saddle ? FindKind::Saddle : h == Peg::Pouch ? FindKind::Pouch : FindKind::Charm; }

constexpr int kBag = 24;             // finds carried
constexpr int kStash = 96;           // finds kept at the shrines

/** Work a freed trader pays for. One at a time. */
enum class Job : uint8_t { Patrols, Elites, Parries, Elements, Takedowns, Count };
struct Contract
{
	Job job = Job::Count;         // Count while there is none
	int need = 0, have = 0;
	std::string from;                // the outpost that pays
	bool On() const { return job != Job::Count; }
	bool Done() const { return On() && have >= need; }
};

/** What everything worn comes to, after every cap. Two of these side by side are a comparison. */
struct Tally
{
	float protection = 0.f;          // share of a blow taken away
	float push = 1.f;                // how far a blow throws her
	float noise = 1.f;               // how far her steps carry
	float damage = 1.f;              // light attacks of the weapon in hand against an untouched one
	float heavy = 1.f;               // and its heavy ones
	float healing = 1.f;
	int bag = 0;
};

/** Everything Ren owns and wears. */
struct AFTERBELLRULES_API Wardrobe
{
	int8_t rank[kSets][kGearSlots];                 // -1 while the piece is not owned
	int8_t worn[kGearSlots];                        // the set worn in each slot, or -1
	int8_t edge[kWeapons];                      // rank of each weapon
	int silver = 0, salvage = 0, ingots = 0;
	int seals = 0;                              // each lets a smith raise one item by one tier
	uint32_t seed = 0x5EEDu;                    // set once for a game, so that its items always roll the same perks. Below 2^30, which a save keeps exactly
	Traits armor[kSets][kGearSlots];            // of owned pieces. The rest are rolled when asked for
	Traits arms[kWeapons];
	static constexpr int kOwnClothes = -2;      // in place of a set, where the piece worn does not show at all
	int8_t look[kGearSlots];                    // the set each slot is made to look like, -1 for the piece worn there, or kOwnClothes
	std::vector<Find> finds;
	uint32_t nextFind = 1;
	uint32_t hung[kPegs] = {};                 // ids of the finds worn, or 0
	std::set<std::string> claims;               // sources that give something once
	std::set<std::string> bought;               // offers taken since the traders last changed their stock
	int hunts = 0;                              // elites and leaders beaten, which decides when the next find drops
	int rematches = 0, contracts = 0, turns = 0; // `turns` grows whenever the traders change their stock
	Contract contract;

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

	// Rarity and perks.
	Traits Of(ArmorSet s, GearSlot g) const;
	Traits Of(Weapon w) const;
	/** The named effect of a piece, where it has one of its own. */
	static PerkKind Named(ArmorSet s, GearSlot g) { return s == ArmorSet::NightHeron && g == GearSlot::Head ? PerkKind::LastTrail : PerkKind::None; }
	static Rarity Base(GearSlot g) { return g == GearSlot::Chest ? Rarity::Epic : g == GearSlot::Boots ? Rarity::Rare : Rarity::Uncommon; }
	static Rarity Base(Weapon w) { return static_cast<Rarity>(GetArm(w).rarity); }
	uint32_t KeyOf(ArmorSet s, GearSlot g) const;
	uint32_t KeyOf(Weapon w) const;
	uint32_t KeyOf(const Find& f) const;
	/** Everything worn, and the weapon in hand, added up. 0 when nothing has it. */
	float Perk(PerkKind k, Weapon hand = Weapon::Count) const;
	bool Can(PerkKind k, Weapon hand = Weapon::Count) const { return Perk(k, hand) > 0.f; }
	// For whatever draws, looses and reloads.
	float DrawSway(Weapon w) const { return 1.f - std::min(Perk(PerkKind::SteadyDraw, w), 0.6f); }
	float ReloadTime(Weapon w) const { return 1.f - Perk(PerkKind::QuickReload, w); }
	float ShotSpeed(Weapon w) const { return 1.f + Perk(PerkKind::FastShot, w); }
	/** Guard that a finished reload gives back, on the beat or off it. */
	float ReloadGuard(Weapon w, bool onBeat) const { return Perk(PerkKind::ReloadGuard, w) + (onBeat ? Perk(PerkKind::TimedReload, w) : 0.f); }
	float HealTime() const { return 1.f - std::min(Perk(PerkKind::QuickStopper), 0.5f); }

	// Promotion. Rank, perks, look and mastery stay as they are.
	bool CanPromote(const Traits& t, Home h) const { return seals > 0 && t.rarity < Rarity::Legendary && t.deed >= DeedGoal(h, t); }
	bool Promote(ArmorSet s, GearSlot g, PerkKind pick);
	bool Promote(Weapon w, PerkKind pick);
	bool Promote(uint32_t find, PerkKind pick);
	int Offers(ArmorSet s, GearSlot g, PerkKind out[2]) const { return Offer(static_cast<Home>(g), KeyOf(s, g), Of(s, g), out, Named(s, g)); }
	int Offers(Weapon w, PerkKind out[2]) const { return Offer(HomeOf(w), KeyOf(w), Of(w), out); }
	int Offers(const Find& f, PerkKind out[2]) const { return Offer(HomeOf(f.Def().kind), KeyOf(f), f.traits, out); }

	// Finds.
	const Find* FindById(uint32_t id) const;
	Find* FindById(uint32_t id) { return const_cast<Find*>(static_cast<const Wardrobe*>(this)->FindById(id)); }
	int BagRoom() const { return kBag + static_cast<int>(Perk(PerkKind::DeepBags)); }
	int Carried() const;
	int Stashed() const { return static_cast<int>(finds.size()) - Carried(); }
	bool Hanging(uint32_t id) const { for (const uint32_t h : hung) { if (h == id && id != 0) { return true; } } return false; }
	/** Adds a new find. Where it went: 1 the bag, 2 the shrines, 0 nowhere, and then it was broken up. */
	int Gain(int def, Rarity r, uint32_t* id = nullptr, const Traits* as = nullptr);
	bool HangUp(uint32_t id, Peg where);
	/** False while a smaller bag and the shrines together could not hold everything. */
	bool TakeDown(Peg h);
	bool Lock(uint32_t id, bool on);
	/** False for anything locked or worn. Named armor and weapons cannot be broken up at all. */
	bool Salvage(uint32_t id);
	static int Worth(const Find& f);
	bool Stash(uint32_t id, bool away);
	bool CanRaise(const Find& f) const;
	bool Raise(uint32_t find);
	/** Whatever no longer fits in the bag goes to the shrines. */
	void Overflow();
	bool Fits() const { return static_cast<int>(finds.size()) <= BagRoom() + kStash; }

	/** How a slot should look: the set worn there or the one chosen to be seen, or -1 for his own clothes. */
	int Shown(GearSlot g) const;
	/** 0 to 3: the fittings that show at ranks 3, 6 and 10. */
	static int Fittings(int r) { return r >= 10 ? 3 : r >= 6 ? 2 : r >= 3 ? 1 : 0; }
	/** A set he owns the piece of, -1 to show what is worn, or kOwnClothes. */
	bool Pretend(GearSlot g, int set);

	Tally Sum(Weapon hand) const;
	/** The tier and perks a piece of a set comes with, whether it is owned or not. */
	Traits Fresh(ArmorSet s, GearSlot g) const { return Roll(static_cast<Home>(g), KeyOf(s, g), Base(g), Named(s, g)); }
	/** Fills in what a loaded wardrobe lacks and throws out what it cannot have. `mine` says which weapons are owned. */
	void Settle(const bool mine[kWeapons]);
private:
	bool Pay(const Cost& c);
	bool Take(Traits& t, Home h, uint32_t key, PerkKind pick, PerkKind named);
};
} // namespace ab
