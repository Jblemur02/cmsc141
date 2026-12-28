#pragma once
#include "ab/Duel.h"
#include <string>
#include <vector>

namespace ab
{
enum class Mat : uint8_t
{
	RoofTile, RoofRidge, WoodDark, WoodRed, Plaster, PaperLit, Stone, StoneMoss, StoneDark, Cobble,
	ClothRed, ClothTeal, ClothCream, ClothBlue, Bronze, Gold, LanternGlow, Earth, Grass, Leaf, Maple, Bark, DeadBark,
	Snow, Ice, Basalt, Lava, Water, Mirror, Porcelain, PorcelainBlue, Rope, Rock, Sand, Sail,
	SpiritCyan, SpiritGold, SpiritViolet,
	Skin, Hair, Ivory, Ink, Hakama, Leather, RobeRed, ArmorDark, Mask, Steel, SkinPale, ClothGrey, Fur, Count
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

struct AFTERBELLRULES_API Builder
{
	std::vector<MeshPart> parts;
	std::vector<Hull> solids;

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
};

enum class Piece : uint8_t
{
	HouseLow, HouseTall, HouseTower, TeaHouse, Hall, Stall, StallBlue, BellTower, Pagoda, GateWall, GateArch, Pier, Bridge, BridgeSpan,
	Wall, Stairs, LanternPost, Banner, Rope, BeamPole, BellAnchor, Crate, Barrel, Fence, Cart,
	Cedar, CedarSmall, Maple, DeadTree, Rock, Cliff, Boulder, Torii, Statue, Waterfall, WaterSheet,
	Junk, JunkWreck, ArchRuin, TowerRuin, Torch, Bollard, Furnace, Chimney, Rail, LavaSheet, MirrorFloor,
	Shrine, HiddenShrine, Lookout, RegionBell, Island, Column, Slab, Aqueduct, Monastery, SnowDrift, ArenaStone, ArenaDeck,
	Ferry, FlatRoofHall, Quay, Terrace, Winch, Lamp, LampLit, Seal, Count
};
constexpr int kPieces = static_cast<int>(Piece::Count);
struct KitMesh
{
	const char* id = "";
	std::vector<MeshPart> parts;
	std::vector<Hull> solids;
	Vec3 lo, hi;
	size_t Triangles() const { size_t n = 0; for (const MeshPart& p : parts) { n += p.idx.size() / 3; } return n; }
};
AFTERBELLRULES_API const KitMesh& GetPiece(Piece p);
} // namespace ab
