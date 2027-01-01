// What the ranged weapons look like in the running game: posture, strings, arrows in the air and in the wall, smoke, and the soldier's match.
#include "rig.h"
#include "ab/Fx.h"
#include "ab/Sound.h"
#include <map>
using namespace ab;

namespace
{
constexpr float kStep = 1.f / 60.f;
struct Stage : Rig
{
	Cast cast;
	Effects fx;
	Pad p;
	std::map<Ev, int> count;
	std::vector<int> heard;

	Stage() { g.NewGame(); g.SkipIntro(); g.view = {}; Run(0.3f); g.prog.AwardBoss(Boss::MuteChoir); fx.density = 0.f; }
	void Step()
	{
		Tick(p);
		d.hero.hp = 100.f;
		cast.Tick(kStep, g);
		fx.Tick(kStep, g, cast);
		for (const Event& e : g.events) { ++count[e.type]; const Heard h = Hear(e, d); if (h.sound >= 0) { heard.push_back(h.sound); } }
		g.events.clear();
	}
	void For(float s) { for (float t = 0.f; t < s; t += kStep) { Step(); } }
	void Place(float yaw = 0.f) { Teleport(OnLand(300.f, 100.f), yaw); d.foes.clear(); g.lens.pitch = 0.f; }
	void Own(Weapon w, int rounds = 6)
	{
		p = {}; g.prog.Grant(w); g.atShrine = "here"; g.prog.ranged = Weapon::Count;
		CHECKM(g.Equip(2, w), "cannot equip %s", GetWeapon(w).name); g.atShrine.clear();
		for (int& n : g.prog.quiver.count) { n = rounds; }
		g.prog.quiver.undone[static_cast<int>(w)] = 0; g.prog.quiver.lure = false;
	}
	/** Drawn, at the shoulder, and pulled as far as it goes. */
	void Aim(Weapon w)
	{
		p.ranged = true; Step(); p.ranged = false; For(0.6f);
		p.guard = true; For(0.9f);
		if (Pulls(GetRanged(w).style)) { p.light = p.lightHeld = true; Step(); p.light = false; For(GetRanged(w).draw + 0.6f); }
	}
	void Fire(Weapon w)
	{
		if (Pulls(GetRanged(w).style)) { p.lightHeld = false; } else { p.light = true; }
		for (int i = 0; i < 90; ++i) { Step(); p.light = false; if (d.hero.aim.sinceShot < 0.1f) { return; } }
		CHECKM(false, "%s was never loosed", GetWeapon(w).name);
	}
	/** Whistles, walks up and mounts. */
	void Ride()
	{
		p.mount = true; Step(); p.mount = false; For(4.f);
		for (int i = 0; i < 300 && !g.steed.Near(g.stride.pos); ++i) { p.move = Norm(Flat(g.steed.pos - g.stride.pos)); Step(); }
		p.move = {}; p.mount = true; Step(); p.mount = false; For(1.2f);
	}
	const Body& Ren() const { return *cast.Find(Cast::kHeroKey); }
	const Model* Of(Gear gear, float near = 260.f) const { for (const Model& m : cast.models) { if (m.gear && m.mesh == static_cast<int>(gear) && Dist(m.pos, Ren().pose.pos + Vec3(0.f, 0.f, 100.f)) < near) { return &m; } } return nullptr; }
	Vec3 At(Joint j) const { return Ren().anim.World(j).pos; }
};
const Weapon kOne[] = {Weapon::StreetShortbow, Weapon::HushBow, Weapon::YewLongbow, Weapon::Count, Weapon::WatchCrossbow, Weapon::GateMusket, Weapon::ShepherdsSling, Weapon::CourierKnives, Weapon::Count, Weapon::Count};
/** One weapon of each family: the best known, or else the first in the table. */
Weapon OneOf(Style s)
{
	const Weapon known = kOne[static_cast<int>(s) - 1];
	if (known != Weapon::Count) { return known; }
	for (int i = 0; i < kWeapons; ++i) { if (GetRanged(static_cast<Weapon>(i)).style == s) { return static_cast<Weapon>(i); } }
	return Weapon::Count;
}
struct Outline { std::array<Vec3, 7> at; };
Outline Shape_(const Body& b)
{
	Outline o; const Mat3 back = Mat3::From({0.f, -b.pose.yaw, 0.f});
	const Joint all[] = {Joint::HandL, Joint::HandR, Joint::Chest, Joint::Head, Joint::FootL, Joint::FootR};
	for (size_t i = 0; i < 6; ++i) { o.at[i] = back.Apply(b.anim.World(all[i]).pos - b.pose.pos); }
	o.at[6] = back.Apply(b.anim.World(Joint::Grip).m.x) * 40.f;
	return o;
}
float Apart(const Outline& a, const Outline& b) { float s = 0.f; for (size_t i = 0; i < 7; ++i) { s += Dist(a.at[i], b.at[i]); } return s; }

void Models_()
{
	// Every weapon that shoots has a body of its own, and no two families fill the same space.
	std::map<int, Vec3> size;
	std::vector<std::pair<Weapon, Vec3>> all;
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		if (!IsRanged(w)) { continue; }
		Vec3 lo{1e9f, 1e9f, 1e9f}, hi = lo * -1.f; int tris = 0; float ink = 0.f;
		for (const MeshPart& m : GetGear(static_cast<Gear>(i)).parts) { tris += static_cast<int>(m.idx.size() / 3); ink += static_cast<float>(m.mat) * static_cast<float>(m.idx.size()); for (const Vec3& v : m.pos) { lo = {std::min(lo.x, v.x), std::min(lo.y, v.y), std::min(lo.z, v.z)}; hi = {std::max(hi.x, v.x), std::max(hi.y, v.y), std::max(hi.z, v.z)}; } }
		CHECKM(tris > 300 && tris < 20000, "%s has %d triangles", GetWeapon(w).name, tris);
		const Vec3 box = hi - lo;
		for (const auto& [other, seen] : all) { CHECKM(Len(seen - (box + Vec3(ink * 1e-4f, 0.f, 0.f))) > 0.01f, "%s is %s again", GetWeapon(w).name, GetWeapon(other).name); }
		all.push_back({w, box + Vec3(ink * 1e-4f, 0.f, 0.f)});
		size.try_emplace(static_cast<int>(GetRanged(w).style), box);
	}
	CHECKM(all.size() == 44 && size.size() == static_cast<size_t>(kStyles - 1), "%zu weapons in %zu families", all.size(), size.size());
	for (const auto& [a, x] : size) { for (const auto& [b, y] : size) { if (a < b) { CHECKM(Len(x - y) > 7.f, "%s and %s have the same outline", StyleName(static_cast<Style>(a)), StyleName(static_cast<Style>(b))); } } }
	for (const Gear g : {Gear::Arrow, Gear::Bolt, Gear::Dart, Gear::Pebble, Gear::Ramrod, Gear::Quiver, Gear::BoltCase, Gear::ShotPouch}) { CHECKM(GetGear(g).Triangles() > 30, "gear %d is empty", static_cast<int>(g)); }
	for (int a = 1; a < static_cast<int>(Ammo::Count); ++a) { CHECKM(FlightOf(static_cast<Ammo>(a), Weapon::Count) != Gear::None, "%s flies unseen", GetAmmo(static_cast<Ammo>(a)).name); }
}

void Postures()
{
	std::map<int, Outline> aims, hands;
	std::map<int, std::pair<Vec3, Mat3>> stowed;
	for (int k = 1; k < kStyles; ++k)
	{
		const Style s = static_cast<Style>(k);
		const Weapon w = OneOf(s);
		const RangedDef& d = GetRanged(w);
		Stage r;
		r.Place(); r.Own(w); r.For(0.8f);
		// On her back or belt first, and not in her hand.
		const Model* kept = r.Of(static_cast<Gear>(w));
		CHECKM(kept && r.Ren().main != static_cast<Gear>(w), "%s is not carried", GetWeapon(w).name);
		if (kept) { stowed[k] = {kept->pos - r.At(Joint::Pelvis), Mat3::From(kept->rot)}; CHECKM(Dist2D(kept->pos, r.At(Joint::Pelvis)) < 75.f, "%s floats %.0f cm away", GetWeapon(w).name, Dist2D(kept->pos, r.At(Joint::Pelvis))); }
		r.p.ranged = true; r.Step(); r.p.ranged = false; r.For(0.8f);
		CHECKM(r.Ren().main == static_cast<Gear>(w) && !((s == Style::Bow || s == Style::Longbow) && r.Of(static_cast<Gear>(w))), "%s is not in her hand", GetWeapon(w).name);
		hands[k] = Shape_(r.Ren());
		// Along the line of sight, level, up and down, however she stands to it.
		for (const float pitch : {0.f, 28.f, -28.f})
		{
			r.p.guard = true; r.p.lightHeld = r.p.light = Pulls(d.style); r.g.lens.pitch = pitch; r.Step(); r.p.light = false;
			for (float t = 0.f; t < d.draw + 1.2f; t += kStep) { r.g.lens.pitch = pitch; r.Step(); }
			const Body& b = r.Ren();
			const Vec3 look = YawDir(r.d.hero.yaw) * std::cos(pitch * kDeg) + Vec3(0.f, 0.f, std::sin(pitch * kDeg)), line = b.anim.World(Joint::Grip).m.x;
			CHECKM(r.d.hero.act == Act::Aim && b.pose.aim.up > 0.99f, "%s act %d", GetWeapon(w).name, static_cast<int>(r.d.hero.act));
			if (s != Style::Sling && s != Style::Thrown && s != Style::Chakram)
			{
				const float off = std::acos(Clamp(Dot(line, look), -1.f, 1.f)) / kDeg;
				CHECKM(off < 5.f, "%s points %.1f degrees past the mark at %.0f", GetWeapon(w).name, off, pitch);
			}
			if (s == Style::Crossbow || s == Style::Musket || s == Style::Tube)
			{
				const Frame3 grip = b.anim.World(Joint::Grip); const Vec3 h = b.anim.World(Joint::HandL).Apply({-4.f, 0.f, -8.f}) - grip.pos;
				CHECKM(Len(h - line * Dot(h, line)) < 9.f && Dot(h, line) > 8.f, "%s: left hand %.1f cm off the barrel", GetWeapon(w).name, Len(h - line * Dot(h, line)));
			}
			if (pitch == 0.f) { aims[k] = Shape_(b); }
			r.p.lightHeld = false; r.p.guard = false; r.For(1.2f);
			r.g.prog.quiver.undone[static_cast<int>(w)] = 0;
		}
	}
	const auto Closest = [](const std::map<int, Outline>& of, const char* what, float least)
	{
		float best = 1e9f; int i = 0, j = 0;
		for (const auto& [a, x] : of) { for (const auto& [b, y] : of) { if (a < b && Apart(x, y) < best) { best = Apart(x, y); i = a; j = b; } } }
		std::printf("  %s: closest are %s and %s, %.0f cm over seven points\n", what, StyleName(static_cast<Style>(i)), StyleName(static_cast<Style>(j)), best);
		CHECKM(best > least, "%s and %s look alike %s", StyleName(static_cast<Style>(i)), StyleName(static_cast<Style>(j)), what);
	};
	Closest(aims, "aimed", 45.f); Closest(hands, "in the hand", 30.f);
	for (const auto& [a, x] : stowed) { for (const auto& [b, y] : stowed) { if (a < b) { const float d = Dist(x.first, y.first) + 40.f * Dist(x.second.x, y.second.x) + 40.f * Dist(x.second.y, y.second.y); CHECKM(d > 5.f, "%s and %s hang in the same place (%.0f)", StyleName(static_cast<Style>(a)), StyleName(static_cast<Style>(b)), d); } } }
}

void Strings()
{
	for (const Weapon w : {Weapon::StreetShortbow, Weapon::HushBow, Weapon::YewLongbow})
	{
		Stage r;
		r.Place(); r.Own(w); r.For(0.5f);
		r.p.ranged = true; r.Step(); r.p.ranged = false; r.For(0.6f);
		const auto Depth = [&] { const Body& b = r.Ren(); CHECK(b.rein[0].p.size() == 2 && b.rein[1].p.size() == 2); return b.rein[0].p.size() < 2 ? 0.f : Dot(b.rein[0].p[1] - b.anim.World(Joint::Grip).pos, b.anim.World(Joint::Grip).m.x); };
		const float rest = Depth();
		r.p.guard = true; r.For(0.7f); r.p.light = r.p.lightHeld = true; r.Step(); r.p.light = false; r.For(GetRanged(w).draw + 0.4f);
		const float full = Depth();
		std::printf("  %s: string %.0f cm behind the grip at rest, %.0f at a full pull\n", GetWeapon(w).name, -rest, -full);
		CHECKM(full < rest - 18.f, "%s: the string does not follow her fingers", GetWeapon(w).name);
		CHECK(Dist(r.Ren().rein[0].p[1], r.At(Joint::HandR)) < 14.f && r.Of(Gear::Arrow, 200.f));
		r.Fire(w);
		// The arrow that flies is the arrow that was on the string.
		const Shot* s = nullptr; for (const Shot& q : r.d.shots) { if (q.hero) { s = &q; } }
		CHECK(s != nullptr);
		if (s) { bool shown = false; for (const Model& m : r.cast.models) { shown |= m.gear && m.mesh == static_cast<int>(Gear::Arrow) && Dist(m.pos, s->pos) < 90.f; } CHECKM(shown, "%s: nothing in the air", GetWeapon(w).name); }
		// The limbs throw the string forward, and it trembles for a moment before it stands still.
		r.For(0.35f);
		CHECKM(std::fabs(Depth() - rest) < 1.f, "%s: the string stays back", GetWeapon(w).name);
	}
	// A longbow pulls further than a shortbow, and that can be seen.
	const auto Reach = [](Weapon w) { Stage r; r.Place(); r.Own(w); r.Aim(w); return Dist(r.At(Joint::HandL), r.At(Joint::HandR)); };
	const float small = Reach(Weapon::StreetShortbow), large = Reach(Weapon::YewLongbow);
	CHECKM(large > small + 18.f, "%.0f and %.0f cm between the hands", small, large);
}

void Things()
{
	// A knife that hit the ground stands in it, and leaves her hand empty when it was the last.
	Stage r;
	r.Place(); r.Own(Weapon::CourierKnives, 1); r.For(0.3f);
	r.p.ranged = true; r.Step(); r.p.ranged = false; r.For(0.5f);
	CHECK(r.Ren().main == static_cast<Gear>(Weapon::CourierKnives));
	r.p.guard = true; for (int i = 0; i < 40; ++i) { r.g.lens.pitch = -24.f; r.Step(); }
	r.p.light = true; r.Step(); r.p.light = false; for (int i = 0; i < 70; ++i) { r.g.lens.pitch = -24.f; r.Step(); }
	CHECKM(r.d.lodged.size() == 1 && r.g.prog.quiver.Of(Ammo::Knife) == 0 && r.Ren().main == Gear::None, "%zu in the ground, %d left", r.d.lodged.size(), r.g.prog.quiver.Of(Ammo::Knife));
	if (!r.d.lodged.empty()) { const Vec3 at = r.d.lodged[0].pos; bool shown = false; for (const Model& m : r.cast.models) { shown |= m.gear && m.mesh == static_cast<int>(FlightOf(Ammo::Knife, Weapon::CourierKnives)) && Dist(m.pos, at) < 40.f; } CHECKM(shown, "%s", "no knife where it landed"); }

	// The bolt lies on the rail when the crossbow is wound, and not before.
	Stage c;
	c.Place(); c.Own(Weapon::WatchCrossbow); c.Aim(Weapon::WatchCrossbow);
	CHECK(c.Of(Gear::Bolt, 160.f));
	const float wound = Dist(c.Ren().rein[0].p[1], c.At(Joint::Grip));
	c.Fire(Weapon::WatchCrossbow); c.For(0.25f);
	const float slack = Dist(c.Ren().rein[0].p[1], c.At(Joint::Grip));
	CHECKM(!c.Of(Gear::Bolt, 160.f) && slack > wound + 8.f, "string %.0f cm from her hand wound, %.0f after", wound, slack);
	// Loading takes her through every stage, and the rod is out only while she rams.
	Stage m;
	m.Place(); m.Own(Weapon::GateMusket); m.Aim(Weapon::GateMusket); m.Fire(Weapon::GateMusket); m.For(0.7f); m.p.guard = false;
	m.p.reload = true; m.Step(); m.p.reload = false;
	std::map<int, Outline> steps; bool rod[4] = {};
	for (int i = 0; i < 600 && (m.d.hero.act == Act::Reload || i < 5); ++i)
	{
		m.Step();
		const int part = m.d.hero.aim.part;
		if (m.d.hero.act != Act::Reload) { break; }
		rod[part] |= m.Of(Gear::Ramrod, 200.f) != nullptr;
		if (m.d.hero.aim.load > m.d.hero.aim.span * 0.5f && !steps.count(part)) { steps[part] = Shape_(m.Ren()); }
	}
	CHECKM(steps.size() == 4 && rod[2] && !rod[0] && !rod[3], "%zu stages, rod %d %d %d %d", steps.size(), rod[0], rod[1], rod[2], rod[3]);
	for (const auto& [a, x] : steps) { for (const auto& [b, y] : steps) { if (a < b) { CHECKM(Apart(x, y) > 9.f, "stages %d and %d look alike (%.0f)", a, b, Apart(x, y)); } } }
	for (const char* id : {"report", "powder", "ball", "ram", "ready"}) { bool some = false; for (const int h : m.heard) { some |= h == FindSound(id); } CHECKM(some, "%s was not heard", id); }
	// Each family looks closer in its own way, and lets go of it again.
	{
		std::map<Style, float> seen;
		for (int i = 1; i < kStyles; ++i) { const Style st = static_cast<Style>(i); Stage v; v.Place(); v.Own(OneOf(st)); v.For(0.5f); const float wide = v.g.lens.fov; v.Aim(OneOf(st)); seen[st] = v.g.lens.fov / wide; v.p = {}; v.For(1.5f); CHECKM(std::fabs(v.g.lens.fov - wide) < 1.f, "%s stays close", StyleName(st)); }
		CHECKM(seen[Style::Longbow] < seen[Style::Musket] && seen[Style::Musket] < seen[Style::Crossbow] && seen[Style::Crossbow] < seen[Style::Bow] && seen[Style::Bow] < seen[Style::Shortbow] && seen[Style::Shortbow] < seen[Style::Thrown] && seen[Style::Thrown] < 0.95f, "longbow %.2f, musket %.2f, crossbow %.2f, bow %.2f, shortbow %.2f, knives %.2f",
			static_cast<double>(seen[Style::Longbow]), static_cast<double>(seen[Style::Musket]), static_cast<double>(seen[Style::Crossbow]), static_cast<double>(seen[Style::Bow]), static_cast<double>(seen[Style::Shortbow]), static_cast<double>(seen[Style::Thrown]));
	}
	// The rod goes down the bore, on foot and in the saddle, and her hand goes with it.
	for (int n = 0; n < 4; ++n)
	{
		const Weapon g = n == 0 ? Weapon::GateMusket : n == 1 ? Weapon::RainBell : Weapon::RoadCarbine;
		Vec3 lo{1e9f, 1e9f, 1e9f}, hi = -lo;
		for (const MeshPart& part : GetGear(static_cast<Gear>(g)).parts) { for (const Vec3& v : part.pos) { hi.x = std::max(hi.x, v.x); } }
		for (const MeshPart& part : GetGear(static_cast<Gear>(g)).parts) { for (const Vec3& v : part.pos) { if (v.x > hi.x - 0.5f) { lo.y = std::min(lo.y, v.y); hi.y = std::max(hi.y, v.y); lo.z = std::min(lo.z, v.z); hi.z = std::max(hi.z, v.z); } } }
		const Vec3 bore{0.f, (lo.y + hi.y) * 0.5f, (lo.z + hi.z) * 0.5f};
		Stage k;
		k.Place(n == 3 ? 90.f : 0.f); k.Own(g); if (n == 3) { k.Ride(); CHECK(k.g.stride.Riding()); }
		k.Aim(g); k.Fire(g); k.For(0.7f); k.p.guard = false; k.p.reload = true; k.Step(); k.p.reload = false;
		float beside = 0.f, off = 0.f, top = -1e9f, low = 1e9f;
		for (int i = 0; i < 900 && k.d.hero.act == Act::Reload; ++i)
		{
			k.Step();
			const Model* q = k.Of(Gear::Ramrod, 320.f);
			if (!q || k.d.hero.aim.part != 2 || k.d.hero.aim.load < k.d.hero.aim.span * 0.2f) { continue; }
			const Frame3 gun = k.Ren().anim.World(Joint::Grip);
			const Vec3 at = gun.m.Inv(q->pos - gun.pos) * (1.f / k.Ren().anim.scale) - bore;
			beside = std::max(beside, Len(Vec3(0.f, at.y, at.z))); top = std::max(top, at.x); low = std::min(low, at.x);
			off = std::max(off, Dist(q->pos, k.Ren().anim.World(Joint::HandR).Apply({-3.f, 0.f, -9.f})));
		}
		CHECKM(beside < 0.5f && off < 5.f && low > hi.x && top > low + 5.f, "%s: rod %.1f cm beside the bore, %.1f from her fingers, moved %.0f cm", GetWeapon(g).name, beside, off, top - low);
	}
	// The stone leaves the cradle with the throw.
	Stage s;
	s.Place(); s.Own(Weapon::ShepherdsSling); s.Aim(Weapon::ShepherdsSling);
	CHECK(s.Of(Gear::Pebble, 160.f));
	s.Fire(Weapon::ShepherdsSling); s.For(0.2f); CHECK(!s.Of(Gear::Pebble, 160.f));
	s.For(0.5f); CHECK(s.Of(Gear::Pebble, 160.f));
	// A disc comes back to a hand that is empty until then.
	const Weapon wheel = OneOf(Style::Chakram);
	Stage w;
	w.Place(); w.Own(wheel); w.Aim(wheel); w.Fire(wheel); w.For(0.2f);
	CHECK(w.Ren().main == Gear::None && w.d.hero.aim.away > 0.f);
	w.For(3.f);
	CHECK(w.Ren().main == static_cast<Gear>(wheel) && w.count[Ev::Pick] == 1);
}

void Saddle()
{
	Stage r;
	r.Place(90.f); r.Own(Weapon::StreetShortbow, 12); r.For(0.3f);
	r.Ride();
	CHECK(r.g.stride.Riding());
	r.Aim(Weapon::StreetShortbow);
	// She turns above the waist as far as a body does, and the arrow points where she looks.
	for (const float side : {-85.f, 0.f, 60.f})
	{
		for (int i = 0; i < 60; ++i) { r.g.lens.yaw = r.g.stride.yaw + side; r.g.lens.pitch = 0.f; r.Step(); }
		const Body& b = r.Ren();
		const Vec3 look = YawDir(r.d.hero.yaw), line = b.anim.World(Joint::Grip).m.x;
		const float off = std::acos(Clamp(Dot(line, look), -1.f, 1.f)) / kDeg, seat = Dist(r.At(Joint::Pelvis), r.g.stride.pos + Vec3(0.f, 0.f, 150.f));
		CHECKM(r.d.hero.act == Act::Aim && off < 6.f, "looking %.0f off the horse's course the arrow is %.1f degrees out", side, off);
		CHECKM(seat < 70.f && Dist(b.anim.World(Joint::HandL).pos, r.At(Joint::Chest)) < 85.f, "%s", "she leaves the saddle or her arm");
	}
	// Both reins lie on the neck meanwhile.
	const Body* horse = r.cast.Find(Cast::kSteedKey);
	CHECK(horse != nullptr);
	if (horse && !horse->rein[0].p.empty()) { CHECKM(Dist(horse->rein[0].p.back(), r.At(Joint::HandL)) > 25.f, "%s", "a rein is tied to her bow"); }
}

void Smoke()
{
	const auto Shot_ = [](bool soft, float& flash, float& brightest, float& lasts, Vec3& moved)
	{
		Stage r;
		r.fx.softFlash = soft;
		r.Place(); r.Own(Weapon::GateMusket); r.Aim(Weapon::GateMusket); r.For(0.4f);
		const Vec3 eye = r.g.lens.eye;
		r.Fire(Weapon::GateMusket);
		Vec3 at; flash = r.fx.Flash(at);
		CHECKM(Dist(at, r.At(Joint::Chest)) < 260.f, "the light is %.0f cm away", Dist(at, r.At(Joint::Chest)));
		r.fx.Build(eye, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, r.g);
		brightest = 0.f; for (const FxVertex& v : r.fx.quads[0]) { if (Dist(v.p, at) < 160.f) { brightest = std::max(brightest, (v.c.r + v.c.g + v.c.b) * v.c.a); } }
		const auto Middle = [&](size_t& n) { r.g.tracks.clear(); r.fx.Build(eye, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, r.g); Vec3 sum; n = 0; for (const FxVertex& v : r.fx.quads[2]) { if (Dist(v.p, at) < 900.f) { sum += v.p; ++n; } } return n ? sum * (1.f / static_cast<float>(n)) : Vec3(); };
		size_t n = 0; r.For(0.7f); const Vec3 first = Middle(n);
		CHECKM(n > 60, "%zu corners of smoke", n);
		r.For(1.1f); const Vec3 later = Middle(n); moved = later - first;
		lasts = 1.8f; while (n > 0 && lasts < 9.f) { r.For(0.1f); lasts += 0.1f; Middle(n); }
	};
	float flash = 0.f, bright = 0.f, lasts = 0.f, softFlash = 0.f, softBright = 0.f, softLasts = 0.f; Vec3 moved, softMoved;
	Shot_(false, flash, bright, lasts, moved); Shot_(true, softFlash, softBright, softLasts, softMoved);
	std::printf("  musket: light %.2f, or %.2f with reduced flashes. Smoke hangs %.1f s and drifts %.0f cm in a second\n", flash, softFlash, lasts, Len2D(moved));
	CHECK(flash > 0.6f && softFlash < flash * 0.3f && softBright < bright * 0.5f);
	CHECK(lasts > 2.f && lasts < 6.f && softLasts > 2.f && Len2D(moved) > 25.f);
	// A bow gives none of it.
	Stage b;
	b.Place(); b.Own(Weapon::YewLongbow); b.Aim(Weapon::YewLongbow); b.Fire(Weapon::YewLongbow);
	Vec3 at; CHECK(b.fx.Flash(at) == 0.f);
}

void Soldier()
{
	Stage r;
	r.Place();
	const int id = r.d.AddFoe(Foe::Musketeer, r.g.stride.pos + Vec3(1500.f, 0.f, 0.f), 180.f, -1);
	r.For(0.4f);
	const Body* b = r.cast.Find(Cast::kFoeKey + id);
	CHECKM(b && b->look == Look::Watchman && b->main == Gear::GateMusket, "%s", "a musketeer carries no musket");
	const Outline post = Shape_(*b);
	r.d.Find(id)->aware = true;
	bool aimed = false, fired = false, loads = false; float off = 180.f, least = 1e9f; int seen = 0, warned = 0; size_t smoke = 0;
	for (int i = 0; i < 900 && !(fired && loads); ++i)
	{
		r.Step(); b = r.cast.Find(Cast::kFoeKey + id);
		const Fighter& f = *r.d.Find(id);
		if (f.act == Act::Attack && f.t > 0.5f && f.t < f.mv->FirstHit())
		{
			aimed = true; least = std::min(least, Apart(post, Shape_(*b)));
			const Vec3 to = Norm(r.d.hero.pos + Vec3(0.f, 0.f, 100.f) - b->anim.World(Joint::Grip).pos);
			if (f.t > 1.2f) { off = std::acos(Clamp(Dot(b->anim.World(Joint::Grip).m.x, to), -1.f, 1.f)) / kDeg; }
			// The match can be seen from where she stands, before the shot.
			r.fx.Build(r.g.lens.eye, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, r.g);
			++warned; bool match = false; for (const FxVertex& v : r.fx.quads[0]) { match |= Dist(v.p, f.pos + Vec3(0.f, 0.f, 145.f)) < 90.f; } seen += match;
		}
		if (f.spent && !fired) { fired = true; r.For(0.5f); r.fx.Build(r.g.lens.eye, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, r.g); smoke = r.fx.quads[2].size(); }
		loads |= f.act == Act::Reload && b->pose.act == Act::Reload && b->pose.aim.stage == 2;
	}
	std::printf("  soldier: barrel %.1f degrees off her chest, match seen in %d of %d frames, %zu corners of smoke\n", off, seen, warned, smoke);
	CHECK(aimed && fired && loads && off < 8.f && least > 60.f && warned > 20 && seen == warned && smoke > 40);
	r.For(1.4f);
	bool shot = false, powder = false; for (const int h : r.heard) { shot |= h == FindSound("report"); powder |= h == FindSound("ram"); }
	CHECK(shot && powder);
}
} // namespace

int main()
{
	Models_(); Postures(); Strings(); Things(); Saddle(); Smoke(); Soldier();
	return Done("drawn");
}
