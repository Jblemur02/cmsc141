#pragma once
// Small shapes the pieces of the Orchard, the Mirror Coast and Stillwater share. Origins and foundations follow Pieces.cpp.
#include "Sculpt.h"

namespace ab
{
namespace farkit
{
constexpr float kDeep = 420.f;
inline float F(int i) { return static_cast<float>(i); }

/** A square timber between two points. Only for show. */
inline void Beam(Builder& b, const Vec3& p, const Vec3& q, float half, Mat m = Mat::WoodDark)
{
	const Vec3 up = std::fabs(Norm(q - p).z) > 0.9f ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 0.f, 1.f);
	b.Sweep(m, {{p}, {q}}, {{-half, -half}, {half, -half}, {half, half}, {-half, half}}, up);
}
/** A line that hangs between two points. */
inline void Line(Builder& b, Mat m, const Vec3& p, const Vec3& q, float sag, float r)
{
	const int n = b.fine ? 10 : 4;
	std::vector<Builder::Knot> path;
	for (int i = 0; i <= n; ++i) { const float t = F(i) / F(n); path.push_back({Mix(p, q, t) - Vec3(0.f, 0.f, sag * 4.f * t * (1.f - t)), r}); }
	b.Limb(m, path, b.fine ? 6 : 3);
}
/** A named tablet on a red cord: pale wood, a few strokes of ink. `out` is where it faces. */
inline void Tablet(Builder& b, Rng& r, const Vec3& top, const Vec3& out, float s, float cord)
{
	const float yaw = DirYaw(out);
	const Vec3 side(-out.y, out.x, 0.f), c = top - Vec3(0.f, 0.f, cord + 17.f * s);
	if (cord > 1.f) { b.Tube(Mat::ClothRed, top, top - Vec3(0.f, 0.f, cord), 0.7f, 0.7f, b.fine ? 5 : 3, false, false); }
	b.Box(Mat::Ivory, c, {1.2f * s, 8.f * s, 17.f * s}, {0.f, yaw, 0.f}, false);
	if (!b.fine) { return; }
	const int strokes = 3 + static_cast<int>(r.Next() % 3u);
	for (int i = 0; i < strokes; ++i) { b.Bevel(Mat::Ink, c + out * (1.3f * s) + side * (r.R(-2.f, 2.f) * s) + Vec3(0.f, 0.f, (10.f - 21.f * F(i) / F(strokes)) * s), {0.3f, r.R(2.f, 5.f) * s, r.R(0.6f, 1.2f) * s}, {0.f, yaw, r.R(-28.f, 28.f)}, 0.1f); }
}
/** Leaves crowded round a point, as big cards for a big tree. */
inline void Cloud(Builder& b, Rng& r, Mat leaf, const Vec3& c, float reach, int cards, float size, const Vec3& heart)
{
	for (int i = 0; i < cards; ++i)
	{
		const Vec3 d = Norm({r.R(-1.f, 1.f), r.R(-1.f, 1.f), r.R(-0.75f, 1.f)}, {0.f, 0.f, 1.f});
		const Vec3 at = c + Vec3(d.x, d.y, d.z * 0.68f) * (reach * std::pow(r.F(), 0.42f));
		const Vec3 u = Norm(Vec3(r.R(-1.f, 1.f), r.R(-1.f, 1.f), r.R(-0.4f, 0.4f)), {1.f, 0.f, 0.f}) * (size * r.R(0.75f, 1.25f)), v = Norm(Cross(u, Vec3(r.R(-0.6f, 0.6f), r.R(-0.6f, 0.6f), 1.f)), {0.f, 1.f, 0.f}) * Len(u);
		Card(b, leaf, at, u, v, Norm(at - heart, {0.f, 0.f, 1.f}));
	}
}
/** A living deck: a root worn flat on top. The points run along its middle at foot level. */
inline void Deck(Builder& b, const std::vector<Vec3>& top, float half, float deep, Mat m = Mat::Bark)
{
	std::vector<Builder::Knot> path;
	for (const Vec3& p : top) { path.push_back({p, 1.f}); }
	b.Sweep(m, path, {{-half, -deep * 0.55f}, {-half * 0.5f, -deep}, {half * 0.5f, -deep}, {half, -deep * 0.55f}, {half * 1.08f, -deep * 0.2f}, {half * 0.84f, 0.f}, {-half * 0.84f, 0.f}, {-half * 1.08f, -deep * 0.2f}}, {0.f, 0.f, 1.f});
	for (size_t i = 0; i + 1 < top.size(); ++i)
	{
		std::vector<Vec3> pts;
		for (const Vec3& p : {top[i], top[i + 1]})
		{
			const Vec3 along = Norm(Flat(top[i + 1] - top[i])), side(-along.y, along.x, 0.f);
			for (const float s : {-1.f, 1.f}) { pts.push_back(p + side * (s * half)); pts.push_back(p + side * (s * half * 0.8f) - Vec3(0.f, 0.f, deep)); }
		}
		b.SolidHull(pts, ST_Rough);
	}
}
/** A prism with `n` corners for solids that stand upright. */
inline void Prism(Builder& b, const Vec3& foot, float r0, float r1, float tall, int n, uint32_t tags = ST_Rough, float turn = 0.f)
{
	std::vector<Vec3> pts;
	for (int i = 0; i < n; ++i) { const Vec3 d = YawDir(turn + 360.f * F(i) / F(n)); pts.push_back(foot + d * r0); pts.push_back(foot + d * r1 + Vec3(0.f, 0.f, tall)); }
	b.SolidHull(pts, tags);
}
/** One slope of roof with a stout soffit. Give it the eave line's middle, the way out, and the same numbers for shape and solid. */
inline void Lean(Builder& b, const Vec3& eave, const Vec3& out, float half, float deep, float rise, Mat m = Mat::RoofTile)
{
	const Vec3 along(-out.y, out.x, 0.f), up(0.f, 0.f, rise), t(0.f, 0.f, 12.f);
	const Vec3 e0 = eave - along * half, e1 = eave + along * half, i0 = e0 - out * deep + up, i1 = e1 - out * deep + up;
	if (b.fine && m == Mat::RoofTile)
	{
		Builder::Slope s;
		s.eave = eave - out * deep; s.along = along; s.out = out; s.half0 = s.half1 = half; s.dist0 = deep; s.dist1 = 0.f; s.rise = rise; s.bend = 1.1f; s.lift = 10.f; s.wall = deep - 60.f;
		b.Tiles(s);
	}
	else { b.Quad(m, i0, i1, e1, e0, {0.f, 0.f, 1.f}); }
	b.Quad(Mat::WoodDark, i0 - t, i1 - t, e1 - t, e0 - t, {0.f, 0.f, -1.f});
	b.Quad(Mat::WoodDark, e0, e1, e1 - t, e0 - t, out);
	b.Quad(Mat::WoodDark, i0, e0, e0 - t, i0 - t, -along); b.Quad(Mat::WoodDark, i1, e1, e1 - t, i1 - t, along);
	b.SolidHull({i0, i1, e0, e1, i0 - t, i1 - t, e0 - t, e1 - t}, ST_Rough);
}
} // namespace farkit
} // namespace ab
