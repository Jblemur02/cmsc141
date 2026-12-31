// What can be seen and heard of a weapon's art in the running game: the glow while it waits, the ring when it goes off, the colour of
// the cut, the marks on the ground, the habit of the hand, the lean before a blow, the layers of the impact, and the pages that name it.
#include "arms.h"
#include "rig.h"
#include "ab/Fx.h"
#include "ab/Screens.h"
using namespace ab;

namespace
{
constexpr float kStep = 1.f / 60.f;
struct Stage : Rig
{
	Cast cast;
	Effects fx;
	Pad p;
	std::vector<Heard> heard;
	HeroInput quiet;                 // no button pressed
	Vec3 a, b;                       // the ends of the blade

	Stage() { g.NewGame(); g.SkipIntro(); g.view = {}; Run(0.3f); fx.density = 0.f; Teleport(OnLand(300.f, 100.f), 0.f); d.foes.clear(); }
	void Own(Weapon w) { p = {}; g.prog.Grant(w); g.atShrine = "here"; g.prog.slots[0] = g.prog.slots[1] = Weapon::Refrain; g.prog.ranged = Weapon::Count; CHECKM(g.Equip(IsRanged(w) ? 2 : 0, w), "cannot equip %s", GetArm(w).name); g.atShrine.clear(); if (IsRanged(w)) { d.hero.drawn = true; for (int& n : g.prog.quiver.count) { n = 6; } } fx.Clear(); For(0.2f); }
	SignMemory& Mem() { return d.memory[static_cast<int>(d.hero.Current())]; }
	void Wait(float seconds) { Mem().armed = Mem().armedFor = seconds; }
	void Step()
	{
		Tick(p); d.hero.hp = 100.f;
		cast.Tick(kStep, g); fx.Tick(kStep, g, cast);
		for (const Event& e : g.events) { Heard h[3]; const int n = Layers(e, d, h); for (int i = 0; i < n; ++i) { heard.push_back(h[i]); } }
		g.events.clear();
		cast.Find(Cast::kHeroKey)->anim.Blade(a, b);
	}
	void For(float s) { for (float t = 0.f; t < s; t += kStep) { Step(); } }
	/** All the light on screen near a point, with each quad weighed by its size. */
	Tint Light(const Vec3& at, float reach, Sheet only = Sheet::Count)
	{
		const Vec3 eye = g.stride.pos + Vec3(-420.f, 60.f, 260.f), fwd = Norm(g.stride.pos + Vec3(0.f, 0.f, 120.f) - eye), right = Norm(Cross(Vec3(0.f, 0.f, 1.f), fwd));
		fx.Build(eye, right, Cross(fwd, right), g);
		Tint sum{0.f, 0.f, 0.f, 0.f};
		for (int k = 0; k < 3; ++k)
		{
			CHECKM(fx.quads[k].size() / 4 <= Effects::kQuads[k], "sheet %d: %zu quads", k, fx.quads[k].size() / 4);
			if (only != Sheet::Count && k != static_cast<int>(only)) { continue; }
			for (size_t i = 0; i + 3 < fx.quads[k].size(); i += 4)
			{
				const FxVertex* q = &fx.quads[k][i];
				const Vec3 mid = (q[0].p + q[1].p + q[2].p + q[3].p) * 0.25f;
				if (Dist(mid, at) > reach) { continue; }
				const float area = 0.5f * (Len(Cross(q[1].p - q[0].p, q[2].p - q[0].p)) + Len(Cross(q[2].p - q[0].p, q[3].p - q[0].p)));
				for (int c = 0; c < 4; ++c) { const float w = area * q[c].c.a * 0.25f; sum.r += q[c].c.r * w; sum.g += q[c].c.g * w; sum.b += q[c].c.b * w; sum.a += w; }
			}
		}
		return sum;
	}
	bool Hears(const char* id) const { for (const Heard& h : heard) { if (h.sound == FindSound(id)) { return true; } } return false; }
};
float Sum(const Tint& t) { return t.r + t.g + t.b; }
/** 1 when two colours point the same way. */
float Alike(const Tint& a, const Hue& b) { return (a.r * b.r + a.g * b.g + a.b * b.b) / std::max(1e-3f, std::sqrt((a.r * a.r + a.g * a.g + a.b * a.b) * (b.r * b.r + b.g * b.g + b.b * b.b))); }

/** Every weapon that has colours of its own, in the hand. */
void InHand(Stage& r, int part, int parts)
{
	int n = 0;
	for (int i = kBosses + 1; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		const Accent& a = SheetOf(w).accent;
		if (!a.own || n++ % parts != part) { continue; }
		const char* name = GetArm(w).name;
		r.Own(w);
		// It glows while it waits, in its own colour, less of it for tired eyes, and not at all afterwards.
		const float dark = Sum(r.Light(Mix(r.a, r.b, 0.5f), 90.f));
		r.Wait(9.f); r.For(0.6f); const Tint lit = r.Light(Mix(r.a, r.b, 0.5f), 90.f);
		r.fx.softFlash = true; const float soft = Sum(r.Light(Mix(r.a, r.b, 0.5f), 90.f)); r.fx.softFlash = false;
		CHECKM(Sum(lit) > dark + 60.f && Alike(lit, a.glow) > 0.9f, "%s waits unseen: %.0f against %.0f, colour %.2f", name, static_cast<double>(Sum(lit)), static_cast<double>(dark), static_cast<double>(Alike(lit, a.glow)));
		CHECKM(soft < Sum(lit), "%s is as bright for tired eyes: %.0f against %.0f", name, static_cast<double>(soft), static_cast<double>(Sum(lit)));
		r.Mem() = SignMemory(); r.For(1.2f);
		CHECKM(Sum(r.Light(Mix(r.a, r.b, 0.5f), 90.f)) < dark + 20.f, "%s goes on glowing", name);
		// Getting ready and going off look and sound different.
		r.heard.clear(); { MeleeCall c(r.d, r.quiet, w); c.Arm(3.f); } r.Step(); r.For(0.05f); const float ready = Sum(r.Light(r.g.stride.pos + Vec3(0.f, 0.f, 100.f), 260.f)); CHECKM(r.Hears(a.ready.sound), "%s gets ready unheard", name);
		r.For(0.6f); r.heard.clear(); { MeleeCall c(r.d, r.quiet, w); c.GoOff(r.g.stride.pos + Vec3(0.f, 0.f, 100.f)); } r.Step(); r.For(0.05f); const float off = Sum(r.Light(r.g.stride.pos + Vec3(0.f, 0.f, 100.f), 260.f)); CHECKM(r.Hears(a.off.sound), "%s goes off unheard", name);
		CHECKM(ready > 200.f && off > ready * 1.3f && r.Mem().armed <= 0.f, "%s: %.0f when it is ready, %.0f when it goes off", name, static_cast<double>(ready), static_cast<double>(off));
		CHECKM(std::string(a.ready.sound) != a.off.sound || std::fabs(a.ready.pitch - a.off.pitch) > 0.2f, "%s sounds the same ready and going off", name);
		std::printf("  %-22s light on it %5.0f, waiting %5.0f, softly %5.0f. Ready %5.0f, going off %5.0f\n", name, static_cast<double>(dark), static_cast<double>(Sum(lit)), static_cast<double>(soft), static_cast<double>(ready), static_cast<double>(off));
		if (IsRanged(w)) { continue; }
		// The colour of the cut.
		r.For(1.f); r.p.light = true; r.Step(); r.p.light = false; Tint cut{0.f, 0.f, 0.f, 0.f};
		for (int t = 0; t < 50; ++t) { r.Step(); const Tint c = r.Light(Mix(r.a, r.b, 0.6f), 160.f, Sheet::Streak); if (Sum(c) > Sum(cut)) { cut = c; } }
		CHECKM(Sum(cut) > 50.f && Alike(cut, a.trail) > 0.85f, "%s cuts in the wrong colour: %.2f of %.0f", name, static_cast<double>(Alike(cut, a.trail)), static_cast<double>(Sum(cut)));
		r.For(1.f);
	}
	std::printf("  %d weapons with colours of their own\n", n);
}

/** The habit of an idle hand and the lean before a blow, on the bare skeleton. */
void Bodies()
{
	for (int i = kBosses + 1; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		Accent& a = const_cast<Accent&>(SheetOf(w).accent);
		if (!a.own || IsRanged(w)) { continue; }
		const char* name = GetArm(w).name;
		const ArmHabit had = a.habit; const Vec3 lean = a.windup;
		CHECKM(had.takes > 0.f || Len(lean) > 5.f, "%s has neither a habit nor a lean of its own", name);
		CHECKM(had.takes <= 0.f || (had.every >= had.takes + 2.f && had.every < 20.f), "%s never rests: %.1f of %.1f", name, static_cast<double>(had.takes), static_cast<double>(had.every));
		CHECKM(Len(lean) < 40.f && std::fabs(had.turn.x) < 100.f && Len(had.lift) < 30.f, "%s asks too much of his back", name);
		PoseInput in; in.main = static_cast<Gear>(w); in.off = OffHandOf(w); in.hands = GetWeapon(w).hands;
		const auto Play = [&](float seconds, bool own, std::vector<Vec3>& tip) { a.habit = own ? had : ArmHabit(); a.windup = own ? lean : Vec3(); Animator an; an.Reset(Look::Ren); float steep = 0.f; for (float t = 0.f; t < seconds; t += 1.f / 30.f) { an.Tick(1.f / 30.f, in); if (in.move) { in.t += 1.f / 30.f; } Vec3 x, y; an.Blade(x, y); tip.push_back(y + an.World(Joint::Grip).m.y * 20.f); tip.push_back(an.World(Joint::Chest).m.z * 60.f); steep = std::max(steep, tip.size() > 3 ? Dist(tip.back(), tip[tip.size() - 3]) : 0.f); } a.habit = had; a.windup = lean; return steep; };
		if (had.takes > 0.f)
		{
			std::vector<Vec3> with, without; Play(had.every, true, with); Play(had.every, false, without);
			float most = 0.f; size_t first = with.size(); for (size_t k = 0; k < with.size(); ++k) { const float d = Dist(with[k], without[k]); most = std::max(most, d); if (d > 1.f && first == with.size()) { first = k; } }
			CHECKM(most > 6.f, "%s: nobody can see its habit (%.1f cm)", name, static_cast<double>(most));
			CHECKM(static_cast<float>(first / 2) / 30.f > had.every - had.takes - 0.2f, "%s fidgets at once", name);
		}
		if (Len(lean) > 5.f)
		{
			in.act = Act::Attack; in.move = &GetWeapon(w).light[0]; in.hold = in.move->total;
			std::vector<Vec3> with, without; in.t = 0.f; Play(in.move->total, true, with); in.t = 0.f; Play(in.move->total, false, without);
			float early = 0.f, late = 0.f; const float hit = in.move->strikes.empty() ? 0.2f : in.move->strikes[0].t0;
			for (size_t k = 0; k + 1 < with.size(); k += 2) { const float at = static_cast<float>(k / 2) / 30.f; float& m = at < hit ? early : late; m = std::max(m, Dist(with[k + 1], without[k + 1])); }
			CHECKM(early > 1.5f, "%s: nobody can see its lean (%.1f cm)", name, static_cast<double>(early)); CHECKM(late < std::max(8.f, early * 1.2f), "%s still leans when it strikes (%.1f against %.1f cm)", name, static_cast<double>(late), static_cast<double>(early));
		}
	}
}

void Ground(Stage& r)
{
	r.Own(Weapon::Millrace); r.For(0.5f);
	const Vec3 at = r.g.stride.pos + Vec3(300.f, 0.f, 0.f);
	const float before = Sum(r.Light(at, 220.f));
	{ MeleeCall c(r.d, r.quiet, Weapon::Millrace); c.Patch(at, 120.f, 3.f); c.Line(at + Vec3(0.f, -150.f, 0.f), at + Vec3(0.f, 150.f, 0.f), 30.f, 3.f); }
	r.For(0.4f); CHECKM(Sum(r.Light(at, 220.f)) > before + 300.f, "nobody sees what lies on the ground: %.0f", static_cast<double>(Sum(r.Light(at, 220.f))));
	r.For(4.f); CHECK(Sum(r.Light(at, 220.f)) < before + 30.f && r.d.marks.empty());
	// As much of it as there can be fits on the screen.
	{ MeleeCall c(r.d, r.quiet, Weapon::Millrace); for (int i = 0; i < 40; ++i) { c.Patch(at + YawDir(30.f * static_cast<float>(i)) * 200.f, 160.f, 2.f).shines = true; } } r.For(1.f); r.Light(at, 500.f);
	r.d.marks.clear();
}

/** In the game itself: what is kept, what the pages say, and what stands under the name. */
void Pages(Stage& r)
{
	Game& g = r.g;
	r.Own(Weapon::SealCutter); r.Mem().kept = 2; { Pad p; r.Tick(p); }
	const std::string save = g.SaveText(); CHECK(g.prog.mastery[static_cast<int>(Weapon::SealCutter)].kept == 2 && save.find("\"kept\"") != std::string::npos);
	{ Rig o; std::string err; CHECKM(o.g.LoadGame(save, "", err), "%s", err.c_str()); o.Run(0.3f); CHECK(o.d.memory[static_cast<int>(Weapon::SealCutter)].kept == 2); }
	Screens s; Prefs prefs; UiInput in;
	const auto Draw = [&] { for (int i = 0; i < 30; ++i) { s.Frame(0.033f, g, prefs, in, 16.f / 9.f, nullptr); s.wants.clear(); s.sounds.clear(); } };
	const auto Says = [&](const char* text) { std::string all; for (const Canvas::Cmd& c : s.canvas.cmds) { all += c.text + ' '; } return all.find(text) != std::string::npos; };
	const auto Ink_ = [&] { size_t n = 0; for (const Canvas::Cmd& c : s.canvas.cmds) { n += c.v.size(); } return n; };
	// A line under the name while it waits, and somebody behind a wall who is known.
	s.Home(Page::None); Draw(); const size_t plain = Ink_(); r.Wait(9.f); Draw(); const size_t waits = Ink_(); CHECKM(waits > plain, "%zu and %zu", plain, waits); r.Mem().armed = 0.f;
	r.d.foes.clear(); const int id = r.d.AddFoe(Foe::Halberdier, g.stride.pos + YawDir(g.lens.yaw) * 1800.f, 0.f, -1); Draw(); const size_t unknown = Ink_(); r.d.Find(id)->reveal = 9.f; Draw(); CHECKM(Ink_() > unknown, "%zu and %zu", unknown, Ink_()); r.d.foes.clear();
	// The page of a weapon says what it does, and whether it does it yet.
	g.prog.Grant(Weapon::Pendulum); g.prog.Grant(Weapon::Millrace);
	Weapon none = Weapon::Count; for (int i = kBosses + 1; i < kWeapons && none == Weapon::Count; ++i) { const Weapon w = static_cast<Weapon>(i); if (!IsRanged(w) && CoverOf(w).state == Cover::State::Missing) { none = w; } }
	for (const Weapon w : {Weapon::Pendulum, Weapon::Millrace, Weapon::CrownOfDust, none})
	{
		if (w == Weapon::Count) { continue; }
		g.prog.Grant(w); g.atShrine = "here"; g.prog.Equip(0, w); s.Home(Page::None); s.Open(Page::System); s.Open(Page::Gear); Draw(); s.Press(GetWeapon(w).name); Draw(); g.atShrine.clear();
		const std::string note = SignNote(w); CHECKM(Says(GetWeapon(w).name) && (note.empty() || Says(note.substr(0, 16).c_str())), "the page of %s does not say '%s'", GetArm(w).name, note.c_str());
		CHECKM((w == Weapon::Pendulum || w == Weapon::Millrace) == note.empty(), "%s: '%s'", GetArm(w).name, note.c_str());
	}
}
} // namespace

int main(int argc, char** argv)
{
	const int part = argc > 1 ? std::atoi(argv[1]) : -1;
	Stage r;
	for (int k = 0; k < 4; ++k) { if (part < 0 || part == k) { InHand(r, k, 4); } }
	if (part <= 0) { Bodies(); Ground(r); Pages(r); }
	return Done("arms_shown");
}
