#include "ScreenInk.h"
#include "ab/Screens.h"

// What a player has to see about somebody he looks after: how he is, what has been done for him, and when the wind comes.
namespace ab
{
void Screens::Wards(const Game& g)
{
	if (g.phase != Phase::Play) { return; }
	const bool fight = g.duel.InFight();
	for (const Ward& who : g.wards)
	{
		const Ally* a = g.AllyOf(who.id);
		float sx = 0.f, sy = 0.f;
		if (!a || Dist(a->pos, g.stride.pos) > 4500.f || !Project(g, a->pos + Vec3(0.f, 0.f, who.down > 0.f ? 80.f : 215.f), sx, sy)) { continue; }
		// On the edge of the picture when he is out of it, so that nobody loses him in a fight.
		sx = Clamp(sx, 110.f, w - 110.f); sy = Clamp(sy, 130.f, 880.f);
		WardTone tone = WardTone::Plain;
		const std::string say = g.WardSign(who, tone);
		const bool weak = a->hp < a->full * 0.98f;
		if (say.empty() && !weak && !fight) { continue; }
		const Ink c = tone == WardTone::Good ? kTeal : tone == WardTone::Bad ? kRed : kPaper;
		const float part = Clamp01(a->hp / std::max(a->full, 1.f)), half = 46.f;
		if (!say.empty()) { canvas.Text(sx, sy - 34.f, 21.f, say, c, Align::Centre, Face::Bold, true); }
		canvas.Box(sx - half - 2.f, sy - 2.f, half * 2.f + 4.f, 10.f, kNight.Dim(0.75f));
		if (who.raise > 0.f) { canvas.Box(sx - half, sy, half * 2.f * Clamp01(who.raise), 6.f, kSky); }
		else if (who.down > 0.f) { canvas.Box(sx - half, sy, half * 2.f * Clamp01(who.down / 12.f), 6.f, kRed.Dim(0.8f)); }
		else { canvas.Box(sx - half, sy, half * 2.f * part, 6.f, part > 0.5f ? kTeal : part > 0.25f ? kBronze : kRed); }
	}
	// Steadfast, beside his own guard, where the eyes are while he blocks.
	float sx = 0.f, sy = 0.f;
	if (g.duel.steadfast > 0.f && Project(g, g.stride.pos + Vec3(0.f, 0.f, 120.f), sx, sy)) { canvas.Text(sx - 96.f, sy, 20.f, "Steadfast", kTeal, Align::Centre, Face::Bold, true); }
	// A ring that shuts as the blast comes. He has to raise his guard as it closes.
	if (g.book.Has(Ability::HoldFast) && (g.helping >= 0 || g.onArm >= 0) && g.blastIn < 1.6f && g.blastIn > -0.2f && Project(g, g.stride.pos + Vec3(0.f, 0.f, 120.f), sx, sy))
	{
		const bool now = g.blastIn < 0.75f;
		canvas.Ring(sx, sy, 46.f, 5.f, now ? kBronze : kPaper.Dim(0.6f));
		canvas.Ring(sx, sy, 46.f + 70.f * Clamp01(g.blastIn / 1.6f), 4.f, kPaper.Dim(0.8f));
		canvas.Text(sx, sy + 62.f, 24.f, std::string(now ? "Brace now: " : "Wind: ") + KeyOf(Bind::Guard), now ? kBronze : kPaper, Align::Centre, Face::Bold, true);
	}
	if (g.heldT > 0.f && Project(g, g.stride.pos + Vec3(0.f, 0.f, 200.f), sx, sy)) { canvas.Text(sx, sy, 24.f, "You hold", kTeal.Dim(Clamp01(g.heldT)), Align::Centre, Face::Bold, true); }
}
} // namespace ab
