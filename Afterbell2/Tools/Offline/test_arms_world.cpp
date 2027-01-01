// What the arts of the weapons find in the real world. Every weapon that asks for a thing stands before one, strikes or shoots, and the thing answers.
//   test_arms_world blades | shots | rest | later
#include "ab/ArmSheet.h"
#include "ab/FarPlan.h"
#include "ab/Side.h"
#include "rig.h"
#include <cstring>
#include <functional>
using namespace ab;

namespace
{
constexpr float kStep = 1.f / 60.f;
constexpr int kBlock = 1000000;      // as in GameArms.cpp: 1 mark, 2 car, 3 thing, 4 prop, 5 scenery, 6 camp, 7 captive, 8 ice, 9 shot

/** Sits between the fight and the world and writes down what was asked. */
struct Listen final : IWorldThings
{
	IWorldThings* real = nullptr;
	std::string tag;
	Weapon by = Weapon::Count;
	int asked = 0, found = 0, used = 0;
	WorldThing last, taken;
	bool Answer(const ThingAsk& q, WorldThing& out) override
	{
		const bool ok = real->Answer(q, out);
		if (tag != q.tag || q.by != by) { return ok; }
		++asked;
		if (ok && !q.act) { ++found; last = out; }
		if (ok && q.act) { ++used; taken = last; taken.id = q.id; }
		return ok;
	}
	void Of(Weapon w, const char* t) { by = w; tag = t; asked = found = used = 0; taken = last = WorldThing(); }
};

struct Field : Rig
{
	Listen ear;
	Pad p;
	Vec3 look;                       // where he looks, when `aims`
	bool aims = false;

	bool calm = false;               // whoever guards something is asleep, and is not put to flight

	explicit Field(void (*extra)(World&) = nullptr) : Rig(extra) { g.NewGame(); g.SkipIntro(); g.view = {}; Run(0.3f); ear.real = d.things; d.things = &ear; }
	void Step()
	{
		if (aims) { const Vec3 to = look - g.lens.eye; g.lens.yaw = DirYaw(to); g.lens.pitch = std::atan2(to.z, Len2D(to)) / kDeg; }
		Tick(p);
		d.hero.hp = 100.f; d.hero.guard = 100.f; g.events.clear();
		if (calm) { for (Fighter& f : d.foes) { f.dazed = f.pinned = 2.f; f.aware = false; f.doubt = 0.f; f.cool = 999.f; } }
		p.light = p.heavy = p.dodge = p.reload = false;
	}
	void For(float s) { for (float t = 0.f; t < s; t += kStep) { Step(); } }
	void Own(Weapon w)
	{
		p = Pad(); aims = calm = false;
		// Weapons are changed on safe ground only.
		Teleport(OnLand(300.f, 100.f), 0.f); for (int i = 0; i < 60 && (i < 2 || !g.SafeGround()); ++i) { d.ClearFoes(-1); For(0.5f); }
		g.prog.Grant(w); g.atShrine = "here"; g.prog.slots[0] = g.prog.slots[1] = Weapon::Refrain; g.prog.ranged = Weapon::Count;
		CHECKM(g.Equip(IsRanged(w) ? 2 : 0, w), "cannot equip %s", GetArm(w).name); g.atShrine.clear();
		if (IsRanged(w)) { d.hero.drawn = true; for (int& n : g.prog.quiver.count) { n = 60; } }
	}
	/** On his feet `far` before a point, from one of sixteen sides, with nothing in between that is higher than his knee. */
	bool Stand(const Vec3& at, float far, int side, float drop = 260.f, bool face = true)
	{
		const float yaw = 22.5f * static_cast<float>(side);
		const Vec3 q = at - YawDir(yaw) * far;
		const float z = world.Ground(q + Vec3(0.f, 0.f, 120.f), 700.f);
		if (z < -1e8f || std::fabs(z - at.z) > drop || !world.Free({q.x, q.y, z + 14.f}, 34.f, 164.f)) { return false; }
		Teleport({q.x, q.y, z}, yaw); p = Pad(); aims = false; if (!calm) { d.ClearFoes(-1); }
		if (face) { g.lens.yaw = yaw; d.hero.yaw = yaw; }
		For(0.12f);
		return g.stride.grounded && g.phase == Phase::Play;
	}
	void Heavy(float held = 0.05f, float after = 0.9f) { p.heavy = p.heavyHeld = true; For(held); p.heavyHeld = false; For(after); }
	void Light(float after = 0.6f) { p.light = p.lightHeld = true; Step(); p.lightHeld = false; For(after); }
	void Shoot(const Vec3& at, float steady = 1.1f, float after = 1.1f) { look = at; aims = true; p.guard = true; For(0.6f); p.light = p.lightHeld = true; For(steady); p.lightHeld = false; For(after); p.guard = false; aims = false; }
	int Put(Foe k, const Vec3& at, float hp = 900.f) { const int id = d.AddFoe(k, at, DirYaw(g.stride.pos - at), -1); Fighter& f = *d.Find(id); f.aware = true; f.cool = 999.f; f.hp = f.maxHp = hp; return id; }
	int Of(const WorkMark& m) const { return static_cast<int>(&m - world.marks.data()); }
	bool On(int i) const { return g.marks.marks[static_cast<size_t>(i)].on; }
	std::vector<Vec3> Marks(MarkKind k, int element = -1) const { std::vector<Vec3> v; for (const WorkMark& m : world.marks) { if (m.kind == k && m.field.empty() && (element < 0 || static_cast<int>(m.element) == element)) { v.push_back(m.kind == MarkKind::Raft ? g.RaftPos(static_cast<size_t>(Of(m))) : m.pos); } } return v; }
	std::vector<Vec3> Pieces(std::initializer_list<Piece> l, size_t most = 24) const { std::vector<Vec3> v; for (const Piece k : l) { size_t n = 0; for (const Placement& i : world.items) { if (i.piece == k && i.layer == Layer::Always && n++ < most) { v.push_back(i.pos); } } } return v; }
	std::vector<Vec3> Things(ThingKind k) const { std::vector<Vec3> v; for (const Thing& t : world.things) { if (t.kind == k && t.camp < 0) { v.push_back(t.pos); } } return v; }
};

struct Case
{
	Weapon w;
	const char* tag;
	std::function<std::vector<Vec3>(Field&)> where;
	float far;
	std::function<void(Field&, const Vec3&)> how;
	/** What is different in the world afterwards. */
	std::function<bool(Field&, const WorldThing&)> done;
	bool act = true;                 // it does something to the thing. Otherwise it is enough that the thing is there
	float drop = 260.f;
	bool calm = false;
};

/** Goes from place to place until the thing has answered, then looks whether the world has changed, and that a muted weapon asks for nothing. */
void Try(Field& f, const Case& c)
{
	f.Own(c.w); f.calm = c.calm;
	const std::vector<Vec3> all = c.where(f);
	CHECKM(!all.empty(), "%s: no %s anywhere", GetArm(c.w).name, c.tag);
	int stood = 0, asked = 0;
	bool good = false, changed = false;
	for (size_t i = 0; i < all.size() && !good; ++i)
	{
		for (int side = 0; side < 16 && !good && stood < 220; ++side)
		{
			if (!f.Stand(all[i], c.far, side * 5 % 16, c.drop)) { continue; }
			++stood;
			f.ear.Of(c.w, c.tag);
			c.how(f, all[i]);
			asked += f.ear.asked;
			good = (c.act ? f.ear.used : f.ear.found) > 0;
			if (!good) { continue; }
			const WorldThing t = c.act ? f.ear.taken : f.ear.last;
			f.For(0.4f);
			changed = !c.done || c.done(f, t);
			const Mute quiet(c.w);
			f.ear.Of(c.w, c.tag); f.Stand(all[i], c.far, side * 5 % 16, c.drop); c.how(f, all[i]);
			CHECKM(f.ear.asked == 0, "%s asks although it is muted", GetArm(c.w).name);
		}
	}
	std::printf("  %-20s %-11s %s, %d places tried\n", GetArm(c.w).name, c.tag, good ? changed ? "answered" : "answered, nothing changed" : "NO ANSWER", stood);
	CHECKM(good, "%s: no %s answers, %d places, asked %d times", GetArm(c.w).name, c.tag, stood, asked);
	CHECKM(!good || changed, "%s: %s changes nothing", GetArm(c.w).name, c.tag);
	f.p = Pad(); f.aims = f.calm = false;
}

bool MarkOn(Field& f, const WorldThing& t) { return t.id / kBlock == 1 && f.On(t.id % kBlock); }
void Shut(Field& f) { for (MarkRun::State& s : f.g.marks.marks) { s.on = false; s.t = s.held = 0.f; } }
bool Broken(Field& f, const WorldThing& t) { if (t.id / kBlock != 4) { return MarkOn(f, t); } for (const Prop& p : f.d.props) { if (p.id == t.id % kBlock && p.alive && p.life > 0.f) { return false; } } return true; }
size_t Lay(Field& f, PropKind k, const Vec3& at, float life, bool open = true) { Prop p; p.id = 7000 + static_cast<int>(f.d.props.size()); p.kind = k; p.pos = p.home = at; p.life = p.t = life; p.hp = 100.f; p.radius = 90.f; p.open = open; f.d.props.push_back(p); return f.d.props.size() - 1; }
void Wave(Field& f, float far) { Shot s; s.id = 90001; s.serial = 90001u; s.pos = f.g.stride.pos + YawDir(f.d.hero.yaw) * far + Vec3(0.f, 0.f, 40.f); s.vel = YawDir(f.d.hero.yaw) * -700.f; s.damage = 10.f; s.guard = 10.f; s.radius = 60.f; s.life = 3.f; s.wave = true; f.d.shots.push_back(s); }
bool NoWave(Field& f, const WorldThing&) { for (const Shot& s : f.d.shots) { if (!s.hero && s.wave && s.life > 0.f) { return false; } } return true; }

void Blades()
{
	Field f;
	const auto Heavy = [](Field& y, const Vec3&) { y.Heavy(); };
	const auto Light = [](Field& y, const Vec3&) { y.Light(); };
	const auto Held = [](Field& y, const Vec3&) { y.Heavy(1.1f); };
	// ---- What an element opens, a weapon opens too.
	Shut(f);
	Try(f, {Weapon::TimberDebt, "barrier", [](Field& y) { return y.Marks(MarkKind::Vines); }, 170.f, Heavy, MarkOn});
	Shut(f);
	Try(f, {Weapon::WinchKey, "crank", [](Field& y) { return y.Marks(MarkKind::Switch); }, 700.f, Heavy, MarkOn, true, 700.f});
	Shut(f);
	Try(f, {Weapon::RiftLine, "latch", [](Field& y) { return y.Marks(MarkKind::Switch); }, 330.f, Heavy, MarkOn, true, 700.f});
	// ---- Things that stand about.
	Try(f, {Weapon::FaultReader, "hollow", [](Field& y) { return y.Things(ThingKind::HiddenShrine); }, 900.f, Held, [](Field& y, const WorldThing&) { return y.Said(NoteKind::Toast, "Something hollow") > 0; }, true, 500.f});
	Try(f, {Weapon::BeaconGlass, "mirror", [](Field& y) { return y.Pieces({Piece::SaltMirror}, 60); }, 500.f, Held, nullptr, true, 500.f});
	// The lamps on the tide line, on the evening that Mara asks for them.
	f.g.quests.Start("tide-lamps"); f.g.tideHigh = false; f.g.tideLeft = 1e9f;
	Try(f, {Weapon::LighthouseKey, "beacon", [](Field& y) { return y.Things(ThingKind::Lamp); }, 700.f, Held, [](Field& y, const WorldThing& t) { return y.g.prog.quests["tide-lamps"].got.count(y.world.things[static_cast<size_t>(t.id % kBlock)].id) == 1; }, true, 700.f});
	Try(f, {Weapon::SlagSplitter, "cover", [](Field&) { return std::vector<Vec3>{OnLand(300.f, 100.f)}; }, 100.f, [](Field& y, const Vec3&) { Prop& q = y.d.props[Lay(y, PropKind::Rampart, y.g.stride.pos + YawDir(y.d.hero.yaw) * 170.f, 6.f)]; q.yaw = y.d.hero.yaw; y.Heavy(0.72f); }, Broken});
	Try(f, {Weapon::HarborRope, "skiff", [](Field& y) { return y.Pieces({Piece::Skiff, Piece::MarketBarge}); }, 420.f, [](Field& y, const Vec3&) { y.Heavy(0.5f); }, [](Field& y, const WorldThing& t) { return Dist2D(y.g.stride.pos, t.pos) < 320.f; }, true, 700.f});
	Try(f, {Weapon::FurnaceTongue, "flame", [](Field& y) { return y.Pieces({Piece::Torch, Piece::BrazierLit}); }, 280.f, Light, nullptr});
	Try(f, {Weapon::RootAndBranch, "post", [](Field& y) { return y.Pieces({Piece::LanternPost, Piece::Torch}); }, 420.f, [](Field& y, const Vec3&) {
		y.p.lock = true; y.Put(Foe::Watchman, y.g.stride.pos + YawDir(y.d.hero.yaw) * 190.f); y.Heavy(0.05f, 0.75f);
		y.p.move = YawRight(y.d.hero.yaw); y.p.dodge = true; y.For(0.5f); y.p.move = {}; }, nullptr});
	Try(f, {Weapon::Liftmaster, "post", [](Field& y) { return y.Pieces({Piece::LanternPost, Piece::Bollard}); }, 180.f, Heavy, nullptr});
	Try(f, {Weapon::ColumnBreak, "cover", [](Field& y) { return y.Pieces({Piece::Column, Piece::BasaltColumns}); }, 170.f, Held, nullptr});
	Try(f, {Weapon::RiceKnife, "grass", [](Field& y) { return y.Pieces({Piece::Reeds}); }, 200.f, [](Field& y, const Vec3&) { y.p.slide = true; y.For(0.3f); y.p.slide = false; y.Heavy(0.6f); }, nullptr});
	Try(f, {Weapon::WellDiver, "bucket", [](Field& y) { return y.Pieces({Piece::WellSweep, Piece::OrchardWell, Piece::Derrick}); }, 260.f, Heavy, nullptr});
	Try(f, {Weapon::SapTap, "vine", [](Field& y) { return y.Pieces({Piece::VineCurtain, Piece::RootColumn, Piece::FruitTree, Piece::NameTree}); }, 200.f, Light, nullptr});
	Try(f, {Weapon::Lockjaw, "gate", [](Field& y) { return y.Pieces({Piece::SluiceGate, Piece::GateArch, Piece::CrossingGate, Piece::FareGate}); }, 520.f, [](Field& y, const Vec3&) {
		const int id = y.Put(Foe::Watchman, y.g.stride.pos + YawDir(y.d.hero.yaw) * 200.f);
		y.p.light = true; for (int i = 0; i < 40; ++i) { if (Fighter* o = y.d.Find(id)) { o->push = YawDir(y.d.hero.yaw) * 160.f; } y.Step(); } }, [](Field& y, const WorldThing& t) { const Fighter* o = y.d.foes.empty() ? nullptr : &y.d.foes.back(); return o && std::fabs(Wrap180(o->yaw - DirYaw(t.pos - o->pos))) < 60.f; }});
	Try(f, {Weapon::LostVerse, "shrine_bell", [](Field& y) { return y.Things(ThingKind::Shrine); }, 420.f, Heavy, nullptr});
	// ---- Water, stone and ice.
	Try(f, {Weapon::Millrace, "current", [](Field& y) {
		std::vector<Vec3> v; Vec3 way;
		for (float x = -1300.f; x < 2600.f; x += 20.f) { for (float n = -200.f; n < 2600.f; n += 10.f) { const Vec3 q = OnLand(x, n); const float deep = y.g.WaterLevel(q) - q.z; if (deep > 30.f && deep < 95.f && World::Flow(q, way) && v.size() < 200) { v.push_back(q); } } } return v; }, 0.f, [](Field& y, const Vec3&) { Vec3 way; World::Flow(y.g.stride.pos, way); y.p.move = way; y.For(1.6f); y.p.move = {}; },
		[](Field& y, const WorldThing& t) { Vec3 way; return World::Flow(y.g.stride.pos, way) && Dot(way, t.dir) > 0.6f; }, false});
	Try(f, {Weapon::SeaWall, "surge", [](Field&) { return std::vector<Vec3>{OnLand(300.f, 100.f)}; }, 100.f, [](Field& y, const Vec3&) { y.p.guard = true; y.For(0.4f); Wave(y, 520.f); y.p.move = YawDir(y.d.hero.yaw); y.For(0.5f); y.p = Pad(); }, NoWave});
	Try(f, {Weapon::TeethOfTheWeir, "surge", [](Field& y) {
		std::vector<Vec3> v; for (float x = -1300.f; x < 2600.f; x += 20.f) { for (float n = -200.f; n < 2600.f; n += 10.f) { const Vec3 q = OnLand(x, n); const float deep = y.g.WaterLevel(q) - q.z; if (deep > 30.f && deep < 95.f && v.size() < 60) { v.push_back(q); } } } return v; }, 0.f, [](Field& y, const Vec3&) { y.p.guard = true; y.For(1.4f); Wave(y, 420.f); y.For(0.4f); y.p = Pad(); }, NoWave});
	Try(f, {Weapon::QuarryTooth, "scree", [](Field&) {
		std::vector<Vec3> v; for (float x = -1200.f; x < 1500.f; x += 37.f) { for (float n = -1100.f; n < 1400.f; n += 41.f) { const Vec3 a = OnLand(x, n), b = OnLand(x + 1.f, n), c = OnLand(x, n + 1.f); const float s = std::sqrt((b.z - a.z) * (b.z - a.z) + (c.z - a.z) * (c.z - a.z)) / 100.f; if (s > 0.5f && s < 0.9f && v.size() < 60) { v.push_back(a); } } } return v; }, 0.f, [](Field& y, const Vec3&) { y.Put(Foe::Watchman, y.g.stride.pos + YawDir(y.d.hero.yaw) * 170.f); y.Heavy(); }, nullptr});
	Try(f, {Weapon::Crustbreaker, "ice", [](Field& y) {
		std::vector<Vec3> v; const Vec3 mid = World::Centre(Region::WhiteCrown);
		for (int k = 0; k < 600; ++k) { const Vec3 q = mid + YawDir(37.f * static_cast<float>(k)) * (60.f * static_cast<float>(k)); const Vec3 a = OnLand(q.x / kM, q.y / kM) + Vec3(0.f, 0.f, 120.f); for (int s = 0; s < 8; ++s) { const RayHit h = y.world.Ray(a, a + YawDir(45.f * static_cast<float>(s)) * 900.f); if (h.hit && std::fabs(h.normal.z) < 0.2f && v.size() < 40) { v.push_back(h.pos - Vec3(0.f, 0.f, 120.f)); } } } return v; }, 130.f, Heavy, [](Field& y, const WorldThing&) { return !y.g.footholds.empty(); }});
	{
		// The step carries him, and it melts.
		CHECKM(f.g.footholds.empty() == false, "%s", "no foothold to stand on");
		if (!f.g.footholds.empty())
		{
			const Vec3 at = f.g.footholds.back().pos;
			const RayHit h = f.world.Ray(at + Vec3(0.f, 0.f, 60.f), at - Vec3(0.f, 0.f, 40.f));
			CHECKM(h.hit && std::fabs(h.pos.z - at.z) < 20.f, "the foothold carries nobody, %.0f", static_cast<double>(h.hit ? h.pos.z - at.z : -999.f));
			f.For(10.f); CHECK(f.g.footholds.empty());
			const RayHit gone = f.world.Ray(at + Vec3(0.f, 0.f, 60.f), at - Vec3(0.f, 0.f, 12.f)); CHECK(!gone.hit);
		}
	}
	Try(f, {Weapon::StoneHeart, "rubble", [](Field&) { return std::vector<Vec3>{OnLand(300.f, 100.f)}; }, 100.f, [](Field& y, const Vec3&) { Lay(y, PropKind::Rubble, y.g.stride.pos + YawDir(y.d.hero.yaw) * 120.f, 6.f, false); y.p.guard = true; y.For(0.9f); y.p = Pad(); }, Broken});
	// ---- A captive.
	Try(f, {Weapon::BrokenYoke, "chains", [](Field& y) { std::vector<Vec3> v; for (const Encounter& e : y.world.encounters) { if (e.rescue && e.quest.empty()) { v.push_back(e.pos); } } return v; }, 190.f, [](Field& y, const Vec3&) { y.For(0.2f); for (Fighter& o : y.d.foes) { o.pos += Norm(Flat(o.pos - y.g.stride.pos)) * 900.f; } y.Heavy(); }, [](Field& y, const WorldThing& t) { for (const Ally& a : y.d.allies) { if (a.id == t.id % kBlock) { return false; } } return true; }, true, 260.f, true});
}

/** One of each mark that neither shore has yet outside a trial. */
void Laid(World& w)
{
	const auto Bare = [&w](float x, float y, float metres) { const Vec3 at = OnLand(x, y); w.items.erase(std::remove_if(w.items.begin(), w.items.end(), [&](const Placement& i) { return Dist2D(i.pos, at) < metres * kM; }), w.items.end()); w.encounters.erase(std::remove_if(w.encounters.begin(), w.encounters.end(), [&](const Encounter& e) { return Dist2D(e.pos, at) < metres * kM * 2.f; }), w.encounters.end()); };
	Bare(400.f, 232.f, 40.f);
	{ Fieldwork p(w, 408.f, 211.f, 120.f, 3.f); WorkMark& m = p.Add(MarkKind::Raft, "t-raft", "Stranded raft", "", 0.f, 0.f); m.goal = p.At(50.f, 0.f); }
	Bare(200.f, -140.f, 16.f);
	{ Fieldwork p(w, 200.f, -140.f, 0.f, 14.f); p.Add(MarkKind::Plate, "t-plate", "Mason's plate", "", 5.f, 4.f); p.Add(MarkKind::Slab, "t-slab", "Cracked slab", "", 0.f, 8.f); p.Add(MarkKind::Brazier, "t-bowl", "Watch fire", "", -7.f, -5.f).element = Element::Water; }
	Bare(44.f, -272.f, 18.f);
	{ Fieldwork p(w, 44.f, -272.f, 0.f, 16.f); p.Add(MarkKind::Root, "t-root", "Old root", "", -4.f, 0.f); }
	Bare(56.f, -992.f, 16.f);
	{ Fieldwork p(w, 56.f, -992.f, 0.f, 14.f); p.Add(MarkKind::Lens, "t-lens", "Bronze lens", "", 4.f, -4.f); }
}
/** What a chapter lays out tomorrow answers tomorrow. */
void Tomorrow()
{
	Field f(Laid);
	const auto Heavy = [](Field& y, const Vec3&) { y.Heavy(); };
	const auto Held = [](Field& y, const Vec3&) { y.Heavy(1.1f); };
	const auto At = [](float up) { return [up](Field& y, const Vec3& at) { y.Shoot(at + Vec3(0.f, 0.f, up)); }; };
	Shut(f);
	Try(f, {Weapon::CrownOfDust, "plate", [](Field& y) { return y.Marks(MarkKind::Plate); }, 300.f, [](Field& y, const Vec3&) { y.Heavy(0.45f); }, MarkOn});
	Shut(f);
	Try(f, {Weapon::SlagSplitter, "cover", [](Field& y) { return y.Marks(MarkKind::Slab); }, 170.f, [](Field& y, const Vec3&) { y.Heavy(0.72f); }, MarkOn});
	Shut(f);
	Try(f, {Weapon::LighthouseKey, "beacon", [](Field& y) { return y.Marks(MarkKind::Lens); }, 700.f, Held, MarkOn, true, 700.f});
	Shut(f);
	Try(f, {Weapon::BeaconGlass, "mirror", [](Field& y) { return y.Marks(MarkKind::Lens); }, 500.f, Held, MarkOn, true, 500.f});
	Shut(f);
	Try(f, {Weapon::FaultReader, "hollow", [](Field& y) { return y.Marks(MarkKind::Slab); }, 600.f, Held, [](Field& y, const WorldThing&) { return y.Said(NoteKind::Toast, "Something hollow") > 0; }, true, 500.f});
	Shut(f);
	Try(f, {Weapon::Boatwright, "raft", [](Field& y) { return y.Marks(MarkKind::Raft); }, 330.f, Heavy, MarkOn, true, 500.f});
	Shut(f);
	Try(f, {Weapon::Oasis, "cistern", [](Field& y) { return y.Marks(MarkKind::Brazier, static_cast<int>(Element::Water)); }, 700.f, At(90.f), MarkOn, true, 500.f});
	Shut(f);
	Try(f, {Weapon::SeedVault, "soil", [](Field& y) { return y.Marks(MarkKind::Root); }, 700.f, At(10.f), MarkOn, true, 600.f});
}

void Shots()
{
	Field f;
	const auto At = [](float up) { return [up](Field& y, const Vec3& at) { y.Shoot(at + Vec3(0.f, 0.f, up)); }; };
	Shut(f);
	Try(f, {Weapon::Wicklighter, "flame", [](Field& y) { return y.Marks(MarkKind::Brazier, static_cast<int>(Element::Fire)); }, 900.f, [](Field& y, const Vec3& at) { const Vec3 near_ = at + Norm(Flat(y.g.stride.pos - at)) * 90.f; y.Shoot({near_.x, near_.y, y.world.Ground(near_ + Vec3(0.f, 0.f, 200.f), 900.f)}, 2.6f); y.Shoot(at + Vec3(0.f, 0.f, 30.f), 2.6f); }, MarkOn, true, 500.f});
	Shut(f);
	Try(f, {Weapon::CoalFinch, "oil", [](Field& y) { return y.Marks(MarkKind::Brazier, static_cast<int>(Element::Fire)); }, 900.f, At(90.f), MarkOn, true, 500.f});
	Try(f, {Weapon::Oasis, "cistern", [](Field& y) { return y.Pieces({Piece::Barrel, Piece::WellSweep, Piece::OrchardWell}); }, 900.f, At(50.f), [](Field&, const WorldThing& t) { return t.id / kBlock == 5; }, true, 500.f});
	Try(f, {Weapon::AirLoom, "anchor", [](Field& y) { return y.Pieces({Piece::LanternPost, Piece::Bollard}); }, 700.f, At(60.f), nullptr, true, 500.f});
	Try(f, {Weapon::Minnow, "grass", [](Field& y) { return y.Pieces({Piece::Reeds}); }, 900.f, At(10.f), nullptr, false, 500.f});
	const auto River = [](Field& y) {
		std::vector<Vec3> v; Vec3 way;
		for (float x = -1300.f; x < 2600.f; x += 20.f) { for (float n = -200.f; n < 2600.f; n += 10.f) { const Vec3 q = OnLand(x, n); const float top = y.g.WaterLevel(q); if (top - q.z > 40.f && top - q.z < 110.f && World::Flow(q, way) && v.size() < 200) { v.push_back({q.x, q.y, top}); } } } return v; };
	Try(f, {Weapon::Flotsam, "current", River, 700.f, At(0.f), [](Field&, const WorldThing& t) { return Len2D(t.dir) > 0.9f; }, false, 500.f});
	const auto Sea = [](Field& y, const WorldThing& t) { return std::fabs(t.pos.z - y.g.WaterLevel(t.pos)) < 1.f; };
	Try(f, {Weapon::MoonPool, "reflection", River, 700.f, At(0.f), Sea, false, 500.f});
	Try(f, {Weapon::GullsLuck, "reflection", River, 700.f, At(0.f), Sea, false, 500.f});
	Try(f, {Weapon::Kingfisher, "reflection", River, 700.f, At(0.f), Sea, false, 500.f});
	Try(f, {Weapon::Updraft, "wind", [](Field& y) { return y.Things(ThingKind::Vent); }, 600.f, At(300.f), nullptr, false, 600.f});
	Try(f, {Weapon::Mourner, "alarm_rope", [](Field& y) { std::vector<Vec3> v; for (const Outpost& o : y.world.outposts) { v.push_back(o.rope); } return v; }, 800.f, [](Field& y, const Vec3& at) { y.For(0.3f); y.Shoot(at + Vec3(0.f, 0.f, 10.f)); }, [](Field& y, const WorldThing& t) { return y.g.posts[static_cast<size_t>(t.id % kBlock)].still > 30.f; }, true, 500.f, true});
	Try(f, {Weapon::FarShore, "pier", [](Field& y) { return y.Things(ThingKind::Berth); }, 400.f, [](Field& y, const Vec3& at) { y.Put(Foe::Watchman, y.g.stride.pos + YawDir(y.d.hero.yaw) * 900.f); y.Shoot(at + Vec3(0.f, 0.f, 1500.f), 2.f, 2.2f); }, nullptr, true, 700.f});
}

void Rest()
{
	Field f;
	// A car under way is held for a while, and then goes on.
	{
		f.Own(Weapon::HighTension);
		bool held = false; float ran = 0.f, stood = 0.f, after = 0.f;
		int tries = 0;
		for (size_t car = 0; car < f.world.carriers.size() && !held; ++car)
		{
			const Carrier& c = f.world.carriers[car];
			if (c.round) { continue; }
			const auto Which = [&]() -> const Game::Car& { for (const Game::Car& q : f.g.cars) { if (q.carrier == static_cast<int>(car)) { return q; } } return f.g.cars[0]; };
			for (int side = 0; side < 48 && !held; ++side)
			{
				// From the brink that it hangs at, or from the foot of the shaft.
				if (!f.Stand(Which().pos, 500.f + 150.f * static_cast<float>(side / 16), side % 16, 700.f)) { continue; }
				++tries;
				f.p.reload = true; f.For(4.f);      // the bolt, if the last one has gone
				if (f.d.memory[static_cast<int>(Weapon::HighTension)].step != 1) { f.p.reload = true; f.For(0.3f); }
				f.ear.Of(Weapon::HighTension, "lift");
				f.aims = true; f.p.guard = true;
				const auto Follow = [&](int frames) { for (int i = 0; i < frames; ++i) { f.look = Which().pos + Which().vel * 0.1f + Vec3(0.f, 0.f, 60.f); f.Step(); } };
				Follow(60); f.g.Release(static_cast<int>(car)); Follow(20);
				{ const Vec3 was = Which().pos; Follow(18); ran = Dist(was, Which().pos); }
				f.p.light = f.p.lightHeld = true; Follow(6); f.p.lightHeld = false; Follow(30);
				held = f.ear.used > 0;
				if (held) { { const Vec3 was = Which().pos; f.For(1.f); stood = Dist(was, Which().pos); } f.For(8.f); { const Vec3 was = Which().pos; f.For(0.3f); after = Dist(was, Which().pos); } }
				f.p = Pad(); f.aims = false;
				if (!held) { f.For(20.f); }
			}
		}
		std::printf("  High Tension        lift        %s: %.0f cm in 0.3 s, then %.0f in a second, later %.0f\n", held ? "answered" : "NO ANSWER", static_cast<double>(ran), static_cast<double>(stood), static_cast<double>(after));
		CHECKM(held && ran > 5.f && stood < 1.f && after > 5.f, "held %d after %d places, %.1f then %.1f, %.1f", held ? 1 : 0, tries, static_cast<double>(ran), static_cast<double>(stood), static_cast<double>(after));
	}
	// A rescue arms the last witness, wherever it happened. It counts once.
	{
		f.Own(Weapon::FinalWitness); f.Stand(OnLand(300.f, 100.f), 100.f, 0);
		f.ear.Of(Weapon::FinalWitness, "rescue"); f.For(1.f);
		CHECK(f.ear.asked > 0 && f.ear.found == 0 && !f.d.memory[static_cast<int>(Weapon::FinalWitness)].armed);
		f.g.prog.rescued.insert("somebody"); f.For(1.f);
		CHECKM(f.ear.used == 1 && f.d.memory[static_cast<int>(Weapon::FinalWitness)].armed > 50.f, "used %d", f.ear.used);
		f.For(22.f); CHECKM(f.ear.used == 1, "used %d", f.ear.used);
		std::puts("  Final Witness       rescue      answered");
	}
	// In the middle of nowhere nothing answers, and nobody asks for a tag that the world does not know.
	{
		f.Stand(OnLand(300.f, 100.f), 100.f, 0);
		int yes = 0;
		for (const std::string& tag : WorldTags())
		{
			WorldThing out; ThingAsk q; q.tag = tag.c_str(); q.at = f.g.stride.pos + Vec3(0.f, 0.f, 3000.f); q.reach = 100.f; q.by = Weapon::Refrain;
			if (f.ear.real->Answer(q, out)) { ++yes; std::printf("  %s answers in the sky\n", tag.c_str()); }
		}
		CHECKM(yes == 0, "%d tags answer in the sky", yes);
	}
	int asks = 0;
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		const char* tag = CoverOf(w).asks;
		if (!tag || !*tag) { continue; }
		++asks;
		CHECKM(CoverOf(w).known ? !*SignNote(w) : *SignNote(w) != 0, "%s asks for %s, and its note is wrong", GetArm(w).name, tag);
	}
	CHECKM(asks == 41, "%d weapons ask for something", asks);
	// Plates, soil and rafts came after the weapons that ask for them. If somebody takes the last one away, this tells him to say so in ThingsKnown.
	int laid[3] = {};
	for (const WorkMark& m : f.world.marks) { if (m.field.empty()) { laid[0] += m.kind == MarkKind::Plate ? 1 : 0; laid[1] += m.kind == MarkKind::Root ? 1 : 0; laid[2] += m.kind == MarkKind::Raft ? 1 : 0; } }
	const struct { Weapon w; int there; } waits[] = {{Weapon::CrownOfDust, laid[0]}, {Weapon::SeedVault, laid[1]}, {Weapon::Boatwright, laid[2]}};
	for (const auto& q : waits) { CHECKM(CoverOf(q.w).known == (q.there > 0), "the world has %d of what %s asks for, and the list says something else", q.there, GetArm(q.w).name); CHECK(q.there > 0); }
}
} // namespace

int main(int argc, char** argv)
{
	const std::string part = argc > 1 ? argv[1] : "";
	if (part.empty() || part == "blades") { Blades(); }
	if (part.empty() || part == "later") { Tomorrow(); }
	if (part.empty() || part == "shots") { Shots(); }
	if (part.empty() || part == "rest") { Rest(); }
	return Done("arms_world");
}
