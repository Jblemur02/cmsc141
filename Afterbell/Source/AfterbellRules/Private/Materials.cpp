#include "ab/Kit.h"

namespace ab
{
const MatDef& GetMat(Mat m)
{
	static const MatDef defs[kMats] = {
		{"RoofTile", 0.040f, 0.043f, 0.050f, 0.34f, 0.f, 0.f, Pattern::Tiles, 120.f, false},
		{"RoofRidge", 0.050f, 0.048f, 0.046f, 0.42f, 0.f, 0.f, Pattern::Blocks, 120.f, false},
		{"WoodDark", 0.055f, 0.030f, 0.018f, 0.55f, 0.f, 0.f, Pattern::Planks, 160.f, false},
		{"WoodRed", 0.170f, 0.038f, 0.022f, 0.55f, 0.f, 0.f, Pattern::Planks, 160.f, false},
		{"Plaster", 0.360f, 0.300f, 0.230f, 0.85f, 0.f, 0.f, Pattern::Plain, 260.f, false},
		{"PaperLit", 1.000f, 0.520f, 0.180f, 0.80f, 0.f, 3.2f, Pattern::Paper, 110.f, false},
		{"Stone", 0.230f, 0.215f, 0.195f, 0.80f, 0.f, 0.f, Pattern::Blocks, 240.f, false},
		{"StoneMoss", 0.150f, 0.170f, 0.105f, 0.88f, 0.f, 0.f, Pattern::Blocks, 300.f, false},
		{"StoneDark", 0.085f, 0.082f, 0.085f, 0.72f, 0.f, 0.f, Pattern::Blocks, 240.f, false},
		{"Cobble", 0.130f, 0.118f, 0.105f, 0.45f, 0.f, 0.f, Pattern::Blocks, 180.f, false},
		{"ClothRed", 0.330f, 0.030f, 0.025f, 0.85f, 0.f, 0.f, Pattern::Weave, 60.f, true},
		{"ClothTeal", 0.015f, 0.270f, 0.250f, 0.80f, 0.f, 0.f, Pattern::Weave, 60.f, true},
		{"ClothCream", 0.560f, 0.440f, 0.290f, 0.88f, 0.f, 0.f, Pattern::Weave, 60.f, true},
		{"ClothBlue", 0.050f, 0.090f, 0.190f, 0.85f, 0.f, 0.f, Pattern::Weave, 60.f, true},
		{"Bronze", 0.360f, 0.200f, 0.080f, 0.38f, 1.f, 0.f, Pattern::Plain, 150.f, false},
		{"Gold", 0.830f, 0.530f, 0.170f, 0.30f, 1.f, 0.f, Pattern::Plain, 150.f, false},
		{"LanternGlow", 1.000f, 0.470f, 0.130f, 0.60f, 0.f, 9.0f, Pattern::Paper, 40.f, false},
		{"Earth", 0.120f, 0.090f, 0.060f, 0.92f, 0.f, 0.f, Pattern::Ground, 500.f, false},
		{"Grass", 0.075f, 0.105f, 0.038f, 0.92f, 0.f, 0.f, Pattern::Ground, 500.f, false},
		{"Leaf", 0.030f, 0.062f, 0.030f, 0.85f, 0.f, 0.f, Pattern::Foliage, 140.f, true},
		{"Maple", 0.460f, 0.055f, 0.022f, 0.78f, 0.f, 0.f, Pattern::Foliage, 120.f, true},
		{"Bark", 0.080f, 0.055f, 0.038f, 0.92f, 0.f, 0.f, Pattern::Bark, 160.f, false},
		{"DeadBark", 0.190f, 0.175f, 0.155f, 0.92f, 0.f, 0.f, Pattern::Bark, 160.f, false},
		{"Snow", 0.780f, 0.830f, 0.900f, 0.62f, 0.f, 0.f, Pattern::Ground, 600.f, false},
		{"Ice", 0.320f, 0.520f, 0.640f, 0.12f, 0.f, 0.05f, Pattern::Plain, 300.f, false},
		{"Basalt", 0.040f, 0.036f, 0.036f, 0.70f, 0.f, 0.f, Pattern::Blocks, 260.f, false},
		{"Lava", 1.000f, 0.180f, 0.020f, 0.70f, 0.f, 12.f, Pattern::Swirl, 400.f, false},
		{"Water", 0.020f, 0.060f, 0.070f, 0.06f, 0.f, 0.f, Pattern::Water, 900.f, true},
		{"Mirror", 0.560f, 0.600f, 0.660f, 0.03f, 1.f, 0.f, Pattern::Plain, 400.f, false},
		{"Porcelain", 0.780f, 0.790f, 0.780f, 0.16f, 0.f, 0.f, Pattern::Plain, 200.f, false},
		{"PorcelainBlue", 0.050f, 0.110f, 0.360f, 0.18f, 0.f, 0.f, Pattern::Swirl, 90.f, false},
		{"Rope", 0.330f, 0.230f, 0.130f, 0.92f, 0.f, 0.f, Pattern::Weave, 24.f, false},
		{"Rock", 0.190f, 0.180f, 0.165f, 0.88f, 0.f, 0.f, Pattern::Ground, 700.f, false},
		{"Sand", 0.360f, 0.290f, 0.200f, 0.90f, 0.f, 0.f, Pattern::Ground, 500.f, false},
		{"Sail", 0.420f, 0.370f, 0.290f, 0.90f, 0.f, 0.f, Pattern::Weave, 90.f, true},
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
	};
	static_assert(sizeof(defs) / sizeof(defs[0]) == static_cast<size_t>(kMats));
	return defs[static_cast<int>(m)];
}
} // namespace ab
