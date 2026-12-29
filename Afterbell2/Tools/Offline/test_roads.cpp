// The living roads: who walks them, how he comes into the world and leaves it, whom he tells, and what he leaves behind.
#include "rig.h"
#include "ab/Fx.h"
#include "ab/Sound.h"
#include <chrono>
#include <cstring>
#include <map>
using namespace ab;

static double D(float v) { return static_cast<double>(v); }
/** A new game in which only the roads are alive. The long rides keep the fixed encounters. */
static void Begin(Rig& r, bool fixed = false) { r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; r.d.invincible = true; if (!fixed) { for (const Encounter& e : r.world.encounters) { r.g.prog.cleared.insert(e.id); } } }
/** The regions that are more than a name on the map. */
static std::vector<int> Lands(const World& w) { std::vector<int> v; for (int k = 0; k < kRegions; ++k) { if (Traffic::Settled(w, static_cast<Region>(k))) { v.push_back(k); } } return v; }
static Party& P(Rig& r, int i) { return r.g.roads.parties[static_cast<size_t>(i)]; }
/** A moment at which hostile groups may turn up. */
static void Busy(Rig& r) { while (r.g.CalmRide()) { r.g.prog.seconds += 10.0; } r.g.quiet = 0.f; }
/** Everybody else has gone home for the night. */
static void Alone(Rig& r, int keep) { for (size_t i = 0; i < r.g.roads.parties.size(); ++i) { if (static_cast<int>(i) != keep) { r.g.roads.parties[i].duty = Duty::Gone; } } }
static int Men(const Rig& r, int party) { int n = 0; for (const Fighter& f : r.g.duel.foes) { n += f.encounter == kParties + party && f.Alive() ? 1 : 0; } return n; }
static Vec3 Lead(const Rig& r, int party) { for (const Fighter& f : r.g.duel.foes) { if (f.encounter == kParties + party && f.Alive()) { return f.pos; } } for (const Passer& q : r.g.passers) { if (q.party == party) { return q.pos; } } return r.g.roads.parties[static_cast<size_t>(party)].pos; }

/** Finds a group of this kind and stands Ren on its way, `gap` ahead of it. Everybody else stays at home. */
static int Bring(Rig& r, Band b, float gap = 15000.f, bool facing = true, int skip = 0, bool road = false)
{
	Traffic& t = r.g.roads;
	const bool event = b == Band::Ambush || b == Band::Caravan || b == Band::Traveller;
	const auto Good = [&](const Vec3& me, const Vec3& from)
	{
		bool good = Dist2D(me, from) > gap * 0.8f && !t.InRest(me, 3000.f) && !t.InRest(from, event ? 1000.f : 6000.f);
		for (const Outpost& o : r.world.outposts) { const float room = o.radius + (r.g.prog.freed.count(o.id) ? 4000.f : event ? 5200.f : 9500.f); good = good && Dist2D(o.pos, me) > room && Dist2D(o.pos, from) > room; }
		for (const Arena& a : r.world.arenas) { good = good && Dist2D(a.pos, me) > a.radius + 3000.f; }
		return good;
	};
	for (int pass = 0; pass < (event ? 1 : 2); ++pass)
	{
		for (size_t i = 0; i < t.parties.size(); ++i)
		{
			Party& p = t.parties[i];
			if (pass == 0 ? !p.on || p.duty == Duty::Gone || p.band != b : p.band == Band::Relief || p.camp < 0 || p.extra || p.band == Band::Merchant) { continue; }
			if (pass == 1) { t.Recall(i, GetBand(b).id, "", t.night); }
			if (p.lane < 0 || (road && t.lanes[static_cast<size_t>(p.lane)].ridge)) { continue; }
			const bool loop = t.lanes[static_cast<size_t>(p.lane)].loop, still = p.duty == Duty::Halt;
			const float len = t.Length(p);
			for (float s = 500.f; s < len; s += 1500.f)
			{
				for (const int way : {1, -1})
				{
					const float there = s + static_cast<float>(way) * gap;
					if (still && (way < 0 || s > 500.f)) { continue; }
					if (!loop && !still && (there < 0.f || there > len || s + static_cast<float>(way) * 4000.f < 0.f)) { continue; }
					const Vec3 from = still ? p.pos : t.Spot(p, s);
					Vec3 me = loop || still ? from + YawDir(40.f) * gap : t.Spot(p, there);
					if (loop || still)
					{
						bool ok = false;
						for (int k = 0; k < 24 && !ok; ++k) { me = from + YawDir(15.f * static_cast<float>(k)) * gap; me.z = r.world.MeshHeight(me.x, me.y); ok = Traffic::Stand(r.world, me) && Good(me, from) && (event || !r.world.Ray(me + Vec3(0.f, 0.f, 170.f), from + Vec3(0.f, 0.f, 150.f)).hit); }
						if (!ok) { continue; }
					}
					if (!Good(me, from) || skip-- > 0) { continue; }
					Alone(r, static_cast<int>(i));
					p.at = still ? p.at : s; p.way = way; p.wait = 0.f; p.hint = 0; p.pos = from; p.told = 0u;
					Busy(r);
					r.Teleport(me, DirYaw(from - me) + (facing ? 0.f : 180.f));
					p.shy = false;
					return static_cast<int>(i);
				}
			}
		}
	}
	return -1;
}
static bool Wait(Rig& r, int party, float seconds) { for (float t = 0.f; t < seconds && !P(r, party).out; t += 1.f / 60.f) { r.Tick(); } return P(r, party).out; }
static void Fell(Fighter& f) { f.act = Act::Dead; f.hp = f.t = 0.f; f.mv = nullptr; f.vel = {}; f.errand = false; }

// ---- The plan ----

static void Plans()
{
	Rig r; Begin(r);
	Traffic& t = r.g.roads;
	std::map<int, int> ways, wild, hunters, notes;
	int badLane = 0, badStep = 0;
	for (const Traffic::Lane& l : t.lanes)
	{
		if (l.camp >= 0) { ++ways[static_cast<int>(l.region)]; }
		bool ok = l.way.size() > 1;
		for (size_t i = 0; i + 1 < l.way.size(); ++i) { if (!Traffic::Walkable(r.world, l.way[i], l.way[i + 1])) { ok = false; ++badStep; } }
		if (!ok) { ++badLane; std::printf("  %s cannot be walked\n", l.id.c_str()); }
		if (l.camp >= 0 || l.loop) { for (const Vec3& p : l.way) { if (t.InRest(p)) { CHECKM(false, "%s leads through a place of rest", l.id.c_str()); break; } } }
	}
	CHECKM(badLane == 0, "%d ways are blocked in %d places", badLane, badStep);
	std::set<std::string> ids;
	for (const Party& p : t.parties) { ids.insert(p.id); const int k = static_cast<int>(p.region); wild[k] += p.band == Band::Pack || p.band == Band::Wisps ? 1 : 0; hunters[k] += p.band == Band::Hunter ? 1 : 0; }
	CHECK(ids.size() == t.parties.size());
	for (const Traffic::Clue& c : t.clues) { ++notes[static_cast<int>(c.region)]; Vec3 at = c.pos; CHECKM(Traffic::Stand(r.world, at), "nobody can stand at %s", c.id.c_str()); }
	const std::vector<int> land = Lands(r.world);
	CHECKM(land.size() >= 6, "%zu regions with people in them", land.size());
	for (const int k : land) { CHECKM(ways[k] >= 3, "%d patrol ways in region %d", ways[k], k); CHECKM(wild[k] >= 2, "%d dens and rites in region %d", wild[k], k); CHECK(hunters[k] == 1); CHECK(notes[k] == 3); }

	// Twelve nights. Every group is small, every kind of patrol is met, and one night is not like the next.
	std::map<int, std::set<int>> kinds;
	std::map<std::string, std::string> last;
	int same = 0, all = 0;
	for (int night = 0; night < 12; ++night)
	{
		t.Deal(night, {}, {}, {});
		std::map<int, int> out;
		for (const Party& p : t.parties)
		{
			if (!p.on) { continue; }
			const int foes = p.Alive(true);
			if (GetBand(p.band).foes) { CHECKM(foes >= 2 && foes <= 5, "%s has %d", p.id.c_str(), foes); if (p.band != Band::Hunter) { kinds[static_cast<int>(p.region)].insert(static_cast<int>(p.band)); } }
			if (p.camp >= 0) { ++out[static_cast<int>(p.region)]; const std::string now = std::string(GetBand(p.band).id) + "/" + std::to_string(p.lane); ++all; same += last[p.id] == now ? 1 : 0; last[p.id] = now; }
		}
		for (const int k : land) { CHECKM(out[k] >= 3, "%d patrols in region %d on night %d", out[k], k, night); }
	}
	for (const int k : land) { for (const Band b : {Band::Patrol, Band::Scouts, Band::Courier, Band::Archers, Band::Escort, Band::Guns, Band::Pack, Band::Wisps, Band::Ambush}) { CHECKM(kinds[k].count(static_cast<int>(b)), "no %s in region %d", GetBand(b).id, k); } }
	CHECKM(same * 6 < all, "%d of %d groups were the same as the night before", same, all);
	std::printf("  %d ways, %d groups, %d of %d groups unchanged from one night to the next\n", static_cast<int>(t.lanes.size()), static_cast<int>(t.parties.size()), same, all);

	// A free camp: half its patrols, a merchant, and the same animals and spirits as before.
	t.Deal(3, {}, {}, {});
	const auto Count = [&t](int camp, bool foes) { int n = 0; for (const Party& p : t.parties) { n += p.on && p.camp == camp && GetBand(p.band).foes == foes ? 1 : 0; } return n; };
	const auto Beasts = [&t] { int n = 0; for (const Party& p : t.parties) { n += p.on && GetBand(p.band).beasts ? 1 : 0; } return n; };
	const int beasts = Beasts();
	std::set<std::string> freed;
	for (size_t c = 0; c < r.world.outposts.size(); ++c)
	{
		const int camp = static_cast<int>(c);
		CHECK(Count(camp, true) == 2 && Count(camp, false) == 0);
		freed.insert(r.world.outposts[c].id);
		t.Free(camp, freed, {}, {});
		CHECKM(Count(camp, true) == 1 && Count(camp, false) == 1, "%s: %d patrols and %d merchants once it is free", r.world.outposts[c].id.c_str(), Count(camp, true), Count(camp, false));
	}
	CHECK(Beasts() == beasts);
	t.Deal(4, freed, {}, {});
	for (size_t c = 0; c < r.world.outposts.size(); ++c) { CHECK(Count(static_cast<int>(c), true) == 1 && Count(static_cast<int>(c), false) == 1); }
}

/** What a frame costs with everybody on the move. */
static void Price()
{
	Rig r; Begin(r);
	Traffic& t = r.g.roads;
	const auto Now = [] { return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
	int on = 0;
	for (const Party& p : t.parties) { on += p.on ? 1 : 0; }
	double t0 = Now();
	for (int i = 0; i < 60000; ++i) { t.Tick(1.f / 60.f); }
	const double data = (Now() - t0) / 60000.0;
	r.Run(2.f);
	double with = 0.0, without = 0.0;
	for (int k = 0; k < 6; ++k)
	{
		r.g.roaming = k % 2 == 0;
		t0 = Now();
		for (int i = 0; i < 900; ++i) { r.Tick(); }
		(r.g.roaming ? with : without) += (Now() - t0) / 2700.0;
	}
	std::printf("  %d groups cost %.2f us a frame as data. A whole frame: %.1f us with them, %.1f us without\n", on, data, with, without);
	CHECKM(data < 60.0, "%.1f us", data);
	CHECKM(with - without < 500.0, "%.1f us more a frame", with - without);
}

// ---- In and out of the world ----

static void Meeting()
{
	// Every kind, seen coming and with her back turned.
	const Band kinds[] = {Band::Patrol, Band::Scouts, Band::Courier, Band::Archers, Band::Escort, Band::Guns, Band::Ambush, Band::Pack, Band::Wisps, Band::Hunter, Band::Merchant, Band::Caravan, Band::Traveller, Band::Walkers};
	Rig r; Begin(r);
	for (const Band b : kinds)
	{
		for (const bool facing : {true, false})
		{
			Begin(r);
			if (b == Band::Merchant) { for (const Outpost& o : r.world.outposts) { r.g.prog.freed.insert(o.id); } r.g.roads.Deal(1, r.g.prog.freed, {}, {}); }
			for (int n = 1; n < 6 && std::none_of(r.g.roads.parties.begin(), r.g.roads.parties.end(), [b](const Party& p) { return p.on && p.band == b; }); ++n) { r.g.prog.night = n; r.g.roads.Deal(n, r.g.prog.freed, {}, {}); }
			const bool still = b == Band::Ambush || b == Band::Caravan || b == Band::Traveller;
			const int i = Bring(r, b, still ? 14500.f : 15500.f, facing);
			CHECKM(i >= 0, "no place to meet %s", GetBand(b).id);
			if (i < 0) { continue; }
			// Ren stands still and lets them come, or walks up to those who wait.
			for (int k = 0; k < 60 * 100 && !P(r, i).out; ++k) { Pad p; if (still || GetBand(b).beasts || b == Band::Hunter) { p.move = Norm(Flat(P(r, i).pos - r.g.stride.pos)); } r.Tick(p); if (still && !facing) { r.g.lens.yaw = DirYaw(r.g.stride.pos - P(r, i).pos); } }
			CHECKM(P(r, i).out, "%s never came out", GetBand(b).id);
			if (!P(r, i).out) { continue; }
			const Party& p = P(r, i);
			float near = 1e9f;
			for (const Fighter& f : r.d.foes) { if (f.encounter == kParties + i) { near = std::min(near, Dist2D(f.pos, r.g.stride.pos)); CHECK(r.world.Free(f.pos + Vec3(0.f, 0.f, 50.f), 26.f, 100.f)); } }
			for (const Passer& q : r.g.passers) { near = std::min(near, Dist2D(q.pos, r.g.stride.pos)); }
			CHECKM(near > (facing ? 9000.f : 8000.f), "%s came into being %.0f m away", GetBand(b).id, D(near / kM));
			CHECKM(Men(r, i) == p.Alive(true) && static_cast<int>(r.g.passers.size()) == p.Alive(false) - p.Alive(true), "%s: %d men for %d", GetBand(b).id, Men(r, i), p.Alive(true));
			// Looking away for a while changes nothing.
			const int men = Men(r, i);
			for (int k = 0; k < 240; ++k) { r.g.lens.yaw = DirYaw(r.g.stride.pos - Lead(r, i)); r.Tick(); }
			CHECKM(P(r, i).out && Men(r, i) == men, "%s left when she looked away", GetBand(b).id);
			if (facing) { std::printf("  %-10s came out at %3.0f m\n", GetBand(b).id, D(near / kM)); }
		}
	}
}

/** Losses are kept, and nobody is there twice. */
static void Losses()
{
	Rig r; Begin(r);
	const int i = Bring(r, Band::Patrol);
	CHECK(i >= 0 && Wait(r, i, 60.f));
	const int all = P(r, i).Alive(true);
	int down = 0;
	for (Fighter& f : r.d.foes) { if (f.encounter == kParties + i && down < 1) { Fell(f); ++down; } }
	r.Run(0.5f);
	CHECK(Men(r, i) == all - 1);
	const Vec3 there = P(r, i).pos;
	// Far away they are numbers again, and one short.
	r.Teleport(r.world.FindThing("shrine-white")->pos + Vec3(300.f, 0.f, 0.f)); r.Run(1.f);
	CHECK(!P(r, i).out && Men(r, i) == 0 && P(r, i).Alive(true) == all - 1);
	const float at = P(r, i).at;
	r.Run(20.f);
	CHECKM(std::fabs(P(r, i).at - at) > 1500.f, "they stood still while she was away");
	CHECK(Dist2D(P(r, i).pos, there) < 30000.f);
	// A save and a load bring the same men back, once.
	r.g.prog.safe = r.g.stride.pos;
	std::string e, text = r.g.SaveText();
	CHECK(r.g.LoadGame(text, "", e) && r.g.SaveText() == text);
	CHECK(P(r, i).Alive(true) == all - 1 && P(r, i).on);
	Alone(r, i);
	{
		Party& p = P(r, i);
		Vec3 dir;
		const float s = p.at + static_cast<float>(p.way) * 15000.f, len = r.g.roads.Length(p);
		if (s < 0.f || s > len) { p.way = -p.way; }
		const Vec3 me = r.g.roads.Spot(p, Clamp(p.at + static_cast<float>(p.way) * 15000.f, 0.f, len), &dir);
		Busy(r); r.Teleport(me, DirYaw(p.pos - me)); p.shy = false;
	}
	CHECK(Wait(r, i, 90.f));
	CHECKM(Men(r, i) == all - 1, "%d men after the reload, %d before", Men(r, i), all - 1);
	// Out in the open, saved in mid-chase and loaded again: numbers first, bodies only once she is far enough.
	r.Run(1.f);
	for (Fighter& f : r.d.foes) { if (f.encounter == kParties + i) { f.aware = true; f.doubt = 1.f; f.lead = r.g.stride.pos; } }
	r.Run(2.f);
	r.g.prog.safe = r.g.stride.pos;
	text = r.g.SaveText();
	CHECK(r.g.LoadGame(text, "", e));
	CHECKM(Men(r, i) == 0 && !P(r, i).out, "%d bodies right after a load", Men(r, i));
	int most = 0;
	float near = 1e9f;
	for (int k = 0; k < 60 * 60; ++k) { const bool was = P(r, i).out; Pad p; if (k > 300) { p.move = Norm(Flat(r.g.stride.pos - P(r, i).pos)); p.sprint = true; } r.Tick(p); most = std::max(most, Men(r, i)); if (!was && P(r, i).out) { near = std::min(near, Dist2D(Lead(r, i), r.g.stride.pos)); } }
	CHECKM(most <= all - 1, "%d bodies for %d men", most, all - 1); CHECK(near > kM * 60.f);
	// Wiped out is wiped out, tonight. The next night somebody else walks there.
	Party& p = P(r, i);
	for (Member& m : p.men) { m.alive = false; }
	r.d.ClearFoes(kParties + i); r.Tick(); r.Run(1.f);
	text = r.g.SaveText(); CHECK(r.g.LoadGame(text, "", e)); CHECK(P(r, i).Alive(true) == 0);
	const size_t garrisons = r.g.prog.freed.size();
	r.g.NewNight();
	CHECK(P(r, i).Alive(true) >= 2 && P(r, i).turn == r.g.prog.night && r.g.prog.freed.size() == garrisons);
}

// ---- The warning ----

static void Couriers()
{
	Rig r;
	for (const bool stop : {true, false})
	{
		Begin(r);
		const int i = Bring(r, Band::Courier, 15000.f, true, 0, true);
		CHECK(i >= 0 && Wait(r, i, 60.f));
		if (i < 0 || !P(r, i).out) { continue; }
		bool riders = true;
		for (const Fighter& f : r.d.foes) { if (f.encounter == kParties + i) { riders = riders && f.mounted && f.height > 250.f; } }
		CHECK(riders);
		// Seen at forty metres. One of them turns round and rides.
		for (int k = 0; k < 60 * 40 && r.g.roads.errands.empty(); ++k) { r.Tick(); for (Fighter& f : r.d.foes) { if (f.encounter == kParties + i && Dist2D(f.pos, r.g.stride.pos) < 4000.f && !f.aware) { f.aware = true; f.doubt = 1.f; f.lead = r.g.stride.pos; } } }
		CHECKM(r.g.roads.errands.size() == 1, "%d messengers", static_cast<int>(r.g.roads.errands.size()));
		if (r.g.roads.errands.empty()) { continue; }
		const int camp = r.g.roads.errands[0].camp;
		CHECK(camp >= 0 && r.g.roads.errands[0].help && r.Said(NoteKind::Toast, "rides") + r.Said(NoteKind::Toast, "rider") > 0);
		const size_t c = static_cast<size_t>(std::max(camp, 0));
		CHECK(r.g.roads.alert[c] <= 0.f);
		if (stop)
		{
			r.Run(2.5f);
			Fighter* f = r.d.Find(r.g.roads.errands[0].fighter);
			CHECKM(f && f->mounted && Len2D(f->vel) > 600.f, "%s, %s, %.0f cm/s", f ? "there" : "gone", f && f->mounted ? "riding" : "on foot", f ? D(Len2D(f->vel)) : 0.0);
			if (f) { Fell(*f); }
			r.Run(3.f);
			CHECK(r.g.roads.errands.empty() && r.Said(NoteKind::Toast, "The message is stopped") == 1);
			r.Run(90.f);
			CHECKM(r.g.roads.alert[c] <= 0.f, "the camp was warned all the same");
			CHECK(std::none_of(r.g.roads.parties.begin(), r.g.roads.parties.end(), [](const Party& p) { return p.band == Band::Relief && p.on; }));
			continue;
		}
		// Let him go, and reload while he is on his way.
		float took = 0.f;
		r.Run(6.f);
		r.g.prog.safe = r.g.stride.pos;
		const Vec3 seen = r.g.roads.errands.empty() ? Vec3() : r.g.roads.errands[0].seen;
		std::string e, text = r.g.SaveText();
		CHECK(r.g.LoadGame(text, "", e));
		CHECK(r.g.roads.errands.size() == 1);
		Alone(r, i);
		int doubles = 0;
		for (; took < 200.f && r.g.roads.alert[c] <= 0.f; took += 1.f / 60.f) { r.Tick(); int n = 0; for (const Fighter& f : r.d.foes) { n += f.encounter == kParties + i && f.errand ? 1 : 0; } doubles = std::max(doubles, n); }
		CHECKM(r.g.roads.alert[c] > 0.f, "nobody heard of it within %.0f s", D(took)); CHECK(doubles <= 1);
		CHECK(r.g.roads.errands.empty() && r.Said(NoteKind::Toast, r.world.outposts[c].name) > 0);
		int relief = -1;
		for (size_t k = 0; k < r.g.roads.parties.size(); ++k) { const Party& p = r.g.roads.parties[k]; if (p.band == Band::Relief && p.on && p.camp == camp) { relief = static_cast<int>(k); } }
		std::printf("  the warning took %.0f s, and %s\n", D(took), relief >= 0 ? "men came" : "the camp only stood to arms");
		CHECKM(relief >= 0, "no search party from %.0f m", D(Dist2D(seen, r.world.outposts[c].pos) / kM));
		if (relief < 0) { continue; }
		// They march to where she was seen, look round and go home. They do not know where she is now.
		float close = 1e9f;
		bool searched = false, home = false;
		r.Teleport(r.world.FindThing("shrine-court")->pos + Vec3(300.f, 0.f, 0.f));
		for (int k = 0; k < 60 * 400 && !home; ++k) { r.Tick(); const Party& p = P(r, relief); if (p.duty == Duty::Seek || p.duty == Duty::Search) { close = std::min(close, Dist2D(p.pos, seen)); } searched = searched || p.duty == Duty::Search; home = p.duty == Duty::Gone; }
		CHECKM(searched && close < 2500.f && home, "searched %d, came within %.0f m, went home %d", searched, D(close / kM), home);
	}
	// The garrison that was warned is wide awake when she arrives.
	Begin(r); Alone(r, -1);
	const Outpost& o = r.world.outposts[2];
	for (const bool warned : {false, true})
	{
		r.g.roads.alert[2] = warned ? 200.f : 0.f;
		Vec3 at = o.pos + Norm(Flat(o.road[0] - o.pos)) * (o.radius + 3500.f); at.z = r.world.MeshHeight(at.x, at.y);
		r.Teleport(at); r.Run(1.f);
		float doubt = 0.f; int n = 0;
		for (const Fighter& f : r.d.foes) { if (f.encounter == kCamps + 2) { doubt += f.doubt; ++n; } }
		CHECK(n > 0);
		CHECKM(warned ? doubt >= 0.29f * static_cast<float>(n) : doubt < 0.2f * static_cast<float>(n), "doubt %.2f of %d", D(doubt), n);
		r.Teleport(r.world.FindThing("shrine-white")->pos + Vec3(300.f, 0.f, 0.f)); r.Run(1.f);
	}
}

/** The last of a beaten group runs. He does not call anybody, but the camp hears of it. */
static void Stragglers()
{
	Rig r; Begin(r);
	const int i = Bring(r, Band::Patrol, 15000.f, true, 0, true);
	CHECK(i >= 0 && Wait(r, i, 60.f));
	int left = Men(r, i);
	CHECK(left >= 3);
	for (Fighter& f : r.d.foes) { if (f.encounter == kParties + i && left > 1) { Fell(f); --left; } }
	for (Fighter& f : r.d.foes) { if (f.encounter == kParties + i && f.Alive()) { f.aware = true; f.lead = r.g.stride.pos; } }
	for (int k = 0; k < 60 * 6 && r.g.roads.errands.empty(); ++k) { r.Tick(); }
	CHECKM(r.g.roads.errands.size() == 1 && !r.g.roads.errands[0].help, "the last man stayed");
	if (r.g.roads.errands.empty()) { return; }
	const float d0 = Dist2D(r.g.roads.errands[0].pos, r.g.stride.pos);
	r.Run(8.f);
	CHECK(r.g.roads.errands.empty() || Dist2D(r.g.roads.errands[0].pos, r.g.stride.pos) > d0 + 1200.f);
	r.Run(150.f);
	CHECK(std::none_of(r.g.roads.parties.begin(), r.g.roads.parties.end(), [](const Party& p) { return p.band == Band::Relief && p.on; }));
}

// ---- Evidence ----

static void Pursuit()
{
	// Hidden behind something they walk past, and in the open they come.
	Rig r; Begin(r);
	const int i = Bring(r, Band::Patrol, 15000.f, true, 0, true);
	CHECK(i >= 0 && Wait(r, i, 60.f));
	// Follow them at a distance, low: nobody turns round.
	Party& p = P(r, i);
	Vec3 dir;
	r.g.roads.Spot(p, p.at, &dir);
	const Vec3 behind = r.g.roads.Spot(p, p.at - static_cast<float>(p.way) * 5500.f);
	if (Dist2D(behind, Lead(r, i)) > 3000.f)
	{
		r.g.stride.pos = behind; r.g.placed = true; r.walk.s = r.g.stride; r.walk.s.pos = behind; r.g.lens.Snap(behind, DirYaw(Lead(r, i) - behind));
		const Vec3 from = Lead(r, i);
		int woke = 0;
		Pad low; low.slide = true; r.Tick(low);
		for (int k = 0; k < 60 * 25; ++k) { Pad q; const Vec3 at = Lead(r, i); if (Dist2D(at, r.g.stride.pos) > 3800.f) { q.move = Norm(Flat(at - r.g.stride.pos)); } r.Tick(q); for (const Fighter& f : r.d.foes) { woke += f.encounter == kParties + i && f.aware ? 1 : 0; } }
		CHECKM(woke == 0, "they noticed a follower at forty metres"); CHECKM(P(r, i).out && Dist2D(from, Lead(r, i)) > 1500.f, "they walked %.0f m", D(Dist2D(from, Lead(r, i)) / kM));
	}
	// A stone in the grass draws them off their way, and then they go on.
	for (Fighter& f : r.d.foes) { if (f.encounter == kParties + i) { r.d.noises.push_back({f.pos + YawRight(f.yaw) * 700.f, 1250.f}); break; } }
	r.Run(0.6f);
	int stirred = 0;
	for (const Fighter& f : r.d.foes) { stirred += f.encounter == kParties + i && !f.aware && f.mind != Mind::Calm ? 1 : 0; }
	CHECKM(stirred > 0, "nobody looked for the noise");
	const float at = P(r, i).at;
	r.Run(3.f); CHECK(std::fabs(P(r, i).at - at) < 100.f);
	for (int k = 0; k < 60 * 40 && std::fabs(P(r, i).at - at) < 600.f; ++k) { r.Tick(); }
	CHECKM(std::fabs(P(r, i).at - at) >= 600.f, "they never went on");
}

// ---- What is to come ----

static void Signs()
{
	const struct { Band b; Omen o; } all[] = {{Band::Courier, Omen::Hooves}, {Band::Patrol, Omen::Bell}, {Band::Scouts, Omen::Birds}, {Band::Pack, Omen::Howl}, {Band::Wisps, Omen::Voices}};
	Rig r;
	for (const auto& [b, o] : all)
	{
		Begin(r);
		const int i = Bring(r, b, b == Band::Pack || b == Band::Wisps ? 14000.f : 18500.f);
		CHECKM(i >= 0, "no place for %s", GetBand(b).id);
		if (i < 0) { continue; }
		float told = -1.f, off = 180.f;
		for (int k = 0; k < 60 * 90 && told < 0.f; ++k)
		{
			Pad p; if (GetBand(b).beasts) { p.move = Norm(Flat(P(r, i).pos - r.g.stride.pos)); }
			r.Tick(p);
			for (const Event& e : r.g.events) { if (e.type == Ev::Omen && e.a == static_cast<int>(o)) { told = Dist2D(Lead(r, i), r.g.stride.pos); off = std::fabs(Wrap180(DirYaw(Lead(r, i) - r.g.stride.pos) - DirYaw(e.pos - r.g.stride.pos))); } }
			bool aware = false;
			for (const Fighter& f : r.d.foes) { aware = aware || (f.encounter == kParties + i && f.aware); }
			CHECK(!aware);
			if (aware) { break; }
		}
		CHECKM(told > 4500.f, "%s gave no sign", GetBand(b).id); CHECKM(off < 25.f, "the sign of %s came from %.0f degrees away", GetBand(b).id, D(off));
		CHECK(!r.g.signs.empty() || told < 0.f);
		std::printf("  %-8s told of itself at %.0f m\n", GetBand(b).id, D(told / kM));
	}
	// After dark a patrol carries a light that can be seen from far away.
	Begin(r); r.g.prog.hour = 22.f; r.Run(1.f);
	const int i = Bring(r, Band::Patrol, 18000.f);
	r.Run(0.5f);
	CHECK(r.g.sky.Dark() && r.g.glims.size() == 1);
	r.g.prog.hour = 12.f; r.Run(1.f); CHECK(r.g.glims.empty()); (void)i;
}

// ---- Peace ----

static void Peace()
{
	Rig r; Begin(r);
	const int i = Bring(r, Band::Patrol);
	CHECK(i >= 0 && Wait(r, i, 60.f));
	// A real fight, to its end.
	for (int k = 0; k < 60 * 60 && !r.Foes(); ++k) { Pad p; p.move = Norm(Flat(Lead(r, i) - r.g.stride.pos)); r.Tick(p); }
	CHECK(r.Clear(150.f)); r.Run(1.f);
	CHECKM(r.g.quiet > 110.f, "quiet for %.0f s", D(r.g.quiet));
	// Everybody may come now, and nobody does until it is over.
	for (Party& p : r.g.roads.parties) { if (p.on && p.Alive(false) > 0) { p.duty = Duty::Walk; } }
	int met = 0;
	const float until = r.g.quiet - 2.f;
	for (float t = 0.f; t < until; t += 1.f / 60.f) { r.Tick(); for (const Party& p : r.g.roads.parties) { met += p.out && p.Alive(true) > 0 ? 1 : 0; } }
	CHECKM(met == 0, "somebody came during the quiet");
	// A third of the time the road is calm by rule, and a place of rest always is.
	int calm = 0;
	for (int k = 0; k < 390; ++k) { r.g.prog.seconds = static_cast<double>(k) * 10.0; calm += r.g.CalmRide() ? 1 : 0; }
	CHECKM(calm == 130, "%d of 390 moments are calm", calm);
	const Vec3 rest = r.world.FindThing("shrine-cedar")->pos;
	Begin(r); Busy(r);
	r.Teleport(rest + Vec3(300.f, 0.f, 0.f));
	int near = 0;
	for (int k = 0; k < 60 * 240; ++k) { r.Tick(); for (const Fighter& f : r.d.foes) { near += f.encounter >= kParties && Dist2D(f.pos, rest) < 4000.f ? 1 : 0; } }
	CHECKM(near == 0, "somebody hostile stood in a place of rest");
}

static void Beasts()
{
	for (const bool loud : {false, true})
	{
		Rig r; Begin(r);
		const int i = Bring(r, Band::Pack, 12000.f);
		for (int k = 0; k < 60 * 60 && !P(r, i).out; ++k) { Pad p; p.move = Norm(Flat(P(r, i).pos - r.g.stride.pos)); r.Tick(p); }
		CHECK(P(r, i).out);
		const int all = Men(r, i);
		const Vec3 bang = Lead(r, i) + Vec3(1500.f, 0.f, 0.f);
		if (loud) { r.g.Loud(bang, 5200.f); }
		r.Run(5.f);
		const int gone = static_cast<int>(r.g.roads.errands.size());
		CHECKM(loud ? gone == all : gone == 0, "%d of %d ran", gone, all);
		if (loud) { float d = 1e9f; for (const Errand& e : r.g.roads.errands) { d = std::min(d, Dist2D(e.pos, bang)); } CHECKM(d > 2500.f, "only %.0f m away", D(d / kM)); }
	}
	// A shot does the same to deer and to people, and they come back.
	Rig r; Begin(r); Alone(r, -1);
	const int deer = r.world.ThingIndex("deer-03");
	CHECK(deer >= 0);
	const size_t n = static_cast<size_t>(deer);
	r.Teleport(r.world.things[n].pos + Vec3(3500.f, 0.f, 0.f)); r.Run(0.5f);
	const Vec3 was = r.g.ThingPos(n), gun = was + Vec3(900.f, 0.f, 0.f);
	CHECK(r.g.folk[n].mood == Folk::Mood::Stroll);
	r.g.Loud(gun, 5200.f);
	r.Run(2.5f);
	CHECK(r.g.folk[n].mood == Folk::Mood::Flee); CHECKM(Dist2D(r.g.ThingPos(n), gun) > Dist2D(was, gun) + 900.f, "the deer stayed at %.0f m", D(Dist2D(r.g.ThingPos(n), gun) / kM));
	for (int k = 0; k < 60 * 90 && r.g.folk[n].mood != Folk::Mood::Stroll; ++k) { r.Tick(); }
	CHECK(r.g.folk[n].mood == Folk::Mood::Stroll);
}

// ---- Company ----

static bool Greet(Rig& r, int party)
{
	for (int k = 0; k < 60 * 80; ++k)
	{
		const Vec3 at = Lead(r, party);
		Pad p;
		if (Dist2D(at, r.g.stride.pos) > 200.f) { p.move = Norm(Flat(at - r.g.stride.pos)); p.sprint = Dist2D(at, r.g.stride.pos) > 1500.f; }
		if (r.g.prompt.verb == Verb::Hail && r.g.prompt.thing == party) { p.interact = true; r.Tick(p); return r.g.barter == party; }
		r.Tick(p);
	}
	return false;
}

static void Trade()
{
	Rig r; Begin(r);
	for (const Outpost& o : r.world.outposts) { r.g.prog.freed.insert(o.id); }
	r.g.roads.Deal(1, r.g.prog.freed, {}, {});
	const int i = Bring(r, Band::Merchant, 11500.f);
	CHECK(i >= 0 && Wait(r, i, 60.f));
	CHECK(r.g.carts.size() == 1);
	CHECK(Greet(r, i));
	Wardrobe& w = r.g.prog.wardrobe;
	w.silver = 500; r.d.hero.heals = 1;
	const std::vector<Bargain> offers = r.g.Offers();
	CHECK(offers.size() == 4 && offers[0].can && offers[1].price > 0 && offers[2].price > offers[1].price);
	const int scrap = w.salvage, bars = w.ingots;
	Pad p; p.art = 0; r.Tick(p); CHECK(r.d.hero.heals == 2 && w.silver == 500 - offers[0].price);
	p.art = 1; r.Tick(p); CHECK(w.salvage == scrap + 3);
	p.art = 2; r.Tick(p); CHECK(w.ingots == bars + 1 && w.silver == 500 - offers[0].price - offers[1].price - offers[2].price);
	// One try at haggling, and it moves the price one way or the other.
	p.art = 3; r.Tick(p);
	const std::vector<Bargain> after = r.g.Offers();
	CHECKM(after[1].price != offers[1].price, "haggling changed nothing"); CHECK(after[3].text != offers[3].text);
	w.silver = 0; p.art = 2; r.Tick(p); CHECK(w.ingots == bars + 1 && w.silver == 0);
	// News is free and marks a place. The people stand still while they talk, and walk on afterwards.
	for (Party& q : r.g.roads.parties) { if (q.band == Band::Pack) { q.duty = Duty::Walk; q.pos = r.g.stride.pos + Vec3(30000.f, 0.f, 0.f); } }
	p.art = 3; r.Tick(p); CHECK(r.g.hearsay.size() == 1);
	const Vec3 at = Lead(r, i);
	r.Run(3.f); CHECK(Dist2D(at, Lead(r, i)) < 60.f && r.g.barter == i);
	Pad bye; bye.interact = true; r.Tick(bye); CHECK(r.g.barter < 0);
	r.Run(14.f); CHECKM(Dist2D(at, Lead(r, i)) > 500.f, "they walked %.0f cm on", D(Dist2D(at, Lead(r, i))));
	// Prices fall as the region comes free.
	Rig q; Begin(q);
	const int k = Bring(q, Band::Merchant, 11500.f);
	CHECK(k >= 0 && Wait(q, k, 60.f) && Greet(q, k));
	const int dear = q.g.Offers()[2].price;
	for (const Outpost& o : q.world.outposts) { q.g.prog.freed.insert(o.id); }
	CHECKM(q.g.Offers()[2].price < dear, "%d silver before and after", dear);
	// Farmers have bread and stories.
	Begin(r); r.g.roads.Deal(0, {}, {}, {});
	const int f = Bring(r, Band::Walkers, 11500.f);
	CHECK(f >= 0 && Wait(r, f, 60.f) && Greet(r, f));
	r.d.hero.hp = 40.f; w.silver = 20;
	p.art = 1; r.Tick(p); CHECK(r.d.hero.hp > 70.f && r.g.prog.wardrobe.silver == 12);
	// A fight ends every conversation, and they hide until it is over.
	const int foe = r.d.AddFoe(Foe::Watchman, r.g.stride.pos + Vec3(500.f, 0.f, 0.f), 180.f, 5000);
	r.d.Find(foe)->aware = true; r.Run(0.5f);
	CHECK(r.g.barter < 0); CHECK(r.g.passers.empty() || r.g.passers[0].mood == Passer::Mood::Cower);
	r.d.Remove(foe); r.Run(14.f); CHECK(r.g.passers.empty() || r.g.passers[0].mood == Passer::Mood::Go);
	// Between a shrine and a farmer the nearer one is meant.
	Alone(r, -1);
	const Vec3 shrine = r.world.FindThing("shrine-cedar")->pos;
	r.Teleport(shrine + Vec3(150.f, 0.f, 0.f)); r.Run(0.3f); CHECK(r.g.prompt.verb == Verb::Rest);
	for (const float gap : {235.f, 60.f})
	{
		Passer man; man.party = f; man.mood = Passer::Mood::Stand; man.pos = r.g.stride.pos + Vec3(0.f, gap, 0.f);
		r.g.passers.assign(1, man); r.Tick();
		CHECKM(r.g.prompt.verb == (gap > 200.f ? Verb::Rest : Verb::Hail), "a farmer at %.0f cm: '%s'", D(gap), r.g.prompt.text.c_str());
	}
}

/** Farmers in a downpour. */
static void Farmers()
{
	Rig r; Begin(r);
	int i = -1;
	for (int n = 1; n < 9 && i < 0; ++n) { r.g.prog.night = n; r.g.roads.Deal(n, {}, {}, {}); i = Bring(r, Band::Walkers); }
	CHECK(i >= 0 && Wait(r, i, 60.f) && !r.g.passers.empty());
	if (r.g.passers.empty()) { return; }
	const auto Weather_ = [&r](Region reg, bool wet)
	{
		for (double s = 400.0; s < 100000.0; s += 5.0)
		{
			bool ok = true;
			for (double k = 0.0; k <= 40.0; k += 10.0) { const float v = Sky::RainOver(reg, s + k); ok = ok && (wet ? v > 0.8f : v < 0.05f); }
			if (ok) { r.g.prog.seconds = s; r.g.sky.rain = Sky::RainOver(reg, s); return; }
		}
	};
	const Region here = World::RegionAt(r.g.stride.pos);
	const auto Pace_ = [&r, i] { r.Run(3.f); const Vec3 a = Lead(r, i); r.Run(5.f); return Dist2D(a, Lead(r, i)) / 5.f; };
	Weather_(here, false); const float slow = Pace_();
	Weather_(here, true); const float fast = Pace_();
	CHECKM(slow > 60.f && fast > slow * 1.25f, "%.0f cm/s dry, %.0f in the rain", D(slow), D(fast));
	// In a street with eaves they stand still under them until it is over.
	const Vec3 street = OnLand(-2.6f, -40.f);
	r.g.stride.pos = street + Vec3(0.f, -3500.f, 0.f);
	for (Passer& q : r.g.passers) { q.pos = street + Vec3(0.f, 120.f * static_cast<float>(q.man), 0.f); q.sought = q.dry = false; }
	r.Run(0.2f);
	const auto Roof_ = [&r] { int n = 0; for (const Passer& q : r.g.passers) { n += r.world.Ray(q.pos + Vec3(0.f, 0.f, 175.f), q.pos + Vec3(0.f, 0.f, 1500.f)).hit ? 1 : 0; } return n; };
	Weather_(Region::Crownreach, true); r.Run(14.f);
	const Vec3 wait = Lead(r, i); const int under = Roof_(), all = static_cast<int>(r.g.passers.size());
	r.Run(4.f);
	CHECKM(all > 0 && under > 0 && under * 2 >= all, "%d of %d under a roof", under, all); CHECKM(Dist2D(wait, Lead(r, i)) < 60.f, "they do not wait");
	Weather_(Region::Crownreach, false); r.Run(12.f);
	CHECKM(Dist2D(wait, Lead(r, i)) > 200.f, "they never go on");
	std::printf("  %.0f cm/s in dry weather, %.0f in a downpour. %d of %d under a roof in the street\n", D(slow), D(fast), under, all);
}

static void Events()
{
	Rig r;
	const auto Night = [&r](Band b) { Begin(r); for (int n = 1; n < 9; ++n) { r.g.prog.night = n; r.g.roads.Deal(n, {}, {}, {}); if (std::any_of(r.g.roads.parties.begin(), r.g.roads.parties.end(), [b](const Party& p) { return p.on && p.band == b; })) { break; } } const int i = Bring(r, b, 12200.f); CHECKM(i >= 0 && Wait(r, i, 20.f), "no %s", GetBand(b).id); return i; };
	const auto Win = [&r](int i) { for (Fighter& f : r.d.foes) { if (f.encounter == kParties + i && f.Alive()) { Fell(f); } } r.Run(1.f); };

	// Somebody on the road with dogs round him.
	int i = Night(Band::Traveller);
	const std::string id = "road-" + std::string(GetRegion(P(r, i).region).id) + "-1";
	CHECK(r.d.allies.size() == 1 && r.g.passers.size() == 1 && r.g.passers[0].mood == Passer::Mood::Cower);
	const int xp = r.g.prog.level * 100000 + r.g.prog.xp;
	r.Run(5.f); CHECK(Dist2D(r.g.passers[0].pos, P(r, i).pos) < 1500.f);
	Win(i);
	CHECK(r.d.allies.empty() && r.g.prog.rescued.count(id) == 1 && r.Said(NoteKind::Reward, "A traveller is safe") == 1 && r.g.prog.level * 100000 + r.g.prog.xp >= xp + 150);
	const Vec3 at = Lead(r, i);
	r.Run(20.f); CHECKM(Dist2D(at, Lead(r, i)) > 500.f, "the traveller did not go home"); CHECK(r.Said(NoteKind::Reward, "A traveller is safe") == 1);
	r.g.prog.safe = r.g.stride.pos;
	std::string e, text = r.g.SaveText(); CHECK(r.g.LoadGame(text, "", e) && r.g.SaveText() == text && r.g.prog.rescued.count(id) == 1);

	// A caravan: saved, it pays. Watched from the bushes, it is robbed.
	i = Night(Band::Caravan);
	CHECK(r.g.passers.size() == 2 && Men(r, i) == 3 && r.g.carts.size() == 1);
	const int silver = r.g.prog.wardrobe.silver;
	Win(i);
	CHECK(r.g.prog.wardrobe.silver >= silver + 60 && P(r, i).duty == Duty::Walk && !r.g.carts[0].empty);
	const Vec3 cart = r.g.carts[0].pos;
	r.Run(15.f); CHECKM(Dist2D(cart, r.g.carts[0].pos) > 400.f, "the cart stands");
	i = Night(Band::Caravan);
	const int before = r.g.prog.wardrobe.silver;
	r.Run(95.f);
	CHECK(r.g.carts.empty() || r.g.carts[0].empty); CHECK(P(r, i).duty != Duty::Halt && r.g.prog.wardrobe.silver == before);

	// Robbers lie beside the road with a broken cart for bait. Once they are gone it is worth a look.
	i = Night(Band::Ambush);
	CHECK(r.g.carts.size() == 1 && r.g.carts[0].kind == Cart::Kind::Broken);
	float side = 1e9f;
	for (const Fighter& f : r.d.foes) { if (f.encounter == kParties + i) { side = std::min(side, Dist2D(f.pos, r.g.carts[0].pos)); } }
	CHECKM(side > 350.f, "they stand %.0f cm from the bait", D(side));
	Win(i);
	r.Teleport(r.g.stride.pos); r.Run(0.2f);
	Rig q; Begin(q);
	const int k = Bring(q, Band::Escort, 12000.f, true, 0, true);
	CHECK(k >= 0 && Wait(q, k, 60.f) && q.g.carts.size() == 1);
	for (Fighter& f : q.d.foes) { if (f.encounter == kParties + k && f.Alive()) { Fell(f); } }
	q.Run(1.f);
	for (int n = 0; n < 60 * 40 && q.g.prompt.verb != Verb::Loot; ++n) { Pad p; p.move = Norm(Flat(q.g.carts[0].pos - q.g.stride.pos)); p.sprint = Dist2D(q.g.carts[0].pos, q.g.stride.pos) > 800.f; q.Tick(p); }
	const int had = q.g.prog.wardrobe.silver;
	CHECK(q.Press(Verb::Loot)); CHECK(q.g.prog.wardrobe.silver >= had + 50); q.Tick(); CHECK(!q.Press(Verb::Loot));
}

static void Hunters()
{
	Rig r; Begin(r);
	for (const int k : Lands(r.world))
	{
		const Region reg = static_cast<Region>(k);
		Begin(r);
		// The three signs, read in turn. Each one points at the next.
		for (const Traffic::Clue& c : r.g.roads.clues)
		{
			if (c.region != reg) { continue; }
			Alone(r, -1);
			CHECK(r.g.ClueShown(c));
			r.Teleport(c.pos + Vec3(120.f, 0.f, 0.f)); r.Run(0.3f);
			const size_t heard = r.g.hearsay.size();
			CHECKM(r.Press(Verb::Study), "cannot read %s", c.id.c_str());
			CHECK(!r.g.ClueShown(c) && r.g.hearsay.size() == heard + 1);
		}
		int i = -1;
		for (size_t n = 0; n < r.g.roads.parties.size(); ++n) { if (r.g.roads.parties[n].band == Band::Hunter && r.g.roads.parties[n].region == reg) { r.g.roads.parties[n].duty = Duty::Walk; i = static_cast<int>(n); } }
		for (size_t n = 0; n < r.g.roads.parties.size(); ++n) { if (r.g.roads.parties[n].region != reg) { r.g.roads.parties[n].duty = Duty::Gone; } }
		CHECK(Bring(r, Band::Hunter, 12000.f) == i);
		for (int n = 0; n < 60 * 90 && !P(r, i).out; ++n) { Pad p; p.move = Norm(Flat(P(r, i).pos - r.g.stride.pos)); r.Tick(p); }
		CHECKM(P(r, i).out, "%s never came", r.g.HunterName(reg));
		Fighter* boss = nullptr;
		for (Fighter& f : r.d.foes) { if (f.encounter == kParties + i && f.elite) { boss = &f; } }
		CHECK(boss && boss->maxHp > 1.9f * GetFoe(boss->kind).health && std::strcmp(boss->title, r.g.HunterName(reg)) == 0);
		if (!boss) { continue; }
		const Wardrobe before = r.g.prog.wardrobe;
		boss->act = Act::Dead; boss->hp = 0.f; boss->t = 0.f;
		r.Run(0.3f);
		CHECKM(r.g.prog.wardrobe.silver >= before.silver + 320 && r.g.prog.wardrobe.ingots >= before.ingots + 2, "no hoard"); CHECK(!r.g.HunterAlive(reg));
		// Never again: not after a load, and not on another night.
		const int now = r.g.prog.wardrobe.silver;
		r.g.prog.safe = r.g.stride.pos;
		std::string e; const std::string text = r.g.SaveText(); CHECK(r.g.LoadGame(text, "", e) && r.g.SaveText() == text);
		CHECK(!P(r, i).on); r.g.NewNight(); CHECK(!P(r, i).on && r.g.prog.wardrobe.silver == now);
	}
}

// ---- Long rides ----

struct Diary
{
	std::map<std::string, int> met;
	std::map<int, int> seen;             // hostile groups by region
	float last = -1e9f, longest = 0.f, shortest = 1e9f, time = 0.f;
	int near = 0, inQuiet = 0, twice = 0, inRest = 0, signs = 0, warned = 0, walls = 0;
	std::set<int> bodies, out;
	std::map<int, float> told;
	std::vector<float> gaps;
};
static void Watch(Rig& r, Diary& d, float dt)
{
	Game& g = r.g;
	d.time += dt;
	for (const Event& e : g.events) { if (e.type == Ev::Omen) { ++d.signs; d.walls += e.b; } }
	int groups = 0;
	for (size_t i = 0; i < g.roads.parties.size(); ++i)
	{
		const Party& p = g.roads.parties[i];
		const int id = static_cast<int>(i);
		if ((p.told & ~(1u << 20)) != 0u && !d.told.count(id)) { d.told[id] = d.time; }
		if (!p.out) { d.out.erase(id); if (!p.on || p.duty == Duty::Gone) { d.told.erase(id); } continue; }
		groups += p.Alive(true) > 0 ? 1 : 0;
		if (!d.out.insert(id).second) { continue; }
		++d.met[GetBand(p.band).id];
		const float far = Dist2D(Lead(r, id), g.stride.pos);
		d.near += far < 5900.f ? 1 : 0;
		if (p.Alive(true) == 0) { continue; }
		++d.seen[static_cast<int>(p.region)];
		d.inQuiet += g.quiet > 0.5f || (g.CalmRide() && p.band != Band::Relief) ? 1 : 0;
		d.inRest += g.roads.InRest(p.pos) ? 1 : 0;
		if (d.last > -1e8f) { d.gaps.push_back(d.time - d.last); d.shortest = std::min(d.shortest, d.time - d.last); }
		d.last = d.time;
	}
	if (groups > 0) { d.longest = std::max(d.longest, d.time - d.last); }
	d.twice += groups > 1 ? 1 : 0;
	for (const Fighter& f : g.duel.foes)
	{
		if (f.encounter < kParties || !d.bodies.insert(f.id).second) { continue; }
		// Nobody appears close by.
		d.near += Dist2D(f.pos, g.stride.pos) < 5900.f ? 1 : 0;
	}
}
static bool Saddle(Rig& r)
{
	for (int go = 0; go < 3 && !r.g.Riding(); ++go)
	{
		Pad call; call.mount = true;
		if (!r.g.steed.Near(r.g.stride.pos)) { r.Tick(call); }
		for (int k = 0; k < 300 && !r.g.steed.Near(r.g.stride.pos); ++k) { Pad p; if (r.g.steed.Out()) { p.move = Norm(Flat(r.g.steed.pos - r.g.stride.pos)); } r.Tick(p); }
		r.Tick(call); r.Run(0.7f);
	}
	return r.g.Riding();
}
/** Along every main road of the map, on horseback, past everybody. In the last part she fights whoever sees her. */
static void Rides(int part)
{
	const bool brave = part == 2;
	Rig r; Begin(r, !brave);
	size_t road = 0, bend = 0;
	float brawl = 0.f, scrap = 0.f, peace = 1e9f, since = -1.f;
	int wins = 0;
	// Some roads cross an arena. Its guardian is beaten already.
	for (int b = 0; b < kBosses; ++b) { r.g.prog.AwardBoss(static_cast<Boss>(b)); }
	r.g.NewNight(); r.g.NewNight();
	for (int n = 0; n < part; ++n) { r.g.NewNight(); }
	Diary d;
	const float dt = 1.f / 60.f;
	std::map<int, float> spent;
	float saddle = 0.f;
	int jumps = 0;
	for (int round = 0; round < 2; ++round)
	{
		for (size_t k = 0; k < r.world.roads.size(); ++k)
		{
			std::vector<Vec3> way = r.world.roads[k];
			if ((round + part) % 2) { std::reverse(way.begin(), way.end()); }
			Vec3 at = way[0]; at.z = r.world.MeshHeight(at.x, at.y);
			r.Teleport(at, DirYaw(way[1] - way[0])); r.Run(0.5f);
			size_t i = 1;
			float still = 0.f;
			int tries = 0;
			Saddle(r);
			float best = 1e9f;
			while (i < way.size())
			{
				r.d.hero.hp = r.d.hero.MaxHp(r.g.book);
				// How long the road stays quiet after a group that she has beaten.
				const size_t before = d.gaps.size();
				const float then = r.g.quiet;
				const auto Peace_ = [&] { if (r.g.quiet > then + 60.f) { since = d.time; ++wins; } if (d.gaps.size() > before && since >= 0.f) { peace = std::min(peace, d.time - since); since = -1.f; } };
				// A slinger on a roof cannot be reached from the road. After a minute on one stretch she rides on.
				if (i != bend || k != road) { bend = i; road = k; scrap = 0.f; }
				if (brave && r.Foes() && scrap < 60.f) { r.Fight(); Watch(r, d, dt); Peace_(); brawl += dt; scrap += dt; still = 0.f; best = 1e9f; continue; }
				if (brave && !r.g.Riding() && !r.d.InFight()) { Saddle(r); }
				Pad p;
				p.move = Norm(Flat(way[i] - r.g.stride.pos));
				p.turn = Clamp(Wrap180(DirYaw(p.move) - r.g.lens.yaw), -4.f, 4.f);
				r.Tick(p);
				Watch(r, d, dt); Peace_();
				spent[static_cast<int>(World::RegionAt(r.g.stride.pos))] += dt; saddle += r.g.Riding() ? dt : 0.f;
				if (Dist2D(r.g.stride.pos, way[i]) < 420.f) { ++i; still = 0.f; tries = 0; best = 1e9f; if (!r.g.Riding()) { Saddle(r); } continue; }
				const float left = Dist2D(r.g.stride.pos, way[i]);
				if (left < best - 200.f) { best = left; still = 0.f; }
				if ((still += dt) > 4.f)
				{
					// Stuck at a gap or a gate: go on behind it, as somebody who knows the way would.
					Vec3 q = Mix(r.g.stride.pos, way[i], std::min(1.f, 4000.f / std::max(left, 1.f)));
					q.z = r.world.MeshHeight(q.x, q.y);
					r.Teleport(q, DirYaw(way[i] - q)); Saddle(r); ++jumps;
					best = 1e9f;
					if (Dist2D(q, way[i]) < 450.f || ++tries > 12) { ++i; tries = 0; }
					still = 0.f;
				}
			}
		}
	}
	int groups = 0, all = 0;
	for (const auto& [name, n] : d.met) { std::printf("  %-10s %d\n", name.c_str(), n); all += n; }
	for (const auto& [k, n] : d.seen) { groups += n; }
	for (const auto& [k, t] : spent) { std::printf("  %-18s %4.0f s, %d hostile groups\n", GetRegion(static_cast<Region>(k)).name, D(t), d.seen[k]); }
	std::sort(d.gaps.begin(), d.gaps.end());
	std::printf("  %.0f min, %.0f in the saddle, %d gaps: %d groups, %d hostile, %.1f min between two, %d signs\n", D(d.time / 60.f), D(saddle / 60.f), jumps, all, groups, D(d.time / 60.f / static_cast<float>(std::max(groups, 1))), d.signs);
	if (brave)
	{
		std::printf("  %d groups beaten, %.0f s of fighting, never less than %.0f s of peace after one\n", wins, D(brawl), D(peace));
		CHECKM(wins >= 4, "she only beat %d groups", wins); CHECKM(peace > 100.f, "the next ones came after %.0f s", D(peace)); CHECKM(brawl < d.time * 0.5f, "%.0f of %.0f s in a fight", D(brawl), D(d.time));
	}
	else { CHECKM(saddle > d.time * 0.6f, "only %.0f s in the saddle", D(saddle)); }
	CHECKM(d.walls > 0 && d.walls < d.signs, "%d of %d signs came from behind something", d.walls, d.signs);
	CHECKM(d.near == 0, "%d appeared within sixty metres", d.near);
	CHECKM(d.inQuiet == 0, "%d came during a quiet time", d.inQuiet);
	CHECKM(d.inRest == 0, "%d came into being in a place of rest", d.inRest);
	CHECKM(d.twice == 0, "two hostile groups at once in %d frames", d.twice);
	CHECKM(groups >= 5, "only %d hostile groups", groups); CHECKM(all - groups >= 3, "only %d peaceful ones", all - groups);
	CHECKM(static_cast<float>(groups) * 60.f < d.time, "%d hostile groups in %.0f s is too many", groups, D(d.time));
}

// ---- What is seen and heard of it ----

/** Puts her nearer to them without a journey, which would send everybody home. */
static void Closer(Rig& r, const Vec3& to, float gap)
{
	const float yaw = DirYaw(to - r.g.stride.pos);
	Vec3 at = to - YawDir(yaw) * gap;
	at.z = r.world.MeshHeight(at.x, at.y) + 5.f;
	r.g.stride.pos = at; r.g.stride.vel = {}; r.g.lens.yaw = yaw;
}
static void Looks()
{
	const auto Pieces = [](const Cast& c, Piece p) { int n = 0; for (const Model& m : c.models) { n += !m.gear && m.mesh == static_cast<int>(p) ? 1 : 0; } return n; };
	const auto Horses = [](const Cast& c) { int n = 0; for (const std::unique_ptr<Body>& b : c.bodies) { n += b->steed ? 1 : 0; } return n; };
	// A courier sits on a horse, holds its reins and rides at its height.
	{
		Rig r; Begin(r);
		const int i = Bring(r, Band::Courier); CHECK(i >= 0 && Wait(r, i, 40.f));
		Cast cast; Effects fx;
		size_t beats = 0;
		const Vec3 on = Lead(r, i);
		Closer(r, on, 6500.f);
		for (int k = 0; k < 90; ++k) { r.Tick(); cast.Tick(1.f / 60.f, r.g); fx.Tick(1.f / 60.f, r.g, cast); beats += cast.hooves.size(); }
		const Body* rider = nullptr;
		for (const Fighter& f : r.d.foes) { if (f.mounted) { rider = cast.Find(Cast::kFoeKey + f.id); } }
		int riders = 0;
		for (const Fighter& f : r.d.foes) { riders += f.mounted ? 1 : 0; }
		CHECK(rider && rider->pose.horse && rider->pose.gait == Gait::Ride && Horses(cast) == riders);
		if (rider) { const float up = rider->anim.World(Joint::Pelvis).pos.z - rider->pose.pos.z; CHECKM(up > 120.f && up < 230.f, "the rider sits at %.0f cm", D(up)); }
		CHECKM(beats >= 4, "%d hoofbeats", static_cast<int>(beats));
		for (const std::unique_ptr<Body>& b : cast.bodies) { if (b->steed) { CHECK(b->rider > 0 && b->rein[0].p.size() > 4); } }
	}
	// By night somebody of a patrol carries a light, and far away only that is seen.
	{
		Rig r; Begin(r); r.g.prog.hour = 23.f; r.Tick();
		const int i = Bring(r, Band::Patrol); CHECK(i >= 0);
		r.Run(0.5f); CHECK(r.g.sky.Dark() && !r.g.glims.empty());
		CHECK(Wait(r, i, 40.f));
		const Vec3 on = Lead(r, i);
		Closer(r, on, 7000.f);
		Cast cast; for (int k = 0; k < 30; ++k) { r.Tick(); cast.Tick(1.f / 60.f, r.g); }
		CHECKM(cast.lights.size() == 1 && Pieces(cast, Piece::Torch) == 1, "%d lights", static_cast<int>(cast.lights.size()));
		if (!cast.lights.empty()) { const float up = cast.lights[0].z - Lead(r, i).z; CHECKM(up > 80.f && up < 230.f, "held at %.0f cm", D(up)); }
		r.g.prog.hour = 12.f; r.Tick(); cast.Tick(1.f / 60.f, r.g); CHECK(cast.lights.empty() && r.g.glims.empty());
	}
	// Carts have a horse in front, and a broken one has none.
	for (const Band b : {Band::Escort, Band::Merchant, Band::Ambush})
	{
		Rig r; Begin(r);
		if (b == Band::Merchant) { for (const Outpost& o : r.world.outposts) { r.g.prog.freed.insert(o.id); } r.g.roads.Deal(1, r.g.prog.freed, {}, {}); }
		int i = -1;
		for (int n = 1; n < 9 && i < 0; ++n) { r.g.prog.night = n; r.g.roads.Deal(n, r.g.prog.freed, {}, {}); i = Bring(r, b, b == Band::Ambush ? 12200.f : 15500.f); }
		CHECKM(i >= 0 && Wait(r, i, 60.f), "%s", GetBand(b).id);
		if (r.g.carts.empty()) { CHECKM(false, "%s has no cart", GetBand(b).id); continue; }
		const Vec3 on = r.g.carts[0].pos;
		Closer(r, on, 6500.f);
		Cast cast; for (int k = 0; k < 30; ++k) { r.Tick(); cast.Tick(1.f / 60.f, r.g); }
		if (r.g.carts.empty()) { CHECKM(false, "%s lost its cart", GetBand(b).id); continue; }
		const bool pack = r.g.carts[0].kind == Cart::Kind::Pack;
		CHECKM(Horses(cast) == (b == Band::Ambush ? 0 : 1), "%s: %d horses", GetBand(b).id, Horses(cast));
		// Nobody walks between the shafts or under the wheels.
		r.Run(3.f);
		const Cart& c = r.g.carts[0];
		const auto Clear_ = [&c](const Vec3& p) { const Vec3 o = p - c.pos; const float x = Dot(o, YawDir(c.yaw)); return x < -150.f || x > 430.f || std::fabs(Dot(o, YawRight(c.yaw))) > 105.f; };
		if (c.kind == Cart::Kind::Cart) { for (const Fighter& f : r.d.foes) { CHECKM(Clear_(f.pos), "%s: a guard walks in the cart", GetBand(b).id); } for (const Passer& q : r.g.passers) { CHECKM(Clear_(q.pos), "%s: somebody walks in the cart", GetBand(b).id); } }
		CHECKM(pack ? Pieces(cast, Piece::Sacks) >= 3 : Pieces(cast, Piece::Cart) + Pieces(cast, Piece::CoveredCart) == 1, "%s", GetBand(b).id);
	}
	// Signs of a hunter, tracks on the ground, and birds in the air.
	{
		Rig r; Begin(r);
		Effects fx; Cast cast;
		for (const Traffic::Clue& c : r.g.roads.clues)
		{
			if (c.region != Region::CedarVale) { continue; }
			r.Teleport(c.pos + Vec3(300.f, 0.f, 0.f), 180.f); r.Run(0.1f); cast.Tick(1.f / 60.f, r.g); fx.Build(r.g.stride.pos + Vec3(0.f, 0.f, 170.f), {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, r.g);
			if (c.kind < 2) { CHECKM(Pieces(cast, c.kind == 0 ? Piece::BeamPole : Piece::Rock) == 1, "%s cannot be seen", c.id.c_str()); }
			else { CHECKM(fx.quads[2].size() >= 9 * 4, "%d quads of tracks", static_cast<int>(fx.quads[2].size())); }
		}
		r.g.events.clear(); r.g.events.push_back({Ev::Omen, r.g.stride.pos + Vec3(5000.f, 0.f, 0.f), {1.f, 0.f, 0.f}, static_cast<int>(Omen::Birds), 0, 50.f, ""});
		Effects air; air.density = 0.f; air.Tick(1.f / 60.f, r.g, cast); r.g.events.clear();
		air.Build(r.g.stride.pos, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, r.g); const size_t still = air.quads[2].size();
		CHECKM(still >= 11 * 4, "%d", static_cast<int>(still));
		float high = 0.f; for (int k = 0; k < 120; ++k) { air.Tick(1.f / 60.f, r.g, cast); }
		air.Build(r.g.stride.pos, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, r.g); for (const FxVertex& v : air.quads[2]) { high = std::max(high, v.p.z - r.g.stride.pos.z); }
		CHECKM(high > 700.f, "the birds are only %.0f cm up", D(high));
	}
	// Every sign that has a voice has a sound, and a far one is softer than a near one.
	{
		Rig r; Begin(r);
		for (int k = 0; k < static_cast<int>(Omen::Count); ++k)
		{
			const Omen o = static_cast<Omen>(k);
			CHECK(OmenText(o)[0]);
			if (o == Omen::Tracks || o == Omen::Lantern || o == Omen::Thunder) { continue; }
			Event e{Ev::Omen, {}, {}, k, 0, 30.f, ""};
			const Heard near = Hear(e, r.d); e.v = 180.f; const Heard far = Hear(e, r.d);
			CHECKM(near.sound >= 0 && far.volume < near.volume, "%s", OmenText(o));
			e.b = 1; CHECKM(Hear(e, r.d).volume < far.volume * 0.7f, "%s is as loud behind a wall", OmenText(o));
		}
		CHECK(Hear(Event{Ev::Thunder, {}, {}, 0, 0, 900.f, ""}, r.d).sound < 0 && Hear(Event{Ev::Thunder, {}, {}, 1, 0, 900.f, ""}, r.d).flat && Hear(Event{Ev::Bang, {}, {}, 0, 0, 1.f, ""}, r.d).sound >= 0);
	}
}

// ---- What must not happen ----

static int Xp(const Rig& r) { int all = r.g.prog.xp; for (int l = 0; l < r.g.prog.level; ++l) { all += Progress::CostOf(l); } return all; }
static void Reload(Rig& r)
{
	r.g.prog.safe = r.g.stride.pos;
	std::string e; const std::string text = r.g.SaveText();
	CHECKM(r.g.LoadGame(text, "", e), "%s", e.c_str()); CHECKM(r.g.SaveText() == text, "a save changed by loading it");
}
/** Stands her on the way of a group again, wherever a load has put it. */
static bool Meet(Rig& r, int i, float gap = 11600.f)
{
	Alone(r, i);
	Party& p = P(r, i);
	const float len = r.g.roads.Length(p), s = p.at + static_cast<float>(p.way) * gap;
	if (s < 0.f || s > len) { p.way = -p.way; }
	const Vec3 me = r.g.roads.Spot(p, Clamp(p.at + static_cast<float>(p.way) * gap, 0.f, len));
	Busy(r); r.Teleport(me, DirYaw(p.pos - me)); p.shy = false; p.wait = 0.f;
	return Wait(r, i, 60.f);
}
/** Whatever was paid for is paid for, however often she loads. */
static void Again()
{
	for (const Band b : {Band::Traveller, Band::Caravan})
	{
		Rig r; Begin(r);
		for (int n = 1; n < 9; ++n) { r.g.prog.night = n; r.g.roads.Deal(n, {}, {}, {}); if (std::any_of(r.g.roads.parties.begin(), r.g.roads.parties.end(), [b](const Party& p) { return p.on && p.band == b; })) { break; } }
		const int i = Bring(r, b, 12200.f);
		CHECK(i >= 0 && Wait(r, i, 20.f));
		for (Fighter& f : r.d.foes) { if (f.encounter == kParties + i && f.Alive()) { Fell(f); } }
		const int poor = Xp(r);
		r.Run(1.f);
		const int xp = Xp(r), silver = r.g.prog.wardrobe.silver; const size_t rescued = r.g.prog.rescued.size();
		CHECK(xp > poor);
		for (int k = 0; k < 3; ++k)
		{
			const float quiet = r.g.quiet;
			Reload(r);
			CHECKM(std::fabs(r.g.quiet - quiet) < 1.5f && quiet > 30.f, "%.0f s of peace before a load, %.0f after it", D(quiet), D(r.g.quiet));
			CHECKM(Meet(r, i), "%s is not on its way any more", GetBand(b).id);
			r.g.quiet = 100.f; r.Run(2.f);
			if (b == Band::Caravan) { r.g.barter = i; const std::vector<Bargain> now = r.g.Offers(); CHECKM(now.size() == 4 && now[1].price < 40, "they have forgotten who saved them"); r.g.barter = -1; }
			CHECKM(Xp(r) == xp && r.g.prog.wardrobe.silver == silver && r.g.prog.rescued.size() == rescued, "%s, load %d: %d XP, %d silver and %d rescued more", GetBand(b).id, k + 1, Xp(r) - xp, r.g.prog.wardrobe.silver - silver, static_cast<int>(r.g.prog.rescued.size() - rescued));
		}
	}
	// A gift is remembered once, and the same news is one mark on the map.
	Rig r; Begin(r); r.g.roads.Deal(0, {}, {}, {});
	const int f = Bring(r, Band::Walkers, 11500.f);
	CHECK(f >= 0 && Wait(r, f, 60.f) && Greet(r, f));
	for (Party& q : r.g.roads.parties) { if (q.band == Band::Pack) { q.duty = Duty::Walk; q.pos = r.g.stride.pos + Vec3(30000.f, 0.f, 0.f); break; } }
	Pad p; p.art = 0; for (int k = 0; k < 20; ++k) { r.Tick(p); }
	CHECKM(r.g.hearsay.size() == 1, "%d marks for one group", static_cast<int>(r.g.hearsay.size()));
	r.g.prog.wardrobe.silver = 500; const int xp = Xp(r);
	p.art = 2; for (int k = 0; k < 20; ++k) { r.Tick(p); }
	CHECKM(Xp(r) == xp + 10 && r.g.prog.wardrobe.silver == 490, "%d XP for %d silver", Xp(r) - xp, 500 - r.g.prog.wardrobe.silver);
	// Men who were sent out and are on their way home stay there through a load.
	Rig q; Begin(q); Alone(q, -1);
	int sent = 0;
	for (int c = 0; c < static_cast<int>(q.world.outposts.size()) && sent < 3; ++c)
	{
		if (!q.g.roads.Relieve(c, q.world.outposts[static_cast<size_t>(c)].road[0] + Vec3(20000.f, 5000.f, 0.f))) { continue; }
		++sent;
		int i = -1; for (size_t k = 0; k < q.g.roads.parties.size(); ++k) { if (q.g.roads.parties[k].band == Band::Relief && q.g.roads.parties[k].camp == c) { i = static_cast<int>(k); } }
		q.Teleport(q.world.FindThing("shrine-white")->pos + Vec3(300.f, 0.f, 0.f));
		for (int k = 0; k < 60 * 400 && !(P(q, i).duty == Duty::Walk && P(q, i).wait <= 0.f); ++k) { q.Tick(); }
		q.Run(3.f);
		const Vec3 was = P(q, i).pos; const float len = q.g.roads.Length(P(q, i));
		q.g.prog.night += 1;                       // the night may have changed since they set out
		const std::vector<Member> men = P(q, i).men;
		Reload(q);
		CHECKM(P(q, i).duty == Duty::Walk && Dist2D(was, P(q, i).pos) < 300.f && std::fabs(q.g.roads.Length(P(q, i)) - len) < 1.f, "camp %d: the load moved them %.0f m, a way of %.0f m is %.0f m now", c, D(Dist2D(was, P(q, i).pos) / kM), D(len / kM), D(q.g.roads.Length(P(q, i)) / kM));
		bool same = men.size() == P(q, i).men.size(); for (size_t k = 0; same && k < men.size(); ++k) { same = men[k].foe == P(q, i).men[k].foe; } CHECKM(same, "camp %d: other men after the load", c);
	}
	CHECK(sent == 3);
}

/** A night begins while somebody rides for help. He keeps his place in his group, and it is dealt again when he has arrived. */
static void Relay()
{
	Rig r; Begin(r);
	const int i = Bring(r, Band::Courier, 15000.f, true, 0, true);
	CHECK(i >= 0 && Wait(r, i, 60.f));
	for (int k = 0; k < 60 * 60 && r.g.roads.errands.empty(); ++k) { r.Tick(); }        // he sees her standing in the road and needs no hint
	CHECKM(r.g.roads.errands.size() == 1 && r.g.roads.errands[0].help, "nobody rode for help");
	if (r.g.roads.errands.empty()) { return; }
	const int man = r.g.roads.errands[0].man, night = r.g.prog.night;
	r.Teleport(r.world.FindThing("shrine-court")->pos + Vec3(300.f, 0.f, 0.f)); r.Tick();
	CHECK(!P(r, i).out);
	for (int n = 0; n < 6; ++n) { r.g.NewNight(); CHECKM(static_cast<int>(P(r, i).men.size()) > man && P(r, i).men[static_cast<size_t>(man)].away, "night %d: another group round the same messenger", n); }
	CHECK(P(r, i).turn == night);
	Reload(r); CHECK(r.g.roads.errands.size() == 1);
	for (int k = 0; k < 60 * 300 && !r.g.roads.errands.empty(); ++k) { r.Tick(); }
	CHECKM(r.g.roads.errands.empty(), "he never arrived"); r.Tick();
	CHECKM(P(r, i).turn == r.g.prog.night, "his group was left in night %d", P(r, i).turn);
	CHECK(std::none_of(P(r, i).men.begin(), P(r, i).men.end(), [](const Member& m) { return m.away; }));
}

/** However a rider dies or is hit, he does not stay in the saddle, and his horse runs off. */
static void Riders()
{
	for (int way = 0; way < 4; ++way)
	{
		Rig r; Begin(r);
		const int i = Bring(r, Band::Courier, 15000.f, true, 0, true);
		CHECK(i >= 0 && Wait(r, i, 60.f));
		Closer(r, Lead(r, i), 6000.f);
		Fighter* f = nullptr;
		for (Fighter& q : r.d.foes) { if (q.mounted && !f) { f = &q; } }
		CHECK(f); if (!f) { continue; }
		const int id = f->id;
		if (way == 3) { f->aware = true; f->lead = r.g.stride.pos; for (int k = 0; k < 300 && r.g.roads.errands.empty(); ++k) { r.Tick(); } CHECK(!r.g.roads.errands.empty()); f = r.d.Find(r.g.roads.errands.empty() ? id : r.g.roads.errands[0].fighter); CHECK(f && f->mounted); if (!f) { continue; } }
		const int who = f->id;
		if (way == 0) { r.d.events.push_back({Ev::Hit, f->pos, {}, who, 0, 1.f, ""}); }
		else if (way == 1) { f->hp = 0.5f; f->burn = 3.f; }
		else { Fell(*f); }
		size_t loose = 0;
		for (int k = 0; k < 150; ++k) { r.Tick(); size_t n = 0; for (const Cart& c : r.g.carts) { n += c.kind == Cart::Kind::Loose ? 1 : 0; } loose = std::max(loose, n); }
		f = r.d.Find(who);
		CHECKM(!f || !f->mounted, "way %d: he sits on his horse, %s", way, f && f->Alive() ? "alive" : "dead"); CHECKM(loose >= 1, "way %d: no horse without a rider", way);
	}
	// Practice posts by a shrine are taken away without taking everybody else along.
	Rig r; Begin(r);
	const int i = Bring(r, Band::Patrol, 15000.f, true, 0, true);
	CHECK(i >= 0 && Wait(r, i, 60.f));
	const int men = Men(r, i);
	r.d.ClearFoes(-3); r.d.ClearFoes(-10); CHECKM(Men(r, i) == men && men > 0, "%d of %d men left", Men(r, i), men);
	// And if they are gone all the same, that is no victory of hers.
	r.d.ClearFoes(); r.Run(0.5f);
	CHECKM(Men(r, i) == (P(r, i).out ? men : 0) && P(r, i).Alive(true) == men && P(r, i).duty != Duty::Gone && r.g.quiet <= 0.f, "%d bodies, %d of %d alive, quiet for %.0f s", Men(r, i), P(r, i).Alive(true), men, D(r.g.quiet));
}

/** The moments and places in which nobody hostile comes into being, however long she waits there. */
static void Places()
{
	Rig r; Begin(r);
	const int i = Bring(r, Band::Patrol, 11500.f, true, 0, true);
	CHECK(i >= 0);
	Party& p = P(r, i);
	const auto Calm_ = [&r](bool on) { while (r.g.CalmRide() != on) { r.g.prog.seconds += 10.0; } };
	Calm_(true);
	for (int k = 0; k < 60 * 40; ++k) { if (!r.g.CalmRide()) { Calm_(true); } p.held = 1.f; r.Tick(); if (p.out) { break; } }
	CHECKM(!p.out, "a patrol came in a calm stretch");
	Calm_(false); r.g.quiet = 0.f; r.Tick();
	CHECKM(Wait(r, i, 20.f), "and none after it");
	// The search party of a camp takes the roads, and the roads lead past shrines.
	Begin(r); Alone(r, -1);
	int tried = 0;
	for (size_t c = 0; c < r.world.outposts.size() && tried < 2; ++c)
	{
		if (!r.g.roads.Relieve(static_cast<int>(c), r.world.FindThing("shrine-harbor")->pos + Vec3(1500.f, 0.f, 0.f))) { continue; }
		Party* q = nullptr;
		for (Party& o : r.g.roads.parties) { if (o.band == Band::Relief && o.camp == static_cast<int>(c)) { q = &o; } }
		if (!q) { continue; }
		bool done = false;
		for (float s = 0.f; s < r.g.roads.Length(*q) && !done; s += 500.f)
		{
			const Vec3 at = r.g.roads.Spot(*q, s);
			if (!r.g.roads.InRest(at, -1500.f)) { continue; }
			for (int k = 0; k < 24 && !done; ++k)
			{
				Vec3 me = at + YawDir(15.f * static_cast<float>(k)) * 11600.f; me.z = r.world.MeshHeight(me.x, me.y);
				if (!Traffic::Stand(r.world, me)) { continue; }
				done = true; ++tried;
				Busy(r); r.Teleport(me, DirYaw(at - me));
				for (int n = 0; n < 60 * 3; ++n) { q->at = s; q->pos = at; q->shy = false; q->held = 1.f; q->duty = Duty::Seek; r.Tick(); if (q->out) { break; } }
				CHECKM(!q->out, "a search party came into being beside a shrine");
			}
		}
		q->duty = Duty::Gone;
	}
	CHECK(tried > 0);
	// Where she has just won a fight nobody else turns up for ten minutes, and round a camp that is free nobody does at all.
	const auto Comes = [&r](int k, const Vec3& at) { Party& q = P(r, k); for (int n = 0; n < 60 * 3 && !q.out; ++n) { q.pos = at; q.shy = false; q.held = 1.f; q.duty = Duty::Walk; Busy(r); r.Tick(); } return q.out; };
	const auto Beside = [&r](const Vec3& at, float gap) { for (int k = 0; k < 24; ++k) { Vec3 me = at + YawDir(15.f * static_cast<float>(k)) * gap; me.z = r.world.MeshHeight(me.x, me.y); if (Traffic::Stand(r.world, me)) { r.Teleport(me, DirYaw(at - me)); return true; } } return false; };
	Begin(r);
	const int w = Bring(r, Band::Patrol, 11500.f, true, 0, true);
	CHECK(w >= 0 && Wait(r, w, 60.f));
	for (Fighter& f : r.d.foes) { if (f.encounter == kParties + w) { Fell(f); } }
	r.Run(0.5f);
	const Vec3 won = P(r, w).pos;
	CHECK(P(r, w).duty == Duty::Gone && r.g.quiet > 60.f);
	CHECK(Beside(won, 11600.f));
	for (Member& m : P(r, w).men) { m.alive = true; }
	CHECKM(!Comes(w, won), "more of them where the last ones fell");
	r.g.prog.seconds += 700.0; CHECKM(Comes(w, won), "nobody ever comes back there");
	Begin(r);
	const int g = Bring(r, Band::Patrol, 11500.f, true, 0, true);
	const Outpost& free = r.world.outposts[static_cast<size_t>(P(r, g).camp)];
	const Vec3 by = free.pos + Norm(Flat(free.road[0] - free.pos)) * (free.radius + 1500.f);
	r.g.prog.freed.insert(free.id);
	CHECK(Beside(by, 11600.f)); CHECKM(!Comes(g, by), "a patrol at the gate of a camp that is free");
	// Whoever is close to her when she loads stays a number until she has gone away from there.
	Begin(r);
	const int c = Bring(r, Band::Patrol, 11500.f, true, 0, true);
	CHECK(c >= 0 && Wait(r, c, 60.f));
	Closer(r, Lead(r, c), 7500.f); r.Tick(); Reload(r); Busy(r);
	CHECK(!P(r, c).out && P(r, c).shy);
	// All round a broken cart, from every side and distance: she never sees robbers come out of the air beside it.
	int came = 0, seen = 0;
	for (int n = 0; n < 3; ++n)
	{
		Begin(r); r.g.prog.night = n; r.g.roads.Deal(n, {}, {}, {});
		for (size_t k = 0; k < r.g.roads.parties.size(); ++k)
		{
			if (!r.g.roads.parties[k].on || r.g.roads.parties[k].band != Band::Ambush) { continue; }
			const Vec3 cart = r.g.roads.parties[k].pos;
			for (int t = 0; t < 96; ++t)
			{
				Vec3 me = cart + YawDir(15.f * static_cast<float>(t % 24)) * (6600.f + 1100.f * static_cast<float>(t / 24)); me.z = r.world.MeshHeight(me.x, me.y);
				if (!Traffic::Stand(r.world, me)) { continue; }
				Alone(r, static_cast<int>(k)); r.g.roads.parties[k].duty = Duty::Halt;
				Busy(r); r.Teleport(me, DirYaw(cart - me)); r.Tick();
				for (int m = 0; m < 14 && !r.g.roads.parties[k].out; ++m) { r.g.roads.parties[k].shy = false; r.g.quiet = 0.f; r.Tick(); }
				if (!r.g.roads.parties[k].out) { continue; }
				++came;
				for (const Fighter& f : r.d.foes) { if (f.encounter == kParties + static_cast<int>(k) && Dist2D(f.pos, me) < 10600.f && !r.world.Ray(r.g.lens.eye, f.pos + Vec3(0.f, 0.f, 170.f)).hit && !r.world.Ray(r.g.lens.eye, f.pos + Vec3(0.f, 0.f, 60.f)).hit) { ++seen; break; } }
			}
		}
	}
	CHECKM(came > 20 && seen == 0, "%d of %d ambushes appeared before her eyes", seen, came);
	// Robbers who lost her go back to where they lay.
	for (int n = 1; n < 9; ++n) { Begin(r); r.g.prog.night = n; r.g.roads.Deal(n, {}, {}, {}); if (std::any_of(r.g.roads.parties.begin(), r.g.roads.parties.end(), [](const Party& o) { return o.on && o.band == Band::Ambush; })) { break; } }
	const int a = Bring(r, Band::Ambush, 12200.f);
	CHECK(a >= 0 && Wait(r, a, 20.f));
	const Vec3 bait = P(r, a).pos;
	for (Fighter& f : r.d.foes) { if (f.encounter == kParties + a) { f.pos = f.goal = f.home = bait + Norm(Flat(r.g.stride.pos - bait)) * 4000.f + YawDir(40.f * static_cast<float>(f.id)) * 200.f; f.pos.z = r.world.Ground({f.pos.x, f.pos.y, r.world.MeshHeight(f.pos.x, f.pos.y) + 130.f}, 600.f); } }
	r.Run(45.f);
	int back = 0, all = 0;
	for (const Fighter& f : r.d.foes) { if (f.encounter == kParties + a && f.Alive()) { ++all; back += Dist2D(f.pos, bait) < 1300.f ? 1 : 0; } }
	CHECKM(all > 0 && back == all, "%d of %d robbers are back at the bait", back, all);
}

/** What a hunter, a messenger and a horse do when she is close. */
static void Chase()
{
	Rig r; Begin(r);
	int i = Bring(r, Band::Patrol, 15000.f, true, 0, true);
	CHECK(i >= 0 && Wait(r, i, 60.f));
	const auto First = [&r](int k) { Fighter* f = nullptr; for (Fighter& q : r.d.foes) { if (q.encounter == kParties + k && q.Alive() && !f) { f = &q; } } return f; };
	// Too far from home they let her go, unless she stands before them.
	const Vec3 lead = Lead(r, i);
	for (const float gap : {6000.f, 11800.f})
	{
		Fighter* f = First(i);
		f->pos = P(r, i).pos + Norm(Flat(r.g.stride.pos - lead)) * gap; f->pos.z = r.world.MeshHeight(f->pos.x, f->pos.y); f->home = f->pos; f->aware = true; f->act = Act::Free;
		r.g.stride.pos = f->pos + Norm(Flat(r.g.stride.pos - lead)) * 2500.f; r.g.stride.pos.z = r.world.MeshHeight(r.g.stride.pos.x, r.g.stride.pos.y) + 5.f; f->lead = r.g.stride.pos;
		r.Tick(); f = First(i);
		CHECKM(f->aware == (gap < 10000.f), "%.0f m from his way he %s", D(gap / kM), f->aware ? "still runs after her" : "gives up");
	}
	// Somebody who looks for her finds her tracks in soft ground and goes where they go.
	Begin(r);
	i = Bring(r, Band::Patrol, 15000.f, true, 0, true);
	CHECK(i >= 0 && Wait(r, i, 60.f));
	const auto Blind = [&] { for (Fighter& f : r.d.foes) { f.aware = false; f.doubt = 0.f; f.mind = Mind::Calm; } };
	std::vector<Vec3> path;
	for (int k = 0; k < 60 * 25 && path.size() < 14; ++k)
	{
		Pad p; p.move = YawDir(DirYaw(r.g.stride.pos - Lead(r, i)));
		r.Tick(p); Blind();
		if (r.g.Soft(r.g.stride.pos) && (path.empty() || Dist2D(path.back(), r.g.stride.pos) > 120.f)) { path.push_back(r.g.stride.pos); }
	}
	CHECKM(path.size() == 14, "%d steps in soft ground", static_cast<int>(path.size()));
	if (path.size() == 14)
	{
		Fighter* f = First(i);
		const int id = f->id;
		f->pos = path[2] + Vec3(60.f, 60.f, 0.f); f->mind = Mind::Search; f->mindT = 0.f; f->goal = f->lead = f->pos;
		r.g.stride.pos = path.back() + Vec3(0.f, 0.f, -4000.f);     // gone, as if she had climbed out of sight
		float on = 0.f;
		for (int k = 0; k < 60 * 6; ++k) { r.g.stride.vel = {}; r.g.placed = true; const Vec3 stay = path.back() + Vec3(0.f, 0.f, -4000.f); r.g.stride.pos = stay; r.Tick(); r.walk.s.pos = stay; f = r.d.Find(id); if (!f || f->aware) { break; } on = std::max(on, Dot(f->pos - path[2], Norm(Flat(path.back() - path[2])))); }
		CHECKM(on > 500.f, "he followed her tracks for %.0f cm", D(on));
	}
	// A messenger makes a wide turn round her, and a blow holds him up only as long as she stays on him.
	Begin(r);
	i = Bring(r, Band::Courier, 15000.f, true, 0, true);
	CHECK(i >= 0 && Wait(r, i, 60.f));
	Fighter* f = First(i);
	const int camp = r.g.roads.NearestCamp(f->pos, r.g.prog.freed);
	std::vector<Vec3> home;
	CHECK(camp >= 0 && r.g.roads.Homeward(P(r, i), f->pos, camp, home) && home.size() > 3);
	size_t mid = 1;
	while (mid + 1 < home.size() && Dist2D(home[mid], f->pos) < 2200.f) { ++mid; }
	CHECK(Dist2D(home[mid], f->pos) < 6000.f);
	r.g.stride.pos = home[mid] + Vec3(0.f, 0.f, 5.f);
	for (int k = 0; k < 300 && r.g.roads.errands.empty(); ++k) { for (Fighter& q : r.d.foes) { q.aware = true; q.lead = r.g.stride.pos; } r.g.stride.pos = home[mid] + Vec3(0.f, 0.f, 5.f); r.Tick(); }
	CHECK(r.g.roads.errands.size() == 1);
	if (r.g.roads.errands.empty()) { return; }
	float close = 1e9f;
	for (const Vec3& q : r.g.roads.errands[0].way) { close = std::min(close, Dist2D(q, home[mid])); }
	CHECKM(close > 780.f, "his way home leads by her at %.0f cm", D(close));
	f = r.d.Find(r.g.roads.errands[0].fighter);
	CHECK(f); if (!f) { return; }
	f->errand = false; f->act = Act::Free; f->pos = r.g.stride.pos + Vec3(1500.f, 0.f, 0.f); r.Tick();
	CHECKM(f->errand, "one blow, and he forgets the message");
	// People on foot step out of the way of a horse.
	Begin(r); r.g.roads.Deal(0, {}, {}, {});
	i = Bring(r, Band::Walkers, 13000.f, true, 0, true);
	CHECK(i >= 0 && Wait(r, i, 60.f) && Saddle(r));
	close = 1e9f; float fast = 0.f;
	for (int k = 0; k < 60 * 40 && !r.g.passers.empty(); ++k)
	{
		const Vec3 at = Lead(r, i), to = Flat(at - r.g.stride.pos);
		if (k > 60 && Len2D(to) > 400.f && Dot(to, r.g.stride.vel) < 0.f) { break; }
		Pad p; p.move = Norm(Len2D(to) > 300.f ? to : Flat(r.g.stride.vel)); p.turn = Clamp(Wrap180(DirYaw(p.move) - r.g.lens.yaw), -4.f, 4.f); r.Tick(p);
		for (const Passer& q : r.g.passers) { const float d = Dist2D(q.pos, r.g.stride.pos); if (d < close) { close = d; fast = Len2D(r.g.stride.vel); } }
	}
	CHECKM(close > 60.f && close < 900.f, "she rode past them at %.0f cm with %.0f cm/s", D(close), D(fast));
}

/** Anything in any order for a long time. These rules hold in every single frame. */
static void Wild(int seed)
{
	Rng dice(static_cast<uint32_t>(seed) * 7919u + 1u);
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.g.view = {};
	std::map<std::string, int> wrong, met;
	std::string where;
	const auto Bad = [&](const char* what) { if (++wrong[what] == 1) { std::printf("  %s, after %s at %.0f s\n", what, where.c_str(), static_cast<double>(r.time)); } };
	const auto Fine = [](const Vec3& p) { return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) && std::fabs(p.x) < 4e5f && p.y > -4e5f && p.y < 8e5f && std::fabs(p.z) < 2e5f; };
	std::set<int> out;
	Vec3 eye = r.g.lens.eye; float look = r.g.lens.yaw;
	size_t foes = 0, marks = 0;
	int loads = 0, rests = 0;
	const auto Rules = [&]
	{
		const Game& g = r.g;
		int hostile = 0;
		foes = std::max(foes, g.duel.foes.size()); marks = std::max(marks, g.hearsay.size());
		for (size_t i = 0; i < g.roads.parties.size(); ++i)
		{
			const Party& p = g.roads.parties[i];
			const int id = kParties + static_cast<int>(i), up = p.Alive(true);
			int n = 0, w = 0;
			for (const Fighter& f : g.duel.foes) { n += f.encounter == id && f.Alive() && std::none_of(g.roads.errands.begin(), g.roads.errands.end(), [&f](const Errand& e) { return e.fighter == f.id; }) ? 1 : 0; }
			for (const Passer& q : g.passers) { w += q.party == static_cast<int>(i) ? 1 : 0; }
			if (!p.out && n + w > 0) { Bad("bodies of a group that is not out"); }
			if (p.out && n != up) { Bad("bodies and numbers differ"); }
			if (!Fine(p.pos)) { Bad("a group is nowhere"); }
			hostile += p.out && up > 0 ? 1 : 0;
			if (!p.out) { out.erase(static_cast<int>(i)); continue; }
			if (!out.insert(static_cast<int>(i)).second) { continue; }
			// It has just come into being.
			++met[GetBand(p.band).id];
			const Vec3 at = Lead(r, static_cast<int>(i));
			const float d = Dist2D(at, g.stride.pos);
			// All of them, seen from where she looked in the frame before. If she turns round and they stand there, that is no trick.
			const auto Plain = [&](const Vec3& q) { return Dist2D(q, g.stride.pos) < 10600.f && std::fabs(Wrap180(DirYaw(q - eye) - look)) < 55.f && !r.world.Ray(eye, q + Vec3(0.f, 0.f, 170.f)).hit && !r.world.Ray(eye, q + Vec3(0.f, 0.f, 60.f)).hit; };
			bool plain = false; float close = d;
			for (const Fighter& f : g.duel.foes) { if (f.encounter == id) { plain = plain || Plain(f.pos); close = std::min(close, Dist2D(f.pos, g.stride.pos)); } }
			for (const Passer& q : g.passers) { if (q.party == static_cast<int>(i)) { plain = plain || Plain(q.pos); } }
			if (close < 5900.f) { Bad("somebody appeared within sixty metres"); }
			if (d < 8400.f && std::fabs(Wrap180(DirYaw(at - g.stride.pos) - look)) > 100.f) { Bad("somebody appeared close behind her"); }
			if (plain) { Bad("somebody appeared in plain view"); }
			if (up > 0 && (g.quiet > 0.5f || g.roads.InRest(p.pos))) { Bad("enemies came in a time or place of rest"); }
		}
		if (hostile > 1) { Bad("two hostile groups at once"); }
		for (const Errand& e : g.roads.errands)
		{
			const std::vector<Member>& men = g.roads.parties[static_cast<size_t>(e.party)].men;
			if (e.man >= static_cast<int>(men.size())) { Bad("a messenger without a group"); continue; }
			if (!men[static_cast<size_t>(e.man)].away || !men[static_cast<size_t>(e.man)].alive) { Bad("a messenger who is not on his way"); }
			if (!Fine(e.pos)) { Bad("a messenger is nowhere"); }
		}
		for (const Fighter& f : g.duel.foes) { if (!Fine(f.pos)) { Bad("a foe is nowhere"); } if (f.mounted && !f.Alive()) { Bad("a dead man rides"); } }
		for (const Passer& q : g.passers) { if (!Fine(q.pos)) { Bad("a walker is nowhere"); } }
		for (const Cart& c : g.carts) { if (!Fine(c.pos)) { Bad("a cart is nowhere"); } }
		if (g.barter >= 0 && !g.roads.parties[static_cast<size_t>(g.barter)].out) { Bad("dealing with nobody"); }
	};
	Vec3 goal = r.g.stride.pos;
	float plan = 0.f;
	bool fights = false;
	for (int k = 0; k < 60 * 60 * 40; ++k)
	{
		if ((plan -= 1.f / 60.f) <= 0.f)
		{
			plan = dice.R(2.f, 12.f); fights = dice.P(0.6f);
			const int what = dice.I(100);
			std::vector<int> all, close;
			for (size_t i = 0; i < r.g.roads.parties.size(); ++i) { const Party& p = r.g.roads.parties[i]; if (p.on && p.duty != Duty::Gone && p.Alive(false) > 0) { all.push_back(static_cast<int>(i)); if (Dist2D(p.pos, r.g.stride.pos) < 60000.f) { close.push_back(static_cast<int>(i)); } } }
			where = "a walk";
			if (what < 45 && !close.empty()) { goal = P(r, close[static_cast<size_t>(dice.I(static_cast<int>(close.size())))]).pos; }
			else if (what < 58) { goal = r.g.stride.pos + YawDir(dice.R(0.f, 360.f)) * 8000.f; }
			else if (what < 73 && !r.d.InFight() && !all.empty()) { const Party& p = P(r, all[static_cast<size_t>(dice.I(static_cast<int>(all.size())))]); Vec3 at = r.g.roads.Spot(p, p.at + static_cast<float>(p.way) * dice.R(6500.f, 13000.f)); at.z = r.world.MeshHeight(at.x, at.y); r.Teleport(at, dice.R(0.f, 360.f)); goal = p.pos; where = "a journey"; }
			else if (what < 81) { std::string e; const std::string s = r.g.SaveText(); where = "a load"; if (!r.g.LoadGame(s, "", e)) { Bad("a save that does not load"); } else { ++loads; if (const std::string n = r.g.SaveText(); n != s) { size_t at = n.find('\n'); while (at < n.size() && at < s.size() && n[at] == s[at]) { ++at; } std::printf("  was %.90s\n  now %.90s\n", s.substr(at > 40 ? at - 40 : 0).c_str(), n.substr(at > 40 ? at - 40 : 0).c_str()); Bad("a save changed by loading it"); } } }
			else if (what < 87 && r.g.SafeGround()) { static const char* ids[] = {"shrine-crownreach", "shrine-cedar", "shrine-harbor", "shrine-white", "shrine-court", "shrine-ash"}; where = "a rest"; if (r.Touch(ids[dice.I(6)], Verb::Rest)) { ++rests; r.g.atShrine.clear(); } }
			else if (what < 89) { r.g.NewNight(); where = "nightfall"; }
			else if (what < 90 && !r.d.InFight()) { const Arena& a = r.world.arenas[static_cast<size_t>(dice.I(kBosses))]; r.Teleport(a.gate); goal = a.pos; where = "a gate"; }
			else if (what < 92) { const size_t o = static_cast<size_t>(dice.I(static_cast<int>(r.world.outposts.size()))); if (r.g.prog.freed.size() < 6 && r.g.prog.freed.insert(r.world.outposts[o].id).second) { r.g.roads.Free(static_cast<int>(o), r.g.prog.freed, r.g.prog.hunted, r.g.prog.rescued); where = "a camp came free"; } }
			else if (what < 94) { r.g.Loud(r.g.stride.pos + YawDir(dice.R(0.f, 360.f)) * dice.R(0.f, 6000.f), 5200.f); where = "a bang"; }
			else if (what < 96) { Pad p; p.mount = true; r.Tick(p); where = "the horse"; }
			// Time has passed in some of these. Whoever came meanwhile was not watched.
			for (size_t i = 0; i < r.g.roads.parties.size(); ++i) { if (r.g.roads.parties[i].out) { out.insert(static_cast<int>(i)); } }
		}
		eye = r.g.lens.eye; look = r.g.lens.yaw;
		if (fights && r.Foes()) { r.Fight(); }
		else
		{
			Pad p; p.move = Norm(Flat(goal - r.g.stride.pos)); p.sprint = dice.P(0.5f); p.turn = Clamp(Wrap180(DirYaw(p.move) - r.g.lens.yaw), -4.f, 4.f);
			p.interact = r.g.prompt.verb != Verb::None && r.g.prompt.verb != Verb::Trial && r.g.prompt.verb != Verb::Rest && dice.P(0.1f);
			if (dice.P(0.02f)) { p.art = dice.I(4); }
			p.jump = dice.P(0.004f); p.slide = dice.P(0.003f); p.lure = dice.P(0.004f); p.takedown = p.takedownHeld = dice.P(0.01f);
			r.Tick(p);
		}
		Rules();
	}
	int groups = 0; for (const auto& [name, n] : met) { groups += n; }
	std::printf("  seed %d: %d groups, %d loads, %d rests, %d deaths, night %d, at most %d fighters and %d marks\n", seed, groups, loads, rests, r.g.prog.deaths, r.g.prog.night, static_cast<int>(foes), static_cast<int>(marks));
	for (const auto& [what, n] : wrong) { CHECKM(false, "%s in %d frames", what.c_str(), n); }
	CHECK(groups > 20 && loads > 5 && rests > 2 && met.size() > 5);
}

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const auto Want = [what](const char* n) { return !std::strcmp(what, "all") || !std::strcmp(what, n); };
	const struct { const char* name; void (*go)(); } all[] = {{"plan", Plans}, {"cost", Price}, {"meet", Meeting}, {"losses", Losses}, {"courier", Couriers}, {"straggler", Stragglers}, {"pursuit", Pursuit}, {"signs", Signs}, {"peace", Peace}, {"beasts", Beasts}, {"trade", Trade}, {"events", Events}, {"looks", Looks}, {"farmers", Farmers}, {"again", Again}, {"relay", Relay}, {"riders", Riders}, {"chase", Chase}, {"places", Places}, {"hunters", Hunters}};
	for (const auto& [name, go] : all) { if (Want(name)) { std::printf("%s\n", name); go(); } }
	for (int k = 0; k < 3; ++k) { const std::string name = "wild" + std::to_string(k); if (Want(name.c_str())) { std::printf("%s\n", name.c_str()); Wild(k); } }
	for (int k = 0; k < 3; ++k) { const std::string name = "ride" + std::to_string(k); if (Want(name.c_str())) { std::printf("%s\n", name.c_str()); Rides(k); } }
	return Done("roads");
}
