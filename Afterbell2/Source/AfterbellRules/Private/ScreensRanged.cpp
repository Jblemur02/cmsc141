// What the interface shows about bows, crossbows, slings and muskets: the reticle of each family, the pouch, the weapon page and the stall.
#include "ab/Screens.h"
#include "ScreenInk.h"
#include "ab/RangedSign.h"
#include <cstdio>

namespace ab
{
namespace
{
std::string Num(int n) { return std::to_string(n); }
/** The colour of what is about to happen. The words under the reticle say the same, for whoever does not see the difference. */
Ink FateInk(Fate f)
{
	switch (f)
	{
	case Fate::Quiet: case Fate::Lure: return kTeal;
	case Fate::Kill: return kBronze;
	case Fate::Break: return kSky;
	case Fate::Turned: case Fate::Cover: case Fate::Empty: case Fate::Unloaded: return kRed;
	case Fate::Far: return kDim;
	default: return kPaper;
	}
}
} // namespace

/** One projectile of a kind, standing on its end. */
void Screens::AmmoMark(Ammo a, float x, float y, float r, const Ink& c)
{
	const float t = std::max(2.f, r * 0.16f);
	switch (a)
	{
	case Ammo::Arrow:
		canvas.Line(x, y - r, x, y + r, t, c); canvas.Poly({{x, y - r * 1.15f}, {x + r * 0.30f, y - r * 0.55f}, {x - r * 0.30f, y - r * 0.55f}}, c);
		for (const float o : {0.f, 0.32f}) { canvas.Line(x, y + r * (0.45f + o), x - r * 0.34f, y + r * (0.72f + o), t * 0.8f, c); canvas.Line(x, y + r * (0.45f + o), x + r * 0.34f, y + r * (0.72f + o), t * 0.8f, c); }
		break;
	case Ammo::Bolt:
		canvas.Line(x, y - r * 0.6f, x, y + r * 0.9f, t * 1.7f, c); canvas.Poly({{x, y - r * 1.1f}, {x + r * 0.34f, y - r * 0.45f}, {x - r * 0.34f, y - r * 0.45f}}, c);
		canvas.Poly({{x - r * 0.40f, y + r * 0.95f}, {x - r * 0.12f, y + r * 0.35f}, {x + r * 0.12f, y + r * 0.35f}, {x + r * 0.40f, y + r * 0.95f}}, c);
		break;
	case Ammo::Knife:
		canvas.Poly({{x, y - r * 1.1f}, {x + r * 0.26f, y - r * 0.45f}, {x + r * 0.20f, y + r * 0.25f}, {x - r * 0.20f, y + r * 0.25f}, {x - r * 0.26f, y - r * 0.45f}}, c); canvas.Line(x, y + r * 0.35f, x, y + r * 0.8f, t * 1.3f, c); canvas.Ring(x, y + r * 0.95f, r * 0.20f, t * 0.8f, c);
		break;
	case Ammo::Stone: canvas.Poly({{x - r * 0.55f, y - r * 0.25f}, {x - r * 0.10f, y - r * 0.62f}, {x + r * 0.52f, y - r * 0.34f}, {x + r * 0.66f, y + r * 0.22f}, {x + r * 0.18f, y + r * 0.60f}, {x - r * 0.52f, y + r * 0.42f}}, c); break;
	case Ammo::Shot: canvas.Disc(x, y - r * 0.38f, r * 0.42f, c); canvas.Poly({{x - r * 0.42f, y + r * 0.1f}, {x + r * 0.42f, y + r * 0.1f}, {x + r * 0.30f, y + r * 0.95f}, {x - r * 0.30f, y + r * 0.95f}}, c.Dim(0.7f)); break;
	case Ammo::Dart: canvas.Line(x, y - r, x, y + r * 0.4f, t * 0.8f, c); canvas.Poly({{x, y + r * 0.2f}, {x + r * 0.34f, y + r}, {x - r * 0.34f, y + r}}, c); break;
	default: canvas.Ring(x, y, r * 0.8f, t, c, 20.f, 140.f); canvas.Ring(x, y, r * 0.8f, t, c, 200.f, 140.f); break;       // the disc is its own ammunition
	}
}

void Screens::Reticle(const Game& g)
{
	const Hero& h = g.duel.hero;
	const AimState& a = h.aim;
	const Weapon wp = h.Current();
	const RangedDef& d = GetRanged(wp);
	// The keys are explained until she has loosed twice.
	if (a.sinceShot < lastShot - 0.05f) { ++shotsSeen; }
	lastShot = a.sinceShot;
	const bool teach = shotsSeen < 2 && prefs->On(Opt::HoldPrompts) && g.phase == Phase::Play && talk.b.empty() && g.wheel == 0;
	if (!IsRanged(wp) || h.act == Act::Dead || (!h.drawn && !g.Aiming())) { return; }
	const auto Lesson = [&](const std::string& s) { const float tw = canvas.Measure(s, 23.f, Face::Bold); canvas.Box(w * 0.5f - tw * 0.5f - 18.f, 834.f, tw + 36.f, 42.f * canvas.textScale, kNight.Dim(0.66f)); canvas.Text(w * 0.5f, 842.f, 23.f, s, kPaper, Align::Centre, Face::Bold); };
	const int stages = d.stages, left = g.prog.quiver.undone[static_cast<int>(wp)];
	const bool loading_ = h.act == Act::Reload;

	// What is left to load, stage by stage. It stays where it stopped.
	const auto Stages = [&](float cx, float cy)
	{
		if (stages <= 0 || (left == 0 && !loading_)) { return; }
		const float bw = 46.f, all = bw * static_cast<float>(stages) + 6.f * static_cast<float>(stages - 1);
		for (int i = 0; i < stages; ++i)
		{
			const float bx = cx - all * 0.5f + (bw + 6.f) * static_cast<float>(i);
			const int at = stages - left;
			canvas.Box(bx - 2.f, cy - 2.f, bw + 4.f, 12.f, kNight.Dim(0.8f)); canvas.Box(bx, cy, bw, 8.f, i < at ? kBronze : kSlate);
			if (i == at && loading_) { canvas.Box(bx, cy, bw * Clamp01(a.load / std::max(a.span, 0.05f)), 8.f, kPaper); }
		}
		canvas.Text(cx, cy + 16.f, 21.f, loading_ ? std::string(d.part[std::clamp(stages - left, 0, 3)]) : KeyOf(Bind::Interact) + " to load", loading_ ? kPaper : kBronze, Align::Centre, Face::Bold, true);
	};
	if (!g.Aiming() || g.lens.aim < 0.4f)
	{
		if (loading_ || (h.drawn && left > 0 && g.prompt.verb == Verb::None)) { Stages(w * 0.5f, 700.f); }
		if (teach && !g.Aiming() && g.prompt.verb == Verb::None) { Lesson("Hold " + KeyOf(Bind::Guard) + " to aim. " + KeyOf(Bind::Ranged) + " puts it away"); }
		return;
	}

	const Foresight& f = g.duel.foresight;
	const float k = 540.f / std::tan(g.lens.fov * 0.5f * kDeg), show = Clamp01((g.lens.aim - 0.4f) * 2.5f);
	const float yaw = g.lens.yaw + a.yaw, pitch = g.lens.pitch + a.pitch;
	float x = w * 0.5f, y = 540.f;
	Project(g, g.lens.eye + (YawDir(yaw) * std::cos(pitch * kDeg) + Vec3(0.f, 0.f, std::sin(pitch * kDeg))) * 5000.f, x, y);
	const float s = 7.f + std::tan(a.spread * kDeg) * k;       // as wide as the shot may stray
	const Ink c = (loading_ ? kFaint : FateInk(f.fate)).Dim(show), dark = kNight.Dim(0.55f * show);
	const auto Bar = [&](float x0, float y0, float x1, float y1, float t) { canvas.Line(x0, y0, x1, y1, t + 2.5f, dark); canvas.Line(x0, y0, x1, y1, t, c); };
	const bool pulls = Pulls(d.style), full = a.pull >= 0.98f;
	switch (d.style)
	{
	case Style::Shortbow:
		// Two short arcs that close quickly.
		for (const float o : {60.f, 240.f}) { canvas.Ring(x, y, s + 15.f, 6.f, dark, o - 1.f, 62.f, 10); canvas.Ring(x, y, s + 14.f, 3.f, c, o, 60.f, 10); }
		break;
	case Style::Bow:
		for (int i = 0; i < 4; ++i) { const float b = (45.f + 90.f * static_cast<float>(i)) * kDeg, sx = std::sin(b), sy = -std::cos(b); Bar(x + sx * (s + 8.f), y + sy * (s + 8.f), x + sx * (s + 22.f), y + sy * (s + 22.f), 3.f); }
		break;
	case Style::Longbow:
		// Two tall uprights, and the distance, because this one is made for it.
		for (const float o : {-1.f, 1.f}) { const float px = x + o * (s + 14.f); Bar(px, y - 26.f, px, y + 26.f, 3.f); Bar(px, y - 26.f, px - o * 9.f, y - 26.f, 3.f); Bar(px, y + 26.f, px - o * 9.f, y + 26.f, 3.f); }
		break;
	case Style::Greatbow:
		for (const float o : {-1.f, 1.f}) { const float px = x + o * (s + 28.f); Bar(px, y, px - o * 16.f, y - 20.f, 5.f); Bar(px, y, px - o * 16.f, y + 20.f, 5.f); }
		break;
	case Style::Crossbow:
		Bar(x - s - 24.f, y, x - s - 6.f, y, 3.f); Bar(x + s + 6.f, y, x + s + 24.f, y, 3.f); Bar(x, y + s + 6.f, x, y + s + 30.f, 3.f); Bar(x - 7.f, y + s + 18.f, x + 7.f, y + s + 18.f, 2.f);
		break;
	case Style::Musket:
		// Four wide corners. They swing with a horse.
		for (const float o : {-1.f, 1.f}) { for (const float q : {-1.f, 1.f}) { const float px = x + o * (s + 16.f), py = y + q * (s + 16.f); Bar(px, py, px - o * 14.f, py, 4.f); Bar(px, py, px, py - q * 14.f, 4.f); } }
		canvas.Ring(x, y, 7.f, 2.f, c);
		break;
	case Style::Sling:
		for (int i = 0; i < 6; ++i) { const float b = (60.f * static_cast<float>(i) + (a.pull > 0.f ? clock * 540.f : 0.f)) * kDeg, r = s + 16.f; canvas.Disc(x + std::sin(b) * r, y - std::cos(b) * r, 5.f, dark); canvas.Disc(x + std::sin(b) * r, y - std::cos(b) * r, 3.5f, i == 0 || a.pull <= 0.f ? c : c.Dim(0.5f)); }
		break;
	case Style::Thrown:
		for (int i = 0; i < 3; ++i) { const float b = 120.f * static_cast<float>(i) * kDeg, sx = std::sin(b), sy = -std::cos(b); Bar(x + sx * (s + 6.f), y + sy * (s + 6.f), x + sx * (s + 18.f), y + sy * (s + 18.f), 4.f); }
		// A quick second and third throw.
		for (int i = 0; i < 3; ++i) { canvas.Disc(x - 12.f + 12.f * static_cast<float>(i), y + s + 34.f, 3.5f, a.sinceShot < 0.9f && i < a.row ? c : c.Dim(0.25f)); }
		break;
	case Style::Chakram:
		for (const float o : {0.f, 180.f}) { canvas.Ring(x, y, s + 17.f, 7.f, dark, o + clock * 200.f, 130.f, 14); canvas.Ring(x, y, s + 16.f, 4.f, c, o + clock * 200.f, 130.f, 14); }
		break;
	default: canvas.Ring(x, y, s + 9.f, 4.5f, dark); canvas.Ring(x, y, s + 8.f, 2.f, c); break;
	}
	// The dot fills as the aim comes to rest.
	canvas.Disc(x, y, 5.f, dark); canvas.Disc(x, y, 2.f + 2.5f * a.steady, a.steady > 0.95f && (full || !pulls) ? kSky.Dim(show) : c);
	if (pulls)
	{
		canvas.Ring(x, y, s + 38.f, 6.f, dark, 128.f, 104.f, 20); canvas.Ring(x, y, s + 38.f, 3.5f, (full ? kSky : kPaper).Dim(show), 180.f - 50.f * a.pull, 100.f * a.pull, 20);
	}
	if (a.recover > 0.f && !loading_) { canvas.Ring(x, y, s + 38.f, 3.f, kFaint.Dim(show), 180.f - 50.f * Clamp01(a.recover / std::max(d.recover, 0.05f)), 100.f * Clamp01(a.recover / std::max(d.recover, 0.05f)), 20); }
	if (h.infuse > 0.f && d.style != Style::None) { Emblem(static_cast<int>(h.infused), x + s + 52.f, y - s - 30.f, 13.f, kSky.Dim(show)); }
	if (a.ring) { canvas.Ring(x, y, s + 46.f, 2.5f, kSky.Dim(show), 0.f, 360.f, 4); }

	// Help from the options pulls the shot onto him, so say on whom. A wall in the way gets a mark of its own.
	float mx = 0.f, my = 0.f;
	if (f.foe >= 0 && Project(g, f.mark, mx, my) && std::fabs(mx - x) + std::fabs(my - y) > 9.f) { canvas.Ring(mx, my, 8.f, 2.5f, c, 0.f, 360.f, 4); }
	if (f.fate == Fate::Cover && Project(g, f.land, mx, my)) { Bar(mx - 8.f, my - 8.f, mx + 8.f, my + 8.f, 3.f); Bar(mx - 8.f, my + 8.f, mx + 8.f, my - 8.f, 3.f); }

	float ty = y + s + 58.f;
	std::string say = d.style == Style::Chakram && f.fate == Fate::Empty ? "In flight" : FateText(f.fate);
	if (f.why[0]) { say += (say.empty() ? "" : ". ") + std::string(f.why); }
	const bool ready = f.fate != Fate::Unloaded || left == 0;
	if (!loading_ && ready && !say.empty())
	{
		canvas.Text(x, ty, 22.f, say, c, Align::Centre, Face::Bold, true); ty += 28.f * canvas.textScale;
		if (f.fate == Fate::Hit || f.fate == Fate::Break || f.fate == Fate::Turned)
		{
			// How much of what he has left this one takes.
			canvas.Box(x - 37.f, ty - 2.f, 74.f, 9.f, kNight.Dim(0.7f * show)); canvas.Box(x - 35.f, ty, 70.f, 5.f, kSlate.Dim(show)); canvas.Box(x - 35.f, ty, 70.f * f.share, 5.f, c); ty += 14.f;
		}
	}
	if ((d.style == Style::Longbow || d.style == Style::Greatbow) && !loading_)
	{
		const float away = Dist(f.mark, h.pos) / kM;
		canvas.Text(x + s + 34.f, y + 12.f, 19.f, away < 300.f ? Num(static_cast<int>(std::lround(away))) + " m" : "", away * kM > d.reach ? kRed.Dim(show) : kDim.Dim(show), Align::Left, Face::Bold, true);
	}
	Stages(x, ty + 4.f);
	if (teach && !loading_ && ready) { Lesson((pulls ? "Hold " + KeyOf(Bind::Light) + " to pull, let go to loose. " : KeyOf(Bind::Light) + " to fire. ") + KeyOf(Bind::Heavy) + " looks past the other shoulder"); }
	else if (Sign(wp).echo && !loading_ && prefs->On(Opt::HoldPrompts) && (a.ring || h.charges > 0)) { canvas.Text(w * 0.5f, 842.f, 21.f, a.ring ? "One charge rings with this shot" : KeyOf(Bind::Echo) + " lets a charge ring with the shot", kSky, Align::Centre, Face::Bold, true); }
}

/** The ranged slot at the lower right: what it is, what is left for it and whether it is loaded. */
void Screens::Pouch(const Game& g)
{
	const Hero& h = g.duel.hero;
	const bool out = IsRanged(h.Current());
	const Weapon wp = out ? h.Current() : h.ranged;
	if (wp == Weapon::Count) { return; }
	const RangedDef& d = GetRanged(wp);
	const std::string key = !prefs->On(Opt::HoldPrompts) ? "" : in->gamepad ? "LB and LS" : KeyOf(Bind::Ranged);
	const float bw = std::max(288.f, 92.f + canvas.Measure(GetWeapon(wp).name, 20.f, Face::Bold) + canvas.Measure(key, 18.f, Face::Bold)), bx = w - 60.f - bw, by = 842.f, dim = out ? 1.f : 0.62f;
	canvas.Box(bx, by, bw, 68.f, kNight.Dim(0.68f)); canvas.Box(bx, by, 4.f, 68.f, (out ? kBronze : kFaint).Dim(0.95f));
	const int have = g.prog.quiver.Of(d.ammo), most = g.duel.Room(d.ammo), left = g.prog.quiver.undone[static_cast<int>(wp)];
	const bool disc = d.ammo == Ammo::None;
	const Ink c = disc ? kPaper : have == 0 ? kRed : have <= 3 ? kBronze : kPaper;
	AmmoMark(d.ammo, bx + 34.f, by + 34.f, 22.f, c.Dim(dim));
	canvas.Text(bx + 66.f, by + 8.f, 20.f, GetWeapon(wp).name, kPaper.Dim(dim), Align::Left, Face::Bold);
	const std::string kind = d.style == Style::Sling && g.prog.quiver.lure ? "to be heard" : disc ? (h.aim.away > 0.f ? "In flight" : "In hand") : "of " + Num(most);
	float tx = bx + 66.f;
	if (!disc) { tx += canvas.Text(tx, by + 32.f, 28.f, Num(have), c.Dim(dim), Align::Left, Face::Bold) + 8.f; }
	canvas.Text(tx, by + 38.f, 20.f, kind, kDim.Dim(dim));
	if (d.stages > 0)
	{
		// One light per stage. All of them lit means loaded.
		for (int i = 0; i < d.stages; ++i) { const float px = bx + bw - 20.f - 15.f * static_cast<float>(d.stages - 1 - i); if (i < d.stages - left) { canvas.Disc(px, by + 50.f, 5.5f, kBronze.Dim(dim)); } else { canvas.Ring(px, by + 50.f, 5.5f, 1.8f, kFaint.Dim(dim)); } }
	}
	if (!key.empty()) { canvas.Text(bx + bw - 12.f, by + 10.f, 18.f, key, kDim, Align::Right, Face::Bold); }
}

/** Family, ammunition and signature for the weapon page. Returns the height it used. */
float Screens::RangedLines(const Game& g, Weapon wp, float x, float y, float tw)
{
	const RangedDef& d = GetRanged(wp);
	const float y0 = y;
	canvas.Text(x, y, 25.f, StyleName(d.style), kBronze, Align::Left, Face::Bold);
	std::string ammo = d.ammo == Ammo::None ? std::string("It comes back") : std::string(GetAmmo(d.ammo).plural) + ", " + Num(g.prog.quiver.Of(d.ammo)) + " of " + Num(g.duel.Room(d.ammo));
	if (d.stages > 0 && g.prog.Owns(wp)) { ammo += g.prog.quiver.undone[static_cast<int>(wp)] > 0 ? ", not loaded" : ", loaded"; }
	AmmoMark(d.ammo, x + tw - canvas.Measure(ammo, 24.f, Face::Bold) - 24.f, y + 15.f, 13.f, kPaper); canvas.Text(x + tw, y, 24.f, ammo, kPaper, Align::Right, Face::Bold); y += 34.f * canvas.textScale;
	y += canvas.Para(x, y, tw, 23.f, std::string(StyleText(d.style)) + (d.mounted ? " Works from the saddle." : ""), kDim) + 8.f;
	return y - y0;
}

/** Arrows by the bundle. */
void Screens::SupplyPage(Game& g)
{
	// Either somebody who has only this, or the chest beside a trader's cloth, and then the way out leads back to the cloth.
	const Thing* t = g.atStall.empty() ? nullptr : g.world->FindThing(g.atStall);
	const Stall cloth = g.atStall.empty() ? g.StallHere() : Stall();
	const auto Leave = [&] { back = false; if (cloth.Open()) { Back(); return; } talk = {}; g.atStall.clear(); Home(Page::None); wants.push_back({Want::Unpause, 0}); };
	if (!t && !cloth.Open()) { Leave(); return; }
	canvas.Box(0.f, 0.f, w, 1080.f, kNight.Dim(0.45f)); canvas.Fade(0.f, 0.f, w * 0.85f, 1080.f, kNight.Dim(0.9f), kNight.Dim(0.f), true);
	canvas.Text(120.f, 100.f, 58.f, t ? t->name : cloth.who, kPaper, Align::Left, Face::Title);
	canvas.Para(122.f, 176.f, 760.f, 24.f, talk.b.empty() || cloth.Open() ? "Arrows, bolts and shot. Silver only." : talk.b, kDim);
	const int silver = g.prog.wardrobe.silver;
	canvas.Text(120.f, 262.f, 27.f, Num(silver) + " silver", kBronze, Align::Left, Face::Bold);
	float y = 312.f;
	for (int i = 1; i < kAmmos; ++i)
	{
		const Ammo a = static_cast<Ammo>(i);
		const int n = g.Bundle(a), price = g.Price(a), have = g.prog.quiver.Of(a);
		const std::string label = n > 0 ? Num(n) + " " + (n == 1 ? GetAmmo(a).name : GetAmmo(a).plural) : std::string(GetAmmo(a).plural);
		if (Button(20 + i, 180.f, y, 600.f, 60.f, label, n > 0 ? Num(price) + " silver" : "The pouch is full", false, n <= 0 || silver < price)) { if (g.Buy(a)) { Sound("ui_ok"); } }
		AmmoMark(a, 146.f, y + 30.f, 19.f, g.Uses(a) ? kPaper : kFaint);
		canvas.Text(804.f, y + 17.f, 23.f, g.Uses(a) ? "You have " + Num(have) + " of " + Num(g.duel.Room(a)) : "You own nothing that uses them", g.Uses(a) ? kDim : kFaint);
		y += 70.f;
	}
	if (g.MusketForSale())
	{
		if (Button(40, 180.f, y, 600.f, 60.f, GetWeapon(Weapon::GateMusket).name, Num(Game::kMusketPrice) + " silver", false, silver < Game::kMusketPrice)) { if (g.BuyMusket()) { Sound("ui_ok"); } }
		canvas.Text(804.f, y + 17.f, 23.f, "Steady, slow and hard on a raised shield. Five rounds with it", kDim);
		y += 70.f;
	}
	if (g.AtSmith() && Button(41, 180.f, y + 10.f, 600.f, 60.f, "Improve what you carry")) { Open(Page::Gear); return; }
	if (g.AtSmith()) { y += 80.f; }
	if (Button(42, 180.f, y + 10.f, 600.f, 60.f, cloth.Open() ? "Back to the cloth" : "Leave") || back) { Leave(); }
	Hint("Shrines give practice arrows, bolts, knives, stones and darts for nothing. Shot has to be bought or found.");
}
} // namespace ab
