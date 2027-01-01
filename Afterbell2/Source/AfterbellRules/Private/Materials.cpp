#include "ab/Kit.h"

namespace ab
{
const MatDef& GetMat(Mat m)
{
	static const MatDef defs[kMats] = {
		{"RoofTile", 0.040f, 0.043f, 0.050f, 0.34f, 0.f, 0.f, Pattern::Tiles, 150.f, false},
		{"RoofRidge", 0.050f, 0.048f, 0.046f, 0.42f, 0.f, 0.f, Pattern::Blocks, 150.f, false},
		{"WoodDark", 0.055f, 0.030f, 0.018f, 0.55f, 0.f, 0.f, Pattern::Planks, 200.f, false},
		{"WoodRed", 0.170f, 0.038f, 0.022f, 0.55f, 0.f, 0.f, Pattern::Planks, 200.f, false},
		{"Plaster", 0.360f, 0.300f, 0.230f, 0.85f, 0.f, 0.f, Pattern::Plain, 300.f, false},
		{"PaperLit", 1.000f, 0.030f, 0.012f, 0.80f, 0.f, 1.25f, Pattern::Paper, 40.f, false},
		{"Stone", 0.230f, 0.215f, 0.195f, 0.80f, 0.f, 0.f, Pattern::Blocks, 300.f, false},
		{"StoneMoss", 0.150f, 0.170f, 0.105f, 0.88f, 0.f, 0.f, Pattern::Blocks, 300.f, false},
		{"StoneDark", 0.085f, 0.082f, 0.085f, 0.72f, 0.f, 0.f, Pattern::Blocks, 300.f, false},
		{"Cobble", 0.130f, 0.118f, 0.105f, 0.45f, 0.f, 0.f, Pattern::Blocks, 600.f, false},
		{"ClothRed", 0.330f, 0.030f, 0.025f, 0.85f, 0.f, 0.f, Pattern::Weave, 40.f, true},
		{"ClothTeal", 0.015f, 0.270f, 0.250f, 0.80f, 0.f, 0.f, Pattern::Weave, 40.f, true},
		{"ClothCream", 0.560f, 0.440f, 0.290f, 0.88f, 0.f, 0.f, Pattern::Weave, 40.f, true},
		{"ClothBlue", 0.050f, 0.090f, 0.190f, 0.85f, 0.f, 0.f, Pattern::Weave, 40.f, true},
		{"Bronze", 0.360f, 0.200f, 0.080f, 0.38f, 1.f, 0.f, Pattern::Plain, 150.f, false},
		{"Gold", 0.830f, 0.530f, 0.170f, 0.30f, 1.f, 0.f, Pattern::Plain, 150.f, false},
		{"LanternGlow", 1.000f, 0.400f, 0.090f, 0.60f, 0.f, 3.4f, Pattern::Paper, 40.f, false},
		{"Earth", 0.120f, 0.090f, 0.060f, 0.92f, 0.f, 0.f, Pattern::Ground, 400.f, false},
		{"Grass", 0.075f, 0.105f, 0.038f, 0.92f, 0.f, 0.f, Pattern::Ground, 400.f, false},
		{"Leaf", 0.030f, 0.062f, 0.030f, 0.85f, 0.f, 0.f, Pattern::Foliage, 100.f, true},
		{"Maple", 0.460f, 0.055f, 0.022f, 0.78f, 0.f, 0.f, Pattern::Foliage, 100.f, true},
		{"Bark", 0.080f, 0.055f, 0.038f, 0.92f, 0.f, 0.f, Pattern::Bark, 150.f, false},
		{"DeadBark", 0.190f, 0.175f, 0.155f, 0.92f, 0.f, 0.f, Pattern::Bark, 150.f, false},
		{"Snow", 0.780f, 0.830f, 0.900f, 0.62f, 0.f, 0.f, Pattern::Ground, 600.f, false},
		{"Ice", 0.320f, 0.520f, 0.640f, 0.12f, 0.f, 0.05f, Pattern::Plain, 300.f, false},
		{"Basalt", 0.040f, 0.036f, 0.036f, 0.70f, 0.f, 0.f, Pattern::Blocks, 300.f, false},
		{"Lava", 1.000f, 0.180f, 0.020f, 0.70f, 0.f, 12.f, Pattern::Swirl, 400.f, false},
		{"Water", 0.020f, 0.060f, 0.070f, 0.06f, 0.f, 0.f, Pattern::Water, 900.f, true},
		{"Mirror", 0.560f, 0.600f, 0.660f, 0.03f, 1.f, 0.f, Pattern::Plain, 400.f, false},
		{"Porcelain", 0.780f, 0.790f, 0.780f, 0.16f, 0.f, 0.f, Pattern::Plain, 200.f, false},
		{"PorcelainBlue", 0.050f, 0.110f, 0.360f, 0.18f, 0.f, 0.f, Pattern::Swirl, 90.f, false},
		{"Rope", 0.330f, 0.230f, 0.130f, 0.92f, 0.f, 0.f, Pattern::Weave, 24.f, false},
		{"Rock", 0.190f, 0.180f, 0.165f, 0.88f, 0.f, 0.f, Pattern::Ground, 800.f, false},
		{"Sand", 0.360f, 0.290f, 0.200f, 0.90f, 0.f, 0.f, Pattern::Ground, 500.f, false},
		{"Sail", 0.420f, 0.370f, 0.290f, 0.90f, 0.f, 0.f, Pattern::Weave, 60.f, true},
		{"SpiritCyan", 0.160f, 0.900f, 1.000f, 0.40f, 0.f, 9.f, Pattern::Plain, 100.f, true},
		{"SpiritGold", 1.000f, 0.700f, 0.230f, 0.40f, 0.f, 9.f, Pattern::Plain, 100.f, true},
		{"SpiritViolet", 0.560f, 0.260f, 1.000f, 0.40f, 0.f, 8.f, Pattern::Plain, 100.f, true},
		{"Skin", 0.235f, 0.112f, 0.062f, 0.55f, 0.f, 0.f, Pattern::Plain, 60.f, false},
		{"Hair", 0.014f, 0.010f, 0.009f, 0.70f, 0.f, 0.f, Pattern::Bark, 12.f, false},
		{"Ivory", 0.640f, 0.540f, 0.390f, 0.90f, 0.f, 0.f, Pattern::Weave, 18.f, true},
		{"Ink", 0.008f, 0.008f, 0.009f, 0.75f, 0.f, 0.f, Pattern::Plain, 60.f, true},
		{"Hakama", 0.030f, 0.024f, 0.024f, 0.90f, 0.f, 0.f, Pattern::Weave, 18.f, true},
		{"Leather", 0.070f, 0.036f, 0.020f, 0.60f, 0.f, 0.f, Pattern::Plain, 40.f, false},
		{"RobeRed", 0.230f, 0.018f, 0.018f, 0.82f, 0.f, 0.f, Pattern::Weave, 24.f, true},
		{"ArmorDark", 0.050f, 0.042f, 0.040f, 0.42f, 0.8f, 0.f, Pattern::Plain, 60.f, false},
		{"Mask", 0.740f, 0.690f, 0.600f, 0.40f, 0.f, 0.f, Pattern::Plain, 60.f, false},
		{"Steel", 0.500f, 0.510f, 0.530f, 0.24f, 1.f, 0.f, Pattern::Plain, 60.f, false},
		{"SkinPale", 0.480f, 0.310f, 0.215f, 0.55f, 0.f, 0.f, Pattern::Plain, 60.f, false},
		{"ClothGrey", 0.150f, 0.145f, 0.140f, 0.90f, 0.f, 0.f, Pattern::Weave, 24.f, true},
		{"Fur", 0.180f, 0.130f, 0.085f, 0.95f, 0.f, 0.f, Pattern::Bark, 20.f, false},
		{"PaperDim", 0.200f, 0.165f, 0.125f, 0.80f, 0.f, 0.f, Pattern::Paper, 40.f, false},
		{"LanternRed", 1.000f, 0.014f, 0.006f, 0.60f, 0.f, 2.1f, Pattern::Paper, 40.f, false},
		{"Needles", 0.030f, 0.048f, 0.026f, 0.85f, 0.f, 0.f, Pattern::Foliage, 100.f, true},
		{"Weeds", 0.075f, 0.085f, 0.035f, 0.85f, 0.f, 0.f, Pattern::Foliage, 100.f, true},
		{"Flame", 1.000f, 0.260f, 0.030f, 0.60f, 0.f, 9.f, Pattern::Plain, 60.f, true},
		{"SoulFlame", 0.080f, 0.620f, 0.900f, 0.60f, 0.f, 9.f, Pattern::Plain, 60.f, true},
		{"Salt", 0.700f, 0.680f, 0.630f, 0.55f, 0.f, 0.f, Pattern::Ground, 600.f, false},
		{"RedEarth", 0.260f, 0.120f, 0.055f, 0.93f, 0.f, 0.f, Pattern::Ground, 400.f, false},
		{"RedRock", 0.300f, 0.140f, 0.075f, 0.90f, 0.f, 0.f, Pattern::Ground, 800.f, false},
		{"Mud", 0.070f, 0.058f, 0.042f, 0.42f, 0.f, 0.f, Pattern::Ground, 400.f, false},
		{"Blossom", 0.720f, 0.430f, 0.460f, 0.80f, 0.f, 0.f, Pattern::Foliage, 100.f, true},
		{"Granite", 0.285f, 0.280f, 0.255f, 0.82f, 0.f, 0.f, Pattern::Ground, 260.f, false}, // hewn and carved stone, without joints
	};
	static_assert(sizeof(defs) / sizeof(defs[0]) == static_cast<size_t>(kMats));
	return defs[static_cast<int>(m)];
}

Mat Asleep(Mat m)
{
	if (GetMat(m).glow < 1.f) { return m; }
	switch (m)
	{
	case Mat::SpiritCyan: case Mat::SpiritViolet: case Mat::SoulFlame: return Mat::Steel;
	case Mat::PaperLit: return Mat::PaperDim;
	default: return Mat::Bronze;
	}
}
const PaintDef& GetPaint(Mat m)
{
	// Sets named Plain, Cloth and Paper are mid grey, so their tints are about twice the colour they give.
	// The pictures of laid stone are darker than the stone is meant to be, and rain darkens them again: without a tint, walls and gates come out black.
	static const PaintDef defs[kMats] = {
		{"Tile", 1.f, 1.f, 1.f}, {"Tile", 1.15f, 1.12f, 1.08f}, {"Timber", 1.f, 1.f, 1.f}, {"TimberRed", 1.f, 1.f, 1.f}, {"Plaster", 1.f, 1.f, 1.f}, {"Paper", 1.6f, 0.042f, 0.016f},
		{"Blocks", 1.45f, 1.42f, 1.38f}, {"BlocksMoss", 1.40f, 1.40f, 1.25f}, {"BlocksDark", 1.30f, 1.29f, 1.27f}, {"Slabs", 1.f, 1.f, 1.f},
		{"Cloth", 0.42f, 0.035f, 0.030f}, {"Cloth", 0.030f, 0.300f, 0.290f}, {"Cloth", 0.82f, 0.72f, 0.56f}, {"Cloth", 0.10f, 0.16f, 0.30f},
		{"Bronze", 1.f, 1.f, 1.f}, {"Plain", 1.45f, 0.95f, 0.34f}, {"Paper", 1.6f, 0.62f, 0.14f}, {"Earth", 1.f, 1.f, 1.f}, {"Grass", 1.f, 1.f, 1.f},
		{"Leaves", 0.30f, 0.62f, 0.26f}, {"Leaves", 0.62f, 0.085f, 0.045f}, {"Bark", 1.f, 1.f, 1.f}, {"Bark", 1.8f, 1.8f, 1.75f},
		{"Snow", 1.f, 1.f, 1.f}, {"Plain", 0.60f, 0.95f, 1.15f}, {"BlocksDark", 0.62f, 0.58f, 0.58f}, {"Plain", 2.f, 0.36f, 0.04f}, {"Plain", 0.04f, 0.12f, 0.14f}, {"Plain", 1.1f, 1.2f, 1.3f},
		{"Plain", 1.5f, 1.5f, 1.48f}, {"Plain", 0.12f, 0.24f, 0.75f}, {"Rope", 1.f, 1.f, 1.f}, {"Rock", 1.f, 1.f, 1.f}, {"Sand", 1.f, 1.f, 1.f}, {"Cloth", 0.70f, 0.62f, 0.48f},
		{"Plain", 0.32f, 1.8f, 2.f}, {"Plain", 2.f, 1.4f, 0.46f}, {"Plain", 1.12f, 0.52f, 2.f},
		{"Plain", 0.47f, 0.224f, 0.124f}, {"Bark", 0.30f, 0.24f, 0.24f}, {"Cloth", 0.98f, 0.86f, 0.64f}, {"Cloth", 0.020f, 0.020f, 0.022f}, {"Cloth", 0.065f, 0.056f, 0.054f}, {"Plain", 0.150f, 0.085f, 0.050f},
		{"Cloth", 0.36f, 0.030f, 0.030f}, {"Plain", 0.11f, 0.095f, 0.090f}, {"Plain", 1.25f, 1.15f, 0.98f}, {"Plain", 1.0f, 1.02f, 1.06f}, {"Plain", 0.96f, 0.62f, 0.43f}, {"Cloth", 0.30f, 0.29f, 0.28f}, {"Bark", 2.2f, 1.9f, 1.5f},
		{"Paper", 0.42f, 0.35f, 0.27f}, {"Paper", 1.5f, 0.016f, 0.007f}, {"Needles", 1.f, 1.f, 1.f}, {"Weeds", 1.f, 1.f, 1.f}, {"Plain", 2.f, 0.52f, 0.06f}, {"Plain", 0.16f, 1.24f, 1.8f},
		{"Snow", 0.94f, 0.88f, 0.80f}, {"Earth", 2.1f, 1.30f, 0.85f}, {"Rock", 1.60f, 0.82f, 0.50f}, {"Earth", 0.60f, 0.64f, 0.66f},
		{"Leaves", 1.25f, 0.78f, 0.82f}, {"Rock", 2.9f, 2.78f, 2.6f},
	};
	static_assert(sizeof(defs) / sizeof(defs[0]) == static_cast<size_t>(kMats));
	return defs[static_cast<int>(m)];
}
} // namespace ab
