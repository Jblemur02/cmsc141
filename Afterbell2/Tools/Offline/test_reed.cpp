// The first six guardians of the far shore and what they leave behind.
// Every mechanic is played twice, once used and once ignored, and every awakening is swung twice, awake and not. What is measured is what changed.
#include "rig.h"
#include "skin.h"
#include "ab/Cast.h"
#include "ab/Fx.h"
#include <array>
#include <cstring>
#include <functional>
#include <set>
using namespace ab;

static std::string gJson;
static const float kWide[] = {2400.f, 3200.f};   // the smallest and the largest circle anybody may build for them
static const Boss kReed[] = {Boss::LockWarden, Boss::BasketMaker, Boss::SandAuditor, Boss::CopperHerdsman, Boss::PillarBearer, Boss::CaveListener};
static double D(float v) { return static_cast<double>(v); }

struct Scene : Bench
{
	explicit Scene(uint32_t seed = 3)
	{
		std::string err;
		graph.Load(gJson, err); book.Bind(&graph);
		d.Reset(seed); d.Bind(&book, &world); d.Rest();
		in.lock = -1;
	}
	Fighter& F() { return *d.Find(d.boss.fighter); }
	void Begin(Boss who, float radius, bool late = false)
	{
		d.hero.pos = {-300.f, 0.f, 0.f};
		d.StartBoss(who, {700.f, 0.f, 0.f}, 180.f, {}, radius, false);
		if (late) { F().hp = F().maxHp * 0.45f; }
	}
	void Clear() { log.clear(); seen.clear(); }
	bool Saw(Ev e, const char* tag) const { for (const Event& x : log) { if (x.type == e && std::strcmp(x.tag, tag) == 0) { return true; } } return false; }
	/** Lets the arena come to a stage. Nothing hurts her on the way. */
	bool Until(int stage, float most = 40.f)
	{
		d.invincible = true;
		for (float t = 0.f; t < most; t += 1.f / 60.f) { in.move = {}; Tick(); if (d.reed.stage == stage) { d.invincible = false; d.hero.hp = 100.f; Clear(); return true; } }
		return false;
	}
	/** One frame on foot towards a place, at a run and no faster. */
	void Toward(const Vec3& at) { const Vec3 way = Flat(at - d.hero.pos); in.sprinting = false; in.move = Len2D(way) > 14.f ? Norm(way) : Vec3(); in.aimYaw = DirYaw(way); Tick(); in.move = {}; }
	/** Steps up to it, turns to it and cuts once. */
	void Cut(const Vec3& at, float radius)
	{
		const Vec3 way = Norm(Flat(d.hero.pos - at), {1.f, 0.f, 0.f});
		d.hero.pos = at + way * (radius + d.hero.radius + 25.f); d.hero.pos.z = 0.f; d.hero.yaw = DirYaw(way * -1.f); in.aimYaw = d.hero.yaw; in.lock = -1;
		in.light = true;
		for (int i = 0; i < 18; ++i) { Tick(); }
	}
	int Put(Foe k, float x, float y = 0.f) { const int id = d.AddFoe(k, {x, y, 0.f}, DirYaw(Vec3(-x, -y, 0.f)), 1); d.Find(id)->aware = true; d.Find(id)->cool = 99.f; return id; }
	/** A post that does not fall before the test is over. */
	int Stout(Foe k, float x, float y = 0.f) { const int id = Put(k, x, y); Fighter* f = d.Find(id); f->hp = f->maxHp = 5000.f; f->guard = f->maxGuard = 9000.f; return id; }
	/** In both hands, with one of its two changes: only a mastered weapon carries one. */
	void Wield(Weapon w, int mod = 0, bool alt = false) { d.hero.slots[0] = d.hero.slots[1] = w; const int i = static_cast<int>(w); d.hero.modifier[i] = mod; d.hero.masteryDone[i] = mod > 0 || alt; d.hero.altFinisher[i] = alt; }
	void Wake() { d.hero.charges = 3; in.awaken = true; Run(0.6f); d.hero.awake = d.hero.awakeMax; }
	int Trial() const { int best = 0; for (const Event& x : log) { if (x.type == Ev::Trial) { best = std::max(best, x.b); } } return best; }
};

// ---- Every number a player has to live with

static void Fair()
{
	for (const Boss who : kReed)
	{
		const BossDef& b = GetBoss(who);
		std::set<Cue> cues; std::set<Clip> clips; int real = 0;
		for (const BossMove& m : b.moves)
		{
			if (m.move.strikes.empty() || m.weight <= 0.f) { continue; }
			++real; cues.insert(m.move.cue); clips.insert(m.move.clip);
			CHECKM(m.move.cue != Cue::None && m.move.FirstHit() >= 0.6f, "%s warns before %s (%.2f s)", b.name, m.move.id, D(m.move.FirstHit()));
		}
		CHECKM(real >= 5 && cues.size() >= 5, "%s has %d attacks with %zu warnings", b.name, real, cues.size());
		CHECKM(clips.size() >= 3 || who == Boss::SandAuditor, "%s does not repeat one swing", b.name);
		CHECKM(std::strlen(b.lesson) > 60 && std::strlen(b.lesson) < 165, "%s: the lesson fits its two lines (%zu)", b.name, std::strlen(b.lesson));
	}
	// Wherever she waits without answering, they find her. There is no corner to stand in.
	for (const Boss who : kReed)
	{
		for (const float radius : kWide)
		{
			int safe = 0; float worst = 0.f;
			for (int k = 0; k < 5; ++k)
			{
				Scene s(static_cast<uint32_t>(k + 1)); s.Begin(who, radius);
				const Vec3 at = k ? YawDir(90.f * static_cast<float>(k) + 20.f) * (radius * 0.96f) : Vec3();
				float longest = 0.f, since = 0.f;
				s.in.crouched = who == Boss::CaveListener && k % 2 == 1;    // not even by being quiet
				for (float t = 0.f; t < 75.f; t += 1.f / 60.f)
				{
					s.d.hero.pos = {at.x, at.y, s.d.hero.pos.z}; s.d.hero.hp = 100.f; s.d.hero.heals = 4;
					const int before = s.seen[Ev::HeroHit]; s.Tick();
					since = s.seen[Ev::HeroHit] > before ? 0.f : since + 1.f / 60.f; longest = std::max(longest, since);
				}
				safe += longest > 25.f; worst = std::max(worst, longest);
			}
			CHECKM(safe == 0, "%s leaves no quiet corner in a circle of %.0f m (%d of 5, %.0f s)", GetBoss(who).name, D(radius / 100.f), safe, D(worst));
			std::printf("%-16s finds whoever only waits within %.0f s\n", GetBoss(who).id, D(worst));
		}
	}
}

/** A player who does anything at all, in any order: nothing hangs, nothing leaves the circle, nothing stays behind. */
static void Rough()
{
	for (const Boss who : kReed)
	{
		for (int k = 0; k < 4; ++k)
		{
			const float radius = kWide[k % 2], dt = k < 2 ? 1.f / 60.f : (k == 2 ? 1.f / 30.f : 1.f / 120.f);
			Scene s(static_cast<uint32_t>(k + 11)); s.Begin(who, radius, k % 2 == 1);
			Rng g(static_cast<uint32_t>(k) * 77u + static_cast<uint32_t>(who));
			float held = 0.f, longest = 0.f, far_ = 0.f, turn = 0.f; int stage = 0, stages = 0; bool finite = true, whole = true;
			for (float t = 0.f; t < 100.f && s.d.boss.Active(); t += dt)
			{
				if ((turn -= dt) <= 0.f) { turn = g.R(0.2f, 1.1f); s.in.move = g.P(0.8f) ? YawDir(g.R(0.f, 360.f)) : Vec3(); s.in.sprinting = g.P(0.5f); s.in.mounted = who == Boss::CopperHerdsman && g.P(0.4f); s.in.aimYaw = g.R(0.f, 360.f); s.in.guardHeld = g.P(0.3f); }
				if (g.P(1.5f * dt)) { s.in.light = true; } if (g.P(0.6f * dt)) { s.in.heavy = true; } if (g.P(0.7f * dt)) { s.in.dodge = true; } if (g.P(0.5f * dt)) { s.Jump(); }
				s.d.hero.hp = std::max(s.d.hero.hp, 60.f);
				const Vec3 way = s.in.move; s.Tick(dt); s.in.move = way;
				if (!s.d.boss.Active()) { break; }
				const Fighter& f = s.F();
				if (s.d.reed.stage != stage) { stage = s.d.reed.stage; ++stages; held = 0.f; }
				held = stage > 0 ? held + dt : 0.f; longest = std::max(longest, held);
				far_ = std::max(far_, Len2D(f.pos));
				finite = finite && std::isfinite(f.pos.x + f.pos.y + f.pos.z + f.yaw + s.d.hero.pos.x + s.d.hero.push.x + s.d.hero.push.y);
				for (const Prop& p : s.d.props) { finite = finite && std::isfinite(p.pos.x + p.pos.y + p.pos.z + p.yaw); whole = whole && (p.kind != PropKind::Basket || Len2D(p.pos) < radius); }
			}
			CHECKM(finite && whole && far_ < radius + 60.f, "%s stays in the circle (%.0f of %.0f)", GetBoss(who).name, D(far_), D(radius));
			CHECKM(longest < 16.f && (stages >= 4 || who == Boss::SandAuditor), "%s never hangs (%d turns, longest %.1f s)", GetBoss(who).name, stages, D(longest));
			s.d.EndBoss(); s.Tick(dt); s.Tick(dt);
			int left = 0; for (const Prop& p : s.d.props) { left += p.kind >= PropKind::Basket && p.kind <= PropKind::Rubble; }
			CHECKM(left == 0 && s.d.reed.stage == 0 && s.d.reed.locks.empty() && s.d.reed.columns.empty(), "%s takes the arena away again (%d left)", GetBoss(who).name, left);
			// Straight into a rematch: it begins from the beginning.
			s.Begin(who, radius);
			CHECK(s.d.reed.stage == 0 && s.d.boss.phase == 0 && !s.F().hidden && s.d.reed.clean == 0 && s.d.reed.wait > 3.f);
		}
	}
	// The same seed and the same keys give the same fight.
	for (const Boss who : kReed)
	{
		float sum[2] = {};
		for (float& total : sum) { Scene s(5); s.Begin(who, 2400.f); Bot bot; bot.rng = Rng(9); for (int i = 0; i < 60 * 40 && s.d.boss.Active(); ++i) { bot.Think(s, 1.f / 60.f); s.Tick(); total += s.F().pos.x * 0.001f + s.F().hp + s.d.hero.hp; if (!s.d.boss.Active()) { break; } } }
		CHECK(sum[0] == sum[1]);
	}
}

// ---- The mechanics

static void Locks()
{
	for (int late = 0; late < 2; ++late)
	{
		int in_ = 0, kept = 0, shut = 0, wet = 0, dry = 0, crossed = 0, gates = 0, thrown = 0; const int n = 8;
		for (int i = 0; i < n; ++i)
		{
			const float radius = kWide[i % 2]; const uint32_t seed = static_cast<uint32_t>(i + 1);
			{ // Through the doors, one after another, at a run.
				Scene s(seed); s.Begin(Boss::LockWarden, radius, late > 0); if (!s.Until(2)) { continue; }
				gates += static_cast<int>(s.d.reed.locks.size());
				for (int k = 0; k < 600 && s.d.reed.stage == 2; ++k)
				{
					const ReedFight::Lock* next = nullptr;
					for (const ReedFight::Lock& l : s.d.reed.locks) { if (!next && Dot(Flat(s.d.hero.pos - l.mid), YawDir(l.yaw)) > -70.f) { next = &l; } }
					if (!next) { s.Tick(); continue; }
					const Vec3 way = YawDir(next->yaw), door = next->mid + YawRight(next->yaw) * next->side;
					const float aside = std::fabs(Dot(Flat(s.d.hero.pos - door), YawRight(next->yaw)));
					s.Toward(aside > next->gap * 0.6f ? door + way * 90.f : door - way * 160.f);
				}
				in_ += s.Saw(Ev::Expose, "You are inside the lock") && s.F().Open(); kept += s.seen[Ev::HeroHit] == 0;
			}
			for (int jump = 0; jump < 2; ++jump)
			{ // Left outside. The water comes, and a jump clears it.
				Scene s(seed); s.Begin(Boss::LockWarden, radius, late > 0); if (!s.Until(2)) { continue; }
				for (int k = 0; k < 900 && s.d.reed.stage == 2; ++k) { s.Tick(); }
				shut += jump == 0 && s.d.reed.stage == 3 && !s.Saw(Ev::Expose, "You are inside the lock");
				for (int k = 0; k < 360 && s.d.reed.stage == 3 && !s.seen[Ev::HeroHit]; ++k)
				{
					const ReedFight::Lock& l = s.d.reed.locks[0];
					const float gap = Dot(Flat(s.d.hero.pos - l.mid), YawDir(l.yaw)) - s.d.reed.surge;
					if (jump && s.d.reed.t > 0.7f && gap > 0.f && gap < 170.f) { s.Jump(); }
					s.F().cool = 9.f; s.Tick();
				}
				(jump ? dry : wet) += jump ? s.seen[Ev::HeroHit] == 0 : s.seen[Ev::HeroHit] > 0;
			}
			{ // The leaves throw her back.
				Scene s(seed); s.Begin(Boss::LockWarden, radius, late > 0); if (!s.Until(2)) { continue; }
				const ReedFight::Lock l = s.d.reed.locks[0]; bool over = false; const Vec3 r = YawRight(l.yaw) * (l.side > 0.f ? -1.f : 1.f);
				for (int k = 0; k < 150 && s.d.reed.stage == 2; ++k) { const Vec3 goal = l.mid + r * 520.f - YawDir(l.yaw) * 400.f; s.Toward(goal); over = over || Dot(Flat(s.d.hero.pos - l.mid), YawDir(l.yaw)) < -48.f; }
				crossed += over; thrown += s.seen[Ev::Wave] > 0;
			}
		}
		CHECKM(in_ == n && kept >= n - 1, "through the gap: open %d, unhurt %d of %d", in_, kept, n);
		CHECKM(shut == n && wet >= n - 1 && dry >= n - 1, "a shut gate: %d shut, %d soaked standing, %d dry jumping", shut, wet, dry);
		CHECKM(crossed == 0 && thrown >= n / 2, "nobody walks through the leaves (%d did, %d thrown back)", crossed, thrown);
		CHECKM(late ? gates > n : gates == n, "%d gates in %d turns", gates, n);
	}
}

static void Baskets()
{
	for (int late = 0; late < 2; ++late)
	{
		int found = 0, wrong = 0, leapt = 0, bitten = 0, waited = 0, dark = 0, count = 0, wakes = 0, astray = 0; const int n = 8;
		const auto Truth = [](const Scene& s) { Vec3 at; for (const Prop& p : s.d.props) { if (p.id == s.d.reed.truth) { at = p.pos; } } return at; };
		for (int i = 0; i < n; ++i)
		{
			const float radius = kWide[i % 2]; const uint32_t seed = static_cast<uint32_t>(i + 1);
			{ // Watch the ground for a moment, then strike the one with the wake.
				Scene s(seed); s.Begin(Boss::BasketMaker, radius, late > 0); if (!s.Until(2)) { continue; }
				for (const Prop& p : s.d.props) { count += p.kind == PropKind::Basket; }
				dark += s.F().hidden && s.d.PickTarget(s.d.hero.pos, 0.f, 6000.f) < 0;
				Vec3 wake; float near_ = 0.f;
				for (int k = 0; k < 110; ++k)
				{
					s.Clear(); s.Tick();
					for (const Event& e : s.log) { if (e.type == Ev::Footstep && std::strcmp(e.tag, "wake") == 0) { wake = e.pos; ++wakes; near_ = std::max(near_, Dist2D(e.pos, Truth(s))); } }
				}
				astray += near_ > 30.f;
				// The last wake tells where she is now, near enough to reach her.
				const Prop* best = nullptr; for (const Prop& p : s.d.props) { if (p.kind == PropKind::Basket && (!best || Dist2D(p.pos, wake) < Dist2D(best->pos, wake))) { best = &p; } }
				s.Clear(); s.Cut(best->pos, best->radius);
				found += s.Saw(Ev::Expose, "The wake gave her away") && s.F().Open() && !s.F().hidden && s.seen[Ev::PropBroken] == 0;
			}
			{ // Strike any other and it bites, and she is on her way.
				Scene s(seed); s.Begin(Boss::BasketMaker, radius, late > 0); if (!s.Until(2)) { continue; }
				Vec3 at; for (const Prop& p : s.d.props) { if (p.kind == PropKind::Basket && p.id != s.d.reed.truth) { at = p.pos; } }
				s.Cut(at, 55.f);
				bool spring = false, open = false;
				for (int k = 0; k < 170; ++k) { s.Tick(); const Fighter& f = s.F(); spring = spring || (f.mv && std::strcmp(f.mv->id, "basket_spring") == 0); open = open || f.act == Act::Exposed; }
				wrong += s.Saw(Ev::PropBroken, "basket") && !open; leapt += spring; bitten += s.seen[Ev::HeroHit] > 0;
			}
			{ // Do nothing and she chooses the moment.
				Scene s(seed); s.Begin(Boss::BasketMaker, radius, late > 0); if (!s.Until(2)) { continue; }
				bool spring = false; for (int k = 0; k < 60 * 12 && !spring; ++k) { s.Tick(); const Fighter& f = s.F(); spring = f.mv && std::strcmp(f.mv->id, "basket_spring") == 0; }
				waited += spring && !s.F().hidden && !s.Saw(Ev::Expose, "The wake gave her away");
			}
		}
		CHECKM(found == n && wakes > n * 8 && astray == 0, "the wake leads to her %d of %d times (%d wakes, %d astray)", found, n, wakes, astray);
		CHECKM(wrong == n && leapt == n && bitten >= n - 1, "a wrong basket: %d empty, %d leaps, %d bitten", wrong, leapt, bitten);
		CHECKM(waited == n && dark == n, "she comes out by herself %d times, and cannot be aimed at while hidden %d times", waited, dark);
		CHECKM(count == n * (late ? 6 : 4), "%d baskets in %d dances", count, n);
	}
}

static void Volleys()
{
	std::set<int> all; std::set<Cue> cues; int repeats = 0, volleys = 0;
	{ // What the hand says.
		Scene s(2); s.Begin(Boss::SandAuditor, 2400.f); s.d.invincible = true; s.d.hero.pos = {-1500.f, 0.f, 0.f};
		uint32_t last = 0; std::vector<int> order;
		for (int k = 0; k < 60 * 90; ++k)
		{
			s.Tick(); s.d.hero.pos = s.F().pos + Vec3(-1100.f, 0.f, 0.f); const Fighter& f = s.F();
			if (f.act == Act::Attack && f.mv && f.serial != last && !f.mv->strikes.empty() && f.mv->strikes[0].shape == Shape::Shot) { last = f.serial; order.push_back(f.mvIndex); all.insert(f.mvIndex); cues.insert(f.mv->cue); }
		}
		volleys = static_cast<int>(order.size());
		for (size_t i = 2; i < order.size(); ++i) { repeats += order[i] == order[i - 1] || order[i] == order[i - 2]; }
	}
	CHECKM(all.size() == 5 && cues.size() == 5 && repeats == 0 && volleys >= 18, "%zu volleys, %zu signals, %d repeats in %d", all.size(), cues.size(), repeats, volleys);
	int read = 0, same = 0; float first = 0.f; const int n = 6;
	for (int i = 0; i < n; ++i)
	{
		for (int mech = 0; mech < 2; ++mech)
		{
			Scene s(static_cast<uint32_t>(i + 1)); s.Begin(Boss::SandAuditor, kWide[i % 2]); Bot bot; bot.skill = 1.f; bot.useMechanic = mech > 0; bot.rng = Rng(static_cast<uint32_t>(i) + 3u);
			float t = 0.f; while (t < 60.f && !s.Saw(Ev::Expose, "His sum does not close") && s.d.boss.Active()) { s.d.hero.hp = 100.f; bot.Think(s, 1.f / 60.f); s.Tick(); t += 1.f / 60.f; }
			const bool open = s.Saw(Ev::Expose, "His sum does not close");
			(mech ? read : same) += open; if (mech) { first += t / static_cast<float>(n); }
		}
	}
	CHECKM(read == n && same <= 1, "reading the hand opens him %d of %d times after %.0f s, one answer for all of them %d times", read, n, D(first), same);
	{ // One hit and he starts again.
		Scene s(4); s.Begin(Boss::SandAuditor, 2400.f); Bot bot; bot.skill = 1.f;
		for (int k = 0; k < 60 * 60 && s.d.reed.clean < 2; ++k) { s.d.hero.hp = 100.f; bot.Think(s, 1.f / 60.f); s.Tick(); }
		const int had = s.d.reed.clean; s.Clear(); Strike hit; hit.damage = 5.f; hit.guard = 5.f; hit.flags = SF_Unblockable; s.d.hero.invuln = 0.f;
		for (int k = 0; k < 60 * 6 && s.d.reed.clean > 0; ++k) { s.d.hero.hp = 100.f; if (s.F().act == Act::Attack && k % 20 == 0) { s.d.hero.invuln = 0.f; s.d.Hit(hit, s.d.hero.pos + Vec3(50.f, 0.f, 0.f), nullptr); } s.Tick(); }
		CHECKM(had == 2 && s.d.reed.clean == 0 && !s.Saw(Ev::Expose, "His sum does not close"), "%d clean volleys before the hit, %d after", had, s.d.reed.clean);
	}
}

static void Herd()
{
	for (int late = 0; late < 2; ++late)
	{
		int foot = 0, saddle = 0, home = 0, trampled = 0, round = 0, columns = 0, beasts = 0; float lost[3] = {}; const int n = 6;
		for (int i = 0; i < n; ++i)
		{
			const float radius = kWide[i % 2]; const uint32_t seed = static_cast<uint32_t>(i + 1);
			for (int how = 0; how < 3; ++how)
			{ // 0 on foot while the herd is out, 1 from the saddle, 2 while they stand round him
				Scene s(seed); s.Begin(Boss::CopperHerdsman, radius, late > 0); if (how < 2 && !s.Until(2)) { continue; }
				if (how == 2) { s.d.reed.wait = 9.f; s.Run(0.5f); } else { columns += how == 0 ? static_cast<int>(s.d.reed.columns.size()) : 0; for (int k = 0; k < 60; ++k) { s.Tick(); } }
				if (how == 0) { for (const Prop& p : s.d.props) { beasts += p.kind == PropKind::Beast; } }
				s.F().cool = 9.f; s.Clear(); s.d.invincible = true; s.in.mounted = how == 1; const float hp = s.F().hp;
				s.d.hero.pos = s.F().pos + YawDir(s.F().yaw) * 150.f; s.Cut(s.F().pos, s.F().radius);
				lost[how] += hp - s.F().hp;
				const bool open = s.Saw(Ev::Expose, "The herd has left him");
				foot += how == 0 && open; saddle += how == 1 && open; home += how == 2 && open;
			}
			for (int ride = 0; ride < 2; ++ride)
			{ // Standing in its way, and riding round it.
				Scene s(seed); s.Begin(Boss::CopperHerdsman, radius, late > 0); if (!s.Until(1)) { continue; }
				Bot bot; bot.skill = 0.f; bool out = false;
				for (int k = 0; k < 60 * 14 && s.d.reed.stage > 0 && s.d.reed.stage < 3 && !s.seen[Ev::HeroHit] && s.F().act != Act::Exposed; ++k) { s.in.lock = -1; if (ride) { bot.Think(s, 1.f / 60.f); } s.Tick(); out = out || s.d.reed.stage == 2; }
				(ride ? round : trampled) += out && (ride ? s.seen[Ev::HeroHit] == 0 && s.Saw(Ev::Expose, "The herd has left him") : s.seen[Ev::HeroHit] > 0);
			}
		}
		CHECKM(foot == n && saddle == 0 && home == 0, "a cut opens him: on foot with the herd gone %d, from the saddle %d, with the herd home %d of %d", foot, saddle, home, n);
		CHECKM(lost[0] > lost[1] * 2.f && lost[0] > lost[2] * 2.f, "and it costs him %.0f, %.0f and %.0f", D(lost[0]), D(lost[1]), D(lost[2]));
		CHECKM(trampled == n && round >= n - 1, "the stampede: %d of %d run down standing, %d ride round it and reach him", trampled, n, round);
		CHECKM(columns == n * (late ? 2 : 1) && beasts >= n * (late ? 10 : 7), "%d leaders, %d head in %d runs", columns, beasts, n);
	}
}

static void Cracks()
{
	for (int late = 0; late < 2; ++late)
	{
		int stood = 0, opened = 0, burst = 0, shut = 0, sets = 0; const int n = 10;
		for (int i = 0; i < n; ++i)
		{
			for (int gap = 0; gap < 2; ++gap)
			{
				Scene s(static_cast<uint32_t>(i + 1)); s.Begin(Boss::PillarBearer, kWide[i % 2], late > 0); if (!s.Until(2)) { continue; }
				// From wherever she happens to be, at a run. The other one stays on a crack.
				s.d.hero.pos = s.d.reed.spot + YawDir(36.f * static_cast<float>(i)) * (280.f + 60.f * static_cast<float>(i % 5)); int seen = 0; float last = 0.f;
				for (int k = 0; k < 60 * 4 && s.d.reed.stage >= 2; ++k)
				{
					const Prop* c = nullptr; for (const Prop& p : s.d.props) { if (p.kind == PropKind::Crack && p.open && p.order == 0) { c = &p; } }
					if (!c) { s.Tick(); continue; }
					if (c->yaw != last) { last = c->yaw; ++seen; }
					const Vec3 at = Flat(s.d.hero.pos - c->pos); const float a = DirYaw(at) - c->yaw;
					const Vec3 to = c->pos + YawDir(c->yaw + (gap ? std::floor(a / 60.f) * 60.f + 30.f : std::round(a / 60.f) * 60.f)) * Clamp(Len2D(at), 300.f, 700.f);
					s.Toward(to);
				}
				if (gap) { sets += seen; stood += s.seen[Ev::HeroHit] == 0; opened += s.Saw(Ev::Expose, "The pillar sinks and he will not let go"); }
				else { burst += s.seen[Ev::HeroHit] > 0; shut += !s.Saw(Ev::Expose, "The pillar sinks and he will not let go"); }
			}
		}
		CHECKM(stood == n && opened == n, "between the cracks: %d unhurt, he is stuck %d of %d times", stood, opened, n);
		CHECKM(burst == n && shut == n, "on a crack: %d hurt, and he stays covered %d of %d times", burst, shut, n);
		CHECKM(sets == n * (late ? 2 : 1), "%d sets of cracks in %d turns", sets, n);
	}
}

static void Stones()
{
	{ // It hunts what it hears.
		Scene s(3); s.Begin(Boss::CaveListener, 2400.f); s.d.invincible = true; s.d.reed.wait = 99.f; s.d.hero.pos = {-900.f, 0.f, 0.f}; s.d.reed.ear = {700.f, 900.f, 0.f};
		s.in.crouched = true; for (int k = 0; k < 90; ++k) { s.in.move = {0.f, 0.4f, 0.f}; s.Tick(); }
		const float quiet = Dist2D(s.d.reed.ear, s.d.hero.pos);
		s.in.crouched = false; for (int k = 0; k < 20; ++k) { s.in.move = {0.f, 1.f, 0.f}; s.in.sprinting = true; s.Tick(); }
		CHECKM(quiet > 1200.f && Dist2D(s.d.reed.ear, s.d.hero.pos) < 30.f, "crept past it %.0f cm wide of the mark, ran and it knew within %.0f", D(quiet), D(Dist2D(s.d.reed.ear, s.d.hero.pos)));
	}
	int wide = 0, aimed = 0, all = 0;
	for (const BossMove& m : GetBoss(Boss::CaveListener).moves)
	{ // Its cuts go to the last sound as well. She lies low beside it, and they fall where the noise was.
		if (m.weight <= 0.f || m.move.strikes.empty() || m.move.turn <= 0.f) { continue; }
		Scene s(5); s.Begin(Boss::CaveListener, 2400.f); s.d.invincible = true; s.d.reed.wait = 99.f; Fighter& f = s.F(); s.Clear();
		f.pos = {}; f.yaw = 30.f; s.d.hero.pos = YawDir(110.f) * 330.f; s.d.reed.ear = YawDir(0.f) * 1500.f; s.in.crouched = true;
		f.act = Act::Attack; f.mv = &m.move; f.mvIndex = 0; f.t = 0.f; f.hold = m.move.total; f.serial = 91000u;
		while (f.act == Act::Attack && f.t < m.move.FirstHit() - 0.02f) { s.Tick(); }
		++all; wide += std::fabs(Wrap180(f.yaw - DirYaw(s.d.hero.pos - f.pos))) > 60.f; aimed += std::fabs(Wrap180(f.yaw - DirYaw(s.d.reed.ear - f.pos))) < 25.f;
	}
	CHECKM(all >= 3 && wide == all && aimed == all, "of %d blows %d go to the sound and %d pass her by", all, aimed, wide);
	for (int late = 0; late < 2; ++late)
	{
		int masked = 0, bare = 0, falls = 0; float took[2] = {}; const int n = 8;
		for (int i = 0; i < n; ++i)
		{
			for (int in_ = 0; in_ < 2; ++in_)
			{
				Scene s(static_cast<uint32_t>(i + 1)); s.Begin(Boss::CaveListener, kWide[i % 2], late > 0); if (!s.Until(2)) { continue; }
				s.d.invincible = true; Vec3 stone; bool down = false;
				for (int k = 0; k < 150 && !down; ++k) { s.Tick(); for (const Prop& p : s.d.props) { if (p.kind == PropKind::Rubble && p.open) { stone = p.pos; down = true; } } }
				if (late && in_ == 0) { Scene t(static_cast<uint32_t>(i + 1)); t.Begin(Boss::CaveListener, kWide[i % 2], true); if (t.Until(2)) { t.d.invincible = true; t.Run(3.f); falls += t.d.reed.rounds; } }
				const Vec3 far_ = Norm(stone * -1.f, {1.f, 0.f, 0.f}) * 1500.f; Fighter& f = s.F();
				f.pos = in_ ? stone + YawDir(200.f) * 330.f : far_; f.act = Act::Free; f.mv = nullptr; f.cool = 3.f; s.d.hero.pos = f.pos + YawDir(20.f) * 200.f; s.Clear(); const float hp = f.hp;
				s.Cut(f.pos, f.radius); took[in_] += hp - s.F().hp;
				(in_ ? masked : bare) += s.Saw(Ev::Expose, "It never heard you");
			}
		}
		CHECKM(masked == n && bare == 0, "a cut in the noise of the stones opens it %d of %d times, away from them %d", masked, n, bare);
		CHECKM(took[1] > took[0] * 1.8f, "and hurts it %.0f against %.0f", D(took[1]), D(took[0]));
		CHECKM(!late || falls == n, "in the second half the roof comes down twice (%d of %d)", falls, n);
	}
}

/** Whole fights: the mechanic is the short way through, and nobody has to wait out the clock. */
static void Contest()
{
	for (const Boss who : kReed)
	{
		float with = 0.f, without = 0.f; int won = 0, lost = 0; const int n = 3;
		for (int i = 0; i < n; ++i)
		{
			for (int mech = 0; mech < 2; ++mech)
			{
				Scene s(static_cast<uint32_t>(i + 1)); for (const Ability a : {Ability::LastWord, Ability::ReturnStroke, Ability::BlueShift}) { for (const int k : s.book.CheapestRoute(s.graph.NodeOf(a), 6).order) { s.book.Buy(k, 6, 1); } }
				s.d.hero.slots[1] = Weapon::TollGlaive; s.Begin(who, 2800.f); Bot bot; bot.skill = 0.97f; bot.useMechanic = mech > 0; bot.rng = Rng(static_cast<uint32_t>(i) * 31u + 31u);
				float t = 0.f; while (t < 400.f && !s.seen[Ev::BossDown] && !s.seen[Ev::HeroDown]) { bot.Think(s, 1.f / 60.f); s.Tick(); t += 1.f / 60.f; }
				if (mech) { with += t / static_cast<float>(n); won += s.seen[Ev::BossDown] > 0; } else { const bool won2 = s.seen[Ev::BossDown] > 0; without += (won2 ? t : 400.f) / static_cast<float>(n); lost += won2 ? 0 : 1; }      // to fall early is no quick way through
			}
		}
		CHECKM(won == n && with > 60.f && with < 180.f, "%s falls to a good player in %.0f s (%d of %d)", GetBoss(who).name, D(with), won, n);
		CHECKM(lost == n || without > with * 1.18f, "%s without the mechanic: %.0f s, %d of %d lost", GetBoss(who).name, D(without), lost, n);
	}
}

// ---- The weapons

static void Fork()
{
	struct Lane { int up = 0, wide = 0, heavy = 0, trial = 0; float hurt = 0.f; };
	const auto Swing = [](bool awake, int mod)
	{
		Scene s; s.Wield(Weapon::SluiceFork, mod);
		if (awake) { s.Wake(); }
		const int a = s.Stout(Foe::Watchman, 560.f, -40.f), b = s.Stout(Foe::Watchman, 760.f, 40.f), c = s.Stout(Foe::Watchman, 960.f), side = s.Stout(Foe::Watchman, 760.f, 205.f), big = s.Stout(Foe::Bulwark, 1150.f);
		for (const int id : {a, b, c, side, big}) { s.d.Find(id)->aware = false; s.d.Find(id)->yaw = 90.f; }
		const float hp = s.d.Find(a)->hp; s.d.hero.yaw = s.in.aimYaw = 0.f; s.Clear(); s.in.heavy = true;
		Lane l; std::set<int> up;
		for (int k = 0; k < 170; ++k) { s.in.aimYaw = 0.f; s.Tick(); for (const int id : {a, b, c, side, big}) { s.d.Find(id)->lost = 0.f; if (s.d.Find(id)->act == Act::Lifted && s.d.Find(id)->pos.z > 60.f) { up.insert(id); } } }
		l.up = static_cast<int>(up.count(a) + up.count(b) + up.count(c)); l.wide = static_cast<int>(up.count(side)); l.heavy = static_cast<int>(up.count(big)); l.trial = s.Trial(); l.hurt = hp - s.d.Find(a)->hp;
		return l;
	};
	const Lane dry = Swing(false, 0), wet = Swing(true, 0), wide = Swing(true, 1);
	CHECKM(dry.up == 0 && dry.hurt <= 0.f && wet.up == 3 && wet.heavy == 0 && wet.hurt > 10.f, "High Water: %d float without it, %d with it, %d heavy ones", dry.up, wet.up, wet.heavy);
	CHECKM(wet.trial == GetWeapon(Weapon::SluiceFork).trialGoal && dry.trial == 0, "its trial counts %d", wet.trial);
	CHECKM(wet.wide == 0 && wide.wide == 1, "Open Sluice reaches the one beside the lane (%d, %d)", wet.wide, wide.wide);
	// They stay up long enough to be cut there, and come down where they would have stood.
	Scene s; s.Wield(Weapon::SluiceFork); s.Wake(); const int id = s.Stout(Foe::Watchman, 500.f); s.in.aimYaw = 0.f; s.in.heavy = true; float up = 0.f;
	for (int k = 0; k < 300; ++k) { s.in.aimYaw = 0.f; s.Tick(); up += s.d.Find(id)->act == Act::Lifted ? 1.f / 60.f : 0.f; }
	CHECKM(up > 1.5f && up < 3.2f && s.d.Find(id)->pos.z < 5.f, "afloat for %.1f s and down again", D(up));
}

static void Whip()
{
	struct Trap { bool caged = false, prop = false; int swings = 0, trial = 0; float hurt = 0.f, early = 0.f; };
	const auto Coil = [](bool awake, int mod, bool cuts, Foe who)
	{
		Scene s; s.Wield(Weapon::ReedWhip, mod);
		if (awake) { s.Wake(); }
		const int id = s.Stout(who, 300.f); Fighter* f = s.d.Find(id); s.in.lock = id; s.d.hero.yaw = 0.f; s.Clear();
		s.in.heavy = true; Trap t; float hp = 0.f;
		for (int k = 0; k < 330; ++k)
		{
			if (cuts && k > 60 && k % 6 == 0) { s.in.light = true; }
			s.Tick(); f = s.d.Find(id); if (k == 62) { hp = f->hp; f->cool = 0.f; }
			t.caged = t.caged || f->caged > 0.f; if (k == 200) { t.early = hp - f->hp; }
			for (const Prop& p : s.d.props) { t.prop = t.prop || (p.kind == PropKind::Cage && Dist2D(p.pos, f->pos) < 5.f); }
			if (k > 62 && k < 220 && f->act == Act::Attack) { ++t.swings; }
		}
		t.trial = s.Trial(); t.hurt = hp - f->hp; return t;
	};
	const Trap off = Coil(false, 0, false, Foe::Watchman), on = Coil(true, 0, false, Foe::Watchman), tight = Coil(true, 2, false, Foe::Watchman), cut = Coil(true, 0, true, Foe::Watchman), plain = Coil(false, 0, true, Foe::Watchman);
	const Trap brute = Coil(true, 0, false, Foe::Bulwark), loose = Coil(false, 0, false, Foe::Bulwark);
	CHECKM(!off.caged && !off.prop && off.swings > 0 && off.hurt <= 0.f && on.caged && on.prop && on.swings == 0 && on.hurt > 20.f, "Fish Trap: free it swings for %d frames, caged for %d and loses %.0f", off.swings, on.swings, D(on.hurt));
	CHECKM(brute.caged && brute.swings < loose.swings, "a brute gets its arm free before the end (%d frames, %d without the cage)", brute.swings, loose.swings);
	CHECKM(std::fabs(tight.hurt / on.hurt - 1.4f) < 0.12f, "Tight Weave cuts %.2f times as deep", D(tight.hurt / on.hurt));
	CHECKM(cut.trial >= GetWeapon(Weapon::ReedWhip).trialGoal && plain.trial == 0, "its trial can be done: %d cuts before it opens", cut.trial);
	CHECKM(cut.early - on.early > plain.early * 1.2f, "a caged foe takes more from her own cuts (%.0f, %.0f)", D(cut.early - on.early), D(plain.early));
}

static void Ledger()
{
	struct Bill { size_t owed = 0; float paid = 0.f; int trial = 0; float arc = 0.f; };
	const auto Shoot = [](bool awake, int mod, bool miss)
	{
		Scene s; s.Wield(Weapon::LedgerBow, mod);
		if (awake) { s.Wake(); }
		s.Clear(); s.d.hero.yaw = 0.f;
		if (miss) { for (int k = 0; k < 4; ++k) { s.in.aimYaw = 0.f; s.in.light = true; s.Run(0.42f); } s.Run(1.9f); }
		Bill b; b.owed = s.d.reedArms.debts.size();
		const int id = s.Put(Foe::Bulwark, 900.f); Fighter* f = s.d.Find(id); f->hp = f->maxHp = 3000.f; f->guard = f->maxGuard = 9000.f; f->yaw = 0.f; s.in.lock = id; s.in.heavy = true; if (awake) { s.d.hero.awake = 3.f; }
		for (int k = 0; k < 200; ++k) { s.Tick(); for (const ReedArms::Debt& e : s.d.reedArms.debts) { if (e.loose) { b.arc = std::max(b.arc, e.pos.z - std::max(e.from.z, 170.f)); } } }
		b.paid = 3000.f - s.d.Find(id)->hp; b.trial = s.Trial(); return b;
	};
	const Bill off = Shoot(false, 0, true), on = Shoot(true, 0, true), none = Shoot(true, 0, false), more = Shoot(true, 1, true);
	const float debt = on.paid - none.paid;
	CHECKM(off.owed == 0 && on.owed >= 5 && debt > off.paid * 0.8f, "Debt: %zu arrows kept without it, %zu with it, worth %.0f on top of %.0f", off.owed, on.owed, D(debt), D(none.paid));
	CHECKM(on.arc > 60.f, "they come in along an arc, %.0f cm above the straight line", D(on.arc));
	CHECKM(on.trial >= GetWeapon(Weapon::LedgerBow).trialGoal && off.trial == 0, "its trial counts %d", on.trial);
	CHECKM(std::fabs((more.paid - none.paid) / debt - 1.3f) < 0.12f, "Compound Interest pays %.2f times as much", D((more.paid - none.paid) / debt));
}

static void Crook()
{
	struct Drive { float mates = 0.f, self = 0.f; int trial = 0; bool turned = false; };
	const auto Hook = [](bool awake, int mod, bool charging)
	{
		Scene s; s.Wield(Weapon::HerdCrook, mod);
		if (awake) { s.Wake(); }
		const int id = s.Put(Foe::Watchman, 480.f), a = s.Put(Foe::Bulwark, 760.f, 120.f), b = s.Put(Foe::Bulwark, 900.f, -160.f), c = s.Put(Foe::Bulwark, 1050.f, 60.f);
		for (const int k : {id, a, b, c}) { Fighter* f = s.d.Find(k); f->hp = f->maxHp = 2000.f; f->guard = f->maxGuard = 9000.f; f->yaw = 180.f; }
		s.in.lock = id; s.d.hero.yaw = 0.f; s.Clear(); s.in.heavy = true;
		for (int k = 0; k < 150; ++k)
		{
			if (charging && k == 14) { Fighter* f = s.d.Find(id); const Move& m = GetFoe(Foe::Watchman).moves[0]; f->act = Act::Attack; f->mv = &m; f->t = 0.f; f->hold = m.total; f->serial = 70000u; }
			s.Tick();
		}
		Drive d; for (const int k : {a, b, c}) { d.mates += 2000.f - s.d.Find(k)->hp; } d.self = 2000.f - s.d.Find(id)->hp; d.trial = s.Trial(); d.turned = s.Saw(Ev::Chain, "crook"); return d;
	};
	const Drive off = Hook(false, 0, false), on = Hook(true, 0, false), rush = Hook(true, 0, true), hard = Hook(true, 2, false);
	CHECKM(off.mates <= 0.f && !off.turned && on.mates > 60.f && on.turned, "Roundup: its friends lose %.0f without it and %.0f with it", D(off.mates), D(on.mates));
	CHECKM(rush.mates > on.mates * 1.3f, "a charge goes back harder than it came (%.0f, %.0f)", D(rush.mates), D(on.mates));
	CHECKM(on.trial >= GetWeapon(Weapon::HerdCrook).trialGoal && off.trial == 0, "its trial counts %d", on.trial);
	CHECKM(std::fabs(hard.mates / on.mates - 1.35f) < 0.1f, "Hard Drive hits %.2f times as hard", D(hard.mates / on.mates));
}

static void Ram()
{
	struct Ridge { int bare = 0, up = 0, trial = 0; float far_ = 0.f, after = 0.f, first = 0.f; };
	const auto Drive = [](bool awake, int mod)
	{
		Scene s; s.Wield(Weapon::BasaltRam, mod);
		if (awake) { s.Wake(); }
		const int a = s.Stout(Foe::Bulwark, 520.f), b = s.Stout(Foe::Bulwark, 700.f), c = s.Stout(Foe::Bulwark, 900.f), l = s.Stout(Foe::Watchman, 1040.f, 90.f);
		s.d.hero.yaw = s.in.aimYaw = 0.f; s.in.lock = -1; s.Clear(); s.in.heavy = true; Ridge r; std::set<int> bare; bool up = false;
		for (int k = 0; k < 130; ++k) { s.in.aimYaw = 0.f; s.Tick(); for (const int i : {a, b, c}) { if (s.d.Find(i)->bare > 0.f) { bare.insert(i); } } up = up || s.d.Find(l)->act == Act::Lifted; if (r.first <= 0.f && s.seen[Ev::Hit] > 0) { r.first = static_cast<float>(k) / 60.f; } }
		r.bare = static_cast<int>(bare.size()); r.up = up; r.trial = s.Trial(); r.far_ = 5000.f - s.d.Find(c)->hp;
		// While the shield is up its front is as good as its back.
		const float hp = s.d.Find(c)->hp; Fighter* f = s.d.Find(c); f->yaw = 180.f; f->act = Act::Free; f->push = f->vel = {}; s.d.hero.awake = 0.f; s.d.ClearFoes(7); s.d.Find(a)->pos.y = s.d.Find(b)->pos.y = 2000.f; s.d.hero.pos = f->pos + Vec3(-150.f, 0.f, 0.f); s.d.hero.yaw = 0.f; s.in.lock = c;
		s.in.light = true; s.Run(0.7f); r.after = hp - s.d.Find(c)->hp; return r;
	};
	const Ridge off = Drive(false, 0), on = Drive(true, 0), deep = Drive(true, 2);
	CHECKM(off.bare == 0 && off.up == 0 && on.bare == 3 && on.up == 1 && on.far_ > off.far_ + 20.f, "Faultline: %d shields up without it, %d with it, and it reaches %.0f", off.bare, on.bare, D(on.far_));
	CHECKM(on.after > off.after * 1.4f, "a cut from the front then does %.0f instead of %.0f", D(on.after), D(off.after));
	CHECKM(on.trial == GetWeapon(Weapon::BasaltRam).trialGoal && off.trial == 0, "its trial counts %d", on.trial);
	CHECKM(std::fabs(deep.far_ / on.far_ - 1.3f) < 0.1f, "Deep Quarry hits %.2f times as hard", D(deep.far_ / on.far_));
}

static void Picks()
{
	struct Knock { float burst = 0.f; int trial = 0, answers = 0; float wait = 0.f; };
	const auto Strike_ = [](bool awake, int mod, int cuts)
	{
		Scene s; s.Wield(Weapon::HollowPicks, mod);
		if (awake) { s.Wake(); }
		const int id = s.Put(Foe::Bulwark, 130.f); Fighter* f = s.d.Find(id); f->hp = f->maxHp = 4000.f; f->guard = f->maxGuard = 9000.f; f->yaw = 0.f; s.in.lock = id; s.d.hero.yaw = 0.f; s.Clear();
		Knock r; float t = 0.f, last = 0.f;
		for (int k = 0; k < 420; ++k)
		{
			if (s.seen[Ev::Hit] < cuts && s.d.hero.act == Act::Free) { s.in.light = true; }
			f = s.d.Find(id); f->pos = {130.f, 0.f, 0.f}; f->yaw = 0.f; s.d.hero.pos = {}; const float hp = f->hp; const size_t from = s.log.size(); s.Tick(); t += 1.f / 60.f;
			for (size_t i = from; i < s.log.size(); ++i) { if (s.log[i].type == Ev::Mark && std::strcmp(s.log[i].tag, "knock") == 0) { last = t; } if (s.log[i].type == Ev::Eruption && std::strcmp(s.log[i].tag, "eknock") == 0) { ++r.answers; r.burst += hp - s.d.Find(id)->hp; r.wait = t - last; } }
		}
		r.trial = s.Trial(); return r;
	};
	const Knock off = Strike_(false, 0, 8), two = Strike_(true, 0, 2), eight = Strike_(true, 0, 8), echo = Strike_(true, 1, 8);
	CHECKM(off.answers == 0 && two.answers == 1 && two.wait > 0.6f && eight.answers >= 1, "Deep Knock: %d answers without it, one %.2f s after the last of two cuts", off.answers, D(two.wait));
	CHECKM(eight.burst > two.burst * 2.4f, "eight knocks answer with %.0f, two with %.0f", D(eight.burst), D(two.burst));
	CHECKM(eight.trial >= GetWeapon(Weapon::HollowPicks).trialGoal && two.trial < 8, "its trial counts %d", eight.trial);
	CHECKM(std::fabs(echo.burst / eight.burst - 1.25f) < 0.1f, "Long Echo answers %.2f times as loud", D(echo.burst / eight.burst));
}

/** The modifiers that every weapon could have, on the weapons that have them, and the last cut that mastery adds. */
static void Extras()
{
	const auto Finish = [](Scene& s) { for (int i = 0; i < 2; ++i) { const int had = s.d.hero.combo; s.in.light = true; for (int k = 0; k < 60 && (s.d.hero.combo == had || s.d.hero.t < s.d.hero.mv->chainAt - 0.05f); ++k) { s.Tick(); if (!s.d.hero.mv) { break; } } } s.in.heavy = true; s.Tick(); };
	for (const Weapon w : {Weapon::ReedWhip, Weapon::HerdCrook})
	{ // Reach.
		int hit[2] = {}; const Strike& c = GetWeapon(w).light[0].strikes[0];
		for (int mod = 0; mod < 2; ++mod) { Scene s; s.Wield(w, mod); const int id = s.Stout(Foe::Watchman, 100.f); Fighter* f = s.d.Find(id); s.in.lock = -1; s.d.hero.yaw = s.in.aimYaw = 0.f; s.in.light = true; for (int k = 0; k < 40; ++k) { f = s.d.Find(id); s.d.hero.pos = {}; f->pos = {c.reach * 1.07f + f->radius, 0.f, 0.f}; s.Tick(); } hit[mod] = s.seen[Ev::Hit]; }
		CHECKM(hit[0] == 0 && hit[1] == 1, "%s reaches further with its modifier (%d, %d)", GetWeapon(w).name, hit[0], hit[1]);
	}
	{ // Faster heavy.
		float at[2] = {}; for (int mod = 0; mod < 2; ++mod) { Scene s; s.Wield(Weapon::BasaltRam, mod); s.in.lock = s.Put(Foe::Bulwark, 170.f); s.in.heavy = true; for (float t = 0.f; t < 2.f && at[mod] <= 0.f; t += 1.f / 120.f) { s.Tick(1.f / 120.f); if (s.seen[Ev::Hit]) { at[mod] = t; } } }
		CHECKM(at[1] > 0.f && at[1] < at[0] * 0.9f, "Sure Footing lands at %.2f s instead of %.2f", D(at[1]), D(at[0]));
	}
	{ // Guard from a finisher.
		float g[2] = {}; for (int m = 0; m < 2; ++m) { Scene s; s.Wield(Weapon::SluiceFork, m * 2); s.in.lock = s.Put(Foe::Bulwark, 170.f); Finish(s); s.d.hero.guard = 20.f; s.Run(0.7f); g[m] = s.d.hero.guard; }
		CHECKM(g[1] > g[0] + 9.f, "Toll Paid gives back guard (%.0f, %.0f)", D(g[0]), D(g[1]));
	}
	{ // Health from a kill.
		float h[2] = {}; for (int m = 0; m < 2; ++m) { Scene s; s.Wield(Weapon::HollowPicks, m * 2); const int id = s.Put(Foe::Watchman, 120.f); s.d.Find(id)->hp = s.d.Find(id)->maxHp = 900.f; s.in.lock = id; Finish(s); s.d.Find(id)->hp = 4.f; s.d.hero.hp = 50.f; s.Run(1.f); CHECK(!s.d.Find(id) || !s.d.Find(id)->Alive()); h[m] = s.d.hero.hp; }
		CHECKM(h[1] > h[0] + 6.f, "Marrow gives back health (%.0f, %.0f)", D(h[0]), D(h[1]));
	}
	{ // The third parry.
		int c[2] = {}; for (int m = 0; m < 2; ++m) { Scene s; s.Wield(Weapon::LedgerBow, m * 2); const int id = s.Put(Foe::Watchman, 170.f); s.in.lock = id; s.d.Find(id)->hp = s.d.Find(id)->maxHp = 9000.f; int was = 0; for (int k = 0; k < 60 * 40 && s.seen[Ev::Parry] < 3; ++k) { Fighter* f = s.d.Find(id); f->guard = f->maxGuard; if (f->act == Act::Free) { f->cool = 0.f; } s.d.hero.hp = 100.f; if (s.seen[Ev::Parry] != was) { was = s.seen[Ev::Parry]; if (was < 3) { s.d.hero.charges = 0; } } s.in.guardHeld = f->act == Act::Attack && f->t >= f->mv->FirstHit() - 0.08f; if (s.seen[Ev::Parry] == 2) { s.d.hero.charges = 0; } s.Tick(); } c[m] = s.d.hero.charges; }
		CHECKM(c[1] == c[0] + 1, "Petty Cash stores %d for the third parry instead of %d", c[1], c[0]);
	}
	for (int i = 0; i < 6; ++i)
	{ // The alternate finisher: one more cut, and it lands.
		const Weapon w = static_cast<Weapon>(static_cast<int>(Weapon::SluiceFork) + i); int hits[2] = {}; float dealt[2] = {};
		for (int alt = 0; alt < 2; ++alt)
		{
			Scene s(6); s.Wield(w, 0, alt > 0); const int id = s.Put(Foe::Bulwark, 190.f); Fighter* f = s.d.Find(id); f->hp = f->maxHp = 5000.f; f->guard = f->maxGuard = 9000.f; f->yaw = 0.f; s.in.lock = id; Finish(s); for (int k = 0; k < 40 && !s.d.hero.finisherMove; ++k) { s.Tick(); } CHECKM(s.d.hero.finisherMove, "%s reaches its finisher", GetWeapon(w).name); s.Clear(); const float hp = s.d.Find(id)->hp;
			for (int k = 0; k < 110; ++k) { f = s.d.Find(id); f->pos = {190.f, 0.f, 0.f}; f->yaw = 0.f; s.Tick(); }
			hits[alt] = s.seen[Ev::Hit]; dealt[alt] = hp - s.d.Find(id)->hp;
		}
		CHECKM(hits[1] > hits[0] && dealt[1] > dealt[0] * 1.2f, "%s ends in %d cuts for %.0f, mastered in %d for %.0f", GetWeapon(w).name, hits[0], D(dealt[0]), hits[1], D(dealt[1]));
	}
	// Six chains nobody could mistake for each other, or for the weapons they were first cut from.
	std::set<std::string> ids; std::set<std::string> voices;
	for (int w = 0; w <= static_cast<int>(Weapon::HollowPicks); ++w)
	{
		const WeaponDef& d = GetWeapon(static_cast<Weapon>(w)); std::vector<const Move*> all; for (const Move& m : d.light) { all.push_back(&m); } all.push_back(&d.heavy); all.push_back(&d.finisher); all.push_back(&d.plunge);
		for (const Move* m : all) { CHECKM(ids.insert(m->id).second, "%s is a move of its own", m->id); }
		if (w >= static_cast<int>(Weapon::SluiceFork)) { voices.insert(d.sound); }
	}
	CHECKM(voices.size() == 6, "%zu sounds for six weapons", voices.size());
	// A strung bow is carried on the back, not through it.
	for (const Gear bow : {Gear::HushBow, Gear::LedgerBow})
	{
		Animator a; a.Reset(Look::Ren); PoseInput in; in.main = bow; in.hands = 2; in.armed = false; for (int k = 0; k < 60; ++k) { a.Tick(1.f / 60.f, in); }
		const Frame3 &g = a.joints[static_cast<size_t>(Joint::Grip)], &c = a.joints[static_cast<size_t>(Joint::Chest)]; float front = -99.f, high = 0.f;
		for (const float s : {-84.f, 84.f}) { const Vec3 p = g.Apply({0.f, s, 0.f}); front = std::max(front, Dot(p - c.pos, c.m.x)); high = std::max(high, std::fabs(p.z - c.pos.z - 20.f)); }
		CHECKM(front < -10.f && high > 40.f, "the bow lies on her back (%.0f cm in front, %.0f up)", D(front), D(high));
	}
}

// ---- In the game itself, through the keys

static bool Enter(Rig& r, Boss who)
{
	const Arena& a = r.world.arenas[static_cast<int>(who)];
	r.Teleport(a.gate, DirYaw(a.pos - a.gate));
	for (int i = 0; i < 900 && !r.g.duel.boss.Active(); ++i) { Pad p; p.move = Norm(Flat(a.pos - r.g.stride.pos)); r.Tick(p); }
	return r.g.duel.boss.Active() && r.g.duel.boss.id == who;
}
static bool Mount_(Rig& r)
{
	for (int i = 0; i < 700 && !r.g.stride.Riding(); ++i)
	{
		Pad p; const bool near_ = r.g.steed.Near(r.g.stride.pos);
		if (near_ || !r.g.steed.Out()) { p.mount = i % 40 == 0; } else { p.move = Norm(Flat(r.g.steed.pos - r.g.stride.pos)); }
		r.Tick(p);
	}
	return r.g.stride.Riding();
}

static void Place()
{
	for (const Boss who : kReed)
	{
		Rig r; r.Lend(who); Effects fx; std::unique_ptr<Cast> cast(new Cast);
		CHECKM(Enter(r, who), "%s wakes when she walks in", GetBoss(who).name);
		// Fights through the Pad, with everything drawn. Whatever she does, the guardian and his arena are on the screen.
		int frames = 0, seen = 0, falls = 0, most = 0, lit = 0; bool finite = true; std::set<int> stages; size_t bodies = 0, models = 0;
		for (int i = 0; i < 60 * 420 && r.g.duel.boss.Active() && r.g.phase == Phase::Play; ++i)
		{
			r.Fight(); if (!r.g.duel.boss.Active()) { break; }
			cast->Tick(1.f / 60.f, r.g); fx.Tick(1.f / 60.f, r.g, *cast); ++frames;
			const ReedFight& d = r.g.duel.reed; const Fighter* f = r.g.duel.Find(r.g.duel.boss.fighter); stages.insert(d.stage);
			const Body* b = f ? cast->Find(Cast::kFoeKey + f->id) : nullptr; seen += b != nullptr;
			if (f && f->pos.z < r.g.duel.boss.centre.z - 150.f) { ++falls; }
			if (i % 6 == 0)
			{
				fx.Build(r.g.lens.eye, YawRight(r.g.lens.yaw), {0.f, 0.f, 1.f}, r.g);
				int quads = 0; for (const std::vector<FxVertex>& q : fx.quads) { quads += static_cast<int>(q.size() / 4); for (const FxVertex& v : q) { finite = finite && std::isfinite(v.p.x + v.p.y + v.p.z + v.c.a); } }
				if (d.stage > 0) { most = std::max(most, quads); }
			}
			if (d.stage >= 2) { bodies = std::max(bodies, cast->bodies.size()); models = std::max(models, cast->models.size()); lit += 1; }
		}
		const bool won = r.g.prog.Has(who);
		CHECKM(frames > 600 && seen == frames && falls == 0 && finite, "%s: drawn in %d of %d frames", GetBoss(who).name, seen, frames);
		CHECKM(stages.size() >= 3 || who == Boss::SandAuditor, "%s: %zu stages of his arena were seen", GetBoss(who).name, stages.size());
		CHECKM(won || r.g.prog.deaths > 0, "%s: the fight ended (%d frames)", GetBoss(who).name, frames);
		if (who == Boss::BasketMaker) { CHECKM(bodies >= 6, "the baskets are bodies (%zu)", bodies); }
		if (who == Boss::CopperHerdsman) { CHECKM(bodies >= 9, "the herd is there (%zu)", bodies); }
		if (who == Boss::LockWarden) { CHECKM(models >= 2 && most > 20, "the gates stand (%zu, %d quads)", models, most); }
		if (who == Boss::PillarBearer) { CHECKM(most > 20, "the cracks are drawn (%d quads)", most); }
		if (who == Boss::CaveListener) { CHECKM(models >= 1, "the stones lie there (%zu)", models); }
		std::printf("%-16s through the pad: %s in %.0f s, health %.0f\n", GetBoss(who).id, won ? "won" : "lost", frames / 60.0, D(r.g.duel.hero.hp));
		if (won) { CHECK(r.g.prog.Owns(TrophyOf(who))); }
	}
	for (const Boss who : kReed)
	{ // She falls in the middle of it. Nothing of the arena is left, she stands at the gate, and he begins again from the beginning.
		Rig r; r.Lend(who); CHECK(Enter(r, who));
		r.g.duel.invincible = true; for (int i = 0; i < 60 * 30 && r.g.duel.reed.stage < 2 && who != Boss::SandAuditor; ++i) { r.Tick(); }
		r.g.duel.invincible = false; r.g.duel.hero.hp = 1.f; r.g.duel.hero.invuln = 0.f; Strike s; s.damage = 50.f; s.guard = 50.f; s.flags = SF_Unblockable; r.g.duel.Hit(s, r.g.stride.pos + Vec3(80.f, 0.f, 0.f), nullptr);
		for (int i = 0; i < 400 && r.g.phase != Phase::Dead; ++i) { r.Tick(); }
		CHECK(r.g.phase == Phase::Dead); r.Run(4.f);
		int left = 0; for (const Prop& p : r.g.duel.props) { left += p.kind >= PropKind::Basket && p.kind <= PropKind::Rubble && p.life > 0.f; }
		CHECKM(r.g.phase == Phase::Play && !r.g.duel.boss.Active() && left == 0 && r.g.duel.reed.stage == 0 && r.g.duel.hero.hp > 99.f, "%s: back at the gate, %d things left behind", GetBoss(who).name, left);
		r.Run(1.f); CHECK(Enter(r, who)); const Fighter* f = r.g.duel.Find(r.g.duel.boss.fighter);
		CHECK(f && f->hp == f->maxHp && !f->hidden && r.g.duel.boss.phase == 0);
	}
}

static void Saddle()
{
	{ // The Herdsman lets a horse in, whoever is on it.
		Rig r; r.Lend(Boss::CopperHerdsman); const Arena& a = r.world.arenas[static_cast<int>(Boss::CopperHerdsman)];
		r.Teleport(a.gate, DirYaw(a.pos - a.gate)); r.Run(0.5f); CHECK(Mount_(r));
		for (int i = 0; i < 600 && !r.g.duel.boss.Active(); ++i) { Pad p; p.move = Norm(Flat(a.pos - r.g.stride.pos)); r.Tick(p); }
		CHECKM(r.g.duel.boss.Active() && r.g.stride.Riding() && r.g.steed.state == Ride::Ridden, "she rides in and stays up");
		// Round the edge at a gallop while the herd is out, then down beside him and one cut.
		r.g.duel.invincible = false; int hurt = 0; bool out = false, open = false; float fast = 0.f;
		for (int i = 0; i < 60 * 60 && !open; ++i)
		{
			const Fighter* f = r.g.duel.Find(r.g.duel.boss.fighter); const ReedFight& d = r.g.duel.reed; Pad p; if (!f) { break; }
			const Vec3 to = Flat(f->pos - r.g.stride.pos); r.g.duel.hero.hp = 100.f;
			if (!r.g.stride.Riding() && !(d.stage == 2 && Len2D(to) < 700.f)) { if (!r.g.steed.Out() || r.g.steed.Near(r.g.stride.pos)) { p.mount = i % 30 == 0; } else { p.move = Norm(Flat(r.g.steed.pos - r.g.stride.pos)); } r.Tick(p); continue; }
			if (d.stage != 2) { const Vec3 o = Norm(Flat(r.g.stride.pos - a.pos), {1.f, 0.f, 0.f}); p.move = Norm(Vec3(-o.y, o.x, 0.f) + o * ((a.radius * 0.8f - Dist2D(r.g.stride.pos, a.pos)) / 400.f)); r.Tick(p); continue; }
			out = true; Bot bot; const Prop* lead = nullptr; for (const Prop& b : r.g.duel.props) { if (b.kind == PropKind::Beast && (!lead || Dist2D(b.pos, r.g.stride.pos) < Dist2D(lead->pos, r.g.stride.pos))) { lead = &b; } }
			if (r.g.stride.Riding())
			{
				const float side = lead ? Dot(YawRight(lead->yaw), Flat(r.g.stride.pos - lead->pos)) : 1.f;
				p.move = lead && Dist2D(lead->pos, r.g.stride.pos) < 900.f && Dot(YawDir(lead->yaw), Flat(r.g.stride.pos - lead->pos)) > 0.f ? Norm(YawRight(lead->yaw) * (side >= 0.f ? 1.f : -1.f) + Norm(to) * 0.4f) : Norm(to);
				p.sprint = Len2D(to) > 900.f; p.mount = Len2D(to) < 520.f; fast = std::max(fast, Len2D(r.g.stride.vel));
			}
			else { p.move = Norm(to); p.sprint = Len2D(to) > 350.f; p.light = Len2D(to) < 260.f && i % 10 == 0; }
			const size_t from = r.said.size(); (void)from; r.Tick(p); hurt += 0; open = f->act == Act::Exposed;
		}
		CHECKM(out && open && fast > 900.f, "ridden round at %.0f and opened on foot", D(fast));
	}
	{ // Whistling inside works for him, and for nobody else.
		Rig r; r.Lend(Boss::CopperHerdsman); CHECK(Enter(r, Boss::CopperHerdsman)); CHECK(r.Said(NoteKind::Toast, "will come in here") == 1);
		r.g.duel.invincible = true; Pad p; p.mount = true; r.Tick(p); CHECK(r.g.steed.Out() && r.Said(NoteKind::Denied, "cannot come") == 0);
		Rig o; o.Lend(Boss::LockWarden); const Arena& a = o.world.arenas[static_cast<int>(Boss::LockWarden)];
		o.Teleport(a.gate, DirYaw(a.pos - a.gate)); o.Run(0.5f); CHECK(Mount_(o));
		for (int i = 0; i < 600 && !o.g.duel.boss.Active(); ++i) { Pad q; q.move = Norm(Flat(a.pos - o.g.stride.pos)); o.Tick(q); }
		CHECK(o.g.duel.boss.Active() && !o.g.stride.Riding()); o.g.duel.invincible = true; Pad q; q.mount = true; o.Tick(q); CHECK(o.Said(NoteKind::Denied, "cannot come") == 1);
	}
	{ // The lock lets go when the Basket Maker hides, and finds her again.
		Rig r; r.Lend(Boss::BasketMaker); CHECK(Enter(r, Boss::BasketMaker)); r.g.duel.invincible = true; const int id = r.g.duel.boss.fighter; CHECK(r.g.lock.id == id);
		int i = 0; for (; i < 60 * 40 && r.g.duel.reed.stage != 2; ++i) { r.Tick(); if (r.g.duel.reed.stage < 2 && r.g.lock.id < 0) { r.g.lock.id = id; } }
		r.Tick(); r.Tick(); CHECK(r.g.duel.reed.stage == 2 && r.g.lock.id < 0);
		for (i = 0; i < 60 * 14 && r.g.duel.reed.stage == 2; ++i) { r.Tick(); if (r.g.duel.reed.stage == 2) { CHECK(r.g.lock.id < 0); } }
		r.Tick(); r.Tick(); CHECKM(r.g.lock.id == id, "locked on %d, she is %d", r.g.lock.id, id);
	}
}

// ---- What can be read off a body

/** Heights of the drawn figure, and where both hands are, at the height of every warning. */
static void Bodies()
{
	std::set<Look> looks; std::set<Gear> hands; std::vector<std::array<float, 6>> shapes;
	for (const Boss who : kReed)
	{
		const BossDef& b = GetBoss(who); const Look l = LookOf(who); const FigureDef& d = GetFigure(l);
		CHECKM(looks.insert(l).second, "%s has a body of its own (%s)", b.name, d.id);
		CHECKM(d.main != Gear::None && hands.insert(d.main).second, "%s carries something nobody else carries", b.name);
		// Standing: as tall and as wide as the rules say it is, near enough that no blow passes through thin air.
		Animator a; a.Reset(l); PoseInput in; in.main = d.main; in.off = d.off; in.hands = d.hands; for (int i = 0; i < 60; ++i) { a.Tick(1.f / 60.f, in); }
		float top = 0.f, low = 1e9f, wide = 0.f, deep = 0.f, mass = 0.f, high = 0.f; size_t points = 0;
		const auto Point = [&](const Vec3& q) { top = std::max(top, q.z); low = std::min(low, q.z); wide = std::max(wide, std::fabs(q.y)); deep = std::max(deep, std::fabs(q.x)); mass += std::fabs(q.y); high += q.z; ++points; };
		if (d.modelled) { for (const Vec3& q : skin::Points(a)) { Point(q); } }
		for (int j = 0; j < kJoints && !d.modelled; ++j)
		{
			if (j == static_cast<int>(Joint::Grip) || j == static_cast<int>(Joint::GripL)) { continue; }
			const Frame3& f = a.joints[static_cast<size_t>(j)];
			for (const MeshPart& m : d.parts[static_cast<size_t>(j)].parts) { for (const Vec3& v : m.pos) { Point(f.Apply(v * d.scale)); } }
		}
		CHECKM(points > 200 && top > b.height * 0.8f && top < b.height * 1.35f && low > -30.f, "%s stands %.0f cm for %.0f in the rules, lowest %.0f", b.name, D(top), D(b.height), D(low));
		CHECKM(wide > b.radius * 0.6f && wide < b.radius * 3.2f, "%s is %.0f cm wide for a radius of %.0f", b.name, D(wide * 2.f), D(b.radius));
		const float n = static_cast<float>(std::max<size_t>(points, 1)); shapes.push_back({top / 100.f, wide / top * 2.f, deep / top * 2.f, mass / n / top * 6.f, high / n / top * 3.f, d.scale});
		// Two warnings that mean two answers must not look the same: by then the hands are somewhere else.
		std::vector<std::pair<const char*, std::array<Vec3, 3>>> poses; std::vector<Cue> cues;
		for (const BossMove& m : b.moves)
		{
			if (m.move.strikes.empty() || m.weight <= 0.f) { continue; }
			Animator p; p.Reset(l); PoseInput at = in; at.act = Act::Attack; at.move = &m.move;
			for (int i = 0; i <= 60; ++i) { at.t = m.move.FirstHit() * 0.7f * static_cast<float>(i) / 60.f; p.Tick(1.f / 60.f, at); }
			poses.push_back({m.move.id, {p.joints[static_cast<size_t>(Joint::Grip)].pos, p.joints[static_cast<size_t>(Joint::GripL)].pos, p.joints[static_cast<size_t>(Joint::Head)].pos}}); cues.push_back(m.move.cue);
		}
		for (size_t i = 0; i < poses.size(); ++i)
		{
			for (size_t k = i + 1; k < poses.size(); ++k)
			{
				if (cues[i] == cues[k]) { continue; }
				float off = 0.f; for (size_t h = 0; h < 3; ++h) { off = std::max(off, Dist(poses[i].second[h], poses[k].second[h])); }
				CHECKM(off > 18.f, "%s and %s cannot be told apart (%.0f cm)", poses[i].first, poses[k].first, D(off));
			}
		}
	}
	for (size_t i = 0; i < shapes.size(); ++i) { for (size_t k = i + 1; k < shapes.size(); ++k) { float off = 0.f; for (size_t h = 0; h < 6; ++h) { off += std::fabs(shapes[i][h] - shapes[k][h]); } CHECKM(off > 0.5f, "%s and %s have the same outline (%.2f)", GetBoss(kReed[i]).name, GetBoss(kReed[k]).name, D(off)); } }
	// The six weapons in the hand: each a thing of its own, and none longer than the arc it cuts.
	for (int w = static_cast<int>(Weapon::SluiceFork); w <= static_cast<int>(Weapon::HollowPicks); ++w)
	{
		const WeaponDef& d = GetWeapon(static_cast<Weapon>(w)); const KitMesh& g = GetGear(static_cast<Gear>(w)); float far_ = 0.f; for (const MeshPart& m : g.parts) { for (const Vec3& v : m.pos) { far_ = std::max(far_, Len(v)); } }
		CHECKM(g.Triangles() > 400 && g.Triangles() < 5000 && far_ > 40.f && far_ < std::max(d.heavy.strikes[0].reach, 200.f), "%s: %zu triangles, %.0f cm long", d.name, g.Triangles(), D(far_));
	}
}

/** A cut goes through the list of things in the arena. Nothing it does may put another thing into that list meanwhile. */
static void Lists()
{
	Scene s; s.Begin(Boss::BasketMaker, 2400.f); CHECK(s.Until(2));
	const Prop* wrong = nullptr; for (const Prop& p : s.d.props) { if (p.kind == PropKind::Basket && !p.open && !wrong) { wrong = &p; } }
	CHECK(wrong); if (!wrong) { return; }
	// Something else that can be cut, in the same place and later in the list, which has no room left.
	const Vec3 at = wrong->pos; const float radius = wrong->radius;
	Prop web = *wrong; web.kind = PropKind::WebAnchor; web.id = 90001; web.hp = 500.f; s.d.props.push_back(web); s.d.props.shrink_to_fit();
	s.Cut(at, radius);
	float left = 0.f; int omens = 0; for (const Prop& p : s.d.props) { if (p.id == 90001) { left = p.hp; } omens += p.kind == PropKind::Omen; }
	CHECKM(left < 500.f && omens == 1, "the cut that opened a basket reached what stood behind it (%.0f left, %d marks)", D(left), omens);
	{ // What is owed can end the fight in the middle of being paid, and the end of a fight tears up the list.
		Scene b; b.Wield(Weapon::LedgerBow); b.Begin(Boss::SandAuditor, 2400.f); b.Wake(); b.d.hero.pos = {-300.f, 0.f, 0.f}; Fighter& f = b.F(); f.hp = 3.f;
		for (int i = 0; i < 24; ++i) { ReedArms::Debt e; e.pos = e.was = e.from = f.pos + Vec3(60.f * static_cast<float>(i % 5), 0.f, 200.f); e.loose = i % 2 == 0; e.target = f.id; e.span = 0.2f; b.d.reedArms.debts.push_back(e); }
		b.Run(1.f); CHECKM(b.seen[Ev::BossDown] == 1 && b.d.reedArms.debts.empty(), "he falls once (%d) and nothing is owed (%zu)", b.seen[Ev::BossDown], b.d.reedArms.debts.size());
	}
	// An arrow that has cut something has found its mark, and nobody owes it.
	size_t owed[2] = {};
	for (int k = 0; k < 2; ++k)
	{
		Scene b; b.Wield(Weapon::LedgerBow); b.Wake(); b.d.hero.pos = {}; b.in.aimYaw = 0.f;
		if (k) { Prop p; p.kind = PropKind::WebAnchor; p.id = 90002; p.pos = {500.f, 0.f, 0.f}; p.radius = 170.f; p.height = 400.f; p.hp = 900.f; p.life = 1e9f; b.d.props.push_back(p); }
		b.in.light = true; b.Run(2.5f); owed[k] = b.d.reedArms.debts.size();
	}
	CHECKM(owed[0] >= 3 && owed[1] < owed[0], "%zu arrows are owed after shooting past everything, %zu after hitting a thing", owed[0], owed[1]);
}

/** Won, carried, awake, counted and saved: the way one of these weapons goes through the whole game. */
static void Trophy()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.g.view = {};
	r.g.atShrine = "shrine-crownreach"; CHECK(!r.g.Equip(1, Weapon::SluiceFork));
	r.g.prog.AwardBoss(Boss::LockWarden); CHECK(r.g.prog.Owns(Weapon::SluiceFork) && r.g.Equip(1, Weapon::SluiceFork)); r.g.atShrine.clear();
	r.Teleport(OnLand(300.f, 100.f), 0.f); r.Run(0.5f); r.Clear(60.f);
	{ Pad p; p.swap = true; r.Tick(p); r.Run(0.6f); } CHECK(r.g.duel.hero.Current() == Weapon::SluiceFork);
	std::vector<int> ids; for (int i = 0; i < 3; ++i) { const Vec3 at = r.g.stride.pos + Vec3(560.f + 170.f * static_cast<float>(i), 30.f * static_cast<float>(i - 1), 0.f); ids.push_back(r.g.duel.AddFoe(Foe::Watchman, {at.x, at.y, World::Height(at.x, at.y)}, 90.f, 1)); Fighter* f = r.g.duel.Find(ids.back()); f->hp = f->maxHp = 900.f; f->cool = 99.f; }
	r.g.duel.hero.charges = 3; { Pad p; p.awaken = true; r.Tick(p); r.Run(0.6f); } CHECK(r.g.duel.hero.Awake(Weapon::SluiceFork));
	int up = 0;
	for (int go = 0; go < 3 && up < 3; ++go) { r.g.stride.yaw = 0.f; { Pad p; p.heavy = true; r.Tick(p); } for (int i = 0; i < 110; ++i) {
		// Which way each of them circles depends on how many people have been on the road before, so they are kept in one line until the water comes.
		if (std::none_of(r.g.duel.shots.begin(), r.g.duel.shots.end(), [](const Shot& s) { return s.hero && s.wave; })) { for (size_t k = 0; k < ids.size(); ++k) { if (Fighter* f = r.g.duel.Find(ids[k]); f && f->act == Act::Free) { f->pos = r.g.stride.pos + YawDir(r.g.duel.hero.yaw) * (430.f + 150.f * static_cast<float>(k)); f->pos.z = World::Height(f->pos.x, f->pos.y); f->vel = {}; } } }
		r.Tick(); int now = 0; for (const int id : ids) { const Fighter* f = r.g.duel.Find(id); now += f && f->act == Act::Lifted; } up = std::max(up, now); } }
	const int w = static_cast<int>(Weapon::SluiceFork); CHECKM(up == 3 && r.g.prog.mastery[w].best >= 3, "%d afloat through the keys, the trial stands at %d", up, r.g.prog.mastery[w].best);
	r.g.prog.mastery[w].foes = 5; r.g.prog.mastery[w].counter = true; r.g.prog.mastery[w].modifier = 1; for (const int id : ids) { if (Fighter* f = r.g.duel.Find(id)) { f->hp = 0.f; } } r.g.duel.ClearFoes(0); r.Run(6.f);
	std::string err; const std::string text = r.g.SaveText(); CHECK(r.g.LoadGame(text, "", err));
	CHECK(r.g.prog.Has(Boss::LockWarden) && r.g.prog.slots[1] == Weapon::SluiceFork && r.g.prog.mastery[w].best >= 3 && r.g.prog.mastery[w].modifier == 1);
}

int main(int argc, char** argv)
{
	gJson = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	const std::string only = argc > 1 ? argv[1] : "";
	struct Part { const char* name; void (*run)(); };
	const Part parts[] = {{"bodies", Bodies}, {"fair", Fair}, {"rough", Rough}, {"locks", Locks}, {"baskets", Baskets}, {"volleys", Volleys}, {"herd", Herd}, {"cracks", Cracks}, {"stones", Stones}, {"contest", Contest},
		{"fork", Fork}, {"whip", Whip}, {"ledger", Ledger}, {"crook", Crook}, {"ram", Ram}, {"picks", Picks}, {"extras", Extras}, {"place", Place}, {"saddle", Saddle}, {"trophy", Trophy}, {"lists", Lists}};
	for (const Part& p : parts) { if (only.empty() || only == p.name) { p.run(); } }
	return Done("reed");
}
