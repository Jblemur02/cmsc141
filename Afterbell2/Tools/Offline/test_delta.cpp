// The six guardians of the Orchard, the Mirror Coast and Stillwater, and their arms: each rule and each awakening with and without.
#include "rig.h"
#include "ab/Cast.h"
#include "ab/Fx.h"
#include "ab/Sound.h"
#include <cstring>
#include <memory>
#include <set>
using namespace ab;
static std::string gJson;
constexpr Boss kMine[6] = {Boss::Graftmother, Boss::WaxNotary, Boss::Lensmaker, Boss::ReefKnight, Boss::Archivist, Boss::KeeperOfFares};
constexpr Weapon kArms[6] = {Weapon::PruningHook, Weapon::SealBlade, Weapon::SunLance, Weapon::CoralBuckler, Weapon::QuillSaber, Weapon::BalanceScales};
static double Do(float v) { return static_cast<double>(v); }
static bool Is(const char* a, const char* b) { return std::strcmp(a, b) == 0; }

struct Yard : Bench
{
	Yard(uint32_t seed = 3)
	{
		std::string err;
		graph.Load(gJson, err);
		book.Bind(&graph);
		d.Reset(seed); d.Bind(&book, &world); d.Rest();
		in.lock = -1;
	}
	Fighter& Lord() { return *d.Find(d.boss.fighter); }
	void Meet(Boss b, float arena = 1500.f, bool rematch = false, float at = 700.f) { d.StartBoss(b, {at, 0.f, 0.f}, 180.f, {}, arena, rematch); d.hero.pos = {-300.f, 0.f, 0.f}; in.lock = d.boss.fighter; }
	/** He stands and thinks, so that one rule can be looked at alone. */
	void Calm() { Lord().cool = 99.f; }
	int Put(Foe k, float x, float y = 0.f) { const int id = d.AddFoe(k, {x, y, 0.f}, DirYaw(Vec3(-x, -y, 0.f)), 1); d.Find(id)->aware = true; d.Find(id)->cool = 99.f; d.Find(id)->maxHp = d.Find(id)->hp = 9000.f; return id; }
	void Hold(Weapon w, bool awake) { d.hero.slots[0] = d.hero.slots[1] = w; if (awake) { d.hero.charges = 3; in.awaken = true; Run(0.6f); } }
	int Tag(Ev e, const char* tag) const { int n = 0; for (const Event& x : log) { n += x.type == e && Is(x.tag, tag) ? 1 : 0; } return n; }
	int Best(Weapon w) const { int n = 0; for (const Event& x : log) { if (x.type == Ev::Trial && x.a == static_cast<int>(w)) { n = std::max(n, x.b); } } return n; }
	int Props(PropKind k, bool open = false) const { int n = 0; for (const Prop& p : d.props) { n += p.kind == k && p.alive && p.life > 0.f && (!open || p.open) ? 1 : 0; } return n; }
	Prop* First(PropKind k, bool open = false) { for (Prop& p : d.props) { if (p.kind == k && p.alive && p.life > 0.f && (!open || p.open)) { return &p; } } return nullptr; }
	/** Stands beside a thing, turned to it, and cuts until it breaks or the time is up. */
	bool Chop(int prop, float seconds)
	{
		for (float t = 0.f; t < seconds; t += 1.f / 60.f)
		{
			Prop* p = nullptr;
			for (Prop& q : d.props) { if (q.id == prop) { p = &q; } }
			if (!p || !p->open) { return true; }
			const Vec3 way = Flat(p->pos - d.hero.pos);
			in.move = Len2D(way) > p->radius + 120.f ? Norm(way) : Norm(way) * 0.35f;
			in.light = Len2D(way) < p->radius + 190.f;
			Tick();
		}
		in.move = {};
		return false;
	}
	/** One blow of a foe, begun now. */
	void Swing(int id, float t0, float damage, float guard, Shape shape = Shape::Arc)
	{
		Fighter* f = d.Find(id);
		made.emplace_back(new ab::Move);
		ab::Move& m = *made.back();
		m.id = "test"; m.total = t0 + 0.6f;
		Strike s;
		s.t0 = t0; s.t1 = t0 + 0.08f; s.shape = shape; s.a0 = -70.f; s.a1 = 70.f; s.reach = shape == Shape::Shot ? 3000.f : 420.f; s.speed = 1600.f; s.shots = 1; s.width = 90.f; s.damage = damage; s.guard = guard; s.push = 200.f;
		m.strikes = {s};
		f->act = Act::Attack; f->t = 0.f; f->hold = m.total; f->mv = &m; f->mvIndex = 0; f->serial = 90000u + static_cast<uint32_t>(made.size());
	}
	std::vector<std::unique_ptr<ab::Move>> made;
};

/** Nothing hurts without a warning, every fight has five attacks at least, and the second half adds something. */
static void Warnings()
{
	for (const Boss who : kMine)
	{
		const BossDef& def = GetBoss(who);
		CHECKM(def.built && std::string(def.lesson).size() > 40, "%s", def.id);
		int blows = 0, late = 0;
		std::set<std::string> ids;
		for (const BossMove& m : def.moves)
		{
			CHECKM(ids.insert(m.move.id).second, "%s twice", m.move.id);
			if (m.move.strikes[0].damage <= 0.f) { continue; }
			++blows; late += m.phase > 0 ? 1 : 0;
			CHECKM(m.move.cue != Cue::None && m.move.FirstHit() >= 0.55f, "%s gives %.2f s", m.move.id, Do(m.move.FirstHit()));
			for (const Strike& s : m.move.strikes) { CHECKM(((s.flags & SF_Unblockable) == 0) || (m.move.cue == Cue::Flash || m.move.cue == Cue::LowBell), "%s cannot be guarded and does not say so", m.move.id); }
		}
		CHECKM(blows >= 5, "%s has %d", def.id, blows);

		// She stands there and takes it for two minutes, half of them past his half. Each wound must have been announced.
		Yard y(9);
		y.Meet(who);
		float warned = -9.f, clock = 0.f, sign = -9.f;
		int hits = 0, quiet = 0;
		std::set<std::string> first, second;
		for (int i = 0; i < 7200; ++i)
		{
			y.d.hero.hp = 100.f; y.d.hero.act = y.d.hero.act == Act::Dead ? Act::Free : y.d.hero.act;
			if (i == 3600) { y.Lord().hp = y.Lord().maxHp * 0.4f; }
			const size_t from = y.log.size();
			y.Tick(); clock += 1.f / 60.f;
			if (y.Lord().mv) { (y.d.boss.phase ? second : first).insert(y.Lord().mv->id); }
			for (size_t k = from; k < y.log.size(); ++k)
			{
				const Event& e = y.log[k];
				if (e.type == Ev::Telegraph || e.type == Ev::Unblockable) { warned = clock; }
				if (e.type == Ev::Reveal || e.type == Ev::Floor) { sign = clock; }
				if (e.type == Ev::HeroHit) { ++hits; if (clock - warned > 4.f && clock - sign > 4.f && y.Props(PropKind::Briar) == 0) { ++quiet; std::printf("  %s at %.2f s: wound by %d %s v %.1f, last word %.1f s ago, last sign %.1f\n", def.id, Do(clock), e.a, e.tag, Do(e.v), Do(clock - warned), Do(clock - sign)); } }
			}
			if (y.d.boss.fighter < 0) { break; }
		}
		CHECKM(hits > 10 && quiet == 0, "%s: %d wounds, %d without a sign", def.id, hits, quiet);
		bool added = false;
		for (const std::string& s : second) { added = added || !first.count(s); }
		CHECKM(added || who == Boss::WaxNotary || who == Boss::Archivist, "%s does nothing new past half", def.id);
		CHECKM(late > 0 || who == Boss::Graftmother, "%s", def.id);
	}
}

static void Roots()
{
	{ // Left alone, the light arrives and she mends. The way there takes long enough to be seen and walked.
		Yard y; y.Meet(Boss::Graftmother); y.Calm();
		y.Lord().hp = y.Lord().maxHp * 0.7f;
		CHECK(y.Props(PropKind::Root) == 5 && y.Props(PropKind::Root, true) == 0);
		y.d.delta.wait = 0.f;
		float lit = -1.f, t = 0.f;
		while (t < 20.f && y.seen[Ev::HealDone] == 0) { y.Calm(); y.Tick(); t += 1.f / 60.f; if (lit < 0.f && y.Props(PropKind::Root, true)) { lit = t; } }
		CHECKM(y.seen[Ev::HealDone] == 1 && t - lit > 7.f && t - lit < 8.f, "after %.1f s", Do(t - lit));
		CHECKM(std::fabs(y.Lord().hp - y.Lord().maxHp * 0.8f) < 1.f && y.seen[Ev::Expose] == 0, "%.0f", Do(y.Lord().hp));
	}
	{ // Cut in time, it opens her instead. A root that is not lit is only wood.
		Yard y; y.Meet(Boss::Graftmother); y.Calm();
		y.Lord().hp = y.Lord().maxHp * 0.7f;
		Prop* dark = y.First(PropKind::Root);
		y.d.hero.pos = dark->pos - Norm(dark->pos) * 150.f; y.in.lock = -1;
		for (int i = 0; i < 4; ++i) { y.in.move = Norm(dark->pos - y.d.hero.pos) * 0.3f; y.in.light = true; y.Run(0.4f); }
		CHECK(y.seen[Ev::PropBroken] == 0 && y.seen[Ev::Expose] == 0);
		y.d.delta.wait = 0.f; y.Run(0.1f);
		Prop* lit = y.First(PropKind::Root, true);
		CHECK(lit && y.Tag(Ev::Reveal, "A root lights up") == 1);
		if (lit) { y.d.hero.pos = lit->pos * 0.7f; CHECK(y.Chop(lit->id, 4.f)); }
		CHECKM(y.seen[Ev::Expose] == 1 && y.Lord().act == Act::Exposed && y.seen[Ev::HealDone] == 0, "%d", y.seen[Ev::Expose]);
		CHECK(y.Lord().hp <= y.Lord().maxHp * 0.7f);
	}
	{ // Past half two are lit at once, and one cut is not enough.
		Yard y; y.Meet(Boss::Graftmother); y.Calm();
		y.Lord().hp = y.Lord().maxHp * 0.4f; y.Run(0.5f);
		CHECK(y.d.boss.phase == 1);
		for (float t = 0.f; t < 12.f && y.Props(PropKind::Root, true) < 2; t += 1.f / 60.f) { y.Calm(); y.d.invincible = true; y.Tick(); }
		CHECK(y.Props(PropKind::Root, true) == 2 && Is(y.d.BossSays().text, "Two roots are lit"));
		Prop* a = y.First(PropKind::Root, true);
		if (a) { y.d.hero.pos = a->pos * 0.8f; y.in.lock = -1; y.Chop(a->id, 3.f); }
		CHECK(y.seen[Ev::Expose] == 0 && y.d.BossSays().lit == 1);
		Prop* b = y.First(PropKind::Root, true);
		if (b) { y.d.hero.pos = b->pos * 0.8f; y.Chop(b->id, 3.f); }
		CHECK(y.seen[Ev::Expose] == 1);
	}
	{ // A windfall is marked before it grows, hurts who stays in it, and can be walked out of.
		for (const bool stays : {true, false})
		{
			Yard y; y.Meet(Boss::Graftmother, 1500.f, false, 1400.f); y.Calm();
			y.d.AddFoe(Foe::Dummy, {5000.f, 0.f, 0.f}, 0.f, 1);
			y.Lord().hp = y.Lord().maxHp * 0.4f; y.Run(0.5f);
			const BossDef& def = GetBoss(Boss::Graftmother);
			Fighter& f = y.Lord();
			f.act = Act::Attack; f.t = 0.f; f.mv = &def.moves[5].move; f.mvIndex = 5; f.hold = f.mv->total; f.serial = 91000u;
			const float before = y.d.hero.hp;
			for (int i = 0; i < 260; ++i) { f.cool = 99.f; const Prop* p = y.First(PropKind::Briar); y.in.move = stays || !p || Dist2D(p->pos, y.d.hero.pos) > p->radius + 40.f ? Vec3() : Norm(Flat(y.d.hero.pos - p->pos), {0.f, 1.f, 0.f}); y.Tick(); }
			CHECK(y.Props(PropKind::Briar) > 0 && y.Tag(Ev::Telegraph, "windfall") == 3);
			CHECKM(stays ? y.d.hero.hp < before - 10.f : y.d.hero.hp == before, "stays %d: %.0f", stays ? 1 : 0, Do(y.d.hero.hp));
			CHECK(y.d.hero.hp > 60.f);
		}
	}
}

static void Seals()
{
	for (int wrong = 0; wrong < 3; ++wrong)
	{ // 0 the same mark, 1 another one and she stays, 2 another one and she leaves
		Yard y; y.Meet(Boss::WaxNotary); y.Calm();
		CHECK(y.Props(PropKind::SealStand, true) == 3);
		Prop* p = nullptr;
		for (Prop& q : y.d.props) { if (q.kind == PropKind::SealStand && (q.order == y.d.delta.mode) == (wrong == 0) && !p) { p = &q; } }
		y.Lord().guard = 100.f; y.in.lock = -1; y.d.delta.wait = 60.f;
		const int id = p->id; const Vec3 at = p->pos;
		y.d.hero.pos = at * 0.8f;
		CHECK(y.Chop(id, 3.f));
		const float guard = y.Lord().guard;
		if (wrong == 0) { CHECK(y.seen[Ev::Expose] == 1 && y.Lord().act == Act::Exposed && y.Tag(Ev::Telegraph, "wrong seal") == 0); continue; }
		CHECK(y.seen[Ev::Expose] == 0 && y.Tag(Ev::Telegraph, "wrong seal") == 1 && guard > 180.f);
		for (int i = 0; i < 80; ++i) { y.Calm(); y.in.move = wrong == 2 ? Norm(Flat(y.d.hero.pos - at), {1.f, 0.f, 0.f}) : Vec3(); y.Tick(); }
		CHECKM(wrong == 2 ? y.d.hero.hp == 100.f : y.d.hero.hp < 95.f, "%d: %.0f", wrong, Do(y.d.hero.hp));
	}
	{ // Each clause has blows of its own, so that the stance can be read from them as well as from the mark.
		Yard y(5); y.Meet(Boss::WaxNotary);
		std::set<std::string> by[3];
		bool mixed = false;
		int shown = 0;
		for (int i = 0; i < 60 * 150; ++i)
		{
			y.d.hero.hp = 100.f; if (y.d.hero.act == Act::Dead) { y.d.Rest(); }
			y.Lord().hp = y.Lord().maxHp;
			y.Tick();
			const Fighter& f = y.Lord();
			if (f.act == Act::Attack && f.t < 0.05f) { by[y.d.delta.mode].insert(f.mv->id); }
			shown |= 1 << y.d.boss.pose;
		}
		for (int a = 0; a < 3; ++a) { CHECKM(by[a].size() == 2, "clause %d has %d blows", a, static_cast<int>(by[a].size())); for (int b = a + 1; b < 3; ++b) { for (const std::string& s : by[a]) { mixed = mixed || by[b].count(s); } } }
		CHECK(!mixed && y.Tag(Ev::Reveal, "He turns to another clause") > 4);
		CHECKM((shown & 0x38) == 0x38, "stances seen %x", static_cast<unsigned>(shown));
	}
	{ // Past half the stands go round the room.
		for (const bool late : {false, true})
		{
			Yard y; y.Meet(Boss::WaxNotary); y.d.invincible = true;
			if (late) { y.Lord().hp = y.Lord().maxHp * 0.4f; y.Run(0.3f); }
			const Vec3 was = y.First(PropKind::SealStand)->pos;
			y.Run(4.f);
			const float moved = Dist2D(was, y.First(PropKind::SealStand)->pos);
			CHECKM(late ? moved > 250.f : moved < 1.f, "%.0f", Do(moved));
		}
	}
}

static void Noon()
{
	const auto Shade = [](const Yard& y) { for (const Prop& p : y.d.props) { if (p.kind == PropKind::Reflector) { return p.pos + Norm(p.pos) * 190.f; } } return Vec3(); };
	for (int how = 0; how < 3; ++how)
	{ // 0 in the open, 1 walks with the shadow, 2 stands where the shadow was
		Yard y; y.Meet(Boss::Lensmaker); y.Calm(); y.in.lock = -1;
		y.d.hero.pos = how == 0 ? -Shade(y) : Shade(y);
		y.d.delta.wait = 0.f;
		float least = 100.f;
		for (int i = 0; i < 400 && y.seen[Ev::Expose] == 0; ++i)
		{
			y.Lord().cool = 99.f;
			const Vec3 way = Flat(Shade(y) - y.d.hero.pos);
			y.in.move = how == 1 && Len2D(way) > 25.f ? Norm(way) : Vec3();
			y.Tick(); least = std::min(least, y.d.hero.hp);
		}
		CHECK(y.Tag(Ev::Reveal, "Noon is coming") == 1 && y.Tag(Ev::Floor, "Noon") == 1);
		if (how == 0) { CHECKM(least < 60.f && least > 30.f && y.seen[Ev::Expose] == 0, "%.0f", Do(least)); }
		if (how == 1) { CHECKM(least == 100.f && y.seen[Ev::Expose] == 1, "%.0f, opened %d", Do(least), y.seen[Ev::Expose]); }
		if (how == 2) { CHECKM(least < 100.f && y.seen[Ev::Expose] == 0, "the shadow waits for nobody: %.0f", Do(least)); }
	}
	for (const float arena : {1500.f, 2400.f, 3200.f})
	{ // From the far side of the lamp the shadow can be reached before the light comes.
		Yard y; y.Meet(Boss::Lensmaker, arena); y.Calm(); y.in.lock = -1;
		y.d.hero.pos = Norm(Shade(y)) * -std::min(arena * 0.9f, 1500.f);
		y.d.delta.wait = 0.f;
		for (int i = 0; i < 400 && y.seen[Ev::Expose] == 0; ++i)
		{
			y.Lord().cool = 99.f; y.Lord().pos = {arena * 0.7f, arena * 0.5f, 0.f};
			Vec3 way = Flat(Shade(y) - y.d.hero.pos);
			// Round the mast, not through it.
			if (Dot(Norm(way), Norm(-y.d.hero.pos)) > 0.96f && Len2D(y.d.hero.pos) < 260.f) { way = way + Vec3(-way.y, way.x, 0.f); }
			y.in.move = Len2D(way) > 25.f ? Norm(way) : Vec3(); y.in.sprinting = true;
			y.Tick();
		}
		CHECKM(y.d.hero.hp > 80.f && y.seen[Ev::Expose] == 1, "arena %.0f: %.0f left", Do(arena), Do(y.d.hero.hp));
	}
}

static void Tide()
{
	Yard y; y.Meet(Boss::ReefKnight); y.Calm(); y.in.lock = -1;
	const auto Behind = [&]() { Prop* p = y.First(PropKind::AnchorFoot); y.d.hero.pos = p->pos + Norm(Flat(p->pos - y.Lord().pos)) * 130.f; return p; };
	Prop* foot = Behind();
	CHECK(foot && !foot->open && y.d.delta.tide == 1.f);
	for (int i = 0; i < 3; ++i) { foot = Behind(); y.in.move = Norm(foot->pos - y.d.hero.pos) * 0.3f; y.in.light = true; y.Run(0.35f); y.Calm(); }
	CHECK(y.seen[Ev::PropHit] == 0 && y.seen[Ev::Expose] == 0);
	// He must be waited for.
	float t = 0.f;
	y.d.hero.pos = {-900.f, 0.f, 0.f}; y.in.move = {};
	while (t < 15.f && !(y.First(PropKind::AnchorFoot) && y.First(PropKind::AnchorFoot)->open)) { y.Calm(); y.Tick(); t += 1.f / 60.f; }
	CHECKM(t > 5.f && t < 14.f && y.Tag(Ev::Reveal, "The water draws back") == 1 && y.d.delta.tide < 0.05f, "%.1f s", Do(t));
	{ // From the front his own legs are in the way.
		const Fighter& f = y.Lord();
		y.d.hero.pos = f.pos + YawDir(f.yaw + 20.f) * (f.radius + 100.f);
		const float before = y.First(PropKind::AnchorFoot)->hp;
		y.in.move = Norm(f.pos - y.d.hero.pos) * 0.3f; y.in.light = true; y.Run(0.3f);
		CHECK(y.First(PropKind::AnchorFoot)->hp == before);
	}
	const float yaw = y.Lord().yaw;
	Behind(); y.Run(0.4f);
	CHECKM(std::fabs(Wrap180(y.Lord().yaw - yaw)) < 45.f, "turned %.0f on his chain", Do(Wrap180(y.Lord().yaw - yaw)));
	foot = Behind();
	for (int i = 0; i < 6 && y.seen[Ev::Expose] == 0; ++i) { y.Calm(); foot = Behind(); y.in.move = Norm(foot->pos - y.d.hero.pos) * 0.3f; y.in.light = true; y.Run(0.32f); }
	CHECK(y.seen[Ev::Expose] == 1 && y.Lord().act == Act::Exposed);
	{ // Missed, the water comes back by itself, and past half it comes in breakers.
		Yard z; z.Meet(Boss::ReefKnight); z.d.invincible = true; z.Lord().hp = z.Lord().maxHp * 0.4f;
		z.d.hero.pos = {-1200.f, 0.f, 0.f};
		int lows = 0, was = 0;
		for (int i = 0; i < 60 * 60; ++i) { z.Tick(); lows += z.d.delta.mode == 2 && was != 2 ? 1 : 0; was = z.d.delta.mode; }
		bool breaker = false;
		for (const Event& e : z.log) { breaker = breaker || (e.type == Ev::Telegraph && static_cast<Cue>(e.b) == Cue::Stomp); }
		CHECKM(lows >= 3 && breaker, "%d low waters", lows);
	}
}

static void Pages()
{
	for (const int want : {0, 1, 3})
	{
		Yard y; y.Meet(Boss::Archivist); y.Calm(); y.in.lock = -1; y.d.invincible = true;
		y.d.hero.slots[0] = y.d.hero.slots[1] = Weapon::BriarSpear;
		// He sees a thrust, so he will thrust.
		y.in.heavy = true; y.Run(1.4f);
		y.d.delta.wait = 0.f; y.Calm(); y.Run(0.05f);
		CHECK(y.Props(PropKind::Page) == 3 && Is(y.d.BossSays().text, "Catch the pages"));
		int copies = 0; bool thrust = true, other = false;
		uint32_t serial = 0;
		for (int i = 0; i < 60 * 14; ++i)
		{
			Fighter& f = y.Lord(); f.cool = 99.f;
			if (y.d.delta.caught < want) { float best = 1e9f; for (const Prop& p : y.d.props) { if (p.kind == PropKind::Page && p.alive && p.life > 0.f && Dist2D(p.pos, y.d.hero.pos) < best) { best = Dist2D(p.pos, y.d.hero.pos); y.in.move = best > 20.f ? Norm(Flat(p.pos - y.d.hero.pos)) : Vec3(); } } }
			else if (y.d.delta.mode == 1) { y.in.move = {}; for (const Prop& p : y.d.props) { if (p.kind == PropKind::Page && p.alive && Dist2D(p.pos, y.d.hero.pos) < 150.f) { y.in.move = Norm(Flat(y.d.hero.pos - p.pos), {1.f, 0.f, 0.f}); } } }
			else { y.in.move = {}; }
			y.Tick();
			if (f.act == Act::Attack && Is(f.mv->id, "arch_copy") && f.serial != serial) { serial = f.serial; ++copies; thrust = thrust && f.mv->strikes[0].shape == Shape::Thrust && f.mv->FirstHit() > 0.7f && f.mv->cue != Cue::None; }
			other = other || (f.act == Act::Attack && !Is(f.mv->id, "arch_copy") && !Is(f.mv->id, "arch_read"));
		}
		CHECKM(copies == 3 - want && thrust && !other, "%d caught of %d, %d copies", y.d.delta.caught, want, copies);
		CHECKM(y.seen[Ev::Expose] == (want == 3 ? 1 : 0), "%d caught", want);
	}
}

static void Coins()
{
	for (int s = 0; s < 6; ++s)
	{
		for (int side = -1; side < 2; ++side)
		{ // -1 the coin, 0 the front, 1 the empty hand
			Yard y(static_cast<uint32_t>(20 + s)); y.Meet(Boss::KeeperOfFares); y.Calm(); y.in.lock = -1;
			if (s > 2) { y.Lord().hp = y.Lord().maxHp * 0.4f; y.d.invincible = true; y.Run(1.5f); y.d.invincible = false; y.d.hero.hp = 100.f; y.Calm(); }
			y.d.delta.wait = 0.f;
			for (float t = 0.f; t < 7.f && y.d.delta.mode != 2; t += 1.f / 60.f) { y.Calm(); y.Tick(); }
			CHECK(y.d.delta.mode == 2 && y.Lord().act == Act::Free);
			// Whoever counted the passes knows which hand it is.
			int hand = -1, passes = 0;
			for (const Event& e : y.log) { if (e.type == Ev::Reveal && Is(e.tag, "He holds up the coin")) { hand = e.b; passes = 0; } if (e.type == Ev::Clack && Is(e.tag, "coin")) { ++passes; if (e.b == 0) { hand ^= 1; } } }
			CHECKM(hand == y.d.delta.hand && passes >= (s > 2 ? 4 : 2), "hand %d, %d passes", hand, passes);
			const Fighter& f = y.Lord();
			const float turn = side == 0 ? 0.f : ((hand == 1) == (side < 0) ? 90.f : -90.f), hp = f.hp;
			y.d.hero.pos = f.pos + YawDir(f.yaw + turn) * (f.radius + 95.f);
			y.in.lock = y.d.boss.fighter; y.in.light = true; y.Run(0.3f);
			if (side > 0) { CHECK(f.act == Act::Exposed && y.seen[Ev::Expose] == 1); }
			if (side == 0) { CHECKM(y.seen[Ev::Expose] == 0 && y.d.delta.mode == 2 && hp - f.hp < 5.f, "%.1f", Do(hp - f.hp)); }
			if (side < 0) { CHECK(y.seen[Ev::Expose] == 0 && f.act == Act::Attack && Is(f.mv->id, "fare_toll") && f.t < f.mv->FirstHit() - 0.3f); }
		}
	}
	{ // Shut hands do not stay shut.
		Yard y; y.Meet(Boss::KeeperOfFares); y.d.invincible = true; y.d.hero.pos = {-1300.f, 0.f, 0.f};
		int rounds = 0, was = 0;
		for (int i = 0; i < 60 * 70; ++i) { y.Tick(); rounds += y.d.delta.mode == 1 && was != 1 ? 1 : 0; was = y.d.delta.mode; }
		CHECKM(rounds >= 3, "%d", rounds);
	}
}

struct Tallied { int won = 0; float time = 0.f, hp = 0.f; };
static Tallied Play(Boss who, bool rules, float arena, int n, float skill)
{
	Tallied o;
	for (int s = 0; s < n; ++s)
	{
		Yard b(static_cast<uint32_t>(s + 1));
		for (const Ability a : {Ability::LastWord, Ability::ReturnStroke, Ability::BlueShift}) { for (const int i : b.book.CheapestRoute(b.graph.NodeOf(a), 6).order) { b.book.Buy(i, 6, 1); } }
		b.d.hero.slots[1] = Weapon::TollGlaive;
		b.d.Rest(); b.Meet(who, arena);
		Bot bot; bot.skill = skill; bot.rng = Rng(static_cast<uint32_t>(s + 1) * 31u); bot.useMechanic = rules;
		float t = 0.f;
		while (t < 300.f && b.seen[Ev::BossDown] == 0 && b.seen[Ev::HeroDown] == 0) { bot.Think(b, 1.f / 60.f); b.Tick(); t += 1.f / 60.f; }
		const bool won = b.seen[Ev::BossDown] > 0;
		o.won += won ? 1 : 0; o.time += won ? t : 300.f; o.hp += won ? b.d.hero.hp : 0.f;
	}
	o.time /= static_cast<float>(n); o.hp /= static_cast<float>(n);
	return o;
}
/** Knowing the rule must matter: without it the fight is lost or takes far longer. */
static void Matters()
{
	for (const Boss who : kMine)
	{
		const Tallied with = Play(who, true, 1500.f, 6, 0.9f), without = Play(who, false, 1500.f, 6, 0.9f), wide = Play(who, true, 2400.f, 6, 0.95f), vast = Play(who, true, 3200.f, 6, 0.95f);
		std::printf("%-16s with %d/6 %3.0f s %2.0f hp   without %d/6 %3.0f s %2.0f hp   24 m %d/6 %3.0f s   32 m %d/6 %3.0f s\n", GetBoss(who).id, with.won, Do(with.time), Do(with.hp), without.won, Do(without.time), Do(without.hp), wide.won, Do(wide.time), vast.won, Do(vast.time));
		CHECKM(with.won >= 5, "%s", GetBoss(who).id);
		CHECKM(without.won + 2 <= with.won || without.time > with.time * 1.28f, "%s can be won as quickly without his rule", GetBoss(who).id);
		CHECKM(wide.won >= 5 && vast.won >= 5, "%s in a large arena: %d and %d of 6", GetBoss(who).id, wide.won, vast.won);
		CHECKM(with.time > 60.f && with.time < 180.f, "%s %.0f s", GetBoss(who).id, Do(with.time));
	}
}

/** Death, flight and a second visit leave nothing behind. */
static void Leaving()
{
	const auto Mine = [](const Duel& d) { int n = 0; for (const Prop& p : d.props) { n += p.kind >= PropKind::Root && p.kind <= PropKind::Briar && p.life > 0.f ? 1 : 0; } return n; };
	for (const Boss who : kMine)
	{
		Yard y; y.Meet(who); y.d.invincible = true; y.Lord().hp = y.Lord().maxHp * 0.4f;
		y.Run(16.f);
		y.d.EndBoss(); y.d.invincible = false; y.d.shots.clear();
		const float hp = y.d.hero.hp;
		const size_t from = y.log.size();
		y.in = HeroInput(); y.Run(4.f);
		bool hurt = false;
		for (size_t k = from; k < y.log.size(); ++k) { hurt = hurt || y.log[k].type == Ev::HeroHit; }
		CHECKM(Mine(y.d) == 0 && !hurt && y.d.hero.hp >= hp && y.d.delta.mode == 0 && y.d.delta.lit == 0 && !y.d.BossSays().text[0], "%s: %d props, hurt %d", GetBoss(who).id, Mine(y.d), hurt ? 1 : 0);
		// Again: the same room, a full bar, and only one set of furniture.
		y.Meet(who, 1500.f, true); y.Run(0.5f);
		const int one = Mine(y.d);
		y.d.EndBoss(); y.Meet(who, 1500.f, true); y.Run(0.5f);
		CHECKM(Mine(y.d) == one && y.Lord().hp == y.Lord().maxHp && y.d.boss.phase == 0, "%s: %d then %d", GetBoss(who).id, one, Mine(y.d));
		// He falls: whatever he put up goes as well.
		y.Lord().hp = 1.f; y.Lord().act = Act::Exposed; y.Lord().hold = 5.f; y.Lord().t = 0.f; y.d.hero.pos = y.Lord().pos - Vec3(y.Lord().radius + 90.f, 0.f, 0.f); y.in.lock = y.d.boss.fighter;
		for (int i = 0; i < 5 && y.seen[Ev::BossDown] == 0; ++i) { y.in.light = true; y.Run(0.4f); }
		y.in = HeroInput(); y.Run(3.f);
		CHECKM(y.seen[Ev::BossDown] == 1 && Mine(y.d) == 0, "%s: down %d, %d props", GetBoss(who).id, y.seen[Ev::BossDown], Mine(y.d));
	}
}

/** The same presses with the arm asleep and awake. */
static void Awakenings()
{
	int thorns[2] = {}; float bled[2] = {}; bool nearer = false; int stopped[2] = {};
	for (int on = 0; on < 2; ++on)
	{ // New Growth: what is pulled comes in, and thorns close behind it.
		Yard y; y.Hold(Weapon::PruningHook, on == 1);
		const int id = y.Put(Foe::Watchman, 330.f); y.in.lock = id;
		y.in.heavy = true; y.Run(1.0f);
		thorns[on] = y.Props(PropKind::Thorn);
		nearer = nearer || (on == 1 && Dist2D(y.d.Find(id)->pos, y.d.hero.pos) < 260.f);
		const int a = y.Put(Foe::Watchman, 200.f, 130.f), b = y.Put(Foe::Watchman, 200.f, -130.f);
		const float before = y.d.Find(a)->hp + y.d.Find(b)->hp + y.d.Find(id)->hp;
		y.Run(1.6f);
		bled[on] = before - y.d.Find(a)->hp - y.d.Find(b)->hp - y.d.Find(id)->hp;
		CHECKM(on ? y.Best(Weapon::PruningHook) >= 3 : y.Best(Weapon::PruningHook) == 0, "%d on thorns", y.Best(Weapon::PruningHook));
		// A hedge of hers sounds of green wood, not of the Basket Maker's ground.
		int sap = 0, all = 0;
		for (const Event& e : y.log) { if (e.type == Ev::Eruption) { ++all; sap += Hear(e, y.d).sound == FindSound("finish_sap"); } }
		CHECKM(sap == all && (all > 0) == (on == 1), "%d of %d hedges sound of wood", sap, all);
		// Nothing flies through a hedge.
		Yard z; z.Hold(Weapon::PruningHook, on == 1); z.in.lock = z.Put(Foe::Bulwark, 300.f);
		z.in.heavy = true; z.Run(0.9f);
		const int slinger = z.Put(Foe::Slinger, 1200.f); z.d.hero.hp = 100.f;
		z.Swing(slinger, 0.4f, 20.f, 10.f, Shape::Shot); z.Run(1.8f);
		stopped[on] = z.d.hero.hp == 100.f ? 1 : 0;
	}
	CHECKM(thorns[0] == 0 && thorns[1] == 1 && nearer && bled[0] == 0.f && bled[1] > 40.f, "%d %d, %.0f %.0f", thorns[0], thorns[1], Do(bled[0]), Do(bled[1]));
	CHECKM(stopped[1] == 1, "a stone came through the hedge");

	float back[3] = {};
	for (int how = 0; how < 3; ++how)
	{ // Signet: 0 asleep, 1 awake with nothing stamped, 2 awake with a stamped blow in store
		Yard y; y.Hold(Weapon::SealBlade, how > 0);
		const int id = y.Put(Foe::Bulwark, 190.f); y.in.lock = id;
		if (how != 1) { y.in.heavy = true; y.Run(1.3f); }
		CHECK((y.d.arms.stamp > 0.f) == (how == 2));
		for (int k = 0; k < 2; ++k)
		{
			if (k == 1 && how == 2) { y.Run(1.f); y.in.heavy = true; y.Run(1.3f); }
			y.d.Find(id)->act = Act::Free; y.d.Find(id)->pos = y.d.hero.pos + Vec3(190.f, 0.f, 0.f); y.d.Find(id)->push = {};
			y.Swing(id, 0.4f, 20.f, 10.f); y.Run(0.32f);
			const float before = y.d.Find(id)->hp;
			y.in.guard = y.in.guardHeld = true; y.Run(0.45f); y.in.guardHeld = false; y.Run(0.3f);
			if (k == 0) { back[how] = before - y.d.Find(id)->hp; }
		}
		CHECKM(y.seen[Ev::Parry] == 2 && y.Best(Weapon::SealBlade) == (how == 2 ? 2 : 0), "%d parries, trial %d", y.seen[Ev::Parry], y.Best(Weapon::SealBlade));
	}
	CHECKM(back[0] < 20.f && back[1] == back[0] && back[2] > back[0] + 50.f, "%.0f %.0f %.0f", Do(back[0]), Do(back[1]), Do(back[2]));

	int struck[2] = {};
	for (int on = 0; on < 2; ++on)
	{ // Noon: the light goes on through the one on the point.
		Yard y; y.Hold(Weapon::SunLance, on == 1);
		const int id = y.Put(Foe::Dummy, 380.f); y.Put(Foe::Dummy, 900.f, 20.f); y.Put(Foe::Dummy, 1400.f, -20.f); y.Put(Foe::Dummy, 900.f, 500.f);
		y.in.lock = id; y.in.heavy = true; y.Run(1.3f);
		for (const Fighter& f : y.d.foes) { struck[on] += f.hp < f.maxHp ? 1 : 0; }
		CHECK(y.Tag(Ev::Volley, "noon") == on && (on == 0 || y.Best(Weapon::SunLance) == 3) && y.d.foes[3].hp == y.d.foes[3].maxHp);
	}
	CHECKM(struck[0] == 1 && struck[1] == 3, "%d and %d", struck[0], struck[1]);

	float hurt[2] = {}, guard[2] = {}; int best = 0;
	for (int on = 0; on < 2; ++on)
	{ // Breakwater: a volley is swallowed, then goes back through everyone in the way.
		Yard y; y.Hold(Weapon::CoralBuckler, on == 1); y.d.hero.guard = 100.f;
		int id[3]; for (int i = 0; i < 3; ++i) { id[i] = y.Put(Foe::Dummy, 700.f + 220.f * static_cast<float>(i), 0.f); }
		const int archer = y.Put(Foe::Slinger, 1000.f, 700.f);
		y.in.lock = archer; y.in.guardHeld = true; y.Run(0.4f);
		for (int k = 0; k < 6; ++k) { y.Swing(archer, 0.05f, 18.f, 14.f, Shape::Shot); y.Run(0.3f); }
		y.Run(0.8f); guard[on] = y.d.hero.guard;
		const float before = y.d.Find(id[0])->hp + y.d.Find(id[1])->hp + y.d.Find(id[2])->hp;
		CHECKM(y.d.arms.shards == (on ? 6 : 0) && (on == 0 || y.d.hero.hp == 100.f), "%d shards, %.0f hp", y.d.arms.shards, Do(y.d.hero.hp));
		y.in.lock = id[0]; y.in.guardHeld = false; y.Run(1.2f);
		hurt[on] = before - y.d.Find(id[0])->hp - y.d.Find(id[1])->hp - y.d.Find(id[2])->hp;
		if (on) { best = y.Best(Weapon::CoralBuckler); CHECK(y.d.Find(id[2])->hp < y.d.Find(id[2])->maxHp); }
	}
	CHECKM(hurt[0] == 0.f && hurt[1] > 100.f && guard[1] > guard[0] + 25.f && best >= 6, "%.0f %.0f, guard %.0f %.0f, trial %d", Do(hurt[0]), Do(hurt[1]), Do(guard[0]), Do(guard[1]), best);

	float side[2] = {}; float turned[2] = {};
	for (int on = 0; on < 2; ++on)
	{ // Marginalia: a cut left in the air is drawn again towards someone it never reached.
		Yard y; y.Hold(Weapon::QuillSaber, on == 1);
		const int front = y.Put(Foe::Dummy, 220.f), left = y.Put(Foe::Dummy, 30.f, 400.f);
		y.in.lock = front; y.in.heavy = true; y.Run(1.1f);
		CHECK(y.Props(PropKind::Trace) == on);
		y.in.lock = -1; y.in.aimYaw = 100.f; y.d.hero.yaw = 100.f; y.in.awaken = on == 1; y.Run(0.2f);
		side[on] = y.d.Find(left)->maxHp - y.d.Find(left)->hp; turned[on] = static_cast<float>(y.Best(Weapon::QuillSaber));
		y.Run(1.f); CHECK(y.Props(PropKind::Trace) == 0);
	}
	CHECKM(side[0] == 0.f && side[1] > 30.f && turned[1] >= 90.f, "%.0f %.0f, turned %.0f", Do(side[0]), Do(side[1]), Do(turned[1]));
	{ // The next heavy cut draws the last one again too, across somebody who came to stand there since.
		float over[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Yard y; y.Hold(Weapon::QuillSaber, on == 1);
			y.in.aimYaw = 0.f; y.d.hero.yaw = 0.f; y.in.heavy = true; y.Run(1.1f);
			const Vec3 at = y.d.hero.pos + YawDir(50.f) * 330.f; const int mid = y.Put(Foe::Dummy, at.x, at.y);
			y.d.hero.pos = y.d.hero.pos - YawDir(0.f) * 700.f; y.in.aimYaw = 100.f; y.d.hero.yaw = 100.f; y.in.heavy = true; y.Run(1.1f);
			over[on] = y.d.Find(mid)->maxHp - y.d.Find(mid)->hp;
		}
		CHECKM(over[0] == 0.f && over[1] > 20.f, "drawn again by a heavy cut: %.0f without it, %.0f with it", Do(over[0]), Do(over[1]));
	}

	int felt[3] = {}; float held[3] = {};
	for (int how = 0; how < 3; ++how)
	{ // Equal Weight: 0 asleep, 1 awake with a full guard, 2 awake with a quarter of one
		Yard y; y.Hold(Weapon::BalanceScales, how > 0);
		y.d.hero.guard = how == 2 ? 25.f : 100.f; y.d.hero.guardDelay = 9.f;
		y.in.lock = y.Put(Foe::Dummy, 220.f); y.Put(Foe::Dummy, 100.f, 440.f); y.Put(Foe::Dummy, 100.f, -440.f); y.Put(Foe::Dummy, -190.f, 40.f);
		y.in.heavy = true; y.Run(1.2f);
		for (const Fighter& f : y.d.foes) { felt[how] += f.hp < f.maxHp ? 1 : 0; }
		held[how] = y.d.hero.guard;
		CHECKM(how != 1 || y.Best(Weapon::BalanceScales) >= 40, "%d", y.Best(Weapon::BalanceScales));
	}
	CHECKM(felt[0] == 1 && felt[1] == 4 && felt[2] < felt[1] && std::fabs(held[1] - held[0] * 0.5f) < 4.f, "%d %d %d, guard %.0f %.0f", felt[0], felt[1], felt[2], Do(held[0]), Do(held[1]));

	for (const Weapon w : kArms)
	{ // It ends, and leaves nothing standing.
		Yard y; y.Hold(w, true); CHECK(y.d.hero.Awake(w));
		y.in.lock = y.Put(Foe::Bulwark, 230.f); y.in.heavy = true; y.Run(1.2f); y.in.heavy = true; y.Run(24.f);
		CHECKM(y.d.hero.awake <= 0.f && y.Props(PropKind::Thorn) + y.Props(PropKind::Trace) == 0 && y.d.arms.stamp == 0.f && y.d.arms.shards == 0, "%s", GetWeapon(w).name);
	}
}

/** Its own moves, what mastery opens, and that every number on the card does something. */
static void Arms()
{
	std::set<std::string> ids; for (int i = 0; i < kWeapons; ++i) { const WeaponDef& w = GetWeapon(static_cast<Weapon>(i)); bool mine = false; for (const Weapon k : kArms) { mine = mine || k == static_cast<Weapon>(i); } if (!mine) { ids.insert(w.light[0].id); ids.insert(w.heavy.id); } }
	for (const Weapon w : kArms)
	{
		const WeaponDef& d = GetWeapon(w);
		std::set<std::string> own;
		for (const Move* m : {&d.light[0], &d.light[1], &d.light[2], &d.heavy, &d.finisher, &d.plunge}) { CHECKM(own.insert(m->id).second && !ids.count(m->id) && !m->strikes.empty(), "%s", m->id); }
		CHECKM(d.trialGoal > 0 && d.mods[0].effect != d.mods[1].effect && std::string(d.awakening).size() > 3, "%s", d.name);

		// Three lights, a heavy, a finisher and a plunge all land by the buttons.
		const auto Land = [&](bool alt) { Yard y; y.Hold(w, false); y.d.hero.masteryDone[static_cast<int>(w)] = alt; y.d.hero.altFinisher[static_cast<int>(w)] = alt; y.in.lock = y.Put(Foe::Dummy, 140.f); for (int i = 0; i < 2; ++i) { y.in.light = true; y.Run(d.light[static_cast<size_t>(i)].chainAt + 0.03f); } const int before = y.seen[Ev::Hit]; y.in.heavy = true; y.Run(1.6f); return std::make_pair(before, y.seen[Ev::Hit] - before); };
		const auto plain = Land(false), other = Land(true);
		CHECKM(plain.first >= 2 && plain.second >= 1 && other.second > plain.second, "%s: finisher %d, %s %d", d.name, plain.second, d.altFinisher, other.second);
		Yard p; p.Hold(w, false); p.in.lock = p.Put(Foe::Dummy, 60.f); p.Jump(); p.Run(0.25f); p.in.light = true; p.Run(1.2f);
		CHECKM(p.seen[Ev::Hit] >= 1, "%s plunge", d.name);
	}

	// Damage of the awakened thing with each modifier that promises more of it.
	const auto Kit = [](Yard& y, Weapon w, int mod) { y.d.hero.masteryDone[static_cast<int>(w)] = true; y.d.hero.modifier[static_cast<int>(w)] = mod; };
	const auto Beam = [&](int mod) { Yard y; y.Hold(Weapon::SunLance, true); Kit(y, Weapon::SunLance, mod); y.in.lock = y.Put(Foe::Dummy, 380.f); const int far_ = y.Put(Foe::Dummy, 1200.f); y.in.heavy = true; y.Run(1.3f); return y.d.Find(far_)->maxHp - y.d.Find(far_)->hp; };
	CHECKM(std::fabs(Beam(1) / Beam(0) - 1.3f) < 0.03f && Beam(2) == Beam(0), "%.2f", Do(Beam(1) / Beam(0)));
	const auto Shock = [&](int mod) { Yard y; y.Hold(Weapon::BalanceScales, true); Kit(y, Weapon::BalanceScales, mod); y.d.hero.guard = 100.f; const int by = y.Put(Foe::Dummy, 100.f, 400.f); y.in.lock = y.Put(Foe::Dummy, 220.f); y.in.heavy = true; y.Run(1.2f); return y.d.Find(by)->maxHp - y.d.Find(by)->hp; };
	CHECKM(std::fabs(Shock(2) / Shock(0) - 1.3f) < 0.03f, "%.2f", Do(Shock(2) / Shock(0)));
	const auto Stamped = [&](int mod) { Yard y; y.Hold(Weapon::SealBlade, true); Kit(y, Weapon::SealBlade, mod); const int id = y.Put(Foe::Bulwark, 190.f); y.in.lock = id; y.in.heavy = true; y.Run(1.3f); y.d.Find(id)->act = Act::Free; y.d.Find(id)->pos = y.d.hero.pos + Vec3(190.f, 0.f, 0.f); y.d.Find(id)->push = {}; y.Swing(id, 0.4f, 20.f, 10.f); y.Run(0.32f); const float hp = y.d.Find(id)->hp; y.in.guard = y.in.guardHeld = true; y.Run(0.45f); return hp - y.d.Find(id)->hp; };
	CHECKM(std::fabs(Stamped(1) / Stamped(0) - 1.35f) < 0.05f, "%.2f", Do(Stamped(1) / Stamped(0)));
	const auto Line = [&](int mod) { Yard y; y.Hold(Weapon::QuillSaber, true); Kit(y, Weapon::QuillSaber, mod); const int left = y.Put(Foe::Dummy, 30.f, 400.f); y.in.lock = y.Put(Foe::Dummy, 220.f); y.in.heavy = true; y.Run(1.1f); y.in.lock = -1; y.in.aimYaw = 100.f; y.d.hero.yaw = 100.f; y.in.awaken = true; y.Run(0.2f); return y.d.Find(left)->maxHp - y.d.Find(left)->hp; };
	CHECKM(std::fabs(Line(2) / Line(0) - 1.35f) < 0.05f, "%.2f", Do(Line(2) / Line(0)));
	const auto Reef = [&](int mod) { Yard y; y.Hold(Weapon::CoralBuckler, true); Kit(y, Weapon::CoralBuckler, mod); const int front = y.Put(Foe::Dummy, 500.f), archer = y.Put(Foe::Slinger, 900.f, 700.f); y.in.lock = archer; y.in.guardHeld = true; y.Run(0.4f); for (int k = 0; k < 3; ++k) { y.Swing(archer, 0.05f, 18.f, 14.f, Shape::Shot); y.Run(0.3f); } y.Run(0.8f); y.in.lock = front; y.in.guardHeld = false; y.Run(1.f); return y.d.Find(front)->maxHp - y.d.Find(front)->hp; };
	CHECKM(std::fabs(Reef(1) / Reef(0) - 1.3f) < 0.05f, "%.2f", Do(Reef(1) / Reef(0)));
	const auto Tare = [&](int mod) { Yard y; y.Hold(Weapon::BalanceScales, false); Kit(y, Weapon::BalanceScales, mod); y.d.hero.guard = 40.f; y.d.hero.guardDelay = 9.f; y.in.lock = y.Put(Foe::Dummy, 140.f); for (int i = 0; i < 2; ++i) { y.in.light = true; y.Run(0.42f); } y.in.heavy = true; y.Run(1.0f); return y.d.hero.guard; };
	CHECKM(Tare(1) > Tare(0) + 12.f, "%.0f and %.0f", Do(Tare(0)), Do(Tare(1)));
	const auto Prick = [&](int mod) { Yard y; y.Hold(Weapon::PruningHook, true); Kit(y, Weapon::PruningHook, mod); const int id = y.Put(Foe::Watchman, 330.f); y.in.lock = id; y.in.heavy = true; y.Run(1.0f); const float hp = y.d.Find(id)->hp; y.Run(1.2f); return hp - y.d.Find(id)->hp; };
	CHECKM(std::fabs(Prick(2) / Prick(0) - 1.4f) < 0.05f, "%.2f", Do(Prick(2) / Prick(0)));
	const auto Reach = [&](Weapon w, int mod, float at) { Yard y; y.Hold(w, false); Kit(y, w, mod); y.Put(Foe::Dummy, at); y.in.light = true; y.d.hero.yaw = 0.f; y.Run(0.5f); return y.seen[Ev::Hit]; };
	const auto Furthest = [&](Weapon w, int mod) { float at = 200.f; while (at < 700.f && Reach(w, mod, at) > 0) { at += 5.f; } return at; };
	CHECKM(Furthest(Weapon::PruningHook, 1) > Furthest(Weapon::PruningHook, 0) + 20.f && Furthest(Weapon::SunLance, 2) > Furthest(Weapon::SunLance, 0) + 20.f, "%.0f %.0f %.0f %.0f", Do(Furthest(Weapon::PruningHook, 0)), Do(Furthest(Weapon::PruningHook, 1)), Do(Furthest(Weapon::SunLance, 0)), Do(Furthest(Weapon::SunLance, 2)));
	float longest = 0.f; for (const Weapon w : kArms) { if (w != Weapon::SunLance) { longest = std::max(longest, Furthest(w, 0)); } }
	CHECKM(Furthest(Weapon::SunLance, 0) > longest + 100.f, "%.0f", Do(longest));
	const auto Quick = [&](int mod) { Yard y; y.Hold(Weapon::QuillSaber, false); Kit(y, Weapon::QuillSaber, mod); y.in.lock = y.Put(Foe::Dummy, 160.f); y.in.heavy = true; float t = 0.f; while (t < 2.f && y.seen[Ev::Hit] == 0) { y.Tick(1.f / 120.f); t += 1.f / 120.f; } return t; };
	CHECKM(Quick(1) < Quick(0) * 0.85f, "%.2f and %.2f s", Do(Quick(0)), Do(Quick(1)));
	const auto Third = [&](int mod) { Yard y; y.Hold(Weapon::CoralBuckler, false); Kit(y, Weapon::CoralBuckler, mod); const int id = y.Put(Foe::Bulwark, 190.f); y.in.lock = id; y.d.hero.charges = 0; for (int k = 0; k < 3; ++k) { y.d.Find(id)->act = Act::Free; y.d.Find(id)->guard = 200.f; y.Swing(id, 0.4f, 10.f, 5.f); y.Run(0.32f); y.in.guard = y.in.guardHeld = true; y.Run(0.4f); y.in.guardHeld = false; y.Run(0.4f); if (k < 2) { y.d.hero.charges = 0; } } return y.d.hero.charges; };
	CHECKM(Third(2) == Third(0) + 1, "%d and %d", Third(0), Third(2));
	const auto Answer = [&](int mod) { Yard y; y.Hold(Weapon::SealBlade, false); Kit(y, Weapon::SealBlade, mod); const int id = y.Put(Foe::Bulwark, 190.f); y.in.lock = id; y.Swing(id, 0.4f, 10.f, 5.f); y.Run(0.32f); y.in.guard = y.in.guardHeld = true; y.Run(0.15f); y.in.guardHeld = false; const float hp = y.d.Find(id)->hp; y.in.light = true; y.Run(0.5f); return hp - y.d.Find(id)->hp; };
	CHECKM(Answer(2) > Answer(0) * 1.2f, "%.0f and %.0f", Do(Answer(0)), Do(Answer(2)));
}

/** What is drawn: every prop has a model of its own, the coin is where the rule says, and no effect sheet runs over. */
static void Seen(Rig& r)
{
	Game& g = r.g;
	for (const Boss who : kMine)
	{
		Arena& a = r.world.arenas[static_cast<size_t>(who)];
		const Vec3 was = a.pos, gate = a.gate; const float radius = a.radius;
		CHECKM(a.Open() || !g.BossReady(who), "%s must wait for his land", GetBoss(who).id);
		a.pos = r.world.arenas[0].pos; a.radius = 1500.f; a.gate = r.world.arenas[0].gate;
		const Vec3 bell = r.world.arenas[0].pos; r.world.arenas[0].pos = {900000.f, 0.f, 0.f};
		r.Teleport(a.gate); g.duel.Rest();
		for (int i = 0; i < 1800 && !g.duel.boss.Active(); ++i) { Pad p; p.move = Norm(Flat(a.pos - g.stride.pos)); r.Tick(p); }
		CHECKM(g.duel.boss.Active() && g.duel.boss.id == who, "%s", GetBoss(who).id);
		Cast cast; Effects fx;
		std::set<int> pieces; size_t most[3] = {}; bool sign = false, coin = false; int stances = 0;
		if (Fighter* f = g.duel.Find(g.duel.boss.fighter)) { f->hp = f->maxHp * 0.45f; }
		for (int i = 0; i < 60 * 45 && g.duel.boss.Active(); ++i)
		{
			g.duel.hero.hp = 100.f; if (Fighter* f = g.duel.Find(g.duel.boss.fighter)) { f->hp = std::max(f->hp, f->maxHp * 0.4f); }
			r.Fight();
			cast.Tick(1.f / 60.f, g); fx.Tick(1.f / 60.f, g, cast);
			const Vec3 eye = g.stride.pos + Vec3(-420.f, 60.f, 260.f), fwd = Norm(g.stride.pos + Vec3(0.f, 0.f, 120.f) - eye), right = Norm(Cross(Vec3(0.f, 0.f, 1.f), fwd));
			fx.Build(eye, right, Cross(fwd, right), g);
			for (int k = 0; k < 3; ++k) { most[k] = std::max(most[k], fx.quads[k].size() / 4); }
			for (const Model& m : cast.models) { if (!m.gear && m.mesh >= static_cast<int>(Piece::RootHeart)) { pieces.insert(m.mesh); coin = coin || (m.mesh == static_cast<int>(Piece::FareCoin) && Dist2D(m.pos, g.duel.Find(g.duel.boss.fighter)->pos) < 260.f && m.pos.z > g.stride.pos.z + 120.f); } }
			sign = sign || g.duel.BossSays().text[0]; stances |= 1 << g.duel.boss.pose;
		}
		const size_t want = who == Boss::WaxNotary ? 3 : who == Boss::Graftmother ? 3 : who == Boss::Archivist || who == Boss::KeeperOfFares ? 1 : 2;
		CHECKM(pieces.size() >= want && sign && (who != Boss::KeeperOfFares || coin), "%s: %d pieces", GetBoss(who).id, static_cast<int>(pieces.size()));
		for (int k = 0; k < 3; ++k) { CHECKM(most[k] < Effects::kQuads[k], "%s sheet %d: %d quads", GetBoss(who).id, k, static_cast<int>(most[k])); }
		std::printf("%-16s %d pieces, at most %4d %4d %3d quads, stances %x\n", GetBoss(who).id, static_cast<int>(pieces.size()), static_cast<int>(most[0]), static_cast<int>(most[1]), static_cast<int>(most[2]), static_cast<unsigned>(stances));
		g.duel.EndBoss();
		cast.Tick(1.f / 60.f, g);
		// A hoist, a plate or a bell that stands there anyway is not his.
		const auto Stood = [&r](const Vec3& p) { return std::any_of(r.world.reachMarks.begin(), r.world.reachMarks.end(), [&p](const ReachMark& m) { return Dist2D(m.pos, p) < 400.f || (m.kind != SpotKind::Bell && Dist2D(m.box, p) < 300.f); }); };
		int left = 0; for (const Model& m : cast.models) { left += !m.gear && m.mesh >= static_cast<int>(Piece::RootHeart) && !Stood(m.pos) ? 1 : 0; }
		CHECKM(left == 0, "%s leaves %d models", GetBoss(who).id, left);
		a.pos = was; a.radius = radius; a.gate = gate; r.world.arenas[0].pos = bell;
	}
}

/** Through the whole game: die, come back, win, take the arm, prove it, and win again. */
static void Whole(Rig& r)
{
	Game& g = r.g;
	const Boss who = Boss::ReefKnight; const Weapon arm = Weapon::CoralBuckler;
	Arena& a = r.world.arenas[static_cast<size_t>(who)];
	a.pos = r.world.arenas[0].pos; a.radius = 1500.f; a.gate = r.world.arenas[0].gate; r.world.arenas[0].pos = {900000.f, 0.f, 0.f};
	CHECK(!g.prog.Owns(arm) && g.BossReady(who));
	r.Teleport(a.gate); g.duel.Rest();
	for (int i = 0; i < 6000 && g.phase != Phase::Dead; ++i) { Pad p; if (!g.duel.boss.Active()) { p.move = Norm(Flat(a.pos - g.stride.pos)); } r.Tick(p); }
	CHECK(g.phase == Phase::Dead);
	r.Run(4.f);
	CHECK(g.phase == Phase::Play && !g.duel.boss.Active() && !g.duel.BossSays().text[0]);
	bool left = false; for (const Prop& p : g.duel.props) { left = left || (p.kind >= PropKind::Root && p.kind <= PropKind::Briar && p.life > 0.f); }
	CHECK(!left);
	CHECKM(r.Beat(who, 6), "deaths %d", g.prog.deaths);
	CHECK(g.prog.Has(who) && g.prog.Owns(arm));
	const std::string text = g.SaveText();
	CHECK(r.Beat(who, 6, true));
	CHECK(g.prog.Has(who) && !text.empty());
}

/** No corner of the room is safe from him, and whoever stands still in it falls. */
static void Corners()
{
	for (const Boss who : kMine)
	{
		int spots = 0, fell = 0; float slowest = 0.f; std::string safe;
		for (const float arena : {1500.f, 3200.f})
		{
			for (int k = 0; k < 9; ++k)
			{
				Yard y(static_cast<uint32_t>(40 + k)); y.Meet(who, arena);
				const Prop* p = nullptr; for (const Prop& q : y.d.props) { if (q.kind >= PropKind::Root && q.kind <= PropKind::Page) { p = &q; } }
				// Four at the wall, two behind the furniture, the middle, and two half way.
				const Vec3 at = k < 4 ? YawDir(45.f + 90.f * static_cast<float>(k)) * (arena * 0.97f) : k < 6 && p ? p->pos + Norm(p->pos, {1.f, 0.f, 0.f}) * (k == 4 ? 140.f : -140.f) : k == 6 ? Vec3(40.f, 0.f, 0.f) : YawDir(k == 7 ? 100.f : 280.f) * (arena * 0.5f);
				++spots;
				float t = 0.f;
				while (t < 120.f && y.seen[Ev::HeroDown] == 0) { y.d.hero.pos = at; y.d.hero.push = {}; y.in.lock = y.d.boss.fighter; y.Tick(); t += 1.f / 60.f; }
				fell += y.seen[Ev::HeroDown] ? 1 : 0; slowest = std::max(slowest, t);
				if (!y.seen[Ev::HeroDown]) { safe += " " + std::to_string(k) + (arena > 2000.f ? "L" : "S") + ":" + std::to_string(static_cast<int>(y.d.hero.hp)); }
			}
		}
		CHECKM(fell == spots, "%s cannot reach her at%s", GetBoss(who).id, safe.c_str());
		std::printf("%-16s she falls at each of %d spots, the last after %.0f s\n", GetBoss(who).id, spots, Do(slowest));
	}
}

/** What the second half changes for the three whose change is in the rule itself. */
static void Halves()
{
	for (const bool late : {false, true})
	{
		Yard y(4); y.Meet(Boss::Lensmaker); y.d.invincible = true; if (late) { y.Lord().hp = y.Lord().maxHp * 0.4f; y.Run(0.2f); }
		const auto Yaw = [&y]() { for (const Prop& p : y.d.props) { if (p.kind == PropKind::Reflector) { return p.yaw; } } return 0.f; };
		int turns = 0, side = 0; float was = Yaw(), most = 0.f;
		for (int i = 0; i < 60 * 50; ++i) { y.Tick(); const float now = Yaw(), step = Wrap180(now - was); was = now; most = std::max(most, std::fabs(step)); const int s = step > 0.001f ? 1 : step < -0.001f ? -1 : side; if (side && s != side) { ++turns; } side = s; }
		CHECKM(late ? turns >= 3 && most < 0.5f : turns == 0, "the shadow turned back %d times, %.2f degrees a step", turns, Do(most));

		Yard a(4); a.Meet(Boss::Archivist); a.d.invincible = true; if (late) { a.Lord().hp = a.Lord().maxHp * 0.4f; a.Run(0.2f); }
		// Two different cuts, so that he has two to choose from.
		a.in.lock = -1; a.d.hero.slots[0] = Weapon::BriarSpear; a.in.heavy = true; a.Run(1.4f); a.in.light = true; a.Run(0.8f);
		a.Calm(); a.d.delta.wait = 0.f; a.d.hero.pos = {-300.f, 0.f, 0.f};
		std::set<std::string> kinds; int pages = 0; uint32_t serial = 0;
		for (int i = 0; i < 60 * 13; ++i) { a.Calm(); a.Tick(); pages = std::max(pages, a.d.delta.pages); const Fighter& f = a.Lord(); if (f.act == Act::Attack && Is(f.mv->id, "arch_copy") && f.serial != serial) { serial = f.serial; kinds.insert(std::to_string(static_cast<int>(f.mv->clip)) + "/" + std::to_string(static_cast<int>(f.mv->strikes[0].reach))); } }
		CHECKM(pages == (late ? 4 : 3) && kinds.size() == (late ? 2u : 1u), "%d pages, %d kinds of copy", pages, static_cast<int>(kinds.size()));
	}
}

int main()
{
	gJson = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	Warnings();
	Roots();
	Seals();
	Noon();
	Tide();
	Pages();
	Coins();
	Halves();
	Corners();
	Leaving();
	Awakenings();
	Arms();
	Matters();
	auto r = std::make_unique<Rig>();
	r->g.NewGame(); r->Run(0.5f);
	Seen(*r);
	Whole(*r);
	return Done("delta");
}
