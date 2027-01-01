#include "ab/Game.h"
#include <cstdio>

// Scout: hearing, hiding and leaving. Being seen at all is in DuelStealth.cpp.
namespace ab
{
void Duel::CutShort(int encounter, float seconds) { for (Fighter& f : foes) { if (f.encounter == encounter && f.Alive()) { f.search = seconds; } } }

/** Twin Shadow: one ordinary foe close to the last, whichever way he faces, as long as he suspects nothing. */
SlayMark Duel::TwinTarget() const
{
	SlayMark best;
	float low = 460.f;
	for (const Fighter& f : foes)
	{
		if (!f.Alive() || f.aware || f.elite || f.IsBoss() || f.mind != Mind::Calm || f.act != Act::Free || f.kind == Foe::Dummy || f.kind == Foe::Singer || f.kind == Foe::Copy || (f.hidden && f.reveal <= 0.f)) { continue; }
		const float d = Dist2D(f.pos, hero.pos);
		if (d >= low || std::fabs(f.pos.z - hero.pos.z) > 110.f || !Clear(hero.pos + Vec3(0.f, 0.f, 90.f), f.pos + Vec3(0.f, 0.f, 120.f))) { continue; }
		low = d;
		best = {f.id, Way::Behind, true, true};
	}
	return best;
}

namespace
{
constexpr float kHear = 2600.f, kLook = 7000.f, kSlipFor = 480.f, kClimb = 650.f, kCross = 900.f, kMapEnd = 600.f;
/** The nearest point of a line, and how much of the line is left on either side of it. */
struct Foot { Vec3 at, ahead; float off = 1e9f, before = 0.f, after = 0.f; };
Foot On(const std::vector<Vec3>& line, const Vec3& p)
{
	Foot f;
	float run = 0.f;
	for (size_t i = 0; i + 1 < line.size(); ++i)
	{
		const Vec3 a = Flat(line[i]), d = Flat(line[i + 1]) - a;
		const float len = Len(d), t = Clamp01(Dot(Flat(p) - a, d) / std::max(len * len, 1.f)), off = Len(a + d * t - Flat(p));
		if (off < f.off) { f.off = off; f.at = a + d * t; f.ahead = Norm(d); f.before = run + len * t; }
		run += len;
	}
	f.after = run - f.before;
	return f;
}
bool Heavy(const Fighter& f) { return f.kind == Foe::Bulwark || f.kind == Foe::Halberdier || f.role == Role::Shield || f.role == Role::Captain || f.elite; }
const char* Compass8(float yaw) { static const char* n[8] = {"north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"}; return n[static_cast<int>(std::floor(Wrap180(yaw) / 45.f + 8.5f)) % 8]; }
} // namespace

bool Game::SoftGround() const
{
	const Vec3& at = stride.pos;
	if (std::fabs(at.z - World::Height(at.x, at.y)) > 40.f) { return false; }
	const Mat m = World::GroundMat(at.x, at.y, at.z, stride.floorNormal.z);
	return m == Mat::Earth || m == Mat::Grass || m == Mat::Sand || m == Mat::Snow || m == Mat::Mud || m == Mat::Salt || m == Mat::RedEarth;
}

/** Crossings and buried roads follow from the map, so a new shore brings its own. */
void Game::FindWays()
{
	crossings.clear(); buried.clear();
	std::vector<std::vector<Vec3>> lines = world->roads;
	for (const Outpost& o : world->outposts) { if (o.road.size() > 2) { lines.push_back({o.road.begin() + 1, o.road.end()}); } }
	for (const std::vector<Vec3>& line : lines)
	{
		for (const Vec3& p : {line.front(), line.back()})
		{
			Crossroad c;
			c.pos = p;
			for (const std::vector<Vec3>& other : lines)
			{
				const Foot f = On(other, p);
				if (f.off > 400.f) { continue; }
				for (const float s : {1.f, -1.f})
				{
					if ((s > 0.f ? f.after : f.before) < 800.f) { continue; }
					const Vec3 arm = f.ahead * s;
					if (std::none_of(c.arms.begin(), c.arms.end(), [&arm](const Vec3& a) { return Dot(a, arm) > 0.94f; })) { c.arms.push_back(arm); }
				}
			}
			if (c.arms.size() < 3 || std::any_of(crossings.begin(), crossings.end(), [&p](const Crossroad& k) { return Dist2D(k.pos, p) < 800.f; })) { continue; }
			crossings.push_back(c);
		}
	}
	// One road for every region that has a hidden shrine off the roads and a dry, gentle way to it.
	for (int r = 0; r < kRegions; ++r)
	{
		Buried b;
		float longest = 3000.f;
		for (size_t i = 0; i < world->things.size(); ++i)
		{
			const Thing& t = world->things[i];
			if (t.kind != ThingKind::HiddenShrine || t.region != static_cast<Region>(r) || std::fabs(t.pos.z - World::Height(t.pos.x, t.pos.y)) > 120.f) { continue; }
			Foot f;
			for (const std::vector<Vec3>& line : world->roads) { const Foot k = On(line, t.pos); if (k.off < f.off) { f = k; } }
			if (f.off <= longest || f.off > 30000.f) { continue; }
			std::vector<Vec3> way;
			bool good = true;
			int shut = 0; // steps in a row inside something solid. One is a stone to walk round, three are a house
			const int n = std::max(2, static_cast<int>(f.off / 260.f));
			for (int k = 0; k <= n && good; ++k)
			{
				Vec3 p = Mix(f.at, Flat(t.pos), static_cast<float>(k) / static_cast<float>(n));
				p.z = World::Height(p.x, p.y);
				shut = world->Free(p + Vec3(0.f, 0.f, 30.f), 34.f, 150.f) || k == n ? 0 : shut + 1;
				good = shut < 3 && p.z > World::WaterAt(p.x, p.y) + 10.f && (way.empty() || std::fabs(p.z - way.back().z) < 260.f);
				way.push_back(p);
			}
			if (good) { longest = f.off; b.way = std::move(way); b.thing = static_cast<int>(i); }
		}
		if (b.thing < 0) { continue; }
		b.region = static_cast<Region>(r); b.id = std::string("road-") + GetRegion(b.region).id;
		buried.push_back(std::move(b));
	}
}

bool Game::Mapped(const Buried& b) const
{
	return std::any_of(prog.notes.begin(), prog.notes.end(), [&](const std::string& id) { const Thing* t = world->FindThing(id); return t && t->region == b.region; });
}

void Game::Rode(const Vec3& at, const Vec3& dir)
{
	riders.erase(std::remove_if(riders.begin(), riders.end(), [&](const Rider& r) { return clock - r.when > 600.0 || Dist2D(r.at, at) < 400.f; }), riders.end());
	if (riders.size() > 96) { riders.erase(riders.begin()); }
	riders.push_back({at, Norm(Flat(dir)), clock});
}

/** Hoofprint and Old Maps: what the ground still shows. Runs with the other tracks, twice a second. */
void Game::Waymarks()
{
	const Vec3& me = stride.pos;
	int now = -1;
	if (book.Has(Ability::Hoofprint)) { for (size_t i = 0; i < crossings.size(); ++i) { if (Dist2D(crossings[i].pos, me) < kCross && std::fabs(World::Height(me.x, me.y) - me.z) < 300.f) { now = static_cast<int>(i); } } }
	if (now >= 0)
	{
		const Crossroad& c = crossings[static_cast<size_t>(now)];
		// Someone was seen to ride by. Otherwise it was the courier of the nearest garrison, who rides home at dusk.
		const Rider* last = nullptr;
		for (const Rider& r : riders) { if (Dist2D(r.at, c.pos) < 1500.f && clock - r.when < 600.0 && (!last || r.when > last->when)) { last = &r; } }
		Vec3 to;
		std::string home;
		if (last) { to = last->dir; }
		else
		{
			const Outpost* near_ = nullptr;
			for (const Outpost& o : world->outposts) { if (!prog.freed.count(o.id) && (!near_ || Dist2D(o.pos, c.pos) < Dist2D(near_->pos, c.pos))) { near_ = &o; } }
			if (near_) { to = Norm(Flat(near_->pos - c.pos)); home = near_->name; }
		}
		if (Len2D(to) > 0.5f)
		{
			Vec3 arm = c.arms[0];
			for (const Vec3& a : c.arms) { if (Dot(a, to) > Dot(arm, to)) { arm = a; } }
			const Vec3 side(-arm.y, arm.x, 0.f);
			for (int k = 0; k < 16; ++k)
			{
				const Vec3 p = c.pos + arm * (160.f + 130.f * static_cast<float>(k)) + side * (k % 2 ? 24.f : -24.f);
				if (Dist2D(p, me) < TrailSight()) { prints.push_back({p.x, p.y, World::Height(p.x, p.y)}); }
			}
			const std::string say = std::string("The last rider went ") + Compass8(DirYaw(arm)) + (home.empty() ? "." : ", toward " + home + ".");
			if (scout.crossing != now || scout.rode != say) { scout.rode = say; Say(NoteKind::Toast, "Hoofprints", say); }
		}
	}
	scout.crossing = now;
	for (const Buried& b : buried)
	{
		if (!prog.buried.count(b.id) || prog.hidden.count(world->things[static_cast<size_t>(b.thing)].id)) { continue; }
		for (const Vec3& p : b.way) { if (Dist2D(p, me) < TrailSight()) { prints.push_back(p); } }
	}
}

/** Everything of Scout that has to be watched from frame to frame. */
void Game::Scout(float dt)
{
	Hero& h = duel.hero;
	Scouting& s = scout;
	for (Fighter& f : duel.foes) { f.tagged = std::max(0.f, f.tagged - dt); }
	s.exitT = std::max(0.f, s.exitT - dt); s.leftT = std::max(0.f, s.leftT - dt); s.slipT = std::max(0.f, s.slipT - dt);
	s.still = stride.grounded && !Riding() && !stride.Busy() && Len2D(HeroVelocity()) < 25.f && !h.warping ? s.still + dt : 0.f;

	Listen(dt);
	Spy(dt);

	// Veiled Cut. The step waits until the hand is free, and she stays low all the way.
	if (s.slipT > 0.f && h.act == Act::Free && !h.warping && stride.grounded)
	{
		s.slipT = 0.f;
		if (!duel.InFight())
		{
			h.warping = true; h.warpFrom = stride.pos; h.warpTo = s.slip; h.warpT = 0.f; h.warpSpan = Clamp(Dist(s.slip, stride.pos) / 1100.f, 0.16f, 0.45f); h.warpArc = 0.f;
			stride.yaw = DirYaw(s.slip - stride.pos);
			stride.crouched = true;
			hush = std::max(hush, 1.5f);
		}
	}

	// Vanishing Act. She has to be gone from the ledge, and out of the sight of anyone up there who noticed.
	if (s.leftT > 0.f && stride.pos.z < s.leftZ - 90.f && std::none_of(duel.foes.begin(), duel.foes.end(), [&s](const Fighter& f) { return f.encounter == s.left && f.Alive() && f.aware && f.lost <= 0.f; }))
	{
		s.leftT = 0.f;
		duel.CutShort(s.left, 6.f);
	}

	// Roofline.
	if (s.hid && !covered && book.Has(Ability::Roofline) && !Riding()) { Exits(); }
	s.hid = covered;

	// Old Maps: where a road should begin, a moment to compare.
	if (s.still > 1.f && book.Has(Ability::OldMaps) && !duel.InFight())
	{
		for (const Buried& b : buried)
		{
			if (prog.buried.count(b.id) || Dist2D(b.way[0], stride.pos) > kMapEnd || std::fabs(b.way[0].z - stride.pos.z) > 400.f || !Mapped(b)) { continue; }
			prog.buried.insert(b.id);
			events.push_back({Ev::Reveal, b.way[0] + Vec3(0.f, 0.f, 40.f), {}, 0, 0, 0.f, "Old Maps"});
			char say[96];
			std::snprintf(say, sizeof(say), "It runs %s for %d m. Your map shows it now.", Compass8(DirYaw(b.way.back() - b.way[0])), static_cast<int>(Dist2D(b.way[0], b.way.back()) / 100.f));
			Say(NoteKind::Reward, "A buried road", say);
			tracksT = 0.f; wantSave = true;
		}
	}
}

/** A takedown that went all the way opens a door or two. */
void Game::Slain(const Event& e)
{
	const Way way = static_cast<Way>(e.b);
	if (e.v <= 0.f) { return; }
	// The second of two chained takedowns still counts as one out of hiding.
	const bool veiled = way == Way::Hidden || scout.slipT > 0.f;
	scout.slipT = 0.f;
	if (veiled && book.Has(Ability::VeiledCut))
	{
		float low = kSlipFor;
		for (const Vec3& r : reeds)
		{
			const float d = Dist2D(r, stride.pos), z = probe->Ground(r + Vec3(0.f, 0.f, 90.f), 260.f);
			if (d >= low || std::fabs(z - stride.pos.z) > 90.f || !probe->Free({r.x, r.y, z + 14.f}, 32.f, 110.f) || probe->Ray(stride.pos + Vec3(0.f, 0.f, 70.f), Vec3(r.x, r.y, z + 70.f)).hit) { continue; }
			low = d; scout.slip = {r.x, r.y, z}; scout.slipT = 2.f;
		}
	}
	if (way == Way::Ledge && book.Has(Ability::VanishingAct)) { if (const Fighter* f = duel.Find(e.a)) { scout.left = f->encounter; scout.leftT = 3.f; scout.leftZ = stride.pos.z; } }
}

/** Listening Post: after a moment without a sound of her own she hears who walks behind the walls. */
void Game::Listen(float dt)
{
	std::vector<Scouting::Ear>& ears = scout.ears;
	if (!book.Has(Ability::ListeningPost) || scout.still < 1.2f || duel.InFight()) { ears.clear(); return; }
	for (Scouting::Ear& e : ears) { e.t -= dt; }
	ears.erase(std::remove_if(ears.begin(), ears.end(), [](const Scouting::Ear& e) { return e.t <= 0.f; }), ears.end());
	if ((scout.stepT -= dt) > 0.f) { return; }
	scout.stepT = 0.5f;
	const Fighter* loud = nullptr;
	for (const Fighter& f : duel.foes)
	{
		if (!f.Alive() || f.act == Act::Dormant || Len2D(f.vel) < 30.f || Dist2D(f.pos, stride.pos) > kHear || std::fabs(f.pos.z - stride.pos.z) > 900.f) { continue; }
		const auto it = std::find_if(ears.begin(), ears.end(), [&f](const Scouting::Ear& e) { return e.id == f.id; });
		if (it == ears.end()) { ears.push_back({f.id, f.pos, Heavy(f), 1.6f}); } else { it->pos = f.pos; it->t = 1.6f; }
		if (!loud || Dist2D(f.pos, stride.pos) < Dist2D(loud->pos, stride.pos)) { loud = &f; }
	}
	if (loud) { events.push_back({Ev::Footstep, loud->pos, YawDir(loud->yaw), loud->id, 0, 0.f, Heavy(*loud) ? "armor" : "boots"}); }
}

/** Lookout: a leader in the middle of the view, seen from above, is followed for a minute. */
void Game::Spy(float dt)
{
	if (!book.Has(Ability::Lookout)) { return; }
	if ((scout.lookT -= dt) > 0.f) { return; }
	scout.lookT = 0.1f;
	const Vec3 eye = stride.pos + Vec3(0.f, 0.f, 165.f), look = lens.Forward();
	int best = -1;
	float low = 5.f;
	for (const Fighter& f : duel.foes)
	{
		if (!f.Alive() || f.IsBoss() || f.act == Act::Dormant || f.tagged > 50.f || (f.hidden && f.reveal <= 0.f) || eye.z - f.pos.z < 500.f) { continue; }
		// Whoever carries a title: a captain, a patrol leader, a hunter. Without one, whoever walks first.
		bool leads = f.role == Role::Captain || f.title;
		if (!leads && f.role == Role::None && f.encounter >= 0) { leads = true; for (const Fighter& g : duel.foes) { if (g.encounter == f.encounter && g.Alive() && g.id < f.id) { leads = false; break; } } }
		const Vec3 head = f.pos + Vec3(0.f, 0.f, f.height * 0.8f);
		const float d = Dist(eye, head), off = std::acos(Clamp(Dot(Norm(head - lens.eye), look), -1.f, 1.f)) / kDeg;
		if (!leads || d > Survey(kLook) || off > low || probe->Ray(eye, head).hit) { continue; }
		low = off; best = f.id;
	}
	if (best < 0 || best != scout.gaze) { scout.gaze = best; scout.gazeT = 0.f; return; }
	if ((scout.gazeT += 0.1f) < 0.5f) { return; }
	Fighter& f = *duel.Find(best);
	const bool again = f.tagged > 0.f;
	f.tagged = 60.f;
	scout.gaze = -1;
	if (again) { return; }
	events.push_back({Ev::Mark, f.pos + Vec3(0.f, 0.f, f.height), {}, f.id, 0, 0.f, "Lookout"});
	Say(NoteKind::Toast, "Leader marked", "You can follow " + std::string(f.title ? f.title : GetFoe(f.kind).name) + " through walls for a minute.");
}

/** Roofline: the nearest rough wall that can be climbed in one go, or a low edge within a jump. */
void Game::Exits()
{
	const Vec3 chest = stride.pos + Vec3(0.f, 0.f, 120.f);
	float low = 1e9f;
	for (int i = 0; i < 36; ++i)
	{
		const RayHit w = probe->Ray(chest, chest + YawDir(10.f * static_cast<float>(i)) * 2600.f);
		if (!w.hit || std::fabs(w.normal.z) > 0.35f || (w.tags & (ST_NoClimb | ST_Wire | ST_Hot))) { continue; }
		const Vec3 n = Norm(Flat(w.normal)), heel = w.pos + n * 45.f, in = w.pos - n * 50.f;
		const float g = probe->Ground(heel + Vec3(0.f, 0.f, 20.f), 400.f), top = probe->Ground({in.x, in.y, stride.pos.z + kClimb + 60.f}, kClimb + 60.f), rise = top - g;
		if (g < -1e8f || std::fabs(g - stride.pos.z) > 220.f || top < -1e8f || rise < 150.f || rise > ((w.tags & ST_Rough) ? kClimb : 250.f)) { continue; }
		// Room to go up along the wall, and to stand at the end of it.
		if (!probe->Free({in.x, in.y, top + 14.f}, 30.f, 160.f) || probe->Ray(heel, {heel.x, heel.y, top + 60.f}).hit) { continue; }
		const float cost = w.dist + rise * 0.5f;
		if (cost < low) { low = cost; scout.base = {heel.x, heel.y, g}; scout.top = {w.pos.x, w.pos.y, top}; scout.exitT = 6.f; }
	}
}
} // namespace ab
