// What stands in the world for a good shot: a hoist with a hanging load, a bronze plate that turns an arrow, and the locker it was hung for.
#include "Sculpt.h"

namespace ab
{
namespace
{
constexpr float kFoot = 60.f;            // how far posts go into the ground

/** A timber gallows with a pulley. The load hangs 165 cm in front of the post, its tie at 430 cm. */
void HoistPiece(Builder& b)
{
	b.Box(Mat::Stone, {0.f, 0.f, 12.f - kFoot * 0.5f}, {42.f, 42.f, 12.f + kFoot * 0.5f});
	b.Box(Mat::WoodDark, {0.f, 0.f, 262.f}, {13.f, 13.f, 262.f});
	b.Bevel(Mat::WoodDark, {62.f, 0.f, 512.f}, {128.f, 11.f, 12.f}, {}, 2.f);
	b.SolidBox({62.f, 0.f, 512.f}, {128.f, 11.f, 12.f}, {}, ST_Beam);
	b.Tube(Mat::WoodDark, {8.f, 0.f, 400.f}, {104.f, 0.f, 500.f}, 8.f, 8.f, 8);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodDark, {0.f, s * 10.f, 120.f}, {0.f, s * 58.f, 4.f}, 7.f, 7.f, 8); }
	// The pulley and the rope: up from the winch on the post, over the wheel, and down to the tie.
	b.Tube(Mat::Bronze, {165.f, -6.f, 486.f}, {165.f, 6.f, 486.f}, 13.f, 13.f, 18);
	b.Tube(Mat::Steel, {165.f, 0.f, 500.f}, {165.f, 0.f, 486.f}, 2.2f, 2.2f, 8);
	b.Tube(Mat::Rope, {152.f, 0.f, 490.f}, {16.f, 0.f, 128.f}, 1.8f, 1.8f, 6);
	b.Tube(Mat::Rope, {165.f, 0.f, 474.f}, {165.f, 0.f, 434.f}, 2.f, 2.f, 6);
	b.Tube(Mat::WoodRed, {16.f, -24.f, 120.f}, {16.f, 24.f, 120.f}, 9.f, 9.f, 14);
	b.Tube(Mat::Rope, {16.f, -14.f, 120.f}, {16.f, 14.f, 120.f}, 11.5f, 11.5f, 14);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::Steel, {16.f, s * 27.f, 106.f}, {16.f, s * 27.f, 134.f}, 1.6f, 1.6f, 6); }
}

/** A crate, 84 cm wide, with iron corners. */
void Crate(Builder& b, const Vec3& at, const Rot& r, bool solid)
{
	const Frame3 f{Mat3::From(r), at};
	if (b.fine) { b.Boards(Mat::WoodDark, at, {41.f, 41.f, 39.f}, r, 20.f); } else { b.Box(Mat::WoodDark, at, {41.f, 41.f, 39.f}, r, false); }
	if (solid) { b.SolidBox(at, {42.f, 42.f, 40.f}, r); }
	for (const float x : {-1.f, 1.f})
	{
		for (const float y : {-1.f, 1.f}) { b.Bevel(Mat::Steel, f.Apply({x * 39.f, y * 39.f, 0.f}), {4.5f, 4.5f, 41.f}, r, 1.f); }
		b.Bevel(Mat::WoodRed, f.Apply({x * 42.f, 0.f, 0.f}), {1.5f, 36.f, 5.f}, r, 0.6f);
	}
}
/** The load. Its foot is the origin, so that it can be let down to the ground. */
void HoistLoadPiece(Builder& b)
{
	Crate(b, {0.f, 0.f, 40.f}, {}, true);
	for (const float x : {-1.f, 1.f}) { for (const float y : {-1.f, 1.f}) { b.Tube(Mat::Rope, {x * 40.f, y * 40.f, 79.f}, {0.f, 0.f, 166.f}, 1.7f, 1.7f, 6); } }
	// The tie is red, as wide as a hand, and the only thing that holds it.
	b.Ball(Mat::ClothRed, {0.f, 0.f, 170.f}, {13.f, 13.f, 15.f}, 16, 12);
	b.Tube(Mat::ClothRed, {0.f, 0.f, 180.f}, {0.f, 0.f, 192.f}, 5.f, 3.f, 10);
	b.Cloth(Mat::ClothRed, {{8.f, 0.f, 168.f}, {20.f, 3.f, 146.f}, {18.f, -3.f, 118.f}}, {0.f, 1.f, 0.f}, 11.f);
	b.Cloth(Mat::ClothRed, {{-8.f, 0.f, 168.f}, {-19.f, -3.f, 150.f}, {-20.f, 3.f, 126.f}}, {0.f, 1.f, 0.f}, 11.f);
}
/** What is left of it on the ground: one side has burst and the sacks have come out. */
void LoadSpillPiece(Builder& b)
{
	Crate(b, {0.f, 0.f, 36.f}, {0.f, 24.f, 9.f}, false);
	for (int i = 0; i < 4; ++i) { const float a = 40.f + 78.f * static_cast<float>(i); b.Bevel(Mat::WoodDark, YawDir(a) * (68.f + 9.f * static_cast<float>(i)) + Vec3(0.f, 0.f, 3.f), {34.f, 8.f, 1.6f}, {4.f, a + 50.f, 6.f}, 0.6f); }
	for (int i = 0; i < 3; ++i) { const float a = -30.f + 65.f * static_cast<float>(i); b.Ball(Mat::ClothGrey, YawDir(a) * 74.f + Vec3(0.f, 0.f, 12.f), {23.f, 17.f, 13.f}, 14, 10, {0.f, a, 0.f}); }
	b.Cloth(Mat::ClothRed, {{-60.f, 20.f, 2.f}, {-78.f, 34.f, 5.f}, {-96.f, 30.f, 2.f}}, {0.f, 1.f, 0.f}, 11.f);
}

/** A bronze plate as wide as a door between two posts, facing +X. The ring and the worn middle say what it is for. */
void BankPlatePiece(Builder& b)
{
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::WoodDark, {-6.f, s * 104.f, 124.f - kFoot * 0.5f}, {9.f, 9.f, 124.f + kFoot * 0.5f});
		b.Tube(Mat::WoodDark, {-10.f, s * 104.f, 130.f}, {-74.f, s * 104.f, -6.f}, 6.f, 6.f, 8);
		for (const float z : {98.f, 204.f}) { b.Tube(Mat::Steel, {-2.f, s * 104.f, z}, {-2.f, s * 92.f, z}, 2.4f, 2.4f, 8); }
	}
	b.Bevel(Mat::WoodDark, {-6.f, 0.f, 240.f}, {8.f, 114.f, 7.f}, {}, 1.6f);
	b.Bevel(Mat::Bronze, {-3.f, 0.f, 151.f}, {3.f, 92.f, 72.f}, {}, 1.4f);
	b.SolidBox({-3.f, 0.f, 151.f}, {3.f, 92.f, 72.f});
	// A red ring, and the pale spot that arrows have beaten into it.
	constexpr int n = 28;
	for (int i = 0; i < n; ++i)
	{
		const float a0 = 2.f * kPi * static_cast<float>(i) / static_cast<float>(n), a1 = 2.f * kPi * static_cast<float>(i + 1) / static_cast<float>(n);
		const auto At = [](float a, float r) { return Vec3(0.5f, std::cos(a) * r, 151.f + std::sin(a) * r); };
		b.Quad(Mat::ClothRed, At(a0, 42.f), At(a1, 42.f), At(a1, 52.f), At(a0, 52.f), {1.f, 0.f, 0.f});
	}
	b.Ball(Mat::Gold, {-3.f, 0.f, 151.f}, {5.f, 15.f, 15.f}, 20, 12);
	for (const float y : {-82.f, 82.f}) { for (const float z : {89.f, 213.f}) { b.Ball(Mat::Steel, {0.f, y, z}, {2.4f, 4.f, 4.f}, 10, 8); } }
}

/** A locker on a stone foot, open only as a deep niche towards +X. The latch is a bronze disc at 118 cm, far back in it. */
void Locker(Builder& b, bool open)
{
	b.Box(Mat::Stone, {-4.f, 0.f, 30.f - kFoot * 0.5f}, {42.f, 58.f, 30.f + kFoot * 0.5f});
	b.Box(Mat::WoodDark, {-10.f, 0.f, 112.f}, {28.f, 50.f, 52.f});
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {34.f, s * 47.f, 112.f}, {17.f, 4.f, 52.f}); b.Bevel(Mat::Steel, {2.f, s * 51.f, 112.f}, {46.f, 1.2f, 5.f}, {}, 0.5f); }
	b.Box(Mat::WoodDark, {12.f, 0.f, 167.f}, {44.f, 56.f, 5.f});
	b.Box(Mat::Stone, {34.f, 0.f, 64.f}, {17.f, 50.f, 5.f});
	if (!open)
	{
		b.Bevel(Mat::WoodRed, {19.f, 0.f, 114.f}, {1.6f, 41.f, 44.f}, {}, 0.8f);
		b.Tube(Mat::Steel, {19.f, 0.f, 118.f}, {23.f, 0.f, 118.f}, 17.f, 17.f, 24);
		b.Tube(Mat::Gold, {22.f, 0.f, 118.f}, {26.f, 0.f, 118.f}, 11.f, 9.f, 24);
		return;
	}
	b.Box(Mat::Ink, {18.4f, 0.f, 114.f}, {0.4f, 41.f, 44.f}, {}, false);
	b.Bevel(Mat::WoodRed, {34.f, -62.f, 114.f}, {1.6f, 20.f, 44.f}, {0.f, 62.f, 0.f}, 0.8f);
	b.Box(Mat::WoodDark, {20.f, 0.f, 112.f}, {3.f, 40.f, 1.5f}, {}, false);
}
} // namespace

void AddReachPieces(const std::function<void(Piece, const char*, const std::function<void(Builder&)>&)>& put)
{
	put(Piece::Hoist, "Hoist", HoistPiece); put(Piece::HoistLoad, "HoistLoad", HoistLoadPiece); put(Piece::LoadSpill, "LoadSpill", LoadSpillPiece);
	put(Piece::BankPlate, "BankPlate", BankPlatePiece); put(Piece::Locker, "Locker", [](Builder& b) { Locker(b, false); }); put(Piece::LockerOpen, "LockerOpen", [](Builder& b) { Locker(b, true); });
}
} // namespace ab
