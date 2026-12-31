#include "FarHands.h"

// Drowned Harbor: what its chapter needs in the world. Who says and wants what is in QuestsHarbor.cpp.
namespace ab
{
void PlacesHarbor(World& w)
{
	const Region here = Region::DrownedHarbor;
	Settler s(w, here, 5301u);
	const Layer cold = LayerOf(here, 1), living = LayerOf(here, 4), dead = LayerOf(here, 5), wicks = LayerOf(here, 6);
	const auto Lay = [&](const char* id, const char* name, const Vec3& at, const char* look, float reach = 0.f) { Thing& t = w.AddThing(ThingKind::Relic, id, name, here, at, 0.f, look); if (reach > 0.f) { t.reach = reach; } };

	// The quay light, dry since the autumn, and the last cask that would fill it.
	s.Put(Piece::LampTower, -1329.f, 277.f, 0.f);
	s.Put(Piece::Barrel, -1323.f, 279.4f); s.Put(Piece::Crate, -1323.4f, 274.f, 15.f, 0.f, 0.8f);
	Lay("oil-cask", "the last cask of oil", OnLand(-1311.f, 262.f), "jar");
	Lay("quay-light", "The quay light", OnLand(-1325.f, 276.6f), "table");
	s.Put(Piece::Crate, -1311.6f, 221.f, 5.f, 0.f, 1.1f); s.Put(Piece::Barrel, -1310.4f, 222.6f, 0.f, 0.f, 0.9f);
	Lay("lamp-store", "The store of the tide lamps", OnLand(-1313.2f, 222.6f), "table");
	// Plates at the feet of three of the five lamps.
	Lay("lamp-plate-1", "Wipe the plate of the first lamp", OnLand(-1320.4f, 170.4f), "sign");
	Lay("lamp-plate-3", "Wipe the plate of the third lamp", OnLand(-1320.4f, 209.6f), "sign");
	Lay("lamp-plate-5", "Wipe the plate of the fifth lamp", OnLand(-1324.4f, 243.6f), "sign");
	s.Person("juro", "Juro, skipper", OnLand(-1316.f, 268.f), 4, "I came in on the smell of frying.").yaw = 270.f;
	s.Person("gesa", "Gesa, widow of the Patience", OnLand(-1317.6f, 206.6f), 2, "Forty years I have been cross with him for not wearing his scarf.").yaw = 250.f;

	// For the living: the great light burns, and two boats lie under it. The five lamps are out, and the pier they paid for stays.
	s.PutAt(Piece::LampLit, OnLand(-1329.f, 277.f, 11.2f), 0.f, {1.6f, 1.6f, 1.6f}, living);
	s.PutAt(Piece::BrazierLit, OnLand(-1322.f, 270.f), 0.f, {0.4f, 0.4f, 0.4f}, living);
	s.PutAt(Piece::Pier, Vec3(-1330.f, 300.f, 2.6f) * kM, 90.f, {1.f, 1.f, 1.f}, living);
	s.PutAt(Piece::Skiff, Vec3(-1337.f, 301.f, 1.4f) * kM, 85.f, {1.f, 1.f, 1.f}, living);
	s.PutAt(Piece::Skiff, OnLand(-1334.f, 262.f, 0.2f), 110.f, {1.f, 1.f, 1.f}, living);
	s.Put(Piece::NetRack, -1318.f, 274.f, 90.f, 0.f, 0.7f, living);
	// For the dead: the lamps stay lit, and somebody has put out what one puts out for people who are late.
	for (int i = 0; i < 5; ++i)
	{
		const float x = -1319.4f + 4.f * static_cast<float>(i % 2), y = 169.6f + 22.f * static_cast<float>(i) - (i == 4 ? 14.f : 0.f);
		s.Put(Piece::LanternRaft, x, y, 90.f, 0.05f, 0.5f, dead);
	}
	s.Put(Piece::LampLit, -1314.f, 224.4f, 0.f, 0.f, 0.6f, dead);

	// Sabo's channel: three withies, the first on the flats, the other two on sandbars beside the crooked jetty, which are only out of the water while the tide is.
	s.Put(Piece::Stall, -1300.6f, 214.f, 270.f);
	s.Person("sabo", "Sabo, who trims wicks", OnLand(-1303.6f, 211.6f), 2, "Ninety-one matches to a box. They print a hundred on it.").yaw = 270.f;
	Lay("wick-lamp", "the burning lamp", OnLand(-1304.6f, 216.6f), "lamp");
	const Vec3 red = OnLand(-1345.f, 234.f), white = Vec3(-1403.f, 206.4f, 0.f) * kM, last = Vec3(-1441.f, 232.6f, 0.f) * kM;
	for (const Vec3& at : {white, last}) { s.PutAt(Piece::Shoal, at - Vec3(0.f, 0.f, 6.f), 20.f, {0.34f, 0.4f, 0.42f}); }
	for (const Vec3& at : {red, white, last})
	{
		s.PutAt(Piece::Withy, at + Vec3(0.f, 0.f, 10.f), 40.f, {1.f, 1.f, 1.f}, cold);
		s.PutAt(Piece::WithyLit, at + Vec3(0.f, 0.f, 10.f), 40.f, {1.f, 1.f, 1.f}, wicks);
	}
	Lay("wick-red", "The red wick", red + Vec3(90.f, 0.f, 0.f), "table"); Lay("wick-white", "Light the white wick", white + Vec3(90.f, 0.f, 24.f), "table", 240.f); Lay("wick-last", "Light the last wick", last + Vec3(90.f, 0.f, 24.f), "table", 240.f);
	s.Person("kaya", "Kaya, pilot of the Heron", OnLand(-1314.f, 256.6f), 3, "Who shoots like that?").yaw = 200.f;
	s.PutAt(Piece::Skiff, Vec3(-1352.f, 262.f, 0.4f) * kM, 20.f, {1.15f, 1.15f, 1.15f}, wicks);

	// Where the other weapons of the harbor come from.
	s.Person("ulla", "Ulla, who casts lead", OnLand(-1216.f, 196.f), 2, "It is one fathom and a hand. It is always one fathom and a hand.").yaw = 120.f;
	s.Put(Piece::Furnace, -1210.6f, 193.4f, 180.f, 0.f, 0.2f); s.Put(Piece::Pots, -1214.6f, 193.8f, 0.f, 0.f, 0.8f);
	s.Person("bero", "Bero, who washes bottles", OnLand(-1334.6f, 253.4f), 2, "Mind your feet. Those are drying.").yaw = 200.f;
	s.Put(Piece::Pots, -1333.4f, 255.6f, 30.f, 0.f, 1.f); s.Put(Piece::Barrel, -1332.4f, 252.f, 0.f, 0.f, 0.9f);
	for (const Vec3& at : {Vec3(-1350.f, 236.f, 0.f), Vec3(-1352.f, 264.f, 0.f), Vec3(-1361.f, 238.f, 0.f), Vec3(-1362.f, 261.f, 0.f)}) { s.PutAt(Piece::Bollard, OnLand(at.x, at.y), 0.f, {0.35f, 0.35f, 6.4f}); }
	s.Person("hollis", "Hollis, warden of the wall", OnLand(-1328.f, 221.4f), 4, "Do not lean on that. That is me.").yaw = 260.f;
	for (int i = 0; i < 4; ++i) { s.PutAt(Piece::Rampart, OnLand(-1333.6f, 212.4f + 3.6f * static_cast<float>(i) + (i > 1 ? 3.6f : 0.f)), 0.f, {1.f, 2.4f, 0.8f}); }
	s.Fight("old-pinch", "Old Pinch", -1288.f, 131.f, {Foe::Bulwark, Foe::Watchman, Foe::Watchman}, 14.f);
	s.Fight("chain-men", "The chain men", -1238.f, 150.f, {Foe::Halberdier, Foe::Watchman}, 11.f);
	s.Fight("sea-wall-surf", "What comes with the sea", -1343.f, 221.f, {Foe::Husk, Foe::Husk, Foe::Husk, Foe::Watchman, Foe::Husk, Foe::Bulwark}, 14.f);
}
} // namespace ab
