// A yard with an eye that can be pointed at things and hands that shoot. For the tests of the ranged weapons.
#pragma once
#include "arms.h"
#include "ab/Ranged.h"

namespace far
{
using namespace ab;

/** The yard's ground is water, all of it or north of a line. */
struct Shore : FlatWorld
{
	float from = -1e9f;
	RayHit Ray(const Vec3& a, const Vec3& b) const override { RayHit h = FlatWorld::Ray(a, b); if (h.hit && h.pos.z < 0.5f && h.pos.x > from) { h.tags |= ST_Water; } return h; }
};

inline Vec3 Eye(const Yard& y) { return y.d.hero.pos + Vec3(0.f, 0.f, y.in.mounted ? 232.f : y.in.crouched ? 92.f : 140.f) + YawRight(y.in.aimYaw) * (y.d.bag.left ? -14.f : 14.f) + YawDir(y.in.aimYaw) * 52.f; }
inline void PointAt(Yard& y, const Vec3& at) { for (int i = 0; i < 4; ++i) { const Vec3 to = at - Eye(y); y.in.aimYaw = DirYaw(to); y.in.aimPitch = std::atan2(to.z, Len2D(to)) / kDeg; } }
inline Vec3 Body(const Fighter& f) { return f.pos + Vec3(0.f, 0.f, f.height * 0.55f); }
/** Where somebody will be when it arrives. */
inline void PointAt(Yard& y, int id) { const Fighter& f = y.Of(id); PointAt(y, Body(f) + f.vel * (Dist(f.pos, y.d.hero.pos) / GetRanged(y.arm).speed)); }

/** One shot, and `after` seconds more: raise, pull all the way, stand still for `settle`, let go. With `id` the eye follows him. */
inline void Shoot(Yard& y, float settle = 0.f, float after = 0.f, int id = -1)
{
	const RangedDef& r = GetRanged(y.arm);
	const auto Hold = [&](float t) { for (; t > 0.f; t -= 1.f / 60.f) { if (id >= 0 && !y.Down(id)) { PointAt(y, id); } y.Tick(); } };
	y.in.aim = true;
	if (Pulls(r.style)) { y.in.loose = true; Hold(r.raise + r.draw + 0.05f + settle); y.in.loose = false; Hold(0.04f); }
	else { const auto Busy = [&] { return y.d.hero.act == Act::Reload || y.d.hero.aim.recover > 0.f || y.d.hero.aim.away > 0.f; }; if (y.d.quiver->undone[static_cast<int>(y.arm)] > 0) { y.in.reload = true; Hold(0.02f); } for (int i = 0; i < 600 && Busy(); ++i) { Hold(1.f / 60.f); } Hold(r.raise + 0.05f + settle); y.in.loose = true; Hold(0.04f); y.in.loose = false; Hold(r.draw + 0.02f); }
	Hold(after);
}
/** A pull that is let go early. */
inline void Snatch(Yard& y, float held, float after, int id = -1)
{
	y.in.aim = y.in.loose = true;
	for (float t = 0.f; t < held; t += 1.f / 60.f) { if (id >= 0) { PointAt(y, id); } y.Tick(); }
	y.in.loose = false;
	y.Run(after);
}
inline int Saw(const Yard& y, Ev e) { int n = 0; for (const Event& x : y.log) { n += x.type == e ? 1 : 0; } return n; }
/** Holds him where he is, for scenes about something else. */
inline void Still(Yard& y, int id) { y.Of(id).act = Act::Reel; y.Of(id).hold = 60.f; y.Of(id).t = 0.f; }
/** Somebody large and patient, who loses health and nothing else. */
inline int Post(Yard& y, Foe k, float north, float east = 0.f, float hp = 1000.f) { const int id = y.Put(k, north, east, true, false, hp); y.Of(id).guard = y.Of(id).maxGuard = 1e6f; return id; }
} // namespace far
