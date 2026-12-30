#pragma once
#include "ab/ArmSheet.h"

namespace ab
{
/**
 * When the signature in his hands is asked. Each of these is one line at the place in the Duel that calls it.
 * A weapon without the hook costs one look into a table, so the calls stand in the middle of the fight without a test of their own.
 */
struct SignRun
{
	/** Before he moves: the buttons, and what he can hide in. May use a press up. */
	static void Before(Duel& d, HeroInput& in);
	/** After he has moved. Timers, what is held, what lies on the ground. */
	static void After(Duel& d, float dt, const HeroInput& in);
	/** What a signature has done to a foe, after his own slice. */
	static void Foe(Duel& d, Fighter& f, float dt);
	/** What a signature has left forgets everything. `all` is a new game: then the kept numbers go as well. */
	static void Forget(Duel& d, bool all);
	static void ForgetOne(Duel& d, Weapon w);
	/** He was hurt, or the fight is over: the trial starts from nothing. */
	static void Broken(Duel& d);

	static void Swing(Duel& d, const HeroInput& in);
	/** One foe under one strike. False when the blow does not land after all, or the swing has become another one. */
	static bool Strike(Duel& d, Fighter& f, ab::Strike& s, float& times, int index);
	static void Hit(Duel& d, Fighter& f, const ab::Strike& s, bool turned, float before, bool open, bool aware);
	static void Wall(Duel& d, const ab::Strike& s, float part);
	static void Cut(Duel& d, const HeroInput& in);

	static bool Block(Duel& d, ab::Strike& s, const Vec3& dir, Fighter* by, Shot* shot);
	static void Parry(Duel& d, const ab::Strike& s, const Vec3& dir, Fighter* by, Shot* shot);
	static bool Dodge(Duel& d, const HeroInput& in, const Vec3& dir, float& dash, float& grace);
	static void Evade(Duel& d, const ab::Strike& s, Fighter* by, Shot* shot);
	static bool Incoming(Duel& d, Shot& s);

	static void Pincer(Duel& d, int part, Fighter*& f, ab::Strike* s);
	static void Stance(Duel& d, Weapon w, bool on);
	static void Kill(Duel& d, Fighter& f, bool finisher, Way way, bool gentle);

	/** On his feet and in a state from which a swing may begin. */
	static bool Free(const Duel& d);

private:
	static void Marks(Duel& d, float dt);
};
} // namespace ab
