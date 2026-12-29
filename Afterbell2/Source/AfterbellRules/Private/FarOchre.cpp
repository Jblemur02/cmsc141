#include "FarHands.h"

// The Ochre Expanse: a bazaar of canvas under red walls, a white pan where salt is raked, and a road that is only flags.
namespace ab
{
void FarOchre(World& w)
{
	Settler s(w, Region::OchreExpanse, 3501u);
	const FarPlot& shrine = s.Find("ochre-shrine"), & bell = s.Find("ochre-bell"), & pan = s.Find("ochre-look1"), & cap = s.Find("ochre-look2");
	s.Travel("shrine-ochre", "Flag Shrine", shrine);
	s.Bell("bell-ochre", bell);
	s.Look("look-pan", pan);
	s.Look("look-caprock", cap);
	const auto Mast = [&](float x, float y, float k = 1.f) { s.Put(Piece::WindMast, x, y, s.rng.R(0.f, 360.f), 0.f, k); };

	// Three arches. The land raises their feet, and these join them.
	int arches[kFarArches] = {};
	for (int i = 0; i < kFarArches; ++i) { const FarArch& a = Arch(i); const float k = a.gap / 2400.f; arches[i] = s.PutAt(Piece::RockArch, a.pos, a.yaw, {k, k, a.height / 2800.f}); }

	// The canvas bazaar stands over the crossing of the roads. Its street is the first stretch of the way to the wadi.
	const Vec3 cross(-1130.f, 3490.f, 0.f);
	const auto Way = [&](float along, float aside, float yaw) { return cross + YawDir(yaw) * along + YawRight(yaw) * aside; };
	constexpr float wadi = 159.1f, up = 83.5f; // as the roads leave the crossing
	// A pole stands in the middle of each sail, so the canvas hangs a little to one side and leaves the road to the horses.
	for (int i = 0; i < 5; ++i) { const Vec3 p = Way(21.f + 14.6f * static_cast<float>(i), 1.5f, wadi); s.Put(Piece::ShadeSail, p.x, p.y, wadi + (i % 2 ? 180.f : 0.f)); }
	for (int i = 0; i < 3; ++i) { const Vec3 p = Way(20.f + 15.f * static_cast<float>(i), 1.5f, up); s.Put(Piece::ShadeSail, p.x, p.y, up + (i % 2 ? 180.f : 0.f)); }
	for (int i = 0; i < 4; ++i)
	{
		const float a = 24.f + 14.6f * static_cast<float>(i);
		const Vec3 l = Way(a, -13.4f, wadi), r = Way(a + 5.f, 13.6f, wadi);
		if (i != 1) { s.Put(Piece::Tent, l.x, l.y, wadi + 90.f + s.rng.R(-8.f, 8.f)); }
		s.Put(Piece::Tent, r.x, r.y, wadi - 90.f + s.rng.R(-8.f, 8.f));
	}
	// The smithy is the one solid house in this row.
	for (int i = 0; i < 3; ++i) { const Vec3 l = Way(22.f + 15.f * static_cast<float>(i), i == 1 ? -14.5f : -13.f, up), r = Way(25.f + 15.f * static_cast<float>(i), 13.f, up); s.Put(i == 1 ? Piece::Armory : Piece::Tent, l.x, l.y, up + 90.f + (i == 1 ? 0.f : 1.f) * s.rng.R(-9.f, 9.f)); if (i) { s.Put(Piece::Tent, r.x, r.y, up - 90.f + s.rng.R(-9.f, 9.f)); } }
	// The well, its palms, and the place where caravans unload.
	s.Put(Piece::WellSweep, -1146.f, 3479.f, 40.f);
	for (const auto& p : {Vec3(-1150.5f, 3473.f, 1.1f), Vec3(-1140.5f, 3484.5f, 0.95f), Vec3(-1151.f, 3484.f, 0.85f), Vec3(-1108.f, 3478.f, 1.2f), Vec3(-1103.f, 3483.f, 0.9f), Vec3(-1181.f, 3462.f, 1.05f), Vec3(-1184.f, 3468.f, 0.8f), Vec3(-1103.f, 3514.f, 1.f)}) { s.Put(Piece::Palm, p.x, p.y, s.rng.R(0.f, 360.f), 0.f, p.z); }
	for (int i = 0; i < 6; ++i) { const float a = 60.f * static_cast<float>(i) + 14.f; if (i == 4) { continue; } const Vec3 p = Vec3(-1092.f, 3462.f, 0.f) + YawDir(a) * 13.5f; s.Put(Piece::Tent, p.x, p.y, a + 180.f, 0.f, 0.95f); }
	s.Put(Piece::BrazierLit, -1092.f, 3462.f); s.Put(Piece::CoveredCart, -1106.f, 3459.f, 60.f); s.Put(Piece::CoveredCart, -1104.f, 3469.f, 110.f); s.Put(Piece::CrateStack, -1099.f, 3473.f, 20.f); s.Put(Piece::Sacks, -1097.f, 3474.6f, 0.f, 0.f, 1.3f); s.Put(Piece::Barrel, -1101.6f, 3471.4f);
	// A dyer's frame and a row of stalls, clear of the road.
	s.Put(Piece::Scaffold, -1110.f, 3500.f, 20.f);
	for (int i = 0; i < 4; ++i) { s.Put(i % 2 ? Piece::StallBlue : Piece::Stall, -1130.f + 4.6f * static_cast<float>(i), 3478.f, 90.f); }
	for (int i = 0; i < 9; ++i) { const Vec3 p = Way(17.f + 8.2f * static_cast<float>(i), i % 2 ? 7.6f : -7.6f, wadi); s.Put(i % 3 == 0 ? Piece::Pots : i % 3 == 1 ? Piece::Sacks : Piece::CrateStack, p.x, p.y, 40.f * static_cast<float>(i), 0.f, i % 3 == 0 ? 1.4f : 1.f); }
	for (int i = 0; i < 10; ++i) { const Vec3 p = Way(14.f + 14.6f * static_cast<float>(i / 2), i % 2 ? 8.4f : -8.4f, i < 6 ? wadi : up); s.Put(Piece::Torch, p.x, p.y); }
	Mast(-1121.f, 3482.f); Mast(-1175.f, 3479.f, 0.8f); Mast(-1138.f, 3560.f, 0.9f);

	// Salt. Rakers work the edge of the pan along the road, and somebody always rakes further out than is wise.
	for (int i = 0; i < 26; ++i)
	{
		const float x = -1088.f - 9.f * static_cast<float>(i % 13) + s.rng.R(-2.f, 2.f), y = 3292.f + 18.f * static_cast<float>(i / 13) + 7.f * static_cast<float>(i % 3) + s.rng.R(-3.f, 3.f);
		if (s.Open(x, y, 4.f)) { s.Put(Piece::SaltHeap, x, y, s.rng.R(0.f, 360.f), 0.f, s.rng.R(0.8f, 1.25f)); }
	}
	s.Put(Piece::Cart, -1092.f, 3322.f, 30.f); s.Put(Piece::CoveredCart, -1116.f, 3330.f, 200.f); s.Put(Piece::Tent, -1138.f, 3334.f, 100.f); s.Put(Piece::Rail, -1120.f, 3318.f, 0.f); s.Put(Piece::Rail, -1130.f, 3318.f, 0.f);

	// Flags mark the salt road, the rim and the way through the dunes, each in sight of the next.
	s.AlongRoads(74.f, 6.4f, [&](float x, float y, float yaw) { if (s.Open(x, y, 2.6f)) { s.Put(Piece::WindMast, x, y, yaw, 0.f, s.rng.R(0.78f, 1.f)); } });
	s.Put(Piece::WindMast, bell.pos.x / kM + 9.f, bell.pos.y / kM + 5.f); s.Put(Piece::Tent, bell.pos.x / kM - 12.f, bell.pos.y / kM - 10.f, 40.f);

	// The Flag Walk: nine pillars from the High Caprock to the mesa across the road, too far apart for anyone's legs. The wind has the legs for it, when the flags say so.
	Vec3 tops[10];
	{
		for (int i = 0; i <= 9; ++i)
		{
			const float x = -1200.f + 17.2f * static_cast<float>(i) + (i ? 3.4f : 0.f), y = i % 2 ? 3840.9f : 3831.6f;
			tops[i] = Vec3(x, y, i ? 122.8f - 0.55f * static_cast<float>(i) : FarHeight(x, y)) * kM;
			if (!i) { continue; }
			const float base = tops[i].z - 1430.f * 1.6f, turn = 70.f * static_cast<float>(i);
			s.PutAt(Piece::Hoodoo, {tops[i].x, tops[i].y, base}, turn, {1.35f, 1.35f, 1.6f});
			if (base > World::Height(tops[i].x, tops[i].y) - 200.f) { s.PutAt(Piece::Hoodoo, {tops[i].x, tops[i].y, base + 330.f - 1430.f * 2.8f}, turn + 40.f, {1.45f, 1.45f, 2.8f}); }
		}
		s.Put(Piece::WindMast, -1206.5f, 3823.f, 0.f, 0.f, 0.9f);
		for (const int i : {3, 7}) { s.PutAt(Piece::WindMast, tops[i] + YawRight(0.f) * 215.f, 0.f, {0.36f, 0.36f, 0.42f}); }
		const Vec3 far(-1031.f * kM, 3838.f * kM, 0.f), edge(far.x, far.y, World::Height(far.x, far.y));
		s.PutAt(Piece::Rope, (tops[9] + edge) * 0.5f + Vec3(0.f, 0.f, 30.f), DirYaw(Flat(edge - tops[9])), {Dist2D(edge, tops[9]) / 2000.f, 1.f, 1.f});
		s.Put(Piece::WindMast, -1016.f, 3846.f);
		Route r{"trial-ochre-flags", "The Flag Walk", {}, 240.f};
		for (const int i : {0, 2, 4, 6, 8, 9}) { r.way.push_back(tops[i]); }
		w.routes.push_back(r);
	}

	// The Weighing Floor: a ring of raked salt, and four sweeps that weigh whatever is put on them.
	{
		const FarPlot& p = PlotOf(Boss::SandAuditor);
		s.Ring(p);
		s.PutAt(Piece::ArenaStone, p.pos + Vec3(0.f, 0.f, 4.f), 0.f, {1.88f, 1.88f, 1.f}); w.arenas[p.boss].pos.z += 4.f;
		for (int i = 0; i < 16; ++i)
		{
			const float a = p.yaw + 22.5f * static_cast<float>(i) + 11.25f;
			const Vec3 d = YawDir(a);
			if (std::fabs(Wrap180(a - p.yaw)) < 16.f) { s.PutAt(Piece::Torch, p.pos + d * (p.radius + 260.f), 0.f); continue; }
			if (i % 4 == 2) { s.PutAt(Piece::WellSweep, p.pos + d * (p.radius + 900.f), a + 180.f, {2.1f, 2.1f, 2.1f}); }
			else if (i % 4 == 0) { s.PutAt(Piece::WindMast, p.pos + d * (p.radius + 560.f), a, {0.8f, 0.8f, 0.8f}); }
			else { s.PutAt(Piece::SaltHeap, p.pos + d * (p.radius + 520.f), a, {1.5f, 1.5f, 1.7f}); }
		}
	}
	// The Copper Fold: a pen of low walls between hoodoos, with the herdsman's tent across from the gate.
	{
		const FarPlot& p = PlotOf(Boss::CopperHerdsman);
		s.Ring(p);
		for (int i = 0; i < 22; ++i)
		{
			const float a = p.yaw + 360.f / 22.f * (static_cast<float>(i) + 0.5f);
			const Vec3 d = YawDir(a);
			const auto Ground = [](const Vec3& q, float lift) { return Vec3(q.x, q.y, World::Height(q.x, q.y) + lift); };
			if (std::fabs(Wrap180(a - p.yaw)) < 14.f) { s.PutAt(Piece::Torch, Ground(p.pos + d * (p.radius + 180.f), 0.f)); continue; }
			s.PutAt(Piece::Wall, Ground(p.pos + d * (p.radius + 190.f), -60.f), a, {1.4f, 1.12f, 0.72f});
			if (i % 4 == 1) { s.PutAt(Piece::Hoodoo, Ground(p.pos + d * (p.radius + 1050.f), -120.f), a * 3.f, {0.9f, 0.9f, 0.7f + 0.12f * static_cast<float>(i % 3)}); }
			if (i % 5 == 3) { s.PutAt(Piece::Palm, Ground(p.pos + d * (p.radius + 620.f), 0.f), a * 5.f); }
		}
		const Vec3 back = p.pos - YawDir(p.yaw) * (p.radius + 1050.f);
		s.PutAt(Piece::Tent, {back.x, back.y, World::Height(back.x, back.y)}, p.yaw, {1.2f, 1.2f, 1.2f});
	}

	// Rock. Hoodoos stand in families along the scarps, with their fallen caps between them.
	for (int i = 0; i < 1500; ++i)
	{
		const float x = s.rng.R(-1960.f, -560.f), y = s.rng.R(2640.f, 4200.f), pick = s.rng.F(), yaw = s.rng.R(0.f, 360.f), k = s.rng.R(0.5f, 1.35f);
		const float field = Fbm(x * 0.009f, y * 0.009f, 3, 91u), h = FarHeight(x, y);
		if (h < 27.f || s.Wet(x, y)) { continue; }
		if (field > 0.56f && pick < 0.42f && s.Up(x, y) > 0.84f && s.Open(x, y, 4.2f * k)) { s.Put(Piece::Hoodoo, x, y, yaw, -0.4f, k); w.items.back().scale.z = k * s.rng.R(0.8f, 1.5f); }
		else if (field > 0.46f && pick < 0.5f && s.Up(x, y) > 0.8f && s.Open(x, y, 1.6f)) { const float c = k * 0.34f; s.Put(Piece::Hoodoo, x, y, yaw, -3.f * c - 6.f * c, c); w.items.back().scale = {c * 1.5f, c * 1.3f, c * 0.9f}; }
		else if (field < 0.44f && pick < 0.12f && s.Open(x, y, 1.6f)) { s.Put(Piece::DeadTree, x, y, yaw, 0.f, 0.7f * k); }
	}
	// Palms follow whatever water the wadi still has.
	for (int i = 0; i < 260; ++i)
	{
		const float t = s.rng.F(), x = Lerp(-1190.f, -1700.f, t) + s.rng.R(-26.f, 26.f), y = Lerp(3520.f, 3676.f, t) + s.rng.R(-26.f, 26.f);
		if (Fbm(x * 0.03f, y * 0.03f, 2, 95u) > 0.52f && s.Up(x, y) > 0.9f && s.Open(x, y, 2.4f)) { s.Put(Piece::Palm, x, y, s.rng.R(0.f, 360.f), 0.f, s.rng.R(0.6f, 1.15f)); }
	}

	// Fifteen shrines.
	s.Hidden(tops[5] + Vec3(30.f, 0.f, 0.f), "On the middle pillar of the Flag Walk. The wind goes there");
	s.Hidden(s.On(-1006.f, 3872.f), "On the mesa across the road from the High Caprock");
	s.Hidden(s.On(arches[0], 0.f, 0.f), "On the crown of the caravan arch, over everyone who paid to pass under it");
	s.Hidden(s.On(arches[1], 0.f, 0.f), "On the crown of the arch above the Flag Shrine");
	s.Hidden(s.On(-762.f, 3034.f), "Under the lip of Pan Mesa, where the shade never leaves");
	s.Hidden(s.On(-1420.f, 3330.f), "Far out on the salt, past the last rake");
	s.Hidden(s.On(-1604.f, 2800.f), "Between two dunes, always out of the wind");
	s.Hidden(s.On(-1486.f, 3590.f), "In the bed of the wadi, under the last palms");
	s.Hidden(s.On(-1096.f, 3448.f), "Behind the caravan camp");
	s.Hidden(s.On(-1822.f, 3420.f), "On the dike of rock where the desert meets the sea");
	s.Hidden(s.On(-884.f, 3404.f), "In the lee of the rim, by an old fire"); s.Put(Piece::Brazier, -881.6f, 3405.6f); s.Put(Piece::DeadTree, -887.f, 3407.4f, 40.f, -0.1f, 0.7f);
	s.Hidden(s.On(-650.f, 2960.f), "High on the rim road, behind a family of stones");
	s.Hidden(s.On(-1356.f, 3930.f), "Below the back of the High Caprock");
	s.Hidden(s.On(-1212.f, 2600.f), "Where the dune road turns from the sea");
	{
		// A stair of three stones, each a jump from the last, and a boulder to begin on.
		s.PutAt(Piece::Boulder, s.On(-1326.4f, 3466.6f, -0.2f), 20.f, {1.f, 1.f, 1.25f});
		const float at[3][4] = {{-1330.f, 3470.f, 0.42f, 0.4f}, {-1335.6f, 3474.f, 0.62f, 0.6f}, {-1341.6f, 3469.6f, 0.9f, 0.8f}};
		int last = 0;
		for (const auto& q : at) { last = s.Put(Piece::Hoodoo, q[0], q[1], 50.f * q[2], 0.f, q[2]); w.items.back().scale.z = q[3]; }
		s.Hidden(s.On(last, 0.f, 0.f), "On the tallest of three stones south of the wadi. Begin with the smallest");
	}

	s.Discovery("note-ochre-flags", "Rules of the flags", s.On(-1202.5f, 3821.f), "Red hangs: wait. Red turns: get ready. Red streams: go where it points and do not think about it.");
	s.Discovery("note-ochre-salt", "Raker's tally", s.On(-1112.f, 3326.f), "Forty baskets for the auditor, one for us. He weighs the baskets too. We have started building them out of salt.");
	s.Discovery("note-ochre-ledger", "Torn page of a ledger", s.On(-1452.f, 3574.f), "Eleven camels, nine drivers, four hundred bolts of blue. In the margin: we are not lost. The road is.");
	s.Discovery("note-ochre-well", "Knots on the well rope", s.On(-1148.6f, 3481.6f), "One knot for every fathom the water has gone down since the bell. The rope is mostly knots now.");

	s.Trial("trial-ochre", "Trial of the Pan", -1178.f, 3452.f, "waves");
	s.Trial("trial-ochre-flags", "Flag race", -1213.f, 3828.f, "race");
	for (const Vec3& p : {Vec3(-1142.f, 3482.f, 0.f), Vec3(-1090.f, 3466.f, 0.f), Vec3(-1026.f, 2920.f, 0.f), Vec3(-1212.f, 3838.f, 0.f)}) { s.Herbs(s.On(p.x, p.y)); }

	s.Fight("ochre-gate", "Toll of the salt road", -900.f, 2862.f, {Foe::Halberdier, Foe::Halberdier, Foe::Slinger}, 16.f);
	s.Fight("ochre-pan", "Things that keep to the salt", -1040.f, 3096.f, {Foe::Husk, Foe::Husk, Foe::Husk}, 17.f);
	s.Fight("ochre-rim", "Riders without horses", -742.f, 3380.f, {Foe::Halberdier, Foe::Hound, Foe::Watchman}, 16.f);
	s.Fight("ochre-caravan", "A robbed caravan", -1400.f, 3580.f, {Foe::Watchman, Foe::Slinger, Foe::Bulwark}, 16.f);
	s.Fight("ochre-arch", "Under the mesa arch", -1141.f, 3706.f, {Foe::Veiled, Foe::Veiled, Foe::Slinger}, 15.f);
	s.Fight("ochre-dunes", "Hounds in the dunes", -1688.f, 3130.f, {Foe::Hound, Foe::Hound, Foe::Hound}, 18.f);
	s.Fight("ochre-coast", "A lost spirit on the dune road", -1470.f, 2788.f, {Foe::Husk, Foe::Singer}, 14.f, true);
	s.Fight("ochre-north", "Watch at the quarry road", -1176.f, 4090.f, {Foe::Bulwark, Foe::Chanter, Foe::Watchman}, 16.f);

	const float folk[][4] = {{-1149.5f, 3494.9f, -1195.5f, 3510.9f}, {-1140.f, 3474.f, -1128.f, 3486.f}, {-1094.5f, 3456.5f, -1086.5f, 3465.5f}, {-1135.6f, 3514.5f, -1130.7f, 3551.5f}, {-1118.f, 3324.f, -1098.f, 3318.f}, {-1168.f, 3476.f, -1150.f, 3488.f}, {-1035.5f, 2896.f, -1020.5f, 2888.f}};
	for (int i = 0; i < 7; ++i)
	{
		char id[24]; std::snprintf(id, sizeof(id), "ochre-folk-%02d", i);
		const Vec3 a = s.On(folk[i][0], folk[i][1]), b = s.On(folk[i][2], folk[i][3]);
		s.Person(id, i % 3 == 0 ? "Cloth seller" : i % 3 == 1 ? "Salt raker" : "Drover", a, 1 + (i + 1) % 4, "", {a, b});
	}

	// Beside the roads: heads of red stone that the wind has not finished with, thorn trees, and what caravans left behind.
	const auto Head = [&](float x, float y, float k) { const float tall = k * s.rng.R(0.8f, 1.15f), sink = tall * s.rng.R(11.7f, 13.f); if (s.Open(x, y, 2.4f * k)) { s.PutAt(Piece::Hoodoo, s.On(x, y, -sink), s.rng.R(0.f, 360.f), {k, k * s.rng.R(0.75f, 1.2f), tall}); } };
	s.Verge(58.f, 3.4f, [&](float x, float y, float yaw)
	{
		const float pick = s.rng.F();
		if (pick < 0.52f) { Head(x, y, s.rng.R(0.5f, 1.1f)); for (int i = 0; i < 3; ++i) { Head(x + s.rng.R(-6.f, 6.f), y + s.rng.R(-6.f, 6.f), s.rng.R(0.18f, 0.5f)); } }
		else if (pick < 0.68f) { s.Put(Piece::DeadTree, x, y, yaw, -0.2f, s.rng.R(0.45f, 0.8f)); }
		else if (pick < 0.80f) { s.Put(Piece::Hoodoo, x, y, yaw, -0.3f, s.rng.R(0.32f, 0.6f)); }
		else if (pick < 0.90f) { s.Put(Piece::Reeds, x, y, yaw, 0.f, s.rng.R(0.5f, 0.8f)); s.Put(Piece::Reeds, x + 1.8f, y + 1.1f, yaw + 70.f, 0.f, s.rng.R(0.4f, 0.7f)); }
		else if (pick < 0.95f) { s.Put(Piece::Cart, x, y, yaw + s.rng.R(-60.f, 60.f), -0.25f); s.Put(Piece::Sacks, x + 2.6f, y - 1.4f, yaw); }
		else { s.Put(Piece::CrateStack, x, y, yaw); s.Put(Piece::Pots, x + 1.9f, y + 0.8f, yaw, 0.f, 1.3f); }
	});
}
} // namespace ab
