#include "ab/World.h"

// The small things that make ground look used: where they lie follows walls, damp and wear, not chance alone.
namespace ab
{
void World::Dress(int cx, int cy, std::vector<Placement>& out) const
{
	const float x0 = static_cast<float>(cx) * kDress, y0 = static_cast<float>(cy) * kDress;
	if (x0 < kMapSouth + kDress || x0 + kDress > kMapNorth - kDress || y0 < kMapWest + kDress || y0 + kDress > kMapEast - kDress) { return; }
	Rng r(static_cast<uint32_t>(cx * 7349 + 100003) * 31u ^ static_cast<uint32_t>(cy * 9151 + 200003) * 17u);
	constexpr int n = 14;
	const float step = kDress / static_cast<float>(n);
	const float damp0 = 1.f / 900.f, wear0 = 1.f / 1400.f;
	for (int j = 0; j < n; ++j)
	{
		for (int i = 0; i < n; ++i)
		{
			const float x = x0 + (static_cast<float>(i) + r.F()) * step, y = y0 + (static_cast<float>(j) + r.F()) * step;
			const float roll = r.F(), pick = r.F(), yaw = r.R(0.f, 360.f), size = r.R(0.75f, 1.25f);
			const float z = MeshHeight(x, y);
			if (z < WaterAt(x, y) + 25.f) { continue; }
			const float slope = Norm({MeshHeight(x - 100.f, y) - MeshHeight(x + 100.f, y), MeshHeight(x, y - 100.f) - MeshHeight(x, y + 100.f), 200.f}).z;
			const Mat m = GroundMat(x, y, z, slope);
			// Fights and feet wear an arena down: nothing tall grows in it, and little at all in the middle.
			float worn = 0.f;
			for (const Arena& a : arenas) { if (a.radius > 0.f && std::fabs(a.pos.x - x) < a.radius && std::fabs(a.pos.y - y) < a.radius && std::fabs(a.pos.z - z) < 500.f) { worn = std::max(worn, 1.f - Smooth(0.72f, 1.f, std::hypot(a.pos.x - x, a.pos.y - y) / a.radius)); } }
			// Everything stands upright, so on a slope tufts go in deeper at the root, and flat things would hang in the air.
			const bool steep = slope < 0.88f;
			const Vec3 at(x, y, z - std::min(18.f, 15.f * std::sqrt(std::max(0.f, 1.f - slope * slope)) / std::max(0.3f, slope)));
			const auto Lay = [&](Piece p, float k) { if (steep && p != Piece::GrassTuft && p != Piece::WeedTuft) { return; } out.push_back({p, at, yaw, {k, k, k}, Layer::Always, Region::Crownreach}); };
			const float damp = Fbm(x * damp0, y * damp0, 3, 301u), wear = Fbm(x * wear0 + 40.f, y * wear0, 3, 302u);
			if (m == Mat::Cobble || m == Mat::Basalt)
			{
				if (!Free(at + Vec3(0.f, 0.f, 16.f), 6.f, 90.f)) { continue; }
				const bool wall = !Free(at + Vec3(0.f, 0.f, 16.f), 85.f, 170.f);
				if (wall)
				{
					if (roll < 0.34f) { Lay(Piece::WeedTuft, size); }
					else if (roll < 0.40f) { Lay(Piece::Litter, size); }
					else if (roll < 0.415f) { Lay(Piece::Sacks, 0.9f * size); }
					else if (roll < 0.435f) { Lay(Piece::Pots, 0.8f * size); }
					else if (roll < 0.52f) { Lay(Piece::Gravel, size); }
					continue;
				}
				// Weeds, stones and lifted slabs share the worn patches. The rest stays swept by feet.
				const float old = Smooth(0.47f, 0.60f, wear), wet = Smooth(0.46f, 0.60f, damp);
				if (roll < 0.16f * old) { Lay(Piece::Gravel, size * 1.2f); }
				else if (roll < 0.16f * old + 0.15f * wet) { Lay(Piece::WeedTuft, size * 0.85f); }
				else if (roll > 1.f - 0.055f * old) { Lay(Piece::LooseSlab, size); }
				else if (roll > 0.945f - 0.05f * wet && roll < 0.945f) { Lay(Piece::Litter, size); }
			}
			else if (m == Mat::Grass)
			{
				const float thick = 0.35f + 0.6f * Smooth(0.36f, 0.56f, damp);
				if (roll < thick * (1.f - 0.85f * worn)) { Lay(Piece::GrassTuft, size * (0.8f + 0.5f * pick) * (1.f - 0.6f * worn)); }
				else if (roll > 0.985f) { Lay(Piece::Gravel, size * 1.5f); }
			}
			else if (m == Mat::Earth)
			{
				if (roll < 0.07f) { Lay(Piece::Gravel, size * 1.3f); }
				else if (roll < 0.07f + 0.14f * damp) { Lay(Piece::GrassTuft, size * 0.7f); }
				else if (roll > 0.98f) { Lay(Piece::Litter, size); }
			}
			else if ((m == Mat::Snow || m == Mat::Rock || m == Mat::Sand) && roll < 0.02f) { Lay(Piece::Gravel, size * 2.f); }
		}
	}
}
} // namespace ab
