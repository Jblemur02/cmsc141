// Bows, guns and thrown weapons after the first eight: every scene with and without what the weapon does. See arms.h and far.h.
#include "far.h"
#include "ab/Gear.h"
using namespace ab;
using namespace far;

namespace
{
using Scene = std::function<float(Yard&)>;
int gScenes = 0;
bool gTold[kWeapons] = {};
bool gModded[kWeapons] = {};      // its own modifier has made a difference in one of its scenes
/** The same scene twice. The art gives at least `least` more than the weapon does without it, shows that it is ready, and goes off. */
Pair<float> Art(Weapon w, const char* what, float least, const Scene& scene, bool cue = true)
{
	int offs = 0, cues = 0, best = 0;
	Pair<float> r;
	{ const Mute quiet(w); Yard y(w); r.off = scene(y); CHECKM(y.Beats(Beat::Ready) == 0 && y.Offs() == 0, "%s is not muted", GetArm(w).name); }
	{ Yard y(w); r.on = scene(y); offs = y.Offs(); cues = y.Beats(Beat::Ready); best = y.Best(); }
	std::printf("  %-16s %-52s %8.2f without %8.2f   ready %d, off %d, trial %d\n", GetArm(w).name, what, r.on, r.off, cues, offs, best);
	CHECKM(r.on >= r.off + least, "%s: %s %.2f, without its art %.2f", GetArm(w).name, what, r.on, r.off);
	CHECKM(offs > 0, "%s never goes off: %s", GetArm(w).name, what);
	CHECKM(!cue || cues > 0, "%s shows nothing beforehand: %s", GetArm(w).name, what);
	++gScenes; gTold[static_cast<int>(w)] = true;
	// Honed to the last rank it is the same art, and with the modifier that speaks of the art it is more of it.
	{ Wardrobe best_; best_.edge[static_cast<int>(w)] = static_cast<int8_t>(kTopRank); Yard y(w); y.d.gear = &best_; const float v = scene(y); y.d.gear = nullptr; CHECKM(v >= r.off + least && y.Offs() > 0, "%s: %s %.2f when honed", GetArm(w).name, what, v); }
	for (int m = 0; m < 2; ++m)
	{
		if (GetWeapon(w).mods[m].effect != ModEffect::Sign) { continue; }
		Yard y(w); y.d.hero.masteryDone[static_cast<int>(w)] = true; y.d.hero.modifier[static_cast<int>(w)] = m + 1;
		const float v = scene(y);
		CHECKM(v >= r.off + least && y.Offs() > 0, "%s: %s %.2f with %s", GetArm(w).name, what, v, GetWeapon(w).mods[m].name);
		if (std::fabs(v - r.on) > 0.01f || y.Offs() != offs) { gModded[static_cast<int>(w)] = true; }
	}
	return r;
}
/** The same with something that must not happen. */
void Not(Weapon w, const char* what, const Scene& scene)
{
	Yard y(w);
	const float v = scene(y);
	CHECKM(v <= 0.001f && y.Offs() == 0, "%s should not: %s (%.2f, off %d)", GetArm(w).name, what, v, y.Offs());
	++gScenes;
}

/** What its own modifier says, for those whose scenes above do not measure it: the same twice, without and with it. */
void More(Weapon w, const char* what, float share, const Scene& scene)
{
	float v[2] = {};
	for (int m = 0; m < 2; ++m) { Yard y(w); y.d.hero.masteryDone[static_cast<int>(w)] = true; y.d.hero.modifier[static_cast<int>(w)] = m; v[m] = scene(y); }
	const Modifier& mod = GetWeapon(w).mods[0];
	std::printf("  %-16s %-52s %8.2f without %8.2f   %s\n", GetArm(w).name, what, v[1], v[0], mod.name);
	CHECKM(mod.effect == ModEffect::Sign && v[1] >= v[0] * (1.f + share) + 0.01f, "%s: %s %.2f, without %s %.2f", GetArm(w).name, what, v[1], mod.name, v[0]);
	gModded[static_cast<int>(w)] = true;
}
void Shortbows()
{
	Art(Weapon::RoofSparrow, "harm from a quick shot after a roll, at 24 m", 10.f, [](Yard& y) {
		const int id = Post(y, Foe::Halberdier, 2400.f); Still(y, id);
		y.in.aim = true; y.Run(0.4f); y.Dodge({0.f, 1.f, 0.f}, 0.5f); PointAt(y, id); Snatch(y, 0.36f, 1.4f);
		return y.Lost(id);
	});
	Not(Weapon::RoofSparrow, "a shot long after the roll", [](Yard& y) { const int id = Post(y, Foe::Halberdier, 1400.f); y.Dodge({0.f, 1.f, 0.f}, 2.2f); y.log.clear(); PointAt(y, id); Snatch(y, 0.36f, 1.f); return 0.f; });

	const auto Wick = [](Yard& y, bool steady) {
		const int id = Post(y, Foe::Halberdier, 1300.f); Still(y, id);
		PointAt(y, Vec3(650.f, 0.f, 0.f)); Shoot(y, steady ? 1.4f : 0.f, 0.5f);
		PointAt(y, id); Shoot(y, 0.f, 0.6f);
		return y.Of(id).burn;
	};
	Art(Weapon::Wicklighter, "seconds he burns, shot through the first arrow's wick", 2.f, [&](Yard& y) { return Wick(y, true); });
	Art(Weapon::Wicklighter, "a brazier of the world lights it as well", 2.f, [&](Yard& y) {
		StandIn w; w.Add("flame", {600.f, 0.f, 100.f}); y.d.things = &w; const int id = Post(y, Foe::Halberdier, 1300.f); Still(y, id); PointAt(y, id); Shoot(y, 0.f, 0.6f); y.d.things = nullptr; return y.Of(id).burn; }, false);
	Art(Weapon::Wicklighter, "and a lit arrow lights the next signal", 1.f, [&](Yard& y) {
		StandIn w; w.Add("flame", {600.f, 0.f, 100.f}); w.Add("flame", {1500.f, 0.f, 60.f}); y.d.things = &w; y.world.boxes.push_back({{1500.f, -200.f, 0.f}, {1540.f, 200.f, 300.f}}); PointAt(y, Vec3(1500.f, 0.f, 60.f)); Shoot(y, 0.f, 1.f); y.d.things = nullptr; return static_cast<float>(w.used.size()); }, false);

	const auto Phrase = [](Yard& y, float second, float third) {
		const int id = Post(y, Foe::Chanter, 900.f, 0.f); Still(y, id);
		Shoot(y, 0.1f, 0.f, id); Shoot(y, second, 0.f, id); Shoot(y, third, 0.35f, id);
		return y.Of(id).unarmed;
	};
	Art(Weapon::ChoirString, "seconds a chanter is silent after the third in time", 1.5f, [&](Yard& y) { return Phrase(y, 0.1f, 0.1f); });
	Not(Weapon::ChoirString, "three arrows out of time", [&](Yard& y) { return Phrase(y, 0.1f, 0.75f); });

	const auto Pool = [](Yard& y, bool water) {
		Shore s; if (!water) { s.from = 1e9f; } y.d.Bind(&y.book, &s);
		const int id = Post(y, Foe::Watchman, 2200.f); Still(y, id);
		PointAt(y, Vec3(1290.f, 0.f, 0.f)); Shoot(y, 0.8f, 1.f);
		return y.Of(id).mark;
	};
	Art(Weapon::Kingfisher, "seconds he is marked by an arrow into his picture", 8.f, [&](Yard& y) { return Pool(y, true); });
	Not(Weapon::Kingfisher, "an arrow into dry ground", [&](Yard& y) { return Pool(y, false); });
	Art(Weapon::Kingfisher, "a pool that the world names does as well", 8.f, [&](Yard& y) {
		StandIn w; w.Add("reflection", {1290.f, 0.f, 0.f}); y.d.things = &w; const int id = Post(y, Foe::Watchman, 2200.f); Still(y, id); PointAt(y, Vec3(1290.f, 0.f, 0.f)); Shoot(y, 0.8f, 1.f); y.d.things = nullptr; return y.Of(id).mark; });

	const auto Leap = [](Yard& y, bool top) {
		const int id = Post(y, Foe::Halberdier, 2400.f); Still(y, id);
		PointAt(y, id); y.in.aim = true; y.Run(0.4f); y.Jump();
		float was = y.vz;
		for (int i = 0; i < 200 && (top ? y.vz > 0.f : y.vz > was * 0.75f); ++i) { PointAt(y, id); y.Tick(); }
		y.in.loose = true; for (int i = 0; i < 16; ++i) { PointAt(y, id); y.Tick(); }
		y.in.loose = false; y.Run(1.2f);
		return y.Lost(id);
	};
	Art(Weapon::Ternwing, "harm from the top of a jump, at 24 m", 7.f, [&](Yard& y) { return Leap(y, true); });
	Not(Weapon::Ternwing, "a shot from the ground", [](Yard& y) { const int id = Post(y, Foe::Halberdier, 900.f); PointAt(y, id); Shoot(y, 0.f, 0.5f); return 0.f; });
}

void Longbows()
{
	const auto Tree = [](Yard& y, bool trunk, bool wood) {
		if (trunk) { y.world.walls.push_back({{0.f, 130.f, 0.f}, 50.f}); }
		if (wood) { y.world.boxes.push_back({{1160.f, -300.f, 0.f}, {1200.f, 300.f, 300.f}}); }
		const int id = Post(y, Foe::Watchman, 1000.f); Still(y, id); PointAt(y, id); Shoot(y, 0.2f, 0.4f);
		return y.Of(id).pinned;
	};
	Art(Weapon::WidowPine, "seconds his cloak is nailed to the wood behind him", 4.f, [&](Yard& y) { return Tree(y, true, true); });
	Art(Weapon::WidowPine, "seconds his hem is nailed to the ground", 1.f, [&](Yard& y) { return Tree(y, true, false); });
	Not(Weapon::WidowPine, "a shot from the open", [&](Yard& y) { return Tree(y, false, true); });

	const auto Rain = [](Yard& y, float pitch) {
		const int id = Post(y, Foe::Halberdier, 1000.f); Still(y, id);
		y.in.aimYaw = 0.f; y.in.aimPitch = pitch; Shoot(y, 0.f, 3.5f);
		return y.Lost(id);
	};
	Art(Weapon::CinderKite, "harm from an arrow into the clouds over him", 20.f, [&](Yard& y) { return Rain(y, 60.f); });
	Not(Weapon::CinderKite, "a shot over his head", [&](Yard& y) { return Rain(y, 14.f); });

	const auto Wall = [](Yard& y, bool wall, float pitch) {
		if (wall) { y.world.boxes.push_back({{620.f, -260.f, 0.f}, {660.f, 260.f, 290.f}}); }
		const int id = Post(y, Foe::Watchman, 1000.f); Still(y, id); PointAt(y, id); y.in.aimPitch += pitch; Shoot(y, 0.1f, 1.8f);
		return y.Lost(id);
	};
	Art(Weapon::Updraft, "harm to somebody behind a parapet", 15.f, [&](Yard& y) { return Wall(y, true, 0.f); });
	Not(Weapon::Updraft, "nobody behind cover, and a shot over him", [&](Yard& y) { return Wall(y, false, 12.f); });
	Art(Weapon::Updraft, "a column of the world carries it over as well", 15.f, [&](Yard& y) {
		StandIn w; w.Add("wind", {500.f, 0.f, 150.f}); y.d.things = &w; const float v = Wall(y, true, 9.f); y.d.things = nullptr; return v; });

	const auto Nest = [](Yard& y, bool runs, bool half) {
		const int a = y.Put(Foe::Halberdier, 1500.f, 0.f), b = y.Put(Foe::Watchman, 1500.f, 420.f), c = y.Put(Foe::Watchman, 1500.f, -420.f);
		for (const int id : {b, c}) { y.Of(id).pinned = 30.f; }
		if (!runs) { Still(y, a); }
		if (half) { Snatch(y, 0.62f, 0.f, a); } else { Shoot(y, 0.f, 0.f, a); }
		float t = 0.f;
		for (int i = 0; i < 300; ++i) { y.Tick(); t += (y.Of(b).dazed > 0.f ? 1.f : 0.f) + (y.Of(c).dazed > 0.f ? 1.f : 0.f); }
		return t / 60.f;
	};
	Art(Weapon::RooksNest, "seconds his friends look round for the nest on him", 1.5f, [&](Yard& y) { return Nest(y, true, false); });
	Not(Weapon::RooksNest, "a man who stands still", [&](Yard& y) { return Nest(y, false, false); });
	{ Yard y(Weapon::RooksNest); const float t = Nest(y, true, true); CHECKM(t > 1.f && y.Lost(y.d.foes[0].id) <= 0.f && y.d.foes[0].reveal <= 0.f, "half a pull hangs it on him unhurt: %.1f s", t); }

	const auto Saved = [](Yard& y, bool rescue) {
		if (rescue) { Ally a; a.id = 1; a.pos = {600.f, 500.f, 0.f}; y.d.allies.push_back(a); }
		const int bad = y.Put(Foe::Watchman, 600.f, 400.f, true, false, 15.f), id = Post(y, Foe::Halberdier, 1200.f, -300.f);
		Still(y, id); y.Of(bad).pinned = 9.f; y.Run(0.2f); y.Of(id).act = Act::Free;
		PointAt(y, bad); Shoot(y, 0.f, 0.4f, bad); CHECK(y.Down(bad)); y.d.allies.clear();
		Shoot(y, 0.f, 0.f, id);
		float down = 0.f; for (int i = 0; i < 180; ++i) { y.Tick(); down += y.Of(id).act == Act::Reel ? 1.f / 60.f : 0.f; }
		return down;
	};
	Art(Weapon::FinalWitness, "seconds a pursuer lies there after a rescue", 1.5f, [&](Yard& y) { return Saved(y, true); });
	Not(Weapon::FinalWitness, "nobody was saved", [&](Yard& y) { return Saved(y, false); });
	Art(Weapon::FinalWitness, "a rescue that the world tells of counts too", 1.5f, [&](Yard& y) {
		StandIn w; w.Add("rescue", {100.f, 0.f, 0.f}); y.d.things = &w; y.Run(0.1f); w.things.clear(); const int id = Post(y, Foe::Halberdier, 900.f); Shoot(y, 0.f, 0.f, id);
		float down = 0.f; for (int i = 0; i < 180; ++i) { y.Tick(); down += y.Of(id).act == Act::Reel ? 1.f / 60.f : 0.f; } y.d.things = nullptr; return down; });
}

void Greatbows()
{
	const auto Roof = [](Yard& y, bool roof) {
		if (roof) { y.world.boxes.push_back({{900.f, -500.f, 330.f}, {2000.f, 500.f, 350.f}}); }
		y.d.raining = !roof;         // no sun, so that nobody has a shadow of his own
		const int id = Post(y, Foe::Slinger, 1500.f, 200.f), post = Post(y, Foe::Dummy, 1700.f); Still(y, id);
		PointAt(y, post); Shoot(y, 0.f, 1.f);
		return y.Of(id).reveal;
	};
	Art(Weapon::ShadeSeeker, "seconds he is seen under a roof the arrow flew into", 5.f, [&](Yard& y) { return Roof(y, true); });
	Not(Weapon::ShadeSeeker, "an open field without sun", [&](Yard& y) { return Roof(y, false); });

	const auto Signal = [](Yard& y, float pitch) {
		const int id = Post(y, Foe::Halberdier, 1500.f); Still(y, id);
		y.in.aimYaw = 0.f; y.in.aimPitch = pitch; Shoot(y, 0.f, 4.f);
		return y.Lost(id);
	};
	Art(Weapon::FarShore, "harm when the ferry answers", 40.f, [&](Yard& y) { return Signal(y, 45.f); });
	Not(Weapon::FarShore, "a shot that is no signal", [&](Yard& y) { return Signal(y, 14.f); });
	Art(Weapon::FarShore, "a pier of the world gets its ferry", 1.f, [&](Yard& y) {
		StandIn w; w.Add("pier", {4000.f, 0.f, 0.f}); y.d.things = &w; Signal(y, 45.f); y.d.things = nullptr; return static_cast<float>(w.used.size()); });
}

void Crossbows()
{
	const auto Hind = [](Yard& y, bool jump) {
		const int id = Post(y, Foe::Halberdier, 1200.f); Still(y, id);
		PointAt(y, id); y.in.aim = true; y.Run(0.4f);
		if (jump) { y.Jump(); y.Run(1.f); }
		PointAt(y, id); Shoot(y, 0.f, 0.5f);
		const float first = y.Lost(id);
		// The next one is aimed past his shoulder.
		PointAt(y, id); y.in.aimYaw += 5.f; Shoot(y, 0.f, 0.8f);
		return y.Of(id).reveal > 0.f ? y.Lost(id) - first : 0.f;
	};
	Art(Weapon::HindsLeap, "harm from a bolt past him that follows the ribbon", 10.f, [&](Yard& y) { return Hind(y, true); });
	Not(Weapon::HindsLeap, "a bolt from the ground", [&](Yard& y) { return Hind(y, false); });

	const auto Shield = [](Yard& y, Foe k) {
		Post(y, k, 700.f); const int next = Post(y, Foe::Watchman, 960.f, 60.f); PointAt(y, Vec3(700.f, 0.f, 90.f)); Shoot(y, 0.f, 0.6f);
		return y.Lost(next);
	};
	Art(Weapon::Broadside, "harm to the guard behind the shield", 15.f, [&](Yard& y) { return Shield(y, Foe::Bulwark); });
	Not(Weapon::Broadside, "a man without a shield", [&](Yard& y) { return Shield(y, Foe::Halberdier); });

	const auto Ice = [](Yard& y, int bolts) {
		const int id = Post(y, Foe::Watchman, 1300.f);
		for (int i = 0; i < bolts; ++i) { Shoot(y, 0.f, 0.35f, id); }
		return y.Of(id).pinned;
	};
	Art(Weapon::Hoarfang, "seconds he is rooted by a bolt into the cold", 5.f, [&](Yard& y) { return Ice(y, 2); });
	Not(Weapon::Hoarfang, "the first bolt alone", [&](Yard& y) { return Ice(y, 1); });
	{ Yard y(Weapon::Hoarfang); Ice(y, 2); const int id = y.d.foes[0].id; Shoot(y, 0.f, 0.4f, id); CHECKM(y.Of(id).pinned <= 0.f, "the first blow breaks the ice: %.1f", y.Of(id).pinned); }

	const auto Wash = [](Yard& y, bool wall) {
		if (wall) { y.world.boxes.push_back({{1000.f, -900.f, 0.f}, {1040.f, 900.f, 400.f}}); }
		const int id = Post(y, Foe::Watchman, 930.f, 180.f); y.Of(id).pinned = 0.f; Still(y, id);
		const Vec3 was = y.Of(id).pos; PointAt(y, wall ? Vec3(1000.f, 0.f, 120.f) : Vec3(900.f, -900.f, 300.f)); Shoot(y, 0.f, 0.8f);
		return Dist(was, y.Of(id).pos);
	};
	Art(Weapon::Oasis, "cm that he is washed off the wall", 100.f, [&](Yard& y) { return Wash(y, true); });
	Not(Weapon::Oasis, "a bolt that bursts far away", [&](Yard& y) { return Wash(y, false); });
	Art(Weapon::Oasis, "a cistern of the world does it from further away", 100.f, [&](Yard& y) {
		StandIn w; w.Add("cistern", {1000.f, -400.f, 120.f}); y.d.things = &w; y.world.boxes.push_back({{1000.f, -900.f, 0.f}, {1040.f, 900.f, 400.f}}); const int id = Post(y, Foe::Watchman, 930.f, 180.f); Still(y, id);
		const Vec3 was = y.Of(id).pos; PointAt(y, Vec3(1000.f, -400.f, 120.f)); Shoot(y, 0.f, 0.8f); y.d.things = nullptr; return Dist(was, y.Of(id).pos); });

	const auto Tie = [](Yard& y, bool rope) {
		const int id = Post(y, Foe::Watchman, 1100.f);
		y.in.aim = true; y.Run(0.3f); if (rope) { y.in.reload = true; y.Tick(); y.Run(0.2f); }
		Shoot(y, 0.f, 0.35f, id);
		return y.Of(id).pinned;
	};
	Art(Weapon::HighTension, "seconds he hangs on the tether", 2.5f, [&](Yard& y) { return Tie(y, true); });
	Not(Weapon::HighTension, "a plain bolt", [&](Yard& y) { return Tie(y, false); });
	Art(Weapon::HighTension, "a lift of the world is held", 1.f, [&](Yard& y) {
		StandIn w; w.Add("lift", {1000.f, 0.f, 120.f}); y.d.things = &w; y.world.boxes.push_back({{1000.f, -200.f, 0.f}, {1040.f, 200.f, 300.f}}); y.in.aim = true; y.Run(0.3f); y.in.reload = true; y.Tick(); y.Run(0.2f); PointAt(y, Vec3(1000.f, 0.f, 120.f)); Shoot(y, 0.f, 0.5f); y.d.things = nullptr; return static_cast<float>(w.used.size()); });
}

void Slings()
{
	const auto Pods = [](Yard& y, Foe k, float east) {
		const int id = y.Put(k, 900.f, 0.f); PointAt(y, Vec3(700.f, east, 0.f)); Shoot(y, 0.f, 0.f);
		float t = 0.f; for (int i = 0; i < 300; ++i) { y.Tick(); t += y.Of(id).dazed > 0.f ? 1.f / 60.f : 0.f; }
		return t;
	};
	Art(Weapon::NestThief, "seconds a hound is busy with the pods", 2.5f, [&](Yard& y) { return Pods(y, Foe::Hound, 700.f); });
	Not(Weapon::NestThief, "a soldier does not care for pods", [&](Yard& y) { return Pods(y, Foe::Watchman, 900.f); });
	Art(Weapon::NestThief, "seconds the birds slow a soldier in the pods", 0.5f, [](Yard& y) { const int id = Post(y, Foe::Watchman, 900.f); Still(y, id); PointAt(y, Vec3(860.f, 0.f, 0.f)); Shoot(y, 0.f, 0.6f); return y.Of(id).slow; }, false);

	const auto Ember = [](Yard& y, float north, float east) {
		const int a = Post(y, Foe::Watchman, 700.f), b = Post(y, Foe::Watchman, north, east); Still(y, a); Still(y, b); PointAt(y, a); Shoot(y, 0.f, 1.4f);
		return y.Of(b).burn;
	};
	Art(Weapon::CoalFinch, "seconds the next one burns by the hopping ember", 1.5f, [&](Yard& y) { return Ember(y, 1100.f, 80.f); });
	{ Yard y(Weapon::CoalFinch); CHECKM(Ember(y, 200.f, -700.f) <= 0.f, "an ember does not hop backwards"); }
	Art(Weapon::CoalFinch, "oil of the world catches", 1.f, [&](Yard& y) { StandIn w; w.Add("oil", {760.f, 0.f, 0.f}); y.d.things = &w; Ember(y, 1100.f, 80.f); y.d.things = nullptr; return std::min(static_cast<float>(w.used.size()), 1.f); });

	const auto Salt = [](Yard& y, Foe k) { const int id = Post(y, k, 900.f, 250.f); Still(y, id); PointAt(y, Vec3(900.f, 0.f, 0.f)); Shoot(y, 0.f, 0.5f); return y.Of(id).reveal; };
	Art(Weapon::SaltWind, "seconds a veiled one can be seen", 6.f, [&](Yard& y) { return Salt(y, Foe::Veiled); });
	Not(Weapon::SaltWind, "somebody of flesh and blood", [&](Yard& y) { return Salt(y, Foe::Watchman); });

	const auto Seed = [](Yard& y, bool miss) {
		const int id = Post(y, Foe::Watchman, 1100.f); if (miss) { PointAt(y, Vec3(600.f, 0.f, 0.f)); } else { PointAt(y, id); } Shoot(y, 0.f, 0.f, miss ? -1 : id);
		y.in.aim = false; y.Of(id).cool = 0.6f;
		float t = 0.f; for (int i = 0; i < 420; ++i) { y.d.hero.hp = 100.f; y.Tick(); t += y.Of(id).pinned > 0.f ? 1.f / 60.f : 0.f; }
		return t;
	};
	Art(Weapon::SeedVault, "seconds he is held by the vine of a seed that missed", 1.5f, [&](Yard& y) { return Seed(y, true); });
	{ Yard y(Weapon::SeedVault); CHECK(Seed(y, false) <= 0.f); }
	Art(Weapon::SeedVault, "marked soil of the world grows its vine", 1.f, [&](Yard& y) { StandIn w; w.Add("soil", {600.f, 0.f, 0.f}); y.d.things = &w; Seed(y, true); y.d.things = nullptr; return static_cast<float>(w.used.size()); }, false);

	const auto Gull = [](Yard& y, bool water) {
		Shore s; s.from = water ? 100.f : 1e9f; y.d.Bind(&y.book, &s);
		const int id = Post(y, Foe::Halberdier, 1500.f); Still(y, id); PointAt(y, Vec3(800.f, 0.f, 0.f)); Shoot(y, 0.f, 2.4f);
		return y.Lost(id);
	};
	Art(Weapon::GullsLuck, "harm from a stone skipped over water", 12.f, [&](Yard& y) { return Gull(y, true); });
	Not(Weapon::GullsLuck, "a stone into the dust", [&](Yard& y) { return Gull(y, false); });

	const auto Scout = [](Yard& y, bool into) {
		const int id = y.Put(Foe::Watchman, 1500.f, 600.f, false), hit = Post(y, Foe::Dummy, 700.f); y.Of(hit).aware = false; y.Of(id).yaw = 90.f; y.in.covered = true; y.in.seen = 0.f;
		if (into) { PointAt(y, Vec3(900.f, -300.f, 0.f)); } else { PointAt(y, hit); }
		Shoot(y, 0.f, 1.5f);
		return y.Of(id).mind == Mind::Calm ? 0.f : 1.f;
	};
	Art(Weapon::Minnow, "somebody goes to look for the wading scout", 1.f, [&](Yard& y) { return Scout(y, true); });
	Not(Weapon::Minnow, "a dart that hits something soft", [&](Yard& y) { return Scout(y, false); });
	{
		Yard y(Weapon::Minnow); StandIn w; w.Add("grass", {900.f, -300.f, 0.f}); y.d.things = &w; Scout(y, true); y.Run(4.f); y.d.things = nullptr;
		CHECKM(Dist2D(y.Mem().at, {900.f, -300.f, 0.f}) > 1200.f, "real reeds let the scout wade further: %.0f cm", Dist2D(y.Mem().at, {900.f, -300.f, 0.f}));
	}
}

void Knives()
{
	const auto Star = [](Yard& y) {
		const int a = y.Put(Foe::Watchman, 1500.f, 300.f, false), b = y.Put(Foe::Watchman, 1500.f, -300.f, false);
		for (const int id : {a, b}) { y.Of(id).yaw = 0.f; }
		y.in.covered = true; y.in.seen = 0.f;
		PointAt(y, Vec3(1000.f, 0.f, 0.f)); Shoot(y, 0.f, 0.8f);
		return (y.Of(a).mind != Mind::Calm ? 1.f : 0.f) + (y.Of(b).mind != Mind::Calm ? 1.f : 0.f);
	};
	{
		const auto r = Twice<float>(Weapon::GutterStar, Star);
		CHECKM(r.on == 1.f && r.off != 1.f, "one investigator: %.0f, without %.0f", r.on, r.off);
	}
	Art(Weapon::GutterStar, "seconds one of two who fight looks the wrong way", 1.5f, [](Yard& y) {
		const int a = y.Put(Foe::Watchman, 1000.f, 300.f), b = y.Put(Foe::Watchman, 1000.f, -300.f); PointAt(y, Vec3(900.f, 100.f, 0.f)); Shoot(y, 0.f, 0.f);
		float t = 0.f; bool both = false; for (int i = 0; i < 240; ++i) { y.Tick(); t += y.Of(a).dazed > 0.f || y.Of(b).dazed > 0.f ? 1.f / 60.f : 0.f; both = both || (y.Of(a).dazed > 0.f && y.Of(b).dazed > 0.f); } CHECK(!both); return t; });

	const auto Raft = [](Yard& y, bool water) {
		Shore s; if (!water) { s.from = 1e9f; } y.d.Bind(&y.book, &s);
		const int id = Post(y, Foe::Watchman, 1100.f); PointAt(y, Vec3(700.f, 0.f, 0.f)); Shoot(y, 0.f, 0.f); y.Of(id).cool = 1.f; y.in.aim = false;
		float t = 0.f; for (int i = 0; i < 300; ++i) { y.d.hero.hp = 100.f; y.Tick(); t = std::max(t, y.Of(id).mark); }
		return t;
	};
	Art(Weapon::Flotsam, "seconds he is marked by blades he wades into", 5.f, [&](Yard& y) { return Raft(y, true); });
	Not(Weapon::Flotsam, "a blade in the grass", [&](Yard& y) { return Raft(y, false); });
	{
		Yard y(Weapon::Flotsam); Shore s; y.d.Bind(&y.book, &s); StandIn w; w.things.push_back({"current", 0, {700.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, 900.f}); y.d.things = &w; PointAt(y, Vec3(700.f, 0.f, 0.f)); Shoot(y, 0.f, 3.f); y.d.things = nullptr;
		float east = 0.f; for (const GroundMark& m : y.d.marks) { if (m.kind == 1) { east = m.a.y; } } CHECKM(east > 120.f, "the current carries it: %.0f cm", east);
	}

	const auto Loom = [](Yard& y, float apart) {
		const int id = Post(y, Foe::Watchman, 1300.f); PointAt(y, Vec3(700.f, -apart, 0.f)); Shoot(y, 0.f, 0.3f); PointAt(y, Vec3(700.f, apart, 0.f)); Shoot(y, 0.f, 0.f);
		y.in.aim = false; y.Of(id).cool = 0.5f; float t = 0.f; for (int i = 0; i < 420; ++i) { y.d.hero.hp = 100.f; y.Tick(); t += y.Of(id).act == Act::Reel ? 1.f / 60.f : 0.f; }
		return t;
	};
	Art(Weapon::AirLoom, "seconds he lies there after the thread", 1.f, [&](Yard& y) { return Loom(y, 250.f); });
	Not(Weapon::AirLoom, "two blades in the same place", [&](Yard& y) { return Loom(y, 20.f); });
	Art(Weapon::AirLoom, "rings of the world are anchors as well", 1.f, [&](Yard& y) { StandIn w; w.Add("anchor", {700.f, -400.f, 0.f}); w.Add("anchor", {700.f, 400.f, 0.f}); y.d.things = &w; const float t = Loom(y, 380.f); y.d.things = nullptr; return t; });

	const auto Glass = [](Yard& y, bool miss) {
		const int id = Post(y, Foe::Watchman, 1100.f), post = Post(y, Foe::Dummy, 700.f, 500.f); if (miss) { PointAt(y, Vec3(650.f, 0.f, 0.f)); } else { PointAt(y, post); } Shoot(y, 0.f, 0.f);
		y.in.aim = false; y.Of(id).cool = 0.5f; for (int i = 0; i < 300; ++i) { y.d.hero.hp = 100.f; y.Tick(); }
		return y.Lost(id);
	};
	Art(Weapon::BlackGlass, "harm to whoever walks into the splinters", 3.f, [&](Yard& y) { return Glass(y, true); });
	{ Yard y(Weapon::BlackGlass); CHECK(Glass(y, false) <= 0.f); }

	const auto Grief = [](Yard& y, float yaw, bool awake) {
		const int id = Post(y, Foe::Watchman, 900.f); y.Of(id).aware = awake; y.Of(id).yaw = yaw; Still(y, id); PointAt(y, id); Shoot(y, 0.f, 0.25f); return y.Of(id).unarmed; };
	Art(Weapon::Mourner, "seconds his hands are still after a hit from behind", 1.5f, [&](Yard& y) { return Grief(y, 0.f, true); });
	Not(Weapon::Mourner, "a hit from the front", [&](Yard& y) { return Grief(y, 180.f, true); });
	Art(Weapon::Mourner, "seconds the runner to the bell stands", 4.f, [&](Yard& y) { const int id = y.Put(Foe::Watchman, 900.f, 0.f, true, false, 300.f); Fighter& f = y.Of(id); f.role = Role::Runner; f.errand = true; f.goal = {900.f, 3000.f, 0.f}; Shoot(y, 0.f, 0.f, id); y.Run(0.4f); return y.Of(id).pinned; });
	Art(Weapon::Mourner, "a rope of the world is quieted", 1.f, [&](Yard& y) { StandIn w; w.Add("alarm_rope", {900.f, 0.f, 150.f}); y.d.things = &w; y.world.boxes.push_back({{900.f, -40.f, 0.f}, {920.f, 40.f, 400.f}}); PointAt(y, Vec3(900.f, 0.f, 150.f)); Shoot(y, 0.f, 0.6f); y.d.things = nullptr; return static_cast<float>(w.used.size()); });

	const auto Crane = [](Yard& y, float wait) { const int id = Post(y, Foe::Watchman, 900.f); Still(y, id); PointAt(y, id); Shoot(y, 0.f, wait); PointAt(y, id); Shoot(y, 0.f, 3.f); return y.Lost(id); };
	Art(Weapon::PaperCrane, "harm from two blades, the second circling first", 2.5f, [&](Yard& y) { return Crane(y, 0.4f); });
	Not(Weapon::PaperCrane, "a spot that has been forgotten", [&](Yard& y) { Crane(y, 9.f); return 0.f; });
}

void Discs()
{
	/** Throws in fourteen seconds by a hand that presses `early` seconds before the disc is back. */
	const auto Juggle = [](Yard& y, float early) {
		const int id = Post(y, Foe::Watchman, 700.f); Still(y, id); PointAt(y, id); y.in.aim = true; y.Run(0.4f);
		bool was = false;
		for (int i = 0; i < 840; ++i)
		{
			float near_ = 1e9f; bool home = false;
			for (const Shot& s : y.d.shots) { if (s.hero && s.home) { home = true; near_ = Dist(s.pos, y.d.hero.pos + Vec3(0.f, 0.f, 125.f)) / Len(s.vel); } }
			const bool press = y.d.hero.aim.away <= 0.f ? !was : home && near_ < early && !was;
			y.in.loose = press; was = press; y.Tick();
		}
		return static_cast<float>(Saw(y, Ev::Loose));
	};
	Art(Weapon::PottersWheel, "throws in fourteen seconds, caught on time", 1.f, [&](Yard& y) { return Juggle(y, 0.10f); });
	Not(Weapon::PottersWheel, "a hand that waits until it is back", [&](Yard& y) { Juggle(y, -1.f); return 0.f; });
	Not(Weapon::PottersWheel, "a hand that is too early", [&](Yard& y) { Juggle(y, 0.45f); return 0.f; });

	More(Weapon::PottersWheel, "catches of a hand that is a quarter second early", 0.5f, [&](Yard& y) { Juggle(y, 0.24f); return static_cast<float>(y.Offs()); });

	const auto Slide = [](Yard& y, bool low, bool snow) {
		y.d.freezing = snow; const int id = Post(y, Foe::Bulwark, 800.f); y.Of(id).guard = y.Of(id).maxGuard = 1e6f; y.in.aim = true;
		if (low) { PointAt(y, Vec3(430.f, 0.f, 0.f)); } else { PointAt(y, id); } Shoot(y, 0.f, 0.32f);
		return y.Lost(id);
	};
	Art(Weapon::BlueVein, "harm under a shield, sliding over snow", 8.f, [&](Yard& y) { return Slide(y, true, true); });
	{ Yard y(Weapon::BlueVein); const float high = Slide(y, false, true); Yard z(Weapon::BlueVein); const float low = Slide(z, true, true); CHECKM(low > high * 1.5f, "beneath the guard %.1f, into it %.1f", low, high); }

	const auto Glare = [](Yard& y, Foe k, bool rain) {
		y.d.raining = rain; const int id = Post(y, k, 1800.f, 300.f); PointAt(y, Vec3(700.f, -200.f, 120.f)); Shoot(y, 0.f, 0.5f); return y.Of(id).dazed; };
	Art(Weapon::SunDisk, "seconds an archer sees nothing but light", 2.f, [&](Yard& y) { return Glare(y, Foe::Slinger, false); });
	Not(Weapon::SunDisk, "rain", [&](Yard& y) { return Glare(y, Foe::Slinger, true); });
	Not(Weapon::SunDisk, "nobody who shoots", [&](Yard& y) { return Glare(y, Foe::Watchman, false); });

	const auto Moon = [](Yard& y, bool water, bool rain) {
		Shore s; if (!water) { s.from = 1e9f; } y.d.Bind(&y.book, &s); y.d.raining = rain;
		const int a = Post(y, Foe::Watchman, 700.f, 0.f), b = Post(y, Foe::Watchman, 760.f, -230.f), c = Post(y, Foe::Watchman, 760.f, 230.f); for (const int id : {a, b, c}) { Still(y, id); }
		PointAt(y, a); Shoot(y, 0.f, 2.5f); CHECK(y.d.hero.aim.away <= 0.f); return y.Lost(b) + y.Lost(c); };
	Art(Weapon::MoonPool, "harm by the reflection on its way back", 6.f, [&](Yard& y) { return Moon(y, true, false); });
	Not(Weapon::MoonPool, "dry ground", [&](Yard& y) { Moon(y, false, false); return 0.f; });
}

/** How long something lasts, looked at for `seconds`. */
float Lasts(Yard& y, float seconds, const std::function<bool()>& is) { float t = 0.f; for (int i = 0; i < static_cast<int>(seconds * 60.f); ++i) { y.Tick(); if (is()) { t += 1.f / 60.f; } } return t; }
/** Until it has gone off, and no longer. */
bool Off(Yard& y, float seconds = 3.f) { for (int i = 0; i < static_cast<int>(seconds * 60.f) && y.Offs() == 0; ++i) { y.Tick(); } return y.Offs() > 0; }
bool Lies(const Yard& y, int kind) { return std::any_of(y.d.marks.begin(), y.d.marks.end(), [&](const GroundMark& m) { return m.arm == y.arm && m.kind == kind; }); }

void Modifiers()
{
	More(Weapon::RoofSparrow, "seconds the hand is steady after a roll", 0.4f, [](Yard& y) { y.Dodge({0.f, 1.f, 0.f}, 0.f); return Lasts(y, 4.f, [&] { return y.Mem().armed > 0.f; }); });
	More(Weapon::Ternwing, "seconds of stillness at the top of a jump", 0.35f, [](Yard& y) { y.Jump(); return Lasts(y, 2.f, [&] { return y.Mem().armed > 0.f; }); });
	More(Weapon::CinderKite, "seconds the embers glow", 0.3f, [](Yard& y) { y.in.aimPitch = 45.f; Shoot(y); return Lasts(y, 9.f, [&] { return Lies(y, 1); }); });
	More(Weapon::Updraft, "seconds he is stunned from above", 0.3f, [](Yard& y) {
		y.world.boxes.push_back({{620.f, -260.f, 0.f}, {660.f, 260.f, 290.f}}); const int id = Post(y, Foe::Watchman, 1000.f); y.Of(id).pinned = 30.f; y.Of(id).cool = 999.f; PointAt(y, id); Shoot(y, 0.1f);
		return Lasts(y, 3.f, [&] { return y.Of(id).act == Act::Stagger; }); });
	More(Weapon::RooksNest, "seconds the nest calls", 0.3f, [](Yard& y) { const int id = Post(y, Foe::Watchman, 900.f); y.Of(id).errand = true; y.Of(id).goal = {900.f, 4000.f, 0.f}; y.Run(0.3f); Snatch(y, 0.9f, 0.f, id); return Off(y) ? y.Mem().clock[0] : 0.f; });
	More(Weapon::FinalWitness, "seconds it stays ready after a rescue", 0.4f, [](Yard& y) {
		y.d.allies.push_back({}); y.d.allies.back().pos = {600.f, 0.f, 0.f}; y.d.allies.back().hp = 100.f; const int id = Post(y, Foe::Watchman, 750.f); y.Of(id).cool = 999.f; y.Run(0.1f); Still(y, id); y.Tick(); return y.Mem().armed; });
	More(Weapon::FarShore, "arrows from the ferry", 0.2f, [](Yard& y) { Still(y, Post(y, Foe::Watchman, 1200.f)); y.in.aimPitch = 45.f; Shoot(y); size_t n = 0; Lasts(y, 3.f, [&] { n = std::max(n, y.d.shots.size()); return false; }); return static_cast<float>(n); });
	More(Weapon::HindsLeap, "seconds the ribbon flies", 0.4f, [](Yard& y) { const int id = Post(y, Foe::Watchman, 900.f); Still(y, id); y.Jump(); y.Run(1.f); Shoot(y, 0.f, 0.3f, id); return y.Mem().clock[0]; });
	More(Weapon::Broadside, "seconds the shield is aside", 0.3f, [](Yard& y) { const int id = Post(y, Foe::Bulwark, 900.f); Still(y, id); Shoot(y, 0.f, 0.2f, id); return y.Of(id).bare; });
	More(Weapon::Oasis, "cm that he is washed away four steps from the burst", 0.5f, [](Yard& y) { const int id = Post(y, Foe::Watchman, 900.f, 400.f); Still(y, id); const Vec3 was = y.Of(id).pos; PointAt(y, Vec3(900.f, 0.f, 0.f)); Shoot(y, 0.f, 1.f); return Dist2D(was, y.Of(id).pos); });
	More(Weapon::SaltWind, "seconds a veiled one shows five steps from the burst", 0.5f, [](Yard& y) { const int id = Post(y, Foe::Veiled, 900.f, 540.f); Still(y, id); PointAt(y, Vec3(900.f, 0.f, 0.f)); Shoot(y, 0.f, 0.8f); return y.Of(id).reveal; });
	More(Weapon::Minnow, "steps of the scout", 0.3f, [](Yard& y) { PointAt(y, Vec3(800.f, 0.f, 0.f)); Shoot(y); float most = 0.f; Lasts(y, 2.f, [&] { most = std::max(most, static_cast<float>(y.Mem().count)); return false; }); return most; });
	More(Weapon::GutterStar, "seconds somebody 18 m from the miss looks for it", 0.5f, [](Yard& y) { const int id = Post(y, Foe::Watchman, 700.f, 1800.f); y.Of(id).cool = 999.f; PointAt(y, Vec3(700.f, 0.f, 0.f)); Shoot(y, 0.f, 0.4f); return y.Of(id).dazed; });
	More(Weapon::AirLoom, "threads over twelve steps", 0.5f, [](Yard& y) { for (const float e : {-625.f, 625.f}) { PointAt(y, Vec3(700.f, e, 0.f)); Shoot(y, 0.f, 0.6f); } return static_cast<float>(y.Offs()); });
	More(Weapon::BlackGlass, "seconds the splinters lie", 0.3f, [](Yard& y) { PointAt(y, Vec3(700.f, 0.f, 0.f)); Shoot(y); return Lasts(y, 11.f, [&] { return Lies(y, 1); }); });
	More(Weapon::PaperCrane, "harm to somebody five steps from the spot", 0.5f, [](Yard& y) { PointAt(y, Vec3(800.f, 0.f, 0.f)); Shoot(y, 0.f, 0.5f); const int id = Post(y, Foe::Watchman, 800.f, 560.f); Still(y, id); PointAt(y, Vec3(800.f, 0.f, 100.f)); Shoot(y, 0.f, 3.f); return y.Lost(id); });
	More(Weapon::BlueVein, "harm at the end of a slide over dry ground", 0.5f, [](Yard& y) { const int id = Post(y, Foe::Watchman, 1250.f); Still(y, id); PointAt(y, Vec3(400.f, 0.f, 0.f)); Shoot(y, 0.f, 2.f); return y.Lost(id); });
}
} // namespace

int main()
{
	Shortbows(); Longbows(); Greatbows(); Crossbows(); Slings(); Knives(); Discs(); Modifiers();
	for (const Weapon w : OnShelf(Shelf::Ranged)) { CHECKM(gTold[static_cast<int>(w)], "nothing is tested about %s", GetArm(w).name); CHECKM(gModded[static_cast<int>(w)], "the modifier of %s makes no difference anywhere", GetArm(w).name); }
	std::printf("  %d scenes\n", gScenes);
	return Done("arms_far");
}
