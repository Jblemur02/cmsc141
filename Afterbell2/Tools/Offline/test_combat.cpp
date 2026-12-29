#include "check.h"
#include "sim.h"
using namespace ab;

static std::string gJson;
static void Init(Bench& b, std::initializer_list<Ability> have = {}, int bosses = 12)
{
	std::string err;
	b.graph.Load(gJson, err);
	b.book.Bind(&b.graph);
	for (const Ability a : have) { for (const int i : b.book.CheapestRoute(b.graph.NodeOf(a), bosses).order) { b.book.Buy(i, bosses, 1); } }
	b.d.Reset(3);
	b.d.Bind(&b.book, &b.world);
	b.d.Rest();
}
static int Foe1(Bench& b, Foe k, float x, float y = 0.f) { const int id = b.d.AddFoe(k, {x, y, 0.f}, 180.f, 1); b.d.Find(id)->aware = true; b.d.Find(id)->cool = 99.f; return id; }
/** Presses guard so that it lands `lead` seconds before a strike arrives, and reports what happened. */
static Ev GuardAt(float lead, float dt)
{
	Bench b;
	Init(b);
	const int id = Foe1(b, Foe::Watchman, 170.f);
	b.in.lock = id;
	b.d.Find(id)->cool = 0.f;
	for (float t = 0.f; t < 6.f; t += dt)
	{
		const Fighter* f = b.d.Find(id);
		if (f->act == Act::Attack && f->t >= f->mv->FirstHit() - lead) { b.in.guardHeld = true; }
		b.Tick(dt);
		for (const Event& e : b.log) { if (e.type == Ev::Parry || e.type == Ev::Block || e.type == Ev::HeroHit || e.type == Ev::GuardBreak) { return e.type; } }
	}
	return Ev::Deny;
}

static void Basics()
{
	{ // A light chain of three, each window damaging once.
		Bench b; Init(b);
		const int id = Foe1(b, Foe::Dummy, 150.f);
		b.in.lock = id;
		for (int i = 0; i < 3; ++i) { b.in.light = true; b.Run(0.30f); }
		b.Run(0.6f);
		CHECKM(b.seen[Ev::Hit] == 3, "%d hits", b.seen[Ev::Hit]);
	}
	{ // Mashing does not land a window twice.
		Bench b; Init(b);
		const int id = Foe1(b, Foe::Dummy, 150.f);
		b.in.lock = id;
		b.in.heavy = true; b.Run(1.4f);
		CHECKM(b.seen[Ev::Hit] == 1, "%d", b.seen[Ev::Hit]);
	}
	{ // The buffer holds a press for 120 ms and no longer.
		for (const float early : {0.10f, 0.20f})
		{
			Bench b; Init(b);
			b.in.lock = Foe1(b, Foe::Dummy, 150.f);
			b.in.light = true; b.Tick();
			const float open = GetWeapon(Weapon::Refrain).light[0].chainAt;
			while (b.d.hero.t < open - early) { b.Tick(1.f / 120.f); }
			b.in.light = true; b.Run(0.35f, 1.f / 120.f);
			// Hit stop stretches the wait, so compare how many swings began.
			CHECKM((b.seen[Ev::Swing] == 2) == (early < 0.12f), "early %.2f swings %d", static_cast<double>(early), b.seen[Ev::Swing]);
		}
	}
	{ // Light recovery cancels into a dodge. Heavy follow-through does not.
		Bench b; Init(b);
		b.in.light = true; b.Run(0.26f); b.in.dodge = true; b.Tick(); b.Tick();
		CHECK(b.d.hero.act == Act::Dodge);
		Bench c; Init(c);
		c.in.heavy = true; c.Run(0.50f); CHECK(c.d.hero.act == Act::Attack);
		c.in.dodge = true; c.Run(0.10f); CHECK(c.d.hero.act == Act::Attack);
	}
	for (const float dt : {1.f / 30.f, 1.f / 60.f, 1.f / 144.f})
	{ // Parry window of 150 ms at several frame rates.
		CHECKM(GuardAt(0.10f, dt) == Ev::Parry, "dt %.4f", static_cast<double>(dt));
		CHECKM(GuardAt(0.26f, dt) == Ev::Block, "dt %.4f", static_cast<double>(dt));
		CHECK(GuardAt(-0.50f, dt) == Ev::HeroHit);
	}
	{ // A perfect parry restores guard and stores one of three charges.
		Bench b; Init(b);
		const int id = Foe1(b, Foe::Watchman, 170.f);
		b.d.hero.guard = 20.f; b.in.lock = id; b.d.Find(id)->cool = 0.f;
		while (b.seen[Ev::Parry] == 0 && b.d.Now() < 6.f)
		{
			const Fighter* f = b.d.Find(id);
			b.in.guardHeld = f->act == Act::Attack && f->t >= f->mv->FirstHit() - 0.08f;
			b.Tick();
		}
		CHECK(b.d.hero.charges == 1 && b.d.hero.guard > 55.f);
		CHECK(b.d.hero.hp == 100.f);
	}
	{ // Guard break: 0.7 seconds of stagger.
		Bench b; Init(b);
		const int id = Foe1(b, Foe::Bulwark, 200.f);
		b.d.hero.guard = 5.f; b.in.lock = id; b.d.Find(id)->cool = 0.f; b.in.guardHeld = true;
		while (b.d.hero.act != Act::GuardBroken && b.d.Now() < 8.f) { b.d.hero.guard = std::min(b.d.hero.guard, 5.f); b.d.hero.parryT = 0.f; b.Tick(1.f / 120.f); if (b.d.hero.act == Act::Stagger) { b.d.hero.hp = 100.f; } }
		CHECK(b.d.hero.act == Act::GuardBroken);
		b.d.ClearFoes();
		b.in.guardHeld = false;
		float t = 0.f;
		while (b.d.hero.act == Act::GuardBroken) { b.Tick(1.f / 120.f); t += 1.f / 120.f; }
		CHECKM(std::fabs(t - 0.70f) < 0.12f, "%.3f", static_cast<double>(t));
	}
	{ // Dodge gives 180 ms of safety and unblockable attacks ignore guard.
		Bench b; Init(b);
		b.in.dodge = true; b.in.move = {0.f, 1.f, 0.f}; b.Tick(1.f / 120.f);
		float t = 0.f;
		while (b.d.hero.invuln > 0.f) { b.Tick(1.f / 120.f); t += 1.f / 120.f; }
		CHECKM(std::fabs(t - 0.18f) < 0.02f, "%.3f", static_cast<double>(t));
		Bench c; Init(c);
		c.d.StartBoss(Boss::Bellkeeper, {250.f, 0.f, 0.f}, 180.f, {}, 1500.f, false);
		Fighter* f = c.d.Find(c.d.boss.fighter);
		const float before = c.d.hero.hp;
		c.in.lock = f->id; c.in.guardHeld = true;
		for (int i = 0; i < 3000 && c.seen[Ev::Unblockable] == 0; ++i) { c.d.hero.guard = 100.f; c.d.hero.hp = 100.f; c.Tick(); }
		c.d.hero.hp = 100.f;
		c.Run(1.45f);
		CHECK(c.d.hero.hp < before);
	}
}

static void Pincers()
{
	{ // Costs one charge, lands both cuts together about 300 ms later, ends on the far side.
		Bench b; Init(b);
		const int id = Foe1(b, Foe::Dummy, 500.f);
		b.in.lock = id; b.d.hero.charges = 2; b.in.echo = true;
		const float start = b.d.Now();
		float at = 0.f;
		for (int i = 0; i < 200 && b.seen[Ev::Hit] < 2; ++i) { b.Tick(1.f / 120.f); at = b.d.Now() - start; }
		CHECK(b.seen[Ev::Hit] == 2 && b.d.hero.charges == 1);
		CHECKM(at > 0.27f && at < 0.42f, "%.3f", static_cast<double>(at));
		CHECK(b.d.hero.pos.x > 500.f);
	}
	{ // Walled in on every side: refused, and the charge is kept.
		Bench b; Init(b);
		const int id = Foe1(b, Foe::Dummy, 500.f);
		for (int i = 0; i < 24; ++i) { b.world.walls.push_back({Vec3(500.f, 0.f, 0.f) + YawDir(static_cast<float>(i) * 15.f) * 170.f, 30.f}); }
		b.in.lock = id; b.d.hero.charges = 1; b.in.echo = true; b.Run(0.5f);
		CHECK(b.seen[Ev::PincerBlocked] == 1 && b.d.hero.charges == 1 && b.seen[Ev::Hit] == 0);
	}
	{ // Wall directly behind: it finds another flank.
		Bench b; Init(b);
		const int id = Foe1(b, Foe::Dummy, 500.f);
		b.world.walls.push_back({{680.f, 0.f, 0.f}, 70.f});
		b.in.lock = id; b.d.hero.charges = 1; b.in.echo = true; b.Run(0.6f);
		CHECK(b.seen[Ev::Hit] == 2 && std::fabs(b.d.hero.pos.y) > 60.f);
	}
	{ // Blue Shift delays the stored cut until release, one second at most.
		for (const float hold : {0.6f, 3.0f})
		{
			Bench b; Init(b, {Ability::BlueShift});
			b.in.lock = Foe1(b, Foe::Dummy, 400.f); b.d.hero.charges = 1; b.in.echo = true; b.in.echoHeld = true;
			float t = 0.f, landed = 0.f;
			while (t < 2.5f && landed == 0.f) { b.in.echoHeld = t < hold; b.Tick(1.f / 120.f); t += 1.f / 120.f; if (b.seen[Ev::EchoHit]) { landed = t; } }
			const float expect = std::min(hold, 1.0f);
			CHECKM(std::fabs(landed - expect) < 0.12f, "hold %.1f landed %.2f", static_cast<double>(hold), static_cast<double>(landed));
		}
	}
	{ // Second Voice: one echo per finisher, never an echo of an echo, and swapping ends it.
		Bench b; Init(b);
		b.d.hero.slots[1] = Weapon::TollGlaive;
		b.in.lock = Foe1(b, Foe::Dummy, 150.f); b.d.hero.charges = 3; b.in.awaken = true; b.Run(0.5f);
		CHECK(b.d.hero.Awake(Weapon::Refrain) && b.d.hero.charges == 0);
		const float left = b.d.hero.awake;
		CHECK(left > 7.0f && left <= 8.0f);
		for (int i = 0; i < 3; ++i) { b.in.light = true; b.Run(0.32f); }
		b.Run(1.2f);
		CHECKM(b.seen[Ev::EchoHit] == 1, "%d echoes", b.seen[Ev::EchoHit]);
		b.in.swap = true; b.Run(0.1f);
		CHECK(b.d.hero.awake <= 0.f && b.d.hero.Current() == Weapon::TollGlaive);
	}
}

static void Weapons()
{
	// Every weapon must hurt with every move, change play when awakened, and end on time.
	for (int w = 0; w < kWeapons; ++w)
	{
		Bench b; Init(b);
		Hero& h = b.d.hero;
		h.slots[0] = h.slots[1] = static_cast<Weapon>(w);
		const int id = Foe1(b, Foe::Dummy, 150.f);
		b.in.lock = id;
		const WeaponDef& d = GetWeapon(static_cast<Weapon>(w));
		for (const Move* m : {&d.light[0], &d.light[1], &d.light[2], &d.heavy, &d.finisher, &d.plunge})
		{
			CHECK(!m->strikes.empty() && m->LastHit() <= m->total && m->chainAt >= m->strikes.front().t0);
			for (const Strike& s : m->strikes) { CHECK(s.damage > 0.f && s.t1 >= s.t0 && s.reach > 0.f); }
		}
		const Move alt = Duel::AltFinisher(static_cast<Weapon>(w));
		CHECK(alt.strikes.size() == d.finisher.strikes.size() + 1 && alt.LastHit() <= alt.total);
		b.in.light = true; b.Run(0.7f);
		CHECKM(b.seen[Ev::Hit] > 0, "%s light", d.name);
		b.d.Find(id)->pos = {150.f, 0.f, 0.f}; h.pos = {};
		b.seen.clear(); b.in.heavy = true; b.Run(1.6f);
		CHECKM(b.seen[Ev::Hit] > 0, "%s heavy", d.name);
		b.Run(1.f);
		b.d.Find(id)->pos = {150.f, 0.f, 0.f}; h.pos = {};
		h.charges = 3; b.in.awaken = true; b.Run(0.5f);
		CHECKM(h.awake > 0.f, "%s awaken", d.name);
		b.Run(9.f);
		CHECK(h.awake <= 0.f);
	}
	{ // Golden Hour waves reach foes a sweep cannot.
		Bench b; Init(b);
		Hero& h = b.d.hero; h.slots[0] = Weapon::TollGlaive; h.charges = 3;
		b.in.lock = Foe1(b, Foe::Dummy, 200.f); Foe1(b, Foe::Dummy, 900.f);
		b.in.awaken = true; b.Run(0.5f); b.in.heavy = true; b.Run(2.0f);
		CHECK(b.seen[Ev::Wave] >= 1);
		bool farHit = false;
		for (const Event& e : b.log) { farHit = farHit || (e.type == Ev::Hit && e.a == b.d.foes[1].id); }
		CHECK(farHit);
	}
	{ // Undertow: small foes come to you, you go to large ones.
		Bench b; Init(b);
		Hero& h = b.d.hero; h.slots[0] = Weapon::AnchorAxe; h.charges = 3;
		const int id = Foe1(b, Foe::Husk, 1000.f);
		b.d.Find(id)->maxHp = b.d.Find(id)->hp = 9000.f;
		b.in.lock = id; b.in.awaken = true; b.Run(0.5f); b.in.heavy = true; b.Run(1.6f);
		CHECKM(b.d.Find(id)->pos.x < 620.f, "%.0f", static_cast<double>(b.d.Find(id)->pos.x));
		Bench c; Init(c);
		c.d.hero.slots[0] = Weapon::AnchorAxe; c.d.hero.charges = 3; c.d.invincible = true;
		c.d.StartBoss(Boss::PorcelainRegent, {1100.f, 0.f, 0.f}, 180.f, {}, 2500.f, false);
		c.in.lock = c.d.boss.fighter; c.d.Find(c.d.boss.fighter)->cool = 99.f;
		c.in.awaken = true; c.Run(0.5f); c.in.heavy = true; c.Run(1.7f);
		CHECK(c.d.hero.pos.x > 500.f);
	}
	{ // Heartfire stores blocked force and spends it on a delayed eruption.
		Bench b; Init(b);
		Hero& h = b.d.hero; h.slots[0] = Weapon::CinderMaul; h.charges = 3; h.stored = 80.f;
		b.in.lock = Foe1(b, Foe::Dummy, 200.f); b.in.awaken = true; b.Run(0.5f); b.in.heavy = true; b.Run(2.4f);
		CHECK(b.seen[Ev::Eruption] == 1 && h.stored == 0.f);
	}
	{ // Winter Gate sends projectiles home.
		Bench b; Init(b);
		Hero& h = b.d.hero; h.slots[0] = Weapon::FrostShield; h.charges = 3;
		const int id = Foe1(b, Foe::Slinger, 1100.f);
		b.in.lock = id; b.in.awaken = true; b.Run(0.5f); b.d.Find(id)->cool = 0.f; b.Run(3.5f);
		CHECK(b.seen[Ev::Deflect] >= 1 && b.d.hero.hp == 100.f);
	}
	{ // Return Tide goes back once.
		Bench b; Init(b);
		Hero& h = b.d.hero; h.slots[0] = Weapon::OarOfNight; h.charges = 3;
		b.in.awaken = true; b.Run(0.5f);
		const Vec3 mark = h.pos;
		h.pos = {1000.f, 300.f, 0.f};
		b.in.awaken = true; b.Run(0.4f);
		CHECK(Dist2D(h.pos, mark) < 60.f);
		b.Run(1.f); h.pos = {900.f, 0.f, 0.f}; b.in.awaken = true; b.Run(0.4f);
		CHECK(Dist2D(h.pos, mark) > 500.f);
	}
	{ // Prism: a thrust trades places with the figure a dodge left behind.
		Bench b; Init(b);
		Hero& h = b.d.hero; h.slots[0] = Weapon::ShardRapier; h.charges = 3;
		b.in.awaken = true; b.Run(0.5f); b.in.move = {0.f, 1.f, 0.f}; b.in.dodge = true; b.Tick(); b.in.move = {}; b.Run(0.6f);
		b.in.heavy = true; b.Run(1.2f);
		CHECK(b.seen[Ev::DecoySwap] == 1);
	}
	{ // Red Loom trips a pursuer that crosses the wire.
		Bench b; Init(b);
		Hero& h = b.d.hero; h.slots[0] = Weapon::SpindleKnives; h.charges = 3;
		b.in.awaken = true; b.Run(0.5f);
		h.pos = {0.f, -250.f, 0.f}; b.in.light = true; b.Run(0.7f); h.pos = {0.f, 250.f, 0.f}; b.in.light = true; b.Run(0.7f);
		h.pos = {-500.f, 0.f, 0.f};
		const int id = b.d.AddFoe(Foe::Bulwark, {500.f, 0.f, 0.f}, 180.f, 1); b.d.Find(id)->aware = true; b.d.Find(id)->cool = 99.f;
		b.Run(3.5f);
		bool tripped = false;
		for (const Event& e : b.log) { tripped = tripped || (e.type == Ev::Trial && e.a == static_cast<int>(Weapon::SpindleKnives)); }
		CHECK(tripped);
	}
	{ // Silent Rain falls on the target, not along the arrow.
		Bench b; Init(b);
		Hero& h = b.d.hero; h.slots[0] = Weapon::HushBow; h.charges = 3;
		b.in.lock = Foe1(b, Foe::Dummy, 1200.f); Foe1(b, Foe::Dummy, 1250.f, 120.f); Foe1(b, Foe::Dummy, 1250.f, -120.f);
		b.in.awaken = true; b.Run(0.5f); b.in.heavy = true; b.Run(2.8f);
		int bestCatch = 0;
		for (const Event& e : b.log) { if (e.type == Ev::Trial && e.a == static_cast<int>(Weapon::HushBow)) { bestCatch = std::max(bestCatch, e.b); } }
		CHECKM(b.seen[Ev::Volley] == 1 && bestCatch == 3, "%d", bestCatch);
	}
}

static void Abilities()
{
	{ // Draw Cut from a sprint, Turnstile, Riven Steel, Rainfall gating.
		Bench b; Init(b, {Ability::DrawCut});
		b.in.lock = Foe1(b, Foe::Dummy, 420.f); b.in.sprinting = true; b.in.light = true; b.Run(0.5f);
		CHECK(b.seen[Ev::Hit] == 1);
		Bench c; Init(c);
		c.in.lock = Foe1(c, Foe::Dummy, 420.f); c.in.sprinting = true; c.in.light = true; c.Run(0.5f);
		CHECK(c.seen[Ev::Hit] == 0);
		Bench p; Init(p);
		p.Jump(); p.Run(0.2f); p.in.heavy = true; p.Run(0.2f);
		CHECK(p.seen[Ev::Deny] == 1);
		Bench q; Init(q, {Ability::Rainfall});
		q.in.lock = Foe1(q, Foe::Dummy, 90.f); q.Jump(); q.Run(0.3f); q.in.heavy = true; q.Run(1.0f);
		CHECKM(q.seen[Ev::Hit] == 1, "%d", q.seen[Ev::Hit]);
	}
	{ // Rising Edge lifts a light foe and not a heavy one.
		for (const Foe k : {Foe::Watchman, Foe::Bulwark})
		{
			Bench b; Init(b, {Ability::RisingEdge});
			const int id = Foe1(b, k, 150.f);
			b.d.Find(id)->hp = b.d.Find(id)->maxHp = 900.f;
			b.in.lock = id; b.in.light = true; b.Run(0.30f); b.in.light = true; b.in.lightHeld = true; b.Run(0.75f);
			float top = 0.f;
			for (int i = 0; i < 30; ++i) { top = std::max(top, b.d.Find(id)->pos.z); b.Tick(); }
			CHECKM((top > 40.f) == (k == Foe::Watchman), "%.0f", static_cast<double>(top));
		}
	}
	{ // Quiet End lands a delayed cut after a clean chain.
		Bench b; Init(b, {Ability::QuietEnd});
		b.in.lock = Foe1(b, Foe::Dummy, 150.f);
		for (int i = 0; i < 3; ++i) { b.in.light = true; b.Run(0.30f); }
		b.Run(0.45f); b.in.sheathe = true; b.Run(1.2f);
		CHECKM(b.seen[Ev::Hit] == 4, "%d", b.seen[Ev::Hit]);
	}
	{ // Interception returns an ordinary projectile and it hurts the thrower.
		Bench b; Init(b, {Ability::Interception});
		const int id = Foe1(b, Foe::Slinger, 900.f);
		const float hp = b.d.Find(id)->hp;
		b.in.lock = id; b.d.Find(id)->cool = 0.f;
		for (int i = 0; i < 400; ++i)
		{
			bool close = false;
			for (const Shot& s : b.d.shots) { close = close || (!s.hero && Dist(s.pos, b.d.hero.pos + Vec3(0, 0, 90)) < 190.f); }
			b.in.guardHeld = close;
			b.Tick();
		}
		CHECK(b.seen[Ev::Deflect] >= 1 && (!b.d.Find(id) || b.d.Find(id)->hp < hp));
	}
	{ // Still Water after three parries in a row. Last Thread frees a broken guard once per fight.
		Bench b; Init(b, {Ability::StillWater});
		b.d.StartBoss(Boss::PorcelainRegent, {500.f, 0.f, 0.f}, 180.f, {}, 1500.f, false);
		Bot bot; bot.useSkills = false;
		for (int i = 0; i < 3600 && b.seen[Ev::Wave] == 0; ++i) { bot.Think(b, 1.f / 60.f); b.in.light = b.in.heavy = false; b.Tick(); b.d.hero.hp = 100.f; }
		CHECK(b.seen[Ev::Wave] >= 1);
		Bench c; Init(c, {Ability::LastThread});
		c.d.hero.act = Act::GuardBroken; c.d.hero.hold = 0.7f; c.in.guardHeld = true; c.Tick();
		CHECK(c.d.hero.act == Act::Dodge && c.d.hero.guard > 0.f);
	}
	{ // Last Crossing survives one lethal strike between rests.
		Bench b; Init(b, {Ability::LastCrossing});
		b.d.StartBoss(Boss::Bellkeeper, {250.f, 0.f, 0.f}, 180.f, {}, 1500.f, false);
		b.d.hero.hp = 1.f;
		b.Run(12.f);
		CHECK(b.seen[Ev::LastCrossing] == 1 && b.seen[Ev::HeroDown] == 1);
	}
	{ // All ten arts: each needs its skill, does something, and goes on cooldown.
		for (int a = 0; a < 10; ++a)
		{
			Bench no; Init(no);
			no.d.hero.arts[0] = a; no.in.art = 0; no.Run(0.2f);
			CHECK(no.seen[Ev::Deny] == 1 && no.seen[Ev::Art] == 0);
			Bench b; Init(b, {GetArt(a).ability});
			b.d.hero.arts[0] = a; b.d.hero.charges = 3; b.d.hero.hp = 40.f;
			const int x = Foe1(b, Foe::Watchman, 420.f), y = Foe1(b, Foe::Watchman, 480.f, 160.f);
			b.d.Find(x)->mark = b.d.Find(y)->mark = 9.f;
			const float total = b.d.Find(x)->hp + b.d.Find(y)->hp, hp = b.d.hero.hp;
			b.in.lock = x; b.in.art = 0; b.Run(1.2f);
			CHECKM(b.seen[Ev::Art] == 1 && b.d.hero.artCool[a] > 0.f, "art %d", a);
			const bool changed = b.d.Find(x)->hp + b.d.Find(y)->hp < total - 1.f || b.d.hero.hp > hp || !b.d.props.empty() || b.d.Find(x)->act == Act::Suspended || b.seen[Ev::Mark] > 0;
			CHECKM(changed, "art %d had no effect", a);
			b.in.art = 0; b.Run(0.2f);
			CHECK(b.seen[Ev::Art] == 1);
		}
	}
	{ // Full Chorus ends Second Voice early and replays the last cuts in order.
		Bench b; Init(b, {Ability::FullChorus});
		b.in.lock = Foe1(b, Foe::Dummy, 150.f); b.d.hero.charges = 3; b.in.awaken = true; b.Run(0.5f);
		for (int i = 0; i < 3; ++i) { b.in.light = true; b.Run(0.32f); }
		b.Run(0.8f);
		const int before = b.seen[Ev::EchoHit];
		b.in.awaken = true; b.Run(1.2f);
		CHECKM(b.d.hero.awake <= 0.f && b.seen[Ev::EchoHit] == before + 3, "%d", b.seen[Ev::EchoHit] - before);
	}
}

struct Result { bool won, lost; float time; float hp; int heals, parries, exposed; };
static Result Fight(Boss who, float skill, uint32_t seed, bool grown)
{
	Bench b; Init(b);
	if (grown)
	{
		for (const Ability a : {Ability::LastWord, Ability::ReturnStroke, Ability::BlueShift}) { for (const int i : b.book.CheapestRoute(b.graph.NodeOf(a), 6).order) { b.book.Buy(i, 6, 1); } }
		b.d.hero.slots[1] = Weapon::TollGlaive;
	}
	b.d.Reset(seed);
	b.d.Rest();
	b.d.StartBoss(who, {700.f, 0.f, 0.f}, 180.f, {}, 1500.f, false);
	b.d.hero.pos = {-300.f, 0.f, 0.f};
	Bot bot; bot.skill = skill; bot.rng = Rng(seed * 31u);
	const float dt = 1.f / 60.f;
	float t = 0.f;
	while (t < 420.f && b.seen[Ev::BossDown] == 0 && b.seen[Ev::HeroDown] == 0) { bot.Think(b, dt); b.Tick(dt); t += dt; }
	return {b.seen[Ev::BossDown] > 0, b.seen[Ev::HeroDown] > 0, t, b.d.hero.hp, b.d.hero.heals, b.seen[Ev::Parry], b.seen[Ev::Expose]};
}

static void Bosses()
{
	std::printf("%-20s %-28s %-28s %s\n", "boss", "reads every cue", "reads 3 in 4", "answers nothing");
	for (int i = 0; i < kBosses; ++i)
	{
		const Boss who = static_cast<Boss>(i);
		if (!GetBoss(who).built) { std::printf("%-20s not built yet\n", GetBoss(who).id); continue; }
		int win = 0, good = 0, idle = 0;
		float t = 0.f, gt = 0.f;
		int exposed = 0;
		const int n = 8;
		for (int s = 0; s < n; ++s)
		{
			const Result r = Fight(who, 0.97f, static_cast<uint32_t>(s + 1), i > 1);
			win += r.won; t += r.time; exposed += r.exposed;
			const Result g = Fight(who, 0.75f, static_cast<uint32_t>(s + 1), i > 1);
			good += g.won; gt += g.time;
			idle += Fight(who, 0.0f, static_cast<uint32_t>(s + 1), i > 1).won;
		}
		std::printf("%-20s %d/%d  %3.0fs  opened %3.1fx    %d/%d  %3.0fs               %d/%d\n", GetBoss(who).id, win, n, static_cast<double>(t / n), static_cast<double>(exposed) / n, good, n, static_cast<double>(gt / n), idle, n);
		CHECKM(win >= n - 1, "%s must be beatable by a player who reads cues", GetBoss(who).name);
		CHECKM(idle <= 2, "%s must punish a player who ignores cues", GetBoss(who).name);
		CHECKM(t / n > 35.f && t / n < 240.f, "%s lasts %.0f s", GetBoss(who).name, static_cast<double>(t / n));
		CHECKM(exposed >= n, "%s mechanic never opened him", GetBoss(who).name);
	}
}

int main()
{
	gJson = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	Basics();
	Pincers();
	Weapons();
	Abilities();
	Bosses();
	return Done("combat");
}
