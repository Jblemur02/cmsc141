// The four light sets, in cloth and leather: Night Heron, Mossweave, High Silk, Dunehide, and the Crossing Robes.
#include "ArmorKit.h"

namespace ab
{
namespace
{
Pull HeadBone() { return Bone(2); }

// --- Night Heron: ink cloth, rows of slate feathers, two pale plumes and a tail that ends in points ------------------
void HeronHead(Tailor& t)
{
	t.Copy(Under::Hair, "hair", 0.f);
	const auto beak = [](float l, float a, float r) { const float q = std::fabs(Wrap180(a)) / 30.f, k = std::fabs(l - 40.f) / 32.f; return r + (k < 1.f ? 6.5f * std::exp(-q * q) * (1.f - k * k) : 0.f); };
	const Shell hood = Hood(t, "heron_ink", 1.1f, 66.f, 44.f, beak);
	const Shell lie = Cowl(t, "heron_ink", 168.f, 153.f, 52.f, 1.0f, 2.6f);
	Rows(t, "heron_slate", lie, 0.15f, 0.72f, 3, 0.02f, 0.98f, 22, {{}, {}, {}, 7.5f, 4.2f, 8.f, 0.10f, 0.5f, 0.25f, 5, {}, 200}, 9.f);
	// The two long plumes of the bird, swept back from the brow.
	for (const int s : {-1, 1}) { for (int i = 0; i < 2; ++i) { const float f = static_cast<float>(i); const Vec3 root = hood.At(0.70f + 0.07f * f, s < 0 ? 0.74f : 0.26f); t.Grow("heron_pale", {root + hood.Out(0.70f + 0.07f * f, s < 0 ? 0.74f : 0.26f) * 0.4f, {-0.94f, static_cast<float>(s) * (0.20f - 0.1f * f), 0.30f + 0.16f * f}, {0.f, static_cast<float>(s) * 0.5f, 1.f}, 34.f - 8.f * f, 3.0f, 58.f, 0.12f, 0.3f, 0.f, 10, HeadBone(), 220}); } }
	t.Trim(At("fit_bronze", 1), hood, 0.05f, 0.004f, Brow(44.f), 0.004f, 0.42f); t.Trim(At("fit_bronze", 1), hood, 0.05f, 0.996f, Brow(44.f), 0.996f, 0.42f);
	for (const float h : {0.16f, 0.84f}) { t.Solid(At("fit_bronze", 2), {{}, hood.At(0.40f, h)}, HeadBone(), [&](Builder& b) { b.Ball(Mat::Bronze, {}, {2.2f, 1.1f, 2.2f}, 12, 8); }); for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); t.Grow(At("heron_slate", 2), {hood.At(0.40f, h) + hood.Out(0.4f, h) * 0.6f, Vec3(-1.f, h < 0.5f ? 0.1f : -0.1f, 0.5f - 0.5f * f), hood.Out(0.4f, h), 11.f - 2.f * f, 3.f, 10.f, 0.15f, 0.4f, 0.f, 6, HeadBone(), 210}); } }
	for (const float h : {0.16f, 0.84f}) { const Vec3 o = hood.Out(0.4f, h); t.Solid(At("fit_light", 3), {{}, hood.At(0.40f, h) + o * 1.0f}, HeadBone(), [&](Builder& b) { b.Ball(Mat::Bronze, {}, {1.2f, 0.9f, 1.2f}, 10, 6); }); }
	t.Trim(At("fit_bronze", 3), hood, 0.62f, 0.5f, 1.f, 0.5f, 0.55f, 20, 0.2f);
}
void HeronChest(Tailor& t)
{
	Jacket(t, "heron_ink", "heron_slate"); Sash(t, "heron_slate", "fit_hide");
	// Feathers over the shoulders, short in front and long behind.
	const auto hem = [](float a) { return Lerp(143.f, 131.f, Smooth(40.f, 170.f, std::fabs(Wrap180(a)))); };
	const Shell cape = Mantle(t, "heron_ink", 157.f, hem, 16.f, 344.f, 0.7f, 1.0f);
	Rows(t, "heron_slate", cape, 0.22f, 0.94f, 4, 0.f, 1.f, 34, {{}, {}, {}, 9.5f, 5.2f, 6.f, 0.10f, 0.55f, 0.2f, 6, {}, 195}, 7.f, [](Frond& f, int row, float) { f.shade = static_cast<uint8_t>(row % 2 ? 165 : 210); });
	Rows(t, "heron_plume", cape, 0.99f, 0.99f, 1, 0.f, 1.f, 30, {{}, {}, {}, 12.f, 4.4f, 4.f, 0.12f, 0.5f, 0.f, 6, {}, 220}, 5.f);
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s);
		// Short at the side, and behind the two points of a tail.
		const Shell tail = Skirt(t, s, "heron_ink", 106.f, [](float a) { return a < 110.f ? Lerp(90.f, 80.f, Smooth(40.f, 110.f, a)) : Lerp(80.f, 36.f, Smooth(110.f, 168.f, a)); }, 34.f, 177.f, 1.0f, 3.0f, 7, 1.2f);
		for (int i = 0; i < 9; ++i) { const float h = 0.60f + 0.043f * static_cast<float>(i); Frond f{tail.At(0.80f, h) + tail.Out(0.8f, h) * 0.5f, {-0.12f, e * 0.05f, -1.f}, tail.Out(0.8f, h), 19.f, 4.8f, -6.f, 0.10f, 0.5f, 0.f, 7, tail.Hang(0.95f, h), 205}; t.Grow("heron_slate", f); }
		t.Trim(At("fit_bronze", 2), tail, 0.985f, 0.02f, 0.985f, 0.98f, 0.35f);
	}
	// A strap across the breast, and what a smith adds.
	Winding w; w.path = Level(146.f, 110.f, 12); w.over = OverTorso; w.a0 = -46.f; w.a1 = 46.f; w.cols = 18; w.rows = 12; w.lift = 0.25f; w.thick = 0.f; w.shade = 190; const Shell front = t.Wind("heron_ink", w);
	Strap(t, "fit_hide", "fit_bronze", front, 0.02f, 0.10f, 0.98f, 0.86f, 3.2f, 0.45f);
	Strap(t, At("fit_hide", 1), At("fit_bronze", 1), front, 0.30f, 0.02f, 0.30f, 0.98f, 2.4f, 0.5f); t.Studs(At("fit_bronze", 1), cape, 0.05f, 0.04f, 0.05f, 0.96f, 22, 0.7f);
	t.Solid(At("fit_bronze", 3), {{}, {16.6f, 0.f, 147.f}}, Bone(1), [](Builder& b) { b.Lathe(Mat::Bronze, {}, {{3.2f, -0.5f}, {3.2f, 0.5f}, {1.8f, 1.1f}, {0.f, 1.2f}}, 16); });
	for (const float e : {-1.f, 1.f}) { t.Grow(At("fit_bronze", 3), {{16.8f, e * 2.f, 147.f}, {0.1f, e, 0.45f}, {1.f, 0.f, 0.f}, 11.f, 4.f, 20.f, 0.2f, 0.4f, 0.f, 6, Bone(1), 220}); }
	t.Lamp(At("fit_bronze", 3), At("fit_light", 3), {2.f, 21.5f, 100.f}, 5.5f, Bone(0));
}
void HeronArms(Tailor& t, int s)
{
	const Shell b = Bracer(t, s, "heron_ink", 0.24f, 1.02f, 0.5f, [](float u, float, float r) { return r + 0.35f * std::fabs(std::sin(u * 21.f)); });
	// Three stiff feathers stand back from the outside of the arm like the edge of a wing.
	const Vec3 go = Norm(LimbOf(*t.on.ren, s).elbow - LimbOf(*t.on.ren, s).wrist);
	for (int i = 0; i < 5; ++i) { const float v = 0.82f - 0.13f * static_cast<float>(i), h = 0.46f; const Vec3 out = b.Out(v, h); t.Grow("heron_slate", {b.At(v, h), Norm(go + out * 0.42f), Cross(go, out), 13.f + 1.2f * static_cast<float>(i), 4.6f, 0.f, 0.08f, 0.45f, 0.f, 6, b.Hang(v, h), 210}); }
	Winding w; w.path = ForeRings(t, s, 0.40f, 0.90f); w.over = OverFore | OverWrist; w.side = s; w.a0 = -62.f; w.a1 = 62.f; w.cols = 14; w.rows = 10; w.lift = 1.15f; w.follow = OverFore; w.shade = 190; const Shell hard = t.Wind("fit_hide", w);
	Strap(t, "fit_hide", "fit_bronze", b, 0.30f, 0.02f, 0.30f, 0.98f, 1.8f, 0.34f); Strap(t, At("fit_hide", 1), At("fit_bronze", 1), b, 0.88f, 0.02f, 0.88f, 0.98f, 1.8f, 0.34f);
	t.Trim(At("fit_bronze", 2), hard, 0.02f, 0.f, 0.02f, 1.f, 0.3f); t.Trim(At("fit_bronze", 2), hard, 0.98f, 0.f, 0.98f, 1.f, 0.3f);
	t.Plate(At("fit_bronze", 3), hard, 0.5f, 0.5f, {0.5f, 1.5f, 3.6f}, 0.4f); t.Plate(At("fit_light", 3), hard, 0.5f, 0.5f, {0.6f, 0.5f, 2.2f}, 0.7f);
}
void HeronFeet(Tailor& t)
{
	t.Tuck("heron_slate", Taper); Boots(t, "heron_ink", "rubber", 0.15f);
	for (const int s : {-1, 1})
	{
		const Shell g = Greave(t, s, "heron_ink", 0.14f, 0.90f, -180.f, 180.f, 0.2f, [](float u, float, float r) { return r + 0.5f * std::fabs(std::sin(u * 19.f)) + (u < 0.1f ? 0.5f : 0.f); });
		for (int i = 0; i < 4; ++i) { const float v = 0.30f + 0.14f * static_cast<float>(i); t.Grow("heron_slate", {g.At(v, 0.985f), {-0.55f, static_cast<float>(s) * 0.05f, 0.84f}, {0.f, static_cast<float>(s), 0.f}, 11.f, 4.2f, 0.f, 0.08f, 0.45f, 0.f, 6, g.Hang(v, 0.98f), 210}); }
		Strap(t, "fit_hide", "fit_bronze", g, 0.12f, 0.f, 0.12f, 1.f, 2.2f, 0.72f); Strap(t, At("fit_hide", 1), At("fit_bronze", 1), g, 0.62f, 0.f, 0.62f, 1.f, 2.2f, 0.72f);
		const Shell k = Knee(t, s, At("fit_hide", 2), 6.5f, 62.f, 1.2f); t.Trim(At("fit_bronze", 2), k, 0.05f, 0.05f, 0.05f, 0.95f, 0.35f); t.Plate(At("fit_bronze", 3), g, 0.38f, 0.5f, {0.5f, 2.2f, 6.f}, 0.5f); t.Plate(At("fit_light", 3), g, 0.38f, 0.5f, {0.6f, 0.5f, 3.4f}, 0.8f);
	}
}

// --- Mossweave: woven moss, a coat of leaves, cord and bark ----------------------------------------------------------
void MossHead(Tailor& t)
{
	t.Copy(Under::Hair, "hair", 0.f);
	const Shell hood = Hood(t, "moss_cloth", 1.4f, 62.f, 50.f, [](float l, float a, float r) { return r + 1.1f * std::sin(a * kDeg * 5.f) * std::cos(l * kDeg) + 2.f * std::exp(-std::pow((l - 62.f) / 26.f, 2.f)) * (std::fabs(Wrap180(a)) > 90.f ? 1.f : 0.3f); });
	const auto leaf = [](Frond& f, int row, float h) { const float k = 0.5f + 0.5f * std::sin(h * 91.f + static_cast<float>(row) * 2.1f); f.length *= 0.8f + 0.5f * k; f.bend += 30.f * k; f.shade = static_cast<uint8_t>(150.f + 90.f * k); };
	// Leaves from the crown down. The winding runs upward, so they are put on from the top.
	Rows(t, "moss_leaf", hood, 0.90f, 0.34f, 6, 0.02f, 0.98f, 26, {{}, {}, {}, 8.5f, 5.0f, 12.f, 0.16f, 0.42f, 0.f, 5, {}, 200}, 12.f, [&](Frond& f, int row, float h) { f.along = -f.along + f.out * 0.45f; leaf(f, row, h); });
	const Shell lie = Cowl(t, "moss_cloth", 168.f, 150.f, 40.f, 1.2f, 5.f);
	Rows(t, "moss_leaf", lie, 0.2f, 0.95f, 4, 0.f, 1.f, 26, {{}, {}, {}, 9.5f, 5.8f, 14.f, 0.16f, 0.42f, 0.f, 5, {}, 200}, 12.f, leaf);
	// Twigs that were caught in it, and never taken out.
	for (const float e : {-1.f, 1.f}) { const Vec3 o{1.f, e * 8.f, 189.f}; t.Horn("moss_bark", {o, o + Vec3(-2.f, e * 4.f, 6.f), o + Vec3(-6.f, e * 6.f, 12.f), o + Vec3(-7.f, e * 9.f, 18.f)}, 1.0f, 0.25f, HeadBone(), 7); t.Horn("moss_bark", {o + Vec3(-4.f, e * 5.f, 9.f), o + Vec3(-10.f, e * 7.f, 11.f), o + Vec3(-15.f, e * 8.f, 15.f)}, 0.7f, 0.2f, HeadBone(), 6); t.Grow("moss_pale", {o + Vec3(-7.f, e * 9.f, 17.f), {-0.6f, e * 0.5f, 0.3f}, {0.f, 0.f, 1.f}, 6.f, 3.4f, 40.f, 0.18f, 0.4f, 0.f, 5, HeadBone(), 220}); }
	t.Trim(At("river_reed", 1), hood, 0.05f, 0.006f, Brow(50.f), 0.006f, 0.65f); t.Trim(At("river_reed", 1), hood, 0.05f, 0.994f, Brow(50.f), 0.994f, 0.65f);
	for (const float h : {0.12f, 0.88f}) { const Vec3 o = hood.At(0.5f, h) + hood.Out(0.5f, h) * 2.f; t.Solid(At("fit_bronze", 2), {{}, o}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {2.f, 2.f, 2.f}, 12, 8); }); t.Horn(At("river_reed", 2), {o, o + Vec3(0.f, 0.f, -6.f), o + Vec3(0.f, 0.f, -13.f)}, 0.5f, 0.5f, HeadBone(), 6); t.Solid(At("moss_bark", 2), {{}, o + Vec3(0.f, 0.f, -14.f)}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bark, {}, {1.3f, 1.3f, 2.4f}, 8, 6); }); }
	for (int i = 0; i < 5; ++i) { const float h = 0.30f + 0.10f * static_cast<float>(i); t.Solid(At("fit_light", 3), {{}, hood.At(0.72f, h) + hood.Out(0.72f, h) * 3.2f}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {0.9f, 0.9f, 0.9f}, 8, 6); }); }
}
void MossChest(Tailor& t)
{
	Jacket(t, "moss_cloth", "moss_bark"); Sash(t, "moss_bark", "river_reed");
	// A shawl of leaves that is thrown over one shoulder: to the elbow on his left, hardly over the right.
	const auto hem = [](float a) { const float k = 0.5f - 0.5f * std::sin((a - 12.f) * kDeg); return Lerp(146.f, 118.f, k); };
	const Shell shawl = Mantle(t, "moss_cloth", 157.f, hem, -178.f, 180.f, 0.9f, 2.2f);
	const auto leaf = [](Frond& f, int row, float h) { const float k = 0.5f + 0.5f * std::sin(h * 77.f + static_cast<float>(row) * 2.7f); f.length *= 0.75f + 0.5f * k; f.bend += 26.f * k; f.shade = static_cast<uint8_t>(145.f + 90.f * k); };
	Rows(t, "moss_leaf", shawl, 0.12f, 0.98f, 7, 0.f, 1.f, 44, {{}, {}, {}, 9.f, 5.6f, 8.f, 0.16f, 0.42f, 0.f, 5, {}, 200}, 11.f, leaf);
	for (const int s : {-1, 1})
	{
		const Shell skirt = Skirt(t, s, "moss_cloth", 106.f, [](float a) { return 76.f + 5.f * std::sin(a * 0.11f); }, 10.f, 178.f, 0.9f, 4.f, 6, 1.4f);
		Rows(t, "moss_leaf", skirt, 0.55f, 0.96f, 3, 0.f, 1.f, 20, {{}, {}, {}, 10.f, 6.f, 8.f, 0.16f, 0.42f, 0.f, 5, {}, 200}, 9.f, leaf); t.Trim(At("river_reed", 2), skirt, 0.5f, 0.02f, 0.5f, 0.98f, 0.7f);
	}
	t.Solid("fit_hide", {{}, {3.f, 23.f, 96.f}}, Bone(0), [](Builder& b) { b.Bevel(Mat::Leather, {}, {5.f, 2.6f, 5.5f}, {}, 1.4f); b.Bevel(Mat::Leather, {0.f, 0.8f, 2.6f}, {5.4f, 2.8f, 3.f}, {}, 1.2f); });
	t.Trim(At("river_reed", 1), shawl, 0.06f, 0.f, 0.06f, 1.f, 0.95f); t.Studs(At("fit_bronze", 1), shawl, 0.30f, 0.44f, 0.30f, 0.60f, 4, 1.1f);
	t.Solid(At("fit_bronze", 2), {{}, {15.5f, 9.f, 149.f}}, Bone(1), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.6f, 3.2f, 3.2f}, 14, 8); });
	for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); t.Grow(At("moss_pale", 3), {{16.2f, 9.f, 149.f}, {0.2f, std::sin(f * 2.1f), std::cos(f * 2.1f)}, {1.f, 0.f, 0.f}, 8.f, 4.6f, 14.f, 0.2f, 0.45f, 0.f, 5, Bone(1), 230}); }
	t.Lamp(At("moss_bark", 3), At("fit_light", 3), {1.f, -22.f, 100.f}, 6.f, Bone(0));
}
void MossArms(Tailor& t, int s)
{
	const Shell b = Bracer(t, s, "moss_cloth", 0.24f, 1.03f, 0.6f);
	for (int i = 0; i < 7; ++i) { const float v = 0.14f + 0.12f * static_cast<float>(i); t.Trim("river_reed", b, v, 0.f, v + 0.10f, 1.f, 0.55f, 36); }
	const auto leaf = [](Frond& f, int row, float h) { f.length *= 0.85f + 0.3f * std::sin(h * 33.f + static_cast<float>(row)); };
	Rows(t, "moss_leaf", b, 0.60f, 0.16f, 4, 0.06f, 0.94f, 11, {{}, {}, {}, 7.5f, 4.6f, -6.f, 0.16f, 0.42f, 0.f, 5, {}, 200}, 12.f, [&](Frond& f, int row, float h) { f.along = -f.along + f.out * 0.75f; leaf(f, row, h); });
	t.Studs(At("fit_bronze", 1), b, 0.80f, 0.2f, 0.80f, 0.8f, 6, 0.6f); t.Trim(At("fit_bronze", 2), b, 0.92f, 0.f, 0.92f, 1.f, 0.55f); t.Trim(At("fit_bronze", 2), b, 0.72f, 0.f, 0.72f, 1.f, 0.55f);
	t.Plate(At("moss_bark", 3), b, 0.66f, 0.5f, {0.8f, 2.6f, 5.5f}, 1.0f); t.Plate(At("fit_light", 3), b, 0.66f, 0.5f, {0.9f, 0.5f, 3.f}, 1.3f);
}
void MossFeet(Tailor& t)
{
	t.Tuck("moss_bark", Taper); Boots(t, "moss_cloth", "moss_bark", 0.25f);
	for (const int s : {-1, 1})
	{
		const Shell g = Greave(t, s, "moss_cloth", 0.18f, 0.90f, -180.f, 180.f, 0.4f);
		for (int i = 0; i < 4; ++i) { const float v = 0.18f + 0.18f * static_cast<float>(i); t.Trim("river_reed", g, v, 0.f, v + 0.18f, 1.f, 0.55f, 36); t.Trim("river_reed", g, v + 0.18f, 0.f, v, 1.f, 0.55f, 36); }
		const auto leaf = [](Frond& f, int row, float h) { f.length *= 0.85f + 0.3f * std::sin(h * 41.f + static_cast<float>(row)); f.along = f.along + f.out * 0.5f; };
		Rows(t, "moss_leaf", g, 0.02f, 0.14f, 2, 0.f, 1.f, 15, {{}, {}, {}, 10.f, 5.4f, 26.f, 0.16f, 0.42f, 0.f, 5, {}, 200}, 30.f, leaf);
		t.Plate("moss_bark", g, 0.55f, 0.5f, {0.9f, 3.2f, 10.f}, 0.9f);
		t.Studs(At("fit_bronze", 1), g, 0.24f, 0.5f, 0.86f, 0.5f, 5, 0.7f); const Shell k = Knee(t, s, At("moss_bark", 2), 7.f, 62.f, 1.4f); t.Trim(At("river_reed", 2), k, 0.08f, 0.04f, 0.08f, 0.96f, 0.5f); t.Trim(At("fit_bronze", 3), g, 0.96f, 0.f, 0.96f, 1.f, 0.7f); t.Solid(At("fit_light", 3), {{}, k.At(0.5f, 0.5f) + Vec3(0.6f, 0.f, 0.f)}, k.Hang(0.5f, 0.5f), [](Builder& b) { b.Ball(Mat::Bronze, {}, {0.9f, 1.6f, 1.6f}, 10, 6); });
	}
}

// --- High Silk: cream and dusk, a comb like a moon, sleeves as wide as sails -----------------------------------------
void SilkHead(Tailor& t)
{
	t.Copy(Under::Hair, "hair", 0.f);
	// A band round the brow, and the comb behind it.
	Tailor::Cap c; c.over = OverSkull | OverHair; c.l0 = 16.f; c.l1 = 32.f; c.rows = 5; c.lift = 0.3f; c.thick = 0.4f; c.span = [](float, float& a0, float& a1) { a0 = -104.f; a1 = 104.f; }; const Shell band = t.Dome("silk_gold", c);
	const auto moon = [&](const std::string& cloth, float r0, float r1, float x, float from, float to)
	{
		for (int i = 0; i < 2; ++i) { Winding w; w.path = Rings({x, 0.f, 183.f}, {x - 1.3f, 0.f, 183.f}, {0.f, 0.f, 1.f}, {0.f, 1.f, 0.f}, 0.f, 1.f, 2); w.a0 = from; w.a1 = to; w.cols = 40; w.rows = 3; w.thick = 0.f; w.bone = 2; w.shape = [=](float u, float a, float) { const float k = std::sqrt(std::max(0.f, 1.f - std::pow(std::fabs(a) / to, 2.f))); return i ? r0 + (u - 0.5f) * 0.6f : Lerp(r0, r1, k) + (u - 0.5f) * 0.6f; }; t.Wind(cloth, w); }
		Winding f; f.path = Rings({x, 0.f, 183.f}, {x - 1.2f, 0.f, 183.f}, {0.f, 0.f, 1.f}, {0.f, 1.f, 0.f}, 0.f, 1.f, 2); f.a0 = from; f.a1 = to; f.cols = 40; f.rows = 5; f.thick = 0.f; f.bone = 2; f.shape = [=](float u, float a, float) { const float k = std::sqrt(std::max(0.f, 1.f - std::pow(std::fabs(a) / to, 2.f))); return Lerp(r0, Lerp(r0, r1, k), u); }; t.Wind(cloth, f);
	};
	moon("silk_gold", 13.5f, 21.5f, -6.f, -74.f, 74.f);
	// The veil falls from the comb to the small of the back, clear of his scarf and of what other coats carry there.
	Winding w; w.path = Level(193.f, 124.f, 24, 2.f); w.over = OverHair | OverSkull | OverScarf | OverTorso; w.a0 = 106.f; w.a1 = 254.f; w.cols = 40; w.rows = 28; w.thick = 0.f; w.follow = OverTorso | OverScarf; w.base = 10.f;
	w.shape = [](float u, float a, float r) { const float z = 193.f - 69.f * u, top = std::sqrt(std::max(0.02f, 1.f - std::pow(Clamp01((z - 176.f) / 17.2f), 2.f))); return (std::clamp(r, 12.5f, 22.f) + 1.4f + 4.4f * Smooth(0.20f, 0.44f, u) + 3.4f * u * u) * top + (0.2f + 1.3f * u) * std::cos(a * kDeg * 9.f); }; w.hang = [](const Vec3& p, const Pull& own) { return Blend(Blend(own, Bone(1), 0.6f), Bone(2), Smooth(148.f, 170.f, p.z)); };
	const Shell veil = t.Wind("silk_cream", w); t.Trim("silk_dusk", veil, 0.995f, 0.f, 0.995f, 1.f, 0.5f);
	for (const float e : {-1.f, 1.f}) { const Vec3 o{2.f, e * 12.5f, 178.f}; t.Horn("silk_gold", {o + Vec3(-4.f, e * 9.f, 2.f), o, o + Vec3(2.f, -e * 3.f, -0.5f)}, 0.45f, 0.45f, HeadBone(), 6); t.Horn("silk_dusk", {o + Vec3(-4.f, e * 8.f, 1.4f), o + Vec3(-4.f, e * 8.3f, -6.f), o + Vec3(-4.f, e * 8.f, -14.f)}, 0.45f, 0.9f, HeadBone(), 6); }
	t.Studs(At("prism_edge", 1), band, 0.5f, 0.12f, 0.5f, 0.88f, 7, 1.0f);
	for (int i = -3; i <= 3; ++i) { const float a = static_cast<float>(i) * 17.f * kDeg; t.Grow(At("silk_gold", 2), {{-6.6f, std::sin(a) * 20.5f, 183.f + std::cos(a) * 20.5f}, {0.f, std::sin(a), std::cos(a)}, {1.f, 0.f, 0.f}, 8.f - std::fabs(static_cast<float>(i)), 2.2f, 0.f, 0.2f, 0.3f, 0.f, 4, HeadBone(), 220}); }
	t.Solid(At("fit_light", 3), {{}, {-6.6f, 0.f, 200.f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.f, 2.2f, 2.2f}, 12, 8); }); for (const float e : {-1.f, 1.f}) { t.Lamp(At("silk_gold", 3), At("fit_light", 3), {-2.f, e * 20.5f, 166.f}, 2.6f, HeadBone()); }
}
void SilkChest(Tailor& t)
{
	Jacket(t, "silk_cream", "silk_dusk"); Sash(t, "silk_dusk", "silk_gold", 0.35f, false);
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s);
		// Stiff wings on the shoulders, like the court wears.
		Winding w; w.path = Rings({2.5f, e * 11.f, 153.5f}, {1.5f, e * 37.f, 162.f}, {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, 0.f, 1.f, 10); w.cols = 28; w.rows = 12; w.thick = 0.f;
		w.shape = [](float u, float a, float) { const float wide = Lerp(13.5f, 10.5f, u), high = Lerp(2.2f, 0.7f, u), c = std::cos(a * kDeg) / wide, k = std::sin(a * kDeg) / high; return 1.f / std::sqrt(c * c + k * k); }; w.move = [](float u, float, const Vec3& p) { const float d = (p.x - 2.f) / 12.f; return p + Vec3(-3.f * u, 0.f, 4.f * u * u - 3.2f * d * d); }; w.hang = [s](const Vec3&, const Pull&) { return Blend(Bone(1), Bone(s < 0 ? 17 : 18), 0.72f); };
		const Shell wing = t.Wind("silk_dusk", w); t.Trim("silk_gold", wing, 0.99f, 0.f, 0.99f, 1.f, 0.55f); t.Trim("silk_gold", wing, 0.05f, 0.5f, 0.99f, 0.5f, 0.45f, 16); t.Trim("silk_gold", wing, 0.05f, 1.f, 0.99f, 1.f, 0.45f, 16); t.Trim(At("silk_gold", 2), wing, 0.72f, 0.f, 0.72f, 1.f, 0.4f);
		// The robe, open at the sides, to the middle of the shin.
		const Shell front = Skirt(t, s, "silk_cream", 107.f, [](float a) { return Lerp(38.f, 46.f, a / 70.f); }, 2.f, 66.f, 1.0f, 5.0f, 9, 1.4f), back = Skirt(t, s, "silk_cream", 107.f, [](float a) { return Lerp(46.f, 32.f, (a - 80.f) / 98.f); }, 84.f, 179.f, 1.0f, 6.f, 9, 1.6f);
		for (const Shell* k : {&front, &back}) { t.Trim("silk_dusk", *k, 0.985f, 0.01f, 0.985f, 0.99f, 0.7f); t.Trim(At("silk_gold", 2), *k, 0.90f, 0.01f, 0.90f, 0.99f, 0.35f); }
		// A bow in the small of the back.
		const Vec3 o{-13.5f, e * 1.5f, 106.f}; t.Horn("silk_dusk", {o, o + Vec3(-3.f, e * 7.f, 6.f), o + Vec3(-5.f, e * 15.f, 7.f), o + Vec3(-5.f, e * 18.f, 2.f), o + Vec3(-4.f, e * 13.f, -3.f), o + Vec3(-1.5f, e * 5.f, -2.f), o}, 2.6f, 2.6f, Bone(0), 8);
		for (int i = 0; i < 2; ++i) { const float f = static_cast<float>(i); t.Grow("silk_dusk", {o + Vec3(-3.5f, e * (2.f + 3.f * f), 0.f), {-0.16f, e * (0.10f + 0.10f * f), -1.f}, {-1.f, 0.f, 0.f}, 44.f - 9.f * f, 8.f, 6.f, 0.10f, 0.6f, 0.9f, 10, Blend(Bone(0), Bone(s < 0 ? 23 : 24), 0.5f), 205}); }
	}
	Winding w; w.path = Level(151.f, 110.f, 14); w.over = OverTorso; w.a0 = -60.f; w.a1 = 60.f; w.cols = 26; w.rows = 14; w.lift = 0.5f; w.span = [](float u, float& a0, float& a1) { a0 = Lerp(-10.f, -52.f, 1.f - u); a1 = Lerp(24.f, 52.f, 1.f - u); }; const Shell front = t.Wind("silk_dusk", w);
	t.Trim("silk_gold", front, 0.f, 0.f, 1.f, 0.f, 0.4f); t.Trim("silk_gold", front, 0.f, 1.f, 1.f, 1.f, 0.4f); t.Studs(At("silk_gold", 1), front, 0.2f, 0.5f, 0.9f, 0.5f, 5, 1.0f);
	t.Solid(At("prism_edge", 3), {{}, front.At(0.12f, 0.5f) + Vec3(0.6f, 0.f, 0.f)}, Bone(1), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.4f, 3.f, 3.f}, 14, 8); }); for (const float e : {-1.f, 1.f}) { t.Lamp(At("silk_gold", 3), At("fit_light", 3), {6.f, e * 21.5f, 102.f}, 4.2f, Bone(0)); }
}
void SilkArms(Tailor& t, int s)
{
	const Shell in = Bracer(t, s, "silk_dusk", 0.24f, 1.02f, 0.5f);
	// Narrow at the elbow, and then it falls away from the arm on its lower side.
	Winding w; w.path = ForeRings(t, s, 0.10f, 1.22f, 14); w.over = OverFore | OverWrist | OverSleeve; w.side = s; w.base = 5.f; w.cols = 40; w.rows = 18; w.thick = 0.5f; w.follow = OverFore; const int fore = s < 0 ? 4 : 7;
	w.shape = [](float u, float a, float r) { const float low = std::max(0.f, -std::sin((a + 28.f) * kDeg)); return std::min(r, 10.5f) + 1.1f + 2.2f * u + 21.f * std::pow(u, 1.5f) * low * low * low + 0.5f * u * std::cos(a * kDeg * 8.f); };
	w.hang = [fore](const Vec3&, const Pull& own) { return Blend(own, Bone(fore), 0.7f); };
	const Shell wide = t.Wind("silk_cream", w); t.Trim("silk_dusk", wide, 0.985f, 0.f, 0.985f, 1.f, 0.75f, 64); t.Trim(At("silk_gold", 2), wide, 0.88f, 0.f, 0.88f, 1.f, 0.35f, 64); t.Trim(At("silk_gold", 1), in, 0.96f, 0.f, 0.96f, 1.f, 0.5f);
	t.Trim(At("silk_gold", 1), wide, 0.06f, 0.f, 0.06f, 1.f, 0.55f); t.Solid(At("fit_light", 3), {{}, in.At(0.86f, 0.5f) + in.Out(0.86f, 0.5f) * 0.3f}, in.Hang(0.86f, 0.5f), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.4f, 1.4f, 1.4f}, 10, 6); }); t.Studs(At("silk_gold", 3), wide, 0.5f, 0.35f, 0.9f, 0.35f, 5, 0.9f);
}
void SilkFeet(Tailor& t)
{
	t.Tuck("silk_cream", [](float z) { return Taper(z) * 1.02f; }); Boots(t, "silk_dusk", "silk_gold", 0.1f);
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s); const Shell g = Greave(t, s, "silk_cream", 0.20f, 0.92f, -180.f, 180.f, 0.1f);
		for (int i = 0; i < 3; ++i) { const float v = 0.20f + 0.22f * static_cast<float>(i); t.Trim("silk_dusk", g, v, 0.f, v + 0.22f, 1.f, 0.5f, 36); t.Trim("silk_dusk", g, v + 0.22f, 0.f, v, 1.f, 0.5f, 36); }
		// A toe that turns up.
		const Limb3 l = LimbOf(*t.on.ren, s); const Vec3 o{l.ankle.x + 19.f, l.ankle.y + e * 1.2f, 4.6f}; t.Horn("silk_dusk", {o, o + Vec3(4.5f, e * 0.3f, 0.6f), o + Vec3(7.5f, e * 0.5f, 3.4f), o + Vec3(6.8f, e * 0.5f, 6.8f)}, 2.3f, 0.5f, Bone(s < 0 ? 11 : 14), 9); t.Solid("silk_gold", {{}, o + Vec3(6.6f, e * 0.5f, 7.2f)}, Bone(s < 0 ? 11 : 14), [](Builder& b) { b.Ball(Mat::Bronze, {}, {0.9f, 0.9f, 0.9f}, 8, 6); });
		t.Trim(At("silk_gold", 1), g, 0.05f, 0.f, 0.05f, 1.f, 0.6f); t.Trim(At("silk_gold", 2), g, 0.93f, 0.f, 0.93f, 1.f, 0.6f); t.Studs(At("prism_edge", 2), g, 0.18f, 0.5f, 0.82f, 0.5f, 4, 0.9f); const Shell k = Knee(t, s, At("silk_dusk", 3), 6.f, 52.f, 1.f, 1.5f); t.Trim(At("silk_gold", 3), k, 0.04f, 0.04f, 0.04f, 0.96f, 0.4f); t.Solid(At("fit_light", 3), {{}, g.At(0.05f, 0.28f)}, g.Hang(0.05f, 0.28f), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.f, 1.f, 1.f}, 8, 6); });
	}
}

// --- Dunehide: hide and bleached cloth against sun and sand ----------------------------------------------------------
void DuneHead(Tailor& t)
{
	Hair(t, 1.2f, 18.f);
	Tailor::Cap c; c.over = OverSkull; c.l0 = 12.f; c.lift = 1.7f; c.rows = 10; t.Dome("dune_cloth", c);
	// Three turns of a long cloth, each a little askew, and its end down the back.
	for (int i = 0; i < 4; ++i)
	{
		const float f = static_cast<float>(i), r = 11.6f - 0.7f * f - (i == 3 ? 1.6f : 0.f), tilt = (i % 2 ? 1.f : -1.f) * 0.16f; std::vector<Vec3> p;
		for (int k = 0; k <= 40; ++k) { const float a = 2.f * kPi * static_cast<float>(k) / 40.f; p.push_back({5.2f + std::cos(a) * r * 1.05f, std::sin(a) * r * 0.90f, 178.5f + 3.7f * f + std::sin(a) * r * tilt + std::cos(a) * 1.8f}); }
		t.Horn(i % 2 ? "dune_dark" : "dune_cloth", p, 3.0f - 0.25f * f, 3.0f - 0.25f * f, HeadBone(), 10);
	}
	t.Solid("dune_cloth", {{}, {5.2f, 0.f, 188.5f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Ivory, {}, {9.2f, 7.8f, 4.6f}, 20, 10); });
	Winding w; w.path = Level(184.f, 120.f, 20, 1.f); w.over = OverScarf | OverTorso | OverHair; w.a0 = 148.f; w.a1 = 212.f; w.cols = 16; w.rows = 22; w.thick = 0.4f; w.base = 7.f; w.follow = OverTorso | OverScarf; w.shape = [](float u, float a, float r) { return Lerp(7.5f, r + 1.2f + 2.5f * u, Smooth(0.f, 0.20f, u)) + 0.9f * u * std::cos(a * kDeg * 14.f); }; w.hang = [](const Vec3& p, const Pull& own) { return Blend(Blend(own, Bone(1), 0.5f), Bone(2), Smooth(150.f, 172.f, p.z)); };
	const Shell tail = t.Wind("dune_cloth", w); for (int i = 0; i < 9; ++i) { const float h = 0.06f + 0.11f * static_cast<float>(i); t.Horn("dune_dark", {tail.At(0.99f, h), tail.At(0.99f, h) + Vec3(-0.4f, 0.f, -3.f), tail.At(0.99f, h) + Vec3(-0.2f, 0.f, -6.5f)}, 0.5f, 0.2f, tail.Hang(0.99f, h), 5); }
	// A flap on each side of the face.
	Winding g; g.path = Level(178.f, 156.f, 10, 5.f); g.over = OverSkull | OverFace | OverHair; g.a0 = 74.f; g.a1 = 128.f; g.cols = 10; g.rows = 10; g.thick = 0.4f; g.lift = 1.5f; g.follow = OverFace; for (const float e : {-1.f, 1.f}) { for (Ring3& k : g.path) { k.side.y = e; } t.Wind("dune_cloth", g); }
	t.Solid(At("fit_bronze", 1), {{}, {17.6f, 0.f, 184.f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.5f, 2.8f, 2.8f}, 14, 8); }); for (const float e : {-1.f, 1.f}) { t.Solid(At("fit_bronze", 1), {{}, {9.f, e * 11.6f, 181.f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {1.3f, 1.3f, 1.3f}, 10, 6); }); }
	t.Grow(At("dune_horn", 2), {{17.f, 0.f, 186.f}, {0.15f, 0.f, 1.f}, {1.f, 0.f, 0.f}, 15.f, 4.4f, 18.f, 0.2f, 0.35f, 0.f, 7, HeadBone(), 230}); for (const float e : {-1.f, 1.f}) { t.Grow(At("dune_horn", 2), {{16.6f, e * 2.4f, 185.f}, {0.1f, e * 0.4f, 1.f}, {1.f, 0.f, 0.f}, 11.f, 3.6f, 18.f, 0.2f, 0.35f, 0.f, 6, HeadBone(), 225}); }
	t.Solid(At("fit_light", 3), {{}, {18.9f, 0.f, 184.f}}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bronze, {}, {0.7f, 1.3f, 1.3f}, 10, 6); }); for (const float e : {-1.f, 1.f}) { t.Lamp(At("fit_bronze", 3), At("fit_light", 3), {3.f, e * 12.4f, 177.f}, 3.f, HeadBone()); }
}
void DuneChest(Tailor& t)
{
	Jacket(t, "ivory", "dune_dark", 0.15f); Sash(t, "dune_dark", "dune_cloth", 0.3f);
	// The vest: open in front, stiff, with a collar that stands up behind the neck.
	Winding w; w.path = Level(112.f, 154.f, 16); w.over = OverTorso; w.cols = 48; w.rows = 18; w.lift = 1.1f; w.a0 = 20.f; w.a1 = 340.f; w.thick = 0.9f;
	w.ends = [](float a, float& u0, float& u1) { const float k = std::fabs(Wrap180(a)), side = Smooth(58.f, 78.f, k) * Smooth(128.f, 108.f, k); u0 = -0.f; u1 = Lerp(1.f, 0.50f, side); };
	const Shell vest = t.Wind("dune_hide", w);
	for (const float e : {-1.f, 1.f}) { for (int i = 0; i < 5; ++i) { const float v = 0.12f + 0.15f * static_cast<float>(i); t.Horn("dune_horn", {vest.At(v, e < 0.f ? 0.99f : 0.01f), vest.At(v, e < 0.f ? 0.965f : 0.035f) + vest.Out(v, e < 0.f ? 0.965f : 0.035f) * 0.9f, vest.At(v, e < 0.f ? 0.93f : 0.07f)}, 0.7f, 0.5f, vest.Hang(v, e < 0.f ? 0.97f : 0.03f), 6); } }
	Winding n; n.path = Level(150.f, 163.f, 10); n.over = OverScarf; n.a0 = 62.f; n.a1 = 298.f; n.cols = 36; n.rows = 10; n.lift = 0.7f; n.base = 10.f; n.thick = 0.9f; n.follow = OverScarf | OverTorso; n.shape = [](float u, float, float r) { return r + 1.6f * u * u; }; n.ends = [](float a, float& u0, float& u1) { u0 = 0.f; u1 = 0.45f + 0.55f * Smooth(60.f, 130.f, std::fabs(Wrap180(a))); };
	const Shell collar = t.Wind("dune_hide", n); t.Trim("dune_dark", collar, 0.98f, 0.f, 0.98f, 1.f, 0.5f);
	// Straps over the shoulders close what the vest leaves open.
	for (const int s : {-1, 1}) { Winding y; y.path = Rings({3.f, static_cast<float>(s) * 8.f, 140.f}, {3.f, static_cast<float>(s) * 18.f, 140.f}, {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, 0.f, 1.f, 7); y.over = OverTorso | OverSleeve; y.a0 = 2.f; y.a1 = 178.f; y.cols = 28; y.rows = 7; y.lift = 1.3f; y.thick = 0.9f; y.follow = OverTorso | OverSleeve; const Shell k = t.Wind("dune_hide", y); t.Trim("dune_dark", k, 0.98f, 0.02f, 0.98f, 0.98f, 0.5f); for (int i = 0; i < 9; ++i) { const float h = 0.1f + 0.1f * static_cast<float>(i); t.Grow("dune_hide", {k.At(0.98f, h), Norm(k.Out(0.98f, h) * 0.25f + Vec3(0.f, static_cast<float>(s) * 0.8f, -0.55f)), k.Out(0.98f, h), 8.5f, 2.2f, 20.f, 0.05f, 0.5f, 0.3f, 5, k.Hang(0.98f, h), 200}); } }
	// A bandolier, and a pointed cloth before and behind.
	for (int i = 0; i < 2; ++i) { const float e = i ? -1.f : 1.f; for (const int s : {-1, 1}) { t.Grow("dune_cloth", {{5.f + e * 13.5f, static_cast<float>(s) * 5.5f, 102.f}, {e * 0.16f, static_cast<float>(s) * 0.05f, -1.f}, {e, 0.f, 0.f}, 48.f, 15.f, e > 0.f ? -4.f : 0.f, 0.07f, 0.25f, 0.f, 12, Blend(Bone(0), Bone(s < 0 ? 9 : 12), 0.55f), 205}); } }
	const Shell chest = [&] { Winding q; q.path = Level(150.f, 110.f, 12); q.over = OverTorso; q.a0 = -62.f; q.a1 = 62.f; q.cols = 20; q.rows = 12; q.lift = 3.1f; q.thick = 0.f; Tailor ghost(t.on, t.lod); return ghost.Wind("x", q); }();
	Strap(t, "dune_dark", "fit_bronze", chest, 0.05f, 0.92f, 0.98f, 0.10f, 4.2f, 0.12f); for (int i = 0; i < 4; ++i) { const float k = 0.30f + 0.17f * static_cast<float>(i); t.Plate("dune_hide", chest, 0.05f + 0.93f * k, 0.92f - 0.82f * k, {1.5f, 1.7f, 2.4f}, 1.6f, 38.f); }
	t.Studs(At("fit_bronze", 1), vest, 0.06f, 0.06f, 0.06f, 0.94f, 24, 0.75f); t.Trim(At("fit_bronze", 2), vest, 0.02f, 0.f, 0.02f, 1.f, 0.55f); t.Trim(At("fit_bronze", 2), vest, 0.f, 0.f, 0.9f, 0.f, 0.5f); t.Trim(At("fit_bronze", 2), vest, 0.f, 1.f, 0.9f, 1.f, 0.5f);
	for (const float h : {0.5f, 0.40f, 0.60f}) { t.Plate(At("dune_horn", 2), vest, 0.66f, h, {0.9f, 2.6f, 6.f}, 0.6f); }
	t.Lamp(At("fit_bronze", 3), At("fit_light", 3), {3.f, 22.5f, 101.f}, 5.6f, Bone(0)); t.Plate(At("fit_bronze", 3), chest, 0.14f, 0.5f, {0.8f, 3.f, 3.f}, 0.6f, 45.f); t.Plate(At("fit_light", 3), chest, 0.14f, 0.5f, {0.9f, 1.f, 1.f}, 0.9f, 45.f);
}
void DuneArms(Tailor& t, int s)
{
	const Shell b = Bracer(t, s, "dune_hide", 0.24f, 1.02f, 0.6f, [](float u, float, float r) { return r + 0.8f * (1.f - u); }, 0.8f);
	Strap(t, "dune_dark", "fit_bronze", b, 0.22f, 0.02f, 0.22f, 0.98f, 1.9f, 0.3f); Strap(t, "dune_dark", "fit_bronze", b, 0.84f, 0.02f, 0.84f, 0.98f, 1.9f, 0.3f);
	// A fringe along the lower edge, which shows which way he moves.
	for (int i = 0; i < 9; ++i) { const float v = 0.14f + 0.085f * static_cast<float>(i); const Vec3 o = b.At(v, 0.16f), d = b.Out(v, 0.16f); t.Grow("dune_dark", {o, Norm(d + Vec3(0.f, 0.f, -0.5f)), Cross(d, {0.f, 1.f, 0.f}), 8.5f, 1.5f, 24.f, 0.05f, 0.5f, 0.3f, 5, b.Hang(v, 0.16f), 200}); }
	for (int i = 0; i < 3; ++i) { const float v = 0.34f + 0.17f * static_cast<float>(i); const Vec3 o = b.At(v, 0.52f); t.Horn("dune_horn", {o - Vec3(0.f, 0.f, 0.f), o + b.Out(v, 0.52f) * 2.6f, o + b.Out(v, 0.52f) * 4.2f + Norm(b.At(0.f, 0.52f) - b.At(1.f, 0.52f)) * 3.4f}, 1.5f - 0.2f * static_cast<float>(i), 0.2f, b.Hang(v, 0.52f), 8); }
	t.Studs(At("fit_bronze", 1), b, 0.53f, 0.66f, 0.53f, 0.92f, 4, 0.6f); t.Trim(At("fit_bronze", 2), b, 0.02f, 0.f, 0.02f, 1.f, 0.5f); t.Trim(At("fit_bronze", 2), b, 0.97f, 0.f, 0.97f, 1.f, 0.5f); t.Plate(At("fit_bronze", 3), b, 0.53f, 0.72f, {0.6f, 1.8f, 3.6f}, 0.5f); t.Plate(At("fit_light", 3), b, 0.53f, 0.72f, {0.7f, 0.6f, 2.f}, 0.8f);
}
void DuneFeet(Tailor& t)
{
	t.Tuck("dune_cloth", [](float z) { return Taper(z) * (z > 50.f ? 1.25f : 1.f); }); Boots(t, "dune_hide", "dune_dark", 0.2f, "dune_dark");
	for (const int s : {-1, 1})
	{
		const Shell g = Greave(t, s, "dune_hide", 0.20f, 0.92f, -180.f, 180.f, 0.6f, nullptr, 0.9f);
		// The top is turned down, with a cut fringe.
		const Shell cuff = Greave(t, s, "dune_dark", 0.16f, 0.36f, -180.f, 180.f, 1.4f, [](float u, float, float r) { return r + 1.8f * u; }, 0.8f, 6);
		for (int i = 0; i < 16; ++i) { const float h = static_cast<float>(i) / 16.f; t.Grow("dune_dark", {cuff.At(0.98f, h), Norm(Vec3(0.f, 0.f, -1.f) + cuff.Out(0.98f, h) * 0.15f), cuff.Out(0.98f, h), 6.5f, 2.2f, 0.f, 0.05f, 0.5f, 0.3f, 4, cuff.Hang(0.98f, h), 200}); }
		const float e = static_cast<float>(s); const Limb3 l = LimbOf(*t.on.ren, s); const Vec3 o{l.ankle.x + 18.f, l.ankle.y + e * 1.2f, 5.f}; t.Horn("dune_hide", {o, o + Vec3(5.5f, e * 0.3f, 1.2f), o + Vec3(8.f, e * 0.5f, 4.f)}, 3.0f, 0.9f, Bone(s < 0 ? 11 : 14), 9);
		t.Studs(At("fit_bronze", 1), cuff, 0.5f, 0.f, 0.5f, 0.94f, 12, 0.7f); const Shell k = Knee(t, s, At("dune_hide", 2), 7.f, 62.f, 1.8f); t.Trim(At("fit_bronze", 2), k, 0.05f, 0.04f, 0.05f, 0.96f, 0.4f); t.Plate(At("dune_horn", 2), g, 0.60f, 0.5f, {1.0f, 2.6f, 7.f}, 0.7f); t.Plate(At("fit_light", 3), g, 0.60f, 0.5f, {1.1f, 0.6f, 3.6f}, 1.0f); t.Horn(At("fit_bronze", 3), {l.ankle + Vec3(-8.5f, 0.f, 3.f), l.ankle + Vec3(-11.5f, 0.f, 4.f), l.ankle + Vec3(-15.f, 0.f, 8.f)}, 0.9f, 0.2f, Bone(s < 0 ? 11 : 14), 7);
	}
}

// --- Crossing Robes: undyed cloth with ink borders, a hood with a long tail, beads and straw --------------------------
void CrossHead(Tailor& t)
{
	t.Copy(Under::Hair, "hair", 0.f);
	// The crown runs out into a point that hangs down his back.
	const Shell hood = Hood(t, "cross_robe", 1.2f, 60.f, 52.f, [](float l, float a, float r) { const float b = std::fabs(Wrap180(a - 180.f)) / 50.f; return r + 8.f * std::exp(-b * b) * std::exp(-std::pow((l - 42.f) / 26.f, 2.f)) + 1.5f * std::exp(-std::pow((l - 46.f) / 14.f, 2.f)) * std::exp(-std::pow(Wrap180(a) / 40.f, 2.f)); });
	const Shell lie = Cowl(t, "cross_robe", 168.f, 152.f, 46.f, 1.2f, 4.f); t.Trim("cross_blue", hood, 0.03f, 0.004f, Brow(52.f) + 0.055f, 0.004f, 0.8f); t.Trim("cross_blue", hood, 0.03f, 0.996f, Brow(52.f) + 0.055f, 0.996f, 0.8f); t.Trim("cross_blue", lie, 0.98f, 0.f, 0.98f, 1.f, 0.7f);
	std::vector<Vec3> p; for (int i = 0; i <= 14; ++i) { const float k = static_cast<float>(i) / 14.f; p.push_back({-12.f - 12.f * std::sin(std::min(1.f, k * 1.6f) * 1.4f) + 3.f * k, 0.f, 186.f + 5.f * std::sin(k * 5.f) * (1.f - k) - 62.f * k * k}); }
	t.Horn("cross_robe", p, 5.2f, 1.6f, {}, 10, [&](float k) { return Blend(Bone(2), Bone(1), Smooth(0.35f, 0.8f, k)); }); t.Horn("cross_blue", {p[14] + Vec3(0.f, 0.f, 0.5f), p[14] + Vec3(0.f, 0.f, -3.f), p[14] + Vec3(0.f, 0.f, -10.f)}, 1.9f, 0.9f, Bone(1), 8);
	for (const float h : {0.10f, 0.90f}) { t.Horn(At("cross_bead", 1), {hood.At(0.42f, h), hood.At(0.42f, h) + hood.Out(0.42f, h) * 1.3f + Vec3(0.f, 0.f, -4.f), hood.At(0.42f, h) + hood.Out(0.42f, h) * 1.3f + Vec3(0.f, 0.f, -12.f)}, 0.45f, 0.45f, HeadBone(), 6); for (int i = 0; i < 4; ++i) { t.Solid(At("cross_bead", 1), {{}, hood.At(0.42f, h) + hood.Out(0.42f, h) * 1.3f + Vec3(0.f, 0.f, -3.f - 2.8f * static_cast<float>(i))}, HeadBone(), [](Builder& b) { b.Ball(Mat::Bark, {}, {1.3f, 1.3f, 1.3f}, 8, 6); }); } }
	t.Trim(At("fit_bronze", 2), hood, 0.03f, 0.03f, Brow(52.f), 0.03f, 0.35f); t.Trim(At("fit_bronze", 2), hood, 0.03f, 0.97f, Brow(52.f), 0.97f, 0.35f); t.Solid(At("fit_bronze", 2), {{}, p[10]}, Blend(Bone(2), Bone(1), 0.9f), [](Builder& b) { b.Lathe(Mat::Bronze, {0.f, 0.f, -1.f}, {{3.6f, 0.f}, {3.8f, 1.f}, {3.6f, 2.f}}, 12); });
	t.Lamp(At("fit_bronze", 3), At("fit_light", 3), p[14] + Vec3(0.f, 0.f, -9.f), 5.f, Bone(1));
}
void CrossChest(Tailor& t)
{
	Jacket(t, "cross_robe", "cross_blue"); Sash(t, "cross_blue", "cross_straw", 0.3f, false);
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s);
		const Shell robe = Skirt(t, s, "cross_robe", 107.f, [](float a) { return 30.f - 2.f * std::cos(a * kDeg); }, 1.f, 179.f, 0.9f, 9.5f, 11, 1.8f, 0.5f, 26, 44); t.Trim("cross_blue", robe, 0.985f, 0.01f, 0.985f, 0.99f, 0.9f, 64); t.Trim("cross_blue", robe, 0.93f, 0.01f, 0.93f, 0.99f, 0.4f, 64); t.Trim(At("fit_bronze", 2), robe, 0.88f, 0.01f, 0.88f, 0.99f, 0.35f, 64);
		// The two ends of a stole, from the neck to the knee.
		Winding w; w.path = Level(155.f, 108.f, 14); w.over = OverTorso | OverSash; w.a0 = 9.f; w.a1 = 36.f; w.cols = 8; w.rows = 16; w.lift = 1.0f; w.follow = OverTorso; for (Ring3& k : w.path) { k.side.y = e; } const Shell high = t.Wind("cross_blue", w);
		const Shell low = Skirt(t, s, "cross_blue", 110.f, [](float) { return 50.f; }, 12.f, 33.f, 2.4f, 5.0f, 0, 0.f, 0.5f, 18, 8); for (const Shell* k : {&high, &low}) { t.Trim("cross_robe", *k, 0.f, 0.06f, 1.f, 0.06f, 0.35f); t.Trim("cross_robe", *k, 0.f, 0.94f, 1.f, 0.94f, 0.35f); } t.Trim(At("fit_bronze", 1), low, 0.90f, 0.02f, 0.90f, 0.98f, 0.6f); t.Studs(At("fit_bronze", 1), high, 0.25f, 0.5f, 0.85f, 0.5f, 4, 0.9f);
		for (int i = 0; i < 4; ++i) { const float h = 0.15f + 0.23f * static_cast<float>(i); t.Horn("cross_straw", {low.At(1.f, h), low.At(1.f, h) + Vec3(0.3f, 0.f, -3.f), low.At(1.f, h) + Vec3(0.2f, 0.f, -7.f)}, 0.5f, 0.3f, low.Hang(1.f, h), 5); }
	}
	// Wooden beads over the breast.
	Winding c; c.path = Level(154.f, 122.f, 12); c.over = OverTorso; c.a0 = -70.f; c.a1 = 70.f; c.cols = 24; c.rows = 12; c.lift = 1.9f; c.thick = 0.f; Tailor ghost(t.on, t.lod); const Shell on = ghost.Wind("x", c);
	for (int i = 0; i < 19; ++i) { const float k = static_cast<float>(i) / 18.f, v = 0.14f + 0.82f * std::sin(k * kPi), h = 0.16f + 0.68f * k; const float r = i == 9 ? 2.1f : 1.45f; t.Solid("cross_bead", {{}, on.At(v, h)}, on.Hang(v, h), [&](Builder& b) { b.Ball(Mat::Bark, {}, {r, r, r}, t.lod ? 6 : 10, t.lod ? 4 : 7); }); }
	t.Horn("cross_straw", {on.At(0.97f, 0.5f) + Vec3(0.f, 0.f, -2.f), on.At(0.97f, 0.5f) + Vec3(0.3f, 0.f, -5.f), on.At(0.97f, 0.5f) + Vec3(0.3f, 0.f, -9.f)}, 0.8f, 1.1f, on.Hang(0.97f, 0.5f), 7);
	t.Lamp(At("fit_bronze", 3), At("fit_light", 3), {4.f, -22.5f, 101.f}, 6.4f, Bone(0)); t.Solid(At("fit_bronze", 3), {{}, {-9.5f, 0.f, 146.f}}, Bone(1), [](Builder& b) { for (int i = 0; i < 16; ++i) { const float a = 2.f * kPi * static_cast<float>(i) / 16.f, d = 2.f * kPi * static_cast<float>(i + 1) / 16.f; b.Tube(Mat::Bronze, {-1.f, std::cos(a) * 7.f, std::sin(a) * 7.f}, {-1.f, std::cos(d) * 7.f, std::sin(d) * 7.f}, 0.5f, 0.5f, 6, false, false); } });
}
void CrossArms(Tailor& t, int s)
{
	Bracer(t, s, "cross_blue", 0.24f, 1.02f, 0.45f);
	Winding w; w.path = ForeRings(t, s, 0.10f, 1.06f, 14); w.over = OverFore | OverWrist | OverSleeve; w.side = s; w.base = 5.f; w.cols = 36; w.rows = 16; w.thick = 0.5f; w.follow = OverFore; const int fore = s < 0 ? 4 : 7;
	w.shape = [](float u, float a, float r) { const float low = std::max(0.f, -std::sin((a + 28.f) * kDeg)); return std::min(r, 10.2f) + 1.0f + 1.6f * u + 7.f * u * low * low + 0.45f * std::cos(a * kDeg * 7.f) * u; }; w.hang = [fore](const Vec3&, const Pull& own) { return Blend(own, Bone(fore), 0.6f); };
	const Shell b = t.Wind("cross_robe", w); t.Trim("cross_blue", b, 0.98f, 0.f, 0.98f, 1.f, 0.9f, 56); t.Trim("cross_blue", b, 0.90f, 0.f, 0.90f, 1.f, 0.4f, 56);
	t.Trim(At("cross_bead", 1), b, 0.10f, 0.f, 0.10f, 1.f, 0.8f); t.Trim(At("fit_bronze", 2), b, 0.82f, 0.f, 0.82f, 1.f, 0.35f, 56); t.Studs(At("fit_bronze", 2), b, 0.55f, 0.3f, 0.55f, 0.7f, 4, 0.8f); t.Plate(At("fit_bronze", 3), b, 0.55f, 0.5f, {0.6f, 2.4f, 2.4f}, 0.4f, 45.f); t.Plate(At("fit_light", 3), b, 0.55f, 0.5f, {0.7f, 0.9f, 0.9f}, 0.7f, 45.f);
}
void CrossFeet(Tailor& t)
{
	t.Tuck("cross_robe", Taper); Boots(t, "cross_robe", "cross_straw", 0.1f);
	for (const int s : {-1, 1})
	{
		const Shell g = Greave(t, s, "cross_robe", 0.18f, 0.94f, -180.f, 180.f, 0.15f, [](float u, float, float r) { return r + 0.35f * std::fabs(std::sin(u * 24.f)); }); for (int i = 0; i < 3; ++i) { const float v = 0.16f + 0.26f * static_cast<float>(i); t.Trim("cross_blue", g, v, 0.f, v + 0.13f, 1.f, 0.45f, 36); t.Trim("cross_blue", g, v + 0.26f, 0.f, v + 0.13f, 1.f, 0.45f, 36); }
		// Straw: a thick sole and a rope over the foot.
		const float e = static_cast<float>(s); const Limb3 l = LimbOf(*t.on.ren, s); const Pull foot = Bone(s < 0 ? 11 : 14); std::vector<Vec3> rim; for (int i = 0; i <= 28; ++i) { const float a = 2.f * kPi * static_cast<float>(i) / 28.f, x = std::cos(a); rim.push_back({l.ankle.x + 7.6f + x * 15.4f, l.ankle.y + e * (0.9f + 1.0f * x) + std::sin(a) * (5.5f + 0.9f * x), 1.7f}); } t.Horn("cross_straw", rim, 1.5f, 1.5f, foot, 8);
		for (const float d : {-1.f, 1.f}) { t.Horn("cross_straw", {{l.ankle.x + 17.f, l.ankle.y + e * 1.5f, 6.6f}, {l.ankle.x + 11.f, l.ankle.y + e * 1.1f + d * 3.4f, 8.4f}, {l.ankle.x + 5.f, l.ankle.y + d * 5.9f, 7.4f}, {l.ankle.x + 1.f, l.ankle.y + d * 6.3f, 3.f}}, 0.75f, 0.75f, foot, 7); }
		Strap(t, "cross_straw", "fit_bronze", g, 0.97f, 0.f, 0.97f, 1.f, 1.6f, -1.f); t.Trim(At("cross_bead", 1), g, 0.05f, 0.f, 0.05f, 1.f, 0.9f); t.Trim(At("fit_bronze", 2), g, 0.94f, 0.f, 0.94f, 1.f, 0.6f); t.Studs(At("fit_bronze", 2), g, 0.25f, 0.5f, 0.8f, 0.5f, 4, 0.8f); t.Lamp(At("fit_bronze", 3), At("fit_light", 3), g.At(0.06f, 0.78f) + g.Out(0.06f, 0.78f) * 1.8f, 3.2f, g.Hang(0.06f, 0.78f));
	}
}
} // namespace

void SewLight(Tailor& t, ArmorSet s, GearSlot g)
{
	struct Hand { void (*head)(Tailor&); void (*chest)(Tailor&); void (*arm)(Tailor&, int); void (*feet)(Tailor&); };
	const Hand h = s == ArmorSet::NightHeron ? Hand{HeronHead, HeronChest, HeronArms, HeronFeet} : s == ArmorSet::Mossweave ? Hand{MossHead, MossChest, MossArms, MossFeet} : s == ArmorSet::HighSilk ? Hand{SilkHead, SilkChest, SilkArms, SilkFeet} : s == ArmorSet::Dunehide ? Hand{DuneHead, DuneChest, DuneArms, DuneFeet} : Hand{CrossHead, CrossChest, CrossArms, CrossFeet};
	switch (g) { case GearSlot::Head: h.head(t); break; case GearSlot::Chest: h.chest(t); break; case GearSlot::Bracers: h.arm(t, -1); h.arm(t, 1); break; default: h.feet(t); break; }
}
} // namespace ab
