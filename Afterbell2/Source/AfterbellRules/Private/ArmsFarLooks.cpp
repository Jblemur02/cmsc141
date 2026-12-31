// The shape of each bow, gun and thrown weapon. Bows, crossbows and slings are laid down by the family first, because the pose moves their strings.
// An arrow leaves along +X over the grip, so whatever is added in front keeps clear of the middle.
#include "ArmsFar.h"
#include "PoseRanged.h"

namespace ab
{
namespace
{
constexpr float kDisc = 14.f;        // the middle of a throwing disc, from the hand

/** A point on the stave: 0 at the grip, 1 at the upper tip and -1 at the lower one, `ahead` cm in front of it. */
Vec3 On(const Forge& f, float u, float ahead = 0.f)
{
	Vec3 top, low, rest;
	if (!BowTips(static_cast<Gear>(f.weapon), top, low, rest)) { return {ahead, 0.f, 0.f}; }
	const Style s = GetRanged(f.weapon).style;
	const float curl = f.weapon == Weapon::StreetShortbow ? 9.f : s == Style::Shortbow ? 13.f : s == Style::Greatbow ? 17.f : 2.5f, k = std::fabs(u);
	return {(top.x - curl) * std::pow(k, 1.55f) + curl * Smooth(0.66f, 1.f, k) + ahead, top.y * u, 0.f};
}
/** One part on each limb, laid outwards along it with its edge to the front. A positive tilt bends it back with the wood. */
void Both(Forge& f, float u, float ahead, float tilt, const std::function<void(Forge&)>& part)
{
	for (const float s : {1.f, -1.f}) { const Vec3 p = On(f, u * s, ahead); f.Place(part, p.x, p.y, s * (90.f + tilt), s > 0.f); }
}
/** Bent wood, bone or wire through a row of points, without a corner at any of them. */
void Bend(Forge& f, Mat m, const std::vector<Vec3>& p, float r0, float r1)
{
	const int n = static_cast<int>(p.size()) - 1, all = n * 4;
	Vec3 last = p.front();
	for (int i = 1; i <= all; ++i)
	{
		const int k = std::min((i - 1) / 4, n - 1);
		const float t = static_cast<float>(i - k * 4) / 4.f, t2 = t * t, t3 = t2 * t;
		const Vec3 &b = p[static_cast<size_t>(k)], &c = p[static_cast<size_t>(k + 1)], &a = p[static_cast<size_t>(std::max(k - 1, 0))], &d = p[static_cast<size_t>(std::min(k + 2, n))];
		const Vec3 at = (b * 2.f + (c - a) * t + (a * 2.f - b * 5.f + c * 4.f - d) * t2 + (b * 3.f - a - c * 3.f + d) * t3) * 0.5f;
		f.b.Tube(m, last, at, Lerp(r0, r1, static_cast<float>(i - 1) / static_cast<float>(all)), Lerp(r0, r1, static_cast<float>(i) / static_cast<float>(all)), 7, false, i == 1 || i == all);
		last = at;
	}
}
/** A half open wing along +X, a fan of feathers towards +Y, with the shorter ones over the arm. */
void Wing(Forge& f, Mat m, Mat arm, float len, float wide, int feathers)
{
	for (int i = 0; i < feathers; ++i)
	{
		// The outermost one reaches furthest and lies on top.
		const float u = static_cast<float>(i) / static_cast<float>(feathers - 1), l = Lerp(len * 0.60f, wide, std::sqrt(u)), w = len * 0.42f / static_cast<float>(feathers) + 0.7f, z = 0.55f - 1.1f * u;
		f.Place([=](Forge& p) { p.Flat(m, {{0.f, -w * 0.7f}, {l * 0.70f, -w}, {l * 0.93f, -w * 0.6f}, {l, 0.f}, {l * 0.88f, w * 0.9f}, {0.f, w * 0.7f}}, 0.2f, z); }, len * Lerp(0.40f, 0.06f, u), 0.f, Lerp(4.f, 96.f, u));
	}
	f.Flat(arm, {{-1.f, -1.2f}, {len * 0.24f, -wide * 0.14f}, {len * 0.50f, -wide * 0.05f}, {len * 0.44f, wide * 0.18f}, {len * 0.24f, wide * 0.34f}, {0.f, wide * 0.36f}}, 0.85f);
}
/** A leaf along +X. */
void Leaf(Forge& f, Mat m, float len, float half, float thick = 0.3f) { f.Flat(m, {{0.f, 0.f}, {len * 0.25f, half * 0.8f}, {len * 0.5f, half}, {len, 0.f}, {len * 0.5f, -half}, {len * 0.25f, -half * 0.8f}}, thick); }
/** A curl of paper, cloth or string hanging from a point and ending in a knot. */
void Tag(Forge& f, const Vec3& at, float len, float wide, Mat m) { f.Flat(m, {{at.x - wide, at.y}, {at.x + wide, at.y}, {at.x + wide * 0.8f, at.y - len}, {at.x, at.y - len * 0.86f}, {at.x - wide * 0.8f, at.y - len}}, 0.18f, at.z); }

// ---- Shortbows ----

void StreetLook(Forge& f)
{
	// Everybody on the street has tied something to it.
	f.Family();
	const struct { float at, len; Mat mat; } tied[] = {{0.58f, 13.f, Mat::ClothRed}, {-0.42f, 9.f, Mat::ClothCream}, {-0.72f, 11.f, Mat::ClothBlue}};
	for (const auto& t : tied) { const Vec3 p = On(f, t.at); f.b.Tube(t.mat, {p.x, p.y - 0.9f, 0.f}, {p.x, p.y + 0.9f, 0.f}, 1.7f, 1.7f, 9, false, true); Tag(f, {p.x + 1.6f, p.y, 0.f}, t.len, 1.5f, t.mat); }
	f.Hoop(Mat::Bronze, On(f, 0.34f).x + 3.5f, On(f, 0.34f).y, 2.8f, 0.5f);
}
void SparrowLook(Forge& f)
{
	// A pair of short brown wings, half open, and roof tiles over the hand.
	f.Family();
	Both(f, 0.16f, 1.2f, -4.f, [](Forge& p) { Wing(p, Mat::Bark, Mat::WoodRed, 34.f, 17.f, 6); });
	for (const float s : {1.f, -1.f}) { const Vec3 t = On(f, s); f.Flat(Mat::Bark, {{t.x - 1.f, t.y}, {t.x + 5.f, t.y + s * 9.f}, {t.x + 1.f, t.y + s * 6.f}, {t.x - 4.f, t.y + s * 9.f}}, 0.4f); }
}
void WickLook(Forge& f)
{
	// A ship's lantern on the upper limb, a coil of wick on the lower one, and a ring in front that the arrow passes.
	f.Family();
	const Vec3 up = On(f, 0.50f, 2.f), low = On(f, -0.52f, 8.f);
	f.Place([](Forge& p) { p.Head(HeadKind::Lantern, 2.f, 8.f); p.Knob(Mat::LanternGlow, {7.5f, 0.f, 0.f}, 3.6f); p.Hoop(p.metal, 16.f, 0.f, 3.f, 0.5f); }, up.x, up.y, 8.f);
	f.b.Tube(f.metal, On(f, 0.50f), {up.x + 3.f, up.y, 0.f}, 1.2f, 1.f, 8, false, true);
	f.Hoop(Mat::Rope, low.x, low.y, 7.f, 1.3f); f.Hoop(Mat::Rope, low.x, low.y, 4.4f, 1.2f);
	f.Spike(Mat::Flame, {low.x + 6.4f, low.y + 1.f, 0.f}, {low.x + 14.f, low.y + 3.f, 0.f}, 1.5f);
	for (const float s : {1.f, -1.f}) { Bend(f, f.metal, {On(f, 0.10f * s, 1.f), {8.f, 9.f * s, 0.f}, {14.f, 6.5f * s, 0.f}}, 0.8f, 0.6f); f.Spike(Mat::Flame, {14.f, 6.5f * s, 0.f}, {21.f, 8.f * s, 0.f}, 1.3f); }
	f.Hoop(f.metal, 14.f, 0.f, 6.5f, 0.55f, true);
}
void ChoirLook(Forge& f)
{
	// A lyre: two horns in front of the limbs with strings between, and a bell on each and one at the foot.
	f.Family();
	for (const float s : {1.f, -1.f})
	{
		const std::vector<Vec3> horn{On(f, 0.14f * s, 1.f), {10.f, 11.f * s, 0.f}, {20.f, 18.f * s, 0.f}, {23.f, 27.f * s, 0.f}, {18.f, 36.f * s, 0.f}, {19.f, 45.f * s, 0.f}, {25.f, 50.f * s, 0.f}};
		Bend(f, Mat::Ivory, horn, 1.5f, 0.9f);
		for (const float u : {0.38f, 0.52f, 0.66f}) { const Vec3 a = On(f, u * s, 0.6f); f.b.Tube(Mat::Steel, a, {20.f, a.y + 2.f * s, 0.f}, 0.28f, 0.28f, 5, false, false); }
		f.Place([](Forge& p) { p.Head(HeadKind::Bell, 1.f, 5.f); }, 25.f, 50.f * s, s > 0.f ? 60.f : -60.f);
	}
	const Vec3 foot = On(f, -1.f);
	f.Place([](Forge& p) { p.Head(HeadKind::Bell, 1.f, 5.5f); }, foot.x, foot.y, -100.f);
}
void FisherLook(Forge& f)
{
	// The bird sits on the upper limb: head, long beak and one blue wing. Its short tail is the lower tip.
	f.Family();
	const Vec3 top = On(f, 0.94f, 3.f), low = On(f, -0.80f);
	f.Dish(Mat::ClothTeal, top.x, top.y, 6.6f, 2.6f);
	f.Flat(Mat::Ink, {{top.x + 4.f, top.y + 2.6f}, {top.x + 28.f, top.y - 1.4f}, {top.x + 4.f, top.y - 2.4f}}, 0.8f);
	f.Flat(Mat::PorcelainBlue, {{top.x - 1.f, top.y + 5.f}, {top.x - 12.f, top.y + 12.f}, {top.x - 9.f, top.y + 6.f}, {top.x - 13.f, top.y + 5.f}, {top.x - 5.f, top.y + 1.f}}, 0.5f);
	f.Knob(Mat::Ivory, {top.x + 2.4f, top.y + 1.6f, 2.4f}, 1.f);
	const Vec3 at = On(f, 0.74f, 2.f);
	f.Place([](Forge& p) { Wing(p, Mat::ClothBlue, Mat::WoodRed, 40.f, 17.f, 7); }, at.x, at.y, -82.f);
	f.Flat(Mat::ClothBlue, {{low.x, low.y + 6.f}, {low.x + 8.f, low.y}, {low.x + 7.f, low.y - 13.f}, {low.x + 2.f, low.y - 9.f}, {low.x - 1.f, low.y - 13.f}}, 0.4f);
}
void TernLook(Forge& f)
{
	// Long white wings with black points, longer than the bow itself, and a forked tail at the hand.
	f.Family();
	Both(f, 0.10f, 1.6f, -16.f, [](Forge& p)
	{
		p.Flat(Mat::Porcelain, {{0.f, 0.f}, {22.f, -3.4f}, {44.f, -1.f}, {60.f, 6.f}, {42.f, 4.6f}, {22.f, 6.f}, {6.f, 7.f}}, 0.45f);
		p.Flat(Mat::Ink, {{48.f, 0.6f}, {68.f, 10.f}, {50.f, 5.6f}}, 0.6f);
		p.Spike(Mat::Steel, {0.f, 0.f, 0.f}, {46.f, -1.6f, 0.f}, 0.9f);
	});
}

// ---- Longbows ----

void YewLook(Forge& f)
{
	// A sprig with its berries still grows from the stave.
	f.Family();
	for (const float u : {0.44f, 0.52f, 0.60f, -0.50f, -0.58f}) 
	{
		const Vec3 p = On(f, u, 0.6f);
		const float s = u > 0.f ? 1.f : -1.f;
		for (int k = 0; k < 4; ++k) { const float a = (20.f + 18.f * static_cast<float>(k)) * kDeg; f.Spike(Mat::Needles, p, {p.x + std::cos(a) * 10.f, p.y + s * std::sin(a) * 10.f, k % 2 ? 1.2f : -1.2f}, 0.8f); }
		f.b.Tube(Mat::Bark, p, {p.x + 3.4f, p.y - s, 0.f}, 0.4f, 0.3f, 5, false, true); f.Knob(Mat::LanternRed, {p.x + 4.f, p.y - 1.2f * s, 0.f}, 1.2f);
	}
}
void PineLook(Forge& f)
{
	// A branch that was never quite finished: needles all along it, and cones at the ends.
	f.Family();
	for (const float s : {1.f, -1.f})
	{
		for (int i = 0; i < 7; ++i)
		{
			const float u = 0.20f + 0.105f * static_cast<float>(i);
			const Vec3 p = On(f, u * s, 0.8f);
			for (int k = 0; k < 4; ++k) { const float a = (12.f + 24.f * static_cast<float>(k)) * kDeg; f.Spike(Mat::Needles, p, {p.x + std::cos(a) * 14.f, p.y + s * std::sin(a) * 14.f, k % 2 ? 1.6f : -1.6f}, 0.9f); }
		}
		const Vec3 e = On(f, 0.96f * s, 3.f);
		f.b.Ball(Mat::Bark, {e.x + 1.f, e.y, 0.f}, {3.2f, 5.f, 3.2f}, 9, 7);
	}
	f.Hoop(Mat::DeadBark, On(f, -0.12f).x + 3.f, On(f, -0.12f).y, 2.6f, 1.f);
}
void KiteLook(Forge& f)
{
	// The kite is spread over the upper limb. Its tail runs down the lower one, a bow of cloth at every knot.
	f.Family();
	const Vec3 a = On(f, 0.10f, 1.f), m = On(f, 0.42f), e = On(f, 0.86f, 1.f);
	f.Flat(Mat::PaperLit, {{a.x, a.y}, {30.f, m.y + 4.f}, {e.x, e.y}, {m.x, m.y}}, 0.2f);
	f.Flat(Mat::LanternRed, {{m.x + 5.f, m.y - 5.f}, {19.f, m.y + 3.f}, {m.x + 3.f, m.y + 14.f}}, 0.35f);
	f.Spike(f.metal, m, {31.f, m.y + 4.f, 0.f}, 0.9f); f.b.Tube(f.metal, a, {30.f, m.y + 4.f, 0.f}, 0.5f, 0.5f, 6, false, true); f.b.Tube(f.metal, {30.f, m.y + 4.f, 0.f}, e, 0.5f, 0.5f, 6, false, true);
	Vec3 last = On(f, -0.10f, 2.f);
	for (int i = 1; i <= 5; ++i)
	{
		const float u = -0.10f - 0.15f * static_cast<float>(i);
		const Vec3 p = On(f, u, i % 2 ? 15.f : 8.f);
		f.b.Tube(Mat::Rope, last, p, 0.5f, 0.5f, 5, false, false);
		f.Flat(i % 2 ? Mat::LanternRed : Mat::Flame, {{p.x - 6.f, p.y + 3.2f}, {p.x, p.y}, {p.x + 6.f, p.y + 3.2f}, {p.x + 6.f, p.y - 3.2f}, {p.x, p.y}, {p.x - 6.f, p.y - 3.2f}}, 0.25f);
		last = p;
	}
}
void DraftLook(Forge& f)
{
	// Two wind wheels, one turning each way, and long ribbons that never hang still.
	f.Family();
	for (const float s : {1.f, -1.f})
	{
		const Vec3 p = On(f, 0.46f * s, 14.f), at = On(f, 0.46f * s);
		f.b.Tube(f.metal, at, p, 0.9f, 0.7f, 7, false, true);
		f.Teeth(Mat::PorcelainBlue, p.x, p.y, 3.6f, 6, 12.f, 32.f * s); f.Dish(Mat::Gold, p.x, p.y, 3.8f, 1.6f);
		const Vec3 e = On(f, 0.92f * s, 1.f);
		Bend(f, Mat::ClothTeal, {e, {e.x + 8.f, e.y - 5.f * s, 0.f}, {e.x + 14.f, e.y + 1.f * s, 0.f}, {e.x + 23.f, e.y - 6.f * s, 0.f}, {e.x + 31.f, e.y - 1.f * s, 0.f}}, 1.4f, 0.5f);
	}
}
void RookLook(Forge& f)
{
	// Somebody has built in the upper limb. The bird itself looks out below.
	f.Family();
	const Vec3 c = On(f, 0.46f, 8.f), h = On(f, -0.40f, 9.f);
	for (int i = 0; i < 18; ++i)
	{
		const float a = 137.5f * static_cast<float>(i) * kDeg, q = a + 1.9f, r = 9.f + 2.5f * std::sin(static_cast<float>(i) * 2.3f);
		f.b.Tube(i % 3 ? Mat::Bark : Mat::DeadBark, {c.x + std::cos(a) * r, c.y + std::sin(a) * r * 1.25f, 1.5f - 0.2f * static_cast<float>(i)}, {c.x + std::cos(q) * r * 1.25f, c.y + std::sin(q) * r, 0.2f * static_cast<float>(i) - 1.5f}, 0.75f, 0.45f, 5, false, true);
	}
	for (const Vec2 e : {Vec2{-2.f, 3.f}, Vec2{2.6f, 0.f}, Vec2{-1.6f, -3.4f}}) { f.b.Ball(Mat::PorcelainBlue, {c.x + e.x, c.y + e.y, 0.6f}, {2.4f, 3.f, 2.4f}, 9, 7); }
	f.Dish(Mat::Ink, h.x, h.y, 6.f, 2.6f); f.Flat(Mat::ArmorDark, {{h.x + 4.f, h.y + 3.f}, {h.x + 20.f, h.y - 3.f}, {h.x + 4.f, h.y - 3.4f}}, 0.9f); f.Knob(Mat::Gold, {h.x + 2.f, h.y + 1.4f, 2.4f}, 0.9f);
	f.b.Ball(Mat::Ink, {h.x - 5.f, h.y - 8.f, 0.f}, {6.f, 9.f, 4.f}, 12, 9);
	f.Place([](Forge& p) { Wing(p, Mat::Ink, Mat::ArmorDark, 38.f, 13.f, 6); }, h.x - 5.f, h.y - 6.f, -98.f);
}
void WitnessLook(Forge& f)
{
	// An open eye above, and below the sworn statements, each under its own seal.
	f.Family();
	const Vec3 e = On(f, 0.44f, 13.f), at = On(f, 0.44f);
	std::vector<Vec2> lid;
	for (int i = 0; i <= 10; ++i) { const float u = static_cast<float>(i) / 10.f; lid.push_back({e.x + 9.f * std::sin(u * kPi), e.y - 17.f + 34.f * u}); }
	for (int i = 9; i > 0; --i) { const float u = static_cast<float>(i) / 10.f; lid.push_back({e.x - 9.f * std::sin(u * kPi), e.y - 17.f + 34.f * u}); }
	f.Flat(Mat::Ivory, lid, 0.5f); f.Hoop(Mat::Ink, e.x, e.y, 6.f, 1.1f); f.Dish(Mat::Mirror, e.x, e.y, 5.f, 2.2f); f.b.Tube(f.metal, at, {e.x - 7.f, e.y, 0.f}, 1.f, 0.8f, 7, false, true);
	const Vec3 r = On(f, -0.14f);
	Bend(f, f.metal, {r, {r.x + 12.f, r.y + 0.6f, 0.f}, {r.x + 25.f, r.y - 1.f, 0.f}}, 0.9f, 0.6f);
	for (int i = 0; i < 4; ++i)
	{
		const float x = r.x + 5.f + 5.6f * static_cast<float>(i), l = i % 2 ? 24.f : 36.f - 3.f * static_cast<float>(i);
		Tag(f, {x, r.y, 0.4f * static_cast<float>(i % 2)}, l, 2.5f, Mat::ClothCream); f.Dish(Mat::RobeRed, x, r.y - l + 6.f, 2.2f, 1.f);
	}
}

// ---- Greatbows ----

void ShadeLook(Forge& f)
{
	// The sun stands behind the hand. Both ends are night.
	f.Family();
	for (const float s : {1.f, -1.f})
	{
		std::vector<Vec3> arc;
		for (int i = 0; i <= 6; ++i) { const float a = (20.f + 13.f * static_cast<float>(i)) * kDeg * s; arc.push_back({std::cos(a) * 17.f - 1.f, std::sin(a) * 17.f, 0.f}); }
		Bend(f, Mat::Gold, arc, 1.3f, 1.3f);
		for (int i = 0; i < 5; ++i) { const float a = (24.f + 17.f * static_cast<float>(i)) * kDeg * s, w = 5.f * kDeg, r = i % 2 ? 30.f : 38.f; const auto P = [](float q, float d) { return Vec2{std::cos(q) * d - 1.f, std::sin(q) * d}; }; f.Flat(Mat::Gold, {P(a - w, 18.f), P(a + w, 18.f), P(a, r)}, 0.8f); }
		const Vec3 e = On(f, 0.74f * s, -1.f);
		f.Place([](Forge& p) { p.metal = Mat::Ink; p.Head(HeadKind::Crescent, 0.f, 14.f, 1.f); p.b.Tube(Mat::Ink, {1.f, 0.f, 0.f}, {13.f, 0.f, 0.f}, 0.5f, 0.4f, 6, false, true); p.Knob(Mat::SpiritGold, {14.f, 0.f, 0.f}, 2.2f); }, e.x, e.y, 0.f);
	}
}
void ShoreLook(Forge& f)
{
	// A galley: oars along both limbs, a prow at the hand and a lamp at the masthead.
	f.Family();
	for (const float s : {1.f, -1.f})
	{
		for (int i = 0; i < 4; ++i)
		{
			const Vec3 p = On(f, (0.26f + 0.16f * static_cast<float>(i)) * s, 0.6f);
			f.Place([](Forge& q) { q.b.Tube(q.wood, {-4.f, 0.f, 0.f}, {19.f, 0.f, 0.f}, 0.7f, 0.6f, 6, false, true); q.Flat(Mat::PorcelainBlue, {{17.f, -1.f}, {21.f, -2.8f}, {31.f, -2.2f}, {33.f, 0.f}, {31.f, 2.2f}, {21.f, 2.8f}, {17.f, 1.f}}, 0.5f); }, p.x, p.y, 26.f * s);
		}
		Bend(f, Mat::Porcelain, {On(f, 0.05f * s, 3.f), {11.f, 8.5f * s, 0.f}, {20.f, 7.f * s, 0.f}, {27.f, 11.f * s, 0.f}}, 1.5f, 0.6f);
	}
	const Vec3 e = On(f, 1.f);
	f.Place([](Forge& p) { p.Head(HeadKind::Lantern, 1.f, 5.f); p.Knob(Mat::LanternGlow, {4.6f, 0.f, 0.f}, 2.3f); }, e.x, e.y, 84.f);
}

// ---- Crossbows ----

void WatchLook(Forge& f)
{
	// The watchman's bell hangs under the lock, and his number is on the butt.
	f.Family();
	f.Place([](Forge& p) { p.trim = Mat::Bronze; p.Head(HeadKind::Bell, 0.f, 5.f); }, -12.f, -1.6f, -90.f);
	f.Flat(Mat::Bronze, {{-34.f, 2.f}, {-24.f, 2.f}, {-24.f, 6.5f}, {-34.f, 6.5f}}, 0.4f); f.Hoop(Mat::Bronze, 20.f, 5.f, 3.f, 0.6f);
}
void HindLook(Forge& f)
{
	// Antlers in front of the prod, and at the butt the white tail that is the last one sees of her.
	f.Family();
	for (const float s : {1.f, -1.f})
	{
		const std::vector<Vec3> beam{{39.f, 5.f * s, 0.5f}, {48.f, 12.f * s, 0.5f}, {54.f, 21.f * s, 0.5f}, {62.f, 27.f * s, 0.5f}, {74.f, 28.f * s, 0.5f}};
		Bend(f, Mat::Mask, beam, 1.8f, 0.7f);
		f.Spike(Mat::Mask, beam[1], {60.f, 9.f * s, 0.5f}, 1.4f); f.Spike(Mat::Mask, beam[2], {54.f, 33.f * s, 0.5f}, 1.3f); f.Spike(Mat::Mask, beam[3], {66.f, 38.f * s, 0.5f}, 1.1f); f.Spike(Mat::Mask, beam[3], {72.f, 19.f * s, 0.5f}, 1.1f);
	}
	f.Flat(Mat::Ivory, {{-37.f, 3.f}, {-46.f, 7.f}, {-56.f, 2.f}, {-50.f, 0.f}, {-56.f, -3.f}, {-46.f, -7.f}, {-37.f, -3.f}}, 1.2f);
	f.Streamer(20.f, -2.f, 22.f, 1.6f, Mat::ClothRed);
}
void BroadLook(Forge& f)
{
	// Two bows one behind the other, a ram across the front, and the ports of a warship along the stock.
	f.Family();
	for (const float s : {1.f, -1.f})
	{
		Bend(f, Mat::Steel, {{20.f, 1.f * s, 1.4f}, {19.f, 11.f * s, 1.4f}, {15.f, 20.f * s, 1.4f}, {10.f, 27.f * s, 1.4f}}, 1.8f, 0.9f);
		f.Flat(f.wood, {{42.f, 8.f * s}, {48.f, 8.f * s}, {50.f, 27.f * s}, {43.f, 30.f * s}}, 1.5f); f.Flat(f.metal, {{47.f, 9.f * s}, {51.f, 9.f * s}, {53.f, 26.f * s}, {49.f, 27.f * s}}, 1.9f);
		f.b.Tube(Mat::Steel, {35.f, 11.f * s, 1.f}, {44.f, 12.f * s, 0.f}, 0.9f, 0.9f, 7, false, true); f.b.Tube(Mat::Steel, {29.f, 25.f * s, 1.f}, {45.f, 25.f * s, 0.f}, 0.9f, 0.9f, 7, false, true);
		for (const float y : {13.f, 19.f, 25.f}) { f.Knob(Mat::Bronze, {48.5f, y * s, 1.9f}, 1.1f); }
		for (int i = 0; i < 3; ++i) { const float x = -30.f + 9.f * static_cast<float>(i); f.b.Tube(Mat::ArmorDark, {x, 1.5f * s, -2.f}, {x, 9.f * s, -2.f}, 2.1f, 2.4f, 10, false, true); }
	}
}
void HoarLook(Forge& f)
{
	// Icicles have grown along the prod, longest in the middle, and frost along the stock.
	f.Family();
	for (const float s : {1.f, -1.f})
	{
		for (int i = 0; i < 6; ++i) { const float u = 0.22f + 0.145f * static_cast<float>(i), y = 33.f * u * s, x = 37.f - 9.f * std::pow(u, 1.7f); f.Spike(Mat::Ice, {x, y, 1.4f}, {x + 30.f - 3.8f * static_cast<float>(i), y + 1.5f * s, 1.4f}, 2.3f - 0.18f * static_cast<float>(i)); }
		for (int i = 0; i < 4; ++i) { const float x = -32.f + 9.f * static_cast<float>(i); f.Spike(Mat::Ice, {x, 1.f * s, 0.f}, {x - 5.f, (10.f - static_cast<float>(i)) * s, 0.f}, 1.7f); }
	}
}
void OasisLook(Forge& f)
{
	// Two gourds of water beside the lock, a hose to the groove, and at the butt a palm.
	f.Family();
	for (const float s : {1.f, -1.f})
	{
		f.b.Ball(Mat::PorcelainBlue, {-6.f, 11.f * s, 0.f}, {10.f, 7.6f, 7.f}, 16, 11); f.b.Ball(Mat::PorcelainBlue, {7.f, 9.5f * s, 0.f}, {5.f, 4.4f, 4.4f}, 12, 9);
		f.b.Tube(Mat::Gold, {1.6f, 10.f * s, 0.f}, {3.6f, 10.f * s, 0.f}, 4.4f, 4.4f, 12, false, true); Bend(f, Mat::Leather, {{11.f, 9.f * s, 0.f}, {18.f, 8.f * s, 0.5f}, {24.f, 3.f * s, 1.f}}, 1.f, 0.9f);
	}
	for (int i = 0; i < 5; ++i) { f.Place([](Forge& p) { p.Flat(Mat::ClothTeal, {{0.f, 0.f}, {8.f, 3.4f}, {13.f, 2.f}, {17.f, 3.f}, {26.f, -1.f}, {15.f, -1.4f}, {7.f, -2.f}}, 0.35f); }, -36.f, 0.f, 180.f + 34.f * (static_cast<float>(i) - 2.f), i > 2); }
}
void TetherLook(Forge& f)
{
	// A winch as wide as a hand is long, with its wire over a pulley at either end of the prod.
	f.Family();
	Vec3 top, low, rest;
	BowTips(static_cast<Gear>(f.weapon), top, low, rest);
	f.Hoop(f.metal, -20.f, 0.f, 12.f, 1.1f); f.Dish(Mat::LanternRed, -20.f, 0.f, 6.5f, 4.6f);
	for (int i = 0; i < 6; ++i) { const float a = (60.f * static_cast<float>(i) + 30.f) * kDeg; f.b.Tube(f.wood, {-20.f + 5.f * std::cos(a), 5.f * std::sin(a), 3.f}, {-20.f + 17.f * std::cos(a), 17.f * std::sin(a), 1.f}, 0.9f, 1.2f, 7, false, true); }
	for (const Vec3& e : {top, low})
	{
		const float s = e.y > 0.f ? 1.f : -1.f;
		f.Hoop(f.metal, e.x + 6.f, e.y, 5.5f, 1.1f); f.Dish(Mat::Lava, e.x + 6.f, e.y, 2.2f, 1.8f);
		f.b.Tube(Mat::Steel, {e.x + 6.f, e.y + 5.5f * s, 2.4f}, {-16.f, 11.f * s, 2.4f}, 0.42f, 0.42f, 5, false, false);
	}
}

// ---- Slings and the dart tube ----

float Cradle(const Forge& f) { return CradleOf(static_cast<Gear>(f.weapon)).x; }
void ShepherdLook(Forge& f)
{
	// The bell of the sheep that always wandered off.
	f.Family();
	f.Place([](Forge& p) { p.trim = Mat::Bronze; p.Head(HeadKind::Bell, 1.f, 3.4f); }, -3.f, -1.f, -100.f);
	f.Knob(Mat::ClothCream, {-5.f, 2.6f, 0.f}, 2.2f); f.Knob(Mat::ClothCream, {-7.f, 0.6f, 0.f}, 1.8f);
}
void NestLook(Forge& f)
{
	// The nest is the cradle, with the pods still in it.
	f.Family();
	const float x = Cradle(f);
	for (int i = 0; i < 20; ++i) { const float a = 137.5f * static_cast<float>(i) * kDeg, q = a + 1.5f, r = 11.5f + 1.5f * std::sin(static_cast<float>(i) * 1.7f); f.b.Tube(i % 3 ? Mat::Bark : Mat::Sand, {x + std::cos(a) * r, std::sin(a) * r, 1.2f}, {x + std::cos(q) * r * 1.2f, std::sin(q) * r * 1.2f, -1.2f}, 0.7f, 0.4f, 5, false, true); }
	for (int i = 0; i < 5; ++i) { const float a = 72.f * static_cast<float>(i) * kDeg; f.b.Ball(i % 2 ? Mat::RobeRed : Mat::Ivory, {x + 6.f * std::cos(a), 6.f * std::sin(a), 3.4f}, {3.2f, 3.2f, 3.2f}, 9, 7); }
	for (const float s : {1.f, -1.f}) { f.Place([](Forge& p) { Leaf(p, Mat::ClothTeal, 13.f, 2.6f); }, x - 26.f, 1.5f * s, 38.f * s); }
}
void FinchLook(Forge& f)
{
	// A fire basket, and in the basket something that would like to fly.
	f.Family();
	const float x = Cradle(f);
	for (int i = 0; i < 6; ++i) { const float a = (60.f * static_cast<float>(i) + 30.f) * kDeg, y = std::cos(a) * 7.f, z = std::sin(a) * 7.f; Bend(f, Mat::ArmorDark, {{x - 9.f, y * 0.3f, z * 0.3f}, {x - 4.f, y, z}, {x + 6.f, y, z}, {x + 12.f, y * 0.4f, z * 0.4f}}, 0.7f, 0.6f); }
	f.Hoop(Mat::ArmorDark, x - 4.f, 0.f, 7.f, 0.7f, true); f.Hoop(Mat::ArmorDark, x + 6.f, 0.f, 7.f, 0.7f, true);
	f.Knob(Mat::Lava, {x + 1.f, 0.f, 0.f}, 4.6f);
	for (const float a : {-40.f, -14.f, 12.f, 38.f}) { f.Spike(Mat::Flame, {x + 7.f, a * 0.08f, 0.f}, {x + 7.f + std::cos(a * kDeg) * (17.f - std::fabs(a) * 0.12f), std::sin(a * kDeg) * 17.f, 0.f}, 1.8f); }
	for (const float s : {1.f, -1.f}) { f.Place([](Forge& p) { Wing(p, Mat::Ink, Mat::ArmorDark, 19.f, 8.f, 5); }, x - 3.f, 6.f * s, 90.f * s + 20.f * s, s < 0.f); }
}
void SaltLook(Forge& f)
{
	// A sack of coarse salt, tied off, and crusts of it along both cords.
	f.Family();
	const float x = Cradle(f);
	f.b.Ball(Mat::ClothCream, {x + 1.f, 0.f, 0.f}, {10.f, 11.5f, 7.f}, 18, 12); f.b.Tube(Mat::Rope, {x + 9.f, 0.f, 0.f}, {x + 12.f, 0.f, 0.f}, 3.6f, 3.2f, 12, false, true);
	f.Flat(Mat::ClothCream, {{x + 12.f, 2.6f}, {x + 20.f, 8.f}, {x + 17.f, 1.f}, {x + 21.f, -2.f}, {x + 17.f, -7.f}, {x + 12.f, -2.6f}}, 0.8f);
	for (int i = 0; i < 6; ++i) { const float s = i % 2 ? -1.f : 1.f, at = 7.f + 4.6f * static_cast<float>(i); f.b.Bevel(Mat::Ice, {at, 2.f * s, 0.f}, {1.6f, 2.2f, 1.6f}, {0.f, 30.f * static_cast<float>(i), 0.f}, 0.3f); }
}
void SeedLook(Forge& f)
{
	// A pod that has begun to open, and the first leaves on the cords.
	f.Family();
	const float x = Cradle(f);
	for (const float s : {1.f, -1.f})
	{
		f.Flat(Mat::WoodRed, {{x - 12.f, 0.6f * s}, {x - 6.f, 6.5f * s}, {x + 4.f, 9.5f * s}, {x + 15.f, 7.f * s}, {x + 24.f, 5.f * s}, {x + 15.f, 3.4f * s}, {x + 4.f, 3.f * s}}, 1.5f);
		for (const float at : {10.f, 19.f, 28.f}) { f.Place([](Forge& p) { Leaf(p, Mat::ClothTeal, 10.f, 2.7f); }, at, 1.f * s, 52.f * s); }
		Bend(f, Mat::ClothTeal, {{x + 14.f, 0.5f * s, 0.f}, {x + 20.f, 1.f * s, 1.f}, {x + 26.f, -1.5f * s, 1.f}}, 0.6f, 0.4f);
	}
	for (int i = 0; i < 4; ++i) { f.Knob(Mat::Ivory, {x - 3.f + 5.f * static_cast<float>(i), 0.f, 0.8f}, 2.4f - 0.2f * static_cast<float>(i)); }
}
void GullLook(Forge& f)
{
	// Wings in the shape everybody draws first, and a flat stone between them.
	f.Family();
	const float x = Cradle(f);
	for (const float s : {1.f, -1.f})
	{
		f.Flat(Mat::Porcelain, {{x + 6.f, 1.5f * s}, {x + 9.f, 10.f * s}, {x + 3.f, 20.f * s}, {x - 9.f, 33.f * s}, {x - 3.f, 20.f * s}, {x - 2.f, 11.f * s}, {x - 5.f, 3.f * s}}, 0.5f);
		f.Flat(Mat::Ink, {{x - 3.4f, 26.f * s}, {x - 14.f, 38.f * s}, {x - 6.f, 25.f * s}}, 0.7f);
	}
	f.Dish(Mat::Rock, x + 2.f, 0.f, 6.f, 2.6f); f.Flat(Mat::Gold, {{x + 7.f, 1.6f}, {x + 15.f, 0.f}, {x + 7.f, -1.6f}}, 0.7f);
}
void MinnowLook(Forge& f)
{
	// The tube is the fish: a tail at his mouth, fins, and small silver scales.
	f.Family();
	f.Flat(Mat::Steel, {{-12.f, 0.f}, {-25.f, 9.f}, {-20.f, 0.f}, {-25.f, -9.f}}, 0.4f);
	f.Flat(Mat::ClothTeal, {{20.f, 1.f}, {26.f, 9.f}, {30.f, 7.f}, {36.f, 7.5f}, {42.f, 1.f}}, 0.35f); f.Flat(Mat::ClothTeal, {{28.f, -1.f}, {30.f, -7.f}, {38.f, -1.f}}, 0.35f); f.Flat(Mat::ClothTeal, {{54.f, -1.f}, {54.f, -8.f}, {64.f, -1.f}}, 0.35f);
	for (int i = 0; i < 8; ++i) { f.b.Ball(Mat::Steel, {18.f + 6.f * static_cast<float>(i), i % 2 ? 1.f : -1.f, 1.2f}, {2.4f, 1.f, 0.6f}, 8, 5); }
	f.Flat(Mat::Steel, {{74.f, 1.4f}, {80.f, 4.6f}, {88.f, 2.2f}, {83.f, 1.2f}}, 0.6f); f.Flat(Mat::Steel, {{74.f, -1.4f}, {80.f, -4.f}, {87.f, -2.4f}, {83.f, -1.2f}}, 0.6f); f.Knob(Mat::Ink, {78.f, 2.6f, 1.f}, 1.f);
}

// ---- Throwing knives ----

void CourierLook(Forge& f)
{
	// A letter that still has to be delivered.
	f.Family();
	f.Flat(Mat::ClothCream, {{-23.f, 3.6f}, {-12.f, 3.6f}, {-12.f, -3.6f}, {-23.f, -3.6f}}, 0.25f); f.Dish(Mat::RobeRed, -17.5f, 0.f, 1.7f, 0.7f);
}
void StarLook(Forge& f)
{
	const float x = 8.f;
	std::vector<Vec2> o;
	for (int i = 0; i < 8; ++i) { const float a = 45.f * static_cast<float>(i) * kDeg, r = i % 2 ? 4.2f : i % 4 ? 13.f : 15.f; o.push_back({x + std::cos(a) * r, std::sin(a) * r}); }
	f.Flat(Mat::Steel, o, 0.45f);
	f.Dish(f.trim, x, 0.f, 4.f, 1.1f, 2.f); for (int i = 0; i < 4; ++i) { const float a = (45.f + 90.f * static_cast<float>(i)) * kDeg; f.Spike(f.metal, {x + std::cos(a) * 3.f, std::sin(a) * 3.f, 0.f}, {x + std::cos(a) * 8.4f, std::sin(a) * 8.4f, 0.f}, 0.8f); }
}
void FlotsamLook(Forge& f)
{
	// Driftwood, two floats from a net, and a blade like a flounder.
	f.Grip(-8.f, 3.f, 1.3f);
	for (const float x : {-11.f, -4.f}) { f.b.Ball(x < -8.f ? Mat::LanternRed : Mat::Ivory, {x, 0.f, 0.f}, {3.6f, 5.f, 3.6f}, 12, 9); }
	f.Flat(Mat::Steel, {{3.f, 1.f}, {7.f, 6.f}, {13.f, 7.2f}, {18.f, 4.f}, {23.f, 0.f}, {18.f, -3.2f}, {13.f, -4.f}, {8.f, -3.f}, {3.f, -1.f}}, 0.4f);
	f.Rope({-13.f, 0.f, 0.f}, {-24.f, -5.f, 0.f}, 3.f, 0.45f); f.Hoop(Mat::Rope, -26.f, -6.f, 2.4f, 0.5f);
}
void LoomLook(Forge& f)
{
	// A weaver's shuttle, pointed at both ends, with the thread wound in its middle.
	for (const float s : {1.f, -1.f}) { f.Flat(f.wood, {{-13.f, 0.f}, {-8.f, 3.4f * s}, {0.f, 5.4f * s}, {8.f, 5.4f * s}, {16.f, 3.4f * s}, {21.f, 0.f}, {15.f, 0.6f * s}, {9.f, 3.2f * s}, {-1.f, 3.2f * s}, {-7.f, 0.6f * s}}, 1.1f); }
	f.Spike(Mat::Steel, {16.f, 0.f, 0.f}, {27.f, 0.f, 0.f}, 1.5f); f.Spike(Mat::Steel, {-9.f, 0.f, 0.f}, {-19.f, 0.f, 0.f}, 1.3f);
	f.b.Tube(Mat::ClothTeal, {-3.f, 0.f, 0.f}, {11.f, 0.f, 0.f}, 1.7f, 1.7f, 10, false, true);
	for (int i = 0; i < 6; ++i) { const float x = -2.f + 2.2f * static_cast<float>(i); f.b.Tube(Mat::ClothTeal, {x, 0.f, 0.f}, {x + 1.4f, 0.f, 0.f}, 2.3f, 2.3f, 10, false, true); }
	f.Rope({-2.f, 2.f, 1.f}, {-26.f, 7.f, 0.f}, 4.f, 0.35f, Mat::ClothTeal);
}
void GlassLook(Forge& f)
{
	// Nobody forged this. It broke off something, and a strip of cloth makes it a knife.
	f.Flat(Mat::Basalt, {{-9.f, -1.6f}, {1.f, -3.f}, {5.f, -6.f}, {12.f, -4.4f}, {15.f, -6.6f}, {24.f, 1.6f}, {15.f, 1.8f}, {12.f, 6.8f}, {5.f, 4.f}, {-1.f, 2.6f}, {-10.f, 1.4f}}, 0.8f);
	f.Flat(Mat::Mirror, {{4.f, -2.f}, {11.f, -2.8f}, {20.f, 0.6f}, {12.f, 1.f}, {9.f, 4.f}}, 1.05f);
	for (const Vec2 c : {Vec2{7.f, -3.6f}, Vec2{13.4f, -2.6f}, Vec2{12.f, 4.f}, Vec2{5.4f, 1.8f}}) { f.Dish(Mat::ArmorDark, c.x, c.y, 1.7f, 0.95f); }
	f.b.Tube(Mat::ClothGrey, {-9.f, 0.f, 0.f}, {-0.6f, 0.f, 0.f}, 2.2f, 2.6f, 9, false, true);
	for (int i = 0; i < 3; ++i) { const float x = -8.2f + 2.6f * static_cast<float>(i); f.b.Tube(Mat::ClothCream, {x, -0.4f, 0.f}, {x + 1.2f, 0.4f, 0.f}, 2.7f, 2.8f, 10, false, true); } f.trim = Mat::Steel; f.Tassel(-8.f, 9.f, Mat::ClothGrey);
}
void MournerLook(Forge& f)
{
	// A needle with a bell for a pommel. The bell has no tongue, and the ribbon is black.
	f.Grip(-6.f, 3.f, 1.f);
	Edge e; e.from = 4.f; e.length = 21.f; e.wide = 1.1f; e.end = 0.6f; e.thick = 0.6f; e.both = true;
	f.Blade(e, Mat::Steel);
	f.Flat(f.metal, {{2.6f, 0.f}, {4.4f, 0.f}, {2.6f, 6.4f}, {-1.4f, 8.4f}, {0.4f, 5.f}}, 0.7f); f.Flat(f.metal, {{2.6f, 0.f}, {4.4f, 0.f}, {2.6f, -6.4f}, {-1.4f, -8.4f}, {0.4f, -5.f}}, 0.7f);
	f.Place([](Forge& p) { p.trim = Mat::ArmorDark; p.metal = Mat::Ink; p.Head(HeadKind::Bell, 0.f, 5.2f); }, -6.4f, 0.f, 180.f);
	f.Streamer(-9.f, -3.f, 20.f, 1.3f, Mat::Ink); f.Streamer(-12.f, -3.f, 13.f, 1.1f, Mat::Ink);
}
void CraneLook(Forge& f)
{
	const Mat m = Mat::Porcelain;
	f.Flat(m, {{-7.f, 0.f}, {2.f, 2.8f}, {11.f, 0.f}, {2.f, -2.8f}}, 1.f);
	for (const float s : {1.f, -1.f}) { f.Flat(m, {{0.f, 1.f * s}, {10.f, 1.f * s}, {4.f, 9.f * s}, {-7.f, 19.f * s}}, 0.35f); f.Flat(Mat::Steel, {{-0.6f, 1.6f * s}, {-7.6f, 19.6f * s}, {-3.f, 9.f * s}}, 0.5f); }
	f.Flat(m, {{8.f, 1.2f}, {19.f, 6.6f}, {21.f, 5.4f}, {10.f, -1.f}}, 0.45f); f.Flat(Mat::LanternRed, {{18.4f, 6.8f}, {26.f, 1.6f}, {20.6f, 4.6f}}, 0.6f);
	f.Flat(m, {{-5.f, 1.f}, {-19.f, 5.f}, {-6.f, -1.f}}, 0.45f);
	// The folds, and the red thread it hung from.
	for (const float s : {1.f, -1.f}) { for (const Vec2 e : {Vec2{-5.f, 15.f}, Vec2{1.f, 11.f}, Vec2{4.4f, 7.6f}}) { f.b.Tube(Mat::ClothGrey, {4.f, 1.4f * s, 0.5f}, {e.x, e.y * s, 0.35f}, 0.28f, 0.16f, 5, false, false); } }
	f.Rope({-1.f, 0.f, 1.f}, {-22.f, -9.f, 0.f}, 4.f, 0.32f, Mat::ClothRed); f.Knob(Mat::Gold, {-22.f, -9.f, 0.f}, 1.2f);
}

// ---- Discs. The hand holds the rim at 0 ----

/** Where the hand goes. */
void Hold(Forge& f, float x = 0.f) { f.b.Tube(f.wrap, {x, -4.f, 0.f}, {x, 4.f, 0.f}, 1.9f, 1.9f, 9, false, true); }
void WheelLook(Forge& f)
{
	// The head of the wheel, with the last bowl still on it.
	f.Hoop(f.wood, kDisc, 0.f, 15.f, 1.2f); f.Hoop(Mat::Steel, kDisc, 0.f, 16.f, 0.6f);
	for (int i = 0; i < 5; ++i) { const float a = (72.f * static_cast<float>(i) + 36.f) * kDeg; f.b.Tube(f.wood, {kDisc, 0.f, 0.f}, {kDisc + std::cos(a) * 15.f, std::sin(a) * 15.f, 0.f}, 1.f, 0.8f, 8, false, true); }
	f.Dish(f.wood, kDisc, 0.f, 7.5f, 1.4f);
	for (const float r : {3.f, 5.2f}) { f.Hoop(Mat::Porcelain, kDisc, 0.f, r, 1.7f - 0.16f * r); }
	f.Knob(Mat::PorcelainBlue, {kDisc, 0.f, 0.6f}, 1.8f);
	Hold(f, -1.f);
}
void VeinLook(Forge& f)
{
	// A flake, and through the ice a vein of blue.
	f.Hoop(Mat::Ice, kDisc, 0.f, 9.f, 1.3f);
	for (int i = 0; i < 6; ++i)
	{
		f.Place([](Forge& p)
		{
			p.Flat(Mat::Ice, {{0.f, 1.3f}, {11.f, 1.5f}, {18.5f, 0.f}, {11.f, -1.5f}, {0.f, -1.3f}}, 0.9f);
			for (const float s : {1.f, -1.f}) { p.Flat(Mat::Steel, {{9.6f, 0.6f * s}, {15.6f, 5.8f * s}, {12.6f, 0.6f * s}}, 0.5f); }
			p.b.Box(Mat::PorcelainBlue, {7.f, 0.f, 0.f}, {6.6f, 0.45f, 1.1f}, {}, false);
		}, kDisc, 0.f, 60.f * static_cast<float>(i));
	}
	Hold(f, 4.f);
}
void SunLook(Forge& f)
{
	f.Dish(Mat::Gold, kDisc, 0.f, 9.6f, 2.4f); f.Dish(Mat::Mirror, kDisc, 0.f, 6.f, 2.9f); f.Hoop(Mat::Bronze, kDisc, 0.f, 9.8f, 1.1f);
	f.Teeth(Mat::Gold, kDisc, 0.f, 10.f, 12, 8.6f); f.Place([](Forge& p) { p.Teeth(Mat::Bronze, 0.f, 0.f, 10.f, 12, 4.f); }, kDisc, 0.f, 15.f);
	Hold(f, 2.f);
}
void MoonLook(Forge& f)
{
	// A crescent, open in front, and in its arms the drop that is still round.
	std::vector<Vec2> o;
	for (int i = 0; i <= 22; ++i) { const float a = (38.f + 284.f * static_cast<float>(i) / 22.f) * kDeg; o.push_back({kDisc + std::cos(a) * 16.f, std::sin(a) * 16.f}); }
	for (int i = 22; i >= 0; --i) { const float a = (52.f + 256.f * static_cast<float>(i) / 22.f) * kDeg; o.push_back({kDisc + 3.6f + std::cos(a) * 11.4f, std::sin(a) * 11.4f}); }
	f.Flat(Mat::Mirror, o, 0.7f);
	f.Knob(Mat::Porcelain, {kDisc + 5.f, 0.f, 0.f}, 3.8f); f.Hoop(Mat::Steel, kDisc + 5.f, 0.f, 5.6f, 0.4f);
	f.b.Tube(Mat::Steel, {4.f, 0.f, 0.f}, {kDisc, 0.f, 0.f}, 0.5f, 0.5f, 6, false, true);
	Hold(f, 0.5f);
}

// ---- Guns ----

void RoadLook(Forge& f)
{
	// A saddle blanket is rolled behind the lock, with the seal of every caravan it has brought through.
	f.Family();
	f.b.Tube(Mat::ClothTeal, {-31.f, 5.f, -5.f}, {-15.f, 5.f, -3.f}, 3.f, 3.f, 12, false, true); for (const float x : {-28.f, -18.f}) { f.b.Tube(Mat::Leather, {x - 0.8f, 5.f, -4.6f}, {x + 0.8f, 5.f, -4.4f}, 3.3f, 3.3f, 12, false, true); }
	for (int i = 0; i < 3; ++i) { f.Dish(i == 1 ? Mat::Gold : Mat::Bronze, 22.f + 6.f * static_cast<float>(i), -3.9f, 2.2f, 0.8f); }
}
void GateLook(Forge& f)
{
	// The lion of the gate looks over the pan, and a fork folds out to rest it on the wall.
	f.Family();
	f.Dish(Mat::Bronze, 22.f, 6.f, 5.f, 2.6f); f.Teeth(Mat::Bronze, 22.f, 6.f, 4.8f, 9, 3.4f, 12.f); f.Knob(Mat::Gold, {23.f, 6.f, 2.6f}, 1.5f);
	for (const float s : {1.f, -1.f}) { Bend(f, Mat::Steel, {{66.f, 1.5f * s, -1.f}, {72.f, 7.f * s, -2.f}, {79.f, 11.f * s, -2.f}, {87.f, 10.f * s, -2.f}}, 1.3f, 0.7f); }
}
void RainLook(Forge& f)
{
	// A gutter along the barrel, and drops of glass that never fall.
	f.Family();
	const float L = MuzzleOf(static_cast<Gear>(f.weapon));
	f.b.Tube(Mat::Bronze, {14.f, 4.4f, 1.6f}, {L - 10.f, 4.f, 1.6f}, 1.2f, 1.f, 9, false, true);
	for (int i = 0; i < 5; ++i) { const float x = 22.f + 10.f * static_cast<float>(i), y = 8.f + 1.6f * static_cast<float>(i % 2); f.b.Tube(Mat::Steel, {x, 4.4f, 1.6f}, {x, y - 1.5f, 1.6f}, 0.25f, 0.25f, 5, false, false); f.b.Ball(Mat::SpiritCyan, {x, y, 1.6f}, {1.5f, 2.2f, 1.5f}, 9, 7); }
}
} // namespace

void Far::Looks(ArmBook& b)
{
	const struct { Weapon weapon; void (*look)(Forge&); } all[] = {
		{Weapon::StreetShortbow, StreetLook}, {Weapon::RoofSparrow, SparrowLook}, {Weapon::Wicklighter, WickLook}, {Weapon::ChoirString, ChoirLook}, {Weapon::Kingfisher, FisherLook}, {Weapon::Ternwing, TernLook},
		{Weapon::YewLongbow, YewLook}, {Weapon::WidowPine, PineLook}, {Weapon::CinderKite, KiteLook}, {Weapon::Updraft, DraftLook}, {Weapon::RooksNest, RookLook}, {Weapon::FinalWitness, WitnessLook},
		{Weapon::ShadeSeeker, ShadeLook}, {Weapon::FarShore, ShoreLook},
		{Weapon::WatchCrossbow, WatchLook}, {Weapon::HindsLeap, HindLook}, {Weapon::Broadside, BroadLook}, {Weapon::Hoarfang, HoarLook}, {Weapon::Oasis, OasisLook}, {Weapon::HighTension, TetherLook},
		{Weapon::ShepherdsSling, ShepherdLook}, {Weapon::NestThief, NestLook}, {Weapon::CoalFinch, FinchLook}, {Weapon::SaltWind, SaltLook}, {Weapon::SeedVault, SeedLook}, {Weapon::GullsLuck, GullLook}, {Weapon::Minnow, MinnowLook},
		{Weapon::CourierKnives, CourierLook}, {Weapon::GutterStar, StarLook}, {Weapon::Flotsam, FlotsamLook}, {Weapon::AirLoom, LoomLook}, {Weapon::BlackGlass, GlassLook}, {Weapon::Mourner, MournerLook}, {Weapon::PaperCrane, CraneLook},
		{Weapon::PottersWheel, WheelLook}, {Weapon::BlueVein, VeinLook}, {Weapon::SunDisk, SunLook}, {Weapon::MoonPool, MoonLook},
		{Weapon::RoadCarbine, RoadLook}, {Weapon::GateMusket, GateLook}, {Weapon::RainBell, RainLook}};
	for (const auto& e : all) { b.Of(e.weapon).look = e.look; }
}
} // namespace ab
