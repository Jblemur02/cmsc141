// One weapon in his hand, an empty yard, and people to try it on. For the tests of what each weapon does that no other does.
//
//	const auto r = Twice<float>(Weapon::Pendulum, [](Yard& y) { const int id = y.Put(Foe::Watchman, 200.f); ...; return y.Lost(id); });
//	CHECKM(r.on > r.off * 1.5f, "%.0f against %.0f", ...);      // the same scene, with and without the signature
#pragma once
#include "ab/ArmSheet.h"
#include "ab/Progress.h"
#include "ab/Side.h"
#include "ab/Sound.h"
#include "check.h"
#include "sim.h"
#include <functional>
#include <map>
#include <memory>

struct Yard : Bench
{
	ab::Weapon arm;
	std::vector<std::unique_ptr<ab::Move>> moves;
	std::map<int, float> whole;      // what everybody had when they came
	int flying = 0;

	explicit Yard(ab::Weapon w, uint32_t seed = 11u) : arm(w)
	{
		book.Bind(&graph);
		d.Reset(seed); d.Bind(&book, &world);
		d.hero.slots[0] = d.hero.slots[1] = ab::IsRanged(w) ? ab::Weapon::Refrain : w;
		if (ab::IsRanged(w)) { d.hero.ranged = w; d.hero.drawn = true; reins = false; }
		d.Rest();
		for (int& n : d.bag.count) { n = 20; }
		in.lock = -1;
		Tick();
	}
	/** Buys a skill together with everything on the way to it. */
	void Learn(ab::Ability a)
	{
		std::string err;
		if (graph.Nodes().empty()) { graph.Load(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), err); book.Bind(&graph); }
		for (const int i : book.CheapestRoute(graph.NodeOf(a), 40).order) { book.Buy(i, 60, 12); }
		CHECK(book.Has(a));
	}

	// ---- People. `north` is ahead of him, `east` to his right.
	/** Somebody who faces him. Awake people do not strike by themselves unless `fights`. */
	int Put(ab::Foe k, float north, float east = 0.f, bool awake = true, bool fights = false, float hp = 0.f)
	{
		const int id = d.AddFoe(k, {north, east, 0.f}, ab::DirYaw(ab::Vec3(-north, -east, 0.f)), 7);
		ab::Fighter& f = *d.Find(id);
		f.aware = awake; f.cool = fights ? 0.3f : 999.f;
		if (hp > 0.f) { f.hp = f.maxHp = hp; }
		whole[id] = f.hp;
		return id;
	}
	ab::Fighter& Of(int id) { return *d.Find(id); }
	/** Health gone since he came. */
	float Lost(int id) const { const ab::Fighter* f = d.Find(id); const auto w = whole.find(id); return f && w != whole.end() ? w->second - std::max(0.f, f->hp) : 0.f; }
	bool Down(int id) const { const ab::Fighter* f = d.Find(id); return !f || !f->Alive(); }
	float Far(int id) const { const ab::Fighter* f = d.Find(id); return f ? ab::Dist2D(f->pos, d.hero.pos) : 1e9f; }
	/** He strikes once, `t0` seconds from now. */
	void Strikes(int id, float t0 = 0.5f, int flags = ab::SF_None, float damage = 20.f, float guard = 20.f, float lunge = 0.f)
	{
		moves.emplace_back(new ab::Move);
		ab::Move& m = *moves.back();
		m.id = "test"; m.total = t0 + 0.6f; m.lunge = lunge;
		m.strikes = {ab::ArcOf(t0, t0 + 0.08f, -70.f, 70.f, 420.f, damage, guard, flags, 260.f)};
		ab::Fighter& f = Of(id);
		f.act = ab::Act::Attack; f.t = 0.f; f.hold = m.total; f.mv = &m; f.mvIndex = 0; f.serial = 90000u + static_cast<uint32_t>(moves.size());
	}
	/** Something flies at him from there. */
	void Shoots(const ab::Vec3& from, int by = -1, int flags = ab::SF_None, float speed = 1500.f, float damage = 12.f)
	{
		ab::Shot s;
		s.id = 70000 + ++flying; s.serial = 80000u + static_cast<uint32_t>(flying); s.from = by; s.pos = from + ab::Vec3(0.f, 0.f, 110.f);
		s.vel = ab::Norm(d.hero.pos + ab::Vec3(0.f, 0.f, 100.f) - s.pos) * speed; s.damage = damage; s.guard = 10.f; s.radius = 14.f; s.life = 4.f; s.flags = static_cast<uint16_t>(flags);
		d.shots.push_back(s);
	}

	// ---- His hands. Each of them runs until the thing is done or can be followed by the next.
	void Light(int n = 1, float gap = 0.f) { for (int i = 0; i < n; ++i) { in.light = true; Tick(); Settle(gap); } }
	void Heavy(float held = 0.1f, float gap = 0.f) { in.heavy = in.heavyHeld = true; Run(held); in.heavyHeld = false; Tick(); Settle(gap); }
	void Dodge(const ab::Vec3& way, float after = 0.45f) { in.move = way; in.dodge = true; Tick(); in.move = {}; Run(after); }
	/** The guard goes up `before` seconds before the blow of Strikes(id, t0): under a fifth of a second is a parry. */
	void Guard(float t0, float before, float after = 0.35f) { Run(std::max(0.f, t0 - before)); in.guard = in.guardHeld = true; Tick(); Run(before + after); in.guardHeld = false; Tick(); }
	void Parry(int id, int flags = ab::SF_None, float after = 0.2f) { d.hero.yaw = ab::DirYaw(Of(id).pos - d.hero.pos); in.lock = id; Run(0.35f); Strikes(id, 0.4f, flags); Guard(0.4f, 0.08f, after); }
	void Block(int id, int flags = ab::SF_None, float after = 0.3f) { d.hero.yaw = ab::DirYaw(Of(id).pos - d.hero.pos); in.lock = id; Run(0.35f); Strikes(id, 0.7f, flags); Guard(0.7f, 0.6f, after); }
	void Pincer(int id) { d.hero.charges = std::max(d.hero.charges, 1); in.lock = id; in.echo = true; Tick(); Run(1.4f); }
	/** From behind and unheard. */
	void Takedown(int id, bool gentle = false)
	{
		const ab::Fighter& f = Of(id);
		in.crouched = true; in.seen = 0.5f;
		d.hero.pos = f.pos - ab::YawDir(f.yaw) * 95.f; d.hero.yaw = f.yaw;
		Run(0.1f); in.slay = true; in.knock = gentle; Tick(); in.slay = false; Run(2.f); in.knock = false;
	}
	/** Until the swing is over, and `gap` more. */
	void Settle(float gap = 0.f) { for (int i = 0; i < 300 && (d.hero.act == ab::Act::Attack || d.hero.act == ab::Act::Charge); ++i) { if (gap <= 0.f && d.hero.mv && d.hero.t >= d.hero.mv->chainAt) { break; } Tick(); } if (gap > 0.f) { Run(gap); } }

	// ---- What was seen and heard of it.
	int Beats(ab::Beat b) const { int n = 0; for (const ab::Event& e : log) { n += e.type == ab::Ev::Sign && e.a == static_cast<int>(arm) && e.b == static_cast<int>(b) ? 1 : 0; } return n; }
	int Offs() const { return Beats(ab::Beat::Off); }
	int Best() const { int n = 0; for (const ab::Event& e : log) { if (e.type == ab::Ev::Trial && e.a == static_cast<int>(arm)) { n = std::max(n, e.b); } } return n; }
	int Swung(const char* id) const { int n = 0; for (const ab::Event& e : log) { n += e.type == ab::Ev::Swing && std::string(e.tag) == id ? 1 : 0; } return n; }
	ab::SignMemory& Mem() { return d.memory[static_cast<int>(arm)]; }
};

/** The same scene, first with the signature muted and then with it. */
template <class R> struct Pair { R off, on; };
template <class R> Pair<R> Twice(ab::Weapon w, const std::function<R(Yard&)>& scene)
{
	Pair<R> r{};
	{ const ab::Mute quiet(w); Yard y(w); r.off = scene(y); CHECKM(y.Beats(ab::Beat::Ready) == 0 && y.Offs() == 0, "%s is not muted", ab::GetArm(w).name); }
	{ Yard y(w); r.on = scene(y); }
	return r;
}

/** Puts other hooks into a weapon's row until the end of the block. For the tests of the framework only. */
struct Borrow
{
	ab::ArmSheet& sheet;
	ab::ArmSheet was;
	explicit Borrow(ab::Weapon w) : sheet(const_cast<ab::ArmSheet&>(ab::SheetOf(w))), was(sheet) { sheet.sign = ab::MeleeSign(); sheet.shot = ab::RangedSign(); sheet.trial = ab::OwnTrial(); }
	~Borrow() { sheet = was; }
	Borrow(const Borrow&) = delete;
	Borrow& operator=(const Borrow&) = delete;
};

/** A world that has one thing for every tag, where the test wants it, and writes down what was done to it. */
struct StandIn : ab::IWorldThings
{
	std::vector<ab::WorldThing> things;
	std::vector<ab::ThingAsk> used;
	bool willing = true;
	bool any = false;                // answers every tag with something right where it is asked for
	void Add(const char* tag, const ab::Vec3& pos, const ab::Vec3& dir = {1.f, 0.f, 0.f}) { things.push_back({tag, static_cast<int>(things.size()), pos, dir, 60.f}); }
	bool Answer(const ab::ThingAsk& q, ab::WorldThing& out) override
	{
		if (!willing) { return false; }
		if (q.act) { used.push_back(q); return true; }
		if (any) { out = {q.tag, 0, q.at, {1.f, 0.f, 0.f}, 60.f}; return true; }
		float best = q.reach; bool found = false;
		for (const ab::WorldThing& t : things) { const float k = ab::Dist(t.pos, q.at) - t.radius; if (std::string(t.tag) == q.tag && k < best) { best = k; out = t; found = true; } }
		return found;
	}
};
