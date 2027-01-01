// Walks to every bare hook beside the roads, hangs a light there, and looks at where people in trouble may be found and how far it is from there to help.
#include "cases.h"
#include "road.h"

namespace
{
int Hook(const Rig& r, Region region) { for (size_t i = 0; i < r.g.roads.havens.size(); ++i) { if (r.g.roads.havens[i].region == region) { return static_cast<int>(i); } } return -1; }
}

int main()
{
	Rig r;
	Begin(r, false);
	Alone(r, -1);
	const Traffic& t = r.g.roads;
	const std::vector<int> lands = Lands(r.world);
	// One in every land that has roads, on both shores.
	std::printf("%zu hooks\n", t.havens.size());
	int near_ = 0, far_ = 0;
	std::set<Region> in;
	for (const Traffic::Haven& h : t.havens) { in.insert(h.region); (static_cast<int>(h.region) < 6 ? near_ : far_) += 1; CHECKM(World::RegionAt(h.pos) == h.region, "%s stands in another land", h.id.c_str()); }
	CHECKM(t.havens.size() >= 6 && in.size() >= 4 && near_ >= 3 && far_ >= 3, "%zu hooks in %zu lands, %d and %d", t.havens.size(), in.size(), near_, far_);
	CHECKM(in.size() == lands.size(), "%zu of %zu lands have one", in.size(), lands.size());

	for (const int k : lands)
	{
		const Region region = static_cast<Region>(k);
		const int i = Hook(r, region);
		if (i < 0) { continue; }
		const Traffic::Haven h = t.havens[static_cast<size_t>(i)];
		// Nothing leans on it, and nobody has a camp, a fight or an arena there.
		for (const Thing& o : r.world.things) { CHECKM(Dist2D(o.pos, h.pos) > 900.f, "%s stands %.0f cm from %s", h.id.c_str(), D(Dist2D(o.pos, h.pos)), o.id.c_str()); }
		for (const Outpost& o : r.world.outposts) { CHECKM(Dist2D(o.pos, h.pos) > o.radius + 4000.f, "%s is at the door of %s", h.id.c_str(), o.id.c_str()); }
		for (const Encounter& e : r.world.encounters) { CHECKM(Dist2D(e.pos, h.pos) > 4000.f, "%s is in the middle of %s", h.id.c_str(), e.id.c_str()); }
		for (const Arena& a : r.world.arenas) { CHECKM(Dist2D(a.pos, h.pos) > a.radius + 2000.f, "%s is in the arena %s", h.id.c_str(), GetBoss(a.boss).id); }
		for (int a = 0; a < 12; ++a) { const Vec3 q = h.pos + YawDir(30.f * static_cast<float>(a)) * 180.f; CHECKM(r.world.Free(q + Vec3(0.f, 0.f, 60.f), 30.f, 110.f), "something stands beside %s", h.id.c_str()); }
		float road = 1e9f;
		for (const Traffic::Lane& l : t.lanes) { for (const Vec3& p : l.way) { road = std::min(road, Dist2D(p, h.pos)); } }
		CHECKM(road < 2000.f, "%s is %.0f m from the road", h.id.c_str(), D(road / 100.f));

		// On foot, from thirty metres away.
		std::vector<Vec3> way;
		Vec3 from;
		for (int a = 0; a < 24 && way.empty(); ++a) { from = h.pos + YawDir(h.yaw + 15.f * static_cast<float>(a % 2 ? -(a + 1) / 2 : a / 2)) * 3000.f; from.z = r.world.MeshHeight(from.x, from.y); if (!Traffic::Stand(r.world, from) || !Traffic::Thread(r.world, from, h.pos + YawDir(h.yaw) * 150.f, 100.f, way)) { way.clear(); } }
		CHECKM(!way.empty(), "no way to %s", h.id.c_str());
		r.Teleport(from, DirYaw(h.pos - from));
		CHECKM(r.Walk(h.pos + YawDir(h.yaw) * 150.f, 40.f, 120.f), "he does not get to %s", h.id.c_str());
		for (int n = 0; n < 60; ++n) { Pad q; q.move = Dist2D(h.pos, r.g.stride.pos) > 170.f ? Norm(Flat(h.pos - r.g.stride.pos)) * 0.5f : Vec3(); r.Tick(q); }
		std::printf("%-34s %5.0f %5.0f  road %4.1f m\n", h.id.c_str(), D(h.pos.x / 100.f), D(h.pos.y / 100.f), D(road / 100.f));
		// Without the skill there is a word about it and nothing to do. With it there is a light.
		CHECKM(r.g.prompt.verb == Verb::Asleep && r.g.prompt.text.find("Lantern Line") != std::string::npos, "at %s he reads: %s (%d, %.0f cm, fight %d)", h.id.c_str(), r.g.prompt.text.c_str(), static_cast<int>(r.g.prompt.verb), D(Dist2D(r.g.stride.pos, h.pos)), r.g.duel.InFight() ? 1 : 0);
		Pad p; p.interact = true;
		r.Tick(p); CHECK(!r.g.Hung(h));
	}
	Give(r, Ability::LanternLine);
	for (const Traffic::Haven& h : r.g.roads.havens)
	{
		r.Teleport(h.pos + YawDir(h.yaw) * 150.f, h.yaw + 180.f); r.Run(0.3f);
		CHECKM(r.g.prompt.verb == Verb::Ward && r.g.prompt.text == "Hang a light here", "%s: %s", h.id.c_str(), r.g.prompt.text.c_str());
		Pad p; p.interact = true;
		r.Tick(p); r.Run(0.2f);
		CHECKM(r.g.Hung(h), "no light at %s", h.id.c_str());
		CHECKM(r.g.prompt.verb != Verb::Ward, "the box opens before anybody has come");
	}
	Reload(r);
	for (const Traffic::Haven& h : r.g.roads.havens) { CHECKM(r.g.Hung(h), "the light at %s is gone after a load", h.id.c_str()); }

	// Somebody hurt may be found in two places of every land at least, and from each of them there is a way to help.
	for (const int k : lands)
	{
		const std::vector<Traffic::Call>& from = r.g.roads.calls[static_cast<size_t>(k)];
		CHECKM(from.size() >= 2, "%s has %zu places", GetRegion(static_cast<Region>(k)).name, from.size());
		for (const Traffic::Call& c : from)
		{
			const Traffic::Lane& l = r.g.roads.lanes[static_cast<size_t>(c.lane)];
			size_t hint = 0;
			const Vec3 at = Traffic::Along(l.way, l.at, c.at, hint);
			float best = 1e9f, light = 1e9f;
			std::vector<Vec3> way;
			for (const Refuge& f : r.g.Refuges()) { if (Dist2D(f.pos, at) > 90000.f) { continue; } const float far = r.g.roads.WayOver(at, f.pos, way); if (far > 0.f) { (f.haven < 0 ? best : light) = std::min(f.haven < 0 ? best : light, far); } }
			std::printf("%-22s %-28s shrine %4.0f m, light %4.0f m%s\n", GetRegion(static_cast<Region>(k)).name, l.id.c_str(), D(best / 100.f), D(std::min(light, 999900.f) / 100.f), c.stone ? ", something to hide behind" : "");
			CHECKM(best < 90000.f, "no help anywhere near %s", l.id.c_str());
		}
	}
	return Done("resolve_places");
}
