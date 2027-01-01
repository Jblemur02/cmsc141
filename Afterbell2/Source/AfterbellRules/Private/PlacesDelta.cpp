#include "FarHands.h"

// The Reed Delta: what its chapter needs in the world. Who says and wants what is in QuestsDelta.cpp.
namespace ab
{
void PlacesDelta(World& w)
{
	const auto L = [](int k) { return LayerOf(Region::ReedDelta, k); };
	// Water sleeps in the race behind the miller's yard, and wakes with the gates. It clears its own ground, so it comes first.
	{ Fieldwork p(w, 300.f, 2846.f, 90.f, 5.f); p.Source(Element::Water, "source-water", "The mill race"); }
	{ Fieldwork p(w, 229.f, 2838.f, 90.f, 17.f); p.Field(Element::Water, "Trial of the wet bowls"); }

	Settler s(w, Region::ReedDelta, 3411u);
	// Planks count as ground where there are any.
	const auto Foot = [&](float x, float y) { Vec3 at = s.On(x, y); for (const Placement& p : w.items) { if (p.piece == Piece::Boardwalk && Dist2D(p.pos, at) < 380.f && p.pos.z < at.z + 200.f) { at.z = std::max(at.z, p.pos.z); } } return at; };
	const auto Here = [&](const char* id, const char* name, float x, float y, float yaw, int look, const char* text) -> Thing& { Thing& t = s.Person(id, name, Foot(x, y), look, text); t.yaw = yaw; return t; };
	const auto Item = [&](const char* id, const char* name, const Vec3& at, float yaw, const char* looks, float reach = 230.f) { w.AddThing(ThingKind::Relic, id, name, Region::ReedDelta, at, yaw, looks).reach = reach; };

	// The mill: the miller at his slate, and the girl who oils the wheel.
	Here("miller", "Doro, miller", 299.f, 2867.f, 130.f, 2, "The wheel is asking for somebody tall.");
	Here("mill-girl", "Pim, who oils the wheel", 303.f, 2851.5f, 250.f, 4, "Do not lean on that. It is wet, or it is oil.");
	s.PutAt(Piece::Boardwalk, Vec3(312.4f * kM, 2853.4f * kM, 46.f), 0.f, {0.85f, 0.7f, 1.f});
	Item("sandal-wheel", "The twelfth sandal", Vec3(315.f * kM, 2855.4f * kM, 60.f), 0.f, "table", 240.f);
	Item("sandal-1", "A sandal by the hall", s.On(213.f, 2921.f), 30.f, "sack");
	Item("sandal-2", "A sandal in the reeds", s.On(185.f, 2945.6f), 140.f, "sack");
	Item("sandal-3", "A sandal below the weir", s.On(196.5f, 2975.5f), 210.f, "sack");
	Here("basko", "Basko, lamplighter", 211.f, 3008.f, 250.f, 3, "Do not look at me like that. They come in pairs. I do not.");
	Item("sandal-sack", "a sack of left sandals", s.On(214.f, 3012.f), 0.f, "sack");
	// Once he has somebody to give them to, he lights the weirs again.
	for (const Vec3& p : {Vec3(178.f, 2957.f, 0.f), Vec3(187.f, 2975.f, 0.f), Vec3(205.f, 3021.f, 0.f), Vec3(212.f, 3034.f, 0.f), Vec3(237.f, 3088.f, 0.f), Vec3(248.f, 3113.f, 0.f)}) { s.PutAt(Piece::LakeLamp, Vec3(p.x * kM, p.y * kM, World::WaterAt(p.x * kM, p.y * kM)), 40.f, {0.7f, 0.7f, 0.7f}, L(7)); }

	// The sluice: three wheels, and one beam that has carried them too long. The high ones hang in their houses on the gates.
	{
		const Vec3 low(259.4f * kM, 3178.f * kM, World::WaterAt(268.f * kM, 3178.f * kM) + 52.f);
		s.PutAt(Piece::Winch, low + Vec3(-90.f, 260.f, 0.f), 90.f, {0.7f, 0.7f, 0.7f});
		Item("gate-wheel-low", "The low wheel", low + Vec3(-40.f, 200.f, 0.f), 90.f, "table", 260.f);
		for (size_t i = 0; i < w.items.size(); ++i)
		{
			const Placement& p = w.items[i];
			if (p.piece != Piece::SluiceGate || std::fabs(p.pos.y - 3190.f * kM) > 100.f) { continue; }
			const bool east = p.pos.x > 272.f * kM;
			const Vec3 at = p.pos + Vec3(east ? 372.f : -372.f, 60.f, 1130.f * p.scale.z);
			Item(east ? "gate-wheel-east" : "gate-wheel-west", east ? "The market wheel" : "The terrace wheel", at, 0.f, "table", 250.f);
		}
		// A plank from the western bank to the walk, for whoever comes up from the towpath.
		{ const Vec3 a = s.On(253.6f, 3195.2f, -0.2f), b(259.f * kM, 3190.2f * kM, 1294.f), d = Norm(b - a); s.PutAt(Piece::Boardwalk, Mix(a, b, 0.5f), DirYaw(d), {Len(b - a) / 800.f, 0.9f, 0.35f}); }
		// The bank is steep, so there are three flights of steps from the end of the towpath, with a lantern at the bottom and one at the top.
		for (int k = 0; k < 3; ++k) { s.PutAt(Piece::Stairs, Vec3(253.f * kM, (3174.6f + 6.47f * (static_cast<float>(k) + 0.5f)) * kM, 315.f + 337.f * static_cast<float>(k)), 90.f, {6.47f / 8.f, 0.45f, 3.37f / 4.04f}); }
		s.Put(Piece::LanternPost, 250.6f, 3174.f, 0.f); s.Put(Piece::LanternPost, 250.8f, 3193.4f, 0.f);
		Thing& boy = s.Person("sluice-boy", "Teun, gate boy", s.On(293.4f, 3210.f), 5, "Four fathoms and a hand. I shout it every hour. Nobody has ever written it down.");
		boy.yaw = 200.f;
		// Whoever sold the river lived beside it, and not badly.
		s.Put(Piece::Tent, 231.f, 3176.f, 60.f, 0.f, 0.62f, L(3)); s.Put(Piece::BrazierLit, 235.f, 3183.f, 0.f, 0.f, 0.6f, L(3)); s.Put(Piece::CrateStack, 228.f, 3184.f, 30.f, 0.f, 1.f, L(3)); s.Put(Piece::Barrel, 230.f, 3186.f, 0.f, 0.f, 1.f, L(3));
	}

	// The market. Until its water comes back there are crates before the stalls, and the eel beds behind the hall are cracked mud.
	for (int i = 0; i < 5; ++i)
	{
		const float x = 211.f + 7.2f * static_cast<float>(i);
		if (i % 2 == 0) { s.Put(Piece::CrateStack, x + 1.2f, 2884.8f, 20.f * static_cast<float>(i), 0.f, 0.7f, L(0)); }
		for (const float y : {2885.f, 2891.2f}) { s.PutAt(Piece::LampLit, Foot(x + (y < 2888.f ? 2.4f : 4.9f), y), 0.f, {0.42f, 0.42f, 0.42f}, L(4)); }
	}
	for (int i = 0; i < 4; ++i) { const float y = 2852.f + 13.f * static_cast<float>(i); s.PutAt(Piece::LakeLamp, Vec3(176.6f * kM, y * kM, World::WaterAt(178.f * kM, y * kM)), 30.f * static_cast<float>(i), {0.8f, 0.8f, 0.8f}, L(4)); s.PutAt(Piece::LampLit, Foot(200.6f, y + 3.f), 0.f, {0.4f, 0.4f, 0.4f}, L(4)); }
	for (int i = 0; i < 4; ++i)
	{
		const float x = 208.f + 8.4f * static_cast<float>(i % 2), y = 2936.f + 10.f * static_cast<float>(i / 2);
		for (const float k : {-1.f, 1.f}) { s.Put(Piece::Fence, x + 3.f * k, y, 0.f, -0.55f, 1.f); s.Put(Piece::Fence, x, y + 3.f * k, 90.f, -0.55f, 1.f); }
		s.Put(Piece::Gravel, x - 0.8f, y + 0.6f, 40.f * static_cast<float>(i), 0.f, 1.5f, L(0)); s.Put(Piece::LooseSlab, x + 0.7f, y - 0.9f, 70.f * static_cast<float>(i), 0.f, 1.f, L(0));
		s.PutAt(Piece::WaterSheet, s.On(x, y, 0.22f), 0.f, {0.045f, 0.045f, 1.f}, L(4)); s.Put(Piece::Pots, x + 1.4f, y + 1.1f, 20.f, 0.f, 1.f, L(4)); s.Put(Piece::Reeds, x - 1.5f, y - 1.3f, 50.f * static_cast<float>(i), 0.f, 0.6f, L(4));
	}
	Here("loy", "Loy, lanterns", 229.5f, 2885.9f, 180.f, 1, "Lanterns. I light one and blow out two. That is the trade at the moment.");
	Here("eel-boy", "Benn, eel boy", 212.5f, 2928.f, 60.f, 5, "I sit with the eels. Somebody has to. They get ideas.");

	// The upper terraces: the seed beds below the farm, in two rows along the sluice road and clear of it.
	const Vec3 row = Norm(Vec3(28.f, 22.5f, 0.f)), down(-row.y, row.x, 0.f);
	const float turn = DirYaw(row);
	for (int i = 0; i < 6; ++i)
	{
		const Vec3 bed = Vec3(347.f, 3144.2f, 0.f) + row * (7.f * static_cast<float>(i / 2)) + down * (8.f + 7.6f * static_cast<float>(i % 2));
		for (const float k : {-3.1f, 3.1f}) { s.Put(Piece::Fence, bed.x + down.x * k, bed.y + down.y * k, 90.f + turn, -0.6f, 1.f); }
		// Once there is water in it a bed is closed at both ends as well. It lies on a slope, and the lower edge would hang in the air.
		for (const float k : {-2.9f, 2.9f}) { s.Put(Piece::Fence, bed.x + row.x * k, bed.y + row.y * k, turn, -0.55f, 1.f, L(5)); }
		s.Put(Piece::Gravel, bed.x + 0.4f, bed.y - 0.5f, 33.f * static_cast<float>(i), 0.f, 1.6f, L(1)); s.Put(Piece::LooseSlab, bed.x - 1.f, bed.y + 0.8f, 80.f * static_cast<float>(i), 0.f, 0.9f, L(1));
		s.PutAt(Piece::WaterSheet, s.On(bed.x, bed.y, 0.25f), turn, {0.044f, 0.044f, 1.f}, L(5));
		for (int k = 0; k < 6; ++k) { const Vec3 tuft = bed + row * (1.9f * static_cast<float>(k % 3 - 1)) + down * (2.4f * static_cast<float>(k / 3) - 1.2f); s.PutAt(Piece::GrassTuft, s.On(tuft.x, tuft.y, 0.2f), 60.f * static_cast<float>(k), {0.7f, 0.7f, 1.3f}, L(5)); }
	}
	for (const Vec3& p : {Vec3(335.f, 3140.f, 0.f), Vec3(351.f, 3151.5f, 0.f), Vec3(335.6f, 3149.5f, 0.f)}) { s.PutAt(Piece::LampLit, s.On(p.x, p.y), 0.f, {0.45f, 0.45f, 0.45f}, L(5)); }
	s.Put(Piece::Stall, 327.5f, 3143.f, 90.f, 0.f, 1.f, L(5)); s.Put(Piece::Sacks, 329.5f, 3140.4f, 10.f, 0.f, 1.2f, L(5));
	Here("ama", "Ama, seed-keeper", 331.f, 3141.5f, 90.f, 3, "I sleep on the seed rice. It is not soft. It is not meant to be.");

	// The levee: a book, a leak, a clay pit, and the one who has kept forty paces of it longer than anybody knows.
	Here("levee-clerk", "Ansa, levee clerk", 506.f, 2741.f, 300.f, 4, "Thirty-eight. Thirty-nine. Now I have to begin again.");
	s.Put(Piece::Pots, 586.5f, 2754.5f, 0.f, 0.f, 1.1f); s.Put(Piece::Gravel, 587.f, 2752.f, 0.f, 0.f, 2.6f); s.Put(Piece::Sacks, 589.f, 2756.f, 30.f);
	Item("clay-1", "a basket of clay", s.On(585.f, 2753.f), 0.f, "basket"); Item("clay-2", "a basket of wet clay", s.On(585.f, 2756.f), 60.f, "basket");
	Item("levee-leak", "the leak", s.On(569.4f, 2724.8f), 0.f, "table", 300.f);
	s.PutAt(Piece::WaterSheet, s.On(567.4f, 2723.5f, 0.05f), 20.f, {0.02f, 0.03f, 1.f}, L(2)); s.Put(Piece::Gravel, 569.f, 2724.f, 40.f, 0.f, 1.5f, L(2));
	Here("heron-ghost", "A man with wet sleeves", 566.6f, 2729.5f, 80.f, 23, "Mind the soft place. I have nearly done.");
	Item("heron-board", "the name board", Vec3(600.f * kM, 2731.f * kM, World::WaterAt(600.f * kM, 2731.f * kM) - 26.f), 0.f, "bundle", 330.f);
	s.PutAt(Piece::Slab, s.On(568.f, 2728.4f, 1.5f), 80.f, {0.5f, 0.2f, 0.16f}, L(6)); s.PutAt(Piece::Bollard, s.On(568.f, 2728.4f), 0.f, {0.6f, 0.6f, 1.8f}, L(6)); s.PutAt(Piece::LampLit, s.On(565.f, 2726.f), 0.f, {0.4f, 0.4f, 0.4f}, L(6));

	// The region's smith works at the head of the quay, under a roof of nets.
	s.Put(Piece::Furnace, 209.f, 2862.f, 180.f, 0.f, 0.3f); s.Put(Piece::NetRack, 212.f, 2859.f, 90.f); s.Put(Piece::Barrel, 206.4f, 2863.6f);
	Here("smith-delta", "Smith Wenna", 207.f, 2860.f, 260.f, 3, "Boat nails, eel hooks, and now and then something with a temper. Bring silver and salvage.");

	// Who waits at the end of the paper on the board, and who has a line over the water.
	s.Fight("delta-poacher", "Marten, poacher", 156.f, 2996.f, {Foe::Halberdier, Foe::Hound, Foe::Slinger}, 13.f);
	s.Put(Piece::Tent, 150.f, 3003.f, 120.f, 0.f, 0.5f); s.Put(Piece::NetRack, 160.f, 3003.f, 20.f); s.Put(Piece::Brazier, 154.f, 2999.f, 0.f, 0.f, 0.5f);
	Here("lieke", "Lieke, float maker", 173.f, 2844.5f, 20.f, 3, "I carve floats. The kingfisher sits on them and thinks he has caught something.");
	// One of two brothers. The other keeps the net pole on the far bank, and they have the river between them.
	Here("gijs", "Gijs of the near bank", 204.5f, 2959.f, 200.f, 2, "He is saying that it is my fault. Can you hear him? He is saying it very clearly.");
	s.Put(Piece::NetRack, 161.f, 2991.6f, 60.f);
	// A boundary stone at the foot of the terraces, with something scratched into it.
	s.Put(Piece::FieldStone, 323.f, 3125.f, 30.f, 0.f, 0.8f);
}
} // namespace ab
