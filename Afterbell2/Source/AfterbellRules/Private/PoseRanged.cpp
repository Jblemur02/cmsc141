// One way to stand, to aim and to load for each family of ranged weapons, so that they can be told apart by their outline.
#include "PoseRanged.h"

namespace ab
{
namespace
{
/** Everything above the feet. Hands are measured from the chest, with the target straight ahead. */
struct Hands
{
	Vec3 l, r, blade{1.f, 0.f, 0.f}, edge{0.f, 0.f, 1.f};
	float join = 0.f, hips = 0.f, turn = 0.f, bend = 0.f, nod = 0.f, tilt = 0.f, sink = -4.f, elbow = 0.f, elbowL = 0.f;
	Vec3 lead{16.f, -13.f, 0.f}, rear{-16.f, 14.f, 0.f};
	float heel = 0.f;
};
Vec3 Lift(const Vec3& v, float deg) { const float c = std::cos(deg * kDeg), s = std::sin(deg * kDeg); return {v.x * c - v.z * s, v.y, v.x * s + v.z * c}; }
Vec3 Swivel(const Vec3& v, float deg) { const float c = std::cos(deg * kDeg), s = std::sin(deg * kDeg); return {v.x * c - v.y * s, v.x * s + v.y * c, v.z}; }

Hands Shoot(const PoseInput& in, float clock)
{
	const Aiming& a = in.aim;
	const float p = a.pull, after = a.since < 0.5f ? 1.f - Smooth(0.05f, 0.5f, a.since) : 0.f;
	Hands h;
	switch (a.style)
	{
	case Style::Shortbow:
		// Quick and low: the bow leans over and the string only comes to the chest.
		h.l = {52.f, -8.f, 26.f}; h.r = Mix({42.f, -3.f, 27.f}, {-1.f, 11.f, 27.f}, p); h.edge = {0.f, 0.54f, 0.84f};
		h.hips = 34.f; h.turn = 24.f; h.bend = -7.f; h.sink = -18.f; h.elbow = 0.45f; h.lead = {24.f, -12.f, 0.f}; h.rear = {-20.f, 16.f, 0.f}; h.heel = -16.f;
		if (after > 0.f) { h.r = Mix(h.r, {4.f, 24.f, 34.f}, after); }
		break;
	case Style::Bow:
		h.l = {54.f, -4.f, 38.f}; h.r = Mix({44.f, 0.f, 38.f}, {-2.f, 10.f, 38.f}, p); h.edge = {0.f, 0.16f, 0.99f};
		h.hips = 46.f; h.turn = 28.f; h.bend = -2.f; h.sink = -10.f; h.elbow = 0.55f; h.lead = {24.f, -9.f, 0.f}; h.rear = {-24.f, 11.f, 0.f};
		if (after > 0.f) { h.r = Mix(h.r, {-12.f, 22.f, 42.f}, after); }
		break;
	case Style::Longbow:
		// Side on and upright, with the string behind the ear. It starts low and comes up with the pull.
		h.l = Mix({44.f, -4.f, 18.f}, {58.f, -2.f, 41.f}, Smooth(0.f, 0.5f, std::max(p, after))); h.r = Mix({34.f, 2.f, 16.f}, {-14.f, 11.f, 45.f}, p); h.edge = {0.f, 0.05f, 1.f};
		h.hips = 70.f; h.turn = 28.f; h.bend = 4.f; h.sink = 0.f; h.elbow = 0.62f; h.lead = {18.f, -4.f, 0.f}; h.rear = {-19.f, 5.f, 0.f}; h.tilt = 4.f;
		if (after > 0.f) { h.r = Mix(h.r, {-22.f, 24.f, 44.f}, after); }
		break;
	case Style::Greatbow:
		// A deep lunge, the whole back in the string.
		h.l = Mix({46.f, -8.f, 8.f}, {58.f, -5.f, 38.f}, Smooth(0.f, 0.6f, std::max(p, after))); h.r = Mix({32.f, 0.f, 6.f}, {-20.f, 15.f, 42.f}, p); h.edge = {0.f, -0.30f, 0.95f};
		h.hips = 58.f; h.turn = 34.f - 6.f * (1.f - p); h.bend = 5.f * p; h.sink = -27.f; h.elbow = 0.7f; h.lead = {46.f, -12.f, 0.f}; h.rear = {-42.f, 14.f, 0.f}; h.heel = -20.f;
		if (after > 0.f) { h.r = Mix(h.r, {-26.f, 34.f, 34.f}, after); h.bend += 6.f * after; }
		break;
	case Style::Crossbow:
		// Square to the target with bent knees, so that she can walk while she looks along it.
		h.r = {28.f, 11.f, 33.f}; h.blade = {1.f, -0.03f, 0.f}; h.edge = {0.f, 1.f, 0.f}; h.join = 25.f;
		h.hips = 16.f; h.turn = 16.f; h.bend = -7.f; h.tilt = 10.f; h.nod = -4.f; h.sink = -14.f; h.elbow = 0.25f; h.elbowL = 0.1f; h.lead = {20.f, -15.f, 0.f}; h.rear = {-16.f, 16.f, 0.f}; h.heel = -14.f;
		if (after > 0.f) { h.r += Vec3(-3.f, 0.f, 2.f) * after; h.blade.z += 0.10f * after; }
		break;
	case Style::Musket:
		// Elbow out, cheek on the stock, one leg well back against the kick.
		h.r = {29.f, 11.f, 36.f}; h.blade = {1.f, -0.03f, 0.f}; h.edge = {0.f, 1.f, 0.f}; h.join = in.main == Gear::RoadCarbine ? 28.f : 34.f;
		h.hips = 34.f; h.turn = 18.f; h.bend = -8.f; h.tilt = 15.f; h.nod = -7.f; h.sink = -9.f; h.elbow = 0.55f; h.elbowL = 0.15f; h.lead = {30.f, -10.f, 0.f}; h.rear = {-34.f, 17.f, 0.f}; h.heel = -18.f;
		if (after > 0.f)
		{
			// The kick: back into the shoulder, and the muzzle climbs.
			const float k = after * after; h.r += Vec3(-9.f, 1.f, 5.f) * k; h.blade.z += 0.34f * k; h.bend += 15.f * k; h.sink -= 3.f * k;
		}
		break;
	case Style::Sling:
	{
		// Round over the head while it is pulled, the other hand on the target.
		const float turn = p > 0.f ? clock * (620.f + 340.f * p) : 0.f, up = Smooth(0.f, 0.25f, p);
		h.l = {48.f, -14.f, 28.f}; h.r = Mix(Vec3(6.f, 30.f, 16.f), Vec3(2.f, 20.f, 74.f) + Swivel({7.f, 0.f, 0.f}, turn), up);
		h.blade = Norm(Mix(Vec3(0.12f, 0.2f, -1.f), Swivel({1.f, 0.f, -0.10f}, turn), up)); h.edge = {0.1f, 0.1f, 1.f};
		h.hips = 26.f; h.turn = 24.f; h.bend = 5.f; h.sink = -6.f; h.elbow = 0.9f * up; h.lead = {26.f, -14.f, 0.f}; h.rear = {-24.f, 15.f, 0.f}; h.heel = -12.f;
		if (after > 0.f) { h.r = Mix(h.r, {48.f, -2.f, 14.f}, after); h.blade = Mix(h.blade, {0.9f, -0.3f, -0.3f}, after); h.l = Mix(h.l, {-6.f, -34.f, 4.f}, after); h.turn = Lerp(h.turn, -24.f, after); h.bend = Lerp(h.bend, -16.f, after); }
		break;
	}
	case Style::Thrown:
	{
		// By the ear, point to the sky, one arm out in front.
		const float back = Smooth(0.f, 1.f, p), out = a.since < 0.34f ? 1.f - Smooth(0.10f, 0.34f, a.since) : 0.f;
		h.r = Mix({12.f, 24.f, 44.f}, {-12.f, 26.f, 54.f}, back); h.blade = {0.10f, 0.f, 1.f}; h.edge = {1.f, 0.f, 0.f}; h.l = {38.f, -20.f, 24.f};
		h.hips = 22.f; h.turn = 14.f + 16.f * back; h.bend = -3.f; h.sink = -12.f; h.elbow = 0.7f; h.lead = {25.f, -13.f, 0.f}; h.rear = {-20.f, 15.f, 0.f}; h.heel = -22.f;
		if (out > 0.f) { h.r = Mix(h.r, {54.f, 2.f, 30.f}, out); h.blade = Mix(h.blade, {1.f, 0.f, -0.1f}, out); h.l = Mix(h.l, {-14.f, -30.f, 8.f}, out); h.turn = Lerp(h.turn, -30.f, out); h.bend = Lerp(h.bend, -12.f, out); }
		break;
	}
	case Style::Chakram:
	{
		// Wound up across the body and let go backhanded, flat.
		const float back = Smooth(0.f, 1.f, p), out = a.since < 0.42f ? 1.f - Smooth(0.14f, 0.42f, a.since) : 0.f;
		h.r = Mix({30.f, -4.f, 14.f}, {10.f, -30.f, 12.f}, back); h.blade = Mix(Vec3(0.75f, -0.6f, 0.1f), Vec3(-0.35f, -0.92f, 0.1f), back); h.edge = {0.4f, 0.8f, 0.f}; h.l = {16.f, -30.f, 26.f};
		h.hips = -16.f; h.turn = -18.f - 30.f * back; h.bend = -6.f; h.sink = -15.f; h.elbow = 0.5f; h.lead = {-18.f, -16.f, 0.f}; h.rear = {24.f, 15.f, 0.f};
		if (out > 0.f) { h.r = Mix(h.r, {30.f, 46.f, 30.f}, out); h.blade = Mix(h.blade, {0.5f, 0.85f, 0.1f}, out); h.l = Mix(h.l, {-18.f, -34.f, 16.f}, out); h.turn = Lerp(h.turn, 34.f, out); }
		break;
	}
	default: // The tube: both hands at the mouth, the chest full of air until it goes.
		h.r = {15.f, 6.f, 38.f}; h.blade = {1.f, -0.02f, -0.02f}; h.edge = {0.f, 1.f, 0.f}; h.join = 21.f;
		h.hips = 8.f; h.turn = 6.f; h.bend = a.pull > 0.f ? 8.f : -4.f; h.nod = 2.f; h.sink = -16.f; h.elbow = 0.35f; h.elbowL = 0.35f; h.lead = {18.f, -13.f, 0.f}; h.rear = {-22.f, 14.f, 0.f}; h.heel = -30.f;
		if (after > 0.f) { h.bend = Lerp(h.bend, -12.f, after); }
		break;
	}
	return h;
}

/** Loading. The left hand holds the barrel while the right one works at the muzzle, so the weapon hangs from the left one there. */
Hands Load(const PoseInput& in, float clock, float& lefty, float& slide)
{
	const Aiming& a = in.aim;
	const float q = Clamp01(a.load);
	const bool saddle = in.gait == Gait::Ride;
	Hands h;
	h.edge = {0.f, 1.f, 0.f}; h.nod = -20.f; h.bend = -8.f; h.sink = -6.f;
	if (a.style == Style::Crossbow)
	{
		if (a.stage == 0)
		{
			// A foot in the stirrup, and the back does the work.
			const float down = Smooth(0.f, 0.22f, q) * (1.f - Smooth(0.90f, 1.f, q)), haul = Smooth(0.28f, 0.82f, q);
			h.r = Mix({22.f, 14.f, 8.f}, {27.f, 9.f, -30.f + 12.f * haul}, down); h.blade = Mix(Vec3(0.85f, -0.4f, -0.2f), Vec3(0.10f, -0.06f, -1.f), down); h.edge = {0.f, 1.f, 0.f};
			h.join = Lerp(28.f, 13.f, haul); h.bend = Lerp(-8.f, -46.f + 26.f * haul, down); h.sink = -6.f - 20.f * down * (1.f - 0.6f * haul); h.lead = {30.f, -4.f, 5.f * down}; h.rear = {-20.f, 16.f, 0.f}; h.nod = 14.f * down - 20.f;
		}
		else
		{
			const float fetch = Smooth(0.f, 0.35f, q), seat = Smooth(0.40f, 0.85f, q);
			h.r = {18.f, 14.f, 4.f}; h.blade = {0.92f, -0.36f, 0.12f}; h.edge = {0.36f, 0.92f, 0.f}; h.l = Mix(Mix({30.f, -4.f, 6.f}, {-6.f, -24.f, -20.f}, fetch), {32.f, 6.f, 12.f}, seat); h.turn = 12.f; h.nod = -26.f;
		}
		return h;
	}
	if (a.style == Style::Musket)
	{
		const float muzzle = MuzzleOf(in.main);
		h.hips = 18.f; h.turn = 6.f; h.lead = {16.f, -14.f, 0.f}; h.rear = {-14.f, 14.f, 0.f};
		if (a.stage < 3)
		{
			// Butt on the ground, or on the thigh in the saddle.
			slide = saddle ? muzzle - 26.f : std::max(20.f, 100.f - 40.f); lefty = 1.f;
			h.l = saddle ? Vec3(30.f, -12.f, 14.f) : Vec3(26.f, -10.f, -5.f); h.blade = saddle ? Norm(Vec3(0.42f, -0.18f, 0.88f)) : Norm(Vec3(0.10f, -0.02f, 1.f)); h.edge = {-0.2f, 1.f, 0.f};
			const Vec3 mouth = h.l + Vec3(0.f, 4.f, 6.f) + h.blade * (muzzle - slide), hip{-2.f, 26.f, -20.f}, over = mouth + h.blade * 9.f + Vec3(-7.f, 5.f, 0.f);
			if (a.stage == 0) { const float pour = Smooth(0.30f, 0.5f, q) * (1.f - Smooth(0.86f, 1.f, q)); h.r = Mix(hip, over + Vec3(0.f, 0.f, 3.f * std::sin(clock * 21.f) * pour), pour); h.elbow = 0.8f * pour; }
			else if (a.stage == 1) { const float put = Smooth(0.34f, 0.62f, q); h.r = Mix(hip, over - h.blade * (6.f * Smooth(0.7f, 0.9f, q)), put); h.elbow = 0.6f * put; }
			else { const float stroke = 0.5f + 0.5f * std::cos(Clamp01((q - 0.12f) / 0.76f) * 6.f * kPi); const bool low = in.main == Gear::RoadCarbine; h.r = over + h.blade * (saddle ? -7.f + 16.f * stroke : 4.f + 24.f * stroke) + (saddle ? Vec3(2.5f, 5.5f, 0.f) : low ? Vec3(-0.8f, 2.2f, 0.f) : Vec3(1.9f, 5.6f, 0.f)); h.elbow = 0.8f; }
			h.r = {std::min(h.r.x, 46.f), h.r.y, std::min(h.r.z, 78.f)};
			h.nod = -12.f;
			return h;
		}
		// Primed at the hip, with the muzzle up.
		lefty = 1.f; slide = 32.f; h.blade = {0.90f, -0.30f, 0.32f}; h.edge = {0.32f, 0.95f, 0.f};
		h.l = {40.f, -14.f, 6.f}; h.r = h.l + h.blade * (14.f - slide) + Vec3(-4.f, 9.f, 9.f + 5.f * (1.f - Smooth(0.2f, 0.45f, q))); h.r = Mix(h.r, {12.f, 14.f, 4.f}, Smooth(0.7f, 1.f, q)); h.nod = -24.f; h.elbow = 0.4f;
		return h;
	}
	// A stone or a dart: found at the hip and folded in, in front of the belt.
	const float fold = Smooth(0.35f, 0.8f, q);
	h.r = {22.f, 9.f, 6.f}; h.blade = {0.2f, -0.7f, -0.7f}; h.l = Mix({-4.f, -24.f, -18.f}, {24.f, -4.f, -4.f}, fold); h.nod = -22.f;
	return h;
}
} // namespace

void CarryRanged(Stance& s, Style st, bool soldier)
{
	switch (st)
	{
	case Style::Shortbow: s.hand[0] = {27.f, -17.f, 1.f}; s.blade = {0.94f, 0.12f, -0.30f}; s.edge = {0.12f, 0.74f, 0.66f}; s.hand[1] = {20.f, 12.f, -2.f}; break;
	case Style::Bow: s.hand[0] = {22.f, -22.f, -8.f}; s.blade = {0.86f, -0.2f, -0.45f}; s.edge = {0.4f, 0.2f, 0.9f}; s.hand[1] = {12.f, 18.f, -4.f}; break;
	case Style::Longbow: s.hand[0] = {20.f, -30.f, -2.f}; s.blade = {0.97f, -0.2f, -0.05f}; s.edge = {0.06f, 0.05f, 1.f}; s.hand[1] = {4.f, 25.f, -20.f}; break;
	case Style::Greatbow: s.hand[0] = {18.f, -22.f, 20.f}; s.blade = {0.62f, -0.20f, 0.76f}; s.edge = {-0.78f, 0.05f, 0.62f}; s.elbowL = 0.5f; s.hand[1] = {6.f, 27.f, -19.f}; break;
	case Style::Crossbow: s.hand[1] = {15.f, 15.f, 0.f}; s.blade = {0.72f, -0.60f, -0.34f}; s.edge = {0.62f, 0.78f, 0.f}; s.join = 26.f; break;
	case Style::Musket:
		if (soldier) { s.hand[1] = {20.f, 21.f, -12.f}; s.blade = {-0.36f, 0.06f, 0.93f}; s.edge = {0.1f, 1.f, 0.f}; s.elbow = 0.1f; }
		else { s.hand[1] = {16.f, 17.f, -9.f}; s.blade = {0.30f, -0.50f, 0.81f}; s.edge = {0.75f, 0.60f, 0.10f}; s.join = 34.f; }
		break;
	case Style::Sling: s.hand[1] = {9.f, 27.f, -8.f}; s.blade = {0.10f, 0.10f, -1.f}; s.edge = {1.f, 0.f, 0.f}; break;
	case Style::Thrown: s.hand[1] = {22.f, 22.f, 0.f}; s.blade = {0.55f, -0.35f, 0.75f}; s.edge = {0.6f, 0.f, -0.8f}; s.hand[0] = {20.f, -20.f, -2.f}; break;
	case Style::Chakram: s.hand[1] = {25.f, 22.f, -4.f}; s.blade = {0.15f, -0.55f, 0.82f}; s.edge = {0.9f, 0.3f, 0.05f}; break;
	case Style::Tube: s.hand[1] = {21.f, 21.f, -1.f}; s.blade = {-0.42f, 0.16f, 0.89f}; s.edge = {0.2f, 1.f, 0.f}; break;   // against the shoulder, like a flute between songs
	default: break;
	}
}

void RunRanged(Stance& s, Style st, float w, float swing)
{
	switch (st)
	{
	case Style::Shortbow: case Style::Bow: case Style::Longbow: case Style::Greatbow:
		// Level at her side, so that nothing catches the ground.
		s.hand[0] = Mix(s.hand[0], Vec3(4.f - swing * 0.35f, -27.f, -12.f), w); s.blade = Norm(Mix(s.blade, {0.30f, -0.45f, -0.84f}, w)); s.edge = Mix(s.edge, {0.94f, 0.10f, 0.32f}, w); s.elbowL *= 1.f - w;
		s.hand[1] = Mix(s.hand[1], Vec3(4.f + swing, 24.f, 0.f + swing * 0.25f), w); break;
	case Style::Crossbow: case Style::Musket: s.hand[1] = Mix(s.hand[1], Vec3(10.f + swing * 0.15f, 18.f, -2.f), w); s.blade = Mix(s.blade, {0.42f, -0.72f, 0.54f}, w); s.edge = Mix(s.edge, {0.7f, 0.6f, 0.2f}, w); break;
	case Style::Tube: s.hand[1] = Mix(s.hand[1], Vec3(4.f + swing * 0.4f, 27.f, -12.f), w); s.blade = Mix(s.blade, {0.95f, 0.05f, 0.1f}, w); break;
	default: s.hand[1] = Mix(s.hand[1], Vec3(4.f + swing, 25.f, 0.f + swing * 0.25f), w * 0.8f); break;
	}
}

void AimPose(Stance& s, const PoseInput& in, float clock, float go)
{
	const Stance rest = s;
	const bool loads = in.act == Act::Reload, saddle = in.gait == Gait::Ride;
	float lefty = 0.f, slide = 0.f;
	Hands h = loads ? Load(in, clock, lefty, slide) : Shoot(in, clock);
	const float up = loads ? 1.f : Smooth(0.f, 1.f, in.aim.up), lift = loads ? 0.f : Clamp(in.aim.pitch, -70.f, 75.f);
	const Vec3 pivot{0.f, 0.f, 36.f};
	const auto Tip = [&](const Vec3& v) { return Lift(v - pivot, lift) + pivot; };
	h.l = Tip(h.l); h.r = Tip(h.r); h.blade = Lift(h.blade, lift); h.edge = Lift(h.edge, lift);
	// Side on, a body leans with its flank. Square on, with its back.
	const float side = Clamp01((h.hips + h.turn) / 80.f);
	h.bend += lift * 0.30f * (1.f - side); h.tilt += lift * 0.12f * (1.f - side);
	const float roll = lift * 0.30f * side;
	if (saddle)
	{
		// The seat follows the horse and everything above the waist follows the target.
		h.turn += h.hips; h.hips = 0.f; h.sink = 0.f;
		const float full = Clamp(in.twist + h.turn, -100.f, 115.f);
		h.l = Swivel(h.l, in.twist); h.r = Swivel(h.r, in.twist); h.blade = Swivel(h.blade, in.twist); h.edge = Swivel(h.edge, in.twist);
		s.chest = {h.bend, full - in.twist * 0.8f, roll}; s.head = {h.nod + lift * 0.5f, Clamp(in.twist - full, -80.f, 80.f) + in.twist * 0.15f, h.tilt};
	}
	else
	{
		s.hip = {s.hip.x, s.hip.y, s.hip.z + h.sink}; s.pelvis = {s.pelvis.x * 0.4f, h.hips, 0.f}; s.chest = {h.bend, h.turn, roll}; s.head = {h.nod + lift * 0.6f, -(h.hips + h.turn), h.tilt};
		s.foot[0] = Mix(h.lead, s.foot[0], go); s.foot[1] = Mix(h.rear, s.foot[1], go); s.toe[0] *= go; s.toe[1] = Lerp(h.heel, s.toe[1], go);
	}
	s.hand[1] = h.r; s.blade = h.blade; s.edge = h.edge; s.join = h.join; s.elbow = h.elbow; s.elbowL = h.elbowL; s.lefty = lefty; s.slide = slide; s.nock = !loads && HeldLikeBow(in.aim.style) ? Smooth(0.f, 0.35f, in.aim.pull) * up : 0.f;
	if (h.join == 0.f) { s.hand[0] = h.l; }
	if (up < 1.f)
	{
		// The weapon comes up in an arc and not through her ribs.
		const float k = up;
		for (int i = 0; i < 2; ++i) { s.hand[i] = Mix(rest.hand[i], s.hand[i], k) + Vec3(9.f, 0.f, 0.f) * std::sin(k * kPi); }
		s.blade = Mix(rest.blade, s.blade, k); s.edge = Mix(rest.edge, s.edge, k); s.join = Lerp(rest.join, s.join, k); s.chest = Mix(rest.chest, s.chest, k); s.pelvis = Mix(rest.pelvis, s.pelvis, k); s.head = Mix(rest.head, s.head, k); s.hip = Mix(rest.hip, s.hip, k);
		s.elbow = Lerp(rest.elbow, s.elbow, k); s.elbowL = Lerp(rest.elbowL, s.elbowL, k);
		for (int i = 0; i < 2; ++i) { s.foot[i] = Mix(rest.foot[i], s.foot[i], k); s.toe[i] = Lerp(rest.toe[i], s.toe[i], k); }
	}
}

namespace { Frame3 Set(const Vec3& blade, const Vec3& edge, const Vec3& at) { Frame3 f; f.m.x = Norm(blade); f.m.z = Norm(Cross(f.m.x, edge)); f.m.y = Cross(f.m.z, f.m.x); f.pos = at; return f; } }
Frame3 StowPouch(Gear g, bool& hip)
{
	hip = true;
	switch (g)
	{
	case Gear::Quiver: return Set({-0.42f, 0.10f, -0.90f}, {0.86f, 0.30f, -0.40f}, {-3.f, 20.f, 12.f});
	case Gear::BoltCase: return Set({-0.30f, 0.05f, -0.95f}, {0.95f, 0.f, -0.30f}, {4.f, 20.f, 6.f});
	default: return Set({0.05f, 0.18f, -1.f}, {-1.f, 0.f, 0.f}, {9.f, 17.f, 6.f});
	}
}
Frame3 StowRanged(Style st, bool& hip)
{
	hip = false;
	switch (st)
	{
	case Style::Shortbow: return Set({-1.f, 0.f, 0.05f}, {0.f, 0.72f, 0.70f}, {-23.f, 0.f, 14.f});
	case Style::Bow: return Set({-1.f, 0.f, 0.05f}, {0.f, 0.52f, 0.86f}, {-24.f, 0.f, 14.f});
	case Style::Longbow: return Set({-1.f, 0.f, 0.05f}, {0.f, 0.24f, 0.97f}, {-25.f, 4.f, 12.f});
	case Style::Greatbow: return Set({-1.f, 0.f, 0.05f}, {0.f, -0.55f, 0.84f}, {-29.f, 0.f, 16.f});
	case Style::Crossbow: return Set({0.f, 0.20f, 0.98f}, {0.f, -0.98f, 0.20f}, {-20.f, -5.f, 6.f});
	case Style::Musket: return Set({0.f, -0.42f, 0.90f}, {-0.3f, 0.86f, 0.40f}, {-20.f, 10.f, -14.f});
	case Style::Tube: return Set({0.f, 0.93f, 0.36f}, {1.f, 0.f, 0.f}, {-19.f, -32.f, 2.f});
	case Style::Sling: hip = true; return Set({0.10f, 0.16f, -1.f}, {1.f, 0.f, 0.f}, {8.f, 19.f, 9.f});
	case Style::Thrown: hip = true; return Set({0.f, -0.90f, -0.42f}, {-0.3f, 0.f, 1.f}, {-19.f, 15.f, 10.f});
	case Style::Chakram: hip = true; return Set({-0.35f, 0.20f, -0.92f}, {0.92f, 0.f, -0.35f}, {-6.f, 19.f, 10.f});
	default: return Set({0.f, 0.52f, 0.85f}, {-1.f, 0.f, 0.f}, {-19.f, 0.f, 20.f});
	}
}
} // namespace ab
