#include "Sculpt.h"
#include "Carpentry.h"
#include "ab/World.h"
#include <functional>

// The building kit. Origins sit on the ground at the centre of each piece, fronts face +X, and
// foundations reach below the origin so a piece can stand on a slope.
namespace ab
{
namespace
{
using B = Builder;
constexpr float kDeep = 420.f;

/** Stacked bracket arms that carry the eaves, growing outwards from the head of a post. */
void Bracket(B& b, const Vec3& at, const Vec3& out, float r)
{
	const Vec3 side(-out.y, out.x, 0.f);
	const auto Block = [&](const Vec3& c, float along, float across, float up) { const Vec3 h(std::fabs(out.x) * along + std::fabs(side.x) * across, std::fabs(out.y) * along + std::fabs(side.y) * across, up); b.Bevel(Mat::WoodDark, c, h, {}, 0.8f); };
	Block(at - Vec3(0.f, 0.f, 25.f), r * 0.95f, r * 0.95f, 5.f);
	for (int i = 0; i < 3; ++i)
	{
		const float reach = 14.f + 13.f * static_cast<float>(i), z = -16.f + 11.f * static_cast<float>(i);
		Block(at + out * (reach * 0.5f) + Vec3(0.f, 0.f, z), reach * 0.5f + r * 0.6f, 3.6f, 4.2f);
		Block(at + out * reach + Vec3(0.f, 0.f, z + 1.f), 3.6f, 13.f + 7.f * static_cast<float>(i), 3.8f);
		for (const float s : {-1.f, 0.f, 1.f}) { Block(at + out * reach + side * (s * (11.f + 7.f * static_cast<float>(i))) + Vec3(0.f, 0.f, z + 6.6f), 4.4f, 4.4f, 2.8f); }
	}
}

void Posts(B& b, float hx, float hy, float z0, float z1, int nx, int ny, float r = 11.f)
{
	if (b.fine)
	{
		const auto Post = [&](float x, float y, const Vec3& out)
		{
			b.Bevel(Mat::WoodDark, {x, y, (z0 + z1) * 0.5f}, {r, r, (z1 - z0) * 0.5f}, {}, 2.f);
			b.Bevel(Mat::Stone, {x, y, z0 + 5.f}, {r + 5.f, r + 5.f, 8.f}, {}, 2.4f);
			if (out.x != 0.f) { Bracket(b, {x + out.x * r, y, z1 - 2.f}, {out.x, 0.f, 0.f}, r); }
			if (out.y != 0.f) { Bracket(b, {x, y + out.y * r, z1 - 2.f}, {0.f, out.y, 0.f}, r); }
		};
		for (int i = 0; i <= nx; ++i) { for (const float s : {-1.f, 1.f}) { Post(Lerp(-hx, hx, static_cast<float>(i) / static_cast<float>(nx)), s * hy, {i == 0 ? -1.f : i == nx ? 1.f : 0.f, s, 0.f}); } }
		for (int i = 1; i < ny; ++i) { for (const float s : {-1.f, 1.f}) { Post(s * hx, Lerp(-hy, hy, static_cast<float>(i) / static_cast<float>(ny)), {s, 0.f, 0.f}); } }
		return;
	}
	for (int i = 0; i <= nx; ++i)
	{
		const float x = Lerp(-hx, hx, static_cast<float>(i) / static_cast<float>(nx));
		for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {x, s * hy, (z0 + z1) * 0.5f}, {r, r, (z1 - z0) * 0.5f}, {}, false); }
	}
	for (int i = 1; i < ny; ++i)
	{
		const float y = Lerp(-hy, hy, static_cast<float>(i) / static_cast<float>(ny));
		for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {s * hx, y, (z0 + z1) * 0.5f}, {r, r, (z1 - z0) * 0.5f}, {}, false); }
	}
}

float Dice(const Vec3& c, uint32_t seed) { return Hash2(static_cast<int>(c.x * 0.9f + c.z * 3.1f), static_cast<int>(c.y * 1.1f - c.z), seed); }

/** Paper behind a carved lattice, in a deep frame. Some upper windows have their shutters open. */
void FineWindow(B& b, const Vec3& c, const Vec3& out, float w, float h, bool lit)
{
	const bool fx = std::fabs(out.x) > 0.5f;
	const auto H = [fx](float along, float up, float deep) { return fx ? Vec3(deep, along, up) : Vec3(along, deep, up); };
	const auto P = [fx](float along, float up) { return fx ? Vec3(0.f, along, up) : Vec3(along, 0.f, up); };
	const bool glow = lit && Dice(c, 3u) < 0.45f;
	b.Bevel(glow ? Mat::PaperLit : Mat::PaperDim, c + out * 1.5f, H(w, h, 1.f), {}, 0.1f);
	const Mat wood = Dice(c, 4u) < 0.35f ? Mat::WoodRed : Mat::WoodDark;
	for (const float s : {-1.f, 1.f})
	{
		b.Bevel(Mat::WoodDark, c + out * 5.f + P(s * (w + 3.f), 0.f), H(4.2f, h + 6.f, 7.f), {}, 0.9f);
		b.Bevel(Mat::WoodDark, c + out * (s < 0.f ? 7.5f : 5.5f) + P(0.f, s * (h + 3.f)), H(w + (s < 0.f ? 14.f : 9.f), 4.2f, s < 0.f ? 9.5f : 7.5f), {}, 0.9f);
		b.Bevel(wood, c + out * 5.f + P(s * (w - 2.6f), 0.f), H(2.4f, h, 2.6f), {}, 0.4f);
		b.Bevel(wood, c + out * 5.f + P(0.f, s * (h - 2.6f)), H(w, 2.4f, 2.6f), {}, 0.4f);
	}
	const auto Bar = [&](float x0, float x1, float z0, float z1, float t) { b.Bevel(wood, c + out * 4.4f + P((x0 + x1) * 0.5f, (z0 + z1) * 0.5f), H(std::max((x1 - x0) * 0.5f, t), std::max((z1 - z0) * 0.5f, t), 1.5f), {}, 0.25f); };
	const int leaves = std::max(1, static_cast<int>(w / 44.f + 0.5f));
	for (int l = 1; l < leaves; ++l) { const float x = Lerp(-w, w, static_cast<float>(l) / static_cast<float>(leaves)); Bar(x, x, -h, h, 3.4f); }
	const int kind = static_cast<int>(Dice(c, 7u) * 3.f);
	if (kind == 0)
	{
		const int nx = std::max(3, static_cast<int>(2.f * w / 13.f)), nz = std::max(3, static_cast<int>(2.f * h / 13.f));
		for (int i = 1; i < nx; ++i) { const float x = Lerp(-w, w, static_cast<float>(i) / static_cast<float>(nx)); Bar(x, x, -h, h, 0.85f); }
		for (int i = 1; i < nz; ++i) { const float z = Lerp(-h, h, static_cast<float>(i) / static_cast<float>(nz)); Bar(-w, w, z, z, 0.85f); }
	}
	else if (kind == 1)
	{
		const int nx = std::max(4, static_cast<int>(2.f * w / 8.5f));
		for (int i = 1; i < nx; ++i) { const float x = Lerp(-w, w, static_cast<float>(i) / static_cast<float>(nx)); Bar(x, x, -h, h, 0.8f); }
		for (const float z : {-0.62f, -0.52f, 0.52f, 0.62f}) { Bar(-w, w, z * h, z * h, 0.8f); }
	}
	else
	{
		// Nested frames joined by short ties, one set for each leaf.
		for (int l = 0; l < leaves; ++l)
		{
			const float half = w / static_cast<float>(leaves), x = -w + half * (2.f * static_cast<float>(l) + 1.f);
			for (const float k : {0.72f, 0.40f})
			{
				for (const float s : {-1.f, 1.f}) { Bar(x + s * half * k, x + s * half * k, -h * k, h * k, 0.9f); Bar(x - half * k, x + half * k, s * h * k, s * h * k, 0.9f); }
			}
			for (const float s : {-1.f, 1.f})
			{
				Bar(x, x, s > 0.f ? h * 0.40f : -h, s > 0.f ? h : -h * 0.40f, 0.8f);
				Bar(s > 0.f ? x + half * 0.40f : x - half, s > 0.f ? x + half : x - half * 0.40f, 0.f, 0.f, 0.8f);
				for (const float t : {-1.f, 1.f}) { Bar(std::min(x + s * half * 0.72f, x + s * half), std::max(x + s * half * 0.72f, x + s * half), t * h * 0.55f, t * h * 0.55f, 0.8f); }
			}
		}
	}
	if (c.z > 380.f && w > 34.f && w < 120.f && Dice(c, 9u) < 0.3f)
	{
		for (const float s : {-1.f, 1.f})
		{
			const float open = 25.f + 60.f * Dice(c, s < 0.f ? 11u : 12u);
			const Vec3 hinge = c + out * 11.f + P(s * (w + 4.f), 0.f), away = Norm(P(s, 0.f) * std::sin(open * kDeg) + out * std::cos(open * kDeg));
			b.Boards(Mat::WoodDark, hinge + away * (w * 0.46f), {w * 0.46f, 1.4f, h + 3.f}, {0.f, DirYaw(away), 0.f}, 15.f);
			for (const float z : {-0.6f, 0.6f}) { b.Bevel(Mat::WoodDark, hinge + away * (w * 0.46f) + Vec3(0.f, 0.f, z * h), {w * 0.44f, 2.6f, 3.f}, {0.f, DirYaw(away), 0.f}, 0.5f); }
		}
	}
}

/** Lattice window on one wall. `out` is the wall normal (axis aligned). */
void Window(B& b, const Vec3& c, const Vec3& out, float w, float h, bool lit = true)
{
	if (b.fine) { FineWindow(b, c, out, w, h, lit); return; }
	const bool fx = std::fabs(out.x) > 0.5f;
	const auto H = [fx](float along, float up, float deep) { return fx ? Vec3(deep, along, up) : Vec3(along, deep, up); };
	const auto P = [fx](float along, float up) { return fx ? Vec3(0.f, along, up) : Vec3(along, 0.f, up); };
	b.Box(lit ? Mat::PaperLit : Mat::Plaster, c + out * 3.f, H(w, h, 3.f), {}, false);
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::WoodDark, c + out * 6.f + P(s * w, 0.f), H(5.f, h + 5.f, 6.f), {}, false);
		b.Box(Mat::WoodDark, c + out * 6.f + P(0.f, s * h), H(w + 5.f, 5.f, 6.f), {}, false);
	}
	const int n = std::max(1, static_cast<int>(w / 24.f));
	for (int i = 1; i < n * 2; ++i) { b.Box(Mat::WoodDark, c + out * 6.f + P(Lerp(-w, w, static_cast<float>(i) / static_cast<float>(n * 2)), 0.f), H(1.8f, h, 2.5f), {}, false); }
	for (const float s : {-0.45f, 0.45f}) { b.Box(Mat::WoodDark, c + out * 6.f + P(0.f, s * h), H(w, 1.8f, 2.5f), {}, false); }
}

void Rail(B& b, const Vec3& a, const Vec3& c, bool solid = true)
{
	const Vec3 d = c - a;
	const float len = Len(d), yaw = DirYaw(d);
	const Vec3 mid = Mix(a, c, 0.5f);
	b.Box(Mat::WoodDark, mid + Vec3(0.f, 0.f, 92.f), {len * 0.5f, 6.f, 6.f}, {0.f, yaw, 0.f}, false);
	b.Box(Mat::WoodDark, mid + Vec3(0.f, 0.f, 22.f), {len * 0.5f, 4.f, 4.f}, {0.f, yaw, 0.f}, false);
	b.Box(Mat::WoodRed, mid + Vec3(0.f, 0.f, 56.f), {len * 0.5f, 2.f, 22.f}, {0.f, yaw, 0.f}, false);
	const int n = std::max(1, static_cast<int>(len / 150.f));
	for (int i = 0; i <= n; ++i) { b.Box(Mat::WoodDark, Mix(a, c, static_cast<float>(i) / static_cast<float>(n)) + Vec3(0.f, 0.f, 52.f), {7.f, 7.f, 54.f}, {0.f, yaw, 0.f}, false); }
	if (solid) { b.SolidBox(mid + Vec3(0.f, 0.f, 49.f), {len * 0.5f, 7.f, 49.f}, {0.f, yaw, 0.f}); }
}

/** One storey: plaster walls, posts, beams and lit windows on all four sides. */
void Storey(B& b, float hx, float hy, float z0, float h, bool door, bool shopfront = false)
{
	const float z1 = z0 + h;
	b.Box(Mat::Plaster, {0.f, 0.f, (z0 + z1) * 0.5f}, {hx, hy, h * 0.5f}, {}, true, ST_Rough);
	const int nx = std::max(2, static_cast<int>(hx / 150.f)), ny = std::max(2, static_cast<int>(hy / 150.f));
	Posts(b, hx + 2.f, hy + 2.f, z0, z1, nx, ny);
	for (const float z : {z0 + 8.f, z1 - 10.f})
	{
		for (const float s : {-1.f, 1.f})
		{
			b.Box(Mat::WoodDark, {0.f, s * (hy + 4.f), z}, {hx + 14.f, 9.f, 10.f}, {}, false);
			b.Box(Mat::WoodDark, {s * (hx + 4.f), 0.f, z}, {9.f, hy + 14.f, 10.f}, {}, false);
		}
	}
	const float cz = z0 + h * 0.55f, wh = h * 0.25f;
	for (int i = 0; i < ny; ++i)
	{
		const float y = Lerp(-hy, hy, (static_cast<float>(i) + 0.5f) / static_cast<float>(ny)), w = hy / static_cast<float>(ny) - 26.f;
		if (door && i == ny / 2)
		{
			if (b.fine)
			{
				// Two panelled leaves with a lattice above, and a split cloth over the way in.
				for (const float s : {-1.f, 1.f})
				{
					const Vec3 leaf(hx + 4.f, y + s * 31.f, z0 + 108.f);
					b.Boards(Mat::WoodRed, leaf, {2.2f, 29.f, 104.f}, {}, 14.5f);
					for (const float z : {-100.f, -28.f, 14.f, 100.f}) { b.Bevel(Mat::WoodRed, leaf + Vec3(3.4f, 0.f, z), {2.f, 29.5f, 4.5f}, {}, 0.6f); }
					for (const float t : {-1.f, 1.f}) { b.Bevel(Mat::WoodRed, leaf + Vec3(3.6f, t * 26.f, 0.f), {2.f, 4.f, 104.f}, {}, 0.6f); b.Bevel(Mat::WoodDark, {hx + 5.f, y + s * 67.f, z0 + 110.f}, {7.f, 5.5f, 114.f}, {}, 1.f); }
					Window(b, leaf + Vec3(3.f, 0.f, 57.f), {1.f, 0.f, 0.f}, 21.f, 37.f, true);
					b.Tube(Mat::Bronze, leaf + Vec3(5.f, -s * 20.f, -8.f), leaf + Vec3(8.f, -s * 20.f, -8.f), 4.6f, 4.f, 12);
					b.Cloth(Mat::ClothRed, {{hx + 17.f, y + s * 34.f, z0 + 224.f}, {hx + 19.f, y + s * 34.f, z0 + 196.f}, {hx + 18.f, y + s * 34.f, z0 + 160.f}}, {0.f, 1.f, 0.f}, 64.f);
				}
				b.Bevel(Mat::WoodDark, {hx + 6.f, y, z0 + 226.f}, {10.f, 80.f, 7.f}, {}, 1.f);
				b.Bevel(Mat::Stone, {hx + 8.f, y, z0 + 2.f}, {13.f, 74.f, 5.f}, {}, 1.6f);
			}
			else
			{
				b.Box(Mat::WoodRed, {hx + 4.f, y, z0 + 110.f}, {5.f, 62.f, 108.f}, {}, false);
				b.Box(Mat::ClothRed, {hx + 16.f, y, z0 + 196.f}, {2.f, 70.f, 26.f}, {}, false);
			}
		}
		else { Window(b, {hx, y, shopfront ? z0 + h * 0.5f : cz}, {1.f, 0.f, 0.f}, w, shopfront ? h * 0.34f : wh); if (b.fine && shopfront) { b.Boards(Mat::WoodRed, {hx + 3.f, y, z0 + h * 0.085f}, {2.f, w + 4.f, h * 0.055f}, {}, 12.f); } }
		Window(b, {-hx, y, cz}, {-1.f, 0.f, 0.f}, w, wh, (i & 1) == 0);
	}
	for (int i = 0; i < nx; ++i)
	{
		const float x = Lerp(-hx, hx, (static_cast<float>(i) + 0.5f) / static_cast<float>(nx)), w = hx / static_cast<float>(nx) - 26.f;
		Window(b, {x, hy, cz}, {0.f, 1.f, 0.f}, w, wh, (i & 1) == 0);
		Window(b, {x, -hy, cz}, {0.f, -1.f, 0.f}, w, wh, (i & 1) == 1);
	}
}

/** Skirt roof between floors, kept as four sloped slabs so ledges are easy to read and grab. */
void Skirt(B& b, float hx, float hy, float z, float out, float drop)
{
	if (b.fine)
	{
		B::Slope s;
		s.eave = {0.f, 0.f, z - drop}; s.rise = drop; s.bend = 1.18f; s.lift = Clamp(out * 0.24f, 14.f, 60.f); s.flare = Clamp(out * 0.13f, 8.f, 30.f);
		for (int side = 0; side < 4; ++side)
		{
			const float sign = side % 2 ? -1.f : 1.f;
			s.along = side < 2 ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f); s.out = side < 2 ? Vec3(0.f, sign, 0.f) : Vec3(sign, 0.f, 0.f);
			s.half1 = side < 2 ? hx : hy; s.half0 = s.half1 + out; s.dist1 = side < 2 ? hy : hx; s.dist0 = s.dist1 + out; s.wall = s.dist1;
			b.Tiles(s);
			if (side < 2) { b.Hip(s, -1.f); b.Hip(s, 1.f); }
			// Flashing course where the skirt meets the wall.
			const Vec3 m = s.out * (s.dist1 + 3.f) + Vec3(0.f, 0.f, z + 7.f);
			b.Sweep(Mat::RoofRidge, {{m - s.along * (s.half1 + 6.f)}, {m + s.along * (s.half1 + 6.f)}}, {{-7.f, -9.f}, {7.f, -9.f}, {7.f, 1.f}, {4.f, 6.f}, {-7.f, 8.f}}, {0.f, 0.f, 1.f});
		}
	}
	const auto Side = [&](const Vec3& dir, float half, float at)
	{
		const Vec3 side(-dir.y, dir.x, 0.f);
		const Vec3 i0 = dir * at - side * half + Vec3(0.f, 0.f, z), i1 = dir * at + side * half + Vec3(0.f, 0.f, z);
		const Vec3 o0 = dir * (at + out) - side * (half + out) + Vec3(0.f, 0.f, z - drop), o1 = dir * (at + out) + side * (half + out) + Vec3(0.f, 0.f, z - drop);
		const Vec3 t(0.f, 0.f, 12.f);
		if (b.fine) { b.SolidHull({i0, i1, o0, o1, i0 - t, i1 - t, o0 - t, o1 - t}, ST_Rough); return; }
		b.Quad(Mat::RoofTile, i0, i1, o1, o0, {0.f, 0.f, 1.f});
		b.Quad(Mat::WoodDark, i0 - t, i1 - t, o1 - t, o0 - t, {0.f, 0.f, -1.f});
		b.Quad(Mat::RoofRidge, o0, o1, o1 - t, o0 - t, dir);
		const int n = std::max(4, static_cast<int>(half * 2.f / 60.f));
		for (int k = 0; k <= n; ++k)
		{
			const float f = static_cast<float>(k) / static_cast<float>(n);
			b.Tube(Mat::RoofTile, Mix(i0, i1, f) + Vec3(0.f, 0.f, 2.f), Mix(o0, o1, f) + Vec3(0.f, 0.f, 2.f), 7.f, 8.f, 5);
		}
		b.SolidHull({i0, i1, o0, o1, i0 - t, i1 - t, o0 - t, o1 - t}, ST_Rough);
	};
	Side({1.f, 0.f, 0.f}, hy, hx); Side({-1.f, 0.f, 0.f}, hy, hx);
	Side({0.f, 1.f, 0.f}, hx, hy); Side({0.f, -1.f, 0.f}, hx, hy);
}

void Plinth(B& b, float hx, float hy, float top, Mat m = Mat::Stone)
{
	if (b.fine) { for (const float s : {-1.f, 1.f}) { b.Bevel(m, {0.f, s * (hy - 14.f), top - 7.f}, {hx + 5.f, 19.f, 8.f}, {}, 2.2f); b.Bevel(m, {s * (hx - 14.f), 0.f, top - 7.f}, {19.f, hy + 5.f, 8.f}, {}, 2.2f); } }
	b.Box(m, {0.f, 0.f, (top - kDeep) * 0.5f}, {hx, hy, (top + kDeep) * 0.5f}, {}, true, ST_Rough);
}

void HouseLow(B& b)
{
	Plinth(b, 430.f, 350.f, 30.f);
	Storey(b, 380.f, 300.f, 30.f, 300.f, true, true);
	b.Roof({0.f, 0.f, 330.f}, 520.f, 440.f, 270.f, 200.f, 46.f);
	for (const float s : {-1.f, 1.f}) { b.Lantern({450.f, s * 220.f, 316.f}, 1.f); }
}
void HouseTall(B& b)
{
	Plinth(b, 480.f, 400.f, 40.f);
	Storey(b, 430.f, 350.f, 40.f, 310.f, true, true);
	Skirt(b, 430.f, 350.f, 372.f, 120.f, 62.f);
	Storey(b, 370.f, 290.f, 350.f, 290.f, false);
	b.Box(Mat::WoodDark, {0.f, 0.f, 366.f}, {376.f, 296.f, 8.f}, {}, false);
	b.Roof({0.f, 0.f, 640.f}, 520.f, 440.f, 300.f, 190.f, 52.f);
	for (const float s : {-1.f, 1.f}) { b.Lantern({500.f, s * 260.f, 300.f}, 1.1f); }
	b.Cloth(Mat::ClothRed, {{452.f, -150.f, 600.f}, {458.f, -150.f, 500.f}, {452.f, -150.f, 400.f}}, {0.f, 1.f, 0.f}, 70.f);
}
void HouseTower(B& b)
{
	Plinth(b, 380.f, 380.f, 40.f);
	Storey(b, 330.f, 330.f, 40.f, 320.f, true);
	Skirt(b, 330.f, 330.f, 382.f, 110.f, 58.f);
	Storey(b, 290.f, 290.f, 360.f, 290.f, false);
	Skirt(b, 290.f, 290.f, 672.f, 105.f, 56.f);
	Storey(b, 250.f, 250.f, 650.f, 280.f, false);
	b.Roof({0.f, 0.f, 930.f}, 400.f, 400.f, 300.f, 60.f, 56.f);
	for (const float s : {-1.f, 1.f}) { b.Lantern({420.f, s * 300.f, 310.f}, 1.1f); b.Lantern({380.f, s * 240.f, 600.f}, 0.9f); }
}
/** Open ground floor with a doorway on both long sides: an interior that the streets run through. */
void TeaHouse(B& b)
{
	Plinth(b, 640.f, 520.f, 24.f);
	b.Box(Mat::WoodDark, {0.f, 0.f, 27.f}, {600.f, 480.f, 4.f}, {}, false);
	const auto Wall = [&b](const Vec3& c, const Vec3& h) { b.Box(Mat::Plaster, c, h, {}, true, ST_Rough); };
	const float z0 = 24.f, h = 340.f, cz = z0 + h * 0.5f;
	for (const float s : {-1.f, 1.f})
	{
		Wall({s * 590.f, 295.f, cz}, {10.f, 175.f, h * 0.5f});
		Wall({s * 590.f, -295.f, cz}, {10.f, 175.f, h * 0.5f});
		Wall({s * 590.f, 0.f, z0 + 295.f}, {10.f, 120.f, 45.f});
		Wall({0.f, s * 470.f, cz}, {600.f, 10.f, h * 0.5f});
		Window(b, {s * 600.f, 295.f, z0 + 180.f}, {s, 0.f, 0.f}, 120.f, 80.f);
		Window(b, {s * 600.f, -295.f, z0 + 180.f}, {s, 0.f, 0.f}, 120.f, 80.f);
		for (const float x : {-380.f, 0.f, 380.f}) { Window(b, {x, s * 480.f, z0 + 180.f}, {0.f, s, 0.f}, 130.f, 80.f); }
		b.Box(Mat::ClothBlue, {s * 604.f, 0.f, z0 + 228.f}, {2.f, 116.f, 24.f}, {}, false);
		for (const float t : {-1.f, 1.f})
		{
			b.Box(Mat::WoodDark, {s * 250.f, t * 230.f, cz}, {16.f, 16.f, h * 0.5f});
			b.Box(Mat::WoodDark, {s * 380.f, t * 330.f, z0 + 36.f}, {70.f, 45.f, 5.f}, {}, false);
			b.SolidBox({s * 380.f, t * 330.f, z0 + 20.f}, {70.f, 45.f, 20.f});
			b.Lantern({s * 250.f, t * 60.f, z0 + 330.f}, 1.f);
		}
	}
	Posts(b, 602.f, 482.f, z0, z0 + h, 4, 4, 13.f);
	b.Box(Mat::WoodDark, {0.f, 0.f, z0 + h + 8.f}, {620.f, 500.f, 10.f}, {}, true, ST_Rough);
	Skirt(b, 620.f, 500.f, z0 + h + 60.f, 140.f, 80.f);
	b.Box(Mat::WoodDark, {0.f, 0.f, z0 + h + 38.f}, {620.f, 500.f, 22.f}, {}, true, ST_Rough);
	Storey(b, 440.f, 330.f, z0 + h + 58.f, 250.f, false);
	b.Roof({0.f, 0.f, z0 + h + 308.f}, 590.f, 480.f, 300.f, 250.f, 56.f);
	for (const float s : {-1.f, 1.f}) { b.Lantern({720.f, s * 180.f, z0 + h - 24.f}, 1.2f); b.Lantern({-720.f, s * 180.f, z0 + h - 24.f}, 1.2f); }
}
void Hall(B& b)
{
	Plinth(b, 1100.f, 760.f, 120.f);
	for (int i = 0; i < 4; ++i) { b.Box(Mat::Stone, {1100.f + 40.f + 40.f * static_cast<float>(i), 0.f, 90.f - 30.f * static_cast<float>(i) - 200.f}, {22.f, 300.f, 200.f}); }
	const float z0 = 120.f, h = 460.f;
	b.Box(Mat::Plaster, {-900.f, 0.f, z0 + h * 0.5f}, {14.f, 620.f, h * 0.5f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::Plaster, {0.f, s * 620.f, z0 + h * 0.5f}, {900.f, 14.f, h * 0.5f}, {}, true, ST_Rough);
		b.Box(Mat::Plaster, {900.f, s * 420.f, z0 + h * 0.5f}, {14.f, 210.f, h * 0.5f}, {}, true, ST_Rough);
		for (int i = 0; i < 5; ++i) { Window(b, {-700.f + 350.f * static_cast<float>(i), s * 634.f, z0 + 240.f}, {0.f, s, 0.f}, 120.f, 120.f); }
		for (int i = 0; i < 4; ++i)
		{
			const float x = -600.f + 400.f * static_cast<float>(i);
			b.Tube(Mat::WoodRed, {x, s * 330.f, z0}, {x, s * 330.f, z0 + h}, 26.f, 24.f, 10, true);
			b.Lantern({x, s * 200.f, z0 + h - 20.f}, 1.6f);
		}
		for (int i = 0; i < 3; ++i) { b.Tube(Mat::WoodRed, {1040.f, s * (180.f + 230.f * static_cast<float>(i)), z0}, {1040.f, s * (180.f + 230.f * static_cast<float>(i)), z0 + h}, 24.f, 22.f, 10, true); }
	}
	b.Box(Mat::WoodDark, {0.f, 0.f, z0 + h + 14.f}, {1070.f, 730.f, 16.f}, {}, true, ST_Rough);
	Skirt(b, 960.f, 640.f, z0 + h + 130.f, 260.f, 130.f);
	b.Box(Mat::Plaster, {0.f, 0.f, z0 + h + 110.f}, {960.f, 640.f, 90.f}, {}, true, ST_Rough);
	b.Roof({0.f, 0.f, z0 + h + 200.f}, 1180.f, 860.f, 520.f, 560.f, 90.f);
}
void FlatRoofHall(B& b)
{
	Plinth(b, 780.f, 560.f, 40.f);
	Storey(b, 720.f, 500.f, 40.f, 380.f, true);
	b.Box(Mat::WoodDark, {0.f, 0.f, 434.f}, {800.f, 580.f, 16.f}, {}, true, ST_Rough);
	Rail(b, {780.f, -560.f, 450.f}, {780.f, 560.f, 450.f});
	Rail(b, {-780.f, -560.f, 450.f}, {-780.f, 560.f, 450.f});
	for (const float s : {-1.f, 1.f}) { b.Lantern({700.f, s * 480.f, 418.f}, 1.f); }
}
void StallOf(B& b, Mat cloth)
{
	for (const float x : {-130.f, 130.f}) { for (const float y : {-170.f, 170.f}) { b.Box(Mat::WoodDark, {x, y, 110.f}, {6.f, 6.f, 118.f}, {}, false); } }
	if (b.fine)
	{
		// A trestle table with a cloth over its front, baskets of fruit and jars, and stock underneath.
		b.SolidBox({40.f, 0.f, 44.f}, {55.f, 160.f, 44.f});
		b.Boards(Mat::WoodDark, {40.f, 0.f, 84.f}, {58.f, 164.f, 3.f}, {}, 24.f);
		for (const float x : {-4.f, 84.f}) { for (const float y : {-140.f, 0.f, 140.f}) { b.Bevel(Mat::WoodDark, {x, y, 40.f}, {4.5f, 4.5f, 42.f}); } b.Bevel(Mat::WoodDark, {x, 0.f, 24.f}, {3.f, 144.f, 4.f}); }
		b.Cloth(Mat::ClothRed, {{99.f, 0.f, 89.f}, {102.f, 0.f, 60.f}, {101.f, 0.f, 18.f}}, {0.f, 1.f, 0.f}, 310.f);
		Rng r(cloth == Mat::ClothBlue ? 5u : 8u);
		for (int i = 0; i < 4; ++i)
		{
			const Vec3 at(r.R(24.f, 62.f), -118.f + 78.f * static_cast<float>(i), 87.f);
			b.Lathe(Mat::Rope, at, {{15.f, 0.f}, {24.f, 9.f}, {27.f, 17.f}, {25.f, 18.f}, {22.f, 10.f}, {0.1f, 9.f}}, 18);
			for (int k = 0; k < 13; ++k) { const float a = r.R(0.f, 360.f), d = r.R(0.f, 17.f); b.Ball(i % 2 ? Mat::ClothRed : Mat::ClothCream, at + YawDir(a) * d + Vec3(0.f, 0.f, 13.f + 7.f * (1.f - d / 17.f) + r.R(0.f, 3.f)), {5.2f, 5.2f, 4.7f}, 10, 7); }
		}
		for (int i = 0; i < 5; ++i) { const float k = r.R(0.7f, 1.1f); b.Lathe(i % 2 ? Mat::StoneDark : Mat::RoofRidge, {r.R(8.f, 70.f), r.R(-150.f, 150.f), 0.f}, {{12.f * k, 0.f}, {19.f * k, 12.f * k}, {21.f * k, 26.f * k}, {15.f * k, 40.f * k}, {9.f * k, 45.f * k}, {11.f * k, 50.f * k}, {0.1f, 49.f * k}}, 18); }
		b.Bevel(Mat::WoodDark, {38.f, -84.f, 22.f}, {30.f, 34.f, 21.f}, {0.f, 9.f, 0.f}); b.Bevel(Mat::WoodDark, {30.f, 70.f, 18.f}, {26.f, 30.f, 17.f}, {0.f, -13.f, 0.f});
	}
	else { b.Box(Mat::WoodDark, {40.f, 0.f, 44.f}, {55.f, 160.f, 44.f}); }
	for (int i = 0; i < 5 && !b.fine; ++i) { b.Ball(i % 2 ? Mat::Gold : Mat::ClothRed, {30.f + 14.f * static_cast<float>(i % 3), -120.f + 60.f * static_cast<float>(i), 98.f}, {16.f, 16.f, 13.f}, 7, 5); }
	// A tight awning: solid enough to run and vault across.
	std::vector<Vec3> line;
	for (int i = 0; i <= 6; ++i) { const float t = static_cast<float>(i) / 6.f; line.push_back({Lerp(-170.f, 190.f, t), 0.f, Lerp(262.f, 214.f, t) - std::sin(t * kPi) * 10.f}); }
	b.Cloth(cloth, line, {0.f, 1.f, 0.f}, 400.f);
	for (int i = 0; i < 8; ++i) { const float y = -175.f + 50.f * static_cast<float>(i); if (b.fine) { b.Cloth(cloth, {{190.f, y, 214.f}, {192.f, y, 200.f}, {191.f, y, 184.f}}, {0.f, 1.f, 0.f}, 46.f); continue; } b.Quad(cloth, {190.f, y - 25.f, 214.f}, {190.f, y + 25.f, 214.f}, {192.f, y + 16.f, 188.f}, {192.f, y - 16.f, 188.f}, {1.f, 0.f, 0.f}); }
	b.SolidHull({{-170.f, -200.f, 262.f}, {-170.f, 200.f, 262.f}, {190.f, -200.f, 214.f}, {190.f, 200.f, 214.f}, {-170.f, -200.f, 252.f}, {-170.f, 200.f, 252.f}, {190.f, -200.f, 204.f}, {190.f, 200.f, 204.f}});
	b.Lantern({150.f, 150.f, 212.f}, 0.9f);
}
/** Crownreach's bell tower: 62 m, climbable stone and timber, with resting ledges every storey. */
void BellTower(B& b)
{
	b.Box(Mat::StoneMoss, {0.f, 0.f, 200.f - kDeep * 0.5f}, {900.f, 900.f, 200.f + kDeep * 0.5f}, {}, true, ST_Rough);
	float h = 620.f, z = 400.f;
	for (int i = 0; i < 6; ++i)
	{
		const float tall = i == 0 ? 1100.f : 720.f;
		b.Box(i < 3 ? Mat::Stone : Mat::Plaster, {0.f, 0.f, z + tall * 0.5f}, {h, h, tall * 0.5f}, {}, true, ST_Rough);
		for (const float s : {-1.f, 1.f})
		{
			for (int k = -1; k <= 1; ++k)
			{
				Window(b, {s * h, static_cast<float>(k) * h * 0.55f, z + tall * 0.55f}, {s, 0.f, 0.f}, h * 0.16f, 110.f, k == 0);
				Window(b, {static_cast<float>(k) * h * 0.55f, s * h, z + tall * 0.55f}, {0.f, s, 0.f}, h * 0.16f, 110.f, k == 0);
			}
			for (const float t : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {s * h, t * h, z + tall * 0.5f}, {22.f, 22.f, tall * 0.5f}, {}, false); }
		}
		// String courses are the handholds and rests.
		for (float c = z + 240.f; c < z + tall - 100.f; c += 300.f) { b.Box(Mat::WoodDark, {0.f, 0.f, c}, {h + 34.f, h + 34.f, 12.f}, {}, true, ST_Rough); }
		z += tall;
		Skirt(b, h, h, z + 70.f, 210.f, 105.f);
		b.Box(Mat::WoodDark, {0.f, 0.f, z + 35.f}, {h, h, 35.f}, {}, true, ST_Rough);
		z += 70.f;
		h -= 45.f;
	}
	// Belfry.
	b.Box(Mat::WoodDark, {0.f, 0.f, z + 10.f}, {h, h, 10.f}, {}, true, ST_Rough);
	for (const float x : {-1.f, 1.f}) { for (const float y : {-1.f, 1.f}) { b.Tube(Mat::WoodRed, {x * h * 0.86f, y * h * 0.86f, z}, {x * h * 0.86f, y * h * 0.86f, z + 700.f}, 26.f, 24.f, 8, true); } }
	b.Lathe(Mat::Bronze, {0.f, 0.f, z + 250.f}, {{150.f, 0.f}, {146.f, 30.f}, {120.f, 120.f}, {108.f, 220.f}, {84.f, 290.f}, {30.f, 320.f}, {12.f, 380.f}}, 20);
	b.SolidBox({0.f, 0.f, z + 410.f}, {105.f, 105.f, 150.f});
	b.Box(Mat::WoodDark, {0.f, 0.f, z + 650.f}, {h * 0.9f, 20.f, 20.f}, {}, false);
	b.Roof({0.f, 0.f, z + 700.f}, h + 190.f, h + 190.f, 560.f, 40.f, 90.f);
}
void Pagoda(B& b)
{
	Plinth(b, 620.f, 620.f, 90.f, Mat::StoneMoss);
	float h = 470.f, z = 90.f;
	for (int i = 0; i < 5; ++i)
	{
		Storey(b, h, h, z, 330.f, i == 0);
		z += 330.f;
		if (i < 4) { Skirt(b, h, h, z + 30.f, 180.f, 90.f); b.Box(Mat::WoodDark, {0.f, 0.f, z + 15.f}, {h, h, 15.f}, {}, true, ST_Rough); z += 30.f; }
		for (const float s : {-1.f, 1.f}) { b.Lantern({h + 120.f, s * (h + 120.f), z - 80.f}, 1.f); }
		h -= 62.f;
	}
	b.Roof({0.f, 0.f, z}, h + 260.f, h + 260.f, 420.f, 30.f, 80.f);
	b.Tube(Mat::Gold, {0.f, 0.f, z + 430.f}, {0.f, 0.f, z + 760.f}, 14.f, 3.f, 8);
	for (int i = 0; i < 5; ++i) { const float q = z + 470.f + 45.f * static_cast<float>(i); b.Tube(Mat::Gold, {0.f, 0.f, q}, {0.f, 0.f, q + 10.f}, 42.f - 6.f * static_cast<float>(i), 38.f - 6.f * static_cast<float>(i), 12); }
}
void GateWall(B& b)
{
	b.Box(Mat::Stone, {0.f, 0.f, 700.f - kDeep}, {300.f, 1600.f, 700.f + kDeep}, {}, true, ST_Rough);
	b.Box(Mat::StoneMoss, {0.f, 0.f, -kDeep + 60.f}, {340.f, 1602.f, kDeep}, {}, true, ST_Rough);
	for (int i = 0; i < 12; ++i) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::Stone, {s * 270.f, -1466.f + 266.6f * static_cast<float>(i), 1036.f}, {30.f, 80.f, 60.f}, {}, false); } }
	for (const float s : {-1.f, 1.f}) { b.SolidBox({s * 270.f, 0.f, 1030.f}, {30.f, 1600.f, 50.f}, {}, ST_Rough); }
	for (const float s : {-1.f, 1.f}) { b.Cloth(Mat::ClothRed, {{s * 306.f, 0.f, 860.f}, {s * 312.f, 0.f, 600.f}, {s * 306.f, 0.f, 340.f}}, {0.f, 1.f, 0.f}, 170.f); b.Tube(Mat::Gold, {s * 316.f, 0.f, 620.f}, {s * 318.f, 0.f, 620.f}, 48.f, 48.f, 16); }
}
void GateArch(B& b)
{
	// Two piers with a 14 m wide passage between them, and a gatehouse above.
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::Stone, {0.f, s * 1150.f, 850.f - kDeep}, {480.f, 450.f, 850.f + kDeep}, {}, true, ST_Rough);
		b.emblem = B::Sign::Serpent;
		b.Cloth(Mat::ClothCream, {{488.f, s * 1150.f, 1250.f}, {500.f, s * 1150.f, 900.f}, {490.f, s * 1150.f, 560.f}}, {0.f, 1.f, 0.f}, 230.f);
		b.emblem = B::Sign::None;
		b.Tube(Mat::WoodDark, {488.f, s * 1150.f - 128.f, 1254.f}, {488.f, s * 1150.f + 128.f, 1254.f}, 6.f, 6.f, 8);
	}
	b.Box(Mat::Stone, {0.f, 0.f, 1130.f}, {440.f, 700.f, 210.f}, {}, true, ST_Rough);
	for (int i = 0; i < 14; ++i)
	{
		// Arch ring, visual only under the solid lintel.
		const float a0 = kPi * static_cast<float>(i) / 14.f, a1 = kPi * static_cast<float>(i + 1) / 14.f;
		const Vec3 p0(0.f, std::cos(a0) * 700.f, 320.f + std::sin(a0) * 600.f), p1(0.f, std::cos(a1) * 700.f, 320.f + std::sin(a1) * 600.f);
		for (const float x : {-440.f, 440.f}) { b.Quad(Mat::Stone, {x, p0.y, p0.z}, {x, p1.y, p1.z}, {x, p1.y, 930.f}, {x, p0.y, 930.f}, {x, 0.f, 0.f}); }
		b.Quad(Mat::Stone, {-440.f, p0.y, p0.z}, {440.f, p0.y, p0.z}, {440.f, p1.y, p1.z}, {-440.f, p1.y, p1.z}, {0.f, -p0.y, -300.f});
	}
	b.Box(Mat::Stone, {0.f, 0.f, 1360.f}, {540.f, 1660.f, 20.f}, {}, true, ST_Rough);
	Storey(b, 330.f, 760.f, 1380.f, 340.f, false);
	b.Roof({0.f, 0.f, 1720.f}, 560.f, 1000.f, 380.f, 40.f, 80.f);
	for (const float s : {-1.f, 1.f}) { b.Lantern({500.f, s * 640.f, 1330.f}, 2.2f); }
}
void PierPiece(B& b)
{
	b.Box(Mat::WoodDark, {0.f, 0.f, 0.f}, {900.f, 240.f, 14.f});
	for (int i = 0; i < 5; ++i) { for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodDark, {-800.f + 400.f * static_cast<float>(i), s * 225.f, -700.f}, {-800.f + 400.f * static_cast<float>(i), s * 225.f, 70.f}, 17.f, 15.f, 8, true); } }
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::Rope, {-800.f, s * 225.f, 56.f}, {800.f, s * 225.f, 56.f}, 3.f, 3.f, 5); }
}
void BridgePiece(B& b)
{
	// Arched stone bridge, 60 m long, walkable grade.
	const int n = 12;
	const auto Z = [](float t) { return 460.f * (1.f - (2.f * t - 1.f) * (2.f * t - 1.f)); };
	for (int i = 0; i < n; ++i)
	{
		const float t0 = static_cast<float>(i) / static_cast<float>(n), t1 = static_cast<float>(i + 1) / static_cast<float>(n);
		const float x0 = Lerp(-3000.f, 3000.f, t0), x1 = Lerp(-3000.f, 3000.f, t1), z0 = Z(t0), z1 = Z(t1);
		const float u0 = z0 - 150.f, u1 = z1 - 150.f;
		b.Quad(Mat::Cobble, {x0, -320.f, z0}, {x1, -320.f, z1}, {x1, 320.f, z1}, {x0, 320.f, z0}, {0.f, 0.f, 1.f});
		b.Quad(Mat::StoneDark, {x0, -320.f, u0}, {x1, -320.f, u1}, {x1, 320.f, u1}, {x0, 320.f, u0}, {0.f, 0.f, -1.f});
		b.SolidHull({{x0, -320.f, z0}, {x1, -320.f, z1}, {x1, 320.f, z1}, {x0, 320.f, z0}, {x0, -320.f, u0}, {x1, -320.f, u1}, {x1, 320.f, u1}, {x0, 320.f, u0}}, ST_Rough);
		for (const float s : {-1.f, 1.f})
		{
			b.Quad(Mat::Stone, {x0, s * 320.f, z0 + 95.f}, {x1, s * 320.f, z1 + 95.f}, {x1, s * 320.f, u1}, {x0, s * 320.f, u0}, {0.f, s, 0.f});
			b.Quad(Mat::Stone, {x0, s * 284.f, z0 + 95.f}, {x1, s * 284.f, z1 + 95.f}, {x1, s * 284.f, z1}, {x0, s * 284.f, z0}, {0.f, -s, 0.f});
			b.Quad(Mat::Stone, {x0, s * 284.f, z0 + 95.f}, {x1, s * 284.f, z1 + 95.f}, {x1, s * 320.f, z1 + 95.f}, {x0, s * 320.f, z0 + 95.f}, {0.f, 0.f, 1.f});
			b.SolidHull({{x0, s * 284.f, z0 + 95.f}, {x1, s * 284.f, z1 + 95.f}, {x1, s * 320.f, z1 + 95.f}, {x0, s * 320.f, z0 + 95.f}, {x0, s * 284.f, z0}, {x1, s * 284.f, z1}, {x1, s * 320.f, z1}, {x0, s * 320.f, z0}}, ST_Rough);
		}
	}
	for (const float x : {-1500.f, 0.f, 1500.f}) { b.Box(Mat::StoneMoss, {x, 0.f, -500.f + (x == 0.f ? 200.f : 80.f)}, {150.f, 290.f, 640.f}, {}, true, ST_Rough); }
	for (const float x : {-1500.f, 1500.f}) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::Stone, {x, s * 302.f, 470.f}, {24.f, 24.f, 46.f}, {}, false); b.Ball(Mat::LanternGlow, {x, s * 302.f, 536.f}, {20.f, 20.f, 24.f}, 8, 6); } }
}
void BridgeSpan(B& b)
{
	// Straight section, 40 m, used by the raised bridge and high crossings.
	b.Box(Mat::Cobble, {0.f, 0.f, -30.f}, {2000.f, 280.f, 30.f}, {}, true, ST_Rough);
	b.Box(Mat::Stone, {0.f, 0.f, -90.f}, {2000.f, 200.f, 40.f}, {}, false);
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::Stone, {0.f, s * 262.f, 40.f}, {2000.f, 18.f, 44.f}, {}, true, ST_Rough);
		for (int i = 0; i < 9; ++i) { b.Box(Mat::StoneMoss, {-1900.f + 475.f * static_cast<float>(i), s * 262.f, 58.f}, {26.f, 26.f, 62.f}, {}, false); }
	}
}
void WallPiece(B& b)
{
	b.Box(Mat::Plaster, {0.f, 0.f, 130.f - kDeep * 0.5f}, {18.f, 400.f, 130.f + kDeep * 0.5f}, {}, true, ST_Rough);
	b.Box(Mat::Stone, {0.f, 0.f, 20.f - kDeep * 0.5f}, {26.f, 402.f, 20.f + kDeep * 0.5f}, {}, false);
	if (b.fine) { b.Box(Mat::RoofTile, {0.f, 0.f, 262.f}, {40.f, 402.f, 8.f}, {}, false); }
	else
	{
		b.Box(Mat::RoofTile, {16.f, 0.f, 268.f}, {30.f, 402.f, 7.f}, {-24.f, 0.f, 0.f}, false);
		b.Box(Mat::RoofTile, {-16.f, 0.f, 268.f}, {30.f, 402.f, 7.f}, {24.f, 0.f, 0.f}, false);
	}
	if (!b.fine) b.Tube(Mat::RoofRidge, {0.f, -402.f, 282.f}, {0.f, 402.f, 282.f}, 9.f, 9.f, 6);
	b.SolidBox({0.f, 0.f, 268.f}, {36.f, 400.f, 18.f}, {}, ST_Rough);
}
void StairsPiece(B& b)
{
	// Climbs 4 m over 8 m along +X. A ramp solid keeps footing smooth.
	for (int i = 0; i < 20; ++i) { const float z = 20.f * static_cast<float>(i + 1); b.Box(Mat::Stone, {-380.f + 40.f * static_cast<float>(i), 0.f, z * 0.5f - 100.f}, {20.f, 300.f, z * 0.5f + 100.f}, {}, false); }
	b.SolidHull({{-420.f, -300.f, 0.f}, {-420.f, 300.f, 0.f}, {400.f, -300.f, 404.f}, {400.f, 300.f, 404.f}, {-420.f, -300.f, -200.f}, {-420.f, 300.f, -200.f}, {400.f, -300.f, -200.f}, {400.f, 300.f, -200.f}}, ST_Rough);
	for (const float s : {-1.f, 1.f}) { b.Quad(Mat::StoneMoss, {-420.f, s * 316.f, 60.f}, {400.f, s * 316.f, 470.f}, {400.f, s * 316.f, -200.f}, {-420.f, s * 316.f, -200.f}, {0.f, s, 0.f}); }
}
void LanternPost(B& b)
{
	b.Box(Mat::WoodDark, {0.f, 0.f, 170.f}, {9.f, 9.f, 180.f});
	b.Box(Mat::WoodDark, {34.f, 0.f, 330.f}, {46.f, 6.f, 6.f}, {}, false);
	b.Lantern({68.f, 0.f, 324.f}, 1.2f);
	if (b.fine) { b.FineLantern({68.f, 0.f, 262.f}, 1.2f, true); b.FineLantern({68.f, 0.f, 200.f}, 1.05f, true); b.Bevel(Mat::WoodDark, {22.f, 0.f, 306.f}, {24.f, 3.f, 3.f}, {-45.f, 0.f, 0.f}); }
	b.Box(Mat::Stone, {0.f, 0.f, 0.f}, {24.f, 24.f, 26.f}, {}, false);
}
void BannerPiece(B& b)
{
	b.Box(Mat::WoodDark, {0.f, 0.f, 300.f}, {8.f, 8.f, 320.f});
	b.Box(Mat::WoodDark, {0.f, 60.f, 590.f}, {5.f, 80.f, 5.f}, {}, false);
	b.emblem = B::Sign::Ring; b.emblemInk = Mat::ClothCream;
	b.Cloth(Mat::ClothRed, {{0.f, 75.f, 584.f}, {10.f, 75.f, 480.f}, {-6.f, 75.f, 360.f}, {8.f, 75.f, 230.f}}, {0.f, 1.f, 0.f}, 110.f);
	b.emblem = B::Sign::None;

}
/** A taut line across X from -1000 to +1000 with prayer flags. Sag is small so its solid stays one box. */
void RopePiece(B& b)
{
	b.Tube(Mat::Rope, {-1000.f, 0.f, 0.f}, {1000.f, 0.f, 0.f}, b.fine ? 2.4f : 5.f, b.fine ? 2.4f : 5.f, 6);
	b.SolidBox({0.f, 0.f, 0.f}, {1000.f, 12.f, 5.f}, {}, ST_Wire);
	const Mat flags[4] = {Mat::ClothRed, Mat::ClothCream, Mat::ClothTeal, Mat::ClothBlue};
	if (b.fine)
	{
		// The line that is walked on is taut. The lanterns hang on a slack cord tied to it in three places.
		const auto Slack = [](float x) { const float u = (x + 1000.f) / 1000.f, k = u - std::floor(u); return Vec3(x, 3.f * std::sin(x * 0.011f), -4.f - 62.f * 4.f * k * (1.f - k)); };
		for (int i = 0; i < 40; ++i) { const float x = -1000.f + 50.f * static_cast<float>(i); b.Tube(Mat::Rope, Slack(x), Slack(x + 50.f), 1.1f, 1.1f, 5, false, false); }
		for (int i = 0; i < 10; ++i) { const float x = -900.f + 200.f * static_cast<float>(i); b.Lantern(Slack(x), i % 3 == 1 ? 0.72f : i % 2 ? 0.86f : 1.05f); }
	}
	else { for (int i = 0; i < 5; ++i) { b.glows.push_back({{-840.f + 420.f * static_cast<float>(i), 0.f, -36.f}, 560.f, true}); } }
	for (int i = 0; i < 14 && !b.fine; ++i) { const float x = -910.f + 140.f * static_cast<float>(i); b.Tri(flags[i % 4], {x - 26.f, 0.f, -4.f}, {x + 26.f, 0.f, -4.f}, {x, 4.f, -84.f}, {0.f, 1.f, 0.f}); b.Tri(flags[i % 4], {x - 26.f, 0.f, -4.f}, {x + 26.f, 0.f, -4.f}, {x, 3.f, -84.f}, {0.f, -1.f, 0.f}); }
}
void BeamPole(B& b)
{
	// A bar that projects 3 m along +X, for swinging.
	b.Tube(Mat::WoodDark, {0.f, 0.f, 0.f}, {320.f, 0.f, 0.f}, 8.f, 7.f, 8);
	b.SolidBox({160.f, 0.f, 0.f}, {160.f, 8.f, 8.f}, {}, ST_Beam);
	b.Cloth(Mat::ClothRed, {{300.f, 0.f, -8.f}, {302.f, 0.f, -60.f}}, {0.f, 1.f, 0.f}, 26.f);
}
void BellAnchor(B& b)
{
	b.Lathe(Mat::Bronze, {0.f, 0.f, -60.f}, {{44.f, 0.f}, {40.f, 14.f}, {32.f, 44.f}, {22.f, 68.f}, {6.f, 78.f}}, 14);
	b.Ball(Mat::SpiritGold, {0.f, 0.f, -58.f}, {14.f, 14.f, 14.f}, 8, 6);
	b.Tube(Mat::Rope, {0.f, 0.f, 18.f}, {0.f, 0.f, 120.f}, 3.f, 3.f, 5);
}
void Crate(B& b) { b.Box(Mat::WoodDark, {0.f, 0.f, 50.f}, {52.f, 52.f, 50.f}); for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodRed, {0.f, 0.f, 50.f + s * 44.f}, {55.f, 55.f, 5.f}, {}, false); } }
void Barrel(B& b) { b.Lathe(Mat::WoodDark, {}, {{30.f, 0.f}, {38.f, 30.f}, {40.f, 50.f}, {38.f, 72.f}, {30.f, 100.f}, {0.1f, 100.f}}, 14); b.Tube(Mat::Bronze, {0.f, 0.f, 22.f}, {0.f, 0.f, 28.f}, 38.f, 39.f, 14); b.Tube(Mat::Bronze, {0.f, 0.f, 74.f}, {0.f, 0.f, 80.f}, 39.f, 38.f, 14); b.SolidBox({0.f, 0.f, 50.f}, {32.f, 32.f, 50.f}); }
void FencePiece(B& b) { Rail(b, {0.f, -300.f, 0.f}, {0.f, 300.f, 0.f}); }
/** Slumped grain sacks. */
void SackPile(B& b, const Vec3& at, uint32_t seed, int count)
{
	Rng r(seed);
	for (int i = 0; i < count; ++i)
	{
		const int row = i * 2 / count;
		const Vec3 c = at + Vec3(r.R(-34.f, 34.f), -44.f + 88.f * static_cast<float>(i % ((count + 1) / 2)) / static_cast<float>(std::max(1, (count + 1) / 2 - 1)), 13.f + 21.f * static_cast<float>(row));
		const Vec3 d = YawDir(r.R(-28.f, 28.f)) * r.R(30.f, 38.f);
		const Mat m = r.P(0.7f) ? Mat::ClothCream : Mat::ClothGrey;
		std::vector<B::Knot> path;
		for (int k = 0; k <= 10; ++k) { const float t = -1.f + 0.2f * static_cast<float>(k); path.push_back({c + d * t - Vec3(0.f, 0.f, 3.f * t * t), 15.f * std::pow(std::max(0.f, 1.f - std::pow(std::fabs(t), 3.4f)), 0.5f) + 3.f + r.R(-1.f, 1.f)}); }
		b.Limb(m, path, 16);
		b.Tube(Mat::Rope, c + d * 0.93f - Vec3(0.f, 0.f, 3.f), c + d * 0.98f - Vec3(0.f, 0.f, 3.f), 7.f, 7.f, 10, false, false);
	}
}
void Cart(B& b)
{
	b.Box(Mat::WoodDark, {0.f, 0.f, 80.f}, {120.f, 70.f, 8.f});
	b.Box(Mat::WoodRed, {0.f, 68.f, 104.f}, {120.f, 4.f, 20.f}, {}, false); b.Box(Mat::WoodRed, {0.f, -68.f, 104.f}, {120.f, 4.f, 20.f}, {}, false);
	for (const float s : {-1.f, 1.f})
	{
		if (b.fine)
		{
			// Spoked wheels with an iron tyre.
			const Vec3 hub(-20.f, s * 82.f, 56.f);
			std::vector<B::Knot> rim;
			for (int i = 0; i <= 28; ++i) { const float a = 2.f * kPi * static_cast<float>(i) / 28.f; rim.push_back({hub + Vec3(std::cos(a) * 50.f, 0.f, std::sin(a) * 50.f)}); }
			b.Sweep(Mat::WoodDark, rim, {{-4.f, -4.5f}, {4.f, -4.5f}, {4.f, 4.5f}, {-4.f, 4.5f}}, {0.f, 1.f, 0.f});
			for (int i = 0; i < 28; ++i) { rim[static_cast<size_t>(i)].p = hub + (rim[static_cast<size_t>(i)].p - hub) * 1.1f; } rim.back().p = rim.front().p;
			b.Sweep(Mat::Steel, rim, {{-3.4f, -0.8f}, {3.4f, -0.8f}, {3.4f, 0.8f}, {-3.4f, 0.8f}}, {0.f, 1.f, 0.f});
			for (int i = 0; i < 12; ++i) { const float a = 2.f * kPi * static_cast<float>(i) / 12.f; b.Tube(Mat::WoodDark, hub, hub + Vec3(std::cos(a) * 48.f, 0.f, std::sin(a) * 48.f), 2.8f, 2.2f, 8, false, false); }
			b.Tube(Mat::WoodDark, hub - Vec3(0.f, 10.f, 0.f), hub + Vec3(0.f, 10.f, 0.f), 9.f, 9.f, 14);
		}
		else { b.Tube(Mat::WoodDark, {-20.f, s * 78.f, 56.f}, {-20.f, s * 86.f, 56.f}, 56.f, 56.f, 16); }
		b.Tube(Mat::WoodDark, {120.f, s * 40.f, 76.f}, {250.f, s * 34.f, 60.f}, 5.f, 5.f, 6);
	}
	if (b.fine) { b.Tube(Mat::WoodDark, {-20.f, -80.f, 56.f}, {-20.f, 80.f, 56.f}, 4.f, 4.f, 10); SackPile(b, {-52.f, 0.f, 88.f}, 7u, 7); return; }
	b.Ball(Mat::ClothCream, {-30.f, 0.f, 106.f}, {60.f, 52.f, 34.f}, 10, 7);
}
} // namespace
/** One leaf card, lit as part of the whole crown rather than as a flat square. */
void Card(B& b, Mat m, const Vec3& c, const Vec3& u, const Vec3& v, const Vec3& n)
{
	const Vec3 k = Norm(Cross(u, v)), p[4] = {c - u - v, c + u - v, c + u + v, c - u + v};
	const Vec3 nn[4] = {Norm(n + Norm(p[0] - c) * 0.4f), Norm(n + Norm(p[1] - c) * 0.4f), Norm(n + Norm(p[2] - c) * 0.4f), Norm(n + Norm(p[3] - c) * 0.4f)};
	const Vec2 t[4] = {{0.f, 1.f}, {1.f, 1.f}, {1.f, 0.f}, {0.f, 0.f}};
	(void)k;
	b.Put(m, {p[0], p[1], p[2]}, {nn[0], nn[1], nn[2]}, {t[0], t[1], t[2]});
	b.Put(m, {p[0], p[2], p[3]}, {nn[0], nn[2], nn[3]}, {t[0], t[2], t[3]});
}
namespace
{

// ---- Dressing ----

/** Upright cards round a point. The shading leans up, so tufts sit in the ground's light. */
} // namespace
void Tuft(B& b, Rng& r, const Vec3& at, float wide, float tall, int cards)
{
	const float turn = r.R(0.f, 180.f);
	for (int i = 0; i < cards; ++i)
	{
		const Vec3 u = YawDir(turn + 180.f * static_cast<float>(i) / static_cast<float>(cards)) * wide, v = Vec3(r.R(-0.18f, 0.18f), r.R(-0.18f, 0.18f), 1.f) * (tall * 0.5f);
		Card(b, Mat::Weeds, at + v - Vec3(0.f, 0.f, 3.f), u, v, {0.f, 0.f, 2.2f});
	}
}
namespace
{
void WeedTuftPiece(B& b) { Rng r(3u); Tuft(b, r, {}, 21.f, 46.f, 3); Tuft(b, r, {24.f, 14.f, 0.f}, 13.f, 27.f, 2); Tuft(b, r, {-17.f, 22.f, 0.f}, 11.f, 22.f, 2); }
/** A bed of river reeds, chest high and 2.8 m across. Someone who crouches in it is out of sight. */
void ReedsPiece(B& b)
{
	Rng r(41u);
	for (int i = 0; i < 34; ++i)
	{
		const float d = 138.f * std::sqrt((static_cast<float>(i) + 0.4f) / 34.f), tall = r.R(118.f, 168.f) * (1.f - 0.0016f * d);
		Tuft(b, r, YawDir(137.5f * static_cast<float>(i)) * d, r.R(26.f, 40.f), tall, 2);
	}
	for (int i = 0; i < 22; ++i)
	{
		const Vec3 foot = YawDir(137.5f * static_cast<float>(i) + 60.f) * (128.f * std::sqrt((static_cast<float>(i) + 0.5f) / 22.f)), tip = foot + Vec3(r.R(-16.f, 16.f), r.R(-16.f, 16.f), r.R(135.f, 188.f)), up = Norm(tip - foot);
		b.Tube(Mat::Grass, foot - Vec3(0.f, 0.f, 6.f), tip, 0.8f, 0.45f, 5, false);
		b.Tube(Mat::WoodDark, tip - up * 26.f, tip - up * 9.f, 1.9f, 1.9f, 8, false);
	}
}
void GrassTuftPiece(B& b) { Rng r(9u); for (int i = 0; i < 13; ++i) { const float d = i < 4 ? r.R(4.f, 40.f) : r.R(45.f, 135.f), k = r.R(0.75f, 1.15f) * (1.f - 0.0042f * d); Tuft(b, r, YawDir(83.f * static_cast<float>(i) + r.R(-20.f, 20.f)) * d, 30.f * k, 50.f * k, 2); } }
void GravelPiece(B& b)
{
	// Flat chips and grit, crowded in the middle. Big round stones read as balls from above.
	Rng r(14u);
	for (int i = 0; i < 90; ++i)
	{
		const float d = 95.f * std::pow(r.F(), 0.8f), s = r.P(0.07f) ? r.R(3.6f, 5.6f) : r.R(0.9f, 2.8f);
		const Mat m = r.P(0.2f) ? Mat::StoneDark : Mat::Stone;
		const Vec3 at = YawDir(r.R(0.f, 360.f)) * d, half(s * r.R(1.f, 1.7f), s, s * r.R(0.28f, 0.5f));
		if (s > 3.4f) { b.Boulder(m, at + Vec3(0.f, 0.f, s * 0.1f), half, static_cast<uint32_t>(i) + 3u, 8, 5); continue; }
		// Half a million of these lie about, so a chip is only what shows of it: a flat broken head and five sides that go into the ground.
		const float turn = r.R(0.f, 360.f), lean = r.R(-0.12f, 0.12f), top = half.z * 1.1f, tile = GetMat(m).tile;
		Vec3 head[5], foot[5];
		for (int k = 0; k < 5; ++k)
		{
			const Vec3 to = YawDir(72.f * static_cast<float>(k) + r.R(-20.f, 20.f)) * r.R(0.78f, 1.f), q = YawDir(turn) * (to.x * half.x) + YawRight(turn) * (to.y * half.y);
			head[k] = at + q * r.R(0.62f, 0.82f) + Vec3(0.f, 0.f, top * (1.f + lean * to.x) + s * 0.1f); foot[k] = at + q - Vec3(0.f, 0.f, s * 0.16f);
		}
		const auto T = [&](const Vec3& q) { return Vec2(q.x / tile, q.y / tile); };
		const auto Round = [&](const Vec3& q, float up) { return Norm(Flat(q - at) + Vec3(0.f, 0.f, up)); };
		for (int k = 0; k < 5; ++k)
		{
			const int n = (k + 1) % 5;
			b.Put(m, {foot[k], foot[n], head[n]}, {Round(foot[k], s * 0.2f), Round(foot[n], s * 0.2f), Round(head[n], s)}, {T(foot[k]), T(foot[n]), T(head[n])});
			b.Put(m, {foot[k], head[n], head[k]}, {Round(foot[k], s * 0.2f), Round(head[n], s), Round(head[k], s)}, {T(foot[k]), T(head[n]), T(head[k])});
			if (k > 0 && k < 4) { b.Put(m, {head[0], head[k], head[k + 1]}, {Round(head[0], s * 3.f), Round(head[k], s * 3.f), Round(head[k + 1], s * 3.f)}, {T(head[0]), T(head[k]), T(head[k + 1])}); }
		}
	}
}
/** Paving stones that frost and roots have lifted. */
void LooseSlabPiece(B& b)
{
	Rng r(6u);
	const float at[4][3] = {{0.f, 0.f, 1.f}, {92.f, 26.f, 0.8f}, {18.f, 84.f, 0.7f}, {-74.f, 58.f, 0.55f}};
	for (const auto& p : at) { b.Bevel(r.P(0.5f) ? Mat::Stone : Mat::StoneDark, {p[0], p[1], r.R(0.f, 3.f)}, {44.f * p[2] * r.R(0.9f, 1.1f), 36.f * p[2], 6.f}, {r.R(-5.f, 5.f), r.R(-24.f, 24.f), r.R(-5.f, 5.f)}, 1.8f); }
	Tuft(b, r, {48.f, 40.f, 0.f}, 11.f, 26.f, 2); Tuft(b, r, {-30.f, 40.f, 0.f}, 9.f, 18.f, 2);
}
void LitterPiece(B& b)
{
	Rng r(21u);
	for (int i = 0; i < 9; ++i)
	{
		const Vec3 u = YawDir(r.R(0.f, 360.f)) * r.R(20.f, 34.f), v = Cross(Vec3(0.f, 0.f, 1.f), u) + Vec3(0.f, 0.f, r.R(-1.f, 3.f));
		Card(b, Mat::Maple, YawDir(r.R(0.f, 360.f)) * r.R(0.f, 60.f) + Vec3(0.f, 0.f, 1.2f + 0.35f * static_cast<float>(i)), u, v, {0.f, 0.f, 3.f});
	}
}
void PotsPiece(B& b)
{
	Rng r(31u);
	for (int i = 0; i < 5; ++i)
	{
		const float k = i == 0 ? 1.7f : r.R(0.6f, 1.2f);
		const Vec3 at = i == 0 ? Vec3() : YawDir(78.f * static_cast<float>(i)) * r.R(40.f, 62.f);
		b.Lathe(i % 2 ? Mat::StoneDark : Mat::RoofRidge, at, {{13.f * k, 0.f}, {21.f * k, 14.f * k}, {23.f * k, 28.f * k}, {17.f * k, 42.f * k}, {11.f * k, 47.f * k}, {13.f * k, 52.f * k}, {10.f * k, 52.f * k}, {0.1f, 44.f * k}}, 24);
	}
}
/** A stone tower that rises out of the mist, with pines on its ledges. Seen from far away. */
void KarstPiece(B& b)
{
	Rng r(77u);
	b.SolidHull({{-3300.f, -3000.f, -3000.f}, {3300.f, -3000.f, -3000.f}, {3300.f, 3000.f, -3000.f}, {-3300.f, 3000.f, -3000.f}, {-1500.f, -1400.f, 15500.f}, {1500.f, -1400.f, 15500.f}, {1500.f, 1400.f, 15500.f}, {-1500.f, 1400.f, 15500.f}});
	const int kSeg = b.fine ? 144 : 48, kRings = b.fine ? 120 : 40;
	const float tall = 19500.f;
	// One stout tower with lower shoulders grown against it. Sheer sides, rounded heads, and no two sides alike.
	struct Lobe { Vec2 at; float foot, head, top; };
	const Lobe lobes[5] = {{{0.f, 0.f}, 2500.f, 1750.f, 16500.f}, {{1500.f, 900.f}, 2100.f, 1250.f, 12600.f}, {{-1700.f, 500.f}, 1900.f, 1050.f, 9300.f}, {{300.f, -1900.f}, 1800.f, 950.f, 6900.f}, {{-600.f, 1900.f}, 1500.f, 850.f, 4300.f}};
	const auto Reach = [&](float a, float z)
	{
		const Vec3 d = YawDir(a);
		float best = 0.f;
		for (const Lobe& l : lobes)
		{
			const float t = (z + 3000.f) / (l.top + 3000.f);
			if (t >= 1.f) { continue; }
			// The head rounds off over its last tenth or so.
			const float cap = Clamp((t - 0.84f) / 0.16f, 0.f, 1.f), w = Lerp(l.foot, l.head, std::pow(t, 0.55f)) * std::sqrt(std::max(0.f, 1.f - cap * cap));
			const float along = d.x * l.at.x + d.y * l.at.y, off = d.y * l.at.x - d.x * l.at.y, in = w * w - off * off;
			if (in > 0.f) { best = std::max(best, along + std::sqrt(in)); }
		}
		return best;
	};
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	for (int j = 0; j <= kRings; ++j)
	{
		const float t = static_cast<float>(j) / static_cast<float>(kRings), z = -3000.f + tall * t;
		for (int i = 0; i <= kSeg; ++i)
		{
			const float a = 360.f * static_cast<float>(i % kSeg) / static_cast<float>(kSeg);
			// Averaged over a few degrees and metres, so that lobes meet in a gully and not in a crease.
			float w = 0.f;
			for (int k = -2; k <= 2; ++k) { w += Reach(a + 3.f * static_cast<float>(k), z) * 0.14f + Reach(a, z + 130.f * static_cast<float>(k)) * 0.06f; }
			const Vec3 d = YawDir(a), on = d * w + Vec3(420.f * std::sin(z * 0.00019f), 300.f * std::sin(z * 0.00024f + 1.f), z);
			// Gullies that run down the face, broken blocks, and small stone.
			const float gully = Weathering({on.x * 1.25f, on.y * 1.25f, on.z * 0.14f}, 3600.f), block = Weathering({on.x, on.y, on.z * 0.6f}, 1500.f), small = Weathering(on * 1.9f, 500.f);
			const float hold = Smooth(0.f, 900.f, w);
			// Long cracks, cut where two slow noises cross their middle.
			const auto Crack = [&](float k, uint32_t seed, float wide) { return 1.f - Smooth(0.f, wide, std::fabs(Fbm(on.x * k + z * 0.00009f, on.y * k - z * 0.00007f, 3, seed) - 0.5f)); };
			const float cut = Crack(0.0011f, 821u, 0.055f) * 520.f + Crack(0.0026f, 822u, 0.07f) * 210.f;
			pos.push_back(on + d * ((gully * 1.5f + block * 0.9f + small * 0.8f - cut) * hold) + Vec3(0.f, 0.f, block * 0.6f * (1.f - hold)));
			uv.push_back({static_cast<float>(i) / static_cast<float>(kSeg) * 15.f, -z / 1150.f});
		}
	}
	// Closed round shape: shade it with its own surface normals.
	const auto G = [&](int c, int q) -> const Vec3& { return pos[static_cast<size_t>(std::clamp(q, 0, kRings) * (kSeg + 1) + (c + kSeg) % kSeg)]; };
	const auto N = [&](int c, int q) { Vec3 n = Norm(Cross(G(c + 1, q) - G(c - 1, q), G(c, q + 1) - G(c, q - 1)), {0.f, 0.f, 1.f}); return Dot(n, G(c, q) - Vec3(0.f, 0.f, G(c, q).z - 200.f)) < 0.f ? -n : n; };
	for (int j = 0; j < kRings; ++j)
	{
		for (int i = 0; i < kSeg; ++i)
		{
			const auto T = [&](int c, int q) { return uv[static_cast<size_t>(q * (kSeg + 1) + c)]; };
			b.Put(Mat::Rock, {G(i, j), G(i + 1, j), G(i + 1, j + 1)}, {N(i, j), N(i + 1, j), N(i + 1, j + 1)}, {T(i, j), T(i + 1, j), T(i + 1, j + 1)});
			b.Put(Mat::Rock, {G(i, j), G(i + 1, j + 1), G(i, j + 1)}, {N(i, j), N(i + 1, j + 1), N(i, j + 1)}, {T(i, j), T(i + 1, j + 1), T(i, j + 1)});
			const Vec3 n = N(i, j);
			// Pine takes hold on the heads and in patches down the gullies, never in rows.
			const float patch = Fbm(G(i, j).x * 0.0011f + G(i, j).z * 0.0005f, G(i, j).y * 0.0011f - G(i, j).z * 0.0004f, 3, 811u);
			if (b.fine && Len(G(i, j) - G(i + 1, j)) > 25.f && r.P(n.z > 0.45f ? 0.55f : n.z > 0.12f ? 0.75f * Smooth(0.46f, 0.60f, patch) : 0.10f * Smooth(0.52f, 0.62f, patch)))
			{
				// A small pine: three skirts of sprays, each shorter than the one below, and a tip.
				const float s = r.R(420.f, 980.f), turn = r.R(0.f, 120.f);
				const Vec3 at = G(i, j) - Vec3(0.f, 0.f, 80.f);
				for (int q = 0; q < 3; ++q)
				{
					const float h = 0.24f + 0.25f * static_cast<float>(q), out = s * (0.40f - 0.10f * static_cast<float>(q));
					for (int k = 0; k < 4; ++k)
					{
						const Vec3 o = YawDir(turn + 90.f * static_cast<float>(k) + 45.f * static_cast<float>(q) + r.R(-14.f, 14.f)), side = {-o.y, o.x, 0.f};
						Card(b, Mat::Needles, at + Vec3(0.f, 0.f, s * h) + o * (out * 0.5f), side * (out * 0.62f), o * (-out * 0.55f) + Vec3(0.f, 0.f, out * 0.34f), o * 0.6f + Vec3(0.f, 0.f, 1.f));
					}
				}
				Card(b, Mat::Needles, at + Vec3(0.f, 0.f, s * 0.86f), YawDir(turn) * (s * 0.10f), {0.f, 0.f, s * 0.16f}, {0.f, 0.f, 1.f});
				Card(b, Mat::Needles, at + Vec3(0.f, 0.f, s * 0.86f), YawDir(turn + 90.f) * (s * 0.10f), {0.f, 0.f, s * 0.16f}, {0.f, 0.f, 1.f});
			}
		}
	}
}

/** Grows a limb that wanders, forks, and ends in twigs. `leaf` is Count for a bare tree. */
void Grow(B& b, Rng& r, const Vec3& from, Vec3 dir, float len, float rad, int depth, Mat bark, Mat leaf, const Vec3& heart)
{
	std::vector<B::Knot> path{{from, rad}};
	const int n = depth > 2 ? 7 : 5;
	const float end = depth > 0 ? 0.62f : 0.15f;
	Vec3 p = from;
	for (int i = 1; i <= n; ++i)
	{
		dir = Norm(dir + Vec3(r.R(-1.f, 1.f), r.R(-1.f, 1.f), r.R(-0.7f, 0.9f)) * 0.24f);
		p += dir * (len / static_cast<float>(n));
		path.push_back({p, rad * Lerp(1.f, end, static_cast<float>(i) / static_cast<float>(n))});
	}
	// A bare tree is hundreds of twigs. They keep their way, with fewer points and sides on it.
	if (leaf == Mat::Count && depth < 2) { b.Limb(bark, {path[0], path[2], path.back()}, rad > 5.f ? 6 : 4); }
	else { b.Limb(bark, path, rad > 14.f ? 18 : rad > 5.f ? 10 : rad > 1.6f ? 6 : 3); }
	if (depth <= 1 && leaf != Mat::Count)
	{
		for (int i = 0; i < 5; ++i)
		{
			const Vec3 c = path[static_cast<size_t>(n - i % 3)].p + Vec3(r.R(-22.f, 22.f), r.R(-22.f, 22.f), r.R(-16.f, 16.f));
			const Vec3 u = Norm(Vec3(r.R(-1.f, 1.f), r.R(-1.f, 1.f), r.R(-0.35f, 0.35f))) * r.R(24.f, 38.f), v = Norm(Cross(u, Vec3(r.R(-0.6f, 0.6f), r.R(-0.6f, 0.6f), 1.f))) * Len(u);
			Card(b, leaf, c, u, v, Norm(c - heart));
		}
	}
	if (depth == 0) { return; }
	const int kids = depth > 3 ? 4 : 3;
	const float spin = r.R(0.f, 360.f);
	for (int i = 0; i < kids; ++i)
	{
		const size_t at = static_cast<size_t>(i == 0 ? n : std::max(2, n - 1 - i % 3));
		const Vec3 side = Norm(Cross(dir, Vec3(0.21f, 0.33f, 0.91f))), up = Cross(dir, side);
		const float a = (spin + 360.f * static_cast<float>(i) / static_cast<float>(kids) + r.R(-25.f, 25.f)) * kDeg, lean = i == 0 ? 0.30f : r.R(0.65f, 1.05f);
		const Vec3 out = Norm(dir + (side * std::cos(a) + up * std::sin(a)) * lean + Vec3(0.f, 0.f, 0.12f));
		Grow(b, r, path[at].p, out, len * r.R(0.62f, 0.82f), path[at].w * (i == 0 ? 0.92f : 0.66f), depth - 1, bark, leaf, heart);
	}
}
/** Surface roots, so a trunk does not leave the ground like a pole. */
void Roots(B& b, Rng& r, Mat bark, float rad, float z = 0.f)
{
	for (int i = 0; i < 7; ++i)
	{
		const Vec3 d = YawDir(51.4f * static_cast<float>(i) + r.R(-16.f, 16.f)), s = YawRight(51.4f * static_cast<float>(i)) * r.R(-0.5f, 0.5f);
		b.Limb(bark, {{d * (rad * 0.5f) + Vec3(0.f, 0.f, z + rad * 1.5f), rad * 0.42f}, {d * (rad * 1.3f) + Vec3(0.f, 0.f, z + rad * 0.55f), rad * 0.36f}, {(d + s * 0.4f) * (rad * 2.4f) + Vec3(0.f, 0.f, z + rad * 0.05f), rad * 0.24f}, {(d + s) * (rad * 3.6f) - Vec3(0.f, 0.f, rad * 0.5f - z), rad * 0.10f}}, 10);
	}
}

/** Drooping boughs in loose whorls, each a branch with sprays of needles along it. */
void FineCedar(B& b, float h, float spread, int tiers)
{
	Rng r(static_cast<uint32_t>(h) + 9u);
	std::vector<B::Knot> trunk;
	for (int i = 0; i <= 12; ++i) { const float t = static_cast<float>(i) / 12.f; trunk.push_back({{std::sin(t * 5.f) * h * 0.006f, std::cos(t * 4.f) * h * 0.005f, Lerp(-120.f, h * 0.99f, t)}, h * Lerp(0.027f, 0.003f, std::pow(t, 0.85f))}); }
	b.Limb(Mat::Bark, trunk, 20);
	Roots(b, r, Mat::Bark, h * 0.026f);
	const int whorls = tiers * 3;
	for (int i = 0; i < whorls; ++i)
	{
		const float t = static_cast<float>(i) / static_cast<float>(whorls), z = Lerp(h * 0.20f, h * 0.97f, t), w = spread * std::pow(1.f - t, 0.8f) + spread * 0.07f;
		const int n = 5;
		for (int k = 0; k < n; ++k)
		{
			const float a = 360.f * static_cast<float>(k) / static_cast<float>(n) + 137.5f * static_cast<float>(i) + r.R(-18.f, 18.f), len = w * r.R(0.65f, 1.1f);
			const Vec3 d = YawDir(a), s = YawRight(a);
			const auto On = [&](float q) { return d * (len * q) + s * (len * 0.07f * std::sin(q * 4.f)) + Vec3(0.f, 0.f, z + len * (0.12f * q - 0.42f * q * q)); };
			b.Limb(Mat::Bark, {{On(0.f), h * 0.0036f + 0.6f}, {On(0.35f), h * 0.0028f + 0.5f}, {On(0.7f), h * 0.0016f + 0.4f}, {On(1.f), 0.5f}}, 5);
			const int cards = std::max(3, static_cast<int>(len / 26.f));
			for (int c = 0; c < cards; ++c)
			{
				const float q = Lerp(0.22f, 1.02f, static_cast<float>(c) / static_cast<float>(cards - 1)), e = c % 2 ? 1.f : -1.f, size = r.R(24.f, 38.f) * (0.65f + 0.5f * (1.f - q)) * Clamp(h / 900.f, 0.7f, 1.5f);
				const Vec3 dir = Norm(d * 0.6f + s * (e * 0.8f) - Vec3(0.f, 0.f, 0.30f)), flat = Norm(Cross(dir, Vec3(0.f, 0.f, 1.f) + d * r.R(-0.3f, 0.3f)));
				Card(b, Mat::Needles, On(q) + dir * (size * 0.8f), flat * size, dir * size, Norm(d * 0.6f + Vec3(0.f, 0.f, 0.9f)));
				Card(b, Mat::Needles, On(q) + d * (size * 0.5f), Norm(flat + Vec3(0.f, 0.f, e * 0.9f)) * (size * 0.8f), Norm(d + s * (e * 0.25f) - Vec3(0.f, 0.f, 0.2f)) * size, Norm(d * 0.6f + Vec3(0.f, 0.f, 0.9f)));
			}
		}
	}
}

void Tree(B& b, float h, float spread, int tiers, Mat leaf)
{
	if (b.fine) { FineCedar(b, h, spread, tiers); }
	else { b.Tube(Mat::Bark, {0.f, 0.f, -120.f}, {0.f, 0.f, h * 0.92f}, h * 0.026f, h * 0.006f, 8); }
	b.SolidBox({0.f, 0.f, h * 0.3f}, {h * 0.02f, h * 0.02f, h * 0.3f + 60.f}, {}, ST_Rough);
	Rng r(static_cast<uint32_t>(h));
	for (int i = 0; i < tiers && !b.fine; ++i)
	{
		const float t = static_cast<float>(i) / static_cast<float>(tiers), z = Lerp(h * 0.22f, h * 0.97f, t), w = spread * (1.f - t * 0.88f);
		// Ragged skirts of boughs rather than clean cones.
		const int n = 9;
		for (int k = 0; k < n; ++k)
		{
			const float a = 360.f * (static_cast<float>(k) + r.R(-0.3f, 0.3f)) / static_cast<float>(n) + t * 200.f, len = w * r.R(0.72f, 1.1f);
			const Vec3 d = YawDir(a), s = YawRight(a) * (len * 0.42f);
			const Vec3 root(0.f, 0.f, z + h * 0.05f), tip = d * len + Vec3(0.f, 0.f, z - len * 0.36f), mid = d * (len * 0.62f) + Vec3(0.f, 0.f, z - len * 0.08f);
			b.Tri(leaf, root, mid - s, tip, d + Vec3(0.f, 0.f, 1.4f)); b.Tri(leaf, root, mid + s, tip, d + Vec3(0.f, 0.f, 1.4f));
			b.Tri(leaf, root, mid - s, tip, -d - Vec3(0.f, 0.f, 1.4f)); b.Tri(leaf, root, mid + s, tip, -d - Vec3(0.f, 0.f, 1.4f));
		}
	}
}
void MapleTree(B& b)
{
	b.SolidBox({10.f, 0.f, 110.f}, {22.f, 22.f, 150.f}, {}, ST_Rough);
	Rng r(41u);
	if (b.fine)
	{
		b.Limb(Mat::Bark, {{{0.f, 0.f, -100.f}, 34.f}, {{-3.f, 2.f, 20.f}, 28.f}, {{4.f, -4.f, 90.f}, 24.f}, {{16.f, 4.f, 170.f}, 22.f}, {{30.f, 10.f, 240.f}, 20.f}}, 20);
		Roots(b, r, Mat::Bark, 27.f);
		for (int i = 0; i < 5; ++i) { Grow(b, r, {30.f, 10.f, 225.f}, Norm(YawDir(72.f * static_cast<float>(i) + r.R(-20.f, 20.f)) + Vec3(0.f, 0.f, r.R(0.5f, 1.1f))), r.R(120.f, 165.f), r.R(9.f, 13.f), 3, Mat::Bark, Mat::Maple, {30.f, 10.f, 330.f}); }
		return;
	}
	b.Tube(Mat::Bark, {0.f, 0.f, -100.f}, {30.f, 10.f, 240.f}, 34.f, 22.f, 8);
	for (int i = 0; i < 6; ++i)
	{
		const Vec3 e = Vec3(30.f, 10.f, 240.f) + YawDir(60.f * static_cast<float>(i) + r.R(-20.f, 20.f)) * r.R(160.f, 260.f) + Vec3(0.f, 0.f, r.R(90.f, 240.f));
		b.Tube(Mat::Bark, {30.f, 10.f, 235.f}, e, 16.f, 5.f, 6);
		for (int k = 0; k < 26; ++k)
		{
			const Vec3 c = e + Vec3(r.R(-150.f, 150.f), r.R(-150.f, 150.f), r.R(-60.f, 80.f));
			const Vec3 u = YawDir(r.R(0.f, 360.f)) * r.R(34.f, 58.f), v = Vec3(-u.y, u.x, r.R(-22.f, 22.f));
			b.Quad(Mat::Maple, c - u, c - v * 0.8f, c + u, c + v * 0.8f, {0.f, 0.f, 1.f});
			b.Quad(Mat::Maple, c - u, c - v * 0.8f, c + u, c + v * 0.8f, {0.f, 0.f, -1.f});
		}
	}
}
void DeadTreePiece(B& b)
{
	Rng r(9u);
	if (b.fine)
	{
		B bare;
		bare.Tube(Mat::DeadBark, {0.f, 0.f, -100.f}, {20.f, 0.f, 420.f}, 58.f, 30.f, 9, true);
		b.solids = bare.solids;
		b.Limb(Mat::DeadBark, {{{0.f, 0.f, -100.f}, 62.f}, {{-6.f, 4.f, 40.f}, 52.f}, {{8.f, -8.f, 170.f}, 43.f}, {{4.f, 8.f, 300.f}, 36.f}, {{20.f, 0.f, 420.f}, 30.f}}, 26);
		Roots(b, r, Mat::DeadBark, 50.f);
		for (int i = 0; i < 6; ++i) { Grow(b, r, {14.f, 0.f, 250.f + 32.f * static_cast<float>(i)}, Norm(YawDir(137.f * static_cast<float>(i)) + Vec3(0.f, 0.f, r.R(0.35f, 1.2f))), r.R(150.f, 210.f), r.R(13.f, 20.f), 4, Mat::DeadBark, Mat::Count, {}); }
		return;
	}
	b.Tube(Mat::DeadBark, {0.f, 0.f, -100.f}, {20.f, 0.f, 420.f}, 58.f, 30.f, 9, true);
	for (int i = 0; i < 7; ++i) { const float z = 200.f + 34.f * static_cast<float>(i); const Vec3 s(14.f, 0.f, z), e = s + YawDir(51.f * static_cast<float>(i)) * r.R(120.f, 230.f) + Vec3(0.f, 0.f, r.R(60.f, 190.f)); b.Tube(Mat::DeadBark, s, e, 14.f, 3.f, 6); b.Tube(Mat::DeadBark, Mix(s, e, 0.6f), Mix(s, e, 0.6f) + YawDir(51.f * static_cast<float>(i) + 60.f) * 70.f + Vec3(0.f, 0.f, 50.f), 6.f, 1.f, 5); }
}
/** Faceted stone built from a noisy ball, with a hull that follows it. */
void Stone(B& b, const Vec3& r, uint32_t seed, Mat m, const Vec3& at = {}, int seg = 12, int rings = 8, bool solid = true)
{
	std::vector<Vec3> grid;
	if (b.fine) { b.Boulder(m, at, r * 1.06f, seed, std::max(r.x, r.y) > 150.f ? 72 : 40, std::max(r.x, r.y) > 150.f ? 46 : 26); }
	for (int j = 0; j <= rings; ++j)
	{
		const float ph = kPi * static_cast<float>(j) / static_cast<float>(rings);
		for (int i = 0; i <= seg; ++i)
		{
			const float th = 2.f * kPi * static_cast<float>(i % seg) / static_cast<float>(seg);
			const float n = 0.74f + 0.4f * Hash2(j == 0 || j == rings ? 0 : i % seg, j, seed);
			grid.push_back(at + Vec3(std::sin(ph) * std::cos(th) * r.x, std::sin(ph) * std::sin(th) * r.y, std::cos(ph) * r.z) * n);
		}
	}
	const int cols = seg + 1;
	for (int j = 0; j < rings && !b.fine; ++j)
	{
		for (int i = 0; i < seg; ++i)
		{
			const auto G = [&](int c, int q) { return grid[static_cast<size_t>(q * cols + c)]; };
			const Vec3 f = G(i, j) + G(i + 1, j + 1) - at * 2.f;
			b.Tri(m, G(i, j), G(i + 1, j), G(i, j + 1), f);
			b.Tri(m, G(i + 1, j), G(i + 1, j + 1), G(i, j + 1), f);
		}
	}
	if (solid)
	{
		std::vector<Vec3> pts;
		for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(60.f * static_cast<float>(i)); pts.push_back(at + Vec3(d.x * r.x * 0.62f, d.y * r.y * 0.62f, r.z * 0.6f)); pts.push_back(at + Vec3(d.x * r.x * 0.86f, d.y * r.y * 0.86f, -r.z * 0.4f)); }
		b.SolidHull(pts, ST_Rough);
	}
}
/** Climbable crag: stacked blocks with ledges, 24 m tall. */
void CliffPiece(B& b)
{
	const float w[5] = {1150.f, 1040.f, 900.f, 790.f, 640.f};
	float z = -kDeep;
	for (int i = 0; i < 5; ++i)
	{
		const float h = i == 0 ? 460.f + kDeep : 480.f;
		const Vec3 c(-40.f * static_cast<float>(i), (i % 2 ? 50.f : -40.f), z + h * 0.5f);
		b.Box(Mat::Rock, c, {w[i] * 0.62f, w[i], h * 0.5f}, {0.f, (i % 2 ? 5.f : -4.f), 0.f}, true, ST_Rough);
		if (!b.fine) b.Box(Mat::StoneMoss, c + Vec3(0.f, 0.f, h * 0.5f + 3.f), {w[i] * 0.6f, w[i] * 0.97f, 6.f}, {0.f, (i % 2 ? 5.f : -4.f), 0.f}, false);
		z += h;
	}
	for (int i = 0; i < 6; ++i) { Stone(b, {260.f, 300.f, 330.f}, 70u + static_cast<uint32_t>(i), Mat::Rock, {520.f - 90.f * static_cast<float>(i % 3), -900.f + 360.f * static_cast<float>(i), 60.f + 160.f * static_cast<float>(i % 3)}, 9, 6, false); }
}
void ToriiPiece(B& b)
{
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodRed, {0.f, s * 260.f, -80.f}, {0.f, s * 236.f, 520.f}, 24.f, 20.f, 10, true); b.Tube(Mat::StoneDark, {0.f, s * 262.f, -60.f}, {0.f, s * 260.f, 50.f}, 34.f, 30.f, 10); }
	b.Box(Mat::WoodRed, {0.f, 0.f, 440.f}, {12.f, 300.f, 16.f}, {}, true, ST_Beam);
	b.Box(Mat::WoodRed, {0.f, 0.f, 530.f}, {24.f, 370.f, 18.f}, {}, true, ST_Rough);
	b.Box(Mat::RoofTile, {0.f, 0.f, 558.f}, {36.f, 390.f, 9.f}, {}, false);
	b.Tube(Mat::Rope, {14.f, -230.f, 420.f}, {14.f, 230.f, 420.f}, 11.f, 11.f, 8);
}
/** The seated colossus with a planted sword, seen across the river in the first reference. 60 m. */
void StatuePiece(B& b)
{
	const Mat m = Mat::StoneMoss, d = Mat::Rock;
	b.Box(d, {0.f, 0.f, 200.f - kDeep}, {1700.f, 1900.f, 400.f + kDeep}, {}, true, ST_Rough);
	b.Box(m, {-300.f, 0.f, 1100.f}, {1000.f, 1250.f, 520.f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f})
	{
		b.Tube(m, {-200.f, s * 700.f, 1500.f}, {1150.f, s * 760.f, 1450.f}, 420.f, 340.f, 10, true, true, ST_Rough);
		b.Tube(m, {1150.f, s * 760.f, 1500.f}, {1100.f, s * 760.f, 500.f}, 330.f, 360.f, 10, true, true, ST_Rough);
		b.Tube(m, {-250.f, s * 1080.f, 3650.f}, {250.f, s * 1050.f, 2500.f}, 330.f, 250.f, 10, true, true, ST_Rough);
		b.Tube(m, {250.f, s * 1050.f, 2550.f}, {1150.f, s * 260.f, 2500.f}, 240.f, 170.f, 10, true, true, ST_Rough);
		b.Ball(m, {-250.f, s * 1050.f, 3650.f}, {380.f, 380.f, 340.f}, 12, 8);
		b.Ball(m, {1210.f, s * 170.f, 2520.f}, {190.f, 210.f, 170.f}, 10, 7);
	}
	b.Lathe(m, {-300.f, 0.f, 1500.f}, {{980.f, 0.f}, {900.f, 700.f}, {960.f, 1500.f}, {900.f, 2100.f}, {420.f, 2450.f}, {300.f, 2650.f}}, 16);
	b.SolidHull({{500.f, -800.f, 1500.f}, {500.f, 800.f, 1500.f}, {-1100.f, -800.f, 1500.f}, {-1100.f, 800.f, 1500.f}, {350.f, -900.f, 3700.f}, {350.f, 900.f, 3700.f}, {-950.f, -900.f, 3700.f}, {-950.f, 900.f, 3700.f}}, ST_Rough);
	b.Ball(m, {-160.f, 0.f, 4550.f}, {430.f, 400.f, 540.f}, 16, 12);
	b.SolidBox({-160.f, 0.f, 4500.f}, {330.f, 310.f, 450.f}, {}, ST_Rough);
	b.Ball(d, {-300.f, 0.f, 4850.f}, {480.f, 460.f, 380.f}, 14, 8);
	b.Box(d, {270.f, 0.f, 4660.f}, {40.f, 250.f, 34.f}, {}, false); // brow
	b.Box(d, {262.f, 0.f, 4520.f}, {50.f, 46.f, 110.f}, {}, false);
	b.Tube(d, {-560.f, 0.f, 5000.f}, {-760.f, 0.f, 5350.f}, 200.f, 120.f, 10);
	// The planted sword.
	b.Box(m, {1330.f, 0.f, 1400.f}, {60.f, 150.f, 1150.f}, {}, true, ST_Rough);
	b.Box(m, {1330.f, 0.f, 2590.f}, {110.f, 420.f, 60.f}, {}, true, ST_Rough);
	b.Tube(m, {1330.f, 0.f, 2600.f}, {1330.f, 0.f, 3250.f}, 80.f, 90.f, 10, true, true, ST_Rough);
}
void WaterfallPiece(B& b)
{
	for (int i = 0; i < 5; ++i)
	{
		const float y = -300.f + 150.f * static_cast<float>(i), x = 20.f * static_cast<float>(i % 2);
		b.Quad(Mat::Water, {x, y - 85.f, 0.f}, {x, y + 85.f, 0.f}, {x + 220.f, y + 105.f, -3000.f}, {x + 220.f, y - 105.f, -3000.f}, {1.f, 0.f, 0.f});
	}
	for (int i = 0; i < 6; ++i) { b.Ball(Mat::Snow, {240.f + 40.f * static_cast<float>(i % 2), -330.f + 130.f * static_cast<float>(i), -2980.f}, {120.f, 110.f, 70.f}, 8, 5); }
}
void WaterSheet(B& b) { b.Quad(Mat::Water, {-6400.f, -6400.f, 0.f}, {6400.f, -6400.f, 0.f}, {6400.f, 6400.f, 0.f}, {-6400.f, 6400.f, 0.f}, {0.f, 0.f, 1.f}); }
/** A stream of lava from high on the Ash mountain to a pool behind the Saint's crucible. It is made to the shape of the ground there, so it stands in one place only (kLavaX, kLavaY). */
void LavaSheet(B& b)
{
	const Vec3 base(kLavaX * kM, kLavaY * kM, 0.f);
	const float foot = World::Height(base.x, base.y);
	// The ground as the land mesh draws it, between vertices two metres apart.
	const auto Ground = [](float x, float y)
	{
		const float fx = std::floor((x - kMapSouth) / kGrid), fy = std::floor((y - kMapWest) / kGrid), x0 = kMapSouth + fx * kGrid, y0 = kMapWest + fy * kGrid, tx = (x - x0) / kGrid, ty = (y - y0) / kGrid;
		const float p = World::Height(x0, y0), q = World::Height(x0 + kGrid, y0), r = World::Height(x0, y0 + kGrid), s = World::Height(x0 + kGrid, y0 + kGrid);
		return tx + ty <= 1.f ? p + (q - p) * tx + (r - p) * ty : s + (r - s) * (1.f - tx) + (q - s) * (1.f - ty);
	};
	// Downhill from the spring, with some of its own momentum, to the pool.
	std::vector<Vec3> way;
	Vec3 at = base, go(-0.7f, 0.7f, 0.f);
	for (int i = 0; i < 140; ++i)
	{
		way.push_back(at);
		if (Dist2D(at, Vec3(430.f, -1260.f, 0.f) * kM) < 29.f * kM) { break; }
		const float e = 700.f;
		const Vec3 fall = Norm(Vec3(World::Height(at.x - e, at.y) - World::Height(at.x + e, at.y), World::Height(at.x, at.y - e) - World::Height(at.x, at.y + e), 0.f));
		go = Norm(go * 0.6f + fall * 0.4f);
		at = at + go * 150.f;
	}
	constexpr int cols = 9;
	const int rows = static_cast<int>(way.size());
	const float tile = GetMat(Mat::Lava).tile;
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	float walked = 0.f;
	for (int i = 0; i < rows; ++i)
	{
		const size_t k = static_cast<size_t>(i);
		const Vec3 d = Norm(way[static_cast<size_t>(std::min(i + 1, rows - 1))] - way[static_cast<size_t>(std::max(i - 1, 0))]), side(-d.y, d.x, 0.f);
		const float u = static_cast<float>(i) / static_cast<float>(rows - 1);
		if (i > 0) { walked += std::hypot(Dist2D(way[k], way[k - 1]), Ground(way[k].x, way[k].y) - Ground(way[k - 1].x, way[k - 1].y)); }
		// Narrow at the spring, a little uneven on the way, wide in the pool.
		float half = Lerp(110.f, 300.f, Smooth(0.f, 0.3f, u)) * (1.f + 0.22f * std::sin(u * 31.f) + 0.12f * std::sin(u * 73.f));
		// The pool: wide, and round at its foot.
		const float left = static_cast<float>(rows - 1 - i) * 150.f, round = 760.f;
		half = std::max(half * Smooth(0.f, 500.f, left), std::sqrt(std::max(0.f, round * round - (round - left) * (round - left))));
		for (int j = 0; j < cols; ++j)
		{
			const float v = static_cast<float>(j) / static_cast<float>(cols - 1) * 2.f - 1.f;
			const Vec3 q = way[k] + side * (half * v);
			// Full in the middle, and its edge goes under the ground.
			pos.push_back({q.x - base.x, q.y - base.y, Ground(q.x, q.y) - foot + 62.f * (1.f - v * v) * Smooth(0.f, 300.f, left) - 14.f});
			uv.push_back({half * v / tile, -walked / tile});
		}
	}
	b.Sheet(Mat::Lava, pos, uv, cols, rows, {0.f, 0.f, 1.f});
}
/** Hull with a deck and one battened sail. `heel` tilts the wrecks. */
void JunkOf(B& b, bool wreck)
{
	const Rot r{wreck ? 7.f : 0.f, 0.f, wreck ? 13.f : 0.f};
	const Mat3 m = Mat3::From(r);
	const float L = 1150.f, W = 330.f;
	const auto P = [&](float x, float y, float z) { return m.Apply({x, y, z}); };
	std::vector<Vec3> grid;
	const int cols = 13, rows = 6;
	for (int j = 0; j < rows; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const float a = 2.f * kPi * static_cast<float>(i % (cols - 1)) / static_cast<float>(cols - 1), d = static_cast<float>(j) / static_cast<float>(rows - 1);
			const float cx = std::cos(a), cy = std::sin(a), keel = 1.f - 0.62f * d * d;
			grid.push_back(P(cx * L * (1.f - 0.2f * d), cy * W * keel * (1.f - 0.25f * cx * cx), 170.f + 150.f * cx * cx - d * (330.f + 150.f * cx * cx)));
		}
	}
	b.Smoothed(Mat::WoodDark, grid, cols, rows, P(0.f, 0.f, 0.f));
	b.Box(Mat::WoodDark, P(0.f, 0.f, 140.f), {900.f, 262.f, 12.f}, r);
	b.SolidHull({P(-980.f, -200.f, 128.f), P(-980.f, 200.f, 128.f), P(980.f, -200.f, 128.f), P(980.f, 200.f, 128.f), P(-700.f, -160.f, -140.f), P(-700.f, 160.f, -140.f), P(700.f, -160.f, -140.f), P(700.f, 160.f, -140.f)}, ST_Rough);
	b.Box(Mat::WoodRed, P(-640.f, 0.f, 270.f), {190.f, 210.f, 120.f}, r, true, ST_Rough);
	b.Tube(Mat::WoodDark, P(120.f, 0.f, 150.f), P(120.f, 0.f, 1500.f), 24.f, 14.f, 8, true, true, ST_Rough);
	std::vector<Vec3> sail;
	for (int i = 0; i <= 7; ++i) { const float t = static_cast<float>(i) / 7.f; sail.push_back(P(150.f + 60.f * std::sin(t * kPi), 0.f, Lerp(1420.f, 420.f, t))); if (wreck && i > 4) { break; } }
	b.Cloth(Mat::Sail, sail, m.y, 760.f);
	for (const Vec3& s : sail) { b.Tube(Mat::WoodDark, s - m.y * 390.f, s + m.y * 390.f, 6.f, 6.f, 5); }
	b.SolidBox(P(120.f, 0.f, 1430.f), {14.f, 380.f, 10.f}, r, ST_Beam);
	if (!wreck) { b.Lantern(P(-860.f, 0.f, 470.f), 2.f); b.Lantern(P(900.f, 0.f, 440.f), 1.6f); }
}
/** Four crossed cards. The material draws moving flames on them, from the foot to the tip. */
void Fire(B& b, Mat m, const Vec3& at, float wide, float tall)
{
	for (int i = 0; i < 4; ++i)
	{
		const Vec3 u = YawDir(20.f + 45.f * static_cast<float>(i)) * wide;
		Card(b, m, at + Vec3(0.f, 0.f, tall * 0.5f), u, {0.f, 0.f, tall * 0.5f}, {0.f, 0.f, 1.f});
	}
}
void TorchPiece(B& b)
{
	b.Tube(Mat::StoneDark, {0.f, 0.f, -40.f}, {0.f, 0.f, 120.f}, 26.f, 18.f, 8, true);
	b.Lathe(Mat::Bronze, {0.f, 0.f, 120.f}, {{16.f, 0.f}, {44.f, 26.f}, {48.f, 44.f}, {40.f, 40.f}}, 12);
	b.glows.push_back({{0.f, 0.f, 200.f}, 1100.f, false});
	Fire(b, Mat::Flame, {0.f, 0.f, 146.f}, 52.f, 150.f);
}
void Bollard(B& b) { b.Tube(Mat::WoodDark, {0.f, 0.f, -60.f}, {0.f, 0.f, 76.f}, 16.f, 15.f, 8, true); b.Tube(Mat::Rope, {0.f, 0.f, 44.f}, {0.f, 0.f, 62.f}, 20.f, 20.f, 8); }
void FurnacePiece(B& b)
{
	Plinth(b, 640.f, 640.f, 60.f, Mat::Basalt);
	b.Lathe(Mat::StoneDark, {0.f, 0.f, 60.f}, {{560.f, 0.f}, {540.f, 300.f}, {440.f, 700.f}, {330.f, 1000.f}, {300.f, 1500.f}, {330.f, 1560.f}}, 18);
	std::vector<Vec3> lo, hi;
	for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(60.f * static_cast<float>(i)); lo.push_back(d * 555.f + Vec3(0.f, 0.f, 60.f)); lo.push_back(d * 430.f + Vec3(0.f, 0.f, 760.f)); hi.push_back(d * 430.f + Vec3(0.f, 0.f, 760.f)); hi.push_back(d * 310.f + Vec3(0.f, 0.f, 1620.f)); }
	b.SolidHull(lo, ST_Rough); b.SolidHull(hi, ST_Rough);
	for (int i = 0; i < 4; ++i) { const float z = 380.f + 300.f * static_cast<float>(i), r = i == 0 ? 556.f : i == 1 ? 480.f : i == 2 ? 370.f : 344.f; b.Tube(Mat::Bronze, {0.f, 0.f, z}, {0.f, 0.f, z + 26.f}, r, r, 18); b.SolidBox({0.f, 0.f, z + 13.f}, {r * 0.86f, r * 0.86f, 13.f}, {}, ST_Rough); }
	b.Box(Mat::Lava, {552.f, 0.f, 210.f}, {16.f, 130.f, 120.f}, {}, false);
	b.Box(Mat::Basalt, {566.f, 0.f, 350.f}, {30.f, 180.f, 26.f}, {}, false);
}
void ChimneyPiece(B& b)
{
	b.Tube(Mat::StoneDark, {0.f, 0.f, -kDeep}, {0.f, 0.f, 2200.f}, 190.f, 120.f, 12, true, true, ST_Rough);
	for (int i = 0; i < 6; ++i) { const float z = 300.f + 350.f * static_cast<float>(i), r = Lerp(190.f, 120.f, (z + kDeep) / (2200.f + kDeep)) + 14.f; b.Tube(Mat::Bronze, {0.f, 0.f, z}, {0.f, 0.f, z + 24.f}, r, r, 12); }
	b.Tube(Mat::Lava, {0.f, 0.f, 2201.f}, {0.f, 0.f, 2206.f}, 100.f, 100.f, 12);
}
void RailPiece(B& b) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::Steel, {0.f, s * 60.f, 10.f}, {500.f, 5.f, 8.f}, {}, false); } for (int i = 0; i < 8; ++i) { b.Box(Mat::WoodDark, {-440.f + 125.f * static_cast<float>(i), 0.f, 0.f}, {14.f, 90.f, 8.f}, {}, false); } }
void MirrorFloor(B& b)
{
	b.Box(Mat::Mirror, {0.f, 0.f, -20.f}, {1700.f, 1700.f, 22.f}, {}, true, ST_Mirror | ST_NoClimb);
	for (int i = 0; i < 12; ++i) { const Vec3 p = YawDir(30.f * static_cast<float>(i)) * 1500.f; b.Box(Mat::StoneDark, p + Vec3(0.f, 0.f, 260.f), {24.f, 60.f, 260.f}, {0.f, 30.f * static_cast<float>(i), 0.f}); b.Box(Mat::Mirror, p - Norm(p) * 26.f + Vec3(0.f, 0.f, 260.f), {3.f, 48.f, 220.f}, {0.f, 30.f * static_cast<float>(i), 0.f}, false); }
}
void ShrinePiece(B& b)
{
	b.Tube(Mat::StoneMoss, {0.f, 0.f, -200.f}, {0.f, 0.f, 20.f}, 330.f, 300.f, 8, true);
	b.Tube(Mat::Stone, {0.f, 0.f, 20.f}, {0.f, 0.f, 44.f}, 210.f, 200.f, 8, true);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodRed, {-120.f, s * 130.f, 40.f}, {-120.f, s * 120.f, 400.f}, 13.f, 11.f, 8, true); }
	b.Box(Mat::WoodRed, {-120.f, 0.f, 360.f}, {8.f, 160.f, 10.f}, {}, false);
	b.Box(Mat::RoofTile, {-120.f, 0.f, 412.f}, {40.f, 200.f, 12.f}, {}, false);
	b.Lathe(Mat::Bronze, {-120.f, 0.f, 190.f}, {{64.f, 0.f}, {60.f, 16.f}, {50.f, 60.f}, {38.f, 104.f}, {10.f, 122.f}, {4.f, 170.f}}, 16);
	b.glows.push_back({{60.f, 0.f, 130.f}, 800.f, false, true});
	Fire(b, Mat::SoulFlame, {60.f, 0.f, 44.f}, 44.f, 130.f);
	b.Lathe(Mat::StoneDark, {60.f, 0.f, 40.f}, {{42.f, 0.f}, {46.f, 14.f}, {38.f, 18.f}}, 12);
}
void HiddenShrine(B& b)
{
	b.Tube(Mat::StoneMoss, {0.f, 0.f, -40.f}, {0.f, 0.f, 14.f}, 70.f, 64.f, 7, true);
	b.Box(Mat::StoneMoss, {-14.f, 0.f, 60.f}, {22.f, 34.f, 48.f});
	b.Box(Mat::RoofTile, {-14.f, 0.f, 116.f}, {36.f, 50.f, 7.f}, {}, false);
	b.Ball(Mat::SpiritGold, {24.f, 0.f, 44.f}, {11.f, 11.f, 14.f}, 8, 6);
}
void LookoutPiece(B& b)
{
	b.Box(Mat::StoneMoss, {0.f, 0.f, 10.f - 100.f}, {240.f, 240.f, 110.f}, {}, true, ST_Rough);
	b.Tube(Mat::WoodDark, {0.f, -90.f, 20.f}, {0.f, -90.f, 330.f}, 9.f, 8.f, 8, true);
	b.Cloth(Mat::ClothTeal, {{0.f, -90.f, 322.f}, {60.f, -88.f, 300.f}, {130.f, -90.f, 310.f}, {200.f, -84.f, 286.f}}, {0.f, 0.f, 1.f}, 46.f);
	b.Tube(Mat::Bronze, {30.f, 50.f, 20.f}, {30.f, 50.f, 110.f}, 6.f, 6.f, 6);
	b.Tube(Mat::Bronze, {-10.f, 50.f, 104.f}, {80.f, 50.f, 128.f}, 11.f, 15.f, 10);
}
void RegionBell(B& b)
{
	b.Box(Mat::StoneMoss, {0.f, 0.f, 20.f - 160.f}, {420.f, 420.f, 180.f}, {}, true, ST_Rough);
	for (const float x : {-1.f, 1.f}) { for (const float y : {-1.f, 1.f}) { b.Tube(Mat::WoodRed, {x * 270.f, y * 270.f, 40.f}, {x * 240.f, y * 240.f, 660.f}, 24.f, 20.f, 8, true, true, ST_Rough); } }
	b.Box(Mat::WoodDark, {0.f, 0.f, 620.f}, {260.f, 16.f, 18.f}, {}, false);
	b.Lathe(Mat::Bronze, {0.f, 0.f, 230.f}, {{170.f, 0.f}, {164.f, 34.f}, {136.f, 140.f}, {122.f, 250.f}, {96.f, 320.f}, {30.f, 352.f}, {10.f, 390.f}}, 22);
	b.SolidBox({0.f, 0.f, 410.f}, {110.f, 110.f, 175.f});
	b.Roof({0.f, 0.f, 660.f}, 430.f, 430.f, 300.f, 30.f, 60.f);
}
/** Floating rock with a level top. Top is at the origin. */
void IslandPiece(B& b)
{
	std::vector<Vec3> grid;
	const int cols = 17, rows = 7;
	for (int j = 0; j < rows; ++j)
	{
		const float d = static_cast<float>(j) / static_cast<float>(rows - 1), rad = 1000.f * std::pow(1.f - d, 0.62f) + 6.f;
		for (int i = 0; i < cols; ++i) { const Vec3 p = YawDir(360.f * static_cast<float>(i % (cols - 1)) / static_cast<float>(cols - 1)) * (rad * (j == 0 ? 1.f : 0.8f + 0.42f * Hash2(i % (cols - 1), j, 5u))); grid.push_back({p.x, p.y, -1500.f * d * (0.86f + 0.2f * Hash2(i % (cols - 1), j, 8u))}); }
	}
	b.Smoothed(Mat::Rock, grid, cols, rows, {0.f, 0.f, -400.f});
	for (int i = 0; i + 1 < cols; ++i) { b.Tri(Mat::Cobble, {}, grid[static_cast<size_t>(i)], grid[static_cast<size_t>(i + 1)], {0.f, 0.f, 1.f}); }
	std::vector<Vec3> pts;
	for (int i = 0; i < 8; ++i) { pts.push_back(YawDir(45.f * static_cast<float>(i)) * 1000.f); pts.push_back(YawDir(45.f * static_cast<float>(i)) * 760.f + Vec3(0.f, 0.f, -620.f)); }
	b.SolidHull(pts, ST_Rough);
}
void ColumnPiece(B& b)
{
	b.Box(Mat::Stone, {0.f, 0.f, 15.f - 60.f}, {90.f, 90.f, 75.f}, {}, false);
	b.Tube(Mat::Stone, {0.f, 0.f, -80.f}, {0.f, 0.f, 700.f}, 62.f, 54.f, 12, true, true, ST_Rough);
	b.Box(Mat::Stone, {0.f, 0.f, 716.f}, {86.f, 86.f, 18.f}, {}, true, ST_Rough);
}
void SlabPiece(B& b) { b.Box(Mat::Stone, {0.f, 0.f, -20.f}, {200.f, 200.f, 20.f}, {}, true, ST_Rough); b.Box(Mat::SpiritCyan, {0.f, 0.f, -44.f}, {120.f, 120.f, 3.f}, {}, false); }
/** Aqueduct bay, 40 m along X with its channel at 30 m. */
void AqueductPiece(B& b)
{
	b.Box(Mat::StoneMoss, {-1700.f, 0.f, 1300.f - kDeep}, {300.f, 260.f, 1300.f + kDeep}, {}, true, ST_Rough);
	b.Box(Mat::Stone, {-1700.f, 0.f, 1500.f}, {340.f, 300.f, 40.f}, {}, true, ST_Rough);
	b.Box(Mat::Stone, {0.f, 0.f, 2830.f}, {2000.f, 260.f, 130.f}, {}, true, ST_Rough);
	b.Box(Mat::Stone, {-1700.f, 0.f, 2660.f}, {300.f, 260.f, 60.f}, {}, false);
	for (int i = 0; i < 12; ++i)
	{
		const float a0 = kPi * static_cast<float>(i) / 12.f, a1 = kPi * static_cast<float>(i + 1) / 12.f;
		const auto P = [](float a) { return Vec3(300.f + std::cos(a) * 1700.f, 0.f, 1600.f + std::sin(a) * 1060.f); };
		const Vec3 p0 = P(a0), p1 = P(a1);
		for (const float s : {-1.f, 1.f}) { b.Quad(Mat::StoneMoss, {p0.x, s * 258.f, p0.z}, {p1.x, s * 258.f, p1.z}, {p1.x, s * 258.f, 2705.f}, {p0.x, s * 258.f, 2705.f}, {0.f, s, 0.f}); }
		b.Quad(Mat::StoneDark, {p0.x, -258.f, p0.z}, {p0.x, 258.f, p0.z}, {p1.x, 258.f, p1.z}, {p1.x, -258.f, p1.z}, {300.f - p0.x, 0.f, -400.f});
	}
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::Stone, {0.f, s * 236.f, 2996.f}, {2000.f, 24.f, 36.f}, {}, true, ST_Rough); }
}
void MonasteryPiece(B& b)
{
	Hall(b);
	for (const float s : {-1.f, 1.f}) { b.Ball(Mat::Snow, {0.f, s * 900.f, 60.f}, {1100.f, 330.f, 260.f}, 14, 8); }
	b.Ball(Mat::Snow, {-1150.f, 0.f, 60.f}, {380.f, 800.f, 330.f}, 14, 8);
	b.Box(Mat::Snow, {0.f, 0.f, 1306.f}, {580.f, 60.f, 12.f}, {}, false);
}
void SnowDrift(B& b) { b.Ball(Mat::Snow, {0.f, 0.f, -20.f}, {330.f, 260.f, 120.f}, 14, 8); b.SolidHull({{-240.f, 0.f, -60.f}, {240.f, 0.f, -60.f}, {0.f, 190.f, -60.f}, {0.f, -190.f, -60.f}, {-110.f, 0.f, 72.f}, {110.f, 0.f, 72.f}, {0.f, 90.f, 72.f}, {0.f, -90.f, 72.f}}); }
void ArenaStone(B& b)
{
	b.Tube(Mat::Cobble, {0.f, 0.f, -300.f}, {0.f, 0.f, 0.f}, 1720.f, 1700.f, 24);
	std::vector<Vec3> pts;
	for (int i = 0; i < 10; ++i) { pts.push_back(YawDir(36.f * static_cast<float>(i)) * 1700.f); pts.push_back(YawDir(36.f * static_cast<float>(i)) * 1700.f + Vec3(0.f, 0.f, -300.f)); }
	b.SolidHull(pts, ST_Rough);
	b.Tube(Mat::Bronze, {0.f, 0.f, -1.f}, {0.f, 0.f, 1.5f}, 300.f, 300.f, 32);
	b.Tube(Mat::StoneDark, {0.f, 0.f, 1.f}, {0.f, 0.f, 2.5f}, 260.f, 260.f, 32);
}
void ArenaDeck(B& b)
{
	b.Box(Mat::WoodDark, {0.f, 0.f, -20.f}, {1700.f, 1700.f, 22.f});
	for (int i = 0; i < 5; ++i) { for (int k = 0; k < 5; ++k) { b.Tube(Mat::WoodDark, {-1500.f + 750.f * static_cast<float>(i), -1500.f + 750.f * static_cast<float>(k), -900.f}, {-1500.f + 750.f * static_cast<float>(i), -1500.f + 750.f * static_cast<float>(k), -20.f}, 24.f, 22.f, 7); } }
	for (int i = 0; i < 16; ++i) { const float t = -1700.f + 226.6f * static_cast<float>(i); for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodDark, {t, s * 1690.f, -40.f}, {t, s * 1690.f, 60.f}, 12.f, 11.f, 6); } }
}
/** The ferry for the dead: a broad lit barge with a pavilion. */
void FerryPiece(B& b)
{
	std::vector<Vec3> grid;
	const int cols = 17, rows = 5;
	for (int j = 0; j < rows; ++j) { for (int i = 0; i < cols; ++i) { const float a = 2.f * kPi * static_cast<float>(i % 16) / 16.f, d = static_cast<float>(j) / 4.f, cx = std::cos(a), cy = std::sin(a); grid.push_back({cx * 900.f * (1.f - 0.16f * d), Clamp(cy * 1.5f, -1.f, 1.f) * 270.f * (1.f - 0.3f * d) * (1.f - 0.3f * cx * cx), 90.f + 170.f * cx * cx * cx * cx - d * (200.f + 170.f * cx * cx * cx * cx)}); } }
	b.Smoothed(Mat::WoodDark, grid, cols, rows, {});
	b.Box(Mat::WoodRed, {0.f, 0.f, 66.f}, {720.f, 236.f, 10.f}, {}, true, ST_Rough);
	b.SolidBox({0.f, 0.f, -20.f}, {760.f, 236.f, 80.f}, {}, ST_Rough);
	for (const float x : {-300.f, 0.f, 300.f}) { for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodRed, {x, s * 180.f, 76.f}, {x, s * 180.f, 330.f}, 9.f, 9.f, 8, true); b.Lantern({x + 40.f, s * 214.f, 320.f}, 1.1f); } }
	b.Roof({0.f, 0.f, 330.f}, 460.f, 290.f, 170.f, 260.f, 44.f);
	b.Tube(Mat::WoodDark, {-820.f, 0.f, 240.f}, {-860.f, 0.f, 560.f}, 12.f, 9.f, 7); b.Lantern({-850.f, 0.f, 540.f}, 1.8f);
	b.Tube(Mat::WoodDark, {830.f, 0.f, 240.f}, {880.f, 0.f, 520.f}, 12.f, 9.f, 7); b.Lantern({870.f, 0.f, 500.f}, 1.8f);
}
/** Canal and river edging, 8 m along Y, water side towards +X. */
void QuayPiece(B& b)
{
	b.Box(Mat::Stone, {-50.f, 0.f, 8.f - 260.f}, {50.f, 402.f, 260.f}, {}, true, ST_Rough);
	b.Box(Mat::StoneDark, {2.f, 0.f, -150.f}, {8.f, 402.f, 120.f}, {}, false);
}
/** A big retaining block for stepped cities. Top at the origin, 20 m square, 9 m deep. */
void TerracePiece(B& b)
{
	b.Box(Mat::StoneDark, {0.f, 0.f, -450.f}, {1000.f, 1000.f, 450.f}, {}, true, ST_Rough);
	b.Box(Mat::Basalt, {0.f, 0.f, -20.f}, {1016.f, 1016.f, 18.f}, {}, false);
	for (int i = 0; i < 4; ++i) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::Basalt, {s * 1004.f, -750.f + 500.f * static_cast<float>(i), -450.f}, {20.f, 40.f, 440.f}, {}, false); b.Box(Mat::Basalt, {-750.f + 500.f * static_cast<float>(i), s * 1004.f, -450.f}, {40.f, 20.f, 440.f}, {}, false); } }
}
void WinchPiece(B& b)
{
	b.Box(Mat::StoneMoss, {0.f, 0.f, 10.f}, {110.f, 90.f, 30.f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {0.f, s * 66.f, 90.f}, {14.f, 10.f, 66.f}); }
	b.Tube(Mat::WoodDark, {0.f, -90.f, 120.f}, {0.f, 90.f, 120.f}, 22.f, 22.f, 10);
	b.Tube(Mat::Rope, {0.f, -40.f, 120.f}, {0.f, 40.f, 120.f}, 30.f, 30.f, 12);
	for (int i = 0; i < 4; ++i) { const float a = 90.f * static_cast<float>(i) * kDeg; b.Tube(Mat::Bronze, {0.f, 92.f, 120.f}, {std::cos(a) * 62.f, 92.f, 120.f + std::sin(a) * 62.f}, 5.f, 5.f, 6); }
}
void LampOf(B& b, bool lit)
{
	b.Tube(Mat::StoneDark, {0.f, 0.f, -60.f}, {0.f, 0.f, 190.f}, 34.f, 24.f, 8, true);
	b.Lathe(Mat::Bronze, {0.f, 0.f, 190.f}, {{18.f, 0.f}, {52.f, 22.f}, {56.f, 40.f}, {48.f, 36.f}}, 12);
	if (lit) { b.glows.push_back({{0.f, 0.f, 280.f}, 1200.f, false}); Fire(b, Mat::Flame, {0.f, 0.f, 214.f}, 62.f, 190.f); }
	else { b.Lathe(Mat::Ink, {0.f, 0.f, 214.f}, {{44.f, 0.f}, {30.f, 14.f}, {0.5f, 22.f}}, 9); }
}
void SealPiece(B& b)
{
	b.Box(Mat::SpiritViolet, {0.f, 0.f, 400.f}, {4.f, 460.f, 400.f}, {}, false);
	b.SolidBox({0.f, 0.f, 500.f}, {20.f, 900.f, 520.f}, {}, ST_NoClimb);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::StoneDark, {0.f, s * 480.f, -20.f}, {0.f, s * 480.f, 860.f}, 60.f, 44.f, 8, true); }
	for (int i = 0; i < 5; ++i) { b.Lathe(Mat::Bronze, {0.f, -360.f + 180.f * static_cast<float>(i), 800.f}, {{40.f, 0.f}, {36.f, 14.f}, {28.f, 50.f}, {6.f, 74.f}}, 12); }
}
/** The great roadside fire bowl outside Crownreach, where the first flame is woken. */
void BrazierOf(B& b, bool lit)
{
	b.Box(Mat::Stone, {0.f, 0.f, 2.f}, {150.f, 150.f, 22.f}, {}, true, ST_Rough);
	b.Box(Mat::StoneMoss, {0.f, 0.f, 36.f}, {112.f, 112.f, 14.f}, {0.f, 45.f, 0.f}, true, ST_Rough);
	b.Tube(Mat::StoneDark, {0.f, 0.f, 44.f}, {0.f, 0.f, 84.f}, 46.f, 34.f, 10, true);
	for (int i = 0; i < 3; ++i)
	{
		// Three bronze legs bend out and in again, each on a clawed foot.
		const Vec3 d = YawDir(120.f * static_cast<float>(i) + 30.f);
		const Vec3 p[5] = {d * 88.f + Vec3(0.f, 0.f, 52.f), d * 74.f + Vec3(0.f, 0.f, 74.f), d * 66.f + Vec3(0.f, 0.f, 100.f), d * 74.f + Vec3(0.f, 0.f, 126.f), d * 80.f + Vec3(0.f, 0.f, 148.f)};
		for (int k = 0; k < 4; ++k) { b.Tube(Mat::Bronze, p[k], p[k + 1], 9.f - 0.8f * static_cast<float>(k), 8.2f - 0.8f * static_cast<float>(k), 8); }
		b.Ball(Mat::Bronze, p[0] - Vec3(0.f, 0.f, 1.f), {13.f, 13.f, 7.f}, 10, 6);
	}
	b.Lathe(Mat::Bronze, {0.f, 0.f, 92.f}, {{6.f, 0.f}, {40.f, 6.f}, {72.f, 26.f}, {88.f, 54.f}, {92.f, 70.f}, {100.f, 74.f}, {100.f, 80.f}, {88.f, 80.f}, {80.f, 54.f}, {52.f, 34.f}, {0.5f, 28.f}}, 28);
	for (int i = 0; i < 4; ++i) { const Vec3 d = YawDir(45.f + 90.f * static_cast<float>(i)); b.Tube(Mat::Bronze, d * 98.f + Vec3(0.f, 0.f, 138.f), d * 106.f + Vec3(0.f, 0.f, 118.f), 3.f, 3.f, 6); b.Ball(Mat::Bronze, d * 107.f + Vec3(0.f, 0.f, 112.f), {7.f, 7.f, 7.f}, 8, 6); }
	for (int i = 0; i < 9; ++i)
	{
		const float a = 40.f * static_cast<float>(i) + 13.f * static_cast<float>(i % 3), h = 142.f + 9.f * static_cast<float>(i % 3);
		b.Tube(i % 3 ? Mat::DeadBark : Mat::Ink, YawDir(a) * 60.f + Vec3(0.f, 0.f, h), YawDir(a + 165.f) * 46.f + Vec3(0.f, 0.f, h + 18.f), 7.f, 5.5f, 7);
	}
	b.SolidHull({{-86.f, -50.f, 84.f}, {86.f, -50.f, 84.f}, {86.f, 50.f, 84.f}, {-86.f, 50.f, 84.f}, {-86.f, -50.f, 176.f}, {86.f, -50.f, 176.f}, {86.f, 50.f, 176.f}, {-86.f, 50.f, 176.f}}, ST_NoClimb);
	if (lit) { b.glows.push_back({{0.f, 0.f, 260.f}, 1900.f, false}); Fire(b, Mat::Flame, {0.f, 0.f, 146.f}, 96.f, 270.f); Fire(b, Mat::Flame, {14.f, -10.f, 150.f}, 60.f, 180.f); }
}
/** A round stone basin that never thaws. */
void FrostBasinPiece(B& b)
{
	b.Tube(Mat::StoneMoss, {0.f, 0.f, -30.f}, {0.f, 0.f, 16.f}, 170.f, 160.f, 20, true, true, ST_Rough);
	b.Lathe(Mat::Stone, {0.f, 0.f, 16.f}, {{84.f, 0.f}, {112.f, 10.f}, {126.f, 40.f}, {130.f, 62.f}, {126.f, 70.f}, {110.f, 70.f}, {104.f, 58.f}, {60.f, 46.f}, {0.5f, 42.f}}, 28);
	b.Lathe(Mat::Ice, {0.f, 0.f, 70.f}, {{106.f, 0.f}, {60.f, 3.f}, {0.5f, 5.f}}, 28);
	for (int i = 0; i < 11; ++i)
	{
		const float a = 33.f * static_cast<float>(i) + 7.f * static_cast<float>(i % 4), r = 26.f + 58.f * static_cast<float>((i * 5) % 7) / 6.f, h = 34.f + 62.f * static_cast<float>((i * 3) % 5) / 4.f;
		const Vec3 at = YawDir(a) * r + Vec3(0.f, 0.f, 70.f);
		b.Tube(Mat::Ice, at, at + YawDir(a) * (h * 0.28f) + Vec3(0.f, 0.f, h), 9.f, 0.8f, 6);
	}
	for (int i = 0; i < 4; ++i) { const Vec3 d = YawDir(45.f + 90.f * static_cast<float>(i)); b.Tube(Mat::StoneDark, d * 146.f + Vec3(0.f, 0.f, 0.f), d * 146.f + Vec3(0.f, 0.f, 96.f), 13.f, 10.f, 8, true); b.Ball(Mat::Snow, d * 146.f + Vec3(0.f, 0.f, 98.f), {14.f, 14.f, 6.f}, 10, 6); }
	b.SolidHull({{-118.f, -60.f, 10.f}, {118.f, -60.f, 10.f}, {118.f, 60.f, 10.f}, {-118.f, 60.f, 10.f}, {-60.f, -118.f, 88.f}, {60.f, -118.f, 88.f}, {60.f, 118.f, 88.f}, {-60.f, 118.f, 88.f}, {-118.f, -60.f, 88.f}, {118.f, 60.f, 88.f}, {118.f, -60.f, 88.f}, {-118.f, 60.f, 88.f}}, ST_Rough);
}
/** Bronze pipes on a timber frame, tuned to the wind of the vale. */
void WindChimesPiece(B& b)
{
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::Stone, {0.f, s * 150.f, -4.f}, {34.f, 34.f, 24.f}, {}, true, ST_Rough);
		b.Tube(Mat::WoodDark, {0.f, s * 150.f, 10.f}, {0.f, s * 138.f, 430.f}, 13.f, 11.f, 10, true);
		b.Box(Mat::WoodDark, {0.f, s * 143.f, 388.f}, {7.f, 60.f, 7.f}, {}, false);
	}
	b.Box(Mat::WoodDark, {0.f, 0.f, 436.f}, {11.f, 214.f, 11.f}, {}, false);
	b.Roof({0.f, 0.f, 448.f}, 62.f, 236.f, 54.f, 190.f, 18.f);
	for (int i = 0; i < 11; ++i)
	{
		const float y = -110.f + 22.f * static_cast<float>(i), len = 84.f + 9.f * std::fabs(static_cast<float>(i) - 5.f) + 7.f * static_cast<float>(i % 2), x = i % 2 ? 7.f : -7.f;
		b.Tube(Mat::Rope, {x, y, 426.f}, {x, y, 372.f}, 1.1f, 1.1f, 5);
		b.Tube(Mat::Bronze, {x, y, 372.f}, {x, y, 372.f - len}, 6.2f, 6.2f, 12);
	}
	for (int i = 0; i < 5; ++i)
	{
		const float y = -88.f + 44.f * static_cast<float>(i);
		b.Tube(Mat::Rope, {0.f, y, 426.f}, {0.f, y, 246.f}, 0.9f, 0.9f, 5);
		b.Box(Mat::PaperDim, {0.f, y, 214.f}, {0.6f, 7.f, 32.f}, {}, false);
	}
}
} // namespace

namespace
{
struct Recipe { const char* id = ""; std::function<void(B&)> make; };
const Recipe& RecipeOf(Piece p)
{
	static Recipe list[kPieces];
	static bool ready = false;
	if (!ready)
	{
		ready = true;
		const auto Put = [](Piece q, const char* id, const std::function<void(B&)>& make) { list[static_cast<int>(q)] = {id, make}; };
		Put(Piece::HouseLow, "HouseLow", HouseLow); Put(Piece::HouseTall, "HouseTall", HouseTall); Put(Piece::HouseTower, "HouseTower", HouseTower);
		Put(Piece::TeaHouse, "TeaHouse", TeaHouse); Put(Piece::Hall, "Hall", Hall);
		Put(Piece::Stall, "Stall", [](B& b) { StallOf(b, Mat::ClothCream); }); Put(Piece::StallBlue, "StallBlue", [](B& b) { StallOf(b, Mat::ClothBlue); });
		Put(Piece::BellTower, "BellTower", BellTower); Put(Piece::Pagoda, "Pagoda", Pagoda); Put(Piece::GateWall, "GateWall", GateWall); Put(Piece::GateArch, "GateArch", GateArch);
		Put(Piece::Pier, "Pier", PierPiece); Put(Piece::Bridge, "Bridge", BridgePiece); Put(Piece::BridgeSpan, "BridgeSpan", BridgeSpan);
		Put(Piece::Wall, "Wall", WallPiece); Put(Piece::Stairs, "Stairs", StairsPiece); Put(Piece::LanternPost, "LanternPost", LanternPost); Put(Piece::Banner, "Banner", BannerPiece);
		Put(Piece::Rope, "Rope", RopePiece); Put(Piece::BeamPole, "BeamPole", BeamPole); Put(Piece::BellAnchor, "BellAnchor", BellAnchor);
		Put(Piece::Crate, "Crate", Crate); Put(Piece::Barrel, "Barrel", Barrel); Put(Piece::Fence, "Fence", FencePiece); Put(Piece::Cart, "Cart", Cart);
		Put(Piece::Cedar, "Cedar", [](B& b) { Tree(b, 1900.f, 420.f, 13, Mat::Leaf); }); Put(Piece::CedarSmall, "CedarSmall", [](B& b) { Tree(b, 850.f, 230.f, 9, Mat::Leaf); });
		Put(Piece::Maple, "Maple", MapleTree); Put(Piece::DeadTree, "DeadTree", DeadTreePiece);
		Put(Piece::Rock, "Rock", [](B& b) { Stone(b, {130.f, 105.f, 90.f}, 3u, Mat::Rock); }); Put(Piece::Cliff, "Cliff", CliffPiece);
		Put(Piece::Boulder, "Boulder", [](B& b) { Stone(b, {420.f, 360.f, 330.f}, 17u, Mat::Rock, {}, 16, 10); });
		Put(Piece::Torii, "Torii", ToriiPiece); Put(Piece::Statue, "Statue", StatuePiece); Put(Piece::Waterfall, "Waterfall", WaterfallPiece); Put(Piece::WaterSheet, "WaterSheet", WaterSheet);
		Put(Piece::Junk, "Junk", [](B& b) { JunkOf(b, false); }); Put(Piece::JunkWreck, "JunkWreck", [](B& b) { JunkOf(b, true); });
		Put(Piece::ArchRuin, "ArchRuin", RuinedArch); Put(Piece::TowerRuin, "TowerRuin", RuinedTower); Put(Piece::Torch, "Torch", TorchPiece); Put(Piece::Bollard, "Bollard", Bollard);
		Put(Piece::Furnace, "Furnace", FurnacePiece); Put(Piece::Chimney, "Chimney", ChimneyPiece); Put(Piece::Rail, "Rail", RailPiece); Put(Piece::LavaSheet, "LavaSheet", LavaSheet);
		Put(Piece::MirrorFloor, "MirrorFloor", MirrorFloor); Put(Piece::Shrine, "Shrine", ShrinePiece); Put(Piece::HiddenShrine, "HiddenShrine", HiddenShrine);
		Put(Piece::Lookout, "Lookout", LookoutPiece); Put(Piece::RegionBell, "RegionBell", RegionBell); Put(Piece::Island, "Island", IslandPiece); Put(Piece::Column, "Column", ColumnPiece);
		Put(Piece::Slab, "Slab", SlabPiece); Put(Piece::Aqueduct, "Aqueduct", AqueductPiece); Put(Piece::Monastery, "Monastery", MonasteryPiece); Put(Piece::SnowDrift, "SnowDrift", SnowDrift);
		Put(Piece::ArenaStone, "ArenaStone", ArenaStone); Put(Piece::ArenaDeck, "ArenaDeck", ArenaDeck); Put(Piece::Ferry, "Ferry", FerryPiece); Put(Piece::FlatRoofHall, "FlatRoofHall", FlatRoofHall);
		Put(Piece::Quay, "Quay", QuayPiece); Put(Piece::Terrace, "Terrace", TerracePiece); Put(Piece::Winch, "Winch", WinchPiece); Put(Piece::Seal, "Seal", SealPiece);
		Put(Piece::WeedTuft, "WeedTuft", WeedTuftPiece); Put(Piece::Reeds, "Reeds", ReedsPiece); Put(Piece::GrassTuft, "GrassTuft", GrassTuftPiece); Put(Piece::Gravel, "Gravel", GravelPiece); Put(Piece::LooseSlab, "LooseSlab", LooseSlabPiece);
		Put(Piece::Litter, "Litter", LitterPiece); Put(Piece::Sacks, "Sacks", [](B& b) { SackPile(b, {}, 12u, 8); }); Put(Piece::Pots, "Pots", PotsPiece); Put(Piece::Karst, "Karst", KarstPiece);
		Put(Piece::Brazier, "Brazier", [](B& b) { BrazierOf(b, false); }); Put(Piece::BrazierLit, "BrazierLit", [](B& b) { BrazierOf(b, true); }); Put(Piece::FrostBasin, "FrostBasin", FrostBasinPiece); Put(Piece::WindChimes, "WindChimes", WindChimesPiece);
		Put(Piece::Lion, "Lion", LionPiece); Put(Piece::SerpentBanner, "SerpentBanner", SerpentBannerPiece); Put(Piece::BellFrame, "BellFrame", BellFramePiece); Put(Piece::WatchTower, "WatchTower", WatchTowerPiece);
		Put(Piece::CrateStack, "CrateStack", CrateStackPiece); Put(Piece::CoveredCart, "CoveredCart", CoveredCartPiece); Put(Piece::Armory, "Armory", ArmoryPiece); Put(Piece::Scaffold, "Scaffold", ScaffoldPiece);
		Put(Piece::Chest, "Chest", [](B& b) { ChestPiece(b, false); }); Put(Piece::ChestOpen, "ChestOpen", [](B& b) { ChestPiece(b, true); }); Put(Piece::Skiff, "Skiff", SkiffPiece);
		Put(Piece::MillTower, "MillTower", MillTowerPiece); Put(Piece::MillSails, "MillSails", MillSailsPiece); Put(Piece::BronzeSwitch, "BronzeSwitch", BronzeSwitchPiece); Put(Piece::GateFrame, "GateFrame", GateFramePiece); Put(Piece::Portcullis, "Portcullis", PortcullisPiece);
		Put(Piece::VineCurtain, "VineCurtain", VineCurtainPiece); Put(Piece::FordPost, "FordPost", FordPostPiece); Put(Piece::IceSlab, "IceSlab", IceSlabPiece); Put(Piece::IceCracked, "IceCracked", IceCrackedPiece); Put(Piece::Raft, "Raft", RaftPiece);
		Put(Piece::StonePlate, "StonePlate", StonePlatePiece); Put(Piece::CrackedSlab, "CrackedSlab", CrackedSlabPiece); Put(Piece::RootBank, "RootBank", RootBankPiece); Put(Piece::LensStand, "LensStand", LensStandPiece); Put(Piece::StoneStep, "StoneStep", StoneStepPiece); Put(Piece::Loft, "Loft", LoftPiece);
		Put(Piece::FieldStone, "FieldStone", FieldStonePiece); Put(Piece::MillWheel, "MillWheel", MillWheelPiece); Put(Piece::LiftStone, "LiftStone", LiftStonePiece); Put(Piece::OrchardWell, "OrchardWell", OrchardWellPiece); Put(Piece::LampTower, "LampTower", LampTowerPiece);
		Put(Piece::BrambleHedge, "BrambleHedge", BrambleHedgePiece); Put(Piece::OilJar, "OilJar", OilJarPiece); Put(Piece::RootUp, "RootUp", [](B& b) { RootPiece(b, false); }); Put(Piece::RootDown, "RootDown", [](B& b) { RootPiece(b, true); }); Put(Piece::Rampart, "Rampart", [](B& b) { RampartPiece(b, false); }); Put(Piece::IceWall, "IceWall", [](B& b) { RampartPiece(b, true); });
		Put(Piece::FallenTree, "FallenTree", FallenTreePiece); Put(Piece::LongCedar, "LongCedar", LongCedarPiece); Put(Piece::Shoal, "Shoal", ShoalPiece); Put(Piece::MudBank, "MudBank", MudBankPiece); Put(Piece::Scree, "Scree", ScreePiece);
		Put(Piece::Withy, "Withy", WithyPiece); Put(Piece::WithyLit, "WithyLit", WithyLitPiece); Put(Piece::Beacon, "Beacon", BeaconPiece); Put(Piece::BeaconLit, "BeaconLit", BeaconLitPiece); Put(Piece::Skerry, "Skerry", SkerryPiece);
		Put(Piece::Snare, "Snare", SnarePiece); Put(Piece::SnareCut, "SnareCut", SnareCutPiece); Put(Piece::TrailMark, "TrailMark", TrailMarkPiece);
		Put(Piece::Lamp, "Lamp", [](B& b) { LampOf(b, false); }); Put(Piece::LampLit, "LampLit", [](B& b) { LampOf(b, true); });
		Put(Piece::StiltHouse, "StiltHouse", StiltHousePiece); Put(Piece::ReedHall, "ReedHall", ReedHallPiece); Put(Piece::Boardwalk, "Boardwalk", BoardwalkPiece); Put(Piece::SluiceGate, "SluiceGate", SluiceGatePiece);
		Put(Piece::WaterMill, "WaterMill", WaterMillPiece); Put(Piece::MarketBarge, "MarketBarge", MarketBargePiece); Put(Piece::LanternRaft, "LanternRaft", LanternRaftPiece); Put(Piece::NetRack, "NetRack", NetRackPiece);
		Put(Piece::Tent, "Tent", TentPiece); Put(Piece::ShadeSail, "ShadeSail", ShadeSailPiece); Put(Piece::WindMast, "WindMast", WindMastPiece); Put(Piece::WindFlag, "WindFlag", WindFlagPiece);
		Put(Piece::RockArch, "RockArch", RockArchPiece); Put(Piece::Hoodoo, "Hoodoo", HoodooPiece); Put(Piece::SaltHeap, "SaltHeap", SaltHeapPiece); Put(Piece::WellSweep, "WellSweep", WellSweepPiece);
		Put(Piece::QuarryHouse, "QuarryHouse", QuarryHousePiece); Put(Piece::Derrick, "Derrick", DerrickPiece); Put(Piece::LiftFrame, "LiftFrame", LiftFramePiece); Put(Piece::LiftCar, "LiftCar", LiftCarPiece);
		Put(Piece::LiftRope, "LiftRope", LiftRopePiece); Put(Piece::BasaltColumns, "BasaltColumns", BasaltColumnsPiece); Put(Piece::BlockStack, "BlockStack", BlockStackPiece); Put(Piece::ChainBridge, "ChainBridge", ChainBridgePiece);
		Put(Piece::CrossingSpan, "CrossingSpan", [](B& b) { CrossingSpanPiece(b, false); }); Put(Piece::CrossingSlope, "CrossingSlope", [](B& b) { CrossingSpanPiece(b, true); }); Put(Piece::CrossingStub, "CrossingStub", [](B& b) { CrossingStubPiece(b, -1.f); }); Put(Piece::CrossingStump, "CrossingStump", [](B& b) { CrossingStubPiece(b, 1.f); });
		Put(Piece::CrossingPier, "CrossingPier", CrossingPierPiece);
		Put(Piece::CrossingGate, "CrossingGate", CrossingGatePiece); Put(Piece::CrossingLeaf, "CrossingLeaf", CrossingLeafPiece); Put(Piece::Willow, "Willow", WillowPiece); Put(Piece::Palm, "Palm", PalmPiece);
		// The second shore, east.
		Put(Piece::NameTree, "NameTree", NameTreePiece); Put(Piece::FruitTree, "FruitTree", FruitTreePiece); Put(Piece::GreatTree, "GreatTree", GreatTreePiece); Put(Piece::RootBridge, "RootBridge", RootBridgePiece); Put(Piece::RootRamp, "RootRamp", RootRampPiece);
		Put(Piece::RootColumn, "RootColumn", RootColumnPiece); Put(Piece::TreeHouse, "TreeHouse", TreeHousePiece); Put(Piece::NameWall, "NameWall", NameWallPiece); Put(Piece::SapPress, "SapPress", SapPressPiece);
		Put(Piece::Lighthouse, "Lighthouse", LighthousePiece); Put(Piece::LighthouseRuin, "LighthouseRuin", LighthouseRuinPiece); Put(Piece::SaltMirror, "SaltMirror", SaltMirrorPiece); Put(Piece::TideHall, "TideHall", TideHallPiece); Put(Piece::TideArcade, "TideArcade", TideArcadePiece);
		Put(Piece::CliffWalk, "CliffWalk", CliffWalkPiece); Put(Piece::SaltCones, "SaltCones", SaltConesPiece); Put(Piece::LimeHouse, "LimeHouse", LimeHousePiece);
		Put(Piece::Terminal, "Terminal", TerminalPiece); Put(Piece::PaperBoats, "PaperBoats", PaperBoatsPiece); Put(Piece::PaperBarge, "PaperBarge", PaperBargePiece); Put(Piece::Archive, "Archive", ArchivePiece); Put(Piece::ArchiveTower, "ArchiveTower", ArchiveTowerPiece);
		Put(Piece::FareGate, "FareGate", FareGatePiece); Put(Piece::PageLines, "PageLines", PageLinesPiece); Put(Piece::LakeLamp, "LakeLamp", LakeLampPiece); Put(Piece::Causeway, "Causeway", CausewayPiece); Put(Piece::LakeHouse, "LakeHouse", LakeHousePiece);
		Put(Piece::LensHead, "LensHead", LensHeadPiece); Put(Piece::LightSweep, "LightSweep", LightSweepPiece);
		AddDeltaPieces(Put);
		AddReachPieces(Put);
	}
	return list[static_cast<int>(p)];
}
KitMesh Make(Piece p, bool fine)
{
	const Recipe& r = RecipeOf(p);
	B b;
	b.fine = fine;
	r.make(b);
	KitMesh k;
	k.id = r.id;
	k.parts = std::move(b.parts);
	k.solids = std::move(b.solids);
	k.glows = std::move(b.glows);
	k.lo = {1e9f, 1e9f, 1e9f};
	k.hi = {-1e9f, -1e9f, -1e9f};
	for (const MeshPart& m : k.parts)
	{
		for (const Vec3& v : m.pos)
		{
			k.lo = {std::min(k.lo.x, v.x), std::min(k.lo.y, v.y), std::min(k.lo.z, v.z)};
			k.hi = {std::max(k.hi.x, v.x), std::max(k.hi.y, v.y), std::max(k.hi.z, v.z)};
		}
	}
	return k;
}
} // namespace

const KitMesh& GetPiece(Piece p)
{
	static KitMesh kit[kPieces];
	static bool ready = false;
	if (!ready)
	{
		ready = true;
		for (int i = 0; i < kPieces; ++i) { kit[i] = Make(static_cast<Piece>(i), false); }
	}
	return kit[static_cast<int>(p)];
}
KitMesh MakeFine(Piece p) { return Make(p, true); }

// The same parts for the pieces that live in other files.
namespace kit
{
void Plinth(Builder& b, float hx, float hy, float top, Mat m) { ab::Plinth(b, hx, hy, top, m); }
void Storey(Builder& b, float hx, float hy, float z0, float h, bool door, bool shopfront) { ab::Storey(b, hx, hy, z0, h, door, shopfront); }
void Skirt(Builder& b, float hx, float hy, float z, float out, float drop) { ab::Skirt(b, hx, hy, z, out, drop); }
void Posts(Builder& b, float hx, float hy, float z0, float z1, int nx, int ny, float r) { ab::Posts(b, hx, hy, z0, z1, nx, ny, r); }
void Window(Builder& b, const Vec3& c, const Vec3& out, float w, float h, bool lit) { ab::Window(b, c, out, w, h, lit); }
void Rail(Builder& b, const Vec3& a, const Vec3& c, bool solid) { ab::Rail(b, a, c, solid); }
void Grow(Builder& b, Rng& r, const Vec3& from, const Vec3& dir, float len, float rad, int depth, Mat bark, Mat leaf, const Vec3& heart) { ab::Grow(b, r, from, dir, len, rad, depth, bark, leaf, heart); }
void Roots(Builder& b, Rng& r, Mat bark, float rad, float z) { ab::Roots(b, r, bark, rad, z); }
void Fire(Builder& b, Mat m, const Vec3& at, float wide, float tall) { ab::Fire(b, m, at, wide, tall); }
} // namespace kit
} // namespace ab
