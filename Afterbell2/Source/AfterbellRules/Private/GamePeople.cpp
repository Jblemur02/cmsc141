#include "ab/Game.h"

// The sky over the roads and the people under it: hours, rain and thunder, who runs for a roof, who steps aside for
// a horse, and who lights the lamps.
namespace ab
{
namespace
{
constexpr float kMind = 90.f * kM;       // residents are looked after this near to Ren
constexpr float kLighting = 17.4f;       // the hour at which the keepers set out
constexpr float kDouse = 6.2f;           // and at which they put the lamps out again
constexpr float kKeeperPace = 135.f, kKeeperStop = 1.6f;
constexpr float kShift = 4.8f * Sky::kHour * kKeeperPace;   // one man's round: he has been everywhere shortly after ten
/** How often it rains, for each region. The desert gets a shower now and then, the lake has little weather to speak of. */
float Wetness(Region r)
{
	static constexpr float wet[kRegions] = {0.50f, 0.52f, 0.60f, 0.24f, 0.46f, 0.40f, 0.58f, 0.20f, 0.22f, 0.48f, 0.44f, 0.32f};
	return wet[r < Region::Count ? static_cast<int>(r) : 0];
}
} // namespace

float Sky::RainOver(Region r, double seconds)
{
	// Fronts cross the land from the coast inwards, so neighbours get wet one after the other.
	const float t = static_cast<float>(std::fmod(seconds, 200000.0));
	const float front = Noise2(t / 170.f, 3.7f * static_cast<float>(r) + 0.35f, 611u), gust = Noise2(t / 23.f, 9.1f + static_cast<float>(r), 612u);
	const float dry = 1.f - Wetness(r);
	// A new journey starts under a dry sky.
	return Clamp01((front - dry) / 0.28f + (gust - 0.5f) * 0.12f) * Smooth(240.f, 330.f, t);
}
float Sky::Daylight(float hour) { return Smooth(kDawn - 0.8f, kDawn + 1.f, hour) * (1.f - Smooth(kDusk - 0.4f, kDusk + 1.4f, hour)); }

bool Game::Soft(const Vec3& p) const
{
	if (std::fabs(p.z - world->MeshHeight(p.x, p.y)) > 24.f || World::Height(p.x, p.y) < WaterLevel(p) + 6.f) { return false; }
	const Mat m = World::GroundMat(p.x, p.y, p.z, 1.f);
	return m == Mat::Earth || m == Mat::Snow || m == Mat::Sand || m == Mat::Mud || m == Mat::Salt || m == Mat::RedEarth;
}

float Game::Muffle() const
{
	float left = 1.f - 0.25f * (sky.snowy ? 0.f : sky.rain);
	if (sky.rumble > 0.f) { left *= 0.25f; }
	if (stride.grounded && std::fabs(stride.pos.z - world->MeshHeight(stride.pos.x, stride.pos.y)) < 24.f && World::GroundMat(stride.pos.x, stride.pos.y, stride.pos.z, 1.f) == Mat::Snow) { left *= 0.7f; }
	return left;
}

/** Guards relieve one another. Two men who are at peace trade their places, and until they have walked over nobody stands there. */
void Game::NewWatch()
{
	for (size_t i = 0; i < posts.size(); ++i)
	{
		if (!posts[i].out || posts[i].rang) { continue; }
		bool alarm = false;
		std::vector<Fighter*> men;
		for (Fighter& f : duel.foes)
		{
			const bool walks = f.role == Role::Watch || f.role == Role::Shield || f.role == Role::Musket;
			if (f.encounter != kCamps + static_cast<int>(i) || !f.Alive()) { continue; }
			alarm = alarm || f.aware;
			if (walks && f.mind == Mind::Calm && f.doubt <= 0.f && f.act == Act::Free && !f.march && !f.errand && !f.beat.empty()) { men.push_back(&f); }
		}
		if (alarm) { continue; }
		const auto Next = [](const Fighter& f) { return f.beat[f.leg % f.beat.size()]; };
		while (men.size() > 1)
		{
			Fighter* a = men.back();
			men.pop_back();
			size_t best = men.size();
			float close = 4000.f;
			for (size_t k = 0; k < men.size(); ++k)
			{
				const float d = Dist2D(Next(*a), Next(*men[k]));
				if (d < 300.f || d > close || !Traffic::Walkable(*world, a->pos, Next(*men[k])) || !Traffic::Walkable(*world, men[k]->pos, Next(*a))) { continue; }
				close = d; best = k;
			}
			if (best == men.size()) { continue; }
			Fighter* b = men[best];
			men.erase(men.begin() + static_cast<std::ptrdiff_t>(best));
			std::swap(a->beat, b->beat); std::swap(a->leg, b->leg); std::swap(a->faces, b->faces); std::swap(a->home, b->home);
			a->idle = b->idle = 0.f;
		}
	}
}

void Game::Skies(float dt)
{
	const float was = prog.hour;
	prog.hour += dt / Sky::kHour;
	if (was < Sky::kDusk && prog.hour >= Sky::kDusk) { NewNight(); }
	// Six in the morning, two in the afternoon and ten at night.
	if (static_cast<int>((was + 2.f) / 8.f) != static_cast<int>((prog.hour + 2.f) / 8.f)) { NewWatch(); }
	if (prog.hour >= 24.f) { prog.hour -= 24.f; }
	sky.day = Sky::Daylight(prog.hour);
	const Region r = here == Region::Count ? World::RegionAt(stride.pos) : here;
	sky.snowy = r == Region::WhiteCrown || stride.pos.z > 23000.f;
	sky.rain = Damp(sky.rain, Sky::RainOver(r, prog.seconds), 0.25f, dt);
	sky.wash += static_cast<double>(dt * (1.f + 7.f * sky.rain));
	sky.rumble = std::max(0.f, sky.rumble - dt);
	if (!sky.Heavy()) { sky.next = std::max(sky.next, 6.f); sky.away = 0.f; return; }
	sky.next -= dt;
	const int n = static_cast<int>(prog.seconds);
	if (sky.away <= 0.f && sky.next < 5.4f)
	{
		// The light is there at once. Its voice needs three seconds for each kilometre.
		const float far = 60000.f + 120000.f * Hash2(n, 72, 613u);
		if (sky.next > far / 34000.f) { return; }
		sky.away = far; sky.strike = stride.pos + YawDir(360.f * Hash2(n, 73, 613u)) * far;
		duel.events.push_back({Ev::Thunder, sky.strike, {}, 0, 0, far / kM, ""});
	}
	if (sky.next > 0.f) { return; }
	duel.events.push_back({Ev::Thunder, sky.strike, {}, 1, 0, sky.away / kM, ""});
	signs.push_back({Omen::Thunder, sky.strike, sky.away / kM, 0.f});
	sky.next = 13.f + 17.f * Hash2(n, 71, 613u); sky.away = 0.f;
	sky.rumble = 2.8f;
	for (size_t i = 0; i < folk.size(); ++i) { if (world->things[i].look >= 20 && world->things[i].look < 23) { folk[i].t = std::max(folk[i].t, 1.f); } }
}

bool Game::DryPlace(const Vec3& from, Vec3& out) const
{
	for (float r = 150.f; r <= 1500.f; r += 150.f)
	{
		for (int k = 0; k < 12; ++k)
		{
			Vec3 q = from + YawDir(30.f * static_cast<float>(k) + r) * r;
			q.z = probe->Ground(q + Vec3(0.f, 0.f, 110.f), 320.f);
			if (q.z < -1e8f || std::fabs(q.z - from.z) > 160.f || !probe->Free(q + Vec3(0.f, 0.f, 48.f), 32.f, 115.f) || !probe->Ray(q + Vec3(0.f, 0.f, 175.f), q + Vec3(0.f, 0.f, 1500.f)).hit) { continue; }
			if (probe->Ray(from + Vec3(0.f, 0.f, 95.f), q + Vec3(0.f, 0.f, 95.f)).hit) { continue; }
			out = q;
			return true;
		}
	}
	return false;
}

/** Residents go their rounds until something is more urgent. */
void Game::People(float dt)
{
	const Vec3 me = stride.pos;
	const bool look = (folkT -= dt) <= 0.f;
	if (look) { folkT = 0.2f; }
	// Whoever fights, wherever he does it near her.
	Vec3 brawl;
	bool fight = false;
	if (look && duel.InFight()) { float low = 1e9f; for (const Fighter& f : duel.foes) { const float d = Dist2D(f.pos, me); if (f.Alive() && f.aware && f.kind != Foe::Dummy && d < low) { low = d; brawl = Mix(f.pos, me, 0.5f); fight = true; } } }
	const float speed = Len2D(stride.vel);
	const Vec3 ahead = Norm(Flat(stride.vel), YawDir(stride.yaw));
	for (size_t i = 0; i < folk.size(); ++i)
	{
		const Thing& t = world->things[i];
		Folk& f = folk[i];
		// Those with a stall or a story stay with it, so that they can always be found.
		if (t.kind != ThingKind::Resident || t.path.size() < 2) { continue; }
		if (std::fabs(t.pos.x - me.x) > kMind || std::fabs(t.pos.y - me.y) > kMind) { if (f.mood != Folk::Mood::Stroll) { f.mood = Folk::Mood::Stroll; f.looked = false; } continue; }
		const bool beast = t.look >= 20 && t.look < 23, spirit = t.look >= 23;
		if (spirit) { continue; }
		const Folk::Mood was = f.mood;
		f.mood = Folk::Mood::Stroll;
		const Vec3 round = ThingPos(i);
		f.mood = was;
		if (was == Folk::Mood::Stroll) { f.pos = round; }
		f.t += dt;
		const float near = Dist2D(f.pos, me);
		if (look)
		{
			if (fight && Dist2D(f.pos, brawl) < 1900.f && f.mood != Folk::Mood::Flee)
			{
				f.mood = Folk::Mood::Flee; f.t = 0.f;
				f.goal = f.pos + Norm(Flat(f.pos - brawl), YawDir(t.yaw)) * 1700.f;
			}
			// Deer do not wait to find out who is coming.
			else if (t.look == 21 && f.mood != Folk::Mood::Flee && noise > 800.f && near < noise * 1.3f) { f.mood = Folk::Mood::Flee; f.t = 0.f; f.goal = f.pos + Norm(Flat(f.pos - me), YawDir(t.yaw)) * 3000.f; }
			else if (sky.Heavy() && !beast && (f.mood == Folk::Mood::Stroll || f.mood == Folk::Mood::Back))
			{
				if (!f.looked)
				{
					f.looked = true; f.roofed = DryPlace(f.pos, f.roof);
				}
				if (f.roofed) { f.mood = Folk::Mood::Shelter; f.t = 0.f; f.goal = f.roof; }
			}
			else if ((Riding() || onArm >= 0) && !beast && speed > 120.f && near < 420.f + speed * 0.7f && (f.mood == Folk::Mood::Stroll || f.mood == Folk::Mood::Back || f.mood == Folk::Mood::Shelter))
			{
				const Vec3 off = Flat(f.pos - me), r = YawRight(DirYaw(ahead));
				const float side = Dot(off, r);
				if (Dot(off, ahead) > -60.f && std::fabs(side) < 260.f)
				{
					// To the side he is on already, unless a wall is there.
					for (const float s : {side >= 0.f ? 1.f : -1.f, side >= 0.f ? -1.f : 1.f})
					{
						const Vec3 q = f.pos + r * (s * (300.f - std::fabs(side) * (side * s > 0.f ? 1.f : -1.f)));
						if (probe->Ray(f.pos + Vec3(0.f, 0.f, 95.f), q + Vec3(0.f, 0.f, 95.f)).hit) { continue; }
						f.mood = Folk::Mood::Part; f.t = 0.f; f.goal = q;
						break;
					}
				}
			}
		}
		Vec3 vel;
		switch (f.mood)
		{
		case Folk::Mood::Flee:
			Tread(f.pos, f.yaw, vel, f.goal, beast ? 900.f : 430.f, 420.f, 30.f, dt);
			if (f.t > 7.f && !(duel.InFight() && near < 3500.f)) { f.mood = Folk::Mood::Back; f.t = 0.f; }
			break;
		case Folk::Mood::Shelter:
			Tread(f.pos, f.yaw, vel, f.goal, 260.f, 300.f, 30.f, dt);
			if (sky.rain < Sky::kHeavy - 0.15f && f.t > 5.f) { f.mood = Folk::Mood::Back; f.t = 0.f; f.looked = false; }
			break;
		case Folk::Mood::Part:
			Tread(f.pos, f.yaw, vel, f.goal, 330.f, 700.f, 26.f, dt);
			if (f.t > 1.2f && ((!Riding() && onArm < 0) || near > 900.f || Dot(Flat(f.pos - me), ahead) < -250.f)) { f.mood = Folk::Mood::Back; f.t = 0.f; }
			break;
		case Folk::Mood::Back:
			Tread(f.pos, f.yaw, vel, round, 210.f, 300.f, 26.f, dt);
			// He is back on his round when he meets it, or when nobody is looking.
			if (Dist2D(f.pos, round) < 45.f || (f.t > 3.f && !InSight(f.pos)) || (f.t > 40.f && near > 3000.f)) { f.mood = Folk::Mood::Stroll; }
			break;
		case Folk::Mood::Stroll: if (!sky.Heavy()) { f.looked = false; } break;
		}
	}
}

// ---- The lamps ----

void Game::PlanKeepers()
{
	circuits.clear(); roundAt.clear(); keepers.clear();
	lampOn.assign(lamps.size(), {-1, 0.f});
	// Post lanterns in a street make one man's work: always on to the nearest one he can walk to.
	std::vector<int> open;
	std::vector<Vec3> under(lamps.size());
	for (size_t i = 0; i < lamps.size(); ++i)
	{
		if (!lampPost[i]) { continue; }
		Vec3 p = lamps[i] - Vec3(0.f, 0.f, 262.f);
		for (int k = 0; k < 9; ++k) { Vec3 q = p + YawDir(45.f * static_cast<float>(k)) * (k ? 90.f : 0.f); if (Traffic::Stand(*world, q)) { under[i] = q; open.push_back(static_cast<int>(i)); break; } }
	}
	while (!open.empty())
	{
		std::vector<Vec3> way;
		std::vector<float> at;
		std::vector<std::pair<int, float>> hung;
		int now = open.front();
		open.erase(open.begin());
		way.push_back(under[static_cast<size_t>(now)]); at.push_back(0.f);
		for (;;)
		{
			// He stops under it for a moment, which counts as a stretch of the way.
			const float s = at.back() + kKeeperPace * kKeeperStop;
			way.push_back(way.back()); at.push_back(s);
			hung.push_back({now, s});
			int best = -1;
			float low = 7000.f;
			if (s > kShift) { break; }           // the rest of the street is the next man's
			for (size_t k = 0; k < open.size(); ++k) { const float d = Dist2D(under[static_cast<size_t>(open[k])], way.back()); if (d < low) { low = d; best = static_cast<int>(k); } }
			if (best < 0) { break; }
			const int next = open[static_cast<size_t>(best)];
			std::vector<Vec3> leg;
			const Vec3 from = way.back(), to = under[static_cast<size_t>(next)];
			if (Traffic::Walkable(*world, from, to)) { leg = {from, to}; }
			else if (!Traffic::Thread(*world, from, to, 100.f, leg)) { break; }
			for (size_t k = 1; k < leg.size(); ++k) { at.push_back(at.back() + Dist2D(way.back(), leg[k])); way.push_back(leg[k]); }
			open.erase(open.begin() + best);
			now = next;
		}
		if (hung.size() < 3) { continue; }       // a lonely lamp is somebody's own
		for (const std::pair<int, float>& h : hung) { lampOn[static_cast<size_t>(h.first)] = {static_cast<int>(circuits.size()), h.second}; }
		circuits.push_back(std::move(way)); roundAt.push_back(std::move(at));
	}
}

float Game::LampGlow(size_t lamp) const
{
	if (lamp >= lampOn.size() || !lampPost[lamp]) { return 1.f; }
	const float h = prog.hour, dull = 0.3f;
	if (h >= kDouse && h < kLighting) { return dull; }
	if (h < kDouse) { return 1.f; }
	// Late in the evening he has been everywhere.
	const float walked = (h - kLighting) * Sky::kHour * kKeeperPace;
	const float s = lampOn[lamp].first >= 0 ? lampOn[lamp].second : 2000.f + 9000.f * Hash2(static_cast<int>(lamp), 3, 614u);
	return Lerp(dull, 1.f, Clamp01((walked - s) / 90.f));
}

void Game::Keepers(float dt)
{
	const float walked = (prog.hour - kLighting) * Sky::kHour * kKeeperPace;
	for (size_t i = 0; i < circuits.size(); ++i)
	{
		const float len = roundAt[i].back();
		const auto it = std::find_if(keepers.begin(), keepers.end(), [i](const Passer& q) { return q.party == static_cast<int>(i); });
		const bool due = walked > -1200.f && walked < len + 6000.f && !duel.boss.Active();
		if (it == keepers.end())
		{
			if (!due) { continue; }
			// He appears round a corner, or far away, and never in front of her nose.
			size_t hint = 0;
			const Vec3 at = Traffic::Along(circuits[i], roundAt[i], Clamp(walked, 0.f, len), hint);
			const float d = Dist2D(at, stride.pos);
			if (d > kMind || (d < 6000.f && InSight(at)) || d < 1500.f) { continue; }
			Passer q;
			q.party = static_cast<int>(i); q.look = 3; q.pos = q.goal = at; q.light = true;
			keepers.push_back(q);
			continue;
		}
		Passer& q = *it;
		const float d = Dist2D(q.pos, stride.pos);
		if (d > kMind + 1500.f || (!due && !InSight(q.pos) && d > 1500.f)) { keepers.erase(it); continue; }
		if (duel.InFight() && d < 2600.f) { q.mood = Passer::Mood::Cower; q.t = 0.f; }
		q.t += dt;
		if (q.mood == Passer::Mood::Cower) { q.vel = {}; if (q.t > 5.f) { q.mood = Passer::Mood::Go; } continue; }
		size_t hint = 0;
		const Vec3 goal = Traffic::Along(circuits[i], roundAt[i], Clamp(walked, 0.f, len), hint);
		const float gap = Dist2D(goal, q.pos);
		if (gap < 20.f) { q.vel = {}; continue; }
		Tread(q.pos, q.yaw, q.vel, goal, gap > 200.f ? 240.f : kKeeperPace * 1.15f, 300.f, 28.f, dt);
	}
}
} // namespace ab
