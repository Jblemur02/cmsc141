// The elements out in the world: what each one wakes, what stands still without it, the way round on foot, the field trials,
// and saves taken in the middle of all of it. Everything goes in through the Pad.
#include "ab/Cast.h"
#include "ab/Fx.h"
#include "ab/Prefs.h"
#include "rig.h"
using namespace ab;

static double D(float v) { return static_cast<double>(v); }

// --- A world with the far shore's pieces in it ------------------------------------------------------------------------
/** Bare ground for a test: whatever the shore keeps here is taken away first. */
static void Bare(World& w, float x, float y, float metres)
{
	const Vec3 at = OnLand(x, y);
	const auto Close = [&](const Vec3& p) { return Dist2D(p, at) < metres * kM; };
	w.items.erase(std::remove_if(w.items.begin(), w.items.end(), [&](const Placement& i) { return Close(i.pos); }), w.items.end());
	w.things.erase(std::remove_if(w.things.begin(), w.things.end(), [&](const Thing& t) { return t.kind != ThingKind::Shrine && Close(t.pos); }), w.things.end());
	w.encounters.erase(std::remove_if(w.encounters.begin(), w.encounters.end(), [&](const Encounter& e) { return Close(e.pos); }), w.encounters.end());
}
static void Extra(World& w)
{
	// Water: a raft on the river bank, and a fire that keeps a gate shut.
	Bare(w, 400.f, 232.f, 40.f);
	{ Fieldwork p(w, 408.f, 211.f, 120.f, 3.f); WorkMark& m = p.Add(MarkKind::Raft, "t-raft", "Stranded raft", "", 0.f, 0.f); m.goal = p.At(50.f, 0.f); }
	Bare(w, 404.f, -140.f, 16.f);
	{ Fieldwork p(w, 404.f, -140.f, 0.f, 14.f); p.Put(Piece::GateFrame, 0.f, 0.f); p.Move("t-dam", Piece::Portcullis, 0.f, 0.f, 0.f, 2.9f, "The gate goes up."); p.Add(MarkKind::Brazier, "t-bowl", "Watch fire", "t-dam", 4.f, 4.f).element = Element::Water; }
	// Stone: a plate that opens a gate, and a slab in the way.
	Bare(w, 200.f, -140.f, 16.f);
	{ Fieldwork p(w, 200.f, -140.f, 0.f, 14.f); p.Put(Piece::GateFrame, 0.f, 0.f); p.Move("t-hold", Piece::Portcullis, 0.f, 0.f, 0.f, 2.9f, "The gate goes up."); p.Add(MarkKind::Plate, "t-plate", "Mason's plate", "t-hold", 5.f, 4.f); p.Add(MarkKind::Slab, "t-slab", "Cracked slab", "", 0.f, 8.f); }
	// Wood and Light: a root over a bank, and a lens.
	Bare(w, 44.f, -272.f, 18.f);
	{ Fieldwork p(w, 44.f, -272.f, 0.f, 16.f); p.Add(MarkKind::Root, "t-root", "Old root", "", -4.f, 0.f); }
	Bare(w, 56.f, -992.f, 16.f);
	{ Fieldwork p(w, 56.f, -992.f, 0.f, 14.f); p.Put(Piece::GateFrame, 0.f, 0.f); p.Move("t-eye", Piece::Portcullis, 0.f, 0.f, 0.f, 2.9f, "The gate goes up."); p.Add(MarkKind::Lens, "t-lens", "Bronze lens", "t-eye", 4.f, -4.f); }
	// The four sources.
	static const struct { float x, y; } at[4] = {{-844.f, 160.f}, {-1120.f, -152.f}, {224.f, 628.f}, {1460.f, -200.f}};
	for (int i = 0; i < 4; ++i) { const Element e = static_cast<Element>(4 + i); Bare(w, at[i].x, at[i].y, 12.f); Fieldwork(w, at[i].x, at[i].y, 0.f, 10.f).Source(e, std::string("t-source-") + GetElement(e).id, GetElement(e).where); }
	// And their fields.
	static const struct { float x, y, yaw; } field[4] = {{-1112.f, 292.f, 0.f}, {116.f, -512.f, 0.f}, {-1180.f, 58.f, 0.f}, {1540.f, -272.f, 90.f}};
	// Water has a field of its own in the Reed Delta by now. Two of one element would be six marks for one stone.
	for (int i = 0; i < 4; ++i) { if (w.FindThing(FieldId(static_cast<Element>(4 + i)))) { continue; } const Vec3 mid = OnLand(field[i].x, field[i].y) + YawDir(field[i].yaw) * 1100.f; Bare(w, mid.x / kM, mid.y / kM, 32.f); Fieldwork(w, field[i].x, field[i].y, field[i].yaw, 30.f).Field(static_cast<Element>(4 + i), std::string("Trial of ") + GetElement(static_cast<Element>(4 + i)).name); }
}

// --- Hands ------------------------------------------------------------------------------------------------------------
struct Seen { int n[static_cast<int>(Ev::Sign) + 1] = {}; std::vector<Event> worked, thaw; };
static Seen gSeen;
static void Tick(Rig& r, const Pad& p = {})
{
	r.Tick(p);
	for (const Event& e : r.g.events) { ++gSeen.n[static_cast<int>(e.type)]; if (e.type == Ev::Worked) { gSeen.worked.push_back(e); } if (e.type == Ev::Thaw) { gSeen.thaw.push_back(e); } }
}
static void Run(Rig& r, float s, const Pad& p = {}) { for (float t = 0.f; t < s; t += 1.f / 60.f) { Tick(r, p); } }
static int MarkOf(const Rig& r, const std::string& id) { for (size_t i = 0; i < r.world.marks.size(); ++i) { if (r.world.marks[i].id == id) { return static_cast<int>(i); } } return -1; }
static size_t WorkOf(const Rig& r, const std::string& id) { for (size_t i = 0; i < r.world.works.size(); ++i) { if (r.world.works[i].id == id) { return i; } } return 0; }
static bool On(const Rig& r, const std::string& id) { const int i = MarkOf(r, id); return i >= 0 && r.g.marks.marks[static_cast<size_t>(i)].on; }
static void Fresh(Rig& r)
{
	r.g.NewGame(); r.g.SkipIntro(); r.said.clear(); gSeen = Seen();
	r.g.prog.elements = 0xff; r.g.duel.invincible = true;
	r.g.duel.foes.clear();
}
static void Stand(Rig& r, const Vec3& at, float yaw)
{
	Vec3 p = at;
	const float z = r.world.Ground(at + Vec3(0.f, 0.f, 160.f), 700.f);
	if (z > -1e8f) { p.z = z; }
	r.Teleport(p, yaw); r.g.lens.yaw = yaw; Run(r, 0.25f);
	r.g.duel.ClearFoes(-1);
}
static void LookAt(Rig& r, const Vec3& p)
{
	for (int i = 0; i < 6; ++i) { const Vec3 d = p - r.g.lens.eye; r.g.lens.yaw = DirYaw(d); r.g.lens.pitch = std::atan2(d.z, Len2D(d)) / kDeg; Tick(r); }
}
static void Throw(Rig& r, Element e, bool other = false)
{
	r.g.TakeElement(e);
	r.g.duel.hero.elementCool[static_cast<int>(e)] = 0.f;
	for (int i = 0; i < 60 && r.g.duel.hero.act != Act::Free; ++i) { Tick(r); }
	Pad p; p.cast = true; p.castOther = other;
	Tick(r, p);
}
/** Heads straight for a point. Jumps at what is in the way, and climbs it. Returns the seconds it took, or -1. */
static float Go(Rig& r, const Vec3& to, float seconds, float reach, bool hop = true)
{
	const float start = r.time;
	float stuck = 0.f;
	while (r.time < start + seconds)
	{
		const Stride& s = r.g.stride;
		if (Dist2D(s.pos, to) < reach && std::fabs(s.pos.z - to.z) < 90.f && s.grounded) { return r.time - start; }
		Pad p;
		const Vec3 dir = Norm(Flat(to - s.pos));
		p.move = dir; p.sprint = Dist2D(s.pos, to) > 260.f; p.jumpHeld = true;
		r.g.lens.yaw = DirYaw(dir);
		stuck = Len2D(s.vel) < 90.f && !s.Busy() ? stuck + 1.f / 60.f : 0.f;
		if (s.gait == Gait::Climb || s.gait == Gait::Ledge) { p.move = -s.wall; p.sprint = false; }
		else if (hop && s.gait == Gait::Ground && stuck > 0.12f) { p.jump = true; }
		else if (s.gait == Gait::Air && s.vel.z < 100.f) { p.sprint = false; }
		Tick(r, p);
	}
	return -1.f;
}
/** Leans into something for a while and says how far it got. */
static float Push(Rig& r, const Vec3& dir, float seconds) { const Vec3 a = r.g.stride.pos; Pad p; p.move = dir; Run(r, seconds, p); return Dot(r.g.stride.pos - a, dir); }

// --- The first shore --------------------------------------------------------------------------------------------------
/** Where a player would stand to use a mark. */
static Vec3 Before(const WorkMark& m)
{
	const float far_ = m.kind == MarkKind::Switch ? 700.f : m.kind == MarkKind::Mill ? 620.f * m.size : m.kind == MarkKind::Lens ? 500.f : m.kind == MarkKind::Root ? 420.f : 300.f;
	return m.pos + YawDir(m.yaw) * far_;
}
static void Wake(Rig& r, const std::string& id, Element with)
{
	const WorkMark& m = r.world.marks[static_cast<size_t>(MarkOf(r, id))];
	for (Prop& p : r.g.duel.props) { p.life = 0.f; } // a wall left from the last cast would be in the way
	Stand(r, Before(m), DirYaw(m.pos - Before(m)));
	LookAt(r, m.Heart());
	Throw(r, with); Run(r, 1.9f);
}

static void Shore(Rig& r)
{
	int count[kMarkKinds] = {};
	std::string names;
	for (const WorkMark& m : r.world.marks) { if (m.field.empty() && m.id[1] != '-' && m.pos.y < kFarShore) { ++count[static_cast<int>(m.kind)]; } }
	const int fire = count[0] + count[1];
	std::printf("  first shore: %d bowls, %d creepers, %d switches, %d fords, %d mills, and %d of the other four\n", count[0], count[1], count[2], count[3], count[4], count[5] + count[6] + count[7] + count[8] + count[9]);
	CHECK(fire >= 2 && count[2] >= 2 && count[3] >= 1 && count[4] >= 2);
	// Plates and lenses came later, in yards of their own. Roots, slabs and rafts belong to the far shore.
	CHECK(count[static_cast<int>(MarkKind::Plate)] >= 3 && count[static_cast<int>(MarkKind::Lens)] >= 3);
	CHECK(count[static_cast<int>(MarkKind::Root)] + count[static_cast<int>(MarkKind::Slab)] + count[static_cast<int>(MarkKind::Raft)] == 0);

	for (size_t i = 0; i < r.world.marks.size(); ++i)
	{
		const WorkMark m = r.world.marks[i];
		if (!m.field.empty() || m.kind == MarkKind::Ford || m.kind == MarkKind::Raft || m.kind == MarkKind::Plate) { continue; }
		Fresh(r);
		// Every other element leaves it as it is.
		for (int e = 0; e < kElements; ++e) { if (e != static_cast<int>(m.element) && !(m.kind == MarkKind::Slab && e == 5)) { Wake(r, m.id, static_cast<Element>(e)); CHECKM(!On(r, m.id), "%s answers to %s", m.id.c_str(), GetElement(static_cast<Element>(e)).name); } }
		const int xp = r.g.prog.xp + r.g.prog.level * 100000, saves = r.saves;
		Wake(r, m.id, m.element);
		CHECKM(On(r, m.id), "%s does not answer to %s", m.id.c_str(), GetElement(m.element).name);
		CHECKM(!gSeen.worked.empty() && r.saves > saves && r.g.prog.marks.count(m.id) == 1 && r.g.prog.xp + r.g.prog.level * 100000 > xp, "%s gives nothing", m.id.c_str());
	}
}

/** A shut way, the same way open, and the way round: how long each takes with her own legs. */
static void Shortcuts(Rig& r)
{
	static const struct { const char *note, *works; std::vector<const char*> marks; } sites[] = {{"note-dyers", "", {"vines-dyers"}}, {"note-slag", "gate-slag", {"bowl-slag-left", "bowl-slag-right"}}, {"note-toll", "gate-toll", {"switch-toll"}},
		{"note-rigger", "stair-rigger", {"switch-rigger"}}, {"note-flour", "gate-flour", {"mill-flour"}}, {"note-net", "stair-net", {"mill-net"}}};
	for (const auto& s : sites)
	{
		Fresh(r);
		const Thing* t = r.world.FindThing(s.note);
		CHECKM(t != nullptr, "%s is missing", s.note);
		if (!t) { continue; }
		const bool loft = std::string(s.works).rfind("stair", 0) == 0;
		const Vec3 out = t->pos + YawDir(t->yaw) * (loft ? 1700.f : 1350.f), low(out.x, out.y, World::Height(out.x, out.y));
		// Straight at it, without jumping: something is in the way.
		Stand(r, low, t->yaw + 180.f);
		const float shut = Go(r, t->pos, 5.f, 150.f, false);
		CHECKM(shut < 0.f, "%s stands open", s.note);
		// The slow way: hand over hand, wherever there is a hold.
		float slow = -1.f;
		for (const float turn : {0.f, 90.f, -90.f, 180.f})
		{
			const Vec3 from = t->pos + YawDir(t->yaw + turn) * (loft ? 700.f : 900.f);
			Stand(r, {from.x, from.y, World::Height(from.x, from.y)}, t->yaw + turn + 180.f);
			slow = Go(r, t->pos, 40.f, 150.f);
			if (slow > 0.f) { break; }
		}
		CHECKM(slow > 0.f, "%s cannot be reached without its element: stuck at %.0f of %.0f cm, %s", s.note, D(r.g.stride.pos.z), D(t->pos.z), GaitName(r.g.stride.gait));
		// And with it.
		for (const char* m : s.marks) { Wake(r, m, r.world.marks[static_cast<size_t>(MarkOf(r, m))].element); }
		Run(r, 4.f);
		if (s.works[0]) { CHECKM(r.g.marks.works[WorkOf(r, s.works)] >= 1.f, "%s has not moved", s.works); }
		Stand(r, low, t->yaw + 180.f);
		const float open = Go(r, t->pos, 14.f, 150.f);
		const float full = slow + (loft ? 1000.f : 450.f) / 560.f;
		std::printf("  %-12s open %.1f s, over the top %.1f s\n", s.note, D(open), D(full));
		CHECKM(open > 0.f && open < full - 0.3f, "%s: %.1f s open, %.1f s round", s.note, D(open), D(full));
		CHECKM(r.Press(Verb::Read), "%s cannot be read", s.note);
		CHECK(r.g.NoteWorth(t->pos) == 15);
	}
}

/** The discoveries that were here before are worth what they were. */
static void Worth(Rig& r)
{
	int old = 0, behind = 0;
	// The tally of the saplings lies beside a root bank. It is there for whoever comes by, and not behind the bank.
	for (const Thing& t : r.world.things) { if (t.kind == ThingKind::Discovery && t.id != "note-terrace-count") { (r.g.NoteWorth(t.pos) == 60 ? old : behind)++; } }
	CHECKM(old >= 8 && behind == 7, "%d old notes, %d behind marks", old, behind);
}

/** Whoever stands where a step comes up is lifted by it, and nothing that opens shuts her in. */
static void Rising(Rig& r)
{
	for (size_t i = 0; i < r.world.works.size(); ++i)
	{
		const Gatework& w = r.world.works[i];
		Fresh(r);
		Stand(r, {w.open.x, w.open.y, World::Height(w.open.x, w.open.y)}, w.yaw);
		const float z = r.g.stride.pos.z;
		for (size_t m = 0; m < r.world.marks.size(); ++m) { if (r.world.marks[m].works == w.id) { r.g.marks.marks[m].on = true; } }
		Run(r, 4.f);
		const Vec3 at = r.g.stride.pos;
		CHECK(r.g.marks.works[i] >= 1.f && r.world.Free(at + Vec3(0.f, 0.f, 8.f), 30.f, 165.f));
		if (w.piece == Piece::StoneStep) { CHECKM(at.z > z + 60.f && r.g.stride.grounded, "%s lifts her %.0f cm", w.id.c_str(), D(at.z - z)); }
		CHECK(Push(r, YawDir(w.yaw), 1.5f) > 400.f);
		// A save from before it moved, taken on that very spot, must not wake her inside it.
		Fresh(r);
		Stand(r, {w.open.x, w.open.y, World::Height(w.open.x, w.open.y)}, w.yaw);
		r.g.prog.safe = r.g.stride.pos;
		for (const WorkMark& m : r.world.marks) { if (m.works == w.id) { r.g.prog.marks.insert(m.id); } }
		std::string err; CHECK(r.g.LoadGame(r.g.SaveText(), "", err)); Run(r, 0.3f);
		CHECKM(r.world.Free(r.g.stride.pos + Vec3(0.f, 0.f, 8.f), 30.f, 165.f) && Dist2D(r.g.stride.pos, w.open) < 400.f, "%s: loaded inside it", w.id.c_str());
		CHECK(Push(r, YawDir(w.yaw), 1.5f) > 400.f);
		// The same after a death far from any shrine.
		r.g.prog.rest.clear(); r.g.prog.safe = {w.open.x, w.open.y, World::Height(w.open.x, w.open.y)};
		r.g.Respawn(); Run(r, 0.3f); CHECK(r.world.Free(r.g.stride.pos + Vec3(0.f, 0.f, 8.f), 30.f, 165.f));
	}
}

// --- Ice --------------------------------------------------------------------------------------------------------------
static int Floes(const Rig& r) { int n = 0; for (const MarkRun::Ice& e : r.g.marks.ice) { n += e.t >= 0.f ? 1 : 0; } return n; }
static void Fords(Rig& r)
{
	for (const char* id : {"ford-river"})
	{
		const WorkMark m = r.world.marks[static_cast<size_t>(MarkOf(r, id))];
		const float yaw = DirYaw(m.goal - m.pos), len = Dist2D(m.pos, m.goal);
		const auto Cross = [&](bool ice, bool back)
		{
			struct { float seconds, lowest; bool swam, there; } o{0.f, 1e9f, false, false};
			const Vec3 a = back ? m.goal : m.pos, b = back ? m.pos : m.goal;
			Stand(r, a, back ? yaw + 180.f : yaw);
			LookAt(r, b + Vec3(0.f, 0.f, 60.f));
			if (ice) { Throw(r, Element::Frost); Run(r, 0.55f); }
			const float start = r.time;
			float stuck = 0.f;
			while (r.time < start + 14.f && !o.there)
			{
				const Stride& s = r.g.stride;
				Pad p; p.move = Norm(Flat(b - s.pos)); p.sprint = true; p.jumpHeld = true; r.g.lens.yaw = DirYaw(p.move);
				stuck = Len2D(s.vel) < 90.f && !s.Busy() ? stuck + 1.f / 60.f : 0.f;
				if (s.gait == Gait::Climb || s.gait == Gait::Ledge) { p.move = -s.wall; p.sprint = false; }
				else if (stuck > 0.1f && s.gait == Gait::Ground) { p.jump = true; }
				Tick(r, p);
				o.swam = o.swam || s.gait == Gait::Swim; o.lowest = std::min(o.lowest, s.pos.z - World::WaterAt(s.pos.x, s.pos.y));
				o.there = Dist2D(s.pos, b) < 110.f && s.grounded;
			}
			o.seconds = r.time - start;
			return o;
		};
		Fresh(r);
		const auto dry = Cross(true, false);
		std::printf("  %s, %.0f m: %.1f s over the ice, never below %.0f cm\n", id, D(len / kM), D(dry.seconds), D(dry.lowest));
		CHECKM(dry.there && !dry.swam && dry.lowest > -12.f, "%s cannot be crossed dry", id);
		CHECK(r.g.prog.marks.count(id) == 1);
		CHECKM(r.g.prog.safe.z > World::WaterAt(r.g.prog.safe.x, r.g.prog.safe.y), "a safe place on the ice");
		// Every floe says so well before it goes.
		Run(r, 11.f); CHECK(Floes(r) == 0 && r.g.marks.ice.empty());
		for (const Event& e : gSeen.thaw)
		{
			if (e.b != 1 || e.a < 0) { continue; }
			CHECK(std::count_if(gSeen.thaw.begin(), gSeen.thaw.end(), [&](const Event& c) { return c.a == e.a && c.b == 0; }) == 1);
		}
		// The same steps after it has melted, and with no ice at all, end in the water.
		for (int gone = 0; gone < 2; ++gone)
		{
			Fresh(r);
			if (gone) { Stand(r, m.pos, yaw); Throw(r, Element::Frost); Run(r, 0.5f); CHECK(Floes(r) > 0); Run(r, 11.f); CHECK(Floes(r) == 0); }
			const auto wet = Cross(false, false);
			CHECKM(wet.swam || wet.lowest < -90.f, "%s is dry without ice (%.0f cm)", id, D(wet.lowest));
		}
		// A second cast renews the floes that are left, and turning back works.
		Fresh(r);
		CHECK(Cross(true, true).there);
		// The other elements freeze nothing, and frost across the stream does not either.
		Fresh(r);
		Stand(r, m.pos, yaw);
		for (int e = 0; e < kElements; ++e) { if (e != 2) { LookAt(r, m.goal); Throw(r, static_cast<Element>(e)); Run(r, 0.5f); } }
		CHECK(r.g.marks.ice.empty());
		r.g.lens.yaw = yaw + 90.f; Throw(r, Element::Frost); Run(r, 0.3f); CHECK(r.g.marks.ice.empty());
	}
	{
		// Standing still in the middle: it cracks, it gives, and she is put on the bank and not in the river.
		const WorkMark m = r.world.marks[static_cast<size_t>(MarkOf(r, "ford-river"))];
		Fresh(r);
		Stand(r, m.pos, m.yaw); LookAt(r, m.goal); Throw(r, Element::Frost); Run(r, 0.5f);
		while (Dist2D(r.g.stride.pos, m.pos) < 2300.f && r.time < 1e5f) { Pad p; p.move = YawDir(m.yaw); p.sprint = true; Tick(r, p); }
		CHECK(r.world.LooseUnder(r.g.stride.pos) >= Game::kIceKey && r.g.stride.grounded);
		const float water = World::WaterAt(r.g.stride.pos.x, r.g.stride.pos.y);
		CHECK(r.g.stride.pos.z > water - 3.f);
		// A save here must not bring anybody back to open water.
		const std::string mid = r.g.SaveText();
		int cracked = 0; float warned = -1.f, fell = -1.f, t = 0.f; const float hp = r.g.duel.hero.hp;
		bool swam = false;
		for (int i = 0; i < 700 && fell < 0.f; ++i, t += 1.f / 60.f)
		{
			Tick(r);
			for (const Event& e : r.g.events) { if (e.type == Ev::Thaw && e.b == 0) { ++cracked; if (warned < 0.f && Dist2D(e.pos, r.g.stride.pos) < 130.f) { warned = t; } } if (e.type == Ev::Thaw && e.tag == std::string_view("ashore")) { fell = t; } }
			swam = swam || r.g.stride.gait == Gait::Swim;
		}
		Run(r, 0.4f);
		std::printf("  stranded: the floe under her cracks %.1f s before it goes\n", D(fell - warned));
		CHECK(cracked > 5 && warned >= 0.f && fell > warned + 2.f && !swam);
		CHECK(std::min(Dist2D(r.g.stride.pos, m.pos), Dist2D(r.g.stride.pos, m.goal)) < 260.f && r.g.stride.grounded && r.g.stride.pos.z > water + 20.f && r.g.duel.hero.hp >= hp);
		std::string err;
		CHECK(r.g.LoadGame(mid, "", err)); Run(r, 1.f);
		CHECK(r.g.marks.ice.empty() && r.g.stride.gait != Gait::Swim && r.g.stride.pos.z > World::WaterAt(r.g.stride.pos.x, r.g.stride.pos.y));
		// Jumping as it goes ends on the bank as well, whenever she leaves the ice. Jumping off its side is a swim.
		const auto Middle_ = [&] { Fresh(r); Stand(r, m.pos, m.yaw); LookAt(r, m.goal); Throw(r, Element::Frost); Run(r, 0.5f); for (int i = 0; i < 400 && Dist2D(r.g.stride.pos, m.pos) < 2300.f; ++i) { Pad p; p.move = YawDir(m.yaw); p.sprint = true; Tick(r, p); } Run(r, 0.3f); };
		for (const float early : {0.05f, 0.3f, 0.6f, -1.f})
		{
			Middle_();
			bool jumped = false, ashore = false, wet = false;
			for (int i = 0; i < 660 && !ashore; ++i)
			{
				float left = 9.f;
				for (const MarkRun::Ice& e : r.g.marks.ice) { if (Dist2D(e.pos, r.g.stride.pos) < 110.f) { left = std::min(left, kIceTime - e.t); } }
				Pad p; p.jump = !jumped && left < (early < 0.f ? 6.f : early); jumped = jumped || p.jump; p.jumpHeld = jumped;
				if (early < 0.f && jumped) { p.move = YawRight(m.yaw); p.sprint = true; }
				Tick(r, p);
				for (const Event& e : r.g.events) { ashore = ashore || (e.type == Ev::Thaw && e.tag == std::string_view("ashore")); }
				wet = wet || r.g.stride.gait == Gait::Swim;
			}
			CHECKM(jumped && ashore == (early > 0.f) && wet == (early < 0.f), "a jump %.2f s before the end: ashore %d, swam %d", D(early), ashore ? 1 : 0, wet ? 1 : 0);
		}
		// Nothing is built on ice, by either wall, on it or from the bank.
		Middle_(); Throw(r, Element::Stone); Run(r, 0.4f);
		Stand(r, m.pos, m.yaw); LookAt(r, m.goal); Throw(r, Element::Frost); Run(r, 0.5f); r.g.duel.hero.elementOther[2] = true;
		for (int i = 0; i < 60; ++i) { Pad p; p.move = YawDir(m.yaw); Tick(r, p); }
		Throw(r, Element::Frost, true); Run(r, 0.4f); Throw(r, Element::Stone); Run(r, 0.4f);
		for (const Prop& p : r.g.duel.props) { CHECKM(p.kind != PropKind::Rampart || !p.alive || p.pos.z > World::WaterAt(p.pos.x, p.pos.y) + 14.f, "a wall on the ice, %.0f cm over the water", D(p.pos.z - World::WaterAt(p.pos.x, p.pos.y))); }
		// A horse crosses it at a gallop, and one left standing on it is on the bank when it has gone.
		Fresh(r); Stand(r, m.pos, m.yaw); LookAt(r, m.goal); r.g.steed.Wait(r.g.stride.pos + YawRight(m.yaw) * 110.f, m.yaw);
		{ Pad p; p.mount = true; Tick(r, p); Run(r, 1.f); }
		CHECK(r.g.Riding());
		r.g.TakeElement(Element::Frost); { Pad p; p.cast = true; Tick(r, p); } Run(r, 0.4f);
		const float set = r.time; bool dipped = false;
		while (r.time < set + 8.f && Dist2D(r.g.stride.pos, m.goal) > 160.f) { Pad p; p.move = Norm(Flat(m.goal - r.g.stride.pos)); p.sprint = true; r.g.lens.yaw = m.yaw; Tick(r, p); dipped = dipped || r.g.stride.pos.z < World::WaterAt(r.g.stride.pos.x, r.g.stride.pos.y) - 8.f; }
		CHECKM(r.g.Riding() && !dipped && r.time < set + 7.f, "the ride took %.1f s", D(r.time - set));
		Fresh(r); Stand(r, m.pos, m.yaw); LookAt(r, m.goal); Throw(r, Element::Frost); Run(r, 2.f); r.g.steed.Wait(Mix(m.pos, m.goal, 0.6f) + Vec3(0.f, 0.f, World::WaterAt(m.pos.x, m.pos.y) + 5.f - Mix(m.pos, m.goal, 0.6f).z), m.yaw);
		CHECK(r.world.LooseUnder(r.g.steed.pos) >= Game::kIceKey); Run(r, 9.f);
		CHECKM(r.g.steed.pos.z > World::WaterAt(r.g.steed.pos.x, r.g.steed.pos.y) + 10.f && Dist2D(r.g.steed.pos, m.goal) < 60.f, "the horse stands %.0f cm over open water", D(r.g.steed.pos.z - World::WaterAt(r.g.steed.pos.x, r.g.steed.pos.y)));
		// One that waits on dry land is still there after the river has set Ren down.
		Middle_(); r.g.steed.Wait(m.goal, m.yaw); Run(r, 8.f); CHECK(r.g.steed.state == Ride::Waiting && Dist2D(r.g.steed.pos, m.goal) < 60.f && Dist2D(r.g.stride.pos, m.pos) < 260.f);
	}
}

// --- The wall in the world ---------------------------------------------------------------------------------------------
static void Walls(Rig& r)
{
	const Vec3 field = OnLand(-387.f, 58.f);
	const auto Prop_ = [&](PropKind k) -> const Prop* { for (const Prop& p : r.g.duel.props) { if (p.kind == k && p.alive && p.life > 0.f) { return &p; } } return nullptr; };
	{
		// She cannot walk through it while it stands, and can again when it has gone.
		Fresh(r); Stand(r, field, 0.f); r.g.lens.pitch = -4.f;
		Throw(r, Element::Stone); Run(r, 0.6f);
		const Prop* w = Prop_(PropKind::Rampart);
		CHECK(w != nullptr);
		if (w)
		{
			const Vec3 dir = YawDir(w->yaw), at = w->pos; const float gap = Dot(at - r.g.stride.pos, dir), got = Push(r, dir, 2.f);
			CHECKM(got < gap - 50.f && got > 20.f, "went %.0f cm with the wall at %.0f", D(got), D(gap));
			Run(r, 9.f); CHECK(Prop_(PropKind::Rampart) == nullptr);
			const float free_ = Push(r, dir, 2.f); CHECKM(free_ > 500.f, "%.0f cm after it sank", D(free_));
		}
	}
	{
		// The same for a guard on his way to her: his shortest way is through it, so it costs him time.
		float took[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Fresh(r); Stand(r, field, 0.f);
			if (on) { Throw(r, Element::Stone); Run(r, 0.5f); }
			const int id = r.g.duel.AddFoe(Foe::Watchman, field + Vec3(900.f, 0.f, 0.f), 180.f, -1); r.g.duel.Find(id)->aware = true;
			bool through = false; Vec3 last = r.g.duel.Find(id)->pos;
			while (took[on] < 9.f && Dist2D(last, r.g.stride.pos) > 215.f) { Tick(r); took[on] += 1.f / 60.f; const Fighter* f = r.g.duel.Find(id); if (!f) { break; } through = through || r.g.duel.WallBetween(last + Vec3(0.f, 0.f, 60.f), f->pos + Vec3(0.f, 0.f, 60.f)) >= 0; last = f->pos; }
			CHECK(!through);
		}
		std::printf("  a guard reaches her in %.1f s, with a wall between them in %.1f\n", D(took[0]), D(took[1]));
		CHECK(took[0] < 6.f && took[1] > took[0] + 0.4f);
	}
	{
		// Never across the only way out of a walled yard, however she turns.
		Fresh(r);
		Wake(r, "switch-toll", Element::Lightning); Run(r, 4.f);
		const Thing* t = r.world.FindThing("note-toll");
		int raised = 0;
		for (int k = 0; k < 8; ++k)
		{
			const float yaw = t->yaw + 45.f * static_cast<float>(k);
			Stand(r, t->pos + YawDir(t->yaw) * 260.f, yaw);
			Throw(r, Element::Stone); Run(r, 0.5f);
			raised += Prop_(PropKind::Rampart) ? 1 : 0;
			const float out = Go(r, t->pos + YawDir(t->yaw) * 1250.f, 6.f, 160.f, false);
			// Straight ahead there may be a wall in the way, but there is a way past it.
			if (out < 0.f) { CHECKM(r.Walk(t->pos + YawDir(t->yaw) * 1250.f, 12.f), "shut in, facing %.0f", D(yaw)); }
			for (Prop& p : r.g.duel.props) { p.life = 0.f; }
			Run(r, 0.2f);
		}
		std::printf("  %d of 8 walls found room in a small yard, and she always got out\n", raised);
		CHECK(raised >= 3);
	}
	{
		// Nor inside a resident or the horse, not even when the cast has to wait for a swing to end.
		size_t who = 0;
		while (who < r.world.things.size() && !(r.world.things[who].kind == ThingKind::Resident && r.world.things[who].path.size() < 2 && r.world.things[who].camp < 0)) { ++who; }
		Thing& t = r.world.things[who]; const Vec3 home = t.pos;
		int raised = 0, waited = 0;
		for (int horse = 0; horse < 2; ++horse)
		{
			for (int after = 0; after < 24; ++after)
			{
				Fresh(r); Stand(r, field, 0.f); r.g.lens.pitch = -4.f; r.g.TakeElement(Element::Stone); r.g.duel.hero.elementCool[5] = 0.f;
				if (after) { Pad p; p.light = true; Tick(r, p); Run(r, static_cast<float>(after) / 60.f); }
				const Vec3 at = r.g.stride.pos + YawDir(r.g.stride.yaw) * 205.f;
				if (horse) { r.g.steed.Wait(at, 90.f); } else { t.pos = at; }
				Pad p; p.cast = true; Tick(r, p);
				for (int i = 0; i < 40; ++i)
				{
					const Prop* w = Prop_(PropKind::Rampart);
					if (!w) { Tick(r); continue; }
					const Vec3 d = at - w->pos;
					++raised; waited += i > 0 ? 1 : 0;
					CHECKM(std::fabs(Dot(d, YawDir(w->yaw))) > 60.f || std::fabs(Dot(d, YawRight(w->yaw))) > w->radius + 38.f, "a wall inside %s, %d ticks after the cast", horse ? "the horse" : "a resident", i);
					break;
				}
			}
			t.pos = home;
		}
		CHECKM(raised > 24 && waited > 4, "%d walls, %d of them late", raised, waited);
	}
	{
		// In a save there is no wall, and nobody comes back inside one.
		Fresh(r); Stand(r, field, 0.f); Throw(r, Element::Stone); Run(r, 0.5f);
		std::string err; CHECK(r.g.LoadGame(r.g.SaveText(), "", err)); Run(r, 0.2f);
		CHECK(Prop_(PropKind::Rampart) == nullptr && r.world.Free(r.g.stride.pos + Vec3(0.f, 0.f, 6.f), 32.f, 170.f));
	}
}

// --- The far shore's pieces, in a world of their own -----------------------------------------------------------------------
static void Far(Rig& r)
{
	const auto M = [&](const char* id) -> const WorkMark& { return r.world.marks[static_cast<size_t>(MarkOf(r, id))]; };
	{
		// A raft: dry land without water, afloat with it, still while somebody stands on it, and it holds her.
		const WorkMark m = M("t-raft"); const size_t i = static_cast<size_t>(MarkOf(r, "t-raft"));
		Fresh(r); Stand(r, m.pos + YawDir(m.yaw) * -420.f, m.yaw);
		for (const Element e : {Element::Frost, Element::Wind}) { Throw(r, e); Run(r, 0.6f); }
		CHECK(!On(r, "t-raft"));
		Throw(r, Element::Water); Run(r, 1.2f); CHECK(On(r, "t-raft"));
		Run(r, 9.f);
		const Vec3 mid = r.g.RaftPos(i);
		CHECKM(Dist2D(mid, m.pos) > 900.f && Dist2D(mid, m.goal) > 900.f && std::fabs(mid.z - World::WaterAt(mid.x, mid.y) - 14.f) < 3.f, "raft %.0f cm out, %.0f over the water", D(Dist2D(mid, m.pos)), D(mid.z - World::WaterAt(mid.x, mid.y)));
		r.Teleport(mid + Vec3(0.f, 0.f, 20.f), m.yaw); Run(r, 1.f);
		CHECK(r.g.stride.grounded && r.g.stride.gait != Gait::Swim && r.world.LooseUnder(r.g.stride.pos) == Game::kMarkKey + static_cast<int>(i));
		const Vec3 held = r.g.RaftPos(i); Run(r, 2.f); CHECK(Dist2D(held, r.g.RaftPos(i)) < 1.f);
		// Saved in mid-stream, it is found where it was going.
		std::string err; CHECK(r.g.LoadGame(r.g.SaveText(), "", err)); Run(r, 0.5f); CHECK(On(r, "t-raft") && Dist2D(r.g.RaftPos(i), m.goal) < 5.f && r.g.stride.gait != Gait::Swim);
	}
	{
		// The plate needs a wall that stays: a crack in the ground is not enough, and a moment is not either.
		Fresh(r); const WorkMark m = M("t-plate"); const float yaw = 90.f;
		r.g.prog.used[5] = 10; r.g.prog.trials.insert(FieldId(Element::Stone));
		Stand(r, m.pos - YawDir(yaw) * 195.f, yaw);
		Throw(r, Element::Stone, true); Run(r, 2.5f); CHECK(!On(r, "t-plate"));
		Throw(r, Element::Stone); Run(r, 0.7f); CHECK(!On(r, "t-plate"));
		Run(r, 1.2f); CHECK(On(r, "t-plate"));
		Run(r, 3.f); CHECK(r.g.marks.works[WorkOf(r, "t-hold")] >= 1.f);
	}
	for (const bool rift : {false, true})
	{
		// The slab: solid, then broken by a wall raised against it or by the crack, then open.
		Fresh(r); const WorkMark m = M("t-slab"); const Vec3 dir = YawDir(m.yaw + 180.f);
		if (rift) { r.g.prog.used[5] = 10; r.g.prog.trials.insert(FieldId(Element::Stone)); }
		Stand(r, m.pos - dir * 330.f, m.yaw + 180.f);
		const float shut = Push(r, dir, 1.6f); CHECKM(shut < 320.f, "%.0f cm through a slab", D(shut));
		Stand(r, m.pos - dir * 400.f, m.yaw + 180.f); LookAt(r, m.Heart());
		Throw(r, Element::Stone, rift); Run(r, 1.2f); CHECKM(On(r, "t-slab"), "the slab stands (%s)", rift ? "crack" : "wall");
		for (Prop& p : r.g.duel.props) { p.life = 0.f; }
		Run(r, 0.2f);
		const float open = Push(r, dir, 1.6f); CHECKM(open > 600.f, "%.0f cm after it broke", D(open));
	}
	{
		// The root: nothing to hold on to, then a way up.
		const WorkMark m = M("t-root"); const Vec3 foot = m.pos + YawDir(m.yaw) * 190.f, top = m.pos - YawDir(m.yaw) * 260.f + Vec3(0.f, 0.f, 610.f);
		float up[2] = {};
		for (int on = 0; on < 2; ++on)
		{
			Fresh(r);
			if (on) { Wake(r, "t-root", Element::Wood); CHECK(On(r, "t-root")); Run(r, 0.6f); }
			Stand(r, foot, m.yaw + 180.f);
			const float z = r.g.stride.pos.z;
			Go(r, top, 9.f, 150.f);
			up[on] = r.g.stride.pos.z - z;
		}
		std::printf("  at the root bank she gets %.1f m up, with the root down %.1f\n", D(up[0] / kM), D(up[1] / kM));
		CHECK(up[0] < 330.f && up[1] > 540.f);
	}
	{
		// The sources teach their element, once.
		Fresh(r); r.g.prog.elements = 1; r.g.TakeElement(Element::Lightning);
		for (int e = 4; e < kElements; ++e)
		{
			const Element el = static_cast<Element>(e); const std::string id = std::string("t-source-") + GetElement(el).id;
			Throw(r, el); CHECK(r.g.prog.element != el);
			CHECKM(r.Touch(id, Verb::Wake), "cannot wake %s", id.c_str()); Run(r, 0.3f);
			CHECK(r.g.prog.Has(el) && r.g.prog.element == el);
			CHECK(!r.Press(Verb::Wake));
		}
	}
}

// --- Field trials ---------------------------------------------------------------------------------------------------------
/** Walks a field from mark to mark, casting where a player would. */
static bool Play(Rig& r, Element e, float slack)
{
	const std::string id = FieldId(e);
	std::vector<WorkMark> todo;
	for (const WorkMark& m : r.world.marks) { if (m.field == id) { todo.push_back(m); } }
	// The far one in the middle first.
	std::sort(todo.begin(), todo.end(), [&](const WorkMark& a, const WorkMark& b) { return Dist2D(a.pos, r.g.stride.pos) < Dist2D(b.pos, r.g.stride.pos); });
	if (todo.size() == 3) { std::swap(todo[1], todo[2]); }
	const float near_ = e == Element::Lightning ? 1300.f : e == Element::Fire ? 330.f : e == Element::Wind ? 480.f : e == Element::Water ? 430.f : e == Element::Stone ? 196.f : e == Element::Wood ? 420.f : 900.f;
	for (size_t i = 0; i < todo.size() && r.g.trial.On(); ++i)
	{
		const WorkMark& m = todo[i];
		// Mills and roots have a front.
		const Vec3 spot = m.kind == MarkKind::Mill || m.kind == MarkKind::Root ? m.pos + YawDir(m.yaw) * near_ : m.pos + Norm(Flat(r.g.stride.pos - m.pos)) * near_;
		for (int k = 0; k < 900 && r.g.trial.On() && Dist2D(r.g.stride.pos, spot) > 45.f && !(near_ > 800.f && Dist2D(r.g.stride.pos, m.pos) < near_); ++k)
		{
			Vec3 d = Norm(Flat(spot - r.g.stride.pos));
			// Round whatever stands on the straight line.
			for (const WorkMark& o : todo) { const Vec3 to = Flat(o.pos - r.g.stride.pos); if (Len2D(to) < 300.f && Dot(Norm(to), d) > 0.5f && Dist2D(o.pos, spot) > 120.f) { d = Norm(d + YawRight(DirYaw(to)) * (Dot(YawRight(DirYaw(to)), d) >= 0.f ? 1.4f : -1.4f)); } }
			Pad p; p.move = d; p.sprint = Dist2D(r.g.stride.pos, spot) > 300.f; Tick(r, p);
		}
		LookAt(r, m.kind == MarkKind::Plate ? m.pos + Vec3(0.f, 0.f, 60.f) : m.Heart());
		for (int k = 0; k < 500 && r.g.trial.On() && (r.g.duel.hero.elementCool[static_cast<int>(e)] > 0.f || r.g.duel.hero.act != Act::Free); ++k) { Tick(r); }
		r.g.lens.yaw = DirYaw(m.Heart() - r.g.lens.eye);
		Pad p; p.cast = true; Tick(r, p); Run(r, e == Element::Stone ? 1.8f : 0.5f);
		if (slack > 0.f && i == 0) { Run(r, slack); }
	}
	Run(r, 1.f);
	return !r.g.trial.On();
}
static void Fields(Rig& r)
{
	for (int e = 0; e < kElements; ++e)
	{
		const Element el = static_cast<Element>(e); const std::string id = FieldId(el);
		const Thing* t = r.world.FindThing(id);
		CHECKM(t != nullptr, "no field stone for %s", GetElement(el).name);
		if (!t) { continue; }
		// Asleep, it says where the element waits.
		Fresh(r); r.g.prog.elements = e == 0 ? 0u : 1u; CHECK(r.Touch(id, Verb::Trial)); CHECK(!r.g.trial.On() && r.Said(NoteKind::Denied, "sleeps") == 1);
		const auto Begin = [&] { r.g.duel.ClearFoes(-1); CHECK(r.Touch(id, Verb::Trial)); CHECK(r.g.trial.On() && r.g.trial.field == 1 + e && r.g.prog.element == el); };
		const auto Win = [&]
		{
			if (el != Element::Frost) { return Play(r, el, 0.f); }
			// Over and back, with one cast each way.
			const WorkMark m = r.world.marks[static_cast<size_t>(MarkOf(r, "ford-river"))];
			for (int leg = 0; leg < 2 && r.g.trial.On(); ++leg)
			{
				const Vec3 a = leg ? m.goal : m.pos, b = leg ? m.pos : m.goal;
				Go(r, {a.x, a.y, World::Height(a.x, a.y)}, 8.f, 120.f);
				LookAt(r, b);
				for (int k = 0; k < 500 && r.g.duel.hero.elementCool[2] > 0.f; ++k) { Tick(r); }
				Pad p; p.cast = true; Tick(r, p); Run(r, 0.55f);
				Go(r, {b.x, b.y, World::Height(b.x, b.y)}, 10.f, 200.f);
			}
			Run(r, 0.5f);
			return !r.g.trial.On();
		};
		// Lost by waiting: nothing is given, and the marks go back to sleep.
		Fresh(r); Begin();
		const int points = r.g.prog.Points(), level = r.g.prog.level;
		Run(r, 61.f); CHECK(!r.g.trial.On() && r.g.prog.trials.count(id) == 0 && r.Said(NoteKind::Denied, "Out of time") == 1 && r.g.prog.level == level && r.g.prog.Points() == points);
		if (el != Element::Frost)
		{
			// One at a time is too slow: the first has gone out again when the last wakes.
			Begin(); Play(r, el, 10.f); int awake = 0; const int all = r.g.FieldCount(awake); CHECKM(r.g.trial.On() && all == 3 && awake < 3, "%s was won with a rest in the middle", GetElement(el).name);
			// A save in the middle keeps nothing of it.
			std::string err; CHECK(r.g.LoadGame(r.g.SaveText(), "", err)); Run(r, 0.2f); CHECK(!r.g.trial.On()); for (size_t i = 0; i < r.world.marks.size(); ++i) { CHECK(r.world.marks[i].field.empty() || !r.g.marks.marks[i].on); }
			r.g.duel.invincible = true;
		}
		else
		{
			// Swimming does not count.
			Begin(); const WorkMark m = r.world.marks[static_cast<size_t>(MarkOf(r, "ford-river"))]; Go(r, m.goal, 25.f, 200.f); CHECK(!r.g.trial.On() && r.g.prog.trials.count(id) == 0);
			// Nor does the long way round by land.
			Begin(); for (const Vec3& b : {m.goal, m.pos}) { r.Teleport({b.x, b.y, World::Height(b.x, b.y)}, m.yaw); Run(r, 0.5f); } CHECK(r.g.trial.On() && r.g.marks.leg == 0); r.g.trial = Trial();
		}
		r.said.clear();
		Begin();
		const float start = r.time; const bool won = Win(); const float took = r.time - start;
		CHECKM(won && r.g.prog.trials.count(id) == 1 && r.g.prog.level > level, "%s: %s", GetElement(el).name, won ? "nothing given" : "not won");
		std::printf("  %-24s %.0f s of 60\n", t->name.c_str(), D(took));
		// Won once it has paid. Winning it again is a few seconds' work and pays like it.
		{ Progress& g = r.g.prog; const int was = g.level; g.trials.insert(id); int again = 0; for (int k = 0; k < 3; ++k) { Begin(); again += Win() ? 1 : 0; } CHECKM(again == 3 && g.level <= was + 1, "three more rounds: %d won, %d levels", again, g.level - was); r.said.clear(); g.trials.erase(id); Begin(); CHECK(Win()); }
		// The second form wants ten encounters as well, and says how many are left.
		CHECK(!r.g.FormOpen(el) && !r.g.duel.hero.elementOther[e] && r.Said(NoteKind::Hint, "more fights") == 1);
		r.g.prog.used[e] = kElementMastery;
		std::string err; CHECK(r.g.LoadGame(r.g.SaveText(), "", err)); Run(r, 0.1f);
		CHECK(r.g.FormOpen(el) && r.g.duel.hero.elementOther[e] && r.g.duel.hero.elementDepth[e] == 1);
		r.g.prog.trials.erase(id); CHECK(!r.g.FormOpen(el));
	}
}

/** Through the keys and the buttons: the first form, and the second only once it is earned. */
static void Hands_(Rig& r)
{
	static constexpr PropKind left[kElements] = {PropKind::Count, PropKind::Embers, PropKind::Rampart, PropKind::Whirl, PropKind::Whirl, PropKind::Fissure, PropKind::Hedge, PropKind::Mirage};
	for (const bool pad : {false, true})
	{
		for (int e = 0; e < kElements; ++e)
		{
			for (int stage = 0; stage < 4; ++stage)
			{
				// 0 nothing earned, 1 ten fights, 2 ten fights and the field, 3 the same without the guard.
				Fresh(r); Stand(r, OnLand(-387.f, 58.f), 0.f); r.g.lens.pitch = -6.f;
				r.g.prog.used[e] = stage > 0 ? kElementMastery : 0; if (stage > 1) { r.g.prog.trials.insert(FieldId(static_cast<Element>(e))); }
				r.g.TakeElement(static_cast<Element>(e));
				Prefs prefs; Controls c; int spears = 0, casts = 0, wheel = 0, jumps = 0;
				for (int i = 0; i < 60; ++i)
				{
					Hands h; h.gamepad = pad;
					const auto Down = [&](Bind b, int from, int to) { h.down[static_cast<int>(b)] = i >= from && i < to; };
					if (stage < 3) { Down(Bind::Guard, 4, 40); }
					if (!pad) { Down(Bind::Element, 14, 19); }
					else if (stage < 3) { Down(Bind::Heavy, 14, 30); Down(Bind::Jump, 18, 22); }
					else { Down(Bind::Guard, 10, 40); Down(Bind::Heavy, 14, 19); }
					Tick(r, c.Read(1.f / 60.f, h, r.g, prefs));
					wheel += r.g.wheel != 0 ? 1 : 0; jumps += r.g.stride.gait == Gait::Air ? 1 : 0;
					for (const Event& v : r.g.events) { casts += v.type == Ev::Cast ? 1 : 0; spears += v.type == Ev::Bolt && v.tag == std::string_view("spear") ? 1 : 0; }
				}
				int props = 0; for (const Prop& p : r.g.duel.props) { props += p.kind == left[e] && (p.kind != PropKind::Rampart || p.order == 1) && (p.kind != PropKind::Whirl || p.order == (e == 3 ? 1 : 0)) ? 1 : 0; }
				const bool second = e == 0 ? spears > 0 : props > 0;
				CHECKM(casts == 1 && wheel == 0 && jumps == 0, "%s %s stage %d: %d casts, wheel %d, air %d", pad ? "pad" : "keys", GetElement(static_cast<Element>(e)).name, stage, casts, wheel, jumps);
				CHECKM(second == (stage == 2), "%s %s stage %d: second form %d", pad ? "pad" : "keys", GetElement(static_cast<Element>(e)).name, stage, second ? 1 : 0);
			}
		}
	}
}

/** Half-done things, saved and brought back. */
static void Keep(Rig& r)
{
	std::string err;
	Fresh(r);
	Wake(r, "bowl-slag-left", Element::Fire);
	CHECK(On(r, "bowl-slag-left") && !On(r, "bowl-slag-right") && r.g.marks.works[WorkOf(r, "gate-slag")] == 0.f && r.Said(NoteKind::Toast, "1 of 2") == 1);
	CHECK(r.g.LoadGame(r.g.SaveText(), "", err)); Run(r, 0.2f);
	CHECK(On(r, "bowl-slag-left") && !On(r, "bowl-slag-right") && r.g.marks.works[WorkOf(r, "gate-slag")] == 0.f);
	const WorkMark m = r.world.marks[static_cast<size_t>(MarkOf(r, "bowl-slag-right"))];
	Stand(r, Before(m), m.yaw + 180.f); LookAt(r, m.Heart()); r.g.prog.elements = 0xff; Throw(r, Element::Fire); Run(r, 1.f);
	const float half = r.g.marks.works[WorkOf(r, "gate-slag")];
	CHECKM(half > 0.05f && half < 0.95f, "%.2f", D(half));
	const std::string text = r.g.SaveText();
	CHECK(r.g.LoadGame(text, "", err)); Run(r, 0.1f); CHECK(r.g.marks.works[WorkOf(r, "gate-slag")] == 1.f);
	// The same file twice is the same place.
	CHECK(r.g.LoadGame(r.g.SaveText(), "", err)); CHECK(r.g.prog.marks.size() == 2);
	// A save from before any of this has no such list, and opens with everything asleep.
	Fresh(r); const std::string old = r.g.SaveText(); CHECK(old.find("\"marks\"") == std::string::npos);
	Wake(r, "switch-toll", Element::Lightning); Run(r, 4.f); CHECK(r.g.SaveText().find("\"marks\"") != std::string::npos);
	CHECKM(r.g.LoadGame(old, "", err), "%s", err.c_str()); Run(r, 0.1f); CHECK(r.g.prog.marks.empty() && r.g.marks.works[WorkOf(r, "gate-toll")] == 0.f);
}

/** What the player sees: every state has its own shape, the loose ones are solid where the rules say so, and nothing breaks the budgets. */
static void Sights(Rig& r)
{
	const auto Shown = [&](Piece p, int key = -1) { Cast c; c.Tick(1.f / 60.f, r.g); int n = 0; for (const Model& m : c.models) { n += m.mesh == static_cast<int>(p) && (key < 0 || m.key == key) ? 1 : 0; } std::set<int> keys; for (const Model& m : c.models) { CHECKM(keys.insert(m.key).second, "two models with key %d", m.key); } return n; };
	static const struct { const char* id; Piece off, on; bool vanish; } at[] = {{"bowl-slag-left", Piece::Brazier, Piece::BrazierLit, false}, {"t-bowl", Piece::BrazierLit, Piece::Brazier, false}, {"vines-dyers", Piece::VineCurtain, Piece::VineCurtain, true}, {"t-slab", Piece::CrackedSlab, Piece::CrackedSlab, true}, {"t-root", Piece::RootUp, Piece::RootDown, false}};
	for (const auto& s : at)
	{
		Fresh(r); const int i = MarkOf(r, s.id); const WorkMark m = r.world.marks[static_cast<size_t>(i)];
		Stand(r, Before(m), m.yaw + 180.f);
		CHECKM(Shown(s.off, Cast::kMarkKey + i) == 1, "%s is not shown asleep", s.id);
		Wake(r, s.id, m.element); Run(r, 1.f);
		CHECKM(Shown(s.on, Cast::kMarkKey + i) == (s.vanish ? 0 : 1), "%s is not shown awake", s.id);
	}
	{
		// A bowl is seen by, and she is seen by it: Fire makes the light, Water takes it. A save keeps either.
		for (const char* id : {"bowl-slag-left", "t-bowl"})
		{
			Fresh(r);
			const WorkMark m = r.world.marks[static_cast<size_t>(MarkOf(r, id))];
			const auto Lit = [&] { Stand(r, Before(m), m.yaw + 180.f); Run(r, 2.5f); return r.g.lit; };
			const float was = Lit(); Wake(r, id, m.element); const float is = Lit();
			const std::string save = r.g.SaveText(); std::string err; CHECK(r.g.LoadGame(save, "", err)); r.g.duel.invincible = true;
			const float again = Lit(), dark = std::min(was, is), bright = std::max(was, is);
			CHECKM(bright > dark + 0.08f && (is > was) == (m.element == Element::Fire) && std::fabs(again - is) < 0.03f, "%s: %.2f before, %.2f after, %.2f loaded", id, static_cast<double>(was), static_cast<double>(is), static_cast<double>(again));
		}
	}
	{
		// Fire flares where it takes hold. Where Water puts it out there is no flame at all.
		const auto Hot = [&](const char* tag) { Fresh(r); Stand(r, OnLand(-387.f, 58.f), 0.f); Cast c; Effects fx; r.g.events = {Event{Ev::Worked, r.g.stride.pos + Vec3(300.f, 0.f, 120.f), {1.f, 0.f, 0.f}, static_cast<int>(MarkKind::Brazier), 0, 1.f, tag}}; c.Tick(1.f / 60.f, r.g); fx.Tick(1.f / 60.f, r.g, c); fx.Build(r.g.lens.eye, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, r.g); int n = 0; for (const auto& b : fx.quads) { for (const FxVertex& v : b) { n += v.c.r > 5.f ? 1 : 0; } } return n; };
		const int lit = Hot(""), out = Hot("out"); CHECKM(lit > 40 && out == 0, "%d bright corners lit, %d put out", lit, out);
	}
	{ Fresh(r); const WorkMark m = r.world.marks[static_cast<size_t>(MarkOf(r, "ford-river"))]; Stand(r, m.pos, m.yaw); LookAt(r, m.goal); Throw(r, Element::Frost); Run(r, 3.f); CHECKM(Shown(Piece::IceSlab) > 20, "%d floes", Shown(Piece::IceSlab)); Run(r, 3.2f); CHECK(Shown(Piece::IceCracked) > 5); Run(r, 6.f); CHECK(Shown(Piece::IceCracked) + Shown(Piece::IceSlab) == 0); }
	{
		// Everything at once, for a minute: finite, and inside the budget.
		Fresh(r); Stand(r, OnLand(-387.f, 58.f), 0.f); r.g.duel.invincible = true;
		for (int e = 0; e < kElements; ++e) { r.g.prog.used[e] = 10; r.g.prog.trials.insert(FieldId(static_cast<Element>(e))); }
		Cast c; Effects fx; size_t most = 0; bool finite = true;
		for (int i = 0; i < 60 * 40; ++i)
		{
			Pad p;
			if (i % 40 == 0) { const Element e = static_cast<Element>((i / 40) % kElements); r.g.TakeElement(e); r.g.duel.hero.elementCool[static_cast<int>(e)] = 0.f; p.cast = true; p.castOther = (i / 40) % 16 >= 8; }
			if (i % 300 == 0) { r.g.duel.ClearFoes(-1); for (int k = 0; k < 4; ++k) { const int id = r.g.duel.AddFoe(k % 2 ? Foe::Bulwark : Foe::Husk, r.g.stride.pos + YawDir(90.f * static_cast<float>(k)) * 500.f, 0.f, -1); Fighter* f = r.g.duel.Find(id); f->oil = 9.f; f->wet = 9.f; f->bind = 4.f; } }
			Tick(r, p);
			c.Tick(1.f / 60.f, r.g); fx.Tick(1.f / 60.f, r.g, c); fx.Build(r.g.lens.eye, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, r.g);
			size_t n = 0; for (const auto& b : fx.quads) { n += b.size(); for (const FxVertex& v : b) { finite = finite && std::isfinite(v.p.x) && std::isfinite(v.p.y) && std::isfinite(v.p.z); } }
			most = std::max(most, n);
		}
		std::printf("  all sixteen casts in turn: at most %zu effect vertices\n", most);
		CHECK(finite && most > 200);
	}
}

int main(int argc, char** argv)
{
	Rig r(Extra);
	const std::string only = argc > 1 ? argv[1] : "";
	const auto Part = [&](const char* name, void (*f)(Rig&)) { if (only.empty() || only == name) { std::printf("%s\n", name); std::fflush(stdout); f(r); } };
	Part("shore", Shore); Part("shortcuts", Shortcuts); Part("worth", Worth); Part("rising", Rising); Part("fords", Fords); Part("walls", Walls); Part("far", Far); Part("fields", Fields); Part("hands", Hands_); Part("keep", Keep); Part("sights", Sights);
	return Done("fieldworks");
}
