#include "ab/Game.h"
#include "ab/Horse.h"

// Rider: what the saddle allows once she has learned it. The gait itself is in Stride.cpp, the horse on her own feet in Steed.cpp.
namespace ab
{
/** Saddle Guard: a plain blow that only grazes her side is taken on the flat of the blade. Then it needs a moment. */
bool Duel::CatchFlank(const Strike& s, const Vec3& from, const Fighter* by, Shot* shot)
{
	if (!Has(Ability::SaddleGuard) || knack.flank > 0.f || (s.flags & (SF_Unblockable | SF_Heavy | SF_Spirit)) || hero.act == Act::GuardBroken || hero.act == Act::Awaken) { return false; }
	const float side = std::fabs(Wrap180(DirYaw(from - hero.pos) - saddleYaw)), cost = GuardCost(s.guard, shot != nullptr);
	if (side < 40.f || side > 140.f || hero.guard <= cost) { return false; }
	hero.guard -= cost;
	++blocks;
	hero.guardDelay = Tune().guardRegenDelay * (1.f - Perk(PerkKind::BackOnGuard));
	knack.flank = 4.f;
	if (shot) { shot->life = 0.f; }
	Emit(Ev::Block, hero.pos + Vec3(0.f, 0.f, 190.f), Norm(Flat(hero.pos - from)), by ? by->id : -1, 0, s.guard, "Saddle Guard");
	return true;
}

/** Room for horse and rider along a heading. With her head down she needs less of it. */
bool Stride::Way(float heading, float reach) const
{
	const Vec3 d = YawDir(heading);
	float z = pos.z;
	for (float s = 130.f; s <= reach; s += 115.f)
	{
		const Vec3 q = pos + d * s;
		const float g = probe->Ground({q.x, q.y, z + 100.f}, 330.f);
		if (g < -1e8f || std::fabs(g - z) > 85.f) { return false; }
		// A mount that leaps this high runs straight at what it can clear.
		if (!probe->Free({q.x, q.y, g + 58.f}, 52.f, reins.low ? 128.f : 150.f)) { if (rideJump > 850.f && probe->Free({q.x, q.y, g + 192.f}, 40.f, 90.f)) { continue; } return false; }
		z = g;
	}
	return true;
}
bool Stride::Shut(float heading, float reach) const
{
	for (const float a : {0.f, 16.f, -16.f, 32.f, -32.f}) { if (Way(heading + a, reach)) { return false; } }
	return true;
}
/** Something here that a rider meets with her chest and a crouching one does not. */
bool Stride::Hangs(const Vec3& at) const { return probe->Free(at + Vec3(0.f, 0.f, 58.f), 52.f, 128.f) && !probe->Free(at + Vec3(0.f, 0.f, 58.f), 52.f, 170.f); }

/** Reads the rider's hands once a frame. What it returns is what the horse is asked to do. */
StrideInput Stride::Rein(float dt, const StrideInput& given)
{
	StrideInput in = given;
	Reins& r = reins;
	r.nimble = 1.f; r.cap = 1e9f; r.least = r.rate = 0.f;
	if (!book) { return in; }
	for (float* left : {&r.soft, &r.spur, &r.clean, &r.stop, &r.spin, &r.pivot, &r.under}) { *left = std::max(0.f, *left - dt); }
	const bool pressed = in.sprint && !r.ran, released = !in.sprint && r.ran;
	r.ran = in.sprint;
	if (!grounded) { r.low = false; r.stop = r.spin = r.pivot = 0.f; return in; }
	const float push = Len2D(in.move);
	const Vec3 ahead = YawDir(yaw);

	// Spur. A tap is enough, so the burst does not end when the key comes up.
	if (pressed && r.clean > 0.f && !in.spent && Has(Ability::Spur)) { r.spur = 1.4f; r.clean = 0.f; pace = std::max(pace, r.spill); Emit(Step::Dash); }
	if (r.spur > 0.f)
	{
		if (in.dropHeld || in.spent) { r.spur = 0.f; }
		else { in.sprint = true; if (pace < rideGallop * 1.25f) { r.rate = 2200.f * Mul(Stat::MountAccel); } }
	}

	// Soft Hand. Loose ground lets her sit back at once and bend into the turn.
	else if (released && pace > 900.f && in.loose && Has(Ability::SoftHand)) { r.soft = 1.2f; Emit(Step::Slide); }
	if (in.sprint || in.dropHeld) { r.soft = 0.f; }
	if (r.soft > 0.f) { r.nimble = 1.7f; if (pace > rideCanter) { r.rate = 2100.f; } }

	// Low Branch. Only a gap that lets her through with the rider flat on the neck counts, anything lower is a wall and she stops.
	if (Has(Ability::LowBranch) && (r.low || (in.dropHeld && pace > 140.f)))
	{
		bool over = false, soon = false;
		for (float s = -165.f; s <= 110.f && r.low && !over; s += 55.f) { over = Hangs(pos + ahead * s); }
		if (in.dropHeld)
		{
			float z = pos.z;
			for (float s = 55.f; s <= 220.f + pace * 0.6f && !soon; s += 55.f)
			{
				const Vec3 q = pos + ahead * s;
				const float g = probe->Ground({q.x, q.y, z + 100.f}, 330.f);
				if (g < -1e8f || std::fabs(g - z) > 85.f || !probe->Free({q.x, q.y, g + 58.f}, 52.f, 128.f)) { break; }
				z = g;
				soon = Hangs({q.x, q.y, g});
			}
		}
		if (over || soon) { r.under = 0.15f; }
		r.low = r.under > 0.f;
		if (r.low)
		{
			in.dropHeld = in.sprint = false;
			r.cap = 520.f;
			if (pace > 520.f) { r.rate = 2600.f; }
			if (push < 0.1f) { in.move = ahead * 0.5f; }
			return in;
		}
	}

	// Rein Check. The heading was looked up when the brake went down.
	if (in.drop && pace > 500.f && in.wayCount > 0 && Has(Ability::ReinCheck))
	{
		for (int i = 0; i < in.wayCount; ++i)
		{
			if (!Way(in.ways[i], 520.f)) { continue; }
			r.pivot = 3.f; r.way = in.ways[i]; r.asked = push > 0.1f ? Wrap180(DirYaw(in.move) - in.aimYaw) : 0.f;
			Emit(Step::Slide);
			break;
		}
	}
	if (r.pivot > 0.f)
	{
		// She has the road until the rider asks for something new, or for the same. The view comes round with her, so a stick held forward soon means the new way.
		if (push > 0.1f && (std::fabs(Wrap180(DirYaw(in.move) - in.aimYaw - r.asked)) > 40.f || std::fabs(Wrap180(DirYaw(in.move) - r.way)) < 20.f)) { r.pivot = 0.f; }
		else if (push < 0.1f && r.pivot < 1.5f) { r.pivot = 0.f; }
		else
		{
			in.move = YawDir(r.way); in.drop = in.dropHeld = in.sprint = false;
			r.nimble = 430.f / (Lerp(215.f, 88.f, Smooth(200.f, 1900.f, pace)) * rideTurn);
			r.cap = 620.f; r.least = 480.f;
			if (pace > 620.f) { r.rate = 2600.f; }
			return in;
		}
	}

	// Heel Turn. A stop she was brought to, not a wall she met, and room on every side.
	if (in.dropHeld && pace > 400.f) { r.fast = true; }
	// The stop counts even if the brake is let go in the very moment she stands.
	if (r.fast && pace < 90.f) { r.fast = false; r.stop = 1.f; }
	else if (!in.dropHeld) { r.fast = false; }
	if (r.stop > 0.f && push > 0.1f && std::fabs(Wrap180(DirYaw(in.move) - yaw)) > 80.f && Has(Ability::HeelTurn))
	{
		bool wide = true;
		for (int i = 0; i < 8 && wide; ++i)
		{
			const Vec3 q = pos + YawDir(45.f * static_cast<float>(i)) * 150.f;
			const float g = probe->Ground({q.x, q.y, pos.z + 100.f}, 260.f);
			wide = std::fabs(g - pos.z) < 85.f && probe->Free({q.x, q.y, g + 58.f}, 52.f, 150.f);
		}
		r.stop = 0.f;
		if (wide) { r.spin = 0.9f; Emit(Step::Slide); }
	}
	if (r.spin > 0.f && push > 0.1f)
	{
		in.dropHeld = false;
		r.nimble = 2.9f;
		if (std::fabs(Wrap180(DirYaw(in.move) - yaw)) < 28.f) { pace = std::max(pace, 480.f); r.spin = 0.f; }
	}
	return in;
}

void Stride::Hoofbeat(float dt, float side)
{
	const float step = std::max({pace, std::fabs(turnRate) * 1.15f, std::fabs(side)});
	beat += step / HorseRig::Reach(step, back) * dt;
	beat -= std::floor(beat);
}
float Stride::OffBeat() const
{
	if (gait != Gait::Ride || HoofBeat() < 0.f || pace < 500.f) { return 9.f; }
	float off = beat - HorseRig::Lead(pace, back);
	off -= std::round(off);
	return std::fabs(off) * HorseRig::Reach(pace, back) / pace;
}

/** What the ground and the roads offer the rider this frame. */
void Game::Reining(StrideInput& si) const
{
	const Vec3& at = stride.pos;
	si.loose = book.Has(Ability::SoftHand) && SoftGround();
	const float pace = stride.Pace();
	if (!si.drop || pace < 500.f || !book.Has(Ability::ReinCheck) || !stride.Shut(stride.yaw, 700.f + pace * 0.9f)) { return; }
	struct Pick { float cost, yaw; };
	std::vector<Pick> picks;
	for (const std::vector<Vec3>& road : world->roads)
	{
		size_t leg = 0;
		float low = 6000.f, along = 0.f;
		for (size_t i = 0; i + 1 < road.size(); ++i)
		{
			const Vec3 a = Flat(road[i]), d = Flat(road[i + 1]) - a;
			const float t = Clamp01(Dot(Flat(at) - a, d) / std::max(Dot(d, d), 1.f)), off = Len(a + d * t - Flat(at));
			if (off < low) { low = off; leg = i; along = t; }
		}
		if (low >= 6000.f) { continue; }
		const Vec3 on = Flat(Mix(road[leg], road[leg + 1], along)), way = Norm(Flat(road[leg + 1] - road[leg]));
		for (const float s : {1.f, -1.f})
		{
			// Not past the end of a road.
			const float left = s > 0.f ? (leg + 2 < road.size() ? 1e9f : Dist2D(on, road.back())) : (leg > 0 ? 1e9f : Dist2D(on, road.front()));
			if (left < 900.f) { continue; }
			const float yaw = DirYaw(on + way * (s * 900.f) - Flat(at)), turn = std::fabs(Wrap180(yaw - stride.yaw));
			if (turn > 40.f) { picks.push_back({low + turn * 4.f, yaw}); }
		}
	}
	std::sort(picks.begin(), picks.end(), [](const Pick& a, const Pick& b) { return a.cost < b.cost; });
	for (size_t i = 0; i < picks.size() && si.wayCount < 4; ++i) { si.ways[si.wayCount++] = picks[i].yaw; }
}

Vec3 Game::RunningStart() const
{
	const Vec3 dir = Norm(Flat(stride.vel));
	if (!book.Has(Ability::RunningStart) || !stride.grounded || Len2D(stride.vel) < 300.f) { return {}; }
	// She needs a few strides of room that way. Without it Ren mounts as anyone would.
	float z = steed.pos.z;
	for (float s = 150.f; s <= 600.f; s += 150.f)
	{
		const Vec3 q = steed.pos + dir * s;
		const float g = probe->Ground({q.x, q.y, z + 100.f}, 330.f);
		if (std::fabs(g - z) > 85.f || !probe->Free({q.x, q.y, g + 58.f}, 52.f, 150.f)) { return {}; }
		z = g;
	}
	return dir * (GetMount(steed.who).canter * 0.9f);
}

bool Game::SendHome()
{
	if (homeT <= 0.f || !book.Has(Ability::Homeward) || !steed.Out() || steed.state == Ride::Leaving) { return false; }
	const std::vector<Stop> stops = Stops();
	const Stop* best = nullptr;
	float low = 1e12f;
	for (const Stop& s : stops)
	{
		const float d = Dist2D(s.pos, steed.pos), off = std::fabs(Wrap180(DirYaw(s.pos - steed.pos) - steed.yaw));
		if (d < 3000.f) { continue; }
		// The next one along the way she was going, before any that lies behind.
		const float cost = d * (off < 80.f ? 1.f : 2.5f);
		if (cost < low) { low = cost; best = &s; }
	}
	homeT = 0.f;
	if (!best) { return false; }
	prog.post = best->id;
	steps.push_back({Step::Call, stride.pos, 1.f});
	noise = std::max(noise, 2000.f);
	steed.Leave();
	Say(NoteKind::Toast, std::string(GetMount(steed.who).name) + " goes ahead", std::string("Waiting at ") + best->name + ".");
	wantSave = true;
	return true;
}

bool Game::PostAt(Vec3& at) const
{
	if (prog.post.empty() || steed.Out()) { return false; }
	for (const Stop& s : Stops()) { if (prog.post == s.id) { at = s.pos; return true; } }
	return false;
}

void Game::Posted()
{
	Vec3 at;
	if (prog.post.empty() || steed.Out() || !PostAt(at) || Dist2D(at, stride.pos) > 6000.f) { return; }
	Vec3 spot;
	bool reach = false;
	const float water = World::Height(at.x, at.y) > WaterLevel(at) ? -1e9f : WaterLevel(at);
	if (!Steed::FindSpot(*world, *probe, at, 0.f, water, spot, reach)) { prog.post.clear(); return; }
	steed.who = prog.mount;
	steed.Wait(spot, DirYaw(at - spot));
}
} // namespace ab
