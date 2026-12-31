#pragma once
#include "ab/World.h"

namespace ab
{
/** One of the two things that can be done. Everything it changes is listed here, so that nobody has to look for it elsewhere. */
struct ChoiceSide
{
	std::string id;                      // saved: Chosen("water") == "market"
	std::string target;                  // the thing it is done with, or the person it is done for
	std::string act;                     // on the prompt and on the button: "Turn the market wheel"
	std::string text;                    // on the page: what will follow, in one or two short sentences
	std::string said;                    // spoken or written when it is done
	std::vector<Layer> on, off;          // layers that come and go with it
	std::vector<std::string> quiet, wake; // encounters that stay away from now on, and others that only come after this
	std::string stop;                    // a place one can travel to from now on
};
/** A decision between two honest needs. A step with Goal::Decide asks for it, and it is taken by doing one of two things in the world. */
struct ChoiceDef
{
	std::string id, quest;
	std::string title, question;         // the head of the page, and what is at stake
	ChoiceSide side[2];
	const ChoiceSide* Side(const std::string& s) const { return s == side[0].id ? &side[0] : s == side[1].id ? &side[1] : nullptr; }
};
/** What a stall has on its cloth, and when. The first one that holds counts for a ware, so an exception comes before the rule. */
struct StallGood
{
	std::string stall, when, ware;       // a thing's id, a condition, and what it is: herbs, stones, salvage (one piece), ingot, or the id of a weapon. For the trader of a free outpost, "freed-<outpost>-trader", it takes the place of his own
	std::string name;
	int price = 0;                       // 0 when it is not sold while this holds
};
} // namespace ab
