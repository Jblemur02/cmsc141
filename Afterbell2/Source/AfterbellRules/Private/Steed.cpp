#include "ab/Steed.h"

namespace ab
{
const MountDef& GetMount(Mount m)
{
	static const MountDef t[kMounts] = {
		{"sable", "Sable", "A black horse with ink in her mane. Fast on any road.", "She has always been yours", 1080.f, 1950.f, 1.f, 730.f, 150.f},
		{"bracken", "Bracken", "A stag that clears what a horse would refuse.", "Cut the snare in Cedar Vale", 980.f, 1800.f, 1.15f, 930.f, 148.f},
		{"rill", "Rill", "A silver wolf. Shallows and mud do not slow her.", "Relight the beacon in Drowned Harbor", 1000.f, 1820.f, 1.35f, 700.f, 112.f},
		{"flint", "Flint", "A dun caravan horse that never tires, least of all on sand.", "Bring the herd home in the Ochre Expanse", 1060.f, 1880.f, 0.95f, 700.f, 150.f},
		{"slate", "Slate", "A cliff ram. He climbs scree that others refuse.", "Mend the quarry lifts in the Basalt March", 900.f, 1650.f, 1.2f, 745.f, 128.f},
		{"veil", "Veil", "A dusk lynx. Guards hear her late, if at all.", "Heal the grove in the Orchard of Names", 1040.f, 1900.f, 1.4f, 745.f, 108.f}};
	return t[static_cast<int>(m)];
}

bool Steed::Stands(const World& w, const IWorldProbe& p, const Vec3& at, float water, float& z, uint32_t shun)
{
	const RayHit h = p.Ray(at + Vec3(0.f, 0.f, 150.f), at - Vec3(0.f, 0.f, 420.f));
	if (!h.hit || h.normal.z < 0.80f || (h.tags & (ST_Beam | ST_Wire | ST_Hot | ST_Water | shun))) { return false; }
	z = h.pos.z;
	const float land = World::Height(at.x, at.y);
	// A roof is no place for a horse. Decks over water and the floating court are.
	if (z - land > 270.f && z - land < 6000.f && land > World::WaterAt(at.x, at.y) + 20.f) { return false; }
	if (z < water - 45.f && land < water) { return false; }
	const Vec3 q(h.pos.x, h.pos.y, z + 26.f);
	if (!p.Free(q, kGirth, kTall - 30.f)) { return false; }
	if (p.Ray(q + Vec3(0.f, 0.f, kTall), q + Vec3(0.f, 0.f, 2600.f)).hit) { return false; }
	// Level enough for all four feet.
	for (int i = 0; i < 4; ++i)
	{
		const Vec3 f = q + YawDir(90.f * static_cast<float>(i) + 45.f) * 90.f;
		const float g = p.Ground(f + Vec3(0.f, 0.f, 90.f), 260.f);
		if (std::fabs(g - z) > 62.f) { return false; }
	}
	return true;
	(void)w;
}

bool Steed::FindSpot(const World& w, const IWorldProbe& p, const Vec3& at, float facing, float water, Vec3& out, bool& reach, uint32_t shun)
{
	static const float rings[] = {250.f, 340.f, 460.f, 620.f, 820.f, 1100.f, 1500.f, 2100.f, 2900.f, 3900.f, 5200.f};
	const float land = World::Height(at.x, at.y);
	const bool high = at.z - land > 270.f && at.z - land < 6000.f && land > World::WaterAt(at.x, at.y) + 20.f;
	Vec3 second;
	bool have = false;
	for (const float r : rings)
	{
		const int n = r < 700.f ? 12 : 20;
		for (int i = 0; i < n; ++i)
		{
			// Beside Ren first, then in front, then behind.
			const float side = static_cast<float>((i + 1) / 2) * (i % 2 ? 1.f : -1.f) * 360.f / static_cast<float>(n);
			Vec3 q = at + YawDir(facing + 70.f + side) * r;
			float z = 0.f;
			q.z = high ? World::Height(q.x, q.y) + 60.f : at.z;
			if (!Stands(w, p, q, water, z, shun))
			{
				if (high || r < 800.f) { continue; }
				q.z = World::Height(q.x, q.y) + 60.f;       // the street may lie below or above this one
				if (!Stands(w, p, q, water, z, shun)) { continue; }
			}
			q.z = z;
			const bool open = std::fabs(z - at.z) < 170.f + r * 0.12f && !p.Ray(at + Vec3(0.f, 0.f, 130.f), q + Vec3(0.f, 0.f, 120.f)).hit;
			if (open) { out = q; reach = true; return true; }
			if (!have) { second = q; have = true; }
		}
		if (have && (high || r > 1400.f)) { break; }
	}
	out = second; reach = false;
	return have;
}

void Steed::Come(const World& w, const IWorldProbe& p, const Vec3& spot, float cameraYaw, float water, bool mark)
{
	goal = spot; marked = mark; turn = 0.f; late = 0.f; runs = false;
	if (state == Ride::Waiting || state == Ride::Coming)
	{
		// Already close: she simply walks over.
		const float d = Dist2D(pos, spot);
		if (d < 2600.f && std::fabs(pos.z - spot.z) < 300.f && !p.Ray(pos + Vec3(0.f, 0.f, 120.f), spot + Vec3(0.f, 0.f, 120.f)).hit) { cruise = Clamp(d / 2.0f, 420.f, 1500.f); Enter(Ride::Coming); return; }
	}
	// The longest clear run that ends at the spot, preferably from behind the camera.
	Vec3 best = spot;
	float top = -1e9f, run = 0.f;
	for (int i = 0; i < 24; ++i)
	{
		const float a = 15.f * static_cast<float>(i);
		const Vec3 dir = YawDir(a);
		float z = spot.z, got = 0.f;
		Vec3 end = spot;
		for (float d = 120.f; d <= 2600.f; d += 120.f)
		{
			Vec3 q = spot + dir * d;
			const float g = p.Ground({q.x, q.y, z + 110.f}, 300.f);
			if (g < -1e8f || std::fabs(g - z) > 70.f || (g < water - 60.f)) { break; }
			q.z = g;
			if (!p.Free(q + Vec3(0.f, 0.f, 55.f), 48.f, 140.f)) { break; }
			z = g; got = d; end = q;
		}
		if (got < 480.f) { continue; }
		const float hidden = std::fabs(Wrap180(a - cameraYaw)) / 180.f;        // 1 straight behind
		const float score = std::min(got, 2200.f) + hidden * 1500.f;
		if (score > top) { top = score; best = end; run = got; }
	}
	pos = best;
	yaw = run > 0.f ? DirYaw(spot - best) : cameraYaw;
	cruise = Clamp(run / 1.75f, 620.f, 1500.f);
	vel = YawDir(yaw) * (run > 0.f ? cruise : 0.f);
	Enter(Ride::Coming);
	(void)w;
}

void Steed::Halt(const Vec3& at, float face, const Vec3& speed)
{
	pos = at; yaw = face; vel = Flat(speed); marked = false;
	goal = at + Norm(Flat(speed), YawDir(face)) * std::min(Len2D(speed) * 0.42f, 760.f);
	cruise = std::max(Len2D(speed), 300.f);
	late = 0.f; runs = true;
	Enter(Ride::Coming);
	t = 1.f;
}
void Steed::Wait(const Vec3& at, float face) { pos = goal = at; yaw = facing = face; vel = {}; turn = 0.f; marked = false; Enter(Ride::Waiting); }
void Steed::Leave()
{
	if (state == Ride::Away || state == Ride::Leaving) { return; }
	marked = false;
	Enter(Ride::Leaving);
}

void Steed::Tick(float dt, const World& w, const IWorldProbe& p, const Vec3& hero)
{
	(void)w;
	t += dt;
	if (state == Ride::Away || state == Ride::Ridden) { return; }
	const auto Step = [&](const Vec3& want, float rate)
	{
		vel = DampV(Flat(vel), want, rate, dt);
		const Vec3 q = pos + vel * dt;
		const float g = p.Ground({q.x, q.y, pos.z + 100.f}, 420.f);
		if (g < -1e8f || (g < pos.z - 160.f) || !p.Free({q.x, q.y, g + 62.f}, 44.f, 130.f)) { vel = {}; return false; }
		if (runs && p.Ray(q + Vec3(0.f, 0.f, 90.f), q + Vec3(0.f, 0.f, 90.f) + YawDir(yaw) * 125.f).hit) { vel = {}; return false; }
		pos = {q.x, q.y, g > pos.z ? Damp(pos.z, g, 18.f, dt) : std::max(g, pos.z - 520.f * dt)};
		if (g > pos.z + 40.f) { pos.z = g - 40.f; }
		return true;
	};
	const auto Face = [&](float to, float rate) { const float d = Wrap180(to - yaw), k = Clamp(d, -rate * dt, rate * dt); yaw = Wrap180(yaw + k); turn = Damp(turn, dt > 0.f ? k / dt : 0.f, 8.f, dt); };
	switch (state)
	{
	case Ride::Coming:
	{
		const Vec3 to = Flat(goal - pos);
		const float d = Len(to), v = std::min(cruise * haste, std::sqrt(2.f * 1000.f * haste * haste * std::max(d - 8.f, 0.f)) + 40.f);
		const bool ok = Step(Norm(to, YawDir(yaw)) * v, 9.f);
		if (d > 30.f) { Face(DirYaw(to), 320.f); }
		late = ok ? 0.f : late + dt;
		if (d < 34.f || (t > 1.6f && Len(vel) < 30.f && d < 160.f)) { vel = {}; facing = yaw; Enter(Ride::Waiting); break; }
		// Something stood in the way. She turns up at the spot all the same.
		if (late > 0.35f || t > 3.0f) { if (!runs && Dist2D(pos, goal) > 60.f) { pos = goal; } vel = {}; facing = yaw; Enter(Ride::Waiting); }
		break;
	}
	case Ride::Waiting:
		vel = {};
		turn = Damp(turn, 0.f, 6.f, dt);
		if (Dist2D(hero, pos) < 900.f) { marked = false; }
		far_ = Dist(hero, pos) > 7000.f ? far_ + dt : 0.f;
		if (far_ > 10.f) { far_ = 0.f; Reset(); }
		break;
	case Ride::Leaving:
	{
		const Vec3 off = Norm(Flat(pos - hero), YawDir(yaw));
		if (!Step(YawDir(yaw) * std::min(300.f + 900.f * t, 1300.f), 4.f)) { Face(yaw + 90.f, 260.f); }
		else { Face(DirYaw(off), 150.f); }
		if (t > 2.4f) { Reset(); }
		break;
	}
	default: break;
	}
}
} // namespace ab
