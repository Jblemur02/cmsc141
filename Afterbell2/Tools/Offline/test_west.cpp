// The western lands of the second shore, played through the same pad the player uses: the crossing and its gate, rafts, the desert's wind, the lifts of the quarry.
#include "rig.h"
#include "ab/FarPlan.h"
#include "ab/Sound.h"
#include <cstring>
#include <map>
#include <set>
using namespace ab;

namespace
{
bool talk = false;

struct Hiker : Rig
{
	Hiker() { g.NewGame(); g.SkipIntro(); Run(0.1f); d.invincible = false; }
	Vec3& Pos() { return g.stride.pos; }
	void Set(const Vec3& at, float yaw) { Teleport(at, yaw); walk.s = g.stride; d.hero.pos = g.stride.pos; }
	/** Nothing wakes up on the way: these tests are about the ground. */
	void Step(Pad p = {}) { Tick(p); for (const Event& e : g.events) { ++heard[e.type]; if (e.tag && *e.tag) { ++tags[e.tag]; } } g.events.clear(); d.ClearFoes(-1); lost += std::max(0.f, was - d.hero.hp); was = d.hero.hp; }
	void Wait(float s) { for (float t = 0.f; t < s; t += 1.f / 60.f) { Step(); } }
	std::map<Ev, int> heard; std::map<std::string, int> tags;
	float was = 0.f, lost = 0.f;
	/** Heads for a point over whatever ends in front of her. `leap` jumps where the floor stops. */
	bool Go(const Vec3& goal, float seconds, float reach, bool leap = false, bool sprint = true, float high = 260.f)
	{
		float stuck = 0.f;
		for (float t = 0.f; t < seconds; t += 1.f / 60.f)
		{
			const Vec3 p = g.stride.pos, way = Norm(Flat(goal - p));
			if (Dist2D(p, goal) < reach && std::fabs(p.z - goal.z) < high && !g.stride.Scripted()) { return true; }
			Pad in_;
			in_.move = leap || sprint ? way : way * 0.4f; in_.sprint = sprint; in_.jumpHeld = true;
			const Gait gait = g.stride.gait;
			if (gait == Gait::Climb || gait == Gait::Ledge) { in_.move = -g.stride.wall; in_.sprint = false; stuck = gait == Gait::Ledge ? stuck + 1.f / 60.f : 0.f; if (stuck > 1.f) { in_.jump = true; stuck = 0.f; } }
			else if (gait == Gait::Ground)
			{
				if (leap && world.Ground(p + way * 100.f + Vec3(0.f, 0.f, 60.f), 260.f) < -1e8f) { in_.jump = true; }
				stuck = Len2D(g.stride.vel) < 80.f ? stuck + 1.f / 60.f : 0.f;
				if (leap && stuck > 0.15f) { in_.jump = true; stuck = 0.f; }
			}
			Step(in_);
			if (talk && static_cast<int>(t * 60.f) % 30 == 0) { std::printf("   %5.1f %-7s %.1f %.1f %.1f  v %.0f %.0f aboard %d\n", t, GaitName(g.stride.gait), p.x / 100, p.y / 100, p.z / 100, Len2D(g.stride.vel), g.stride.vel.z, g.Aboard()); }
			if (d.hero.act == Act::Dead) { return false; }
		}
		return false;
	}
	/** From where she stands: the few steps to a hidden shrine, and the prayer that claims it. */
	bool Pray(const std::string& id)
	{
		const Thing* t = world.FindThing(id);
		if (!t) { return false; }
		Go(t->pos, 6.f, 110.f, false, false, 200.f); Wait(0.3f);
		if (!Press(Verb::Pray)) { return false; }
		Wait(0.5f);
		return g.prog.hidden.count(id) == 1;
	}
	bool Press(Verb v) { for (int i = 0; i < 30; ++i) { Pad p; p.interact = g.prompt.verb == v; const bool did = p.interact; Step(p); if (did) { return true; } } return false; }
};
const Placement* Item(const World& w, Piece p, const Vec3& near_, float within = 1500.f) { const Placement* best = nullptr; float d = within; for (const Placement& i : w.items) { if (i.piece == p && Dist2D(i.pos, near_) < d) { d = Dist2D(i.pos, near_); best = &i; } } return best; }

/** What the plan asks for: counts, distances, open arenas, and ground to walk on from shrine to shrine. */
void Places(const World& w)
{
	const struct { Region r; int hidden; Boss a, b; } want[3] = {{Region::ReedDelta, 10, Boss::LockWarden, Boss::BasketMaker}, {Region::OchreExpanse, 15, Boss::SandAuditor, Boss::CopperHerdsman}, {Region::BasaltMarch, 10, Boss::PillarBearer, Boss::CaveListener}};
	Nav nav{w};
	std::vector<Vec3> path;
	const auto Walk = [&](const char* what, const Vec3& a, const Vec3& b, float reach) { CHECKM(nav.Path(a, b, path, reach, 400000), "no ground route: %s. Stopped at (%.0f, %.0f, %.0f) m, %.0f m short", what, nav.best.x / 100, nav.best.y / 100, nav.best.z / 100, nav.bestDist / 100); };
	std::set<Piece> own[3];
	for (int k = 0; k < 3; ++k)
	{
		const Region r = want[k].r;
		std::map<ThingKind, int> n;
		const Thing* hub = nullptr;
		for (const Thing& t : w.things) { if (t.region != r) { continue; } ++n[t.kind]; if (t.kind == ThingKind::Shrine) { hub = &t; } if (t.kind == ThingKind::HiddenShrine) { CHECKM(!t.text.empty(), "%s has no hint", t.id.c_str()); for (const Thing& o : w.things) { if (&o != &t && o.kind == ThingKind::HiddenShrine) { CHECKM(Dist(o.pos, t.pos) > 6000.f, "%s and %s are neighbors", t.id.c_str(), o.id.c_str()); } } } }
		CHECKM(n[ThingKind::HiddenShrine] == want[k].hidden, "%s has %d hidden shrines", GetRegion(r).name, n[ThingKind::HiddenShrine]);
		CHECKM(n[ThingKind::Shrine] == 1 && n[ThingKind::RegionBell] == 1 && n[ThingKind::Lookout] == 2 && n[ThingKind::Discovery] >= 3 && n[ThingKind::TrialStone] >= 1 && n[ThingKind::Supply] >= 4 && n[ThingKind::Resident] >= 6 + 12, "%s: %d shrines, %d bells, %d lookouts, %d notes, %d trials, %d herbs, %d people", GetRegion(r).name, n[ThingKind::Shrine], n[ThingKind::RegionBell], n[ThingKind::Lookout], n[ThingKind::Discovery], n[ThingKind::TrialStone], n[ThingKind::Supply], n[ThingKind::Resident]);
		int fights = 0;
		for (const Encounter& e : w.encounters) { fights += e.region == r ? 1 : 0; for (const Encounter& o : w.encounters) { if (&o != &e && e.region == r) { CHECKM(Dist2D(e.pos, o.pos) > e.radius + o.radius + 3000.f, "%s and %s leave no quiet road between them", e.id.c_str(), o.id.c_str()); } } }
		CHECKM(fights >= 7, "%s has %d fights", GetRegion(r).name, fights);
		for (const Placement& i : w.items) { if (i.region == r && i.piece >= Piece::StiltHouse && i.piece <= Piece::Palm) { own[k].insert(i.piece); } }
		CHECKM(own[k].size() >= 6, "%s uses %zu pieces of the new kit", GetRegion(r).name, own[k].size());
		if (!hub) { CHECK(hub); continue; }
		for (const Boss b : {want[k].a, want[k].b})
		{
			const Arena& a = w.arenas[static_cast<int>(b)];
			int open = 0;
			for (int i = 0; i < 48; ++i)
			{
				const Vec3 q = a.pos + YawDir(30.f * static_cast<float>(i)) * (a.radius * 0.24f * static_cast<float>(i / 12 + 1));
				const float g = w.Ground(q + Vec3(0.f, 0.f, 90.f), 300.f);
				open += std::fabs(g - a.pos.z) < 45.f && w.Free({q.x, q.y, g + 14.f}, 34.f, 180.f) ? 1 : 0;
			}
			CHECKM(open >= 44, "%s's arena is only %d/48 clear", GetBoss(b).name, open);
			Walk(GetBoss(b).name, NearestRoad(w, a.gate), a.gate, 300.f); Walk(GetBoss(b).name, a.gate, a.pos, 400.f);
		}
		for (const Thing& t : w.things) { if (t.region == r && t.camp < 0 && (t.kind == ThingKind::RegionBell || t.kind == ThingKind::TrialStone || t.kind == ThingKind::Resident || t.kind == ThingKind::Discovery) && t.id != "trial-ochre-flags" && t.id != "note-ochre-flags" && t.id != "note-crossing") { Walk(t.id.c_str(), NearestRoad(w, t.pos), t.pos, std::max(t.reach, 200.f) + 60.f); } }
		for (const Encounter& e : w.encounters) { if (e.region == r && e.id != "crossing-watch" && e.id != "crossing-end") { Walk(e.id.c_str(), NearestRoad(w, e.pos), e.pos, 400.f); } }
	}
}

/** The Sculptor's gate holds until he is beaten, and stays open in a loaded game. */
void Gate()
{
	Hiker r;
	const Vec3 from = Crossing(2).pos, to = Crossing(4).pos, gate = Crossing(3).pos;
	const auto Pushes = [&]() { r.Set(from + Vec3(0.f, 0.f, 20.f), DirYaw(to - from)); return r.Go(to, 14.f, 260.f, true); };
	CHECKM(!r.g.prog.Has(Boss::GateSculptor) && !Pushes() && Dist2D(r.Pos(), from) < Dist2D(gate, from), "the gate holds: she stands at %.0f %.0f", r.Pos().x / 100, r.Pos().y / 100);
	r.g.prog.bosses |= 1u << static_cast<int>(Boss::GateSculptor);
	const std::string save = r.g.SaveText();
	Hiker other;
	std::string error;
	CHECKM(other.g.LoadGame(save, {}, error), "%s", error.c_str()); other.Wait(0.3f);
	other.Set(from + Vec3(0.f, 0.f, 20.f), DirYaw(to - from));
	CHECKM(other.Go(to, 14.f, 260.f, true), "once he is beaten the way is open: %.0f %.0f", other.Pos().x / 100, other.Pos().y / 100);
}
/** Beating him in play says so and opens it at once. */
void Beaten()
{
	Hiker r;
	r.said.clear();
	r.d.events.push_back({Ev::BossDown, r.Pos(), {}, static_cast<int>(Boss::GateSculptor), 0, 0.f, ""}); r.Wait(0.4f);
	bool told = false; for (const Note& n : r.said) { told = told || n.a.find("crossing") != std::string::npos; }
	CHECKM(told, "%s", "she is told that the crossing is open");
	CHECK(r.world.layers.test(static_cast<size_t>(Layer::CrossingOpen)) && !r.world.layers.test(static_cast<size_t>(Layer::CrossingShut)));
}
void Break()
{
	// Every gap in turn, from stub to stub. Then the whole of it at a dead run, which ends in the strait.
	Hiker r;
	r.g.prog.bosses |= 1u << static_cast<int>(Boss::GateSculptor);
	const Vec3 dir = Norm(Flat(Crossing(35).pos - Crossing(34).pos));
	r.Set(Crossing(34).pos + dir * 200.f + Vec3(0.f, 0.f, 10.f), DirYaw(dir));
	const Placement* car = Item(r.world, Piece::LiftCar, Crossing(34).pos + dir * 1550.f, 400.f);
	CHECKM(car != nullptr, "%s", "a cradle hangs in the first gap");
	if (!car) { return; }
	const Vec3 deck = car->pos;
	CHECKM(r.Go(deck, 9.f, 120.f, false), "down to the first cradle: %.1f %.1f %.1f", r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100);
	CHECKM(r.Go(Crossing(35).pos - dir * 500.f, 26.f, 200.f, false, false, 500.f), "along the rope to the next pier: %.1f %.1f %.1f", r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100);
	CHECKM(r.Go(Crossing(35).pos, 9.f, 200.f, true), "up to the pier: %.1f %.1f %.1f", r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100);
	CHECKM(r.Pray("hidden-59"), "the shrine on the pier: %.1f %.1f %.1f, prompt %s", r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100, r.g.prompt.text.c_str());
	// The one that runs.
	const Vec3 d2 = Norm(Flat(Crossing(36).pos - Crossing(35).pos));
	const Carrier* c = nullptr; for (const Carrier& q : r.world.carriers) { if (q.id == "cradle-crossing") { c = &q; } }
	CHECK(c != nullptr); if (!c) { return; }
	CHECKM(r.Go(c->path[0], 9.f, 90.f, false), "into the second cradle: %.1f %.1f %.1f", r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100);
	r.Wait(0.3f);
	CHECKM(r.g.Aboard() >= 0 && r.g.prompt.verb == Verb::Use, "aboard %d, prompt %s", r.g.Aboard(), r.g.prompt.text.c_str());
	const Vec3 before = r.Pos();
	r.Wait(3.f); CHECKM(Dist(before, r.Pos()) < 30.f, "%s", "it waits for the brake");
	CHECK(r.Press(Verb::Use)); r.Wait(12.f);
	CHECKM(Dist(before, r.Pos()) > 900.f && Dist2D(r.Pos(), c->path[1]) < 200.f, "it carries her %.1f m", Dist(before, r.Pos()) / 100);
	CHECKM(r.tags["lift"] >= 1, "%s", "the brake can be heard");
	CHECKM(r.Go(Crossing(36).pos, 12.f, 200.f, true), "off on the far side: %.1f %.1f %.1f", r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100);
	// Two that hang still, a jump apart.
	const Vec3 d3 = Norm(Flat(Crossing(37).pos - Crossing(36).pos));
	const Placement* one = Item(r.world, Piece::LiftCar, Crossing(36).pos + d3 * 1560.f, 400.f), * two = Item(r.world, Piece::LiftCar, Crossing(37).pos - d3 * 1700.f, 400.f);
	CHECK(one && two && one != two);
	if (one && two && one != two)
	{
		const Vec3 a = one->pos, b = two->pos;
		CHECKM(r.Go(a, 9.f, 120.f, false), "third gap, first cradle: %.1f %.1f %.1f", r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100);
		CHECKM(r.Go(b, 9.f, 140.f, true), "third gap, second cradle: %.1f %.1f %.1f", r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100);
		CHECKM(r.Go(Crossing(37).pos, 12.f, 200.f, true), "third gap, over: %.1f %.1f %.1f", r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100);
	}
	(void)d2;
	CHECKM(r.lost < 1.f, "the whole crossing costs %.0f health", r.lost);
	// The best leap there is, from the very edge at a sprint. What her feet touch first is the cradle or the sea, never the far stub.
	Hiker fool;
	fool.Set(Crossing(34).pos + dir * 200.f + Vec3(0.f, 0.f, 10.f), DirYaw(dir));
	bool left = false, over = false;
	for (float t = 0.f; t < 9.f; t += 1.f / 60.f)
	{
		const Vec3 at = fool.Pos();
		const bool floor = fool.g.stride.grounded;
		if (left && (floor || at.z < 0.f)) { over = floor && Dist2D(at, Crossing(35).pos) < 1500.f; break; }
		Pad p; p.move = dir; p.sprint = true; p.jump = p.jumpHeld = floor && Dist2D(at, Crossing(34).pos) > 1180.f;
		fool.Step(p); left = left || !fool.g.stride.grounded;
	}
	CHECKM(left, "%s", "she leapt");
	CHECKM(!over, "%s", "one jump does not cross a gap");
}

/** The rafts of the night market carry whoever minds the weirs from the quay to the sluice. */
void Lanterns()
{
	static bool won;
	const auto Ride = [](bool jumps, float& far, float& lost)
	{
		Hiker r;
		const Carrier* c = nullptr; for (const Carrier& q : r.world.carriers) { if (q.id == "lantern-line") { c = &q; } }
		CHECK(c != nullptr); if (!c) { return false; }
		std::vector<Vec3> weirs; for (const Placement& i : r.world.items) { if (i.piece == Piece::BeamPole && i.region == Region::ReedDelta && std::fabs(i.pos.z - World::WaterAt(i.pos.x, i.pos.y) - 94.f) < 20.f && World::WaterAt(i.pos.x, i.pos.y) > World::Height(i.pos.x, i.pos.y)) { weirs.push_back(i.pos); } }
		CHECKM(weirs.size() >= 6, "%zu weir beams", weirs.size());
		// The race over the same water is on from the first ride, and its clock runs while she waits for a light.
		if (jumps) { CHECKM(r.Touch("trial-delta-weirs", Verb::Trial) && r.g.trial.On(), "%s", "the lantern race begins"); }
		// She waits at the edge of the quay and steps down when a light is in front of her.
		r.Set(Vec3(191.f, 2899.8f, 1.2f) * kM, 180.f); r.Wait(0.4f);
		float t = 0.f;
		for (; t < 40.f && r.g.Aboard() < 0; t += 1.f / 60.f)
		{
			Pad p; int best = -1; float d = 260.f;
			for (size_t i = 0; i < r.g.cars.size(); ++i) { if (r.world.carriers[static_cast<size_t>(r.g.cars[i].carrier)].id != "lantern-line") { continue; } const Vec3 to = r.g.cars[i].pos + r.g.cars[i].vel * 0.5f; if (Dist2D(to, r.Pos()) < d) { d = Dist2D(to, r.Pos()); best = static_cast<int>(i); } }
			if (best >= 0) { p.move = Norm(Flat(r.g.cars[static_cast<size_t>(best)].pos + r.g.cars[static_cast<size_t>(best)].vel * 0.4f - r.Pos())); }
			r.Step(p);
			if (r.g.stride.gait == Gait::Swim) { break; }
		}
		CHECKM(r.g.Aboard() >= 0, "aboard after %.1f s at %.1f %.1f %.1f", t, r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100);
		const Vec3 begin = r.Pos();
		const Vec3 head(272.f * kM, 3196.f * kM, 0.f);
		far = 1e9f;
		for (float k = 0.f; k < 170.f; k += 1.f / 60.f)
		{
			Pad p;
			const int on = r.g.Aboard();
			if (on >= 0)
			{
				const Game::Car& car = r.g.cars[static_cast<size_t>(on)];
				const Vec3 way = Norm(Flat(car.vel), {1.f, 0.f, 0.f}), back = car.pos - way * 90.f - r.Pos();
				// She keeps to the stern, and jumps when a beam comes to the bow.
				p.move = Len2D(back) > 40.f ? Norm(Flat(back)) * 0.5f : Vec3();
				if (jumps) { for (const Vec3& b : weirs) { const float ahead = Dot(Flat(b - r.Pos()), way); if (ahead > 0.f && ahead < 150.f && Dist2D(b, r.Pos()) < 700.f) { p.jump = p.jumpHeld = true; } } }
			}
			else if (!r.g.stride.grounded && r.g.stride.gait == Gait::Air) { p.jumpHeld = true; int best = 0; float d = 1e9f; for (size_t i = 0; i < r.g.cars.size(); ++i) { if (Dist2D(r.g.cars[i].pos, r.Pos()) < d) { d = Dist2D(r.g.cars[i].pos, r.Pos()); best = static_cast<int>(i); } } const Vec3 v = r.g.cars[static_cast<size_t>(best)].vel; p.move = Norm(Flat(v)) * 0.6f; }
			r.Step(p);
			far = std::min(far, Dist2D(r.Pos(), head));
			if (talk && static_cast<int>(k * 60.f) % 120 == 0) { std::printf("   raft %5.1f %-6s %.1f %.1f %.1f aboard %d\n", k, GaitName(r.g.stride.gait), r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100, on); }
			won = won || r.g.prog.trials.count("trial-delta-weirs") == 1;
			if (far < 2600.f && (won || !r.g.trial.On())) { break; }
		}
		lost = r.lost;
		return far < 2600.f && Dist2D(begin, r.Pos()) > 20000.f;
	};
	float far = 0.f, lost = 0.f;
	won = false;
	CHECKM(Ride(true, far, lost), "the lights lead to the sluice: %.0f m short", far / 100);
	CHECKM(won, "%s", "and whoever rides them wins the race");
	const bool idle = Ride(false, far, lost);
	CHECKM(!idle, "%s", "whoever does not jump is left at a weir");
}

/** Jumps from one pillar of the Flag Walk to the next, with the wind that the flag shows or without any. */
void Flags()
{
	Hiker r;
	const World& w = r.world;
	std::vector<Vec3> tops;
	for (const Route& q : w.routes) { if (std::strcmp(q.id, "trial-ochre-flags") == 0) { tops = q.way; } }
	CHECKM(tops.size() == 6, "%zu marks", tops.size()); if (tops.size() != 6) { return; }
	const auto Pillar = [&tops](int i) { const size_t k = static_cast<size_t>(i / 2); if (i % 2 == 0) { return tops[k]; } if (i == 9) { return tops[5]; } Vec3 m = (tops[k] + tops[k + 1]) * 0.5f; m.x += k ? 0.f : 170.f; m.y = tops[k].y + 9.3f * kM; return m; };
	const auto Jump = [&](int i, bool wind, bool race = false) // from pillar i to the next; true when she stands on it. In the race nobody puts her there
	{
		const Vec3 a = Pillar(i), b = Pillar(i + 1), way = Norm(Flat(b - a));
		if (race) { r.Go(a - way * 190.f, 4.f, 40.f, false, false); }
		else { r.d.hero.act = Act::Free; r.d.Rest(); r.g.stride.Reset(a, DirYaw(way)); r.Set(a - way * 190.f + Vec3(0.f, 0.f, 60.f), DirYaw(way)); }
		// Wait for the hour: the right flag and the storm, or the middle of a calm.
		bool still = false;
		for (float t = 0.f; t < 60.f; t += 1.f / 60.f)
		{
			const float turn = std::fabs(Wrap180(r.g.WindYaw() - DirYaw(way))), blow = Len(r.g.wind);
			still = still || blow < 1.f;
			if (still && (wind ? turn < 8.f && blow > 1000.f : blow < 1.f && std::fmod(r.g.Clock(), 9.0) < 2.0)) { break; }
			still = still && blow <= 1000.f;
			r.Step();
		}
		bool left = false;
		for (float t = 0.f; t < 14.f; t += 1.f / 60.f)
		{
			Pad p; p.move = way; p.sprint = true; p.jumpHeld = true;
			const Vec3 at = r.Pos();
			if (r.g.stride.gait == Gait::Ground && !left && w.Ground(at + way * 70.f + Vec3(0.f, 0.f, 60.f), i ? 260.f : 100.f) < -1e8f) { p.jump = true; left = true; }
			if (r.g.stride.gait == Gait::Climb || r.g.stride.gait == Gait::Ledge) { p.move = -r.g.stride.wall; p.sprint = false; }
			r.Step(p);
			if (talk && static_cast<int>(t * 60.f) % 8 == 0) { std::printf("   %.2f %-6s %.0f cm to go, %.0f over, speed %.0f %.0f, wind %.0f\n", t, GaitName(r.g.stride.gait), Dist2D(r.Pos(), b), r.Pos().z - b.z, Len2D(r.g.stride.vel), r.g.stride.vel.z, Len(r.g.wind)); }
			if (left && Dist2D(r.Pos(), b) < 330.f && r.g.stride.grounded && r.Pos().z > b.z - 200.f)
			{
				// She lets go of the stick and has to be standing there still when the storm has blown out.
				for (float k = 0.f; k < 4.f; k += 1.f / 60.f) { r.Step(); if (talk && static_cast<int>(k * 60.f) % 10 == 0) { std::printf("   down %.2f %-6s %.0f cm off, %.0f over, speed %.0f %.0f, wind %.0f\n", k, GaitName(r.g.stride.gait), Dist2D(r.Pos(), b), r.Pos().z - b.z, Len2D(r.g.stride.vel), r.g.stride.vel.z, Len(r.g.wind)); } }
				return Dist2D(r.Pos(), b) < 420.f && r.Pos().z > b.z - 260.f;
			}
			if (r.Pos().z < b.z - 1500.f) { return false; }
		}
		return false;
	};
	int calm = 0, blown = 0;
	bool prayed = false;
	for (int i = 0; i < 9; ++i) { const bool with = Jump(i, true); if (i == 4 && with) { prayed = r.Pray("hidden-69"); } const bool without = Jump(i, false); blown += with ? 1 : 0; calm += without ? 1 : 0; if (talk) { const Vec3 d = Pillar(i + 1) - Pillar(i); std::printf("leap %d: %.1f m along %.0f, drop %.1f, wind %d, calm %d\n", i, Len2D(d) / 100, DirYaw(d), d.z / 100, with, without); } }
	CHECKM(prayed, "%s", "the shrine on the middle pillar can be reached and claimed");
	CHECKM(blown == 9, "%d of 9 leaps land when the flag streams the right way", blown);
	CHECKM(calm == 0, "%d of 9 leaps land without wind", calm);
	// All of it in one go, from the stone to the last flag, under the clock of the race.
	{
		r.d.hero.act = Act::Free; r.d.Rest();
		CHECKM(r.Touch("trial-ochre-flags", Verb::Trial) && r.g.trial.On(), "%s", "the race over the pillars begins");
		float used = 0.f; const float limit = r.g.trial.limit; int i = 0;
		for (; i < 9 && Jump(i, true, true); ++i) { if (r.g.trial.On()) { used = r.g.trial.t; } }
		r.Wait(0.2f);
		CHECKM(i == 9 && r.g.prog.trials.count("trial-ochre-flags") == 1, "she comes to leap %d in %.0f s of %.0f", i, used, limit);
		if (talk) { std::printf("the whole walk: %.0f of %.0f s\n", used, limit); }
	}
	// The flag tells the truth ahead of time: it turns while the air is still.
	r.Set(Pillar(1) + Vec3(0.f, 0.f, 60.f), 0.f);
	bool honest = true; int storms = 0; float shown = -1.f; bool blowing = false;
	for (float t = 0.f; t < 28.f; t += 1.f / 60.f)
	{
		r.Step();
		const bool now = Len(r.g.wind) > 100.f;
		if (!now) { shown = r.g.WindYaw(); }
		else { honest = honest && std::fabs(Wrap180(DirYaw(r.g.wind) - shown)) < 1.f; if (!blowing) { ++storms; } }
		blowing = now;
	}
	CHECKM(honest && storms >= 3, "%d storms, each shown before it came", storms);
	CHECKM(r.tags["gust"] >= 3, "%d gusts could be heard", r.tags["gust"]);
	r.Set(OnLand(-1130.f, 3490.f, 0.3f), 0.f); float low = 0.f; for (float t = 0.f; t < 20.f; t += 1.f / 60.f) { r.Step(); low = std::max(low, Len(r.g.wind)); }
	CHECKM(low < 1.f, "%s", "down in the bazaar nobody is blown about");
}

/** Down the quarry by its lifts. */
void Drop()
{
	Hiker r;
	const World& w = r.world;
	const Carrier* rim = nullptr, * pit = nullptr;
	for (const Carrier& c : w.carriers) { if (c.id == "lift-rim") { rim = &c; } if (c.id == "lift-pit") { pit = &c; } }
	CHECK(rim && pit); if (!rim || !pit) { return; }
	const auto At = [&r]() { static char b[64]; std::snprintf(b, sizeof(b), "%.1f %.1f %.1f %s", r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100, GaitName(r.g.stride.gait)); return b; };
	r.Set(rim->path[0] - Vec3(0.f, 700.f, -20.f), 90.f); r.Wait(0.3f);
	CHECKM(r.Go(rim->path[0], 8.f, 60.f, false, false) && r.g.Aboard() >= 0, "onto the rim lift: %s", At());
	r.Wait(0.2f);
	CHECKM(r.Press(Verb::Use), "the brake: %s", r.g.prompt.text.c_str());
	r.Wait(5.f); const float mid = r.Pos().z;
	// Whoever leaves the game halfway down finds herself on the ground she came from. A lift is no place to wake up.
	const std::string saved = r.g.SaveText();
	r.Wait(16.f);
	CHECKM(mid < rim->path[0].z - 500.f && mid > rim->path[1].z + 500.f && std::fabs(r.Pos().z - rim->path[1].z) < 40.f, "down %.0f m in one ride", (rim->path[0].z - r.Pos().z) / 100);
	// The other car came up meanwhile. That is what makes it a pair.
	int up = 0; for (const Game::Car& c : r.g.cars) { if (&w.carriers[static_cast<size_t>(c.carrier)] == rim && std::fabs(c.pos.z - rim->path[0].z) < 20.f) { ++up; } }
	CHECKM(up == 1, "%d cars wait above", up);
	const Vec3 lip = rim->path[1] + Vec3(0.f, 6900.f, 0.f);
	CHECKM(r.Go(lip, 20.f, 200.f, true), "over the ledge to the second shaft: %s", At());
	// Two stranded cars, a rope, a third, and the cradle that still runs.
	std::vector<Vec3> cars; for (const Placement& i : w.items) { if (i.piece == Piece::LiftCar && i.region == Region::BasaltMarch) { cars.push_back(i.pos); } }
	CHECKM(cars.size() == 3, "%zu stranded cars", cars.size()); if (cars.size() != 3) { return; }
	CHECKM(r.Go(cars[0], 8.f, 130.f, false, false), "first car: %s", At());
	CHECKM(r.Go(cars[1], 10.f, 150.f, true), "second car: %s", At());
	r.Go(cars[1] + Vec3(0.f, 60.f, 0.f), 3.f, 40.f, false, false);
	CHECKM(r.Go(cars[2], 26.f, 170.f, false, false), "over the rope to the third: %s", At());
	const bool in = r.Go(pit->path[0], 8.f, 120.f, false); r.Wait(0.4f);
	CHECKM(in && r.g.Aboard() >= 0, "into the cradle: %s", At()); CHECK(r.Press(Verb::Use)); r.Wait(18.f);
	CHECKM(std::fabs(r.Pos().z - pit->path[1].z) < 40.f, "on the floor of the pit: %s", At());
	CHECKM(r.Go(pit->path[1] + Vec3(0.f, 1500.f, 0.f), 8.f, 200.f, true), "and out: %s", At());
	CHECKM(r.lost < 1.f, "the whole way down costs %.0f health", r.lost);
	{
		Rig back; std::string error; CHECKM(back.g.LoadGame(saved, {}, error), "%s", error.c_str()); back.Run(1.f);
		CHECKM(Dist(back.g.stride.pos, rim->path[0]) < 1500.f && back.g.stride.grounded, "saved on the lift, awake at %.0f %.0f %.0f", back.g.stride.pos.x / 100, back.g.stride.pos.y / 100, back.g.stride.pos.z / 100);
		// A save from before that was so: no ground under it, so the shrine it is.
		back.g.prog.rest = "shrine-basalt"; back.g.prog.safe = Mix(rim->path[0], rim->path[1], 0.5f);
		CHECK(back.g.LoadGame(back.g.SaveText(), {}, error)); back.Run(1.f);
		CHECKM(Dist2D(back.g.stride.pos, w.FindThing("shrine-basalt")->pos) < 600.f && back.g.stride.grounded, "a place in the air, awake at %.0f %.0f %.0f", back.g.stride.pos.x / 100, back.g.stride.pos.y / 100, back.g.stride.pos.z / 100);
	}
	// The lifts are there for a reason: over the edge beside them it is a plain fall, with nothing to hold on to.
	Hiker fool; fool.Set(lip + Vec3(-960.f, -900.f, 20.f), 90.f); float still = 0.f;
	for (float t = 0.f; t < 8.f && fool.lost < 1.f && fool.d.hero.act != Act::Dead; t += 1.f / 60.f)
	{
		Pad p; const bool ground = fool.g.stride.grounded;
		still = ground && Len2D(fool.g.stride.vel) < 80.f ? still + 1.f / 60.f : 0.f;
		p.move = fool.Pos().z > lip.z - 1200.f ? Vec3(0.f, 1.f, 0.f) : Vec3(1.f, 0.f, 0.f); p.sprint = true; p.jump = still > 0.15f;
		fool.Step(p);
	}
	CHECKM(fool.lost > 40.f || fool.d.hero.act == Act::Dead, "jumping instead costs %.0f: %.1f %.1f %.1f", fool.lost, fool.Pos().x / 100, fool.Pos().y / 100, fool.Pos().z / 100);
}

/** The fights of the road: all of them turn out on dry ground, stay near their post, and leave open country between them. */
void Fights()
{
	Hiker r;
	Game& g = r.g;
	int met = 0;
	std::vector<Vec3> posts;
	for (size_t i = 0; i < r.world.encounters.size(); ++i)
	{
		const Encounter& e = r.world.encounters[i];
		if (e.region < Region::ReedDelta || e.region > Region::BasaltMarch) { continue; }
		++met;
		for (const Vec3& p : posts) { CHECKM(Dist2D(p, e.pos) > 9000.f, "%s is %.0f m from the next fight", e.id.c_str(), Dist2D(p, e.pos) / 100.f); }
		posts.push_back(e.pos);
		r.d.ClearFoes(-1);
		// She comes along the road, or stands where the ground allows it, 45 m off.
		Vec3 at; bool ok = false;
		for (int k = 0; k < 24 && !ok; ++k) { const Vec3 q = e.pos + YawDir(15.f * static_cast<float>(k)) * 4500.f; at = OnLand(q.x / kM, q.y / kM, 0.1f); ok = World::WaterAt(q.x, q.y) < at.z && std::fabs(at.z - e.pos.z) < 2500.f; }
		if (e.pos.z > World::Height(e.pos.x, e.pos.y) + 300.f) { ok = false; for (int k = 0; k < kCrossing && !ok; ++k) { at = Crossing(k).pos + Vec3(0.f, 0.f, 10.f); ok = Dist2D(at, e.pos) > 3000.f && Dist2D(at, e.pos) < 7000.f; } } // up on the aqueduct she can only come along the deck
		CHECKM(ok, "nobody can come near %s", e.id.c_str()); if (!ok) { continue; }
		r.Teleport(at, DirYaw(e.pos - at)); r.Run(0.2f);
		size_t out = 0;
		for (const Fighter& f : g.duel.foes)
		{
			if (f.encounter != static_cast<int>(i)) { continue; }
			++out;
			CHECKM(Dist2D(f.pos, e.pos) < 900.f && f.pos.z > World::WaterAt(f.pos.x, f.pos.y) - 30.f, "%s: a foe stands at %.0f %.0f %.1f", e.id.c_str(), f.pos.x / 100, f.pos.y / 100, f.pos.z / 100);
		}
		// Those who belong to an errand or a bounty only stand there while it is on. test_east and test_sources meet them.
		const size_t due = e.quest.empty() && !g.quests.Held(e.id) ? e.foes.size() : 0;
		CHECKM(out == due, "%s sends %zu of %zu", e.id.c_str(), out, due);
		if (talk) { std::printf("  %-18s %zu foes at %.0f %.0f\n", e.id.c_str(), out, e.pos.x / 100, e.pos.y / 100); }
	}
	CHECKM(met >= 18, "%d fights on the roads", met);
}

/** Every stone, shrine, lookout, note and bell is used by the controls, and a save brings all of it back. */
void Used()
{
	Hiker r;
	Game& g = r.g;
	const auto Mine = [](const Thing& t) { return t.region >= Region::ReedDelta && t.region <= Region::BasaltMarch && t.camp < 0; };
	// Two races along the ways of their regions. The time is short, but the raft makes it.
	for (const char* id : {"trial-delta-weirs", "trial-ochre-flags"})
	{
		const Route* way = nullptr; for (const Route& q : r.world.routes) { if (std::strcmp(q.id, id) == 0) { way = &q; } }
		CHECKM(way != nullptr, "%s", id); if (!way) { continue; }
		CHECKM(r.Touch(id, Verb::Trial) && g.trial.On(), "%s does not begin", id);
		CHECKM(g.trial.race && g.trial.course.size() == way->way.size() - 1, "%s has %zu flags", id, g.trial.course.size());
		float ride = 0.f; for (size_t i = 0; i + 1 < way->way.size(); ++i) { ride += Dist2D(way->way[i], way->way[i + 1]) / 330.f; }
		CHECKM(std::strcmp(id, "trial-delta-weirs") != 0 || g.trial.limit > ride + 15.f, "%.0f s for a ride of %.0f s", g.trial.limit, ride);
		for (size_t i = 1; i < way->way.size() && g.trial.On(); ++i) { CHECKM(g.trial.mark >= i - 1, "%s stops at flag %zu of %zu", id, g.trial.mark, i); r.Teleport(way->way[i] + Vec3(0.f, 0.f, 10.f)); r.Run(0.05f); }
		CHECKM(!g.trial.On() && g.prog.trials.count(id) == 1, "%s is won", id);
	}
	// Three rings where the watch comes in waves.
	for (const char* id : {"trial-delta", "trial-ochre", "trial-basalt"})
	{
		const Thing* t = r.world.FindThing(id);
		CHECKM(t && r.Touch(id, Verb::Trial) && g.trial.On(), "%s does not begin", id); if (!t) { continue; }
		int waves = 0; size_t most = 0;
		for (int i = 0; i < 60 * 40 && g.trial.On(); ++i)
		{
			size_t alive = 0; for (const Fighter& f : g.duel.foes) { alive += f.Alive() && f.kind != Foe::Dummy ? 1u : 0u; }
			if (alive > 0) { most = std::max(most, alive); waves = std::max(waves, g.trial.wave); for (const Fighter& f : g.duel.foes) { if (f.kind != Foe::Dummy) { CHECKM(Dist2D(f.pos, t->pos) < 1500.f, "%s sends a foe %.0f m away", id, Dist2D(f.pos, t->pos) / 100.f); } } g.duel.ClearFoes(-1); }
			r.Tick();
		}
		CHECKM(waves == 3 && most == 3 && g.prog.trials.count(id) == 1, "%s: %d waves of %zu", id, waves, most);
	}
	int prayed = 0, seen = 0, notes = 0, rung = 0, rested = 0;
	for (const Thing& t : r.world.things)
	{
		if (!Mine(t)) { continue; }
		r.d.ClearFoes(-1);
		const char* id = t.id.c_str();
		if (t.kind == ThingKind::HiddenShrine) { const int before = g.prog.Points(); CHECKM(r.Touch(t.id, Verb::Pray) && g.prog.hidden.count(t.id) && g.prog.Points() > before, "%s gives nothing", id); ++prayed; }
		if (t.kind == ThingKind::Lookout) { CHECKM(r.Touch(t.id, Verb::Survey) && g.prog.lookouts.count(t.id) && g.MapSeen(t.pos + Vec3(20000.f, 0.f, 0.f)), "%s shows nothing", id); ++seen; }
		if (t.kind == ThingKind::Discovery) { CHECKM(r.Touch(t.id, Verb::Read), "%s cannot be read", id); ++notes; }
		if (t.kind == ThingKind::Shrine) { CHECKM(r.Touch(t.id, Verb::Rest), "nobody rests at %s", id); ++rested; }
		if (t.kind == ThingKind::RegionBell)
		{
			CHECKM(r.Touch(t.id, Verb::Asleep) && !g.prog.Rung(t.region), "%s rings too early", id);
			g.prog.AwardBoss(GetRegion(t.region).bosses[0]); r.Run(0.2f);
			CHECKM(r.Touch(t.id, Verb::Ring) && g.prog.Rung(t.region), "%s does not ring", id); ++rung;
		}
	}
	CHECKM(prayed == 35 && seen == 6 && notes >= 12 && rung == 3 && rested == 3, "%d shrines, %d lookouts, %d notes, %d bells, %d fires", prayed, seen, notes, rung, rested);
	r.d.ClearFoes(-1); CHECK(r.Touch("shrine-basalt", Verb::Rest)); r.Run(0.5f);
	std::string error; CHECKM(g.LoadGame(g.SaveText(), "", error), "%s", error.c_str());     // pays the finds these three guardians owe, once
	const std::string text = g.SaveText();
	CHECKM(g.LoadGame(text, "", error) && g.SaveText() == text, "%s", error.c_str()); r.Run(0.3f);
	CHECK(static_cast<int>(g.prog.hidden.size()) == prayed && static_cast<int>(g.prog.lookouts.size()) == seen && g.prog.Rung(Region::BasaltMarch) && g.prog.trials.size() == 5);
	CHECKM(World::RegionAt(g.stride.pos) == Region::BasaltMarch, "loaded at %.0f %.0f", g.stride.pos.x / 100, g.stride.pos.y / 100);
	for (const char* id : {"shrine-delta", "shrine-ochre", "shrine-basalt"})
	{
		CHECKM(g.Travel(id), "cannot travel to %s", id); r.Tick(); r.Run(0.5f);
		CHECKM(g.stride.grounded && Dist2D(g.stride.pos, r.world.FindThing(id)->pos) < 700.f, "%s drops her at %.0f %.0f", id, g.stride.pos.x / 100, g.stride.pos.y / 100);
	}
}

/** Every hidden shrine is reached on her own feet and hands: walked to, or climbed, jumped or swum to from ground that can be walked to. */
void Shrines(int shard, int shards)
{
	// The ones with a way of their own: from ground that can be walked to, over each point in turn. The last step is a jump, or a walk off the edge. In metres; -999 is the ground.
	const struct { const char* id; bool leap; std::vector<Vec3> way; } ways[] = {
		{"hidden-71", true, {{-807.3f, 2808.f, -999.f}, {-798.8f, 2811.1f, 47.2f}, {-793.1f, 2816.3f, 59.2f}, {-786.4f, 2822.5f, 62.7f}}},
		{"hidden-72", true, {{-1127.6f, 3419.9f, -999.f}, {-1137.9f, 3423.7f, 54.6f}, {-1146.3f, 3427.1f, 67.8f}, {-1156.4f, 3431.1f, 71.6f}}},
		{"hidden-83", true, {{-1321.f, 3462.f, -999.f}, {-1326.4f, 3466.6f, 37.8f}, {-1330.f, 3470.f, 41.f}, {-1335.6f, 3474.f, 44.2f}}},
		{"hidden-85", false, {{-1006.f, 4425.f, -999.f}, {-1010.f, 4430.6f, 119.6f}, {-1010.f, 4435.f, 121.6f}, {-1010.f, 4449.f, 126.5f}}}};
	Hiker r;
	const World& w = r.world;
	Nav nav{w};
	std::vector<Vec3> path;
	int job = 0, walked = 0, climbed = 0;
	for (const Thing& t : w.things)
	{
		if (t.kind != ThingKind::HiddenShrine || (t.region != Region::ReedDelta && t.region != Region::OchreExpanse && t.region != Region::BasaltMarch)) { continue; }
		if (job++ % shards != shard) { continue; }
		if (nav.Path(NearestRoad(w, t.pos), t.pos, path, 210.f, 150000)) { ++walked; if (talk) { std::printf("%s walked\n", t.id.c_str()); } continue; }
		if (t.id == "hidden-59" || t.id == "hidden-69") { continue; } // over the broken crossing and along the Flag Walk: Break and Flags pray there
		const std::vector<Vec3>* own = nullptr; bool leap = true;
		for (const auto& q : ways) { if (t.id == q.id) { own = &q.way; leap = q.leap; } }
		if (own)
		{
			const Vec3 from = OnLand((*own)[0].x, (*own)[0].y, 0.1f);
			CHECKM(nav.Path(NearestRoad(w, from), from, path, 200.f, 150000), "%s begins where nobody can walk", t.id.c_str());
			r.d.hero.act = Act::Free; r.d.Rest(); r.was = r.d.hero.hp; r.lost = 0.f;
			r.Set(from, DirYaw((*own)[1] * kM - from));
			bool on = true;
			for (size_t k = 1; k < own->size() && on; ++k) { on = r.Go((*own)[k] * kM, 45.f, 150.f, true, leap || k + 1 < own->size(), 130.f); if (!on) { CHECKM(on, "%s: point %zu of its way is missed at %.1f %.1f %.1f", t.id.c_str(), k, r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100); } }
			if (on) { on = r.Go(t.pos, 20.f, 210.f, leap, leap, 200.f) && r.Pray(t.id); CHECKM(on, "%s: nobody prays there, she stands at %.1f %.1f %.1f", t.id.c_str(), r.Pos().x / 100, r.Pos().y / 100, r.Pos().z / 100); }
			climbed += on ? 1 : 0;
			CHECKM(r.lost < 30.f, "%s costs %.0f health", t.id.c_str(), r.lost);
			if (talk) { std::printf("%s %s by its own way, %.0f health\n", t.id.c_str(), on ? "reached" : "NOT REACHED", r.lost); }
			continue;
		}
		// From the places round about that a walk reaches, she goes straight for it.
		bool there = false; int tries = 0; Vec3 last;
		Vec3 base = nav.best;
		for (int k = -1; k < 36 && !there; ++k)
		{
			Vec3 from = base;
			if (k >= 0)
			{
				const float far = k < 12 ? 900.f : k < 24 ? 1700.f : 2800.f;
				const Vec3 q = t.pos + YawDir(30.f * static_cast<float>(k)) * far;
				from = OnLand(q.x / kM, q.y / kM, 0.1f);
				const float water = World::WaterAt(q.x, q.y);
				if (from.z < water) { from.z = water; }
				else if (!nav.Path(NearestRoad(w, from), from, path, 200.f, 90000)) { continue; }
			}
			else if (Dist2D(base, t.pos) > 6000.f) { continue; }
			++tries;
			r.d.hero.act = Act::Free; r.d.Rest(); r.was = r.d.hero.hp;
			r.Set(from + Vec3(0.f, 0.f, 10.f), DirYaw(t.pos - from));
			there = r.Go(t.pos, 50.f, 230.f, true, true, 200.f) && r.Pray(t.id);
			last = r.Pos();
		}
		climbed += there ? 1 : 0;
		if (talk) { std::printf("%s %s after %d tries\n", t.id.c_str(), there ? "reached" : "NOT REACHED", tries); }
		CHECKM(there, "%s (%s) at %.0f %.0f %.0f was not reached in %d tries, the last ended at %.0f %.0f %.0f", t.id.c_str(), t.text.c_str(), t.pos.x / 100, t.pos.y / 100, t.pos.z / 100, tries, last.x / 100, last.y / 100, last.z / 100);
	}
	std::printf("%d walked to, %d climbed, jumped or swum to\n", walked, climbed);
}

void Music()
{
	std::set<int> walk, fight, air;
	for (int r = 0; r < kRegions; ++r) { walk.insert(ScoreFor(static_cast<Region>(r), false, false, false, 0.f).music); fight.insert(ScoreFor(static_cast<Region>(r), false, false, true, 0.f).music); air.insert(ScoreFor(static_cast<Region>(r), false, false, false, 0.f).ambience); }
	CHECKM(walk.size() == kRegions && fight.size() == kRegions && air.size() == kRegions, "%zu walks, %zu fights, %zu airs", walk.size(), fight.size(), air.size());
	const auto Floor = [](Region r) { std::set<int> s; for (int i = 0; i < 200; ++i) { s.insert(Footfall(r, 0u, 500.f, false).sound); } return s; };
	for (int k = kShoreRegions; k < kRegions; ++k) { const Region r = static_cast<Region>(k); const std::set<int> s = Floor(r), home = Floor(Region::Crownreach); CHECKM(s.size() == 12 && *s.begin() >= 0, "%s has twelve steps", GetRegion(r).name); for (const int i : s) { CHECK(!home.count(i)); } }
}
} // namespace

int main(int argc, char** argv)
{
	const char* only = argc > 1 ? argv[1] : nullptr;
	talk = argc > 2;
	const auto Is = [&](const char* n) { return !only || std::strcmp(only, n) == 0; };
	if (Is("places")) { World w; w.Build(); w.BuildSolids(); Places(w); }
	if (Is("gate")) { Gate(); Beaten(); }
	if (Is("break")) { Break(); }
	if (Is("lanterns")) { Lanterns(); }
	if (Is("flags")) { Flags(); }
	if (Is("drop")) { Drop(); }
	if (Is("music")) { Music(); }
	if (Is("used")) { Used(); Fights(); }
	for (int i = 0; i < 4; ++i) { const char part[] = {'s', 'h', 'r', 'i', 'n', 'e', 's', static_cast<char>('0' + i), 0}; if (Is(part)) { Shrines(i, 4); } }
	return Done("west");
}
