// The map: everything stands on something, and every main objective can be walked to.
#include "check.h"
#include "nav.h"
#include <cstdlib>
#include <initializer_list>
#include <map>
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
	CHECKM(count[ThingKind::HiddenShrine] == 58, "%d hidden shrines", count[ThingKind::HiddenShrine]);
	CHECKM(count[ThingKind::Shrine] == 6, "%d travel shrines", count[ThingKind::Shrine]);
	CHECKM(count[ThingKind::RegionBell] == 6, "%d bells", count[ThingKind::RegionBell]);
	CHECKM(count[ThingKind::Lookout] >= 7, "%d lookouts", count[ThingKind::Lookout]);
	std::map<Region, int> perRegion;
	for (const Thing& t : w.things) { if (t.kind == ThingKind::HiddenShrine) { ++perRegion[t.region]; } }
	for (int r = 0; r < kShoreRegions; ++r) { CHECKM(perRegion[static_cast<Region>(r)] >= 8, "%s has %d hidden shrines", GetRegion(static_cast<Region>(r)).name, perRegion[static_cast<Region>(r)]); }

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
		for (const Thing& o : w.things) { if (&o != &t && t.kind == ThingKind::HiddenShrine && o.kind == ThingKind::HiddenShrine) { CHECKM(Dist(o.pos, t.pos) > 800.f, "%s and %s are too close", o.id.c_str(), t.id.c_str()); } }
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

	// Ground routes, with no parkour at all. Legs run between shrines, then out to each objective.
	w.SetLayer(Layer::BridgeRaised, true); w.SetLayer(Layer::BridgeFallen, false); w.SetLayer(Layer::CourtSealed, false);
	Nav nav{w};
	std::vector<Vec3> path;
	const auto At = [&w](const char* id) { return w.FindThing(id)->pos; };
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
	const char* shrines[kShoreRegions] = {"shrine-crownreach", "shrine-cedar", "shrine-harbor", "shrine-ash", "shrine-white", "shrine-court"};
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
	for (const Arena& a : w.arenas)
	{
		if (!GetBoss(a.boss).built || !a.Open()) { CHECKM(static_cast<int>(a.boss) >= kShoreBosses, "%s has nowhere to fight", GetBoss(a.boss).name); continue; }
		const int r = static_cast<int>(GetBoss(a.boss).region);
		Walk(std::string("arena of ") + GetBoss(a.boss).name, r == 5 ? head : At(shrines[r]), a.pos, 400.f);
		Walk(std::string("respawn gate of ") + GetBoss(a.boss).name, r == 5 ? head : At(shrines[r]), a.gate, 300.f);
	}
	for (const Thing& t : w.things)
	{
		const bool main = t.kind == ThingKind::RegionBell || t.kind == ThingKind::Lamp || t.kind == ThingKind::Winch || t.kind == ThingKind::Vent || t.kind == ThingKind::Chorister || t.kind == ThingKind::Evacuee
			|| t.kind == ThingKind::LostSpirit || (t.kind == ThingKind::Resident && t.reach >= 200.f) || t.kind == ThingKind::TrialStone;
		if (main && t.id != "path-keeper" && t.camp < 0) { Walk(t.id, At(shrines[static_cast<int>(t.region)]), t.pos, t.reach + 60.f); }
	}
	return Done("world");
}
