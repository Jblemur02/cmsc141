// The horse holds together at every pace, keeps its hooves where it puts them, and beats the right rhythm.
#include "ab/Horse.h"
#include "check.h"
#include <cmath>
#include <string>
using namespace ab;
static size_t N(HB b) { return static_cast<size_t>(b); }
static float Off(const Mat3& m) { return std::max({std::fabs(Len(m.x) - 1.f), std::fabs(Len(m.y) - 1.f), std::fabs(Dot(m.x, m.y)), Len(Cross(m.x, m.y) - m.z)}); }
/** Largest change in the distance between joints that share a bone. */
static float Stretch(const HorseRig& h)
{
	static const HB pairs[][2] = {
		{HB::Pelvis, HB::Loin}, {HB::Loin, HB::Chest}, {HB::Chest, HB::Neck1}, {HB::Neck1, HB::Neck2}, {HB::Neck2, HB::Neck3}, {HB::Neck3, HB::Head}, {HB::Head, HB::Jaw}, {HB::Chest, HB::ScapulaL}, {HB::Chest, HB::ScapulaR},
		{HB::Pelvis, HB::FemurL}, {HB::Pelvis, HB::FemurR}, {HB::Pelvis, HB::Tail1}, {HB::Tail1, HB::Tail2}, {HB::Tail2, HB::Tail3}, {HB::Tail3, HB::Tail4}, {HB::Tail4, HB::Tail5},
		{HB::ScapulaL, HB::HumerusL}, {HB::HumerusL, HB::RadiusL}, {HB::RadiusL, HB::CannonL}, {HB::CannonL, HB::PasternL}, {HB::PasternL, HB::HoofL}, {HB::ScapulaR, HB::HumerusR}, {HB::HumerusR, HB::RadiusR}, {HB::RadiusR, HB::CannonR}, {HB::CannonR, HB::PasternR}, {HB::PasternR, HB::HoofR},
		{HB::FemurL, HB::TibiaL}, {HB::TibiaL, HB::ShankL}, {HB::ShankL, HB::AnkleL}, {HB::AnkleL, HB::HindL}, {HB::FemurR, HB::TibiaR}, {HB::TibiaR, HB::ShankR}, {HB::ShankR, HB::AnkleR}, {HB::AnkleR, HB::HindR}};
	const auto& rest = HorseRig::Standing(h.Who());
	float worst = 0.f;
	for (const auto& p : pairs) { worst = std::max(worst, std::fabs(Dist(h.bones[N(p[0])].pos, h.bones[N(p[1])].pos) - Dist(rest[N(p[0])].pos, rest[N(p[1])].pos))); }
	return worst;
}
int main()
{
	const float dt = 1.f / 60.f;
	const auto& rest = HorseRig::Standing(Mount::Sable);
	{
		float worst = 0.f; for (const Frame3& b : rest) { worst = std::max(worst, Off(b.m)); }
		CHECKM(worst < 0.001f, "standing bones are sound (%.4f)", static_cast<double>(worst));
		CHECK(std::fabs(rest[N(HB::HoofL)].pos.y + rest[N(HB::HoofR)].pos.y) < 0.01f && rest[N(HB::HoofR)].pos.y > 0.f);
		CHECKM(rest[N(HB::Tail5)].pos.z > 30.f && rest[N(HB::Tail5)].pos.z < 70.f, "tail hangs (%.1f)", static_cast<double>(rest[N(HB::Tail5)].pos.z));
		// The solver finds the joints that the shape gives.
		const HorseShape& s = GetShape(Mount::Sable);
		CHECKM(Dist(rest[N(HB::RadiusR)].pos, s.fore[2]) < 4.f, "elbow (%.1f)", static_cast<double>(Dist(rest[N(HB::RadiusR)].pos, s.fore[2])));
		CHECKM(Dist(rest[N(HB::TibiaR)].pos, s.hind[1]) < 7.f, "stifle (%.1f)", static_cast<double>(Dist(rest[N(HB::TibiaR)].pos, s.hind[1])));
		CHECKM(Dist(rest[N(HB::ShankR)].pos, s.hind[2]) < 7.f, "hock (%.1f)", static_cast<double>(Dist(rest[N(HB::ShankR)].pos, s.hind[2])));
	}
	struct { const char* name; float pace; const char* order; float air; } gaits[] = {{"walk", 150.f, "2031", 0.f}, {"trot", 400.f, "", 0.f}, {"canter", 750.f, "2", 0.05f}, {"gallop", 1300.f, "2301", 0.2f}, {"race", 1950.f, "2301", 0.2f}};
	for (const auto& g : gaits)
	{
		HorseRig h; h.Reset(Mount::Sable); HorseInput in; in.pace = g.pace; in.ridden = true;
		float slid = 0.f, stretch = 0.f, off = 0.f, low = 0.f, pop = 0.f; std::string order; int beats = 0, floats = 0, frames = 0; Vec3 last;
		for (int i = 0; i < 600; ++i)
		{
			in.pos.x += in.pace * dt; h.Tick(dt, in);
			if (i < 120) { last = h.bones[N(HB::Head)].pos; continue; }
			++frames;
			slid = std::max(slid, h.slid); stretch = std::max(stretch, Stretch(h)); for (const Frame3& b : h.bones) { off = std::max(off, Off(b.m)); }
			pop = std::max(pop, Dist(last, h.bones[N(HB::Head)].pos)); last = h.bones[N(HB::Head)].pos;
			for (const HB b : {HB::HoofL, HB::HoofR, HB::HindL, HB::HindR}) { low = std::min(low, h.bones[N(b)].pos.z - 6.f); }
			for (const HorseRig::Fall& f : h.falls) { order += static_cast<char>('0' + f.foot); ++beats; CHECKM(std::fabs(f.pos.z) < 2.f, "%s: a hoof lands on the ground (%.1f)", g.name, static_cast<double>(f.pos.z)); }
			bool carried = false; for (int k = 0; k < 4; ++k) { const HB b = k == 0 ? HB::HoofL : k == 1 ? HB::HoofR : k == 2 ? HB::HindL : HB::HindR; carried |= h.bones[N(b)].pos.z < 11.f; } floats += carried ? 0 : 1;
		}
		const float want = 4.f * g.pace / HorseRig::Reach(g.pace) * 8.f;
		CHECKM(slid < 4.f, "%s: hooves hold the ground (%.2f cm in a frame)", g.name, static_cast<double>(slid));
		CHECKM(stretch < 0.05f, "%s: bones keep their length (%.3f)", g.name, static_cast<double>(stretch));
		CHECKM(off < 0.002f, "%s: bones are sound (%.4f)", g.name, static_cast<double>(off));
		CHECKM(low > -3.f, "%s: hooves stay out of the ground (%.1f)", g.name, static_cast<double>(low));
		CHECKM(pop < 9.f, "%s: the head moves smoothly (%.1f)", g.name, static_cast<double>(pop));
		CHECKM(std::fabs(static_cast<float>(beats) - want) <= 4.f, "%s: %d hoofbeats, %.0f expected", g.name, beats, static_cast<double>(want));
		if (g.order[0] && g.order[1]) { CHECKM((order + order).find(std::string(g.order) + g.order) != std::string::npos, "%s: the feet fall in the right order (%s)", g.name, order.substr(0, 12).c_str()); }
		CHECKM(g.air > 0.f ? floats > static_cast<int>(static_cast<float>(frames) * g.air * 0.5f) : floats < frames / 3, "%s: %d of %d frames off the ground", g.name, floats, frames);
	}
	// Everything at once: starts, turns, stops, jumps, slopes and rearing.
	{
		HorseRig h; h.Reset(Mount::Sable); HorseInput in; in.ridden = true; float stretch = 0.f, off = 0.f, jerk = 0.f; Vec3 last[kHorseBones]; bool first = true; int falls = 0; const char* where = ""; float when = 0.f;
		for (int i = 0; i < 3600; ++i)
		{
			const float t = static_cast<float>(i) * dt, wave = 0.5f + 0.5f * std::sin(t * 0.6f);
			in.pace = 1950.f * wave * wave; in.turn = 90.f * std::sin(t * 1.3f); in.braking = std::fmod(t, 9.f) > 8.f; in.side = std::fmod(t, 7.f) < 0.3f ? 600.f : 0.f; in.yaw = Wrap180(in.yaw + in.turn * dt);
			const float jump = std::fmod(t, 5.f); in.grounded = jump > 0.8f; in.rise = in.grounded ? 0.f : 730.f - 1780.f * jump; in.pos += YawDir(in.yaw) * (in.pace * dt); in.pos.z = in.grounded ? 0.f : std::max(0.f, 730.f * jump - 890.f * jump * jump);
			if (i % 900 == 850) { h.Rear(); }
			h.Tick(dt, in); falls += static_cast<int>(h.falls.size());
			stretch = std::max(stretch, Stretch(h)); for (const Frame3& b : h.bones) { off = std::max(off, Off(b.m)); }
			for (int b = 0; b < kHorseBones; ++b) { const Vec3 p = h.bones[static_cast<size_t>(b)].pos; if (!first && b < static_cast<int>(HB::Tail1)) { const float d = Dist(p, last[b]); if (d > jerk) { jerk = d; where = HorseBoneName(b); when = t; } } last[b] = p; } first = false;
		}
		CHECKM(stretch < 0.05f && off < 0.002f, "a wild ride keeps her whole (%.3f, %.4f)", static_cast<double>(stretch), static_cast<double>(off));
		CHECKM(jerk < 24.f, "and without jumps in the body (%s %.1f cm in a frame at %.2f)", where, static_cast<double>(jerk), static_cast<double>(when));
		CHECKM(falls > 200, "%d hoofbeats", falls);
	}
	return Done("horse");
}
