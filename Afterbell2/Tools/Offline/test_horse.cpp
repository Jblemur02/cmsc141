// Every mount holds together at every pace, keeps its feet where it puts them, and beats the right rhythm.
#include "ab/Cast.h"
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
struct Hill : IWorldProbe
{
	float tilt = 0.f;                                    // rise per cm going north
	float At(float x) const { return x * tilt; }
	RayHit Ray(const Vec3& a, const Vec3& b) const override
	{
		RayHit h; const float da = a.z - At(a.x), db = b.z - At(b.x);
		if (da >= 0.f && db < 0.f) { const float t = da / (da - db); h.hit = true; h.pos = Mix(a, b, t); h.dist = Dist(a, b) * t; h.normal = Norm({-tilt, 0.f, 1.f}); }
		return h;
	}
	bool Free(const Vec3&, float, float) const override { return true; }
	float Ground(const Vec3& from, float) const override { return At(from.x); }
	float Reach(const Vec3&, const Vec3&, float) const override { return 1.f; }
};
static const HB kFeet[4] = {HB::HoofL, HB::HoofR, HB::HindL, HB::HindR};

static void Test(Mount who)
{
	const float dt = 1.f / 60.f;
	const char* id = GetMount(who).id;
	const auto& rest = HorseRig::Standing(who);
	const HorseShape& s = GetShape(who);
	{
		float worst = 0.f; for (const Frame3& b : rest) { worst = std::max(worst, Off(b.m)); }
		CHECKM(worst < 0.001f, "%s: standing bones are sound (%.4f)", id, static_cast<double>(worst));
		CHECK(std::fabs(rest[N(HB::HoofL)].pos.y + rest[N(HB::HoofR)].pos.y) < 0.01f && rest[N(HB::HoofR)].pos.y > 0.f);
		if (s.tail > 20.f) { CHECKM(rest[N(HB::Tail5)].pos.z > 30.f && rest[N(HB::Tail5)].pos.z < 70.f, "%s: tail hangs (%.1f)", id, static_cast<double>(rest[N(HB::Tail5)].pos.z)); }
		// The solver finds the joints that the shape gives.
		CHECKM(Dist(rest[N(HB::RadiusR)].pos, s.fore[2]) < 4.f, "%s: elbow (%.1f)", id, static_cast<double>(Dist(rest[N(HB::RadiusR)].pos, s.fore[2])));
		CHECKM(Dist(rest[N(HB::TibiaR)].pos, s.hind[1]) < 7.f, "%s: stifle (%.1f)", id, static_cast<double>(Dist(rest[N(HB::TibiaR)].pos, s.hind[1])));
		CHECKM(Dist(rest[N(HB::ShankR)].pos, s.hind[2]) < 7.f, "%s: hock (%.1f)", id, static_cast<double>(Dist(rest[N(HB::ShankR)].pos, s.hind[2])));
	}
	struct { const char* name; float pace; const char* order; float air; } gaits[] = {{"walk", 150.f, "2031", 0.f}, {"trot", 400.f, "", 0.f}, {"canter", 750.f, "2", 0.05f}, {"gallop", 1300.f, "2301", 0.2f}, {"race", GetMount(who).gallop, "2301", 0.2f}};
	float bow[5] = {}, once[5] = {};
	int gait = 0;
	for (const auto& g : gaits)
	{
		HorseRig h; h.Reset(who); HorseInput in; in.pace = g.pace; in.ridden = true;
		float slid = 0.f, stretch = 0.f, off = 0.f, low = 0.f, pop = 0.f, up = -90.f, dn = 90.f; std::string order; int beats = 0, floats = 0, gaps = 0, frames = 0; bool was = true; Vec3 last;
		for (int i = 0; i < 600; ++i)
		{
			in.pos.x += in.pace * dt; h.Tick(dt, in);
			if (i < 120) { last = h.bones[N(HB::Head)].pos; continue; }
			++frames;
			slid = std::max(slid, h.slid); stretch = std::max(stretch, Stretch(h)); for (const Frame3& b : h.bones) { off = std::max(off, Off(b.m)); }
			pop = std::max(pop, Dist(last, h.bones[N(HB::Head)].pos)); last = h.bones[N(HB::Head)].pos;
			for (const HB b : kFeet) { low = std::min(low, h.bones[N(b)].pos.z - rest[N(b)].pos.z + 2.5f); }
			// How far the back bends: the angle between the hips and the ribs.
			const Vec3 a = h.bones[N(HB::Pelvis)].m.x, c = h.bones[N(HB::Chest)].m.x;
			const float arch = (std::atan2(a.z, a.x) - std::atan2(c.z, c.x)) / kDeg; up = std::max(up, arch); dn = std::min(dn, arch);
			for (const HorseRig::Fall& f : h.falls) { order += static_cast<char>('0' + f.foot); ++beats; CHECKM(std::fabs(f.pos.z) < 2.f, "%s %s: a foot lands on the ground (%.1f)", id, g.name, static_cast<double>(f.pos.z)); }
			bool carried = false; for (const HB b : kFeet) { carried |= h.bones[N(b)].pos.z < rest[N(b)].pos.z + 2.5f; } floats += carried ? 0 : 1; gaps += was && !carried ? 1 : 0; was = carried;
		}
		const float want = 4.f * g.pace / HorseRig::Reach(g.pace, who) * 8.f;
		bow[gait] = up - dn; once[gait] = static_cast<float>(gaps) / (g.pace / HorseRig::Reach(g.pace, who) * 8.f); ++gait;
		std::printf("  %-8s %-7s slip %.2f cm a frame, %d beats, %d%% in the air, back bends %.0f degrees\n", id, g.name, static_cast<double>(slid), beats, floats * 100 / frames, static_cast<double>(up - dn));
		CHECKM(slid < (g.pace < 200.f ? 0.45f : 1.8f), "%s %s: feet hold the ground (%.2f cm in a frame)", id, g.name, static_cast<double>(slid));       // at a walk the ground passes at 2.5 cm a frame, so a slip shows sooner
		CHECKM(stretch < 0.05f, "%s %s: bones keep their length (%.3f)", id, g.name, static_cast<double>(stretch));
		CHECKM(off < 0.002f, "%s %s: bones are sound (%.4f)", id, g.name, static_cast<double>(off));
		CHECKM(low > -3.f, "%s %s: feet stay out of the ground (%.1f)", id, g.name, static_cast<double>(low));
		CHECKM(pop < 9.f, "%s %s: the head moves smoothly (%.1f)", id, g.name, static_cast<double>(pop));
		CHECKM(std::fabs(static_cast<float>(beats) - want) <= 4.f, "%s %s: %d beats, %.0f expected", id, g.name, beats, static_cast<double>(want));
		if (g.order[0] && g.order[1]) { CHECKM((order + order).find(std::string(g.order) + g.order) != std::string::npos, "%s %s: the feet fall in the right order (%s)", id, g.name, order.substr(0, 12).c_str()); }
		CHECKM(g.air > 0.f ? floats > static_cast<int>(static_cast<float>(frames) * g.air * 0.5f) : floats < frames / 3, "%s %s: %d of %d frames off the ground", id, g.name, floats, frames);
	}
	// A wolf and a lynx bound: the back bends, and nothing touches the ground twice in every stride. Hooves do it once.
	const bool paws = who == Mount::Rill || who == Mount::Veil;
	CHECKM(paws ? bow[4] > 42.f : bow[4] < 30.f, "%s: the back bends %.0f degrees at speed", id, static_cast<double>(bow[4]));
	if (paws) { CHECKM(once[4] > 1.7f, "%s: %.2f flights a stride", id, static_cast<double>(once[4])); }
	// Up and down a slope of twenty degrees: feet that stand are on the ground.
	for (const float way : {1.f, -1.f})
	{
		Hill hill; hill.tilt = 0.36f; HorseRig h; h.Reset(who); HorseInput in; in.ridden = true; in.pace = 600.f; in.yaw = way > 0.f ? 0.f : 180.f; in.pos.x = way * -3000.f; in.pos.z = hill.At(in.pos.x);
		float gap = 0.f, slid = 0.f;
		for (int i = 0; i < 400; ++i)
		{
			in.pos.x += way * in.pace * dt; in.pos.z = hill.At(in.pos.x); h.Tick(dt, in, &hill);
			if (i < 60) { continue; }
			slid = std::max(slid, h.slid);
			for (const HorseRig::Fall& f : h.falls) { gap = std::max(gap, std::fabs(f.pos.z - hill.At(f.pos.x))); }
		}
		CHECKM(gap < 9.f && slid < 5.f, "%s: feet on a slope are %.1f cm off and slip %.1f", id, static_cast<double>(gap), static_cast<double>(slid));
	}
	// A jump: feet gathered on the way up, reaching down before the landing, and a landing on the fore feet.
	{
		HorseRig h; h.Reset(who); HorseInput in; in.ridden = true; in.pace = 1200.f;
		for (int i = 0; i < 180; ++i) { in.pos.x += in.pace * dt; h.Tick(dt, in); }
		in.grounded = false; in.rise = GetMount(who).jump; float tuck = 0.f, reach = 0.f; bool landed = false;
		while (true)
		{
			in.pos.x += in.pace * dt; in.pos.z += in.rise * dt; in.rise -= 1780.f * dt;
			if (in.pos.z <= 0.f) { break; }
			h.Tick(dt, in); CHECK(h.falls.empty());
			const float fore = std::min(h.bones[N(HB::HoofL)].pos.z, h.bones[N(HB::HoofR)].pos.z);
			if (in.rise > 200.f) { tuck = std::max(tuck, fore); } reach = fore;
		}
		in.pos.z = 0.f; in.grounded = true; in.rise = 0.f; h.Tick(dt, in);
		for (const HorseRig::Fall& f : h.falls) { landed |= f.foot < 2 && f.force > 0.9f; }
		CHECKM(tuck > 30.f && reach < tuck - 15.f && landed, "%s: folds its fore feet %.0f cm up, comes down with them at %.0f", id, static_cast<double>(tuck), static_cast<double>(reach));
	}
	// Everything at once: starts, turns, stops, jumps, slopes and rearing.
	{
		HorseRig h; h.Reset(who); HorseInput in; in.ridden = true; float stretch = 0.f, off = 0.f, jerk = 0.f; Vec3 last[kHorseBones]; bool first = true; int falls = 0; const char* where = ""; float when = 0.f;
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
		CHECKM(stretch < 0.05f && off < 0.002f, "%s: a wild ride keeps it whole (%.3f, %.4f)", id, static_cast<double>(stretch), static_cast<double>(off));
		CHECKM(jerk < 24.f, "%s: and without jumps in the body (%s %.1f cm in a frame at %.2f)", id, where, static_cast<double>(jerk), static_cast<double>(when));
		CHECKM(falls > 200, "%s: %d beats", id, falls);
	}
}
/** Ren stays with the saddle: her fists over the withers or in the ruff, her boots in the irons, the reins in her hands. */
static void Sat(Mount who)
{
	const HorseShape& S = GetShape(who);
	const float paces[] = {0.f, 170.f, 400.f, 750.f, 1300.f, 1950.f}, dt = 1.f / 60.f;
	float hand = 0.f, foot = 0.f, low = 1e9f, high = -1e9f, slack = 0.f, tight = 1e9f;
	for (const float pace : paces)
	{
		HorseRig h; h.Reset(who);
		HorseInput in; in.pace = pace; in.ridden = true;
		Animator a; a.Reset(Look::Ren);
		PoseInput p; p.gait = Gait::Ride; p.main = Gear::None; p.armed = false; p.horse = &h; p.vel = {pace, 0.f, 0.f};
		for (int i = 0; i < 480; ++i)
		{
			in.pos.x += pace * dt; h.Tick(dt, in); p.pos = in.pos; p.gaitT += dt; a.Tick(dt, p);
			if (i < 120) { continue; }
			for (int k = 0; k < 2; ++k)
			{
				const float side = k ? 1.f : -1.f;
				hand = std::max(hand, Dist(a.World(k ? Joint::HandR : Joint::HandL).pos, h.On(HB::Neck1, S.horn + Vec3(S.hold.x, S.hold.y * side, S.hold.z))));
				foot = std::max(foot, Dist(a.World(k ? Joint::FootR : Joint::FootL).pos, h.On(HB::Loin, {S.stirrup.x, S.stirrup.y * side, S.stirrup.z})));
				Ribbon r; Cast::Rein(h, k, &a, false, r);
				float run = 0.f; for (size_t j = 1; j < r.p.size(); ++j) { run += Dist(r.p[j - 1], r.p[j]); }
				const float straight = Dist(r.p.front(), r.p.back());
				slack = std::max(slack, run / std::max(straight, 1.f)); tight = std::min(tight, straight);
				// It ends where the modelled hand closes: 9 cm down in the palm and 4.5 cm to the side of the little finger.
				const Vec3 fist = a.Rein(k == 0);
				CHECK(Dist(r.p.back(), fist) < 0.5f && Dist(fist, a.World(k ? Joint::HandR : Joint::HandL).pos) < 10.5f);
			}
			const float sit = a.World(Joint::Pelvis).pos.z - h.On(HB::Loin, S.seat).z; low = std::min(low, sit); high = std::max(high, sit);
		}
	}
	std::printf("  %-8s rider    fists %.1f cm off the hold, boots %.1f cm off the irons, hips %.1f to %.1f cm over the seat, reins from %.0f cm, %.2f of the straight way\n", GetMount(who).id, static_cast<double>(hand), static_cast<double>(foot), static_cast<double>(low), static_cast<double>(high), static_cast<double>(tight), static_cast<double>(slack));
	CHECKM(hand < 8.f, "%s: her hands leave the hold by %.1f cm", GetMount(who).id, static_cast<double>(hand));
	CHECKM(foot < 14.f, "%s: her boots leave the irons by %.1f cm", GetMount(who).id, static_cast<double>(foot));
	CHECKM(low > 0.f && high < 34.f, "%s: her hips run from %.1f to %.1f cm over the seat", GetMount(who).id, static_cast<double>(low), static_cast<double>(high));
	CHECKM(slack < 1.45f, "%s: a rein sags to %.2f of the straight way", GetMount(who).id, static_cast<double>(slack));
}

int main()
{
	for (int i = 0; i < kMounts; ++i) { Test(static_cast<Mount>(i)); }
	for (int i = 0; i < kMounts; ++i) { Sat(static_cast<Mount>(i)); }
	return Done("horse");
}
