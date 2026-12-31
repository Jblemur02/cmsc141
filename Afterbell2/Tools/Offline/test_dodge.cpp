// Getting out of the way: the dodge at the last moment, and the roll. First on the bench, one blow at a time, then in the whole game with the player's keys.
#include "ab/Cast.h"
#include "ab/Fx.h"
#include "ab/Screens.h"
#include "ab/Sound.h"
#include "rig.h"
#include "type.h"
using namespace ab;

static std::string gJson;
static float gStep = 1.f / 120.f;
static double D(float v) { return static_cast<double>(v); }
static Strike Round(float at, uint16_t flags = 0, float lasts = 0.05f) { Strike s; s.t0 = at; s.t1 = at + lasts; s.shape = Shape::Disc; s.reach = 1400.f; s.damage = 20.f; s.guard = 20.f; s.flags = flags; return s; }
static Move Blow(std::vector<Strike> strikes, float total = 1.4f) { Move m; m.id = "test"; m.clip = Clip::SlashR; m.total = total; m.strikes = std::move(strikes); return m; }

struct Ring : Bench
{
	uint32_t swings = 5000;
	explicit Ring(std::initializer_list<Ability> have = {})
	{
		std::string err;
		graph.Load(gJson, err); book.Bind(&graph);
		for (const Ability a : have) { for (const int i : book.CheapestRoute(graph.NodeOf(a), 12).order) { book.Buy(i, 12, 1); } }
		d.Reset(3); d.Bind(&book, &world); d.Rest();
		in.lock = -1;
	}
	int Put(Foe k, float x, float y = 0.f) { const int id = d.AddFoe(k, {x, y, 0.f}, 180.f, 1); Fighter& f = *d.Find(id); f.aware = true; f.cool = 99.f; return id; }
	/** The foe begins this blow now. */
	void Swings(int id, const ab::Move& m) { Fighter& f = *d.Find(id); f.act = Act::Attack; f.mv = &m; f.t = 0.f; f.hold = m.total; f.serial = ++swings; f.cool = 99.f; }
	void Go(float s) { Run(s, gStep); }
	int N(Ev e) const { const auto i = seen.find(e); return i == seen.end() ? 0 : i->second; }
	const Event* Last(Ev e) const { const Event* at = nullptr; for (const Event& x : log) { if (x.type == e) { at = &x; } } return at; }
	void Step(const Vec3& way = {0.f, 1.f, 0.f}) { in.dodge = true; in.move = way; Tick(gStep); in.move = {}; }
	void Roll(const Vec3& way = {0.f, 1.f, 0.f}) { in.roll = true; in.move = way; Tick(gStep); in.move = {}; }
};

/** A blow that reaches everywhere lands `lead` seconds after the press. */
static void Late(Ring& b, float lead, const Move& m, bool roll = false, Foe who = Foe::Watchman)
{
	const int id = b.Put(who, 170.f); b.in.lock = id;
	b.Swings(id, m);
	b.Go(m.FirstHit() - lead);
	if (roll) { b.Roll(); } else { b.Step(); }
	b.Go(std::max(lead, 0.f) + Tune().parryGrace + 0.06f);     // a blow without an answer is held for a moment
}

static void Window()
{
	const Move m = Blow({Round(0.5f)}), wild = Blow({Round(0.5f, SF_Unblockable | SF_Heavy)});
	for (const float dt : {1.f / 60.f, 1.f / 120.f})
	{
		gStep = dt;
		for (const bool roll : {false, true})
		{
			for (const float lead : {0.04f, 0.07f, 0.11f}) { Ring b; Late(b, lead, m, roll); CHECKM(b.N(Ev::PerfectDodge) == 1 && b.N(Ev::Dodged) == 1 && b.d.hero.hp >= 100.f, "%s %.2f s before it", roll ? "roll" : "step", D(lead)); }
			{ Ring b; Late(b, 0.155f, m, roll); CHECKM(b.N(Ev::PerfectDodge) == 0 && b.N(Ev::Dodged) == 1 && b.d.hero.hp >= 100.f, "%s 0.155 s before it is only a dodge", roll ? "roll" : "step"); }
			{ Ring b; Late(b, -0.05f, m, roll); CHECKM(b.N(Ev::PerfectDodge) == 1 && b.N(Ev::HeroHit) == 0 && b.d.hero.hp >= 100.f, "%s 0.05 s after it still counts", roll ? "roll" : "step"); }
			{ Ring b; Late(b, -0.14f, m, roll); CHECKM(b.N(Ev::PerfectDodge) == 0 && b.N(Ev::HeroHit) == 1 && b.d.hero.hp < 100.f, "%s 0.14 s after it is too late", roll ? "roll" : "step"); }
		}
		{ Ring b; Late(b, 0.25f, m); CHECKM(b.N(Ev::PerfectDodge) == 0 && b.N(Ev::HeroHit) == 1, "a step far too early does not help"); }
	}
	gStep = 1.f / 120.f;
	{ // A blow no guard can hold.
		Ring g; const int id = g.Put(Foe::Watchman, 170.f); g.in.lock = id; g.in.guardHeld = true; g.Swings(id, wild); g.Go(0.6f);
		Ring b; Late(b, 0.08f, wild);
		CHECKM(g.d.hero.hp < 100.f && b.d.hero.hp >= 100.f && b.N(Ev::PerfectDodge) == 1 && g.N(Ev::Parry) == 0, "guard %.0f, dodge %.0f", D(g.d.hero.hp), D(b.d.hero.hp));
	}
	{ // He is out of its reach before the blade is there. It would have landed, and counts. One he had never been in the way of does not.
		for (const float far : {0.f, 400.f})
		{
			Move cut = Blow({Round(0.5f)}); cut.strikes[0].reach = 190.f;
			Ring b; const int id = b.Put(Foe::Watchman, 170.f + far); b.Swings(id, cut); b.Go(0.40f); b.Step({-1.f, 0.f, 0.f}); b.Go(0.2f);
			CHECKM(b.N(Ev::PerfectDodge) == (far > 0.f ? 0 : 1), "a blow %.0f cm short of him", D(far));
		}
	}
	{ // Still untouchable a moment longer, and it is over after that.
		for (const float after : {0.22f, 0.40f})
		{
			Ring b; Late(b, 0.05f, m);
			const float left = b.d.hero.invuln; b.Go(after - 0.06f); const float hp = b.d.hero.hp; const bool safe = b.d.hero.invuln > 0.f;
			CHECKM(left > 0.20f && hp >= 100.f && safe == (after < 0.3f), "%.2f s later: %.2f s left, safe %d", D(after), D(b.d.hero.invuln), safe);
		}
	}
	{ // Some guard comes back, and less than a parry gives.
		Ring b; b.d.hero.guard = 30.f; Late(b, 0.07f, m); const float step = b.d.hero.guard;
		Ring c; c.d.hero.guard = 30.f; const int id = c.Put(Foe::Watchman, 170.f); c.in.lock = id; c.Swings(id, m); c.Go(0.43f); c.in.guardHeld = true; c.Go(0.13f);
		CHECKM(c.N(Ev::Parry) == 1 && step > 45.f && step < c.d.hero.guard - 5.f, "dodge %.0f, parry %.0f", D(step), D(c.d.hero.guard));
	}
}

/** Seconds for which this foe's time ran at less than half speed, and how fast it went in the first half second. */
static void Slowness(Ring& b, int id, float& lasted, float& pace, float& run)
{
	const float t0 = b.d.Find(id)->t; const Vec3 from = b.d.hero.pos;
	lasted = 0.f; pace = run = 0.f;
	b.in.move = {0.f, 1.f, 0.f};
	for (float t = 0.f; t < 1.6f; t += gStep)
	{
		const float was = b.d.Find(id)->t;
		b.Tick(gStep);
		if (b.d.Find(id)->t - was < gStep * 0.5f) { lasted += gStep; }
		if (t < 0.35f && t + gStep >= 0.35f) { pace = (b.d.Find(id)->t - t0) / 0.35f; }
	}
	run = Dist2D(b.d.hero.pos, from);
	b.in.move = {};
}

static void Slow()
{
	const Move m = Blow({Round(0.5f)}, 9.f), idle = Blow({Round(8.f)}, 9.f);
	float lasted = 0.f, pace = 0.f, run = 0.f, plain = 0.f, normal = 0.f, runs = 0.f;
	{ // One who looks on is as slow as the one who struck.
		Ring b; const int other = b.Put(Foe::Watchman, -600.f); b.Swings(other, idle); Late(b, 0.07f, m);
		CHECKM(b.d.LagLeft() > 0.5f, "%.2f", D(b.d.LagLeft())); Slowness(b, other, lasted, pace, run);
		Ring c; const int one = c.Put(Foe::Watchman, -600.f); c.Swings(one, idle); Late(c, 0.155f, m); Slowness(c, one, plain, normal, runs);
		CHECKM(pace > 0.2f && pace < 0.32f && normal > 0.95f, "they go at %.2f of their speed, otherwise %.2f", D(pace), D(normal));
		CHECKM(lasted > 0.62f && lasted < 0.85f && plain < 0.02f, "for %.2f s", D(lasted));
		CHECKM(std::fabs(run - runs) < 40.f && run > 400.f, "Ren runs %.0f cm, otherwise %.0f", D(run), D(runs));
	}
	{ // His own cut takes as long as ever.
		float took[2] = {0.f, 0.f};
		for (int k = 0; k < 2; ++k)
		{
			Ring b; Late(b, k ? 0.07f : 0.155f, m); b.d.ClearFoes(); b.Go(k ? 0.f : 0.3f); b.in.light = true; b.Tick(gStep); b.Tick(gStep);
			while (b.d.hero.act == Act::Attack && took[k] < 3.f) { b.Tick(gStep); took[k] += gStep; }
		}
		CHECKM(took[0] > 0.2f && std::fabs(took[0] - took[1]) < 0.02f, "a cut takes %.3f s, slow %.3f", D(took[0]), D(took[1]));
	}
	{ // A guardian is slow for a shorter time.
		Ring b; b.d.StartBoss(Boss::Bellkeeper, {250.f, 0.f, 0.f}, 180.f, {}, 1500.f, false);
		const int id = b.d.boss.fighter; b.d.Find(id)->aware = true; b.Swings(id, m); b.Go(0.43f); b.Step(); b.Go(0.13f);
		CHECK(b.N(Ev::PerfectDodge) == 1);
		float boss = 0.f, way = 0.f; Slowness(b, id, boss, pace, way);
		CHECKM(boss > 0.32f && boss < 0.55f && boss < lasted - 0.15f && pace < 0.40f, "%.2f s at %.2f", D(boss), D(pace));
	}
	{ // Dead stop for nobody: the blow stops, his feet do not. Shots hang in the air as well.
		Ring b; const int far = b.Put(Foe::Slinger, 2600.f); const int id = b.Put(Foe::Watchman, 170.f);
		Move shot = Blow({Round(0.35f)}); Strike& s = shot.strikes[0]; s.shape = Shape::Shot; s.shots = 1; s.speed = 1200.f; s.t1 = 0.36f;
		b.in.lock = id; b.Swings(far, shot); b.Swings(id, m); b.Go(0.43f);
		CHECK(b.d.shots.size() == 1);
		const auto Speed = [&] { if (b.d.shots.empty()) { return 0.f; } const Vec3 was = b.d.shots[0].pos; b.Tick(gStep); return b.d.shots.empty() ? 0.f : Dist(was, b.d.shots[0].pos) / gStep; };
		const float before = Speed(); b.Step(); b.Go(0.2f); const float after = Speed();
		CHECKM(b.N(Ev::PerfectDodge) == 1 && before > 1000.f && after > 100.f && after < before * 0.35f, "a shot flies at %.0f, then at %.0f", D(before), D(after));
	}
}

static void Shots()
{
	for (const float lead : {0.07f, 0.30f, -1.f})
	{
		// Three at once out of one sling. They are one blow.
		Ring b; const int id = b.Put(Foe::Slinger, 700.f); b.in.lock = id;
		Move volley = Blow({Round(0.3f)}); Strike& s = volley.strikes[0]; s.shape = Shape::Shot; s.shots = 3; s.spread = 3.f; s.speed = 1500.f; s.t1 = 0.31f;
		b.Swings(id, volley);
		for (int k = 0; k < 400; ++k)
		{
			float near = 9.f; for (const Shot& q : b.d.shots) { if (!q.hero) { near = std::min(near, (Dist2D(q.pos, b.d.hero.pos) - q.radius - b.d.hero.radius) / 1500.f); } }
			if (lead > 0.f && near < lead) { b.Step(lead < 0.13f ? Vec3(-1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f)); b.Go(0.5f); break; }
			b.Tick(gStep);
		}
		const int want = lead > 0.f && lead < 0.13f ? 1 : 0;
		CHECKM(b.N(Ev::PerfectDodge) == want && (b.d.hero.hp >= 100.f) == (lead > 0.f), "%.3f s before a volley: %d perfect, health %.0f", D(lead), b.N(Ev::PerfectDodge), D(b.d.hero.hp));
		if (want) { CHECK(b.Last(Ev::PerfectDodge)->b == 1); }
	}
}

static void Counter()
{
	const Move m = Blow({Round(0.5f)}, 0.62f);
	struct Bite { float hp[2] = {0.f, 0.f}, guard = 0.f; int answers = 0; };
	const auto Cut = [&](float lead, float wait, bool roll) {
		Ring b; const int who = b.Put(Foe::Watchman, -170.f);
		b.Swings(who, m); b.Go(0.5f - lead); if (roll) { b.Roll(); } else { b.Step(); }
		b.Go(lead + 0.02f); b.d.ClearFoes();
		const int target = b.Put(Foe::Dummy, b.d.hero.pos.x + 140.f, b.d.hero.pos.y); Fighter& f = *b.d.Find(target); f.hp = f.maxHp = 5000.f; f.guard = f.maxGuard = 5000.f;
		b.in.lock = target; b.Go(wait);
		f.pos = b.d.hero.pos + Vec3(140.f, 0.f, 0.f);
		Bite out;
		for (int k = 0; k < 2; ++k)
		{
			const float guard = b.d.Find(target)->guard; b.log.clear();
			b.d.hero.combo = 0; b.in.light = true;
			for (float t = 0.f; t < 0.7f; t += gStep) { b.Tick(gStep); if (Fighter* q = b.d.Find(target)) { q->pos = b.d.hero.pos + Vec3(140.f, 0.f, 0.f); } }
			b.d.hero.combo = 0; b.d.hero.comboT = 9.f;
			for (const Event& e : b.log) { if (e.type == Ev::Hit && e.a == target) { out.hp[k] += e.v; } } if (!k) { out.guard = guard - b.d.Find(target)->guard; }
		}
		out.answers = b.N(Ev::Answer);
		return out;
	};
	const Bite plain = Cut(0.155f, 0.30f, false), good = Cut(0.07f, 0.f, false), late = Cut(0.07f, 1.7f, false), rolled = Cut(0.07f, 0.f, true);
	CHECKM(plain.hp[0] > 1.f && std::fabs(good.hp[0] / plain.hp[0] - 1.5f) < 0.06f, "a cut takes %.1f, the counter %.1f", D(plain.hp[0]), D(good.hp[0]));
	CHECKM(plain.guard > 1.f && std::fabs(good.guard / plain.guard - 1.5f) < 0.06f, "guard %.1f, the counter %.1f", D(plain.guard), D(good.guard));
	CHECKM(std::fabs(good.hp[1] - plain.hp[1]) < 0.1f * plain.hp[1], "the second cut takes %.1f, otherwise %.1f", D(good.hp[1]), D(plain.hp[1]));
	CHECKM(std::fabs(late.hp[0] - plain.hp[0]) < 0.1f, "after 1.7 s it takes %.1f", D(late.hp[0]));
	CHECKM(std::fabs(rolled.hp[0] - good.hp[0]) < 0.1f, "out of a roll %.1f", D(rolled.hp[0]));
	CHECKM(plain.answers == 0 && late.answers == 0 && good.answers == 1 && rolled.answers == 1, "%d %d %d %d", plain.answers, late.answers, good.answers, rolled.answers);
	{ // He can strike out of it at once, and out of a plain step he cannot. He can also step again.
		for (const float lead : {0.07f, 0.155f})
		{
			Ring b; Late(b, lead, m); b.in.light = true; b.Tick(gStep); b.Tick(gStep);
			CHECKM((b.d.hero.act == Act::Attack) == (lead < 0.13f), "%.3f: act %d", D(lead), static_cast<int>(b.d.hero.act));
			Ring c; Late(c, lead, m); c.in.move = {0.f, 1.f, 0.f}; c.in.guardHeld = true; c.Tick(gStep); c.Tick(gStep); CHECK((c.d.hero.act == Act::Guard) == (lead < 0.13f));
		}
		Ring b; Late(b, 0.07f, m); b.Go(0.31f); b.Step(); CHECKM(b.d.hero.act == Act::Dodge && b.d.hero.t < 0.03f, "a step 0.45 s after the last: act %d", static_cast<int>(b.d.hero.act));
	}
}

static void Once()
{
	{ // A blow that goes on for a while, and two presses inside it.
		const Move m = Blow({Round(0.5f, 0, 0.5f)}); Ring b; Late(b, 0.06f, m); b.Go(0.10f); b.Step(); b.Go(0.5f);
		CHECKM(b.N(Ev::PerfectDodge) == 1, "%d", b.N(Ev::PerfectDodge));
	}
	{ // Two of them strike together.
		const Move m = Blow({Round(0.5f)}); Ring b; const int other = b.Put(Foe::Watchman, -170.f); b.Swings(other, m); Late(b, 0.07f, m); b.Go(0.3f);
		CHECKM(b.N(Ev::PerfectDodge) == 1 && b.d.hero.hp >= 100.f, "%d", b.N(Ev::PerfectDodge));
	}
	{ // The next blow is another matter.
		const Move m = Blow({Round(0.5f)}, 0.7f); Ring b; Late(b, 0.07f, m); b.Go(1.4f); const int id = b.d.foes[0].id;
		b.Swings(id, m); b.Go(0.43f); b.Step(); b.Go(0.2f); CHECKM(b.N(Ev::PerfectDodge) == 2, "%d", b.N(Ev::PerfectDodge));
	}
	const Move m = Blow({Round(0.5f)});
	{ // Untouchable for another reason.
		Ring b; const int id = b.Put(Foe::Watchman, 170.f); b.in.lock = id; b.d.hero.charges = 3; b.Swings(id, m); b.Go(0.43f); b.in.awaken = true; b.Go(0.15f);
		CHECKM(b.N(Ev::AwakenStart) == 1 && b.N(Ev::Dodged) == 1 && b.N(Ev::PerfectDodge) == 0 && b.d.LagLeft() <= 0.f, "awakening: %d dodged, %d perfect", b.N(Ev::Dodged), b.N(Ev::PerfectDodge));
	}
	{
		Ring b({Ability::SlipGuard}); const int id = b.Put(Foe::Watchman, 170.f); b.in.lock = id; b.in.guardHeld = true; b.Swings(id, m); b.Go(0.43f); b.Step(); b.Go(0.15f);
		CHECKM(b.d.hero.act == Act::Guard && b.N(Ev::PerfectDodge) == 0, "slipping with the guard up: act %d, %d perfect", static_cast<int>(b.d.hero.act), b.N(Ev::PerfectDodge));
	}
}

static void Rolls()
{
	const float span = Tune().rollTime + Tune().rollRest;
	for (const float at : {0.05f, 0.30f, 0.45f})
	{
		const Move m = Blow({Round(0.6f)}); Ring b; const int id = b.Put(Foe::Watchman, 170.f); b.in.lock = id; b.Swings(id, m); b.Go(0.6f - at); b.Roll(); b.Go(at + 0.04f + Tune().parryGrace);
		CHECKM((b.d.hero.hp >= 100.f) == (at < 0.4f), "a blow %.2f s into the roll leaves him %.0f", D(at), D(b.d.hero.hp));
	}
	for (const Vec3 way : {Vec3(1.f, 0.f, 0.f), Vec3(0.f, 1.f, 0.f), Vec3(-1.f, 0.f, 0.f), Vec3(0.f, -1.f, 0.f), Vec3()})
	{ // As far in every direction, and forward when no way is held.
		Ring b; b.d.hero.yaw = 0.f; b.Roll(way); CHECK(b.d.hero.act == Act::Roll && b.N(Ev::Tumble) == 1);
		float t = gStep; while (b.d.hero.act == Act::Roll && t < 3.f) { b.Tick(gStep); t += gStep; }
		const Vec3 want = Len2D(way) > 0.f ? way : Vec3(1.f, 0.f, 0.f);
		CHECKM(std::fabs(Dot(b.d.hero.pos, want) - 620.f) < 15.f && Dist2D(b.d.hero.pos, want * Dot(b.d.hero.pos, want)) < 3.f && std::fabs(t - span) < 0.03f, "%.0f cm in %.2f s", D(Dot(b.d.hero.pos, want)), D(t));
	}
	{ // The step goes less far, and is over sooner.
		Ring b; b.Step(); b.Go(0.8f); CHECKM(b.d.hero.pos.y > 300.f && b.d.hero.pos.y < 480.f && b.N(Ev::Tumble) == 0, "%.0f cm", D(b.d.hero.pos.y));
	}
	{ // He strikes the moment his feet are down, not before, and does not guard before either.
		Ring b; b.Roll(); b.Go(0.35f); b.in.light = true; float t = 0.35f + gStep; while (b.d.hero.act != Act::Attack && t < 2.f) { b.Tick(gStep); t += gStep; }
		CHECKM(t > span - 0.02f && t < span + 0.04f, "a cut asked for at 0.35 s comes at %.2f", D(t));
		Ring c; c.Roll(); c.in.guardHeld = true; t = gStep; while (c.d.hero.act != Act::Guard && t < 2.f) { c.Tick(gStep); t += gStep; }
		CHECKM(t > span - 0.02f && t < span + 0.04f, "the guard is up at %.2f", D(t));
	}
	{ // One after the other they get worse, and a breath mends it.
		Ring b; float safe[4] = {}, took[4] = {};
		for (int k = 0; k < 4; ++k)
		{
			if (k == 3) { b.Go(1.2f); }
			b.Roll(k % 2 ? Vec3(0.f, -1.f, 0.f) : Vec3(0.f, 1.f, 0.f));
			while (b.d.hero.act == Act::Roll && took[k] < 3.f) { b.Tick(gStep); took[k] += gStep; if (b.d.hero.invuln > 0.f) { safe[k] = took[k]; } }
		}
		CHECKM(std::fabs(safe[0] - 0.42f) < 0.03f && std::fabs(safe[1] - 0.30f) < 0.03f && std::fabs(safe[2] - 0.20f) < 0.03f && std::fabs(safe[3] - 0.42f) < 0.03f, "safe for %.2f %.2f %.2f, rested %.2f", D(safe[0]), D(safe[1]), D(safe[2]), D(safe[3]));
		CHECKM(took[1] > took[0] + 0.07f && took[2] > took[1] + 0.07f && std::fabs(took[3] - took[0]) < 0.02f, "%.2f %.2f %.2f, rested %.2f", D(took[0]), D(took[1]), D(took[2]), D(took[3]));
		CHECK(b.Last(Ev::Tumble)->b == 0);
	}
	for (const float gap : {0.05f, 0.15f, 0.30f, 0.45f, 0.9f})
	{ // The same key twice. After a while it is a step again.
		Ring b; b.Step(); b.Go(gap - gStep); b.Step(); b.Go(0.14f);
		CHECKM(b.N(Ev::Tumble) == (gap < 0.5f ? 1 : 0) && b.d.hero.act == (gap < 0.5f ? Act::Roll : Act::Dodge), "pressed again after %.2f s: act %d", D(gap), static_cast<int>(b.d.hero.act));
	}
	{ // Out of a sprint.
		Ring b; b.in.sprinting = true; b.Step(); CHECK(b.d.hero.act == Act::Roll);
	}
	{ // He does not roll where he would fall.
		struct Pier : FlatWorld { float Ground(const Vec3& from, float drop) const override { return from.y > 300.f ? -1e9f : FlatWorld::Ground(from, drop); } } pier;
		Ring b; b.d.Bind(&b.book, &pier); b.Roll(); b.Go(1.f); CHECKM(b.d.hero.pos.y > 180.f && b.d.hero.pos.y < 300.f, "%.0f cm on a pier of 300", D(b.d.hero.pos.y));
	}
	{ // In the air it is not for him.
		Ring b; b.Jump(); b.Go(0.1f); b.Roll(); CHECK(b.d.hero.act != Act::Roll);
	}
}

/** With the figure on screen: no foot in the ground, no jump from one frame to the next, and on his feet at the end. */
static void Figures()
{
	for (const float way : {0.f, 90.f, 180.f, -90.f})
	{
		Ring b; b.d.hero.yaw = 0.f; Animator a; a.Reset(Look::Ren); Stride legs; legs.grounded = true;
		const auto Pose = [&] { legs.pos = b.d.hero.pos; legs.yaw = b.d.hero.yaw; legs.vel = {}; PoseInput p = PoseOf(b.d.hero, legs); p.vel = b.d.hero.vel; return p; };
		for (int k = 0; k < 40; ++k) { b.Tick(1.f / 60.f); a.Tick(1.f / 60.f, Pose()); }
		std::array<Vec3, kJoints> was; float most = 0.f, low = 0.f, head = 1e9f, end = 0.f, still = 0.f;
		const auto Rel = [&](int j) { return a.joints[static_cast<size_t>(j)].pos; };
		std::array<Vec3, kJoints> stood; for (int j = 0; j < kMainBones; ++j) { was[static_cast<size_t>(j)] = stood[static_cast<size_t>(j)] = Rel(j); }
		b.in.roll = true; b.in.move = YawDir(way);
		for (int k = 0; k < 70; ++k)
		{
			b.Tick(1.f / 60.f); b.in.move = {}; a.Tick(1.f / 60.f, Pose());
			for (int j = 0; j < kMainBones; ++j) { const Vec3 p = Rel(j); most = std::max(most, Dist(p, was[static_cast<size_t>(j)])); low = std::min(low, p.z); was[static_cast<size_t>(j)] = p; }
			head = std::min(head, Rel(static_cast<int>(Joint::Head)).z);
		}
		for (int j = 0; j < kMainBones; ++j) { end = std::max(end, std::fabs(Rel(j).z - stood[static_cast<size_t>(j)].z)); }
		still = std::max(Rel(static_cast<int>(Joint::FootL)).z, Rel(static_cast<int>(Joint::FootR)).z);
		CHECKM(low > -1.f && head < 60.f, "%.0f degrees: lowest joint %.1f, head down to %.0f", D(way), D(low), D(head));
		CHECKM(most < 34.f, "%.0f degrees: a joint moves %.0f cm in one frame", D(way), D(most));
		CHECKM(end < 6.f && still < 16.f, "%.0f degrees: ends %.1f cm off, feet at %.1f", D(way), D(end), D(still));
	}
}

struct Play : Rig
{
	Prefs prefs; Controls controls; Hands hands; Cast cast; Effects fx;
	/** On an open, level stretch of road, looking along it. */
	Play()
	{
		g.NewGame(); g.SkipIntro();
		for (const Ability a : {Ability::ThreadStep}) { for (const int i : g.book.CheapestRoute(g.graph.NodeOf(a), 12).order) { g.book.Buy(i, 12, 1); } }
		for (const std::vector<Vec3>& line : world.roads)
		{
			for (size_t i = 0; i + 1 < line.size(); ++i)
			{
				const Vec3 way = Norm(Flat(line[i + 1] - line[i])); const Vec3 a = OnLand(line[i].x / kM, line[i].y / kM); bool open = true;
				for (int k = -8; k < 24 && open; ++k)
				{
					const Vec3 q = a + way * (100.f * static_cast<float>(k)); const float z = world.Ground(q + Vec3(0.f, 0.f, 110.f), 220.f);
					open = z > -1e8f && std::fabs(z - a.z) < 45.f && world.Free({q.x, q.y, z + 30.f}, 70.f, 150.f);
				}
				if (!open) { continue; }
				Teleport(a, DirYaw(way)); g.duel.ClearFoes(); for (int k = 0; k < 20; ++k) { Tick(); }
				if (!g.duel.foes.empty()) { continue; }
				g.lens.yaw = DirYaw(way); return;
			}
		}
		CHECKM(false, "no open road");
	}
	int Quads() { fx.Build(g.lens.eye, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, g); size_t n = 0; for (const auto& q : fx.quads) { n += q.size(); } return static_cast<int>(n / 4); }
	/** One frame with these keys down, through the player's own settings. */
	void Keys(std::initializer_list<Bind> down, float ahead = 1.f)
	{
		for (bool& b : hands.down) { b = false; }
		for (bool& b : hands.hit) { b = false; }
		for (const Bind k : down) { hands.down[static_cast<int>(k)] = hands.hit[static_cast<int>(k)] = true; }
		hands.moveY = ahead;
		if (g.TimeScale() <= 0.f) { return; }
		const Pad p = controls.Read(1.f / 60.f, hands, g, prefs);
		Tick(p);
	}
	int Foe1(float ahead, float aside) { const int id = d.AddFoe(Foe::Watchman, g.stride.pos + YawDir(g.lens.yaw) * ahead + YawRight(g.lens.yaw) * aside, g.lens.yaw + 180.f, 1); Fighter& f = *d.Find(id); f.aware = true; f.cool = 99.f; return id; }
};

static void Whole()
{
	{ // The key has a default of its own and reaches him through the settings.
		const BindDef& k = GetBind(Bind::Roll); CHECKM(std::string(k.id) == "roll" && std::string(k.key) == "LeftAlt", "%s on %s", k.id, k.key);
		Play p; for (int i = 0; i < 30; ++i) { p.Keys({}, 0.f); }
		const Vec3 from = p.g.stride.pos; p.Keys({Bind::Roll}); CHECKM(p.d.hero.act == Act::Roll, "act %d", static_cast<int>(p.d.hero.act));
		int n = 0; while (p.d.hero.act == Act::Roll && n < 200) { p.Keys({}, 0.f); ++n; }
		for (int i = 0; i < 6; ++i) { p.Keys({}, 0.f); }
		CHECKM(Dist2D(from, p.g.stride.pos) > 560.f && Dist2D(from, p.g.stride.pos) < 660.f, "%.0f cm in the game", D(Dist2D(from, p.g.stride.pos)));
	}
	{ // Dodge, and dodge again. The controller has no other way.
		Play p; for (int i = 0; i < 30; ++i) { p.Keys({}, 0.f); }
		p.Keys({Bind::Dodge}); CHECK(p.d.hero.act == Act::Dodge); for (int i = 0; i < 8; ++i) { p.Keys({}); } p.Keys({Bind::Dodge}); CHECKM(p.d.hero.act == Act::Roll, "act %d", static_cast<int>(p.d.hero.act));
	}
	{ // Out of a sprint, and no further for it.
		Play p; for (int i = 0; i < 70; ++i) { p.Keys({Bind::Sprint}); }
		const Vec3 from = p.g.stride.pos; const float fast = Len2D(p.g.stride.vel); p.Keys({Bind::Sprint, Bind::Dodge}); CHECKM(fast > 700.f && p.d.hero.act == Act::Roll, "at %.0f: act %d", D(fast), static_cast<int>(p.d.hero.act));
		int n = 0; while (p.d.hero.act == Act::Roll && n < 200) { p.Keys({Bind::Sprint}); ++n; }
		CHECKM(Dist2D(from, p.g.stride.pos) < 700.f, "%.0f cm", D(Dist2D(from, p.g.stride.pos)));
	}
	{ // Off the ground it is the dash through the air, on either key.
		for (const Bind k : {Bind::Dodge, Bind::Roll})
		{
			Play p; for (int i = 0; i < 30; ++i) { p.Keys({}, 0.f); } p.Keys({Bind::Jump}); for (int i = 0; i < 10; ++i) { p.Keys({}); }
			const bool up = !p.g.stride.grounded; p.Keys({k}); p.Keys({}); CHECKM(up && p.d.hero.act != Act::Roll && p.d.hero.act != Act::Dodge && p.g.stride.gait == Gait::Dash, "gait %d act %d", static_cast<int>(p.g.stride.gait), static_cast<int>(p.d.hero.act));
		}
	}
	{ // Everything somebody notices without reading: his shape stays behind, the sight closes in, and others go slowly, also on screen.
		Play p; const Move m = Blow({Round(0.5f)}), idle = Blow({Round(8.f)}, 9.f); for (int i = 0; i < 40; ++i) { p.Keys({}, 0.f); }
		const int id = p.Foe1(170.f, 0.f), other = p.Foe1(-500.f, 0.f);
		const auto Swings = [&](int who, const Move& b) { Fighter& f = *p.d.Find(who); f.act = Act::Attack; f.mv = &b; f.t = 0.f; f.hold = b.total; f.serial = 9000u + static_cast<uint32_t>(who); };
		Swings(id, m); Swings(other, idle);
		const float fov = p.g.lens.fov; bool ghost = false; int rings = 0; float narrow = fov, pace = 1.f, clock = 0.f, theirs = 0.f; const Vec3 from = p.g.stride.pos; float ran = 0.f; bool perfect = false;
		for (int i = 0; i < 150; ++i)
		{
			const bool press = p.d.Find(id) && p.d.Find(id)->act == Act::Attack && p.d.Find(id)->t >= 0.42f && !perfect && p.d.hero.act != Act::Dodge;
			const float t0 = p.d.Find(other)->t; const Vec3 at = p.g.stride.pos;
			if (press) { p.Keys({Bind::Dodge}); } else { p.Keys({}); }
			const int had = p.Quads(); p.cast.Tick(1.f / 60.f, p.g); p.fx.Tick(1.f / 60.f, p.g, p.cast);
			for (const Event& e : p.g.events) { if (e.type == Ev::PerfectDodge) { perfect = true; rings = p.Quads() - had; for (const auto& b : p.cast.bodies) { ghost = ghost || (b->veil == Veil::Echo && Dist2D(b->pose.pos, e.pos) < 12.f); } } }
			if (perfect && clock < 0.5f) { clock += 1.f / 60.f; theirs += p.d.Find(other)->t - t0; ran += Dist2D(at, p.g.stride.pos); if (const Body* b = p.cast.Find(Cast::kFoeKey + other)) { pace = std::min(pace, b->pace); } }
			narrow = std::min(narrow, p.g.lens.fov);
		}
		CHECKM(perfect && ghost && rings > 60, "perfect %d, his shape %d, %d more lights", perfect, ghost, rings);
		CHECKM(narrow < fov - 4.f && std::fabs(p.g.lens.fov - fov) < 1.5f, "sight from %.1f to %.1f degrees and back to %.1f", D(fov), D(narrow), D(p.g.lens.fov));
		CHECKM(clock > 0.45f && theirs < clock * 0.36f && pace < 0.3f && ran > 200.f, "in %.2f s they live %.2f s, their bodies move at %.2f, he goes %.0f cm", D(clock), D(theirs), D(pace), D(ran));
		CHECKM(p.g.TimeScale() > 0.99f && Dist2D(from, p.g.stride.pos) > 200.f, "%.2f", D(p.g.TimeScale()));
	}
	{ // Said once in a life, with his own key in it, and not again after the game has been loaded.
		Play p; p.prefs.key[static_cast<int>(Bind::Dodge)] = "J"; for (int i = 0; i < 30; ++i) { p.Keys({}, 0.f); }
		CHECK(p.Said(NoteKind::Hint, "perfect dodge") == 0);
		p.Foe1(300.f, 0.f); for (int i = 0; i < 60; ++i) { p.Keys({}, 0.f); } CHECKM(p.Said(NoteKind::Hint, "perfect dodge") == 1 && p.Said(NoteKind::Hint, "roll") == 1, "said %d times", p.Said(NoteKind::Hint, "perfect dodge"));
		const std::string kept = p.g.SaveText();
		Play q; std::string err; CHECKM(q.g.LoadGame(kept, kept, err), "%s", err.c_str()); q.d.ClearFoes(); q.said.clear(); q.Foe1(300.f, 0.f); for (int i = 0; i < 60; ++i) { q.Keys({}, 0.f); }
		CHECKM(q.Said(NoteKind::Hint, "perfect dodge") == 0, "said again after loading");
		TypeRuler ruler{AB_ROOT}; Screens s; UiInput none; for (const Note& n : p.said) { if (n.a == "Out of the way") { p.g.notes.push_back(n); } }
		bool shown = false; for (int i = 0; i < 30; ++i) { s.Frame(1.f / 60.f, p.g, p.prefs, none, 16.f / 9.f, &ruler); for (const Canvas::Cmd& c : s.canvas.cmds) { shown = shown || (c.kind == Canvas::Kind::Text && c.text.find("J just before") != std::string::npos); } }
		CHECK(shown);
	}
	{ // Each has a sound of its own, and the plain one is silent under the perfect one.
		Duel d; const Heard plain = Hear(Event{Ev::Dodged, {}, {}, 1, 0, 0.f, ""}, d), under = Hear(Event{Ev::Dodged, {}, {}, 1, 1, 0.f, ""}, d), perfect = Hear(Event{Ev::PerfectDodge, {}, {}, 1, 0, 0.8f, ""}, d), roll = Hear(Event{Ev::Tumble, {}, {}, 0, 0, 0.f, ""}, d);
		CHECK(plain.sound == FindSound("dodged") && plain.sound >= 0 && under.sound < 0); CHECK(perfect.sound >= 0 && perfect.sound == FindSound("dodge_perfect")); CHECK(roll.sound >= 0 && roll.sound == FindSound("dodge_roll"));
		CHECK(Hear(Event{Ev::Answer, {}, {}, 1, 0, 0.f, ""}, d).sound >= 0);
	}
}

int main()
{
	gJson = ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	Window(); Slow(); Shots(); Counter(); Once(); Rolls(); Figures(); Whole();
	return Done("dodge");
}
