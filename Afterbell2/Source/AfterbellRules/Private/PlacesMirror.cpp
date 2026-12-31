#include "FarHands.h"
#include "ab/Marks.h"

// What the Mirror Coast needs for its stories: the coast tower on the heights with a stair up to its lamp, a cliff gallery below the rim where the wreckers hid a third of its lens,
// two crews round one fire, a barber without a mirror, and three small mirrors that look at a door nobody built.
namespace ab
{
namespace
{
const Vec3 kTower(1604.f, 4720.f, 0.f);                   // metres

/** Where the cliff north of the tower has come down to a height, in metres. */
float Brink(float y, float z) { float x = 1650.f; while (x < 1700.f && World::Height(x * kM, y * kM) > z * kM) { x += 0.05f; } return x; }

/** Planks along the cliff, four metres below its edge: a landing, a stair cut into the rock, five walks and a shelf. Returns the shelf, where something can lie. */
Vec3 Gallery(Settler& s)
{
	// The landing lies flush with the grass, so that it can be left with both hands full.
	const float top = World::Height(1665.f * kM, 4712.7f * kM) / kM + 0.1f, deck = top - 4.04f;
	const auto Out = [&](float y, float z, float off) { return Vec3(Brink(y, z) + off, y, 0.f); };
	const Vec3 a = Out(4714.2f, deck + 0.6f, 1.05f), b = Out(4722.f, deck + 0.6f, 1.05f), d = Norm(b - a);
	s.PutAt(Piece::Slab, Vec3(a.x - 0.75f, a.y - 1.5f, top) * kM, DirYaw(d) - 90.f, {1.15f, 0.95f, 1.6f});
	s.PutAt(Piece::Slab, Vec3(a.x - 4.2f, a.y - 1.2f, top - 0.02f) * kM, DirYaw(d) - 90.f, {1.f, 0.95f, 1.6f});
	const Vec3 mid = a + d * 4.1f;
	s.PutAt(Piece::Stairs, Vec3(mid.x, mid.y, deck) * kM, DirYaw(d) + 180.f, {1.f, 0.4f, 1.f});
	Vec3 at = a + d * 8.05f;
	for (int i = 0; i < 4; ++i)
	{
		Vec3 to = Out(at.y + 7.4f, deck, 1.2f);
		// Carpenters do not like corners.
		const float turn = Clamp(Wrap180(DirYaw(to - at) - 90.f), -32.f, 14.f) + 90.f;
		to = at + YawDir(turn) * 7.7f;
		const Vec3 c = (at + to) * 0.5f;
		s.PutAt(Piece::CliffWalk, Vec3(c.x, c.y, deck - 0.02f * static_cast<float>(i % 2)) * kM, turn - 90.f, {1.f, 1.f, 1.f});
		at = to;
	}
	s.PutAt(Piece::Slab, Vec3(at.x - 0.5f, at.y + 1.3f, deck + 0.03f) * kM, 20.f, {0.95f, 0.95f, 1.6f});
	s.PutAt(Piece::CrateStack, Vec3(at.x - 1.3f, at.y + 2.4f, deck + 0.03f) * kM, 70.f, {0.7f, 0.7f, 0.7f});
	return Vec3(at.x - 0.2f, at.y + 1.0f, deck + 0.03f) * kM;
}
} // namespace

void PlacesMirror(World& w)
{
	const Region land = Region::MirrorCoast;
	Settler s(w, land, 9302u);
	const auto Relic = [&w, land](const char* id, const char* name, const Vec3& at, float yaw, const char* look) -> Thing& { return w.AddThing(ThingKind::Relic, id, name, land, at, yaw, look); };
	const Layer before = LayerOf(land, 0), lit = LayerOf(land, 4), harbor = LayerOf(land, 5), sea = LayerOf(land, 6), door = LayerOf(land, 7);

	// Two Crews. The tower on the heights, with a stair that a careful person can climb with both hands full.
	{ Fieldwork p(w, kTower.x, kTower.y, 180.f, 21.f); p.Source(Element::Light, "source-light", "The lamp on the heights"); }
	const Vec3 foot = OnLand(kTower.x, kTower.y), lamp = foot + Vec3(0.f, 0.f, 786.f);
	s.PutAt(Piece::Stairs, foot + Vec3(0.f, -14.2f * kM, -22.f), 90.f, {1.f, 0.42f, 1.f});
	s.PutAt(Piece::Stairs, foot + Vec3(0.f, -6.f * kM, 382.f), 90.f, {1.f, 0.42f, 1.f});
	s.PutAt(Piece::Quay, foot + Vec3(110.f, -6.2f * kM, 196.f), 0.f, {2.36f, 1.f, 1.f});
	Relic("lens-frame", "the frame of the lens", lamp, 0.f, "table").reach = 260.f;
	const Vec3 to[] = {YawDir(150.f) * 150.f, YawDir(330.f) * 150.f};
	for (const Vec3& q : to) { s.PutAt(Piece::Lamp, lamp + q, DirYaw(q), {0.26f, 0.26f, 0.26f}); }
	Relic("lamp-harbor", "The harbor lamp", lamp + to[0], 150.f, "table"); Relic("lamp-sea", "The sea lamp", lamp + to[1], 330.f, "table");
	s.PutAt(Piece::LampLit, lamp + to[0], 150.f, {0.28f, 0.28f, 0.28f}, harbor); s.PutAt(Piece::LampLit, lamp + to[1], 330.f, {0.28f, 0.28f, 0.28f}, sea);
	Relic("last-oil", "The last jar of oil", OnLand(1597.6f, 4722.6f), 0.f, "jar");
	s.Person("tower-keeper", "Astrid, light-keeper", OnLand(1597.f, 4718.6f), 3, "I kept it for twenty years, and I have never seen it from below.").yaw = 200.f;
	s.Person("tower-gull", "A gull with one leg", OnLand(1599.f, 4724.4f), 22, "It looks at your pockets, one after the other.").yaw = 250.f;
	// Until it is mended there is a scaffold, and somebody has shored up the door.
	s.Put(Piece::Scaffold, 1609.6f, 4722.f, 90.f, 0.f, 1.f, before); s.Put(Piece::CrateStack, 1607.f, 4727.f, 20.f, 0.f, 1.f, before); s.Put(Piece::LooseSlab, 1601.f, 4727.f, 60.f, 0.f, 1.3f, before);
	// One fire, and the two crews on either side of it.
	s.Put(Piece::BrazierLit, 1590.f, 4706.f, 0.f, 0.f, 0.42f);
	s.Put(Piece::Skiff, 1584.6f, 4699.6f, 70.f, 0.f, 0.9f); s.Put(Piece::Sacks, 1586.4f, 4703.f, 0.f, 0.f, 1.f); s.Put(Piece::Barrel, 1587.2f, 4711.4f, 0.f, 0.f, 0.8f);
	s.Person("skipper-bertil", "Bertil, skipper of the Anna", OnLand(1588.2f, 4702.2f), 1, "Nine days on this grass, and that woman's crew has the dry side of the cove.").yaw = 40.f;
	s.Person("ships-boy", "Arvid, ship's boy", OnLand(1586.6f, 4706.6f), 4, "I am twelve. I steered once.").yaw = 20.f;
	s.Person("skipper-jorunn", "Jorunn, skipper of the Anna", OnLand(1598.4f, 5329.6f), 2, "The Anna. No, the other Anna. There was one stencil in the village.").yaw = 220.f;
	s.Person("mate-tobin", "Tobin, mate", OnLand(1304.8f, 5195.8f), 0, "I count the water. It is not a gift. It is only boredom.").yaw = 300.f;
	s.Person("small-cook", "Bettina, cook of the small Anna", OnLand(1592.6f, 4711.4f), 3, "There were three Annas. We are the small one.").yaw = 220.f;
	Relic("lens-foot", "The foot of the lens", OnLand(1584.f, 4704.4f), 0.f, "bowl");
	s.Put(Piece::Skiff, 1589.6f, 4742.4f, 160.f, 0.f, 0.8f);
	Relic("lens-cap", "The cap of the lens", OnLand(1592.6f, 4739.6f), 0.f, "bowl");
	{ const Vec3 shelf = Gallery(s); Relic("lens-belt", "The belt of the lens", shelf, 0.f, "bowl"); }
	s.Fight("mirror-tower", "Wreckers who like it dark", 1612.f, 4694.f, {Foe::Watchman, Foe::Slinger, Foe::Halberdier, Foe::Watchman}, 14.f);
	// What stays: lamps along the road down to the Silver Docks, which the two crews keep. And one of two boats.
	for (const Vec2& p : {Vec2{1321.f, 5252.f}, Vec2{1321.6f, 5276.f}, Vec2{1326.f, 5304.f}, Vec2{1333.f, 5344.f}}) { s.Put(Piece::LanternPost, p.x, p.y, 200.f, 0.f, 1.f, lit); }
	s.Put(Piece::Skiff, 1352.f, 5434.f, 20.f, 0.f, 1.f, harbor); s.Put(Piece::Skiff, 1357.f, 5438.f, 30.f, 0.f, 1.f, harbor); s.Put(Piece::LampLit, 1350.f, 5438.f, 0.f, 0.f, 0.5f, harbor);
	s.Put(Piece::Skiff, 1601.f, 5336.6f, 250.f, 0.f, 0.72f, sea); s.Put(Piece::NetRack, 1596.f, 4696.6f, 80.f, 0.f, 0.8f, sea); s.Put(Piece::Pots, 1591.f, 4713.2f, 10.f, 0.f, 1.f, sea);

	// The Key Without a Door. Three mirrors of salt glass, small ones, on the plateau of the Dark Light.
	{
		struct Glass { const char* id; const char* name; float x, y, yaw; };
		for (const Glass& g : {Glass{"crank-west", "The crank of the west mirror", 1612.f, 5130.f, 70.f}, Glass{"crank-middle", "The crank of the middle mirror", 1636.f, 5148.f, 40.f}, Glass{"crank-door", "The crank of the mirror by the light", 1662.f, 5146.f, 60.f}})
		{
			s.Put(Piece::SaltMirror, g.x, g.y, g.yaw, 0.f, 0.5f);
			const Vec3 q = Vec3(g.x, g.y, 0.f) - YawDir(g.yaw) * 2.6f;
			Relic(g.id, g.name, OnLand(q.x, q.y), g.yaw, "wheel");
		}
		s.Person("sail-mender", "Sidonie, sailmaker", OnLand(1630.f, 5128.f), 5, "I sit with my back to it. It has never complained.").yaw = 200.f;
		s.Put(Piece::NetRack, 1627.f, 5131.f, 30.f, 0.f, 0.7f); s.Put(Piece::Sacks, 1631.6f, 5131.f, 0.f, 0.f, 1.f);
		Relic("light-key", "Something long in the wall", OnLand(1674.f, 5155.6f), 200.f, "stave");
		s.Put(Piece::LampLit, 1671.6f, 5153.6f, 0.f, 0.f, 0.5f, door); s.Put(Piece::WindChimes, 1632.f, 5140.f, 200.f, 0.f, 0.5f, door);
	}

	// A Close Shave. A chair by the crossing in Saltglass, three signs, and the place where a likeness has set up for itself.
	{
		const Vec3 chair = OnLand(1303.4f, 4852.f);
		s.PutAt(Piece::Crate, chair, 20.f, {0.6f, 0.6f, 0.5f}); s.Put(Piece::Barrel, 1305.f, 4853.6f, 0.f, 0.f, 0.7f); s.Put(Piece::Banner, 1306.f, 4850.6f, 200.f, 0.f, 0.5f);
		s.Person("barber", "Barnabas, barber", OnLand(1301.6f, 4853.2f), 0, "You could do with a trim. I could do with a face.").yaw = 220.f;
		Relic("barber-frame", "the empty frame", OnLand(1305.f, 4851.4f), 200.f, "table").reach = 220.f;
		Relic("shave-1", "Hair on the planks", OnLand(1268.f, 4893.f), 0.f, "sign");
		Relic("shave-2", "A towel, folded the wrong way round", OnLand(1246.f, 4930.f), 0.f, "sign");
		Relic("shave-3", "Footprints, left and right exchanged", OnLand(1228.f, 4960.f), 90.f, "tracks");
		s.Fight("mirror-barber", "The other Barnabas", 1212.f, 4984.f, {Foe::Copy, Foe::Husk, Foe::Husk}, 12.f);
		Relic("barber-mirror", "The barber's mirror", OnLand(1210.f, 4990.f), 0.f, "bundle");
	}

	// What the weapons of the coast need: a cove captain's camp, a gang with a very large needle, bottles on strings, and flags along the heights.
	s.Fight("mirror-foamfoot", "Sverre Foam-Foot", 1700.f, 4180.f, {Foe::Watchman, Foe::Slinger, Foe::Slinger}, 13.f);
	s.Put(Piece::Skiff, 1709.f, 4188.f, 40.f, 0.f, 0.9f); s.Put(Piece::BrazierLit, 1694.f, 4188.f, 0.f, 0.f, 0.4f); s.Put(Piece::CrateStack, 1708.f, 4172.f, 80.f, 0.f, 0.8f);
	s.Fight("mirror-needle", "People who sew up mouths of sacks", 1560.f, 4948.f, {Foe::Watchman, Foe::Halberdier, Foe::Slinger}, 12.f);
	s.Put(Piece::NetRack, 1567.f, 4954.f, 45.f, 0.f, 0.8f); s.Put(Piece::Sacks, 1566.f, 4943.f, 0.f, 0.f, 1.f);
	s.Person("bottle-man", "Wenzel, who picks up bottles", OnLand(1494.6f, 4721.6f), 3, "The sea brings them back. I only sort them.").yaw = 120.f;
	s.Put(Piece::Crate, 1492.6f, 4723.f, 10.f, 0.f, 0.8f); s.Put(Piece::Pots, 1492.8f, 4719.8f, 0.f, 0.f, 0.9f);
	s.Person("signal-keeper", "Hanneke, signal-keeper", OnLand(1601.f, 4637.f), 2, "Red flag, white flag, shirt. The shirt means supper.").yaw = 90.f;
	for (const Vec2& p : {Vec2{1569.f, 4661.f}, Vec2{1540.f, 4676.f}, Vec2{1514.f, 4659.f}, Vec2{1522.f, 4694.f}, Vec2{1546.f, 4700.f}, Vec2{1576.f, 4690.f}}) { s.Put(Piece::Banner, p.x, p.y + 3.f, 90.f, 0.f, 0.6f); }
}
} // namespace ab
