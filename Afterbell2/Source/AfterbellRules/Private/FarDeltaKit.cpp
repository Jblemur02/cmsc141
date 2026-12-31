#include "Carpentry.h"

// What the reed villages are built of: bamboo, thatch, eel traps and one very large lock. Doors look along +X, floors are at zero unless a comment says otherwise.
namespace ab
{
using namespace craft;

/** A house on stilts, its floor 1.5 m over the mud so that the spring flood passes under the beds. */
void StiltHousePiece(Builder& b)
{
	constexpr float deck = 150.f, wall = 236.f;
	for (const float x : {-260.f, 0.f, 260.f})
	{
		for (const float y : {-330.f, 0.f, 330.f})
		{
			b.Tube(Mat::DeadBark, {x, y, -kFoot}, {x * 0.97f, y * 0.98f, deck - 12.f}, 17.f, 14.f, 9, true, true, ST_Rough);
			Lash(b, {x * 0.97f, y * 0.98f, deck - 30.f}, {0.f, 0.f, 1.f}, 15.f);
		}
	}
	for (const float y : {-330.f, 330.f}) { Timber(b, {-250.f, y, 20.f}, {0.f, y, deck - 24.f}, 5.f, Mat::DeadBark); Timber(b, {250.f, y, 20.f}, {0.f, y, deck - 24.f}, 5.f, Mat::DeadBark); }
	b.Box(Mat::DeadBark, {30.f, 0.f, deck - 6.f}, {340.f, 400.f, 6.f}, {}, true, ST_Rough);
	// Woven walls in a bamboo frame, a door with a cloth in it, and a shutter that is propped open.
	const Vec3 mid(-50.f, 0.f, deck + wall * 0.5f), half(210.f, 330.f, wall * 0.5f);
	b.SolidBox(mid, half, {}, ST_Rough);
	b.Box(Mat::Rope, mid, half - Vec3(6.f, 6.f, 0.f), {}, false);
	for (const float x : {-260.f, -50.f, 160.f}) { for (const float s : {-1.f, 1.f}) { Pole(b, Mat::Rope, {x, s * 330.f, deck}, {x, s * 330.f, deck + wall + 8.f}, 8.f); } }
	for (const float y : {-110.f, 110.f}) { for (const float x : {-260.f, 160.f}) { Pole(b, Mat::Rope, {x, y, deck}, {x, y, deck + wall}, 8.f); } }
	for (const float z : {deck + 70.f, deck + 158.f}) { for (const float s : {-1.f, 1.f}) { Pole(b, Mat::Rope, {-262.f, s * 333.f, z}, {162.f, s * 333.f, z}, 4.f); } Pole(b, Mat::Rope, {-264.f, -330.f, z}, {-264.f, 330.f, z}, 4.f); }
	b.Box(Mat::Ink, {162.f, 0.f, deck + 98.f}, {2.f, 62.f, 98.f}, {}, false);
	for (const float s : {-1.f, 1.f}) { Timber(b, {164.f, s * 66.f, deck}, {164.f, s * 66.f, deck + 204.f}, 6.f); }
	Timber(b, {164.f, -84.f, deck + 204.f}, {164.f, 84.f, deck + 204.f}, 6.f);
	if (b.fine) { b.FineCloth(Mat::ClothBlue, {{169.f, -31.f, deck + 196.f}, {171.f, -31.f, deck + 110.f}}, {0.f, 1.f, 0.f}, 58.f); b.FineCloth(Mat::ClothBlue, {{169.f, 31.f, deck + 196.f}, {171.f, 30.f, deck + 102.f}}, {0.f, 1.f, 0.f}, 58.f); }
	else { b.Quad(Mat::ClothBlue, {170.f, -60.f, deck + 196.f}, {170.f, 60.f, deck + 196.f}, {170.f, 60.f, deck + 106.f}, {170.f, -60.f, deck + 106.f}, {1.f, 0.f, 0.f}); }
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::PaperLit, {161.f, s * 215.f, deck + 128.f}, {2.f, 56.f, 40.f}, {}, false);
		for (int i = 0; i < 5; ++i) { b.Tube(Mat::Rope, {165.f, s * 215.f - 48.f + 24.f * static_cast<float>(i), deck + 88.f}, {165.f, s * 215.f - 48.f + 24.f * static_cast<float>(i), deck + 168.f}, 2.2f, 2.2f, 5, false); }
		b.Box(Mat::Rope, {196.f, s * 215.f, deck + 184.f}, {38.f, 60.f, 2.f}, {-24.f, 0.f, 0.f}, false);
	}
	// The porch: posts, a rail on one side, a jar, and nets drying.
	for (const float y : {-380.f, -130.f, 130.f, 380.f}) { Pole(b, Mat::Rope, {348.f, y, deck}, {348.f, y, deck + 214.f}, 8.f, true, ST_Rough); }
	for (const float s : {-1.f, 1.f}) { Pole(b, Mat::Rope, {348.f, s * 130.f, deck + 84.f}, {348.f, s * 380.f, deck + 84.f}, 5.f); b.SolidBox({348.f, s * 255.f, deck + 42.f}, {8.f, 125.f, 46.f}); for (int i = 0; i < 5; ++i) { const float y = s * (172.f + 42.f * static_cast<float>(i)); b.Tube(Mat::Rope, {348.f, y, deck}, {348.f, y, deck + 84.f}, 3.f, 3.f, 5, false); } }
	// Steps for people and for dogs.
	for (int i = 0; i < 4; ++i) { const float k = static_cast<float>(i); b.Box(Mat::DeadBark, {396.f + 34.f * k, 0.f, deck - 38.f - 37.f * k}, {19.f, 74.f, 5.f}, {}, false); b.SolidBox({396.f + 34.f * k, 0.f, (deck - 33.f - 37.f * k - 60.f) * 0.5f}, {19.f, 74.f, (deck - 33.f - 37.f * k + 60.f) * 0.5f}); }
	for (const float s : {-1.f, 1.f}) { Timber(b, {362.f, s * 78.f, deck - 8.f}, {528.f, s * 78.f, -34.f}, 6.f, Mat::DeadBark); }
	Thatch(b, {30.f, 0.f, deck + wall - 6.f}, 400.f, 470.f, 322.f, 210.f, 31u);
	b.Lantern({356.f, 150.f, deck + 208.f}, 1.f); b.Lantern({356.f, -150.f, deck + 208.f}, 1.f);
	// An eel trap and a string of floats on the end wall.
	b.Lathe(Mat::Rope, {-60.f, 348.f, deck + 60.f}, {{6.f, 0.f}, {21.f, 8.f}, {24.f, 52.f}, {15.f, 86.f}, {19.f, 96.f}}, 9);
	for (int i = 0; i < 6; ++i) { b.Ball(i % 2 ? Mat::ClothRed : Mat::Rope, {-190.f + 13.f * static_cast<float>(i), 344.f, deck + 172.f - 9.f * static_cast<float>(i)}, {7.f, 7.f, 7.f}, 8, 6); }
	Rng r(5u);
	if (b.fine) { for (int i = 0; i < 6; ++i) { Tuft(b, r, {r.R(-240.f, 260.f), (r.P(0.5f) ? 1.f : -1.f) * r.R(340.f, 390.f), -2.f}, 30.f, 80.f, 2); } }
}

/** The market hall: an open floor under two tiers of thatch, 22 m long, seen from every levee. Ridge along Y. */
void ReedHallPiece(Builder& b)
{
	for (int i = 0; i < 6; ++i)
	{
		const float y = -950.f + 380.f * static_cast<float>(i);
		for (const float s : {-1.f, 1.f})
		{
			b.Box(Mat::StoneDark, {s * 430.f, y, -kFoot * 0.5f + 10.f}, {30.f, 30.f, kFoot * 0.5f + 10.f}, {}, false);
			b.Tube(Mat::DeadBark, {s * 430.f, y, -40.f}, {s * 420.f, y, 396.f}, 19.f, 16.f, 10, true, true, ST_Rough);
			Lash(b, {s * 421.f, y, 372.f}, {0.f, 0.f, 1.f}, 17.f);
			Timber(b, {s * 424.f, y, 300.f}, {s * 330.f, y, 392.f}, 6.f);
		}
		Timber(b, {-440.f, y, 398.f}, {440.f, y, 398.f}, 11.f);
		if (i == 0 || i == 5) { continue; }
		// Curved braces of green bamboo, tied at the crown.
		std::vector<Builder::Knot> bow;
		for (int k = 0; k <= (b.fine ? 14 : 6); ++k) { const float a = kPi * static_cast<float>(k) / (b.fine ? 14.f : 6.f); bow.push_back({{std::cos(a) * 380.f, y, 398.f + std::sin(a) * 214.f}, 7.f}); }
		b.Limb(Mat::Rope, bow, b.fine ? 9 : 5);
	}
	for (const float s : {-1.f, 1.f}) { Timber(b, {s * 424.f, -1010.f, 384.f}, {s * 424.f, 1010.f, 384.f}, 11.f, Mat::WoodDark, true, ST_Beam); }
	Thatch(b, {0.f, 0.f, 420.f}, 570.f, 1130.f, 330.f, 720.f, 77u);
	// The upper roof lets the smoke out and the lantern light with it.
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::PaperLit, {s * 150.f, 0.f, 716.f}, {3.f, 520.f, 44.f}, {}, false); for (int i = 0; i < 9; ++i) { b.Tube(Mat::WoodDark, {s * 155.f, -520.f + 130.f * static_cast<float>(i), 640.f}, {s * 155.f, -520.f + 130.f * static_cast<float>(i), 770.f}, 6.f, 6.f, 6, false); } }
	Thatch(b, {0.f, 0.f, 768.f}, 300.f, 690.f, 214.f, 500.f, 91u);
	for (const float s : {-1.f, 1.f}) { b.SolidBox({s * 150.f, 0.f, 700.f}, {12.f, 520.f, 66.f}, {}, ST_Rough); }
	// Crossed horns at both ends of the ridge.
	for (const float e : {-1.f, 1.f}) { for (const float s : {-1.f, 1.f}) { Timber(b, {s * 60.f, e * 520.f, 920.f}, {-s * 70.f, e * 540.f, 1092.f}, 7.f); } }
	for (int i = 0; i < 5; ++i) { for (const float s : {-1.f, 1.f}) { b.Lantern({s * 476.f, -760.f + 380.f * static_cast<float>(i), 392.f}, 1.15f); } }
	b.Lantern({0.f, 0.f, 566.f}, 2.2f);
}

/** Eight metres of plank walk on piles, 2.9 m wide, along X. The planks are at zero. Two side by side carry a cart. */
void BoardwalkPiece(Builder& b)
{
	b.SolidBox({0.f, 0.f, -9.f}, {400.f, 145.f, 9.f});
	Rng r(8u);
	if (b.fine) { for (float x = -400.f; x < 399.f;) { const float w = r.R(20.f, 30.f), e = std::min(x + w, 400.f); b.Bevel(r.P(0.3f) ? Mat::WoodDark : Mat::DeadBark, {(x + e) * 0.5f, r.R(-5.f, 5.f), -5.f + r.R(-1.2f, 0.f)}, {(e - x) * 0.5f - 0.7f, 145.f + r.R(-8.f, 6.f), 5.f}, {0.f, r.R(-0.8f, 0.8f), r.R(-0.5f, 0.5f)}, 1.f); x = e; } }
	else { b.Box(Mat::DeadBark, {0.f, 0.f, -5.f}, {400.f, 145.f, 5.f}, {}, false); }
	for (const float s : {-1.f, 1.f}) { Timber(b, {-400.f, s * 104.f, -19.f}, {400.f, s * 104.f, -19.f}, 8.f); }
	for (const float x : {-300.f, 0.f, 300.f})
	{
		for (const float s : {-1.f, 1.f}) { b.Tube(Mat::DeadBark, {x + r.R(-6.f, 6.f), s * 138.f, -kFoot}, {x, s * 128.f, r.R(10.f, 24.f)}, 13.f, 11.f, 8, false); Lash(b, {x, s * 128.f, -16.f}, {0.f, 0.f, 1.f}, 12.f); }
		b.SolidBox({x, 0.f, -kFoot * 0.5f - 30.f}, {14.f, 140.f, kFoot * 0.5f - 30.f}, {}, ST_Rough);
		Timber(b, {x, -148.f, -33.f}, {x, 148.f, -33.f}, 8.f);
	}
}

/** The great gate of the sluice: two stone piers 10 m apart, a leaf of timber wound half way up, and a wheel house on top. Water runs along X. */
void SluiceGatePiece(Builder& b)
{
	Rng r(23u);
	for (const float s : {-1.f, 1.f})
	{
		const Vec3 c(0.f, s * 620.f, 190.f - kFoot);
		b.SolidBox(c, {260.f, 120.f, 190.f + kFoot}, {}, ST_Rough);
		if (b.fine) { for (const float e : {-1.f, 1.f}) { Laid(b, r, Mat::StoneMoss, {-262.f, s * 620.f + e * 98.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 524.f, -kFoot, 372.f, 24.f, 46.f); Laid(b, r, Mat::StoneMoss, {e * 238.f, s * 620.f - 122.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 244.f, -kFoot, 372.f, 24.f, 46.f); } b.Bevel(Mat::Stone, {0.f, s * 620.f, 376.f}, {272.f, 132.f, 14.f}, {}, 5.f); b.SolidBox({0.f, s * 620.f, 382.f}, {268.f, 128.f, 6.f}, {}, ST_Rough); }
		else { b.Box(Mat::StoneMoss, c, {260.f, 120.f, 190.f + kFoot}, {}, false); b.Box(Mat::Stone, {0.f, s * 620.f, 382.f}, {268.f, 128.f, 6.f}, {}, true, ST_Rough); }
		// The frame above: four posts, braces, and a slot that guides the leaf.
		for (const float x : {-110.f, 110.f}) { for (const float y : {540.f, 700.f}) { b.Box(Mat::WoodDark, {x, s * y, 730.f}, {15.f, 15.f, 350.f}, {}, true, ST_Rough); } Timber(b, {x, s * 700.f, 420.f}, {x, s * 540.f, 760.f}, 9.f); }
		Timber(b, {-110.f, s * 700.f, 420.f}, {110.f, s * 700.f, 760.f}, 9.f);
		for (const float x : {-26.f, 26.f}) { b.Box(Mat::Bronze, {x, s * 508.f, 320.f}, {7.f, 12.f, 640.f}, {}, false); }
		b.Lantern({150.f, s * 540.f, 1052.f}, 1.7f); b.Lantern({-150.f, s * 540.f, 1052.f}, 1.7f);
	}
	// The leaf hangs a man's height over the water, so boats and swimmers pass.
	b.Box(Mat::WoodDark, {0.f, 0.f, 520.f}, {13.f, 500.f, 250.f}, {}, true, ST_Rough);
	for (const float z : {300.f, 440.f, 580.f, 740.f}) { b.Box(Mat::Bronze, {0.f, 0.f, z}, {18.f, 500.f, 9.f}, {}, false); }
	for (int i = 0; i < 9; ++i) { for (const float z : {300.f, 440.f, 580.f, 740.f}) { b.Ball(Mat::Bronze, {19.f, -440.f + 110.f * static_cast<float>(i), z}, {5.f, 7.f, 7.f}, 7, 5); b.Ball(Mat::Bronze, {-19.f, -440.f + 110.f * static_cast<float>(i), z}, {5.f, 7.f, 7.f}, 7, 5); } }
	b.Ball(Mat::Gold, {17.f, 0.f, 512.f}, {6.f, 46.f, 46.f}, 18, 10); b.Ball(Mat::Gold, {-17.f, 0.f, 512.f}, {6.f, 46.f, 46.f}, 18, 10);
	// The bridge of the wheel house, wide enough to run along.
	b.Box(Mat::WoodDark, {0.f, 0.f, 1086.f}, {170.f, 760.f, 10.f}, {}, true, ST_Rough);
	for (const float x : {-150.f, 150.f}) { for (int i = 0; i < 9; ++i) { const float y = -740.f + 185.f * static_cast<float>(i); if (std::fabs(y) < 200.f) { continue; } b.Tube(Mat::WoodRed, {x, y, 1096.f}, {x, y, 1186.f}, 6.f, 6.f, 7, false); } for (const float s : {-1.f, 1.f}) { Timber(b, {x, s * 200.f, 1180.f}, {x, s * 752.f, 1180.f}, 6.f, Mat::WoodRed); b.SolidBox({x, s * 476.f, 1140.f}, {7.f, 276.f, 46.f}); } }
	// Drum, chains and the wheel that four people turn.
	b.Tube(Mat::WoodDark, {0.f, -330.f, 1190.f}, {0.f, 330.f, 1190.f}, 26.f, 26.f, 12, false);
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::WoodDark, {0.f, s * 340.f, 1150.f}, {40.f, 14.f, 64.f}, {}, true, ST_Rough);
		b.Tube(Mat::Bronze, {26.f, s * 250.f, 1190.f}, {4.f, s * 250.f, 772.f}, 4.5f, 4.5f, 7, false);
		std::vector<Builder::Knot> rim;
		for (int i = 0; i <= 24; ++i) { const float a = 15.f * static_cast<float>(i) * kDeg; rim.push_back({{std::cos(a) * 92.f, s * 372.f, 1190.f + std::sin(a) * 92.f}, 6.f}); }
		b.Limb(Mat::WoodRed, rim, 6);
		for (int i = 0; i < 8; ++i) { const float a = 45.f * static_cast<float>(i) * kDeg; b.Tube(Mat::WoodRed, {0.f, s * 372.f, 1190.f}, {std::cos(a) * 114.f, s * 372.f, 1190.f + std::sin(a) * 114.f}, 4.5f, 3.5f, 6, false); }
		// Its roof.
		for (const float x : {-130.f, 130.f}) { b.Tube(Mat::WoodDark, {x, s * 300.f, 1096.f}, {x, s * 300.f, 1390.f}, 10.f, 9.f, 8, true, true, ST_Rough); }
	}
	Thatch(b, {0.f, 0.f, 1386.f}, 230.f, 440.f, 190.f, 300.f, 57u);
}

/** A mill over a race: a stone foot, a plank house and an undershot wheel on the +Y side, 6 m across. */
void WaterMillPiece(Builder& b)
{
	Rng r(29u);
	b.SolidBox({0.f, 0.f, 40.f - kFoot * 0.5f}, {360.f, 320.f, 40.f + kFoot * 0.5f}, {}, ST_Rough);
	if (b.fine) { for (const float s : {-1.f, 1.f}) { Laid(b, r, Mat::StoneMoss, {-362.f, s * 296.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 724.f, -kFoot, 80.f, 26.f, 40.f); Laid(b, r, Mat::StoneMoss, {s * 336.f, -322.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 644.f, -kFoot, 80.f, 26.f, 40.f); } b.Boards(Mat::WoodDark, {0.f, 0.f, 78.f}, {330.f, 290.f, 3.f}, {}, 26.f); }
	else { b.Box(Mat::StoneMoss, {0.f, 0.f, 40.f - kFoot * 0.5f}, {360.f, 320.f, 40.f + kFoot * 0.5f}, {}, false); }
	b.Box(Mat::WoodDark, {-30.f, 0.f, 250.f}, {290.f, 270.f, 170.f}, {}, true, ST_Rough);
	for (const float x : {-320.f, -125.f, 70.f, 260.f}) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::DeadBark, {x, s * 272.f, 250.f}, {10.f, 8.f, 170.f}, {}, false); } }
	b.Box(Mat::Ink, {262.f, -90.f, 176.f}, {2.f, 62.f, 96.f}, {}, false);
	b.Box(Mat::PaperLit, {262.f, 130.f, 250.f}, {2.f, 60.f, 44.f}, {}, false);
	for (int i = 0; i < 5; ++i) { b.Tube(Mat::WoodDark, {266.f, 82.f + 24.f * static_cast<float>(i), 206.f}, {266.f, 82.f + 24.f * static_cast<float>(i), 294.f}, 2.6f, 2.6f, 5, false); }
	Thatch(b, {-10.f, 0.f, 414.f}, 400.f, 370.f, 310.f, 130.f, 63u);
	for (int i = 0; i < 2; ++i) { const float k = static_cast<float>(i); b.Box(Mat::Stone, {382.f + 34.f * k, -90.f, 20.f - 38.f * k}, {20.f, 90.f, 22.f}, {}, true); }
	b.Lantern({300.f, -170.f, 380.f}, 1.1f);
	// The wheel: two rims, spokes, and paddles that dip a hand into the race.
	constexpr float hub = 170.f, rad = 292.f;
	b.Tube(Mat::WoodDark, {0.f, 250.f, hub}, {0.f, 520.f, hub}, 17.f, 17.f, 10, false);
	for (const float y : {368.f, 480.f})
	{
		std::vector<Builder::Knot> rim;
		for (int i = 0; i <= 24; ++i) { const float a = 15.f * static_cast<float>(i) * kDeg; rim.push_back({{std::cos(a) * (rad - 34.f), y, hub + std::sin(a) * (rad - 34.f)}, 9.f}); }
		b.Limb(Mat::DeadBark, rim, b.fine ? 8 : 4);
		for (int i = 0; i < 8; ++i) { const float a = 45.f * static_cast<float>(i) * kDeg; Timber(b, {0.f, y, hub}, {std::cos(a) * (rad - 34.f), y, hub + std::sin(a) * (rad - 34.f)}, 7.f); }
	}
	for (int i = 0; i < 20; ++i) { const float a = 18.f * static_cast<float>(i); b.Box(Mat::DeadBark, {std::cos(a * kDeg) * (rad - 20.f), 424.f, hub + std::sin(a * kDeg) * (rad - 20.f)}, {30.f, 66.f, 3.5f}, {a, 0.f, 0.f}, false); }
	b.SolidBox({0.f, 424.f, hub}, {200.f, 64.f, 200.f}, {45.f, 0.f, 0.f}, ST_Rough); b.SolidBox({0.f, 424.f, hub}, {200.f, 64.f, 200.f}, {}, ST_Rough);
	b.Box(Mat::DeadBark, {0.f, 530.f, 86.f - kFoot * 0.5f}, {20.f, 16.f, 96.f + kFoot * 0.5f}, {}, true, ST_Rough);
	// A chute, sacks and a spare stone.
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {-460.f, 424.f + s * 62.f, 36.f}, {190.f, 5.f, 24.f}, {-6.f, 0.f, 0.f}, false); }
	b.Tube(Mat::Rock, {410.f, 210.f, -30.f}, {390.f, 214.f, 60.f}, 62.f, 62.f, 18, false);
}

/** A shop that floats: a flat hull 11 m long, a counter down each side and a striped awning over both. Its deck is 55 cm over the water line at zero. */
void MarketBargePiece(Builder& b)
{
	b.SolidHull({{-560.f, -110.f, 55.f}, {-560.f, 110.f, 55.f}, {560.f, -110.f, 55.f}, {560.f, 110.f, 55.f}, {-420.f, -180.f, 55.f}, {-420.f, 180.f, 55.f}, {420.f, -180.f, 55.f}, {420.f, 180.f, 55.f}, {-430.f, -120.f, -46.f}, {-430.f, 120.f, -46.f}, {430.f, -120.f, -46.f}, {430.f, 120.f, -46.f}}, ST_Rough);
	const int cols = b.fine ? 29 : 9;
	std::vector<Vec3> hull;
	std::vector<Vec2> uv;
	for (int j = 0; j < 5; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const float u = -1.f + 2.f * static_cast<float>(i) / static_cast<float>(cols - 1), a = -1.f + 0.5f * static_cast<float>(j), w = 184.f * std::pow(std::max(0.f, 1.f - std::pow(std::fabs(u), 5.f)), 0.5f) + 60.f * std::fabs(u);
			const bool low = j > 0 && j < 4;
			hull.push_back({u * (low ? 470.f : 566.f), w * a * (low ? 1.35f : 1.f), low ? -48.f : 58.f + 34.f * std::pow(std::fabs(u), 4.f)});
			uv.push_back({u * 3.f, a});
		}
	}
	b.Sheet(Mat::WoodDark, hull, uv, cols, 5, {0.f, 0.f, -1.f}, true);
	for (const size_t row : {size_t{0}, size_t{4}}) { std::vector<Builder::Knot> rim; for (int i = 0; i < cols; ++i) { rim.push_back({hull[row * static_cast<size_t>(cols) + static_cast<size_t>(i)], 7.f}); } b.Limb(Mat::WoodRed, rim, b.fine ? 8 : 4); }
	b.Box(Mat::DeadBark, {0.f, 0.f, 52.f}, {470.f, 158.f, 3.f}, {}, false);
	// Square ends, and a short deck at each to step on.
	for (const float e : {-1.f, 1.f})
	{
		const auto H = [&](int row) { return hull[static_cast<size_t>(row * cols + (e < 0.f ? 0 : cols - 1))]; };
		for (int j = 1; j < 4; ++j) { b.Tri(Mat::WoodDark, H(0), H(j), H(j + 1), {e, 0.f, -0.6f}); b.Tri(Mat::WoodDark, H(0), H(j), H(j + 1), {-e, 0.f, 0.6f}); }
		b.Quad(Mat::DeadBark, {e * 468.f, -150.f, 54.f}, {e * 468.f, 150.f, 54.f}, {e * 556.f, 66.f, 76.f}, {e * 556.f, -66.f, 76.f}, {0.f, 0.f, 1.f});
		b.Box(Mat::WoodRed, {e * 562.f, 0.f, 90.f}, {9.f, 66.f, 9.f}, {}, false);
	}
	for (const float x : {-300.f, 0.f, 300.f}) { for (const float s : {-1.f, 1.f}) { Pole(b, Mat::Rope, {x, s * 158.f, 55.f}, {x, s * 158.f, 300.f}, 7.f, true, ST_Rough); } Pole(b, Mat::Rope, {x, -190.f, 300.f}, {x, 190.f, 300.f}, 6.f); Pole(b, Mat::Rope, {x, 0.f, 300.f}, {x, 0.f, 356.f}, 6.f); }
	for (const float s : {-1.f, 1.f}) { const Vec3 p[4] = {{-350.f, 0.f, 362.f}, {350.f, 0.f, 362.f}, {-360.f, s * 214.f, 290.f}, {360.f, s * 214.f, 290.f}}; Canvas(b, Mat::ClothCream, p, 14.f, s > 0.f ? 3u : 9u, Mat::ClothRed); b.SolidHull({p[0], p[1], p[2], p[3], p[0] - Vec3(0.f, 0.f, 12.f), p[1] - Vec3(0.f, 0.f, 12.f), p[2] - Vec3(0.f, 0.f, 12.f), p[3] - Vec3(0.f, 0.f, 12.f)}); }
	// Counters, baskets, fish and a pot that is always on.
	Rng r(71u);
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::WoodDark, {-20.f, s * 126.f, 98.f}, {250.f, 26.f, 4.f}, {}, false); b.SolidBox({-20.f, s * 126.f, 78.f}, {250.f, 26.f, 24.f});
		for (int i = 0; i < 7; ++i)
		{
			const Vec3 at(-230.f + 68.f * static_cast<float>(i), s * 126.f, 102.f);
			b.Lathe(Mat::Rope, at, {{16.f, 0.f}, {24.f, 9.f}, {26.f, 16.f}, {23.f, 16.f}, {17.f, 6.f}, {0.2f, 5.f}}, b.fine ? 14 : 7);
			const Mat what = i % 4 == 0 ? Mat::ClothRed : i % 4 == 1 ? Mat::Steel : i % 4 == 2 ? Mat::Weeds : Mat::Ivory;
			for (int k = 0; k < (b.fine ? 7 : 2); ++k) { b.Ball(what == Mat::Weeds ? Mat::Leaf : what, at + Vec3(r.R(-13.f, 13.f), r.R(-13.f, 13.f), r.R(11.f, 18.f)), {i % 4 == 1 ? 13.f : 6.f, 5.f, 5.f}, 8, 6, {0.f, r.R(0.f, 360.f), 0.f}); }
		}
	}
	b.Lathe(Mat::Bronze, {390.f, 0.f, 58.f}, {{26.f, 0.f}, {34.f, 18.f}, {31.f, 44.f}, {36.f, 50.f}, {30.f, 50.f}, {0.2f, 36.f}}, 14); b.SolidBox({390.f, 0.f, 80.f}, {30.f, 30.f, 28.f});
	for (int i = 0; i < 4; ++i) { for (const float s : {-1.f, 1.f}) { b.Lantern({-300.f + 200.f * static_cast<float>(i), s * 196.f, 288.f}, i % 2 ? 0.8f : 1.05f); } }
	Pole(b, Mat::Rope, {-540.f, 0.f, 60.f}, {-560.f, 0.f, 420.f}, 6.f); b.Lantern({-552.f, 14.f, 418.f}, 1.5f);
}

/** One light of the night market's long loop: a bamboo raft 3.4 by 2.6 m with a paper house on it. Its deck is at zero and rides a hand over the water. */
void LanternRaftPiece(Builder& b)
{
	for (int i = 0; i < 11; ++i) { const float y = -120.f + 24.f * static_cast<float>(i); Pole(b, Mat::Rope, {-170.f + 9.f * static_cast<float>(i % 3), y, -12.f}, {172.f - 7.f * static_cast<float>(i % 2), y, -12.f}, 12.f); }
	for (const float x : {-110.f, 110.f}) { Pole(b, Mat::Rope, {x, -134.f, -30.f}, {x, 134.f, -30.f}, 8.f); }
	b.SolidBox({0.f, 0.f, -16.f}, {170.f, 132.f, 16.f});
	// A paper box, low enough to pass under the weirs. It leaves room for two feet and a pole.
	for (const float x : {42.f, 160.f}) { for (const float side : {-1.f, 1.f}) { Timber(b, {x, side * 58.f, 0.f}, {x, side * 58.f, 53.f}, 4.f, Mat::WoodRed); } }
	b.Box(Mat::LanternGlow, {101.f, 0.f, 27.f}, {55.f, 54.f, 21.f}, {}, false);
	for (const float z : {6.f, 49.f}) { for (const float side : {-1.f, 1.f}) { b.Box(Mat::WoodRed, {101.f, side * 57.f, z}, {61.f, 3.f, 3.f}, {}, false); b.Box(Mat::WoodRed, {101.f + side * 58.f, 0.f, z}, {3.f, 60.f, 3.f}, {}, false); } }
	for (const float y : {-28.f, 0.f, 28.f}) { b.Box(Mat::WoodRed, {101.f, y, 49.5f}, {58.f, 1.6f, 1.8f}, {}, false); for (const float x : {44.f, 158.f}) { b.Box(Mat::WoodRed, {x, y, 27.f}, {1.4f, 1.4f, 22.f}, {}, false); } }
	for (const float x : {72.f, 101.f, 130.f}) { for (const float side : {-1.f, 1.f}) { b.Box(Mat::WoodRed, {x, side * 56.f, 27.f}, {1.4f, 1.4f, 22.f}, {}, false); } }
	b.SolidBox({101.f, 0.f, 26.f}, {60.f, 60.f, 27.f});
	b.glows.push_back({{101.f, 0.f, 60.f}, 1050.f, false});
	std::vector<Builder::Knot> ring;
	for (int i = 0; i <= 14; ++i) { const float a = 360.f / 14.f * static_cast<float>(i); ring.push_back({YawDir(a) * 13.f + Vec3(-152.f, 0.f, 4.f), 3.f}); }
	b.Limb(Mat::Rope, ring, 5);
}

/** Drying racks for nets and eel traps, 6 m along Y. Good to stand behind. */
void NetRackPiece(Builder& b)
{
	Rng r(37u);
	for (const float y : {-290.f, 0.f, 290.f}) { for (const float s : {-1.f, 1.f}) { Pole(b, Mat::Rope, {s * 78.f, y, -30.f}, {-s * 12.f, y, 262.f}, 7.f); } Lash(b, {0.f, y, 238.f}, {0.f, 1.f, 0.f}, 14.f); b.SolidBox({0.f, y, 120.f}, {22.f, 9.f, 150.f}); }
	for (const float z : {238.f, 128.f}) { Pole(b, Mat::Rope, {z > 200.f ? 0.f : 34.f, -330.f, z}, {z > 200.f ? 0.f : 34.f, 330.f, z}, 5.5f); }
	b.SolidBox({4.f, -145.f, 120.f}, {7.f, 140.f, 112.f});
	// A net thrown over the first bay: two layers of cord, knotted.
	const int n = b.fine ? 19 : 5;
	for (int i = 0; i <= n; ++i)
	{
		const float t = static_cast<float>(i) / static_cast<float>(n), y = -286.f + 282.f * t;
		b.Tube(Mat::Rope, {4.f, y, 236.f}, {26.f + 9.f * std::sin(t * 9.f), y + 10.f, 26.f + 22.f * std::sin(t * 5.f)}, 1.3f, 1.3f, 4, false, false);
		const float z = Lerp(230.f, 36.f, t);
		Slack(b, {5.f + 20.f * (1.f - z / 236.f), -288.f, z}, {5.f + 20.f * (1.f - z / 236.f), -4.f, z}, 9.f, 1.3f);
	}
	// Traps hang in the second, and cut reed stands in sheaves at the end.
	for (int i = 0; i < 4; ++i)
	{
		const float y = 52.f + 62.f * static_cast<float>(i);
		b.Tube(Mat::Rope, {0.f, y, 236.f}, {0.f, y, 196.f}, 1.2f, 1.2f, 4, false, false);
		b.Lathe(Mat::Rope, {0.f, y, 84.f}, {{17.f, 0.f}, {22.f, 10.f}, {20.f, 64.f}, {11.f, 98.f}, {14.f, 110.f}, {3.f, 114.f}}, b.fine ? 18 : 7);
	}
	b.SolidBox({0.f, 145.f, 140.f}, {20.f, 118.f, 58.f});
	for (int i = 0; i < 3; ++i) { const Vec3 at(-60.f + 60.f * static_cast<float>(i), 372.f + 8.f * static_cast<float>(i % 2), 0.f); b.Lathe(Mat::Rope, at, {{34.f, -6.f}, {30.f, 60.f}, {17.f, 104.f}, {26.f, 150.f}, {40.f, 176.f}, {0.2f, 168.f}}, b.fine ? 16 : 7); if (b.fine) { for (int k = 0; k < 9; ++k) { Tuft(b, r, at + Vec3(r.R(-18.f, 18.f), r.R(-18.f, 18.f), 142.f), 20.f, 52.f, 1); } } }
	b.SolidBox({0.f, 374.f, 78.f}, {96.f, 32.f, 84.f});
}
/** A willow leaning towards the water, 7 m tall, its rods hanging nearly to the ground. The trunk can be climbed. */
void WillowPiece(Builder& b)
{
	Rng r(271u);
	b.SolidHull({{-34.f, -34.f, -80.f}, {-34.f, 34.f, -80.f}, {34.f, -34.f, -80.f}, {34.f, 34.f, -80.f}, {58.f, -22.f, 330.f}, {58.f, 22.f, 330.f}, {102.f, -22.f, 330.f}, {102.f, 22.f, 330.f}}, ST_Rough);
	const Vec3 fork(80.f, 0.f, 330.f);
	if (b.fine) { b.Limb(Mat::Bark, {{{0.f, 0.f, -80.f}, 40.f}, {{6.f, 6.f, 40.f}, 32.f}, {{26.f, -5.f, 150.f}, 28.f}, {{58.f, 4.f, 250.f}, 26.f}, {fork, 24.f}}, 18); for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(60.f * static_cast<float>(i) + r.R(-15.f, 15.f)); b.Limb(Mat::Bark, {{d * 14.f + Vec3(0.f, 0.f, 34.f), 13.f}, {d * 46.f + Vec3(0.f, 0.f, 6.f), 10.f}, {d * 92.f - Vec3(0.f, 0.f, 16.f), 4.f}}, 7); } }
	else { b.Tube(Mat::Bark, {0.f, 0.f, -80.f}, {26.f, 0.f, 150.f}, 38.f, 29.f, 7, false); b.Tube(Mat::Bark, {26.f, 0.f, 150.f}, fork, 29.f, 23.f, 7, false); }
	const int boughs = b.fine ? 11 : 6, rods = b.fine ? 17 : 6;
	for (int i = 0; i < boughs; ++i)
	{
		const float a = 360.f * static_cast<float>(i) / static_cast<float>(boughs) + r.R(-14.f, 14.f), len = r.R(170.f, 300.f), up = r.R(170.f, 330.f);
		const Vec3 d = YawDir(a), s = YawRight(a);
		const auto On = [&](float q) { return fork + d * (len * q) + s * (20.f * std::sin(q * 5.f + a)) + Vec3(0.f, 0.f, up * (1.7f * q - 0.9f * q * q)); };
		if (b.fine) { b.Limb(Mat::Bark, {{On(0.f) - Vec3(0.f, 0.f, 20.f), 15.f}, {On(0.35f), 9.f}, {On(0.7f), 5.f}, {On(1.f), 1.6f}}, 8); }
		else { b.Tube(Mat::Bark, On(0.f), On(0.9f), 13.f, 3.f, 5, false); }
		for (int k = 0; k < rods; ++k)
		{
			const float q = r.R(0.25f, 1.06f), drop = std::min(r.R(170.f, 420.f), On(q).z - 60.f), wide = b.fine ? r.R(17.f, 30.f) : r.R(46.f, 70.f);
			const Vec3 top = On(q) + YawDir(r.R(0.f, 360.f)) * r.R(0.f, 62.f), swing = (d * r.R(10.f, 50.f) + s * r.R(-24.f, 24.f));
			const Vec3 mid = top + swing * 0.8f - Vec3(0.f, 0.f, drop * 0.45f), low = top + swing - Vec3(0.f, 0.f, drop), out = Norm(d + Vec3(0.f, 0.f, 0.5f));
			for (int c = 0; c < 2; ++c)
			{
				const Vec3 w = YawDir(a + r.R(-30.f, 30.f) + 90.f * static_cast<float>(c)) * wide;
				for (const float side : {-1.f, 1.f}) { b.Quad(Mat::Leaf, top - w * 0.7f, top + w * 0.7f, mid + w, mid - w, out * side); b.Quad(Mat::Leaf, mid - w, mid + w, low + w * 0.25f, low - w * 0.25f, out * side); }
			}
		}
	}
}
} // namespace ab
