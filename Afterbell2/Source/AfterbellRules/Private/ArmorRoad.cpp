// Those who live on the road: Nagare, the ronin under his straw hat, and Hachisu, the warrior monk with the white cowl.
#include "Lamellar.h"

namespace ab
{
namespace
{
// --- Nagare -------------------------------------------------------------------------------------------------------------
const Lacing kNaga{"east_iron", "naga_lace", "naga_lace", "east_iron", "naga_lace", 1.3f, 0.34f, 1.1f, 0.35f, true, true};
constexpr float kHat = 29.f;
/** Height of the hat over the middle of his head at a distance from it. It leans a little over his brow. */
float HatAt(float x, float r) { const float k = r / kHat; return 191.5f - 15.5f * std::pow(k, 1.12f) - 2.2f * std::pow(k, 5.f) - 0.07f * x; }
void NagaHead(Tailor& t)
{
	const Vec3 mid{4.0f, 0.f, 0.f};
	// What of his hair would stand through the straw lies flat under it.
	t.Copy(Under::Hair, "hair", 0.f, [=](Vec3& p, const Vec3&) { p.z = std::min(p.z, HatAt(p.x - mid.x, Dist2D(p, mid)) - 1.5f - 0.02f * (190.f - p.z)); return true; });
	const auto lod = t.lod; Tailor::Leaf h; h.fine = true; h.closed = true; h.rows = lod == 0 ? 20 : lod == 1 ? 10 : 5; h.cols = lod == 0 ? 144 : lod == 1 ? 48 : 18; h.thick = 0.9f; h.tile = 14.f;
	const auto woven = [lod](float u, float q) { return lod == 2 ? 0.f : 0.20f * std::pow(std::fabs(std::sin(q * kPi * 36.f)), 0.6f) + 0.14f * std::sin(u * 70.f + (static_cast<int>(q * 72.f) % 2 ? kPi : 0.f)); };
	h.at = [=](float u, float q) { const float r = kHat * (0.03f + 0.97f * std::pow(u, 0.85f)) * (1.f + 0.012f * std::sin(q * 2.f * kPi * 5.f) * u), a = q * 360.f, x = r * std::cos(a * kDeg); return Vec3(mid.x + x, r * std::sin(a * kDeg), HatAt(x, r) + woven(u, q) + 0.5f * std::sin(a * kDeg * 3.f + 1.f) * std::pow(u, 6.f)); };
	h.out = [](const Vec3&) { return Vec3(0.f, 0.f, 1.f); }; h.hang = [](float, float, const Vec3&) { return Skull(); }; h.dark = [=](float u, float q) { return lod == 2 ? 0.9f : 0.62f + 0.38f * std::pow(std::fabs(std::sin(q * kPi * 36.f)), 0.5f) * (0.8f + 0.2f * std::sin(u * 70.f)); };
	const Shell hat = t.Skin("east_straw", h); t.Trim("naga_lace", hat, 1.f, 0.f, 1.f, 1.f, 0.55f, 72, -0.3f); for (const float v : {0.34f, 0.72f}) { t.Trim("east_straw", hat, v, 0.f, v, 1.f, 0.36f, 60, 0.1f); }
	t.Solid("naga_lace", {{}, {mid.x, 0.f, 190.6f}}, Skull(), [&](Builder& b) { b.Lathe(Mat::Rope, {}, {{3.0f, -0.6f}, {2.6f, 0.5f}, {1.0f, 1.4f}, {0.f, 1.7f}}, lod == 0 ? 14 : 7); });
	// Straws that have come loose at the edge.
	for (int i = 0; i < 26; ++i) { const float q = static_cast<float>(i) / 26.f + 0.013f * std::sin(static_cast<float>(i) * 7.f); const Vec3 p = hat.At(0.97f, q), o = Norm(Flat(p - mid)); t.Grow("east_straw", {p, Norm(o + Vec3(0.3f * std::sin(static_cast<float>(i) * 3.f), 0.3f * std::cos(static_cast<float>(i) * 5.f), -0.35f)), {0.f, 0.f, 1.f}, 3.2f + 1.6f * std::sin(static_cast<float>(i) * 2.3f), 0.7f, 16.f, 0.2f, 0.2f, 0.f, 3, Skull(), 200}); }
	// The ring inside the hat, and the cord under his chin.
	Loop(t, "naga_wrap", {{}, {mid.x, 0.f, 181.2f}}, 10.6f, 0.9f, Skull());
	for (const float s : {-1.f, 1.f}) { t.Horn("naga_lace", Curve3({{6.f, s * 10.6f, 181.f}, {7.0f, s * 10.3f, 172.f}, {8.6f, s * 9.0f, 163.f}, {12.6f, s * 4.2f, 157.2f}, {14.2f, 0.f, 156.2f}}, 16), 0.42f, 0.42f, Skull(), 6); }
	t.Solid("naga_lace", {{}, {14.6f, 0.f, 156.0f}}, Skull(), [](Builder& b) { b.Ball(Mat::Rope, {}, {0.9f, 1.1f, 0.9f}, 8, 6); });
	// Ranks: an iron cap with studs, a red band with slips of paper, and the sign of running water on the straw.
	t.Solid(At("east_iron", 1), {{}, {mid.x, 0.f, 189.2f}}, Skull(), [&](Builder& b) { b.Lathe(Mat::Bronze, {}, {{6.2f, -1.9f}, {5.9f, -1.1f}, {3.2f, 1.2f}, {1.3f, 2.4f}, {1.0f, 4.2f}, {0.f, 5.4f}}, lod == 0 ? 18 : 9); }); t.Studs(At("east_iron", 1), hat, 0.98f, 0.f, 0.98f, 0.96f, 24, 0.7f);
	{ Tailor::Patch p; p.v0 = 0.40f; p.v1 = 0.56f; p.rows = 4; p.cols = 60; p.thick = 0.3f; p.off = [](float u, float) { return 0.45f + 0.15f * std::sin(u * 9.f); }; t.Lay(At("naga_lace", 2), hat, p); } for (int i = 0; i < 6; ++i) { const float q = 0.09f + static_cast<float>(i) / 6.f; const Vec3 o = hat.At(0.985f, q); for (int k = 0; k < 2; ++k) { t.Grow(At("shira_paper", 2), {o + Vec3(0.f, 0.f, -0.5f - 3.1f * static_cast<float>(k)), {0.12f * std::cos(q * 6.28f), 0.12f * std::sin(q * 6.28f), -1.f}, Flat(o - mid), 3.6f, 2.2f, 4.f, 0.02f, 0.5f, 0.95f, 3, Skull(), 225}); } }
	for (int i = 0; i < 3; ++i) { const float r0 = 0.66f + 0.10f * static_cast<float>(i); Tailor::Patch p; p.rows = 2; p.cols = 44; p.thick = 0.f; p.shade = 230; p.off = [](float, float) { return 0.45f; }; p.at = [=](float u, float q) { return Vec2{r0 + 0.028f * (u - 0.5f) * 2.f * std::sin(0.1f + q * 2.94f) + 0.040f * std::sin(q * 18.f + static_cast<float>(i)), 0.34f + 0.32f * q}; }; t.Lay(At("east_gold", 3), hat, p); }
}
/** The coat of a wanderer: what is left of it. */
void NagaChest(Tailor& t)
{
	CloseJacket(t, "naga_under", "naga_hakama", 0.15f, 0.72f); Sash(t, "naga_hakama", "naga_lace", 0.2f);
	const Coat c = Over(t, "naga_haori", "naga_hakama", 30.f, 97.f, 1.1f, 2.4f, 8, 0.55f, 6.0f, 0.82f); for (const float w : {0.775f, 0.815f}) { t.Trim("east_straw", c.body, w, 0.f, w, 1.f, 1.0f, 60); }
	// The sign of his old house on the back, washed out.
	Hoop(t, "naga_wrap", c.body, 0.28f, 0.5f, 0.35f, 7.4f, 1.1f); for (int i = 0; i < 3; ++i) { const float y = 2.9f - 2.9f * static_cast<float>(i); Inlay(t, "naga_wrap", c.body, 0.28f, 0.5f, 0.35f, 2, 18, [y](float u, float w) { const float x = 5.9f * (2.f * w - 1.f); return Vec2{x * std::sqrt(std::max(0.2f, 1.f - y * y / 50.f)), y + 0.9f * std::sin(w * 7.f) + 1.15f * (0.5f - u) * std::sin(0.15f + w * 2.85f)}; }); }
	// On his right the sleeve is whole. On his left it ends in rags, and there is the one shoulder guard he kept.
	WideSleeve(t, 1, "naga_haori", "naga_hakama", 0.62f, 15.f);
	{ Winding w; w.path = ArmRings(t, -1, -0.04f, 0.80f, 10); w.over = OverSleeve; w.side = -1; w.base = 7.8f; w.lift = 1.0f; w.cols = 40; w.rows = 12; w.thick = 0.4f; w.follow = OverSleeve | OverTorso; w.ends = [](float a, float& u0, float& u1) { u0 = 0.f; u1 = 0.78f + 0.13f * std::sin(a * kDeg * 7.f) + 0.09f * std::sin(a * kDeg * 17.f + 1.f); }; w.shape = [](float u, float a, float r) { return r - 1.4f * Smooth(0.14f, 0.f, u) + 2.6f * u * u + 0.3f * std::sin(a * kDeg * 6.f + u * 5.f); }; const Shell rag = t.Wind("naga_haori", w); for (int i = 0; i < 11; ++i) { const float h = (static_cast<float>(i) + 0.5f) / 11.f, q = std::sin(static_cast<float>(i) * 4.1f); t.Grow("naga_haori", {rag.At(0.86f, h), Norm(rag.At(1.f, h) - rag.At(0.7f, h) + Vec3(0.f, 0.f, -2.2f)), rag.Out(0.86f, h), 11.f + 5.f * q, 2.9f, 10.f * q, 0.05f, 0.45f, 0.7f, 5, rag.Hang(0.9f, h), 215}); } }
	{ Winding w; w.path = ArmRings(t, -1, 0.42f, 1.04f, 10); w.over = OverSleeve; w.side = -1; w.lift = 0.35f; w.cols = 30; w.rows = t.lod == 0 ? 26 : 12; w.thick = 0.3f; w.follow = OverSleeve; w.shape = [](float u, float a, float r) { return r + Wrapped(u, -a, 5.f, 0.5f); }; t.Wind("naga_wrap", w); }
	const Shell guard = Sode(t, -1, -0.20f, 0.66f, 8.2f, 11.6f, -0.5f, 2.0f); Board(t, "east_iron", "fit_hide", guard, 0.f, 0.17f, 0.f, 1.f, 0.9f, 0.45f, 3, 12, 0.5f); Laced(t, guard, 0.18f, 1.f, 0.f, 1.f, 4, kNaga);
	Winding f; f.path = Level(152.f, 108.f, 16); f.over = OverTorso; f.a0 = -62.f; f.a1 = 62.f; f.cols = 24; f.rows = 14; f.lift = 0.5f; f.thick = 0.f; Tailor ghost(t.on, 0); const Shell front = ghost.Wind("ghost", f);
	Strap(t, "fit_hide", "east_iron", front, 0.0f, 0.06f, 0.96f, 0.80f, 3.0f, 0.34f); Strap(t, "fit_hide", "east_iron", c.body, 0.02f, 0.68f, 0.86f, 0.30f, 3.0f, -1.f);
	// A rope for a belt.
	Winding r; r.path = Level(106.5f, 101.f, 6); r.over = OverTorso | OverSash; r.cols = 60; r.rows = 7; r.lift = 1.0f; r.a0 = -34.f; r.a1 = 34.f; r.follow = OverSash | OverTorso; r.thick = 0.f; const Shell waist = ghost.Wind("ghost", r); t.Trim("east_straw", waist, 0.3f, 0.f, 0.3f, 1.f, 1.0f, 24); t.Trim("east_straw", waist, 0.85f, 0.f, 0.85f, 1.f, 1.0f, 24);
	// Ranks: the gourd that goes everywhere with him, mail and studs on the guard, and the short sword he never sold.
	const Vec3 hip{5.f, 22.2f, 101.f}; t.Solid(At("naga_lace", 1), {Mat3::From({0.f, 0.f, 8.f}), hip + Vec3(0.f, 0.6f, -14.f)}, Blend(Bone(0), Bone(12), 0.35f), [&](Builder& b) { b.Lathe(Mat::Bronze, {}, {{0.f, -0.2f}, {2.6f, 0.2f}, {4.3f, 2.6f}, {4.2f, 5.0f}, {2.3f, 7.4f}, {1.9f, 8.2f}, {2.7f, 9.8f}, {2.5f, 11.4f}, {1.0f, 12.6f}, {0.9f, 14.0f}, {0.f, 14.1f}}, t.lod == 0 ? 16 : 8); }); t.Horn(At("naga_lace", 1), {hip + Vec3(0.f, -1.5f, 2.f), hip + Vec3(0.f, 0.2f, 0.f), hip + Vec3(0.f, 0.4f, -5.6f)}, 0.4f, 0.4f, Bone(0), 6);
	t.Studs(At("east_iron", 1), guard, 0.09f, 0.08f, 0.09f, 0.92f, 6, 0.8f);
	Pauldron(t, 1, At("east_iron", 2), -0.14f, 0.40f, 100.f, 2.2f, 2.9f, 0.f, nullptr, 0.4f, 8, 24); { const Shell cap = Pauldron(t, 1, At("east_iron", 2), -0.16f, 0.16f, 66.f, 3.2f, 3.9f, 0.f, nullptr, 0.6f, 6, 16); t.Trim(At("east_gold", 2), cap, 1.f, 0.f, 1.f, 1.f, 0.4f, 20); } Crest(t, At("east_gold", 2), guard, 0.58f, 0.5f, 3.8f, 1.3f, 9);
	const Vec3 a{17.f, -12.f, 108.f}, b{-16.f, -27.f, 92.f}, d = Norm(b - a); t.Horn(At("east_lacquer", 3), {a + d * 8.f, Mix(a, b, 0.5f) + Vec3(0.f, 0.f, -0.8f), b}, 1.5f, 1.25f, Bone(0), 10); t.Horn(At("east_lacquer", 3), {a - d * 7.f, a + d * 6.6f}, 1.25f, 1.3f, Bone(0), 10); { const Vec3 q = Norm(Cross(d, Vec3(0.f, 0.f, 1.f))); t.Solid(At("east_gold", 3), {{q, Cross(d, q), d}, a + d * 7.2f}, Bone(0), [&](Builder& k) { k.Lathe(Mat::Gold, {}, {{0.f, -0.3f}, {3.1f, -0.3f}, {3.1f, 0.3f}, {0.f, 0.3f}}, t.lod == 0 ? 16 : 8); }); }
}
void NagaArms(Tailor& t, int s)
{
	const Shell b = Bound(t, s, "naga_wrap", true, 0.16f, 1.03f, 6.f, 0.35f, 0.6f); HandBack(t, s, "naga_wrap", 1.20f, 80.f, 0.3f, 0.3f);
	t.Trim("naga_lace", b, 0.14f, 0.f, 0.14f, 1.f, 0.5f, 30, 0.2f); t.Trim("naga_lace", b, 0.90f, 0.f, 0.90f, 1.f, 0.45f, 30, 0.2f); { const Vec3 k = b.At(0.14f, 0.5f) + b.Out(0.14f, 0.5f) * 0.6f; for (const float w : {-0.5f, 0.6f}) { t.Grow("naga_wrap", {k, {w * 0.6f, 0.f, -1.f}, b.Out(0.14f, 0.5f), 7.5f, 2.0f, -14.f, 0.06f, 0.5f, 0.9f, 4, b.Hang(0.14f, 0.5f), 215}); } }
	Tailor ghost(t.on, 0); Winding w; w.path = ForeRings(t, s, 0.34f, 0.92f, 10); w.over = OverFore | OverWrist; w.side = s; w.cols = 32; w.rows = 10; w.lift = 1.2f; w.thick = 0.f; w.follow = OverFore; const Shell g = ghost.Wind("ghost", w);
	// Ranks: a plate of old iron under the cloth's edge, then mail, then gilded splints.
	Board(t, At("east_iron", 1).c_str(), nullptr, g, 0.08f, 0.92f, 0.42f, 0.58f, 0.3f, 0.2f, 6, 6, 0.6f); for (const float v : {0.22f, 0.78f}) { t.Trim(At("fit_hide", 1), g, v, 0.f, v, 1.f, 0.55f, 30, 0.5f); }
	for (const float h : {0.335f, 0.665f}) { Board(t, At("east_iron", 2).c_str(), nullptr, g, 0.14f, 0.86f, h - 0.055f, h + 0.055f, 0.3f, 0.2f, 6, 4, 0.5f); } t.Studs(At("east_iron", 2), g, 0.5f, 0.32f, 0.5f, 0.68f, 5, 0.6f);
	for (const float v : {0.07f, 0.93f}) { t.Trim(At("east_gold", 3), g, v, 0.24f, v, 0.76f, 0.5f, 20, 0.7f); } t.Trim(At("east_gold", 3), g, 0.10f, 0.5f, 0.90f, 0.5f, 0.42f, 14, 1.2f);
}
void NagaFeet(Tailor& t)
{
	// Wide trousers with pleats, and straw sandals over pale socks.
	t.Copy(Under::Legs, "naga_hakama", 0.1f); Boots(t, "naga_wrap", "east_straw", 0.05f);
	for (const int s : {-1, 1})
	{
		Waraji(t, s, "east_straw", 0.62f); const Shell g = Bound(t, s, "naga_wrap", false, 0.40f, 0.95f, 5.f, 0.1f, 0.5f); t.Trim("east_straw", g, 0.93f, 0.f, 0.93f, 1.f, 0.6f, 30, 0.2f);
		Tailor ghost(t.on, 0); const Shell leg = Skirt(ghost, s, "ghost", 102.f, [](float) { return 27.f; }, 0.f, 178.f, 0.12f, 0.f, 0, 0.f, 0.f, 24, 40);
		// A patch that somebody sewed on without much care.
		if (s > 0) { Tailor::Patch p; p.v0 = 0.60f; p.v1 = 0.76f; p.h0 = 0.12f; p.h1 = 0.30f; p.rows = 5; p.cols = 6; p.thick = 0.2f; p.off = [](float, float) { return 0.35f; }; t.Lay("naga_haori", leg, p); }
		const Shell shin = Greave(t, s, At("east_iron", 1), 0.30f, 0.84f, -46.f, 46.f, 1.0f, [](float u, float a, float r) { return r + 0.7f * Hump(a, 10.f) + 0.3f * std::sin(u * kPi); }, 0.5f, 10, 14); t.Trim(At("fit_hide", 1), shin, 0.25f, 0.f, 0.25f, 1.f, 0.6f, 14, 0.1f); t.Trim(At("fit_hide", 1), shin, 0.75f, 0.f, 0.75f, 1.f, 0.6f, 14, 0.1f);
		// Thigh guards of leather and iron before the trousers.
		const Shell apron = Skirt(t, s, At("east_mail", 2), 96.f, [](float a) { return 64.f + 0.10f * std::fabs(a - 30.f); }, 6.f, 66.f, 0.8f, 0.6f, 0, 0.f, 0.4f, 12, 16); t.Trim(At("naga_lace", 2), apron, 0.99f, 0.f, 0.99f, 1.f, 0.5f, 16); for (int i = 0; i < 4; ++i) { Board(t, At("east_iron", 2).c_str(), nullptr, apron, 0.62f, 0.94f, 0.07f + 0.23f * static_cast<float>(i), 0.25f + 0.23f * static_cast<float>(i), 0.4f, 0.2f, 4, 3, 0.4f); }
		t.Trim(At("east_gold", 3), shin, 0.02f, 0.f, 0.02f, 1.f, 0.4f, 14); t.Trim(At("east_gold", 3), shin, 0.98f, 0.f, 0.98f, 1.f, 0.4f, 14); t.Trim(At("east_gold", 3), shin, 0.02f, 0.5f, 0.98f, 0.5f, 0.42f, 14, 0.1f); t.Studs(At("east_gold", 3), apron, 0.10f, 0.1f, 0.10f, 0.9f, 6, 0.6f);
	}
}

// --- Hachisu ------------------------------------------------------------------------------------------------------------
const Lacing kHachi{"east_lacquer", "hachi_lace", "hachi_cowl", "east_gold", "hachi_lace", 1.2f, 0.28f, 1.15f, 0.35f, true, false};
/** A lotus seen from the front: petals in two rings around a button. */
void Lotus(Tailor& t, const std::string& gold, const Vec3& at, const Vec3& out, float r, const Pull& p)
{
	const Vec3 o = Norm(out), up = Norm(Vec3(0.f, 0.f, 1.f) - o * o.z, Vec3(0.f, 1.f, 0.f)), side = Cross(o, up);
	for (int ring = 0; ring < 2; ++ring) { const int n = 8; const float k = ring ? 0.68f : 1.f; for (int i = 0; i < n; ++i) { const float a = (360.f * (static_cast<float>(i) + 0.5f * static_cast<float>(ring)) / static_cast<float>(n)) * kDeg; const Vec3 d = up * std::cos(a) + side * std::sin(a), b = at + o * (0.4f * static_cast<float>(ring)); t.Blade(gold, {b + d * (r * 0.18f * k), b + d * (r * 0.45f * k) + o * 0.5f, b + d * (r * 0.75f * k) + o * 0.5f, b + d * (r * k) + o * 0.1f}, [=](float q) { return r * 0.56f * k * std::sin((0.22f + 0.78f * q) * kPi * 0.97f); }, o, r * 0.05f, p); } }
	t.Solid(gold, {{up, side, o}, at}, p, [&](Builder& b) { b.Lathe(Mat::Gold, {}, {{r * 0.26f, 0.f}, {r * 0.24f, r * 0.16f}, {r * 0.12f, r * 0.24f}, {0.f, r * 0.25f}}, t.lod == 0 ? 14 : 7); });
}
void HachiHead(Tailor& t)
{
	// The cowl: wound around head and mouth, a fold that stands over the brow, and its lower end over the shoulders.
	HoodCut cut; cut.room = 1.3f; cut.gap = 50.f; cut.chin = 40.f; cut.brow = 177.4f; cut.spread = -2.5f; cut.crease = 0.38f; cut.tip = 2.5f; const Shell hood = Cloak(t, "hachi_cowl", cut);
	const Measures& m = t.on; const auto rest = [&m](const Vec3& p) { return Blend(Blend(Skull(), Bone(16), Smooth(167.f, 159.f, p.z)), m.Near(p, OverTorso | OverSleeve), Smooth(159.f, 150.f, p.z)); };
	Tailor::Leaf f; f.rows = 24; f.cols = 44; f.thick = 0.6f; const Vec3 at{6.0f, 0.f, 165.f}; const auto top = [](float a) { const float q = std::fabs(a); return 166.2f + 0.8f * Hump(a, 12.f) + 5.4f * Smooth(38.f, 78.f, q); };
	f.at = [=](float u, float h) { const float a = Lerp(-108.f, 108.f, h), z = Lerp(top(a), 143.5f, u), low = Clamp01((161.f - z) / 17.5f); return Turned(a, Oval(a, 12.9f, 11.6f) + 9.8f * std::pow(low, 1.25f) * (0.72f + 0.50f * std::fabs(std::sin(a * kDeg))) + 0.34f * std::sin(z * 1.25f + 1.2f * std::cos(a * kDeg * 1.3f)) * (1.f - low) + 0.5f * std::sin(a * kDeg * 8.f) * low, z, at); };
	f.out = [at](const Vec3& p) { return Flat(p - at) + Vec3(0.f, 0.f, 2.f); }; f.hang = [rest](float, float, const Vec3& p) { return rest(p); }; const Shell veil = t.Skin("hachi_cowl", f);
	t.Trim("hachi_lace", veil, 0.995f, 0.f, 0.995f, 1.f, 0.42f, 44); 
	// Its lower end lies over shoulders and back.
	{ Winding w; w.path = Level(161.f, 139.f, 16); w.over = OverTorso | OverSleeve; w.a0 = 48.f; w.a1 = 312.f; w.cols = 64; w.rows = 16; w.thick = 0.6f; w.base = 10.f; w.ends = [](float a, float& u0, float& u1) { u0 = 0.f; u1 = (161.f - Lerp(146.5f, 139.f, Smooth(110.f, 180.f, 180.f - std::fabs(a - 180.f)))) / 22.f; }; w.shape = [](float u, float a, float r) { return Lerp(std::min(r, 11.6f), std::max(r, 12.4f) + 4.4f, Smooth(0.f, 0.14f, u)) + 0.8f * u + 0.5f * std::sin(a * kDeg * 11.f) * Smooth(0.2f, 1.f, u); }; w.hang = [rest](const Vec3& p, const Pull&) { return rest(p); }; const Shell cape = t.Wind("hachi_cowl", w); t.Trim("hachi_lace", cape, 0.995f, 0.f, 0.995f, 1.f, 0.42f, 60); }
	// A band keeps it in place, and on it sits a small lotus.
	const Shell band = Headband(t, "hachi_robe", hood, cut, 182.0f, 174.5f, 3.0f); Lotus(t, "east_gold", band.At(0.4f, 0.5f) + Vec3(0.5f, 0.f, 0.3f), {1.f, 0.f, 0.25f}, 3.6f, Skull()); Knot(t, "hachi_robe", band.At(0.5f, 0.f) + Vec3(-0.9f, 0.f, 0.f), 0.8f, Skull());
	// Ranks: a gilded edge, a ring of beads round the band, and a great lotus that stands over the brow.
	t.Trim(At("east_gold", 1), band, 0.f, 0.f, 0.f, 1.f, 0.3f, 50, 0.1f); t.Trim(At("east_gold", 1), band, 1.f, 0.f, 1.f, 1.f, 0.3f, 50, 0.1f); Beads(t, At("hachi_bead", 2), [&](float k) { return std::pair<Vec3, Pull>{band.At(0.5f, std::fmod(0.56f + 0.88f * k, 1.f)) + band.Out(0.5f, std::fmod(0.56f + 0.88f * k, 1.f)) * 1.2f, Skull()}; }, 22, [](int) { return 1.45f; });
	for (int i = -3; i <= 3; ++i) { const float a = static_cast<float>(i) * 21.f * kDeg, k = static_cast<float>(std::abs(i)); const Vec3 o = band.At(0.2f, 0.5f) + Vec3(0.6f - 0.5f * k, 0.f, 0.f), d{-0.10f - 0.05f * k, std::sin(a), std::cos(a)}; const float n = 15.5f - 1.6f * k; t.Blade(At("east_gold", 3), {o + d * 2.f, o + d * (n * 0.45f) + Vec3(0.7f, 0.f, 0.f), o + d * (n * 0.75f) + Vec3(0.5f, 0.f, 0.f), o + d * n}, [](float q) { return 5.2f * std::sin((0.20f + 0.80f * q) * kPi * 0.985f) + 0.05f; }, {1.f, 0.f, 0.15f}, 0.6f, Skull()); }
}
void HachiChest(Tailor& t)
{
	CloseJacket(t, "hachi_robe", "hachi_cowl", 0.15f, 0.72f); Sash(t, "hachi_robe", "hachi_lace", 0.15f, false); Mantle(t, "hachi_cowl", 160.5f, [](float) { return 150.f; }, 0.f, 360.f, 0.8f, 1.8f, 0, 0.f, OverTorso | OverFace, 0.5f, 8, 48);
	// The cuirass in orange laces under an open robe.
	const float top = 148.f, low = 107.f; const auto v = [=](float z) { return (top - z) / (top - low); };
	const Shell body = Trunk(t, top, low, 0.9f, [](float u, float a, float r) { const float c = std::cos(a * kDeg); return std::max(r, 11.5f) + 1.3f * std::sin(Clamp01(u * 1.1f) * kPi) * (0.5f + 0.5f * c * c); });
	Lacing k = kHachi; k.last = false; k.edge = nullptr; k.trim = nullptr; Board(t, "east_lacquer", "east_gold", body, v(147.f), v(140.f), Round(-38.f), Round(38.f), 1.1f, 0.34f, 4, 18, 0.4f); Laced(t, body, v(139.6f), v(108.f), Round(-64.f), Round(64.f), 6, k); t.Trim("east_gold", body, v(108.f), Round(-64.f), v(108.f), Round(64.f), 0.4f, 36, 0.9f);
	const Coat c = Over(t, "hachi_robe", "hachi_lace", 44.f, 97.f, 2.3f, 2.2f, 9, 0.5f, 5.5f, 0.82f); for (const float w : {0.77f, 0.81f}) { t.Trim("hachi_lace", c.body, w, 0.f, w, 1.f, 0.85f, 60, 0.1f); }
	for (const int s : {-1, 1})
	{
		WideSleeve(t, s, "hachi_robe", "hachi_lace", 0.30f, 9.f, 1.0f);
		for (int i = 0; i < 2; ++i) { const float f = static_cast<float>(i); const Shell p = Tasset(t, s, 106.f, 76.f + 2.f * f, 3.f + 50.f * f, 49.f + 50.f * f, 1.6f, 4.2f); Laced(t, p, 0.02f, 1.f, 0.f, 1.f, 4, kHachi); }
		// Ranks: gilded studs, a guard on each shoulder, and the wheel of the lotus behind him.
		t.Studs(At("east_gold", 1), c.body, 0.04f, s > 0 ? 0.012f : 0.988f, 0.96f, s > 0 ? 0.012f : 0.988f, 9, 0.8f);
		const Shell guard = Sode(t, s, -0.22f, 0.62f, 11.6f, 10.6f, -0.5f, 2.0f); Lacing g = kHachi; static const std::string q1 = At("east_lacquer", 2), q2 = At("hachi_lace", 2), q3 = At("hachi_cowl", 2), q4 = At("east_gold", 2); g.board = q1.c_str(); g.lace = q2.c_str(); g.edge = q3.c_str(); g.trim = q4.c_str(); g.cross = q2.c_str(); Board(t, q1.c_str(), q4.c_str(), guard, 0.f, 0.17f, 0.f, 1.f, 0.9f, 0.36f, 3, 12, 0.4f); Laced(t, guard, 0.18f, 1.f, 0.f, 1.f, 4, g);
	}
	// Beads as large as plums, around the neck and down over the breast.
	const auto line = [&](float q) { const float a = 360.f * q - 180.f, n = std::fabs(a) / 180.f, z = 127.5f + 27.5f * std::pow(Smooth(0.f, 1.f, n), 0.62f); if (n > 0.62f) { const Vec3 p = c.yoke.At(0.10f, Clamp01((a < 0.f ? a + 360.f : a) / 360.f)); const Vec3 w = Turned(a, std::max(Dist2D(p, {4.f, 0.f, 0.f}) * 0.86f, 15.5f) + 2.9f, Lerp(150.5f, 157.f, (n - 0.62f) / 0.38f), {4.f, 0.f, 0.f}); return std::pair<Vec3, Pull>{w, Bone(1)}; } const float h = Round(a * 0.62f); return std::pair<Vec3, Pull>{body.At(v(std::min(z, 148.f)), h) + body.Out(v(std::min(z, 148.f)), h) * 3.6f + Vec3(0.f, 0.f, std::max(0.f, z - 148.f)), Bone(1)}; };
	Beads(t, "hachi_bead", line, 27, [](int i) { return i == 13 ? 2.9f : 2.05f; }); { const Vec3 o = line(0.5f).first + Vec3(0.3f, 0.f, -2.6f); t.Horn("hachi_lace", {o, o + Vec3(0.3f, 0.f, -2.f)}, 0.5f, 0.5f, Bone(1), 6); for (const float y : {-0.8f, 0.8f}) { Tassel(t, "hachi_lace", "east_gold", o + Vec3(0.3f, y, -1.6f), {0.05f, y * 0.15f, -1.f}, 9.f, 0.75f, Bone(1)); } }
	Lotus(t, At("east_gold", 2), body.At(v(117.f), Round(0.f)) + Vec3(1.6f, 0.f, 0.f), {1.f, 0.f, 0.f}, 4.6f, body.Hang(v(117.f), Round(0.f)));
	const Vec3 hub = c.body.At(0.16f, 0.5f) + Vec3(-3.4f, 0.f, 3.f); const Frame3 f{{{0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, {1.f, 0.f, 0.f}}, hub}; Loop(t, At("east_gold", 3), f, 17.5f, 0.8f, Bone(1)); Loop(t, At("east_gold", 3), f, 13.6f, 0.45f, Bone(1)); Lotus(t, At("east_gold", 3), hub, {-1.f, 0.f, 0.f}, 7.5f, Bone(1));
	for (int i = 0; i < 12; ++i) { const float a = 30.f * static_cast<float>(i) * kDeg; const Vec3 d{0.f, std::sin(a), std::cos(a)}; t.Blade(At("east_gold", 3), {hub + d * 6.5f, hub + d * 13.f, hub + d * 17.6f, hub + d * 22.4f}, [](float q) { return q < 0.72f ? 1.0f : 3.0f * (1.f - q) / 0.28f + 0.05f; }, {1.f, 0.f, 0.f}, 0.35f, Bone(1)); }
}
void HachiArms(Tailor& t, int s)
{
	const Shell b = Bound(t, s, "hachi_cowl", true, 0.16f, 1.03f, 6.f, 0.35f, 0.55f); HandBack(t, s, "hachi_cowl", 1.18f, 80.f, 0.3f, 0.3f); (void)b;
	Tailor ghost(t.on, 0); Winding w; w.path = ForeRings(t, s, 0.22f, 0.94f, 12); w.over = OverFore | OverWrist; w.side = s; w.cols = 36; w.rows = 12; w.lift = 1.1f; w.thick = 0.f; w.follow = OverFore; const Shell g = ghost.Wind("ghost", w);
	Board(t, "east_lacquer", "east_gold", g, 0.05f, 0.80f, 0.36f, 0.64f, 0.4f, 0.28f, 8, 12, 0.5f); for (const float v : {0.16f, 0.68f}) { t.Trim("hachi_lace", g, v, 0.f, v, 1.f, 0.6f, 30, 0.9f); }
	Beads(t, "hachi_bead", [&](float k) { return std::pair<Vec3, Pull>{g.At(0.95f, k) + g.Out(0.95f, k) * 0.9f, g.Hang(0.95f, k)}; }, 12, [](int) { return 1.25f; });
	t.Studs(At("east_gold", 1), g, 0.10f, 0.39f, 0.10f, 0.61f, 4, 0.55f); t.Studs(At("east_gold", 1), g, 0.75f, 0.39f, 0.75f, 0.61f, 4, 0.55f); Lotus(t, At("east_gold", 2), g.At(0.42f, 0.5f) + g.Out(0.42f, 0.5f) * 1.0f, g.Out(0.42f, 0.5f), 3.2f, g.Hang(0.42f, 0.5f));
	Beads(t, At("hachi_bead", 3), [&](float k) { return std::pair<Vec3, Pull>{g.At(0.86f, k) + g.Out(0.86f, k) * 1.0f, g.Hang(0.86f, k)}; }, 11, [](int) { return 1.4f; }); for (const float h : {0.36f, 0.64f}) { t.Trim(At("east_gold", 3), g, 0.05f, h, 0.80f, h, 0.55f, 14, 0.5f); }
}
void HachiFeet(Tailor& t)
{
	// Short trousers, wraps around the shins, and sandals of wood.
	t.Tuck("hachi_robe", [](float z) { return z > 66.f ? Lerp(15.5f, 21.f, (z - 66.f) / 18.f) : z > 50.f ? Lerp(7.0f, 15.5f, std::sqrt((z - 50.f) / 16.f)) : Tights(z); }); Shoes(t, "hachi_cowl", "hachi_wood");
	for (const int s : {-1, 1})
	{
		const Shell g = Shin(t, s, "hachi_cowl", 0.10f, 0.96f, -180.f, 180.f, 0.35f, [s](float u, float a) { return Wrapped(u, a * (s < 0 ? -1.f : 1.f), 8.f, 0.55f); }, 0.35f, t.lod == 0 ? 46 : 16); Ties(t, "hachi_lace", g, {0.06f, 0.92f}, 0.55f, 0.2f); for (const float d : {0.f, 0.5f}) { std::vector<Vec3> c; std::vector<Pull> q; for (int i = 0; i <= 22; ++i) { const float k = static_cast<float>(i) / 22.f, h = d + k * 1.5f; c.push_back(g.At(0.08f + 0.82f * k, h - std::floor(h)) + g.Out(0.08f + 0.82f * k, h - std::floor(h)) * 0.35f); } t.Horn("hachi_lace", c, 0.34f, 0.34f, Bone(s < 0 ? 10 : 13), 5); }
		const Shell f = Instep(t, s, 0.2f); t.Trim("hachi_lace", f, 0.86f, 0.5f, 0.36f, 0.02f, 0.75f, 12, 0.1f); t.Trim("hachi_lace", f, 0.86f, 0.5f, 0.36f, 0.98f, 0.75f, 12, 0.1f);
		// The two teeth under the sole.
		const Limb3 l = LimbOf(*t.on.ren, s); const Pull foot = Bone(s < 0 ? 11 : 14); for (const float x : {2.f, 14.f}) { t.Solid("hachi_wood", {{}, {l.ankle.x + x, l.ankle.y + static_cast<float>(s) * (0.3f + 0.08f * x), 1.2f}}, foot, [](Builder& b) { b.Bevel(Mat::Bark, {}, {1.3f, 6.2f, 1.2f}, {}, 0.3f); }); }
		const Shell shin = Shin(t, s, At("east_lacquer", 1), 0.22f, 0.86f, -46.f, 46.f, 1.2f, [](float u, float a) { return 0.8f * Hump(a, 10.f) + 0.3f * std::sin(u * kPi); }, 0.6f, 10, 16); for (const float v : {0.f, 1.f}) { t.Trim(At("east_gold", 1), shin, v, 0.f, v, 1.f, 0.34f, 16); } for (const float h : {0.f, 1.f}) { t.Trim(At("east_gold", 1), shin, 0.f, h, 1.f, h, 0.3f, 14); }
		const Shell k = KneePlate(t, s, At("east_lacquer", 2), 7.0f, 58.f, 1.6f, 0.7f, 0.7f); t.Trim(At("east_gold", 2), k, 0.04f, 0.f, 0.04f, 1.f, 0.34f, 16); t.Trim(At("east_gold", 2), k, 0.96f, 0.f, 0.96f, 1.f, 0.34f, 16); Lotus(t, At("east_gold", 3), k.At(0.5f, 0.5f) + Vec3(0.6f, 0.f, 0.f), {1.f, 0.f, 0.1f}, 4.2f, k.Hang(0.5f, 0.5f)); t.Trim(At("east_gold", 3), shin, 0.03f, 0.5f, 0.97f, 0.5f, 0.5f, 14, 0.1f);
	}
}
} // namespace

void SewRoad(Tailor& t, ArmorSet s, GearSlot g)
{
	struct Hand { void (*head)(Tailor&); void (*chest)(Tailor&); void (*arm)(Tailor&, int); void (*feet)(Tailor&); };
	const Hand h = s == ArmorSet::Nagare ? Hand{NagaHead, NagaChest, NagaArms, NagaFeet} : Hand{HachiHead, HachiChest, HachiArms, HachiFeet};
	switch (g) { case GearSlot::Head: h.head(t); break; case GearSlot::Chest: h.chest(t); break; case GearSlot::Bracers: h.arm(t, -1); h.arm(t, 1); break; default: h.feet(t); break; }
}
} // namespace ab
