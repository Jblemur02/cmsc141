#pragma once
#include "ab/Api.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ab
{
constexpr float kPi = 3.14159265358979f;
constexpr float kDeg = kPi / 180.f;

inline float Clamp(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float Clamp01(float v) { return Clamp(v, 0.f, 1.f); }
inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float Smooth(float a, float b, float v)
{
	const float t = Clamp01((v - a) / (b - a));
	return t * t * (3.f - 2.f * t);
}
inline float Approach(float v, float target, float step)
{
	return v < target ? std::min(v + step, target) : std::max(v - step, target);
}
/** Frame-rate independent exponential blend. */
inline float Damp(float v, float target, float rate, float dt) { return Lerp(target, v, std::exp(-rate * dt)); }
inline float Wrap180(float a)
{
	a = std::fmod(a + 180.f, 360.f);
	return a < 0.f ? a + 180.f : a - 180.f;
}

struct Vec3
{
	float x = 0.f, y = 0.f, z = 0.f;
	constexpr Vec3() = default;
	constexpr Vec3(float ix, float iy, float iz) : x(ix), y(iy), z(iz) {}
	constexpr Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
	constexpr Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
	constexpr Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
	constexpr Vec3 operator-() const { return {-x, -y, -z}; }
	Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
	Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
	Vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
};
constexpr float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
constexpr Vec3 Cross(const Vec3& a, const Vec3& b)
{
	return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float Len(const Vec3& a) { return std::sqrt(Dot(a, a)); }
inline float Len2D(const Vec3& a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline Vec3 Norm(const Vec3& a, const Vec3& fallback = {1.f, 0.f, 0.f})
{
	const float l = Len(a);
	return l > 1e-4f ? a * (1.f / l) : fallback;
}
inline Vec3 Flat(const Vec3& a) { return {a.x, a.y, 0.f}; }
inline float Dist(const Vec3& a, const Vec3& b) { return Len(a - b); }
inline float Dist2D(const Vec3& a, const Vec3& b) { return Len2D(a - b); }
inline Vec3 Mix(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }
inline Vec3 YawDir(float yaw) { return {std::cos(yaw * kDeg), std::sin(yaw * kDeg), 0.f}; }
inline Vec3 YawRight(float yaw) { return {-std::sin(yaw * kDeg), std::cos(yaw * kDeg), 0.f}; }
inline float DirYaw(const Vec3& d) { return std::atan2(d.y, d.x) / kDeg; }
inline Vec3 DampV(const Vec3& v, const Vec3& t, float rate, float dt) { return Mix(t, v, std::exp(-rate * dt)); }

/** Same meaning as Unreal's FRotator. */
struct Rot
{
	float pitch = 0.f, yaw = 0.f, roll = 0.f;
};
inline Rot MixRot(const Rot& a, const Rot& b, float t)
{
	return {Lerp(a.pitch, b.pitch, t), Lerp(a.yaw, b.yaw, t), Lerp(a.roll, b.roll, t)};
}

/** Columns are the rotated X, Y and Z axes. Matches FRotationMatrix. */
struct Mat3
{
	Vec3 x{1.f, 0.f, 0.f}, y{0.f, 1.f, 0.f}, z{0.f, 0.f, 1.f};
	Vec3 Apply(const Vec3& v) const { return x * v.x + y * v.y + z * v.z; }
	Vec3 Inv(const Vec3& v) const { return {Dot(x, v), Dot(y, v), Dot(z, v)}; }
	Mat3 operator*(const Mat3& o) const { return {Apply(o.x), Apply(o.y), Apply(o.z)}; }
	static Mat3 From(const Rot& r)
	{
		const float sp = std::sin(r.pitch * kDeg), cp = std::cos(r.pitch * kDeg);
		const float sy = std::sin(r.yaw * kDeg), cy = std::cos(r.yaw * kDeg);
		const float sr = std::sin(r.roll * kDeg), cr = std::cos(r.roll * kDeg);
		Mat3 m;
		m.x = {cp * cy, cp * sy, sp};
		m.y = {sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp};
		m.z = {-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp};
		return m;
	}
};

/** A place and a turn. */
struct Frame3
{
	Mat3 m;
	Vec3 pos;
	Vec3 Apply(const Vec3& v) const { return m.Apply(v) + pos; }
	Vec3 Inv(const Vec3& v) const { return m.Inv(v - pos); }
	Frame3 operator*(const Frame3& o) const { return {m * o.m, Apply(o.pos)}; }
};

struct Xform
{
	Vec3 pos;
	Rot rot;
	float scale = 1.f;
	Vec3 Apply(const Vec3& v) const { return Mat3::From(rot).Apply(v * scale) + pos; }
};

/** Closest distance between two segments. Outputs the closest points. */
inline float SegSeg(const Vec3& p1, const Vec3& q1, const Vec3& p2, const Vec3& q2, Vec3& c1, Vec3& c2)
{
	const Vec3 d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2;
	const float a = Dot(d1, d1), e = Dot(d2, d2), f = Dot(d2, r);
	float s = 0.f, t = 0.f;
	if (a > 1e-6f || e > 1e-6f)
	{
		if (a <= 1e-6f) { t = Clamp01(f / e); }
		else
		{
			const float c = Dot(d1, r);
			if (e <= 1e-6f) { s = Clamp01(-c / a); }
			else
			{
				const float b = Dot(d1, d2), den = a * e - b * b;
				s = den > 1e-6f ? Clamp01((b * f - c * e) / den) : 0.f;
				t = (b * s + f) / e;
				if (t < 0.f) { t = 0.f; s = Clamp01(-c / a); }
				else if (t > 1.f) { t = 1.f; s = Clamp01((b - c) / a); }
			}
		}
	}
	c1 = p1 + d1 * s;
	c2 = p2 + d2 * t;
	return Dist(c1, c2);
}

/** Small deterministic generator, so a seed always rebuilds the same world and the same fight. */
struct Rng
{
	uint32_t s;
	explicit Rng(uint32_t seed = 1u) : s(seed * 2654435761u + 0x9E3779B9u) { Next(); }
	uint32_t Next()
	{
		s += 0x6D2B79F5u;
		uint32_t t = s;
		t = (t ^ (t >> 15)) * (t | 1u);
		t ^= t + (t ^ (t >> 7)) * (t | 61u);
		return t ^ (t >> 14);
	}
	float F() { return static_cast<float>(Next() >> 8) / 16777216.f; }
	float R(float a, float b) { return a + (b - a) * F(); }
	int I(int n) { return n > 0 ? static_cast<int>(Next() % static_cast<uint32_t>(n)) : 0; }
	bool P(float chance) { return F() < chance; }
};

inline float Hash2(int x, int y, uint32_t seed = 0)
{
	uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + seed * 2246822519u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return static_cast<float>((h ^ (h >> 16)) & 0xFFFFFFu) / 16777215.f;
}
inline float Noise2(float x, float y, uint32_t seed = 0)
{
	const float fx = std::floor(x), fy = std::floor(y);
	const int ix = static_cast<int>(fx), iy = static_cast<int>(fy);
	const float tx = Smooth(0.f, 1.f, x - fx), ty = Smooth(0.f, 1.f, y - fy);
	return Lerp(Lerp(Hash2(ix, iy, seed), Hash2(ix + 1, iy, seed), tx),
		Lerp(Hash2(ix, iy + 1, seed), Hash2(ix + 1, iy + 1, seed), tx), ty);
}
inline float Fbm(float x, float y, int oct, uint32_t seed = 0)
{
	float v = 0.f, a = 0.5f;
	for (int i = 0; i < oct; ++i)
	{
		v += a * Noise2(x, y, seed + static_cast<uint32_t>(i));
		x *= 2.03f; y *= 2.03f; a *= 0.5f;
	}
	return v;
}
} // namespace ab
