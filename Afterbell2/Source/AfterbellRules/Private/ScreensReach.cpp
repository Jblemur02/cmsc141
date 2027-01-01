// What the path of Reach shows while he aims: the thing a shot can use, and one line under the reticle that says what will happen.
#include "ab/Screens.h"
#include "ScreenInk.h"
#include "ReachRun.h"

namespace ab
{
void Screens::ReachHints(const Game& g, float x, float y, float s, float& ty)
{
	const Duel& d = g.duel;
	const AimState& a = d.hero.aim;
	const float show = Clamp01((g.lens.aim - 0.4f) * 2.5f);
	const Vec3 eye = g.lens.eye + g.lens.Forward() * 150.f;
	// A small square round whatever a learned skill can use, and only if nothing stands before it.
	const auto Frame = [&](const Vec3& p, float half, const Ink& c)
	{
		float mx = 0.f, my = 0.f;
		if (!Project(g, p, mx, my)) { return; }
		const float k = 540.f / std::tan(g.lens.fov * 0.5f * kDeg), r = Clamp(half * k / std::max(Dist(p, g.lens.eye), 1.f), 7.f, 60.f);
		canvas.Ring(mx, my, r + 1.5f, 5.f, kNight.Dim(0.5f * show), 0.f, 360.f, 4); canvas.Ring(mx, my, r, 2.5f, c.Dim(show), 0.f, 360.f, 4);
	};
	const bool charged = a.steady >= 0.6f || a.pull >= 0.98f;
	for (const ReachSpot& p : d.spots)
	{
		const bool can = p.kind == SpotKind::Bell ? g.book.Has(Ability::BellRinger) : p.kind == SpotKind::Tie ? g.book.Has(Ability::CutCord) : g.book.Has(Ability::BankShot);
		if (!can || p.done || p.kind == SpotKind::Latch || Dist(p.pos, eye) > 6500.f) { continue; }
		if (p.kind == SpotKind::Plate && Dot(eye - p.pos, p.face) < 30.f) { continue; }
		const RayHit h = g.world->Ray(eye, p.pos);
		if (h.hit && Dist(h.pos, p.pos) > p.radius + 30.f) { continue; }
		Frame(p.pos, p.kind == SpotKind::Plate ? 50.f : p.radius, p.kind == SpotKind::Plate && !charged ? kDim : kTeal);
	}
	for (const Fighter& f : d.foes)
	{
		if (!ReachRun::Strapped(d, f) || Dist(f.pos, eye) > 3200.f || std::fabs(Wrap180(DirYaw(Flat(eye - f.pos)) - f.yaw)) > 65.f) { continue; }
		const Vec3 p = ReachRun::BuckleAt(f);
		const RayHit h = g.world->Ray(eye, p);
		if (!h.hit || Dist(h.pos, p) < 30.f) { Frame(p, 13.f, kBronze); }
	}
	// Steady: two short strokes close the reticle from the sides.
	if (a.held >= kLineUp) { for (const float o : {-1.f, 1.f}) { canvas.Line(x + o * (s + 30.f), y - 7.f, x + o * (s + 30.f), y + 7.f, 3.f, kSky.Dim(show)); } }
	const auto Say = [&](const std::string& text, const Ink& c) { canvas.Text(x, ty, 21.f, text, c.Dim(show), Align::Centre, Face::Bold, true); ty += 27.f * canvas.textScale; };
	if (d.hero.act != Act::Reload && d.foresight.hint[0]) { Say(d.foresight.hint, kTeal); }
	if (ReachRun::Missed(d)) { Say(KeyOf(Bind::Interact) + " calls it back", kBronze); }
}
} // namespace ab
