#include "ab/Going.h"
#include "FarLand.h"

namespace ab
{
const char* GoingName(Going g)
{
	static const char* n[kGoings] = {"Open ground", "Road", "Shallows", "Mud", "Sand", "Scree", "Snow", "Narrow trail"};
	return n[static_cast<int>(g)];
}
const Habit& HabitOf(Mount m)
{
	//                 firm   road  shallow mud   sand  scree snow  trail    steep  ford   tire  loud
	static const Habit t[kMounts] = {
		{{0.93f, 1.00f, 0.48f, 0.40f, 0.70f, 0.00f, 0.80f, 0.00f}, 0.50f, 75.f, 1.00f, 1.00f, "Fastest on any road"},
		{{1.00f, 0.96f, 0.55f, 0.50f, 0.78f, 0.00f, 0.92f, 1.00f}, 0.25f, 80.f, 1.00f, 0.80f, "Clears fallen trees, runs narrow trails"},
		{{0.98f, 0.96f, 1.00f, 1.00f, 0.85f, 0.00f, 0.95f, 0.45f}, 0.35f, 150.f, 1.00f, 0.60f, "Runs through shallows and mud"},
		{{0.95f, 0.97f, 0.52f, 0.45f, 1.00f, 0.00f, 0.80f, 0.00f}, 0.45f, 75.f, 0.00f, 1.05f, "Never tires, on sand or off it"},
		{{1.00f, 0.98f, 0.48f, 0.45f, 0.78f, 1.00f, 0.95f, 0.55f}, 0.00f, 75.f, 0.80f, 0.95f, "Climbs loose scree"},
		{{1.00f, 0.96f, 0.48f, 0.50f, 0.84f, 0.00f, 1.00f, 0.60f}, 0.30f, 75.f, 1.00f, 0.42f, "Guards hear her late"}};
	return t[static_cast<int>(m)];
}
uint32_t ShyOf(Mount m)
{
	const Habit& h = HabitOf(m);
	return (h.pace[static_cast<int>(Going::Scree)] > 0.f ? 0u : ST_Scree) | (h.pace[static_cast<int>(Going::Trail)] > 0.f ? 0u : ST_Trail);
}
float FootPace(Going g) { return g == Going::Mud ? 0.60f : g == Going::Scree ? 0.55f : 1.f; }
const char* Refusal(Going g)
{
	return g == Going::Scree ? "Loose scree. A ram would climb it." : g == Going::Trail ? "Too narrow for hooves like these. A stag would run it." : "";
}

Going GoingAt(const Vec3& p, uint32_t tags, float water)
{
	if (tags & ST_Ice) { return Going::Firm; }          // whatever lies on the bed below it
	if (tags & ST_Mud) { return Going::Mud; }
	if (tags & ST_Scree) { return Going::Scree; }
	if (tags & ST_Trail) { return Going::Trail; }
	if ((tags & (ST_Shallow | ST_Water)) || water - p.z > 14.f) { return Going::Shallow; }
	if (tags & ST_Sand) { return Going::Sand; }
	const float land = World::Height(p.x, p.y);
	if (p.z > land + 45.f) { return Going::Road; }      // planks and paving
	const float up = Norm({World::Height(p.x - 120.f, p.y) - World::Height(p.x + 120.f, p.y), World::Height(p.x, p.y - 120.f) - World::Height(p.x, p.y + 120.f), 240.f}).z;
	switch (World::GroundMat(p.x, p.y, land, up))
	{
	case Mat::Cobble: case Mat::Earth: return Going::Road;
	case Mat::RedEarth: return FarTread(p.x / kM, p.y / kM, 0.f) == Mat::Count ? Going::Firm : Going::Road;      // the desert and its tracks are one colour
	case Mat::Sand: return Going::Sand;
	case Mat::Mud: return Going::Mud;
	case Mat::Snow: case Mat::Ice: return Going::Snow;
	default: return Going::Firm;
	}
}

Stuff StuffAt(const Vec3& p, uint32_t tags, float water)
{
	if (tags & ST_Ice) { return Stuff::Stone; }
	if (tags & ST_Mud) { return Stuff::Mud; }
	if ((tags & ST_Water) || water > p.z + 1.f) { return Stuff::Water; }
	if (tags & (ST_Trail | ST_Beam)) { return Stuff::Wood; }
	if (tags & ST_Scree) { return Stuff::Stone; }
	if (tags & (ST_Sand | ST_Shallow)) { return Stuff::Sand; }
	const float land = World::Height(p.x, p.y);
	if (p.z > land + 45.f) { const Region r = World::RegionAt(p); return r == Region::DrownedHarbor || r == Region::ReedDelta ? Stuff::Wood : Stuff::Stone; }        // planks there, paving everywhere else
	const float up = Norm({World::Height(p.x - 120.f, p.y) - World::Height(p.x + 120.f, p.y), World::Height(p.x, p.y - 120.f) - World::Height(p.x, p.y + 120.f), 240.f}).z;
	switch (World::GroundMat(p.x, p.y, land, up))
	{
	case Mat::Cobble: case Mat::Rock: case Mat::RedRock: case Mat::Basalt: case Mat::Ice: return Stuff::Stone;
	case Mat::Sand: return Stuff::Sand;
	case Mat::Mud: return Stuff::Mud;
	case Mat::Snow: case Mat::Salt: return Stuff::Snow;      // both are a crust that breaks
	default: return Stuff::Soft;
	}
}

float Footing::Breathe(float dt, float pace, float gallop)
{
	if ((puff -= dt) > 0.f) { return -1.f; }
	const float work = std::max(Clamp01(pace / std::max(gallop, 1.f)), 1.f - wind);
	// At a gallop one breath to a stride, at rest one now and then.
	puff = work > 0.62f ? 0.46f : work > 0.25f ? Lerp(1.7f, 0.7f, (work - 0.25f) / 0.37f) : 3.4f;
	return Clamp(work * 0.7f + (1.f - wind) * 0.4f, 0.04f, 0.98f);
}

void Footing::Take(Mount m, float dt)
{
	const int now = static_cast<int>(m);
	if (m != whose)
	{
		const int was = static_cast<int>(whose);
		winds[was] = wind; blown[was] = spent; wind = winds[now]; spent = blown[now]; whose = m;
	}
	for (int i = 0; i < kMounts; ++i) { if (i != now) { winds[i] = std::min(1.f, winds[i] + dt / kRest); blown[i] = blown[i] && winds[i] < 0.35f; } }
}

void Footing::Tick(float dt, Mount m, bool riding, const Stride& s, StrideInput& in)
{
	Take(m, dt);
	if ((look -= dt) <= 0.f || !riding) { if (s.grounded) { look = 0.1f; on = GoingAt(s.pos, s.floorTags, in.water); } }
	if (!riding)
	{
		// Left to itself it gets its wind back, wherever it stands.
		wind = std::min(1.f, wind + dt / kRest);
		spent = spent && wind < 0.35f;
		if (s.grounded) { in.runScale *= FootPace(on); }
		return;
	}
	const Habit& h = HabitOf(m);
	const MountDef& d = GetMount(m);
	const float share = h.pace[static_cast<int>(on)];
	in.going = share > 0.f ? share : 0.30f;             // it got there somehow: let it pick its way off again
	in.ford = h.ford; in.steep = h.steep;
	in.shy = ShyOf(m);
	if (s.grounded && s.Pace() > d.canter * 1.12f * in.going)
	{
		// A made road is half the work, soft ground twice as much. Sable was raised on roads.
		const float work = on == Going::Road ? (m == Mount::Sable ? 0.4f : 0.6f) : share < 0.9f ? 1.8f : 1.f;
		wind = std::max(0.f, wind - dt * h.tire * work / kWind);
		if (wind <= 0.f) { spent = true; }
	}
	else { wind = std::min(1.f, wind + dt / kRest * (s.Pace() > d.canter * 0.6f ? 0.55f : 1.f)); }
	if (spent && wind > 0.35f) { spent = false; }
	in.spent = spent;
}
} // namespace ab
