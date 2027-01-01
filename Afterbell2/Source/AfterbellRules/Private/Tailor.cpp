#include "Tailor.h"

namespace ab
{
namespace
{
constexpr int kTurns = 120;                        // directions in which a slice of the body is measured
Vec3 Square(const Vec3& v, const Vec3& axis) { return Norm(v - axis * Dot(v, axis)); }

/** The outline of the body where a plane cuts it: how far it reaches in each direction, without dents. */
std::array<float, kTurns> Slice(const Measures& m, const Ring3& k, uint32_t mask, int side, float base)
{
	std::vector<Vec2> pts;
	for (const Measures::Tri& t : m.tris)
	{
		if (!(t.over & mask) || (side != 0 && t.side != 0 && t.side != side)) { continue; }
		const Vec3* v[3] = {&m.pos[t.a], &m.pos[t.b], &m.pos[t.c]};
		float d[3]; for (int i = 0; i < 3; ++i) { d[i] = Dot(*v[i] - k.at, k.axis); }
		if ((d[0] > 0.f && d[1] > 0.f && d[2] > 0.f) || (d[0] < 0.f && d[1] < 0.f && d[2] < 0.f)) { continue; }
		for (int i = 0; i < 3; ++i)
		{
			const int j = (i + 1) % 3; if ((d[i] > 0.f) == (d[j] > 0.f)) { continue; }
			const Vec3 p = Mix(*v[i], *v[j], d[i] / (d[i] - d[j])) - k.at; pts.push_back({Dot(p, k.front), Dot(p, k.side)});
		}
	}
	// The hull, anticlockwise.
	std::array<float, kTurns> out; out.fill(base);
	if (pts.size() < 3) { return out; }
	std::sort(pts.begin(), pts.end(), [](const Vec2& a, const Vec2& b) { return a.x != b.x ? a.x < b.x : a.y < b.y; });
	std::vector<Vec2> h(pts.size() * 2); size_t n = 0;
	const auto left = [](const Vec2& o, const Vec2& a, const Vec2& b) { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); };
	for (const Vec2& p : pts) { while (n >= 2 && left(h[n - 2], h[n - 1], p) <= 0.f) { --n; } h[n++] = p; }
	const size_t low = n + 1;
	for (size_t i = pts.size() - 1; i-- > 0;) { while (n >= low && left(h[n - 2], h[n - 1], pts[i]) <= 0.f) { --n; } h[n++] = pts[i]; }
	for (int i = 0; i < kTurns; ++i)
	{
		const float a = 2.f * kPi * static_cast<float>(i) / static_cast<float>(kTurns), c = std::cos(a), s = std::sin(a); float r = 0.f;
		for (size_t j = 0; j + 1 < n; ++j)
		{
			// Where the ray leaves this side of the hull.
			const float ex = h[j + 1].x - h[j].x, ey = h[j + 1].y - h[j].y, det = c * ey - s * ex; if (std::fabs(det) < 1e-6f) { continue; }
			const float far = (h[j].x * ey - h[j].y * ex) / det, along = (h[j].x * s - h[j].y * c) / det;
			if (far > 0.f && along >= -1e-3f && along <= 1.001f) { r = std::max(r, far); }
		}
		out[static_cast<size_t>(i)] = std::max(base, r);
	}
	return out;
}
float Around(const std::array<float, kTurns>& r, float degrees)
{
	const float t = degrees / 360.f * static_cast<float>(kTurns), f = std::floor(t); const int i = ((static_cast<int>(f) % kTurns) + kTurns) % kTurns;
	return Lerp(r[static_cast<size_t>(i)], r[static_cast<size_t>((i + 1) % kTurns)], t - f);
}
Vec2 Flatten(const Vec3& p, const Vec3& n, float tile)
{
	const float x = std::fabs(n.x), y = std::fabs(n.y), z = std::fabs(n.z), k = 1.f / tile;
	return z >= x && z >= y ? Vec2{p.x * k, p.y * k} : x >= y ? Vec2{p.y * k, p.z * k} : Vec2{p.x * k, p.z * k};
}
void Face(SkinSheet& s, uint32_t a, uint32_t b, uint32_t c)
{
	// Clockwise seen from the front, like everything in these files.
	const Vec3 cr = Cross(s.pos[b] - s.pos[a], s.pos[c] - s.pos[a]); if (Dot(cr, cr) < 1e-7f) { return; }
	if (Dot(cr, s.nrm[a] + s.nrm[b] + s.nrm[c]) > 0.f) { std::swap(b, c); }
	s.idx.insert(s.idx.end(), {a, b, c});
}
uint32_t Point(SkinSheet& s, const Vec3& p, const Vec3& n, const Vec2& uv, uint8_t shade, const Pull& w) { s.pos.push_back(p); s.nrm.push_back(n); s.uv.push_back(uv); s.shade.push_back(shade); s.pull.push_back(w); return static_cast<uint32_t>(s.pos.size() - 1); }
} // namespace

Pull Blend(const Pull& a, const Pull& b, float t)
{
	t = Clamp01(t);
	std::array<float, 64> sum{};
	for (size_t j = 0; j < 4; ++j) { sum[a.which[j]] += static_cast<float>(a.much[j]) * (1.f - t); sum[b.which[j]] += static_cast<float>(b.much[j]) * t; }
	Pull out; std::array<float, 4> much{}; float all = 0.f;
	for (size_t j = 0; j < 4; ++j) { size_t top = 0; for (size_t i = 1; i < sum.size(); ++i) { if (sum[i] > sum[top]) { top = i; } } out.which[j] = static_cast<uint8_t>(top); much[j] = sum[top]; all += sum[top]; sum[top] = 0.f; }
	int left = 255; for (size_t j = 1; j < 4; ++j) { const int v = static_cast<int>(much[j] / all * 255.f); out.much[j] = static_cast<uint8_t>(v); left -= v; }
	out.much[0] = static_cast<uint8_t>(left);
	return out;
}
std::vector<Ring3> Line3(const Vec3& a, const Vec3& b, const Vec3& front, int n, bool mirror)
{
	std::vector<Ring3> out; const Vec3 axis = Norm(b - a), f = Square(front, axis), s = Cross(axis, f) * (mirror ? -1.f : 1.f);
	for (int i = 0; i < n; ++i) { out.push_back({Mix(a, b, static_cast<float>(i) / static_cast<float>(n - 1)), axis, f, s}); }
	return out;
}
Limb3 LimbOf(const SkinBody& ren, int s)
{
	const auto at = [&](Joint l, Joint r) { return ren.bind[static_cast<size_t>(s < 0 ? l : r)].pos; };
	return {at(Joint::ArmL, Joint::ArmR), at(Joint::ForeL, Joint::ForeR), at(Joint::HandL, Joint::HandR), at(Joint::LegL, Joint::LegR), at(Joint::ShinL, Joint::ShinR), at(Joint::FootL, Joint::FootR)};
}
Vec3 Shell::Read(const std::vector<Vec3>& from, float v, float h) const
{
	const float x = Clamp01(v) * static_cast<float>(rows - 1), y = Clamp01(h) * static_cast<float>(cols); const int r = std::min(static_cast<int>(x), rows - 2), c = std::min(static_cast<int>(y), cols - 1);
	const auto at = [&](int i, int j) -> const Vec3& { return from[static_cast<size_t>(i * (cols + 1) + j)]; };
	return Mix(Mix(at(r, c), at(r, c + 1), y - static_cast<float>(c)), Mix(at(r + 1, c), at(r + 1, c + 1), y - static_cast<float>(c)), x - static_cast<float>(r));
}

SkinSheet& Tailor::Sheet(const std::string& name)
{
	for (SkinSheet& s : sheets) { if (s.name == name) { return s; } }
	sheets.emplace_back(); sheets.back().name = name; return sheets.back();
}
void Tailor::Copy(Under what, const std::string& name, float grow, const std::function<bool(Vec3&, const Vec3&)>& each, const char* only)
{
	static const char* under[static_cast<int>(Under::Count)] = {"face", "hair", "top", "sash", "fore", "wrist", "hand", "legs", "boot", "scarf"};
	const std::string tail = std::string("@") + under[static_cast<int>(what)];
	for (const SkinSheet& s : on.ren->lods[static_cast<size_t>(lod)])
	{
		if (s.name.size() < tail.size() || s.name.compare(s.name.size() - tail.size(), tail.size(), tail) != 0 || (only && SurfaceOf(s.name) != only)) { continue; }
		SkinSheet& to = Sheet(name.empty() ? SurfaceOf(s.name) : name); const bool skin = s.name.compare(0, 5, "Skin_") == 0;
		std::vector<uint32_t> now(s.pos.size(), ~0u);
		for (size_t i = 0; i < s.pos.size(); ++i)
		{
			Vec3 p = s.pos[i] + s.nrm[i] * grow;
			if (!each || each(p, s.nrm[i])) { now[i] = Point(to, p, s.nrm[i], skin ? Flatten(p, s.nrm[i], 20.f) : s.uv[i], s.shade[i], s.pull[i]); }
		}
		for (size_t i = 0; i + 2 < s.idx.size(); i += 3) { const uint32_t a = now[s.idx[i]], b = now[s.idx[i + 1]], c = now[s.idx[i + 2]]; if (a != ~0u && b != ~0u && c != ~0u) { to.idx.insert(to.idx.end(), {a, b, c}); } }
	}
}

Shell Tailor::Close(const std::string& name, std::vector<Vec3> pos, std::vector<Pull> pull, int rows, int cols, bool closed, const Vec3* pole, float thick, uint8_t shade, float tile, const std::function<Vec3(const Vec3&)>& middle, const std::vector<Vec3>* facing)
{
	Shell o; o.rows = rows; o.cols = cols; o.nrm.resize(pos.size());
	const auto at = [&](int r, int c) { return static_cast<size_t>(r * (cols + 1) + c); };
	for (int r = 0; r < rows; ++r)
	{
		for (int c = 0; c <= cols; ++c)
		{
			const int c0 = c > 0 ? c - 1 : closed ? cols - 1 : 0, c1 = c < cols ? c + 1 : closed ? 1 : cols;
			const Vec3 across = pos[at(r, c1)] - pos[at(r, c0)], along = (r + 1 < rows ? pos[at(r + 1, c)] : pole ? *pole : pos[at(r, c)]) - pos[at(std::max(r - 1, 0), c)];
			const Vec3 away = facing ? (*facing)[at(r, c)] : pos[at(r, c)] - middle(pos[at(r, c)]);
			Vec3 n = Norm(Cross(across, along), Norm(away)); if (Dot(n, away) < 0.f) { n = -n; }
			o.nrm[at(r, c)] = n;
		}
	}
	SkinSheet& s = Sheet(name); const uint32_t first = static_cast<uint32_t>(s.pos.size());
	std::vector<float> run(static_cast<size_t>(cols + 1), 0.f);
	const int mid = rows / 2; float turn = 0.f;
	for (int r = 0; r < rows; ++r)
	{
		turn = 0.f;
		for (int c = 0; c <= cols; ++c)
		{
			if (c > 0) { turn += Dist(pos[at(mid, c)], pos[at(mid, c - 1)]); }
			if (r > 0) { run[static_cast<size_t>(c)] += Dist(pos[at(r, c)], pos[at(r - 1, c)]); }
			Point(s, pos[at(r, c)], o.nrm[at(r, c)], {turn / tile, run[static_cast<size_t>(c)] / tile}, shade, pull[at(r, c)]);
		}
	}
	const auto i = [&](int r, int c) { return first + static_cast<uint32_t>(at(r, c)); };
	for (int r = 0; r + 1 < rows; ++r) { for (int c = 0; c < cols; ++c) { Face(s, i(r, c), i(r, c + 1), i(r + 1, c)); Face(s, i(r, c + 1), i(r + 1, c + 1), i(r + 1, c)); } }
	if (pole)
	{
		const Vec3 n = Norm(*pole - middle(*pole)); const uint32_t top = Point(s, *pole, n, Flatten(*pole, n, tile), shade, pull[at(rows - 1, 0)]);
		for (int c = 0; c < cols; ++c) { Face(s, i(rows - 1, c), i(rows - 1, c + 1), top); }
	}
	// The rim: a narrow band that turns in at every open edge, so that the thing has a thickness.
	if (thick > 0.f && lod < 2)
	{
		const auto edge = [&](const std::vector<size_t>& line, const std::function<size_t(size_t)>& inner)
		{
			uint32_t last[2] = {};
			for (size_t k = 0; k < line.size(); ++k)
			{
				const Vec3 p = pos[line[k]], n = Norm(p - pos[inner(k)]), q = p - o.nrm[line[k]] * thick; const Vec2 uv{static_cast<float>(k) * 0.05f, 0.f};
				const uint32_t a = Point(s, p, n, uv, shade, pull[line[k]]), b = Point(s, q, n, {uv.x, thick / tile}, static_cast<uint8_t>(shade / 2), pull[line[k]]);
				if (k > 0) { Face(s, last[0], a, last[1]); Face(s, a, b, last[1]); }
				last[0] = a; last[1] = b;
			}
		};
		std::vector<size_t> line;
		for (int c = 0; c <= cols; ++c) { line.push_back(at(0, c)); }
		edge(line, [&](size_t k) { return at(1, static_cast<int>(k)); });
		if (!pole) { line.clear(); for (int c = 0; c <= cols; ++c) { line.push_back(at(rows - 1, c)); } edge(line, [&](size_t k) { return at(rows - 2, static_cast<int>(k)); }); }
		if (!closed) { for (const int c : {0, cols}) { line.clear(); for (int r = 0; r < rows; ++r) { line.push_back(at(r, c)); } edge(line, [&](size_t k) { return at(static_cast<int>(k), c ? cols - 1 : 1); }); } }
	}
	o.pos = std::move(pos); o.pull = std::move(pull);
	return o;
}

Shell Tailor::Wind(const std::string& name, const Winding& w)
{
	const size_t n = w.path.size();
	std::vector<std::array<float, kTurns>> ring;
	for (const Ring3& k : w.path) { ring.push_back(Slice(on, k, w.over, w.side, w.base)); }
	// Forged and sewn things do not follow every crease: each ring also covers what its neighbours do, and then all are evened out.
	for (int pass = 0; pass < 2; ++pass)
	{
		const std::vector<std::array<float, kTurns>> was = ring;
		for (size_t i = 0; i < n; ++i)
		{
			const std::array<float, kTurns>&a = was[i ? i - 1 : 0], &b = was[std::min(i + 1, n - 1)];
			for (size_t k = 0; k < static_cast<size_t>(kTurns); ++k) { const float mean = (a[k] + was[i][k] + b[k]) / 3.f; ring[i][k] = pass == 0 ? std::max(was[i][k], std::max(a[k], b[k])) * 0.5f + std::max(was[i][k], mean) * 0.5f : std::max(mean, was[i][k] * 0.97f); }
		}
	}
	const int rows = Detail(w.rows, 2), cols = Detail(w.cols, 6);
	const bool closed = !w.span && w.a1 - w.a0 > 359.f;
	std::vector<Vec3> pos; std::vector<Pull> pull;
	const uint32_t mask = w.follow ? w.follow : w.over;
	for (int r = 0; r < rows; ++r)
	{
		for (int c = 0; c <= cols; ++c)
		{
			const float h = static_cast<float>(c) / static_cast<float>(cols); float a0 = w.a0, a1 = w.a1, u = static_cast<float>(r) / static_cast<float>(rows - 1);
			if (w.span) { w.span(u, a0, a1); }
			const float a = Lerp(a0, a1, h);
			if (w.ends) { float u0 = 0.f, u1 = 1.f; w.ends(a, u0, u1); u = Lerp(u0, u1, u); }
			const float f = Clamp01(u) * static_cast<float>(n - 1); const size_t i = std::min(static_cast<size_t>(f), n - 2); const float t = f - static_cast<float>(i);
			const Ring3 &k = w.path[i], &l = w.path[i + 1];
			float d = Lerp(Around(ring[i], a), Around(ring[i + 1], a), t) + w.lift;
			if (w.shape) { d = w.shape(u, a, d); }
			const Vec3 front = Norm(Mix(k.front, l.front, t)), side = Norm(Mix(k.side, l.side, t));
			Vec3 p = Mix(k.at, l.at, t) + (front * std::cos(a * kDeg) + side * std::sin(a * kDeg)) * d;
			if (w.move) { p = w.move(u, a, p); }
			pos.push_back(p);
			Pull own = w.bone >= 0 ? Bone(w.bone) : on.Near(p, mask, w.side);
			pull.push_back(w.hang ? w.hang(p, own) : own);
		}
		if (closed) { pos.back() = pos[pos.size() - static_cast<size_t>(cols) - 1]; pull.back() = pull[pull.size() - static_cast<size_t>(cols) - 1]; }
	}
	const std::vector<Ring3>& path = w.path;
	return Close(name, std::move(pos), std::move(pull), rows, cols, closed, nullptr, w.thick, w.shade, w.tile, [&path](const Vec3& p)
	{
		// The nearest place on the line of the rings is what the outside looks away from.
		float best = 1e18f; Vec3 at;
		for (const Ring3& k : path) { const float d = Dot(k.at - p, k.at - p); if (d < best) { best = d; at = k.at; } }
		return at;
	});
}

Shell Tailor::Lay(const std::string& name, const Shell& on_, const Patch& p)
{
	const int rows = p.fine ? p.rows : Detail(p.rows, 2), cols = p.fine ? p.cols : Detail(p.cols, 3);
	std::vector<Vec3> pos, out; std::vector<Pull> pull; std::vector<float> light;
	for (int r = 0; r < rows; ++r)
	{
		for (int c = 0; c <= cols; ++c)
		{
			const float u = static_cast<float>(r) / static_cast<float>(rows - 1), h = static_cast<float>(c) / static_cast<float>(cols);
			const Vec2 k = p.at ? p.at(u, h) : Vec2{Lerp(p.v0, p.v1, u), Lerp(p.h0, p.h1, h)}; const Vec3 n = on_.Out(k.x, k.y);
			pos.push_back(on_.At(k.x, k.y) + n * (p.off ? p.off(u, h) : 0.3f)); out.push_back(n); pull.push_back(on_.Hang(k.x, k.y)); light.push_back(p.dark ? Clamp01(p.dark(u, h)) : 1.f);
		}
	}
	SkinSheet& s = Sheet(name); const size_t first = s.pos.size(), n = pos.size();
	Shell made = Close(name, std::move(pos), std::move(pull), rows, cols, false, nullptr, p.thick, p.shade, p.tile, nullptr, &out);
	if (p.dark) { SkinSheet& q = Sheet(name); for (size_t i = 0; i < n; ++i) { q.shade[first + i] = static_cast<uint8_t>(static_cast<float>(p.shade) * light[i]); } }
	return made;
}

Shell Tailor::Skin(const std::string& name, const Leaf& l)
{
	const int rows = l.fine ? l.rows : Detail(l.rows, 2), cols = l.fine ? l.cols : Detail(l.cols, l.closed ? 8 : 3);
	std::vector<Vec3> pos, out; std::vector<Pull> pull; std::vector<float> light;
	for (int r = 0; r < rows; ++r)
	{
		for (int c = 0; c <= cols; ++c)
		{
			const float u = static_cast<float>(r) / static_cast<float>(rows - 1), h = static_cast<float>(l.closed && c == cols ? 0 : c) / static_cast<float>(cols); const Vec3 p = l.at(u, h);
			pos.push_back(p); out.push_back(l.out(p)); pull.push_back(l.hang(u, h, p)); light.push_back(l.dark ? Clamp01(l.dark(u, h)) : 1.f);
		}
	}
	SkinSheet& s = Sheet(name); const size_t first = s.pos.size(), n = pos.size();
	Shell made = Close(name, std::move(pos), std::move(pull), rows, cols, l.closed, nullptr, l.thick, l.shade, l.tile, nullptr, &out);
	if (l.dark) { SkinSheet& q = Sheet(name); for (size_t i = 0; i < n; ++i) { q.shade[first + i] = static_cast<uint8_t>(static_cast<float>(l.shade) * light[i]); } }
	return made;
}
void Tailor::Blade(const std::string& name, const std::vector<Vec3>& path, const std::function<float(float)>& wide, const Vec3& face, float ridge, const Pull& p)
{
	SkinSheet& s = Sheet(name); const int n = static_cast<int>(path.size()), step = lod == 2 && n > 5 ? 2 : 1; uint32_t last[6] = {}; bool any = false; float run = 0.f; int was = 0;
	for (int i = 0;; i = std::min(i + step, n - 1))
	{
		const size_t k = static_cast<size_t>(i); const Vec3 go = Norm(path[std::min(k + 1, path.size() - 1)] - path[k ? k - 1 : 0]), f = Norm(Square(face, go)), side = Cross(go, f); const float w = wide(static_cast<float>(i) / static_cast<float>(n - 1)) * 0.5f, r = std::min(ridge, w);
		run += Dist(path[k], path[static_cast<size_t>(was)]); was = i; const float lean = r / std::max(w, 0.05f); uint32_t now[6];
		// Both faces have points of their own at the edge, so that it stays sharp.
		for (int q = 0; q < 2; ++q) { const Vec3 o = q ? -f : f; now[q * 3] = Point(s, path[k] - side * w, Norm(o - side * lean), {0.f, run / 20.f}, 190, p); now[q * 3 + 1] = Point(s, path[k] + o * r, o, {w / 20.f, run / 20.f}, 215, p); now[q * 3 + 2] = Point(s, path[k] + side * w, Norm(o + side * lean), {w / 10.f, run / 20.f}, 190, p); }
		if (any) { for (const int q : {0, 1, 3, 4}) { Face(s, last[q], last[q + 1], now[q]); Face(s, last[q + 1], now[q + 1], now[q]); } }
		std::copy(now, now + 6, last); any = true; if (i == n - 1) { break; }
	}
}

Shell Tailor::Dome(const std::string& name, const Cap& k)
{
	// A cap is measured once in a coarse net of directions. What lies between them is smooth anyway.
	constexpr int kL = 25, kA = 36;
	std::vector<float> net(static_cast<size_t>(kL * (kA + 1)));
	std::vector<Vec3> pts; for (size_t i = 0; i < on.pos.size(); ++i) { if (on.over[i] & k.over) { pts.push_back(on.pos[i] - k.at); } }
	const auto way = [](float l, float a) { return Vec3(std::cos(l * kDeg) * std::cos(a * kDeg), std::cos(l * kDeg) * std::sin(a * kDeg), std::sin(l * kDeg)); };
	for (int i = 0; i < kL; ++i)
	{
		for (int j = 0; j <= kA; ++j)
		{
			const Vec3 d = way(Lerp(k.l0, k.l1, static_cast<float>(i) / static_cast<float>(kL - 1)), 360.f * static_cast<float>(j) / static_cast<float>(kA)); float r = 0.f;
			for (const Vec3& p : pts) { r = std::max(r, Dot(p, d)); }
			net[static_cast<size_t>(i * (kA + 1) + j)] = r;
		}
	}
	const auto reach = [&](float l, float a)
	{
		const float x = Clamp01((l - k.l0) / (k.l1 - k.l0)) * static_cast<float>(kL - 1), y = (a - 360.f * std::floor(a / 360.f)) / 360.f * static_cast<float>(kA); const int i = std::min(static_cast<int>(x), kL - 2), j = std::min(static_cast<int>(y), kA - 1);
		const auto at = [&](int p, int q) { return net[static_cast<size_t>(p * (kA + 1) + q)]; };
		return Lerp(Lerp(at(i, j), at(i, j + 1), y - static_cast<float>(j)), Lerp(at(i + 1, j), at(i + 1, j + 1), y - static_cast<float>(j)), x - static_cast<float>(i));
	};
	const int rows = Detail(k.rows, 4), cols = Detail(k.cols, 8); const bool full = k.l1 > 85.f;
	std::vector<Vec3> pos; std::vector<Pull> pull;
	const auto put = [&](float l, float a) { float r = reach(l, a) + k.lift; if (k.shape) { r = k.shape(l, a, r); } Vec3 p = k.at + way(l, a) * r; if (k.move) { p = k.move(l, a, p); } return p; };
	for (int r = 0; r < rows; ++r)
	{
		const float l = Lerp(k.l0, k.l1, static_cast<float>(r) / static_cast<float>(full ? rows : rows - 1));
		float a0 = 0.f, a1 = 360.f; if (k.span) { k.span(l, a0, a1); }
		for (int c = 0; c <= cols; ++c) { const Vec3 p = put(l, Lerp(a0, a1, static_cast<float>(c) / static_cast<float>(cols))); pos.push_back(p); pull.push_back(k.hang ? k.hang(p, Bone(k.bone)) : Bone(k.bone)); }
		if (!k.span) { pos.back() = pos[pos.size() - static_cast<size_t>(cols) - 1]; }
	}
	const Vec3 pole = put(90.f, 0.f), mid = k.at;
	return Close(name, std::move(pos), std::move(pull), rows, cols, !k.span, full ? &pole : nullptr, k.thick, k.shade, k.tile, [mid](const Vec3&) { return mid; });
}

void Tailor::Grow(const std::string& name, const Frond& f)
{
	SkinSheet& s = Sheet(name); const int rows = lod == 0 ? f.rows : lod == 1 ? std::max(3, f.rows / 2) : 2; const uint32_t first = static_cast<uint32_t>(s.pos.size());
	Vec3 along = Norm(f.along), out = Norm(Square(f.out, along)), p = f.at; const Vec3 side = Cross(along, out);
	const float step = f.length / static_cast<float>(rows), turn = f.bend / static_cast<float>(rows) * kDeg;
	for (int r = 0; r <= rows; ++r)
	{
		const float t = static_cast<float>(r) / static_cast<float>(rows), b = f.belly;
		// Swells to the belly and then runs out.
		const float full = t < b ? std::sqrt(1.f - (1.f - t / b) * (1.f - t / b) * 0.72f) : std::max(f.blunt * std::sqrt(std::max(0.f, 1.f - std::pow((t - b) / (1.f - b), 6.f))), 1.f - std::pow((t - b) / (1.f - b), 1.7f));
		const float w = f.width * 0.5f * full; const Vec3 up = out * (f.ridge * f.width * full);
		const uint8_t dark = static_cast<uint8_t>(static_cast<float>(f.shade) * (0.55f + 0.45f * std::min(1.f, t * 2.2f)));
		const Vec3 nl = Norm(out * (w + 0.05f) - side * (f.ridge * f.width * full)), nr = Norm(out * (w + 0.05f) + side * (f.ridge * f.width * full));
		Point(s, p - side * w, nl, {0.f, t * f.length / 20.f}, dark, f.pull); Point(s, p + up, out, {f.width / 40.f, t * f.length / 20.f}, dark, f.pull); Point(s, p + side * w, nr, {f.width / 20.f, t * f.length / 20.f}, dark, f.pull);
		p += along * step; const Vec3 was = along; along = along * std::cos(turn) - out * std::sin(turn); out = out * std::cos(turn) + was * std::sin(turn);
	}
	for (int r = 0; r < rows; ++r) { for (int c = 0; c < 2; ++c) { const uint32_t i = first + static_cast<uint32_t>(r * 3 + c); Face(s, i, i + 1, i + 3); Face(s, i + 1, i + 4, i + 3); } }
}
void Tailor::Horn(const std::string& name, const std::vector<Vec3>& path, float r0, float r1, const Pull& pull, int sides, const std::function<Pull(float)>& hang)
{
	SkinSheet& s = Sheet(name); sides = lod == 0 ? sides : lod == 1 ? std::max(4, sides - 2) : 3; const size_t n = path.size(), step = lod == 2 && n > 6 ? 2 : 1; const uint32_t first = static_cast<uint32_t>(s.pos.size());
	Vec3 up = std::fabs(Norm(path[1] - path[0]).z) < 0.9f ? Vec3(0.f, 0.f, 1.f) : Vec3(1.f, 0.f, 0.f); float run = 0.f; int rings = 0; size_t was = 0;
	for (size_t i = 0;; i = std::min(i + step, n - 1))
	{
		const Vec3 axis = Norm(path[std::min(i + 1, n - 1)] - path[i ? i - 1 : 0]); up = Square(up, axis); const Vec3 side = Cross(axis, up); const float t = static_cast<float>(i) / static_cast<float>(n - 1), r = Lerp(r0, r1, t); const Pull w = hang ? hang(t) : pull;
		if (i) { run += Dist(path[i], path[was]); } was = i;
		for (int k = 0; k <= sides; ++k) { const float a = 2.f * kPi * static_cast<float>(k % sides) / static_cast<float>(sides); const Vec3 d = up * std::cos(a) + side * std::sin(a); Point(s, path[i] + d * r, d, {static_cast<float>(k) / static_cast<float>(sides) * std::max(0.1f, r0 * 0.3f), run / 20.f}, 200, w); }
		++rings;
		if (i == n - 1) { break; }
	}
	for (int r = 0; r + 1 < rings; ++r) { for (int k = 0; k < sides; ++k) { const uint32_t i = first + static_cast<uint32_t>(r * (sides + 1) + k), j = i + static_cast<uint32_t>(sides) + 1; Face(s, i, i + 1, j); Face(s, i + 1, j + 1, j); } }
	for (const bool end : {false, true})
	{
		const float r = end ? r1 : r0; if (r < 0.06f) { continue; }
		const Vec3 a = end ? path[n - 1] : path[0], d = Norm(a - (end ? path[n - 2] : path[1])); const uint32_t ring = first + static_cast<uint32_t>(end ? (rings - 1) * (sides + 1) : 0), mid = Point(s, a + d * (r * 0.5f), d, {}, 200, hang ? hang(end ? 1.f : 0.f) : pull);
		for (int k = 0; k < sides; ++k) { Face(s, ring + static_cast<uint32_t>(k), ring + static_cast<uint32_t>(k) + 1, mid); }
	}
}
void Tailor::Trim(const std::string& name, const Shell& s, float v0, float h0, float v1, float h1, float r, int steps, float off)
{
	std::vector<Vec3> line; std::vector<Pull> w; const int n = Detail(steps, 6);
	for (int i = 0; i <= n; ++i) { const float t = static_cast<float>(i) / static_cast<float>(n), v = Lerp(v0, v1, t), h = Lerp(h0, h1, t); line.push_back(s.At(v, h) + s.Out(v, h) * off); w.push_back(s.Hang(v, h)); }
	Horn(name, line, r, r, {}, 6, [&w](float t) { return w[static_cast<size_t>(t * static_cast<float>(w.size() - 1) + 0.5f)]; });
}
void Tailor::Studs(const std::string& name, const Shell& s, float v0, float h0, float v1, float h1, int count, float r)
{
	if (lod == 2) { return; }
	for (int i = 0; i < count; ++i)
	{
		const float t = count > 1 ? static_cast<float>(i) / static_cast<float>(count - 1) : 0.5f, v = Lerp(v0, v1, t), h = Lerp(h0, h1, t);
		const Vec3 p = s.At(v, h), n = s.Out(v, h); SkinSheet& to = Sheet(name); const Pull w = s.Hang(v, h); const Vec3 a = Norm(Cross(n, std::fabs(n.z) < 0.9f ? Vec3(0.f, 0.f, 1.f) : Vec3(1.f, 0.f, 0.f))), b = Cross(n, a);
		const int k = lod ? 5 : 8; const uint32_t first = static_cast<uint32_t>(to.pos.size());
		for (int ring = 0; ring < 2; ++ring) { for (int j = 0; j < k; ++j) { const float q = 2.f * kPi * static_cast<float>(j) / static_cast<float>(k); const Vec3 d = a * std::cos(q) + b * std::sin(q); Point(to, p + d * (ring ? r * 0.66f : r) + n * (ring ? r * 0.55f : -0.1f), Norm(d * (ring ? 0.8f : 1.f) + n * (ring ? 0.8f : 0.1f)), {}, 210, w); } }
		const uint32_t top = Point(to, p + n * (r * 0.78f), n, {}, 210, w);
		for (int j = 0; j < k; ++j) { const uint32_t c = first + static_cast<uint32_t>(j), d = first + static_cast<uint32_t>((j + 1) % k), e = static_cast<uint32_t>(k); Face(to, c, d, c + e); Face(to, d, d + e, c + e); Face(to, c + e, d + e, top); }
	}
}
void Tailor::Solid(const std::string& name, const Frame3& f, const Pull& pull, const std::function<void(Builder&)>& make)
{
	Builder b; make(b); SkinSheet& s = Sheet(name);
	for (const MeshPart& p : b.parts)
	{
		const uint32_t at = static_cast<uint32_t>(s.pos.size());
		for (size_t i = 0; i < p.pos.size(); ++i) { Point(s, f.Apply(p.pos[i]), f.m.Apply(p.nrm[i]), Flatten(p.pos[i], p.nrm[i], 20.f), 205, pull); }
		for (size_t i = 0; i + 2 < p.idx.size(); i += 3) { Face(s, at + p.idx[i], at + p.idx[i + 1], at + p.idx[i + 2]); }
	}
}
void Tailor::Plate(const std::string& name, const Shell& s, float v, float h, const Vec3& half, float off, float turn)
{
	// X of the plate looks out, Z goes along the shell.
	const Vec3 out = s.Out(v, h); Vec3 z = Norm(s.At(std::min(1.f, v + 0.06f), h) - s.At(std::max(0.f, v - 0.06f), h)); z = Square(z, out); const Vec3 y = Cross(z, out);
	const Mat3 m{out, y * std::cos(turn * kDeg) + z * std::sin(turn * kDeg), z * std::cos(turn * kDeg) - y * std::sin(turn * kDeg)}; const int level = lod;
	Solid(name, {m, s.At(v, h) + out * off}, s.Hang(v, h), [&](Builder& b) { if (level == 2) { b.Box(Mat::Stone, {}, half, {}, false); } else { b.Bevel(Mat::Stone, {}, half, {}, std::min({half.x, half.y, half.z}) * 0.45f); } });
}
void Tailor::Lamp(const std::string& frame, const std::string& light, const Vec3& at, float size, const Pull& p)
{
	const int n = lod == 0 ? 10 : 6; const Frame3 f{{}, at};
	Horn(frame, {at, at + Vec3(0.f, 0.f, -size * 0.45f), at + Vec3(0.f, 0.f, -size * 0.9f)}, size * 0.07f, size * 0.07f, p, 5);
	Solid(frame, f, p, [&](Builder& b) { b.Lathe(Mat::Bronze, {0.f, 0.f, -size * 1.2f}, {{size * 0.5f, 0.f}, {size * 0.42f, size * 0.12f}, {size * 0.14f, size * 0.34f}, {0.f, size * 0.38f}}, n); b.Lathe(Mat::Bronze, {0.f, 0.f, -size * 2.36f}, {{0.f, 0.f}, {size * 0.3f, size * 0.02f}, {size * 0.42f, size * 0.12f}, {size * 0.38f, size * 0.2f}}, n); });
	Solid(light, f, p, [&](Builder& b) { b.Lathe(Mat::Bronze, {0.f, 0.f, -size * 2.2f}, {{size * 0.3f, 0.f}, {size * 0.44f, size * 0.3f}, {size * 0.44f, size * 0.7f}, {size * 0.3f, size * 1.04f}}, n); });
}
void Tailor::Tuck(const std::string& name, const std::function<float(float)>& cap)
{
	const Limb3 limb[2] = {LimbOf(*on.ren, -1), LimbOf(*on.ren, 1)};
	const auto middle = [&limb](const Vec3& p) { const Limb3& l = limb[p.y < 0.f ? 0 : 1]; return p.z > l.knee.z ? Mix(l.knee, l.hip, (p.z - l.knee.z) / (l.hip.z - l.knee.z)) : Mix(l.ankle, l.knee, (p.z - l.ankle.z) / (l.knee.z - l.ankle.z)); };
	const auto row = [](float z) { return static_cast<size_t>(std::clamp(static_cast<int>(z * 0.5f), 0, 63)); };
	std::array<float, 64> was{}, wide{};
	for (size_t i = 0; i < on.pos.size(); ++i) { if (on.over[i] & OverLegs) { float& w = was[row(on.pos[i].z)]; w = std::max(w, Dist2D(on.pos[i], middle(on.pos[i]))); } }
	for (size_t i = 0; i < wide.size(); ++i) { wide[i] = std::max({was[i ? i - 1 : 0], was[i], was[std::min<size_t>(i + 1, 63)]}); }
	Copy(Under::Legs, name, 0.f, [&](Vec3& p, const Vec3&)
	{
		const float w = wide[row(p.z)], most = cap(p.z);
		if (w > most) { const Vec3 c = middle(p), d = Flat(p - c) * (most / w); p = {c.x + d.x, c.y + d.y, p.z}; }
		return true;
	});
}
} // namespace ab
