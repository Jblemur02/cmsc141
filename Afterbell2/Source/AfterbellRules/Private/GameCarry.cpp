#include "ab/Game.h"

// Rafts and lifts. They have no part in the world's collision: whoever stands on one is moved by the rules, like a rider.
namespace ab
{
namespace
{
float LengthOf(const Carrier& c) { float l = 0.f; for (size_t i = 0; i + 1 < c.path.size(); ++i) { l += Dist(c.path[i], c.path[i + 1]); } return c.round && !c.path.empty() ? l + Dist(c.path.back(), c.path[0]) : l; }
/** A point on the line and its direction. */
void Along(const Carrier& c, float s, Vec3& at, Vec3& dir)
{
	const size_t n = c.path.size(), legs = c.round ? n : n - 1;
	for (size_t i = 0; i < legs; ++i)
	{
		const Vec3 a = c.path[i], b = c.path[(i + 1) % n];
		const float l = Dist(a, b);
		if (s <= l || i + 1 == legs) { at = Mix(a, b, Clamp01(s / std::max(l, 1.f))); dir = Norm(b - a, {1.f, 0.f, 0.f}); return; }
		s -= l;
	}
}
constexpr float kRiderSize = 30.f;
} // namespace

/** Moves every car, and whoever stands on one with it. Runs before her own step. */
void Game::Haul(float dt)
{
	if (run.size() != world->carriers.size()) { run.assign(world->carriers.size(), 0.f); bound.assign(world->carriers.size(), 0); cars.clear(); aboard = -1; }
	size_t k = 0;
	const bool fresh = cars.empty();
	for (size_t i = 0; i < world->carriers.size(); ++i)
	{
		const Carrier& c = world->carriers[i];
		const float length = LengthOf(c);
		float pace = 0.f;
		if (c.round) { run[i] = static_cast<float>(std::fmod(clock * static_cast<double>(c.speed), static_cast<double>(length))); pace = c.speed; }
		else if (i < braked.size() && braked[i] > 0.f) { braked[i] -= dt; }
		else if (bound[i] != 0)
		{
			// It gathers speed over the first metre and settles over the last.
			const float left = bound[i] > 0 ? length - run[i] : run[i], gone = length - left;
			pace = c.speed * std::min(1.f, 0.22f + std::min(left, gone) / 130.f);
			run[i] = Clamp(run[i] + static_cast<float>(bound[i]) * pace * dt, 0.f, length);
			if (left <= pace * dt) { bound[i] = 0; duel.events.push_back({Ev::PropHit, cars.empty() ? c.path[0] : cars[k].pos, {}, 0, 0, 0.f, "lift"}); }
		}
		for (int j = 0; j < c.cars; ++j, ++k)
		{
			if (fresh) { cars.push_back({static_cast<int>(i), {}, {}, c.yaw}); }
			Car& car = cars[k];
			Vec3 at, dir;
			if (c.round) { float s = run[i] + length * static_cast<float>(j) / static_cast<float>(c.cars); if (s >= length) { s -= length; } Along(c, s, at, dir); at.z += 2.5f * std::sin(static_cast<float>(clock) * 1.3f + static_cast<float>(j) * 2.f); }
			else { Along(c, j ? length - run[i] : run[i], at, dir); if (j) { at += c.beside; } }
			const float want = c.round ? DirYaw(dir) : c.yaw;
			car.vel = fresh || dt <= 0.f ? Vec3() : (at - car.pos) * (1.f / dt);
			if (Len(car.vel) > 3000.f) { car.vel = {}; }
			const float turn = fresh ? Wrap180(want - car.yaw) : Wrap180(want - car.yaw) * (1.f - std::exp(-1.4f * dt));
			car.yaw += turn;
			if (aboard == static_cast<int>(k)) { stride.yaw += turn; }
			if (aboard == static_cast<int>(k) && Dist(stride.pos, car.pos + Mat3::From({0.f, car.yaw - turn, 0.f}).Apply(foot)) > 90.f) { aboard = -1; } // a load, a journey or a blow took her off
			car.pos = at;
		}
	}
	if (phase != Phase::Play || Riding() || stride.Scripted() || stride.OnWall() || stride.gait == Gait::Hook) { aboard = -1; return; }
	if (aboard < 0)
	{
		for (size_t i = 0; i < cars.size(); ++i)
		{
			const Carrier& c = world->carriers[static_cast<size_t>(cars[i].carrier)];
			if (!world->layers.test(static_cast<size_t>(c.layer))) { continue; }
			const Vec3 d = stride.pos - cars[i].pos;
			if (std::fabs(d.x) > 600.f || std::fabs(d.y) > 600.f || d.z > 8.f + std::max(0.f, cars[i].vel.z * dt) || d.z < (stride.gait == Gait::Swim ? -170.f : stride.grounded ? -46.f : -64.f)) { continue; }
			const Vec3 p = Mat3::From({0.f, -cars[i].yaw, 0.f}).Apply(d);
			if (std::fabs(p.x) > c.half.x || std::fabs(p.y) > c.half.y || (!stride.grounded && stride.gait != Gait::Swim && stride.vel.z > cars[i].vel.z + 60.f)) { continue; }
			// A swimmer has to pull herself up, so she asks with the jump key.
			if (stride.gait == Gait::Swim && (stride.vel.z < 60.f || d.z < -170.f)) { continue; }
			aboard = static_cast<int>(i);
			foot = {p.x, p.y, 0.f};
			break;
		}
	}
	if (aboard < 0) { return; }
	const Car& car = cars[static_cast<size_t>(aboard)];
	stride.pos = car.pos + Mat3::From({0.f, car.yaw, 0.f}).Apply(foot);
	stride.grounded = true; stride.floorNormal = {0.f, 0.f, 1.f}; stride.floorTags = 0;
	if (stride.gait == Gait::Swim) { stride.vel = {}; stride.gait = Gait::Ground; }
}

/** Walks her over the deck once her own step and the fight have had their say. */
void Game::Stand(float dt)
{
	if (aboard < 0) { return; }
	const Car& car = cars[static_cast<size_t>(aboard)];
	const Carrier& c = world->carriers[static_cast<size_t>(car.carrier)];
	const Mat3 back = Mat3::From({0.f, -car.yaw, 0.f}), out = Mat3::From({0.f, car.yaw, 0.f});
	if (!placed)
	{
		if (!stride.grounded) { stride.vel += Vec3(car.vel.x, car.vel.y, std::max(0.f, car.vel.z)); aboard = -1; return; } // a jump keeps what the deck gave it
		foot += back.Apply((Flat(stride.vel) + Flat(HeroExtra())) * (dt * duel.MotionScale()));
	}
	else { foot = back.Apply(stride.pos - car.pos); foot.z = 0.f; }
	// Rails, posts and the paper house push back like walls.
	const std::vector<Hull>& solids = GetPiece(c.car).solids;
	for (size_t i = 1; i < solids.size(); ++i)
	{
		Vec3 n;
		const float deep = solids[i].Depth(foot + Vec3(0.f, 0.f, kRiderSize + 4.f), kRiderSize, 120.f, n);
		if (deep > 0.f) { foot += Norm(Flat(n)) * deep; }
	}
	if (std::fabs(foot.x) > c.half.x + 6.f || std::fabs(foot.y) > c.half.y + 6.f) { stride.pos = car.pos + out.Apply(foot); placed = true; aboard = -1; return; }
	// A beam across the water holds her where she is, and the raft goes on without her.
	const Vec3 at = car.pos + out.Apply(foot) + Vec3(0.f, 0.f, 6.f), drift = Norm(Flat(car.vel));
	if (!world->Free(at, kRiderSize, 124.f))
	{
		// Far enough back to undo her own step into it as well as the way of the raft.
		for (float d = 3.f; d <= 45.f; d += 3.f) { if (world->Free(at - drift * d, kRiderSize, 124.f)) { foot += back.Apply(drift * -d); break; } }
	}
	stride.pos = car.pos + out.Apply(foot);
	duel.hero.pos = stride.pos;
	placed = true;
}

bool Game::Release(int i)
{
	if (i < 0 || i >= static_cast<int>(run.size()) || world->carriers[static_cast<size_t>(i)].round || bound[static_cast<size_t>(i)] != 0) { return false; }
	const size_t k = static_cast<size_t>(i);
	bound[k] = run[k] > LengthOf(world->carriers[k]) * 0.5f ? -1 : 1;
	steps.push_back({Step::Count, stride.pos, 2.f});
	events.push_back({Ev::PropHit, stride.pos + Vec3(0.f, 0.f, 120.f), {}, 0, 0, 0.f, "lift"});
	return true;
}

/** A brake to let off, or a car to call. */
void Game::CarPrompt(float& best)
{
	if (run.size() != world->carriers.size() || Riding()) { return; }
	const auto Offer = [&](float d, int i, const std::string& say) { if (d - 120.f < best) { best = d - 120.f; prompt = {Verb::Use, -2 - i, say}; } };
	for (size_t i = 0; i < world->carriers.size(); ++i)
	{
		const Carrier& c = world->carriers[i];
		if (c.round || bound[i] != 0 || !world->layers.test(static_cast<size_t>(c.layer))) { continue; }
		if (aboard >= 0 && cars[static_cast<size_t>(aboard)].carrier == static_cast<int>(i)) { Offer(0.f, static_cast<int>(i), "Let off the brake"); continue; }
		if (c.cars > 1 || aboard >= 0) { continue; }
		const Vec3 empty = run[i] > 1.f ? c.path.front() : c.path.back();
		if (Dist2D(stride.pos, empty) < 520.f && std::fabs(stride.pos.z - empty.z) < 260.f) { Offer(Dist2D(stride.pos, empty), static_cast<int>(i), "Call the " + c.name); }
	}
}
} // namespace ab
