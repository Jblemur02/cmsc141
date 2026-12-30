#pragma once
#include "ab/Math.h"
#include "ab/Ranged.h"
#include <vector>

namespace ab
{
/** The one arena a horse may enter: the stampede there is meant to be ridden round. */
inline bool RidesInto(Boss b) { return b == Boss::CopperHerdsman; }

/** What the arenas of the first six guardians of the far shore are doing. Only the duel writes it: pictures, sounds and bots read it. */
struct ReedFight
{
	int stage = 0;                   // 0 is an ordinary exchange. The others belong to each guardian, see DuelReed.cpp
	float t = 0.f;                   // seconds in that stage
	float wait = 6.f;                // seconds until the next one may begin
	float span = 0.f;                // how long this one lasts
	int rounds = 0;
	Vec3 spot;                       // where the guardian is going
	bool riding = false;             // Ren is in the saddle

	/** The Lock Warden: a line across the arena, along the right of `yaw`, with an opening that closes. */
	struct Lock
	{
		Vec3 mid;
		float yaw = 0.f;             // from the Warden towards Ren
		float side = 0.f, gap = 0.f; // middle of the opening along the line, and half its width
		float left = 0.f, full = 1.f; // seconds until it is shut
	};
	std::vector<Lock> locks;
	float surge = 0.f;               // how far the shut gate has run
	bool wet = false;                // it has already gone over her

	int truth = -1;                  // the Basket Maker: the prop she hides in
	bool wrong = false;              // another one has been struck

	/** The Sand Auditor: volleys in the air that are still to be judged, by the clock. */
	struct Entry { float began = 0.f, due = 0.f; };
	std::vector<Entry> entries;
	uint32_t volley = 0;
	int clean = 0, need = 0;         // volleys come through unhurt, and how many he can bear
	int last[2] = {-1, -1};          // the two signals before this one

	/** The Copper Herdsman: whoever runs in front, and the way it took. */
	struct Column { Vec3 pos; float yaw = 0.f, pace = 0.f; std::vector<Vec3> trail; };
	std::vector<Column> columns;
	float trampled = 0.f;            // seconds until the herd can hurt her again

	float stood = 0.f;               // the Pillar Bearer: how many bursts she has stood between

	Vec3 ear;                        // the Cave Listener: where it believes she is
	float silent = 0.f, loud = 0.f;  // seconds since it heard her, and how far she can be heard now
	bool masked = false;             // she stands inside the noise of falling stone
};

/** What the six weapons of those guardians have started and not finished. */
struct ReedArms
{
	/** An arrow that missed. Once called in it flies `from` to its target along an arc. */
	struct Debt { Vec3 from, pos, was; float t = 0.f, span = 0.f; int target = -1; bool loose = false; Ammo ammo = Ammo::None; };
	std::vector<Debt> debts;
	int settled = 0;                 // arrows of the last call that have come home
	/** A foe on the end of the crook, running where it is sent. */
	struct Driven { int id = -1; Vec3 dir; float t = 0.f, force = 0.f; std::vector<int> met; };
	Driven driven;
	int rush = -1;                       // who was attacking her when the crook went out
	int knockFoe = -1, knocks = 0;   // Deep Knock
	float knockT = 0.f;
	int cage = -1, cageFoe = -1, cageHits = 0;
	float cageT = 0.f;
	uint32_t wave = 0;               // the wall of water that is being counted
	int floated = 0;
};
} // namespace ab
