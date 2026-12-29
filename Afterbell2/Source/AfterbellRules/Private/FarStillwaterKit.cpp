#include "FarKit.h"

// Stillwater Reach: the terminal where nobody is called any more, the archives that kept the lists, and the boats folded out of them.
namespace ab
{
using namespace farkit;
namespace
{
using B = Builder;

/** A folded boat: two sheer sides that meet at pointed ends, and the peak of the fold in the middle. Length along X. */
void FoldedBoat(B& b, Mat m, const Vec3& at, float half, float yaw, float list)
{
	const Mat3 q = Mat3::From({0.f, yaw, list});
	const auto P = [&](float x, float y, float z) { return at + q.Apply({x * half, y * half, z * half}); };
	const Vec3 up = q.Apply({0.f, 0.f, 1.f});
	for (const float s : {-1.f, 1.f})
	{
		const Vec3 out = q.Apply({0.f, s, 0.35f});
		// Outer side, the inner fold, and the flat of the hold.
		b.Quad(m, P(-0.52f, s * 0.13f, 0.f), P(0.52f, s * 0.13f, 0.f), P(0.62f, s * 0.36f, 0.34f), P(-0.62f, s * 0.36f, 0.34f), out);
		b.Tri(m, P(0.52f, s * 0.13f, 0.f), P(1.f, 0.f, 0.46f), P(0.62f, s * 0.36f, 0.34f), out + q.Apply({0.6f, 0.f, 0.f})); b.Tri(m, P(-0.52f, s * 0.13f, 0.f), P(-1.f, 0.f, 0.46f), P(-0.62f, s * 0.36f, 0.34f), out - q.Apply({0.6f, 0.f, 0.f}));
		b.Quad(m, P(-0.62f, s * 0.36f, 0.34f), P(0.62f, s * 0.36f, 0.34f), P(0.44f, s * 0.12f, 0.12f), P(-0.44f, s * 0.12f, 0.12f), up - q.Apply({0.f, s, 0.f}));
		b.Tri(m, P(0.62f, s * 0.36f, 0.34f), P(1.f, 0.f, 0.46f), P(0.44f, s * 0.12f, 0.12f), up); b.Tri(m, P(-0.62f, s * 0.36f, 0.34f), P(-1.f, 0.f, 0.46f), P(-0.44f, s * 0.12f, 0.12f), up);
		b.Tri(m, P(-0.40f, s * 0.02f, 0.10f), P(0.40f, s * 0.02f, 0.10f), P(0.f, s * 0.02f, 0.62f), out); b.Tri(m, P(-0.40f, s * 0.015f, 0.10f), P(0.40f, s * 0.015f, 0.10f), P(0.f, s * 0.015f, 0.62f), -out);
	}
	b.Quad(m, P(-0.44f, -0.12f, 0.12f), P(0.44f, -0.12f, 0.12f), P(0.44f, 0.12f, 0.12f), P(-0.44f, 0.12f, 0.12f), up);
	b.Quad(m, P(-0.52f, -0.13f, 0.f), P(0.52f, -0.13f, 0.f), P(0.52f, 0.13f, 0.f), P(-0.52f, 0.13f, 0.f), -up);
}
/** A written page: ivory with lines of ink, flat against `out`. */
void Page(B& b, Rng& r, const Vec3& c, const Vec3& out, float w, float h, float lean)
{
	const float yaw = DirYaw(out); const Vec3 side(-out.y, out.x, 0.f);
	b.Box(Mat::Ivory, c, {0.5f, w, h}, {0.f, yaw, lean}, false);
	if (!b.fine) { return; }
	for (int i = 0; i < 4; ++i) { b.Bevel(Mat::Ink, c + out * 0.7f + side * (w * (0.6f - 0.4f * F(i))) + Vec3(0.f, 0.f, r.R(-0.1f, 0.1f) * h), {0.2f, 0.7f, h * r.R(0.4f, 0.72f)}, {0.f, yaw, lean}, 0.05f); }
}
/** Shelves behind an open bay: rows of rolled lists. Faces `out`. */
void Shelves(B& b, Rng& r, const Vec3& foot, const Vec3& out, float half, float tall, int rows)
{
	const Vec3 side(-out.y, out.x, 0.f); const float yaw = DirYaw(out);
	for (int j = 0; j <= rows; ++j) { b.Box(Mat::WoodDark, foot + Vec3(0.f, 0.f, tall * F(j) / F(rows)), {22.f, half, 3.f}, {0.f, yaw, 0.f}, false); }
	for (const float s : {-1.f, 0.f, 1.f}) { b.Box(Mat::WoodDark, foot + side * (s * half) + Vec3(0.f, 0.f, tall * 0.5f), {22.f, 3.f, tall * 0.5f}, {0.f, yaw, 0.f}, false); }
	const float step = b.fine ? 9.f : 40.f, rad = b.fine ? 4.2f : 15.f;
	for (int j = 0; j < rows; ++j) { for (float x = -half + 10.f; x < half - 8.f; x += step) { if (r.P(0.16f)) { continue; } const Vec3 c = foot + side * x + Vec3(0.f, 0.f, tall * F(j) / F(rows) + 3.f + rad); b.Tube(r.P(0.78f) ? Mat::Ivory : r.P(0.5f) ? Mat::ClothBlue : Mat::ClothRed, c - out * 16.f, c + out * r.R(12.f, 21.f), rad, rad, b.fine ? 8 : 4); } }
}
} // namespace

/** The return ferry's hall, 44 m by 19 m. Open at the sides, benches in rows, a board of names that stopped turning, and a clock without hands. */
void TerminalPiece(B& b)
{
	Rng r(545u);
	constexpr float kX = 960.f, kY = 2200.f, kTop = 90.f;
	b.Box(Mat::Stone, {0.f, 0.f, (kTop - kDeep) * 0.5f}, {kX, kY, (kTop + kDeep) * 0.5f}, {}, true, ST_Rough);
	b.Box(Mat::WoodDark, {0.f, 0.f, kTop + 1.f}, {kX - 60.f, kY - 60.f, 2.f}, {}, false);
	for (const float s : {-1.f, 1.f})
	{
		for (int i = 0; i < 2; ++i) { b.Box(Mat::Stone, {s * (kX + 34.f + 34.f * F(i)), 0.f, 60.f - 30.f * F(i) - 200.f}, {20.f, kY - 200.f, 200.f}, {}, false); }
		b.SolidHull({{s * kX, -kY + 200.f, kTop}, {s * kX, kY - 200.f, kTop}, {s * (kX + 118.f), -kY + 200.f, 0.f}, {s * (kX + 118.f), kY - 200.f, 0.f}, {s * kX, -kY + 200.f, -300.f}, {s * kX, kY - 200.f, -300.f}, {s * (kX + 118.f), -kY + 200.f, -300.f}, {s * (kX + 118.f), kY - 200.f, -300.f}});
		for (int i = 0; i <= 8; ++i)
		{
			const float y = Lerp(-kY + 130.f, kY - 130.f, F(i) / 8.f);
			b.Tube(Mat::WoodRed, {s * 760.f, y, kTop}, {s * 760.f, y, 640.f}, 27.f, 24.f, b.fine ? 20 : 8, true); b.Tube(Mat::Stone, {s * 760.f, y, kTop}, {s * 760.f, y, kTop + 26.f}, 42.f, 36.f, b.fine ? 20 : 8);
			Beam(b, {s * 760.f, y, 520.f}, {s * 940.f, y, 640.f}, 9.f);
			if (i < 8) { const float m = y + (kY - 130.f) / 8.f; if (i % 2 == 0) { b.Lantern({s * 800.f, m, 610.f}, 1.7f); } b.Box(Mat::PaperDim, {s * 756.f, m, 566.f}, {4.f, 210.f, 44.f}, {}, false); for (int k = -3; k <= 3; ++k) { b.Box(Mat::WoodDark, {s * 760.f, m + 60.f * F(k), 566.f}, {5.f, 3.f, 46.f}, {}, false); } }
		}
		b.Box(Mat::WoodDark, {s * 760.f, 0.f, 620.f}, {16.f, kY - 100.f, 14.f}, {}, false); b.Box(Mat::WoodDark, {s * 760.f, 0.f, 514.f}, {12.f, kY - 100.f, 9.f}, {}, false);
	}
	// Two low outer roofs and the long main roof above, with a lit gap between.
	b.Box(Mat::WoodDark, {0.f, 0.f, 648.f}, {900.f, kY - 40.f, 14.f}, {}, true, ST_Rough);
	kit::Skirt(b, 700.f, kY - 260.f, 800.f, 400.f, 170.f);
	b.Box(Mat::Plaster, {0.f, 0.f, 760.f}, {700.f, kY - 260.f, 100.f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::PaperDim, {s * 702.f, 0.f, 826.f}, {3.f, kY - 280.f, 27.f}, {}, false); for (int i = 0; i <= 32; ++i) { b.Box(Mat::WoodDark, {s * 706.f, Lerp(-kY + 280.f, kY - 280.f, F(i) / 32.f), 826.f}, {5.f, i % 4 ? 3.f : 9.f, 30.f}, {}, false); } }
	{
		// The roof's ridge runs along Y, so its solids and slopes are laid by hand.
		const float eave = 866.f, rise = 420.f, half = kY - 60.f;
		Lean(b, {900.f, 0.f, eave}, {1.f, 0.f, 0.f}, half, 900.f, rise); Lean(b, {-900.f, 0.f, eave}, {-1.f, 0.f, 0.f}, half, 900.f, rise);
		for (const float s : {-1.f, 1.f})
		{
			b.Tri(Mat::Plaster, {-760.f, s * (half - 120.f), eave + 4.f}, {760.f, s * (half - 120.f), eave + 4.f}, {0.f, s * (half - 120.f), eave + rise - 50.f}, {0.f, s, 0.f});
			for (const float t : {-1.f, 1.f}) { Beam(b, {t * 900.f, s * half, eave}, {0.f, s * half, eave + rise + 10.f}, 17.f); Beam(b, {0.f, s * half, eave + rise}, {t * -90.f, s * half, eave + rise + 120.f}, 11.f); }
			// The clock: a white dial, twelve marks, no hands.
			b.Tube(Mat::Porcelain, {0.f, s * (half - 118.f), eave + 170.f}, {0.f, s * (half - 96.f), eave + 170.f}, 130.f, 130.f, b.fine ? 48 : 16); b.Tube(Mat::Bronze, {0.f, s * (half - 118.f), eave + 170.f}, {0.f, s * (half - 92.f), eave + 170.f}, 142.f, 142.f, b.fine ? 48 : 16, false, false);
			for (int i = 0; i < 12; ++i) { const float a = 30.f * F(i) * kDeg; b.Box(Mat::Ink, {std::sin(a) * 104.f, s * (half - 95.f), eave + 170.f + std::cos(a) * 104.f}, {i % 3 ? 3.f : 6.f, 2.f, i % 3 ? 10.f : 16.f}, {30.f * F(i), 0.f, 0.f}, false); }
			b.Tube(Mat::Bronze, {0.f, s * (half - 96.f), eave + 170.f}, {0.f, s * (half - 88.f), eave + 170.f}, 11.f, 9.f, 12);
		}
		b.Box(Mat::RoofRidge, {0.f, 0.f, eave + rise + 12.f}, {15.f, half + 20.f, 18.f}, {}, false);
		for (int i = 0; i < 4; ++i) { b.Lathe(Mat::Bronze, {0.f, -1500.f + 1000.f * F(i), eave + rise + 26.f}, {{26.f, 0.f}, {16.f, 24.f}, {22.f, 46.f}, {4.f, 84.f}, {0.1f, 130.f}}, b.fine ? 20 : 6); }
	}
	// The board of departures down the middle, the ticket boxes, and benches either side.
	for (const float y : {-520.f, 0.f, 520.f}) { b.Box(Mat::WoodDark, {0.f, y, 300.f}, {12.f, 12.f, 212.f}); }
	b.Box(Mat::WoodDark, {0.f, 0.f, 440.f}, {10.f, 540.f, 96.f}, {}, false); b.SolidBox({0.f, 0.f, 440.f}, {12.f, 540.f, 98.f});
	for (const float s : {-1.f, 1.f}) { for (int j = 0; j < 5; ++j) { for (int i = 0; i < 24; ++i) { if (r.P(0.22f)) { continue; } b.Box(r.P(0.9f) ? Mat::Ink : Mat::ClothBlue, {s * 11.f, -500.f + 43.5f * F(i), 516.f - 38.f * F(j)}, {1.6f, 19.f, 15.f}, {0.f, 0.f, 0.f}, false); if (b.fine) { b.Bevel(Mat::Ivory, {s * 13.f, -500.f + 43.5f * F(i) + r.R(-4.f, 4.f), 516.f - 38.f * F(j)}, {0.3f, r.R(5.f, 13.f), 2.2f}, {}, 0.1f); } } } }
	for (const float s : {-1.f, 1.f})
	{
		const float y = s * 1750.f;
		b.Box(Mat::WoodRed, {0.f, y, kTop + 60.f}, {150.f, 190.f, 60.f}, {}, false); b.Box(Mat::WoodDark, {0.f, y, kTop + 124.f}, {172.f, 212.f, 5.f}, {}, false); b.Box(Mat::WoodDark, {0.f, y, kTop + 262.f}, {160.f, 200.f, 8.f}, {}, false); b.SolidBox({0.f, y, kTop + 134.f}, {160.f, 200.f, 134.f});
		for (int i = 0; i < 7; ++i) { for (const float t : {-1.f, 1.f}) { b.Tube(Mat::Bronze, {t * 150.f, y - 180.f + 60.f * F(i), kTop + 126.f}, {t * 150.f, y - 180.f + 60.f * F(i), kTop + 256.f}, 2.2f, 2.2f, 6); if (i < 6) { b.Tube(Mat::Bronze, {-140.f + 46.f * F(i), y + t * 190.f, kTop + 126.f}, {-140.f + 46.f * F(i), y + t * 190.f, kTop + 256.f}, 2.2f, 2.2f, 6); } } }
		b.Lantern({0.f, y, kTop + 250.f}, 1.f);
		for (int i = 0; i < 4; ++i) { for (const float t : {-1.f, 1.f}) { const float by = s * (420.f + 260.f * F(i)), bx = t * 400.f; b.Box(Mat::WoodDark, {bx, by, kTop + 46.f}, {190.f, 24.f, 4.f}, {}, false); b.Box(Mat::WoodDark, {bx, by + s * 24.f, kTop + 84.f}, {190.f, 3.f, 18.f}, {0.f, 0.f, s * -6.f}, false); for (const float e : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {bx + e * 170.f, by, kTop + 24.f}, {7.f, 22.f, 22.f}, {}, false); } b.SolidBox({bx, by, kTop + 26.f}, {190.f, 26.f, 26.f}); } }
	}
	for (int i = 0; i < (b.fine ? 90 : 14); ++i) { b.Box(Mat::Ivory, {r.R(-880.f, 880.f), r.R(-2100.f, 2100.f), kTop + 3.4f + r.R(0.f, 0.6f)}, {r.R(8.f, 12.f), r.R(11.f, 16.f), 0.3f}, {r.R(-2.f, 2.f), r.R(0.f, 360.f), 0.f}, false); }
}

/** A drift of paper boats, each with its stub of candle. Floats at the origin. */
void PaperBoatsPiece(B& b)
{
	Rng r(1000u);
	for (int i = 0; i < 13; ++i)
	{
		const Vec3 at = YawDir(137.5f * F(i) + r.R(-20.f, 20.f)) * (350.f * std::sqrt((F(i) + 0.4f) / 13.f)); const float s = r.R(30.f, 52.f), yaw = r.R(0.f, 360.f);
		FoldedBoat(b, Mat::Ivory, at + Vec3(0.f, 0.f, -s * 0.10f), s, yaw, i % 6 == 5 ? 34.f : r.R(-5.f, 5.f));
		if (i % 6 == 5) { continue; }
		const Vec3 c = at + YawDir(yaw) * (s * 0.42f) + Vec3(0.f, 0.f, s * 0.02f);
		b.Tube(Mat::Mask, c, c + Vec3(0.f, 0.f, 9.f), 3.f, 2.6f, b.fine ? 10 : 5); b.Ball(Mat::SoulFlame, c + Vec3(0.f, 0.f, 14.f), {2.4f, 2.4f, 5.f}, 6, 5);
		if (i % 4 == 0) { b.glows.push_back({c + Vec3(0.f, 0.f, 16.f), 260.f, false, true}); }
	}
}
/** A boat folded out of a whole ledger, 11 m long, and big enough to stand in. Floats at the origin. */
void PaperBargePiece(B& b)
{
	Rng r(11u);
	FoldedBoat(b, Mat::Ivory, {0.f, 0.f, -46.f}, 560.f, 0.f, 0.f);
	b.SolidHull({{-300.f, -86.f, -40.f}, {300.f, -86.f, -40.f}, {300.f, 86.f, -40.f}, {-300.f, 86.f, -40.f}, {-250.f, -72.f, 22.f}, {250.f, -72.f, 22.f}, {250.f, 72.f, 22.f}, {-250.f, 72.f, 22.f}});
	for (const float s : {-1.f, 1.f}) { b.SolidHull({{-300.f, s * 78.f, -44.f}, {300.f, s * 78.f, -44.f}, {-347.f, s * 204.f, 144.f}, {347.f, s * 204.f, 144.f}, {-347.f, s * 184.f, 144.f}, {347.f, s * 184.f, 144.f}, {-300.f, s * 66.f, -20.f}, {300.f, s * 66.f, -20.f}}, ST_Rough); }
	b.SolidHull({{-220.f, -8.f, 10.f}, {220.f, -8.f, 10.f}, {-220.f, 8.f, 10.f}, {220.f, 8.f, 10.f}, {0.f, -6.f, 300.f}, {0.f, 6.f, 300.f}}, ST_Rough);
	for (const float s : {-1.f, 1.f}) { b.SolidHull({{s * 290.f, -74.f, -44.f}, {s * 290.f, 74.f, -44.f}, {s * 347.f, -200.f, 144.f}, {s * 347.f, 200.f, 144.f}, {s * 560.f, 0.f, 210.f}, {s * 540.f, 0.f, 180.f}}, ST_Rough); }
	// Columns of names run down both sides.
	for (const float s : {-1.f, 1.f}) { for (int i = 0; i < 15; ++i) { const float x = -270.f + 38.f * F(i); if (r.P(0.12f)) { continue; } for (int k = 0; k < (b.fine ? 5 : 1); ++k) { const float t = b.fine ? 0.16f + 0.17f * F(k) : 0.5f; b.Box(Mat::Ink, {x * (1.f + 0.17f * t), s * (73.f + 129.f * t + 1.6f), -46.f + 190.f * t}, {b.fine ? r.R(5.f, 10.f) : 6.f, 0.5f, b.fine ? r.R(7.f, 13.f) : 60.f}, {0.f, 0.f, s * -34.f}, false); } } }
	b.Lathe(Mat::Bronze, {330.f, 0.f, 60.f}, {{10.f, 0.f}, {26.f, 12.f}, {30.f, 22.f}, {0.1f, 18.f}}, b.fine ? 20 : 8); kit::Fire(b, Mat::SoulFlame, {330.f, 0.f, 78.f}, 22.f, 64.f); b.glows.push_back({{330.f, 0.f, 110.f}, 620.f, false, true});
}

/** A wing of the archive, 28 m by 14 m. Its roof is a street of its own: flat leads, two raised skylights and a parapet. */
void ArchivePiece(B& b)
{
	Rng r(280u);
	constexpr float kX = 700.f, kY = 1400.f, kTop = 760.f;
	kit::Plinth(b, kX + 60.f, kY + 60.f, 60.f, Mat::StoneDark);
	b.Box(Mat::Plaster, {0.f, 0.f, (60.f + kTop) * 0.5f}, {kX, kY, (kTop - 60.f) * 0.5f}, {}, true, ST_Rough);
	for (int i = 0; i < 3; ++i) { b.Box(Mat::StoneDark, {kX + 88.f + 34.f * F(i), 0.f, 45.f - 15.f * F(i) - 200.f}, {20.f, 220.f, 200.f}, {}, false); }
	b.SolidHull({{kX + 60.f, -220.f, 60.f}, {kX + 60.f, 220.f, 60.f}, {kX + 190.f, -220.f, 0.f}, {kX + 190.f, 220.f, 0.f}, {kX + 60.f, -220.f, -300.f}, {kX + 60.f, 220.f, -300.f}, {kX + 190.f, -220.f, -300.f}, {kX + 190.f, 220.f, -300.f}});
	// Tall bays with the lists behind them, ribs between, bronze doors in the middle of both long sides.
	for (const float s : {-1.f, 1.f})
	{
		for (int i = 0; i < 7; ++i)
		{
			const float y = Lerp(-kY, kY, (F(i) + 0.5f) / 7.f);
			b.Box(Mat::StoneDark, {s * (kX + 16.f), y - kY / 7.f, 400.f}, {30.f, 34.f, 350.f}, {}, false);
			if (i == 3) { b.Box(Mat::Bronze, {s * (kX + 6.f), y, 60.f + 190.f}, {8.f, 126.f, 190.f}, {}, false); b.Box(Mat::StoneDark, {s * (kX + 20.f), y, 474.f}, {34.f, 158.f, 26.f}, {}, false); for (const float t : {-1.f, 1.f}) { b.Tube(Mat::Gold, {s * (kX + 16.f), y + t * 24.f, 200.f}, {s * (kX + 16.f), y + t * 24.f, 300.f}, 4.f, 4.f, 8); } continue; }
			Shelves(b, r, {s * (kX + 10.f), y, 150.f}, {s, 0.f, 0.f}, 140.f, 460.f, 6);
			for (int k = -2; k <= 2; ++k) { b.Box(Mat::Bronze, {s * (kX + 34.f), y + 56.f * F(k), 380.f}, {2.2f, 2.2f, 236.f}, {}, false); }
			b.Box(Mat::StoneDark, {s * (kX + 22.f), y, 128.f}, {30.f, 160.f, 12.f}, {}, false); b.Box(Mat::StoneDark, {s * (kX + 22.f), y, 630.f}, {30.f, 160.f, 14.f}, {}, false);
		}
		for (int i = 0; i < 3; ++i) { const float x = -466.f + 466.f * F(i); kit::Window(b, {x, s * kY, 420.f}, {0.f, s, 0.f}, 96.f, 170.f, i != 1); }
		b.Lantern({kX + 70.f, s * 190.f, 470.f}, 1.3f);
	}
	// The roof. A cornice wide enough to run on, the leads, and glass ridges to vault or slide between.
	b.Box(Mat::StoneDark, {0.f, 0.f, kTop + 14.f}, {kX + 90.f, kY + 90.f, 16.f}, {}, true, ST_Rough);
	const float up = kTop + 30.f;
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::StoneDark, {s * (kX + 70.f), 0.f, up + 28.f}, {14.f, kY + 84.f, 28.f}, {}, true, ST_Rough); if (s < 0.f) { b.Box(Mat::StoneDark, {0.f, s * (kY + 70.f), up + 28.f}, {kX + 56.f, 14.f, 28.f}, {}, true, ST_Rough); } }
	for (const float y : {-720.f, 640.f})
	{
		const float len = 380.f, half = 210.f, wall = 78.f, peak = 210.f;
		b.Box(Mat::WoodDark, {0.f, y, up + wall * 0.5f}, {half, len, wall * 0.5f}, {}, true, ST_Rough);
		for (const float s : {-1.f, 1.f}) { b.Quad(Mat::Ice, {s * half, y - len, up + wall}, {s * half, y + len, up + wall}, {0.f, y + len, up + peak}, {0.f, y - len, up + peak}, {s, 0.f, 1.f}); for (int i = 0; i <= 6; ++i) { const float yy = y - len + len / 3.f * F(i); Beam(b, {s * (half + 4.f), yy, up + wall + 2.f}, {0.f, yy, up + peak + 4.f}, 4.f, Mat::Bronze); } b.Tri(Mat::WoodDark, {-half, y + s * len, up + wall}, {half, y + s * len, up + wall}, {0.f, y + s * len, up + peak}, {0.f, s, 0.f}); }
		Beam(b, {0.f, y - len - 10.f, up + peak + 4.f}, {0.f, y + len + 10.f, up + peak + 4.f}, 7.f, Mat::Bronze);
		b.SolidHull({{-half, y - len, up + wall}, {half, y - len, up + wall}, {-half, y + len, up + wall}, {half, y + len, up + wall}, {0.f, y - len, up + peak}, {0.f, y + len, up + peak}}, ST_Rough);
		b.glows.push_back({{0.f, y, up + peak + 60.f}, 700.f, false, true});
	}
	for (int i = 0; i < 5; ++i) { const Vec3 at(r.R(-600.f, 600.f), r.R(-300.f, 180.f), up + 9.f); b.Box(Mat::Ivory, at, {r.R(20.f, 30.f), r.R(14.f, 20.f), 9.f}, {0.f, r.R(0.f, 360.f), 0.f}, false); }
	b.Tube(Mat::StoneDark, {-500.f, -60.f, up}, {-500.f, -60.f, up + 190.f}, 44.f, 36.f, b.fine ? 20 : 8, true, true, ST_Rough);
}
/** A stack of reading rooms, 24 m tall, with a gallery at every floor and a hoist for the heavier years. */
void ArchiveTowerPiece(B& b)
{
	Rng r(24u);
	constexpr float kHalf = 400.f;
	kit::Plinth(b, kHalf + 60.f, kHalf + 60.f, 50.f, Mat::StoneDark);
	for (int f = 0; f < 4; ++f)
	{
		const float half = kHalf - 38.f * F(f), z0 = 50.f + 500.f * F(f), h = 500.f;
		b.Box(f % 2 ? Mat::Plaster : Mat::StoneDark, {0.f, 0.f, z0 + h * 0.5f}, {half, half, h * 0.5f}, {}, true, ST_Rough);
		for (const float sx : {-1.f, 1.f}) { for (const float sy : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {sx * half, sy * half, z0 + h * 0.5f}, {20.f, 20.f, h * 0.5f}, {}, false); } }
		for (int side = 0; side < 4; ++side)
		{
			const Vec3 out = YawDir(90.f * F(side)), along(-out.y, out.x, 0.f);
			if (f == 0 && side == 0) { b.Box(Mat::Bronze, out * (half + 5.f) + Vec3(0.f, 0.f, z0 + 150.f), {7.f, 96.f, 150.f}, {}, false); continue; }
			if ((f + side) % 2) { kit::Window(b, out * half + Vec3(0.f, 0.f, z0 + 270.f), out, 150.f, 130.f, true); }
			else { Shelves(b, r, out * (half + 6.f) + Vec3(0.f, 0.f, z0 + 110.f), out, 170.f, 320.f, 5); }
		}
		// The gallery and its rail, with one gap on a different side each time.
		const float top = z0 + h, w = half + 92.f;
		b.Box(Mat::WoodDark, {0.f, 0.f, top - 10.f}, {w, w, 10.f}, {}, true, ST_Rough);
		for (int side = 0; side < 4 && f < 3; ++side) { if (side == (f + 1) % 4) { continue; } const Vec3 out = YawDir(90.f * F(side)), along(-out.y, out.x, 0.f); kit::Rail(b, out * (w - 8.f) - along * (w - 8.f) + Vec3(0.f, 0.f, top), out * (w - 8.f) + along * (w - 8.f) + Vec3(0.f, 0.f, top)); }
		for (int i = 0; i < 4; ++i) { const Vec3 d = YawDir(45.f + 90.f * F(i)); Beam(b, d * (half * 1.4f) + Vec3(0.f, 0.f, top - 120.f), d * (w * 1.36f) + Vec3(0.f, 0.f, top - 20.f), 8.f); }
		if (f < 3) { b.Lantern(YawDir(90.f * F(f)) * (w - 20.f) + Vec3(0.f, 60.f, top - 22.f), 1.2f); }
	}
	// Under the cap the walls stop: an open room for whoever counted the boats.
	const float z = 2050.f;
	for (const float sx : {-1.f, 1.f}) { for (const float sy : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {sx * 250.f, sy * 250.f, z + 150.f}, {15.f, 15.f, 150.f}); } }
	b.Roof({0.f, 0.f, z + 300.f}, 430.f, 430.f, 320.f, 40.f, 60.f);
	b.Lantern({0.f, 0.f, z + 290.f}, 2.f);
	Beam(b, {0.f, 200.f, z + 276.f}, {0.f, 760.f, z + 300.f}, 12.f); b.SolidBox({0.f, 480.f, z + 288.f}, {12.f, 290.f, 14.f}, {}, ST_Beam); Line(b, Mat::Rope, {0.f, 730.f, z + 292.f}, {0.f, 730.f, z - 420.f}, 0.f, 2.6f);
	b.Box(Mat::WoodDark, {0.f, 730.f, z - 450.f}, {46.f, 36.f, 30.f}, {}, false);
}

/** Three arches, three bowls, one coin each. The bars have been down since the last crossing, all but the middle ones. */
void FareGatePiece(B& b)
{
	Rng r(3u);
	b.Box(Mat::Stone, {0.f, 0.f, 6.f - 100.f}, {130.f, 400.f, 106.f}, {}, true, ST_Rough);
	for (int i = 0; i < 4; ++i) { const float y = -330.f + 220.f * F(i); b.Box(Mat::StoneDark, {0.f, y, 170.f}, {44.f, 30.f, 166.f}, {}, true, ST_Rough); b.Box(Mat::Stone, {0.f, y, 24.f}, {54.f, 40.f, 20.f}, {}, false); b.Box(Mat::Stone, {0.f, y, 330.f}, {52.f, 38.f, 12.f}, {}, false); }
	b.Box(Mat::StoneDark, {0.f, 0.f, 372.f}, {46.f, 372.f, 34.f}, {}, true, ST_Rough);
	Lean(b, {96.f, 0.f, 408.f}, {1.f, 0.f, 0.f}, 420.f, 96.f, 66.f); Lean(b, {-96.f, 0.f, 408.f}, {-1.f, 0.f, 0.f}, 420.f, 96.f, 66.f);
	for (int i = 0; i < 3; ++i)
	{
		const float y = -220.f + 220.f * F(i);
		b.Box(Mat::Porcelain, {48.f, y, 372.f}, {4.f, 50.f, 22.f}, {}, false); if (b.fine) { for (int k = 0; k < 4; ++k) { b.Bevel(Mat::Ink, {52.6f, y - 30.f + 20.f * F(k), 372.f}, {0.4f, r.R(3.f, 7.f), r.R(3.f, 12.f)}, {0.f, 0.f, r.R(-20.f, 20.f)}, 0.1f); } }
		if (i != 1) { for (int k = 0; k < 4; ++k) { b.Tube(Mat::Bronze, {0.f, y - 80.f, 60.f + 34.f * F(k)}, {0.f, y + 80.f, 60.f + 34.f * F(k)}, 4.f, 4.f, 8); } b.SolidBox({0.f, y, 100.f}, {8.f, 82.f, 78.f}); }
		else { for (int k = 0; k < 4; ++k) { b.Tube(Mat::Bronze, {0.f, y - 78.f, 60.f + 34.f * F(k)}, {58.f, y - 70.f, 60.f + 34.f * F(k)}, 4.f, 4.f, 8); } }
		// Where the coin goes.
		const Vec3 bowl(96.f, y - 96.f, 6.f);
		b.Tube(Mat::StoneDark, bowl, bowl + Vec3(0.f, 0.f, 92.f), 13.f, 11.f, b.fine ? 14 : 6); b.Lathe(Mat::Bronze, bowl + Vec3(0.f, 0.f, 90.f), {{8.f, 0.f}, {24.f, 9.f}, {29.f, 19.f}, {25.f, 19.f}, {0.1f, 8.f}}, b.fine ? 26 : 8); b.SolidBox(bowl + Vec3(0.f, 0.f, 54.f), {16.f, 16.f, 54.f});
	}
	for (const float s : {-1.f, 1.f}) { b.Lathe(Mat::Bronze, {0.f, s * 372.f, 470.f}, {{20.f, 0.f}, {30.f, 14.f}, {24.f, 20.f}, {0.1f, 18.f}}, 14); kit::Fire(b, Mat::SoulFlame, {0.f, s * 372.f, 484.f}, 20.f, 58.f); b.glows.push_back({{0.f, s * 372.f, 500.f}, 620.f, false, true}); }
}
/** Pages hung out to dry between three poles, 9 m along Y. */
void PageLinesPiece(B& b)
{
	Rng r(909u);
	for (const float y : {-450.f, 0.f, 450.f}) { b.Tube(Mat::WoodDark, {0.f, y, -60.f}, {r.R(-8.f, 8.f), y, 262.f}, 7.f, 5.5f, b.fine ? 10 : 5, true); }
	for (int i = 0; i < 2; ++i)
	{
		for (int j = 0; j < 3; ++j)
		{
			const float y0 = -450.f + 450.f * F(i), z = 248.f - 74.f * F(j);
			Line(b, Mat::Rope, {0.f, y0, z}, {0.f, y0 + 450.f, z}, 9.f, 1.1f);
			for (int k = 0; k < 9; ++k) { if (r.P(0.24f)) { continue; } const float t = (F(k) + 0.6f) / 9.8f; Page(b, r, {r.R(-3.f, 3.f), y0 + 450.f * t, z - 36.f * t * (1.f - t) - 31.f}, {1.f, 0.f, 0.f}, 18.f, 28.f, r.R(-7.f, 7.f)); }
		}
	}
	b.Lathe(Mat::Rope, {40.f, 210.f, 0.f}, {{22.f, 0.f}, {31.f, 18.f}, {34.f, 38.f}, {30.f, 38.f}, {0.1f, 28.f}}, b.fine ? 24 : 8);
	for (int i = 0; i < 6; ++i) { b.Box(Mat::Ivory, Vec3(40.f, 210.f, 34.f + 1.6f * F(i)), {13.f, 17.f, 0.8f}, {r.R(-6.f, 6.f), r.R(0.f, 90.f), 0.f}, false); }
}
/** A stone lantern whose foot stands in the lake. The flame is not for the living, but it lights the way. */
void LakeLampPiece(B& b)
{
	b.Tube(Mat::StoneMoss, {0.f, 0.f, -500.f}, {0.f, 0.f, 26.f}, 74.f, 58.f, b.fine ? 24 : 7, true); b.Tube(Mat::Stone, {0.f, 0.f, 26.f}, {0.f, 0.f, 190.f}, 21.f, 17.f, b.fine ? 18 : 6, true);
	b.Lathe(Mat::Stone, {0.f, 0.f, 186.f}, {{18.f, 0.f}, {50.f, 20.f}, {54.f, 34.f}, {0.1f, 34.f}}, 6);
	for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(60.f * F(i)); b.Box(Mat::Stone, d * 38.f + Vec3(0.f, 0.f, 248.f), {5.f, 6.f, 30.f}, {0.f, 60.f * F(i), 0.f}, false); }
	b.Lathe(Mat::StoneMoss, {0.f, 0.f, 276.f}, {{76.f, 0.f}, {82.f, 8.f}, {44.f, 36.f}, {15.f, 54.f}, {20.f, 66.f}, {12.f, 84.f}, {0.1f, 96.f}}, 6); b.SolidBox({0.f, 0.f, 280.f}, {46.f, 46.f, 66.f});
	b.Ball(Mat::SoulFlame, {0.f, 0.f, 246.f}, {13.f, 13.f, 20.f}, b.fine ? 14 : 6, b.fine ? 10 : 4); b.glows.push_back({{0.f, 0.f, 246.f}, 900.f, false, true});
}
/** Ten metres of stone bridge along X, 6 m wide: a pier under each end and one arch between. The deck is at the origin. */
void CausewayPiece(B& b)
{
	Rng r(10u);
	b.Box(Mat::Stone, {0.f, 0.f, -26.f}, {500.f, 290.f, 26.f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::StoneMoss, {s * 420.f, 0.f, -452.f}, {80.f, 270.f, 400.f}, {}, true, ST_Rough);
		const int n = b.fine ? 16 : 6;
		for (int i = 0; i < n; ++i)
		{
			const auto P = [](float t) { const float a = t * kPi; return Vec3(-std::cos(a) * 345.f, 0.f, -330.f + std::sin(a) * 250.f); };
			const Vec3 p = P(F(i) / F(n)), q = P(F(i + 1) / F(n));
			b.Quad(Mat::StoneMoss, {p.x, s * 268.f, p.z}, {q.x, s * 268.f, q.z}, {q.x, s * 268.f, -50.f}, {p.x, s * 268.f, -50.f}, {0.f, s, 0.f});
			if (s > 0.f) { b.Quad(Mat::StoneDark, {p.x, -268.f, p.z}, {p.x, 268.f, p.z}, {q.x, 268.f, q.z}, {q.x, -268.f, q.z}, {-p.x, 0.f, -300.f}); }
			if (b.fine) { const Vec3 m = Mix(p, q, 0.5f); b.Bevel(Mat::Stone, {m.x, s * 270.f, m.z + 12.f}, {Dist(p, q) * 0.5f - 0.6f, 8.f, 18.f}, {std::atan2(q.z - p.z, q.x - p.x) / kDeg, 0.f, 0.f}, 2.f); }
		}
		// Parapet stones, worn by hands, one or two missing.
		for (int i = 0; i < 4; ++i) { const float x = -375.f + 250.f * F(i); b.Box(Mat::Stone, {x, s * 268.f, 26.f}, {118.f, 17.f, 28.f}, {0.f, r.R(-0.8f, 0.8f), 0.f}, false); }
		b.SolidBox({0.f, s * 268.f, 26.f}, {498.f, 17.f, 28.f}, {}, ST_Rough);
		b.Box(Mat::StoneDark, {s * 500.f, 0.f, -20.f}, {8.f, 292.f, 24.f}, {}, false);
	}
}
/** A lake-dweller's house on legs, 2.2 m clear of the mud, thatched to the elbows. A ladder of six steps, a porch, a drying rack. */
void StiltHousePiece(B& b)
{
	Rng r(220u);
	const float up = 220.f;
	for (const float x : {-300.f, 0.f, 300.f}) { for (const float y : {-240.f, 240.f}) { b.Tube(Mat::WoodDark, {x * 1.04f, y * 1.05f, -kDeep}, {x, y, up}, 16.f, 14.f, b.fine ? 14 : 6, true); } }
	for (const float y : {-240.f, 240.f}) { Beam(b, {-300.f, y, 60.f}, {0.f, y, up - 20.f}, 6.f); Beam(b, {300.f, y, 60.f}, {0.f, y, up - 20.f}, 6.f); }
	b.Box(Mat::WoodDark, {0.f, 0.f, up + 8.f}, {400.f, 300.f, 10.f}, {}, true, ST_Rough);
	const float z0 = up + 18.f, h = 240.f;
	b.Box(Mat::WoodDark, {-90.f, 0.f, z0 + h * 0.5f}, {250.f, 250.f, h * 0.5f}, {}, true, ST_Rough);
	if (b.fine) { for (int i = 0; i < 16; ++i) { for (const float s : {-1.f, 1.f}) { b.Tube(Mat::Rope, {-325.f + 31.f * F(i), s * 254.f, z0}, {-325.f + 31.f * F(i), s * 254.f, z0 + h}, 6.f, 6.f, 8); } b.Tube(Mat::Rope, {-344.f, -240.f + 32.f * F(i), z0}, {-344.f, -240.f + 32.f * F(i), z0 + h}, 6.f, 6.f, 8); } }
	kit::Window(b, {160.f, 120.f, z0 + 140.f}, {1.f, 0.f, 0.f}, 70.f, 52.f, true); b.Box(Mat::ClothBlue, {166.f, -100.f, z0 + 112.f}, {3.f, 62.f, 108.f}, {}, false); b.Box(Mat::WoodDark, {166.f, -100.f, z0 + 224.f}, {8.f, 78.f, 7.f}, {}, false);
	// Thatch: a thick, shaggy hip that nearly hides the walls.
	const float eave = z0 + h - 34.f, rise = 330.f;
	const Vec3 e[4] = {{330.f, -380.f, eave}, {330.f, 380.f, eave}, {-450.f, 380.f, eave}, {-450.f, -380.f, eave}}, top[2] = {{60.f, 0.f, eave + rise}, {-210.f, 0.f, eave + rise}};
	b.Tri(Mat::Rope, e[0], e[1], top[0], {1.f, 0.f, 0.8f}); b.Tri(Mat::Rope, e[2], e[3], top[1], {-1.f, 0.f, 0.8f}); b.Quad(Mat::Rope, e[1], e[2], top[1], top[0], {0.f, 1.f, 0.8f}); b.Quad(Mat::Rope, e[3], e[0], top[0], top[1], {0.f, -1.f, 0.8f});
	b.Quad(Mat::WoodDark, e[0], e[1], e[2], e[3], {0.f, 0.f, -1.f});
	b.SolidHull({e[0], e[1], e[2], e[3], top[0], top[1]}, ST_Rough);
	if (b.fine)
	{
		for (int i = 0; i < 520; ++i)
		{
			const int side = i % 4; const Vec3 p = e[side], q = e[(side + 1) % 4], t0 = side == 0 ? top[0] : side == 1 ? top[0] : side == 2 ? top[1] : top[1], t1 = side == 0 ? top[0] : side == 1 ? top[1] : side == 2 ? top[1] : top[0];
			const float u = r.F(), v = std::pow(r.F(), 1.3f) * 0.96f; const Vec3 low = Mix(p, q, u), high = Mix(t0, t1, u), on = Mix(low, high, v), down = Norm(low - high), n = Norm(Cross(q - p, high - low));
			const Vec3 face = n.z < 0.f ? -n : n; b.Limb(Mat::Rope, {{on - down * 46.f + face * 3.f, 9.f}, {on + face * r.R(7.f, 12.f), 8.f}, {on + down * r.R(34.f, 58.f) + face * r.R(1.f, 8.f) - Vec3(0.f, 0.f, 3.f), 2.6f}}, 5);
		}
	}
	Beam(b, {90.f, 0.f, eave + rise + 8.f}, {-240.f, 0.f, eave + rise + 8.f}, 13.f); for (int i = 0; i < 4; ++i) { for (const float s : {-1.f, 1.f}) { Beam(b, {-190.f + 76.f * F(i), -s * 34.f, eave + rise + 48.f}, {-190.f + 76.f * F(i), s * 78.f, eave + rise - 46.f}, 5.f); } }
	// Porch, ladder and rack.
	kit::Rail(b, {392.f, -290.f, z0}, {392.f, -50.f, z0}); kit::Rail(b, {392.f, 96.f, z0}, {392.f, 290.f, z0}); kit::Rail(b, {180.f, 292.f, z0}, {392.f, 292.f, z0});
	for (int i = 0; i < 6; ++i) { b.Box(Mat::WoodDark, {416.f + 34.f * F(i), 24.f, up - 20.f - 36.f * F(i)}, {19.f, 60.f, 4.f}, {}, false); }
	for (const float s : {-1.f, 1.f}) { Beam(b, {396.f, 24.f + s * 62.f, up + 4.f}, {640.f, 24.f + s * 62.f, -40.f}, 6.f); }
	b.SolidHull({{398.f, -38.f, z0}, {398.f, 86.f, z0}, {650.f, -38.f, -20.f}, {650.f, 86.f, -20.f}, {398.f, -38.f, z0 - 26.f}, {398.f, 86.f, z0 - 26.f}, {620.f, -38.f, -40.f}, {620.f, 86.f, -40.f}});
	b.Lantern({330.f, -200.f, eave - 6.f}, 1.f);
	for (int i = 0; i < 5; ++i) { Page(b, r, {280.f, -210.f + 0.f * F(i) + 34.f * F(i), z0 + 176.f}, {1.f, 0.f, 0.f}, 12.f, 20.f, r.R(-5.f, 5.f)); } Line(b, Mat::Rope, {280.f, -262.f, z0 + 200.f}, {280.f, -40.f, z0 + 200.f}, 4.f, 1.f);
}
} // namespace ab
