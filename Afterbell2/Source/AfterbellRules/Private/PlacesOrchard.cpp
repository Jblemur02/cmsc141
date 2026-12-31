#include "FarHands.h"
#include "ab/Marks.h"

// What the Orchard of Names needs for its stories: the well by the shrine, tablets on the roots over the market, a loom on Weavers' Row, a fan-maker's table,
// and three banks on the terraces whose roots want soil.
namespace ab
{
namespace
{
const Vec3 kRegister = Vec3(1311.f, 3587.f, 0.f);         // metres. Where the book lies, and where everybody comes at dusk
const Vec3 kGrove = Vec3(1345.f, 3607.f, 0.f);            // under the great tree

/** What grows and what glows. The first is there until the names are back, and the second from then on. */
void Healing(Settler& s)
{
	const Layer sick = LayerOf(Region::OrchardOfNames, 0), well = LayerOf(Region::OrchardOfNames, 4);
	struct Bed { float x, y, k; };
	for (const Bed& b : {Bed{1335.f, 3612.f, 0.9f}, Bed{1340.f, 3622.f, 0.8f}, Bed{1329.f, 3617.f, 0.7f}, Bed{1348.f, 3642.f, 0.9f}, Bed{1332.f, 3634.f, 0.8f}})
	{
		s.Put(Piece::DeadTree, b.x, b.y, 40.f * b.x, 0.f, b.k, sick);
		s.Put(Piece::FruitTree, b.x, b.y, 40.f * b.x, 0.f, b.k * 0.8f, well);
	}
	for (const Bed& b : {Bed{1341.f, 3611.f, 1.f}, Bed{1349.f, 3612.f, 0.9f}, Bed{1350.f, 3603.f, 1.1f}, Bed{1340.f, 3602.f, 0.8f}}) { s.Put(Piece::ThornHedge, b.x, b.y, 70.f * b.y, 0.f, b.k, sick); }
	for (const Bed& b : {Bed{1339.f, 3602.f, 1.f}, Bed{1350.f, 3602.f, 1.2f}, Bed{1342.f, 3613.f, 1.f}, Bed{1351.f, 3612.f, 1.1f}, Bed{1346.f, 3599.f, 0.9f}}) { s.Put(Piece::GrassTuft, b.x, b.y, 70.f * b.y, 0.f, b.k, well); }
	// Lamps for the reading, in a half ring about the book.
	for (const Bed& b : {Bed{1316.5f, 3584.f, 0.55f}, Bed{1315.8f, 3592.6f, 0.55f}, Bed{1305.4f, 3588.4f, 0.55f}, Bed{1308.6f, 3599.6f, 0.55f}}) { s.Put(Piece::LampLit, b.x, b.y, 0.f, 0.f, b.k, well); }
}
} // namespace

void PlacesOrchard(World& w)
{
	const Region land = Region::OrchardOfNames;
	Settler s(w, land, 9301u);
	const auto Relic = [&w, land](const char* id, const char* name, const Vec3& at, float yaw, const char* look) -> Thing& { return w.AddThing(ThingKind::Relic, id, name, land, at, yaw, look); };
	const auto Way = [&w](const char* id) { for (const Route& r : w.routes) { if (std::string(r.id) == id) { return r.way; } } return std::vector<Vec3>(7); };

	// Four hundred lines.
	{ Fieldwork well(w, 1304.f, 3594.f, 180.f, 5.f); well.Source(Element::Wood, "source-wood", "The well with a tree in it"); }
	s.PutAt(Piece::Crate, OnLand(kRegister.x, kRegister.y) + Vec3(0.f, 0.f, -4.f), 100.f, {0.7f, 1.3f, 0.82f});
	s.Person("register-keeper", "Brannoc, register keeper", OnLand(1312.2f, 3586.2f), 3, "Four hundred lines, and I can read three hundred and sixty of them.").yaw = 200.f;
	const std::vector<Vec3> roots = Way("trial-roots");
	const Vec3 up(0.f, 0.f, 4.f);
	Relic("tablet-loos", "Henrike Loos, cooper", roots[1] + up + YawDir(200.f) * 90.f, 20.f, "tablet");
	Relic("tablet-ferrer", "Old Ferrer, who kept bees", roots[2] + up + YawDir(290.f) * 90.f, 110.f, "tablet");
	Relic("tablet-kuiper", "Bas Kuiper, aged six", roots[3] + up + YawDir(200.f) * 90.f, 20.f, "tablet");
	Relic("tablet-oost", "Livia Oost, midwife", roots[5] + up + YawDir(20.f) * 90.f, 200.f, "tablet");
	Relic("tablet-dray", "Osric Dray, schoolmaster", Vec3(1139.f * kM, 3551.f * kM, 0.f) + Vec3(0.f, 0.f, 6833.f), 160.f, "tablet");
	Relic("tablet-graft", "The tablet with two names", OnLand(1353.f, 3615.5f), 200.f, "bundle");
	// The wax men, as they stand about in the market before anybody gives them a reason to move.
	const float stood[][3] = {{1296.f, 3566.f, 20.f}, {1289.f, 3581.f, 300.f}, {1287.f, 3557.f, 60.f}, {1286.5f, 3570.f, 45.f}};
	int n = 0;
	for (const auto& a : stood) { char id[12]; std::snprintf(id, sizeof(id), "wax-%d", ++n); Thing& t = s.Person(id, "Somebody made of wax", OnLand(a[0], a[1]), 23, "It is warm to the touch. It has your collar, nearly."); t.yaw = a[2]; }
	s.Fight("orchard-register", "Wax men round the register", 1290.f, 3560.f, {Foe::Husk, Foe::Copy, Foe::Husk, Foe::Husk}, 13.f);
	// The third house on the long avenue. A loom, and later a lamp.
	s.Put(Piece::NetRack, 1304.4f, 3640.f, 104.f, 0.f, 0.62f);
	s.Person("row-weaver", "Ilka Marren, weaver", OnLand(1306.6f, 3637.4f), 1, "Third house on the avenue. It was my mother's.").yaw = 20.f;
	s.Person("well-woman", "A woman at the well", OnLand(1308.4f, 3597.2f), 2, "There is still wax under my nails.").yaw = 240.f;
	{
		const Layer found = LayerOf(land, 5), stayed = LayerOf(land, 6);
		// Who was lost has the house and the loom. Who stayed keeps the well, with a name of her own over it.
		s.Put(Piece::LampLit, 1307.f, 3634.6f, 0.f, 0.f, 0.5f, found); s.Put(Piece::Pots, 1301.4f, 3598.4f, 30.f, 0.f, 0.8f, found); s.Put(Piece::CrateStack, 1303.2f, 3599.8f, 200.f, 0.f, 0.6f, found);
		// Who stayed has the house, and hangs her washing. Who was lost has planted a tree of her own by the great one.
		s.Put(Piece::LampLit, 1307.f, 3643.f, 0.f, 0.f, 0.5f, stayed); s.Put(Piece::PageLines, 1301.6f, 3633.f, 14.f, 0.f, 0.4f, stayed); s.Put(Piece::FruitTree, 1352.f, 3594.6f, 0.f, 0.f, 0.32f, stayed); s.Put(Piece::Fence, 1354.f, 3594.6f, 0.f, 0.f, 0.5f, stayed);
	}
	{ Thing& t = s.Person("bas-kuiper", "Bas Kuiper, seventeen", OnLand(1300.f, 3569.f), 4, "I was six on the tablet.", {OnLand(1300.f, 3569.f), OnLand(1291.f, 3578.f)}); t.yaw = 90.f; }
	s.Person("orchard-cat", "The cat of the register", OnLand(1313.4f, 3588.4f), 20, "It has a name. It is not telling.").yaw = 260.f;
	Healing(s);

	// The Last Fan: an old man, his table, and four leaves where a careful woman would hide them.
	{
		const Vec3 desk = OnLand(1280.6f, 3598.4f);
		s.PutAt(Piece::Crate, desk, 14.f, {1.1f, 2.6f, 0.74f});
		s.Person("fan-maker", "Fedor, fan-maker", desk + YawRight(14.f) * 340.f, 5, "Good day. Have we met?").yaw = 14.f;
		const char* const rib[][2] = {{"rib-bud", "The leaf in bud"}, {"rib-green", "The green leaf"}, {"rib-red", "The red leaf"}, {"rib-bare", "The bare leaf"}};
		int k = 0;
		// They lie as he put them down, which is in no order at all.
		for (const float side : {40.f, -100.f, 110.f, -30.f}) { Relic(rib[k][0], rib[k][1], desk + YawRight(14.f) * side + YawDir(14.f) * 62.f + Vec3(0.f, 0.f, 0.f), 14.f, "page").reach = 150.f; ++k; }
		Relic("leaf-bud", "A leaf in bud, pressed", OnLand(1150.5f, 3561.f), 0.f, "page");
		Relic("leaf-green", "A green leaf, pressed", OnLand(1200.5f, 3587.f), 40.f, "page");
		Relic("leaf-red", "A red leaf, pressed", OnLand(1225.f, 3193.5f), 80.f, "page");
		Relic("leaf-bare", "Only the veins of a leaf", OnLand(1510.f, 3151.f), 120.f, "page");
		const Layer fans = LayerOf(land, 7);
		for (const float side : {-190.f, 0.f, 190.f}) { const Vec3 p = desk + YawRight(14.f) * side + YawDir(194.f) * 230.f; s.PutAt(Piece::Banner, p, 14.f, {0.42f, 0.7f, 0.42f}, fans); }
	}

	// What the Deer Eat: name saplings on a terrace above the avenue, a pen at its end, and three deer with string between their teeth.
	{
		const Vec3 bed(1434.f, 3222.f, 0.f), pen(1490.f, 3180.f, 0.f);
		for (int i = 0; i < 14; ++i) { const float a = 25.7f * static_cast<float>(i), r = 6.f + 5.f * static_cast<float>(i % 3); s.Put(Piece::CedarSmall, bed.x + r * std::cos(a * kDeg), bed.y + r * std::sin(a * kDeg), a, 0.f, 0.14f + 0.03f * static_cast<float>(i % 4)); }
		for (int i = 0; i < 9; ++i) { const float a = 135.f + 30.f * static_cast<float>(i - 4) + 180.f; const Vec3 q = OnLand(pen.x + 9.4f * std::cos(a * kDeg), pen.y + 9.4f * std::sin(a * kDeg)); if (std::fabs(q.z - OnLand(pen.x, pen.y).z) < 120.f) { s.PutAt(Piece::Fence, q, a, {1.f, 0.8f, 1.f}); } }
		s.Person("sapling-boy", "Joost, who minds the saplings", OnLand(1427.f, 3214.f), 4, "Somebody has to. I am eleven.").yaw = 40.f;
		int k = 0;
		for (const auto& at : {Vec2{1488.f, 3183.f}, Vec2{1492.f, 3178.f}, Vec2{1489.f, 3176.f}}) { char id[16]; std::snprintf(id, sizeof(id), "pen-deer-%d", ++k); s.Person(id, "A deer", OnLand(at.x, at.y), 21, "It looks past you and goes on chewing."); }
		int b = 0;
		for (const auto& at : {Vec2{1428.f, 3229.f}, Vec2{1441.f, 3227.f}, Vec2{1437.f, 3213.f}}) { char id[16]; std::snprintf(id, sizeof(id), "string-bell-%d", ++b); Relic(id, "A string without a bell", OnLand(at.x, at.y), 0.f, "notice"); }
	}

	// Banks whose roots hang out of reach. They come down for the green thread, and for good soil.
	struct Bank { const char* id; const char* name; float x, y, yaw; };
	for (const Bank& b : {Bank{"root-terrace", "A root over the terrace", 1448.f, 3196.f, 200.f}, Bank{"root-avenue", "A root over the avenue", 1262.f, 3168.f, 150.f}, Bank{"root-garden", "A root below the Roof Garden", 1560.f, 3372.f, 180.f}, Bank{"root-school", "A root behind the school", 1120.f, 3575.f, 90.f}})
	{
		Fieldwork p(w, b.x, b.y, b.yaw, 7.f);
		p.Add(MarkKind::Root, b.id, b.name, "", 0.f, 0.f);
		const Vec3 top = p.At(-2.7f, 0.f);
		s.Herbs({top.x, top.y, p.At(0.f, 0.f).z + 622.f});
	}
	s.Discovery("note-terrace-count", "A tally on a flat stone", OnLand(1436.f, 3205.f), "Saplings planted: 14. Saplings eaten: 14. Planted again: 14. The last line is in a child's hand: I can do this longer than you.");

	// What the weapons of the region need: the pruner's clearing, a gang with somebody else's hinges, ten small bells, and a level place to defend a basket on.
	s.Fight("orchard-pruner", "The Night Pruner", 1597.f, 3132.f, {Foe::Halberdier, Foe::Hound, Foe::Hound}, 13.f);
	s.Put(Piece::BrazierLit, 1604.f, 3138.f, 0.f, 0.f, 0.4f); s.Put(Piece::DeadTree, 1606.f, 3130.f, 50.f, -1.6f, 0.5f); s.Put(Piece::CrateStack, 1602.f, 3142.f, 30.f, 0.f, 0.8f); s.Put(Piece::Tent, 1589.f, 3142.f, 220.f, 0.f, 0.8f);
	s.Fight("orchard-hinges", "People who collect doors", 1572.f, 3395.f, {Foe::Watchman, Foe::Bulwark, Foe::Slinger}, 13.f);
	s.Put(Piece::Cart, 1580.f, 3390.f, 60.f, 0.f, 1.f); s.Put(Piece::CrateStack, 1579.f, 3399.f, 10.f, 0.f, 0.8f);
	s.Put(Piece::NameTree, 1624.4f, 2958.8f, 200.f, 0.f, 1.1f);
	s.Person("hired-mourner", "Perpetua, hired mourner", OnLand(1553.f, 2927.4f), 5, "I weep for money. It is honest work.").yaw = 160.f;
	s.Put(Piece::Crate, 1551.6f, 2929.f, 20.f, 0.f, 0.7f); s.Put(Piece::WindChimes, 1549.6f, 2926.f, 90.f, 0.f, 0.5f);
	s.Fight("orchard-basket", "Pickers who want the last basket", 1672.f, 3142.f, {Foe::Husk, Foe::Husk, Foe::Hound, Foe::Watchman, Foe::Slinger, Foe::Halberdier}, 13.f);
	s.Person("plum-foreman", "Cornelis, foreman", OnLand(1657.4f, 3144.f), 0, "One basket. That is what is left of a harvest.").yaw = 340.f;
	s.Put(Piece::Sacks, 1655.4f, 3142.f, 0.f, 0.f, 1.f); s.Put(Piece::Crate, 1656.f, 3146.4f, 30.f, 0.f, 0.7f);
}
} // namespace ab
