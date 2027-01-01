// The name of a guardian at the beginning of his fight. It used to stand in the middle of the picture, and so did he.
#include "ab/Screens.h"
#include "ScreenInk.h"

namespace ab
{
bool Screens::Nameplate(const Game& g, Card& c, float a)
{
	const Fighter* f = g.duel.boss.Active() ? g.duel.Find(g.duel.boss.fighter) : nullptr;
	if (!f || c.a != GetBoss(g.duel.boss.id).name) { return false; }
	// Everything of him that can be seen, with the weapon over his head and his arms out.
	const Vec3 side = YawRight(g.lens.yaw) * (f->radius * 1.25f + 70.f);
	Plate he{1e9f, 1e9f, -1e9f, -1e9f};
	for (const float up : {0.f, 1.2f})
	{
		for (const float s : {-1.f, 1.f})
		{
			float x = 0.f, y = 0.f;
			if (!Project(g, f->pos + side * s + Vec3(0.f, 0.f, f->height * up), x, y)) { continue; }
			he = {std::min(he.x0, x), std::min(he.y0, y), std::max(he.x1, x), std::max(he.y1, y)};
		}
	}
	// The left is free of other words at this height. On the right the notes come first. A long name gets smaller letters instead of a second line.
	const float room = std::min(w * 0.34f, 620.f);
	const auto Fit = [&](const std::string& s, float size, Face face) { const float wide = canvas.Measure(s, size, face); return wide > room ? size * room / wide : size; };
	const float big = Fit(c.a, 58.f, Face::Title), small = Fit(c.b, 26.f, Face::Body), wide = std::max(canvas.Measure(c.a, big, Face::Title), canvas.Measure(c.b, small, Face::Body)), tall = 120.f * canvas.textScale;
	const auto At = [&](int place) -> Plate
	{
		const float x = place == 1 ? w - 60.f - wide : 60.f, y = place == 1 ? 470.f : 250.f;
		return {x, y, x + wide, y + tall};
	};
	const auto Over = [&](const Plate& p) { return std::max(0.f, std::min(p.x1, he.x1) - std::max(p.x0, he.x0)) * std::max(0.f, std::min(p.y1, he.y1) - std::max(p.y0, he.y0)); };
	// It stays where it is as long as he does not come there.
	if (Over(At(c.side)) > 0.f && Over(At(1 - c.side)) < Over(At(c.side))) { c.side = 1 - c.side; }
	const Plate p = At(c.side);
	// Should he fill the picture, his name waits under his bar, where it can always be read.
	c.slip = Clamp(c.slip + (Over(p) > 0.f ? 0.12f : -0.06f), 0.f, 1.f);
	const float show = a * (1.f - c.slip);
	giant = he; plate = show > 0.f && Over(p) <= 0.f ? p : Plate{};
	if (Over(p) > 0.f) { return true; }
	const Align side2 = c.side ? Align::Right : Align::Left;
	const float x = c.side ? p.x1 : p.x0;
	canvas.Text(x, p.y0, big, c.a, kPaper.Dim(show), side2, Face::Title, true);
	canvas.Box(c.side ? p.x1 - wide * a : p.x0, p.y0 + 76.f * canvas.textScale, wide * a, 2.f, kBronze.Dim(show));
	canvas.Text(x, p.y0 + 86.f * canvas.textScale, small, c.b, kDim.Dim(show), side2, Face::Body, true);
	return true;
}

void Screens::Warn(const Game& g, float dt)
{
	std::vector<Comer> now;
	for (const Fighter& f : g.duel.foes)
	{
		bool red = false;
		const auto was = std::find_if(hints.begin(), hints.end(), [&f](const Comer& s) { return s.foe == f.id; });
		float left = f.Alive() ? g.duel.Coming(f, &red) : 9.f;
		// What has just arrived fades. It does not go out.
		const bool over = left > 0.75f;
		if (over) { if (was == hints.end()) { continue; } left = 0.f; red = was->red; }
		float x = 0.f, y = 0.f;
		const bool seen = Project(g, f.pos + Vec3(0.f, 0.f, f.height * 0.66f), x, y) && x > 0.f && x < w && y > 0.f && y < 1080.f;
		const float show = Clamp01((was != hints.end() ? was->show : 0.f) + dt * (seen || over ? -5.f : 9.f));
		if (show <= 0.f) { continue; }
		now.push_back({f.id, show, red});
		// The same two colours as the flash on the weapon, and it widens as the blow comes nearer.
		const float turn = Wrap180(DirYaw(f.pos - g.stride.pos) - g.lens.yaw), wide = Lerp(34.f, 14.f, Clamp01(left / 0.75f)), a = show * (left < Tune().glintLead ? 1.f : 0.55f);
		const Ink c = red ? kRed : kPaper;
		canvas.Ring(w * 0.5f, 540.f, 300.f, 15.f, kNight.Dim(0.5f * a), turn - wide * 0.5f - 1.f, wide + 2.f, 10);
		canvas.Ring(w * 0.5f, 540.f, 300.f, 9.f, c.Dim(a), turn - wide * 0.5f, wide, 10);
	}
	hints = std::move(now);
}
} // namespace ab
