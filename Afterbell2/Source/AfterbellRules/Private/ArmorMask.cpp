// The two who wear another face: Onigara, the demon with horns, and Shirabi, the white fox of the shrine.
#include "Lamellar.h"

namespace ab
{
namespace
{
// --- Onigara ------------------------------------------------------------------------------------------------------------
const Lacing kOni{"oni_plate", "oni_cord", nullptr, "east_iron", nullptr, 1.9f, 0.5f, 1.5f, 0.4f, false, true};
/** The face of a demon: brows like knots, a flat nose, cheeks like fists. Its eyes are holes. */
void OniHead(Tailor& t)
{
	Tailor::Cap c; c.over = OverSkull | OverHair; c.l0 = -38.f; c.lift = 0.4f; c.cols = 44; c.rows = 14; c.span = [](float l, float& a0, float& a1) { a0 = Lerp(70.f, 0.f, Smooth(14.f, 26.f, l)); a1 = 360.f - a0; }; c.shape = [](float, float, float r) { return std::min(r, 12.4f); }; c.thick = 0.f; t.Dome("oni_cloth", c);
	const Vec3 at{5.2f, 0.f, 168.f}; Tailor::Leaf f; f.rows = 46; f.cols = 62; f.thick = 0.9f; const auto low = [](float a) { return 152.6f + 7.5f * Smooth(36.f, 84.f, std::fabs(a)); }; const auto high = [](float a) { return 185.5f - 6.0f * Smooth(30.f, 92.f, std::fabs(a)); };
	const auto eye = [](float q, float z) { const float dx = (q - 25.f) / 9.5f, dz = (z - 171.6f - 0.09f * (q - 25.f)) / 2.0f; return dx * dx + dz * dz; };
	f.at = [=](float u, float h)
	{
		const float a = Lerp(-96.f, 96.f, h), q = std::fabs(a), z = Lerp(high(a), low(a), u); float r = Oval(a, 14.3f, 12.2f); r -= 2.6f * Smooth(177.f, 187.f, z); r -= 2.0f * Smooth(157.f, 151.f, z);
		// Brows that meet in a knot and climb at the temples.
		const float brow = 175.4f + 3.4f * Smooth(8.f, 46.f, q) - 1.1f * Hump(q, 9.f); r += 2.7f * Hump(z - brow, 1.9f) * Smooth(66.f, 34.f, q); r += 1.0f * Hump(q, 7.f) * Hump(z - 177.5f, 3.f); r += 0.55f * std::sin((z - 178.f) * 1.9f) * Smooth(177.f, 179.f, z) * Smooth(184.f, 182.f, z) * Smooth(44.f, 20.f, q);
		// A broad nose with wide wings, cheekbones, and folds around the mouth.
		r += 3.4f * Hump(q, 8.5f) * Smooth(174.f, 167.6f, z) * Smooth(164.2f, 166.0f, z); r += 1.9f * Hump(q - 11.f, 5.f) * Hump(z - 166.8f, 1.7f); r += 2.1f * Hump(q - 41.f, 13.f) * Hump(z - 166.9f, 3.0f); r += 1.0f * std::sin((q - 24.f) * 0.34f + (z - 160.f) * 0.55f) * Smooth(26.f, 36.f, q) * Smooth(72.f, 54.f, q) * Smooth(167.f, 163.f, z) * Smooth(153.f, 156.f, z);
		const float mid = 160.3f + 2.2f * (q / 36.f) * (q / 36.f), w = std::sqrt(Clamp01(1.f - std::pow(q / 38.f, 2.f))); r += 1.2f * (Hump(z - mid - 2.9f, 0.9f) + Hump(z - mid + 2.9f, 0.9f)) * w; r -= 2.6f * Hump(z - mid, 2.1f) * w; r += 1.5f * Hump(q, 15.f) * Hump(z - 154.8f, 1.6f);
		r -= 2.4f * Smooth(1.15f, 0.6f, eye(q, z)); return Turned(a, r, z, at);
	};
	f.dark = [=](float u, float h) { const float a = Lerp(-96.f, 96.f, h), q = std::fabs(a), z = Lerp(high(a), low(a), u), mid = 160.3f + 2.2f * (q / 36.f) * (q / 36.f); return (1.f - 0.95f * Smooth(1.2f, 0.7f, eye(q, z))) * (1.f - 0.75f * Hump(z - mid, 1.7f) * (q < 37.f ? 1.f : 0.f)) * (0.86f + 0.14f * std::sin(z * 1.2f)); };
	f.out = [at](const Vec3& p) { return Flat(p - at) + Vec3(0.f, 0.f, 0.25f * (p.z - 168.f)); }; f.hang = [](float, float, const Vec3&) { return Skull(); }; const Shell face = t.Skin("oni_face", f); t.Trim("east_gold", face, 0.f, 0.f, 0.f, 1.f, 0.42f, 48); t.Trim("east_gold", face, 1.f, 0.f, 1.f, 1.f, 0.38f, 48);
	// What looks out of the holes, and the mouth full of teeth.
	for (const float s : {-1.f, 1.f})
	{
		const Vec3 o = Turned(s * 25.f, 12.9f, 171.6f, at), n = Norm(Flat(o - at)); t.Solid("east_lacquer", {{n, {-n.y, n.x, 0.f}, {0.f, 0.f, 1.f}}, o - n * 0.9f}, Skull(), [&](Builder& b) { b.Ball(Mat::Bronze, {}, {1.0f, 2.3f, 1.7f}, t.lod == 0 ? 14 : 8, 8); }); t.Solid("east_gold", {{n, {-n.y, n.x, 0.f}, {0.f, 0.f, 1.f}}, o + n * 0.02f}, Skull(), [&](Builder& b) { b.Ball(Mat::Gold, {}, {0.5f, 0.95f, 0.95f}, t.lod == 0 ? 12 : 6, 6); });
		// Horns: out of the brow, outward, back and up.
		const auto p = [&](float x, float y, float z) { return Vec3(x, s * y, z); }; const std::vector<Vec3> way = Curve3({p(14.8f, 6.2f, 180.0f), p(17.6f, 9.0f, 184.5f), p(18.4f, 13.2f, 191.f), p(15.6f, 16.0f, 199.f), p(10.4f, 15.6f, 207.f)}, 22); t.Horn("east_bone", way, 3.0f, 0.18f, Skull(), 12);
		for (int i = 0; i < 6; ++i) { const size_t k = static_cast<size_t>(1 + 2 * i); const Vec3 d = Norm(way[k + 1] - way[k - 1]), x = Norm(Cross(d, Vec3(0.f, 0.f, 1.f))); Loop(t, "east_bone", {{x, Cross(d, x), d}, way[k]}, Lerp(3.0f, 0.18f, static_cast<float>(k) / 22.f) + 0.05f, 0.24f, Skull()); } { const Vec3 d = Norm(way[1] - way[0]), x = Norm(Cross(d, Vec3(0.f, 0.f, 1.f))); Loop(t, "east_gold", {{x, Cross(d, x), d}, way[0] + d * 0.4f}, 3.1f, 0.6f, Skull()); }
		// Tusks up from the lower jaw, fangs down from the upper one.
		const Vec3 j = Turned(s * 24.f, 13.3f, 158.9f, at), g = Norm(Flat(j - at)); t.Horn("east_bone", Curve3({j - g * 0.6f, j + g * 1.0f + Vec3(0.f, s * 0.5f, 2.2f), j + g * 1.0f + Vec3(0.f, s * 1.3f, 5.2f), j + g * 0.1f + Vec3(0.f, s * 1.5f, 7.6f)}, 10), 0.95f, 0.10f, Skull(), 8); const Vec3 k = Turned(s * 14.f, 13.6f, 163.0f, at); t.Horn("east_bone", {k, k + Vec3(0.3f, 0.f, -1.7f), k + Vec3(0.1f, 0.f, -3.3f)}, 0.66f, 0.08f, Skull(), 7);
	}
	for (int row = 0; row < 2 && t.lod < 2; ++row) { for (int i = -4; i <= 4; ++i) { const float a = 5.4f * static_cast<float>(i), z = 160.3f + 2.2f * (a / 36.f) * (a / 36.f) + (row ? -1.3f : 1.3f); const Vec3 p = Turned(a, Oval(a, 13.0f, 11.2f), z, at), o = Norm(Flat(p - at)); t.Solid("east_gold", {{o, {-o.y, o.x, 0.f}, {0.f, 0.f, 1.f}}, p}, Skull(), [](Builder& b) { b.Bevel(Mat::Gold, {}, {0.4f, 0.56f, 0.95f}, {}, 0.2f); }); } }
	// A wild mane, red, from the brow over the head and down the neck.
	Tailor ghost(t.on, 0); Tailor::Cap m; m.over = OverSkull; m.l0 = -44.f; m.l1 = 90.f; m.lift = 0.f; m.cols = 48; m.rows = 20; m.thick = 0.f; m.at = {3.6f, 0.f, 172.f}; m.shape = [](float, float, float) { return 13.0f; }; const Shell scalp = ghost.Dome("ghost", m); const int n = t.lod == 0 ? 1 : t.lod == 1 ? 2 : 4;
	for (int i = 0; i < 380; i += n)
	{
		const float k = (static_cast<float>(i) + 0.5f) / 380.f, turn = 360.f * std::fmod(static_cast<float>(i) * 0.61803f, 1.f), l = Lerp(-34.f, 84.f, std::pow(k, 0.9f)), a = Wrap180(turn), q = std::fabs(a); if (q < Lerp(88.f, 40.f, Smooth(14.f, 60.f, l))) { continue; }
		const Vec3 p = scalp.At(Clamp01((l + 44.f) / 134.f), turn / 360.f), o = Norm(p - m.at); const float wild = std::sin(static_cast<float>(i) * 12.9f), wild2 = std::cos(static_cast<float>(i) * 7.3f); t.Grow("oni_mane", {p - o * 0.8f, Norm(o * 0.75f + Vec3(-0.55f, 0.18f * wild, -0.45f + 0.22f * wild2)), o, 16.f + 4.5f * wild, 3.3f * std::sqrt(static_cast<float>(n)), 74.f, 0.20f, 0.3f, 0.f, 6, Blend(Skull(), Bone(16), 0.25f * Smooth(165.f, 158.f, p.z)), static_cast<uint8_t>(185.f + 45.f * wild2)});
	}
	// Ranks: gilded brows, a collar of bone, and a third horn with fire behind the eyes.
	for (const float s : {-1.f, 1.f}) { std::vector<Vec3> ridge; for (int i = 0; i <= 12; ++i) { const float q = Lerp(9.f, 60.f, static_cast<float>(i) / 12.f), z = 175.4f + 3.4f * Smooth(8.f, 46.f, q); ridge.push_back(Turned(s * q, Oval(q, 14.3f, 12.2f) + 2.9f, z + 0.5f, at)); } t.Horn(At("east_gold", 1), ridge, 0.75f, 0.25f, Skull(), 7); for (int i = 0; i < 3; ++i) { const Vec3 o = Turned(s * (84.f - 11.f * static_cast<float>(i)), 13.2f, 163.f - 1.5f * static_cast<float>(i), at); t.Horn(At("east_bone", 2), Curve3({o, o + Norm(Flat(o - at)) * 2.5f + Vec3(0.f, 0.f, -2.5f), o + Norm(Flat(o - at)) * 2.0f + Vec3(0.f, 0.f, -7.f + static_cast<float>(i))}, 8), 1.2f, 0.1f, Skull(), 8); } Loop(t, At("east_gold", 2), {Mat3::From({90.f, 0.f, 0.f}), Turned(s * 92.f, 13.6f, 168.f, at)}, 2.6f, 0.42f, Skull());
		const Vec3 o = Turned(s * 25.f, 13.0f, 171.6f, at), e = Norm(Flat(o - at)); t.Solid(At("fit_light", 3), {{e, {-e.y, e.x, 0.f}, {0.f, 0.f, 1.f}}, o + e * 0.25f}, Skull(), [](Builder& b) { b.Ball(Mat::Gold, {}, {0.5f, 0.80f, 0.80f}, 10, 6); }); }
	t.Horn(At("east_bone", 3), Curve3({{17.6f, 0.f, 181.f}, {20.8f, 0.f, 185.f}, {21.6f, 0.f, 191.f}, {19.0f, 0.f, 197.5f}}, 14), 2.2f, 0.14f, Skull(), 10); Loop(t, At("east_gold", 3), {Mat3::From({-50.f, 0.f, 0.f}), {18.0f, 0.f, 181.5f}}, 2.3f, 0.5f, Skull());
}
void Spike(Tailor& t, const std::string& bone, const std::string& ring, const Vec3& at, const Vec3& way, float length, float r, const Pull& p) { const Vec3 d = Norm(way), x = Norm(Cross(d, std::fabs(d.z) < 0.9f ? Vec3(0.f, 0.f, 1.f) : Vec3(1.f, 0.f, 0.f))); t.Horn(bone, {at - d * 0.6f, at + d * (length * 0.35f), at + d * (length * 0.7f) + Vec3(0.f, 0.f, length * 0.05f), at + d * length + Vec3(0.f, 0.f, length * 0.16f)}, r, 0.06f, p, 9); if (!ring.empty()) { Loop(t, ring, {{x, Cross(d, x), d}, at + d * 0.1f}, r + 0.1f, 0.35f, p); } }
void OniChest(Tailor& t)
{
	Jacket(t, "oni_cloth", "oni_plate", 0.15f); Sash(t, "oni_cloth", "fit_hide", 0.2f, false); Mantle(t, "oni_cloth", 160.f, [](float) { return 149.f; }, 0.f, 360.f, 0.8f, 2.0f, 0, 0.f, OverTorso | OverFace, 0.5f, 8, 48);
	const float top = 150.f, low = 106.f; const auto v = [=](float z) { return (top - z) / (top - low); };
	// A barrel of four broad hoops, riveted, and ropes that hold them.
	const Shell body = Trunk(t, top, low, 1.6f, [](float u, float a, float r) { const float c = std::cos(a * kDeg); return std::max(r, 12.f) + 3.4f * std::pow(std::max(0.f, std::sin(Clamp01(u) * kPi)), 0.8f) * (0.55f + 0.45f * c * c); });
	const auto hoop = [&](float z0, float z1, float a0, float a1, int cols) { Tailor::Patch p; p.v0 = v(z0); p.v1 = v(z1); p.h0 = Round(a0); p.h1 = Round(a1); p.rows = 6; p.cols = cols; p.thick = 1.0f; p.off = [](float u, float) { return 0.5f + 1.1f * std::sin(u * kPi * 0.9f + 0.15f); }; t.Lay("oni_plate", body, p); t.Trim("east_iron", body, v(z1) - 0.01f, Round(a0), v(z1) - 0.01f, Round(a1), 0.5f, cols, 0.9f); t.Studs("east_iron", body, v(z0) + 0.05f, Round(a0 + 6.f), v(z0) + 0.05f, Round(a1 - 6.f), cols / 4, 0.95f); };
	hoop(149.f, 139.5f, -44.f, 44.f, 20); hoop(150.f, 139.5f, 132.f, 228.f, 20); hoop(140.5f, 130.f, -52.f, 52.f, 24); hoop(140.5f, 130.f, 128.f, 232.f, 24); hoop(131.f, 118.5f, -90.f, 270.f, 72); hoop(119.5f, 107.f, -90.f, 270.f, 72);
	for (const float a : {-34.f, 0.f, 34.f, 146.f, 180.f, 214.f}) { for (int i = 0; i < 3; ++i) { const float z0 = 142.f - 11.5f * static_cast<float>(i); for (const float w : {-1.f, 1.f}) { t.Trim("oni_cord", body, v(z0), Round(a - 4.f * w), v(z0 - 6.5f), Round(a + 4.f * w), 0.62f, 8, 1.9f); } } }
	// The face on the belt, and the rope it hangs from.
	Winding w; w.path = Level(109.f, 101.f, 7); w.over = OverTorso | OverSash | OverLegs; w.cols = 60; w.rows = 7; w.lift = 2.4f; w.thick = 0.f; w.follow = OverSash | OverTorso; Tailor ghost(t.on, 0); const Shell waist = ghost.Wind("ghost", w); for (const float q : {0.12f, 0.52f, 0.92f}) { t.Trim("oni_cord", waist, q, 0.f, q, 1.f, 1.5f, 64); }
	Crest(t, "east_gold", waist, 0.5f, 0.5f, 5.2f, 1.6f, 9); for (const float s : {-1.f, 1.f}) { Spike(t, "east_bone", "", waist.At(0.2f, 0.5f) + Vec3(2.2f, s * 2.6f, 2.4f), {0.5f, s * 0.7f, 0.9f}, 5.5f, 0.9f, waist.Hang(0.5f, 0.5f)); }
	// Fur at the collar, thick, over both shoulders.
	const Shell ruff = Mantle(t, "oni_fur", 160.f, [](float a) { return 147.f - 2.f * std::fabs(std::cos(a * kDeg)); }, 0.f, 360.f, 1.6f, 2.2f, 0, 0.f, OverTorso | OverSleeve, 0.5f, 10, 56); Fur(t, "oni_fur", ruff, 0.06f, 0.98f, 6, 0.f, 1.f, 46, 8.4f, 2.7f, 24.f);
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s); const Pull sh = Bone(s < 0 ? 17 : 18);
		// Three great plates on each shoulder, like the back of a beetle, with spikes.
		Pauldron(t, s, "east_mail", 0.10f, 0.98f, 180.f, 0.4f, 0.5f, 0.f, nullptr, 0.3f, 8, 26);
		for (int i = 2; i >= 0; --i) { const float f = static_cast<float>(i); const Shell p = Pauldron(t, s, "oni_plate", -0.24f + 0.27f * f, 0.20f + 0.27f * f, 78.f - 4.f * f, 4.0f - 1.0f * f, 5.6f - 1.2f * f, -4.f, [](float u, float a, float r) { return r + 0.9f * std::sin(u * kPi) + 0.7f * Hump(a + 4.f, 10.f); }, 1.1f, 8, 24); t.Trim("east_iron", p, 1.f, 0.f, 1.f, 1.f, 0.55f, 28); t.Trim("oni_cord", p, 0.84f, 0.02f, 0.84f, 0.98f, 0.55f, 28, 0.2f); t.Studs("east_iron", p, 0.45f, 0.10f, 0.45f, 0.90f, 7, 0.9f);
			if (i < 2) { for (const float h : {0.5f}) { Spike(t, "east_bone", "east_iron", p.At(0.5f, h), p.Out(0.5f, h) + Vec3(0.f, 0.f, 0.35f), 8.5f - 2.f * f, 1.7f, Blend(sh, Bone(s < 0 ? 3 : 6), 0.3f * f)); } } for (const float h : {0.24f, 0.76f}) { Spike(t, At("east_bone", 2), At("east_gold", 2), p.At(0.5f, h), p.Out(0.5f, h) + Vec3(0.f, 0.f, 0.35f), 6.5f - 1.5f * f, 1.3f, Blend(sh, Bone(s < 0 ? 3 : 6), 0.3f * f)); } t.Trim(At("east_gold", 1), p, 0.98f, 0.02f, 0.98f, 0.98f, 0.5f, 28, 0.4f); }
		for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); const Shell k = Tasset(t, s, 104.f, 68.f + 2.f * f, 4.f + 59.f * f, 55.f + 60.f * f, 2.4f, 6.0f); Lacing l = kOni; Laced(t, k, 0.02f, 1.f, 0.f, 1.f, 3, l); t.Trim("east_iron", k, 1.f, 0.f, 1.f, 1.f, 0.6f, 18, 0.6f); t.Studs(At("east_gold", 1), k, 0.94f, 0.12f, 0.94f, 0.88f, 4, 0.9f); }
		// The last rank: horns on the back, from the shoulder blades.
		t.Horn(At("east_bone", 3), Curve3({{-12.f, e * 9.f, 143.f}, {-20.f, e * 12.f, 149.f}, {-25.f, e * 17.f, 159.f}, {-24.f, e * 21.f, 171.f}}, 14), 2.6f, 0.15f, Bone(1), 11); t.Horn(At("east_bone", 3), Curve3({{-13.5f, e * 7.f, 130.f}, {-21.f, e * 10.f, 134.f}, {-26.f, e * 14.f, 141.f}, {-26.5f, e * 17.f, 150.f}}, 12), 2.1f, 0.15f, Bone(1), 11); Loop(t, At("east_gold", 3), {Mat3::From({55.f, 0.f, 0.f}), {-14.f, e * 9.6f, 144.4f}}, 2.7f, 0.5f, Bone(1));
	}
	Crest(t, At("east_gold", 2), body, v(125.f), Round(0.f), 4.6f, 2.0f, 8); Crest(t, At("fit_light", 3), body, v(125.f), Round(0.f), 1.5f, 2.9f);
}
void OniArms(Tailor& t, int s)
{
	Bracer(t, s, "oni_cloth", 0.18f, 1.02f, 0.4f); Winding w; w.path = ForeRings(t, s, 0.20f, 1.0f, 12); w.over = OverFore | OverWrist; w.side = s; w.cols = 34; w.rows = 12; w.lift = 1.4f; w.thick = 1.0f; w.follow = OverFore; w.shape = [](float u, float a, float r) { return std::max(r, 5.4f) + 1.8f * std::pow(1.f - u, 1.5f) + 0.7f * std::pow(u, 3.f) + 0.5f * Hump(a, 12.f); }; const Shell g = t.Wind("oni_plate", w);
	for (const float v : {0.02f, 0.36f, 0.68f, 0.98f}) { t.Trim("east_iron", g, v, 0.f, v, 1.f, 0.6f, 36, 0.1f); } for (const float v : {0.14f, 0.84f}) { t.Trim("oni_cord", g, v, 0.f, v, 1.f, 0.8f, 36, 0.3f); }
	const Limb3 l = LimbOf(*t.on.ren, s); const Vec3 back = Norm(l.elbow - l.wrist); for (int i = 0; i < 3; ++i) { const float v = 0.19f + 0.33f * static_cast<float>(i); Spike(t, "east_bone", "east_iron", g.At(v, 0.5f), g.Out(v, 0.5f) + back * 0.45f, 7.5f - 1.2f * static_cast<float>(i), 1.35f, g.Hang(v, 0.5f)); for (const float h : {0.37f, 0.63f}) { Spike(t, At("east_bone", 2), At("east_gold", 2), g.At(v, h), g.Out(v, h) + back * 0.45f, 5.5f - static_cast<float>(i), 1.1f, g.Hang(v, h)); } }
	const Shell hand = HandBack(t, s, "oni_plate", 1.28f, 64.f, 0.6f, 0.6f); t.Studs("east_iron", hand, 0.9f, 0.12f, 0.9f, 0.88f, 4, 1.0f); t.Trim("east_iron", hand, 0.55f, 0.f, 0.55f, 1.f, 0.4f, 12, 0.1f);
	for (const float v : {0.02f, 0.98f}) { t.Trim(At("east_gold", 1), g, v, 0.f, v, 1.f, 0.5f, 36, 0.5f); } const Shell cuff = Bracer(t, s, "oni_fur", 0.10f, 0.22f, 1.6f, nullptr, 0.4f, 5); Fur(t, "oni_fur", cuff, 0.2f, 0.95f, 2, 0.f, 1.f, 18, 5.5f, 2.2f, 26.f);
	for (const float h : {0.3f, 0.5f, 0.7f}) { Spike(t, At("east_bone", 3), At("east_gold", 3), hand.At(0.92f, h) + hand.Out(0.92f, h) * 0.5f, hand.Out(0.92f, h) * 0.5f - back, 6.0f, 0.8f, Bone(s < 0 ? 5 : 8)); }
}
void OniFeet(Tailor& t)
{
	t.Tuck("oni_cloth", Taper); Boots(t, "oni_plate", "rubber", 0.3f);
	for (const int s : {-1, 1})
	{
		Greave(t, s, "oni_cloth", 0.14f, 0.94f, -180.f, 180.f, 0.15f); const Shell g = Greave(t, s, "oni_plate", 0.20f, 0.95f, -180.f, 180.f, 1.0f, [](float u, float a, float r) { return std::max(r, 7.3f) + 1.0f * std::pow(1.f - u, 2.f) + 1.3f * u * u * u + 1.1f * Hump(a, 13.f); }, 1.1f, 12, 36);
		for (const float v : {0.02f, 0.5f, 0.98f}) { t.Trim("east_iron", g, v, 0.f, v, 1.f, 0.6f, 36, 0.1f); } for (const float v : {0.26f, 0.74f}) { t.Trim("oni_cord", g, v, 0.f, v, 1.f, 0.85f, 36, 0.3f); } t.Studs("east_iron", g, 0.40f, 0.05f, 0.40f, 0.95f, 9, 0.9f); Fur(t, "oni_fur", g, 0.0f, 0.06f, 2, 0.f, 1.f, 22, 7.0f, 2.5f, 24.f);
		const Shell k = Knee(t, s, "oni_plate", 9.f, 78.f, 2.6f, 1.2f, 1.1f); for (const float v : {0.05f, 0.95f}) { t.Trim("east_iron", k, v, 0.03f, v, 0.97f, 0.5f, 18); } Spike(t, "east_bone", "east_iron", k.At(0.45f, 0.5f), {1.f, 0.f, 0.45f}, 6.8f, 1.6f, k.Hang(0.5f, 0.5f)); for (const float h : {0.24f, 0.76f}) { Spike(t, At("east_bone", 2), At("east_gold", 2), k.At(0.45f, h), k.Out(0.45f, h) + Vec3(0.f, 0.f, 0.35f), 5.0f, 1.2f, k.Hang(0.5f, h)); }
		// An iron shell over the foot, with three claws.
		const Pull foot = Bone(s < 0 ? 11 : 14); const Shell cap = Instep(t, s, 0.9f); Tailor::Patch p; p.v0 = 0.05f; p.v1 = 0.98f; p.h0 = 0.10f; p.h1 = 0.90f; p.rows = 10; p.cols = 18; p.thick = 0.8f; p.off = [](float u, float) { return 0.25f + 0.55f * std::fabs(std::sin(u * kPi * 3.f)); }; t.Lay("oni_plate", cap, p); for (const float h : {0.34f, 0.5f, 0.66f}) { Spike(t, "east_bone", "", cap.At(0.97f, h) + cap.Out(0.97f, h) * 0.1f, Vec3(1.f, (h - 0.5f) * 1.2f, -0.25f), 3.8f, 0.9f, foot); }
		t.Trim(At("east_gold", 1), g, 0.04f, 0.f, 0.04f, 1.f, 0.5f, 36, 0.6f); t.Trim(At("east_gold", 1), g, 0.96f, 0.f, 0.96f, 1.f, 0.5f, 36, 0.6f); for (int i = 0; i < 3; ++i) { const float v = 0.20f + 0.25f * static_cast<float>(i); Spike(t, At("east_bone", 3), At("east_gold", 3), g.At(v, 0.5f), {1.f, 0.f, 0.5f}, 5.5f - static_cast<float>(i), 1.1f, g.Hang(v, 0.5f)); }
	}
}

// --- Shirabi ------------------------------------------------------------------------------------------------------------
void ShiraHead(Tailor& t)
{
	t.Copy(Under::Hair, "hair", 0.f, [](Vec3& p, const Vec3&) { if (p.x > 6.f) { const float most = p.z > 176.f ? 10.5f - 0.25f * (p.z - 176.f) : 12.5f; p.x = 6.f + (p.x - 6.f) * std::min(1.f, (most - 6.f) / 11.f); if (p.z > 180.f) { p.z = 180.f + (p.z - 180.f) * 0.75f; } } return true; });
	// The mask of a fox: a narrow muzzle, long eyes, and a brow that runs up into the ears.
	const Vec3 at{5.6f, 0.f, 168.f}; Tailor::Leaf f; f.rows = 40; f.cols = 56; f.thick = 0.6f; const auto low = [](float a) { return 158.2f + 9.0f * Smooth(18.f, 74.f, std::fabs(a)); }; const auto high = [](float a) { return 184.0f - 3.0f * Hump(a, 12.f) - 7.0f * Smooth(46.f, 86.f, std::fabs(a)); };
	const auto eye = [](float q, float z) { const float dx = (q - 25.f) / 11.f, dz = (z - 171.5f - 0.13f * (q - 25.f)) / (1.55f * std::sqrt(Clamp01(1.05f - dx * dx)) + 0.05f); return std::fabs(dx) < 1.f ? std::fabs(dz) : 9.f; };
	f.at = [=](float u, float h)
	{
		const float a = Lerp(-86.f, 86.f, h), q = std::fabs(a), z = Lerp(high(a), low(a), u); float r = Oval(a, 13.3f, 11.0f); r -= 2.2f * Smooth(177.f, 186.f, z);
		// The muzzle: long between the eyes, pointed at its end, and cut away below.
		const float m = Smooth(175.f, 163.4f, z); r += 8.2f * Hump(a, Lerp(6.5f, 12.f, m)) * std::pow(m, 1.5f) * Smooth(157.5f, 161.6f, z); r += 1.0f * Hump(q - 44.f, 15.f) * Hump(z - 166.5f, 3.4f); r += 0.9f * Hump(z - 175.6f - 0.09f * q, 1.3f) * Smooth(54.f, 34.f, q) * Smooth(4.f, 12.f, q); r -= 0.9f * Smooth(1.25f, 0.8f, eye(q, z)); r -= 0.45f * Hump(z - 161.3f - 0.05f * q, 0.35f) * Smooth(40.f, 26.f, q);
		return Turned(a, r, z, at);
	};
	f.dark = [=](float u, float h) { const float a = Lerp(-86.f, 86.f, h), q = std::fabs(a), z = Lerp(high(a), low(a), u); return (1.f - 0.97f * Smooth(1.2f, 0.85f, eye(q, z))) * (1.f - 0.55f * Hump(z - 161.3f - 0.05f * q, 0.4f) * Smooth(40.f, 26.f, q)); };
	f.out = [at](const Vec3& p) { return Flat(p - at) + Vec3(0.f, 0.f, 0.3f * (p.z - 168.f)); }; f.hang = [](float, float, const Vec3&) { return Skull(); }; const Shell face = t.Skin("shira_mask", f); t.Trim("east_gold", face, 0.f, 0.f, 0.f, 1.f, 0.30f, 48); t.Trim("east_gold", face, 1.f, 0.f, 1.f, 1.f, 0.30f, 48);
	const auto spot = [&](float a, float z) { const float h = (a + 86.f) / 172.f, u = Clamp01((high(a) - z) / (high(a) - low(a))); return Vec2{u, h}; };
	const auto stroke = [&](const std::string& paint, std::vector<Vec2> way, float wide, float off) { Tailor::Patch p; p.rows = 3; p.cols = 16; p.thick = 0.f; p.shade = 235; p.off = [off](float, float) { return off; }; std::vector<Vec3> w3; for (const Vec2& q : way) { w3.push_back({q.x, q.y, 0.f}); } const std::vector<Vec3> c = Curve3(w3, 16); p.at = [=](float u, float h) { const size_t i = static_cast<size_t>(Clamp01(h) * 16.f + 0.5f); const Vec3 d = Norm(c[std::min<size_t>(i + 1, 16)] - c[i ? i - 1 : 0]); const float k = wide * (2.f * u - 1.f) * std::sin(0.12f + 2.9f * h); return spot(c[i].x - d.y * k * 4.6f, c[i].y + d.x * k); }; t.Lay(paint, face, p); };
	for (const float s : {-1.f, 1.f})
	{
		stroke("shira_paint", {{s * 12.f, 170.4f}, {s * 24.f, 169.4f}, {s * 36.f, 171.2f}, {s * 48.f, 174.8f}}, 0.55f, 0.10f); stroke("shira_paint", {{s * 15.f, 173.6f}, {s * 26.f, 174.0f}, {s * 38.f, 175.4f}, {s * 47.f, 177.6f}}, 0.42f, 0.10f);
		for (int i = 0; i < 3; ++i) { const float g = static_cast<float>(i); stroke("shira_paint", {{s * (34.f + 2.f * g), 166.8f - 1.8f * g}, {s * (48.f + 2.f * g), 167.0f - 1.3f * g}, {s * (62.f + g), 168.6f - 0.9f * g}}, 0.34f, 0.10f); }
		// Ears: a shell of white with red inside, a gilded edge.
		const auto p = [&](float x, float y, float z) { return Vec3(x, s * y, z); }; const Vec3 in = p(11.6f, 3.6f, 181.6f), out = p(7.4f, 10.6f, 179.0f), tip = p(6.0f, 11.6f, 197.5f);
		const auto ear = [&](const std::string& cloth, float big, float fwd, float thick) { Tailor::Leaf e; e.rows = 12; e.cols = 14; e.thick = thick; const Vec3 mid = Mix(in, out, 0.5f); e.at = [=](float u, float h) { const float w = 2.f * h - 1.f, k = big * std::pow(1.f - u, 0.72f) * (1.f + 0.35f * std::sin(u * kPi)); const Vec3 c = Mix(mid, tip, u * Lerp(0.90f, 1.f, big)), side = (out - in) * 0.5f; return c + side * (w * k) + Vec3(-3.2f * k * (1.f - w * w) + fwd, s * 1.0f * k * (1.f - w * w), 0.f); }; e.out = [](const Vec3&) { return Vec3(1.f, 0.f, 0.3f); }; e.hang = [](float, float, const Vec3&) { return Skull(); }; if (thick > 0.f) { e.dark = [](float u, float h) { return 0.75f + 0.25f * std::max(u, std::fabs(2.f * h - 1.f)); }; } return t.Skin(cloth, e); };
		const Shell e = ear("shira_mask", 1.f, 0.f, 0.5f); ear("shira_paint", 0.68f, 0.55f, 0.f); t.Trim("east_gold", e, 0.f, 0.f, 0.99f, 0.f, 0.24f, 14); t.Trim("east_gold", e, 0.f, 1.f, 0.99f, 1.f, 0.24f, 14);
		// Cords that hold it, with a bell at the temple. Their long ends are in Drape.cpp.
		const Vec3 k = face.At(0.42f, s > 0.f ? 0.985f : 0.015f) + p(-0.4f, 0.7f, 0.f); t.Horn("shira_red", Curve3({k, p(0.f, 11.9f, 173.5f), p(-6.f, 9.4f, 175.f), p(-9.6f, 3.f, 176.f), p(-10.2f, 0.f, 176.f)}, 14), 0.48f, 0.48f, Skull(), 6); t.Solid("east_gold", {{}, k + p(0.5f, 0.9f, -1.9f)}, Skull(), [&](Builder& b) { b.Ball(Mat::Gold, {}, {1.15f, 1.15f, 1.15f}, t.lod == 0 ? 12 : 6, 7); });
		// Ranks: tufts at the cheeks, gilded flames over the brow, and the small blue lights that follow foxes.
		for (int i = 0; i < 5; ++i) { const float g = static_cast<float>(i); const Vec3 o = face.At(0.55f + 0.09f * g, s > 0.f ? 0.97f : 0.03f); t.Grow(At("shira_fur", 1), {o, p(-0.9f, 0.55f, -0.10f - 0.14f * g), p(0.3f, 1.f, 0.2f), 9.5f - 0.7f * g, 2.7f, 18.f, 0.2f, 0.3f, 0.f, 6, Skull(), 220}); }
		for (int i = 0; i < 2; ++i) { const float g = static_cast<float>(i); stroke(At("east_gold", 2), {{s * (3.f + 5.f * g), 176.4f + 0.6f * g}, {s * (5.f + 7.f * g), 179.f + 0.2f * g}, {s * (2.5f + 9.f * g), 182.f}}, 0.55f, 0.14f); } Tassel(t, At("shira_red", 2), At("east_gold", 2), k + p(0.5f, 1.0f, -3.f), p(0.f, 0.08f, -1.f), 10.f, 0.75f, Skull());
		t.Solid(At("fit_light", 3), {{}, tip + Vec3(0.2f, 0.f, 1.4f)}, Skull(), [&](Builder& b) { b.Lathe(Mat::Gold, {}, {{0.f, -1.0f}, {0.9f, 0.f}, {0.8f, 0.9f}, {0.3f, 2.4f}, {0.f, 3.6f}}, t.lod == 0 ? 10 : 6); });
	}
	t.Solid("shira_paint", {{}, face.At(spot(0.f, 163.0f).x, 0.5f) + Vec3(0.1f, 0.f, 0.f)}, Skull(), [&](Builder& b) { b.Ball(Mat::Bronze, {}, {0.9f, 1.25f, 0.95f}, t.lod == 0 ? 12 : 6, 7); }); stroke("shira_paint", {{0.f, 176.5f}, {0.f, 178.8f}, {0.f, 181.f}}, 0.75f, 0.10f);
	Loop(t, At("east_gold", 3), {Mat3::From({78.f, 0.f, 0.f}), {-3.5f, 0.f, 186.f}}, 13.5f, 0.45f, Skull());
}
/** The twisted rope of a shrine, with folded slips of paper. */
void Rope(Tailor& t, const std::string& rope, const Shell& on, float v, float h0, float h1, float thick, float off)
{
	const int n = t.Detail(static_cast<int>(Girth(on, v, h0, h1) / 1.3f), 10); for (int strand = 0; strand < 3; ++strand) { std::vector<Vec3> p; std::vector<Pull> q; for (int i = 0; i <= n; ++i) { const float k = static_cast<float>(i) / static_cast<float>(n), h = Lerp(h0, h1, k), a = k * static_cast<float>(n) * 0.62f + 2.094f * static_cast<float>(strand), swell = thick * (0.62f + 0.38f * std::sin(k * kPi)); const Vec3 o = on.Out(v, h); p.push_back(on.At(v, h) + o * (off + swell * 0.55f * std::cos(a)) + Vec3(0.f, 0.f, swell * 0.55f * std::sin(a))); q.push_back(on.Hang(v, h)); } t.Horn(rope, p, thick * 0.62f, thick * 0.62f, {}, 7, [&q](float k) { return q[static_cast<size_t>(k * static_cast<float>(q.size() - 1) + 0.5f)]; }); }
}
void Shide(Tailor& t, const std::string& paper, const Vec3& at, const Vec3& out, float size, const Pull& p) { const Vec3 o = Norm(Flat(out)), side{-o.y, o.x, 0.f}; for (int i = 0; i < 4; ++i) { const float g = static_cast<float>(i), w = i % 2 ? -1.f : 1.f; const Vec3 c = at + Vec3(0.f, 0.f, -size * 0.27f * g) + side * (w * size * 0.13f) + o * (0.35f + 0.12f * g); t.Blade(paper, {c, c + Vec3(0.f, 0.f, -size * 0.17f) + o * 0.1f, c + Vec3(0.f, 0.f, -size * 0.34f)}, [size](float) { return size * 0.30f; }, o, 0.05f, p); } }
void ShiraChest(Tailor& t)
{
	Jacket(t, "shira_white", "shira_red", 0.2f); Sash(t, "shira_red", "shira_rope", 0.2f, false); Mantle(t, "shira_white", 160.f, [](float) { return 150.f; }, 0.f, 360.f, 0.7f, 1.8f, 0, 0.f, OverTorso | OverFace, 0.5f, 8, 48);
	const Coat c = Over(t, "shira_white", "shira_red", 15.f, 99.f, 1.2f, 2.0f, 10, 0.45f); t.Trim("shira_red", c.yoke, 0.995f, 0.f, 0.995f, 1.f, 0.38f, 60);
	// A red cord runs in and out of the cloth across the breast and the back, as at a shrine. On the back the sign of the fox's moon.
	for (int side = 0; side < 2; ++side) { const float h0 = side ? 0.60f : 0.02f, h1 = side ? 0.98f : 0.40f; for (int i = 0; i < 8; ++i) { const float a = Lerp(h0, h1, (static_cast<float>(i) + 0.12f) / 8.f), b = Lerp(h0, h1, (static_cast<float>(i) + 0.62f) / 8.f); t.Trim("shira_red", c.body, 0.20f, a, 0.20f, b, 0.5f, 5, 0.35f); } }
	Hoop(t, "shira_red", c.body, 0.42f, 0.5f, 0.35f, 7.6f, 0.9f); for (int i = 0; i < 3; ++i) { const float a = 90.f + 120.f * static_cast<float>(i); Inlay(t, "shira_red", c.body, 0.42f, 0.5f, 0.35f, 4, 14, [a](float u, float w) { const float k = (a + 84.f * w) * kDeg, r = 5.6f - 3.6f * w; const float q = 1.35f * std::sin(0.25f + 2.75f * (1.f - w)) * (u - 0.5f) * 2.f; return Vec2{(r + q) * std::cos(k), (r + q) * std::sin(k)}; }); }
	// The rope about his waist, thick in front, with its papers.
	Winding w; w.path = Level(108.f, 100.f, 7); w.over = OverTorso | OverSash; w.cols = 64; w.rows = 7; w.lift = 2.6f; w.thick = 0.f; w.follow = OverSash | OverTorso; Tailor ghost(t.on, 0); const Shell waist = ghost.Wind("ghost", w); Rope(t, "shira_rope", waist, 0.5f, 0.f, 1.f, 2.1f, 0.4f);
	for (const float h : {0.355f, 0.45f, 0.55f, 0.645f}) { Shide(t, "shira_paper", waist.At(0.72f, h) + waist.Out(0.7f, h) * 1.6f, waist.Out(0.7f, h), 15.f, Blend(waist.Hang(0.9f, h), Bone(h < 0.5f ? 9 : 12), 0.55f)); }
	for (const int s : {-1, 1})
	{
		WideSleeve(t, s, "shira_white", "shira_red", 0.68f, 21.f, 1.3f);
		// Ranks: bells on the rope, a stole with gilded ends, and wings of white feathers on his shoulders.
		for (int i = 0; i < 2; ++i) { const float h = 0.5f + static_cast<float>(s) * (0.20f + 0.08f * static_cast<float>(i)); t.Solid(At("east_gold", 1), {{}, waist.At(0.9f, h) + waist.Out(0.9f, h) * 2.0f + Vec3(0.f, 0.f, -2.6f)}, waist.Hang(0.9f, h), [&](Builder& b) { const int n = t.lod == 0 ? 14 : 7; b.Ball(Mat::Gold, {}, {2.0f, 2.0f, 2.0f}, n, n / 2 + 1); b.Lathe(Mat::Gold, {0.f, 0.f, -0.5f}, {{2.0f, -0.2f}, {2.35f, 0.f}, {2.0f, 0.2f}}, n); }); }
		{ Tailor::Patch p; const float h0 = s > 0 ? 0.035f : 0.875f; p.v0 = 0.f; p.v1 = 0.97f; p.h0 = h0; p.h1 = h0 + 0.09f; p.rows = 16; p.cols = 6; p.thick = 0.5f; p.off = [](float, float) { return 0.75f; }; const Shell stole = t.Lay(At("shira_red", 2), c.body, p); for (const float v : {0.86f, 0.93f}) { t.Trim(At("east_gold", 2), stole, v, 0.02f, v, 0.98f, 0.35f, 8, 0.1f); } for (const float h : {0.f, 1.f}) { t.Trim(At("east_gold", 2), stole, 0.f, h, 1.f, h, 0.25f, 16); } }
		const float a0 = s > 0 ? 0.13f : 0.63f; Rows(t, At("shira_fur", 3), c.yoke, 0.35f, 0.98f, 3, a0, a0 + 0.24f, 11, {{}, {}, {}, 10.5f, 4.2f, 10.f, 0.12f, 0.5f, 0.1f, 6, {}, 220}, 16.f);
	}
}
void ShiraArms(Tailor& t, int s)
{
	const Shell b = Bracer(t, s, "shira_white", 0.18f, 1.03f, 0.45f, [](float u, float a, float r) { return r + 0.25f * std::sin(a * kDeg * 7.f + u * 6.f) + 0.9f * Smooth(0.25f, 0.f, u); }, 0.4f); for (const float v : {0.80f, 0.97f}) { t.Trim("shira_red", b, v, 0.f, v, 1.f, 0.5f, 30, 0.2f); } HandBack(t, s, "shira_white", 1.16f, 60.f, 0.3f, 0.3f);
	std::vector<Vec3> c; for (int i = 0; i <= 26; ++i) { const float k = static_cast<float>(i) / 26.f, h = k * 2.f; c.push_back(b.At(0.14f + 0.66f * k, h - std::floor(h)) + b.Out(0.14f + 0.66f * k, h - std::floor(h)) * 0.35f); } t.Horn("shira_red", c, 0.42f, 0.42f, {}, 6, [&b](float k) { return b.Hang(0.14f + 0.66f * k, 0.5f); });
	t.Solid("east_gold", {{}, b.At(0.88f, 0.5f) + b.Out(0.88f, 0.5f) * 1.2f}, b.Hang(0.88f, 0.5f), [&](Builder& k) { k.Ball(Mat::Gold, {}, {1.3f, 1.3f, 1.3f}, t.lod == 0 ? 12 : 6, 7); });
	Board(t, At("shira_mask", 1).c_str(), At("east_gold", 1).c_str(), b, 0.22f, 0.76f, 0.38f, 0.62f, 0.7f, 0.26f, 8, 10, 0.7f); for (int i = 0; i < 3; ++i) { const float v = 0.34f + 0.15f * static_cast<float>(i); t.Trim(At("shira_paint", 2), b, v, 0.42f, v + 0.05f, 0.5f, 0.35f, 6, 1.4f); t.Trim(At("shira_paint", 2), b, v, 0.58f, v + 0.05f, 0.5f, 0.35f, 6, 1.4f); }
	Shide(t, At("shira_paper", 2), b.At(0.86f, 0.72f) + b.Out(0.86f, 0.72f) * 0.6f, b.Out(0.86f, 0.72f), 9.f, b.Hang(0.86f, 0.72f)); const Shell cuff = Bracer(t, s, At("shira_fur", 3), 0.84f, 1.0f, 1.0f, nullptr, 0.4f, 4); Fur(t, At("shira_fur", 3), cuff, 0.1f, 0.9f, 2, 0.f, 1.f, 20, 4.2f, 1.9f, 30.f, 0.6f);
}
void ShiraFeet(Tailor& t)
{
	// The wide red trousers of a shrine, white socks, straw sandals with red cords.
	t.Copy(Under::Legs, "shira_red", 0.12f); Boots(t, "shira_white", "east_straw", 0.05f);
	for (const int s : {-1, 1})
	{
		Waraji(t, s, "shira_red", 0.55f); const Shell g = Greave(t, s, "shira_white", 0.40f, 0.95f, -180.f, 180.f, 0.15f); t.Trim("shira_red", g, 0.92f, 0.f, 0.92f, 1.f, 0.55f, 30, 0.2f);
		Tailor ghost(t.on, 0); const Shell leg = Skirt(ghost, s, "ghost", 102.f, [](float) { return 24.5f; }, 0.f, 178.f, 0.15f, 0.f, 0, 0.f, 0.f, 26, 40); for (int i = 0; i < 9; ++i) { const float h = 0.06f + 0.11f * static_cast<float>(i); if (t.lod < 2) { Tailor::Patch p; p.v0 = 0.10f; p.v1 = 0.97f; p.h0 = h; p.h1 = h + 0.035f; p.rows = 14; p.cols = 2; p.thick = 0.f; p.shade = 150; p.off = [](float, float q) { return 0.15f + 0.5f * q; }; t.Lay("shira_red", leg, p); } }
		t.Trim(At("east_gold", 1), leg, 0.94f, 0.02f, 0.94f, 0.98f, 0.45f, 40, 0.4f); for (int i = 0; i < 5; ++i) { const float h = 0.14f + 0.18f * static_cast<float>(i); Inlay(t, At("east_gold", 2), leg, 0.82f, h, 0.55f, 3, 12, [](float u, float w) { const float a = (200.f * w - 10.f) * kDeg, r = 2.6f - 1.9f * w + (u - 0.5f) * 1.1f * std::sin(0.3f + 2.7f * w); return Vec2{r * std::cos(a), r * std::sin(a)}; }); }
		const Shell knee = Knee(t, s, At("shira_mask", 3), 6.5f, 48.f, 2.0f, 0.8f, 0.6f); t.Trim(At("east_gold", 3), knee, 0.05f, 0.f, 0.05f, 1.f, 0.3f, 14); t.Trim(At("east_gold", 3), knee, 0.95f, 0.f, 0.95f, 1.f, 0.3f, 14); Fur(t, At("shira_fur", 3), g, 0.02f, 0.10f, 2, 0.f, 1.f, 20, 5.0f, 2.1f, 24.f, 0.6f);
	}
}
} // namespace

void SewMask(Tailor& t, ArmorSet s, GearSlot g)
{
	struct Hand { void (*head)(Tailor&); void (*chest)(Tailor&); void (*arm)(Tailor&, int); void (*feet)(Tailor&); };
	const Hand h = s == ArmorSet::Onigara ? Hand{OniHead, OniChest, OniArms, OniFeet} : Hand{ShiraHead, ShiraChest, ShiraArms, ShiraFeet};
	switch (g) { case GearSlot::Head: h.head(t); break; case GearSlot::Chest: h.chest(t); break; case GearSlot::Bracers: h.arm(t, -1); h.arm(t, 1); break; default: h.feet(t); break; }
}
} // namespace ab
