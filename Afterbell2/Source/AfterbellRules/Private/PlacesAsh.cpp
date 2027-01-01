#include "FarHands.h"
#include <tuple>

// The Ash Steps: what its chapter needs in the world. Who says and wants what is in QuestsAsh.cpp.
namespace ab
{
void PlacesAsh(World& w)
{
	Settler s(w, Region::AshSteps, 5201u);
	// The valve house stands between the hearth of the forge and the shed with the molds. One main, two wheels.
	const Layer before = LayerOf(Region::AshSteps, 0), crew = LayerOf(Region::AshSteps, 4), molds = LayerOf(Region::AshSteps, 5);
	const auto Scene = [&s](Piece p, float x, float y, float yaw, float k, Layer l, float lift = 0.f) { s.Put(p, x, y, yaw, lift, k, l); };
	Scene(Piece::QuarryHouse, 352.f, -1078.f, -90.f, 0.62f, Layer::Always);
	w.AddThing(ThingKind::Relic, "valve-house", "the coke bin", Region::AshSteps, OnLand(352.f, -1084.4f), -90.f, "crate").reach = 260.f;
	for (const auto& [id, name, x] : {std::tuple{"wheel-forge", "The wheel of the forge", 356.f}, std::tuple{"wheel-oven", "The wheel of the mold oven", 348.f}})
	{
		s.Put(Piece::Winch, x, -1083.f, -90.f, 0.f, 0.8f);
		w.AddThing(ThingKind::Relic, id, name, Region::AshSteps, OnLand(x, -1084.8f), -90.f, "table");
	}
	w.AddThing(ThingKind::Relic, "coke-1", "a basket of coke", Region::AshSteps, OnLand(322.f, -1090.f), 20.f, "basket");
	w.AddThing(ThingKind::Relic, "coke-2", "a basket of coke", Region::AshSteps, OnLand(379.f, -1101.f), 70.f, "basket");
	// The hearth: a small furnace of its own, an anvil block, and the lane where the crew sits.
	Scene(Piece::Furnace, 378.f, -1080.f, 180.f, 0.34f, Layer::Always);
	Scene(Piece::Chimney, 383.f, -1076.f, 0.f, 0.5f, Layer::Always);
	Scene(Piece::BrazierLit, 373.4f, -1080.f, 0.f, 0.9f, before); Scene(Piece::BrazierLit, 373.4f, -1080.f, 0.f, 1.15f, crew); Scene(Piece::Brazier, 373.4f, -1080.f, 0.f, 0.9f, molds);
	for (const float y : {-1075.f, -1089.f}) { Scene(Piece::Torch, 371.f, y, 180.f, 1.f, crew); }
	Scene(Piece::CrateStack, 377.f, -1090.f, 20.f, 0.7f, crew); Scene(Piece::Cart, 368.f, -1092.f, 100.f, 1.f, molds); Scene(Piece::LooseSlab, 375.f, -1083.f, 40.f, 1.4f, molds);
	// The shed: an oven, and what forty years have left on the boards.
	Scene(Piece::Stall, 330.f, -1078.f, 180.f, 1.25f, Layer::Always); Scene(Piece::Stall, 330.f, -1072.f, 180.f, 1.25f, Layer::Always);
	Scene(Piece::Furnace, 324.f, -1084.f, 0.f, 0.3f, Layer::Always);
	for (const Layer l : {before, molds}) { for (int i = 0; i < 8; ++i) { Scene(Piece::Pots, 326.4f + 1.2f * static_cast<float>(i % 4), -1069.f - 1.6f * static_cast<float>(i / 4), 40.f * static_cast<float>(i), 1.f, l); } }
	Scene(Piece::LampLit, 327.f, -1080.4f, 0.f, 0.9f, molds); Scene(Piece::BrazierLit, 328.f, -1085.4f, 0.f, 0.7f, molds);
	for (int i = 0; i < 8; ++i) { Scene(i % 2 ? Piece::LooseSlab : Piece::Litter, 326.4f + 1.2f * static_cast<float>(i % 4), -1069.f - 1.6f * static_cast<float>(i / 4), 50.f * static_cast<float>(i), 0.9f, crew); }
	s.Person("wenda", "Wenda, forge crew", s.On(369.f, -1085.f), 1, "Eleven of us on one hearth. We take turns being warm in front and cold behind.").yaw = 180.f;
	s.Person("forge-hand", "Forge hand", s.On(371.f, -1087.f), 4, "Mind the bucket. It is the other bucket that is water.").yaw = 60.f;
	s.Person("gerrit", "Master Gerrit, molds", s.On(332.6f, -1083.f), 2, "Each of these is a thing that broke once and need not break again.").yaw = 0.f;

	// Where the burned are looked after: out of the smoke, below the third step.
	s.Put(Piece::Tent, 388.f, -1203.f, 60.f, 0.f, 0.8f); s.Put(Piece::FrostBasin, 380.f, -1206.f, 0.f, 0.f, 0.6f); s.Put(Piece::Sacks, 384.f, -1204.f); s.Put(Piece::LampLit, 382.f, -1202.4f, 0.f, 0.f, 0.8f);
	s.Person("pilar", "Pilar, burn nurse", s.On(382.f, -1199.f), 2, "Do not touch anything until I have counted to ten.").yaw = 30.f;
	s.Person("joss", "Joss, apprentice", s.On(384.6f, -1201.f), 0, "They are not stuck. I am only not done holding them.").yaw = 20.f;
	w.AddThing(ThingKind::Relic, "salve-jar", "the jar of willow salve", Region::AshSteps, Vec3(401.f, -1151.f, 128.f) * kM, 0.f, "bowl");
	s.Fight("ash-lane", "Husks in the lane", 356.f, -1172.f, {Foe::Husk, Foe::Husk}, 9.f);

	// For the weapons that are found here: lamps where there is no house, what sits on the bronze, and a runner by the stairs.
	s.Fight("false-lamps", "The two who carry false lamps", 292.f, -1012.f, {Foe::Veiled, Foe::Veiled}, 11.f);
	s.Put(Piece::LanternPost, 271.f, -1062.f, 40.f); s.Put(Piece::LanternPost, 286.4f, -1041.f, 200.f); s.Put(Piece::LampLit, 304.f, -1004.f, 0.f, 0.f, 0.9f); s.Put(Piece::LampLit, 281.f, -1003.f, 0.f, 0.f, 0.9f);
	s.Fight("bronze-husks", "Husks round a burst bell", 330.f, -1244.f, {Foe::Husk, Foe::Husk, Foe::Husk}, 10.f); s.Put(Piece::BellFrame, 334.f, -1248.f, 30.f, 0.f, 0.7f); s.Put(Piece::Litter, 329.f, -1246.f, 10.f);
	s.Person("tilde", "Tilde, ore runner", s.On(366.f, -1163.f), 1, "Up with the ore, down with the empties. I run on the spot while I wait. It keeps the knees warm.").yaw = 200.f;
}
} // namespace ab
