#include "FarHands.h"

// The Ochre Expanse: what its chapter needs in the world. Who says and wants what is in QuestsOchre.cpp.
namespace ab
{
void PlacesOchre(World& w)
{
	Settler s(w, Region::OchreExpanse, 3412u);
	const auto L = [](int k) { return LayerOf(Region::OchreExpanse, k); };
	const auto Here = [&](const char* id, const char* name, float x, float y, float yaw, int look, const char* text, std::vector<Vec3> path = {}) -> Thing& { Thing& t = s.Person(id, name, s.On(x, y), look, text, std::move(path)); t.yaw = yaw; return t; };
	const auto Item = [&](const char* id, const char* name, float x, float y, float yaw, const char* looks, float reach = 230.f) { w.AddThing(ThingKind::Relic, id, name, Region::OchreExpanse, s.On(x, y), yaw, looks).reach = reach; };

	// The bazaar: nine cups on a mat, and a kettle that has never been allowed to go cold.
	Here("zeynab", "Zeynab, who sets out cups", -1134.5f, 3459.f, 60.f, 3, "Nine cups. Do not step on Harun's.");
	s.PutAt(Piece::LooseSlab, s.On(-1131.f, 3458.6f, 0.02f), 0.f, {1.4f, 1.f, 0.4f});
	for (int i = 0; i < 9; ++i) { s.PutAt(Piece::Pots, s.On(-1132.2f + 1.2f * static_cast<float>(i % 3), 3457.4f + 0.9f * static_cast<float>(i / 3), 0.04f), 40.f * static_cast<float>(i), {0.22f, 0.22f, 0.22f}); }
	Here("idris", "Idris, elder of the bazaar", -1123.4f, 3468.f, 200.f, 2, "Hold out your bowl. No, both hands. It is hot, and it is the good bowl.");
	s.Put(Piece::BrazierLit, -1121.4f, 3467.f, 0.f, 0.f, 0.62f); s.Put(Piece::Pots, -1121.4f, 3465.2f, 60.f, 0.f, 1.1f); s.Put(Piece::Sacks, -1119.8f, 3466.4f, 10.f);
	// Her side of it: nine lamps round the well, and the prices on a board that anybody can read.
	for (int i = 0; i < 9; ++i) { const Vec3 d = YawDir(40.f * static_cast<float>(i) + 14.f); s.PutAt(Piece::LampLit, s.On(-1146.f + 5.4f * d.x, 3479.f + 5.4f * d.y), 0.f, {0.36f, 0.36f, 0.36f}, L(4)); }
	s.Put(Piece::Banner, -1139.5f, 3468.5f, 180.f, 0.f, 0.7f, L(4)); s.Put(Piece::CrateStack, -1136.f, 3470.2f, 20.f, 0.f, 0.8f, L(4));
	// His side of it: a second kettle, sacks to the shoulder, and light to queue by.
	s.Put(Piece::BrazierLit, -1125.6f, 3464.f, 0.f, 0.f, 0.62f, L(5)); s.Put(Piece::Pots, -1127.2f, 3463.4f, 100.f, 0.f, 1.1f, L(5));
	for (int i = 0; i < 4; ++i) { s.Put(Piece::Sacks, -1118.6f + 0.4f * static_cast<float>(i % 2), 3462.f + 1.4f * static_cast<float>(i), 50.f * static_cast<float>(i), 0.f, 1.3f, L(5)); s.PutAt(Piece::LampLit, s.On(-1129.f + 3.4f * static_cast<float>(i), 3471.8f), 0.f, {0.36f, 0.36f, 0.36f}, L(5)); }

	// The road is half shut with whatever was at hand. When the nine are accounted for, it is open, and there are carts on it again.
	s.Put(Piece::CrateStack, -1160.4f, 3449.6f, 30.f, 0.f, 1.f, L(0)); s.Put(Piece::Fence, -1163.6f, 3450.8f, 160.f, 0.f, 0.8f, L(0)); s.Put(Piece::Cart, -1147.5f, 3449.f, 68.f, 0.f, 1.f, L(0));
	for (const int k : {4, 5}) { s.Put(Piece::CoveredCart, -1156.f, 3441.4f, -70.f, 0.f, 1.f, L(k)); s.Put(Piece::CoveredCart, -1126.f, 3318.f, -60.f, 0.f, 1.f, L(k)); s.Put(Piece::LanternPost, -1159.5f, 3436.f, 0.f, 0.f, 1.f, L(k)); }
	{ const std::vector<Vec3> walk = {s.On(-1160.5f, 3425.f), s.On(-1163.f, 3396.f), s.On(-1158.f, 3367.f), s.On(-1163.f, 3396.f)}; Here("caravan-hand", "Caravan hand", walk[0].x / kM, walk[0].y / kM, 270.f, 1, "Mind the wheel.", walk); }
	{ const std::vector<Vec3> walk = {s.On(-1141.f, 3322.f), s.On(-1128.f, 3298.f), s.On(-1108.f, 3262.f), s.On(-1128.f, 3298.f)}; Here("caravan-boy", "Boy with a switch", walk[0].x / kM, walk[0].y / kM, 270.f, 5, "I am in charge of the last mule.", walk); }

	// Four masts lead out onto the salt. The drivers knotted something into the cloth of each before they followed it.
	const float mast[][2] = {{-1182.f, 3372.f}, {-1238.f, 3300.f}, {-1284.f, 3228.f}};
	for (int i = 0; i < 3; ++i) { char id[24]; std::snprintf(id, sizeof(id), "driver-flag-%d", i + 1); s.Put(Piece::WindMast, mast[i][0], mast[i][1], 0.f, 0.f, 0.9f); Item(id, i == 0 ? "The first flag" : i == 1 ? "The second flag" : "The third flag", mast[i][0] + 1.6f, mast[i][1] + 1.f, 0.f, "table", 260.f); }
	// The nine ended here. Their carts are up to the axles in salt, and somebody has been living out of them.
	s.Fight("ochre-nine", "Men who live out of nine carts", -1340.f, 3138.f, {Foe::Halberdier, Foe::Watchman, Foe::Slinger, Foe::Hound}, 14.f);
	const float cart[][3] = {{-1338.f, 3129.f, 20.f}, {-1346.f, 3131.f, 75.f}, {-1350.f, 3139.f, 120.f}, {-1345.f, 3147.f, 160.f}};
	for (const auto& c : cart) { s.Put(Piece::CoveredCart, c[0], c[1], c[2], -0.7f); s.Put(Piece::SaltHeap, c[0] - 1.8f, c[1] + 0.8f, c[2] + 40.f, -0.5f, 0.62f); }
	s.Put(Piece::Tent, -1352.f, 3130.f, 30.f, 0.f, 0.5f, L(1)); s.Put(Piece::BrazierLit, -1342.f, 3138.f, 0.f, 0.f, 0.6f, L(1));
	Item("nine-cart", "The lead cart", -1336.4f, 3130.8f, 0.f, "table", 300.f);
	// Home for a herd: open to the salt, shut everywhere else.
	for (int i = 0; i < 12; ++i) { const Vec3 d = YawDir(30.f * static_cast<float>(i)); if (Dot(d, Norm(Vec3(-115.f, -200.f, 0.f))) < 0.35f) { s.Put(Piece::Fence, -1215.f + 11.4f * d.x, 3360.f + 11.4f * d.y, 30.f * static_cast<float>(i), 0.f, 0.98f); } }
	s.Put(Piece::Pots, -1212.f, 3365.f, 0.f, 0.f, 1.4f); s.Put(Piece::Sacks, -1209.f, 3364.4f, 40.f);
	Item("drivers-ledger", "the drivers' ledger", -1203.f, 3364.f, 0.f, "ledger");

	// The first cart south, and the two bends where it is expected.
	Here("sefu", "Sefu, driver", -1149.5f, 3460.5f, 200.f, 1, "I can harness a mule in the dark. I have only ever done it in the dark.");
	s.Fight("first-cart-1", "Men who miss the old days", -1122.f, 3279.f, {Foe::Watchman, Foe::Watchman, Foe::Slinger}, 13.f);
	s.Fight("first-cart-2", "Their cousins", -1080.f, 3194.f, {Foe::Halberdier, Foe::Hound, Foe::Hound}, 13.f);

	// Where the road stops. She rode it for thirty years and never saw the end of it.
	Here("halima", "Halima, outrider", -1237.f, 3536.5f, 200.f, 4, "Thirty years on this road, and always turned round at the same stone.");
	struct Post { const char* id; const char* name; float x, y, k; };
	const Post posts[] = {{"mast-tall", "The tall mast", -1285.f, 3512.f, 1.15f}, {"mast-split", "The split mast", -1316.f, 3476.f, 0.8f}, {"mast-lean", "The leaning mast", -1346.f, 3446.f, 0.95f}};
	for (const Post& p : posts) { s.Put(Piece::WindMast, p.x, p.y, 0.f, 0.f, p.k); Item(p.id, p.name, p.x + 1.7f, p.y - 1.f, 0.f, "table", 260.f); s.PutAt(Piece::WindFlag, s.On(p.x + 0.2f, p.y, 5.6f), DirYaw(Vec3(-1388.f, 3422.f, 0.f) - Vec3(p.x, p.y, 0.f)), {0.42f, 0.7f, 0.7f}, L(7)); }
	for (int i = 0; i < 7; ++i) { const float t = static_cast<float>(i) / 6.f; s.Put(Piece::Gravel, -1290.f - 96.f * t, 3506.f - 82.f * t, 47.f * static_cast<float>(i), 0.02f, 1.5f); }
	s.Put(Piece::FieldStone, -1388.f, 3422.f, 40.f, 0.f, 1.1f); s.Put(Piece::Gravel, -1386.5f, 3423.4f, 0.f, 0.02f, 1.8f); s.Put(Piece::LooseSlab, -1386.f, 3420.6f, 200.f, 0.f, 0.8f);
	Item("road-lance", "a lance wrapped in blue cloth", -1385.f, 3423.f, 30.f, "bundle");

	// The rakers, their one basket, and a scale that belongs to somebody else.
	Here("maro", "Maro, salt raker", -1123.f, 3331.f, 250.f, 2, "Forty for him, one for us. Ask me what I think of forty.");
	Item("salt-1", "a basket made of salt", -1172.f, 3262.f, 0.f, "basket"); Item("salt-2", "another basket made of salt", -1168.f, 3266.f, 70.f, "basket");
	s.Put(Piece::StoneStep, -1126.f, 3337.f, 0.f, 0.5f, 0.6f); s.Put(Piece::Bollard, -1126.f, 3337.f, 0.f, 0.5f, 1.1f);
	Item("salt-scale", "the scale", -1124.6f, 3336.4f, 0.f, "table", 260.f);
	Item("weight-small", "The small stone", -1127.4f, 3338.8f, 0.f, "bowl"); Item("weight-big", "The big stone", -1128.4f, 3337.f, 0.f, "crate"); Item("weight-bread", "Half a loaf", -1127.6f, 3335.2f, 0.f, "basket");
	s.Put(Piece::StallBlue, -1115.5f, 3337.f, 180.f, 0.f, 1.f, L(6)); s.PutAt(Piece::LampLit, s.On(-1118.6f, 3334.6f), 0.f, {0.45f, 0.45f, 0.45f}, L(6)); s.Put(Piece::SaltHeap, -1113.f, 3341.f, 60.f, 0.f, 0.5f, L(6));

	// The region's smith has the forge at the north end of the bazaar.
	Here("smith-ochre", "Smith Nadira", -1108.f, 3516.f, 250.f, 3, "Brass, mostly. Iron gets thirsty out here. Bring silver and salvage.");

	// Whoever is wanted, and whoever has something that a smith wants.
	s.Fight("ochre-wolf", "Basma of the gray pack", -1420.f, 3050.f, {Foe::Halberdier, Foe::Hound, Foe::Hound, Foe::Hound}, 14.f);
	s.Put(Piece::Tent, -1427.f, 3056.f, 40.f, 0.f, 0.5f); s.Put(Piece::Brazier, -1419.f, 3055.f, 0.f, 0.f, 0.5f);
	s.Fight("ochre-brass", "People who did not pay for it", -1195.f, 3120.f, {Foe::Watchman, Foe::Slinger, Foe::Hound}, 12.f);
	s.Put(Piece::Tent, -1203.f, 3113.f, 60.f, 0.f, 0.5f); s.Put(Piece::CrateStack, -1191.f, 3113.6f, 20.f, 0.f, 0.7f);
	// The jars, and the man who hung them there. Under each lies what is left of the one before.
	Here("rafiq", "Rafiq, water seller", -1114.f, 3439.5f, 250.f, 1, "Listen. Tock. That one is full.");
	s.Put(Piece::Pots, -1116.4f, 3441.f, 30.f, 0.f, 1.2f);
	for (const Vec3& j : {Vec3(-1116.f, 3424.f, 0.f), Vec3(-1106.f, 3420.f, 0.f), Vec3(-1112.f, 3414.f, 0.f), Vec3(-1120.f, 3411.f, 0.f), Vec3(-1110.f, 3404.f, 0.f)}) { s.Put(Piece::Pots, j.x, j.y, j.y * 31.f, -0.1f, 0.6f); }
	// Shade for hire, and the three shifts that carry it about.
	Here("kaveh", "Kaveh, who rents out shade", -1075.f, 3504.5f, 40.f, 2, "Morning shade, noon shade, and the long one. Noon costs double.");
	s.Put(Piece::StallBlue, -1077.6f, 3502.6f, 220.f, 0.f, 0.9f);
	s.Fight("ochre-ring", "Kaveh's three shifts", -1070.f, 3514.f, {Foe::Watchman, Foe::Hound, Foe::Watchman, Foe::Slinger, Foe::Halberdier, Foe::Hound}, 14.f);
	s.Put(Piece::FieldStone, -1174.9f, 3402.8f, 60.f, 0.f, 0.8f);
}
} // namespace ab
