// Every watch bell, hoist and plate of the path of Reach: walked to, tried without the skill, used with it, and still used after a save.
#include "cases.h"
#include "ab/Cast.h"
#include <set>
using namespace ab;

namespace
{
double D(float v) { return static_cast<double>(v); }

struct Field : Rig
{
	bool aims = false;
	Vec3 look;
	void Step(Pad p = {})
	{
		if (aims)
		{
			p.guard = true;
			for (int i = 0; i < 3; ++i) { const Vec3 to = look - g.lens.eye; g.lens.yaw = DirYaw(to); g.lens.pitch = std::atan2(to.z, Len2D(to)) / kDeg; }
		}
		Tick(p);
		for (const Event& e : g.events) { if (e.type == Ev::Reach) { ++cues[e.a]; } }
	}
	void For(float s, const Pad& p = {}) { for (float t = 0.f; t < s; t += 1.f / 60.f) { Step(p); } }
	int cues[16] = {};
	/** One ranged weapon in the third slot, enough to shoot with, and nobody who shoots back. */
	void Arm(Weapon w)
	{
		g.prog.Grant(w); g.prog.ranged = w; d.hero.ranged = w;
		for (int i = 1; i < kAmmos; ++i) { g.prog.quiver.count[i] = std::max(g.prog.quiver.count[i], 12); }
		d.invincible = true;
	}
	void Draw() { for (int i = 0; i < 90 && !d.hero.drawn; ++i) { Pad p; p.ranged = i == 0 || i == 45; Step(p); } }
	void Shoot(const Vec3& at)
	{
		Draw();
		look = at; aims = true; For(0.8f);
		Pad p; p.light = p.lightHeld = true; Step(p); p.light = false; For(1.7f, p);
		For(1.6f); aims = false; For(0.2f);
	}
	void Calm() { d.ClearFoes(Duel::kEveryone); d.shots.clear(); }
	size_t Mark(const std::string& id) const { for (size_t i = 0; i < world.reachMarks.size(); ++i) { if (world.reachMarks[i].id == id) { return i; } } return 0; }
	void Stand(const ReachMark& m) { Teleport(m.stand, DirYaw(m.spot - m.stand)); g.lens.yaw = DirYaw(m.spot - m.stand); g.lens.pitch = 0.f; Calm(); For(0.5f); Calm(); }
};

Ability Needs(SpotKind k) { return k == SpotKind::Bell ? Ability::BellRinger : k == SpotKind::Tie ? Ability::CutCord : Ability::BankShot; }

void Laid(const Field& r)
{
	int n[3] = {};
	std::set<Region> where[3];
	bool near_[3] = {}, far_[3] = {};
	std::set<std::string> ids;
	for (const ReachMark& m : r.world.reachMarks)
	{
		const int k = static_cast<int>(m.kind);
		CHECK(k < 3); ++n[k]; where[k].insert(m.region); (FarShore(m.region) ? far_ : near_)[k] = true;
		CHECKM(ids.insert(m.id).second, "%s twice", m.id.c_str());
		CHECKM(World::RegionAt(m.pos) == m.region && !m.name.empty(), "%s", m.id.c_str());
		// It stands by itself: no errand, no guard and no other mark beside it, and dry.
		for (const Thing& t : r.world.things) { CHECKM(Dist2D(t.pos, m.pos) > 9.f * kM, "%s beside %s", m.id.c_str(), t.id.c_str()); }
		for (const WorkMark& w : r.world.marks) { CHECKM(Dist2D(w.pos, m.pos) > 12.f * kM, "%s beside %s", m.id.c_str(), w.id.c_str()); }
		for (const ReachMark& o : r.world.reachMarks) { CHECKM(&o == &m || Dist2D(o.pos, m.pos) > 12.f * kM, "%s beside %s", m.id.c_str(), o.id.c_str()); }
		CHECKM(World::WaterAt(m.pos.x, m.pos.y) < m.pos.z, "%s stands in water", m.id.c_str());
		if (m.kind == SpotKind::Bell)
		{
			// A quieter way in: somebody with a post hears it.
			int hear = 0; for (const Outpost& o : r.world.outposts) { for (const Guard& g : o.guards) { hear += Dist2D(g.post, m.spot) < kBellHeard ? 1 : 0; } }
			CHECKM(hear >= 2, "%s: %d guards hear it", m.id.c_str(), hear);
		}
		else { CHECKM(m.silver > 0 && m.scrap > 0 && m.lots > 0, "%s is empty", m.id.c_str()); }
	}
	for (int k = 0; k < 3; ++k) { CHECKM(n[k] >= 6 && where[k].size() >= 4 && near_[k] && far_[k], "kind %d: %d in %zu regions", k, n[k], where[k].size()); }
	std::printf("  %d watch bells, %d hoists, %d plates\n", n[0], n[1], n[2]);
}

/** Nobody who walks a way of his own, and no cart, has to go round one of them. */
void Aside(const Field& r)
{
	const auto Gap = [](const Vec3& p, const std::vector<Vec3>& way) { float d = 1e9f; for (size_t i = 0; i + 1 < way.size(); ++i) { Vec3 a, b; d = std::min(d, SegSeg(Flat(p), Flat(p), Flat(way[i]), Flat(way[i + 1]), a, b)); } return d; };
	for (const ReachMark& m : r.world.reachMarks)
	{
		for (const Vec3& p : {m.pos, m.kind == SpotKind::Bell ? m.pos : m.box})
		{
			float least = 1e9f;
			for (const auto& w : r.world.roads) { least = std::min(least, Gap(p, w)); }
			for (const Outpost& o : r.world.outposts) { least = std::min(least, Gap(p, o.road)); }
			for (const Traffic::Lane& l : r.g.roads.lanes) { least = std::min(least, Gap(p, l.way)); }
			CHECKM(least > 320.f, "%s stands %.0f cm from a way", m.id.c_str(), D(least));
		}
	}
}

void Walks(Field& r)
{
	for (const ReachMark& m : r.world.reachMarks)
	{
		// From a good way off, on his own feet.
		r.Calm();
		bool there = false;
		for (int k = 0; k < 8 && !there; ++k)
		{
			const Vec3 q = m.stand + YawDir(45.f * static_cast<float>(k)) * 2600.f;
			const float z = r.world.Ground({q.x, q.y, World::Height(q.x, q.y) + 300.f}, 900.f);
			if (z < -1e8f || World::WaterAt(q.x, q.y) > z || !r.world.Free({q.x, q.y, z + 14.f}, 40.f, 170.f)) { continue; }
			r.Teleport({q.x, q.y, z}, 0.f); r.Calm();
			const float end = r.time + 25.f;
			while (r.time < end && !there) { r.Calm(); there = r.Walk(m.stand, 3.f, 120.f) || Dist2D(r.g.stride.pos, m.stand) < 150.f; }
		}
		CHECKM(there, "nobody gets to %s: %.0f cm away", m.id.c_str(), D(Dist2D(r.g.stride.pos, m.stand)));
	}
}

void Plays(Field& r, bool has)
{
	for (size_t i = 0; i < r.world.reachMarks.size(); ++i)
	{
		const ReachMark m = r.world.reachMarks[i];
		r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; r.said.clear();
		if (has) { Give(r, Needs(m.kind)); } else { Give(r, Ability::SightLine); CHECK(!r.g.book.Has(Needs(m.kind))); }
		r.Arm(Weapon::StreetShortbow);
		r.Stand(m);
		CHECKM(Dist2D(r.g.stride.pos, m.stand) < 200.f, "%s: %.0f cm off", m.id.c_str(), D(Dist2D(r.g.stride.pos, m.stand)));
		CHECKM(!r.world.Ray(r.g.stride.pos + Vec3(0.f, 0.f, 150.f), m.spot + Norm(r.g.stride.pos + Vec3(0.f, 0.f, 150.f) - m.spot) * 90.f).hit, "%s cannot be seen from where it can be done", m.id.c_str());
		const int silver = r.g.prog.wardrobe.silver, scrap = r.g.prog.wardrobe.salvage;
		for (int& c : r.cues) { c = 0; }
		r.Shoot(m.spot);
		const ReachState::One s = r.g.reachState.marks[i];
		if (m.kind == SpotKind::Bell)
		{
			CHECKM((r.cues[static_cast<int>(ReachCue::Bell)] == 1) == has, "%s rings %d times %s the skill", m.id.c_str(), r.cues[static_cast<int>(ReachCue::Bell)], has ? "with" : "without");
			CHECK(r.g.prog.marks.count(m.id) == 0);
			if (has) { r.For(7.f); r.Shoot(m.spot); CHECKM(r.cues[static_cast<int>(ReachCue::Bell)] == 2, "%s rings once and never again", m.id.c_str()); }
			continue;
		}
		CHECKM(s.on == has && s.down == has && r.cues[static_cast<int>(m.kind == SpotKind::Tie ? ReachCue::Tie : ReachCue::Latch)] == (has ? 1 : 0), "%s %s the skill", m.id.c_str(), has ? "with" : "without");
		// What the shot was for is on the ground in front of him.
		const Vec3 at = m.kind == SpotKind::Tie ? m.box : m.box + YawDir(m.boxYaw) * 110.f;
		CHECKM(r.Walk(at, 25.f, 150.f), "%s: nobody gets to what it holds", m.id.c_str()); r.For(0.5f);
		CHECKM((r.g.prog.wardrobe.silver - silver == m.silver) == has && (r.g.prog.wardrobe.salvage > scrap) == has, "%s: %d silver of %d", m.id.c_str(), r.g.prog.wardrobe.silver - silver, m.silver);
		if (!has) { continue; }
		const std::string text = r.g.SaveText();
		const int paid = r.g.prog.wardrobe.silver;
		r.g.NewGame(); CHECK(!r.g.reachState.marks[i].on);
		std::string err;
		CHECKM(r.g.LoadGame(text, "", err), "%s", err.c_str());
		CHECKM(r.g.reachState.marks[i].on && r.g.reachState.marks[i].got && r.g.prog.wardrobe.silver == paid, "%s is whole again after a save", m.id.c_str());
		r.Stand(m); r.Teleport(at); r.For(0.8f); CHECKM(r.g.prog.wardrobe.silver == paid, "%s pays twice", m.id.c_str());
	}
}

/** A load left lying in an earlier visit is still worth its supplies. A guard under it has a bad evening, and the others come. */
void Falls(Field& r)
{
	const ReachMark m = r.world.reachMarks[r.Mark("load-beech")];
	r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; Give(r, Ability::CutCord); r.Arm(Weapon::StreetShortbow); r.Stand(m);
	Fighter* f = r.d.Find(r.d.AddFoe(Foe::Watchman, m.box, 0.f, 1));
	f->aware = false; f->cool = 99.f;
	const int id = f->id, other = r.d.AddFoe(Foe::Watchman, m.box + Vec3(700.f, 300.f, 0.f), 0.f, 1);
	r.d.Find(other)->aware = false; r.d.Find(other)->cool = 99.f;
	const float hp = f->hp;
	r.Shoot(m.spot);
	const Fighter* under = r.d.Find(id);
	CHECKM(!under || under->hp < hp - 20.f, "%.0f of %.0f", D(under ? under->hp : 0.f), D(hp));
	const Fighter* near_ = r.d.Find(other);
	CHECK(near_ && (near_->mind != Mind::Calm || near_->aware));
	const std::string text = r.g.SaveText();
	std::string err; CHECK(r.g.LoadGame(text, "", err));
	const ReachState::One s = r.g.reachState.marks[r.Mark(m.id)];
	CHECK(s.on && s.down && !s.got);
}

/** The bell of a camp, struck from outside: the guards leave their posts for it, and nobody has seen him. */
void Camps(Field& r)
{
	int heard = 0, tried = 0;
	for (const ReachMark& m : r.world.reachMarks)
	{
		if (m.kind != SpotKind::Bell || tried >= 4) { continue; }
		++tried;
		int went[2] = {};
		for (const bool has : {false, true})
		{
			r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; r.g.prog.level = kMaxLevel;
			Give(r, has ? Ability::BellRinger : Ability::SightLine);
			r.Arm(Weapon::StreetShortbow);
			r.Teleport(m.stand, DirYaw(m.spot - m.stand)); r.For(0.6f);
			r.Shoot(m.spot);
			for (float t = 0.f; t < 3.f; t += 1.f / 60.f) { r.Step(); }
			for (const Fighter& f : r.d.foes) { went[has ? 1 : 0] += f.Alive() && f.mind != Mind::Calm && Dist2D(f.lead, m.spot) < 400.f ? 1 : 0; }
		}
		CHECKM(went[0] == 0, "%s: %d go to look without the skill", m.id.c_str(), went[0]);
		heard += went[1] > 0 ? 1 : 0;
	}
	CHECKM(heard >= tried - 1 && tried >= 3, "%d of %d bells call somebody", heard, tried);
}

/** The alarm bell of an outpost itself, from outside its own ground. It calls them to the bell, and it does not call an alarm. */
void Alarms(Field& r)
{
	int tried = 0, heard = 0;
	for (size_t o = 0; o < r.world.outposts.size() && tried < 8; o += 3)
	{
		const Vec3 bell = r.world.outposts[o].bell + Vec3(0.f, 0.f, 330.f);
		Vec3 from;
		bool found = false;
		for (int k = 0; k < 48 && !found; ++k)
		{
			const Vec3 q = bell + YawDir(30.f * static_cast<float>(k % 12)) * (1900.f + 500.f * static_cast<float>(k / 12));
			const float z = r.world.Ground({q.x, q.y, World::Height(q.x, q.y) + 250.f}, 700.f);
			if (z < -1e8f || World::WaterAt(q.x, q.y) > z || !r.world.Free({q.x, q.y, z + 14.f}, 40.f, 170.f)) { continue; }
			const Vec3 eye(q.x, q.y, z + 150.f);
			// Not under the eyes of somebody: a guard who comes at him takes the arrow himself.
			bool seen = false;
			for (const Guard& g : r.world.outposts[o].guards) { seen = seen || Dist2D(g.post, q) < 1600.f; for (const Vec3& b : g.beat) { seen = seen || Dist2D(b, q) < 1600.f; } }
			if (seen) { continue; }
			if (r.world.Ray(eye, bell + Norm(eye - bell) * 130.f).hit) { continue; }
			from = {q.x, q.y, z}; found = true;
		}
		if (!found) { continue; }
		++tried;
		for (const bool has : {false, true})
		{
			r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; r.g.prog.level = kMaxLevel;
			Give(r, has ? Ability::BellRinger : Ability::SightLine);
			r.Arm(Weapon::StreetShortbow); r.Teleport(from, DirYaw(bell - from)); r.For(0.4f);
			for (int& c : r.cues) { c = 0; }
			r.Shoot(bell);
			int went = 0;
			for (const Fighter& f : r.d.foes) { went += f.Alive() && f.mind != Mind::Calm && Dist2D(f.lead, bell) < 500.f ? 1 : 0; }
			CHECKM((r.cues[static_cast<int>(ReachCue::Bell)] == 1) == has, "the bell of %s rings %d times", r.world.outposts[o].id.c_str(), r.cues[static_cast<int>(ReachCue::Bell)]);
			heard += has && went > 0 ? 1 : 0;
		}
	}
	CHECKM(tried >= 5 && heard >= tried - 2, "%d of %d bells of outposts call somebody", heard, tried);
}

/** What needs no mark in the world, with the keys a player has: a knife back with the key that picks things up, and a step beside the shot. */
void Keys(Field& r)
{
	const ReachMark& m = r.world.reachMarks[r.Mark("load-quay")];
	for (const bool has : {false, true})
	{
		r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; r.said.clear();
		Give(r, has ? Ability::ReturnFlight : Ability::SightLine);
		r.Arm(Weapon::CourierKnives); r.Stand(m);
		r.g.prog.quiver.Of(Ammo::Knife) = 5;
		r.Draw(); r.look = m.pos + Vec3(0.f, 0.f, 120.f); r.aims = true; r.For(0.6f);
		Pad p; p.light = p.lightHeld = true; r.Step(p); r.For(0.8f); r.aims = false; r.For(0.4f); r.Calm();
		const int left = r.g.prog.quiver.Of(Ammo::Knife);
		CHECKM(left == 4 && r.d.lodged.size() == 1, "%d knives and %zu in the post", left, r.d.lodged.size());
		p = Pad(); p.interact = true; r.Step(p); r.For(1.5f);
		CHECKM(r.g.prog.quiver.Of(Ammo::Knife) == left + (has ? 1 : 0), "%d knives %s the skill", r.g.prog.quiver.Of(Ammo::Knife), has ? "with" : "without");
	}
	float aside[2] = {};
	for (const bool has : {false, true})
	{
		r.g.NewGame(); r.g.SkipIntro(); r.g.view = {};
		Give(r, has ? Ability::VolleyStep : Ability::SightLine);
		r.Arm(Weapon::StreetShortbow); r.Stand(m); r.Draw();
		const float yaw = r.g.lens.yaw;
		Pad p; p.move = YawDir(yaw) * -1.f; p.dodge = true; r.Step(p);
		p = Pad(); r.For(0.4f, p); p.guard = p.lightHeld = true; r.For(0.9f, p);
		const Vec3 at = r.g.stride.pos;
		p = Pad(); p.guard = true; p.move = YawRight(r.g.lens.yaw); r.For(0.4f, p);
		aside[has ? 1 : 0] = Len2D(r.g.stride.pos - at);
	}
	CHECKM(aside[1] > aside[0] + 120.f, "%.0f cm aside without and %.0f with", D(aside[0]), D(aside[1]));
}

/** One line for each kind, before and after the skill, and what the cast of the scene shows. */
void Shown(Field& r)
{
	static Cast cast;
	for (const ReachMark& m : r.world.reachMarks)
	{
		r.g.NewGame(); r.g.SkipIntro(); r.said.clear(); r.g.reachState.told = 0u; r.Arm(Weapon::StreetShortbow);
		r.Stand(m);
		r.Teleport(m.pos + YawDir(m.yaw) * 400.f, m.yaw + 180.f); r.For(1.f);
		CHECKM(r.Said(NoteKind::Hint, m.name) >= 1, "%s says nothing about itself", m.id.c_str());
		cast.Clear(); cast.Tick(1.f / 60.f, r.g);
		int shown = 0; for (const Model& x : cast.models) { const Piece p = static_cast<Piece>(x.mesh); shown += (p == Piece::HoistLoad || p == Piece::Locker) && Dist2D(x.pos, m.box) < 10.f ? 1 : 0; }
		CHECKM(shown == (m.kind == SpotKind::Bell ? 0 : 1), "%s: %d things hang or stand there", m.id.c_str(), shown);
	}
}
} // namespace

int main()
{
	static Field r;
	r.g.NewGame(); r.g.SkipIntro();
	Laid(r); Aside(r); Walks(r); Plays(r, false); Plays(r, true); Falls(r); Camps(r); Alarms(r); Keys(r); Shown(r);
	return Done("reach places");
}
