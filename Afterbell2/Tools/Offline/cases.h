// The same scene with and without a skill, for tests that measure what the skill does.
#pragma once
#include "check.h"
#include "rig.h"
#include <functional>
#include <initializer_list>
#include <memory>

inline const std::string& SkillText() { static const std::string s = ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"); return s; }

/** Learns everything on the way to a node. */
inline void Learn(ab::SkillBook& book, int node) { for (const int i : book.CheapestRoute(node, ab::kAllBosses).order) { book.Buy(i, ab::kAllBosses, 1); } }
/** Learns every node that raises one stat. */
inline void Learn(ab::SkillBook& book, const ab::SkillGraph& graph, ab::Stat s) { for (size_t i = 0; i < graph.Nodes().size(); ++i) { if (graph.At(static_cast<int>(i)).stat == s && !graph.At(static_cast<int>(i)).isAbility) { Learn(book, static_cast<int>(i)); } } }

/** A flat field with one hero, foes that only do what they are told and a book that knows only what the case is about. */
struct Case : Bench
{
	explicit Case(std::initializer_list<ab::Ability> have = {}, ab::Stat stat = ab::Stat::Count)
	{
		std::string err;
		graph.Load(SkillText(), err);
		book.Bind(&graph);
		for (const ab::Ability a : have) { Learn(book, graph.NodeOf(a)); }
		if (stat != ab::Stat::Count) { Learn(book, graph, stat); }
		d.Reset(3); d.Bind(&book, &world); d.Rest();
		in.lock = -1;
	}
	int Put(ab::Foe k, float x, float y = 0.f, bool aware = true) { const int id = d.AddFoe(k, {x, y, 0.f}, ab::DirYaw(ab::Vec3(-x, -y, 0.f)), 1); d.Find(id)->aware = aware; d.Find(id)->cool = 99.f; return id; }
	ab::Fighter& At(int id) { return *d.Find(id); }
	/** Makes a foe throw one chosen strike, landing `t0` seconds from now. */
	void Strikes(int id, int flags, float t0 = 0.5f, float damage = 20.f, float guard = 20.f)
	{
		using namespace ab;
		Fighter* f = d.Find(id);
		moves.emplace_back(new ab::Move);
		ab::Move& m = *moves.back();
		m.id = "test"; m.total = t0 + 0.6f;
		Strike s;
		s.t0 = t0; s.t1 = t0 + 0.08f; s.shape = Shape::Arc; s.a0 = -70.f; s.a1 = 70.f; s.reach = 420.f; s.width = 90.f; s.damage = damage; s.guard = guard; s.push = 260.f; s.flags = static_cast<uint16_t>(flags);
		m.strikes = {s};
		f->act = Act::Attack; f->t = 0.f; f->hold = m.total; f->mv = &m; f->mvIndex = 0; f->serial = 90000u + static_cast<uint32_t>(moves.size());
	}
	/** Sends an ordinary thrown weapon at her chest. */
	void Throw(const ab::Vec3& from, int by = 0, float speed = 1500.f)
	{
		using namespace ab;
		Shot s;
		s.id = 70000 + static_cast<int>(log.size()); s.pos = from; s.vel = Norm(d.hero.pos + Vec3(0.f, 0.f, 100.f) - from) * speed; s.damage = 12.f; s.guard = 10.f; s.from = by; s.serial = 80000u + static_cast<uint32_t>(log.size());
		d.shots.push_back(s);
	}
	void Parry(int id, int flags = 0) { using namespace ab; d.hero.yaw = DirYaw(d.Find(id)->pos - d.hero.pos); in.lock = id; in.guardHeld = false; Run(0.30f); Strikes(id, flags, 0.4f, 20.f, 20.f); Run(0.32f); in.guardHeld = true; Run(0.25f); in.guardHeld = false; }
	void Cast(ab::Element e, float wait = 0.1f) { d.hero.element = e; in.cast = true; Tick(); in.cast = false; Run(wait); }
	/** Puts an element on the blade as a cast would, for those that have no cast of their own yet. */
	void Charge(ab::Element e, float seconds = 6.f) { d.hero.infused = e; d.hero.infuse = seconds; }
	bool Saw(ab::Ev e, const char* tag) const { for (const ab::Event& x : log) { if (x.type == e && std::string(x.tag) == tag) { return true; } } return false; }
	int Times(ab::Ev e, const char* tag) const { int n = 0; for (const ab::Event& x : log) { n += x.type == e && std::string(x.tag) == tag ? 1 : 0; } return n; }
	std::vector<std::unique_ptr<ab::Move>> moves;
};

/** Runs one scene without the skill and once with it. */
template <class R> std::pair<R, R> Both(ab::Ability a, const std::function<R(Case&)>& scene) { Case off, on({a}); CHECK(!off.book.Has(a) && on.book.Has(a)); const R x = scene(off), y = scene(on); return {x, y}; }
template <class R> std::pair<R, R> Both(ab::Stat s, const std::function<R(Case&)>& scene) { Case off, on({}, s); CHECK(off.book.Bonus(s) <= 0.f && on.book.Bonus(s) > 0.f); const R x = scene(off), y = scene(on); return {x, y}; }

/** The same for the whole game: every guardian beaten, points for everything, and then only what the case is about. */
inline void Begin(Rig& r) { r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; }
/** Buys the way to one node as a player does, with as many trophies as its gates ask for. */
inline void Give(Rig& r, int node)
{
	r.g.prog.level = ab::kMaxLevel;
	for (int b = 0; b < ab::kBosses && !r.g.book.CheapestRoute(node, r.g.prog.BossCount()).legal; ++b) { r.g.prog.AwardBoss(static_cast<ab::Boss>(b)); }
	CHECK(r.g.BuyRoute(node));
}
inline void Give(Rig& r, ab::Ability a) { Give(r, r.g.graph.NodeOf(a)); CHECK(r.g.book.Has(a)); }
inline void Give(Rig& r, ab::Stat s) { for (size_t i = 0; i < r.g.graph.Nodes().size(); ++i) { const ab::SkillNode& n = r.g.graph.Nodes()[i]; if (n.stat == s && !n.isAbility && !r.g.book.Owns(static_cast<int>(i))) { Give(r, static_cast<int>(i)); } } }
