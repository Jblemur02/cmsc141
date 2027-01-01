#pragma once
#include "ab/Drape.h"
#include "ab/Figure.h"
#include "ab/Game.h"
#include <memory>

namespace ab
{
/** Replaces a body's materials. Echo is Ren's cyan double, Gold a cracked bell, Violet a dream copy, Pale a wandering spirit. */
enum class Veil : uint8_t { None, Echo, Gold, Violet, Pale, Count };

/** One jointed character that should be on screen. */
struct Body
{
	int key = 0;
	Look look = Look::Ren;
	Gear main = Gear::None, off = Gear::None;
	Veil veil = Veil::None;
	float fade = 1.f;                // 0 gone, 1 solid
	bool shadow = true, halo = false; // halo hangs from the back joint
	bool asleep = false;             // what he carries is put away, and nothing on it glows: a blade of light lay across the back of his horse
	bool bent = false;               // what the right hand holds is drawn from Cast::stave, because it is not stiff now
	float awake = 0.f;
	float pace = 1.f;                // how fast time goes for it
	int8_t dress[kGearSlots] = {-1, -1, -1, -1}; // the set that shows on head, arms, feet and chest, or -1
	int8_t fitting[kGearSlots] = {0, 0, 0, 0};   // 0 to 3 stages of buckles and plates, from its rank
	Animator anim;
	PoseInput pose;
	std::unique_ptr<HorseRig> steed; // a mount's own skeleton
	Ribbon rein[2];                  // left and right, from the bit to the rider's hands. Of an archer, the two halves of the string
	Wardcloth cloth;                 // sashes, tails and cords that hang from what he wears
	int rider = 0;                   // the key of a stranger in the saddle
	// Bookkeeping.
	bool seen = false, fresh = true;
	float left = 1e9f;               // seconds a ghost still lives
	Vec3 last;
	Move ghost;
	/** Takes over what shows on Ren. His ghosts and decoys wear the same as he does. */
	void Clothe(const Wardrobe& k)
	{
		for (int i = 0; i < kGearSlots; ++i) { dress[i] = static_cast<int8_t>(k.Shown(static_cast<GearSlot>(i))); fitting[i] = static_cast<int8_t>(k.worn[i] < 0 ? 0 : Wardrobe::Fittings(k.rank[k.worn[i]][i])); }
	}
};
/** One rigid model that the rules create or move at run time. */
struct Model
{
	int key = 0;
	bool gear = false;
	int mesh = 0;                    // Piece or Gear
	Vec3 pos;
	Rot rot;
	Vec3 scale{1.f, 1.f, 1.f};
	Veil veil = Veil::None;
	bool solid = false;              // the host gives it collision, as World::SetLoose does for the rules
	bool asleep = false;             // a weapon on somebody's back, see Body::asleep
};

/** Decides which characters and loose models are visible, and poses them. The host only mirrors these lists. */
class AFTERBELLRULES_API Cast
{
public:
	// One line each: the Windows compiler refuses a list of these in an exported class.
	static constexpr int kHeroKey = 1;
	static constexpr int kSisterKey = 2;
	static constexpr int kSteedKey = 3;
	static constexpr int kGuestKey = 4;
	static constexpr int kFoeKey = 1000;
	static constexpr int kThingKey = 100000;
	static constexpr int kRoadKey = 300000;     // travellers, their horses and carts
	static constexpr int kGhostKey = 1000000;
	static constexpr int kMarkKey = 200000;     // marks and what elements raise, up to the first traveller
	static constexpr float kFar = 9000.f;
	static constexpr int kMostThings = 40;
	static constexpr float kChainRun = 72.f; // length of one piece of anchor chain
	static constexpr float kChainLies = 6.f; // seconds a broken one stays on the ground
	std::vector<std::unique_ptr<Body>> bodies;
	std::vector<Model> models;
	/** Hooves that came down in the last Tick. */
	struct Hoof { Vec3 pos; float force; float speed; bool wet; Stuff on; Mount who; };
	std::vector<Hoof> hooves;
	/** Lights that somebody carries. */
	std::vector<Vec3> lights;
	/** Ren's bow while its string is drawn or still swings. It takes the place of the stiff model in his hand, see Body::bent. Measured from the hand, before its scale. */
	struct Stave { Gear gear = Gear::None, made = Gear::None; Frame3 at; float scale = 1.f; Vec3 nock, top, low; int turn = 0; std::vector<MeshPart> parts; }; // `turn` grows whenever the parts change
	Stave stave;

	Cast() = default;
	Cast(const Cast&) = delete;
	Cast& operator=(const Cast&) = delete;
	void Clear() { bodies.clear(); models.clear(); hooves.clear(); lights.clear(); shackles.clear(); ghosts = 0; stave = {}; string = {}; strung = Gear::None; }
	/** Call after Game::Tick with that frame's events still in place. */
	void Tick(float dt, const Game& g);
	/** Puts on Ren what he wears now, without moving anything but the cloth that hangs from it, by `dt`. For the time a page is open and nothing ticks: the gear page shows him. */
	void Redress(const Game& g, float dt = 0.f);
	const Body* Find(int key) const;
	/** One rein, from the bit or the collar to the hands of the rider, or over the withers when nobody rides. `side` 0 left, 1 right. */
	static void Rein(const HorseRig& h, int side, const Animator* rider, bool armed, Ribbon& out);
	/** Two-sided cloth triangles for a scarf, in world space. */
	static void Cloth(const Ribbon& r, MeshPart& out);
	/** Adds an iron chain of the given length that hangs between two points and lies on the floor where it is slack. */
	static void Chain(const Vec3& from, const Vec3& to, float length, float floor, int key, std::vector<Model>& out);

private:
	Body& Take(int key, Look look);
	void Ghost(const Game& g, const Event& e);
	// CastStory.cpp: what the longer steps of a quest put into the world
	void Story(float dt, const Game& g);
	void Item(int key, const std::string& look, const Vec3& at, float yaw);
	void Strangers(float dt, const Game& g);     // in CastRoads.cpp
	const HorseRig& Horse(int key, int rider, const Vec3& pos, float yaw, const Vec3& vel, float dt, const Game& g);
	void Torch(const Body& b);
	/** Everything about bows, pouches and flying things. After the bodies have moved. */
	void Ranged(float dt, const Game& g);
	/** The string of a bow in somebody's hands, at its rest. */
	void Strung(Body& b);
	/** The same for Ren, whose string is drawn to `fingers`, let go or let down. Bends the bow with it. Returns where an arrow sits on the string. */
	Vec3 Draw(float dt, Body& b, const Vec3* fingers, bool holds, float sinceShot);
	Vec3 string, loosed;                 // how far the middle of his string is from its rest, and how far it was when he let it go
	Gear strung = Gear::None;
	void Reed(const Game& g);
	void Delta(const Game& g);
	void Fieldworks(const Game& g);
	void Reaches(const Game& g);         // CastReach.cpp: loads on their ropes, and lockers
	void Courses(const Game& g);
	void Craft(const Game& g);
	const HorseRig* Animal(float dt, const Game& g, const Steed& s, int key);
	int ghosts = 0;
	float vane = 0.f, stream = 0.f;      // the flags follow the wind a little late
	std::vector<float> spun;             // how far the wheels of FolkBook have turned
	/** A chain of the Keel Eater: where it hangs, and for how long it has been broken. */
	struct Shackle { int post = 0; Vec3 from, ring; float t = 0.f; bool seen = false; };
	std::vector<Shackle> shackles;
};
} // namespace ab
