#include "FarHands.h"

// The Basalt March: a quarry deep enough to lose the light, a town that hangs on its rim, and the lifts between them.
namespace ab
{
void FarBasalt(World& w)
{
	Settler s(w, Region::BasaltMarch, 3601u);
	const FarPlot& shrine = s.Find("march-shrine"), & bell = s.Find("march-bell"), & crane = s.Find("march-look1"), & seat = s.Find("march-look2");
	s.Travel("shrine-basalt", "Quarry Rim Shrine", shrine);
	s.Bell("bell-basalt", bell);
	s.Look("look-crane", crane);
	s.Look("look-column", seat);
	{
		const FarSpan& g = s.Gap("fault-bridge");
		s.PutAt(Piece::ChainBridge, (g.from + g.to) * 0.5f, DirYaw(g.to - g.from), {Dist2D(g.from, g.to) / 10160.f, 1.f, 1.f});
	}

	// Rimside. The street is the road from the desert; the houses turn their backs to the wind and their doors to the pit.
	for (int i = 0; i < 6; ++i)
	{
		const float x = -1012.f - 12.4f * static_cast<float>(i);
		s.Put(Piece::QuarryHouse, x, 4428.6f + s.rng.R(-0.4f, 0.4f) - 18.6f, 90.f + s.rng.R(-4.f, 4.f));
	}
	for (int i = 0; i < 4; ++i) { s.Put(Piece::QuarryHouse, -975.f + 13.f * static_cast<float>(i), 4407.f - 0.6f * static_cast<float>(i), 90.f + s.rng.R(-4.f, 4.f)); }
	for (int i = 0; i < 4; ++i) { const float y = 4382.f - 12.f * static_cast<float>(i); s.Put(Piece::QuarryHouse, -981.f - 0.7f * static_cast<float>(i), y, 180.f + s.rng.R(-5.f, 5.f)); }
	s.Put(Piece::Armory, -1006.f, 4378.f, 0.f); s.Put(Piece::FlatRoofHall, -951.f, 4388.f, 90.f);
	s.Put(Piece::StallBlue, -997.f, 4428.f, -90.f); s.Put(Piece::Stall, -1003.f, 4428.f, -90.f); s.Put(Piece::Stall, -1009.f, 4427.6f, -90.f);
	for (const auto& p : {Vec3(-985.f, 4411.f, 0.f), Vec3(-1020.f, 4414.6f, 0.f), Vec3(-1044.f, 4414.4f, 0.f), Vec3(-1068.f, 4414.6f, 0.f), Vec3(-960.f, 4414.6f, 0.f), Vec3(-936.f, 4416.f, 0.f), Vec3(-993.f, 4366.f, 0.f), Vec3(-994.f, 4344.f, 0.f)}) { s.Put(Piece::Torch, p.x, p.y); }

	// Cranes and stone waiting for them.
	const int derrick = s.Put(Piece::Derrick, -1010.f, 4432.6f, 90.f);
	s.Put(Piece::Derrick, -932.f, 4442.f, 74.f); s.Put(Piece::Derrick, -806.f, 4500.f, 66.f, 0.f, 0.9f);
	s.PutAt(Piece::Derrick, crane.pos + Vec3(-700.f, 900.f, World::Height(crane.pos.x - 700.f, crane.pos.y + 900.f) - crane.pos.z), 40.f, {1.25f, 1.25f, 1.25f});
	for (const auto& p : {Vec3(-1022.f, 4431.f, 10.f), Vec3(-1028.f, 4430.6f, 80.f), Vec3(-944.f, 4433.6f, 20.f), Vec3(-938.f, 4431.f, 70.f), Vec3(-822.f, 4487.f, 60.f), Vec3(-816.f, 4483.f, 10.f), Vec3(-1000.f, 4356.f, 0.f)}) { s.Put(Piece::BlockStack, p.x, p.y, p.z); }
	for (int i = 0; i < 5; ++i) { s.Put(Piece::Rail, -957.f + 10.f * static_cast<float>(i), 4437.4f - 0.9f * static_cast<float>(i), -5.f); }
	s.Put(Piece::Cart, -952.f, 4437.f, -5.f); s.Put(Piece::Cart, -927.f, 4434.6f, 175.f); s.Put(Piece::CrateStack, -977.f, 4436.f, 30.f); s.Put(Piece::Barrel, -979.f, 4434.6f); s.Put(Piece::CoveredCart, -1001.f, 4392.f, 100.f);

	// The Long Drop. A pair of cars on one rope takes a rider down the first shaft. In the second the rope has parted,
	// and the way goes from one stranded car to the next, along a line of lamps, to the cradle that still runs.
	{
		const float head = kDropHead * kM, ledge = World::Height(kDropX * kM, (kDropTop + 20.f) * kM), lip = kDropLip * kM, floor = World::Height(kDropX * kM, (kDropMid + 20.f) * kM);
		s.PutAt(Piece::LiftFrame, {kDropX * kM, kDropTop * kM + 20.f, head + 4.f}, 90.f);
		Carrier c;
		c.id = "lift-rim"; c.name = "rim lift"; c.region = Region::BasaltMarch; c.car = Piece::LiftCar; c.cars = 2; c.yaw = 90.f; c.speed = 260.f; c.half = {220.f, 200.f, 0.f};
		c.path = {{kDropX * kM + 280.f, kDropTop * kM + 290.f, head + 8.f}, {kDropX * kM + 280.f, kDropTop * kM + 290.f, ledge + 12.f}};
		c.beside = {-560.f, 0.f, 0.f}; c.rope = head + 880.f;
		w.carriers.push_back(c);

		s.PutAt(Piece::LiftFrame, {kDropX * kM, kDropMid * kM + 20.f, lip + 4.f}, 90.f);
		const float out = kDropMid * kM + 290.f, top = lip + 880.f;
		const auto Car = [&](float x, float y, float down, Layer l) { const float z = lip - down * kM; s.PutAt(Piece::LiftCar, {x, y, z}, 90.f, {1.f, 1.f, 1.f}, l); s.PutAt(Piece::LiftRope, {x, y, top}, 0.f, {1.f, 1.f, (top - z - 500.f) / 1000.f}, l); return Vec3(x, y, z); };
		const Vec3 one = Car(kDropX * kM + 280.f, out, 2.4f, LayerOf(Region::BasaltMarch, 0)), two = Car(kDropX * kM - 280.f, out + 40.f, 4.7f, Layer::Always);
		// Once the quarry is shored up the first of them runs again, from the lip to the floor. Until then it is not there: see QuestsBasalt.cpp.
		{
			Carrier g;
			g.id = "lift-goods"; g.name = "goods lift"; g.region = Region::BasaltMarch; g.car = Piece::LiftCar; g.yaw = 90.f; g.speed = 260.f; g.half = {220.f, 200.f, 0.f}; g.layer = LayerOf(Region::BasaltMarch, 4);
			g.path = {{one.x, one.y, lip + 8.f}, {one.x, one.y, floor + 12.f}}; g.rope = top;
			w.carriers.push_back(g);
		}
		// From the second car a lamp wire crosses to a scaffold of blocks, and from there it is a drop to the cradle.
		const Vec3 far(kDropX * kM - 280.f, out + 1500.f, two.z - 40.f);
		s.PutAt(Piece::LiftCar, far, 90.f); s.PutAt(Piece::LiftRope, {far.x, far.y, top}, 0.f, {1.f, 1.f, (top - far.z - 500.f) / 1000.f});
		s.PutAt(Piece::Rope, {two.x, (two.y + far.y) * 0.5f, two.z - 8.f}, 90.f, {(far.y - two.y - 430.f) / 2000.f, 1.f, 1.f});
		// The beam that holds up the far cars, across the shaft.
		for (const float y : {out + 1500.f, out + 1500.f + 560.f}) { s.PutAt(Piece::Column, {(kDropX - 7.4f) * kM, y, floor - 100.f}, 0.f, {0.5f, 0.5f, (top - floor + 160.f) / 734.f}); s.PutAt(Piece::Column, {(kDropX + 7.4f) * kM, y, floor - 100.f}, 0.f, {0.5f, 0.5f, (top - floor + 160.f) / 734.f}); for (int i = 0; i < 5; ++i) { s.PutAt(Piece::BeamPole, {(kDropX - 7.4f + 2.96f * static_cast<float>(i)) * kM, y, top + 20.f}, 0.f, {0.93f, 2.4f, 2.4f}); } }
		Carrier d;
		d.id = "lift-pit"; d.name = "pit cradle"; d.region = Region::BasaltMarch; d.car = Piece::LiftCar; d.yaw = 90.f; d.speed = 240.f; d.half = {220.f, 200.f, 0.f};
		d.path = {{far.x, far.y + 560.f, far.z - 150.f}, {far.x, far.y + 560.f, floor + 12.f}}; d.rope = top;
		w.carriers.push_back(d);
		w.routes.push_back({"long-drop", "The Long Drop", {Vec3(kDropX * kM, (kDropTop - 3.f) * kM, head), Vec3(kDropX * kM, (kDropMid - 3.f) * kM, lip), Vec3(kDropX * kM, (kDropMid + 25.f) * kM, floor)}});
		s.Put(Piece::Lamp, kDropX + 6.6f, kDropTop + 9.f); s.Put(Piece::Lamp, kDropX - 6.6f, kDropTop + 30.f); s.Put(Piece::Lamp, kDropX + 6.6f, kDropTop + 52.f); s.Put(Piece::Lamp, kDropX - 6.4f, kDropMid + 34.f);
		s.Put(Piece::BlockStack, kDropX - 5.4f, kDropTop + 40.f, 0.f); s.Put(Piece::CrateStack, kDropX + 5.8f, kDropTop + 24.f, 20.f);
	}

	// The Last Bench: columns he has set up and leaned on, one after the other.
	{
		const FarPlot& p = PlotOf(Boss::PillarBearer);
		s.Ring(p);
		for (int i = 0; i < 14; ++i)
		{
			const float a = p.yaw + 360.f / 14.f * (static_cast<float>(i) + 0.5f);
			const Vec3 d = YawDir(a), q = p.pos + d * (p.radius + (i % 2 ? 420.f : 560.f));
			const Vec3 at(q.x, q.y, World::Height(q.x, q.y));
			if (std::fabs(Wrap180(a - p.yaw)) < 22.f || at.z > p.pos.z + 320.f || at.z < p.pos.z - 500.f) { if (at.z < p.pos.z + 200.f && at.z > p.pos.z - 200.f) { s.PutAt(Piece::Torch, p.pos + d * (p.radius + 180.f)); } continue; }
			if (i % 3 == 0) { s.PutAt(Piece::BlockStack, at, a + 90.f, {1.3f, 1.3f, 1.5f}); } else { s.PutAt(Piece::BasaltColumns, at, a + 180.f, {0.75f, 0.75f, 0.8f + 0.25f * static_cast<float>(i % 4)}); }
		}
	}
	// The Quiet Floor: an ear of tall columns round a floor of fallen stone.
	{
		const FarPlot& p = PlotOf(Boss::CaveListener);
		s.Ring(p);
		for (int i = 0; i < 18; ++i)
		{
			const float a = p.yaw + 20.f * (static_cast<float>(i) + 0.5f);
			const Vec3 d = YawDir(a), q = p.pos + d * (p.radius + 430.f);
			const Vec3 at(q.x, q.y, World::Height(q.x, q.y));
			if (std::fabs(Wrap180(a - p.yaw)) < 22.f) { s.PutAt(Piece::Torch, p.pos + d * (p.radius + 200.f)); continue; }
			const float back = std::fabs(Wrap180(a - p.yaw)) / 180.f;
			s.PutAt(Piece::BasaltColumns, at - Vec3(0.f, 0.f, 40.f), a + 180.f, {0.8f, 0.8f, 0.9f + 1.5f * back});
			if (i % 3 == 1) { const Vec3 r = p.pos + d * (p.radius + 60.f); s.PutAt(Piece::Boulder, {r.x, r.y, World::Height(r.x, r.y) - 60.f}, a * 7.f, {0.3f, 0.3f, 0.34f}); }
		}
	}

	// Work on the benches and the floor, and what the fault keeps.
	const float work[][3] = {{-866.f, 4672.f, 20.f}, {-872.f, 4680.f, 70.f}, {-1000.f, 4664.f, 0.f}, {-1006.f, 4660.f, 60.f}, {-1016.f, 4758.f, 30.f}, {-850.f, 4796.f, 45.f}, {-1030.f, 4640.f, 10.f}};
	for (const auto& q : work) { if (s.Open(q[0], q[1], 3.f)) { s.Put(Piece::BlockStack, q[0], q[1], q[2]); } }
	s.Put(Piece::Derrick, -852.f, 4668.f, -60.f, 0.f, 0.8f); s.Put(Piece::Scaffold, -884.f, 4676.f, 30.f); s.Put(Piece::Cart, -880.f, 4668.f, 200.f);
	for (int i = 0; i < 6; ++i) { s.Put(Piece::Rail, -1010.f + 10.f * static_cast<float>(i), 4650.f, 0.f); }
	for (const auto& h : {Vec3(-524.f, 4738.f, 60.f), Vec3(-520.f, 4766.f, 100.f), Vec3(-1262.f, 4914.f, 200.f), Vec3(-1254.f, 4946.f, 160.f), Vec3(-1008.f, 5450.f, 30.f), Vec3(-1764.f, 4300.f, -60.f)}) { if (s.Open(h.x, h.y, 5.f) && s.Up(h.x, h.y) > 0.9f) { s.Put(Piece::QuarryHouse, h.x, h.y, h.z); s.Put(Piece::Torch, h.x + 6.f, h.y + 5.f); } }

	// Lamps on posts lead every road of the march; without them nobody would leave the house after four.
	s.AlongRoads(44.f, 4.4f, [&](float x, float y, float) { if (s.Open(x, y, 0.6f)) { if (s.rng.P(0.25f)) { s.Put(Piece::Torch, x, y); } else { s.Put(Piece::Lamp, x, y, 0.f, 0.f, 0.8f); } } });

	// Columns grow in clumps where the lava cooled slowly, broken stone everywhere, and a few cedars that found soil.
	for (int i = 0; i < 2300; ++i)
	{
		const float x = s.rng.R(-1960.f, -260.f), y = s.rng.R(4180.f, 5620.f), pick = s.rng.F(), yaw = s.rng.R(0.f, 360.f), k = s.rng.R(0.6f, 1.3f);
		const float field = Fbm(x * 0.011f, y * 0.011f, 3, 97u), h = FarHeight(x, y), level = s.Up(x, y);
		if (h < 1.5f || s.Wet(x, y)) { continue; }
		if (field > 0.57f && pick < 0.34f && level > 0.86f && s.Open(x, y, 4.4f * k)) { s.Put(Piece::BasaltColumns, x, y, yaw, -0.3f, k); w.items.back().scale.z = k * s.rng.R(0.6f, 1.5f); }
		else if (field > 0.45f && pick < 0.55f && level > 0.75f && s.Open(x, y, 1.8f)) { s.Put(pick < 0.42f ? Piece::Rock : Piece::Boulder, x, y, yaw, pick < 0.42f ? -0.15f : -0.8f, pick < 0.42f ? 1.4f * k : 0.6f * k); }
		else if (field < 0.44f && h > 50.f && pick < 0.35f && level > 0.86f && s.Open(x, y, 2.4f)) { s.Put(pick < 0.1f ? Piece::DeadTree : Piece::CedarSmall, x, y, yaw, 0.f, 0.8f * k); }
	}

	// Ten shrines.
	s.Hidden(s.On(kDropX + 3.4f, kDropTop + 6.f), "At the foot of the rim lift, behind the ropes");
	s.Hidden(s.On(derrick, 18.2f, 0.f), "On the block that hangs from the great crane, over the pit. Somebody has to walk out there");
	s.Hidden(s.On(-1020.f, 4694.f), "In the split that runs across the quarry floor");
	s.Hidden(s.On(-826.f, 4540.f), "On a bench nobody has worked in years");
	s.Hidden(s.On(-1450.f, 4536.f), "On the floor of the fault, under the chain bridge");
	s.Hidden(s.On(-566.f, 4418.f), "Behind the block that Crane Head was named for");
	s.Hidden(s.On(-1716.f, 4700.f), "On the lava shelf, in the lee of a frozen wave");
	s.Hidden(s.On(-1304.f, 5262.f), "Below the Column Seat, on the side away from the road");
	s.Hidden(s.On(-344.f, 4856.f), "Where the rim road meets the wind from the lake");
	{
		const int c = s.Put(Piece::BasaltColumns, -1120.f, 5470.f, 120.f, -0.2f, 1.f); w.items.back().scale.z = 1.25f;
		float bx = 0.f, by = 0.f, best = -1e9f;
		for (float x = -2.4f; x < 3.f; x += 0.4f) { for (float y = -3.4f; y < 3.5f; y += 0.4f) { const float z = s.On(c, x, y).z; if (z > best) { best = z; bx = x; by = y; } } }
		s.Hidden(s.On(c, bx, by), "On the highest of a stair of broken columns, by the back road");
	}

	s.Discovery("note-basalt-lift", "Rule board of the lifts", s.On(kDropX + 9.4f, kDropTop - 5.f), "One car down, one car up. Never let go of the brake while the other car is loaded. Under it, a list of names and one small drawing of a flat hat.");
	s.Discovery("note-basalt-pit", "Foreman's chalk", s.On(-1024.f, 4646.f), "Day 211. The fault moved a hand's width. Day 212. It moved back. Told the men it was the bell.");
	s.Discovery("note-basalt-fault", "A coat on the bridge post", s.On(-1470.f, 4586.f), "In the pocket: a bridge pass, stamped both ways. The return stamp is dated tomorrow.");
	s.Discovery("note-basalt-anvil", "Names cut in a column", s.On(-792.f, 5030.f), "Every quarryman cuts his name here on his last day. The newest is fresh, and the hand that cut it is still learning letters.");

	s.Trial("trial-basalt", "Trial of the Rim", -1000.f, 4400.f, "waves");
	for (const Vec3& p : {Vec3(-966.f, 4436.f, 0.f), Vec3(-1004.f, 4650.f, 0.f), Vec3(-516.f, 4744.f, 0.f), Vec3(-1248.f, 4936.f, 0.f)}) { s.Herbs(s.On(p.x, p.y)); }

	s.Fight("basalt-gate", "Watch on the climb", -1092.f, 4290.f, {Foe::Halberdier, Foe::Bulwark, Foe::Slinger}, 16.f);
	s.Fight("basalt-rim", "Stone thieves", -716.f, 4512.f, {Foe::Watchman, Foe::Bulwark, Foe::Watchman}, 15.f);
	s.Fight("basalt-bench", "Husks on the west ramp", -1150.f, 4552.f, {Foe::Husk, Foe::Husk, Foe::Halberdier}, 13.f);
	s.Fight("basalt-spirit", "A voice under the rubble", -1040.f, 4780.f, {Foe::Husk, Foe::Singer, Foe::Husk}, 15.f, true);
	s.Fight("basalt-east", "Hounds of the east rim", -500.f, 5062.f, {Foe::Hound, Foe::Hound, Foe::Slinger}, 17.f);
	s.Fight("basalt-fault", "Bridge guard", -1476.f, 4632.f, {Foe::Halberdier, Foe::Veiled, Foe::Chanter}, 15.f);
	s.Fight("basalt-shelf", "Wreckers on the shelf", -1782.f, 4690.f, {Foe::Veiled, Foe::Slinger, Foe::Hound}, 16.f);
	s.Fight("basalt-back", "Patrol on the back road", -880.f, 5250.f, {Foe::Watchman, Foe::Halberdier, Foe::Slinger}, 16.f);

	const float folk[][4] = {{-1016.f, 4416.f, -1070.f, 4416.5f}, {-985.f, 4418.f, -950.f, 4424.f}, {-1001.f, 4425.f, -1010.f, 4425.f}, {-991.2f, 4379.5f, -993.2f, 4349.5f}, {-945.5f, 4436.f, -930.5f, 4438.f}, {-1012.f, 4654.f, -980.f, 4654.f}};
	for (int i = 0; i < 6; ++i)
	{
		char id[24]; std::snprintf(id, sizeof(id), "basalt-folk-%02d", i);
		const Vec3 a = s.On(folk[i][0], folk[i][1]), b = s.On(folk[i][2], folk[i][3]);
		s.Person(id, i % 3 == 0 ? "Quarryman" : i % 3 == 1 ? "Lift hand" : "Stonecutter", a, 1 + (i + 2) % 4, "", {a, b});
	}

	// Beside the roads: broken columns, blocks that fell off a cart and were not worth the lifting, and dead lengths of rail.
	const auto Stub = [&](float x, float y, float k) { if (s.Open(x, y, 2.8f * k)) { s.PutAt(Piece::BasaltColumns, s.On(x, y, -0.3f), s.rng.R(0.f, 360.f), {k, k, k * s.rng.R(0.6f, 1.5f)}); } };
	s.Verge(64.f, 2.9f, [&](float x, float y, float yaw)
	{
		const float pick = s.rng.F();
		if (pick < 0.46f) { Stub(x, y, s.rng.R(0.34f, 0.72f)); for (int i = 0; i < 2; ++i) { Stub(x + s.rng.R(-5.f, 5.f), y + s.rng.R(-5.f, 5.f), s.rng.R(0.14f, 0.34f)); } }
		else if (pick < 0.62f) { s.Put(Piece::BlockStack, x, y, yaw + s.rng.R(-25.f, 25.f), -0.12f, s.rng.R(0.55f, 0.9f)); }
		else if (pick < 0.74f) { s.Put(Piece::DeadTree, x, y, yaw, -0.2f, s.rng.R(0.5f, 0.85f)); }
		else if (pick < 0.88f) { s.Put(Piece::CedarSmall, x, y, yaw, -0.1f, s.rng.R(0.5f, 0.85f)); }
		else if (pick < 0.94f) { s.Put(Piece::Cart, x, y, yaw + 90.f, -0.2f); }
		else { s.Put(Piece::Rock, x, y, yaw, -0.3f, s.rng.R(0.4f, 0.8f)); }
	});
}
} // namespace ab
