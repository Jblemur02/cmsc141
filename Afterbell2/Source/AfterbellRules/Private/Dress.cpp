#include "FarLand.h"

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
			if (z < WaterAt(x, y) + 25.f || Ground({x, y, z + 80.f}, 90.f) > z + 2.f) { continue; } // nothing grows in water, nor through a floor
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
			// Where feet, hooves and wheels go beyond the strait nothing grows and nothing is left lying: roads, crossings, yards, arenas and the middle of paved courts.
			const bool trodden = y > kFarShore && (FarTread(x / kM, y / kM, Fbm(x / kM * 0.03f, y / kM * 0.03f, 3, 91u)) != Mat::Count || (m == Mat::Cobble && Free(at + Vec3(0.f, 0.f, 16.f), 85.f, 170.f)));
			if (y > kFarShore && (trodden || m != Mat::Cobble))
			{
				// Beyond the strait every region has its own litter, and nobody sweeps.
				if (!Free(at + Vec3(0.f, 0.f, 16.f), 10.f, 90.f)) { continue; }
				const Region land = m == Mat::Earth || m == Mat::Grass || m == Mat::Sand ? RegionAt(at) : Region::Count;
				float tufts = 0.f, weeds = 0.f, stones = 0.02f, scraps = 0.f, stone = 1.4f;
				switch (m)
				{
				case Mat::Salt: stones = 0.004f; break;
				case Mat::RedEarth: stones = 0.06f; weeds = 0.012f + 0.07f * Smooth(0.48f, 0.62f, damp); break;
				case Mat::RedRock: stones = 0.10f; stone = 2.f; break;
				case Mat::Basalt: stones = 0.08f; stone = 1.8f; weeds = 0.05f * Smooth(0.46f, 0.60f, damp); break;
				case Mat::Mud: weeds = 0.30f * Smooth(0.38f, 0.56f, damp); stones = 0.f; break;
				case Mat::StoneMoss: weeds = 0.20f; stones = 0.05f; break;
				case Mat::Sand: stones = 0.03f; scraps = land == Region::OchreExpanse ? 0.f : 0.004f; break;
				case Mat::Grass: tufts = (land == Region::BasaltMarch ? 0.12f : 0.30f) + 0.6f * Smooth(0.36f, 0.56f, damp); stones = 0.012f; scraps = land == Region::OrchardOfNames ? 0.02f : 0.f; break;
				case Mat::Earth: tufts = 0.14f * damp; stones = land == Region::BasaltMarch ? 0.12f : 0.06f; scraps = land == Region::BasaltMarch || land == Region::ReedDelta ? 0.f : 0.01f; break;
				default: break;
				}
				if (trodden) { tufts = weeds = scraps = 0.f; stones *= 0.6f; }
				if (roll < tufts) { Lay(Piece::GrassTuft, size * (0.8f + 0.5f * pick)); }
				else if (roll < tufts + weeds) { Lay(Piece::WeedTuft, size * (m == Mat::Mud ? 1.6f : 1.f)); }
				else if (roll > 1.f - stones) { Lay(Piece::Gravel, size * stone); }
				else if (roll > 1.f - stones - scraps) { Lay(Piece::Litter, size); }
			}
			else if (m == Mat::Cobble || m == Mat::Basalt)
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
