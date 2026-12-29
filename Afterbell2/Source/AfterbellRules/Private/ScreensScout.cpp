#include "ab/Screens.h"
#include "ScreenInk.h"

// What Scout's skills add to the view: footsteps behind walls, a marked leader and the way up.
namespace ab
{
void Screens::Traces(const Game& g)
{
	float sx = 0.f, sy = 0.f;
	const auto Seen = [&](const Vec3& p) { return Project(g, p, sx, sy) && sx > 40.f && sx < w - 40.f && sy > 90.f && sy < 960.f; };
	for (const Scouting::Ear& e : g.scout.ears)
	{
		if (!Seen(e.pos + Vec3(0.f, 0.f, 90.f))) { continue; }
		// Round for boots, a plate for armor. Both fade until the next step is heard.
		const float a = Clamp01(e.t), r = 13.f + 9.f * (1.f - a);
		const Ink c = (e.armor ? kBronze : kPaper).Dim(0.35f + 0.5f * a);
		canvas.Ring(sx, sy, r + 1.5f, 6.f, kNight.Dim(0.5f * a), 0.f, 360.f, e.armor ? 4 : 18);
		canvas.Ring(sx, sy, r, 3.f, c, 0.f, 360.f, e.armor ? 4 : 18);
		if (e.armor) { canvas.Disc(sx, sy, 5.f, c, 4); }
	}
	for (const Fighter& f : g.duel.foes)
	{
		if (f.tagged <= 0.f || !f.Alive() || !Seen(f.pos + Vec3(0.f, 0.f, f.height + 70.f))) { continue; }
		canvas.Poly({{sx - 13.f, sy - 20.f}, {sx + 13.f, sy - 20.f}, {sx, sy}}, kNight.Dim(0.8f)); canvas.Poly({{sx - 9.f, sy - 18.f}, {sx + 9.f, sy - 18.f}, {sx, sy - 4.f}}, kRed.Dim(Clamp01(f.tagged)));
		canvas.Text(sx, sy - 46.f, 19.f, std::to_string(static_cast<int>(Dist(f.pos, g.stride.pos) / 100.f)) + " m", kPaper, Align::Centre, Face::Bold, true);
	}
	// The way up is often above the view, so its mark stays on the edge.
	if (g.scout.exitT > 0.f && Project(g, g.scout.top + Vec3(0.f, 0.f, 40.f), sx, sy))
	{
		sx = Clamp(sx, 80.f, w - 80.f); sy = Clamp(sy, 130.f, 940.f);
		const float a = Clamp01(g.scout.exitT);
		for (int i = 0; i < 2; ++i) { const float y = sy - 14.f * static_cast<float>(i); canvas.Line(sx - 14.f, y + 11.f, sx, y, 5.f, kNight.Dim(0.7f * a)); canvas.Line(sx, y, sx + 14.f, y + 11.f, 5.f, kNight.Dim(0.7f * a)); canvas.Line(sx - 13.f, y + 10.f, sx, y, 3.f, kTeal.Dim(a)); canvas.Line(sx, y, sx + 13.f, y + 10.f, 3.f, kTeal.Dim(a)); }
		canvas.Text(sx, sy + 18.f, 19.f, std::to_string(static_cast<int>(Dist2D(g.scout.base, g.stride.pos) / 100.f + 0.5f)) + " m", kPaper.Dim(a), Align::Centre, Face::Bold, true);
	}
}
} // namespace ab
