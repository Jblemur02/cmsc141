#include "Carpentry.h"

// The quarry: houses of black stone, lifts that weigh one load against another, and the bridge over the fault. The crossing from the Hanging Court is at the end.
namespace ab
{
using namespace craft;
namespace
{
/** Six-sided prisms are what the whole march is made of. */
void Prism(Builder& b, const Vec3& at, float r, float z0, float z1, float turn, uint32_t seed, bool solid = true)
{
	std::vector<Vec3> pts;
	Vec3 lo[6], hi[6];
	const float tx = (Hash2(static_cast<int>(at.x), 3, seed) - 0.5f) * 0.16f, ty = (Hash2(static_cast<int>(at.y), 7, seed) - 0.5f) * 0.16f;
	for (int i = 0; i < 6; ++i)
	{
		const Vec3 d = YawDir(turn + 60.f * static_cast<float>(i));
		lo[i] = Vec3(at.x, at.y, z0) + d * r; hi[i] = Vec3(at.x, at.y, z1) + d * r; hi[i].z += (d.x * tx + d.y * ty) * r;
		pts.push_back(lo[i]); pts.push_back(hi[i]);
	}
	if (solid) { b.SolidHull(pts, ST_Rough); }
	if (!b.fine)
	{
		for (int i = 0; i < 6; ++i) { const int k = (i + 1) % 6; b.Quad(Mat::Basalt, lo[i], lo[k], hi[k], hi[i], (lo[i] + lo[k]) * 0.5f - Vec3(at.x, at.y, z0)); b.Tri(Mat::Rock, {at.x, at.y, z1}, hi[i], hi[k], {0.f, 0.f, 1.f}); }
		return;
	}
	// Cooling joints ring every column, and the edges have gone soft. Each length turns and shifts a little on the one below.
	float z = std::max(z0, -260.f);
	const Vec3 mid(at.x, at.y, 0.f);
	for (int seg = 0; z < z1 - 1.f; ++seg)
	{
		const float h = std::min(70.f + 96.f * Hash2(seg, static_cast<int>(at.x + at.y * 3.f), seed), z1 - z), end = z1 - z - h < 40.f ? z1 : z + h, off = (Hash2(seg, 9, seed + 1u) - 0.5f) * 5.f;
		const bool last = end >= z1;
		std::vector<Vec3> g;
		const int cols = 36;
		const float zs[6] = {z, z + 3.f, z + 11.f, end - 11.f, end - 3.f, end}, in[6] = {0.955f, 0.985f, 1.f, 1.f, 0.985f, 0.955f};
		for (int j = 0; j < 6; ++j)
		{
			for (int c = 0; c <= cols; ++c)
			{
				const float a = 360.f / cols * static_cast<float>(c % cols), f = a - 60.f * std::floor(a / 60.f) - 30.f, hex = std::min(0.8660254f / std::cos(f * kDeg), 0.975f);
				const Vec3 d = YawDir(turn + a);
				Vec3 p = mid + d * (r * hex * in[j] + off) + Vec3(0.f, 0.f, zs[j]);
				p += d * (1.7f * (Hash2(c % cols, j + seg * 7, seed + 5u) - 0.5f) + 0.08f * Weathering(p, r));
				if (last && j == 5) { p.z += (d.x * tx + d.y * ty) * r; }
				g.push_back(p);
			}
		}
		b.Smoothed(Mat::Basalt, g, cols + 1, 6, mid + Vec3(0.f, 0.f, (z + end) * 0.5f));
		if (last) { const Vec3 c0(at.x, at.y, z1 - 2.f); for (int c = 0; c < cols; ++c) { b.Tri(Mat::Rock, c0, g[static_cast<size_t>(5 * (cols + 1) + c)], g[static_cast<size_t>(5 * (cols + 1) + c + 1)], {0.f, 0.f, 1.f}); } }
		z = end;
	}
}
void Sheave(Builder& b, const Vec3& c, const Vec3& axle, float r)
{
	const Vec3 a = Norm(axle);
	std::vector<Builder::Knot> rim;
	const Vec3 u(0.f, 0.f, 1.f), v = Cross(a, u);
	const int n = b.fine ? 28 : 12;
	for (int i = 0; i <= n; ++i) { const float t = 2.f * kPi * static_cast<float>(i) / static_cast<float>(n); rim.push_back({c + u * (std::sin(t) * r) + v * (std::cos(t) * r), 6.f}); }
	b.Limb(Mat::Bronze, rim, b.fine ? 8 : 5);
	for (int i = 0; i < 6; ++i) { const float t = kPi / 3.f * static_cast<float>(i); b.Tube(Mat::Bronze, c, c + u * (std::sin(t) * r) + v * (std::cos(t) * r), 4.f, 3.f, 6, false); }
	b.Tube(Mat::Steel, c - a * 20.f, c + a * 20.f, 9.f, 9.f, 10, false);
}
/** Bars of a chain along a hanging line, seen from afar as one dark cord. */
void Chain(Builder& b, const std::vector<Vec3>& line, float r)
{
	if (!b.fine) { std::vector<Builder::Knot> k; for (const Vec3& p : line) { k.push_back({p, r}); } b.Limb(Mat::Steel, k, 4); return; }
	for (size_t i = 0; i + 1 < line.size(); ++i)
	{
		const Vec3 d = Norm(line[i + 1] - line[i]), side = Norm(Cross(d, Vec3(0.f, 0.f, 1.f)), {0.f, 1.f, 0.f});
		for (const float s : {-1.f, 1.f}) { b.Tube(Mat::Steel, line[i] + side * (s * r * (i % 2 ? 0.5f : 1.1f)), line[i + 1] + side * (s * r * (i % 2 ? 0.5f : 1.1f)), r * 0.42f, r * 0.42f, 6, false); }
		b.Tube(Mat::Steel, line[i] - side * (r * 1.8f), line[i] + side * (r * 1.8f), r * 0.7f, r * 0.7f, 8, false);
	}
}
} // namespace

/** A quarryman's house: thick walls of black block, a roof of split slabs, a chimney and a bench by the door on the +X side. 9 by 8 m. */
void QuarryHousePiece(Builder& b)
{
	Rng r(19u);
	constexpr float hx = 330.f, hy = 420.f, wall = 300.f;
	b.SolidBox({0.f, 0.f, (wall - kFoot) * 0.5f}, {hx, hy, (wall + kFoot) * 0.5f}, {}, ST_Rough);
	if (b.fine)
	{
		b.Box(Mat::StoneDark, {0.f, 0.f, 100.f}, {hx - 40.f, hy - 40.f, 200.f}, {}, false);
		for (const float s : {-1.f, 1.f}) { Laid(b, r, Mat::Basalt, {-hx, s * (hy - 24.f), 0.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 2.f * hx, -160.f, wall, 26.f, 38.f); }
		Laid(b, r, Mat::Basalt, {-hx + 24.f, -hy, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 2.f * hy, -160.f, wall, 26.f, 38.f);
		// The front leaves room for the door and two deep windows.
		Laid(b, r, Mat::Basalt, {hx - 24.f, -hy, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 2.f * hy, -160.f, 92.f, 26.f, 38.f); Laid(b, r, Mat::Basalt, {hx - 24.f, -hy, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 2.f * hy, 196.f, wall, 26.f, 38.f);
		for (const Vec2 k : {Vec2{-hy, 110.f}, Vec2{-190.f, 110.f}, Vec2{70.f, 120.f}, Vec2{310.f, 110.f}}) { Laid(b, r, Mat::Basalt, {hx - 24.f, k.x, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, k.y, 92.f, 196.f, 26.f, 38.f); }
	}
	else { b.Box(Mat::Basalt, {0.f, 0.f, (wall - kFoot) * 0.5f}, {hx, hy, (wall + kFoot) * 0.5f}, {}, false); }
	b.Box(Mat::WoodRed, {hx + 1.f, -5.f, 98.f}, {4.f, 58.f, 98.f}, {}, false); b.Ball(Mat::Bronze, {hx + 8.f, 34.f, 96.f}, {4.f, 5.f, 5.f}, 8, 6);
	b.Box(Mat::Rock, {hx + 4.f, -5.f, 212.f}, {16.f, 96.f, 17.f}, {}, false); b.Box(Mat::Rock, {hx + 24.f, -5.f, -8.f}, {44.f, 84.f, 16.f}, {}, true);
	for (const float y : {-250.f, 250.f}) { b.Box(Mat::PaperLit, {hx + (b.fine ? -34.f : 1.f), y, 144.f}, {3.f, 60.f, 50.f}, {}, false); for (int i = -1; i <= 1; ++i) { b.Box(Mat::WoodDark, {hx + (b.fine ? -30.f : 4.f), y + 32.f * static_cast<float>(i), 144.f}, {3.f, 3.f, 50.f}, {}, false); } b.Box(Mat::Rock, {hx + 6.f, y, 88.f}, {14.f, 72.f, 7.f}, {}, false); }
	// Split slabs on a low gable, ridge along Y, weighted with stones against the scarp wind.
	const float rise = 176.f, over = 60.f, pitch = std::atan2(rise, hx) / kDeg;
	for (const float s : {-1.f, 1.f})
	{
		const Vec3 eave(s * (hx + over), 0.f, wall - over * rise / hx + 8.f), ridge(0.f, 0.f, wall + rise + 8.f), mid = (eave + ridge) * 0.5f;
		if (b.fine)
		{
			const int rows = 7;
			for (int j = 0; j < rows; ++j)
			{
				const Vec3 at = Mix(eave, ridge, (static_cast<float>(j) + 0.55f) / rows);
				for (float y = -hy - 50.f - r.R(0.f, 40.f); y < hy + 50.f;) { const float w = r.R(54.f, 110.f); b.Bevel(r.P(0.25f) ? Mat::StoneDark : Mat::Basalt, at + Vec3(0.f, y + w * 0.5f, 6.f + r.R(-1.5f, 2.f)), {Dist(eave, ridge) / rows * 0.66f, w * 0.5f - 0.8f, 4.6f}, {-s * (pitch - 5.f) + r.R(-1.f, 1.f), r.R(-1.5f, 1.5f), 0.f}, 1.8f); y += w; }
			}
		}
		else { b.Box(Mat::StoneDark, mid, {Dist(eave, ridge) * 0.5f, hy + 50.f, 9.f}, {-s * pitch, 0.f, 0.f}, false); }
		b.Tri(Mat::Basalt, {-hx, s * hy, wall}, {hx, s * hy, wall}, {0.f, s * hy, wall + rise}, {0.f, s, 0.f});
		for (int i = 0; i < 4; ++i) { b.Ball(Mat::Rock, Mix(eave, ridge, 0.3f) + Vec3(0.f, -320.f + 210.f * static_cast<float>(i), 26.f), {20.f, 26.f, 15.f}, 9, 6); }
	}
	b.SolidHull({{-hx - over, -hy - 50.f, wall - 30.f}, {hx + over, -hy - 50.f, wall - 30.f}, {hx + over, hy + 50.f, wall - 30.f}, {-hx - over, hy + 50.f, wall - 30.f}, {0.f, -hy - 50.f, wall + rise + 18.f}, {0.f, hy + 50.f, wall + rise + 18.f}}, ST_Rough);
	for (float y = -hy - 40.f; y < hy + 40.f; y += 78.f) { b.Bevel(Mat::StoneDark, {0.f, y + 38.f, wall + rise + 20.f}, {24.f, 37.f, 9.f}, {0.f, r.R(-2.f, 2.f), 0.f}, 3.f); }
	b.Box(Mat::Basalt, {-120.f, -300.f, wall + 170.f}, {48.f, 48.f, 150.f}, {}, true, ST_Rough); b.Box(Mat::Rock, {-120.f, -300.f, wall + 326.f}, {60.f, 60.f, 9.f}, {}, false);
	// A bench, a rack of mallets, wedges in a row, and a lamp over the door.
	b.Box(Mat::WoodDark, {hx + 62.f, 300.f, 42.f}, {22.f, 96.f, 4.f}, {}, true); for (const float y : {226.f, 374.f}) { b.Box(Mat::Basalt, {hx + 62.f, y, 10.f}, {20.f, 13.f, 28.f}, {}, false); }
	for (int i = 0; i < 4; ++i) { const float y = -330.f + 34.f * static_cast<float>(i); b.Tube(Mat::DeadBark, {hx + 52.f, y, -4.f}, {hx + 16.f, y, 118.f}, 2.8f, 2.8f, 6, false); b.Box(i % 2 ? Mat::Steel : Mat::WoodDark, {hx + 20.f, y, 116.f}, {14.f, 9.f, 9.f}, {-16.f, 0.f, 0.f}, false); }
	Timber(b, {hx, 90.f, 262.f}, {hx + 74.f, 90.f, 262.f}, 5.f); b.Lantern({hx + 66.f, 90.f, 256.f}, 1.15f);
}

/** The great crane of the rim, 24 m of mast and a jib that carries a block over the pit along +X. Pegs go up the back of the mast. */
void DerrickPiece(Builder& b)
{
	const Vec3 top(0.f, 0.f, 2350.f), nose(1650.f, 0.f, 2060.f);
	b.SolidHull({{-260.f, -260.f, -kFoot}, {260.f, -260.f, -kFoot}, {260.f, 260.f, -kFoot}, {-260.f, 260.f, -kFoot}, {-230.f, -230.f, 70.f}, {230.f, -230.f, 70.f}, {230.f, 230.f, 70.f}, {-230.f, 230.f, 70.f}}, ST_Rough);
	Rng r(3u);
	if (b.fine) { for (const float s : {-1.f, 1.f}) { Laid(b, r, Mat::Basalt, {-240.f, s * 214.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 480.f, -240.f, 70.f, 26.f, 46.f); Laid(b, r, Mat::Basalt, {s * 214.f, -240.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 480.f, -240.f, 70.f, 26.f, 46.f); } b.Bevel(Mat::Rock, {0.f, 0.f, 62.f}, {238.f, 238.f, 9.f}, {}, 4.f); }
	else { b.Box(Mat::Basalt, {0.f, 0.f, 70.f - kFoot * 0.5f - 35.f}, {240.f, 240.f, kFoot * 0.5f + 35.f}, {}, false); }
	// Three legs of paired timbers, banded, and the mast between them.
	const Vec3 leg[3] = {{-205.f, 0.f, 60.f}, {140.f, -190.f, 60.f}, {140.f, 190.f, 60.f}};
	for (const Vec3& l : leg)
	{
		const Vec3 side = Norm(Cross(top - l, Vec3(0.3f, 0.2f, 0.f))) * 15.f, head = Vec3(l.x * 0.12f, l.y * 0.12f, 1500.f);
		Timber(b, l + side, head + side, 12.f, Mat::DeadBark); Timber(b, l - side, head - side, 12.f, Mat::DeadBark);
		for (int i = 1; i < 6; ++i) { const Vec3 c = Mix(l, head, static_cast<float>(i) / 6.f), d = Norm(head - l) * 7.f; b.Tube(Mat::Steel, c - d, c + d, 34.f, 34.f, 8, false); }
		b.SolidHull({l + Vec3(-28.f, -28.f, 0.f), l + Vec3(28.f, -28.f, 0.f), l + Vec3(28.f, 28.f, 0.f), l + Vec3(-28.f, 28.f, 0.f), head + Vec3(-22.f, -22.f, 0.f), head + Vec3(22.f, -22.f, 0.f), head + Vec3(22.f, 22.f, 0.f), head + Vec3(-22.f, 22.f, 0.f)}, ST_Rough);
	}
	b.Tube(Mat::DeadBark, {0.f, 0.f, 60.f}, top, 34.f, 20.f, 12, false); b.SolidBox({0.f, 0.f, 1205.f}, {30.f, 30.f, 1145.f}, {}, ST_Rough);
	for (int i = 0; i < 40; ++i) { const float z = 130.f + 54.f * static_cast<float>(i); b.Tube(Mat::WoodDark, {-20.f, -34.f, z}, {-20.f, 34.f, z}, 3.4f, 3.4f, 6, false); }
	// The jib, trussed, with a walk along its spine as wide as two feet.
	const Vec3 heel(20.f, 0.f, 1480.f);
	for (const float s : {-1.f, 1.f}) { Timber(b, heel + Vec3(0.f, s * 44.f, 0.f), nose + Vec3(0.f, s * 16.f, 0.f), 11.f, Mat::DeadBark); }
	for (int i = 0; i < 14; ++i) { const float t = (static_cast<float>(i) + 0.5f) / 14.f, w = Lerp(44.f, 16.f, t), w1 = Lerp(44.f, 16.f, t + 0.07f); Timber(b, Mix(heel, nose, t) + Vec3(0.f, -w, 0.f), Mix(heel, nose, t + 0.07f) + Vec3(0.f, w1, 0.f), 5.f); Timber(b, Mix(heel, nose, t) + Vec3(0.f, w, 0.f), Mix(heel, nose, t + 0.07f) + Vec3(0.f, -w1, 0.f), 5.f); }
	b.SolidHull({heel + Vec3(0.f, -50.f, 14.f), heel + Vec3(0.f, 50.f, 14.f), heel + Vec3(0.f, -50.f, -14.f), heel + Vec3(0.f, 50.f, -14.f), nose + Vec3(0.f, -24.f, 14.f), nose + Vec3(0.f, 24.f, 14.f), nose + Vec3(0.f, -24.f, -14.f), nose + Vec3(0.f, 24.f, -14.f)}, ST_Rough);
	Slack(b, top, nose, 30.f, 4.f); Slack(b, top, Mix(heel, nose, 0.5f), 18.f, 3.f); Slack(b, top, {-900.f, -520.f, 0.f}, 40.f, 4.f); Slack(b, top, {-900.f, 520.f, 0.f}, 40.f, 4.f);
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::Basalt, {-920.f, s * 530.f, -10.f}, {60.f, 60.f, 46.f}, {0.f, 30.f, 0.f}, true, ST_Rough); }
	Sheave(b, nose + Vec3(26.f, 0.f, -20.f), {0.f, 1.f, 0.f}, 46.f); Sheave(b, top - Vec3(-30.f, 0.f, 70.f), {0.f, 1.f, 0.f}, 40.f);
	// The block it was lifting when the work stopped.
	b.Tube(Mat::Rope, nose + Vec3(70.f, 0.f, -30.f), nose + Vec3(70.f, 0.f, -580.f), 4.f, 4.f, 6, false);
	const Vec3 load = nose + Vec3(70.f, 0.f, -740.f); // a drop from the jib that hurts nobody
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::Rope, load + Vec3(s * 200.f, 0.f, 62.f), load + Vec3(0.f, 0.f, 160.f), 3.4f, 3.4f, 6, false); b.Box(Mat::Rope, load + Vec3(s * 200.f, 0.f, 0.f), {5.f, 72.f, 62.f}, {}, false); }
	b.Box(Mat::Basalt, load, {290.f, 68.f, 58.f}, {}, false); b.SolidBox(load, {290.f, 70.f, 60.f}, {}, ST_Rough);
	// The treadwheel that drives it, 5 m across, beside the mast.
	for (const float y : {250.f, 390.f}) { Sheave(b, {-40.f, y, 330.f}, {0.f, 1.f, 0.f}, 240.f); }
	for (int i = 0; i < 24; ++i) { const float a = 15.f * static_cast<float>(i); b.Box(Mat::WoodDark, {-40.f + std::cos(a * kDeg) * 236.f, 320.f, 330.f + std::sin(a * kDeg) * 236.f}, {4.f, 76.f, 29.f}, {a, 0.f, 0.f}, false); }
	b.SolidBox({-40.f, 320.f, 330.f}, {236.f, 80.f, 110.f}); b.SolidBox({-40.f, 320.f, 330.f}, {110.f, 80.f, 236.f}); b.SolidBox({-40.f, 320.f, 330.f}, {180.f, 80.f, 180.f});
	for (const float y : {216.f, 424.f}) { Timber(b, {-190.f, y, -20.f}, {-40.f, y, 344.f}, 11.f); Timber(b, {110.f, y, -20.f}, {-40.f, y, 344.f}, 11.f); }
	b.Lantern(nose + Vec3(-40.f, 40.f, -30.f), 1.8f); b.Lantern({60.f, 0.f, 1440.f}, 1.8f);
}

/** The head of a pair of lifts. The edge of the rock is at x = 0 and the cars hang outside it, 2.8 m to either side of the middle, 2.7 m out. */
void LiftFramePiece(Builder& b)
{
	Rng r(9u);
	// A sill of black stone at the edge.
	b.SolidBox({-150.f, 0.f, -kFoot * 0.5f}, {170.f, 620.f, kFoot * 0.5f}, {}, ST_Rough);
	if (b.fine) { Laid(b, r, Mat::Basalt, {-6.f, -620.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 1240.f, -kFoot, -12.f, 26.f, 46.f); for (int i = 0; i < 5; ++i) { for (int k = 0; k < 11; ++k) { b.Bevel(Mat::Rock, {-284.f + 67.f * static_cast<float>(i), -564.f + 112.8f * static_cast<float>(k), -8.f + r.R(-1.f, 1.f)}, {33.f, 55.8f, 8.f}, {}, 2.f); } } }
	else { b.Box(Mat::Basalt, {-150.f, 0.f, -kFoot * 0.5f - 4.f}, {170.f, 620.f, kFoot * 0.5f - 4.f}, {}, false); b.Box(Mat::Rock, {-150.f, 0.f, -4.f}, {170.f, 620.f, 4.f}, {}, false); }
	// Three bents carry the head beam out over the drop.
	for (const float y : {-560.f, 0.f, 560.f})
	{
		b.Box(Mat::WoodRed, {-40.f, y, 390.f}, {17.f, 17.f, 390.f}, {}, true, ST_Rough); b.Box(Mat::WoodRed, {-280.f, y, 330.f}, {15.f, 15.f, 330.f}, {}, true, ST_Rough);
		Timber(b, {-290.f, y, 640.f}, {470.f, y, 792.f}, 15.f, Mat::WoodRed); Timber(b, {-40.f, y, 420.f}, {330.f, y, 752.f}, 11.f, Mat::WoodRed); Timber(b, {-280.f, y, 40.f}, {-40.f, y, 380.f}, 9.f, Mat::WoodDark);
		if (b.fine) { for (const float z : {60.f, 300.f, 560.f}) { b.Box(Mat::Steel, {-40.f, y, z}, {18.6f, 18.6f, 5.f}, {}, false); } }
	}
	for (const float x : {120.f, 270.f, 420.f}) { b.Box(Mat::WoodRed, {x, 0.f, 740.f + 0.2f * x}, {13.f, 600.f, 13.f}, {}, false); }
	b.SolidBox({90.f, 0.f, 760.f}, {390.f, 600.f, 26.f}, {11.f, 0.f, 0.f}, ST_Rough);
	Thatch(b, {60.f, 0.f, 852.f}, 460.f, 690.f, 150.f, 480.f, 11u);
	// One great wheel between the cars, one small one over each.
	Sheave(b, {270.f, 0.f, 690.f}, {1.f, 0.f, 0.f}, 74.f);
	for (const float s : {-1.f, 1.f}) { Sheave(b, {270.f, s * 280.f, 712.f}, {1.f, 0.f, 0.f}, 40.f); Timber(b, {270.f, s * 280.f, 712.f}, {270.f, s * 280.f, 800.f}, 6.f); b.Tube(Mat::Rope, {270.f, s * 58.f, 748.f}, {270.f, s * 270.f, 750.f}, 3.4f, 3.4f, 6, false); }
	// Rails keep people off the edge, except where a car stops.
	for (const float s : {-1.f, 1.f}) { for (const float z : {50.f, 100.f}) { Timber(b, {4.f, s * 545.f, z}, {4.f, s * 505.f, z}, 4.f); } }
	Timber(b, {4.f, -52.f, 100.f}, {4.f, 52.f, 100.f}, 4.f); Timber(b, {4.f, -52.f, 50.f}, {4.f, 52.f, 50.f}, 4.f); b.SolidBox({4.f, 0.f, 52.f}, {6.f, 54.f, 54.f});
	b.Lantern({-24.f, -520.f, 560.f}, 1.3f); b.Lantern({-24.f, 520.f, 560.f}, 1.3f); b.Lantern({300.f, 24.f, 736.f}, 1.2f);
}

/** One car: 4.4 m square, open towards the rock on -X and away from it, with a brake post in the middle of one side. Its deck is at zero. */
void LiftCarPiece(Builder& b)
{
	b.Box(Mat::WoodDark, {0.f, 0.f, -6.f}, {220.f, 218.f, 6.f}, {}, false); b.SolidBox({0.f, 0.f, -14.f}, {220.f, 218.f, 14.f});
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodRed, {0.f, s * 190.f, -24.f}, {224.f, 14.f, 14.f}, {}, false); b.Box(Mat::WoodRed, {s * 190.f, 0.f, -24.f}, {14.f, 220.f, 14.f}, {}, false); }
	for (const float x : {-206.f, 206.f}) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodRed, {x, s * 206.f, 150.f}, {10.f, 10.f, 150.f}, {}, false); Timber(b, {x, s * 206.f, 296.f}, {0.f, 0.f, 470.f}, 8.f, Mat::WoodRed); } }
	for (const float s : {-1.f, 1.f}) { for (const float z : {54.f, 108.f}) { Timber(b, {-206.f, s * 206.f, z}, {206.f, s * 206.f, z}, 5.f); } if (b.fine) { for (int i = 0; i < 7; ++i) { b.Tube(Mat::WoodDark, {-154.f + 51.f * static_cast<float>(i), s * 206.f, 0.f}, {-154.f + 51.f * static_cast<float>(i), s * 206.f, 108.f}, 3.f, 3.f, 6, false); } } }
	b.Tube(Mat::Steel, {0.f, 0.f, 452.f}, {0.f, 0.f, 486.f}, 20.f, 20.f, 10, false); b.Tube(Mat::Bronze, {0.f, 0.f, 486.f}, {0.f, 0.f, 520.f}, 8.f, 8.f, 8, false);
	// Solid at the corners and along the two railed sides. The deck comes first, because a moving car asks for it.
	for (const float s : {-1.f, 1.f}) { b.SolidBox({0.f, s * 206.f, 56.f}, {216.f, 7.f, 56.f}); for (const float x : {-206.f, 206.f}) { b.SolidBox({x, s * 206.f, 150.f}, {10.f, 10.f, 150.f}); } }
	b.SolidBox({0.f, 182.f, 50.f}, {18.f, 17.f, 50.f});
	// The brake: a post, a drum and a long red handle.
	b.Box(Mat::WoodDark, {0.f, 178.f, 46.f}, {13.f, 13.f, 46.f}, {}, false); b.Tube(Mat::Bronze, {-18.f, 178.f, 86.f}, {18.f, 178.f, 86.f}, 17.f, 17.f, 14, false); b.Tube(Mat::ClothRed, {0.f, 178.f, 90.f}, {-38.f, 178.f, 152.f}, 3.6f, 3.f, 8, false); b.Ball(Mat::ClothRed, {-39.f, 178.f, 154.f}, {6.f, 6.f, 6.f}, 8, 6);
	b.Lantern({150.f, 150.f, 324.f}, 1.f);
}

/** Ten metres of lift rope, hanging down from zero. Stretched to the length that is needed. */
void LiftRopePiece(Builder& b) { for (int i = 0; i < 3; ++i) { const Vec3 d = YawDir(120.f * static_cast<float>(i)) * 2.4f; b.Tube(Mat::Rope, d, d - Vec3(0.f, 0.f, 1000.f), 2.8f, 2.8f, b.fine ? 8 : 5, false); } }

/** Columns that broke off at different heights: a stair for whoever can jump, up to 9 m. */
void BasaltColumnsPiece(Builder& b)
{
	constexpr float r = 74.f, dx = 1.5f * r, dy = 1.7320508f * r;
	for (int q = -2; q <= 2; ++q)
	{
		for (int k = -2; k <= 2; ++k)
		{
			const float x = dx * static_cast<float>(q), y = dy * (static_cast<float>(k) + (q & 1 ? 0.5f : 0.f));
			const float away = std::hypot(x, y);
			if (away > 330.f) { continue; }
			// They climb in a spiral, about a metre at a time.
			const float turn = (DirYaw({x, y, 0.f}) + 180.f) / 360.f, top = away < 10.f ? 905.f : 120.f + 560.f * turn + (away < 200.f ? 210.f : 0.f) + 46.f * (Hash2(q, k, 5u) - 0.5f);
			Prism(b, {x, y, 0.f}, r * 0.985f, -kFoot, top, 0.f, static_cast<uint32_t>(q * 11 + k * 3 + 90));
		}
	}
	Rng g(27u);
	for (int i = 0; i < 5; ++i) { const float a = g.R(0.f, 360.f), d = g.R(370.f, 470.f); const Vec3 at = YawDir(a) * d; const Vec3 l = YawDir(g.R(0.f, 360.f)) * g.R(50.f, 110.f); b.Tube(Mat::Basalt, at - l + Vec3(0.f, 0.f, 20.f), at + l + Vec3(0.f, 0.f, 34.f), 44.f, 42.f, 6, true, true, ST_Rough); }
}

/** Blocks waiting for a cart: two courses on sleepers, slings, chalk marks. 4 m along Y and head high. */
void BlockStackPiece(Builder& b)
{
	Rng r(12u);
	for (const float y : {-140.f, 140.f}) { b.Box(Mat::WoodDark, {0.f, y, -8.f}, {150.f, 14.f, 16.f}, {}, false); }
	const auto Block = [&](const Vec3& c, const Vec3& h, float yaw) { b.Box(Mat::Basalt, c, h, {0.f, yaw, 0.f}, false); b.SolidBox(c, h, {0.f, yaw, 0.f}, ST_Rough); };
	Block({-66.f, -104.f, 60.f}, {62.f, 98.f, 52.f}, 0.f); Block({66.f, -100.f, 58.f}, {61.f, 100.f, 50.f}, 1.f); Block({-64.f, 104.f, 59.f}, {63.f, 99.f, 51.f}, -1.f); Block({68.f, 106.f, 60.f}, {60.f, 97.f, 52.f}, 0.f);
	Block({-30.f, -70.f, 160.f}, {64.f, 104.f, 48.f}, 3.f); Block({-20.f, 140.f, 156.f}, {90.f, 60.f, 45.f}, -4.f);
	b.SolidBox({0.f, 0.f, -60.f}, {130.f, 205.f, 70.f}, {}, ST_Rough);
	b.Box(Mat::Basalt, {250.f, -40.f, 28.f}, {54.f, 88.f, 46.f}, {0.f, 24.f, 0.f}, true, ST_Rough);
	for (const float y : {-118.f, -22.f}) { b.Box(Mat::Rope, {-30.f, y, 210.f}, {67.f, 5.f, 2.f}, {0.f, 3.f, 0.f}, false); for (const float s : {-1.f, 1.f}) { b.Box(Mat::Rope, {-30.f + s * 66.f, y, 162.f}, {2.f, 5.f, 50.f}, {0.f, 3.f, 0.f}, false); } }
	for (int i = 0; i < 6; ++i) { b.Box(Mat::Rock, {-14.f + r.R(-40.f, 40.f), 120.f + r.R(-30.f, 40.f), 202.6f}, {r.R(2.f, 16.f), 1.4f, 0.6f}, {0.f, r.R(0.f, 90.f), 0.f}, false); }
	for (int i = 0; i < 14; ++i) { const float a = r.R(0.f, 360.f), s = r.R(6.f, 18.f); b.Ball(Mat::Basalt, YawDir(a) * r.R(210.f, 330.f) + Vec3(0.f, 0.f, 3.f), {s, s * 0.8f, s * 0.6f}, 7, 5); }
	if (b.fine) { for (const Vec3& c : {Vec3(-66.f, -104.f, 113.f), Vec3(68.f, 106.f, 113.f)}) { for (int i = 0; i < 5; ++i) { b.Tube(Mat::Steel, c + Vec3(-40.f + 20.f * static_cast<float>(i), 78.f, -2.f), c + Vec3(-40.f + 20.f * static_cast<float>(i), 78.f, 9.f), 2.2f, 3.f, 6, false); } } }
}

/** The bridge over the fault: 102 m between two portals, falling 4 m along +X, its road hung on four chains. The origin is in the middle of the road. */
void ChainBridgePiece(Builder& b)
{
	constexpr float span = 5080.f, fall = 200.f, sag = 130.f, high = 1360.f, side = 322.f;
	const auto Road = [&](float x) { const float t = x / span; return -fall * t - sag * (1.f - t * t); };
	const auto Cable = [&](float x) { const float t = x / span; return -fall * t + 150.f + (high - 150.f) * t * t; };
	for (const float e : {-1.f, 1.f})
	{
		const float x = e * (span + 60.f), z = Road(e * span);
		for (const float s : {-1.f, 1.f})
		{
			b.SolidHull({{x - 120.f, s * 400.f - 95.f, z - 900.f}, {x + 120.f, s * 400.f - 95.f, z - 900.f}, {x + 120.f, s * 400.f + 95.f, z - 900.f}, {x - 120.f, s * 400.f + 95.f, z - 900.f}, {x - 84.f, s * 400.f - 78.f, z + high}, {x + 84.f, s * 400.f - 78.f, z + high}, {x + 84.f, s * 400.f + 78.f, z + high}, {x - 84.f, s * 400.f + 78.f, z + high}}, ST_Rough);
			Rng r(static_cast<uint32_t>(31.f + e * 3.f + s));
			const int n = 34;
			for (int i = 0; i < n; ++i)
			{
				const float t0 = static_cast<float>(i) / n, t1 = static_cast<float>(i + 1) / n, h = Lerp(-900.f, high, (t0 + t1) * 0.5f), k = (t0 + t1) * 0.5f;
				const Vec3 half(Lerp(120.f, 84.f, k), Lerp(95.f, 78.f, k), (high + 900.f) / n * 0.5f - 0.6f);
				if (b.fine) { b.Bevel(Mat::Basalt, {x, s * 400.f, z + h}, half + Vec3(r.R(-2.f, 3.f), r.R(-2.f, 3.f), 0.f), {0.f, r.R(-0.6f, 0.6f), 0.f}, 5.f); }
				else if (i == 0) { b.Box(Mat::Basalt, {x, s * 400.f, z + (high - 900.f) * 0.5f}, {100.f, 86.f, (high + 900.f) * 0.5f}, {}, false); }
			}
			b.Box(Mat::Rock, {x, s * 400.f, z + high + 14.f}, {104.f, 98.f, 16.f}, {}, false); b.Lantern({x - e * 104.f, s * 316.f, z + 560.f}, 1.6f);
			// Back stays run down behind the portal into the rock.
			std::vector<Vec3> stay; for (int i = 0; i <= 10; ++i) { stay.push_back(Mix({x, s * 400.f, z + high - 40.f}, {x + e * 1150.f, s * 430.f, z - 40.f}, static_cast<float>(i) / 10.f)); }
			Chain(b, stay, 9.f); b.Box(Mat::Basalt, {x + e * 1150.f, s * 430.f, z - 60.f}, {100.f, 70.f, 90.f}, {}, true, ST_Rough);
		}
		b.Box(Mat::Basalt, {x, 0.f, z + high - 90.f}, {70.f, 330.f, 90.f}, {}, true, ST_Rough); b.Box(Mat::Rock, {x, 0.f, z + high + 14.f}, {92.f, 480.f, 14.f}, {}, true, ST_Rough);
		b.Ball(Mat::Bronze, {x - e * 74.f, 0.f, z + high - 90.f}, {12.f, 62.f, 62.f}, 20, 12);
	}
	// Chains, hangers and rails.
	const int bays = 40;
	for (const float s : {-1.f, 1.f})
	{
		std::vector<Vec3> line;
		for (int i = 0; i <= bays * 2; ++i) { const float x = Lerp(-span - 60.f, span + 60.f, static_cast<float>(i) / (bays * 2.f)); line.push_back({x, s * 400.f - s * 60.f * (1.f - (x / span) * (x / span)), Cable(std::clamp(x, -span, span))}); }
		if (!b.fine) { std::vector<Vec3> few; for (size_t i = 0; i < line.size(); i += 4) { few.push_back(line[i]); } line = few; }
		Chain(b, line, 10.f);
		for (int i = 1; i < bays; ++i)
		{
			const float x = Lerp(-span, span, static_cast<float>(i) / bays), z = Road(x), y = s * 400.f - s * 60.f * (1.f - (x / span) * (x / span));
			b.Tube(Mat::Steel, {x, y, Cable(x)}, {x, s * side, z - 14.f}, 3.f, 3.f, 5, false);
			b.Box(Mat::WoodDark, {x, s * side, z + 46.f}, {5.f, 5.f, 60.f}, {}, false);
			if (i % 10 == 5) { b.Lantern({x, s * (side - 16.f), z + 100.f}, 0.9f); }
		}
		for (int i = 0; i < 10; ++i)
		{
			const float x0 = Lerp(-span, span, static_cast<float>(i) / 10.f), x1 = Lerp(-span, span, static_cast<float>(i + 1) / 10.f);
			for (const float h : {52.f, 100.f}) { b.Tube(Mat::Rope, {x0, s * side, Road(x0) + h}, {x1, s * side, Road(x1) + h}, 3.f, 3.f, 6, false); }
			b.SolidHull({{x0, s * side - 5.f, Road(x0) - 20.f}, {x0, s * side + 5.f, Road(x0) - 20.f}, {x1, s * side - 5.f, Road(x1) - 20.f}, {x1, s * side + 5.f, Road(x1) - 20.f}, {x0, s * side - 5.f, Road(x0) + 112.f}, {x0, s * side + 5.f, Road(x0) + 112.f}, {x1, s * side - 5.f, Road(x1) + 112.f}, {x1, s * side + 5.f, Road(x1) + 112.f}});
		}
	}
	// The road: planks on bearers. The solid under it is ten straight lengths, extended a little into both banks.
	for (int i = 0; i < 10; ++i)
	{
		const float x0 = i == 0 ? -span - 160.f : Lerp(-span, span, static_cast<float>(i) / 10.f), x1 = i == 9 ? span + 160.f : Lerp(-span, span, static_cast<float>(i + 1) / 10.f), z0 = Road(std::max(x0, -span)), z1 = Road(std::min(x1, span));
		b.SolidHull({{x0, -side, z0}, {x0, side, z0}, {x1, -side, z1}, {x1, side, z1}, {x0, -side, z0 - 24.f}, {x0, side, z0 - 24.f}, {x1, -side, z1 - 24.f}, {x1, side, z1 - 24.f}});
		if (!b.fine) { b.Quad(Mat::WoodDark, {x0, -side, z0}, {x0, side, z0}, {x1, side, z1}, {x1, -side, z1}, {0.f, 0.f, 1.f}); b.Quad(Mat::WoodDark, {x0, -side, z0 - 22.f}, {x0, side, z0 - 22.f}, {x1, side, z1 - 22.f}, {x1, -side, z1 - 22.f}, {0.f, 0.f, -1.f}); }
		for (const float y : {-240.f, 0.f, 240.f}) { Timber(b, {x0, y, z0 - 20.f}, {x1, y, z1 - 20.f}, 11.f); }
		if (b.fine)
		{
			Rng r(static_cast<uint32_t>(i) + 501u);
			const Vec3 d = Norm(Vec3(x1 - x0, 0.f, z1 - z0));
			for (float x = x0; x < x1 - 1.f;) { const float w = std::min(r.R(24.f, 34.f), x1 - x), c = x + w * 0.5f; b.Bevel(r.P(0.35f) ? Mat::DeadBark : Mat::WoodDark, {c, r.R(-6.f, 6.f), Lerp(z0, z1, (c - x0) / (x1 - x0)) - 5.f + r.R(-1.f, 0.f)}, {w * 0.5f - 0.7f, side + r.R(-8.f, 6.f), 5.f}, {std::asin(d.z) / kDeg, r.R(-0.5f, 0.5f), 0.f}, 1.f); x += w; }
		}
	}
}

/** One span of the crossing, pier to pier: 40.4 m of deck on a pointed arch. The deck is at zero in the middle and falls along +X, gently or by 8.8 m. */
void CrossingSpanPiece(Builder& b, bool steep)
{
	constexpr float half = 2030.f;
	const float drop = steep ? 881.8f / 4032.f : 80.f / 4032.f;
	const auto Z = [&](float x) { return -drop * x; };
	const float pitch = -std::atan(drop) / kDeg;
	Rng r(steep ? 211u : 199u);
	b.SolidHull({{-half, -300.f, Z(-half)}, {-half, 300.f, Z(-half)}, {half, -300.f, Z(half)}, {half, 300.f, Z(half)}, {-half, -300.f, Z(-half) - 190.f}, {-half, 300.f, Z(-half) - 190.f}, {half, -300.f, Z(half) - 190.f}, {half, 300.f, Z(half) - 190.f}}, ST_Rough);
	for (const float s : {-1.f, 1.f}) { b.SolidHull({{-half, s * 262.f, Z(-half)}, {-half, s * 306.f, Z(-half)}, {half, s * 262.f, Z(half)}, {half, s * 306.f, Z(half)}, {-half, s * 262.f, Z(-half) + 92.f}, {-half, s * 306.f, Z(-half) + 92.f}, {half, s * 262.f, Z(half) + 92.f}, {half, s * 306.f, Z(half) + 92.f}}, ST_Rough); }
	// The arch below, sheared with the road.
	const int n = b.fine ? 28 : 8;
	const auto Under = [&](float t) { const float x = Lerp(-1660.f, 1660.f, t), u = std::fabs(x) / 1660.f; return Vec3(x, 0.f, Z(x) - 250.f - 1180.f * (1.f - std::sqrt(std::max(0.f, 1.f - u * u * 0.98f)))); };
	for (int i = 0; i < n; ++i)
	{
		const Vec3 p = Under(static_cast<float>(i) / static_cast<float>(n)), q = Under(static_cast<float>(i + 1) / static_cast<float>(n));
		for (const float s : {-1.f, 1.f}) { b.Quad(Mat::StoneMoss, {p.x, s * 284.f, p.z}, {q.x, s * 284.f, q.z}, {q.x, s * 284.f, Z(q.x) - 160.f}, {p.x, s * 284.f, Z(p.x) - 160.f}, {0.f, s, 0.f}); }
		b.Quad(Mat::StoneDark, {p.x, -284.f, p.z}, {p.x, 284.f, p.z}, {q.x, 284.f, q.z}, {q.x, -284.f, q.z}, {-p.x * 0.4f, 0.f, -400.f});
		if (b.fine) { const Vec3 mid = (p + q) * 0.5f, d = Norm(q - p); for (const float s : {-1.f, 1.f}) { b.Bevel(Mat::Rock, mid + Vec3(0.f, s * 284.f, 22.f), {Dist(p, q) * 0.5f - 1.f, 16.f, 30.f}, {std::asin(d.z) / kDeg, 0.f, 0.f}, 4.f); } }
	}
	for (const float e : {-1.f, 1.f}) { for (const float s : {-1.f, 1.f}) { b.Quad(Mat::StoneMoss, {e * 1660.f, s * 284.f, Z(e * 1660.f) - 160.f}, {e * half, s * 284.f, Z(e * half) - 160.f}, {e * half, s * 284.f, Z(e * half) - 1500.f}, {e * 1660.f, s * 284.f, Z(e * 1660.f) - 1340.f}, {0.f, s, 0.f}); } }
	b.SolidHull({{-half, -270.f, Z(-half) - 180.f}, {-half, 270.f, Z(-half) - 180.f}, {-1500.f, -270.f, Z(-1500.f) - 180.f}, {-1500.f, 270.f, Z(-1500.f) - 180.f}, {-half, -270.f, Z(-half) - 1300.f}, {-half, 270.f, Z(-half) - 1300.f}}, ST_Rough);
	b.SolidHull({{half, -270.f, Z(half) - 180.f}, {half, 270.f, Z(half) - 180.f}, {1500.f, -270.f, Z(1500.f) - 180.f}, {1500.f, 270.f, Z(1500.f) - 180.f}, {half, -270.f, Z(half) - 1300.f}, {half, 270.f, Z(half) - 1300.f}}, ST_Rough);
	if (!b.fine)
	{
		b.Box(Mat::Stone, {0.f, 0.f, -90.f}, {half / std::cos(pitch * kDeg), 300.f, 88.f}, {pitch, 0.f, 0.f}, false);
		for (const float s : {-1.f, 1.f}) { b.Box(Mat::Stone, {0.f, s * 284.f, 46.f}, {half / std::cos(pitch * kDeg), 22.f, 46.f}, {pitch, 0.f, 0.f}, false); }
		return;
	}
	b.Box(Mat::StoneDark, {0.f, 0.f, -100.f}, {half / std::cos(pitch * kDeg), 296.f, 84.f}, {pitch, 0.f, 0.f}, false);
	const int rows = 40;
	for (int i = 0; i < rows; ++i)
	{
		const float x = Lerp(-half, half, (static_cast<float>(i) + 0.5f) / rows), len = half / rows - 0.8f;
		for (float y = -258.f; y < 257.f;) { const float w = std::min(r.R(56.f, 116.f), 258.f - y); b.Bevel(r.P(0.2f) ? Mat::StoneMoss : Mat::Stone, {x, y + w * 0.5f, Z(x) - 9.f + r.R(-1.6f, 1.f)}, {len, w * 0.5f - 0.8f, 10.f}, {pitch, 0.f, r.R(-0.5f, 0.5f)}, 2.4f); y += w; }
		for (const float s : {-1.f, 1.f})
		{
			b.Bevel(Mat::Stone, {x, s * 284.f, Z(x) + 34.f}, {len, 19.f, 40.f}, {pitch, 0.f, 0.f}, 3.f);
			if (i % 2 == 0 && !r.P(0.06f)) { b.Bevel(Mat::Rock, {x + half / rows, s * 284.f, Z(x + half / rows) + 82.f}, {half / rows * 2.f - 1.f, 25.f, 10.f}, {pitch, 0.f, 0.f}, 3.f); }
			b.Bevel(Mat::Rock, {x, s * 298.f, Z(x) - 26.f}, {len, 14.f, 16.f}, {pitch, 0.f, 0.f}, 4.f);
		}
	}
	for (int i = 0; i < 16; ++i) { const float x = r.R(-half, half); Tuft(b, r, {x, (r.P(0.5f) ? 1.f : -1.f) * r.R(236.f, 258.f), Z(x)}, r.R(18.f, 34.f), r.R(20.f, 48.f), 2); }
}

/** What is left of a fallen span: 13 m of deck from the pier at the origin towards the gap along +X, going down (-1) or up (+1) as the road did. The masons put a gallows on its end, and their cable reaches to the middle of the gap. */
void CrossingStubPiece(Builder& b, float rise)
{
	constexpr float drop = 881.8f / 4032.f, end = 1300.f;
	const auto Z = [&](float x) { return rise * drop * x; };
	const float pitch = std::atan(rise * drop) / kDeg;
	Rng r(rise > 0.f ? 233u : 229u);
	const auto Deck = [&](float x0, float x1, float y0, float y1, float top, float low, uint32_t tags) { b.SolidHull({{x0, y0, Z(x0) + low}, {x0, y1, Z(x0) + low}, {x1, y0, Z(x1) + low}, {x1, y1, Z(x1) + low}, {x0, y0, Z(x0) + top}, {x0, y1, Z(x0) + top}, {x1, y0, Z(x1) + top}, {x1, y1, Z(x1) + top}}, tags); };
	Deck(-300.f, end, -300.f, 300.f, 0.f, -190.f, ST_Rough); Deck(-300.f, 420.f, -270.f, 270.f, -180.f, -900.f, ST_Rough); Deck(420.f, 900.f, -270.f, 270.f, -180.f, -420.f, ST_Rough);
	for (const float s : {-1.f, 1.f}) { Deck(-300.f, 760.f, s > 0.f ? 262.f : -306.f, s > 0.f ? 306.f : -262.f, 92.f, 0.f, ST_Rough); }
	if (b.fine)
	{
		b.Box(Mat::StoneDark, {end * 0.5f - 160.f, 0.f, Z(end * 0.5f - 160.f) - 100.f}, {(end + 280.f) * 0.5f / std::cos(pitch * kDeg), 292.f, 84.f}, {pitch, 0.f, 0.f}, false);
		for (int i = 0; i < 33; ++i)
		{
			const float x = -276.f + 48.f * static_cast<float>(i), len = 23.4f;
			for (float y = -258.f; y < 257.f;) { const float w = std::min(r.R(56.f, 116.f), 258.f - y); if (x < 1160.f || r.P(0.8f)) { b.Bevel(r.P(0.25f) ? Mat::StoneMoss : Mat::Stone, {x + (x > 1100.f ? r.R(-6.f, 22.f) : 0.f), y + w * 0.5f, Z(x) - 9.f + r.R(-2.f, 1.f)}, {len, w * 0.5f - 0.8f, 10.f}, {pitch, r.R(-0.8f, 0.8f), r.R(-0.7f, 0.7f)}, 2.4f); } y += w; }
			for (const float s : {-1.f, 1.f}) { if (x < 740.f + 60.f * s) { b.Bevel(Mat::Stone, {x, s * 284.f, Z(x) + 34.f}, {len, 19.f, 40.f}, {pitch, 0.f, 0.f}, 3.f); if (x < 600.f) { b.Bevel(Mat::Rock, {x, s * 284.f, Z(x) + 82.f}, {len, 25.f, 10.f}, {pitch, 0.f, 0.f}, 3.f); } } if (x < end - 60.f) { b.Bevel(Mat::Rock, {x, s * 298.f, Z(x) - 26.f}, {len, 14.f, 16.f}, {pitch, 0.f, 0.f}, 4.f); } }
		}
		// Broken stone hangs in the last of the arch.
		for (int i = 0; i < 46; ++i) { const float x = r.R(200.f, end - 20.f), deep = Lerp(900.f, 190.f, Smooth(300.f, 1200.f, x)); b.Bevel(r.P(0.4f) ? Mat::Rock : Mat::StoneMoss, {x, r.R(-250.f, 250.f), Z(x) - r.R(170.f, deep)}, {r.R(26.f, 60.f), r.R(26.f, 60.f), r.R(20.f, 46.f)}, {r.R(-18.f, 18.f), r.R(0.f, 90.f), r.R(-18.f, 18.f)}, 5.f); }
	}
	else
	{
		b.Box(Mat::Stone, {end * 0.5f - 150.f, 0.f, Z(end * 0.5f - 150.f) - 95.f}, {(end + 300.f) * 0.5f / std::cos(pitch * kDeg), 300.f, 93.f}, {pitch, 0.f, 0.f}, false);
		for (const float s : {-1.f, 1.f}) { b.Box(Mat::Stone, {230.f, s * 284.f, Z(230.f) + 46.f}, {530.f / std::cos(pitch * kDeg), 22.f, 46.f}, {pitch, 0.f, 0.f}, false); }
	}
	for (const float s : {-1.f, 1.f}) { b.Quad(Mat::StoneMoss, {-300.f, s * 272.f, Z(-300.f) - 170.f}, {940.f, s * 272.f, Z(940.f) - 170.f}, {900.f, s * 272.f, Z(900.f) - 420.f}, {420.f, s * 272.f, Z(420.f) - 900.f}, {0.f, s, 0.f}); b.Quad(Mat::StoneMoss, {-300.f, s * 272.f, Z(-300.f) - 170.f}, {420.f, s * 272.f, Z(420.f) - 900.f}, {380.f, s * 272.f, Z(380.f) - 1300.f}, {-300.f, s * 272.f, Z(-300.f) - 1300.f}, {0.f, s, 0.f}); }
	b.Quad(Mat::StoneDark, {380.f, -272.f, Z(380.f) - 1300.f}, {380.f, 272.f, Z(380.f) - 1300.f}, {900.f, 272.f, Z(900.f) - 420.f}, {900.f, -272.f, Z(900.f) - 420.f}, {1.f, 0.f, -0.6f}); b.Quad(Mat::StoneDark, {900.f, -272.f, Z(900.f) - 420.f}, {900.f, 272.f, Z(900.f) - 420.f}, {1200.f, 272.f, Z(1200.f) - 180.f}, {1200.f, -272.f, Z(1200.f) - 180.f}, {1.f, 0.f, -0.6f});
	// The gallows: two legs, a head, a lamp, and the cable out over the drop.
	const float z = Z(1080.f), top = Z(end) + 950.f;
	for (const float s : {-1.f, 1.f}) { Timber(b, {1080.f, s * 236.f, z - 30.f}, {1160.f, s * 96.f, top + 20.f}, 12.f, Mat::DeadBark, true, ST_Rough); Timber(b, {720.f, s * 236.f, Z(720.f) - 20.f}, {1140.f, s * 100.f, top - 160.f}, 8.f, Mat::DeadBark); Lash(b, {1154.f, s * 104.f, top - 40.f}, {0.f, 0.f, 1.f}, 17.f); }
	Timber(b, {1160.f, -150.f, top}, {1160.f, 150.f, top}, 13.f); Timber(b, {1120.f, 0.f, top + 18.f}, {end + 60.f, 0.f, top + 18.f}, 11.f);
	Slack(b, {end + 40.f, 0.f, top}, {2030.f, 0.f, Z(2030.f) + 950.f}, 6.f, 3.4f);
	b.Lantern({1160.f, -120.f, top - 14.f}, 1.5f);
}

/** Twenty metres of pier, to stack from the road down. The top course is wider and carries the arches. */
void CrossingPierPiece(Builder& b)
{
	Rng r(7u);
	b.SolidBox({0.f, 0.f, -1000.f}, {330.f, 300.f, 1000.f}, {}, ST_Rough);
	b.Box(Mat::Stone, {0.f, 0.f, -26.f}, {372.f, 342.f, 26.f}, {}, false); b.Box(Mat::Rock, {0.f, 0.f, -62.f}, {350.f, 320.f, 12.f}, {}, false);
	if (!b.fine) { b.Box(Mat::StoneMoss, {0.f, 0.f, -1030.f}, {330.f, 300.f, 970.f}, {}, false); return; }
	b.Box(Mat::StoneDark, {0.f, 0.f, -1030.f}, {286.f, 256.f, 970.f}, {}, false);
	for (const float s : {-1.f, 1.f}) { Laid(b, r, Mat::StoneMoss, {-330.f, s * 274.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 660.f, -2000.f, -74.f, 26.f, 74.f); Laid(b, r, Mat::StoneMoss, {s * 304.f, -300.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 600.f, -2000.f, -74.f, 26.f, 74.f); }
}

/** The gate the Sculptor left on the crossing: two stone porters hold up the lintel. The opening is 5 m wide and 6 m high, and is passed along X. */
void CrossingGatePiece(Builder& b)
{
	for (const float s : {-1.f, 1.f})
	{
		// Wings outside the parapet, too smooth to climb.
		b.Box(Mat::Stone, {0.f, s * 520.f, 330.f}, {90.f, 150.f, 760.f}, {}, true, ST_NoClimb); b.Box(Mat::Rock, {0.f, s * 520.f, 1100.f}, {106.f, 166.f, 14.f}, {}, false);
		b.SolidHull({{-110.f, s * 260.f, -40.f}, {110.f, s * 260.f, -40.f}, {110.f, s * 440.f, -40.f}, {-110.f, s * 440.f, -40.f}, {-80.f, s * 258.f, 640.f}, {80.f, s * 258.f, 640.f}, {80.f, s * 430.f, 640.f}, {-80.f, s * 430.f, 640.f}}, ST_NoClimb);
		for (const float f : {-1.f, 1.f})
		{
			// A porter on each face: feet, knees, a folded robe, two raised arms, a bowed head.
			const Vec3 at(f * 62.f, s * 345.f, 0.f);
			if (b.fine)
			{
				b.Blob(Mat::Stone, at + Vec3(-120.f, -125.f, -20.f), at + Vec3(120.f, 125.f, 700.f), 7.f, [&](const Vec3& p)
				{
					const Vec3 q = p - at;
					const float fold = 5.f * std::sin(std::atan2(q.y, q.x * f + 30.f) * 13.f) * Smooth(330.f, 90.f, q.z);
					float d = sdf::Rod(q, {0.f, 0.f, 30.f}, {f * 6.f, 0.f, 330.f}, 88.f, 62.f) + fold;
					d = sdf::Melt(d, sdf::Egg(q, {f * 4.f, 0.f, 370.f}, {54.f, 78.f, 90.f}), 30.f);
					d = sdf::Melt(d, sdf::Egg(q, {f * 34.f, 0.f, 520.f}, {38.f, 34.f, 48.f}), 16.f);
					for (const float h : {-1.f, 1.f}) { d = sdf::Melt(d, sdf::Rod(q, {f * 4.f, h * 66.f, 430.f}, {f * 22.f, h * 98.f, 540.f}, 27.f, 21.f), 18.f); d = sdf::Melt(d, sdf::Rod(q, {f * 22.f, h * 98.f, 540.f}, {f * 8.f, h * 74.f, 652.f}, 21.f, 24.f), 12.f); d = sdf::Cut(d, sdf::Egg(q, {f * 70.f, h * 13.f, 526.f}, {9.f, 8.f, 5.f}), 4.f); }
					d = sdf::Cut(d, sdf::Block(q, {0.f, 0.f, 205.f}, {130.f, 130.f, 7.f}, 4.f) + 3.f, 8.f);
					return d;
				});
			}
			else { b.Box(Mat::Stone, at + Vec3(0.f, 0.f, 200.f), {58.f, 84.f, 230.f}, {}, false); b.Ball(Mat::Stone, at + Vec3(f * 34.f, 0.f, 520.f), {40.f, 36.f, 50.f}, 9, 7); for (const float h : {-1.f, 1.f}) { b.Tube(Mat::Stone, at + Vec3(0.f, h * 80.f, 420.f), at + Vec3(0.f, h * 82.f, 650.f), 24.f, 24.f, 7, false); } }
		}
		b.Box(Mat::Rock, {0.f, s * 345.f, 6.f}, {150.f, 100.f, 22.f}, {}, false);
	}
	b.Box(Mat::Stone, {0.f, 0.f, 760.f}, {120.f, 460.f, 110.f}, {}, true, ST_NoClimb); b.Box(Mat::Rock, {0.f, 0.f, 884.f}, {150.f, 500.f, 18.f}, {}, true, ST_NoClimb);
	b.Box(Mat::StoneDark, {0.f, 0.f, 660.f}, {104.f, 262.f, 14.f}, {}, false);
	// Chisels fan out over the lintel, and a closed eye looks each way.
	for (int i = -4; i <= 4; ++i) { const float a = 14.f * static_cast<float>(i); b.Tube(Mat::Bronze, {0.f, 40.f * static_cast<float>(i), 900.f}, {0.f, 40.f * static_cast<float>(i) + std::sin(a * kDeg) * 260.f, 900.f + std::cos(a * kDeg) * 260.f}, 11.f, 15.f, 8, false); }
	for (const float f : {-1.f, 1.f})
	{
		b.Ball(Mat::Rock, {f * 118.f, 0.f, 762.f}, {18.f, 150.f, 62.f}, 24, 12);
		std::vector<Builder::Knot> lid; for (int i = 0; i <= 14; ++i) { const float t = -1.f + static_cast<float>(i) / 7.f; lid.push_back({{f * (139.f - 16.f * t * t), 138.f * t, 756.f - 34.f * (1.f - t * t)}, 6.f}); } b.Limb(Mat::StoneDark, lid, 6);
	}
	for (const float s : {-1.f, 1.f}) { for (const float f : {-1.f, 1.f}) { b.Lantern({f * 150.f, s * 210.f, 730.f}, 1.7f); } }
}

/** One leaf of that gate, 2.6 m wide and hung at the origin, reaching along +Y. */
void CrossingLeafPiece(Builder& b)
{
	b.Box(Mat::Bronze, {0.f, 129.f, 322.f}, {14.f, 128.f, 320.f}, {}, true, ST_NoClimb);
	for (const float f : {-1.f, 1.f})
	{
		for (int i = 0; i < 5; ++i) { b.Box(Mat::Gold, {f * 15.f, 129.f, 60.f + 131.f * static_cast<float>(i)}, {3.f, 122.f, 5.f}, {}, false); for (int k = 0; k < 4; ++k) { if (i < 4) { b.Ball(Mat::Gold, {f * 16.f, 32.f + 64.f * static_cast<float>(k), 126.f + 131.f * static_cast<float>(i)}, {7.f, 15.f, 15.f}, 12, 8); } } }
		for (const float y : {8.f, 250.f}) { b.Box(Mat::Gold, {f * 15.f, y, 322.f}, {3.f, 5.f, 316.f}, {}, false); }
		std::vector<Builder::Knot> ring; for (int i = 0; i <= 16; ++i) { const float a = 22.5f * static_cast<float>(i) * kDeg; ring.push_back({{f * 27.f, 214.f + 18.f * std::cos(a), 262.f + 18.f * std::sin(a)}, 3.f}); } b.Limb(Mat::Steel, ring, 7);
	}
	b.Tube(Mat::Steel, {0.f, 0.f, -6.f}, {0.f, 0.f, 650.f}, 17.f, 17.f, 10, false);
}
} // namespace ab
