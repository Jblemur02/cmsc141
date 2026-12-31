#include "ab/World.h"
#include <cmath>

// Short ways that ask for the right mount. Coordinates are metres, as in Layout.cpp. Everything here is laid over the finished
// map: it clears the trees in its way and leaves every road as it was.
namespace ab
{
namespace
{
/** Takes trees and loose rock off a strip between two points. */
void Fell(World& w, const Vec3& a, const Vec3& b, float wide)
{
	w.items.erase(std::remove_if(w.items.begin(), w.items.end(), [&](const Placement& p)
	{
		if (p.piece != Piece::Cedar && p.piece != Piece::CedarSmall && p.piece != Piece::Maple && p.piece != Piece::Rock && p.piece != Piece::Boulder && p.piece != Piece::DeadTree) { return false; }
		Vec3 on, at;
		return SegSeg(Flat(p.pos), Flat(p.pos), Flat(a), Flat(b), on, at) < (wide + (p.piece == Piece::Boulder ? 3.f : 0.f)) * kM;
	}), w.items.end());
}
/** A trunk from rim to rim, with clear ground at both ends and a stag's mark where it begins. `hi` is the higher end. */
void Trunk(World& w, const Vec3& hi, const Vec3& lo)
{
	const Vec3 d = Norm(Flat(hi - lo)), mid = (hi + lo) * 0.5f;
	Fell(w, hi + d * 1800.f, lo - d * 1800.f, 4.5f);
	w.PutAt(Piece::LongCedar, mid, DirYaw(d));
	for (const float s : {1.f, -1.f})
	{
		const Vec3 at = (s > 0.f ? hi : lo) + d * (s * 420.f) + YawRight(DirYaw(d)) * 330.f;
		w.PutAt(Piece::TrailMark, OnLand(at.x / kM, at.y / kM), DirYaw(d) + (s > 0.f ? 180.f : 0.f));
	}
}
void Log(World& w, float x, float y, float yaw) { Fell(w, OnLand(x, y) + YawRight(yaw) * 900.f, OnLand(x, y) - YawRight(yaw) * 900.f, 3.5f); w.Put(Piece::FallenTree, x, y, yaw, -0.06f); }

/** Shoals and mud end to end from `a` to `b`, with stakes along them. One letter per piece: s, m. */
void Bars(World& w, const Vec3& a, const Vec3& b, const char* kinds, float sway)
{
	const Vec3 d = Norm(Flat(b - a)), r = YawRight(DirYaw(d));
	float len = 0.f;
	int n = 0;
	for (const char* k = kinds; *k; ++k) { len += *k == 'm' ? 3000.f : 3400.f; ++n; }
	const float fit = Dist2D(a, b) / len;
	float at = 0.f;
	for (int i = 0; i < n; ++i)
	{
		const bool mud = kinds[i] == 'm';
		const float half = (mud ? 1500.f : 1700.f) * fit, side = sway * std::sin(kPi * (at + half) / Dist2D(a, b)) + (i % 2 ? 70.f : -70.f);
		const Vec3 c = a + d * (at + half) + r * side;
		w.PutAt(mud ? Piece::MudBank : Piece::Shoal, {c.x, c.y, mud ? 26.f : -42.f}, DirYaw(d) + (i % 2 ? 3.f : -3.f) + (i % 3 == 2 ? 180.f : 0.f), {fit * 1.06f, 1.f, 1.f});
		for (const float s : {-1.f, 1.f})
		{
			const Vec3 q = c + r * (s * (mud ? 700.f : 560.f)) + d * (s * half * 0.55f);
			for (const Layer l : {Layer::BeaconDark, Layer::BeaconLit}) { w.PutAt(l == Layer::BeaconLit ? Piece::WithyLit : Piece::Withy, {q.x, q.y, 0.f}, DirYaw(d) + 90.f * s + 25.f * static_cast<float>(i), {1.f, 1.f, 1.f}, l); }
		}
		at += half * 2.f;
	}
}
} // namespace

void World::BuildByways()
{
	// ---- Cedar Vale: a stag's ways ----
	building = Region::CedarVale;
	// The long trunk over the Court road, from the hound's wood to the yard on the other rim. Riders go round by the road.
	Trunk(*this, Vec3(518.f, 898.8f, 118.86f) * kM, Vec3(518.f, 837.4f, 116.94f) * kM);
	// The trunk over the shrine road, from the west rim to the mill wood.
	Trunk(*this, Vec3(172.6f, 744.f, 80.95f) * kM, Vec3(232.f, 753.7f, 79.05f) * kM);
	// Fallen trees lie across the straight line to both ends, on ground level enough for them to rest on.
	Log(*this, 118.f, 788.f, 166.f);
	Log(*this, 257.f, 706.f, 149.f);

	// The snare on the west rim, a few strides from that trunk.
	const Vec3 stag = OnLand(150.f, 742.f);
	const float turn = 260.f;
	Fell(*this, stag, stag, 11.f);
	PutAt(Piece::Snare, stag, turn, {1.f, 1.f, 1.f}, Layer::SnareSet);
	PutAt(Piece::SnareCut, stag, turn, {1.f, 1.f, 1.f}, Layer::SnareCut);
	AddThing(ThingKind::Discovery, "snare-stag", "", building, stag).reach = 0.f;
	for (int i = 0; i < 3; ++i)
	{
		const Vec3 peg = stag + YawDir(turn + 120.f * static_cast<float>(i) + 20.f) * 345.f;
		AddThing(ThingKind::Winch, "snare-rope-" + std::to_string(i + 1), "Cut the rope", building, OnLand(peg.x / kM, peg.y / kM)).reach = 190.f;
	}
	encounters.push_back({"snare-poachers", "Snare setters", building, OnLand(143.f, 735.f), 14.f * kM, {Foe::Slinger, Foe::Watchman, Foe::Hound}, {}, false});
	{
		Thing& t = AddThing(ThingKind::Resident, "woodward", "Corin, woodward", building, OnLand(228.f, 846.f), 150.f, "Snare setters on the west rim, above the shrine road. They have the shrine's stag in their ropes, saddle and all. He will pull until his neck breaks.");
		t.look = 4;
	}

	// ---- Drowned Harbor: a wolf's ways ----
	building = Region::DrownedHarbor;
	const Vec3 rock(-1202.f * kM, 470.f * kM, 150.f), town(-1199.f * kM, 353.f * kM, 0.f), east(-1100.f * kM, 565.5f * kM, 0.f);
	const Vec3 out = Norm(Flat(east - rock));
	Bars(*this, town, Vec3(rock.x, rock.y - 1330.f, 0.f), "sss", 260.f);
	Bars(*this, Flat(rock) + out * 1330.f, east, "ssms", -300.f);
	PutAt(Piece::Skerry, rock, 20.f);
	PutAt(Piece::Beacon, rock + Vec3(0.f, 0.f, -8.f), 200.f, {1.f, 1.f, 1.f}, Layer::BeaconDark);
	PutAt(Piece::BeaconLit, rock + Vec3(0.f, 0.f, -8.f), 200.f, {1.f, 1.f, 1.f}, Layer::BeaconLit);
	AddThing(ThingKind::Lamp, "beacon-fire", "Light the beacon", building, rock + Vec3(0.f, 0.f, -8.f) + YawDir(200.f + 245.f) * 150.f + Vec3(0.f, 0.f, 560.f), 0.f, "tide").reach = 210.f;
	AddThing(ThingKind::Discovery, "beacon-wolf", "", building, rock + YawDir(110.f) * 640.f).reach = 0.f;
	// From the salt pier straight across. It never drowns deeper than a wolf's chest.
	Bars(*this, Vec3(-977.6f, 317.f, 0.f) * kM, Vec3(-971.3f, 470.5f, 0.f) * kM, "ssmms", 320.f);

	Fell(*this, OnLand(-1238.f, 345.f), OnLand(-1238.f, 345.f), 6.f);
	Put(Piece::Skiff, -1238.f, 346.f, 70.f, 0.2f);
	Put(Piece::Barrel, -1234.6f, 344.6f, 0.f, 0.f, {0.7f, 0.7f, 0.7f});
	AddThing(ThingKind::Winch, "beacon-oil", "Take the lamp oil", building, OnLand(-1233.6f, 343.6f)).reach = 200.f;
	{
		Thing& t = AddThing(ThingKind::Resident, "beacon-keeper", "Hedda, keeper's widow", building, OnLand(-1194.f, 338.f), 90.f, "The light on the rock went out with my husband. His wolf will not come in. Bring oil, and wade out while the tide is low.");
		t.look = 3;
	}
	// What the far bank keeps: the reason to cross at all before the ferry runs.
	for (const auto& s : {Vec3(-1090.f, 566.f, 0.f), Vec3(-972.f, 477.f, 0.f)}) { AddThing(ThingKind::Supply, "supply-bank-" + std::to_string(s.x > -1000.f ? 2 : 1), "Healing herbs", building, OnLand(s.x, s.y)).reach = 190.f; }
	AddThing(ThingKind::Discovery, "note-far-bank", "A wall of tide marks", building, OnLand(-1031.f, 517.f), 0.f, "Cut into the rock, one line a year. The last keeper's hand is steady until the final line, which is above your head.").reach = 230.f;
	Put(Piece::TrailMark, -1099.f, 572.f, 223.f);
	Put(Piece::Pier, -1096.f, 553.f, 90.f, 0.f, {0.6f, 1.f, 1.f}, Layer::BeaconLit);
	items.back().pos.z = 150.f;
}
} // namespace ab
