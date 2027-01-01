// Broken winches, shut posterns, torn crossings and the rest of what wants a tool. Two or three in most regions, on both shores.
#include "ab/Skills.h"
#include "ab/World.h"
#include <algorithm>

namespace ab
{
Ability SkillOf(CraftKind k)
{
	switch (k)
	{
	case CraftKind::Winch: return Ability::FieldKit;
	case CraftKind::Hinge: return Ability::OilFlask;
	case CraftKind::Crossing: return Ability::QuickSplice;
	case CraftKind::Stakes: return Ability::SpringWire;
	case CraftKind::Beacon: return Ability::DryPowder;
	case CraftKind::Wounded: return Ability::Splint;
	case CraftKind::Mirror: return Ability::MirrorPolish;
	case CraftKind::Plate: return Ability::Counterweight;
	case CraftKind::Bench: return Ability::Masterwork;
	default: return Ability::Count;
	}
}
float ToolSeconds(CraftKind k) { return k == CraftKind::Stakes ? 90.f : k == CraftKind::Mirror ? 14.f : k == CraftKind::Wounded ? 75.f : 0.f; }

namespace
{
struct Spot { float x, y, yaw; };
struct Span { float ax, ay, bx, by; };

Craftwork& Add(World& w, CraftKind k, const std::string& id, const char* name, const Vec3& pos, float yaw, float reach = 230.f)
{
	Craftwork c;
	c.id = id; c.name = name; c.kind = k; c.region = World::RegionAt(pos); c.pos = pos; c.goal = pos; c.yaw = Wrap180(yaw); c.reach = reach;
	w.crafts.push_back(std::move(c));
	return w.crafts.back();
}
std::string Id(const char* stem, int n) { return std::string(stem) + "-" + std::to_string(n + 1); }

/** Four walls with a gateway of three metres, and a box against the back one. Over the wall is the slow way in. */
void Pen(World& w, Fieldwork& p, float f, const std::string& id)
{
	constexpr float kDeep = 8.f;
	p.Put(Piece::GateFrame, f, 0.f);
	for (const float side : {-1.f, 1.f})
	{
		p.Put(Piece::Wall, f, side * 3.35f, 0.f, {1.f, 0.27f, 1.f});
		p.Put(Piece::Wall, f - kDeep * 0.5f, side * 4.4f, 90.f, {1.f, kDeep / 8.f, 1.f});
	}
	p.Put(Piece::Wall, f - kDeep, 0.f, 0.f, {1.f, 1.1f, 1.f});
	p.Put(Piece::LanternPost, f - kDeep + 1.f, 3.4f, 180.f, {0.8f, 0.8f, 0.8f}); p.Put(Piece::Barrel, f - kDeep + 1.1f, -3.4f);
	const Vec3 front = p.At(f, 0.f), back = p.At(f - kDeep + 1.3f, 0.f);
	Add(w, CraftKind::Box, "box-" + id, "Stores", back, DirYaw(front - back), 190.f);
}

void Winches(World& w)
{
	static constexpr Spot at[] = {{261.f, -58.f, -18.f}, {-70.f, -1042.f, 66.f}, {1318.f, -194.f, -85.f}, {-1044.f, 2992.f, 10.f}, {1000.f, 3620.f, 6.f}, {387.f, 5180.f, -17.f}};
	int n = 0;
	for (const Spot& s : at)
	{
		const std::string id = Id("winch", n++);
		Fieldwork p(w, s.x, s.y, s.yaw, 12.f);
		Pen(w, p, 1.f, id);
		p.Put(Piece::Winch, 4.2f, -4.6f, 90.f); p.Put(Piece::Bollard, 1.f, -4.9f, 0.f, {1.f, 1.f, 3.9f});
		Craftwork& c = Add(w, CraftKind::Winch, id, "Broken winch", p.At(4.2f, -4.6f), s.yaw, 265.f);
		c.leaf = Piece::Portcullis; c.shut = p.At(1.f, 0.f); c.open = c.shut + Vec3(0.f, 0.f, 290.f); c.leafYaw = s.yaw;
	}
}

/** A postern in a camp wall that stood whole before: the wall segment makes way for two short ends, a frame and a leaf on a hinge. */
void Hinges(World& w)
{
	static constexpr Spot at[] = {{275.1f, 595.2f, 0.f}, {-1306.1f, -20.7f, 0.f}, {-40.5f, -938.9f, 0.f}, {1451.8f, -479.7f, 0.f}, {-1568.3f, 3562.7f, 0.f}, {-1544.4f, 4414.4f, 0.f}, {1434.2f, 5428.5f, 0.f}};
	int n = 0;
	for (const Spot& s : at)
	{
		const std::string id = Id("postern", n++);
		const Vec3 near_ = OnLand(s.x, s.y);
		const auto wall = std::find_if(w.items.begin(), w.items.end(), [&near_](const Placement& i) { return i.piece == Piece::Wall && Dist2D(i.pos, near_) < 60.f; });
		if (wall == w.items.end()) { continue; }
		const Vec3 mid = wall->pos;
		const Outpost* camp = nullptr;
		for (const Outpost& o : w.outposts) { if (!camp || Dist2D(o.pos, mid) < Dist2D(camp->pos, mid)) { camp = &o; } }
		float yaw = wall->yaw;
		if (camp && Dot(Flat(mid - camp->pos), YawDir(yaw)) < 0.f) { yaw = Wrap180(yaw + 180.f); }
		w.items.erase(wall);
		const Vec3 right = YawRight(yaw);
		for (const float side : {-1.f, 1.f}) { w.PutAt(Piece::Wall, mid + right * (side * 322.f), yaw, {1.f, 0.21f, 1.f}); }
		w.PutAt(Piece::GateFrame, mid, yaw);
		Craftwork& c = Add(w, CraftKind::Hinge, id, "Rusty postern", mid, yaw, 240.f);
		// It swings inwards, and its hinge is a hand inside the frame.
		c.leaf = Piece::CrossingLeaf; c.size = Vec3(0.8f, 1.15f, 0.46f); c.shut = c.open = mid - right * 148.f; c.leafYaw = yaw; c.swing = 100.f; c.seconds = 1.9f;
	}
}

void Crossings(World& w)
{
	static constexpr Span at[] = {{953.f, -180.f, 963.2f, -121.9f}, {1391.8f, -59.f, 1447.2f, -38.8f}, {806.9f, -844.1f, 834.4f, -891.8f}, {177.8f, 3679.7f, 192.8f, 3705.7f}, {99.4f, 3790.1f, 120.1f, 3807.5f}, {-1021.2f, 4572.9f, -1016.5f, 4599.5f}, {121.4f, 4496.7f, 93.3f, 4486.4f}};
	int n = 0;
	for (const Span& s : at)
	{
		const Vec3 a = OnLand(s.ax, s.ay), b = OnLand(s.bx, s.by);
		const float yaw = DirYaw(b - a);
		for (const float end : {0.f, 1.f})
		{
			const Vec3 foot = end > 0.f ? b : a;
			for (const float side : {-1.f, 1.f}) { const Vec3 q = foot + YawRight(yaw) * (side * 105.f); w.PutAt(Piece::Bollard, OnLand(q.x / kM, q.y / kM), yaw, {1.1f, 1.1f, 1.6f}); }
		}
		Craftwork& c = Add(w, CraftKind::Crossing, Id("span", n++), "Torn crossing", a, yaw, 260.f);
		c.goal = b;
	}
}

void Stakes(World& w)
{
	static constexpr Spot at[] = {{-322.f, 88.f, 137.f}, {244.f, 711.f, 163.f}, {334.f, -999.f, -101.f}, {1457.f, -407.f, 89.f}, {392.f, 3201.f, 140.f}, {-1082.f, 3282.f, 170.f}, {-821.f, 4427.f, 72.f}, {1400.f, 3538.f, 175.f}, {-154.f, 5670.f, -164.f}};
	int n = 0;
	for (const Spot& s : at)
	{
		const Vec3 mid = OnLand(s.x, s.y);
		for (const float side : {-1.f, 1.f}) { const Vec3 q = mid + YawRight(s.yaw) * (side * kStakes); w.PutAt(Piece::Bollard, OnLand(q.x / kM, q.y / kM), s.yaw, {0.8f, 0.8f, 1.1f}); }
		Add(w, CraftKind::Stakes, Id("stakes", n++), "Two stakes", mid, s.yaw, 250.f);
	}
}

void Beacons(World& w)
{
	static constexpr Spot at[] = {{-1078.f, -226.f, -138.f}, {613.f, -966.f, -63.f}, {924.f, -114.f, -90.f}, {-1681.f, 3570.f, 43.f}, {-1218.f, 4564.f, -20.f}, {1702.f, 2989.f, -115.f}, {1628.f, 4379.f, 151.f}};
	int n = 0;
	for (const Spot& s : at)
	{
		const std::string id = Id("signal", n++);
		Fieldwork p(w, s.x, s.y, s.yaw, 7.f);
		p.Add(MarkKind::Brazier, id, "Soaked beacon", "", 0.f, 0.f, 0.f, 1.3f);
		p.Put(Piece::Sacks, -2.9f, 1.6f, 40.f); p.Put(Piece::Barrel, -2.8f, -1.4f); p.Put(Piece::Banner, -3.2f, 0.f, 0.f, {1.f, 1.f, 0.9f});
		Add(w, CraftKind::Beacon, "hands-" + id, "Soaked beacon", p.At(0.f, 0.f), s.yaw, 330.f).mark = id;
	}
}

void Travellers(World& w)
{
	struct Case { float x, y; Spot healer; const char* name; const char* says; };
	static const Case at[] = {
		{-1237.f, 180.f, {-1258.f, 119.f, 4.f}, "Healer Osk", "Bring me whoever lies along the salt road. I have the needles, but I am too old to carry anyone."},
		{984.f, 569.f, {1054.f, 518.f, -144.f}, "Healer Brid", "Rope burns, mostly. And falls. If you find one who can still stand with a splint, walk slowly."},
		{1373.f, -374.f, {1433.f, -301.f, -44.f}, "Healer Tove", "The cold does half my work for me. It keeps them from bleeding until somebody comes."},
		{338.f, 3320.f, {333.f, 3414.f, 173.f}, "Healer Sedge", "Wet feet kill more people here than eels do. Sit down if you are bleeding, and talk if you are not."},
		{-986.f, 2925.f, {-978.f, 2980.f, -168.f}, "Healer Amar", "There is shade here, and clean water. That is most of medicine."},
		{1127.f, 2990.f, {1178.f, 3055.f, -38.f}, "Healer Plum", "I set bones and I graft branches. It is the same knot."},
		{1435.f, 4116.f, {1482.f, 4150.f, 124.f}, "Healer Gull", "Salt in the wound is only a saying. I use vinegar."},
		{-154.f, 5076.f, {-185.f, 5158.f, 4.f}, "Healer Fenn", "Everyone who comes in here wants to know whether he has missed the boat. I tell them all no."}};
	int n = 0;
	for (const Case& s : at)
	{
		const std::string id = Id("hurt", n++);
		const Vec3 lies = OnLand(s.x, s.y);
		Fieldwork p(w, s.healer.x, s.healer.y, s.healer.yaw, 8.f);
		p.Put(Piece::Tent, -2.f, 0.f, 0.f, {0.62f, 0.62f, 0.72f}); p.Put(Piece::Barrel, 2.2f, 3.2f); p.Put(Piece::Torch, 2.4f, -3.2f);
		Thing& t = w.AddThing(ThingKind::Resident, "healer-" + std::to_string(n), s.name, World::RegionAt(lies), p.At(3.4f, 0.6f), s.healer.yaw, s.says);
		t.look = 2 + n % 4;
		Craftwork& c = Add(w, CraftKind::Wounded, id, "Wounded traveler", lies, DirYaw(t.pos - lies), 210.f);
		c.goal = t.pos;
	}
}

void Mirrors(World& w)
{
	static constexpr Spot at[] = {{223.f, 630.f, -163.f}, {-500.f, 98.f, 85.f}, {-1045.f, -338.f, 42.f}, {-1081.f, 3090.f, 26.f}, {1062.f, 3304.f, -170.f}, {-251.f, 5303.f, 23.f}};
	int n = 0;
	for (const Spot& s : at)
	{
		const std::string id = Id("eye", n++), gate = "gate-" + id;
		Fieldwork p(w, s.x, s.y, s.yaw, 12.f);
		Pen(w, p, -2.f, id);
		p.Move(gate, Piece::Portcullis, -2.f, 0.f, 0.f, 2.9f, "The bronze eye opens, and so does the gate.");
		p.Add(MarkKind::Lens, id, "Bronze eye", gate, -0.4f, 4.4f, 0.f);
		// The lamp stands across from the mirror, and the mirror throws its light wherever it is turned.
		const Vec3 dish = p.At(7.6f, -4.2f), lamp = p.At(8.4f, 4.6f), lens = p.At(-0.4f, 4.4f);
		const float faces = DirYaw(Norm(Flat(lamp - dish)) + Norm(Flat(lens - dish)));
		w.PutAt(Piece::SunDish, dish, faces); w.PutAt(Piece::LampLit, lamp, s.yaw);
		Craftwork& c = Add(w, CraftKind::Mirror, "hands-" + id, "Blind mirror", dish, faces, 260.f);
		c.goal = lamp; c.mark = id;
	}
}

void Plates(World& w)
{
	static constexpr Spot at[] = {{-902.f, 228.f, -100.f}, {105.f, -731.f, 27.f}, {615.f, 807.f, 59.f}, {127.f, 3925.f, -10.f}, {-1159.f, 4894.f, 113.f}, {1324.f, 4723.f, 177.f}};
	int n = 0;
	for (const Spot& s : at)
	{
		const std::string id = Id("plate", n++), gate = "gate-" + id;
		Fieldwork p(w, s.x, s.y, s.yaw, 12.f);
		Pen(w, p, -1.f, id);
		p.Move(gate, Piece::Portcullis, -1.f, 0.f, 0.f, 2.9f, "The plate stays down. The gate stays up.");
		p.Add(MarkKind::Plate, id, "Pressure plate", gate, 6.4f, -4.4f);
		Add(w, CraftKind::Plate, "hands-" + id, "Pressure plate", p.At(6.4f, -4.4f), s.yaw, 200.f).mark = id;
	}
}

void Benches(World& w)
{
	static constexpr Spot at[] = {{-256.f, 116.f, -98.f}, {431.f, -1118.f, 108.f}, {901.f, 652.f, 60.f}, {1454.f, -263.f, 83.f}, {125.f, 3864.f, 1.f}, {-1033.f, 3140.f, -153.f}, {1042.f, 4998.f, 29.f}};
	int n = 0;
	for (const Spot& s : at)
	{
		Fieldwork p(w, s.x, s.y, s.yaw, 6.f);
		p.Put(Piece::Stall, -0.8f, 0.f); p.Put(Piece::Crate, 1.9f, 0.f, 12.f, {0.9f, 1.3f, 0.8f}); p.Put(Piece::BrazierLit, 0.6f, 3.4f, 0.f, {0.42f, 0.42f, 0.55f}); p.Put(Piece::Barrel, 1.3f, -2.6f); p.Put(Piece::CrateStack, -1.9f, -3.3f, 20.f, {0.8f, 0.8f, 0.8f});
		Add(w, CraftKind::Bench, Id("bench", n++), "Field workshop", p.At(1.9f, 0.f), s.yaw, 230.f);
	}
}
} // namespace

void World::BuildCraft()
{
	Winches(*this);
	Hinges(*this);
	Crossings(*this);
	Stakes(*this);
	Beacons(*this);
	Travellers(*this);
	Mirrors(*this);
	Plates(*this);
	Benches(*this);
}
} // namespace ab
