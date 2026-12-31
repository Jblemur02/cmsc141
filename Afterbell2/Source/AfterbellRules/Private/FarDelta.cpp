#include "FarHands.h"

// The Reed Delta: a village on stilts along the levee road, a night market on the water below it, and a line of lanterns that floats from there to the sluice.
namespace ab
{
void FarDelta(World& w)
{
	Settler s(w, Region::ReedDelta, 3401u);
	const FarPlot& shrine = s.Find("delta-shrine"), & bell = s.Find("delta-bell"), & rock = s.Find("delta-look1"), & head = s.Find("delta-look2");
	s.Travel("shrine-delta", "Reed Shrine", shrine);
	s.Bell("bell-delta", bell);
	s.Look("look-heron", rock);
	s.Look("look-sluice", head);

	// Bridges. Plank walks over the small arms, stone over the gorge and the main stream.
	s.Planks(s.Gap("heron-bridge"), 2.f);
	s.Planks(s.Gap("market-bridge"), 2.f);
	s.Planks(s.Gap("dyers-bridge"), 2.f);
	for (const char* id : {"sluice-bridge", "lock-bridge"})
	{
		const FarSpan& g = s.Gap(id);
		const Vec3 mid = (g.from + g.to) * 0.5f;
		s.PutAt(Piece::BridgeSpan, {mid.x, mid.y, std::max(g.from.z, g.to.z) + 4.f}, DirYaw(g.to - g.from), {(Dist2D(g.from, g.to) + 420.f) / 4000.f, 1.f, 1.f});
	}

	// The village. Every house faces the levee road and turns its back to the water.
	const float north[] = {2905.f, 2921.f, 2937.f, 2952.f, 2967.f, 2982.f, 2997.f, 3012.f};
	for (const float y : north) { if (std::fabs(y - 2952.f) < 1.f) { continue; } s.Put(Piece::StiltHouse, 260.5f + s.rng.R(-0.6f, 0.8f), y, 180.f + s.rng.R(-5.f, 5.f)); }
	const float south[] = {2927.f, 2943.f, 2958.f, 2974.f, 2989.f};
	for (const float y : south) { s.Put(Piece::StiltHouse, 236.f + s.rng.R(-0.8f, 0.4f), y, s.rng.R(-5.f, 5.f)); }
	const int hall = s.Put(Piece::ReedHall, 224.f, 2911.f, 0.f);
	s.Street(245.f, 2888.f, 205.f, 2888.f, 2);
	s.Street(224.f, 2886.f, 224.f, 2898.f, 2);
	for (int i = 0; i < 5; ++i)
	{
		const float x = 211.f + 7.2f * static_cast<float>(i);
		s.Put(i % 2 ? Piece::StallBlue : Piece::Stall, x, 2882.6f, -90.f + 180.f);
		if (i != 2) { s.Put(i % 2 ? Piece::Stall : Piece::StallBlue, x, 2893.4f, -90.f); }
		s.Put(Piece::LanternPost, x + 3.5f, i % 2 ? 2884.2f : 2891.8f, i % 2 ? 90.f : -90.f);
	}
	// The houses across the market water.
	for (int i = 0; i < 5; ++i) { s.Put(Piece::StiltHouse, 166.5f - 0.6f * static_cast<float>(i % 2), 2806.f + 16.f * static_cast<float>(i), s.rng.R(-7.f, 7.f)); }
	s.Street(172.8f, 2800.f, 172.8f, 2876.f, 1);
	s.Street(160.f, 2764.f, 168.f, 2797.f, 1);

	// The quay and the shops that tie up at it. The water is at zero here.
	s.Street(200.4f, 2842.f, 200.4f, 2898.f, 1, 0.85f); s.Street(197.5f, 2842.f, 197.5f, 2898.f, 1, 0.85f);
	for (int i = 0; i < 4; ++i) { s.Float(Piece::MarketBarge, 194.f, 2850.f + 14.f * static_cast<float>(i), i % 2 ? 90.f : -90.f); }
	for (int i = 0; i < 3; ++i) { s.Float(Piece::MarketBarge, 181.4f, 2850.f + 15.f * static_cast<float>(i), 90.f); }
	for (const float y : {2843.f, 2857.f, 2871.f, 2885.f, 2897.f}) { s.PutAt(Piece::LanternPost, Vec3(198.9f, y, 0.95f) * kM, 180.f); }
	for (const float y : {2846.f, 2866.f, 2888.f}) { s.PutAt(Piece::Rope, Vec3(190.f, y, 5.4f) * kM, 0.f, {1.15f, 1.f, 1.f}); s.PutAt(Piece::BeamPole, Vec3(201.5f, y, 5.4f) * kM, 180.f, {0.3f, 1.f, 1.f}); s.PutAt(Piece::Column, Vec3(201.6f, y, 0.4f) * kM, 0.f, {0.16f, 0.16f, 0.69f}); s.PutAt(Piece::Column, Vec3(178.6f, y, -0.4f) * kM, 0.f, {0.16f, 0.16f, 0.79f}); }
	const float boats[][3] = {{204.f, 2806.f, 20.f}, {189.6f, 2918.f, 110.f}, {197.f, 2828.f, 60.f}, {283.f, 2936.f, 30.f}, {287.f, 2910.f, 120.f}, {190.f, 2771.f, 75.f}, {374.f, 2786.f, 35.f}, {278.f, 3042.f, 60.f}, {-96.f, 2722.f, 150.f}, {206.f, 3005.f, 70.f}, {330.f, 2895.f, 100.f}, {276.f, 3136.f, 90.f}, {322.f, 2862.f, 60.f}};
	for (const auto& b : boats) { if (World::WaterAt(b[0] * kM, b[1] * kM) - World::Height(b[0] * kM, b[1] * kM) > 45.f) { s.Float(Piece::Skiff, b[0], b[1], b[2]); } }

	// The mill at the head of the village. Its wheel stands in the northern arm.
	const int mill = s.Put(Piece::WaterMill, 311.f, 2858.f, -90.f, 0.35f);
	s.Street(293.f, 2866.f, 305.f, 2861.f, 1);
	for (int i = 0; i < 4; ++i) { s.Put(Piece::Pots, 303.f + 1.3f * static_cast<float>(i % 2), 2864.f + 1.5f * static_cast<float>(i), 40.f * static_cast<float>(i), 0.f, 1.2f); }
	s.Put(Piece::CoveredCart, 297.f, 2862.6f, 12.f);

	// Work: nets, traps and carts between the houses.
	const float nets[][3] = {{256.6f, 2944.6f, 90.f}, {229.f, 2966.f, 10.f}, {228.f, 2951.f, -8.f}, {174.f, 2790.f, 80.f}, {161.f, 2839.f, 0.f}, {277.f, 2806.f, 60.f}, {345.f, 2742.f, 20.f}, {409.f, 2750.f, 100.f}, {30.f, 2622.f, 40.f}, {-92.f, 2694.f, 120.f}};
	for (const auto& n : nets) { s.Put(Piece::NetRack, n[0], n[1], n[2]); }
	s.Put(Piece::Cart, 252.f, 2872.f, 70.f); s.Put(Piece::Cart, 243.f, 2935.f, 95.f); s.Put(Piece::Cart, 335.f, 3121.f, 40.f); s.Put(Piece::CrateStack, 206.f, 2880.6f, 20.f); s.Put(Piece::CrateStack, 206.f, 2896.f, 70.f); s.Put(Piece::Barrel, 204.8f, 2882.f); s.Put(Piece::Barrel, 204.6f, 2895.f, 0.f, 0.f, 0.9f);

	// The sluice, where the river leaves the hills. Two gates share the middle pier, and the lock bridge crosses above them.
	const int gate = s.Float(Piece::SluiceGate, 278.2f, 3190.f, 90.f);
	s.Float(Piece::SluiceGate, 265.8f, 3190.f, 90.f);
	{
		// The keepers' gangway, level from the hill to the wheel walk, on a trestle.
		const Vec3 a = s.On(gate, 0.f, -6.4f) + Vec3(0.f, 150.f, 0.f), b(291.f * kM, 3207.f * kM, a.z), d = Norm(b - a);
		for (const float t : {0.25f, 0.75f}) { s.PutAt(Piece::Boardwalk, Mix(a, b, t) + Vec3(0.f, 0.f, t > 0.5f ? 1.2f : 0.f), DirYaw(d), {Len(b - a) / 1580.f, 0.7f, 0.35f}); }
		s.PutAt(Piece::Scaffold, Mix(a, b, 0.5f) - Vec3(0.f, 0.f, 580.f), DirYaw(d) - 90.f);
		s.Put(Piece::LanternPost, 292.8f, 3205.6f);
	}
	// The towpath under the western bank, one step above the water, which stands higher here than in the village.
	for (const float y : {3178.f, 3203.f}) { s.PutAt(Piece::Boardwalk, Vec3(259.6f * kM, y * kM, World::WaterAt(268.f * kM, y * kM) + 42.f), 90.f); }
	for (const float y : {3174.5f, 3181.5f, 3200.f, 3206.f}) { s.PutAt(Piece::LanternPost, Vec3(258.4f * kM, y * kM, World::WaterAt(268.f * kM, y * kM) + 52.f), 0.f); }
	for (const float y : {3140.f, 3155.f, 3170.f}) { s.PutAt(Piece::BellAnchor, Vec3(271.f, y, 9.f) * kM); w.anchors.push_back(Vec3(271.f, y, 9.f) * kM); }

	// The landing where the rafts pass close enough to step on.
	s.PutAt(Piece::Boardwalk, Vec3(194.2f, 2899.8f, 0.94f) * kM, 0.f);
	for (const float side : {-1.9f, 1.9f}) { s.PutAt(Piece::LanternPost, Vec3(191.6f, 2899.8f + side, 0.94f) * kM, side < 0.f ? 90.f : -90.f); }

	// The lanterns. A rope under the water hauls them up from the market, past three fish weirs whose top beam a rider has to jump, and round behind the sluice.
	{
		// The middle of the channel, and how far from it the two lanes run.
		struct Mid { float x, y, off; };
		constexpr Mid mid[] = {{188.f, 2836.f, 2.1f}, {188.f, 2866.f, 2.1f}, {187.3f, 2890.f, 2.3f}, {185.5f, 2900.f, 3.f}, {181.5f, 2911.f, 3.1f}, {176.f, 2922.f, 3.1f}, {170.f, 2933.f, 3.1f}, {168.f, 2941.f, 3.1f}, {169.5f, 2948.f, 3.1f}, {174.f, 2956.f, 3.1f}, {181.f, 2970.f, 3.1f}, {185.5f, 2982.f, 3.1f}, {194.f, 3006.f, 3.1f}, {204.5f, 3030.f, 3.1f}, {211.f, 3042.f, 3.1f}, {219.f, 3054.f, 3.1f},
			{228.f, 3064.f, 3.1f}, {235.f, 3073.f, 3.1f}, {240.5f, 3084.f, 3.1f}, {245.5f, 3096.f, 3.1f}, {251.5f, 3108.f, 3.1f}, {257.5f, 3120.f, 3.1f}, {262.f, 3132.f, 3.1f}, {264.5f, 3144.f, 3.1f}, {267.5f, 3156.f, 3.1f}, {269.5f, 3168.f, 3.8f}, {271.f, 3179.f, 5.6f}, {272.f, 3187.f, 6.2f}, {272.f, 3198.f, 6.2f}, {272.f, 3205.f, 4.2f}};
		constexpr int mids = static_cast<int>(std::size(mid));
		const auto Lane = [&mid](int i, float side)
		{
			const Mid& a = mid[std::max(0, i - 1)]; const Mid& b = mid[std::min(mids - 1, i + 1)];
			const Vec3 d = Norm(Vec3(b.x - a.x, b.y - a.y, 0.f));
			const float x = mid[i].x + d.y * mid[i].off * side, y = mid[i].y - d.x * mid[i].off * side;
			return Vec3(x * kM, y * kM, World::WaterAt(mid[i].x * kM, mid[i].y * kM) + 24.f);
		};
		Carrier c;
		c.id = "lantern-line"; c.name = "Lantern raft"; c.region = Region::ReedDelta; c.car = Piece::LanternRaft; c.round = true; c.cars = 21; c.speed = 330.f; c.half = {168.f, 130.f, 0.f};
		for (int i = 0; i < mids; ++i) { c.path.push_back(Lane(i, 1.f)); }
		c.path.push_back(Vec3(272.f * kM, 3208.f * kM, World::WaterAt(272.f * kM, 3208.f * kM) + 24.f));
		for (int i = mids - 1; i >= 0; --i) { c.path.push_back(Lane(i, -1.f)); }
		c.path.push_back(Vec3(188.f, 2831.f, 0.24f) * kM);
		w.carriers.push_back(c);
		// A weir is a row of posts and a beam from bank to bank, just above the lights and at the height of a rider's thigh.
		for (const int i : {10, 13, 21})
		{
			const Vec3 mouth(mid[i].x, mid[i].y, World::WaterAt(mid[i].x * kM, mid[i].y * kM) / kM), along = Norm(Vec3(mid[i + 1].x - mid[i - 1].x, mid[i + 1].y - mid[i - 1].y, 0.f)), d(along.y, -along.x, 0.f);
			const float length = 27.f;
			const Vec3 from = mouth - d * (length * 0.5f);
			const int n = static_cast<int>(length / 3.1f) + 1;
			for (int k = 0; k < n; ++k) { s.PutAt(Piece::BeamPole, (from + d * (length * static_cast<float>(k) / static_cast<float>(n)) + Vec3(0.f, 0.f, 0.94f)) * kM, DirYaw(d), {length / static_cast<float>(n) / 3.2f, 1.3f, 1.3f}); }
			// The lamps stand beside the beam, because people walk over it.
			for (const float t : {-13.f, -7.f, 7.f, 13.f}) { const Vec3 post = mouth + d * t + along * 0.75f; s.PutAt(Piece::Column, (post - Vec3(0.f, 0.f, 3.4f)) * kM, 0.f, {0.2f, 0.2f, 0.66f}); s.PutAt(Piece::Lamp, (post + Vec3(0.f, 0.f, 1.45f)) * kM, 0.f, {0.5f, 0.5f, 0.5f}); }
		}
		Route race{"trial-delta-weirs", "Lantern race", {}};
		for (const int i : {4, 9, 14, 19, 25, 28}) { race.way.push_back(Lane(i, 1.f) + Vec3(0.f, 0.f, 6.f)); }
		w.routes.push_back(race);
	}

	// The levee: the bell with its three houses, and the first ground after the crossing.
	for (const auto& h : {Vec3(478.f, 2738.f, 200.f), Vec3(482.f, 2712.f, 160.f), Vec3(517.f, 2751.f, -112.f)}) { s.Put(Piece::StiltHouse, h.x, h.y, h.z); }
	s.Put(Piece::NetRack, 488.f, 2746.f, 60.f); s.Put(Piece::Torii, 636.3f, 2597.9f, 130.4f, 0.f, 1.3f); s.Put(Piece::Lion, 642.f, 2602.8f, 130.4f); s.Put(Piece::Lion, 630.6f, 2593.f, 130.4f);
	s.Put(Piece::CoveredCart, 637.f, 2611.f, 30.f); s.Put(Piece::CrateStack, 640.6f, 2607.4f, 10.f);
	// Rice farms on the first steps of the hill.
	for (const auto& h : {Vec3(356.f, 3100.f, 200.f), Vec3(392.f, 3090.f, 250.f), Vec3(318.f, 3150.f, 90.f), Vec3(520.f, 3032.f, 160.f), Vec3(-40.f, 3110.f, 180.f), Vec3(-236.f, 2990.f, 40.f), Vec3(-300.f, 2800.f, 120.f)}) { if (!s.Wet(h.x, h.y) && s.Open(h.x, h.y, 6.f)) { s.Put(Piece::StiltHouse, h.x, h.y, h.z); s.Put(Piece::Sacks, h.x + 6.f, h.y + 2.f, h.z, 0.f, 1.2f); } }

	// The Drained Lock. Two old gates look down on a floor that used to be under water.
	{
		const FarPlot& p = PlotOf(Boss::LockWarden);
		s.Ring(p);
		s.PutAt(Piece::ArenaStone, p.pos + Vec3(0.f, 0.f, 6.f), 0.f, {1.64f, 1.64f, 1.f}); w.arenas[p.boss].pos.z += 6.f;
		for (int i = 0; i < 12; ++i)
		{
			const float a = p.yaw + 30.f * static_cast<float>(i) + 15.f;
			const Vec3 d = YawDir(a);
			if (std::fabs(Wrap180(a - p.yaw)) < 20.f) { s.PutAt(Piece::Lamp, p.pos + d * (p.radius + 260.f), a); continue; }
			if (i % 3 == 1) { s.PutAt(Piece::SluiceGate, p.pos + d * (p.radius + 560.f) - Vec3(0.f, 0.f, 60.f), a); }
			else { s.PutAt(Piece::Wall, p.pos + d * (p.radius + 330.f), a, {1.5f, 1.5f, 0.8f}); s.PutAt(Piece::LanternPost, p.pos + d * (p.radius + 230.f) + YawRight(a) * 260.f, a + 180.f); }
		}
		const Vec3 q = p.pos + YawDir(p.yaw + 90.f) * (p.radius + 320.f);
		s.PutAt(Piece::Skiff, q, p.yaw + 20.f); s.PutAt(Piece::Pots, q + YawDir(p.yaw) * 420.f, 0.f, {1.3f, 1.3f, 1.3f});
	}
	// Basket Island: a woven floor, racks of drying cane, and her figures standing about in it.
	{
		const FarPlot& p = PlotOf(Boss::BasketMaker);
		s.Ring(p);
		s.PutAt(Piece::ArenaDeck, p.pos + Vec3(0.f, 0.f, 5.f), 0.f, {1.52f, 1.52f, 0.4f}); w.arenas[p.boss].pos.z += 5.f;
		for (int i = 0; i < 14; ++i)
		{
			const float a = p.yaw + 360.f / 14.f * (static_cast<float>(i) + 0.5f);
			const Vec3 d = YawDir(a), at = p.pos + d * (p.radius + 330.f);
			if (std::fabs(Wrap180(a - p.yaw)) < 18.f) { s.PutAt(Piece::LanternPost, p.pos + d * (p.radius + 200.f), a + 180.f); continue; }
			const Vec3 g = Vec3(at.x, at.y, World::Height(at.x, at.y));
			if (i % 3 == 0) { s.PutAt(Piece::NetRack, g, a); } else if (i % 3 == 1) { s.PutAt(Piece::Pots, g, a, {2.6f, 2.6f, 3.1f}); s.PutAt(Piece::Pots, g + YawRight(a) * 260.f, a + 60.f, {1.7f, 1.7f, 2.f}); } else { s.PutAt(Piece::LanternPost, g, a + 180.f); }
		}
		const Vec3 back = p.pos - YawDir(p.yaw) * (p.radius + 900.f);
		if (World::Height(back.x, back.y) > 40.f) { s.PutAt(Piece::StiltHouse, Vec3(back.x, back.y, World::Height(back.x, back.y)), p.yaw); }
	}

	// Lanterns on every levee, one to thirty paces, so that the road can be read at night.
	s.AlongRoads(27.f, 4.1f, [&](float x, float y, float yaw) { if (s.Open(x, y, 0.4f) && !s.Wet(x, y)) { s.Put(Piece::LanternPost, x, y, yaw); } });

	// Ten shrines that nobody tends.
	s.Hidden(s.On(gate, 0.f, -6.6f), "On the wheel walk of the sluice, where the lanterns turn");
	s.Hidden(s.On(hall, 0.f, -2.f), "On the ridge of the market hall");
	{
		const FarSpan& g = s.Gap("heron-bridge");
		const Vec3 mid = (g.from + g.to) * 0.5f, d = Norm(Flat(g.to - g.from));
		s.PutAt(Piece::LanternRaft, Vec3(mid.x, mid.y, 26.f) + YawRight(DirYaw(d)) * 560.f, DirYaw(d) + 90.f);
		s.Hidden(Vec3(mid.x, mid.y, 26.f) + YawRight(DirYaw(d)) * 560.f + YawDir(DirYaw(d) + 90.f) * -90.f, "On a moored raft in the shadow of the heron bridge");
	}
	{
		const Vec3 back = w.items[static_cast<size_t>(mill)].pos;
		s.PutAt(Piece::Boardwalk, Vec3(back.x + 700.f, back.y + 40.f, 34.f), 90.f, {0.5f, 1.f, 1.f});
		s.Hidden(Vec3(back.x + 700.f, back.y + 40.f, 34.f), "Behind the mill wheel, close enough to be splashed");
	}
	{
		const int wreck = s.PutAt(Piece::JunkWreck, Vec3(-226.f, 2478.f, -0.2f) * kM, 64.f);
		(void)wreck;
		s.PutAt(Piece::Boardwalk, Vec3(-231.f, 2494.f, 0.5f) * kM, 64.f);
		s.Hidden(Vec3(-231.f, 2494.f, 0.5f) * kM, "Behind a junk that ran aground on the last reeds");
	}
	s.Hidden(s.On(560.f, 3420.f), "On a high step of the rice hill, among the frogs");
	s.Hidden(s.On(712.f, 3052.f), "Below Heron Rock, on the side the herons use");
	s.Hidden(s.On(146.f, 3260.f), "Above the gorge, where the lock keepers buried their dogs");
	s.Hidden(s.On(-398.f, 2612.f), "On the seaward dike, half a mile from any lantern");

	s.Discovery("note-delta-market", "Price board of the night market", s.On(209.5f, 2885.2f), "Eel, half a coin. Lantern oil, one coin. The way to the sluice, free: follow the lights and mind the weirs.");
	s.Discovery("note-delta-mill", "Miller's slate", s.On(302.f, 2861.f), "Wheel stopped eleven times this month. Eleven times it was a sandal. All left feet.");
	s.Discovery("note-delta-lock", "Lock keeper's rules", PlotOf(Boss::LockWarden).gate + YawRight(PlotOf(Boss::LockWarden).yaw) * 420.f, "One: never open both gates. Two: never ask what is between them. Three has been scratched out with a boat hook.");
	s.Discovery("note-delta-levee", "Name on the levee", s.On(606.f, 2652.f), "Every family owns forty paces of this bank and mends it by hand. One stretch is owned by a family of herons. It is the best kept.");

	s.Trial("trial-delta", "Trial of the Levee", 279.f, 2902.f, "waves");
	s.Trial("trial-delta-weirs", "Lantern race", 205.5f, 2872.f, "race");
	for (const Vec3& p : {Vec3(300.f, 2857.f, 0.f), Vec3(229.f, 2898.f, 0.f), Vec3(490.f, 2716.f, 0.f), Vec3(-326.f, 2790.f, 0.f)}) { s.Herbs(s.On(p.x, p.y)); }

	s.Fight("delta-landing", "Levee toll", 604.f, 2652.f, {Foe::Watchman, Foe::Watchman, Foe::Slinger}, 15.f);
	s.Fight("delta-paddies", "Rice counters", 520.f, 3004.f, {Foe::Halberdier, Foe::Watchman, Foe::Slinger}, 15.f);
	s.Fight("delta-sluice", "Sluice watch", 226.f, 3186.f, {Foe::Halberdier, Foe::Hound, Foe::Slinger}, 15.f);
	s.Fight("delta-south", "Hounds on the dike", 2.f, 3090.f, {Foe::Hound, Foe::Hound, Foe::Watchman}, 16.f);
	s.Fight("delta-spirit", "A spirit in the reeds", 116.f, 2688.f, {Foe::Husk, Foe::Veiled}, 13.f, true);
	s.Fight("delta-dyers", "Tax men in blue", -30.f, 2656.f, {Foe::Bulwark, Foe::Slinger, Foe::Slinger}, 15.f);
	s.Fight("delta-west", "Salt smugglers", -452.f, 2707.f, {Foe::Veiled, Foe::Halberdier, Foe::Hound}, 16.f);
	s.Fight("delta-gate", "Watch at the salt road", -700.f, 2702.f, {Foe::Bulwark, Foe::Halberdier, Foe::Chanter}, 16.f);

	// People about their work. The ones with something to say come later.
	const float folk[][4] = {{250.f, 2895.f, 250.f, 2960.f}, {214.5f, 2888.f, 236.3f, 2888.f}, {200.f, 2849.5f, 200.f, 2889.2f}, {173.f, 2804.f, 173.f, 2870.f}, {224.f, 2904.f, 224.f, 2918.f}, {262.f, 2867.f, 282.f, 2827.f}, {502.f, 2736.f, 488.f, 2734.f}, {248.f, 2975.f, 251.f, 3018.f}};
	for (int i = 0; i < 8; ++i)
	{
		char id[24]; std::snprintf(id, sizeof(id), "delta-folk-%02d", i);
		const auto Foot = [&](float x, float y) { Vec3 at = s.On(x, y); for (const Placement& p : w.items) { if (p.piece == Piece::Boardwalk && Dist2D(p.pos, at) < 380.f) { at.z = std::max(at.z, p.pos.z); } } return at; };
		const Vec3 a = Foot(folk[i][0], folk[i][1]), b = Foot(folk[i][2], folk[i][3]);
		s.Person(id, i % 3 == 0 ? "Lantern keeper" : i % 3 == 1 ? "Reed cutter" : "Fisher", a, 1 + i % 4, "", {a, b});
	}

	// Green things. Willows at the water, cedars on the rice hill, rushes in the shallows and rice in the paddies.
	for (int i = 0; i < 2600; ++i)
	{
		const float x = s.rng.R(-560.f, 760.f), y = s.rng.R(2360.f, 3520.f), k = s.rng.R(0.75f, 1.35f), pick = s.rng.F(), yaw = s.rng.R(0.f, 360.f);
		const float h = FarHeight(x, y), grove = Fbm(x * 0.012f, y * 0.012f, 3, 77u);
		if (h < 0.7f || s.Wet(x, y)) { continue; }
		const bool shore = h < 4.f && (World::Height((x + 9.f) * kM, y * kM) < 0.f || World::Height((x - 9.f) * kM, y * kM) < 0.f || World::Height(x * kM, (y + 9.f) * kM) < 0.f || World::Height(x * kM, (y - 9.f) * kM) < 0.f);
		if (h > 24.f && grove > 0.52f && s.Up(x, y) > 0.8f && s.Open(x, y, 3.f)) { s.Put(pick < 0.6f ? Piece::Cedar : Piece::CedarSmall, x, y, yaw, 0.f, k * 0.8f); }
		else if (shore && grove > 0.44f && pick < 0.75f && s.Open(x, y, 3.2f)) { s.Put(Piece::Willow, x, y, yaw, 0.f, k); }
		else if (h < 24.f && pick < 0.05f && s.Open(x, y, 1.6f)) { s.Put(Piece::Rock, x, y, yaw, -0.2f, k); }
	}
	for (int i = 0; i < 5200; ++i)
	{
		const float a = s.rng.R(0.f, 360.f), d = 210.f * std::sqrt(s.rng.F()), x = std::floor((430.f + d * std::cos(a * kDeg)) / 1.7f) * 1.7f, y = std::floor((3230.f + 1.3f * d * std::sin(a * kDeg)) / 2.4f) * 2.4f;
		const Lie l = FarLie(x, y);
		const float deep = World::WaterAt(x * kM, y * kM) - World::Height(x * kM, y * kM);
		if (l.water < 1.f || deep < 8.f || deep > 60.f || Hash2(static_cast<int>(x / 1.7f), static_cast<int>(y / 2.4f), 5u) < 0.4f) { continue; }
		bool ok = true;
		for (int k = kShoreSpots; k < kSpots && ok; ++k) { ok = std::hypot(Spot(k).x - x, Spot(k).y - y) > SpotRadius(Spot(k).size) + 3.f; }
		if (ok) { w.PutAt(Piece::GrassTuft, Vec3(x, y, World::WaterAt(x * kM, y * kM) / kM - 0.03f) * kM, s.rng.R(0.f, 360.f), {0.62f, 0.62f, s.rng.R(1.1f, 1.5f)}); }
	}

	// Beside the roads: willows, nets out to dry, boats pulled up for mending, and a fence that once had a field.
	s.Verge(62.f, 3.4f, [&](float x, float y, float yaw)
	{
		const float pick = s.rng.F();
		if (x > 640.f) { if (pick < 0.7f) { s.Put(pick < 0.4f ? Piece::CedarSmall : Piece::Rock, x, y, yaw, -0.2f, s.rng.R(0.6f, 1.f)); } return; } // up towards the crossing it is hill country
		if (pick < 0.34f) { s.Put(Piece::Willow, x, y, yaw, -0.1f, s.rng.R(0.6f, 1.f)); }
		else if (pick < 0.54f) { s.Put(Piece::NetRack, x, y, yaw + 90.f); }
		else if (pick < 0.68f) { s.Put(Piece::Skiff, x, y, yaw + s.rng.R(-30.f, 30.f), 0.1f); }
		else if (pick < 0.82f) { s.Put(Piece::Fence, x, y, yaw + 90.f); }
		else if (pick < 0.92f) { s.Put(Piece::Reeds, x, y, yaw); s.Put(Piece::Reeds, x + 2.f, y - 1.f, yaw + 40.f, 0.f, 1.1f); }
		else { s.Put(Piece::Cart, x, y, yaw + 90.f); s.Put(Piece::Sacks, x + 2.2f, y + 1.2f, yaw); }
	});
}
} // namespace ab
