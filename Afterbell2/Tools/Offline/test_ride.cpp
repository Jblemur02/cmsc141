// Calling a mount, riding it, and everything that can go wrong on the way.
#include "rig.h"
#include <cstring>
using namespace ab;

static void Begin(Rig& r) { r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; }
static void Settle(Rig& r) { for (int i = 0; i < 40; ++i) { r.Tick(); } }
static bool Call(Rig& r, float* took = nullptr)
{
	Pad p; p.mount = true; r.Tick(p);
	const float t0 = r.time;
	while (r.g.steed.state == Ride::Coming && r.time - t0 < 4.f) { r.Tick(); }
	if (took) { *took = r.time - t0; }
	return r.g.steed.state == Ride::Waiting;
}
static bool Up(Rig& r)
{
	if (r.g.Riding()) { return true; }
	if (!r.g.steed.Near(r.g.stride.pos) && !Call(r)) { return false; }
	for (int i = 0; i < 400 && !r.g.steed.Near(r.g.stride.pos); ++i) { Pad p; p.move = Norm(Flat(r.g.steed.pos - r.g.stride.pos)); r.Tick(p); }
	Pad p; p.mount = true; r.Tick(p);
	for (int i = 0; i < 40; ++i) { r.Tick(); }
	return r.g.Riding() && r.g.stride.Riding();
}
/** A piece of road straight and long enough to gallop, away from people. */
static void ToRoad(Rig& r) { r.Teleport(OnLand(300.f, 100.f), 90.f); Settle(r); r.Clear(60.f); }

static void Calling()
{
	Rig r; Begin(r); Settle(r);
	CHECK(r.g.prog.Has(Mount::Sable) && r.g.prog.mount == Mount::Sable && !r.g.prog.called);
	CHECK(r.g.prog.Has(Element::Lightning) && r.g.prog.element == Element::Lightning);
	float took = 9.f;
	CHECKM(Call(r, &took), "she did not come to the first street, state %d", static_cast<int>(r.g.steed.state));
	CHECKM(took <= 3.05f, "she took %.2f s", static_cast<double>(took));
	CHECK(r.g.prog.called);
	CHECKM(Dist2D(r.g.steed.pos, r.g.stride.pos) < 900.f, "she stands %.0f cm away", static_cast<double>(Dist2D(r.g.steed.pos, r.g.stride.pos)));
	// A second whistle from afar moves the one horse.
	const Vec3 first = r.g.steed.pos;
	r.Teleport(OnLand(0.f, -60.f), 90.f); Settle(r);
	CHECK(Call(r)); CHECK(Dist2D(first, r.g.steed.pos) > 1000.f);
	// Up, about and down again, over and over, as an impatient player would.
	for (int k = 0; k < 6; ++k)
	{
		CHECKM(Up(r), "mount %d failed", k);
		Pad p; p.mount = true; r.Tick(p); Settle(r);
		CHECK(!r.g.Riding() && !r.g.stride.Riding() && r.g.steed.state == Ride::Waiting);
		CHECK(r.world.Free(r.g.stride.pos + Vec3(0.f, 0.f, 16.f), 30.f, 160.f));
		CHECKM(Dist2D(r.g.stride.pos, r.g.steed.pos) > 60.f, "Ren stands inside the horse");
	}
	// Holding the key opens the wheel and the world slows. The last sector sends her away.
	Pad h; h.wheel = 2; h.pointX = -130.f; h.pointY = 130.f; r.Tick(h);
	CHECK(r.g.wheel == 2 && r.g.TimeScale() < 0.3f); CHECKM(r.g.wheelPick == Game::kDismiss, "picked %d", r.g.wheelPick);
	r.Tick(); CHECK(r.g.wheel == 0 && r.g.TimeScale() == 1.f);
	r.Run(3.f); CHECK(!r.g.steed.Out());
	// A mount that is not earned says where it lives and changes nothing.
	Pad b; b.wheel = 2; b.pointX = 130.f; b.pointY = 130.f; r.Tick(b); r.Tick();
	CHECK(r.g.prog.mount == Mount::Sable && r.Said(NoteKind::Denied, "Bracken") == 1);
}

static void Galloping()
{
	Rig r; Begin(r); ToRoad(r);
	CHECK(Up(r));
	const std::vector<Vec3>* road = nullptr;
	float longest = 0.f;
	for (const std::vector<Vec3>& way : r.world.roads) { for (size_t i = 0; i + 1 < way.size(); ++i) { const float d = Dist2D(way[i], way[i + 1]); if (d > longest) { longest = d; road = &way; } } }
	CHECK(road != nullptr);
	size_t at = 0;
	for (size_t i = 0; i + 1 < road->size(); ++i) { if (Dist2D((*road)[i], (*road)[i + 1]) >= longest - 1.f) { at = i; } }
	const Vec3 a = (*road)[at], b = (*road)[at + 1];
	r.Teleport(OnLand(Mix(a, b, 0.06f).x / kM, Mix(a, b, 0.06f).y / kM), DirYaw(b - a)); Settle(r); r.Clear(60.f);
	CHECK(Up(r));
	const Vec3 dir = Norm(Flat(b - a));
	float top = 0.f, ran = 0.f, t0 = 0.f;
	Vec3 from;
	for (int i = 0; i < 60 * 9; ++i)
	{
		if (Dist2D(r.g.stride.pos, a) > longest * 0.92f) { break; }
		Pad p; p.sprint = true; p.move = Norm(Flat(Mix(a, b, Clamp01((Dist2D(r.g.stride.pos, a) + 900.f) / longest)) - r.g.stride.pos), dir);
		r.Tick(p);
		if (i == 120) { from = r.g.stride.pos; t0 = r.time; }
		if (i > 120) { ran = Dist2D(from, r.g.stride.pos) / std::max(r.time - t0, 0.01f); }
		top = std::max(top, Len2D(r.g.stride.vel));
	}
	std::printf("  gallop %.0f cm/s sustained, %.0f at most, sprint is %.0f\n", static_cast<double>(ran), static_cast<double>(top), static_cast<double>(Tune().sprintSpeed));
	CHECKM(ran >= 2.f * Tune().sprintSpeed, "too slow: %.0f", static_cast<double>(ran));
	CHECK(r.g.Riding());
	// The brake.
	const Vec3 mark = r.g.stride.pos;
	Pad s; s.slide = s.slideHeld = true;
	float stop = 0.f;
	for (int i = 0; i < 180 && Len2D(r.g.stride.vel) > 60.f; ++i) { r.Tick(s); s.slide = false; stop += 1.f / 60.f; }
	std::printf("  stops in %.2f s over %.0f cm\n", static_cast<double>(stop), static_cast<double>(Dist2D(mark, r.g.stride.pos)));
	CHECK(stop < 1.6f);
	// Over an obstacle: high and long enough for a fallen cart.
	for (int i = 0; i < 70; ++i) { Pad p; p.sprint = true; p.move = YawDir(r.g.stride.yaw); r.Tick(p); }
	Pad j; j.jump = j.jumpHeld = true; j.sprint = true; j.move = YawDir(r.g.stride.yaw);
	const Vec3 off = r.g.stride.pos;
	float rise = 0.f, air = 0.f;
	r.Tick(j); j.jump = false;
	for (int i = 0; i < 120; ++i) { r.Tick(j); rise = std::max(rise, r.g.stride.pos.z - off.z); if (r.g.stride.grounded && i > 5) { break; } air += 1.f / 60.f; }
	std::printf("  jump from %.0f, %.0f, land falls %.0f cm\n", static_cast<double>(off.x / kM), static_cast<double>(off.y / kM), static_cast<double>(off.z - r.g.stride.pos.z));
	std::printf("  jump rises %.0f cm and lasts %.2f s\n", static_cast<double>(rise), static_cast<double>(air));
	CHECKM(rise > 105.f, "jump rose only %.0f", static_cast<double>(rise)); CHECK(r.g.Riding());
	// A running dismount keeps Ren moving and leaves her a few strides on.
	for (int i = 0; i < 60; ++i) { Pad p; p.sprint = true; p.move = YawDir(r.g.stride.yaw); r.Tick(p); }
	Pad d; d.mount = true; d.move = YawDir(r.g.stride.yaw); r.Tick(d); Settle(r);
	CHECK(!r.g.Riding() && r.g.stride.grounded && r.g.steed.Out());
}

/** Every road in both shapes of hurry. She must neither stick nor leave the ground behind. */
static void Roads()
{
	int stuck = 0, fell = 0, lost = 0;
	size_t count = 1;
	for (size_t k = 0; k < count; ++k)
	{
		Rig r; Begin(r);
		// Five bells of the second shore have been rung, or the roads to the lake would end at a shut gate. test_mainline tries those.
		r.g.prog.bells |= 31u << kShoreRegions; r.g.quests.Apply(r.world);
		count = r.world.roads.size();
		const std::vector<Vec3>& way = r.world.roads[k];
		if (way.size() < 2) { continue; }
		r.g.duel.hero.hp = r.g.duel.hero.MaxHp(r.g.book);
		r.Teleport(OnLand(way[0].x / kM, way[0].y / kM), DirYaw(way[1] - way[0])); Settle(r);
		if (r.g.phase != Phase::Play) { r.Run(5.f); continue; }
		if (!Up(r)) { std::printf("  road %d: could not mount at its start, horse state %d, %.0f cm away, act %d, gait %d, last said %s / %s\n", static_cast<int>(k), static_cast<int>(r.g.steed.state), static_cast<double>(Dist2D(r.g.steed.pos, r.g.stride.pos)), static_cast<int>(r.g.duel.hero.act), static_cast<int>(r.g.stride.gait), r.said.empty() ? "" : r.said.back().a.c_str(), r.said.empty() ? "" : r.said.back().b.c_str()); ++lost; continue; }
		size_t i = 1;
		Vec3 mark = r.g.stride.pos;
		float next = r.time + 3.f;
		bool ok = true;
		while (i < way.size() && ok)
		{
			// Riders look ahead and slow for bends.
			const Vec3 to = way[i];
			if (Dist2D(r.g.stride.pos, to) < 420.f) { ++i; continue; }
			Pad p; p.move = Norm(Flat(to - r.g.stride.pos));
			p.sprint = std::fabs(Wrap180(DirYaw(p.move) - r.g.stride.yaw)) < 14.f && Dist2D(r.g.stride.pos, to) > 1500.f;
			r.g.duel.hero.hp = r.g.duel.hero.MaxHp(r.g.book); r.g.duel.hero.invuln = 1.f;
			r.Tick(p);
			if (r.g.duel.boss.Active()) { std::printf("  road %d leads through a bell's arena, where Ren goes on foot\n", static_cast<int>(k)); CHECK(!r.g.Riding()); break; }
			if (!r.g.Riding()) { std::printf("  road %d: off the horse at %.0f, %.0f, act %d\n", static_cast<int>(k), static_cast<double>(r.g.stride.pos.x / kM), static_cast<double>(r.g.stride.pos.y / kM), static_cast<int>(r.g.duel.hero.act)); ++lost; ok = false; }
			if (r.time > next)
			{
				if (Dist2D(mark, r.g.stride.pos) < 150.f) { std::printf("  road %d: stuck at %.1f, %.1f\n", static_cast<int>(k), static_cast<double>(r.g.stride.pos.x / kM), static_cast<double>(r.g.stride.pos.y / kM)); ++stuck; ok = false; }
				mark = r.g.stride.pos; next = r.time + 3.f;
			}
		}
		if (r.g.phase == Phase::Dead) { ++fell; r.Run(5.f); }
		if (r.g.Riding()) { Pad p; p.mount = true; r.Run(0.6f); r.Tick(p); r.Run(0.6f); }
	}
	std::printf("  %d roads ridden, %d stuck, %d dismounted, %d deaths\n", static_cast<int>(count), stuck, lost, fell);
	CHECK(stuck == 0 && fell == 0 && lost == 0);
}

static void Limits()
{
	Rig r; Begin(r); Settle(r);
	// From a roof she waits in the street, and the interface knows where.
	Vec3 roof;
	bool found = false;
	for (float x = -60.f; x < 60.f && !found; x += 3.f)
	{
		for (float y = -100.f; y < 100.f && !found; y += 3.f)
		{
			const float land = World::Height(x * kM, y * kM), z = r.world.Ground(Vec3(x * kM, y * kM, land + 1400.f), 1400.f);
			if (z > land + 380.f && z < land + 1200.f && r.world.Free({x * kM, y * kM, z + 14.f}, 32.f, 164.f)) { roof = Vec3(x * kM, y * kM, z + 4.f); found = true; }
		}
	}
	CHECK(found);
	r.Teleport(roof); Settle(r);
	if (r.g.stride.pos.z > World::Height(r.g.stride.pos.x, r.g.stride.pos.y) + 300.f)
	{
		Pad p; p.mount = true; r.Tick(p); r.Run(3.2f);
		CHECKM(r.g.steed.Out() && r.g.steed.pos.z < r.g.stride.pos.z - 200.f, "she stood on the roof");
		CHECK(r.Said(NoteKind::Toast, "waits in the street") == 1);
	}
	// Indoors or wedged in, there is a reason or a place, never silence.
	// Into the first arena at a gallop: Ren goes in on foot, she stays outside and comes back afterwards.
	const Arena& a = r.world.arenas[0];
	r.Teleport(a.gate, DirYaw(a.pos - a.gate)); Settle(r);
	if (!r.g.duel.boss.Active() && Up(r))
	{
		for (int i = 0; i < 600 && !r.g.duel.boss.Active(); ++i) { Pad p; p.move = Norm(Flat(a.pos - r.g.stride.pos)); r.Tick(p); }
		CHECK(r.g.duel.boss.Active()); CHECK(!r.g.Riding() && !r.g.stride.Riding());
		CHECKM(Dist2D(r.g.steed.pos, a.pos) > a.radius || !r.g.steed.Out(), "the horse is in the arena");
		Pad p; p.mount = true; r.Tick(p); CHECK(r.Said(NoteKind::Denied, "cannot come") == 1);
	}
	else { CHECKM(false, "no horse at the gate"); }
}

static void Fighting()
{
	Rig r; Begin(r); ToRoad(r); CHECK(Up(r));
	r.g.duel.foes.clear();
	const Vec3 ahead = YawDir(r.g.stride.yaw), side = YawRight(r.g.stride.yaw);
	// A passing cut.
	const Vec3 p0 = r.g.stride.pos + ahead * 1500.f + side * 170.f;
	const int id = r.g.duel.AddFoe(Foe::Watchman, {p0.x, p0.y, World::Height(p0.x, p0.y)}, r.g.stride.yaw + 180.f, -1);
	const float hp = r.g.duel.Find(id)->hp;
	bool cut = false;
	for (int i = 0; i < 220 && r.g.Riding(); ++i)
	{
		Pad p; p.sprint = true; p.move = ahead;
		const Fighter* f = r.g.duel.Find(id);
		if (!cut && f && Dist2D(f->pos, r.g.stride.pos) < 420.f) { p.light = true; cut = true; }
		r.Tick(p);
	}
	const Fighter* f = r.g.duel.Find(id);
	CHECKM(!f || f->hp < hp - 20.f, "the passing cut did nothing");
	// The leap from the saddle.
	r.g.duel.foes.clear();
	Pad stop; stop.slideHeld = true; for (int i = 0; i < 90; ++i) { r.Tick(stop); }
	if (!r.g.Riding()) { const bool up = Up(r); CHECKM(up, "not up at %.1f, %.1f: horse state %d, act %d, gait %d", static_cast<double>(r.g.stride.pos.x / kM), static_cast<double>(r.g.stride.pos.y / kM), static_cast<int>(r.g.steed.state), static_cast<int>(r.g.duel.hero.act), static_cast<int>(r.g.stride.gait)); for (const Note& n : r.said) { std::printf("   said %s / %s\n", n.a.c_str(), n.b.c_str()); } }
	r.g.duel.foes.clear();
	const Vec3 at = r.g.stride.pos + YawDir(r.g.stride.yaw) * 600.f;
	const int two = r.g.duel.AddFoe(Foe::Watchman, {at.x, at.y, World::Height(at.x, at.y)}, r.g.stride.yaw + 180.f, -1);
	r.g.lens.yaw = r.g.stride.yaw;
	const float full = r.g.duel.Find(two)->hp;
	Pad g; g.takedown = true; r.Tick(g);
	CHECK(!r.g.Riding());
	r.Run(0.7f);
	const Fighter* h = r.g.duel.Find(two);
	CHECKM(!h || h->hp < full - 30.f, "the saddle strike did nothing");
	CHECK(r.g.stride.grounded && r.g.steed.Out() && r.g.steed.state != Ride::Ridden);
}

static void Keeping()
{
	Rig r; Begin(r); Settle(r);
	const bool up = Up(r);
	CHECKM(up, "Ren at %.1f %.1f %.0f, horse at %.1f %.1f %.0f state %d", static_cast<double>(r.g.stride.pos.x / kM), static_cast<double>(r.g.stride.pos.y / kM), static_cast<double>(r.g.stride.pos.z), static_cast<double>(r.g.steed.pos.x / kM), static_cast<double>(r.g.steed.pos.y / kM), static_cast<double>(r.g.steed.pos.z), static_cast<int>(r.g.steed.state));
	r.g.prog.mounts |= 1u << static_cast<int>(Mount::Rill); r.g.prog.mount = Mount::Rill;
	const std::string t = r.g.SaveText();
	std::string e;
	CHECK(r.g.LoadGame(t, "", e)); r.Run(0.3f);
	CHECK(r.g.prog.Has(Mount::Rill) && r.g.prog.mount == Mount::Rill && r.g.prog.called && !r.g.Riding() && !r.g.stride.Riding());
	CHECK(r.g.SaveText().size() > 100);
}

int main()
{
	Calling(); Galloping(); Roads(); Limits(); Fighting(); Keeping();
	return Done("ride");
}
