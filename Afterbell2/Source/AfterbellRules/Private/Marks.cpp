// Places the elements work on, and the ones on the first shore.
#include "ab/World.h"

namespace ab
{
namespace
{
bool Wild(Piece p)
{
	return p == Piece::Cedar || p == Piece::CedarSmall || p == Piece::Maple || p == Piece::DeadTree || p == Piece::Rock || p == Piece::Boulder || p == Piece::SnowDrift || p == Piece::LanternPost || p == Piece::Fence;
}
} // namespace

std::string FieldId(Element e) { return std::string("field-") + GetElement(e).id; }
const char* FieldRule(Element e)
{
	switch (e)
	{
	case Element::Lightning: return "Look at a bronze head and cast. Have all three humming at once.";
	case Element::Fire: return "Light all three bowls. The first will not wait long for the last.";
	case Element::Frost: return "Freeze the ford, cross it, and come back dry.";
	case Element::Wind: return "Turn all three mills before the first runs down.";
	case Element::Water: return "Put out all three bowls. They catch again if they are given time.";
	case Element::Stone: return "Stand a wall on each plate. All three have to be down at once.";
	case Element::Wood: return "Look up. Draw all three roots down before the first climbs back.";
	case Element::Light: return "Carry the light to all three lenses while each still holds it.";
	default: return "";
	}
}
const char* FieldNote(const std::string& text) { for (int i = 0; i < kElements; ++i) { if (text == FieldId(static_cast<Element>(i))) { return FieldRule(static_cast<Element>(i)); } } return nullptr; }

Vec3 WorkMark::Heart() const
{
	const Vec3 d = YawDir(yaw);
	const auto Up = [&](float f, float z) { return pos + (d * f + Vec3(0.f, 0.f, z)) * size; };
	switch (kind)
	{
	case MarkKind::Brazier: return Up(0.f, 176.f);
	case MarkKind::Vines: return Up(0.f, 150.f);
	case MarkKind::Switch: return Up(0.f, 172.f);
	case MarkKind::Mill: return Up(250.f, 560.f);
	case MarkKind::Slab: return Up(0.f, 110.f);
	case MarkKind::Root: return Up(52.f, 470.f);
	case MarkKind::Lens: return Up(0.f, 172.f);
	case MarkKind::Raft: return Up(0.f, 20.f);
	default: return Up(0.f, 14.f);
	}
}

Fieldwork::Fieldwork(World& world, float x, float y, float facing, float size) : w(world), mid(x, y, World::Height(x * kM, y * kM)), yaw(facing), region(World::RegionAt(OnLand(x, y)))
{
	w.building = region;
	const Vec3 at = OnLand(x, y);
	w.items.erase(std::remove_if(w.items.begin(), w.items.end(), [&](const Placement& i) { return Wild(i.piece) && Dist2D(i.pos, at) < size * kM; }), w.items.end());
}
Vec3 Fieldwork::At(float f, float r, float up) const { const Vec3 p = mid + YawDir(yaw) * f + YawRight(yaw) * r; return OnLand(p.x, p.y, up); }
int Fieldwork::Put(Piece p, float f, float r, float turn, const Vec3& scale, float up) { return w.PutAt(p, At(f, r, up), Wrap180(yaw + turn), scale); }

WorkMark& Fieldwork::Add(MarkKind k, const std::string& id, const std::string& name, const std::string& works, float f, float r, float turn, float size)
{
	static constexpr Element by[kMarkKinds] = {Element::Fire, Element::Fire, Element::Lightning, Element::Frost, Element::Wind, Element::Water, Element::Stone, Element::Stone, Element::Wood, Element::Light};
	WorkMark m;
	m.id = id; m.name = name; m.kind = k; m.element = by[static_cast<int>(k)]; m.region = region; m.pos = At(f, r); m.yaw = Wrap180(yaw + turn); m.goal = m.pos; m.works = works; m.size = size;
	const Vec3 s(size, size, size);
	switch (k)
	{
	case MarkKind::Switch: w.PutAt(Piece::BronzeSwitch, m.pos, m.yaw, s); break;
	case MarkKind::Mill: w.PutAt(Piece::MillTower, m.pos, m.yaw, s); break;
	case MarkKind::Plate: w.PutAt(Piece::StonePlate, m.pos, m.yaw, s); break;
	case MarkKind::Root: w.PutAt(Piece::RootBank, m.pos, m.yaw, s); break;
	case MarkKind::Lens: w.PutAt(Piece::LensStand, m.pos, m.yaw, s); break;
	case MarkKind::Vines: case MarkKind::Slab: w.PutAt(Piece::GateFrame, m.pos, m.yaw, s); break;
	default: break;
	}
	w.marks.push_back(std::move(m));
	return w.marks.back();
}

Gatework& Fieldwork::Move(const std::string& id, Piece p, float f, float r, float turn, float rise, const std::string& says)
{
	Gatework v;
	v.id = id; v.piece = p; v.shut = At(f, r); v.open = v.shut + Vec3(0.f, 0.f, rise * kM); v.yaw = Wrap180(yaw + turn); v.says = says;
	w.works.push_back(std::move(v));
	return w.works.back();
}

void Fieldwork::Yard(float f, float r, float turn, float deep, const char* note, const char* title, const char* text)
{
	const float a = turn * kDeg, c = std::cos(a), s = std::sin(a);
	const auto In = [&](Piece p, float x, float y, float more, const Vec3& k = {1.f, 1.f, 1.f}) { Put(p, f + x * c - y * s, r + x * s + y * c, turn + more, k); };
	for (const float side : {-1.f, 1.f})
	{
		In(Piece::Wall, 0.f, side * 3.35f, 0.f, {1.f, 0.27f, 1.f});
		In(Piece::Wall, -deep * 0.5f, side * 4.4f, 90.f, {1.f, deep / 8.f, 1.f});
	}
	In(Piece::Wall, -deep, 0.f, 0.f, {1.f, 1.1f, 1.f});
	In(Piece::LanternPost, -deep + 1.f, 3.4f, 180.f, {0.8f, 0.8f, 0.8f}); In(Piece::Pots, -deep + 1.4f, -3.2f, 30.f); In(Piece::Sacks, -1.8f, 3.5f, 80.f);
	const float x = -deep + 2.6f;
	w.AddThing(ThingKind::Discovery, note, title, region, At(f + x * c, r + x * s), Wrap180(yaw + turn), text);
	w.AddThing(ThingKind::Supply, std::string(note) + "-herbs", "Healing herbs", region, At(f + (x + 1.f) * c + 2.6f * s, r + (x + 1.f) * s - 2.6f * c), 0.f);
}

void Fieldwork::Loft(float f, float r, float turn, const std::string& id, const std::string& says, const char* note, const char* title, const char* text)
{
	const Vec3 foot = At(f, r), ahead = YawDir(yaw + turn);
	w.PutAt(Piece::Loft, foot, Wrap180(yaw + turn));
	constexpr int kBlocks = 5;
	for (int i = 0; i < kBlocks; ++i)
	{
		// The highest stands against the rock, the lowest is a knee-high step.
		Gatework& v = Move(id, Piece::StoneStep, 0.f, 0.f, turn, 0.f, i ? std::string() : says);
		const Vec3 p = foot + ahead * (430.f + 168.f * static_cast<float>(kBlocks - 1 - i));
		v.shut = OnLand(p.x / kM, p.y / kM, -0.03f); v.open = Vec3(p.x, p.y, foot.z + 81.f * static_cast<float>(i + 1));
		v.scale = Vec3(0.54f, 0.72f, 2.4f); v.seconds = 1.6f + 0.35f * static_cast<float>(i);
	}
	const float top = foot.z + 488.f;
	const Vec3 a = foot - ahead * 130.f, b = a + YawRight(yaw + turn) * 170.f;
	w.AddThing(ThingKind::Discovery, note, title, region, {a.x, a.y, top}, Wrap180(yaw + turn), text);
	w.AddThing(ThingKind::Supply, std::string(note) + "-herbs", "Healing herbs", region, {b.x, b.y, top}, 0.f);
}

WorkMark& Fieldwork::Ford(const std::string& id, const std::string& name, float f, float r, float f2, float r2)
{
	const Vec3 a = At(f, r), b = At(f2, r2);
	const float along = DirYaw(b - a);
	for (const float side : {-1.f, 1.f}) { const Vec3 p = a + YawRight(along) * (side * 230.f), q = b + YawRight(along) * (side * 230.f); w.PutAt(Piece::FordPost, OnLand(p.x / kM, p.y / kM), along); w.PutAt(Piece::FordPost, OnLand(q.x / kM, q.y / kM), along); }
	WorkMark& m = Add(MarkKind::Ford, id, name, "", f, r);
	m.goal = b; m.yaw = along;
	return m;
}

void Fieldwork::Field(Element e, const std::string& name)
{
	const std::string id = FieldId(e);
	Put(Piece::FieldStone, 0.f, 0.f);
	w.AddThing(ThingKind::TrialStone, id, name, region, At(1.3f, 0.f), yaw, id);
	const auto Three = [&](MarkKind k, float near_, float far_, float side, float size)
	{
		for (int i = -1; i <= 1; ++i)
		{
			const float f = i == 0 ? far_ : near_, r = static_cast<float>(i) * side;
			WorkMark& m = Add(k, id + (i < 0 ? "-1" : i == 0 ? "-2" : "-3"), GetElement(e).name, "", f, r, std::atan2(-r, -f) / kDeg, size);
			m.field = id; m.element = e;
		}
	};
	switch (e)
	{
	case Element::Lightning: Three(MarkKind::Switch, 14.f, 19.f, 11.f, 1.f); break;
	case Element::Fire: case Element::Water: Three(MarkKind::Brazier, 9.f, 14.f, 9.f, 1.f); break;
	case Element::Wind: Three(MarkKind::Mill, 11.f, 17.f, 10.f, 0.45f); break;
	case Element::Stone: Three(MarkKind::Plate, 9.f, 14.f, 9.f, 1.f); break;
	case Element::Wood: Three(MarkKind::Root, 12.f, 17.f, 10.f, 0.62f); break;
	case Element::Light: Three(MarkKind::Lens, 8.f, 23.f, 16.f, 1.f); break;
	default: break;  // the ford is a mark of its own
	}
}

void Fieldwork::Source(Element e, const std::string& id, const std::string& name)
{
	static constexpr Piece by[kElements] = {Piece::BronzeSwitch, Piece::BrazierLit, Piece::FrostBasin, Piece::WindChimes, Piece::MillWheel, Piece::LiftStone, Piece::OrchardWell, Piece::LampTower};
	Put(by[static_cast<int>(e)], 0.f, 0.f);
	w.AddThing(ThingKind::Source, id, name, region, At(3.4f, 0.f), yaw, GetElement(e).id).reach = 300.f;
}

/** The first shore. Every one of these saves a climb or a walk, and none of them is the only way. */
void World::BuildMarks()
{
	// Fire: creepers over a gate on the Ash road, and two cold bowls in front of a shut one further up.
	{
		Fieldwork p(*this, 32.f, -476.f, 16.f, 12.f);
		p.Add(MarkKind::Vines, "vines-dyers", "Dry creepers", "", 4.f, 0.f);
		p.Yard(4.f, 0.f, 0.f, 8.5f, "note-dyers", "The dyers' tally", "Forty bolts of black for one week. The last line is in another hand: nobody left to wear it.");
	}
	{
		Fieldwork p(*this, 368.f, -1076.f, -169.f, 12.f);
		p.Put(Piece::GateFrame, 3.f, 0.f);
		p.Yard(3.f, 0.f, 0.f, 8.f, "note-slag", "A slag-breaker's prayer", "Light both, or neither. One lamp only shows the way in.");
		p.Move("gate-slag", Piece::Portcullis, 3.f, 0.f, 0.f, 2.9f, "Both bowls burn. The gate goes up.");
		p.Add(MarkKind::Brazier, "bowl-slag-left", "Cold bowl", "gate-slag", 6.f, -4.6f); p.Add(MarkKind::Brazier, "bowl-slag-right", "Cold bowl", "gate-slag", 6.f, 4.6f);
	}
	// Lightning: a gate on the harbor road, and a stair out of the ground below the Court.
	{
		Fieldwork p(*this, -556.f, 100.f, 77.f, 12.f);
		p.Put(Piece::GateFrame, 2.f, 0.f);
		p.Yard(2.f, 0.f, 0.f, 8.f, "note-toll", "Toll-house ledger", "Paid in full, says the last page, and then a list of eleven names. The ferryman's is one of them.");
		p.Move("gate-toll", Piece::Portcullis, 2.f, 0.f, 0.f, 2.9f, "The chain runs. The gate goes up.");
		p.Add(MarkKind::Switch, "switch-toll", "Bronze head", "gate-toll", 6.5f, -6.f, 180.f);
	}
	{
		Fieldwork p(*this, 908.f, 616.f, 61.f, 13.f);
		p.Loft(-4.f, 0.f, 0.f, "stair-rigger", "Five blocks of stone come up out of the turf.", "note-rigger", "The rigger's chalk", "Drawn on the paving: the whole Court, and one rope. Under it, holds if nobody looks down.");
		p.Add(MarkKind::Switch, "switch-rigger", "Bronze head", "stair-rigger", 3.f, -6.f, 0.f);
	}
	// Wind: a mill that winds up a gate in the White Crown, and one that lifts a stair at the harbor.
	{
		Fieldwork p(*this, 1508.f, -188.f, -162.f, 14.f);
		p.Put(Piece::GateFrame, 3.f, -4.6f);
		p.Yard(3.f, -4.6f, 0.f, 8.f, "note-flour", "Flour for the dead", "One sack a month is set aside for those who still come to table. It is always empty by the next.");
		p.Move("gate-flour", Piece::Portcullis, 3.f, -4.6f, 0.f, 2.9f, "The mill takes the weight. The gate goes up.");
		p.Add(MarkKind::Mill, "mill-flour", "Old mill", "gate-flour", -1.5f, 5.f);
	}
	{
		Fieldwork p(*this, -1288.f, 264.f, -17.f, 14.f);
		p.Loft(-4.f, -4.f, 0.f, "stair-net", "The mill turns the winch, and the stair comes up.", "note-net", "A net-mender's count", "Knots tied, 612. Fish, 9. She has added the nine again underneath, to be sure.");
		p.Add(MarkKind::Mill, "mill-net", "Old mill", "stair-net", -3.f, 5.6f);
	}
	// Frost: over the canal below the last bridge, and over the river above the pass.
	{
		Fieldwork p(*this, 70.f, 141.f, 0.f, 1.f);
		p.Ford("ford-canal", "Canal stair", -8.6f, 0.f, 8.6f, 0.f);
	}
	{
		Fieldwork p(*this, 360.f, 196.f, 90.f, 6.f);
		p.Ford("ford-river", "Upper ford", 0.f, 0.f, 54.f, 0.f);
		Fieldwork q(*this, 361.f, 252.f, 0.f, 9.f);
		q.Put(Piece::Skiff, 6.f, 2.f, 40.f); q.Put(Piece::Pots, 4.f, 3.4f);
		AddThing(ThingKind::Discovery, "note-ford", "Wave stone, far side", Region::Crownreach, q.At(3.4f, 1.f), 180.f, "Cut into the stone at three heights: grandfather, father, me. The river has not been told whose turn it is.");
		AddThing(ThingKind::Supply, "note-ford-herbs", "Healing herbs", Region::Crownreach, q.At(5.f, 5.2f), 0.f);
	}
	// The field trials.
	{ Fieldwork p(*this, -387.f, 71.f, -95.f, 27.f); p.Field(Element::Lightning, "Trial of the bronze heads"); }
	{ Fieldwork p(*this, 344.f, -144.f, -87.f, 22.f); p.Field(Element::Fire, "Trial of the three bowls"); }
	{ Fieldwork p(*this, 351.f, 188.f, 90.f, 4.f); p.Field(Element::Frost, "Trial of the ford"); }
	{ Fieldwork p(*this, 208.f, 880.f, 90.f, 24.f); p.Field(Element::Wind, "Trial of the mills"); }
}
} // namespace ab
