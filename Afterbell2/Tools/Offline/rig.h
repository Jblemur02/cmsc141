#pragma once
// The whole game on the offline capsule mover, plus a bot that plays it through the same Pad the player uses.
#include "ab/Game.h"
#include "check.h"
#include "host.h"
#include "nav.h"
#include "sim.h"

struct Rig
{
	ab::World world;
	ab::Game g;
	ab::Duel& d = g.duel;
	ab::HeroInput in;                // written by the bot, translated to a Pad
	bool wantJump = false;
	Walker walk;
	Bot bot;
	std::vector<ab::Note> said;
	float time = 0.f;
	int saves = 0;
	std::string slot, backup;

	/** `extra` adds to the world before anything solid is built from it. */
	explicit Rig(void (*extra)(ab::World&) = nullptr)
	{
		world.Build();
		if (extra) { extra(world); }
		world.BuildSolids();
		std::string err;
		if (!g.Setup(&world, &world, ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), err)) { std::puts(err.c_str()); std::exit(2); }
		walk.world = &world;
		in.lock = -1;
		bot.legs = true;
	}
	void Jump() { wantJump = true; }
	void Tick(ab::Pad p = {}, float dt = 1.f / 60.f)
	{
		using namespace ab;
		dt *= g.TimeScale();
		g.Tick(dt, p);
		if (!g.placed)
		{
			walk.s = g.stride;
			walk.Move(dt * g.duel.MotionScale(), g.HeroExtra());
			g.stride.pos = walk.s.pos; g.stride.vel = walk.s.vel; g.stride.grounded = walk.s.grounded; g.stride.floorNormal = walk.s.floorNormal; g.stride.floorTags = walk.s.floorTags;
		}
		if (g.travelling) { g.Arrive(); }
		for (Note& n : g.notes) { said.push_back(std::move(n)); }
		g.notes.clear();
		if (g.wantSave) { g.wantSave = false; ++saves; backup = slot; slot = g.SaveText(); }
		time += dt;
	}
	void Run(float s) { for (float t = 0.f; t < s; t += 1.f / 60.f) { Tick(); } }
	/** The horse, where a guardian lets her in: whistled for before the herd is called, ridden round it, left beside him. */
	void Rein(ab::Pad& p)
	{
		using namespace ab;
		if (!d.boss.Active() || !RidesInto(d.boss.id) || !bot.rides || d.hero.warping || d.hero.act == Act::Dead) { return; }
		const Fighter* f = d.Find(d.boss.fighter);
		const ReedFight& e = d.reed;
		const bool up = g.stride.Riding(), call = f && !f->Open() && (e.stage == 1 || (e.stage == 0 && e.wait < 3.f));
		if (!up && !call) { return; }
		if (!up)
		{
			// Called early, and mounted only when his own blade is down.
			if (!g.steed.Out()) { p.mount = true; }
			else if (e.stage != 1) { return; }
			else if (g.steed.Near(g.stride.pos)) { p = Pad(); p.mount = true; }
			else if (g.steed.state == Ride::Waiting) { p = Pad(); p.move = Norm(Flat(g.steed.pos - g.stride.pos)); p.sprint = true; }
			return;
		}
		// Round the rim until they come and have gone by, then across to him, and down before the horse has run past him.
		bool coming = call;
		for (const ReedFight::Column& c : e.columns) { coming = coming || (e.stage == 2 && Dist2D(c.pos, g.stride.pos) < 1700.f && Dot(YawDir(c.yaw), Norm(Flat(g.stride.pos - c.pos))) > 0.1f); }
		if (coming && !f->Open())
		{
			const Vec3 o = Norm(Flat(g.stride.pos - d.boss.centre), {1.f, 0.f, 0.f}), along(-o.y, o.x, 0.f);
			p = Pad(); p.sprint = e.stage == 2; p.move = Norm(along * (Dot(along, g.stride.vel) < 0.f ? -1.f : 1.f) + o * ((d.boss.radius * 0.8f - Dist2D(g.stride.pos, d.boss.centre)) / 400.f));
			return;
		}
		const float far_ = Dist2D(g.stride.pos, f->pos);
		p = Pad();
		if (e.stage != 2 || far_ < 760.f) { p.mount = true; }
		else { p.move = Norm(Flat(f->pos - g.stride.pos)); p.sprint = far_ > 1300.f; }
	}
	/** A level circle that exists, lent to one guardian until somebody has built his own. A new game begins beside it. */
	void Lend(ab::Boss who)
	{
		using namespace ab;
		const Arena level = world.arenas[static_cast<int>(Boss::AntlerKing)];
		for (Arena& a : world.arenas) { a.gate = a.pos; }
		Arena& a = world.arenas[static_cast<int>(who)]; a = level; a.boss = who;
		g.NewGame(); g.SkipIntro(); g.view = {};
	}
	/** One frame of fighting. */
	void Fight(float dt = 1.f / 60.f)
	{
		using namespace ab;
		in.light = in.heavy = in.guard = in.dodge = in.roll = in.echo = in.awaken = in.swap = in.sheathe = in.heal = false;
		in.art = -1; in.airborne = !g.stride.grounded; in.sprinting = false;
		wantJump = false;
		bot.Think(*this, dt);
		Pad p;
		p.move = in.move; p.sprint = in.sprinting; p.light = in.light; p.heavy = in.heavy; p.guard = in.guardHeld; p.dodge = in.dodge; p.roll = in.roll; p.echo = in.echo; p.awaken = in.awaken; p.heal = in.heal;
		p.jump = wantJump; p.jumpHeld = wantJump || (d.boss.Active() && g.stride.vel.z > 0.f);    // held for the whole height of it
		Rein(p);
		g.lock.id = in.lock;
		Tick(p, dt);
	}
	void Teleport(const ab::Vec3& at, float yaw = 0.f) { g.travelTo = at; g.travelYaw = yaw; g.travelling = true; g.Arrive(); }
	bool Foes() const { for (const ab::Fighter& f : g.duel.foes) { if (f.Alive() && f.kind != ab::Foe::Dummy && (f.aware || f.IsBoss())) { return true; } } return false; }
	/** Over the edge of a stair and hanging from it: up again, as a player would. */
	void Hoist() { for (int k = 0; k < 90 && (g.stride.gait == ab::Gait::Ledge || g.stride.Scripted()); ++k) { ab::Pad p; p.move = -g.stride.wall; Tick(p); } }
	/** Walks a planned path. Fights whatever wakes up on the way. */
	bool Walk(const ab::Vec3& goal, float seconds, float reach = 170.f, float cell = 100.f)
	{
		using namespace ab;
		Hoist();
		Nav nav{world};
		nav.cell = cell;
		std::vector<Vec3> path;
		if (!nav.Path(g.stride.pos, goal, path, reach, 250000)) { return false; }
		const float end = time + seconds;
		size_t i = 0;
		Vec3 mark = g.stride.pos;
		float next = time + 1.5f;
		while (time < end)
		{
			if (g.phase == Phase::Dead) { return false; }
			if (Foes()) { Fight(); if (!Foes() && !nav.Path(g.stride.pos, goal, path, reach, 250000)) { return false; } if (!Foes()) { i = 0; } continue; }
			// Fallen off a stair and running into a wall: step aside and look for a new way, as a player would.
			if (time > next)
			{
				if (Dist(g.stride.pos, mark) < 60.f)
				{
					Hoist();
					const Vec3 into = Norm(Flat((i < path.size() ? path[i] : goal) - g.stride.pos));
					bool found = false;
					for (const Vec3& away : {Vec3(-into.y, into.x, 0.f), Vec3(into.y, -into.x, 0.f), into * -1.f})
					{
						Pad step;
						step.move = away; step.sprint = true;
						for (int k = 0; k < 40; ++k) { Tick(step); }
						if (nav.Path(g.stride.pos, goal, path, reach, 250000)) { found = true; break; }
					}
					if (!found) { return false; }
					i = 0;
				}
				mark = g.stride.pos; next = time + 1.5f;
			}
			while (i < path.size() && Dist2D(path[i], g.stride.pos) < 120.f) { ++i; }
			if (i >= path.size()) { return true; }
			Pad p;
			p.move = Norm(Flat(path[i] - g.stride.pos)); p.sprint = true;
			Tick(p);
		}
		return false;
	}
	/** Runs a road between two of its points, the way a player would. */
	bool Road(size_t index, const ab::Vec3& to, float seconds)
	{
		using namespace ab;
		const std::vector<Vec3>& line = world.roads[index];
		const auto Nearest = [&line](const Vec3& p) { size_t b = 0; for (size_t i = 0; i < line.size(); ++i) { if (Dist2D(line[i], p) < Dist2D(line[b], p)) { b = i; } } return b; };
		size_t i = Nearest(g.stride.pos);
		if (!Walk(OnLand(line[i].x / kM, line[i].y / kM), 20.f, 220.f)) { return false; }
		const size_t last = Nearest(to);
		const float end = time + seconds;
		while (time < end)
		{
			if (Foes()) { Fight(); continue; }
			if (Dist2D(g.stride.pos, line[i]) < 260.f) { if (i == last) { return Walk(to, end - time, 150.f); } i = i < last ? i + 1 : i - 1; }
			Pad p;
			p.move = Norm(Flat(line[i] - g.stride.pos)); p.sprint = true;
			Tick(p);
		}
		return false;
	}
	bool Press(ab::Verb v)
	{
		for (int i = 0; i < 30 && g.prompt.verb != v; ++i) { Tick(); }
		if (g.prompt.verb != v) { return false; }
		ab::Pad p; p.interact = true;
		Tick(p);
		return true;
	}
	/** Stands next to a thing and interacts with it. Deals with anyone who objects first. */
	bool Touch(const std::string& id, ab::Verb v, bool walkThere = false)
	{
		using namespace ab;
		const int i = world.ThingIndex(id);
		if (i < 0) { return false; }
		for (int k = 0; k < 3; ++k)
		{
			const Vec3 at = g.ThingPos(static_cast<size_t>(i));
			if (walkThere) { if (!Walk(at, 240.f, 150.f)) { return false; } }
			else
			{
				Vec3 spot = at;
				for (int n = 0; n < 16; ++n) { const Vec3 q = at + YawDir(22.5f * static_cast<float>(n)) * 130.f; const float z = world.Ground(q + Vec3(0.f, 0.f, 110.f), 260.f); if (z > -1e8f && world.Free({q.x, q.y, z + 14.f}, 32.f, 164.f)) { spot = {q.x, q.y, z}; break; } }
				Teleport(spot);
			}
			for (int n = 0; n < 20; ++n) { Tick(); }
			// Something else may stand between him and it, or lie beside it. Then he goes round, as anybody would, and close up to it.
			for (int n = 0; n < 12 && !walkThere && !g.duel.InFight() && (g.prompt.verb != v || g.prompt.thing != i) && g.prompt.verb != Verb::None; ++n)
			{
				const Vec3 q = at + YawDir(60.f * static_cast<float>(n) + 40.f) * (n < 6 ? 130.f : 45.f); const float z = world.Ground(q + Vec3(0.f, 0.f, 110.f), 260.f);
				if (z > -1e8f && world.Free({q.x, q.y, z + 14.f}, 32.f, 164.f)) { Teleport({q.x, q.y, z}); for (int m = 0; m < 6; ++m) { Tick(); } }
			}
			if (Press(v)) { return true; }
			// Somebody with a sling on a roof is out of this bot's reach for good. The visit is not about him.
			if (!Clear(120.f)) { g.duel.ClearFoes(ab::Duel::kEveryone); }
			for (int n = 0; n < 400 && g.duel.InFight(); ++n) { Tick(); }
		}
		return false;
	}
	/** Fights until the area is calm. Returns false on death or time-out. */
	bool Clear(float seconds)
	{
		const float end = time + seconds;
		float left = 0.f, since = time;
		int turn = 0;
		while (time < end)
		{
			if (g.phase == ab::Phase::Dead) { return false; }
			bool any = false;
			float hp = g.duel.hero.hp;
			for (const ab::Fighter& f : g.duel.foes) { const bool one = f.Alive() && f.kind != ab::Foe::Dummy && Dist(f.pos, g.stride.pos) < 6000.f; any = any || one; hp += one ? f.hp : 0.f; }
			if (!any) { return true; }
			if (hp != left) { left = hp; since = time; }
			// Nobody can hit anybody, because one side stands on a roof or a bridge. A player would walk out from under it.
			if (time - since > 12.f)
			{
				ab::Pad away;
				away.move = ab::YawDir(75.f + 110.f * static_cast<float>(turn++)); away.sprint = true;
				for (int k = 0; k < 150; ++k) { Tick(away); }
				since = time;
				continue;
			}
			Fight();
		}
		return false;
	}
	/** Walks into an arena and beats its guardian, resting and retrying like a person would. */
	bool Beat(ab::Boss b, int tries, bool again = false)
	{
		using namespace ab;
		for (int k = 0; k < tries; ++k)
		{
			if (again) { for (int i = 0; i < 600 && !g.SafeGround(); ++i) { Tick(); } if (!g.Rematch(b)) { return false; } g.Arrive(); }
			else { Teleport(world.arenas[static_cast<int>(b)].gate); }
			for (int i = 0; i < 1800 && !g.duel.boss.Active(); ++i) { Pad p; p.move = Norm(Flat(world.arenas[static_cast<int>(b)].pos - g.stride.pos)); Tick(p); }
			if (!g.duel.boss.Active()) { return false; }
			const float end = time + 400.f;
			while (time < end && g.phase == Phase::Play && g.duel.boss.Active()) { Fight(); }
			if (g.phase == Phase::Play && !g.duel.boss.Active()) { return true; }
			Run(4.f);
		}
		return false;
	}
	int Said(ab::NoteKind k, const std::string& part) const { int n = 0; for (const ab::Note& s : said) { n += s.kind == k && (s.a.find(part) != std::string::npos || s.b.find(part) != std::string::npos) ? 1 : 0; } return n; }
};
