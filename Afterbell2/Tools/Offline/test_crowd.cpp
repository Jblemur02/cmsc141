// Two, three and four ordinary foes of every kind at once, in the whole game at 60 frames a second: whether what comes can be read and answered.
// The flash before each blow, always the same time ahead; no two blows so close together that nobody could parry both; and nothing from outside the picture without a sound and a sign.
#include "ab/Screens.h"
#include "ab/Sound.h"
#include "play.h"
#include "type.h"
#include <map>
using namespace bout;

namespace
{
constexpr float kFrame = 1.f / 60.f, kBoth = 0.35f;
struct Seen { int blows = 0, flashed = 0, pairs = 0, shots = 0, mixed = 0, out = 0, mute = 0, blind = 0; float least = 9.f, most = 0.f, worst = 9.f; double time = 0.; };

Seen Fight(Play& p, const std::vector<Foe>& who, float seconds, uint32_t seed, bool round = false)
{
	Seen o; Game& g = p.g; Duel& d = g.duel;
	static TypeRuler ruler{AB_ROOT}; Screens s; Prefs prefs; UiInput none; s.Home(Page::None);
	const Vec3 home = g.stride.pos; const float yaw = g.lens.yaw;
	d.ClearFoes(); d.shots.clear(); d.Reset(seed); g.book.Bind(&g.graph); d.hero.hp = 100.f;
	p.Teleport(home, yaw); d.ClearFoes(); g.lens.yaw = yaw;
	const Vec3 ahead = YawDir(yaw), side = YawRight(yaw);
	for (size_t i = 0; i < who.size(); ++i)
	{
		const float a = (static_cast<float>(i) - 0.5f * static_cast<float>(who.size() - 1)) * (round ? 360.f / static_cast<float>(who.size()) : 70.f);
		const Vec3 at = home + (ahead * std::cos(a * kDeg) + side * std::sin(a * kDeg)) * (GetFoe(who[i]).preferred > 500.f ? 800.f : 330.f);
		Fighter& f = *d.Find(d.AddFoe(who[i], at, yaw + 180.f, 1)); f.aware = true; f.cool = 0.3f + 0.25f * static_cast<float>(i); f.hp = f.maxHp = 1e6f;
	}
	std::map<int, float> flash, before, told; std::map<int, uint32_t> serial; float last = -9.f, lastShot = -9.f; int lastBy = -1; float t = 0.f;
	std::map<int, int> near;
	for (; t < seconds; t += kFrame)
	{
		// He stands where he is and is hurt by nobody, so that every blow counts that would have found him.
		d.hero.hp = 100.f; d.hero.guard = 100.f; d.invincible = true;
		for (Fighter& f : d.foes) { f.hp = f.maxHp; f.guard = f.maxGuard; before[f.id] = f.act == Act::Attack && serial[f.id] == f.serial ? f.t : 0.f; serial[f.id] = f.serial; if (Dist2D(f.pos, home) > 1500.f) { f.pos = home + (round ? side : ahead) * 500.f; } }
		g.events.clear(); Pad pad; p.Tick(pad, kFrame);
		if (Dist2D(g.stride.pos, home) > 120.f && g.stride.grounded) { g.stride.pos = home; }
		s.Frame(kFrame, g, prefs, none, 16.f / 9.f, &ruler);
		const auto Shown = [&](const Fighter& f) { float x = 0.f, y = 0.f; return s.Project(g, f.pos + Vec3(0.f, 0.f, 120.f), x, y) && x > -20.f && x < 1940.f && y > -60.f && y < 1140.f; };
		for (const Event& e : g.events)
		{
			if (e.type == Ev::Glint) { flash[e.a] = t; }
			if (e.type == Ev::Glint || e.type == Ev::Telegraph || e.type == Ev::Unblockable) { const Heard h = Hear(e, d); if (h.sound >= 0 && h.volume > 0.05f) { told[e.a] = t; } }
		}
		for (const Fighter& f : d.foes)
		{
			if (f.act != Act::Attack || !f.mv) { continue; }
			const float was = f.serial == serial[f.id] ? before[f.id] : 0.f; float prev = -9.f;
			for (const Strike& k : f.mv->strikes)
			{
				if (k.shape == Shape::Shot || k.damage <= 0.f) { continue; }
				const float at = d.BlowAt(f, k); const bool joined = k.t0 - prev < 0.16f; prev = k.t0;
				if (!(was < at && f.t >= at)) { continue; }
				if (Dist2D(f.pos, g.stride.pos) > (k.shape == Shape::Thrust ? k.reach : std::max(k.reach, 10.f)) + d.hero.radius + 10.f) { continue; }      // beside him
				if (joined) { last = t; continue; }
				++o.blows;
				const float lead = flash.count(f.id) ? t - flash[f.id] : 9.f;
				if (lead < 0.8f) { ++o.flashed; o.least = std::min(o.least, lead); o.most = std::max(o.most, lead); }
				if (lastBy != f.id) { o.pairs += t - last < kBoth; o.worst = std::min(o.worst, t - last); }
				if (t - lastShot < kBoth) { ++o.mixed; }
				last = t; lastBy = f.id;
				if (!Shown(f)) { ++o.out; o.mute += !told.count(f.id) || t - told[f.id] > 2.5f; o.blind += s.Warned(f.id) < 0.15f; }
			}
		}
		for (const Shot& q : d.shots)
		{
			if (q.hero || near[q.id] || Dist(q.pos, g.stride.pos + Vec3(0.f, 0.f, 110.f)) > 110.f) { continue; }
			near[q.id] = 1; ++o.shots; const Fighter* by = d.Find(q.from);
			if (by && !Shown(*by)) { ++o.out; o.mute += !told.count(by->id) || t - told[by->id] > 3.5f; o.blind += s.Warned(by->id) < 0.15f; }
		 if (t - last < kBoth) { ++o.mixed; }
			lastShot = t;
		}
	}
	o.time = static_cast<double>(t);
	d.ClearFoes(); d.shots.clear();
	return o;
}
} // namespace

int main()
{
	gJson = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	Play p; Seen all; int groups = 0; double alone = 0., four = 0.; int kinds = 0;
	const auto Add = [&](const Seen& o) { all.blows += o.blows; all.flashed += o.flashed; all.pairs += o.pairs; all.shots += o.shots; all.mixed += o.mixed; all.out += o.out; all.mute += o.mute; all.blind += o.blind; all.least = std::min(all.least, o.least); all.most = std::max(all.most, o.most); all.worst = std::min(all.worst, o.worst); all.time += o.time; ++groups; };
	std::printf("  %-26s %7s %7s %12s %7s %7s %7s\n", "", "blows", "a min.", "flash lead", "pairs", "shots", "outside");
	const auto Row = [&](const char* name, const Seen& o)
	{
		std::printf("  %-26s %7d %7.1f %5.2f-%4.2f s %7d %7d %7d%s\n", name, o.blows, o.blows * 60. / o.time, D(o.least > 8.f ? 0.f : o.least), D(o.most), o.pairs, o.shots, o.out, o.flashed < o.blows ? "  without a flash" : o.mute || o.blind ? "  without a sign" : "");
	};
	for (const Foe f : {Foe::Watchman, Foe::Halberdier, Foe::Hound, Foe::Bulwark, Foe::Veiled, Foe::Husk, Foe::Slinger, Foe::Chanter, Foe::Musketeer})
	{
		if (GetFoe(f).moves.empty() && f != Foe::Musketeer) { continue; }
		for (size_t n = 1; n <= 4; ++n)
		{
			const Seen o = Fight(p, std::vector<Foe>(n, f), 60.f, 40u + static_cast<uint32_t>(n)); Add(o);
			Row((std::to_string(n) + " " + GetFoe(f).name).c_str(), o);
			if (GetFoe(f).preferred < 500.f) { (n == 1 ? alone : four) += n == 1 || n == 4 ? o.blows : 0; kinds += n == 1; }
		}
	}
	for (const std::vector<Foe>& v : {std::vector<Foe>{Foe::Watchman, Foe::Slinger}, {Foe::Watchman, Foe::Halberdier, Foe::Slinger}, {Foe::Hound, Foe::Hound, Foe::Watchman, Foe::Bulwark}, {Foe::Veiled, Foe::Halberdier, Foe::Watchman, Foe::Hound}}) { for (const bool round : {false, true}) { const Seen o = Fight(p, v, 90.f, 77u, round); Add(o); Row(round ? "mixed, all round him" : "mixed", o); } }
	for (const Foe f : {Foe::Watchman, Foe::Hound, Foe::Veiled, Foe::Halberdier, Foe::Slinger, Foe::Chanter, Foe::Musketeer}) { const Seen o = Fight(p, std::vector<Foe>(4, f), 60.f, 91u, true); Add(o); Row("four, all round him", o); }
	std::printf("  %d groups, %.0f minutes, %d blows: %d flashed, %.2f to %.2f s ahead. %d pairs of blows within %.2f s, the closest %.2f s. %d shots, %d of them that close to a blow\n", groups, all.time / 60., all.blows, all.flashed, D(all.least), D(all.most), all.pairs, D(kBoth), D(all.worst), all.shots, all.mixed);
	std::printf("  %d blows came from outside the picture: %d without a sound, %d without a sign. %.1f blows a minute from one foe, %.1f from four\n", all.out, all.mute, all.blind, alone / std::max(1, kinds), four / std::max(1, kinds));
	CHECK(all.blows > 1500 && all.flashed == all.blows);
	CHECKM(all.least > 0.24f && all.most < 0.40f, "the flash is between %.2f and %.2f s ahead", D(all.least), D(all.most));
	CHECKM(all.pairs * 200 <= all.blows, "%d of %d blows cannot both be parried", all.pairs, all.blows);
	CHECKM(all.mute == 0 && all.blind == 0 && all.out > 10, "%d mute, %d without a sign, of %d", all.mute, all.blind, all.out);
	return Done("crowd");
}
