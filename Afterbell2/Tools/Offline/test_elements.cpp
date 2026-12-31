// The eight elements: what each does to a foe, what it does not do, how it is woken and kept, and what they do to each other.
#include "rig.h"
#include <set>
using namespace ab;

static std::string gJson;
static void Init(Bench& b)
{
	std::string err;
	b.graph.Load(gJson, err);
	b.book.Bind(&b.graph);
	b.d.Reset(3);
	b.d.Bind(&b.book, &b.world);
	b.d.Rest();
	b.in.lock = -1;
}
static void Cast(Bench& b, Element e, bool other = false) { b.d.hero.element = e; b.in.cast = true; b.in.castOther = other; b.Tick(); b.in.cast = b.in.castOther = false; }
static Fighter& Foe_(Bench& b, int id) { static Fighter none; Fighter* f = b.d.Find(id); return f ? *f : none; }
static int Props(const Bench& b, PropKind k) { int n = 0; for (const Prop& p : b.d.props) { n += p.kind == k && p.alive && p.life > 0.f ? 1 : 0; } return n; }
static double D(float v) { return static_cast<double>(v); }

static void Lightning()
{
	{
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Watchman, {900.f, 0.f, 0.f}, 180.f, -1), other = b.d.AddFoe(Foe::Watchman, {900.f, 300.f, 0.f}, 180.f, -1);
		const float hp = b.d.Find(id)->hp;
		b.in.aimYaw = 0.f;
		Cast(b, Element::Lightning); b.Run(0.1f);
		CHECK(b.seen[Ev::Cast] == 1); CHECKM(b.seen[Ev::Bolt] == 1, "%d bolts on a dry foe", b.seen[Ev::Bolt]);
		CHECK(b.d.Find(id)->hp < hp && b.d.Find(id)->act == Act::Stagger); CHECK(b.d.Find(other)->hp >= hp);
		CHECK(b.d.hero.infuse > 5.f && b.d.hero.infused == Element::Lightning);
		// Straight away again: refused, and it says for how long. Another element is ready all the same.
		Cast(b, Element::Lightning); CHECK(b.seen[Ev::Cast] == 1 && b.seen[Ev::Deny] >= 1);
		b.Run(0.6f); Cast(b, Element::Fire); b.Run(0.1f); CHECK(b.seen[Ev::Cast] == 2 && b.d.hero.infused == Element::Fire);
		b.d.foes.clear(); b.Run(5.6f); Cast(b, Element::Lightning); b.Run(0.1f); CHECK(b.seen[Ev::Cast] == 3);
	}
	{
		// Rain: the bolt leaps to two more, each of them once, never to one behind a wall or too far off.
		Bench b; Init(b); b.d.raining = true;
		b.d.AddFoe(Foe::Watchman, {700.f, 0.f, 0.f}, 180.f, -1);
		const int l = b.d.AddFoe(Foe::Watchman, {760.f, 340.f, 0.f}, 180.f, -1), k = b.d.AddFoe(Foe::Watchman, {760.f, -340.f, 0.f}, 180.f, -1), far_ = b.d.AddFoe(Foe::Watchman, {760.f, 1900.f, 0.f}, 180.f, -1);
		const float hp = b.d.Find(l)->hp;
		Cast(b, Element::Lightning); b.Run(0.1f);
		CHECKM(b.seen[Ev::Bolt] == 3, "%d bolts in the rain", b.seen[Ev::Bolt]);
		CHECK(b.d.Find(l)->hp < hp && b.d.Find(k)->hp < hp); CHECK(b.d.Find(far_)->hp >= hp);
		std::multiset<int> hit; for (const Event& e : b.log) { if (e.type == Ev::Bolt) { hit.insert(e.b); } }
		for (const int id : hit) { CHECK(hit.count(id) == 1); }
	}
	{
		Bench b; Init(b); b.d.raining = true; b.world.walls.push_back({{730.f, 170.f, 0.f}, 60.f});
		b.d.AddFoe(Foe::Watchman, {700.f, 0.f, 0.f}, 180.f, -1);
		const int l = b.d.AddFoe(Foe::Watchman, {760.f, 340.f, 0.f}, 180.f, -1);
		const float hp = b.d.Find(l)->hp;
		Cast(b, Element::Lightning); b.Run(0.05f); CHECKM(b.d.Find(l)->hp >= hp, "the arc went through a wall");
	}
	{
		// Nobody there: it still strikes what the reticle rests on.
		Bench b; Init(b); b.in.aimPoint = {500.f, 0.f, 0.f}; Cast(b, Element::Lightning); b.Run(0.05f); CHECK(b.seen[Ev::Bolt] == 1);
	}
}

static void Others()
{
	{
		// Burning, then a heavy blow: the flame bursts onto whoever stands near.
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Bulwark, {260.f, 0.f, 0.f}, 180.f, -1), near_ = b.d.AddFoe(Foe::Bulwark, {300.f, 190.f, 0.f}, 180.f, -1);
		Cast(b, Element::Fire); b.Run(0.05f);
		CHECK(b.d.Find(id)->burn > 3.f);
		b.d.Find(near_)->burn = 0.f;
		const float hp = b.d.Find(near_)->hp, own = b.d.Find(id)->hp;
		b.Run(0.7f); CHECKM(b.d.Find(id)->hp < own, "fire does not burn on");
		for (int i = 0; i < 200 && b.seen[Ev::Burst] == 0; ++i) { b.d.hero.hp = 100.f; b.in.lock = id; b.in.heavy = i % 30 == 0; b.Tick(); }
		CHECKM(b.seen[Ev::Burst] >= 1, "a heavy cut on a burning foe did not burst"); CHECK(b.d.Find(near_)->hp < hp || b.d.Find(near_)->act == Act::Dead);
	}
	{
		// Cold slows an ordinary foe on its way over.
		float gone[2] = {};
		for (int cold = 0; cold < 2; ++cold)
		{
			Bench b; Init(b);
			const int id = b.d.AddFoe(Foe::Watchman, {500.f, 0.f, 0.f}, 180.f, -1);
			b.d.Find(id)->aware = true; b.d.Find(id)->pos.x = 1100.f;
			if (cold) { b.d.Find(id)->chill = 5.f; }
			b.Run(1.2f);
			gone[cold] = 1100.f - b.d.Find(id)->pos.x;
		}
		std::printf("  a guard covers %.0f cm, chilled %.0f\n", static_cast<double>(gone[0]), static_cast<double>(gone[1]));
		CHECK(gone[1] < gone[0] * 0.75f);
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Watchman, {300.f, 0.f, 0.f}, 180.f, -1);
		Cast(b, Element::Frost); b.Run(0.05f); CHECK(b.d.Find(id)->chill > 3.f && b.d.Find(id)->Alive());
	}
	{
		// Wind sends an arrow home.
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Slinger, {1300.f, 0.f, 0.f}, 180.f, -1);
		b.d.Find(id)->aware = true;
		for (int i = 0; i < 900 && b.d.shots.empty(); ++i) { b.d.hero.hp = 100.f; b.Tick(); }
		CHECK(!b.d.shots.empty());
		for (int i = 0; i < 200 && !b.d.shots.empty() && Dist(b.d.shots[0].pos, b.d.hero.pos) > 600.f; ++i) { b.Tick(); }
		CHECK(b.d.shots.empty() || !b.d.shots[0].hero);
		const Vec3 to = b.d.Find(id)->pos - b.d.hero.pos;
		b.in.aimYaw = DirYaw(to);
		Cast(b, Element::Wind);
		CHECKM(!b.d.shots.empty() && b.d.shots[0].hero, "the arrow flies on");
	}
	{
		// Light foes are thrown back by a gale.
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Watchman, {300.f, 0.f, 0.f}, 180.f, -1);
		Cast(b, Element::Wind); b.Run(0.5f); CHECKM(b.d.Find(id)->pos.x > 360.f, "pushed to %.0f", static_cast<double>(b.d.Find(id)->pos.x));
	}
}

static void Water()
{
	{
		// The surge soaks everyone before her, puts fires out, pushes light bodies, and a wall keeps what is behind it dry.
		Bench b; Init(b); b.world.walls.push_back({{300.f, -300.f, 0.f}, 70.f});
		const int id = b.d.AddFoe(Foe::Watchman, {400.f, 0.f, 0.f}, 180.f, -1), side = b.d.AddFoe(Foe::Watchman, {400.f, 260.f, 0.f}, 180.f, -1), dry = b.d.AddFoe(Foe::Watchman, {420.f, -420.f, 0.f}, 180.f, -1), back = b.d.AddFoe(Foe::Watchman, {-300.f, 0.f, 0.f}, 0.f, -1);
		Foe_(b, id).burn = 5.f; b.d.hero.burn = 4.f;
		Cast(b, Element::Water);
		CHECKM(Foe_(b, id).wet <= 0.f, "the water was there before it could run"); CHECK(b.d.hero.burn <= 0.f);
		b.Run(0.7f);
		CHECK(Foe_(b, id).wet > 6.f && Foe_(b, side).wet > 6.f && Foe_(b, id).burn <= 0.f); CHECKM(Foe_(b, dry).wet <= 0.f, "water went through a wall"); CHECK(Foe_(b, back).wet <= 0.f);
		CHECKM(Foe_(b, id).pos.x > 440.f, "pushed to %.0f", D(Foe_(b, id).pos.x));
	}
	{
		// Two casts together: a bolt into dry ranks strikes one, into soaked ones three.
		int bolts[2] = {};
		for (int wet = 0; wet < 2; ++wet)
		{
			Bench b; Init(b);
			for (int i = -1; i < 2; ++i) { b.d.AddFoe(Foe::Bulwark, {480.f, 230.f * static_cast<float>(i), 0.f}, 180.f, -1); }
			if (wet) { Cast(b, Element::Water); b.Run(0.7f); }
			Cast(b, Element::Lightning); b.Run(0.1f);
			bolts[wet] = b.seen[Ev::Bolt];
		}
		std::printf("  a bolt into dry ranks strikes %d, into soaked ones %d\n", bolts[0], bolts[1]);
		CHECK(bolts[0] == 1 && bolts[1] == 3);
	}
	{
		// Mastery widens the wave. A heavy stays put but is wet all the same.
		for (int deep = 0; deep < 2; ++deep)
		{
			Bench b; Init(b); b.d.hero.elementDepth[4] = deep;
			const int wide = b.d.AddFoe(Foe::Bulwark, YawDir(68.f) * 450.f, 180.f, -1), far_ = b.d.AddFoe(Foe::Bulwark, {800.f, 0.f, 0.f}, 180.f, -1);
			Cast(b, Element::Water); b.Run(1.1f);
			CHECKM((Foe_(b, wide).wet > 0.f) == (deep == 1) && (Foe_(b, far_).wet > 0.f) == (deep == 1), "deep %d: %.1f %.1f", deep, D(Foe_(b, wide).wet), D(Foe_(b, far_).wet));
		}
	}
	{
		// The other form is asked for but not yet hers: the ordinary one comes. Then the whirlpool drags feet to its middle.
		Bench b; Init(b);
		Cast(b, Element::Water, true); CHECK(Props(b, PropKind::Surge) == 1 && Props(b, PropKind::Whirl) == 0);
		float left[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Bench w; Init(w); w.d.hero.elementOther[4] = true; w.in.aimPoint = {500.f, 0.f, 0.f};
			const int id = w.d.AddFoe(Foe::Husk, {560.f, 330.f, 0.f}, 180.f, -1);
			if (on) { w.in.lock = w.d.AddFoe(Foe::Dummy, {520.f, 0.f, 0.f}, 180.f, -1); Cast(w, Element::Water, true); CHECK(Props(w, PropKind::Whirl) == 1 && Props(w, PropKind::Surge) == 0); }
			w.Run(1.6f);
			left[on] = Dist2D(Foe_(w, id).pos, {520.f, 0.f, 0.f});
			if (on) { CHECK(Foe_(w, id).wet > 0.f); w.Run(3.5f); CHECK(Props(w, PropKind::Whirl) == 0); }
		}
		std::printf("  a husk stands %.0f cm from the middle, with a whirlpool %.0f\n", D(left[0]), D(left[1]));
		CHECK(left[1] < left[0] * 0.5f);
	}
}

static void Stone()
{
	{
		// Arrows end on the wall and the wall wears. Without it they arrive.
		int hits[2] = {};
		for (int wall = 0; wall < 2; ++wall)
		{
			Bench b; Init(b);
			const int id = b.d.AddFoe(Foe::Slinger, {1300.f, 0.f, 0.f}, 180.f, -1);
			Foe_(b, id).aware = true;
			for (int i = 0; i < 1200 && b.d.shots.empty(); ++i) { b.Tick(); }
			const float hp = b.d.hero.hp;
			if (wall) { b.in.aimYaw = DirYaw(Foe_(b, id).pos); Cast(b, Element::Stone); CHECK(b.seen[Ev::Raise] == 1); }
			b.Run(1.4f);
			hits[wall] = b.d.hero.hp < hp ? 1 : 0;
			if (wall) { bool worn = false; for (const Prop& p : b.d.props) { worn = worn || (p.kind == PropKind::Rampart && p.hp < 100.f); } CHECKM(worn, "the arrow left no mark"); }
		}
		CHECKM(hits[0] == 1 && hits[1] == 0, "an arrow hit %d without and %d with the wall", hits[0], hits[1]);
	}
	{
		// A blow over the wall is spent on it, for as long as it stands. A crushing one breaks it.
		float hurt[2] = {};
		for (int wall = 0; wall < 2; ++wall)
		{
			Bench b; Init(b);
			if (wall) { Cast(b, Element::Stone); }
			b.Run(0.5f);
			const int id = b.d.AddFoe(Foe::Halberdier, {300.f, 0.f, 0.f}, 180.f, -1);
			const float hp = b.d.hero.hp;
			for (int i = 0; i < 60 * 5; ++i) { Foe_(b, id).pos = {300.f, 0.f, 0.f}; Foe_(b, id).aware = true; b.Tick(); }
			hurt[wall] = hp - b.d.hero.hp;
		}
		std::printf("  a halberd takes %.0f, and %.0f through a wall\n", D(hurt[0]), D(hurt[1]));
		CHECK(hurt[0] > 10.f && hurt[1] <= 0.f);
	}
	{
		// The first charge that meets it is thrown back, the next only stopped. Nothing goes through.
		Bench b; Init(b); Cast(b, Element::Stone); b.Run(0.45f);
		CHECK(b.d.WallBetween({0.f, 0.f, 100.f}, {600.f, 0.f, 100.f}) >= 0 && b.d.WallBetween({0.f, 0.f, 100.f}, {0.f, 600.f, 100.f}) < 0 && b.d.WallBetween({0.f, 0.f, 260.f}, {600.f, 0.f, 260.f}) < 0);
		int thrown = 0, leaps = 0;
		for (int n = 0; n < 2; ++n)
		{
			const int id = b.d.AddFoe(Foe::Hound, {400.f, 0.f, 0.f}, 180.f, -1);
			Foe_(b, id).aware = true; Foe_(b, id).cool = 0.f;
			bool leapt = false;
			for (int i = 0; i < 200 && !leapt; ++i) { b.Tick(); leapt = Foe_(b, id).act == Act::Attack; }
			leaps += leapt ? 1 : 0;
			for (int i = 0; i < 80; ++i) { b.Tick(); CHECKM(Foe_(b, id).pos.x > 190.f, "the hound is at %.0f", D(Foe_(b, id).pos.x)); if (Foe_(b, id).act == Act::Stagger) { ++thrown; break; } }
			b.d.foes.clear();
		}
		CHECKM(leaps == 2 && thrown == 1, "%d leaps, %d thrown back", leaps, thrown);
	}
	{
		// A guardian's charge breaks it. She keeps her health, he loses posture, and he is not held.
		float hurt[2] = {}, left = 0.f, full = 0.f;
		for (int wall = 0; wall < 2; ++wall)
		{
			Bench b; Init(b);
			b.d.StartBoss(Boss::SnowMarshal, {1100.f, 0.f, 0.f}, 180.f, {}, 2000.f, false);
			Fighter& m = Foe_(b, b.d.boss.fighter);
			b.in.lock = m.id;
			const Move* charge = nullptr;
			for (const BossMove& x : GetBoss(Boss::SnowMarshal).moves) { if (x.move.clip == Clip::Charge) { charge = &x.move; } }
			CHECK(charge != nullptr);
			for (int i = 0; i < 60 * 40 && !(m.act == Act::Attack && m.mv == charge); ++i) { b.d.hero.invuln = 1.f; m.pos = {1100.f, 0.f, 0.f}; b.Tick(); }
			CHECK(m.mv == charge);
			b.d.hero.invuln = 0.f; b.d.hero.pos = {}; b.d.hero.hp = 100.f;
			b.Run(0.3f); if (wall) { Cast(b, Element::Stone); }
			full = m.guard;
			bool stunned = false;
			for (int i = 0; i < 60 * 3; ++i) { b.d.hero.pos = {}; b.Tick(); stunned = stunned || m.act == Act::Stagger; if (m.act != Act::Attack) { break; } }
			hurt[wall] = 100.f - b.d.hero.hp;
			if (wall) { left = m.guard; CHECK(!stunned && Props(b, PropKind::Rampart) == 0); }
		}
		std::printf("  the Marshal's charge takes %.0f, behind a wall %.0f, and costs him %.0f posture\n", D(hurt[0]), D(hurt[1]), D(full - left));
		CHECK(hurt[0] > 15.f && hurt[1] <= 0.f && full - left > 10.f);
	}
	{
		// Never inside a body, never across the only way out, never from the air.
		Bench b; Init(b);
		b.d.AddFoe(Foe::Watchman, {190.f, 0.f, 0.f}, 180.f, -1); b.d.bystanders.push_back({200.f, 110.f, 0.f});
		Cast(b, Element::Stone);
		for (const Prop& p : b.d.props) { if (p.kind == PropKind::Rampart) { for (const Vec3& v : {Vec3(190.f, 0.f, 0.f), Vec3(200.f, 110.f, 0.f), Vec3()}) { const Vec3 d = v - p.pos; CHECKM(std::fabs(Dot(d, YawDir(p.yaw))) > 22.f + 34.f || std::fabs(Dot(d, YawRight(p.yaw))) > p.radius + 34.f, "a wall stands in somebody"); } } }
		Bench c; Init(c); // a passage three metres wide, closed behind her
		for (int i = -8; i < 14; ++i) { for (const float y : {-190.f, 190.f}) { c.world.walls.push_back({{static_cast<float>(i) * 50.f, y, 0.f}, 40.f}); } }
		for (int i = -3; i < 4; ++i) { c.world.walls.push_back({{-300.f, static_cast<float>(i) * 50.f, 0.f}, 40.f}); }
		Cast(c, Element::Stone);
		if (Props(c, PropKind::Rampart) > 0)
		{
			for (const Prop& p : c.d.props) { if (p.kind == PropKind::Rampart) { CHECKM(std::min(150.f - (p.pos.y + p.radius), 150.f + (p.pos.y - p.radius)) > 68.f || std::max(150.f - (p.pos.y + p.radius), 150.f + (p.pos.y - p.radius)) > 100.f, "no gap to walk through"); CHECK(p.radius < 120.f); } }
		}
		else { CHECK(c.seen[Ev::Deny] >= 1 && c.d.hero.elementCool[5] <= 0.f); }
		Bench n; Init(n); // narrower still: refused, and nothing is spent
		for (int i = -8; i < 14; ++i) { for (const float y : {-110.f, 110.f}) { n.world.walls.push_back({{static_cast<float>(i) * 50.f, y, 0.f}, 40.f}); } }
		Cast(n, Element::Stone); CHECK(Props(n, PropKind::Rampart) == 0 && n.seen[Ev::Deny] == 1 && n.seen[Ev::Cast] == 0 && n.d.hero.elementCool[5] <= 0.f && n.d.hero.infuse <= 0.f);
		Bench a; Init(a); a.Jump(); a.Run(0.1f); Cast(a, Element::Stone); CHECK(Props(a, PropKind::Rampart) == 0 && a.d.hero.elementCool[5] <= 0.f);
	}
	{
		// Mastery makes it stand longer and take more. It falls by itself.
		float stood[2] = {}, hp[2] = {};
		for (int deep = 0; deep < 2; ++deep)
		{
			Bench b; Init(b); b.d.hero.elementDepth[5] = deep; Cast(b, Element::Stone);
			for (const Prop& p : b.d.props) { if (p.kind == PropKind::Rampart) { hp[deep] = p.hp; } }
			while (Props(b, PropKind::Rampart) > 0 && stood[deep] < 30.f) { b.Tick(); stood[deep] += 1.f / 60.f; }
		}
		CHECKM(stood[0] > 7.5f && stood[0] < 8.5f && stood[1] > stood[0] + 1.f && hp[1] > hp[0] * 1.5f, "%.1f s, %.1f s", D(stood[0]), D(stood[1]));
	}
	{
		// The crack is narrow, reaches far and stops at a wall.
		Bench b; Init(b); b.d.hero.elementOther[5] = true; b.world.walls.push_back({{500.f, 600.f, 0.f}, 80.f});
		const int hit = b.d.AddFoe(Foe::Watchman, {800.f, 0.f, 0.f}, 180.f, -1), side = b.d.AddFoe(Foe::Watchman, {500.f, 160.f, 0.f}, 180.f, -1);
		const float g = Foe_(b, hit).guard;
		Cast(b, Element::Stone, true); b.Run(0.3f); CHECK(Foe_(b, hit).guard >= g); b.Run(0.6f);
		CHECK(Foe_(b, hit).guard < g - 20.f); CHECK(Foe_(b, side).guard >= Foe_(b, side).maxGuard);
	}
}

static void Wood()
{
	{
		// A bound foe goes nowhere, still strikes, and cannot be tied again at once.
		float gone[2] = {};
		for (int tie = 0; tie < 2; ++tie)
		{
			Bench b; Init(b);
			const int id = b.d.AddFoe(Foe::Watchman, {900.f, 0.f, 0.f}, 180.f, -1);
			Foe_(b, id).aware = true;
			if (tie) { Cast(b, Element::Wood); CHECK(b.seen[Ev::Bound] == 1 && Foe_(b, id).bind > 3.f); }
			b.Run(2.f); gone[tie] = 900.f - Foe_(b, id).pos.x;
		}
		std::printf("  a guard covers %.0f cm in two seconds, bound %.0f\n", D(gone[0]), D(gone[1]));
		CHECK(gone[0] > 300.f && gone[1] < 30.f);
		float held = 0.f, longest = 0.f, row = 0.f;
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Bulwark, {600.f, 0.f, 0.f}, 180.f, -1), low = b.d.AddFoe(Foe::Halberdier, {600.f, 200.f, 0.f}, 180.f, -1);
		(void)id;
		for (int i = 0; i < 60 * 60; ++i)
		{
			b.d.hero.hp = 100.f; b.d.hero.pos = {}; Foe_(b, low).hp = 130.f; Foe_(b, low).aware = true; b.in.lock = low; b.in.aimYaw = DirYaw(Foe_(b, low).pos);
			for (float& c : b.d.hero.elementCool) { c = 0.f; }
			if (i % 30 == 0) { b.d.hero.element = Element::Wood; b.in.cast = true; }
			b.Tick(); b.in.cast = false;
			const bool now = Foe_(b, low).bind > 0.f;
			held += now ? 1.f / 60.f : 0.f; row = now ? row + 1.f / 60.f : 0.f; longest = std::max(longest, row);
		}
		std::printf("  a thread every half second holds a guard %.0f of 60 s, %.1f at most in a row\n", D(held), D(longest));
		CHECK(longest < 4.7f && held < 30.f && held > 10.f); // every hit stop adds a little
	}
	{
		// Mastery holds longer. A captain and a guardian lose posture instead.
		Bench b; Init(b); b.d.hero.elementDepth[6] = 1;
		const int id = b.d.AddFoe(Foe::Watchman, {500.f, 0.f, 0.f}, 180.f, -1);
		Cast(b, Element::Wood); CHECK(Foe_(b, id).bind > 5.f);
		Bench c; Init(c);
		const int big = c.d.AddFoe(Foe::Bulwark, {500.f, 0.f, 0.f}, 180.f, -1);
		const float g = Foe_(c, big).guard;
		Cast(c, Element::Wood); CHECK(Foe_(c, big).bind <= 0.f && Foe_(c, big).guard < g - 20.f && Foe_(c, big).act != Act::Stagger);
	}
	{
		// Fire burns the thread away, and what it held burns longer.
		float burn[2] = {};
		for (int tie = 0; tie < 2; ++tie)
		{
			Bench b; Init(b);
			const int id = b.d.AddFoe(Foe::Watchman, {300.f, 0.f, 0.f}, 180.f, -1);
			if (tie) { Cast(b, Element::Wood); b.Run(0.5f); }
			Foe_(b, id).hp = 95.f; Foe_(b, id).pos = {300.f, 0.f, 0.f};
			Cast(b, Element::Fire); burn[tie] = Foe_(b, id).burn;
			CHECK(Foe_(b, id).bind <= 0.f); if (tie) { CHECK(b.seen[Ev::Snap] == 1); }
		}
		CHECKM(burn[1] > burn[0] + 1.5f, "%.1f s bound against %.1f", D(burn[1]), D(burn[0]));
	}
	{
		// A hedge turns feet aside, wears nobody down to nothing, and burns under fire. A guardian walks through it.
		float side[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Bench b; Init(b); b.d.hero.elementOther[6] = true;
			const int id = b.d.AddFoe(Foe::Watchman, {900.f, 20.f, 0.f}, 180.f, -1);
			Foe_(b, id).aware = true;
			if (on) { Cast(b, Element::Wood, true); CHECK(b.seen[Ev::Raise] == 1); }
			for (int i = 0; i < 150; ++i) { b.d.hero.pos = {}; b.d.hero.hp = 100.f; b.Tick(); side[on] = std::max(side[on], std::fabs(Foe_(b, id).pos.y)); }
			if (on) { b.d.hero.elementCool[1] = 0.f; b.d.hero.act = Act::Free; b.in.aimYaw = 0.f; Cast(b, Element::Fire); b.Run(2.6f); CHECKM(Props(b, PropKind::Hedge) == 0, "thorns do not burn"); }
		}
		std::printf("  a guard strays %.0f cm on the way, round a hedge %.0f\n", D(side[0]), D(side[1]));
		CHECK(side[1] > 200.f && side[1] > side[0] + 120.f);
	}
}

static void Dawn()
{
	{
		// It shows the hidden, for a while, and longer once mastered. It shows her too.
		for (int deep = 0; deep < 2; ++deep)
		{
			Bench b; Init(b); b.d.hero.elementDepth[7] = deep;
			const int id = b.d.AddFoe(Foe::Veiled, {1000.f, 0.f, 0.f}, 180.f, 5), copy = b.d.AddFoe(Foe::Copy, {600.f, 300.f, 0.f}, 180.f, -2), far_ = b.d.AddFoe(Foe::Veiled, {1700.f, 0.f, 0.f}, 180.f, 5);
			CHECK(Foe_(b, id).hidden && Foe_(b, id).reveal <= 0.f);
			b.in.seen = 0.f;
			b.Tick(); const float dark = b.d.Sees(Foe_(b, id));
			Cast(b, Element::Light); b.Run(0.1f);
			CHECK(Foe_(b, id).reveal > (deep ? 9.f : 5.f)); CHECK(Foe_(b, copy).reveal > 5.f && Foe_(b, copy).Alive()); CHECK((Foe_(b, far_).reveal > 0.f) == (deep == 1));
			const float lit_ = b.d.Sees(Foe_(b, id));
			CHECKM(dark <= 0.f && lit_ > 0.1f, "in the dark she is seen at %.2f, with her light %.2f", D(dark), D(lit_));
		}
	}
	{
		// Light goes through a spirit harder than through a guard.
		Bench b; Init(b);
		const int ghost = b.d.AddFoe(Foe::Husk, {300.f, 100.f, 0.f}, 180.f, -1), man = b.d.AddFoe(Foe::Watchman, {300.f, -100.f, 0.f}, 180.f, -1);
		Cast(b, Element::Light); b.Run(0.05f);
		const float a = 45.f - Foe_(b, ghost).hp, c = 95.f - Foe_(b, man).hp;
		CHECKM(a > c * 2.f && c > 0.f, "%.0f against %.0f", D(a), D(c));
	}
	{
		// Those who hunt her go for the silhouette, and it bursts under the first blow.
		float to[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Bench b; Init(b); b.d.hero.elementOther[7] = true;
			const int id = b.d.AddFoe(Foe::Watchman, {700.f, 700.f, 0.f}, 225.f, -1);
			Foe_(b, id).aware = true;
			b.in.aimYaw = -20.f;
			if (on) { Cast(b, Element::Light, true); CHECK(Props(b, PropKind::Mirage) == 1); }
			b.Run(2.5f); to[on] = Dist2D(Foe_(b, id).pos, b.d.hero.pos);
			if (on) { b.Run(4.5f); CHECK(Props(b, PropKind::Mirage) == 0); }
		}
		std::printf("  a hunter ends %.0f cm from her, with a silhouette out %.0f\n", D(to[0]), D(to[1]));
		CHECK(to[1] > to[0] + 200.f);
	}
}

/** Two elements on one body: each pair does one thing more than its halves, once. */
static void Pairs()
{
	{
		float chill[2] = {};
		for (int wet = 0; wet < 2; ++wet) { Bench b; Init(b); const int id = b.d.AddFoe(Foe::Watchman, {300.f, 0.f, 0.f}, 180.f, -1); Foe_(b, id).wet = wet ? 6.f : 0.f; Cast(b, Element::Frost); chill[wet] = Foe_(b, id).chill; CHECK(Foe_(b, id).wet <= 0.f); Cast(b, Element::Frost); }
		CHECKM(chill[1] > chill[0] + 2.f && chill[1] < 9.f, "%.1f s wet, %.1f dry", D(chill[1]), D(chill[0]));
	}
	{
		// A jar breaks, its oil takes fire once, and it is gone.
		Bench b; Init(b);
		b.d.AddJar({150.f, 0.f, 0.f});
		const int id = b.d.AddFoe(Foe::Bulwark, {330.f, 0.f, 0.f}, 180.f, -1);
		for (int i = 0; i < 120 && b.seen[Ev::PropBroken] == 0; ++i) { b.in.light = i % 30 == 0; b.Tick(); }
		CHECK(b.seen[Ev::PropBroken] == 1 && Foe_(b, id).oil > 5.f);
		Cast(b, Element::Fire); b.Run(0.5f); CHECK(Foe_(b, id).burn > 7.f && Foe_(b, id).oil <= 0.f && b.seen[Ev::Burst] == 1);
	}
	{
		// Wind carries a fire on to two neighbours, and not a second time.
		Bench b; Init(b);
		const int id = b.d.AddFoe(Foe::Bulwark, {300.f, 0.f, 0.f}, 180.f, -1);
		int more[4]; for (int i = 0; i < 4; ++i) { more[i] = b.d.AddFoe(Foe::Bulwark, {700.f + 60.f * static_cast<float>(i), 130.f * static_cast<float>(i) - 200.f, 0.f}, 180.f, -1); }
		const auto Lit = [&] { int n = 0; for (const int m : more) { n += Foe_(b, m).burn > 0.f ? 1 : 0; } return n; };
		Cast(b, Element::Wind); b.Run(0.6f); CHECK(Lit() == 0);
		Foe_(b, id).burn = 5.f; b.d.hero.elementCool[3] = 0.f; Cast(b, Element::Wind); CHECKM(Lit() == 2, "%d took fire", Lit());
		b.Run(0.6f); b.d.hero.elementCool[3] = 0.f; Cast(b, Element::Wind); CHECKM(Lit() == 2, "%d after a second gust", Lit());
	}
	// Every infusion and every heavy cut on it: something the plain blade does not do, at most once in a second and a half.
	for (int e = 4; e < kElements; ++e)
	{
		float hurt[2] = {}, guard[2] = {}, own[2] = {};
		int bursts = 0;
		for (int on = 0; on < 2; ++on)
		{
			Bench b; Init(b);
			const int id = b.d.AddFoe(Foe::Husk, {150.f, 0.f, 0.f}, 180.f, -1), by = b.d.AddFoe(Foe::Bulwark, {260.f, 200.f, 0.f}, 180.f, -1);
			Fighter& f = Foe_(b, id); f.maxHp = f.hp = 4000.f; f.maxGuard = f.guard = 4000.f; f.radius = 60.f; f.light = false;
			b.d.hero.hp = 50.f; b.d.hero.infused = static_cast<Element>(e); b.d.hero.infuse = on ? 60.f : 0.f;
			float last = -9.f, t = 0.f;
			for (int i = 0; i < 60 * 6; ++i, t += 1.f / 60.f)
			{
				b.in.lock = id; b.in.heavy = i % 40 == 0; f.pos = {150.f, 0.f, 0.f}; Foe_(b, by).act = Act::Free; Foe_(b, by).cool = 9.f; f.cool = 9.f;
				const int was = b.seen[Ev::Burst];
				if (on && e == 6 && i == 60) { f.bind = 4.f; }
				b.Tick();
				if (b.seen[Ev::Burst] > was) { CHECKM(t - last > 1.4f, "%d reacts twice in %.2f s", e, D(t - last)); last = t; ++bursts; }
			}
			hurt[on] = 4000.f - f.hp; guard[on] = 4000.f - f.guard; own[on] = b.d.hero.hp;
			if (on && e == 6) { CHECK(b.seen[Ev::Snap] >= 1 && f.bind <= 0.f); }
		}
		std::printf("  %-6s on the blade: %.0f against %.0f health, %.0f against %.0f guard, she has %.0f against %.0f, %d bursts\n", GetElement(static_cast<Element>(e)).name, D(hurt[1]), D(hurt[0]), D(guard[1]), D(guard[0]), D(own[1]), D(own[0]), bursts);
		CHECK(hurt[1] > hurt[0] * 1.02f || guard[1] > guard[0] * 1.15f || own[1] > own[0] + 2.f);
		if (e != 6) { CHECK(bursts >= 2); } else { CHECK(own[1] > own[0] + 2.f); }
	}
}

/** The second form of the first four. */
static void Forms()
{
	{
		Bench b; Init(b); b.d.hero.elementOther[0] = true;
		int id[3]; for (int i = 0; i < 3; ++i) { id[i] = b.d.AddFoe(Foe::Bulwark, {500.f + 400.f * static_cast<float>(i), 0.f, 0.f}, 180.f, -1); }
		Cast(b, Element::Lightning, true); b.Run(0.1f); CHECK(b.seen[Ev::Bolt] == 1); for (const int i : id) { CHECKM(Foe_(b, i).hp < 320.f, "the spear stopped early"); }
	}
	{
		Bench b; Init(b); b.d.hero.elementOther[1] = true; Cast(b, Element::Fire, true); CHECK(Props(b, PropKind::Embers) == 6);
		const int id = b.d.AddFoe(Foe::Watchman, {500.f, 0.f, 0.f}, 180.f, -1); b.Run(0.1f); CHECK(Foe_(b, id).burn > 1.f);
		b.d.hero.act = Act::Free; Cast(b, Element::Water); b.Run(0.8f); CHECKM(Props(b, PropKind::Embers) == 2, "the wave ends at six metres and leaves %d embers", Props(b, PropKind::Embers));
	}
	{
		Bench b; Init(b); b.d.hero.elementOther[2] = true; Cast(b, Element::Frost, true); CHECK(Props(b, PropKind::Rampart) == 1);
		CHECK(b.d.WallBetween({0.f, 0.f, 100.f}, {600.f, 0.f, 100.f}) >= 0);
		b.Run(0.5f); Cast(b, Element::Fire); b.Run(0.1f); CHECKM(Props(b, PropKind::Rampart) == 0, "ice stands in fire");
	}
	{
		Bench b; Init(b); b.d.hero.elementOther[3] = true; b.in.aimPoint = {500.f, 0.f, 0.f};
		const int id = b.d.AddFoe(Foe::Husk, {500.f, 380.f, 0.f}, 180.f, -1); Foe_(b, id).cool = 9.f;
		Cast(b, Element::Wind, true); CHECK(Props(b, PropKind::Whirl) == 1); b.Run(1.5f); CHECKM(Dist2D(Foe_(b, id).pos, {500.f, 0.f, 0.f}) < 200.f, "%.0f", D(Dist2D(Foe_(b, id).pos, {500.f, 0.f, 0.f})));
	}
}

/** A guardian loses posture to the elements, and is never held still by them. */
static void Guardians()
{
	Bench b; Init(b); b.d.raining = true;
	for (bool& o : b.d.hero.elementOther) { o = true; }
	b.d.StartBoss(Boss::Bellkeeper, {700.f, 0.f, 0.f}, 180.f, {}, 1500.f, false);
	b.Run(3.f);
	Fighter* f = b.d.Find(b.d.boss.fighter);
	CHECK(f != nullptr);
	if (!f) { return; }
	int stunned = 0, casts = 0;
	for (int i = 0; i < 60 * 40; ++i)
	{
		f = b.d.Find(b.d.boss.fighter);
		if (!f || !f->Alive()) { break; }
		b.d.hero.hp = 100.f; b.d.hero.invuln = 1.f; f->hp = f->maxHp;
		b.in.lock = f->id; b.in.aimYaw = DirYaw(f->pos - b.d.hero.pos);
		if (i % 20 == 0) { b.d.hero.element = static_cast<Element>((i / 20) % kElements); b.in.cast = true; b.in.castOther = (i / 20) % 3 == 0; }
		const Act was = f->act;
		const int before = b.seen[Ev::Cast];
		b.Tick(); b.in.cast = false;
		casts += b.seen[Ev::Cast] - before;
		f = b.d.Find(b.d.boss.fighter);
		if (f && f->act == Act::Stagger && was != Act::Stagger) { ++stunned; }
	}
	std::printf("  %d casts on the Bellkeeper, staggered %d times, posture broken %d times\n", casts, stunned, b.seen[Ev::GuardBreak]);
	CHECK(casts >= 20 && stunned == 0); CHECK(b.seen[Ev::GuardBreak] <= 6);
}

static void Waking()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.g.view = {};
	Progress& p = r.g.prog;
	CHECK(p.Has(Element::Lightning) && !p.Has(Element::Fire) && !p.Has(Element::Frost) && !p.Has(Element::Wind));
	// A sleeping element cannot be chosen, and the wheel says where it waits.
	Pad w; w.wheel = 1; w.pointX = 130.f; w.pointY = 130.f; r.Tick(w); CHECK(r.g.wheel == 1 && r.g.wheelPick == 1); r.Tick();
	CHECK(p.element == Element::Lightning && r.Said(NoteKind::Denied, "still sleeps") == 1);
	CHECK(r.world.layers.test(static_cast<size_t>(Layer::BrazierCold)) && !r.world.layers.test(static_cast<size_t>(Layer::BrazierLit)));
	static const struct { const char* id; Element e; } at[3] = {{"source-fire", Element::Fire}, {"source-frost", Element::Frost}, {"source-wind", Element::Wind}};
	for (const auto& s : at)
	{
		CHECKM(r.Touch(s.id, Verb::Wake), "cannot wake %s", s.id); r.Run(0.3f);
		CHECKM(p.Has(s.e) && p.element == s.e && r.g.duel.hero.element == s.e, "%s did not take", s.id);
	}
	CHECK(!r.world.layers.test(static_cast<size_t>(Layer::BrazierCold)) && r.world.layers.test(static_cast<size_t>(Layer::BrazierLit)));
	// Now the wheel chooses, and the choice is saved with the rest.
	Pad f; f.wheel = 1; f.pointX = 130.f; f.pointY = 130.f; r.Tick(f); r.Tick(); CHECK(p.element == Element::Fire);
	p.used[0] = 7;
	const std::string t = r.g.SaveText();
	std::string e;
	CHECK(r.g.LoadGame(t, "", e)); r.Run(0.2f);
	CHECK(p.element == Element::Fire && p.Has(Element::Wind) && p.used[0] == 7 && r.g.duel.hero.element == Element::Fire);
	CHECK(r.world.layers.test(static_cast<size_t>(Layer::BrazierLit)));
	// A gust in the air lifts once per landing.
	r.Teleport(OnLand(300.f, 100.f), 90.f); r.Run(0.5f); r.Clear(60.f);
	p.element = Element::Wind; r.g.duel.hero.element = Element::Wind;
	const auto Leap = [&](int casts)
	{
		r.Run(0.5f); for (float& c : r.g.duel.hero.elementCool) { c = 0.f; }
		const float z0 = r.g.stride.pos.z;
		Pad j; j.jump = j.jumpHeld = true; r.Tick(j); j.jump = false;
		float top = 0.f;
		for (int i = 0; i < 150; ++i) { Pad q; q.cast = casts > 0 && i == 22; if (casts > 1 && i == 45) { r.g.duel.hero.elementCool[3] = 0.f; q.cast = true; } r.Tick(q); top = std::max(top, r.g.stride.pos.z - z0); if (i > 6 && r.g.stride.grounded) { break; } }
		return top;
	};
	const float plain = Leap(0), gust = Leap(1), twice = Leap(2);
	std::printf("  a jump rises %.0f cm, with a gust %.0f, with two %.0f\n", static_cast<double>(plain), static_cast<double>(gust), static_cast<double>(twice));
	CHECK(gust > plain + 90.f); CHECK(twice < gust + 30.f);
}

/** The smaller promises, each against the same scene without its element. */
static void Plain()
{
	{
		// With only a foe in the way the wall finds other ground, and none of it is where he stands.
		for (const float y : {0.f, 60.f, 120.f})
		{
			Bench b; Init(b); const int id = b.d.AddFoe(Foe::Watchman, {190.f, y, 0.f}, 180.f, -1); Cast(b, Element::Stone);
			CHECK(b.seen[Ev::Raise] + b.seen[Ev::Deny] == 1);
			for (const Prop& p : b.d.props) { const Vec3 d = Foe_(b, id).pos - p.pos; CHECKM(p.kind != PropKind::Rampart || std::fabs(Dot(d, YawDir(p.yaw))) > 22.f + 30.f || std::fabs(Dot(d, YawRight(p.yaw))) > p.radius + 30.f, "a wall stands in a guard at %.0f", D(y)); }
		}
	}
	{
		// Blows wear stone down before its time. Ice costs the one who strikes it his warmth.
		float stood[2] = {}, worn[2] = {}; bool cold[2] = {};
		for (int ice = 0; ice < 2; ++ice)
		{
			Bench b; Init(b); b.d.hero.elementOther[2] = true;
			Cast(b, ice ? Element::Frost : Element::Stone, ice != 0); b.Run(0.5f);
			float hp = 0.f;
			const int id = b.d.AddFoe(Foe::Halberdier, {300.f, 0.f, 0.f}, 180.f, -1);
			while (Props(b, PropKind::Rampart) > 0 && stood[ice] < 12.f) { b.d.hero.pos = {}; Foe_(b, id).pos = {300.f, 0.f, 0.f}; Foe_(b, id).aware = true; b.Tick(); stood[ice] += 1.f / 60.f; for (const Prop& p : b.d.props) { if (p.kind == PropKind::Rampart) { hp = std::max(hp, p.hp); worn[ice] = std::max(worn[ice], hp - p.hp); } } cold[ice] = cold[ice] || Foe_(b, id).chill > 1.f; }
		}
		std::printf("  a halberd is through stone in %.1f s and through ice in %.1f\n", D(stood[0]), D(stood[1]));
		CHECKM(worn[0] > 20.f && worn[1] > 20.f, "worn by %.0f and %.0f", D(worn[0]), D(worn[1])); CHECK(!cold[0] && cold[1]);
	}
	{
		// Raised again whenever it can be, a wall helps against a guardian. It does not end the fight.
		float hurt[2] = {};
		for (int wall = 0; wall < 2; ++wall)
		{
			Bench b; Init(b);
			b.d.StartBoss(Boss::KeelEater, {700.f, 0.f, 0.f}, 180.f, {}, 1500.f, false); b.Run(3.f);
			for (int i = 0; i < 60 * 60; ++i)
			{
				Fighter& f = Foe_(b, b.d.boss.fighter); f.hp = f.maxHp; b.d.hero.hp = b.d.hero.guard = 100.f;
				b.in.lock = f.id; b.in.aimYaw = DirYaw(f.pos - b.d.hero.pos); b.d.hero.element = Element::Stone; b.in.cast = wall && i % 10 == 0;
				b.Tick(); hurt[wall] += std::max(0.f, 100.f - b.d.hero.hp);
			}
		}
		std::printf("  the Keel Eater takes %.0f in a minute, from behind one wall after another %.0f\n", D(hurt[0]), D(hurt[1]));
		CHECK(hurt[1] > hurt[0] * 0.15f && hurt[1] < hurt[0] * 0.75f);
	}
	{
		// Thorns cost whoever wades along them, but never the last of it.
		float lost[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Bench b; Init(b); b.d.hero.elementOther[6] = true;
			const int id = b.d.AddFoe(Foe::Watchman, {900.f, 20.f, 0.f}, 180.f, -1); Foe_(b, id).aware = true;
			if (on) { Cast(b, Element::Wood, true); }
			for (int i = 0; i < 150; ++i) { b.d.hero.pos = {}; b.d.hero.hp = 100.f; b.Tick(); }
			lost[on] = Foe_(b, id).maxHp - Foe_(b, id).hp;
			if (on) { Foe_(b, id).hp = 2.f; Foe_(b, id).pos = {360.f, 10.f, 0.f}; for (int i = 0; i < 120; ++i) { b.d.hero.pos = {}; b.d.hero.hp = 100.f; b.Tick(); } CHECK(Foe_(b, id).hp >= 1.f); }
		}
		CHECKM(lost[0] <= 0.f && lost[1] >= 3.f, "%.0f lost, %.0f in thorns", D(lost[0]), D(lost[1]));
	}
	{
		// A gale catches the arrow that flies through it.
		int hits[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Bench b; Init(b); b.d.hero.elementOther[3] = true; b.in.aimPoint = {500.f, 0.f, 0.f};
			const int id = b.d.AddFoe(Foe::Slinger, {1300.f, 0.f, 0.f}, 180.f, -1); Foe_(b, id).aware = true;
			for (int i = 0; i < 1200 && b.d.shots.empty(); ++i) { b.Tick(); }
			const float hp = b.d.hero.hp;
			if (on) { b.in.aimYaw = DirYaw(Foe_(b, id).pos); b.in.aimPoint = Norm(Foe_(b, id).pos) * 500.f; Cast(b, Element::Wind, true); }
			b.Run(1.2f); hits[on] = b.d.hero.hp < hp ? 1 : 0;
		}
		CHECKM(hits[0] == 1 && hits[1] == 0, "an arrow hit %d without and %d with the gale", hits[0], hits[1]);
	}
	{
		// The crack throws a guard off his feet.
		Bench b; Init(b); b.d.hero.elementOther[5] = true; const int id = b.d.AddFoe(Foe::Halberdier, {500.f, 0.f, 0.f}, 180.f, -1);
		Cast(b, Element::Stone, true); bool fell = false; for (int i = 0; i < 60; ++i) { b.Tick(); fell = fell || Foe_(b, id).act == Act::Stagger; } CHECK(fell);
	}
	{
		// A heavy cut tears the thread, and that hurts more than the cut alone.
		float hurt[2] = {}, guard[2] = {};
		for (int tie = 0; tie < 2; ++tie)
		{
			Bench b; Init(b); const int id = b.d.AddFoe(Foe::Bulwark, {150.f, 0.f, 0.f}, 180.f, -1);
			Fighter& f = Foe_(b, id); f.hp = f.maxHp = f.guard = f.maxGuard = 900.f; f.bind = tie ? 4.f : 0.f; b.in.lock = id;
			for (int i = 0; i < 90; ++i) { b.in.heavy = i == 0; f.cool = 9.f; b.Tick(); }
			hurt[tie] = 900.f - f.hp; guard[tie] = 900.f - f.guard; CHECK(f.bind <= 0.f);
		}
		CHECKM(hurt[0] > 0.f && hurt[1] > hurt[0] + 12.f && guard[1] > guard[0] + 12.f, "%.0f and %.0f, bound %.0f and %.0f", D(hurt[0]), D(guard[0]), D(hurt[1]), D(guard[1]));
	}
	{
		// What stays on the blade: water soaks, stone breaks guard, light keeps the hidden in sight. Then the heavy cut and who stands beside it.
		struct Out { float wet, guard, reveal, beside, wetBeside; bool stopped; } o[kElements + 1] = {};
		for (int e = 3; e < kElements; ++e)
		{
			// Wind stands in for a plain blade: its infusion is not under test.
			for (int heavy = 0; heavy < 2; ++heavy)
			{
				Bench b; Init(b);
				const int id = b.d.AddFoe(heavy ? Foe::Bulwark : Foe::Veiled, {150.f, 0.f, 0.f}, 180.f, -1), by = b.d.AddFoe(Foe::Halberdier, {180.f, 235.f, 0.f}, 180.f, -1);
				Fighter& f = Foe_(b, id); f.hp = f.maxHp = f.guard = f.maxGuard = 900.f; f.reveal = 0.f; f.hidden = heavy == 0;
				b.d.hero.infused = static_cast<Element>(e); b.d.hero.infuse = e == 3 ? 0.f : 9.f; b.in.lock = id;
				const float g = Foe_(b, by).guard;
				for (int i = 0; i < 70; ++i) { b.in.light = !heavy && i == 0; b.in.heavy = heavy && i == 0; f.cool = Foe_(b, by).cool = 9.f; f.pos = {150.f, 0.f, 0.f}; b.Tick(); o[e].stopped = o[e].stopped || (heavy && Foe_(b, by).act == Act::Stagger); if (!heavy) { o[e].guard = std::max(o[e].guard, 900.f - f.guard); } else { o[e].wetBeside = std::max(o[e].wetBeside, Foe_(b, by).wet); o[e].beside = std::max(o[e].beside, g - Foe_(b, by).guard); } }
				if (!heavy) { o[e].wet = f.wet; o[e].reveal = f.reveal; }
			}
		}
		CHECKM(o[4].wet > 3.f && o[3].wet <= 0.f, "water left it %.1f s wet", D(o[4].wet));
		CHECKM(o[5].guard > o[3].guard * 1.25f && o[3].guard > 0.f, "%.0f guard under stone, %.0f plain", D(o[5].guard), D(o[3].guard));
		CHECKM(o[7].reveal > 8.f && o[3].reveal < 5.f, "shown for %.1f s, plain %.1f", D(o[7].reveal), D(o[3].reveal));
		CHECKM(o[4].wetBeside > 4.f && o[3].wetBeside <= 0.f, "the splash left its neighbour %.1f s wet", D(o[4].wetBeside));
		CHECKM(o[5].beside > o[3].beside + 15.f, "the quake took %.0f guard beside it, a plain cut %.0f", D(o[5].beside), D(o[3].beside));
		CHECK(o[7].stopped && !o[3].stopped);
	}
}

int main()
{
	gJson = ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	Lightning(); Others(); Water(); Stone(); Wood(); Dawn(); Pairs(); Forms(); Plain(); Guardians(); Waking();
	return Done("elements");
}
