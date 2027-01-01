// The four medium sets, in cloth, mail and small plates: Reef Guard, Snowmantle, Riverglass and the Thorncoat.
#include "ArmorKit.h"

namespace ab
{
namespace
{
Pull HeadBone() { return Bone(2); }
/** A breastplate and a back plate in one, with room for the arms. `low` is the height of the armholes. */
Shell Cuirass(Tailor& t, const std::string& cloth, float z0, float z1, float low, float lift, std::function<float(float, float, float)> shape, float thick)
{
	Winding w; w.path = Level(z0, z1, 16); w.over = OverTorso; w.cols = 56; w.rows = 16; w.lift = lift; w.thick = thick; w.shape = std::move(shape);
	w.ends = [=](float a, float& u0, float& u1) { const float k = std::fabs(Wrap180(a)), side = Smooth(44.f, 72.f, k) * Smooth(140.f, 114.f, k); u0 = 0.f; u1 = Lerp(1.f, (low - z0) / (z1 - z0), side); };
	return t.Wind(cloth, w);
}

// --- Reef Guard: scales gone green, one great shell, coral and rope --------------------------------------------------
void ReefHead(Tailor& t)
{
	Hair(t, 0.9f, 6.f);
	Tailor::Cap c; c.over = OverSkull; c.l0 = -24.f; c.lift = 1.7f; c.cols = 56; c.rows = 18; c.thick = 0.7f;
	c.span = [](float l, float& a0, float& a1) { a0 = Lerp(76.f, 0.f, Smooth(6.f, 15.f, l)); a1 = 360.f - a0; };
	c.shape = [](float l, float a, float r) { const float mid = std::exp(-std::pow(std::sin(a * kDeg) / 0.16f, 2.f)) * Smooth(10.f, 45.f, l); return r + 1.6f * mid + 2.6f * Smooth(20.f, 8.f, l) * std::pow(std::fabs(std::cos(a * kDeg)), 1.5f) * (l > 2.f ? 1.f : 0.4f); };
	const Shell helm = t.Dome("reef_scale", c);
	// The fin of a great fish, from the brow over the crown to the neck.
	for (int i = 0; i < 11; ++i) { const float a = (38.f + 13.5f * static_cast<float>(i)) * kDeg, k = std::sin(static_cast<float>(i + 1) / 12.f * kPi); const Vec3 d{std::cos(a), 0.f, std::sin(a)}, o = Vec3(5.f, 0.f, 173.f) + d * 11.4f, go = Norm(d + Vec3(-0.55f, 0.f, 0.05f)); t.Horn("reef_shell", {o, o + go * (7.f * k + 2.f), o + go * (15.f * k + 3.f) + Vec3(-2.f, 0.f, 0.f)}, 0.75f, 0.2f, HeadBone(), 6); t.Grow("reef_scale", {o, go, {0.f, 1.f, 0.f}, 13.5f * k + 3.f, 7.f, 0.f, 0.02f, 0.5f, 0.25f, 5, HeadBone(), 190}); }
	for (const float e : {-1.f, 1.f}) { Winding g; g.path = Level(177.f, 157.f, 8, 5.f); g.over = OverSkull | OverFace; g.a0 = 62.f; g.a1 = 112.f; g.cols = 10; g.rows = 8; g.thick = 0.6f; g.lift = 1.3f; g.bone = 2; g.ends = [](float a, float& u0, float& u1) { u0 = 0.f; u1 = 1.f - 0.45f * Clamp01((a - 70.f) / 42.f); }; for (Ring3& k : g.path) { k.side.y = e; } t.Wind("reef_scale", g); }
	const Shell neck = Cowl(t, "reef_cloth", 169.f, 153.f, 96.f, 1.0f, 3.5f); Rows(t, "reef_scale", neck, 0.1f, 0.85f, 4, 0.01f, 0.99f, 15, {{}, {}, {}, 6.2f, 5.6f, 0.f, 0.14f, 0.5f, 0.8f, 5, {}, 200}, 7.f);
	t.Studs(At("fit_bronze", 1), helm, 0.44f, 0.04f, 0.44f, 0.96f, 20, 0.8f); t.Trim(At("reef_shell", 2), helm, 0.02f, 0.f, 0.40f, 0.f, 0.6f, 16); t.Trim(At("reef_shell", 2), helm, 0.02f, 1.f, 0.40f, 1.f, 0.6f, 16);
	for (const float e : {-1.f, 1.f}) { const Vec3 o{5.f, e * 11.5f, 178.f}; t.Solid(At("reef_shell", 2), {{}, o}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {3.2f, 1.4f, 3.2f}, 12, 8); }); t.Horn(At("reef_coral", 3), {o, o + Vec3(-3.f, e * 3.f, 5.f), o + Vec3(-8.f, e * 5.f, 10.f), o + Vec3(-9.f, e * 7.f, 16.f)}, 1.2f, 0.4f, HeadBone(), 7); t.Horn(At("reef_coral", 3), {o + Vec3(-6.f, e * 4.2f, 8.f), o + Vec3(-12.f, e * 5.f, 10.f), o + Vec3(-16.f, e * 6.f, 14.f)}, 0.8f, 0.3f, HeadBone(), 6); t.Solid(At("fit_light", 3), {{}, o + Vec3(0.f, e * 1.4f, 0.f)}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.1f, 0.6f, 1.1f}, 8, 6); }); }
}
void ReefChest(Tailor& t)
{
	Jacket(t, "reef_cloth", "ropework"); Sash(t, "reef_cloth", "ropework", 0.35f);
	const Frond scale{{}, {}, {}, 6.8f, 6.0f, 0.f, 0.14f, 0.5f, 0.85f, 5, {}, 200};
	const Shell body = Cuirass(t, "reef_cloth", 151.f, 108.f, 134.f, 0.6f, nullptr, 0.4f); Shell down = body;
	// The winding starts at the top here, so rows run down it.
	Rows(t, "reef_scale", down, 0.06f, 0.93f, 9, 0.f, 1.f, 30, scale, 8.f, [](Frond& f, int row, float h) { f.shade = static_cast<uint8_t>(165.f + 60.f * std::fabs(std::sin(static_cast<float>(row) * 1.7f + h * 40.f))); });
	// One scallop, as wide as the shoulder, and small scales on the other side.
	const Shell shell = Spaulder(t, -1, "reef_shell", 13.2f, -16.f, {0.f, 1.0f, -0.5f}, [](float l, float a, float r) { return r + 0.9f * std::cos(a * kDeg * 11.f) * std::cos(l * kDeg) + 4.0f * Smooth(25.f, -16.f, l); }, 1.0f);
	const Shell second = Pauldron(t, -1, "reef_shell", 0.20f, 0.68f, 92.f, 2.2f, 3.6f, 0.f, [](float, float a, float r) { return r + 0.6f * std::cos(a * kDeg * 11.f); });
	for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); Pauldron(t, 1, "reef_scale", -0.34f + 0.25f * f, 0.02f + 0.25f * f, 84.f, 0.9f + 0.3f * f, 2.1f + 0.3f * f); }
	for (const int s : {-1, 1}) { for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); const Shell k = Skirt(t, s, "reef_cloth", 105.f, [f](float) { return 74.f - 3.f * f; }, 8.f + 58.f * f, 62.f + 58.f * f, 1.0f, 3.2f, 0, 0.f, 0.6f, 12, 12); Rows(t, "reef_scale", k, 0.20f, 0.94f, 5, 0.04f, 0.96f, 5, {{}, {}, {}, 7.5f, 6.2f, 0.f, 0.14f, 0.5f, 0.85f, 5, {}, 200}, 7.f); } }
	t.Horn("ropework", {{18.6f, -3.f, 103.f}, {20.5f, -3.5f, 98.f}, {20.8f, -4.f, 90.f}, {20.4f, -4.6f, 80.f}}, 1.0f, 0.8f, {}, 8, [](float k) { return Blend(Bone(0), Bone(9), k * 0.7f); });
	t.Studs(At("fit_bronze", 1), body, 0.97f, 0.f, 0.97f, 1.f, 26, 0.9f); t.Trim(At("fit_bronze", 2), shell, 0.02f, 0.f, 0.02f, 1.f, 0.7f); t.Trim(At("ropework", 2), body, 0.55f, 0.f, 0.80f, 1.f, 0.9f); t.Trim(At("ropework", 2), body, 0.80f, 0.f, 0.55f, 1.f, 0.9f);
	t.Solid(At("fit_bronze", 2), {{}, {18.2f, 0.f, 138.f}}, Bone(1), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.3f, 3.2f, 3.2f}, 14, 8); });
	for (int i = 0; i < 4; ++i) { const float a = 1.1f * static_cast<float>(i); const Vec3 o = shell.At(0.55f, 0.18f + 0.17f * static_cast<float>(i)), d = shell.Out(0.55f, 0.18f + 0.17f * static_cast<float>(i)); t.Horn(At("reef_coral", 3), {o, o + d * 4.f + Vec3(0.f, 0.f, 2.f), o + d * 7.f + Vec3(std::sin(a) * 3.f, 0.f, 6.f), o + d * 8.f + Vec3(std::sin(a) * 5.f, 0.f, 11.f)}, 1.2f, 0.35f, Bone(17), 7); }
	t.Lamp(At("fit_bronze", 3), At("fit_light", 3), {2.f, 22.5f, 101.f}, 6.f, Bone(0)); (void)second;
}
void ReefArms(Tailor& t, int s)
{
	const Shell b = Bracer(t, s, "reef_cloth", 0.24f, 1.02f, 0.5f);
	Rows(t, "reef_scale", b, 0.10f, 0.80f, 6, 0.f, 1.f, 10, {{}, {}, {}, 5.6f, 5.0f, 0.f, 0.16f, 0.5f, 0.85f, 5, {}, 200}, 9.f);
	// A fin on the outside, as on a flying fish.
	const Vec3 go = Norm(LimbOf(*t.on.ren, s).elbow - LimbOf(*t.on.ren, s).wrist);
	for (int i = 0; i < 6; ++i) { const float v = 0.90f - 0.14f * static_cast<float>(i), k = std::sin((static_cast<float>(i) + 1.5f) / 7.5f * kPi); const Vec3 o = b.At(v, 0.47f), d = Norm(b.Out(v, 0.47f) * 0.85f + go * 0.75f); t.Horn("reef_shell", {o, o + d * (6.f + 7.f * k)}, 0.55f, 0.2f, b.Hang(v, 0.47f), 6); t.Grow("reef_scale", {o, d, Cross(go, d), 5.f + 7.f * k, 5.2f, 0.f, 0.02f, 0.5f, 0.3f, 4, b.Hang(v, 0.47f), 190}); }
	t.Trim("ropework", b, 0.97f, 0.f, 0.97f, 1.f, 0.7f); t.Trim("ropework", b, 0.90f, 0.f, 0.90f, 1.f, 0.7f); t.Trim(At("fit_bronze", 1), b, 0.06f, 0.f, 0.06f, 1.f, 0.7f); t.Plate(At("reef_shell", 2), b, 0.35f, 0.75f, {1.0f, 2.2f, 4.5f}, 1.2f); t.Plate(At("reef_shell", 2), b, 0.35f, 0.25f, {1.0f, 2.2f, 4.5f}, 1.2f);
	t.Plate(At("fit_bronze", 3), b, 0.62f, 0.75f, {0.9f, 1.8f, 2.6f}, 1.2f); t.Plate(At("fit_light", 3), b, 0.62f, 0.75f, {1.0f, 0.7f, 1.3f}, 1.5f); const Vec3 o = b.At(0.2f, 0.47f); t.Horn(At("reef_coral", 3), {o, o + go * 5.f + b.Out(0.2f, 0.47f) * 4.f, o + go * 11.f + b.Out(0.2f, 0.47f) * 5.f}, 1.3f, 0.3f, b.Hang(0.2f, 0.47f), 7);
}
void ReefFeet(Tailor& t)
{
	t.Tuck("reef_cloth", Slim); Boots(t, "reef_cloth", "rubber", 0.15f, "ropework");
	for (const int s : {-1, 1})
	{
		Greave(t, s, "reef_cloth", 0.18f, 0.92f, -180.f, 180.f, 0.2f); const Shell g = Greave(t, s, "reef_scale", 0.14f, 0.86f, -96.f, 96.f, 1.1f, [](float u, float a, float r) { return r + 1.0f * std::exp(-a * a / 300.f) + 0.9f * (1.f - u) * (1.f - u); }, 0.8f);
		Rows(t, "reef_scale", g, 0.55f, 0.95f, 3, 0.02f, 0.98f, 8, {{}, {}, {}, 5.6f, 5.4f, 0.f, 0.14f, 0.5f, 0.85f, 5, {}, 205}, 8.f);
		for (int i = 0; i < 4; ++i) { const float v = 0.16f + 0.17f * static_cast<float>(i), k = 1.f - 0.18f * static_cast<float>(i); const Vec3 o = g.At(v, 0.99f), d{-0.72f, static_cast<float>(s) * 0.42f, 0.55f}; t.Horn("reef_shell", {o, o + Norm(d) * (13.f * k)}, 0.6f, 0.2f, g.Hang(v, 0.98f), 6); t.Grow("reef_scale", {o, d, {0.f, static_cast<float>(s), 0.f}, 12.f * k, 6.5f, 0.f, 0.02f, 0.5f, 0.3f, 4, g.Hang(v, 0.98f), 190}); }
		const Shell k = Knee(t, s, "reef_shell", 7.5f, 72.f, 2.0f, 0.8f); t.Studs(At("fit_bronze", 1), g, 0.06f, 0.06f, 0.06f, 0.94f, 8, 0.8f); t.Trim(At("fit_bronze", 2), k, 0.04f, 0.04f, 0.04f, 0.96f, 0.5f); t.Trim(At("fit_bronze", 2), g, 0.98f, 0.f, 0.98f, 1.f, 0.6f); const Vec3 o = k.At(0.5f, 0.5f); t.Horn(At("reef_coral", 3), {o, o + Vec3(4.f, 0.f, 3.f), o + Vec3(5.f, 0.f, 9.f)}, 1.3f, 0.4f, k.Hang(0.5f, 0.5f), 7); t.Solid(At("fit_light", 3), {{}, g.At(0.25f, 0.5f)}, g.Hang(0.25f, 0.5f), [](Builder& b) { b.Ball(Mat::Bronze, {}, {0.8f, 1.5f, 1.5f}, 10, 6); });
	}
}

// --- Snowmantle: felt, hide and a great deal of fur ------------------------------------------------------------------
void Fur(Tailor& t, const Shell& on, float v0, float v1, int rows, float h0, float h1, int count, float length, float lean = 24.f, const std::string& cloth = "snow_fur", bool up = false)
{
	Rows(t, cloth, on, v0, v1, rows, h0, h1, count, {{}, {}, {}, length, length * 0.46f, 38.f, 0.22f, 0.35f, 0.f, 4, {}, 200}, lean, [up, length](Frond& f, int row, float h)
	{
		const float k = std::sin(h * 187.f + static_cast<float>(row) * 3.1f), side = std::sin(h * 311.f + static_cast<float>(row)); if (up) { f.along = -f.along + f.out * 0.8f; }
		f.length = length * (1.f + 0.28f * k); f.along = f.along + Cross(f.along, f.out) * (0.28f * side); f.shade = static_cast<uint8_t>(185.f + 55.f * k);
	});
}
void SnowHead(Tailor& t)
{
	t.Copy(Under::Hair, "hair", 0.f);
	const Shell hood = Hood(t, "snow_felt", 1.5f, 62.f, 46.f, [](float l, float a, float r) { return r + 0.5f * std::sin(l * kDeg * 9.f) + 3.f * std::exp(-std::pow((l - 50.f) / 30.f, 2.f)) * (std::fabs(Wrap180(a)) > 120.f ? 1.f : 0.f); });
	// A ring of fur around the face, standing forward.
	const int n = t.lod == 2 ? 16 : 34;
	for (const float e : {0.004f, 0.996f}) { for (int row = 0; row < 2; ++row) { for (int i = 0; i < n; ++i) { const float v = 0.06f + 0.94f * (static_cast<float>(i) + 0.5f * static_cast<float>(row)) / static_cast<float>(n); const Vec3 p = hood.At(v, e), out = hood.Out(v, e), in = Norm(Vec3(5.f, 0.f, 173.f) - p); const float k = std::sin(static_cast<float>(i) * 2.4f + e * 9.f); t.Grow("snow_fur", {p - Vec3(1.2f * static_cast<float>(row), 0.f, 0.f), Norm(Vec3(0.55f, 0.f, 0.f) + out * (0.9f - 0.3f * static_cast<float>(row))), Norm(Vec3(1.f, 0.f, 0.f) - in * 0.4f), 6.6f + 1.4f * k, 3.4f * (t.lod == 2 ? 2.f : 1.f), 42.f, 0.22f, 0.35f, 0.f, 4, HeadBone(), static_cast<uint8_t>(205.f + 40.f * k)}); } } }
	const Shell lie = Cowl(t, "snow_felt", 168.f, 152.f, 42.f, 1.2f, 4.5f); Fur(t, lie, 0.35f, 0.95f, 4, 0.f, 1.f, 30, 7.5f);
	for (const float e : {-1.f, 1.f}) { const Vec3 o{9.f, e * 11.8f, 166.f}; t.Horn("snow_hide", {o, o + Vec3(1.f, e * 1.5f, -5.f), o + Vec3(1.5f, e * 1.5f, -11.f)}, 0.55f, 0.55f, HeadBone(), 6); for (int i = 0; i < 9; ++i) { const float a = static_cast<float>(i) * 2.4f; t.Grow("snow_fur", {o + Vec3(1.5f, e * 1.5f, -11.f), {std::cos(a) * 0.5f, std::sin(a) * 0.5f, -0.7f}, {std::cos(a), std::sin(a), 0.3f}, 4.6f, 2.4f, 30.f, 0.22f, 0.4f, 0.f, 4, HeadBone(), 215}); } }
	for (int i = 0; i < 3; ++i) { const float h = 0.28f + 0.22f * static_cast<float>(i); t.Trim(At("snow_hide", 1), hood, 0.1f, h, 1.f, h, 0.55f, 24); } t.Studs(At("fit_bronze", 2), hood, 0.50f, 0.10f, 0.50f, 0.90f, 16, 0.9f);
	for (const float e : {-1.f, 1.f}) { const Vec3 o{2.f, e * 12.f, 184.f}; t.Horn(At("dune_horn", 3), {o, o + Vec3(-3.f, e * 5.f, 1.f), o + Vec3(-4.f, e * 9.f, 6.f), o + Vec3(-1.f, e * 10.f, 13.f)}, 2.2f, 0.3f, HeadBone(), 9); } t.Solid(At("fit_light", 3), {{}, hood.At(0.70f, 0.f) + Vec3(1.6f, 0.f, 1.f)}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.2f, 1.9f, 1.9f}, 10, 8); });
}
void SnowChest(Tailor& t)
{
	Jacket(t, "snow_felt", "snow_hide", 0.35f); Sash(t, "snow_hide", "fit_hide", 0.5f, false);
	const auto hem = [](float a) { return 134.f + 3.f * std::cos(a * kDeg * 2.f); }; const Shell cape = Mantle(t, "snow_hide", 158.f, hem, 12.f, 348.f, 1.0f, 1.6f); Fur(t, cape, 0.05f, 0.98f, 7, 0.f, 1.f, 46, 10.5f);
	Winding w; w.path = Level(150.f, 108.f, 14); w.over = OverTorso; w.a0 = -56.f; w.a1 = 56.f; w.cols = 24; w.rows = 22; w.lift = 0.7f; w.shape = [](float u, float, float r) { return r + 0.7f * std::fabs(std::sin(u * 15.f)); }; const Shell quilt = t.Wind("snow_felt", w);
	for (int i = 0; i < 4; ++i) { const float v = 0.18f + 0.22f * static_cast<float>(i); t.Horn("dune_horn", {quilt.At(v, 0.42f) + quilt.Out(v, 0.42f) * 0.5f, quilt.At(v, 0.5f) + quilt.Out(v, 0.5f) * 1.3f, quilt.At(v, 0.58f) + quilt.Out(v, 0.58f) * 0.5f}, 0.8f, 0.6f, quilt.Hang(v, 0.5f), 7); }
	for (const int s : {-1, 1})
	{
		const Shell coat = Skirt(t, s, "snow_felt", 107.f, [](float) { return 57.f; }, 4.f, 179.f, 1.1f, 5.5f, 5, 1.0f, 0.9f, 22); Fur(t, coat, 0.90f, 1.0f, 2, 0.f, 1.f, 26, 8.5f, 14.f); Fur(t, coat, 0.1f, 0.1f, 1, 0.f, 0.02f, 1, 5.f);
		for (int i = 0; i < 9; ++i) { const float v = 0.12f + 0.09f * static_cast<float>(i); t.Grow("snow_fur", {coat.At(v, 0.005f), {0.45f, static_cast<float>(-s) * 0.2f, -0.8f}, {1.f, 0.f, 0.f}, 7.f, 3.4f, 30.f, 0.22f, 0.35f, 0.f, 4, coat.Hang(v, 0.f), 215}); } t.Trim(At("fit_bronze", 2), coat, 0.80f, 0.02f, 0.80f, 0.98f, 0.5f); t.Studs(At("fit_bronze", 2), coat, 0.74f, 0.05f, 0.74f, 0.95f, 12, 0.9f);
		t.Solid("fit_hide", {{}, {5.f, static_cast<float>(s) * 22.f, 99.f}}, Bone(0), [](Builder& b) { b.Bevel(Mat::Leather, {}, {4.5f, 2.4f, 4.5f}, {}, 1.2f); });
	}
	Strap(t, At("fit_hide", 1), At("fit_bronze", 1), quilt, 0.02f, 0.06f, 0.98f, 0.90f, 3.4f, 0.55f); Strap(t, At("fit_hide", 1), At("fit_bronze", 1), quilt, 0.02f, 0.94f, 0.98f, 0.10f, 3.4f, -1.f);
	for (int i = -3; i <= 3; ++i) { const float y = 3.1f * static_cast<float>(i); t.Horn(At("dune_horn", 3), {{16.f - 0.25f * y * y * 0.1f, y, 150.f - 0.10f * (9.f - y * y * 0.1f)}, {17.2f, y * 1.05f, 146.5f}, {17.6f, y * 1.1f, 142.f - 0.3f * (9.f - std::fabs(y))}}, 1.1f, 0.2f, Bone(1), 7); } t.Lamp(At("fit_bronze", 3), At("fit_light", 3), {-3.f, 23.f, 102.f}, 6.4f, Bone(0));
}
void SnowArms(Tailor& t, int s)
{
	const Shell b = Bracer(t, s, "snow_felt", 0.24f, 1.03f, 0.9f, [](float u, float, float r) { return r + 0.6f * std::fabs(std::sin(u * 12.f)); });
	t.Copy(Under::Hand, "snow_hide", 0.45f, [s](Vec3& p, const Vec3&) { (void)s; return p.z < 109.f; });
	// Thick cuffs at both ends, so that the arm is widest at the wrist.
	Fur(t, b, 0.72f, 0.92f, 3, 0.f, 1.f, 16, 7.5f, 34.f); Fur(t, b, 0.02f, 0.14f, 2, 0.f, 1.f, 15, 6.5f, 30.f); Strap(t, "snow_hide", "fit_bronze", b, 0.42f, 0.f, 0.42f, 1.f, 2.4f, 0.45f); Strap(t, At("snow_hide", 1), At("fit_bronze", 1), b, 0.58f, 0.f, 0.58f, 1.f, 1.8f, 0.45f);
	t.Plate(At("dune_horn", 2), b, 0.36f, 0.5f, {1.0f, 2.4f, 5.f}, 1.0f); t.Trim(At("fit_bronze", 2), b, 0.18f, 0.f, 0.18f, 1.f, 0.5f); const Vec3 o = b.At(0.14f, 0.5f), d = b.Out(0.14f, 0.5f), go = Norm(b.At(0.f, 0.5f) - b.At(1.f, 0.5f)); t.Horn(At("dune_horn", 3), {o, o + d * 4.f + go * 3.f, o + d * 6.f + go * 9.f}, 1.7f, 0.3f, b.Hang(0.14f, 0.5f), 8); t.Plate(At("fit_light", 3), b, 0.36f, 0.5f, {1.1f, 0.6f, 2.4f}, 1.3f);
}
void SnowFeet(Tailor& t)
{
	t.Tuck("snow_felt", [](float z) { return Slim(z) * (z > 50.f ? 1.15f : 1.f); }); Boots(t, "snow_hide", "fit_hide", 0.5f);
	for (const int s : {-1, 1})
	{
		const Shell g = Greave(t, s, "snow_hide", 0.16f, 0.94f, -180.f, 180.f, 0.6f); Fur(t, g, 0.03f, 0.86f, 6, 0.f, 1.f, 17, 9.f, 20.f); Fur(t, g, 0.02f, 0.02f, 1, 0.f, 1.f, 17, 7.f, 20.f, "snow_fur", true);
		const Shell out = Greave(t, s, "snow_hide", 0.20f, 0.92f, -180.f, 180.f, 2.0f, nullptr, 0.f, 2, 12); (void)out;
		for (int i = 0; i < 2; ++i) { const float v = 0.18f + 0.34f * static_cast<float>(i); t.Trim("fit_hide", g, v, 0.f, v + 0.34f, 1.f, 0.9f, 36, 2.6f); t.Trim("fit_hide", g, v + 0.34f, 0.f, v, 1.f, 0.9f, 36, 2.6f); }
		t.Trim(At("fit_bronze", 1), g, 0.90f, 0.f, 0.90f, 1.f, 0.9f, 36, 2.4f); const Shell k = Knee(t, s, At("snow_hide", 2), 7.5f, 66.f, 2.2f); t.Studs(At("fit_bronze", 2), k, 0.12f, 0.1f, 0.12f, 0.9f, 7, 0.8f); const Vec3 o = k.At(0.45f, 0.5f); t.Horn(At("dune_horn", 3), {o, o + Vec3(3.f, 0.f, 1.5f), o + Vec3(4.5f, 0.f, 6.f)}, 1.7f, 0.3f, k.Hang(0.5f, 0.5f), 8); t.Solid(At("fit_light", 3), {{}, g.At(0.34f, 0.5f) + Vec3(3.4f, 0.f, 0.f)}, g.Hang(0.34f, 0.5f), [](Builder& b) { b.Ball(Mat::Bronze, {}, {0.9f, 1.5f, 1.5f}, 10, 6); });
	}
}

// --- Riverglass: dark mail under plates of green glass, hung like drops ------------------------------------------------
Frond Drop(float length, float width) { return {{}, {}, {}, length, width, 0.f, 0.20f, 0.62f, 0.45f, 7, {}, 225}; }
void RiverHead(Tailor& t)
{
	Hair(t, 0.9f, 2.f);
	Tailor::Cap c; c.over = OverSkull; c.l0 = -20.f; c.lift = 1.4f; c.cols = 52; c.rows = 18; c.thick = 0.6f; c.span = [](float l, float& a0, float& a1) { a0 = Lerp(66.f, 0.f, Smooth(4.f, 14.f, l)); a1 = 360.f - a0; }; const Shell helm = t.Dome("river_mail", c);
	// A brow of glass, and a wave of it that breaks over the crown.
	Tailor::Cap g; g.over = OverSkull; g.l0 = 7.f; g.l1 = 34.f; g.lift = 2.4f; g.rows = 6; g.cols = 24; g.thick = 0.8f; g.span = [](float l, float& a0, float& a1) { const float k = 62.f * (1.f - 0.5f * Clamp01((l - 7.f) / 27.f)); a0 = -k; a1 = k; }; g.shape = [](float l, float, float r) { return r + 2.2f * Smooth(20.f, 7.f, l); }; const Shell brow = t.Dome("river_glass", g);
	for (const float y : {-0.55f, 0.55f}) { Winding w; w.path = Rings({2.f, y - 0.1f, 176.f}, {2.f, y + 0.1f, 176.f}, {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, 0.f, 1.f, 2); w.a0 = 42.f; w.a1 = 205.f; w.cols = 36; w.rows = 2; w.thick = 0.f; w.bone = 2; (void)w; }
	for (int i = 0; i < 9; ++i) { const float f = static_cast<float>(i) / 8.f, a = Lerp(50.f, 158.f, f) * kDeg; const Vec3 d{std::cos(a), 0.f, std::sin(a)}, o = Vec3(4.5f, 0.f, 174.f) + d * 11.f; Frond q = Drop(9.f + 15.f * std::sin(f * 2.4f), 7.6f); q.at = o; q.along = Norm(d + Vec3(-0.9f, 0.f, 0.25f)); q.out = {0.f, 1.f, 0.f}; q.bend = 0.f; q.ridge = 0.09f; q.pull = HeadBone(); t.Grow("river_glass", q); q.out = {0.f, -1.f, 0.f}; t.Grow("river_glass", q); }
	const Shell neck = Cowl(t, "river_mail", 169.f, 151.f, 88.f, 1.0f, 4.f); Rows(t, "river_glass", neck, 0.80f, 0.80f, 1, 0.02f, 0.98f, 13, Drop(7.f, 4.2f), 8.f);
	for (const float e : {-1.f, 1.f}) { Winding k; k.path = Level(177.f, 159.f, 8, 5.f); k.over = OverSkull | OverFace; k.a0 = 66.f; k.a1 = 104.f; k.cols = 8; k.rows = 8; k.lift = 1.1f; k.thick = 0.6f; k.bone = 2; k.ends = [](float a, float& u0, float& u1) { u0 = 0.f; u1 = 1.f - 0.5f * std::fabs(a - 80.f) / 24.f; }; for (Ring3& q : k.path) { q.side.y = e; } t.Wind("river_mail", k); }
	t.Trim(At("fit_bronze", 1), brow, 0.f, 0.f, 0.f, 1.f, 0.5f); t.Trim(At("fit_bronze", 2), helm, 0.47f, 0.f, 0.47f, 1.f, 0.5f); t.Trim(At("fit_bronze", 2), helm, 0.03f, 0.02f, 0.03f, 0.98f, 0.5f); for (const float h : {0.24f, 0.76f}) { const Vec3 o = helm.At(0.42f, h), d = helm.Out(0.42f, h); t.Solid(At("fit_bronze", 2), {{}, o}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {2.f, 1.f, 2.f}, 12, 8); }); for (int i = 0; i < 3; ++i) { Frond q = Drop(13.f - 2.5f * static_cast<float>(i), 4.2f); q.at = o + d * 0.6f; q.along = {-1.f, d.y * 0.35f, 0.75f - 0.55f * static_cast<float>(i)}; q.out = d; q.pull = HeadBone(); t.Grow(At("river_glass", 3), q); } t.Solid(At("fit_light", 3), {{}, o + d * 1.1f}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.f, 0.7f, 1.f}, 10, 6); }); }
}
void RiverChest(Tailor& t)
{
	Jacket(t, "river_cloth", "river_reed"); Sash(t, "river_cloth", "river_reed", 0.35f); t.Copy(Under::Top, "river_mail", 0.7f, [](Vec3& p, const Vec3&) { return p.z > 113.5f && std::fabs(p.y) < 32.f; }, "ivory");
	// Three rows of drops on each shoulder, one great lens on the breast, and drops around the hem.
	for (const int s : {-1, 1})
	{
		for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); const Shell k = Pauldron(t, s, "river_mail", -0.36f + 0.24f * f, -0.02f + 0.24f * f, 86.f - 4.f * f, 1.3f, 2.0f); Rows(t, "river_glass", k, 0.10f, 0.10f, 1, 0.02f, 0.98f, 6, Drop(11.5f - f, 5.6f), 13.f); }
		const Shell skirt = Skirt(t, s, "river_mail", 106.f, [](float a) { return 76.f + 3.f * std::cos(a * kDeg * 2.f); }, 8.f, 178.f, 1.0f, 3.f, 5, 0.8f); Rows(t, "river_glass", skirt, 0.45f, 0.86f, 2, 0.02f, 0.98f, 11, Drop(11.f, 6.0f), 9.f); t.Trim("river_reed", skirt, 0.985f, 0.f, 0.985f, 1.f, 0.6f);
	}
	Winding w; w.path = Level(151.f, 110.f, 14); w.over = OverTorso; w.a0 = -52.f; w.a1 = 52.f; w.cols = 22; w.rows = 14; w.lift = 1.1f; w.ends = [](float a, float& u0, float& u1) { u0 = 0.02f + 0.16f * std::fabs(a) / 52.f; u1 = 1.f - 0.5f * std::fabs(a) / 52.f; }; w.shape = [](float u, float a, float r) { return r + 1.6f * std::exp(-a * a / 420.f) * std::sin(Clamp01(u) * kPi); }; const Shell breast = t.Wind("river_glass", w); t.Trim("fit_bronze", breast, 0.f, 0.f, 0.f, 1.f, 0.5f); t.Trim("fit_bronze", breast, 1.f, 0.f, 1.f, 1.f, 0.5f);
	t.Solid("fit_bronze", {Mat3::From({-96.f, 0.f, 0.f}), breast.At(0.34f, 0.5f) + Vec3(0.2f, 0.f, 0.f)}, breast.Hang(0.34f, 0.5f), [](Builder& b) { b.Lathe(Mat::Bronze, {}, {{5.4f, -0.4f}, {5.6f, 0.5f}, {4.6f, 1.0f}, {4.2f, 0.7f}}, 20); });
	Winding bk; bk.path = Level(151.f, 112.f, 14); bk.over = OverTorso; bk.a0 = 130.f; bk.a1 = 230.f; bk.cols = 20; bk.rows = 12; bk.lift = 1.0f; bk.ends = [](float a, float& u0, float& u1) { u0 = 0.02f + 0.12f * std::fabs(a - 180.f) / 50.f; u1 = 1.f - 0.5f * std::fabs(a - 180.f) / 50.f; }; t.Wind("river_glass", bk);
	Strap(t, At("fit_hide", 1), At("fit_bronze", 1), breast, 0.66f, 0.f, 0.66f, 1.f, 2.2f, 0.5f); for (const float h : {0.1f, 0.9f}) { t.Trim(At("fit_bronze", 2), breast, 0.02f, h, 0.95f, h, 0.45f, 20); } t.Studs(At("fit_bronze", 2), breast, 0.12f, 0.12f, 0.12f, 0.88f, 7, 0.9f);
	t.Solid(At("fit_light", 3), {{}, breast.At(0.34f, 0.5f) + Vec3(0.4f, 0.f, 0.f)}, breast.Hang(0.34f, 0.5f), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.3f, 3.f, 3.f}, 14, 8); }); for (const float e : {-1.f, 1.f}) { for (int i = 0; i < 2; ++i) { Frond q = Drop(17.f - 4.f * static_cast<float>(i), 6.f); q.at = {-1.f - 4.f * static_cast<float>(i), e * 20.f, 156.f}; q.along = {-0.5f, e * 0.55f, 0.85f}; q.out = {0.5f, e * 0.4f, 0.6f}; q.pull = Blend(Bone(1), Bone(e < 0.f ? 17 : 18), 0.6f); t.Grow(At("river_glass", 3), q); } }
}
void RiverArms(Tailor& t, int s)
{
	const Shell b = Bracer(t, s, "river_mail", 0.24f, 1.02f, 0.5f); t.Trim("river_reed", b, 0.96f, 0.f, 0.96f, 1.f, 0.65f);
	for (int i = 0; i < 3; ++i) { Winding w; const float u = 0.26f + 0.22f * static_cast<float>(i); w.path = ForeRings(t, s, u, u + 0.30f, 6); w.over = OverFore | OverWrist; w.side = s; w.a0 = -74.f; w.a1 = 74.f; w.cols = 14; w.rows = 6; w.lift = 1.5f; w.thick = 0.7f; w.follow = OverFore; w.shape = [](float v, float, float r) { return r + 1.5f * (1.f - v) * (1.f - v); }; w.ends = [](float a, float& u0, float& u1) { u0 = 0.28f * std::pow(std::fabs(a) / 74.f, 2.f); u1 = 1.f - 0.4f * std::pow(std::fabs(a) / 74.f, 2.f); }; const Shell k = t.Wind("river_glass", w); t.Trim(At("fit_bronze", 2), k, 0.f, 0.f, 0.f, 1.f, 0.35f); }
	// A drop that stands off the elbow.
	const Vec3 go = Norm(LimbOf(*t.on.ren, s).elbow - LimbOf(*t.on.ren, s).wrist); Frond q = Drop(15.f, 6.5f); q.at = b.At(0.26f, 0.5f) + b.Out(0.26f, 0.5f) * 1.2f; q.along = Norm(go + b.Out(0.26f, 0.5f) * 0.45f); q.out = b.Out(0.26f, 0.5f); q.pull = b.Hang(0.3f, 0.5f); t.Grow("river_glass", q);
	Strap(t, At("fit_hide", 1), At("fit_bronze", 1), b, 0.86f, 0.f, 0.86f, 1.f, 1.8f, 0.72f); t.Plate(At("fit_bronze", 3), b, 0.86f, 0.5f, {0.9f, 2.2f, 2.2f}, 1.2f, 45.f); t.Plate(At("fit_light", 3), b, 0.86f, 0.5f, {1.0f, 0.9f, 0.9f}, 1.5f, 45.f);
}
void RiverFeet(Tailor& t)
{
	t.Tuck("river_cloth", Slim); Boots(t, "river_cloth", "rubber", 0.15f, "river_reed");
	for (const int s : {-1, 1})
	{
		Greave(t, s, "river_mail", 0.16f, 0.90f, -180.f, 180.f, 0.3f); const Shell g = Greave(t, s, "river_glass", 0.10f, 0.84f, -72.f, 72.f, 1.2f, [](float u, float a, float r) { return r + 1.5f * std::exp(-a * a / 260.f) + 1.0f * (1.f - u) * (1.f - u); }, 0.8f); t.Trim("fit_bronze", g, 0.99f, 0.f, 0.99f, 1.f, 0.5f);
		const Shell k = Knee(t, s, "river_glass", 8.f, 60.f, 1.6f, 2.6f); Frond q = Drop(14.f, 6.5f); q.at = k.At(0.9f, 0.5f) + Vec3(-1.f, 0.f, 14.f); q.along = {0.25f, 0.f, 1.f}; q.out = {1.f, 0.f, 0.f}; q.pull = k.Hang(0.5f, 0.5f); t.Grow("river_glass", q);
		Strap(t, At("fit_hide", 1), At("fit_bronze", 1), g, 0.55f, 0.f, 0.55f, 1.f, 2.2f, 0.5f); t.Trim(At("fit_bronze", 2), g, 0.02f, 0.5f, 0.98f, 0.5f, 0.5f); t.Trim(At("fit_bronze", 2), k, 0.04f, 0.04f, 0.04f, 0.96f, 0.45f); for (const float h : {0.12f, 0.88f}) { Frond d = Drop(13.f, 5.f); d.at = g.At(0.3f, h); d.along = {-0.55f, g.Out(0.3f, h).y * 0.7f, 0.5f}; d.out = g.Out(0.3f, h); d.pull = g.Hang(0.3f, h); t.Grow(At("river_glass", 3), d); } t.Solid(At("fit_light", 3), {{}, k.At(0.5f, 0.5f)}, k.Hang(0.5f, 0.5f), [](Builder& b) { b.Ball(Mat::Bronze, {}, {0.9f, 1.5f, 1.5f}, 10, 6); });
	}
}

// --- Thorncoat: strips of bark, red leaves, bramble, and the names that were hung in the trees -------------------------
void Thorn(Tailor& t, const std::string& cloth, const Vec3& at, const Vec3& way, float length, float thick, const Pull& p) { const Vec3 d = Norm(way); t.Horn(cloth, {at - d * 0.6f, at + d * (length * 0.5f) + Vec3(0.f, 0.f, -0.04f * length), at + d * length + Vec3(0.f, 0.f, 0.10f * length)}, thick, 0.08f, p, 7); }
void ThornHead(Tailor& t)
{
	t.Copy(Under::Hair, "hair", 0.f); Rng rng(41u);
	const auto ring = [&t](float turn, float lift, float wave) { std::vector<Vec3> p; for (int i = 0; i <= 44; ++i) { const float a = 2.f * kPi * static_cast<float>(i) / 44.f; const Vec3 d{std::cos(a), std::sin(a), 0.f}; const float r = t.on.Reach({5.f, 0.f, 180.f}, d, OverSkull) * 0.86f + 1.7f + lift + wave * std::sin(a * 5.f + turn); p.push_back(Vec3(5.f, 0.f, 180.5f) + d * r + Vec3(0.f, 0.f, 1.6f * std::cos(a * 5.f + turn) + (std::cos(a) > 0.f ? -0.8f : 0.6f))); } return p; };
	for (int i = 0; i < 3; ++i) { t.Horn("thorn_bark", ring(2.1f * static_cast<float>(i), 1.0f + 0.3f * static_cast<float>(i), 0.9f), 1.15f, 1.15f, HeadBone(), 8); }
	for (int i = 0; i < 15; ++i) { const float a = 2.f * kPi * (static_cast<float>(i) + 0.5f) / 15.f; const Vec3 d{std::cos(a), std::sin(a), 0.f}; const float r = t.on.Reach({5.f, 0.f, 180.f}, d, OverSkull) * 0.86f + 3.2f; Thorn(t, "thorn_bark", Vec3(5.f, 0.f, 181.5f) + d * r, d * 0.55f + Vec3(0.f, 0.f, 1.f), i % 3 == 1 ? 19.f : 11.f + 3.f * std::sin(static_cast<float>(i) * 2.f), 1.35f, HeadBone()); }
	for (int i = 0; i < 12; ++i) { const float a = 2.f * kPi * static_cast<float>(i) / 12.f + 0.3f; const Vec3 d{std::cos(a), std::sin(a), 0.f}; const float r = t.on.Reach({5.f, 0.f, 180.f}, d, OverSkull) * 0.86f + 3.6f; t.Grow("thorn_leaf", {Vec3(5.f, 0.f, 180.f) + d * r, d + Vec3(0.f, 0.f, rng.R(-0.9f, 0.5f)), Vec3(0.f, 0.f, 1.f) + d * 0.5f, 6.5f, 4.6f, 30.f, 0.18f, 0.4f, 0.f, 5, HeadBone(), 215}); }
	for (const float e : {-1.f, 1.f}) { t.Grow("thorn_paper", {{0.f, e * 11.6f, 178.f}, {-0.08f, e * 0.12f, -1.f}, {0.f, e, 0.f}, 13.f, 3.4f, 4.f, 0.01f, 0.5f, 1.f, 5, HeadBone(), 225}); }
	t.Studs(At("fit_bronze", 1), [&] { Tailor ghost(t.on, t.lod); Tailor::Cap c; c.over = OverSkull; c.l0 = 30.f; c.l1 = 42.f; c.rows = 4; c.lift = 3.6f; return ghost.Dome("x", c); }(), 0.5f, 0.f, 0.5f, 0.96f, 14, 1.1f);
	for (int i = 0; i < 7; ++i) { const float a = (-54.f + 18.f * static_cast<float>(i)) * kDeg; const Vec3 d{std::cos(a), std::sin(a), 0.f}; Thorn(t, At("fit_bronze", 2), Vec3(5.f, 0.f, 183.f) + d * 13.6f, d * 0.35f + Vec3(0.f, 0.f, 1.f), 13.f, 0.9f, HeadBone()); } t.Solid(At("fit_light", 3), {{}, {19.6f, 0.f, 182.f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.2f, 1.9f, 2.4f}, 10, 8); }); for (const float e : {-1.f, 1.f}) { t.Lamp(At("fit_bronze", 3), At("fit_light", 3), {-3.f, e * 13.6f, 180.f}, 3.f, HeadBone()); }
}
void ThornChest(Tailor& t)
{
	Jacket(t, "thorn_cloth", "thorn_bark"); Sash(t, "thorn_bark", "fit_hide", 0.35f, false); Rng rng(7u);
	const Shell body = Cuirass(t, "thorn_cloth", 151.f, 108.f, 134.f, 0.8f, [](float u, float a, float r) { return r + 0.5f * std::cos(a * kDeg * 20.f) * (0.4f + 0.6f * u); }, 0.6f); Rows(t, "thorn_bark", body, 0.03f, 0.70f, 3, 0.f, 1.f, 20, {{}, {}, {}, 17.f, 6.0f, -2.f, 0.16f, 0.3f, 0.2f, 6, {}, 200}, 6.f);
	// Strips of bark to the knee, no two of one length, over a dark red lining.
	for (const int s : {-1, 1})
	{
		const Shell in = Skirt(t, s, "thorn_cloth", 107.f, [](float a) { return 56.f - 8.f * Smooth(60.f, 170.f, a); }, 14.f, 179.f, 0.8f, 5.f, 8, 1.0f);
		for (int i = 0; i < 13; ++i) { const float h = (static_cast<float>(i) + 0.5f) / 13.f; const Vec3 o = in.At(0.10f, h); Frond f{o + in.Out(0.1f, h) * 0.6f, in.At(0.85f, h) + in.Out(0.85f, h) * 1.3f - o, in.Out(0.3f, h), 0.f, 8.0f, 0.f, 0.14f, 0.3f, 0.15f, 10, {}, static_cast<uint8_t>(i % 2 ? 175 : 215)}; f.length = Dist(in.At(0.95f, h), o) * (0.98f + 0.14f * rng.R(-1.f, 1.f)); const int level = t.lod; (void)level; const size_t first = t.Sheet("thorn_bark").pos.size(); t.Grow("thorn_bark", f); SkinSheet& q = t.Sheet("thorn_bark"); for (size_t k = first; k < q.pos.size(); ++k) { const float v = 0.10f + 0.85f * Clamp01(static_cast<float>((k - first) / 3) / static_cast<float>(std::max<size_t>(1, (q.pos.size() - first) / 3 - 1))); q.pull[k] = in.Hang(v, h); const Vec3 on = in.At(v, h) + in.Out(v, h) * 0.9f; if (Dot(q.pos[k] - on, in.Out(v, h)) < 0.f) { q.pos[k] = q.pos[k] + in.Out(v, h) * -Dot(q.pos[k] - on, in.Out(v, h)); } } }
		const Shell cap = Spaulder(t, s, "thorn_bark", 11.6f, -14.f, {}, [](float l, float a, float r) { return r + 0.7f * std::cos(a * kDeg * 9.f) * std::cos(l * kDeg) + 2.4f * Smooth(10.f, -14.f, l); });
		for (int i = 0; i < 7; ++i) { const float h = 0.06f + 0.16f * static_cast<float>(i % 4) + 0.3f * static_cast<float>(i / 4), v = i < 4 ? 0.35f : 0.72f; Thorn(t, "thorn_bark", cap.At(v, h), cap.Out(v, h) + Vec3(-0.1f, 0.f, 0.45f), i < 4 ? 11.f : 14.f, 1.5f, cap.Hang(v, h)); } const float e = static_cast<float>(s); for (const float x : {7.f, 0.f, -6.f}) { Thorn(t, "thorn_bark", {x, e * 12.5f, 155.f - 0.2f * std::fabs(x)}, {x * 0.06f, e * 0.75f, 1.f}, 15.f - std::fabs(x) * 0.4f, 1.5f, Bone(1)); }
		for (int i = 0; i < 6; ++i) { const float h = 0.05f + 0.16f * static_cast<float>(i); t.Grow("thorn_leaf", {cap.At(0.12f, h), cap.Out(0.12f, h) + Vec3(0.f, 0.f, -0.8f), cap.Out(0.12f, h), 8.f, 5.4f, 20.f, 0.18f, 0.4f, 0.f, 5, cap.Hang(0.12f, h), 215}); }
	}
	for (int i = 0; i < 2; ++i) { const float f = static_cast<float>(i); t.Trim("thorn_bark", body, 0.12f + 0.2f * f, 0.f, 0.80f - 0.1f * f, 1.f, 1.0f, 56, 1.4f); } for (int i = 0; i < 9; ++i) { const float h = 0.06f + 0.11f * static_cast<float>(i), v = 0.12f + 0.68f * h; Thorn(t, "thorn_bark", body.At(v, h) + body.Out(v, h) * 1.8f, body.Out(v, h) + Vec3(0.f, 0.f, 0.5f), 5.5f, 0.9f, body.Hang(v, h)); }
	for (int i = 0; i < 4; ++i) { const float y = -14.f + 9.f * static_cast<float>(i) + (i > 1 ? 2.f : 0.f); t.Grow("thorn_paper", {{17.f - 0.02f * y * y, y, 103.f}, {0.14f, 0.f, -1.f}, {1.f, 0.f, 0.f}, 15.f, 4.2f, 2.f, 0.01f, 0.5f, 1.f, 5, Blend(Bone(0), Bone(y < 0.f ? 9 : 12), 0.3f), 225}); }
	Strap(t, At("fit_hide", 1), At("fit_bronze", 1), body, 0.10f, 0.40f, 0.95f, 0.62f, 3.f, 0.7f); t.Studs(At("fit_bronze", 1), body, 0.03f, 0.f, 0.03f, 1.f, 22, 0.9f); t.Trim(At("fit_bronze", 2), body, 0.015f, 0.f, 0.015f, 1.f, 0.6f); for (const int s : {-1, 1}) { const float e = static_cast<float>(s); for (int i = 0; i < 3; ++i) { Thorn(t, At("fit_bronze", 2), {4.f - 5.f * static_cast<float>(i), e * 22.f, 155.f}, {0.f, e * 0.9f, 0.8f}, 12.f, 1.1f, Bone(s < 0 ? 17 : 18)); } t.Lamp(At("fit_bronze", 3), At("fit_light", 3), {-2.f, e * 23.f, 100.f}, 5.4f, Bone(0)); } for (int i = 0; i < 5; ++i) { const float z = 116.f + 8.5f * static_cast<float>(i); Thorn(t, At("fit_bronze", 3), {-8.5f - 0.05f * (z - 116.f), 0.f, z}, {-1.f, 0.f, 0.5f}, 10.f, 1.3f, Bone(i == 0 ? 15 : 1)); }
}
void ThornArms(Tailor& t, int s)
{
	const Shell b = Bracer(t, s, "thorn_cloth", 0.24f, 1.02f, 0.5f); Rows(t, "thorn_bark", b, 0.10f, 0.50f, 2, 0.f, 1.f, 8, {{}, {}, {}, 12.5f, 5.2f, -4.f, 0.18f, 0.35f, 0.25f, 6, {}, 200}, 7.f);
	for (int i = 0; i < 4; ++i) { const float v = 0.10f + 0.20f * static_cast<float>(i); t.Trim("thorn_bark", b, v, 0.f, v + 0.20f, 1.f, 0.65f, 30, 1.0f); } for (int i = 0; i < 7; ++i) { const float v = 0.12f + 0.12f * static_cast<float>(i), h = 0.40f + 0.20f * static_cast<float>(i % 2); Thorn(t, "thorn_bark", b.At(v, h) + b.Out(v, h) * 1.2f, b.Out(v, h) + Norm(b.At(0.f, h) - b.At(1.f, h)) * 0.6f, 8.5f - 0.5f * static_cast<float>(i), 1.1f, b.Hang(v, h)); }
	for (int i = 0; i < 4; ++i) { const float h = 0.15f + 0.23f * static_cast<float>(i); t.Grow("thorn_leaf", {b.At(0.16f, h), b.Out(0.16f, h) + Vec3(0.f, 0.f, -0.5f), b.Out(0.16f, h) + Vec3(0.f, 0.f, 0.6f), 6.5f, 4.4f, 20.f, 0.18f, 0.4f, 0.f, 5, b.Hang(0.16f, h), 215}); }
	t.Trim(At("fit_bronze", 1), b, 0.95f, 0.f, 0.95f, 1.f, 0.6f); t.Trim(At("fit_bronze", 2), b, 0.62f, 0.f, 0.62f, 1.f, 0.5f, 30, 1.0f); t.Trim(At("fit_bronze", 2), b, 0.30f, 0.f, 0.30f, 1.f, 0.5f, 30, 1.0f); t.Plate(At("fit_bronze", 3), b, 0.46f, 0.5f, {0.8f, 1.9f, 3.6f}, 1.4f); t.Plate(At("fit_light", 3), b, 0.46f, 0.5f, {0.9f, 0.6f, 2.f}, 1.7f);
}
void ThornFeet(Tailor& t)
{
	t.Tuck("thorn_cloth", Slim); Boots(t, "thorn_bark", "thorn_bark", 0.3f);
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s); const Shell g = Greave(t, s, "thorn_cloth", 0.14f, 0.92f, -180.f, 180.f, 0.3f); Rows(t, "thorn_bark", g, 0.02f, 0.40f, 2, 0.f, 1.f, 10, {{}, {}, {}, 19.f, 6.2f, -2.f, 0.18f, 0.3f, 0.25f, 6, {}, 200}, 5.f);
		for (int i = 0; i < 3; ++i) { const float v = 0.14f + 0.25f * static_cast<float>(i); t.Trim("thorn_bark", g, v, 0.f, v + 0.25f, 1.f, 0.75f, 30, 1.5f); } for (int i = 0; i < 5; ++i) { const float v = 0.12f + 0.16f * static_cast<float>(i), h = i % 2 ? 0.06f : 0.86f; Thorn(t, "thorn_bark", g.At(v, h) + g.Out(v, h) * 1.6f, g.Out(v, h) + Vec3(-0.1f, 0.f, 0.6f), 8.f, 1.2f, g.Hang(v, h)); }
		// Roots for toes.
		const Limb3 l = LimbOf(*t.on.ren, s); for (const float y : {-3.6f, 0.f, 3.6f}) { const Vec3 o{l.ankle.x + 15.5f - 0.25f * std::fabs(y), l.ankle.y + e * 1.3f + y, 5.2f}; t.Horn("thorn_bark", {o, o + Vec3(4.5f, y * 0.25f, 0.2f), o + Vec3(8.f, y * 0.45f, -3.6f)}, 2.1f, 0.5f, Bone(s < 0 ? 11 : 14), 8); }
		t.Studs(At("fit_bronze", 1), g, 0.05f, 0.f, 0.05f, 0.94f, 10, 0.9f); const Shell k = Knee(t, s, At("thorn_bark", 2), 7.f, 60.f, 1.6f); for (const float h : {0.3f, 0.5f, 0.7f}) { Thorn(t, At("fit_bronze", 2), k.At(0.35f, h), k.Out(0.35f, h) + Vec3(0.f, 0.f, 0.7f), 8.f, 1.1f, k.Hang(0.5f, h)); } t.Trim(At("fit_bronze", 3), g, 0.95f, 0.f, 0.95f, 1.f, 0.8f); t.Solid(At("fit_light", 3), {{}, g.At(0.16f, 0.5f) + Vec3(1.8f, 0.f, 0.f)}, g.Hang(0.16f, 0.5f), [](Builder& b) { b.Ball(Mat::Bronze, {}, {0.9f, 1.4f, 2.f}, 10, 6); });
	}
}
} // namespace

void SewMedium(Tailor& t, ArmorSet s, GearSlot g)
{
	struct Hand { void (*head)(Tailor&); void (*chest)(Tailor&); void (*arm)(Tailor&, int); void (*feet)(Tailor&); };
	const Hand h = s == ArmorSet::ReefGuard ? Hand{ReefHead, ReefChest, ReefArms, ReefFeet} : s == ArmorSet::Snowmantle ? Hand{SnowHead, SnowChest, SnowArms, SnowFeet} : s == ArmorSet::Riverglass ? Hand{RiverHead, RiverChest, RiverArms, RiverFeet} : Hand{ThornHead, ThornChest, ThornArms, ThornFeet};
	switch (g) { case GearSlot::Head: h.head(t); break; case GearSlot::Chest: h.chest(t); break; case GearSlot::Bracers: h.arm(t, -1); h.arm(t, 1); break; default: h.feet(t); break; }
}
} // namespace ab
