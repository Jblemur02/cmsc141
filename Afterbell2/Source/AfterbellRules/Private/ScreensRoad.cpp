#include "ab/Screens.h"
#include "ScreenInk.h"

// What the road puts on the screen: words and bearings for sounds, and dealing with a merchant.
namespace ab
{
/** Sounds that warn of somebody, for those who read them or want to know where they come from. */
void Screens::Captions(const Game& g)
{
	const bool words = prefs->On(Opt::Captions), ways = prefs->On(Opt::Bearings);
	wordsTop = 1080.f;
	if ((!words && !ways) || g.wheel != 0) { return; }
	// Between the prompt and her health, from below: three of them, or two in large letters.
	float y = 956.f - 40.f * canvas.textScale;
	int shown = 0;
	for (size_t n = g.signs.size(); n-- > 0 && shown < 3;)
	{
		const Herald& s = g.signs[n];
		const float a = Clamp01(s.t * 6.f) * Clamp01((5.f - s.t) * 1.5f);
		if (a <= 0.f) { continue; }
		++shown;
		const float turn = Wrap180(DirYaw(s.at - g.stride.pos) - g.lens.yaw);
		const bool friendly = s.what == Omen::Thunder || s.what == Omen::Lantern || s.what == Omen::Tracks;
		const Ink c = friendly ? kPaper : kBronze;
		if (ways)
		{
			// Outside the ring that belongs to whoever looks for her, so that the two never cover each other.
			const float x = w * 0.5f, r = 244.f, wide = s.metres < 70.f ? 30.f : 18.f;
			canvas.Ring(x, 540.f, r, 9.f, kNight.Dim(0.5f * a), turn - wide * 0.5f - 1.f, wide + 2.f, 10);
			canvas.Ring(x, 540.f, r, 5.f, c.Dim(0.9f * a), turn - wide * 0.5f, wide, 10);
			const float dx = std::sin(turn * kDeg), dy = -std::cos(turn * kDeg), px = x + dx * (r + 26.f), py = 540.f + dy * (r + 26.f);
			canvas.Poly({{px + dx * 20.f, py + dy * 20.f}, {px - dy * 6.f, py + dx * 6.f}, {px + dy * 6.f, py - dx * 6.f}}, c.Dim(a));
		}
		if (!words || y < 822.f) { continue; }
		std::string text = OmenText(s.what);
		text += s.metres > 400.f ? "" : s.metres > 110.f ? ", far off" : s.metres > 45.f ? ", not far" : ", close by";
		const float tw = canvas.Measure(text, 25.f, Face::Bold), box = 40.f * canvas.textScale, left = std::min(w * 0.5f - (tw + 46.f) * 0.5f, CardLeft(g) - tw - 80.f);
		canvas.Box(left - 14.f, y - 6.f, tw + 74.f, box, kNight.Dim(0.70f * a));
		// The arrow turns with the camera, so the words need no compass. It is long and thin, or its three corners look alike.
		const float dx = std::sin(turn * kDeg), dy = -std::cos(turn * kDeg), px = left + 14.f, py = y + box * 0.5f - 6.f;
		canvas.Poly({{px + dx * 15.f, py + dy * 15.f}, {px - dx * 10.f - dy * 6.5f, py - dy * 10.f + dx * 6.5f}, {px - dx * 10.f + dy * 6.5f, py - dy * 10.f - dx * 6.5f}}, c.Dim(a));
		canvas.Text(left + 40.f, y - 1.f, 25.f, text, kPaper.Dim(a), Align::Left, Face::Bold);
		wordsTop = y - 6.f;
		y -= box + 6.f;
	}
}

/** The keys of the arts deal while she stands with somebody on the road. Whoever sells has a page of his own. */
void Screens::Barter(const Game& g)
{
	const std::vector<Bargain> all = g.Offers();
	if (all.empty() || g.StallHere().Open()) { return; }
	const float row = 50.f * canvas.textScale, pw = 640.f, h = 84.f * canvas.textScale + row * static_cast<float>(all.size()) + 14.f, x = CardLeft(g), y = 880.f - h;
	canvas.Box(x, y, pw, h, kNight.Dim(0.86f)); canvas.Box(x, y, pw, 3.f, kBronze);
	canvas.Text(x + 26.f, y + 18.f, 30.f, g.PasserName(g.barter), kPaper, Align::Left, Face::Title);
	canvas.Text(x + pw - 26.f, y + 24.f, 23.f, std::to_string(g.prog.wardrobe.silver) + " silver", kBronze, Align::Right, Face::Bold);
	float ty = y + 72.f * canvas.textScale;
	for (size_t i = 0; i < all.size() && i < 4; ++i)
	{
		const Bargain& o = all[i];
		static const char* pads[] = {"up", "right", "down", "left"};
		const std::string key = in->gamepad ? pads[i] : KeyLabel(prefs->key[static_cast<int>(Bind::Art1) + static_cast<int>(i)]);
		const float kw = std::max(44.f, canvas.Measure(key, 22.f, Face::Bold) + 22.f), kh = 36.f * canvas.textScale;
		canvas.Box(x + 26.f, ty, kw, kh, o.can ? kPaper : kFaint.Dim(0.6f)); canvas.Text(x + 26.f + kw * 0.5f, ty + 5.f, 22.f, key, kNight, Align::Centre, Face::Bold);
		canvas.Text(x + 44.f + kw, ty + 3.f, 25.f, o.text, o.can ? kPaper : kFaint);
		if (o.price > 0) { canvas.Text(x + pw - 26.f, ty + 3.f, 25.f, std::to_string(o.price), o.can ? kBronze : kFaint, Align::Right, Face::Bold); }
		ty += row;
	}
}
} // namespace ab
