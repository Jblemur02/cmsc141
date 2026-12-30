#pragma once
#include "ab/Tables.h"
#include "ab/Math.h"
#include <map>
#include <string>
#include <vector>

namespace ab
{
/**
 * Conditions are short texts: words with a space between them, all of which have to hold. A ! in front turns a word round.
 *   done:<quest>  active:<quest>  past:<quest>=<step>  at:<quest>=<step>  chose:<choice>=<side>  open:<choice>
 *   freed:<outpost>  beaten:<guardian>  rung:<region>  note:<discovery>  fact:<fact>
 *   night  dusk  dawn  rain  tide  calm  wind  ending:none|any|take|keep
 * An empty condition always holds.
 */

/**
 * What somebody says while something is true. The first rule that holds is used, so the special ones come first. `who` is the id of a thing, or "@" and a region for everybody in it.
 * A rule that is only about the hour or the weather does not silence the next one: its lines come in between.
 */
struct FolkRule { std::string who, when; std::vector<std::string> lines; std::string once; };
/** Up to four lines, one for each press. `about` is a quest, which begins with the last line, or the id of something to read page by page. */
struct FolkTalk { std::string about; std::vector<std::string> lines; std::string when; };
/** Where somebody stands while something is true. With `to` he walks between the two places. */
struct FolkPlace { std::string who, when; Vec3 pos, to; float yaw = 0.f; };
/** Somebody or something that is only there while something is true. */
struct FolkGuest { std::string who, when; };
/** What somebody is called while something is true. */
struct FolkName { std::string who, when, name; };

/** Everybody's lines and places. It only holds the tables; QuestLog knows what is true. */
class AFTERBELLRULES_API FolkBook
{
public:
	std::vector<FolkRule> rules;
	std::vector<FolkTalk> talks;
	std::vector<FolkPlace> places;
	std::vector<FolkGuest> guests;
	std::vector<FolkName> names;
	std::vector<FolkRule> hails;

	void Say(std::string who, std::string when, std::vector<std::string> lines) { rules.push_back({std::move(who), std::move(when), std::move(lines), {}}); }
	/** Said one single time. The fact is known afterwards, and until then the rules below wait. */
	void Once(std::string who, std::string when, std::string fact, std::string text) { rules.push_back({std::move(who), std::move(when) + " !fact:" + fact, {std::move(text)}, std::move(fact)}); }
	/** Somebody speaks first when Ren comes near, once for each rule. */
	void Hail(std::string who, std::string when, std::string text) { hails.push_back({std::move(who), std::move(when), {std::move(text)}, {}}); }
	void Ask(std::string about, std::vector<std::string> lines, std::string when = {}) { talks.push_back({std::move(about), std::move(lines), std::move(when)}); }
	void Stand(std::string who, std::string when, const Vec3& pos, float yaw, const Vec3& to = {}) { places.push_back({std::move(who), std::move(when), pos, to, yaw}); }
	void Only(std::string who, std::string when) { guests.push_back({std::move(who), std::move(when)}); }
	void Call(std::string who, std::string when, std::string name) { names.push_back({std::move(who), std::move(when), std::move(name)}); }
};
/** The word a region goes by in ids and conditions: crownreach, cedar, harbor, ash, white, court, delta, ochre, basalt, orchard, mirror, stillwater. */
AFTERBELLRULES_API const char* RegionWord(Region r);
} // namespace ab
