// What his hands can do out in the world: mending, oiling, splicing, trip lines, beacons, splints, mirrors, weights and the field workshop.
#include "ab/Game.h"
#include "ab/Sound.h"

namespace ab
{
namespace
{
constexpr int kCraftKey = 960000, kBay = 32;      // loose pieces: 32 numbers for each place
constexpr float kLit = 0.5f, kFall = 0.7f, kLose = 9000.f;
float ToSeg(const Vec3& p, const Vec3& a, const Vec3& b) { Vec3 u, v; return SegSeg(p, p, a, b, u, v); }
const char* Bearing(const Vec3& d) { static const char* kNames[8] = {"north", "northeast", "east", "southeast", "south", "southwest", "west", "northwest"}; return kNames[static_cast<int>(std::floor((Wrap180(DirYaw(d)) + 360.f + 22.5f) / 45.f)) % 8]; }
std::string Asked(const std::string& id) { return "want-" + id; }
std::string Part(const std::string& id) { return "part-" + id; }
} // namespace

/** Short boards where it is steep: a step is never higher than a hand. */
int SpanPieces(const Craftwork& c) { return std::max(2, static_cast<int>(std::ceil(std::max(Dist2D(c.pos, c.goal) / 520.f, std::fabs(c.goal.z - c.pos.z) / 24.f)))); }
Vec3 SpanAt(const Craftwork& c, float k)
{
	Vec3 p = Mix(c.pos, c.goal, k);
	// It hangs a little, as rope does.
	p.z += 6.f - 34.f * std::sin(k * kPi);
	return p;
}

/** A recorded sound that already belongs to the game, heard from a place. */
void Game::CraftSound(const char* id, const Vec3& at, float volume) { events.push_back({Ev::PropHit, at, {}, FindSound(id), 0, volume, "place"}); }

/** Where the leaf of a gate stands, and how it is turned. */
Vec3 Game::LeafPos(size_t i, float& yaw) const
{
	const Craftwork& c = world->crafts[i];
	const float k = Smooth(0.f, 1.f, craft.works[i].open);
	yaw = Wrap180(c.leafYaw + c.swing * k);
	return Mix(c.shut, c.open, k);
}

void Game::CraftSolid(size_t i)
{
	const Craftwork& c = world->crafts[i];
	const int key = kCraftKey + static_cast<int>(i) * kBay;
	if (c.leaf != Piece::Count) { float yaw = 0.f; const Vec3 at = LeafPos(i, yaw); world->SetLoose(key, c.leaf, at, yaw, c.size); }
	if (c.kind == CraftKind::Crossing && craft.works[i].done)
	{
		const int n = SpanPieces(c);
		const float len = Dist2D(c.pos, c.goal) / static_cast<float>(n);
		for (int k = 0; k < n && k < kBay - 1; ++k) { world->SetLoose(key + 1 + k, Piece::Boardwalk, SpanAt(c, (static_cast<float>(k) + 0.5f) / static_cast<float>(n)), c.yaw, {(len + 16.f) / 800.f, 0.6f, 0.05f}); }
	}
}

/** Everything back to what the save says. */
void Game::CraftReset()
{
	craft = CraftRun();
	craft.works.assign(world->crafts.size(), {});
	for (size_t i = 0; i < world->crafts.size(); ++i)
	{
		const Craftwork& c = world->crafts[i];
		CraftRun::State& s = craft.works[i];
		s.at = c.pos;
		for (size_t m = 0; m < world->marks.size() && !c.mark.empty(); ++m) { if (world->marks[m].id == c.mark) { s.mark = static_cast<int>(m); } }
		if (s.mark >= 0) { const std::string& works = world->marks[static_cast<size_t>(s.mark)].works; for (size_t g = 0; g < world->works.size() && !works.empty(); ++g) { if (world->works[g].id == works) { s.gate = static_cast<int>(g); } } }
		s.done = prog.crafted.count(c.id) != 0;
		s.open = s.done ? 1.f : 0.f;
		CraftSolid(i);
	}
}
void Game::CraftRest()
{
	craft.wires = kWires;
	craft.polished.clear(); craft.beam = -1;
}

bool Game::CraftDone(size_t i) const
{
	const CraftRun::State& s = craft.works[i];
	return s.mark >= 0 ? marks.marks[static_cast<size_t>(s.mark)].on : s.done;
}

/** What he is told when he stands in front of it, and whether his hands can do anything about it. */
Prompt Game::CraftSays(size_t i) const
{
	const Craftwork& c = world->crafts[i];
	const CraftRun::State& s = craft.works[i];
	const bool can = book.Has(SkillOf(c.kind));
	const auto Yes = [i](const std::string& t) { return Prompt{Verb::Craft, static_cast<int>(i), t}; };
	const auto No = [i](const std::string& t) { return Prompt{Verb::Asleep, -1000 - static_cast<int>(i), t}; };
	if (c.kind == CraftKind::Bench)
	{
		const Weapon w = duel.hero.Current();
		if (!can) { return No("A field workshop. It wants a master's hands"); }
		if (!IsTrophy(w)) { return No("The workshop is for trophies. Take one in hand"); }
		const int next = (prog.mastery[static_cast<int>(w)].modifier + 1) % 3;
		return Yes(std::string(GetWeapon(w).name) + ": " + (next ? GetWeapon(w).mods[next - 1].name : "as it was won"));
	}
	if (c.kind != CraftKind::Stakes && CraftDone(i)) { return {}; }
	switch (c.kind)
	{
	case CraftKind::Winch:
		if (can || prog.crafted.count(Part(c.id))) { return Yes("Mend the winch"); }
		return No(prog.crafted.count(Asked(c.id)) ? "The pawl is snapped. A smith has another" : "The pawl is snapped. Measure it for a smith");
	case CraftKind::Hinge: return Yes(can ? "Oil the hinge and open it" : "Drag the postern open. The hinge will scream");
	case CraftKind::Crossing: return can ? Yes("Splice the rope") : No("The rope has parted. It wants a quick splice");
	case CraftKind::Stakes:
		if (s.left > 0.f) { return Yes(book.Has(Ability::Recast) ? "Take the trip line down" : "Cut the trip line. The wire is lost"); }
		if (!can) { return No("Two stakes, and nothing between them"); }
		return craft.wires > 0 ? Yes("Rig a trip line, " + std::to_string(craft.wires) + " left") : No("No wire left until the next rest");
	case CraftKind::Beacon: return can ? Yes("Light it with dry powder") : No("The wood is soaked. Fire or dry powder would do it");
	case CraftKind::Wounded:
		if (craft.walker == static_cast<int>(i)) { return {}; }
		return can ? Yes("Put a splint on the leg") : No("His leg is broken. He cannot walk without a splint");
	case CraftKind::Mirror:
		if (craft.beam == static_cast<int>(i)) { return {}; }
		if (!can) { return No("The mirror is blind with scratches"); }
		return craft.polished.count(static_cast<int>(i)) ? No("It has had its turn. After the next rest it takes a polish again") : Yes("Polish the mirror and turn it");
	case CraftKind::Plate: return can ? Yes("Leave a weighted pack on it") : No("It holds the gate for as long as someone stands on it");
	case CraftKind::Box: return Yes("Open the box");
	default: return {};
	}
}

void Game::CraftPrompt(float& best)
{
	if (Riding()) { return; }
	for (size_t i = 0; i < world->crafts.size(); ++i)
	{
		const Craftwork& c = world->crafts[i];
		Vec3 at = craft.works[i].at;
		if (std::fabs(at.x - stride.pos.x) > 7000.f || std::fabs(at.y - stride.pos.y) > 7000.f) { continue; }
		// A rope can be spliced from both ends, and a line taken down anywhere along it.
		if (c.kind == CraftKind::Crossing && Dist2D(c.goal, stride.pos) < Dist2D(c.pos, stride.pos)) { at = c.goal; }
		const float d = c.kind == CraftKind::Stakes ? ToSeg(Flat(stride.pos), Flat(c.pos - YawRight(c.yaw) * kStakes), Flat(c.pos + YawRight(c.yaw) * kStakes)) : Dist2D(at, stride.pos);
		if (d > c.reach || d >= best || std::fabs(at.z - stride.pos.z) > 260.f) { continue; }
		const Prompt p = CraftSays(i);
		if (p.verb == Verb::None) { continue; }
		// What he cannot do yet gives way to whatever he can.
		const float score = d + (p.verb == Verb::Asleep ? 300.f : 0.f);
		if (score >= best) { continue; }
		best = score; prompt = p;
	}
}

/** He has pressed the key in front of something for his hands. False when the prompt was about something else. */
bool Game::CraftUse()
{
	if (prompt.verb != Verb::Craft && (prompt.verb != Verb::Asleep || prompt.thing > -1000)) { return false; }
	const size_t i = static_cast<size_t>(prompt.verb == Verb::Craft ? prompt.thing : -1000 - prompt.thing);
	if (i >= world->crafts.size()) { return false; }
	const Craftwork& c = world->crafts[i];
	CraftRun::State& s = craft.works[i];
	if (prompt.verb == Verb::Asleep)
	{
		if (c.kind == CraftKind::Winch && prog.crafted.insert(Asked(c.id)).second) { Say(NoteKind::Toast, c.name, "Measured. A smith can file another pawl, and so can whoever keeps the chest at a shrine."); wantSave = true; }
		else { Say(NoteKind::Denied, c.name, prompt.text + "."); }
		return true;
	}
	const auto Finish = [&](int xp) { s.done = true; prog.crafted.insert(c.id); GiveXp(xp, c.name.c_str()); wantSave = true; };
	const Vec3 heart = c.pos + Vec3(0.f, 0.f, 90.f);
	switch (c.kind)
	{
	case CraftKind::Winch:
	{
		prog.crafted.erase(Asked(c.id)); prog.crafted.erase(Part(c.id));
		const int silver = RepairYield(30);
		prog.wardrobe.silver += silver;
		events.push_back({Ev::Worked, c.shut, YawDir(c.leafYaw), static_cast<int>(MarkKind::Switch), 2, c.seconds, ""});
		CraftSound("winch", heart, 0.9f);
		Say(NoteKind::Toast, "The winch turns again", "The gate goes up. Spare parts worth " + std::to_string(silver) + " silver.");
		Finish(60);
		break;
	}
	case CraftKind::Hinge:
	{
		const bool oiled = book.Has(Ability::OilFlask);
		CraftSound(oiled ? "latch" : "grind", heart, oiled ? 0.5f : 1.f);
		// Dry iron is heard all over the yard, and everybody comes to see who it was.
		if (!oiled) { duel.noises.push_back({c.pos, 4000.f, false, true}); events.push_back({Ev::Worked, c.shut, YawDir(c.leafYaw), static_cast<int>(MarkKind::Slab), 2, c.seconds, ""}); }
		Say(NoteKind::Toast, c.name, oiled ? "It opens, and nobody has heard it." : "It opens. The whole yard has heard it.");
		Finish(oiled ? 60 : 20);
		break;
	}
	case CraftKind::Crossing:
		events.push_back({Ev::Bound, heart, Flat(c.goal - c.pos) * 0.5f, 0, 0, 0.f, ""});
		CraftSound("string_deep", heart, 0.8f);
		Say(NoteKind::Toast, "The crossing holds", "It saves the long way round.");
		Finish(60);
		CraftSolid(i);
		break;
	case CraftKind::Stakes:
		if (s.left > 0.f)
		{
			s.left = 0.f;
			const bool back = book.Has(Ability::Recast);
			if (back) { craft.wires = std::min(craft.wires + 1, kWires); }
			CraftSound(back ? "string_pull" : "unbind", heart, 0.7f);
			Say(NoteKind::Toast, back ? "The wire is back in the pouch" : "The wire is cut", back ? std::to_string(craft.wires) + " trip lines left." : "It cannot be used again.");
			break;
		}
		--craft.wires;
		s.left = ToolTime(ToolSeconds(c.kind));
		events.push_back({Ev::Bound, c.pos - YawRight(c.yaw) * kStakes + Vec3(0.f, 0.f, 42.f), YawRight(c.yaw) * (2.f * kStakes), 0, 0, 0.f, ""});
		CraftSound("string_pull", heart, 0.9f);
		Say(NoteKind::Toast, "Trip line", "It stays taut for " + std::to_string(static_cast<int>(s.left + 0.5f)) + " seconds.");
		break;
	case CraftKind::Beacon:
		if (s.mark >= 0) { MarkDone(static_cast<size_t>(s.mark)); CraftSound("powder", heart, 0.8f); Say(NoteKind::Toast, "Map updated", "The country under the beacon is drawn."); }
		break;
	case CraftKind::Wounded:
		if (craft.walker >= 0) { craft.works[static_cast<size_t>(craft.walker)].at = craft.pos; }
		craft.walker = static_cast<int>(i); craft.splint = ToolTime(ToolSeconds(c.kind)); craft.warned = 0.f;
		craft.pos = s.at; craft.vel = {}; craft.yaw = DirYaw(stride.pos - s.at); craft.trail.clear();
		CraftSound("bind", s.at + Vec3(0.f, 0.f, 60.f), 0.8f);
		events.push_back({Ev::HealDone, s.at, {}, 0, 0, 0.f, ""});
		Say(NoteKind::Toast, "The splint holds", "He can walk for " + std::to_string(static_cast<int>(craft.splint + 0.5f)) + " seconds. The healer is " + std::to_string(static_cast<int>(Dist2D(s.at, c.goal) / 100.f)) + " meters " + Bearing(c.goal - s.at) + ".");
		break;
	case CraftKind::Mirror:
		craft.polished.insert(static_cast<int>(i));
		craft.beam = static_cast<int>(i); craft.shine = ToolTime(ToolSeconds(c.kind)); craft.lit = 0.f;
		CraftSound("lens", heart, 0.8f);
		Say(NoteKind::Toast, "The mirror is clear", "The light goes where Ren looks, for " + std::to_string(static_cast<int>(craft.shine + 0.5f)) + " seconds.");
		break;
	case CraftKind::Plate:
		if (s.mark >= 0) { prog.crafted.insert(c.id); MarkDone(static_cast<size_t>(s.mark)); }
		break;
	case CraftKind::Box:
	{
		const int silver = 60 + static_cast<int>(40.f * Hash2(static_cast<int>(c.pos.x / 100.f), static_cast<int>(c.pos.y / 100.f), 77u)), scrap = SalvageYield(6);
		prog.wardrobe.silver += silver; prog.wardrobe.salvage = std::min(prog.wardrobe.salvage + scrap, 99999);
		CraftSound("latch", heart, 0.9f);
		Say(NoteKind::Reward, "Stores", std::to_string(silver) + " silver and " + std::to_string(scrap) + " salvage.");
		Finish(20);
		break;
	}
	case CraftKind::Bench:
	{
		const Weapon w = duel.hero.Current();
		Mastery& m = prog.mastery[static_cast<int>(w)];
		// The bench holds one trophy that is not mastered yet. The one before it goes back to what it was.
		if (prog.master != w && prog.master != Weapon::Count && !prog.mastery[static_cast<int>(prog.master)].Done(prog.master)) { prog.mastery[static_cast<int>(prog.master)].modifier = 0; }
		m.modifier = (m.modifier + 1) % 3;
		prog.master = m.modifier ? w : Weapon::Count;
		ApplyLoadout();
		CraftSound("winding", heart, 0.7f);
		events.push_back({Ev::Infuse, heart, {}, 1, 0, 0.f, ""});
		if (m.modifier) { const Modifier& k = GetWeapon(w).mods[m.modifier - 1]; Say(NoteKind::Toast, std::string(GetWeapon(w).name) + ", " + k.name, std::string(k.text) + "."); }
		else { Say(NoteKind::Toast, GetWeapon(w).name, "It is as it was won."); }
		wantSave = true;
		break;
	}
	default: break;
	}
	return true;
}

/** The light from a polished mirror goes where he looks. */
void Game::CraftBeam(float dt)
{
	if (craft.beam < 0) { return; }
	const Craftwork& c = world->crafts[static_cast<size_t>(craft.beam)];
	const CraftRun::State& s = craft.works[static_cast<size_t>(craft.beam)];
	craft.shine -= dt;
	if (craft.shine <= 0.f || Dist2D(stride.pos, c.pos) > 2600.f)
	{
		const bool open = CraftDone(static_cast<size_t>(craft.beam));
		craft.beam = -1;
		if (!open) { CraftSound("fades", c.pos + Vec3(0.f, 0.f, 120.f), 0.7f); Say(NoteKind::Toast, "The mirror clouds over", "It takes a polish again after the next rest."); }
		return;
	}
	const float yaw = lens.yaw, pitch = lens.pitch * kDeg;
	const Vec3 look = YawDir(yaw) * std::cos(pitch) + Vec3(0.f, 0.f, std::sin(pitch));
	const Vec3 from = lens.eye + look * std::max(0.f, Dot(stride.pos + Vec3(0.f, 0.f, 120.f) - lens.eye, look));
	const RayHit seen = probe->Ray(from, from + look * 6000.f);
	const Vec3 want = seen.hit ? seen.pos : from + look * 6000.f;
	const Vec3 heart = c.pos + Vec3(0.f, 0.f, 150.f), way = Norm(want - heart, YawDir(c.yaw));
	craft.from = heart + way * 140.f;
	const RayHit hit = probe->Ray(craft.from, craft.from + way * 6000.f);
	craft.spot = hit.hit ? hit.pos : craft.from + way * 6000.f;
	if (s.mark < 0 || CraftDone(static_cast<size_t>(craft.beam))) { return; }
	const bool on = ToSeg(world->marks[static_cast<size_t>(s.mark)].Heart(), craft.from, craft.spot) < 75.f;
	craft.lit = on ? craft.lit + dt : std::max(0.f, craft.lit - 2.f * dt);
	if (craft.lit < kLit) { return; }
	MarkDone(static_cast<size_t>(s.mark));
	craft.shine = std::min(craft.shine, 2.5f);
}

/** The traveller with the splint walks where Ren has walked. */
void Game::CraftWalk(float dt)
{
	if (craft.walker < 0) { return; }
	const size_t i = static_cast<size_t>(craft.walker);
	const Craftwork& c = world->crafts[i];
	CraftRun::State& s = craft.works[i];
	const auto Sits = [&](const char* why) { s.at = craft.pos; craft.walker = -1; craft.vel = {}; Say(NoteKind::Toast, "He has to sit down", why); };
	if (Dist2D(craft.pos, stride.pos) > kLose) { Sits("Ren was too far ahead. He waits where he is."); return; }
	craft.splint -= dt;
	if (craft.splint <= 0.f) { CraftSound("unbind", craft.pos, 0.7f); Sits("The splint has worked loose. Another one would hold again."); return; }
	if (craft.splint < 20.f && craft.warned <= 0.f) { craft.warned = 1.f; Say(NoteKind::Hint, "The splint is working loose", "He can walk for twenty seconds more."); }
	if (stride.grounded && !duel.InFight() && (craft.trail.empty() || Dist2D(craft.trail.back(), stride.pos) > 90.f)) { craft.trail.push_back(stride.pos); }
	Vec3 want = {};
	if (Dist2D(craft.pos, c.goal) < 900.f) { want = c.goal; craft.trail.clear(); }
	else
	{
		while (!craft.trail.empty() && Dist2D(craft.trail.front(), craft.pos) < 60.f) { craft.trail.erase(craft.trail.begin()); }
		if (!craft.trail.empty() && Dist2D(craft.pos, stride.pos) > 190.f) { want = craft.trail.front(); }
	}
	const bool walks = (want.x != 0.f || want.y != 0.f) && !duel.InFight();
	const float pace = walks ? (Dist2D(craft.pos, stride.pos) > 700.f ? 430.f : 320.f) : 0.f;
	const Vec3 way = Flat(want - craft.pos);
	craft.vel = walks ? Norm(way) * pace : Vec3();
	if (walks)
	{
		craft.pos += Norm(way) * std::min(pace * dt, Len2D(way));
		craft.yaw = DirYaw(way);
		const float z = probe->Ground(craft.pos + Vec3(0.f, 0.f, 120.f), 500.f);
		if (z > -1e8f) { craft.pos.z = z; }
	}
	if (Dist2D(craft.pos, c.goal) > 230.f) { return; }
	s.done = true; craft.walker = -1;
	prog.crafted.insert(c.id);
	const int silver = RepairYield(70);
	prog.wardrobe.silver += silver;
	CraftSound("found", craft.pos, 0.8f);
	Say(NoteKind::Reward, "He has reached the healer", "He pays with what he has: " + std::to_string(silver) + " silver.");
	GiveXp(100, c.name.c_str());
	wantSave = true;
}

void Game::CraftTick(float dt)
{
	const bool smith = !prog.crafted.empty() && std::any_of(prog.crafted.begin(), prog.crafted.end(), [](const std::string& s) { return s.rfind("want-", 0) == 0; }) && AtSmith();
	float close = 1000.f;
	int near_ = -1;
	for (size_t i = 0; i < world->crafts.size(); ++i)
	{
		const Craftwork& c = world->crafts[i];
		CraftRun::State& s = craft.works[i];
		if (smith && prog.crafted.erase(Asked(c.id)) != 0) { prog.crafted.insert(Part(c.id)); Say(NoteKind::Toast, "A new pawl", std::string("It fits the broken winch. ") + GetRegion(c.region).name + " is where it stands."); wantSave = true; }
		if (s.done && s.open < 1.f && c.leaf != Piece::Count) { s.open = std::min(1.f, s.open + dt / c.seconds); CraftSolid(i); }
		if (std::fabs(c.pos.x - stride.pos.x) > 9000.f || std::fabs(c.pos.y - stride.pos.y) > 9000.f) { if (s.left > 0.f) { s.left = std::max(0.f, s.left - dt); } continue; }
		const float d = Dist(s.at, stride.pos);
		if (d < close && c.kind != CraftKind::Box && c.mark.empty() && !CraftDone(i)) { close = d; near_ = static_cast<int>(i); }
		if (c.kind == CraftKind::Stakes && s.left > 0.f) { CraftLine(i, dt); }
		if (c.kind == CraftKind::Plate && s.gate >= 0 && !CraftDone(i))
		{
			// The gate is up for as long as he stands there, and falls faster than anybody runs.
			const WorkMark& m = world->marks[static_cast<size_t>(s.mark)];
			const bool on = stride.grounded && Dist2D(stride.pos, m.pos) < 150.f * m.size && std::fabs(stride.pos.z - m.pos.z) < 70.f;
			const Gatework& gate = world->works[static_cast<size_t>(s.gate)];
			float& k = marks.works[static_cast<size_t>(s.gate)];
			const bool under = Dist2D(stride.pos, gate.shut) < 130.f;
			if (on != s.held) { s.held = on; CraftSound("plate", m.pos, on ? 0.8f : 0.5f); CraftSound("grind", gate.shut, on ? 0.7f : 0.9f); }
			if (on) { k = std::min(1.f, k + dt / std::max(gate.seconds, 0.1f)); }
			else if (!under) { k = std::max(0.f, k - dt / kFall); }
		}
	}
	CraftBeam(dt);
	CraftWalk(dt);
	// The people of this: those who lie by the road, and the one who walks.
	for (size_t i = 0; i < world->crafts.size(); ++i)
	{
		const Craftwork& c = world->crafts[i];
		if (c.kind != CraftKind::Wounded || craft.works[i].done || Dist2D(craft.works[i].at, stride.pos) > 9000.f) { continue; }
		const bool walks = craft.walker == static_cast<int>(i);
		Extra e;
		e.key = 20000 + static_cast<int>(i); e.look = static_cast<Look>(static_cast<int>(Look::Town0) + static_cast<int>(i) % 4); e.pos = walks ? craft.pos : craft.works[i].at; e.vel = walks ? craft.vel : Vec3(); e.yaw = walks ? craft.yaw : c.yaw; e.low = !walks;
		extras.push_back(e);
	}
	// Said once for each kind in a sitting, when there is time to read it.
	if (near_ < 0 || duel.InFight() || trial.On() || !hinting) { return; }
	const Craftwork& c = world->crafts[static_cast<size_t>(near_)];
	const uint32_t bit = 1u << static_cast<int>(c.kind);
	if (craft.told & bit) { return; }
	craft.told |= bit;
	const Ability by = SkillOf(c.kind);
	static const char* can[kCraftKinds] = {"Ren can mend it here.", "With oil on the hinge nobody hears it open.", "Ren can splice it from either end.", "A trip line brings down the first one who runs into it.", "", "A splint gets him to the healer.", "", "", "One trophy can be given another edge here.", ""};
	static const char* not_[kCraftKinds] = {"Field Kit mends it on the spot. Without it, a smith has to file a new pawl.", "It opens by hand, loudly. Oil Flask would keep it quiet.", "Quick Splice would tie it together again.", "Spring Wire would make a trap of them.", "", "Splint would get him to the healer.", "", "", "Masterwork teaches what to do with it.", ""};
	Say(NoteKind::Hint, c.name, book.Has(by) ? can[static_cast<int>(c.kind)] : not_[static_cast<int>(c.kind)]);
}

/** A line between two stakes. The first one who runs into it goes down, and the line with him. */
void Game::CraftLine(size_t i, float dt)
{
	const Craftwork& c = world->crafts[i];
	CraftRun::State& s = craft.works[i];
	const Vec3 a = c.pos - YawRight(c.yaw) * kStakes, b = c.pos + YawRight(c.yaw) * kStakes;
	s.left -= dt;
	if (s.left <= 0.f) { s.left = 0.f; CraftSound("unbind", c.pos, 0.6f); Say(NoteKind::Toast, "A trip line has gone slack", "The wire is lost."); return; }
	for (Fighter& f : duel.foes)
	{
		if (!f.Alive() || f.airborne || std::fabs(f.pos.z - c.pos.z) > 150.f || Len2D(f.vel) < 40.f || ToSeg(Flat(f.pos), Flat(a), Flat(b)) > 45.f) { continue; }
		if (!duel.Trip(f)) { continue; }
		s.left = 0.f;
		events.push_back({Ev::Snap, f.pos + Vec3(0.f, 0.f, 42.f), {}, f.id, 2, 0.f, ""});
		Say(NoteKind::Toast, "The trip line", "Somebody has found it.");
		return;
	}
}
} // namespace ab
