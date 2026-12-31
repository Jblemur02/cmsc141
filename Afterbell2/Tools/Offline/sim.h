// A flat arena, a minimal host and a bot, shared by the combat tests.
#pragma once
#include "ab/Duel.h"
#include <map>

struct FlatWorld : ab::IWorldProbe
{
	std::vector<std::pair<ab::Vec3, float>> walls; // vertical cylinders
	std::vector<std::pair<ab::Vec3, ab::Vec3>> boxes; // lowest and highest corner: screens, parapets
	ab::RayHit Ray(const ab::Vec3& a, const ab::Vec3& b) const override
	{
		ab::RayHit h;
		if (b.z < 0.f && a.z >= 0.f) { h.hit = true; h.pos = ab::Mix(a, b, a.z / std::max(a.z - b.z, 0.001f)); return h; }
		for (const auto& x : boxes)
		{
			const float o[3] = {a.x, a.y, a.z}, to[3] = {b.x - a.x, b.y - a.y, b.z - a.z}, lo[3] = {x.first.x, x.first.y, x.first.z}, hi[3] = {x.second.x, x.second.y, x.second.z};
			float in = 0.f, out = 1.f;
			int face = -1;
			for (int i = 0; i < 3; ++i)
			{
				if (std::fabs(to[i]) < 1e-6f) { if (o[i] < lo[i] || o[i] > hi[i]) { out = -1.f; } continue; }
				float t0 = (lo[i] - o[i]) / to[i], t1 = (hi[i] - o[i]) / to[i];
				if (t0 > t1) { std::swap(t0, t1); }
				if (t0 > in) { in = t0; face = i; }
				out = std::min(out, t1);
			}
			const float far = ab::Dist(a, b);
			if (face < 0 || in > out || (h.hit && h.dist < in * far)) { continue; }
			h.hit = true; h.pos = ab::Mix(a, b, in); h.dist = in * far;
			h.normal = {face == 0 ? (to[0] > 0 ? -1.f : 1.f) : 0.f, face == 1 ? (to[1] > 0 ? -1.f : 1.f) : 0.f, face == 2 ? (to[2] > 0 ? -1.f : 1.f) : 0.f};
		}
		if (h.hit) { return h; }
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
	bool reins = true;               // the horse goes where `in.move` says. Without them a test sets `in.pace` itself
	std::map<ab::Ev, int> seen;
	std::vector<ab::Event> log;

	void Move(float dt)
	{
		using namespace ab;
		const float s = d.MotionScale() * dt;
		Hero& h = d.hero;
		if (h.warping) { h.pos = Mix(h.warpFrom, h.warpTo, Clamp01(h.warpT / std::max(h.warpSpan, 0.01f))); }
		// A bench is small enough to run in. Only an arena at work makes her sprint or ride.
		else { h.pos += (h.vel + Flat(h.push) + in.move * ((in.mounted ? 1500.f : in.sprinting && d.reed.stage > 0 ? 900.f : Tune().runSpeed) * h.control)) * s; }
		if (reins) { in.pace = in.mounted ? 1500.f * Len2D(in.move) : 0.f; }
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
			f.pos += (f.vel + f.push) * (s * d.Lag(f));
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
		in.light = in.heavy = in.guard = in.dodge = in.roll = in.echo = in.awaken = in.swap = in.sheathe = in.heal = in.ranged = in.reload = in.shoulder = in.cast = false;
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
	bool useMechanic = true; // knows what the guardian's own rule asks for, instead of only trading blows
	bool rides = true;       // has a horse where one is allowed
	bool legs = false;       // jumps with real legs, which cannot leave the ground in the middle of a cut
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
			if (!f.Alive() || f.kind == Foe::Copy || (f.hidden && !f.aware && f.IsBoss())) { continue; }
			float score = Dist2D(f.pos, h.pos);
			if (f.kind == Foe::Singer) { if (f.act == Act::Charge && f.hold > 0.f && !(boss && boss->Open())) { score = -1000.f; } else { continue; } }
			if (f.IsBoss()) { score = boss && boss->Open() ? -2000.f : score; }
			if (score < best) { best = score; goal = f.pos; goalR = f.radius; goalId = f.id; goalProp = false; }
		}
		if (boss && !boss->Open())
		{
			for (Prop& p : d.props)
			{
				if (!useMechanic && p.kind >= PropKind::Root) { continue; }
				const bool t = (p.kind == PropKind::Root && p.alive && p.open) || (p.kind == PropKind::SealStand && p.alive && p.open && p.order == d.delta.mode) || (p.kind == PropKind::WebAnchor && p.alive) || (p.kind == PropKind::ChainLink && p.alive && p.open) || (p.kind == PropKind::Vent && p.open && d.boss.heat > 35.f);
				if (t && Dist2D(p.pos, h.pos) - 3000.f < best) { best = Dist2D(p.pos, h.pos) - 3000.f; goal = p.pos; goalR = p.radius; goalId = -1; goalProp = true; }
			}
		}
		if (d.reed.stage == 2 && d.boss.id == Boss::BasketMaker)
		{
			// Whoever watches the ground finds the one that leaves a wake. Whoever does not takes the nearest.
			best = 1e9f;
			for (const Prop& p : d.props)
			{
				if (p.kind != PropKind::Basket || !p.alive || (useMechanic && !p.open)) { continue; }
				if (Dist2D(p.pos, h.pos) < best) { best = Dist2D(p.pos, h.pos); goal = p.pos; goalR = p.radius; goalId = -1; goalProp = true; }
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
				if (!useMechanic && f.boss == Boss::SandAuditor && s.shape == Shape::Shot) { dodge = jump = false; } // one answer for every signal
			}
		}
		for (const Shot& s : d.shots)
		{
			if (s.hero) { continue; }
			const float left = (Dist(s.pos, h.pos + Vec3(0, 0, 90)) - 60.f) / std::max(Len(s.vel), 1.f);
			if (Dot(s.vel, h.pos - s.pos) > 0.f && left < soon)
			{
				soon = left; from = s.pos; key = static_cast<uint64_t>(s.id) << 32;
				jump = useMechanic && (s.flags & SF_Low) != 0; dodge = useMechanic && !jump && (s.flags & SF_Unblockable) != 0;
			}
		}
		Omens(b, soon, dodge, jump, key, from);
		if (soon < (jump ? 0.24f : 0.10f))
		{
			if (key != decided) { decided = key; answer = rng.P(skill); if (answer) { if (jump) { b.Jump(); } else if (dodge) { in.dodge = true; const Vec3 away = Norm(Flat(h.pos - from)); in.move = Norm(Vec3(-away.y, away.x, 0.f) + away * 0.4f); } } }
			if (answer && !dodge && !jump && soon < 0.075f && guardLeft <= 0.f) { guardLeft = 0.20f; in.guardHeld = true; }
			return;
		}
		if (guardLeft > 0.f) { return; }
		if (boss && !boss->Open() && Stand(b, *boss)) { return; }
		if (h.hp < 38.f && h.heals > 0 && soon > 1.0f) { in.heal = true; return; }
		if (h.act == Act::Free && Thorns(d, in)) { return; }
		if (useMechanic && boss && !boss->Open() && h.act != Act::Heal && h.act != Act::Awaken && FarRule(b, *boss, soon)) { return; }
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
		if (gap < reach && pressGap <= 0.f && soon > (legs && jump ? 0.95f : 0.42f))
		{
			const bool open = g && g->Open();
			if (h.combo >= 2 && soon > 1.1f) { in.heavy = true; pressGap = 0.10f; }
			else if (open && h.combo == 0 && h.act == Act::Free && soon > 1.6f) { in.heavy = true; pressGap = 0.10f; }
			else { in.light = true; pressGap = 0.06f; }
			if (goalProp) { in.move = Norm(to) * 0.35f; }
		}
	}

	/** What the ground itself is about to do, in the arenas of DuelReed.cpp. */
	template <class Host> void Omens(Host& b, float& soon, bool& dodge, bool& jump, uint64_t& key, ab::Vec3& from)
	{
		using namespace ab;
		Duel& d = b.d;
		const Hero& h = d.hero;
		const ReedFight& e = d.reed;
		if (!d.boss.Active()) { return; }
		if (useMechanic || d.boss.id != Boss::SandAuditor)
		{
			for (const Prop& p : d.props)
			{
				if (p.kind != PropKind::Omen || Dist2D(p.pos, h.pos) > p.radius + h.radius || p.t > soon) { continue; }
				soon = p.t; dodge = true; jump = false; key = (1ull << 48) + static_cast<uint64_t>(p.id); from = p.pos;
			}
		}
		if (d.boss.id == Boss::LockWarden && e.stage == 3 && !e.wet && !e.locks.empty())
		{
			const float ahead = Dot(Flat(h.pos - e.locks[0].mid), YawDir(e.locks[0].yaw));
			const float left = std::max(0.f, 0.75f - e.t) + (ahead - e.surge) / 800.f - 0.10f;
			if (ahead > e.surge && left < soon) { soon = left; jump = true; dodge = false; key = (2ull << 48) + static_cast<uint64_t>(e.rounds); from = e.locks[0].mid; }
		}
		if (d.boss.id == Boss::PillarBearer && e.stage >= 2 && e.span - e.t < soon)
		{
			for (const Prop& p : d.props)
			{
				const Vec3 to = Flat(h.pos - p.pos);
				if (p.kind != PropKind::Crack || !p.open || Len2D(to) > p.radius || std::fabs(Wrap180(DirYaw(to) - p.yaw)) > 21.f) { continue; }
				soon = e.span - e.t; dodge = true; jump = false; key = (3ull << 48) + static_cast<uint64_t>(p.id); from = p.pos;
			}
		}
		if (d.boss.id == Boss::CopperHerdsman && e.stage == 2 && e.trampled <= 0.f)
		{
			for (const Prop& p : d.props)
			{
				if (p.kind != PropKind::Beast) { continue; }
				const float left = (Dist2D(p.pos, h.pos) - p.radius - h.radius) / 1050.f;
				if (left < soon && Dot(YawDir(p.yaw), Norm(Flat(h.pos - p.pos))) > 0.75f) { soon = std::max(left, 0.f); dodge = true; jump = false; key = (4ull << 48) + static_cast<uint64_t>(e.span * 1000.f) + static_cast<uint64_t>(d.boss.since) * 64u; from = p.pos; }
			}
		}
	}

	/** Where to be while an arena is at work. True when that decides the whole frame. */
	template <class Host> bool Stand(Host& b, const ab::Fighter& boss)
	{
		using namespace ab;
		Duel& d = b.d;
		const Hero& h = d.hero;
		HeroInput& in = b.in;
		const ReedFight& e = d.reed;
		const auto Go = [&](const Vec3& at, bool fast) { const Vec3 way = Flat(at - h.pos); in.sprinting = fast; in.move = Len2D(way) > 25.f ? Norm(way) : Vec3(); return true; };
		// Off any mark on the ground first.
		if (useMechanic || boss.boss != Boss::SandAuditor)
		{
			for (const Prop& p : d.props)
			{
				if (p.kind != PropKind::Omen || Dist2D(p.pos, h.pos) > p.radius + 60.f) { continue; }
				Vec3 away = Norm(Flat(h.pos - p.pos), Norm(Flat(h.pos - boss.pos)));
				if (Dist2D(h.pos + away * 200.f, d.boss.centre) > d.boss.radius) { away = Vec3(-away.y, away.x, 0.f); }
				return Go(h.pos + away * 300.f, true);
			}
		}
		if (boss.boss == Boss::LockWarden && e.stage == 2)
		{
			for (const ReedFight::Lock& k : e.locks)
			{
				const Vec3 n = YawDir(k.yaw), door = k.mid + YawRight(k.yaw) * k.side;
				const float ahead = Dot(Flat(h.pos - k.mid), n), aside = std::fabs(Dot(Flat(h.pos - door), YawRight(k.yaw)));
				if (ahead < 0.f) { continue; }
				if (!useMechanic || Dist2D(h.pos, door) / 860.f > k.left - 0.12f) { return ahead < 260.f ? Go(h.pos + n * 200.f, false) : true; }
				return aside > k.gap * 0.5f && ahead < 130.f ? Go(door + n * 90.f, true) : Go(aside > k.gap * 0.5f ? door + n * 70.f : door - n * 160.f, true);
			}
		}
		if (boss.boss == Boss::PillarBearer && useMechanic && e.stage >= 2)
		{
			const Prop* c = nullptr;
			for (const Prop& p : d.props) { if (p.kind == PropKind::Crack && p.open && (!c || p.order < c->order)) { c = &p; } }
			if (c)
			{
				const Vec3 at = Flat(h.pos - c->pos);
				const float k = std::floor(Wrap180(DirYaw(at) - c->yaw) / 60.f) * 60.f + 30.f, r = Clamp(Len2D(at), 330.f, 640.f);
				const Vec3 spot = c->pos + YawDir(c->yaw + k) * r;
				if (Dist2D(spot, h.pos) > 30.f) { return Go(spot, true); }
				return Dist2D(h.pos, boss.pos) - boss.radius - h.radius > d.HeroMoveReach();
			}
		}
		if (boss.boss == Boss::CopperHerdsman)
		{
			if (e.stage == 1 && rides && useMechanic) { in.mounted = true; }
			if (e.stage == 2)
			{
				const Prop* near_ = nullptr;
				for (const Prop& p : d.props) { if (p.kind == PropKind::Beast && Dot(YawDir(p.yaw), Norm(Flat(h.pos - p.pos))) > 0.3f && (!near_ || Dist2D(p.pos, h.pos) < Dist2D(near_->pos, h.pos))) { near_ = &p; } }
				const Vec3 home = Norm(Flat(boss.pos - h.pos));
				if (near_ && Dist2D(near_->pos, h.pos) < (useMechanic ? 900.f : 700.f))
				{
					const Vec3 right = YawRight(near_->yaw);
					const float side = Dot(right, Flat(h.pos - near_->pos)) + 40.f * Dot(right, home);
					return Go(h.pos + (right * (side >= 0.f ? 1.f : -1.f) + home * (useMechanic ? 0.45f : -0.45f)) * 300.f, true);
				}
				if (!useMechanic) { return true; }
				if (Dist2D(boss.pos, h.pos) > 520.f) { return Go(boss.pos, true); }
				in.mounted = false;
			}
			else if (e.stage != 1) { in.mounted = false; }
		}
		if (boss.boss == Boss::CaveListener)
		{
			const Prop* near_ = nullptr;
			for (const Prop& p : d.props) { if (p.kind == PropKind::Rubble && p.life > 0.6f && (!near_ || Dist2D(p.pos, h.pos) < Dist2D(near_->pos, h.pos))) { near_ = &p; } }
			if (near_ && useMechanic)
			{
				const bool close = Dist2D(h.pos, boss.pos) - boss.radius - h.radius < std::min(d.HeroMoveReach(), 400.f);
				if (d.reed.masked && near_->open && close) { return false; }
				const Vec3 off = Norm(Flat(boss.pos - near_->pos));
				return Go(near_->pos + off * (near_->open ? 120.f : 270.f), true);
			}
			if (near_ && Dist2D(near_->pos, h.pos) < 700.f) { return Go(h.pos + Norm(Flat(h.pos - near_->pos)) * 300.f, true); }
		}
		return false;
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
