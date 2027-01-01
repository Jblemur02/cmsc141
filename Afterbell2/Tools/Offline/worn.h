// Ren in what he wears, without the engine: his body, every piece, and the poses in which cloth and plates have to hold.
#pragma once
#include "ab/Armor.h"
#include "ab/Arsenal.h"
#include "ab/Horse.h"
#include "check.h"
#include <deque>
#include <string>
#include <vector>

namespace worn
{
using namespace ab;
using Bones = std::array<Frame3, kBones>;
struct Pose { std::string name; Animator a; Bones at; Gear main = Gear::None, off = Gear::None; PoseInput in; };

inline SkinBody Ren()
{
	SkinBody b; const std::string d = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Import/People/Ren.abm");
	if (!ReadBody(reinterpret_cast<const uint8_t*>(d.data()), d.size(), b)) { std::printf("Ren cannot be read\n"); }
	return b;
}
inline Bones Bind(const SkinBody& b) { Bones p; for (size_t i = 0; i < p.size(); ++i) { p[i] = b.bind[i < b.bind.size() ? i : 0]; } HalfBones(p); return p; }
inline Bones At(const Animator& a) { Bones p; for (int j = 0; j < kMainBones; ++j) { p[static_cast<size_t>(j)] = a.joints[static_cast<size_t>(j)]; } HalfBones(p); return p; }
/** Where points lie in a pose, the way the engine works it out. */
inline std::vector<Vec3> Bend(const std::vector<Vec3>& pos, const std::vector<Pull>& pull, const Bones& bind, const Bones& now)
{
	std::vector<Vec3> out(pos.size());
	for (size_t i = 0; i < pos.size(); ++i) { for (size_t k = 0; k < 4; ++k) { if (const uint8_t w = pull[i].much[k]) { const size_t b = pull[i].which[k]; out[i] += now[b].Apply(bind[b].Inv(pos[i])) * (static_cast<float>(w) / 255.f); } } }
	return out;
}
inline std::vector<Vec3> Turn(const std::vector<Vec3>& nrm, const std::vector<Pull>& pull, const Bones& bind, const Bones& now)
{
	std::vector<Vec3> out(nrm.size());
	for (size_t i = 0; i < nrm.size(); ++i) { for (size_t k = 0; k < 4; ++k) { if (const uint8_t w = pull[i].much[k]) { const size_t b = pull[i].which[k]; out[i] += now[b].m.Apply(bind[b].m.Inv(nrm[i])) * (static_cast<float>(w) / 255.f); } } out[i] = Norm(out[i]); }
	return out;
}

/** Everything he does, each pose as it stands after it has been reached. */
inline std::vector<Pose> Poses()
{
	static std::deque<Move> moves; std::vector<Pose> out;
	const auto add = [&out](const std::string& name, PoseInput in, float settle = 1.f)
	{
		Pose p; p.name = name; p.main = in.main; p.off = in.off; p.a.Reset(Look::Ren); const float t = in.t, g = in.gaitT;
		for (float s = 0.f; s < settle; s += 1.f / 60.f) { in.t = std::max(0.f, t - settle + s); in.gaitT = std::max(0.f, g - settle + s); p.a.Tick(1.f / 60.f, in); }
		in.t = t; in.gaitT = g; p.a.Tick(1.f / 60.f, in); p.in = in; p.at = At(p.a); out.push_back(std::move(p));
	};
	const WeaponDef& w = GetWeapon(Weapon::Refrain);
	PoseInput in; in.main = Gear::Refrain; in.hands = w.hands;
	add("idle", in); { PoseInput e = in; e.main = Gear::None; e.armed = false; add("empty", e); }
	in.vel = {170.f, 0.f, 0.f}; add("walk", in);
	for (int i = 0; i < 4; ++i) { in.vel = {620.f, 0.f, 0.f}; add("run" + std::to_string(i), in, 1.f + 0.11f * static_cast<float>(i)); }
	in.vel = {930.f, 0.f, 0.f}; add("sprint", in, 1.06f); in.vel = {};
	{ PoseInput c = in; c.low = true; add("crouch", c); c.vel = {160.f, 0.f, 0.f}; add("sneak", c); }
	{ PoseInput c = in; c.act = Act::Roll; c.hold = Tune().rollTime + Tune().rollRest; for (int i = 1; i < 10; i += 2) { c.t = 0.07f * static_cast<float>(i); add("roll" + std::to_string(i), c); } }
	{ PoseInput c = in; c.act = Act::Dodge; c.t = 0.12f; c.hold = 0.4f; c.vel = {0.f, 500.f, 0.f}; add("dodge", c); }
	const auto gait = [&](const char* name, Gait g, float t, const Vec3& vel, bool ground) { PoseInput c = in; c.gait = g; c.gaitT = t; c.gaitHold = 0.7f; c.vel = vel; c.grounded = ground; c.wall = g == Gait::WallRun ? Vec3(0.f, 1.f, 0.f) : Vec3(-1.f, 0.f, 0.f); add(name, c); };
	gait("climb", Gait::Climb, 0.4f, {0.f, 0.f, 120.f}, false); gait("climb2", Gait::Climb, 0.75f, {0.f, 0.f, 120.f}, false); gait("swim", Gait::Swim, 0.4f, {260.f, 0.f, 0.f}, false); gait("swim2", Gait::Swim, 0.9f, {260.f, 0.f, 0.f}, false);
	gait("slide", Gait::Slide, 0.3f, {600.f, 0.f, 0.f}, true); gait("vault", Gait::Vault, 0.3f, {600.f, 0.f, 0.f}, false); gait("mantle", Gait::Mantle, 0.3f, {0.f, 0.f, 200.f}, false); gait("air", Gait::Air, 0.3f, {500.f, 0.f, 300.f}, false); gait("fall", Gait::Air, 0.9f, {300.f, 0.f, -900.f}, false); gait("wallrun", Gait::WallRun, 0.3f, {700.f, 0.f, 0.f}, false);
	for (const float pace : {0.f, 1000.f})
	{
		HorseRig h; h.Reset(Mount::Sable); HorseInput hi; hi.pace = pace; hi.ridden = true; Pose p; p.name = pace > 0.f ? "gallop" : "ride"; p.a.Reset(Look::Ren); PoseInput r; r.gait = Gait::Ride; r.armed = false; r.horse = &h;
		for (int i = 0; i < 180; ++i) { h.Tick(1.f / 120.f, hi); r.vel = {pace, 0.f, 0.f}; r.gaitT += 1.f / 120.f; p.a.Tick(1.f / 120.f, r); }
		r.horse = nullptr; p.in = r; p.at = At(p.a); out.push_back(std::move(p));
	}
	{ PoseInput c = in; c.act = Act::Guard; c.t = 0.1f; add("parry", c); c.t = 0.6f; add("guard", c); }
	{
		const Clip ways[3] = {Clip::Thrust, Clip::HeavyDown, Clip::SlashR};
		for (int i = 0; i < 6; ++i)
		{
			moves.push_back(w.light[0]); Move& m = moves.back(); m.clip = ways[i / 2]; m.strikes = {m.strikes[0]}; Strike& cut = m.strikes[0]; cut.t0 = 0.15f; cut.t1 = 0.22f; cut.shape = i < 2 ? Shape::Thrust : Shape::Arc; m.chainAt = m.cancelAt = 0.40f; m.total = 0.58f;
			PoseInput c = in; c.act = Act::Attack; c.move = &m; c.hold = m.total; c.t = i % 2 ? 0.20f : 0.13f; add("riposte" + std::to_string(i), c);
		}
	}
	// One weapon of every family of the first thirteen: drawn back, landing, and the last blow.
	for (int k = 0; k < 13; ++k)
	{
		const WeaponDef& d = GetWeapon(static_cast<Weapon>(k)); PoseInput c; c.main = static_cast<Gear>(k); c.off = OffHandOf(static_cast<Weapon>(k)); c.hands = d.hands; const std::string id = "arm" + std::to_string(k);
		add(id, c); c.act = Act::Attack; c.move = &d.light[0]; c.t = c.move->strikes[0].t0 * 0.7f; add(id + "a", c); c.t = (c.move->strikes[0].t0 + c.move->strikes[0].t1) * 0.5f; add(id + "b", c); c.move = &d.heavy; c.t = c.move->FirstHit(); add(id + "c", c); c.move = &d.finisher; c.t = c.move->FirstHit(); add(id + "d", c);
	}
	for (const Weapon k : {Weapon::HushBow, Weapon::GateMusket}) { PoseInput c; c.main = static_cast<Gear>(k); c.hands = 2; c.act = Act::Aim; c.t = 0.6f; c.aim.style = StyleOf(c.main); c.aim.up = c.aim.pull = 1.f; add(k == Weapon::HushBow ? "bow" : "musket", c); }
	for (const Act x : {Act::Stagger, Act::Heal, Act::Cast, Act::Dead}) { PoseInput c = in; c.act = x; c.t = 0.4f; c.hold = 0.8f; add("act" + std::to_string(static_cast<int>(x)), c); }
	return out;
}
}
