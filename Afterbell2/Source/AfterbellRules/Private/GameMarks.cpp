// The elements out in the world: bowls, gates, fords, mills and the field trials built from them.
#include "ab/Game.h"

namespace ab
{
namespace
{
constexpr float kBurnAway = 1.6f, kDrift = 210.f, kFreeze = 1900.f, kFloe = 192.f, kPressed = 1.2f;
constexpr int kFloes = 64;
float PointSeg(const Vec3& p, const Vec3& a, const Vec3& b) { Vec3 u, v; return SegSeg(p, p, a, b, u, v); }
bool Fits(const WorkMark& m, const Trial& t) { return m.field.empty() || m.field == t.id; }
} // namespace

const char* MarkHint(const WorkMark& m)
{
	switch (m.kind)
	{
	case MarkKind::Brazier: return m.element == Element::Fire ? "A cold bowl. Cinder Wake would light it." : "A burning bowl. Floodgate would put it out.";
	case MarkKind::Vines: return "Dry creepers, tied in red. Cinder Wake would clear them.";
	case MarkKind::Switch: return "A bronze head. It is waiting for Storm Needle.";
	case MarkKind::Ford: return "Two wave stones and slow water. Stillwater would hold for eight seconds.";
	case MarkKind::Mill: return "The sails still turn. Hollow Gale would turn them.";
	case MarkKind::Raft: return "A raft, high and dry. Floodgate would float it.";
	case MarkKind::Plate: return "The gate stays up for as long as this stays down. A Rampart would hold it, or a weighted pack.";
	case MarkKind::Slab: return "The slab is cracked right through. Rampart would finish it.";
	case MarkKind::Root: return "A root, out of reach. Green Thread would bring it down.";
	case MarkKind::Lens: return "A bronze eye with nothing to look at. First Dawn would wake it.";
	default: return "";
	}
}

bool Game::FormOpen(Element e) const
{
	const int i = static_cast<int>(e);
	// Where no field has been laid out, ten encounters are enough.
	return prog.Has(e) && prog.used[i] >= kElementMastery && (prog.trials.count(FieldId(e)) != 0 || !world->FindThing(FieldId(e)));
}

Vec3 Game::WorksPos(size_t i) const { const Gatework& v = world->works[i]; return Mix(v.shut, v.open, Smooth(0.f, 1.f, marks.works[i])); }
Vec3 Game::RaftPos(size_t i) const
{
	const WorkMark& m = world->marks[i];
	const MarkRun::State& s = marks.marks[i];
	const float way = std::max(Dist2D(m.pos, m.goal), 1.f), k = s.on ? Smooth(0.f, 1.f, Clamp01(s.held / way)) : 0.f;
	Vec3 p = Mix(m.pos, m.goal, k);
	const float afloat = WaterLevel(p) + 14.f;
	p.z = std::max(World::Height(p.x, p.y) + 30.f, k > 0.f ? afloat : -1e9f);
	return p;
}

/** Which bowls throw light on her: those Fire has lit, and those Water has not yet put out. */
void Game::Bowls()
{
	lamps.resize(lampBase);
	for (size_t i = 0; i < world->marks.size(); ++i)
	{
		const WorkMark& m = world->marks[i];
		if (m.kind == MarkKind::Brazier && m.field.empty() && marks.marks[i].on == (m.element == Element::Fire)) { lamps.push_back(m.pos + Vec3(0.f, 0.f, 290.f)); }
	}
}

/** Everything back to what the save says. */
void Game::MarksReset()
{
	marks = MarkRun();
	ArmsReset();
	// Nor does a power left over from the last game come along.
	for (float& c : duel.hero.elementCool) { c = 0.f; }
	duel.hero.infuse = duel.hero.glow = 0.f;
	marks.marks.assign(world->marks.size(), {});
	marks.works.assign(world->works.size(), 0.f);
	for (size_t i = 0; i < world->marks.size(); ++i)
	{
		const WorkMark& m = world->marks[i];
		if (m.kind == MarkKind::Ford || !m.field.empty() || !prog.marks.count(m.id)) { continue; }
		marks.marks[i] = {true, 1.0e4f, 1.0e7f};
	}
	Bowls();
	for (size_t i = 0; i < world->works.size(); ++i) { int left = 0; marks.works[i] = MarksLeft(world->works[i].id, left) > 0 && left == 0 ? 1.f : 0.f; }
	world->ClearLoose();
	Solids();
	CraftReset();
	ReachReset();
}

/** How many marks move this, and how many of them are still to do. */
int Game::MarksLeft(const std::string& id, int& left) const
{
	int all = 0;
	left = 0;
	for (size_t i = 0; i < world->marks.size(); ++i) { if (!id.empty() && world->marks[i].works == id) { ++all; left += marks.marks[i].on ? 0 : 1; } }
	return all;
}

/** One that lies behind a mark was mostly paid for by the mark. */
int Game::NoteWorth(const Vec3& at) const
{
	for (const WorkMark& m : world->marks) { if (m.field.empty() && std::min(Dist2D(m.pos, at), m.kind == MarkKind::Ford ? Dist2D(m.goal, at) : 1.0e9f) < 1600.f) { return 15; } }
	return 60;
}

/** Tells the world what stands where: gates, vines, ice, and the walls she raised. */
void Game::Solids()
{
	for (size_t i = 0; i < world->marks.size(); ++i)
	{
		const WorkMark& m = world->marks[i];
		const MarkRun::State& s = marks.marks[i];
		const int key = kMarkKey + static_cast<int>(i);
		const Vec3 k(m.size, m.size, m.size);
		switch (m.kind)
		{
		case MarkKind::Brazier: world->SetLoose(key, Piece::Brazier, m.pos, m.yaw, k); break;
		case MarkKind::Vines: if (s.on && s.t > kBurnAway) { world->DropLoose(key); } else { world->SetLoose(key, Piece::VineCurtain, m.pos, m.yaw, k); } break;
		case MarkKind::Slab: if (s.on) { world->DropLoose(key); } else { world->SetLoose(key, Piece::CrackedSlab, m.pos, m.yaw, k); } break;
		case MarkKind::Raft: world->SetLoose(key, Piece::Raft, RaftPos(i), m.yaw, k); break;
		case MarkKind::Root: if (s.on && s.t > 0.5f) { world->SetLoose(key, Piece::RootDown, m.pos, m.yaw, k); } else { world->DropLoose(key); } break;
		default: break;
		}
	}
	for (size_t i = 0; i < world->works.size(); ++i) { const Gatework& v = world->works[i]; world->SetLoose(kWorksKey + static_cast<int>(i), v.piece, WorksPos(i), v.yaw, v.scale); }
	const Prop* wall = nullptr;
	for (const Prop& p : duel.props) { if (p.kind == PropKind::Rampart && p.alive && p.life > 0.f) { wall = &p; } }
	const int slabs = wall ? std::max(1, static_cast<int>(std::lround(wall->radius * 2.f / 110.f))) : 0;
	for (int i = 0; i < 4; ++i)
	{
		if (i >= slabs) { world->DropLoose(kWallKey + i); continue; }
		world->SetLoose(kWallKey + i, wall->order == 1 ? Piece::IceWall : Piece::Rampart, wall->pos + YawRight(wall->yaw) * (110.f * (static_cast<float>(i) - static_cast<float>(slabs - 1) * 0.5f)), wall->yaw);
	}
}

Vec3 Game::Roomy(const Vec3& p) const
{
	const auto Room = [this](const Vec3& q) { return world->Free(q + Vec3(0.f, 0.f, 8.f), 32.f, 168.f); };
	if (Room(p)) { return p; }
	// Only what can move is looked at here: a place that was always tight is left as it was.
	world->MuteLoose(kMarkKey, kWallKey + 9, true);
	const bool tight = !Room(p);
	world->MuteLoose(kMarkKey, kWallKey + 9, false);
	if (tight) { return p; }
	for (float up = 60.f; up <= 660.f; up += 60.f)
	{
		const float z = world->Ground(p + Vec3(0.f, 0.f, up), up);
		if (z > p.z && Room({p.x, p.y, z})) { return {p.x, p.y, z}; }
	}
	for (int i = 0; i < 32; ++i)
	{
		const Vec3 q = p + YawDir(45.f * static_cast<float>(i)) * (120.f + 120.f * static_cast<float>(i / 8));
		const float z = world->Ground(q + Vec3(0.f, 0.f, 120.f), 400.f);
		if (z > WaterLevel(q) - 40.f && Room({q.x, q.y, z})) { return {q.x, q.y, z}; }
	}
	return p;
}

/** What the fight needs to know about the place it is in. Runs before each step. */
void Game::MarksReady(const Pad& pad)
{
	// The wall that stands is about to make way for the next one, so it must not be counted as an obstacle to it.
	world->MuteLoose(kWallKey, kWallKey + 9, true);
	duel.lodes.clear(); duel.bystanders.clear();
	for (size_t i = 0; i < world->marks.size(); ++i)
	{
		const WorkMark& m = world->marks[i];
		if (m.kind == MarkKind::Switch && !marks.marks[i].on && Fits(m, trial) && Dist(m.pos, stride.pos) < 2600.f) { duel.lodes.push_back(m.Heart()); }
	}
	if (!pad.cast && !duel.Calling()) { return; }
	// Neither ice nor a raft is ground to raise a wall from: both go away under it.
	const int under = world->LooseUnder(stride.pos);
	const bool afloat = (under >= kIceKey && under < kWallKey) || (under >= kMarkKey && under < kWorksKey && world->marks[static_cast<size_t>(under - kMarkKey)].kind == MarkKind::Raft);
	duel.waterline = afloat ? 1.0e9f : WaterLevel(stride.pos) + (marks.ice.empty() ? 0.f : 14.f);
	for (const Steed* s : {&steed, &guest})
	{
		if (!s->Out() || s->state == Ride::Ridden) { continue; }
		for (const float k : {-75.f, 0.f, 75.f})
		{
			duel.bystanders.push_back(s->pos + YawDir(s->yaw) * k);
			// Nor where one is about to stand.
			if (s->state == Ride::Coming) { duel.bystanders.push_back(s->goal + Norm(Flat(s->goal - s->pos), YawDir(s->yaw)) * k); }
		}
	}
	for (size_t i = 0; i < world->things.size(); ++i)
	{
		const Thing& t = world->things[i];
		if ((t.kind == ThingKind::Resident || t.kind == ThingKind::Evacuee || t.kind == ThingKind::Chorister || t.kind == ThingKind::LostSpirit) && Near(t, stride.pos, 3000.f) && ThingShown(i)) { duel.bystanders.push_back(ThingPos(i)); }
	}
}

/** Lays a path of ice from one wave stone to the other. Casting again starts its eight seconds afresh. */
void Game::Freeze(size_t i)
{
	const WorkMark& m = world->marks[i];
	const int mark_ = static_cast<int>(i);
	const bool back = Dist2D(stride.pos, m.goal) < Dist2D(stride.pos, m.pos);
	const Vec3 a = back ? m.goal : m.pos, b = back ? m.pos : m.goal, dir = Norm(Flat(b - a));
	const float len = Dist2D(a, b);
	std::vector<MarkRun::Ice> old;
	if (!trial.field) { marks.leg = 0; marks.across = false; }
	for (const MarkRun::Ice& e : marks.ice) { if (e.mark == mark_) { old.push_back(e); } }
	marks.ice.erase(std::remove_if(marks.ice.begin(), marks.ice.end(), [mark_](const MarkRun::Ice& e) { return e.mark == mark_; }), marks.ice.end());
	for (int n = 0; n < kFloes; ++n)
	{
		// Counted from the same bank every time, so a second cast renews each floe where it lies.
		const float s = (static_cast<float>(n) + 0.5f) * kFloe;
		if (s > len) { break; }
		Vec3 p = m.pos + Norm(Flat(m.goal - m.pos)) * s;
		p.z = WaterLevel(p) + 5.f;
		// It runs a little way up the bank, so nobody has to wade to it.
		if (World::Height(p.x, p.y) > p.z + 26.f) { continue; }
		const bool had = std::any_of(old.begin(), old.end(), [&p](const MarkRun::Ice& e) { return e.t >= 0.f && Dist2D(e.pos, p) < 1.f; });
		marks.ice.push_back({p, m.yaw, had ? 0.f : -Dot(p - a, dir) / kFreeze, 0.f, mark_, false});
	}
	events.push_back({Ev::Worked, a, dir, static_cast<int>(MarkKind::Ford), 1, len, ""});
}

/** Did anything in this frame reach mark i? */
bool Game::Answers(size_t i, float dt)
{
	const WorkMark& m = world->marks[i];
	MarkRun::State& s = marks.marks[i];
	const Vec3 heart = m.Heart();
	const bool deep = duel.hero.elementDepth[static_cast<int>(m.element)] > 0;
	const auto Seen = [&](const Vec3& from, float slack) { const RayHit h = probe->Ray(from, heart); return !h.hit || Dist(h.pos, heart) < slack; };
	const auto Ahead = [&](const Event& e, float reach, float wide) { return Dist2D(e.pos, heart) < reach && std::fabs(e.pos.z - heart.z) < 700.f && (Dist2D(e.pos, heart) < 120.f || std::fabs(Wrap180(DirYaw(heart - e.pos) - DirYaw(e.dir))) < wide); };
	const auto Wet = [&](float slack)
	{
		for (const Prop& p : duel.props)
		{
			const float d = Dist2D(p.pos, m.pos);
			if (!p.alive || p.life <= 0.f || std::fabs(p.pos.z - m.pos.z) > 260.f) { continue; }
			if (p.kind == PropKind::Whirl && p.order == 0 && d < p.radius + slack) { return true; }
			if (p.kind == PropKind::Surge && d < std::min(900.f * p.t, p.radius) + slack && (d < slack + 60.f || std::fabs(Wrap180(DirYaw(m.pos - p.pos) - p.yaw)) < (p.order ? 80.f : 50.f) + 10.f)) { return true; }
		}
		return false;
	};
	switch (m.kind)
	{
	case MarkKind::Brazier: case MarkKind::Vines:
	{
		if (m.element == Element::Water) { return Wet(90.f); }
		const float side = m.kind == MarkKind::Vines ? 165.f : 60.f;
		for (const Event& e : events) { if (e.type == Ev::Cast && e.a == static_cast<int>(Element::Fire) && Ahead(e, (deep ? 500.f : 420.f) + side, 78.f) && Seen(e.pos, side + 60.f)) { return true; } }
		return std::any_of(duel.props.begin(), duel.props.end(), [&](const Prop& p) { return p.kind == PropKind::Embers && p.alive && p.life > 0.f && Dist2D(p.pos, m.pos) < 90.f + side && std::fabs(p.pos.z - m.pos.z) < 220.f; });
	}
	case MarkKind::Switch:
		return std::any_of(events.begin(), events.end(), [&](const Event& e) { return e.type == Ev::Bolt && PointSeg(heart, e.pos, e.pos + e.dir) < 80.f * m.size; });
	case MarkKind::Mill:
		for (const Event& e : events) { if (e.type == Ev::Cast && e.a == static_cast<int>(Element::Wind) && Ahead(e, (deep ? 760.f : 650.f) + 160.f * m.size, 62.f) && Seen(e.pos, 420.f * m.size)) { return true; } }
		return std::any_of(duel.props.begin(), duel.props.end(), [&](const Prop& p) { return p.kind == PropKind::Whirl && p.order == 1 && p.alive && p.life > 0.f && Dist2D(p.pos, m.pos) < p.radius + 260.f * m.size; });
	case MarkKind::Raft: return Wet(240.f);
	case MarkKind::Plate:
	{
		bool down = false;
		for (const Prop& p : duel.props)
		{
			if (p.kind != PropKind::Rampart || p.order != 0 || !p.alive || p.life <= 0.f) { continue; }
			const Vec3 d = m.pos - p.pos;
			down = down || (std::fabs(Dot(d, YawDir(p.yaw))) < 125.f * m.size && std::fabs(Dot(d, YawRight(p.yaw))) < p.radius + 80.f * m.size && std::fabs(d.z) < 90.f);
		}
		s.held = down ? s.held + dt : 0.f;
		return s.held > kPressed;
	}
	case MarkKind::Slab:
		if (std::any_of(duel.props.begin(), duel.props.end(), [&](const Prop& p) { return p.kind == PropKind::Fissure && p.alive && p.life > 0.f && Dist2D(p.home, m.pos) < 170.f; })) { return true; }
		return std::any_of(events.begin(), events.end(), [&](const Event& e) { return e.type == Ev::Raise && e.b == 0 && Dist2D(e.pos, m.pos) < 320.f; });
	case MarkKind::Root:
		return std::any_of(events.begin(), events.end(), [&](const Event& e) { return e.type == Ev::Bound && e.a < 0 && PointSeg(heart, e.pos, e.pos + e.dir) < 90.f + 60.f * m.size; });
	case MarkKind::Lens:
		return std::any_of(events.begin(), events.end(), [&](const Event& e) { return e.type == Ev::Cast && e.a == static_cast<int>(Element::Light) && duel.hero.glow > 3.5f && Dist(e.pos, heart) < (deep ? 1900.f : 1400.f) && Seen(e.pos, 90.f); });
	default: return false;
	}
}

void Game::MarkDone(size_t i)
{
	const WorkMark& m = world->marks[i];
	const bool out = m.kind == MarkKind::Brazier && m.element == Element::Water;
	marks.marks[i] = {true, 0.f, 0.f};
	events.push_back({Ev::Worked, m.Heart(), YawDir(m.yaw), static_cast<int>(m.kind), m.field.empty() ? 0 : 1, m.size, out ? "out" : ""});
	if (!m.field.empty()) { return; }
	const bool first = prog.marks.insert(m.id).second;
	Bowls();
	int left = 0;
	const int all = MarksLeft(m.works, left);
	if (left > 0) { Say(NoteKind::Toast, m.name, std::to_string(all - left) + " of " + std::to_string(all)); }
	else
	{
		const char* says = "";
		for (const Gatework& v : world->works) { if (v.id == m.works) { says = v.says.c_str(); events.push_back({Ev::Worked, v.shut, YawDir(v.yaw), static_cast<int>(m.kind), 2, v.seconds, ""}); } }
		static const char* alone[kMarkKinds] = {"It burns again.", "The way is open.", "", "", "", "It floats.", "", "The way is open.", "It hangs within reach.", ""};
		Say(NoteKind::Toast, m.name, *says ? says : out ? "The fire is out." : alone[static_cast<int>(m.kind)]);
	}
	if (first) { GiveXp(60, m.name.c_str()); }
	wantSave = true;
}

void Game::MarksTick(float dt)
{
	duel.brisk = trial.field != 0 && !duel.InFight();
	markNear = -1;
	float close = 1300.f;
	const size_t many = events.size();
	for (size_t n = 0; n < many; ++n)
	{
		const Event e = events[n];
		if (e.type != Ev::Cast || e.a != static_cast<int>(Element::Frost)) { continue; }
		for (size_t i = 0; i < world->marks.size(); ++i)
		{
			const WorkMark& m = world->marks[i];
			if (m.kind != MarkKind::Ford || std::fabs(m.pos.z - stride.pos.z) > 500.f || PointSeg(Flat(stride.pos), Flat(m.pos), Flat(m.goal)) > 520.f) { continue; }
			const float off = std::fabs(Wrap180(DirYaw(e.dir) - m.yaw));
			if (off < 62.f || off > 118.f) { Freeze(i); }
		}
	}
	for (size_t i = 0; i < world->marks.size(); ++i)
	{
		const WorkMark& m = world->marks[i];
		MarkRun::State& s = marks.marks[i];
		if (s.on)
		{
			s.t += dt;
			// It drifts as long as nobody stands on it, on two feet or four.
			const auto Bears = [&](const Vec3& feet) { return world->LooseUnder(feet) == kMarkKey + static_cast<int>(i); };
			if (m.kind == MarkKind::Raft && s.held < 1.0e6f && !Bears(stride.pos) && !(steed.Out() && Bears(steed.pos)) && !(guest.Out() && Bears(guest.pos))) { s.held += kDrift * dt; if (s.held > Dist2D(m.pos, m.goal) + 60.f) { s.held = 1.0e7f; } }
			if (!m.field.empty() && (m.field != trial.id || s.t > kFieldHold)) { s = {}; if (m.field == trial.id) { events.push_back({Ev::Worked, m.Heart(), YawDir(m.yaw), static_cast<int>(m.kind), 3, m.size, ""}); } }
			continue;
		}
		const float d = Dist(m.pos, stride.pos);
		if (!Fits(m, trial) || d > 3200.f) { continue; }
		if (m.kind == MarkKind::Ford ? std::min(d, Dist(m.goal, stride.pos)) < std::min(close, 900.f) : d < close) { close = m.kind == MarkKind::Ford ? std::min(d, Dist(m.goal, stride.pos)) : d; markNear = static_cast<int>(i); }
		if (m.kind != MarkKind::Ford && Answers(i, dt)) { MarkDone(i); }
	}
	for (size_t i = 0; i < world->works.size(); ++i)
	{
		int left = 0;
		if (marks.works[i] < 1.f && MarksLeft(world->works[i].id, left) > 0 && left == 0) { marks.works[i] = std::min(1.f, marks.works[i] + dt / std::max(world->works[i].seconds, 0.1f)); }
	}
	Ice(dt);
	Solids();
	Herd(dt);
	// Said once for each kind in a sitting, when there is time to read it.
	if (markNear >= 0 && !duel.InFight() && !trial.On() && hinting)
	{
		const WorkMark& m = world->marks[static_cast<size_t>(markNear)];
		uint32_t& told = markTold;
		const uint32_t bit = 1u << (static_cast<int>(m.kind) + (m.element == Element::Water && m.kind == MarkKind::Brazier ? kMarkKinds : 0));
		if (!(told & bit)) { told |= bit; Say(NoteKind::Hint, prog.Has(m.element) ? m.name : m.name + ", asleep", prog.Has(m.element) ? MarkHint(m) : std::string(GetElement(m.element).name) + " would answer here. " + GetElement(m.element).where + "."); }
	}
}

/** Floes crack, then go. Whoever is still on one is put ashore and not into the river. */
void Game::Ice(float dt)
{
	const int under = stride.grounded && !marks.ice.empty() ? world->LooseUnder(stride.pos) : -1;
	// While she is in the air over a ford the count stands still, so jumping as it goes is no worse than standing.
	const bool above = !stride.grounded && marks.bank >= 0 && stride.gait != Gait::Swim && PointSeg(Flat(stride.pos), Flat(world->marks[static_cast<size_t>(marks.bank)].pos), Flat(world->marks[static_cast<size_t>(marks.bank)].goal)) < 260.f;
	const bool swings = duel.hero.warping;       // into the saddle or out of it: that is decided when she sits or stands
	if (!above && !swings) { marks.footing = std::max(0.f, marks.footing - dt); }
	if (under >= kIceKey && under < kWallKey)
	{
		const int on = (under - kIceKey) / kFloes;
		const WorkMark& f = world->marks[static_cast<size_t>(on)];
		if (marks.bank != on) { marks.side = Dist2D(stride.pos, f.goal) < Dist2D(stride.pos, f.pos) ? 1 : 0; }
		marks.footing = 0.8f; marks.bank = on;
		marks.across = marks.across || std::fabs(Dist2D(stride.pos, f.goal) - Dist2D(stride.pos, f.pos)) < 500.f;
	}
	for (size_t i = 0; i < marks.ice.size();)
	{
		MarkRun::Ice& e = marks.ice[i];
		const float was = e.t;
		e.t += dt;
		const int key = kIceKey + e.mark * kFloes + static_cast<int>(Dist2D(e.pos, world->marks[static_cast<size_t>(e.mark)].pos) / kFloe);
		if (was < 0.f && e.t >= 0.f) { events.push_back({Ev::Thaw, e.pos, {}, key, 2, e.yaw, ""}); }
		if (!e.cracked && e.t > kIceCrack) { e.cracked = true; events.push_back({Ev::Thaw, e.pos, {}, key, 0, e.yaw, ""}); }
		if (e.t >= kIceTime)
		{
			// An animal left standing on it goes to the nearer bank.
			for (Steed* s : {&steed, &guest})
			{
				if (!s->Out() || s->state == Ride::Ridden || world->LooseUnder(s->pos) != key) { continue; }
				const WorkMark& f = world->marks[static_cast<size_t>(e.mark)];
				const bool far_ = Dist2D(s->pos, f.goal) < Dist2D(s->pos, f.pos);
				Vec3 p = far_ ? f.goal : f.pos;
				p.z = World::Height(p.x, p.y);
				Ashore(*s, p, far_ ? f.yaw : f.yaw + 180.f);
			}
			events.push_back({Ev::Thaw, e.pos, {}, key, 1, e.yaw, ""}); world->DropLoose(key); marks.ice.erase(marks.ice.begin() + static_cast<std::ptrdiff_t>(i));
			continue;
		}
		if (e.t >= 0.f) { world->SetLoose(key, Piece::IceSlab, e.pos, e.yaw); }
		++i;
	}
	if (marks.bank < 0 || swings) { return; }
	const WorkMark& m = world->marks[static_cast<size_t>(marks.bank)];
	const float water = WaterLevel(stride.pos);
	// Whoever steps off the side of a floe that still lies there has chosen to swim.
	const auto Still = [&](const MarkRun::Ice& e) { return e.mark == marks.bank && e.t >= 0.f && std::fabs(Dot(e.pos - stride.pos, YawDir(m.yaw))) < 90.f; };
	if (marks.footing > 0.f && under < 0 && stride.pos.z < water - 8.f && World::Height(stride.pos.x, stride.pos.y) < water - 60.f && std::none_of(marks.ice.begin(), marks.ice.end(), Still))
	{
		const bool far_ = Dist2D(stride.pos, m.goal) < Dist2D(stride.pos, m.pos);
		Vec3 p = far_ ? m.goal : m.pos;
		const float z = probe->Ground(p + Vec3(0.f, 0.f, 150.f), 500.f);
		if (z > -1e8f) { p.z = z; }
		events.push_back({Ev::Thaw, stride.pos, {}, -1, 1, 0.f, "ashore"});
		const bool rode = Riding();
		SetDown(p, far_ ? m.yaw : m.yaw + 180.f);
		if (rode) { Ashore(steed, p, stride.yaw); }
		marks.footing = 0.f; marks.leg = -1; marks.bank = -1;
		Say(NoteKind::Toast, "The ice gave way", rode ? "The river sets them both down on the bank." : "The river sets Ren down on the bank.");
	}
	else if (stride.gait == Gait::Swim) { marks.bank = -1; }
	else if (stride.grounded && under < 0 && probe->Ground(stride.pos + Vec3(0.f, 0.f, 40.f), 120.f) > -1e8f)
	{
		// Over the water with dry feet, for the first time.
		const Vec3& other = marks.side ? m.pos : m.goal;
		if (Dist2D(other, stride.pos) < 420.f && prog.marks.insert(m.id).second) { GiveXp(60, m.name.c_str()); wantSave = true; }
		marks.bank = -1;
	}
}

void Game::Ashore(Steed& s, const Vec3& p, float yaw)
{
	const auto There = [&p](const Vec3& q) { return Dist2D(p, q) < 180.f; };
	const Steed& other = &s == &steed ? guest : steed;
	Vec3 to = p;
	bool reach = false;
	if ((There(stride.pos) || (other.Out() && There(other.pos))) && !Steed::FindSpot(*world, *probe, p, yaw, WaterLevel(p), to, reach, ShyOf(s.who) | ST_Ice)) { to = p; }
	s.Wait(to, yaw);
}

/** What rises, drifts or melts under an animal that stands still, or beside it: it is not left in the air, in the river or in stone. */
void Game::Herd(float dt)
{
	herdT = std::max(0.f, herdT - dt);
	for (Steed* s : {&steed, &guest})
	{
		if (s->state != Ride::Waiting) { continue; }
		const float z = probe->Ground(s->pos + Vec3(0.f, 0.f, 60.f), 3000.f), water = WaterLevel(s->pos);
		// The bed of a river, or a shoal when the tide has come in.
		const bool deep = z < water - HabitOf(s->who).ford - 45.f;
		bool move = deep;
		if (!move) { s->pos.z = std::max(z, s->pos.z - 520.f * dt); }
		if (s == &guest && !meet.free) { continue; }          // held fast, or bound to a place
		const auto Room = [&](float girth) { return probe->Free(s->pos + Vec3(0.f, 0.f, 62.f), girth, 130.f); };
		if (!move && !Room(Steed::kGirth))
		{
			world->MuteLoose(kMarkKey, kWallKey + 9, true);
			move = Room(Steed::kGirth);
			world->MuteLoose(kMarkKey, kWallKey + 9, false);
		}
		Vec3 to;
		bool reach = false;
		if (!move || herdT > 0.f) { continue; }
		if (!Steed::FindSpot(*world, *probe, s->pos, s->yaw, water, to, reach, ShyOf(s->who) | ST_Ice)) { herdT = 0.5f; continue; }
		if (deep || !Room(44.f)) { s->Wait(to, s->yaw); } else { s->Stroll(to, 300.f); }
	}
}

// --- Field trials ----------------------------------------------------------------------------------------------------

void Game::StartField(const Thing& t)
{
	Element e = Element::Count;
	for (int i = 0; i < kElements; ++i) { if (t.text == FieldId(static_cast<Element>(i))) { e = static_cast<Element>(i); } }
	if (e == Element::Count) { return; }
	if (!prog.Has(e)) { Say(NoteKind::Denied, std::string(GetElement(e).name) + " still sleeps", GetElement(e).where); return; }
	prog.element = e;
	ApplyLoadout();
	trial = Trial();
	FoldRoads(true);
	trial.id = t.id; trial.field = 1 + static_cast<int>(e); trial.limit = 60.f;
	marks.leg = 0; marks.across = false;
	duel.hero.elementCool[static_cast<int>(e)] = 0.f;
	Say(NoteKind::Title, t.name, FieldRule(e));
}

/** The marks that count towards the running trial: how many there are, how many are awake. */
int Game::FieldCount(int& awake) const
{
	int all = 0;
	awake = 0;
	for (size_t i = 0; i < world->marks.size(); ++i) { if (!trial.id.empty() && world->marks[i].field == trial.id) { ++all; awake += marks.marks[i].on ? 1 : 0; } }
	return all;
}

/** 1 when it is won, -1 when it is lost. */
int Game::FieldTick()
{
	const Element e = static_cast<Element>(trial.field - 1);
	if (e == Element::Frost)
	{
		const Thing* t = world->FindThing(trial.id);
		const WorkMark* ford = nullptr;
		float low = 6000.f;
		for (const WorkMark& m : world->marks) { if (t && m.kind == MarkKind::Ford && Dist2D(m.pos, t->pos) < low) { low = Dist2D(m.pos, t->pos); ford = &m; } }
		if (!ford || marks.leg < 0 || stride.gait == Gait::Swim) { return -1; }
		if (marks.leg == 0 && marks.across && Dist2D(stride.pos, ford->goal) < 330.f && stride.grounded) { marks.leg = 1; marks.across = false; Say(NoteKind::Toast, "Halfway", "Now back."); }
		return marks.leg == 1 && marks.across && Dist2D(stride.pos, ford->pos) < 330.f && stride.grounded ? 1 : 0;
	}
	int awake = 0;
	const int all = FieldCount(awake);
	if (awake != trial.wave) { if (awake > trial.wave && awake < all) { Say(NoteKind::Toast, std::to_string(awake) + " of " + std::to_string(all), ""); } trial.wave = awake; }
	return all > 0 && awake == all ? 1 : 0;
}

/** After a field is won: the second form, or what is still missing. */
void Game::FieldDone(Element e)
{
	ApplyLoadout();
	const ElementDef& d = GetElement(e);
	if (FormOpen(e)) { Say(NoteKind::Title, d.other, std::string(d.otherText) + " Hold guard while casting. On a pad: LB and RT, then A."); return; }
	const int left = kElementMastery - prog.used[static_cast<int>(e)];
	Say(NoteKind::Hint, d.other, "Win " + std::to_string(left) + (left == 1 ? " more fight" : " more fights") + " with " + d.cast + " and its second form is Ren's.");
}
} // namespace ab
