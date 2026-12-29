#include "Sculpt.h"

namespace ab
{
/** Surface nets: one point in every cell the skin passes through, joined across every grid edge it cuts. */
void Builder::Blob(Mat m, const Vec3& lo, const Vec3& hi, float step, const std::function<float(const Vec3&)>& d, float tile)
{
	const int nx = std::max(2, static_cast<int>(std::ceil((hi.x - lo.x) / step)) + 1), ny = std::max(2, static_cast<int>(std::ceil((hi.y - lo.y) / step)) + 1), nz = std::max(2, static_cast<int>(std::ceil((hi.z - lo.z) / step)) + 1);
	const auto I = [&](int x, int y, int z) { return static_cast<size_t>(z) * static_cast<size_t>(ny) * static_cast<size_t>(nx) + static_cast<size_t>(y) * static_cast<size_t>(nx) + static_cast<size_t>(x); };
	const auto P = [&](int x, int y, int z) { return lo + Vec3(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)) * step; };
	std::vector<float> v(static_cast<size_t>(nx) * static_cast<size_t>(ny) * static_cast<size_t>(nz));
	for (int z = 0; z < nz; ++z) { for (int y = 0; y < ny; ++y) { for (int x = 0; x < nx; ++x) { v[I(x, y, z)] = d(P(x, y, z)); } } }
	const float e = step * 0.22f;
	const auto Out = [&](const Vec3& p) { return Norm({d(p + Vec3(e, 0.f, 0.f)) - d(p - Vec3(e, 0.f, 0.f)), d(p + Vec3(0.f, e, 0.f)) - d(p - Vec3(0.f, e, 0.f)), d(p + Vec3(0.f, 0.f, e)) - d(p - Vec3(0.f, 0.f, e))}, {0.f, 0.f, 1.f}); };
	std::vector<int> cell(v.size(), -1);
	std::vector<Vec3> pos, nrm;
	for (int z = 0; z + 1 < nz; ++z)
	{
		for (int y = 0; y + 1 < ny; ++y)
		{
			for (int x = 0; x + 1 < nx; ++x)
			{
				Vec3 sum;
				int cuts = 0;
				for (int a = 0; a < 3; ++a)
				{
					for (int k = 0; k < 4; ++k)
					{
						int c[3] = {x, y, z};
						c[(a + 1) % 3] += k & 1; c[(a + 2) % 3] += k >> 1;
						int f[3] = {c[0], c[1], c[2]};
						f[a] += 1;
						const float d0 = v[I(c[0], c[1], c[2])], d1 = v[I(f[0], f[1], f[2])];
						if ((d0 < 0.f) == (d1 < 0.f)) { continue; }
						sum += Mix(P(c[0], c[1], c[2]), P(f[0], f[1], f[2]), d0 / (d0 - d1));
						++cuts;
					}
				}
				if (cuts == 0) { continue; }
				Vec3 p = sum * (1.f / static_cast<float>(cuts));
				// One step onto the true skin, kept inside the cell so that no face can fold over.
				const Vec3 n = Out(p);
				p += n * Clamp(-d(p), -step * 0.45f, step * 0.45f);
				cell[I(x, y, z)] = static_cast<int>(pos.size());
				pos.push_back(p); nrm.push_back(Out(p));
			}
		}
	}
	const float size = tile > 0.f ? tile : GetMat(m).tile;
	const auto Face = [&](int a, int b0, int c, int e0)
	{
		if (a < 0 || b0 < 0 || c < 0 || e0 < 0) { return; }
		const int q[4] = {a, b0, c, e0};
		const Vec3 n = nrm[static_cast<size_t>(a)] + nrm[static_cast<size_t>(b0)] + nrm[static_cast<size_t>(c)] + nrm[static_cast<size_t>(e0)];
		const float ax = std::fabs(n.x), ay = std::fabs(n.y), az = std::fabs(n.z);
		const auto Uv = [&](const Vec3& w) -> Vec2 { return az >= ax && az >= ay ? Vec2{w.x / size, w.y / size} : ax >= ay ? Vec2{w.y / size, -w.z / size} : Vec2{w.x / size, -w.z / size}; };
		for (int t = 0; t < 2; ++t)
		{
			const size_t i = static_cast<size_t>(q[0]), j = static_cast<size_t>(q[1 + t]), k = static_cast<size_t>(q[2 + t]);
			Put(m, {pos[i], pos[j], pos[k]}, {nrm[i], nrm[j], nrm[k]}, {Uv(pos[i]), Uv(pos[j]), Uv(pos[k])});
		}
	};
	for (int z = 1; z + 1 < nz; ++z)
	{
		for (int y = 1; y + 1 < ny; ++y)
		{
			for (int x = 1; x + 1 < nx; ++x)
			{
				const bool in = v[I(x, y, z)] < 0.f;
				if (in != (v[I(x + 1, y, z)] < 0.f)) { Face(cell[I(x, y - 1, z - 1)], cell[I(x, y, z - 1)], cell[I(x, y, z)], cell[I(x, y - 1, z)]); }
				if (in != (v[I(x, y + 1, z)] < 0.f)) { Face(cell[I(x - 1, y, z - 1)], cell[I(x, y, z - 1)], cell[I(x, y, z)], cell[I(x - 1, y, z)]); }
				if (in != (v[I(x, y, z + 1)] < 0.f)) { Face(cell[I(x - 1, y - 1, z)], cell[I(x, y - 1, z)], cell[I(x, y, z)], cell[I(x - 1, y, z)]); }
			}
		}
	}
}
} // namespace ab
