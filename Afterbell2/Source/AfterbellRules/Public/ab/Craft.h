#pragma once
#include "ab/Kit.h"
#include "ab/Tables.h"
#include <set>

namespace ab
{
enum class Ability : uint8_t;

/** Something that wants a tool and a pair of hands. All of it is extra: every wall can be climbed, and every river has a bridge. */
enum class CraftKind : uint8_t { Winch, Hinge, Crossing, Stakes, Beacon, Wounded, Mirror, Plate, Bench, Box, Count };
constexpr int kCraftKinds = static_cast<int>(CraftKind::Count);

struct Craftwork
{
	std::string id, name;
	CraftKind kind = CraftKind::Box;
	Region region = Region::Crownreach;
	Vec3 pos;                             // where his hands have to be. Stakes: halfway between the two
	float yaw = 0.f;                      // hinge: the way out of the camp. Crossing: along it
	Vec3 goal;                            // crossing: the far post. Wounded: the healer. Mirror: the lamp
	std::string mark;                     // beacon, mirror, plate: the WorkMark it works on
	float reach = 230.f;
	// The leaf it moves, if it has one of its own.
	Piece leaf = Piece::Count;
	Vec3 shut, open, size{1.f, 1.f, 1.f};
	float leafYaw = 0.f, swing = 0.f, seconds = 2.4f;
};

/** What his hands are doing right now. What is finished is in Progress::crafted and Progress::marks. */
struct CraftRun
{
	struct State { bool done = false, held = false; float open = 0.f, left = 0.f; Vec3 at; int mark = -1, gate = -1; };
	std::vector<State> works;             // beside World::crafts. left: seconds a trip line stays taut. at: where a wounded man lies
	int wires = 2;                        // trip lines in the pouch until the next rest
	std::set<int> polished;               // mirrors that have had their turn until the next rest
	int beam = -1;                        // the mirror he is turning, for how long, where the light goes and how long it has been on the lens
	float shine = 0.f, lit = 0.f;
	Vec3 from, spot;
	int walker = -1;                      // the splinted traveller who follows him
	float splint = 0.f, warned = 0.f;
	Vec3 pos, vel;
	float yaw = 0.f;
	std::vector<Vec3> trail;
	uint32_t told = 0u;                   // kinds he has been told about in this sitting
};
constexpr int kWires = 2;
constexpr float kStakes = 220.f;          // from the middle of a trip line to either stake
/** What a kind asks for. Count: nothing. */
AFTERBELLRULES_API Ability SkillOf(CraftKind k);
/** Seconds before the skill's own stretch: a trip line, a polished mirror, a splint. */
AFTERBELLRULES_API float ToolSeconds(CraftKind k);
} // namespace ab
