#include "FarKit.h"

// The Orchard of Names: fruit trees that carry tablets, the great tree and its roots, and what the city left between them.
namespace ab
{
using namespace farkit;
namespace
{
using B = Builder;

/** A strip of bark planed flat, a red cord round the trunk, and the name. */
void NameBand(B& b, Rng& r, float rad, float z)
{
	b.Box(Mat::DeadBark, {rad * 0.90f, 0.f, z}, {rad * 0.16f + 2.f, rad * 0.55f, 26.f}, {}, false);
	if (b.fine) { for (int i = 0; i < 4; ++i) { b.Bevel(Mat::Ink, {rad * 1.06f + 2.4f, r.R(-3.f, 3.f), z + 16.f - 10.f * F(i)}, {0.4f, r.R(4.f, 9.f), r.R(0.9f, 1.6f)}, {0.f, 0.f, r.R(-24.f, 24.f)}, 0.1f); } }
	b.Tube(Mat::ClothRed, {0.f, 0.f, z + 34.f}, {0.f, 0.f, z + 38.f}, rad * 1.10f, rad * 1.10f, b.fine ? 24 : 8);
	Tablet(b, r, {rad * 1.12f, -rad * 0.4f, z + 34.f}, YawDir(-22.f), 0.8f, 12.f);
}
/** Crown for the plain mesh: boughs with loose handfuls of leaves. */
void PlainCrown(B& b, Rng& r, Mat leaf, const Vec3& fork, int limbs, float low, float high, float wide, int cards)
{
	for (int i = 0; i < limbs; ++i)
	{
		const Vec3 e = fork + YawDir(360.f * F(i) / F(limbs) + r.R(-20.f, 20.f)) * (wide * r.R(0.55f, 0.95f)) + Vec3(0.f, 0.f, r.R(low, high));
		b.Tube(Mat::Bark, fork, e, 15.f, 4.f, 5);
		Cloud(b, r, leaf, e, wide * 0.5f, cards, 46.f, fork + Vec3(0.f, 0.f, 60.f));
	}
}
} // namespace

/** Plum, in flower whatever the month. Its trunk leans and forks low. */
void NameTreePiece(B& b)
{
	b.SolidBox({4.f, 0.f, 90.f}, {30.f, 28.f, 150.f}, {}, ST_Rough);
	Rng r(311u);
	const Vec3 fork(26.f, -14.f, 196.f);
	NameBand(b, r, 33.f, 104.f);
	if (!b.fine) { b.Tube(Mat::Bark, {0.f, 0.f, -100.f}, fork, 40.f, 27.f, 8); PlainCrown(b, r, Mat::Blossom, fork, 6, 90.f, 260.f, 300.f, 24); return; }
	b.Limb(Mat::Bark, {{{0.f, 0.f, -100.f}, 42.f}, {{-5.f, 3.f, 20.f}, 36.f}, {{2.f, 4.f, 100.f}, 31.f}, {{16.f, -6.f, 160.f}, 29.f}, {fork, 27.f}}, 22);
	kit::Roots(b, r, Mat::Bark, 34.f);
	for (int i = 0; i < 6; ++i) { kit::Grow(b, r, fork - Vec3(0.f, 0.f, 12.f), Norm(YawDir(60.f * F(i) + r.R(-16.f, 16.f)) + Vec3(0.f, 0.f, r.R(0.32f, 0.95f))), r.R(140.f, 190.f), r.R(10.f, 15.f), 3, Mat::Bark, Mat::Blossom, fork + Vec3(0.f, 0.f, 90.f)); }
	for (int i = 0; i < 5; ++i) { Tablet(b, r, fork + YawDir(70.f * F(i) + 20.f) * r.R(120.f, 210.f) + Vec3(0.f, 0.f, r.R(70.f, 110.f)), YawDir(r.R(0.f, 360.f)), 0.8f, r.R(24.f, 50.f)); }
}
/** Low and broad, heavy with fruit, its longest bough propped up as an orchard keeper would. */
void FruitTreePiece(B& b)
{
	b.SolidBox({0.f, 0.f, 80.f}, {34.f, 34.f, 140.f}, {}, ST_Rough);
	Rng r(733u);
	const Vec3 fork(-12.f, 10.f, 150.f);
	NameBand(b, r, 38.f, 86.f);
	for (const Vec3& p : {Vec3(230.f, 70.f, 236.f), Vec3(-190.f, -180.f, 222.f)}) { b.Tube(Mat::DeadBark, {p.x * 1.12f, p.y * 1.12f, -20.f}, p, 5.5f, 5.f, b.fine ? 10 : 5); }
	const auto Fruit = [&](const Vec3& c, float wide, int n) { for (int i = 0; i < n; ++i) { const Vec3 at = c + YawDir(r.R(0.f, 360.f)) * (wide * std::sqrt(r.F())) + Vec3(0.f, 0.f, r.R(-70.f, 30.f)); b.Ball(r.P(0.8f) ? Mat::ClothRed : Mat::Gold, at, {6.f, 6.f, 5.6f}, b.fine ? 10 : 5, b.fine ? 7 : 3); } };
	if (!b.fine) { b.Tube(Mat::Bark, {0.f, 0.f, -100.f}, fork, 44.f, 31.f, 8); PlainCrown(b, r, Mat::Leaf, fork, 6, 40.f, 170.f, 330.f, 22); Fruit(fork + Vec3(0.f, 0.f, 80.f), 300.f, 16); return; }
	b.Limb(Mat::Bark, {{{0.f, 0.f, -100.f}, 46.f}, {{4.f, 0.f, 10.f}, 41.f}, {{0.f, 5.f, 80.f}, 37.f}, {fork, 32.f}}, 22);
	kit::Roots(b, r, Mat::Bark, 38.f);
	for (int i = 0; i < 7; ++i) { kit::Grow(b, r, fork - Vec3(0.f, 0.f, 10.f), Norm(YawDir(51.4f * F(i) + r.R(-14.f, 14.f)) + Vec3(0.f, 0.f, r.R(0.16f, 0.62f))), r.R(150.f, 200.f), r.R(10.f, 15.f), 3, Mat::Bark, Mat::Leaf, fork + Vec3(0.f, 0.f, 40.f)); }
	Fruit(fork + Vec3(0.f, 0.f, 90.f), 330.f, 60);
}

/** The tree the city was given to. Hollow at the foot, a floor in its fork, 55 m to the top of the crown. */
void GreatTreePiece(B& b)
{
	Rng r(90210u);
	constexpr float kFork = 2900.f;
	const auto Reach = [](float z) { return Lerp(760.f, 310.f, std::pow(Clamp01(z / kFork), 0.55f)); };
	const auto Thick = [](float z) { return Lerp(250.f, 128.f, std::pow(Clamp01(z / kFork), 0.7f)); };
	// Ten stems grown into one. The first is missing at the foot, and that is the way in.
	for (int i = 0; i < 10; ++i)
	{
		std::vector<B::Knot> path;
		const float a0 = 36.f * F(i), swing = r.R(-8.f, 8.f);
		if (i > 0) { for (const float k : {3.2f, 2.35f, 1.6f}) { path.push_back({YawDir(a0 + swing * k) * (760.f * k) + Vec3(0.f, 0.f, k > 3.f ? -140.f : k > 2.f ? 0.f : 90.f), k > 3.f ? 40.f : k > 2.f ? 105.f : 175.f}); } }
		else { path.push_back({YawDir(30.f) * 690.f + Vec3(0.f, 0.f, 380.f), 120.f}); }
		const int n = b.fine ? 16 : 7;
		for (int k = 0; k <= n; ++k)
		{
			const float z = Lerp(i > 0 ? 240.f : 640.f, kFork + 60.f, F(k) / F(n));
			path.push_back({YawDir(a0 + 95.f * std::max(0.f, z - 520.f) / kFork + swing * std::sin(z * 0.004f)) * Reach(z) + Vec3(0.f, 0.f, z), Thick(z)});
		}
		b.Limb(Mat::Bark, path, b.fine ? 24 : 7);
	}
	b.Tube(Mat::Bark, {0.f, 0.f, 600.f}, {0.f, 0.f, kFork}, 640.f, 250.f, b.fine ? 32 : 10);
	// Inside: a floor of names. Every tablet that could not be read was brought here.
	b.Tube(Mat::StoneMoss, {0.f, 0.f, -kDeep}, {0.f, 0.f, 6.f}, 620.f, 620.f, b.fine ? 32 : 10);
	Prism(b, {0.f, 0.f, -kDeep}, 620.f, 620.f, kDeep + 6.f, 8);
	b.Box(Mat::StoneMoss, {720.f, 0.f, -kDeep * 0.5f + 3.f}, {260.f, 190.f, kDeep * 0.5f + 3.f}, {}, true, ST_Rough);
	b.Tube(Mat::Stone, {-250.f, 0.f, 0.f}, {-250.f, 0.f, 92.f}, 96.f, 82.f, b.fine ? 20 : 8, true);
	b.Lantern({0.f, 0.f, 520.f}, 2.2f); b.Lantern({-180.f, 260.f, 470.f}, 1.3f); b.Lantern({-160.f, -270.f, 440.f}, 1.3f);
	for (int i = 0; i < 44; ++i) { const Vec3 d = YawDir(50.f + 260.f * F(i) / 43.f); Tablet(b, r, d * r.R(420.f, 560.f) + Vec3(0.f, 0.f, 560.f), -d, 1.5f, r.R(120.f, 380.f)); }
	// Solids: the ring round the hollow, then the trunk in two lengths.
	for (int i = 1; i < 10; ++i) { const float a = 36.f * F(i); const Vec3 d = YawDir(a); b.SolidBox(d * 770.f + Vec3(0.f, 0.f, 80.f), {240.f, 262.f, 500.f}, {0.f, a, 0.f}, ST_Rough); }
	Prism(b, {0.f, 0.f, 560.f}, 800.f, 610.f, 1000.f, 6); Prism(b, {0.f, 0.f, 1560.f}, 610.f, 440.f, kFork - 1560.f, 6);
	// Shelves of old fungus wind up the trunk. Each holds a tired climber.
	const float shelf[5][2] = {{60.f, 610.f}, {128.f, 1130.f}, {196.f, 1640.f}, {262.f, 2110.f}, {330.f, 2560.f}};
	for (const auto& s : shelf)
	{
		const Vec3 d = YawDir(s[0]), at = d * (Reach(s[1]) + Thick(s[1]) + 60.f) + Vec3(0.f, 0.f, s[1]);
		b.Lathe(Mat::DeadBark, at, {{60.f, -120.f}, {150.f, -72.f}, {238.f, -26.f}, {250.f, -8.f}, {236.f, 0.f}, {0.1f, 0.f}}, b.fine ? 28 : 10);
		if (b.fine) { for (int k = 0; k < 7; ++k) { const Vec3 o = d * r.R(-40.f, 190.f) + YawRight(s[0]) * r.R(-160.f, 160.f); b.Lathe(Mat::DeadBark, at + o - Vec3(0.f, 0.f, r.R(70.f, 170.f)), {{10.f, -26.f}, {44.f, -10.f}, {52.f, 0.f}, {0.1f, 6.f}}, 14); } }
		Prism(b, at - Vec3(0.f, 0.f, 60.f), 200.f, 238.f, 60.f, 7);
	}
	// The fork, boarded over long ago. Ropes of tablets run round it.
	b.Lathe(Mat::Bark, {0.f, 0.f, kFork - 60.f}, {{250.f, -120.f}, {470.f, 0.f}, {540.f, 48.f}, {500.f, 74.f}, {0.1f, 74.f}}, b.fine ? 36 : 12);
	for (int i = -4; i <= 4; ++i) { const float y = 98.f * F(i); b.Box(Mat::WoodDark, {0.f, y, kFork + 20.f}, {std::sqrt(std::max(0.f, 480.f * 480.f - y * y)), 46.f, 5.f}, {}, false); }
	Prism(b, {0.f, 0.f, kFork - 70.f}, 420.f, 500.f, 95.f, 8);
	const Vec3 heart(0.f, 0.f, kFork + 700.f);
	for (int i = 0; i < 7; ++i)
	{
		const float a = 51.43f * F(i) + 22.f, lift = i == 2 ? 0.16f : r.R(0.46f, 0.85f), len = i == 2 ? 2300.f : r.R(1500.f, 1950.f);
		const Vec3 d = Norm(YawDir(a) + Vec3(0.f, 0.f, lift)), root = YawDir(a) * 330.f + Vec3(0.f, 0.f, kFork - 40.f);
		const auto On = [&](float t) { return root + d * (len * t) + YawRight(a) * (std::sin(t * 3.1f + F(i)) * 150.f) + Vec3(0.f, 0.f, (i == 2 ? 60.f : 260.f) * std::sin(t * 2.2f)); };
		std::vector<B::Knot> path;
		const int n = b.fine ? 12 : 5;
		for (int k = 0; k <= n; ++k) { const float t = F(k) / F(n); path.push_back({On(t), Lerp(i == 2 ? 118.f : 135.f, 26.f, std::pow(t, 0.8f))}); }
		b.Limb(Mat::Bark, path, b.fine ? 18 : 6);
		// The bough that grows level can be walked nearly to its end.
		if (i == 2) { for (int k = 0; k < 6; ++k) { const float t0 = F(k) / 6.f * 0.86f, t1 = F(k + 1) / 6.f * 0.86f; const auto Top = [&](float t) { return On(t) + Vec3(0.f, 0.f, Lerp(118.f, 26.f, std::pow(t, 0.8f)) - 6.f); }; std::vector<Vec3> pts; for (const float t : {t0, t1}) { const float w = Lerp(84.f, 34.f, t); for (const float s : {-1.f, 1.f}) { pts.push_back(Top(t) + YawRight(a) * (s * w)); pts.push_back(Top(t) + YawRight(a) * (s * w) - Vec3(0.f, 0.f, w * 1.4f)); } } b.SolidHull(pts, ST_Rough); } }
		else { std::vector<Vec3> pts; for (const float t : {0.f, 0.42f}) { const float w = Lerp(135.f, 26.f, std::pow(t, 0.8f)); for (const float s : {-1.f, 1.f}) { pts.push_back(On(t) + YawRight(a) * (s * w)); pts.push_back(On(t) + Vec3(0.f, 0.f, s * w)); } } b.SolidHull(pts, ST_Rough); }
		for (int k = 0; k < 4; ++k)
		{
			const float t = 0.46f + 0.18f * F(k), side = k % 2 ? 1.f : -1.f;
			const Vec3 from = On(t), to = from + Norm(d * 0.7f + YawRight(a) * (side * 0.9f) + Vec3(0.f, 0.f, 0.55f)) * r.R(480.f, 760.f);
			b.Limb(Mat::Bark, {{from, 34.f - 6.f * F(k)}, {Mix(from, to, 0.5f) + Vec3(0.f, 0.f, 50.f), 20.f - 3.f * F(k)}, {to, 6.f}}, b.fine ? 9 : 4);
			Cloud(b, r, Mat::Blossom, to, r.R(430.f, 560.f), b.fine ? 200 : 26, b.fine ? 62.f : 150.f, heart);
		}
		Cloud(b, r, Mat::Blossom, On(1.f), 520.f, b.fine ? 230 : 30, b.fine ? 62.f : 150.f, heart);
		if (b.fine) { for (int k = 0; k < 5; ++k) { Tablet(b, r, On(r.R(0.2f, 0.7f)) - Vec3(0.f, 0.f, 40.f), YawDir(r.R(0.f, 360.f)), 1.6f, r.R(60.f, 260.f)); } }
	}
	for (int i = 0; i < 6; ++i) { Cloud(b, r, Mat::Blossom, YawDir(60.f * F(i)) * (i == 0 ? 0.f : 560.f) + Vec3(0.f, 0.f, kFork + 1500.f + r.R(-120.f, 160.f)), 560.f, b.fine ? 220 : 28, b.fine ? 62.f : 150.f, heart); }
}

/** A root across a street, 24 m between its ends. Tops of both ends are at the origin. */
void RootBridgePiece(B& b)
{
	Rng r(58u);
	std::vector<Vec3> top;
	for (int i = 0; i <= 10; ++i) { const float t = F(i) / 10.f; top.push_back({Lerp(-1200.f, 1200.f, t), 46.f * std::sin(t * 6.283f), 96.f * std::sin(t * kPi)}); }
	Deck(b, top, 72.f, 92.f);
	// Two younger roots wind along it, and hair roots hang below.
	for (const float s : {-1.f, 1.f})
	{
		std::vector<B::Knot> path;
		const int n = b.fine ? 30 : 10;
		for (int i = 0; i <= n; ++i) { const float t = F(i) / F(n), a = t * 11.f * s + (s > 0.f ? 0.f : 2.f); path.push_back({{Lerp(-1290.f, 1290.f, t), 46.f * std::sin(t * 6.283f) + std::cos(a) * 84.f, 96.f * std::sin(t * kPi) - 58.f + std::sin(a) * 44.f - 40.f * std::pow(std::fabs(t - 0.5f) * 2.f, 8.f)}, 24.f + 6.f * std::sin(t * 9.f)}); }
		b.Limb(Mat::Bark, path, b.fine ? 14 : 5);
	}
	for (int i = 0; i < (b.fine ? 46 : 10); ++i)
	{
		const float t = r.R(0.06f, 0.94f), len = r.R(60.f, 260.f);
		const Vec3 p(Lerp(-1200.f, 1200.f, t), 46.f * std::sin(t * 6.283f) + r.R(-60.f, 60.f), 96.f * std::sin(t * kPi) - 80.f);
		if (i % 4 == 0) { Tablet(b, r, p, YawDir(r.R(-30.f, 30.f) + 90.f), 1.2f, len * 0.6f); continue; }
		b.Limb(Mat::Bark, {{p, 4.f}, {p + Vec3(r.R(-14.f, 14.f), r.R(-10.f, 10.f), -len * 0.5f), 2.4f}, {p + Vec3(r.R(-22.f, 22.f), r.R(-14.f, 14.f), -len), 0.6f}}, b.fine ? 6 : 3);
	}
	for (int i = 0; i < 7; ++i) { const float t = r.R(0.08f, 0.92f), s = r.P(0.5f) ? 1.f : -1.f; Cloud(b, r, Mat::Blossom, {Lerp(-1200.f, 1200.f, t), 46.f * std::sin(t * 6.283f) + s * 88.f, 96.f * std::sin(t * kPi) + 6.f}, 52.f, b.fine ? 16 : 4, b.fine ? 20.f : 34.f, {0.f, 0.f, -200.f}); }
}
/** A root that climbs out of the ground: from the street at -14 m up to 8 m at the origin. */
void RootRampPiece(B& b)
{
	std::vector<Vec3> top;
	for (int i = 0; i <= 8; ++i) { const float t = F(i) / 8.f; top.push_back({Lerp(-1430.f, 0.f, t), 60.f * std::sin(t * 5.f) * (1.f - t), -40.f + 840.f * std::pow(t, 1.08f)}); }
	top.push_back({130.f, 0.f, 800.f});
	Deck(b, top, 84.f, 110.f);
	for (int k = 0; k < 4; ++k)
	{
		std::vector<B::Knot> path;
		const int n = b.fine ? 22 : 8;
		for (int i = 0; i <= n; ++i) { const float t = F(i) / F(n), a = t * (6.f + F(k)) + 1.7f * F(k); path.push_back({{Lerp(-1700.f, 150.f, t), 60.f * std::sin(t * 5.f) * (1.f - t) + std::cos(a) * 92.f, -130.f + 860.f * std::pow(t, 1.1f) + std::sin(a) * 46.f - 30.f}, Lerp(20.f, 34.f, t)}); }
		b.Limb(Mat::Bark, path, b.fine ? 14 : 5);
	}
	// It leans on two others that go straight down.
	for (const float x : {-520.f, -90.f}) { const float z = 800.f * (1.f + x / 1430.f) - 60.f; b.Limb(Mat::Bark, {{{x, 20.f, z}, 60.f}, {{x + 50.f, 60.f, z * 0.5f}, 48.f}, {{x + 40.f, 110.f, -60.f}, 78.f}, {{x + 60.f, 150.f, -kDeep}, 90.f}}, b.fine ? 16 : 6); b.SolidBox({x + 40.f, 70.f, z * 0.5f - 160.f}, {52.f, 58.f, z * 0.5f + 160.f}, {}, ST_Rough); }
}
/** A stem cut off at 8 m and healed over: a place to stand, with a rail of shoots. */
void RootColumnPiece(B& b)
{
	Rng r(1207u);
	for (int i = 0; i < 6; ++i)
	{
		std::vector<B::Knot> path;
		const int n = b.fine ? 12 : 5;
		for (int k = 0; k <= n; ++k) { const float t = F(k) / F(n), z = Lerp(-kDeep, 760.f, t); path.push_back({YawDir(60.f * F(i) + 70.f * t) * Lerp(215.f, 96.f, std::pow(Clamp01((z + 60.f) / 700.f), 0.5f)) + Vec3(0.f, 0.f, z), Lerp(86.f, 78.f, t)}); }
		b.Limb(Mat::Bark, path, b.fine ? 16 : 6);
	}
	b.Lathe(Mat::Bark, {0.f, 0.f, 700.f}, {{150.f, -90.f}, {214.f, -10.f}, {252.f, 50.f}, {250.f, 84.f}, {226.f, 98.f}, {0.1f, 100.f}}, b.fine ? 36 : 12);
	b.Tube(Mat::DeadBark, {0.f, 0.f, 799.f}, {0.f, 0.f, 801.f}, 196.f, 196.f, b.fine ? 32 : 10);
	if (b.fine) { for (int i = 1; i < 7; ++i) { b.Tube(Mat::Bark, {0.f, 0.f, 800.f}, {0.f, 0.f, 801.6f - 0.1f * F(i)}, 27.f * F(i) + 1.6f, 27.f * F(i) + 1.6f, 32, false, false); } kit::Roots(b, r, Mat::Bark, 200.f); }
	Prism(b, {0.f, 0.f, -kDeep}, 270.f, 170.f, kDeep + 700.f, 6); Prism(b, {0.f, 0.f, 700.f}, 205.f, 240.f, 100.f, 8);
	for (int i = 0; i < 5; ++i) { const Vec3 at = YawDir(72.f * F(i) + 30.f) * 236.f + Vec3(0.f, 0.f, 780.f); b.Limb(Mat::Bark, {{at, 7.f}, {at + YawDir(72.f * F(i)) * 26.f + Vec3(0.f, 0.f, 70.f), 4.f}, {at + YawDir(72.f * F(i) + 40.f) * 60.f + Vec3(0.f, 0.f, 128.f), 1.5f}}, b.fine ? 8 : 4); Cloud(b, r, Mat::Blossom, at + YawDir(72.f * F(i)) * 40.f + Vec3(0.f, 0.f, 96.f), 62.f, b.fine ? 20 : 5, b.fine ? 21.f : 36.f, {0.f, 0.f, 760.f}); }
}

/** A house that a tree moved into. Two walls and half the roof are still the family's. The door stands open. */
void TreeHousePiece(B& b)
{
	Rng r(4711u);
	kit::Plinth(b, 440.f, 370.f, 30.f);
	const auto Wall = [&b](const Vec3& c, const Vec3& h) { b.Box(Mat::Plaster, c, h, {}, true, ST_Rough); };
	const float z0 = 30.f, h = 310.f, cz = z0 + h * 0.5f;
	Wall({-390.f, 0.f, cz}, {12.f, 320.f, h * 0.5f}); Wall({0.f, -320.f, cz}, {390.f, 12.f, h * 0.5f});
	Wall({-170.f, 320.f, cz}, {220.f, 12.f, h * 0.5f}); Wall({250.f, 320.f, z0 + 60.f}, {140.f, 12.f, 60.f});
	Wall({390.f, 215.f, cz - 40.f}, {12.f, 105.f, h * 0.5f - 40.f}); Wall({390.f, -205.f, cz}, {12.f, 115.f, h * 0.5f});
	for (const float x : {-392.f, -130.f, 130.f, 392.f}) { b.Box(Mat::WoodDark, {x, -322.f, cz}, {12.f, 16.f, h * 0.5f}, {}, false); if (x < 200.f) { b.Box(Mat::WoodDark, {x, 322.f, cz}, {12.f, 16.f, h * 0.5f}, {}, false); } }
	for (const float y : {-320.f, 0.f, 320.f}) { b.Box(Mat::WoodDark, {-392.f, y, cz}, {16.f, 12.f, h * 0.5f}, {}, false); }
	for (const float y : {-94.f, 112.f}) { b.Box(Mat::WoodDark, {392.f, y, cz}, {15.f, 11.f, h * 0.5f}, {}, y < 0.f); }
	b.Box(Mat::WoodDark, {392.f, 0.f, z0 + h - 12.f}, {13.f, 330.f, 11.f}, {}, false); b.Box(Mat::WoodDark, {-392.f, 0.f, z0 + h - 12.f}, {13.f, 330.f, 11.f}, {}, false);
	kit::Window(b, {-260.f, -332.f, cz + 20.f}, {0.f, -1.f, 0.f}, 80.f, 62.f, true); kit::Window(b, {0.f, -332.f, cz + 20.f}, {0.f, -1.f, 0.f}, 80.f, 62.f, false); kit::Window(b, {-402.f, -160.f, cz + 20.f}, {-1.f, 0.f, 0.f}, 90.f, 62.f, true);
	// The half of the roof that held, and the rafters of the half that did not.
	Lean(b, {0.f, -440.f, z0 + h + 4.f}, {0.f, -1.f, 0.f}, 500.f, 440.f, 250.f);
	Beam(b, {-500.f, 0.f, z0 + h + 250.f}, {470.f, 10.f, z0 + h + 236.f}, 13.f);
	for (int i = 0; i < 7; ++i) { const float x = -450.f + 148.f * F(i), cut = i == 4 ? 0.35f : i == 5 ? 0.6f : 1.f; Beam(b, {x, 0.f, z0 + h + 244.f}, Mix(Vec3(x, 0.f, z0 + h + 244.f), Vec3(x, 430.f, z0 + h - 10.f), cut), 7.f); }
	for (int i = 0; i < 9; ++i) { b.Box(Mat::RoofTile, {r.R(-300.f, 300.f), r.R(60.f, 280.f), z0 + 6.f}, {r.R(16.f, 30.f), r.R(12.f, 20.f), 4.f}, {r.R(-14.f, 14.f), r.R(0.f, 360.f), 3.f}, false); }
	// The tenant.
	const Vec3 foot(70.f, 90.f, z0), fork(40.f, 120.f, z0 + 400.f);
	b.Limb(Mat::Bark, {{foot - Vec3(0.f, 0.f, 60.f), 74.f}, {foot + Vec3(-6.f, 6.f, 60.f), 60.f}, {foot + Vec3(-30.f, 10.f, 230.f), 52.f}, {fork, 44.f}}, b.fine ? 22 : 8);
	b.SolidBox({60.f, 100.f, z0 + 190.f}, {50.f, 50.f, 200.f}, {}, ST_Rough);
	if (b.fine) { for (int i = 0; i < 7; ++i) { const Vec3 d = YawDir(51.f * F(i)); b.Limb(Mat::Bark, {{foot + d * 40.f + Vec3(0.f, 0.f, 60.f), 24.f}, {foot + d * 120.f + Vec3(0.f, 0.f, 12.f), 17.f}, {foot + d * r.R(210.f, 280.f) - Vec3(0.f, 0.f, 4.f), 5.f}}, 10); } for (int i = 0; i < 7; ++i) { kit::Grow(b, r, fork - Vec3(0.f, 0.f, 20.f), Norm(YawDir(51.4f * F(i)) + Vec3(0.f, 0.f, r.R(0.5f, 1.2f))), r.R(170.f, 230.f), r.R(13.f, 18.f), 3, Mat::Bark, Mat::Blossom, fork + Vec3(0.f, 0.f, 160.f)); } }
	else { PlainCrown(b, r, Mat::Blossom, fork, 7, 120.f, 330.f, 380.f, 24); }
	for (int i = 0; i < 6; ++i) { Tablet(b, r, {392.f, -80.f + 32.f * F(i), z0 + h - 24.f}, {1.f, 0.f, 0.f}, 1.f, 6.f + 5.f * F(i % 3)); }
	b.Lantern({430.f, 118.f, z0 + h - 6.f}, 1.f);
}

/** The village register: eight rows of tablets under a small roof. A third of the hooks are empty. */
void NameWallPiece(B& b)
{
	Rng r(12u);
	for (const float y : {-290.f, 0.f, 290.f}) { b.Box(Mat::WoodRed, {0.f, y, 130.f - 60.f}, {11.f, 11.f, 230.f}); b.Box(Mat::Stone, {0.f, y, 0.f}, {24.f, 24.f, 22.f}, {}, false); }
	for (int i = 0; i < 6; ++i) { b.Box(Mat::WoodDark, {0.f, 0.f, 62.f + 44.f * F(i)}, {5.f, 300.f, 4.f}, {}, false); }
	b.SolidBox({0.f, 0.f, 170.f}, {12.f, 296.f, 130.f});
	for (int i = 0; i < 6; ++i)
	{
		for (int k = 0; k < 26; ++k)
		{
			const float y = -278.f + 22.2f * F(k);
			for (const float s : {-1.f, 1.f}) { if (r.P(s > 0.f ? 0.67f : 0.55f)) { if (!b.fine && k % 2) { continue; } Tablet(b, r, {s * 6.5f, y, 60.f + 44.f * F(i)}, {s, 0.f, 0.f}, 0.92f, 2.f); } }
		}
	}
	Lean(b, {80.f, 0.f, 312.f}, {1.f, 0.f, 0.f}, 350.f, 80.f, 46.f); Lean(b, {-80.f, 0.f, 312.f}, {-1.f, 0.f, 0.f}, 350.f, 80.f, 46.f);
	for (const float s : {-1.f, 1.f}) { b.Lantern({52.f, s * 250.f, 306.f}, 0.9f); }
}

/** Where fruit becomes ink: a stone trough, a beam press as long as the shed, and a copper that never cools. */
void SapPressPiece(B& b)
{
	kit::Plinth(b, 420.f, 330.f, 20.f);
	for (const float x : {-370.f, 370.f}) { for (const float y : {-280.f, 0.f, 280.f}) { if (y == 0.f && x > 0.f) { continue; } b.Box(Mat::WoodDark, {x, y, 175.f}, {13.f, 13.f, 160.f}); } }
	b.Box(Mat::Plaster, {-372.f, 0.f, 120.f}, {8.f, 270.f, 100.f}, {}, true, ST_Rough);
	b.Roof({0.f, 0.f, 335.f}, 520.f, 420.f, 230.f, 210.f, 36.f);
	for (const float y : {-280.f, 280.f}) { b.Box(Mat::WoodDark, {0.f, y, 326.f}, {390.f, 10.f, 12.f}, {}, false); }
	// The press.
	b.Tube(Mat::Stone, {-150.f, -90.f, 20.f}, {-150.f, -90.f, 66.f}, 120.f, 128.f, b.fine ? 32 : 10, true); b.Tube(Mat::WoodDark, {-150.f, -90.f, 66.f}, {-150.f, -90.f, 130.f}, 84.f, 84.f, b.fine ? 24 : 8, true);
	if (b.fine) { for (int i = 0; i < 18; ++i) { const Vec3 d = YawDir(20.f * F(i)); b.Bevel(Mat::WoodRed, Vec3(-150.f, -90.f, 100.f) + d * 86.f, {2.f, 9.f, 34.f}, {0.f, 20.f * F(i), 0.f}, 0.6f); } }
	b.Tube(Mat::WoodDark, {-150.f, -90.f, 130.f}, {-150.f, -90.f, 146.f}, 78.f, 78.f, b.fine ? 24 : 8);
	Beam(b, {-330.f, -90.f, 178.f}, {300.f, -90.f, 214.f}, 17.f); b.SolidBox({-20.f, -90.f, 196.f}, {320.f, 18.f, 26.f}, {-3.f, 0.f, 0.f});
	b.Tube(Mat::WoodRed, {290.f, -90.f, 20.f}, {290.f, -90.f, 250.f}, 10.f, 10.f, b.fine ? 14 : 6); if (b.fine) { std::vector<B::Knot> thread; for (int i = 0; i <= 80; ++i) { const float a = 0.55f * F(i); thread.push_back({{290.f + std::cos(a) * 10.f, -90.f + std::sin(a) * 10.f, 60.f + 2.3f * F(i)}, 2.f}); } b.Limb(Mat::WoodDark, thread, 5); }
	b.Boulder(Mat::Stone, {290.f, -90.f, 44.f}, {44.f, 40.f, 26.f}, 9u, 14, 9);
	// The copper and its fire.
	b.Tube(Mat::StoneDark, {120.f, 190.f, 20.f}, {120.f, 190.f, 78.f}, 74.f, 66.f, b.fine ? 20 : 8, true);
	b.Lathe(Mat::Bronze, {120.f, 190.f, 74.f}, {{30.f, 0.f}, {58.f, 12.f}, {66.f, 44.f}, {74.f, 56.f}, {68.f, 56.f}, {60.f, 44.f}, {0.1f, 40.f}}, b.fine ? 32 : 10);
	b.Tube(Mat::LanternGlow, {196.f, 190.f, 30.f}, {184.f, 190.f, 56.f}, 18.f, 12.f, 8); b.glows.push_back({{210.f, 190.f, 60.f}, 480.f, false, false});
	for (int i = 0; i < 5; ++i) { const Vec3 at(-290.f + 62.f * F(i), 236.f, 20.f); b.Lathe(i % 2 ? Mat::StoneDark : Mat::RoofRidge, at, {{16.f, 0.f}, {25.f, 16.f}, {27.f, 34.f}, {19.f, 52.f}, {13.f, 58.f}, {15.f, 63.f}, {0.1f, 62.f}}, b.fine ? 24 : 8); }
	b.SolidBox({-166.f, 236.f, 48.f}, {150.f, 26.f, 28.f});
	b.Lantern({380.f, 290.f, 318.f}, 1.f); b.Lantern({380.f, -290.f, 318.f}, 1.f);
}
} // namespace ab
