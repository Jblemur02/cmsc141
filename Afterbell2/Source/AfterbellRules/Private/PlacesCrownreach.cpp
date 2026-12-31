#include "FarHands.h"

// Crownreach: what its chapter needs in the world. Who says and wants what is in QuestsCrownreach.cpp.
namespace ab
{
void PlacesCrownreach(World& w)
{
	const Region here = Region::Crownreach;
	Settler s(w, here, 5101u);
	const Layer post = LayerOf(here, 4), pardon = LayerOf(here, 5), bench = LayerOf(here, 6);
	const auto Lay = [&](const char* id, const char* name, const Vec3& at, const char* look, float reach = 0.f) { Thing& t = w.AddThing(ThingKind::Relic, id, name, here, at, 0.f, look); if (reach > 0.f) { t.reach = reach; } };

	// The first thing he can read, on the roof where he wakes. It points down the street, to the first person who knows him.
	s.Discovery("note-ribbon", "A blue ribbon on the gutter", Vec3(16.2f, -122.2f, 25.3f) * kM, "Courier's knot, courier's hand: \"Ren. If you can read this, you are awake. I am by the shrine wall, and I have a bet with your name on it. P.\"");

	// The box on the roof of the courier's hall, and what lies on top.
	Lay("hall-box", "Open the courier's box", Vec3(-172.f, -23.f, 16.39f) * kM, "box");
	Lay("hall-letter-1", "Read the letter to Sen", Vec3(-170.4f, -24.4f, 16.39f) * kM, "page");
	Lay("hall-letter-2", "Read the letter to the captain", Vec3(-172.f, -20.8f, 16.39f) * kM, "page");
	Lay("hall-letter-3", "Read the letter to nobody", Vec3(-174.2f, -23.6f, 16.39f) * kM, "page");

	// Where the seal can go: into the bag at Pell's feet, or into the gate book of the watch. Both men can still be spoken to while he makes up his mind.
	Lay("pell-bag", "Pell's bag", OnLand(-9.4f, -99.4f), "sack", 200.f);
	s.Put(Piece::Crate, 206.6f, -89.2f, 8.f, 0.f, 0.7f);
	Lay("gate-book", "The gate book", OnLand(206.6f, -89.2f, 0.71f), "ledger", 200.f);

	// Pell's side: a table where the letters are sorted, and a box on a post at every door that has asked for one.
	s.Put(Piece::StallBlue, -15.5f, -98.f, 90.f, 0.f, 1.f, post);
	s.Put(Piece::Sacks, -13.f, -96.4f, 20.f, 0.f, 1.f, post);
	s.Put(Piece::Sacks, -17.8f, -95.6f, 130.f, 0.f, 0.9f, post);
	s.Put(Piece::LampLit, -12.6f, -99.8f, 0.f, 0.f, 0.5f, post);
	for (const Vec3& at : {Vec3(-41.2f, -95.6f, 0.f), Vec3(3.4f, -69.4f, 0.f), Vec3(2.8f, 104.f, 0.f), Vec3(12.2f, 152.f, 0.f), Vec3(212.6f, -96.f, 0.f), Vec3(-40.8f, -30.f, 0.f), Vec3(-15.6f, 130.f, 0.f)})
	{
		s.PutAt(Piece::Bollard, OnLand(at.x, at.y), 0.f, {0.6f, 0.6f, 1.3f}, post);
		s.PutAt(Piece::Crate, OnLand(at.x, at.y, 0.98f), 0.f, {0.36f, 0.28f, 0.3f}, post);
		s.PutAt(Piece::Banner, OnLand(at.x, at.y, 1.3f), 0.f, {0.2f, 0.2f, 0.16f}, post);
	}
	// The captain's side: three men who have come home, and a light at the post they came home from.
	s.Person("joss", "Joss, of the market post", OnLand(3.2f, 43.f), 4, "Nineteen hours I slept. My mother counted.").yaw = 180.f;
	s.Person("holm", "Holm, of the watch", OnLand(213.4f, -88.6f), 4, "I was cold this morning. You have no idea how good that is.").yaw = 250.f;
	s.Person("varga", "Varga, of the watch", OnLand(206.6f, -95.4f), 4, "I still walk the round in my sleep. My wife steers me back.").yaw = 40.f;
	s.Put(Piece::LanternPost, 5.8f, 41.8f, 180.f, 0.f, 1.f, pardon);
	s.Put(Piece::LampLit, 3.f, 46.6f, 0.f, 0.f, 0.5f, pardon);
	s.Put(Piece::BrazierLit, 214.f, -92.6f, 0.f, 0.f, 0.4f, pardon);

	// Toma's bench in the market street, where everybody comes past on the way to the first bet and back from it.
	s.Put(Piece::StallBlue, 6.8f, -63.2f, 180.f);
	s.Person("toma", "Toma, seal-cutter", OnLand(4.4f, -58.4f), 2, "Press your thumb there. Softer.").yaw = 200.f;
	for (int i = 0; i < 3; ++i) { s.Put(Piece::Crate, 3.4f, -65.4f + 1.5f * static_cast<float>(i), 0.f, 0.f, 0.55f); }
	Lay("seal-chalk", "Hand him the chalk", OnLand(3.4f, -65.4f, 0.56f), "bowl", 170.f);
	Lay("seal-gouge", "Hand him the gouge", OnLand(3.4f, -63.9f, 0.56f), "bundle", 170.f);
	Lay("seal-needle", "Hand him the needle", OnLand(3.4f, -62.4f, 0.56f), "box", 170.f);
	s.Put(Piece::Crate, 6.6f, -58.8f, 10.f, 0.f, 0.5f, bench);
	s.Put(Piece::LampLit, 7.4f, -57.6f, 0.f, 0.f, 0.45f, bench);
	s.Discovery("note-childs-seal", "A child's seal on a cushion", OnLand(6.6f, -58.8f, 0.52f), "Four strokes, cut for a child, never fetched. Every morning three of them have gone smooth again. The fourth has a mistake in it, and stays.");
	// Doors that nobody is supposed to live behind: two in the lane south of the market street, and the tea house.
	Lay("false-seal-1", "Read the seal on the door", OnLand(-40.6f, -46.5f), "notice");
	Lay("false-seal-2", "Read the seal on the door", OnLand(-40.6f, 12.3f), "notice");
	Lay("false-seal-3", "Read the seal on the tea house", OnLand(-17.6f, 65.6f), "notice");
	s.Person("nao", "Nao, Toma's boy", OnLand(-15.6f, 61.5f), 5, "I can explain the onions.").yaw = 90.f;
	s.Fight("seal-watch", "The watch, counting smoke", -7.f, -4.f, {Foe::Watchman, Foe::Watchman}, 14.f);
}
} // namespace ab
