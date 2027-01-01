// The two samurai: Benikura, the great armor in red laces over black boards, and Tsukihara, a general in black and gold.
#include "Lamellar.h"

namespace ab
{
namespace
{
/** The sun on a field of boards, a horn on each side of it. */
void Kuwagata(Tailor& t, const std::string& gold, const Vec3& root, float tall, float wide, float broad)
{
	for (const float s : {-1.f, 1.f})
	{
		const auto q = [&](float y, float z, float x) { return root + Vec3(x, s * y * wide, z * tall); };
		// Flat and slender, broadest where it forks. Both points are sharp.
		t.Blade(gold, Curve3({q(0.10f, 0.f, 0.f), q(0.46f, 0.11f, 1.2f), q(0.84f, 0.34f, 0.9f), q(1.00f, 0.64f, -0.6f), q(1.06f, 1.f, -2.8f)}, 22), [=](float k) { return broad * (0.46f + 0.44f * Smooth(0.05f, 0.58f, k)) * std::pow(std::max(0.f, 1.f - std::pow(Clamp01((k - 0.52f) / 0.48f), 1.5f)), 0.9f) + 0.04f; }, {1.f, 0.f, 0.1f}, 0.45f, Skull());
		// The second point, on the inner side of the first.
		t.Blade(gold, Curve3({q(0.90f, 0.46f, 0.3f), q(0.80f, 0.60f, -0.4f), q(0.70f, 0.84f, -1.5f)}, 10), [=](float k) { return broad * 0.74f * std::pow(1.f - k, 0.8f) + 0.04f; }, {1.f, 0.f, 0.1f}, 0.35f, Skull());
	}
}
void Rayed(Tailor& t, const std::string& gold, const Vec3& root, int count, float r0, float r1, float spread, float wide) { for (int i = 0; i < count; ++i) { const float a = (90.f + spread * (static_cast<float>(i) / static_cast<float>(count - 1) - 0.5f)) * kDeg; const Vec3 d{-0.10f, std::cos(a), std::sin(a)}; const float far = i % 2 ? Lerp(r0, r1, 0.74f) : r1; t.Blade(gold, {root + d * r0, root + d * Lerp(r0, far, 0.3f), root + d * Lerp(r0, far, 0.7f), root + d * far}, [=](float k) { return wide * (1.f - 0.92f * std::pow(k, 1.6f)); }, {1.f, 0.f, 0.1f}, 0.35f, Skull()); } }

// --- Benikura -----------------------------------------------------------------------------------------------------------
const Lacing kBeni{"east_lacquer", "beni_lace", "east_hair", "east_gold", "beni_lace", 1.15f, 0.26f, 1.2f, 0.35f, true, false};
Lacing Without(Lacing k, bool last, const char* edge, const char* trim) { k.last = last; k.edge = edge; k.trim = trim; return k; }

void BeniHead(Tailor& t)
{
	Tailor::Cap c; c.over = OverSkull | OverHair; c.l0 = -38.f; c.lift = 0.2f; c.cols = 44; c.rows = 14; c.span = [](float l, float& a0, float& a1) { a0 = Lerp(64.f, 0.f, Smooth(8.f, 20.f, l)); a1 = 360.f - a0; }; c.shape = [](float, float, float r) { return std::min(r, 12.2f); }; c.thick = 0.f; t.Dome("beni_cloth", c);
	const Kabuto k; const Shell bowl = Bowl(t, "east_lacquer", k); Tehen(t, "east_gold", k, 3.4f);
	t.Trim("east_gold", bowl, 0.f, 0.f, 0.f, 1.f, 0.42f, 60, 0.15f); t.Trim("east_gold", bowl, 0.10f, 0.f, 0.10f, 1.f, 0.24f, 60, 0.35f);
	Peak(t, "beni_red", "east_gold", k, 5.2f);
	// Four rows of laces around the neck, and the wings in front of them.
	const Shell guard = Neckguard(t, k, 60.f, 155.5f, 9.5f, 0.10f); Laced(t, guard, 0.02f, 1.f, 0.f, 1.f, 4, Without(kBeni, false, "east_hair", "east_gold"));
	for (const float s : {-1.f, 1.f}) { const Shell w = Wing(t, "beni_red", "east_gold", k, s, 58.f, 8.2f, 7.4f); Crest(t, "east_gold", w, 0.46f, 0.60f, 2.1f, 0.35f, 8); }
	// The face below it.
	HalfMask m; Menpo(t, "beni_red", "east_gold", m); Whiskers(t, "east_hair", 6.4f, 7, 0.55f);
	for (const float y : {-1.1f, 0.f, 1.1f}) { t.Grow("east_hair", {{17.3f, y, 157.6f}, {0.35f, y * 0.2f, -1.f}, {1.f, 0.f, 0.3f}, 5.2f, 1.5f, 24.f, 0.2f, 0.3f, 0.f, 5, Skull(), 215}); }
	const Shell bib = Throat(t, 146.5f); Laced(t, bib, 0.02f, 1.f, 0.f, 1.f, 3, kBeni);
	// The crest: a sun between two horns.
	const Vec3 root{19.6f, 0.f, 178.4f}; Kuwagata(t, "east_gold", root, 27.f, 12.0f, 3.5f);
	t.Solid("east_gold", {Mat3::From({-84.f, 0.f, 0.f}), root + Vec3(0.6f, 0.f, 1.4f)}, Skull(), [&](Builder& b) { const int n = t.lod == 0 ? 24 : 12; b.Lathe(Mat::Gold, {}, {{3.6f, -0.5f}, {3.6f, 0.4f}, {3.1f, 0.7f}, {2.9f, 0.4f}, {1.6f, 0.9f}, {0.f, 1.2f}}, n); });
	t.Solid("beni_red", {Mat3::From({-84.f, 0.f, 0.f}), root + Vec3(0.9f, 0.f, 1.4f)}, Skull(), [&](Builder& b) { b.Lathe(Mat::Gold, {}, {{1.9f, 0.5f}, {1.5f, 1.0f}, {0.f, 1.35f}}, t.lod == 0 ? 18 : 10); });
	// Cords under the chin that hold it.
	// Ranks: gilded ribs and studs, then side crests and cords, then a whole sun behind the horns.
	for (int i = 0; i < 6; ++i) { const float h = (static_cast<float>(i) * 4.f) / 24.f; t.Trim(At("east_gold", 1), bowl, 0.10f, h, 0.90f, h, 0.34f, 12, 0.1f); } t.Studs(At("east_gold", 1), guard, 0.03f, 0.03f, 0.03f, 0.97f, 22, 0.55f);
	for (const float s : {-1.f, 1.f}) { const Vec3 o{9.f, s * 14.4f, 178.f}; t.Blade(At("east_gold", 2), Curve3({o, o + Vec3(-2.f, s * 5.5f, 4.f), o + Vec3(-6.f, s * 8.5f, 11.f), o + Vec3(-11.f, s * 8.f, 19.f)}, 12), [](float q) { return 4.6f * std::sin((0.14f + 0.86f * q) * kPi * 0.98f) + 0.2f; }, {0.5f, s * 1.f, 0.2f}, 0.5f, Skull()); Tassel(t, At("beni_lace", 2), At("east_gold", 2), {11.5f, s * 15.2f, 169.f}, {-0.1f, s * 0.2f, -1.f}, 10.f, 0.7f, Skull()); }
	Rayed(t, At("east_gold", 3), root + Vec3(-0.6f, 0.f, 1.4f), 11, 3.4f, 15.f, 150.f, 1.9f);
}
void BeniChest(Tailor& t)
{
	Jacket(t, "beni_cloth", "beni_red", 0.2f); Sash(t, "beni_cloth", "beni_lace", 0.1f, false);
	// The collar that covers the throat where the scarf is tucked in.
	const Shell neck = Mantle(t, "beni_cloth", 160.f, [](float) { return 149.f; }, 0.f, 360.f, 0.7f, 2.0f, 0, 0.f, OverTorso | OverFace, 0.5f, 8, 48); (void)neck;
	const float top = 151.f, low = 106.f; const auto v = [=](float z) { return (top - z) / (top - low); };
	const Shell body = Trunk(t, top, low, 1.5f, [](float u, float a, float r) { const float c = std::cos(a * kDeg); return std::max(r, 11.5f) + 1.9f * std::sin(Clamp01(u * 1.1f) * kPi) * (0.55f + 0.45f * c * c) + 1.4f * Smooth(0.85f, 1.f, u); });
	// Breast and back, and under the arms all the way round.
	Board(t, "beni_red", "east_gold", body, v(150.f), v(142.f), Round(-42.f), Round(42.f), 1.3f, 0.36f, 4, 20, 0.5f); Board(t, "east_lacquer", "east_gold", body, v(151.f), v(141.f), Round(136.f), Round(224.f), 1.2f, 0.36f, 4, 20, 0.4f);
	const Lacing open = Without(kBeni, false, "east_hair", nullptr), band = Without(kBeni, false, nullptr, nullptr);
	Laced(t, body, v(141.6f), v(132.f), Round(-52.f), Round(52.f), 2, open); Laced(t, body, v(140.6f), v(132.f), Round(128.f), Round(232.f), 2, open);
	Laced(t, body, v(132.f), v(107.f), Round(-90.f), Round(90.f), 5, band); Laced(t, body, v(132.f), v(107.f), Round(90.f), Round(270.f), 5, band);
	for (const float z : {131.6f, 107.f}) { t.Trim("east_gold", body, v(z), Round(-90.f), v(z), Round(270.f), 0.4f, 90, 1.1f); }
	for (const float s : {-1.f, 1.f}) { Crest(t, "east_gold", body, v(146.f), Round(s * 27.f), 2.2f, 1.9f, 8); }
	// Shoulder straps, and the cloth between them and the sleeves.
	const Shell yoke = Mantle(t, "beni_cloth", 157.f, [](float a) { return 147.f - 3.f * std::fabs(std::sin(a * kDeg)); }, 0.f, 360.f, 0.55f, 0.6f, 0, 0.f, OverTorso | OverSleeve, 0.5f, 8, 56); for (const float s : {-1.f, 1.f}) { const float h = s > 0.f ? 0.25f : 0.75f; Board(t, "east_lacquer", "east_gold", yoke, 0.05f, 0.92f, h - 0.055f, h + 0.055f, 0.9f, 0.3f, 4, 8); }
	Agemaki(t, "beni_lace", body.At(v(137.f), Round(180.f)) + Vec3(-2.6f, 0.f, 0.f), 5.6f, 0.62f, Bone(1)); Loop(t, "east_gold", {Mat3::From({90.f, 0.f, 0.f}), body.At(v(139.f), Round(180.f)) + Vec3(-2.2f, 0.f, 0.f)}, 1.9f, 0.4f, Bone(1));
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s);
		// The great shoulder guards.
		const Shell big = Sode(t, s, -0.20f, 1.02f, 9.6f, 14.2f, -0.5f); Board(t, "beni_red", "east_gold", big, 0.f, 0.13f, 0.f, 1.f, 0.9f, 0.4f, 3, 14, 0.5f); Laced(t, big, 0.14f, 1.f, 0.f, 1.f, 6, kBeni);
		for (const float h : {0.2f, 0.5f, 0.8f}) { Crest(t, "east_gold", big, 0.065f, h, 1.25f, 1.5f); }
		t.Horn("beni_lace", Curve3({yoke.At(0.3f, s > 0 ? 0.25f : 0.75f) + Vec3(0.f, 0.f, 1.3f), big.At(0.f, 0.5f) + Vec3(0.f, -e * 2.f, 2.2f), big.At(0.02f, 0.5f) + Vec3(0.f, e * 1.0f, 0.2f)}, 8), 0.5f, 0.5f, Bone(s < 0 ? 17 : 18), 6);
		// The sleeve under it is mail.
		Pauldron(t, s, "east_mail", 0.14f, 0.96f, 180.f, 0.5f, 0.5f, 0.f, nullptr, 0.3f, 8, 26);
		// Seven plates of the skirt: three for each leg, and one that hangs between them from the left.
		for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); const Shell k = Tasset(t, s, 107.f, 66.f + 1.5f * f, 3.f + 59.f * f, 57.f + 59.f * f, 1.9f + 0.2f * f, 5.5f); Laced(t, k, 0.02f, 1.f, 0.f, 1.f, 5, kBeni); }
		// Ranks: crests, then a second layer of gilded boards, then a banner's worth of cords.
		t.Studs(At("east_gold", 1), big, 0.17f, 0.06f, 0.17f, 0.94f, 9, 0.6f); t.Trim(At("east_gold", 1), big, 0.145f, 0.f, 0.145f, 1.f, 0.3f, 20, 1.3f);
		Crest(t, At("east_gold", 2), big, 0.56f, 0.5f, 4.4f, 1.3f, 12); Crest(t, At("beni_red", 2), big, 0.56f, 0.5f, 1.6f, 2.0f);
		for (const float h : {0.04f, 0.96f}) { const Vec3 o = big.At(0.06f, h) + Vec3(0.f, e * 1.6f, 0.f); Tassel(t, At("beni_lace", 3), At("east_gold", 3), o, {0.f, e * 0.25f, -1.f}, 17.f, 0.85f, big.Hang(0.3f, h)); }
		t.Blade(At("east_gold", 3), Curve3({big.At(0.f, 0.06f) + Vec3(0.f, e * 0.9f, 0.2f), big.At(0.f, 0.3f) + Vec3(0.f, e * 1.4f, 2.2f), big.At(0.f, 0.5f) + Vec3(0.f, e * 1.6f, 3.4f), big.At(0.f, 0.7f) + Vec3(0.f, e * 1.4f, 2.2f), big.At(0.f, 0.94f) + Vec3(0.f, e * 0.9f, 0.2f)}, 14), [](float q) { return 0.5f + 3.2f * std::sin(q * kPi); }, {0.f, e, 0.45f}, 0.4f, big.Hang(0.f, 0.5f));
	}
	t.Studs(At("east_gold", 1), body, v(134.f), Round(-48.f), v(134.f), Round(48.f), 13, 0.55f); Crest(t, At("east_gold", 2), body, v(121.f), Round(0.f), 5.0f, 1.3f, 16); Crest(t, At("beni_red", 2), body, v(121.f), Round(0.f), 1.9f, 2.0f);
	t.Trim(At("east_gold", 2), body, v(107.f), Round(-90.f), v(107.f), Round(270.f), 0.75f, 90, 1.3f);
}
void BeniArms(Tailor& t, int s)
{
	const Shell sleeve = Bracer(t, s, "beni_cloth", 0.20f, 1.02f, 0.4f); Bracer(t, s, "east_mail", 0.24f, 0.98f, 0.75f); (void)sleeve;
	Tailor ghost(t.on, 0); Winding w; w.path = ForeRings(t, s, 0.20f, 1.0f, 12); w.over = OverFore | OverWrist; w.side = s; w.cols = 40; w.rows = 12; w.lift = 1.1f; w.thick = 0.f; w.follow = OverFore; w.shape = [](float u, float, float r) { return std::max(r, Lerp(5.9f, 4.7f, u)); }; const Shell g = ghost.Wind("ghost", w);
	// Long splints side by side, with gilded ends, on cords.
	for (int i = -2; i <= 2; ++i) { const float h = 0.5f + 0.088f * static_cast<float>(i), q = static_cast<float>(std::abs(i)); Board(t, i % 2 ? "beni_red" : "east_lacquer", "east_gold", g, 0.14f + 0.035f * q, 0.95f - 0.02f * q, h - 0.039f, h + 0.039f, 0.35f, 0.24f, 6, 4, 0.45f); }
	for (const float v : {0.06f, 0.55f, 0.975f}) { t.Trim("beni_lace", g, v, 0.f, v, 1.f, v > 0.5f && v < 0.6f ? 0.42f : 0.6f, 36, v > 0.5f && v < 0.6f ? 0.9f : 0.3f); }
	const Shell hand = HandBack(t, s, "east_lacquer", 1.27f, 58.f, 0.55f, 0.5f); t.Trim("east_gold", hand, 1.f, 0.f, 1.f, 1.f, 0.26f, 14); t.Trim("east_gold", hand, 0.f, 0.f, 0.f, 1.f, 0.26f, 14);
	// A round cap on the elbow.
	const Limb3 l = LimbOf(*t.on.ren, s); const Vec3 back = Norm(Norm(l.elbow - l.shoulder) - Norm(l.wrist - l.elbow)); const Vec3 x = Norm(Cross(back, Vec3(0.f, 0.f, 1.f)));
	t.Solid("beni_red", {{x, Cross(back, x), back}, l.elbow + back * 5.9f}, Bone(s < 0 ? 19 : 20), [&](Builder& b) { const int n = t.lod == 0 ? 20 : 10; b.Lathe(Mat::Gold, {}, {{4.6f, -2.0f}, {4.5f, -1.2f}, {3.6f, 0.2f}, {2.0f, 1.0f}, {0.f, 1.3f}}, n); }); Loop(t, "east_gold", {{x, Cross(back, x), back}, l.elbow + back * 4.2f}, 4.6f, 0.36f, Bone(s < 0 ? 19 : 20));
	t.Studs(At("east_gold", 1), g, 0.06f, 0.24f, 0.06f, 0.76f, 7, 0.6f); t.Studs(At("east_gold", 1), hand, 0.5f, 0.2f, 0.5f, 0.8f, 3, 0.6f);
	Crest(t, At("east_gold", 2), g, 0.32f, 0.5f, 2.3f, 1.1f, 8); for (const float v : {0.20f, 0.90f}) { t.Trim(At("east_gold", 2), g, v, 0.24f, v, 0.76f, 0.34f, 20, 0.95f); }
	for (const float h : {0.34f, 0.5f, 0.66f}) { const Vec3 o = g.Out(0.14f, h); t.Blade(At("east_gold", 3), {g.At(0.16f, h) + o * 0.8f, g.At(0.06f, h) + o * 1.4f, g.At(0.f, h) + o * 2.3f - Norm(l.wrist - l.elbow) * 3.6f}, [](float q) { return 2.6f * (1.f - q * q) + 0.1f; }, o, 0.4f, g.Hang(0.1f, h)); }
}
void BeniFeet(Tailor& t)
{
	t.Tuck("beni_cloth", Taper); Boots(t, "beni_cloth", "east_straw", 0.3f);
	for (const int s : {-1, 1})
	{
		Greave(t, s, "beni_cloth", 0.14f, 0.94f, -180.f, 180.f, 0.15f); const Shell g = Greave(t, s, "east_lacquer", 0.17f, 0.93f, -112.f, 112.f, 0.9f, [](float u, float a, float r) { return std::max(r, 7.1f) + 0.7f * std::pow(1.f - u, 2.f) + 0.8f * std::pow(std::fabs(std::cos(a * kDeg * 2.4f)), 3.f); }, 0.8f, 12, 40);
		for (const float h : {0.167f, 0.5f, 0.833f}) { t.Trim("east_gold", g, 0.02f, h, 0.98f, h, 0.28f, 16, 0.1f); } for (const float v : {0.f, 1.f}) { t.Trim("east_gold", g, v, 0.f, v, 1.f, 0.36f, 32); } for (const float h : {0.f, 1.f}) { t.Trim("east_gold", g, 0.f, h, 1.f, h, 0.30f, 16); }
		// The high knee: a red board with a stitched honeycomb.
		const Shell k = Knee(t, s, "beni_red", 8.8f, 80.f, 2.0f, 0.8f, 0.8f); for (const float v : {0.04f, 0.96f}) { t.Trim("east_gold", k, v, 0.f, v, 1.f, 0.36f, 20); } for (const float h : {0.02f, 0.98f}) { t.Trim("east_gold", k, 0.04f, h, 0.96f, h, 0.32f, 10); } for (int i = 0; i < 7; ++i) { const float h = 0.14f + 0.12f * static_cast<float>(i); t.Studs("east_gold", k, i % 2 ? 0.34f : 0.22f, h, i % 2 ? 0.66f : 0.78f, h, i % 2 ? 2 : 3, 0.42f); }
		Ties(t, "beni_lace", Greave(t, s, "beni_cloth", 0.15f, 0.935f, -180.f, 180.f, 0.25f, nullptr, 0.f, 6), {0.20f, 0.84f}, 0.55f, 1.15f); Waraji(t, s, "beni_lace", 0.52f);
		t.Studs(At("east_gold", 1), g, 0.10f, 0.08f, 0.10f, 0.92f, 8, 0.6f); t.Trim(At("east_gold", 2), g, 0.52f, 0.f, 0.52f, 1.f, 0.40f, 30, 0.15f); Crest(t, At("east_gold", 2), k, 0.5f, 0.5f, 3.0f, 0.5f, 8); Crest(t, At("beni_red", 2), k, 0.5f, 0.5f, 1.1f, 1.0f);
		for (const float h : {0.22f, 0.5f, 0.78f}) { const Vec3 o = k.Out(0.1f, h); t.Blade(At("east_gold", 3), {k.At(0.12f, h) + o * 0.3f, k.At(0.02f, h) + o * 0.9f + Vec3(0.f, 0.f, 1.2f), k.At(0.f, h) + o * 2.2f + Vec3(0.f, 0.f, h == 0.5f ? 5.6f : 3.6f)}, [](float q) { return 3.4f * (1.f - q * q) + 0.1f; }, o, 0.4f, k.Hang(0.2f, h)); }
	}
}

// --- Tsukihara ----------------------------------------------------------------------------------------------------------
const Lacing kTsuki{"east_lacquer", "tsuki_lace", "tsuki_mane", "east_gold", "tsuki_lace", 1.05f, 0.5f, 1.1f, 0.35f, true, true};
/** A lock of the white mane. */
void Lock(Tailor& t, const Vec3& at, const Vec3& way, const Vec3& out, float length, float width, float bend, const Pull& p, float light) { t.Grow("tsuki_mane", {at, way, out, length, width, bend, 0.20f, 0.35f, 0.15f, 9, p, static_cast<uint8_t>(175.f + 55.f * light)}); }

void TsukiHead(Tailor& t)
{
	Tailor::Cap c; c.over = OverSkull | OverHair; c.l0 = -38.f; c.lift = 0.2f; c.cols = 44; c.rows = 14; c.span = [](float l, float& a0, float& a1) { a0 = Lerp(64.f, 0.f, Smooth(8.f, 20.f, l)); a1 = 360.f - a0; }; c.shape = [](float, float, float r) { return std::min(r, 12.2f); }; c.thick = 0.f; t.Dome("tsuki_coat", c);
	// A bowl that runs up to a soft point, black, with every rib gilded.
	Kabuto k; k.half = {14.7f, 13.3f, 16.4f}; k.ribs = 16; k.rib = 0.5f; const Shell bowl = Bowl(t, "east_lacquer", k); for (int i = 0; i < 16; ++i) { const float h = static_cast<float>(i) / 16.f; t.Trim("east_gold", bowl, 0.08f, h, 0.92f, h, 0.26f, 14, 0.05f); } Tehen(t, "east_gold", k, 2.6f); t.Trim("east_gold", bowl, 0.f, 0.f, 0.f, 1.f, 0.5f, 60, 0.15f);
	Peak(t, "east_lacquer", "east_gold", k, 5.6f, 74.f, 2.6f);
	const Shell guard = Neckguard(t, k, 62.f, 156.5f, 8.0f, 0.05f); Laced(t, guard, 0.02f, 1.f, 0.f, 1.f, 5, Without(kTsuki, false, "tsuki_mane", "east_gold"));
	for (const float s : {-1.f, 1.f}) { const Shell w = Wing(t, "tsuki_gilt", "east_gold", k, s, 60.f, 6.4f, 6.6f); Moon(t, "east_lacquer", w, 0.5f, 0.6f, 0.35f, 2.0f, 0.55f, 120.f); }
	HalfMask m; m.snarl = 0.7f; m.cheek = 1.2f; m.nose = 2.0f; m.dark = "beni_red"; Menpo(t, "east_lacquer", "east_gold", m); Whiskers(t, "tsuki_mane", 7.4f, 6, 0.30f);
	const Shell bib = Throat(t, 147.f); Laced(t, bib, 0.02f, 1.f, 0.f, 1.f, 3, kTsuki);
	// The moon over the plain: a great crescent, its points up.
	const Vec3 root{19.0f, 0.f, 181.f}; std::vector<Vec3> moon; for (int i = 0; i <= 32; ++i) { const float a = (-212.f + 244.f * static_cast<float>(i) / 32.f) * kDeg; moon.push_back(root + Vec3(0.5f - 2.3f * std::pow(Clamp01(0.5f + 0.5f * std::sin(a)), 1.5f), 15.5f * std::cos(a), 14.6f + 15.0f * std::sin(a))); }
	t.Blade("east_gold", moon, [](float q) { return 5.6f * std::pow(std::max(0.f, std::sin(q * kPi)), 0.85f) + 0.06f; }, {1.f, 0.f, 0.12f}, 0.6f, Skull()); t.Solid("east_gold", {Mat3::From({-82.f, 0.f, 0.f}), root + Vec3(0.3f, 0.f, -0.8f)}, Skull(), [&](Builder& b) { b.Lathe(Mat::Gold, {}, {{2.5f, -0.4f}, {2.4f, 0.6f}, {1.3f, 1.3f}, {0.f, 1.5f}}, t.lod == 0 ? 18 : 9); });
	// The mane: from the crown over the bowl, past the neck guard, and down his back.
	const int n = t.lod == 0 ? 1 : t.lod == 1 ? 2 : 4; const float full = std::sqrt(static_cast<float>(n));
	for (int i = 0; i < 150; i += n)
	{
		const float f = std::fmod(static_cast<float>(i) * 0.61803f, 1.f), g = static_cast<float>(i) / 150.f, a = 180.f + 150.f * (f - 0.5f), q = std::fabs(a - 180.f) / 75.f, l = Lerp(80.f, 26.f, g), wild = std::sin(static_cast<float>(i) * 12.9f); const Vec3 p = BowlAt(k, l, a, 0.4f), o = Norm(p - k.at);
		Lock(t, p, Norm(Vec3(-0.9f * std::cos(l * kDeg * 0.6f), std::sin(a * kDeg) * 0.55f + 0.10f * wild, -0.25f - 0.7f * (1.f - l / 90.f))), o, Lerp(21.f, 27.f, g) * (1.f - 0.22f * q) + 2.f * wild, 2.9f * full, 62.f + 12.f * wild - 26.f * g, Blend(Skull(), Bone(16), 0.2f), 0.5f + 0.5f * std::cos(static_cast<float>(i) * 7.3f));
	}
	// Ranks: a second row of gold on the bowl, side crests like wings of light, and the antlers of a stag.
	t.Trim(At("east_gold", 1), bowl, 0.34f, 0.f, 0.34f, 1.f, 0.36f, 60, 0.35f); t.Studs(At("east_gold", 1), bowl, 0.17f, 0.03f, 0.17f, 0.97f, 30, 0.62f);
	for (const float s : {-1.f, 1.f})
	{
		for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); const Vec3 o{9.5f - 1.6f * f, s * 14.3f, 178.5f + 0.8f * f}; t.Blade(At("east_gold", 2), Curve3({o, o + Vec3(-2.f, s * (4.0f - f), 4.f + f), o + Vec3(-6.f - f, s * (6.5f - 1.4f * f), 10.f + 2.f * f), o + Vec3(-12.f - 2.f * f, s * (7.0f - 2.f * f), 15.f + 3.f * f)}, 12), [](float q) { return 2.7f * std::sin((0.14f + 0.86f * q) * kPi * 0.98f) + 0.1f; }, {0.4f, s, 0.2f}, 0.35f, Skull()); }
		const auto p = [&](float x, float y, float z) { return Vec3(x, s * y, z); }; const std::vector<Vec3> beam = Curve3({p(9.f, 9.5f, 184.f), p(7.5f, 14.5f, 191.f), p(3.5f, 20.5f, 199.f), p(1.0f, 22.5f, 208.f), p(2.5f, 20.5f, 216.f)}, 20); t.Horn(At("east_gold", 3), beam, 1.35f, 0.18f, Skull(), 9);
		const std::pair<size_t, Vec3> tine[4] = {{4, p(5.5f, 2.0f, 6.5f)}, {9, p(6.0f, 1.5f, 6.0f)}, {13, p(-3.0f, 6.0f, 4.5f)}, {16, p(4.0f, 2.5f, 5.0f)}}; for (const auto& [at, to] : tine) { t.Horn(At("east_gold", 3), Curve3({beam[at], beam[at] + to * 0.5f + Vec3(0.8f, 0.f, -0.6f), beam[at] + to}, 7), 0.85f, 0.10f, Skull(), 7); }
	}
}
void TsukiChest(Tailor& t)
{
	Jacket(t, "tsuki_coat", "tsuki_gilt", 0.2f); Sash(t, "tsuki_coat", "tsuki_lace", 0.1f, false); Mantle(t, "tsuki_coat", 160.f, [](float) { return 149.f; }, 0.f, 360.f, 0.7f, 2.0f, 0, 0.f, OverTorso | OverFace, 0.5f, 8, 48);
	const float top = 151.f, low = 106.f; const auto v = [=](float z) { return (top - z) / (top - low); };
	const Shell body = Trunk(t, top, low, 1.0f, [](float u, float a, float r) { const float c = std::cos(a * kDeg); return std::max(r, 11.5f) + 1.9f * std::sin(Clamp01(u * 1.1f) * kPi) * (0.55f + 0.45f * c * c) + 0.5f * Hump(Wrap180(a), 9.f); });
	// A smooth gilded breast over fine laces.
	Board(t, "tsuki_gilt", "east_gold", body, v(150.f), v(132.f), Round(-46.f), Round(46.f), 1.2f, 0.42f, 8, 22, 0.9f); Moon(t, "east_lacquer", body, v(141.f), Round(0.f), 2.3f, 5.6f, 0.42f, 90.f);
	Laced(t, body, v(131.6f), v(108.f), Round(-80.f), Round(80.f), 5, Without(kTsuki, false, nullptr, nullptr)); t.Trim("east_gold", body, v(108.f), Round(-90.f), v(108.f), Round(90.f), 0.42f, 40, 0.9f);
	// The surcoat: stiff shoulders, wide lapels lined with gold, and the moon of his house as large as his back.
	const Coat c = Over(t, "tsuki_coat", "east_gold", 46.f, 96.f, 2.6f, 3.4f, 7, 0.45f, 6.0f, 0.55f);
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s); const auto h = [s](float q) { return s > 0 ? q : 1.f - q; }; { Tailor::Patch p; p.v0 = 0.f; p.v1 = 0.995f; p.h0 = h(0.002f); p.h1 = h(0.125f); p.rows = 18; p.cols = 8; p.thick = 0.4f; p.off = [s](float u, float q) { const float k = s > 0 ? q : 1.f - q; (void)k; return 0.5f + 1.5f * std::sin(q * kPi * 0.8f) * (1.f - 0.7f * u); }; t.Trim("east_gold", t.Lay("tsuki_lining", c.body, p), 0.f, 1.f, 1.f, 1.f, 0.3f, 20); }
		// Wings of stiff cloth over the shoulders.
		const Shell wing = Pauldron(t, s, "tsuki_coat", -0.34f, 0.24f, 76.f, 3.4f, 7.4f, -6.f, [](float u, float a, float r) { return r + 0.5f * std::cos(a * kDeg * 6.f) * u; }, 0.6f, 9, 26); t.Trim("east_gold", wing, 1.f, 0.f, 1.f, 1.f, 0.48f, 28); t.Trim("east_gold", wing, 0.84f, 0.02f, 0.84f, 0.98f, 0.22f, 28, 0.1f);
		const Shell guard = Sode(t, s, 0.02f, 0.94f, 9.0f, 11.2f, -0.5f, 1.2f); Laced(t, guard, 0.f, 1.f, 0.f, 1.f, 5, kTsuki);
		Pauldron(t, s, "east_mail", 0.14f, 0.96f, 180.f, 0.5f, 0.5f, 0.f, nullptr, 0.3f, 8, 26);
		for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); const Shell k = Tasset(t, s, 107.f, 69.f + 1.5f * f, 3.f + 59.f * f, 57.f + 59.f * f, 1.7f, 4.8f); Laced(t, k, 0.02f, 1.f, 0.f, 1.f, 5, kTsuki); }
		// Ranks: crests on the wings, a layer of gilded boards, and a cloud of gold on the coat.
		Moon(t, At("east_gold", 1), wing, 0.5f, 0.5f, 0.4f, 3.0f, 0.5f, 90.f); t.Studs(At("east_gold", 1), wing, 0.92f, 0.06f, 0.92f, 0.94f, 11, 0.55f);
		const Shell over = Sode(t, s, -0.04f, 0.40f, 10.2f, 12.0f, -0.5f, 1.8f); Lacing g = kTsuki; static const std::string q1 = At("tsuki_gilt", 2), q2 = At("tsuki_coat", 2), q4 = At("east_gold", 2); g.board = q1.c_str(); g.lace = q2.c_str(); g.edge = q4.c_str(); g.trim = q4.c_str(); g.cross = q2.c_str(); g.last = false; Laced(t, over, 0.f, 1.f, 0.f, 1.f, 2, g); Tassel(t, At("tsuki_mane", 2), At("east_gold", 2), guard.At(0.08f, 0.5f) + Vec3(0.f, e * 2.4f, 0.f), {0.f, e * 0.2f, -1.f}, 16.f, 0.9f, guard.Hang(0.3f, 0.5f));
		for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); Inlay(t, At("east_gold", 3), c.body, 0.80f - 0.10f * f, h(0.20f + 0.085f * f), 0.5f, 3, 24, [f](float u, float w) { const float a = (400.f * w - 60.f) * kDeg, r = (4.8f - 0.7f * f) * (1.f - 0.78f * w) + 1.1f * (u - 0.5f) * std::sin(0.2f + 2.8f * w); return Vec2{r * std::cos(a), r * std::sin(a)}; }); }
	}
	const float mid = 0.47f; Moon(t, "east_gold", c.body, mid, 0.5f, 0.5f, 11.8f, 0.40f, -90.f); Hoop(t, "east_gold", c.body, mid, 0.5f, 0.45f, 14.2f, 0.8f); for (const float y : {-4.2f, 0.f, 4.2f}) { Inlay(t, "east_gold", c.body, mid - 0.04f, 0.5f, 0.5f, 5, 5, [y](float u, float w) { const float a = 2.f * u - 1.f, b = 2.f * w - 1.f; return Vec2{y + 1.35f * b * std::sqrt(std::max(0.f, 1.f - a * a * 0.5f)), 1.6f - 0.25f * y * y * 0.1f + 1.35f * a * std::sqrt(std::max(0.f, 1.f - b * b * 0.5f))}; }); }
	t.Trim("east_gold", c.body, 0.92f, 0.f, 0.92f, 1.f, 0.30f, 70, 0.1f);
}
void TsukiArms(Tailor& t, int s)
{
	Bracer(t, s, "tsuki_coat", 0.20f, 1.02f, 0.4f); Bracer(t, s, "east_mail", 0.24f, 0.98f, 0.75f);
	Tailor ghost(t.on, 0); Winding w; w.path = ForeRings(t, s, 0.20f, 1.0f, 12); w.over = OverFore | OverWrist; w.side = s; w.cols = 40; w.rows = 12; w.lift = 1.1f; w.thick = 0.f; w.follow = OverFore; w.shape = [](float u, float, float r) { return std::max(r, Lerp(5.9f, 4.7f, u)); }; const Shell g = ghost.Wind("ghost", w);
	Board(t, "east_lacquer", "east_gold", g, 0.10f, 0.95f, 0.30f, 0.70f, 0.4f, 0.34f, 10, 18, 0.5f); for (const float h : {0.40f, 0.5f, 0.60f}) { t.Trim("east_gold", g, 0.13f, h, 0.92f, h, 0.24f, 14, 0.85f); } for (const float q : {0.05f, 0.975f}) { t.Trim("tsuki_lace", g, q, 0.f, q, 1.f, 0.62f, 36, 0.3f); }
	const Shell hand = HandBack(t, s, "tsuki_gilt", 1.27f, 58.f, 0.55f, 0.5f); t.Trim("east_gold", hand, 1.f, 0.f, 1.f, 1.f, 0.26f, 14);
	const Limb3 l = LimbOf(*t.on.ren, s); const Vec3 back = Norm(Norm(l.elbow - l.shoulder) - Norm(l.wrist - l.elbow)), x = Norm(Cross(back, Vec3(0.f, 0.f, 1.f))); t.Solid("tsuki_gilt", {{x, Cross(back, x), back}, l.elbow + back * 5.9f}, Bone(s < 0 ? 19 : 20), [&](Builder& b) { b.Lathe(Mat::Gold, {}, {{4.4f, -2.0f}, {4.3f, -1.2f}, {3.4f, 0.2f}, {1.8f, 1.0f}, {0.f, 1.3f}}, t.lod == 0 ? 20 : 10); });
	t.Studs(At("east_gold", 1), g, 0.16f, 0.33f, 0.16f, 0.67f, 7, 0.5f); t.Studs(At("east_gold", 1), g, 0.89f, 0.33f, 0.89f, 0.67f, 6, 0.5f); Moon(t, At("east_gold", 2), g, 0.50f, 0.5f, 1.25f, 2.9f, 0.5f, 90.f); Board(t, At("tsuki_gilt", 2).c_str(), At("east_gold", 2).c_str(), g, 0.14f, 0.32f, 0.36f, 0.64f, 1.0f, 0.3f, 3, 12, 0.4f);
	for (const float h : {0.36f, 0.5f, 0.64f}) { const Vec3 o = g.Out(0.12f, h); t.Blade(At("east_gold", 3), {g.At(0.14f, h) + o * 1.0f, g.At(0.04f, h) + o * 2.0f, g.At(0.f, h) + o * 3.0f - Norm(l.wrist - l.elbow) * 4.2f}, [](float q) { return 2.6f * (1.f - q * q) + 0.1f; }, o, 0.4f, g.Hang(0.1f, h)); }
}
void TsukiFeet(Tailor& t)
{
	t.Tuck("tsuki_coat", Taper); Boots(t, "tsuki_coat", "east_straw", 0.3f);
	for (const int s : {-1, 1})
	{
		Greave(t, s, "tsuki_coat", 0.14f, 0.94f, -180.f, 180.f, 0.15f); const Shell g = Greave(t, s, "east_lacquer", 0.17f, 0.93f, -112.f, 112.f, 0.9f, [](float u, float a, float r) { return std::max(r, 7.1f) + 0.7f * std::pow(1.f - u, 2.f) + 1.0f * Hump(a, 12.f); }, 0.8f, 12, 40);
		for (const float h : {0.24f, 0.37f, 0.5f, 0.63f, 0.76f}) { t.Trim("east_gold", g, 0.02f, h, 0.98f, h, 0.24f, 16, 0.1f); } for (const float v : {0.f, 1.f}) { t.Trim("east_gold", g, v, 0.f, v, 1.f, 0.38f, 32); } for (const float h : {0.f, 1.f}) { t.Trim("east_gold", g, 0.f, h, 1.f, h, 0.30f, 16); }
		const Shell k = Knee(t, s, "tsuki_gilt", 8.8f, 78.f, 2.0f, 1.0f, 0.8f); for (const float v : {0.04f, 0.96f}) { t.Trim("east_gold", k, v, 0.f, v, 1.f, 0.36f, 20); } Moon(t, "east_lacquer", k, 0.5f, 0.5f, 0.35f, 3.4f, 0.5f, 90.f);
		Ties(t, "tsuki_lace", Greave(t, s, "tsuki_coat", 0.15f, 0.935f, -180.f, 180.f, 0.25f, nullptr, 0.f, 6), {0.20f, 0.84f}, 0.55f, 1.15f); Waraji(t, s, "tsuki_lace", 0.52f);
		t.Studs(At("east_gold", 1), g, 0.08f, 0.06f, 0.08f, 0.94f, 11, 0.5f); Board(t, At("tsuki_gilt", 2).c_str(), At("east_gold", 2).c_str(), g, 0.20f, 0.84f, 0.42f, 0.58f, 0.8f, 0.3f, 8, 8, 0.5f);
		for (const float h : {0.22f, 0.5f, 0.78f}) { const Vec3 o = k.Out(0.1f, h); t.Blade(At("east_gold", 3), {k.At(0.12f, h) + o * 0.3f, k.At(0.02f, h) + o * 0.9f + Vec3(0.f, 0.f, 1.2f), k.At(0.f, h) + o * 2.2f + Vec3(0.f, 0.f, h == 0.5f ? 5.6f : 3.6f)}, [](float q) { return 3.4f * (1.f - q * q) + 0.1f; }, o, 0.4f, k.Hang(0.2f, h)); }
	}
}
} // namespace

void SewYoroi(Tailor& t, ArmorSet s, GearSlot g)
{
	struct Hand { void (*head)(Tailor&); void (*chest)(Tailor&); void (*arm)(Tailor&, int); void (*feet)(Tailor&); };
	const Hand h = s == ArmorSet::Benikura ? Hand{BeniHead, BeniChest, BeniArms, BeniFeet} : Hand{TsukiHead, TsukiChest, TsukiArms, TsukiFeet};
	switch (g) { case GearSlot::Head: h.head(t); break; case GearSlot::Chest: h.chest(t); break; case GearSlot::Bracers: h.arm(t, -1); h.arm(t, 1); break; default: h.feet(t); break; }
}
} // namespace ab
