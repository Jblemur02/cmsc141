// Bows, crossbows, muskets and everything that is thrown, and what they shoot. Strings are drawn by the cast, because they move.
#include "ab/Figure.h"
#include "PoseRanged.h"

namespace ab
{
namespace
{
/** One slice of a long body: its centre and half its width and height. */
struct Slice { Vec3 at; float wide = 1.f, tall = 1.f; };

/** Skin over slices along a path. `square` 0 is round, 1 nearly a box. */
void Skin(Builder& b, Mat m, const std::vector<Slice>& path, const Vec3& up, int sides = 10, float square = 0.f)
{
	MeshPart& p = b.Part(m);
	const float tile = GetMat(m).tile;
	const int n = static_cast<int>(path.size());
	const auto Of = [&](int i) -> const Slice& { return path[static_cast<size_t>(i)]; };
	const uint32_t at = static_cast<uint32_t>(p.pos.size()), row = static_cast<uint32_t>(sides + 1);
	float run = 0.f;
	for (int i = 0; i < n; ++i)
	{
		const Slice& s = Of(i);
		const Vec3 t = Norm(Of(std::min(i + 1, n - 1)).at - Of(std::max(i - 1, 0)).at, {1.f, 0.f, 0.f}), side = Norm(Cross(up, t), {0.f, 1.f, 0.f}), v = Cross(t, side);
		if (i) { run += Dist(s.at, Of(i - 1).at); }
		for (int j = 0; j <= sides; ++j)
		{
			const float a = 2.f * kPi * (static_cast<float>(j) + 0.5f) / static_cast<float>(sides), c = std::cos(a), k = std::sin(a);
			const float e = 1.f - 0.62f * square, x = std::copysign(std::pow(std::fabs(c), e), c), y = std::copysign(std::pow(std::fabs(k), e), k);
			p.pos.push_back(s.at + side * (x * s.wide) + v * (y * s.tall));
			p.nrm.push_back(Norm(side * (c / std::max(s.wide, 0.05f)) + v * (k / std::max(s.tall, 0.05f))));
			p.uv.push_back({2.f * kPi * std::max(s.wide, s.tall) * static_cast<float>(j) / static_cast<float>(sides) / tile, run / tile});
		}
	}
	const auto Tri = [&](uint32_t a, uint32_t c, uint32_t d)
	{
		const Vec3 cr = Cross(p.pos[c] - p.pos[a], p.pos[d] - p.pos[a]);
		if (Dot(cr, cr) < 1e-8f) { return; }
		if (Dot(cr, p.nrm[a] + p.nrm[c] + p.nrm[d]) > 0.f) { p.idx.insert(p.idx.end(), {a, d, c}); } else { p.idx.insert(p.idx.end(), {a, c, d}); }
	};
	for (uint32_t i = 0; i + 1 < static_cast<uint32_t>(n); ++i) { for (uint32_t j = 0; j < static_cast<uint32_t>(sides); ++j) { const uint32_t q = at + i * row + j; Tri(q, q + 1, q + row); Tri(q + 1, q + row + 1, q + row); } }
	for (const int e : {0, n - 1})
	{
		// Flat ends.
		const Vec3 out = Norm(Of(e).at - Of(e ? n - 2 : 1).at);
		const uint32_t c = static_cast<uint32_t>(p.pos.size()), from = at + static_cast<uint32_t>(e) * row;
		p.pos.push_back(Of(e).at); p.nrm.push_back(out); p.uv.push_back({0.f, 0.f});
		for (int j = 0; j <= sides; ++j) { const Vec3 v = p.pos[from + static_cast<uint32_t>(j)]; p.pos.push_back(v); p.nrm.push_back(out); p.uv.push_back({(v.y - Of(e).at.y) / tile, (v.z - Of(e).at.z) / tile}); }
		for (uint32_t j = 0; j < static_cast<uint32_t>(sides); ++j) { Tri(c, c + 1 + j, c + 2 + j); }
	}
}
void Rod(Builder& b, Mat m, const Vec3& a, const Vec3& c, float r0, float r1, int n = 8) { b.Tube(m, a, c, r0, r1, n, false, true); }
void Loop(Builder& b, Mat m, const Vec3& at, const Vec3& u, const Vec3& v, float ru, float rv, float r, int n = 14, float a0 = 0.f, float a1 = 360.f)
{
	Vec3 last;
	for (int i = 0; i <= n; ++i) { const float a = (a0 + (a1 - a0) * static_cast<float>(i) / static_cast<float>(n)) * kDeg; const Vec3 p = at + u * (std::cos(a) * ru) + v * (std::sin(a) * rv); if (i) { b.Tube(m, last, p, r, r, 6, false, false); b.Ball(m, p, {r, r, r}, 6, 4); } last = p; }
}
/** Cord wound round a rod that runs along `along`. */
void Wound(Builder& b, Mat m, const Vec3& from, const Vec3& to, const Vec3& up, float wide, float tall, float pitch = 0.9f)
{
	const int turns = std::max(1, static_cast<int>(Dist(from, to) / pitch));
	for (int i = 0; i < turns; ++i) { const float u = static_cast<float>(i) / static_cast<float>(turns), q = (static_cast<float>(i) + 0.82f) / static_cast<float>(turns); Skin(b, m, {{Mix(from, to, u), wide * 0.96f, tall * 0.96f}, {Mix(from, to, (u + q) * 0.5f), wide, tall}, {Mix(from, to, q), wide * 0.96f, tall * 0.96f}}, up, 8, 0.3f); }
}
/** A leaf of steel in the XY plane, sharp all round, with a raised spine. */
void Leaf(Builder& b, Mat m, float x0, const std::vector<Vec2>& half, float thick, float bend = 0.f)
{
	const auto P = [&](size_t i, float side, float up) { const float u = half[i].x / std::max(half.back().x, 1.f); return Vec3(x0 + half[i].x, side * half[i].y - bend * u * u, up); };
	for (size_t i = 0; i + 1 < half.size(); ++i)
	{
		for (const float s : {-1.f, 1.f}) { for (const float f : {-1.f, 1.f}) { const Vec3 n = Norm(Vec3(0.f, s * thick * 1.4f, f * std::max(half[i].y, 0.4f))); b.Quad(m, P(i, 0.f, f * thick), P(i, s, 0.f), P(i + 1, s, 0.f), P(i + 1, 0.f, f * thick), n); } }
	}
}
void Ribbon2(Builder& b, Mat m, const Vec3& at, const Vec3& way, float len, float wide)
{
	std::vector<Vec3> line;
	for (int i = 0; i <= 6; ++i) { const float u = static_cast<float>(i) / 6.f; line.push_back(at + way * (len * u) + Vec3(0.f, 1.1f * std::sin(u * 7.f), -0.12f * len * u * u)); }
	b.Cloth(m, line, {0.f, 0.35f, 0.94f}, wide);
}

/** What a region makes its weapons of, so that two bows of one family still look like the places they come from. */
struct Finish { Mat wood, back, metal, wrap, trim; };
Finish FinishOf(Weapon w)
{
	switch (GetArm(w).region)
	{
	case Region::Crownreach: return {Mat::WoodDark, Mat::WoodRed, Mat::Bronze, Mat::ClothRed, Mat::Gold};
	case Region::CedarVale: return {Mat::WoodRed, Mat::Ivory, Mat::Bronze, Mat::Leather, Mat::Mask};
	case Region::DrownedHarbor: return {Mat::WoodDark, Mat::ClothBlue, Mat::Steel, Mat::Rope, Mat::Bronze};
	case Region::AshSteps: return {Mat::DeadBark, Mat::ArmorDark, Mat::ArmorDark, Mat::Leather, Mat::Bronze};
	case Region::WhiteCrown: return {Mat::Bark, Mat::Ivory, Mat::Steel, Mat::ClothCream, Mat::Ice};
	case Region::HangingCourt: return {Mat::WoodDark, Mat::Porcelain, Mat::Gold, Mat::ClothTeal, Mat::PorcelainBlue};
	case Region::ReedDelta: return {Mat::Sand, Mat::Bark, Mat::Bronze, Mat::Rope, Mat::ClothTeal};
	case Region::OchreExpanse: return {Mat::WoodRed, Mat::Sand, Mat::Bronze, Mat::Leather, Mat::Gold};
	case Region::BasaltMarch: return {Mat::Basalt, Mat::ArmorDark, Mat::Steel, Mat::ClothGrey, Mat::Lava};
	case Region::OrchardOfNames: return {Mat::Bark, Mat::WoodRed, Mat::Bronze, Mat::ClothCream, Mat::Maple};
	case Region::MirrorCoast: return {Mat::Bark, Mat::PorcelainBlue, Mat::Steel, Mat::ClothBlue, Mat::Porcelain};
	default: return {Mat::WoodDark, Mat::Ivory, Mat::Steel, Mat::ClothGrey, Mat::SpiritCyan};
	}
}
/** A number of its own for every weapon, 0..1. */
float Own(Weapon w, uint32_t salt) { return static_cast<float>((static_cast<uint32_t>(w) * 2654435761u + salt * 40503u) >> 8 & 1023u) / 1023.f; }

struct Stave { float half = 60.f, brace = 15.f, curl = 6.f, wide = 1.8f, thick = 1.0f; };
Stave StaveOf(Weapon w)
{
	Stave s;
	const float k = 1.f + 0.07f * (Own(w, 1u) - 0.5f);
	switch (GetRanged(w).style)
	{
	case Style::Shortbow: s = {52.f * k, 14.f, 13.f, 1.7f, 0.85f}; break;
	case Style::Longbow: s = {92.f * k, 17.f, 2.5f, 1.8f, 1.35f}; break;
	case Style::Greatbow: s = {108.f * k, 21.f, 17.f, 2.6f, 1.75f}; break;
	default: s = {74.f * k, 15.f, 8.f, 1.9f, 1.05f}; break;
	}
	return w == Weapon::StreetShortbow ? Stave{50.f, 14.f, 9.f, 1.8f, 0.95f} : w == Weapon::YewLongbow ? Stave{95.f, 17.f, 1.5f, 1.9f, 1.5f} : w == Weapon::HushBow ? Stave{78.f, 13.73f, 0.f, 2.1f, 2.f} : s;
}
Vec3 Along(const Stave& s, float u) { return {-(s.brace + s.curl) * std::pow(u, 1.55f) + s.curl * Smooth(0.66f, 1.f, u), s.half * u, 0.f}; }

void Limbs(Builder& b, const Stave& s, Mat belly, Mat back, Mat nock)
{
	const Vec3 up{0.f, 0.f, 1.f};
	for (const float side : {-1.f, 1.f})
	{
		std::vector<Slice> in, out;
		for (int i = 0; i <= 16; ++i)
		{
			const float u = static_cast<float>(i) / 16.f, thin = 1.f - 0.62f * u;
			Vec3 p = Along(s, u); p.y *= side;
			in.push_back({p, s.thick * thin, s.wide * (1.f - 0.60f * u * u)});
			out.push_back({p + Vec3(s.thick * thin * 0.72f, 0.f, 0.f), s.thick * thin * 0.42f, s.wide * (0.98f - 0.60f * u * u)});
		}
		Skin(b, belly, in, up, 10, 0.35f); Skin(b, back, out, up, 10, 0.55f);
		// Horn at the end, with a notch for the string.
		Vec3 e = Along(s, 1.f), q = Along(s, 0.955f); e.y *= side; q.y *= side;
		Skin(b, nock, {{q, s.thick * 0.55f, s.wide * 0.52f}, {e, s.thick * 0.62f, s.wide * 0.48f}, {e + Norm(e - q) * 2.6f, 0.18f, 0.2f}}, up, 8);
	}
}
void Bow(Builder& b, Weapon w)
{
	const Stave s = StaveOf(w);
	const Finish f = FinishOf(w);
	const Vec3 up{0.f, 0.f, 1.f};
	const auto Bind = [&](float u, float len, Mat m, float grow = 1.16f) { for (const float side : {-1.f, 1.f}) { Vec3 a = Along(s, u), c = Along(s, u + len / s.half); a.y *= side; c.y *= side; Wound(b, m, a, c, up, s.thick * (1.f - 0.62f * u) * grow, s.wide * (1.f - 0.60f * u * u) * (grow * 0.97f)); } };
	if (w == Weapon::StreetShortbow)
	{
		// A plain stave that has been mended twice, with a strip of somebody's banner for a grip.
		Limbs(b, s, Mat::WoodDark, Mat::Bark, Mat::Leather);
		Wound(b, Mat::ClothRed, {0.6f, -5.5f, 0.f}, {0.6f, 5.5f, 0.f}, up, 1.75f, 2.25f, 1.5f);
		Bind(0.30f, 4.f, Mat::Rope); Bind(0.66f, 2.6f, Mat::Rope, 1.3f);
		Vec3 crack = Along(s, 0.47f); Wound(b, Mat::Rope, crack - Vec3(0.f, 3.6f, 0.f), crack + Vec3(-1.f, 3.6f, 0.f), up, s.thick * 0.95f, s.wide * 1.02f);
		Ribbon2(b, Mat::ClothRed, {0.8f, -5.6f, 1.6f}, Norm(Vec3(-0.5f, -0.2f, 0.4f)), 12.f, 2.2f);
		Skin(b, Mat::Leather, {{{1.9f, 6.6f, 1.6f}, 0.5f, 0.9f}, {{1.9f, 9.f, 1.6f}, 0.5f, 0.9f}}, up, 6, 0.8f);
		return;
	}
	if (w == Weapon::YewLongbow)
	{
		// One stave, dark heartwood to the belly and pale sapwood to the back.
		Limbs(b, s, Mat::WoodRed, Mat::Ivory, Mat::Mask);
		Skin(b, Mat::Leather, {{{0.7f, -6.f, 0.f}, 1.9f, 2.2f}, {{0.7f, 0.f, 0.f}, 2.1f, 2.4f}, {{0.7f, 6.f, 0.f}, 1.9f, 2.2f}}, up, 12, 0.3f);
		Wound(b, Mat::Ink, {0.7f, 6.f, 0.f}, {0.7f, 7.8f, 0.f}, up, 2.f, 2.3f); Wound(b, Mat::Ink, {0.7f, -7.8f, 0.f}, {0.7f, -6.f, 0.f}, up, 2.f, 2.3f);
		Skin(b, Mat::Mask, {{{2.f, 8.4f, 1.8f}, 0.5f, 0.5f}, {{2.f, 10.6f, 1.8f}, 0.4f, 0.5f}}, up, 6, 0.8f);
		return;
	}
	if (w == Weapon::HushBow)
	{
		// The bow of the Mute Choir: bone tips and one bell without a tongue.
		for (const float side : {-1.f, 1.f}) { Vec3 last{0.f, 0.f, 0.f}; for (int i = 1; i <= 9; ++i) { const float u = static_cast<float>(i) / 9.f; const Vec3 p{9.f * std::sin(u * 3.f) - 15.f * u * u, side * 78.f * u, 0.f}; Rod(b, i > 7 ? Mat::Mask : Mat::WoodDark, last, p, 2.1f - 1.3f * u, 1.9f - 1.3f * u, 7); last = p; } }
		Wound(b, Mat::Ivory, {0.4f, -6.f, 0.f}, {0.4f, 6.f, 0.f}, up, 2.4f, 2.4f, 1.3f); Skin(b, Mat::Bronze, {{{4.f, 37.f, 0.f}, 0.9f, 0.9f}, {{4.4f, 40.f, 0.f}, 1.7f, 1.7f}, {{4.8f, 43.f, 0.f}, 2.5f, 2.5f}, {{4.9f, 44.f, 0.f}, 2.6f, 2.6f}}, up, 12);
		return;
	}
	const Style st = GetRanged(w).style;
	Limbs(b, s, f.wood, f.back, f.trim);
	Skin(b, f.wrap, {{{0.6f, -6.f, 0.f}, 1.7f, 2.3f}, {{0.6f, -2.f, 0.f}, 1.95f, 2.5f}, {{0.6f, 6.f, 0.f}, 1.7f, 2.3f}}, up, 12, 0.3f);
	Bind(0.16f, 3.f, f.metal, 1.12f);
	if (st == Style::Greatbow)
	{
		// Too stiff for wood alone: metal straps, and an arm guard on the grip.
		Bind(0.36f, 5.f, f.metal, 1.14f); Bind(0.60f, 4.f, f.metal, 1.16f); Loop(b, f.metal, {4.f, 0.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 4.f, 10.f, 0.8f, 12, -80.f, 80.f);
	}
	else if (st == Style::Shortbow) { Bind(0.52f, 2.4f, f.trim, 1.18f); Ribbon2(b, f.wrap, {0.8f, -6.f, 1.4f}, Norm(Vec3(-0.6f, -0.2f, 0.3f)), 9.f, 1.8f); }
	else { Bind(0.44f, 2.6f, f.wrap, 1.16f); Bind(0.72f, 2.f, f.trim, 1.2f); }
	if (w == Weapon::LedgerBow)
	{
		// The auditor counts misses on it.
		for (const float side : {-1.f, 1.f}) { Rod(b, Mat::Bronze, {5.f, side * 9.f, 0.f}, {3.f, side * 27.f, 0.f}, 0.35f, 0.35f, 6); for (int i = 0; i < 7; ++i) { b.Ball(i < 3 ? Mat::Gold : Mat::WoodRed, {4.9f - 0.3f * static_cast<float>(i), side * (11.f + 2.2f * static_cast<float>(i)), 0.f}, {1.15f, 0.95f, 1.15f}, 9, 6); } }
	}
	else if (Own(w, 7u) > 0.5f) { b.Ball(f.trim, {2.6f, 12.f, 0.f}, {0.9f, 1.8f, 1.2f}, 8, 6); b.Ball(f.trim, {2.6f, -12.f, 0.f}, {0.9f, 1.8f, 1.2f}, 8, 6); }
	Skin(b, f.wrap, {{{2.f, 7.4f, 1.8f}, 0.5f, 0.7f}, {{2.f, 10.f, 1.8f}, 0.4f, 0.7f}}, up, 6, 0.8f);
}

constexpr float kProd = 36.f, kNut = 5.f;
float ProdOf(Weapon w) { return w == Weapon::WatchCrossbow ? 34.f : 31.f + 8.f * Own(w, 3u); }
void Crossbow(Builder& b, Weapon w)
{
	const Finish f = w == Weapon::WatchCrossbow ? Finish{Mat::WoodDark, Mat::WoodDark, Mat::Bronze, Mat::Rope, Mat::ClothRed} : FinishOf(w);
	const Vec3 up{0.f, 0.f, 1.f};
	Skin(b, f.wood, {{{-37.f, 0.f, -3.4f}, 2.0f, 4.0f}, {{-31.f, 0.f, -3.0f}, 2.3f, 4.2f}, {{-22.f, 0.f, -2.0f}, 2.1f, 3.2f}, {{-12.f, 0.f, -1.0f}, 1.8f, 2.4f}, {{0.f, 0.f, -0.3f}, 2.0f, 2.6f}, {{8.f, 0.f, 0.f}, 2.5f, 2.9f}, {{24.f, 0.f, 0.3f}, 2.1f, 2.4f}, {{39.f, 0.f, 0.6f}, 1.9f, 2.0f}}, up, 14, 0.62f);
	Skin(b, f.metal, {{{-38.f, 0.f, -3.4f}, 2.1f, 4.2f}, {{-35.6f, 0.f, -3.3f}, 2.25f, 4.35f}}, up, 14, 0.62f);
	for (const float s : {-1.f, 1.f}) { b.Box(Mat::Mask, {23.f, s * 0.95f, 2.9f}, {15.f, 0.45f, 0.45f}, {}, false); b.Box(f.metal, {8.f, s * 2.45f, 0.2f}, {6.f, 0.25f, 1.7f}, {}, false); b.Ball(Mat::Steel, {4.6f, s * 2.8f, 0.6f}, {0.8f, 0.4f, 0.8f}, 8, 5); }
	Rod(b, Mat::Steel, {kNut, -1.6f, 2.5f}, {kNut, 1.6f, 2.5f}, 1.5f, 1.5f, 12);
	// The long bar under the stock is squeezed, not pulled.
	Skin(b, Mat::Steel, {{{6.f, 0.f, -2.6f}, 0.5f, 0.4f}, {{0.f, 0.f, -4.8f}, 0.5f, 0.4f}, {{-14.f, 0.f, -6.6f}, 0.6f, 0.4f}, {{-19.f, 0.f, -6.2f}, 0.4f, 0.3f}}, up, 7);
	const float half = ProdOf(w);
	for (const float s : {-1.f, 1.f})
	{
		std::vector<Slice> arm;
		for (int i = 0; i <= 10; ++i) { const float u = static_cast<float>(i) / 10.f; arm.push_back({{kProd - 9.f * std::pow(u, 1.7f) + 1.6f * Smooth(0.85f, 1.f, u), s * half * u, 1.6f}, 0.95f - 0.4f * u, 1.75f - 0.95f * u}); }
		Skin(b, w == Weapon::WatchCrossbow || Own(w, 5u) > 0.4f ? Mat::Steel : f.back, arm, up, 8, 0.6f);
		for (int i = 0; i < 4; ++i) { const float o = 1.2f * static_cast<float>(i); Rod(b, f.wrap, {kProd - 3.4f - o * 0.3f, s * (0.6f + o), 3.3f}, {kProd + 2.6f, s * (3.2f + o * 0.3f), -1.9f}, 0.42f, 0.42f, 5); }
	}
	Loop(b, Mat::Steel, {40.f, 0.f, 0.6f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 9.f, 5.6f, 0.55f, 14, -110.f, 110.f);
	if (w == Weapon::WatchCrossbow) { b.Box(Mat::Bronze, {15.f, 0.f, -2.7f}, {4.f, 1.7f, 0.3f}, {}, false); Ribbon2(b, Mat::ClothRed, {28.f, 1.8f, -2.f}, Norm(Vec3(-0.3f, 0.3f, -0.9f)), 13.f, 2.6f); }
	else { b.Ball(f.trim, {-14.f, 0.f, 1.7f}, {3.f, 1.f, 0.7f}, 10, 6); }
}

float BarrelOf(Weapon w) { return w == Weapon::RoadCarbine ? 56.f : w == Weapon::GateMusket ? 100.f : w == Weapon::RainBell ? 82.f : 74.f + 16.f * Own(w, 3u); }
void Musket(Builder& b, Weapon w)
{
	const bool carbine = w == Weapon::RoadCarbine, gate = w == Weapon::GateMusket, rain = w == Weapon::RainBell;
	const Finish f = carbine ? Finish{Mat::WoodRed, Mat::Leather, Mat::Bronze, Mat::Leather, Mat::ClothRed} : gate ? Finish{Mat::WoodDark, Mat::WoodDark, Mat::ArmorDark, Mat::Rope, Mat::Bronze} : rain ? Finish{Mat::WoodDark, Mat::ClothBlue, Mat::Bronze, Mat::ClothBlue, Mat::SpiritCyan} : FinishOf(w);
	const Vec3 up{0.f, 0.f, 1.f};
	const float L = BarrelOf(w), fore = L * (gate ? 0.86f : 0.78f), thick = gate ? 1.18f : carbine ? 0.98f : 1.05f;
	Skin(b, f.wood, {{{-39.f, 0.f, -8.0f}, 1.9f, 6.2f}, {{-36.f, 0.f, -7.8f}, 2.2f, 6.6f}, {{-26.f, 0.f, -6.2f}, 2.2f, 5.2f}, {{-16.f, 0.f, -4.0f}, 1.9f, 3.4f}, {{-7.f, 0.f, -2.0f}, 1.7f, 2.3f}, {{0.f, 0.f, -0.7f}, 1.8f, 2.3f}, {{7.f, 0.f, 0.f}, 2.5f, 2.9f}, {{20.f, 0.f, 0.2f}, 2.3f, 2.6f}, {{fore * 0.7f, 0.f, 0.5f}, 1.9f, 2.0f}, {{fore, 0.f, 0.7f}, 1.6f, 1.6f}}, up, 14, 0.55f);
	Skin(b, f.metal, {{{-40.f, 0.f, -8.f}, 2.0f, 6.4f}, {{-38.f, 0.f, -7.9f}, 2.25f, 6.75f}}, up, 14, 0.55f);
	// Eight-sided barrel, round at the muzzle.
	Rod(b, Mat::ArmorDark, {4.f, 0.f, 2.6f}, {L * 0.55f, 0.f, 2.6f}, 2.0f * thick, 1.7f * thick, 8); Rod(b, Mat::Steel, {L * 0.55f, 0.f, 2.6f}, {L, 0.f, 2.6f}, 1.6f * thick, 1.45f * thick, 14);
	if (rain) { Skin(b, Mat::Bronze, {{{L - 9.f, 0.f, 2.6f}, 1.7f, 1.7f}, {{L - 5.f, 0.f, 2.6f}, 2.1f, 2.1f}, {{L - 1.f, 0.f, 2.6f}, 3.3f, 3.3f}, {{L + 1.f, 0.f, 2.6f}, 4.3f, 4.3f}, {{L + 1.6f, 0.f, 2.6f}, 4.4f, 4.4f}}, up, 20); }
	else { Skin(b, f.metal, {{{L - 4.f, 0.f, 2.6f}, 1.95f * thick, 1.95f * thick}, {{L - 1.f, 0.f, 2.6f}, 1.7f * thick, 1.7f * thick}, {{L + 0.6f, 0.f, 2.6f}, 1.95f * thick, 1.95f * thick}}, up, 14); }
	Rod(b, Mat::Ink, {L + (rain ? 1.5f : 0.5f), 0.f, 2.6f}, {L + (rain ? 1.7f : 0.7f), 0.f, 2.6f}, rain ? 3.6f : 1.05f, rain ? 3.6f : 1.05f, 14);
	for (int i = 0; i < (gate ? 5 : 3); ++i) { const float x = Lerp(26.f, fore - 2.f, static_cast<float>(i) / (gate ? 4.f : 2.f)); Skin(b, gate ? Mat::Bronze : f.metal, {{{x - 1.3f, 0.f, 1.4f}, 2.35f * thick, 3.1f * thick}, {{x + 1.3f, 0.f, 1.4f}, 2.35f * thick, 3.1f * thick}}, up, 14, 0.4f); }
	Rod(b, Mat::WoodRed, {16.f, 0.f, -2.7f}, {L - 5.f, 0.f, -1.5f}, 0.5f, 0.5f, 7); b.Ball(Mat::Bronze, {L - 4.5f, 0.f, -1.5f}, {1.1f, 0.8f, 0.8f}, 8, 6);
	b.Box(Mat::Steel, {L - 3.f, 0.f, 4.7f * thick}, {0.9f, 0.18f, 0.7f}, {}, false); b.Box(Mat::Steel, {14.f, 0.f, 5.1f}, {0.5f, 1.f, 0.6f}, {}, false);
	// The lock: a plate, a pan, and the cock that brings the burning cord down.
	Skin(b, f.metal, {{{-1.f, 2.6f, 0.2f}, 0.35f, 1.1f}, {{5.f, 2.8f, 0.4f}, 0.4f, 1.9f}, {{15.f, 2.7f, 0.5f}, 0.35f, 1.4f}}, up, 10, 0.5f);
	b.Box(Mat::Bronze, {13.f, 3.3f, 2.9f}, {1.9f, 0.9f, 0.35f}, {}, false); b.Box(Mat::Ink, {13.f, 3.3f, 3.2f}, {1.3f, 0.6f, 0.15f}, {}, false);
	Skin(b, Mat::Steel, {{{6.f, 3.5f, 0.6f}, 0.45f, 0.45f}, {{4.4f, 3.7f, 3.6f}, 0.4f, 0.4f}, {{6.4f, 3.7f, 6.3f}, 0.4f, 0.4f}, {{9.8f, 3.6f, 6.6f}, 0.45f, 0.45f}}, {0.f, 1.f, 0.f}, 7); b.Ball(Mat::Steel, {6.f, 3.6f, 0.6f}, {0.8f, 0.5f, 0.8f}, 8, 5);
	{
		Vec3 last{10.8f, 3.6f, 5.8f}; b.Ball(Mat::Flame, last, {0.55f, 0.55f, 0.55f}, 7, 5);
		const Vec3 cord[] = {{9.4f, 3.6f, 7.f}, {5.f, 4.3f, 6.4f}, {0.f, 4.2f, 3.2f}, {-3.f, 3.6f, -2.5f}, {-5.f, 2.6f, -8.5f}, {-8.f, 0.8f, -11.5f}, {-12.f, -1.2f, -10.f}, {-13.f, -2.2f, -5.f}};
		for (const Vec3& p : cord) { Rod(b, Mat::Rope, last, p, 0.42f, 0.42f, 6); last = p; }
	}
	Loop(b, f.metal, {1.f, 0.f, -3.6f}, {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, 4.4f, 2.3f, 0.35f, 14, 150.f, 390.f); Rod(b, Mat::Steel, {1.f, 0.f, -2.f}, {0.2f, 0.f, -5.f}, 0.35f, 0.25f, 6);
	{ std::vector<Vec3> strap; const float x0 = -25.f, x1 = fore * 0.72f; for (int i = 0; i <= 10; ++i) { const float u = static_cast<float>(i) / 10.f; strap.push_back({Lerp(x0, x1, u), -0.6f, Lerp(-10.8f, -2.2f, u) - (carbine ? 5.f : 8.f) * std::sin(u * kPi)}); } b.Cloth(rain ? Mat::ClothBlue : Mat::Leather, strap, {0.f, 1.f, 0.f}, 2.6f); }
	if (carbine)
	{
		Loop(b, Mat::Steel, {-3.f, -2.8f, -1.5f}, {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, 2.2f, 2.2f, 0.35f, 12); Wound(b, Mat::Leather, {-14.f, 0.f, -3.5f}, {-5.f, 0.f, -1.6f}, up, 2.0f, 2.9f, 1.5f); Wound(b, Mat::Leather, {21.f, 0.f, 0.8f}, {25.f, 0.f, 0.8f}, up, 2.6f, 3.1f, 1.3f);
		Ribbon2(b, Mat::ClothRed, {fore, 1.4f, -1.f}, Norm(Vec3(-0.4f, 0.4f, -0.8f)), 12.f, 2.2f);
	}
	else if (gate)
	{
		// Made to be leaned on a parapet: a hook under the barrel takes the kick.
		Skin(b, Mat::Steel, {{{L * 0.62f - 1.8f, 0.f, -2.f}, 0.9f, 1.2f}, {{L * 0.62f, 0.f, -7.5f}, 0.8f, 1.2f}, {{L * 0.62f + 1.f, 0.f, -9.f}, 0.4f, 0.5f}}, {1.f, 0.f, 0.f}, 8, 0.6f);
		for (const float s : {-1.f, 1.f}) { b.Ball(Mat::Bronze, {-22.f, s * 2.2f, -5.4f}, {2.6f, 0.5f, 2.6f}, 14, 6); b.Ball(Mat::Bronze, {-22.f, s * 2.6f, -5.4f}, {0.9f, 0.5f, 0.9f}, 8, 5); }
	}
	else if (rain)
	{
		for (int i = 0; i < 3; ++i) { const float x = L * (0.46f + 0.15f * static_cast<float>(i)), r = 1.7f - 0.2f * static_cast<float>(i); Rod(b, Mat::Bronze, {x, 0.f, -2.2f}, {x, 0.f, -3.4f}, 0.2f, 0.2f, 5); Skin(b, Mat::Bronze, {{{x, 0.f, -3.2f}, r * 0.3f, r * 0.3f}, {{x, 0.f, -3.9f}, r * 0.75f, r * 0.75f}, {{x, 0.f, -5.4f}, r * 0.9f, r * 0.9f}, {{x, 0.f, -6.6f}, r * 1.25f, r * 1.25f}}, {1.f, 0.f, 0.f}, 14); }
		for (const float s : {-1.f, 1.f}) { b.Box(Mat::SpiritCyan, {L * 0.5f, s * 1.62f, 3.4f}, {L * 0.32f, 0.12f, 0.2f}, {}, false); }
	}
	else if (Own(w, 7u) > 0.4f) { b.Ball(f.trim, {-22.f, 2.f, -5.4f}, {3.2f, 0.7f, 1.6f}, 12, 6); b.Ball(f.trim, {-22.f, -2.f, -5.4f}, {3.2f, 0.7f, 1.6f}, 12, 6); }
}

float Cord(Weapon w) { return 46.f + 6.f * Own(w, 3u); }
void SlingOf(Builder& b, Weapon w)
{
	const bool coins = std::string(GetArm(w).family) == "Coin sling", core = w == Weapon::ShepherdsSling;
	const Finish f = core ? Finish{Mat::Rope, Mat::Rope, Mat::Bronze, Mat::Leather, Mat::ClothTeal} : FinishOf(w);
	const Vec3 up{0.f, 0.f, 1.f};
	const float L = Cord(w);
	for (const float s : {-1.f, 1.f})
	{
		Vec3 last{-2.f, s * 0.4f, 0.f};
		if (coins) { for (int i = 0; i < 13; ++i) { const float x = 1.5f + (L - 6.f) / 13.f * static_cast<float>(i); Loop(b, Mat::Bronze, {x, s * (0.5f + 1.9f * x / L), 0.f}, {1.f, 0.f, 0.f}, i % 2 ? Vec3(0.f, 1.f, 0.f) : up, 1.9f, 1.1f, 0.28f, 8); } }
		else { for (int i = 1; i <= 14; ++i) { const float u = static_cast<float>(i) / 14.f; const Vec3 p{(L - 4.f) * u, s * (0.5f + 2.0f * u * u) + 0.25f * std::sin(u * 40.f), 0.3f * std::cos(u * 40.f)}; Rod(b, core ? (s > 0.f ? Mat::Rope : Mat::ClothCream) : Mat::Rope, last, p, 0.55f, 0.55f, 6); last = p; } }
	}
	Loop(b, core ? Mat::Rope : f.wrap, {-3.4f, 0.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 2.f, 1.5f, 0.45f, 10);
	Ribbon2(b, f.trim, {-2.f, -0.6f, 0.f}, Norm(Vec3(-0.7f, -0.2f, -0.4f)), 9.f, 1.6f);
	// The cradle, folded round whatever it holds.
	Skin(b, core ? Mat::Leather : f.wrap, {{{L - 6.f, 0.f, -0.6f}, 2.2f, 0.7f}, {{L - 2.f, 0.f, -1.6f}, 3.9f, 1.3f}, {{L + 2.f, 0.f, -2.f}, 4.3f, 1.5f}, {{L + 6.f, 0.f, -1.4f}, 3.6f, 1.2f}, {{L + 8.6f, 0.f, -0.6f}, 1.8f, 0.6f}}, up, 14, 0.3f);
	if (coins) { for (int i = 0; i < 4; ++i) { const float z = 0.f + 0.55f * static_cast<float>(i); Rod(b, i % 2 ? Mat::Gold : Mat::Bronze, {L + 1.6f + 0.2f * static_cast<float>(i), 0.2f, z}, {L + 1.6f + 0.2f * static_cast<float>(i), 0.2f, z + 0.45f}, 2.7f, 2.7f, 16); } }
	else if (!core) { b.Boulder(w == Weapon::CoalFinch ? Mat::Lava : w == Weapon::SaltWind ? Mat::Ivory : Mat::Rock, {L + 1.8f, 0.f, 0.6f}, {3.1f, 2.7f, 2.5f}, static_cast<uint32_t>(w) + 5u, 12, 9); }
}

void Knife(Builder& b, Weapon w)
{
	const bool core = w == Weapon::CourierKnives;
	const Finish f = core ? Finish{Mat::Leather, Mat::Leather, Mat::Steel, Mat::ClothRed, Mat::Bronze} : FinishOf(w);
	const Vec3 up{0.f, 0.f, 1.f};
	const int cut = core ? 0 : static_cast<int>(Own(w, 3u) * 3.f) % 3;
	Loop(b, f.metal, {-10.2f, 0.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 1.9f, 1.9f, 0.42f, 14);
	Skin(b, f.metal, {{{-8.6f, 0.f, 0.f}, 0.7f, 0.45f}, {{4.f, 0.f, 0.f}, 0.9f, 0.5f}}, up, 8, 0.7f);
	Wound(b, core ? Mat::Leather : f.wrap, {-7.8f, 0.f, 0.f}, {2.6f, 0.f, 0.f}, up, 1.15f, 0.85f, 1.05f);
	Skin(b, f.trim, {{{2.8f, 0.f, 0.f}, 1.7f, 0.8f}, {{3.9f, 0.f, 0.f}, 1.3f, 0.7f}}, up, 10, 0.4f);
	const Mat blade = w == Weapon::BlackGlass ? Mat::Basalt : w == Weapon::PaperCrane ? Mat::Ivory : Mat::Steel;
	if (cut == 0) { Leaf(b, blade, 3.6f, {{0.f, 0.9f}, {3.f, 1.7f}, {6.f, 2.2f}, {9.f, 2.1f}, {13.f, 1.3f}, {17.f, 0.05f}}, 0.45f); }
	else if (cut == 1) { Leaf(b, blade, 3.6f, {{0.f, 1.2f}, {4.f, 1.35f}, {11.f, 1.3f}, {15.f, 0.9f}, {18.f, 0.05f}}, 0.4f, 1.6f); }
	else { Leaf(b, blade, 3.6f, {{0.f, 1.f}, {2.5f, 2.9f}, {4.5f, 1.5f}, {11.f, 1.2f}, {17.f, 0.05f}}, 0.4f); }
	Ribbon2(b, core ? Mat::ClothRed : f.wrap, {-12.f, 0.f, 0.f}, Norm(Vec3(-1.f, 0.15f, -0.1f)), core ? 13.f : 9.f, core ? 1.8f : 1.4f);
}

constexpr float kDiscAt = 14.f;
void Chakram(Builder& b, Weapon w)
{
	const Finish f = FinishOf(w);
	const float r1 = 14.5f + 2.f * Own(w, 3u), r0 = r1 * 0.72f;
	const Vec3 c{kDiscAt, 0.f, 0.f}, x{1.f, 0.f, 0.f}, y{0.f, 1.f, 0.f};
	const Mat edge = w == Weapon::BlueVein ? Mat::Ice : w == Weapon::MoonPool ? Mat::Mirror : w == Weapon::SunDisk ? Mat::Gold : Mat::Steel;
	const auto P = [&](float a, float r, float z) { return c + x * (std::cos(a * kDeg) * r) + y * (std::sin(a * kDeg) * r) + Vec3(0.f, 0.f, z); };
	for (int i = 0; i < 40; ++i)
	{
		const float a = 9.f * static_cast<float>(i), e = a + 9.f, bite = i % 5 == 0 ? 0.9f : 0.f;
		for (const float s : {-1.f, 1.f}) { const Vec3 n = Norm(Vec3(std::cos((a + 4.5f) * kDeg) * 0.35f, std::sin((a + 4.5f) * kDeg) * 0.35f, s)); b.Quad(edge, P(a, r0, s * 0.7f), P(e, r0, s * 0.7f), P(e, r1, 0.f), P(a, r1 - bite, 0.f), n); b.Quad(f.metal, P(a, r0 * 0.93f, s * 0.95f), P(e, r0 * 0.93f, s * 0.95f), P(e, r0 * 1.08f, s * 0.72f), P(a, r0 * 1.08f, s * 0.72f), n); }
	}
	Loop(b, f.metal, c, x, y, r0 * 0.94f, r0 * 0.94f, 0.9f, 30);
	// Bound where the hand goes, and a cross or a wheel inside.
	Wound(b, f.wrap, P(158.f, r0 * 0.95f, 0.f), P(202.f, r0 * 0.95f, 0.f), {0.f, 0.f, 1.f}, 1.5f, 1.4f, 1.1f);
	const int spokes = w == Weapon::PottersWheel ? 6 : 3;
	for (int i = 0; i < spokes; ++i) { const float a = 360.f / static_cast<float>(spokes) * static_cast<float>(i) + 60.f; Rod(b, w == Weapon::PottersWheel ? Mat::WoodDark : f.trim, c, P(a, r0 * 0.92f, 0.f), 0.8f, 0.6f, 7); }
	b.Ball(w == Weapon::PottersWheel ? Mat::Porcelain : f.trim, c, {2.6f, 2.6f, 1.3f}, 12, 7);
}

void DartTube(Builder& b, Weapon w)
{
	const Finish f = FinishOf(w);
	const Vec3 up{0.f, 0.f, 1.f};
	std::vector<Slice> cane;
	for (int i = 0; i <= 30; ++i) { const float u = static_cast<float>(i) / 30.f; cane.push_back({{-10.f + 92.f * u, 0.f, 0.f}, 1.25f + (i % 6 == 0 ? 0.28f : 0.f), 1.25f + (i % 6 == 0 ? 0.28f : 0.f)}); }
	Skin(b, f.wood, cane, up, 12); Skin(b, Mat::Mask, {{{-14.f, 0.f, 0.f}, 2.1f, 2.1f}, {{-12.f, 0.f, 0.f}, 1.7f, 1.7f}, {{-9.f, 0.f, 0.f}, 1.5f, 1.5f}}, up, 14);
	Rod(b, Mat::Ink, {82.f, 0.f, 0.f}, {82.2f, 0.f, 0.f}, 0.8f, 0.8f, 10); Wound(b, f.wrap, {4.f, 0.f, 0.f}, {15.f, 0.f, 0.f}, up, 1.6f, 1.6f, 1.2f); Ribbon2(b, f.trim, {74.f, 0.f, -1.f}, Norm(Vec3(-0.3f, 0.3f, -0.8f)), 11.f, 2.f); Wound(b, f.trim, {72.f, 0.f, 0.f}, {75.f, 0.f, 0.f}, up, 1.6f, 1.6f, 1.f);
}

/** Three feathers near the tail of a shaft, or two, turned about the X axis. */
void Vanes(Builder& b, int n, Mat m, Mat odd, float x0, float x1, float tall, float r)
{
	for (int i = 0; i < n; ++i)
	{
		const float a = (90.f + 360.f / static_cast<float>(n) * static_cast<float>(i)) * kDeg;
		const Vec3 o{0.f, std::cos(a), std::sin(a)}, s = Cross({1.f, 0.f, 0.f}, o);
		for (const float u : {-1.f, 1.f}) { b.Quad(i ? m : odd, Vec3(x0, 0.f, 0.f) + o * r, Vec3(x0 - 1.4f, 0.f, 0.f) + o * (r + tall), Vec3(x0 + (x1 - x0) * 0.5f, 0.f, 0.f) + o * (r + tall * 0.8f), Vec3(x1, 0.f, 0.f) + o * r, s * u); }
	}
}
void ArrowTo(Builder& b, float at, bool plain)
{
	Rod(b, Mat::WoodDark, {-4.f, 0.f, 0.f}, {at, 0.f, 0.f}, 0.45f, 0.45f, 7); Rod(b, Mat::ClothRed, {-6.f, 0.f, 0.f}, {-3.6f, 0.f, 0.f}, 0.5f, 0.55f, 7);
	Vanes(b, 3, plain ? Mat::ClothGrey : Mat::Ivory, Mat::ClothRed, -2.f, 9.f, 1.7f, 0.4f); Rod(b, Mat::Rope, {at - 2.4f, 0.f, 0.f}, {at + 0.4f, 0.f, 0.f}, 0.62f, 0.7f, 7);
}
} // namespace

Style StyleOf(Gear g) { return static_cast<int>(g) < kWeapons ? GetRanged(static_cast<Weapon>(g)).style : Style::None; }
bool BowTips(Gear g, Vec3& top, Vec3& low, Vec3& rest)
{
	const Style s = StyleOf(g);
	const Weapon w = static_cast<Weapon>(g);
	if (HeldLikeBow(s)) { const Stave t = StaveOf(w); top = w == Weapon::HushBow ? Vec3(-13.73f, 78.f, 0.f) : Along(t, 1.f); rest = {top.x, 0.f, 0.f}; }
	else if (s == Style::Crossbow) { top = {kProd - 7.4f, ProdOf(w), 1.9f}; rest = {kProd - 11.f, 0.f, 3.6f}; }
	else { return false; }
	low = {top.x, -top.y, top.z};
	return true;
}
Vec3 NutOf() { return {kNut + 1.4f, 0.f, 3.8f}; }
float MuzzleOf(Gear g) { return BarrelOf(static_cast<Weapon>(g)); }
Vec3 BoreOf(Gear g) { return {MuzzleOf(g), 0.f, 2.6f}; }       // the barrel lies on top of the stock
Vec3 DiscCentre() { return {kDiscAt, 0.f, 0.f}; }
Vec3 CradleOf(Gear sling) { return {Cord(static_cast<Weapon>(sling)) + 1.8f, 0.f, 0.6f}; }
Gear FlightOf(Ammo a, Weapon w)
{
	switch (a)
	{
	case Ammo::Arrow: return Gear::Arrow; case Ammo::Bolt: return Gear::Bolt; case Ammo::Knife: return static_cast<Gear>(w == Weapon::Count ? Weapon::CourierKnives : w);
	case Ammo::Dart: return Gear::Dart; case Ammo::Stone: case Ammo::Shot: return Gear::Pebble;
	default: return w != Weapon::Count && GetRanged(w).style == Style::Chakram ? static_cast<Gear>(w) : Gear::None;
	}
}
float LengthOf(Gear g) { return g == Gear::Arrow ? 73.f : g == Gear::Bolt ? 37.f : g == Gear::Dart ? 15.f : g == Gear::Pebble || g == Gear::None ? 0.f : 20.6f; }
Gear PouchOf(Ammo a) { return a == Ammo::Arrow ? Gear::Quiver : a == Ammo::Bolt ? Gear::BoltCase : a == Ammo::Shot || a == Ammo::Stone || a == Ammo::Dart ? Gear::ShotPouch : Gear::None; }

bool MakeRanged(Gear g, Builder& b)
{
	const Vec3 up{0.f, 0.f, 1.f};
	switch (StyleOf(g))
	{
	case Style::Shortbow: case Style::Bow: case Style::Longbow: case Style::Greatbow: Bow(b, static_cast<Weapon>(g)); return true;
	case Style::Crossbow: Crossbow(b, static_cast<Weapon>(g)); return true;
	case Style::Musket: Musket(b, static_cast<Weapon>(g)); return true;
	case Style::Sling: SlingOf(b, static_cast<Weapon>(g)); return true;
	case Style::Thrown: Knife(b, static_cast<Weapon>(g)); return true;
	case Style::Chakram: Chakram(b, static_cast<Weapon>(g)); return true;
	case Style::Tube: DartTube(b, static_cast<Weapon>(g)); return true;
	default: break;
	}
	switch (g)
	{
	case Gear::Arrow: ArrowTo(b, 64.f, false); Leaf(b, Mat::Steel, 63.f, {{0.f, 0.5f}, {1.5f, 1.35f}, {4.f, 1.1f}, {10.f, 0.05f}}, 0.4f); return true;
	case Gear::Bolt: Rod(b, Mat::WoodRed, {0.f, 0.f, 0.f}, {30.f, 0.f, 0.f}, 0.62f, 0.62f, 8); Vanes(b, 3, Mat::Leather, Mat::ClothRed, 1.2f, 9.f, 1.4f, 0.5f); Skin(b, Mat::Steel, {{{29.f, 0.f, 0.f}, 0.75f, 0.75f}, {{32.f, 0.f, 0.f}, 1.05f, 1.05f}, {{37.f, 0.f, 0.f}, 0.06f, 0.06f}}, up, 4); return true;
	case Gear::Dart: Rod(b, Mat::Steel, {4.f, 0.f, 0.f}, {15.f, 0.f, 0.f}, 0.22f, 0.05f, 6); Skin(b, Mat::Fur, {{{0.f, 0.f, 0.f}, 1.1f, 1.1f}, {{2.f, 0.f, 0.f}, 0.9f, 0.9f}, {{5.f, 0.f, 0.f}, 0.25f, 0.25f}}, up, 9); return true;
	case Gear::Pebble: b.Boulder(Mat::Rock, {0.f, 0.f, 0.f}, {3.f, 2.7f, 2.4f}, 11u, 14, 10); return true;
	case Gear::Ramrod: Rod(b, Mat::WoodRed, {-8.f, 0.f, 0.f}, {58.f, 0.f, 0.f}, 0.5f, 0.5f, 8); b.Ball(Mat::Bronze, {-9.f, 0.f, 0.f}, {1.3f, 0.9f, 0.9f}, 10, 7); Rod(b, Mat::Bronze, {56.f, 0.f, 0.f}, {60.f, 0.f, 0.f}, 0.7f, 0.9f, 10); return true;
	case Gear::Quiver:
	{
		// Hangs from its mouth, so X runs down to the foot of it.
		Skin(b, Mat::Leather, {{{-2.f, 0.f, 0.f}, 5.4f, 4.4f}, {{6.f, 0.f, 0.f}, 4.9f, 4.f}, {{30.f, 0.f, 0.f}, 4.f, 3.3f}, {{44.f, 0.f, 0.f}, 3.4f, 2.9f}}, up, 16);
		for (const float x : {0.f, 14.f, 40.f}) { Skin(b, x < 1.f ? Mat::Bronze : Mat::ClothRed, {{{x - 1.2f, 0.f, 0.f}, 5.5f - x * 0.045f, 4.5f - x * 0.034f}, {{x + 1.2f, 0.f, 0.f}, 5.45f - x * 0.045f, 4.45f - x * 0.034f}}, up, 16); }
		for (int i = 0; i < 7; ++i)
		{
			const float a = 51.4f * static_cast<float>(i) * kDeg, k = i ? 2.6f : 0.f; const Vec3 o{0.f, std::cos(a) * k * 1.15f, std::sin(a) * k}, tail{-15.f - 2.f * static_cast<float>(i % 3), 0.f, 0.f};
			Rod(b, Mat::WoodDark, o, o * 1.3f + tail, 0.42f, 0.42f, 6);
			for (int q = 0; q < 3; ++q) { const float t = (120.f * static_cast<float>(q) + 40.f * static_cast<float>(i)) * kDeg; const Vec3 d{0.f, std::cos(t), std::sin(t)}, n = Cross({1.f, 0.f, 0.f}, d), r = o * 1.3f + tail; for (const float u : {-1.f, 1.f}) { b.Quad(q ? Mat::Ivory : Mat::ClothRed, r + Vec3(10.f, 0.f, 0.f), r + Vec3(5.f, 0.f, 0.f) + d * 1.5f, r + Vec3(1.f, 0.f, 0.f) + d * 1.7f, r + Vec3(2.f, 0.f, 0.f), n * u); } }
		}
		return true;
	}
	case Gear::BoltCase:
		b.Bevel(Mat::Leather, {13.f, 0.f, 0.f}, {13.f, 5.6f, 3.2f}, {}, 1.f); b.Box(Mat::Bronze, {0.6f, 0.f, 0.f}, {0.9f, 5.9f, 3.5f}, {}, false); b.Box(Mat::Bronze, {24.f, 0.f, 0.f}, {0.7f, 5.8f, 3.4f}, {}, false);
		for (int i = 0; i < 6; ++i) { const Vec3 o{0.f, -3.6f + 1.45f * static_cast<float>(i), i % 2 ? 1.f : -1.f}; Rod(b, Mat::WoodRed, o, o + Vec3(-6.f, 0.f, 0.f), 0.6f, 0.6f, 6); b.Box(Mat::Leather, o + Vec3(-3.6f, 0.f, 0.f), {2.2f, 0.12f, 1.5f}, {}, false); }
		return true;
	case Gear::ShotPouch:
		Skin(b, Mat::Leather, {{{0.f, 0.f, 0.f}, 4.6f, 1.6f}, {{4.f, 0.f, 0.f}, 5.4f, 2.9f}, {{9.f, 0.f, 0.f}, 5.2f, 3.2f}, {{12.5f, 0.f, 0.f}, 3.6f, 2.f}}, up, 16, 0.3f); b.Box(Mat::Bronze, {5.4f, 0.f, 3.2f}, {0.9f, 1.1f, 0.4f}, {}, false);
		// A powder horn beside it.
		Skin(b, Mat::Mask, {{{-1.f, 7.4f, 0.f}, 1.9f, 1.9f}, {{4.f, 7.6f, 0.4f}, 1.7f, 1.7f}, {{9.f, 8.6f, 0.6f}, 1.2f, 1.2f}, {{13.f, 10.6f, 0.6f}, 0.7f, 0.7f}}, up, 12); Skin(b, Mat::Bronze, {{{-1.8f, 7.4f, 0.f}, 2.1f, 2.1f}, {{-0.4f, 7.4f, 0.f}, 2.05f, 2.05f}}, up, 12);
		return true;
	default: return false;
	}
}
} // namespace ab
