#include "FarLand.h"

namespace ab
{
float FarHeight(float, float) { return -9.f; }
float FarWater(float, float) { return 0.f; }
Mat FarGround(float, float, float z, float up) { return up < 0.78f ? Mat::Rock : (z < 1.6f ? Mat::Sand : Mat::Grass); }
Vec3 FarCentre(Region r)
{
	// Reed Delta takes the aqueduct in. South: Ochre, then Basalt. North: the Orchard, then the Mirror Coast. All roads end at Stillwater.
	constexpr float c[kRegions - kShoreRegions][3] = {{250.f, 2850.f, 6.f}, {-1150.f, 3450.f, 40.f}, {-950.f, 4700.f, 90.f}, {1250.f, 3500.f, 70.f}, {1300.f, 4850.f, 40.f}, {150.f, 5450.f, 30.f}};
	const float* v = c[static_cast<int>(r) - kShoreRegions];
	return {v[0], v[1], v[2]};
}
void FarRoads(std::vector<std::vector<Vec3>>&) {}
} // namespace ab
