#include "FarHands.h"

// The Hanging Court: what its chapter needs in the world. Who says and wants what is in QuestsCourt.cpp.
namespace ab
{
void PlacesCourt(World& w)
{
	Settler s(w, Region::HangingCourt, 5203u);
	const auto Own = [](int k) { return LayerOf(Region::HangingCourt, k); };
	const Layer names = Own(4), rest = Own(5), water = Own(6), taps = Own(7);

	// The bench of the masons, the stone at the foot of the bridge and the basin beside it.
	s.Put(Piece::Stall, 945.f, 626.f, 180.f); s.Put(Piece::LampLit, 942.6f, 628.f, 0.f, 0.f, 0.8f);
	w.AddThing(ThingKind::Relic, "masons-roll", "the roll with thirty-one names", Region::HangingCourt, OnLand(945.f, 630.f), 20.f, "page");
	s.Put(Piece::BlockStack, 938.f, 611.f, 20.f, 0.f, 0.7f); s.Put(Piece::NameWall, 942.4f, 609.f, 90.f, 0.f, 1.f, names);
	w.AddThing(ThingKind::Relic, "heel-stone", "The heel stone of the bridge", Region::HangingCourt, OnLand(941.f, 613.4f), 180.f, "table");
	s.Put(Piece::FrostBasin, 930.f, 613.f, 0.f, 0.f, 0.8f);
	w.AddThing(ThingKind::Relic, "ink-basin", "The basin where they washed their chisels", Region::HangingCourt, OnLand(932.4f, 614.6f), 0.f, "table");
	// Paid: the names at the foot and at both sides of the bridge head. At rest: lamps on the empty bench, and chimes instead of hammers.
	for (const float k : {-1.f, 1.f})
	{
		s.PutAt(Piece::NameWall, Vec3(1053.f, 893.f + 11.f * k, 298.f) * kM, 0.f, {1.f, 1.f, 1.f}, names);
		s.PutAt(Piece::LampLit, Vec3(1053.f, 893.f + 11.f * k, 298.f) * kM, 0.f, {1.f, 1.f, 1.f}, rest);
	}
	for (int i = 0; i < 5; ++i) { s.Put(Piece::LampLit, 940.f + 2.6f * static_cast<float>(i), 623.4f, 0.f, 0.f, 0.6f, rest); }
	s.Put(Piece::WindChimes, 935.f, 625.f, 30.f, 0.f, 0.8f, rest);

	// The smith of the Court makes hinges for doors with nothing behind them, and ties every tool he owns to a string.
	s.Put(Piece::StallBlue, 893.f, 628.f, 90.f); s.Put(Piece::Furnace, 895.f, 622.f, 60.f, 0.f, 0.28f); s.Put(Piece::Crate, 899.6f, 625.f, 30.f, 0.f, 0.8f);
	s.Person("smith-court", "Hesk, hinge smith", s.On(898.f, 628.f), 4, "Everything here is on a string. I dropped a hammer once, up there. I still do not know where it is.").yaw = 90.f;

	// The channel of the aqueduct can be walked from the hillside on planks. Three stones in the arch still have their marks.
	for (int i = 0; i < 2; ++i) { s.PutAt(Piece::Boardwalk, Vec3(1082.6f + 7.8f * static_cast<float>(i), 566.f, 175.4f) * kM, 0.f); }
	// A cedar had grown up through the channel. It stands beside it now.
	for (Placement& p : w.items) { if (p.piece == Piece::Cedar && p.pos.x > 104000.f && p.pos.x < 110000.f && std::fabs(p.pos.y - 56600.f) < 500.f) { p.pos = OnLand(p.pos.x / kM, 575.f); } }
	const char* const stone[3][2] = {{"heel-hill", "The heel stone on the hill side"}, {"heel-gap", "The heel stone on the gap side"}, {"crown-stone", "The crown stone"}};
	const float at[3] = {1077.f, 1043.f, 1060.f};
	for (int i = 0; i < 3; ++i) { w.AddThing(ThingKind::Relic, stone[i][0], stone[i][1], Region::HangingCourt, Vec3(at[i], 566.f, 175.6f) * kM, 90.f, "name").reach = 170.f; s.PutAt(Piece::LampLit, Vec3(at[i], 568.f, 175.6f) * kM, 0.f, {0.6f, 0.6f, 0.6f}, taps); }
	s.Person("ondrej", "Ondrej, arch inspector", s.On(1096.4f, 568.f), 3, "I tap everything twice. Once to ask, once in case it was only being polite.").yaw = 180.f;
	s.Put(Piece::Tent, 1104.f, 560.f, 200.f, 0.f, 0.7f); s.Put(Piece::Crate, 1099.f, 564.f, 20.f);

	// A well that outlived its village, and the boy who was sent there seven hundred years ago.
	s.Put(Piece::WellSweep, 906.f, 682.f, 40.f);
	w.AddThing(ThingKind::Relic, "water-bucket", "the full bucket", Region::HangingCourt, OnLand(909.f, 679.f), 0.f, "bucket");
	w.AddThing(ThingKind::Relic, "bench-water", "The hook under the bench", Region::HangingCourt, OnLand(948.6f, 628.4f), 180.f, "table");
	s.Put(Piece::Barrel, 949.f, 626.6f, 0.f, 0.f, 0.5f, water); s.Put(Piece::Pots, 947.f, 628.f, 0.f, 0.f, 0.8f, water);
	Thing& boy = s.Person("arne", "Arne, water boy", s.On(912.f, 676.f), 23, "They said, run and fetch water. I ran.");
	boy.yaw = 40.f;
	s.Fight("well-husks", "Husks by the well path", 926.f, 668.f, {Foe::Husk, Foe::Husk, Foe::Husk}, 10.f);

	// For the weapons that are found here: somebody who swings a bell weight, three men with a stolen rule, and a lamplighter at the gap.
	s.Fight("swinging-man", "The man with the bell weight", 820.f, 620.f, {Foe::Husk, Foe::Bulwark, Foe::Husk}, 12.f); s.Put(Piece::BellFrame, 815.f, 624.f, 60.f, 0.f, 0.8f);
	s.Put(Piece::CrackedSlab, 886.f, 598.f, 20.f, 0.2f, 0.6f); s.Put(Piece::CrackedSlab, 856.f, 626.f, 70.f, 0.2f, 0.6f);
	s.Fight("rule-keepers", "Sentries with a stolen rule", 966.f, 688.f, {Foe::Halberdier, Foe::Slinger, Foe::Halberdier}, 9.f); s.Put(Piece::CrateStack, 970.f, 692.f, 20.f, 0.f, 0.8f);
	s.Put(Piece::CrackedSlab, 975.f, 598.6f, 0.f, 0.05f, 0.8f); s.Put(Piece::Scree, 1040.f, 581.6f, 80.f, -0.4f, 0.5f);
	s.Person("agda", "Agda, lamplighter", Vec3(1071.f, 901.f, 298.f) * kM, 2, "Eleven lamps on that side, and I am on this one. I count the wind on my fingers and wait for a small one.").yaw = 180.f;
}
} // namespace ab
