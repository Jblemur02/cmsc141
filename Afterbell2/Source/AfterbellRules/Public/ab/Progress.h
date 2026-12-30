#pragma once
#include "ab/Gear.h"
#include "ab/Steed.h"
#include "ab/Tables.h"
#include <bitset>
#include <map>
#include <set>
#include <string>

namespace ab
{
constexpr int kMaxLevel = 240;
constexpr int kHiddenShrines = 116; // 58 on each shore
constexpr int kMasteryFoes = 5;

/** Three challenges per trophy. Kept through death and unequipping. */
struct Mastery
{
	int foes = 0;          // beaten with the unique heavy
	bool counter = false;  // countered an elite
	int best = 0;          // best result in the weapon trial
	int modifier = 0;      // 0 none, 1 or 2
	bool alternate = true; // use the alternate finisher once it is earned
	bool TrialDone(Weapon w) const { return best >= GetWeapon(w).trialGoal; }
	bool Done(Weapon w) const { return foes >= kMasteryFoes && counter && TrialDone(w); }
};

/** `at` is the id of the step he is on, so a quest can gain steps later without moving anybody. The last three are for steps that move something: where a herd was left, how far somebody has come along his road, and where things were set down. */
struct QuestSave { int step = 0; bool done = false; std::set<std::string> got; std::string at; Vec3 spot; int along = 0; std::map<std::string, Vec3> lies; };
struct Pin { Vec3 pos; int kind = 0; };
enum class Ending : uint8_t { None, KeepMemories, TakeSister };

/** Everything that survives a session. Skill points are always derived from this, never stored, so no reward can count twice. */
struct AFTERBELLRULES_API Progress
{
	int level = 0, xp = 0;                      // level-ups gained, and progress to the next
	uint32_t bosses = 0, bells = 0;             // bit per boss and per region
	std::set<std::string> shrines, hidden, lookouts, notes, rescued, trials, stops, cleared;
	Weapon slots[2] = {Weapon::Refrain, Weapon::Count};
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
	std::set<std::string> looted, freed, keys;  // outposts: strongbox claimed, liberated, and strongbox keys in hand
	Wardrobe wardrobe;
	std::map<std::string, std::string> chosen;  // what he decided, for good: the choice and the side he took
	std::set<std::string> facts;                // what has happened in the world and belongs to no single step

	static int CostOf(int levelIndex) { return 150 + 18 * levelIndex / 5; }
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
	int Points() const { return 2 + 2 * level + 5 * BossCount() + static_cast<int>(hidden.size()); }
	bool Equip(int slot, Weapon w);
	static int Bits(uint32_t v) { int n = 0; for (; v; v &= v - 1u) { ++n; } return n; }
};

constexpr int kSaveVersion = 4;
/** Text form of a save: a header with the version and checksum, then the payload. Used by slots and by export. */
AFTERBELLRULES_API std::string EncodeSave(const Progress& p, const SkillBook& book);
/** Leaves the outputs untouched and explains why when the text is damaged, foreign or from a newer build. */
AFTERBELLRULES_API bool DecodeSave(std::string_view text, Progress& p, SkillBook& book, std::string& error, int* droppedSkills = nullptr);
/** Main slot first, then the backup. Returns 0 for main, 1 for backup, -1 when neither can be read. */
AFTERBELLRULES_API int DecodeBest(std::string_view main, std::string_view backup, Progress& p, SkillBook& book, std::string& error);
} // namespace ab
