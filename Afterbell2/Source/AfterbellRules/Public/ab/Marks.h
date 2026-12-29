#pragma once
#include "ab/Kit.h"
#include "ab/Tables.h"

namespace ab
{
/** Something out in the world that an element works on. */
enum class MarkKind : uint8_t { Brazier, Vines, Switch, Ford, Mill, Raft, Plate, Slab, Root, Lens, Count };
constexpr int kMarkKinds = static_cast<int>(MarkKind::Count);

struct WorkMark
{
	std::string id, name;
	MarkKind kind = MarkKind::Brazier;
	Element element = Element::Fire;      // what it answers to
	Region region = Region::Crownreach;
	Vec3 pos;                             // the foot of it
	float yaw = 0.f;
	Vec3 goal;                            // ford: the far bank. Raft: where it comes to rest
	std::string works;                    // what moves once every mark with this name is done
	std::string field;                    // the trial it belongs to. Asleep until that runs, and it goes out again
	float size = 1.f;
	/** Where the element has to arrive. */
	Vec3 Heart() const;
};

/** A gate, a step or a weight. It moves once, when its marks are done. */
struct Gatework
{
	std::string id;
	Piece piece = Piece::Portcullis;
	Vec3 shut, open;
	float yaw = 0.f;
	Vec3 scale{1.f, 1.f, 1.f};
	float seconds = 2.4f;
	std::string says;                     // told to the player when it moves
};

/** What the marks are doing right now. Only finished ones are saved, so any moment can be left and come back to. */
struct MarkRun
{
	struct State { bool on = false; float t = 0.f, held = 0.f; };
	struct Ice { Vec3 pos; float yaw = 0.f, t = 0.f, wait = 0.f; int mark = -1; bool cracked = false; };
	std::vector<State> marks;             // beside World::marks
	std::vector<float> works;             // beside World::works, 0 shut to 1 open
	std::vector<Ice> ice;
	float footing = 0.f;                  // counted down from a little over half a second since she last stood on ice. A jump over it stops the count
	int bank = -1, side = 0;              // the ford she is on, and the bank she came from: 0 its foot, 1 its goal
	int leg = 0;                          // of the frost trial: 0 on the near bank, 1 on the way back
	bool across = false;                  // on this leg she has stood on the ice in midstream, so a bridge does not count
};
constexpr float kIceTime = 8.f, kIceCrack = 5.2f;
constexpr float kFieldHold = 9.f;         // seconds a mark stays awake in a field trial

class World;
/** The trial that teaches an element's use out in the world, and earns its second form. */
AFTERBELLRULES_API std::string FieldId(Element e);
AFTERBELLRULES_API const char* FieldRule(Element e);
/** The rule behind a trial stone's text, or null when it is not a field stone. */
AFTERBELLRULES_API const char* FieldNote(const std::string& text);

/** Builds elemental places in a local frame: metres forward and right of a point that looks along `yaw`. Call before World::BuildSolids. */
class AFTERBELLRULES_API Fieldwork
{
public:
	/** `size` metres round the point are cleared of trees, rocks and fences. */
	Fieldwork(World& world, float x, float y, float yaw, float size);
	/** On the ground, or `up` metres above the height of the middle when `level` is set. */
	Vec3 At(float f, float r, float up = 0.f) const;
	int Put(Piece p, float f, float r, float turn = 0.f, const Vec3& scale = {1.f, 1.f, 1.f}, float up = 0.f);
	/** A mark with its standing parts. Those that move are drawn and made solid by the game. */
	WorkMark& Add(MarkKind k, const std::string& id, const std::string& name, const std::string& works, float f, float r, float turn = 0.f, float size = 1.f);
	Gatework& Move(const std::string& id, Piece p, float f, float r, float turn, float rise, const std::string& says);
	/** A walled yard with one opening of three metres in front. What closes the opening is up to the caller. Climbing over it is the slow way. */
	void Yard(float f, float r, float turn, float deep, const char* note, const char* title, const char* text);
	/** A rock store nearly five metres high, and `id`, the stair of stone blocks that comes up in front of it. Climbing the rock is the slow way. */
	void Loft(float f, float r, float turn, const std::string& id, const std::string& says, const char* note, const char* title, const char* text);
	/** The stone and the three marks of an element's field trial. Frost wants a ford beside it instead: see Ford. */
	void Field(Element e, const std::string& name);
	/** Two posts either side of water. (f, r) and (f2, r2) are the banks. */
	WorkMark& Ford(const std::string& id, const std::string& name, float f, float r, float f2, float r2);
	/** The far shore's four sources, each with a piece of its own: mill wheel, lift stone, orchard well, lamp tower. */
	void Source(Element e, const std::string& id, const std::string& name);

private:
	World& w;
	Vec3 mid;                              // metres, z in centimetres
	float yaw;
	Region region;
};
} // namespace ab
