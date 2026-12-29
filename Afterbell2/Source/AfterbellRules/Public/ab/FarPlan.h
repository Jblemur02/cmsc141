#pragma once
#include "ab/World.h"

// The plan of the second shore: what the ground was levelled for, where the bridges go, and how the aqueduct gets there.
// Whoever builds on it reads these tables. The land, the roads and the tests use the same ones.
namespace ab
{
enum class PlotKind : uint8_t { Arena, Shrine, Bell, Lookout, Count };
/** A level circle, already joined to the road. Lookouts are reached by a footpath instead. */
struct FarPlot
{
	const char* id; const char* name;
	PlotKind kind; Region region;
	int boss;                             // for arenas, otherwise -1
	Vec3 pos; float radius;               // the middle, on the ground, and how far the ground is level
	Vec3 gate; float yaw;                 // where the way in leaves the road, and the direction from the middle to it
};
constexpr int kFarPlots = 36;             // in every region two arenas, a shrine, a bell and two lookouts, in that order
AFTERBELLRULES_API const FarPlot& Plot(int i);
AFTERBELLRULES_API const FarPlot& PlotOf(Boss b);

/** A gap in a road where a bridge belongs. Both ends lie on made ground, at the height of the deck. */
struct FarSpan { const char* id; const char* name; Region region; Vec3 from, to; float width, height; }; // height: from the deck to the water or the canyon floor
constexpr int kFarSpans = 9;
AFTERBELLRULES_API const FarSpan& Span(int i);

/** Natural arches. The land raises both feet; the arch itself is a piece that joins them. */
struct FarArch { const char* id; Vec3 pos; float yaw, gap, height; }; // yaw looks through the arch
constexpr int kFarArches = 3;
AFTERBELLRULES_API const FarArch& Arch(int i);

/** The aqueduct from the Hanging Court: the middle of the deck at every pier. A broken span leaves this pier and does not reach the next. */
struct CrossingPoint { Vec3 pos; bool broken; };
constexpr int kCrossing = 44;
constexpr float kCrossingWidth = 600.f;
constexpr Boss kCrossingOpens = Boss::GateSculptor; // whose defeat opens the way
AFTERBELLRULES_API const CrossingPoint& Crossing(int i);

/** Headings of the desert wind, one after the other. The flags on the high ground turn to the next one before it blows. */
constexpr float kDesertWinds[3] = {30.f, 330.f, 180.f};
constexpr float kDesertHigh = 8000.f, kDesertGale = 2600.f, kDesertSpeed = 1950.f; // above this height it can carry a jump

/** The footpaths up to the lookouts. Too steep for a horse, so they are not among the roads. */
AFTERBELLRULES_API void FarTrails(std::vector<std::vector<Vec3>>& out);
} // namespace ab
