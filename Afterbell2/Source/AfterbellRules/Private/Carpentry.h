#pragma once
// Joints, thatch, canvas and dry stone: what the kit of the second shore is put together from.
#include "Sculpt.h"

namespace ab
{
namespace craft
{
constexpr float kFoot = 420.f;       // how far foundations reach below the floor, as on the first shore

/** A round pole. Bamboo shows its knots in the detailed model. */
inline void Pole(Builder& b, Mat m, const Vec3& p, const Vec3& q, float r, bool solid = false, uint32_t tags = 0)
{
	b.Tube(m, p, q, r, r * 0.92f, b.fine ? 10 : 6, solid, true, tags);
	if (!b.fine || m != Mat::Rope || r < 2.5f) { return; }
	const float l = Dist(p, q);
	const Vec3 d = Norm(q - p);
	for (float t = 34.f; t < l; t += 46.f) { const Vec3 c = Mix(p, q, t / l); b.Tube(m, c - d * 1.1f, c + d * 1.1f, r * 1.14f, r * 1.14f, 10, false); }
}
/** A squared timber between two points. */
inline void Timber(Builder& b, const Vec3& p, const Vec3& q, float half, Mat m = Mat::WoodDark, bool solid = false, uint32_t tags = 0)
{
	const Vec3 up = std::fabs(Norm(q - p).z) > 0.9f ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 0.f, 1.f);
	b.Sweep(m, {{p}, {q}}, {{-half, -half}, {half, -half}, {half, half}, {-half, half}}, up);
	if (!solid) { return; }
	const Vec3 d = Norm(q - p), u = Norm(Cross(d, up)) * half, v = Norm(Cross(u, d)) * half;
	b.SolidHull({p + u + v, p + u - v, p - u + v, p - u - v, q + u + v, q + u - v, q - u + v, q - u - v}, tags);
}
/** Rope wound round a joint. */
inline void Lash(Builder& b, const Vec3& at, const Vec3& axis, float r) { if (b.fine) { for (int i = -2; i <= 2; ++i) { const Vec3 c = at + axis * (static_cast<float>(i) * 2.6f); b.Tube(Mat::Rope, c - axis * 1.2f, c + axis * 1.2f, r + 1.f, r + 1.f, 9, false); } } }
/** A rope that hangs between two points. */
inline void Slack(Builder& b, const Vec3& p, const Vec3& q, float sag, float r, Mat m = Mat::Rope)
{
	std::vector<Builder::Knot> line;
	const int n = b.fine ? 14 : 5;
	for (int i = 0; i <= n; ++i) { const float t = static_cast<float>(i) / static_cast<float>(n); line.push_back({Mix(p, q, t) - Vec3(0.f, 0.f, sag * 4.f * t * (1.f - t)), r}); }
	b.Limb(m, line, b.fine ? 7 : 3);
}

/** One slope of thatch: courses of straw that overlap, thick at the eave, ragged where the knife missed. */
inline void Straw(Builder& b, const Vec3& eave0, const Vec3& eave1, const Vec3& top1, const Vec3& top0, const Vec3& out, uint32_t seed)
{
	const Vec3 up = Norm((top0 + top1) * 0.5f - (eave0 + eave1) * 0.5f), nrm = Norm(out);
	if (!b.fine)
	{
		b.Quad(Mat::Rope, eave0, eave1, top1, top0, nrm);
		b.Quad(Mat::Rope, eave0, eave1, eave1 - nrm * 26.f, eave0 - nrm * 26.f, -up);
		return;
	}
	const float high = Dist((eave0 + eave1) * 0.5f, (top0 + top1) * 0.5f), wide = Dist(eave0, eave1);
	const int courses = std::clamp(static_cast<int>(high / 62.f), 3, 8), cols = std::clamp(static_cast<int>(wide / 11.f), 8, 96), rows = 5;
	for (int c = 0; c < courses; ++c)
	{
		const float v0 = static_cast<float>(c) / static_cast<float>(courses), v1 = std::min(1.f, static_cast<float>(c + 1) / static_cast<float>(courses) + 0.05f);
		std::vector<Vec3> pos;
		std::vector<Vec2> uv;
		for (int j = 0; j < rows; ++j)
		{
			for (int i = 0; i < cols; ++i)
			{
				const float u = static_cast<float>(i) / static_cast<float>(cols - 1), k = static_cast<float>(j) / static_cast<float>(rows - 1);
				// The lower edge of a course stands off the one below it and ends unevenly.
				const float cut = j == 0 ? (Hash2(i, c, seed) - 0.5f) * 15.f : 0.f, v = Lerp(v0, v1, k);
				const Vec3 on = Mix(Mix(eave0, eave1, u), Mix(top0, top1, u), v);
				const float lump = 7.f * (Fbm(u * wide * 0.012f + 9.f * static_cast<float>(c), v * high * 0.010f, 3, seed + 7u) - 0.45f) + 2.2f * (Hash2(i * 3 + j, c * 5, seed + 3u) - 0.5f);
				pos.push_back(on + nrm * (15.f * std::pow(1.f - k, 1.5f) + lump) + up * cut);
				uv.push_back({u * wide / 34.f, v * high / 34.f});
			}
		}
		b.Sheet(Mat::Rope, pos, uv, cols, rows, nrm);
		// The cut face under each course.
		std::vector<Vec3> under;
		std::vector<Vec2> uw;
		for (int j = 0; j < 2; ++j) { for (int i = 0; i < cols; ++i) { under.push_back(pos[static_cast<size_t>(i)] - nrm * (j ? (c ? 15.f : 30.f) : 0.f)); uw.push_back({static_cast<float>(i) * 0.4f, static_cast<float>(j) * 0.5f}); } }
		b.Sheet(Mat::Rope, under, uw, cols, 2, -up);
	}
}
/** A thatched hip roof with a bound ridge. `ridge` is half its length along Y. */
inline void Thatch(Builder& b, const Vec3& eave, float hx, float hy, float rise, float ridge, uint32_t seed)
{
	const Vec3 r0 = eave + Vec3(0.f, -ridge, rise), r1 = eave + Vec3(0.f, ridge, rise);
	for (const float s : {-1.f, 1.f})
	{
		const Vec3 a = eave + Vec3(s * hx, -hy, 0.f), c = eave + Vec3(s * hx, hy, 0.f), e = eave + Vec3(-hx, s * hy, 0.f), f = eave + Vec3(hx, s * hy, 0.f), top = eave + Vec3(0.f, s * ridge, rise);
		Straw(b, a, c, r1, r0, Norm({s * rise, 0.f, hx}), seed + (s > 0.f ? 1u : 2u));
		Straw(b, e, f, top, top, Norm({0.f, s * rise, hy - ridge}), seed + (s > 0.f ? 3u : 4u));
	}
	b.Quad(Mat::WoodDark, eave + Vec3(-hx, -hy, -20.f), eave + Vec3(hx, -hy, -20.f), eave + Vec3(hx, hy, -20.f), eave + Vec3(-hx, hy, -20.f), {0.f, 0.f, -1.f});
	b.Tube(Mat::Rope, r0 + Vec3(0.f, -16.f, 4.f), r1 + Vec3(0.f, 16.f, 4.f), 17.f, 17.f, b.fine ? 14 : 6, false);
	const int pins = std::max(2, static_cast<int>(ridge / 60.f));
	for (int i = 0; i <= pins; ++i)
	{
		const float y = Lerp(-ridge, ridge, static_cast<float>(i) / static_cast<float>(pins));
		for (const float s : {-1.f, 1.f}) { b.Tube(Mat::WoodDark, eave + Vec3(s * 52.f, y, rise - 34.f), eave + Vec3(-s * 24.f, y + 6.f, rise + 48.f), 3.4f, 2.8f, 6, false); }
	}
	b.SolidHull({eave + Vec3(-hx, -hy, -24.f), eave + Vec3(hx, -hy, -24.f), eave + Vec3(hx, hy, -24.f), eave + Vec3(-hx, hy, -24.f), eave + Vec3(-hx, -hy, 6.f), eave + Vec3(hx, -hy, 6.f), eave + Vec3(hx, hy, 6.f), eave + Vec3(-hx, hy, 6.f), r0 + Vec3(0.f, 0.f, 14.f), r1 + Vec3(0.f, 0.f, 14.f)}, ST_Rough);
}

/** Cloth held at four corners, p[0] to p[1] along one edge and p[2] to p[3] along the other. It sags in the middle and pulls into folds at the ropes. */
inline void Canvas(Builder& b, Mat m, const Vec3 (&p)[4], float sag, uint32_t seed, Mat stripe = Mat::Count)
{
	const int n = b.fine ? 25 : 5;
	const float wide = Dist(p[0], p[1]), deep = Dist(p[0], p[2]);
	const Vec3 face = Norm(Cross(p[1] - p[0], p[2] - p[0])), up = face.z < 0.f ? -face : face;
	std::vector<Vec3> pos;
	std::vector<Vec2> uv;
	for (int j = 0; j < n; ++j)
	{
		for (int i = 0; i < n; ++i)
		{
			const float u = static_cast<float>(i) / static_cast<float>(n - 1), v = static_cast<float>(j) / static_cast<float>(n - 1);
			const float cu = 4.f * u * (1.f - u), cv = 4.f * v * (1.f - v), belly = sag * (0.35f * (cu + cv) + 0.65f * cu * cv);
			// The free edges draw inwards between the corners.
			Vec3 on = Mix(Mix(p[0], p[1], u), Mix(p[2], p[3], u), v);
			on += (p[2] - p[0]) * ((0.5f - v) * 0.10f * cu) + (p[1] - p[0]) * ((0.5f - u) * 0.10f * cv);
			const float fold = b.fine ? 3.2f * std::sin(17.f * u + 5.f * v + static_cast<float>(seed)) * std::sin(11.f * v + 3.f) * (1.f - 0.6f * cu * cv) : 0.f;
			pos.push_back(on - Vec3(0.f, 0.f, belly) + up * fold);
			uv.push_back({u * wide / 40.f, v * deep / 40.f});
		}
	}
	if (stripe == Mat::Count) { b.Sheet(m, pos, uv, n, n, up, true); return; }
	// Broad stripes, sewn from bolts of two colours.
	const int bands = 6, each = b.fine ? 4 : 1;
	for (int k = 0; k < bands && (k + 1) * each < n + (b.fine ? 0 : 2); ++k)
	{
		std::vector<Vec3> q;
		std::vector<Vec2> t;
		const int from = b.fine ? k * each : k * (n - 1) / bands, to = b.fine ? from + each : (k + 1) * (n - 1) / bands;
		if (to <= from) { continue; }
		for (int j = 0; j < n; ++j) { for (int i = from; i <= to; ++i) { const size_t s = static_cast<size_t>(j * n + i); q.push_back(pos[s]); t.push_back(uv[s]); } }
		b.Sheet(k % 2 ? stripe : m, q, t, to - from + 1, n, up, true);
	}
}

/** Courses of hewn stone between two heights, along `along` from `from`. The plain model gets one box from its caller. */
inline void Laid(Builder& b, Rng& r, Mat m, const Vec3& from, const Vec3& along, const Vec3& out, float length, float z0, float z1, float deep, float high = 34.f)
{
	for (float z = z0; z < z1 - 1.f;)
	{
		const float h = std::min(high * r.R(0.8f, 1.2f), z1 - z);
		for (float x = -r.R(0.f, 40.f); x < length;)
		{
			const float w = r.R(38.f, 104.f), a = std::max(x, 0.f), e = std::min(x + w, length);
			x += w;
			if (e - a < 8.f) { continue; }
			const Vec3 half = along * ((e - a) * 0.5f - 0.5f) + out * deep + Vec3(0.f, 0.f, h * 0.5f - 0.4f);
			b.Bevel(m, from + along * ((a + e) * 0.5f) + out * r.R(-3.f, 4.f) + Vec3(0.f, 0.f, z + h * 0.5f), {std::fabs(half.x), std::fabs(half.y), half.z}, {r.R(-0.6f, 0.6f), r.R(-0.8f, 0.8f), r.R(-0.6f, 0.6f)}, r.R(2.f, 5.f));
		}
		z += h;
	}
}
/** A body of rock round a line: rings of points that turn with it, weathered in the detailed model. `paint` picks a material by height, so beds of colour run through the stone. */
struct Core { Vec3 p; float rx = 100.f, ry = 100.f; };
template <class Paint>
inline void Crag(Builder& b, const std::vector<Core>& line, const Vec3& side, float rough, uint32_t seed, Paint paint, float cell = 60.f)
{
	std::vector<Core> run;
	float girth = 0.f;
	for (size_t i = 0; i + 1 < line.size(); ++i)
	{
		const float l = Dist(line[i].p, line[i + 1].p);
		const int n = b.fine ? std::max(2, static_cast<int>(l / cell)) : std::max(1, static_cast<int>(l / 520.f));
		const Core &c0 = line[i ? i - 1 : 0], &c1 = line[i], &c2 = line[i + 1], &c3 = line[std::min(i + 2, line.size() - 1)];
		for (int k = 0; k < n; ++k)
		{
			// The line bends smoothly through its points.
			const float t = static_cast<float>(k) / static_cast<float>(n), t2 = t * t, t3 = t2 * t, w0 = 0.5f * (2.f * t2 - t - t3), w1 = 0.5f * (2.f - 5.f * t2 + 3.f * t3), w2 = 0.5f * (t + 4.f * t2 - 3.f * t3), w3 = 0.5f * (t3 - t2);
			run.push_back({c0.p * w0 + c1.p * w1 + c2.p * w2 + c3.p * w3, Lerp(c1.rx, c2.rx, t), Lerp(c1.ry, c2.ry, t)});
		}
		girth = std::max(girth, 3.1f * (line[i].rx + line[i].ry));
	}
	run.push_back(line.back());
	const int cols = b.fine ? std::clamp(static_cast<int>(girth / cell), 24, 72) : 10, rows = static_cast<int>(run.size());
	std::vector<Vec3> pos;
	for (int j = 0; j < rows; ++j)
	{
		const Core& c = run[static_cast<size_t>(j)];
		const Vec3 t = Norm(run[static_cast<size_t>(std::min(j + 1, rows - 1))].p - run[static_cast<size_t>(std::max(j - 1, 0))].p), v = Norm(Cross(t, side)), u = Norm(Cross(v, t));
		for (int i = 0; i <= cols; ++i)
		{
			const float a = 2.f * kPi * static_cast<float>(i % cols) / static_cast<float>(cols), ca = std::cos(a), sa = std::sin(a);
			// Between a round and a square section: wind and sand leave flat sides.
			const float sq = 1.f / std::pow(std::pow(std::fabs(ca), 3.f) + std::pow(std::fabs(sa), 3.f), 0.333f);
			Vec3 on = c.p + u * (ca * sq * c.rx) + v * (sa * sq * c.ry);
			const Vec3 out = Norm(on - c.p);
			const float high = std::max(120.f, rough * 1.7f), bed = on.z / high + 0.8f * Fbm(on.x * 0.0011f, on.y * 0.0011f, 2, seed), step = bed - std::floor(bed), hard = Hash2(static_cast<int>(std::floor(bed)), 1, seed);
			const float gully = std::fabs(Fbm((on.x - on.y * 0.8f) * 0.0042f, on.z * 0.0006f, 3, seed + 9u) - 0.47f);
			on += out * (rough * (b.fine ? 1.f : 0.5f) * (0.8f * (Fbm((on.x + on.y * 0.7f) * 0.0021f, on.z * 0.0021f, 4, seed + 3u) - 0.47f) + (0.25f + 0.55f * hard) * (Smooth(0.f, 0.14f, step) - Smooth(0.72f, 1.f, step) - 0.5f) - 0.42f * Smooth(0.10f, 0.f, gully)));
			if (b.fine) { on += out * (Weathering(on, std::min(c.rx, c.ry)) * 0.5f); }
			pos.push_back(on);
		}
	}
	// Triangles of one bed share a material and smooth normals.
	const auto P = [&](int i, int j) -> const Vec3& { return pos[static_cast<size_t>(std::clamp(j, 0, rows - 1) * (cols + 1) + i)]; };
	const auto N = [&](int i, int j)
	{
		Vec3 n = Norm(Cross(P((i + 1) % cols, j) - P((i + cols - 1) % cols, j), P(i % cols, j + 1) - P(i % cols, j - 1)), {0.f, 0.f, 1.f});
		if (Dot(n, P(i, j) - run[static_cast<size_t>(j)].p) < 0.f) { n = -n; }
		return n;
	};
	const auto Uv = [](const Vec3& p, const Vec3& n, float tile) { const float ax = std::fabs(n.x), ay = std::fabs(n.y), az = std::fabs(n.z); return az >= ax && az >= ay ? Vec2{p.x / tile, p.y / tile} : ax >= ay ? Vec2{p.y / tile, -p.z / tile} : Vec2{p.x / tile, -p.z / tile}; };
	for (int j = 0; j + 1 < rows; ++j)
	{
		for (int i = 0; i < cols; ++i)
		{
			const Vec3 a = P(i, j), c = P(i + 1, j), d = P(i + 1, j + 1), e = P(i, j + 1), mid = (a + d) * 0.5f;
			const Vec3 along = Norm(run[static_cast<size_t>(j + 1)].p - run[static_cast<size_t>(j)].p), core = (run[static_cast<size_t>(j)].p + run[static_cast<size_t>(j + 1)].p) * 0.5f;
			const Vec3 na = N(i, j), nc = N(i + 1, j), nd = N(i + 1, j + 1), ne = N(i, j + 1), face = Norm(na + nd);
			const Mat m = paint(std::fabs(along.z) > 0.6f ? core : mid);
			const float tile = GetMat(m).tile;
			b.Put(m, {a, c, d}, {na, nc, nd}, {Uv(a, face, tile), Uv(c, face, tile), Uv(d, face, tile)});
			b.Put(m, {a, d, e}, {na, nd, ne}, {Uv(a, face, tile), Uv(d, face, tile), Uv(e, face, tile)});
		}
	}
	for (const int j : {0, rows - 1})
	{
		const Vec3 c = run[static_cast<size_t>(j)].p, o = Norm(c - run[static_cast<size_t>(j ? rows - 2 : 1)].p);
		const Mat m = paint(c);
		const float tile = GetMat(m).tile;
		for (int i = 0; i < cols; ++i) { b.Put(m, {c, P(i, j), P(i + 1, j)}, {o, o, o}, {Uv(c, o, tile), Uv(P(i, j), o, tile), Uv(P(i + 1, j), o, tile)}); }
	}
}
/** The solid that goes with it: one convex block to every pair of rings. */
inline void CragSolid(Builder& b, const std::vector<Core>& line, const Vec3& side, uint32_t tags, float shrink = 0.94f)
{
	for (size_t i = 0; i + 1 < line.size(); ++i)
	{
		std::vector<Vec3> pts;
		for (size_t j = i; j < i + 2; ++j)
		{
			const Vec3 t = Norm(line[std::min(j + 1, line.size() - 1)].p - line[j ? j - 1 : 0].p), v = Norm(Cross(t, side)), u = Norm(Cross(v, t));
			// The foot of an upper length goes on straight down inside the head of the lower one. Without that upright edge the
			// slope above and the cap below meet in a blade that stops a climber's head a metre out from the rock.
			const size_t other = j == i ? i + 1 : i;
			const bool foot = j > 0 && j + 1 < line.size() && line[j].p.z < line[other].p.z;
			for (int k = 0; k < 8; ++k)
			{
				const float a = (22.5f + 45.f * static_cast<float>(k)) * kDeg, in = foot ? 6.f : 0.f;
				pts.push_back(line[j].p + u * (std::cos(a) * (line[j].rx * 1.06f * shrink - in)) + v * (std::sin(a) * (line[j].ry * 1.06f * shrink - in)));
				if (foot) { pts.push_back(pts.back() - Vec3(0.f, 0.f, 80.f)); }
			}
		}
		b.SolidHull(pts, tags);
	}
}
} // namespace craft

// The kit of the second shore's western regions.
void StiltHousePiece(Builder& b);
void ReedHallPiece(Builder& b);
void BoardwalkPiece(Builder& b);
void SluiceGatePiece(Builder& b);
void WaterMillPiece(Builder& b);
void MarketBargePiece(Builder& b);
void LanternRaftPiece(Builder& b);
void NetRackPiece(Builder& b);
void TentPiece(Builder& b);
void ShadeSailPiece(Builder& b);
void WindMastPiece(Builder& b);
void WindFlagPiece(Builder& b);
void RockArchPiece(Builder& b);
void HoodooPiece(Builder& b);
void SaltHeapPiece(Builder& b);
void WellSweepPiece(Builder& b);
void QuarryHousePiece(Builder& b);
void DerrickPiece(Builder& b);
void LiftFramePiece(Builder& b);
void LiftCarPiece(Builder& b);
void LiftRopePiece(Builder& b);
void BasaltColumnsPiece(Builder& b);
void BlockStackPiece(Builder& b);
void ChainBridgePiece(Builder& b);
// The crossing.
void CrossingSpanPiece(Builder& b, bool steep);
void WillowPiece(Builder& b);
void PalmPiece(Builder& b);
void CrossingStubPiece(Builder& b, float rise);
void CrossingPierPiece(Builder& b);
void CrossingGatePiece(Builder& b);
void CrossingLeafPiece(Builder& b);
} // namespace ab
