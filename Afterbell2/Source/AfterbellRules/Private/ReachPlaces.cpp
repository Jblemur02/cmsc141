// Where the watch bells, the hoists and the plates stand. Nothing in a story or an errand asks for any of them.
#include "ab/World.h"

namespace ab
{
namespace
{
struct Spot { const char* id; const char* name; float x, y, yaw; };
/** A bell on a frame of its own, outside the camp it once served. */
void WatchBell(World& w, const Spot& s)
{
	Fieldwork f(w, s.x, s.y, s.yaw, 5.f);
	f.Put(Piece::BellFrame, 0.f, 0.f, 0.f, {0.7f, 0.7f, 0.7f});
	ReachMark m;
	m.id = std::string("watch-bell-") + s.id; m.name = s.name; m.kind = SpotKind::Bell; m.region = World::RegionAt(OnLand(s.x, s.y)); m.pos = f.At(0.f, 0.f); m.yaw = s.yaw;
	m.spot = m.pos + Vec3(0.f, 0.f, 231.f); m.stand = f.At(16.f, 0.f);
	w.reachMarks.push_back(m);
}
/** A hoist whose load nobody has taken down. */
void Hoist(World& w, const Spot& s, int tier)
{
	Fieldwork f(w, s.x, s.y, s.yaw, 8.f);
	f.Put(Piece::Hoist, 0.f, 0.f);
	ReachMark m;
	m.id = std::string("load-") + s.id; m.name = s.name; m.kind = SpotKind::Tie; m.region = World::RegionAt(OnLand(s.x, s.y)); m.pos = f.At(0.f, 0.f); m.yaw = s.yaw;
	m.box = f.At(1.65f, 0.f); m.spot = m.box + Vec3(0.f, 0.f, kTieHigh); m.stand = f.At(11.f, 3.f);
	m.silver = 45 + 15 * tier; m.scrap = 3 + tier; m.lots = 1;
	w.reachMarks.push_back(m);
}
/** A plate, and to the right of the way back from it a locker that looks at nothing else. */
void Plate(World& w, const Spot& s, int tier)
{
	Fieldwork f(w, s.x, s.y, s.yaw, 11.f);
	f.Put(Piece::BankPlate, 0.f, 0.f);
	ReachMark m;
	m.id = std::string("plate-") + s.id; m.name = s.name; m.kind = SpotKind::Plate; m.region = World::RegionAt(OnLand(s.x, s.y)); m.pos = f.At(0.f, 0.f); m.yaw = s.yaw;
	m.spot = m.pos + Vec3(0.f, 0.f, 151.f) + YawDir(s.yaw) * 1.5f;
	m.box = f.At(6.5f, 4.5f); m.boxYaw = DirYaw(m.pos - m.box); m.latch = m.box + YawDir(m.boxYaw) * 27.f + Vec3(0.f, 0.f, 118.f);
	m.stand = f.At(9.f, -6.2f);
	m.silver = 70 + 20 * tier; m.scrap = 5 + tier; m.lots = 2;
	w.reachMarks.push_back(m);
}
} // namespace

void World::BuildReach()
{
	// Each lies just outside an outpost, on level ground beside the road and off every way that is walked, far enough from the nearest guard to be used unseen.
	static const Spot bells[] =
	{
		{"potters", "Potters' watch bell", -315.f, 84.f, 135.f}, {"tar", "Tar sheds watch bell", -1217.f, 102.f, 225.f}, {"slag", "Slag watch bell", 332.f, -994.f, 225.f},
		{"yard", "Hanging watch bell", 717.f, 762.f, 45.f}, {"eel", "Eel rack watch bell", 551.f, 2662.f, 315.f}, {"salt", "Salt pens watch bell", -1081.f, 3250.f, 225.f},
		{"lava", "Shelf watch bell", -1838.f, 4552.f, 180.f}, {"root", "Root chapel watch bell", 1469.f, 3521.f, 315.f}, {"palace", "Tide watch bell", 1356.f, 5411.f, 180.f}
	};
	static const Spot hoists[] =
	{
		{"quay", "Quay hoist", -198.f, 135.f, 180.f}, {"beech", "Beech hoist", 309.f, 874.f, 135.f}, {"chain", "Tide chain hoist", -1256.f, -2.f, 45.f},
		{"furnace", "Furnace hoist", -39.f, -970.f, 315.f}, {"perch", "Perch hoist", 1156.f, 828.f, 0.f}, {"dye", "Dyers' hoist", -222.f, 2753.f, 45.f},
		{"arch", "Caravan hoist", -711.f, 2858.f, 135.f}, {"sap", "Sap hoist", 1039.f, 3177.f, 315.f}, {"silver", "Silver hoist", 1343.f, 5422.f, 270.f}, {"reed", "Reed hoist", 144.f, 4935.f, 315.f}
	};
	static const Spot plates[] =
	{
		{"lion", "Lion Gate locker", 6.f, -257.f, 45.f}, {"pier", "Salt pier locker", -1027.f, 243.f, 315.f}, {"ramp", "Coal ramp locker", 161.f, -1110.f, 135.f},
		{"locks", "Flood lock locker", 377.f, 3172.f, 225.f}, {"bastion", "Sun bastion locker", -1575.f, 3642.f, 135.f}, {"mallet", "Mallet works locker", -869.f, 4413.f, 135.f},
		{"briar", "Briar manor locker", 1512.f, 3840.f, 180.f}, {"pens", "Pilgrim pens locker", -139.f, 5721.f, 180.f}
	};
	for (const Spot& s : bells) { WatchBell(*this, s); }
	for (const Spot& s : hoists) { Hoist(*this, s, s.y * kM > kFarShore ? 2 : 1); }
	for (const Spot& s : plates) { Plate(*this, s, s.y * kM > kFarShore ? 2 : 1); }
}
} // namespace ab
