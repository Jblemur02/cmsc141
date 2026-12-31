// A parry that is pressed in time works, whatever he is doing. A player said it felt random, and it was.
#include "check.h"
#include "sim.h"
#include "ab/Figure.h"
using namespace ab;

static SkillGraph gGraph;
static constexpr float kF = 1.f / 60.f;
struct Attack { const Move* mv; Foe kind; Boss boss; float dist, contact; const char* who; };
struct Answer { float t; Ev what; };
enum class Doing { Standing, Light, Heavy, Tapped, Healing, Airborne };

struct Fight : Bench
{
	int id = -1;
	Fight(const Attack& a, float dist)
	{
		book.Bind(&gGraph); d.Reset(3); d.Bind(&book, &world); d.Rest();
		id = a.boss == Boss::Count ? d.AddFoe(a.kind, {dist, 0.f, 0.f}, 180.f, 1) : d.StartBoss(a.boss, {dist, 0.f, 0.f}, 180.f, {}, 1500.f, false);
		in.lock = id;
	}
	Fighter* Foe_() { return d.Find(id); }
};

/** Plays one attack, which begins at time 0. `each` is asked before every frame what the hands do. */
template <class F> static std::vector<Answer> Play(const Attack& a, float dist, F each)
{
	Fight b(a, dist);
	std::vector<Answer> out;
	b.Foe_()->aware = true; b.Foe_()->cool = 99.f; b.Run(0.2f);
	bool begun = false;
	for (float t = -0.9f; t < a.mv->LastHit() + 0.5f; t += kF)
	{
		Fighter* f = b.Foe_(); if (!f) { break; }
		if (t < 0.f) { f->act = Act::Free; f->t = 0.f; f->pos = {dist, 0.f, 0.f}; f->yaw = 180.f; f->cool = 99.f; f->hidden = false; b.d.hero.pos = {}; b.d.hero.push = {}; }
		else if (!begun) { begun = true; f->act = Act::Attack; f->t = 0.f; f->hold = a.mv->total; f->mv = a.mv; f->serial = 777; f->yaw = 180.f; f->hp = 9999.f; }
		b.d.hero.hp = std::max(b.d.hero.hp, 90.f); b.d.hero.guard = std::max(b.d.hero.guard, 60.f);
		each(b, t);
		b.log.clear(); b.Tick(kF);
		for (const Event& e : b.log) { if (e.type == Ev::Parry || e.type == Ev::Block || e.type == Ev::HeroHit || (e.type == Ev::GuardBreak && e.a == 0)) { out.push_back({t, e.type}); } }
	}
	return out;
}

static std::vector<Attack> Attacks(bool bosses)
{
	std::vector<Attack> v;
	const auto Add = [&](const Move& m, Foe k, Boss w, const char* who, float from)
	{
		if (m.strikes.empty() || m.Unblockable() || m.strikes[0].shape == Shape::Shot || m.strikes[0].shape == Shape::Ring) { return; }
		Attack a{&m, k, w, 0.f, -1.f, who};
		for (const float d : {130.f, 170.f, 210.f, 260.f, 330.f, 420.f})
		{
			if (d < from) { continue; }
			// Where the blow counts: a guard that was up long before meets it at that moment.
			const std::vector<Answer> r = Play(a, d, [](Fight& b, float) { b.in.guardHeld = true; });
			if (!r.empty()) { a.dist = d; a.contact = r[0].t; if (r[0].what != Ev::HeroHit) { v.push_back(a); } return; }
		}
	};
	for (int k = 0; k < static_cast<int>(Foe::Count); ++k)
	{
		const Foe foe = static_cast<Foe>(k);
		if (foe == Foe::Dummy || foe == Foe::Boss || foe == Foe::Copy) { continue; }
		for (const Move& m : GetFoe(foe).moves) { Add(m, foe, Boss::Count, GetFoe(foe).id, 0.f); }
	}
	for (int i = 0; bosses && i < kBosses; ++i) { const Boss w = static_cast<Boss>(i); if (GetBoss(w).built) { for (const BossMove& m : GetBoss(w).moves) { Add(m.move, Foe::Boss, w, GetBoss(w).id, GetBoss(w).radius + 60.f); } } }
	return v;
}

/** The answer to the first blow when guard goes down `lead` seconds before it counts, `after` seconds into something else. */
static Ev Press(const Attack& a, float lead, Doing doing, float after)
{
	float at = a.contact - lead;
	bool press = false;
	const auto Hands = [&](Fight& b, float t)
	{
		const auto Now = [&](float w) { return t >= w - kF * 0.5f && t < w + kF * 0.5f; };
		if (Now(at - after))
		{
			if (doing == Doing::Light) { b.in.light = true; }
			if (doing == Doing::Heavy) { b.in.heavy = true; }
			if (doing == Doing::Healing) { b.d.hero.hp = 50.f; b.in.heal = true; }
			if (doing == Doing::Airborne) { b.Jump(); }
		}
		b.in.guardHeld = (press && t >= at - kF * 0.5f) || (press && doing == Doing::Tapped && t >= at - after && t < at - after + 0.06f);
	};
	// His own hit holds the world for a moment, so first see when the blow comes if he only does the other thing.
	if (doing == Doing::Light || doing == Doing::Heavy)
	{
		const std::vector<Answer> bare = Play(a, a.dist, Hands);
		if (bare.empty() || bare[0].what != Ev::HeroHit) { return Ev::Deny; }
		after += bare[0].t - Tune().parryGrace - a.contact; at = bare[0].t - Tune().parryGrace - lead;
	}
	press = true;
	const std::vector<Answer> r = Play(a, a.dist, Hands);
	return r.empty() ? Ev::Deny : r[0].what;
}

static void InTime()
{
	// From 120 ms before a blow counts to 60 ms after it, in the middle of anything.
	const char* names[] = {"standing still", "light swing", "heavy swing", "guard tapped before", "healing", "in the air"};
	const std::vector<Attack> all = Attacks(false);
	CHECKM(all.size() >= 9, "%zu", all.size());
	for (int w = 0; w < 6; ++w)
	{
		int n = 0, ok = 0; std::string bad;
		for (const Attack& a : all)
		{
			for (const float lead : {0.12f, 0.08f, 0.04f, 0.f, -0.03f, -0.06f})
			{
				if (w == 3 && lead > 0.09f) { continue; }     // pressing again and again has a shorter window
				for (const float after : {0.10f, 0.20f, 0.30f, 0.42f, 0.55f})
				{
					if (w == 5 && after > 0.25f) { continue; }
					const Ev e = Press(a, lead, static_cast<Doing>(w), after);
					if (e == Ev::Deny) { continue; }       // his own swing or jump took him out of its way
					++n; ok += e == Ev::Parry;
					if (e != Ev::Parry && bad.size() < 160) { bad += std::string(" ") + a.mv->id + (e == Ev::Block ? ":block" : ":hit") + "@" + std::to_string(static_cast<int>(lead * 1000.f)) + "/" + std::to_string(static_cast<int>(after * 1000.f)); }
					if (w == 0) { break; }
				}
			}
		}
		std::printf("  %-20s %d of %d\n", names[w], ok, n);
		CHECKM(n > 20 && ok == n, "%s: %d of %d%s", names[w], ok, n, bad.c_str());
	}
}

static void OutOfTime()
{
	// It is still a matter of timing: far too early only blocks, too late hurts, and no press hurts.
	for (const Attack& a : Attacks(false))
	{
		CHECKM(Press(a, 0.30f, Doing::Standing, 0.f) == Ev::Block, "%s early", a.mv->id);
		CHECKM(Press(a, -0.16f, Doing::Standing, 0.f) == Ev::HeroHit, "%s late", a.mv->id);
		CHECKM(Press(a, -5.f, Doing::Standing, 0.f) == Ev::HeroHit, "%s never", a.mv->id);
	}
}

/** A player tells by the foe's guard whether it was a parry: a plain block takes nothing from it, a parry takes a piece he can see. */
static void Bar()
{
	for (const Attack& a : Attacks(false))
	{
		for (const bool parry : {true, false})
		{
			float was = 0.f, now = 0.f; Ev what = Ev::Deny;
			Play(a, a.dist, [&](Fight& b, float t)
			{
				Fighter* f = b.Foe_();
				if (what == Ev::Deny) { for (const Event& e : b.log) { if (e.type == Ev::Parry || e.type == Ev::Block) { what = e.type; now = f->guard; } } }
				if (what == Ev::Deny) { f->guard = f->maxGuard; was = f->guard; }
				b.in.guardHeld = t >= a.contact - (parry ? 0.07f : 0.40f);
			});
			CHECKM(what == (parry ? Ev::Parry : Ev::Block), "%s", a.mv->id);
			CHECKM(parry ? now < was * 0.75f : now >= was, "%s %s: %.0f of %.0f", a.mv->id, parry ? "parried" : "blocked", static_cast<double>(now), static_cast<double>(was));
		}
	}
}

static void Guardians()
{
	const std::vector<Attack> all = Attacks(true);
	int n = 0;
	for (const Attack& a : all)
	{
		if (a.boss == Boss::Count) { continue; }
		++n;
		for (const float lead : {0.12f, 0.05f, -0.04f}) { const Ev e = Press(a, lead, Doing::Standing, 0.f); CHECKM(e == Ev::Parry, "%s %s %+.2f: %d", a.who, a.mv->id, static_cast<double>(lead), static_cast<int>(e)); }
	}
	std::printf("  %d attacks of guardians\n", n);
	CHECK(n > 40);
}

/** The weapon that the eye follows is there when the blow counts, and a flash comes a fixed time before it. */
static void Picture()
{
	int n = 0; float worst = 0.f, mean = 0.f;
	for (const Attack& a : Attacks(true))
	{
		if (a.kind == Foe::Hound) { continue; }
		Animator anim; anim.Reset(a.boss == Boss::Count ? LookOf(a.kind) : LookOf(a.boss));
		float gap = 1e9f, near_ = -1.f, glint = -1.f;
		std::vector<std::pair<float, float>> path;
		const Strike& first = a.mv->strikes[0];
		const float until = a.mv->strikes.size() > 1 ? std::min(a.mv->strikes[1].t0, first.t1 + 0.1f) : first.t1 + 0.1f;
		Play(a, a.dist, [&](Fight& b, float t)
		{
			b.in.guardHeld = false; b.d.invincible = true;
			for (const Event& e : b.log) { if (e.type == Ev::Glint && glint < 0.f) { glint = t - kF; } }
			const Fighter* f = b.Foe_();
			anim.Tick(kF, PoseOf(*f, &b.d.boss));
			if (t < a.mv->FirstHit() * 0.6f || t > until) { return; }
			Vec3 p, q; anim.Blade(p, q);
			float best = 1e9f;
			for (int k = 0; k <= 8; ++k) { const Vec3 w = Mix(p, q, static_cast<float>(k) / 8.f); best = std::min(best, Dist(w, Vec3(b.d.hero.pos.x, b.d.hero.pos.y, std::clamp(w.z, 20.f, 160.f)))); }
			gap = std::min(gap, best); path.emplace_back(t, best);
		});
		CHECKM(glint >= 0.f && std::fabs(a.contact - glint - Tune().glintLead) < 0.035f, "%s %s: the flash comes %.0f ms before", a.who, a.mv->id, static_cast<double>((a.contact - glint) * 1000.f));
		// It is there once it is within a hand of the closest it comes: his feet carry it on a little after that.
		for (const auto& [t, d] : path) { if (near_ < 0.f && d < gap + 14.f) { near_ = t; } }
		if (gap > 45.f) { continue; }        // a tail, a step or a wave: nothing in a hand
		const float late = near_ - a.contact;
		++n; mean += late; worst = std::max(worst, std::fabs(late));
		CHECKM(late > -0.14f && late < 0.085f, "%s %s: the weapon arrives %+.0f ms after the blow", a.who, a.mv->id, static_cast<double>(late * 1000.f));
	}
	std::printf("  %d weapons, %+.0f ms on average, %.0f ms at worst\n", n, static_cast<double>(mean / static_cast<float>(n) * 1000.f), static_cast<double>(worst * 1000.f));
	CHECK(n > 25);
}

int main()
{
	std::string err;
	gGraph.Load(ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), err);
	std::printf("in time\n"); InTime();
	std::printf("out of time\n"); OutOfTime();
	std::printf("bar\n"); Bar();
	std::printf("guardians\n"); Guardians();
	std::printf("picture\n"); Picture();
	return Done("parry");
}
