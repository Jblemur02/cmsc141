#pragma once
#include "ab/Horse.h"

// How each of the six mounts is built and how it goes. Horse.cpp moves any of them; the numbers live in Builds.cpp.
namespace ab
{
/** Values at five paces: walk, trot, canter, gallop, full gallop. In between they blend. */
struct Table
{
	float v[5];
	float At(float pace) const
	{
		static const float keys[5] = {150.f, 400.f, 750.f, 1300.f, 1950.f};
		if (pace <= keys[0]) { return v[0]; }
		for (int i = 1; i < 5; ++i) { if (pace < keys[i]) { return Lerp(v[i - 1], v[i], (pace - keys[i - 1]) / (keys[i] - keys[i - 1])); } }
		return v[4];
	}
};

struct Build
{
	// Left fore, right fore, left hind, right hind: when each lands, as a share of the stride after the left hind.
	Table land[4];
	Table duty, reach;                                  // share of the stride on the ground, and the ground one stride covers
	Table liftFore, liftHind, foldFore, foldHind;       // height of a swinging foot, and how far it folds
	Table bob, bobAt, bounce;                           // once a stride, and twice
	Table pitch, pitchAt, flex, flexAt;                 // the rocking of the trunk, and the bending of the back
	Table neck, nose, nod, nodTwice;
	float step[2] = {116.f, 120.f};                     // the longest a fore and a hind foot can stay behind while it stands
	float narrow = 0.38f;                               // how much closer together the feet land at speed
	float shut = 38.f, open = 164.f;                    // how far the stifle can close and open
	float size = 1.f;                                   // height of the hips, a horse being 1
	float roll[2] = {18.f, 44.f};                       // how far the heel is up when the foot leaves, walking and flying
	float sink[3] = {4.f, 21.f, 17.f};                  // how far the ankle gives: walking, fore and hind at speed
	Vec3 reachDown{34.f, 0.f, 5.f}, tuckFore{4.f, 0.f, 50.f};          // fore feet before the landing and on the way up
	Vec3 gather{12.f, 0.f, 34.f}, trail{-50.f, 0.f, 15.f};             // hind feet before the landing and on the way up
	float foldUp = 82.f, foldDown = 34.f, foldTrail = 56.f;
	float leapUp = 17.f, leapDown = -13.f;              // the trunk in the air
	float rear = 33.f;                                  // how high it rises when it greets somebody
	float ears = 34.f;                                  // how far they go back at speed
	float look = 175.f;                                 // height of the eyes
	float hair = 1.f;                                   // how much mane or ruff flies
	Vec3 tailRest{-0.30f, 0.f, -0.95f}, tailFly{-0.93f, 0.f, -0.10f}, tailUp{-0.6f, 0.f, 0.8f};
	float tailHold = 0.30f, tailStiff = 0.f, tailWild = 1.f;             // how firmly the root carries it, how straight the rest stands, and how much the air throws it
	float bend = 1.f;                                   // how far the body curls into a turn
};
const Build& GetBuild(Mount m);
} // namespace ab
