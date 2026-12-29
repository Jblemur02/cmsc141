// Prints every way and everyone who is on it tonight.  tool_roads [night]
#include "ab/Roads.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
using namespace ab;
int main(int argc, char** argv)
{
	const int night = argc > 1 ? std::atoi(argv[1]) : 0;
	World w; w.Build(); w.BuildSolids();
	Traffic t;
	const auto t0 = std::chrono::steady_clock::now();
	t.Plan(w);
	const auto t1 = std::chrono::steady_clock::now();
	std::printf("planned in %.0f ms: %d ways, %d groups, %d clues\n", std::chrono::duration<double, std::milli>(t1 - t0).count(), static_cast<int>(t.lanes.size()), static_cast<int>(t.parties.size()), static_cast<int>(t.clues.size()));
	t.Deal(night, {}, {}, {});
	for (const Traffic::Lane& l : t.lanes) { std::printf("way %-28s %-14s camp %2d %s%s %4.0f m  (%.0f,%.0f) to (%.0f,%.0f)\n", l.id.c_str(), GetRegion(l.region).name, l.camp, l.ridge ? "ridge" : "road ", l.loop ? " loop" : "     ", static_cast<double>(l.Length() / kM), static_cast<double>(l.way.front().x / kM), static_cast<double>(l.way.front().y / kM), static_cast<double>(l.way.back().x / kM), static_cast<double>(l.way.back().y / kM)); }
	for (const Party& p : t.parties) { std::printf("%s %-26s %-10s %d of them on %s\n", p.on ? "out " : "home", p.id.c_str(), GetBand(p.band).id, static_cast<int>(p.men.size()), p.lane < 0 ? "-" : t.lanes[static_cast<size_t>(p.lane)].id.c_str()); }
	for (const Traffic::Clue& c : t.clues) { std::printf("clue %-24s %d (%.0f,%.0f)\n", c.id.c_str(), c.kind, static_cast<double>(c.pos.x / kM), static_cast<double>(c.pos.y / kM)); }
	for (size_t i = 0; i < w.outposts.size(); ++i) { std::vector<Vec3> way; float far = 0.f; std::set<std::string> gone{w.outposts[i].id}; const int n = t.NearestCamp(w.outposts[i].road[0], gone, &far); std::printf("%-20s nearest other camp %s %.0f m\n", w.outposts[i].id.c_str(), n < 0 ? "none" : w.outposts[static_cast<size_t>(n)].id.c_str(), static_cast<double>(far / kM)); }
	return 0;
}
