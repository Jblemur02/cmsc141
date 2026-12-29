#pragma once
#include "ab/Duel.h"

namespace ab
{
/**
 * What a signature is told, and what it may change. One of these is made for every call and thrown away after it,
 * so a signature that has to remember something keeps it in `Aim()` (tally, row), in the shot (mark) or in the quiver.
 */
struct AFTERBELLRULES_API RangedCall
{
	Duel& duel;
	const HeroInput& in;
	const RangedDef& def;
	Weapon weapon;
	float dt = 0.f;
	// draw: how fast the pull goes, how wide the aim wanders, how fast it settles.
	float rate = 1.f, sway = 1.f, settle = 1.f;
	bool snap = false;               // the reticle closes at once instead of over a moment
	bool firm = false;               // steady even while she moves
	// loose and impact.
	bool real = true;                // false while the reticle only asks what would happen: spend nothing, tell nobody
	Shot* shot = nullptr;
	Fighter* foe = nullptr;          // null when it struck a surface
	Vec3 at{}, normal{0.f, 0.f, 1.f};
	bool killed = false, quiet = false, broke = false, opened = false;   // defeated, unheard, this shot broke the guard, the guard was already broken
	bool wasAware = false;
	float reach = 130.f;             // how near she has to pass to take the projectile back
	bool side = false;               // dodge: to one side

	AimState& Aim() const { return duel.hero.aim; }
	Quiver& Bag() const { return *duel.quiver; }
	void Tell(Ev e, const Vec3& pos, const Vec3& dir = {}, int a = 0, int b = 0, float v = 0.f, const char* tag = "");
	/** Heard once by everyone this near. */
	void Sound(const Vec3& pos, float carries);
	/** A stone's throw of extra harm. Echo harm never sets off anything else. */
	void Hurt(Fighter& f, float damage, float guard, bool echo);
	void Stagger(Fighter& f, float seconds, float bossGuard);
	/** Another projectile. It takes no ammunition and leaves none behind. */
	void Send(Shot s);
	/** A strike that lands `after` seconds from now. It follows the foe, or stays at `pos` when there is none. */
	void Ring(const Vec3& pos, const Fighter* f, float after, float radius, float damage, float guard, const char* tag);
	/** Takes echo charges. False, and nothing taken, when there are not enough. */
	bool Pay(int charges);
	void Trial(int value);
	float Random(float a, float b);
};

/**
 * The hook for weapon-specific signatures: one row of functions per weapon, all optional.
 * Fill it once with `Sign(w)`, for example `Sign(Weapon::RoofSparrow).draw = [](RangedCall& c) { ... };`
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
};
AFTERBELLRULES_API RangedSign& Sign(Weapon w);
} // namespace ab
