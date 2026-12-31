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

/** The two shafts of the quarry lifts, 16 m wide: where they lie north of the middle, and where each begins east of it. */
constexpr float kDropX = -968.f, kDropTop = 4445.f, kDropMid = 4523.f, kDropEnd = 4588.f;
constexpr float kDropHead = 106.2f, kDropLip = 66.6f; // the ground at the head of each

float FarHeight(float x, float y);
/** Level of standing water there. The sea is zero. */
float FarWater(float x, float y);
bool FarFlow(float x, float y, Vec3& dir);
Mat FarGround(float x, float y, float z, float up);
/** Which far region a place belongs to, by the shape of the land. */
Region FarRegion(float x, float y);
/** Middle of a far region, on open ground. */
Vec3 FarCentre(Region r);
/** Appends the roads of the far shore, in centimetres like the others. */
void FarRoads(std::vector<std::vector<Vec3>>& out);
/** The reed beds of the delta and the lake. They hide a crouching man like those of the first shore. */
void FarWild(World& w);
/** What the main line needs in the world, on both shores. After everything else, so that nothing it finds there has another number than before. */
void StoryPlaces(World& w);
/** What the chapter of each region needs, after the main line and in this order. */
void PlacesCrownreach(World& w); void PlacesCedar(World& w); void PlacesHarbor(World& w); void PlacesAsh(World& w); void PlacesWhite(World& w); void PlacesCourt(World& w);
void PlacesDelta(World& w); void PlacesOchre(World& w); void PlacesBasalt(World& w); void PlacesOrchard(World& w); void PlacesMirror(World& w); void PlacesStillwater(World& w);
/** Everything of a region that has a body, and whether one of these stands over a spot. Nobody has reeds in the parlour. */
std::vector<size_t> SolidItems(const World& w, Region r);
bool BuiltOver(const World& w, const std::vector<size_t>& near_, float x, float y);
/** What people built between the Hanging Court and the quarry: the crossing, then one region each, then their twelve garrisons. */
void FarCrossing(World& w); void FarDelta(World& w); void FarOchre(World& w); void FarBasalt(World& w); void FarForts(World& w);
/** What people built in the Orchard of Names, on the Mirror Coast and at Stillwater. Their garrisons come with them. */
void FarOrchard(World& w); void FarMirror(World& w); void FarStillwater(World& w);
/** The rim of the first shore is cleft where the aqueduct leaves it. This is the highest the ground may stand there. */
float FarCleft(float x, float y);
} // namespace ab
