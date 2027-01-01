// Poses. Blades follow the same angles as the hit windows, so what is seen is what lands.
#include "ab/Figure.h"
#include "PoseRanged.h"
#include "ab/ArmSheet.h"

namespace ab
{
namespace
{
constexpr int kStanceFloats = static_cast<int>(sizeof(Stance) / sizeof(float));
static_assert(sizeof(Stance) == sizeof(float) * (14 * 3 + 11));
Stance Blend(const Stance& a, const Stance& b, float t)
{
	Stance r;
	const float* x = &a.hip.x; const float* y = &b.hip.x; float* o = &r.hip.x;
	for (int i = 0; i < kStanceFloats; ++i) { o[i] = Lerp(x[i], y[i], t); }
	return r;
}
Frame3 Aim(const Vec3& at, const Vec3& down, const Vec3& fwd)
{
	Frame3 f;
	f.pos = at;
	f.m.z = -Norm(down, {0.f, 0.f, -1.f});
	// A front that lies along the limb says nothing, but the axes must still be square, or the skin on them would shear.
	const Vec3 any = std::fabs(f.m.z.y) < 0.9f ? Vec3(0.f, 1.f, 0.f) : Vec3(1.f, 0.f, 0.f);
	f.m.y = Norm(Cross(f.m.z, fwd), Norm(any - f.m.z * Dot(any, f.m.z)));
	f.m.x = Cross(f.m.y, f.m.z);
	return f;
}
/** A turn about any line. */
Mat3 About(const Vec3& line, float degrees)
{
	const Vec3 a = Norm(line, {0.f, 0.f, 1.f});
	const float s = std::sin(degrees * kDeg), c = std::cos(degrees * kDeg);
	const auto Turn = [&](const Vec3& v) { return v * c + Cross(a, v) * s + a * (Dot(a, v) * (1.f - c)); };
	return {Turn({1.f, 0.f, 0.f}), Turn({0.f, 1.f, 0.f}), Turn({0.f, 0.f, 1.f})};
}
Mat3 Hold(const Vec3& blade, const Vec3& edge)
{
	Mat3 m;
	m.x = Norm(blade);
	m.z = Norm(Cross(m.x, edge), Norm(Cross(m.x, Vec3(0.13f, 0.3f, 0.9f))));
	m.y = Cross(m.z, m.x);
	return m;
}
/** The turn half way between two directions. */
Mat3 Half(const Mat3& a, const Mat3& b)
{
	// The turn from a to b as a quaternion. Adding "no turn" to it and scaling back halves the angle.
	const Mat3 r{a.Inv(b.x), a.Inv(b.y), a.Inv(b.z)};
	float w = 1.f + r.x.x + r.y.y + r.z.z, x = r.y.z - r.z.y, y = r.z.x - r.x.z, z = r.x.y - r.y.x;
	if (w < 0.02f)
	{
		// Nearly a half turn: the axis comes from the diagonal instead.
		const float s = r.x.x + r.y.y + r.z.z;
		x = std::sqrt(std::max(0.f, 1.f + 2.f * r.x.x - s)); y = std::sqrt(std::max(0.f, 1.f + 2.f * r.y.y - s)); z = std::sqrt(std::max(0.f, 1.f + 2.f * r.z.z - s)); w = 0.f;
		if (x >= y && x >= z) { y = std::copysign(y, r.x.y + r.y.x); z = std::copysign(z, r.x.z + r.z.x); }
		else if (y >= z) { x = std::copysign(x, r.x.y + r.y.x); z = std::copysign(z, r.y.z + r.z.y); }
		else { x = std::copysign(x, r.x.z + r.z.x); y = std::copysign(y, r.y.z + r.z.y); }
	}
	const float n = std::sqrt(w * w + x * x + y * y + z * z);
	w = w / n + 1.f; x /= n; y /= n; z /= n;
	const float k = 1.f / std::sqrt(w * w + x * x + y * y + z * z);
	w *= k; x *= k; y *= k; z *= k;
	const Mat3 h{{1.f - 2.f * (y * y + z * z), 2.f * (x * y + w * z), 2.f * (x * z - w * y)}, {2.f * (x * y - w * z), 1.f - 2.f * (x * x + z * z), 2.f * (y * z + w * x)}, {2.f * (x * z + w * y), 2.f * (y * z - w * x), 1.f - 2.f * (x * x + y * y)}};
	return a * h;
}
/** Ground covered by one full cycle of both legs. */
float StrideLength(float speed) { return Lerp(Lerp(70.f, 122.f, Smooth(30.f, 180.f, speed)), 262.f, Smooth(180.f, 620.f, speed)); }
Vec3 Dir(float yaw, float pitch) { return {std::cos(pitch * kDeg) * std::cos(yaw * kDeg), std::cos(pitch * kDeg) * std::sin(yaw * kDeg), std::sin(pitch * kDeg)}; }
bool Shieldy(Gear g) { return GripOf(g) == Gear::FrostShield; }
/** Part of the way from one frame's turn to another's. */
Mat3 Toward(const Mat3& a, const Mat3& b, float t)
{
	// Through the middle, so that neither half turns further than a right angle.
	const Mat3 h = Half(a, b), &from = t < 0.5f ? a : h, &to = t < 0.5f ? h : b;
	const float u = t < 0.5f ? t * 2.f : t * 2.f - 1.f;
	Mat3 m;
	m.z = Norm(Mix(from.z, to.z, u), to.z);
	m.y = Norm(Cross(m.z, Mix(from.x, to.x, u)), to.y);
	m.x = Cross(m.y, m.z);
	return m;
}
/** Closes a hand round something that runs along `blade`. */
void Grasp(Mat3& h, const Vec3& blade, bool left)
{
	const Vec3 down = -h.z;
	h.y = Norm(blade) * (left ? 1.f : -1.f);
	h.z = -Norm(down - h.y * Dot(down, h.y), {0.f, 0.f, -1.f});
	h.x = Cross(h.y, h.z);
}
constexpr Vec3 kPalm{-4.f, 0.f, -8.f};
/** The held thing that belongs to a closed hand. */
Frame3 InHand(const Frame3& hand, bool left, float size) { return {Hold(hand.m.y * (left ? 1.f : -1.f), -hand.m.z), hand.Apply(kPalm * size)}; }
Rot R(const Vec3& v) { return {v.x, v.y, v.z}; }
Vec3 Flip(const Vec3& v) { return {v.x, -v.y, v.z}; }

#include "FigureDelta.inc"
#include "FigureReed.inc"

/** How each weapon is carried when nothing is happening. */
void Carry(Stance& s, Gear g, bool upright)
{
	if (ReedCarry(s, g, upright) || DeltaCarry(s, g)) { return; }
	if (StyleOf(g) != Style::None) { CarryRanged(s, StyleOf(g), upright); return; }
	switch (GripOf(g))
	{
	case Gear::Refrain: s.hand[1] = {9.f, 27.f, -20.f}; s.blade = {0.52f, 0.30f, -0.80f}; s.edge = {0.8f, 0.2f, 0.5f}; break;
	case Gear::TollGlaive:
		if (upright) { s.hand[1] = {18.f, 38.f, 20.f}; s.blade = {0.02f, 0.05f, 1.f}; s.edge = {0.3f, 1.f, 0.f}; }
		else { s.hand[1] = {16.f, 14.f, -2.f}; s.blade = {0.72f, 0.58f, -0.38f}; s.edge = {-0.3f, -0.4f, -1.f}; s.join = -34.f; }
		break;
	case Gear::SpindleKnives: s.hand[1] = {25.f, 13.f, 8.f}; s.blade = {0.55f, -0.5f, 0.62f}; s.edge = {0.8f, 0.f, -0.6f}; s.hand[0] = {20.f, -16.f, -6.f}; s.blade2 = {0.7f, 0.5f, -0.4f}; break;
	case Gear::BriarSpear: s.hand[1] = {-6.f, 18.f, 2.f}; s.blade = {0.94f, -0.16f, 0.24f}; s.edge = {0.f, 0.f, 1.f}; s.join = 40.f; break;
	case Gear::DustFans: s.hand[1] = {27.f, 24.f, 22.f}; s.blade = {0.5f, 0.28f, 0.8f}; s.edge = {0.7f, -0.7f, 0.f}; s.hand[0] = {18.f, -27.f, 0.f}; s.blade2 = {0.6f, -0.4f, -0.5f}; break;
	case Gear::RegentSwords: s.hand[1] = {16.f, 31.f, -10.f}; s.blade = {0.72f, 0.42f, -0.52f}; s.edge = {0.4f, 0.f, 0.9f}; s.hand[0] = {20.f, -31.f, 0.f}; s.blade2 = {0.70f, -0.62f, 0.34f}; break;
	case Gear::AnchorAxe: s.hand[1] = {13.f, 18.f, 16.f}; s.blade = {-0.42f, 0.46f, 0.78f}; s.edge = {0.8f, 0.f, 0.5f}; s.join = -30.f; break;
	case Gear::CinderMaul: s.hand[1] = {16.f, 17.f, -10.f}; s.blade = {0.50f, 0.52f, -0.70f}; s.edge = {0.6f, -0.6f, 0.f}; s.join = -30.f; break;
	case Gear::ShardRapier: s.hand[1] = {37.f, 10.f, 20.f}; s.blade = {0.97f, -0.05f, 0.18f}; s.edge = {0.f, 1.f, 0.2f}; s.hand[0] = {-20.f, -22.f, 22.f}; s.elbowL = 0.5f; break;
	case Gear::FrostShield: s.hand[1] = {31.f, 6.f, 15.f}; s.blade = {0.95f, 0.2f, 0.f}; s.edge = {0.f, 0.f, 1.f}; s.hand[0] = {14.f, -22.f, -6.f}; break;
	case Gear::MasonStaff: s.hand[1] = {25.f, 13.f, 16.f}; s.blade = {0.06f, 0.42f, 0.90f}; s.edge = {1.f, 0.f, 0.f}; s.join = -34.f; break;
	case Gear::OarOfNight: s.hand[1] = {12.f, 21.f, 25.f}; s.blade = {-0.72f, 0.30f, 0.60f}; s.edge = {0.f, 1.f, 0.f}; s.join = -30.f; break;
	case Gear::Halberd: if (upright) { s.hand[1] = {16.f, 34.f, 16.f}; s.blade = {0.02f, 0.05f, 1.f}; s.edge = {1.f, 0.f, 0.f}; } else { s.hand[1] = {-4.f, 18.f, 4.f}; s.blade = {0.90f, -0.1f, 0.42f}; s.edge = {0.f, 0.f, 1.f}; s.join = 40.f; } break;
	case Gear::Censer: s.hand[1] = {16.f, 30.f, 16.f}; s.blade = {0.05f, 0.05f, 1.f}; s.edge = {1.f, 0.f, 0.f}; break;
	case Gear::Sling: s.hand[1] = {8.f, 27.f, -18.f}; s.blade = {0.1f, 0.2f, -1.f}; s.edge = {1.f, 0.f, 0.f}; break;
	case Gear::WatchSword: s.hand[1] = {20.f, 24.f, -8.f}; s.blade = {0.72f, 0.05f, 0.62f}; s.edge = {0.6f, 0.f, -0.8f}; break;
	case Gear::Hook: s.hand[1] = {24.f, 18.f, 2.f}; s.blade = {0.8f, -0.2f, 0.4f}; s.edge = {0.f, 0.f, -1.f}; s.hand[0] = {20.f, -20.f, -6.f}; s.blade2 = {0.8f, 0.2f, -0.3f}; break;
	case Gear::MasonHammer: s.hand[1] = {15.f, 28.f, 4.f}; s.blade = {-0.50f, 0.32f, 0.80f}; s.edge = {0.8f, 0.f, 0.5f}; s.hand[0] = {17.f, -29.f, -13.f}; s.blade2 = {0.78f, -0.10f, -0.62f}; break;
	default: break;
	}
}

/** The left hand leads a blow when its owner says so, and every second blow of a pair. Of a pair it swings its own blade, otherwise the weapon changes hands (Stance::lefty). */
bool LeftLeads(const PoseInput& in, int strike) { return in.hands != 2 && (in.lefty || (in.hands == 3 && strike % 2 == 1)); }

/** One moment of a swing. `p` runs 0..1 through the window, a little outside it for wind-up and follow-through. */
Stance Cut(const Stance& rest, const Move& m, const Strike& k, float p, const PoseInput& in, int index)
{
	Stance s = rest;
	const bool two = in.hands == 2, pair = in.hands == 3, lefty = LeftLeads(in, index), heavy = (k.flags & SF_Heavy) != 0;
	const float u = Clamp(p, -0.2f, 1.2f), deep = heavy ? 1.f : 0.55f;
	s.join = 0.f;
	s.hip = {4.f + 8.f * u, 0.f, -9.f - 11.f * deep};
	s.foot[0] = {30.f + 14.f * deep, -15.f, 0.f}; s.foot[1] = {-34.f - 12.f * deep, 19.f, 0.f};
	s.toe[0] = 0.f; s.toe[1] = -26.f * Clamp01(u);
	s.whole = {}; s.elbow = 0.35f;
	const auto Both = [&](const Vec3& centre, const Vec3& dir, float out, float join) { s.hand[1] = centre + dir * out; s.join = join; };

	if (k.shape == Shape::Arc && m.clip != Clip::Spin && m.clip != Clip::Punch)
	{
		float a = Lerp(k.a0, k.a1, u), e0 = 24.f, e1 = -16.f, yawShare = 1.f;
		const bool fall = m.clip == Clip::HeavyDown || m.clip == Clip::Overhead || m.clip == Clip::SlashDown;
		if (fall) { e0 = m.clip == Clip::SlashDown ? 66.f : 104.f; e1 = -34.f; yawShare = m.clip == Clip::SlashDown ? 0.8f : 0.45f; }
		if (m.clip == Clip::SlashUp) { e0 = -58.f; e1 = 62.f; }
		if (m.clip == Clip::HeavySweep) { e0 = 6.f; e1 = -8.f; }
		const float e = Lerp(e0, e1, Clamp(u, -0.1f, 1.1f));
		if (lefty) { a = -a; }
		a *= yawShare;
		const Vec3 d = Dir(a, e), d2 = Dir(a - (k.a1 > k.a0 ? -4.f : 4.f) * (lefty ? -1.f : 1.f), e + (fall ? -3.f : -0.8f));
		const Vec3 edge = Norm(d2 - d, {0.f, 1.f, 0.f});
		const float turn = Clamp(a * 0.52f, -62.f, 62.f) * (lefty ? -1.f : 1.f);
		s.pelvis = {-6.f * deep, turn * 0.38f, 0.f};
		s.chest = {-7.f - 9.f * deep * Clamp01(u), turn * 0.62f, Clamp(-turn * 0.10f, -8.f, 8.f)};
		s.head = {4.f, -turn * 0.7f, 0.f};
		if (two) { Both({7.f, 5.f, fall ? 20.f : 9.f}, Dir(a * 0.92f, e * 0.8f), fall ? 26.f : 29.f, in.main == Gear::BriarSpear || in.main == Gear::Halberd ? 36.f : -32.f); s.blade = d; s.edge = edge; }
		else if (lefty) { s.hand[0] = Vec3(5.f, -8.f, 24.f) + Dir(-a * 0.8f, e * 0.7f) * 43.f; s.hand[1] = Mix(rest.hand[1], Vec3(-10.f, 32.f, 8.f), 0.7f); s.elbowL = 0.4f; if (pair) { s.blade2 = Flip(d); } else { s.blade = Flip(d); s.edge = Flip(edge); s.lefty = 1.f; } }
		else
		{
			s.hand[1] = Vec3(5.f, 8.f, 24.f) + Dir(a * 0.8f, e * 0.7f) * 43.f; s.blade = d; s.edge = edge;
			s.hand[0] = pair ? Vec3(-6.f, -34.f, 10.f) : Mix(Vec3(26.f, -16.f, 10.f), Vec3(-18.f, -34.f, -4.f), Clamp01(u));
			if (pair) { s.blade2 = Norm(Vec3(-0.3f, -0.8f, 0.2f)); }
			if (Shieldy(in.main)) { s.blade = Dir(a * 0.9f + 86.f, 0.f); s.edge = {0.f, 0.f, 1.f}; }
		}
		return s;
	}
	if (m.clip == Clip::Spin || (k.shape == Shape::Ring && m.clip == Clip::HeavySweep))
	{
		// The whole body turns with the blade.
		const float a = k.shape == Shape::Arc ? Lerp(k.a0, k.a1, u) : Lerp(120.f, -240.f, u);
		s.whole = {0.f, a, 0.f}; s.pivot = 90.f;
		s.hip.x = 0.f; s.hip.z = -12.f - 8.f * deep; s.foot[0] = {22.f, -20.f, 0.f}; s.foot[1] = {-24.f, 20.f, 0.f};
		s.chest = {-6.f, 0.f, 0.f}; s.head = {0.f, Clamp(-a * 0.2f, -40.f, 40.f), 0.f};
		if (two) { Both({8.f, 0.f, 8.f}, {1.f, 0.f, -0.05f}, 28.f, -32.f); s.blade = {1.f, 0.f, -0.08f}; s.edge = {0.f, -1.f, 0.f}; }
		else { s.hand[1] = {30.f, 34.f, 20.f}; s.blade = {0.7f, 0.7f, 0.f}; s.edge = {0.7f, -0.7f, 0.f}; s.hand[0] = {-24.f, -38.f, 22.f}; s.blade2 = {-0.7f, -0.7f, 0.f}; if (Shieldy(in.main)) { s.blade = {-0.7f, 0.7f, 0.f}; s.edge = {0.f, 0.f, 1.f}; } }
		return s;
	}
	const float q = Smooth(0.f, 1.f, Clamp01(u));
	switch (m.clip)
	{
	case Clip::Thrust: case Clip::Punch: case Clip::Charge:
	{
		s.pelvis = {-8.f, Lerp(34.f, -12.f, q) * (lefty ? -1.f : 1.f), 0.f}; s.chest = {-6.f - 12.f * q, Lerp(26.f, -18.f, q) * (lefty ? -1.f : 1.f), 0.f}; s.head = {6.f, -(s.pelvis.y + s.chest.y), 0.f};
		s.hip = {-4.f + 24.f * q, 0.f, -14.f - 10.f * q}; s.foot[0] = {26.f + 28.f * q, -13.f, 0.f}; s.foot[1] = {-36.f, 18.f, 0.f}; s.toe[1] = -30.f * q;
		if (two) { const bool lead = in.main != Gear::TollGlaive && in.main != Gear::OarOfNight; s.hand[1] = Mix({-24.f, 22.f, 10.f}, {22.f, 12.f, 17.f}, q); s.join = lead ? 38.f : -28.f; s.blade = {1.f, -0.02f, 0.03f}; s.edge = {0.f, 0.f, -1.f}; }
		else if (Shieldy(in.main)) { s.hand[1] = Mix({6.f, 16.f, 14.f}, {56.f, 6.f, 22.f}, q); s.blade = {0.02f, 1.f, 0.f}; s.edge = {0.f, 0.f, 1.f}; }
		else if (lefty) { s.hand[0] = Mix({-16.f, -24.f, 16.f}, {54.f, -6.f, 25.f}, q); s.hand[1] = {-8.f, 26.f, 14.f}; if (pair) { s.blade2 = {1.f, 0.f, 0.f}; } else { s.blade = {1.f, 0.f, 0.f}; s.edge = {0.f, -1.f, 0.f}; s.lefty = 1.f; } }
		else { s.hand[1] = Mix({-20.f, 25.f, 18.f}, {58.f, 7.f, 25.f}, q); s.blade = {1.f, -0.03f, 0.02f}; s.edge = {0.f, 1.f, 0.1f}; s.hand[0] = Mix({24.f, -16.f, 18.f}, {-26.f, -26.f, 14.f}, q); }
		if (m.clip == Clip::Charge) { s.hip.z -= 6.f; s.chest.x -= 12.f; }
		break;
	}
	case Clip::SlashUp: s.chest = {Lerp(-26.f, 10.f, q), Lerp(24.f, -20.f, q), 0.f}; s.hand[1] = Mix({6.f, 26.f, -14.f}, {34.f, 4.f, 52.f}, q); s.blade = Dir(Lerp(40.f, -10.f, q), Lerp(-60.f, 58.f, q)); s.edge = {0.3f, 0.f, 0.9f}; s.join = two ? -30.f : 0.f; s.hip.z = Lerp(-30.f, -4.f, q); break;
	case Clip::Throw: case Clip::Cast:
		s.chest = {Lerp(8.f, -14.f, q), Lerp(38.f, -24.f, q), 0.f}; s.head = {0.f, -s.chest.y, 0.f};
		s.hand[1] = Mix({-22.f, 28.f, 48.f}, {52.f, 8.f, 30.f}, q); s.elbow = 0.9f; s.hand[0] = Mix({32.f, -14.f, 24.f}, {-12.f, -30.f, 2.f}, q); s.blade = Mix({-0.6f, 0.2f, 0.7f}, {1.f, 0.f, 0.05f}, q); s.blade2 = {0.8f, -0.3f, 0.2f};
		if (two) { s.blade = Mix({0.f, 0.1f, 1.f}, {0.8f, 0.f, 0.5f}, q); }
		break;
	case Clip::Bow: s.pelvis = {0.f, 58.f, 0.f}; s.chest = {0.f, 26.f, 0.f}; s.head = {0.f, -78.f, 0.f}; s.hand[0] = {54.f, -4.f, 33.f}; s.hand[1] = Mix({8.f, 10.f, 34.f}, {-14.f, 26.f, 34.f}, 1.f - q); s.elbow = 1.f; s.blade = {1.f, 0.f, 0.f}; s.edge = {0.f, 0.f, 1.f}; s.foot[0] = {26.f, -8.f, 0.f}; s.foot[1] = {-26.f, 10.f, 0.f}; s.toe[1] = 0.f; s.hip = {0.f, 0.f, -6.f}; break;
	case Clip::Plunge: s.hip = {4.f, 0.f, Lerp(-10.f, -34.f, q)}; s.chest = {Lerp(4.f, -34.f, q), 0.f, 0.f}; s.hand[1] = Mix({14.f, 8.f, 62.f}, {30.f, 4.f, -6.f}, q); s.hand[0] = Mix({14.f, -8.f, 62.f}, {26.f, -8.f, 0.f}, q); s.blade = {0.25f, 0.f, -0.97f}; s.edge = {1.f, 0.f, 0.f}; s.blade2 = {0.25f, 0.f, -0.97f}; s.join = two ? -26.f : 0.f; s.foot[0] = {26.f, -18.f, 0.f}; s.foot[1] = {-22.f, 18.f, 0.f}; break;
	default: // Raise, Ring, slams and stomps: lift, then drive into the ground.
		s.hip = {2.f, 0.f, Lerp(-4.f, -30.f, q)}; s.chest = {Lerp(14.f, -30.f, q), 0.f, 0.f};
		s.hand[1] = Mix({6.f, 12.f, 74.f}, {38.f, 6.f, -4.f}, q); s.hand[0] = Mix({4.f, -14.f, 72.f}, {32.f, -14.f, 2.f}, q); s.elbow = s.elbowL = 0.6f;
		s.blade = Dir(0.f, Lerp(128.f, -42.f, q)); s.edge = Dir(0.f, Lerp(128.f, -42.f, q) - 90.f); s.blade2 = s.blade; s.join = two ? -30.f : 0.f;
		if (m.clip == Clip::Raise) { s.hand[1] = Mix({24.f, 20.f, 0.f}, {8.f, 30.f, 74.f}, q); s.hand[0] = Mix({24.f, -20.f, 0.f}, {8.f, -30.f, 74.f}, q); s.join = 0.f; s.chest = {Lerp(-14.f, 14.f, q), 0.f, 0.f}; s.hip.z = Lerp(-26.f, -2.f, q); s.blade = {0.f, 0.2f, 1.f}; s.edge = {1.f, 0.f, 0.f}; s.blade2 = {0.f, -0.2f, 1.f}; }
		break;
	}
	return s;
}

/** Warning poses. Each has its own outline, so an attack can be read before it moves. */
void Warn(Stance& s, Cue c, float w, float t, float whenHit, const PoseInput& in)
{
	Stance g = s;
	switch (c)
	{
	case Cue::RaisedElbow: g.hand[1] = {-10.f, 27.f, 58.f}; g.elbow = 1.6f; g.blade = {-0.25f, 0.35f, -0.90f}; g.edge = {1.f, 0.f, 0.f}; g.join = 0.f; g.chest = {6.f, 26.f, -8.f}; g.hand[0] = {30.f, -18.f, 22.f}; break;
	case Cue::TwoTaps: if (in.lefty && in.hands == 3)
	{
		// The chisel points at you, and the hammer taps its head twice.
		const float beat = std::fabs(std::sin(Clamp01(t / std::max(whenHit * 0.7f, 0.05f)) * 2.f * kPi));
		g.hand[0] = {33.f, -8.f, 16.f}; g.blade2 = {1.f, 0.12f, -0.06f}; g.hand[1] = {-2.f - 13.f * beat, 24.f + 6.f * beat, 24.f + 13.f * beat}; g.blade = Norm(Vec3(0.24f - 0.55f * beat, -0.55f - 0.2f * beat, 0.80f)); g.edge = {1.f, 0.f, 0.f}; g.elbow = 0.9f; g.chest = {-8.f, 22.f, 0.f}; g.head = {-6.f, -22.f, 0.f}; g.hip.z = -8.f; g.join = 0.f; break;
	}
	{ const float beat = std::fabs(std::sin(Clamp01(t / std::max(whenHit * 0.7f, 0.05f)) * 2.f * kPi)); g.hand[1] = {30.f, 18.f, 6.f + 16.f * beat}; g.blade = {0.f, 0.05f, 1.f}; g.edge = {1.f, 0.f, 0.f}; g.join = 0.f; g.hip.z = -4.f; break; }
	case Cue::LowBell: g.hip.z = -34.f; g.hand[1] = {-14.f, 30.f, 2.f}; g.blade = {-0.62f, 0.76f, -0.10f}; g.edge = {0.7f, 0.6f, 0.f}; g.join = in.hands == 2 ? -28.f : 0.f; g.chest = {-20.f, 48.f, 0.f}; g.head = {14.f, -60.f, 0.f}; g.foot[0] = {42.f, -20.f, 0.f}; g.foot[1] = {-44.f, 26.f, 0.f}; break;
	case Cue::Crouch: g.hip.z = -40.f; g.chest = {-26.f, 0.f, 0.f}; g.head = {18.f, 0.f, 0.f}; g.foot[0] = {26.f, -24.f, 0.f}; g.foot[1] = {-20.f, 24.f, 0.f}; break;
	case Cue::Inhale: g.chest = {20.f, 0.f, 0.f}; g.head = {14.f, 0.f, 0.f}; g.hand[0] = {-14.f, -40.f, 4.f}; g.hand[1] = {-14.f, 40.f, 4.f}; g.hip.z = 0.f; g.join = 0.f; break;
	case Cue::RaisedArms: g.hand[0] = {4.f, -30.f, 80.f}; g.hand[1] = {4.f, 30.f, 80.f}; g.elbow = g.elbowL = 0.7f; g.join = 0.f; g.blade = {-0.3f, 0.3f, 0.9f}; g.blade2 = {-0.3f, -0.3f, 0.9f}; g.edge = {1.f, 0.f, 0.f}; g.chest = {12.f, 0.f, 0.f}; g.hip.z = -2.f; break;
	case Cue::DrawBack: g.hand[1] = {-30.f, 30.f, 24.f}; g.chest = {-4.f, 46.f, 0.f}; g.head = {0.f, -46.f, 0.f}; g.hand[0] = {38.f, -12.f, 26.f}; g.join = in.hands == 2 ? s.join : 0.f; break;
	case Cue::Chant: g.hand[0] = {26.f, -4.f, 28.f}; g.hand[1] = {26.f, 4.f, 28.f}; g.head = {-20.f, 0.f, 0.f}; g.join = 0.f; g.hip.z = -2.f; break;
	case Cue::Dive: g.hip.z = -26.f; g.chest = {-44.f, 0.f, 0.f}; g.head = {34.f, 0.f, 0.f}; g.hand[0] = {-26.f, -36.f, 16.f}; g.hand[1] = {-26.f, 36.f, 16.f}; g.join = 0.f; break;
	case Cue::Scrape: g.hand[1] = {-12.f, 34.f, -16.f}; g.blade = {-0.55f, 0.35f, -0.76f}; g.edge = {0.f, 1.f, 0.f}; g.chest = {-14.f, 30.f, 0.f}; g.head = {6.f, -34.f, 0.f}; g.hip.z = -12.f; g.join = 0.f; break;
	case Cue::Flash: g.hand[1] = {26.f, 6.f, 46.f}; g.blade = {0.05f, -1.f, 0.05f}; g.edge = {1.f, 0.f, 0.f}; g.hand[0] = {22.f, -20.f, 10.f}; g.elbow = 1.f; g.join = 0.f; break;
	case Cue::Fan: g.hand[0] = {10.f, -58.f, 38.f}; g.hand[1] = {10.f, 58.f, 38.f}; g.blade = {0.1f, 1.f, 0.2f}; g.blade2 = {0.1f, -1.f, 0.2f}; g.edge = {1.f, 0.f, 0.f}; g.join = 0.f; g.chest = {8.f, 0.f, 0.f}; break;
	case Cue::Stomp: g.foot[1] = {24.f, 16.f, 46.f}; g.toe[1] = 14.f; g.chest = {10.f, 0.f, 0.f}; g.hip = {-4.f, -6.f, 0.f}; break;
	default: return;
	}
	s = Blend(s, g, w);
}
} // namespace

PoseInput PoseOf(const Hero& h, const Stride& st)
{
	PoseInput p;
	p.pos = h.pos; p.vel = st.vel; p.yaw = h.act == Act::Free || h.act == Act::Guard ? st.yaw : h.yaw; p.act = h.act; p.t = h.t * (h.act == Act::Attack ? h.rate : 1.f); p.hold = h.hold;
	p.move = h.act == Act::Attack ? h.mv : nullptr;
	p.gait = st.gait; p.gaitT = st.t; p.gaitHold = st.hold; p.grounded = st.grounded; p.wall = st.wall; p.ledge = st.ledge; p.hasHold = st.hasHold; p.awake = h.awake;
	p.armed = st.gait != Gait::Climb && st.gait != Gait::Ledge && st.gait != Gait::Mantle && st.gait != Gait::Swing && st.gait != Gait::Swim;
	p.low = st.crouched; p.gentle = h.gentle; p.way = h.act == Act::Slay ? h.way : Way::None;
	p.main = static_cast<Gear>(static_cast<int>(h.Current())); p.off = OffHandOf(h.Current()); p.hands = GetWeapon(h.Current()).hands;
	p.aim = {GetRanged(h.Current()).style, h.act == Act::Aim ? h.aim.raise : 0.f, h.aim.pull, h.aim.look, h.aim.sinceShot, h.aim.part, h.aim.span > 0.f ? h.aim.load / h.aim.span : 0.f};
	const bool shoots = h.act == Act::Aim || h.act == Act::Reload;
	if (st.Riding())
	{
		// She faces where the horse does and turns at the waist to strike. The blade stays put away until then.
		p.yaw = st.yaw; p.grounded = true; p.low = st.reins.low;
		p.twist = h.act == Act::Attack || h.act == Act::Cast || h.act == Act::Charge ? Clamp(Wrap180(h.yaw - st.yaw), -75.f, 75.f) : shoots ? Wrap180(h.yaw - st.yaw) : 0.f;
		p.armed = h.act == Act::Attack || h.act == Act::Charge || h.act == Act::Guard || shoots;
	}
	return p;
}
PoseInput PoseOf(const Fighter& f, const BossFight* boss)
{
	PoseInput p;
	const FigureDef& d = GetFigure(f.IsBoss() ? LookOf(f.boss) : LookOf(f.kind));
	p.pos = f.pos; p.vel = f.vel; p.yaw = f.yaw; p.act = f.act; p.t = f.t; p.hold = f.hold; p.move = f.act == Act::Attack ? f.mv : nullptr;
	p.carried = f.carried;
	p.grounded = !f.airborne; p.main = d.main; p.off = d.off; p.hands = d.hands;
	if (boss && f.IsBoss())
	{
		for (int i = 0; i < 3; ++i) { p.arms[i] = boss->arm[i]; }
		p.stance = boss->pose;
		// The Saint's furnace doors: a crack while he is cool, wide open when the floor burns and while he rests.
		p.vent = f.boss == Boss::KilnSaint ? (f.act == Act::Exposed || f.act == Act::Reel || boss->floor > 0.f ? 1.f : Clamp01(boss->heat / 100.f) * 0.55f) : boss->vent;
	}
	if (f.kind == Foe::Musketeer && !f.IsBoss())
	{
		p.main = Gear::GateMusket; p.off = Gear::None; p.hands = 2; p.aim.style = Style::Musket;
		if (f.act == Act::Attack && f.mv && f.mv->clip == Clip::Musket)
		{
			const float shot = f.mv->FirstHit();
			p.act = Act::Aim; p.move = nullptr; p.aim.up = Smooth(0.f, 0.38f, f.t) * (1.f - Smooth(f.mv->total - 0.2f, f.mv->total, f.t)); p.aim.since = f.t > shot ? f.t - shot : 9.f; p.aim.pitch = f.lift;
		}
		else if (f.act == Act::Reload) { const float q = Clamp01(f.t / std::max(f.hold, 0.1f)) * 3.999f; p.aim.stage = static_cast<int>(q); p.aim.load = q - std::floor(q); }
	}
	// The chisel is in his other hand.
	p.lefty = d.main == Gear::MasonHammer && p.move && p.move->clip == Clip::Thrust;
	return p;
}

void Ribbon::Start(const Vec3& a, int links, float spacing, float w)
{
	link = spacing; width = w; p.clear();
	for (int i = 0; i < links; ++i) { p.push_back(a - Vec3(0.f, 0.f, spacing * static_cast<float>(i))); }
	old = p;
}
void Ribbon::Tick(float dt, const Vec3& a, const Vec3& away, const Vec3& wind, float floor, const Vec3& body, float keep)
{
	if (p.empty()) { return; }
	if (Dist(p[0], a) > 260.f) { const Vec3 d = a - p[0]; for (Vec3& v : p) { v += d; } for (Vec3& v : old) { v += d; } }
	dt = std::min(dt, 0.033f);
	clock += dt;
	const float drag = std::exp(-2.6f * dt);
	for (size_t i = 1; i < p.size(); ++i)
	{
		const Vec3 v = (p[i] - old[i]) * drag;
		old[i] = p[i];
		// Gusts run along the cloth, so it ripples. Only its upper part is held off the back.
		const float q = static_cast<float>(i) * link * 0.055f, gust = fold > 0.f ? 0.55f + 0.75f * std::sin(clock * 6.1f - q * 2.1f) + 0.45f * std::sin(clock * 10.7f - q * 3.7f + width) : 1.f;
		const Vec3 cross = fold > 0.f ? Vec3(-away.y, away.x, 0.35f) * ((90.f + 0.16f * Len2D(wind)) * std::sin(clock * 7.3f - q * 2.9f + width)) : Vec3();
		p[i] += v + (Vec3(0.f, 0.f, -520.f) + wind * gust + cross + away * (fold > 0.f ? 420.f / (1.f + q * q * 0.55f) : 420.f)) * (dt * dt);
	}
	p[0] = old[0] = a;
	for (int k = 0; k < 4; ++k)
	{
		for (size_t i = 1; i < p.size(); ++i)
		{
			const Vec3 d = p[i] - p[i - 1];
			const float l = Len(d), e = (l - link) / std::max(l, 0.01f);
			if (i == 1) { p[i] -= d * e; } else { p[i - 1] += d * (e * 0.4f); p[i] -= d * (e * 0.6f); }
		}
		p[0] = a;
		for (size_t i = 1; i < p.size(); ++i)
		{
			const Vec3 o = Flat(p[i] - body);
			if (Len2D(o) < keep && p[i].z > body.z && p[i].z < body.z + 150.f) { const Vec3 n = Norm(o, away); p[i].x = body.x + n.x * keep; p[i].y = body.y + n.y * keep; }
			p[i].z = std::max(p[i].z, floor + 2.f);
		}
	}
}

namespace
{
const Accent* AccentOf(Gear g) { const int i = static_cast<int>(g); return i > kBosses && i < kWeapons ? &SheetOf(static_cast<Weapon>(i)).accent : nullptr; }
Vec3 About(const Vec3& v, const Vec3& axis, float degrees) { const float c = std::cos(degrees * kDeg), s = std::sin(degrees * kDeg); return v * c + Cross(axis, v) * s + axis * (Dot(axis, v) * (1.f - c)); }
/** The habit of a hand that has nothing to do. It comes at the end of its time, so nobody fidgets as soon as he stops. */
void Fidget(Stance& s, const ArmHabit& h, float clock)
{
	if (h.takes <= 0.f || h.every <= h.takes) { return; }
	const float t = std::fmod(clock, h.every) - (h.every - h.takes);
	if (t <= 0.f) { return; }
	const float u = t / h.takes * static_cast<float>(std::max(h.beats, 1)), w = std::sin((u - std::floor(u)) * kPi), k = w * w;
	const Vec3 up{0.f, 0.f, 1.f}, blade = Norm(s.blade), side = Norm(Cross(blade, up), {0.f, 1.f, 0.f});
	s.hand[1] = s.hand[1] + h.lift * k;
	s.blade = About(About(blade, side, h.turn.x * k), up, h.turn.y * k);
	s.edge = About(About(About(s.edge, side, h.turn.x * k), up, h.turn.y * k), Norm(s.blade), h.turn.z * k);
}
} // namespace
Stance Animator::Rest(const PoseInput& in, const FigureDef& d) const
{
	Stance s;
	const float breath = std::sin(clock * 1.9f);
	const bool boss = d.scale > 1.2f;
	s.foot[0] = {7.f, -12.f, 0.f}; s.foot[1] = {-7.f, 12.f, 0.f};
	s.hand[0] = {5.f, -25.f, -21.f + breath * 0.5f}; s.hand[1] = {5.f, 25.f, -21.f + breath * 0.5f};
	s.blade = {0.6f, 0.2f, -0.7f}; s.edge = {0.f, 1.f, 0.f}; s.blade2 = {0.6f, -0.2f, -0.7f};
	s.chest = {breath * 0.8f, 0.f, 0.f}; s.hip = {0.f, 0.f, breath * 0.3f}; s.head = {0.f, in.look, 0.f};
	if (in.armed && in.main != Gear::None)
	{
		Carry(s, in.main, look != Look::Ren);
		const float stance = look == Look::Ren ? GetWeapon(static_cast<Weapon>(static_cast<int>(in.main) < kWeapons ? static_cast<int>(in.main) : 0)).stanceYaw : 16.f;
		s.pelvis.y = stance * 0.6f; s.chest.y += stance * 0.2f; s.head.y -= stance * 0.8f;
		s.foot[0] = {15.f, -14.f, 0.f}; s.foot[1] = {-15.f, 15.f, 0.f}; s.hip.z -= 3.f;
		s.hand[1].z += breath * 0.7f;
		const Accent* a = look == Look::Ren && in.act == Act::Free && !in.talking && in.gait == Gait::Ground && Len2D(in.vel) < 20.f ? AccentOf(in.main) : nullptr;
		if (a) { Fidget(s, a->habit, clock); }
	}
	if (in.off == Gear::TowerShield) { s.hand[0] = {34.f, -16.f, 2.f}; s.blade2 = {1.f, -0.1f, 0.f}; }
	if (in.off == Gear::FrostShield) { s.hand[0] = {34.f, -14.f, 12.f}; s.blade2 = {0.2f, 1.f, 0.f}; }
	DeltaOff(s, in.off);
	if (boss) { s.foot[0].y -= 5.f; s.foot[1].y += 5.f; }
	if (in.act == Act::Free || in.act == Act::Attack) { DeltaStance(s, in.stance); }
	if (in.talking) { s.hand[1] = Vec3(24.f, 16.f + 5.f * std::sin(clock * 3.1f), 6.f + 6.f * std::sin(clock * 4.3f)); s.head.x = 3.f * std::sin(clock * 2.7f); }
	return s;
}

/** From when to when a blow is seen. The rules count a point or a hammer from the first moment on and an edge when it gets to him, so on a foe the arm has to have gone out by then. */
static Vec3 ShownAt(const Move& m, size_t i, bool foe)
{
	const ab::Strike& k = m.strikes[i];
	if (!foe || k.shape == Shape::Shot) { return {k.t0, k.t1, 0.f}; }
	constexpr float kBehind = 0.050f, kReach = 0.150f;     // how far the joints trail the pose, and how long an arm takes to go out
	const auto Ends = [&](size_t n) { const ab::Strike& w = m.strikes[n]; return w.shape == Shape::Arc ? w.t1 - kBehind : std::min(w.t1, w.t0 - 0.02f); };
	const float to = Ends(i);
	float from = k.shape == Shape::Arc ? k.t0 - kBehind : to - kReach;
	if (i > 0) { from = std::max(from, std::min(Ends(i - 1) + 0.03f, to - 0.05f)); }
	return {from, to, 0.f};
}

void Animator::Strike(Stance& s, const PoseInput& in, const FigureDef& d) const
{
	(void)d;
	const Move& m = *in.move;
	const Stance rest = s;
	if (m.strikes.empty()) { Warn(s, m.cue, Smooth(0.f, m.total * 0.4f, in.t) * (1.f - Smooth(m.total * 0.7f, m.total, in.t)), in.t, m.total, in); return; }
	const bool foe = look != Look::Ren;
	const float first = std::max(ShownAt(m, 0, foe).x, 0.02f), last = ShownAt(m, m.strikes.size() - 1, foe).y;
	const auto Through = [&](size_t i) { const Vec3 span = ShownAt(m, i, foe); return (in.t - span.x) / std::max(span.y - span.x, 0.01f); };
	if (in.t < first)
	{
		const float w = Smooth(0.f, first * 0.72f, in.t);
		// The blade is moving before the blow is seen and runs on after it, as fast as in the middle, so that it neither jumps into the blow nor out of it.
		s = Blend(rest, Cut(rest, m, m.strikes[0], std::max(-0.16f, Through(0)), in, 0), w);
		if (const Accent* a = look == Look::Ren ? AccentOf(in.main) : nullptr) { s.chest = s.chest + a->windup * (w * (1.f - Smooth(first * 0.60f, first, in.t))); }
		if (m.cue != Cue::None && in.stance != 6) { Warn(s, m.cue, Smooth(0.f, first * 0.35f, in.t) * (1.f - Smooth(first * 0.72f, first * 0.97f, in.t)), in.t, first, in); }
		return;
	}
	if (in.t >= last)
	{
		const Stance end = Cut(rest, m, m.strikes.back(), std::min(1.12f, Through(m.strikes.size() - 1)), in, static_cast<int>(m.strikes.size()) - 1);
		s = Blend(end, rest, Smooth(last + (m.total - last) * 0.30f, m.total, in.t));
		return;
	}
	for (size_t i = 0; i < m.strikes.size(); ++i)
	{
		const ab::Strike& k = m.strikes[i];
		const Vec3 span = ShownAt(m, i, foe);
		if (in.t <= span.y) { s = Cut(rest, m, k, (in.t - span.x) / std::max(span.y - span.x, 0.01f), in, static_cast<int>(i)); return; }
		if (i + 1 < m.strikes.size() && in.t < ShownAt(m, i + 1, foe).x)
		{
			const float gap = ShownAt(m, i + 1, foe).x - span.y;
			s = Blend(Cut(rest, m, k, std::min(1.08f, Through(i)), in, static_cast<int>(i)), Cut(rest, m, m.strikes[i + 1], std::max(-0.12f, Through(i + 1)), in, static_cast<int>(i) + 1), Smooth(0.f, 1.f, (in.t - span.y) / std::max(gap, 0.01f)));
			return;
		}
	}
}

Stance Animator::Want(const PoseInput& in, const FigureDef& d, float& rate)
{
	Stance s = Rest(in, d);
	rate = 11.f;
	// Legs first: a gait cycle driven by distance, so feet do not skate.
	const Mat3 turn = Mat3::From({0.f, in.yaw, 0.f});
	const Vec3 local = turn.Inv(Flat(in.vel)) * (1.f / d.scale);
	const float speed = Len2D(local);
	const bool walks = in.gait == Gait::Ground && in.grounded && speed > 25.f;
	run = Damp(run, walks ? Smooth(180.f, 560.f, speed) : 0.f, 9.f, 1.f / 60.f);
	const float go = walks ? Smooth(25.f, 120.f, speed) : 0.f;
	if (go > 0.f)
	{
		const Vec3 dir = Norm(local);
		// While planted, a foot moves back exactly as fast as the body moves forward.
		const float duty = Lerp(0.5f, 0.36f, run), half = StrideLength(speed) * duty * 0.5f, sprint = Smooth(620.f, 880.f, speed);
		for (int i = 0; i < 2; ++i)
		{
			const float turns = phase / (2.f * kPi) + (i ? 0.5f : 0.f), u = turns - std::floor(turns), w = (u - duty) / (1.f - duty);
			const float c = u < duty ? 1.f - 2.f * u / duty : -std::cos(kPi * w), up = u < duty ? 0.f : std::sin(kPi * w);
			const Vec3 f = dir * (c * half) + Vec3(0.f, i ? 9.f : -9.f, up * Lerp(9.f, 30.f + 12.f * sprint, run) + (c < 0.f ? up * 16.f * run : 0.f));
			s.foot[i] = Mix(s.foot[i], f, go);
			s.toe[i] = go * (c > 0.f ? 16.f * up * run + 10.f * c * run : -46.f * run * up + 22.f * c * run);
		}
		const float bob = std::fabs(std::sin(phase));
		s.hip = Mix(s.hip, {0.f, 0.f, -6.f - 6.f * run + bob * (3.f + 8.f * run)}, go);
		s.pelvis = Mix(s.pelvis, {-(4.f * run + 6.f * sprint) * dir.x, std::cos(phase) * 6.f, dir.y * 7.f * run}, go);
		s.chest = Mix(s.chest, {-(5.f + 8.f * sprint) * run * dir.x, -std::cos(phase) * 10.f * (0.4f + run), 0.f}, go);
		s.head.y -= (s.pelvis.y + s.chest.y) * go * 0.6f; s.head.x += 9.f * run * go;
		const float sw = std::cos(phase) * Lerp(13.f, 34.f, run);
		const Vec3 l{-sw + 4.f, -24.f, Lerp(-20.f, 0.f, run) - sw * 0.25f * run}, r{sw + 4.f, 24.f, Lerp(-20.f, 0.f, run) + sw * 0.25f * run};
		const float armed = in.armed && in.main != Gear::None ? 1.f : 0.f;
		s.hand[0] = Mix(s.hand[0], l, go * (s.join != 0.f || in.off != Gear::None ? 0.25f : 1.f));
		if (in.armed && in.aim.style != Style::None && look == Look::Ren) { RunRanged(s, in.aim.style, go * run, sw); }
		else if (armed > 0.f && look == Look::Ren)
		{
			// The blade trails behind a sprint instead of pointing at the ground.
			const float w = go * run;
			if (in.hands == 2) { s.hand[1] = Mix(s.hand[1], Vec3(2.f + sw * 0.2f, 24.f, -6.f), w); s.blade = Mix(s.blade, {-0.80f, 0.30f, 0.12f}, w); s.join *= 1.f - w; s.hand[0] = Mix(s.hand[0], l, w); }
			else { s.hand[1] = Mix(s.hand[1], Vec3(-10.f + sw * 0.35f, 30.f, -10.f), w); s.blade = Mix(s.blade, {-0.82f, 0.30f, -0.34f}, w); if (Shieldy(in.main)) { s.blade = Mix(s.blade, {0.95f, 0.1f, 0.f}, w); } }
		}
		else { s.hand[1] = Mix(s.hand[1], r, go * (1.f - 0.7f * armed)); }
		rate = 18.f;
	}

	// Crouching folds the knees and brings the weight forward, whatever the feet are doing.
	crouch = Damp(crouch, in.low && in.gait == Gait::Ground ? 1.f : 0.f, 10.f, 1.f / 60.f);
	duck = Damp(duck, in.low && in.gait == Gait::Ride ? 1.f : 0.f, 12.f, 1.f / 60.f);
	if (crouch > 0.01f)
	{
		const float k = crouch;
		s.hip = s.hip + Vec3(-7.f, 0.f, -36.f) * k; s.pelvis.x -= 16.f * k; s.chest.x -= 22.f * k; s.head.x += 30.f * k;
		s.foot[0].y -= 5.f * k; s.foot[1].y += 5.f * k;
		if (go < 0.5f) { s.foot[0].x += 11.f * k; s.foot[1].x -= 13.f * k; s.toe[1] -= 34.f * k * (1.f - go); }
		s.hand[0] = Mix(s.hand[0], {24.f, -20.f, -4.f}, 0.6f * k);
	}
	if (in.loaded) { s.join = 0.f; s.hand[0] = {14.f, -12.f, 26.f}; s.chest.x -= 8.f; s.chest.z += 5.f; s.hip.z -= 5.f; }

	const float g01 = in.gaitHold > 0.f ? Clamp01(in.gaitT / in.gaitHold) : 0.f;
	const auto Free = [&] { s.join = 0.f; };
	switch (in.gait)
	{
	case Gait::Air:
	{
		const float up = Clamp(in.vel.z / 640.f, -1.f, 1.f), u = up * 0.5f + 0.5f;
		s.foot[0] = Mix({18.f, -12.f, 30.f}, {30.f, -11.f, 42.f}, u); s.foot[1] = Mix({-22.f, 13.f, 22.f}, {-30.f, 12.f, 10.f}, u); s.toe[0] = -8.f; s.toe[1] = -40.f;
		s.chest = {-10.f * u - 4.f, 0.f, 0.f}; s.hip = {0.f, 0.f, 6.f};
		Free(); s.hand[0] = Mix({12.f, -46.f, 34.f}, {28.f, -26.f, 26.f}, u); s.hand[1] = Mix({-8.f, 46.f, 26.f}, {-16.f, 34.f, 4.f}, u); s.blade = {-0.6f, 0.55f, 0.35f}; rate = 10.f;
		break;
	}
	case Gait::Slide: s.hip = {-16.f, 0.f, -62.f}; s.pelvis = {30.f, 14.f, 0.f}; s.chest = {-12.f, 0.f, 0.f}; s.head = {-10.f, -10.f, 0.f}; s.foot[0] = {66.f, -9.f, 6.f}; s.toe[0] = 28.f; s.foot[1] = {6.f, 17.f, 4.f}; Free(); s.hand[0] = {-34.f, -32.f, 2.f}; s.hand[1] = {8.f, 34.f, 16.f}; s.blade = {-0.8f, 0.5f, 0.3f}; rate = 16.f; break;
	case Gait::Roll:
		s.hip = {4.f, 0.f, -44.f}; s.chest = {-58.f, 0.f, 0.f}; s.head = {-34.f, 0.f, 0.f}; s.foot[0] = {16.f, -11.f, 26.f}; s.foot[1] = {10.f, 11.f, 24.f}; Free(); s.hand[0] = {36.f, -14.f, 6.f}; s.hand[1] = {34.f, 16.f, 6.f};
		s.whole = {-360.f * Smooth(0.f, 0.86f, g01), 0.f, 0.f}; s.pivot = 50.f; s.lift = -8.f; rate = 40.f; break;
	case Gait::Vault: s.pelvis = {-16.f, 20.f, 24.f}; s.chest = {-20.f, 0.f, 0.f}; s.hip = {0.f, 6.f, 0.f}; Free(); s.hand[0] = {22.f, -22.f, -26.f}; s.hand[1] = {-10.f, 40.f, 26.f}; s.foot[0] = {34.f, 14.f, 58.f}; s.foot[1] = {6.f, 32.f, 48.f}; s.toe[0] = 12.f; s.blade = {-0.6f, 0.7f, 0.2f}; rate = 18.f; break;
	case Gait::Climb: case Gait::Ledge:
	{
		// Hands and feet trade places as the body moves. On a ledge both hands stay on the edge.
		const bool ledge = in.gait == Gait::Ledge;
		const float c = std::sin(climb), e = std::cos(climb);
		s.hip = {ledge ? 3.f : 0.f, 0.f, ledge ? 2.f : -4.f}; s.pelvis = {ledge ? 8.f : 4.f, c * 5.f, 0.f}; s.chest = {-4.f, -c * 7.f, c * 5.f}; s.head = {ledge ? 14.f : 22.f, in.look, 0.f}; Free();
		float top = ledge ? 72.f : 52.f;
		if (ledge) { const Vec3 l = turn.Inv(in.ledge - in.pos) * (1.f / d.scale); top = Clamp(l.z - (d.p.hip + d.p.waist) - 3.f, 40.f, 92.f); }
		s.hand[0] = {ledge ? 33.f : 35.f, -20.f + (ledge ? 6.f * c : 0.f), top + (ledge ? 0.f : 20.f * c)}; s.hand[1] = {ledge ? 33.f : 35.f, 20.f + (ledge ? 6.f * c : 0.f), top + (ledge ? 0.f : -20.f * c)};
		s.foot[0] = {27.f, -14.f, 34.f - (ledge ? 5.f * e : 18.f * c)}; s.foot[1] = {27.f, 14.f, 22.f + (ledge ? 5.f * e : 18.f * c)}; s.toe[0] = s.toe[1] = 34.f; s.elbow = s.elbowL = -0.4f; rate = 16.f;
		break;
	}
	case Gait::Mantle: { const float u = g01; Free(); s.hip = {Lerp(4.f, 0.f, u), 0.f, -26.f * std::sin(u * kPi)}; s.chest = {-34.f * std::sin(u * kPi), 0.f, 0.f}; s.hand[0] = Mix({34.f, -19.f, 64.f}, {18.f, -22.f, -34.f}, Smooth(0.f, 0.7f, u)); s.hand[1] = Mix({34.f, 19.f, 64.f}, {18.f, 22.f, -34.f}, Smooth(0.f, 0.7f, u)); s.foot[0] = Mix({24.f, -13.f, 30.f}, {24.f, -12.f, 20.f * (1.f - u)}, u); s.foot[1] = Mix({20.f, 13.f, 6.f}, {-10.f, 12.f, 0.f}, u); rate = 18.f; break; }
	case Gait::WallRun: { const float side = Dot(turn.y, in.wall) > 0.f ? -1.f : 1.f; const float sw = std::cos(phase); s.whole = {0.f, 0.f, -side * 20.f}; s.pivot = 0.f; Free(); for (int i = 0; i < 2; ++i) { const float a = phase + (i ? kPi : 0.f); s.foot[i] = {std::cos(a) * 46.f, (i ? 9.f : -9.f) + side * 14.f, 16.f + 28.f * std::max(0.f, -std::sin(a))}; s.toe[i] = -14.f; } s.hip = {0.f, 0.f, -4.f}; s.chest = {-14.f, -sw * 12.f, 0.f}; s.hand[side > 0.f ? 1 : 0] = {16.f, side * 44.f, 24.f}; s.hand[side > 0.f ? 0 : 1] = {-sw * 24.f, -side * 32.f, 10.f}; s.blade = {-0.8f, 0.3f, 0.2f}; rate = 20.f; break; }
	case Gait::Swing: { const float a = std::sin(g01 * kPi * 2.f - 0.6f); Free(); s.hand[0] = {4.f, -13.f, 88.f}; s.hand[1] = {4.f, 13.f, 88.f}; s.foot[0] = {Lerp(-40.f, 44.f, a * 0.5f + 0.5f), -9.f, 24.f}; s.foot[1] = {Lerp(-52.f, 38.f, a * 0.5f + 0.5f), 9.f, 16.f}; s.pelvis = {a * 22.f, 0.f, 0.f}; rate = 16.f; break; }
	case Gait::Dash: s.whole = {-38.f, 0.f, 0.f}; s.pivot = 100.f; Free(); s.hand[0] = {-30.f, -34.f, 12.f}; s.hand[1] = {-36.f, 32.f, 6.f}; s.blade = {-1.f, 0.1f, 0.f}; s.foot[0] = {-14.f, -8.f, 22.f}; s.foot[1] = {-34.f, 9.f, 14.f}; s.toe[0] = s.toe[1] = -50.f; rate = 26.f; break;
	case Gait::Cloud: { const float w = std::sin(clock * 5.f); s.whole = {-26.f - 8.f * Smooth(200.f, 900.f, speed), 0.f, 4.f * w}; s.pivot = 100.f; Free(); s.hand[0] = {-14.f, -48.f, 26.f + 4.f * w}; s.hand[1] = {-14.f, 48.f, 26.f - 4.f * w}; s.blade = {-0.8f, 0.6f, 0.f}; s.foot[0] = {4.f, -8.f, 18.f + 5.f * w}; s.foot[1] = {-26.f, 9.f, 12.f - 5.f * w}; s.toe[0] = s.toe[1] = -44.f; rate = 8.f; break; }
	case Gait::Hook: s.whole = {-20.f, 0.f, 0.f}; s.pivot = 100.f; Free(); s.hand[0] = {30.f, -8.f, 84.f}; s.hand[1] = {-24.f, 32.f, 0.f}; s.foot[0] = {-4.f, -8.f, 22.f}; s.foot[1] = {-30.f, 9.f, 12.f}; s.toe[0] = s.toe[1] = -40.f; rate = 14.f; break;
	case Gait::Swim: { const float a = clock * 4.2f; s.whole = {-58.f, 0.f, 0.f}; s.pivot = 110.f; Free(); s.hand[0] = {24.f * std::cos(a) + 12.f, -36.f, 34.f + 26.f * std::sin(a)}; s.hand[1] = {24.f * std::cos(a) + 12.f, 36.f, 34.f + 26.f * std::sin(a)}; s.foot[0] = {-12.f + 13.f * std::sin(a * 1.6f), -10.f, 12.f}; s.foot[1] = {-12.f - 13.f * std::sin(a * 1.6f), 10.f, 12.f}; s.toe[0] = s.toe[1] = -50.f; rate = 10.f; break; }
	case Gait::Ride:
	{
		const float quick = Smooth(700.f, 1900.f, speed);
		s.join = 0.f; s.pelvis = {-3.f - 9.f * quick, 0.f, 0.f}; s.chest = {-2.f - 17.f * quick, 0.f, 0.f}; s.head = {4.f + 22.f * quick, in.look, 0.f}; s.hip = {}; rate = 12.f;
		s.hand[0] = {26.f, -8.f, 2.f}; s.hand[1] = {26.f, 8.f, 2.f};
		break;
	}
	default: break;
	}
	// Whatever the legs are doing, both hands stay on what he carries. In the water he pushes it ahead of him.
	if (in.bears) { s.join = 0.f; const float up = in.gait == Gait::Swim ? 34.f : -16.f, out = in.gait == Gait::Swim ? 52.f : 37.f; s.hand[0] = {out, -17.f, up}; s.hand[1] = {out, 17.f, up}; if (in.gait != Gait::Swim) { s.chest.x += 5.f; s.hip.z -= 2.f; } s.elbow = s.elbowL = 0.f; }
	if (in.act == Act::Slay && in.gait == Gait::Ledge)
	{
		// One hand keeps the edge, the other takes his belt and pulls him over.
		const float k = Smooth(0.05f, 0.34f, in.t), pull = Smooth(0.40f, 0.62f, in.t);
		s.hand[1] = Mix(s.hand[1], {30.f, 22.f, 96.f}, k); s.hand[1] = Mix(s.hand[1], {-20.f, 44.f, 6.f}, pull); s.chest.y += 34.f * pull; rate = 26.f;
	}
	if (in.gait != Gait::Ground && in.gait != Gait::Air && in.gait != Gait::Ride) { return s; }

	const float h01 = in.hold > 0.f ? Clamp01(in.t / in.hold) : 0.f;
	switch (in.act)
	{
	case Act::Aim: case Act::Reload: if (in.aim.style != Style::None) { AimPose(s, in, clock, go); rate = in.act == Act::Reload ? 20.f : 34.f; } break;
	case Act::Attack: if (in.move) { const Vec3 f0 = s.foot[0], f1 = s.foot[1]; Strike(s, in, d); if (go > 0.6f && look != Look::Ren) { s.foot[0] = Mix(s.foot[0], f0, 0.5f); s.foot[1] = Mix(s.foot[1], f1, 0.5f); } rate = 46.f; } break;
	case Act::Charge: s.hip.z -= 14.f; s.chest = {-6.f, 40.f, 0.f}; s.head = {0.f, -44.f, 0.f}; s.hand[1] = {-24.f, 28.f, 34.f}; s.blade = {-0.62f, 0.35f, 0.70f}; s.edge = {0.3f, 0.f, 0.9f}; s.hand[0] = {30.f, -12.f, 22.f}; s.foot[0] = {28.f, -15.f, 0.f}; s.foot[1] = {-32.f, 18.f, 0.f}; s.join = in.hands == 2 ? 30.f : 0.f; if (Shieldy(in.main)) { s.blade = {0.7f, 0.7f, 0.f}; s.edge = {0.f, 0.f, 1.f}; } rate = 14.f; if (!in.grounded) { s.hand[1] = {8.f, 10.f, 66.f}; s.hand[0] = {8.f, -8.f, 66.f}; s.blade = {0.3f, 0.f, -0.95f}; s.join = 0.f; s.foot[0] = {20.f, -12.f, 44.f}; s.foot[1] = {-14.f, 12.f, 30.f}; } break;
	case Act::Guard: s.hip.z -= 7.f; s.pelvis.y = 20.f; s.chest = {-5.f, 4.f, 0.f}; s.head = {0.f, -24.f, 0.f}; if (go < 0.3f) { s.foot[0] = {20.f, -14.f, 0.f}; s.foot[1] = {-20.f, 17.f, 0.f}; }
		if (Shieldy(in.main)) { s.hand[1] = {38.f, 2.f, 18.f}; s.blade = {0.03f, 1.f, 0.f}; s.edge = {0.f, 0.f, 1.f}; }
		else if (in.hands == 2) { s.hand[1] = {30.f, 16.f, 14.f}; s.blade = {0.05f, -0.72f, 0.68f}; s.edge = {1.f, 0.f, 0.f}; s.join = in.main == Gear::BriarSpear ? 34.f : -34.f; }
		else if (in.hands == 3) { s.hand[1] = {36.f, -4.f, 26.f}; s.hand[0] = {38.f, 4.f, 22.f}; s.blade = {0.2f, -0.7f, 0.68f}; s.blade2 = {0.2f, 0.7f, 0.68f}; s.edge = {1.f, 0.f, 0.f}; }
		else { s.hand[1] = {33.f, 15.f, 14.f}; s.blade = {0.16f, -0.66f, 0.73f}; s.edge = {1.f, 0.f, 0.2f}; s.hand[0] = {27.f, -14.f, 24.f}; }
		rate = 34.f; break;
	case Act::Dodge: s.hip.z -= 26.f; s.chest = {-22.f, 0.f, 0.f}; s.head = {14.f, 0.f, 0.f}; s.foot[0] = {34.f, -18.f, 0.f}; s.foot[1] = {-34.f, 20.f, 6.f}; s.hand[0] = {10.f, -40.f, 12.f}; s.join = 0.f; rate = 24.f; break;
	case Act::Roll:
	{
		// Low and forward, over the right shoulder with the legs drawn in, and up through one knee. The more tired, the longer on it.
		const float span = Tune().rollTime, up = Smooth(0.f, 0.10f, in.t), open = Smooth(span * 0.66f, span * 0.90f, in.t), stand = Smooth(Lerp(span, in.hold, 0.25f), in.hold, in.t);
		const float round = Smooth(0.02f, span * 0.88f, in.t), over = std::sin(round * kPi), tuck = up * (1.f - open), knee = open * (1.f - stand);
		const Stance idle = s;
		const auto Three = [&](Vec3 Stance::*part, const Vec3& curled, const Vec3& kneels) { s.*part = (idle.*part) * ((1.f - up) + up * open * stand) + curled * tuck + kneels * knee * up; };
		Three(&Stance::hip, {2.f, 0.f, -40.f}, {4.f, 0.f, -36.f}); Three(&Stance::pelvis, {-22.f, 8.f, 0.f}, {-10.f, 0.f, 0.f}); Three(&Stance::chest, {-52.f, -26.f, 0.f}, {-24.f, -8.f, 0.f}); Three(&Stance::head, {-40.f, -16.f, 0.f}, {16.f, 6.f, 0.f});
		const auto Pair = [&](Vec3 (Stance::*part)[2], int i, const Vec3& curled, const Vec3& kneels) { (s.*part)[i] = (idle.*part)[i] * ((1.f - up) + up * open * stand) + curled * tuck + kneels * knee * up; };
		Pair(&Stance::hand, 0, {30.f, 2.f, -4.f}, {20.f, -26.f, -20.f}); Pair(&Stance::hand, 1, {34.f, -8.f, 14.f}, {12.f, 30.f, -12.f});
		Pair(&Stance::foot, 0, {20.f, -9.f, 34.f}, {30.f, -13.f, 0.f}); Pair(&Stance::foot, 1, {8.f, 10.f, 26.f}, {-26.f, 14.f, 5.f});
		s.toe[0] = Lerp(idle.toe[0] * (1.f - up), 0.f, open) - 30.f * tuck; s.toe[1] = -30.f * tuck - 38.f * knee;
		// The weapon lies across him, where the roll has its axle, so that it neither digs into the ground nor swings about.
		s.blade = Norm(idle.blade * (1.f - up + up * stand + 0.001f) + Vec3(0.15f, -0.95f, 0.22f) * tuck + Vec3(-0.55f, 0.55f, -0.10f) * knee); s.join = 0.f;
		s.whole = {-360.f * round, 0.f, -24.f * over}; s.pivot = 52.f; rate = 40.f;
		break;
	}
	case Act::Stagger: case Act::Reel: { const float k = std::sin(Clamp01(in.t / std::max(in.hold, 0.1f)) * kPi); s.chest = {24.f * k, 18.f * k, -10.f * k}; s.pelvis = {10.f * k, 0.f, 0.f}; s.head = {18.f * k, 0.f, 0.f}; s.hip = {-10.f * k, 0.f, -10.f}; s.foot[1] = {-34.f, 16.f, 0.f}; s.hand[0] = {-8.f, -42.f, 26.f}; s.hand[1] = {-10.f, 44.f, 30.f}; s.join = 0.f; rate = 22.f; break; }
	case Act::GuardBroken: s.hip = {-6.f, 0.f, -26.f}; s.chest = {-34.f, 16.f, 0.f}; s.head = {-14.f, 0.f, 0.f}; s.hand[0] = {14.f, -28.f, -20.f}; s.hand[1] = {8.f, 38.f, -18.f}; s.blade = {0.4f, 0.4f, -0.8f}; s.join = 0.f; s.foot[0] = {24.f, -16.f, 0.f}; s.foot[1] = {-28.f, 18.f, 0.f}; rate = 16.f; break;
	case Act::Heal: s.hand[0] = Mix({14.f, -20.f, -8.f}, {17.f, -4.f, 46.f}, Smooth(0.1f, 0.5f, in.t) * (1.f - Smooth(0.8f, 1.05f, in.t))); s.head.x = 14.f; s.join = 0.f; break;
	case Act::Cast: case Act::Awaken: { const float k = std::sin(std::min(1.f, h01 * 1.3f) * kPi * 0.5f); s.join = 0.f; if (in.act == Act::Awaken) { s.chest = {16.f * k, 0.f, 0.f}; s.head = {12.f * k, 0.f, 0.f}; s.hand[0] = {-6.f, -52.f, 34.f * k}; s.hand[1] = {-6.f, 52.f, 34.f * k}; s.blade = {0.2f, 0.7f, 0.6f}; s.lift = 7.f * k; } else { s.hand[0] = Mix({18.f, -20.f, 6.f}, {54.f, -8.f, 34.f}, k); s.chest.y = -24.f * k; } rate = 22.f; break; }
	case Act::Pincer: s.hip.z -= 22.f; s.chest = {-20.f, -30.f, 0.f}; s.head = {10.f, 24.f, 0.f}; s.hand[1] = Dir(Lerp(70.f, -70.f, Smooth(0.10f, 0.34f, in.t)), 6.f) * 46.f + Vec3(4.f, 6.f, 18.f); s.blade = Dir(Lerp(95.f, -90.f, Smooth(0.10f, 0.34f, in.t)), 0.f); s.edge = {0.f, -1.f, 0.f}; s.join = 0.f; s.foot[0] = {44.f, -18.f, 0.f}; s.foot[1] = {-40.f, 20.f, 0.f}; rate = 36.f; break;
	case Act::Sheathe: s.hand[1] = Mix({30.f, 4.f, 4.f}, {12.f, -14.f, -14.f}, h01); s.blade = Mix({0.4f, -0.8f, 0.2f}, {-0.86f, -0.4f, -0.3f}, h01); s.hand[0] = {12.f, -20.f, -16.f}; s.join = 0.f; s.head.x = -8.f; rate = 18.f; break;
	case Act::Rush: s.hip.z -= 16.f; s.pelvis.x = -14.f; s.chest = {-20.f, 10.f, 0.f}; s.head = {24.f, -10.f, 0.f}; s.hand[1] = {4.f, 16.f, 14.f}; s.blade = {1.f, 0.f, 0.f}; s.edge = {0.f, 0.f, 1.f}; s.join = in.hands == 2 ? 36.f : 0.f; rate = 24.f; break;
	case Act::Slay:
	{
		s.join = 0.f; rate = 24.f;
		if (in.way == Way::Above)
		{
			// Both hands bring the blade down with her whole weight, and she lands on one knee.
			const float land = Smooth(in.hold - 0.56f, in.hold - 0.46f, in.t), up = Smooth(in.hold - 0.22f, in.hold, in.t), k = land * (1.f - up);
			s.hand[1] = Mix({6.f, 14.f, 66.f}, {34.f, 4.f, -16.f}, land); s.hand[0] = Mix({4.f, -14.f, 62.f}, {30.f, -6.f, -8.f}, land);
			s.blade = Mix({-0.2f, 0.f, 1.f}, {0.35f, 0.f, -0.94f}, land); s.edge = {1.f, 0.f, 0.f};
			s.hip.z -= 48.f * k; s.chest.x = Lerp(12.f, -38.f, land) * (1.f - up); s.foot[0] = {28.f, -16.f, 0.f}; s.foot[1] = {-30.f, 16.f, 4.f}; s.toe[1] = -50.f * k;
			break;
		}
		const float grab = Smooth(0.03f, 0.20f, in.t);
		s.foot[0] = {20.f, -14.f, 0.f}; s.foot[1] = {-16.f, 16.f, 0.f};
		if (in.gentle)
		{
			// Arms round the neck, then down with him so that nothing falls loudly.
			const float sink = Smooth(0.55f, 1.05f, in.t) * (1.f - Smooth(in.hold - 0.24f, in.hold, in.t));
			s.hand[0] = Mix(s.hand[0], {30.f, 6.f, 40.f}, grab); s.hand[1] = Mix({30.f, -4.f, 42.f}, {24.f, -8.f, 46.f}, Smooth(0.3f, 0.5f, in.t));
			s.blade = {-0.3f, 0.4f, -0.85f}; s.chest.x = 8.f - 30.f * sink; s.hip.z -= 8.f + 40.f * sink; s.head.x = -8.f;
			break;
		}
		// A hand over the mouth, and one short thrust.
		const float bite = Smooth(0.32f, 0.42f, in.t), draw = Smooth(0.58f, 0.80f, in.t);
		s.hand[0] = Mix(s.hand[0], {32.f, 2.f, 44.f}, grab * (1.f - draw));
		s.hand[1] = Mix(Mix({-14.f, 34.f, 2.f}, {26.f, 14.f, 6.f}, bite), {2.f, 34.f, -10.f}, draw);
		s.blade = Mix(Vec3(0.94f, -0.30f, 0.12f), Vec3(0.5f, 0.4f, -0.75f), draw); s.edge = {0.f, 0.f, 1.f};
		s.chest = {-8.f * grab, Lerp(24.f, -16.f, bite) * (1.f - draw), 0.f}; s.hip.z -= 9.f * grab * (1.f - draw);
		break;
	}
	case Act::Held:
	{
		// Pulled back onto his heels, hands at his throat, and then the strength goes.
		const float k = Smooth(0.05f, 0.18f, in.t), weak = in.hold > 1.7f ? Smooth(0.55f, 1.0f, in.t) : 0.f, fight = std::sin(clock * 23.f) * 5.f * (1.f - weak);
		s.join = 0.f; s.chest = {20.f * k, fight, 0.f}; s.head = {22.f * k, 0.f, -fight}; s.hip = {-5.f * k, 0.f, -8.f * k - 44.f * weak};
		s.hand[0] = Mix({14.f, -9.f, 40.f}, {2.f, -24.f, -18.f}, weak); s.hand[1] = Mix({14.f, 9.f, 38.f}, {2.f, 24.f, -18.f}, weak); s.blade = {0.2f, 0.3f, -0.9f}; rate = 26.f;
		break;
	}
	case Act::Lifted: s.whole = {62.f, 0.f, 14.f * std::sin(clock * 5.f)}; s.pivot = 90.f; s.hand[0] = {-10.f, -46.f, 30.f}; s.hand[1] = {-10.f, 46.f, 30.f}; s.foot[0] = {16.f, -13.f, 24.f}; s.foot[1] = {-6.f, 14.f, 14.f}; s.join = 0.f; rate = 14.f; break;
	case Act::Suspended: s.lift = 36.f + 5.f * std::sin(clock * 2.f); s.chest = {20.f, 0.f, 0.f}; s.head = {24.f, 0.f, 0.f}; s.hand[0] = {-8.f, -48.f, 14.f}; s.hand[1] = {-8.f, 48.f, 14.f}; s.foot[0] = {-6.f, -9.f, 8.f}; s.foot[1] = {-14.f, 9.f, 2.f}; s.toe[0] = s.toe[1] = -50.f; s.join = 0.f; rate = 8.f; break;
	case Act::Exposed: s.hip = {-8.f, 0.f, -46.f}; s.chest = {-30.f, 0.f, 6.f * std::sin(clock * 6.f)}; s.head = {-16.f, 0.f, 0.f}; s.foot[0] = {28.f, -18.f, 0.f}; s.foot[1] = {-34.f, 17.f, 6.f}; s.toe[1] = -60.f; s.hand[0] = {26.f, -18.f, -20.f}; s.hand[1] = {24.f, 32.f, -10.f}; s.blade = {0.3f, 0.3f, -0.9f}; s.join = 0.f; rate = 10.f; break;
	case Act::Dead: { const float k = Smooth(0.05f, 0.9f, in.t); s.whole = {80.f * k, 0.f, 9.f * k}; s.pivot = 4.f; s.lift = 9.f * k; s.hip.z = -30.f * std::sin(k * kPi); s.hand[0] = {-2.f, -46.f, 14.f}; s.hand[1] = {-2.f, 48.f, 6.f}; s.blade = {0.3f, 1.f, 0.f}; s.foot[0] = {-2.f, -14.f, 4.f}; s.foot[1] = {4.f, 15.f, 8.f}; s.join = 0.f; rate = 12.f; if (in.carried) { s.whole = {84.f, 0.f, 0.f}; s.pivot = 0.f; s.lift = 139.f; s.hip.z = 0.f; s.chest = {-62.f, 0.f, 0.f}; s.head = {-26.f, 0.f, 0.f}; s.pelvis.x = -14.f; s.hand[0] = {10.f, -22.f, 40.f}; s.hand[1] = {10.f, 22.f, 38.f}; rate = 40.f; } break; }
	case Act::Dormant: s.hip.z = -44.f; s.chest = {-30.f, 0.f, 0.f}; s.head = {-24.f, 0.f, 0.f}; s.foot[0] = {24.f, -17.f, 0.f}; s.foot[1] = {-26.f, 17.f, 5.f}; s.toe[1] = -60.f; s.hand[0] = {26.f, -14.f, -14.f}; s.hand[1] = {24.f, 14.f, 0.f}; s.blade = {0.1f, 0.1f, -1.f}; s.join = 0.f; rate = 5.f; break;
	default: break;
	}
	return s;
}

/** Puts a rider on the horse as it stands this very frame: seat in the saddle, feet in the stirrups, free hands on the reins. */
void Animator::Sit(Stance& s, const PoseInput& in, const FigureDef& d, float w) const
{
	const HorseRig& h = *in.horse;
	const HorseShape& S = GetShape(h.Who());
	const Frame3 me{Mat3::From({0.f, facing, 0.f}), at};
	const auto Local = [&](const Vec3& v) { return me.Inv(v) * (1.f / d.scale); };
	const float quick = Smooth(700.f, 1900.f, Len2D(in.vel));
	const Vec3 seat = Local(h.On(HB::Loin, S.seat));
	const Vec3 fwd = me.m.Inv(h.World(HB::Loin).m.x), right = me.m.Inv(h.World(HB::Loin).m.y);
	const float pitch = std::asin(Clamp(fwd.z, -1.f, 1.f)) / kDeg, roll = std::asin(Clamp(-right.z, -1.f, 1.f)) / kDeg;
	// At speed she stands in the stirrups and lets her knees take the bounce.
	const Vec3 calm{seat.x - 3.f, seat.y, seat.z + 11.f + 6.f * quick};
	const Vec3 level{S.seat.x / d.scale - 3.f, seat.y, S.seat.z / d.scale + 11.f + 6.f * quick};
	const float ease = 0.45f * quick * (1.f - Smooth(10.f, 26.f, std::fabs(seat.z - S.seat.z / d.scale)));
	const Vec3 hip = Mix(calm, level, ease) - Vec3(0.f, 0.f, d.p.hip);
	s.hip = Mix(s.hip, hip, w);
	s.pelvis = Mix(s.pelvis, s.pelvis + Vec3(pitch * 0.55f, 0.f, roll * 0.9f), w);
	s.chest = Mix(s.chest, s.chest + Vec3(-pitch * 0.5f - 58.f * duck, in.twist * 0.8f, -roll * 0.45f), w);
	s.head.y = Lerp(s.head.y, s.head.y - in.twist * 0.15f, w);
	s.whole = s.whole * (1.f - w); s.lift *= 1.f - w; s.knees = w;
	for (int i = 0; i < 2; ++i)
	{
		Vec3 iron = S.stirrup; if (i == 0) { iron.y = -iron.y; }
		const Vec3 f = Local(h.On(HB::Loin, iron));
		s.foot[i] = Mix(s.foot[i], f + Vec3(-3.f, 0.f, 0.f), w); s.toe[i] = Lerp(s.toe[i], 9.f, w);
	}
	// The chest is where Solve will put it.
	const Mat3 pelvis = Mat3::From(R(s.pelvis));
	const Vec3 chest = Vec3(0.f, 0.f, d.p.hip) + s.hip + pelvis.Apply({d.p.lean, 0.f, d.p.waist});
	const bool busy = in.act == Act::Attack || in.act == Act::Charge || in.act == Act::Guard || in.act == Act::Cast || in.act == Act::Heal || in.act == Act::Awaken;
	for (int i = 0; i < 2; ++i)
	{
		if (i == 1 && busy) { continue; }
		if (i == 0 && in.act == Act::Heal) { continue; }
		if ((in.act == Act::Aim || in.act == Act::Reload) && (i == 1 || in.aim.style != Style::Thrown)) { continue; }
		const Vec3 rein = Local(h.On(HB::Neck1, S.horn + Vec3(S.hold.x, i ? S.hold.y : -S.hold.y, S.hold.z)));
		s.hand[i] = Mix(s.hand[i], rein - chest, w);
		// A low neck, or one stretched out at speed, is further than her arms: she bends down to it and lifts her face again.
		float bent = 0.f;
		for (int n = 0; n < 4; ++n)
		{
			const Vec3 shoulder = chest + (pelvis * Mat3::From(R(s.chest))).Apply({0.f, i ? d.p.shoulderW : -d.p.shoulderW, d.p.shoulderZ});
			const float lean = std::min((Dist(shoulder, rein) - (d.p.upper + d.p.fore) * 0.985f) * 1.5f, 32.f - bent);
			if (lean < 0.1f) { break; }
			bent += lean; s.chest.x -= lean * w; s.head.x += lean * 0.75f * w;
		}
		// Thumbs up and a little inward, wrists straight. The rein comes in from below. Where the arms reach far down the thumbs lean back with them.
		const Vec3 up = Norm(Vec3(-0.30f, i ? -0.20f : 0.20f, 0.93f)), arm = Norm(rein - chest - (pelvis * Mat3::From(R(s.chest))).Apply({0.f, i ? d.p.shoulderW : -d.p.shoulderW, d.p.shoulderZ}));
		s.rein[i] = Norm(up - arm * (Dot(up, arm) * 0.4f)) * w;
	}
}
void Animator::Limb(const Vec3& a, const Vec3& target, float l0, float l1, const Vec3& pole, Joint upper, Joint lower, Joint end, const Vec3& fwd, bool leg)
{
	const Vec3 d = target - a, n = Norm(d, {0.f, 0.f, -1.f});
	const float D = Clamp(Len(d), std::fabs(l0 - l1) + 2.f, l0 + l1 - 0.6f), c = Clamp((l0 * l0 + D * D - l1 * l1) / (2.f * l0 * D), -1.f, 1.f);
	Vec3 side = Norm(pole - n * Dot(pole, n), {leg ? 1.f : -1.f, 0.f, 0.1f});
	if (!leg)
	{
		// When a hand passes the line its elbow hangs from, the elbow would change sides from one frame to the next. It swings round instead.
		Vec3& last = elbow[upper == Joint::ArmL ? 0 : upper == Joint::ArmR ? 1 : 2 + (static_cast<int>(upper) - static_cast<int>(Joint::ArmL2)) / 3];
		const Vec3 was = Norm(last - n * Dot(last, n), side);
		const float turn = std::acos(Clamp(Dot(was, side), -1.f, 1.f)) / kDeg;
		if (!fresh && turn > elbowMost) { const float swung = std::copysign(elbowMost, Dot(Cross(was, side), n)) * kDeg; side = was * std::cos(swung) + Cross(n, was) * std::sin(swung); }
		last = side;
	}
	const Vec3 mid = a + n * (l0 * c) + side * (l0 * std::sqrt(std::max(0.f, 1.f - c * c))), tip = a + n * D;
	const Vec3 front = leg ? side : -side;
	joints[static_cast<size_t>(upper)] = Aim(a, mid - a, front);
	joints[static_cast<size_t>(lower)] = Aim(mid, tip - mid, front);
	joints[static_cast<size_t>(end)] = Aim(tip, leg ? Vec3(0.f, 0.f, -1.f) : tip - mid, leg ? fwd : front);
}

void Animator::Solve(const Stance& s, const FigureDef& d)
{
	const Proportions& p = d.p;
	const auto J = [this](Joint j) -> Frame3& { return joints[static_cast<size_t>(j)]; };
	Frame3& pelvis = J(Joint::Pelvis);
	pelvis.pos = Vec3(0.f, 0.f, p.hip) + s.hip; pelvis.m = Mat3::From(R(s.pelvis));
	Frame3& chest = J(Joint::Chest);
	chest.pos = pelvis.Apply({p.lean, 0.f, p.waist}); chest.m = pelvis.m * Mat3::From(R(s.chest));
	Frame3& head = J(Joint::Head);
	head.pos = chest.Apply({0.f, 0.f, p.neck}); head.m = chest.m * Mat3::From(R(s.head));
	J(Joint::Back) = {chest.m, chest.Apply(kBackAt)};
	J(Joint::Tail) = {pelvis.m, pelvis.Apply({-14.f, 0.f, 0.f})};

	const bool bow = HeldLikeBow(StyleOf(held));
	// Put away: light blades hang at the hip, long ones cross the back.
	const auto Stow = [&] {
		if (StyleOf(stowed) != Style::None) { bool hip = false; const Frame3 f = StowRanged(StyleOf(stowed), hip); const Frame3& on = hip ? pelvis : chest; J(Joint::Grip) = J(Joint::GripL) = {on.m * f.m, on.Apply(f.pos)}; return; }
		const Gear kin = stowed == Gear::BalanceScales ? stowed : GripOf(stowed); // too wide for a hip
		const bool light = kin == Gear::Refrain || kin == Gear::SpindleKnives || kin == Gear::DustFans || kin == Gear::RegentSwords || kin == Gear::ShardRapier || kin == Gear::WatchSword || kin == Gear::Hook;
		if (light) { J(Joint::Grip) = {pelvis.m * Hold({-0.80f, -0.16f, -0.52f}, {0.f, 0.f, 1.f}), pelvis.Apply({14.f, -19.f, 12.f})}; J(Joint::GripL) = {pelvis.m * Hold({-0.80f, 0.16f, -0.52f}, {0.f, 0.f, 1.f}), pelvis.Apply({14.f, 19.f, 12.f})}; }
		else { J(Joint::Grip) = {chest.m * Hold({0.f, 0.52f, 0.85f}, kin == Gear::FrostShield ? Vec3(-0.2f, 0.85f, -0.52f) : Vec3(-1.f, 0.f, 0.f)), chest.Apply({-19.f, 0.f, 20.f})}; J(Joint::GripL) = J(Joint::Grip); }
	};
	// Legs.
	for (int i = 0; i < 2; ++i)
	{
		const float side = i ? 1.f : -1.f;
		const Vec3 root = pelvis.Apply({0.f, side * p.hipW, -3.f});
		const Mat3 foot = Mat3::From({s.toe[i], s.pelvis.y * 0.6f + side * 7.f, 0.f});
		const Vec3 ankle = s.foot[i] + foot.Apply({-s.toe[i] < 0.f ? 0.f : 0.f, 0.f, p.ankle}) + Vec3(0.f, 0.f, std::max(0.f, std::sin(-s.toe[i] * kDeg)) * 12.f);
		const Joint a = i ? Joint::LegR : Joint::LegL, b = i ? Joint::ShinR : Joint::ShinL, c = i ? Joint::FootR : Joint::FootL;
		Limb(root, ankle, p.thigh, p.shin, pelvis.m.x + Vec3(0.f, side * (0.16f + 0.55f * s.knees), 0.f) + pelvis.m.z * (0.15f + 0.35f * s.knees), a, b, c, foot.x, true);
		J(c).m = foot;
	}
	// Arms. The right hand leads, the left joins the shaft when asked.
	const auto Pole = [&](float side, float lift) { return chest.m.Apply(Vec3(-0.75f, side * (0.55f + 0.5f * Clamp01(lift)), -0.75f + 1.5f * lift)); };
	const auto Fist = [&](Joint hand, const Vec3& blade, bool left) { Grasp(J(hand).m, blade, left); };
	const Vec3 shoulderR = chest.Apply({0.f, p.shoulderW, p.shoulderZ}), shoulderL = chest.Apply({0.f, -p.shoulderW, p.shoulderZ});
	// The Keeper of Fares has a chest like a barrel and fists to match. A hand that is drawn back goes round it.
	const auto Round = [&](const Vec3& hand, float side)
	{
		if (look != Look::KeeperOfFares) { return hand; }
		Vec3 v = chest.Inv(hand);
		const float out = side * v.y, close = Smooth(-20.f, 4.f, v.z) * (1.f - Smooth(36.f, 58.f, v.z)) * (1.f - Smooth(4.f, 26.f, v.x));
		v.y = side * std::max(out, Lerp(out, 35.f, close));
		return chest.Apply(v);
	};
	Limb(shoulderR, Round(chest.pos + s.hand[1], 1.f), p.upper, p.fore, Pole(1.f, s.elbow), Joint::ArmR, Joint::ForeR, Joint::HandR, {}, false);
	const Mat3 grip = Hold(s.blade, s.edge);
	const Vec3 palm = kPalm;
	// An open hand hangs with its thumb to the front and its palm to the body.
	const auto Open = [&](Joint hand, bool left) { Frame3& h = J(hand); h.m.y = left ? h.m.x : h.m.x * -1.f; h.m.x = Cross(h.m.y, h.m.z); };
	const auto Rein = [&](int i) { const float w = Len(s.rein[i]); if (w > 0.01f) { Mat3& m = J(i ? Joint::HandR : Joint::HandL).m; Mat3 g = m; Grasp(g, s.rein[i], i == 0); m = Toward(m, g, std::min(w, 1.f)); } };
	// How a hand lies on what it holds can change over from one pose to the next, and where the shaft runs along the arm it turns right round. It takes a moment for that.
	const auto Ease = [&](int i)
	{
		Mat3& m = J(i ? Joint::HandR : Joint::HandL).m; Mat3& last = wrists[i];
		const Mat3 was = chest.m * last; const float turn = std::acos(Clamp((Dot(was.x, m.x) + Dot(was.y, m.y) + Dot(was.z, m.z) - 1.f) * 0.5f, -1.f, 1.f)) / kDeg;
		if (!fresh && turn > wristMost) { m = Toward(was, m, wristMost / turn); }
		last = {chest.m.Inv(m.x), chest.m.Inv(m.y), chest.m.Inv(m.z)};
	};
	Open(Joint::HandR, false);
	if (!bow)
	{
		if (held != Gear::None && !Shieldy(held)) { Fist(Joint::HandR, grip.x, false); }
		else { Rein(1); }
		Ease(1);
		J(Joint::Grip) = {grip, J(Joint::HandR).Apply(palm) - grip.x * (s.slide * (1.f - s.lefty))};
	}
	Vec3 left = chest.pos + s.hand[0];
	if (s.join != 0.f && !bow)
	{
		const Vec3 on = J(Joint::Grip).pos + grip.x * s.join;
		const float w = Clamp01(std::fabs(s.join) / 18.f);
		left = Mix(left, on + Norm(shoulderL - on) * 7.f, w);
	}
	Limb(shoulderL, Round(left, -1.f), p.upper, p.fore, Pole(-1.f, s.elbowL), Joint::ArmL, Joint::ForeL, Joint::HandL, {}, false);
	Open(Joint::HandL, true);
	if (std::fabs(s.join) > 12.f || s.lefty > 0.5f) { Fist(Joint::HandL, grip.x, true); }
	else if (!bow) { Rein(0); }
	if (!bow) { Ease(0); }
	if (s.lefty > 0.f && !bow) { J(Joint::Grip).pos = Mix(J(Joint::Grip).pos, J(Joint::HandL).Apply(palm) - grip.x * s.slide, s.lefty); }
	if (bow)
	{
		Fist(Joint::HandL, grip.y, true); J(Joint::Grip) = {grip, J(Joint::HandL).Apply(palm)};
		if (s.nock > 0.f)
		{
			// The string is pulled straight back from the mark, so both hands come onto that line. What an arm cannot reach, the bow makes up for by turning to the fingers.
			const auto Pull = [&] { return J(Joint::Grip).Apply({0.f, 0.f, 1.8f}) - J(Joint::HandR).Apply({-3.f, 0.f, -9.f}); };
			Vec3 to[2] = {left, chest.pos + s.hand[1]};
			for (int pass = 0; pass < 2; ++pass)
			{
				const Vec3 pull = Pull(), off = (pull - grip.x * Dot(pull, grip.x)) * s.nock;
				to[0] = to[0] - off * 0.7f; to[1] += off * 0.3f;
				Limb(shoulderL, to[0], p.upper, p.fore, Pole(-1.f, s.elbowL), Joint::ArmL, Joint::ForeL, Joint::HandL, {}, false);
				Limb(shoulderR, to[1], p.upper, p.fore, Pole(1.f, s.elbow), Joint::ArmR, Joint::ForeR, Joint::HandR, {}, false);
				Open(Joint::HandL, true); Open(Joint::HandR, false);
				Fist(Joint::HandL, grip.y, true); J(Joint::Grip) = {grip, J(Joint::HandL).Apply(palm)};
			}
			const Mat3 square = Hold(Norm(Mix(grip.x, Norm(Pull(), grip.x), s.nock), grip.x), grip.y);
			Fist(Joint::HandL, square.y, true); J(Joint::Grip) = {square, J(Joint::HandL).Apply(palm)};
		}
		Ease(0); Ease(1);
		J(Joint::Grip).pos = J(Joint::HandL).Apply(palm);
		J(Joint::GripL) = {Hold(J(Joint::Grip).pos - J(Joint::HandR).Apply(palm), {0.f, 1.f, 0.f}), J(Joint::HandR).Apply(palm)};
	}
	else
	{
		const Mat3 g2 = d.off == Gear::TowerShield || d.off == Gear::Ledger ? Hold(s.blade2, {0.f, 1.f, 0.f}) : Hold(s.blade2, d.off == Gear::FrostShield || d.off == Gear::CoralBuckler ? Vec3(0.f, 0.f, 1.f) : Vec3(-s.edge.x, s.edge.y, -s.edge.z) * -1.f);
		J(Joint::GripL) = {g2, J(Joint::HandL).Apply(palm)};
	}
	if (held == Gear::None && stowed != Gear::None) { Stow(); }
}

/** What only guardians have: further arms, a jaw, lids over a furnace, a tail. */
void Animator::More(float dt, const PoseInput& in, const FigureDef& d)
{
	const auto J = [this](Joint j) -> Frame3& { return joints[static_cast<size_t>(j)]; };
	const Frame3 chest = J(Joint::Chest), pelvis = J(Joint::Pelvis), head = J(Joint::Head);
	const bool hits = in.act == Act::Attack && in.move && !in.move->strikes.empty();
	if (d.arms > 2)
	{
		// Upper and lower arm pairs. A broken pair hangs.
		const float w = hits ? Smooth(0.f, in.move->FirstHit() * 0.6f, in.t) * (1.f - Smooth(in.move->LastHit(), in.move->total, in.t)) : 0.f, thrash = hits ? Smooth(in.move->FirstHit(), in.move->LastHit(), in.t) : 0.f;
		const Joint set[4][3] = {{Joint::ArmL2, Joint::ForeL2, Joint::HandL2}, {Joint::ArmR2, Joint::ForeR2, Joint::HandR2}, {Joint::ArmL3, Joint::ForeL3, Joint::HandL3}, {Joint::ArmR3, Joint::ForeR3, Joint::HandR3}};
		for (int i = 0; i < 4; ++i)
		{
			const float side = i % 2 ? 1.f : -1.f;
			const bool upper = i < 2;
			// The fight forgets its arms when he dies. What is broken stays broken.
			const float alive = in.act == Act::Dead && Shed(upper ? 1 : 2) ? 0.f : Clamp01(in.arms[upper ? 1 : 2]);
			const Vec3 from = d.more[upper ? 0 : 1], root = chest.Apply({from.x, side * (d.p.shoulderW + from.y), d.p.shoulderZ + from.z});
			const float sway = 3.f * std::sin(clock * 1.4f + static_cast<float>(i));
			Vec3 t = upper ? Vec3(10.f, side * 58.f, 62.f + sway) : Vec3(22.f, side * 50.f, -6.f + sway), b = upper ? Norm(Vec3(0.25f, side, 0.62f)) : Norm(Vec3(0.55f, side, -0.55f));
			const float a = Lerp(side * 96.f, side * -58.f, thrash);
			t = Mix(t, Vec3(8.f, side * 6.f, upper ? 48.f : 8.f) + Dir(a, upper ? 24.f : -14.f) * 44.f, w); b = Mix(b, Dir(a, upper ? 16.f : -10.f), w);
			t = Mix(Vec3(6.f, side * 30.f, -14.f), t, alive); b = Mix(Vec3(0.2f, side * 0.2f, -1.f), b, alive);
			// A blow can be cut short at any moment, by an arm that breaks for one, and the hands must not jump then.
			const float keep = fresh ? 0.f : std::exp(-20.f * dt);
			claw[i] = Mix(t, claw[i], keep); point[i] = Norm(Mix(b, point[i], keep), b);
			Limb(root, chest.pos + chest.m.Apply(claw[i]), d.p.upper, d.p.fore, chest.m.Apply({-0.7f, side * 0.4f, -0.6f}), set[i][0], set[i][1], set[i][2], {}, false);
			Frame3& hand = J(set[i][2]);
			if (d.giant) { Grasp(hand.m, chest.m.Apply(point[i]), i % 2 == 0); }
			else { hand.m = Hold(chest.m.Apply(point[i]), {0.f, 0.f, -1.f}); hand.pos += hand.m.Apply({0.f, 0.f, 6.f}); }
		}
	}
	else
	{
		// Bones without a use rest on the chest. Left alone, the scale below would multiply them again every frame until they are no numbers any more.
		for (int j = static_cast<int>(Joint::ArmL2); j <= static_cast<int>(Joint::HandR3); ++j) { J(static_cast<Joint>(j)) = chest; }
	}
	J(Joint::Jaw) = head; J(Joint::LidL) = J(Joint::LidR) = chest; J(Joint::Tail1) = J(Joint::Tail2) = J(Joint::Tail3) = pelvis;
	for (int i = 0; i < kHangs; ++i) { J(HangJoint(i)) = chest; }
	if (!d.giant) { return; }
	if (Dot(d.jaw, d.jaw) > 0.f)
	{
		// It gapes before a blow and snaps shut on it, pants when it is worn out, and breathes in between.
		float open = 0.08f + 0.05f * std::sin(clock * 1.9f);
		if (hits) { open = std::max(open, Smooth(0.f, in.move->FirstHit() * 0.7f, in.t) * (1.f - Smooth(in.move->FirstHit(), in.move->LastHit(), in.t))); }
		else if (in.act == Act::Exposed || in.act == Act::Reel || in.act == Act::GuardBroken || in.act == Act::Stagger) { open = 0.55f + 0.18f * std::sin(clock * 7.f); }
		else if (in.act == Act::Dead) { open = 0.45f; }
		mouth = Damp(mouth, open, hits ? 22.f : 8.f, dt);
		J(Joint::Jaw) = {head.m * Mat3::From({-38.f * mouth, 0.f, 0.f}), head.Apply(d.jaw)};
	}
	if (Dot(d.lid, d.lid) > 0.f)
	{
		lids = Damp(lids, in.act == Act::Dead ? 1.f : Clamp01(in.vent), 5.f, dt);
		const float turn = d.lidShut + (d.lidTurn - d.lidShut) * lids + (lids > 0.05f && in.act != Act::Dead ? d.lidRattle * std::sin(clock * 9.f) * lids : 0.f);
		const Frame3 left = J(d.lidOn[0]), right = J(d.lidOn[1]);
		J(Joint::LidR) = {right.m * About(d.lidAxis, turn), right.Apply(d.lid)};
		J(Joint::LidL) = {left.m * About({d.lidAxis.x, -d.lidAxis.y, d.lidAxis.z}, -turn), left.Apply({d.lid.x, -d.lid.y, d.lid.z})};
	}
}

/** The Keel Eater's tail. It keeps its place in the world for a moment when he turns, so a spin drags it round instead of carrying it like a pole. */
void Animator::Drag(float dt, const PoseInput& in, const FigureDef& d)
{
	const auto J = [this](Joint j) -> Frame3& { return joints[static_cast<size_t>(j)]; };
	const Frame3 pelvis = J(Joint::Pelvis);
	const float go = Smooth(20.f, 140.f, Len2D(in.vel) / d.scale), share[3] = {0.46f, 0.34f, 0.20f}, most[3] = {95.f, 60.f, 55.f};
	Vec3 p = pelvis.Apply(d.tail * d.scale);
	// Behind him while he stands, and toward his feet once he lies down.
	const Vec3 rear = Flat(pelvis.m.x + pelvis.m.z);
	const float sink = std::max(0.f, p.z / d.scale - 16.f);
	float before = facing + std::atan2(-rear.y, -rear.x) / kDeg;
	const float root = before;
	// It swings against the turn of the body, each link a little later than the one before.
	float want = in.act == Act::Dead ? 70.f : -(now.chest.y + now.pelvis.y) * 1.15f;
	for (int i = 0; i < 3; ++i)
	{
		whip[i] = Damp(whip[i], want, 9.f - 2.f * static_cast<float>(i), dt);
		want = whip[i] * 1.35f;
		const float lag = 0.9f * static_cast<float>(i), sway = in.act == Act::Dead ? 0.f : std::sin(clock * 1.25f - lag) * (5.f + 5.f * static_cast<float>(i)) + std::sin(phase - lag) * 11.f * go;
		const float to = root + whip[i] + sway;
		drag[i] = fresh ? to : drag[i] + Wrap180(to - drag[i]) * (1.f - std::exp(-(13.f - 2.f * static_cast<float>(i)) * dt));
		// No link bends further than its joint allows.
		drag[i] = before + Clamp(Wrap180(drag[i] - before), -most[i], most[i]);
		before = drag[i];
		const float down = Clamp(sink * share[i] / d.links[i], 0.f, 0.93f), flat = std::sqrt(1.f - down * down), yaw = (drag[i] - facing) * kDeg;
		const Vec3 dir{std::cos(yaw) * flat, std::sin(yaw) * flat, -down};
		J(static_cast<Joint>(static_cast<int>(Joint::Tail1) + i)) = Aim(p, dir, {0.f, 0.f, 1.f});
		p += dir * (d.links[i] * d.scale);
	}
}

/** Turns a wish for a direction into one that is allowed: by the hook, the legs, the body it lies against and the floor. */
Vec3 Pendulum::Keep(const Hanging& h, const Vec3& want, float length, const Vec3& axis, const Vec3& out, const Around& a) const
{
	const bool rests = Dot(out, out) > 0.5f;
	const float widest = std::cos(h.most * kDeg), across = std::sqrt(1.f - widest * widest);
	Vec3 d = Norm(want, axis);
	// Pressed against something it slides aside. The more squarely it is pressed, the more it stays where it already lay, or it would flutter from one side to the other.
	const auto Along = [this](const Vec3& v, const Vec3& n, const Vec3& other) { const float into = -Dot(v, n); return Norm(v + n * into + (dir - n * Dot(dir, n)) * (0.6f * std::max(0.f, into)), other); };
	const Vec3 aside = Norm(rests ? out - axis * Dot(out, axis) : Vec3(0.f, 0.f, -1.f) - axis * -axis.z, std::fabs(axis.x) < 0.9f ? Norm(Vec3(1.f, 0.f, 0.f) - axis * axis.x) : Norm(Vec3(0.f, 1.f, 0.f) - axis * axis.y));
	// Not further than its hook lets it turn.
	const auto Narrow = [&] { if (Dot(d, axis) < widest) { d = axis * widest + Along(d, axis, aside) * across; } };
	Narrow();
	if (a.clear > 0.f)
	{
		// Cloth in front of the legs lies on whichever knee is lifted.
		for (const Vec3 (&leg)[3] : a.leg)
		{
			for (int k = 0; k < 2; ++k)
			{
				const Vec3 end = hook + d * length, bone = leg[k + 1] - leg[k];
				const Vec3 off = end - (leg[k] + bone * Clamp01(Dot(end - leg[k], bone) / std::max(Dot(bone, bone), 1.f)));
				if (Dot(off, off) >= a.clear * a.clear) { continue; }
				// Behind the leg means that the leg has gone through: it comes out in front again.
				const Vec3 way = rests ? Norm(off - out * std::min(0.f, Dot(off, out) * 2.f), out) : Norm(off, axis);
				d = Norm(end + way * (a.clear - Len(off)) - hook, axis);
			}
		}
		Narrow();
	}
	if (rests && Dot(d, out) < 0.f) { d = Along(d, out, Norm(axis - out * Dot(axis, out), {0.f, 0.f, -1.f})); }
	// Whoever lies on the ground has nothing hanging into it.
	const float low = std::min(0.98f, (a.floor - hook.z) / std::max(length, 1.f));
	if (d.z < low) { const Vec3 up{0.f, 0.f, 1.f}; d = Along(d, up, Norm(Flat(out), Norm(Flat(axis), {1.f, 0.f, 0.f}))) * std::sqrt(1.f - low * low) + up * low; }
	return d;
}
void Pendulum::Rest(const Hanging& h, const Vec3& at, float length, const Vec3& axis, const Vec3& out, const Around& a)
{
	hook = at; vel = {}; dir = axis; dir = Keep(h, {0.f, 0.f, -1.f}, length, axis, out, a);
}
void Pendulum::Tick(float dt, const Hanging& h, const Vec3& at, float length, const Vec3& axis, const Vec3& out, const Around& a, const Vec3& wind)
{
	// A short cord turns fast. Small steps of its own keep it the same at every frame rate.
	const int steps = std::clamp(static_cast<int>(std::ceil(dt * 240.f)), 1, 24);
	const float each = dt / static_cast<float>(steps), slow = std::exp(-h.air * each);
	// The rules start and stop a guardian from one frame to the next. Most of that goes straight into what he carries, or every step would throw it to the end of its hook.
	const Vec3 from = hook, eased = (at - from) * (0.72f / static_cast<float>(steps));
	for (int i = 1; i <= steps; ++i)
	{
		const Vec3 end = hook + dir * length + eased;
		hook = Mix(from, at, static_cast<float>(i) / static_cast<float>(steps));
		if (each < 1e-6f) { continue; }
		vel = wind + (vel - wind) * slow; vel.z -= 980.f * each;
		const Vec3 free = Norm(end + vel * each - hook, axis);
		dir = Keep(h, free, length, axis, out, a);
		vel = (hook + free * length - end) * (1.f / each);
		// What stops it takes its speed and gives none back: cloth does not bounce off a knee.
		if (Dist(dir, free) > 1e-4f) { const Vec3 n = Norm(dir - free); vel -= n * std::min(0.f, Dot(vel, n)); }
		// However hard he is thrown about, nothing on him turns into a rotor.
		const float fast = Len(vel); if (fast > 1800.f) { vel = vel * (1800.f / fast); }
	}
}
/** Pans, bells, tassels and the ends of long cloth. Each hangs from a joint or from the end of another one. */
void Animator::Swing(float dt, const PoseInput& in, const FigureDef& d)
{
	const Mat3 turn = Mat3::From({0.f, facing, 0.f});
	Pendulum::Around around;
	static constexpr Joint legs[2][3] = {{Joint::LegL, Joint::ShinL, Joint::FootL}, {Joint::LegR, Joint::ShinR, Joint::FootR}};
	for (int i = 0; i < 2; ++i) { for (int k = 0; k < 3; ++k) { around.leg[i][k] = World(legs[i][k]).pos; } }
	std::array<Frame3, kHangs> done;
	for (int i = 0; i < kHangs; ++i)
	{
		const size_t n = static_cast<size_t>(i);
		const Hanging& h = d.hang[n];
		if (h.on == Joint::Count) { break; }
		const bool link = h.after >= 0 && h.after < i;
		const Frame3 above = link ? done[static_cast<size_t>(h.after)] : World(h.on);
		const Vec3 at_ = link ? above.Apply({0.f, 0.f, -d.hang[static_cast<size_t>(h.after)].length * d.scale}) : above.Apply(h.at * d.scale), out = above.m.Apply(h.out);
		around.clear = h.clear * d.scale; around.floor = in.pos.z + 3.f * d.scale;
		Pendulum& p = hung[n];
		const float length = h.length * d.scale, own = clock + 0.7f * static_cast<float>(i);
		// A jump of the whole figure is not a swing.
		if (fresh || Dist(at_, p.hook) > 260.f) { p.Rest(h, at_, length, above.m.z * -1.f, out, around); }
		else { p.Tick(dt, h, at_, length, above.m.z * -1.f, out, around, {16.f * std::sin(own * 1.3f), 13.f * std::cos(own * 0.9f), 0.f}); }
		done[n] = Aim(at_, p.dir, above.m.x);
		joints[static_cast<size_t>(HangJoint(i))] = {{turn.Inv(done[n].m.x), turn.Inv(done[n].m.y), turn.Inv(done[n].m.z)}, turn.Inv(at_ - at)};
	}
}
/** The Regent's forearms. When a pair breaks they drop where they are, swords and all, lie there, and fly home when the arms return. */
void Animator::Fall(float dt, const PoseInput& in, const FigureDef& d, const IWorldProbe* probe)
{
	static constexpr Joint set[6][2] = {{Joint::ForeL, Joint::HandL}, {Joint::ForeR, Joint::HandR}, {Joint::ForeL2, Joint::HandL2}, {Joint::ForeR2, Joint::HandR2}, {Joint::ForeL3, Joint::HandL3}, {Joint::ForeR3, Joint::HandR3}};
	const Mat3 turn = Mat3::From({0.f, facing, 0.f});
	const float length = d.p.fore * d.scale, thick = 7.5f * d.scale;
	const Vec3 heavy{0.f, 0.f, -length * 0.85f};
	const auto Put = [&](Joint j, const Mat3& m, const Vec3& pos) { joints[static_cast<size_t>(j)] = {{turn.Inv(m.x), turn.Inv(m.y), turn.Inv(m.z)}, turn.Inv(pos - at)}; };
	for (int i = 0; i < 6; ++i)
	{
		Broken& b = loose[static_cast<size_t>(i)];
		const bool gone = in.arms[i / 2] <= 0.f || (in.act == Act::Dead && b.away && b.back <= 0.f), left = i % 2 == 0;
		const float side = left ? -1.f : 1.f;
		const Frame3 fore = World(set[i][0]), hand = World(set[i][1]);
		if (gone && !b.away)
		{
			b = {};
			b.away = true; b.m = fore.m; b.pos = fore.Apply(heavy);
			b.hand = {fore.m.Inv(hand.m.x), fore.m.Inv(hand.m.y), fore.m.Inv(hand.m.z)};
			b.vel = turn.Apply({60.f, side * 170.f, 190.f - 30.f * static_cast<float>(i / 2)});
			b.spin = {side * 90.f + 25.f * static_cast<float>(i), side * 70.f, 120.f - 40.f * static_cast<float>(i / 2)};
			if (fresh) { b.pos = in.pos + turn.Apply({40.f + 60.f * static_cast<float>(i / 2), side * 150.f, 0.f}); b.vel = {}; b.t = 9.f; }
		}
		if (!b.away) { continue; }
		b.t += dt;
		Frame3 f{b.m, b.pos - b.m.Apply(heavy)};
		if (!gone)
		{
			b.back += dt / 0.8f;
			if (b.back >= 1.f) { b = {}; continue; }
			const float u = Smooth(0.f, 1.f, b.back);
			f = {Toward(b.m, fore.m, u), Mix(f.pos, fore.pos, u) + Vec3(0.f, 0.f, 70.f * std::sin(u * kPi))};
		}
		else
		{
			b.back = 0.f;
			b.vel.z -= 1300.f * dt;
			// It looks for the ground from a little above where it was, or a wall beside him would lift it onto its top.
			const float over = b.pos.z + 40.f;
			b.pos += b.vel * dt;
			float floor = in.pos.z;
			if (probe) { const RayHit h = probe->Ray({b.pos.x, b.pos.y, std::max(over, b.pos.z)}, b.pos - Vec3(0.f, 0.f, 500.f)); if (h.hit) { floor = h.pos.z; } }
			if (b.pos.z < floor + thick)
			{
				b.pos.z = floor + thick;
				if (!b.down) { b.vel = {b.vel.x * 0.45f, b.vel.y * 0.45f, b.vel.z < -160.f ? b.vel.z * -0.26f : 0.f}; b.spin = b.spin * 0.3f; }
				else { b.vel = b.vel * std::exp(-9.f * dt); b.vel.z = 0.f; b.spin = {}; }
				b.down = true;
			}
			b.m = Mat3::From(R(b.spin * dt)) * b.m;
			if (b.down)
			{
				// It comes to lie on its side with the sword flat beside it.
				Mat3 flat;
				flat.y = {0.f, 0.f, b.m.y.z < 0.f ? -1.f : 1.f};
				flat.z = Norm(Flat(b.m.z), Norm(Flat(b.m.x), {1.f, 0.f, 0.f}));
				flat.x = Cross(flat.y, flat.z);
				b.m = Toward(b.m, flat, 1.f - std::exp(-11.f * dt));
			}
			f = {b.m, b.pos - b.m.Apply(heavy)};
		}
		// The wrist straightens as the hand goes limp, and closes again on the way back.
		Mat3 limp; limp.z = {0.f, 0.f, 1.f}; limp.y = {left ? 1.f : -1.f, 0.f, 0.f}; limp.x = Cross(limp.y, limp.z);
		Mat3 h = f.m * Toward(b.hand, limp, Smooth(0.f, 0.3f, b.t));
		if (b.back > 0.f) { h = Toward(h, hand.m, Smooth(0.f, 1.f, b.back)); }
		const Vec3 wrist = f.Apply({0.f, 0.f, -length});
		Put(set[i][0], f.m, f.pos); Put(set[i][1], h, wrist);
		if (i < 2) { const Frame3 g = InHand({h, wrist}, left, d.scale); Put(left ? Joint::GripL : Joint::Grip, g.m, g.pos); }
	}
}

void Animator::Beast(const PoseInput& in, const FigureDef& d)
{
	const Proportions& p = d.p;
	const auto J = [this](Joint j) -> Frame3& { return joints[static_cast<size_t>(j)]; };
	const float speed = Len2D(in.vel) / d.scale, go = Smooth(12.f, 60.f, speed), gallop = Smooth(260.f, 480.f, speed), leg = p.hip;
	const float breath = std::sin(clock * 2.2f), len = p.waist;
	float low = 0.f, rear = 0.f, nod = breath * 2.f + 5.f, reach = 0.f;
	if (in.act == Act::Attack && in.move) { const float hit = in.move->FirstHit(); const float w = Smooth(0.f, hit * 0.6f, in.t) * (1.f - Smooth(hit * 0.8f, hit, in.t)), b = Smooth(hit * 0.8f, hit, in.t) * (1.f - Smooth(in.move->LastHit(), in.move->total, in.t)); low = -leg * 0.36f * w; rear = 14.f * b - 8.f * w; reach = leg * 0.6f * b; nod = -14.f * w + 22.f * b; }
	if (in.act == Act::Dead) { low = -leg * 0.7f * Smooth(0.f, 0.6f, in.t); }
	if (in.act == Act::Stagger || in.act == Act::Reel || in.act == Act::Exposed || in.act == Act::GuardBroken || in.act == Act::Dormant) { low = -leg * 0.3f; nod = -24.f; }
	const float bound = std::sin(phase);
	Frame3& pelvis = J(Joint::Pelvis);
	pelvis.pos = {-len * 0.5f, 0.f, leg * 0.94f + low + go * (std::fabs(bound) * 2.f + gallop * bound * leg * 0.10f)};
	pelvis.m = Mat3::From({rear + gallop * std::cos(phase) * 9.f * go, 0.f, 0.f});
	Frame3& chest = J(Joint::Chest);
	chest.pos = pelvis.Apply({len, 0.f, 0.f}); chest.m = pelvis.m * Mat3::From({-gallop * go * std::cos(phase) * 7.f, 0.f, 0.f});
	const float girth = p.hipW / 0.62f;
	Frame3& head = J(Joint::Head);
	head.m = Mat3::From({nod - 8.f * gallop, in.look, 0.f});
	head.pos = chest.Apply({girth * 0.55f + p.neck * (0.72f + 0.2f * gallop), 0.f, girth * 0.55f + p.neck * (0.78f - 0.45f * gallop - (in.act == Act::Free && go < 0.1f && std::sin(clock * 0.21f) > 0.4f && look == Look::Deer ? 1.3f : 0.f))});
	J(Joint::Tail) = {Mat3::From({12.f * std::sin(clock * 2.f), 16.f * std::sin(clock * 3.1f), 0.f}), pelvis.Apply({-girth * 0.8f, 0.f, girth * 0.45f})};
	J(Joint::Back) = chest; J(Joint::Grip) = head; J(Joint::GripL) = head;
	const float half = Lerp(leg * 0.24f, leg * 0.62f, gallop) * go;
	for (int i = 0; i < 4; ++i)
	{
		// Walk: diagonal pairs. Gallop: hind and fore pairs with a small lag.
		const bool front = i < 2, right = i % 2 == 1;
		const float off = Lerp((front == right) ? 0.f : kPi, (front ? kPi * 0.9f : 0.f) + (right ? 0.5f : 0.f), gallop), a = phase + off;
		const Frame3& from = front ? chest : pelvis;
		const Vec3 root = from.Apply({0.f, (right ? 1.f : -1.f) * (front ? p.shoulderW : p.hipW), -girth * 0.12f});
		const Vec3 foot{root.x + std::cos(a) * half + (front ? reach : 0.f), root.y * 0.9f, std::max(0.f, -std::sin(a)) * leg * 0.28f * go + (front ? reach * 0.5f : 0.f) + leg * 0.06f};
		if (front) { Limb(root, foot, p.upper, p.fore, {-1.f, 0.f, 0.f}, right ? Joint::ArmR : Joint::ArmL, right ? Joint::ForeR : Joint::ForeL, right ? Joint::HandR : Joint::HandL, {}, false); }
		else { Limb(root, foot, p.thigh, p.shin, {0.7f, 0.f, 0.2f}, right ? Joint::LegR : Joint::LegL, right ? Joint::ShinR : Joint::ShinL, right ? Joint::FootR : Joint::FootL, {1.f, 0.f, 0.f}, true); }
	}
}

/** In a roll the ground bears whatever is lowest at the moment: a hand, a shoulder, the back, a foot. */
void Animator::Bear(const FigureDef& d)
{
	const float ankle = d.p.ankle;
	const struct { Joint j; Vec3 at; float thick; } touch[] = {
		{Joint::Pelvis, {}, 15.f}, {Joint::Chest, {-4.f, 0.f, 20.f}, 14.f}, {Joint::Chest, {0.f, -16.f, 36.f}, 9.f}, {Joint::Chest, {0.f, 16.f, 36.f}, 9.f}, {Joint::Head, {2.f, 0.f, 10.f}, 11.f},
		{Joint::HandL, {}, 5.f}, {Joint::HandR, {}, 5.f}, {Joint::ForeL, {}, 5.f}, {Joint::ForeR, {}, 5.f}, {Joint::ShinL, {}, 7.f}, {Joint::ShinR, {}, 7.f},
		{Joint::FootL, {}, ankle}, {Joint::FootR, {}, ankle}, {Joint::FootL, {14.f, 0.f, 2.f - ankle}, 2.f}, {Joint::FootR, {14.f, 0.f, 2.f - ankle}, 2.f}};
	float low = 1e9f;
	for (const auto& t : touch) { const Frame3& f = joints[static_cast<size_t>(t.j)]; low = std::min(low, f.Apply(t.at * d.scale).z - t.thick * d.scale); }
	const float floor = std::min({drop[0], drop[1], 0.f}) * d.scale;
	for (Frame3& f : joints) { f.pos.z += floor - low; }
}

void Animator::Tick(float dt, const PoseInput& in, const IWorldProbe* probe)
{
	const FigureDef& d = made ? *made : GetFigure(look);
	scale = d.scale; held = in.armed ? in.main : Gear::None; stowed = in.main;
	if (fresh) { lastPos = in.pos; clock = std::fabs(std::fmod(in.pos.x * 0.013f + in.pos.y * 0.017f, 60.f)); }
	clock += dt;
	const Vec3 moved = in.pos - lastPos;
	lastPos = in.pos;
	const float speed = Len2D(in.vel) / d.scale;
	const float cycle = d.beast ? Lerp(d.p.hip * 0.95f, d.p.hip * 2.6f, Smooth(260.f, 480.f, speed)) : StrideLength(speed);
	const float before = phase;
	phase += speed * dt / cycle * 2.f * kPi;
	if ((in.gait == Gait::Ground && in.grounded && speed > 25.f && in.act != Act::Roll) || in.gait == Gait::WallRun) { footfalls += static_cast<int>(std::floor(phase / kPi)) - static_cast<int>(std::floor(before / kPi)); }
	phase = std::fmod(phase, 2.f * kPi);
	if (in.gait == Gait::Climb || in.gait == Gait::Ledge) { climb += std::min(Len(moved), 30.f) / (in.gait == Gait::Climb ? 21.f : 17.f); }
	// Into the saddle and out of it the body travels, although the rules move her at once.
	const bool rides = in.gait == Gait::Ride && in.horse;
	if (rides != rode && !fresh && Dist(moved, {}) < 420.f) { swing = (at - in.pos); swingT = 0.f; }
	rode = rides; swingT += dt;
	const float gone = Smooth(0.f, 0.36f, swingT);
	at = in.pos + (swingT < 0.36f ? swing * (1.f - gone) + Vec3(0.f, 0.f, 26.f * std::sin(gone * kPi)) : Vec3()); facing = in.yaw;
	if (d.still) { const float hop = look == Look::Gull ? std::max(0.f, std::sin(clock * 3.f)) * 2.f * Smooth(4.f, 20.f, speed) : 0.f; for (Frame3& f : joints) { f = {}; } joints[0].pos = {0.f, 0.f, hop}; fresh = false; return; }
	if (d.beast) { Beast(in, d); fresh = false; return; }

	float rate = 12.f;
	elbowMost = 1100.f * dt; wristMost = 2400.f * dt;
	Stance want = Want(in, d, rate);
	if (look == Look::Husk || look == Look::Shade) { want.hand[0].x += 12.f; want.chest.x -= look == Look::Husk ? 14.f : 0.f; want.lift += look == Look::Shade ? 10.f + 4.f * std::sin(clock * 1.7f) : 0.f; }
	if (in.act == Act::Guard && look == Look::Bulwark) { want.hip.z -= 6.f; }
	// Feet meet the slope or step below them.
	if (probe && in.grounded && in.gait == Gait::Ground && in.act != Act::Dead)
	{
		const Mat3 turn = Mat3::From({0.f, in.yaw, 0.f});
		float low = 0.f;
		for (int i = 0; i < 2; ++i)
		{
			const Vec3 f = in.pos + turn.Apply(Flat(want.foot[i]) * d.scale);
			const RayHit h = probe->Ray(f + Vec3(0.f, 0.f, 42.f), f - Vec3(0.f, 0.f, 46.f));
			drop[i] = Damp(drop[i], h.hit ? Clamp((h.pos.z - in.pos.z) / d.scale, -34.f, 36.f) : 0.f, 14.f, dt);
			low = std::min(low, drop[i]);
		}
		for (int i = 0; i < 2; ++i) { want.foot[i].z += drop[i]; }
		want.hip.z += low;
	}
	else { drop[0] = drop[1] = 0.f; }
	// Full turns must not unwind the long way round.
	for (float Vec3::*axis : {&Vec3::x, &Vec3::y, &Vec3::z}) { now.whole.*axis += 360.f * std::round((want.whole.*axis - now.whole.*axis) / 360.f); }
	now = fresh ? want : Blend(want, now, std::exp(-rate * dt));
	now.rein[0] = now.rein[1] = {};
	if (in.horse && in.gait == Gait::Ride) { Sit(now, in, d, Smooth(0.f, 0.34f, in.gaitT)); }
	else { now.knees = 0.f; }
	Solve(now, d);

	More(dt, in, d);
	// Rolls, dashes, falls: turn everything about one point.
	const Mat3 spin = Mat3::From(R(now.whole));
	const Vec3 mid{0.f, 0.f, now.pivot};
	for (Frame3& f : joints) { f.pos = (spin.Apply(f.pos - mid) + mid + Vec3(0.f, 0.f, now.lift)) * d.scale; f.m = spin * f.m; }
	if (in.act == Act::Roll && in.gait == Gait::Ground) { Bear(d); }
	if (d.giant && d.arms > 2) { Fall(dt, in, d, probe); }
	if (d.giant && d.links[0] > 0.f) { Drag(dt, in, d); }
	if (d.giant && d.hang[0].on != Joint::Count) { Swing(dt, in, d); }

	if (d.scarf)
	{
		const Frame3 c = World(Joint::Chest);
		const Vec3 back = c.m.x * -1.f, wind = Vec3(std::sin(clock * 1.3f) * 130.f + 90.f, std::cos(clock * 0.9f) * 120.f, 60.f * std::sin(clock * 2.3f)) - in.vel * 0.7f;
		for (int i = 0; i < 2; ++i)
		{
			const Vec3 root = c.Apply(Vec3(i ? -11.5f : -8.f, i ? -11.f : -15.f, 41.f - 3.f * static_cast<float>(i)) * d.scale);
			if (scarf[i].p.empty() || fresh) { scarf[i].Start(root, i ? 15 : 19, 6.4f, i ? 15.f : 19.f); scarf[i].fold = i ? 1.9f : 2.5f; scarf[i].clock = 3.1f * static_cast<float>(i); for (size_t k = 1; k < scarf[i].p.size(); ++k) { scarf[i].p[k] = scarf[i].old[k] = root + back * (4.2f * static_cast<float>(k)) - Vec3(0.f, 0.f, 4.2f * static_cast<float>(k)); } }
			scarf[i].Tick(dt, root, back + c.m.y * (i ? -0.8f : -1.5f), wind, in.pos.z, rides ? World(Joint::Pelvis).pos - Vec3(0.f, 0.f, 60.f) : in.pos, 21.f);
		}
	}
	fresh = false;
}

namespace
{
constexpr int kSwinging = kGiantBones - kHangs, kArmHalves = kSwinging - 12, kMoreBones = kBones;
/** The three half bones of one arm: shoulder, elbow, wrist. */
void ArmHalves(Frame3* b, int arm, int to, int step, bool right)
{
	const Frame3 &upper = b[arm], &fore = b[arm + 1], &hand = b[arm + 2];
	b[to] = {Half(b[static_cast<int>(Joint::Chest)].m, upper.m), upper.pos}; b[to + step] = {Half(upper.m, fore.m), fore.pos};
	// A hand at rest is already a quarter turn from its forearm.
	Mat3 rest = fore.m; rest.y = right ? fore.m.x * -1.f : fore.m.x; rest.x = Cross(rest.y, rest.z);
	b[to + 2 * step] = {Half(rest, hand.m), hand.pos};
}
void PersonHalves(Frame3* b)
{
	const auto Of = [b](Joint j) -> const Frame3& { return b[static_cast<int>(j)]; };
	const auto Put = [b](int i, const Mat3& from, const Frame3& to) { b[kMainBones + i] = {Half(from, to.m), to.pos}; };
	const Frame3 &pelvis = Of(Joint::Pelvis), &chest = Of(Joint::Chest);
	Put(0, pelvis.m, chest); Put(1, chest.m, Of(Joint::Head));
	for (int i = 0; i < 2; ++i)
	{
		const bool r = i == 1;
		const Frame3 &leg = Of(r ? Joint::LegR : Joint::LegL), &shin = Of(r ? Joint::ShinR : Joint::ShinL), &foot = Of(r ? Joint::FootR : Joint::FootL);
		ArmHalves(b, static_cast<int>(r ? Joint::ArmR : Joint::ArmL), kMainBones + 2 + i, 2, r);
		Put(8 + i, pelvis.m, leg); Put(10 + i, leg.m, shin); Put(12 + i, shin.m, foot);
	}
}
} // namespace
void HalfBones(std::array<Frame3, kBones>& b) { PersonHalves(b.data()); }
void HalfBones(std::array<Frame3, kGiantBones>& b)
{
	PersonHalves(b.data());
	for (int i = 0; i < 4; ++i) { ArmHalves(b.data(), kMoreBones + 3 * i, kArmHalves + 6 * (i / 2) + i % 2, 2, i % 2 == 1); }
}
Joint BoneJoint(int i)
{
	if (i < kMainBones) { return static_cast<Joint>(i); }
	if (i >= kSwinging) { return HangJoint(i - kSwinging); }
	if (i < kMoreBones || i >= kArmHalves) { return Joint::Count; }
	return i < kMoreBones + 12 ? static_cast<Joint>(static_cast<int>(Joint::ArmL2) + i - kMoreBones) : static_cast<Joint>(static_cast<int>(Joint::Jaw) + i - kMoreBones - 12);
}
const char* BoneName(int i)
{
	static const char* halves[kBones - kMainBones] = {"Waist", "Neck", "ShoulderL", "ShoulderR", "ElbowL", "ElbowR", "WristL", "WristR", "HipL", "HipR", "KneeL", "KneeR", "AnkleL", "AnkleR"};
	static const char* further[kSwinging - kArmHalves] = {"ShoulderL2", "ShoulderR2", "ElbowL2", "ElbowR2", "WristL2", "WristR2", "ShoulderL3", "ShoulderR3", "ElbowL3", "ElbowR3", "WristL3", "WristR3"};
	const Joint j = BoneJoint(i);
	return j != Joint::Count ? JointName(j) : i < kBones ? halves[i - kMainBones] : further[i - kArmHalves];
}
void Animator::Bones(std::array<Frame3, kGiantBones>& out) const
{
	for (int i = 0; i < kGiantBones; ++i) { const Joint j = BoneJoint(i); if (j != Joint::Count) { out[static_cast<size_t>(i)] = World(j); } }
	HalfBones(out);
}
Vec3 Animator::Rein(bool left) const { return World(left ? Joint::HandL : Joint::HandR).Apply((kPalm + Vec3(0.f, left ? -4.5f : 4.5f, 0.f)) * scale); }
Frame3 Animator::World(Joint j) const
{
	const Mat3 turn = Mat3::From({0.f, facing, 0.f});
	const Frame3& f = joints[static_cast<size_t>(j)];
	return {turn * f.m, turn.Apply(f.pos) + at};
}
void Animator::Blade(Vec3& a, Vec3& b) const
{
	const Frame3 g = World(Joint::Grip);
	const float reach = Shed(0) ? 0.f : GearReach(held) * scale;
	a = g.Apply({reach * 0.42f, 0.f, 0.f}); b = g.Apply({reach, 0.f, 0.f});
}
} // namespace ab
