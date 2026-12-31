#pragma once
#include "ab/Tables.h"
#include <vector>

namespace ab
{
/** What one weapon remembers between two calls of its signature. Everything but `kept` is forgotten at a rest, a load, a death and the end of a fight with a guardian. */
struct SignMemory
{
	float armed = 0.f;               // seconds the signature stays ready. MeleeCall::Arm sets it, and it runs down by itself
	float armedFor = 0.f;            // out of how many
	int count = 0;                   // blows, heat, coins
	int step = 0;                    // where in a sequence of moves he is
	float value = 0.f;               // whatever has to be measured
	float clock[3] = {};             // these run down to 0 by themselves
	int foe = -1;                    // somebody to remember, by id
	Vec3 at, dir;                    // and a place
	int off = 0;                     // how often it has gone off since he was last hurt in this fight
	int row = 0;                     // free for a trial of its own. It starts over as `off` does
	int kept = 0;                    // the only number that outlasts a rest and goes into the save
};

/** Something a signature leaves on the ground for a while: a line, a patch, a light. The foes in it are told to the weapon once each. */
struct GroundMark
{
	int id = 0;
	Weapon arm = Weapon::Count;
	Vec3 a, b;                       // both ends of a line. In a patch they are the same
	float wide = 60.f, high = 200.f; // half its width, or the radius of a patch, and how far up it reaches
	float life = 0.f, span = 0.f;    // seconds left, out of how many
	int kind = 0;                    // free for the signature
	int most = 99;                   // foes it answers before it is used up
	bool slows = false;              // ordinary foes wade through it
	bool hides = false;              // Ren cannot be seen while he crouches in it
	bool stops = false;              // what foes shoot ends in it
	bool shines = false;             // drawn as a light and not as a mark
	std::vector<int> met;            // who has been told
	bool Holds(const Vec3& p, float extra = 0.f) const;
};

/** A thing of the world that a signature may use: a crank, a skiff, a flame. */
struct WorldThing
{
	const char* tag = "";
	int id = -1;
	Vec3 pos, dir;                   // where it is, and where it points or flows
	float radius = 60.f;
	bool on = true;                  // a flame that burns, a boat that floats. False for one that a weapon could still wake
};
/** The one question a weapon can put to the world. */
struct ThingAsk
{
	const char* tag = "";            // "crank", "skiff", "flame": the list is in SheetOf(weapon).asks
	Vec3 at;
	float reach = 200.f;
	Weapon by = Weapon::Count;
	bool act = false;                // false: is there one. true: the weapon does its thing to `id`, along `dir`
	int id = -1;
	Vec3 dir;
};
struct IWorldThings
{
	virtual ~IWorldThings() = default;
	/** False when there is none, or when this one may not be used now. `out` is the nearest, or the one acted on. */
	virtual bool Answer(const ThingAsk& ask, WorldThing& out) = 0;
};

/** What Event::b says in an Ev::Sign. Event::a is the weapon. */
enum class Beat : uint8_t { Cue, Ready, Off, Faded, Crossed };
} // namespace ab
