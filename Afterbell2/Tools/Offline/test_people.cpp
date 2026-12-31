// The sky and the people under it: hours, rain, lamps, crowds, flight, tracks and noise.
#include "rig.h"
#include <cstdio>
#include <cstring>
#include <map>
using namespace ab;

static double D(float v) { return static_cast<double>(v); }
static void Begin(Rig& r) { r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; r.d.invincible = true; for (const Encounter& e : r.world.encounters) { r.g.prog.cleared.insert(e.id); } r.g.roaming = false; }
/** The next moment at which it rains this hard over a region, or stays dry. */
static void Sky_(Rig& r, Region reg, bool wet)
{
	for (double s = 400.0; s < 100000.0; s += 5.0)
	{
		bool ok = true;
		for (double k = 0.0; k <= 60.0; k += 10.0) { const float v = Sky::RainOver(reg, s + k); ok = ok && (wet ? v > 0.8f : v < 0.05f); }
		if (ok) { r.g.prog.seconds = s; r.g.sky.rain = Sky::RainOver(reg, s); return; }
	}
	CHECKM(false, "no such sky over region %d", static_cast<int>(reg));
}
static bool Roofed(const Rig& r, const Vec3& p) { return r.world.Ray(p + Vec3(0.f, 0.f, 175.f), p + Vec3(0.f, 0.f, 1500.f)).hit; }
/** People who walk the streets, near a place. */
static std::vector<size_t> Walkers(const Rig& r, float reach)
{
	std::vector<size_t> out;
	for (size_t i = 0; i < r.world.things.size(); ++i) { const Thing& t = r.world.things[i]; if (t.kind == ThingKind::Resident && t.look < 20 && t.path.size() > 1 && Dist2D(r.g.ThingPos(i), r.g.stride.pos) < reach) { out.push_back(i); } }
	return out;
}

static void Hours()
{
	// Dry at first, then every region has its share.
	int downpours = 0;
	for (int k = 0; k < kRegions; ++k)
	{
		int wet = 0, heavy = 0, n = 0;
		for (double s = 0.0; s < 230.0; s += 5.0) { CHECK(Sky::RainOver(static_cast<Region>(k), s) == 0.f); }
		for (double s = 400.0; s < 36400.0; s += 20.0) { const float v = Sky::RainOver(static_cast<Region>(k), s); wet += v > 0.1f ? 1 : 0; heavy += v >= Sky::kHeavy ? 1 : 0; ++n; }
		std::printf("  %-18s rain %2d%% of the time, heavy %2d%%\n", GetRegion(static_cast<Region>(k)).name, 100 * wet / n, 100 * heavy / n);
		CHECKM(wet * 20 > n && wet * 10 < n * 8, "%d of %d", wet, n); downpours += heavy * 50 > n ? 1 : 0;
	}
	// The Ash Steps are too warm for more than a shower.
	CHECKM(downpours * 6 >= kRegions * 5, "it pours in only %d regions", downpours);
	CHECK(Sky::Daylight(12.f) == 1.f && Sky::Daylight(0.f) == 0.f && Sky::Daylight(18.3f) > 0.1f && Sky::Daylight(18.3f) < 0.9f);
	Rig r; Begin(r);
	CHECK(r.g.prog.hour >= 15.f && r.g.prog.hour < 15.1f && r.g.prog.night == 0 && r.g.sky.day == 1.f);
	r.Run(60.f); CHECKM(std::fabs(r.g.prog.hour - 15.5f) < 0.05f, "%.2f", D(r.g.prog.hour));
	// Dusk is the start of another night, and so is a rest.
	r.g.prog.hour = 17.99f; r.Run(2.f); CHECK(r.g.prog.night == 1);
	r.g.prog.hour = 23.99f; r.Run(2.f); CHECK(r.g.prog.hour < 0.1f && r.g.prog.night == 1 && r.g.sky.Dark());
	const size_t freed = r.g.prog.freed.size();
	CHECK(r.Touch("shrine-crownreach", Verb::Rest)); r.g.atShrine.clear(); r.Tick();
	CHECK(r.g.prog.night == 2 && r.g.prog.hour > 6.f && r.g.prog.hour < 7.f && r.g.prog.freed.size() == freed);
	r.g.prog.safe = r.g.stride.pos;
	std::string e; const std::string text = r.g.SaveText(); const float hour = r.g.prog.hour;
	r.g.NewGame(); CHECK(r.g.LoadGame(text, "", e) && r.g.prog.night == 2 && std::fabs(r.g.prog.hour - hour) < 0.01f);
	// A save from before there were roads finds them full, and one that was tampered with does no harm.
	const auto Old = [&](int version, const std::string& body) { char h[64]; std::snprintf(h, sizeof(h), "AFTERBELL-SAVE %d %08x\n", version, Checksum(body)); r.g.NewGame(); return r.g.LoadGame(h + body, "", e); };
	const auto Out = [&] { int n = 0; for (const Party& p : r.g.roads.parties) { n += p.on && p.duty != Duty::Gone ? 1 : 0; } return n; };
	CHECKM(Old(3, R"({"level":3,"bosses":1})"), "%s", e.c_str());
	CHECK(r.g.prog.level == 3 && r.g.prog.hour == 15.f && r.g.prog.night == 0); int lands = 0; for (int k = 0; k < kRegions; ++k) { lands += Traffic::Settled(r.world, static_cast<Region>(k)) ? 1 : 0; } CHECKM(lands >= 6 && Out() > lands * 5, "%d groups in %d regions", Out(), lands);
	const int whole = Out(); r.Run(1.f);
	CHECKM(Old(4, R"({"level":3,"hour":-7,"night":-4,"parties":{"nobody":["patrol","x",0,255,0,1,1,0,0],"crownreach-hunter":["merchant","no such way",-9,999999,-1,1e30,7,99,-5]},"errands":[{"party":"nobody","man":3},{"party":"crownreach-hunter","man":99,"camp":"moon","pos":[1e30,0,0]}],"alerts":{"moon":12,"":1e9},"hunted":["../x"]})"), "%s", e.c_str());
	CHECK(r.g.prog.hour == 15.f && r.g.prog.night == 0); CHECKM(Out() + 2 >= whole, "%d groups", Out());
	r.Run(5.f); const std::string again = r.g.SaveText(); CHECK(r.g.LoadGame(again, "", e));
	// A clock that ran for longer than anybody lives.
	CHECK(Old(4, R"({"level":3,"seconds":1e300,"quiet":1e30})")); CHECKM(r.g.prog.seconds < 1.1e9 && r.g.quiet <= 600.f, "%.0f seconds", r.g.prog.seconds); r.Run(1.f);
}

static void Shelter()
{
	Rig r; Begin(r);
	r.Teleport(OnLand(-2.6f, -40.f), 90.f); r.Run(0.5f);
	const std::vector<size_t> all = Walkers(r, 7000.f);
	CHECKM(all.size() >= 8, "%d people", static_cast<int>(all.size()));
	const auto Dry = [&] { int n = 0; for (const size_t i : all) { n += Roofed(r, r.g.ThingPos(i)) ? 1 : 0; } return n; };
	Sky_(r, Region::Crownreach, false); r.Run(20.f);
	const int before = Dry();
	for (const size_t i : all) { CHECK(r.g.folk[i].mood == Folk::Mood::Stroll); }
	Sky_(r, Region::Crownreach, true); r.Run(25.f);
	const int during = Dry(), count = static_cast<int>(all.size());
	std::printf("  %d of %d people under a roof in dry weather, %d in a downpour\n", before, count, during);
	CHECKM(during >= before + 4 && during * 2 > count, "%d before, %d in the rain, of %d", before, during, count);
	float moved = 0.f;
	std::vector<Vec3> was; for (const size_t i : all) { was.push_back(r.g.ThingPos(i)); }
	r.Run(3.f); for (size_t k = 0; k < all.size(); ++k) { if (r.g.folk[all[k]].mood == Folk::Mood::Shelter) { moved = std::max(moved, Dist2D(was[k], r.g.ThingPos(all[k]))); } }
	CHECKM(moved < 900.f, "%.0f cm", D(moved));
	Sky_(r, Region::Crownreach, false); r.Run(60.f);
	int back = 0;
	for (const size_t i : all) { back += r.g.folk[i].mood == Folk::Mood::Stroll ? 1 : 0; }
	CHECKM(back * 10 >= count * 9, "%d of %d went on with their day", back, count);
}

static void Lanterns()
{
	Rig r; Begin(r);
	r.Teleport(OnLand(-2.6f, -40.f), 90.f); r.Run(0.5f);
	const std::vector<Vec3>& lamps = r.g.Lamps();
	const auto Lit = [&](float limit) { int n = 0; for (size_t i = 0; i < lamps.size(); ++i) { n += r.g.LampGlow(i) > limit ? 1 : 0; } return n; };
	const int always = Lit(0.9f);                 // torches and braziers burn by day
	r.g.prog.hour = 12.f; CHECK(Lit(0.9f) == always);
	r.g.prog.hour = 23.f; CHECKM(Lit(0.9f) == static_cast<int>(lamps.size()), "%d of %d lamps burn at night", Lit(0.9f), static_cast<int>(lamps.size()));
	CHECKM(static_cast<int>(lamps.size()) - always >= 20, "%d street lamps", static_cast<int>(lamps.size()) - always);
	// A keeper goes from one to the next, and each lights up when he has been there.
	r.g.prog.hour = 17.35f;
	std::vector<float> glow(lamps.size(), 0.f);
	for (size_t i = 0; i < lamps.size(); ++i) { glow[i] = r.g.LampGlow(i); }
	int lit = 0, by = 0; float walked = 0.f; Vec3 last; bool light = false;
	size_t most = 0;
	for (int k = 0; k < 60 * 200; ++k)
	{
		r.Tick();
		most = std::max(most, r.g.keepers.size());
		if (!r.g.keepers.empty()) { const Vec3 p = r.g.keepers[0].pos; if (last.x != 0.f && Dist2D(p, last) < 100.f) { walked += Dist2D(p, last); } last = p; light = r.g.keepers[0].light; }
		for (size_t i = 0; i < lamps.size(); ++i)
		{
			const float now = r.g.LampGlow(i);
			if (glow[i] < 0.6f && now >= 0.6f && Dist2D(lamps[i], r.g.stride.pos) < 7000.f)
			{
				float near = 1e9f;
				for (const Passer& q : r.g.keepers) { near = std::min(near, Dist2D(q.pos, lamps[i])); }
				++lit; by += near < 500.f ? 1 : 0;
			}
			glow[i] = now;
		}
	}
	std::printf("  %d lamps lit near her, %d of them with a keeper under them. He walked %.0f m\n", lit, by, D(walked / kM));
	CHECKM(most > 0 && light, "nobody came to light the lamps"); CHECK(walked > 5000.f); CHECKM(lit >= 5 && by * 3 >= lit * 2, "%d of %d", by, lit);
}

static bool Up(Rig& r)
{
	Pad c; c.mount = true;
	for (int go = 0; go < 4 && !r.g.Riding(); ++go) { r.Tick(c); for (int k = 0; k < 400 && !r.g.steed.Near(r.g.stride.pos); ++k) { Pad p; if (r.g.steed.Out()) { p.move = Norm(Flat(r.g.steed.pos - r.g.stride.pos)); } r.Tick(p); } r.Tick(c); r.Run(0.7f); }
	return r.g.Riding();
}
static void Crowds()
{
	Rig r; Begin(r);
	r.Teleport(OnLand(2.8f, -84.f), 90.f); r.Run(0.5f);
	CHECK(Up(r));
	std::set<size_t> parted;
	float close = 1e9f;
	int bumps = 0;
	const Vec3 to = OnLand(2.8f, 60.f);
	for (int k = 0; k < 60 * 40 && Dist2D(r.g.stride.pos, to) > 500.f; ++k)
	{
		Pad p; p.move = Norm(Flat(to - r.g.stride.pos)); r.Tick(p);
		for (const size_t i : Walkers(r, 1200.f))
		{
			if (r.g.folk[i].mood == Folk::Mood::Part) { parted.insert(i); }
			const float d = Dist2D(r.g.ThingPos(i), r.g.stride.pos);
			if (Len2D(r.g.stride.vel) > 200.f) { close = std::min(close, d); bumps += d < 55.f ? 1 : 0; }
		}
	}
	std::printf("  %d people stepped aside, the nearest by %.0f cm\n", static_cast<int>(parted.size()), D(close));
	CHECKM(parted.size() >= 3, "%d", static_cast<int>(parted.size())); CHECKM(bumps == 0, "she rode through somebody in %d frames", bumps);
	r.Teleport(OnLand(-45.f, 60.f), 90.f); r.Run(12.f);
	for (const size_t i : parted) { CHECK(r.g.folk[i].mood == Folk::Mood::Stroll); }
}

static void Flight()
{
	Rig r; Begin(r);
	r.Teleport(OnLand(-2.6f, -40.f), 90.f); r.Run(0.5f);
	// To where two or more of them are in one street.
	std::vector<size_t> all;
	for (size_t i = 0; i < r.world.things.size() && all.size() < 2; ++i)
	{
		const Thing& t = r.world.things[i];
		if (t.kind != ThingKind::Resident || t.look >= 20 || t.path.size() < 2 || t.region != Region::Crownreach) { continue; }
		r.Teleport(r.g.ThingPos(i) + Vec3(0.f, 120.f, 0.f), 90.f); r.Run(0.5f); all = Walkers(r, 1500.f);
	}
	CHECKM(all.size() >= 2, "%d", static_cast<int>(all.size()));
	std::vector<Vec3> was; for (const size_t i : all) { was.push_back(r.g.ThingPos(i)); }
	const Vec3 at = r.g.stride.pos;
	const int foe = r.d.AddFoe(Foe::Watchman, at + Vec3(0.f, 300.f, 0.f), -90.f, 5000);
	r.d.Find(foe)->aware = true;
	float ran = 0.f;
	int fled = 0;
	for (int k = 0; k < 60 * 5; ++k) { r.Tick(); }
	for (size_t k = 0; k < all.size(); ++k) { fled += r.g.folk[all[k]].mood == Folk::Mood::Flee ? 1 : 0; ran += Dist2D(r.g.ThingPos(all[k]), at) - Dist2D(was[k], at); }
	CHECKM(fled == static_cast<int>(all.size()), "%d of %d ran", fled, static_cast<int>(all.size())); CHECKM(ran / static_cast<float>(all.size()) > 400.f, "%.0f cm further away", D(ran / static_cast<float>(all.size())));
	r.d.Remove(foe); r.Run(60.f);
	for (const size_t i : all) { CHECKM(r.g.folk[i].mood == Folk::Mood::Stroll, "%s did not come back", r.world.things[i].id.c_str()); }
}

/** At ten in the evening guards trade their posts. Nobody does while he is after her. */
static void NextWatch()
{
	Rig r; Begin(r);
	int camps = 0, moved = 0, still = 0, late = 0, lost = 0;
	for (const Outpost& o : r.world.outposts)
	{
		const int id = kCamps + static_cast<int>(&o - r.world.outposts.data());
		// She waits far off, where they cannot see her.
		Vec3 me = o.pos + YawDir(DirYaw(o.pos - o.road[0])) * (o.radius + 3800.f); me.z = r.world.MeshHeight(me.x, me.y);
		for (const bool alarm : {true, false})
		{
			r.d.ClearFoes(); r.g.prog.hour = 21.9f; r.Teleport(me, 0.f); r.Run(0.5f);
			std::map<int, Vec3> post;                 // where each man of the watch belongs
			for (Fighter& f : r.d.foes) { if (f.encounter == id && f.Alive() && f.beat.size() == 1) { post[f.id] = f.beat[0]; if (alarm) { f.aware = true; f.lead = me; } } }
			if (post.empty()) { continue; }
			r.g.prog.hour = 21.9999f;
			r.Tick(); r.Tick(); r.Tick();
			CHECK(r.g.prog.hour >= 22.f);
			int trades = 0;
			for (const Fighter& f : r.d.foes) { if (post.count(f.id) && (f.beat.size() != 1 || Dist2D(f.beat[0], post[f.id]) > 1.f)) { ++trades; } }
			if (alarm) { still += trades; continue; }
			++camps; moved += trades;
			// A minute later somebody stands at every one of those places again.
			std::vector<Vec3> now;
			for (int k = 0; k < 60 * 60; ++k) { r.Tick(); }
			for (const Fighter& f : r.d.foes) { if (f.encounter == id && f.Alive()) { now.push_back(f.pos); lost += f.aware ? 1 : 0; } }
			for (const auto& [man, at] : post) { bool held = false; for (const Vec3& p : now) { held = held || Dist2D(p, at) < 120.f; } if (!held) { ++late; std::printf("  %s: nobody at %.0f %.0f\n", o.id.c_str(), D(at.x), D(at.y)); } }
		}
	}
	std::printf("  %d camps, %d guards took another place\n", camps, moved);
	CHECKM(camps > 20 && moved > camps, "%d camps, %d changes", camps, moved); CHECKM(still == 0, "%d left while they were after her", still); CHECKM(late == 0, "%d places stayed empty", late); CHECK(lost == 0);
}

/** A deer lets her walk by and bolts from a run. */
static void Deer()
{
	Rig r; Begin(r);
	int tried = 0;
	for (size_t i = 0; i < r.world.things.size() && tried < 3; ++i)
	{
		const Thing& t = r.world.things[i];
		if (t.kind != ThingKind::Resident || t.look != 21) { continue; }
		for (const bool run : {false, true})
		{
			r.g.folk[i] = {};
			const Vec3 at = r.g.ThingPos(i);
			Vec3 me = at + Vec3(1000.f, 0.f, 0.f); me.z = r.world.MeshHeight(me.x, me.y);
			r.Teleport(me, 90.f);
			bool fled = false;
			for (int k = 0; k < 50; ++k) { Pad p; p.move = YawDir(90.f); p.sprint = run; p.slide = !run && k == 0; r.Tick(p); fled = fled || r.g.folk[i].mood == Folk::Mood::Flee; }
			CHECKM(fled == run, "%s %s when she %s", t.id.c_str(), fled ? "bolted" : "stayed", run ? "ran by" : "went by quietly");
		}
		++tried;
	}
	CHECKM(tried > 0, "there are no deer");
}

// ---- What the ground tells ----

static void Footprints()
{
	// The same thirty steps on the same road, under two skies.
	float wear[2] = {};
	size_t many[2] = {}, left[2] = {};
	for (const bool wet : {false, true})
	{
		Rig r; Begin(r); r.g.roaming = true; for (Party& p : r.g.roads.parties) { p.on = false; }
		const Vec3 a = OnLand(300.f, 100.f), b = OnLand(300.f, 130.f);
		r.Teleport(a, 90.f); Sky_(r, World::RegionAt(a), wet); r.Run(1.f);
		CHECK(r.g.Soft(r.g.stride.pos));
		for (int k = 0; k < 60 * 12 && Dist2D(r.g.stride.pos, b) > 200.f; ++k) { Pad p; p.move = Norm(Flat(b - r.g.stride.pos)); r.Tick(p); }
		r.Run(1.f);
		many[wet] = r.g.tracks.size();
		CHECKM(many[wet] >= 10, "%d prints", static_cast<int>(many[wet]));
		r.Run(35.f);
		left[wet] = r.g.tracks.size();
		for (const Print& m : r.g.tracks) { wear[wet] = std::max(wear[wet], m.wear); }
	}
	std::printf("  %d of %d prints left after 35 dry seconds, %d of %d in the rain\n", static_cast<int>(left[0]), static_cast<int>(many[0]), static_cast<int>(left[1]), static_cast<int>(many[1]));
	// Mud dries at the same speed after a week without a break.
	{
		Rig r; Begin(r); Sky_(r, World::RegionAt(r.g.stride.pos), false);
		r.g.sky.wash = 6.0e5; r.Run(10.f);
		const double aged = static_cast<double>(r.g.sky.wash) - 6.0e5;
		CHECKM(aged > 9.5 && aged < 14.0, "ten seconds aged the ground by %.2f", aged);
	}
	CHECK(left[0] == many[0] && wear[0] < 0.4f); CHECKM(left[1] < many[1] / 2 || wear[1] > 0.8f, "the rain washed nothing away");
}

/** How far a guard's doubt gets while she walks up behind him for a moment. */
static float Doubt(Rig& r, const Vec3& at, bool thunder, bool run, float gap)
{
	r.g.duel.foes.clear();
	r.Teleport(at, 0.f); r.Run(0.3f);
	const int id = r.d.AddFoe(Foe::Watchman, r.g.stride.pos + Vec3(gap, 0.f, 0.f), 0.f, 5000);
	r.d.Find(id)->beat = {r.d.Find(id)->pos}; r.d.Find(id)->faces = 0.f;
	float most = 0.f;
	for (int k = 0; k < 90; ++k)
	{
		if (thunder) { r.g.sky.rumble = 1.f; } else { r.g.sky.rumble = 0.f; }
		Pad p; p.move = YawDir(k < 45 ? 90.f : -90.f); p.sprint = run; r.Tick(p);
		if (const Fighter* f = r.d.Find(id)) { most = std::max(most, f->aware ? 1.f : f->doubt); }
	}
	r.d.Remove(id);
	return most;
}
static void Quietly()
{
	Rig r; Begin(r);
	const Vec3 road = OnLand(300.f, 100.f);
	const float plain = Doubt(r, road, false, false, 380.f), under = Doubt(r, road, true, false, 380.f);
	std::printf("  a guard's doubt: %.2f, and %.2f under thunder\n", D(plain), D(under));
	CHECKM(plain > 0.2f, "he heard nothing at all"); CHECKM(under < plain * 0.4f, "thunder covers nothing");
	// Snow swallows a part of every step.
	Vec3 snow;
	for (int k = 0; k < 4000 && snow.x == 0.f; ++k) { const Vec3 p = World::Centre(Region::WhiteCrown) + YawDir(37.f * static_cast<float>(k)) * (18.f * static_cast<float>(k)); Vec3 q(p.x, p.y, r.world.MeshHeight(p.x, p.y)), e = q + Vec3(500.f, 0.f, 0.f); e.z = r.world.MeshHeight(e.x, e.y); if (World::GroundMat(q.x, q.y, q.z, 1.f) == Mat::Snow && Traffic::Stand(r.world, q) && std::fabs(e.z - q.z) < 40.f && Traffic::Walkable(r.world, q, e)) { snow = q; } }
	CHECK(snow.x != 0.f);
	r.Teleport(snow, 0.f); r.Run(0.3f); const float muffled = r.g.Muffle();
	r.Teleport(road, 0.f); r.Run(0.3f); const float open = r.g.Muffle();
	CHECKM(muffled < open * 0.75f, "%.2f in the snow, %.2f on the road", D(muffled), D(open));
	// Thunder comes with heavy rain, again and again, and only then.
	int claps = 0, dry = 0;
	Sky_(r, World::RegionAt(road), true);
	for (int k = 0; k < 60 * 60; ++k) { r.Tick(); for (const Event& e : r.g.events) { claps += e.type == Ev::Thunder && e.a == 1 ? 1 : 0; } }
	Sky_(r, World::RegionAt(road), false); r.g.sky.rumble = 0.f;
	for (int k = 0; k < 60 * 40; ++k) { r.Tick(); for (const Event& e : r.g.events) { dry += e.type == Ev::Thunder ? 1 : 0; } }
	CHECKM(claps >= 1 && claps <= 6 && dry == 0, "%d claps in a wet minute, %d in the dry", claps, dry);
	// Wading splashes, and is louder than the same walk on land.
	Vec3 ford;
	for (int k = 0; k < 60000 && ford.x == 0.f; ++k) { const Vec3 p = World::Centre(Region::DrownedHarbor) + YawDir(11.f * static_cast<float>(k)) * (1.6f * static_cast<float>(k)); bool ok = true; for (int n = 0; n < 5; ++n) { const float x = p.x, y = p.y + 200.f * static_cast<float>(n - 2), h = r.world.MeshHeight(x, y), w = World::WaterAt(x, y); ok = ok && w - h > 40.f && w - h < 75.f && r.world.Free({x, y, h + 20.f}, 40.f, 170.f); } if (ok) { ford = {p.x, p.y, r.world.MeshHeight(p.x, p.y)}; } }
	CHECKM(ford.x != 0.f, "no ford in the harbor");
	r.Teleport(ford, 90.f); r.Run(0.4f);
	int splashes = 0;
	for (int k = 0; k < 120; ++k) { Pad p; p.move = YawDir(k < 60 ? 90.f : -90.f); r.Tick(p); for (const StepEvent& e : r.g.steps) { splashes += e.type == Step::Splash ? 1 : 0; } }
	CHECKM(splashes >= 3 && splashes < 20, "%d splashes", splashes);
	const float wade = Doubt(r, ford, false, false, 560.f), land = Doubt(r, road, false, false, 560.f);
	CHECKM(wade > land + 0.15f, "%.2f in the water, %.2f on land", D(wade), D(land));
}

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const struct { const char* name; void (*go)(); } all[] = {{"hours", Hours}, {"shelter", Shelter}, {"lanterns", Lanterns}, {"crowds", Crowds}, {"flight", Flight}, {"deer", Deer}, {"watch", NextWatch}, {"prints", Footprints}, {"noise", Quietly}};
	for (const auto& [name, go] : all) { if (!std::strcmp(what, "all") || !std::strcmp(what, name)) { std::printf("%s\n", name); go(); } }
	return Done("people");
}
