#pragma once
#include "ab/Gear.h"
#include "ab/Ranged.h"
#include "ab/Steed.h"
#include "ab/Tables.h"
#include <algorithm>
#include <bitset>
#include <map>
#include <set>
#include <string>

namespace ab
{
constexpr int kMaxLevel = 480;
constexpr int kHiddenShrines = 116;         // 58 to a shore
constexpr int kMasteryFoes = 5;

/** Three challenges per trophy. Kept through death and unequipping. */
struct Mastery
{
	int foes = 0;          // beaten with the unique heavy
	bool counter = false;  // countered an elite
	int best = 0;          // best result in the weapon trial
	int modifier = 0;      // 0 none, 1 or 2
	bool alternate = true; // use the alternate finisher once it is earned
	int kept = 0;          // what its signature remembers for good (SignMemory::kept)
	bool TrialDone(Weapon w) const { return best >= GetWeapon(w).trialGoal; }
	bool Done(Weapon w) const { return foes >= kMasteryFoes && counter && TrialDone(w); }
};

/** `at` is the id of the step he is on, so a quest can gain steps later without moving anybody. The last three are for steps that move something: where a herd was left, how far somebody has come along his road, and where things were set down. */
struct QuestSave { int step = 0; bool done = false; std::set<std::string> got; std::string at; Vec3 spot; int along = 0; std::map<std::string, Vec3> lies; };
struct Pin { Vec3 pos; int kind = 0; };
enum class Ending : uint8_t { None, KeepMemories, TakeSister };

/** What is remembered of one group on the roads. Who walks in it follows from its kind and the night it set out. */
struct PartySave { std::string band, lane; int turn = 0, way = 1, duty = 0; uint32_t alive = 0u, away = 0u; float at = 0.f, wait = 0.f; Vec3 seen; bool thanks = false; };
struct ErrandSave { std::string party, camp; int man = 0; Vec3 pos, seen; bool help = true; };

/** Everything that survives a session. Skill points are always derived from this, never stored, so no reward can count twice. */
struct AFTERBELLRULES_API Progress
{
	int level = 0, xp = 0;                      // level-ups gained, and progress to the next
	uint32_t bosses = 0, bells = 0;             // bit per boss and per region
	std::set<std::string> shrines, hidden, lookouts, notes, rescued, trials, stops, cleared;
	Weapon slots[2] = {Weapon::Refrain, Weapon::Count};
	Weapon ranged = Weapon::Count;              // the third slot, for whatever is drawn, loaded or thrown
	Quiver quiver;                              // arrows, bolts, shot, and what is loaded
	std::bitset<kWeapons> arms;                 // everything in hand that is neither Refrain nor a trophy
	int arts[4] = {-1, -1, -1, -1};
	Mastery mastery[kWeapons];
	std::map<std::string, QuestSave> quests;
	std::string tracked;
	std::vector<Pin> pins;
	Vec3 safe;
	float safeYaw = 0.f;
	std::string rest;                           // last shrine rested at
	Ending ending = Ending::None;
	double seconds = 0.0;
	int deaths = 0;
	bool introSeen = false;
	uint32_t elements = 1u;                     // one bit each. Lightning is Ren's from the start
	Element element = Element::Lightning;
	int used[kElements] = {};                   // encounters each power has helped to win
	uint32_t mounts = 1u;                       // Sable needs no unlocking
	Mount mount = Mount::Sable;
	bool called = false;                        // has whistled at least once
	std::set<std::string> buried;               // roads uncovered with an old map
	std::string post;                           // the safe post the horse was sent ahead to, if any
	bool crossed = false;                       // has walked the aqueduct to the second shore
	std::set<std::string> marks;                // bowls lit, gates raised and fords crossed for good
	std::set<std::string> crafted;              // mended, opened, spliced and brought home, and the spare parts in between
	Weapon master = Weapon::Count;              // the one trophy that has an edge from a field workshop without being mastered
	std::set<std::string> looted, freed, keys;  // outposts: strongbox claimed, liberated, and strongbox keys in hand
	std::set<std::string> racks;                // outposts whose own weapon is gone from its rack
	std::set<std::string> met;                  // outposts he has been at. The collection then says where exactly their weapon is
	Wardrobe wardrobe;
	std::map<std::string, std::string> chosen;  // what he decided, for good: the choice and the side he took
	std::set<std::string> facts;                // what has happened in the world and belongs to no single step
	float hour = 15.f;                          // of the day, 0 to 24
	int night = 0;                              // grows with every rest and every dusk
	std::map<std::string, PartySave> parties;   // written just before a save
	std::vector<ErrandSave> errands;
	std::map<std::string, float> alerts;        // outposts that were warned, in seconds left
	float quiet = 0.f;                          // seconds of peace that a fight on the road has earned
	std::set<std::string> hunted;               // named hunters beaten, and their signs read
	std::set<std::string> broken;               // street watches beaten since the last rest. They have paid already

	/**
	 * Experience for the next level. It climbs by 22 a level and stays at 1600 from the 65th on.
	 * The twelve lands pay 26,800 once for their 116 quests, 5,600 for bells, shrines and lookouts, 17,300 for each round of the patrols
	 * and 68,100 for all 48 garrisons. Someone who ends the story with every quest that tells one, half the errands for a weapon, 20
	 * guardians, 12 mastered weapons, half the hidden shrines, 8 trials, each patrol met twice and six garrisons in ten freed has earned
	 * about 125,000, plus 12 levels from the trials, which pay by the level. That is some 119 levels: 238 points from levels, 100 from
	 * guardians, 58 from shrines and the 4 that everyone gets make 400 of 1,200. test_progress adds it up again from the real world.
	 * The story with little else holds about 230. Doing everything there is once stops near 650. Rematches (2.5 levels) and trials (1.5) fill the rest in free roam.
	 */
	static int CostOf(int levelIndex) { return std::min(1600, 200 + 22 * levelIndex); }
	/** Returns how many levels were gained. */
	int AddXp(int amount);
	bool Has(Boss b) const { return (bosses >> static_cast<int>(b)) & 1u; }
	bool Owns(Weapon w) const { return w == Weapon::Refrain || (w != Weapon::Count && (IsTrophy(w) ? Has(static_cast<Boss>(static_cast<int>(w) - 1)) : arms.test(static_cast<size_t>(w)))); }
	/** True only the first time. Trophies come from their guardians alone. */
	bool Grant(Weapon w);
	/** True only for the first victory. */
	bool AwardBoss(Boss b);
	int BossCount() const { return Bits(bosses); }
	bool RegionBeaten(Region r) const { return Has(GetRegion(r).bosses[0]) || Has(GetRegion(r).bosses[1]); }
	bool Rung(Region r) const { return (bells >> static_cast<int>(r)) & 1u; }
	int OuterBells() const { return Bits(bells & 31u); }
	/** The five bells of the far shore, without the one at Stillwater Reach. */
	int FarBells() const { return Bits((bells >> kShoreRegions) & 31u); }
	bool Has(Element e) const { return (elements >> static_cast<int>(e)) & 1u; }
	bool Has(Mount m) const { return (mounts >> static_cast<int>(m)) & 1u; }
	int Points() const { return 2 + (crossed ? 2 : 0) + 2 * level + 5 * BossCount() + static_cast<int>(hidden.size()); }
	/** The aqueduct calls this. True only the first time, when it also brings two points. */
	bool Cross() { if (crossed) { return false; } crossed = true; return true; }
	/** Slot 2 is the ranged one. A weapon that is already in another slot changes places. */
	bool Equip(int slot, Weapon w);
	Weapon& Slot(int s) { return s == 2 ? ranged : slots[s]; }
	static int Bits(uint32_t v) { int n = 0; for (; v; v &= v - 1u) { ++n; } return n; }
};

constexpr int kSaveVersion = 4;
/** Text form of a save: a header with the version and checksum, then the payload. Used by slots and by export. */
AFTERBELLRULES_API std::string EncodeSave(const Progress& p, const SkillBook& book);
/** Leaves the outputs untouched and explains why when the text is damaged, foreign or from a newer build. */
AFTERBELLRULES_API bool DecodeSave(std::string_view text, Progress& p, SkillBook& book, std::string& error, int* droppedSkills = nullptr);
/** Main slot first, then the backup. Returns 0 for main, 1 for backup, -1 when neither can be read. */
AFTERBELLRULES_API int DecodeBest(std::string_view main, std::string_view backup, Progress& p, SkillBook& book, std::string& error, int* droppedSkills = nullptr);
} // namespace ab
