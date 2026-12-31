// The ten skills of Torrent, with and without. Water, stone, wood and light have no cast of their own on this shore yet, so those four are put on the blade by hand.
#include "cases.h"
using namespace ab;

/** Pace of a foe over the next while, in cm/s. */
static float Pace(Case& c, int id, float seconds) { float way = 0.f, t = 0.f; for (; t < seconds; t += 1.f / 60.f) { way += Len2D(c.At(id).vel) / 60.f; c.Tick(); } return way / t; }

static void Parries()
{
	{ // Conductor: the parry primes one jump, from a dry foe, once.
		const auto r = Both<int>(Ability::Conductor, [](Case& c) { const int a = c.Put(Foe::Bulwark, 170.f), b = c.Put(Foe::Watchman, 420.f, 260.f); c.Cast(Element::Lightning, 0.6f); c.Parry(a); c.d.hero.elementCool[0] = 0.f; const int before = c.seen[Ev::Bolt]; c.in.lock = a; c.Cast(Element::Lightning, 0.1f); (void)b; return c.seen[Ev::Bolt] - before; });
		CHECKM(r.first == 1 && r.second == 2, "Conductor: %d bolts against %d", r.second, r.first);
		Case c({Ability::Conductor}); const int a = c.Put(Foe::Bulwark, 170.f); c.Put(Foe::Watchman, 420.f, 260.f); c.Cast(Element::Lightning, 0.6f); c.Parry(a); CHECK(c.d.knack.primed > 5.f && c.Saw(Ev::Art, "Conductor")); c.d.hero.elementCool[0] = 0.f; c.Cast(Element::Lightning, 0.6f); CHECK(c.d.knack.primed <= 0.f); c.d.hero.elementCool[0] = 0.f; const int n = c.seen[Ev::Bolt]; c.Cast(Element::Lightning, 0.1f); CHECKM(c.seen[Ev::Bolt] == n + 1, "the second bolt should stay with its foe");
		// With nothing on the blade, or with fire on it, a parry primes nothing.
		Case d({Ability::Conductor}); d.Parry(d.Put(Foe::Bulwark, 170.f)); CHECK(d.d.knack.primed <= 0.f); d.Charge(Element::Fire); d.d.hero.guard = 90.f; d.Parry(d.d.foes[0].id); CHECK(d.d.knack.primed <= 0.f); }
	{ // Crossdraft: an arrow from the left goes to the foe ahead.
		const auto r = Both<float>(Ability::Crossdraft, [](Case& c) { const int by = c.Put(Foe::Slinger, 0.f, 1200.f), to = c.Put(Foe::Dummy, 900.f, -200.f); c.Charge(Element::Wind); c.in.lock = to; const float hp = c.At(to).hp; c.d.hero.yaw = 45.f; c.Throw({0.f, 1000.f, 110.f}, by); for (int i = 0; i < 90; ++i) { bool near_ = false; for (const Shot& s : c.d.shots) { near_ = near_ || (!s.hero && Dist2D(s.pos, c.d.hero.pos) < 190.f); } c.in.guardHeld = near_ || (c.in.guardHeld && i % 20); c.Tick(); } CHECKM(c.seen[Ev::Parry] == 1, "the arrow was not parried: %d", c.seen[Ev::Parry]); return hp - c.At(to).hp; });
		CHECKM(r.first <= 0.f && r.second > 10.f, "Crossdraft: the target loses %.1f against %.1f", static_cast<double>(r.second), static_cast<double>(r.first)); }
	{ // Double Current: both on the next hit, and on that one only.
		const auto r = Both<int>(Ability::DoubleCurrent, [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); c.At(id).hp = c.At(id).maxHp = 900.f; c.Charge(Element::Fire); c.Parry(id); c.d.hero.guard = 90.f; c.At(id).burn = c.At(id).chill = 0.f; c.in.lock = -1; c.in.aimYaw = 180.f; c.Cast(Element::Frost, 0.45f); CHECK(c.At(id).chill <= 0.f); c.in.lock = id; c.in.light = true; c.Run(0.35f); const int both = (c.At(id).burn > 0.f ? 1 : 0) + (c.At(id).chill > 0.f ? 2 : 0); c.At(id).burn = c.At(id).chill = 0.f; c.Run(0.2f); c.in.light = true; c.Run(0.4f); CHECKM(c.At(id).burn <= 0.f && c.At(id).chill > 0.f, "the second hit should carry the last cast alone"); return both; });
		CHECKM(r.first == 2 && r.second == 3, "Double Current leaves %d against %d", r.second, r.first);
		// Not without the parry.
		Case c({Ability::DoubleCurrent}); c.Charge(Element::Fire); c.Cast(Element::Frost, 0.2f); CHECK(c.d.knack.second == Element::Count); }
}

static void Fires()
{
	{ // Heat Sink: another foe who steps on the place burns there. Cold, there is nothing to step on.
		const auto r = Both<float>(Ability::HeatSink, [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); c.At(id).guard = 1.f; c.Charge(Element::Fire); c.in.lock = id; c.in.light = true; c.Run(0.5f); CHECK(c.seen[Ev::GuardBreak] == 1); const int o = c.Put(Foe::Dummy, 260.f, 60.f); (void)o; const int before = c.Put(Foe::Bulwark, 170.f, -120.f); const float hp = c.At(before).hp; c.Run(2.4f); return hp - c.At(before).hp; });
		CHECKM(r.first <= 0.f && r.second > 6.f, "Heat Sink burns for %.1f against %.1f", static_cast<double>(r.second), static_cast<double>(r.first));
		Case c({Ability::HeatSink}); const int id = c.Put(Foe::Bulwark, 170.f); c.At(id).guard = 1.f; c.Charge(Element::Fire); c.in.lock = id; c.in.light = true; c.Run(0.5f); int embers = 0; for (const Prop& p : c.d.props) { embers += p.kind == PropKind::Ember ? 1 : 0; } CHECK(embers == 1); c.Run(4.2f); embers = 0; for (const Prop& p : c.d.props) { embers += p.kind == PropKind::Ember ? 1 : 0; } CHECKM(embers == 0, "an ember should not stay");
		Case f({Ability::HeatSink}); const int k = f.Put(Foe::Bulwark, 170.f); f.At(k).guard = 1.f; f.Charge(Element::Frost); f.in.lock = k; f.in.light = true; f.Run(0.5f); CHECK(f.seen[Ev::GuardBreak] == 1 && f.d.props.empty()); }
	{ // Tempering: in the steam a hunter loses her and an archer holds his arrow.
		const auto shots = [](Case& c) { const int id = c.Put(Foe::Slinger, 1000.f); c.Charge(Element::Fire); c.in.aimYaw = 180.f; c.Cast(Element::Frost, 0.05f); c.At(id).cool = 0.f; c.Run(2.8f); return c.seen[Ev::Telegraph]; };
		const auto r = Both<int>(Ability::Tempering, shots); CHECKM(r.first > 0 && r.second == 0, "Tempering: %d attacks against %d", r.second, r.first);
		Case s({Ability::Tempering}); const int id = s.Put(Foe::Watchman, 700.f, 0.f, false); s.At(id).yaw = 180.f; CHECK(s.d.Sees(s.At(id)) > 0.f); s.Charge(Element::Fire); s.in.aimYaw = 180.f; s.Cast(Element::Frost, 0.05f); CHECKM(s.d.Sees(s.At(id)) <= 0.f, "he still sees her"); s.Run(4.f); s.At(id).aware = false; s.At(id).pos = {700.f, 0.f, 0.f}; s.At(id).yaw = 180.f; CHECKM(s.d.Sees(s.At(id)) > 0.f, "the steam should be gone");
		// The other way round it is only cold and then warm.
		Case w({Ability::Tempering}); w.Charge(Element::Frost); w.Cast(Element::Fire, 0.05f); CHECK(!w.Saw(Ev::Art, "Tempering") && w.d.props.empty()); }
}

static void Grounds()
{
	{ // Rime: the foe behind the one she cut starts slowly. The one she cut is only chilled, as anyone would be.
		const auto r = Both<float>(Ability::Rime, [](Case& c) { const int a = c.Put(Foe::Dummy, 160.f), b = c.Put(Foe::Watchman, 1000.f, 300.f); c.Charge(Element::Frost); c.in.lock = a; c.At(b).act = Act::Stagger; c.At(b).hold = 0.45f; c.in.light = true; c.Run(0.46f); return Pace(c, b, 1.2f); });
		CHECKM(r.first > 100.f && r.second < r.first * 0.45f, "Rime: %.0f cm/s against %.0f", static_cast<double>(r.second), static_cast<double>(r.first));
		Case c({Ability::Rime}); const int a = c.Put(Foe::Dummy, 160.f), b = c.Put(Foe::Watchman, 900.f, 300.f), d = c.Put(Foe::Watchman, 1090.f, -300.f); c.Charge(Element::Frost); c.in.lock = a; c.in.light = true; c.Run(0.5f); CHECKM(c.Times(Ev::Art, "Rime") == 1 && (c.At(b).iced > 0.f) != (c.At(d).iced > 0.f), "one cut, one foe"); }
	{ // Fault Line: a heavy with stone on the blade, against a shield and against a coat. The road to it raises elemental impact a little, which the shatter of a chilled foe shows.
		const auto cut = [](Case& c, Foe k, Element e) { const int id = c.Put(k, 170.f); c.At(id).maxGuard = c.At(id).guard = 200.f; c.At(id).hp = c.At(id).maxHp = 900.f; c.Charge(e); c.in.lock = id; c.in.heavy = true; c.Run(0.75f); CHECK(c.seen[Ev::Hit] >= 1); return 200.f - c.At(id).guard; };
		const auto r = Both<float>(Ability::FaultLine, [&](Case& c) { return cut(c, Foe::Bulwark, Element::Stone); }); CHECKM(r.second > r.first + 60.f, "Fault Line takes %.0f guard against %.0f", static_cast<double>(r.second), static_cast<double>(r.first));
		const auto s = Both<float>(Ability::FaultLine, [&](Case& c) { return cut(c, Foe::Watchman, Element::Stone); }); CHECKM(std::fabs(s.first - s.second) < 1.f, "an unarmored foe gives %.0f and %.0f", static_cast<double>(s.first), static_cast<double>(s.second));
		const auto f = Both<float>(Ability::FaultLine, [&](Case& c) { return cut(c, Foe::Bulwark, Element::Frost); }); CHECKM(std::fabs(f.first - f.second) < 5.f, "with frost on the blade a shield gives %.1f and %.1f", static_cast<double>(f.first), static_cast<double>(f.second)); }
	{ // Briar Knot: two lesser foes stand, the third and the captain walk. Their arms are free.
		const auto r = Both<int>(Ability::BriarKnot, [](Case& c) { int n = 0; const int id[4] = {c.Put(Foe::Watchman, 500.f, 100.f), c.Put(Foe::Watchman, 560.f, -200.f), c.Put(Foe::Watchman, 860.f, 260.f), c.Put(Foe::Bulwark, 420.f, -60.f)}; c.At(id[3]).elite = true; c.Cast(Element::Wood, 0.1f); float way[4] = {}; for (int k = 0; k < 60; ++k) { for (int i = 0; i < 4; ++i) { way[i] += Len2D(c.At(id[i]).vel) / 60.f; } c.Tick(); } for (int i = 0; i < 4; ++i) { n += way[i] < 20.f ? 1 << i : 0; } return n; });
		CHECKM(r.first == 0 && r.second == 3, "Briar Knot holds %d against %d", r.second, r.first);
		Case c({Ability::BriarKnot}); const int id = c.Put(Foe::Watchman, 200.f); c.Cast(Element::Wood, 0.1f); CHECK(c.At(id).tied > 2.f); c.At(id).cool = 0.f; c.Run(1.0f); CHECKM(c.seen[Ev::Telegraph] > 0, "a snare should not hold his arms"); c.Run(2.f); CHECK(c.At(id).tied <= 0.f); }
	{ // Breakwater: one thrown weapon, not the next, and no spirit.
		const auto r = Both<float>(Ability::Breakwater, [](Case& c) { c.Cast(Element::Water, 0.5f); const float hp = c.d.hero.hp; c.Throw({900.f, 0.f, 110.f}); c.Run(0.9f); return hp - c.d.hero.hp; });
		CHECKM(r.first > 5.f && r.second <= 0.f, "Breakwater: she loses %.0f against %.0f", static_cast<double>(r.second), static_cast<double>(r.first));
		Case c({Ability::Breakwater}); c.Cast(Element::Water, 0.5f); c.Throw({900.f, 0.f, 110.f}); c.Run(0.8f); CHECK(c.Times(Ev::Deflect, "Breakwater") == 1); const float hp = c.d.hero.hp; c.Throw({900.f, 0.f, 110.f}); c.Run(0.8f); CHECKM(c.d.hero.hp < hp, "the sheet turns one, not two");
		Case g({Ability::Breakwater}); g.Cast(Element::Water, 0.5f); g.Throw({900.f, 0.f, 110.f}); g.d.shots.back().spirit = true; const float full = g.d.hero.hp; g.Run(0.8f); CHECKM(g.d.hero.hp < full, "a spirit goes through water"); }
	{ // Glass Eye: close, in the open, and only while the light lasts.
		const auto r = Both<bool>(Ability::GlassEye, [](Case& c) { const int id = c.Put(Foe::Veiled, 400.f, 0.f, false); c.At(id).yaw = 0.f; c.in.seen = 0.f; c.Charge(Element::Light); c.Run(0.3f); return c.At(id).reveal > 0.f; }); CHECK(!r.first && r.second);
		Case c({Ability::GlassEye}); const int far_ = c.Put(Foe::Veiled, 1200.f, 0.f, false), near_ = c.Put(Foe::Veiled, 0.f, 420.f, false), wall = c.Put(Foe::Veiled, -420.f, 0.f, false); for (const int id : {far_, near_, wall}) { c.At(id).yaw = DirYaw(c.At(id).pos); } c.world.walls.push_back({{-210.f, 0.f, 0.f}, 60.f}); c.in.seen = 0.f; c.Charge(Element::Light, 1.f); c.Run(0.3f); CHECK(c.At(far_).reveal <= 0.f && c.At(near_).reveal > 0.f && c.At(wall).reveal <= 0.f); CHECK(c.Times(Ev::Reveal, "Glass Eye") == 1); c.Run(2.4f); CHECKM(c.At(near_).reveal <= 0.f, "it should fade with the light"); }
}

/** The same through the keys of the whole game: cast, cast again, and the overlay keeps up. */
static void Played()
{
	Rig r; Begin(r); Give(r, Ability::Tempering); Give(r, Ability::DoubleCurrent);
	r.g.prog.elements = 0xFFu;
	r.Run(0.5f);
	const auto Choose = [&](Element e) { Pad w; w.wheel = 1; const float a = 45.f * static_cast<float>(e) * kDeg; w.pointX = std::sin(a) * 130.f; w.pointY = std::cos(a) * 130.f; r.Tick(w); r.Tick(); CHECKM(r.g.prog.element == e, "the wheel gave element %d", static_cast<int>(r.g.prog.element)); Pad p; p.cast = true; r.Tick(p); };
	Choose(Element::Fire); r.Run(0.6f); CHECK(r.d.hero.infused == Element::Fire && r.d.hero.infuse > 4.f);
	Choose(Element::Frost); r.Run(0.1f);
	int steam = 0; for (const Prop& p : r.d.props) { steam += p.kind == PropKind::Steam ? 1 : 0; }
	CHECKM(steam == 1, "%d clouds of steam", steam);
}

int main() { Parries(); Fires(); Grounds(); Played(); return Done("torrent"); }
