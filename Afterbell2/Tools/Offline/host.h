#pragma once
// A plain capsule mover. It stands in for Unreal's Character Movement so traversal can be proved offline.
#include "ab/Stride.h"
#include "ab/World.h"

struct Walker
{
	const ab::World* world = nullptr;
	ab::Stride s;
	float radius = 34.f;

	void Slide(const ab::Vec3& delta, bool walk)
	{
		using namespace ab;
		Vec3 left = delta;
		const float h = s.height;
		for (int i = 0; i < 4 && Len(left) > 0.02f; ++i)
		{
			const RayHit hit = world->Sweep(s.pos, s.pos + left, radius, h);
			if (!hit.hit) { s.pos += left; return; }
			const float len = Len(left), go = std::max(0.f, hit.dist - 0.4f);
			s.pos += left * (go / len);
			left = left * (1.f - go / len);
			Vec3 n = hit.normal;
			if (walk && n.z < kWalkZ)
			{
				// Step over kerbs, as the engine does.
				const Vec3 up(0.f, 0.f, 46.f);
				if (!world->Sweep(s.pos, s.pos + up, radius, h).hit)
				{
					const Vec3 dir = Norm(Flat(left)), fwd = dir * std::max(Len2D(left), 4.f);
					if (!world->Sweep(s.pos + up, s.pos + up + fwd, radius, h).hit)
					{
						const RayHit down = world->Sweep(s.pos + up + fwd, s.pos + fwd - Vec3(0.f, 0.f, 2.f), radius, h);
						if (down.hit && down.normal.z >= kWalkZ) { s.pos = down.pos; return; }
					}
				}
				n = Norm(Flat(n), n);
			}
			const float into = Dot(left, n);
			// A hair off the face as well, or rounding finds the same slope again at once and a climber hangs there.
			if (into < 0.f) { left -= n * (into - 0.02f); }
			const float vi = Dot(s.vel, n);
			if (vi < 0.f && !walk) { s.vel -= n * vi; }
			else if (vi < 0.f) { s.vel -= Flat(n) * Dot(Flat(s.vel), Norm(Flat(n))); }
		}
	}
	void Move(float dt, const ab::Vec3& extra = {})
	{
		using namespace ab;
		if (s.Scripted()) { s.grounded = false; return; }
		const bool native = s.gait == Gait::Ground || s.gait == Gait::Slide || s.gait == Gait::Roll || s.gait == Gait::Ride;
		s.pos = world->Resolve(s.pos, radius, s.height);
		if (native && s.grounded)
		{
			Vec3 v = Flat(s.vel) + Flat(extra);
			v.z = -(v.x * s.floorNormal.x + v.y * s.floorNormal.y) / std::max(s.floorNormal.z, 0.3f);
			Slide(v * dt, true);
			Floor(60.f);
		}
		else
		{
			const bool falling = s.vel.z <= 0.f;     // running into a rise turns the speed upward, which is still a landing
			Slide((s.vel + extra) * dt, false);
			s.grounded = false;
			if (falling && !s.OnWall() && s.gait != Gait::Swim) { Floor(3.f); }
			else if (s.gait == Gait::Swim) { Floor(3.f); }
		}
	}
	void Floor(float reach)
	{
		using namespace ab;
		const RayHit f = world->Sweep(s.pos + Vec3(0.f, 0.f, 4.f), s.pos - Vec3(0.f, 0.f, reach), radius, s.height - 6.f);
		s.grounded = f.hit && f.normal.z >= kWalkZ;
		if (f.hit && f.normal.z >= kWalkZ) { s.pos = f.pos + Vec3(0.f, 0.f, 0.4f); s.floorNormal = f.normal; s.floorTags = f.tags; }
		else { s.floorTags = 0; }
	}
};
