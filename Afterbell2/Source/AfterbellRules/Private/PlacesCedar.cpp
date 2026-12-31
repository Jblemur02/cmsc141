#include "FarHands.h"

// Cedar Vale: what its chapter needs in the world. Who says and wants what is in QuestsCedar.cpp.
namespace ab
{
void PlacesCedar(World& w)
{
	const Region here = Region::CedarVale;
	Settler s(w, here, 5201u);
	const Layer kept = LayerOf(here, 4), gone = LayerOf(here, 5), reeds = LayerOf(here, 6);
	const auto Lay = [&](const char* id, const char* name, const Vec3& at, const char* look, float reach = 0.f) { Thing& t = w.AddThing(ThingKind::Relic, id, name, here, at, 0.f, look); if (reach > 0.f) { t.reach = reach; } };

	// Where the spirit goes at night, and where it turns back. Nobody can hear the shrine bell from further out.
	Lay("turn-road", "Look at the frost on the road", OnLand(206.f, 770.f), "tracks");
	Lay("turn-north", "Look at the sandals", OnLand(318.f, 905.f), "tracks");
	Lay("turn-gates", "Look at the bowl on the path", OnLand(214.f, 950.f), "bowl");
	// The small bell beside the shrine, and the last gate before the wood.
	s.Put(Piece::BellFrame, 244.5f, 893.f, 90.f, 0.f, 0.38f);
	Lay("spirit-cord", "the spirit's cord", OnLand(253.6f, 889.8f), "bundle");
	Lay("cord-bell", "The small bell", OnLand(246.2f, 893.f), "table");
	Lay("cord-gate", "The last gate", OnLand(231.f, 933.4f), "table");
	// Kept: lamps along the shrine road, which it lights one after the other, and the one who walks it.
	for (const Vec3& at : {Vec3(240.6f, 872.f, 0.f), Vec3(236.6f, 846.f, 0.f), Vec3(223.6f, 817.f, 0.f), Vec3(220.f, 786.f, 0.f), Vec3(210.8f, 760.f, 0.f), Vec3(203.f, 750.f, 0.f)}) { s.Put(Piece::LampLit, at.x, at.y, 0.f, 0.f, 0.6f, kept); }
	s.Put(Piece::LanternPost, 208.4f, 746.f, 90.f, 0.f, 1.f, kept);
	// By day it stands beside the bell.
	s.Person("road-spirit", "The one who walks the road", OnLand(242.f, 895.6f), 1, "It has no eyes to speak of. It turns its face to your steps, and bows.");
	// Let go: pilgrims who have come to hear a bell ring by itself, with a kettle and somewhere to sit.
	s.Put(Piece::Stall, 282.f, 896.f, 200.f, 0.f, 1.f, gone);
	s.Put(Piece::BrazierLit, 277.f, 901.f, 0.f, 0.f, 0.4f, gone);
	s.Put(Piece::Sacks, 285.f, 901.f, 40.f, 0.f, 1.f, gone);
	s.Put(Piece::Sacks, 279.6f, 905.f, 100.f, 0.f, 0.8f, gone);
	s.Put(Piece::LampLit, 276.f, 896.f, 0.f, 0.f, 0.5f, gone);
	s.Person("fumi", "Fumi, who sells tea to pilgrims", OnLand(278.8f, 895.4f), 3, "Barley tea. It is mostly the kettle you are paying for.").yaw = 250.f;
	s.Person("wada", "Wada, pilgrim", OnLand(275.2f, 902.4f), 2, "Eleven nights I have been here. I have slept through nine of them.").yaw = 300.f;
	s.Fight("vale-shapes", "Shapes that stand and listen", 366.f, 930.f, {Foe::Veiled, Foe::Veiled}, 15.f);

	// Isko's three reeds: one by the road, one on the crown of the crag, and one between the gates.
	s.Person("isko", "Isko, with three reeds", OnLand(240.f, 902.f), 2, "Low, high, and the one between.").yaw = 290.f;
	const Vec3 low = OnLand(211.f, 800.f), high = Vec3(301.2f, 796.8f, 96.2f) * kM, mid = OnLand(240.f, 929.f);
	Lay("reed-low", "Set the low reed", low, "table"); Lay("reed-high", "Set the high reed", high, "table"); Lay("reed-mid", "Set the middle reed", mid, "table");
	for (const Vec3& at : {low, high, mid}) { s.PutAt(Piece::Withy, at + Vec3(0.f, 0.f, 20.f), 30.f, {0.5f, 0.5f, 0.7f}, reeds); s.PutAt(Piece::Reeds, at + Vec3(0.f, 60.f, 0.f), 80.f, {0.25f, 0.25f, 0.8f}, reeds); }

	// Where the other weapons of the Vale come from: the axe-smith by the woodcutters' huts, the ones she is owed by, a man with a stag's head, and a row of wooden hinds.
	s.Person("etta", "Etta, axe-smith", OnLand(246.f, 850.f), 3, "An axe is a debt. You owe it a tree.").yaw = 300.f;
	s.Put(Piece::Furnace, 240.4f, 850.6f, 90.f, 0.f, 0.22f); s.Put(Piece::Bollard, 244.f, 852.6f, 0.f, 0.f, 0.9f); s.Put(Piece::Barrel, 247.4f, 853.4f, 0.f, 0.f, 0.8f);
	s.Person("yuki", "Yuki, who beats the bushes", OnLand(296.4f, 901.6f), 3, "Do not shoot anything that looks back.").yaw = 40.f;
	for (const Vec3& at : {Vec3(312.f, 901.f, 0.f), Vec3(312.f, 909.f, 0.f), Vec3(327.f, 915.f, 0.f), Vec3(327.f, 925.f, 0.f)}) { s.PutAt(Piece::Bollard, OnLand(at.x, at.y), 0.f, {0.4f, 0.4f, 3.2f}); }
	s.Fight("tine-man", "The man in the stag's head", 110.f, 905.f, {Foe::Bulwark, Foe::Slinger, Foe::Slinger}, 15.f);
	s.Fight("debt-men", "Three men with a book", 264.f, 776.f, {Foe::Halberdier, Foe::Watchman, Foe::Watchman}, 12.f);
}
} // namespace ab
