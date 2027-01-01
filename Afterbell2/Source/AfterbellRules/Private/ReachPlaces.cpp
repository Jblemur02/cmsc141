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
	Fieldwork f(w, s.x, s.y, s.yaw, 5.f);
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
	(void)&WatchBell; (void)&Hoist; (void)&Plate;
}
} // namespace ab
