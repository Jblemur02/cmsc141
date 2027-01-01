// The two shinobi: Sumikage, the blue of a night without a moon, and Zakuro, the master in dark grey and blood red.
#include "Lamellar.h"

namespace ab
{
namespace
{
/** Creases of a cloth that is wound around a head or a neck. */
float Crease(float z, float a, float deep) { return deep * (std::sin(z * 1.35f + 0.9f * std::sin(a * kDeg * 1.5f)) + 0.5f * std::sin(z * 2.9f - a * 0.05f)); }
/** A throwing star flat on something. */
void Star(Tailor& t, const std::string& steel, const Vec3& at, const Vec3& out, float r, int points, float turn, const Pull& p)
{
	const Vec3 o = Norm(out), x = Norm(Cross(o, std::fabs(o.z) < 0.9f ? Vec3(0.f, 0.f, 1.f) : Vec3(1.f, 0.f, 0.f))), y = Cross(o, x);
	for (int i = 0; i < points; ++i) { const float a = (turn + 360.f * static_cast<float>(i) / static_cast<float>(points)) * kDeg; const Vec3 d = x * std::cos(a) + y * std::sin(a); t.Blade(steel, {at + d * (r * 0.14f), at + d * (r * 0.45f), at + d * r}, [=](float k) { return r * 0.62f * (1.f - std::pow(k, 0.8f)) + 0.04f; }, o, 0.20f, p); }
}
/** A knife with a ring at its end, in a loop. */
void Kunai(Tailor& t, const std::string& steel, const std::string& wrap, const Vec3& at, const Vec3& down, const Vec3& out, float size, const Pull& p)
{
	const Vec3 d = Norm(down); t.Blade(steel, {at, at + d * (size * 0.18f), at + d * (size * 0.58f)}, [=](float k) { return size * 0.20f * (k < 0.3f ? 0.45f + k * 1.9f : 1.f - (k - 0.3f) / 0.72f) + 0.03f; }, out, 0.32f, p);
	t.Horn(wrap, {at - d * (size * 0.34f), at - d * (size * 0.16f), at + d * (size * 0.02f)}, size * 0.045f, size * 0.05f, p, 6); const Vec3 o = Norm(out); Loop(t, steel, {{d, Cross(o, d), o}, at - d * (size * 0.40f)}, size * 0.065f, size * 0.018f, p);
}
// --- Sumikage -----------------------------------------------------------------------------------------------------------
void SumiHead(Tailor& t)
{
	HoodCut k; k.tip = 6.5f; k.room = 0.15f; k.spread = -3.2f; const Shell hood = Cloak(t, "sumi_cloth", k); Veiled(t, "sumi_cloth");
	// A band of indigo lies on the cloth, tied behind under the point, with a plate of blued iron before the brow.
	const Shell band = Headband(t, "sumi_indigo", hood, k, 179.4f, 168.6f, 3.7f);
	Board(t, "east_iron", "east_steel", band, 0.06f, 0.94f, 0.405f, 0.595f, 0.35f, 0.2f, 4, 14, 0.15f); for (const float q : {0.42f, 0.58f}) { t.Studs("east_steel", band, 0.25f, q, 0.75f, q, 2, 0.42f); }
	Knot(t, "sumi_indigo", band.At(0.5f, 0.f) + Vec3(-0.9f, 0.f, 0.f), 0.85f, Skull());
	// Ranks: rivets and a silver edge, plates over the ears, and the thin moon on his brow.
	t.Trim(At("east_steel", 1), band, 0.03f, 0.f, 0.03f, 1.f, 0.24f, 64, 0.1f); t.Studs(At("east_steel", 1), band, 0.5f, 0.64f, 0.5f, 0.90f, 5, 0.45f); t.Studs(At("east_steel", 1), band, 0.5f, 0.10f, 0.5f, 0.36f, 5, 0.45f);
	static const std::string iron = At("east_iron", 2), cord = At("sumi_indigo", 2), steel = At("east_steel", 2); const Lacing small{iron.c_str(), cord.c_str(), nullptr, steel.c_str(), nullptr, 1.1f, 0.5f, 0.8f, 0.3f, false, true};
	for (const float e : {-1.f, 1.f}) { Tailor ghost(t.on, 0); Tailor::Patch q; q.rows = 8; q.cols = 16; q.thick = 0.f; q.off = [](float, float) { return 0.4f; }; q.at = [=](float u, float h) { const float c = Lerp(72.f, 122.f, h); return k.Find(Lerp(174.f, 161.f, u), e * c); }; Laced(t, ghost.Lay("ghost", hood, q), 0.f, 1.f, 0.f, 1.f, 3, small); }
	const Vec3 m = band.At(0.3f, 0.5f) + Vec3(1.0f, 0.f, 0.f); std::vector<Vec3> moon; for (int i = 0; i <= 16; ++i) { const float a = (-205.f + 230.f * static_cast<float>(i) / 16.f) * kDeg; moon.push_back(m + Vec3(-0.5f * std::fabs(std::cos(a)), 4.4f * std::cos(a), 3.6f + 4.4f * std::sin(a))); } t.Blade(At("east_steel", 3), moon, [](float q) { return 2.1f * std::sin(q * kPi) + 0.05f; }, {1.f, 0.f, 0.1f}, 0.35f, Skull());
}
void SumiChest(Tailor& t)
{
	CloseJacket(t, "sumi_cloth", "sumi_wrap"); Sash(t, "sumi_indigo", "sumi_cloth", 0.f, false);
	// Mail looks out at the throat and between sleeve and guard. Nothing stands on his shoulders.
	Mantle(t, "east_mail", 156.5f, [](float a) { return 152.f - 7.f * std::pow(std::fabs(std::cos(a * kDeg)), 3.f); }, 0.f, 360.f, 0.30f, 0.2f, 0, 0.f, OverTorso | OverSleeve, 0.35f, 7, 60);
	const float top = 149.f, low = 104.f; const auto v = [=](float z) { return (top - z) / (top - low); };
	const Shell body = Trunk(t, top, low, 0.35f, [=](float u, float a, float r) { const float waist = Smooth(0.15f, 0.62f, u); return r * (1.f - 0.10f * waist * std::fabs(std::sin(a * kDeg)) - 0.05f * waist) + 0.12f * std::sin(a * kDeg * 8.f); });
	// The jacket is crossed tight over the breast.
	const auto side = [&](float e, float off) { Tailor::Patch p; p.rows = 16; p.cols = 30; p.thick = 0.5f; p.off = [off](float, float) { return off; }; p.at = [=](float u, float h) { const float z = Lerp(Lerp(146.f, 131.f, Smooth(0.45f, 0.85f, h)), 107.f, u), edge = Lerp(e * 24.f, -e * 30.f, Clamp01((148.f - z) / 40.f)); return Vec2{v(z), Round(Lerp(edge, e * 104.f, h))}; }; const Shell o = t.Lay("sumi_cloth", body, p); t.Trim("sumi_wrap", o, 0.f, 0.f, 1.f, 0.f, 0.75f, 22, 0.1f); }; side(1.f, 0.25f); side(-1.f, 0.70f);
	// Across the back a close vest of wrapped cloth with four rows of little plates down the spine, and one broad belt over the shoulder.
	{ Tailor::Patch p; p.v0 = v(147.f); p.v1 = v(107.f); p.h0 = Round(104.f); p.h1 = Round(256.f); p.rows = 14; p.cols = 40; p.thick = 0.5f; p.off = [](float u, float h) { return 0.45f + 0.25f * std::fabs(std::sin((u * 3.f + std::fabs(h - 0.5f) * 2.4f) * kPi * 2.f)); }; t.Lay("sumi_wrap", body, p); }
	const Lacing small{"east_iron", "sumi_indigo", nullptr, nullptr, nullptr, 1.5f, 1.3f, 1.6f, 1.1f, false, true}; Laced(t, body, v(141.f), v(112.f), Round(163.f), Round(197.f), 5, [&] { Lacing k = small; k.bare = 0.5f; return k; }());
	Strap(t, "fit_hide", "east_steel", body, v(147.f), Round(40.f), v(108.f), Round(-46.f), 3.4f, 0.55f); Strap(t, "fit_hide", "east_steel", body, v(147.f), Round(140.f), v(108.f), Round(226.f), 3.4f, -1.f);
	for (int i = 0; i < 3; ++i) { const float q = 0.20f + 0.13f * static_cast<float>(i), hh = Lerp(40.f, -46.f, q), zz = Lerp(147.f, 108.f, q); const Vec3 o = body.Out(v(zz), Round(hh)); Kunai(t, "east_steel", "sumi_indigo", body.At(v(zz), Round(hh)) + o * 1.5f, {0.f, 0.35f, -1.f}, o, 9.5f, Bone(1)); }
	// The scarf: wound round the neck, and two long torn ends that the wind has. They, the ends of the sash and those of the headband are in Drape.cpp.
	const Shell scarf = Muffler(t, "sumi_indigo", 1.5f); Knot(t, "sumi_indigo", scarf.At(0.62f, 0.05f) + Vec3(-0.5f, 0.f, 0.f), 1.35f, Blend(Bone(1), Bone(16), 0.3f));
	Winding w; w.path = Level(110.5f, 98.5f, 12); w.over = OverTorso | OverSash | OverLegs; w.cols = 64; w.rows = 18; w.lift = 0.5f; w.thick = 0.6f; w.follow = OverSash | OverTorso; w.shape = [](float u, float a, float r) { return r * (1.f - 0.06f * std::fabs(std::sin(a * kDeg)) * (1.f - u)) + Wrapped(u, a, 3.f, 0.7f) + 0.2f * std::sin(u * 30.f + a * 0.02f) - 0.9f * std::pow(std::fabs(2.f * u - 1.f), 6.f); }; const Shell sash = t.Wind("sumi_indigo", w);
	Knot(t, "sumi_indigo", sash.At(0.75f, 0.11f) + Vec3(-0.6f, 0.f, 0.f), 1.5f, Bone(0));
	// A short straight blade across the small of his back, its grip to the right.
	Sheathed(t, "east_lacquer", "east_steel", "sumi_indigo", {-17.6f, 13.5f, 108.6f}, {-16.4f, -25.f, 99.0f}, 15.f, 1.55f, Bone(0), true);
	for (const float q : {0.30f, 0.72f}) { const Vec3 at = Mix(Vec3(-17.6f, 13.5f, 108.6f), Vec3(-16.4f, -25.f, 99.0f), q); Loop(t, "sumi_indigo", {{{1.f, 0.f, 0.f}, Norm(Vec3(0.f, -0.24f, 0.97f)), Norm(Vec3(0.f, 0.97f, 0.24f))}, at}, 1.9f, 0.5f, Bone(0)); }
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s);
		// The skirt of the jacket is short and open at the sides.
		const Shell flap = Skirt(t, s, "sumi_cloth", 100.f, [](float a) { return a < 90.f ? 85.f + 4.f * Smooth(50.f, 86.f, a) : 82.f + 7.f * Smooth(120.f, 94.f, a); }, 3.f, 176.f, 0.5f, 1.2f, 4, 0.5f); t.Trim("sumi_wrap", flap, 0.99f, 0.f, 0.99f, 1.f, 0.4f, 40);
		Upper(t, s, "east_mail", 0.52f, 1.02f, 5.5f, 4.9f); const Shell cuff = Upper(t, s, "sumi_wrap", 0.58f, 0.68f, 6.15f, 6.0f, 0.4f); t.Trim("sumi_indigo", cuff, 0.5f, 0.f, 0.5f, 1.f, 0.45f, 26, 0.2f);
		// Ranks: stars on the breast, small scales that lie on the shoulder, then a fan of knives on his back.
		Star(t, At("east_steel", 1), body.At(v(136.f - 6.f * (e > 0.f ? 0.f : 1.f)), Round(e * 33.f)) + body.Out(v(136.f), Round(e * 33.f)) * 1.3f, body.Out(v(136.f), Round(e * 33.f)), 2.5f, 4, 20.f, Bone(1));
		for (int i = 2; i >= 0; --i) { const float f = static_cast<float>(i); const Shell leaf = Pauldron(t, s, At("east_iron", 2), -0.06f + 0.15f * f, 0.16f + 0.15f * f, 50.f - 4.f * f, 0.f, 0.f, 0.f, [f](float u, float a, float r) { return std::min(r, 9.4f - 0.9f * f) + 0.5f + 0.5f * u + 0.5f * Hump(a, 8.f); }, 0.5f, 6, 18); t.Trim(At("east_steel", 2), leaf, 1.f, 0.f, 1.f, 1.f, 0.22f, 18); }
		for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); const Vec3 o = body.Out(v(130.f), Round(180.f)); Kunai(t, At("east_steel", 3), At("sumi_indigo", 3), body.At(v(139.f - 1.2f * f), Round(180.f - e * (16.f + 8.f * f))) + o * 1.9f, {0.f, -e * (0.25f + 0.30f * f), -1.f}, o, 14.f, Bone(1)); }
	}
}
void SumiArms(Tailor& t, int s)
{
	Bound(t, s, "sumi_wrap", true, 0.16f, 1.03f, 8.f, 0.15f, 0.45f);
	Tailor ghost(t.on, 0); Winding w; w.path = ForeRings(t, s, 0.24f, 1.0f, 12); w.over = OverFore | OverWrist; w.side = s; w.cols = 36; w.rows = 12; w.lift = 0.85f; w.thick = 0.f; w.follow = OverFore; const Shell g = ghost.Wind("ghost", w);
	// Four narrow plates, each a little over the next, bound with two cords.
	for (int i = 0; i < 4; ++i) { const float v = 0.06f + 0.215f * static_cast<float>(i); Board(t, "east_iron", "east_steel", g, v, v + 0.24f, 0.355f, 0.645f, 0.3f + 0.1f * static_cast<float>(3 - i), 0.18f, 4, 10, 0.45f); }
	for (const float v : {0.14f, 0.86f}) { t.Trim("sumi_indigo", g, v, 0.f, v, 1.f, 0.45f, 32, 0.8f); }
	HandBack(t, s, "sumi_wrap", 1.24f, 72.f, 0.35f, 0.3f); const Shell plate = HandBack(t, s, "east_iron", 1.17f, 40.f, 0.75f, 0.4f); t.Trim("east_steel", plate, 1.f, 0.f, 1.f, 1.f, 0.2f, 10);
	t.Studs(At("east_steel", 1), g, 0.17f, 0.39f, 0.82f, 0.39f, 4, 0.45f); t.Studs(At("east_steel", 1), g, 0.17f, 0.61f, 0.82f, 0.61f, 4, 0.45f);
	t.Trim(At("east_steel", 2), g, 0.08f, 0.5f, 0.92f, 0.5f, 0.38f, 16, 1.0f); for (const float h : {0.30f, 0.70f}) { Board(t, At("sumi_indigo", 2).c_str(), nullptr, g, 0.14f, 0.86f, h - 0.05f, h + 0.05f, 0.4f, 0.2f, 5, 3, 0.3f); }
	const Limb3 l = LimbOf(*t.on.ren, s); const Vec3 go = Norm(l.elbow - l.wrist); for (int i = 0; i < 3; ++i) { const float v = 0.26f + 0.24f * static_cast<float>(i); const Vec3 o = g.Out(v, 0.5f), at = g.At(v, 0.5f) + o * 0.9f; t.Blade(At("east_steel", 3), {at - go * 1.5f, at + o * 1.3f + go * 1.0f, at + o * 3.0f + go * 4.2f}, [](float q) { return 2.5f * (1.f - q) + 0.05f; }, Norm(Cross(o, go)), 0.35f, g.Hang(v, 0.5f)); }
}
void SumiFeet(Tailor& t)
{
	t.Tuck("sumi_cloth", Tights); Shoes(t, "sumi_cloth", "sumi_wrap");
	for (const int s : {-1, 1})
	{
		// Wound from the ankle to the knee and tied there. No plate stands out.
		const Shell g = Shin(t, s, "sumi_wrap", 0.10f, 0.96f, -180.f, 180.f, 0.2f, [s](float u, float a) { return Wrapped(u, a * (s < 0 ? -1.f : 1.f), 9.f, 0.5f); }, 0.35f, t.lod == 0 ? 46 : 16); Ties(t, "sumi_indigo", g, {0.05f, 0.95f}, 0.5f, 0.15f);
		{ const Vec3 o = g.Out(0.05f, 0.72f); Knot(t, "sumi_indigo", g.At(0.05f, 0.72f) + o * 0.7f, 0.55f, Bone(s < 0 ? 10 : 13)); }
		const Shell shin = Shin(t, s, "east_iron", 0.26f, 0.80f, -32.f, 32.f, 0.85f, [](float, float a) { return 0.5f * Hump(a, 9.f); }, 0.5f, 10, 14); for (const float h : {0.f, 1.f}) { t.Trim("east_steel", shin, 0.f, h, 1.f, h, 0.2f, 14); } for (const float v : {0.f, 1.f}) { t.Trim("east_steel", shin, v, 0.f, v, 1.f, 0.2f, 12); }
		for (const float v : {0.22f, 0.78f}) { t.Trim("sumi_indigo", shin, v, 0.f, v, 1.f, 0.42f, 14, 0.2f); }
		// Tabi are split between the first two toes. A cord holds the sole.
		const Shell f = Instep(t, s, 0.12f); const float e = static_cast<float>(s); t.Trim("sumi_indigo", f, 0.60f, 0.5f - 0.075f * e, 1.f, 0.5f - 0.075f * e, 0.38f, 10, -0.05f); t.Trim("sumi_indigo", f, 0.16f, 0.02f, 0.16f, 0.98f, 0.42f, 16, 0.15f); t.Trim("sumi_indigo", f, 0.16f, 0.98f, 0.52f, 0.5f - 0.05f * e, 0.42f, 12, 0.15f); t.Trim("sumi_indigo", f, 0.16f, 0.02f, 0.52f, 0.5f - 0.05f * e, 0.42f, 12, 0.15f);
		t.Studs(At("east_steel", 1), shin, 0.5f, 0.16f, 0.5f, 0.84f, 3, 0.45f);
		const Shell cap = KneePlate(t, s, At("east_iron", 2), 5.6f, 50.f, 0.5f, 0.5f); t.Trim(At("east_steel", 2), cap, 0.04f, 0.f, 0.04f, 1.f, 0.22f, 12); t.Trim(At("east_steel", 2), cap, 0.96f, 0.f, 0.96f, 1.f, 0.22f, 12); t.Trim(At("east_steel", 2), shin, 0.02f, 0.5f, 0.98f, 0.5f, 0.28f, 16, 0.1f);
		// Knives on the outside of the calf.
		for (int i = 0; i < 2; ++i) { const float h = 0.72f + 0.08f * static_cast<float>(i); const Vec3 o = g.Out(0.4f, h); Kunai(t, At("east_steel", 3), At("sumi_indigo", 3), g.At(0.36f, h) + o * 1.2f, {0.f, 0.f, -1.f}, o, 14.f, Bone(s < 0 ? 10 : 13)); }
	}
}

// --- Zakuro -------------------------------------------------------------------------------------------------------------
void ZakuHead(Tailor& t)
{
	// No hood: his own hair, drawn back under a band of red and tied high. Two tails of it are in Drape.cpp.
	HoodCut k; k.room = -0.35f; Tailor ghost(t.on, 0); const Shell guide = Cloak(ghost, "ghost", k);
	t.Copy(Under::Hair, "hair", 0.f, [k](Vec3& p, const Vec3&)
	{
		if (p.z > 181.f) { p.z = 181.f + (p.z - 181.f) * 0.66f; } const float z = std::min(p.z, 186.9f), a = std::atan2(p.y, p.x - 4.6f) / kDeg, band = Lerp(173.5f, 179.6f, 0.5f + 0.5f * std::cos(a * kDeg)); const Vec3 mid{4.6f, 0.f, p.z};
		const float most = Dist2D(k.Place(k.Find(z, a).x, a), mid) + 0.1f + 3.2f * Smooth(band - 2.2f, band - 8.f, p.z), r = Dist2D(p, mid); if (r > most) { p = mid + (p - mid) * (most / r); } return true;
	});
	{ Tailor::Cap c; c.over = OverSkull; c.l0 = 12.f; c.lift = 0.35f; c.cols = 36; c.rows = 10; c.thick = 0.f; c.shade = 120; c.span = [](float l, float& a0, float& a1) { a0 = Lerp(60.f, 0.f, Smooth(20.f, 42.f, l)); a1 = 360.f - a0; }; t.Dome("hair", c); }
	const Vec3 tie{-10.2f, 0.f, 182.4f}; const int locks = t.lod == 0 ? 15 : 7;
	for (int i = 0; i < locks; ++i) { const float a = 6.2832f * static_cast<float>(i) / static_cast<float>(locks), w = std::sin(static_cast<float>(i) * 12.9f), y = std::cos(a), u = std::sin(a); t.Horn("hair", Curve3({tie + Vec3(5.5f, 2.6f * y, -1.6f + 1.4f * u), tie + Vec3(0.f, 1.1f * y, 1.1f * u), tie + Vec3(-4.5f, 2.3f * y, 2.6f + 1.9f * u + w), tie + Vec3(-8.5f - w, 3.6f * y, 0.4f + 2.2f * u), tie + Vec3(-11.0f - w, 4.3f * y, -7.5f + 1.5f * u), tie + Vec3(-11.5f - w, 4.6f * y, -15.f + 4.f * w)}, 12), 0.95f, 0.30f, Skull(), 6); }
	t.Horn("zaku_red", {tie + Vec3(1.1f, 0.f, -0.3f), tie + Vec3(-1.3f, 0.f, 0.3f)}, 2.1f, 2.1f, Skull(), 12); t.Horn("east_iron", {tie + Vec3(0.3f, 0.f, -0.1f), tie + Vec3(-0.5f, 0.f, 0.1f)}, 2.45f, 2.45f, Skull(), 12);
	Winding n; n.path = Level(162.f, 150.5f, 10, 5.5f); n.over = OverFace; n.a0 = -180.f; n.a1 = 180.f; n.cols = 52; n.rows = 10; n.lift = 0.8f; n.thick = 0.4f; n.base = 8.5f; n.shape = [](float u, float a, float r) { return std::min(r, 11.0f) - 1.2f * std::sin(u * kPi) + 3.4f * u * u + Crease(162.f - 11.f * u, a, 0.25f); }; const Measures& neck = t.on; n.hang = [&neck](const Vec3& p, const Pull&) { return neck.Near(p, OverFace); }; t.Wind("zaku_dark", n);
	HalfMask m; m.snarl = 1.5f; m.cheek = 1.5f; m.nose = 2.2f; m.bite = "east_bone"; m.dark = "zaku_dark"; const Shell mask = Menpo(t, "east_steel", "east_iron", m); t.Studs("east_iron", mask, 0.30f, 0.06f, 0.30f, 0.16f, 2, 0.6f); t.Studs("east_iron", mask, 0.30f, 0.84f, 0.30f, 0.94f, 2, 0.6f);
	const Shell band = Headband(t, "zaku_red", guide, k, 179.6f, 173.5f, 4.0f, 0.6f); Board(t, "east_steel", "east_iron", band, 0.06f, 0.94f, 0.40f, 0.60f, 0.6f, 0.24f, 4, 14, 0.2f); for (int i = -1; i <= 1; ++i) { t.Trim("east_iron", band, 0.16f, 0.5f + 0.028f * static_cast<float>(i) + 0.012f, 0.84f, 0.5f + 0.028f * static_cast<float>(i) - 0.012f, 0.24f, 6, 0.75f); } Knot(t, "zaku_red", band.At(0.5f, 0.f) + Vec3(-0.9f, 0.f, 0.f), 0.85f, Skull());
	for (const float s : {-1.f, 1.f})
	{
		const auto p = [&](float x, float y, float z) { return Vec3(x, s * y, z); };
		// Ranks: rings and a red seam, hooked blades at the temples, and two short horns of black steel.
		Loop(t, At("east_iron", 1), {Mat3::From({90.f, 0.f, 0.f}), p(8.f, 11.6f, 166.5f)}, 1.7f, 0.36f, Skull()); t.Trim(At("zaku_red", 1), band, 0.02f, s > 0.f ? 0.62f : 0.02f, 0.02f, s > 0.f ? 0.98f : 0.38f, 0.34f, 22, 0.1f);
		t.Blade(At("east_steel", 2), Curve3({p(8.f, 13.0f, 176.f), p(3.f, 15.5f, 179.f), p(-3.f, 16.0f, 184.f), p(-7.5f, 14.0f, 191.f)}, 12), [](float q) { return 3.0f * (1.f - std::pow(q, 1.6f)) + 0.05f; }, p(0.3f, 1.f, 0.2f), 0.4f, Skull());
		t.Horn(At("east_iron", 3), Curve3({p(14.6f, 4.6f, 183.f), p(17.0f, 6.0f, 187.f), p(17.0f, 7.8f, 192.f), p(14.0f, 8.4f, 197.f)}, 12), 1.7f, 0.10f, Skull(), 9); t.Solid(At("fit_light", 3), {{}, p(15.6f, 3.05f, 171.5f)}, Skull(), [](Builder& b) { b.Ball(Mat::Gold, {}, {0.35f, 0.55f, 0.30f}, 8, 5); });
	}
}
/** A round pot of clay with a fuse, full of smoke. */
void Pot(Tailor& t, const std::string& clay, const std::string& band, const Vec3& at, float r, const Pull& p) { const int n = t.lod == 0 ? 14 : 7; t.Solid(clay, {{}, at}, p, [&](Builder& b) { b.Ball(Mat::Bronze, {}, {r, r, r}, n, n / 2 + 1); b.Lathe(Mat::Bronze, {0.f, 0.f, r * 0.86f}, {{r * 0.42f, 0.f}, {r * 0.46f, r * 0.34f}, {r * 0.26f, r * 0.36f}, {0.f, r * 0.30f}}, n); }); Loop(t, band, {{}, at}, r + 0.08f, 0.22f, p); t.Horn(band, {at + Vec3(0.f, 0.f, r * 1.1f), at + Vec3(0.2f, 0.3f, r * 1.6f), at + Vec3(0.6f, 0.2f, r * 2.0f)}, 0.16f, 0.12f, p, 5); }
void ZakuChest(Tailor& t)
{
	CloseJacket(t, "zaku_dark", "zaku_cloth", 0.15f, 0.74f); Sash(t, "zaku_red", "zaku_dark", 0.1f, false);
	const float top = 148.f, low = 104.f; const auto v = [=](float z) { return (top - z) / (top - low); };
	// A coat crossed tight over mail, its left side over the right, edged in red.
	Mantle(t, "east_mail", 157.f, [](float a) { return 150.f - 8.f * std::pow(std::fabs(std::cos(a * kDeg)), 3.f); }, 0.f, 360.f, 0.35f, 0.3f, 0, 0.f, OverTorso | OverSleeve, 0.35f, 9, 60); const Shell body = Trunk(t, top, low, 0.45f, [](float u, float a, float r) { return r * (1.f - 0.09f * Smooth(0.15f, 0.62f, u) * std::fabs(std::sin(a * kDeg))) + 0.15f * std::sin(a * kDeg * 8.f); });
	const auto side = [&](float s, float off) { Tailor::Patch p; p.rows = 16; p.cols = 34; p.thick = 0.6f; p.off = [off](float, float) { return off; }; p.at = [=](float u, float h) { const float z = Lerp(Lerp(145.f, 128.f, Smooth(0.45f, 0.80f, h)), 106.f, u), edge = Lerp(s * 30.f, -s * 34.f, Clamp01((146.f - z) / 36.f)); return Vec2{v(z), Round(Lerp(edge, s * 120.f, h))}; }; const Shell o = t.Lay("zaku_cloth", body, p); t.Trim("zaku_red", o, 0.f, 0.f, 1.f, 0.f, 0.62f, 22, 0.15f); }; side(1.f, 0.35f); side(-1.f, 0.85f);
	{ Tailor::Patch p; p.v0 = v(147.f); p.v1 = v(106.f); p.h0 = Round(112.f); p.h1 = Round(248.f); p.rows = 16; p.cols = 44; p.thick = 0.6f; p.off = [](float, float) { return 0.9f; }; t.Lay("zaku_cloth", body, p); } const Lacing small{"east_iron", "zaku_red", nullptr, nullptr, nullptr, 1.5f, 0.5f, 0.9f, 0.3f, false, true}; Laced(t, body, v(140.f), v(112.f), Round(150.f), Round(210.f), 5, [&] { Lacing k = small; k.out = 1.7f; k.in = 1.2f; return k; }());
	// The scarf: wound twice around his neck, and two ends that the wind has, see Drape.cpp.
	const Shell scarf = Muffler(t, "zaku_red", 2.1f); Knot(t, "zaku_red", scarf.At(0.60f, 0.06f) + Vec3(-0.6f, 0.f, 0.f), 1.7f, Blend(Bone(1), Bone(16), 0.3f));
	// The belt, with everything he needs: knives in front, pots of smoke at the sides.
	Winding w; w.path = Level(109.f, 98.f, 10); w.over = OverTorso | OverSash | OverLegs; w.cols = 64; w.rows = 14; w.lift = 1.3f; w.thick = 0.6f; w.follow = OverSash | OverTorso; w.shape = [](float u, float a, float r) { return r + Wrapped(u, a, 2.f, 0.6f); }; const Shell belt = t.Wind("zaku_red", w); Tailor ghost(t.on, 0); Winding q = w; q.path = Level(105.5f, 101.5f, 5); q.lift = 2.3f; q.shape = nullptr; const Shell hide = t.Wind("fit_hide", q); t.Plate("east_steel", hide, 0.5f, 0.5f, {0.5f, 2.2f, 2.3f}, 0.4f);
	for (int i = 0; i < 4; ++i) { const float h = 0.5f + (static_cast<float>(i) - 1.5f) * 0.045f + (i > 1 ? 0.045f : -0.045f); const Vec3 o = hide.Out(0.5f, h); Kunai(t, "east_steel", "zaku_red", hide.At(0.3f, h) + o * 0.9f, {0.f, 0.f, -1.f}, o, 11.f, Blend(hide.Hang(0.5f, h), Bone(h < 0.5f ? 9 : 12), 0.3f)); }
	for (const int s : {-1, 1})
	{
		const float e = static_cast<float>(s); for (int i = 0; i < 2; ++i) { const float h = 0.5f + e * (0.235f + 0.060f * static_cast<float>(i)); Pot(t, "east_lacquer", "zaku_red", hide.At(0.9f, h) + hide.Out(0.9f, h) * 2.6f + Vec3(0.f, 0.f, -2.4f), 2.7f, hide.Hang(0.9f, h)); }
		// The tails of the coat, cut in points.
		const Shell flap = Skirt(t, s, "zaku_cloth", 101.f, [](float a) { return a < 60.f ? Lerp(88.f, 74.f, Smooth(4.f, 60.f, a)) : a < 120.f ? 78.f : Lerp(78.f, 84.f, Smooth(120.f, 178.f, a)); }, 24.f, 177.f, 0.9f, 3.4f, 6, 0.9f); t.Trim("zaku_red", flap, 0.99f, 0.f, 0.99f, 1.f, 0.42f, 40);
		Upper(t, s, "east_mail", 0.48f, 1.04f, 6.0f, 5.5f);
		// Shoulders of steel leaves, each with a point.
		for (int i = 2; i >= 1; --i) { const float f = static_cast<float>(i); const Shell p = Pauldron(t, s, i == 1 ? "east_iron" : "east_steel", 0.02f + 0.17f * f, 0.24f + 0.17f * f, 62.f - 5.f * f, 0.f, 0.f, 0.f, [f](float u, float a, float r) { return std::min(r, 9.3f - 0.6f * f) + 0.6f + 0.7f * u + 0.7f * Hump(a, 9.f); }, 0.55f, 5, 20); t.Trim("zaku_red", p, 0.94f, 0.03f, 0.94f, 0.97f, 0.34f, 20, 0.15f); }
		{ const Shell cap = Spaulder(t, s, "east_steel", 9.9f, 18.f, {0.f, -0.6f, -0.6f}, [](float l, float, float r) { return r + 0.5f * Smooth(40.f, 18.f, l); }, 0.6f); t.Trim("zaku_red", cap, 0.f, 0.f, 0.f, 1.f, 0.4f, 40, 0.05f); t.Studs("east_iron", cap, 0.16f, 0.f, 0.16f, 0.92f, 12, 0.5f); }
		// Ranks: throwing stars on the breast, a second edge on the shoulders, and two crossed short blades on his back.
		Star(t, At("east_steel", 1), body.At(v(133.f), Round(e * 26.f)) + body.Out(v(133.f), Round(e * 26.f)) * 1.9f, body.Out(v(133.f), Round(e * 26.f)), 2.9f, 6, 0.f, Bone(1));
		const Limb3 l = LimbOf(*t.on.ren, s); for (int i = 0; i < 3; ++i) { const float f = static_cast<float>(i); const Vec3 o = l.shoulder + Vec3(5.f - 5.f * f, e * 7.5f, 7.6f - 0.6f * std::fabs(f - 1.f)); t.Blade(At("east_steel", 2), Curve3({o, o + Vec3(-0.5f, e * 3.5f, 3.5f), o + Vec3(-1.5f, e * 5.f, 8.5f - std::fabs(f - 1.f) * 2.f)}, 8), [](float k) { return 2.8f * (1.f - std::pow(k, 1.5f)) + 0.05f; }, {1.f, 0.f, 0.f}, 0.4f, Bone(s < 0 ? 17 : 18)); }
		const Vec3 a = body.At(v(112.f), Round(180.f + e * 26.f)) + Vec3(-3.6f - 0.9f * (e + 1.f), 0.f, 0.f), b = body.At(v(146.f), Round(180.f - e * 34.f)) + Vec3(-3.8f - 0.9f * (e + 1.f), -e * -3.f, 6.f), d = Norm(b - a); t.Horn(At("east_lacquer", 3), {a, Mix(a, b, 0.5f) + Vec3(-0.4f, 0.f, 0.f), b}, 1.25f, 1.4f, Bone(1), 9); t.Horn(At("zaku_red", 3), {b + d * 0.9f, b + d * 12.f}, 1.15f, 1.2f, Bone(1), 9); const Vec3 x = Norm(Cross(d, Vec3(1.f, 0.f, 0.f))); t.Solid(At("east_steel", 3), {{x, Cross(d, x), d}, b + d * 0.5f}, Bone(1), [](Builder& k) { k.Bevel(Mat::Bronze, {}, {2.5f, 2.1f, 0.35f}, {}, 0.3f); });
	}
}
void ZakuArms(Tailor& t, int s)
{
	Bound(t, s, "zaku_dark", true, 0.16f, 1.03f, 7.f, 0.35f); Tailor ghost(t.on, 0); Winding w; w.path = ForeRings(t, s, 0.22f, 1.0f, 12); w.over = OverFore | OverWrist; w.side = s; w.cols = 36; w.rows = 12; w.lift = 1.15f; w.thick = 0.f; w.follow = OverFore; const Shell g = ghost.Wind("ghost", w);
	Board(t, "east_steel", "east_iron", g, 0.06f, 0.94f, 0.33f, 0.67f, 0.45f, 0.26f, 10, 14, 0.7f); for (const float v : {0.18f, 0.50f, 0.82f}) { t.Trim("zaku_red", g, v, 0.f, v, 1.f, 0.55f, 32, 1.0f); }
	// The claws: four hooks that stand before the knuckles, on a bar across the back of the hand.
	const Shell hand = HandBack(t, s, "zaku_dark", 1.24f, 74.f, 0.35f, 0.3f); const Limb3 l = LimbOf(*t.on.ren, s); const Vec3 go = Norm(l.wrist - l.elbow); const Pull p = Bone(s < 0 ? 5 : 8); Board(t, "east_iron", nullptr, hand, 0.30f, 0.95f, 0.16f, 0.84f, 0.5f, 0.2f, 4, 10, 0.3f);
	for (int i = 0; i < 4; ++i) { const float h = 0.20f + 0.20f * static_cast<float>(i); const Vec3 o = hand.Out(0.8f, h), at = hand.At(0.75f, h) + o * 1.1f; t.Blade("east_steel", Curve3({at - go * 1.5f, at + go * 4.f + o * 1.3f, at + go * 9.f + o * 0.9f, at + go * 12.8f - o * 2.4f}, 12), [](float q) { return 1.35f * (1.f - std::pow(q, 2.2f)) + 0.04f; }, Norm(Cross(go, o)), 0.30f, p); }
	t.Studs(At("east_iron", 1), g, 0.34f, 0.36f, 0.34f, 0.64f, 4, 0.6f); t.Studs(At("east_iron", 1), g, 0.66f, 0.36f, 0.66f, 0.64f, 4, 0.6f);
	for (int i = 0; i < 3; ++i) { const float v = 0.20f + 0.27f * static_cast<float>(i); const Vec3 o = g.Out(v, 0.5f), at = g.At(v, 0.5f) + o * 1.0f; t.Blade(At("east_steel", 2), Curve3({at + go * 2.f, at + o * 1.9f - go * 1.0f, at + o * 3.4f - go * 5.2f}, 7), [](float q) { return 3.2f * (1.f - std::pow(q, 1.4f)) + 0.05f; }, Norm(Cross(o, go)), 0.4f, g.Hang(v, 0.5f)); }
	t.Trim(At("zaku_red", 3), g, 0.08f, 0.40f, 0.92f, 0.40f, 0.45f, 16, 1.1f); t.Trim(At("zaku_red", 3), g, 0.08f, 0.60f, 0.92f, 0.60f, 0.45f, 16, 1.1f); for (const float h : {0.27f, 0.73f}) { Kunai(t, At("east_steel", 3), At("zaku_red", 3), g.At(0.36f, h) + g.Out(0.36f, h) * 0.8f, go, g.Out(0.36f, h), 12.f, g.Hang(0.5f, h)); }
}
void ZakuFeet(Tailor& t)
{
	t.Tuck("zaku_cloth", [](float z) { return Tights(z) + 0.9f * Smooth(50.f, 60.f, z); }); Shoes(t, "zaku_dark", "zaku_cloth");
	for (const int s : {-1, 1})
	{
		const Shell g = Shin(t, s, "zaku_dark", 0.10f, 0.96f, -180.f, 180.f, 0.25f, [s](float u, float a) { return Wrapped(u, a * (s < 0 ? -1.f : 1.f), 9.f, 0.5f); }, 0.35f, t.lod == 0 ? 46 : 16); Ties(t, "zaku_red", g, {0.05f, 0.95f}, 0.55f, 0.15f); const Shell shin = Shin(t, s, "east_steel", 0.16f, 0.88f, -42.f, 42.f, 0.95f, [](float u, float a) { return 1.1f * Hump(a, 11.f) + 0.3f * std::sin(u * kPi); }, 0.6f, 12, 18); for (const float h : {0.f, 1.f}) { t.Trim("east_iron", shin, 0.f, h, 1.f, h, 0.28f, 14); } for (const float v : {0.f, 1.f}) { t.Trim("east_iron", shin, v, 0.f, v, 1.f, 0.28f, 14); } for (const float v : {0.24f, 0.74f}) { t.Trim("zaku_red", shin, v, 0.f, v, 1.f, 0.6f, 16, 0.2f); }
		const Shell k = KneePlate(t, s, "east_iron", 7.0f, 56.f, 0.9f, 1.0f, 0.6f); t.Trim("east_steel", k, 0.04f, 0.f, 0.04f, 1.f, 0.3f, 14); t.Trim("east_steel", k, 0.96f, 0.f, 0.96f, 1.f, 0.3f, 14);
		const Shell f = Instep(t, s, 0.12f); const float e = static_cast<float>(s); t.Trim("zaku_red", f, 0.60f, 0.5f - 0.075f * e, 1.f, 0.5f - 0.075f * e, 0.38f, 10, -0.05f); t.Trim("zaku_red", f, 0.16f, 0.02f, 0.16f, 0.98f, 0.5f, 16, 0.15f); { Tailor::Patch p; p.v0 = 0.20f; p.v1 = 0.90f; p.h0 = 0.24f; p.h1 = 0.76f; p.rows = 8; p.cols = 12; p.thick = 0.5f; p.off = [](float u, float) { return 0.5f + 0.35f * std::fabs(std::sin(u * kPi * 3.f)); }; t.Lay("east_steel", f, p); }
		t.Studs(At("east_iron", 1), shin, 0.50f, 0.14f, 0.50f, 0.86f, 4, 0.6f); const Vec3 o = k.Out(0.2f, 0.5f); t.Blade(At("east_steel", 2), Curve3({k.At(0.4f, 0.5f) + o * 0.3f, k.At(0.1f, 0.5f) + o * 1.5f, k.At(0.f, 0.5f) + o * 2.2f + Vec3(0.f, 0.f, 6.f)}, 8), [](float q) { return 4.2f * (1.f - std::pow(q, 1.6f)) + 0.05f; }, o, 0.5f, k.Hang(0.3f, 0.5f));
		for (const float a : {0.2f, 0.8f}) { const Vec3 r = g.Out(0.55f, a), at = g.At(0.55f, a) + r * 0.9f; t.Blade(At("east_steel", 3), Curve3({at + Vec3(0.f, 0.f, -4.f), at + r * 1.6f + Vec3(-1.f, 0.f, 1.f), at + r * 3.6f + Vec3(-3.f, 0.f, 7.f)}, 8), [](float q) { return 3.0f * (1.f - std::pow(q, 1.5f)) + 0.05f; }, {1.f, 0.f, 0.3f}, 0.4f, Bone(s < 0 ? 10 : 13)); }
	}
}
} // namespace

void SewShinobi(Tailor& t, ArmorSet s, GearSlot g)
{
	struct Hand { void (*head)(Tailor&); void (*chest)(Tailor&); void (*arm)(Tailor&, int); void (*feet)(Tailor&); };
	const Hand h = s == ArmorSet::Sumikage ? Hand{SumiHead, SumiChest, SumiArms, SumiFeet} : Hand{ZakuHead, ZakuChest, ZakuArms, ZakuFeet};
	switch (g) { case GearSlot::Head: h.head(t); break; case GearSlot::Chest: h.chest(t); break; case GearSlot::Bracers: h.arm(t, -1); h.arm(t, 1); break; default: h.feet(t); break; }
}
} // namespace ab
