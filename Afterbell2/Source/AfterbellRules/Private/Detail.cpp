#include "ab/Kit.h"
#include <array>
#include <map>
#include <tuple>

// The modelled detail of the building kit: tiles, boards, chamfers, broken stone, ropes of cloth and branches.
// None of it changes a solid, so the tested routes and collisions hold whatever is drawn here.
namespace ab
{
namespace
{
uint32_t Seed(const Vec3& p) { return static_cast<uint32_t>(static_cast<int>(p.x * 1.3f)) * 73856093u ^ static_cast<uint32_t>(static_cast<int>(p.y * 1.7f)) * 19349663u ^ static_cast<uint32_t>(static_cast<int>(p.z * 2.1f)) * 83492791u; }
float Hash3(int x, int y, int z, uint32_t s) { return Hash2(x + z * 5701, y - z * 3907, s + static_cast<uint32_t>(z) * 977u); }
/** Smooth value noise in space, 0..1. */
float Noise3(const Vec3& p, uint32_t s)
{
	const float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
	const int x = static_cast<int>(fx), y = static_cast<int>(fy), z = static_cast<int>(fz);
	const auto S = [](float t) { return t * t * (3.f - 2.f * t); };
	const float u = S(p.x - fx), v = S(p.y - fy), w = S(p.z - fz);
	const auto Row = [&](int j, int k) { return Lerp(Hash3(x, j, k, s), Hash3(x + 1, j, k, s), u); };
	return Lerp(Lerp(Row(y, z), Row(y + 1, z), v), Lerp(Row(y, z + 1), Row(y + 1, z + 1), v), w);
}
float Fbm3(Vec3 p, int oct, uint32_t s)
{
	float sum = 0.f, amp = 0.5f;
	for (int i = 0; i < oct; ++i) { sum += Noise3(p, s + static_cast<uint32_t>(i) * 131u) * amp; p = p * 2.03f + Vec3(3.1f, 7.7f, 1.9f); amp *= 0.5f; }
	return sum;
}
bool Wooden(Mat m) { return m == Mat::WoodDark || m == Mat::WoodRed; }
bool Rough(Mat m) { return m == Mat::Rock || m == Mat::StoneMoss || m == Mat::Snow || m == Mat::RedRock; }
float Weather(const Vec3& p, float size)
{
	const float big = Fbm3(p * (1.f / (size * 0.42f)), 3, 11u) - 0.44f;
	const float bed = p.z / 46.f + Fbm3(p * 0.004f, 2, 5u) * 3.f, step = bed - std::floor(bed);
	const float crack = std::fabs(Fbm3(p * 0.013f, 3, 23u) - 0.44f);
	return big * size * 0.30f + (Smooth(0.f, 0.2f, step) - step * 0.6f) * std::min(size * 0.022f, 13.f) - (1.f - Smooth(0.f, 0.035f, crack)) * std::min(size * 0.02f, 11.f) + (Fbm3(p * 0.05f, 3, 41u) - 0.44f) * std::min(size * 0.05f, 13.f);
}
} // namespace

float Weathering(const Vec3& p, float size) { return Weather(p, size); }

void Builder::Put(Mat m, const Vec3 (&p)[3], const Vec3 (&n)[3], const Vec2 (&t)[3])
{
	const Vec3 c = Cross(p[1] - p[0], p[2] - p[0]);
	if (Dot(c, c) < 1e-6f) { return; }
	MeshPart& part = Part(m);
	const uint32_t at = static_cast<uint32_t>(part.pos.size());
	for (int i = 0; i < 3; ++i) { part.pos.push_back(p[i]); part.nrm.push_back(n[i]); part.uv.push_back(t[i]); }
	if (Dot(c, n[0] + n[1] + n[2]) > 0.f) { part.idx.insert(part.idx.end(), {at, at + 2, at + 1}); }
	else { part.idx.insert(part.idx.end(), {at, at + 1, at + 2}); }
}

/** A smooth sheet from a grid of points. `both` adds a back, for cloth. */
void Builder::Sheet(Mat m, const std::vector<Vec3>& pos, const std::vector<Vec2>& uv, int cols, int rows, const Vec3& facing, bool both)
{
	const auto I = [cols](int c, int r) { return static_cast<size_t>(r * cols + c); };
	std::vector<Vec3> n(pos.size());
	for (int r = 0; r < rows; ++r)
	{
		for (int c = 0; c < cols; ++c)
		{
			const Vec3 dx = pos[I(std::min(c + 1, cols - 1), r)] - pos[I(std::max(c - 1, 0), r)], dy = pos[I(c, std::min(r + 1, rows - 1))] - pos[I(c, std::max(r - 1, 0))];
			Vec3 v = Norm(Cross(dx, dy), facing);
			if (Dot(v, facing) < 0.f) { v = -v; }
			n[I(c, r)] = v;
		}
	}
	for (int side = 0; side < (both ? 2 : 1); ++side)
	{
		MeshPart& p = Part(m);
		const uint32_t at = static_cast<uint32_t>(p.pos.size());
		const float s = side ? -1.f : 1.f;
		for (size_t i = 0; i < pos.size(); ++i) { p.pos.push_back(pos[i] + n[i] * (side ? -0.5f : 0.f)); p.nrm.push_back(n[i] * s); p.uv.push_back(uv[i]); }
		for (int r = 0; r + 1 < rows; ++r)
		{
			for (int c = 0; c + 1 < cols; ++c)
			{
				const uint32_t a = at + static_cast<uint32_t>(I(c, r)), w = static_cast<uint32_t>(cols);
				for (const auto& t : {std::array<uint32_t, 3>{a, a + 1, a + w}, std::array<uint32_t, 3>{a + 1, a + w + 1, a + w}})
				{
					const Vec3 cr = Cross(p.pos[t[1]] - p.pos[t[0]], p.pos[t[2]] - p.pos[t[0]]);
					if (Dot(cr, cr) < 1e-6f) { continue; }
					if (Dot(cr, p.nrm[t[0]] + p.nrm[t[1]] + p.nrm[t[2]]) > 0.f) { p.idx.insert(p.idx.end(), {t[0], t[2], t[1]}); }
					else { p.idx.insert(p.idx.end(), {t[0], t[1], t[2]}); }
				}
			}
		}
	}
}

/** A box with worn edges. The chamfers keep the face normals, so they shade round. Wood grain follows the long side. */
void Builder::Bevel(Mat m, const Vec3& centre, const Vec3& half, const Rot& r, float cut)
{
	const Mat3 q = Mat3::From(r);
	const float h[3] = {half.x, half.y, half.z};
	const float b = std::min(cut, std::min(h[0], std::min(h[1], h[2])) * 0.45f);
	const int along = h[0] >= h[1] && h[0] >= h[2] ? 0 : h[1] >= h[2] ? 1 : 2;
	const bool wood = Wooden(m);
	const float tile = GetMat(m).tile;
	Rng rng(Seed(centre) + 17u);
	const Vec2 slip = wood ? Vec2{rng.F(), rng.F()} : Vec2{};
	const auto Axis = [](int a, float v) { return Vec3(a == 0 ? v : 0.f, a == 1 ? v : 0.f, a == 2 ? v : 0.f); };
	const auto Get = [](const Vec3& v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; };
	/** The corner with signs s, pulled in along every axis but the face's own. */
	const auto Corner = [&](int face, const int (&s)[3])
	{
		Vec3 v;
		for (int a = 0; a < 3; ++a) { v += Axis(a, static_cast<float>(s[a]) * (h[a] - (a == face ? 0.f : b))); }
		return v;
	};
	const auto Uv = [&](const Vec3& v, int face) -> Vec2
	{
		if (wood)
		{
			const int l = along == face ? (face + 1) % 3 : along, o = 3 - face - l;
			return {Get(v, o) / tile + slip.x + 0.31f * static_cast<float>(face), Get(v, l) / tile + slip.y};
		}
		const Vec3 w = centre + v;
		return face == 2 ? Vec2{w.x / tile, w.y / tile} : face == 0 ? Vec2{w.y / tile, -w.z / tile} : Vec2{w.x / tile, -w.z / tile};
	};
	const auto Emit = [&](const Vec3 (&v)[3], const int (&f)[3], const int (&s)[3][3], int map)
	{
		Vec3 p[3], n[3];
		Vec2 t[3];
		for (int i = 0; i < 3; ++i) { p[i] = centre + q.Apply(v[i]); n[i] = q.Apply(Axis(f[i], static_cast<float>(s[i][f[i]]))); t[i] = Uv(v[i], map); }
		Put(m, p, n, t);
	};
	for (int f = 0; f < 3; ++f)
	{
		const int a = (f + 1) % 3, c = (f + 2) % 3;
		for (const int sf : {-1, 1})
		{
			int s[4][3];
			for (int k = 0; k < 4; ++k) { s[k][f] = sf; s[k][a] = k == 1 || k == 2 ? 1 : -1; s[k][c] = k >= 2 ? 1 : -1; }
			const Vec3 v[4] = {Corner(f, s[0]), Corner(f, s[1]), Corner(f, s[2]), Corner(f, s[3])};
			for (const auto& t : {std::array<int, 3>{0, 1, 2}, std::array<int, 3>{0, 2, 3}})
			{
				const Vec3 p[3] = {v[t[0]], v[t[1]], v[t[2]]};
				const int ff[3] = {f, f, f};
				int ss[3][3];
				for (int i = 0; i < 3; ++i) { for (int j = 0; j < 3; ++j) { ss[i][j] = s[t[static_cast<size_t>(i)]][j]; } }
				Emit(p, ff, ss, f);
			}
		}
		// The four edges that run along axis f, between the faces of the other two.
		for (const int sa : {-1, 1})
		{
			for (const int sc : {-1, 1})
			{
				int lo[3], hi[3];
				lo[a] = hi[a] = sa; lo[c] = hi[c] = sc; lo[f] = -1; hi[f] = 1;
				const Vec3 v[4] = {Corner(a, lo), Corner(a, hi), Corner(c, hi), Corner(c, lo)};
				const int face[4] = {a, a, c, c};
				for (const auto& t : {std::array<int, 3>{0, 1, 2}, std::array<int, 3>{0, 2, 3}})
				{
					Vec3 p[3];
					int ff[3], ss[3][3];
					for (int i = 0; i < 3; ++i)
					{
						const int k = t[static_cast<size_t>(i)];
						p[i] = v[k]; ff[i] = face[k];
						for (int j = 0; j < 3; ++j) { ss[i][j] = k == 1 || k == 2 ? hi[j] : lo[j]; }
					}
					Emit(p, ff, ss, a);
				}
			}
		}
	}
	for (int k = 0; k < 8; ++k)
	{
		const int s[3] = {k & 1 ? 1 : -1, k & 2 ? 1 : -1, k & 4 ? 1 : -1};
		const Vec3 v[3] = {Corner(0, s), Corner(1, s), Corner(2, s)};
		const int ff[3] = {0, 1, 2};
		int ss[3][3];
		for (auto& row : ss) { for (int j = 0; j < 3; ++j) { row[j] = s[j]; } }
		Emit(v, ff, ss, 0);
	}
}

/** A floor or a deck laid from boards of uneven width, length and height. */
void Builder::Boards(Mat m, const Vec3& centre, const Vec3& half, const Rot& r, float wide)
{
	const Mat3 q = Mat3::From(r);
	const float h[3] = {half.x, half.y, half.z};
	const int thin = h[0] <= h[1] && h[0] <= h[2] ? 0 : h[1] <= h[2] ? 1 : 2;
	int a = (thin + 1) % 3, c = (thin + 2) % 3;
	if (h[a] < h[c]) { std::swap(a, c); }
	const auto Axis = [](int k, float v) { return Vec3(k == 0 ? v : 0.f, k == 1 ? v : 0.f, k == 2 ? v : 0.f); };
	Rng rng(Seed(centre) + 5u);
	for (float y = -h[c]; y < h[c] - 1.f;)
	{
		float w = wide * rng.R(0.82f, 1.2f);
		if (y + w > h[c] - wide * 0.5f) { w = h[c] - y; }
		float x = -h[a];
		float len = rng.R(120.f, 420.f);
		while (x < h[a] - 1.f)
		{
			if (x + len > h[a] - 90.f) { len = h[a] - x; }
			const Vec3 mid = Axis(a, x + len * 0.5f) + Axis(c, y + w * 0.5f) - Axis(thin, rng.R(0.f, 1.f));
			const Vec3 size = Axis(a, len * 0.5f - 0.3f) + Axis(c, w * 0.5f - 0.45f) + Axis(thin, h[thin]);
			Bevel(m, centre + q.Apply(mid), size, {r.pitch, r.yaw, r.roll + rng.R(-0.25f, 0.25f)}, 0.9f);
			x += len;
			len = rng.R(260.f, 420.f);
		}
		y += w;
	}
}

/** A block of living rock: a box whose faces are cut fine and pushed about. */
void Builder::Craggy(Mat m, const Vec3& centre, const Vec3& half, const Rot& r, float rough)
{
	const Mat3 q = Mat3::From(r);
	const float h[3] = {half.x, half.y, half.z};
	const float size = std::min(h[0], std::min(h[1], h[2])), tile = GetMat(m).tile;
	const float cell = std::max(16.f, std::cbrt(h[0] * h[1] * h[2]) / 26.f);
	const auto Axis = [](int k, float v) { return Vec3(k == 0 ? v : 0.f, k == 1 ? v : 0.f, k == 2 ? v : 0.f); };
	std::map<std::tuple<int, int, int>, Vec3> weld;
	const auto Key = [](const Vec3& p) { return std::make_tuple(static_cast<int>(std::lround(p.x * 4.f)), static_cast<int>(std::lround(p.y * 4.f)), static_cast<int>(std::lround(p.z * 4.f))); };
	MeshPart& part = Part(m);
	const size_t first = part.pos.size();
	for (int f = 0; f < 3; ++f)
	{
		const int a = (f + 1) % 3, c = (f + 2) % 3;
		const int na = std::clamp(static_cast<int>(2.f * h[a] / cell), 3, 90), nc = std::clamp(static_cast<int>(2.f * h[c] / cell), 3, 90);
		for (const float s : {-1.f, 1.f})
		{
			const uint32_t at = static_cast<uint32_t>(part.pos.size());
			for (int j = 0; j <= nc; ++j)
			{
				for (int i = 0; i <= na; ++i)
				{
					const float u = -1.f + 2.f * static_cast<float>(i) / static_cast<float>(na), v = -1.f + 2.f * static_cast<float>(j) / static_cast<float>(nc);
					const Vec3 on = Axis(f, s * h[f]) + Axis(a, u * h[a]) + Axis(c, v * h[c]);
					// Rounding pulls corners in. The push direction depends only on the place, so faces meet without gaps.
					const auto E = [&](int k, float x) { return std::pow(std::fabs(x) / h[k], 6.f) * (x < 0.f ? -1.f : 1.f); };
					const Vec3 dir = Norm(Vec3(E(0, on.x), E(1, on.y), E(2, on.z)), {0.f, 0.f, 1.f});
					const float edge = std::fabs(dir.x) + std::fabs(dir.y) + std::fabs(dir.z) - 1.f;
					const Vec3 w = centre + q.Apply(on);
					const Vec3 p = centre + q.Apply(on + dir * (Weather(w, size) * rough - edge * size * 0.09f * rough));
					part.pos.push_back(p);
					part.nrm.push_back({});
					const Vec3 face = q.Apply(Axis(f, s));
					part.uv.push_back(std::fabs(face.z) > 0.7f ? Vec2{p.x / tile, p.y / tile} : std::fabs(face.x) > std::fabs(face.y) ? Vec2{p.y / tile, -p.z / tile} : Vec2{p.x / tile, -p.z / tile});
				}
			}
			for (int j = 0; j < nc; ++j)
			{
				for (int i = 0; i < na; ++i)
				{
					const uint32_t k = at + static_cast<uint32_t>(j * (na + 1) + i), w = static_cast<uint32_t>(na + 1);
					for (const auto& t : {std::array<uint32_t, 3>{k, k + 1, k + w}, std::array<uint32_t, 3>{k + 1, k + w + 1, k + w}})
					{
						Vec3 cr = Cross(part.pos[t[1]] - part.pos[t[0]], part.pos[t[2]] - part.pos[t[0]]);
						const bool flip = (a + 1) % 3 == c ? s < 0.f : s > 0.f;
						if (flip) { cr = -cr; }
						for (const uint32_t x : t) { weld[Key(part.pos[x])] += cr; }
						if (flip) { part.idx.insert(part.idx.end(), {t[0], t[1], t[2]}); }
						else { part.idx.insert(part.idx.end(), {t[0], t[2], t[1]}); }
					}
				}
			}
		}
	}
	for (size_t i = first; i < part.pos.size(); ++i) { part.nrm[i] = Norm(weld[Key(part.pos[i])], {0.f, 0.f, 1.f}); }
}

/** A loose stone: a ball cut by a few planes, then weathered. */
void Builder::Boulder(Mat m, const Vec3& at, const Vec3& r, uint32_t seed, int seg, int rings)
{
	Rng rng(seed * 7919u + 3u);
	std::vector<Plane> cuts;
	for (int i = 0; i < 11; ++i) { const float z = rng.R(-0.8f, 1.f), a = rng.R(0.f, 360.f); cuts.push_back({Norm(YawDir(a) * std::sqrt(std::max(0.05f, 1.f - z * z)) + Vec3(0.f, 0.f, z)), rng.R(0.60f, 0.86f)}); }
	const float size = std::min(r.x, std::min(r.y, r.z)), tile = GetMat(m).tile;
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	for (int j = 0; j <= rings; ++j)
	{
		const float ph = kPi * static_cast<float>(j) / static_cast<float>(rings);
		for (int i = 0; i <= seg; ++i)
		{
			const float th = 2.f * kPi * static_cast<float>(i % seg) / static_cast<float>(seg);
			const Vec3 d(std::sin(ph) * std::cos(th), std::sin(ph) * std::sin(th), std::cos(ph));
			float far = 0.94f;
			for (const Plane& c : cuts) { const float k = Dot(d, c.n); if (k > 0.05f) { far = std::min(far, c.d / k); } }
			const Vec3 p = at + Vec3(d.x * r.x, d.y * r.y, d.z * r.z) * far;
			const Vec3 q = p + d * (Weather(p + Vec3(static_cast<float>(seed % 97u) * 31.f, 0.f, 0.f), size) * 0.42f);
			pos.push_back(q);
			uv.push_back({static_cast<float>(i) / static_cast<float>(seg) * std::max(1.f, std::round(6.f * r.x / tile)), -q.z / tile});
		}
	}
	MeshPart& p = Part(m);
	const uint32_t base = static_cast<uint32_t>(p.pos.size());
	const auto G = [&](int c, int q) -> const Vec3& { return pos[static_cast<size_t>(std::clamp(q, 0, rings) * (seg + 1) + (c + seg) % seg)]; };
	for (int j = 0; j <= rings; ++j)
	{
		for (int i = 0; i <= seg; ++i)
		{
			Vec3 n = Norm(Cross(G(i + 1, j) - G(i - 1, j), G(i, j + 1) - G(i, j - 1)), j < rings / 2 ? Vec3(0.f, 0.f, 1.f) : Vec3(0.f, 0.f, -1.f));
			if (Dot(n, G(i, j) - at) < 0.f) { n = -n; }
			p.pos.push_back(G(i, j)); p.nrm.push_back(n); p.uv.push_back(uv[static_cast<size_t>(j * (seg + 1) + i)]);
		}
	}
	for (int j = 0; j < rings; ++j)
	{
		for (int i = 0; i < seg; ++i)
		{
			const uint32_t k = base + static_cast<uint32_t>(j * (seg + 1) + i), w = static_cast<uint32_t>(seg + 1);
			for (const auto& t : {std::array<uint32_t, 3>{k, k + 1, k + w}, std::array<uint32_t, 3>{k + 1, k + w + 1, k + w}})
			{
				const Vec3 cr = Cross(p.pos[t[1]] - p.pos[t[0]], p.pos[t[2]] - p.pos[t[0]]);
				if (Dot(cr, cr) < 1e-5f) { continue; }
				if (Dot(cr, p.nrm[t[0]] + p.nrm[t[1]] + p.nrm[t[2]]) > 0.f) { p.idx.insert(p.idx.end(), {t[0], t[2], t[1]}); }
				else { p.idx.insert(p.idx.end(), {t[0], t[1], t[2]}); }
			}
		}
	}
}

/** Runs a closed outline along a path. The outline is in (side, up), counted round the shape. */
void Builder::Sweep(Mat m, const std::vector<Knot>& path, const std::vector<Vec2>& shape, const Vec3& up)
{
	const size_t n = path.size(), k = shape.size();
	const float tile = GetMat(m).tile;
	const float slip = static_cast<float>(Seed(path[0].p) % 1000u) * 0.001f;
	std::vector<Vec3> ring;
	std::vector<float> run(n, 0.f);
	for (size_t i = 0; i < n; ++i)
	{
		const Vec3 t = Norm(path[std::min(i + 1, n - 1)].p - path[i ? i - 1 : 0].p);
		const Vec3 s = Norm(Cross(up, t), {0.f, 1.f, 0.f}), v = Cross(t, s);
		if (i) { run[i] = run[i - 1] + Dist(path[i].p, path[i - 1].p); }
		for (const Vec2& o : shape) { ring.push_back(path[i].p + (s * o.x + v * o.y) * path[i].w); }
	}
	float girth = 0.f;
	for (size_t j = 0; j < k; ++j)
	{
		const size_t q = (j + 1) % k;
		const float side = std::hypot(shape[q].x - shape[j].x, shape[q].y - shape[j].y);
		for (size_t i = 0; i + 1 < n; ++i)
		{
			const Vec3 a = ring[i * k + j], b = ring[i * k + q], c = ring[(i + 1) * k + q], d = ring[(i + 1) * k + j];
			const Vec3 mid = (path[i].p + path[i + 1].p) * 0.5f;
			Vec3 f = Norm(Cross(b - a, d - a));
			if (Dot(f, (a + c) * 0.5f - mid) < 0.f) { f = -f; }
			const Vec2 ta{girth / tile, run[i] / tile + slip}, tb{(girth + side) / tile, run[i] / tile + slip}, tc{(girth + side) / tile, run[i + 1] / tile + slip}, td{girth / tile, run[i + 1] / tile + slip};
			// Round outlines shade smooth: the normal leans to the corner it is on.
			const Vec3 run1 = Norm(d - a);
			const auto N = [&](const Vec3& p, size_t at) { const Vec3 o = p - path[at].p; return Norm(f + Norm(o - run1 * Dot(o, run1)) * 0.8f); };
			Put(m, {a, b, c}, {N(a, i), N(b, i), N(c, i + 1)}, {ta, tb, tc});
			Put(m, {a, c, d}, {N(a, i), N(c, i + 1), N(d, i + 1)}, {ta, tc, td});
		}
		girth += side;
	}
	for (const size_t e : {size_t{0}, n - 1})
	{
		const Vec3 o = e ? Norm(path[n - 1].p - path[n - 2].p) : Norm(path[0].p - path[1].p);
		Vec3 mid;
		for (size_t j = 0; j < k; ++j) { mid += ring[e * k + j] * (1.f / static_cast<float>(k)); }
		for (size_t j = 0; j < k; ++j) { const size_t q = (j + 1) % k; Put(m, {mid, ring[e * k + j], ring[e * k + q]}, {o, o, o}, {Vec2{0.5f, 0.5f}, Vec2{0.5f + shape[j].x / tile, 0.5f + shape[j].y / tile}, Vec2{0.5f + shape[q].x / tile, 0.5f + shape[q].y / tile}}); }
	}
}

Vec3 Builder::Slope::At(float u, float v) const
{
	const float a = std::fabs(u), low = 1.f - v, tip = std::pow(a, 7.f) * low * low * low;
	const float x = u * Lerp(half0, half1, v) + (u < 0.f ? -1.f : 1.f) * flare * tip, d = Lerp(dist0, dist1, v) + flare * tip;
	return eave + along * x + out * d + Vec3(0.f, 0.f, rise * std::pow(std::max(v, 0.f), bend) + lift * std::pow(a, 5.f) * low * low);
}

/** Clay tiles on one slope: half-round covers over shallow pans, stepped like scales, with round eave ends and drip tiles. */
void Builder::Tiles(const Slope& s)
{
	const Mat clay = Mat::RoofTile;
	const float tile = GetMat(clay).tile;
	const float length = Dist(s.At(0.f, 0.f), s.At(0.f, 0.5f)) + Dist(s.At(0.f, 0.5f), s.At(0.f, 1.f));
	const int columns = std::max(4, static_cast<int>(std::round(2.f * s.half0 / 25.f)));
	const int rows = std::max(2, static_cast<int>(std::round(length / 27.f)));
	const float pitch = 2.f * s.half0 / static_cast<float>(columns);
	Rng rng(Seed(s.eave + s.out * 100.f) + 29u);
	const auto Top = [&](float x) { return s.half0 - s.half1 < 1.f ? 1.f : Clamp01((s.half0 - std::fabs(x)) / (s.half0 - s.half1)); };
	const auto P = [&](float x, float v) { const float w = std::max(Lerp(s.half0, s.half1, v), 0.5f); return s.At(Clamp(x / w, -1.f, 1.f), v); };
	struct Frame { Vec3 p, t, n, b; };
	const auto At = [&](float x, float v)
	{
		Frame f;
		f.p = P(x, v);
		f.t = Norm(P(x, std::min(v + 0.02f, 1.f)) - P(x, std::max(v - 0.02f, 0.f)));       // up the slope
		const Vec3 side = Norm(P(x + 6.f, v) - P(x - 6.f, v), s.along);
		f.n = Norm(Cross(f.t, side));
		if (f.n.z < 0.f) { f.n = -f.n; }
		f.b = Norm(Cross(f.n, f.t));
		if (Dot(f.b, s.along) < 0.f) { f.b = -f.b; }
		return f;
	};
	constexpr int kArc = 6;
	for (int c = 0; c <= columns; ++c)
	{
		const float x = -s.half0 + pitch * static_cast<float>(c), end = Top(x);
		if (end * length < 14.f) { continue; }
		const int n = std::max(1, static_cast<int>(std::ceil(end * static_cast<float>(rows))));
		for (int k = 0; k < n; ++k)
		{
			const float v0 = static_cast<float>(k) / static_cast<float>(rows), v1 = std::min(end, static_cast<float>(k + 1) / static_cast<float>(rows) + 0.012f);
			const Frame a = At(x, v0), b = At(x, v1);
			const float slide = rng.R(-0.5f, 0.5f), lift = rng.R(0.f, 0.6f), turn = rng.R(-0.35f, 0.35f);
			const Vec2 uv{rng.F(), rng.F()};
			Vec3 lo[kArc + 1], hi[kArc + 1], nl[kArc + 1], nh[kArc + 1], in[kArc + 1];
			for (int i = 0; i <= kArc; ++i)
			{
				const float g = kPi * static_cast<float>(i) / static_cast<float>(kArc), cs = std::cos(g), sn = std::sin(g);
				lo[i] = a.p + a.b * (cs * 8.2f + slide) + a.n * (sn * 7.4f + 2.2f + lift); hi[i] = b.p + b.b * (cs * 6.9f + slide + turn) + b.n * (sn * 6.2f + 0.4f);
				in[i] = a.p + a.b * (cs * 6.4f + slide) + a.n * (sn * 5.7f + 2.2f + lift);
				nl[i] = a.b * cs + a.n * sn; nh[i] = b.b * cs + b.n * sn;
			}
			const float len = Dist(a.p, b.p) / tile, arc = 24.f / tile / static_cast<float>(kArc);
			for (int i = 0; i < kArc; ++i)
			{
				const Vec2 q[4] = {{uv.x + arc * static_cast<float>(i), uv.y}, {uv.x + arc * static_cast<float>(i + 1), uv.y}, {uv.x + arc * static_cast<float>(i + 1), uv.y - len}, {uv.x + arc * static_cast<float>(i), uv.y - len}};
				Put(clay, {lo[i], lo[i + 1], hi[i + 1]}, {nl[i], nl[i + 1], nh[i + 1]}, {q[0], q[1], q[2]});
				Put(clay, {lo[i], hi[i + 1], hi[i]}, {nl[i], nh[i + 1], nh[i]}, {q[0], q[2], q[3]});
				if (k > 0) { const Vec3 d = -a.t; Put(clay, {lo[i], lo[i + 1], in[i + 1]}, {d, d, d}, {q[0], q[1], q[1]}); Put(clay, {lo[i], in[i + 1], in[i]}, {d, d, d}, {q[0], q[1], q[0]}); }
			}
			if (k == 0)
			{
				// The round end: a raised rim and a boss.
				const Vec3 d = -a.t, o = a.p + a.n * (2.6f + lift) + a.b * slide + d * 0.8f;
				constexpr int kRim = 12;
				for (int i = 0; i < kRim; ++i)
				{
					const auto R = [&](int j, float r, float out) { const float g = 2.f * kPi * static_cast<float>(j) / static_cast<float>(kRim); return o + (a.b * std::cos(g) + a.n * std::sin(g)) * r + d * out; };
					const auto T = [&](int j, float r) { const float g = 2.f * kPi * static_cast<float>(j) / static_cast<float>(kRim); return Vec2{uv.x + std::cos(g) * r / tile, uv.y + std::sin(g) * r / tile}; };
					const float rr[5] = {8.8f, 8.6f, 7.0f, 6.6f, 2.6f}, dd[5] = {-3.f, 1.2f, 1.2f, 0.f, 0.f};
					for (int j = 0; j < 4; ++j)
					{
						const Vec3 e = Norm(Cross(R(i + 1, rr[j], dd[j]) - R(i, rr[j], dd[j]), R(i, rr[j + 1], dd[j + 1]) - R(i, rr[j], dd[j])), d);
						const Vec3 h = Dot(e, d) < -0.01f || (j == 0 && Dot(e, R(i, 1.f, 0.f) - o) < 0.f) ? -e : e;
						Put(clay, {R(i, rr[j], dd[j]), R(i + 1, rr[j], dd[j]), R(i + 1, rr[j + 1], dd[j + 1])}, {h, h, h}, {T(i, rr[j]), T(i + 1, rr[j]), T(i + 1, rr[j + 1])});
						Put(clay, {R(i, rr[j], dd[j]), R(i + 1, rr[j + 1], dd[j + 1]), R(i, rr[j + 1], dd[j + 1])}, {h, h, h}, {T(i, rr[j]), T(i + 1, rr[j + 1]), T(i, rr[j + 1])});
					}
					Put(clay, {o + d * 1.6f, R(i, 2.6f, 0.f), R(i + 1, 2.6f, 0.f)}, {d, d, d}, {T(0, 0.f), T(i, 2.6f), T(i + 1, 2.6f)});
				}
			}
		}
		if (c == columns) { break; }
		// Pans between this column and the next.
		const float x1 = x + pitch, stop = std::min(1.f, std::max(end, Top(x1)));
		const int m = static_cast<int>(std::ceil(stop * static_cast<float>(rows)));
		constexpr int kPan = 4;
		for (int k = 0; k < m; ++k)
		{
			const float v0 = static_cast<float>(k) / static_cast<float>(rows), v1 = std::min(stop, static_cast<float>(k + 1) / static_cast<float>(rows));
			const Vec2 uv{rng.F(), rng.F()};
			const float len = Dist(P(x, v0), P(x, v1)) / tile;
			Vec3 lo[kPan + 1], hi[kPan + 1], nl[kPan + 1];
			for (int i = 0; i <= kPan; ++i)
			{
				const float w = static_cast<float>(i) / static_cast<float>(kPan), dip = -4.2f * std::sin(kPi * w), xx = x + pitch * w;
				const Frame a = At(xx, v0), b = At(xx, v1);
				lo[i] = a.p + a.n * (dip + 1.7f); hi[i] = b.p + b.n * (dip - 0.2f);
				nl[i] = Norm(a.n + a.b * (std::cos(kPi * w) * 0.55f));
			}
			for (int i = 0; i < kPan; ++i)
			{
				const float g = pitch / tile / static_cast<float>(kPan);
				const Vec2 q[4] = {{uv.x + g * static_cast<float>(i), uv.y}, {uv.x + g * static_cast<float>(i + 1), uv.y}, {uv.x + g * static_cast<float>(i + 1), uv.y - len}, {uv.x + g * static_cast<float>(i), uv.y - len}};
				Put(clay, {lo[i], lo[i + 1], hi[i + 1]}, {nl[i], nl[i + 1], nl[i + 1]}, {q[0], q[1], q[2]});
				Put(clay, {lo[i], hi[i + 1], hi[i]}, {nl[i], nl[i + 1], nl[i]}, {q[0], q[2], q[3]});
				const Vec3 d = Norm(P(x, 0.f) - P(x, 0.05f), s.out), down = Norm(lo[i] - hi[i]);
				if (k > 0) { const Vec3 z = lo[i] - nl[i] * 1.9f, z1 = lo[i + 1] - nl[i + 1] * 1.9f; Put(clay, {lo[i], lo[i + 1], z1}, {down, down, down}, {q[0], q[1], q[1]}); Put(clay, {lo[i], z1, z}, {down, down, down}, {q[0], q[1], q[0]}); }
				else
				{
					// Drip tile: a pointed tongue below the eave.
					const auto Tongue = [&](int j) { const float w = static_cast<float>(j) / static_cast<float>(kPan); return lo[j] + d * 0.6f - Vec3(0.f, 0.f, 2.f + 9.f * std::pow(std::max(std::sin(kPi * w), 0.f), 0.8f)); };
					const Vec3 e = Norm(Flat(d));
					Put(clay, {lo[i], lo[i + 1], Tongue(i + 1)}, {e, e, e}, {q[0], q[1], Vec2{q[1].x, q[1].y + 0.05f}});
					Put(clay, {lo[i], Tongue(i + 1), Tongue(i)}, {e, e, e}, {q[0], Vec2{q[1].x, q[1].y + 0.05f}, Vec2{q[0].x, q[0].y + 0.05f}});
				}
			}
		}
	}
	// A dark bed under the tiles closes the cut ends along the hips. Boards and rafters show from below.
	const int cols = 17, layers = 9;
	std::vector<Vec3> bed, under;
	std::vector<Vec2> uv;
	for (int r = 0; r < layers; ++r)
	{
		for (int c = 0; c < cols; ++c)
		{
			const float u = -1.f + 2.f * static_cast<float>(c) / static_cast<float>(cols - 1), v = static_cast<float>(r) / static_cast<float>(layers - 1);
			const Vec3 p = s.At(u, v);
			bed.push_back(p - Vec3(0.f, 0.f, 3.6f)); under.push_back(p - Vec3(0.f, 0.f, 8.f)); uv.push_back({u * s.half0 / 200.f, v * length / 200.f});
		}
	}
	Sheet(Mat::RoofRidge, bed, uv, cols, layers, {0.f, 0.f, 1.f});
	Sheet(Mat::WoodDark, under, uv, cols, layers, {0.f, 0.f, -1.f});
	const float reach = s.dist0 - s.dist1 > 1.f ? Clamp01((s.dist0 - s.wall + 12.f) / (s.dist0 - s.dist1)) : 1.f;
	const int rafters = std::max(3, static_cast<int>(2.f * s.half0 / 38.f));
	for (int i = 0; i <= rafters; ++i)
	{
		const float x = Lerp(-s.half0 + 8.f, s.half0 - 8.f, static_cast<float>(i) / static_cast<float>(rafters)), top = std::min(reach, Top(x));
		if (top < 0.08f) { continue; }
		std::vector<Knot> path;
		for (int k = 0; k <= 3; ++k) { path.push_back({P(x, Lerp(0.03f, top, static_cast<float>(k) / 3.f)) - Vec3(0.f, 0.f, 12.5f)}); }
		Sweep(Mat::WoodDark, path, {{-4.f, -4.5f}, {4.f, -4.5f}, {4.f, 4.5f}, {-4.f, 4.5f}}, {0.f, 0.f, 1.f});
	}
	std::vector<Knot> lip;
	for (int i = 0; i <= 24; ++i) { lip.push_back({s.At(-1.f + 2.f * static_cast<float>(i) / 24.f, 0.015f) - Vec3(0.f, 0.f, 8.f)}); }
	Sweep(Mat::WoodDark, lip, {{-2.f, -6.5f}, {2.f, -6.5f}, {2.f, 4.f}, {-2.f, 4.f}}, {0.f, 0.f, 1.f});
}

/** The ridge that covers one hip and flies up past the corner. */
void Builder::Hip(const Slope& s, float side)
{
	std::vector<Knot> path;
	for (int k = 0; k <= 12; ++k) { const float v = 1.f - static_cast<float>(k) / 12.f; path.push_back({s.At(side, v) + Vec3(0.f, 0.f, 5.f), 1.f}); }
	const Vec3 tip = path.back().p, dir = Norm(Flat(tip - path[path.size() - 3].p));
	const float slope = (tip.z - path[path.size() - 3].p.z) / std::max(1.f, Dist2D(tip, path[path.size() - 3].p));
	const float horn = Clamp(s.half0 * 0.11f, 16.f, 95.f);
	const auto Curl = [&](float t) { return tip + dir * (horn * t) + Vec3(0.f, 0.f, horn * (slope * t + 0.85f * t * t)); };
	for (int k = 1; k <= 6; ++k) { const float t = static_cast<float>(k) / 6.f; path.push_back({Curl(t), 1.f - 0.72f * t}); }
	const float g = Clamp(s.half0 / 430.f, 0.75f, 1.8f);
	for (Knot& k : path) { k.w *= g; }
	Sweep(Mat::RoofRidge, path, {{-8.5f, -9.f}, {8.5f, -9.f}, {8.5f, 1.f}, {6.5f, 2.5f}, {7.f, 5.f}, {4.6f, 9.6f}, {0.f, 11.4f}, {-4.6f, 9.6f}, {-7.f, 5.f}, {-6.5f, 2.5f}, {-8.5f, 1.f}}, {0.f, 0.f, 1.f});
	// A line of small guardian figures near the corner.
	for (int i = 0; i < 3; ++i)
	{
		const Vec3 p = s.At(side, 0.10f + 0.075f * static_cast<float>(i)) + Vec3(0.f, 0.f, 5.f + 11.f * g);
		Ball(Mat::RoofRidge, p + Vec3(0.f, 0.f, 5.f * g), Vec3(4.2f, 4.2f, 7.f) * g, 10, 7);
		Ball(Mat::RoofRidge, p + dir * (2.4f * g) + Vec3(0.f, 0.f, 12.6f * g), Vec3(3.1f, 3.1f, 3.4f) * g, 8, 6);
		Tube(Mat::RoofRidge, p + dir * (3.f * g) + Vec3(0.f, 0.f, 14.f * g), p + dir * (1.f * g) + Vec3(0.f, 0.f, 20.f * g), 1.1f * g, 0.4f * g, 5, false, false);
	}
}

void Builder::FineRoof(const Vec3& eave, float hx, float hy, float rise, float ridge, float lift)
{
	Slope s;
	s.eave = eave; s.rise = rise; s.bend = 1.45f; s.lift = lift * 1.35f; s.flare = Clamp(hx * 0.045f, 10.f, 60.f);
	for (int side = 0; side < 4; ++side)
	{
		const float sign = side % 2 ? -1.f : 1.f;
		if (side < 2) { s.along = {1.f, 0.f, 0.f}; s.out = {0.f, sign, 0.f}; s.half0 = hx; s.half1 = ridge; s.dist0 = hy; s.dist1 = 0.f; s.wall = hy - 110.f; }
		else { s.along = {0.f, 1.f, 0.f}; s.out = {sign, 0.f, 0.f}; s.half0 = hy; s.half1 = 0.f; s.dist0 = hx; s.dist1 = ridge; s.wall = hx - 110.f; }
		Tiles(s);
		if (side < 2) { Hip(s, -1.f); Hip(s, 1.f); }
	}
	// The main ridge: stacked courses that sag to the middle, ending in curled fins.
	const float g = Clamp(hx / 520.f, 0.8f, 2.2f);
	std::vector<Knot> path;
	const float over = ridge + 14.f * g;
	for (int i = 0; i <= 14; ++i) { const float u = -1.f + 2.f * static_cast<float>(i) / 14.f; path.push_back({eave + Vec3(u * over, 0.f, rise + 4.f + 13.f * g * u * u), g}); }
	Sweep(Mat::RoofRidge, path, {{-11.f, -14.f}, {11.f, -14.f}, {11.f, -3.f}, {8.f, -2.f}, {8.f, 11.f}, {10.5f, 12.5f}, {10.5f, 16.f}, {7.f, 21.f}, {0.f, 23.5f}, {-7.f, 21.f}, {-10.5f, 16.f}, {-10.5f, 12.5f}, {-8.f, 11.f}, {-8.f, -2.f}, {-11.f, -3.f}}, {0.f, 0.f, 1.f});
	for (const float e : {-1.f, 1.f})
	{
		std::vector<Knot> fin;
		const Vec3 root = eave + Vec3(e * (over - 8.f * g), 0.f, rise + 20.f * g);
		for (int k = 0; k <= 9; ++k)
		{
			const float t = static_cast<float>(k) / 9.f, a = t * 200.f * kDeg;
			fin.push_back({root + Vec3(e * (std::sin(a) * 20.f - t * 5.f), 0.f, 50.f * t + 6.f * std::sin(a)) * g, g * (1.15f - 0.95f * t)});
		}
		Sweep(Mat::RoofRidge, fin, {{-6.f, -12.f}, {6.f, -12.f}, {6.f, 9.f}, {0.f, 13.f}, {-6.f, 9.f}}, {-e, 0.f, 0.3f});
	}
}

/** A round paper lantern on bamboo ribs, with caps and a tassel. */
void Builder::FineLantern(const Vec3& top, float s, bool red)
{
	const Vec3 c = top - Vec3(0.f, 0.f, 36.f * s);
	const Mat paper = red ? Mat::LanternRed : Mat::LanternGlow;
	Tube(Mat::Rope, top + Vec3(0.f, 0.f, 6.f * s), c + Vec3(0.f, 0.f, 20.f * s), 0.7f * s, 0.7f * s, 5, false, false);
	constexpr int kRibs = 16, kSeg = kRibs * 4, kRings = 14;
	MeshPart& p = Part(paper);
	const uint32_t at = static_cast<uint32_t>(p.pos.size());
	for (int j = 0; j <= kRings; ++j)
	{
		const float ph = Lerp(0.30f, kPi - 0.30f, static_cast<float>(j) / static_cast<float>(kRings));
		for (int i = 0; i <= kSeg; ++i)
		{
			const float th = 2.f * kPi * static_cast<float>(i) / static_cast<float>(kSeg), rib = std::fabs(std::sin(th * static_cast<float>(kRibs) * 0.5f));
			const float r = (21.f + 1.3f * rib) * s;
			const Vec3 n = Norm(Vec3(std::cos(th) * std::sin(ph), std::sin(th) * std::sin(ph), std::cos(ph) * 1.2f));
			p.pos.push_back(c + Vec3(std::cos(th) * std::sin(ph) * r, std::sin(th) * std::sin(ph) * r, std::cos(ph) * 17.f * s));
			p.nrm.push_back(n);
			// Ribs in the paper texture run across, so turn it upright.
			p.uv.push_back({static_cast<float>(j) / static_cast<float>(kRings) * 0.7f, static_cast<float>(i) / static_cast<float>(kSeg) * static_cast<float>(kRibs) / 9.f + 0.055f});
		}
	}
	for (int j = 0; j < kRings; ++j)
	{
		for (int i = 0; i < kSeg; ++i)
		{
			const uint32_t k = at + static_cast<uint32_t>(j * (kSeg + 1) + i), w = static_cast<uint32_t>(kSeg + 1);
			for (const auto& t : {std::array<uint32_t, 3>{k, k + 1, k + w}, std::array<uint32_t, 3>{k + 1, k + w + 1, k + w}})
			{
				const Vec3 cr = Cross(p.pos[t[1]] - p.pos[t[0]], p.pos[t[2]] - p.pos[t[0]]);
				if (Dot(cr, p.nrm[t[0]]) > 0.f) { p.idx.insert(p.idx.end(), {t[0], t[2], t[1]}); }
				else { p.idx.insert(p.idx.end(), {t[0], t[1], t[2]}); }
			}
		}
	}
	for (const float e : {-1.f, 1.f})
	{
		Tube(Mat::WoodDark, c + Vec3(0.f, 0.f, e * 15.6f * s), c + Vec3(0.f, 0.f, e * 19.6f * s), 8.2f * s, 7.4f * s, 16);
		Tube(Mat::Gold, c + Vec3(0.f, 0.f, e * 16.8f * s), c + Vec3(0.f, 0.f, e * 17.8f * s), 8.4f * s, 8.3f * s, 16, false, false);
	}
	Tube(Mat::Rope, c - Vec3(0.f, 0.f, 19.f * s), c - Vec3(0.f, 0.f, 25.f * s), 0.6f * s, 0.6f * s, 5, false, false);
	Ball(Mat::Gold, c - Vec3(0.f, 0.f, 26.f * s), Vec3(2.f, 2.f, 2.f) * s, 8, 6);
	for (int i = 0; i < 9; ++i)
	{
		const Vec3 o = YawDir(40.f * static_cast<float>(i));
		Tube(Mat::ClothRed, c + o * (0.9f * s) - Vec3(0.f, 0.f, 27.f * s), c + o * (2.1f * s) - Vec3(0.f, 0.f, 46.f * s), 0.75f * s, 0.55f * s, 4, false, false);
	}
}

/** Hanging cloth with folds that open towards a torn end. */
void Builder::FineCloth(Mat m, const std::vector<Vec3>& line, const Vec3& across, float width)
{
	const float tile = GetMat(m).tile;
	float total = 0.f;
	std::vector<float> run(line.size(), 0.f);
	for (size_t i = 1; i < line.size(); ++i) { total += Dist(line[i], line[i - 1]); run[i] = total; }
	const int rows = std::clamp(static_cast<int>(total / 9.f), 6, 90) + 1, cols = std::clamp(static_cast<int>(width / 5.f), 8, 96) + 1;
	const uint32_t seed = Seed(line[0]) + 3u;
	const Vec3 down = Norm(line.back() - line.front()), face = Norm(Cross(across, down), {1.f, 0.f, 0.f});
	const bool hangs = std::fabs(down.z) > 0.6f;
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	for (int r = 0; r < rows; ++r)
	{
		for (int c = 0; c < cols; ++c)
		{
			const float u = static_cast<float>(c) / static_cast<float>(cols - 1) - 0.5f;
			const float tear = hangs ? 1.f - 0.13f * Fbm(u * 9.f + 40.f, 3.f, 3, seed) - 0.10f * std::pow(Noise2(u * 26.f + 9.f, 7.f, seed), 4.f) : 1.f;
			const float t = static_cast<float>(r) / static_cast<float>(rows - 1) * tear, d = t * total;
			size_t k = 1;
			while (k + 1 < line.size() && run[k] < d) { ++k; }
			const Vec3 on = Mix(line[k - 1], line[k], Clamp01((d - run[k - 1]) / std::max(run[k] - run[k - 1], 0.01f)));
			const float wave = std::sin(u * width * 0.145f + 1.9f * Noise2(u * 5.f, t * 3.f, seed) * 3.f) * (0.35f + 0.9f * t) + (Fbm(u * 6.f + 9.f, t * 6.f, 3, seed + 7u) - 0.45f) * 2.2f;
			const float size = hangs ? std::min(width * 0.032f, 5.5f) : 1.4f;
			pos.push_back(on + across * (u * width * (1.f - (hangs ? 0.05f * t : 0.f))) + face * (wave * size));
			uv.push_back({u * width / tile, d / tile});
		}
	}
	Sheet(m, pos, uv, cols, rows, face, true);
	if (emblem == Sign::None) { return; }
	// The sign lies on the cloth and follows its folds. Strokes are given in banner widths from the middle of the cloth, y down.
	const float shape = total / width;
	const auto On = [&](const Vec2& q)
	{
		const float c = Clamp((q.x + 0.5f) * static_cast<float>(cols - 1), 0.f, static_cast<float>(cols) - 1.001f), r = Clamp((q.y / shape + 0.44f) * static_cast<float>(rows - 1), 0.f, static_cast<float>(rows) - 1.001f);
		const int ci = static_cast<int>(c), ri = static_cast<int>(r);
		const auto G = [&](int x, int y) { return pos[static_cast<size_t>(y * cols + x)]; };
		return Mix(Mix(G(ci, ri), G(ci + 1, ri), c - static_cast<float>(ci)), Mix(G(ci, ri + 1), G(ci + 1, ri + 1), c - static_cast<float>(ci)), r - static_cast<float>(ri));
	};
	// Fills most of the banner, as a clan sign does.
	const float grow = emblem == Sign::Serpent ? 1.42f : 1.12f, tall = emblem == Sign::Serpent ? Clamp(shape * 0.72f, 1.f, 1.9f) : 1.12f;
	const auto Stroke = [&](std::vector<Vec3> path) // x, y, half width
	{
		for (Vec3& q : path) { q.x *= grow; q.y *= tall; q.z *= grow; }
		for (const float side : {-1.f, 1.f})
		{
			const Vec3 off = face * (side * 2.1f), n = face * side;
			for (size_t i = 0; i + 1 < path.size(); ++i)
			{
				const auto Edge = [&](size_t k, float s)
				{
					const Vec3 a = path[k > 0 ? k - 1 : k], z = path[std::min(k + 1, path.size() - 1)];
					const Vec3 along = Norm(Vec3(z.x - a.x, z.y - a.y, 0.f), {1.f, 0.f, 0.f});
					return On({path[k].x - along.y * path[k].z * s, path[k].y + along.x * path[k].z * s}) + off;
				};
				const Vec3 a = Edge(i, -1.f), b = Edge(i, 1.f), c = Edge(i + 1, 1.f), d = Edge(i + 1, -1.f);
				Put(emblemInk, {a, b, c}, {n, n, n}, {{0.f, 0.f}, {0.1f, 0.f}, {0.1f, 0.1f}});
				Put(emblemInk, {a, c, d}, {n, n, n}, {{0.f, 0.f}, {0.1f, 0.1f}, {0.f, 0.1f}});
			}
		}
	};
	std::vector<Vec3> path;
	if (emblem == Sign::Ring)
	{
		// One turn of a loaded brush: thick where it lands, dry where it leaves.
		for (int i = 0; i <= 56; ++i) { const float t = static_cast<float>(i) / 56.f, a = (-60.f + 338.f * t) * kDeg; path.push_back({std::cos(a) * 0.27f, std::sin(a) * 0.27f, 0.048f * (1.f - 0.62f * t) * (0.85f + 0.3f * Noise2(t * 14.f, 2.f, seed))}); }
		Stroke(path);
		return;
	}
	// The serpent: two and a half bends that open downwards, a crest along the back, whiskers and a forked tail.
	const auto Spine = [](float t) { return Vec2{0.235f * std::sin(t * kPi * 2.55f + 0.35f) * (1.f - 0.30f * t), -0.40f + 0.86f * t + 0.035f * std::sin(t * kPi * 5.1f)}; };
	for (int i = 0; i <= 70; ++i) { const float t = static_cast<float>(i) / 70.f; const Vec2 q = Spine(t); path.push_back({q.x, q.y, 0.058f * std::pow(1.f - t, 0.55f) * Smooth(0.f, 0.05f, t) + 0.004f}); }
	Stroke(path);
	for (int i = 3; i < 60; i += 3)
	{
		const float t = static_cast<float>(i) / 70.f;
		const Vec2 a = Spine(t), z = Spine(t + 0.02f);
		const Vec3 along = Norm(Vec3(z.x - a.x, z.y - a.y, 0.f), {0.f, 1.f, 0.f});
		const float w = 0.058f * std::pow(1.f - t, 0.55f);
		const Vec3 from(a.x + along.y * w * 0.8f, a.y - along.x * w * 0.8f, 0.f), tip = from + Vec3(along.y, -along.x, 0.f) * (w * 0.95f) + along * 0.035f;
		Stroke({{from.x, from.y, 0.013f}, {tip.x, tip.y, 0.002f}});
	}
	const Vec2 h = Spine(0.02f);
	Stroke({{h.x + 0.02f, h.y - 0.075f, 0.030f}, {h.x, h.y, 0.075f}, {h.x - 0.075f, h.y + 0.035f, 0.050f}, {h.x - 0.15f, h.y + 0.045f, 0.020f}});
	Stroke({{h.x - 0.10f, h.y + 0.05f, 0.006f}, {h.x - 0.17f, h.y + 0.12f, 0.006f}, {h.x - 0.13f, h.y + 0.19f, 0.003f}});
	Stroke({{h.x + 0.03f, h.y - 0.06f, 0.012f}, {h.x + 0.10f, h.y - 0.13f, 0.010f}, {h.x + 0.17f, h.y - 0.12f, 0.003f}});
	const Vec2 e = Spine(1.f);
	Stroke({{e.x, e.y, 0.010f}, {e.x + 0.06f, e.y + 0.05f, 0.012f}, {e.x + 0.12f, e.y + 0.03f, 0.002f}});
	Stroke({{e.x, e.y, 0.010f}, {e.x - 0.03f, e.y + 0.07f, 0.010f}, {e.x + 0.02f, e.y + 0.12f, 0.002f}});
}

/** A branch or trunk along a path. Bark flows with it. */
void Builder::Limb(Mat m, const std::vector<Knot>& path, int sides)
{
	const float tile = GetMat(m).tile;
	MeshPart& p = Part(m);
	const uint32_t at = static_cast<uint32_t>(p.pos.size());
	Vec3 side(1.f, 0.f, 0.f);
	float run = 0.f;
	for (size_t i = 0; i < path.size(); ++i)
	{
		const Vec3 t = Norm(path[std::min(i + 1, path.size() - 1)].p - path[i ? i - 1 : 0].p, {0.f, 0.f, 1.f});
		side = Norm(side - t * Dot(side, t), Norm(Cross(t, Vec3(0.3f, 0.8f, 0.2f))));
		const Vec3 b = Cross(t, side);
		if (i) { run += Dist(path[i].p, path[i - 1].p); }
		const float turns = std::max(1.f, std::round(2.f * kPi * path[0].w / tile));
		for (int j = 0; j <= sides; ++j)
		{
			const float a = 2.f * kPi * static_cast<float>(j) / static_cast<float>(sides);
			const Vec3 n = side * std::cos(a) + b * std::sin(a);
			const float bump = path[0].w > 8.f ? 1.f + 0.20f * (Noise3((path[i].p + n * path[i].w) * 0.045f, 77u) - 0.5f) + 0.10f * std::sin(a * 3.f + run * 0.012f) : 1.f;
			p.pos.push_back(path[i].p + n * (path[i].w * bump)); p.nrm.push_back(n); p.uv.push_back({turns * static_cast<float>(j) / static_cast<float>(sides), run / tile});
		}
	}
	for (size_t i = 0; i + 1 < path.size(); ++i)
	{
		for (int j = 0; j < sides; ++j)
		{
			const uint32_t k = at + static_cast<uint32_t>(i) * static_cast<uint32_t>(sides + 1) + static_cast<uint32_t>(j), w = static_cast<uint32_t>(sides + 1);
			for (const auto& t : {std::array<uint32_t, 3>{k, k + 1, k + w}, std::array<uint32_t, 3>{k + 1, k + w + 1, k + w}})
			{
				const Vec3 cr = Cross(p.pos[t[1]] - p.pos[t[0]], p.pos[t[2]] - p.pos[t[0]]);
				if (Dot(cr, cr) < 1e-7f) { continue; }
				if (Dot(cr, p.nrm[t[0]] + p.nrm[t[1]] + p.nrm[t[2]]) > 0.f) { p.idx.insert(p.idx.end(), {t[0], t[2], t[1]}); }
				else { p.idx.insert(p.idx.end(), {t[0], t[1], t[2]}); }
			}
		}
	}
}

/** Chooses how a plain box from the kit is really made. */
void Builder::FineBox(Mat m, const Vec3& centre, const Vec3& half, const Rot& r)
{
	const float lo = std::min(half.x, std::min(half.y, half.z)), hi = std::max(half.x, std::max(half.y, half.z)), mid = half.x + half.y + half.z - lo - hi;
	if (Wooden(m) && mid > 55.f && lo < 60.f) { Boards(m, centre, half, r); return; }
	if (m == Mat::RoofTile && half.z < 16.f && mid > 28.f && std::fabs(r.pitch) < 1.f)
	{
		// A little gabled cap: two slopes and a ridge along the long side.
		const Mat3 q = Mat3::From(r);
		const bool alongX = half.x > half.y;
		Slope s;
		s.eave = centre - Vec3(0.f, 0.f, half.z); s.along = q.Apply(alongX ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f));
		s.half0 = s.half1 = std::max(half.x, half.y); s.dist0 = std::min(half.x, half.y) + 6.f; s.rise = s.dist0 * 0.5f; s.bend = 1.2f; s.lift = 5.f; s.wall = s.dist0 - 8.f;
		for (const float e : {-1.f, 1.f}) { s.out = q.Apply(alongX ? Vec3(0.f, e, 0.f) : Vec3(e, 0.f, 0.f)); Tiles(s); }
		const Vec3 top = s.eave + Vec3(0.f, 0.f, s.rise + 4.f);
		Sweep(Mat::RoofRidge, {{top - s.along * (s.half0 + 5.f) + Vec3(0.f, 0.f, 5.f), 0.6f}, {top - s.along * (s.half0 * 0.6f), 0.6f}, {top + s.along * (s.half0 * 0.6f), 0.6f}, {top + s.along * (s.half0 + 5.f) + Vec3(0.f, 0.f, 5.f), 0.6f}},
			{{-8.f, -9.f}, {8.f, -9.f}, {8.f, 2.f}, {5.f, 8.f}, {0.f, 10.f}, {-5.f, 8.f}, {-8.f, 2.f}}, {0.f, 0.f, 1.f});
		return;
	}
	if (m == Mat::Rock && lo > 25.f) { Craggy(m, centre, half, r, 1.f); return; }
	if (m == Mat::StoneMoss && lo > 60.f && hi < 1300.f) { Craggy(m, centre, half, r, 0.16f); return; }
	if (m == Mat::Snow && lo > 5.f) { Craggy(m, centre, half, r, 0.6f); return; }
	const bool stone = Rough(m) || m == Mat::Stone || m == Mat::StoneDark || m == Mat::Basalt || m == Mat::Cobble;
	Bevel(m, centre, half, r, stone ? Clamp(lo * 0.10f, 0.6f, 4.f) : Clamp(lo * 0.16f, 0.2f, 1.3f));
}
} // namespace ab
