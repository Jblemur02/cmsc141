#include "Sculpt.h"

// Ruins, street guardians, and everything an outpost yard needs. Origins and foundations follow Pieces.cpp.
namespace ab
{
namespace
{
using B = Builder;
constexpr float kDeep = 420.f;

/** Courses of laid blocks between two heights. `Keep` says how much of a block at a place stands: 0 none, 1 all. */
void Courses(B& b, Rng& r, const Vec3& from, const Vec3& along, const Vec3& out, float length, float z0, float z1, float deep, const std::function<bool(float, float)>& Keep, float high = 44.f)
{
	int row = 0;
	for (float z = z0; z < z1; ++row)
	{
		const float h = std::min(high * r.R(0.85f, 1.18f), z1 - z);
		float x = -r.R(0.f, 50.f);
		while (x < length)
		{
			const float w = r.R(52.f, 128.f), a = std::max(x, 0.f), e = std::min(x + w, length);
			x += w;
			if (e - a < 9.f || !Keep((a + e) * 0.5f, z + h * 0.5f)) { continue; }
			const Vec3 c = from + along * ((a + e) * 0.5f) + out * r.R(-3.f, 4.f) + Vec3(0.f, 0.f, z + h * 0.5f);
			const Vec3 half = along * ((e - a) * 0.5f - 0.4f) + out * deep + Vec3(0.f, 0.f, h * 0.5f - 0.3f);
			b.Bevel(Mat::Rock, c, {std::fabs(half.x), std::fabs(half.y), half.z}, {r.R(-0.5f, 0.5f), r.R(-0.7f, 0.7f), r.R(-0.5f, 0.5f)}, r.R(2.4f, 6.5f));
			// Weeds root where a course has lost the one above it.
			if (z > 60.f && !Keep((a + e) * 0.5f, z + h * 1.6f) && r.P(0.5f)) { Tuft(b, r, c + Vec3(0.f, 0.f, h * 0.5f - 2.f), r.R(16.f, 34.f), r.R(26.f, 58.f), 2); }
		}
		z += h;
	}
}
/** The turn round X that points local up along `d`, a direction in the YZ plane. */
float RollTo(const Vec3& d) { return std::atan2(d.y, d.z) / kDeg; }

void Fallen(B& b, Rng& r, int count, float near, float far)
{
	for (int i = 0; i < count; ++i)
	{
		const Vec3 h(r.R(22.f, 48.f), r.R(18.f, 34.f), r.R(16.f, 24.f)), at = YawDir(r.R(0.f, 360.f)) * r.R(near, far);
		b.Bevel(Mat::Rock, at + Vec3(0.f, 0.f, h.z * 0.55f), h, {r.R(-16.f, 16.f), r.R(0.f, 360.f), r.R(-16.f, 16.f)}, 5.f);
	}
}

/** A squared post with worn edges and an iron shoe. */
void Post(B& b, const Vec3& foot, float tall, float half)
{
	if (!b.fine) { b.Box(Mat::WoodDark, foot + Vec3(0.f, 0.f, tall * 0.5f), {half, half, tall * 0.5f}); return; }
	b.Bevel(Mat::WoodDark, foot + Vec3(0.f, 0.f, tall * 0.5f), {half, half, tall * 0.5f}, {}, 2.2f);
	b.SolidBox(foot + Vec3(0.f, 0.f, tall * 0.5f), {half, half, tall * 0.5f});
}
/** A beam between two points, square in section. */
void Beam(B& b, const Vec3& p, const Vec3& q, float half, Mat m = Mat::WoodDark)
{
	const Vec3 d = q - p, up = std::fabs(Norm(d).z) > 0.9f ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 0.f, 1.f);
	b.Sweep(m, {{p}, {q}}, {{-half, -half}, {half, -half}, {half, half}, {-half, half}}, up);
}
void Bamboo(B& b, const Vec3& p, const Vec3& q, float r)
{
	b.Tube(Mat::Rope, p, q, r, r * 0.9f, b.fine ? 10 : 6, false);
	if (!b.fine) { return; }
	const float l = Dist(p, q);
	for (float t = 34.f; t < l; t += 46.f) { const Vec3 c = Mix(p, q, t / l), d = Norm(q - p); b.Tube(Mat::Rope, c - d * 1.1f, c + d * 1.1f, r * 1.16f, r * 1.16f, 10, false); }
}
void Tie(B& b, const Vec3& at, const Vec3& axis, float r) { b.Tube(Mat::Rope, at - axis * 5.f, at + axis * 5.f, r, r, 8, false); }

/** A boarded crate with battens, tied with rope on request. */
void Box3(B& b, const Vec3& foot, const Vec3& half, float yaw, bool tied)
{
	const Rot r{0.f, yaw, 0.f};
	const Vec3 c = foot + Vec3(0.f, 0.f, half.z);
	b.SolidBox(c, half, r);
	if (!b.fine) { b.Box(Mat::WoodDark, c, half, r, false); return; }
	const Mat3 m = Mat3::From(r);
	b.Boards(Mat::WoodDark, c, half - Vec3(3.f, 3.f, 3.f), r, 15.f);
	for (const float s : {-1.f, 1.f})
	{
		for (const float t : {-1.f, 1.f})
		{
			b.Bevel(Mat::WoodDark, c + m.Apply({s * (half.x - 4.f), t * (half.y - 1.f), 0.f}), {4.6f, 2.f, half.z}, r, 0.9f);
			b.Bevel(Mat::WoodDark, c + m.Apply({s * (half.x - 1.f), t * (half.y - 4.f), 0.f}), {2.f, 4.6f, half.z}, r, 0.9f);
			b.Bevel(Mat::WoodDark, c + m.Apply({0.f, t * (half.y - 1.f), s * (half.z - 4.f)}), {half.x - 8.f, 2.f, 4.4f}, r, 0.9f);
			b.Bevel(Mat::WoodDark, c + m.Apply({t * (half.x - 1.f), 0.f, s * (half.z - 4.f)}), {2.f, half.y - 8.f, 4.4f}, r, 0.9f);
		}
	}
	if (!tied) { return; }
	const auto Loop = [&](bool cross)
	{
		const float a = (cross ? half.y : half.x) + 2.6f, z = half.z + 2.6f, o = cross ? half.x * 0.22f : -half.y * 0.18f;
		const Vec3 q[4] = {{a, o, -z + 4.f}, {a, o + 3.f, z}, {-a, o - 4.f, z}, {-a, o, -z + 4.f}};
		for (int i = 0; i < 3; ++i)
		{
			const auto At = [&](const Vec3& v) { return c + m.Apply(cross ? Vec3(v.y, v.x, v.z) : v); };
			b.Tube(Mat::Rope, At(q[i]), At(q[i + 1]), 1.5f, 1.5f, 6, false);
		}
	};
	Loop(false); Loop(true);
	b.Ball(Mat::Rope, c + m.Apply({half.x * 0.22f, -half.y * 0.18f, half.z + 4.f}), {5.5f, 4.5f, 3.6f}, 8, 6);
}
void Tassel(B& b, const Vec3& top, float s)
{
	b.Ball(Mat::ClothRed, top - Vec3(0.f, 0.f, 5.f * s), {4.4f * s, 4.4f * s, 5.f * s}, 10, 7);
	b.Lathe(Mat::ClothRed, top - Vec3(0.f, 0.f, 44.f * s), {{7.6f * s, 0.f}, {6.4f * s, 16.f * s}, {4.f * s, 34.f * s}, {2.4f * s, 38.f * s}}, 12);
	b.Tube(Mat::Gold, top - Vec3(0.f, 0.f, 11.f * s), top - Vec3(0.f, 0.f, 8.4f * s), 4.2f * s, 4.2f * s, 10, false);
}
/** A cast bell with bands and rows of studs. `r` is the radius of its mouth, the origin is the crown. */
void Bell(B& b, const Vec3& crown, float r)
{
	const float h = r * 2.05f;
	const Vec3 mouth = crown - Vec3(0.f, 0.f, h);
	b.Lathe(Mat::Bronze, mouth, {{r * 0.90f, r * 0.06f}, {r * 1.0f, 0.f}, {r * 1.03f, r * 0.05f}, {r * 0.99f, r * 0.17f}, {r * 0.90f, r * 0.50f}, {r * 0.83f, r * 0.95f}, {r * 0.79f, r * 1.35f}, {r * 0.70f, r * 1.66f}, {r * 0.50f, r * 1.88f}, {r * 0.22f, r * 2.0f}, {0.1f, r * 2.03f}}, b.fine ? 40 : 18);
	if (b.fine)
	{
		for (const float z : {0.24f, 0.60f, 0.70f, 1.30f}) { const float w = z < 0.3f ? 0.985f : z < 0.65f ? 0.89f : z < 0.8f ? 0.875f : 0.805f; b.Tube(Mat::Bronze, mouth + Vec3(0.f, 0.f, r * z), mouth + Vec3(0.f, 0.f, r * (z + 0.045f)), r * w, r * w, 40, false, true); }
		for (int q = 0; q < 3; ++q) { for (int i = 0; i < 20; ++i) { const float z = 0.86f + 0.14f * static_cast<float>(q); const Vec3 d = YawDir(18.f * static_cast<float>(i)); b.Ball(Mat::Bronze, mouth + d * (r * (0.86f - 0.035f * static_cast<float>(q))) + Vec3(0.f, 0.f, r * z), {r * 0.045f, r * 0.045f, r * 0.045f}, 8, 6); } }
		for (int i = 0; i < 4; ++i) { const Vec3 d = YawDir(45.f + 90.f * static_cast<float>(i)); b.Lathe(Mat::Gold, mouth + d * (r * 0.97f) + Vec3(0.f, 0.f, r * 0.36f), {{r * 0.10f, 0.f}, {r * 0.10f, r * 0.03f}, {0.1f, r * 0.05f}}, 14); }
	}
	std::vector<B::Knot> ring;
	for (int i = 0; i <= 12; ++i) { const float a = kPi * static_cast<float>(i) / 12.f; ring.push_back({crown + Vec3(0.f, std::cos(a) * r * 0.2f, std::sin(a) * r * 0.26f - r * 0.04f), r * 0.05f}); }
	b.Limb(Mat::Bronze, ring, b.fine ? 8 : 5);
}
} // namespace

void RuinedArch(B& b)
{
	for (const float s : {-1.f, 1.f}) { b.SolidBox({0.f, s * 420.f, 400.f - kDeep * 0.5f}, {110.f, 120.f, 400.f + kDeep * 0.5f}, {}, ST_Rough); }
	b.SolidBox({0.f, -80.f, 850.f}, {116.f, 460.f, 60.f}, {}, ST_Rough);
	b.SolidBox({0.f, -80.f, 1230.f}, {74.f, 460.f, 320.f}, {}, ST_Rough);
	if (!b.fine)
	{
		for (const float s : {-1.f, 1.f}) { b.Box(Mat::StoneMoss, {0.f, s * 420.f, 400.f - kDeep * 0.5f}, {110.f, 120.f, 400.f + kDeep * 0.5f}, {}, false); }
		b.Box(Mat::StoneMoss, {0.f, -80.f, 850.f}, {116.f, 460.f, 60.f}, {}, false); b.Box(Mat::StoneMoss, {0.f, -80.f, 1230.f}, {74.f, 460.f, 320.f}, {}, false);
		return;
	}
	Rng r(41u);
	// A pointed opening, struck from two centres.
	constexpr float w = 300.f, spring = 430.f, R = 390.f, c = R - w;
	const auto Open = [=](float y, float z) { return std::fabs(y) < w && (z < spring || Len(Vec3(std::fabs(y) + c, z - spring, 0.f)) < R + 14.f); };
	const auto Top = [](float y) { return y > 372.f ? 790.f + 130.f * Noise2(y * 0.02f, 3.f, 7u) : 1330.f + 420.f * Fbm(y * 0.0062f + 3.f, 1.f, 3, 61u) - 260.f * Smooth(-330.f, -540.f, y); };
	const auto Keep = [&](float t, float z) { const float y = t - 540.f; return !Open(y, z) && z < Top(y); };
	// Straight jambs up to the spring of the arch, then one wall over it.
	for (const float s : {-1.f, 1.f}) { Courses(b, r, {0.f, s > 0.f ? 300.f : -540.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 240.f, -160.f, spring, 104.f, [](float, float) { return true; }, 48.f); }
	Courses(b, r, {0.f, -540.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 1080.f, spring, 800.f, 104.f, Keep, 42.f);
	Courses(b, r, {0.f, -540.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 1080.f, 800.f, 908.f, 112.f, Keep, 54.f);
	Courses(b, r, {0.f, -540.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, 1080.f, 908.f, 1800.f, 72.f, Keep, 46.f);
	for (const float s : {-1.f, 1.f})
	{
		const float last = std::acos(c / R) / kDeg;
		for (int i = 0; i < 9; ++i)
		{
			const float a = last * (static_cast<float>(i) + 0.5f) / 9.f;
			const Vec3 d(0.f, s * std::cos(a * kDeg), std::sin(a * kDeg)), at = Vec3(0.f, -s * c, spring) + d * (R + 4.f);
			b.Bevel(Mat::Rock, at, {120.f, R * last * kDeg / 18.f - 0.8f, 30.f}, {0.f, 0.f, RollTo(d)}, 5.f);
		}
		// Bases, capitals, and buttresses that step back.
		b.Bevel(Mat::Rock, {0.f, s * 420.f, 26.f}, {136.f, 146.f, 34.f}, {}, 8.f);
		b.Bevel(Mat::Rock, {0.f, s * 420.f, spring - 6.f}, {122.f, 132.f, 17.f}, {}, 6.f);
		for (const float f : {-1.f, 1.f}) { b.Bevel(Mat::Rock, {f * 128.f, s * 450.f, 200.f}, {30.f, 52.f, 230.f}, {}, 9.f); b.Bevel(Mat::Rock, {f * 122.f, s * 450.f, 520.f}, {20.f, 40.f, 120.f}, {}, 9.f); }
	}
	b.Bevel(Mat::Rock, {0.f, 0.f, spring + std::sqrt(R * R - c * c) + 26.f}, {126.f, 30.f, 46.f}, {}, 7.f);
	Fallen(b, r, 9, 210.f, 560.f);
}

void RuinedTower(B& b)
{
	const Vec3 at[4] = {{0.f, 0.f, 500.f - kDeep * 0.5f}, {0.f, 0.f, 660.f}, {-140.f, 0.f, 1260.f}, {-250.f, 140.f, 1650.f}};
	const Vec3 half[4] = {{420.f, 420.f, 500.f + kDeep * 0.5f}, {452.f, 452.f, 16.f}, {250.f, 400.f, 270.f}, {130.f, 240.f, 130.f}};
	for (int i = 0; i < 4; ++i) { b.SolidBox(at[i], half[i], {}, ST_Rough); if (!b.fine) { b.Box(Mat::StoneMoss, at[i], half[i], {}, false); } }
	if (!b.fine) { return; }
	Rng r(57u);
	// Four walls to each stage. Windows with pointed heads look out of the lower two.
	const auto Stage = [&](const Vec3& mid, float hx, float hy, float z0, float z1, float jag, bool windows)
	{
		b.Bevel(Mat::StoneDark, {mid.x, mid.y, (z0 + z1) * 0.5f - jag * 0.5f}, {hx - 58.f, hy - 58.f, (z1 - z0 - jag) * 0.5f}, {}, 4.f);
		for (int side = 0; side < 4; ++side)
		{
			const Vec3 out = side == 0 ? Vec3(1.f, 0.f, 0.f) : side == 1 ? Vec3(-1.f, 0.f, 0.f) : side == 2 ? Vec3(0.f, 1.f, 0.f) : Vec3(0.f, -1.f, 0.f), along(std::fabs(out.y), std::fabs(out.x), 0.f);
			const float wide = side < 2 ? hy : hx, reach = side < 2 ? hx : hy, long0 = side < 2 ? 0.f : 44.f;
			const float base = std::max(z0, -160.f), wz = Lerp(base, z1, 0.52f), wh = std::min(130.f, (z1 - z0) * 0.2f), ww = 58.f;
			const auto Open = [&](float y, float z) { return windows && std::fabs(y) < ww && z > wz - wh && (z < wz || Len(Vec3(std::fabs(y) + 34.f, z - wz, 0.f)) < ww + 34.f); };
			const auto Top = [&](float y) { return z1 + 20.f - jag * 1.5f * Fbm(y * 0.007f + static_cast<float>(side) * 5.f, z1 * 0.01f, 3, 71u); };
			Courses(b, r, Vec3(mid.x, mid.y, 0.f) + out * (reach - 24.f) - along * (wide - long0), along, out, 2.f * (wide - long0), base, z1 + 20.f, 24.f, [&](float t, float z) { const float y = t - wide + long0; return !Open(y, z) && (jag <= 0.f || z < Top(y)); });
			if (windows)
			{
				const Vec3 face = Vec3(mid.x, mid.y, 0.f) + out * (reach + 4.f);
				b.Bevel(Mat::Rock, face + Vec3(0.f, 0.f, wz - wh - 6.f), along * (ww + 20.f) + Vec3(std::fabs(out.x), std::fabs(out.y), 0.f) * 22.f + Vec3(0.f, 0.f, 11.f), {}, 4.f);
			}
		}
	};
	Stage({0.f, 0.f, 0.f}, 420.f, 420.f, -160.f, 990.f, 0.f, true);
	// The string course, and the floor that is left of the next stage.
	for (int i = 0; i < 9; ++i) { const float y = -400.f + 100.f * static_cast<float>(i); for (const float s : {-1.f, 1.f}) { b.Bevel(Mat::Rock, {s * 432.f, y, 660.f}, {24.f, 49.f, 17.f}, {}, 4.f); b.Bevel(Mat::Rock, {y, s * 432.f, 660.f}, {49.f, 24.f, 17.f}, {}, 4.f); } }
	for (int x = 0; x < 7; ++x) { for (int y = 0; y < 7; ++y) { b.Bevel(Mat::Rock, {-360.f + 120.f * static_cast<float>(x), -360.f + 120.f * static_cast<float>(y), 988.f + r.R(-4.f, 3.f)}, {59.f, 59.f, 14.f}, {}, 4.f); } }
	Stage(at[2], 250.f, 400.f, 990.f, 1530.f, 120.f, true);
	Stage(at[3], 130.f, 240.f, 1500.f, 1780.f, 150.f, false);
	for (int i = 0; i < 12; ++i) { Tuft(b, r, {r.R(150.f, 400.f), r.R(-380.f, 380.f), 1000.f}, r.R(18.f, 34.f), r.R(30.f, 60.f), 2); }
	Fallen(b, r, 14, 470.f, 700.f);
}

/** A seated guardian lion on a carved plinth. Faces +X, one paw on a ball. */
void LionPiece(B& b)
{
	b.SolidBox({0.f, 0.f, 60.f - kDeep * 0.5f}, {92.f, 62.f, 60.f + kDeep * 0.5f});
	b.SolidHull({{-70.f, -44.f, 120.f}, {-70.f, 44.f, 120.f}, {72.f, -44.f, 120.f}, {72.f, 44.f, 120.f}, {-40.f, -34.f, 230.f}, {-40.f, 34.f, 230.f}, {66.f, -34.f, 285.f}, {66.f, 34.f, 285.f}});
	if (!b.fine)
	{
		b.Box(Mat::Granite, {0.f, 0.f, 60.f - kDeep * 0.5f}, {92.f, 62.f, 60.f + kDeep * 0.5f}, {}, false);
		b.Ball(Mat::Granite, {-18.f, 0.f, 165.f}, {60.f, 44.f, 55.f}, 10, 8); b.Ball(Mat::Granite, {30.f, 0.f, 240.f}, {46.f, 44.f, 48.f}, 10, 8);
		return;
	}
	b.Bevel(Mat::Granite, {0.f, 0.f, 6.f}, {104.f, 74.f, 18.f}, {}, 4.f); b.Bevel(Mat::Granite, {0.f, 0.f, -60.f}, {108.f, 78.f, 60.f}, {}, 4.f);
	b.Bevel(Mat::Granite, {0.f, 0.f, 62.f}, {86.f, 56.f, 44.f}, {}, 3.f); b.Bevel(Mat::Granite, {0.f, 0.f, 112.f}, {99.f, 69.f, 9.f}, {}, 3.f); b.Bevel(Mat::Granite, {0.f, 0.f, 98.f}, {92.f, 62.f, 6.f}, {}, 2.f);
	for (const float s : {-1.f, 1.f}) // a framed panel with a carved scroll on every face
	{
		for (const float t : {-1.f, 1.f}) { b.Bevel(Mat::Granite, {t * 72.f, s * 57.f, 62.f}, {6.f, 4.f, 32.f}, {}, 1.4f); b.Bevel(Mat::Granite, {0.f, s * 57.f, 62.f + t * 28.f}, {72.f, 4.f, 5.f}, {}, 1.4f); b.Bevel(Mat::Granite, {s * 87.f, t * 42.f, 62.f}, {4.f, 6.f, 32.f}, {}, 1.4f); b.Bevel(Mat::Granite, {s * 87.f, 0.f, 62.f + t * 28.f}, {4.f, 42.f, 5.f}, {}, 1.4f); }
		std::vector<B::Knot> curl;
		for (int i = 0; i <= 44; ++i) { const float a = 0.30f * static_cast<float>(i), q = 21.f - 0.42f * static_cast<float>(i); curl.push_back({Vec3(std::cos(a) * q * 1.6f, s * 57.5f, 62.f + std::sin(a) * q), 3.f}); }
		b.Limb(Mat::Granite, curl, 6);
	}
	using namespace sdf;
	const auto Curl = [](const Vec3& p, const Vec3& c, float r) // a knob of mane with a spiral cut into it
	{
		const Vec3 q = p - c, d = Norm(q, {0.f, 0.f, 1.f}), o = Norm(c - Vec3(18.f, 0.f, 244.f), {0.f, 0.f, 1.f}), u = Norm(Cross(o, {0.13f, 0.21f, 0.97f})), v = Cross(o, u);
		const float turn = std::atan2(Dot(d, v), Dot(d, u)), off = std::sqrt(std::max(0.f, 1.f - std::max(0.f, Dot(d, o)))) * 1.45f;
		return Len(q) - r + 1.9f * (0.5f + 0.5f * std::cos(off * 11.f - turn));
	};
	std::vector<Vec3> curls;
	for (int i = 0; i < 46; ++i)
	{
		const float h = 1.f - 2.f * (static_cast<float>(i) + 0.5f) / 46.f, a = 137.508f * static_cast<float>(i);
		const Vec3 d = Vec3(YawDir(a).x * std::sqrt(1.f - h * h), YawDir(a).y * std::sqrt(1.f - h * h), h);
		if (d.x > 0.42f || d.z < -0.78f) { continue; } // the face stays clear
		curls.push_back(Vec3(18.f, 0.f, 244.f) + Vec3(d.x * 42.f, d.y * 42.f, d.z * 44.f));
	}
	b.Blob(Mat::Granite, {-92.f, -58.f, 114.f}, {100.f, 58.f, 306.f}, 2.1f, [&](const Vec3& w)
	{
		const Vec3 p = Mirror(w);
		// Haunches, a deep chest and straight forelegs.
		float d = Egg(p, {-34.f, 0.f, 162.f}, {40.f, 34.f, 42.f});
		d = Melt(d, Rod(p, {-26.f, 0.f, 172.f}, {24.f, 0.f, 204.f}, 34.f, 33.f), 26.f);
		d = Melt(d, Egg(p, {30.f, 0.f, 186.f}, {25.f, 29.f, 34.f}), 14.f);
		d = Melt(d, Egg(p, {-26.f, 30.f, 150.f}, {34.f, 17.f, 30.f}), 9.f);
		d = Melt(d, Rod(p, {-14.f, 36.f, 129.f}, {22.f, 38.f, 127.f}, 10.f, 9.f), 6.f);
		d = Melt(d, Rod(p, {34.f, 21.f, 196.f}, {46.f, 25.f, 132.f}, 15.f, 11.f), 8.f);
		for (int i = 0; i < 4; ++i)
		{
			const float y = 16.f + 6.2f * static_cast<float>(i);
			d = Melt(d, Rod(p, {52.f, y, 130.f}, {63.f - std::fabs(static_cast<float>(i) - 1.5f) * 2.f, y, 125.f}, 6.f, 4.6f), 2.2f);
			d = Melt(d, Rod(p, {22.f, y + 13.f, 127.f}, {34.f, y + 13.f, 124.f}, 5.4f, 4.2f), 2.f);
		}
		// The ball under the right paw.
		const float ball = Len(w - Vec3(68.f, 26.f, 134.f)) - 17.f + 1.1f * std::fabs(std::sin(std::atan2(w.y - 26.f, w.x - 68.f) * 5.f)) * std::fabs(std::sin((w.z - 134.f) * 0.17f));
		d = Melt(d, ball, 1.2f);
		// Tail like a flame against the back, and a collar with a bell.
		d = Melt(d, Rod(p, {-66.f, 0.f, 140.f}, {-74.f, 0.f, 196.f}, 11.f, 8.f), 8.f);
		d = Melt(d, Rod(p, {-74.f, 6.f, 192.f}, {-66.f, 12.f, 222.f}, 9.f, 3.f), 6.f);
		const Vec3 k = p - Vec3(27.f, 0.f, 211.f);
		const float tilt = k.z + k.x * 0.55f;
		d = Melt(d, Len(Vec3(Len(Vec3(k.x, k.y * 0.95f, 0.f)) - 35.f, tilt, 0.f)) - 4.f, 1.6f);
		d = Melt(d, Len(p - Vec3(63.f, 0.f, 190.f)) - 8.f, 1.4f);
		// The head: a broad skull, heavy brows, a short snout and an open mouth.
		float head = Egg(p, {24.f, 0.f, 246.f}, {38.f, 35.f, 37.f});
		head = Melt(head, Egg(p, {58.f, 0.f, 243.f}, {23.f, 24.f, 15.f}), 9.f);
		head = Melt(head, Egg(p, {54.f, 0.f, 220.f}, {20.f, 19.f, 9.f}), 5.f);
		head = Melt(head, Egg(p, {74.f, 0.f, 252.f}, {9.f, 11.f, 7.f}), 4.f);
		head = Melt(head, Rod(p, {60.f, 5.f, 266.f}, {48.f, 27.f, 272.f}, 6.5f, 7.f), 4.f);
		head = Melt(head, Egg(p, {62.f, 14.f, 258.f}, {6.4f, 6.4f, 6.4f}), 1.2f);
		head = Melt(head, Rod(p, {72.f, 10.f, 244.f}, {62.f, 24.f, 238.f}, 5.5f, 5.f), 4.f);
		head = Melt(head, Rod(p, {20.f, 35.f, 268.f}, {12.f, 45.f, 262.f}, 8.f, 4.5f), 4.f);
		const float mouth = Block(p, {66.f, 0.f, 230.f}, {18.f, 15.f, 5.6f}, 5.f);
		head = Cut(head, mouth, 2.f);
		head = std::min(head, Egg(p, {60.f, 0.f, 226.f}, {15.f, 8.f, 3.f}));
		head = std::min(head, Rod(p, {75.f, 11.f, 237.f}, {75.f, 10.6f, 228.f}, 3.f, 0.8f));
		for (int i = 0; i < 3; ++i) { head = std::min(head, Block(p, {78.f - 0.4f * static_cast<float>(i * i), 2.4f + 3.4f * static_cast<float>(i) * 0.8f, 234.f}, {1.8f, 1.4f, 2.6f}, 0.7f)); }
		d = Melt(d, head, 7.f);
		if (w.x < 52.f && w.z > 196.f) { for (const Vec3& c : curls) { if (Dot(w - c, w - c) < 400.f) { d = Melt(d, Curl(w, c, 11.5f), 1.4f); } } }
		return d + 0.5f * (Fbm(w.x * 0.11f + w.z * 0.07f, w.y * 0.11f, 2, 5u) - 0.5f);
	}, 420.f);
}

void SerpentBannerPiece(B& b)
{
	// Stands out from the wall like a shop sign. The origin is on the wall at the height of the pole.
	b.Tube(Mat::WoodDark, {-6.f, 0.f, 0.f}, {128.f, 0.f, 6.f}, 3.6f, 2.8f, 8, false);
	b.Tube(Mat::Rope, {-2.f, 0.f, 44.f}, {104.f, 0.f, 6.f}, 1.2f, 1.2f, 6, false);
	b.emblem = B::Sign::Serpent;
	b.Cloth(Mat::ClothCream, {{66.f, 0.f, 1.f}, {66.f, 7.f, -76.f}, {67.f, -5.f, -160.f}, {65.f, 4.f, -236.f}}, {1.f, 0.f, 0.f}, 96.f);
	b.emblem = B::Sign::None;
	b.Ball(Mat::Bronze, {130.f, 0.f, 6.f}, {4.4f, 4.4f, 4.4f}, 8, 6);
}

/** The alarm: a great bell between two timber posts, with a red pull rope. */
void BellFramePiece(B& b)
{
	for (const float s : {-1.f, 1.f})
	{
		b.Box(Mat::Stone, {0.f, s * 250.f, 26.f - kDeep * 0.5f}, {62.f, 62.f, 26.f + kDeep * 0.5f});
		if (b.fine) { b.Bevel(Mat::Rock, {0.f, s * 250.f, 60.f}, {46.f, 46.f, 12.f}, {}, 4.f); }
		Post(b, {0.f, s * 250.f, 50.f}, 520.f, 23.f);
		b.Bevel(Mat::WoodDark, {0.f, s * 250.f, 574.f}, {30.f, 30.f, 8.f}, {}, 2.f);
		for (const float f : {-1.f, 1.f}) { Beam(b, {f * 80.f, s * 250.f, 50.f}, {f * 18.f, s * 250.f, 220.f}, 9.f); Beam(b, {0.f, s * 228.f, 400.f}, {0.f, s * 150.f, 486.f}, 9.f); }
	}
	b.Box(Mat::WoodDark, {0.f, 0.f, 512.f}, {17.f, 380.f, 22.f}, {}, true, ST_Beam);
	b.Box(Mat::WoodDark, {0.f, 0.f, 440.f}, {12.f, 290.f, 13.f}, {}, true, ST_Beam);
	for (const float x : {-1.f, 1.f}) { b.Tube(Mat::Rope, {x * 18.f, -20.f, 520.f}, {x * 7.f, 0.f, 424.f}, 3.f, 3.f, 6, false); b.Tube(Mat::Rope, {x * 18.f, 20.f, 520.f}, {x * 7.f, 0.f, 424.f}, 3.f, 3.f, 6, false); }
	Bell(b, {0.f, 0.f, 412.f}, 82.f);
	b.SolidBox({0.f, 0.f, 330.f}, {70.f, 70.f, 84.f});
	b.Tube(Mat::ClothRed, {0.f, 118.f, 430.f}, {4.f, 122.f, 150.f}, 3.6f, 3.6f, 8, false);
	Tassel(b, {4.f, 122.f, 152.f}, 1.7f);
	// The ram that swings against the bell.
	b.Tube(Mat::WoodDark, {-190.f, 0.f, 300.f}, {-88.f, 0.f, 300.f}, 11.f, 11.f, 12, false);
	for (const float x : {-172.f, -110.f}) { b.Tube(Mat::Rope, {x, 0.f, 308.f}, {x * 0.35f, 0.f, 500.f}, 1.8f, 1.8f, 6, false); }
}

/** A braced timber tower, 7 m to the deck, with a ladder up the +X side. */
void WatchTowerPiece(B& b)
{
	const float deck = 700.f;
	const auto Leg = [&](float x, float y, float z) { const float k = Lerp(230.f, 170.f, z / deck); return Vec3(x * k, y * k, z); };
	for (const float x : {-1.f, 1.f})
	{
		for (const float y : {-1.f, 1.f})
		{
			Beam(b, Leg(x, y, -60.f), Leg(x, y, deck), 15.f);
			b.SolidHull({Leg(x, y, -60.f) + Vec3(-15.f, -15.f, 0.f), Leg(x, y, -60.f) + Vec3(15.f, 15.f, 0.f), Leg(x, y, -60.f) + Vec3(-15.f, 15.f, 0.f), Leg(x, y, -60.f) + Vec3(15.f, -15.f, 0.f), Leg(x, y, deck) + Vec3(-15.f, -15.f, 0.f), Leg(x, y, deck) + Vec3(15.f, 15.f, 0.f), Leg(x, y, deck) + Vec3(-15.f, 15.f, 0.f), Leg(x, y, deck) + Vec3(15.f, -15.f, 0.f)});
			b.Box(Mat::Stone, Vec3(x * 232.f, y * 232.f, -60.f), {34.f, 34.f, 76.f}, {}, false);
			b.Bevel(Mat::WoodDark, {x * 186.f, y * 186.f, 850.f}, {9.f, 9.f, 150.f}, {}, 1.8f);
		}
	}
	for (int side = 0; side < 4; ++side)
	{
		const auto Turn = [&](const Vec3& v) { return side == 0 ? v : side == 1 ? Vec3(-v.x, v.y, v.z) : side == 2 ? Vec3(v.y, v.x, v.z) : Vec3(v.y, -v.x, v.z); };
		for (const float z : {60.f, 370.f, 660.f}) { Beam(b, Turn(Leg(1.f, -1.f, z)), Turn(Leg(1.f, 1.f, z)), 9.f); }
		for (const float z : {60.f, 370.f}) { if (side != 0) { Beam(b, Turn(Leg(1.f, -1.f, z)), Turn(Leg(1.f, 1.f, z + 290.f)), 6.f); Beam(b, Turn(Leg(1.f, 1.f, z)), Turn(Leg(1.f, -1.f, z + 290.f)), 6.f); } }
		// Railings, with a gap at the ladder.
		const float gap = side == 0 ? 52.f : 0.f;
		for (const float s : {-1.f, 1.f})
		{
			const float from = gap, to = 196.f;
			for (const float z : {742.f, 772.f, 802.f}) { Beam(b, Turn({196.f, s * from, z}), Turn({196.f, s * to, z}), z > 800.f ? 5.f : 2.6f); }
			for (int i = 0; i <= 3; ++i) { const float y = s * Lerp(from, to, static_cast<float>(i) / 3.f); Beam(b, Turn({196.f, y, 706.f}), Turn({196.f, y, 800.f}), 3.4f); }
			const Vec3 c = Turn({196.f, s * (from + to) * 0.5f, 754.f}), h = Turn({5.f, (to - from) * 0.5f, 50.f});
			b.SolidBox(c, {std::fabs(h.x), std::fabs(h.y), h.z});
		}
	}
	b.Box(Mat::WoodDark, {0.f, 0.f, deck}, {206.f, 206.f, 9.f});
	b.Roof({0.f, 0.f, 1000.f}, 290.f, 290.f, 170.f, 16.f, 44.f);
	for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodDark, {238.f, s * 28.f, -20.f}, {206.f, s * 28.f, 770.f}, 4.6f, 4.2f, 8, false); }
	for (int i = 0; i < 24; ++i) { const float z = 14.f + 30.f * static_cast<float>(i), x = Lerp(238.f, 206.f, z / 770.f); b.Tube(Mat::WoodDark, {x, -30.f, z}, {x, 30.f, z}, 2.7f, 2.7f, 7, false); }
	b.SolidBox({218.f, 0.f, 350.f}, {10.f, 36.f, 356.f}, {}, ST_Rough);
	b.Lantern({200.f, 200.f, 985.f}, 1.3f); b.Lantern({200.f, -200.f, 985.f}, 1.3f);
}

void CrateStackPiece(B& b)
{
	Box3(b, {-60.f, -72.f, 0.f}, {58.f, 62.f, 48.f}, 4.f, true); Box3(b, {-56.f, 66.f, 0.f}, {56.f, 58.f, 45.f}, -7.f, false); Box3(b, {70.f, -58.f, 0.f}, {50.f, 56.f, 42.f}, 11.f, true);
	Box3(b, {-58.f, -18.f, 97.f}, {54.f, 60.f, 44.f}, 9.f, true); Box3(b, {66.f, 62.f, 0.f}, {44.f, 46.f, 36.f}, -18.f, true);
}

/** A two-wheeled cart under a canvas tilt. Its shafts point along +X. */
void CoveredCartPiece(B& b)
{
	b.Box(Mat::WoodDark, {-20.f, 0.f, 88.f}, {160.f, 78.f, 8.f});
	for (const float s : {-1.f, 1.f})
	{
		if (b.fine) { b.Boards(Mat::WoodDark, {-20.f, s * 78.f, 120.f}, {160.f, 4.f, 26.f}, {}, 17.f); } else { b.Box(Mat::WoodDark, {-20.f, s * 78.f, 120.f}, {160.f, 4.f, 26.f}, {}, false); }
		b.Tube(Mat::WoodDark, {130.f, s * 52.f, 86.f}, {330.f, s * 40.f, 74.f}, 6.f, 4.6f, 8, false);
		const Vec3 hub(-30.f, s * 98.f, 66.f);
		std::vector<B::Knot> rim, tyre;
		for (int i = 0; i <= 30; ++i) { const float a = 2.f * kPi * static_cast<float>(i) / 30.f; const Vec3 d(std::cos(a), 0.f, std::sin(a)); rim.push_back({hub + d * 58.f}); tyre.push_back({hub + d * 64.f}); }
		b.Sweep(Mat::WoodDark, rim, {{-5.f, -5.f}, {5.f, -5.f}, {5.f, 5.f}, {-5.f, 5.f}}, {0.f, 1.f, 0.f});
		b.Sweep(Mat::Steel, tyre, {{-4.f, -1.f}, {4.f, -1.f}, {4.f, 1.f}, {-4.f, 1.f}}, {0.f, 1.f, 0.f});
		for (int i = 0; i < 12; ++i) { const float a = 30.f * static_cast<float>(i) * kDeg; b.Tube(Mat::WoodDark, hub, hub + Vec3(std::cos(a) * 55.f, 0.f, std::sin(a) * 55.f), 3.6f, 2.6f, 6, false); }
		b.Tube(Mat::WoodDark, hub - Vec3(0.f, 12.f, 0.f), hub + Vec3(0.f, 12.f, 0.f), 12.f, 10.f, 12, false);
	}
	b.Tube(Mat::WoodDark, {-30.f, -98.f, 66.f}, {-30.f, 98.f, 66.f}, 6.f, 6.f, 8, false);
	b.Bevel(Mat::WoodDark, {140.f, 0.f, 40.f}, {5.f, 60.f, 44.f}, {}, 1.5f);
	b.SolidBox({-20.f, 0.f, 168.f}, {150.f, 80.f, 72.f});
	// Canvas over five hoops. It sags between them.
	constexpr int cols = 41, rows = 25;
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	for (int j = 0; j < rows; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const float u = static_cast<float>(i) / static_cast<float>(cols - 1), a = kPi * static_cast<float>(j) / static_cast<float>(rows - 1), sag = 5.f * std::fabs(std::sin(u * kPi * 4.f)) * (0.4f + 0.6f * std::sin(a)) + 3.f * (Fbm(u * 9.f, a * 3.f, 3, 91u) - 0.5f);
			pos.push_back({-186.f + 332.f * u, std::cos(a) * (84.f - sag), 126.f + std::pow(std::max(0.f, std::sin(a)), 0.72f) * (118.f - sag)});
			uv.push_back({u * 332.f / 40.f, static_cast<float>(j) * 11.f / 40.f});
		}
	}
	if (b.fine) { b.Sheet(Mat::Sail, pos, uv, cols, rows, {0.f, 0.f, 1.f}, true); }
	else { b.Box(Mat::Sail, {-20.f, 0.f, 190.f}, {160.f, 80.f, 50.f}, {}, false); }
	for (int k = 0; k < 5; ++k)
	{
		std::vector<B::Knot> hoop;
		for (int j = 0; j <= 14; ++j) { const float a = kPi * static_cast<float>(j) / 14.f; hoop.push_back({Vec3(-180.f + 80.f * static_cast<float>(k), std::cos(a) * 82.f, 124.f + std::pow(std::max(0.f, std::sin(a)), 0.72f) * 114.f), 2.4f}); }
		b.Limb(Mat::WoodDark, hoop, 6);
	}
	Box3(b, {-120.f, 20.f, 96.f}, {34.f, 34.f, 28.f}, 6.f, true);
}

void ChestPiece(B& b, bool open)
{
	b.SolidBox({0.f, 0.f, 32.f}, {34.f, 58.f, 32.f});
	const auto Band = [&](const Vec3& c, const Vec3& h) { b.Bevel(Mat::Gold, c, h, {}, 0.8f); };
	b.Bevel(Mat::WoodRed, {0.f, 0.f, 22.f}, {32.f, 56.f, 20.f}, {}, 1.6f);
	for (const float s : {-1.f, 0.f, 1.f}) { Band({32.4f, s * 44.f, 22.f}, {1.2f, 5.f, 20.6f}); }
	Band({32.4f, 0.f, 4.f}, {1.3f, 56.6f, 3.f}); Band({32.4f, 0.f, 39.f}, {1.3f, 56.6f, 3.f});
	for (const float s : {-1.f, 1.f}) { Band({0.f, s * 56.4f, 22.f}, {32.f, 1.2f, 4.f}); b.Tube(Mat::Bronze, {-9.f, s * 60.f, 24.f}, {9.f, s * 60.f, 24.f}, 1.6f, 1.6f, 8, false); }
	// The lid is half a barrel. Open, it leans back on its hinges.
	const Frame3 lid{Mat3::From({open ? 72.f : 0.f, 0.f, 0.f}), {-32.f, 0.f, 43.f}};
	constexpr int cols = 13;
	for (int band = 0; band < 4; ++band)
	{
		std::vector<Vec3> pos;
		std::vector<Vec2> uv;
		const float w = band == 0 ? 56.f : 5.2f, y = band == 0 ? 0.f : -44.f + 44.f * static_cast<float>(band - 1), r = band == 0 ? 0.f : 1.1f;
		for (int j = 0; j < 2; ++j) { for (int i = 0; i < cols; ++i) { const float a = kPi * static_cast<float>(i) / static_cast<float>(cols - 1); pos.push_back(lid.Apply({32.f + std::cos(a) * (32.f + r), y + (j ? w : -w), std::sin(a) * (21.f + r)})); uv.push_back({static_cast<float>(i) * 0.12f, j ? 1.f : 0.f}); } }
		b.Sheet(band == 0 ? Mat::WoodRed : Mat::Gold, pos, uv, cols, 2, lid.m.Apply({0.f, 0.f, 1.f}), true);
	}
	for (const float s : {-1.f, 1.f}) { for (int i = 0; i + 1 < cols; ++i) { const auto A = [&](int k) { const float a = kPi * static_cast<float>(k) / static_cast<float>(cols - 1); return lid.Apply({32.f + std::cos(a) * 32.f, s * 56.f, std::sin(a) * 21.f}); }; b.Tri(Mat::WoodRed, lid.Apply({32.f, s * 56.f, 0.f}), A(i), A(i + 1), {0.f, s, 0.f}); } }
	b.Bevel(Mat::Gold, open ? Vec3(33.6f, 0.f, 34.f) : Vec3(33.8f, 0.f, 42.f), {1.6f, 9.f, 10.f}, {}, 1.f);
	if (open) { b.Box(Mat::Ink, {0.f, 0.f, 41.f}, {29.f, 52.f, 1.f}, {}, false); }
}

/** An open-fronted store: racks of spears, a raised floor, and room for a chest. Faces +X. */
void ArmoryPiece(B& b)
{
	b.Box(Mat::Stone, {0.f, 0.f, 12.f - kDeep * 0.5f}, {330.f, 480.f, 12.f + kDeep * 0.5f});
	b.Box(Mat::WoodDark, {0.f, 0.f, 30.f}, {300.f, 450.f, 7.f});
	const auto WallOf = [&](const Vec3& c, const Vec3& h) { if (b.fine) { b.Boards(Mat::WoodDark, c, h, {}, 22.f); b.SolidBox(c, h); } else { b.Box(Mat::WoodDark, c, h); } };
	WallOf({-292.f, 0.f, 190.f}, {7.f, 450.f, 154.f});
	for (const float s : {-1.f, 1.f}) { WallOf({-60.f, s * 443.f, 190.f}, {226.f, 7.f, 154.f}); }
	for (const float y : {-440.f, -165.f, 165.f, 440.f}) { Post(b, {286.f, y, 36.f}, 318.f, 14.f); b.Bevel(Mat::Stone, {286.f, y, 40.f}, {21.f, 21.f, 9.f}, {}, 3.f); for (const float s : {-1.f, 1.f}) { Beam(b, {286.f, y + s * 10.f, 290.f}, {286.f, y + s * 54.f, 340.f}, 6.f); } }
	b.Box(Mat::WoodDark, {286.f, 0.f, 352.f}, {13.f, 480.f, 13.f}, {}, true, ST_Beam);
	b.Box(Mat::WoodDark, {-292.f, 0.f, 352.f}, {13.f, 480.f, 13.f}, {}, false);
	b.Roof({0.f, 0.f, 372.f}, 420.f, 570.f, 210.f, 250.f, 46.f);
	// Spears stand in racks along both sides, and a round shield hangs at the back.
	for (const float s : {-1.f, 1.f})
	{
		Beam(b, {-240.f, s * 418.f, 96.f}, {120.f, s * 418.f, 96.f}, 4.f); Beam(b, {-240.f, s * 424.f, 200.f}, {120.f, s * 424.f, 200.f}, 4.f);
		for (int i = 0; i < 11; ++i)
		{
			const float x = -225.f + 33.f * static_cast<float>(i);
			const Vec3 foot(x, s * 396.f, 38.f), tip(x + 4.f, s * 430.f, 274.f), d = Norm(tip - foot);
			b.Tube(Mat::WoodDark, foot, tip, 2.f, 1.8f, 7, false);
			b.Tube(Mat::ClothRed, tip - d * 9.f, tip, 3.6f, 2.6f, 8, false);
			b.Tube(Mat::Steel, tip, tip + d * 9.f, 2.f, 4.4f, 6, false); b.Tube(Mat::Steel, tip + d * 9.f, tip + d * 34.f, 4.4f, 0.3f, 6, false);
		}
	}
	for (const float y : {-250.f, 250.f}) { b.Lathe(Mat::Bronze, {-283.f, y, 230.f}, {{0.1f, 0.f}}, 6); b.Ball(Mat::WoodRed, {-281.f, y, 220.f}, {7.f, 44.f, 44.f}, 22, 10); b.Ball(Mat::Bronze, {-274.f, y, 220.f}, {7.f, 12.f, 12.f}, 12, 8); }
	Box3(b, {-230.f, -330.f, 37.f}, {40.f, 44.f, 34.f}, 5.f, true); Box3(b, {-226.f, 330.f, 37.f}, {42.f, 40.f, 36.f}, -6.f, false);
	b.Lantern({320.f, -302.f, 336.f}, 1.9f); b.Lantern({320.f, 302.f, 336.f}, 1.9f); b.Lantern({-60.f, 0.f, 338.f}, 1.2f);
}

/** Bamboo scaffolding, 6 m wide, with two plank floors. */
void ScaffoldPiece(B& b)
{
	for (int i = 0; i < 4; ++i)
	{
		const float y = -300.f + 200.f * static_cast<float>(i);
		for (const float x : {-90.f, 90.f})
		{
			Bamboo(b, {x, y, -60.f}, {x + 3.f, y - 2.f, 660.f + 30.f * static_cast<float>((i * 7) % 3)}, 6.f);
			b.SolidBox({x, y, 300.f}, {7.f, 7.f, 360.f});
			for (const float z : {268.f, 548.f}) { Tie(b, {x, y, z}, {0.f, 0.f, 1.f}, 9.f); }
		}
		for (const float z : {268.f, 548.f}) { Bamboo(b, {-112.f, y + 9.f, z}, {112.f, y + 9.f, z}, 4.6f); }
	}
	for (const float z : {268.f, 548.f, 378.f, 646.f}) { for (const float x : {-90.f, 90.f}) { if (z < 600.f || x > 0.f) { Bamboo(b, {x + 9.f, -330.f, z}, {x + 9.f, 330.f, z + 4.f}, 5.f); } } }
	Bamboo(b, {99.f, -300.f, 10.f}, {99.f, 100.f, 540.f}, 4.4f); Bamboo(b, {-99.f, 300.f, 10.f}, {-99.f, -100.f, 540.f}, 4.4f);
	for (const float z : {282.f, 562.f})
	{
		if (b.fine) { for (int i = 0; i < 6; ++i) { b.Bevel(Mat::WoodDark, {-75.f + 30.f * static_cast<float>(i), 4.f * static_cast<float>(i % 3) - 4.f, z + 0.8f * static_cast<float>(i % 2)}, {14.f, 318.f, 3.f}, {0.f, 0.7f * static_cast<float>(i % 3) - 0.7f, 0.f}, 0.8f); } }
		else { b.Box(Mat::WoodDark, {0.f, 0.f, z}, {90.f, 318.f, 3.f}, {}, false); }
		b.SolidBox({0.f, 0.f, z - 1.f}, {90.f, 318.f, 5.f});
	}
}

/** A moored boat, 6 m long. The origin is at the waterline. */
void SkiffPiece(B& b)
{
	constexpr int cols = 25, rows = 9;
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	for (int j = 0; j < rows; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const float u = -1.f + 2.f * static_cast<float>(i) / static_cast<float>(cols - 1), a = -90.f + 180.f * static_cast<float>(j) / static_cast<float>(rows - 1);
			const float w = 78.f * std::pow(std::max(0.f, 1.f - std::pow(std::fabs(u), 2.6f)), 0.6f) + 6.f, rim = 46.f + 34.f * u * u * std::fabs(u);
			const float s = std::sin(a * kDeg), c = std::cos(a * kDeg);
			pos.push_back({u * 300.f, w * (s >= 0.f ? 1.f : -1.f) * std::pow(std::fabs(s), 0.6f), rim - (rim + 28.f * (1.f - u * u)) * std::pow(std::max(0.f, c), 0.7f)});
			uv.push_back({static_cast<float>(i) * 0.17f, static_cast<float>(j) * 0.2f});
		}
	}
	b.Sheet(Mat::WoodDark, pos, uv, cols, rows, {0.f, 0.f, -1.f}, true);
	for (const float s : {0.f, static_cast<float>(rows - 1)}) { std::vector<B::Knot> rim; for (int i = 0; i < cols; ++i) { rim.push_back({pos[static_cast<size_t>(s) * cols + static_cast<size_t>(i)], 3.6f}); } b.Limb(Mat::WoodDark, rim, 6); }
	for (const float x : {-150.f, 0.f, 150.f}) { b.Bevel(Mat::WoodDark, {x, 0.f, 30.f}, {13.f, 70.f, 3.f}, {}, 1.f); }
	b.Bevel(Mat::WoodDark, {0.f, 0.f, -4.f}, {220.f, 48.f, 3.f}, {}, 1.f);
	b.SolidHull({{-290.f, 0.f, 60.f}, {290.f, 0.f, 60.f}, {-200.f, -70.f, 8.f}, {-200.f, 70.f, 8.f}, {200.f, -70.f, 8.f}, {200.f, 70.f, 8.f}, {-180.f, -30.f, -26.f}, {-180.f, 30.f, -26.f}, {180.f, -30.f, -26.f}, {180.f, 30.f, -26.f}});
	b.Tube(Mat::WoodDark, {-230.f, 30.f, 44.f}, {130.f, -34.f, 52.f}, 3.f, 3.f, 7, false); b.Bevel(Mat::WoodDark, {172.f, -41.f, 53.f}, {44.f, 9.f, 1.6f}, {1.2f, -10.f, 0.f}, 0.7f);
	Box3(b, {-90.f, 0.f, 0.f}, {30.f, 30.f, 22.f}, 12.f, true);
	b.Tube(Mat::WoodDark, {270.f, 0.f, 70.f}, {286.f, 0.f, 170.f}, 3.f, 2.6f, 7, false);
	b.Lantern({292.f, 0.f, 166.f}, 0.9f);
}
} // namespace ab
