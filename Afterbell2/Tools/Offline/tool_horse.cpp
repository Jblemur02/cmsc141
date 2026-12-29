// Bone frames of a mount in many moments, for the sculptor and for contact sheets. "rest" writes the skeleton the body is modelled around.
// tool_horse OUT rest|ride|poses [sable|bracken|rill|flint|slate|veil]
#include "ab/Cast.h"
#include "ab/Figure.h"
#include "ab/Horse.h"
#include <cstdio>
#include <cstring>
using namespace ab;
static void Put(std::FILE* f, const Frame3& x) { for (const Vec3& v : {x.pos, x.m.x, x.m.y, x.m.z}) { std::fprintf(f, " %.4f %.4f %.4f", static_cast<double>(v.x), static_cast<double>(v.y), static_cast<double>(v.z)); } }
int main(int argc, char** argv)
{
	if (argc < 3) { return 1; }
	Mount who = Mount::Sable;
	for (int i = 0; i < kMounts; ++i) { if (argc > 3 && !std::strcmp(argv[3], GetMount(static_cast<Mount>(i)).id)) { who = static_cast<Mount>(i); } }
	std::FILE* f = std::fopen(argv[1], "w");
	if (!f) { return 1; }
	if (!std::strcmp(argv[2], "rest"))
	{
		const auto& r = HorseRig::Standing(who);
		for (int i = 0; i < kHorseBones; ++i) { std::fprintf(f, "%s", HorseBoneName(i)); Put(f, r[static_cast<size_t>(i)]); std::fprintf(f, "\n"); }
		// Where the rider sits, for the saddler. Sable's saddle was made before anybody asked.
		const HorseShape& q = GetShape(who); const Vec3 at[4] = {q.seat, q.stirrup, q.bit, q.horn}; const char* what[4] = {"seat", "stirrup", "bit", "horn"};
		for (int i = 0; i < 4 && who != Mount::Sable; ++i) { std::fprintf(f, "%s %.2f %.2f %.2f\n", what[i], static_cast<double>(at[i].x), static_cast<double>(at[i].y), static_cast<double>(at[i].z)); }
		std::fclose(f); return 0;
	}
	if (!std::strcmp(argv[2], "ride"))
	{
		// The horse and Ren on her back, in the same moments: 41 frames of hers, then the 29 of the rider in game units, then 13 points of each rein.
		const float rides[] = {0.f, 170.f, 400.f, 1300.f, 1950.f, 750.f, 1300.f, 1300.f}; const char* what[] = {"halt", "walkride", "trotride", "gallopride", "raceride", "canterride", "jumpride", "landride"}; const float ft = 1.f / 120.f;
		for (int g = 0; g < 8; ++g)
		{
			HorseRig h; h.Reset(who); HorseInput in; in.pace = rides[g]; in.ridden = true; Animator a; a.Reset(Look::Ren); PoseInput p; p.gait = Gait::Ride; p.main = Gear::None; p.armed = false; p.horse = &h;
			for (int i = 0; i < 700 + 7 * g; ++i) { in.pos.x += in.pace * ft; h.Tick(ft, in); p.pos = in.pos; p.vel = {in.pace, 0.f, 0.f}; p.gaitT += ft; a.Tick(ft, p); }
			// Over something, near the top of the leap, and a moment after the ground is back.
			if (g > 5)
			{
				in.grounded = false; in.rise = GetMount(who).jump;
				for (int i = 0; i < (g == 6 ? 40 : 400) && !(i > 9 && in.pos.z <= 0.f); ++i) { in.pos.x += in.pace * ft; in.pos.z = std::max(0.f, in.pos.z + in.rise * ft); in.rise -= 1780.f * ft; h.Tick(ft, in); p.pos = in.pos; p.vel = {in.pace, 0.f, in.rise}; p.gaitT += ft; a.Tick(ft, p); }
				if (g == 7) { in.grounded = true; in.pos.z = 0.f; in.rise = 0.f; for (int i = 0; i < 10; ++i) { in.pos.x += in.pace * ft; h.Tick(ft, in); p.pos = in.pos; p.vel = {in.pace, 0.f, 0.f}; p.gaitT += ft; a.Tick(ft, p); } }
			}
			std::fprintf(f, "%s", what[g]); for (int i = 0; i < kHorseBones; ++i) { Frame3 x = h.World(static_cast<HB>(i)); x.pos = x.pos - in.pos; Put(f, x); }
			std::array<Frame3, kBones> b; for (int j = 0; j < kMainBones; ++j) { b[static_cast<size_t>(j)] = a.World(static_cast<Joint>(j)); } HalfBones(b); for (Frame3 x : b) { x.pos = x.pos - in.pos; Put(f, x); }
			for (int i = 0; i < 2; ++i) { Ribbon r; Cast::Rein(h, i, &a, false, r); for (const Vec3& q : r.p) { std::fprintf(f, " %.4f %.4f %.4f", static_cast<double>(q.x - in.pos.x), static_cast<double>(q.y - in.pos.y), static_cast<double>(q.z - in.pos.z)); } }
			std::fprintf(f, "\n");
		}
		std::fclose(f); return 0;
	}
	const auto Line = [&](const char* name, const HorseRig& h) { std::fprintf(f, "%s", name); for (const Frame3& b : h.bones) { Put(f, b); } std::fprintf(f, "\n"); };
	const float paces[] = {150.f, 400.f, 750.f, 1300.f, 1950.f};
	const char* names[] = {"walk", "trot", "canter", "gallop", "race"};
	const float dt = 1.f / 120.f;
	for (int g = 0; g < 5; ++g)
	{
		HorseRig h; h.Reset(who); HorseInput in; in.pace = paces[g]; in.ridden = true;
		for (int i = 0; i < 480; ++i) { in.pos.x += in.pace * dt; h.Tick(dt, in); }
		int next = 0; float last = 2.f;
		for (int i = 0; i < 900 && next < 8; ++i) { in.pos.x += in.pace * dt; h.Tick(dt, in); const float aim = static_cast<float>(next) / 8.f; if ((next == 0 && h.phase < last && last > 0.8f && h.phase < 0.2f) || (next > 0 && h.phase >= aim)) { char n[32]; std::snprintf(n, sizeof n, "%s%d", names[g], next); Line(n, h); ++next; } last = h.phase; }
	}
	{
		HorseRig h; h.Reset(who); HorseInput in;
		for (int i = 0; i < 200; ++i) { h.Tick(dt, in); } Line("stand", h);
		h.Rear(); for (int i = 0; i < 65; ++i) { h.Tick(dt, in); } Line("rear", h);
		in.pace = 1300.f; for (int i = 0; i < 240; ++i) { in.pos.x += in.pace * dt; h.Tick(dt, in); }
		in.grounded = false; in.rise = 730.f; int n = 0; for (int i = 0; i < 98; ++i) { in.pos.x += in.pace * dt; in.pos.z += in.rise * dt; in.rise -= 1780.f * dt; h.Tick(dt, in); if (i == 14 || i == 46 || i == 88) { char t[16]; std::snprintf(t, sizeof t, "jump%d", n++); Line(t, h); } }
		in.grounded = true; in.pos.z = 0.f; in.rise = 0.f; for (int i = 0; i < 12; ++i) { in.pos.x += in.pace * dt; h.Tick(dt, in); } Line("land", h);
		in.braking = true; for (int i = 0; i < 40; ++i) { in.pace = std::max(0.f, in.pace - 2600.f * dt); in.pos.x += in.pace * dt; h.Tick(dt, in); } Line("brake", h);
	}
	std::fclose(f);
	return 0;
}
