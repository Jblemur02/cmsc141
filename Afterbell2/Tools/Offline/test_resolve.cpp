// parts: rally cover arm second call stead light brace relief last stats road signs
// Plays the ten abilities of Resolve and its three stats through the keys a player has, each of them with the skill and without it.
#include "cases.h"
#include "chapter.h"
#include "road.h"
#include "type.h"
#include "ab/Cast.h"
#include "ab/Screens.h"
#include <cstring>

namespace
{
constexpr float kRates[] = {30.f, 60.f, 144.f};
bool Learned(Rig& r, std::initializer_list<Ability> have) { for (const Ability a : have) { Give(r, a); } r.g.duel.hero.heals = 3; return true; }
Pad Use() { Pad p; p.interact = true; return p; }
bool Offers(const Rig& r, Ability a) { return r.g.prompt.verb == Verb::Ward && r.g.prompt.thing == static_cast<int>(a); }

/** Somebody who walks with him in a quest, or holds a place with him. */
struct Company
{
	Chapter r;
	std::string quest;
	int id = -1;
	float rate = 60.f;
	void Tick(Pad p = {}) { r.Tick(p, 1.f / rate); }
	void Run(float s, Pad p = {}) { for (float t = 0.f; t < s; t += 1.f / rate) { Tick(p); } }
	explicit Company(Goal goal, std::initializer_list<Ability> have = {}, float hz = 60.f, int skip = 0) : rate(hz)
	{
		r.Fresh(r.world.start);
		for (const Encounter& e : r.world.encounters) { r.g.prog.cleared.insert(e.id); }
		for (const QuestDef& d : r.g.quests.defs)
		{
			for (size_t k = 0; k < d.steps.size() && quest.empty(); ++k)
			{
				if (d.steps[k].goal != goal || !r.world.FindThing(d.steps[k].who) || skip-- > 0) { continue; }
				quest = d.id;
				r.g.quests.Start(quest); r.g.prog.quests[quest].step = static_cast<int>(k); r.g.prog.tracked = quest; r.g.quests.Drop();
				Alone(r, -1);
				r.Near(r.world.FindThing(d.steps[k].who)->pos, 320.f);
			}
		}
		if (quest.empty()) { return; }
		Learned(r, have);
		r.d.invincible = true;
		for (int k = 0; k < 60 * 6 && !Him(); ++k) { Pad p; const Ally* a = nullptr; if (!a) { const Thing* t = r.world.FindThing(r.g.quests.Current(quest)->who); if (t && Dist2D(t->pos, r.g.stride.pos) > 250.f) { p.move = Norm(Flat(t->pos - r.g.stride.pos)); } } r.Tick(p); for (const Ally& o : r.d.allies) { if (o.id >= kEscort) { id = o.id; } } }
	}
	Ally* Him() { for (Ally& a : r.d.allies) { if (a.id == id && id >= 0) { return &a; } } return nullptr; }
	const Ward* W() { return r.g.WardOf(id); }
	/** One of them, `off` from him, with his mind made up. */
	int Foe_(Foe k, const Vec3& at, bool still = false)
	{
		Vec3 q = at; q.z = r.world.Ground(at + Vec3(0.f, 0.f, 150.f), 500.f);
		const int f = r.d.AddFoe(k, q, DirYaw(Him()->pos - q), 9000, 1);
		r.d.Rouse(*r.d.Find(f));
		if (still) { r.d.Find(f)->cool = 99.f; r.d.Find(f)->hp = r.d.Find(f)->maxHp = 90000.f; }
		return f;
	}
};

/** Somebody hurt on the road, with his hunters round him or behind him. */
struct Roadside
{
	Rig r;
	int party = -1;
	float rate = 60.f;
	void Tick(Pad p = {}) { r.Tick(p, 1.f / rate); }
	void Run(float s, Pad p = {}) { for (float t = 0.f; t < s; t += 1.f / rate) { Tick(p); } }
	explicit Roadside(std::initializer_list<Ability> have = {}, float hz = 60.f, int skip = 0, bool scout = false) : rate(hz)
	{
		::Begin(r, false);
		if (scout) { for (Party& p : r.g.roads.parties) { if (p.band == Band::Wounded && !r.g.Scouts(p)) { p.duty = Duty::Gone; } } }
		Learned(r, have);
		party = Bring(r, Band::Wounded, 12000.f, true, skip);
		if (party >= 0) { Wait(r, party, 30.f); }
	}
	Ally* Him() { for (Ally& a : r.d.allies) { if (a.id == kParties + party) { return &a; } } return nullptr; }
	const Ward* W() { return r.g.WardOf(kParties + party); }
	void Free() { for (Fighter& f : r.d.foes) { if (f.Alive()) { Fell(f); } } Run(0.3f); }
	/** Along the road to him, at a run. */
	bool Reach(float near_)
	{
		std::vector<Vec3> way;
		if (!Him() || r.g.roads.WayOver(r.g.stride.pos, Him()->pos, way) <= 0.f) { return false; }
		size_t k = 0;
		for (float t = 0.f; t < 90.f && Him() && Dist2D(Him()->pos, r.g.stride.pos) > near_; t += 1.f / rate)
		{
			while (k < way.size() && Dist2D(way[k], r.g.stride.pos) < 130.f) { ++k; }
			Pad p; p.move = Norm(Flat((k < way.size() ? way[k] : Him()->pos) - r.g.stride.pos)); p.sprint = true; Tick(p);
		}
		return Him() && Dist2D(Him()->pos, r.g.stride.pos) <= near_;
	}
	/** Straight to him, whatever is in the way. */
	void Join(float off = 180.f) { const Vec3 at = Him()->pos; Vec3 q = at; for (int k = 0; k < 24; ++k) { q = at + YawDir(15.f * static_cast<float>(k)) * off; q.z = r.world.MeshHeight(q.x, q.y); if (Traffic::Stand(r.world, q)) { break; } } r.g.stride.pos = q; r.g.stride.vel = {}; Run(0.2f); }
};
} // namespace

// ---- The road ----
static void TestRoad()
{
	// One kind of rescue in every land that has roads, every second night, and gone again in the morning.
	{
		Rig r; ::Begin(r, false);
		Traffic& t = r.g.roads;
		const std::vector<int> lands = Lands(r.world);
		std::map<Region, int> out;
		for (int night = 1; night <= 12; ++night)
		{
			t.Deal(night, {}, {}, {});
			for (const Party& p : t.parties) { if (p.band == Band::Wounded && p.on && p.duty != Duty::Gone) { ++out[p.region]; CHECK(p.duty == Duty::Halt && p.Alive(true) >= 2 && p.Alive(false) == p.Alive(true) + 1 && World::RegionAt(p.pos) == p.region); } }
		}
		for (const int k : lands) { CHECKM(out[static_cast<Region>(k)] == 6, "%s: %d nights of 12", GetRegion(static_cast<Region>(k)).name, out[static_cast<Region>(k)]); }
	}
	int found = 0, saved = 0;
	for (int skip = 0; skip < 6; ++skip)
	{
		Roadside s({}, 60.f, skip);
		if (s.party < 0) { break; }
		++found;
		CHECK(P(s.r, s.party).out);
		if (!s.Him()) { CHECK(false); continue; }
		const float gap = Dist2D(s.Him()->pos, s.r.g.stride.pos);
		// How long he holds out alone.
		float t = 0.f;
		const int men = Men(s.r, s.party);
		// As a player would: he runs there and fights.
		s.r.d.invincible = false;
		const float began = s.r.time;
		s.Reach(600.f); t = s.r.time - began;
		const float there = t;
		while (t < 120.f && Men(s.r, s.party) > 0 && s.Him()) { s.r.Fight(); t += 1.f / 60.f; }
		const bool ok = s.Him() != nullptr;
		if (!ok) { std::printf("   hero %.0f, %.0f m from there, out %d duty %d\n", D(s.r.d.hero.hp), D(Dist2D(s.r.g.stride.pos, P(s.r, s.party).pos) / 100.f), P(s.r, s.party).out, static_cast<int>(P(s.r, s.party).duty)); } if (!ok) { for (const Note& n : s.r.said) { std::printf("   %s / %s\n", n.a.c_str(), n.b.c_str()); } }
		saved += ok ? 1 : 0;
		std::printf("%-26s %d of them, seen from %3.0f m, there after %4.1f s, over after %4.1f s, he has %2.0f left\n", P(s.r, s.party).id.c_str(), men, D(gap / 100.f), D(there), D(t), ok ? D(s.Him()->hp) : 0.0);
	}
	CHECKM(found >= 4 && saved >= found - 1, "%d of %d saved", saved, found);
}

// ---- Rally ----
/** Two cuts and the heavy blow that ends them, through the buttons. */
template <class S> static int Chain(S& s, int foe, float gap = 0.42f)
{
	const int was = s.r.d.cleanEnds;
	s.r.g.lock.id = foe;
	for (int k = 0; k < 3; ++k) { Pad p; (k < 2 ? p.light : p.heavy) = true; s.Tick(p); s.Run(gap); }
	s.Run(0.8f);
	return s.r.d.cleanEnds - was;
}
static void TestRally()
{
	// He is led along a road and stops, because somebody stands there with a blade. Ren ends a chain that nothing broke, and he walks on.
	for (const float hz : kRates)
	{
		float walked[2] = {}, hurt[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Company c(Goal::Escort, {}, hz);
			if (on) { Learned(c.r, {Ability::Rally}); }
			CHECK(c.Him() != nullptr); if (!c.Him()) { return; }
			c.Run(3.f);
			const Vec3 me = c.r.g.stride.pos;
			const int f = c.Foe_(Foe::Watchman, me + YawDir(DirYaw(me - c.Him()->pos)) * 170.f, true);
			c.Run(1.f);
			const Vec3 stood = c.Him()->pos;
			c.Run(1.5f);
			CHECKM(Dist2D(stood, c.Him()->pos) < 60.f, "he walks on with a blade beside him: %.0f cm", D(Dist2D(stood, c.Him()->pos)));
			int clean = 0;
			for (int k = 0; k < 4 && !clean; ++k) { clean += Chain(c, f); }
			CHECKM(clean > 0, "no chain came to its end at %.0f", D(hz));
			CHECKM((c.W()->steady > 0.f) == (on == 1), "steady %.1f with the skill %d", D(c.W()->steady), on);
			const Vec3 from = c.Him()->pos;
			// Ren keeps beside them, as one does.
			for (float t = 0.f; t < 4.f; t += 1.f / hz) { c.Tick(); }
			walked[on] = Dist2D(from, c.Him()->pos);
			// And a blow that reaches him does half.
			Ally& a = *c.Him(); a.hp = a.full; c.r.g.duel.Find(f)->pos = a.pos + Vec3(90.f, 0.f, 0.f);
			hurt[on] = a.soft;
		}
		std::printf("%3.0f Hz: in four seconds after the finisher he goes %.0f cm without and %.0f cm with Rally, and takes %.0f%% of a blow\n", D(hz), D(walked[0]), D(walked[1]), D(hurt[1] * 100.f));
		CHECK(walked[0] < 250.f && walked[1] > 600.f && hurt[0] >= 1.f && hurt[1] <= 0.5f);
	}
}

// ---- Shared Cover ----
static void TestCover()
{
	// The same place, the same dogs, and Ren who only watches: with a word from him, the one they hunt is out of their sight.
	int places = 0;
	for (int skip = 0; skip < 6 && places < 2; ++skip)
	{
		float left[2] = {};
		bool ran = false;
		for (int on = 0; on < 2; ++on)
		{
			Roadside s({}, 60.f, skip);
			if (s.party < 0 || !s.Him()) { break; }
			if (on) { Learned(s.r, {Ability::SharedCover}); }
			s.r.d.invincible = true;
			s.Join(500.f);
			for (Fighter& f : s.r.d.foes) { if (f.Alive()) { f.pos = s.Him()->pos + Norm(Flat(f.pos - s.Him()->pos), {1.f, 0.f, 0.f}) * 700.f; f.pos.z = s.r.world.Ground(f.pos + Vec3(0.f, 0.f, 300.f), 900.f); s.r.d.Rouse(f); } }
			bool offered = false;
			for (float t = 0.f; t < 12.f && s.Him(); t += 1.f / 60.f)
			{
				const bool now = Offers(s.r, Ability::SharedCover);
				if (now && !offered) { offered = true; s.r.said.clear(); s.Tick(Use()); CHECK(s.W() && s.W()->covered); continue; }
				s.Tick(now ? Use() : Pad());
				ran = ran || (on && s.W() && s.W()->covered && s.W()->way.empty() && !s.W()->seen);
			}
			CHECKM(on || !offered, "without the skill he is asked: %s", s.r.g.prompt.text.c_str());
			left[on] = s.Him() ? s.Him()->hp : 0.f;
			if (on && !offered) { ran = false; break; }
		}
		if (!ran) { continue; }
		++places;
		std::printf("place %d: after twelve seconds of dogs he has %.0f without and %.0f with Shared Cover\n", skip, D(left[0]), D(left[1]));
		CHECK(left[1] > left[0] + 5.f);
	}
	CHECKM(places >= 2, "he found something to hide behind in %d places", places);
	// And beside those who walk with him or hold a place with him in a quest.
	int hides = 0, asked = 0;
	for (const Goal goal : {Goal::Escort, Goal::Defend})
	{
		for (int skip = 0; skip < 8; ++skip)
		{
			Company c(goal, {Ability::SharedCover}, 60.f, skip);
			if (!c.Him()) { break; }
			++asked;
			bool offered = false;
			for (int k = 0; k < 4 && !offered && c.Him(); ++k)
			{
				const int f = c.Foe_(Foe::Watchman, c.Him()->pos + YawDir(90.f * static_cast<float>(k)) * 800.f, true);
				for (float t = 0.f; t < 1.5f && !offered; t += 1.f / 60.f) { c.Tick(); offered = Offers(c.r, Ability::SharedCover); }
				if (Fighter* x = c.r.d.Find(f)) { Fell(*x); }
			}
			if (offered) { c.Tick(Use()); bool in = false; for (float t = 0.f; t < 8.f && !in && c.Him(); t += 1.f / 60.f) { c.Tick(); in = !c.W() || !c.W()->covered || c.W()->way.empty(); } CHECKM(in, "%s: he never got there", c.quest.c_str()); ++hides; }
		}
	}
	std::printf("something to hide behind where %d of %d quest people are\n", hides, asked);
	CHECK(hides >= 4);
}

// ---- Stay Close ----
static void TestArm()
{
	for (const float hz : kRates)
	{
		float far[2] = {}, crowd[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Roadside s({}, hz);
			if (on) { Learned(s.r, {Ability::StayClose}); }
			CHECK(s.Him() != nullptr); if (!s.Him()) { return; }
			s.Free(); s.Join(150.f); s.Run(0.1f);
			CHECKM(s.r.g.Limps(s.party) && s.r.g.treks.size() == 1, "he is not on his way");
			CHECKM(Offers(s.r, Ability::StayClose) == (on == 1), "%d: %s", on, s.r.g.prompt.text.c_str());
			const Trek& t = s.r.g.treks[0];
			const float from = t.gone;
			if (on) { s.Tick(Use()); CHECK(s.r.g.onArm == s.party); }
			// Ren walks ahead of him along the same way, and with his arm he is as fast as Ren.
			const auto Lead_ = [&](float seconds)
			{
				float s_ = s.r.g.treks.empty() ? 0.f : s.r.g.treks[0].s; size_t hint = 0;
				for (float q = 0.f; q < seconds && s.Him() && !s.r.g.treks.empty(); q += 1.f / hz)
				{
					const Trek& k = s.r.g.treks[0];
					while (s_ < k.at.back() && Dist2D(Traffic::Along(k.way, k.at, s_, hint), s.r.g.stride.pos) < 250.f) { s_ += 20.f; }
					Pad p; if (Dist2D(s.r.g.stride.pos, s.Him()->pos) < 700.f) { p.move = Norm(Flat(Traffic::Along(k.way, k.at, s_, hint) - s.r.g.stride.pos)); p.sprint = true; }
					if (!s.r.Foes()) { s.Tick(p); } else { for (Fighter& f : s.r.d.foes) { if (f.Alive()) { Fell(f); } } s.Tick(p); }
				}
			};
			Lead_(10.f);
			CHECK(!s.r.g.treks.empty()); if (s.r.g.treks.empty()) { continue; }
			far[on] = s.r.g.treks[0].gone - from;
			CHECKM(!on || s.r.g.onArm == s.party, "he has lost him after ten seconds at %.0f", D(hz));
			if (on) { CHECKM(Dist2D(s.r.g.stride.pos, s.Him()->pos) < 130.f, "%.0f cm apart", D(Dist2D(s.r.g.stride.pos, s.Him()->pos))); }
			// And among people who stand in the way.
			for (int k = 0; k < 3; ++k) { Passer q; q.party = s.party == 0 ? 1 : 0; q.pos = s.Him()->pos + YawDir(120.f * static_cast<float>(k)) * 200.f; q.goal = q.pos; q.mood = Passer::Mood::Stand; s.r.g.passers.push_back(q); }
			const float was = s.r.g.treks[0].gone;
			for (int n = 0; n < 4; ++n) { int k = 0; for (Passer& q : s.r.g.passers) { if (q.party != s.party) { q.pos = s.Him()->pos + YawDir(120.f * static_cast<float>(k++)) * 200.f; } } Lead_(1.f); }
			crowd[on] = s.r.g.treks.empty() ? 0.f : s.r.g.treks[0].gone - was;
			if (on)
			{
				// The same key lets him go.
				s.Run(0.2f); CHECKM(s.r.g.prompt.text == "Let go", "%s", s.r.g.prompt.text.c_str()); s.Tick(Use()); CHECK(s.r.g.onArm < 0);
			}
		}
		std::printf("%3.0f Hz: in ten seconds he comes %.1f m alone and %.1f m on Ren's arm, and among people in four %.1f m and %.1f m\n", D(hz), D(far[0] / 100.f), D(far[1] / 100.f), D(crowd[0] / 100.f), D(crowd[1] / 100.f));
		CHECK(far[1] > far[0] * 1.2f && crowd[1] > crowd[0] * 1.8f);
	}
}

// ---- Second Chance ----
static void TestSecond()
{
	for (const Goal goal : {Goal::Escort, Goal::Defend})
	{
		// Without the skill he is lost, and the step can be tried again.
		{
			Company c(goal);
			CHECK(c.Him() != nullptr); if (!c.Him()) { return; }
			const int step = c.r.g.prog.quests[c.quest].step;
			c.Run(0.5f); c.Him()->hp = 0.f; c.Run(0.5f);
			CHECKM(!c.Him() || c.Him()->hp > 0.f, "he lies there and nobody can help him");
			CHECK(!Offers(c.r, Ability::SecondChance) && c.r.g.prog.quests[c.quest].step == step && !c.r.g.prog.quests[c.quest].done);
			c.r.Near(c.r.world.FindThing(c.r.g.quests.Current(c.quest)->who)->pos, 250.f);
			bool again = false; for (int k = 0; k < 60 * 40 && !again; ++k) { Pad p; const Thing* t = c.r.world.FindThing(c.r.g.quests.Current(c.quest)->who); if (Dist2D(t->pos, c.r.g.stride.pos) > 200.f) { p.move = Norm(Flat(t->pos - c.r.g.stride.pos)); } c.r.Tick(p); for (const Ally& a : c.r.d.allies) { again = again || (a.id >= kEscort && a.hp > 0.f); } }
			CHECKM(again, "%s cannot be tried again", c.quest.c_str());
		}
		for (const float hz : kRates)
		{
			Company c(goal, {Ability::SecondChance}, hz);
			CHECK(c.Him() != nullptr); if (!c.Him()) { return; }
			c.Run(0.5f);
			c.r.g.stride.pos = c.Him()->pos + Vec3(150.f, 0.f, 0.f); c.Run(0.1f);
			const int heals = c.r.d.hero.heals;
			c.Him()->hp = 0.f; c.Run(0.3f);
			CHECKM(c.Him() && Offers(c.r, Ability::SecondChance) && c.r.g.prompt.text.find("One healing charge") != std::string::npos, "%s: %s", c.quest.c_str(), c.r.g.prompt.text.c_str());
			c.Tick(Use());
			float t = 0.f; while (t < 6.f && c.Him() && c.Him()->hp <= 0.f) { c.Tick(); t += 1.f / hz; }
			CHECKM(c.Him() && c.Him()->hp > 0.f && c.r.d.hero.heals == heals - 1, "he lies there still, and %d of %d charges are left", c.r.d.hero.heals, heals);
			CHECKM(t > 1.4f && t < 1.75f, "%.2f s at %.0f", D(t), D(hz));
			if (hz == 60.f) { std::printf("%-26s up again after %.2f s with %.0f of %.0f, for one charge\n", c.quest.c_str(), D(t), D(c.Him()->hp), D(c.Him()->full)); }
			// Once in an encounter.
			c.Foe_(Foe::Watchman, c.Him()->pos + Vec3(700.f, 0.f, 0.f), true); c.Run(0.2f);
			const int step = c.r.g.prog.quests[c.quest].step;
			c.Him()->hp = 0.f; c.Run(0.4f);
			CHECKM(!Offers(c.r, Ability::SecondChance) && (!c.Him() || c.Him()->hp > 0.f), "a second time in the same fight");
			CHECK(c.r.g.prog.quests[c.quest].step == step);
		}
	}
	// Somebody hurt on the road is no different.
	for (const bool on : {false, true})
	{
		Roadside s; CHECK(s.Him() != nullptr); if (!s.Him()) { return; }
		if (on) { Learned(s.r, {Ability::SecondChance}); }
		s.r.d.invincible = true; s.Join(150.f);
		for (Fighter& f : s.r.d.foes) { if (f.Alive()) { Fell(f); } }
		s.Him()->hp = 0.f; s.Run(0.3f);
		CHECKM((s.Him() != nullptr) == on && Offers(s.r, Ability::SecondChance) == on, "on the road, with the skill %d: %s", on, s.r.g.prompt.text.c_str());
		if (!on) { continue; }
		s.Tick(Use()); s.Run(1.8f); CHECK(s.Him() && s.Him()->hp > 40.f && P(s.r, s.party).duty != Duty::Gone);
	}
	// A blow stops it, and nothing is spent.
	Company c(Goal::Escort, {Ability::SecondChance});
	c.Run(0.5f); c.r.g.stride.pos = c.Him()->pos + Vec3(150.f, 0.f, 0.f); c.Run(0.1f);
	c.Him()->hp = 0.f; c.Run(0.3f); c.Tick(Use()); c.Run(0.5f);
	const int heals = c.r.d.hero.heals;
	Pad p; p.light = true; c.Tick(p); c.Run(0.3f);
	CHECK(c.r.g.helping < 0 && c.r.d.hero.heals == heals && c.Him() && c.Him()->hp <= 0.f);
}

// ---- Danger Call ----
static void TestCall()
{
	for (const float hz : kRates)
	{
		int bites[2] = {}, leaps[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Roadside s({}, hz);
			if (on) { Learned(s.r, {Ability::DangerCall}); }
			CHECK(s.Him() != nullptr); if (!s.Him()) { return; }
			int id = -1;
			for (Fighter& f : s.r.d.foes) { if (f.Alive() && f.kind == Foe::Hound && id < 0) { id = f.id; } else if (f.Alive()) { Fell(f); } }
			CHECK(id >= 0); if (id < 0) { return; }
			P(s.r, s.party).sent = true;      // a last dog runs away. This one has to stay
			s.r.d.invincible = true;
			s.Join(600.f); s.Run(0.3f);
			if (!s.Him()) { CHECK(false); return; }
			const auto Here = [&] { if (s.Him() && s.r.d.Find(id)) { return true; } CHECKM(false, "he %s, the dog %s, the group %d, %s", s.Him() ? "is there" : "is gone", s.r.d.Find(id) ? "is there" : "is gone", static_cast<int>(P(s.r, s.party).duty), s.r.said.empty() ? "" : s.r.said.back().a.c_str()); return false; };
			if (!Here()) { return; }
			Vec3 q = s.Him()->pos + Norm(Flat(s.r.g.stride.pos - s.Him()->pos)) * -380.f; q.z = s.r.world.Ground(q + Vec3(0.f, 0.f, 300.f), 900.f);
			s.r.d.Find(id)->pos = q; s.r.d.Find(id)->hp = s.r.d.Find(id)->maxHp = 90000.f; s.r.d.Rouse(*s.r.d.Find(id));
			const ab::Move* leap = nullptr;
			for (const ab::Move& m : GetFoe(Foe::Hound).moves) { if (m.clip == Clip::Charge) { leap = &m; } }
			CHECK(leap != nullptr); if (!leap) { return; }
			for (int n = 0; n < 4; ++n)
			{
				// The same leap four times, from behind him, and a word of warning while the dog makes ready.
				for (float t = 0.f; t < 6.5f; t += 1.f / hz) { if (!Here()) { return; } Fighter& f = *s.r.d.Find(id); f.act = Act::Free; f.cool = 9.f; f.pos = s.Him()->pos + Vec3(260.f, 0.f, 0.f); f.pos.z = s.r.world.Ground(f.pos + Vec3(0.f, 0.f, 200.f), 600.f); s.Him()->hp = s.Him()->full; s.Tick(); }
				Fighter& f = *s.r.d.Find(id);
				CHECKM(Offers(s.r, Ability::DangerCall) == (on == 1), "%d: %s", on, s.r.g.prompt.text.c_str());
				f.yaw = DirYaw(s.Him()->pos - f.pos); f.act = Act::Attack; f.t = 0.f; f.hold = leap->total; f.mv = leap; f.serial = 70000u + static_cast<uint32_t>(n);
				const float hp = s.Him()->hp;
				if (on) { s.Tick(Use()); CHECK(s.W()->warned > 0.f); }
				for (float t = 0.f; t < 0.95f; t += 1.f / hz) { s.Tick(); if (!Here()) { return; } }
				++leaps[on]; bites[on] += s.Him()->hp < hp ? 1 : 0;
			}
		}
		std::printf("%3.0f Hz: %d of %d leaps reach him, and %d of %d while he looks out\n", D(hz), bites[0], leaps[0], bites[1], leaps[1]);
		CHECK(leaps[0] == 4 && bites[0] == 4 && leaps[1] == 4 && bites[1] == 0);
	}
}

// ---- Steadfast ----
static void TestStead()
{
	const auto Cost = [](bool on, bool near_, bool hurt)
	{
		Case c = on ? Case({Ability::Steadfast}) : Case();
		Ally a; a.id = 1; a.pos = near_ ? Vec3(0.f, 200.f, 0.f) : Vec3(0.f, 900.f, 0.f); a.hp = hurt ? 20.f : 60.f; a.full = 60.f; a.scent = 0.f;
		c.d.allies.push_back(a);
		const int f = c.Put(Foe::Watchman, 200.f);
		c.in.lock = f; c.in.guardHeld = true; c.Run(0.8f);
		const float was = c.d.hero.guard;
		c.Strikes(f, 0, 0.3f, 20.f, 30.f); c.Run(0.45f);
		return was - c.d.hero.guard;
	};
	const float plain = Cost(false, true, true), held = Cost(true, true, true), away = Cost(true, false, true), well = Cost(true, true, false);
	std::printf("a block beside him costs %.1f, and %.1f with Steadfast, %.1f away from him and %.1f when he is well\n", D(plain), D(held), D(away), D(well));
	CHECK(plain > 5.f && held < plain * 0.65f && away > held * 1.5f && well > held * 1.5f);
	// Five seconds of it, and then not again before he has found his breath.
	Case c({Ability::Steadfast});
	Ally a; a.id = 1; a.pos = Vec3(0.f, 200.f, 0.f); a.id = 1; a.hp = 90.f; a.full = 200.f; a.scent = 0.f; c.d.allies.push_back(a);
	const int f = c.Put(Foe::Watchman, 200.f);
	c.in.lock = f; c.in.guardHeld = true; c.Run(0.5f);
	const auto Block = [&] { c.d.hero.guard = 100.f; c.d.hero.pos = {}; c.At(f).pos = {200.f, 0.f, 0.f}; c.Strikes(f, 0, 0.1f, 5.f, 20.f); c.Run(0.2f); return 100.f - c.d.hero.guard; };
	const float first = Block(); c.Run(3.5f); const float within = Block(); c.Run(2.f); const float after = Block(); c.Run(7.f); const float again = Block();
	std::printf("at once %.1f, after four seconds %.1f, after six %.1f, after thirteen %.1f\n", D(first), D(within), D(after), D(again));
	CHECK(within < after * 0.65f && first < after * 0.65f && again < after * 0.65f);
	// And out on the road, where the one beside him limps.
	Roadside s({Ability::Steadfast});
	CHECK(s.Him() != nullptr); if (!s.Him()) { return; }
	s.r.d.invincible = false; s.Join(150.f);
	bool felt = false;
	for (float t = 0.f; t < 20.f && !felt && s.Him(); t += 1.f / 60.f) { Pad p; p.guard = true; s.r.d.hero.hp = 100.f; for (Fighter& f : s.r.d.foes) { if (f.Alive()) { s.r.g.lock.id = f.id; } } if (Dist2D(s.Him()->pos, s.r.g.stride.pos) > 250.f) { s.Join(150.f); } s.Him()->hp = s.Him()->full; s.Him()->scent = 0.f; s.Tick(p); felt = s.r.d.steadfast > 0.f; }
	CHECKM(felt, "nobody has hit his guard");
}

// ---- Hold Fast ----
static void TestBrace()
{
	// A storm over the road, and Ren on one knee beside somebody. The wind comes every few seconds.
	for (const float hz : kRates)
	{
		int up[3] = {}, broken[3] = {};
		for (int how = 0; how < 3; ++how)          // without the skill, with it and nothing done, with it and braced
		{
			Company c(Goal::Escort, {Ability::SecondChance}, hz);
			if (how) { Learned(c.r, {Ability::HoldFast}); }
			CHECK(c.Him() != nullptr); if (!c.Him()) { return; }
			c.Run(0.5f);
			c.r.g.stride.pos = c.Him()->pos + Vec3(150.f, 0.f, 0.f);
			const auto Storm = [&](Pad p = {}) { c.r.g.sky.rain = 1.f; c.Tick(p); };
			c.Him()->hp = 0.f;
			// He begins when the next blast is less than a second away.
			float t = 0.f;
			while (t < 11.5f && !(c.r.g.blastIn > 0.8f && c.r.g.blastIn < 1.0f && Offers(c.r, Ability::SecondChance))) { Storm(); t += 1.f / hz; }
			if (!c.Him()) { CHECKM(false, "the wind never came"); return; }
			const int heals = c.r.d.hero.heals;
			Storm(Use()); CHECK(c.r.g.helping >= 0);
			for (float q = 0.f; q < 1.9f; q += 1.f / hz) { Pad p; p.guard = how == 2 && c.r.g.blastIn < 0.4f; Storm(p); }
			up[how] = c.Him() && c.Him()->hp > 0.f ? 1 : 0;
			broken[how] = heals - c.r.d.hero.heals;
		}
		std::printf("%3.0f Hz: he is up without the skill %d, with it %d, and braced %d\n", D(hz), up[0], up[1], up[2]);
		CHECK(!up[0] && !up[1] && up[2] && broken[0] == 0 && broken[1] == 0 && broken[2] == 1);
	}
	// Held too early, or for the whole time, is not a brace.
	Company c(Goal::Escort, {Ability::SecondChance, Ability::HoldFast});
	c.Run(0.5f); c.r.g.stride.pos = c.Him()->pos + Vec3(150.f, 0.f, 0.f);
	c.Him()->hp = 0.f;
	for (float t = 0.f; t < 11.5f && !(c.r.g.blastIn > 1.2f && c.r.g.blastIn < 1.4f && Offers(c.r, Ability::SecondChance)); t += 1.f / 60.f) { c.r.g.sky.rain = 1.f; c.Tick(); }
	c.Tick(Use());
	for (float q = 0.f; q < 1.55f; q += 1.f / 60.f) { c.r.g.sky.rain = 1.f; Pad p; p.guard = true; c.Tick(p); }
	CHECKM(c.Him() && c.Him()->hp <= 0.f, "holding the guard all the time was enough");
}

// ---- Last Escort ----
static void TestLast()
{
	for (const float hz : kRates)
	{
		int mine[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Roadside s({}, hz);
			if (on) { Learned(s.r, {Ability::LastEscort}); }
			CHECK(s.Him() != nullptr); if (!s.Him()) { return; }
			s.r.d.invincible = true;
			s.Join(700.f);
			for (Fighter& f : s.r.d.foes) { if (f.Alive()) { f.pos = s.Him()->pos + Norm(Flat(f.pos - s.Him()->pos), {1.f, 0.f, 0.f}) * 250.f; f.pos.z = s.r.world.Ground(f.pos + Vec3(0.f, 0.f, 300.f), 900.f); s.r.d.Rouse(f); } }
			s.Run(0.3f);
			CHECKM(!Offers(s.r, Ability::LastEscort), "he is well, and it is offered");
			s.Him()->hp = s.Him()->full * 0.4f; s.Run(0.1f);
			CHECKM(Offers(s.r, Ability::LastEscort) == (on == 1), "%d: %s", on, s.r.g.prompt.text.c_str());
			if (on) { s.Tick(Use()); CHECK(s.W()->draw > 9.f); }
			s.Run(1.f);      // a bite that has begun still lands
			if (!s.Him()) { CHECK(false); return; }
			const float hp = s.Him()->hp;
			s.Run(8.f);
			mine[on] = s.Him() ? static_cast<int>(hp - s.Him()->hp + 0.5f) : 99;
			if (on)
			{
				int near_ = 0, all = 0;
				for (const Fighter& f : s.r.d.foes) { if (f.Alive()) { ++all; near_ += Dist(f.pos, s.r.g.stride.pos) < Dist(f.pos, s.Him()->pos) ? 1 : 0; } }
				CHECKM(near_ == all, "%d of %d have come to Ren", near_, all);
				s.Him()->hp = s.Him()->full * 0.3f; s.Run(4.f);
				if (s.Him()) { s.Him()->hp = s.Him()->full * 0.3f; } s.Run(0.1f);
				CHECKM(!Offers(s.r, Ability::LastEscort), "twice in one rescue");
			}
		}
		std::printf("%3.0f Hz: in eight seconds he loses %d without and %d with Last Escort\n", D(hz), mine[0], mine[1]);
		CHECK(mine[0] > 10 && mine[1] == 0);
	}
}

// ---- The way home: Lantern Line and Relief, a save in the middle, and losing him ----
/** Goes with him until it is over, one way or another. */
static float Lead_(Roadside& s, float most = 420.f)
{
	float t = 0.f;
	for (; t < most && P(s.r, s.party).duty != Duty::Gone; t += 1.f / s.rate)
	{
		if (s.r.Foes()) { for (Fighter& f : s.r.d.foes) { if (f.Alive() && f.aware) { Fell(f); } } }
		Pad p; if (s.Him() && Dist2D(s.Him()->pos, s.r.g.stride.pos) > 260.f) { p.move = Norm(Flat(s.Him()->pos - s.r.g.stride.pos)); p.sprint = Dist2D(s.Him()->pos, s.r.g.stride.pos) > 900.f; }
		s.Tick(p);
		if (s.Him() && Dist2D(s.Him()->pos, s.r.g.stride.pos) > 1500.f) { s.Join(150.f); }
	}
	return t;
}
static void TestLight()
{
	int won = 0;
	for (int skip = 0; skip < 6; ++skip)
	{
		float took[2] = {}, far[2] = {};
		bool both = true;
		Region region = Region::Count;
		for (int on = 0; on < 2; ++on)
		{
			Roadside s({}, 60.f, skip);
			if (s.party < 0 || !s.Him()) { both = false; break; }
			region = P(s.r, s.party).region;
			if (on)
			{
				Learned(s.r, {Ability::LanternLine});
				const Vec3 was = s.r.g.stride.pos;
				for (const Traffic::Haven& h : s.r.g.roads.havens)
				{
					if (h.region != region) { continue; }
					// He goes there, hangs it, and comes back. The dogs wait for nobody, so for the test they do.
					s.r.g.quests.Learn(h.id);
				}
				s.r.g.stride.pos = was;
			}
			s.Free(); s.Join(200.f);
			far[on] = s.r.g.treks.empty() ? 0.f : s.r.g.treks[0].at.back();
			const int before = s.r.g.prog.wardrobe.silver, xp = Xp(s.r);
			if (on == 0 && skip == 0)
			{
				// A save on the way: he is still there, and still on his way.
				s.Run(3.f); Reload(s.r); s.Run(1.f);
				CHECKM(s.Him() && s.r.g.Limps(s.party), "a load has lost him");
			}
			took[on] = Lead_(s);
			s.Run(0.3f);
			CHECKM(P(s.r, s.party).duty == Duty::Gone && (on || Xp(s.r) >= xp + 100) && s.r.g.prog.wardrobe.silver >= before + 40, "%s never got there: %.0f s", P(s.r, s.party).id.c_str(), D(took[on]));
			if (on) { for (const Traffic::Haven& h : s.r.g.roads.havens) { if (h.region == region) { won += s.r.g.Guests(h) == 1 && far[1] < far[0] - 1000.f ? 1 : 0; } } }
		}
		if (!both) { break; }
		std::printf("%-24s %3.0f m and %3.0f s to the nearest help, %3.0f m and %3.0f s with a light\n", GetRegion(region).name, D(far[0] / 100.f), D(took[0]), D(far[1] / 100.f), D(took[1]));
		CHECK(far[1] <= far[0] + 1.f);
	}
	CHECKM(won >= 3, "the light helped in %d lands", won);
	// Three guests, and the box is his.
	Rig r; ::Begin(r, false); Alone(r, -1); Learned(r, {Ability::LanternLine});
	const Traffic::Haven h = r.g.roads.havens[0];
	r.Teleport(h.pos + YawDir(h.yaw) * 150.f, h.yaw + 180.f); r.Run(0.3f); r.Tick(Use()); r.Run(0.2f); CHECK(r.g.Hung(h));
	for (int n = 1; n <= 3; ++n) { CHECK(r.g.prompt.verb != Verb::Ward); r.g.quests.Learn(h.id + "-" + std::to_string(n)); r.Run(0.1f); }
	const int silver = r.g.prog.wardrobe.silver, ingots = r.g.prog.wardrobe.ingots;
	CHECKM(Offers(r, Ability::LanternLine) && r.g.prompt.text.find("box") != std::string::npos, "%s", r.g.prompt.text.c_str());
	r.Tick(Use()); r.Run(0.2f);
	CHECK(r.g.prog.wardrobe.silver == silver + 180 && r.g.prog.wardrobe.ingots == ingots + 1 && r.g.prompt.verb != Verb::Ward);
	Reload(r); r.Run(0.3f); CHECK(r.g.prompt.verb != Verb::Ward && r.g.Guests(h) == 3 && r.g.Hung(h));
}
static void TestRelief()
{
	for (int on = 0; on < 2; ++on)
	{
		Roadside s({}, 60.f, 0, true);
		CHECKM(s.party >= 0 && s.Him(), "no scout is out tonight"); if (s.party < 0 || !s.Him()) { return; }
		CHECKM(s.r.g.Scouts(P(s.r, s.party)), "he knows nothing");
		if (on) { Learned(s.r, {Ability::Relief}); }
		s.Free(); s.Join(200.f);
		CHECK(s.r.g.WardName(kParties + s.party) == "the scout");
		const size_t eyes = s.r.g.MapEyes().size();
		const size_t said = s.r.said.size();
		Lead_(s); s.Run(0.3f);
		std::string word;
		for (size_t i = said; i < s.r.said.size(); ++i) { if (s.r.said[i].kind == NoteKind::Talk) { word = s.r.said[i].b; } }
		std::string told;
		for (const std::string& f : s.r.g.prog.facts) { if (f.compare(0, 5, "told-") == 0) { told = f.substr(5); } }
		std::printf("%s\n", word.c_str());
		CHECKM(told.empty() == (on == 0), "%s", told.c_str());
		if (!on) { continue; }
		const Thing* t = s.r.world.FindThing(told);
		CHECKM(t && t->kind == ThingKind::Shrine && !s.r.g.prog.shrines.count(told) && word.find(t->name) != std::string::npos, "%s", told.c_str());
		CHECKM(t && s.r.g.MapSeen(t->pos) && s.r.g.MapEyes().size() > eyes, "it is not on his map");
		Reload(s.r); CHECKM(t && s.r.g.MapSeen(t->pos), "it is gone from his map after a load");
	}
	// Losing him costs the evening, and nothing that a quest could need.
	Roadside s;
	const auto quests = s.r.g.prog.quests.size();
	s.r.d.invincible = true; s.Join(500.f); s.Him()->hp = 0.f; s.Run(0.5f);
	CHECK(!s.Him() && P(s.r, s.party).duty == Duty::Gone && s.r.g.prog.quests.size() == quests);
}

// ---- The three stats ----
static void TestStats()
{
	// Ally Guard: the same bite does less.
	const auto Bite = [](Case& c) { Ally a; a.id = 1; a.pos = {0.f, 300.f, 0.f}; a.hunted = true; a.hp = 60.f; c.d.allies.push_back(a); const int f = c.Put(Foe::Hound, 0.f, 420.f); c.d.hero.pos = {900.f, 0.f, 0.f}; c.At(f).yaw = 270.f; c.Strikes(f, 0, 0.3f, 20.f, 5.f); c.Run(0.5f); return 60.f - c.d.allies[0].hp; };
	const auto bite = Both<float>(Stat::AllyGuard, Bite);
	std::printf("a bite does %.1f, and %.1f with Ally Guard\n", D(bite.first), D(bite.second));
	CHECK(bite.first > 5.f && bite.second < bite.first * 0.95f);
	// Poise Recovery: less time on the heels.
	const auto Poise = [](Case& c) { const int f = c.Put(Foe::Watchman, 180.f); c.in.lock = f; c.d.hero.yaw = 0.f; c.Strikes(f, 0, 0.3f, 10.f, 10.f); float t = 0.f; for (int k = 0; k < 240; ++k) { c.Tick(); t += c.d.hero.act == Act::Stagger ? 1.f / 60.f : 0.f; } return t; };
	const auto poise = Both<float>(Stat::PoiseRecovery, Poise);
	std::printf("he staggers for %.2f s, and %.2f s with Poise Recovery\n", D(poise.first), D(poise.second));
	CHECK(poise.first > 0.1f && poise.second < poise.first * 0.97f);
	// Rescue Speed: sooner up, and a quicker walk.
	float lift[2] = {}, walk[2] = {};
	for (int on = 0; on < 2; ++on)
	{
		Company c(Goal::Escort, {Ability::SecondChance});
		if (on) { Give(c.r, Stat::RescueSpeed); c.r.d.hero.heals = 3; }
		CHECK(c.Him() != nullptr); if (!c.Him()) { return; }
		c.Run(0.5f); c.r.g.stride.pos = c.Him()->pos + Vec3(150.f, 0.f, 0.f); c.Him()->hp = 0.f; c.Run(0.3f); c.Tick(Use());
		while (lift[on] < 6.f && c.Him() && c.Him()->hp <= 0.f) { c.Tick(); lift[on] += 1.f / 60.f; }
		Roadside s; if (!s.Him()) { CHECK(false); return; }
		if (on) { Give(s.r, Stat::RescueSpeed); }
		s.Free(); s.Join(200.f); s.Run(0.5f);
		const float from = s.r.g.treks.empty() ? 0.f : s.r.g.treks[0].gone;
		s.Run(5.f);
		walk[on] = s.r.g.treks.empty() ? 0.f : s.r.g.treks[0].gone - from;
	}
	std::printf("up after %.2f s and %.2f s, and in five seconds %.1f m and %.1f m, with Rescue Speed\n", D(lift[0]), D(lift[1]), D(walk[0] / 100.f), D(walk[1] / 100.f));
	CHECK(lift[1] < lift[0] * 0.95f && walk[1] > walk[0] * 1.04f);
}

// ---- What a player sees of it ----
struct Glass
{
	TypeRuler ruler{AB_ROOT};
	Prefs prefs;
	Screens s;
	bool Reads(Game& g, const std::string& what)
	{
		for (int k = 0; k < 3; ++k) { s.Frame(0.0166f, g, prefs, UiInput(), 16.f / 9.f, &ruler); }
		for (const Canvas::Cmd& c : s.canvas.cmds) { if (c.kind == Canvas::Kind::Text && c.text.find(what) != std::string::npos) { return true; } }
		std::printf("   looked for \"%s\"\n", what.c_str());
		return false;
	}
};
static void TestSigns()
{
	{
		Company c(Goal::Escort, {Ability::SecondChance, Ability::HoldFast, Ability::Rally});
		CHECK(c.Him() != nullptr); if (!c.Him()) { return; }
		Glass see;
		c.Run(0.5f); c.r.g.stride.pos = c.Him()->pos + Vec3(150.f, 0.f, 0.f);
		c.r.g.lens.yaw = 180.f; c.Him()->hp = 0.f; c.Run(1.2f);
		CHECK(see.Reads(c.r.g, "Down 11") && see.Reads(c.r.g, "One healing charge"));
		Cast cast;
		for (int k = 0; k < 20; ++k) { c.Tick(); cast.Tick(1.f / 60.f, c.r.g); }
		int lying = 0; for (const auto& b : cast.bodies) { lying += b->pose.act == Act::Dead && Dist2D(b->pose.pos, c.Him()->pos) < 120.f ? 1 : 0; }
		CHECKM(lying == 1, "%d people lie where he fell", lying);
		c.Tick(Use()); c.Run(0.2f); CHECK(see.Reads(c.r.g, "Getting up"));
		c.r.g.blastIn = 0.6f; CHECK(see.Reads(c.r.g, "Brace now"));
		c.Run(2.f);
		c.Foe_(Foe::Watchman, c.Him()->pos + Vec3(900.f, 0.f, 0.f), true); ++c.r.d.cleanEnds; c.Run(0.2f); CHECK(see.Reads(c.r.g, "Steady 8"));
	}
	{
		Roadside s({Ability::LastEscort, Ability::DangerCall, Ability::StayClose});
		CHECK(s.Him() != nullptr); if (!s.Him()) { return; }
		Glass see;
		s.r.d.invincible = true; s.Join(500.f);
		for (Fighter& f : s.r.d.foes) { if (f.Alive()) { s.r.d.Rouse(f); } }
		s.Run(0.2f); s.Him()->hp = 30.f; s.Run(0.1f);
		s.r.g.lens.yaw = DirYaw(s.Him()->pos - s.r.g.stride.pos); s.Run(0.1f);
		CHECK(see.Reads(s.r.g, "Draw them all away"));
		// On a gamepad one button speaks and heals. In a fight his own wounds come first.
		for (const bool weak : {false, true})
		{
			Controls pad; Hands hands; hands.gamepad = true;
			s.r.d.hero.hp = weak ? 20.f : 100.f; s.r.d.hero.heals = 2;
			pad.Read(1.f / 60.f, hands, s.r.g, see.prefs); hands.down[static_cast<int>(Bind::Interact)] = true;
			const Pad p = pad.Read(1.f / 60.f, hands, s.r.g, see.prefs);
			CHECKM(p.heal == weak && p.interact == !weak, "hurt %d: heal %d, speak %d", weak, p.heal, p.interact);
		}
		s.r.d.hero.hp = 100.f;
		s.Tick(Use()); s.Run(0.1f); CHECK(see.Reads(s.r.g, "They want you 10"));
		s.Free(); s.Run(4.f); s.Join(150.f); s.Run(0.1f);
		// What he says comes first. Then there is room for the word of the key.
		for (int k = 0; k < 700; ++k) { see.s.Frame(0.0166f, s.r.g, see.prefs, UiInput(), 16.f / 9.f, &see.ruler); }
		CHECK(see.Reads(s.r.g, "your arm"));
	}
	// A hook, and then a light with somebody under it.
	Rig r; ::Begin(r, false); Alone(r, -1); Learned(r, {Ability::LanternLine});
	const Traffic::Haven h = r.g.roads.havens[1];
	r.Teleport(h.pos + YawDir(h.yaw) * 200.f, h.yaw + 180.f); r.Run(0.3f);
	const auto Count = [&](Piece p) { Cast c; for (int k = 0; k < 4; ++k) { c.Tick(1.f / 60.f, r.g); } int n = 0; for (const Model& m : c.models) { n += m.mesh == static_cast<int>(p) && Dist2D(m.pos, h.pos) < 300.f ? 1 : 0; } return n; };
	CHECK(Count(Piece::LanternPost) == 0 && Count(Piece::BeamPole) == 2 && Count(Piece::Chest) == 1);
	r.Tick(Use()); r.Run(0.2f);
	CHECK(Count(Piece::LanternPost) == 1 && Count(Piece::BeamPole) == 0);
	r.g.quests.Learn(h.id + "-1");
	Cast c; for (int k = 0; k < 20; ++k) { c.Tick(1.f / 60.f, r.g); }
	int under = 0; for (const auto& b : c.bodies) { under += Dist2D(b->pose.pos, h.pos) < 250.f && Dist2D(b->pose.pos, r.g.stride.pos) > 60.f ? 1 : 0; }
	CHECKM(under == 1, "%d people sit there", under);
}

int main(int argc, char** argv)
{
	const char* what = argc > 1 ? argv[1] : "all";
	const auto Want = [what](const char* n) { return !std::strcmp(what, "all") || !std::strcmp(what, n); };
	if (Want("rally")) { TestRally(); }
	if (Want("cover")) { TestCover(); }
	if (Want("arm")) { TestArm(); }
	if (Want("second")) { TestSecond(); }
	if (Want("call")) { TestCall(); }
	if (Want("stead")) { TestStead(); }
	if (Want("light")) { TestLight(); }
	if (Want("brace")) { TestBrace(); }
	if (Want("relief")) { TestRelief(); }
	if (Want("last")) { TestLast(); }
	if (Want("stats")) { TestStats(); }
	if (Want("road")) { TestRoad(); }
	if (Want("signs")) { TestSigns(); }
	return Done("resolve");
}
