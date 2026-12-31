#include "FarHands.h"
#include "ab/Marks.h"

// Stillwater Reach: what its chapter needs in the world. Who says and wants what is in QuestsStillwater.cpp.
// Layers of the reach: 0 the lamps of the waiting, 1 to 3 the last three lamps of the hall, 4 the lamps of those who went home, 5 what keeps the hall warm, 6 nets with a coin in every knot.
namespace ab
{
namespace
{
constexpr Region kHere = Region::StillwaterReach;
constexpr float kLake = 28.f, kHall = 32.18f;      // the water, and the floor of the terminal, in metres

Thing& Wanted(World& w, const char* id, const char* name, const Vec3& at, float yaw, const char* look, float reach = 220.f)
{
	Thing& t = w.AddThing(ThingKind::Relic, id, name, kHere, at, yaw, look);
	t.reach = reach;
	return t;
}
Vec3 Inside(float x, float y) { return Vec3(x, y, kHall) * kM; }
} // namespace

void PlacesStillwater(World& w)
{
	Settler s(w, kHere, 4401u);
	const auto Clear = [&w](float x, float y, float metres) { w.items.erase(std::remove_if(w.items.begin(), w.items.end(), [&](const Placement& i) { return i.piece == Piece::PaperBoats && Dist2D(i.pos, Vec3(x, y, 0.f) * kM) < metres * kM; }), w.items.end()); };
	const auto Lamp = [&s](float x, float y, float size, Layer l) { s.PutAt(Piece::LampLit, s.On(x, y), 0.f, {size, size, size}, l); };

	// --- Who Paid ---
	// The caller at the rails, and those who have a token.
	s.Person("queue-caller", "Ysolde, caller of numbers", s.On(507.f, 5463.4f), 4, "Four thousand one hundred and three. Is four thousand one hundred and three here?").yaw = 90.f;
	s.Person("queue-first", "Klaas, number 3", Inside(104.6f, 5450.6f), 1, "Three. Not one, not two. I have never seen one or two.").yaw = 0.f;
	s.Person("queue-child", "Levke, number 1,908", Inside(104.4f, 5456.4f), 2, "I was seven when I got it. I fold faster now.").yaw = 20.f;
	s.Person("queue-mason", "Wout, number 2,640", Inside(104.6f, 5444.6f), 5, "I cut stone. Here there is nothing to cut. I cut my bread very straight.").yaw = 0.f;
	s.Person("queue-soup", "Mieke, soup", s.On(502.6f, 5450.4f), 3, "Eel soup. It was carp soup, but the carp got to know me.").yaw = 270.f;
	s.PutAt(Piece::Crate, s.On(508.6f, 5465.2f), 0.f, {0.8f, 1.3f, 0.9f}); s.PutAt(Piece::Bollard, s.On(510.2f, 5465.2f), 0.f, {0.6f, 0.6f, 1.6f});
	// What had been paid for went onto a barge, and the barge was never sent anywhere. It lies low enough to reach over its side from the water.
	Clear(232.f, 5432.f, 10.f);
	{
		const Vec3 barge = Vec3(232.f, 5432.f, kLake) * kM;
		s.PutAt(Piece::PaperBarge, barge, 60.f, {1.2f, 1.2f, 0.34f});
		Wanted(w, "clock-key", "the key of the terminal clock", barge + Vec3(0.f, 0.f, 11.f), 60.f, "box", 360.f);
	}
	// Steps down into the water beside the gates, for the boats that used to land here. The shore is too steep for somebody with his hands full.
	s.PutAt(Piece::Stairs, Vec3(220.9f, 5434.f, 26.2f) * kM, 180.f, {1.1f, 0.7f, 1.3f}); s.PutAt(Piece::Torch, s.On(214.6f, 5437.6f), 0.f, {0.8f, 0.8f, 0.8f});
	s.PutAt(Piece::Winch, Inside(87.2f, 5450.f), 0.f, {0.8f, 0.8f, 0.8f});
	Wanted(w, "hall-clock", "the works of the clock", Inside(88.4f, 5450.f), 0.f, "table", 260.f);
	// In front of the hall: the closing bell on one side of the doors, and on the other the wheel that turns the numbers.
	s.PutAt(Piece::BellFrame, s.On(110.f, 5439.f), 0.f, {0.5f, 0.42f, 0.5f}); Wanted(w, "closing-bell", "the closing bell", s.On(111.4f, 5439.f), 0.f, "table", 300.f);
	s.PutAt(Piece::Winch, s.On(110.f, 5461.f), 0.f); s.PutAt(Piece::NameWall, s.On(108.4f, 5461.f), 0.f, {0.7f, 0.5f, 0.6f}); Wanted(w, "number-wheel", "the wheel of numbers", s.On(111.4f, 5461.f), 0.f, "table", 300.f);
	// Lamps: a row of them from the gates to the doors, some at the rails, and three in the hall that are seen to one by one.
	for (int i = 0; i < 6; ++i) { const float x = 178.f - 11.6f * static_cast<float>(i); Lamp(x, 5440.f, 0.6f, LayerOf(kHere, 0)); Lamp(x, 5462.f, 0.6f, LayerOf(kHere, 0)); }
	for (const Vec2& p : {Vec2{499.f, 5468.f}, Vec2{499.f, 5480.f}, Vec2{513.4f, 5482.6f}, Vec2{505.4f, 5461.f}}) { Lamp(p.x, p.y, 0.5f, LayerOf(kHere, 0)); }
	struct Light { const char* id; const char* name; float x, y; };
	int k = 1;
	for (const Light& l : {Light{"hall-lamp-1", "The lamp by the ticket windows", 98.f, 5433.6f}, Light{"hall-lamp-2", "The lamp by the far benches", 98.f, 5466.6f}, Light{"hall-lamp-3", "The lamp by the doors", 101.8f, 5450.f}})
	{
		s.PutAt(Piece::Bollard, Inside(l.x, l.y), 0.f, {1.f, 1.f, 1.3f});
		s.PutAt(Piece::LampLit, Inside(l.x, l.y) + Vec3(0.f, 0.f, 96.f), 0.f, {0.42f, 0.42f, 0.42f}, LayerOf(kHere, k++));
		Wanted(w, l.id, l.name, Inside(l.x, l.y) + Vec3(70.f, 0.f, 0.f), 0.f, "table", 260.f);
	}
	// Told: skiffs with a lamp in each, on the way to every shore, and a light in front of the doors of Callers' Row.
	for (const Vec3& p : {Vec3{250.f, 5400.f, -20.f}, Vec3{300.f, 5372.f, -30.f}, Vec3{352.f, 5350.f, -34.f}, Vec3{60.f, 5380.f, 200.f}, Vec3{10.f, 5420.f, 190.f}, Vec3{-52.f, 5452.f, 176.f}, Vec3{230.f, 5540.f, 40.f}, Vec3{290.f, 5580.f, 34.f}})
	{
		Clear(p.x, p.y, 6.f);
		const Vec3 at = Vec3(p.x, p.y, kLake) * kM;
		s.PutAt(Piece::Skiff, at, p.z, {1.f, 1.f, 1.f}, LayerOf(kHere, 4)); s.PutAt(Piece::LampLit, at + YawDir(p.z) * 170.f + Vec3(0.f, 0.f, 34.f), 0.f, {0.36f, 0.36f, 0.36f}, LayerOf(kHere, 4));
	}
	for (const Vec2& p : {Vec2{440.6f, 5172.f}, Vec2{455.4f, 5206.f}, Vec2{477.f, 5256.f}, Vec2{491.f, 5296.f}, Vec2{515.f, 5364.f}, Vec2{523.4f, 5400.f}, Vec2{524.2f, 5430.f}}) { Lamp(p.x, p.y, 0.62f, LayerOf(kHere, 4)); }
	// Kept: braziers and a soup stall before the doors, and benches that somebody has carried out into the warm.
	s.PutAt(Piece::BrazierLit, s.On(120.f, 5444.f), 0.f, {1.f, 1.f, 1.f}, LayerOf(kHere, 5)); s.PutAt(Piece::BrazierLit, s.On(120.f, 5456.f), 0.f, {1.f, 1.f, 1.f}, LayerOf(kHere, 5)); s.PutAt(Piece::BrazierLit, Inside(86.4f, 5444.f), 0.f, {0.8f, 0.8f, 0.8f}, LayerOf(kHere, 5));
	s.PutAt(Piece::Stall, s.On(121.f, 5434.f), 0.f, {1.f, 1.f, 1.f}, LayerOf(kHere, 5)); s.PutAt(Piece::Tent, s.On(122.f, 5472.f), 180.f, {0.8f, 0.8f, 0.8f}, LayerOf(kHere, 5)); s.PutAt(Piece::Sacks, s.On(118.4f, 5431.f), 30.f, {1.f, 1.f, 1.f}, LayerOf(kHere, 5));

	// --- The Coin That Comes Back ---
	s.Person("strand-mender", "Griet, net mender", s.On(-167.f, 5477.f), 3, "Every knot twice. The lake undoes one of them.").yaw = 0.f;
	s.PutAt(Piece::NetRack, s.On(-171.6f, 5480.f), 90.f); s.PutAt(Piece::NetRack, s.On(-171.6f, 5471.f), 90.f);
	s.PutAt(Piece::WindChimes, s.On(-164.f, 5470.6f), 0.f, {0.6f, 0.6f, 0.6f}, LayerOf(kHere, 6)); s.PutAt(Piece::LampLit, s.On(-164.f, 5483.6f), 0.f, {0.5f, 0.5f, 0.5f}, LayerOf(kHere, 6));
	Wanted(w, "wet-coin", "a wet coin", s.On(-165.f, 5479.6f), 0.f, "coin");
	Clear(-108.f, 5480.f, 6.f); s.PutAt(Piece::LakeLamp, Vec3(-108.f, 5480.f, kLake) * kM, 0.f);
	Wanted(w, "deep-place", "the deep place under the lamp", Vec3(-108.42f, 5480.f, kLake + 0.26f) * kM, 0.f, "table", 420.f);
	Wanted(w, "wet-1", "Wet footprints on dry boards", s.On(-149.f, 5486.f), 200.f, "tracks"); Wanted(w, "wet-2", "The same feet, going uphill", s.On(-168.f, 5500.f), 230.f, "tracks"); Wanted(w, "wet-3", "A puddle behind the last house", s.On(-192.f, 5520.f), 220.f, "tracks"); Wanted(w, "wet-4", "Feet, and now they are in a hurry", s.On(-224.f, 5545.f), 230.f, "tracks");
	s.Fight("fare-returners", "Those who put the fares back", -252.f, 5562.f, {Foe::Watchman, Foe::Veiled, Foe::Slinger}, 13.f);
	s.PutAt(Piece::CrateStack, s.On(-258.f, 5566.f), 20.f); s.PutAt(Piece::Lamp, s.On(-255.f, 5569.f), 0.f, {0.6f, 0.6f, 0.6f});
	Wanted(w, "fare-bag", "a bag of returned fares", s.On(-255.4f, 5564.f), 0.f, "sack");

	// --- Number 212 ---
	s.Person("queue-213", "Fenna, number 4,113", s.On(509.4f, 5472.f), 4, "I keep my place. It is the only thing I own that nobody has asked to borrow.").yaw = 180.f;
	s.PutAt(Piece::Pots, s.On(509.4f, 5474.6f), 40.f, {0.24f, 0.24f, 0.3f});
	s.Person("wife-212", "Agnes, at the lit window", s.On(523.6f, 5403.4f), 0, "He is asleep. If you must talk, talk like a cat walks.").yaw = 270.f;
	Wanted(w, "soup-bowl", "a covered bowl of soup", s.On(523.2f, 5401.6f), 0.f, "bowl");

	// Two rafts that somebody pulled up out of the wet and forgot. Water floats them, and an oar blade turns them.
	{ Fieldwork p(w, -149.f, 5445.f, 0.f, 5.f); WorkMark& m = p.Add(MarkKind::Raft, "raft-strand", "Stranded raft", "", 0.f, 0.f); m.goal = Vec3(-96.f, 5445.f, kLake) * kM; Clear(-120.f, 5445.f, 30.f); }
	{ Fieldwork p(w, 488.6f, 5422.f, 180.f, 5.f); WorkMark& m = p.Add(MarkKind::Raft, "raft-callers", "Stranded raft", "", 0.f, 0.f); m.goal = Vec3(438.f, 5422.f, kLake) * kM; Clear(462.f, 5422.f, 28.f); }

	// --- What has to be found here: see the end of QuestsStillwater.cpp ---
	s.Fight("full-sum", "Rutger Full-Sum", 640.f, 5559.f, {Foe::Bulwark, Foe::Watchman, Foe::Slinger}, 11.f);
	s.PutAt(Piece::CoveredCart, s.On(647.f, 5553.f), 40.f); s.PutAt(Piece::CrateStack, s.On(645.f, 5564.f), 10.f);
	s.Person("strand-boatwright", "Ansgar, boatwright", s.On(-186.f, 5494.f), 1, "It floats. I would not promise you more than that about anything.").yaw = 0.f;
	s.PutAt(Piece::Skiff, s.On(-191.f, 5492.f, 40.f), 80.f, {0.8f, 0.8f, 0.8f}); s.PutAt(Piece::Crate, s.On(-184.6f, 5496.4f), 10.f, {0.8f, 1.6f, 0.8f}); s.PutAt(Piece::BrazierLit, s.On(-189.f, 5498.4f), 0.f, {0.7f, 0.7f, 0.7f});
	s.Fight("pitch-boilers", "The pitch boilers", -330.f, 5492.f, {Foe::Watchman, Foe::Slinger, Foe::Hound}, 11.f);
	s.PutAt(Piece::BrazierLit, s.On(-332.f, 5496.f), 0.f); s.PutAt(Piece::Pots, s.On(-334.f, 5489.f), 0.f, {0.5f, 0.5f, 0.5f});
	s.PutAt(Piece::WindChimes, s.On(-301.f, 5454.4f), 0.f); s.PutAt(Piece::Torch, s.On(-297.f, 5454.f), 0.f);
	// A row of poles along the shore, each with a coin on it, for somebody who watches and says nothing.
	s.Person("bell-watch", "Zilla, watches the bell", s.On(-168.4f, 5494.f), 0, "I saw it. I always see it. Nobody ever asks.").yaw = 0.f;
	for (const Vec2& p : {Vec2{-140.f, 5484.f}, Vec2{-137.f, 5488.f}, Vec2{-139.f, 5493.f}, Vec2{-141.f, 5498.f}, Vec2{-142.f, 5479.f}}) { s.PutAt(Piece::Crate, s.On(p.x, p.y), 0.f, {0.14f, 0.14f, 5.6f}); }
}
} // namespace ab
