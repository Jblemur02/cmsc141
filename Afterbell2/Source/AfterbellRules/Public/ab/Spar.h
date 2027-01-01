#pragma once
#include "ab/Game.h"

namespace ab
{
/**
 * Developers only. Puts foes in front of Ren wherever he stands and, if wanted, plays him: he reads nothing but what a player sees,
 * the flash before a blow, and answers it in one of several ways. What came of it is counted, so that the parry can be tried in the
 * packaged game, on its real frames, and not only on paper.
 */
class AFTERBELLRULES_API Spar
{
public:
	enum class Way : uint8_t { Standing, MidSwing, Late, Dodge, Count };
	struct Tally { int tried = 0, parried = 0, blocked = 0, dodged = 0, perfect = 0, hit = 0, cut = 0; };      // cut: his own stroke stopped the blow before it fell

	std::vector<Foe> foes;           // who comes, one after the other
	bool hands = true;               // whether he plays himself
	bool street = true;              // goes to the nearest level stretch of road first, unless he stands on level ground already
	Tally tally[static_cast<int>(Way::Count)];
	int ripostes = 0, kills = 0, fetched = 0;      // fetched: foes who had fallen or strayed and were put in front of him again

	/** Before the frame: who is there, and what the hands do. */
	void Before(Game& g, Pad& pad, float dt);
	/** After it, while the events of the frame are still there. */
	void After(const Game& g);
	std::string Report() const;
	int Asked() const { return asked; }

private:
	static constexpr int kGroup = -30;
	bool Begin(Game& g);
	bool begun = false;
	float lost = 0.f;
	size_t next = 0;
	int foe = -1, asked = 0;
	float calm = 0.f, due = -1.f, late = 0.f, swing = -1.f, hold = 0.f, answer = -1.f;
	bool red = false, waiting = false, open = false;
	Way way = Way::Standing;
};
} // namespace ab
