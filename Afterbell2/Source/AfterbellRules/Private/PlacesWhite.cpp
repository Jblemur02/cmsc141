#include "FarHands.h"
#include <tuple>

// White Crown: what its chapter needs in the world. Who says and wants what is in QuestsWhite.cpp.
namespace ab
{
void PlacesWhite(World& w)
{
	Settler s(w, Region::WhiteCrown, 5202u);
	const auto Own = [](int k) { return LayerOf(Region::WhiteCrown, k); };
	const Layer buried = Own(0), seven = Own(1), snowed = Own(2), open = Own(4), home = Own(5), one = Own(6), dug = Own(7);

	// The five who came back, and the rail with their hand bells, by the lamp of the village.
	struct Singer { const char* id; const char* name; float x, y; int look; const char* text; };
	for (const Singer& p : {Singer{"marit", "Marit, low voice", 1486.4f, -220.4f, 2, "Nineteen days. I sang so that my feet would have something to do."}, Singer{"tove", "Tove, high voice", 1488.6f, -218.6f, 1, "I hold the high note. Somebody has to. It is very cold up there."},
		Singer{"agna", "Agna, middle voice", 1482.f, -217.6f, 3, "Nobody hears the middle voice until it is missing."}, Singer{"bo", "Little Bo, who breathes", 1484.4f, -216.6f, 0, "I do not sing. I breathe, so that the others know when."}, Singer{"sunna", "Sunna, who counts", 1479.6f, -219.4f, 5, "I count the rests. There were more rests than song, out there."}}) { s.Person(p.id, p.name, s.On(p.x, p.y), p.look, p.text); }
	s.Put(Piece::Rail, 1481.f, -222.4f, 90.f, 0.f, 0.3f);
	const char* const bells[4][2] = {{"handbell-breath", "The bell without a tongue"}, {"handbell-middle", "The bell of the middle voice"}, {"handbell-low", "The bell of the low voice"}, {"handbell-high", "The bell of the high voice"}};
	for (int i = 0; i < 4; ++i) { w.AddThing(ThingKind::Relic, bells[i][0], bells[i][1], Region::WhiteCrown, OnLand(1477.f + 2.6f * static_cast<float>(i), -223.6f), 90.f, "bell").reach = 150.f; }
	s.Fight("false-voices", "The false choir", 1560.f, -232.f, {Foe::Chanter, Foe::Husk, Foe::Husk}, 12.f);

	// A forge without a roof, because snow falling on the steel is part of the work.
	s.Put(Piece::Furnace, 1447.f, -285.f, 90.f, 0.f, 0.28f); s.Put(Piece::Crate, 1451.f, -287.4f, 15.f, 0.f, 0.8f); s.Put(Piece::FrostBasin, 1454.4f, -286.f, 0.f, 0.f, 0.5f); s.Put(Piece::Torch, 1449.f, -281.f);
	s.Person("smith-white", "Gudrun, snow smith", s.On(1451.4f, -284.6f), 1, "I put my hand in the snow after every tenth blow. The steel gets a turn after every hundredth.").yaw = 0.f;

	// The door of the monastery: snow against two shut leaves, or two lamps and a stove.
	for (const float k : {-1.f, 1.f})
	{
		s.PutAt(Piece::CrossingLeaf, Vec3(1648.6f, -190.f + 2.5f * k, 276.f) * kM, k > 0.f ? 180.f : 0.f, {0.9f, 0.95f, 0.8f}, buried);
		s.PutAt(Piece::CrossingLeaf, Vec3(1648.6f, -190.f + 2.5f * k, 276.f) * kM, k > 0.f ? -90.f - 20.f : -90.f + 20.f, {0.9f, 0.95f, 0.8f}, open);
		s.Put(Piece::LampLit, 1647.f, -190.f + 5.4f * k, 180.f, 0.f, 1.2f, open);
		s.Put(Piece::LampLit, 1600.f, -205.f + 8.f * k, 180.f, 0.f, 1.f, open);
	}
	s.Put(Piece::SnowDrift, 1648.f, -190.f, 90.f, -0.1f, 1.f, buried); s.Put(Piece::SnowDrift, 1649.f, -194.f, 60.f, 0.f, 1.1f, buried);
	s.Put(Piece::BrazierLit, 1649.4f, -190.f, 0.f, 0.f, 0.8f, open); s.Put(Piece::BrazierLit, 1604.f, -214.f, 0.f, 0.f, 0.9f, open); s.Put(Piece::Sacks, 1606.f, -216.f, 40.f, 0.f, 1.f, open);
	w.AddThing(ThingKind::Relic, "hymn-page", "the last page of the hymn", Region::WhiteCrown, OnLand(1597.6f, -209.4f), 200.f, "page");
	s.Put(Piece::Bollard, 1597.6f, -209.4f, 0.f, -0.5f, 0.7f);
	// Five lamps on five doorsteps.
	for (const Vec2& p : {Vec2{1479.f, -293.6f}, Vec2{1471.8f, -262.f}, Vec2{1510.f, -293.2f}, Vec2{1494.f, -292.f}, Vec2{1529.6f, -274.f}}) { s.Put(Piece::LampLit, p.x, p.y, 0.f, 0.f, 1.f, home); }

	// Seven cups on a table above the last house, and the ring where six men and one woman stood.
	s.Put(Piece::StallBlue, 1527.f, -306.f, 90.f); s.Put(Piece::LampLit, 1530.f, -308.f, 0.f, 0.f, 0.8f);
	for (int i = 0; i < 7; ++i) { s.Put(Piece::Pots, 1524.6f + 0.8f * static_cast<float>(i), -302.6f, 30.f * static_cast<float>(i), 0.f, 0.45f, seven); }
	s.Put(Piece::Pots, 1527.f, -302.6f, 0.f, 0.f, 0.45f, one);
	s.Person("ebba", "Ebba, snow-marker", s.On(1529.4f, -303.4f), 2, "Seven cups. I know there is only me. Sit down anyway.").yaw = 60.f;
	for (int i = 0; i < 6; ++i) { const float x = 1532.f - 2.f * static_cast<float>(i), y = -314.f - 11.f * static_cast<float>(i); s.Put(Piece::Withy, x, y, 60.f * static_cast<float>(i)); }
	const float track[4][2] = {{1519.f, -331.f}, {1506.f, -352.f}, {1513.f, -372.f}, {1494.f, -380.f}};
	const char* const seen[4] = {"Footprints", "Footprints", "A trampled place", "A ring in the snow"};
	for (int i = 0; i < 4; ++i) { char id[16]; std::snprintf(id, sizeof(id), "track-%d", i + 1); w.AddThing(ThingKind::Relic, id, seen[i], Region::WhiteCrown, OnLand(track[i][0], track[i][1]), 40.f * static_cast<float>(i), "tracks"); }
	s.Fight("borrowed-coats", "Borrowed coats", 1477.f, -378.f, {Foe::Veiled, Foe::Veiled, Foe::Veiled}, 13.f);
	for (int i = 0; i < 7; ++i) { const Vec3 d = YawDir(51.4f * static_cast<float>(i)); s.Put(Piece::FieldStone, 1477.f + d.x * 6.4f, -378.f + d.y * 6.4f, 51.4f * static_cast<float>(i), 0.f, 0.5f); }
	w.AddThing(ThingKind::Relic, "chime-staff", "the chime staff", Region::WhiteCrown, OnLand(1477.f, -378.f), 20.f, "staff");

	// A house of which only the roof is left, and the old man under it.
	s.Put(Piece::HouseLow, 1557.f, -264.f, 180.f, -3.5f);
	for (const auto& [x, y, k, l] : {std::tuple{1551.f, -263.f, 1.5f, snowed}, std::tuple{1557.f, -258.4f, 1.6f, Layer::Always}, std::tuple{1557.f, -269.6f, 1.6f, Layer::Always}, std::tuple{1563.f, -264.f, 1.7f, Layer::Always}}) { s.Put(Piece::SnowDrift, x, y, 30.f + 7.f * y, -0.2f, k, l); }
	s.Put(Piece::LampLit, 1550.f, -260.4f, 0.f, 0.f, 1.f, dug); s.Put(Piece::BrazierLit, 1557.f, -264.f, 0.f, 2.7f, 0.5f, dug);
	for (int i = 0; i < 3; ++i) { char id[16]; std::snprintf(id, sizeof(id), "warm-snow-%d", i + 1); w.AddThing(ThingKind::Relic, id, "Snow that is warm", Region::WhiteCrown, OnLand(1546.6f, -266.4f + 3.6f * static_cast<float>(i)), 30.f * static_cast<float>(i), "snow"); }
	s.Person("halvard", "Halvard, sweep", s.On(1520.f, -248.f), 3, "Eleven, twelve, thirteen. I count the chimneys every morning.").yaw = 0.f;
	s.Person("nilo", "Grandfather Nilo", s.On(1547.4f, -259.f), 5, "I was not buried. I was inside.").yaw = 180.f;
	s.Fight("thin-wolves", "Thin wolves", 1545.f, -246.f, {Foe::Hound, Foe::Hound}, 9.f);

	// For the weapons that are found here: a thief with carved feet, a sledge that lost its chain, a vein of blue ice, and a ring on the slope.
	s.Fight("white-hare", "The White Hare", 1412.f, -205.f, {Foe::Veiled, Foe::Veiled}, 10.f); s.Put(Piece::Crate, 1408.f, -202.f, 30.f, 0.f, 0.8f); s.Put(Piece::Sacks, 1409.6f, -200.6f, 80.f);
	s.Fight("chain-wardens", "Wardens by a broken sledge", 1430.f, -270.f, {Foe::Halberdier, Foe::Slinger}, 10.f); s.Put(Piece::Cart, 1426.f, -273.f, 130.f);
	for (const auto& [x, y] : {std::pair{1560.f, -302.f}, std::pair{1572.f, -299.f}, std::pair{1585.f, -300.f}}) { s.Put(Piece::IceSlab, x, y, 100.f, -0.3f, 0.35f); }
	s.Fight("slope-ring", "Wardens who do not bow", 1498.f, -330.f, {Foe::Halberdier, Foe::Veiled, Foe::Halberdier, Foe::Bulwark, Foe::Veiled, Foe::Halberdier}, 11.f);
	for (int i = 0; i < 6; ++i) { const Vec3 d = YawDir(60.f * static_cast<float>(i) + 30.f); s.Put(Piece::Withy, 1498.f + d.x * 11.f, -330.f + d.y * 11.f, 60.f * static_cast<float>(i)); }
	s.Person("brida", "Brida, wrestler", s.On(1505.f, -317.f), 4, "I bow to doors. They have thrown more people than I have.").yaw = 240.f;
}
} // namespace ab
