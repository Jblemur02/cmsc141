// The catalogue of 150, the room made for the far shore, and older saves.
#include "check.h"
#include "ab/Arsenal.h"
#include "ab/Progress.h"
#include "ab/World.h"
#include <map>
#include <set>
using namespace ab;

int main()
{
	std::set<std::string> ids, names, numbers; std::map<Found, int> found; int ranged = 0; std::map<Region, int> per;
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i); const ArmEntry& a = GetArm(w); const WeaponDef& d = GetWeapon(w);
		CHECKM(ids.insert(a.id).second && names.insert(a.name).second && numbers.insert(a.number).second, "%s is listed twice", a.name);
		CHECKM(std::string(d.id) == a.id && std::string(d.name) == a.name, "%s has another name in the rules (%s, %s)", a.name, d.id, d.name);
		CHECKM(FindArm(a.id) == w && std::string(a.family) == GetFamily(w).name, "%s belongs to %s, not %s", a.name, a.family, GetFamily(w).name);
		CHECKM(GetFamily(w).hands == d.hands || i < 13, "%s is held as its family is", a.name);
		CHECKM((a.found == Found::Trophy) == IsTrophy(w), "%s and trophies", a.name);
		if (IsTrophy(w)) { CHECKM(a.region == GetBoss(static_cast<Boss>(i - 1)).region, "%s and its guardian's region", a.name); }
		++found[a.found]; ranged += a.ranged; ++per[a.region];
	}
	CHECK(kWeapons == 150 && kBosses == 24 && kRegions == 12);
	CHECKM(found[Found::Start] == 1 && found[Found::Trophy] == 24 && found[Found::Core] == 8 && found[Found::Outpost] == 48, "%d %d %d %d", found[Found::Start], found[Found::Trophy], found[Found::Core], found[Found::Outpost]);
	CHECKM(ranged == 43, "%d ranged weapons", ranged);
	for (int r = 0; r < kRegions; ++r) { CHECKM(per[static_cast<Region>(r)] >= 8, "%s has %d weapons", GetRegion(static_cast<Region>(r)).name, per[static_cast<Region>(r)]); }

	{ // Only what was found can be carried, and it survives a save.
		Progress p; SkillBook b, c; std::string err; SkillGraph graph;
		CHECK(graph.Load(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), err)); b.Bind(&graph); c.Bind(&graph);
		CHECK(!p.Owns(Weapon::StreetShortbow) && !p.Equip(1, Weapon::StreetShortbow));
		CHECK(p.Grant(Weapon::StreetShortbow) && !p.Grant(Weapon::StreetShortbow) && !p.Grant(Weapon::TollGlaive) && !p.Grant(Weapon::Refrain) && !p.Grant(Weapon::Count));
		CHECK(!p.Equip(1, Weapon::StreetShortbow) && p.Equip(2, Weapon::StreetShortbow) && !p.Owns(Weapon::TollGlaive));
		p.bosses = 1u << static_cast<int>(Boss::KeeperOfFares);
		Progress q;
		CHECKM(DecodeSave(EncodeSave(p, b), q, c, err), "%s", err.c_str());
		CHECK(q.Owns(Weapon::StreetShortbow) && q.ranged == Weapon::StreetShortbow && q.slots[1] == Weapon::Count && q.Owns(Weapon::BalanceScales) && !q.Owns(Weapon::YewLongbow));
	}
	{ // The strait: the first shore keeps its rim, the sea lies beyond, and the regions change sides there.
		CHECK(World::RegionAt({0.f, kFarShore + 100.f, 0.f}) >= Region::ReedDelta && World::RegionAt({0.f, kFarShore - 100.f, 0.f}) < Region::ReedDelta);
		for (int r = 0; r < kRegions; ++r) { const Region at = static_cast<Region>(r); const Vec3 c = World::Centre(at); CHECKM(World::RegionAt(c) == at && FarShore(at) == (c.y > kFarShore) && c.x > kMapSouth && c.x < kMapNorth && c.y < kMapEast, "%s has its middle in %s", GetRegion(at).name, GetRegion(World::RegionAt(c)).name); }
		float jump = 0.f; for (float x = -1900.f; x < 1900.f; x += 37.f) { jump = std::max(jump, std::fabs(World::Height(x * kM, kFarShore - 5.f) - World::Height(x * kM, kFarShore + 5.f))); }
		CHECKM(jump < 40.f, "a step of %.0f cm along the line between the shores", static_cast<double>(jump));
	}
	return Done("arsenal");
}
