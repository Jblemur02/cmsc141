#include "Sculpt.h"

// Ground that asks for the right mount: fallen trees, a trunk across a cutting, shoals, mud, scree, and the marks that show them.
// Every piece carries its footing as a tag on its solids, so a layout only has to place it.
namespace ab
{
namespace
{
using B = Builder;

void Moss(B& b, Rng& r, const Vec3& at, float wide, float along)
{
	b.Boulder(r.P(0.5f) ? Mat::Weeds : Mat::Leaf, at, {along, wide, r.R(3.f, 6.f)}, static_cast<uint32_t>(r.R(1.f, 9000.f)), 14, 6);
}
/** A dead bough that forks twice. */
void Bough(B& b, Rng& r, const Vec3& from, Vec3 dir, float len, float rad, int depth)
{
	std::vector<B::Knot> path{{from, rad}};
	Vec3 p = from;
	const int n = b.fine ? 6 : 3;
	for (int i = 1; i <= n; ++i)
	{
		dir = Norm(dir + Vec3(r.R(-1.f, 1.f), r.R(-1.f, 1.f), r.R(-0.8f, 0.8f)) * 0.22f);
		p += dir * (len / static_cast<float>(n));
		path.push_back({p, rad * Lerp(1.f, depth > 0 ? 0.6f : 0.18f, static_cast<float>(i) / static_cast<float>(n))});
	}
	b.Limb(Mat::DeadBark, path, rad > 12.f ? (b.fine ? 14 : 7) : b.fine ? 7 : 4);
	if (depth <= 0) { return; }
	for (int i = 0; i < 2 + depth % 2; ++i)
	{
		const B::Knot& k = path[static_cast<size_t>(n / 2 + i % (n / 2 + 1))];
		Bough(b, r, k.p, Norm(dir + Norm({r.R(-1.f, 1.f), r.R(-1.f, 1.f), r.R(-0.3f, 0.9f)}) * 0.9f), len * r.R(0.5f, 0.75f), k.w * 0.62f, depth - 1);
	}
}
/** Torn roots and the earth they lifted, round `at`, facing along `out`. None points up more steeply than `high`. */
void RootPlate(B& b, Rng& r, const Vec3& at, const Vec3& out, float size, float high = 1.f)
{
	const Vec3 side = Norm(Cross(Vec3(0.f, 0.f, 1.f), out)), up(0.f, 0.f, 1.f);
	b.Boulder(Mat::Earth, at + out * (size * 0.05f), Vec3(std::fabs(out.x) * size * 0.26f + std::fabs(side.x) * size * 0.86f, std::fabs(out.y) * size * 0.26f + std::fabs(side.y) * size * 0.86f, size * 0.86f), 61u, b.fine ? 36 : 12, b.fine ? 24 : 8);
	const int n = b.fine ? 17 : 9;
	for (int i = 0; i < n; ++i)
	{
		const float a = 360.f * (static_cast<float>(i) + r.R(-0.3f, 0.3f)) / static_cast<float>(n);
		const Vec3 d = side * std::cos(a * kDeg) + up * std::sin(a * kDeg);
		if (d.z > high || (high >= 1.f && at.z + d.z * size < -size * 0.4f)) { continue; }
		const float w = size * r.R(0.05f, 0.09f), far = size * r.R(0.85f, 1.35f);
		b.Limb(Mat::Bark, {{at + d * (size * 0.15f) + out * (size * 0.05f), w * 1.7f}, {at + d * (size * 0.55f) + out * (size * r.R(0.12f, 0.3f)), w * 1.2f}, {at + d * far * 0.85f + out * (size * r.R(0.05f, 0.45f)), w * 0.6f}, {at + d * far + out * (size * r.R(0.f, 0.7f)) + Vec3(0.f, 0.f, r.R(-12.f, 12.f)), w * 0.16f}}, b.fine ? 9 : 5);
	}
}
} // namespace

/** A whole tree down across a path, along Y. Its back stands 1.85 m off the ground: too much for a horse, not for a stag. */
void FallenTreePiece(B& b)
{
	Rng r(71u);
	std::vector<B::Knot> trunk;
	const int n = b.fine ? 14 : 5;
	for (int i = 0; i <= n; ++i) { const float t = static_cast<float>(i) / static_cast<float>(n); trunk.push_back({{9.f * std::sin(t * 5.f), Lerp(-640.f, 700.f, t), Lerp(103.f, 142.f, t) + 4.f * std::sin(t * 9.f)}, Lerp(106.f, 68.f, t)}); }
	b.Limb(Mat::Bark, trunk, b.fine ? 32 : 10);
	RootPlate(b, r, {0.f, -668.f, 108.f}, {0.f, -1.f, 0.f}, 225.f);
	// The boughs under it hold it off the ground, those above were snapped by the fall.
	for (int i = 0; i < 5; ++i)
	{
		const float y = -160.f + 190.f * static_cast<float>(i), s = i % 2 ? 1.f : -1.f;
		b.Limb(Mat::Bark, {{{s * 30.f, y, 88.f}, 17.f}, {{s * 118.f, y + 40.f, 40.f}, 13.f}, {{s * 175.f, y + 66.f, -26.f}, 8.f}}, b.fine ? 10 : 6);
		b.Limb(Mat::Bark, {{{-s * 46.f, y + 60.f, 150.f}, 14.f}, {{-s * 92.f, y + 74.f, 182.f}, 12.f}, {{-s * 116.f, y + 82.f, 198.f}, 8.f}}, b.fine ? 9 : 5);
	}
	for (int i = 0; i < (b.fine ? 9 : 4); ++i) { const float a = 40.f * static_cast<float>(i); Bough(b, r, {0.f, 640.f + 8.f * static_cast<float>(i), 142.f}, Norm({std::cos(a * kDeg), r.R(0.5f, 1.2f), std::sin(a * kDeg) * 0.8f}), r.R(170.f, 280.f), r.R(11.f, 19.f), b.fine ? 3 : 1); }
	if (b.fine)
	{
		for (int i = 0; i < 26; ++i) { const float t = r.R(0.03f, 0.92f), rad = Lerp(106.f, 68.f, t); Moss(b, r, {r.R(-0.5f, 0.5f) * rad, Lerp(-640.f, 700.f, t), Lerp(103.f, 142.f, t) + rad * r.R(0.90f, 0.98f)}, r.R(14.f, 30.f), r.R(16.f, 44.f)); }
		for (int i = 0; i < 16; ++i) { Tuft(b, r, {r.R(-120.f, 120.f), r.R(-620.f, 640.f), 0.f}, r.R(16.f, 34.f), r.R(26.f, 58.f), 2); }
	}
	// A squared back, so the height that counts is the same all along. Upright sides: a leap that falls short must not slide up them.
	b.SolidHull({{-74.f, -640.f, 0.f}, {74.f, -640.f, 0.f}, {-68.f, 700.f, 0.f}, {68.f, 700.f, 0.f}, {-74.f, -640.f, 214.f}, {74.f, -640.f, 214.f}, {-68.f, 700.f, 214.f}, {68.f, 700.f, 214.f}});
	b.SolidHull({{-190.f, -640.f, 0.f}, {190.f, -640.f, 0.f}, {-190.f, -730.f, 0.f}, {190.f, -730.f, 0.f}, {-130.f, -640.f, 290.f}, {130.f, -640.f, 290.f}, {-130.f, -730.f, 290.f}, {130.f, -730.f, 290.f}});
	b.SolidHull({{-120.f, 700.f, 0.f}, {120.f, 700.f, 0.f}, {-150.f, 900.f, 0.f}, {150.f, 900.f, 0.f}, {-90.f, 700.f, 190.f}, {90.f, 700.f, 190.f}, {-90.f, 900.f, 230.f}, {90.f, 900.f, 230.f}});
}

/**
 * An old cedar that lies across a cutting from rim to rim, 64 m along X. The top is worn flat and falls two metres from the
 * root end (+X) to the broken crown. Two snapped boughs lie over the way.
 */
void LongCedarPiece(B& b)
{
	Rng r(93u);
	const auto Top = [](float x) { return 100.f * x / 3200.f; };
	const auto Half = [](float x) { return Lerp(84.f, 104.f, (x + 3200.f) / 6400.f); };       // of the walkway
	const auto Rad = [](float x) { return Lerp(132.f, 205.f, (x + 3400.f) / 6800.f); };
	// The round of the trunk with a level top. The bark is worn through along the middle and stands up in a ragged lip beside it.
	const int cols = b.fine ? 190 : 14, rows = b.fine ? 58 : 9;
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	const auto Skin = [&](float x, float turn) -> Vec3
	{
		// From one edge of the flat, under the trunk, to the other.
		const float rad = Rad(x), h = Half(x), a0 = std::acos(Clamp(h / rad, -1.f, 1.f)) / kDeg, a = Lerp(a0, -180.f - a0, turn), drop = std::sqrt(std::max(rad * rad - h * h, 0.f)), edge = std::min(turn, 1.f - turn);
		if (!b.fine) { return {x, std::cos(a * kDeg) * rad, Top(x) - drop + std::sin(a * kDeg) * rad}; }
		const float furrow = 1.f - std::fabs(2.f * Fbm(x * 0.0035f, a * 0.17f, 3, 41u) - 1.f), knot = Fbm(x * 0.0042f + 9.f, a * 0.021f, 2, 77u) - 0.5f;
		const float bump = Smooth(0.f, 0.05f, edge) * (17.f * furrow * furrow - 11.f + 34.f * knot), lip = (1.f - Smooth(0.f, 0.045f, std::fabs(edge - 0.035f))) * (4.f + 15.f * Fbm(x * 0.011f, turn > 0.5f ? 4.f : 1.f, 3, 19u));
		return {x, std::cos(a * kDeg) * (rad + bump), Top(x) - drop + std::sin(a * kDeg) * (rad + bump) + lip};
	};
	for (int j = 0; j < rows; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const float x = -3420.f + 6840.f * static_cast<float>(i) / static_cast<float>(cols - 1), t = static_cast<float>(j) / static_cast<float>(rows - 1);
			// Closer together near the lip.
			pos.push_back(Skin(x, b.fine ? Lerp(t, 0.5f - 0.5f * std::cos(t * kPi), 0.7f) : t)); uv.push_back({static_cast<float>(j) * 9.f * 0.32f / static_cast<float>(rows - 1), x / 190.f});
		}
	}
	b.Sheet(Mat::Bark, pos, uv, cols, rows, {0.f, 1.f, 0.f}, true);
	// Both ends: splintered wood, not a hole.
	for (const float e : {-1.f, 1.f})
	{
		const int round = b.fine ? 49 : 13, deep = b.fine ? 9 : 3;
		const float x = 3420.f * e, mid = Top(x) - std::sqrt(std::max(Rad(x) * Rad(x) - Half(x) * Half(x), 0.f)) * 0.6f;
		pos.clear(); uv.clear();
		for (int j = 0; j < deep; ++j)
		{
			for (int i = 0; i < round; ++i)
			{
				const float t = static_cast<float>(i) / static_cast<float>(round - 1), k = static_cast<float>(j) / static_cast<float>(deep - 1);
				const Vec3 rim = Skin(x, t), hub(x, 0.f, mid), q = Mix(rim, hub, k);
				const float torn = j == 0 ? 0.f : 22.f + (b.fine ? 95.f * Fbm(q.y * 0.045f, q.z * 0.045f, 3, 23u) : 40.f) * Smooth(0.f, 0.5f, k);
				pos.push_back({x + e * torn, q.y, q.z}); uv.push_back({q.y / 120.f, q.z / 120.f});
			}
		}
		b.Sheet(Mat::DeadBark, pos, uv, round, deep, {e, 0.f, 0.f}, true);
	}
	// The walkway: grey heartwood, split along the grain.
	const int cross = b.fine ? 13 : 2;
	pos.clear(); uv.clear();
	for (int j = 0; j < cross; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const float x = -3420.f + 6840.f * static_cast<float>(i) / static_cast<float>(cols - 1), u = -1.f + 2.f * static_cast<float>(j) / static_cast<float>(cross - 1);
			const float sink = b.fine ? (std::fabs(u) < 0.99f ? -3.f : 0.f) + 7.f * (Fbm(x * 0.004f, u * 6.f, 3, 12u) - 0.5f) : 0.f;
			pos.push_back({x, u * Half(x), Top(x) + sink}); uv.push_back({u * 0.6f, x / 210.f});
		}
	}
	b.Sheet(Mat::DeadBark, pos, uv, cols, cross, {0.f, 0.f, 1.f});
	RootPlate(b, r, {3440.f, 0.f, -190.f}, {1.f, 0.f, 0.f}, 230.f, 0.35f);
	for (int i = 0; i < 8; ++i)
	{
		// Stubs along the flanks, and the crown that broke when it fell.
		const float x = -2500.f + 690.f * static_cast<float>(i), s = i % 2 ? 1.f : -1.f;
		b.Limb(Mat::Bark, {{{x, s * Rad(x) * 0.7f, Top(x) - 80.f}, 26.f}, {{x + 40.f, s * (Rad(x) + 60.f), Top(x) - 40.f}, 21.f}, {{x + 74.f, s * (Rad(x) + 128.f), Top(x) + 6.f}, 15.f}}, b.fine ? 12 : 6);
	}
	// The middle stays free: this is the end that riders leave by.
	for (int i = 0; i < (b.fine ? 12 : 4); ++i)
	{
		const float e = i % 2 ? 1.f : -1.f, k = static_cast<float>(i / 2);
		Bough(b, r, {-3360.f + 34.f * k, e * 104.f, Top(-3380.f) - 74.f - 9.f * k}, Norm({-0.75f + 0.16f * k, e * (0.8f + 0.1f * k), 0.12f + 0.08f * k}), r.R(210.f, 360.f), r.R(15.f, 27.f), b.fine ? 2 : 1);
	}
	if (b.fine)
	{
		for (int i = 0; i < 90; ++i) { const float x = r.R(-3300.f, 3300.f), s = r.P(0.5f) ? 1.f : -1.f; Moss(b, r, {x, s * (Half(x) + r.R(-16.f, 22.f)), Top(x) - r.R(0.f, 9.f)}, r.R(12.f, 26.f), r.R(24.f, 70.f)); }
		for (int i = 0; i < 40; ++i) { const float x = r.R(-3300.f, 3300.f), s = r.P(0.5f) ? 1.f : -1.f; Tuft(b, r, {x, s * (Half(x) + r.R(-4.f, 10.f)), Top(x) - 4.f}, r.R(12.f, 24.f), r.R(16.f, 36.f), 2); }
	}
	// Solids: level stretches of trunk, each tagged as a narrow way.
	for (int i = 0; i < 8; ++i)
	{
		const float x0 = -3420.f + 855.f * static_cast<float>(i), x1 = x0 + 855.f, h0 = Half(x0), h1 = Half(x1), d0 = Rad(x0), d1 = Rad(x1);
		b.SolidHull({{x0, -h0, Top(x0)}, {x0, h0, Top(x0)}, {x1, -h1, Top(x1)}, {x1, h1, Top(x1)}, {x0, -d0, Top(x0) - d0}, {x0, d0, Top(x0) - d0}, {x1, -d1, Top(x1) - d1}, {x1, d1, Top(x1) - d1}, {x0, -h0 * 0.6f, Top(x0) - d0 * 1.8f}, {x0, h0 * 0.6f, Top(x0) - d0 * 1.8f}, {x1, -h1 * 0.6f, Top(x1) - d1 * 1.8f}, {x1, h1 * 0.6f, Top(x1) - d1 * 1.8f}}, ST_Trail);
	}
	// What only a stag clears.
	for (const float x : {-1450.f, 1450.f})
	{
		const float z = Top(x), s = x > 0.f ? 1.f : -1.f;
		b.Limb(Mat::DeadBark, {{{x - 20.f, -s * 330.f, z - 60.f}, 44.f}, {{x - 12.f, -s * 200.f, z + 84.f}, 54.f}, {{x, 0.f, z + 146.f}, 60.f}, {{x + 14.f, s * 190.f, z + 180.f}, 50.f}, {{x + 30.f, s * 350.f, z + 232.f}, 34.f}}, b.fine ? 20 : 8);
		b.Limb(Mat::DeadBark, {{{x + 8.f, -s * 90.f, z - 6.f}, 40.f}, {{x + 4.f, 0.f, z + 40.f}, 44.f}, {{x, s * 96.f, z + 96.f}, 34.f}}, b.fine ? 14 : 6);
		for (int i = 0; i < 4; ++i) { Bough(b, r, {x + 6.f, s * (150.f + 55.f * static_cast<float>(i)), z + 150.f + 14.f * static_cast<float>(i)}, Norm({r.R(-1.f, 1.f), s * r.R(0.2f, 1.f), r.R(-0.2f, 0.7f)}), r.R(110.f, 190.f), 13.f, b.fine ? 2 : 0); }
		b.SolidHull({{x - 44.f, -170.f, z - 30.f}, {x + 44.f, -170.f, z - 30.f}, {x - 44.f, 170.f, z - 30.f}, {x + 44.f, 170.f, z - 30.f}, {x - 40.f, -170.f, z + 208.f}, {x + 40.f, -170.f, z + 208.f}, {x - 40.f, 170.f, z + 208.f}, {x + 40.f, 170.f, z + 208.f}});
	}
	b.SolidHull({{3420.f, -250.f, -330.f}, {3420.f, 250.f, -330.f}, {3530.f, -250.f, -330.f}, {3530.f, 250.f, -330.f}, {3420.f, -200.f, 20.f}, {3420.f, 200.f, 20.f}, {3530.f, -200.f, 20.f}, {3530.f, 200.f, 20.f}}, ST_Trail);
}

/** A sandbank just under the surface: 34 m along X, 11 m across. The top is the origin. */
void ShoalPiece(B& b)
{
	Rng r(27u);
	const int cols = b.fine ? 60 : 12, rows = b.fine ? 26 : 7;
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	for (int j = 0; j < rows; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const float u = -1.f + 2.f * static_cast<float>(i) / static_cast<float>(cols - 1), v = -1.f + 2.f * static_cast<float>(j) / static_cast<float>(rows - 1), x = u * 2050.f, y = v * 900.f;
			const float edge = std::max(std::fabs(x) - 1660.f, std::fabs(y) - 510.f - 60.f * std::sin(x * 0.004f + v)), ripple = b.fine ? 3.2f * std::sin((x * 0.9f + 40.f * std::sin(y * 0.011f)) * 0.075f) + 5.f * (Fbm(x * 0.004f, y * 0.004f, 3, 5u) - 0.5f) : 0.f;
			pos.push_back({x, y, (edge < 0.f ? ripple : -edge * 0.8f - edge * edge * 0.0012f)}); uv.push_back({x / 260.f, y / 260.f});
		}
	}
	b.Sheet(Mat::Sand, pos, uv, cols, rows, {0.f, 0.f, 1.f});
	// Stones and weed that break the surface show where it is.
	for (int i = 0; i < (b.fine ? 34 : 6); ++i)
	{
		const float s = i < 5 ? r.R(26.f, 46.f) : r.R(5.f, 16.f), side = r.P(0.5f) ? 1.f : -1.f;
		b.Boulder(r.P(0.6f) ? Mat::StoneMoss : Mat::StoneDark, {r.R(-1620.f, 1620.f), side * r.R(i < 5 ? 430.f : 260.f, 520.f), s * 0.1f}, {s * r.R(1.f, 1.6f), s, s * r.R(0.6f, 1.f)}, static_cast<uint32_t>(i) + 11u, b.fine ? 14 : 8, b.fine ? 9 : 5);
	}
	// The water hides the sand, so both edges stand up in long lips that are dry at low tide: the ford is the lane between them.
	for (const float side : {-1.f, 1.f})
	{
		float x = -1600.f + r.R(0.f, 160.f);
		while (x < 1500.f)
		{
			const float half = r.R(240.f, 430.f), wide = r.R(80.f, 125.f), y = side * (520.f + 34.f * std::sin(x * 0.0031f + side) + r.R(-16.f, 16.f));
			b.Boulder(Mat::Sand, {x + half, y + side * 40.f, 14.f}, {half, wide, r.R(50.f, 60.f)}, static_cast<uint32_t>(x + 5000.f), b.fine ? 26 : 10, b.fine ? 12 : 5);
			if (r.P(0.5f)) { b.Boulder(Mat::Weeds, {x + half * r.R(0.6f, 1.4f), y + side * r.R(30.f, 70.f), 60.f}, {r.R(16.f, 40.f), r.R(10.f, 18.f), r.R(4.f, 8.f)}, static_cast<uint32_t>(x + 9000.f), b.fine ? 12 : 6, b.fine ? 6 : 4); }
			x += half * 1.8f + r.R(0.f, 130.f);
		}
	}
	b.SolidHull({{-1700.f, -470.f, 0.f}, {1700.f, -470.f, 0.f}, {1700.f, 470.f, 0.f}, {-1700.f, 470.f, 0.f}, {-1600.f, -540.f, 0.f}, {1600.f, -540.f, 0.f}, {1600.f, 540.f, 0.f}, {-1600.f, 540.f, 0.f}, {-1900.f, -760.f, -190.f}, {1900.f, -760.f, -190.f}, {1900.f, 760.f, -190.f}, {-1900.f, 760.f, -190.f}}, ST_Shallow);
}

/** A bank of soft mud that stands a hand above low water: 30 m along X, 13 m across. */
void MudBankPiece(B& b)
{
	Rng r(38u);
	const int cols = b.fine ? 64 : 12, rows = b.fine ? 34 : 8;
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	const auto Z = [&](float x, float y)
	{
		const float e = std::pow(std::pow(std::fabs(x) / 1640.f, 3.f) + std::pow(std::fabs(y) / 760.f, 3.f), 1.f / 3.f);
		return -150.f * Smooth(0.84f, 1.25f, e) - 10.f * Smooth(0.5f, 0.86f, e);
	};
	for (int j = 0; j < rows; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const float x = -1950.f + 3900.f * static_cast<float>(i) / static_cast<float>(cols - 1), y = -950.f + 1900.f * static_cast<float>(j) / static_cast<float>(rows - 1);
			// Runnels that drain it, and the churn of a hundred tides.
			const float wet = b.fine ? -9.f * Smooth(0.10f, 0.f, std::fabs(Fbm(x * 0.0022f, y * 0.0034f, 3, 77u) - 0.5f)) + 7.f * (Fbm(x * 0.011f, y * 0.011f, 3, 78u) - 0.5f) : 0.f;
			pos.push_back({x, y, Z(x, y) + wet}); uv.push_back({x / 240.f, y / 240.f});
		}
	}
	b.Sheet(Mat::Earth, pos, uv, cols, rows, {0.f, 0.f, 1.f});
	if (b.fine)
	{
		for (int i = 0; i < 26; ++i) { const float x = r.R(-1500.f, 1500.f), y = (r.P(0.5f) ? 1.f : -1.f) * r.R(360.f, 700.f); Tuft(b, r, {x, y, Z(x, y) - 2.f}, r.R(18.f, 36.f), r.R(38.f, 92.f), 2); }
		for (int i = 0; i < 22; ++i) { const float x = r.R(-1500.f, 1500.f), y = r.R(-680.f, 680.f), s = r.R(4.f, 13.f); b.Boulder(Mat::StoneDark, {x, y, Z(x, y)}, {s * 1.5f, s, s * 0.6f}, static_cast<uint32_t>(i) + 5u, 10, 6); }
		b.Limb(Mat::DeadBark, {{{-420.f, 380.f, -8.f}, 13.f}, {{-250.f, 440.f, 16.f}, 11.f}, {{-60.f, 470.f, 34.f}, 7.f}, {{60.f, 470.f, 66.f}, 3.f}}, 10);
	}
	std::vector<Vec3> ring;
	for (int i = 0; i < 12; ++i) { const float a = 30.f * static_cast<float>(i), c = std::cos(a * kDeg), s = std::sin(a * kDeg); const auto P = [](float v) { return (v < 0.f ? -1.f : 1.f) * std::pow(std::fabs(v), 0.66f); }; ring.push_back({P(c) * 1380.f, P(s) * 640.f, -4.f}); ring.push_back({P(c) * 1840.f, P(s) * 850.f, -118.f}); }
	b.SolidHull(ring, ST_Mud);
}

/**
 * A way up a face of loose stone: three legs of 22 m along Y, each 6 m higher, 18 m in all. The foot is at the origin side
 * (-X), the head at +X. Stand it against a slope or a cliff.
 */
void ScreePiece(B& b)
{
	Rng r(54u);
	constexpr float kLong = 1100.f, kWide = 230.f, kStep = 560.f, kRise = 600.f;
	for (int leg = 0; leg < 3; ++leg)
	{
		const float x = -kStep + kStep * static_cast<float>(leg), s = leg % 2 ? -1.f : 1.f, z0 = kRise * static_cast<float>(leg), z1 = z0 + kRise, base = -260.f;
		// The slope itself, then a level turn at its upper end.
		b.SolidHull({{x - kWide, -s * kLong, z0}, {x + kWide, -s * kLong, z0}, {x - kWide, s * kLong, z1}, {x + kWide, s * kLong, z1}, {x - kWide - 60.f, -s * kLong, base}, {x + kWide, -s * kLong, base}, {x - kWide - 60.f, s * kLong, base}, {x + kWide, s * kLong, base}}, ST_Scree);
		const float reach = leg < 2 ? kStep : 0.f;
		b.SolidHull({{x - kWide, s * kLong, z1}, {x + kWide + reach, s * kLong, z1}, {x - kWide, s * (kLong + 420.f), z1}, {x + kWide + reach, s * (kLong + 420.f), z1}, {x - kWide - 60.f, s * kLong, base}, {x + kWide + reach, s * kLong, base}, {x - kWide - 60.f, s * (kLong + 480.f), base}, {x + kWide + reach, s * (kLong + 480.f), base}}, ST_Scree);
		const auto Ground = [&](float q) { return q <= 1.f ? Lerp(z0, z1, Clamp01(q)) : z1; };
		// Skin: the tread, and the loose face below its outer edge.
		const int cols = b.fine ? 96 : 8, rows = b.fine ? 44 : 6;
		std::vector<Vec3> pos;
		std::vector<Vec2> uv;
		for (int j = 0; j < rows; ++j)
		{
			for (int i = 0; i < cols; ++i)
			{
				const float q = (2.f * kLong + 440.f) * static_cast<float>(i) / static_cast<float>(cols - 1) / (2.f * kLong), t = static_cast<float>(j) / static_cast<float>(rows - 1), y = s * (-kLong + q * 2.f * kLong), top = Ground(q);
				const bool tread = t < 0.42f;
				// The tread is trodden rubble. Its outer edge has crumbled, and below it the rock stands in ribs with chutes of loose stone between.
				const float across = tread ? t / 0.42f : 1.f, fall = tread ? 0.f : (t - 0.42f) / 0.58f, z = Lerp(top, base, std::pow(fall, 0.9f)), own = static_cast<float>(leg) * 7.f;
				const float fine = b.fine ? Fbm(y * 0.012f, t * 14.f + own, 4, 33u) - 0.5f : 0.f, rib = b.fine ? Fbm(y * 0.0042f, z * 0.0016f + own, 3, 58u) - 0.5f : 0.f, crumb = b.fine ? Smooth(0.72f, 1.f, across) * (1.f - Smooth(0.f, 0.12f, fall)) : 0.f;
				const Vec3 p = tread ? Vec3(x + kWide - across * 2.f * kWide, y, top + fine * 15.f - crumb * (5.f + 26.f * Clamp01(rib * 2.f + 0.5f)))
					: Vec3(x - kWide - 90.f * fall + Smooth(0.f, 0.1f, fall) * (rib * 150.f + fine * 50.f - 40.f), y, z - crumb * (5.f + 26.f * Clamp01(rib * 2.f + 0.5f)));
				pos.push_back(p); uv.push_back({y / 300.f, t * 3.f});
			}
		}
		b.Sheet(Mat::Rock, pos, uv, cols, rows, Norm({-1.f, 0.f, 1.2f}), true);
		const int stones = b.fine ? 420 : 14;
		for (int i = 0; i < stones; ++i)
		{
			const float q = r.R(-0.02f, 1.18f), size = r.P(0.08f) ? r.R(16.f, 30.f) : r.R(4.f, 13.f), y = s * (-kLong + q * 2.f * kLong);
			const bool rim = r.P(0.4f);
			b.Boulder(r.P(0.3f) ? Mat::StoneDark : Mat::Rock, {x + (rim ? -kWide + r.R(-60.f, 26.f) : r.R(-kWide, kWide)), y, Ground(q) + (rim ? r.R(-20.f, 4.f) : 0.f)}, {size * r.R(1.f, 1.7f), size, size * (rim ? 0.8f : 0.4f)}, static_cast<uint32_t>(i) + 300u * static_cast<uint32_t>(leg), b.fine ? 8 : 6, b.fine ? 6 : 4);
		}
		// Cairns with a painted slat at each turn say where the way goes.
		const Vec3 c(x - kWide + 40.f, s * (kLong + 330.f), z1);
		for (int k = 0; k < 5; ++k) { b.Boulder(Mat::Stone, c + Vec3(r.R(-3.f, 3.f), r.R(-3.f, 3.f), 12.f + 19.f * static_cast<float>(k)), {34.f - 5.f * static_cast<float>(k), 30.f - 4.5f * static_cast<float>(k), 12.f}, static_cast<uint32_t>(k) + 91u, b.fine ? 14 : 8, b.fine ? 8 : 5); }
		b.Tube(Mat::WoodDark, c, c + Vec3(0.f, 0.f, 190.f), 3.4f, 2.8f, 7, false);
		b.Box(Mat::ClothRed, c + Vec3(0.f, s * -18.f, 172.f), {0.8f, 17.f, 9.f}, {}, false);
	}
}

/** A bent stake with rags and a small lantern, driven into the edge of a shoal. */
void WithyOf(B& b, bool lit)
{
	Rng r(12u);
	b.Limb(Mat::DeadBark, {{{0.f, 0.f, -260.f}, 7.f}, {{4.f, 2.f, 40.f}, 6.f}, {{-3.f, 7.f, 190.f}, 5.f}, {{8.f, 14.f, 318.f}, 3.6f}}, b.fine ? 9 : 5);
	b.Tube(Mat::DeadBark, {4.f, 12.f, 286.f}, {52.f, 16.f, 300.f}, 2.4f, 1.8f, 6, false);
	b.Tube(Mat::Rope, {50.f, 16.f, 299.f}, {50.f, 16.f, 280.f}, 0.8f, 0.8f, 5, false);
	b.Tube(Mat::WoodDark, {50.f, 16.f, 280.f}, {50.f, 16.f, 276.f}, 9.f, 9.f, 8, false);
	b.Tube(lit ? Mat::LanternGlow : Mat::PaperDim, {50.f, 16.f, 276.f}, {50.f, 16.f, 252.f}, 7.f, 7.f, 10, false);
	b.Tube(Mat::WoodDark, {50.f, 16.f, 252.f}, {50.f, 16.f, 248.f}, 8.f, 8.f, 8, false);
	if (lit) { b.glows.push_back({{50.f, 16.f, 264.f}, 620.f, false}); }
	for (int i = 0; i < 3; ++i)
	{
		const float z = 238.f - 26.f * static_cast<float>(i), a = 70.f * static_cast<float>(i) - 50.f;
		const Vec3 d = YawDir(a), root(1.f, 8.f, z);
		std::vector<Vec3> line;
		for (int k = 0; k < 6; ++k) { const float t = static_cast<float>(k) / 5.f; line.push_back(root + d * (44.f * t) + Vec3(0.f, 0.f, -20.f * t * t + 3.f * std::sin(t * 7.f + static_cast<float>(i)))); }
		b.Cloth(i == 1 ? Mat::ClothCream : Mat::ClothRed, line, {0.f, 0.f, 1.f}, 11.f);
	}
	b.SolidBox({0.f, 4.f, 60.f}, {7.f, 7.f, 260.f});
}
void WithyPiece(B& b) { WithyOf(b, false); }
void WithyLitPiece(B& b) { WithyOf(b, true); }

/** The harbor beacon: a drum of sea-worn stone on its own rock, with a stair outside and an iron basket on top. */
void BeaconOf(B& b, bool lit)
{
	Rng r(83u);
	constexpr float kTop = 560.f, kFoot = 330.f, kHead = 270.f;
	// Courses of blocks, each turned against the one below.
	const int rings = 11;
	for (int k = 0; k < rings; ++k)
	{
		const float t = static_cast<float>(k) / static_cast<float>(rings), z0 = -60.f + (kTop + 60.f) * t, z1 = -60.f + (kTop + 60.f) * static_cast<float>(k + 1) / static_cast<float>(rings), rad = Lerp(kFoot, kHead, t);
		if (!b.fine) { b.Tube(k % 3 ? Mat::Stone : Mat::StoneMoss, {0.f, 0.f, z0}, {0.f, 0.f, z1}, rad, rad - 4.f, 12, false, k == rings - 1); continue; }
		const int n = 13;
		for (int i = 0; i < n; ++i)
		{
			const float a = 360.f * (static_cast<float>(i) + (k % 2 ? 0.5f : 0.f)) / static_cast<float>(n);
			const float w = kPi * rad / static_cast<float>(n);
			b.Bevel(k < 3 ? Mat::StoneMoss : r.P(0.25f) ? Mat::StoneDark : Mat::Stone, YawDir(a) * (rad - 34.f + r.R(-3.f, 3.f)) + Vec3(0.f, 0.f, (z0 + z1) * 0.5f), {38.f, w + 3.f, (z1 - z0) * 0.5f - 0.6f}, {r.R(-0.8f, 0.8f), a + r.R(-0.8f, 0.8f), r.R(-0.8f, 0.8f)}, r.R(3.f, 7.f));
		}
	}
	if (b.fine) { b.Tube(Mat::StoneDark, {0.f, 0.f, kTop - 60.f}, {0.f, 0.f, kTop - 3.f}, kHead - 40.f, kHead - 40.f, 40, false); }
	for (int i = 0; i < 12; ++i)
	{
		// The drum as twelve wedges, so that its top is a floor and its sides are round.
		const Vec3 p = YawDir(30.f * static_cast<float>(i) - 15.f), q = YawDir(30.f * static_cast<float>(i) + 15.f), u(0.f, 0.f, 1.f);
		b.SolidHull({u * -200.f, u * kTop, p * kFoot - u * 200.f, q * kFoot - u * 200.f, p * kHead + u * kTop, q * kHead + u * kTop}, ST_Rough);
	}
	// The stair winds once round the drum from the front (+X) to the top.
	const int steps = 24;
	for (int i = 0; i < steps; ++i)
	{
		const float a = -10.f + 250.f * static_cast<float>(i) / static_cast<float>(steps), z = kTop * static_cast<float>(i + 1) / static_cast<float>(steps), rad = Lerp(kFoot, kHead, z / kTop) + 62.f;
		const Vec3 c = YawDir(a) * rad + Vec3(0.f, 0.f, z * 0.5f - 40.f);
		if (b.fine) { b.Bevel(r.P(0.3f) ? Mat::StoneMoss : Mat::Stone, YawDir(a) * rad + Vec3(0.f, 0.f, z - 13.f), {82.f, 42.f, 13.f}, {0.f, a, 0.f}, 3.f); b.Bevel(Mat::StoneDark, YawDir(a) * (rad - 24.f) + Vec3(0.f, 0.f, z * 0.5f - 34.f), {52.f, 40.f, z * 0.5f + 8.f}, {0.f, a, 0.f}, 3.f); }
		else { b.Box(Mat::Stone, c, {82.f, 44.f, z * 0.5f + 40.f}, {0.f, a, 0.f}, false); }
		b.SolidBox(c, {84.f, 46.f, z * 0.5f + 40.f}, {0.f, a, 0.f});
	}
	// The basket on three legs, coal in it, and a hood that keeps rain off the fire.
	for (int i = 0; i < 3; ++i) { const Vec3 d = YawDir(120.f * static_cast<float>(i) + 40.f); b.Tube(Mat::Steel, d * 92.f + Vec3(0.f, 0.f, kTop - 4.f), d * 46.f + Vec3(0.f, 0.f, kTop + 112.f), 5.f, 5.f, 8, false); b.Tube(Mat::Steel, d * 70.f + Vec3(0.f, 0.f, kTop + 176.f), d * 66.f + Vec3(0.f, 0.f, kTop + 330.f), 4.f, 4.f, 8, false); }
	b.Lathe(Mat::Bronze, {0.f, 0.f, kTop + 100.f}, {{20.f, 0.f}, {46.f, 10.f}, {64.f, 34.f}, {74.f, 70.f}, {78.f, 74.f}, {70.f, 72.f}, {58.f, 38.f}, {0.1f, 24.f}}, b.fine ? 32 : 12);
	for (int i = 0; i < (b.fine ? 22 : 7); ++i) { const float s = r.R(9.f, 17.f); b.Boulder(Mat::Ink, YawDir(r.R(0.f, 360.f)) * r.R(0.f, 48.f) + Vec3(0.f, 0.f, kTop + 158.f + r.R(-4.f, 12.f)), {s, s * 0.9f, s * 0.8f}, static_cast<uint32_t>(i) + 3u, 9, 6); }
	b.Lathe(Mat::Bronze, {0.f, 0.f, kTop + 324.f}, {{104.f, 0.f}, {98.f, 14.f}, {60.f, 44.f}, {24.f, 70.f}, {9.f, 78.f}, {8.f, 104.f}, {0.1f, 116.f}}, b.fine ? 36 : 12);
	b.SolidBox({0.f, 0.f, kTop + 90.f}, {60.f, 60.f, 90.f});
	// Nets and a coil left by whoever kept it.
	b.Tube(Mat::Rope, {-150.f, -90.f, kTop + 4.f}, {-150.f, -90.f, kTop + 30.f}, 34.f, 30.f, b.fine ? 24 : 8, false);
	if (!lit) { return; }
	for (int i = 0; i < 9; ++i)
	{
		const float a = 40.f * static_cast<float>(i), h = r.R(70.f, 150.f);
		const Vec3 u = YawDir(a) * r.R(20.f, 34.f), v(r.R(-12.f, 12.f), r.R(-12.f, 12.f), h * 0.5f);
		Card(b, Mat::Flame, YawDir(a * 1.7f) * r.R(0.f, 30.f) + Vec3(0.f, 0.f, kTop + 160.f + h * 0.5f), u, v, {0.f, 0.f, 1.f});
	}
	b.Ball(Mat::LanternGlow, {0.f, 0.f, kTop + 176.f}, {40.f, 40.f, 24.f}, 12, 7);
	b.glows.push_back({{0.f, 0.f, kTop + 230.f}, 2600.f, false});
}
void BeaconPiece(B& b) { BeaconOf(b, false); }
void BeaconLitPiece(B& b) { BeaconOf(b, true); }

/** A flat rock in the water that a beacon can stand on, 26 m across. The origin is its level top. */
void SkerryPiece(B& b)
{
	Rng r(4u);
	// The skin follows the solid: level, then a long apron that a shoal can run up to, then the drop.
	const int cols = b.fine ? 97 : 17, rows = b.fine ? 34 : 7;
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	for (int j = 0; j < rows; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const float a = 360.f * static_cast<float>(i) / static_cast<float>(cols - 1), out = 1700.f * std::sqrt(static_cast<float>(j) / static_cast<float>(rows - 1));
			const float z = out < 960.f ? 0.f : out < 1560.f ? -195.f * (out - 960.f) / 600.f : -195.f - 285.f * (out - 1560.f) / 80.f;
			const Vec3 d = YawDir(a) * out;
			// Ledges and cracks, stronger away from the middle.
			const float rough = b.fine ? (Fbm(d.x * 0.0042f, d.y * 0.0042f, 4, 219u) - 0.5f) * Lerp(9.f, 74.f, Smooth(500.f, 1250.f, out)) : 0.f;
			pos.push_back(d + Vec3(0.f, 0.f, z + rough)); uv.push_back({d.x / 300.f, d.y / 300.f});
		}
	}
	b.Sheet(Mat::Rock, pos, uv, cols, rows, {0.f, 0.f, 1.f});
	for (int i = 0; i < 9; ++i) { const float a = 40.f * static_cast<float>(i) + r.R(-12.f, 12.f), s = r.R(90.f, 210.f); b.Boulder(r.P(0.5f) ? Mat::StoneMoss : Mat::Rock, YawDir(a) * r.R(1050.f, 1420.f) + Vec3(0.f, 0.f, -150.f), {s * 1.3f, s, s * 0.7f}, static_cast<uint32_t>(i) + 40u, b.fine ? 22 : 9, b.fine ? 14 : 6); }
	// A level top of slabs, with a ramp to the water on the side of every shoal that reaches it.
	std::vector<Vec3> top;
	for (int i = 0; i < 12; ++i) { const Vec3 d = YawDir(30.f * static_cast<float>(i)); top.push_back(d * 960.f); top.push_back(d * 1560.f - Vec3(0.f, 0.f, 195.f)); top.push_back(d * 1640.f - Vec3(0.f, 0.f, 480.f)); }
	b.SolidHull(top, ST_Rough);
	if (b.fine) { for (int i = 0; i < 44; ++i) { const Vec3 at = YawDir(r.R(0.f, 360.f)) * (900.f * std::sqrt(r.F())); b.Bevel(r.P(0.4f) ? Mat::StoneMoss : Mat::Rock, at - Vec3(0.f, 0.f, 6.f), {r.R(60.f, 130.f), r.R(50.f, 96.f), 9.f}, {r.R(-1.f, 1.f), r.R(0.f, 180.f), r.R(-1.f, 1.f)}, 4.f); } for (int i = 0; i < 18; ++i) { Tuft(b, r, YawDir(r.R(0.f, 360.f)) * r.R(420.f, 930.f), r.R(14.f, 30.f), r.R(20.f, 48.f), 2); } }
}

/** The poachers' snare: a bent ash held down by three ropes, pegged round a trampled ring. Cut, the tree stands up and the ropes lie slack. */
void SnareOf(B& b, bool cut)
{
	Rng r(66u);
	// The ash, bent over like a rod.
	const Vec3 foot(-330.f, 0.f, -40.f);
	std::vector<B::Knot> bow;
	for (int i = 0; i <= 10; ++i)
	{
		const float t = static_cast<float>(i) / 10.f, bend = cut ? 0.16f : 1.f;
		bow.push_back({foot + Vec3(330.f * bend * std::pow(t, 1.9f), 12.f * std::sin(t * 4.f), Lerp(620.f, 392.f, bend) * std::sin(t * (cut ? 1.45f : 1.9f)) / std::sin(cut ? 1.45f : 1.57f)), Lerp(19.f, 4.f, t)});
	}
	b.Limb(Mat::Bark, bow, b.fine ? 14 : 7);
	for (int i = 5; i <= 10; ++i) { for (int k = 0; k < (b.fine ? 4 : 1); ++k) { const Vec3 at = bow[static_cast<size_t>(i)].p; Bough(b, r, at, Norm({r.R(-1.f, 1.f), r.R(-1.f, 1.f), r.R(0.1f, 1.f)}), r.R(50.f, 110.f), 3.f, b.fine ? 1 : 0); if (b.fine) { const Vec3 u = Norm(Vec3(r.R(-1.f, 1.f), r.R(-1.f, 1.f), r.R(-0.3f, 0.3f))) * r.R(26.f, 44.f); Card(b, Mat::Maple, at + u, u, Norm(Cross(u, Vec3(0.3f, 0.f, 1.f))) * Len(u), {0.f, 0.f, 1.f}); } } }
	b.SolidBox(foot + Vec3(0.f, 0.f, 120.f), {17.f, 17.f, 160.f}, {}, ST_Rough);
	const Vec3 tip = bow.back().p, neck(40.f, 0.f, 150.f);
	for (int i = 0; i < 3; ++i)
	{
		// Three pegs, three ropes to the ring round its neck.
		const Vec3 peg = YawDir(120.f * static_cast<float>(i) + 20.f) * 330.f;
		b.Tube(Mat::WoodDark, peg - Vec3(0.f, 0.f, 40.f), peg + Norm(Flat(peg)) * 18.f + Vec3(0.f, 0.f, 46.f), 8.f, 6.5f, 8, false);
		b.SolidBox(peg + Vec3(0.f, 0.f, 18.f), {9.f, 9.f, 30.f});
		std::vector<B::Knot> rope;
		for (int k = 0; k <= 10; ++k)
		{
			const float t = static_cast<float>(k) / 10.f;
			const Vec3 slack = peg + Norm(Flat(-peg)) * (190.f * t) + YawRight(DirYaw(peg)) * (46.f * std::sin(t * 7.f)) + Vec3(0.f, 0.f, 36.f * (1.f - t) * (1.f - t) + 2.4f);
			rope.push_back({cut ? slack : Mix(peg + Vec3(0.f, 0.f, 38.f), neck, t) - Vec3(0.f, 0.f, 26.f * std::sin(t * kPi)), 2.2f});
		}
		b.Limb(Mat::Rope, rope, b.fine ? 8 : 5);
	}
	if (cut) { b.Tube(Mat::Rope, tip, tip - Vec3(-6.f, 4.f, 120.f), 2.f, 2.f, 6, false); }
	else { b.Limb(Mat::Rope, {{tip, 2.2f}, {Mix(tip, neck, 0.5f) + Vec3(4.f, 0.f, 0.f), 2.2f}, {neck, 2.2f}}, 7); }
	// Ground that has been fought over.
	if (b.fine) { for (int i = 0; i < 60; ++i) { const float s = r.R(3.f, 12.f); b.Boulder(Mat::Earth, YawDir(r.R(0.f, 360.f)) * r.R(60.f, 290.f), {s * 1.8f, s * 1.3f, s * 0.5f}, static_cast<uint32_t>(i) + 9u, 8, 5); } }
}
void SnarePiece(B& b) { SnareOf(b, false); }
void SnareCutPiece(B& b) { SnareOf(b, true); }

/** A low rail of stones and a slat that points along a trail. Turn the slat (+X) the way that it goes. */
void TrailMarkPiece(B& b)
{
	Rng r(29u);
	for (int k = 0; k < 6; ++k) { b.Boulder(k % 2 ? Mat::StoneMoss : Mat::Stone, {r.R(-4.f, 4.f), r.R(-4.f, 4.f), 12.f + 20.f * static_cast<float>(k)}, {42.f - 5.f * static_cast<float>(k), 37.f - 4.6f * static_cast<float>(k), 13.f}, static_cast<uint32_t>(k) + 17u, b.fine ? 18 : 8, b.fine ? 11 : 5); }
	b.Tube(Mat::WoodDark, {0.f, 0.f, -10.f}, {0.f, 0.f, 218.f}, 5.f, 4.f, b.fine ? 9 : 6, false);
	b.Bevel(Mat::WoodRed, {34.f, 0.f, 188.f}, {52.f, 2.6f, 11.f}, {4.f, 0.f, 0.f}, 1.2f);
	// Antlers, cast and tied on: the sign for a stag's way.
	for (const float s : {-1.f, 1.f})
	{
		b.Limb(Mat::Ivory, {{{0.f, s * 4.f, 206.f}, 2.6f}, {{-8.f, s * 24.f, 232.f}, 2.3f}, {{-4.f, s * 36.f, 268.f}, 1.8f}, {{6.f, s * 34.f, 296.f}, 0.7f}}, 7);
		b.Limb(Mat::Ivory, {{{-7.f, s * 22.f, 228.f}, 1.9f}, {{12.f, s * 30.f, 244.f}, 1.5f}, {{24.f, s * 30.f, 262.f}, 0.6f}}, 6);
		b.Limb(Mat::Ivory, {{{-5.f, s * 34.f, 262.f}, 1.7f}, {{-20.f, s * 48.f, 280.f}, 1.2f}, {{-24.f, s * 54.f, 298.f}, 0.5f}}, 6);
	}
	b.SolidBox({0.f, 0.f, 60.f}, {34.f, 30.f, 62.f});
}
} // namespace ab
