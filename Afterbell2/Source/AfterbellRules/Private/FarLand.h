#pragma once
#include "ab/World.h"

// The far shore, beyond the strait. Everything here is asked in metres and answers in metres.
namespace ab
{
/** Ground and the water that stands on it above the sea, or zero. */
struct Lie { float h, water; };
/** The bare land, before anybody worked it. */
Lie FarLie(float x, float y);
/** Cuts yards, roads, lanes and footpaths into the bare land. */
void FarWorks(float x, float y, Lie& l);
/** What people have laid or trodden there, or Mat::Count for wild ground. `n` is a slow noise that frays the edges. */
Mat FarTread(float x, float y, float n);

float FarHeight(float x, float y);
/** Level of standing water there. The sea is zero. */
float FarWater(float x, float y);
Mat FarGround(float x, float y, float z, float up);
/** Which far region a place belongs to, by the shape of the land. */
Region FarRegion(float x, float y);
/** Middle of a far region, on open ground. */
Vec3 FarCentre(Region r);
/** Appends the roads of the far shore, in centimetres like the others. */
void FarRoads(std::vector<std::vector<Vec3>>& out);
/** The reed beds of the delta and the lake. They hide a crouching man like those of the first shore. */
void FarWild(World& w);
/** What people built in the Orchard of Names, on the Mirror Coast and at Stillwater. Runs after everything on the first shore. */
void FarOrchard(World& w); void FarMirror(World& w); void FarStillwater(World& w);
/** The rim of the first shore is cleft where the aqueduct leaves it. This is the highest the ground may stand there. */
float FarCleft(float x, float y);
} // namespace ab
