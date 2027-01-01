#pragma once
#include "ab/Math.h"
#include <string>
#include <vector>

namespace ab
{
constexpr int kEscort = 5000;            // ids of the allies that quests bring, out of the way of every encounter and everybody on the road
constexpr float kHurtLife = 90.f;         // the health of somebody found hurt on the road
/** Somebody Ren answers for: whoever walks with him in a quest or holds a place with him, and whoever he finds in trouble on the road. Kept for as long as there is an Ally of that id. GameWards.cpp. */
struct Ward
{
	int id = 0;                          // of the Ally
	int thing = -1;                      // the person of a quest
	bool stands = false;                 // and whether he keeps to one place, which is `home`
	Vec3 home;
	float face = 0.f;
	float scent = 1500.f;                // from how far they come for him when nobody does anything about it
	float calm = 0.f;                    // seconds since somebody was after him
	bool threat = false;
	float steady = 0.f;                  // Rally: seconds in which nothing frightens him
	bool covered = false, seen = false;  // Shared Cover: sent behind something, and whether they can see him there
	std::vector<Vec3> way;               // the way to it, next point last. Before he is sent: where he could go
	float look = 0.f, bare = 0.f;
	float warned = 0.f, hop = 0.f;       // Danger Call: seconds in which he watches for a leap, and in which he jumps aside
	Vec3 aside;
	float down = 0.f, raise = 0.f;       // Second Chance: seconds left to him on the ground, and how far he is up again
	bool raised = false, drawn = false;  // the second chance of this encounter and the last escort of this rescue are used
	float draw = 0.f;                    // Last Escort: seconds in which they are all after Ren
};
/** How the word over his head is meant. */
enum class WardTone : uint8_t { Plain, Good, Bad };
/** Somebody hurt on the way to a safe place. */
struct Trek
{
	int party = -1;
	std::vector<Vec3> way;
	std::vector<float> at;
	float s = 0.f, gone = 0.f;           // how far along, and how far he has come in all
	size_t hint = 0;
	std::string to;                      // the name of the place
	float rest = 0.f, tired = 0.f;       // seconds he still stands, and seconds since he last did
	float stuck = 0.f, alone = 0.f, lost = 0.f;
	int again = 0;                       // 0: nobody else has come yet
	float look = 0.f;
	bool crowd = false;                  // people stand in his way
};
/** Where somebody hurt is safe: a shrine, a free outpost, or a light that Ren has hung. */
struct Refuge { std::string name; Vec3 pos; int haven = -1; };
} // namespace ab
