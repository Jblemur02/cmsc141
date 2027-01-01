#pragma once
#include "ab/Duel.h"
#include <string>
#include <functional>
#include <vector>

namespace ab
{
enum class Mat : uint8_t
{
	RoofTile, RoofRidge, WoodDark, WoodRed, Plaster, PaperLit, Stone, StoneMoss, StoneDark, Cobble,
	ClothRed, ClothTeal, ClothCream, ClothBlue, Bronze, Gold, LanternGlow, Earth, Grass, Leaf, Maple, Bark, DeadBark,
	Snow, Ice, Basalt, Lava, Water, Mirror, Porcelain, PorcelainBlue, Rope, Rock, Sand, Sail,
	SpiritCyan, SpiritGold, SpiritViolet,
	Skin, Hair, Ivory, Ink, Hakama, Leather, RobeRed, ArmorDark, Mask, Steel, SkinPale, ClothGrey, Fur,
	PaperDim, LanternRed, Needles, Weeds, Flame, SoulFlame, Salt, RedEarth, RedRock, Mud, Blossom, Granite, Count
};
constexpr int kMats = static_cast<int>(Mat::Count);
enum class Pattern : uint8_t { Plain, Tiles, Planks, Blocks, Weave, Ground, Foliage, Bark, Swirl, Water, Paper };
struct MatDef
{
	const char* id;
	float r, g, b;           // linear base colour
	float rough, metal, glow;
	Pattern pattern;
	float tile;              // cm per texture repeat
	bool twoSided;
};
AFTERBELLRULES_API const MatDef& GetMat(Mat m);
/** What a glowing material looks like on a weapon that is put away. Everything that does not glow stays what it is. */
AFTERBELLRULES_API Mat Asleep(Mat m);
/** How a material is painted: a texture set from Tools/Art and a tint on top of it. */
struct PaintDef { const char* set; float r, g, b; };
AFTERBELLRULES_API const PaintDef& GetPaint(Mat m);

struct Vec2 { float x = 0.f, y = 0.f; };
struct MeshPart
{
	Mat mat = Mat::Stone;
	std::vector<Vec3> pos, nrm;
	std::vector<Vec2> uv;
	std::vector<uint32_t> idx;
};

/** A convex solid: corner points for the engine, planes for the rules. Points inside have Dot(n, p) <= d. */
struct Plane { Vec3 n; float d = 0.f; };
struct Hull
{
	std::vector<Vec3> pts;
	std::vector<Plane> planes;
	uint32_t tags = 0;
	Vec3 lo, hi;
	void Bound();
	Hull Moved(const Vec3& at, float yaw, const Vec3& scale) const;
	bool Contains(const Vec3& p, float grow = 0.f) const;
	/** Sweeps a vertical capsule core (radius `grow`, core height `tall`) and returns the entry fraction, or -1. */
	float Sweep(const Vec3& a, const Vec3& b, float grow, float tall, Vec3& normal) const;
	/** Depth of a vertical capsule inside this hull, or a negative value when apart. */
	float Depth(const Vec3& p, float grow, float tall, Vec3& normal) const;
};

/** A light that hangs in a model, in its own space. */
struct Glow { Vec3 pos; float reach = 700.f; bool red = true, soul = false; };

/** How far weather has pushed a point of a rock face out, in centimetres. */
float Weathering(const Vec3& p, float size);

struct AFTERBELLRULES_API Builder
{
	std::vector<MeshPart> parts;
	std::vector<Hull> solids;
	std::vector<Glow> glows;
	/** Models every tile, board and leaf. Only the asset bake asks for it: solids are the same either way. */
	bool fine = false;

	MeshPart& Part(Mat m);
	/** Triangles are wound for Unreal: clockwise when seen from the front. */
	void Tri(Mat m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& facing);
	void Quad(Mat m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& facing);
	void Smoothed(Mat m, const std::vector<Vec3>& grid, int cols, int rows, const Vec3& inside, bool flip = false);
	void Box(Mat m, const Vec3& centre, const Vec3& half, const Rot& r = {}, bool solid = true, uint32_t tags = 0);
	void Tube(Mat m, const Vec3& a, const Vec3& b, float r0, float r1, int sides, bool solid = false, bool caps = true, uint32_t tags = 0);
	void Ball(Mat m, const Vec3& c, const Vec3& radii, int seg, int rings, const Rot& r = {});
	void Lathe(Mat m, const Vec3& base, const std::vector<Vec2>& profile, int sides);
	void Cloth(Mat m, const std::vector<Vec3>& line, const Vec3& across, float width);
	/** A hip roof with upturned eaves and raised tile rows. */
	void Roof(const Vec3& eave, float hx, float hy, float rise, float ridge, float lift, bool ribs = true);
	void Lantern(const Vec3& top, float s);
	void SolidBox(const Vec3& centre, const Vec3& half, const Rot& r = {}, uint32_t tags = 0);
	void SolidHull(const std::vector<Vec3>& pts, uint32_t tags = 0);

	// The detailed shapes, in Detail.cpp.
	struct Slope
	{
		Vec3 eave, along, out;           // a point on the building's axis at eave height, and two unit directions
		float half0 = 0.f, half1 = 0.f;  // half widths at the eave and at the top
		float dist0 = 0.f, dist1 = 0.f;  // distance from the axis at the eave and at the top
		float rise = 0.f, bend = 1.f, lift = 0.f, flare = 0.f, wall = 0.f;
		Vec3 At(float u, float v) const;
	};
	struct Knot { Vec3 p; float w = 1.f; };
	void Put(Mat m, const Vec3 (&p)[3], const Vec3 (&n)[3], const Vec2 (&t)[3]);
	void Sheet(Mat m, const std::vector<Vec3>& pos, const std::vector<Vec2>& uv, int cols, int rows, const Vec3& facing, bool both = false);
	void Bevel(Mat m, const Vec3& centre, const Vec3& half, const Rot& r = {}, float cut = 1.2f);
	void Boards(Mat m, const Vec3& centre, const Vec3& half, const Rot& r, float wide = 26.f);
	void Craggy(Mat m, const Vec3& centre, const Vec3& half, const Rot& r, float rough);
	void Boulder(Mat m, const Vec3& at, const Vec3& r, uint32_t seed, int seg, int rings);
	void Sweep(Mat m, const std::vector<Knot>& path, const std::vector<Vec2>& shape, const Vec3& up);
	void Tiles(const Slope& s);
	void Hip(const Slope& s, float side);
	void Limb(Mat m, const std::vector<Knot>& path, int sides);
	void FineBox(Mat m, const Vec3& centre, const Vec3& half, const Rot& r);
	void FineRoof(const Vec3& eave, float hx, float hy, float rise, float ridge, float lift);
	void FineLantern(const Vec3& top, float s, bool red);
	void FineCloth(Mat m, const std::vector<Vec3>& line, const Vec3& across, float width);
	/** A smooth body from a distance function: below zero is inside. `step` is the size of its smallest detail, `tile` the size of one repeat of the picture. */
	void Blob(Mat m, const Vec3& lo, const Vec3& hi, float step, const std::function<float(const Vec3&)>& d, float tile = 0.f);
	/** What the next cloth carries: nothing, a ring, or the dark serpent. */
	enum class Sign : uint8_t { None, Ring, Serpent } emblem = Sign::None;
	Mat emblemInk = Mat::Ink;
};

enum class Piece : uint8_t
{
	HouseLow, HouseTall, HouseTower, TeaHouse, Hall, Stall, StallBlue, BellTower, Pagoda, GateWall, GateArch, Pier, Bridge, BridgeSpan,
	Wall, Stairs, LanternPost, Banner, Rope, BeamPole, BellAnchor, Crate, Barrel, Fence, Cart,
	Cedar, CedarSmall, Maple, DeadTree, Rock, Cliff, Boulder, Torii, Statue, Waterfall, WaterSheet,
	Junk, JunkWreck, ArchRuin, TowerRuin, Torch, Bollard, Furnace, Chimney, Rail, LavaSheet, MirrorFloor,
	Shrine, HiddenShrine, Lookout, RegionBell, Island, Column, Slab, Aqueduct, Monastery, SnowDrift, ArenaStone, ArenaDeck,
	Ferry, FlatRoofHall, Quay, Terrace, Winch, Lamp, LampLit, Seal, Brazier, BrazierLit, FrostBasin, WindChimes,
	Lion, SerpentBanner, BellFrame, WatchTower, CrateStack, CoveredCart, Armory, Scaffold, Chest, ChestOpen, Skiff,
	// Dressing: small things without collision that World::Dress scatters, and the far karst towers.
	WeedTuft, GrassTuft, Gravel, LooseSlab, Litter, Sacks, Pots, Karst, Reeds,
	// What the guardians of the far shore fight with. The rules put these up and take them down.
	RootHeart, RootLit, SealCut, SealPress, SealRead, SunLamp, SunDish, AnchorFoot, NamePage, Briar, ThornHedge, FareCoin, TideSheet,
	// What the elements work on, the far shore's sources, and what the powers put up. Fieldworks.cpp.
	MillTower, MillSails, BronzeSwitch, GateFrame, Portcullis, VineCurtain, FordPost, IceSlab, IceCracked, Raft, StonePlate, CrackedSlab, RootBank, RootUp, RootDown, LensStand, StoneStep, FieldStone,
	MillWheel, LiftStone, OrchardWell, LampTower, Rampart, IceWall, BrambleHedge, OilJar, Loft,
	// Ground for the right mount, and its marks. Trails.cpp says what each asks for.
	FallenTree, LongCedar, Shoal, MudBank, Scree, Withy, WithyLit, Beacon, BeaconLit, Skerry, Snare, SnareCut, TrailMark,
	// The second shore, west: the delta, the salt road, the quarry, and the crossing that leads to them.
	StiltHouse, ReedHall, Boardwalk, SluiceGate, WaterMill, MarketBarge, LanternRaft, NetRack,
	Tent, ShadeSail, WindMast, WindFlag, RockArch, Hoodoo, SaltHeap, WellSweep,
	QuarryHouse, Derrick, LiftFrame, LiftCar, LiftRope, BasaltColumns, BlockStack, ChainBridge,
	CrossingSpan, CrossingSlope, CrossingStub, CrossingStump, CrossingPier, CrossingGate, CrossingLeaf, Willow, Palm,
	// The second shore, east: Orchard of Names, Mirror Coast and Stillwater Reach.
	NameTree, FruitTree, GreatTree, RootBridge, RootRamp, RootColumn, TreeHouse, NameWall, SapPress,
	Lighthouse, LighthouseRuin, SaltMirror, TideHall, TideArcade, CliffWalk, SaltCones, LimeHouse,
	Terminal, PaperBoats, PaperBarge, Archive, ArchiveTower, FareGate, PageLines, LakeLamp, Causeway, LakeHouse,
	// The lens that turns on the coast tower, and what it throws at night.
	LensHead, LightSweep,
	// For a good shot: a hanging load and the plate that turns an arrow into a locker. PiecesReach.cpp.
	Hoist, HoistLoad, LoadSpill, BankPlate, Locker, LockerOpen, Count
};
constexpr int kPieces = static_cast<int>(Piece::Count);
struct KitMesh
{
	const char* id = "";
	std::vector<MeshPart> parts;
	std::vector<Hull> solids;
	std::vector<Glow> glows;
	Vec3 lo, hi;
	size_t Triangles() const { size_t n = 0; for (const MeshPart& p : parts) { n += p.idx.size() / 3; } return n; }
};
AFTERBELLRULES_API const KitMesh& GetPiece(Piece p);
/** The same piece with every detail modelled. Slow to make, so only the asset bake and the previews use it. */
AFTERBELLRULES_API KitMesh MakeFine(Piece p);
/** A post, a sign, a pole or a lantern stand: too thin to keep the camera away, and faded where it would hide Ren. Slim.cpp */
AFTERBELLRULES_API bool Slim(Piece p);
/** From where a placed piece begins to go and from where it is not drawn any more, in centimetres at its own size. Both 0: always drawn. */
AFTERBELLRULES_API void DrawReach(Piece p, float& fades, float& gone);
} // namespace ab
