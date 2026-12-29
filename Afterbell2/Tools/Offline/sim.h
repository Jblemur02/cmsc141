// A flat arena, a minimal host and a bot, shared by the combat tests.
#pragma once
#include "ab/Duel.h"
#include <map>

struct FlatWorld : ab::IWorldProbe
{
	std::vector<std::pair<ab::Vec3, float>> walls; // vertical cylinders
	ab::RayHit Ray(const ab::Vec3& a, const ab::Vec3& b) const override
	{
		ab::RayHit h;
		if (b.z < 0.f && a.z >= 0.f) { h.hit = true; h.pos = ab::Mix(a, b, a.z / std::max(a.z - b.z, 0.001f)); return h; }
		for (const auto& w : walls)
		{
			ab::Vec3 c1, c2;
			if (ab::SegSeg(a, b, w.first, w.first + ab::Vec3(0, 0, 600), c1, c2) < w.second) { h.hit = true; h.pos = c1; h.normal = ab::Norm(ab::Flat(c1 - c2)); return h; }
		}
		return h;
	}
	bool Free(const ab::Vec3& p, float r, float) const override
	{
		for (const auto& w : walls) { if (ab::Dist2D(p, w.first) < w.second + r) { return false; } }
		return true;
	}
	float Ground(const ab::Vec3& from, float drop) const override { return from.z - drop <= 0.f ? 0.f : -1e9f; }
};

struct Bench
{
	ab::SkillGraph graph;
	ab::SkillBook book;
	FlatWorld world;
	ab::Duel d;
	ab::HeroInput in;
	float vz = 0.f;
	std::map<ab::Ev, int> seen;
	std::vector<ab::Event> log;

	void Move(float dt)
	{
		using namespace ab;
		const float s = d.MotionScale() * dt;
		Hero& h = d.hero;
		if (h.warping) { h.pos = Mix(h.warpFrom, h.warpTo, Clamp01(h.warpT / std::max(h.warpSpan, 0.01f))); }
		else { h.pos += (h.vel + Flat(h.push) + in.move * (Tune().runSpeed * h.control)) * s; }
		if (vz != 0.f || h.pos.z > 0.f)
		{
			vz -= Tune().gravity * s;
			h.pos.z += (vz + std::min(h.push.z, 0.f)) * s;
			in.fallSpeed = vz + h.push.z;
			if (h.pos.z <= 0.f) { h.pos.z = 0.f; vz = 0.f; }
		}
		in.airborne = h.pos.z > 0.5f;
		if (d.boss.Active())
		{
			const Vec3 o = Flat(h.pos - d.boss.centre);
			if (Len2D(o) > d.boss.radius) { const float z = h.pos.z; h.pos = d.boss.centre + Norm(o) * d.boss.radius; h.pos.z = z; }
		}
		for (Fighter& f : d.foes)
		{
			f.warped = false;
			if (f.act == Act::Dead) { continue; }
			f.pos += (f.vel + f.push) * s;
			if (f.pos.z < 0.f) { f.pos.z = 0.f; }
			if (f.push.z == 0.f || f.act != Act::Lifted) { f.pos.z = std::max(0.f, f.pos.z - 900.f * s); }
			const Vec3 o = Flat(f.pos - h.pos);
			const float gap = f.radius + h.radius - Len2D(o);
			if (gap > 0.f && !h.warping && f.act != Act::Lifted && h.pos.z < f.pos.z + f.height * 0.8f) { h.pos -= Norm(o) * gap; }
		}
	}
	void Tick(float dt = 1.f / 60.f)
	{
		d.Step(dt, in);
		for (const ab::Event& e : d.events) { ++seen[e.type]; log.push_back(e); }
		d.events.clear();
		in.light = in.heavy = in.guard = in.dodge = in.echo = in.awaken = in.swap = in.sheathe = in.heal = false;
		in.art = -1;
		Move(dt);
	}
	void Run(float seconds, float dt = 1.f / 60.f) { for (float t = 0.f; t < seconds; t += dt) { Tick(dt); } }
	void Jump() { if (!in.airborne) { vz = ab::Tune().jumpSpeed; d.hero.pos.z = 1.f; } }
};

/** Plays the way a careful person does: reads the cue, answers it, and hits back in the gap. */
struct Bot
{
	float skill = 1.f;      // chance to answer an attack correctly
	bool useSkills = true;
	bool useRules = true;   // knows what the guardian's own rule asks for, not only his blows
	ab::Rng rng{5};
	uint64_t decided = 0;
	bool answer = true;
	float guardLeft = 0.f, pressGap = 0.f;

	template <class Host> void Think(Host& b, float dt)
	{
		using namespace ab;
		Duel& d = b.d;
		Hero& h = d.hero;
		HeroInput& in = b.in;
		pressGap -= dt; guardLeft -= dt;
		in.guardHeld = guardLeft > 0.f;
		in.heavyHeld = false; in.lightHeld = false; in.echoHeld = false;
		in.move = {};

		// Pick what to fight: a breathing singer first, then open props, then the nearest foe that is not a copy.
		Vec3 goal;
		float goalR = 0.f;
		int goalId = -1;
		bool goalProp = false;
		float best = 1e9f;
		Fighter* boss = d.Find(d.boss.fighter);
		for (Fighter& f : d.foes)
		{
			if (!f.Alive() || f.kind == Foe::Copy) { continue; }
			float score = Dist2D(f.pos, h.pos);
			if (f.kind == Foe::Singer) { if (f.act == Act::Charge && f.hold > 0.f && !(boss && boss->Open())) { score = -1000.f; } else { continue; } }
			if (f.IsBoss()) { score = boss && boss->Open() ? -2000.f : score; }
			if (score < best) { best = score; goal = f.pos; goalR = f.radius; goalId = f.id; goalProp = false; }
		}
		if (boss && !boss->Open())
		{
			for (Prop& p : d.props)
			{
				if (!useRules && p.kind >= PropKind::Root) { continue; }
				const bool t = (p.kind == PropKind::Root && p.alive && p.open) || (p.kind == PropKind::SealStand && p.alive && p.open && p.order == d.delta.mode) || (p.kind == PropKind::WebAnchor && p.alive) || (p.kind == PropKind::ChainLink && p.alive && p.open) || (p.kind == PropKind::Vent && p.open && d.boss.heat > 35.f);
				if (t && Dist2D(p.pos, h.pos) - 3000.f < best) { best = Dist2D(p.pos, h.pos) - 3000.f; goal = p.pos; goalR = p.radius; goalId = -1; goalProp = true; }
			}
		}
		const Vec3 to = Flat(goal - h.pos);
		const float gap = Len2D(to) - goalR - h.radius;
		in.lock = goalId;
		in.aimYaw = DirYaw(to);

		// Threats.
		float soon = 9.f;
		bool dodge = false, jump = false;
		uint64_t key = 0;
		Vec3 from;
		for (Fighter& f : d.foes)
		{
			if (f.act != Act::Attack || !f.mv) { continue; }
			for (size_t i = 0; i < f.mv->strikes.size(); ++i)
			{
				const Strike& s = f.mv->strikes[i];
				if (s.damage <= 0.f) { continue; } // a moment, not a blow
				float left = s.t0 - f.t;
				if (s.shape == Shape::Shot) { if (Dist2D(f.pos, h.pos) > 700.f) { continue; } left += (Dist2D(f.pos, h.pos) - f.radius) / s.speed; }
				if (s.shape == Shape::Ring) { left += std::max(0.f, (Dist2D(f.pos, h.pos) - s.inner) / std::max(s.reach - s.inner, 1.f) * (s.t1 - s.t0) - 0.10f); }
				if (s.shape == Shape::Arc)
				{
					// Aim for the moment the blade arrives, not the moment it starts to move.
					const float rel = Wrap180(DirYaw(h.pos - f.pos) - f.yaw), ext = 14.f;
					const float turn = s.a1 - s.a0;
					left += Clamp01((rel - s.a0 - (turn > 0.f ? -ext : -ext * -1.f)) / turn) * (s.t1 - s.t0);
				}
				const bool charging = f.mv->clip == Clip::Charge && f.mv->total > 2.f;
				if (charging && f.t >= s.t0 && f.t < s.t1) { left = (Dist2D(f.pos, h.pos) - f.radius - s.reach) / 1250.f; }
				const float reach = s.shape == Shape::Disc ? std::fabs(s.a0) + s.reach : s.reach;
				if (left < -0.05f || left > soon || (!charging && Dist2D(f.pos, h.pos) - f.radius > reach + 420.f)) { continue; }
				soon = left; from = f.pos; key = (static_cast<uint64_t>(f.serial) << 8) + i;
				dodge = (s.flags & SF_Unblockable) != 0;
				jump = (s.flags & SF_Low) != 0;
			}
		}
		for (const Shot& s : d.shots)
		{
			if (s.hero) { continue; }
			const float left = (Dist(s.pos, h.pos + Vec3(0, 0, 90)) - 60.f) / std::max(Len(s.vel), 1.f);
			if (Dot(s.vel, h.pos - s.pos) > 0.f && left < soon) { soon = left; from = s.pos; dodge = jump = false; key = static_cast<uint64_t>(s.id) << 32; }
		}
		if (soon < (jump ? 0.24f : 0.10f))
		{
			if (key != decided) { decided = key; answer = rng.P(skill); if (answer) { if (jump) { b.Jump(); } else if (dodge) { in.dodge = true; const Vec3 away = Norm(Flat(h.pos - from)); in.move = Norm(Vec3(-away.y, away.x, 0.f) + away * 0.4f); } } }
			if (answer && !dodge && !jump && soon < 0.075f && guardLeft <= 0.f) { guardLeft = 0.20f; in.guardHeld = true; }
			return;
		}
		if (guardLeft > 0.f) { return; }
		if (h.hp < 38.f && h.heals > 0 && soon > 1.0f) { in.heal = true; return; }
		if (h.act == Act::Free && Thorns(d, in)) { return; }
		if (useRules && boss && !boss->Open() && h.act != Act::Heal && h.act != Act::Awaken && FarRule(b, *boss, soon)) { return; }
		if (useSkills && h.charges >= 3 && h.awake <= 0.f && gap < 500.f && soon > 0.5f) { in.awaken = true; return; }
		if (h.act == Act::Heal || h.act == Act::Awaken) { return; }

		const float reach = std::min(d.HeroMoveReach(), 500.f) + 20.f;
		if (gap > reach * 0.75f || goalProp) { in.move = Norm(to); in.sprinting = gap > 700.f; }
		else { in.sprinting = false; }
		const Fighter* g = d.Find(goalId);
		const bool wall = g && g->boss == Boss::SnowMarshal && !g->Open();
		if (wall && gap < 500.f)
		{
			// Circle to the flank rather than hitting the shield.
			const float side = std::fabs(Wrap180(DirYaw(h.pos - g->pos) - g->yaw));
			if (side < 80.f && h.charges > 0 && soon > 0.7f && pressGap <= 0.f) { in.echo = true; pressGap = 0.8f; return; }
			if (side < 80.f && soon > 0.6f) { const Vec3 n = Norm(to); in.move = Norm(Vec3(-n.y, n.x, 0.f)); return; }
		}
		if (gap < reach && pressGap <= 0.f && soon > 0.42f)
		{
			const bool open = g && g->Open();
			if (h.combo >= 2 && soon > 1.1f) { in.heavy = true; pressGap = 0.10f; }
			else if (open && h.combo == 0 && h.act == Act::Free && soon > 1.6f) { in.heavy = true; pressGap = 0.10f; }
			else { in.light = true; pressGap = 0.06f; }
		}
	}

	/** Walks out of a windfall. */
	bool Thorns(const ab::Duel& d, ab::HeroInput& in) const
	{
		using namespace ab;
		for (const Prop& p : d.props)
		{
			if (p.kind != PropKind::Briar || p.life < 0.4f || Dist2D(p.pos, d.hero.pos) > p.radius + 30.f) { continue; }
			in.move = Norm(Flat(d.hero.pos - p.pos), {1.f, 0.f, 0.f});
			return true;
		}
		return false;
	}
	/** What the guardians of the far shore ask for. True when it has decided where to go. */
	template <class Host> bool FarRule(Host& b, ab::Fighter& boss, float soon)
	{
		using namespace ab;
		Duel& d = b.d;
		Hero& h = d.hero;
		HeroInput& in = b.in;
		const auto To = [&](const Vec3& at) { const Vec3 way = Flat(at - h.pos); in.move = Len2D(way) > 20.f ? Norm(way) : Vec3(); in.sprinting = Len2D(way) > 500.f; };
		if (d.boss.id == Boss::Lensmaker && boss.mv && std::string(boss.mv->id) == "lens_noon")
		{
			for (const Prop& p : d.props) { if (p.kind == PropKind::Reflector) { const Vec3 n = Norm(Flat(p.pos - d.boss.centre)); To(p.pos + n * 190.f); } }
			return true;
		}
		if (d.boss.id == Boss::Archivist)
		{
			float best = 1e9f;
			for (const Prop& p : d.props) { if (p.kind == PropKind::Page && p.alive && Dist2D(p.pos, h.pos) < best) { best = Dist2D(p.pos, h.pos); To(p.pos); } }
			return best < 1e8f;
		}
		if (d.boss.id == Boss::ReefKnight && d.delta.mode == 2)
		{
			// Round to the foot with the chain. He turns slowly on it.
			for (const Prop& p : d.props)
			{
				if (p.kind != PropKind::AnchorFoot || !p.open) { continue; }
				const float side = Wrap180(DirYaw(h.pos - boss.pos) - DirYaw(p.pos - boss.pos));
				if (std::fabs(side) < 60.f && Dist2D(p.pos, h.pos) < p.radius + 150.f) { return false; }
				const float next = DirYaw(h.pos - boss.pos) - Clamp(side, -50.f, 50.f);
				To(boss.pos + YawDir(next) * (boss.radius + h.radius + 90.f));
				return true;
			}
		}
		if (d.boss.id == Boss::KeeperOfFares && d.delta.mode == 2)
		{
			// Round to the hand that shut on nothing, then strike.
			const Vec3 off = Flat(h.pos - boss.pos);
			const float side = Wrap180(DirYaw(off) - boss.yaw), want = d.delta.hand ? -90.f : 90.f;
			if (side * want > 0.f && std::fabs(side) > 40.f && std::fabs(side) < 165.f) { return false; }
			const float next = DirYaw(off) + Clamp(Wrap180(want - side), -40.f, 40.f);
			To(boss.pos + YawDir(next) * (boss.radius + h.radius + 110.f));
			if (soon < 0.5f) { in.sprinting = false; }
			return true;
		}
		return false;
	}
};
