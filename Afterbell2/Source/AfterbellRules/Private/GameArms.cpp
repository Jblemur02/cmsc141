// What the arts of the weapons find in the world: bowls to light, ropes to hold, boats to catch. No quest and no road needs any of it.
#include "ab/ArmSheet.h"
#include "ab/Game.h"
#include <iterator>

namespace ab
{
namespace
{
enum Tag { Skiff_, Post_, Barrier_, Flame_, Cover_, Ice_, ShrineBell_, Crank_, Plate_, Gate_, Current_, Surge_, Grass_, Bucket_, Scree_, Latch_, Rubble_, Hollow_, Vine_, Mirror_, Beacon_, Chains_, Oil_, Anchor_, Wind_, Reflection_, Cistern_, Lift_, Soil_, AlarmRope_, Pier_, Rescue_, Raft_, Tags_ };
constexpr const char* kTag[] = {"skiff", "post", "barrier", "flame", "cover", "ice", "shrine_bell", "crank", "plate", "gate", "current", "surge", "grass", "bucket", "scree", "latch", "rubble", "hollow", "vine", "mirror", "beacon", "chains", "oil", "anchor", "wind", "reflection", "cistern", "lift", "soil", "alarm_rope", "pier", "rescue", "raft"};
static_assert(std::size(kTag) == static_cast<size_t>(Tags_));
int TagOf(const char* tag) { for (int i = 0; i < Tags_; ++i) { if (std::string_view(kTag[i]) == tag) { return i; } } return -1; }

// Where an id comes from. The rest of it is a place in that list.
constexpr int kBlock = 1000000, kFromMark = 1, kFromCar = 2, kFromThing = 3, kFromProp = 4, kFromFixture = 5, kFromCamp = 6, kFromAlly = 7, kFromWork = 8, kFromShot = 9;
constexpr int Id(int from, int i) { return from * kBlock + i; }
constexpr float kStepFor = 9.f, kBurst = 120.f, kStill = 40.f, kBrake = 8.f;
const char* Way8(const Vec3& d)
{
	static const char* const names[] = {"north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"};
	return names[static_cast<int>(std::floor((Wrap180(DirYaw(d)) + 360.f + 22.5f) / 45.f)) % 8];
}
} // namespace

/** Plates are answered as soon as somebody lays one out. Today neither shore has any outside a trial, and a weapon says so. Rafts lie on the shore of Stillwater, soil under four roots in the Orchard. test_arms_world compares this with the world. */
std::vector<std::string> ThingsKnown()
{
	std::vector<std::string> v;
	for (int i = 0; i < Tags_; ++i) { if (i != Plate_) { v.push_back(kTag[i]); } }
	return v;
}

/** Walks once through the scenery and files what a weapon can use. */
void Game::ArmsReady()
{
	fixtures.assign(static_cast<size_t>(Tags_), {});
	int id = 0;
	for (const Placement& i : world->items)
	{
		const auto File = [&](Tag t, float radius, float up, float down = 0.f, const Vec3& at = {}) { fixtures[static_cast<size_t>(t)].push_back({i.pos + at, YawDir(i.yaw), radius * i.scale.x, up * i.scale.z, down, id, i.layer}); };
		++id;
		switch (i.piece)
		{
		case Piece::Torch: case Piece::LampLit: case Piece::BrazierLit:
		{
			const std::vector<Glow>& g = GetPiece(i.piece).glows;
			const Vec3 fire = g.empty() ? Vec3(0.f, 0.f, 200.f) : Mat3::From({0.f, i.yaw, 0.f}).Apply({g[0].pos.x * i.scale.x, g[0].pos.y * i.scale.y, g[0].pos.z * i.scale.z});
			File(Flame_, 45.f, 0.f, fire.z, fire);
			if (i.piece == Piece::Torch) { File(Post_, 25.f, 220.f); }
			break;
		}
		case Piece::LanternPost: case Piece::BeamPole: case Piece::WindMast: case Piece::FordPost: case Piece::Withy: File(Post_, 25.f, 300.f); break;
		case Piece::Bollard: File(Post_, 30.f, 90.f); break;
		case Piece::Column: File(Post_, 60.f, 400.f); File(Cover_, 60.f, 400.f); break;
		case Piece::BasaltColumns: File(Cover_, 160.f, 400.f); break;
		case Piece::Skiff: case Piece::MarketBarge: File(Skiff_, 90.f, 0.f); break;
		case Piece::SluiceGate: case Piece::GateArch: case Piece::CrossingGate: case Piece::FareGate: File(Gate_, 160.f, 300.f); break;
		case Piece::Reeds: File(Grass_, 165.f, 120.f); break;
		case Piece::WellSweep: case Piece::OrchardWell: File(Bucket_, 100.f, 320.f); File(Cistern_, 110.f, 130.f); break;
		case Piece::Derrick: File(Bucket_, 120.f, 420.f); break;
		case Piece::Barrel: File(Cistern_, 55.f, 120.f); break;
		case Piece::VineCurtain: case Piece::RootColumn: case Piece::RootRamp: case Piece::GreatTree: case Piece::FruitTree: case Piece::NameTree: File(Vine_, 70.f, 320.f); break;
		case Piece::SaltMirror: File(Mirror_, 90.f, 260.f); break;
		case Piece::Pier: case Piece::Quay: case Piece::Boardwalk: case Piece::CrossingPier: File(Pier_, 200.f, 200.f); break;
		default: break;
		}
	}
	for (const std::vector<Vec3>* v : {&world->anchors, &world->bars}) { for (const Vec3& p : *v) { fixtures[Anchor_].push_back({p, {}, 60.f, 0.f, 0.f, ++id, Layer::Always}); } }
	// Whatever a chain goes round will hold a line as well.
	for (Fixture f : fixtures[Post_]) { f.id = ++id; fixtures[Anchor_].push_back(f); }
}

/** Nothing of it is saved: after a load every rope hangs free again and every barrel is full. */
void Game::ArmsReset()
{
	deeds.clear(); spent.clear(); loosed.clear(); footholds.clear(); braked.clear();
	rescueT = patrolT = 0.f;
	rescues = prog.rescued.size();
}

bool Game::Hands::Answer(const ThingAsk& ask, WorldThing& out)
{
	if (!g || g->phase != Phase::Play) { return false; }
	return ask.act ? g->ArmsUse(ask, out) : g->ArmsFind(ask, out);
}

bool Game::ArmsFind(const ThingAsk& q, WorldThing& out) const
{
	const int tag = TagOf(q.tag);
	if (tag < 0) { return false; }
	float best = q.reach;
	bool found = false;
	// A post is as near as its nearest hand's breadth, not as its foot. What flies has to pass the thing itself.
	const bool flies = IsRanged(q.by);
	const auto Try = [&](int id, const Vec3& pos, const Vec3& dir, float radius, float up, float down, bool on)
	{
		const float d = Dist(q.at, {pos.x, pos.y, Clamp(q.at.z, pos.z - (flies ? 0.f : down), pos.z + up)}) - radius;
		if (d < best) { best = d; found = true; out = {kTag[tag], id, pos, dir, radius, on}; }
	};
	const auto Full = [this](int id) { const auto s = spent.find(id); return s == spent.end() || s->second < clock; };
	for (const Fixture& f : fixtures[static_cast<size_t>(tag)])
	{
		if (std::fabs(f.pos.x - q.at.x) > best + f.radius || std::fabs(f.pos.y - q.at.y) > best + f.radius || (tag == Cistern_ && !Full(Id(kFromFixture, f.id))) || (f.layer != Layer::Always && !world->layers.test(static_cast<size_t>(f.layer)))) { continue; }
		// Only the hammer that was made for it takes a building for cover.
		if (tag == Cover_ && q.by != Weapon::ColumnBreak) { break; }
		Try(Id(kFromFixture, f.id), f.pos, f.dir, f.radius, f.up, f.down, true);
	}
	for (size_t i = 0; i < world->marks.size(); ++i)
	{
		const WorkMark& m = world->marks[i];
		if (!m.field.empty() || !ArmsFit(tag, m, marks.marks[i].on)) { continue; }
		const Vec3 at = m.kind == MarkKind::Raft ? RaftPos(i) : tag == Soil_ || tag == Plate_ ? m.pos : m.Heart();
		if (Dist2D(at, q.at) > best + 400.f) { continue; }
		const bool burns = m.kind == MarkKind::Brazier ? marks.marks[i].on == (m.element == Element::Fire) : marks.marks[i].on;
		const float wide = m.kind == MarkKind::Raft ? 200.f : m.kind == MarkKind::Vines || m.kind == MarkKind::Slab ? 130.f : m.kind == MarkKind::Root ? 110.f : m.kind == MarkKind::Plate ? 100.f : 60.f;
		const float down = m.kind == MarkKind::Brazier ? 150.f : tag == Vine_ && m.kind == MarkKind::Root ? 470.f : 120.f;
		Try(Id(kFromMark, static_cast<int>(i)), at, YawDir(m.yaw), wide * m.size, 100.f * m.size, down * m.size, burns);
	}
	switch (tag)
	{
	case Skiff_:
		for (size_t i = 0; i < cars.size(); ++i) { if (world->carriers[static_cast<size_t>(cars[i].carrier)].round) { Try(Id(kFromCar, static_cast<int>(i)), cars[i].pos, Norm(Flat(cars[i].vel)), 120.f, 60.f, 60.f, true); } }
		break;
	case Crank_: case Lift_:
		for (size_t i = 0; i < cars.size() && run.size() == world->carriers.size(); ++i)
		{
			const size_t c = static_cast<size_t>(cars[i].carrier);
			if (world->carriers[c].round || (bound[c] != 0) != (tag == Lift_) || static_cast<int>(i) == aboard) { continue; }
			Try(Id(kFromCar, static_cast<int>(i)), cars[i].pos, cars[i].vel, 150.f, 320.f, 80.f, tag == Lift_);
		}
		break;
	case Cover_: case Ice_: case Flame_: case Oil_: case Wind_: case Rubble_:
		for (const Prop& p : duel.props)
		{
			if (!p.alive || p.life <= 0.f) { continue; }
			const bool stone = (p.kind == PropKind::Rampart && p.order == 0) || (p.kind == PropKind::Pillar && !duel.boss.Active()) || (p.kind == PropKind::Rubble && p.open);
			const bool fits = tag == Cover_ ? stone : tag == Ice_ ? p.kind == PropKind::Rampart && p.order == 1 : tag == Flame_ ? p.kind == PropKind::Embers : tag == Oil_ ? p.kind == PropKind::OilJar : tag == Wind_ ? p.kind == PropKind::Whirl && p.order == 1 : p.kind == PropKind::Rubble && !p.open;
			if (fits) { Try(Id(kFromProp, p.id), p.pos, YawDir(p.yaw), p.radius, tag == Wind_ ? 1200.f : 200.f, 60.f, true); }
		}
		break;
	default: break;
	}
	if (tag == ShrineBell_ || tag == Crank_ || tag == Flame_ || tag == Hollow_ || tag == Wind_ || tag == Pier_ || tag == Beacon_)
	{
		for (size_t i = 0; i < world->things.size(); ++i)
		{
			const Thing& t = world->things[i];
			if (!Near(t, q.at, best + 300.f) || !ThingShown(i)) { continue; }
			const bool fits = tag == ShrineBell_ ? t.kind == ThingKind::Shrine || t.kind == ThingKind::HiddenShrine : tag == Crank_ ? t.kind == ThingKind::Winch && quests.Wants(t) : tag == Flame_ || tag == Beacon_ ? t.kind == ThingKind::Lamp && quests.Wants(t)
				: tag == Hollow_ ? (t.kind == ThingKind::HiddenShrine && !prog.hidden.count(t.id)) || (t.kind == ThingKind::Discovery && !prog.notes.count(t.id)) || t.kind == ThingKind::Relic : tag == Wind_ ? t.kind == ThingKind::Vent : t.kind == ThingKind::Berth;
			if (fits) { Try(Id(kFromThing, static_cast<int>(i)), t.pos, YawDir(t.yaw), tag == Wind_ ? 150.f : 60.f, tag == Wind_ ? 1500.f : 220.f, 0.f, tag != Flame_); }
		}
	}
	const float water = WaterLevel(q.at), land = World::Height(q.at.x, q.at.y);
	Vec3 dir;
	switch (tag)
	{
	case Current_: if (land < water - 20.f && q.at.z < water + 90.f && World::Flow(q.at, dir)) { out = {kTag[tag], 0, {q.at.x, q.at.y, water}, dir, 60.f, true}; return true; } break;
	case Reflection_: if (land < water - 20.f && q.at.z < water + q.reach) { out = {kTag[tag], 0, {q.at.x, q.at.y, water}, {}, 60.f, true}; return true; } break;
	case Scree_:
		// A slope that a careless step sets moving, or loose stone at any angle.
		if (stride.grounded && (stride.floorNormal.z < 0.93f || (stride.floorTags & ST_Scree) || stride.gait == Gait::Slide)) { out = {kTag[tag], 0, stride.pos, Norm(Flat(stride.floorNormal)), 60.f, true}; return true; }
		break;
	case Ice_:
		for (size_t i = 0; i < marks.ice.size(); ++i) { if (marks.ice[i].t >= 0.f) { Try(Id(kFromWork, static_cast<int>(i)), marks.ice[i].pos, {}, 110.f, 20.f, 20.f, true); } }
		// In the White Crown every wall wears it.
		if (!found && duel.freezing && Dist2D(q.at, stride.pos) < 400.f) { out = {kTag[tag], 0, q.at, {}, 60.f, true}; return true; }
		break;
	case Surge_:
		for (const Shot& s : duel.shots) { if (!s.hero && s.wave && s.life > 0.f) { Try(Id(kFromShot, s.id % kBlock), s.pos, Norm(Flat(s.vel)), s.radius, 200.f, 200.f, true); } }
		break;
	case Chains_:
		for (const Ally& a : duel.allies) { if (a.hp > 0.f && a.id >= 0 && a.id < static_cast<int>(world->encounters.size()) && world->encounters[static_cast<size_t>(a.id)].rescue && !loosed.count(a.id)) { Try(Id(kFromAlly, a.id), a.pos, {}, 60.f, 180.f, 0.f, true); } }
		break;
	case AlarmRope_:
		for (size_t i = 0; i < world->outposts.size(); ++i) { const Post& p = posts[i]; if (p.out && !p.cut && !p.rang && p.still <= 0.f) { Try(Id(kFromCamp, static_cast<int>(i)), world->outposts[i].rope, {}, 60.f, 330.f, 0.f, true); } }
		break;
	case Rescue_: if (rescueT > 0.f) { out = {kTag[tag], 0, stride.pos, {}, 60.f, true}; return true; } break;
	default: break;
	}
	// A line does not go through a wall.
	if (found && (tag == Crank_ || tag == Latch_ || tag == Beacon_ || tag == Skiff_ || tag == Raft_))
	{
		const Vec3 heart = out.pos + Vec3(0.f, 0.f, tag == Skiff_ || tag == Raft_ ? 60.f : 0.f);
		const RayHit h = probe->Ray(stride.pos + Vec3(0.f, 0.f, 130.f), heart);
		if (h.hit && Dist(h.pos, heart) > out.radius + 110.f) { return false; }
	}
	// Light meets the face of a mirror and not the middle of it.
	if (found && tag == Mirror_)
	{
		const Vec3 heart = out.pos + Vec3(0.f, 0.f, out.id / kBlock == kFromFixture ? 130.f : 0.f);
		const RayHit h = probe->Ray(stride.pos + Vec3(0.f, 0.f, 110.f), heart);
		if (h.hit && Dist(h.pos, heart) > out.radius + 110.f) { return false; }
		out.pos = h.hit ? h.pos + h.normal * 12.f : heart;
	}
	return found;
}

/** Which marks of the elements answer to which weapon. */
bool Game::ArmsFit(int tag, const WorkMark& m, bool done)
{
	switch (m.kind)
	{
	case MarkKind::Raft: return tag == Skiff_ || tag == Raft_ || (tag == Cistern_ && !done);
	case MarkKind::Brazier: return tag == Flame_ || (!done && tag == (m.element == Element::Fire ? Oil_ : Cistern_));
	case MarkKind::Vines: return !done && (tag == Barrier_ || tag == Vine_);
	case MarkKind::Switch: return !done && (tag == Crank_ || tag == Latch_);
	case MarkKind::Plate: return !done && tag == Plate_;
	case MarkKind::Slab: return !done && (tag == Cover_ || tag == Hollow_);
	case MarkKind::Root: return !done && (tag == Vine_ || tag == Soil_);
	case MarkKind::Lens: return !done && (tag == Mirror_ || tag == Beacon_);
	default: return false;
	}
}

/** True when it will be done. Most of it waits until the fight has taken its step, because the fight is still going through its lists. */
bool Game::ArmsUse(const ThingAsk& q, WorldThing& out)
{
	const int tag = TagOf(q.tag), from = q.id / kBlock, i = q.id % kBlock;
	if (tag < 0) { return false; }
	const size_t k = static_cast<size_t>(i);
	const auto Do = [&] { for (const Deed& d : deeds) { if (d.id == q.id) { return true; } } deeds.push_back({q.id, q.at, q.dir, q.by}); return true; };
	switch (from)
	{
	case kFromMark:
	{
		if (k >= world->marks.size()) { return false; }
		const WorkMark& m = world->marks[k];
		const MarkRun::State& s = marks.marks[k];
		if (m.kind == MarkKind::Raft && s.on) { return tag != Raft_ || (s.held < 1.0e6f && Do()); }
		if (m.kind == MarkKind::Brazier && tag == Flame_)
		{
			// Whoever carries fire in his arrow wants a cold bowl, everybody else a burning one.
			const bool burns = s.on == (m.element == Element::Fire);
			return q.by == Weapon::Wicklighter ? !burns && m.element == Element::Fire && Do() : burns;
		}
		// Sap can be drawn from dry creepers without the way being open.
		if (m.kind == MarkKind::Vines && tag == Vine_) { return true; }
		return !s.on && Do();
	}
	case kFromCar: if (k >= cars.size()) { return false; } return tag == Skiff_ || Do();
	case kFromThing:
		if (k >= world->things.size()) { return false; }
		if ((tag == Flame_ || tag == Beacon_) && tideHigh) { return false; }
		return tag == Wind_ || tag == Pier_ || Do();
	case kFromProp:
		if (tag == Flame_ || tag == Wind_) { return true; }
		return std::any_of(duel.props.begin(), duel.props.end(), [i](const Prop& p) { return p.id == i && p.alive && p.life > 0.f; }) && Do();
	case kFromFixture: return tag != Cistern_ ? tag != Flame_ || q.by != Weapon::Wicklighter : Do();
	case kFromShot:
		for (Shot& s : duel.shots) { if (!s.hero && s.id % kBlock == i && s.life > 0.f) { s.life = 0.f; duel.events.push_back({Ev::Wave, s.pos, q.dir, 0, 0, 0.f, ""}); return true; } }
		return false;
	case kFromWork: return k < marks.ice.size() && Do();
	case kFromCamp: case kFromAlly: return Do();
	default: break;
	}
	out.pos = q.at;
	if (tag == Ice_) { return Dist2D(q.at + q.dir * 30.f, stride.pos) > 85.f && Do(); }
	return tag == Scree_ || tag == Rescue_ ? Do() : true;
}

void Game::ArmsWork(float dt)
{
	if (prog.rescued.size() > rescues) { rescueT = 25.f; }
	rescues = prog.rescued.size();
	rescueT = std::max(0.f, rescueT - dt); patrolT = std::max(0.f, patrolT - dt);
	for (size_t i = 0; i < footholds.size(); ++i)
	{
		footholds[i].left -= dt;
		if (footholds[i].left > 0.f) { continue; }
		events.push_back({Ev::Thaw, footholds[i].pos, {}, -1, 1, footholds[i].yaw, ""});
		for (size_t k = i; k < footholds.size(); ++k) { world->DropLoose(kStepKey + static_cast<int>(k)); }
		footholds.erase(footholds.begin() + static_cast<std::ptrdiff_t>(i--));
	}
	std::vector<Deed> list;
	list.swap(deeds);
	for (const Deed& d : list)
	{
		const int from = d.id / kBlock, i = d.id % kBlock;
		const size_t k = static_cast<size_t>(i);
		switch (from)
		{
		case kFromMark:
			if (k >= world->marks.size()) { break; }
			// A hollow place is found and not opened.
			if (d.by == Weapon::FaultReader) { Say(NoteKind::Toast, "Something hollow", std::to_string(static_cast<int>(Dist2D(d.at, stride.pos) / 100.f)) + " meters " + Way8(d.at - stride.pos)); break; }
			if (!marks.marks[k].on) { MarkDone(k); }
			else if (world->marks[k].kind == MarkKind::Raft) { marks.marks[k].held += 260.f; events.push_back({Ev::Wave, RaftPos(k), d.dir, 1, 0, 0.f, ""}); }
			break;
		case kFromCar:
		{
			if (k >= cars.size()) { break; }
			const int c = cars[k].carrier;
			// Held or let go: the same car, two weapons.
			if (d.by == Weapon::HighTension) { braked.resize(world->carriers.size(), 0.f); braked[static_cast<size_t>(c)] = kBrake; Say(NoteKind::Toast, world->carriers[static_cast<size_t>(c)].name, "The line holds it for a moment."); }
			else { Release(c); }
			break;
		}
		case kFromThing:
		{
			const Thing& t = world->things[k];
			if (d.by == Weapon::LostVerse) { patrolT = 30.f; tracksT = 0.f; }
			else if (d.by == Weapon::FaultReader) { Say(NoteKind::Toast, "Something hollow", std::to_string(static_cast<int>(Dist2D(t.pos, stride.pos) / 100.f)) + " meters " + Way8(t.pos - stride.pos)); }
			else if (quests.Use(t, tideHigh)) { Say(NoteKind::Toast, t.name, t.kind == ThingKind::Lamp ? "It burns." : "It turns, and nobody stands beside it."); wantSave = true; }
			break;
		}
		case kFromProp:
			for (size_t n = 0; n < duel.props.size(); ++n)
			{
				Prop& p = duel.props[n];
				if (p.id != i || !p.alive || p.life <= 0.f) { continue; }
				// Frozen stone is struck to stand on it, everything else to be rid of it.
				if (p.kind == PropKind::Rampart && p.order == 1) { p.life = std::max(p.life, 8.f); break; }
				const Vec3 at = p.pos;
				const PropKind was = p.kind;
				p.alive = false; p.life = 0.f;
				events.push_back({Ev::PropBroken, at, d.dir, i, static_cast<int>(was), 0.f, ""});
				if (was == PropKind::OilJar) { duel.Oil(at, 320.f); }
				break;
			}
			break;
		case kFromFixture: spent[d.id] = clock + static_cast<double>(kBurst); events.push_back({Ev::PropBroken, d.at + Vec3(0.f, 0.f, 60.f), d.dir, 0, 0, 0.f, ""}); break;
		case kFromCamp:
			if (k >= posts.size()) { break; }
			posts[k].still = kStill; posts[k].toll = 0.f;
			if (Fighter* f = duel.Find(posts[k].runner)) { f->errand = false; }
			posts[k].runner = -1;
			Say(NoteKind::Toast, "The rope is pinned", "It takes them a while to get it loose.");
			break;
		case kFromAlly:
			// The fight is not over, but it is no longer about him.
			if (!loosed.insert(i).second) { break; }
			duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [i](const Ally& a) { return a.id == i; }), duel.allies.end());
			events.push_back({Ev::PropBroken, d.at + Vec3(0.f, 0.f, 90.f), {}, 0, 0, 0.f, ""});
			GiveXp(40, "The chains are off");
			rescueT = 25.f;
			break;
		case kFromWork: if (k < marks.ice.size()) { marks.ice[k].t = std::min(marks.ice[k].t, 1.f); marks.ice[k].cracked = false; } break;
		default:
			if (d.by == Weapon::FinalWitness) { rescueT = 0.f; }
			else if (d.by == Weapon::QuarryTooth) { stride.vel = {}; if (stride.gait == Gait::Slide) { stride.t = 10.f; } }
			else if (d.by == Weapon::Crustbreaker)
			{
				// Three of them make a stair. The fourth is one too many.
				if (footholds.size() >= 3) { footholds.erase(footholds.begin()); for (int n = 0; n < 3; ++n) { world->DropLoose(kStepKey + n); } }
				footholds.push_back({d.at + d.dir * 30.f - Vec3(0.f, 0.f, 10.f), DirYaw(d.dir), kStepFor});
				events.push_back({Ev::Thaw, footholds.back().pos, {}, -1, 2, footholds.back().yaw, ""});
			}
			break;
		}
	}
	for (size_t n = 0; n < footholds.size(); ++n) { world->SetLoose(kStepKey + static_cast<int>(n), Piece::IceSlab, footholds[n].pos, footholds[n].yaw, {0.4f, 0.4f, 1.f}); }
}
} // namespace ab
