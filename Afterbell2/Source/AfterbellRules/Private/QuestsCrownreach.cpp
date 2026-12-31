#include "SourceKit.h"

// Crownreach: after the race: the seal of the courier. What stands for it in the world is in PlacesCrownreach.cpp.
namespace ab
{
void QuestsCrownreach(QuestLog& q, const World& w)
{
	using namespace kit;
	constexpr Region here = Region::Crownreach;
	// The named hunter of the region. His three signs stand beside the road already.
	Bounty(q, w, "watchmans-rest", here, Weapon::WatchmansRest, "The Man Who Counts",
		"Wanted: Halmar the Toll-Taker. Counts travelers, keeps one in three. Last seen past the north lane, on the road to Lion Gate. Ask nobody. Read what is left.",
		OnLand(6.5f, -104.f), {}, "crownreach-hunter", "Forty-two. I had hoped it would be a round number.");
	Commission(q, w, "ten-nails", here, Weapon::TenNails, "Ten Good Nails", "smith-oru",
		{{"ten boat nails", OnLand(8.f, 146.f), "lies"}, {"the old bell leather", Vec3(-70.f, -44.f, 68.33f) * kM, "climb"}, {"a bag of canal sand", OnLand(58.f, 120.f), "dig"}},
		"Nails from a boat, leather from a bell, sand to cast them in. Hold out your hands. No, both.");
	Cache(q, w, "gutter-star", here, Weapon::GutterStar, "A Star in the Gutter",
		{{OnLand(-41.f, -88.f), "A star, scratched into the gutter stone. One ray is longer than the rest and points down the lane, toward the river."},
			{OnLand(-48.f, 30.f), "The star again, under a drainpipe. The long ray points at the ferry. Under it: NOT BY DAY."}},
		OnLand(-24.f, 139.f), "night");
	Marksman(q, w, "roof-sparrow", here, Weapon::RoofSparrow, "Tin Sparrows", "fruit-seller", OnLand(2.f, -66.f),
		{{Vec3(10.f, -82.f, 21.7f) * kM, {}, 0.f, 0}, {Vec3(12.f, -58.f, 21.8f) * kM, {}, 0.f, 0}, {Vec3(-12.f, -62.f, 22.9f) * kM, {}, 0.f, 0}, {Vec3(-10.f, -48.f, 23.f) * kM, {}, 0.f, 0},
			{Vec3(-8.f, -72.f, 20.1f) * kM, {}, 0.f, 0}, {Vec3(0.f, -44.f, 19.5f) * kM, Vec3(3.f, 0.f, 0.f) * kM, 5.f, 0}},
		50.f, "");
	q.folk.Ask("roof-sparrow", {"The sparrows get my plums before the customers do. So I hung up six of tin.", "Now everybody stops to shoot at them. Stand on the stone and try. The one over the street moves."});
}
} // namespace ab
