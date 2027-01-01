#include "FarKit.h"

// The Mirror Coast: lighthouses that went dark, the palace the tide walks through, and the people who rake salt below them.
namespace ab
{
using namespace farkit;
namespace
{
using B = Builder;

/** Blocks laid in rings. `Keep` says which of them still stand. Only for the detailed mesh. */
void Rings(B& b, Rng& r, Mat m, float z0, float z1, const std::function<float(float)>& Radius, float deep, float high, const std::function<bool(float, float)>& Keep)
{
	int row = 0;
	for (float z = z0; z < z1; ++row)
	{
		const float h = std::min(high * r.R(0.92f, 1.08f), z1 - z), rad = Radius(z + h * 0.5f);
		const int n = std::max(8, static_cast<int>(rad * 6.283f / 92.f));
		for (int i = 0; i < n; ++i)
		{
			const float step = 360.f / F(n), a = (F(i) + (row % 2 ? 0.5f : 0.f)) * step;
			if (!Keep(a, z + h * 0.5f)) { continue; }
			b.Bevel(m, YawDir(a) * (rad - deep + r.R(-1.f, 2.5f)) + Vec3(0.f, 0.f, z + h * 0.5f), {deep, rad * std::tan(step * 0.5f * kDeg) - 0.6f, h * 0.5f - 0.4f}, {0.f, a, 0.f}, r.R(1.6f, 3.6f));
		}
		z += h;
	}
}
/** A pointed arch between two piers, `half` wide and springing at `spring`. The wall above it reaches `top`. Runs along Y, faces X. */
void Arch(B& b, Mat m, const Vec3& foot, float half, float spring, float top, float deep, bool along)
{
	const float rise = half * 1.25f;
	const int n = b.fine ? 14 : 5;
	const auto At = [&](float t) { const float a = t * kPi; return Vec3(-std::cos(a) * half, 0.f, spring + std::pow(std::max(0.f, std::sin(a)), 0.72f) * rise); };
	const auto To = [&](float y, float x, float z) { return foot + (along ? Vec3(y, x, z) : Vec3(x, y, z)); };
	for (int i = 0; i < n; ++i)
	{
		const Vec3 p = At(F(i) / F(n)), q = At(F(i + 1) / F(n));
		for (const float s : {-1.f, 1.f}) { b.Quad(m, To(p.x, s * deep, p.z), To(q.x, s * deep, q.z), To(q.x, s * deep, top), To(p.x, s * deep, top), along ? Vec3(0.f, s, 0.f) : Vec3(s, 0.f, 0.f)); }
		b.Quad(Mat::PorcelainBlue, To(p.x, -deep, p.z), To(p.x, deep, p.z), To(q.x, deep, q.z), To(q.x, -deep, q.z), To(0.f, 0.f, spring) - To((p.x + q.x) * 0.5f, 0.f, (p.z + q.z) * 0.5f));
		if (b.fine) { for (const float s : {-1.f, 1.f}) { const Vec3 a = To(p.x, s * (deep + 2.f), p.z), c = To(q.x, s * (deep + 2.f), q.z); b.Limb(Mat::Stone, {{a, 7.f}, {c, 7.f}}, 6); } }
	}
}
/** Water marks, weed and salt round the foot of something the sea reaches twice a day. */
void Tideline(B& b, Rng& r, float hx, float hy, float z)
{
	if (!b.fine) { return; }
	for (int i = 0; i < 60; ++i)
	{
		const bool x = r.P(hy / (hx + hy)); const float s = r.P(0.5f) ? 1.f : -1.f;
		const Vec3 at = x ? Vec3(s * hx, r.R(-hy, hy), z + r.R(-60.f, 26.f)) : Vec3(r.R(-hx, hx), s * hy, z + r.R(-60.f, 26.f));
		b.Boulder(i % 3 ? Mat::Salt : Mat::StoneMoss, at, {r.R(6.f, 22.f), r.R(6.f, 22.f), r.R(4.f, 12.f)}, static_cast<uint32_t>(i) + 5u, 8, 5);
	}
}
} // namespace

/** The light on the cliff: 46 m of limewashed stone with a stair wound round the outside. Two turns up, one flight has fallen. */
void LighthousePiece(B& b)
{
	Rng r(46u);
	const auto Radius = [](float z) { return Lerp(560.f, 330.f, std::pow(Clamp01(z / 3400.f), 0.8f)); };
	b.Tube(Mat::StoneDark, {0.f, 0.f, -kDeep}, {0.f, 0.f, 60.f}, 900.f, 860.f, b.fine ? 40 : 12); Prism(b, {0.f, 0.f, -kDeep}, 900.f, 860.f, kDeep + 60.f, 8);
	std::vector<Vec2> skin;
	for (int i = 0; i <= 8; ++i) { const float z = 60.f + 3340.f * F(i) / 8.f; skin.push_back({Radius(z) - (b.fine ? 10.f : 0.f), z}); }
	if (b.fine) { Rings(b, r, Mat::Plaster, 60.f, 3400.f, Radius, 26.f, 58.f, [&](float a, float z) { return Fbm(a * 0.05f, z * 0.004f, 3, 9u) < 0.66f || z < 200.f; }); b.Lathe(Mat::Stone, {}, skin, 40); }
	else { b.Lathe(Mat::Plaster, {}, skin, 16); }
	for (const float z : {1240.f, 1330.f, 2440.f, 2530.f}) { b.Tube(Mat::PorcelainBlue, {0.f, 0.f, z}, {0.f, 0.f, z + 46.f}, Radius(z) + 5.f, Radius(z + 46.f) + 5.f, b.fine ? 48 : 16); }
	for (int i = 0; i < 4; ++i) { const float z0 = 60.f + 835.f * F(i); Prism(b, {0.f, 0.f, z0}, Radius(z0), Radius(z0 + 835.f), 835.f, 6); Prism(b, {0.f, 0.f, z0}, Radius(z0), Radius(z0 + 835.f), 835.f, 6, ST_Rough, 30.f); }
	// The stair: slabs let into the wall, 42 cm at a time.
	const int steps = 78;
	for (int i = 0; i < steps; ++i)
	{
		if (i >= 44 && i < 48) { if (b.fine) { const float z = 102.f + 42.f * F(i), a = 20.f + 10.4f * F(i); b.Bevel(Mat::Stone, YawDir(a) * (Radius(z) + 6.f) + Vec3(0.f, 0.f, z - 10.f), {r.R(10.f, 30.f), 40.f, 9.f}, {0.f, a, r.R(-8.f, 8.f)}, 3.f); } continue; }
		const float z = 102.f + 42.f * F(i), a = 20.f + 10.4f * F(i), rad = Radius(z) + 62.f;
		b.Box(Mat::Stone, YawDir(a) * rad + Vec3(0.f, 0.f, z - 12.f), {82.f, rad * 0.107f, 12.f}, {0.f, a, 0.f}, true, ST_Rough);
		if (i % 6 == 3) { b.Tube(Mat::Bronze, YawDir(a) * (rad + 74.f) + Vec3(0.f, 0.f, z), YawDir(a) * (rad + 74.f) + Vec3(0.f, 0.f, z + 96.f), 2.6f, 2.6f, 6); }
		if (i % 6 == 3 && i + 6 < steps && (i + 6 < 44 || i >= 48)) { const float z1 = z + 252.f, a1 = a + 62.4f; Vec3 p = YawDir(a) * (rad + 74.f) + Vec3(0.f, 0.f, z + 92.f); for (int k = 1; k <= 4; ++k) { const float t = F(k) / 4.f; const Vec3 q = YawDir(Lerp(a, a1, t)) * (Radius(Lerp(z, z1, t)) + 136.f) + Vec3(0.f, 0.f, Lerp(z, z1, t) + 92.f - 40.f * t * (1.f - t)); b.Tube(Mat::Rope, p, q, 1.8f, 1.8f, b.fine ? 6 : 3); p = q; } }
	}
	for (int i = 0; i < 4; ++i) { const float a = 200.f + 100.f * F(i), z = 560.f + 700.f * F(i); b.Box(Mat::PaperDim, YawDir(a) * (Radius(z) - 4.f) + Vec3(0.f, 0.f, z), {9.f, 34.f, 62.f}, {0.f, a, 0.f}, false); b.Box(Mat::Stone, YawDir(a) * (Radius(z) + 4.f) + Vec3(0.f, 0.f, z - 70.f), {16.f, 50.f, 8.f}, {0.f, a, 0.f}, false); b.Box(Mat::Stone, YawDir(a) * (Radius(z) + 4.f) + Vec3(0.f, 0.f, z + 70.f), {16.f, 50.f, 10.f}, {0.f, a, 0.f}, false); }
	b.Box(Mat::WoodRed, YawDir(-24.f) * 548.f + Vec3(0.f, 0.f, 180.f), {12.f, 70.f, 122.f}, {0.f, -24.f, 0.f}, false);
	// Gallery, lamp room and cap. The great lens hangs dark in its ring.
	b.Lathe(Mat::Stone, {0.f, 0.f, 3270.f}, {{330.f, 0.f}, {430.f, 80.f}, {520.f, 110.f}, {524.f, 142.f}, {0.1f, 142.f}}, b.fine ? 48 : 16); Prism(b, {0.f, 0.f, 3380.f}, 500.f, 522.f, 32.f, 8);
	for (int i = 0; i < 16; ++i) { const Vec3 p = YawDir(22.5f * F(i)) * 506.f + Vec3(0.f, 0.f, 3412.f), q = YawDir(22.5f * F(i + 1)) * 506.f + Vec3(0.f, 0.f, 3412.f); b.Tube(Mat::Bronze, p, p + Vec3(0.f, 0.f, 100.f), 4.f, 4.f, 6); if (i != 9) { b.Tube(Mat::Bronze, p + Vec3(0.f, 0.f, 98.f), q + Vec3(0.f, 0.f, 98.f), 4.f, 4.f, 6); b.Tube(Mat::Bronze, p + Vec3(0.f, 0.f, 52.f), q + Vec3(0.f, 0.f, 52.f), 2.4f, 2.4f, 5); } }
	b.Tube(Mat::StoneDark, {0.f, 0.f, 3412.f}, {0.f, 0.f, 3500.f}, 296.f, 290.f, b.fine ? 32 : 8); Prism(b, {0.f, 0.f, 3412.f}, 296.f, 290.f, 88.f, 8);
	for (int i = 0; i < 8; ++i) { const Vec3 d = YawDir(45.f * F(i) + 22.5f); b.Box(Mat::Bronze, d * 280.f + Vec3(0.f, 0.f, 3700.f), {8.f, 8.f, 204.f}, {0.f, 45.f * F(i) + 22.5f, 0.f}); if (i != 5 && i != 6) { b.Box(Mat::Ice, YawDir(45.f * F(i)) * 258.f + Vec3(0.f, 0.f, 3700.f), {1.4f, 102.f, 196.f}, {0.f, 45.f * F(i), 0.f}, false); } }
	b.Lathe(Mat::Bronze, {0.f, 0.f, 3896.f}, {{330.f, -10.f}, {336.f, 14.f}, {250.f, 90.f}, {120.f, 190.f}, {50.f, 250.f}, {58.f, 290.f}, {30.f, 330.f}, {8.f, 350.f}, {6.f, 560.f}, {0.1f, 566.f}}, b.fine ? 40 : 12); Prism(b, {0.f, 0.f, 3890.f}, 330.f, 60.f, 260.f, 6);
	b.Lathe(Mat::Mirror, {0.f, 0.f, 3560.f}, {{40.f, 0.f}, {104.f, 60.f}, {120.f, 130.f}, {104.f, 200.f}, {40.f, 260.f}}, b.fine ? 32 : 10); b.Tube(Mat::Bronze, {0.f, 0.f, 3500.f}, {0.f, 0.f, 3560.f}, 50.f, 40.f, 12);
	for (const float z : {3620.f, 3690.f, 3760.f}) { b.Tube(Mat::Bronze, {0.f, 0.f, z - 4.f}, {0.f, 0.f, z + 4.f}, 126.f, 126.f, b.fine ? 32 : 10, false, false); }
}
/** What a winter left of another: a shell 21 m high, open on one side, its lamp room in the grass beside it. */
void LighthouseRuinPiece(B& b)
{
	Rng r(77u);
	const auto Radius = [](float z) { return Lerp(520.f, 400.f, Clamp01(z / 2200.f)); };
	const auto Top = [](float a) { const float c = std::cos((a - 200.f) * kDeg); return 1120.f + 860.f * c + 240.f * Fbm(a * 0.045f, 3.f, 3, 15u); };
	const auto Keep = [&](float a, float z) { const float w = Wrap180(a - 20.f); return z < Top(a) && !(std::fabs(w) < 17.f && z < 320.f) && !(std::fabs(Wrap180(a - 150.f)) < 6.f && std::fabs(z - 780.f) < 80.f); };
	b.Tube(Mat::StoneDark, {0.f, 0.f, -kDeep}, {0.f, 0.f, 24.f}, 660.f, 640.f, b.fine ? 40 : 12); Prism(b, {0.f, 0.f, -kDeep}, 660.f, 640.f, kDeep + 24.f, 8);
	if (b.fine) { Rings(b, r, Mat::Plaster, 24.f, 2300.f, Radius, 40.f, 60.f, Keep); }
	for (int i = 0; i < 12; ++i)
	{
		const float a = 30.f * F(i) + 20.f, z0 = i == 0 ? 320.f : 24.f, z1 = std::max(z0 + 40.f, Top(a) - 20.f), rad = Radius((z0 + z1) * 0.5f) - 40.f;
		if (!b.fine) { b.Box(Mat::Plaster, YawDir(a) * rad + Vec3(0.f, 0.f, (z0 + z1) * 0.5f), {40.f, rad * 0.28f, (z1 - z0) * 0.5f}, {0.f, a, 0.f}, false); }
		b.SolidBox(YawDir(a) * rad + Vec3(0.f, 0.f, (z0 + z1) * 0.5f), {40.f, rad * 0.28f, (z1 - z0) * 0.5f}, {0.f, a, 0.f}, ST_Rough);
	}
	// Its stair went up inside. The first flights still hold.
	for (int i = 0; i < 22; ++i) { const float z = 66.f + 42.f * F(i), a = 70.f + 13.f * F(i), rad = Radius(z) - 150.f; if (i == 13 || i == 14) { continue; } b.Box(Mat::Stone, YawDir(a) * rad + Vec3(0.f, 0.f, z - 11.f), {76.f, 40.f, 11.f}, {0.f, a, 0.f}, true, ST_Rough); }
	// The cap lies where it fell, with the ring of the lens.
	const Vec3 at(-1150.f, 420.f, 60.f); const Rot lie{0.f, 30.f, 104.f}; const Mat3 q = Mat3::From(lie);
	for (int i = 0; i < 8; ++i) { const Vec3 d = YawDir(45.f * F(i)); b.Tube(Mat::Bronze, at + q.Apply(d * 270.f), at + q.Apply(d * 270.f + Vec3(0.f, 0.f, 330.f)), 8.f, 8.f, 6); b.Tube(Mat::Bronze, at + q.Apply(d * 270.f), at + q.Apply(YawDir(45.f * F(i + 1)) * 270.f), 8.f, 8.f, 6); b.Tube(Mat::Bronze, at + q.Apply(d * 270.f + Vec3(0.f, 0.f, 330.f)), at + q.Apply(YawDir(45.f * F(i + 1)) * 270.f + Vec3(0.f, 0.f, 330.f)), 8.f, 8.f, 6); b.Tri(Mat::Bronze, at + q.Apply(d * 290.f + Vec3(0.f, 0.f, 330.f)), at + q.Apply(YawDir(45.f * F(i + 1)) * 290.f + Vec3(0.f, 0.f, 330.f)), at + q.Apply({0.f, 0.f, 560.f}), q.Apply(d + Vec3(0.f, 0.f, 0.5f))); }
	b.SolidBox(at + q.Apply({0.f, 0.f, 200.f}), {190.f, 190.f, 200.f}, lie, ST_Rough);
	for (int i = 0; i < (b.fine ? 46 : 12); ++i) { const float a = 20.f + r.R(-75.f, 75.f), d = r.R(560.f, 1250.f); const Vec3 h(r.R(22.f, 60.f), r.R(18.f, 40.f), r.R(16.f, 30.f)); b.Box(Mat::Plaster, YawDir(a) * d + Vec3(0.f, 0.f, h.z * 0.4f), h, {r.R(-22.f, 22.f), r.R(0.f, 360.f), r.R(-22.f, 22.f)}, false); }
}

/** A mirror of salt glass on a turning frame, 5 m across. The salters aimed the sun with them, to dry the pans. */
void SaltMirrorPiece(B& b)
{
	Rng r(5u);
	b.Tube(Mat::Stone, {0.f, 0.f, -200.f}, {0.f, 0.f, 26.f}, 170.f, 160.f, b.fine ? 28 : 8, true);
	b.Tube(Mat::Bronze, {0.f, 0.f, 26.f}, {0.f, 0.f, 40.f}, 120.f, 120.f, b.fine ? 28 : 8);
	for (const float s : {-1.f, 1.f}) { Beam(b, {-70.f, s * 268.f, 34.f}, {0.f, s * 268.f, 316.f}, 12.f); Beam(b, {90.f, s * 268.f, 34.f}, {0.f, s * 268.f, 316.f}, 12.f); Beam(b, {-86.f, s * 268.f, 42.f}, {106.f, s * 268.f, 42.f}, 10.f); b.SolidBox({0.f, s * 268.f, 160.f}, {48.f, 14.f, 156.f}); }
	Beam(b, {0.f, -276.f, 40.f}, {0.f, 276.f, 40.f}, 14.f);
	const Vec3 mid(0.f, 0.f, 312.f); const float tilt = 34.f; const Vec3 n(std::cos(tilt * kDeg), 0.f, std::sin(tilt * kDeg)), u(0.f, 1.f, 0.f), v = Cross(n, u);
	const int seg = b.fine ? 48 : 16;
	for (int i = 0; i < seg; ++i)
	{
		const auto P = [&](int k, float rad, float off) { const float a = 6.28318f * F(k % seg) / F(seg); return mid + u * (std::cos(a) * rad) + v * (std::sin(a) * rad) + n * off; };
		b.Tri(Mat::Mirror, mid + n * -6.f, P(i, 238.f, 6.f), P(i + 1, 238.f, 6.f), n); b.Tri(Mat::WoodDark, mid - n * 20.f, P(i, 238.f, -8.f), P(i + 1, 238.f, -8.f), -n);
		b.Limb(Mat::Bronze, {{P(i, 246.f, 0.f), 13.f}, {P(i + 1, 246.f, 0.f), 13.f}}, b.fine ? 8 : 4);
		if (b.fine && i % 2 == 0) { b.Boulder(Mat::Salt, P(i, r.R(236.f, 254.f), 10.f), {r.R(8.f, 22.f), r.R(8.f, 22.f), r.R(5.f, 12.f)}, static_cast<uint32_t>(i) + 40u, 8, 6); }
	}
	b.Tube(Mat::Bronze, {0.f, -282.f, 312.f}, {0.f, 282.f, 312.f}, 9.f, 9.f, 8);
	std::vector<Vec3> pts; for (int i = 0; i < 6; ++i) { const float a = 60.f * F(i) * kDeg; for (const float o : {-14.f, 10.f}) { pts.push_back(mid + u * (std::cos(a) * 244.f) + v * (std::sin(a) * 244.f) + n * o); } } b.SolidHull(pts);
}

/** The palace the tide enters. The lower court stands open on arches with its floor at the low-water mark; the rooms are above. */
void TideHallPiece(B& b)
{
	Rng r(1412u);
	constexpr float kX = 1300.f, kY = 900.f, kFloor = 620.f;
	b.Box(Mat::Stone, {0.f, 0.f, (14.f - kDeep) * 0.5f}, {kX + 60.f, kY + 60.f, (14.f + kDeep) * 0.5f}, {}, true, ST_Rough);
	b.Box(Mat::Mirror, {0.f, 0.f, 15.f}, {kX - 260.f, kY - 240.f, 2.f}, {}, false);
	// Arcades on all sides, five bays by four.
	for (const float s : {-1.f, 1.f})
	{
		for (int i = 0; i <= 5; ++i) { const float x = Lerp(-kX, kX, F(i) / 5.f); b.Box(Mat::Plaster, {x, s * kY, kFloor * 0.5f}, {52.f, 46.f, kFloor * 0.5f}, {}, true, ST_Rough); b.Box(Mat::Stone, {x, s * kY, 60.f}, {62.f, 56.f, 60.f}, {}, false); if (i < 5) { Arch(b, Mat::Plaster, {x + kX / 5.f, s * kY, 0.f}, kX / 5.f - 50.f, 300.f, kFloor, 40.f, true); } }
		for (int i = 0; i <= 4; ++i) { const float y = Lerp(-kY, kY, F(i) / 4.f); if (i > 0 && i < 4) { b.Box(Mat::Plaster, {s * kX, y, kFloor * 0.5f}, {46.f, 52.f, kFloor * 0.5f}, {}, true, ST_Rough); b.Box(Mat::Stone, {s * kX, y, 60.f}, {56.f, 62.f, 60.f}, {}, false); } if (i < 4) { Arch(b, Mat::Plaster, {s * kX, y + kY / 4.f, 0.f}, kY / 4.f - 50.f, 300.f, kFloor, 40.f, false); } }
		for (int i = 1; i < 5; ++i) { b.Tube(Mat::Porcelain, {Lerp(-kX, kX, F(i) / 5.f), s * 420.f, 14.f}, {Lerp(-kX, kX, F(i) / 5.f), s * 420.f, kFloor}, 34.f, 30.f, b.fine ? 24 : 8, true); b.Lantern({Lerp(-kX, kX, (F(i) - 0.5f) / 5.f), s * 660.f, kFloor - 10.f}, 1.4f); }
		b.SolidBox({0.f, s * kY, 560.f}, {kX, 40.f, 60.f}, {}, ST_Rough); b.SolidBox({s * kX, 0.f, 560.f}, {40.f, kY, 60.f}, {}, ST_Rough);
	}
	Tideline(b, r, kX + 60.f, kY + 60.f, 0.f);
	// The floor above, with a terrace round the rooms. A stair climbs to it on the landward side.
	b.Box(Mat::Stone, {0.f, 0.f, kFloor + 16.f}, {kX + 90.f, kY + 90.f, 20.f}, {}, true, ST_Rough);
	const float up = kFloor + 36.f;
	for (int i = 0; i < 15; ++i) { b.Box(Mat::Stone, {-kX - 90.f - 58.f * F(15 - i) + 29.f, -kY + 130.f, up * (F(i) + 0.5f) / 15.f - up * 0.5f + 1.f}, {30.f, 130.f, up * 0.5f + up / 30.f}, {}, false); }
	b.SolidHull({{-kX - 90.f, -kY, up}, {-kX - 90.f, -kY + 260.f, up}, {-kX - 990.f, -kY, 0.f}, {-kX - 990.f, -kY + 260.f, 0.f}, {-kX - 90.f, -kY, -kDeep}, {-kX - 90.f, -kY + 260.f, -kDeep}, {-kX - 990.f, -kY, -kDeep}, {-kX - 990.f, -kY + 260.f, -kDeep}}, ST_Rough);
	for (const float s : {-1.f, 1.f}) { kit::Rail(b, {-kX - 70.f, s > 0.f ? kY + 70.f : -kY - 70.f, up}, {kX + 70.f, s > 0.f ? kY + 70.f : -kY - 70.f, up}); }
	kit::Rail(b, {kX + 70.f, -kY - 70.f, up}, {kX + 70.f, kY + 70.f, up}); kit::Rail(b, {-kX - 70.f, -kY + 290.f, up}, {-kX - 70.f, kY + 70.f, up});
	const float hx = 900.f, hy = 560.f, h = 420.f;
	b.Box(Mat::Plaster, {0.f, 0.f, up + h * 0.5f}, {hx, hy, h * 0.5f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f})
	{
		for (int i = 0; i < 6; ++i) { const float x = Lerp(-hx, hx, (F(i) + 0.5f) / 6.f); b.Box(Mat::Porcelain, {x - hx / 6.f, s * (hy + 8.f), up + h * 0.5f}, {16.f, 14.f, h * 0.5f}, {}, false); kit::Window(b, {x, s * hy, up + 210.f}, {0.f, s, 0.f}, 92.f, 130.f, i != 2); b.Box(Mat::PorcelainBlue, {x, s * (hy + 3.f), up + 26.f}, {hx / 6.f - 20.f, 5.f, 24.f}, {}, false); }
		for (int i = 0; i < 4; ++i) { const float y = Lerp(-hy, hy, (F(i) + 0.5f) / 4.f); b.Box(Mat::Porcelain, {s * (hx + 8.f), y - hy / 4.f, up + h * 0.5f}, {14.f, 16.f, h * 0.5f}, {}, false); if (i == 1 || i == 2) { b.Box(Mat::WoodRed, {s * (hx + 4.f), y, up + 140.f}, {6.f, 118.f, 138.f}, {}, false); } else { kit::Window(b, {s * hx, y, up + 210.f}, {s, 0.f, 0.f}, 92.f, 130.f, true); } }
		b.Lantern({hx + 60.f, s * 330.f, up + h - 20.f}, 1.7f);
	}
	b.Roof({0.f, 0.f, up + h}, 1160.f, 800.f, 460.f, 560.f, 90.f);
	for (const float s : {-1.f, 1.f}) { b.Lathe(Mat::Gold, {s * 560.f, 0.f, up + h + 500.f}, {{34.f, 0.f}, {40.f, 20.f}, {22.f, 60.f}, {30.f, 90.f}, {6.f, 150.f}, {0.1f, 230.f}}, b.fine ? 24 : 8); }
}
/** One wing of the same arcade: 12 m along Y, a walk on its roof, and the sea free to come through. */
void TideArcadePiece(B& b)
{
	Rng r(88u);
	b.Box(Mat::Stone, {0.f, 0.f, (14.f - kDeep) * 0.5f}, {240.f, 602.f, (14.f + kDeep) * 0.5f}, {}, true, ST_Rough);
	for (int i = 0; i < 3; ++i)
	{
		const float y = -400.f + 400.f * F(i);
		for (const float s : {-1.f, 1.f}) { Arch(b, Mat::Plaster, {s * 180.f, y, 0.f}, 160.f, 250.f, 520.f, 30.f, false); }
		b.Lantern({0.f, y, 506.f}, 1.1f);
	}
	for (int i = 0; i <= 3; ++i) { for (const float s : {-1.f, 1.f}) { b.Box(Mat::Plaster, {s * 180.f, -600.f + 400.f * F(i), 260.f}, {38.f, 42.f, 260.f}, {}, true, ST_Rough); b.Box(Mat::Stone, {s * 180.f, -600.f + 400.f * F(i), 50.f}, {46.f, 50.f, 50.f}, {}, false); } }
	b.Box(Mat::Stone, {0.f, 0.f, 536.f}, {236.f, 604.f, 18.f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f}) { for (int i = 0; i < 6; ++i) { b.Box(Mat::Plaster, {s * 222.f, -500.f + 200.f * F(i), 586.f}, {13.f, 56.f, 32.f}, {}, false); b.Box(Mat::PorcelainBlue, {s * 222.f, -500.f + 200.f * F(i), 622.f}, {17.f, 62.f, 6.f}, {}, false); } b.SolidBox({s * 222.f, 0.f, 590.f}, {13.f, 560.f, 36.f}); b.SolidBox({s * 180.f, 0.f, 490.f}, {30.f, 600.f, 32.f}, {}, ST_Rough); }
	Tideline(b, r, 240.f, 602.f, 0.f);
}

/** Planks pinned to a cliff, 8 m along Y with the rock towards -X. */
void CliffWalkPiece(B& b)
{
	Rng r(9u);
	for (int i = 0; i < 20; ++i) { if (i == 13) { continue; } b.Box(Mat::WoodDark, {r.R(-4.f, 4.f), -380.f + 40.f * F(i), -4.f}, {112.f, 18.5f, 4.f}, {0.f, r.R(-1.6f, 1.6f), 0.f}, false); }
	b.SolidBox({0.f, 0.f, -10.f}, {112.f, 400.f, 10.f}, {}, ST_Rough);
	for (const float y : {-330.f, 0.f, 330.f}) { Beam(b, {-150.f, y, -18.f}, {118.f, y, -18.f}, 9.f); Beam(b, {-150.f, y, -190.f}, {84.f, y, -24.f}, 8.f); Beam(b, {-150.f, y, -210.f}, {-150.f, y, 30.f}, 9.f); b.Box(Mat::WoodDark, {106.f, y, 44.f}, {7.f, 7.f, 62.f}, {}); if (b.fine) { b.Tube(Mat::Steel, {-172.f, y, -150.f}, {-138.f, y, -150.f}, 5.f, 5.f, 8); } }
	for (const float z : {54.f, 98.f}) { for (const float y : {-330.f, 0.f}) { Line(b, Mat::Rope, {106.f, y, z}, {106.f, y + 330.f, z}, 12.f, 2.6f); } }
	for (const float s : {-1.f, 1.f}) { Line(b, Mat::Rope, {106.f, s * 330.f, 98.f}, {106.f, s * 400.f, 92.f}, 3.f, 2.6f); }
}
/** The lens of the coast tower: a foot, a belt and a cap of ground glass in bronze, on the ring it turns on. */
void LensHeadPiece(B& b)
{
	b.Lathe(Mat::Bronze, {}, {{74.f, 0.f}, {74.f, 8.f}, {58.f, 14.f}, {30.f, 16.f}}, b.fine ? 36 : 14);
	const float band[3][3] = {{16.f, 56.f, 50.f}, {60.f, 104.f, 60.f}, {108.f, 146.f, 48.f}};
	for (const auto& k : band)
	{
		const float mid = (k[0] + k[1]) * 0.5f, half = (k[1] - k[0]) * 0.5f;
		const int rings = b.fine ? 5 : 2;
		for (int i = 0; i < rings; ++i) { const float z0 = k[0] + 2.f * half * F(i) / F(rings), z1 = k[0] + 2.f * half * F(i + 1) / F(rings), out = k[2] - 9.f * std::fabs((z0 + z1) * 0.5f - mid) / half; b.Lathe(Mat::Mirror, {}, {{out - 7.f, z0}, {out, (z0 + z1) * 0.5f}, {out - 7.f, z1}}, b.fine ? 32 : 10); }
		b.Tube(Mat::Bronze, {0.f, 0.f, k[0] - 2.f}, {0.f, 0.f, k[0] + 1.f}, k[2] + 2.f, k[2] + 2.f, b.fine ? 32 : 10, false, false);
		b.Tube(Mat::Bronze, {0.f, 0.f, k[1] - 1.f}, {0.f, 0.f, k[1] + 2.f}, k[2] + 2.f, k[2] + 2.f, b.fine ? 32 : 10, false, false);
	}
	for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(60.f * F(i) + 30.f); b.Tube(Mat::Bronze, d * 66.f + Vec3(0.f, 0.f, 6.f), d * 60.f + Vec3(0.f, 0.f, 148.f), 2.4f, 2.4f, 6); }
	b.Lathe(Mat::Bronze, {0.f, 0.f, 148.f}, {{60.f, 0.f}, {40.f, 14.f}, {12.f, 20.f}, {0.1f, 34.f}}, b.fine ? 32 : 10);
}
/** Two rays, one to each side, from the middle of a lamp. They thin out as they go, and nothing about them is solid. */
void LightSweepPiece(B& b)
{
	for (const float s : {-1.f, 1.f})
	{
		b.Tube(Mat::LanternGlow, {s * 66.f, 0.f, 0.f}, {s * 2600.f, 0.f, 0.f}, 34.f, 24.f, b.fine ? 14 : 6, false, false);
		b.Tube(Mat::LanternGlow, {s * 2600.f, 0.f, 0.f}, {s * 7200.f, 0.f, 0.f}, 24.f, 1.f, b.fine ? 14 : 6, false, false);
	}
	b.Ball(Mat::SpiritGold, {}, {30.f, 30.f, 34.f}, b.fine ? 18 : 8, b.fine ? 12 : 6);
	b.glows.push_back({{0.f, 0.f, 0.f}, 3200.f, false});
}
/** Salt heaped to dry, with the boards, rakes and baskets of whoever heaped it. */
void SaltConesPiece(B& b)
{
	Rng r(31u);
	const float cone[4][4] = {{0.f, 0.f, 150.f, 175.f}, {230.f, 120.f, 128.f, 150.f}, {150.f, -190.f, 118.f, 138.f}, {-190.f, 170.f, 104.f, 118.f}};
	for (const auto& c : cone)
	{
		const Vec3 at(c[0], c[1], 0.f);
		b.Tube(Mat::WoodDark, at + Vec3(0.f, 0.f, -40.f), at + Vec3(0.f, 0.f, 9.f), c[2] + 16.f, c[2] + 14.f, b.fine ? 28 : 8);
		b.Lathe(Mat::Salt, at + Vec3(0.f, 0.f, 8.f), {{c[2], 0.f}, {c[2] * 0.84f, c[3] * 0.18f}, {c[2] * 0.42f, c[3] * 0.64f}, {c[2] * 0.16f, c[3] * 0.93f}, {0.1f, c[3]}}, b.fine ? 36 : 10);
		if (b.fine) { for (int i = 0; i < 34; ++i) { const float t = std::pow(r.F(), 1.5f), rad = Lerp(c[2] * 1.05f, c[2] * 0.3f, t); b.Boulder(Mat::Salt, at + YawDir(r.R(0.f, 360.f)) * rad + Vec3(0.f, 0.f, 10.f + c[3] * 0.72f * t), {r.R(4.f, 12.f), r.R(4.f, 12.f), r.R(3.f, 8.f)}, static_cast<uint32_t>(i) + 70u, 7, 5); } }
		Prism(b, at + Vec3(0.f, 0.f, -30.f), c[2] + 8.f, c[2] * 0.16f, c[3] + 26.f, 6);
	}
	for (int i = 0; i < 3; ++i) { const Vec3 p(-60.f + 40.f * F(i), -150.f - 14.f * F(i), 4.f), q(20.f + 40.f * F(i), -40.f - 10.f * F(i), 178.f); b.Tube(Mat::WoodDark, p, q, 2.6f, 2.2f, 6); b.Box(Mat::WoodDark, p + Vec3(0.f, 0.f, 6.f), {4.f, 34.f, 7.f}, {0.f, 30.f, 0.f}, false); }
	for (int i = 0; i < 3; ++i) { const Vec3 at(-210.f + 66.f * F(i), -60.f + 30.f * F(i % 2), 0.f); b.Lathe(Mat::Rope, at, {{22.f, 0.f}, {30.f, 20.f}, {33.f, 40.f}, {30.f, 40.f}, {0.1f, 34.f}}, b.fine ? 24 : 8); if (i != 1) { b.Ball(Mat::Salt, at + Vec3(0.f, 0.f, 36.f), {27.f, 27.f, 15.f}, 12, 7); } }
}
/** A salter's house: thick limewashed walls, blue at the door and the sills, half its roof a terrace for drying. */
void LimeHousePiece(B& b)
{
	Rng r(609u);
	kit::Plinth(b, 460.f, 370.f, 24.f, Mat::StoneDark);
	const float z0 = 24.f, h = 300.f;
	b.Box(Mat::Plaster, {0.f, 0.f, z0 + h * 0.5f}, {400.f, 310.f, h * 0.5f}, {}, true, ST_Rough);
	if (b.fine) { for (const float sx : {-1.f, 1.f}) { for (const float sy : {-1.f, 1.f}) { b.Lathe(Mat::Plaster, {sx * 392.f, sy * 302.f, z0}, {{40.f, 0.f}, {24.f, 90.f}, {14.f, h}}, 18); } } }
	// Terrace over the front rooms, a taller room behind with its own roof.
	b.Box(Mat::Stone, {110.f, 0.f, z0 + h + 6.f}, {312.f, 332.f, 8.f}, {}, true, ST_Rough);
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::Plaster, {110.f, s * 318.f, z0 + h + 40.f}, {312.f, 13.f, 28.f}, {}, true); }
	b.Box(Mat::Plaster, {408.f, 110.f, z0 + h + 40.f}, {13.f, 220.f, 28.f}, {}, true);
	b.Box(Mat::Plaster, {-250.f, 0.f, z0 + h + 110.f}, {150.f, 310.f, 112.f}, {}, true, ST_Rough);
	Lean(b, {-60.f, 0.f, z0 + h + 214.f}, {1.f, 0.f, 0.f}, 350.f, 190.f, 96.f, Mat::StoneDark); Lean(b, {-440.f, 0.f, z0 + h + 214.f}, {-1.f, 0.f, 0.f}, 350.f, 190.f, 96.f, Mat::StoneDark);
	for (const float s : {-1.f, 1.f}) { b.Tri(Mat::Plaster, {-400.f, s * 308.f, z0 + h + 222.f}, {-100.f, s * 308.f, z0 + h + 222.f}, {-250.f, s * 308.f, z0 + h + 300.f}, {0.f, s, 0.f}); }
	if (b.fine) { for (const float s : {-1.f, 1.f}) { for (int i = 0; i < 9; ++i) { for (int k = 0; k < 4; ++k) { const float t = (F(k) + 0.5f) / 4.f; b.Bevel(Mat::StoneDark, {-250.f + s * Lerp(186.f, 12.f, t), -320.f + 80.f * F(i) + r.R(-6.f, 6.f), z0 + h + 220.f + 96.f * t}, {30.f, 41.f, 4.f}, {s * -26.f, r.R(-3.f, 3.f), 0.f}, 1.4f); } } for (int i = 0; i < 4; ++i) { const float y = -250.f + 165.f * F(i); b.Boulder(Mat::Rock, {-250.f + s * 176.f, y, z0 + h + 238.f}, {15.f, 13.f, 10.f}, static_cast<uint32_t>(i) + 3u, 10, 7); } } }
	// Doors and sills in the blue that keeps gulls off.
	b.Box(Mat::PorcelainBlue, {402.f, -120.f, z0 + 108.f}, {6.f, 58.f, 106.f}, {}, false); b.Box(Mat::Stone, {420.f, -120.f, z0 + 4.f}, {26.f, 74.f, 9.f}, {}, false); b.Box(Mat::WoodDark, {404.f, -120.f, z0 + 222.f}, {12.f, 76.f, 9.f}, {}, false);
	const float win[6][4] = {{400.f, 130.f, 1.f, 0.f}, {60.f, 310.f, 0.f, 1.f}, {-240.f, 310.f, 0.f, 1.f}, {60.f, -310.f, 0.f, -1.f}, {-400.f, 90.f, -1.f, 0.f}, {-240.f, -310.f, 0.f, -1.f}};
	for (const auto& w : win) { const Vec3 out(w[2], w[3], 0.f), c(w[0], w[1], z0 + 176.f); b.Box(Mat::PaperLit, c + out * 1.f, {w[2] != 0.f ? 2.f : 36.f, w[2] != 0.f ? 36.f : 2.f, 44.f}, {}, false); for (const float s : {-1.f, 1.f}) { b.Box(Mat::PorcelainBlue, c + out * 3.f + Vec3(w[3], w[2], 0.f) * (s * 56.f), {w[2] != 0.f ? 3.f : 18.f, w[2] != 0.f ? 18.f : 3.f, 46.f}, {}, false); } b.Box(Mat::WoodDark, c + out * 4.f, {w[2] != 0.f ? 3.f : 2.f, w[2] != 0.f ? 2.f : 3.f, 44.f}, {}, false); b.Box(Mat::Stone, c + out * 8.f - Vec3(0.f, 0.f, 50.f), {w[2] != 0.f ? 10.f : 46.f, w[2] != 0.f ? 46.f : 10.f, 5.f}, {}, false); }
	// Steps up the side to the terrace, a net drying on the rail, a jar for rain.
	for (int i = 0; i < 7; ++i) { b.Box(Mat::Plaster, {330.f - 62.f * F(i), -390.f, z0 + 22.f + 44.f * F(i) - 190.f}, {32.f, 72.f, 190.f}, {}, false); }
	b.SolidHull({{362.f, -462.f, z0}, {362.f, -318.f, z0}, {-74.f, -462.f, z0 + 314.f}, {-74.f, -318.f, z0 + 314.f}, {-74.f, -462.f, -300.f}, {-74.f, -318.f, -300.f}, {362.f, -462.f, -300.f}, {362.f, -318.f, -300.f}}, ST_Rough);
	b.Box(Mat::Plaster, {-120.f, -390.f, z0 + 124.f}, {46.f, 72.f, 190.f}, {}, true, ST_Rough);
	if (b.fine) { for (int i = 0; i < 13; ++i) { Line(b, Mat::Rope, {428.f, 90.f + 16.f * F(i), z0 + h + 66.f}, {434.f, 70.f + 18.f * F(i), z0 + 120.f + 6.f * F(i % 3)}, -4.f, 0.7f); } for (int i = 0; i < 6; ++i) { Line(b, Mat::Rope, {430.f, 88.f, z0 + h + 40.f - 34.f * F(i)}, {431.f, 286.f, z0 + h + 40.f - 34.f * F(i)}, 7.f, 0.7f); } }
	b.Lathe(Mat::StoneDark, {440.f, 270.f, 20.f}, {{24.f, 0.f}, {40.f, 24.f}, {43.f, 60.f}, {30.f, 88.f}, {34.f, 96.f}, {28.f, 96.f}, {0.1f, 84.f}}, b.fine ? 28 : 8); b.SolidBox({440.f, 270.f, 68.f}, {34.f, 34.f, 48.f});
	b.Lantern({452.f, -30.f, z0 + 236.f}, 0.9f);
}
} // namespace ab
