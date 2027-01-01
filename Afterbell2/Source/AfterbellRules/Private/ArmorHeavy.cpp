// The three heavy sets, in plates: Kilnplate, Fault Iron and Prism Mail.
#include "ArmorKit.h"

namespace ab
{
namespace
{
Pull HeadBone() { return Bone(2); }
using Form = std::function<float(float, float, float)>;
/** A breastplate and a back plate in one, with room for the arms. `low` is the height of the armholes. */
Shell Harness(Tailor& t, const std::string& cloth, float z0, float z1, float low, float lift, Form shape, float thick, int cols = 56)
{
	Winding w; w.path = Level(z0, z1, 16); w.over = OverTorso; w.cols = cols; w.rows = 16; w.lift = lift; w.thick = thick; w.shape = std::move(shape);
	w.ends = [=](float a, float& u0, float& u1) { const float k = std::fabs(Wrap180(a)), side = Smooth(44.f, 72.f, k) * Smooth(140.f, 114.f, k); u0 = 0.f; u1 = Lerp(1.f, (low - z0) / (z1 - z0), side); };
	return t.Wind(cloth, w);
}
/** A radius that is kept as corners instead of as a round: `n` faces, the first one in front. */
float Facet(float a, float r, int n, float keep) { const float step = 360.f / static_cast<float>(n), d = Wrap180(a) - step * std::round(Wrap180(a) / step); return Lerp(r, r * std::cos(0.5f * step * kDeg) / std::cos(d * kDeg) + r * (1.f - std::cos(0.5f * step * kDeg)), keep); }
/** A closed helmet ends on the breast in front and above the scarf behind. */
void OverTheScarf(float a, float& u0, float& u1) { u0 = 0.36f * Smooth(46.f, 84.f, std::fabs(Wrap180(a))); u1 = 1.f; }
/** Under the plates of every heavy set: a closed hood of cloth over the head, so that no hair looks out below the helmet. */
void Coif(Tailor& t, const std::string& cloth, float lift) { Tailor::Cap c; c.over = OverSkull | OverHair; c.l0 = -38.f; c.lift = lift; c.cols = 44; c.rows = 14; c.span = [](float l, float& a0, float& a1) { a0 = Lerp(70.f, 0.f, Smooth(14.f, 26.f, l)); a1 = 360.f - a0; }; c.shape = [](float, float, float r) { return std::min(r, 12.6f); }; c.thick = 0.f; t.Dome(cloth, c); }

// --- Kilnplate: clay burned black over iron, with the fire still in it --------------------------------------------------
void KilnHead(Tailor& t)
{
	Coif(t, "kiln_cloth", 0.2f);
	// A bucket of iron, wider below, with two slits that glow.
	Winding w; w.path = Level(155.f, 184.f, 16, 5.f); w.over = OverSkull | OverFace | OverHair; w.base = 11.f; w.cols = 52; w.rows = 18; w.thick = 0.9f; w.bone = 2; w.ends = OverTheScarf;
	w.shape = [](float u, float a, float r) { const float k = std::sin(a * kDeg), c = std::cos(a * kDeg); const float oval = 1.f / std::sqrt(k * k / (12.4f * 12.4f) + c * c / (15.2f * 15.2f)); return std::max(oval, std::min(r + 1.0f, oval + 1.5f)) + 2.4f * (1.f - u) * (1.f - u) + (std::cos(a * kDeg) > 0.f ? 1.6f * std::exp(-a * a / 150.f) : 0.f); };
	const Shell pot = t.Wind("kiln_plate", w);
	Winding d; d.path = Level(183.4f, 192.f, 8, 5.f); d.over = OverSkull; d.cols = 52; d.rows = 8; d.thick = 0.9f; d.bone = 2; d.base = 11.f; d.shape = [](float u, float a, float) { const float k = std::sin(a * kDeg), c = std::cos(a * kDeg); const float oval = 1.f / std::sqrt(k * k / (12.9f * 12.9f) + c * c / (15.8f * 15.8f)); return oval * std::sqrt(std::max(0.10f, 1.f - 0.9f * u * u)); }; const Shell lid = t.Wind("kiln_soot", d);
	t.Trim("kiln_soot", pot, 0.99f, 0.f, 0.99f, 1.f, 1.1f, 48); t.Trim("kiln_soot", pot, 0.02f, 0.f, 0.02f, 1.f, 1.0f, 48);
	// The chimney and its cap.
	t.Solid("kiln_plate", {{}, {2.f, 0.f, 189.f}}, HeadBone(), [](Builder& b) { b.Lathe(Mat::Bronze, {}, {{5.2f, 0.f}, {4.4f, 2.5f}, {4.2f, 9.f}, {5.0f, 9.4f}, {5.0f, 11.6f}, {3.4f, 11.6f}, {3.4f, 6.f}, {0.f, 6.f}}, 18); }); t.Solid("kiln_ember", {{}, {2.f, 0.f, 195.4f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {3.1f, 3.1f, 0.8f}, 12, 6); });
	for (int i = 0; i < 4; ++i) { const float a = (45.f + 90.f * static_cast<float>(i)) * kDeg; t.Solid("kiln_soot", {{}, {2.f + 4.1f * std::cos(a), 4.1f * std::sin(a), 200.f}}, HeadBone(), [](Builder& b) { b.Bevel(Mat::Bronze, {}, {0.8f, 0.8f, 2.8f}, {}, 0.2f); }); } t.Solid("kiln_plate", {{}, {2.f, 0.f, 202.4f}}, HeadBone(), [](Builder& b) { b.Lathe(Mat::Bronze, {}, {{6.4f, 0.f}, {6.0f, 1.0f}, {0.6f, 3.2f}, {0.f, 3.2f}}, 18); });
	// The face: two eyes and a grate for the mouth, laid on the iron.
	for (const float h : {0.415f, 0.585f}) { t.Trim("kiln_soot", pot, 0.565f, h - 0.052f, 0.60f, h + 0.052f, 1.5f, 10); t.Trim("kiln_ember", pot, 0.555f, h - 0.040f, 0.580f, h + 0.040f, 1.15f, 10, 0.75f); }
	for (int i = -2; i <= 2; ++i) { const float h = 0.5f + 0.030f * static_cast<float>(i); t.Trim("kiln_ember", pot, 0.10f, h, 0.34f, h, 0.75f, 10, 0.6f); t.Trim("kiln_soot", pot, 0.06f, h + 0.015f, 0.38f, h + 0.015f, 0.8f, 10, 0.7f); } t.Trim("kiln_soot", pot, 0.06f, 0.425f, 0.38f, 0.425f, 0.8f, 10, 0.7f);
	(void)lid;
	t.Studs(At("fit_bronze", 1), pot, 0.90f, 0.f, 0.90f, 0.95f, 18, 1.0f); t.Trim(At("fit_bronze", 2), pot, 0.72f, 0.f, 0.72f, 1.f, 0.9f, 48, 0.3f); t.Trim(At("fit_bronze", 2), pot, 0.42f, 0.5f, 0.98f, 0.5f, 1.0f); for (const float e : {-1.f, 1.f}) { t.Horn(At("fit_bronze", 3), {{2.f, e * 12.f, 179.f}, {1.f, e * 18.f, 181.f}, {0.f, e * 21.f, 187.f}, {1.f, e * 20.f, 194.f}}, 2.4f, 0.5f, HeadBone(), 9); t.Solid(At("fit_light", 3), {{}, {2.f, e * 14.4f, 179.f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.6f, 0.8f, 1.6f}, 10, 6); }); }
}
void KilnChest(Tailor& t)
{
	Jacket(t, "kiln_cloth", "kiln_soot"); Sash(t, "kiln_cloth", "fit_hide", 0.35f, false);
	// The belly of a stove, banded with iron.
	const Shell body = Harness(t, "kiln_plate", 152.f, 107.f, 133.f, 1.6f, [](float u, float a, float r) { return r + 4.0f * std::sin(Clamp01(u) * kPi) * (0.6f + 0.4f * std::cos(a * kDeg)) + 0.6f * std::cos(a * kDeg * 10.f) * 0.25f; }, 1.3f); for (const float v : {0.44f, 0.97f}) { t.Trim("kiln_soot", body, v, 0.f, v, 1.f, 1.35f, 56, 0.2f); } t.Studs("kiln_soot", body, 0.44f, 0.01f, 0.44f, 0.99f, 20, 1.2f);
	// The door of the stove: bars with the fire behind them.
	t.Plate("kiln_soot", body, 0.66f, 0.5f, {1.2f, 7.4f, 5.6f}, 0.2f); t.Plate("kiln_ember", body, 0.66f, 0.5f, {1.3f, 6.0f, 4.2f}, 0.35f); for (int i = -2; i <= 2; ++i) { const Vec3 o = body.At(0.66f, 0.5f) + Vec3(1.9f, 2.5f * static_cast<float>(i), 0.f); t.Solid("kiln_soot", {{}, o}, body.Hang(0.66f, 0.5f), [](Builder& b) { b.Bevel(Mat::Bronze, {}, {0.7f, 0.6f, 5.2f}, {}, 0.2f); }); } for (const float h : {0.02f, 0.98f}) { t.Plate("kiln_ember", body, 0.30f, h, {0.8f, 3.6f, 0.8f}, 0.6f); }
	for (const int s : {-1, 1})
	{
		const Shell big = Spaulder(t, s, "kiln_plate", 13.4f, -16.f, {0.f, 0.6f, 0.f}, [](float l, float a, float r) { return r + 0.9f * std::exp(-std::pow((l + 10.f) / 6.f, 2.f)) + 0.f * a; }, 1.3f); t.Trim("kiln_soot", big, 0.06f, 0.f, 0.06f, 1.f, 1.1f, 40); t.Trim("kiln_ember", big, 0.34f, 0.f, 0.34f, 1.f, 0.6f, 40, -0.1f); t.Trim("kiln_soot", big, 0.44f, 0.f, 0.44f, 1.f, 0.8f, 40);
		Pauldron(t, s, "kiln_plate", 0.26f, 0.62f, 100.f, 2.0f, 2.6f); const Shell low = Pauldron(t, s, "kiln_soot", 0.52f, 0.84f, 100.f, 1.4f, 2.2f); (void)low;
		for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); const Shell k = Skirt(t, s, i == 1 ? "kiln_soot" : "kiln_plate", 107.f, [f](float) { return 72.f + 2.f * f; }, 5.f + 59.f * f, 60.f + 58.f * f, 1.6f, 5.5f, 0, 0.f, 1.2f, 12, 14); t.Trim("kiln_soot", k, 0.98f, 0.f, 0.98f, 1.f, 1.0f); t.Trim("kiln_soot", k, 0.55f, 0.f, 0.55f, 1.f, 0.8f); t.Studs(At("fit_bronze", 1), k, 0.76f, 0.15f, 0.76f, 0.85f, 4, 1.1f); }
		const float e = static_cast<float>(s); t.Trim(At("fit_bronze", 2), big, 0.14f, 0.f, 0.14f, 1.f, 0.7f, 40); t.Studs(At("fit_bronze", 2), big, 0.24f, 0.05f, 0.24f, 0.95f, 12, 0.9f); t.Solid(At("fit_bronze", 3), {{}, {-9.f, e * 9.f, 150.f}}, Bone(1), [](Builder& b) { b.Lathe(Mat::Bronze, {}, {{3.4f, 0.f}, {3.0f, 4.f}, {3.0f, 14.f}, {3.9f, 14.4f}, {3.9f, 16.6f}, {2.4f, 16.6f}, {2.4f, 13.f}, {0.f, 13.f}}, 14); }); t.Solid(At("fit_light", 3), {{}, {-9.f, e * 9.f, 163.4f}}, Bone(1), [](Builder& b) { b.Ball(Mat::Bronze, {}, {2.3f, 2.3f, 1.2f}, 10, 6); });
	}
	t.Studs(At("fit_bronze", 1), body, 0.06f, 0.0f, 0.06f, 1.f, 20, 1.1f); t.Trim(At("fit_bronze", 2), body, 0.02f, 0.f, 0.02f, 1.f, 1.0f, 56);
}
void KilnArms(Tailor& t, int s)
{
	Bracer(t, s, "kiln_cloth", 0.24f, 1.02f, 0.4f);
	Winding w; w.path = ForeRings(t, s, 0.28f, 0.98f, 12); w.over = OverFore | OverWrist; w.side = s; w.cols = 30; w.rows = 12; w.lift = 1.5f; w.thick = 1.1f; w.shape = [](float u, float, float r) { return std::max(r, 5.4f) + 2.6f * std::pow(u, 2.f) + 1.3f * std::pow(1.f - u, 4.f); }; const Shell g = t.Wind("kiln_plate", w);
	for (const float v : {0.03f, 0.50f, 0.97f}) { t.Trim("kiln_soot", g, v, 0.f, v, 1.f, 1.0f, 36, 0.1f); } for (int i = 0; i < 4; ++i) { const float v = 0.60f + 0.085f * static_cast<float>(i); t.Trim("kiln_ember", g, v, 0.40f, v, 0.60f, 0.6f, 12, 0.1f); } t.Trim("kiln_soot", g, 0.56f, 0.38f, 0.90f, 0.38f, 0.8f, 10, 0.1f); t.Trim("kiln_soot", g, 0.56f, 0.62f, 0.90f, 0.62f, 0.8f, 10, 0.1f);
	t.Studs(At("fit_bronze", 1), g, 0.50f, 0.f, 0.50f, 0.94f, 10, 1.0f); t.Trim(At("fit_bronze", 2), g, 0.12f, 0.f, 0.12f, 1.f, 0.8f, 36, 0.1f); t.Trim(At("fit_bronze", 2), g, 0.90f, 0.f, 0.90f, 1.f, 0.7f, 36, 0.1f); t.Plate(At("fit_bronze", 3), g, 0.28f, 0.5f, {1.0f, 2.8f, 2.8f}, 0.6f, 45.f); t.Plate(At("fit_light", 3), g, 0.28f, 0.5f, {1.1f, 1.3f, 1.3f}, 0.9f, 45.f);
}
void KilnFeet(Tailor& t)
{
	t.Tuck("kiln_cloth", Taper); Boots(t, "kiln_soot", "rubber", 0.3f);
	for (const int s : {-1, 1})
	{
		Greave(t, s, "kiln_cloth", 0.18f, 0.92f, -180.f, 180.f, 0.1f); const Shell g = Greave(t, s, "kiln_plate", 0.14f, 0.92f, -180.f, 180.f, 1.0f, [](float u, float a, float r) { return std::max(r, 7.4f) + 1.3f * std::pow(1.f - u, 3.f) + 1.6f * std::pow(u, 3.f) + 0.9f * std::exp(-a * a / 500.f); }, 1.2f);
		for (const float v : {0.03f, 0.97f}) { t.Trim("kiln_soot", g, v, 0.f, v, 1.f, 1.15f, 40, 0.1f); } for (int i = 0; i < 5; ++i) { const float v = 0.28f + 0.09f * static_cast<float>(i); t.Trim("kiln_ember", g, v, 0.42f, v, 0.58f, 0.65f, 10, 0.1f); } for (const float h : {0.40f, 0.60f}) { t.Trim("kiln_soot", g, 0.20f, h, 0.74f, h, 0.9f, 14, 0.1f); } for (const float v : {0.20f, 0.74f}) { t.Trim("kiln_soot", g, v, 0.40f, v, 0.60f, 0.9f, 10, 0.1f); }
		const Shell k = Knee(t, s, "kiln_plate", 8.5f, 82.f, 2.2f, 1.0f, 1.2f); t.Trim("kiln_soot", k, 0.06f, 0.03f, 0.06f, 0.97f, 0.9f);
		Tailor::Cap c; (void)c; const Limb3 l = LimbOf(*t.on.ren, s); const Pull foot = Bone(s < 0 ? 11 : 14); Winding f; f.path = Rings({l.ankle.x + 6.f, l.ankle.y + static_cast<float>(s) * 0.5f, 4.5f}, {l.ankle.x + 21.f, l.ankle.y + static_cast<float>(s) * 1.6f, 3.4f}, {0.f, 0.f, 1.f}, {0.f, 1.f, 0.f}, 0.f, 1.f, 9); f.over = OverBoot; f.side = s; f.a0 = -96.f; f.a1 = 96.f; f.cols = 20; f.rows = 9; f.lift = 1.0f; f.base = 4.f; f.thick = 0.9f; f.hang = [foot](const Vec3&, const Pull&) { return foot; }; const Shell cap = t.Wind("kiln_plate", f); t.Trim("kiln_soot", cap, 0.5f, 0.02f, 0.5f, 0.98f, 0.8f);
		t.Studs(At("fit_bronze", 1), g, 0.10f, 0.05f, 0.10f, 0.95f, 10, 1.0f); t.Trim(At("fit_bronze", 2), g, 0.84f, 0.f, 0.84f, 1.f, 0.9f, 40, 0.1f); t.Trim(At("fit_bronze", 2), k, 0.55f, 0.08f, 0.55f, 0.92f, 0.7f); t.Solid(At("fit_bronze", 3), {Mat3::From({-90.f, 0.f, 0.f}), k.At(0.5f, 0.5f)}, k.Hang(0.5f, 0.5f), [](Builder& b) { b.Lathe(Mat::Bronze, {}, {{3.4f, -0.5f}, {3.4f, 0.8f}, {2.2f, 1.6f}, {0.f, 1.7f}}, 14); }); t.Solid(At("fit_light", 3), {{}, k.At(0.5f, 0.5f) + Vec3(1.4f, 0.f, 0.f)}, k.Hang(0.5f, 0.5f), [](Builder& b) { b.Ball(Mat::Bronze, {}, {0.8f, 1.4f, 1.4f}, 10, 6); });
	}
}

// --- Fault Iron: slabs, with a seam of heat where they meet -----------------------------------------------------------
void Column(Tailor& t, const std::string& cloth, const Vec3& at, const Vec3& way, float r, float length, const Pull& p) { const Vec3 up = Norm(way), side = Norm(Cross(up, std::fabs(up.x) < 0.8f ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f))); const Frame3 f{{side, Cross(up, side), up}, at}; t.Solid(cloth, f, p, [&](Builder& b) { b.Lathe(Mat::Bronze, {}, {{r, -2.f}, {r, length * 0.93f}, {r * 0.78f, length}, {0.f, length}}, 6); }); }
void FaultHead(Tailor& t)
{
	Coif(t, "fault_cloth", 0.2f);
	Tailor::Cap c; c.over = OverSkull | OverHair; c.l0 = -30.f; c.lift = 0.6f; c.cols = 52; c.rows = 20; c.thick = 1.0f; c.span = [](float l, float& a0, float& a1) { a0 = Lerp(50.f, 0.f, Smooth(4.f, 12.f, l)); a1 = 360.f - a0; }; c.shape = [](float l, float a, float r) { return Facet(a, std::min(std::max(r, 11.6f), 13.6f), 8, 0.9f) + 2.2f * Smooth(16.f, 4.f, l) * (std::cos(a * kDeg) > 0.3f ? 1.f : 0.f); }; const Shell helm = t.Dome("fault_iron", c);
	// Slabs over the cheeks, a bar between the eyes.
	for (const float e : {-1.f, 1.f}) { Winding g; g.path = Level(177.f, 154.f, 9, 5.f); g.over = OverSkull | OverFace; g.a0 = 24.f; g.a1 = 84.f; g.cols = 14; g.rows = 9; g.thick = 1.1f; g.lift = 1.8f; g.bone = 2; g.ends = [](float a, float& u0, float& u1) { u0 = a < 46.f ? 0.42f : 0.f; u1 = 1.f - 0.25f * Clamp01((40.f - a) / 20.f); }; g.shape = [](float, float a, float r) { return Facet(a, std::max(r, 12.f), 8, 0.8f); }; for (Ring3& k : g.path) { k.side.y = e; } t.Wind("fault_basalt", g); }
	t.Solid("fault_iron", {Mat3::From({-5.f, 0.f, 0.f}), {18.7f, 0.f, 173.5f}}, HeadBone(), [](Builder& b) { b.Bevel(Mat::Bronze, {}, {0.9f, 1.2f, 6.0f}, {}, 0.5f); });
	// A crest of broken columns, split along the middle, with the heat in the split.
	for (const float e : {-1.f, 1.f}) { for (int i = 0; i < 8; ++i) { const float a = (46.f + 15.5f * static_cast<float>(i)) * kDeg; const Vec3 d{std::cos(a), 0.f, std::sin(a)}; const float n = 5.f + 2.2f * std::sin(static_cast<float>(i) * 1.9f + e * 0.6f) + 9.f * std::sin(static_cast<float>(i + 1) / 9.f * kPi); Column(t, i % 2 ? "fault_basalt" : "fault_iron", Vec3(5.f, e * 2.5f, 173.f) + d * 11.2f, d + Vec3(-0.55f, e * 0.12f, 0.35f), 2.2f, n, HeadBone()); } }
	{ std::vector<Vec3> p; for (int i = 0; i <= 14; ++i) { const float a = (40.f + 9.f * static_cast<float>(i)) * kDeg; p.push_back(Vec3(5.f, 0.f, 173.f) + Vec3(std::cos(a), 0.f, std::sin(a)) * 14.6f); } t.Horn("fault_seam", p, 0.8f, 0.8f, HeadBone(), 6); }
	Cowl(t, "fault_cloth", 167.f, 151.f, 40.f, 0.9f, 3.5f); const Shell neck = Cowl(t, "fault_iron", 168.f, 156.f, 92.f, 1.8f, 5.5f); t.Studs(At("fit_bronze", 1), neck, 0.85f, 0.05f, 0.85f, 0.95f, 12, 1.1f);
	t.Trim(At("fit_bronze", 2), helm, 0.34f, 0.f, 0.34f, 1.f, 1.0f, 48); for (const float e : {-1.f, 1.f}) { t.Solid(At("fit_bronze", 2), {{}, {6.f, e * 13.6f, 174.f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {2.6f, 1.3f, 2.6f}, 12, 8); }); Column(t, At("fault_basalt", 3), {3.f, e * 12.5f, 178.f}, {-0.45f, e * 0.75f, 0.9f}, 2.4f, 14.f, HeadBone()); Column(t, At("fault_basalt", 3), {-1.f, e * 11.8f, 181.f}, {-0.6f, e * 0.5f, 0.9f}, 2.0f, 10.f, HeadBone()); t.Solid(At("fit_light", 3), {{}, {6.f, e * 14.8f, 174.f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.3f, 0.7f, 1.3f}, 10, 6); }); }
}
void FaultChest(Tailor& t)
{
	Jacket(t, "fault_cloth", "fault_basalt"); Sash(t, "fault_cloth", "fit_hide", 0.35f, false);
	const Shell body = Harness(t, "fault_iron", 152.f, 107.f, 133.f, 1.4f, [](float u, float a, float r) { return Facet(a, r, 8, 0.75f) + 2.2f * std::sin(Clamp01(u) * kPi) * std::fabs(std::cos(a * kDeg)); }, 1.3f);
	// The fault itself, from the shoulder to the hip: two slabs that do not meet, and fire below.
	const auto crack = [](float k) { return Vec3(0.10f + 0.84f * k, 0.63f - 0.26f * k + 0.030f * std::sin(k * 19.f), 0.f); };
	for (int i = 0; i < 9; ++i) { const Vec3 a = crack(static_cast<float>(i) / 9.f), b = crack(static_cast<float>(i + 1) / 9.f); t.Trim("fault_seam", body, a.x, a.y, b.x, b.y, 1.1f, 5, 0.1f); t.Trim("fault_basalt", body, a.x, a.y + 0.034f, b.x, b.y + 0.034f, 1.7f, 5, 0.1f); t.Trim("fault_basalt", body, a.x, a.y - 0.034f, b.x, b.y - 0.034f, 1.7f, 5, 0.1f); } for (const float h : {0.06f, 0.94f}) { t.Plate("fault_basalt", body, 0.42f, h, {1.4f, 5.f, 11.f}, 0.3f); } t.Trim("fault_basalt", body, 0.975f, 0.f, 0.975f, 1.f, 1.5f, 56);
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s); const Shell slab = Spaulder(t, s, "fault_iron", 12.6f, -12.f, {0.f, 0.5f, 0.f}, [](float l, float a, float r) { return Facet(a + 22.5f, r, 6, 0.9f * std::cos(l * kDeg) * std::cos(l * kDeg)) + 1.2f * Smooth(8.f, -12.f, l); }, 1.3f); t.Trim("fault_seam", slab, 0.20f, 0.f, 0.20f, 1.f, 0.6f, 40, 0.1f);
		// Columns on the shoulder, highest at the neck.
		for (int i = 0; i < 7; ++i) { const float x = 8.f - 5.2f * static_cast<float>(i % 4) + (i > 3 ? -2.6f : 0.f), y = i < 4 ? 17.f : 21.6f; const Vec3 o{x, e * y, 154.f - 0.05f * (y - 17.f) * (y - 17.f) - 0.02f * x * x}; Column(t, i % 2 ? "fault_iron" : "fault_basalt", o, {x * 0.01f, e * (i < 4 ? 0.22f : 0.50f), 1.f}, 2.9f, (i < 4 ? 9.f : 5.f) + 2.6f * std::sin(static_cast<float>(i) * 2.3f + e), Bone(s < 0 ? 17 : 18)); }
		Pauldron(t, s, "fault_basalt", 0.24f, 0.60f, 92.f, 1.8f, 2.4f, 0.f, [](float, float a, float r) { return Facet(a, r, 6, 0.8f); }, 1.0f);
		for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); const Shell k = Skirt(t, s, i == 1 ? "fault_iron" : "fault_basalt", 107.f, [f](float a) { return 66.f + 4.f * f + 0.12f * std::fabs(a - 30.f - 58.f * f); }, 5.f + 59.f * f, 60.f + 58.f * f, 1.5f, 4.5f, 0, 0.f, 1.4f, 10, 8); t.Trim("fault_iron", k, 0.50f, 0.f, 0.50f, 1.f, 0.9f); t.Studs(At("fit_bronze", 1), k, 0.28f, 0.2f, 0.28f, 0.8f, 3, 1.3f); t.Trim(At("fit_bronze", 2), k, 0.97f, 0.02f, 0.97f, 0.98f, 0.9f); }
		t.Trim(At("fit_bronze", 2), slab, 0.04f, 0.f, 0.04f, 1.f, 0.9f, 40); for (int i = 0; i < 3; ++i) { Column(t, At("fault_basalt", 3), {-9.f - 1.0f * static_cast<float>(i), e * (4.f + 5.f * static_cast<float>(i)), 146.f - 4.f * static_cast<float>(i)}, {-0.75f, e * 0.25f, 1.f}, 2.7f, 15.f - 3.f * static_cast<float>(i), Bone(1)); } t.Lamp(At("fit_bronze", 3), At("fit_light", 3), {0.f, e * 24.5f, 101.f}, 5.4f, Bone(0));
	}
	t.Studs(At("fit_bronze", 1), body, 0.06f, 0.f, 0.06f, 1.f, 16, 1.2f);
}
void FaultArms(Tailor& t, int s)
{
	Bracer(t, s, "fault_cloth", 0.24f, 1.02f, 0.4f); Winding w; w.path = ForeRings(t, s, 0.28f, 0.98f, 10); w.over = OverFore | OverWrist; w.side = s; w.cols = 30; w.rows = 10; w.lift = 1.4f; w.thick = 1.2f; w.shape = [](float u, float a, float r) { return Facet(a, std::max(r, 5.4f), 6, 0.95f) + 1.5f * (1.f - u); }; const Shell g = t.Wind("fault_iron", w);
	t.Trim("fault_basalt", g, 0.03f, 0.f, 0.03f, 1.f, 1.2f, 36); t.Trim("fault_basalt", g, 0.97f, 0.f, 0.97f, 1.f, 1.0f, 36); t.Trim("fault_seam", g, 0.62f, 0.f, 0.62f, 1.f, 0.65f, 36, 0.1f);
	const Vec3 go = Norm(LimbOf(*t.on.ren, s).elbow - LimbOf(*t.on.ren, s).wrist); for (int i = 0; i < 3; ++i) { const float v = 0.46f - 0.17f * static_cast<float>(i), h = 0.5f; Column(t, i % 2 ? "fault_iron" : "fault_basalt", g.At(v, h) - g.Out(v, h) * 1.5f, g.Out(v, h) * 0.75f + go, 2.5f, 8.f + 2.5f * static_cast<float>(i), g.Hang(v, h)); }
	t.Studs(At("fit_bronze", 1), g, 0.80f, 0.05f, 0.80f, 0.95f, 8, 1.1f); t.Trim(At("fit_bronze", 2), g, 0.10f, 0.f, 0.10f, 1.f, 0.8f, 36); t.Trim(At("fit_bronze", 2), g, 0.90f, 0.f, 0.90f, 1.f, 0.7f, 36); t.Plate(At("fit_bronze", 3), g, 0.78f, 0.5f, {1.1f, 2.4f, 2.4f}, 0.6f); t.Plate(At("fit_light", 3), g, 0.78f, 0.5f, {1.2f, 1.2f, 1.2f}, 0.9f);
}
void FaultFeet(Tailor& t)
{
	t.Tuck("fault_cloth", Taper); Boots(t, "fault_basalt", "rubber", 0.3f);
	for (const int s : {-1, 1})
	{
		Greave(t, s, "fault_cloth", 0.18f, 0.92f, -180.f, 180.f, 0.1f); const Shell g = Greave(t, s, "fault_iron", 0.16f, 0.94f, -180.f, 180.f, 1.0f, [](float u, float a, float r) { return Facet(a, std::max(r, 7.2f), 6, 0.95f) + 1.4f * std::pow(1.f - u, 2.f) + 1.2f * u * u; }, 1.2f); t.Trim("fault_basalt", g, 0.03f, 0.f, 0.03f, 1.f, 1.3f, 40); t.Trim("fault_basalt", g, 0.97f, 0.f, 0.97f, 1.f, 1.3f, 40);
		for (int i = 0; i < 5; ++i) { const float k0 = static_cast<float>(i) / 5.f, k1 = static_cast<float>(i + 1) / 5.f; t.Trim("fault_seam", g, 0.10f + 0.8f * k0, 0.5f + (i % 2 ? 0.03f : -0.03f), 0.10f + 0.8f * k1, 0.5f + (i % 2 ? -0.03f : 0.03f), 0.75f, 5, 0.1f); } for (const float h : {0.38f, 0.62f}) { t.Plate("fault_basalt", g, 0.45f, h, {1.1f, 2.f, 8.5f}, 0.3f); }
		const Shell k = Knee(t, s, "fault_basalt", 9.f, 78.f, 2.2f, 1.6f, 1.3f); Column(t, "fault_iron", k.At(0.3f, 0.5f) - Vec3(2.2f, 0.f, 0.f), {0.22f, 0.f, 1.f}, 2.4f, 7.5f, k.Hang(0.4f, 0.5f)); for (const float h : {0.30f, 0.70f}) { Column(t, "fault_basalt", k.At(0.35f, h) - k.Out(0.35f, h) * 2.f, k.Out(0.35f, h) * 0.15f + Vec3(0.f, 0.f, 1.f), 2.0f, 6.f, k.Hang(0.4f, h)); }
		t.Studs(At("fit_bronze", 1), g, 0.88f, 0.05f, 0.88f, 0.95f, 10, 1.1f); t.Trim(At("fit_bronze", 2), g, 0.11f, 0.f, 0.11f, 1.f, 0.9f, 40); t.Trim(At("fit_bronze", 2), k, 0.06f, 0.04f, 0.06f, 0.96f, 0.8f); Column(t, At("fault_basalt", 3), g.At(0.12f, 0.99f), {-0.8f, static_cast<float>(s) * 0.5f, 0.9f}, 2.3f, 11.f, g.Hang(0.12f, 0.99f)); t.Solid(At("fit_light", 3), {{}, k.At(0.62f, 0.5f) + Vec3(0.6f, 0.f, 0.f)}, k.Hang(0.5f, 0.5f), [](Builder& b) { b.Ball(Mat::Bronze, {}, {0.9f, 1.6f, 1.6f}, 10, 6); });
	}
}

// --- Prism Mail: long mail under mirrors with straight edges --------------------------------------------------------------
/** A crystal: six sides, a point at the far end. */
void Prism(Tailor& t, const std::string& cloth, const Vec3& at, const Vec3& way, float r, float length, const Pull& p) { const Vec3 up = Norm(way), side = Norm(Cross(up, std::fabs(up.x) < 0.8f ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f))); const Frame3 f{{side, Cross(up, side), up}, at}; t.Solid(cloth, f, p, [&](Builder& b) { b.Lathe(Mat::Bronze, {}, {{r * 0.7f, -1.f}, {r, length * 0.28f}, {r * 0.86f, length * 0.70f}, {0.02f, length}}, 5); }); }
void PrismHead(Tailor& t)
{
	Coif(t, "prism_cloth", 0.2f);
	// A helmet of eight flat faces that runs up to a point, and a narrow slit for the eyes.
	Winding w; w.path = Level(156.f, 193.f, 20, 4.f); w.over = OverSkull | OverFace | OverHair; w.base = 11.f; w.cols = 48; w.rows = 20; w.thick = 0.9f; w.bone = 2; w.ends = OverTheScarf;
	w.shape = [](float u, float a, float) { const float z = 156.f + 37.f * u, wide = z < 181.f ? 12.4f + 1.6f * (181.f - z) / 25.f : 12.4f * (1.f - 0.62f * std::pow((z - 181.f) / 12.f, 1.5f)); const float k = std::sin(a * kDeg), c = std::cos(a * kDeg); const float oval = wide / std::sqrt(k * k + c * c / (1.17f * 1.17f)); return Facet(a + 22.5f, oval, 8, 0.95f) + (c > 0.f ? 2.4f * std::exp(-a * a / 240.f) * Smooth(0.95f, 0.4f, u) : 0.f); };
	const Shell helm = t.Wind("prism_steel", w); t.Solid("prism_steel", {{}, {4.f, 0.f, 192.6f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {5.6f, 5.0f, 1.6f}, 8, 6); });
	for (const float h : {0.415f, 0.585f}) { t.Trim("prism_cloth", helm, 0.40f, h - 0.058f, 0.41f, h + 0.058f, 1.0f, 12, 0.9f); t.Trim("prism_edge", helm, 0.445f, h - 0.060f, 0.455f, h + 0.060f, 0.5f, 12, 0.3f); t.Trim("prism_edge", helm, 0.360f, h - 0.060f, 0.365f, h + 0.060f, 0.5f, 12, 0.3f); } t.Trim("prism_edge", helm, 0.02f, 0.5f, 0.98f, 0.5f, 0.7f, 26, 0.1f); for (int i = -2; i <= 2; ++i) { if (i) { t.Trim("prism_cloth", helm, 0.10f, 0.5f + 0.032f * static_cast<float>(i), 0.25f, 0.5f + 0.026f * static_cast<float>(i), 0.55f, 6, 0.4f); } } t.Trim("prism_edge", helm, 0.015f, 0.f, 0.015f, 1.f, 0.8f, 48);
	// A comb of prisms above it that breaks the light.
	for (int i = 0; i < 5; ++i) { const float f = static_cast<float>(i); Prism(t, "prism_edge", {13.f - 5.f * f, 0.f, 188.5f + 3.2f * std::sin((f + 0.6f) * 0.68f)}, {0.42f - 0.30f * f, 0.f, 1.f}, 2.5f, 13.f + 9.f * std::sin((f + 0.5f) * 0.62f), HeadBone()); }
	t.Trim(At("fit_bronze", 1), helm, 0.56f, 0.f, 0.56f, 1.f, 0.8f, 48); t.Studs(At("fit_bronze", 1), helm, 0.06f, 0.05f, 0.06f, 0.95f, 14, 0.9f); for (const float e : {-1.f, 1.f}) { t.Trim(At("fit_bronze", 2), helm, 0.10f, e * 0.25f, 0.90f, e * 0.25f, 0.6f, 20, 0.2f); Prism(t, At("prism_edge", 2), {0.f, e * 12.4f, 178.f}, {-0.5f, e * 0.85f, 0.75f}, 2.0f, 14.f, HeadBone()); Prism(t, At("prism_edge", 3), {-2.f, e * 12.6f, 174.f}, {-0.8f, e * 0.9f, 0.35f}, 1.8f, 12.f, HeadBone()); t.Solid(At("fit_light", 3), {{}, {3.f, e * 13.6f, 176.f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.5f, 0.8f, 1.5f}, 10, 6); }); }
}
void PrismChest(Tailor& t)
{
	Jacket(t, "prism_mail", "prism_edge"); Sash(t, "prism_cloth", "prism_edge", 0.35f, false);
	const Shell body = Harness(t, "prism_steel", 152.f, 109.f, 134.f, 1.3f, [](float u, float a, float r) { return Facet(a + 22.5f, r, 8, 0.8f) + 3.4f * std::exp(-a * a / 420.f) * std::sin(Clamp01(0.15f + 0.85f * u) * kPi); }, 1.1f); t.Trim("prism_edge", body, 0.03f, 0.5f, 0.97f, 0.5f, 0.7f, 20); t.Trim("prism_edge", body, 0.975f, 0.f, 0.975f, 1.f, 0.9f, 56); for (const float h : {0.34f, 0.66f}) { t.Trim("prism_edge", body, 0.04f, h, 0.72f, 0.5f, 0.5f, 18); }
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s); const Shell mail = Skirt(t, s, "prism_mail", 107.f, [](float) { return 51.f; }, 3.f, 179.f, 0.9f, 4.5f, 7, 1.0f, 0.8f, 22); t.Trim("prism_edge", mail, 0.985f, 0.f, 0.985f, 1.f, 0.75f, 48);
		// Blades on the shoulders, one above the other, that stand out far.
		const Shell cap = Spaulder(t, s, "prism_steel", 12.2f, -12.f, {}, [](float l, float a, float r) { return Facet(a, r, 8, 0.9f * std::cos(l * kDeg) * std::cos(l * kDeg)); }, 1.1f); (void)cap;
		for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); Winding w; const Limb3 l = LimbOf(*t.on.ren, s); const Vec3 o = l.shoulder + Vec3(0.f, e * (1.5f + 1.0f * f), 6.5f - 5.2f * f); w.path = Rings(o, o + Vec3(0.f, e * (22.f - 4.5f * f), 11.5f - 5.0f * f), {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, 0.f, 1.f, 7); w.a0 = 0.f; w.a1 = 180.f; w.cols = 12; w.rows = 7; w.thick = 0.8f; w.hang = [s](const Vec3&, const Pull&) { return Blend(Bone(s < 0 ? 17 : 18), Bone(s < 0 ? 3 : 6), 0.55f); }; w.shape = [f](float u, float a, float) { const float wide = (11.5f - 0.8f * f) * (1.f - 0.92f * std::pow(u, 1.5f)), high = 3.2f * (1.f - 0.9f * u); const float c = std::cos(a * kDeg), k = std::sin(a * kDeg); return 1.f / std::max(1e-3f, std::fabs(c) / std::max(0.2f, wide) + std::fabs(k) / std::max(0.2f, high)); }; const Shell blade = t.Wind("prism_steel", w); t.Trim("prism_edge", blade, 0.02f, 0.5f, 0.99f, 0.5f, 0.45f, 10, 0.1f); }
		Pauldron(t, s, "prism_steel", 0.24f, 0.60f, 90.f, 1.4f, 2.0f, 0.f, [](float, float a, float r) { return Facet(a, r, 8, 0.9f); });
		const Shell side = Skirt(t, s, "prism_steel", 106.f, [](float a) { return 74.f + 0.25f * std::fabs(a - 78.f); }, 44.f, 112.f, 2.4f, 5.f, 0, 0.f, 1.0f, 10, 8); t.Trim("prism_edge", side, 0.98f, 0.f, 0.98f, 1.f, 0.8f); t.Trim("prism_edge", side, 0.02f, 0.5f, 0.98f, 0.5f, 0.5f);
		t.Trim(At("fit_bronze", 2), side, 0.5f, 0.f, 0.5f, 1.f, 0.7f); t.Trim(At("fit_bronze", 2), mail, 0.88f, 0.f, 0.88f, 1.f, 0.55f, 48); for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); Prism(t, At("prism_edge", 3), {-8.f, e * (5.f + 5.f * f), 149.f - 1.5f * f}, {-0.55f, e * (0.15f + 0.28f * f), 1.f}, 2.4f - 0.2f * f, 24.f - 4.f * f, Bone(1)); }
	}
	// The tabard shows whose mail it is.
	for (const int s : {-1, 1}) { const Shell tab = Skirt(t, s, "prism_cloth", 108.f, [](float a) { return 44.f + 0.3f * a; }, 0.f, 26.f, 2.2f, 5.5f, 0, 0.f, 0.5f, 18, 8); t.Trim("prism_edge", tab, 0.985f, 0.f, 0.985f, 1.f, 0.6f); t.Trim("prism_edge", tab, 0.f, 0.98f, 0.98f, 0.98f, 0.45f); }
	t.Studs(At("fit_bronze", 1), body, 0.06f, 0.f, 0.06f, 1.f, 18, 1.0f); t.Studs(At("fit_bronze", 1), body, 0.90f, 0.02f, 0.90f, 0.98f, 20, 0.9f); Prism(t, At("fit_light", 3), body.At(0.28f, 0.5f) + Vec3(1.2f, 0.f, 3.5f), {0.f, 0.f, -1.f}, 1.7f, 8.f, body.Hang(0.28f, 0.5f));
}
void PrismArms(Tailor& t, int s)
{
	Bracer(t, s, "prism_mail", 0.24f, 1.02f, 0.45f); Winding w; w.path = ForeRings(t, s, 0.28f, 0.96f, 10); w.over = OverFore | OverWrist; w.side = s; w.a0 = -112.f; w.a1 = 112.f; w.cols = 24; w.rows = 10; w.lift = 1.3f; w.thick = 1.0f; w.shape = [](float u, float a, float r) { return Facet(a, std::max(r, 5.0f), 6, 0.95f) + 1.6f * std::pow(1.f - u, 2.f) + 1.5f * std::exp(-a * a / 260.f); }; w.ends = [](float a, float& u0, float& u1) { u0 = 0.f + 0.25f * Clamp01(std::fabs(a) / 112.f); u1 = 1.f - 0.12f * Clamp01(std::fabs(a) / 112.f); }; const Shell g = t.Wind("prism_steel", w); t.Trim("prism_edge", g, 0.02f, 0.f, 0.02f, 1.f, 0.7f); t.Trim("prism_edge", g, 0.98f, 0.f, 0.98f, 1.f, 0.6f); t.Trim("prism_edge", g, 0.02f, 0.5f, 0.98f, 0.5f, 0.55f);
	const Vec3 go = Norm(LimbOf(*t.on.ren, s).elbow - LimbOf(*t.on.ren, s).wrist); Prism(t, "prism_edge", g.At(0.35f, 0.5f), go * 1.0f + g.Out(0.35f, 0.5f) * 0.45f, 1.9f, 19.f, g.Hang(0.3f, 0.5f));
	t.Trim(At("fit_bronze", 1), g, 0.55f, 0.f, 0.55f, 1.f, 0.7f); t.Studs(At("fit_bronze", 2), g, 0.76f, 0.12f, 0.76f, 0.88f, 6, 0.9f); t.Trim(At("fit_bronze", 2), g, 0.13f, 0.f, 0.13f, 1.f, 0.6f); for (const float h : {0.30f, 0.70f}) { Prism(t, At("prism_edge", 3), g.At(0.4f, h), go + g.Out(0.4f, h) * 0.55f, 1.4f, 13.f, g.Hang(0.3f, h)); } t.Plate(At("fit_light", 3), g, 0.78f, 0.5f, {1.1f, 0.9f, 2.4f}, 0.7f);
}
void PrismFeet(Tailor& t)
{
	t.Tuck("prism_cloth", Taper); Boots(t, "prism_cloth", "rubber", 0.2f, "prism_edge");
	for (const int s : {-1, 1})
	{
		Greave(t, s, "prism_mail", 0.16f, 0.92f, -180.f, 180.f, 0.3f); const Shell g = Greave(t, s, "prism_steel", 0.10f, 0.94f, -128.f, 128.f, 1.0f, [](float u, float a, float r) { return Facet(a, std::max(r, 6.6f), 8, 0.95f) + 2.0f * std::exp(-a * a / 260.f) + 1.0f * std::pow(1.f - u, 3.f); }, 1.0f); t.Trim("prism_edge", g, 0.02f, 0.f, 0.02f, 1.f, 0.7f); t.Trim("prism_edge", g, 0.985f, 0.f, 0.985f, 1.f, 0.7f); t.Trim("prism_edge", g, 0.02f, 0.5f, 0.98f, 0.5f, 0.6f);
		const Shell k = Knee(t, s, "prism_steel", 9.f, 70.f, 2.0f, 3.2f, 1.1f); (void)k; Prism(t, "prism_edge", g.At(0.16f, 0.90f), {-0.75f, static_cast<float>(s) * 0.45f, 0.45f}, 1.9f, 13.f, g.Hang(0.16f, 0.90f)); Prism(t, "prism_edge", g.At(0.34f, 0.92f), {-0.75f, static_cast<float>(s) * 0.45f, 0.45f}, 1.6f, 10.f, g.Hang(0.34f, 0.92f));
		// Two plates over the foot, pointed.
		const Limb3 l = LimbOf(*t.on.ren, s); const Pull foot = Bone(s < 0 ? 11 : 14); Winding f; f.path = Rings({l.ankle.x + 5.f, l.ankle.y + static_cast<float>(s) * 0.4f, 4.5f}, {l.ankle.x + 23.f, l.ankle.y + static_cast<float>(s) * 1.8f, 3.0f}, {0.f, 0.f, 1.f}, {0.f, 1.f, 0.f}, 0.f, 1.f, 9); f.over = OverBoot; f.side = s; f.a0 = -92.f; f.a1 = 92.f; f.cols = 18; f.rows = 9; f.lift = 0.8f; f.base = 3.5f; f.thick = 0.8f; f.shape = [](float u, float a, float r) { return r + 1.5f * std::exp(-a * a / 260.f) * (1.f - u); }; f.hang = [foot](const Vec3&, const Pull&) { return foot; }; const Shell cap = t.Wind("prism_steel", f); t.Trim("prism_edge", cap, 0.5f, 0.03f, 0.5f, 0.97f, 0.5f);
		t.Trim(At("fit_bronze", 1), g, 0.55f, 0.f, 0.55f, 1.f, 0.7f); t.Trim(At("fit_bronze", 2), k, 0.05f, 0.04f, 0.05f, 0.96f, 0.7f); t.Studs(At("fit_bronze", 2), g, 0.80f, 0.1f, 0.80f, 0.9f, 7, 0.9f); Prism(t, At("prism_edge", 3), g.At(0.15f, 0.97f), {-0.7f, static_cast<float>(s) * 0.6f, 0.7f}, 1.7f, 14.f, g.Hang(0.15f, 0.97f)); t.Solid(At("fit_light", 3), {{}, k.At(0.68f, 0.5f) + Vec3(0.5f, 0.f, 0.f)}, k.Hang(0.5f, 0.5f), [](Builder& b) { b.Ball(Mat::Bronze, {}, {0.8f, 1.2f, 1.8f}, 10, 6); });
	}
}
} // namespace

void SewHeavy(Tailor& t, ArmorSet s, GearSlot g)
{
	struct Hand { void (*head)(Tailor&); void (*chest)(Tailor&); void (*arm)(Tailor&, int); void (*feet)(Tailor&); };
	const Hand h = s == ArmorSet::Kilnplate ? Hand{KilnHead, KilnChest, KilnArms, KilnFeet} : s == ArmorSet::FaultIron ? Hand{FaultHead, FaultChest, FaultArms, FaultFeet} : Hand{PrismHead, PrismChest, PrismArms, PrismFeet};
	switch (g) { case GearSlot::Head: h.head(t); break; case GearSlot::Chest: h.chest(t); break; case GearSlot::Bracers: h.arm(t, -1); h.arm(t, 1); break; default: h.feet(t); break; }
}
} // namespace ab
