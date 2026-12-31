#pragma once
#include "QuestKit.h"
#include "ab/Sources.h"

/**
 * The five ways a weapon is come by besides a quest of its own and a rack in an outpost. Call them from Quests<Region>.cpp, once for each weapon of the catalogue that is found that way.
 * Each makes a whole quest with its journal line, its marker, its reward and what a shrine restores, and puts up everything it needs in the world: boards, signs, boxes, marks.
 * Only fights have to be declared in Places<Region>.cpp. What a builder has made can be changed right after the call: q.defs.back() is its quest (when, thanks, change, xp).
 * test_sources checks every call and says what is wrong with it: a place nobody can stand at, a target nobody can see, a prize that belongs elsewhere.
 * Ids are at most 38 letters, texts at most 130, and names of things at most 34.
 */
namespace ab::kit
{
/**
 * A paper on a board, two or three signs, and a quarry in its lair. The marker stays where the trail was last seen, so the texts have to say where to look next.
 * `encounter` is declared in the Places file and is only out while the hunt is on. Or it is the named hunter of the region, as "crownreach-hunter": then he has signs of his own beside the road, and `clues` may be empty.
 * `twist` is said once, when the fight begins.
 */
void Bounty(QuestLog& q, const World& w, const char* id, Region r, Weapon prize, const char* title, const char* paper, Vec3 board, std::vector<Clue> clues, const char* encounter, const char* twist);
/**
 * Exactly three things for a smith. `how`: "lies" and "climb" are picked up, "dig" and "cut" say so, and "guarded:<encounter>" lies where those stand: beaten or robbed, both will do.
 * What he says when he is asked is made from the three names, unless q.folk.Ask(id, ...) was called before this. `done` is what he says when he has all of it.
 */
void Commission(QuestLog& q, const World& w, const char* id, Region r, Weapon prize, const char* title, const char* smith, std::vector<Want3> wants, const char* done);
/**
 * Signs that anyone may come across, and a box. Whoever reads the first one has the rest in his journal, and whoever stumbles over the box needs none of them.
 * `key`: "" any time, "low-tide", "night", "wind" or "still": the box can only be opened then, and it says so.
 */
void Cache(QuestLog& q, const World& w, const char* id, Region r, Weapon prize, const char* title, std::vector<Clue> signs, Vec3 at, const char* key);
/**
 * Targets to shoot from one mark, in so many seconds. Whoever has nothing that flies is lent a bow, and rounds are lent to everybody. It can be done again; the first time pays.
 * `rule`: "" none, "order" by their numbers, "silent" no gun and no more than two misses, "wind" pushes every shot.
 */
void Marksman(QuestLog& q, const World& w, const char* id, Region r, Weapon prize, const char* title, const char* keeper, Vec3 mark, std::vector<Target> targets, float seconds, const char* rule);
/**
 * The trial of a region. `course` begins where the stone stands. Fight: three waves out of `encounter`, which is out nowhere else. Race and Climb: flags in their order, close ones for a climb.
 * Puzzle: every further point is a lamp. They light up in an order that is longer each time, and he does the same after them.
 */
void RegionTrial(QuestLog& q, const World& w, const char* id, Region r, Weapon prize, const char* title, const char* keeper, TrialKind kind, std::vector<Vec3> course, const char* encounter, float seconds);
} // namespace ab::kit
