// Bodies, clothes and weapons, built from the same primitives as the city.
#include "ab/Cast.h"
#include "ab/Figure.h"
#include "ab/World.h"
#include "Forge.h"
#include "PoseRanged.h"

namespace ab
{
namespace
{
struct Ring { float z, rx, ry, cx = 0.f, cy = 0.f; };

float Across(const std::vector<Ring>& r, float z, bool x)
{
	for (size_t i = 0; i + 1 < r.size(); ++i)
	{
		const float lo = std::min(r[i].z, r[i + 1].z), hi = std::max(r[i].z, r[i + 1].z);
		if (z >= lo && z <= hi && hi > lo) { const float t = (z - r[i].z) / (r[i + 1].z - r[i].z); return x ? Lerp(r[i].rx, r[i + 1].rx, t) : Lerp(r[i].ry, r[i + 1].ry, t); }
	}
	return x ? r.back().rx : r.back().ry;
}
/** Skin over a stack of ellipses. Folds deepen toward the last ring, which makes pleats. */
void Loft(Builder& b, Mat m, const std::vector<Ring>& rings, int sides = 14, int folds = 0, float depth = 0.f, float a0 = 0.f, float a1 = 360.f)
{
	std::vector<Vec3> grid;
	Vec3 mid;
	const bool closed = a1 - a0 > 359.f;
	for (size_t i = 0; i < rings.size(); ++i)
	{
		const Ring& r = rings[i];
		mid += Vec3(r.cx, r.cy, r.z) * (1.f / static_cast<float>(rings.size()));
		const float k = rings.size() > 1 ? static_cast<float>(i) / static_cast<float>(rings.size() - 1) : 0.f;
		for (int s = 0; s <= sides; ++s)
		{
			const float a = (a0 + (a1 - a0) * static_cast<float>(closed ? s % sides : s) / static_cast<float>(sides)) * kDeg;
			const float f = 1.f + (folds ? depth * k * std::cos(a * static_cast<float>(folds)) : 0.f);
			grid.push_back({r.cx + std::cos(a) * r.rx * f, r.cy + std::sin(a) * r.ry * f, r.z});
		}
	}
	b.Smoothed(m, grid, sides + 1, static_cast<int>(rings.size()), mid);
}
void Plate(Builder& b, Mat m, const Vec3& c, const Vec3& half, const Rot& r = {}) { b.Box(m, c, half, r, false); }
void Rod(Builder& b, Mat m, const Vec3& a, const Vec3& c, float r0, float r1, int n = 8) { b.Tube(m, a, c, r0, r1, n, false, true); }
/** A thin strap wound around a limb. */
void Band(Builder& b, Mat m, float z, float rx, float ry, float h, float cx = 0.f) { Loft(b, m, {{z - h, rx * 0.97f, ry * 0.97f, cx}, {z - h * 0.6f, rx, ry, cx}, {z + h * 0.6f, rx, ry, cx}, {z + h, rx * 0.97f, ry * 0.97f, cx}}, 12); }
/** A ribbon bent around an ellipse, laid over a loft surface. */
void Wrap(Builder& b, Mat m, float z, float rx, float ry, float r, int n, float tilt, float a0 = 0.f, float a1 = 360.f)
{
	Vec3 last;
	for (int i = 0; i <= n; ++i)
	{
		const float a = (a0 + (a1 - a0) * static_cast<float>(i) / static_cast<float>(n)) * kDeg;
		const Vec3 p{std::cos(a) * rx, std::sin(a) * ry, z + std::cos(a) * tilt};
		if (i > 0) { b.Tube(m, last, p, r, r, 7, false, false); b.Ball(m, p, {r, r, r}, 7, 5); }
		last = p;
	}
}

struct Wear
{
	Mat skin = Mat::SkinPale, top = Mat::ClothBlue, sleeve = Mat::ClothBlue, trouser = Mat::ClothGrey, belt = Mat::Leather, boot = Mat::Leather, hair = Mat::Hair, trim = Mat::ClothCream;
	int cut = 0;          // hair: 0 locks, 1 bald, 2 topknot, 3 long, 4 straw hat, 5 cloth hood, 6 kettle helm, 7 mask and cowl
	float bulk = 1.f;     // girth
	bool longSleeve = true, robe = false, plates = false, hakama = false, scarf = false, collar = false, gloves = false;
	float hem = 60.f, flare = 1.f;
	Mat plate = Mat::ArmorDark, plateTrim = Mat::Bronze;
	bool face = true;
};

std::vector<Ring> Torso(float k) { return {{-7.f, 12.5f * k, 15.f * k}, {0.f, 12.f * k, 14.6f * k}, {9.f, 12.6f * k, 16.2f * k}, {20.f, 13.8f * k, 18.8f * k}, {29.f, 13.2f * k, 19.4f * k}, {35.f, 11.f * k, 17.f * k}, {39.f, 8.5f * k, 11.f * k}, {42.f, 6.4f, 7.4f}}; }

void Head(Builder& b, const Wear& w)
{
	const bool cowl = w.cut == 7;
	Rod(b, cowl ? Mat::Ink : w.skin, {-1.f, 0.f, -6.f}, {0.f, 0.f, 9.f}, 5.4f, 5.f, 10);
	if (w.face)
	{
		b.Ball(w.skin, {0.f, 0.f, 18.5f}, {9.8f, 8.f, 10.4f}, 16, 12);
		Loft(b, w.skin, {{5.6f, 2.6f, 2.4f, 6.4f}, {7.6f, 5.4f, 4.6f, 4.f}, {11.f, 7.4f, 6.4f, 2.4f}, {15.f, 8.6f, 7.5f, 1.2f}, {19.f, 9.4f, 7.9f, 0.4f}}, 14);
		Loft(b, w.skin, {{12.6f, 1.f, 1.8f, 9.7f}, {13.8f, 2.1f, 1.9f, 9.9f}, {16.6f, 1.2f, 1.2f, 9.2f}, {19.4f, 0.5f, 0.7f, 8.9f}}, 8);
		for (const float s : {-1.f, 1.f})
		{
			b.Ball(w.skin, {-0.4f, s * 8.f, 15.6f}, {1.8f, 1.f, 2.8f}, 8, 6);
			b.Ball(Mat::Porcelain, {7.9f, s * 3.4f, 17.4f}, {1.4f, 1.9f, 0.8f}, 8, 6);
			b.Ball(Mat::Ink, {8.95f, s * 3.45f, 17.35f}, {0.55f, 1.f, 0.82f}, 8, 6);
			Plate(b, w.hair == Mat::Ink ? Mat::Hair : w.hair, {8.9f, s * 3.6f, 19.6f}, {0.5f, 2.1f, 0.45f}, {0.f, s * 14.f, s * -13.f});
		}
		Plate(b, Mat::Leather, {9.5f, 0.f, 10.2f}, {0.4f, 2.2f, 0.3f});
	}
	Rng rng(static_cast<uint32_t>(w.cut) * 31u + 5u);
	switch (w.cut)
	{
	case 0:
		b.Ball(w.hair, {-1.f, 0.f, 20.4f}, {10.3f, 8.8f, 9.6f}, 14, 10);
		for (int i = 0; i < 58; ++i)
		{
			// Short locks fall away from the crown and frame the face.
			const float a = static_cast<float>(i) * 137.5f, e = 88.f - 82.f * std::sqrt(static_cast<float>(i) / 58.f);
			const Vec3 d{std::cos(a * kDeg) * std::cos(e * kDeg), std::sin(a * kDeg) * std::cos(e * kDeg), std::sin(e * kDeg)};
			if (d.x > 0.55f && d.z < 0.30f) { continue; }
			const Vec3 r{-1.f + d.x * 9.8f, d.y * 8.4f, 20.6f + d.z * 9.f};
			const Vec3 m = r + d * rng.R(2.6f, 4.2f) + Vec3(rng.R(-0.8f, 0.8f), rng.R(-0.8f, 0.8f), 0.8f);
			const Vec3 t = m + Vec3(d.x * 2.6f + rng.R(-0.7f, 0.7f), d.y * 2.6f + rng.R(-0.7f, 0.7f), -rng.R(2.4f, 5.f) * (1.2f - d.z));
			Rod(b, w.hair, r, m, 1.7f, 1.6f, 6); Rod(b, w.hair, m, t, 1.6f, 0.8f, 6);
		}
		break;
	case 2: b.Ball(w.hair, {-1.2f, 0.f, 21.f}, {10.2f, 8.7f, 9.f}, 14, 9); b.Ball(w.hair, {-5.f, 0.f, 31.f}, {3.4f, 3.4f, 3.6f}, 9, 7); Rod(b, w.trim, {-5.f, 0.f, 27.6f}, {-5.f, 0.f, 29.6f}, 2.4f, 2.4f); break;
	case 3:
		b.Ball(w.hair, {-1.2f, 0.f, 20.6f}, {10.4f, 9.f, 9.6f}, 14, 9);
		Loft(b, w.hair, {{22.f, 5.f, 8.8f, -6.f}, {8.f, 4.6f, 9.4f, -7.4f}, {-10.f, 3.6f, 8.6f, -9.6f}, {-30.f, 2.f, 5.4f, -10.6f}}, 14, 7, 0.12f);
		break;
	case 4: b.Ball(w.hair, {-1.f, 0.f, 19.8f}, {10.2f, 8.6f, 8.6f}, 12, 8); b.Lathe(Mat::Rope, {0.f, 0.f, 22.f}, {{26.f, 0.f}, {25.6f, 0.8f}, {12.f, 7.f}, {1.f, 13.f}, {0.f, 13.2f}}, 18); b.Lathe(Mat::Rope, {0.f, 0.f, 21.4f}, {{25.6f, 0.6f}, {9.f, 3.f}}, 18); break;
	case 5: Loft(b, w.top, {{-4.f, 15.f, 16.f, -1.f}, {4.f, 11.f, 11.f, -1.4f}, {14.f, 11.4f, 10.4f, -2.f}, {23.f, 11.2f, 10.2f, -2.4f}, {30.f, 7.f, 7.f, -4.f}, {33.f, 1.f, 1.f, -6.f}}, 16, 0, 0.f, 48.f, 312.f); b.Ball(w.top, {-1.6f, 0.f, 23.f}, {10.8f, 9.8f, 8.8f}, 14, 8); break;
	case 6: b.Lathe(w.plate, {0.f, 0.f, 20.f}, {{17.f, -1.f}, {16.4f, 0.4f}, {10.6f, 2.4f}, {9.8f, 7.f}, {6.4f, 11.6f}, {1.4f, 13.8f}, {0.f, 14.f}}, 16); Rod(b, w.plateTrim, {0.f, 0.f, 33.4f}, {0.f, 0.f, 38.f}, 1.3f, 0.3f); Band(b, w.plateTrim, 21.8f, 12.f, 12.f, 0.7f); break;
	case 7:
		b.Ball(Mat::Ink, {-1.4f, 0.f, 18.f}, {9.f, 7.8f, 11.f}, 14, 10);
		// A smooth pale mask, pointed at the chin.
		Loft(b, Mat::Mask, {{3.f, 0.6f, 0.8f, 7.4f}, {7.f, 3.4f, 3.6f, 5.4f}, {13.f, 6.2f, 6.2f, 3.6f}, {20.f, 7.6f, 7.4f, 2.4f}, {27.f, 7.f, 6.8f, 1.6f}, {31.5f, 4.f, 4.f, 0.8f}, {33.f, 0.6f, 0.6f, 0.4f}}, 18);
		break;
	default: break;
	}
}

void Body(FigureDef& d, const Wear& w)
{
	if (d.modelled) { return; }
	const float k = w.bulk;
	const auto Set = [&d](Joint j, Builder& b) { KitMesh& m = d.parts[static_cast<size_t>(j)]; m.parts = std::move(b.parts); b.parts.clear(); };
	const Proportions& p = d.p;
	Builder b;
	const std::vector<Ring> torso = Torso(k);
	// Chest.
	Loft(b, w.top, torso, 18);
	if (w.collar) { Loft(b, Mat::Ink, {{36.f, 9.f, 10.f, -0.6f}, {44.f, 8.2f, 9.f, -0.6f}, {53.5f, 10.4f, 11.6f, -1.6f}}, 16, 0, 0.f, 40.f, 320.f); }
	else { for (const float s : {-1.f, 1.f}) { std::vector<Vec3> line; for (int i = 0; i <= 5; ++i) { const float z = 40.f - 8.f * static_cast<float>(i), y = s * (8.f - 2.1f * static_cast<float>(i)); line.push_back({Across(torso, z, true) * std::sqrt(std::max(0.f, 1.f - y * y / (Across(torso, z, false) * Across(torso, z, false)))) + 0.7f, y, z}); } b.Cloth(w.trim, line, Norm(Vec3(0.f, 1.f, s * 0.28f)), 5.4f); } }
	if (w.scarf)
	{
		const auto Drape = [&b](const std::vector<Ring>& r, float dip, int folds, float depth) { Builder c; Loft(c, Mat::ClothTeal, r, 30, folds, depth); MeshPart& to = b.Part(Mat::ClothTeal); const MeshPart& from = c.Part(Mat::ClothTeal); const uint32_t base = static_cast<uint32_t>(to.pos.size()); for (const Vec3& v : from.pos) { to.pos.push_back({v.x, v.y, v.z - dip * std::max(0.f, v.x) + 0.07f * v.y}); } to.nrm.insert(to.nrm.end(), from.nrm.begin(), from.nrm.end()); to.uv.insert(to.uv.end(), from.uv.begin(), from.uv.end()); for (const uint32_t i : from.idx) { to.idx.push_back(i + base); } };
		Drape({{46.f, 8.4f, 9.2f}, {47.f, 9.8f, 10.8f}, {44.6f, 11.6f, 13.f}, {41.6f, 12.f, 13.8f}, {40.f, 10.4f, 12.f}}, 0.30f, 5, 0.035f);
		Drape({{42.6f, 10.4f, 12.f}, {42.f, 12.2f, 14.2f}, {38.6f, 13.4f, 16.2f}, {35.6f, 13.8f, 16.4f}, {34.2f, 12.4f, 14.6f}}, 0.42f, 7, 0.045f);
	}
	Set(Joint::Chest, b);
	// Hips and belt.
	Loft(b, w.trouser, {{16.f, 11.8f * k, 14.4f * k}, {6.f, 12.8f * k, 15.6f * k}, {-4.f, 13.4f * k, 16.6f * k}, {-12.f, 11.f * k, 13.f * k}, {-16.f, 5.f * k, 6.f * k}}, 16);
	Band(b, w.belt, 11.f, 14.f * k, 16.8f * k, 4.6f);
	Band(b, w.belt, 8.f, 14.7f * k, 17.5f * k, 1.2f);
	if (w.robe)
	{
		// Open at the front so the legs read while running.
		const float h = w.hem, f = w.flare;
		Loft(b, w.top, {{13.f, 13.4f * k, 16.f * k}, {0.f, 15.4f * k, 18.4f * k}, {-h * 0.35f, 19.f * f, 23.f * f}, {-h * 0.7f, 24.f * f, 29.f * f}, {-h, 29.f * f, 35.f * f}}, 40, 10, 0.075f, w.plates ? 24.f : 7.f, w.plates ? 336.f : 353.f);
		Loft(b, w.trim, {{-h + 1.f, 29.f * f, 35.f * f}, {-h - 2.5f, 29.6f * f, 35.6f * f}}, 40, 10, 0.075f, w.plates ? 24.f : 7.f, w.plates ? 336.f : 353.f);
	}
	else if (!w.hakama) { Loft(b, w.top, {{6.f, 13.6f * k, 16.4f * k}, {-6.f, 15.f * k, 18.f * k}, {-17.f, 16.4f * k, 19.6f * k}}, 24, 8, 0.05f); }
	Set(Joint::Pelvis, b);
	// Arms.
	for (const bool left : {true, false})
	{
		const float s = left ? -1.f : 1.f;
		const float r = 5.2f * std::sqrt(k);
		if (w.hakama) { Loft(b, w.sleeve, {{4.6f, 3.f, 2.6f, 0.f, -s * 2.4f}, {1.6f, 6.4f, 5.f, 0.f, -s * 1.2f}, {-7.f, 7.2f, 6.6f}, {-18.f, 8.2f, 8.f}, {-26.f, 9.f, 8.8f}, {-31.f, 6.4f, 6.4f}}, 14, 6, 0.05f); }
		else { Loft(b, w.sleeve, {{4.f, 4.f, 4.f}, {0.f, r + 1.8f, r + 1.4f}, {-12.f, r + 1.2f, r + 1.2f}, {-p.upper, r + 1.4f, r + 1.4f}, {-p.upper - 2.f, r * 0.6f, r * 0.6f}}, 12); }
		if (w.plates) { for (int i = 0; i < 3; ++i) { const float z = 5.f - 6.5f * static_cast<float>(i); Loft(b, i == 0 ? w.plateTrim : w.plate, {{z, r + 2.f, r + 2.f, 0.f, s * 1.f}, {z - 4.f, r + 5.2f, r + 5.f, 0.f, s * 1.6f}, {z - 7.2f, r + 5.8f, r + 5.6f, 0.f, s * 1.6f}}, 14, 0, 0.f, left ? 160.f : -20.f, left ? 380.f : 200.f); } }
		Set(left ? Joint::ArmL : Joint::ArmR, b);
		if (w.hakama)
		{
			// Rolled cuff, bare forearm, wrist strap.
			Loft(b, w.sleeve, {{2.f, 6.8f, 6.8f}, {-2.f, 6.6f, 6.6f}, {-4.5f, 6.f, 6.f}, {-5.f, 4.4f, 4.4f}}, 12);
			Loft(b, w.skin, {{0.f, 4.8f, 4.8f}, {-8.f, 4.7f, 4.4f}, {-18.f, 3.8f, 3.5f}, {-p.fore, 2.9f, 3.1f}}, 12);
			Band(b, Mat::Leather, -p.fore + 4.f, 3.8f, 3.8f, 2.4f); Band(b, Mat::Steel, -p.fore + 4.f, 4.f, 4.f, 0.6f);
		}
		else if (w.robe && w.longSleeve)
		{
			Loft(b, w.sleeve, {{4.f, r + 1.f, r + 1.f}, {-8.f, r + 2.6f, r + 2.f, -1.f}, {-18.f, r + 5.6f, r + 2.6f, -3.6f}, {-25.f, r + 8.6f, r + 3.f, -6.4f}}, 16);
			Loft(b, w.trim, {{-24.6f, r + 8.7f, r + 3.1f, -6.4f}, {-26.4f, r + 9.f, r + 3.3f, -6.7f}}, 16);
			Loft(b, w.gloves ? w.plate : w.skin, {{0.f, 4.4f, 4.4f}, {-18.f, 3.7f, 3.5f}, {-p.fore, 3.f, 3.1f}}, 10);
		}
		else
		{
			Loft(b, w.longSleeve ? w.sleeve : w.skin, {{1.f, r + 0.6f, r + 0.6f}, {-10.f, r, r}, {-20.f, r - 1.f, r - 1.f}, {-p.fore, r - 1.8f, r - 1.8f}}, 12);
			Band(b, w.trim, -p.fore + 3.f, r - 1.f, r - 1.f, 1.6f);
		}
		if (w.plates) { Loft(b, w.plate, {{-3.f, r + 1.6f, r + 1.6f}, {-12.f, r + 1.4f, r + 1.4f}, {-p.fore + 1.f, r - 0.2f, r - 0.2f}}, 12); Band(b, w.plateTrim, -4.f, r + 2.f, r + 2.f, 0.9f); Band(b, w.plateTrim, -p.fore + 2.f, r + 0.4f, r + 0.4f, 0.9f); }
		Set(left ? Joint::ForeL : Joint::ForeR, b);
		// A loosely closed hand.
		const Mat h = w.gloves ? w.plate : w.skin;
		b.Ball(h, {0.6f, 0.f, -4.6f}, {2.f, 3.7f, 4.6f}, 10, 8);
		for (int i = 0; i < 4; ++i) { const float y = -2.7f + 1.8f * static_cast<float>(i); Rod(b, h, {1.f, y, -8.2f}, {4.2f, y, -9.4f}, 1.05f, 1.f, 6); Rod(b, h, {4.2f, y, -9.4f}, {5.6f, y, -6.4f}, 1.f, 0.8f, 6); }
		Rod(b, h, {1.f, -s * 3.4f, -4.f}, {4.8f, -s * 3.f, -6.6f}, 1.15f, 0.9f, 6);
		// The palm faces back along X.
		for (MeshPart& m : b.parts) { for (Vec3& v : m.pos) { v.x = -v.x; } for (Vec3& v : m.nrm) { v.x = -v.x; } for (size_t i = 0; i + 2 < m.idx.size(); i += 3) { std::swap(m.idx[i], m.idx[i + 1]); } }
		Set(left ? Joint::HandL : Joint::HandR, b);
		// Legs.
		if (w.hakama)
		{
			Loft(b, w.trouser, {{8.f, 9.f, 8.f}, {0.f, 13.4f, 12.6f, 0.f, s * 2.f}, {-14.f, 14.8f, 13.6f, 0.f, s * 3.4f}, {-30.f, 15.6f, 14.8f, 0.f, s * 4.f}, {-p.thigh - 2.f, 15.6f, 15.f, 0.f, s * 4.f}, {-p.thigh - 5.f, 9.f, 9.f, 0.f, s * 2.f}}, 20, 7, 0.10f);
		}
		else { Loft(b, w.trouser, {{4.f, 6.f, 6.f}, {-2.f, 9.4f * k, 8.6f * k}, {-20.f, 8.4f * k, 8.f * k}, {-p.thigh, 6.8f * k, 6.6f * k}, {-p.thigh - 3.f, 4.f, 4.f}}, 12); }
		if (w.plates) { for (int i = 0; i < 4; ++i) { const float z = -4.f - 9.f * static_cast<float>(i); Loft(b, w.plate, {{z, 9.6f * k, 9.f * k}, {z - 7.f, 11.f * k, 10.4f * k}, {z - 9.6f, 11.2f * k, 10.6f * k}}, 12, 0, 0.f, -95.f, 95.f); Loft(b, w.plateTrim, {{z - 9.6f, 11.3f * k, 10.7f * k}, {z - 10.4f, 11.3f * k, 10.7f * k}}, 12, 0, 0.f, -95.f, 95.f); } }
		Set(left ? Joint::LegL : Joint::LegR, b);
		if (w.hakama)
		{
			Loft(b, w.trouser, {{7.f, 12.f, 11.4f, 0.f, s * 2.f}, {0.f, 15.f, 14.2f, 0.f, s * 3.f}, {-9.f, 14.f, 13.2f, 0.f, s * 2.f}, {-16.f, 8.f, 7.6f}, {-19.f, 6.4f, 6.2f}}, 20, 7, 0.09f);
			Loft(b, Mat::Ink, {{-15.f, 6.f, 5.8f}, {-24.f, 5.6f, 5.3f}, {-34.f, 5.4f, 5.f}, {-p.shin, 5.f, 4.8f}}, 12);
			Loft(b, w.boot, {{-29.f, 6.8f, 6.4f}, {-p.shin - 2.f, 6.2f, 5.8f}}, 12);
			Band(b, w.boot, -30.f, 7.3f, 6.9f, 1.8f); Plate(b, Mat::Steel, {7.2f, 0.f, -30.f}, {0.6f, 1.8f, 1.5f});
		}
		else
		{
			Loft(b, w.trouser, {{3.f, 6.8f * k, 6.6f * k}, {-10.f, 6.9f * k, 6.4f * k}, {-22.f, 5.6f * k, 5.2f * k}}, 12);
			Loft(b, w.plates ? w.plate : w.boot, {{-14.f, 7.2f * k, 6.8f * k}, {-26.f, 6.2f * k, 6.f * k}, {-p.shin - 1.f, 5.4f, 5.2f}}, 12);
			Band(b, w.plates ? w.plateTrim : w.belt, -15.f, 7.6f * k, 7.2f * k, 1.2f);
			if (w.plates) { b.Ball(w.plate, {4.6f, 0.f, 0.f}, {4.6f, 5.4f, 6.f}, 10, 8); }
		}
		Set(left ? Joint::ShinL : Joint::ShinR, b);
		const Mat f = w.plates ? w.plate : w.boot;
		Loft(b, f, {{2.f, 5.6f, 5.2f}, {-1.f, 6.f, 5.2f, 0.8f}, {-3.4f, 9.f, 5.4f, 3.4f}, {-5.2f, 11.6f, 5.6f, 5.4f}, {-7.f, 12.f, 5.6f, 5.6f}}, 14);
		Loft(b, Mat::Ink, {{-6.6f, 12.4f, 6.f, 5.6f}, {-8.f, 12.4f, 6.f, 5.6f}, {-8.02f, 0.2f, 0.2f, 5.6f}}, 14);
		if (w.hakama) { for (int i = 0; i < 2; ++i) { Plate(b, Mat::Leather, {4.5f + 5.f * static_cast<float>(i), 0.f, -3.1f - 0.7f * static_cast<float>(i)}, {1.2f, 5.7f, 1.9f}, {-20.f, 0.f, 0.f}); Plate(b, Mat::Steel, {5.f + 5.f * static_cast<float>(i), s * 3.f, -1.1f - 0.9f * static_cast<float>(i)}, {0.9f, 1.1f, 0.5f}, {-20.f, 0.f, 0.f}); } }
		Set(left ? Joint::FootL : Joint::FootR, b);
	}
	Head(b, w);
	Set(Joint::Head, b);
}
void Add(FigureDef& d, Joint j, const Builder& b)
{
	KitMesh& m = d.parts[static_cast<size_t>(j)];
	for (const MeshPart& p : b.parts)
	{
		MeshPart* into = nullptr;
		for (MeshPart& q : m.parts) { if (q.mat == p.mat) { into = &q; } }
		if (!into) { m.parts.push_back(p); continue; }
		const uint32_t at = static_cast<uint32_t>(into->pos.size());
		into->pos.insert(into->pos.end(), p.pos.begin(), p.pos.end()); into->nrm.insert(into->nrm.end(), p.nrm.begin(), p.nrm.end()); into->uv.insert(into->uv.end(), p.uv.begin(), p.uv.end());
		for (const uint32_t i : p.idx) { into->idx.push_back(i + at); }
	}
}
/** Added to every figure, a modelled one too. */
template <class F> void Extra(FigureDef& d, Joint j, F&& f) { Builder b; f(b); Add(d, j, b); }
/** Part of a figure's own body, which a modelled one already has. */
template <class F> void With(FigureDef& d, Joint j, F&& f) { if (!d.modelled) { Extra(d, j, f); } }
struct Measured { Look look; Proportions p; };
const Measured kPeople[] = {
#include "People.inc"
// One file for each of the twelve of the far shore. It is empty until that body has been sculpted.
#include "People/LockWarden.inc"
#include "People/BasketMaker.inc"
#include "People/SandAuditor.inc"
#include "People/CopperHerdsman.inc"
#include "People/PillarBearer.inc"
#include "People/CaveListener.inc"
#include "People/Graftmother.inc"
#include "People/WaxNotary.inc"
#include "People/Lensmaker.inc"
#include "People/ReefKnight.inc"
#include "People/Archivist.inc"
#include "People/KeeperOfFares.inc"
};

/** Brushed ink on the back of the tunic: an open ring that thins toward its tail. */
void InkRing(Builder& b, float k)
{
	const std::vector<Ring> t = Torso(k);
	const auto On = [&](float y, float z) { const float rx = Across(t, z, true), ry = Across(t, z, false); return Vec3(-rx * std::sqrt(std::max(0.05f, 1.f - y * y / (ry * ry))) - 0.35f, y, z); };
	constexpr int n = 36;
	for (int i = 0; i < n; ++i)
	{
		const float u0 = static_cast<float>(i) / n, u1 = static_cast<float>(i + 1) / n;
		const auto Edge = [&](float u, float side) { const float a = (62.f + 316.f * u) * kDeg, w = 2.3f * (0.35f + 0.65f * std::sin(std::pow(u, 0.6f) * kPi)) + 0.3f * std::sin(u * 47.f); const float r = 10.4f + side * w; return On(std::cos(a) * r, 19.f + std::sin(a) * r); };
		b.Quad(Mat::Ink, Edge(u0, -1.f), Edge(u0, 1.f), Edge(u1, 1.f), Edge(u1, -1.f), {-1.f, 0.f, 0.1f});
	}
}
void Disc(Builder& b, float r)
{
	// A shallow bronze bowl with its own even pattern, a double rim, a boss, and gold clouds in relief on both faces.
	constexpr int seg = 56, rings = 6;
	const auto Rise = [r](float d) { const float k = d / r; return 1.1f + 2.2f * (1.f - k * k); };
	for (const float face : {1.f, -1.f})
	{
		for (int i = 0; i < seg; ++i)
		{
			for (int q = 0; q < rings; ++q)
			{
				const auto P = [&](int s, int c) { const float a = 360.f * static_cast<float>(s) / seg * kDeg, d = std::max(0.02f, r * static_cast<float>(c) / rings); return Vec3(std::cos(a) * d, std::sin(a) * d, face * Rise(d)); };
				MeshPart& m = b.Part(Mat::ArmorDark); const size_t from = m.pos.size();
				b.Quad(Mat::ArmorDark, P(i, q), P(i + 1, q), P(i + 1, q + 1), P(i, q + 1), {0.f, 0.f, face});
				for (size_t v = from; v < m.pos.size(); ++v) { m.uv[v] = {m.pos[v].x / 190.f, m.pos[v].y / 190.f}; m.nrm[v] = Norm(Vec3(m.pos[v].x * 0.12f / r, m.pos[v].y * 0.12f / r, face)); }
			}
		}
	}
	Wrap(b, Mat::Gold, 0.f, r, r, 1.9f, 56, 0.f);
	Wrap(b, Mat::Bronze, 0.f, r * 0.945f, r * 0.945f, 1.5f, 56, 0.f);
	Wrap(b, Mat::Gold, 0.f, r * 0.89f, r * 0.89f, 1.5f, 56, 0.f);
	b.Ball(Mat::Gold, {0.f, 0.f, 0.f}, {5.2f, 5.2f, 6.2f}, 18, 12);
	for (const float face : {1.f, -1.f})
	{
		Wrap(b, Mat::Gold, face * Rise(7.4f), 7.4f, 7.4f, 0.8f, 26, 0.f);
		const auto Line = [&](const std::vector<Vec2>& p, float thick) { for (size_t i = 1; i < p.size(); ++i) { const float k = static_cast<float>(i) / static_cast<float>(p.size()), w = thick * std::sin(kPi * (0.12f + 0.80f * k)); const Vec3 a{p[i - 1].x, p[i - 1].y, face * Rise(std::hypot(p[i - 1].x, p[i - 1].y))}, c{p[i].x, p[i].y, face * Rise(std::hypot(p[i].x, p[i].y))}; b.Tube(Mat::Gold, a, c, w, w, 5, false, true); } };
		for (int i = 0; i < 7; ++i)
		{
			// One cloud: two curls that share a long tail along the rim.
			const float a = 360.f / 7.f * static_cast<float>(i) + 14.f, home = r * (i % 2 ? 0.62f : 0.46f);
			for (const float hand : {1.f, -1.f})
			{
				std::vector<Vec2> p;
				const float big = r * (hand > 0.f ? 0.125f : 0.092f), at = a + hand * 8.f; const Vec2 o{std::cos(at * kDeg) * home, std::sin(at * kDeg) * home};
				for (int q = 0; q <= 26; ++q) { const float t = static_cast<float>(q) / 26.f, th = (at + 90.f * hand + hand * 500.f * t) * kDeg, rr = big * (0.16f + 0.84f * t); p.push_back({o.x + std::cos(th) * rr, o.y + std::sin(th) * rr}); }
				const Vec2 end = p.back(); const float ea = std::atan2(end.y, end.x) / kDeg, er = std::hypot(end.x, end.y);
				for (int q = 1; q <= 9; ++q) { const float t = static_cast<float>(q) / 9.f, th = (ea + hand * 25.f * t) * kDeg, rr = Lerp(er, r * (i % 2 ? 0.78f : 0.68f), Smooth(0.f, 1.f, t)) + 1.2f * std::sin(t * 9.f); p.push_back({std::cos(th) * rr, std::sin(th) * rr}); }
				Line(p, 0.62f);
			}
		}
	}
}
/** Turns a mesh built around Z so that Z points along -X, for discs worn on the back. */
void Tip(Builder& b) { for (MeshPart& p : b.parts) { for (Vec3& v : p.pos) { v = {-v.z, v.y, v.x}; } for (Vec3& v : p.nrm) { v = {-v.z, v.y, v.x}; } for (size_t i = 0; i + 2 < p.idx.size(); i += 3) { std::swap(p.idx[i], p.idx[i + 1]); } } }

/** A flat curved blade: centre line, half widths, thickness. */
void BladeStrip(Builder& b, Mat m, const std::vector<Vec3>& line, const std::vector<float>& half, float thick)
{
	for (size_t i = 0; i + 1 < line.size(); ++i)
	{
		const Vec3 d0 = Norm(line[std::min(i + 1, line.size() - 1)] - line[i ? i - 1 : 0]), d1 = Norm(line[std::min(i + 2, line.size() - 1)] - line[i]);
		const Vec3 s0{-d0.y, d0.x, 0.f}, s1{-d1.y, d1.x, 0.f}, z{0.f, 0.f, thick};
		const Vec3 a = line[i] + s0 * half[i], c = line[i + 1] + s1 * half[i + 1], e = line[i] - s0 * half[i], f = line[i + 1] - s1 * half[i + 1];
		// Sharp on the +Y side, thick along the spine.
		for (const float u : {1.f, -1.f}) { b.Quad(m, a, c, f + z * u, e + z * u, {0.f, 0.f, u}); }
		b.Quad(m, e + z, f + z, f - z, e - z, {0.f, -1.f, 0.f});
	}
}
void Curved(Builder& b, Mat m, float x0, float len, float bend, float w0, float w1, float thick, int n = 10)
{
	std::vector<Vec3> line; std::vector<float> half;
	for (int i = 0; i <= n; ++i) { const float u = static_cast<float>(i) / static_cast<float>(n); line.push_back({x0 + len * u, -bend * u * u, 0.f}); half.push_back(Lerp(w0, w1, u) * (u > 0.88f ? std::max(0.05f, (1.f - u) / 0.12f) : 1.f)); }
	BladeStrip(b, m, line, half, thick);
}
void Handle(Builder& b, Mat m, float x0, float x1, float r) { Rod(b, m, {x0, 0.f, 0.f}, {x1, 0.f, 0.f}, r, r, 10); for (float x = x0 + 2.f; x < x1; x += 3.4f) { Rod(b, Mat::Ink, {x, 0.f, 0.f}, {x + 1.1f, 0.f, 0.f}, r + 0.22f, r + 0.22f, 10); } }
void Shaft(Builder& b, Mat m, float x0, float x1, float r) { Rod(b, m, {x0, 0.f, 0.f}, {x1, 0.f, 0.f}, r, r, 10); for (float x = x0 + 14.f; x < x1; x += 34.f) { Rod(b, Mat::Bronze, {x, 0.f, 0.f}, {x + 2.6f, 0.f, 0.f}, r + 0.7f, r + 0.7f, 10); } }
void Tassel(Builder& b, float x) { Rod(b, Mat::ClothRed, {x, 0.f, -1.f}, {x, 0.6f, -13.f}, 0.5f, 0.5f, 5); b.Ball(Mat::ClothRed, {x, 0.6f, -14.f}, {1.6f, 1.6f, 1.8f}, 7, 5); Loft(b, Mat::ClothRed, {{-14.f, 1.f, 1.f, x, 0.6f}, {-19.f, 2.2f, 2.2f, x, 0.8f}, {-29.f, 2.8f, 2.8f, x, 1.f}}, 10, 5, 0.25f); }

/** Links along X that fill `run` and fit the next run of the same chain, every second one on edge. */
void Links(Builder& b, Mat m, float run, int count)
{
	constexpr int kRound = 12, kWire = 6;
	const float pitch = run / static_cast<float>(count), wire = pitch * 0.13f, half = pitch * 0.5f + wire * 0.9f, wide = pitch * 0.34f;
	MeshPart& p = b.Part(m);
	for (int l = 0; l < count; ++l)
	{
		const uint32_t base = static_cast<uint32_t>(p.pos.size());
		const Vec3 across = l % 2 ? Vec3(0.f, 0.f, 1.f) : Vec3(0.f, 1.f, 0.f), flat = l % 2 ? Vec3(0.f, -1.f, 0.f) : Vec3(0.f, 0.f, 1.f);
		const float x = (static_cast<float>(l) + 0.5f) * pitch;
		for (int i = 0; i <= kRound; ++i)
		{
			// Two half circles with a straight piece between them.
			const float a = static_cast<float>(i) / static_cast<float>(kRound) * 2.f * kPi, c = std::cos(a), s = std::sin(a);
			const Vec3 out = Vec3(c, 0.f, 0.f) + across * s, mid = Vec3(x + (half - wide) * (c > 0.01f ? 1.f : c < -0.01f ? -1.f : 0.f) + wide * c, 0.f, 0.f) + across * (wide * s);
			for (int k = 0; k <= kWire; ++k)
			{
				const float w = static_cast<float>(k) / static_cast<float>(kWire) * 2.f * kPi;
				const Vec3 n = out * std::cos(w) + flat * std::sin(w);
				p.pos.push_back(mid + n * wire); p.nrm.push_back(n); p.uv.push_back({static_cast<float>(i) * 0.05f, static_cast<float>(k) * 0.03f});
			}
		}
		constexpr uint32_t row = kWire + 1;
		for (uint32_t i = 0; i < kRound; ++i) { for (uint32_t k = 0; k < kWire; ++k) { const uint32_t q = base + i * row + k; for (const uint32_t v : {q, q + row, q + 1, q + 1, q + row, q + row + 1}) { p.idx.push_back(v); } } }
	}
}
/** A turned shape round the shaft (X), or across it (Y). */
void Turned(Builder& b, Mat m, const Vec3& at, bool across, const std::vector<Vec2>& profile, int sides)
{
	Builder t; t.Lathe(m, {}, profile, sides);
	const auto Turn = [across](const Vec3& v) { return across ? Vec3(v.x, v.z, -v.y) : Vec3(v.z, v.y, -v.x); };
	const MeshPart& from = t.parts[0];
	MeshPart& to = b.Part(m);
	const uint32_t base = static_cast<uint32_t>(to.pos.size());
	for (size_t i = 0; i < from.pos.size(); ++i) { to.pos.push_back(at + Turn(from.pos[i])); to.nrm.push_back(Turn(from.nrm[i])); to.uv.push_back(from.uv[i]); }
	for (const uint32_t i : from.idx) { to.idx.push_back(base + i); }
}

#include "FiguresDelta.inc"

bool ReedGear(Gear g, Builder& b);
bool GuardianGear(Gear g, Builder& b);
void KinGear(Gear g, Builder& b)
{
	if (GuardianGear(g, b) || ReedGear(g, b) || DeltaGear(g, b) || MakeRanged(g, b)) { return; }
	switch (GripOf(g))
	{
	case Gear::Refrain:
		Handle(b, Mat::Leather, -15.f, 8.f, 1.5f); b.Ball(Mat::Gold, {-15.5f, 0.f, 0.f}, {1.6f, 1.9f, 1.9f}, 10, 7);
		b.Tube(Mat::Gold, {8.f, 0.f, 0.f}, {9.4f, 0.f, 0.f}, 4.6f, 4.6f, 16, false, true);
		Curved(b, Mat::Steel, 9.f, 84.f, 11.f, 1.9f, 1.3f, 0.42f, 14);
		Curved(b, Mat::SpiritCyan, 10.f, 82.f, 11.f, 0.55f, 0.4f, 0.10f, 14);
		for (Vec3& v : b.Part(Mat::SpiritCyan).pos) { v.y += 1.35f; }
		break;
	case Gear::TollGlaive:
		Shaft(b, Mat::ArmorDark, -96.f, 78.f, 1.8f); b.Ball(Mat::Bronze, {-98.f, 0.f, 0.f}, {5.f, 3.4f, 3.4f}, 10, 8); Rod(b, Mat::Bronze, {-108.f, 0.f, 0.f}, {-102.f, 0.f, 0.f}, 0.6f, 2.4f);
		Rod(b, Mat::Gold, {76.f, 0.f, 0.f}, {84.f, 0.f, 0.f}, 3.2f, 2.2f, 10); Plate(b, Mat::Gold, {82.f, 0.f, 0.f}, {2.f, 8.f, 1.f});
		{ std::vector<Vec3> l; std::vector<float> h; for (int i = 0; i <= 14; ++i) { const float u = static_cast<float>(i) / 14.f; l.push_back({84.f + 66.f * u, 2.f + 24.f * u * u * u, 0.f}); h.push_back((5.f + 7.5f * std::sin(std::min(1.f, u * 1.35f) * kPi * 0.62f)) * (1.f - std::pow(u, 5.f))); } BladeStrip(b, Mat::Steel, l, h, 0.8f); for (float& v : h) { v *= 0.45f; } BladeStrip(b, Mat::Gold, l, h, 1.05f); }
		Tassel(b, 60.f);
		break;
	case Gear::SpindleKnives:
		Handle(b, Mat::ClothRed, -7.f, 6.f, 1.3f); Wrap(b, Mat::Steel, 0.f, 2.6f, 2.6f, 0.5f, 12, 0.f); for (Vec3& v : b.Part(Mat::Steel).pos) { v.x -= 10.f; } Curved(b, Mat::Steel, 6.f, 34.f, -7.f, 2.3f, 1.f, 0.5f); Rod(b, Mat::Gold, {5.f, 0.f, 0.f}, {7.f, 0.f, 0.f}, 2.4f, 2.f);
		break;
	case Gear::BriarSpear:
		Rod(b, Mat::Bark, {-84.f, 0.f, 0.f}, {96.f, 0.f, 0.f}, 2.f, 1.5f, 9);
		for (int i = 0; i < 9; ++i) { const float a = 1.9f * static_cast<float>(i), x = -10.f + 13.f * static_cast<float>(i); Rod(b, Mat::DeadBark, {x, std::cos(a) * 1.4f, std::sin(a) * 1.4f}, {x + 7.f, std::cos(a) * 6.f, std::sin(a) * 6.f}, 0.9f, 0.1f, 6); }
		Curved(b, Mat::Mask, 94.f, 42.f, 0.f, 4.4f, 1.f, 1.5f); for (const float s : {-1.f, 1.f}) { Rod(b, Mat::Mask, {92.f, 0.f, 0.f}, {106.f, s * 12.f, 0.f}, 1.6f, 0.9f); Rod(b, Mat::Mask, {106.f, s * 12.f, 0.f}, {122.f, s * 13.f, 0.f}, 0.9f, 0.1f); } Wrap(b, Mat::ClothRed, 0.f, 2.6f, 2.6f, 0.7f, 10, 0.f); for (Vec3& v : b.Part(Mat::ClothRed).pos) { v = {v.z + 88.f, v.y, v.x}; }
		break;
	case Gear::DustFans:
		for (int i = 0; i <= 8; ++i) { const float a = (-52.f + 13.f * static_cast<float>(i)) * kDeg; const Vec3 d{std::cos(a), std::sin(a), 0.f}; Rod(b, Mat::Gold, d * -2.f, d * 38.f, 0.5f, 0.35f, 5); if (i < 8) { const float c = a + 13.f * kDeg; const Vec3 e{std::cos(c), std::sin(c), 0.f}; for (const float u : {1.f, -1.f}) { b.Quad(i % 2 ? Mat::ClothCream : Mat::Ivory, d * 13.f, e * 13.f + Vec3(0.f, 0.f, 0.6f), e * 40.f + Vec3(0.f, 0.f, 0.6f), d * 40.f, {0.f, 0.f, u}); b.Quad(Mat::PorcelainBlue, d * 34.f + Vec3(0.f, 0.f, u * 0.25f), e * 34.f + Vec3(0.f, 0.f, 0.6f + u * 0.25f), e * 36.f + Vec3(0.f, 0.f, 0.6f + u * 0.25f), d * 36.f + Vec3(0.f, 0.f, u * 0.25f), {0.f, 0.f, u}); } } }
		b.Ball(Mat::Gold, {-2.f, 0.f, 0.f}, {1.8f, 1.8f, 1.4f}, 8, 6);
		break;
	case Gear::RegentSwords:
		Handle(b, Mat::Ink, -13.f, 7.f, 1.6f); Plate(b, Mat::Porcelain, {8.f, 0.f, 0.f}, {1.4f, 7.f, 1.8f}); b.Ball(Mat::PorcelainBlue, {-14.f, 0.f, 0.f}, {2.2f, 2.2f, 2.2f}, 9, 7); Curved(b, Mat::Steel, 9.f, 78.f, 0.f, 3.2f, 2.8f, 0.6f, 12); Curved(b, Mat::Porcelain, 9.f, 46.f, 0.f, 1.2f, 0.7f, 0.85f);
		break;
	case Gear::AnchorAxe:
		Shaft(b, Mat::WoodDark, -52.f, 62.f, 2.2f); Rod(b, Mat::Steel, {48.f, 0.f, 0.f}, {78.f, 0.f, 0.f}, 3.4f, 2.6f);
		{ std::vector<Vec3> l; std::vector<float> h; for (int i = 0; i <= 12; ++i) { const float a = (-78.f + 13.f * static_cast<float>(i)) * kDeg; l.push_back({46.f + std::cos(a) * 32.f, std::sin(a) * 40.f, 0.f}); h.push_back(4.6f * (1.f - 0.6f * std::fabs(static_cast<float>(i) - 6.f) / 6.f)); } BladeStrip(b, Mat::Steel, l, h, 1.8f); for (const float s : {-1.f, 1.f}) { Rod(b, Mat::Steel, {52.f, s * 39.f, 0.f}, {40.f, s * 50.f, 0.f}, 4.f, 0.2f, 6); } }
		for (int i = 0; i < 6; ++i) { const float x = -54.f - 5.f * static_cast<float>(i); Wrap(b, Mat::ArmorDark, 0.f, 3.2f, 2.f, 0.7f, 8, 0.f); MeshPart& p = b.Part(Mat::ArmorDark); const size_t n = p.pos.size() / static_cast<size_t>(i + 1); for (size_t q = p.pos.size() - n; q < p.pos.size(); ++q) { p.pos[q].x += x; if (i % 2) { std::swap(p.pos[q].y, p.pos[q].z); } } }
		break;
	case Gear::CinderMaul:
		// A small furnace on a pole: four drums of basalt with the fire showing between them, and a bronze face at each end.
		Shaft(b, Mat::Leather, -50.f, 60.f, 2.4f); Turned(b, Mat::Bronze, {0.f, 0.f, 0.f}, false, {{0.2f, -56.f}, {2.6f, -55.f}, {4.4f, -52.f}, {3.4f, -49.f}, {2.4f, -48.f}}, 12);
		Turned(b, Mat::Bronze, {0.f, 0.f, 0.f}, false, {{2.5f, 44.f}, {4.8f, 46.f}, {5.2f, 50.f}, {6.6f, 58.f}, {6.8f, 64.f}}, 12); Turned(b, Mat::Bronze, {74.f, 0.f, 0.f}, true, {{10.f, -2.f}, {14.2f, -1.7f}, {14.4f, 0.f}, {14.2f, 1.7f}, {10.f, 2.f}}, 16);
		Turned(b, Mat::Lava, {74.f, 0.f, 0.f}, true, {{10.8f, -20.f}, {11.4f, -10.f}, {11.6f, 0.f}, {11.4f, 10.f}, {10.8f, 20.f}}, 16);
		for (const float s : {-1.f, 1.f})
		{
			for (const float y : {5.6f, 14.4f}) { Turned(b, Mat::Basalt, {74.f, s * y, 0.f}, true, {{9.6f, -3.4f}, {12.4f, -3.2f}, {13.6f, -2.2f}, {13.6f, 2.2f}, {12.4f, 3.2f}, {9.6f, 3.4f}}, 8); }
			Turned(b, Mat::Bronze, {74.f, s * 23.f, 0.f}, true, s > 0.f ? std::vector<Vec2>{{9.6f, -3.6f}, {13.4f, -3.2f}, {14.4f, -1.6f}, {14.4f, 2.6f}, {13.2f, 4.4f}, {10.4f, 4.6f}, {9.4f, 3.2f}, {0.2f, 3.2f}} : std::vector<Vec2>{{0.2f, -3.2f}, {9.4f, -3.2f}, {10.4f, -4.6f}, {13.2f, -4.4f}, {14.4f, -2.6f}, {14.4f, 1.6f}, {13.4f, 3.2f}, {9.6f, 3.6f}}, 16);
		}
		break;
	case Gear::ShardRapier:
		Handle(b, Mat::Leather, -11.f, 5.f, 1.2f); Wrap(b, Mat::Steel, 0.f, 6.f, 6.f, 0.6f, 14, 3.f, -100.f, 100.f); Rod(b, Mat::Steel, {5.f, -7.f, 0.f}, {5.f, 7.f, 0.f}, 0.8f, 0.8f); Curved(b, Mat::Ice, 6.f, 96.f, 0.f, 1.5f, 0.6f, 1.1f, 8); for (int i = 0; i < 4; ++i) { Curved(b, Mat::Ice, 8.f + 10.f * static_cast<float>(i), 13.f, i % 2 ? 6.f : -6.f, 1.4f, 0.2f, 0.6f, 4); }
		break;
	case Gear::FrostShield:
		// Short heavy blade fixed to the rim: the shield is the weapon.
		b.Lathe(Mat::ArmorDark, {0.f, 0.f, 0.f}, {{0.01f, 9.f}, {16.f, 7.f}, {32.f, 1.f}, {33.f, -1.f}, {30.f, -2.f}, {0.01f, 3.f}}, 24); Wrap(b, Mat::Steel, 0.f, 32.5f, 32.5f, 1.5f, 24, 0.f); b.Lathe(Mat::Ice, {0.f, 0.f, 0.6f}, {{0.01f, 13.f}, {6.f, 10.f}, {10.f, 7.4f}}, 8);
		for (int i = 0; i < 6; ++i) { const float a = 60.f * static_cast<float>(i) * kDeg; Rod(b, Mat::Ice, {std::cos(a) * 11.f, std::sin(a) * 11.f, 8.4f}, {std::cos(a) * 30.f, std::sin(a) * 30.f, 3.f}, 1.4f, 0.4f, 6); }
		break;
	case Gear::MasonStaff:
		Shaft(b, Mat::WoodDark, -88.f, 82.f, 2.2f); for (const float s : {-1.f, 1.f}) { Plate(b, Mat::Stone, {s * 90.f, 0.f, 0.f}, {10.f, 7.f, 7.f}); Plate(b, Mat::Bronze, {s * 82.f, 0.f, 0.f}, {2.f, 7.8f, 7.8f}); }
		break;
	case Gear::OarOfNight:
		Rod(b, Mat::WoodDark, {-86.f, 0.f, 0.f}, {60.f, 0.f, 0.f}, 2.2f, 2.f, 10); { std::vector<Vec3> l; std::vector<float> h; for (int i = 0; i <= 10; ++i) { const float u = static_cast<float>(i) / 10.f; l.push_back({56.f + 78.f * u, 0.f, 0.f}); h.push_back(3.f + 9.5f * std::sin(std::min(1.f, u * 1.4f) * kPi * 0.5f) - (u > 0.9f ? 3.f : 0.f)); } BladeStrip(b, Mat::ArmorDark, l, h, 1.4f); for (float& v : h) { v *= 0.35f; } BladeStrip(b, Mat::SpiritViolet, l, h, 1.6f); } Wrap(b, Mat::Rope, 0.f, 2.7f, 2.7f, 0.7f, 10, 0.f); for (Vec3& v : b.Part(Mat::Rope).pos) { v.x += 40.f; }
		break;
	case Gear::WatchSword: Handle(b, Mat::Leather, -12.f, 6.f, 1.5f); Plate(b, Mat::Bronze, {7.f, 0.f, 0.f}, {1.f, 5.f, 1.6f}); Curved(b, Mat::Steel, 8.f, 70.f, 5.f, 3.f, 2.6f, 0.6f); break;
	case Gear::Halberd: Shaft(b, Mat::WoodDark, -92.f, 92.f, 2.f); Curved(b, Mat::Steel, 92.f, 36.f, 0.f, 3.4f, 1.6f, 0.9f); Curved(b, Mat::Steel, 74.f, 24.f, -8.f, 11.f, 8.f, 0.9f, 6); Tassel(b, 70.f); break;
	case Gear::Sling: Rod(b, Mat::Rope, {0.f, 0.f, 0.f}, {30.f, 0.f, 0.f}, 0.7f, 0.7f, 6); b.Ball(Mat::Rock, {33.f, 0.f, 0.f}, {4.2f, 4.f, 4.f}, 9, 7); break;
	case Gear::Censer: Shaft(b, Mat::WoodDark, -74.f, 70.f, 1.8f); b.Lathe(Mat::Bronze, {72.f, 0.f, -20.f}, {{2.f, 0.f}, {8.f, 4.f}, {9.f, 10.f}, {5.f, 16.f}, {1.f, 19.f}}, 12); b.Ball(Mat::Lava, {72.f, 0.f, -11.f}, {6.6f, 6.6f, 4.f}, 10, 6); break;
	case Gear::TowerShield: Loft(b, Mat::Bronze, {{-58.f, 5.f, 26.f}, {-50.f, 9.f, 33.f}, {0.f, 11.f, 36.f}, {50.f, 9.f, 33.f}, {60.f, 4.f, 24.f}}, 20, 0, 0.f, -82.f, 82.f); Loft(b, Mat::ArmorDark, {{-46.f, 11.f, 29.f}, {0.f, 13.f, 32.f}, {46.f, 11.f, 29.f}}, 18, 0, 0.f, -60.f, 60.f); b.Ball(Mat::Bronze, {13.f, 0.f, 0.f}, {5.f, 8.f, 8.f}, 12, 8); break;
	case Gear::Hook: Handle(b, Mat::Leather, -10.f, 8.f, 1.5f); { std::vector<Vec3> l; std::vector<float> h; for (int i = 0; i <= 12; ++i) { const float a = (190.f - 20.f * static_cast<float>(i)) * kDeg; l.push_back({28.f + std::cos(a) * 20.f, std::sin(a) * 16.f + 6.f, 0.f}); h.push_back(2.4f * (1.f - static_cast<float>(i) / 13.f)); } BladeStrip(b, Mat::Steel, l, h, 0.8f); } break;
	case Gear::Halo: Disc(b, 38.f); Tip(b); for (MeshPart& p : b.parts) { for (Vec3& v : p.pos) { v.z += 20.f; } } break;
	case Gear::MasonHammer:
		// A mallet for cutting mountains: a stone head, worn round at both faces, in bronze straps.
		Shaft(b, Mat::WoodDark, -42.f, 72.f, 2.6f); Turned(b, Mat::Bronze, {0.f, 0.f, 0.f}, false, {{0.2f, -47.f}, {3.2f, -46.f}, {4.6f, -43.f}, {3.6f, -39.f}, {2.4f, -38.f}}, 12);
		Turned(b, Mat::Stone, {78.f, 0.f, 0.f}, true, {{0.2f, -25.5f}, {8.5f, -25.f}, {12.6f, -23.f}, {13.4f, -18.f}, {12.2f, -8.f}, {12.f, 0.f}, {12.2f, 8.f}, {13.4f, 18.f}, {12.6f, 23.f}, {8.5f, 25.f}, {0.2f, 25.5f}}, 16);
		for (const float y : {-13.f, 13.f}) { Turned(b, Mat::Bronze, {78.f, 0.f, 0.f}, true, {{12.f, y - 2.6f}, {14.2f, y - 2.1f}, {14.8f, y}, {14.2f, y + 2.1f}, {12.f, y + 2.6f}}, 16); }
		Turned(b, Mat::Bronze, {0.f, 0.f, 0.f}, false, {{2.6f, 60.f}, {5.8f, 62.f}, {6.4f, 66.f}, {4.6f, 69.f}}, 12); Turned(b, Mat::Bronze, {0.f, 0.f, 0.f}, false, {{5.6f, 89.f}, {5.2f, 93.f}, {0.2f, 94.f}}, 8);
		break;
	case Gear::MasonChisel:
		Turned(b, Mat::Steel, {0.f, 0.f, 0.f}, false, {{0.2f, -25.f}, {4.4f, -24.4f}, {5.2f, -22.4f}, {3.2f, -19.f}, {2.6f, -8.f}, {2.9f, 14.f}, {3.6f, 26.f}, {3.f, 40.f}, {1.6f, 47.f}}, 8); Turned(b, Mat::Leather, {0.f, 0.f, 0.f}, false, {{2.6f, -7.f}, {3.3f, -6.f}, {3.5f, 4.f}, {3.4f, 11.f}, {2.7f, 12.f}}, 12); Turned(b, Mat::Bronze, {0.f, 0.f, 0.f}, false, {{2.8f, 13.f}, {4.2f, 13.6f}, {4.2f, 16.4f}, {2.9f, 17.f}}, 12);
		Curved(b, Mat::Steel, 38.f, 27.f, 0.f, 2.6f, 5.8f, 1.7f, 6);
		break;
	case Gear::AnchorChain: Links(b, Mat::ArmorDark, Cast::kChainRun, 4); break;
	default: break;
	}
}
void MakeGear(Gear g, Builder& b) { if (!ForgeGear(g, b)) { KinGear(g, b); } }
void Bound(KitMesh& m)
{
	for (MeshPart& p : m.parts) { for (Vec2& v : p.uv) { v.x *= 2.6f; v.y *= 2.6f; } }
	m.lo = {1e9f, 1e9f, 1e9f}; m.hi = {-1e9f, -1e9f, -1e9f};
	for (const MeshPart& p : m.parts) { for (const Vec3& v : p.pos) { m.lo = {std::min(m.lo.x, v.x), std::min(m.lo.y, v.y), std::min(m.lo.z, v.z)}; m.hi = {std::max(m.hi.x, v.x), std::max(m.hi.y, v.y), std::max(m.hi.z, v.z)}; } }
	if (m.parts.empty()) { m.lo = m.hi = {}; }
}

/** Four legs, a barrel and a tail. The chest sits ahead of the hips. */
void Animal(FigureDef& d, Mat hide, float len, float girth, float leg, float neck, float snout, float ear, Mat eye, float tail)
{
	d.beast = true;
	d.p.hip = leg; d.p.waist = len; d.p.thigh = d.p.shin = leg * 0.5f; d.p.upper = d.p.fore = leg * 0.5f; d.p.ankle = 0.f; d.p.hipW = girth * 0.62f; d.p.shoulderW = girth * 0.62f; d.p.neck = neck;
	With(d, Joint::Pelvis, [&](Builder& b) { b.Ball(hide, {len * 0.28f, 0.f, girth * 0.2f}, {len * 0.52f, girth * 0.86f, girth}, 16, 12); b.Ball(hide, {-2.f, 0.f, girth * 0.1f}, {girth * 0.95f, girth * 0.88f, girth * 1.02f}, 12, 10); });
	With(d, Joint::Chest, [&](Builder& b) { b.Ball(hide, {0.f, 0.f, girth * 0.1f}, {girth * 1.1f, girth * 0.96f, girth * 1.14f}, 14, 11); Rod(b, hide, {girth * 0.4f, 0.f, girth * 0.4f}, {girth * 0.5f + neck * 0.72f, 0.f, girth * 0.5f + neck * 0.72f}, girth * 0.62f, girth * 0.42f, 10); });
	With(d, Joint::Head, [&](Builder& b) { b.Ball(hide, {snout * 0.2f, 0.f, 0.f}, {snout * 0.62f, snout * 0.48f, snout * 0.5f}, 12, 9); Loft(b, hide, {{-snout * 0.34f, snout * 0.3f, snout * 0.2f, snout * 0.85f}, {-snout * 0.1f, snout * 0.52f, snout * 0.28f, snout * 0.74f}, {snout * 0.12f, snout * 0.3f, snout * 0.24f, snout * 0.6f}}, 10); b.Ball(Mat::Ink, {snout * 1.24f, 0.f, -snout * 0.08f}, {snout * 0.1f, snout * 0.11f, snout * 0.09f}, 7, 5); for (const float s : {-1.f, 1.f}) { b.Ball(eye, {snout * 0.56f, s * snout * 0.32f, snout * 0.2f}, {snout * 0.1f, snout * 0.08f, snout * 0.1f}, 7, 5); Rod(b, hide, {-snout * 0.1f, s * snout * 0.32f, snout * 0.32f}, {-snout * 0.2f, s * snout * 0.44f, snout * 0.4f + ear}, snout * 0.17f, snout * 0.02f, 6); } });
	for (const Joint j : {Joint::ArmL, Joint::ArmR, Joint::LegL, Joint::LegR}) { With(d, j, [&](Builder& b) { Loft(b, hide, {{girth * 0.2f, girth * 0.42f, girth * 0.3f}, {-leg * 0.2f, girth * 0.36f, girth * 0.27f}, {-leg * 0.52f, girth * 0.18f, girth * 0.17f}}, 10); }); }
	for (const Joint j : {Joint::ForeL, Joint::ForeR, Joint::ShinL, Joint::ShinR}) { With(d, j, [&](Builder& b) { Loft(b, hide, {{2.f, girth * 0.18f, girth * 0.17f}, {-leg * 0.42f, girth * 0.11f, girth * 0.1f}, {-leg * 0.5f, girth * 0.12f, girth * 0.12f}}, 8); b.Ball(hide, {girth * 0.08f, 0.f, -leg * 0.48f}, {girth * 0.22f, girth * 0.15f, girth * 0.1f}, 8, 6); }); }
	With(d, Joint::Tail, [&](Builder& b) { Rod(b, hide, {0.f, 0.f, 0.f}, {-tail * 0.5f, 0.f, tail * 0.1f}, girth * 0.16f, girth * 0.13f, 8); Rod(b, hide, {-tail * 0.5f, 0.f, tail * 0.1f}, {-tail, 0.f, tail * 0.5f}, girth * 0.13f, girth * 0.04f, 8); });
}

#include "FiguresReed.inc"
#include "Guardians.inc"

/** The book of figures. `ahead` makes the twelve of the far shore as if every one of them had its sculpted body already. */
std::vector<FigureDef> MakeFigures(bool ahead)
{
	std::vector<FigureDef> all(static_cast<size_t>(kLooks));
	const auto Def = [&all](Look l, const char* id, float scale) -> FigureDef& { FigureDef& d = all[static_cast<size_t>(l)]; d.id = id; d.scale = scale; for (const Measured& m : kPeople) { if (m.look == l) { d.modelled = true; } } return d; };
	{ // Ren: woven ivory tunic, open ink ring, teal scarf, wide ink-black hakama.
		FigureDef& d = Def(Look::Ren, "Ren", 0.985f);
		Wear w; w.skin = Mat::Skin; w.top = w.sleeve = Mat::Ivory; w.trouser = Mat::Hakama; w.belt = Mat::Ink; w.boot = Mat::Leather; w.hakama = w.scarf = w.collar = true; w.bulk = 1.04f; w.cut = 0;
		Body(d, w); d.scarf = true;
		With(d, Joint::Chest, [](Builder& b) { InkRing(b, 1.04f); const std::vector<Ring> t = Torso(1.04f); std::vector<Vec3> l; for (int i = 0; i <= 8; ++i) { const float z = 38.f - 5.4f * static_cast<float>(i); l.push_back({Across(t, z, true) + 0.4f, 0.f, z}); } b.Cloth(Mat::Ink, l, {0.f, 1.f, 0.f}, 3.4f); for (int i = 0; i < 3; ++i) { const float z = 27.f - 8.f * static_cast<float>(i); Rod(b, Mat::Leather, {Across(t, z, true) + 0.7f, -4.f, z}, {Across(t, z, true) + 0.7f, 4.f, z}, 0.75f, 0.75f, 6); b.Ball(Mat::Leather, {Across(t, z, true) + 1.f, 1.8f, z}, {0.9f, 1.3f, 1.3f}, 7, 5); } Loft(b, Mat::Ivory, {{-4.f, 14.6f, 17.6f}, {-7.f, 13.9f, 16.9f}, {-9.6f, 14.2f, 17.2f}, {-10.6f, 12.4f, 15.f}}, 20, 10, 0.03f); });
		With(d, Joint::Pelvis, [](Builder& b) { for (const float s : {-1.f, 1.f}) { b.Cloth(Mat::Rope, {{14.5f, 7.f + s * 1.5f, 9.f}, {17.6f, 7.f + s * 3.f, -8.f}, {18.6f, 7.f + s * 3.6f, -24.f - 8.f * s}}, {0.f, 1.f, 0.f}, 4.f); } b.Ball(Mat::Rope, {14.4f, 7.f, 10.f}, {2.4f, 3.4f, 2.8f}, 8, 6); Loft(b, Mat::Hakama, {{12.f, 13.f, 15.6f}, {0.f, 15.6f, 18.4f}, {-14.f, 17.f, 20.4f}}, 30, 11, 0.07f); });
		d.main = Gear::Refrain;
	}
	// The mounts. Each is one modelled body on the skeleton that its build gives it.
	for (int i = 0; i < kMounts; ++i) { FigureDef& d = Def(LookOf(static_cast<Mount>(i)), GetMount(static_cast<Mount>(i)).name, 1.f); d.mount = d.modelled = d.still = true; }
	{ // His sister: the same scarf colour as a sash, older than she should be.
		FigureDef& d = Def(Look::Sister, "Sister", 0.88f); Wear w; w.skin = Mat::Skin; w.top = w.sleeve = Mat::Ivory; w.trouser = Mat::Ivory; w.belt = Mat::ClothTeal; w.trim = Mat::ClothTeal; w.cut = 3; w.robe = true; w.hem = 78.f; w.flare = 0.72f; w.bulk = 0.84f; Body(d, w);
	}
	const Mat tops[6] = {Mat::ClothBlue, Mat::ClothRed, Mat::ClothGrey, Mat::ClothTeal, Mat::ClothCream, Mat::Leather}, trims[6] = {Mat::ClothCream, Mat::ClothCream, Mat::ClothBlue, Mat::Ivory, Mat::ClothRed, Mat::ClothCream};
	const char* towns[6] = {"Town0", "Town1", "Town2", "Town3", "Town4", "Town5"};
	const int cuts[6] = {4, 3, 2, 5, 3, 2};
	for (int i = 0; i < 6; ++i) { FigureDef& d = Def(static_cast<Look>(static_cast<int>(Look::Town0) + i), towns[i], 0.9f + 0.028f * static_cast<float>((i * 5) % 6)); Wear w; w.skin = i % 2 ? Mat::Skin : Mat::SkinPale; w.top = w.sleeve = tops[i]; w.trim = trims[i]; w.trouser = i % 3 ? Mat::ClothGrey : Mat::Hakama; w.cut = cuts[i]; w.robe = i % 2 == 1; w.hem = 66.f; w.flare = 0.74f; w.bulk = 0.88f + 0.06f * static_cast<float>(i % 3); Body(d, w); }
	Animal(Def(Look::Cat, "Cat", 1.f), Mat::Hair, 26.f, 7.f, 14.f, 7.f, 7.4f, 4.f, Mat::SpiritGold, 26.f);
	Animal(Def(Look::Deer, "Deer", 1.f), Mat::Fur, 74.f, 20.f, 72.f, 46.f, 17.f, 9.f, Mat::Ink, 14.f);
	With(all[static_cast<size_t>(Look::Deer)], Joint::Head, [](Builder& b) { for (const float s : {-1.f, 1.f}) { const Vec3 a{-3.f, s * 5.f, 8.f}, c{-12.f, s * 14.f, 26.f}, e{-2.f, s * 20.f, 44.f}; Rod(b, Mat::DeadBark, a, c, 1.6f, 1.2f, 6); Rod(b, Mat::DeadBark, c, e, 1.2f, 0.4f, 6); Rod(b, Mat::DeadBark, c, c + Vec3(12.f, s * 2.f, 8.f), 1.f, 0.3f, 6); } });
	{ FigureDef& d = Def(Look::Gull, "Gull", 1.f); d.still = true; With(d, Joint::Pelvis, [](Builder& b) { b.Ball(Mat::Mask, {0.f, 0.f, 16.f}, {13.f, 6.f, 6.f}, 12, 8); b.Ball(Mat::Mask, {11.f, 0.f, 24.f}, {5.f, 4.f, 4.4f}, 10, 7); Rod(b, Mat::Gold, {15.f, 0.f, 23.6f}, {21.f, 0.f, 22.f}, 1.3f, 0.3f, 6); for (const float s : {-1.f, 1.f}) { b.Ball(Mat::ClothGrey, {-3.f, s * 5.4f, 17.f}, {13.f, 1.6f, 4.6f}, 10, 6); Rod(b, Mat::Gold, {0.f, s * 2.4f, 11.f}, {1.f, s * 2.4f, 0.f}, 0.5f, 0.5f, 5); b.Ball(Mat::Ink, {13.4f, s * 3.2f, 25.f}, {0.7f, 0.6f, 0.7f}, 6, 4); } }); }
	{ // A wandering spirit: a hooded outline with nothing solid in it.
		FigureDef& d = Def(Look::Shade, "Shade", 0.96f); d.still = false; Wear w; w.skin = w.top = w.sleeve = w.trouser = w.belt = w.boot = w.trim = Mat::SpiritCyan; w.cut = 5; w.robe = true; w.hem = 88.f; w.flare = 0.78f; w.face = false; w.bulk = 0.84f; Body(d, w); for (const Joint j : {Joint::LegL, Joint::LegR, Joint::ShinL, Joint::ShinR, Joint::FootL, Joint::FootR}) { d.parts[static_cast<size_t>(j)] = {}; }
		With(d, Joint::Head, [](Builder& b) { for (const float s : {-1.f, 1.f}) { b.Ball(Mat::Porcelain, {8.4f, s * 3.f, 17.f}, {1.f, 1.5f, 1.f}, 7, 5); } });
	}
	{ FigureDef& d = Def(Look::Watchman, "Watchman", 1.f); Wear w; w.top = w.sleeve = Mat::ClothBlue; w.trouser = Mat::Hakama; w.cut = 6; w.plates = true; w.trim = Mat::ClothRed; Body(d, w); d.main = Gear::WatchSword; }
	{ FigureDef& d = Def(Look::Halberdier, "Halberdier", 1.055f); Wear w; w.top = w.sleeve = Mat::RobeRed; w.trouser = Mat::Hakama; w.cut = 6; w.plates = true; w.bulk = 1.1f; w.plateTrim = Mat::Gold; Body(d, w); d.main = Gear::Halberd; d.hands = 2; }
	{ FigureDef& d = Def(Look::Slinger, "Slinger", 0.97f); Wear w; w.skin = Mat::Skin; w.top = w.sleeve = Mat::ClothGrey; w.longSleeve = false; w.cut = 5; w.bulk = 0.9f; w.trim = Mat::Rope; Body(d, w); d.main = Gear::Sling; With(d, Joint::Pelvis, [](Builder& b) { b.Ball(Mat::Leather, {-4.f, 19.f, 0.f}, {7.f, 5.f, 8.f}, 10, 8); }); }
	{ FigureDef& d = Def(Look::Chanter, "Chanter", 1.f); Wear w; w.top = w.sleeve = Mat::Basalt; w.trim = Mat::Lava; w.cut = 7; w.robe = true; w.hem = 82.f; w.flare = 0.86f; w.gloves = true; Body(d, w); d.main = Gear::Censer; }
	Animal(Def(Look::Hound, "Hound", 1.f), Mat::Hair, 66.f, 19.f, 62.f, 22.f, 19.f, 12.f, Mat::LanternGlow, 52.f);
	With(all[static_cast<size_t>(Look::Hound)], Joint::Chest, [](Builder& b) { b.Tube(Mat::Bronze, {17.f, 0.f, -14.f}, {17.f, 0.f, -11.f}, 5.f, 5.f, 10, false, true); b.Ball(Mat::LanternGlow, {17.f, 0.f, -21.f}, {6.f, 6.f, 7.f}, 12, 9); b.Tube(Mat::Bronze, {17.f, 0.f, -30.f}, {17.f, 0.f, -27.f}, 4.f, 5.f, 10, false, true); });
	{ FigureDef& d = Def(Look::Bulwark, "Bulwark", 1.26f); Wear w; w.top = w.sleeve = Mat::ArmorDark; w.trouser = Mat::ArmorDark; w.plate = Mat::Bronze; w.plateTrim = Mat::Gold; w.plates = w.gloves = true; w.bulk = 1.42f; w.cut = 6; w.face = false; Body(d, w); d.p.shoulderW = 24.f; d.main = Gear::WatchSword; d.off = Gear::TowerShield; With(d, Joint::Head, [](Builder& b) { b.Ball(Mat::Bronze, {0.f, 0.f, 16.f}, {10.6f, 9.4f, 11.f}, 14, 10); Plate(b, Mat::Lava, {10.f, 0.f, 17.f}, {0.8f, 5.6f, 0.8f}); }); With(d, Joint::Chest, [](Builder& b) { Loft(b, Mat::Bronze, {{-6.f, 19.f, 22.f}, {10.f, 20.f, 25.f}, {28.f, 20.f, 27.f}, {37.f, 14.f, 20.f}}, 18); b.Lathe(Mat::Gold, {0.f, 0.f, 0.f}, {{0.01f, 0.01f}, {0.02f, 0.02f}}, 6); }); }
	{ FigureDef& d = Def(Look::Veiled, "Veiled", 0.985f); Wear w; w.top = w.sleeve = w.trouser = Mat::Ink; w.trim = Mat::ClothRed; w.cut = 5; w.bulk = 0.88f; w.face = false; Body(d, w); d.main = d.off = Gear::Hook; d.hands = 3; With(d, Joint::Head, [](Builder& b) { b.Ball(Mat::Ink, {0.f, 0.f, 17.f}, {9.f, 7.8f, 10.f}, 12, 9); for (const float s : {-1.f, 1.f}) { b.Ball(Mat::SpiritViolet, {8.6f, s * 3.2f, 18.f}, {0.6f, 1.6f, 0.6f}, 7, 5); } }); }
	{ FigureDef& d = Def(Look::Husk, "Husk", 0.95f); Wear w; w.skin = Mat::ClothGrey; w.top = w.sleeve = Mat::StoneMoss; w.trouser = Mat::StoneMoss; w.cut = 3; w.hair = Mat::Leaf; w.bulk = 0.8f; w.longSleeve = false; w.trim = Mat::Rope; Body(d, w); }
	{ FigureDef& d = Def(Look::Singer, "Singer", 1.25f); Wear w; w.top = w.sleeve = Mat::Snow; w.trim = Mat::Bronze; w.skin = Mat::Mask; w.cut = 5; w.robe = true; w.hem = 90.f; w.flare = 0.82f; w.face = false; Body(d, w); With(d, Joint::Head, [](Builder& b) { b.Ball(Mat::Mask, {0.6f, 0.f, 16.f}, {8.6f, 7.4f, 11.f}, 14, 10); b.Ball(Mat::Ink, {8.6f, 0.f, 10.5f}, {1.4f, 2.4f, 3.2f}, 10, 8); }); }
	{ FigureDef& d = Def(Look::Dummy, "Dummy", 1.f); d.still = true; With(d, Joint::Pelvis, [](Builder& b) { b.Tube(Mat::WoodDark, {0.f, 0.f, -2.f}, {0.f, 0.f, 172.f}, 9.f, 8.f, 12, false, true); b.Tube(Mat::WoodDark, {0.f, -52.f, 132.f}, {0.f, 52.f, 132.f}, 5.f, 5.f, 10, false, true); for (const float z : {70.f, 88.f, 106.f, 124.f, 148.f}) { b.Tube(Mat::Rope, {0.f, 0.f, z - 6.f}, {0.f, 0.f, z + 6.f}, 14.f, 14.f, 14, false, true); } Plate(b, Mat::ClothRed, {15.f, 0.f, 112.f}, {0.6f, 9.f, 9.f}, {0.f, 0.f, 45.f}); Plate(b, Mat::Stone, {0.f, 0.f, 4.f}, {30.f, 30.f, 8.f}); }); }

	// The twelve guardians.
	{ // Bellkeeper: pale mask, bronze disc, red robe over lamellar.
		FigureDef& d = Def(Look::Bellkeeper, "Bellkeeper", 1.34f); d.p.thigh = 47.f; d.p.shin = 45.f; d.p.hip = 100.f;
		Wear w; w.top = w.sleeve = Mat::RobeRed; w.trouser = Mat::ArmorDark; w.trim = Mat::Gold; w.cut = 7; w.face = false; w.robe = w.plates = w.gloves = true; w.hem = 82.f; w.flare = 1.12f; w.bulk = 1.02f; w.belt = Mat::Ink; w.plateTrim = Mat::Bronze; Body(d, w); d.main = Gear::TollGlaive; d.hands = 2; d.halo = true;
		With(d, Joint::Head, [](Builder& b) { Plate(b, Mat::SpiritGold, {10.f, 0.f, 20.f}, {0.4f, 0.4f, 7.f}, {-6.f, 0.f, 0.f}); });
		With(d, Joint::Chest, [](Builder& b) { for (int i = 0; i < 5; ++i) { const float z = 4.f + 6.f * static_cast<float>(i); Plate(b, Mat::ArmorDark, {13.4f, 0.f, z}, {0.9f, 6.5f - 0.6f * static_cast<float>(i), 2.6f}, {8.f, 0.f, i % 2 ? 9.f : -9.f}); } for (const float s : {-1.f, 1.f}) { Loft(b, Mat::Gold, {{40.f, 7.f, 5.f, 0.f, s * 14.f}, {36.f, 10.f, 9.f, 0.f, s * 18.f}, {30.f, 11.f, 9.f, 0.f, s * 21.f}}, 14); Loft(b, Mat::RobeRed, {{41.f, 5.f, 4.f, 0.f, s * 14.f}, {37.f, 8.6f, 7.8f, 0.f, s * 18.2f}, {32.f, 10.f, 8.4f, 0.f, s * 21.4f}}, 14); } });
		With(d, Joint::Pelvis, [](Builder& b) { Wrap(b, Mat::Gold, 0.f, 0.f, 4.6f, 0.9f, 4, 0.f); for (Vec3& v : b.Part(Mat::Gold).pos) { v = {v.x + 16.f, v.y, v.z + 10.f}; } for (int i = 0; i < 4; ++i) { const float a = 90.f * static_cast<float>(i) * kDeg, c = a + 90.f * kDeg; Rod(b, Mat::Gold, {16.f, std::cos(a) * 6.f, 10.f + std::sin(a) * 6.f}, {16.f, std::cos(c) * 6.f, 10.f + std::sin(c) * 6.f}, 0.9f, 0.9f, 5); } for (const float s : {-1.f, 1.f}) { Vec3 last; for (int i = 0; i <= 6; ++i) { const float u = static_cast<float>(i) / 6.f; const Vec3 p{16.f - 12.f * u, s * (3.f + 16.f * u), 8.f - 14.f * std::sin(u * kPi)}; if (i) { Rod(b, Mat::ClothRed, last, p, 0.9f, 0.9f, 6); } last = p; } } b.Cloth(Mat::RobeRed, {{17.f, 0.f, 4.f}, {20.f, 0.f, -26.f}, {22.f, 0.f, -58.f}}, {0.f, 1.f, 0.f}, 7.f); });
	}
	{ // Silk Widow: black silk, red wire, six thin spindles behind her.
		FigureDef& d = Def(Look::SilkWidow, "SilkWidow", 1.16f); Wear w; w.skin = Mat::Mask; w.top = w.sleeve = Mat::Ink; w.trim = Mat::ClothRed; w.belt = Mat::ClothRed; w.trouser = Mat::Ink; w.cut = 3; w.robe = true; w.hem = 84.f; w.flare = 0.95f; w.bulk = 0.84f; Body(d, w); d.main = d.off = Gear::SpindleKnives; d.hands = 3;
		Extra(d, Joint::Chest, [](Builder& b) { for (int i = 0; i < 3; ++i) { for (const float s : {-1.f, 1.f}) { const float e = 0.9f - 0.7f * static_cast<float>(i); const Vec3 a{-10.f, s * 6.f, 26.f}, c{-34.f, s * (34.f + 8.f * static_cast<float>(i)), 40.f + 34.f * e}, f{-20.f, s * (66.f + 6.f * static_cast<float>(i)), 26.f + 62.f * e - 30.f}; Rod(b, Mat::ArmorDark, a, c, 1.8f, 1.5f, 7); Rod(b, Mat::ArmorDark, c, f, 1.5f, 0.2f, 7); b.Ball(Mat::ClothRed, c, {2.4f, 2.4f, 2.4f}, 8, 6); } } });
	}
	{ // Antler King: bark, moss and a crown of thorns.
		FigureDef& d = Def(Look::AntlerKing, "AntlerKing", 1.75f); d.p.shoulderW = 25.f; Wear w; w.skin = w.top = w.sleeve = Mat::Fur; w.trouser = Mat::Bark; w.trim = Mat::Leaf; w.belt = Mat::Bark; w.boot = Mat::Bark; w.cut = 1; w.face = false; w.bulk = 1.4f; w.robe = true; w.longSleeve = false; w.hem = 48.f; w.flare = 0.95f; Body(d, w); d.main = Gear::BriarSpear; d.hands = 2; d.giant = d.modelled; d.jaw = {2.39f, 0.f, 9.87f};
		With(d, Joint::Head, [](Builder& b) { Loft(b, Mat::Mask, {{2.f, 3.f, 3.f, 18.f}, {8.f, 6.f, 4.6f, 13.f}, {15.f, 10.f, 7.f, 5.f}, {23.f, 9.6f, 8.f, 1.f}, {29.f, 5.f, 5.f, -1.f}}, 14); for (const float s : {-1.f, 1.f}) { b.Ball(Mat::SpiritGold, {8.f, s * 5.8f, 18.f}, {1.f, 0.8f, 1.f}, 7, 5); Vec3 a{-2.f, s * 5.f, 27.f}; const Vec3 way[4] = {{-8.f, s * 18.f, 40.f}, {-4.f, s * 32.f, 58.f}, {4.f, s * 36.f, 80.f}, {2.f, s * 28.f, 100.f}}; float r = 2.8f; for (int i = 0; i < 4; ++i) { Rod(b, Mat::DeadBark, a, way[i], r, r * 0.78f, 8); if (i < 3) { Rod(b, Mat::DeadBark, way[i], way[i] + Vec3(18.f, s * -4.f, 14.f + 4.f * static_cast<float>(i)), r * 0.7f, 0.2f, 7); Rod(b, Mat::DeadBark, way[i], way[i] + Vec3(-12.f, s * 9.f, 12.f), r * 0.6f, 0.2f, 7); } a = way[i]; r *= 0.78f; } } });
		With(d, Joint::Chest, [](Builder& b) { Rng g(9); for (int i = 0; i < 26; ++i) { const float a = g.R(60.f, 300.f), z = g.R(18.f, 40.f); b.Ball(i % 3 ? Mat::Leaf : Mat::Maple, {std::cos(a * kDeg) * 17.f, std::sin(a * kDeg) * 25.f, z}, {g.R(4.f, 7.f), g.R(4.f, 7.f), g.R(3.f, 5.f)}, 7, 5); } });
	}
	{ // Moth Oracle: a mask between dusty wings.
		FigureDef& d = Def(Look::MothOracle, "MothOracle", 1.33f); Wear w; w.skin = Mat::Mask; w.top = w.sleeve = Mat::ClothCream; w.trim = Mat::Gold; w.trouser = Mat::Ivory; w.cut = 7; w.face = false; w.robe = true; w.hem = 92.f; w.flare = 0.8f; w.bulk = 0.84f; Body(d, w); d.main = d.off = Gear::DustFans; d.hands = 3;
		With(d, Joint::Head, [](Builder& b) { for (const float s : {-1.f, 1.f}) { Vec3 a{4.f, s * 3.f, 29.f}; for (int i = 0; i < 6; ++i) { const Vec3 c = a + Vec3(1.f, s * (2.f + static_cast<float>(i)), 5.f - 0.8f * static_cast<float>(i)); Rod(b, Mat::Fur, a, c, 0.6f, 0.5f, 5); Rod(b, Mat::Fur, a, a + Vec3(-3.f, s * 3.f, 3.f), 0.4f, 0.1f, 4); a = c; } b.Ball(Mat::Ink, {7.6f, s * 4.f, 18.f}, {1.6f, 2.6f, 3.2f}, 9, 7); } });
		Extra(d, Joint::Back, [](Builder& b) { for (const float s : {-1.f, 1.f}) { std::vector<Vec3> g; const int cols = 9, rows = 7; for (int r = 0; r < rows; ++r) { for (int c = 0; c < cols; ++c) { const float u = static_cast<float>(c) / 8.f, v = static_cast<float>(r) / 6.f, a = Lerp(66.f, -62.f, u) * kDeg, len = (84.f - 26.f * std::fabs(std::sin(u * kPi * 1.5f))) * v; g.push_back({-4.f - 16.f * v * v, s * (6.f + std::cos(a) * len), std::sin(a) * len}); } } b.Smoothed(Mat::ClothCream, g, cols, rows, {60.f, 0.f, 0.f}); b.Smoothed(Mat::ClothCream, g, cols, rows, {60.f, 0.f, 0.f}, true); for (const float z : {24.f, -20.f}) { b.Ball(Mat::Ink, {-13.f, s * 48.f, z}, {4.f, 10.f, 10.f}, 12, 8); b.Ball(Mat::Gold, {-13.f, s * 48.f, z}, {4.6f, 6.4f, 6.4f}, 12, 8); b.Ball(Mat::Ink, {-13.f, s * 48.f, z}, {5.f, 3.f, 3.f}, 10, 6); } } });
	}
	{ // Porcelain Regent: six arms, blue flowers, violet cracks.
		FigureDef& d = Def(Look::PorcelainRegent, "PorcelainRegent", 2.15f); d.arms = 6; d.p.shoulderW = 25.f; d.p.shoulderZ = 34.f; d.more[0] = {-8.5f, -2.f, 8.5f}; d.more[1] = {-5.f, -4.5f, -15.f}; Wear w; w.skin = Mat::Porcelain; w.top = w.sleeve = w.trouser = Mat::Porcelain; w.plate = Mat::Porcelain; w.plateTrim = Mat::PorcelainBlue; w.plates = w.gloves = true; w.trim = Mat::PorcelainBlue; w.belt = Mat::Ink; w.boot = Mat::Porcelain; w.cut = 1; w.face = false; w.bulk = 1.22f; Body(d, w); d.main = d.off = Gear::RegentSwords; d.hands = 3; d.halo = false; d.giant = d.modelled;
		With(d, Joint::Head, [](Builder& b) { Loft(b, Mat::Porcelain, {{4.f, 2.f, 2.4f, 7.f}, {9.f, 6.f, 5.6f, 4.f}, {17.f, 9.4f, 7.8f, 1.f}, {25.f, 9.4f, 8.f}, {31.f, 5.f, 5.f, -1.f}, {34.f, 0.6f, 0.6f, -1.f}}, 16); for (const float s : {-1.f, 1.f}) { b.Ball(Mat::SpiritViolet, {8.8f, s * 3.4f, 17.f}, {0.9f, 1.8f, 0.6f}, 8, 5); Rod(b, Mat::Porcelain, {2.f, s * 7.f, 26.f}, {4.f, s * 15.f, 40.f}, 2.2f, 0.2f, 7); } b.Lathe(Mat::PorcelainBlue, {-1.f, 0.f, 31.f}, {{4.f, 0.f}, {2.f, 5.f}, {0.4f, 14.f}}, 8); });
		With(d, Joint::Back, [](Builder& b) { Wrap(b, Mat::ArmorDark, 0.f, 26.f, 26.f, 1.7f, 28, 0.f); for (int i = 0; i < 9; ++i) { const float a = (-20.f + 27.5f * static_cast<float>(i)) * kDeg; Rod(b, Mat::Bronze, {std::cos(a) * 26.f, std::sin(a) * 26.f, 0.f}, {std::cos(a) * 34.f, std::sin(a) * 34.f, 0.f}, 1.8f, 0.2f, 6); } Tip(b); for (MeshPart& p : b.parts) { for (Vec3& v : p.pos) { v.z += 8.f; } } });
		With(d, Joint::Chest, [](Builder& b) { for (int i = 0; i < 6; ++i) { const float a = 60.f * static_cast<float>(i) * kDeg; b.Ball(Mat::PorcelainBlue, {16.f, std::cos(a) * 5.4f, 24.f + std::sin(a) * 5.4f}, {1.2f, 3.4f, 3.4f}, 9, 6); } b.Ball(Mat::Gold, {16.8f, 0.f, 24.f}, {1.2f, 2.f, 2.f}, 8, 6); Rng g(4); for (int i = 0; i < 9; ++i) { const float s = i % 2 ? 1.f : -1.f; const Vec3 a{14.f, s * g.R(4.f, 12.f), g.R(-4.f, 14.f)}; Rod(b, Mat::SpiritViolet, a, a + Vec3(0.6f, s * g.R(1.f, 4.f), g.R(3.f, 7.f)), 0.5f, 0.3f, 4); } });
		for (const auto& e : {std::array<Joint, 3>{Joint::ArmL2, Joint::ForeL2, Joint::HandL2}, std::array<Joint, 3>{Joint::ArmR2, Joint::ForeR2, Joint::HandR2}, std::array<Joint, 3>{Joint::ArmL3, Joint::ForeL3, Joint::HandL3}, std::array<Joint, 3>{Joint::ArmR3, Joint::ForeR3, Joint::HandR3}})
		{
			const bool left = e[0] == Joint::ArmL2 || e[0] == Joint::ArmL3;
			if (!d.modelled)
			{
				d.parts[static_cast<size_t>(e[0])] = d.parts[static_cast<size_t>(left ? Joint::ArmL : Joint::ArmR)]; d.parts[static_cast<size_t>(e[1])] = d.parts[static_cast<size_t>(left ? Joint::ForeL : Joint::ForeR)]; d.parts[static_cast<size_t>(e[2])] = d.parts[static_cast<size_t>(left ? Joint::HandL : Joint::HandR)];
			}
			// These hands never let go, so the sword is part of them.
			Builder s; MakeGear(Gear::RegentSwords, s);
			for (MeshPart& p : s.parts)
			{
				if (!d.modelled) { for (Vec3& v : p.pos) { v = v + Vec3(1.f, 0.f, -6.f); } continue; }
				// A modelled hand closes round its own Y, thumb first, with the edge at the knuckles.
				const float k = left ? 1.f : -1.f;
				const auto Turn = [k](const Vec3& v) { return Vec3(-k * v.z, k * v.x, -v.y); };
				for (size_t n = 0; n < p.pos.size(); ++n) { p.pos[n] = Turn(p.pos[n]) + Vec3(-4.f, 0.f, -8.f); p.nrm[n] = Turn(p.nrm[n]); }
			}
			Add(d, e[2], s);
		}
	}
	{ // Keel Eater: a drowned hulk under a ship's ribs.
		FigureDef& d = Def(Look::KeelEater, "KeelEater", 2.3f); d.p.shoulderW = 27.f; Wear w; w.skin = w.top = w.sleeve = Mat::StoneMoss; w.trouser = Mat::StoneDark; w.trim = Mat::Rope; w.belt = Mat::Rope; w.boot = Mat::StoneMoss; w.cut = 1; w.face = false; w.longSleeve = false; w.bulk = 1.5f; Body(d, w); d.main = Gear::AnchorAxe; d.hands = 2; d.giant = d.modelled; d.jaw = {-4.57f, 0.f, -1.15f}; d.tail = {-12.5f, 0.f, -1.5f}; d.links[0] = 52.f; d.links[1] = 48.f; d.links[2] = 44.f;
		With(d, Joint::Head, [](Builder& b) { b.Ball(Mat::StoneMoss, {2.f, 0.f, 15.f}, {13.f, 12.f, 11.f}, 14, 10); b.Ball(Mat::Ink, {9.f, 0.f, 8.f}, {8.f, 9.f, 4.6f}, 12, 8); for (int i = 0; i < 9; ++i) { const float a = (-56.f + 14.f * static_cast<float>(i)) * kDeg; Rod(b, Mat::Mask, {8.f + std::cos(a) * 8.f, std::sin(a) * 9.f, 11.f}, {9.f + std::cos(a) * 8.f, std::sin(a) * 9.f, 5.f}, 1.2f, 0.1f, 5); } for (const float s : {-1.f, 1.f}) { b.Ball(Mat::SpiritCyan, {11.f, s * 6.f, 18.f}, {1.4f, 1.4f, 1.4f}, 8, 6); } });
		With(d, Joint::Back, [](Builder& b) { for (int i = 0; i < 6; ++i) { const float z = -26.f + 13.f * static_cast<float>(i), w0 = 30.f + 6.f * std::sin(static_cast<float>(i) * 0.7f); for (const float s : {-1.f, 1.f}) { Rod(b, Mat::WoodDark, {-6.f, 0.f, z}, {-20.f, s * w0 * 0.7f, z + 5.f}, 3.f, 2.6f, 7); Rod(b, Mat::WoodDark, {-20.f, s * w0 * 0.7f, z + 5.f}, {-6.f, s * w0, z + 20.f}, 2.6f, 1.2f, 7); } } Rod(b, Mat::WoodDark, {-10.f, 0.f, -40.f}, {-16.f, 0.f, 62.f}, 4.f, 2.6f, 8); b.Cloth(Mat::Sail, {{-16.f, 0.f, 58.f}, {-26.f, 0.f, 36.f}, {-30.f, 0.f, 8.f}}, {0.f, 1.f, 0.f}, 44.f); });
	}
	{ // Kiln Saint: a furnace that walks.
		FigureDef& d = Def(Look::KilnSaint, "KilnSaint", 1.83f); d.p.shoulderW = 26.f; Wear w; w.skin = w.top = w.sleeve = Mat::Basalt; w.trouser = Mat::Basalt; w.plate = Mat::Bronze; w.plateTrim = Mat::Lava; w.trim = Mat::Lava; w.plates = w.gloves = true; w.cut = 1; w.face = false; w.bulk = 1.5f; w.robe = true; w.longSleeve = false; w.hem = 44.f; w.flare = 0.96f; Body(d, w); d.main = Gear::CinderMaul; d.hands = 2; d.giant = d.modelled; d.lid = {19.16f, 11.2f, 14.36f};
		With(d, Joint::Head, [](Builder& b) { b.Lathe(Mat::Bronze, {0.f, 0.f, 2.f}, {{9.f, 0.f}, {13.f, 6.f}, {13.f, 18.f}, {9.f, 26.f}, {5.f, 28.f}, {5.f, 38.f}, {6.4f, 39.f}, {4.4f, 39.f}, {4.f, 30.f}}, 14); for (int i = 0; i < 5; ++i) { Plate(b, Mat::Lava, {13.2f, -6.f + 3.f * static_cast<float>(i), 14.f}, {0.6f, 0.8f, 5.f}); } });
		With(d, Joint::Chest, [](Builder& b) { b.Ball(Mat::Lava, {14.f, 0.f, 18.f}, {8.f, 11.f, 11.f}, 14, 10); for (int i = 0; i < 5; ++i) { Rod(b, Mat::Bronze, {20.f, -9.f + 4.5f * static_cast<float>(i), 6.f}, {20.f, -9.f + 4.5f * static_cast<float>(i), 30.f}, 1.1f, 1.1f, 6); } for (const float s : {-1.f, 1.f}) { b.Lathe(Mat::Basalt, {-16.f, s * 14.f, 20.f}, {{6.f, 0.f}, {6.f, 40.f}, {7.4f, 41.f}, {5.f, 41.f}, {5.f, 30.f}}, 10); } });
	}
	{ // Glass Dancer: mirror shards on a white leotard of light.
		FigureDef& d = Def(Look::GlassDancer, "GlassDancer", 1.13f); Wear w; w.skin = w.top = w.sleeve = w.trouser = Mat::Mirror; w.trim = Mat::Ice; w.belt = Mat::Ice; w.boot = Mat::Ice; w.cut = 2; w.hair = Mat::Ice; w.bulk = 0.76f; w.face = false; Body(d, w); d.main = Gear::ShardRapier;
		With(d, Joint::Head, [](Builder& b) { b.Ball(Mat::Mirror, {0.f, 0.f, 17.f}, {8.8f, 7.2f, 10.6f}, 14, 11); });
		With(d, Joint::Pelvis, [](Builder& b) { for (int i = 0; i < 16; ++i) { const float a = 22.5f * static_cast<float>(i) * kDeg; const Vec3 o{std::cos(a), std::sin(a), 0.f}, s{-o.y, o.x, 0.f}; const float l = 26.f + 10.f * static_cast<float>(i % 3); const Vec3 p = o * 13.f + Vec3(0.f, 0.f, 6.f), q = o * (18.f + l * 0.7f) + Vec3(0.f, 0.f, -l * 0.6f); for (const float u : {1.f, -1.f}) { b.Tri(i % 2 ? Mat::Ice : Mat::Mirror, p - s * 4.f, p + s * 4.f, q, Vec3(0.f, 0.f, u) + o * (0.6f * u)); } } });
	}
	{ // Snow Marshal: fur, iron and the great round shield.
		FigureDef& d = Def(Look::SnowMarshal, "SnowMarshal", 1.6f); d.p.shoulderW = 23.f; Wear w; w.top = w.sleeve = Mat::ClothBlue; w.trouser = Mat::ArmorDark; w.trim = Mat::Snow; w.plates = w.gloves = true; w.plateTrim = Mat::Steel; w.cut = 6; w.bulk = 1.26f; w.robe = true; w.hem = 62.f; w.flare = 0.96f; Body(d, w); d.main = Gear::Halberd; d.off = Gear::FrostShield;
		With(d, Joint::Chest, [](Builder& b) { Rng g(3); for (int i = 0; i < 24; ++i) { const float a = 15.f * static_cast<float>(i) * kDeg; b.Ball(Mat::Fur, {std::cos(a) * 14.f, std::sin(a) * 23.f, 38.f + g.R(-2.f, 2.f)}, {6.f, 7.f, 5.4f}, 7, 5); } });
	}
	{ // Mute Choir: five veils sharing one body.
		FigureDef& d = Def(Look::MuteChoir, "MuteChoir", 1.7f); Wear w; w.skin = Mat::Mask; w.top = w.sleeve = Mat::Snow; w.trim = Mat::Ink; w.trouser = Mat::Snow; w.belt = Mat::Ink; w.cut = 5; w.robe = true; w.hem = 92.f; w.flare = 1.05f; w.face = false; w.bulk = 1.04f; Body(d, w); d.main = Gear::HushBow;
		With(d, Joint::Head, [](Builder& b) { b.Ball(Mat::Mask, {0.8f, 0.f, 16.f}, {8.8f, 7.6f, 11.4f}, 14, 10); Rod(b, Mat::Ink, {9.4f, -4.f, 10.f}, {9.4f, 4.f, 10.f}, 0.4f, 0.4f, 4); for (int i = 0; i < 5; ++i) { Rod(b, Mat::Ink, {9.6f, -3.6f + 1.8f * static_cast<float>(i), 8.6f}, {9.6f, -3.6f + 1.8f * static_cast<float>(i), 11.4f}, 0.3f, 0.3f, 4); } });
		Extra(d, Joint::Chest, [](Builder& b) { for (const float s : {-1.f, 1.f}) { for (int i = 0; i < 2; ++i) { const Vec3 o{-8.f - 7.f * static_cast<float>(i), s * (24.f + 12.f * static_cast<float>(i)), 46.f - 14.f * static_cast<float>(i)}; b.Ball(Mat::Snow, o, {8.f, 8.f, 9.f}, 12, 9); b.Ball(Mat::Mask, o + Vec3(4.f, 0.f, -1.f), {5.4f, 5.4f, 7.f}, 10, 8); b.Ball(Mat::Ink, o + Vec3(9.f, 0.f, -4.f), {0.9f, 1.6f, 2.f}, 8, 6); Loft(b, Mat::Snow, {{o.z - 6.f, 7.f, 8.f, o.x, o.y}, {o.z - 30.f, 9.f, 10.f, o.x + 2.f, o.y * 0.8f}, {o.z - 54.f, 7.f, 8.f, o.x + 4.f, o.y * 0.5f}}, 12, 6, 0.1f); } } });
	}
	{ // Gate Sculptor: unfinished stone held together by bronze.
		FigureDef& d = Def(Look::GateSculptor, "GateSculptor", 2.2f); d.p.shoulderW = 28.f; Wear w; w.skin = w.top = w.sleeve = w.trouser = w.boot = Mat::Stone; w.plate = Mat::StoneDark; w.plateTrim = Mat::Bronze; w.trim = Mat::Bronze; w.belt = Mat::Bronze; w.plates = w.gloves = true; w.cut = 1; w.face = false; w.bulk = 1.5f; Body(d, w); d.main = Gear::MasonHammer; d.off = Gear::MasonChisel; d.hands = 3; d.giant = d.modelled;
		With(d, Joint::Head, [](Builder& b) { Plate(b, Mat::Stone, {0.f, 0.f, 16.f}, {10.f, 9.f, 12.f}, {0.f, 6.f, 3.f}); Plate(b, Mat::StoneDark, {8.f, 0.f, 20.f}, {4.f, 9.4f, 2.4f}); Plate(b, Mat::StoneDark, {10.f, 0.f, 14.f}, {2.6f, 2.f, 5.f}); for (const float s : {-1.f, 1.f}) { b.Ball(Mat::SpiritGold, {10.4f, s * 4.6f, 16.6f}, {0.8f, 1.5f, 0.9f}, 7, 5); } });
		With(d, Joint::Chest, [](Builder& b) { Rng g(8); for (int i = 0; i < 9; ++i) { const float s = i % 2 ? 1.f : -1.f; Plate(b, i % 3 ? Mat::Stone : Mat::StoneMoss, {g.R(-12.f, 8.f), s * g.R(14.f, 30.f), g.R(26.f, 46.f)}, {g.R(6.f, 11.f), g.R(6.f, 10.f), g.R(5.f, 9.f)}, {g.R(-20.f, 20.f), g.R(-40.f, 40.f), g.R(-20.f, 20.f)}); } });
	}
	{ // The Last Ferryman: straw hat, grey coat, a lantern where a heart would be.
		FigureDef& d = Def(Look::LastFerryman, "LastFerryman", 1.33f); Wear w; w.skin = Mat::Ink; w.top = w.sleeve = Mat::ClothGrey; w.trim = Mat::SpiritViolet; w.trouser = Mat::Ink; w.belt = Mat::Rope; w.cut = 4; w.robe = true; w.hem = 90.f; w.flare = 0.95f; w.gloves = true; w.plate = Mat::Ink; w.face = false; w.bulk = 0.96f; Body(d, w); d.main = Gear::OarOfNight; d.hands = 2;
		With(d, Joint::Head, [](Builder& b) { b.Ball(Mat::Ink, {0.f, 0.f, 16.f}, {9.f, 7.8f, 11.f}, 12, 9); for (const float s : {-1.f, 1.f}) { b.Ball(Mat::SpiritViolet, {8.4f, s * 3.2f, 16.6f}, {0.8f, 1.2f, 0.6f}, 7, 5); } });
		Extra(d, Joint::Pelvis, [](Builder& b) { b.Lantern({10.f, 21.f, 2.f}, 0.34f); });
	}
	ReedFigures(Def);
	DeltaFigures(Def);
	for (const Measured& m : kPeople) { all[static_cast<size_t>(m.look)].p = m.p; }
	for (int l = static_cast<int>(Look::LockWarden); l <= static_cast<int>(Look::KeeperOfFares); ++l) { FigureDef& d = all[static_cast<size_t>(l)]; if (ahead) { d.modelled = true; } if (d.modelled) { Sculpted(static_cast<Look>(l), d); } }
	for (FigureDef& d : all) { for (KitMesh& m : d.parts) { m.id = d.id; Bound(m); } }
	return all;
}
} // namespace

const FigureDef& GetFigure(Look l) { static const std::vector<FigureDef> all = MakeFigures(false); return all[static_cast<size_t>(l)]; }
const FigureDef& SculptedFigure(Look l) { static const std::vector<FigureDef> all = MakeFigures(true); return all[static_cast<size_t>(l)]; }
const KitMesh& GetGear(Gear g)
{
	static const std::vector<KitMesh> all = [] {
		static const char* names[kGears] = {
#define AB_ARM(Code, ...) #Code,
#include "ab/Arms.inc"
#undef AB_ARM
			"WatchSword", "Halberd", "Sling", "Censer", "TowerShield", "Hook", "Halo", "Arrow", "Bolt", "Dart", "Pebble", "Ramrod", "Quiver", "BoltCase", "ShotPouch", "ReefPike", "Ledger", "MasonHammer", "MasonChisel", "AnchorChain"};
		std::vector<KitMesh> v(static_cast<size_t>(kGears));
		for (int i = 0; i < kGears; ++i) { Builder b; MakeGear(static_cast<Gear>(i), b); KitMesh& m = v[static_cast<size_t>(i)]; m.id = names[i]; m.parts = std::move(b.parts); Bound(m); }
		return v;
	}();
	return all[static_cast<size_t>(g)];
}
float GearReach(Gear g) { const Gear k = GripOf(g); return g == Gear::None ? 0.f : (k == Gear::FrostShield || k == Gear::TowerShield ? 34.f : (k == Gear::HushBow ? 30.f : GetGear(g).hi.x)); }
const char* JointName(Joint j)
{
	static const char* names[kJoints] = {"Pelvis", "Chest", "Head", "ArmL", "ForeL", "HandL", "ArmR", "ForeR", "HandR", "LegL", "ShinL", "FootL", "LegR", "ShinR", "FootR", "Grip", "GripL", "Back", "Tail", "ArmL2", "ForeL2", "HandL2", "ArmR2", "ForeR2", "HandR2", "ArmL3", "ForeL3", "HandL3", "ArmR3", "ForeR3", "HandR3", "Jaw", "LidL", "LidR", "Tail1", "Tail2", "Tail3", "Hang1", "Hang2", "Hang3", "Hang4", "Hang5", "Hang6", "Hang7", "Hang8"};
	return names[static_cast<int>(j)];
}
Look LookOf(Foe f)
{
	switch (f)
	{
	case Foe::Watchman: case Foe::Musketeer: return Look::Watchman; case Foe::Halberdier: return Look::Halberdier; case Foe::Slinger: return Look::Slinger; case Foe::Chanter: return Look::Chanter;
	case Foe::Hound: return Look::Hound; case Foe::Bulwark: return Look::Bulwark; case Foe::Veiled: return Look::Veiled; case Foe::Husk: return Look::Husk;
	case Foe::Singer: return Look::Singer; case Foe::Copy: return Look::MothOracle; default: return Look::Dummy;
	}
}
Look LookOf(Boss b) { return static_cast<Look>(static_cast<int>(Look::Bellkeeper) + static_cast<int>(b)); }
Look LookOf(Mount m) { return static_cast<Look>(static_cast<int>(Look::Sable) + static_cast<int>(m)); }
Look LookOf(const Thing& t)
{
	if (t.kind == ThingKind::LostSpirit) { return Look::Shade; }
	if (t.kind == ThingKind::Relic) { return Look::Cat; }
	if (t.kind == ThingKind::Chorister) { return Look::Town4; }
	switch (t.look) { case 20: return Look::Cat; case 21: return Look::Deer; case 22: return Look::Gull; case 23: return Look::Shade; case 24: return Look::Sister; default: return static_cast<Look>(static_cast<int>(Look::Town0) + std::clamp(t.look, 0, 5)); }
}
void FamilyGear(Gear g, Builder& b) { KinGear(g, b); }
Gear GripOf(Gear g) { return static_cast<int>(g) < kWeapons ? static_cast<Gear>(KinOf(static_cast<Weapon>(g))) : g; }
Gear OffHandOf(Weapon w) { return GetWeapon(w).hands == 3 ? static_cast<Gear>(w) : Gear::None; }
} // namespace ab
