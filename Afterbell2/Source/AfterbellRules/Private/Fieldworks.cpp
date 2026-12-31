#include "Sculpt.h"

// What the elements work on out in the world, and the far shore's four sources. Origins and foundations follow Pieces.cpp.
namespace ab
{
namespace
{
using B = Builder;
constexpr float kDeep = 420.f;

/** A dressed stone, square cut but worn. Its solid is the plain box. */
void Dressed(B& b, Mat m, const Vec3& c, const Vec3& half, const Rot& r = {}, uint32_t tags = ST_Rough, bool solid = true)
{
	if (b.fine) { b.Craggy(m, c, half, r, 0.8f); }
	else { b.Box(m, c, half, r, false); }
	if (solid) { b.SolidBox(c, half, r, tags); }
}
void Beam(B& b, const Vec3& p, const Vec3& q, float half, Mat m = Mat::WoodDark)
{
	const Vec3 d = q - p, up = std::fabs(Norm(d).z) > 0.9f ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 0.f, 1.f);
	b.Sweep(m, {{p}, {q}}, {{-half, -half}, {half, -half}, {half, half}, {-half, half}}, up);
}
/** A thin inlay line that catches the light. */
void Inlay(B& b, Mat m, const std::vector<Vec3>& line, float r) { for (size_t i = 0; i + 1 < line.size(); ++i) { b.Tube(m, line[i], line[i + 1], r, r, 5); } }
void Arc(B& b, Mat m, const Vec3& c, const Vec3& u, const Vec3& v, float r, float a0, float a1, float thick)
{
	std::vector<Vec3> line;
	const int n = std::max(4, static_cast<int>(std::fabs(a1 - a0) / 15.f));
	for (int i = 0; i <= n; ++i) { const float a = Lerp(a0, a1, static_cast<float>(i) / static_cast<float>(n)) * kDeg; line.push_back(c + u * (std::cos(a) * r) + v * (std::sin(a) * r)); }
	Inlay(b, m, line, thick);
}
/** A living root: bark along a wandering line, with rootlets and a few leaves. */
void Root(B& b, Rng& r, std::vector<B::Knot> path, int hairs)
{
	b.Limb(Mat::Bark, path, b.fine ? 9 : 5);
	for (int i = 0; i < hairs; ++i)
	{
		const size_t k = static_cast<size_t>(r.I(static_cast<int>(path.size()) - 1));
		const Vec3 at = Mix(path[k].p, path[k + 1].p, r.F()), out = YawDir(r.R(0.f, 360.f));
		b.Limb(Mat::Bark, {{at, path[k].w * 0.4f}, {at + out * r.R(14.f, 26.f) - Vec3(0.f, 0.f, r.R(4.f, 16.f)), path[k].w * 0.24f}, {at + out * r.R(24.f, 44.f) - Vec3(0.f, 0.f, r.R(24.f, 60.f)), 0.8f}}, 5);
		if (i % 2 == 0) { Tuft(b, r, at + out * 12.f, 30.f, 26.f, 3); }
	}
}
void Sheaf(B& b, Rng& r, const Vec3& at, float size)
{
	const Vec3 u = Norm(YawDir(r.R(0.f, 360.f)) + Vec3(0.f, 0.f, r.R(-0.4f, 0.4f))) * size, n = Norm(Cross(u, Vec3(0.f, 0.f, 1.f)), {1.f, 0.f, 0.f}), v = Norm(Cross(n, u)) * size;
	Card(b, Mat::Leaf, at, u, v, n);
}
} // namespace

// --- Marks ---------------------------------------------------------------------------------------------------------
void MillTowerPiece(B& b)
{
	b.Tube(Mat::StoneMoss, {0.f, 0.f, -kDeep}, {0.f, 0.f, 70.f}, 250.f, 244.f, 16, true, true, ST_Rough);
	b.Tube(Mat::Plaster, {0.f, 0.f, 70.f}, {0.f, 0.f, 640.f}, 226.f, 172.f, 20, true, true, ST_Rough);
	for (int i = 0; i < 8; ++i)
	{
		const Vec3 d = YawDir(45.f * static_cast<float>(i) + 22.5f);
		Beam(b, d * 228.f + Vec3(0.f, 0.f, 66.f), d * 176.f + Vec3(0.f, 0.f, 636.f), 9.f);
	}
	for (const float z : {74.f, 300.f, 520.f, 632.f}) { const float r = Lerp(230.f, 176.f, (z - 70.f) / 570.f); b.Tube(Mat::WoodDark, {0.f, 0.f, z - 8.f}, {0.f, 0.f, z + 8.f}, r + 4.f, r + 3.f, 20); }
	b.Lathe(Mat::RoofTile, {0.f, 0.f, 628.f}, {{268.f, 0.f}, {250.f, 16.f}, {180.f, 74.f}, {96.f, 164.f}, {30.f, 246.f}, {0.5f, 262.f}}, 20);
	b.Ball(Mat::Bronze, {0.f, 0.f, 896.f}, {15.f, 15.f, 22.f}, 10, 8);
	{
		std::vector<Vec3> cap;
		for (int i = 0; i < 10; ++i) { const Vec3 d = YawDir(36.f * static_cast<float>(i)); cap.push_back(d * 262.f + Vec3(0.f, 0.f, 630.f)); cap.push_back(d * 92.f + Vec3(0.f, 0.f, 794.f)); }
		cap.push_back({0.f, 0.f, 886.f});
		b.SolidHull(cap, ST_Rough);
	}
	// The axle that carries the sails, a door that has not opened in years, and two small windows.
	b.Tube(Mat::WoodDark, {120.f, 0.f, 560.f}, {262.f, 0.f, 560.f}, 24.f, 20.f, 10);
	b.Box(Mat::WoodDark, {186.f, 0.f, 560.f}, {14.f, 44.f, 44.f}, {}, false);
	b.Box(Mat::WoodDark, {-222.f, 0.f, 150.f}, {10.f, 58.f, 96.f}, {-5.f, 0.f, 0.f}, false);
	b.Box(Mat::DeadBark, {-229.f, 0.f, 146.f}, {8.f, 46.f, 84.f}, {-5.f, 0.f, 0.f}, false);
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::WoodDark, {0.f, s * 200.f, 372.f}, {34.f, 10.f, 34.f}, {}, false); b.Box(Mat::PaperDim, {0.f, s * 206.f, 372.f}, {24.f, 8.f, 24.f}, {}, false); }
	Arc(b, Mat::Bronze, {240.f, 0.f, 300.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, 34.f, 20.f, 380.f, 3.f);
	for (int i = 0; i < 3; ++i) { const float a = 30.f + 120.f * static_cast<float>(i); Arc(b, Mat::Bronze, Vec3(238.f, 0.f, 300.f) + Vec3(0.f, std::cos(a * kDeg), std::sin(a * kDeg)) * 14.f, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, 13.f, a, a + 200.f, 2.4f); }
}
/** Four lattice sails in the plane of Y and Z. The origin is the hub. */
void MillSailsPiece(B& b)
{
	b.Tube(Mat::WoodDark, {-26.f, 0.f, 0.f}, {30.f, 0.f, 0.f}, 34.f, 30.f, 12);
	b.Ball(Mat::Bronze, {34.f, 0.f, 0.f}, {12.f, 20.f, 20.f}, 12, 8);
	for (int i = 0; i < 4; ++i)
	{
		const float a = 90.f * static_cast<float>(i) + 8.f;
		const Vec3 d(0.f, std::cos(a * kDeg), std::sin(a * kDeg)), s(0.f, -d.z, d.y);
		Beam(b, d * 16.f, d * 462.f, 8.f);
		for (int k = 0; k < 8; ++k) { const Vec3 c = d * (96.f + 50.f * static_cast<float>(k)); Beam(b, c - s * 10.f, c + s * 92.f + Vec3(-10.f, 0.f, 0.f), 3.2f); }
		for (const float w : {48.f, 90.f}) { Beam(b, d * 90.f + s * w + Vec3(-0.11f * w, 0.f, 0.f), d * 452.f + s * w + Vec3(-0.11f * w, 0.f, 0.f), 3.f); }
		// Old sailcloth, torn on the last arm.
		const float to = i == 3 ? 270.f : 448.f;
		b.Quad(Mat::Sail, d * 96.f + s * 6.f + Vec3(5.f, 0.f, 0.f), d * to + s * 8.f + Vec3(6.f, 0.f, 0.f), d * (to - (i == 3 ? 60.f : 6.f)) + s * 88.f + Vec3(-4.f, 0.f, 0.f), d * 98.f + s * 88.f + Vec3(-4.f, 0.f, 0.f), {1.f, 0.f, 0.f});
		b.Quad(Mat::Sail, d * 96.f + s * 6.f + Vec3(3.f, 0.f, 0.f), d * to + s * 8.f + Vec3(4.f, 0.f, 0.f), d * (to - (i == 3 ? 60.f : 6.f)) + s * 88.f + Vec3(-6.f, 0.f, 0.f), d * 98.f + s * 88.f + Vec3(-6.f, 0.f, 0.f), {-1.f, 0.f, 0.f});
	}
}
/** A bronze head on a stone post: rings that wait for a bolt. */
void BronzeSwitchPiece(B& b)
{
	Dressed(b, Mat::Stone, {0.f, 0.f, -40.f}, {42.f, 42.f, 58.f});
	b.Tube(Mat::StoneDark, {0.f, 0.f, 16.f}, {0.f, 0.f, 112.f}, 27.f, 21.f, 8, true, true, ST_Rough);
	b.Lathe(Mat::Bronze, {0.f, 0.f, 108.f}, {{24.f, 0.f}, {34.f, 6.f}, {34.f, 14.f}, {20.f, 22.f}, {12.f, 34.f}, {9.f, 44.f}}, 16);
	b.Ball(Mat::Bronze, {0.f, 0.f, 172.f}, {24.f, 24.f, 24.f}, 16, 12);
	for (const float t : {0.f, 60.f, 120.f}) { Arc(b, Mat::Bronze, {0.f, 0.f, 172.f}, YawDir(t), {0.f, 0.f, 1.f}, 38.f, 0.f, 360.f, 2.8f); }
	b.Tube(Mat::Gold, {0.f, 0.f, 194.f}, {0.f, 0.f, 236.f}, 4.f, 0.8f, 8);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::Bronze, {s * 20.f, 0.f, 120.f}, {s * 34.f, 0.f, -10.f}, 3.4f, 3.4f, 6); }
	Inlay(b, Mat::Gold, {{27.f, -7.f, 96.f}, {27.5f, 6.f, 74.f}, {28.f, -5.f, 68.f}, {28.6f, 8.f, 42.f}}, 1.8f);
	b.SolidBox({0.f, 0.f, 164.f}, {24.f, 24.f, 54.f}, {}, ST_NoClimb);
}
/** Two posts and a lintel round an opening of 3.2 by 3.1 metres. */
void GateFramePiece(B& b)
{
	for (const float s : {-1.f, 1.f})
	{
		Dressed(b, Mat::StoneMoss, {0.f, s * 194.f, 160.f - kDeep * 0.5f}, {38.f, 34.f, 160.f + kDeep * 0.5f});
		b.Box(Mat::Stone, {0.f, s * 194.f, 8.f}, {48.f, 44.f, 24.f}, {}, false);
		b.Box(Mat::Bronze, {0.f, s * 160.f, 160.f}, {9.f, 2.f, 156.f}, {}, false);
	}
	Dressed(b, Mat::Stone, {0.f, 0.f, 348.f}, {44.f, 244.f, 30.f});
	b.Box(Mat::WoodDark, {0.f, 0.f, 386.f}, {16.f, 226.f, 9.f}, {}, false);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodDark, {0.f, s * 150.f, 380.f}, {0.f, s * 150.f, 436.f}, 8.f, 8.f, 8); b.Tube(Mat::Bronze, {-15.f, s * 150.f, 430.f}, {15.f, s * 150.f, 430.f}, 20.f, 20.f, 14); }
	b.Tube(Mat::WoodDark, {0.f, -168.f, 430.f}, {0.f, 168.f, 430.f}, 6.f, 6.f, 8);
}
/** A lattice of timber and bronze, 3.2 metres wide. Nobody climbs it. */
void PortcullisPiece(B& b)
{
	for (int i = 0; i < 7; ++i)
	{
		const float y = -144.f + 48.f * static_cast<float>(i);
		Beam(b, {0.f, y, 6.f}, {0.f, y, 306.f}, 6.5f);
		b.Tube(Mat::Bronze, {0.f, y, 12.f}, {0.f, y, -14.f}, 8.f, 0.8f, 6);
	}
	for (int k = 0; k < 6; ++k)
	{
		const float z = 34.f + 50.f * static_cast<float>(k);
		Beam(b, {0.f, -158.f, z}, {0.f, 158.f, z}, 5.f);
		for (int i = 0; i < 7; ++i) { b.Ball(Mat::Bronze, {7.f, -144.f + 48.f * static_cast<float>(i), z}, {3.f, 5.f, 5.f}, 7, 5); b.Ball(Mat::Bronze, {-7.f, -144.f + 48.f * static_cast<float>(i), z}, {3.f, 5.f, 5.f}, 7, 5); }
	}
	b.SolidBox({0.f, 0.f, 152.f}, {9.f, 158.f, 158.f}, {}, ST_NoClimb);
}
/** Dry creepers across an opening, tied with red cloth as a warning. */
void VineCurtainPiece(B& b)
{
	Rng r(77u);
	for (int i = 0; i < 17; ++i)
	{
		const float y = -158.f + 19.6f * static_cast<float>(i);
		std::vector<B::Knot> path;
		for (int k = 0; k <= 6; ++k) { path.push_back({Vec3(r.R(-16.f, 16.f), y + r.R(-13.f, 13.f), 316.f - 54.f * static_cast<float>(k)), Lerp(5.2f, 2.6f, static_cast<float>(k) / 6.f)}); }
		b.Limb(i % 3 ? Mat::DeadBark : Mat::Bark, path, b.fine ? 7 : 4);
		for (int k = 0; k < (b.fine ? 9 : 3); ++k) { const B::Knot& n = path[static_cast<size_t>(r.I(6))]; Sheaf(b, r, n.p + Vec3(r.R(-12.f, 12.f), r.R(-12.f, 12.f), r.R(-24.f, 24.f)), r.R(13.f, 24.f)); }
	}
	for (int k = 0; k < 5; ++k)
	{
		const float z = 46.f + 60.f * static_cast<float>(k);
		b.Limb(Mat::DeadBark, {{{-8.f, -164.f, z + r.R(-20.f, 20.f)}, 4.f}, {{10.f, -50.f, z + r.R(-20.f, 20.f)}, 5.f}, {{-10.f, 60.f, z + r.R(-20.f, 20.f)}, 4.6f}, {{6.f, 164.f, z + r.R(-20.f, 20.f)}, 3.4f}}, b.fine ? 7 : 4);
	}
	for (const float y : {-88.f, 6.f, 96.f}) { b.Box(Mat::ClothRed, {19.f, y, 168.f + y * 0.2f}, {1.4f, 7.f, 30.f}, {4.f, 0.f, y * 0.12f}, false); b.Ball(Mat::ClothRed, {17.f, y, 202.f + y * 0.2f}, {6.f, 9.f, 7.f}, 8, 6); }
	b.SolidBox({0.f, 0.f, 156.f}, {16.f, 162.f, 162.f}, {}, ST_NoClimb);
}
/** A marker at the water's edge: a pale wave cut into dark stone. */
void FordPostPiece(B& b)
{
	Dressed(b, Mat::StoneDark, {0.f, 0.f, 50.f - 60.f}, {24.f, 34.f, 130.f});
	b.Box(Mat::Snow, {0.f, 0.f, 122.f}, {28.f, 38.f, 4.f}, {}, false);
	for (const float x : {-25.6f, 25.6f})
	{
		for (int k = 0; k < 3; ++k)
		{
			std::vector<Vec3> line;
			for (int i = 0; i <= 8; ++i) { const float y = -24.f + 6.f * static_cast<float>(i); line.push_back({x, y, 86.f - 17.f * static_cast<float>(k) + 5.f * std::sin(static_cast<float>(i) * 1.2f)}); }
			Inlay(b, Mat::Ice, line, 2.4f);
		}
	}
	b.Tube(Mat::Rope, {0.f, 0.f, 20.f}, {0.f, 0.f, 30.f}, 43.f, 43.f, 12);
	b.glows.push_back({{0.f, 0.f, 150.f}, 420.f, false, true});
}
/** One plate of river ice, 2 by 2.6 metres. The top is at zero. */
void IcePlate(B& b, bool cracked)
{
	Rng r(cracked ? 9u : 5u);
	const auto Rim = [&](float a) { const float c = std::fabs(std::cos(a * kDeg)), s = std::fabs(std::sin(a * kDeg)); return std::min(104.f / std::max(c, 0.01f), 134.f / std::max(s, 0.01f)) * r.R(0.93f, 1.f); };
	constexpr int n = 18;
	Vec3 rim[n];
	for (int i = 0; i < n; ++i) { const float a = 20.f * static_cast<float>(i); rim[i] = YawDir(a) * Rim(a); }
	const Vec3 heart(cracked ? 12.f : 0.f, cracked ? -18.f : 0.f, 0.f);
	for (int i = 0; i < n; ++i)
	{
		const Vec3 p = rim[i], q = rim[(i + 1) % n], low(0.f, 0.f, -26.f);
		// Broken ice drifts apart along the cracks.
		const Vec3 gap = cracked ? Norm((p + q) * 0.5f - heart) * (i % 3 == 0 ? 7.f : 3.f) + Vec3(0.f, 0.f, i % 4 == 1 ? -5.f : 0.f) : Vec3();
		b.Tri(Mat::Ice, heart + gap, p + gap, q + gap, {0.f, 0.f, 1.f});
		b.Tri(Mat::Ice, heart + low, p * 0.94f + low, q * 0.94f + low, {0.f, 0.f, -1.f});
		b.Quad(Mat::Ice, p + gap, q + gap, q * 0.94f + low, p * 0.94f + low, Flat(p + q));
		if (cracked && i % 2 == 0) { b.Limb(Mat::StoneDark, {{heart + gap + Vec3(0.f, 0.f, 1.f), 2.6f}, {Mix(heart, p, 0.5f) + Vec3(r.R(-9.f, 9.f), r.R(-9.f, 9.f), 1.2f), 2.f}, {p + Vec3(0.f, 0.f, 1.f), 1.f}}, 4); }
	}
	for (int i = 0; i < (cracked ? 4 : 7); ++i) { const Vec3 at = YawDir(r.R(0.f, 360.f)) * r.R(20.f, 90.f); b.Ball(Mat::Snow, at, {r.R(10.f, 26.f), r.R(8.f, 20.f), 2.f}, 8, 4); }
	b.SolidBox({0.f, 0.f, -14.f}, {104.f, 130.f, 14.f}, {}, ST_Ice);
}
/** Lashed logs with a low rail. The deck is at zero. */
void RaftPiece(B& b)
{
	for (int i = 0; i < 9; ++i) { const float y = -152.f + 38.f * static_cast<float>(i); b.Tube(Mat::Bark, {-250.f - 9.f * static_cast<float>(i % 3), y, -20.f}, {252.f + 7.f * static_cast<float>((i * 2) % 3), y, -20.f}, 20.f, 18.f, b.fine ? 12 : 7); }
	for (const float x : {-170.f, 0.f, 170.f}) { Beam(b, {x, -172.f, 4.f}, {x, 172.f, 4.f}, 7.f); for (int i = 0; i < 9; ++i) { b.Tube(Mat::Rope, {x - 9.f, -152.f + 38.f * static_cast<float>(i), -20.f}, {x + 9.f, -152.f + 38.f * static_cast<float>(i), -20.f}, 22.f, 22.f, 10); } }
	b.Tube(Mat::WoodDark, {-200.f, 0.f, -10.f}, {-200.f, 0.f, 210.f}, 9.f, 6.f, 8);
	b.Lantern({-200.f, 0.f, 196.f}, 0.7f);
	b.Tube(Mat::Rope, {232.f, -120.f, 4.f}, {244.f, -60.f, 12.f}, 4.f, 4.f, 6);
	b.SolidBox({0.f, 0.f, -14.f}, {256.f, 172.f, 18.f}, {}, ST_Rough);
}
/** A sunken plate with a mason's ring. It stays down only under stone. */
void StonePlatePiece(B& b)
{
	Dressed(b, Mat::StoneDark, {0.f, 0.f, -44.f}, {150.f, 150.f, 48.f});
	Dressed(b, Mat::Stone, {0.f, 0.f, 2.f}, {112.f, 112.f, 9.f});
	Arc(b, Mat::Bronze, {0.f, 0.f, 12.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 84.f, 0.f, 360.f, 3.f);
	for (int i = 0; i < 3; ++i) { b.Box(Mat::Bronze, {0.f, -44.f + 44.f * static_cast<float>(i), 12.f}, {i == 1 ? 34.f : 24.f, 15.f, 2.f}, {}, false); }
	for (int i = 0; i < 4; ++i) { const Vec3 d = YawDir(45.f + 90.f * static_cast<float>(i)); b.Ball(Mat::Bronze, d * 176.f + Vec3(0.f, 0.f, 4.f), {10.f, 10.f, 6.f}, 10, 6); }
}
/** A slab set across an opening, split from corner to corner. */
void CrackedSlabPiece(B& b)
{
	Dressed(b, Mat::Rock, {0.f, 0.f, 120.f}, {24.f, 160.f, 200.f}, {}, ST_NoClimb);
	Rng r(31u);
	for (const float x : {-25.f, 25.f})
	{
		std::vector<B::Knot> main;
		for (int i = 0; i <= 8; ++i) { const float t = static_cast<float>(i) / 8.f; main.push_back({Vec3(x, Lerp(-132.f, 118.f, t) + r.R(-20.f, 20.f), Lerp(18.f, 304.f, t) + r.R(-12.f, 12.f)), 3.6f}); }
		b.Limb(Mat::Ink, main, 5);
		for (int i = 0; i < 5; ++i) { const Vec3 at = main[static_cast<size_t>(1 + i)].p, d(0.f, r.R(-1.f, 1.f), r.R(-1.f, 1.f)); b.Limb(Mat::Ink, {{at, 2.6f}, {at + d * 46.f, 1.8f}, {at + d * 84.f + Vec3(0.f, 14.f, -9.f), 0.8f}}, 4); }
	}
	for (int i = 0; i < 6; ++i) { b.Boulder(Mat::Rock, Vec3(r.R(34.f, 64.f), r.R(-140.f, 140.f), 4.f), {r.R(8.f, 18.f), r.R(8.f, 18.f), r.R(6.f, 12.f)}, 40u + static_cast<uint32_t>(i), 8, 6); }
}
/** Six metres of bank too smooth to climb, and the great root's crown above it. Its face looks along +X. */
void RootBankPiece(B& b)
{
	if (b.fine) { b.Craggy(Mat::Rock, {-270.f, 0.f, 200.f}, {270.f, 300.f, 420.f}, {}, 1.1f); } else { b.Box(Mat::Rock, {-270.f, 0.f, 200.f}, {270.f, 300.f, 420.f}, {}, false); }
	b.SolidBox({-270.f, 0.f, 200.f}, {270.f, 300.f, 420.f}, {}, ST_NoClimb);
	b.Box(Mat::Grass, {-270.f, 0.f, 618.f}, {262.f, 292.f, 6.f}, {}, false);
	Rng r(12u);
	for (int i = 0; i < 9; ++i) { const float y = r.R(-250.f, 250.f); Root(b, r, {{{-r.R(60.f, 260.f), y, 640.f}, 22.f}, {{-30.f, y * 0.8f, 646.f}, 18.f}, {{12.f, y * 0.7f, 600.f}, 13.f}, {{16.f, y * 0.66f, 600.f - r.R(40.f, 130.f)}, 5.f}}, b.fine ? 3 : 0); }
	for (int i = 0; i < (b.fine ? 26 : 8); ++i) { Tuft(b, r, {r.R(-500.f, -20.f), r.R(-270.f, 270.f), 624.f}, 40.f, 46.f, 3); }
}
/** The root itself, coiled out of reach or let down. The origin is the foot of the bank. */
void RootPiece(B& b, bool down)
{
	Rng r(down ? 21u : 22u);
	for (int i = 0; i < 3; ++i)
	{
		const float y = -26.f + 26.f * static_cast<float>(i);
		std::vector<B::Knot> path = {{{-70.f, y * 2.f, 648.f}, 24.f}, {{8.f, y * 1.4f, 640.f}, 20.f}, {{26.f, y, 580.f}, 17.f}};
		if (down) { for (int k = 0; k < 9; ++k) { const float t = static_cast<float>(k) / 8.f; path.push_back({{24.f + 9.f * std::sin(t * 9.f + y), y * (1.f - 0.3f * t) + 13.f * std::sin(t * 7.f + static_cast<float>(i) * 2.f), Lerp(520.f, 26.f, t)}, Lerp(16.f, 8.f, t)}); } }
		else { for (int k = 0; k < 7; ++k) { const float a = 70.f * static_cast<float>(k) + 40.f * static_cast<float>(i), q = 46.f - 4.f * static_cast<float>(k); path.push_back({{38.f + q * 0.5f * std::cos(a * kDeg), y + q * std::sin(a * kDeg), 520.f - 13.f * static_cast<float>(k)}, Lerp(15.f, 6.f, static_cast<float>(k) / 6.f)}); } }
		Root(b, r, path, b.fine ? (down ? 9 : 5) : 1);
	}
	if (down) { b.SolidBox({22.f, 0.f, 330.f}, {22.f, 46.f, 300.f}, {}, ST_Rough); }
	else { b.Ball(Mat::SpiritGold, {58.f, 0.f, 436.f}, {5.f, 5.f, 7.f}, 8, 6); }
}
/** A bronze eye on a tripod. Its glass waits for light from anywhere. */
void LensStandPiece(B& b)
{
	Dressed(b, Mat::Stone, {0.f, 0.f, -36.f}, {60.f, 60.f, 46.f});
	for (int i = 0; i < 3; ++i) { const Vec3 d = YawDir(120.f * static_cast<float>(i) + 60.f); b.Limb(Mat::Bronze, {{d * 48.f + Vec3(0.f, 0.f, 8.f), 5.f}, {d * 30.f + Vec3(0.f, 0.f, 60.f), 4.2f}, {d * 10.f + Vec3(0.f, 0.f, 112.f), 4.6f}}, 8); b.Ball(Mat::Bronze, d * 49.f + Vec3(0.f, 0.f, 11.f), {8.f, 8.f, 5.f}, 8, 6); }
	b.Ball(Mat::Bronze, {0.f, 0.f, 116.f}, {13.f, 13.f, 10.f}, 10, 8);
	for (const float x : {-5.f, 5.f}) { Arc(b, Mat::Bronze, {x, 0.f, 172.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, 48.f, 0.f, 360.f, 4.6f); }
	b.Ball(Mat::Porcelain, {0.f, 0.f, 172.f}, {11.f, 44.f, 44.f}, 18, 12);
	for (int i = 0; i < 8; ++i) { const float a = 45.f * static_cast<float>(i) * kDeg; const Vec3 d(0.f, std::cos(a), std::sin(a)); b.Tube(Mat::Gold, Vec3(0.f, 0.f, 172.f) + d * 53.f, Vec3(0.f, 0.f, 172.f) + d * 66.f, 3.f, 1.f, 6); }
	b.SolidBox({0.f, 0.f, 108.f}, {30.f, 48.f, 110.f}, {}, ST_NoClimb);
}
/** A block that rises out of the ground, with a worn step on each long side. */
void StoneStepPiece(B& b)
{
	Dressed(b, Mat::Stone, {0.f, 0.f, -110.f}, {150.f, 150.f, 110.f});
	b.Box(Mat::StoneDark, {0.f, 0.f, -20.f}, {154.f, 154.f, 9.f}, {}, false);
	Arc(b, Mat::Bronze, {0.f, 0.f, 1.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 96.f, 0.f, 360.f, 3.f);
	for (int i = 0; i < 4; ++i) { const Vec3 d = YawDir(90.f * static_cast<float>(i)); b.Tube(Mat::Bronze, d * 152.f + Vec3(0.f, 0.f, -60.f), d * 158.f + Vec3(0.f, 0.f, -60.f), 22.f, 22.f, 14); }
}
/** A tall stump of rock with an old store on top. Its stair is gone, but the sides can be climbed. */
void LoftPiece(B& b)
{
	if (b.fine) { b.Craggy(Mat::Rock, {0.f, 0.f, 30.f}, {334.f, 334.f, 440.f}, {}, 1.0f); }
	else { b.Box(Mat::Rock, {0.f, 0.f, 30.f}, {334.f, 334.f, 440.f}, {}, false); }
	b.SolidBox({0.f, 0.f, 30.f}, {334.f, 334.f, 440.f}, {}, ST_Rough);
	Dressed(b, Mat::Stone, {0.f, 0.f, 472.f}, {326.f, 326.f, 16.f});
	// What is left of a small roof at the back.
	for (const float s : {-1.f, 1.f})
	{
		b.Tube(Mat::StoneMoss, {-250.f, s * 236.f, 486.f}, {-250.f, s * 236.f, 520.f}, 26.f, 26.f, 10);
		Beam(b, {-250.f, s * 236.f, 510.f}, {-250.f, s * 236.f, s > 0.f ? 742.f : 690.f}, 13.f);
		b.SolidBox({-250.f, s * 236.f, 610.f}, {15.f, 15.f, 124.f}, {}, ST_NoClimb);
	}
	Beam(b, {-250.f, -262.f, 696.f}, {-250.f, 262.f, 748.f}, 12.f);
	for (int i = 0; i < 7; ++i) { const float y = -210.f + 70.f * static_cast<float>(i); Beam(b, {-262.f, y, 712.f + y * 0.1f}, {-150.f - 22.f * static_cast<float>(i % 3), y + 6.f, 690.f + y * 0.1f}, 5.f); }
	// The stub of the stair that used to be here.
	Dressed(b, Mat::StoneMoss, {356.f, 0.f, 420.f}, {34.f, 92.f, 44.f}, {4.f, 0.f, 3.f});
}
/** The stone a field trial starts from: a tall slab with a ring let into it. */
void FieldStonePiece(B& b)
{
	Dressed(b, Mat::StoneDark, {0.f, 0.f, -20.f}, {70.f, 84.f, 36.f});
	Dressed(b, Mat::Rock, {0.f, 0.f, 108.f}, {22.f, 52.f, 104.f}, {0.f, 0.f, 0.f}, ST_NoClimb);
	for (const float x : {-24.f, 24.f})
	{
		Arc(b, Mat::Gold, {x, 0.f, 140.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, 34.f, 0.f, 360.f, 2.6f);
		for (int i = 0; i < 8; ++i) { const float a = 45.f * static_cast<float>(i) * kDeg; b.Ball(Mat::Gold, Vec3(x, std::cos(a) * 34.f, 140.f + std::sin(a) * 34.f), {3.f, 5.f, 5.f}, 8, 6); }
		Inlay(b, Mat::Gold, {{x, -20.f, 62.f}, {x, 20.f, 62.f}}, 2.f); Inlay(b, Mat::Gold, {{x, -14.f, 50.f}, {x, 14.f, 50.f}}, 1.6f);
	}
	b.Tube(Mat::Rope, {0.f, 0.f, 18.f}, {0.f, 0.f, 26.f}, 60.f, 60.f, 10);
}

// --- The far shore's sources ----------------------------------------------------------------------------------------
/** Reed Delta: a wheel that still turns water nobody asked for. */
void MillWheelPiece(B& b)
{
	for (const float s : {-1.f, 1.f}) { Dressed(b, Mat::StoneMoss, {0.f, s * 110.f, 90.f - 100.f}, {90.f, 32.f, 220.f}); Beam(b, {0.f, s * 110.f, 205.f}, {0.f, s * 110.f, 286.f}, 15.f); }
	b.Tube(Mat::WoodDark, {0.f, -150.f, 260.f}, {0.f, 150.f, 260.f}, 17.f, 17.f, 12);
	for (const float y : {-44.f, 44.f})
	{
		for (const float r : {232.f, 190.f}) { Arc(b, Mat::WoodDark, {0.f, y, 260.f}, {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, r, 0.f, 360.f, 9.f); }
		for (int i = 0; i < 8; ++i) { const float a = 45.f * static_cast<float>(i) * kDeg; Beam(b, {0.f, y, 260.f}, Vec3(std::cos(a) * 232.f, y, 260.f + std::sin(a) * 232.f), 6.f); }
	}
	for (int i = 0; i < 16; ++i)
	{
		const float a = 22.5f * static_cast<float>(i);
		const Vec3 d(std::cos(a * kDeg), 0.f, std::sin(a * kDeg));
		b.Box(Mat::WoodDark, Vec3(0.f, 0.f, 260.f) + d * 216.f, {25.f, 46.f, 3.f}, {a, 0.f, 0.f}, false);
	}
	// The race under it, and the water it lifts.
	b.Box(Mat::Stone, {0.f, 0.f, -30.f}, {320.f, 74.f, 40.f}, {}, true, ST_Rough);
	b.Box(Mat::Water, {0.f, 0.f, 12.f}, {310.f, 56.f, 3.f}, {}, false);
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::StoneMoss, {0.f, s * 68.f, 16.f}, {320.f, 9.f, 14.f}, {}, true, ST_Rough); }
	b.SolidHull({{-230.f, -50.f, 30.f}, {230.f, -50.f, 30.f}, {230.f, 50.f, 30.f}, {-230.f, 50.f, 30.f}, {-120.f, -50.f, 490.f}, {120.f, -50.f, 490.f}, {120.f, 50.f, 490.f}, {-120.f, 50.f, 490.f}, {-232.f, 0.f, 260.f}, {232.f, 0.f, 260.f}}, ST_NoClimb);
	b.glows.push_back({{260.f, 0.f, 90.f}, 900.f, false, true});
}
/** Basalt March: the stone the quarry lift was carrying when everyone went home. */
void LiftStonePiece(B& b)
{
	for (const float s : {-1.f, 1.f})
	{
		Beam(b, {-150.f, s * 170.f, -60.f}, {0.f, s * 26.f, 560.f}, 14.f); Beam(b, {150.f, s * 170.f, -60.f}, {0.f, s * 26.f, 560.f}, 14.f);
		Beam(b, {-112.f, s * 134.f, 96.f}, {112.f, s * 134.f, 96.f}, 9.f);
		for (const float x : {-1.f, 1.f}) { b.SolidHull({{x * 164.f, s * 184.f, -60.f}, {x * 136.f, s * 156.f, -60.f}, {x * 14.f, s * 40.f, 560.f}, {x * -14.f, s * 12.f, 560.f}, {x * 164.f, s * 156.f, -60.f}, {x * 136.f, s * 184.f, -60.f}}, ST_NoClimb); }
	}
	b.Tube(Mat::WoodDark, {0.f, -60.f, 556.f}, {0.f, 60.f, 556.f}, 16.f, 16.f, 12);
	b.Tube(Mat::Bronze, {0.f, -14.f, 528.f}, {0.f, 14.f, 528.f}, 32.f, 32.f, 16);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::Rope, {s * 20.f, 0.f, 520.f}, {s * 60.f, 0.f, 262.f}, 4.f, 4.f, 7); }
	if (b.fine) { b.Craggy(Mat::Basalt, {0.f, 0.f, 190.f}, {82.f, 82.f, 72.f}, {0.f, 14.f, 0.f}, 1.1f); } else { b.Box(Mat::Basalt, {0.f, 0.f, 190.f}, {82.f, 82.f, 72.f}, {0.f, 14.f, 0.f}, false); }
	b.SolidBox({0.f, 0.f, 190.f}, {82.f, 82.f, 72.f}, {0.f, 14.f, 0.f}, ST_NoClimb);
	for (const float x : {-84.f, 84.f}) { b.Tube(Mat::Rope, {x, 0.f, 116.f}, {x, 0.f, 264.f}, 4.4f, 4.4f, 7); }
	Arc(b, Mat::SpiritGold, {86.f, 21.f, 190.f}, YawDir(104.f), {0.f, 0.f, 1.f}, 36.f, 0.f, 360.f, 3.f);
	Dressed(b, Mat::StoneDark, {0.f, 0.f, -30.f}, {110.f, 110.f, 44.f});
	b.glows.push_back({{140.f, 30.f, 190.f}, 700.f, false});
}
/** Orchard of Names: a well a tree has grown through. */
void OrchardWellPiece(B& b)
{
	b.Lathe(Mat::StoneMoss, {0.f, 0.f, -40.f}, {{150.f, 0.f}, {146.f, 60.f}, {150.f, 108.f}, {140.f, 122.f}, {112.f, 122.f}, {106.f, 108.f}, {106.f, 40.f}}, 20);
	b.Lathe(Mat::Water, {0.f, 0.f, 30.f}, {{108.f, 0.f}, {0.5f, 1.f}}, 20);
	for (int i = 0; i < 10; ++i) { const Vec3 p = YawDir(36.f * static_cast<float>(i)), q = YawDir(36.f * static_cast<float>(i + 1)); b.SolidHull({p * 150.f - Vec3(0.f, 0.f, 40.f), q * 150.f - Vec3(0.f, 0.f, 40.f), p * 104.f - Vec3(0.f, 0.f, 40.f), q * 104.f - Vec3(0.f, 0.f, 40.f), p * 150.f + Vec3(0.f, 0.f, 82.f), q * 150.f + Vec3(0.f, 0.f, 82.f), p * 104.f + Vec3(0.f, 0.f, 82.f), q * 104.f + Vec3(0.f, 0.f, 82.f)}, ST_Rough); }
	Rng r(64u);
	for (int i = 0; i < 6; ++i)
	{
		const float a = 60.f * static_cast<float>(i) + r.R(-14.f, 14.f);
		const Vec3 d = YawDir(a), s = YawRight(a);
		Root(b, r, {{d * 196.f + Vec3(0.f, 0.f, -20.f), 17.f}, {d * 164.f + s * 20.f + Vec3(0.f, 0.f, 92.f), 14.f}, {d * 120.f + Vec3(0.f, 0.f, 190.f), 13.f}, {d * 46.f - s * 24.f + Vec3(0.f, 0.f, 290.f), 12.f}, {s * 20.f + Vec3(0.f, 0.f, 376.f + 16.f * static_cast<float>(i % 3)), 10.f}}, b.fine ? 5 : 1);
	}
	for (int i = 0; i < (b.fine ? 90 : 14); ++i) { const Vec3 d = YawDir(r.R(0.f, 360.f)) * (150.f * std::sqrt(r.F())); Sheaf(b, r, d + Vec3(0.f, 0.f, 390.f + 84.f * (1.f - Len2D(d) / 160.f) * r.R(0.3f, 1.f)), r.R(20.f, 36.f)); }
	for (int i = 0; i < 7; ++i) { const Vec3 d = YawDir(51.f * static_cast<float>(i)) * r.R(60.f, 120.f); const float z = r.R(230.f, 280.f); b.Tube(Mat::Rope, d + Vec3(0.f, 0.f, 380.f), d + Vec3(0.f, 0.f, z), 1.f, 1.f, 5); b.Box(Mat::PaperDim, d + Vec3(0.f, 0.f, z - 20.f), {1.f, 7.f, 21.f}, {0.f, 40.f * static_cast<float>(i), 0.f}, false); }
	b.SolidHull({{-90.f, -90.f, 300.f}, {90.f, -90.f, 300.f}, {90.f, 90.f, 300.f}, {-90.f, 90.f, 300.f}, {-60.f, -60.f, 440.f}, {60.f, -60.f, 440.f}, {60.f, 60.f, 440.f}, {-60.f, 60.f, 440.f}}, ST_NoClimb);
	b.glows.push_back({{0.f, 0.f, 120.f}, 800.f, false});
}
/** Mirror Coast: a coast light with its lamp room open to the sea. */
void LampTowerPiece(B& b)
{
	b.Tube(Mat::Stone, {0.f, 0.f, -kDeep}, {0.f, 0.f, 60.f}, 262.f, 250.f, 16, true, true, ST_Rough);
	b.Tube(Mat::Plaster, {0.f, 0.f, 60.f}, {0.f, 0.f, 760.f}, 206.f, 150.f, 20, true, true, ST_Rough);
	for (const float z : {200.f, 420.f, 640.f}) { const float r = Lerp(206.f, 150.f, (z - 60.f) / 700.f); b.Tube(Mat::StoneDark, {0.f, 0.f, z - 14.f}, {0.f, 0.f, z + 14.f}, r + 5.f, r + 4.f, 20); }
	b.Tube(Mat::Stone, {0.f, 0.f, 760.f}, {0.f, 0.f, 786.f}, 208.f, 214.f, 20, true, true, ST_Rough);
	for (int i = 0; i < 8; ++i) { const Vec3 d = YawDir(45.f * static_cast<float>(i)); b.Tube(Mat::Bronze, d * 116.f + Vec3(0.f, 0.f, 786.f), d * 116.f + Vec3(0.f, 0.f, 990.f), 6.f, 6.f, 8); b.Tube(Mat::WoodDark, d * 200.f + Vec3(0.f, 0.f, 786.f), d * 200.f + Vec3(0.f, 0.f, 868.f), 5.f, 5.f, 6); }
	for (const float z : {828.f, 868.f}) { Arc(b, Mat::WoodDark, {0.f, 0.f, z}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 200.f, 0.f, 360.f, 4.f); }
	b.Lathe(Mat::RoofTile, {0.f, 0.f, 984.f}, {{168.f, 0.f}, {150.f, 14.f}, {96.f, 58.f}, {34.f, 120.f}, {0.5f, 146.f}}, 20);
	b.Ball(Mat::Gold, {0.f, 0.f, 1140.f}, {14.f, 14.f, 20.f}, 10, 8);
	b.Lathe(Mat::Bronze, {0.f, 0.f, 786.f}, {{60.f, 0.f}, {40.f, 18.f}, {26.f, 40.f}, {50.f, 60.f}, {54.f, 66.f}}, 16);
	b.Ball(Mat::LanternGlow, {0.f, 0.f, 890.f}, {40.f, 40.f, 46.f}, 16, 12);
	b.Box(Mat::WoodDark, {198.f, 0.f, 150.f}, {12.f, 56.f, 92.f}, {4.6f, 0.f, 0.f}, false);
	Arc(b, Mat::Gold, {214.f, 0.f, 270.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, 26.f, 0.f, 360.f, 3.f);
	for (int i = 0; i < 8; ++i) { const float a = 45.f * static_cast<float>(i) * kDeg; b.Tube(Mat::Gold, Vec3(214.f, std::cos(a) * 32.f, 270.f + std::sin(a) * 32.f), Vec3(214.f, std::cos(a) * 46.f, 270.f + std::sin(a) * 46.f), 2.4f, 1.f, 6); }
	b.SolidHull({{-150.f, -150.f, 984.f}, {150.f, -150.f, 984.f}, {150.f, 150.f, 984.f}, {-150.f, 150.f, 984.f}, {0.f, 0.f, 1130.f}}, ST_Rough);
	b.glows.push_back({{0.f, 0.f, 890.f}, 2600.f, false}); b.glows.push_back({{260.f, 0.f, 200.f}, 700.f, false});
}

// --- What the powers put up ------------------------------------------------------------------------------------------
/** One slab of a rampart, 1.1 metres wide. Its foot goes into the ground. */
void RampartPiece(B& b, bool ice)
{
	const Mat m = ice ? Mat::Ice : Mat::Rock;
	if (b.fine) { b.Craggy(m, {0.f, 0.f, 70.f}, {24.f, 57.f, 140.f}, {}, ice ? 1.2f : 1.7f); } else { b.Box(m, {0.f, 0.f, 70.f}, {22.f, 55.f, 140.f}, {}, false); }
	b.SolidBox({0.f, 0.f, 70.f}, {22.f, 55.f, 140.f}, {}, ST_NoClimb);
	Rng r(ice ? 3u : 8u);
	if (ice) { for (int i = 0; i < 7; ++i) { const float y = -48.f + 16.f * static_cast<float>(i); b.Tube(Mat::Ice, {r.R(-8.f, 8.f), y, 196.f}, {r.R(-12.f, 12.f), y + r.R(-7.f, 7.f), 216.f + r.R(0.f, 34.f)}, 9.f, 0.8f, 6); } return; }
	Inlay(b, Mat::SpiritGold, {{27.f, -30.f, 150.f}, {28.f, 4.f, 158.f}, {28.f, 26.f, 132.f}, {28.f, 6.f, 104.f}, {27.f, -24.f, 116.f}}, 3.f);
	for (int i = 0; i < 6; ++i) { b.Boulder(Mat::Rock, Vec3(r.P(0.5f) ? 34.f : -34.f, r.R(-52.f, 52.f), 3.f), {r.R(9.f, 17.f), r.R(9.f, 17.f), r.R(7.f, 12.f)}, 70u + static_cast<uint32_t>(i), 8, 6); }
}
/** Knee-high thorns, 4.2 metres along Y. Nothing solid: feet avoid it by themselves. */
void BrambleHedgePiece(B& b)
{
	Rng r(19u);
	for (int i = 0; i < 24; ++i)
	{
		const float y = -206.f + 18.f * static_cast<float>(i);
		std::vector<B::Knot> path = {{{r.R(-16.f, 16.f), y, -12.f}, 5.f}};
		for (int k = 1; k <= 5; ++k) { const float t = static_cast<float>(k) / 5.f; path.push_back({{r.R(-34.f, 34.f), y + r.R(-46.f, 46.f), 84.f * std::sin(t * kPi * 0.85f) + r.R(-4.f, 10.f)}, Lerp(4.8f, 1.6f, t)}); }
		b.Limb(i % 2 ? Mat::Bark : Mat::DeadBark, path, b.fine ? 6 : 4);
		for (int k = 0; k < (b.fine ? 10 : 3); ++k)
		{
			const size_t s = static_cast<size_t>(r.I(5));
			const Vec3 at = Mix(path[s].p, path[s + 1].p, r.F()), d = Norm(Vec3(r.R(-1.f, 1.f), r.R(-1.f, 1.f), r.R(-0.2f, 1.f)));
			b.Tube(Mat::Rope, at, at + d * r.R(9.f, 15.f), 1.5f, 0.2f, 4);
		}
		if (i % 2 == 0) { Sheaf(b, r, path[3].p, r.R(11.f, 18.f)); }
	}
}
/** A stoppered jar with a dark run down its side. */
void OilJarPiece(B& b)
{
	b.Lathe(Mat::StoneDark, {0.f, 0.f, -4.f}, {{20.f, 0.f}, {31.f, 18.f}, {34.f, 40.f}, {28.f, 62.f}, {17.f, 74.f}, {15.f, 82.f}, {20.f, 88.f}, {20.f, 92.f}, {8.f, 92.f}}, 18);
	b.Lathe(Mat::ClothRed, {0.f, 0.f, 86.f}, {{18.f, 0.f}, {15.f, 7.f}, {5.f, 12.f}, {0.5f, 13.f}}, 12);
	b.Limb(Mat::Ink, {{{20.f, 4.f, 84.f}, 3.6f}, {{30.f, 6.f, 58.f}, 4.4f}, {{35.f, 5.f, 34.f}, 3.f}}, 6);
	b.Tube(Mat::Rope, {0.f, 0.f, 70.f}, {0.f, 0.f, 76.f}, 20.f, 19.f, 12);
	b.SolidBox({0.f, 0.f, 42.f}, {26.f, 26.f, 46.f}, {}, ST_NoClimb);
}
void IceSlabPiece(B& b) { IcePlate(b, false); }
void IceCrackedPiece(B& b) { IcePlate(b, true); }
} // namespace ab
