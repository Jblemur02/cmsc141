#pragma once
#include "ab/RangedSign.h"

namespace ab
{
/**
 * Where arrows, bolts and balls meet the guardians: how much is left of a shot from out of his reach, what stands in its way,
 * who hears it, and where everything in the air goes when the fight is over. The shared code calls these, one line each.
 */
struct FarShot
{
	/** How far from his skin he can answer now, by the longest blow he may choose. */
	static float Reach(const Duel& d, const Fighter& f);
	/** She stands farther from him than that. */
	static bool Beyond(const Duel& d, const Fighter& f);
	/** Near enough for a shot to use an opening. Always true for a blade. */
	static bool Near(const Duel& d, const Fighter& f);
	/** The ball of a matchlock is landing. Nothing drowns that noise. */
	static bool Powder(const Duel& d);
	/** What the rule of a guardian will leave of this shot, told without doing any of it. */
	static float Ward(const Duel& d, const Fighter& f, const Shot& s, float& hold, bool& opens, const char*& why);
	/** After his own rule: whatever comes from out of his reach is seen coming, and he comes too. */
	static void Turned(Duel& d, const Fighter& f, float& damage, float& guard, bool& deflect, const char*& why);

	/** How she walks, for whoever aims at her or runs after her. */
	static void Watch(Duel& d, float dt);
	/** Whoever backs away with a string drawn is followed into the blow. One step aside still gets out of it. */
	static Vec3 Follow(const Duel& d, const Fighter& f);
	/** The same for what he throws: where she will be if she keeps walking. */
	static Vec3 Lead(const Duel& d, const Fighter& f, float speed);

	/** The things of an arena between `from` and where the shot is now. True when it ended at one of them. */
	static bool Meets(Duel& d, Shot& s, const Vec3& from);
	/** The same for the reticle. */
	static bool Shows(const Duel& d, const Shot& s, const Vec3& from, Foresight& out);
	/** The nearest of them along a look, or 1e9. */
	static float Sight(const Duel& d, const Vec3& eye, const Vec3& dir, const Vec3& muzzle, float far, Vec3& at);

	static void Loosed(Duel& d, const Shot& s);
	/** The Cave Listener goes by what it hears, and a stone thrown past it is a sound like any other. */
	static void Hear(Duel& d, const Fighter& f);
	/** A miss that the Ledger Bow writes down. It does not lie anywhere until it has been paid. */
	static bool Owed(const Duel& d, const Shot& s);
	/** Debt: a quick shot is three arrows wide, a steady one collects. */
	static void LedgerLoose(RangedCall& c);

	/** Nothing loosed in a fight outlives it. Her arrows fall where they are. */
	static void Clear(Duel& d);
	static void Down(Duel& d, const Shot& s, const Vec3& at);
};
} // namespace ab
