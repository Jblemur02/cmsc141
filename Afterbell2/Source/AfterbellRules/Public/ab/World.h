#pragma once
#include "ab/Kit.h"
#include "ab/Duel.h"
#include "ab/Craft.h"
#include "ab/Marks.h"
#include "ab/Tables.h"
#include <map>
#include <bitset>
#include <unordered_map>

namespace ab
{
constexpr float kM = 100.f;                 // centimetres in a metre
/** The land runs four kilometres north to south and eight west to east. The far shore lies east of kFarShore. */
constexpr float kMapSouth = -2048.f * kM, kMapNorth = 2048.f * kM;   // x
constexpr float kMapWest = -2048.f * kM, kMapEast = 6144.f * kM;     // y
constexpr float kFarShore = 2048.f * kM;
constexpr float kTile = 128.f * kM;
constexpr int kLandRows = 32, kLandCols = 64;                        // squares along x and along y
constexpr float kGrid = 2.f * kM;           // terrain vertex spacing
constexpr float kLavaX = 520.f;             // metres: where the lava stream springs from the Ash mountain
constexpr float kLavaY = -1420.f;
constexpr int kTileVerts = 65;
constexpr float kDress = 16.f * kM;         // a square of dressing
constexpr float kTideRise = 170.f;           // how far the harbor rises
constexpr float kTideEdge = -1000.f * kM, kTideFade = 100.f * kM; // north of the edge the rivers stay level
constexpr float kCoveEast = 5000.f * kM, kCoveNorth = 850.f * kM;  // the salt pans of the Mirror Coast lie beyond both of these

/** Parts of the world that quests switch on and off. Each becomes a Data Layer in Unreal. */
constexpr int kOwn = 8;                   // layers that each region has for its own chapters
enum class Layer : uint8_t
{
	Always, RoofShut, RoofOpen, DocksDark, DocksLit, TideHigh, FurnaceBlocked, FurnaceClear, ChoirLost, ChoirFound,
	BridgeFallen, BridgeRaised, CourtSealed, CourtOpen, CityBefore, CityForgets, FerryGone, Mill, MillFixed, BrazierCold, BrazierLit, SnareSet, SnareCut, BeaconDark, BeaconLit,
	CrossingShut, CrossingOpen,
	StillwaterShut, StillwaterOpen,       // the leaves of the gates on the roads to the lake
	CityRemembers,                        // what stands in Crownreach when it has kept its memories
	Own,                                  // from here on eight for every region: see LayerOf
	Count = Own + kRegions * kOwn
};
/** The layers a region has for its own chapters. The first four are there until a quest or a choice takes them away, and the last four are not there until one brings them. */
constexpr Layer LayerOf(Region r, int k) { return static_cast<Layer>(static_cast<int>(Layer::Own) + static_cast<int>(r) * kOwn + k); }
constexpr int kLayers = static_cast<int>(Layer::Count);
AFTERBELLRULES_API const char* LayerName(Layer l);

struct Placement
{
	Piece piece = Piece::Rock;
	Vec3 pos;
	float yaw = 0.f;
	Vec3 scale{1.f, 1.f, 1.f};
	Layer layer = Layer::Always;
	Region region = Region::Crownreach;
};

enum class ThingKind : uint8_t
{
	Shrine, HiddenShrine, Lookout, RegionBell, Resident, Lamp, Winch, Vent, Chorister, LostSpirit, Discovery, Supply, TrialStone, Relic, Evacuee, Source,
	Berth, // a boat that takes one somewhere: `text` is the id of the thing it lands at
	Count
};
struct Thing
{
	std::string id, name, text;
	ThingKind kind = ThingKind::Discovery;
	Region region = Region::Crownreach;
	Vec3 pos;
	float yaw = 0.f;
	float reach = 220.f;
	std::vector<Vec3> path;               // residents and spirits that walk
	int look = 0;                         // outfit or animal kind
	int camp = -1;                        // only here once this outpost is free
};
/** False when a thing is certainly further than `r` from `at`. People walk away from the spot they are filed under. */
inline bool Near(const Thing& t, const Vec3& at, float r)
{
	if (t.path.size() > 1) { r += Dist2D(t.path[0], t.path[1]); }
	return std::fabs(t.pos.x - at.x) <= r && std::fabs(t.pos.y - at.y) <= r;
}
struct Encounter
{
	std::string id, name;
	Region region = Region::Crownreach;
	Vec3 pos;
	float radius = 1400.f;
	std::vector<Foe> foes;
	std::vector<Vec3> path;               // patrols
	bool rescue = false;
	std::string quest{};                  // only out while this quest is running
};
/** From a lookout with 8 defenders to a fortress with 22. */
enum class Camp : uint8_t { Lookout, Supply, Checkpoint, Fortress };
struct Guard { Foe foe = Foe::Watchman; Role role = Role::None; Vec3 post; float faces = 0.f; std::vector<Vec3> beat; };
struct Outpost
{
	std::string id, name, story;
	Region region = Region::Crownreach;
	Camp size = Camp::Lookout;
	Vec3 pos;
	float radius = 5000.f;
	std::vector<Guard> guards;
	Vec3 bell, rope;                      // the alarm, and where a hand reaches it
	Vec3 chest; float chestYaw = 0.f;
	Vec3 spare;                           // a second key
	Weapon arm = Weapon::Count;           // the weapon that is named after this place
	Vec3 rack; float rackYaw = 0.f;       // and the rack of its own that it stands in, beside the strongbox
	Vec3 banner; float bannerYaw = 0.f;
	Vec3 stand; float standYaw = 0.f;     // a stall, once it is free
	std::vector<Vec3> road;               // the way help comes
};
struct Arena
{
	Boss boss = Boss::Bellkeeper;
	Vec3 pos;
	float radius = 1500.f, yaw = 0.f;
	Vec3 gate;                            // where the player respawns nearby
	bool Open() const { return Dist2D(gate, pos) > 1.f; } // false until somebody has built it into the land
};
struct Sway { Vec3 a, b; };               // cable end points
/** Something that carries people. A round goes on for ever, like the lantern rafts of the delta. Anything else waits at one end until its brake is let off. */
struct Carrier
{
	std::string id, name;
	Region region = Region::Crownreach;
	Piece car = Piece::LiftCar;
	std::vector<Vec3> path;               // where the middle of its deck goes
	bool round = false;                   // a closed line, and the first point follows the last
	int cars = 1;                         // on a round, evenly spaced. Otherwise two at most, and they change places
	Vec3 beside;                          // from the first car's line to the second's
	float yaw = 0.f;                      // how a waiting car stands. Rafts look where they go
	float speed = 160.f;
	Vec3 half;                            // half of the deck, along and across the car
	float rope = 0.f;                     // height where its rope ends, or zero
	Layer layer = Layer::Always;          // a car that is not there before somebody has mended it
};
struct Route { const char* id; const char* name; std::vector<Vec3> way; float limit = 0.f; }; // seconds for a race over it, or zero for the usual pace

/** The whole map: terrain function, building placement, points of interest and an exact collision model. */
class AFTERBELLRULES_API World : public IWorldProbe
{
public:
	std::vector<Placement> items;
	std::vector<Placement> giants;        // karst towers round the horizon: always shown, never streamed
	std::vector<Thing> things;
	std::vector<Encounter> encounters;
	std::vector<Outpost> outposts;
	std::vector<WorkMark> marks;              // what the elements work on
	std::vector<Gatework> works;             // and what that moves
	std::vector<Craftwork> crafts;            // what wants a tool, see Craft.h
	std::vector<ReachMark> reachMarks;            // what only a good shot makes use of
	Arena arenas[kBosses];
	std::vector<Vec3> bars;               // swing bar tips, for hints
	std::vector<Vec3> anchors;            // lit bell anchors for Sky Hook
	std::vector<Route> routes;
	std::vector<Carrier> carriers;
	std::vector<std::vector<Vec3>> roads; // the ground network, in world space
	Vec3 start;
	float startYaw = 90.f;
	Vec3 ferryFrom, ferryTo;

	World() = default;
	World(const World&) = delete;
	World& operator=(const World&) = delete;
	/** Fills everything above. Deterministic. */
	void Build();
	/** Weeds, gravel, loose slabs, leaves and sacks on one 16 m square. Deterministic and only for show. Needs the solids. */
	void Dress(int cx, int cy, std::vector<Placement>& out) const;
	/** Prepares the collision grid used by the offline tests, the map preview and validation. */
	void BuildSolids();

	/** Terrain height in cm at a point in cm. */
	static float Height(float x, float y);
	/** Terrain height as the 2 m mesh sees it. */
	float MeshHeight(float x, float y) const;
	static Mat GroundMat(float x, float y, float z, float up);
	static float WaterAt(float x, float y);
	/** Which way a river runs here. False away from every river; whether there is water at this height is for the caller to ask. */
	static bool Flow(const Vec3& p, Vec3& dir);
	/** How much of the tide reaches a place, 0..1: the harbor on the first shore and the salt pans on the second. The water material uses the same formula. */
	static float TideShare(float x, float y) { return std::max(Clamp01((kTideEdge - x) / kTideFade), Clamp01((y - kCoveEast) / kTideFade) * Clamp01((x - kCoveNorth) / kTideFade)); }
	static Region RegionAt(const Vec3& p);
	static Vec3 Centre(Region r);
	const Thing* FindThing(const std::string& id) const;
	int ThingIndex(const std::string& id) const;

	std::bitset<static_cast<size_t>(kLayers)> layers{1u};
	void SetLayer(Layer l, bool on) { layers.set(static_cast<size_t>(l), on); }
	/** Puts somebody or something in another place for a while, and back. `moved` keeps them as they were built. */
	void MoveThing(int i, const Vec3& pos, float yaw, std::vector<Vec3> path = {});
	void ReturnThing(int i);
	void ReturnThings() { while (!moved.empty()) { ReturnThing(moved.begin()->first); } }
	std::map<int, Thing> moved;

	RayHit Ray(const Vec3& a, const Vec3& b) const override;
	bool Free(const Vec3& feet, float radius, float height) const override;
	float Ground(const Vec3& from, float drop) const override;
	float Reach(const Vec3& a, const Vec3& b, float radius) const override;
	/** Capsule sweep. `feet` are the capsule's lowest points. `slimToo` is false for the camera, which passes posts and signs. */
	RayHit Sweep(const Vec3& a, const Vec3& b, float radius, float height, bool slimToo = true) const;
	/** Numbers of the posts, signs and lantern stands that stand in the line of sight from `eye` to somebody with his feet here. Sorted. */
	void Between(const Vec3& eye, const Vec3& feet, std::vector<int>& out, float tall = 180.f) const;
	/** Pushes a capsule out of anything it overlaps. */
	Vec3 Resolve(const Vec3& feet, float radius, float height) const;
	size_t SolidCount() const { return solids.size(); }

	/** Solid things that come, go or move while the game runs: gates, ice, raised walls. The same key replaces the old one. */
	void SetLoose(int key, Piece p, const Vec3& cm, float yaw, const Vec3& scale = {1.f, 1.f, 1.f});
	void DropLoose(int key);
	void ClearLoose() { loose.clear(); }
	/** Leaves keys from..to out of every question until it is called again with false. */
	void MuteLoose(int from, int to, bool mute);
	/** The key of the loose thing under these feet, or -1. */
	int LooseUnder(const Vec3& feet) const;

private:
	struct Solid { Hull hull; Layer layer; int item; bool slim = false; };
	struct Shift { int key; Piece piece; Vec3 pos; float yaw; Vec3 scale; bool mute; Vec3 lo, hi; std::vector<Solid> solids; };
	std::vector<Shift> loose;
	std::vector<Solid> solids;
	std::unordered_map<int64_t, std::vector<int>> cells, slim;     // slim: numbers of placed posts and signs
	void FindSlim();
	mutable std::vector<float> grid;
	mutable std::vector<uint32_t> seen;
	mutable uint32_t stamp = 0;
	float GridAt(int ix, int iy) const;
	template <class F> void Near(const Vec3& lo, const Vec3& hi, F&& f) const;

public:
	// Layout helpers, metres in and centimetres stored.
	int Put(Piece p, float x, float y, float yaw = 0.f, float lift = 0.f, const Vec3& scale = {1.f, 1.f, 1.f}, Layer layer = Layer::Always);
	int PutAt(Piece p, const Vec3& cm, float yaw = 0.f, const Vec3& scale = {1.f, 1.f, 1.f}, Layer layer = Layer::Always);
	Thing& AddThing(ThingKind k, const std::string& id, const std::string& name, Region r, const Vec3& pos, float yaw = 0.f, const std::string& text = {});
	Region building = Region::Crownreach;
	void BuildOutposts();
	void BuildRanged();                   // who teaches, sells and carries what is fired
	void BuildMarks();
	void BuildCraft();
	void BuildReach();                    // ReachPlaces.cpp: watch bells, hoists and plates
	/** Fallen trees, shoals and the rest of the ground that asks for the right mount. */
	void BuildByways();
};
/** Vec3 in metres with height taken from the terrain plus a lift. */
AFTERBELLRULES_API Vec3 OnLand(float mx, float my, float lift = 0.f);
/** Copies the road network, used by layout, the map screen and tests. */
void RoadLines(std::vector<std::vector<Vec3>>& out);
} // namespace ab
