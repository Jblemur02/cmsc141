// The second half of the first shore: what follows the deeds on the Ash Steps, in White Crown and at the Hanging Court, and the stories told there.
// Every quest is played with keys from a clean slot, both ways where there are two, with a death and a reload in the middle of each kind of step.
// parts: heat tongs hymn cups chimney unpaid arch bucket
#include "homeb.h"
#include <cstring>
using namespace ab;

namespace
{
void Heat(Shore& r)
{
	Game& g = r.g;
	for (int side = 0; side < 2; ++side)
	{
		r.sides["ash-heat"] = side;
		r.Old("lower-streets", "heat-for-one", OnLand(345.f, -1128.f));
		CHECK(r.On(LayerOf(Region::AshSteps, 0)) && !r.On(LayerOf(Region::AshSteps, 4)) && !r.On(LayerOf(Region::AshSteps, 5)));
		CHECK(r.Speaks("foreman", "coke for one fire") && r.At("heat-for-one") == "coke");
		// Coke does not break. He carries the first basket the whole way on foot, and is beaten on the way with the second.
		CHECK(r.Touch("coke-1", Verb::Lift) && g.quests.hands == "coke-1"); CHECK(r.Bring("valve-house")); CHECK(r.Got("heat-for-one") == 1);
		if (side == 0) { CHECK(r.Touch("coke-2", Verb::Lift)); r.Run(0.3f); r.DieAt("heat-for-one"); CHECK(r.Got("heat-for-one") == 1); }
		CHECK(r.Play("heat-for-one", "pressure"));
		r.Near(OnLand(352.f, -1088.f), 200.f); r.Run(3.f);
		if (side == 1) { r.DieAt("heat-for-one"); }
		CHECK(r.Play("heat-for-one", "heat"));
		// Asked once more before it is so. No is an answer too.
		CHECK(r.Touch(side ? "wheel-oven" : "wheel-forge", Verb::Decide)); g.Answer(false); r.Run(0.3f); CHECK(r.At("heat-for-one") == "heat" && g.quests.Chosen("ash-heat").empty());
		CHECK(r.Play("heat-for-one"));
		CHECK(g.quests.Chosen("ash-heat") == (side ? "molds" : "crew") && r.Crash() && g.quests.Chosen("ash-heat") == (side ? "molds" : "crew"));
		CHECK(!r.On(LayerOf(Region::AshSteps, 0)) && r.On(LayerOf(Region::AshSteps, 4)) == (side == 0) && r.On(LayerOf(Region::AshSteps, 5)) == (side == 1));
		r.Away(OnLand(352.f, -1096.f));
		CHECK(side ? r.Stands("wenda", 364.f, -1096.f) && r.Stands("gerrit", 332.6f, -1083.f) : r.Stands("wenda", 369.f, -1085.f) && r.Stands("gerrit", 369.f, -1077.f));
		CHECK(r.Speaks("foreman", side ? "eleven letters" : "Gerrit held the door")); CHECK(r.Speaks("wenda", side ? "Coal Ramp" : "Still lit")); CHECK(r.Speaks("gerrit", side ? "All whole" : "from memory"));
		CHECK(r.Reload() && !g.quests.Active("heat-for-one"));
	}
}

void Tongs(Shore& r)
{
	Game& g = r.g; const char* const q = "steady-hands";
	r.Fresh(OnLand(376.f, -1192.f));
	CHECK(r.Step("none") == false && r.Play(q, "salve"));
	// The jar is glass. A blow takes it, and there is another where it stood. Then down the stairs with it, on foot.
	CHECK(r.Touch("salve-jar", Verb::Lift)); r.Run(0.3f); r.DieAt(q); CHECK(g.quests.hands.empty() && r.Shown("salve-jar"));
	CHECK(r.Touch("salve-jar", Verb::Lift)); CHECK(r.Bring("joss", {OnLand(394.f, -1159.f), OnLand(360.f, -1159.f), OnLand(366.f, -1172.f), OnLand(367.f, -1188.f)}));
	CHECK(r.At(q) == "breaths" && r.Reload());
	r.Near(OnLand(381.f, -1202.4f), 200.f); r.Run(4.f); r.DieAt(q);
	CHECK(r.Play(q, "walk"));
	r.Near(OnLand(383.f, -1199.f), 200.f); r.Beside([&] { return g.ThingPos(static_cast<size_t>(r.world.ThingIndex("joss"))); }, 60.f, [&] { return Dist2D(g.ThingPos(static_cast<size_t>(r.world.ThingIndex("joss"))), OnLand(367.f, -1189.f)) < 300.f; }); r.DieAt(q);
	CHECK(r.Play(q, "tell")); CHECK(!g.prog.Owns(Weapon::TongsOfMercy));
	CHECK(r.Speaks("ash-widow", "I sewed that belt")); r.Run(0.5f);
	CHECK(g.quests.Done(q) && g.prog.Owns(Weapon::TongsOfMercy) && r.Told("The tongs are yours"));
	CHECK(r.Reload() && g.prog.Owns(Weapon::TongsOfMercy)); r.Away(OnLand(360.f, -1150.f)); CHECK(r.Stands("joss", 363.4f, -1144.4f)); CHECK(r.Speaks("joss", "spoon")); CHECK(r.Speaks("pilar", "He slept"));
}

void Hymn(Shore& r)
{
	Game& g = r.g; const char* const q = "one-more-hymn";
	r.Fresh(OnLand(1500.f, -236.f)); CHECK(!r.Shown("marit") && !r.Shown("bo"));
	for (int side = 0; side < 2; ++side)
	{
		r.sides["last-page"] = side;
		r.Old("bell-choir", q, OnLand(1500.f, -236.f)); CHECK(r.Shown("marit") && r.Shown("tove") && r.Shown("agna") && r.Shown("bo") && r.Shown("sunna"));
		CHECK(r.Speaks("abbess", "where to come in") && r.At(q) == "order");
		// The wrong bell, and all of them fall silent.
		CHECK(r.Touch("handbell-low", Verb::Use) && r.Got(q) == 1); CHECK(r.Touch("handbell-middle", Verb::Use)); r.Run(0.2f); CHECK(r.Got(q) == 0 && r.Told("Begin again"));
		CHECK(r.Touch("handbell-low", Verb::Use) && r.Touch("handbell-high", Verb::Use) && r.Reload() && r.Got(q) == 2); if (!side) { r.DieAt(q); CHECK(r.Got(q) == 2); }
		CHECK(r.Touch("handbell-middle", Verb::Use) && r.Touch("handbell-breath", Verb::Use)); r.Run(0.3f); CHECK(r.At(q) == "climb");
		if (side)
		{
			r.Near(OnLand(1487.f, -224.f), 200.f); r.Beside([&] { return g.ThingPos(static_cast<size_t>(r.world.ThingIndex("marit"))); }, 60.f, [&] { return Dist2D(g.ThingPos(static_cast<size_t>(r.world.ThingIndex("marit"))), OnLand(1530.f, -236.f)) < 300.f; }); r.DieAt(q);
		}
		CHECK(r.Play(q, "page"));
		r.Away(OnLand(1590.f, -212.f)); CHECK(r.Stands("abbess", 1599.6f, -207.4f) && r.Stands("marit", 1595.f, -206.4f) && r.Shown("hymn-page"));
		CHECK(r.Speaks("abbess", "nineteen beds")); CHECK(r.Speaks("marit", "this high"));
		CHECK(r.Touch("hymn-page", Verb::Lift)); if (!side) { r.DieAt(q); }
		CHECK(r.Play(q)); CHECK(g.quests.Chosen("last-page") == (side ? "home" : "stay"));
		CHECK(r.Crash() && r.On(LayerOf(Region::WhiteCrown, 0)) == (side == 1) && r.On(LayerOf(Region::WhiteCrown, 4)) == (side == 0) && r.On(LayerOf(Region::WhiteCrown, 5)) == (side == 1));
		CHECK((g.prog.stops.count("winter-door") > 0) == (side == 0));
		r.Away(OnLand(side ? 1500.f : 1590.f, side ? -270.f : -212.f));
		CHECK(side ? r.Stands("marit", 1476.6f, -293.f) && r.Stands("tove", 1470.f, -258.f) && r.Stands("agna", 1512.f, -292.6f) && r.Stands("bo", 1496.f, -291.f) && r.Stands("sunna", 1528.f, -275.4f) : r.Stands("marit", 1602.f, -212.f) && r.Stands("bo", 1601.f, -215.f));
		CHECK(r.Speaks("marit", side ? "washing" : "Nineteen beds")); CHECK(r.Speaks("bo", side ? "breathe at home" : "no tongue")); CHECK(r.Speaks("agna", side ? "own table" : "Soup for nine")); CHECK(r.Speaks("abbess", side ? "five cups" : "stove list"));
	}
	// Whoever they took in has to reach the lamps on his own feet.
	r.Teleport(OnLand(1500.f, -236.f)); r.Run(0.5f); CHECK(r.Walk(OnLand(1594.f, -206.f), 120.f, 200.f));
}

void Cups(Shore& r)
{
	Game& g = r.g; const char* const q = "seven-cups";
	r.Fresh(OnLand(1510.f, -290.f)); g.prog.hour = 12.f;
	CHECK(r.Play(q, "dark")); CHECK(r.On(LayerOf(Region::WhiteCrown, 1)) && !r.Shown("track-1"));
	CHECK(r.Walk(OnLand(1531.f, -316.f), 60.f)); CHECK(r.Reload()); CHECK(r.Step(q)); CHECK(r.At(q) == "tracks" && (g.prog.hour >= 20.f || g.prog.hour < 5.f));
	CHECK(r.Touch("track-1", Verb::Use) && r.Told("Seven pairs of boots")); CHECK(r.Walk(OnLand(1506.f, -350.f), 90.f, 200.f)); CHECK(r.Reload() && r.Got(q) == 1); CHECK(r.Touch("track-2", Verb::Use) && r.Touch("track-3", Verb::Use) && r.Touch("track-4", Verb::Use) && r.Told("A ring, backs to the wind"));
	r.Near(OnLand(1477.f, -378.f), 1500.f); r.Run(1.f); CHECKM(r.Out("borrowed-coats") == 3, "%d stand in the ring", r.Out("borrowed-coats")); r.DieAt(q); CHECK(r.Got(q) == 4);
	CHECK(r.Play(q, "staff")); CHECK(r.Touch("chime-staff", Verb::Lift)); CHECK(r.Walk(OnLand(1529.f, -305.f), 150.f, 170.f)); CHECK(g.quests.hands == "chime-staff"); r.Near(OnLand(1529.4f, -303.4f), 150.f); CHECK(r.Press(Verb::Place)); r.Run(0.5f);
	CHECK(g.quests.Done(q) && g.prog.Owns(Weapon::LostVerse) && r.Told("my mother's knot")); CHECK(r.Reload() && !r.On(LayerOf(Region::WhiteCrown, 1)) && r.On(LayerOf(Region::WhiteCrown, 6)));
	CHECK(!r.Shown("track-1")); CHECK(r.Speaks("ebba", "heard nothing")); g.prog.hour = 12.f; r.Run(0.2f); CHECK(r.Speaks("ebba", "One cup"));
}

void Chimney(Shore& r)
{
	Game& g = r.g; const char* const q = "third-chimney";
	r.Fresh(OnLand(1510.f, -246.f)); CHECK(!r.Shown("nilo") && !r.Shown("warm-snow-1"));
	CHECK(r.Play(q, "still")); r.Near(OnLand(1545.f, -262.f), 300.f); CHECK(r.Reload()); if (r.At(q) == "still") { CHECK(r.Step(q)); }
	CHECK(r.At(q) == "dig" && r.Shown("warm-snow-1")); CHECK(r.Touch("warm-snow-2", Verb::Use) && r.Reload() && r.Got(q) == 1); r.DieAt(q); CHECK(r.Got(q) == 1);
	CHECK(r.Play(q, "down")); CHECK(r.Shown("nilo"));
	r.Near(OnLand(1547.f, -258.f), 200.f); r.Beside([&] { return g.ThingPos(static_cast<size_t>(r.world.ThingIndex("nilo"))); }, 40.f, [&] { return Dist2D(g.ThingPos(static_cast<size_t>(r.world.ThingIndex("nilo"))), OnLand(1543.f, -252.f)) < 200.f; }); r.DieAt(q);
	CHECK(r.Play(q)); CHECK(r.Speaks("halvard", "Fourteen") && !r.On(LayerOf(Region::WhiteCrown, 2)) && r.On(LayerOf(Region::WhiteCrown, 7)));
	r.Away(OnLand(1540.f, -262.f)); CHECK(r.Stands("nilo", 1546.f, -259.4f)); CHECK(r.Speaks("nilo", "burned the table")); CHECK(r.Reload() && r.Shown("nilo"));
}

void Unpaid(Shore& r)
{
	Game& g = r.g; const char* const q = "unpaid";
	for (int side = 0; side < 2; ++side)
	{
		r.sides["masons"] = side;
		r.Old("old-bridge", q, OnLand(942.f, 645.f)); g.prog.hour = 11.f; r.Run(0.2f);
		CHECK(r.Speaks("mason", "struck the list") && r.At(q) == "dark"); CHECK(r.Speaks("shade-01", "I had a name"));
		CHECK(r.Reload() && r.Step(q)); CHECK(r.At(q) == "write");
		r.Near(OnLand(944.f, 634.f), 200.f); r.Run(3.f); r.DieAt(q); CHECK(r.Play(q, "roll"));
		CHECK(r.Touch("masons-roll", Verb::Lift)); if (side) { r.DieAt(q); } CHECK(r.Reload());
		CHECK(r.Play(q)); CHECK(g.quests.Chosen("masons") == (side ? "rest" : "names") && r.Crash());
		CHECK(r.On(LayerOf(Region::HangingCourt, 4)) == (side == 0) && r.On(LayerOf(Region::HangingCourt, 5)) == (side == 1) && r.Shown("mason") == (side == 0) && r.Shown("shade-02") == (side == 0));
		if (!side) { CHECK(r.Speaks("mason", "Thirty-one")); CHECK(r.Speaks("shade-01", "The dog is on the wall")); const int i = r.world.ThingIndex("shade-01"); CHECK(g.quests.Name(r.world.things[static_cast<size_t>(i)]) == "Bertil, and his dog"); }
		// The scribe still has his own errand, with the masons gone.
		CHECK(r.Play("three-names")); CHECK(r.Speaks("scribe", side ? "nothing on it" : "Two Jorys")); CHECK(r.Speaks("smith-court", side ? "hung up their hammers" : "wall of names"));
	}
}

void Arch(Shore& r)
{
	Game& g = r.g; const char* const q = "tap-twice";
	r.Fresh(OnLand(946.f, 650.f)); CHECK(r.Walk(OnLand(1094.f, 569.f), 150.f, 200.f)); CHECK(r.Play(q, "stones"));
	// Out along the channel and back on foot. The crown is not the first.
	CHECK(r.Walk(Vec3(1060.6f, 566.f, 175.6f) * kM, 60.f, 90.f)); CHECK(r.Press(Verb::Use)); r.Run(0.2f); CHECK(r.Told("begins at its heel") && r.Got(q) == 0);
	CHECK(r.Walk(Vec3(1076.f, 566.f, 175.6f) * kM, 60.f, 100.f) && r.Press(Verb::Use)); CHECK(r.Reload() && r.Got(q) == 1); CHECK(r.Walk(Vec3(1044.f, 566.f, 175.6f) * kM, 60.f, 100.f) && r.Press(Verb::Use)); r.DieAt(q); CHECK(r.Got(q) == 2);
	CHECK(r.Play(q, "across"));
	r.Near(OnLand(1095.f, 566.f), 200.f); r.Beside([&] { return g.ThingPos(static_cast<size_t>(r.world.ThingIndex("ondrej"))); }, 60.f, [&] { return Dist2D(g.ThingPos(static_cast<size_t>(r.world.ThingIndex("ondrej"))), OnLand(1072.f, 566.f)) < 200.f; });
	CHECKM(std::fabs(g.ThingPos(static_cast<size_t>(r.world.ThingIndex("ondrej"))).z - 17560.f) < 60.f, "Ondrej walks at %.0f", g.ThingPos(static_cast<size_t>(r.world.ThingIndex("ondrej"))).z); r.DieAt(q);
	CHECK(r.Play(q, "end")); CHECK(r.Speaks("ondrej", "quite a good arch")); r.Run(0.5f);
	CHECK(g.quests.Done(q) && g.prog.Owns(Weapon::Archwalker) && r.Told("never made for leaning")); CHECK(r.Reload() && r.On(LayerOf(Region::HangingCourt, 7)));
	r.Away(OnLand(1092.f, 566.f)); CHECK(r.Stands("ondrej", 1063.f, 566.f)); CHECK(r.Speaks("ondrej", "Passed"));
}

void Bucket(Shore& r)
{
	Game& g = r.g; const char* const q = "a-bucket-full";
	for (int side = 0; side < 3; ++side)
	{
		r.Fresh(OnLand(920.f, 680.f));
		// Once before anything else at the Court, once when the masons have already gone, and once when they have stayed.
		if (side) { r.sides["masons"] = side == 1 ? 1 : 0; r.Old("old-bridge", "unpaid", OnLand(942.f, 645.f)); CHECK(r.Play("unpaid")); }
		CHECK(r.Play(q, "water")); CHECK(r.Touch("water-bucket", Verb::Lift)); r.Run(0.3f);
		if (!side) { r.DieAt(q); CHECK(r.Shown("water-bucket") && r.Touch("water-bucket", Verb::Lift)); }
		CHECK(r.Bring("bench-water")); CHECK(r.At(q) == "home");
		CHECK(r.Play(q)); CHECK(r.On(LayerOf(Region::HangingCourt, 6)) && r.Speaks("arne", "Was it enough")); r.Away(OnLand(944.f, 640.f)); CHECK(r.Stands("arne", 951.4f, 629.6f));
		CHECK(r.Speaks("arne", side == 1 ? "went without me" : "ruffled my hair")); if (side == 2) { CHECK(r.Speaks("mason", "there you are")); }
	}
}
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const std::pair<const char*, void (*)(Shore&)> parts[] = {{"heat", Heat}, {"tongs", Tongs}, {"hymn", Hymn}, {"cups", Cups}, {"chimney", Chimney}, {"unpaid", Unpaid}, {"arch", Arch}, {"bucket", Bucket}};
	for (const auto& [name, part] : parts) { if (!std::strcmp(what, "all") || !std::strcmp(what, name)) { static Shore r; part(r); } }
	return Done("homeb");
}
