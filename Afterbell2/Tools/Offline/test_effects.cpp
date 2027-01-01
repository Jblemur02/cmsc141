// Every named ability, with and without the skill, so each one is shown to do what its text says.
#include "rig.h"
#include <functional>
#include <memory>
#include <initializer_list>
using namespace ab;
static std::string gJson;

struct Case : Bench
{
	Case(std::initializer_list<Ability> have)
	{
		std::string err;
		graph.Load(gJson, err);
		book.Bind(&graph);
		for (const Ability a : have) { for (const int i : book.CheapestRoute(graph.NodeOf(a), 12).order) { book.Buy(i, 12, 1); } }
		d.Reset(3); d.Bind(&book, &world); d.Rest();
		in.lock = -1;
	}
	int Put(Foe k, float x, float y = 0.f) { const int id = d.AddFoe(k, {x, y, 0.f}, DirYaw(Vec3(-x, -y, 0.f)), 1); d.Find(id)->aware = true; d.Find(id)->cool = 99.f; return id; }
	/** Makes a foe throw one chosen strike, landing `t0` seconds from now. */
	void Strikes(int id, uint16_t flags, float t0 = 0.5f, float damage = 20.f, float guard = 20.f, bool thrust = false)
	{
		Fighter* f = d.Find(id);
		moves.emplace_back(new ab::Move);
		ab::Move& m = *moves.back();
		m.id = "test"; m.total = t0 + 0.6f;
		Strike s;
		s.t0 = t0; s.t1 = t0 + 0.08f; s.shape = thrust ? Shape::Thrust : Shape::Arc; s.a0 = -70.f; s.a1 = 70.f; s.reach = 420.f; s.width = 90.f; s.damage = damage; s.guard = guard; s.push = 260.f; s.flags = flags;
		m.strikes = {s};
		f->act = Act::Attack; f->t = 0.f; f->hold = m.total; f->mv = &m; f->mvIndex = 0; f->serial = 90000u + static_cast<uint32_t>(moves.size());
	}
	void Parry(int id, uint16_t flags = SF_None, bool thrust = false, const Vec3& move = {}) { d.hero.yaw = DirYaw(d.Find(id)->pos - d.hero.pos); in.lock = id; in.guardHeld = false; Run(0.30f); Strikes(id, flags, 0.4f, 20.f, 20.f, thrust); Run(0.32f); in.guardHeld = true; in.move = move; Run(0.25f); in.guardHeld = false; in.move = {}; }
	void Light(int n) { for (int i = 0; i < n; ++i) { in.light = true; Run(0.32f); } }
	bool Saw(Ev e, const char* tag) const { for (const Event& x : log) { if (x.type == e && std::string(x.tag) == tag) { return true; } } return false; }
	int Count(Ev e, int a) const { int n = 0; for (const Event& x : log) { n += x.type == e && x.a == a ? 1 : 0; } return n; }
	std::vector<std::unique_ptr<ab::Move>> moves;
};
/** Runs the same scene twice and hands both results to the comparison. */
template <class R> static std::pair<R, R> Both(Ability a, const std::function<R(Case&)>& scene) { Case off({}), on({a}); CHECK(!off.book.Has(a) && on.book.Has(a)); const R x = scene(off), y = scene(on); return {x, y}; }

static void Blade()
{
	{ const auto r = Both<bool>(Ability::Crosswind, [](Case& c) { c.in.lock = c.Put(Foe::Dummy, 150.f); c.Light(1); c.in.move = {0.f, 1.f, 0.f}; c.in.dodge = true; c.Run(0.27f); c.in.move = {}; c.in.light = true; c.Run(0.4f); return c.Saw(Ev::Swing, "crosswind"); }); CHECKM(!r.first && r.second, "Crosswind %d %d", r.first, r.second); }
	{ // Last Word splits armor: extra guard damage when the release meets the flash.
		const auto r = Both<float>(Ability::LastWord, [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); c.in.lock = id; c.in.heavy = true; c.in.heavyHeld = true; c.Run(0.80f); c.in.heavyHeld = false; c.Run(0.8f); return c.d.Find(id)->guard; }); CHECKM(r.second < r.first - 5.f, "Last Word leaves guard %.0f against %.0f", r.second, r.first); }
	{ // Half Draw: a charging heavy drops into a low guard. Anybody can parry out of one, but only this holds when the key came too early for that.
		const auto r = Both<int>(Ability::HalfDraw, [](Case& c) { const int id = c.Put(Foe::Watchman, 170.f); c.in.lock = id; c.in.heavy = c.in.heavyHeld = true; c.Run(0.2f); c.Strikes(id, SF_None, 0.45f); c.Run(0.10f); c.in.guardHeld = true; c.Run(0.6f); return c.seen[Ev::Block]; }); CHECKM(r.first == 0 && r.second == 1, "Half Draw %d %d", r.first, r.second); }
	{ const auto r = Both<bool>(Ability::Turnstile, [](Case& c) { const int a = c.Put(Foe::Dummy, 160.f); c.Put(Foe::Dummy, -170.f); c.in.lock = a; c.Light(2); c.in.heavy = true; c.Run(0.1f); for (int i = 0; i < 80 && !c.Saw(Ev::Art, "Turnstile"); ++i) { c.in.light = true; c.Tick(); } return c.Saw(Ev::Art, "Turnstile"); }); CHECKM(!r.first && r.second, "Turnstile"); }
	{ const auto r = Both<bool>(Ability::LongMeasure, [](Case& c) { const int id = c.Put(Foe::Dummy, 700.f); c.in.lock = id; c.in.move = {0.2f, 1.f, 0.f}; c.in.dodge = true; c.Run(0.28f); c.in.move = {}; c.in.heavy = c.in.heavyHeld = true; c.Run(0.7f); return c.seen[Ev::Hit] > 0; }); CHECKM(!r.first && r.second, "Long Measure %d %d", r.first, r.second); }
	{ const auto r = Both<int>(Ability::RivenSteel, [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); c.in.lock = id; Fighter* f = c.d.Find(id); f->act = Act::GuardBroken; f->t = 0.f; f->hold = 3.f; c.in.heavy = true; c.Run(1.4f); return c.seen[Ev::Hit]; }); CHECKM(r.second == r.first + 1, "Riven Steel hits %d against %d", r.second, r.first); }
	{ const auto r = Both<bool>(Ability::DrawCut, [](Case& c) { c.in.lock = c.Put(Foe::Dummy, 400.f); c.in.sprinting = true; c.in.light = true; c.Run(0.1f); return c.Saw(Ev::Swing, "draw_cut"); }); CHECK(!r.first && r.second); }
	{ const auto r = Both<bool>(Ability::RisingEdge, [](Case& c) { const int id = c.Put(Foe::Watchman, 150.f); c.in.lock = id; c.Light(1); c.in.light = true; c.in.lightHeld = true; c.Run(0.9f); return c.d.Find(id)->act == Act::Lifted || c.Saw(Ev::Swing, "rising_edge"); }); CHECK(!r.first && r.second); }
	{ const auto r = Both<bool>(Ability::Rainfall, [](Case& c) { c.in.lock = c.Put(Foe::Dummy, 60.f); c.Jump(); c.Run(0.2f); c.in.heavy = true; c.Run(1.2f); return c.seen[Ev::Hit] > 0; }); CHECK(!r.first && r.second); }
	{ const auto r = Both<int>(Ability::QuietEnd, [](Case& c) { c.in.lock = c.Put(Foe::Dummy, 150.f); c.Light(3); c.Run(0.3f); c.in.sheathe = true; c.Run(1.4f); return c.seen[Ev::Hit]; }); CHECKM(r.second == r.first + 1, "Quiet End %d %d", r.first, r.second); }
}

static void Wards()
{
	{ const auto r = Both<bool>(Ability::ReturnStroke, [](Case& c) { const int id = c.Put(Foe::Watchman, 170.f); c.Parry(id); c.in.light = true; c.Run(0.2f); return c.Saw(Ev::Swing, "return_stroke"); }); CHECK(!r.first && r.second); }
	{ const auto r = Both<float>(Ability::IronRoot, [](Case& c) { const int id = c.Put(Foe::Watchman, 170.f); c.in.lock = id; c.in.guardHeld = true; c.Run(0.5f); c.Strikes(id, SF_None, 0.3f); c.Run(0.8f); return Len2D(c.d.hero.pos); }); CHECKM(r.first > 8.f && r.second < 1.f, "Iron Root slides %.1f against %.1f", r.second, r.first); }
	{ const auto r = Both<int>(Ability::Interception, [](Case& c) { const int id = c.Put(Foe::Slinger, 900.f); c.in.lock = id; c.d.Find(id)->cool = 0.f; c.d.Find(id)->maxHp = c.d.Find(id)->hp = 5000.f; for (int i = 0; i < 1200 && !c.seen[Ev::Deflect] && c.seen[Ev::Parry] < 2; ++i) { bool near_ = false; for (const Shot& s : c.d.shots) { near_ = near_ || (!s.hero && Dist2D(s.pos, c.d.hero.pos) < Len(s.vel) * 0.10f + 50.f); } c.in.guardHeld = near_; c.Tick(); } return c.seen[Ev::Deflect]; }); CHECKM(r.first == 0 && r.second > 0, "Interception %d %d", r.first, r.second); }
	{ // Slip Guard: a sidestep that keeps the guard up.
		const auto r = Both<bool>(Ability::SlipGuard, [](Case& c) { c.in.lock = c.Put(Foe::Watchman, 200.f); c.in.guardHeld = true; c.Run(0.4f); c.in.move = {0.f, 1.f, 0.f}; c.in.dodge = true; c.Run(0.15f); return c.d.hero.act == Act::Guard && std::fabs(c.d.hero.pos.y) > 30.f; }); CHECK(!r.first && r.second); }
	{ // Borrowed Force: the next heavy lands sooner after parrying a heavy. The riposte comes first and does not use it up.
		const auto r = Both<float>(Ability::BorrowedForce, [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); c.Parry(id, SF_Heavy); c.in.heavy = true; c.Run(0.75f); const int hits = c.seen[Ev::Hit]; c.in.heavy = true; float t = 0.f; while (c.seen[Ev::Hit] == hits && t < 3.f) { c.Tick(1.f / 120.f); t += 1.f / 120.f; } return t; }); CHECKM(r.second < r.first * 0.8f, "Borrowed Force %.2f s against %.2f s", r.second, r.first); }
	{ const auto r = Both<bool>(Ability::BellMetal, [](Case& c) { const int a = c.Put(Foe::Watchman, 170.f), b = c.Put(Foe::Watchman, 0.f, 190.f); const int far_ = c.Put(Foe::Watchman, -220.f, -100.f); c.Parry(a); c.Parry(b); return c.d.Find(far_)->act == Act::Stagger; }); CHECKM(!r.first && r.second, "Bell Metal %d %d", r.first, r.second); }
	{ const auto r = Both<bool>(Ability::LastThread, [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); c.in.lock = id; c.in.guardHeld = true; c.Run(0.4f); c.Strikes(id, SF_None, 0.2f, 10.f, 500.f); for (int i = 0; i < 60 && c.d.hero.act != Act::GuardBroken; ++i) { c.Tick(); } c.in.guardHeld = false; c.Run(0.05f); c.in.guardHeld = true; c.Run(0.05f); return c.d.hero.act == Act::Dodge; }); CHECK(!r.first && r.second); }
	{ // Shelter: a guarded ally takes nothing.
		const auto r = Both<float>(Ability::Shelter, [](Case& c) { const int id = c.Put(Foe::Bulwark, 260.f); c.d.allies.push_back({1, {60.f, 90.f, 0.f}, 60.f}); c.in.lock = id; c.in.guardHeld = true; c.Run(0.4f); c.Strikes(id, SF_None, 0.3f, 25.f, 10.f); c.Run(0.6f); return c.d.allies[0].hp; }); CHECKM(r.first < 40.f && r.second > 59.f, "Shelter leaves %.0f against %.0f", r.second, r.first); }
	{ const auto r = Both<float>(Ability::Redirection, [](Case& c) { const int id = c.Put(Foe::Halberdier, 170.f); const float y = c.d.Find(id)->yaw; c.Parry(id, SF_Thrust, true, {0.f, 1.f, 0.f}); return std::fabs(Wrap180(c.d.Find(id)->yaw - y)); }); CHECKM(r.first < 60.f && r.second > 120.f, "Redirection turns %.0f against %.0f", r.second, r.first); }
	{ const auto r = Both<int>(Ability::StillWater, [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); for (int i = 0; i < 3; ++i) { c.d.Find(id)->guard = 150.f; c.Parry(id); } int waves = 0; for (const Shot& s : c.d.shots) { waves += s.wave && s.hero ? 1 : 0; } return waves + c.seen[Ev::Wave]; }); CHECKM(r.first == 0 && r.second > 0, "Still Water %d %d", r.first, r.second); }
}

static void Echoes()
{
	const auto Pin = [](Case& c, float wait) { c.d.hero.charges = 2; c.in.echo = true; c.Run(wait); };
	{ const auto r = Both<float>(Ability::Aftertone, [&](Case& c) { c.in.lock = c.Put(Foe::Dummy, 300.f); c.d.hero.guard = 20.f; c.d.hero.guardDelay = 9.f; Pin(c, 0.8f); return c.d.hero.guard; }); CHECKM(r.second > r.first + 10.f, "Aftertone guard %.0f against %.0f", r.second, r.first); }
	{ const auto r = Both<float>(Ability::BlueShift, [](Case& c) { c.in.lock = c.Put(Foe::Dummy, 300.f); c.d.hero.charges = 1; c.in.echo = c.in.echoHeld = true; float t = 0.f; while (!c.seen[Ev::EchoHit] && t < 2.f) { c.Tick(); t += 1.f / 60.f; } return t; }); CHECKM(r.first < 0.4f && r.second > 0.9f && r.second < 1.2f, "Blue Shift echo after %.2f against %.2f", r.second, r.first); }
	{ const auto r = Both<int>(Ability::SplitBeat, [&](Case& c) { const int a = c.Put(Foe::Dummy, 300.f), b = c.Put(Foe::Dummy, 420.f, 160.f); c.in.lock = a; c.in.aimYaw = 15.f; Pin(c, 0.8f); return c.Count(Ev::EchoHit, b); }); CHECKM(r.first == 0 && r.second == 1, "Split Beat %d %d", r.first, r.second); }
	{ const auto r = Both<float>(Ability::Reprise, [&](Case& c) { c.in.lock = c.Put(Foe::Dummy, 300.f); Pin(c, 0.55f); c.in.dodge = true; c.Run(0.3f); return Dist2D(c.d.hero.pos, {}); }); CHECKM(r.first > 200.f && r.second < 60.f, "Reprise ends %.0f cm from home against %.0f", r.second, r.first); }
	{ // Mute Step: a grunt looks at the echo instead.
		const auto r = Both<bool>(Ability::MuteStep, [](Case& c) { c.Put(Foe::Watchman, 500.f); c.in.move = {0.f, 1.f, 0.f}; c.in.dodge = true; c.Run(0.5f); bool decoy = false; for (const Prop& p : c.d.props) { decoy = decoy || (p.kind == PropKind::Decoy && p.alive); } return decoy; }); CHECK(!r.first && r.second); }
	{ const auto r = Both<float>(Ability::ResonantGuard, [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); c.in.lock = id; c.d.hero.charges = 3; c.in.awaken = true; c.Run(0.8f); c.in.guardHeld = true; c.Run(0.4f); const float g = c.d.hero.guard; c.Strikes(id, SF_None, 0.2f, 20.f, 40.f); c.Run(0.35f); return g - c.d.hero.guard; }); CHECKM(r.first > 25.f && r.second < 1.f, "Resonant Guard costs %.0f against %.0f", r.second, r.first); }
	{ const auto r = Both<bool>(Ability::HighNote, [](Case& c) { c.in.lock = c.Put(Foe::Dummy, 300.f); c.d.hero.charges = 1; c.Jump(); c.Run(0.15f); c.in.echo = true; c.Run(0.5f); return c.seen[Ev::PincerStart] > 0; }); CHECK(!r.first && r.second); }
	{ const auto r = Both<float>(Ability::LongRest, [](Case& c) { const int id = c.Put(Foe::Watchman, 150.f); c.in.lock = id; c.d.hero.charges = 3; c.in.awaken = true; c.Run(0.8f); c.d.Find(id)->mark = 5.f; c.d.Find(id)->hp = 1.f; const float before = c.d.hero.awake; c.in.light = true; c.Run(0.5f); return before - c.d.hero.awake; }); CHECKM(r.second < r.first - 1.8f, "Long Rest spends %.1f s against %.1f s", r.second, r.first); }
	{ // Counterpoint: a heavy pressed as the two cuts land hurts posture much more. Too early, too late or hammered it is nothing.
		const auto Beat = [](float wait, int times, float gap) { return Both<float>(Ability::Counterpoint, [=](Case& c) { const int id = c.Put(Foe::Bulwark, 400.f); c.in.lock = id; c.d.hero.charges = 1; const float g = c.d.Find(id)->guard; c.in.echo = true; c.Run(wait); for (int i = 0; i < times; ++i) { c.in.heavy = true; c.Run(gap); } const float left = c.d.Find(id)->guard; return g - left; }); };
		const auto on = Beat(0.22f, 1, 0.15f), late = Beat(0.38f, 1, 0.05f), early = Beat(0.05f, 1, 0.32f), mash = Beat(0.02f, 4, 0.085f);
		// Once, and no more than once: a shield that has not been worn down before must still stand.
		CHECKM(on.second > on.first + 40.f && on.second < 110.f, "Counterpoint posture %.0f against %.0f", on.second, on.first);
		CHECKM(late.second > late.first + 40.f && late.second < 110.f, "just after the echo: %.0f against %.0f", late.second, late.first);
		CHECKM(std::fabs(early.second - early.first) < 6.f && std::fabs(mash.second - mash.first) < 6.f, "Counterpoint without the beat: early %.0f against %.0f, hammered %.0f against %.0f", early.second, early.first, mash.second, mash.first); }
	{ const auto r = Both<int>(Ability::FullChorus, [](Case& c) { c.in.lock = c.Put(Foe::Dummy, 150.f); c.d.hero.charges = 3; c.in.awaken = true; c.Run(0.8f); c.Light(3); c.Run(0.6f); const int h = c.seen[Ev::Hit]; c.in.awaken = true; c.Run(1.4f); return c.seen[Ev::Hit] - h; }); CHECKM(r.first == 0 && r.second == 3, "Full Chorus replays %d (without: %d)", r.second, r.first); }
}

static void Vigors()
{
	{ const auto r = Both<float>(Ability::SecondBreath, [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); c.d.hero.hp = 15.f; c.Parry(id); return c.d.hero.hp; }); CHECKM(r.first < 15.5f && r.second > 25.f, "Second Breath %.0f against %.0f", r.second, r.first); }
	{ const auto r = Both<float>(Ability::SteadyHand, [](Case& c) { c.d.hero.hp = 40.f; c.in.heal = true; c.Run(0.35f); c.in.heal = true; c.in.move = {1.f, 0.f, 0.f}; c.Run(0.5f); return c.d.hero.pos.x; }); CHECKM(r.first < 20.f && r.second > 100.f, "Steady Hand walks %.0f cm against %.0f", r.second, r.first); }
	{ const auto r = Both<int>(Ability::ClearMind, [](Case& c) { c.in.lock = c.Put(Foe::Dummy, 150.f); c.d.hero.fear = 3; c.Light(3); c.Run(0.4f); return c.d.hero.fear; }); CHECKM(r.first == 3 && r.second == 2, "Clear Mind %d %d", r.first, r.second); }
	{ const auto r = Both<bool>(Ability::LastCrossing, [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); c.in.lock = id; c.Strikes(id, SF_None, 0.2f, 999.f); c.Run(0.5f); return c.d.hero.act != Act::Dead; }); CHECK(!r.first && r.second); }
}

static void Spirits()
{
	const auto Cast = [](Case& c, Ability a, float wait) { c.d.hero.arts[0] = ArtIndex(a); c.in.art = 0; c.Run(wait); };
	{ Case c({Ability::Lantern}); const int id = c.Put(Foe::Veiled, 500.f); c.in.lock = id; Cast(c, Ability::Lantern, 0.8f); CHECK(c.d.Find(id)->mark > 0.f && c.d.hero.artCool[0] > 0.f); const float cool = c.d.hero.artCool[0]; Cast(c, Ability::Lantern, 0.2f); CHECK(c.seen[Ev::Deny] == 1 && c.d.hero.artCool[0] < cool); }
	{ Case c({Ability::Tether}); const int a = c.Put(Foe::Watchman, 300.f), b = c.Put(Foe::Watchman, 320.f, 260.f); c.in.lock = a; Cast(c, Ability::Tether, 0.9f); CHECKM(Dist2D(c.d.Find(a)->pos, c.d.Find(b)->pos) < 250.f, "tethered pair stands %.0f cm apart", Dist2D(c.d.Find(a)->pos, c.d.Find(b)->pos)); }
	{ Case c({Ability::DuskFan}); c.in.lock = c.Put(Foe::Dummy, 200.f); Cast(c, Ability::DuskFan, 0.8f); CHECK(c.seen[Ev::Hit] >= 1); }
	{ Case c({Ability::HollowShell}); Cast(c, Ability::HollowShell, 0.6f); bool d = false; for (const Prop& p : c.d.props) { d = d || p.kind == PropKind::Decoy; } CHECK(d); }
	{ Case c({Ability::SaltCircle}), n({}); float v[2]; int k = 0; for (Case* x : {&n, &c}) { if (x == &c) { Cast(c, Ability::SaltCircle, 0.6f); } Shot s; s.id = 77; s.pos = {600.f, 0.f, 100.f}; s.vel = {-1500.f, 0.f, 0.f}; s.damage = 5.f; x->d.shots.push_back(s); x->Run(0.20f); v[k++] = x->d.shots.empty() ? -1.f : 600.f - x->d.shots[0].pos.x; } CHECKM(v[1] > 0.f && v[1] < v[0] * 0.8f, "Salt Circle lets the shot fly %.0f cm against %.0f", v[1], v[0]); }
	{ Case c({Ability::Hush}); const int id = c.Put(Foe::Chanter, 500.f); c.in.lock = id; c.Strikes(id, SF_Chant | SF_Spirit, 1.2f); Cast(c, Ability::Hush, 0.6f); CHECKM(c.d.Find(id)->act != Act::Attack, "Hush leaves the chanter chanting"); }
	{ Case c({Ability::GraveLight}); const int id = c.Put(Foe::Dummy, 300.f); c.in.lock = id; c.d.Find(id)->mark = 9.f; c.d.hero.hp = 40.f; Cast(c, Ability::GraveLight, 0.7f); CHECK(c.d.hero.hp > 41.f && c.d.Find(id)->mark <= 0.f); }
	{ Case c({Ability::FallingStar}); c.in.lock = c.Put(Foe::Dummy, 700.f); c.Jump(); c.Run(0.2f); Cast(c, Ability::FallingStar, 1.4f); CHECK(c.seen[Ev::Hit] >= 1); }
	{ Case c({Ability::Chime}); const int a = c.Put(Foe::Dummy, 300.f), b = c.Put(Foe::Dummy, 300.f, 200.f); c.d.Find(a)->mark = c.d.Find(b)->mark = 9.f; Cast(c, Ability::Chime, 1.4f); CHECK(c.seen[Ev::Hit] >= 2 && c.d.Find(a)->mark <= 0.f && c.d.Find(b)->mark <= 0.f); }
	{ Case c({Ability::BlackSun}); const int id = c.Put(Foe::Watchman, 300.f); Cast(c, Ability::BlackSun, 0.5f); CHECK(c.d.Find(id)->act != Act::Suspended); c.d.hero.artCool[9] = 0.f; c.d.hero.charges = 3; Cast(c, Ability::BlackSun, 0.7f); CHECK(c.d.Find(id)->act == Act::Suspended && c.d.hero.charges == 0); c.Run(3.2f); CHECK(c.d.Find(id)->act != Act::Suspended); }
}

static void Awakenings()
{
	const auto Wake = [](Case& c, Weapon w) { c.d.hero.slots[0] = w; c.d.hero.charges = 3; c.in.awaken = true; c.Run(0.8f); CHECK(c.d.hero.Awake(w)); };
	{ // Wild Hunt: the heavy becomes a rush that can be steered and pins a small foe.
		Case c({}); const int id = c.Put(Foe::Watchman, 700.f); c.d.Find(id)->maxHp = c.d.Find(id)->hp = 900.f; c.in.lock = -1; Wake(c, Weapon::BriarSpear); c.in.lock = id; c.in.heavy = true; float top = 0.f; for (int i = 0; i < 150; ++i) { c.Tick(); if (c.d.hero.act == Act::Rush) { top = std::max(top, Len2D(c.d.hero.vel)); } } CHECKM(top > 1000.f && c.d.hero.pos.x > 500.f && c.seen[Ev::Hit] > 0, "rush %.0f to %.0f", top, c.d.hero.pos.x);
		Case s({}); Wake(s, Weapon::BriarSpear); s.in.heavy = true; for (int i = 0; i < 140; ++i) { s.in.move = {0.f, 1.f, 0.f}; s.Tick(); } CHECKM(std::fabs(s.d.hero.pos.y) > 150.f, "steering moves the rush %.0f cm aside", s.d.hero.pos.y); }
	{ Case c({}); const int id = c.Put(Foe::Veiled, 900.f); c.d.Find(id)->maxHp = c.d.Find(id)->hp = 900.f; Wake(c, Weapon::DustFans); c.in.lock = id; for (int i = 0; i < 3; ++i) { c.d.Find(id)->pos = {900.f, 0.f, 0.f}; c.in.light = true; c.Run(0.5f); } c.Run(0.6f); CHECKM(c.seen[Ev::Hit] >= 1 && c.d.Find(id)->reveal > 0.f, "Pale Veil hits %d", c.seen[Ev::Hit]); }
	{ Case c({}), p({}); int hits[2]; int k = 0; for (Case* x : {&p, &c}) { x->in.lock = x->Put(Foe::Dummy, 170.f); if (x == &c) { Wake(c, Weapon::RegentSwords); } else { x->d.hero.slots[0] = Weapon::RegentSwords; } x->in.light = true; x->Run(1.2f); hits[k++] = x->seen[Ev::Hit]; } CHECKM(hits[1] == hits[0] + 4, "Sixfold adds %d ghost cuts", hits[1] - hits[0]); }
	{ Case c({Ability::Rainfall}); c.in.lock = c.Put(Foe::Dummy, 240.f); Wake(c, Weapon::MasonStaff); c.in.heavy = true; c.Run(1.3f); bool pillar = false; for (const Prop& q : c.d.props) { pillar = pillar || (q.kind == PropKind::Pillar && q.alive); } CHECK(pillar); c.Jump(); c.Run(0.25f); c.in.heavy = true; c.Run(1.0f); CHECKM(c.Count(Ev::Trial, static_cast<int>(Weapon::MasonStaff)) >= 1, "no plunge from the pillar"); }
}

/** Abilities that live in the world rather than in a fight. */
static void Outside()
{
	const auto Give = [](Rig& r, Ability a) { r.g.prog.level = 200; for (int i = 0; i < 8; ++i) { r.g.prog.AwardBoss(static_cast<Boss>(i)); } CHECK(r.g.BuyRoute(r.g.graph.NodeOf(a))); };
	Rig r;
	r.g.NewGame(); r.g.SkipIntro();
	// Pursuit and the Lantern.
	r.Touch("hunter", Verb::Talk); r.Run(0.6f); CHECK(r.g.prints.empty());
	Give(r, Ability::Pursuit); r.Run(0.6f); CHECKM(r.g.prints.size() > 8, "%zu prints", r.g.prints.size());
	// Scavenger, only on the last charge.
	r.Teleport(OnLand(4.f, 128.f)); Give(r, Ability::Scavenger); r.g.duel.hero.heals = 3; r.Run(0.6f); CHECK(r.g.revealed.empty()); r.g.duel.hero.heals = 1; r.Run(0.6f); CHECK(!r.g.revealed.empty());
	// Kindling, on a rescue.
	Give(r, Ability::Kindling); r.g.duel.hero.heals = 2; r.d.invincible = true; r.Teleport(OnLand(-116.f, -164.f)); r.Run(0.5f); CHECK(r.g.duel.allies.size() == 1); CHECK(r.Clear(100.f)); r.Run(0.2f); CHECKM(r.g.prog.rescued.count("lost-weaver") == 1 && r.g.duel.hero.heals >= 3, "heals %d", r.g.duel.hero.heals); r.d.invincible = false;
	// Second Wind: a perfect roll makes the dodge ready again.
	for (const bool skill : {false, true})
	{
		if (skill) { Give(r, Ability::SecondWind); }
		r.Teleport(OnLand(0.f, 120.f)); r.Run(1.f);
		{ Pad p; p.dodge = true; p.move = {0.f, 1.f, 0.f}; r.Tick(p); r.Run(0.05f); }
		CHECK(!r.g.duel.DodgeReady());
		r.g.stride.pos.z += 150.f; r.g.stride.vel.z = -900.f; r.g.stride.grounded = false; r.g.stride.gait = Gait::Air;
		for (int i = 0; i < 20 && !r.g.stride.grounded; ++i) { Pad p; p.slide = r.g.stride.pos.z - World::Height(r.g.stride.pos.x, r.g.stride.pos.y) < 60.f; r.Tick(p); }
		r.Tick();
		CHECKM(r.g.duel.DodgeReady() == skill, "Second Wind %d", skill);
	}
	// Anchor: guard before landing, and the gust does not move you.
	r.g.NewGame(); r.g.SkipIntro();
	for (const bool skill : {false, true})
	{
		if (skill) { Give(r, Ability::Anchor); }
		r.g.duel.hero.push = {};
		r.Teleport(OnLand(0.f, 120.f)); r.Run(0.5f);
		r.g.stride.pos.z += 200.f; r.g.stride.grounded = false; r.g.stride.gait = Gait::Air;
		Pad p; p.guard = true;
		for (int i = 0; i < 90 && !r.g.stride.grounded; ++i) { r.Tick(p); }
		const Vec3 at = r.g.stride.pos;
		r.g.duel.hero.push = {900.f, 0.f, 0.f};
		for (int i = 0; i < 40; ++i) { r.Tick(p); }
		const float moved = Dist2D(r.g.stride.pos, at);
		CHECKM(skill ? moved < 45.f : moved > 80.f, "Anchor %d: shoved %.0f cm", skill, moved);
	}
}

int main()
{
	gJson = ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	Blade(); Wards(); Echoes(); Spirits(); Vigors(); Awakenings(); Outside();
	return Done("effects");
}
