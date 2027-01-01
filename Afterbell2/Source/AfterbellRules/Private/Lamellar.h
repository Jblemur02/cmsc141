// What the eight old schools share: rows of boards laced together, kabuto and half masks, cords, tassels and wrapped cloth.
#pragma once
#include "ArmorKit.h"

namespace ab
{
inline Pull Skull() { return Bone(2); }
inline float Hump(float x, float wide) { return std::exp(-(x / wide) * (x / wide)); }
/** An oval around the head: its radius at an angle, for half axes along and across. */
inline float Oval(float a, float x, float y) { const float c = std::cos(a * kDeg) / x, s = std::sin(a * kDeg) / y; return 1.f / std::sqrt(c * c + s * s); }
inline Vec3 Turned(float a, float r, float z, const Vec3& at) { return {at.x + r * std::cos(a * kDeg), at.y + r * std::sin(a * kDeg), z}; }
/** A curve through a few places, `n` steps. */
inline std::vector<Vec3> Curve3(const std::vector<Vec3>& p, int n)
{
	std::vector<Vec3> out; const int last = static_cast<int>(p.size()) - 1;
	for (int i = 0; i <= n; ++i)
	{
		const float f = static_cast<float>(i) / static_cast<float>(n) * static_cast<float>(last); const int k = std::min(static_cast<int>(f), last - 1); const float t = f - static_cast<float>(k);
		const Vec3 a = p[static_cast<size_t>(std::max(k - 1, 0))], b = p[static_cast<size_t>(k)], c = p[static_cast<size_t>(k + 1)], d = p[static_cast<size_t>(std::min(k + 2, last))];
		out.push_back((b * 2.f + (c - a) * t + (a * 2.f - b * 5.f + c * 4.f - d) * (t * t) + (b * 3.f - a - c * 3.f + d) * (t * t * t)) * 0.5f);
	}
	return out;
}

/** What rows of boards are made of. Each row is hidden under its cords except for the heads of the boards, and every row stands a little in front of the foot of the one above. */
struct Lacing
{
	const char* board = "east_lacquer";
	const char* lace = "beni_lace";
	const char* edge = "beni_lace";     // the thick cord down both sides, or null
	const char* trim = "east_gold";     // along the lower edge, or null
	const char* cross = "beni_lace";    // stitches on the last row
	float cord = 1.15f;                 // width of one cord
	float bare = 0.28f;                 // share of a row where the boards show
	float out = 1.15f, in = 0.35f;      // how far head and foot of a row stand off
	bool last = true;                   // the lowest row has no cords but crosses
	bool open = false;                  // pairs of cords with boards between them
};
inline float Girth(const Shell& on, float v, float h0, float h1) { float sum = 0.f; for (int i = 0; i < 12; ++i) { sum += Dist(on.At(v, Lerp(h0, h1, static_cast<float>(i) / 12.f)), on.At(v, Lerp(h0, h1, static_cast<float>(i + 1) / 12.f))); } return sum; }
inline void Laced(Tailor& t, const Shell& on, float v0, float v1, float h0, float h1, int rows, const Lacing& k)
{
	const float step = (v1 - v0) / static_cast<float>(rows); const int cords = std::max(3, static_cast<int>(Girth(on, (v0 + v1) * 0.5f, h0, h1) / k.cord + 0.5f));
	for (int i = 0; i < rows; ++i)
	{
		const float a = v0 + step * static_cast<float>(i); const bool bare = k.last && i == rows - 1;
		const auto lean = [&k](float w) { return Lerp(k.out, k.in, w); };
		Tailor::Patch b; b.fine = true; b.h0 = h0; b.h1 = h1; b.v0 = a; b.v1 = a + step * (bare || k.open ? 1.02f : k.bare + 0.12f); b.rows = bare && t.lod == 0 ? 3 : 2; b.cols = t.lod == 0 ? cords * 2 : t.lod == 1 ? cords : std::max(4, cords / 4); b.thick = 0.55f; const float far = bare || k.open ? 1.f : k.bare + 0.12f;
		b.off = [=](float u, float) { return lean(u * far * (bare ? 0.6f : 1.f)); }; b.dark = [=](float u, float) { return bare ? 1.f : 1.f - 0.45f * u; };
		// The heads of the boards are round, each half over its neighbour.
		const int lod = t.lod; const float v1p = b.v1; b.at = [=](float u, float h) { const float round = lod == 0 && u < 0.01f ? std::fabs(std::sin(h * kPi * static_cast<float>(cords))) * 0.10f - 0.05f : 0.f; return Vec2{Lerp(a, v1p, u) - step * round, Lerp(h0, h1, h)}; };
		t.Lay(k.board, on, b);
		if (!bare)
		{
			Tailor::Patch c; c.fine = true; c.h0 = h0; c.h1 = h1; c.v0 = a + step * k.bare; c.v1 = a + step * 0.995f; c.rows = 2; c.thick = 0.f; c.shade = 225; c.tile = 9.f;
			if (k.open && t.lod < 2)
			{
				// Two cords side by side, and again two.
				const int pairs = std::max(2, cords / 3); const float wide = (h1 - h0) / static_cast<float>(pairs);
				for (int q = 0; q < pairs; ++q) { Tailor::Patch d = c; d.cols = t.lod == 0 ? 4 : 2; d.h0 = h0 + wide * (static_cast<float>(q) + 0.24f); d.h1 = d.h0 + wide * 0.52f; d.v0 = a + step * 0.14f; d.off = [=](float u, float h) { return lean(0.14f + 0.86f * u) + 0.12f + 0.24f * std::fabs(std::sin(h * 2.f * kPi)); }; d.dark = [](float, float h) { return 0.62f + 0.38f * std::fabs(std::sin(h * 2.f * kPi)); }; t.Lay(k.lace, on, d); }
			}
			else if (!k.open)
			{
				const int n = t.lod == 0 ? cords : t.lod == 1 ? std::max(3, cords / 2) : 0; c.cols = n ? n * 2 : b.cols; const float bareShare = k.bare;
				c.off = [=](float u, float h) { const float crest = n ? std::fabs(std::sin(h * kPi * static_cast<float>(n))) : 0.6f; return lean(bareShare + (1.f - bareShare) * u) + 0.06f + 0.30f * crest; };
				c.dark = [=](float u, float h) { const float crest = n ? std::fabs(std::sin(h * kPi * static_cast<float>(n))) : 0.8f; return (0.34f + 0.66f * crest) * (1.f - 0.30f * u); };
				t.Lay(k.lace, on, c);
			}
		}
		else if (k.cross && t.lod == 0)
		{
			const int n = std::max(2, static_cast<int>(static_cast<float>(cords) * k.cord / 2.5f)); const float wide = (h1 - h0) / static_cast<float>(n);
			for (int line = 0; line < 2; ++line) { for (int q = 0; q < n; ++q) { for (const float w : {-1.f, 1.f}) { const float ch = h0 + wide * (static_cast<float>(q) + 0.5f), cv = a + step * (0.34f + 0.34f * static_cast<float>(line)); Tailor::Patch x; x.fine = true; x.rows = 2; x.cols = 1; x.thick = 0.f; x.shade = 235; x.tile = 9.f; x.off = [=](float, float) { return lean(0.3f) + 0.30f; }; x.at = [=](float u, float h) { return Vec2{cv + step * 0.13f * (2.f * u - 1.f), ch + wide * (0.36f * w * (2.f * u - 1.f) + 0.16f * (h - 0.5f))}; }; t.Lay(k.cross, on, x); } } }
		}
	}
	if (k.edge) { for (const float h : {h0, h1}) { t.Trim(k.edge, on, v0, h, v1, h, 0.46f, rows * 3, 0.75f); } }
	if (k.trim) { t.Trim(k.trim, on, v1, h0, v1, h1, 0.34f, 20, k.last ? 0.75f : 0.55f); }
}

/** A lacquered board on a shell with a gilded rim. */
inline Shell Board(Tailor& t, const char* cloth, const char* rim, const Shell& on, float v0, float v1, float h0, float h1, float off, float r = 0.32f, int rows = 4, int cols = 12, float belly = 0.f)
{
	Tailor::Patch p; p.v0 = v0; p.v1 = v1; p.h0 = h0; p.h1 = h1; p.rows = rows; p.cols = cols; p.thick = 0.7f; p.off = [=](float u, float h) { return off + belly * (1.f - (2.f * u - 1.f) * (2.f * u - 1.f)) * (1.f - (2.f * h - 1.f) * (2.f * h - 1.f)); }; const Shell s = t.Lay(cloth, on, p);
	if (rim) { t.Trim(rim, on, v0, h0, v0, h1, r, 20, off); t.Trim(rim, on, v1, h0, v1, h1, r, 20, off); t.Trim(rim, on, v0, h0, v1, h0, r, 12, off); t.Trim(rim, on, v0, h1, v1, h1, r, 12, off); }
	return s;
}
/** A round crest that lies on a shell. */
inline void Crest(Tailor& t, const std::string& cloth, const Shell& on, float v, float h, float r, float off, int petals = 0)
{
	const Vec3 out = on.Out(v, h); Vec3 up = Norm(Vec3(0.f, 0.f, 1.f) - out * out.z, Vec3(0.f, 1.f, 0.f)); const Frame3 f{{up, Cross(out, up), out}, on.At(v, h) + out * off}; const int n = t.lod == 0 ? 20 : 10;
	t.Solid(cloth, f, on.Hang(v, h), [&](Builder& b) { b.Lathe(Mat::Bronze, {}, {{r, -0.3f}, {r, 0.15f}, {r * 0.82f, 0.4f}, {r * 0.78f, 0.15f}, {r * 0.35f, 0.2f}, {r * 0.28f, 0.6f}, {0.f, 0.7f}}, n); });
	for (int i = 0; i < petals && t.lod < 2; ++i) { const float a = 360.f * static_cast<float>(i) / static_cast<float>(petals) * kDeg; const Vec3 w = up * std::cos(a) + Cross(out, up) * std::sin(a); t.Blade(cloth, {f.pos + w * (r * 0.30f) + out * 0.2f, f.pos + w * (r * 0.55f) + out * 0.35f, f.pos + w * (r * 0.78f) + out * 0.2f}, [=](float k) { return r * 0.34f * std::sin((0.15f + 0.85f * k) * kPi * 0.9f); }, out, 0.18f, on.Hang(v, h)); }
}
/** A ring of wire or cord, lying in the plane of the first two axes of a frame. */
inline void Loop(Tailor& t, const std::string& cloth, const Frame3& f, float r, float thick, const Pull& p) { std::vector<Vec3> c; const int n = t.lod == 0 ? 22 : 12; for (int i = 0; i <= n; ++i) { const float a = 2.f * kPi * static_cast<float>(i) / static_cast<float>(n); c.push_back(f.Apply({r * std::cos(a), r * std::sin(a), 0.f})); } t.Horn(cloth, c, thick, thick, p, 6); }
/** What holds a hood at the back: a knot, and where its two ends begin. */
inline void Knot(Tailor& t, const std::string& cloth, const Vec3& at, float size, const Pull& p) { const float k = size; t.Solid(cloth, {{}, at}, p, [&](Builder& b) { const int n = t.lod == 0 ? 10 : 6; b.Ball(Mat::Rope, {}, {1.5f * k, 1.7f * k, 1.5f * k}, n, n - 2); b.Ball(Mat::Rope, {0.1f, -1.9f * k, 0.3f * k}, {1.0f * k, 1.7f * k, 1.1f * k}, n, n - 2, {0.f, 0.f, 20.f}); b.Ball(Mat::Rope, {0.1f, 1.9f * k, 0.3f * k}, {1.0f * k, 1.7f * k, 1.1f * k}, n, n - 2, {0.f, 0.f, -20.f}); }); }
/** A cord with a knot and a tassel, lying still. */
inline void Tassel(Tailor& t, const std::string& cord, const std::string& gold, const Vec3& at, const Vec3& way, float length, float r, const Pull& p)
{
	const Vec3 d = Norm(way); t.Horn(cord, {at, at + d * (length * 0.25f), at + d * (length * 0.5f)}, r * 0.4f, r * 0.4f, p, 6);
	t.Horn(gold, {at + d * (length * 0.48f), at + d * (length * 0.56f)}, r * 0.8f, r * 0.9f, p, 8); t.Horn(cord, {at + d * (length * 0.55f), at + d * (length * 0.75f), at + d * length}, r * 0.75f, r * 1.25f, p, 8);
}
/** The great bow of cord that hangs on the back of a cuirass: two loops, a knot like a cross, two ends. */
inline void Agemaki(Tailor& t, const std::string& cord, const Vec3& at, float size, float r, const Pull& p)
{
	for (const float s : {-1.f, 1.f})
	{
		const auto q = [&](float y, float z, float x = 0.f) { return at + Vec3(-x, s * y * size, z * size); };
		t.Horn(cord, Curve3({q(0.f, 0.f, 0.6f), q(0.45f, 0.30f, 0.9f), q(0.95f, 0.28f, 0.5f), q(1.05f, -0.10f, 0.4f), q(0.60f, -0.22f, 0.8f), q(0.f, 0.f, 1.0f)}, 16), r, r, p, 7);
		t.Horn(cord, Curve3({q(0.05f, 0.f, 0.8f), q(0.22f, -0.6f, 0.6f), q(0.18f, -1.15f, 0.5f)}, 8), r, r, p, 7); Tassel(t, cord, "east_gold", q(0.18f, -1.1f, 0.5f), {0.f, 0.05f * s, -1.f}, size * 1.0f, r * 1.5f, p);
	}
	t.Solid(cord, {{}, at + Vec3(-1.2f, 0.f, 0.f)}, p, [r](Builder& b) { b.Ball(Mat::Rope, {}, {r * 1.4f, r * 2.4f, r * 2.0f}, 10, 8); });
}

/** A hood cut like a real one: it closes round over the skull, falls in behind the neck and opens over the shoulders. Given by half axes at a few heights, before, behind and to the side. */
struct HoodCut
{
	float room = 0.f;                   // more cloth all round
	float tip = 0.f;                    // how far its point falls back behind the head
	float gap = 54.f, chin = 46.f;      // half the opening for the face, at the eyes and at the throat
	float brow = 176.4f;                // where the opening ends
	float spread = 0.f, deep = 0.f;     // how much further its hem reaches, out and down
	float crease = 0.22f;
	static float Knot(int row, int of) { static constexpr float t[14][4] = {{187.5f, 0.2f, 0.2f, 0.2f}, {187.0f, 3.6f, 4.3f, 3.5f}, {185.2f, 7.0f, 8.4f, 6.8f}, {182.6f, 9.3f, 11.2f, 8.8f}, {179.6f, 10.8f, 13.0f, 10.0f}, {176.4f, 11.6f, 13.8f, 10.7f}, {173.0f, 12.0f, 14.0f, 10.9f}, {169.5f, 11.9f, 13.6f, 10.7f}, {166.0f, 11.6f, 12.6f, 10.3f}, {162.6f, 11.3f, 11.3f, 9.9f}, {159.4f, 11.2f, 10.5f, 9.9f}, {156.2f, 11.8f, 10.9f, 11.4f}, {153.2f, 13.2f, 12.8f, 14.2f}, {150.4f, 15.2f, 15.6f, 17.8f}}; return t[row][of]; }
	float Read(float u, int of) const { const float f = Clamp01(u) * 13.f; const int k = std::min(static_cast<int>(f), 12); const float q = f - static_cast<float>(k), a = Knot(std::max(k - 1, 0), of), b = Knot(k, of), c = Knot(k + 1, of), d = Knot(std::min(k + 2, 13), of); return (b * 2.f + (c - a) * q + (a * 2.f - b * 5.f + c * 4.f - d) * (q * q) + (b * 3.f - a - c * 3.f + d) * (q * q * q)) * 0.5f; }
	float Low(float u) const { return Smooth(0.72f, 1.f, u); }
	float Height(float u) const { return Read(u, 0) + room * 0.7f * Smooth(0.4f, 0.f, u) - deep * Low(u); }
	float Gap(float z) const { return Lerp(0.f, Lerp(gap, chin, Smooth(168.f, 158.f, z)), std::sqrt(Smooth(brow + 1.2f, brow - 2.8f, z))); }
	Vec3 Place(float u, float a) const
	{
		const float z = Height(u), more = room * Smooth(0.f, 0.15f, u) + spread * Low(u), c = std::cos(a * kDeg);
		const float r = Oval(a, std::max(0.2f, Read(u, c > 0.f ? 1 : 2) + more), std::max(0.2f, Read(u, 3) + more)) + crease * Smooth(0.15f, 0.5f, u) * (std::sin(z * 1.3f + 1.1f * std::sin(a * kDeg * 1.5f)) + 0.6f * std::sin(z * 2.7f - a * 0.06f)) + (crease + 0.3f * spread) * Low(u) * std::sin(a * kDeg * 9.f);
		Vec3 p = Turned(a, r, z, {4.6f, 0.f, 0.f}); const float w = Hump(std::fabs(a) - 180.f, 34.f) * Hump(z - 177.5f, 5.5f); p.x -= 0.5f * tip * Hump(std::fabs(a) - 180.f, 55.f) * Smooth(153.f, 161.f, z) * Smooth(177.f, 169.f, z); return p + Vec3(-tip, 0.f, -0.95f * tip) * (w * (0.35f + 0.65f * w));
	}
	/** Where on its shell a place is that one knows by height and angle. */
	Vec2 Find(float z, float a) const { float lo = 0.f, hi = 1.f; for (int i = 0; i < 18; ++i) { const float m = (lo + hi) * 0.5f; if (Height(m) > z) { lo = m; } else { hi = m; } } a = std::fmod(a + 720.f, 360.f); const float g = Gap(z); return {lo, Clamp01((a - g) / (360.f - 2.f * g))}; }
};
inline Pull Necked(const Vec3& p) { return Blend(Blend(Skull(), Bone(16), Smooth(165.f, 157.f, p.z)), Bone(1), Smooth(157.f, 149.f, p.z) * 0.85f); }
inline Shell Cloak(Tailor& t, const std::string& cloth, const HoodCut& k)
{
	Tailor::Leaf l; l.rows = 34; l.cols = 64; l.thick = 0.6f; l.at = [k](float u, float h) { const float g = k.Gap(k.Height(u)); return k.Place(u, Lerp(g, 360.f - g, h)); };
	l.out = [](const Vec3& p) { return p - Vec3(4.6f, 0.f, std::min(p.z, 172.f) - 1.f); }; l.hang = [](float, float, const Vec3& p) { return Necked(p); }; l.dark = [](float u, float) { return 0.82f + 0.18f * Smooth(1.f, 0.6f, u); }; return t.Skin(cloth, l);
}
/** A band that is tied round a hood and lies on its cloth: higher over the brow than behind. Its middle, `h` 0.5, is in front. */
inline Shell Headband(Tailor& t, const std::string& cloth, const Shell& on, const HoodCut& k, float front, float back, float wide, float off = 0.35f)
{
	Tailor::Patch p; p.rows = 5; p.cols = 64; p.thick = 0.5f; p.off = [off](float u, float h) { return off + 0.12f * std::sin(u * 11.f + h * 9.f); }; p.at = [=](float u, float h) { const float a = -180.f + 360.f * h, z = Lerp(back, front, 0.5f + 0.5f * std::cos(a * kDeg)) + wide * (0.5f - u); return k.Find(z, a); }; return t.Lay(cloth, on, p);
}
/** A cloth before the face, tight over the nose and loose below the chin. Its sides are tucked in under the hood. */
inline Shell Veiled(Tailor& t, const std::string& cloth, float low = 152.f)
{
	Tailor::Leaf f; f.rows = 20; f.cols = 40; f.thick = 0.5f; const Vec3 at{6.6f, 0.f, 165.f}; const auto top = [](float a) { const float q = std::fabs(a); return 168.6f + 2.1f * Hump(a, 9.f) + 2.6f * Smooth(46.f, 80.f, q); };
	f.at = [=](float u, float h) { const float a = Lerp(-104.f, 104.f, h), z = Lerp(top(a), low, u); float r = Oval(a, 12.0f, 10.2f) + 1.5f * Hump(a, 9.f) * Smooth(163.5f, 167.f, z) - 1.9f * Smooth(60.f, 84.f, std::fabs(a)); r -= 2.2f * Smooth(160.f, 155.f, z) * Smooth(150.f, 155.5f, z); r += 0.3f * Smooth(155.f, 150.f, z); return Turned(a, r + 0.24f * (std::sin(z * 1.35f + 0.9f * std::sin(a * 1.6f * kDeg * 1.5f)) + 0.5f * std::sin(z * 2.9f - a * 0.08f)) * Smooth(170.f, 165.f, z), z, at); };
	f.out = [at](const Vec3& p) { return Flat(p - at); }; f.hang = [](float, float, const Vec3& p) { return Necked(p); }; f.dark = [](float u, float) { return 0.75f + 0.25f * Smooth(0.f, 0.1f, u); }; return t.Skin(cloth, f);
}

// --- Somebody lean ------------------------------------------------------------------------------------------------------
/** His own jacket drawn in: sleeves close to the arm, and less of it round the waist. */
inline void CloseJacket(Tailor& t, const char* body, const char* edge, float grow = 0.15f, float sleeve = 0.64f)
{
	const Limb3 l[2] = {LimbOf(*t.on.ren, -1), LimbOf(*t.on.ren, 1)};
	const auto in = [&l, sleeve](Vec3& p, const Vec3&)
	{
		const Limb3& a = l[p.y < 0.f ? 0 : 1]; const Vec3 d = a.elbow - a.shoulder; const float f = Dot(p - a.shoulder, d) / Dot(d, d); const Vec3 on = a.shoulder + d * f; const float w = Smooth(-0.12f, 0.24f, f) * Smooth(15.5f, 20.5f, std::fabs(p.y));
		const float waist = Smooth(142.f, 122.f, p.z) * (1.f - w); const Vec3 slim{4.f + (p.x - 4.f) * (1.f - 0.06f * waist), p.y * (1.f - 0.10f * waist), p.z}; p = Mix(slim, on + (p - on) * sleeve, w); return true;
	};
	t.Copy(Under::Top, body, grow, in, "ivory"); for (const char* part : {"ink", "rib"}) { t.Copy(Under::Top, edge, grow, in, part); }
}
/** A tube round the upper arm with a radius of its own. */
inline Shell Upper(Tailor& t, int s, const std::string& cloth, float u0, float u1, float r0, float r1, float thick = 0.35f) { return Pauldron(t, s, cloth, u0, u1, 180.f, 0.f, 0.f, 0.f, [=](float u, float, float) { return Lerp(r0, r1, u); }, thick, 9, 26); }
/** Trousers that are close at the thigh and tied below the knee. */
inline float Tights(float z) { return z > 99.f ? 99.f : z > 82.f ? Lerp(12.8f, 19.5f, (z - 82.f) / 17.f) : z > 60.f ? Lerp(10.0f, 12.8f, (z - 60.f) / 22.f) : z > 49.f ? Lerp(6.9f, 10.0f, std::sqrt((z - 49.f) / 11.f)) : Lerp(5.0f, 6.9f, Clamp01((z - 22.f) / 27.f)); }
/** His boots as a shoe with a close shaft, for wrappings to go over. */
inline void Shoes(Tailor& t, const char* hide, const char* sole)
{
	const Limb3 l[2] = {LimbOf(*t.on.ren, -1), LimbOf(*t.on.ren, 1)}; const auto in = [&l](Vec3& p, const Vec3&) { const Limb3& a = l[p.y < 0.f ? 0 : 1]; const Vec3 c = Mix(a.ankle, a.knee, (p.z - a.ankle.z) / (a.knee.z - a.ankle.z)); const float w = Smooth(9.f, 20.f, p.z); p = {c.x + (p.x - c.x) * (1.f - 0.30f * w), c.y + (p.y - c.y) * (1.f - 0.30f * w), p.z}; return true; };
	t.Copy(Under::Boot, hide, 0.05f, in, "blackleather"); t.Copy(Under::Boot, hide, 0.f, in, "ink"); t.Copy(Under::Boot, sole, 0.f, in, "rubber");
}
/** How thick a wrapped shin is, from the knee at 0 to the ankle at 1. */
inline float Shank(float u) { return Lerp(6.3f, 5.1f, Smooth(0.30f, 1.f, u)) + 0.75f * Hump(u - 0.34f, 0.24f) - 0.5f * Smooth(0.2f, 0.f, u); }
inline Shell Shin(Tailor& t, int s, const std::string& cloth, float u0, float u1, float a0, float a1, float lift, const std::function<float(float u, float a)>& more = nullptr, float thick = 0.5f, int rows = 14, int cols = 32) { return Greave(t, s, cloth, u0, u1, a0, a1, 0.f, [=](float u, float a, float) { return Shank(Lerp(u0, u1, u)) + lift + (more ? more(u, a) : 0.f) + 0.5f * Hump(a, 40.f); }, thick, rows, cols); }
/** A plate over the knee that lies close to such trousers. */
inline Shell KneePlate(Tailor& t, int s, const std::string& cloth, float high, float wide, float lift, float point, float thick = 0.5f)
{
	const Limb3 l = LimbOf(*t.on.ren, s); const Vec3 up{0.f, 0.f, 1.f}; Winding w; w.path = Rings(l.knee + up * high, l.knee - up * high, {1.f, 0.f, 0.f}, {0.f, static_cast<float>(s), 0.f}, 0.f, 1.f, 8); w.a0 = -wide; w.a1 = wide; w.cols = 16; w.rows = 9; w.thick = thick;
	w.shape = [=](float u, float a, float) { const float e = 1.f - std::pow(std::fabs(2.f * u - 1.f), 2.2f), f = 1.f - std::pow(std::fabs(a) / wide, 2.5f); return std::min(9.6f, Tights(l.knee.z + high * (1.f - 2.f * u))) + 0.7f + lift * std::min(e, 1.f) * (0.35f + 0.65f * f) + point * e * f * f; }; w.bone = s < 0 ? 25 : 26; return t.Wind(cloth, w);
}
/** A blade in its scabbard: from the mouth to the tip, and the grip on the other side of a guard. */
inline void Sheathed(Tailor& t, const std::string& lacquer, const std::string& metal, const std::string& wrap, const Vec3& mouth, const Vec3& tip, float grip, float r, const Pull& p, bool square)
{
	const Vec3 d = Norm(mouth - tip), x = Norm(Cross(d, Vec3(1.f, 0.f, 0.f))), y = Cross(d, x); t.Horn(lacquer, {tip, tip + d * 1.0f, Mix(tip, mouth, 0.5f) + y * 0.0f, mouth}, r * 0.92f, r, p, 10); t.Horn(metal, {tip - d * 0.4f, tip + d * 2.6f}, r * 1.0f, r * 1.1f, p, 10); t.Horn(metal, {mouth - d * 1.6f, mouth}, r * 1.12f, r * 1.12f, p, 10);
	t.Solid(metal, {{x, y, d}, mouth + d * 0.5f}, p, [=](Builder& k) { if (square) { k.Bevel(Mat::Bronze, {}, {r * 2.3f, r * 2.1f, 0.35f}, {}, 0.3f); } else { k.Lathe(Mat::Bronze, {0.f, 0.f, -0.35f}, {{r * 2.3f, 0.f}, {r * 2.3f, 0.7f}, {0.f, 0.7f}}, 18); } });
	const int turns = 7; for (int i = 0; i < turns; ++i) { const float a = static_cast<float>(i) / static_cast<float>(turns), b = static_cast<float>(i + 1) / static_cast<float>(turns); t.Horn(wrap, {mouth + d * (1.f + grip * a), mouth + d * (1.f + grip * (a + b) * 0.5f), mouth + d * (1.f + grip * b)}, r * (i % 2 ? 0.86f : 0.98f), r * (i % 2 ? 0.98f : 0.86f), p, 8); } t.Horn(metal, {mouth + d * (1.f + grip), mouth + d * (2.4f + grip)}, r * 1.05f, r * 0.9f, p, 8);
}
/** A scarf wound twice round the neck. */
inline Shell Muffler(Tailor& t, const std::string& cloth, float size)
{
	Winding n; n.path = Level(162.f, 149.5f, 14, 4.2f); n.over = OverFace | OverTorso; n.cols = 52; n.rows = 22; n.base = 11.5f; n.lift = 1.0f; n.thick = 0.5f; n.follow = OverTorso | OverFace;
	n.shape = [size](float u, float a, float r) { const float w = u * 2.0f + 0.10f * std::sin(a * kDeg + 0.8f), f = w - std::floor(w); return std::min(std::max(r, 12.6f), 14.2f) + size * std::sin(Clamp01(f) * kPi) + 1.5f * u - 2.4f * Smooth(0.12f, 0.f, u) + 0.35f * std::sin(a * kDeg * 7.f + u * 9.f); };
	const Measures& ms = t.on; n.hang = [&ms](const Vec3& p, const Pull&) { return Blend(ms.Near(p, OverTorso), Bone(16), 0.6f * Smooth(151.f, 160.f, p.z)); }; return t.Wind(cloth, n);
}

/** A kabuto is built around this: the middle of its bowl, and half its length, width and height. */
struct Kabuto { Vec3 at{4.4f, 0.f, 173.4f}; Vec3 half{14.9f, 13.5f, 14.4f}; int ribs = 24; float rib = 0.42f; float low = 3.f; };
inline Vec3 BowlAt(const Kabuto& k, float l, float a, float off = 0.f) { const float c = std::cos(l * kDeg), e = 0.94f; const Vec3 d{std::pow(c, e) * std::cos(a * kDeg), std::pow(c, e) * std::sin(a * kDeg), std::sin(l * kDeg)}; const Vec3 p{d.x * k.half.x, d.y * k.half.y, d.z * k.half.z}; return k.at + p + Norm(p) * off; }
inline Shell Bowl(Tailor& t, const std::string& cloth, const Kabuto& k)
{
	Tailor::Leaf b; b.fine = true; b.closed = true; b.rows = t.lod == 0 ? 13 : t.lod == 1 ? 8 : 5; b.cols = t.lod == 0 ? k.ribs * 6 : t.lod == 1 ? k.ribs * 2 : 14; b.thick = 0.8f; const int lod = t.lod;
	const auto crest = [lod, k](float h) { return lod < 2 ? std::pow(std::fabs(std::cos(h * kPi * static_cast<float>(k.ribs))), 5.f) : 0.f; };
	b.at = [=](float u, float h) { const float l = Lerp(k.low, 86.f, u); return BowlAt(k, l, 360.f * h, k.rib * crest(h) * Smooth(1.f, 0.80f, u)); }; b.out = [k](const Vec3& p) { return p - k.at; }; b.hang = [](float, float, const Vec3&) { return Skull(); }; b.dark = [=](float u, float h) { return 0.72f + 0.28f * std::max(crest(h), u); };
	return t.Skin(cloth, b);
}
/** The gilded ring with its flower on top of the bowl. */
inline void Tehen(Tailor& t, const std::string& gold, const Kabuto& k, float r) { const int n = t.lod == 0 ? 16 : 8; t.Solid(gold, {{}, {k.at.x, 0.f, k.at.z + k.half.z - 0.5f}}, Skull(), [&](Builder& b) { b.Lathe(Mat::Bronze, {}, {{r, -0.4f}, {r * 0.96f, 0.5f}, {r * 0.66f, 0.7f}, {r * 0.60f, 1.5f}, {r * 0.40f, 1.7f}, {r * 0.44f, 2.3f}, {r * 0.20f, 2.3f}, {r * 0.16f, 1.2f}, {0.f, 1.1f}}, n); }); }
/** The peak over the brow. */
inline Shell Peak(Tailor& t, const std::string& cloth, const char* rim, const Kabuto& k, float reach, float wide = 74.f, float drop = 2.2f)
{
	Tailor::Leaf v; v.rows = 5; v.cols = 28; v.thick = 0.7f; v.at = [=](float u, float h) { const float a = Lerp(-wide, wide, h), q = a / wide, e = std::sqrt(std::max(0.f, 1.f - q * q)); const Vec3 p = BowlAt(k, k.low + 4.f, a, 0.4f), d = Norm(Flat(p - k.at)); return p + d * (reach * u * (0.25f + 0.75f * e)) + Vec3(0.f, 0.f, -drop * u * u - 2.4f * q * q * u); };
	v.out = [](const Vec3&) { return Vec3(0.25f, 0.f, 1.f); }; v.hang = [](float, float, const Vec3&) { return Skull(); }; const Shell s = t.Skin(cloth, v); if (rim) { t.Trim(rim, s, 1.f, 0.f, 1.f, 1.f, 0.36f, 32); } return s;
}
/** The guard for the neck: a cone that opens toward the shoulders, drawn only as a measure for its rows. */
inline Shell Neckguard(const Tailor& t, const Kabuto& k, float gap, float low, float flare, float side = 0.f)
{
	Tailor ghost(t.on, 0); Tailor::Leaf n; n.rows = 12; n.cols = 60; n.fine = true;
	n.at = [=](float u, float h) { const float a = Lerp(gap, 360.f - gap, h), z = Lerp(k.at.z + 2.6f, low, u), f = flare * (0.55f * u + 0.45f * u * u), s = std::fabs(std::sin(a * kDeg)); return Turned(a, Oval(a, k.half.x + 0.5f + f, k.half.y + 0.5f + f * (1.f + side * s)), z + 2.6f * u * Hump(std::min(a, 360.f - a) - gap, 20.f), k.at); };
	n.out = [k](const Vec3& p) { return Flat(p - k.at) + Vec3(0.f, 0.f, 3.f); }; n.hang = [](float, float, const Vec3& p) { return Blend(Blend(Skull(), Bone(16), 0.45f * Smooth(164.f, 155.f, p.z)), Bone(1), 0.25f * Smooth(160.f, 152.f, p.z)); };
	return ghost.Skin("ghost", n);
}
/** The wings at both ends of the neck guard, turned back beside the face. Returns the board on one side. */
inline Shell Wing(Tailor& t, const std::string& cloth, const char* rim, const Kabuto& k, float s, float gap, float wide, float high)
{
	Tailor::Leaf w; w.rows = 5; w.cols = 9; w.thick = 0.7f; const Vec3 from = Turned(s * gap, Oval(gap, k.half.x + 0.9f, k.half.y + 0.9f), k.at.z + 2.8f, k.at);
	w.at = [=](float u, float h) { const float e = Hump(h - 0.62f, 0.55f); return from + Vec3(3.4f * std::sin(h * kPi * 0.95f) - 2.4f * h, s * wide * h, 1.6f * h - high * u * (0.82f + 0.18f * e) - 1.0f * h * u); };
	w.out = [](const Vec3&) { return Vec3(1.f, 0.f, 0.2f); }; w.hang = [](float, float, const Vec3&) { return Skull(); }; const Shell o = t.Skin(cloth, w); if (rim) { for (const float u : {0.f, 1.f}) { t.Trim(rim, o, u, 0.f, u, 1.f, 0.34f, 10); } t.Trim(rim, o, 0.f, 1.f, 1.f, 1.f, 0.34f, 8); } return o;
}
/** A half mask, from under the eyes to below the chin: nose, cheeks, and a mouth that bares its teeth. */
struct HalfMask { float snarl = 1.f; float nose = 2.4f; float cheek = 1.0f; bool teeth = true; const char* dark = "east_lacquer"; const char* bite = "east_gold"; };
inline Shell Menpo(Tailor& t, const std::string& cloth, const char* rim, const HalfMask& k)
{
	const Vec3 at{6.6f, 0.f, 165.f}; Tailor::Leaf m; m.rows = 24; m.cols = 48; m.thick = 0.5f;
	// Its upper edge runs under the eyes, over the nose, and climbs to the ears.
	const auto top = [](float a) { const float q = std::fabs(a); return 168.4f + 2.5f * Hump(a, 8.5f) + 4.0f * Smooth(44.f, 74.f, q); };
	m.at = [=](float u, float h)
	{
		const float a = Lerp(-92.f, 92.f, h), q = std::fabs(a), z = Lerp(top(a), 154.6f, u); float r = Oval(a, 12.2f, 9.9f);
		r -= 3.2f * Smooth(159.f, 153.5f, z) * std::cos(a * kDeg * 0.8f); r += 0.9f * Hump(z - 157.9f, 1.5f) * Hump(a, 16.f);
		r += k.nose * Hump(a, 7.5f + 3.f * Smooth(170.f, 166.5f, z)) * Smooth(164.6f, 166.6f, z) * (1.f - 0.55f * Smooth(167.f, 171.5f, z));
		r += k.cheek * Hump(q - 34.f, 12.f) * Hump(z - 165.8f, 2.2f); r -= 0.7f * Hump(q - 21.f - 1.8f * (166.f - z), 4.5f) * Hump(z - 164.f, 3.4f);
		// Folds that run from the nose around the mouth, one behind the other.
		r += 0.34f * k.snarl * std::sin((q - 30.f) * 0.42f + (z - 162.f) * 0.75f) * Smooth(20.f, 32.f, q) * Smooth(66.f, 48.f, q) * Smooth(169.f, 166.f, z) * Smooth(156.f, 158.5f, z);
		const float w = Clamp01(1.f - std::pow(q / 31.f, 2.f)), mid = 161.6f + 1.3f * k.snarl * (q / 31.f) * (q / 31.f); r += 0.75f * (Hump(z - mid - 1.9f, 0.75f) + Hump(z - mid + 1.9f, 0.75f)) * std::sqrt(w); r -= 1.5f * Hump(z - mid, 1.25f) * std::sqrt(w);
		return Turned(a, r, z, at);
	};
	m.dark = [=](float u, float h) { const float a = Lerp(-92.f, 92.f, h), q = std::fabs(a), z = Lerp(top(a), 154.6f, u); return 1.f - 0.7f * Hump(z - 161.7f, 1.3f) * (q < 31.f ? 1.f : 0.f); };
	m.out = [at](const Vec3& p) { return Flat(p - at); }; m.hang = [](float, float, const Vec3&) { return Skull(); }; const Shell s = t.Skin(cloth, m);
	if (k.teeth)
	{
		// The mouth is open. What is in it is dark, and in front of that stand the teeth.
		Tailor::Leaf d; d.rows = 2; d.cols = 12; d.thick = 0.f; d.at = [=](float u, float h) { const float a = Lerp(-27.f, 27.f, h); return Turned(a, Oval(a, 11.6f, 9.5f), 161.6f + 1.3f * k.snarl * (a / 31.f) * (a / 31.f) + Lerp(1.5f, -1.5f, u) * std::sqrt(Clamp01(1.05f - a * a / 729.f)), at); }; d.out = m.out; d.hang = m.hang; t.Skin(k.dark, d);
		for (int row = 0; row < 2 && t.lod < 2; ++row) { for (int i = -4; i <= 4; ++i) { const float a = 5.6f * static_cast<float>(i), z = 161.6f + 1.3f * k.snarl * (a / 31.f) * (a / 31.f) + (row ? -0.75f : 0.75f); const Vec3 p = Turned(a, Oval(a, 12.0f, 9.9f), z, at), o = Norm(Flat(p - at)); const float long_ = std::abs(i) == 3 ? 1.1f : 0.62f; t.Solid(k.bite, {{o, {-o.y, o.x, 0.f}, {0.f, 0.f, 1.f}}, p}, Skull(), [=](Builder& b) { b.Bevel(Mat::Bronze, {0.f, 0.f, row ? 0.f : -0.1f}, {0.25f, 0.46f, long_}, {}, 0.16f); }); } }
	}
	if (rim) { t.Trim(rim, s, 0.f, 0.f, 0.f, 1.f, 0.24f, 48); t.Trim(rim, s, 1.f, 0.f, 1.f, 1.f, 0.28f, 32); }
	return s;
}
/** Hair on a mask: from under the nose outward, or from the chin. */
inline void Whiskers(Tailor& t, const std::string& hair, float length, int count, float droop)
{
	for (const float s : {-1.f, 1.f}) { for (int i = 0; i < count; ++i) { const float f = static_cast<float>(i) / static_cast<float>(std::max(1, count - 1)), a = s * (4.f + 17.f * f); const Vec3 p = Turned(a, Oval(a, 12.9f, 10.6f), 164.3f - 0.5f * f, {6.6f, 0.f, 0.f}); t.Grow(hair, {p, {0.35f - 0.35f * f, s * (0.55f + 0.7f * f), -droop * (1.f - 0.45f * f)}, {1.f, s * 0.4f, 0.5f}, length * (0.75f + 0.25f * f), 1.5f, 42.f, 0.22f, 0.3f, 0.f, 6, Skull(), 215}); } }
}
/** The rows that hang from the mask over the throat, drawn only as a measure. */
inline Shell Throat(const Tailor& t, float low, float wide = 78.f, float reach = 15.6f)
{
	Tailor ghost(t.on, 0); Tailor::Leaf n; n.rows = 8; n.cols = 30; n.fine = true; const Vec3 at{6.6f, 0.f, 160.f};
	n.at = [=](float u, float h) { const float a = Lerp(-wide, wide, h); return Turned(a, Oval(a, Lerp(11.4f, reach, std::pow(u, 0.7f)), Lerp(10.6f, reach + 1.5f, std::pow(u, 0.7f))), Lerp(158.6f, low + 3.f * (1.f - std::cos(a * kDeg)), u), at); };
	n.out = [at](const Vec3& p) { return Flat(p - at); }; n.hang = [](float, float, const Vec3& p) { return Blend(Skull(), Bone(16), 0.5f * Smooth(158.f, 149.f, p.z)); };
	return ghost.Skin("ghost", n);
}

/** What goes around the trunk, drawn only as a measure: a turn and a half, so that a row may begin anywhere. `h` of an angle with Round(), `v` of a height with its two ends. */
inline float Round(float a) { return (a + 90.f) / 540.f; }
inline Shell Trunk(const Tailor& t, float z0, float z1, float lift, const std::function<float(float u, float a, float r)>& shape, uint32_t over = OverTorso)
{
	Tailor ghost(t.on, 0); Winding w; w.path = Level(z0, z1, 18); w.over = over; w.a0 = -90.f; w.a1 = 450.f; w.cols = 108; w.rows = 18; w.lift = lift; w.shape = shape; w.thick = 0.f; return ghost.Wind("ghost", w);
}
/** A great shoulder guard, drawn only as a measure: a board, a little bent, that hangs beside the arm. */
inline Shell Sode(const Tailor& t, int s, float u0, float u1, float out, float wide, float turn = 0.f, float flare = 1.5f)
{
	Tailor ghost(t.on, 0); const Limb3 l = LimbOf(*t.on.ren, s); const float e = static_cast<float>(s); const Vec3 down = l.elbow - l.shoulder, side = Norm(Vec3(0.f, e, 0.f) - Norm(down) * Dot(Vec3(0.f, e, 0.f), Norm(down))), front = Norm(Cross(side, Norm(down))) * e;
	Tailor::Leaf n; n.rows = 10; n.cols = 20; n.fine = true;
	n.at = [=](float u, float h) { const float q = 2.f * h - 1.f; const Vec3 fwd = front.x > 0.f ? front : front * -1.f; return l.shoulder + down * Lerp(u0, u1, u) + side * (out + flare * u - 3.6f * q * q) + fwd * (q * wide * (1.f + 0.05f * u) + turn); };
	n.out = [side](const Vec3&) { return side; }; n.hang = [s](float u, float, const Vec3&) { return Blend(Bone(s < 0 ? 17 : 18), Bone(s < 0 ? 3 : 6), 0.35f + 0.45f * u); };
	return ghost.Skin("ghost", n);
}
/** One plate of a skirt, drawn only as a measure. */
inline Shell Tasset(const Tailor& t, int s, float z0, float z1, float a0, float a1, float lift, float flare) { Tailor ghost(t.on, 0); return Skirt(ghost, s, "ghost", z0, [z1](float) { return z1; }, a0, a1, lift, flare, 0, 0.f, 0.f, 12, 16); }

/** Cloth wound around a limb: a tube with the edges of its turns. */
inline float Wrapped(float u, float a, float turns, float deep) { const float w = u * turns + a / 360.f; return deep * (w - std::floor(w)); }
/** Cloth wound tightly round a limb, the edge of each turn over the last. */
inline Shell Bound(Tailor& t, int s, const char* cloth, bool arm, float u0, float u1, float turns, float lift, float deep = 0.55f)
{
	const auto wound = [=](float u, float a, float r) { return r + Wrapped(u, a * (s < 0 ? -1.f : 1.f), turns, deep); };
	if (arm) { return Bracer(t, s, cloth, u0, u1, lift, wound, 0.35f, t.lod == 0 ? 40 : 14); } return Greave(t, s, cloth, u0, u1, -180.f, 180.f, lift, wound, 0.35f, t.lod == 0 ? 44 : 14);
}
/** Cords that cross on a shell, as they hold a greave or a sandal. */
inline void Ties(Tailor& t, const std::string& cord, const Shell& on, std::initializer_list<float> at, float r, float off = 0.15f) { for (const float v : at) { t.Trim(cord, on, v, 0.f, v, 1.f, r, 30, off); } }
/** The back of the hand, from the wrist to the knuckles. */
inline Shell HandBack(Tailor& t, int s, const std::string& cloth, float u1, float wide, float lift, float thick = 0.5f)
{
	Winding w; w.path = ForeRings(t, s, 0.96f, u1, 8); w.over = OverHand; w.side = s; w.a0 = -wide; w.a1 = wide; w.cols = 14; w.rows = 7; w.lift = lift; w.thick = thick; w.base = 2.2f; w.bone = s < 0 ? 5 : 8; w.hang = [s](const Vec3& p, const Pull& own) { const float x = (p.x - 20.f) / 6.f; return Blend(Bone(s < 0 ? 21 : 22), own, Clamp01(x)); }; return t.Wind(cloth, w);
}
/** Cords of a straw sandal over the foot. */
inline Shell Instep(const Tailor& t, int s, float lift)
{
	Tailor ghost(t.on, 0); const Limb3 l = LimbOf(*t.on.ren, s); const float e = static_cast<float>(s); const Pull foot = Bone(s < 0 ? 11 : 14); Winding f; f.path = Rings({l.ankle.x + 2.f, l.ankle.y + e * 0.2f, 6.f}, {l.ankle.x + 19.f, l.ankle.y + e * 1.8f, 3.4f}, {0.f, 0.f, 1.f}, {0.f, 1.f, 0.f}, 0.f, 1.f, 10); f.over = OverBoot; f.side = s; f.a0 = -104.f; f.a1 = 104.f; f.cols = 24; f.rows = 12; f.lift = lift; f.base = 3.f; f.thick = 0.f; f.hang = [foot](const Vec3&, const Pull&) { return foot; }; return ghost.Wind("ghost", f);
}
inline void Waraji(Tailor& t, int s, const std::string& cord, float r = 0.5f) { const Shell f = Instep(t, s, 0.25f); t.Trim(cord, f, 0.86f, 0.5f, 0.42f, 0.02f, r, 12, 0.1f); t.Trim(cord, f, 0.86f, 0.5f, 0.42f, 0.98f, r, 12, 0.1f); t.Trim(cord, f, 0.30f, 0.02f, 0.30f, 0.98f, r, 16, 0.1f); t.Trim(cord, f, 0.10f, 0.02f, 0.10f, 0.98f, r, 16, 0.1f); }

/** A picture sewn or painted on a shell, given in centimetres to the right and up from its middle. */
inline void Inlay(Tailor& t, const std::string& cloth, const Shell& on, float v, float h, float off, int rows, int cols, const std::function<Vec2(float u, float w)>& draw, float thick = 0.f)
{
	const Vec3 dv = (on.At(v + 0.03f, h) - on.At(v - 0.03f, h)) * (1.f / 0.06f), dh = (on.At(v, h + 0.02f) - on.At(v, h - 0.02f)) * (1.f / 0.04f), right = Norm(Cross(Vec3(0.f, 0.f, 1.f), on.Out(v, h)));
	const float kv = dv.z < 0.f ? -1.f / Len(dv) : 1.f / Len(dv), kh = (Dot(dh, right) < 0.f ? -1.f : 1.f) / Len(dh);
	Tailor::Patch p; p.rows = rows; p.cols = cols; p.thick = thick; p.shade = 225; p.off = [off](float, float) { return off; }; p.at = [=](float u, float w) { const Vec2 q = draw(u, w); return Vec2{v + q.y * kv, h + q.x * kh}; }; t.Lay(cloth, on, p);
}
inline void Moon(Tailor& t, const std::string& cloth, const Shell& on, float v, float h, float off, float r, float thin, float turn) { Inlay(t, cloth, on, v, h, off, 3, 40, [=](float u, float w) { const float a = (turn + 360.f * w) * kDeg, b = turn * kDeg; const Vec2 o{r * std::cos(a), r * std::sin(a)}; const float in = r * (1.f - thin); const Vec2 i{(r - in) * 0.92f * std::cos(b) + in * std::cos(a), (r - in) * 0.92f * std::sin(b) + in * std::sin(a)}; return Vec2{Lerp(o.x, i.x, u), Lerp(o.y, i.y, u)}; }); }
inline void Hoop(Tailor& t, const std::string& cloth, const Shell& on, float v, float h, float off, float r, float wide, float a0 = 0.f, float a1 = 360.f) { Inlay(t, cloth, on, v, h, off, 2, 40, [=](float u, float w) { const float a = Lerp(a0, a1, w) * kDeg, k = r - wide * u; return Vec2{k * std::cos(a), k * std::sin(a)}; }); }

/** A sleeve that is wide at its mouth and hangs from the fore arm like a bag. `drop` is how far it hangs, `u1` how far down the fore arm it goes. */
inline Shell WideSleeve(Tailor& t, int s, const std::string& cloth, const char* hem, float u1, float drop, float room = 1.2f)
{
	const Limb3 l = LimbOf(*t.on.ren, s); const float e = static_cast<float>(s); const Measures& m = t.on;
	Tailor::Leaf w; w.rows = 18; w.cols = 30; w.closed = true; w.thick = 0.4f; const Vec3 far = Mix(l.elbow, l.wrist, u1);
	const auto mid = [=](float u) { const float k = u * 1.6f; return k < 1.f ? Mix(l.shoulder + Vec3(0.f, -4.5f * e, -0.8f), l.elbow, k) : Mix(l.elbow, far, (k - 1.f) / 0.6f); };
	w.at = [=](float u, float h)
	{
		const Vec3 go = Norm(mid(std::min(u + 0.12f, 1.f)) - mid(std::max(u - 0.12f, 0.f))), side = Norm(Vec3(1.f, 0.f, 0.f) - go * go.x + Vec3(0.f, -0.5f * e, 0.f) * Smooth(0.5f, 0.9f, u)), x = Norm(side - go * Dot(side, go)), up = Norm(Cross(go, x)) * (Cross(go, x).z < 0.f ? -1.f : 1.f);
		const float a = 2.f * kPi * h, c = std::cos(a), q = std::sin(a), r = Lerp(8.9f, 6.6f, Smooth(0.1f, 0.55f, u)) + room + (0.3f + 2.4f * std::max(0.f, q)) * Hump(u - 0.60f, 0.14f) - (3.0f + room) * Smooth(0.16f, 0.f, u);
		// The lower half of each ring is pulled down by its weight.
		const float down = Smooth(0.15f, -1.f, c) * drop * Smooth(0.25f, 1.f, u), crease = 0.55f * std::sin(h * 2.f * kPi * 6.f + u * 4.f) * Smooth(0.1f, 0.8f, u); return mid(u) + up * (c * (r + crease)) + x * (q * (r + crease) * (1.f - 0.25f * Smooth(0.f, drop + 0.1f, down))) - Vec3(0.f, 0.f, down);
	};
	w.out = [=](const Vec3& p) { float best = 1e9f; Vec3 at; for (int i = 0; i <= 10; ++i) { const Vec3 c = mid(static_cast<float>(i) * 0.1f); const float d = Dist(c, p); if (d < best) { best = d; at = c; } } return p - at; };
	w.hang = [&m, s](float u, float, const Vec3& p) { return Blend(Blend(m.Near(p, OverSleeve | OverTorso, s), Bone(s < 0 ? 19 : 20), Smooth(0.38f, 0.62f, u)), Bone(s < 0 ? 4 : 7), Smooth(0.62f, 0.85f, u) * 0.85f); }; w.dark = [](float, float h) { return 0.8f + 0.2f * std::fabs(std::cos(h * kPi)); };
	const Shell o = t.Skin(cloth, w); if (hem) { t.Trim(hem, o, 0.995f, 0.f, 0.995f, 1.f, 0.45f, 36); } return o;
}
/** The body of a coat that is open in front: over the shoulders and down to the hips. Its skirts are a matter for Drape.cpp. */
struct Coat { Shell yoke, body; };
inline Coat Over(Tailor& t, const std::string& cloth, const char* hem, float gap, float low, float lift, float flare, int folds = 9, float deep = 0.5f, float hip = 4.5f, float waist = 0.80f)
{
	Coat o; o.yoke = Mantle(t, cloth, 157.5f, [](float a) { return 145.f - 2.5f * std::fabs(std::sin(a * kDeg)); }, gap * 0.85f, 360.f - gap * 0.85f, lift, 0.9f, 0, 0.f, OverTorso | OverSleeve, 0.5f, 10, 60);
	Winding w; w.path = Level(150.f, low, 20); w.over = OverTorso | OverSash; w.a0 = gap; w.a1 = 360.f - gap; w.cols = 72; w.rows = 22; w.lift = lift; w.thick = 0.5f; w.follow = OverTorso | OverSash; w.shape = [=](float u, float a, float r) { return std::max(r, 12.f) + flare * u * u + hip * Smooth(waist, 1.f, u) * (0.62f + 0.38f * std::fabs(std::sin(a * kDeg))) + deep * (0.15f + 0.85f * u) * std::cos(a * kDeg * static_cast<float>(folds)); }; o.body = t.Wind(cloth, w);
	if (hem) { for (const float h : {0.f, 1.f}) { t.Trim(hem, o.body, 0.f, h, 1.f, h, 0.6f, 24, 0.1f); t.Trim(hem, o.yoke, 0.f, h, 1.f, h, 0.6f, 12, 0.1f); } }
	return o;
}
/** Beads on a line, the line given as places. */
inline void Beads(Tailor& t, const std::string& cloth, const std::function<std::pair<Vec3, Pull>(float k)>& line, int count, const std::function<float(int)>& size) { const int n = t.lod == 0 ? 12 : t.lod == 1 ? 7 : 5; for (int i = 0; i < count; ++i) { const std::pair<Vec3, Pull> p = line((static_cast<float>(i) + 0.5f) / static_cast<float>(count)); const float r = size(i); t.Solid(cloth, {{}, p.first}, p.second, [&](Builder& b) { b.Ball(Mat::Rope, {}, {r, r, r}, n, std::max(3, n / 2 + 1)); }); } }
/** Tufts of fur or hair in rows over a shell. */
inline void Fur(Tailor& t, const std::string& fur, const Shell& on, float v0, float v1, int rows, float h0, float h1, int count, float length, float width, float lean, float wild = 1.f) { Rows(t, fur, on, v0, v1, rows, h0, h1, count, {{}, {}, {}, length, width, 26.f, 0.24f, 0.3f, 0.f, 5, {}, 205}, lean, [wild](Frond& f, int row, float h) { const float q = std::sin(h * 91.f + static_cast<float>(row) * 2.7f), p = std::cos(h * 57.f - static_cast<float>(row) * 1.9f); f.length *= 1.f + 0.22f * q * wild; f.along = Norm(f.along + Cross(f.along, f.out) * (0.30f * p * wild)); f.shade = static_cast<uint8_t>(190.f + 40.f * q); }); }
} // namespace ab
