// Every thing that wants a tool: how many there are, that they stand free, and that Ren gets to each of them on foot.
// parts: count walk free lead
#include "craftrig.h"
#include "ab/Sound.h"

static const int kLeast[] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 12};
static const char* const kKind[] = {"winches", "posterns", "crossings", "stakes", "beacons", "travelers", "mirrors", "plates", "workshops", "boxes"};

static void Counted(Hands& r)
{
	r.Fresh();
	std::set<std::string> ids;
	for (int k = 0; k < kCraftKinds; ++k)
	{
		std::set<int> lands; int n = 0, west = 0, east = 0;
		for (const Craftwork& c : r.world.crafts)
		{
			if (static_cast<int>(c.kind) != k) { continue; }
			++n; lands.insert(static_cast<int>(c.region)); (c.pos.y < kFarShore ? west : east)++;
			CHECKM(ids.insert(c.id).second && !c.name.empty(), "%s", c.id.c_str()); CHECK(World::RegionAt(c.pos) == c.region);
			CHECKM(c.mark.empty() || r.g.craft.works[static_cast<size_t>(&c - r.world.crafts.data())].mark >= 0, "%s works on nothing", c.id.c_str());
		}
		std::printf("  %d %s in %d regions, %d on the first shore and %d on the far one\n", n, kKind[k], static_cast<int>(lands.size()), west, east);
		CHECKM(n >= kLeast[k] && lands.size() >= 4 && west > 0 && east > 0, "%s", kKind[k]);
	}
	// Two of them never stand on the same spot, and no prompt covers another.
	for (const Craftwork& a : r.world.crafts) { for (const Craftwork& b : r.world.crafts) { if (&a < &b) { CHECKM(Dist(a.pos, b.pos) > 400.f, "%s stands on %s", a.id.c_str(), b.id.c_str()); } } }
	for (const Craftwork& c : r.world.crafts) { if (c.kind == CraftKind::Crossing) { CHECKM(SpanPieces(c) <= 31, "%s has more boards than there is room for", c.id.c_str()); } }
	for (const char* id : {"winch", "latch", "grind", "string_deep", "string_pull", "unbind", "powder", "bind", "lens", "fades", "found", "plate", "winding"}) { CHECKM(FindSound(id) >= 0, "there is no sound %s", id); }
}

/** From the nearest road, over nothing steeper than he can walk. Things behind a gate are reached once the gate has done what it does. */
static void Walked(Hands& r)
{
	r.Fresh();
	float worst = 0.f; std::string what;
	for (size_t i = 0; i < r.world.crafts.size(); ++i)
	{
		const Craftwork& c = r.C(i);
		if (c.kind == CraftKind::Box) { continue; } // test_craft walks into the yards
		// A rope can be spliced from either side, so one of them has to be easy to get to.
		bool there = false, got = false; float len = 0.f; std::string why;
		for (const Vec3& to : {c.pos, c.kind == CraftKind::Crossing ? c.goal : c.pos})
		{
			if (got) { break; }
			const Vec3 road = NearestRoad(r.world, to);
			Nav nav{r.world}; nav.rise = 0.6f; std::vector<Vec3> path;
			if (!nav.Path(road, to, path, std::max(110.f, c.reach - 90.f))) { continue; }
			there = true; len = 0.f; for (size_t k = 1; k < path.size(); ++k) { len += Dist(path[k - 1], path[k]); }
			// The last thirty meters with his own legs.
			size_t from = path.size() - 1; float run = 0.f; while (from > 0 && run < 3000.f) { run += Dist(path[from], path[from - 1]); --from; }
			r.Fresh(); r.Teleport(path[from], DirYaw(to - path[from])); r.For(0.1f);
			for (size_t k = from + 1; k < path.size(); ++k) { r.Go(path[k], 3.f, 70.f, true); }
			r.d.ClearFoes(); r.For(r.d.InFight() ? 6.f : 0.3f); // whoever strolls by is not what this is about
			got = r.About(i);
			char line[200]; std::snprintf(line, sizeof line, "%.0f cm away at %.0f %.0f, prompt %d '%s'", D(Dist(r.g.stride.pos, to)), D(r.g.stride.pos.x / 100.f), D(r.g.stride.pos.y / 100.f), static_cast<int>(r.g.prompt.verb), r.g.prompt.text.c_str()); why = line;
		}
		CHECKM(there, "there is no way from a road to %s", c.id.c_str());
		CHECKM(!there || got, "%s: %s", c.id.c_str(), why.c_str());
		if (len > worst) { worst = len; what = c.id; }
	}
	std::printf("  the longest way from a road is %.0f m, to %s\n", D(worst / 100.f), what.c_str());
}

/** Nothing stands in another thing, in a wall or in the water, and nothing of the story is near enough to lose its prompt. */
static void Free(Hands& r)
{
	r.Fresh();
	for (size_t i = 0; i < r.world.crafts.size(); ++i)
	{
		const Craftwork& c = r.C(i);
		CHECKM(c.pos.z > World::WaterAt(c.pos.x, c.pos.y) - 20.f, "%s is under water", c.id.c_str());
		for (const Thing& t : r.world.things)
		{
			if (t.id.find("healer") == 0) { continue; }
			CHECKM(Dist(t.pos, c.pos) > 350.f, "%s stands %.0f cm from %s", c.id.c_str(), D(Dist(t.pos, c.pos)), t.id.c_str());
		}
		for (const Arena& a : r.world.arenas) { CHECKM(Dist2D(a.pos, c.pos) > a.radius + 300.f, "%s stands in an arena", c.id.c_str()); }
	}
	// Nothing leans into a thing. Free ground all round means that he can always get out again.
	for (size_t i = 0; i < r.world.crafts.size(); ++i) { int open = 0; for (int k = 0; k < 8; ++k) { const Vec3 q = r.C(i).pos + YawDir(45.f * static_cast<float>(k)) * (r.C(i).reach - 70.f); const float z = r.world.Ground(q + Vec3(0.f, 0.f, 120.f), 300.f); open += z > -1e8f && r.world.Free({q.x, q.y, z + 30.f}, 30.f, 150.f) ? 1 : 0; } CHECKM(open >= 3, "%s has %d free sides", r.C(i).id.c_str(), open); }
	// Every mirror sees its eye, and the lamp sees the mirror.
	for (size_t i = 0; i < r.world.crafts.size(); ++i)
	{
		if (r.C(i).kind != CraftKind::Mirror) { continue; }
		const Vec3 at = r.C(i).pos + Vec3(0.f, 0.f, 150.f), eye = r.world.marks[static_cast<size_t>(r.S(i).mark)].Heart();
		const Vec3 to = Norm(eye - at); const RayHit h = r.world.Ray(at + to * 60.f, eye - to * 90.f); CHECKM(!h.hit, "%s does not see its eye", r.C(i).id.c_str());
	}
}

/** Every crossing bears him, both ways, and saves a walk. Every traveler gets to his healer. */
static void Led(Hands& r)
{
	for (size_t i = 0; i < r.world.crafts.size(); ++i)
	{
		const Craftwork c = r.C(i);
		if (c.kind == CraftKind::Crossing)
		{
			r.Fresh(); Nav nav{r.world}; std::vector<Vec3> path; const bool round = nav.Path(c.pos, c.goal, path); float len = 0.f; for (size_t k = 1; k < path.size(); ++k) { len += Dist(path[k - 1], path[k]); }
			const float span = Dist2D(c.pos, c.goal);
			r.g.prog.crafted.insert(c.id); r.Load(); r.Teleport(c.pos, c.yaw); r.For(0.2f);
			const float there = r.Go(c.goal, 30.f, 110.f), back = there > 0.f ? r.Go(c.pos, 30.f, 110.f) : -1.f;
			std::printf("  %s: %.0f m over it, %s %.0f m round\n", c.id.c_str(), D(span / 100.f), round ? "and" : "no way found in", D(len / 100.f));
			CHECKM(there > 0.f && back > 0.f, "%s: %.0f cm of %.0f", c.id.c_str(), D(Dist2D(r.g.stride.pos, c.pos)), D(span)); CHECKM(!round || len > span * 2.f, "%s saves nothing", c.id.c_str());
		}
		if (c.kind == CraftKind::Wounded)
		{
			r.Fresh(); r.Learn(Ability::Splint); CHECKM(r.Front(i) && r.Ready(i), "%s", c.id.c_str()); r.E();
			// As somebody would who knows the way: from corner to corner of it, and not faster than the man behind him.
			Nav nav{r.world}; std::vector<Vec3> path; CHECKM(nav.Path(r.g.stride.pos, c.goal, path, 230.f), "%s: no way to the healer", c.id.c_str());
			for (size_t k = 0; k < path.size(); ++k) { r.Go(path[k], 6.f, 120.f); while (r.g.craft.walker >= 0 && Dist2D(r.g.craft.pos, r.g.stride.pos) > 900.f) { r.Step(); } }
			for (float t = 0.f; t < 20.f && !r.S(i).done; t += r.step) { r.Step(); }
			std::printf("  %s: %.0f m, %.0f s left\n", c.id.c_str(), D(Dist2D(c.pos, c.goal) / 100.f), D(r.g.craft.splint)); CHECKM(r.S(i).done, "%s does not arrive, %.0f cm short", c.id.c_str(), D(Dist2D(r.g.craft.pos, c.goal)));
		}
	}
}

int main(int argc, char** argv)
{
	const std::string part = argc > 1 ? argv[1] : "";
	const struct { const char* name; void (*run)(Hands&); } all[] = {{"count", Counted}, {"walk", Walked}, {"free", Free}, {"lead", Led}};
	Hands r;
	for (const auto& p : all) { if (part.empty() || part == p.name) { p.run(r); } }
	return Done("craftworld");
}
