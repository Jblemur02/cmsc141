#pragma once
#include "ab/Arsenal.h"
#include "ab/World.h"

// What a weapon that has to be found needs besides its quest: boards and signs, the things a smith asks for, hidden boxes, marks to shoot at, and the courses of the trials.
// Private/SourceKit.h fills this in, one entry for each call. World::Build puts the things up, and Game runs the courses.
namespace ab
{
class QuestLog;

/** A sign in the world, and what he makes of it. */
struct Clue { Vec3 at; const char* text = ""; };
/** One of the three things a smith asks for: what it is, where, and how it is come by: "lies", "climb", "dig", "cut", or "guarded:" and an encounter. */
struct Want3 { const char* what = ""; Vec3 at; const char* how = "lies"; };
/** Something to shoot at. It hangs at `at`, or swings that far to both sides of it in `period` seconds. `order` counts from 1 where the order matters. */
struct Target { Vec3 at; Vec3 swing; float period = 0.f; int order = 0; };
enum class TrialKind : uint8_t { Fight, Race, Climb, Puzzle };

struct SourceDef
{
	std::string id;                      // of its quest
	Found kind = Found::Hunt;
	Region region = Region::Crownreach;
	Weapon prize = Weapon::Count;
	std::string title;
	std::vector<Thing> things;           // what it puts up in the world
	std::string stone;                   // the trial stone among them
	std::string box;                     // the hidden box among them
	std::string encounter;               // the quarry, or whoever waits in the ring
	std::string guards;                  // who stands over what the smith wants
	std::string hunter;                  // a named hunter of the roads, as "crownreach-hunter", instead of an encounter
	std::string twist;                   // said once when the fight with the quarry begins
	std::string rule;                    // "", "order", "silent" or "wind"
	std::vector<Target> targets;
	std::vector<Vec3> course;            // the first point is where it begins
	TrialKind how = TrialKind::Race;
	Vec3 mark;                           // where he has to stand
	float seconds = 0.f;
	std::vector<std::string> faults;     // what was wrong with the call itself
};
/** How far from the middle of a target a shot still counts, and how far he may step from the mark. */
constexpr float kTargetWide = 52.f, kMarkWide = 520.f;
inline Vec3 TargetAt(const Target& t, float clock) { return t.period > 0.f ? t.at + t.swing * std::sin(clock * 6.2831853f / t.period) : t.at; }
/** Puts up what the sources need. */
AFTERBELLRULES_API void Furnish(World& w, const std::vector<SourceDef>& sources);
/** The same for everything the regions have declared. World::Build calls it when all the places stand. */
void Furnish(World& w);
/** Finds the weapon of every outpost and gives it a rack of its own beside the strongbox. */
void Racks(World& w);
/** What is wrong with the sources: places nobody can stand at, targets nobody can see, prizes that are given twice or belong elsewhere. Solids have to be built. */
AFTERBELLRULES_API std::vector<std::string> SourceFaults(const QuestLog& q, const World& w);
} // namespace ab
