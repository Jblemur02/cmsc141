#include "FarHands.h"
#include "ab/Marks.h"

// The Basalt March: what its chapter needs in the world. Who says and wants what is in QuestsBasalt.cpp.
// Layers of the march: 0 the stranded car (FarBasalt.cpp), 4 the mended goods lift, 5 the caravan's gallery holds, 6 the quarrymen's tunnel holds, 7 the name that came back.
namespace ab
{
namespace
{
constexpr Region kHere = Region::BasaltMarch;

Thing& Wanted(World& w, const char* id, const char* name, const Vec3& at, float yaw, const char* look, float reach = 220.f)
{
	Thing& t = w.AddThing(ThingKind::Relic, id, name, kHere, at, yaw, look);
	t.reach = reach;
	return t;
}
/** One end of a tunnel: a timber frame in the rock with planks behind it, lamps when it holds and rubble when it does not. */
void Mouth(Settler& s, const char* id, const char* name, const char* to, const Vec3& at, float yaw, Layer holds, Layer falls)
{
	const Vec3 d = YawDir(yaw), r = YawRight(yaw);
	s.PutAt(Piece::GateFrame, at, yaw);
	s.PutAt(Piece::Crate, at - d * 46.f, yaw, {0.3f, 4.f, 4.1f});
	for (const float k : {-1.f, 1.f}) { s.PutAt(Piece::LampLit, at + r * (k * 320.f) + d * 110.f, 0.f, {0.55f, 0.55f, 0.55f}, holds); }
	s.PutAt(Piece::Boulder, at + d * 70.f - r * 60.f, yaw, {0.42f, 0.5f, 0.6f}, falls); s.PutAt(Piece::Rock, at + d * 210.f + r * 130.f, yaw + 40.f, {1.3f, 1.3f, 1.1f}, falls); s.PutAt(Piece::Rock, at + d * 60.f + r * 190.f, yaw + 130.f, {1.4f, 1.4f, 1.7f}, falls);
	s.w.AddThing(ThingKind::Berth, id, name, kHere, at + d * 90.f, yaw, to).reach = 300.f;
}
} // namespace

void PlacesBasalt(World& w)
{
	Settler s(w, kHere, 4301u);

	// --- Two Hands' Width ---
	s.Person("basalt-foreman", "Halvard, foreman", s.On(-972.5f, 4438.f), 5, "Two hands wide, this morning. Mine are not small hands.").yaw = 270.f;
	// Three ledges beside the second shaft, one above the other, and a scaffold on each that wants its screw turned.
	struct Ledge { const char* id; const char* name; float y; };
	for (const Ledge& l : {Ledge{"prop-low", "The low prop", 4562.f}, Ledge{"prop-mid", "The middle prop", 4544.f}, Ledge{"prop-high", "The high prop", 4524.6f}})
	{
		s.PutAt(Piece::Scaffold, s.On(-985.f, l.y - 2.6f), 90.f, {0.8f, 0.8f, 0.8f});
		Wanted(w, l.id, l.name, s.On(-985.f, l.y), 90.f, "wheel", 260.f);
		s.PutAt(Piece::LampLit, s.On(-988.6f, l.y), 0.f, {0.45f, 0.45f, 0.45f}, LayerOf(kHere, 4));
	}
	// Whoever stands on the floor climbs up to them: rough stone set against each step of the wall.
	struct Buttress { float y, top, deep, high; };
	for (const Buttress& b : {Buttress{4574.f, 37.95f, 1.5f, 21.f}, Buttress{4557.2f, 47.25f, 1.6f, 26.f}, Buttress{4537.f, 57.4f, 3.f, 26.f}}) { s.PutAt(Piece::Slab, Vec3(-992.f, b.y, b.top) * kM, 0.f, {0.9f, b.deep, b.high}); }
	s.PutAt(Piece::Fence, s.On(-984.f, 4427.f), 90.f, {1.f, 0.6f, 1.f});
	Wanted(w, "lift-coil", "the new lift rope", s.On(-984.f, 4428.4f), 0.f, "coil");
	s.PutAt(Piece::Winch, s.On(-973.4f, 4515.4f), 0.f, {1.1f, 1.1f, 1.1f});
	Wanted(w, "lift-winch", "the winch at the second shaft", s.On(-972.f, 4515.f), 0.f, "table", 260.f);
	s.Person("rope-hand", "Jonna, rope splicer", s.On(-971.4f, 4511.6f), 4, "I talk to the rope. It is the only one down here that answers for itself.").yaw = 90.f;
	Wanted(w, "last-timber", "the last timber", s.On(-1016.f, 4622.f), 0.f, "timber");
	Mouth(s, "gallery-pit", "The caravan's gallery, up to Rimside", "gallery-rim", {-1000.f * kM, 4613.4f * kM, World::Height(-1000.f * kM, 4616.f * kM)}, 90.f, LayerOf(kHere, 5), LayerOf(kHere, 6));
	Mouth(s, "gallery-rim", "The caravan's gallery, down to the pit", "gallery-pit", s.On(-1040.f, 4430.f), 270.f, LayerOf(kHere, 5), LayerOf(kHere, 6));
	Mouth(s, "tunnel-pit", "The quarrymen's tunnel, under the fault", "tunnel-east", {-1033.f * kM, 4613.4f * kM, World::Height(-1033.f * kM, 4616.f * kM)}, 90.f, LayerOf(kHere, 6), LayerOf(kHere, 5));
	Mouth(s, "tunnel-east", "The quarrymen's tunnel, back to the pit", "tunnel-pit", {-990.f * kM, 4829.6f * kM, World::Height(-990.f * kM, 4832.f * kM)}, 90.f, LayerOf(kHere, 6), LayerOf(kHere, 5));
	s.Person("caravan-lead", "Ottilie, caravan leader", s.On(-1004.4f, 4618.f), 3, "Eleven mules, sixty bales. I still count the mules every evening.").yaw = 90.f;
	s.Person("pay-clerk", "Eskil, the crew's paymaster", s.On(-1037.4f, 4618.f), 0, "Forty envelopes. I wrote the names myself, so I know who can spell his own.").yaw = 90.f;
	// The caravan's stall, and what is left of its load.
	s.PutAt(Piece::StallBlue, s.On(-1031.6f, 4427.4f), -90.f, {1.f, 1.f, 1.f}, LayerOf(kHere, 5)); s.PutAt(Piece::CoveredCart, s.On(-1048.f, 4425.6f), 10.f, {1.f, 1.f, 1.f}, LayerOf(kHere, 5));
	s.PutAt(Piece::Sacks, s.On(-1034.6f, 4425.4f), 30.f, {1.f, 1.f, 1.f}, LayerOf(kHere, 5)); s.PutAt(Piece::CrateStack, s.On(-1005.6f, 4616.f), 20.f, {1.f, 1.f, 1.f}, LayerOf(kHere, 0));
	// Pay day: every door of the street has a lamp, and somebody has lit the brazier in the road.
	for (const float x : {-1012.f, -1024.6f, -1037.f, -1049.4f, -1062.f, -1074.f}) { s.PutAt(Piece::LampLit, s.On(x, 4414.8f), 0.f, {0.62f, 0.62f, 0.62f}, LayerOf(kHere, 6)); }
	s.PutAt(Piece::BrazierLit, s.On(-1028.4f, 4420.6f), 0.f, {1.f, 1.f, 1.f}, LayerOf(kHere, 6)); s.PutAt(Piece::Crate, s.On(-1036.f, 4616.8f), 14.f, {0.8f, 0.8f, 0.7f}, LayerOf(kHere, 0));
	// Where the mended lift comes down there is a stone that hangs in a frame.
	{
		Fieldwork p(w, -1004.f, 4587.6f, 0.f, 4.f);
		p.Source(Element::Stone, "source-stone", "The hanging stone of the quarry lift");
	}

	// --- The Last Shift ---
	s.Person("old-liftmaster", "Corneel, no hat", s.On(-950.6f, 4442.6f), 1, "Mind your head. No, that is only what I say.").yaw = 200.f;
	{
		// The great crane beside the stalls. Its hook hangs over the first bench, and so does the hat.
		int crane = -1;
		for (size_t i = 0; i < w.items.size(); ++i) { if (w.items[i].piece == Piece::Derrick && Dist2D(w.items[i].pos, Vec3(-1010.f, 4432.6f, 0.f) * kM) < 50.f) { crane = static_cast<int>(i); } }
		if (crane >= 0) { Wanted(w, "flat-hat", "a flat hat", s.On(crane, 15.4f, 0.f, 2.f), 40.f, "hat"); }
	}
	struct Bell { const char* id; const char* name; float x, y, yaw; };
	for (const Bell& b : {Bell{"shift-rim", "The shift bell of the rim", -959.2f, 4442.4f, 90.f}, Bell{"shift-ledge", "The shift bell of the ledge", -962.4f, 4511.f, 90.f}, Bell{"shift-floor", "The shift bell of the floor", -961.6f, 4583.f, 90.f}})
	{
		s.PutAt(Piece::BellFrame, s.On(b.x, b.y), b.yaw, {0.42f, 0.36f, 0.42f});
		Wanted(w, b.id, b.name, s.On(b.x, b.y) + YawDir(b.yaw + 180.f) * 80.f, b.yaw, "table", 260.f);
	}

	// --- The Newest Name ---
	s.PutAt(Piece::BlockStack, s.On(-764.f, 5046.f), 20.f, {0.7f, 0.7f, 0.6f}); s.PutAt(Piece::Crate, s.On(-768.6f, 5051.4f), 60.f, {1.f, 1.5f, 0.75f}); s.PutAt(Piece::Torch, s.On(-762.f, 5051.f), 0.f);
	s.Person("letter-cutter", "Berta, letter cutter", s.On(-770.4f, 5050.f), 1, "I cut whatever they bring me. Mostly they bring me names.").yaw = 270.f;
	s.Person("name-girl", "Ilka", s.On(-556.f, 5131.f), 2, "I am not lost. I know exactly where I am, I just have not been here before.").yaw = 0.f;
	Wanted(w, "chalk-1", "Chalk on a road stone", s.On(-735.f, 5073.f), 0.f, "sign"); Wanted(w, "chalk-2", "Chalk on a road stone", s.On(-690.f, 5096.f), 60.f, "sign"); Wanted(w, "chalk-3", "Chalk on a broken block", s.On(-640.f, 5107.f), 120.f, "sign");
	s.Fight("letter-hounds", "Hounds round a boulder", -585.f, 5124.f, {Foe::Hound, Foe::Hound, Foe::Hound}, 12.f);
	Wanted(w, "blank-line", "The line below her name", s.On(-792.f, 5030.f), 0.f, "table", 300.f);
	s.PutAt(Piece::LampLit, s.On(-789.f, 5031.6f), 0.f, {0.4f, 0.4f, 0.4f}, LayerOf(kHere, 7));

	// --- What has to be found here: see the end of QuestsBasalt.cpp ---
	s.Fight("glass-cutter", "Brun the Glazier", -1264.f, 4470.f, {Foe::Veiled, Foe::Slinger, Foe::Watchman}, 11.f);
	s.PutAt(Piece::CrateStack, s.On(-1270.f, 4476.f), 30.f); s.PutAt(Piece::Tent, s.On(-1274.f, 4466.f), 0.f, {0.6f, 0.6f, 0.6f});
	s.Person("rim-smith", "Imke, smith of the rim", s.On(-1050.f, 4400.f), 3, "I shoe mules, winches and quarrymen.").yaw = 200.f;
	s.PutAt(Piece::Furnace, s.On(-1052.6f, 4402.f), 20.f, {0.4f, 0.4f, 0.4f}); s.PutAt(Piece::BrazierLit, s.On(-1053.f, 4398.f), 0.f, {0.7f, 0.7f, 0.7f}); s.PutAt(Piece::Armory, s.On(-1048.4f, 4395.4f), 90.f, {0.7f, 0.7f, 0.7f});
	s.Fight("strap-thieves", "The harness thieves", -800.f, 4470.f, {Foe::Watchman, Foe::Slinger, Foe::Hound}, 11.f);
	s.PutAt(Piece::CoveredCart, s.On(-796.f, 4468.f), 60.f); s.PutAt(Piece::BrazierLit, s.On(-788.f, 4469.f), 0.f, {0.7f, 0.7f, 0.7f});
	s.PutAt(Piece::Rock, s.On(-604.4f, 4919.4f), 10.f, {1.5f, 1.5f, 1.6f}); s.PutAt(Piece::Rock, s.On(-605.f, 4924.6f), 80.f, {1.2f, 1.2f, 1.f});
	// Where ropes are tested: two scaffolds with a coin on a line in front of each, and four on posts.
	s.Person("rope-tester", "Dirk, tests ropes", s.On(-923.f, 4392.6f), 5, "It holds or it does not. I write down which.").yaw = 20.f;
	for (const Vec2& p : {Vec2{-896.f, 4396.f}, Vec2{-900.f, 4409.f}}) { s.PutAt(Piece::Scaffold, s.On(p.x, p.y), 0.f, {0.9f, 0.9f, 0.9f}); }
	for (const Vec2& p : {Vec2{-901.f, 4383.f}, Vec2{-893.f, 4388.f}, Vec2{-895.f, 4403.f}, Vec2{-904.f, 4417.f}}) { s.PutAt(Piece::Crate, s.On(p.x, p.y), 0.f, {0.14f, 0.14f, 2.4f}); }
	s.Person("column-counter", "Pock, counts columns", s.On(-602.6f, 4560.f), 2, "Two hundred and eleven. Or I have counted that one twice.").yaw = 90.f;
}
} // namespace ab
