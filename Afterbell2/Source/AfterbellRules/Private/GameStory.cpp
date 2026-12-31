#include "QuestKit.h"
#include "ab/Game.h"
#include "ab/Sound.h"
#include <cstdio>

// What the longer steps of a quest do in the world: things in his hands, people on the road, herds, waves, decisions, stalls, and a city that has heard about it.
namespace ab
{
namespace
{
constexpr int kEscort = 5000, kDefend = -20;     // names of allies and of the foes in the waves, out of the way of every encounter
constexpr float kArm = 230.f;                    // how near his hands reach
constexpr float kWalkPace = 225.f, kFleePace = 430.f;
int IndexOf(const QuestLog& q, const QuestDef& d) { return static_cast<int>(&d - q.defs.data()); }
bool Has(const std::set<std::string>& s, const std::string& id) { return s.count(id) > 0; }
} // namespace

/** One step over open ground, round what is in the way, and never off a ledge or into deep water. */
Vec3 Game::Tread(const Vec3& from, const Vec3& dir, float far, float wide) const
{
	for (const float turn : {0.f, 35.f, -35.f, 70.f, -70.f, 110.f, -110.f})
	{
		const Vec3 way = YawDir(DirYaw(dir) + turn), q = from + way * far, ahead = from + way * std::max(far, 45.f);
		const float z = probe->Ground(ahead + Vec3(0.f, 0.f, 90.f), 340.f);
		if (z < -1e8f || z < from.z - 190.f || WaterLevel(ahead) > z + 70.f || !probe->Free({ahead.x, ahead.y, z + 40.f}, wide, 110.f)) { continue; }
		const float level = probe->Ground(q + Vec3(0.f, 0.f, 90.f), 340.f);
		return {q.x, q.y, level > -1e8f ? level : from.z};
	}
	return from;
}

// --- Hands ----------------------------------------------------------------------------------------------------------

/** Puts down what he carries, where he stands. */
void Game::SetDown(bool gently)
{
	if (quests.hands.empty()) { return; }
	const std::string item = quests.hands;
	const QuestDef* d = quests.Def(quests.handsFor);
	quests.hands.clear(); quests.handsFor.clear();
	if (!d || !quests.Current(d->id)) { return; }
	const QuestStep& s = *quests.Current(d->id);
	QuestRun& work = quests.Run(*d);
	QuestSave& save = *quests.State(d->id);
	if (!gently && s.fragile)
	{
		// Broken: there is another where it came from.
		work.lies.erase(item); save.lies.erase(item); world->ReturnThing(world->ThingIndex(item));
		notes.push_back({NoteKind::Denied, d->name, s.trouble.empty() ? std::string("It broke. There is another where you found it.") : s.trouble});
		events.push_back({Ev::PropBroken, stride.pos, {}, 0, 0, 0.f, "item"});
		return;
	}
	Vec3 p = stride.pos + YawDir(stride.yaw) * 60.f;
	const float z = probe->Ground(p + Vec3(0.f, 0.f, 90.f), 500.f);
	p = z > -1e8f && z > WaterLevel(p) - 40.f && probe->Free({p.x, p.y, z + 20.f}, 24.f, 60.f) ? Vec3(p.x, p.y, z) : stride.pos;
	// Over open water or empty air it would be gone, so it goes back.
	if (probe->Ground(p + Vec3(0.f, 0.f, 90.f), 500.f) < WaterLevel(p) - 40.f) { work.lies.erase(item); save.lies.erase(item); world->ReturnThing(world->ThingIndex(item)); notes.push_back({NoteKind::Toast, d->name, "The water has carried it back to where it was."}); return; }
	work.lies[item] = p; world->MoveThing(world->ThingIndex(item), p, stride.yaw);
	save.lies[item] = p;
	steps.push_back({Step::Dismount, p});
}

bool Game::WorkCarry(const QuestDef& d, const QuestStep& s, float)
{
	QuestRun& work = quests.Run(d);
	QuestSave& save = *quests.State(d.id);
	if (!work.on)
	{
		// After a load everything he has set down lies where he left it.
		work.on = true;
		for (const std::string& item : s.targets) { const auto at = save.lies.find(item); if (at != save.lies.end() && !save.got.count(item) && item != quests.hands) { work.lies[item] = at->second; world->MoveThing(world->ThingIndex(item), at->second, 0.f); } }
	}
	if (quests.handsFor != d.id || !s.fragile) { return false; }
	for (const StepEvent& e : steps) { if (e.type == Step::HardLand || e.type == Step::Roll || e.type == Step::PerfectRoll || (e.type == Step::Land && e.v > 900.f)) { SetDown(false); return false; } }
	for (const Event& e : events) { if (e.type == Ev::HeroHit || e.type == Ev::HeroDown) { SetDown(false); return false; } }
	return false;
}

// --- Somebody on the road -------------------------------------------------------------------------------------------

bool Game::WorkEscort(const QuestDef& d, const QuestStep& s, float dt)
{
	if (s.way.size() < 2) { return true; }
	QuestRun& work = quests.Run(d);
	QuestSave& save = *quests.State(d.id);
	const int id = kEscort + IndexOf(quests, d), last = static_cast<int>(s.way.size()) - 1;
	if (work.pos.empty())
	{
		// Begun again from a milestone, and he stands there, wherever he was seen last.
		work.pos = {s.way[static_cast<size_t>(std::clamp(save.along, 0, last))]}; work.vel = {Vec3()}; work.hp = 100.f; work.hurt = false;
		world->MoveThing(world->ThingIndex(s.who), work.pos[0], DirYaw(s.way[1] - s.way[0]));
	}
	Vec3& at = work.pos[0];
	const Vec3 before = at;
	const float gap = Dist(at, stride.pos);
	if (gap > 20000.f) { duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [id](const Ally& a) { return a.id == id; }), duel.allies.end()); return false; }
	Ally* self = nullptr;
	for (Ally& a : duel.allies) { if (a.id == id) { self = &a; } }
	if (!self) { duel.allies.push_back({id, at, work.hp, true}); self = &duel.allies.back(); }
	work.hp = self->hp;
	// The nearest one who means harm. Whoever lies in wait on this road is after him as much as after Ren.
	const Fighter* near_ = nullptr;
	for (Fighter& f : duel.foes)
	{
		if (!f.Alive() || f.IsBoss() || f.kind == Foe::Dummy || f.kind == Foe::Singer) { continue; }
		const float r = Dist(f.pos, at);
		const bool ambush = f.encounter >= 0 && f.encounter < static_cast<int>(world->encounters.size()) && std::find(s.foes.begin(), s.foes.end(), world->encounters[static_cast<size_t>(f.encounter)].id) != s.foes.end();
		if (ambush && r < 1300.f && !f.aware) { duel.Rouse(f); }
		if (f.aware && r < 1600.f && (!near_ || r < Dist(near_->pos, at))) { near_ = &f; }
	}
	Vec3 to;
	float pace = 0.f;
	if (near_)
	{
		// He keeps behind Ren, or runs back the way he came. He does not fight.
		work.t = 0.f;
		if (Dist(near_->pos, at) < 800.f)
		{
			const Vec3 back = save.along > 0 || Dist2D(at, s.way[0]) > 200.f ? s.way[static_cast<size_t>(std::clamp(save.along, 0, last))] : at + Flat(at - near_->pos), behind = stride.pos + Norm(Flat(stride.pos - near_->pos)) * 260.f;
			to = Flat((gap < 1500.f ? behind : back) - at); pace = kFleePace;
		}
	}
	else
	{
		work.t += dt;
		self->hp = std::min(100.f, self->hp + 6.f * dt);
		// He goes when the road is quiet and Ren is with him, and not faster than Ren can follow.
		if (gap < 1700.f && work.t > 0.8f) { to = Flat(s.way[static_cast<size_t>(std::min(save.along + 1, last))] - at); pace = kWalkPace * (gap > 1200.f ? 0.7f : 1.f); }
	}
	const float left = Len(to), step = std::min(pace * dt, left);
	if (near_) { work.left = 1e9f; work.stuck = 0.f; }
	else if (pace > 0.f && work.stuck >= 0.f) { if (left < work.left - 40.f) { work.left = left; work.stuck = 0.f; } else if ((work.stuck += dt) > 5.f) { work.stuck = -3.f; } }
	if (work.stuck < 0.f && step > 0.f)
	{
		// He has found no way round, and nobody's errand may end at the corner of a wall. For three seconds he goes straight on, whatever stands there.
		const Vec3 q = at + Norm(to) * step;
		const float z = probe->Ground(q + Vec3(0.f, 0.f, 150.f), 900.f);
		at = {q.x, q.y, z > -1e8f ? std::max(z, WaterLevel(q) - 60.f) : at.z};
		work.stuck = std::min(0.f, work.stuck + dt); work.left = left;
	}
	else if (left > 30.f && step > 0.f) { at = Tread(at, to, step); }
	self->pos = at;
	if (Dist2D(at, before) > 0.f) { world->MoveThing(world->ThingIndex(s.who), at, DirYaw(at - before)); }
	work.vel[0] = dt > 0.f ? (at - before) * (1.f / dt) : Vec3();
	if (!near_ && save.along < last && Dist2D(at, s.way[static_cast<size_t>(save.along) + 1]) < 160.f) { ++save.along; work.left = 1e9f; if (save.along < last) { wantSave = true; } }
	if (self->hp <= 0.f)
	{
		// He is not lost. He has run back to the last place where he felt safe, and that costs the way between.
		duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [id](const Ally& a) { return a.id == id; }), duel.allies.end());
		quests.Fail(d, "Hurt, and gone back to the last safe place on the road. Go there and try again.");
		return false;
	}
	if (save.along >= last)
	{
		duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [id](const Ally& a) { return a.id == id; }), duel.allies.end());
		return true;
	}
	return false;
}

// --- Waves ----------------------------------------------------------------------------------------------------------

bool Game::WorkDefend(const QuestDef& d, const QuestStep& s, float dt)
{
	QuestRun& work = quests.Run(d);
	const QuestSave& save = *quests.State(d.id);
	const int id = kEscort + IndexOf(quests, d), waves = static_cast<int>(s.waves.size());
	const float gap = Dist2D(stride.pos, s.at);
	const auto Leave = [&] { duel.foes.erase(std::remove_if(duel.foes.begin(), duel.foes.end(), [](const Fighter& f) { return f.encounter == kDefend; }), duel.foes.end()); duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [id](const Ally& a) { return a.id == id; }), duel.allies.end()); };
	if (!work.on)
	{
		if (gap > s.reach || std::fabs(stride.pos.z - s.at.z) > 900.f || duel.boss.Active() || trial.On()) { return false; }
		work.on = true; work.wave = static_cast<int>(save.got.size()); work.t = 3.f; work.away = 0.f;
		notes.push_back({NoteKind::Title, d.name, "Hold this place. They are coming."});
	}
	Ally* self = nullptr;
	for (Ally& a : duel.allies) { if (a.id == id) { self = &a; } }
	if (!s.who.empty() && !self) { const Thing* t = world->FindThing(s.who); duel.allies.push_back({id, t ? t->pos : s.at, 140.f, true}); self = &duel.allies.back(); self->scent = 6000.f; }
	work.away = gap > s.reach * 1.7f ? work.away + dt : 0.f;
	if (work.away > 6.f) { Leave(); quests.Fail(d, "You left. They have taken what they wanted and will be back. Go there to try again."); return false; }
	if (self && self->hp <= 0.f) { Leave(); quests.Fail(d, "They got through. Go back and hold it from that wave on."); return false; }
	int alive = 0;
	bool fallen = false;
	for (Fighter& f : duel.foes)
	{
		if (f.encounter != kDefend) { continue; }
		if (!f.Alive()) { fallen = true; continue; }
		++alive;
		// They have come for this place, so they do not give up and go home.
		f.home = s.at; if (!f.aware) { duel.Rouse(f); }
	}
	if (alive > 0) { work.hurt = true; return false; }
	// Gone without a body: he has travelled away and come back, and nobody was beaten. The same ones come again.
	if (work.hurt && !fallen) { work.hurt = false; work.t = 3.f; }
	if (work.hurt)
	{
		work.hurt = false; work.t = 3.f;
		if (work.wave + 1 >= waves) { Leave(); return true; }
		++work.wave;
		quests.Got(d, "wave-" + std::to_string(work.wave));
		wantSave = true;
	}
	if ((work.t -= dt) > 0.f) { return false; }
	const std::vector<Foe>& wave = s.waves[static_cast<size_t>(std::clamp(work.wave, 0, waves - 1))];
	for (size_t k = 0; k < wave.size(); ++k)
	{
		const float a = 360.f * static_cast<float>(k) / static_cast<float>(wave.size()) + 67.f * static_cast<float>(work.wave);
		Vec3 p = s.at;
		for (const float r : {0.95f, 0.75f, 0.55f, 0.35f})
		{
			bool good = false;
			for (const float turn : {0.f, 25.f, -25.f, 50.f, -50.f})
			{
				const Vec3 q = s.at + YawDir(a + turn) * (s.reach * r);
				const float z = probe->Ground(q + Vec3(0.f, 0.f, 400.f), 900.f);
				if (z > -1e8f && std::fabs(z - s.at.z) < 420.f && z > WaterLevel(q) - 30.f && probe->Free({q.x, q.y, z + 20.f}, 34.f, 150.f)) { p = {q.x, q.y, z}; good = true; break; }
			}
			if (good) { break; }
		}
		if (Fighter* f = duel.Find(duel.AddFoe(wave[k], p, DirYaw(s.at - p), kDefend, Scale()))) { f->home = s.at; duel.Rouse(*f); }
	}
	work.hurt = true;
	return false;
}

// --- Herds ----------------------------------------------------------------------------------------------------------

bool Game::WorkHerd(const QuestDef& d, const QuestStep& s, float dt)
{
	if (s.way.size() < 2) { return true; }
	QuestRun& work = quests.Run(d);
	QuestSave& save = *quests.State(d.id);
	const Vec3 pen = s.way.back();
	const size_t n = static_cast<size_t>(std::max(1, s.need));
	if (work.pos.empty())
	{
		// Those that are home stay home. The others stand where they were left.
		const Vec3 at = Len2D(save.spot) > 0.f ? save.spot : s.way[0];
		work.pos.resize(n); work.vel.assign(n, Vec3());
		for (size_t i = 0; i < n; ++i)
		{
			const bool home = Has(save.got, "head-" + std::to_string(i));
			const float a = 137.5f * static_cast<float>(i), r = 190.f * std::sqrt(static_cast<float>(i) + 0.4f);
			const Vec3 q = (home ? pen : at) + YawDir(a) * std::min(r, home ? s.reach * 0.6f : 900.f);
			const float z = probe->Ground(q + Vec3(0.f, 0.f, 300.f), 900.f);
			work.pos[i] = z > -1e8f && WaterLevel(q) < z + 60.f ? Vec3(q.x, q.y, z) : home ? pen : at;
		}
	}
	Vec3 mid; int out = 0;
	for (size_t i = 0; i < n; ++i) { if (!Has(save.got, "head-" + std::to_string(i))) { mid += work.pos[i]; ++out; } }
	if (out == 0) { return true; }
	mid = mid * (1.f / static_cast<float>(out));
	const float gap = Dist2D(mid, stride.pos);
	work.away = gap > 16000.f ? work.away + dt : 0.f;
	if (work.away > 12.f) { save.spot = {}; quests.Fail(d, "Left alone, the herd has walked back to where it came from."); return false; }
	if (gap > 16000.f) { return false; }
	const bool riding = Riding();
	// A rider is something to walk away from. A man on foot is only something to look at.
	const float zone = riding ? 1250.f : 380.f, most = riding ? 640.f : 170.f;
	for (size_t i = 0; i < n; ++i)
	{
		const std::string head = "head-" + std::to_string(i);
		const bool home = Has(save.got, head);
		const Vec3 p = work.pos[i], off = Flat(p - stride.pos);
		const float r = std::max(Len(off), 1.f);
		Vec3 want;
		if (home) { const Vec3 in = Flat(pen - p); if (Len(in) > s.reach * 0.7f) { want = Norm(in) * 160.f; } }
		else
		{
			if (r < zone) { want += off * ((1.f - 0.55f * r / zone) * most / r); }
			const Vec3 in = Flat(mid - p);
			if (Len(in) > 420.f) { want += Norm(in) * std::min(260.f, 0.3f * (Len(in) - 420.f) + 60.f); }
			// The gate of the pen smells of water.
			const Vec3 house = Flat(pen - p);
			if (Len(house) < s.reach * 2.6f) { want += Norm(house) * 120.f; }
		}
		for (size_t k = 0; k < n; ++k) { const Vec3 o = Flat(p - work.pos[k]); const float l = Len(o); if (k != i && l < 190.f && l > 1.f) { want += o * (150.f / l); } }
		const float speed = std::min(Len(want), 700.f);
		work.vel[i] = DampV(work.vel[i], speed > 30.f ? Norm(want) * speed : Vec3(), 3.5f, dt);
		if (Len2D(work.vel[i]) > 12.f) { const Vec3 q = Tread(p, work.vel[i], Len2D(work.vel[i]) * dt, 40.f); if (Dist2D(q, p) < 0.01f) { work.vel[i] = work.vel[i] * 0.5f; } work.pos[i] = q; }
		if (!home && Dist2D(work.pos[i], pen) < s.reach)
		{
			quests.Got(d, head);
			if (quests.Current(d.id) != &s) { quests.Tidy(); return false; } // that was the last one, and the run is gone
			wantSave = true;
		}
	}
	save.spot = mid;
	return false;
}

// --- Every frame ----------------------------------------------------------------------------------------------------

void Game::Story(float dt)
{
	// The wind pushes only on the heights, but a gust goes over the low country at the same time, and a step may wait for it anywhere.
	quests.hour = prog.hour; quests.tide = tideHigh; quests.gust = std::max(WindForce(), gustT < 0.f ? 0.7f * std::sin(Clamp01(-gustT / 2.2f) * 3.14159f) : 0.f); quests.rain = duel.raining ? 1.f : 0.f;
	// Set down before anything that needs both hands. A blow counts, and a ledge, and the saddle. He can swim with it.
	if (!quests.hands.empty() && (Riding() || (stride.Busy() && stride.gait != Gait::Swim) || (duel.hero.act != Act::Free && duel.hero.act != Act::Heal))) { SetDown(duel.hero.act != Act::Stagger && duel.hero.act != Act::GuardBroken && duel.hero.act != Act::Dead); }
	extras.clear();
	for (size_t i = 0; i < quests.defs.size(); ++i)
	{
		const QuestDef& d = quests.defs[i];
		const QuestStep* s = quests.Current(d.id);
		if (!s) { continue; }
		bool done = false;
		switch (s->goal)
		{
		case Goal::Carry: done = WorkCarry(d, *s, dt); break;
		case Goal::Decide: if (!s->targets.empty()) { done = WorkCarry(d, *s, dt); } break;
		case Goal::Escort: done = WorkEscort(d, *s, dt); break;
		case Goal::Defend: done = WorkDefend(d, *s, dt); break;
		case Goal::Herd: done = WorkHerd(d, *s, dt); break;
		case Goal::Wait: done = quests.Holds(s->until) && (s->reach <= 0.f || Dist2D(stride.pos, s->at) < s->reach); break;
		default: break;
		}
		if (done) { quests.Finish(d); continue; }
		const auto it = quests.runs.find(d.id);
		if (it == quests.runs.end()) { continue; }
		const QuestRun& work = it->second;
		const int key = static_cast<int>(i) * 32;
		if (s->goal == Goal::Escort && !work.pos.empty())
		{
			// He himself is drawn as the person he is. What rolls behind him belongs to the step.
			if (s->behind == Piece::Count) { continue; }
			Extra e; e.key = key; e.cart = s->behind; e.pos = work.pos[0]; e.vel = work.vel[0];
			const Vec3 along = s->way[static_cast<size_t>(std::min(quests.State(d.id)->along + 1, static_cast<int>(s->way.size()) - 1))] - s->way[static_cast<size_t>(quests.State(d.id)->along)];
			e.yaw = e.cartYaw = DirYaw(along); e.cartPos = work.pos[0] - YawDir(e.yaw) * 330.f;
			const float z = probe->Ground(e.cartPos + Vec3(0.f, 0.f, 200.f), 500.f); if (z > -1e8f) { e.cartPos.z = z; }
			extras.push_back(e);
		}
		if (s->goal == Goal::Herd) { for (size_t k = 0; k < work.pos.size() && k < 32; ++k) { Extra e; e.key = key + static_cast<int>(k); e.pos = work.pos[k]; e.vel = work.vel[k]; e.yaw = Len2D(e.vel) > 20.f ? DirYaw(e.vel) : 47.f * static_cast<float>(k); e.look = s->beast ? Look::Deer : LookOf(Mount::Flint); e.mule = s->beast ? -1 : static_cast<int>(k); extras.push_back(e); } }
	}
	if ((placeT -= dt) <= 0.f) { placeT = 1.f; PlaceFolk(false); Hails(); quests.Tidy(); }
	if (!asking.choice.empty()) { const ChoiceDef* c = quests.Choice(asking.choice); const Thing* t = c ? world->FindThing(c->side[asking.side].target) : nullptr; if (!t || duel.InFight() || Dist2D(t->pos, stride.pos) > 1200.f + (t->path.size() > 1 ? Dist2D(t->path[0], t->path[1]) : 0.f)) { asking = Doubt(); } }
	// The Ferryman waits for his answer where he was beaten. Walk away, and the question goes with you.
	if (prog.Has(Boss::LastFerryman) && prog.ending == Ending::None && !duel.boss.Active())
	{
		const Arena& a = world->arenas[static_cast<int>(Boss::LastFerryman)];
		const bool there = Dist2D(stride.pos, a.pos) < a.radius && std::fabs(stride.pos.z - a.pos.z) < 700.f;
		if (!there) { choosing = declined = false; }
		else if (!declined && !duel.InFight()) { choosing = true; }
	}
	CityNoise(dt);
	// Places that have a voice of their own while something is true.
	for (size_t i = 0; i < quests.folk.sounds.size(); ++i)
	{
		const FolkSound& f = quests.folk.sounds[i];
		const double every = static_cast<double>(std::max(f.every, 0.5f)), at = clock + 1.7 * static_cast<double>(i);
		if (Dist(f.at, stride.pos) > f.reach || std::floor(at / every) == std::floor((at - static_cast<double>(dt)) / every) || !quests.Holds(f.when)) { continue; }
		events.push_back({Ev::PropHit, f.at, {}, FindSound(f.sound), 0, 0.85f, "place"});
	}
}

/** Moves people to where they stand now, and takes back what a step has let go of. Nobody jumps while Ren can see it. */
void Game::PlaceFolk(bool now)
{
	std::set<int> all;
	for (const FolkPlace& p : quests.folk.places) { all.insert(world->ThingIndex(p.who)); }
	for (const auto& m : world->moved) { all.insert(m.first); }
	for (const int i : all)
	{
		if (i < 0) { continue; }
		const Thing& t = world->things[static_cast<size_t>(i)];
		// Whoever is on the road belongs to his step, and a thing lies where it was put down.
		bool busy = false;
		for (const auto& r : quests.runs) { const QuestStep* s = quests.Current(r.first); busy = busy || r.second.lies.count(t.id) > 0 || (s && s->goal == Goal::Escort && s->who == t.id && !r.second.pos.empty()); }
		if (busy) { continue; }
		const FolkPlace* p = quests.PlaceOf(t);
		const auto was = world->moved.find(i);
		const Vec3 at = p ? p->pos : was != world->moved.end() ? was->second.pos : t.pos;
		if (Dist(at, t.pos) < 1.f) { if (!p && was != world->moved.end()) { world->ReturnThing(i); } continue; }
		if (!now && t.kind == ThingKind::Resident && (Dist2D(t.pos, stride.pos) < 5000.f || Dist2D(at, stride.pos) < 5000.f)) { continue; }
		if (p) { world->MoveThing(i, p->pos, p->yaw, Len2D(p->to) > 0.f ? std::vector<Vec3>{p->pos, p->to} : std::vector<Vec3>()); }
		else { world->ReturnThing(i); }
	}
}
/** Some people do not wait to be asked. */
void Game::Hails()
{
	if (duel.InFight() || quests.folk.hails.empty()) { return; }
	for (size_t k = 0; k < quests.folk.hails.size(); ++k)
	{
		const FolkRule& h = quests.folk.hails[k];
		uint32_t hash = 2166136261u;
		for (const char c : h.when + h.lines[0]) { hash = (hash ^ static_cast<unsigned char>(c)) * 16777619u; }
		const std::string once = "hail-" + h.who + "-" + std::to_string(hash % 9973u);
		if (quests.Fact(once)) { continue; }
		const int i = world->ThingIndex(h.who);
		if (i < 0 || !Near(world->things[static_cast<size_t>(i)], stride.pos, 900.f) || !quests.Holds(h.when) || !ThingShown(static_cast<size_t>(i))) { continue; }
		const Vec3 at = ThingPos(static_cast<size_t>(i));
		if (Dist2D(at, stride.pos) > 850.f || std::fabs(at.z - stride.pos.z) > 400.f) { continue; }
		quests.Learn(once);
		Say(NoteKind::Talk, quests.Name(world->things[static_cast<size_t>(i)]), h.lines[0]);
		return;
	}
}

/** Crownreach by ear: a song from the next street when it remembers, and bolts sliding home when it does not. */
void Game::CityNoise(float dt)
{
	if (prog.ending == Ending::None || World::RegionAt(stride.pos) != Region::Crownreach || duel.InFight() || (noiseT -= dt) > 0.f) { return; }
	const bool kept = prog.ending == Ending::KeepMemories;
	const Thing* who = nullptr;
	float best = 5200.f;
	for (size_t i = 0; i < world->things.size(); ++i)
	{
		const Thing& t = world->things[i];
		if (t.kind != ThingKind::Resident || t.look >= 20 || !Near(t, stride.pos, 5200.f) || !ThingShown(i)) { continue; }
		const float r = Dist2D(ThingWay(i), stride.pos);
		if (r < best) { best = r; who = &t; }
	}
	noiseT = kept ? 26.f : 17.f;
	if (!who) { noiseT = 4.f; return; }
	events.push_back({Ev::PropHit, who->pos + Vec3(0.f, 0.f, 150.f), {}, 0, 0, 1.f, kept ? "song" : "bolt"});
}

// --- What he can do with it -----------------------------------------------------------------------------------------

bool Game::StoryPrompt(float& best)
{
	const auto By = [&](const Vec3& p, float reach) { return Dist2D(p, stride.pos) < reach && std::fabs(p.z - stride.pos.z) < 280.f; };
	if (!quests.hands.empty())
	{
		const QuestDef* d = quests.Def(quests.handsFor);
		const QuestStep* s = d ? quests.Current(d->id) : nullptr;
		if (s && s->goal == Goal::Carry)
		{
			const int i = world->ThingIndex(s->to);
			if (i >= 0 && By(ThingPos(static_cast<size_t>(i)), std::max(kArm, world->things[static_cast<size_t>(i)].reach)))
			{
				const Thing& t = world->things[static_cast<size_t>(i)];
				prompt = {Verb::Place, i, t.kind == ThingKind::Resident ? "Give it to " + quests.Name(t) : "Put it down: " + t.name};
				return true;
			}
		}
		if (s && s->goal == Goal::Decide)
		{
			const ChoiceDef* c = quests.Choice(s->choice);
			for (int k = 0; c && k < 2; ++k) { const int i = world->ThingIndex(c->side[k].target); if (i >= 0 && By(ThingPos(static_cast<size_t>(i)), std::max(kArm, world->things[static_cast<size_t>(i)].reach))) { prompt = {Verb::Decide, i, c->side[k].act}; return true; } }
		}
		const Thing* t = world->FindThing(quests.hands);
		prompt = {Verb::Drop, -1, "Set down: " + (t ? t->name : std::string("it"))};
		return true;
	}
	// It counts like the lamps and wheels of a quest: before a person at the same distance, and not before what is right in front of him.
	const auto Offer = [&](Verb v, int i, const Vec3& at, const std::string& say)
	{
		const float score = Dist2D(at, stride.pos) - 120.f;
		if (By(at, std::max(kArm, world->things[static_cast<size_t>(i)].reach)) && score < best) { best = score; prompt = {v, i, say}; }
	};
	for (const QuestDef& d : quests.defs)
	{
		const QuestStep* s = quests.Current(d.id);
		if (!s || (s->goal != Goal::Carry && s->goal != Goal::Decide)) { continue; }
		for (const std::string& id : s->targets)
		{
			const int i = world->ThingIndex(id);
			if (i < 0 || quests.State(d.id)->got.count(id)) { continue; }
			Vec3 at = world->things[static_cast<size_t>(i)].pos;
			quests.Lies(id, at);
			Offer(Verb::Lift, i, at, "Take up: " + world->things[static_cast<size_t>(i)].name);
		}
		const ChoiceDef* c = s->goal == Goal::Decide && s->targets.empty() ? quests.Choice(s->choice) : nullptr;
		for (int k = 0; c && k < 2; ++k) { const int i = world->ThingIndex(c->side[k].target); if (i >= 0) { Offer(Verb::Decide, i, ThingPos(static_cast<size_t>(i)), c->side[k].act); } }
	}
	return false;
}

/** To sit down and wait, where there is nothing else to do. People and shrines within the same few steps come first. */
void Game::SitPrompt()
{
	if (Riding()) { return; }
	for (const QuestDef& d : quests.defs)
	{
		const QuestStep* s = quests.Current(d.id);
		if (!s || s->goal != Goal::Wait || quests.Until(s->until) || Dist2D(s->at, stride.pos) >= (s->reach > 0.f ? s->reach : 600.f) || std::fabs(s->at.z - stride.pos.z) >= 280.f) { continue; }
		static const char* const words[][2] = {{"low-tide", "Wait for low water"}, {"high-tide", "Wait for high water"}, {"dusk", "Wait until dusk"}, {"night", "Wait until night"}, {"dawn", "Wait until morning"}, {"calm", "Wait for the wind to drop"}, {"wind", "Wait for the wind"}};
		const char* say = nullptr; for (const auto& w : words) { if (s->until == w[0]) { say = w[1]; } }
		// A step can wait for anything that can be true. What an hour on the ground does not bring about is not offered.
		if (!say) { continue; }
		prompt = {Verb::Sit, IndexOf(quests, d), say};
		return;
	}
}

bool Game::StoryUse()
{
	switch (prompt.verb)
	{
	case Verb::Lift:
	{
		if (Riding()) { StepDown(); if (Riding()) { return true; } }
		const std::string id = world->things[static_cast<size_t>(prompt.thing)].id;
		for (const QuestDef& d : quests.defs)
		{
			const QuestStep* s = quests.Current(d.id);
			if (!s || (s->goal != Goal::Carry && s->goal != Goal::Decide) || std::find(s->targets.begin(), s->targets.end(), id) == s->targets.end()) { continue; }
			quests.hands = id; quests.handsFor = d.id;
			quests.Run(d).lies.erase(id);
			steps.push_back({Step::Mount, stride.pos});
			if (s->fragile && quests.Learn("hint-fragile")) { Say(NoteKind::Hint, "Handle with care", "It breaks in a hard fall or under a blow. Set it down before you fight."); }
			else if (quests.Learn("hint-hands")) { Say(NoteKind::Hint, "Both hands full", "Set it down to climb, ride or fight. It stays where you put it."); }
			return true;
		}
		return true;
	}
	case Verb::Place:
	{
		const QuestDef* d = quests.Def(quests.handsFor);
		const std::string item = quests.hands;
		quests.hands.clear(); quests.handsFor.clear();
		if (!d) { return true; }
		QuestSave& save = *quests.State(d->id);
		save.lies.erase(item);
		steps.push_back({Step::Dismount, stride.pos});
		quests.Got(*d, item);
		const Thing& t = world->things[static_cast<size_t>(prompt.thing)];
		if (t.kind == ThingKind::Resident) { const std::string say = quests.Speech(t); if (!say.empty()) { Say(NoteKind::Talk, quests.Name(t), say); } }
		quests.Tidy();
		wantSave = true;
		return true;
	}
	case Verb::Decide:
	{
		int side = 0;
		const std::string id = world->things[static_cast<size_t>(prompt.thing)].id;
		if (const ChoiceDef* c = quests.Offers(id, &side)) { asking = {c->id, side}; }
		return true;
	}
	case Verb::Sit:
	{
		const QuestDef& d = quests.defs[static_cast<size_t>(prompt.thing)];
		const QuestStep* s = quests.Current(d.id);
		if (!s) { return true; }
		if (s->until == "low-tide" || s->until == "high-tide") { tideLeft = 0.f; }
		else if (s->until == "dusk") { SetHour(18.f); }
		else if (s->until == "night") { SetHour(20.5f); }
		else if (s->until == "dawn") { SetHour(6.f); }
		else { gustT = 0.f; if (s->until == "calm") { wind = {}; gustT = 6.f; } }
		Say(NoteKind::Toast, "Time passes", "You sit down until it is time.");
		return true;
	}
	default: return false;
	}
}

void Game::Answer(bool yes)
{
	const Doubt what = asking;
	asking = Doubt();
	const ChoiceDef* c = quests.Choice(what.choice);
	if (!c || !yes || !quests.Chosen(what.choice).empty()) { return; }
	const Thing* t = world->FindThing(c->side[what.side].target);
	quests.hands.clear(); quests.handsFor.clear();
	quests.Decide(what.choice, what.side);
	if (t && t->kind != ThingKind::Resident) { events.push_back({Ev::PropHit, t->pos + Vec3(0.f, 0.f, 90.f), {}, 0, 0, 1.f, "lift"}); }
	ApplyWorld();
	PlaceFolk(false);
	wantSave = true;
}

/** Herbs, stones and salvage go into his bag. For anything else a stall has, the gear decides: see QuestLog::Stocks. */
bool Game::BuyGood(size_t i)
{
	const std::vector<StallGood> v = Goods();
	if (i >= v.size()) { return false; }
	const StallGood& g = v[i];
	if (prog.wardrobe.silver < g.price) { Say(NoteKind::Denied, "Not enough silver"); return false; }
	if (g.ware == "herbs") { const int cap = Tune().healCharges + quests.ExtraHeals(); if (duel.hero.heals >= cap) { Say(NoteKind::Denied, "You are carrying enough"); return false; } ++duel.hero.heals; }
	else if (g.ware == "stones") { if (lures >= kLures) { Say(NoteKind::Denied, "Your pockets are full"); return false; } lures = kLures; }
	else if (g.ware == "salvage") { ++prog.wardrobe.salvage; }
	else { return false; }
	prog.wardrobe.silver -= g.price;
	Say(NoteKind::Toast, g.name, "Bought.");
	wantSave = true;
	return true;
}
} // namespace ab
