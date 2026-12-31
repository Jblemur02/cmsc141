#pragma once
#include "ab/SignCall.h"

namespace ab
{
/**
 * What a signature is told, and what it may change. One of these is made for every call and thrown away after it,
 * so a signature that has to remember something keeps it in `Mem()`, in `Aim()` (tally, row), in the shot (mark) or in the quiver.
 * What it can do is in ab/SignCall.h, the same verbs as for melee weapons.
 */
struct AFTERBELLRULES_API RangedCall : SignCall
{
	const RangedDef& def;
	float dt = 0.f;
	// draw: how fast the pull goes, how wide the aim wanders, how fast it settles.
	float rate = 1.f, sway = 1.f, settle = 1.f;
	bool snap = false;               // the reticle closes at once instead of over a moment
	bool firm = false;               // steady even while she moves
	// loose and impact.
	Shot* shot = nullptr;
	Fighter* foe = nullptr;          // null when it struck a surface
	Vec3 at{}, normal{0.f, 0.f, 1.f};
	bool killed = false, quiet = false, broke = false, opened = false;   // defeated, unheard, this shot broke the guard, the guard was already broken
	bool wasAware = false;
	float reach = 130.f;             // how near she has to pass to take the projectile back
	bool side = false;               // dodge: to one side
	GroundMark* mark = nullptr;      // cross: what he has stepped into

	RangedCall(Duel& d, const HeroInput& i, const RangedDef& r, Weapon w) : SignCall(d, i, w), def(r) {}
	AimState& Aim() const { return duel.hero.aim; }
	Quiver& Bag() const { return *duel.quiver; }
};

/**
 * The hook for weapon-specific signatures: one row of functions per weapon, all optional.
 * Fill it in an ArmBook (ab/ArmSheet.h), for example `b.Of(Weapon::RoofSparrow).shot.draw = SparrowDraw;`
 */
struct RangedSign
{
	void (*draw)(RangedCall&) = nullptr;      // every slice while she aims, before the pull moves on
	void (*loose)(RangedCall&) = nullptr;     // the shot is about to leave. Also asked by the reticle, with real = false
	void (*impact)(RangedCall&) = nullptr;    // it struck something. `foe` may be dead already
	bool (*reload)(RangedCall&) = nullptr;    // R. True when the press is used up
	bool (*dodge)(RangedCall&) = nullptr;     // a dodge out of the aim. True keeps the bolt seated and the aim
	bool (*echo)(RangedCall&) = nullptr;      // E while she aims. True when the press is used up
	void (*pick)(RangedCall&) = nullptr;      // a projectile was taken back. `quiet` tells where from
	void (*tick)(RangedCall&) = nullptr;      // every slice while it is in her hands, aimed or not
	void (*cross)(RangedCall&) = nullptr;     // a foe has stepped into something it left on the ground: `foe`, `mark`
	const char* asks = "";                    // the tag of the thing in the world it can use, or nothing
	bool waits = false;                       // nothing at all happens until the world has such a thing
	bool keep = false;                        // it remembers in Mem() while it is put away
	bool Any() const { return draw || loose || impact || reload || dodge || echo || pick || tick || cross; }
};
/** The row of a weapon. Empty for melee weapons and for a muted one. */
AFTERBELLRULES_API const RangedSign& Sign(Weapon w);
} // namespace ab
