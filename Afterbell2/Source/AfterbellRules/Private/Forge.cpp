// The parts that weapons are put together from, and the anvil they are put together on.
#include "Forge.h"
#include "ab/Arsenal.h"

namespace ab
{
Metalwork MetalworkOf(Weapon w)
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

namespace
{
const Vec3 kUp{0.f, 0.f, 1.f};
void Rod(Builder& b, Mat m, const Vec3& a, const Vec3& c, float r0, float r1, int n = 8) { b.Tube(m, a, c, r0, r1, n, false, true); }
Vec3 Hang(const Vec3& a, const Vec3& c, float sag, float u)
{
	// Down is where the back of the blade is, so that a chain can be told from a shaft from the side.
	Vec3 p = Mix(a, c, u);
	p.y -= sag * 4.f * u * (1.f - u);
	return p;
}
/** Adds what was drawn apart, moved by `f`, which only turns, mirrors and moves. */
template <class Fn> void Join(Builder& to, const Builder& from, bool flip, Fn&& f)
{
	const Vec3 zero = f(Vec3());
	for (const MeshPart& q : from.parts)
	{
		MeshPart& p = to.Part(q.mat);
		const uint32_t base = static_cast<uint32_t>(p.pos.size());
		for (size_t i = 0; i < q.pos.size(); ++i) { p.pos.push_back(f(q.pos[i])); p.nrm.push_back(f(q.nrm[i]) - zero); p.uv.push_back(q.uv[i]); }
		for (size_t i = 0; i + 2 < q.idx.size(); i += 3) { p.idx.insert(p.idx.end(), {base + q.idx[i], base + q.idx[flip ? i + 2 : i + 1], base + q.idx[flip ? i + 1 : i + 2]}); }
	}
}
float Cross2(const Vec2& a, const Vec2& b, const Vec2& c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); }
} // namespace

Forge::Forge(Builder& to, Weapon w) : b(to), weapon(w)
{
	const Metalwork m = MetalworkOf(w);
	wood = m.wood; back = m.back; metal = m.metal; wrap = m.wrap; trim = m.trim;
}
float Forge::Reach() const
{
	const float k = GetFamily(weapon).reach;
	switch (KinOf(weapon))
	{
	case Weapon::TollGlaive: return 150.f * k; case Weapon::SpindleKnives: return 40.f * k; case Weapon::BriarSpear: return 136.f * k; case Weapon::DustFans: return 38.f * k;
	case Weapon::RegentSwords: return 87.f * k; case Weapon::AnchorAxe: return 78.f * k; case Weapon::CinderMaul: return 87.f * k; case Weapon::ShardRapier: return 102.f * k;
	case Weapon::FrostShield: return 33.f; case Weapon::MasonStaff: return 100.f * k; case Weapon::OarOfNight: return 134.f * k; case Weapon::HushBow: return 30.f;
	default: return 93.f * k;
	}
}

void Forge::Grip(float x0, float x1, float r)
{
	Rod(b, wood, {x0, 0.f, 0.f}, {x1, 0.f, 0.f}, r, r, 10);
	for (float x = x0 + 1.2f; x < x1 - 0.8f; x += 2.9f) { Rod(b, wrap, {x, 0.f, 0.f}, {x + 1.9f, 0.f, 0.f}, r + 0.28f, r + 0.28f, 10); }
}
void Forge::Pommel(float x, float s, HeadKind like)
{
	if (like != HeadKind::Count) { Head(like, x, s, 1.f); return; }
	b.Ball(trim, {x, 0.f, 0.f}, {s, s, s}, 12, 9);
}
void Forge::Pole(float x0, float x1, float r, int n)
{
	Rod(b, wood, {x0, 0.f, 0.f}, {x1, 0.f, 0.f}, r, r * 0.92f, 10);
	Bands(x0 + 8.f, x1 - 8.f, n, r + 0.7f, metal);
}
void Forge::Bands(float x0, float x1, int n, float r, Mat m)
{
	for (int i = 0; i < n; ++i) { const float x = n > 1 ? Lerp(x0, x1, static_cast<float>(i) / static_cast<float>(n - 1)) : (x0 + x1) * 0.5f; Rod(b, m, {x - 1.2f, 0.f, 0.f}, {x + 1.2f, 0.f, 0.f}, r, r, 12); }
}

void Forge::Blade(const Edge& e, Mat m)
{
	const int n = std::clamp(std::max(28, e.teeth * 6), 8, 160);
	const bool forked = e.tip == ab::Tip::Fork;
	const float end = forked ? 0.70f : 1.f;
	std::vector<Vec3> mid, sharp, spine;
	const auto Half = [&](float u) { return std::max(0.12f, Lerp(e.wide, e.end, u) + e.belly * std::sin(u * kPi)); };
	const auto Line = [&](float u) { return Vec3(e.from + e.length * u, e.side - e.bend * u * u + e.wave * std::sin(u * kPi * 6.f) * (1.f - 0.4f * u), 0.f); };
	for (int i = 0; i <= n; ++i)
	{
		const float u = end * static_cast<float>(i) / static_cast<float>(n);
		const Vec3 c = Line(u), way = Norm(Line(std::min(u + 0.01f, 1.f)) - Line(std::max(u - 0.01f, 0.f))), across{-way.y, way.x, 0.f};
		float up = Half(u), down = up;
		switch (e.tip)
		{
		case ab::Tip::Point: if (u > 0.82f) { const float k = (1.f - u) / 0.18f; up *= k; down *= k; } break;
		case ab::Tip::Clip: if (u > 0.74f) { const float k = (1.f - u) / 0.26f; down = Lerp(-up, down, k); if (u > 0.96f) { up = Lerp(-down * 0.2f, up, (1.f - u) / 0.04f); } } break;
		case ab::Tip::Round: if (u > 0.86f) { const float k = std::sqrt(std::max(0.f, 1.f - std::pow((u - 0.86f) / 0.14f, 2.f))); up *= k; down *= k; } break;
		case ab::Tip::Notch: if (u > 0.60f && u < 0.70f) { down *= 0.25f; } if (u > 0.86f) { const float k = (1.f - u) / 0.14f; up *= k; down *= k; } break;
		default: break;
		}
		if (e.teeth > 0 && u > 0.08f && u < 0.92f) { const float q = u * static_cast<float>(e.teeth); up += (q - std::floor(q)) * e.length / static_cast<float>(e.teeth) * 0.42f; }
		mid.push_back(c); sharp.push_back(c + across * up); spine.push_back(c - across * down);
	}
	const Vec3 z{0.f, 0.f, e.thick};
	for (size_t i = 0; i + 1 < mid.size(); ++i)
	{
		for (const float f : {1.f, -1.f})
		{
			if (e.both)
			{
				const Vec3 r0 = Mix(spine[i], sharp[i], 0.5f) + z * f, r1 = Mix(spine[i + 1], sharp[i + 1], 0.5f) + z * f;
				b.Quad(m, r0, sharp[i], sharp[i + 1], r1, {0.f, 0.2f, f}); b.Quad(m, r0, spine[i], spine[i + 1], r1, {0.f, -0.2f, f});
			}
			else { b.Quad(m, sharp[i], sharp[i + 1], spine[i + 1] + z * f, spine[i] + z * f, {0.f, 0.f, f}); }
		}
		if (!e.both) { b.Quad(m, spine[i] + z, spine[i + 1] + z, spine[i + 1] - z, spine[i] - z, {0.f, -1.f, 0.f}); }
	}
	for (const size_t i : {static_cast<size_t>(0), mid.size() - 1}) { b.Quad(m, sharp[i] + z * 0.02f, spine[i] + z, spine[i] - z, sharp[i] - z * 0.02f, {i ? 1.f : -1.f, 0.f, 0.f}); }
	if (forked)
	{
		const float h = Half(0.7f);
		const Vec3 at = Line(0.7f);
		for (const float s : {1.f, -1.f}) { Flat(m, {{at.x - 1.f, at.y + s * h * 0.12f}, {at.x - 1.f, at.y + s * h}, {e.from + e.length, at.y + s * h * 2.1f}, {at.x + e.length * 0.16f, at.y + s * h * 0.5f}}, e.thick); }
	}
}

void Forge::Guard(GuardKind k, float x, float s)
{
	switch (k)
	{
	case GuardKind::Disc: Rod(b, trim, {x, 0.f, 0.f}, {x + 1.3f, 0.f, 0.f}, s, s, 20); break;
	case GuardKind::Square: b.Box(trim, {x, 0.f, 0.f}, {1.f, s, s * 0.7f}, {}, false); break;
	case GuardKind::Cross: Rod(b, trim, {x, -s, 0.f}, {x, s, 0.f}, 1.f, 1.f, 8); for (const float d : {-1.f, 1.f}) { b.Ball(trim, {x, d * s, 0.f}, {1.6f, 1.6f, 1.6f}, 9, 7); } break;
	case GuardKind::Cup:
	{
		// The lathe turns round Z. A cup sits round the handle.
		Builder c;
		c.Lathe(trim, {0.f, 0.f, 0.f}, {{s, 0.f}, {s * 0.86f, s * 0.5f}, {s * 0.5f, s * 0.82f}, {1.f, s * 0.95f}}, 20);
		Join(b, c, false, [x](const Vec3& v) { return Vec3(x + v.z, v.y, -v.x); });
		break;
	}
	case GuardKind::Swept: { Vec3 last{x, -s * 0.4f, 0.f}; for (int i = 1; i <= 12; ++i) { const float u = static_cast<float>(i) / 12.f; const Vec3 p{x - 14.f * std::sin(u * kPi * 0.5f), -s * (0.4f + 0.75f * std::sin(u * kPi)), 0.f}; Rod(b, trim, last, p, 0.65f, 0.65f, 6); last = p; } Rod(b, trim, {x, -s * 0.5f, 0.f}, {x, s, 0.f}, 0.8f, 0.6f, 8); break; }
	case GuardKind::Wings: for (const float d : {-1.f, 1.f}) { Flat(trim, {{x - 1.4f, 0.f}, {x + 1.6f, 0.f}, {x + 0.62f * s, d * s}, {x + 0.18f * s, d * s * 0.86f}}, 0.8f); } break;
	case GuardKind::Bow: { Vec3 last{x, s, 0.f}; for (int i = 1; i <= 14; ++i) { const float a = kPi * static_cast<float>(i) / 14.f; const Vec3 p{x - std::sin(a) * 15.f, std::cos(a) * s * (i > 10 ? 0.7f : 1.f), 0.f}; Rod(b, trim, last, p, 0.8f, 0.8f, 6); last = p; } break; }
	case GuardKind::Ring: Hoop(trim, x, 0.f, s, 0.8f); break;
	case GuardKind::Knot: for (int i = 0; i < 3; ++i) { b.Ball(wrap, {x + 1.6f * static_cast<float>(i) - 1.6f, i == 1 ? s * 0.45f : -s * 0.25f, 0.f}, {s * 0.62f, s * 0.62f, s * 0.55f}, 10, 8); } break;
	default: break;
	}
}

void Forge::Head(HeadKind k, float x, float s, float t)
{
	switch (k)
	{
	case HeadKind::Hammer: b.Box(metal, {x, 0.f, 0.f}, {s * 0.42f, s * 0.86f, s * 0.42f}, {}, false); for (const float d : {-1.f, 1.f}) { b.Box(trim, {x, d * s * 0.84f, 0.f}, {s * 0.54f, s * 0.16f, s * 0.54f}, {}, false); } break;
	case HeadKind::Block: b.Bevel(metal, {x, 0.f, 0.f}, {s * 0.62f, s, s * 0.62f}, {}, s * 0.14f); Bands(x, x, 1, s * 0.70f, trim); break;
	case HeadKind::Spike: Rod(b, metal, {x, 0.f, 0.f}, {x + s, 0.f, 0.f}, s * 0.11f + 0.6f, 0.05f, 8); break;
	case HeadKind::Axe: Flat(metal, {{x - s * 0.18f, 0.f}, {x + s * 0.18f, 0.f}, {x + s * 0.52f, t * s * 0.84f}, {x + s * 0.28f, t * s}, {x, t * s * 1.05f}, {x - s * 0.28f, t * s}, {x - s * 0.52f, t * s * 0.84f}}, s * 0.07f + 0.4f); break;
	case HeadKind::Beard: Flat(metal, {{x + s * 0.20f, 0.f}, {x + s * 0.34f, t * s * 0.92f}, {x + s * 0.06f, t * s}, {x - s * 0.42f, t * s * 0.98f}, {x - s * 0.86f, t * s * 0.80f}, {x - s * 0.40f, t * s * 0.60f}, {x - s * 0.18f, t * s * 0.22f}, {x - s * 0.18f, 0.f}}, s * 0.06f + 0.4f); break;
	case HeadKind::Pick: { Vec3 last{x, 0.f, 0.f}; for (int i = 1; i <= 8; ++i) { const float u = static_cast<float>(i) / 8.f; const Vec3 p{x - s * 0.34f * u * u, t * s * u, 0.f}; const float r = s * 0.13f * (1.f - 0.92f * u); Rod(b, metal, last, p, r + s * 0.016f, r, 8); last = p; } break; }
	case HeadKind::Mace: b.Ball(metal, {x, 0.f, 0.f}, {s * 0.62f, s * 0.62f, s * 0.62f}, 14, 11); for (int i = 0; i < 14; ++i) { const float a = 137.5f * static_cast<float>(i) * kDeg, y = 1.f - 2.f * (static_cast<float>(i) + 0.5f) / 14.f, r = std::sqrt(1.f - y * y); const Vec3 d{y, std::cos(a) * r, std::sin(a) * r}; Rod(b, metal, Vec3(x, 0.f, 0.f) + d * (s * 0.55f), Vec3(x, 0.f, 0.f) + d * s, s * 0.13f, 0.05f, 6); } break;
	case HeadKind::Flanged: for (int i = 0; i < 6; ++i) { const float a = 60.f * static_cast<float>(i) * kDeg; const Vec3 d{0.f, std::cos(a), std::sin(a)}, w{0.f, -std::sin(a), std::cos(a)}; const Vec3 o{x, 0.f, 0.f}; for (const float f : {1.f, -1.f}) { b.Quad(metal, o - Vec3(s * 0.8f, 0.f, 0.f) + w * f * 0.5f, o + d * (s * 0.72f) - Vec3(s * 0.3f, 0.f, 0.f) + w * f * 0.4f, o + d * (s * 0.72f) + Vec3(s * 0.3f, 0.f, 0.f) + w * f * 0.4f, o + Vec3(s * 0.8f, 0.f, 0.f) + w * f * 0.5f, w * f); } } Rod(b, metal, {x - s * 0.8f, 0.f, 0.f}, {x + s, 0.f, 0.f}, s * 0.24f, s * 0.14f, 10); break;
	case HeadKind::Bell: { std::vector<Vec2> q{{s * 0.12f, 0.f}, {s * 0.42f, s * 0.16f}, {s * 0.50f, s * 0.70f}, {s * 0.74f, s * 1.18f}, {s * 0.62f, s * 1.16f}}; Vec3 last; for (size_t i = 0; i < q.size(); ++i) { const Vec3 p{x + q[i].y, 0.f, 0.f}; if (i) { b.Tube(trim, last, p, q[i - 1].x, q[i].x, 18, false, i == 1); } last = p; } b.Ball(metal, {x + s * 1.2f, 0.f, 0.f}, {s * 0.22f, s * 0.22f, s * 0.22f}, 9, 7); break; }
	case HeadKind::Lantern: for (const float d : {0.f, s * 1.3f}) { Rod(b, metal, {x + d, 0.f, 0.f}, {x + d + s * 0.14f, 0.f, 0.f}, s * 0.62f, s * 0.62f, 6); } for (int i = 0; i < 6; ++i) { const float a = (60.f * static_cast<float>(i) + 30.f) * kDeg; Rod(b, metal, {x, std::cos(a) * s * 0.56f, std::sin(a) * s * 0.56f}, {x + s * 1.4f, std::cos(a) * s * 0.56f, std::sin(a) * s * 0.56f}, 0.45f, 0.45f, 5); } b.Ball(Mat::LanternGlow, {x + s * 0.72f, 0.f, 0.f}, {s * 0.5f, s * 0.4f, s * 0.4f}, 12, 9); break;
	case HeadKind::Lens: Hoop(metal, x + s, 0.f, s, s * 0.10f + 0.3f); Dish(Mat::Mirror, x + s, 0.f, s * 0.90f, s * 0.22f); break;
	case HeadKind::Crescent: { std::vector<Vec2> o; for (int i = 0; i <= 14; ++i) { const float a = (-104.f + 208.f * static_cast<float>(i) / 14.f) * kDeg; o.push_back({x + s * 0.9f - std::cos(a) * s * 0.9f * t, std::sin(a) * s}); } for (int i = 14; i >= 0; --i) { const float a = (-104.f + 208.f * static_cast<float>(i) / 14.f) * kDeg; o.push_back({x + s * 0.9f - (std::cos(a) * s * 0.62f - s * 0.10f) * t, std::sin(a) * s * 0.86f}); } Flat(metal, o, s * 0.06f + 0.4f); break; }
	case HeadKind::Fork: for (const float d : {-1.f, 1.f}) { Vec3 last{x, 0.f, 0.f}; for (int i = 1; i <= 8; ++i) { const float u = static_cast<float>(i) / 8.f; const Vec3 p{x + s * (u < 0.35f ? 0.10f * u : (u - 0.31f) * 1.45f), d * s * 0.30f * std::min(1.f, u / 0.3f), 0.f}; Rod(b, metal, last, p, s * 0.055f + 0.4f, s * 0.05f + 0.35f, 8); last = p; } } break;
	case HeadKind::Trident: for (const float d : {-1.f, 0.f, 1.f}) { const Vec3 root{x, d * s * 0.42f, 0.f}; Rod(b, metal, {x, 0.f, 0.f}, root, s * 0.06f + 0.4f, s * 0.05f + 0.4f, 8); Rod(b, metal, root, {x + s * (d == 0.f ? 1.f : 0.80f), d * s * 0.48f, 0.f}, s * 0.05f + 0.5f, 0.05f, 8); if (d != 0.f) { Flat(metal, {{x + s * 0.80f, d * s * 0.48f}, {x + s * 0.52f, d * s * 0.60f}, {x + s * 0.60f, d * s * 0.46f}}, 0.4f); } } break;
	case HeadKind::Hook: { Vec3 last{x, 0.f, 0.f}; for (int i = 1; i <= 14; ++i) { const float a = (180.f - 250.f * static_cast<float>(i) / 14.f) * kDeg; const Vec3 p{x + s * 0.55f + std::cos(a) * s * 0.55f, t * std::sin(a) * s * 0.55f, 0.f}; const float r = (s * 0.075f + 0.4f) * (i > 11 ? 0.25f * static_cast<float>(15 - i) : 1.f); Rod(b, metal, last, p, r * 1.08f, r, 8); last = p; } break; }
	case HeadKind::Anchor: Rod(b, metal, {x - s * 0.2f, 0.f, 0.f}, {x + s, 0.f, 0.f}, s * 0.09f, s * 0.09f, 8); { Vec3 last{x + s * 0.55f, -s * 0.85f, 0.f}; for (int i = 1; i <= 12; ++i) { const float a = (-90.f + 180.f * static_cast<float>(i) / 12.f) * kDeg; const Vec3 p{x + s * 0.40f + std::cos(a) * s * 0.60f, std::sin(a) * s * 0.85f, 0.f}; Rod(b, metal, last, p, s * 0.085f, s * 0.085f, 8); last = p; } } for (const float d : {-1.f, 1.f}) { Flat(metal, {{x + s * 0.10f, d * s * 0.92f}, {x + s * 0.55f, d * s * 1.10f}, {x + s * 0.55f, d * s * 0.66f}}, 0.9f); } break;
	case HeadKind::Ring: Hoop(metal, x + s, 0.f, s, s * 0.09f + 0.4f); break;
	default: break;
	}
}

void Forge::Flat(Mat m, const std::vector<Vec2>& outline, float thick, float z)
{
	// Ears are cut off one by one. Outlines here have a few dozen corners at most.
	std::vector<Vec2> p = outline;
	if (p.size() < 3) { return; }
	float area = 0.f;
	for (size_t i = 0; i < p.size(); ++i) { const Vec2 &a = p[i], &c = p[(i + 1) % p.size()]; area += a.x * c.y - c.x * a.y; }
	if (area < 0.f) { std::reverse(p.begin(), p.end()); }
	const auto At = [&](const Vec2& v, float up) { return Vec3(v.x, v.y, z + up); };
	for (size_t i = 0; i < p.size(); ++i)
	{
		const Vec2 &a = p[i], &c = p[(i + 1) % p.size()];
		b.Quad(m, At(a, thick), At(c, thick), At(c, -thick), At(a, -thick), Norm(Vec3(c.y - a.y, a.x - c.x, 0.f)));
	}
	std::vector<size_t> left(p.size());
	for (size_t i = 0; i < left.size(); ++i) { left[i] = i; }
	int guard = 4096;
	for (size_t i = 0; left.size() >= 3 && --guard > 0;)
	{
		const size_t n = left.size(), ia = left[(i + n - 1) % n], ib = left[i % n], ic = left[(i + 1) % n];
		const Vec2 &a = p[ia], &v = p[ib], &c = p[ic];
		bool ear = Cross2(a, v, c) > 1e-5f || guard < 64;
		for (const size_t k : left) { if (ear && k != ia && k != ib && k != ic && Cross2(a, v, p[k]) > 0.f && Cross2(v, c, p[k]) > 0.f && Cross2(c, a, p[k]) > 0.f) { ear = false; } }
		if (!ear) { i = (i + 1) % n; continue; }
		for (const float f : {1.f, -1.f}) { b.Tri(m, At(a, thick * f), At(v, thick * f), At(c, thick * f), {0.f, 0.f, f}); }
		left.erase(left.begin() + static_cast<std::ptrdiff_t>(i % n));
		i = left.empty() ? 0 : i % left.size();
	}
}
void Forge::Hoop(Mat m, float x, float y, float r, float t, bool across)
{
	const int n = std::clamp(static_cast<int>(r * 1.4f), 14, 40);
	Vec3 last;
	for (int i = 0; i <= n; ++i)
	{
		const float a = 2.f * kPi * static_cast<float>(i) / static_cast<float>(n);
		const Vec3 p = across ? Vec3(x, y + std::cos(a) * r, std::sin(a) * r) : Vec3(x + std::cos(a) * r, y + std::sin(a) * r, 0.f);
		if (i) { b.Tube(m, last, p, t, t, 7, false, false); }
		last = p;
	}
}
void Forge::Dish(Mat m, float x, float y, float r, float deep, float hole)
{
	if (hole > 0.f) { b.Lathe(m, {x, y, 0.f}, {{hole, -deep}, {r, -0.3f}, {r, 0.3f}, {hole, deep}, {hole, -deep}}, 28); return; }
	b.Lathe(m, {x, y, 0.f}, {{0.01f, -deep * 0.4f}, {r * 0.92f, -0.8f}, {r, 0.f}, {r * 0.90f, deep * 0.34f}, {r * 0.5f, deep * 0.82f}, {0.01f, deep}}, 28);
}
void Forge::Teeth(Mat m, float x, float y, float r, int n, float l, float lean)
{
	for (int i = 0; i < n; ++i)
	{
		const float a = 2.f * kPi * static_cast<float>(i) / static_cast<float>(n), w = kPi / static_cast<float>(n) * 0.72f, q = a + lean * kDeg;
		const auto P = [&](float at, float d) { return Vec2{x + std::cos(at) * d, y + std::sin(at) * d}; };
		Flat(m, {P(a - w, r * 0.97f), P(a + w, r * 0.97f), P(q, r + l)}, 0.45f);
	}
}
void Forge::Spike(Mat m, const Vec3& from, const Vec3& to, float r) { Rod(b, m, from, to, r, 0.05f, 8); }
void Forge::Knob(Mat m, const Vec3& at, float r) { b.Ball(m, at, {r, r, r}, 12, 9); }
void Forge::Chain(const Vec3& from, const Vec3& to, float sag, float link)
{
	float len = 0.f;
	for (int i = 0; i < 24; ++i) { len += Dist(Hang(from, to, sag, static_cast<float>(i) / 24.f), Hang(from, to, sag, static_cast<float>(i + 1) / 24.f)); }
	const int n = std::clamp(static_cast<int>(len / (link * 0.78f)), 2, 60);
	for (int i = 0; i < n; ++i)
	{
		const Vec3 a = Hang(from, to, sag, static_cast<float>(i) / static_cast<float>(n)), c = Hang(from, to, sag, static_cast<float>(i + 1) / static_cast<float>(n)), way = Norm(c - a);
		const Vec3 side = i % 2 ? kUp : Vec3(-way.y, way.x, 0.f), mid = Mix(a, c, 0.5f);
		// Each link is an oval ring, turned a quarter against the last.
		Vec3 last;
		for (int k = 0; k <= 8; ++k) { const float q = 2.f * kPi * static_cast<float>(k) / 8.f; const Vec3 p = mid + way * (std::cos(q) * link * 0.62f) + side * (std::sin(q) * link * 0.36f); if (k) { b.Tube(metal, last, p, link * 0.12f, link * 0.12f, 5, false, false); } last = p; }
	}
}
void Forge::Rope(const Vec3& from, const Vec3& to, float sag, float r, Mat m)
{
	Vec3 last = from;
	for (int i = 1; i <= 20; ++i) { const Vec3 p = Hang(from, to, sag, static_cast<float>(i) / 20.f); b.Tube(m, last, p, r, r, 7, false, i == 1 || i == 20); last = p; }
}
void Forge::Streamer(float x, float y, float len, float w, Mat m)
{
	std::vector<Vec2> top, low;
	for (int i = 0; i <= 12; ++i) { const float u = static_cast<float>(i) / 12.f, ry = y - len * u, rx = x - len * 0.34f * u + 3.2f * std::sin(u * 5.f), h = w * (0.6f + 0.4f * u) * (i == 12 ? 0.35f : 1.f); top.push_back({rx - h, ry}); low.push_back({rx + h, ry - (i == 12 ? w * 0.6f : 0.f)}); }
	for (size_t i = 0; i + 1 < top.size(); ++i) { for (const float f : {1.f, -1.f}) { const auto P = [f](const Vec2& v) { return Vec3(v.x, v.y, 0.16f * f); }; b.Quad(m, P(top[i]), P(top[i + 1]), P(low[i + 1]), P(low[i]), {0.f, 0.f, f}); } }
}
void Forge::Tassel(float x, float len, Mat m)
{
	Rod(b, m, {x, 0.f, 0.f}, {x - 1.f, -len * 0.4f, 0.f}, 0.5f, 0.5f, 6);
	b.Ball(trim, {x - 1.f, -len * 0.44f, 0.f}, {1.5f, 1.5f, 1.5f}, 9, 7);
	Rod(b, m, {x - 1.f, -len * 0.48f, 0.f}, {x - 2.4f, -len, 0.f}, 1.1f, 2.3f, 9);
}

void Forge::Place(const std::function<void(Forge&)>& part, float x, float y, float degrees, bool mirrored)
{
	Builder c;
	Forge f(c, weapon);
	f.wood = wood; f.back = back; f.metal = metal; f.wrap = wrap; f.trim = trim;
	part(f);
	const float k = std::cos(degrees * kDeg), n = std::sin(degrees * kDeg), m = mirrored ? -1.f : 1.f;
	Join(b, c, mirrored, [=](const Vec3& v) { const float vy = v.y * m; return Vec3(x + v.x * k - vy * n, y + v.x * n + vy * k, v.z); });
}
void Forge::Family() { FamilyGear(static_cast<Gear>(weapon), b); }

bool ForgeGear(Gear g, Builder& b)
{
	const int i = static_cast<int>(g);
	if (i <= kBosses || i >= kWeapons) { return false; }
	const Weapon w = static_cast<Weapon>(i);
	void (*look)(Forge&) = SheetOf(w).look;
	if (!look) { return false; }
	Forge f(b, w);
	look(f);
	return true;
}
} // namespace ab
