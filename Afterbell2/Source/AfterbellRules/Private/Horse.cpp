#include "ab/Horse.h"

namespace ab
{
namespace
{
constexpr float kTurn = 2.f * kPi;
/** Values at five paces: walk, trot, canter, gallop, full gallop. In between they blend. */
struct Table
{
	float v[5];
	float At(float pace) const
	{
		static const float keys[5] = {150.f, 400.f, 750.f, 1300.f, 1950.f};
		if (pace <= keys[0]) { return v[0]; }
		for (int i = 1; i < 5; ++i) { if (pace < keys[i]) { return Lerp(v[i - 1], v[i], (pace - keys[i - 1]) / (keys[i] - keys[i - 1])); } }
		return v[4];
	}
};
// Left fore, right fore, left hind, right hind: when each lands, as a share of the stride after the left hind.
const Table kLand[4] = {{{0.25f, 0.50f, 0.32f, 0.36f, 0.38f}}, {{0.75f, 1.00f, 0.62f, 0.50f, 0.50f}}, {{0.f, 0.f, 0.f, 0.f, 0.f}}, {{0.50f, 0.50f, 0.30f, 0.14f, 0.12f}}};
const Table kDuty{{0.62f, 0.42f, 0.31f, 0.205f, 0.168f}}, kReach{{165.f, 250.f, 330.f, 500.f, 655.f}};
const Table kLiftFore{{13.f, 23.f, 30.f, 42.f, 50.f}}, kLiftHind{{10.f, 17.f, 22.f, 30.f, 35.f}}, kFoldFore{{46.f, 62.f, 70.f, 84.f, 90.f}}, kFoldHind{{34.f, 46.f, 50.f, 58.f, 62.f}};
const Table kBob{{0.f, 0.f, 4.5f, 6.f, 5.5f}}, kBobAt{{0.92f, 0.92f, 0.93f, 0.85f, 0.84f}}, kBounce{{1.1f, 3.8f, 0.f, 0.f, 0.f}};
const Table kPitch{{0.f, 0.f, 5.f, 3.8f, 3.2f}}, kPitchAt{{0.08f, 0.08f, 0.08f, 0.05f, 0.05f}}, kFlex{{0.f, 0.f, 3.f, 5.f, 6.f}};
const Table kNeck{{-6.f, 5.f, 1.f, -12.f, -20.f}}, kNose{{2.f, -4.f, 2.f, 12.f, 18.f}}, kNod{{0.f, 0.f, 4.f, 5.f, 5.f}}, kNodTwice{{3.4f, 0.8f, 0.f, 0.f, 0.f}};

float Frac(float v) { return v - std::floor(v); }
Mat3 Pitch(float p) { return Mat3::From({p, 0.f, 0.f}); }
Frame3 Along(const Vec3& at, const Vec3& to, const Vec3& up)
{
	Frame3 f;
	f.pos = at; f.m.x = Norm(to - at, {1.f, 0.f, 0.f}); f.m.y = Norm(Cross(up, f.m.x), {0.f, 1.f, 0.f}); f.m.z = Cross(f.m.x, f.m.y);
	return f;
}
Frame3 Hang(const Vec3& at, const Vec3& to, const Vec3& front)
{
	Frame3 f;
	f.pos = at; f.m.z = -Norm(to - at, {0.f, 0.f, -1.f}); f.m.y = Norm(Cross(f.m.z, front), {0.f, 1.f, 0.f}); f.m.x = Cross(f.m.y, f.m.z);
	return f;
}
/** The joint between two bones that run from `a` to `c`. Pulls `c` in when it is out of reach. */
Vec3 Bend(const Vec3& a, Vec3& c, float l0, float l1, const Vec3& pole)
{
	const Vec3 d = c - a, n = Norm(d, {0.f, 0.f, -1.f});
	const float D = Clamp(Len(d), std::fabs(l0 - l1) + 0.5f, l0 + l1 - 0.02f), k = Clamp((l0 * l0 + D * D - l1 * l1) / (2.f * l0 * D), -1.f, 1.f);
	c = a + n * D;
	return a + n * (l0 * k) + Norm(pole - n * Dot(pole, n), {1.f, 0.f, 0.f}) * (l0 * std::sqrt(std::max(0.f, 1.f - k * k)));
}
Vec3 Side(const Vec3& v, bool right) { return {v.x, right ? v.y : -v.y, v.z}; }
/** Goes from -1 to 1 while a foot is in the air. It keeps moving back a little after it leaves and before it lands. */
float Swing(float w)
{
	constexpr float m = -0.55f;
	const float a = w * w, b = a * w;
	return -(2.f * b - 3.f * a + 1.f) + (b - 2.f * a + w) * m + (-2.f * b + 3.f * a) + (b - a) * m;
}
} // namespace

const char* HorseBoneName(int i)
{
	static const char* n[kHorseBones] = {
		"Pelvis", "Loin", "Chest", "Neck1", "Neck2", "Neck3", "Head", "Jaw", "EarL", "EarR", "Mane1", "Mane2", "Mane3", "Mane4", "Tail1", "Tail2", "Tail3", "Tail4", "Tail5",
		"ScapulaL", "HumerusL", "RadiusL", "CannonL", "PasternL", "HoofL", "ScapulaR", "HumerusR", "RadiusR", "CannonR", "PasternR", "HoofR",
		"FemurL", "TibiaL", "ShankL", "AnkleL", "HindL", "FemurR", "TibiaR", "ShankR", "AnkleR", "HindR"};
	return i >= 0 && i < kHorseBones ? n[i] : "";
}
const HorseShape& GetShape(Mount)
{
	static const HorseShape horse;
	return horse;
}
float HorseRig::Duty(float pace) { return kDuty.At(pace); }
float HorseRig::Reach(float pace) { return kReach.At(pace); }
float HorseRig::Lead(float pace) { return kLand[0].At(pace); }

const std::array<Frame3, kHorseBones>& HorseRig::Standing(Mount m)
{
	static const std::array<std::array<Frame3, kHorseBones>, kMounts> all = [] {
		std::array<std::array<Frame3, kHorseBones>, kMounts> r;
		for (int i = 0; i < kMounts; ++i) { HorseRig h; h.Reset(static_cast<Mount>(i)); r[static_cast<size_t>(i)] = h.bones; }
		return r;
	}();
	return all[static_cast<size_t>(m)];
}

void HorseRig::Reset(Mount m)
{
	*this = HorseRig();
	who = m;
	for (Vec3& v : planted) { v.x = 1e9f; }
	const HorseShape& S = GetShape(m);
	tail[0] = S.dock;
	for (int i = 1; i < 6; ++i) { tail[i] = tail[i - 1] + Norm(i == 1 ? Vec3(-0.34f, 0.f, -0.94f) : Vec3(-0.05f, 0.f, -1.f)) * S.tail; }
	for (int i = 0; i < 6; ++i) { was[i] = tail[i]; }
	Foot f[4];
	for (int i = 0; i < 4; ++i) { f[i].toe = Side(i < 2 ? S.fore[6] : S.hind[5], i % 2 == 1); }
	const float neck[4] = {};
	Solve({}, f, neck, {}, 0.f, 0.f);
}

void HorseRig::Solve(const Trunk& t, const Foot (&f)[4], const float (&neck)[4], const Vec3& look, float ears, float jaw)
{
	const HorseShape& S = GetShape(who);
	const Mat3 roll = Mat3::From({0.f, 0.f, t.roll});
	Frame3& loin = B(HB::Loin); Frame3& pelvis = B(HB::Pelvis); Frame3& chest = B(HB::Chest);
	loin.m = roll * Pitch(t.pitch); loin.pos = roll.Apply(S.loin + Vec3(t.fore, 0.f, t.bob));
	pelvis.m = loin.m * Pitch(t.flex); pelvis.pos = loin.pos + pelvis.m.Apply(S.pelvis - S.loin);
	chest.m = loin.m * Pitch(-t.flex); chest.pos = loin.pos + chest.m.Apply(S.chest - S.loin);

	// Neck and head hang on one another. Each link adds its own turn.
	const Vec3 sky{0.f, 0.f, 1.f};
	const Vec3 knots[5] = {S.neck[0], S.neck[1], S.neck[2], S.head, S.muzzle};
	Mat3 D = chest.m;
	Vec3 P = chest.Apply(S.neck[0] - S.chest);
	for (int i = 0; i < 4; ++i)
	{
		D = D * Mat3::From({neck[i] + look.y * 0.25f, look.x * 0.25f, i == 3 ? look.z : 0.f});
		const Mat3 rest = Along(knots[i], knots[i + 1], sky).m;
		bones[static_cast<size_t>(static_cast<int>(HB::Neck1) + i)] = {D * rest, P};
		bones[static_cast<size_t>(static_cast<int>(HB::Mane1) + i)] = {D * rest * Mat3::From({-0.55f * mane[i], 0.f, mane[i]}), P + D.Apply(S.mane[i] - knots[i])};
		if (i < 3) { P = P + D.Apply(knots[i + 1] - knots[i]); }
	}
	B(HB::Jaw) = {D * Pitch(-jaw), P + D.Apply(S.jaw - S.head)};
	for (int i = 0; i < 2; ++i)
	{
		const float flick = std::max(0.f, std::sin(clock * (i ? 0.83f : 1.07f) + static_cast<float>(i) * 2.f) - 0.86f) * 7.f * std::sin(clock * 17.f) * (1.f - go);
		B(i ? HB::EarR : HB::EarL) = {D * Mat3::From({ears, flick * (i ? 24.f : -24.f), 0.f}), P + D.Apply(Side(S.ear, i == 1) - S.head)};
	}
	const Frame3 here = Place();
	const Vec3 lift = pelvis.m.Apply(Vec3(-0.6f, 0.f, 0.8f));
	for (int i = 0; i < 5; ++i) { bones[static_cast<size_t>(static_cast<int>(HB::Tail1) + i)] = Along(here.Inv(tail[i]), here.Inv(tail[i + 1]), lift); }

	for (int i = 0; i < 4; ++i)
	{
		const bool front = i < 2, right = i % 2 == 1;
		const Vec3* q = front ? S.fore + 1 : S.hind;                      // both lists: root, middle, low joint, fetlock, coffin, toe
		const Mat3 hoof = Mat3::From({-f[i].hoof, 0.f, 0.f});
		Vec3 coffin = f[i].toe + hoof.Apply(Side(q[4] - q[5], right));
		Vec3 fetlock = coffin + Pitch(f[i].sink - f[i].hoof * 0.72f).Apply(Side(q[3] - q[4], right));
		const Vec3 aim = fetlock;
		const Frame3& body = front ? chest : pelvis;
		const Vec3 ahead = body.m.x, back = ahead * -1.f;
		const HB first = front ? (right ? HB::ScapulaR : HB::ScapulaL) : (right ? HB::FemurR : HB::FemurL);
		size_t b = static_cast<size_t>(first);
		if (front)
		{
			// The shoulder blade glides over the ribs and carries the whole leg with it.
			const Vec3 top = chest.Apply(Side(S.fore[0], right) - S.chest), v = chest.m.Inv(fetlock - top), v0 = Side(S.fore[4] - S.fore[0], right);
			const float swing = (std::atan2(v.x, -v.z) - std::atan2(v0.x, -v0.z)) / kDeg, fold = Clamp01(1.f - Len(v) / Len(v0));
			const Vec3 shoulder = top + (chest.m * Pitch(Clamp(swing * 0.45f + fold * 14.f, -17.f, 19.f))).Apply(Side(S.fore[1] - S.fore[0], right));
			const float l1 = Dist(q[1], q[0]), l2 = Dist(q[2], q[1]), l3 = Dist(q[3], q[2]), low = Dist(q[3], q[1]);
			const float short_ = 1.f - Dist(fetlock, shoulder) / Dist(q[3], q[0]);
			const float D2 = Clamp(short_ > 0.f ? low * (1.f - 0.92f * short_) : low * (1.f - short_), std::fabs(l2 - l3) + 1.f, l2 + l3 - 0.03f);
			const Vec3 elbow = Bend(shoulder, fetlock, l1, D2, back), knee = Bend(elbow, fetlock, l2, l3, ahead);
			coffin += fetlock - aim;
			bones[b++] = Hang(top, shoulder, ahead); bones[b++] = Hang(shoulder, elbow, ahead); bones[b++] = Hang(elbow, knee, ahead); bones[b++] = Hang(knee, fetlock, ahead);
		}
		else
		{
			// Stifle and hock can only open and close together. Find the one opening that reaches the ground.
			const Vec3 hip = pelvis.Apply(Side(S.hind[0], right) - S.pelvis);
			const float l1 = Dist(q[1], q[0]), l2 = Dist(q[2], q[1]), l3 = Dist(q[3], q[2]), want = Dist(fetlock, hip);
			const auto Corner = [](const Vec3& a, const Vec3& at_, const Vec3& c) { return std::acos(Clamp(Dot(Norm(a - at_), Norm(c - at_)), -1.f, 1.f)) / kDeg; };
			const float knee0 = Corner(q[0], q[1], q[2]), hock0 = Corner(q[1], q[2], q[3]);
			float lo = 38.f, hi = 164.f, low = 0.f;
			for (int k = 0; k < 16; ++k)
			{
				const float s = (lo + hi) * 0.5f, h = std::min(hock0 + (s - knee0) * 0.92f, 175.f);
				low = std::sqrt(l2 * l2 + l3 * l3 - 2.f * l2 * l3 * std::cos(h * kDeg));
				const float off = std::acos(Clamp((l2 * l2 + low * low - l3 * l3) / (2.f * l2 * low), -1.f, 1.f)) / kDeg;
				(l1 * l1 + low * low - 2.f * l1 * low * std::cos(std::min(s + off, 179.5f) * kDeg) < want * want ? lo : hi) = s;
			}
			const Vec3 out = ahead + pelvis.m.y * (right ? 0.22f : -0.22f);
			const Vec3 stifle = Bend(hip, fetlock, l1, low, out), hock = Bend(stifle, fetlock, l2, l3, back);
			coffin += fetlock - aim;
			bones[b++] = Hang(hip, stifle, ahead); bones[b++] = Hang(stifle, hock, ahead); bones[b++] = Hang(hock, fetlock, ahead);
		}
		bones[b++] = Hang(fetlock, coffin, ahead);
		bones[b] = {hoof, coffin};
	}
}

void HorseRig::Tick(float dt, const HorseInput& in, const IWorldProbe* probe)
{
	const HorseShape& S = GetShape(who);
	falls.clear();
	slid = 0.f;
	dt = Clamp(dt, 0.f, 0.05f);
	if (dt <= 0.f) { return; }
	clock += dt;
	const bool jumped = !fresh && Dist(in.pos, at) > 400.f;
	at = in.pos; facing = in.yaw;
	if (fresh || jumped) { const Frame3 h = Place(); const auto& rest = Standing(who); for (int i = 0; i < 6; ++i) { const size_t b = static_cast<size_t>(static_cast<int>(HB::Tail1) + std::min(i, 4)); tail[i] = was[i] = h.Apply(i < 5 ? rest[b].pos : rest[b].Apply({S.tail, 0.f, 0.f})); } for (bool& d : down) { d = false; } }
	fresh = false;

	const float pace = std::max(in.pace, 0.f), step = std::max({pace, std::fabs(in.turn) * 1.15f, std::fabs(in.side)});
	const float quick = Smooth(500.f, 1900.f, pace);
	go = Damp(go, in.grounded ? Smooth(14.f, 70.f, step) : go, 12.f, dt);
	const float reach = kReach.At(step), duty = kDuty.At(step), beat = step / reach;   // strides per second
	if (in.grounded) { phase = Frac(phase + beat * dt); }
	up = Damp(up, in.grounded ? 0.f : 1.f, in.grounded ? 14.f : 18.f, dt);
	if (!in.grounded) { air += dt; fell = in.rise; }
	else if (air > 0.f)
	{
		if (air > 0.12f)
		{
			// The fore feet meet the ground first.
			squashV -= Clamp(-fell * 0.16f, 40.f, 190.f);
			// The body eases into the new beat instead of snapping to it.
			skew += phase - kLand[0].At(step); skew -= std::round(skew);
			phase = kLand[0].At(step);
			for (int i = 0; i < 2; ++i) { falls.push_back({Place().Apply(Side(S.fore[6], i == 1)), 1.f, i}); }
		}
		air = 0.f;
	}
	if (in.beat >= 0.f) { skew += phase - in.beat; skew -= std::round(skew); phase = in.beat; }
	squashV += (-squash * 190.f - squashV * 17.f) * dt; squash = Clamp(squash + squashV * dt, -26.f, 10.f);
	skew = Damp(skew, 0.f, 6.f, dt);
	brake = Damp(brake, in.braking && pace > 80.f && in.grounded ? 1.f : 0.f, 9.f, dt);
	lean = Damp(lean, Clamp(std::atan(pace * in.turn * kDeg / 980.f) / kDeg * 0.30f + in.side * 0.012f, -15.f, 15.f), 7.f, dt);
	bend = Damp(bend, Clamp(in.turn * 0.17f, -24.f, 24.f), 7.f, dt);
	rear = std::max(0.f, rear - dt);
	const float r01 = 1.f - rear / 1.25f, high = rear > 0.f ? Smooth(0.f, 0.36f, r01) * (1.f - Smooth(0.52f, 0.97f, r01)) : 0.f;

	// Feet.
	Foot f[4];
	const Mat3 turned = Mat3::From({0.f, in.yaw, 0.f});
	const float period = beat > 0.01f ? 1.f / beat : 0.f, spin = in.turn * kDeg;
	float share[4] = {};
	for (int i = 0; i < 4; ++i)
	{
		const bool front = i < 2, right = i % 2 == 1;
		const float u = Frac(phase - kLand[i].At(step) + 1e-5f);
		Vec3 home = Side(front ? S.fore[6] : S.hind[5], right);
		home.y *= 1.f - 0.38f * quick; home.x += front ? -4.f * go : 2.f * go;
		// How far the ground runs away under this foot while it stands. In a turn the outer feet cover more.
		Vec3 run{(pace - spin * home.y) * duty * period, (in.side + spin * home.x) * duty * period, 0.f};
		const float longest = front ? 116.f : 120.f;
		if (Len(run) > longest) { run = run * (longest / Len(run)); }
		run = run * go;
		const float fast = Smooth(300.f, 1500.f, step);
		if (u < duty)
		{
			const float s = u / duty;
			share[i] = s;
			f[i].toe = home + run * (0.5f - s);
			f[i].hoof = go * Smooth(0.60f, 1.f, s) * Lerp(18.f, 44.f, fast);
			f[i].sink = go * std::sin(s * kPi) * Lerp(4.f, front ? 21.f : 17.f, fast);
		}
		else
		{
			const float w = (u - duty) / (1.f - duty), end = Lerp(18.f, 44.f, fast);
			share[i] = -1.f;
			f[i].toe = home + run * (0.5f * Swing(w)) + Vec3(0.f, 0.f, go * (front ? kLiftFore : kLiftHind).At(step) * std::pow(std::sin(kPi * w), 0.85f));
			const float peak = (front ? kFoldFore : kFoldHind).At(step) * Smooth(0.f, 0.26f, w) * (1.f - Smooth(0.44f, 0.84f, w));
			f[i].hoof = go * (std::max(end * (1.f - Smooth(0.f, 0.4f, w)), peak) - 9.f * Smooth(0.62f, 0.86f, w) * (1.f - Smooth(0.92f, 1.f, w)));
		}
		if (probe && in.grounded)
		{
			const Vec3 w = in.pos + turned.Apply(Flat(f[i].toe));
			const RayHit h = probe->Ray(w + Vec3(0.f, 0.f, 75.f), w - Vec3(0.f, 0.f, 80.f));
			drop[i] = Damp(drop[i], h.hit && h.normal.z > 0.35f ? Clamp(h.pos.z - in.pos.z, -60.f, 60.f) : 0.f, 20.f, dt);
		}
		else if (!in.grounded) { drop[i] = Damp(drop[i], 0.f, 8.f, dt); }
		f[i].toe.z += drop[i];
		const bool lands = share[i] >= 0.f && in.grounded && go > 0.35f;
		if (lands && !down[i] && high < 0.2f) { falls.push_back({in.pos + turned.Apply(f[i].toe), Clamp(0.3f + step * 0.0004f, 0.3f, 1.f), i}); }
		down[i] = share[i] >= 0.f;
	}
	const float fore = (drop[0] + drop[1]) * 0.5f, hind = (drop[2] + drop[3]) * 0.5f;
	slope = Damp(slope, std::atan2(fore - hind, S.fore[6].x - S.hind[5].x) / kDeg, 9.f, dt);

	// Trunk.
	Trunk t;
	const auto Wave = [&](float at_, float times = 1.f) { return std::cos(kTurn * times * (phase + skew - at_)); };
	const float breath = std::sin(clock * 1.5f), still = 1.f - go;
	t.bob = go * (kBob.At(step) * Wave(kBobAt.At(step)) + kBounce.At(step) * Wave(0.46f, 2.f) - 2.5f * quick) + squash + breath * 0.4f * still + (fore + hind) * 0.5f - 7.f * brake;
	t.pitch = go * (kPitch.At(step) * Wave(kPitchAt.At(step)) + 0.7f * (1.f - Smooth(200.f, 400.f, step)) * Wave(0.1f, 2.f)) + slope * 0.9f + 5.5f * brake;
	t.flex = go * kFlex.At(step) * Wave(0.90f) + 4.f * brake - squash * 0.12f;
	t.roll = lean;
	const float rise = Clamp(fell / 700.f, -1.f, 1.f), climb = rise * 0.5f + 0.5f;
	t.pitch += up * Lerp(-13.f, 17.f, climb); t.flex += up * Lerp(5.f, -4.f, climb);
	if (high > 0.f)
	{
		// Up on the hind legs: the trunk turns about the hips.
		t.pitch += 33.f * high;
		const Vec3 hip = S.hind[0] - Vec3(0.f, S.hind[0].y, 0.f), moved = hip + Pitch(33.f * high).Apply(S.loin - hip) - S.loin;
		t.fore += moved.x - 4.f * high; t.bob += moved.z - 9.f * high;
	}
	if (up > 0.01f || high > 0.01f)
	{
		// Feet that carry nothing follow the body instead of the ground.
		const Mat3 loin = Mat3::From({0.f, 0.f, t.roll}) * Pitch(t.pitch);
		const Vec3 mid = Mat3::From({0.f, 0.f, t.roll}).Apply(S.loin + Vec3(t.fore, 0.f, t.bob));
		for (int i = 0; i < 4; ++i)
		{
			const bool front = i < 2, right = i % 2 == 1;
			const float w = front ? std::max(up, Smooth(0.f, 0.35f, high)) : up;
			if (w <= 0.f) { continue; }
			Vec3 at_ = Side(front ? S.fore[6] : S.hind[5], right);
			float hoof;
			if (front && high > 0.f) { const float paw = std::sin(clock * 9.f + (right ? 0.f : 2.4f)); at_ += Vec3(6.f + 12.f * paw, 0.f, 46.f + 14.f * paw); hoof = 70.f - 14.f * paw; }
			else if (front) { at_ += Mix(Vec3(34.f, 0.f, 5.f), Vec3(4.f + (right ? 7.f : 0.f), 0.f, 50.f), climb); hoof = Lerp(-4.f, 82.f, climb); }
			else { at_ += Mix(Vec3(12.f, 0.f, 34.f), Vec3(-50.f + (right ? 8.f : 0.f), 0.f, 15.f), climb); hoof = Lerp(34.f, 56.f, climb); }
			f[i].toe = Mix(f[i].toe, mid + loin.Apply(at_ - S.loin), w); f[i].hoof = Lerp(f[i].hoof, hoof, w); f[i].sink *= 1.f - w;
		}
	}

	// Head and neck.
	float want = 0.f, look = 0.f;
	if (in.minding && go < 0.6f)
	{
		const Vec3 d = turned.Inv(in.mind - in.pos);
		const float side = DirYaw(d);
		if (std::fabs(side) < 125.f) { want = Clamp(side, -78.f, 78.f); look = Clamp(std::atan2(in.mind.z - in.pos.z - 175.f, std::max(Len2D(d), 60.f)) / kDeg, -22.f, 14.f); }
	}
	else if (go < 0.2f) { want = 16.f * std::sin(clock * 0.31f) + 9.f * std::sin(clock * 0.83f); }
	gaze = Damp(gaze, want, 3.2f, dt); nod = Damp(nod, look, 3.f, dt);
	const float toss = still * std::max(0.f, std::sin(clock * 0.47f) - 0.965f) * 28.f * std::sin(clock * 8.f);
	const float wave = go * (kNod.At(step) * -Wave(0.55f) + kNodTwice.At(step) * Wave(0.30f, 2.f));
	const float carry = go * kNeck.At(step) + 10.f * brake + 9.f * high - 7.f * up * (1.f - climb) + 8.f * up * climb + breath * 0.8f * still - slope * 0.35f - (in.ridden ? 0.f : 3.f * still);
	const float neck[4] = {carry * 0.50f + wave * 0.5f, carry * 0.32f + wave * 0.3f + toss * 6.f, carry * 0.18f + wave * 0.2f, go * kNose.At(step) - carry * 0.35f - wave * 0.6f - 11.f * brake - 36.f * high + toss * 14.f};
	const Vec3 turn{gaze + bend, nod, 0.f};
	const float ears = -34.f * quick - 22.f * brake - 30.f * high + 5.f * breath * still, jaw = 5.f * brake + 9.f * high + 2.5f * quick;

	// Mane: lifted by speed, thrown by every stride.
	for (int i = 0; i < 4; ++i)
	{
		const float k = static_cast<float>(i), aim = 5.f * go + 30.f * quick + 8.f * up * (1.f - climb) + (3.f + 13.f * quick) * go * std::sin(kTurn * (phase + skew) - 0.8f * k) + 6.f * quick * std::sin(clock * 13.f + k * 2.1f) - 9.f * squash * 0.1f + 14.f * high;
		maneV[i] += ((aim - mane[i]) * 210.f - maneV[i] * 15.f) * dt; mane[i] = Clamp(mane[i] + maneV[i] * dt, -12.f, 74.f);
	}
	Solve(t, f, neck, turn, ears, jaw);

	// Tail: a hanging chain that the dock lifts with speed. Air holds it back, the legs keep it out.
	{
		const Frame3 here = Place(), pelvis = here * B(HB::Pelvis);
		const Vec3 dock = pelvis.Apply(S.dock - S.pelvis), out = pelvis.m.Apply(Norm(Mix(Vec3(-0.30f, 0.f, -0.95f), Vec3(-0.93f, 0.f, -0.10f), Clamp01(0.75f * quick + 0.24f * go + 0.5f * high + 0.4f * up))));
		// Hair keeps up with the horse, and the air it moves through drags it back, more so the faster she goes.
		const Vec3 lead = jumped || dt <= 0.f ? Vec3() : dock - tail[0];
		const float hold = std::exp(-4.5f * dt), air_ = std::exp(-(0.55f + 0.0007f * pace) * dt), swish = still * Smooth(0.55f, 0.8f, std::sin(clock * 0.9f)) * std::sin(clock * 5.5f) * 620.f;
		for (int i = 1; i < 6; ++i)
		{
			const Vec3 v = (lead + (tail[i] - was[i] - lead) * hold) * air_;
			was[i] = tail[i];
			tail[i] += v + (Vec3(0.f, 0.f, -640.f) + pelvis.m.y * (swish + quick * 420.f * std::sin(clock * 9.f + static_cast<float>(i))) + Vec3(0.f, 0.f, quick * 260.f * std::sin(clock * 12.f + static_cast<float>(i) * 1.3f))) * (dt * dt);
		}
		tail[0] = was[0] = dock;
		for (int k = 0; k < 8; ++k)
		{
			for (int i = 1; i < 6; ++i)
			{
				const Vec3 d = tail[i] - tail[i - 1];
				const float l = Len(d), e = (l - S.tail) / std::max(l, 0.01f);
				if (i == 1) { tail[i] = Mix(tail[i] - d * e, dock + out * S.tail, 0.30f); }
				else { tail[i - 1] += d * (e * 0.4f); tail[i] -= d * (e * 0.6f); }
				Vec3 q = pelvis.Inv(tail[i]);
				const float wall = S.dock.x - S.pelvis.x - 5.f - (i > 2 ? 3.f : 0.f);
				if (q.x > wall) { q.x = wall; tail[i] = pelvis.Apply(q); }
				tail[i].z = std::max(tail[i].z, in.pos.z + 4.f);
			}
			tail[0] = dock;
		}
		// The links must end up as long as the bones they carry.
		for (int i = 1; i < 6; ++i) { tail[i] = tail[i - 1] + Norm(tail[i] - tail[i - 1], out) * S.tail; }
		const Vec3 raise = B(HB::Pelvis).m.Apply(Vec3(-0.6f, 0.f, 0.8f));
		for (int i = 0; i < 5; ++i) { bones[static_cast<size_t>(static_cast<int>(HB::Tail1) + i)] = Along(here.Inv(tail[i]), here.Inv(tail[i + 1]), raise); }
	}

	// How well the hooves held their ground.
	for (int i = 0; i < 4; ++i)
	{
		const HB h = i == 0 ? HB::HoofL : i == 1 ? HB::HoofR : i == 2 ? HB::HindL : HB::HindR;
		const Vec3 toe = World(h).Apply(Side(i < 2 ? S.fore[6] - S.fore[5] : S.hind[5] - S.hind[4], i % 2 == 1));
		const bool held = share[i] > 0.02f && share[i] < 0.98f && in.grounded && go > 0.97f && !jumped;
		if (held && planted[i].x < 1e8f) { slid = std::max(slid, Dist2D(toe, planted[i])); }
		planted[i] = held ? toe : Vec3(1e9f, 0.f, 0.f);
	}
}
} // namespace ab
