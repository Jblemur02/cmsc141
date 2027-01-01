#include "ab/Screens.h"
#include "ab/ArmSheet.h"
#include "ab/Side.h"
#include "ScreenInk.h"
#include <cstdio>

namespace ab
{
namespace
{
std::string Num(int n) { return std::to_string(n); }
std::string Clock(float s) { char b[32]; const int t = std::max(0, static_cast<int>(std::ceil(s))); std::snprintf(b, sizeof(b), "%d:%02d", t / 60, t % 60); return b; }
} // namespace

/** The rules do not know the keys. They write "{dodge}" and mean the one the player has chosen for it. */
std::string Screens::Keyed(std::string s) const
{
	for (size_t from = s.find('{'); from != std::string::npos; from = s.find('{', from + 1))
	{
		const size_t to = s.find('}', from);
		if (to == std::string::npos) { break; }
		for (int i = 0; i < kBinds; ++i) { if (s.compare(from + 1, to - from - 1, GetBind(static_cast<Bind>(i)).id) == 0) { s.replace(from, to - from + 1, KeyOf(static_cast<Bind>(i))); break; } }
	}
	return s;
}

void Screens::Take(Game& g)
{
	for (Note& n : g.notes)
	{
		if (n.kind == NoteKind::Hint) { n.b = Keyed(n.b); }
		switch (n.kind)
		{
		case NoteKind::Title: case NoteKind::Ending: cards.push_back({n.a, n.b, 0.f, true}); if (cards.size() > 4) { cards.erase(cards.begin()); } Sound(n.kind == NoteKind::Ending ? "toll" : "note"); break;
		case NoteKind::Talk: talk = {n.a, n.b, 0.f, false}; Sound("talk"); break;
		case NoteKind::Quest: toasts.push_back({n.a, n.b, 0.f, kBronze}); Sound("quest"); break;
		case NoteKind::QuestDone: toasts.push_back({n.a + " complete", n.b, 0.f, kTeal}); Sound("quest"); break;
		case NoteKind::Reward: toasts.push_back({n.a, n.b, 0.f, kTeal}); Sound(n.a.rfind("Level", 0) == 0 ? "level" : "note"); break;
		case NoteKind::Denied: toasts.push_back({n.a, n.b, 0.f, kRed}); Sound("ui_back"); break;
		default: toasts.push_back({n.a, n.b, 0.f, kDim}); Sound("note"); break;
		}
		if (toasts.size() > 5) { toasts.erase(toasts.begin()); }
	}
	g.notes.clear();
}

void Screens::Feed(float dt, Game& g)
{
	for (size_t i = 0; i < toasts.size();) { toasts[i].t += dt; if (toasts[i].t > 6.f) { toasts.erase(toasts.begin() + static_cast<ptrdiff_t>(i)); } else { ++i; } }
	float y = 190.f;
	for (const Toast& t : toasts)
	{
		const float a = Clamp01(t.t * 5.f) * Clamp01((6.f - t.t) * 2.f), tw = 480.f, x = w - 60.f - tw + (1.f - Clamp01(t.t * 5.f)) * 40.f;
		const float th = t.b.empty() ? 0.f : 22.f * canvas.textScale * 1.32f * static_cast<float>(canvas.Wrap(t.b, tw - 40.f, 22.f).size());
		canvas.Box(x, y, tw, 52.f * canvas.textScale + th, kNight.Dim((Menu() ? 0.97f : 0.78f) * a)); canvas.Box(x, y, 4.f, 52.f * canvas.textScale + th, t.c.Dim(a));
		canvas.Text(x + 22.f, y + 11.f, 25.f, t.a, kPaper.Dim(a), Align::Left, Face::Bold);
		if (!t.b.empty()) { canvas.Para(x + 22.f, y + 11.f + 32.f * canvas.textScale, tw - 40.f, 22.f, t.b, kDim.Dim(a)); }
		y += 62.f * canvas.textScale + th;
	}
	if (Menu() || g.wheel != 0) { return; }          // titles and talk wait until the wheel is closed
	if (!cards.empty())
	{
		Card& c = cards.front();
		c.t += dt;
		const float len = cards.size() > 1 ? 3.0f : 4.6f, a = Clamp01(c.t * 2.5f) * Clamp01((len - c.t) * 2.f);
		if (Nameplate(g, c, a)) { if (c.t > len) { cards.erase(cards.begin()); } }
		else
		{
			if (!c.a.empty()) { canvas.Text(w * 0.5f, 236.f, 64.f, c.a, kPaper.Dim(a), Align::Centre, Face::Title, true); }
			const float tw = canvas.Measure(c.a, 64.f, Face::Title) * 0.5f;
			if (!c.a.empty()) { canvas.Box(w * 0.5f - tw * a, 322.f, tw * 2.f * a, 2.f, kBronze.Dim(a)); }
			canvas.Para(w * 0.5f - 520.f, c.a.empty() ? 300.f : 336.f, 1040.f, c.a.empty() ? 34.f : 27.f, c.b, (c.a.empty() ? kPaper : kDim).Dim(a), Face::Body, Align::Centre, true);
			if (c.t > len) { cards.erase(cards.begin()); }
		}
	}
	if (!talk.b.empty())
	{
		talk.t += dt;
		const float len = 2.6f + 0.055f * static_cast<float>(talk.b.size()), a = Clamp01(talk.t * 5.f) * Clamp01((len - talk.t) * 3.f);
		// Above the captions and beside the card of a merchant.
		const float edge = CardLeft(g), pw = std::min(1000.f, edge - 80.f), mid = std::min(w * 0.5f, edge - 20.f - pw * 0.5f);
		const float lines = static_cast<float>(canvas.Wrap(talk.b, pw - 80.f, 28.f).size()), h = lines * 28.f * canvas.textScale * 1.32f + (talk.a.empty() ? 36.f : 74.f), y0 = std::min(850.f, wordsTop - 12.f) - h;
		canvas.Box(mid - pw * 0.5f, y0, pw, h, kNight.Dim(0.74f * a));
		if (!talk.a.empty()) { canvas.Text(mid, y0 + 14.f, 24.f, talk.a, kBronze.Dim(a), Align::Centre, Face::Bold); }
		canvas.Para(mid - pw * 0.5f + 40.f, y0 + (talk.a.empty() ? 18.f : 50.f), pw - 80.f, 28.f, talk.b, kPaper.Dim(a), Face::Body, Align::Centre);
		if (talk.t > len) { talk = {}; }
	}
}

void Screens::Compass(const Game& g)
{
	const float cx = w * 0.5f, half = 330.f, y = 46.f;
	canvas.Fade(cx - half, y - 16.f, half, 44.f, kNight.Dim(0.f), kNight.Dim(0.55f), true); canvas.Fade(cx, y - 16.f, half, 44.f, kNight.Dim(0.55f), kNight.Dim(0.f), true);
	const auto place = [&](float yaw, float& x) { const float d = Wrap180(yaw - g.lens.yaw); x = cx + d / 80.f * half; return std::fabs(d) < 78.f; };
	static const char* names[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
	float x = 0.f;
	for (int i = 0; i < 24; ++i)
	{
		if (!place(static_cast<float>(i) * 15.f, x)) { continue; }
		const float a = Clamp01((half - std::fabs(x - cx)) / 80.f);
		if (i % 3 == 0) { canvas.Text(x, y - 13.f, i % 6 == 0 ? 25.f : 20.f, names[i / 3], (i % 6 == 0 ? kPaper : kDim).Dim(a), Align::Centre, Face::Bold); }
		else { canvas.Box(x - 1.f, y - 3.f, 2.f, 8.f, kDim.Dim(0.7f * a)); }
	}
	const Vec3 me = g.stride.pos;
	const auto mark = [&](const Vec3& p, const Ink& c, int sides, bool distant)
	{
		float mx = 0.f;
		if (!place(DirYaw(p - me), mx)) { if (!distant) { return; } mx = Clamp(mx, cx - half + 10.f, cx + half - 10.f); }
		canvas.Disc(mx, y + 22.f, 7.f, c, sides);
		if (distant) { canvas.Text(mx, y + 32.f, 19.f, Num(static_cast<int>(Dist2D(p, me) / 100.f)) + " m", kPaper, Align::Centre, Face::Bold, true); }
	};
	for (const Thing& t : g.world->things) { if (t.kind == ThingKind::Shrine && Dist2D(t.pos, me) < 30000.f && g.prog.shrines.count(t.id)) { mark(t.pos, kTeal, 4, false); } }
	for (const Pin& p : g.prog.pins) { if (Dist2D(p.pos, me) < 60000.f) { mark(p.pos, kSky, 3, false); } }
	for (const Hearsay& s : g.hearsay) { if (Dist2D(s.pos, me) > 1500.f) { mark(s.pos, kDim.Dim(Clamp01(s.left * 0.1f)), 5, true); } }
	if (g.steed.Out() && !g.Riding()) { mark(g.steed.marked ? g.steed.goal : g.steed.pos, kPaper, 0, g.steed.marked); }
	if (g.scout.exitT > 0.f) { mark(g.scout.base, kTeal, 3, true); }
	for (const Fighter& f : g.duel.foes) { if (f.tagged > 0.f && f.Alive()) { mark(f.pos, kRed, 3, true); } }
	Vec3 post;
	if (g.PostAt(post)) { mark(post, kPaper, 0, true); }
	if (!g.prog.tracked.empty()) { int n = 0; for (const Vec3& p : g.quests.Markers(g.prog.tracked)) { if (n++ < 3) { mark(p, kBronze, 4, n == 1); } } }
}

namespace
{
constexpr Ink kElement[kElements] = {{0.62f, 0.86f, 1.f, 1.f}, {0.98f, 0.50f, 0.20f, 1.f}, {0.72f, 0.90f, 0.96f, 1.f}, {0.62f, 0.86f, 0.74f, 1.f}, {0.30f, 0.60f, 0.86f, 1.f}, {0.72f, 0.64f, 0.52f, 1.f}, {0.52f, 0.78f, 0.38f, 1.f}, {0.98f, 0.88f, 0.60f, 1.f}};
} // namespace

const Ink& Screens::Tone(int element) { return kElement[std::clamp(element, 0, kElements - 1)]; }

/** Each element reads by its shape before its colour. */
void Screens::Emblem(int e, float x, float y, float r, const Ink& c)
{
	const float t = std::max(2.f, r * 0.13f);
	switch (static_cast<Element>(e))
	{
	case Element::Lightning:
		canvas.Poly({{x + r * 0.30f, y - r}, {x + r * 0.05f, y - r * 0.08f}, {x - r * 0.52f, y + r * 0.14f}}, c); canvas.Poly({{x - r * 0.30f, y + r}, {x - r * 0.05f, y + r * 0.08f}, {x + r * 0.52f, y - r * 0.14f}}, c);
		break;
	case Element::Fire:
		canvas.Poly({{x + r * 0.10f, y - r}, {x + r * 0.62f, y + r * 0.10f}, {x + r * 0.50f, y + r * 0.66f}, {x, y + r * 0.95f}, {x - r * 0.50f, y + r * 0.66f}, {x - r * 0.62f, y + r * 0.14f}}, c); canvas.Disc(x, y + r * 0.46f, r * 0.26f, kNight.Dim(c.a), 4);
		break;
	case Element::Frost:
		for (int i = 0; i < 6; ++i)
		{
			const float a = static_cast<float>(i) * 60.f * kDeg, s = std::sin(a), k = -std::cos(a);
			canvas.Line(x, y, x + s * r, y + k * r, t, c);
			for (const float o : {-1.f, 1.f}) { const float b = a + o * 45.f * kDeg; canvas.Line(x + s * r * 0.55f, y + k * r * 0.55f, x + s * r * 0.55f + std::sin(b) * r * 0.32f, y + k * r * 0.55f - std::cos(b) * r * 0.32f, t * 0.8f, c); }
		}
		break;
	case Element::Wind: canvas.Ring(x + r * 0.10f, y - r * 0.38f, r * 0.42f, t, c, -90.f, 250.f); canvas.Line(x - r, y + r * 0.04f, x + r * 0.10f, y + r * 0.04f, t, c); canvas.Ring(x + r * 0.34f, y + r * 0.62f, r * 0.30f, t, c, 0.f, 230.f); canvas.Line(x - r * 0.8f, y + r * 0.32f, x + r * 0.34f, y + r * 0.32f, t, c); break;
	case Element::Water: for (int i = -1; i < 2; ++i) { const float v = y + r * 0.52f * static_cast<float>(i); canvas.Ring(x - r * 0.44f, v - r * 0.2f, r * 0.44f, t, c, 110.f, 140.f, 8); canvas.Ring(x + r * 0.44f, v + r * 0.2f, r * 0.44f, t, c, -70.f, 140.f, 8); } break;
	case Element::Stone: canvas.Poly({{x - r * 0.34f, y - r * 0.80f}, {x + r * 0.46f, y - r * 0.66f}, {x + r * 0.86f, y + r * 0.12f}, {x + r * 0.52f, y + r * 0.76f}, {x - r * 0.62f, y + r * 0.76f}, {x - r * 0.88f, y - r * 0.02f}}, c); break;
	case Element::Wood: canvas.Poly({{x, y - r}, {x + r * 0.55f, y - r * 0.2f}, {x + r * 0.40f, y + r * 0.42f}, {x, y + r * 0.68f}, {x - r * 0.40f, y + r * 0.42f}, {x - r * 0.55f, y - r * 0.2f}}, c); canvas.Line(x, y - r * 0.5f, x, y + r, t, kNight.Dim(c.a)); break;
	default: canvas.Disc(x, y, r * 0.42f, c); for (int i = 0; i < 8; ++i) { const float a = static_cast<float>(i) * 45.f * kDeg; canvas.Line(x + std::sin(a) * r * 0.62f, y - std::cos(a) * r * 0.62f, x + std::sin(a) * r, y - std::cos(a) * r, t, c); } break;
	}
}
/** A horse's head in profile. */
void Screens::Horse(float x, float y, float r, const Ink& c)
{
	canvas.Poly({{x - r * 0.10f, y - r * 0.92f}, {x + r * 0.22f, y - r * 0.62f}, {x + r * 0.94f, y + r * 0.10f}, {x + r * 0.84f, y + r * 0.38f}, {x + r * 0.56f, y + r * 0.42f}, {x - r * 0.06f, y + r * 0.02f}}, c);
	canvas.Poly({{x - r * 0.10f, y - r * 0.80f}, {x + r * 0.26f, y + r * 0.06f}, {x + r * 0.20f, y + r * 0.92f}, {x - r * 0.88f, y + r * 0.92f}, {x - r * 0.72f, y + r * 0.10f}, {x - r * 0.44f, y - r * 0.52f}}, c);
	canvas.Disc(x + r * 0.22f, y - r * 0.24f, std::max(r * 0.07f, 1.5f), kNight.Dim(c.a));
}

/** Six silhouettes that can be told apart at 30 pixels: ears, horns and the line of the nose do the work. */
void Screens::Beast(Mount m, float x, float y, float r, const Ink& c)
{
	const auto P = [&](float a, float b) { return Vec2{x + a * r, y + b * r}; };
	const auto Bone = [&](std::initializer_list<Vec2> p, float t) { const Vec2* was = nullptr; for (const Vec2& q : p) { const Vec2 now = P(q.x, q.y); if (was) { canvas.Line(P(was->x, was->y).x, P(was->x, was->y).y, now.x, now.y, std::max(t * r, 1.5f), c); } was = &q; } };
	const float eye = std::max(r * 0.07f, 1.5f);
	const Ink dark = kNight.Dim(c.a);
	switch (m)
	{
	case Mount::Bracken:
		canvas.Poly({P(-0.10f, -0.20f), P(0.24f, -0.12f), P(0.86f, 0.32f), P(0.82f, 0.50f), P(0.52f, 0.52f), P(-0.02f, 0.30f)}, c);
		canvas.Poly({P(-0.14f, -0.14f), P(0.20f, 0.30f), P(0.10f, 1.00f), P(-0.66f, 1.00f), P(-0.40f, 0.20f)}, c);
		canvas.Poly({P(-0.12f, -0.12f), P(-0.62f, -0.10f), P(-0.36f, 0.08f)}, c);
		Bone({{0.02f, -0.18f}, {-0.16f, -0.56f}, {-0.02f, -1.02f}}, 0.09f); Bone({{0.10f, -0.18f}, {0.22f, -0.56f}, {0.62f, -0.90f}}, 0.09f);
		Bone({{-0.14f, -0.52f}, {-0.46f, -0.86f}}, 0.07f); Bone({{0.20f, -0.52f}, {0.56f, -0.50f}}, 0.07f); Bone({{0.06f, -0.34f}, {0.40f, -0.26f}}, 0.06f);
		canvas.Disc(x + r * 0.20f, y + r * 0.08f, eye, dark);
		break;
	case Mount::Rill:
		canvas.Poly({P(-0.34f, -0.36f), P(0.16f, -0.38f), P(0.34f, -0.08f), P(0.24f, 0.44f), P(-0.40f, 0.34f)}, c);
		canvas.Poly({P(0.10f, -0.22f), P(0.34f, -0.10f), P(1.00f, 0.10f), P(0.96f, 0.28f), P(0.30f, 0.46f)}, c);
		canvas.Poly({P(-0.32f, -0.30f), P(-0.22f, -0.98f), P(0.08f, -0.36f)}, c); canvas.Poly({P(-0.02f, -0.36f), P(0.14f, -0.86f), P(0.22f, -0.30f)}, c.Dim(0.75f));
		canvas.Poly({P(-0.36f, -0.28f), P(0.16f, 0.40f), P(0.04f, 1.00f), P(-0.92f, 0.94f), P(-0.62f, 0.20f)}, c);
		canvas.Poly({P(-0.60f, 0.20f), P(-1.00f, 0.44f), P(-0.60f, 0.62f)}, c); canvas.Line(P(0.46f, 0.30f).x, P(0.46f, 0.30f).y, P(0.94f, 0.22f).x, P(0.94f, 0.22f).y, std::max(r * 0.05f, 1.2f), dark);
		canvas.Disc(x + r * 0.24f, y - r * 0.06f, eye, dark);
		break;
	case Mount::Flint:
		Horse(x + r * 0.06f, y + r * 0.08f, r * 0.94f, c);
		// The mane is cropped and stands.
		for (int i = 0; i < 6; ++i) { const float t = static_cast<float>(i) / 5.f, a = -0.02f - 0.66f * t, b = -0.84f + 0.98f * t; canvas.Poly({P(a - 0.02f, b + 0.10f), P(a - 0.20f + 0.06f * t, b - 0.18f + 0.04f * t), P(a + 0.10f, b - 0.04f)}, c); }
		canvas.Line(P(-0.70f, 0.56f).x, P(-0.70f, 0.56f).y, P(0.24f, 0.70f).x, P(0.24f, 0.70f).y, std::max(r * 0.10f, 2.f), dark);
		break;
	case Mount::Slate:
		canvas.Poly({P(-0.10f, -0.52f), P(0.34f, -0.36f), P(0.88f, 0.34f), P(0.80f, 0.60f), P(0.48f, 0.62f), P(-0.06f, 0.24f)}, c);
		canvas.Poly({P(-0.20f, -0.40f), P(0.10f, 0.10f), P(0.14f, 1.00f), P(-0.98f, 1.00f), P(-0.80f, 0.10f)}, c);
		canvas.Disc(x - r * 0.18f, y + r * 0.02f, r * 0.50f, dark); canvas.Ring(x - r * 0.18f, y + r * 0.02f, r * 0.44f, r * 0.22f, c, -10.f, 330.f); canvas.Ring(x - r * 0.10f, y + r * 0.10f, r * 0.16f, r * 0.12f, c, 60.f, 250.f, 8);
		canvas.Disc(x + r * 0.44f, y - r * 0.02f, eye, dark);
		break;
	case Mount::Veil:
		canvas.Poly({P(-0.36f, -0.30f), P(0.24f, -0.34f), P(0.54f, -0.04f), P(0.50f, 0.36f), P(0.02f, 0.52f), P(-0.40f, 0.30f)}, c);
		canvas.Poly({P(0.36f, -0.10f), P(0.74f, 0.08f), P(0.72f, 0.32f), P(0.40f, 0.42f)}, c);
		canvas.Poly({P(-0.38f, -0.22f), P(-0.30f, -0.80f), P(0.02f, -0.30f)}, c); canvas.Poly({P(0.00f, -0.30f), P(0.20f, -0.72f), P(0.26f, -0.26f)}, c.Dim(0.75f));
		Bone({{-0.30f, -0.78f}, {-0.36f, -1.10f}}, 0.07f); Bone({{0.20f, -0.70f}, {0.24f, -1.00f}}, 0.06f);
		canvas.Poly({P(-0.34f, 0.10f), P(0.10f, 0.40f), P(-0.06f, 1.02f), P(-0.40f, 0.70f)}, c); canvas.Poly({P(-0.38f, -0.10f), P(-0.20f, 0.60f), P(-0.96f, 0.98f), P(-0.74f, 0.30f)}, c);
		canvas.Disc(x + r * 0.30f, y + r * 0.02f, eye * 1.2f, dark);
		break;
	default: Horse(x, y, r, c); break;
	}
}

/** The breath left for a gallop, beside the rider. It hides while there is plenty. */
void Screens::Wind(const Game& g, float dt)
{
	const bool show = g.Riding() && HabitOf(g.steed.who).tire > 0.f && (g.footing.wind < 0.72f || g.footing.spent);
	windT = Approach(windT, show ? 1.f : 0.f, dt * 3.f);
	float sx = 0.f, sy = 0.f;
	if (windT <= 0.f || !Project(g, g.stride.pos + Vec3(0.f, 0.f, 150.f), sx, sy)) { return; }
	const Ink c = g.footing.spent ? kRed : g.footing.wind < 0.3f ? kBronze : kPaper;
	canvas.Ring(sx + 128.f, sy, 22.f, 7.f, kNight.Dim(0.7f * windT)); canvas.Ring(sx + 128.f, sy, 22.f, 5.f, c.Dim(windT), 0.f, 360.f * Clamp01(g.footing.wind));
	Beast(g.steed.who, sx + 128.f, sy, 11.f, c.Dim(windT));
	if (g.footing.spent) { canvas.Text(sx + 128.f, sy + 30.f, 18.f, "Winded", kDim.Dim(windT), Align::Centre, Face::Bold, true); }
}

/** Eight sectors, the same for elements and mounts. The world slows while it is open. */
void Screens::Dial(const Game& g)
{
	if (g.wheel == 0) { return; }
	const float x = w * 0.5f, y = 520.f, r = 236.f;
	const bool el = g.wheel == 1;
	canvas.Box(0.f, 0.f, w, 1080.f, kNight.Dim(0.42f));
	canvas.Disc(x, y, r + 78.f, kNight.Dim(0.66f));
	canvas.Ring(x, y, r + 78.f, 3.f, kBronze.Dim(0.7f)); canvas.Ring(x, y, 104.f, 2.f, kBronze.Dim(0.45f));
	std::string name, line, hint;
	const int count = Game::kSectors, now = el ? static_cast<int>(g.prog.element) : static_cast<int>(g.prog.mount), show = g.wheelPick >= 0 ? g.wheelPick : now;
	for (int i = 0; i < count; ++i)
	{
		const float a = 360.f * static_cast<float>(i) / static_cast<float>(count), sx = x + std::sin(a * kDeg) * (r - 24.f), sy = y - std::cos(a * kDeg) * (r - 24.f);
		const bool dismiss = !el && i == Game::kDismiss, any = el || dismiss || i < kMounts;
		if (!any) { continue; }
		const bool has = dismiss ? g.steed.Out() : el ? g.prog.Has(static_cast<Element>(i)) : g.prog.Has(static_cast<Mount>(i)), on = i == g.wheelPick;
		const Ink c = el ? kElement[i] : dismiss ? kRed : kPaper;
		if (on) { canvas.Ring(x, y, r - 10.f, 128.f, c.Dim(has ? 0.22f : 0.10f), a - 21.f, 42.f, 12); }
		if (i == now) { canvas.Ring(x, y, r + 64.f, 9.f, c.Dim(0.9f), a - 19.f, 38.f, 12); }
		const float s = on ? 40.f : 32.f;
		if (el) { Emblem(i, sx, sy - 10.f, s, has ? c : kFaint.Dim(0.6f)); }
		else if (dismiss) { canvas.Line(sx - s * 0.6f, sy - 10.f - s * 0.6f, sx + s * 0.6f, sy - 10.f + s * 0.6f, 6.f, has ? c : kFaint); canvas.Line(sx - s * 0.6f, sy - 10.f + s * 0.6f, sx + s * 0.6f, sy - 10.f - s * 0.6f, 6.f, has ? c : kFaint); }
		else { Beast(static_cast<Mount>(i), sx, sy - 10.f, s, has ? c : kFaint.Dim(0.6f)); }
		const float cool = el ? g.duel.hero.elementCool[i] : 0.f;
		const std::string under = cool > 0.05f ? Num(static_cast<int>(std::ceil(cool))) + " s" : std::string(el ? GetElement(static_cast<Element>(i)).name : dismiss ? "Dismiss" : GetMount(static_cast<Mount>(i)).name);
		canvas.Text(sx, sy + 32.f, 20.f, under, !has ? kFaint : cool > 0.05f ? kBronze : kPaper, Align::Centre, Face::Bold);
		if (i != show) { continue; }
		if (el) { const ElementDef& d = GetElement(static_cast<Element>(i)); name = d.cast; line = has ? d.text : ""; hint = has ? "" : d.where; if (has) { DialForm(g, i); } }
		else if (dismiss) { name = "Dismiss"; line = "Send your mount away."; }
		else { const MountDef& d = GetMount(static_cast<Mount>(i)); name = d.name; line = d.text; hint = d.where; }
	}
	canvas.Text(x, y - 30.f, 30.f, name, kPaper, Align::Centre, Face::Title);
	if (!el && !hint.empty())
	{
		// What it is good for, and how it is won or was won.
		const bool has = g.prog.Has(static_cast<Mount>(show));
		canvas.Text(x, y + 12.f, 19.f, !has ? "Not yet" : g.steed.Out() && g.steed.who == static_cast<Mount>(show) ? "With you" : "Mount", has ? kDim : kBronze, Align::Centre, Face::Bold);
		canvas.Box(x - 460.f, 850.f, 920.f, 84.f * canvas.textScale, kNight.Dim(0.72f));
		canvas.Text(x, 860.f, 24.f, line, kPaper, Align::Centre);
		canvas.Text(x, 860.f + 36.f * canvas.textScale, 21.f, hint, has ? kDim : kBronze, Align::Centre, Face::Bold);
		return;
	}
	canvas.Text(x, y + 12.f, 19.f, !hint.empty() ? "Not yet" : el ? "Element" : "Mount", kDim, Align::Centre, Face::Bold);
	if (!line.empty() || !hint.empty()) { const float half = std::max(440.f, canvas.Measure(hint.empty() ? line : hint, 24.f) * 0.5f + 26.f); canvas.Box(x - half, 858.f, half * 2.f, 52.f * canvas.textScale, kNight.Dim(0.72f)); canvas.Text(x, 870.f, 24.f, hint.empty() ? line : hint, hint.empty() ? kPaper : kBronze, Align::Centre); }
}

/** Who is looking, and what a quiet hand can do about it. */
void Screens::Sneak(const Game& g)
{
	const float x = w * 0.5f, y = 540.f, r = 176.f;
	for (const Fighter& f : g.duel.foes)
	{
		if (!f.Alive() || f.IsBoss() || f.aware || f.doubt < 0.05f || Dist(f.pos, g.stride.pos) > 5000.f) { continue; }
		// An arc points at whoever wonders. It grows with the doubt and shuts when he is sure.
		const float a = Wrap180(DirYaw(f.pos - g.stride.pos) - g.lens.yaw), span = 34.f;
		const Ink c = f.doubt < 0.4f ? kPaper : f.doubt < 0.75f ? kBronze : kRed;
		canvas.Ring(x, y, r, 11.f, kNight.Dim(0.55f), a - span * 0.5f - 1.f, span + 2.f, 10);
		canvas.Ring(x, y, r, 7.f, c.Dim(0.9f), a - span * 0.5f * f.doubt, span * f.doubt, 10);
		float sx = 0.f, sy = 0.f;
		if (f.mind != Mind::Calm && Project(g, f.pos + Vec3(0.f, 0.f, f.height + 46.f), sx, sy)) { canvas.Text(sx, sy - 22.f, 38.f, f.mind == Mind::Curious ? "?" : "...", c, Align::Centre, Face::Title, true); }
	}
	if (g.mark.way != Way::None && talk.b.empty() && g.wheel == 0)
	{
		const std::string say = g.mark.twin ? "And the next" : g.mark.way == Way::Above ? "Drop on them" : g.mark.way == Way::Ledge ? "Pull them over" : !g.mark.fatal ? "Ambush. This one will survive it" : "Take down. Hold to spare";
		const float tw = canvas.Measure(say, 27.f, Face::Bold), kw = 58.f, bx = x - (tw + kw + 34.f) * 0.5f, by = 702.f;
		canvas.Box(bx - 16.f, by - 10.f, tw + kw + 66.f, 56.f, kNight.Dim(0.72f));
		canvas.Box(bx, by, kw, 36.f, kRed); canvas.Text(bx + kw * 0.5f, by + 4.f, 24.f, KeyOf(Bind::Takedown), kPaper, Align::Centre, Face::Bold);
		canvas.Text(bx + kw + 18.f, by + 1.f, 27.f, say, kPaper, Align::Left, Face::Bold);
	}
	if (g.stride.crouched)
	{
		const std::string say = g.covered ? "Hidden" : g.lit < 0.72f ? "In shadow" : g.lit > 0.95f ? "In the light" : "Crouching";
		canvas.Text(x, 1000.f, 22.f, say, g.covered || g.lit < 0.72f ? kTeal : g.lit > 0.95f ? kBronze : kDim, Align::Centre, Face::Bold, true);
		for (int i = 0; i < g.LureRoom(); ++i) { canvas.Disc(x - 22.f + 22.f * static_cast<float>(i), 1042.f, 5.f, i < g.lures ? kPaper : kFaint.Dim(0.5f)); }
	}
}

/** Calling, finding and mounting the horse. */
void Screens::Stirrup(const Game& g)
{
	const std::string key = in->gamepad ? "LB and X" : KeyOf(Bind::Mount), name = GetMount(g.steed.Out() ? g.steed.who : g.prog.mount).name;
	const auto Say = [&](const std::string& text, float y, float a) { const float tw = canvas.Measure(text, 24.f, Face::Bold), kw = canvas.Measure(key, 22.f, Face::Bold) + 24.f, x = w * 0.5f - (tw + kw + 16.f) * 0.5f; canvas.Box(x - 14.f, y - 8.f, tw + kw + 44.f, 46.f * canvas.textScale, kNight.Dim(0.70f * a)); canvas.Box(x, y - 1.f, kw, 32.f * canvas.textScale, kPaper.Dim(a)); canvas.Text(x + kw * 0.5f, y + 2.f, 22.f, key, kNight.Dim(a), Align::Centre, Face::Bold); canvas.Text(x + kw + 16.f, y + 1.f, 24.f, text, kPaper.Dim(a), Align::Left, Face::Bold); };
	const bool calm = g.phase == Phase::Play && !g.duel.boss.Active() && !g.trial.On() && talk.b.empty() && g.wheel == 0 && g.barter < 0;
	if (!g.prog.called && calm && !g.duel.InFight()) { Say("Call " + name, 985.f, 0.8f); return; }   // low, off his back: it stays until the first call
	if (g.Riding() && g.book.Has(Ability::StirrupCut) && g.stride.Pace() > 500.f && g.stride.grounded)
	{
		// The beat of the lead hoof: the bar closes on it and lights up while a cut would pass the rim of a shield.
		const float off = g.stride.OffBeat(), x = w * 0.5f, y = 1010.f, wide = 8.f + Clamp01(off / 0.25f) * 54.f;
		const Ink c = off < Game::kOnBeat ? kBronze : kDim.Dim(0.6f);
		canvas.Box(x - wide - 3.f, y - 9.f, 6.f, 18.f, c); canvas.Box(x + wide - 3.f, y - 9.f, 6.f, 18.f, c); canvas.Disc(x, y, off < Game::kOnBeat ? 6.f : 3.5f, c, 4);
	}
	if (g.Riding() || !g.steed.Out()) { return; }
	if (calm && g.stride.grounded && g.steed.Near(g.stride.pos)) { Say("Ride " + name, 706.f, 1.f); return; }
	float sx = 0.f, sy = 0.f;
	if (g.steed.marked && Project(g, g.steed.goal + Vec3(0.f, 0.f, 260.f), sx, sy) && sx > 0.f && sx < w && sy > 90.f && sy < 900.f) { Beast(g.steed.who, sx, sy, 17.f, kPaper); canvas.Text(sx, sy + 22.f, 20.f, Num(static_cast<int>(Dist(g.steed.goal, g.stride.pos) / 100.f)) + " m", kPaper, Align::Centre, Face::Bold, true); }
}

/** After a perfect dodge: the edges of the sight go cold while the others are slow, and a mark over him says that his next hit counts for more. The same mark over a foe: he stands open to a riposte. */
void Screens::Still(const Game& g)
{
	if (const float k = g.duel.LagLeft(); k > 0.f)
	{
		const float a = Smooth(0.f, 0.35f, k) * (prefs->On(Opt::SoftFlash) ? 0.16f : 0.34f);
		const Ink c = kSky.Dim(a), z = kSky.Dim(0.f);
		canvas.Fade(0.f, 0.f, w, 150.f, c, z); canvas.Fade(0.f, 930.f, w, 150.f, z, c); canvas.Fade(0.f, 0.f, 260.f, 1080.f, c, z, true); canvas.Fade(w - 260.f, 0.f, 260.f, 1080.f, z, c, true);
	}
	constexpr Ink bright{1.f, 0.80f, 0.34f, 1.f};
	const auto Mark = [&](const Vec3& at, float left)
	{
		float sx = 0.f, sy = 0.f;
		if (left <= 0.f || !Project(g, at, sx, sy)) { return; }
		canvas.Disc(sx, sy, 13.f, kNight.Dim(0.7f), 4); canvas.Disc(sx, sy, 8.f, bright, 4); canvas.Ring(sx, sy, 19.f, 3.f, bright, 0.f, 360.f * left);
	};
	Mark(g.stride.pos + Vec3(0.f, 0.f, 205.f), Clamp01(g.duel.hero.answer / std::max(Tune().answerTime, 0.01f)));
	if (const Fighter* f = g.duel.OpenFoe()) { Mark(f->pos + Vec3(0.f, 0.f, f->height + 34.f), Clamp01(f->opened / g.duel.OpenSpan(*f))); }
}

void Screens::Bars(const Game& g)
{
	const Hero& h = g.duel.hero;
	const float mh = h.MaxHp(g.book), mg = h.MaxGuard(g.book);
	const float x = 60.f, y = 958.f, hw = std::min(420.f * mh / 100.f, 640.f), gw = std::min(420.f * mg / 100.f, 640.f), hk = Clamp01(h.hp / mh);
	hurt = std::max(hurt - 0.012f, hk);
	canvas.Box(x - 3.f, y - 3.f, hw + 6.f, 22.f, kNight.Dim(0.75f)); canvas.Box(x, y, hw * hurt, 16.f, kPaper.Dim(0.35f)); canvas.Box(x, y, hw * hk, 16.f, hk < 0.3f ? kRed : Ink{0.72f, 0.24f, 0.18f, 1.f});
	canvas.Box(x - 3.f, y + 24.f, gw + 6.f, 14.f, kNight.Dim(0.75f)); canvas.Box(x, y + 27.f, gw * Clamp01(h.guard / mg), 8.f, h.act == Act::GuardBroken ? kRed : kBronze);
	for (int i = 0; i < std::max(h.heals, 0) && i < 9; ++i) { canvas.Disc(x + 10.f + 26.f * static_cast<float>(i), y + 60.f, 8.f, kGreen); }
	{
		// What has hold of her, or stands before her, in words. The bar under each word runs out with it.
		float sx = x + 26.f * static_cast<float>(std::clamp(h.heals, 0, 9)) + 14.f;
		const auto word = [&](const char* t, float left, float full, const Ink& c) { if (left <= 0.f) { return; } const float tw = canvas.Text(sx, y + 46.f, 20.f, t, c, Align::Left, Face::Bold, true); canvas.Box(sx, y + 46.f + 27.f * canvas.textScale, tw * Clamp01(left / full), 3.f, c); sx += tw + 20.f; };
		word("Burning", h.burn, 3.f, kRed); word("Chilled", h.chill, 2.6f, kSky); word("Tethered", h.snare, 2.4f, kBronze); word("Shielded", h.shield, 8.f, kTeal); word("Counter", h.answer, Tune().answerTime, {1.f, 0.80f, 0.34f, 1.f});
		if (const Fighter* f = g.duel.OpenFoe()) { word("Riposte", f->opened, g.duel.OpenSpan(*f), {1.f, 0.80f, 0.34f, 1.f}); }
	}
	// Echo charges: three cut diamonds that read by shape as well as colour.
	for (int i = 0; i < 3; ++i)
	{
		const float cx = x + 18.f + 44.f * static_cast<float>(i), cy = y - 32.f;
		canvas.Disc(cx, cy, 17.f, kNight.Dim(0.8f), 4);
		if (i < h.charges) { canvas.Disc(cx, cy, 13.f, kSky, 4); } else { canvas.Ring(cx, cy, 13.f, 2.f, kSky.Dim(0.5f), 0.f, 360.f, 4); }
	}
	const Weapon now = h.Current(), other = h.drawn ? h.slots[h.active] : h.slots[1 - h.active];
	canvas.Text(x + 152.f, y - 48.f, 27.f, GetWeapon(now).name, kPaper, Align::Left, Face::Bold, true);
	const float named = canvas.Measure(GetWeapon(now).name, 27.f, Face::Bold);
	DrawArm(canvas, now, x + 170.f + named, y - 48.f, 104.f, 30.f, kPaper.Dim(0.85f));
	if (const SignMemory& waits = g.duel.memory[static_cast<int>(now)]; waits.armed > 0.f)
	{
		// The signature is ready: a line under the name in the colour of the glow on the blade, as long as it still waits.
		const Hue& c = SheetOf(now).accent.glow;
		const float top = std::max({c.r, c.g, c.b, 0.1f});
		canvas.Box(x + 152.f, y - 15.f, named * Clamp01(waits.armed / std::max(waits.armedFor, 0.01f)), 5.f, {0.35f + 0.65f * c.r / top, 0.35f + 0.65f * c.g / top, 0.35f + 0.65f * c.b / top, 1.f});
	}
	if (other != Weapon::Count && other != now) { canvas.Text(x + 290.f + named, y - 44.f, 21.f, GetWeapon(other).name, kDim, Align::Left, Face::Body, true); }
	if (h.awake > 0.f)
	{
		const float k = Clamp01(h.awake / std::max(h.awakeMax, 0.1f));
		canvas.Text(x, y - 104.f, 30.f, GetWeapon(h.awakeWeapon).awakening, kSky, Align::Left, Face::Title, true); canvas.Box(x, y - 64.f, 300.f * k, 4.f, kSky);
	}
	else if (h.charges >= Tune().maxCharges) { canvas.Text(x, y - 92.f, 23.f, (in->gamepad ? "LB and LT to awaken" : KeyOf(Bind::Awaken) + " to awaken"), kSky.Dim(0.6f + 0.4f * std::sin(clock * 4.f)), Align::Left, Face::Bold, true); }

	// Spirit arts sit on the right, each with its own key.
	int shown = 0;
	for (int i = 0; i < 4; ++i) { shown += h.arts[i] >= 0 ? 1 : 0; }
	{
		// The equipped element, always at hand, left of whatever arts are set.
		const int e = static_cast<int>(g.prog.element);
		const float bx = w - 60.f - (shown > 0 ? 512.f : 100.f) + 12.f, by = 946.f, cool = h.elementCool[e], k = Clamp01(cool / std::max(g.duel.ElementCooldown(g.prog.element), 0.1f));
		canvas.Box(bx, by, 88.f, 72.f, kNight.Dim(0.7f)); canvas.Frame(bx, by, 88.f, 72.f, 2.f, kElement[e].Dim(cool > 0.f ? 0.35f : 0.95f));
		Emblem(e, bx + 44.f, by + 36.f, 25.f, cool > 0.f ? kElement[e].Dim(0.35f) : kElement[e]);
		if (cool > 0.f) { canvas.Box(bx + 2.f, by + 70.f - 68.f * k, 84.f, 68.f * k, kElement[e].Dim(0.16f)); canvas.Text(bx + 44.f, by + 20.f, 28.f, Num(static_cast<int>(std::ceil(cool))), kPaper, Align::Centre, Face::Bold, true); }
		if (h.infuse > 0.f) { const Ink c = kElement[static_cast<int>(h.infused)]; canvas.Box(bx, by - 10.f, 88.f, 5.f, kNight.Dim(0.7f)); canvas.Box(bx, by - 10.f, 88.f * Clamp01(h.infuse / g.duel.InfuseTime()), 5.f, c); if (g.duel.knack.second != Element::Count) { canvas.Box(bx, by - 17.f, 88.f, 4.f, kElement[static_cast<int>(g.duel.knack.second)]); } }
		// A second, smaller shape once the second form is awake.
		if (h.elementOther[e]) { canvas.Disc(bx + 76.f, by + 12.f, 8.f, kNight.Dim(0.9f), 4); canvas.Disc(bx + 76.f, by + 12.f, 5.5f, cool > 0.f ? kElement[e].Dim(0.4f) : kElement[e], 4); }
		if (prefs->On(Opt::HoldPrompts)) { canvas.Text(bx + 44.f, by + 76.f, 18.f, in->gamepad ? "LB and RT" : KeyOf(Bind::Element), kDim, Align::Centre, Face::Bold, true); }
	}
	for (int i = 0; i < 4 && shown > 0; ++i)
	{
		const float bx = w - 60.f - 100.f * static_cast<float>(4 - i) + 12.f, by = 946.f;
		canvas.Box(bx, by, 88.f, 72.f, kNight.Dim(0.7f)); canvas.Frame(bx, by, 88.f, 72.f, 2.f, kSchool[4].Dim(h.arts[i] >= 0 ? 0.9f : 0.3f));
		if (h.arts[i] < 0) { continue; }
		const float cool = h.artCool[h.arts[i]], all = GetArt(h.arts[i]).cooldown / g.book.Mul(Stat::ArtCooldown);
		const std::string& name = g.graph.At(g.graph.NodeOf(GetArt(h.arts[i]).ability)).name;
		const std::vector<std::string> l = canvas.Wrap(name, 82.f, 18.f, Face::Bold);
		for (size_t k = 0; k < l.size() && k < 2; ++k) { canvas.Text(bx + 44.f, by + (l.size() > 1 ? 10.f : 22.f) + 24.f * static_cast<float>(k), 18.f, l[k], cool > 0.f ? kFaint : kPaper, Align::Centre, Face::Bold); }
		if (cool > 0.f) { const float k = Clamp01(cool / std::max(all, 0.1f)); canvas.Box(bx + 2.f, by + 70.f - 68.f * k, 84.f, 68.f * k, kSchool[4].Dim(0.35f)); }
		if (prefs->On(Opt::HoldPrompts)) { canvas.Text(bx + 44.f, by + 76.f, 18.f, in->gamepad ? (i == 0 ? "up" : i == 1 ? "right" : i == 2 ? "down" : "left") : KeyLabel(prefs->key[static_cast<int>(Bind::Art1) + i]), kDim, Align::Centre, Face::Bold, true); }
	}
}

void Screens::Hud(float dt, Game& g)
{
	if (g.phase == Phase::Title) { return; }
	if (g.phase == Phase::Intro)
	{
		const float bar = 92.f * Clamp01((6.6f - g.phaseT) * 2.f);
		canvas.Box(0.f, 0.f, w, bar, {0.f, 0.f, 0.f, 1.f}); canvas.Box(0.f, 1080.f - bar, w, bar, {0.f, 0.f, 0.f, 1.f});
		canvas.Box(0.f, 0.f, w, 1080.f, {0.f, 0.f, 0.f, Clamp01(1.f - g.phaseT * 1.1f)});
		canvas.Text(w - 60.f, 1036.f, 21.f, KeyOf(Bind::Jump) + " to begin", kDim, Align::Right);
		Feed(dt, g);
		return;
	}
	const Hero& h = g.duel.hero;
	const float hk = Clamp01(h.hp / h.MaxHp(g.book));
	if (hk < lastHp - 0.001f) { hurtT = 0.5f; }
	lastHp = hk; hurtT = std::max(0.f, hurtT - dt);
	const float edge = std::max(hurtT * 0.9f, hk < 0.3f && g.phase == Phase::Play ? 0.22f + 0.08f * std::sin(clock * 5.f) : 0.f);
	if (edge > 0.f) { const Ink c = kRed.Dim(edge), z = kRed.Dim(0.f); canvas.Fade(0.f, 0.f, w, 170.f, c, z); canvas.Fade(0.f, 910.f, w, 170.f, z, c); canvas.Fade(0.f, 0.f, 200.f, 1080.f, c, z, true); canvas.Fade(w - 200.f, 0.f, 200.f, 1080.f, z, c, true); }

	Still(g);
	Compass(g);
	Bars(g);
	Pouch(g);

	// What to do next. On a narrow screen it stays clear of the distances under the compass.
	if (!g.prog.tracked.empty() && !g.duel.boss.Active())
	{
		const QuestDef* d = g.quests.Def(g.prog.tracked);
		if (d) { canvas.Text(60.f, 40.f, 25.f, d->name, kBronze, Align::Left, Face::Bold, true); canvas.Para(60.f, 74.f, std::min(470.f, w * 0.5f - 435.f), 23.f, g.quests.Line(d->id), kPaper, Face::Body, Align::Left, true); }
	}
	float ty = 130.f;
	const auto timer = [&](const std::string& a, float left) { canvas.Text(w * 0.5f, ty, 40.f, Clock(left), left < 10.f ? kRed : kPaper, Align::Centre, Face::Title, true); canvas.Text(w * 0.5f, ty + 48.f, 22.f, a, kDim, Align::Centre, Face::Body, true); ty += 84.f; };
	Powers(g, ty);
	if (g.trial.On() && !g.trial.field) { if (g.trial.limit > 0.f) { timer(g.TrialLine(), g.trial.limit - g.trial.t); } }
	if (!g.quests.timed.empty()) { const QuestDef* d = g.quests.Def(g.quests.timed); timer(d ? d->name : "", g.quests.limit - g.quests.clock); }
	if ((World::RegionAt(g.stride.pos) == Region::DrownedHarbor || (g.stride.pos.y > kFarShore && World::TideShare(g.stride.pos.x, g.stride.pos.y) > 0.5f)) && !g.duel.boss.Active()) { canvas.Text(w * 0.5f, ty, 23.f, (g.tideHigh ? "High water. Turns in " : "Low water. Turns in ") + Clock(g.tideLeft), g.tideHigh ? kSky : kDim, Align::Centre, Face::Bold, true); }

	if (const Outpost* o = g.CampHere())
	{
		// The place knows, or it does not. Nobody unseen is counted here.
		const Post* p = g.PostOf(*o);
		const bool rings = p && p->toll > 0.f && !p->cut, near_ = p && p->out;
		const char* state = !near_ ? "Occupied" : rings ? "Someone is at the bell" : p->relief > 0.f ? "Relief on the road" : p->aware > 0 ? "Alarmed" : p->rang ? "Searching" : p->cut ? "Occupied. The bell is dumb" : "Occupied";
		canvas.Text(w * 0.5f, ty, 27.f, o->name, kPaper, Align::Centre, Face::Title, true);
		canvas.Text(w * 0.5f, ty + 36.f, 21.f, p && p->relief > 0.f ? std::string(state) + ", " + Num(static_cast<int>(std::ceil(p->relief))) + " s" : std::string(state), rings || (p && (p->aware > 0 || p->relief > 0.f)) ? kRed : kDim, Align::Centre, Face::Bold, true);
		if (rings) { canvas.Box(w * 0.5f - 90.f, ty + 66.f, 180.f, 7.f, kNight.Dim(0.7f)); canvas.Box(w * 0.5f - 90.f, ty + 66.f, 180.f * Clamp01(p->toll / 3.2f), 7.f, kRed); }
		ty += 86.f;
	}

	// Names, health and warnings over the people in the fight.
	float sx = 0.f, sy = 0.f;
	for (const Fighter& f : g.duel.foes)
	{
		// Whoever has been pointed out can be followed through walls.
		if (f.Alive() && !f.IsBoss() && f.reveal > 0.f && Dist(f.pos, g.stride.pos) < 6000.f && Project(g, f.pos + Vec3(0.f, 0.f, f.height * 0.6f), sx, sy))
		{
			const float k = Clamp01(f.reveal);
			canvas.Ring(sx, sy, 15.f, 2.5f, kSky.Dim(0.9f * k), 0.f, 360.f, 4); canvas.Disc(sx, sy, 4.5f, kSky.Dim(k), 4);
		}
		if (!f.Alive() || f.IsBoss() || f.kind == Foe::Dummy || (f.hidden && f.reveal <= 0.f) || Dist(f.pos, g.stride.pos) > 3200.f) { continue; }
		const bool locked = g.lock.id == f.id;
		if (!locked && f.hp >= f.maxHp && f.guard >= f.maxGuard && f.mark <= 0.f) { continue; }
		if (!Project(g, f.pos + Vec3(0.f, 0.f, f.height + 34.f), sx, sy)) { continue; }
		canvas.Box(sx - 47.f, sy - 3.f, 94.f, 17.f, kNight.Dim(0.7f)); canvas.Box(sx - 45.f, sy - 1.f, 90.f * Clamp01(f.hp / f.maxHp), 6.f, kRed);
		// As thick as his health: whether a parry was one is read from here.
		canvas.Box(sx - 45.f, sy + 7.f, 90.f * Clamp01(f.guard / std::max(f.maxGuard, 1.f)), 5.f, f.Open() ? kSky : kBronze);
		if (locked) { canvas.Text(sx, sy - 32.f, 20.f, f.Name(), kPaper, Align::Centre, Face::Bold, true); }
		if (f.mark > 0.f) { canvas.Ring(sx + 60.f, sy + 3.f, 7.f, 2.5f, kSchool[4]); }
	}
	if (const Fighter* f = g.duel.Find(g.lock.id))
	{
		if (Project(g, f->pos + Vec3(0.f, 0.f, f->height * 0.62f), sx, sy))
		{
			const Ink c = f->Open() ? kSky : kPaper;
			canvas.Disc(sx, sy, 6.f, c); canvas.Ring(sx, sy, 17.f, 2.5f, c.Dim(0.9f), 30.f, 300.f);
			const bool opened = (f->act == Act::GuardBroken || f->act == Act::Exposed);
			if (opened) { canvas.Text(sx, sy + 26.f, 21.f, "Open", kSky, Align::Centre, Face::Bold, true); }
		}
	}
	if (g.duel.boss.Active())
	{
		if (const Fighter* f = g.duel.Find(g.duel.boss.fighter))
		{
			const float bw = std::min(900.f, w - 1000.f > 500.f ? 900.f : w * 0.5f), x = w * 0.5f - bw * 0.5f, y = 880.f, big = canvas.textScale;
			// Every line of words grows away from the bar, so that large text never lies on it.
			canvas.Text(x, y - 5.f - 35.f * big, 30.f, f->Name(), kPaper, Align::Left, Face::Title, true); canvas.Text(x + bw, y - 7.f - 25.f * big, 21.f, GetBoss(f->boss).title, kDim, Align::Right, Face::Body, true);
			canvas.Box(x - 3.f, y - 3.f, bw + 6.f, 26.f, kNight.Dim(0.8f)); canvas.Box(x, y, bw * Clamp01(f->hp / f->maxHp), 12.f, kRed); canvas.Box(x, y + 15.f, bw * Clamp01(f->guard / std::max(f->maxGuard, 1.f)), 5.f, f->Open() ? kSky : kBronze);
			if (g.duel.boss.id == Boss::PorcelainRegent) { for (int i = 0; i < 3; ++i) { const bool up = g.duel.boss.arm[i] > 0.f; canvas.Disc(x + bw * 0.5f - 30.f + 30.f * static_cast<float>(i), y + 34.f, 7.f, up ? kPaper : kFaint.Dim(0.5f)); } }
			// The Sand Auditor adds up the volleys she comes through. The last one breaks him.
			if (g.duel.boss.id == Boss::SandAuditor) { for (int i = 0; i < g.duel.reed.need; ++i) { const float at = x + bw * 0.5f - 15.f * static_cast<float>(g.duel.reed.need - 1) + 30.f * static_cast<float>(i); canvas.Disc(at, y + 38.f, 10.f, kNight.Dim(0.7f)); canvas.Disc(at, y + 38.f, 7.f, i < g.duel.reed.clean ? kSky : kDim.Dim(0.6f)); } }
			if (g.duel.boss.lineT > 0.f) { canvas.Text(w * 0.5f, y - 16.f - 70.f * big, 25.f, g.duel.boss.line, (f->Open() ? kSky : kPaper).Dim(Clamp01(g.duel.boss.lineT * 2.5f)), Align::Centre, Face::Body, true); }
			// What the guardian is doing that only he does: a word, how long it lasts, and how much of it is done.
			if (const BossSign sign = g.duel.BossSays(); sign.text[0])
			{
				const float half = 150.f, mid = x + bw * 0.5f, under = y + 27.f + 27.f * big;
				canvas.Text(mid, y + 27.f, 21.f, sign.text, kPaper, Align::Centre, Face::Bold, true);
				if (sign.part > 0.f) { canvas.Box(mid - half, under, half * 2.f, 4.f, kNight.Dim(0.8f)); canvas.Box(mid - half * Clamp01(sign.part), under, half * 2.f * Clamp01(sign.part), 4.f, kSky); }
				for (int i = 0; i < sign.pips; ++i) { const float at = mid + half + 24.f + 20.f * static_cast<float>(i); canvas.Disc(at, y + 39.f, 8.f, kNight.Dim(0.7f)); canvas.Disc(at, y + 39.f, 6.f, i < sign.lit ? kSky : kDim.Dim(0.7f)); }
			}
		}
	}

	// Grip is shown beside the body, where the eyes already are.
	const bool uses = g.stride.OnWall() || g.stride.grip < 0.995f;
	gripT = Approach(gripT, uses ? 1.f : 0.f, dt * 4.f);
	if (gripT > 0.f && Project(g, g.stride.pos + Vec3(0.f, 0.f, 120.f), sx, sy))
	{
		const Ink c = g.stride.grip < 0.25f ? kRed : kTeal;
		canvas.Ring(sx + 78.f, sy, 22.f, 7.f, kNight.Dim(0.7f * gripT)); canvas.Ring(sx + 78.f, sy, 22.f, 5.f, c.Dim(gripT), 0.f, 360.f * Clamp01(g.stride.grip));
		if (g.stride.gait == Gait::Ledge) { canvas.Text(sx + 78.f, sy + 30.f, 18.f, "Resting", kDim.Dim(gripT), Align::Centre, Face::Bold, true); }
	}
	if (g.stride.gait == Gait::Cloud) { canvas.Box(w * 0.5f - 90.f, 700.f, 180.f, 6.f, kNight.Dim(0.7f)); canvas.Box(w * 0.5f - 90.f, 700.f, 180.f * Clamp01(g.stride.CloudLeft() / Tune().cloudWalkTime), 6.f, kSky); }

	if (g.prompt.verb != Verb::None && (!g.duel.InFight() || g.prompt.verb == Verb::Ward) && (talk.b.empty() || (g.duel.InFight() && g.prompt.verb == Verb::Ward)) && g.wheel == 0)
	{
		const float tw = canvas.Measure(g.prompt.text, 27.f, Face::Bold), kw = 58.f, x = std::min(w * 0.5f - (tw + kw + 34.f) * 0.5f, CardLeft(g) - tw - kw - 70.f), y = 770.f;
		canvas.Box(x - 16.f, y - 10.f, tw + kw + 66.f, 56.f, kNight.Dim(0.72f));
		canvas.Box(x, y, kw, 36.f, kPaper); canvas.Text(x + kw * 0.5f, y + 4.f, 24.f, KeyOf(Bind::Interact), kNight, Align::Centre, Face::Bold);
		canvas.Text(x + kw + 18.f, y + 1.f, 27.f, g.prompt.text, g.prompt.verb == Verb::Asleep ? kDim : kPaper, Align::Left, Face::Bold);
	}
	Reticle(g);
	Sneak(g);
	Warn(g, dt);
	Wards(g);
	Captions(g);
	Barter(g);
	Stirrup(g);
	Traces(g);
	Wind(g, dt);
	Dial(g);
	if (g.phase == Phase::Dead)
	{
		const float a = Clamp01((g.phaseT - 0.6f) * 1.2f);
		canvas.Box(0.f, 0.f, w, 1080.f, kNight.Dim(0.75f * a)); canvas.Text(w * 0.5f, 440.f, 72.f, "The river almost had you", kPaper.Dim(a), Align::Centre, Face::Title);
		canvas.Text(w * 0.5f, 546.f, 27.f, "Returning to the last shrine. Mastery and points are kept.", kDim.Dim(a), Align::Centre);
	}
	Feed(dt, g);
	if (streamed)
	{
		const float x = w - 104.f, y = 26.f;
		const bool hot = Hot(x, y, 64.f, 56.f);
		canvas.Box(x, y, 64.f, 56.f, hot ? Ink{0.20f, 0.42f, 0.42f, 0.95f} : kNight.Dim(0.7f)); canvas.Box(x + 22.f, y + 15.f, 7.f, 26.f, kPaper); canvas.Box(x + 36.f, y + 15.f, 7.f, 26.f, kPaper);
		if (hot && click) { Open(Page::System); return; }
	}
	if (loading || g.travelling)
	{
		canvas.Box(0.f, 0.f, w, 1080.f, kNight); canvas.Ring(w * 0.5f, 500.f, 46.f, 8.f, kPaper.Dim(0.9f), clock * 160.f, 300.f); canvas.Text(w * 0.5f, 600.f, 28.f, "Crossing over", kDim, Align::Centre, Face::Title);
	}
}
} // namespace ab
