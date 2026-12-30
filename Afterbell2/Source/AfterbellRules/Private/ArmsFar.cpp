// The ranged weapons that are neither among the first eight nor trophies: what several of them share. Who does what is in ArmsFar.h.
#include "ArmsFar.h"

namespace ab
{
namespace Far
{
void Ready(RangedCall& c, float seconds) { if (c.Aim().sinceShot > 0.25f || c.Armed()) { c.Arm(seconds); } }

const Foresight* Sight(const RangedCall& c)
{
	const Foresight& f = c.duel.foresight;
	return Aims(c) && f.fate != Fate::Empty && f.fate != Fate::Unloaded && Len(f.land) > 0.f ? &f : nullptr;
}

bool OverWater(const RangedCall& c, const Vec3& p)
{
	const RayHit h = c.Trace(p + Vec3(0.f, 0.f, 40.f), p - Vec3(0.f, 0.f, 260.f));
	if (h.hit && (h.tags & ST_Water)) { return true; }
	if (c.Water() && std::fabs(p.z - c.Ren().pos.z) < 260.f && Dist2D(p, c.Ren().pos) < 3000.f) { return true; }
	WorldThing pool;
	return c.Ask("reflection", p, 300.f, pool);
}

GroundMark* Mine(const RangedCall& c, int kind)
{
	for (size_t i = c.duel.marks.size(); i-- > 0;) { GroundMark& m = c.duel.marks[i]; if (m.arm == c.weapon && m.kind == kind && m.life > 0.f) { return &m; } }
	return nullptr;
}

bool LookThere(RangedCall& c, Fighter& f, const Vec3& at, float seconds)
{
	if (!SignCall::Movable(f) || !c.real) { return false; }
	if (f.aware)
	{
		if (!c.Daze(f, seconds)) { return false; }
		f.lead = at; f.lost = 1.f;       // he believes that Ren is over there, until he can see again
		return true;
	}
	f.lead = f.goal = at; f.doubt = std::max(f.doubt, 0.55f); f.march = false;
	if (f.mind == Mind::Calm) { f.mind = Mind::Curious; f.mindT = f.idle = f.detour = f.stuck = 0.f; c.Tell(Ev::Doubt, f.pos + Vec3(0.f, 0.f, f.height), {}, f.id); }
	return true;
}

float Passed(const Shot& s, const Vec3& foot, float high, float dt)
{
	Vec3 a, b;
	return SegSeg(s.pos - s.vel * dt, s.pos, foot, foot + Vec3(0.f, 0.f, high), a, b);
}
} // namespace Far

void ArmsFar(ArmBook& b)
{
	Far::Bows(b);
	Far::Bolts(b);
	Far::Blades(b);
	Far::Voices(b);
	Far::Looks(b);
}
} // namespace ab
