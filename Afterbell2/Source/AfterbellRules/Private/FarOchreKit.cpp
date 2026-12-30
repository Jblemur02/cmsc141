#include "Carpentry.h"

// The canvas towns of the salt road, and what the wind has left standing round them.
namespace ab
{
using namespace craft;
namespace
{
/** Beds of red sandstone: dark, pale and rust, always at the same heights in one rock. */
Mat Bedded(const Vec3& p)
{
	const float k = p.z / 290.f, f = k - std::floor(k);
	const int bed = static_cast<int>(std::floor(k)) & 3;
	return bed == 1 && f < 0.42f ? Mat::Sand : bed == 3 && f < 0.6f ? Mat::RedEarth : Mat::RedRock;
}
void Rug(Builder& b, const Vec3& at, float hx, float hy, float yaw, Mat m, Mat edge)
{
	const Mat3 q = Mat3::From({0.f, yaw, 0.f});
	b.Box(m, at + Vec3(0.f, 0.f, 1.2f), {hx, hy, 1.2f}, {0.f, yaw, 0.f}, false);
	for (const float s : {-1.f, 1.f}) { b.Box(edge, at + q.Apply({s * (hx - 9.f), 0.f, 2.6f}), {5.f, hy - 6.f, 0.7f}, {0.f, yaw, 0.f}, false); b.Box(edge, at + q.Apply({0.f, s * (hy - 9.f), 2.6f}), {hx - 6.f, 5.f, 0.7f}, {0.f, yaw, 0.f}, false); }
	for (int i = -1; i <= 1; ++i) { b.Box(edge, at + q.Apply({static_cast<float>(i) * hx * 0.52f, 0.f, 2.6f}), {15.f, 15.f, 0.7f}, {0.f, yaw + 45.f, 0.f}, false); }
}
void Guy(Builder& b, const Vec3& from, const Vec3& peg)
{
	Slack(b, from, peg, 5.f, 1.6f);
	b.Tube(Mat::WoodDark, peg + Norm(peg - from) * 6.f - Vec3(0.f, 0.f, 20.f), peg + Vec3(0.f, 0.f, 14.f), 3.f, 3.6f, 6, false);
}
} // namespace

/** A caravan tent, 9 m along Y: black wool with a red band, two poles, a floor of rugs, open on the +X side. */
void TentPiece(Builder& b)
{
	const float hy = 450.f, back = -340.f, front = 330.f, crown = 356.f;
	const Vec3 k0(-10.f, -190.f, crown), k1(-10.f, 190.f, crown);
	// The roof runs from the back wall over two poles to an awning on props.
	const int n = b.fine ? 41 : 9, rows = b.fine ? 29 : 7;
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	for (int j = 0; j < rows; ++j)
	{
		for (int i = 0; i < n; ++i)
		{
			const float u = -1.f + 2.f * static_cast<float>(i) / static_cast<float>(n - 1), v = -1.f + 2.f * static_cast<float>(j) / static_cast<float>(rows - 1);
			const float x = v < 0.f ? Lerp(k0.x, back, -v) : Lerp(k0.x, front, v), y = u * hy * (1.f - 0.07f * (1.f - v * v));
			// Wool hangs between its ropes: high at the poles, low between them, tight at the edge.
			const float edge = v > 0.f ? 206.f : 118.f, ridge = 318.f - 58.f * u * u;
			float z = Lerp(ridge, edge - 26.f * u * u, std::pow(std::fabs(v), 0.82f));
			for (const Vec3& pole : {k0, k1}) { const float d = std::hypot(x - pole.x, y - pole.y); z += 46.f * std::exp(-d / 78.f); }
			if (b.fine) { z += 2.4f * std::sin(23.f * u + 4.f * v) * (1.f - std::fabs(v)) + 1.4f * std::sin(41.f * u); }
			pos.push_back({x, y, z}); uv.push_back({y / 40.f, x / 40.f});
		}
	}
	// Three strips: dark, a red band over the ridge, dark.
	const int cut0 = rows * 3 / 7, cut1 = rows - 1 - rows * 3 / 7;
	for (int k = 0; k < 3; ++k)
	{
		const int from = k == 0 ? 0 : k == 1 ? cut0 : cut1, to = k == 0 ? cut0 : k == 1 ? cut1 : rows - 1;
		std::vector<Vec3> q; std::vector<Vec2> t;
		for (int j = from; j <= to; ++j) { for (int i = 0; i < n; ++i) { q.push_back(pos[static_cast<size_t>(j * n + i)]); t.push_back(uv[static_cast<size_t>(j * n + i)]); } }
		if (to > from) { b.Sheet(k == 1 ? Mat::ClothRed : Mat::Leather, q, t, n, to - from + 1, {0.f, 0.f, 1.f}, true); }
	}
	b.SolidHull({{back, -hy, 110.f}, {back, hy, 110.f}, {front, -hy, 180.f}, {front, hy, 180.f}, {-10.f, -hy, 252.f}, {-10.f, hy, 252.f}, {-10.f, -190.f, 336.f}, {-10.f, 190.f, 336.f}, {back, -hy, 98.f}, {back, hy, 98.f}, {front, -hy, 172.f}, {front, hy, 172.f}}, ST_NoClimb);
	// Walls of the same wool, three sides.
	const auto Wall = [&](const Vec3& p, const Vec3& q, float h0, float h1, Mat m)
	{
		const int c = b.fine ? 40 : 6;
		std::vector<Vec3> g; std::vector<Vec2> t;
		const Vec3 out = Norm(Cross(q - p, {0.f, 0.f, 1.f}));
		for (int j = 0; j < 3; ++j) { for (int i = 0; i <= c; ++i) { const float f = static_cast<float>(i) / static_cast<float>(c), h = Lerp(h0, h1, f); g.push_back(Mix(p, q, f) + out * (b.fine ? 5.f * std::sin(f * 46.f) * (1.f - 0.4f * static_cast<float>(j)) : 0.f) + Vec3(0.f, 0.f, h * static_cast<float>(j) * 0.5f)); t.push_back({f * Dist(p, q) / 40.f, static_cast<float>(j)}); } }
		b.Sheet(m, g, t, c + 1, 3, out, true);
		b.SolidBox((p + q) * 0.5f + Vec3(0.f, 0.f, std::min(h0, h1) * 0.5f), {Dist(p, q) * 0.5f, 7.f, std::min(h0, h1) * 0.5f}, {0.f, DirYaw(q - p), 0.f}, ST_NoClimb);
	};
	Wall({back, -hy, 0.f}, {back, hy, 0.f}, 96.f, 96.f, Mat::Leather);
	Wall({back, -hy, 0.f}, {90.f, -hy + 14.f, 0.f}, 96.f, 246.f, Mat::ClothCream); Wall({back, hy, 0.f}, {90.f, hy - 14.f, 0.f}, 96.f, 246.f, Mat::ClothCream);
	for (const Vec3& p : {k0, k1}) { b.Tube(Mat::DeadBark, {p.x, p.y, -30.f}, {p.x, p.y, crown + 8.f}, 8.f, 6.f, 8, true); b.Ball(Mat::Bronze, {p.x, p.y, crown + 14.f}, {8.f, 8.f, 11.f}, 9, 7); }
	for (const float y : {-420.f, -140.f, 140.f, 420.f}) { b.Tube(Mat::DeadBark, {front - 8.f, y, -20.f}, {front - 4.f, y, 204.f - 22.f * (y * y) / (420.f * 420.f)}, 5.f, 4.f, 7, true); Guy(b, {front, y, 196.f - 22.f * (y * y) / (420.f * 420.f)}, {front + 170.f, y * 1.1f, 0.f}); }
	for (const float s : {-1.f, 1.f}) { Guy(b, {back, s * 300.f, 112.f}, {back - 150.f, s * 340.f, 0.f}); Guy(b, {-10.f, s * hy, 256.f}, {-10.f, s * (hy + 190.f), 0.f}); }
	// Inside: rugs, a low table, cushions, a lamp.
	Rug(b, {-60.f, -170.f, 0.f}, 190.f, 130.f, 4.f, Mat::RobeRed, Mat::ClothCream); Rug(b, {-90.f, 200.f, 0.f}, 170.f, 120.f, -7.f, Mat::ClothBlue, Mat::ClothCream); Rug(b, {210.f, 30.f, 0.4f}, 90.f, 150.f, 2.f, Mat::ClothTeal, Mat::Gold);
	b.Tube(Mat::WoodDark, {-70.f, 0.f, 22.f}, {-70.f, 0.f, 28.f}, 56.f, 56.f, 20, false); b.Tube(Mat::WoodDark, {-70.f, 0.f, 0.f}, {-70.f, 0.f, 24.f}, 12.f, 15.f, 8, false); b.SolidBox({-70.f, 0.f, 14.f}, {42.f, 42.f, 14.f});
	b.Lathe(Mat::Bronze, {-70.f, 0.f, 28.f}, {{9.f, 0.f}, {13.f, 8.f}, {8.f, 18.f}, {4.f, 23.f}, {6.f, 26.f}, {0.2f, 27.f}}, 12);
	for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(40.f + 62.f * static_cast<float>(i)); b.Ball(i % 2 ? Mat::ClothRed : Mat::ClothTeal, Vec3(-70.f, 0.f, 11.f) + d * 118.f, {33.f, 33.f, 12.f}, 12, 7); }
	b.Box(Mat::WoodDark, {-270.f, 60.f, 32.f}, {42.f, 78.f, 32.f}, {}, true); b.Box(Mat::Bronze, {-270.f, 60.f, 50.f}, {43.5f, 79.5f, 4.f}, {}, false);
	b.Lantern({-10.f, 0.f, 306.f}, 1.35f);
	b.Lantern({front - 6.f, -140.f, 178.f}, 0.9f);
}

/** A square of the canvas bazaar, 13 by 12 m: four masts, two striped sails that cross, counters and rugs in their shade. People walk through it. */
void ShadeSailPiece(Builder& b)
{
	Rng r(83u);
	const Vec3 mast[4] = {{-600.f, -540.f, 640.f}, {600.f, -540.f, 470.f}, {-600.f, 540.f, 480.f}, {600.f, 540.f, 660.f}};
	for (const Vec3& m : mast)
	{
		const Vec3 lean = Vec3(m.x, m.y, 0.f) * 0.045f;
		b.Tube(Mat::DeadBark, {m.x, m.y, -60.f}, Vec3(m.x, m.y, m.z + 26.f) + lean, 13.f, 9.f, 9, true, true, ST_Rough);
		b.Ball(Mat::Bronze, Vec3(m.x, m.y, m.z + 34.f) + lean, {11.f, 11.f, 15.f}, 10, 8);
		Guy(b, Vec3(m.x, m.y, m.z) + lean, {m.x * 1.36f, m.y * 1.34f, 0.f});
		Lash(b, Vec3(m.x, m.y, m.z - 8.f) + lean, {0.f, 0.f, 1.f}, 10.f);
	}
	const Vec3 one[4] = {{-615.f, -550.f, 628.f}, {600.f, -550.f, 452.f}, {-600.f, 150.f, 512.f}, {590.f, 170.f, 560.f}}, two[4] = {{-590.f, -120.f, 440.f}, {590.f, -140.f, 500.f}, {-605.f, 550.f, 466.f}, {615.f, 550.f, 646.f}};
	Canvas(b, Mat::ClothCream, one, 74.f, 3u, Mat::ClothRed); Canvas(b, Mat::Sail, two, 62.f, 8u, Mat::ClothTeal);
	for (const auto& p : {one, two}) { b.SolidHull({p[0], p[1], p[2], p[3], p[0] - Vec3(0.f, 0.f, 30.f), p[1] - Vec3(0.f, 0.f, 30.f), p[2] - Vec3(0.f, 0.f, 30.f), p[3] - Vec3(0.f, 0.f, 30.f)}, ST_NoClimb); }
	for (const float x : {-600.f, 600.f}) { b.Tube(Mat::DeadBark, {x, 5.f, -40.f}, {x, 5.f, x < 0.f ? 476.f : 530.f}, 10.f, 8.f, 8, true, true, ST_Rough); }
	// A line of lamps under the seam.
	Slack(b, {-600.f, 5.f, 440.f}, {600.f, 5.f, 480.f}, 60.f, 1.6f);
	for (int i = 0; i < 5; ++i) { const float t = (static_cast<float>(i) + 0.5f) / 5.f; b.Lantern({Lerp(-600.f, 600.f, t), 5.f, Lerp(440.f, 480.f, t) - 240.f * t * (1.f - t)}, i == 2 ? 1.3f : 0.95f); }
	// Two long counters leave a street 5 m wide between them.
	const Mat goods[6] = {Mat::ClothRed, Mat::Gold, Mat::RedEarth, Mat::Leaf, Mat::Salt, Mat::ClothBlue};
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::WoodDark, {0.f, s * 352.f, 74.f}, {330.f, 44.f, 5.f}, {}, false); b.SolidBox({0.f, s * 352.f, 40.f}, {330.f, 44.f, 40.f});
		b.Box(s > 0.f ? Mat::RobeRed : Mat::ClothBlue, {0.f, s * 306.f, 40.f}, {328.f, 2.f, 36.f}, {}, false);
		for (const float x : {-310.f, 310.f}) { b.Box(Mat::WoodDark, {x, s * 352.f, 35.f}, {7.f, 36.f, 35.f}, {}, false); }
		// Bowls heaped with spice and salt.
		for (int i = 0; i < 8; ++i)
		{
			const Vec3 at(-280.f + 80.f * static_cast<float>(i), s * (342.f + 9.f * static_cast<float>(i % 2)), 79.f);
			b.Lathe(Mat::Bronze, at, {{11.f, 0.f}, {24.f, 9.f}, {28.f, 15.f}, {25.f, 15.f}}, b.fine ? 18 : 8);
			b.Lathe(goods[(i + (s > 0.f ? 2 : 0)) % 6], at + Vec3(0.f, 0.f, 12.f), {{25.f, 0.f}, {15.f, 12.f}, {5.f, 21.f}, {0.2f, 23.f}}, b.fine ? 18 : 8);
		}
		for (int i = 0; i < 4; ++i) { const float x = -230.f + 150.f * static_cast<float>(i); b.Lathe(Mat::ClothGrey, {x, s * 456.f, 0.f}, {{30.f, 0.f}, {38.f, 16.f}, {35.f, 48.f}, {24.f, 62.f}, {28.f, 70.f}, {0.2f, 64.f}}, b.fine ? 20 : 8); b.SolidBox({x, s * 456.f, 32.f}, {29.f, 29.f, 32.f}); }
	}
	Rug(b, {-420.f, 0.f, 0.f}, 110.f, 150.f, 12.f, Mat::RobeRed, Mat::Gold); Rug(b, {470.f, 60.f, 0.f}, 100.f, 140.f, -9.f, Mat::ClothTeal, Mat::ClothCream);
	// Cloth for sale over a rail.
	Timber(b, {-480.f, 470.f, 176.f}, {-480.f, 230.f, 176.f}, 4.f); for (const float y : {470.f, 230.f}) { b.Tube(Mat::DeadBark, {-480.f, y, -20.f}, {-480.f, y, 184.f}, 5.f, 5.f, 7, true); }
	for (int i = 0; i < 3; ++i) { const Vec3 at(-484.f, 270.f + 78.f * static_cast<float>(i), 181.f); if (b.fine) { b.FineCloth(goods[(i * 5) % 6], {at, at + Vec3(-7.f, 0.f, -70.f), at + Vec3(-4.f, 0.f, -128.f + 9.f * static_cast<float>(i))}, {0.f, 1.f, 0.f}, 62.f); } else { b.Quad(goods[(i * 5) % 6], at + Vec3(0.f, -31.f, 0.f), at + Vec3(0.f, 31.f, 0.f), at + Vec3(-4.f, 31.f, -120.f), at + Vec3(-4.f, -31.f, -120.f), {-1.f, 0.f, 0.f}); } }
}

/** A flag mast of the salt road, 15 m: a cairn, a pole with climbing pegs, a crow's rail and a bronze vane. The flag itself flies as a model of its own. */
void WindMastPiece(Builder& b)
{
	Rng r(97u);
	b.SolidHull({{-210.f, -210.f, -kFoot}, {210.f, -210.f, -kFoot}, {210.f, 210.f, -kFoot}, {-210.f, 210.f, -kFoot}, {-170.f, -170.f, 60.f}, {170.f, -170.f, 60.f}, {170.f, 170.f, 60.f}, {-170.f, 170.f, 60.f}, {-80.f, -80.f, 150.f}, {80.f, -80.f, 150.f}, {80.f, 80.f, 150.f}, {-80.f, 80.f, 150.f}}, ST_Rough);
	if (b.fine) { for (int i = 0; i < 46; ++i) { const float t = std::sqrt(r.R(0.f, 1.f)), a = r.R(0.f, 360.f), z = Lerp(146.f, -20.f, t); b.Boulder(i % 4 ? Mat::RedRock : Mat::Rock, YawDir(a) * (t * 205.f) + Vec3(0.f, 0.f, z), {r.R(34.f, 60.f), r.R(30.f, 50.f), r.R(18.f, 32.f)}, static_cast<uint32_t>(i) + 5u, 14, 9); } b.Boulder(Mat::RedRock, {0.f, 0.f, 20.f}, {190.f, 190.f, 128.f}, 3u, 24, 14); }
	else { b.Lathe(Mat::RedRock, {0.f, 0.f, -60.f}, {{230.f, 0.f}, {200.f, 90.f}, {120.f, 180.f}, {40.f, 214.f}, {0.2f, 218.f}}, 9); }
	b.Tube(Mat::DeadBark, {0.f, 0.f, 60.f}, {0.f, 0.f, 1500.f}, 19.f, 11.f, 12, false);
	b.SolidBox({0.f, 0.f, 780.f}, {24.f, 24.f, 660.f}, {}, ST_Rough);
	for (int i = 0; i < 24; ++i) { const Vec3 d = YawDir(i % 2 ? 40.f : 220.f); const float z = 210.f + 48.f * static_cast<float>(i); b.Tube(Mat::WoodDark, Vec3(0.f, 0.f, z) + d * 12.f, Vec3(0.f, 0.f, z + 3.f) + d * 52.f, 3.4f, 2.8f, 6, false); }
	// Painted rings tell the masts apart from far off: three broad bands of white.
	for (const float z : {620.f, 900.f, 1180.f}) { b.Tube(Mat::ClothCream, {0.f, 0.f, z}, {0.f, 0.f, z + 90.f}, 17.6f - z * 0.0035f, 17.2f - z * 0.0035f, 14, false); }
	// The perch.
	b.Tube(Mat::WoodDark, {0.f, 0.f, 1380.f}, {0.f, 0.f, 1392.f}, 88.f, 88.f, b.fine ? 24 : 10, false); b.SolidBox({0.f, 0.f, 1386.f}, {76.f, 76.f, 7.f}, {}, ST_Rough);
	for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(60.f * static_cast<float>(i)); Timber(b, Vec3(0.f, 0.f, 1290.f) + d * 14.f, Vec3(0.f, 0.f, 1378.f) + d * 74.f, 5.f); }
	for (const float s : {-1.f, 1.f}) { Guy(b, {0.f, 0.f, 1290.f}, {s * 520.f, 400.f, 0.f}); Guy(b, {0.f, 0.f, 1290.f}, {s * 420.f, -520.f, 0.f}); }
	b.Ball(Mat::Gold, {0.f, 0.f, 1512.f}, {19.f, 19.f, 24.f}, 14, 10);
	b.Lantern({44.f, 60.f, 1372.f}, 1.5f);
}

/** The flag: nine metres of red wool that streams along +X from a mast at the origin, on a yard that turns with the wind. */
void WindFlagPiece(Builder& b)
{
	b.Tube(Mat::Bronze, {0.f, 0.f, -20.f}, {0.f, 0.f, 20.f}, 24.f, 24.f, 12, false);
	b.Tube(Mat::DeadBark, {-90.f, 0.f, 0.f}, {250.f, 0.f, 0.f}, 7.f, 5.f, 8, false); b.Ball(Mat::Bronze, {-96.f, 0.f, 0.f}, {15.f, 15.f, 15.f}, 10, 8);
	const int n = b.fine ? 60 : 12;
	for (int band = 0; band < 3; ++band)
	{
		std::vector<Vec3> g; std::vector<Vec2> t;
		const int rows = b.fine ? 7 : 2;
		for (int j = 0; j < rows; ++j)
		{
			for (int i = 0; i <= n; ++i)
			{
				const float u = static_cast<float>(i) / static_cast<float>(n), v = (static_cast<float>(band) + static_cast<float>(j) / static_cast<float>(rows - 1)) / 3.f;
				const float wave = std::sin(u * 11.f + v * 0.9f) * (18.f + 60.f * u) * Smooth(0.f, 0.15f, u), tail = band == 1 ? 1.f : 1.f - 0.f * u;
				g.push_back({30.f + 860.f * u * tail - 60.f * (v > 0.5f ? 1.f - v : v) * u, wave, -10.f - 170.f * v * (1.f - 0.45f * u) - 60.f * u - 9.f * std::sin(u * 7.f)});
				t.push_back({u * 20.f, v * 4.f});
			}
		}
		b.Sheet(band == 1 ? Mat::ClothCream : Mat::ClothRed, g, t, n + 1, rows, {0.f, 1.f, 0.f}, true);
	}
}

/** A natural arch with 24 m between its feet along Y and 28 m of air under the crown. Its beds run level through both legs. */
void RockArchPiece(Builder& b)
{
	// Heavy shoulders: the outside of a leg stays steep enough to climb until it is flat enough to stand on.
	const std::vector<Core> line = {
		{{40.f, -2120.f, -1500.f}, 760.f, 980.f}, {{10.f, -2060.f, 0.f}, 640.f, 860.f}, {{-30.f, -1900.f, 1000.f}, 500.f, 640.f}, {{-40.f, -1620.f, 1900.f}, 460.f, 600.f}, {{0.f, -1360.f, 2540.f}, 440.f, 660.f},
		{{40.f, -520.f, 3060.f}, 380.f, 300.f}, {{50.f, 140.f, 3170.f}, 370.f, 260.f}, {{30.f, 780.f, 3010.f}, 390.f, 310.f}, {{0.f, 1370.f, 2540.f}, 440.f, 600.f}, {{-20.f, 1700.f, 1880.f}, 500.f, 500.f}, {{0.f, 1960.f, 1000.f}, 590.f, 660.f}, {{40.f, 2100.f, 0.f}, 760.f, 900.f}, {{60.f, 2160.f, -1500.f}, 900.f, 1000.f}};
	Crag(b, line, {1.f, 0.f, 0.f}, 175.f, 401u, Bedded, 66.f);
	CragSolid(b, line, {1.f, 0.f, 0.f}, ST_Rough);
}

/** A stack of beds with a hard cap, 14 m tall and thin at the waist. */
void HoodooPiece(Builder& b)
{
	const std::vector<Core> line = {{{0.f, 0.f, -kFoot}, 330.f, 360.f}, {{0.f, 0.f, 60.f}, 270.f, 290.f}, {{14.f, -8.f, 420.f}, 170.f, 190.f}, {{26.f, -20.f, 700.f}, 200.f, 180.f}, {{22.f, -16.f, 900.f}, 128.f, 120.f}, {{10.f, -6.f, 1060.f}, 112.f, 108.f}, {{4.f, 0.f, 1130.f}, 250.f, 260.f}, {{0.f, 6.f, 1330.f}, 296.f, 304.f}, {{0.f, 6.f, 1430.f}, 256.f, 264.f}}; // level on top, for whoever lands there in a hurry
	Crag(b, line, {1.f, 0.f, 0.f}, 66.f, 77u, Bedded, 27.f);
	const size_t before = b.solids.size();
	CragSolid(b, line, {1.f, 0.f, 0.f}, ST_Rough);
	// The wind has polished the waist and the sides of the cap. Whoever wants the top comes by its rim, from above or from beside it.
	for (size_t i = 3; i < 7; ++i) { b.solids[before + i].tags = ST_NoClimb; }
}

/** Raked salt: three cones as tall as a rider, cut blocks and the rake that made them. */
void SaltHeapPiece(Builder& b)
{
	Rng r(61u);
	const Vec3 at[3] = {{0.f, 0.f, 0.f}, {250.f, 190.f, 0.f}, {-60.f, 330.f, 0.f}};
	const float size[3] = {1.f, 0.72f, 0.56f};
	for (int i = 0; i < 3; ++i)
	{
		const float s = size[i];
		if (b.fine)
		{
			std::vector<Vec3> g;
			const int cols = 48, rows = 18;
			for (int j = 0; j <= rows; ++j) { for (int c = 0; c <= cols; ++c) { const float v = static_cast<float>(j) / rows, a = 360.f / cols * static_cast<float>(c % cols), rad = s * 215.f * (1.f - std::pow(v, 1.15f)) * (1.f + 0.05f * std::sin(a * kDeg * 9.f + v * 5.f)); g.push_back(at[i] + YawDir(a) * rad + Vec3(0.f, 0.f, s * 236.f * v - 16.f + 7.f * (Hash2(c % cols, j, 5u) - 0.5f) * (1.f - v))); } }
			b.Smoothed(Mat::Salt, g, cols + 1, rows + 1, at[i] + Vec3(0.f, 0.f, -60.f));
			for (int k = 0; k < 30; ++k) { const float a = r.R(0.f, 360.f), d = s * r.R(190.f, 260.f); b.Ball(Mat::Salt, at[i] + YawDir(a) * d + Vec3(0.f, 0.f, 2.f), {r.R(5.f, 13.f), r.R(5.f, 11.f), r.R(4.f, 8.f)}, 7, 5); }
		}
		else { b.Lathe(Mat::Salt, at[i] - Vec3(0.f, 0.f, 16.f), {{215.f * s, 0.f}, {120.f * s, 105.f * s}, {44.f * s, 190.f * s}, {0.2f, 236.f * s}}, 10); }
		std::vector<Vec3> pts;
		for (int k = 0; k < 8; ++k) { pts.push_back(at[i] + YawDir(45.f * static_cast<float>(k)) * (200.f * s) - Vec3(0.f, 0.f, 40.f)); pts.push_back(at[i] + YawDir(45.f * static_cast<float>(k)) * (60.f * s) + Vec3(0.f, 0.f, 165.f * s)); }
		pts.push_back(at[i] + Vec3(0.f, 0.f, 205.f * s));
		b.SolidHull(pts, ST_NoClimb);
	}
	for (int i = 0; i < 9; ++i) { const int lay = i < 5 ? 0 : i < 8 ? 1 : 2; b.Box(Mat::Salt, {-250.f + 6.f * static_cast<float>(lay), -190.f + 62.f * static_cast<float>(i < 5 ? i : i < 8 ? i - 5 : 0) + 31.f * static_cast<float>(lay), 20.f + 39.f * static_cast<float>(lay)}, {29.f, 29.f, 19.f}, {0.f, r.R(-5.f, 5.f), 0.f}, false); }
	b.SolidBox({-250.f, -66.f, 38.f}, {32.f, 156.f, 42.f});
	b.Tube(Mat::DeadBark, {120.f, -190.f, 4.f}, {30.f, -86.f, 190.f}, 3.2f, 3.2f, 7, false); Timber(b, {80.f, -230.f, 6.f}, {160.f, -156.f, 6.f}, 4.f, Mat::DeadBark);
}

/** A desert well: a stone ring, a trough, and a sweep with its counterweight of clay. The arm is 8 m and shows over a wall. */
void WellSweepPiece(Builder& b)
{
	Rng r(43u);
	const int stones = 16;
	for (int j = 0; j < 3; ++j) { for (int i = 0; i < stones; ++i) { const float a = 360.f / stones * (static_cast<float>(i) + 0.5f * static_cast<float>(j)); if (b.fine) { b.Bevel(j == 1 ? Mat::Sand : Mat::RedRock, YawDir(a) * 118.f + Vec3(0.f, 0.f, 12.f + 29.f * static_cast<float>(j)), {24.f, 24.f, 14.5f}, {0.f, a + r.R(-2.f, 2.f), 0.f}, 4.f); } } }
	if (!b.fine) { b.Tube(Mat::RedRock, {0.f, 0.f, -40.f}, {0.f, 0.f, 84.f}, 142.f, 142.f, 14, false); }
	b.Tube(Mat::Ink, {0.f, 0.f, 84.f}, {0.f, 0.f, 85.5f}, 95.f, 95.f, 20, false); b.Tube(Mat::RedRock, {0.f, 0.f, -kFoot}, {0.f, 0.f, 20.f}, 140.f, 140.f, 16, false);
	std::vector<Vec3> ring; for (int k = 0; k < 8; ++k) { ring.push_back(YawDir(22.5f + 45.f * static_cast<float>(k)) * 148.f - Vec3(0.f, 0.f, 60.f)); ring.push_back(YawDir(22.5f + 45.f * static_cast<float>(k)) * 148.f + Vec3(0.f, 0.f, 85.f)); } b.SolidHull(ring, ST_Rough);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::DeadBark, {-250.f, s * 42.f, -80.f}, {-250.f, s * 30.f, 344.f}, 15.f, 12.f, 9, true, true, ST_Rough); }
	b.Tube(Mat::DeadBark, {-250.f, -56.f, 320.f}, {-250.f, 56.f, 320.f}, 7.f, 7.f, 8, false);
	const Vec3 tip(30.f, 0.f, 560.f), tail(-520.f, 0.f, 90.f);
	b.Tube(Mat::DeadBark, tail, tip, 13.f, 7.f, 9, false); b.Boulder(Mat::Mud, tail + Vec3(-6.f, 0.f, 0.f), {52.f, 48.f, 58.f}, 9u, b.fine ? 24 : 9, b.fine ? 16 : 6);
	b.SolidHull({tail + Vec3(-40.f, -40.f, -40.f), tail + Vec3(-40.f, 40.f, -40.f), tail + Vec3(40.f, -40.f, -40.f), tail + Vec3(40.f, 40.f, -40.f), tail + Vec3(0.f, 0.f, 55.f)});
	b.Tube(Mat::Rope, tip, {24.f, 0.f, 150.f}, 1.8f, 1.8f, 5, false); b.Lathe(Mat::WoodDark, {24.f, 0.f, 112.f}, {{17.f, 0.f}, {23.f, 34.f}, {21.f, 34.f}, {15.f, 4.f}}, 12);
	// The trough, and what is spilled from it.
	b.Box(Mat::RedRock, {60.f, 300.f, 26.f}, {170.f, 46.f, 30.f}, {}, true); b.Box(Mat::Water, {60.f, 300.f, 57.f}, {156.f, 33.f, 1.2f}, {}, false);
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::RedRock, {60.f, 300.f + s * 40.f, 62.f}, {170.f, 7.f, 8.f}, {}, false); b.Box(Mat::RedRock, {60.f + s * 163.f, 300.f, 62.f}, {7.f, 46.f, 8.f}, {}, false); }
	b.Tube(Mat::Mud, {60.f, 372.f, -6.f}, {60.f, 372.f, 1.f}, 120.f, 112.f, 18, false);
}
/** A date palm, 9 m: a ringed trunk that leans a little, sixteen fronds, and the fruit under them. */
void PalmPiece(Builder& b)
{
	Rng r(277u);
	const Vec3 head(96.f, 10.f, 820.f);
	const auto Stem = [&](float t) { return Vec3(head.x * t * t, head.y * std::sin(t * 3.f), Lerp(-70.f, head.z, t)); };
	b.SolidHull({{-24.f, -24.f, -70.f}, {-24.f, 24.f, -70.f}, {24.f, -24.f, -70.f}, {24.f, 24.f, -70.f}, {4.f, -20.f, 420.f}, {4.f, 20.f, 420.f}, {46.f, -20.f, 420.f}, {46.f, 20.f, 420.f}}, ST_Rough);
	b.SolidHull({{4.f, -20.f, 420.f}, {4.f, 20.f, 420.f}, {46.f, -20.f, 420.f}, {46.f, 20.f, 420.f}, {76.f, -16.f, 820.f}, {76.f, 24.f, 820.f}, {116.f, -16.f, 820.f}, {116.f, 24.f, 820.f}}, ST_Rough);
	const int rings = b.fine ? 34 : 5;
	for (int i = 0; i < rings; ++i) { const float t = static_cast<float>(i) / static_cast<float>(rings), u = static_cast<float>(i + 1) / static_cast<float>(rings); b.Tube(i % 2 && b.fine ? Mat::DeadBark : Mat::Bark, Stem(t), Stem(u), Lerp(27.f, 16.f, t), Lerp(27.f, 16.f, u) + (b.fine ? 5.f : 0.f), b.fine ? 13 : 7, false); }
	const int fronds = b.fine ? 19 : 11;
	for (int i = 0; i < fronds; ++i)
	{
		const float a = 137.5f * static_cast<float>(i), rise = r.R(0.15f, 1.15f), len = r.R(300.f, 390.f);
		const Vec3 d = YawDir(a), s = YawRight(a);
		const auto On = [&](float q) { return head + d * (len * q * (1.f - 0.12f * q)) + Vec3(0.f, 0.f, len * (rise * q - (0.62f + 0.55f * rise) * q * q)); };
		const int legs = b.fine ? 6 : 3;
		for (int k = 0; k < legs; ++k)
		{
			const float q = static_cast<float>(k) / static_cast<float>(legs), u = static_cast<float>(k + 1) / static_cast<float>(legs);
			const Vec3 p = On(q), e = On(u);
			b.Tube(Mat::Grass, p, e, Lerp(4.f, 0.8f, q), Lerp(4.f, 0.8f, u), b.fine ? 5 : 3, false);
			if (!b.fine) { for (const float side : {-1.f, 1.f}) { const Vec3 w = s * (side * 54.f * (1.f - 0.6f * q)) - Vec3(0.f, 0.f, 26.f), n = Vec3(0.f, 0.f, 1.f) + s * (side * 0.4f); b.Quad(Mat::Grass, p, e, e + w * 0.8f, p + w, n); b.Quad(Mat::Grass, p, e, e + w * 0.8f, p + w, -n); } continue; }
			// Single blades, so that light falls through the crown.
			for (int m = 0; m < 9; ++m)
			{
				const float v = (static_cast<float>(m) + 0.5f) / 9.f, along = q + v / static_cast<float>(legs), blade = 78.f * std::sin(Clamp(0.25f + along, 0.f, 1.f) * 2.4f) + 14.f;
				const Vec3 root = Mix(p, e, v), dir = Norm(e - p);
				for (const float side : {-1.f, 1.f}) { const Vec3 tip = root + (s * side + dir * 0.75f - Vec3(0.f, 0.f, 0.35f + r.R(0.f, 0.3f))) * blade, n = Vec3(0.f, 0.f, 1.f) + s * (side * 0.35f); b.Tri(Mat::Grass, root - dir * 3.4f, root + dir * 3.4f, tip, n); b.Tri(Mat::Grass, root - dir * 3.4f, root + dir * 3.4f, tip, -n); }
			}
		}
	}
	for (int i = 0; i < (b.fine ? 5 : 2); ++i) { const Vec3 d = YawDir(72.f * static_cast<float>(i) + 20.f), at = head + d * 46.f - Vec3(0.f, 0.f, 62.f); b.Tube(Mat::Rope, head, at + Vec3(0.f, 0.f, 30.f), 2.6f, 2.f, 5, false); if (b.fine) { for (int k = 0; k < 26; ++k) { b.Boulder(Mat::Bronze, at + Vec3(r.R(-16.f, 16.f), r.R(-16.f, 16.f), r.R(-40.f, 30.f)), {4.6f, 4.6f, 6.4f}, static_cast<uint32_t>(k), 7, 5); } } else { b.Boulder(Mat::Bronze, at, {17.f, 17.f, 38.f}, 3u, 6, 4); } }
}
} // namespace ab
