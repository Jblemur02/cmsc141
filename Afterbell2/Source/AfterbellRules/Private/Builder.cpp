#include "ab/Kit.h"
#include <array>

namespace ab
{
void Hull::Bound()
{
	lo = {1e9f, 1e9f, 1e9f};
	hi = {-1e9f, -1e9f, -1e9f};
	for (const Vec3& p : pts)
	{
		lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
		hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
	}
}

/** Planes from every triple of points that has the rest on one side. Hulls here have at most a dozen corners. */
static void MakePlanes(Hull& h)
{
	h.planes.clear();
	Vec3 c;
	for (const Vec3& p : h.pts) { c += p * (1.f / static_cast<float>(h.pts.size())); }
	const size_t n = h.pts.size();
	for (size_t i = 0; i < n; ++i)
	{
		for (size_t j = i + 1; j < n; ++j)
		{
			for (size_t k = j + 1; k < n; ++k)
			{
				Vec3 nrm = Cross(h.pts[j] - h.pts[i], h.pts[k] - h.pts[i]);
				const float l = Len(nrm);
				if (l < 1.f) { continue; }
				nrm *= 1.f / l;
				float d = Dot(nrm, h.pts[i]);
				if (Dot(nrm, c) > d) { nrm = -nrm; d = -d; }
				bool face = true;
				for (const Vec3& p : h.pts) { if (Dot(nrm, p) > d + 0.6f) { face = false; break; } }
				if (!face) { continue; }
				bool known = false;
				for (const Plane& q : h.planes) { if (Dot(q.n, nrm) > 0.9995f && std::fabs(q.d - d) < 1.5f) { known = true; break; } }
				if (!known) { h.planes.push_back({nrm, d}); }
			}
		}
	}
}

Hull Hull::Moved(const Vec3& at, float yaw, const Vec3& scale) const
{
	Hull h;
	h.tags = tags;
	const float c = std::cos(yaw * kDeg), s = std::sin(yaw * kDeg);
	const auto turn = [c, s](const Vec3& v) { return Vec3(v.x * c - v.y * s, v.x * s + v.y * c, v.z); };
	h.pts.reserve(pts.size());
	for (const Vec3& p : pts) { h.pts.push_back(turn({p.x * scale.x, p.y * scale.y, p.z * scale.z}) + at); }
	h.planes.reserve(planes.size());
	for (const Plane& p : planes)
	{
		// Normals scale by the inverse, then the offset is read from the moved plane point.
		const Vec3 n0(p.n.x / scale.x, p.n.y / scale.y, p.n.z / scale.z);
		const Vec3 on(p.n.x * p.d * scale.x, p.n.y * p.d * scale.y, p.n.z * p.d * scale.z);
		const Vec3 n = turn(Norm(n0));
		h.planes.push_back({n, Dot(n, turn(on) + at)});
	}
	h.Bound();
	return h;
}

bool Hull::Contains(const Vec3& p, float grow) const
{
	for (const Plane& q : planes) { if (Dot(q.n, p) > q.d + grow) { return false; } }
	return true;
}

float Hull::Sweep(const Vec3& a, const Vec3& b, float grow, float tall, Vec3& normal) const
{
	float in = -1.f, out = 1.f;
	const Vec3 dir = b - a;
	for (const Plane& q : planes)
	{
		const float da = Dot(q.n, a) - q.d - grow - std::max(0.f, -q.n.z * tall), dd = Dot(q.n, dir);
		if (std::fabs(dd) < 1e-6f) { if (da > 0.f) { return -1.f; } continue; }
		const float t = -da / dd;
		if (dd < 0.f) { if (t > in) { in = t; normal = q.n; } }
		else { out = std::min(out, t); }
		if (in > out) { return -1.f; }
	}
	return in >= 0.f && in <= 1.f ? in : -1.f; // starting inside is not a hit
}

float Hull::Depth(const Vec3& p, float grow, float tall, Vec3& normal) const
{
	float best = 1e9f;
	for (const Plane& q : planes)
	{
		const float d = q.d + grow + std::max(0.f, -q.n.z * tall) - Dot(q.n, p);
		if (d < best) { best = d; normal = q.n; if (d < 0.f) { return d; } }
	}
	return best;
}

MeshPart& Builder::Part(Mat m)
{
	for (MeshPart& p : parts) { if (p.mat == m) { return p; } }
	parts.emplace_back();
	parts.back().mat = m;
	return parts.back();
}

namespace
{
/** Box-projected texture coordinates, so scaled and joined parts keep one texel size. */
Vec2 Project(const Vec3& p, const Vec3& n, float tile)
{
	const float ax = std::fabs(n.x), ay = std::fabs(n.y), az = std::fabs(n.z);
	if (az >= ax && az >= ay) { return {p.x / tile, p.y / tile}; }
	if (ax >= ay) { return {p.y / tile, -p.z / tile}; }
	return {p.x / tile, -p.z / tile};
}
} // namespace

void Builder::Tri(Mat m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& facing)
{
	Vec3 n = Cross(b - a, c - a);
	if (Dot(n, n) < 1e-3f) { return; }
	n = Norm(n);
	const bool swap = Dot(n, facing) > 0.f;
	if (!swap) { n = -n; }
	MeshPart& p = Part(m);
	const float tile = GetMat(m).tile;
	const uint32_t at = static_cast<uint32_t>(p.pos.size());
	for (const Vec3& v : {a, b, c}) { p.pos.push_back(v); p.nrm.push_back(n); p.uv.push_back(Project(v, n, tile)); }
	if (swap) { p.idx.insert(p.idx.end(), {at, at + 2, at + 1}); }
	else { p.idx.insert(p.idx.end(), {at, at + 1, at + 2}); }
}

void Builder::Quad(Mat m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& facing)
{
	Tri(m, a, b, c, facing);
	Tri(m, a, c, d, facing);
}

void Builder::Smoothed(Mat m, const std::vector<Vec3>& grid, int cols, int rows, const Vec3& inside, bool flip)
{
	MeshPart& p = Part(m);
	const float tile = GetMat(m).tile;
	const uint32_t at = static_cast<uint32_t>(p.pos.size());
	const auto G = [&](int c, int r) -> const Vec3& { return grid[static_cast<size_t>(std::clamp(r, 0, rows - 1) * cols + std::clamp(c, 0, cols - 1))]; };
	const bool wrap = Dist(G(0, rows / 2), G(cols - 1, rows / 2)) < 0.01f;
	for (int r = 0; r < rows; ++r)
	{
		for (int c = 0; c < cols; ++c)
		{
			const Vec3 dx = wrap && (c == 0 || c == cols - 1) ? G(1, r) - G(cols - 2, r) : G(c + 1, r) - G(c - 1, r);
			Vec3 n = Norm(Cross(dx, G(c, r + 1) - G(c, r - 1)), {0.f, 0.f, 1.f});
			const Vec3 out = G(c, r) - inside;
			if ((Dot(n, out) < 0.f) != flip) { n = -n; }
			p.pos.push_back(G(c, r));
			p.nrm.push_back(n);
			p.uv.push_back(Project(G(c, r), n, tile));
		}
	}
	for (int r = 0; r + 1 < rows; ++r)
	{
		for (int c = 0; c + 1 < cols; ++c)
		{
			const uint32_t i = at + static_cast<uint32_t>(r * cols + c), w = static_cast<uint32_t>(cols);
			for (const auto& t : {std::array<uint32_t, 3>{i, i + 1, i + w}, std::array<uint32_t, 3>{i + 1, i + w + 1, i + w}})
			{
				const Vec3 cr = Cross(p.pos[t[1]] - p.pos[t[0]], p.pos[t[2]] - p.pos[t[0]]);
				if (Dot(cr, cr) < 1e-4f) { continue; }
				const Vec3 avg = p.nrm[t[0]] + p.nrm[t[1]] + p.nrm[t[2]];
				if (Dot(cr, avg) > 0.f) { p.idx.insert(p.idx.end(), {t[0], t[2], t[1]}); }
				else { p.idx.insert(p.idx.end(), {t[0], t[1], t[2]}); }
			}
		}
	}
}

void Builder::SolidHull(const std::vector<Vec3>& pts, uint32_t tags)
{
	Hull h;
	h.pts = pts;
	h.tags = tags;
	MakePlanes(h);
	h.Bound();
	solids.push_back(std::move(h));
}

void Builder::SolidBox(const Vec3& centre, const Vec3& half, const Rot& r, uint32_t tags)
{
	const Mat3 m = Mat3::From(r);
	std::vector<Vec3> pts;
	for (int i = 0; i < 8; ++i) { pts.push_back(centre + m.Apply({(i & 1 ? 1.f : -1.f) * half.x, (i & 2 ? 1.f : -1.f) * half.y, (i & 4 ? 1.f : -1.f) * half.z})); }
	SolidHull(pts, tags);
}

void Builder::Box(Mat mat, const Vec3& centre, const Vec3& half, const Rot& r, bool solid, uint32_t tags)
{
	if (fine) { FineBox(mat, centre, half, r); if (solid) { SolidBox(centre, half, r, tags); } return; }
	const Mat3 m = Mat3::From(r);
	const auto P = [&](float x, float y, float z) { return centre + m.Apply({x * half.x, y * half.y, z * half.z}); };
	Quad(mat, P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), m.z);
	Quad(mat, P(-1, -1, -1), P(1, -1, -1), P(1, 1, -1), P(-1, 1, -1), -m.z);
	Quad(mat, P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), P(1, -1, 1), m.x);
	Quad(mat, P(-1, -1, -1), P(-1, 1, -1), P(-1, 1, 1), P(-1, -1, 1), -m.x);
	Quad(mat, P(-1, 1, -1), P(1, 1, -1), P(1, 1, 1), P(-1, 1, 1), m.y);
	Quad(mat, P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1), -m.y);
	if (solid) { SolidBox(centre, half, r, tags); }
}

void Builder::Tube(Mat m, const Vec3& a, const Vec3& b, float r0, float r1, int sides, bool solid, bool caps, uint32_t tags)
{
	const float widest = std::max(r0, r1);
	int rows = 2;
	const bool worn = fine && widest > 110.f && (m == Mat::StoneMoss || m == Mat::Rock);
	if (fine) { sides = std::max(sides, worn ? 48 : widest < 2.5f ? 6 : std::clamp(static_cast<int>(widest * 0.55f) + 8, 10, 64)); }
	if (worn) { rows = std::clamp(static_cast<int>(Dist(a, b) / 45.f), 6, 80); }
	const Vec3 d = Norm(b - a, {0.f, 0.f, 1.f});
	const Vec3 u = Norm(Cross(d, std::fabs(d.z) > 0.9f ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 0.f, 1.f)));
	const Vec3 v = Cross(d, u);
	std::vector<Vec3> grid;
	for (int r = 0; r < rows; ++r)
	{
		const float k = static_cast<float>(r) / static_cast<float>(rows - 1);
		for (int i = 0; i <= sides; ++i)
		{
			const float t = 2.f * kPi * static_cast<float>(i % sides) / static_cast<float>(sides);
			const Vec3 o = u * std::cos(t) + v * std::sin(t), on = Mix(a, b, k) + o * Lerp(r0, r1, k);
			grid.push_back(worn ? on + o * (Weathering(on, widest) * 0.35f) : on);
		}
	}
	// Normals come straight from the axis, so thin cones shade correctly.
	MeshPart& p = Part(m);
	const float tile = GetMat(m).tile;
	const uint32_t at = static_cast<uint32_t>(p.pos.size());
	const auto G = [&](int c, int r) -> const Vec3& { return grid[static_cast<size_t>(std::clamp(r, 0, rows - 1) * (sides + 1) + (c + sides) % sides)]; };
	for (int r = 0; r < rows; ++r)
	{
		for (int i = 0; i <= sides; ++i)
		{
			const Vec3 q = grid[static_cast<size_t>(r * (sides + 1) + i)];
			const float t = 2.f * kPi * static_cast<float>(i) / static_cast<float>(sides);
			p.pos.push_back(q);
			const Vec3 o = u * std::cos(t) + v * std::sin(t);
			if (worn) { const Vec3 n = Norm(Cross(G(i + 1, r) - G(i - 1, r), G(i, r + 1) - G(i, r - 1)), o); p.nrm.push_back(Dot(n, o) < 0.f ? -n : n); }
			else { p.nrm.push_back(o); }
			p.uv.push_back({static_cast<float>(i) / static_cast<float>(sides) * std::max(1.f, std::round(2.f * kPi * r0 / tile)), Dot(q, d) / tile});
		}
	}
	for (int i = 0; i < sides * (rows - 1); ++i)
	{
		const uint32_t k = at + static_cast<uint32_t>(i / sides * (sides + 1) + i % sides), w = static_cast<uint32_t>(sides + 1);
		for (const auto& t : {std::array<uint32_t, 3>{k, k + 1, k + w}, std::array<uint32_t, 3>{k + 1, k + w + 1, k + w}})
		{
			const Vec3 cr = Cross(p.pos[t[1]] - p.pos[t[0]], p.pos[t[2]] - p.pos[t[0]]);
			if (Dot(cr, cr) < 1e-5f) { continue; }
			if (Dot(cr, p.nrm[t[0]] + p.nrm[t[1]]) > 0.f) { p.idx.insert(p.idx.end(), {t[0], t[2], t[1]}); }
			else { p.idx.insert(p.idx.end(), {t[0], t[1], t[2]}); }
		}
	}
	if (caps)
	{
		for (int i = 0; i < sides; ++i)
		{
			const size_t j = static_cast<size_t>(i);
			if (r1 > 0.5f) { Tri(m, b, grid[static_cast<size_t>((rows - 1) * (sides + 1)) + j], grid[static_cast<size_t>((rows - 1) * (sides + 1)) + j + 1], d); }
			if (r0 > 0.5f) { Tri(m, a, grid[j], grid[j + 1], -d); }
		}
	}
	if (solid)
	{
		std::vector<Vec3> pts;
		for (int i = 0; i < 6; ++i)
		{
			const float t = 2.f * kPi * static_cast<float>(i) / 6.f;
			const Vec3 o = u * std::cos(t) + v * std::sin(t);
			pts.push_back(a + o * r0);
			pts.push_back(b + o * std::max(r1, 1.f));
		}
		SolidHull(pts, tags);
	}
}

void Builder::Ball(Mat m, const Vec3& c, const Vec3& radii, int seg, int rings, const Rot& r)
{
	const Mat3 q = Mat3::From(r);
	const float size = std::min(radii.x, std::min(radii.y, radii.z));
	const bool worn = fine && size > 40.f && (m == Mat::StoneMoss || m == Mat::Rock || m == Mat::Snow);
	if (fine) { seg = std::max(seg, worn ? 64 : std::clamp(static_cast<int>(size) + 10, 10, 32)); rings = std::max(rings, worn ? 40 : std::clamp(static_cast<int>(size * 0.7f) + 6, 7, 22)); }
	std::vector<Vec3> grid;
	for (int j = 0; j <= rings; ++j)
	{
		const float ph = kPi * static_cast<float>(j) / static_cast<float>(rings);
		for (int i = 0; i <= seg; ++i)
		{
			const float th = 2.f * kPi * static_cast<float>(i % seg) / static_cast<float>(seg);
			const Vec3 on = c + q.Apply({std::sin(ph) * std::cos(th) * radii.x, std::sin(ph) * std::sin(th) * radii.y, std::cos(ph) * radii.z});
			grid.push_back(worn ? on + Norm(on - c) * (Weathering(on, size) * (m == Mat::Snow ? 0.25f : 0.4f)) : on);
		}
	}
	Smoothed(m, grid, seg + 1, rings + 1, c);
}

void Builder::Lathe(Mat m, const Vec3& base, const std::vector<Vec2>& outline, int sides)
{
	std::vector<Vec2> profile = outline;
	float widest = 0.f;
	for (const Vec2& p : outline) { widest = std::max(widest, p.x); }
	const bool worn = fine && widest > 110.f && (m == Mat::StoneMoss || m == Mat::Rock);
	if (fine)
	{
		sides = std::max(sides, std::clamp(static_cast<int>(widest * 0.5f) + 10, 12, 72));
		if (outline.size() >= 6)
		{
			// Bells and towers get a flowing outline instead of straight steps.
			profile.clear();
			const int steps = worn ? 14 : 6;
			for (size_t i = 0; i + 1 < outline.size(); ++i)
			{
				const Vec2 a = outline[i ? i - 1 : 0], b = outline[i], c = outline[i + 1], d = outline[std::min(i + 2, outline.size() - 1)];
				for (int k = 0; k < steps; ++k)
				{
					const float t = static_cast<float>(k) / static_cast<float>(steps), t2 = t * t, t3 = t2 * t;
					const auto C = [&](float q0, float q1, float q2, float q3) { return 0.5f * (2.f * q1 + (q2 - q0) * t + (2.f * q0 - 5.f * q1 + 4.f * q2 - q3) * t2 + (3.f * q1 - q0 - 3.f * q2 + q3) * t3); };
					profile.push_back({std::max(0.1f, C(a.x, b.x, c.x, d.x)), C(a.y, b.y, c.y, d.y)});
				}
			}
			profile.push_back(outline.back());
		}
	}
	std::vector<Vec3> grid;
	float mid = 0.f;
	for (const Vec2& p : profile)
	{
		mid += p.y / static_cast<float>(profile.size());
		for (int i = 0; i <= sides; ++i)
		{
			const float t = 2.f * kPi * static_cast<float>(i % sides) / static_cast<float>(sides);
			const Vec3 on = base + Vec3(std::cos(t) * p.x, std::sin(t) * p.x, p.y);
			grid.push_back(worn ? on + Vec3(std::cos(t), std::sin(t), 0.f) * (Weathering(on, widest) * 0.3f) : on);
		}
	}
	Smoothed(m, grid, sides + 1, static_cast<int>(profile.size()), base + Vec3(0.f, 0.f, mid));
}

void Builder::Cloth(Mat m, const std::vector<Vec3>& line, const Vec3& across, float width)
{
	if (fine) { FineCloth(m, line, across, width); return; }
	for (size_t i = 0; i + 1 < line.size(); ++i)
	{
		const Vec3 a = line[i] - across * (width * 0.5f), b = line[i] + across * (width * 0.5f);
		const Vec3 c = line[i + 1] + across * (width * 0.5f), d = line[i + 1] - across * (width * 0.5f);
		const Vec3 n = Norm(Cross(b - a, d - a));
		Quad(m, a, b, c, d, n);
		Quad(m, a - n * 0.6f, b - n * 0.6f, c - n * 0.6f, d - n * 0.6f, -n);
	}
}

void Builder::Roof(const Vec3& eave, float hx, float hy, float rise, float ridge, float lift, bool ribs)
{
	// v runs from the eave (0) to the ridge (1). The profile is shallow at the eave and steeper above, corners turn up.
	const auto H = [&](float v) { return rise * std::pow(v, 1.45f); };
	const auto P = [&](int side, float u, float v)
	{
		const float ex = hx, ey = hy;
		const bool along = side < 2;                         // sides 0,1 face +-Y, sides 2,3 face +-X
		const float sgn = side % 2 ? -1.f : 1.f;
		Vec3 a = along ? Vec3(u * ex, sgn * ey, 0.f) : Vec3(sgn * ex, u * ey, 0.f);
		const Vec3 b = along ? Vec3(u * ridge, 0.f, 0.f) : Vec3(sgn * ridge, 0.f, 0.f);
		Vec3 p = Mix(a, b, v);
		p.z = H(v) + lift * std::pow(std::fabs(u), 5.f) * (1.f - v) * (1.f - v);
		return eave + p;
	};
	const Vec3 inside = eave + Vec3(0.f, 0.f, -rise * 2.f);
	if (fine) { FineRoof(eave, hx, hy, rise, ridge, lift); }
	for (int side = 0; side < 4 && !fine; ++side)
	{
		const int cols = 11, rows = 7;
		std::vector<Vec3> top, under;
		for (int r = 0; r < rows; ++r)
		{
			for (int c = 0; c < cols; ++c)
			{
				const float u = -1.f + 2.f * static_cast<float>(c) / static_cast<float>(cols - 1), v = static_cast<float>(r) / static_cast<float>(rows - 1);
				top.push_back(P(side, u, v));
				if (v < 0.55f) { under.push_back(P(side, u, v) - Vec3(0.f, 0.f, 16.f)); }
			}
		}
		Smoothed(Mat::RoofTile, top, cols, rows, inside);
		Smoothed(Mat::WoodDark, under, cols, static_cast<int>(under.size()) / cols, eave + Vec3(0.f, 0.f, rise * 4.f));
		for (int c = 0; c + 1 < cols; ++c)
		{
			const Vec3 a = top[static_cast<size_t>(c)], b = top[static_cast<size_t>(c + 1)];
			const Vec3 out = side < 2 ? Vec3(0.f, side % 2 ? -1.f : 1.f, 0.f) : Vec3(side % 2 ? -1.f : 1.f, 0.f, 0.f);
			Quad(Mat::RoofRidge, a, b, b - Vec3(0.f, 0.f, 16.f), a - Vec3(0.f, 0.f, 16.f), out);
		}
		if (ribs)
		{
			const float span = (side < 2 ? hx : hy) * 2.f;
			const int n = std::max(6, static_cast<int>(span / 58.f));
			for (int i = 0; i <= n; ++i)
			{
				const float at = -1.f + 2.f * static_cast<float>(i) / static_cast<float>(n);
				const Vec3 w = (side < 2 ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f)) * 8.f;
				// Rows run straight up the slope and stop at the hip.
				const float stop = side < 2 ? Clamp01((hx - std::fabs(at) * hx) / std::max(hx - ridge, 1.f)) : 1.f - std::fabs(at);
				const float end = std::min(1.f, stop);
				if (end < 0.06f) { continue; }
				Vec3 prev;
				const int seg = 5;
				for (int k = 0; k <= seg; ++k)
				{
					const float v = end * static_cast<float>(k) / static_cast<float>(seg);
					const float wide = side < 2 ? Lerp(hx, ridge, v) : Lerp(hy, 0.001f, v);
					const float u = Clamp(at * (side < 2 ? hx : hy) / std::max(wide, 0.001f), -1.f, 1.f);
					const Vec3 q = P(side, u, v) + Vec3(0.f, 0.f, 1.f);
					if (k > 0)
					{
						const Vec3 up(0.f, 0.f, 9.f);
						Quad(Mat::RoofTile, prev - w, prev + up, q + up, q - w, Vec3(0.f, 0.f, 1.f) - w * 0.1f);
						Quad(Mat::RoofTile, prev + w, prev + up, q + up, q + w, Vec3(0.f, 0.f, 1.f) + w * 0.1f);
					}
					prev = q;
				}
			}
		}
	}
	// Ridge beam, hips and end ornaments.
	const Vec3 r0 = eave + Vec3(-ridge, 0.f, rise + 8.f), r1 = eave + Vec3(ridge, 0.f, rise + 8.f);
	if (!fine) { Tube(Mat::RoofRidge, r0 - Vec3(20.f, 0.f, 0.f), r1 + Vec3(20.f, 0.f, 0.f), 17.f, 17.f, 8); }
	for (const float sx : {-1.f, 1.f})
	{
		if (fine) { break; }
		Ball(Mat::Bronze, eave + Vec3(sx * (ridge + 18.f), 0.f, rise + 30.f), {13.f, 13.f, 24.f}, 8, 6);
		for (const float sy : {-1.f, 1.f})
		{
			Vec3 prev;
			for (int k = 0; k <= 6; ++k)
			{
				const Vec3 q = P(sy > 0.f ? 0 : 1, sx, static_cast<float>(k) / 6.f) + Vec3(0.f, 0.f, 6.f);
				if (k > 0) { Tube(Mat::RoofRidge, prev, q, 12.f, 12.f, 6, false, k == 1); }
				prev = q;
			}
		}
	}
	// Two stacked convex solids follow the bend of the profile.
	const float m = 0.5f, mz = H(m);
	const float mx = Lerp(hx, ridge, m), my = hy * (1.f - m);
	std::vector<Vec3> low, high;
	for (const float sx : {-1.f, 1.f})
	{
		for (const float sy : {-1.f, 1.f})
		{
			low.push_back(eave + Vec3(sx * hx, sy * hy, 4.f)); low.push_back(eave + Vec3(sx * hx, sy * hy, -16.f)); low.push_back(eave + Vec3(sx * mx, sy * my, mz + 6.f));
			high.push_back(eave + Vec3(sx * mx, sy * my, mz + 6.f)); high.push_back(eave + Vec3(sx * mx, sy * my, mz - 14.f));
		}
		high.push_back(eave + Vec3(sx * ridge, 0.f, rise + 20.f));
	}
	SolidHull(low, ST_Rough);
	SolidHull(high, ST_Rough);
}

void Builder::Lantern(const Vec3& top, float s)
{
	const Vec3 c = top - Vec3(0.f, 0.f, 34.f * s);
	const bool red = Hash2(static_cast<int>(top.x * 0.7f), static_cast<int>(top.y * 0.9f + top.z), 61u) < 0.8f;
	glows.push_back({c, 560.f * std::sqrt(s), red});
	if (fine) { FineLantern(top, s, red); return; }
	Tube(Mat::Rope, top, c + Vec3(0.f, 0.f, 20.f * s), 1.2f * s, 1.2f * s, 4, false, false);
	Lathe(Mat::Bronze, c + Vec3(0.f, 0.f, 14.f * s), {{16.f * s, 0.f}, {13.f * s, 4.f * s}, {3.f * s, 9.f * s}}, 6);
	Lathe(Mat::LanternGlow, c, {{9.f * s, -17.f * s}, {12.5f * s, -9.f * s}, {13.f * s, 3.f * s}, {11.f * s, 14.f * s}}, 6);
	for (int i = 0; i < 6; ++i)
	{
		const Vec3 o = YawDir(60.f * static_cast<float>(i)) * (13.4f * s);
		Tube(Mat::Bronze, c + o + Vec3(0.f, 0.f, -17.f * s), c + o + Vec3(0.f, 0.f, 15.f * s), 0.9f * s, 0.9f * s, 4, false, false);
	}
	Lathe(Mat::Bronze, c - Vec3(0.f, 0.f, 21.f * s), {{4.f * s, 0.f}, {12.f * s, 3.f * s}, {12.f * s, 5.f * s}}, 6);
	Tube(Mat::ClothRed, c - Vec3(0.f, 0.f, 21.f * s), c - Vec3(0.f, 0.f, 46.f * s), 1.5f * s, 3.f * s, 5, false, false);
}
} // namespace ab
