#pragma once
#include "ab/Duel.h"

namespace ab
{
/** The ten abilities of the path of Reach. Each of these is one line at the place in the Duel that calls it, and does nothing for whoever has not learned it. */
struct ReachRun
{
	/** Sight Line: true once the aim has been held long enough, until the next shot. */
	static bool Lined(Duel& d, float dt, const HeroInput& in);
	/** Shallow Arc: bends a throw that low cover would stop. */
	static void Arc(const Duel& d, const HeroInput& in, Shot& s);
	/** Volley Step, and whatever a shot uses up. */
	static void Loosed(Duel& d, const HeroInput& in);

	/** Pinpoint. Where the buckle sits, whether this shot goes through it, and what happens then. */
	static Vec3 BuckleAt(const Fighter& f);
	static bool Strapped(const Duel& d, const Fighter& f);
	static bool Buckle(const Duel& d, const Shot& s, const Fighter& f);
	static void Unbuckle(Duel& d, const Shot& s, Fighter& f);

	/** Skyward: on its way down on him. */
	static bool Diving(const Fighter& f);
	static void Ground(Duel& d, const Shot& s, Fighter& f, bool dived);
	/** Clear Lane: one more body, if the first stood open. */
	static void Pass(Duel& d, Shot& s, const Fighter& f, bool opened);

	/** Bank Shot: turns the shot at a plate that lies between `a` and `b`. */
	static bool Bounce(const Duel& d, Shot& s, const Vec3& a, const Vec3& b, const RayHit& wall, Vec3& at, Vec3& normal);
	/** Bells, ties and latches between `from` and where the shot is now. True when it ended there. */
	static bool Meets(Duel& d, Shot& s, const Vec3& from);
	static bool Shows(const Duel& d, const Shot& s, const Vec3& from, Foresight& out);
	/** A heavy thing comes down here: whoever stands under it is struck, and everybody near hears it. */
	static void Crash(Duel& d, const Vec3& at);
	/** What to say under the reticle when it lands on a body. */
	static const char* Hint(const Duel& d, const Shot& s, const Fighter& f);

	/** Return Flight: the last throw that missed, and the way it comes back. */
	static const Stuck* Missed(const Duel& d);
	static void CallBack(Duel& d);
	static Vec3 Way(const Duel& d, Shot& s);
	static void Caught(Duel& d, const Shot& s);

private:
	static const ReachSpot* Nearest(const Duel& d, const Shot& s, const Vec3& from, const Vec3& to, Vec3& at);
};
} // namespace ab
