// The map: everything stands on something, and every main objective can be walked to.
#include "check.h"
#include "nav.h"
#include "ways.h"
#include "ab/FarPlan.h"
#include "ab/Progress.h"
#include "ab/Quests.h"
#include <cstdlib>
#include <initializer_list>
#include <map>
#include <set>
using namespace ab;

int main(int argc, char** argv)
{
	// Optional shard "i n" so the walking tests can run side by side.
	const int shard = argc > 2 ? std::atoi(argv[1]) : 0, shards = argc > 2 ? std::atoi(argv[2]) : 1;
	int job = 0;
	World w;
	w.Build();
	w.BuildSolids();
	std::map<ThingKind, int> count;
	std::map<std::string, int> ids;
	for (const Thing& t : w.things) { ++count[t.kind]; ++ids[t.id]; }
	for (const auto& [id, n] : ids) { CHECKM(n == 1, "id %s used %d times", id.c_str(), n); }
	CHECKM(count[ThingKind::Lookout] == 20, "%d lookouts", count[ThingKind::Lookout]);
	// One travel shrine and one bell for every land that has a village, and as many hidden shrines as Afterbell-World.json lists.
	const int listed[kRegions] = {8, 13, 10, 10, 11, 6, 10, 15, 10, 10, 7, 6};
	std::map<Region, std::map<ThingKind, int>> per;
	std::string shrines[kRegions];
	for (const Thing& t : w.things) { ++per[t.region][t.kind]; if (t.kind == ThingKind::Shrine) { shrines[static_cast<int>(t.region)] = t.id; } }
	int promised = 0, shore = 0;
	for (int r = 0; r < kRegions; ++r)
	{
		const Region at = static_cast<Region>(r);
		const char* name = GetRegion(at).name;
		promised += listed[r]; shore += FarShore(at) ? 0 : per[at][ThingKind::HiddenShrine];
		CHECKM(per[at][ThingKind::Shrine] == 1 && per[at][ThingKind::RegionBell] == 1, "%s has %d travel shrines and %d bells", name, per[at][ThingKind::Shrine], per[at][ThingKind::RegionBell]);
		CHECKM(FarShore(at) ? per[at][ThingKind::HiddenShrine] == listed[r] : per[at][ThingKind::HiddenShrine] >= 8, "%s has %d hidden shrines", name, per[at][ThingKind::HiddenShrine]);
	}
	CHECKM(shore == 58 && count[ThingKind::HiddenShrine] == promised && promised == kHiddenShrines, "%d hidden shrines of %d", count[ThingKind::HiddenShrine], promised);

	// Footing. Things that stand on quest scenery are checked with that scenery switched on.
	for (const Thing& t : w.things)
	{
		const float g = w.Ground(t.pos + Vec3(0.f, 0.f, 45.f), 400.f);
		const bool relief = t.kind == ThingKind::RegionBell || t.kind == ThingKind::Shrine || t.kind == ThingKind::Lookout || t.kind == ThingKind::HiddenShrine;
		CHECKM(std::fabs(g - t.pos.z) < (relief ? 60.f : 42.f), "%s floats or sinks: %.0f against ground %.0f", t.id.c_str(), t.pos.z, g);
		if (t.kind == ThingKind::HiddenShrine)
		{
			// Room to stand beside it.
			bool room = false;
			for (int i = 0; i < 12 && !room; ++i)
			{
				const Vec3 q = t.pos + YawDir(30.f * static_cast<float>(i)) * 130.f;
				const float z = w.Ground(q + Vec3(0.f, 0.f, 120.f), 260.f);
				room = z > -1e8f && w.Free({q.x, q.y, z + 14.f}, 30.f, 164.f);
			}
			CHECKM(room, "no room to stand at %s (%s)", t.id.c_str(), t.text.c_str());
		}
		for (const Thing& o : w.things) { if (&o != &t && t.kind == ThingKind::HiddenShrine && o.kind == ThingKind::HiddenShrine) { CHECKM(Dist(o.pos, t.pos) > (FarShore(t.region) || FarShore(o.region) ? 6000.f : 800.f), "%s and %s are too close", o.id.c_str(), t.id.c_str()); } }
	}
	// Whoever travels must arrive in the open, not below a floor or a retaining block.
	{
		const auto Open = [&](const std::string& id, const Vec3& at)
		{
			const float g = w.Ground(at + Vec3(0.f, 0.f, 60.f), 300.f);
			CHECKM(std::fabs(g - at.z) < 40.f && w.Free({at.x, at.y, g + 14.f}, 34.f, 1500.f), "the travel stop %s lies at %.0f, ground %.0f, or has something over it", id.c_str(), at.z, g);
		};
		QuestLog log; Progress none;
		log.Bind(&w, &none, &w);
		CHECKM(log.stopDefs.size() >= 4, "%zu travel stops", log.stopDefs.size());
		for (const Stop& s : log.stopDefs) { Open(s.id, s.pos); }
	}
	// Retaining blocks are heavy: their foot reaches the ground, or another block below.
	for (const Placement& p : w.items)
	{
		if (p.piece != Piece::Terrace) { continue; }
		const float foot = p.pos.z - 900.f * p.scale.z;
		float gap = 0.f;
		for (int i = 0; i < 25; ++i)
		{
			const Vec3 q = p.pos + (YawDir(p.yaw) * (p.scale.x * static_cast<float>(i / 5 - 2)) + YawRight(p.yaw) * (p.scale.y * static_cast<float>(i % 5 - 2))) * 480.f;
			gap = std::max(gap, foot - std::max(w.Ground({q.x, q.y, foot + 100.f}, 3000.f), World::Height(q.x, q.y)));
		}
		CHECKM(gap < 20.f, "the retaining block at %.0f %.0f %.1f hangs %.0f cm over the ground", p.pos.x / kM, p.pos.y / kM, p.pos.z / kM, gap);
	}
	for (const Encounter& e : w.encounters) { const float g = w.Ground(e.pos + Vec3(0.f, 0.f, 60.f), 400.f); CHECKM(std::fabs(g - e.pos.z) < 40.f, "encounter %s at %.0f, ground %.0f", e.id.c_str(), e.pos.z, g); }
	for (const Arena& a : w.arenas)
	{
		if (!GetBoss(a.boss).built || !a.Open()) { CHECKM(static_cast<int>(a.boss) >= kShoreBosses, "%s has nowhere to fight", GetBoss(a.boss).name); continue; }
		int open = 0;
		for (int i = 0; i < 48; ++i)
		{
			const Vec3 q = a.pos + YawDir(30.f * static_cast<float>(i)) * (a.radius * 0.24f * static_cast<float>(i / 12 + 1));
			const float g = w.Ground(q + Vec3(0.f, 0.f, 90.f), 300.f);
			open += std::fabs(g - a.pos.z) < 45.f && w.Free({q.x, q.y, g + 14.f}, 34.f, 180.f) ? 1 : 0;
		}
		CHECKM(open >= 44, "%s's arena is only %d/48 clear", GetBoss(a.boss).name, open);
	}
	// Reeds hide whoever crouches in them, so on the second shore none may grow under a floor or inside a wall.
	int reeds = 0;
	for (const Placement& i : w.items)
	{
		if (i.piece != Piece::Reeds || i.pos.y < kFarShore) { continue; }
		const float h = World::Height(i.pos.x, i.pos.y), over = w.Ground({i.pos.x, i.pos.y, h + 900.f}, 900.f);
		++reeds;
		CHECKM(over < h + 60.f && w.Free({i.pos.x, i.pos.y, h + 20.f}, 30.f, 100.f), "reeds at (%.0f, %.0f) m grow in a building", i.pos.x / 100, i.pos.y / 100);
	}
	CHECKM(reeds > 700, "%d beds of reeds on the second shore", reeds);
	// People and animals of both shores stand and stroll on dry, open ground, whatever the story has put up and however high the tide.
	if (shard == 0)
	{
		const std::bitset<static_cast<size_t>(kLayers)> day = w.layers;
		ShowAll(w);
		int people[2] = {}, walkers[2] = {}, animals = 0;
		const Drawn drawn(w);
		for (const Thing& t : w.things)
		{
			const bool cat = t.kind == ThingKind::Relic && t.text == "cat";
			if (!cat && t.kind != ThingKind::Resident && t.kind != ThingKind::LostSpirit && t.kind != ThingKind::Evacuee && t.kind != ThingKind::Chorister) { continue; }
			const size_t side = t.pos.y < kFarShore ? 0 : 1;
			++people[side]; walkers[side] += t.path.size() > 1 ? 1 : 0; animals += cat || (t.look >= 20 && t.look <= 22) ? 1 : 0;
			const std::string bad = Trouble(w, t), through = bad.empty() ? drawn.Through(w, t) : "";
			CHECKM(bad.empty(), "%s %s", t.id.c_str(), bad.c_str());
			CHECKM(through.empty(), "%s %s", t.id.c_str(), through.c_str());
		}
		CHECKM(people[0] > 140 && people[1] > 80 && walkers[0] > 70 && walkers[1] > 40 && animals > 12, "%d and %d people, %d and %d of them walk, %d animals", people[0], people[1], walkers[0], walkers[1], animals);
		w.layers = day;
	}
	// Nothing stands in the way on the roads of either shore, nor on the side roads of the garrisons and the bridge over the first river.
	if (shard == 0)
	{
		const std::bitset<static_cast<size_t>(kLayers)> day = w.layers;
		ShowAll(w);
		// The gates to the lake are the one thing that may shut a road, and each of them has to: five roads, and only at the gate itself.
		std::vector<Vec3> gates;
		for (const Placement& m : w.items) { if (m.layer == Layer::StillwaterShut) { gates.push_back(m.pos); } }
		std::set<size_t> shut;
		for (size_t k = 0; k < w.roads.size(); ++k)
		{
			for (const Vec3& p : ::Stuck(w, w.roads[k]))
			{
				bool gate = false;
				for (const Vec3& m : gates) { gate = gate || Dist2D(m, p) < 700.f; }
				CHECKM(gate, "road %zu is blocked at (%.1f, %.1f) m, away from any gate", k, p.x / 100, p.y / 100);
				shut.insert(k);
			}
		}
		CHECKM(shut.size() == 5u, "%zu roads to the lake are shut", shut.size());
		w.SetLayer(Layer::StillwaterShut, false);
		float metres[2] = {};
		const Drawn drawn(w);
		const auto Drive = [&](const std::string& name, const std::vector<Vec3>& way, bool deck = false)
		{
			for (const Vec3& p : ::Stuck(w, way, deck, &drawn)) { CHECKM(false, "%s is blocked at (%.1f, %.1f) m", name.c_str(), p.x / 100, p.y / 100); }
			for (size_t i = 0; i + 1 < way.size(); ++i) { metres[way[i].y < kFarShore ? 0 : 1] += Dist2D(way[i], way[i + 1]) / kM; }
		};
		for (size_t k = 0; k < w.roads.size(); ++k) { Drive("road " + std::to_string(k), w.roads[k]); }
		for (const Outpost& o : w.outposts) { if (o.road.size() > 2) { Drive("the lane of " + o.name, {o.road[1], o.road[2]}); } }
		Drive("the river bridge", {w.roads[2].back(), w.roads[3].front()}, true);
		CHECKM(metres[0] > 9000.f && metres[1] > 20000.f, "%.0f and %.0f m of road looked at", metres[0], metres[1]);
		w.layers = day;
		// The bridges as well, bank to bank and back again: no step a horse would balk at, and nothing across the planks.
		for (int s = 0; s < kFarSpans; ++s)
		{
			const Vec3 from = Span(s).from, to = Span(s).to, across = YawRight(DirYaw(to - from));
			const int n = static_cast<int>(Dist2D(from, to) / 50.f);
			float last = World::Height(from.x, from.y);
			for (int j = 0; j <= n; ++j)
			{
				const Vec3 p = Mix(from, to, static_cast<float>(j) / static_cast<float>(n));
				const float mid = w.Ground({p.x, p.y, last + 170.f}, 600.f);
				int run = 0, best = 0;
				for (int o = -5; o <= 5; ++o)
				{
					const Vec3 q = p + across * (40.f * static_cast<float>(o));
					const float g = w.Ground({q.x, q.y, last + 170.f}, 600.f);
					run = std::fabs(g - last) < 45.f && w.Free({q.x, q.y, g + 55.f}, 62.f, 150.f) ? run + 1 : 0; best = std::max(best, run);
				}
				CHECKM(std::fabs(mid - last) < 45.f && best >= 4, "the %s is broken at (%.1f, %.1f) m: a step of %.0f cm, %d lanes", Span(s).name, p.x / 100, p.y / 100, mid - last, best);
				if (mid > -1e8f) { last = mid; }
			}
			CHECKM(std::fabs(last - World::Height(to.x, to.y)) < 60.f, "the %s ends %.0f cm off its bank", Span(s).name, last - World::Height(to.x, to.y));
		}
	}

	// The roads of the second shore and its bridges are one web, so whoever stands on any of them can walk to every shrine, gate, garrison and to the boat.
	if (shard == 0)
	{
		std::vector<std::vector<Vec3>> ways;
		for (const std::vector<Vec3>& road : w.roads) { if (road.size() > 1 && road[0].y > kFarShore) { ways.push_back(road); } }
		for (int s = 0; s < kFarSpans; ++s) { ways.push_back({Span(s).from, Span(s).to}); }
		const auto Off = [&ways](size_t i, const Vec3& p) { float best = 1e12f; Vec3 a, b; for (size_t k = 0; k + 1 < ways[i].size(); ++k) { best = std::min(best, SegSeg(Flat(p), Flat(p), Flat(ways[i][k]), Flat(ways[i][k + 1]), a, b)); } return best; };
		std::vector<bool> in(ways.size(), false);
		std::vector<size_t> open = {0}; in[0] = true;
		while (!open.empty())
		{
			const size_t i = open.back(); open.pop_back();
			for (size_t o = 0; o < ways.size(); ++o)
			{
				if (in[o] || std::min({Off(i, ways[o].front()), Off(i, ways[o].back()), Off(o, ways[i].front()), Off(o, ways[i].back())}) > 60.f) { continue; }
				in[o] = true; open.push_back(o);
			}
		}
		for (size_t i = 0; i < ways.size(); ++i) { CHECKM(in[i], "the way from (%.0f, %.0f) to (%.0f, %.0f) m is cut off from the others", ways[i].front().x / 100, ways[i].front().y / 100, ways[i].back().x / 100, ways[i].back().y / 100); }
	}

	// Ground routes, with no parkour at all. Legs run between shrines, then out to each objective.
	w.SetLayer(Layer::BridgeRaised, true); w.SetLayer(Layer::BridgeFallen, false); w.SetLayer(Layer::CourtSealed, false);
	Nav nav{w};
	std::vector<Vec3> path;
	const auto At = [&w](const std::string& id) { return w.FindThing(id)->pos; };
	const auto Walk = [&](const std::string& what, const Vec3& a, const Vec3& b, float reach = 230.f)
	{
		if (job++ % shards != shard) { return; }
		const bool ok = nav.Path(a, b, path, reach, 250000);
		CHECKM(ok, "no ground route: %s. Stopped at (%.0f, %.0f, %.0f) m, %.0f m short", what.c_str(), nav.best.x / 100, nav.best.y / 100, nav.best.z / 100, nav.bestDist / 100);
	};
	// Follows the drawn roads, forwards or backwards (~index).
	const auto Road = [&](const std::string& what, Vec3 from, std::initializer_list<int> list, const Vec3& end)
	{
		int leg = 0;
		for (const int r : list)
		{
			std::vector<Vec3> line = w.roads[static_cast<size_t>(r < 0 ? ~r : r)];
			if (r < 0) { std::reverse(line.begin(), line.end()); }
			for (const Vec3& mark : line) { const Vec3 p = OnLand(mark.x / kM, mark.y / kM); if (Dist2D(from, p) > 500.f) { Walk(what + " leg " + std::to_string(++leg), from, p); } from = p; }
		}
		Walk(what + " arrival", from, end, 380.f);
	};
	const Vec3 home = At("shrine-crownreach");
	Road("Crownreach to Cedar Vale", home, {2, 3}, At(shrines[1]));
	Road("Crownreach to the Harbor", home, {4}, At(shrines[2]));
	Road("Crownreach to the Ash Steps", home, {0}, At(shrines[3]));
	Road("Crownreach to White Crown", home, {1}, At(shrines[4]));
	Road("Cedar Vale to the aqueduct", At(shrines[1]), {5}, At(shrines[5]));
	Road("Ash Steps to White Crown", At(shrines[3]), {8}, At(shrines[4]));
	Road("White Crown to the aqueduct", At(shrines[4]), {~7}, At(shrines[5]));
	Road("Harbor to the Ash Steps", At(shrines[2]), {9}, At(shrines[3]));
	Road("Aqueduct to the bridge head", At(shrines[5]), {6}, OnLand(1070.f, 896.f));
	const Vec3 head = OnLand(1070.f, 896.f);
	// The second shore is wide and full of water, so its roads are walked leg by leg, and everything else from the road that passes nearest.
	int legs = 0;
	for (size_t k = 0; k < w.roads.size(); ++k)
	{
		const std::vector<Vec3>& road = w.roads[k];
		for (size_t i = 0; i + 1 < road.size(); ++i)
		{
			const Vec3 a = OnLand(road[i].x / kM, road[i].y / kM), b = OnLand(road[i + 1].x / kM, road[i + 1].y / kM);
			if (a.y < kFarShore || b.y < kFarShore || Dist2D(a, b) < 300.f || World::WaterAt(a.x, a.y) > a.z || World::WaterAt(b.x, b.y) > b.z) { continue; }
			++legs; Walk("road " + std::to_string(k) + " leg " + std::to_string(i), a, b, 260.f);
		}
	}
	CHECKM(legs > 400, "%d legs of road on the second shore", legs);
	for (int r = kShoreRegions; r < kRegions; ++r) { const Vec3 at = At(shrines[r]); Walk("from " + shrines[r] + " to its road", at, NearestRoad(w, at)); }
	const auto From = [&](int r, const Vec3& to) { return r == 5 ? head : r < kShoreRegions ? At(shrines[r]) : NearestRoad(w, to); };
	for (const Arena& a : w.arenas)
	{
		if (!GetBoss(a.boss).built || !a.Open()) { CHECKM(static_cast<int>(a.boss) >= kShoreBosses, "%s has nowhere to fight", GetBoss(a.boss).name); continue; }
		const int r = static_cast<int>(GetBoss(a.boss).region);
		Walk(std::string("arena of ") + GetBoss(a.boss).name, From(r, a.pos), a.pos, 400.f);
		Walk(std::string("respawn gate of ") + GetBoss(a.boss).name, From(r, a.gate), a.gate, 300.f);
	}
	for (const Thing& t : w.things)
	{
		const bool main = t.kind == ThingKind::RegionBell || t.kind == ThingKind::Lamp || t.kind == ThingKind::Winch || t.kind == ThingKind::Vent || t.kind == ThingKind::Chorister || t.kind == ThingKind::Evacuee
			|| t.kind == ThingKind::LostSpirit || (t.kind == ThingKind::Resident && t.reach >= 200.f) || t.kind == ThingKind::TrialStone;
		if (main && t.id != "path-keeper" && t.camp < 0) { const int r = static_cast<int>(t.region); Walk(t.id, r < kShoreRegions ? At(shrines[r]) : From(r, t.pos), t.pos, t.reach + 60.f); }
	}
	return Done("world");
}
