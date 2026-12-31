// The eighteen stats of the second chart, each measured on the system it raises: once with an empty book, once with every node of that stat.
#include "cases.h"
using namespace ab;

/** True when `with` over `without` is the promised factor, within two parts in a hundred. */
static bool Grew(float without, float with, float mul) { return without > 0.f && std::fabs(with / without - mul) < 0.02f * mul && mul > 1.04f; }
static bool Shrank(float without, float with, float mul) { return Grew(with, without, mul); }
static float Mul(Stat s) { static std::map<Stat, float> known; if (!known.count(s)) { known[s] = Case({}, s).book.Mul(s); } return known[s]; }
#define GREW(r, s, what) CHECKM(Grew((r).first, (r).second, Mul(s)), what ": %.3f without, %.3f with, promised x%.2f", static_cast<double>((r).first), static_cast<double>((r).second), static_cast<double>(Mul(s)))
#define SHRANK(r, s, what) CHECKM(Shrank((r).first, (r).second, Mul(s)), what ": %.3f without, %.3f with, promised 1/%.2f", static_cast<double>((r).first), static_cast<double>((r).second), static_cast<double>(Mul(s)))

/** Seconds until a state ends. */
static float Lasts(Case& c, const std::function<bool()>& on) { float t = 0.f; while (on() && t < 30.f) { c.Tick(1.f / 120.f); t += 1.f / 120.f; } return t; }

static void Riding()
{
	{ // A blow on the guard costs a rider less.
		const auto scene = [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); c.in.lock = id; c.in.mounted = true; c.in.guardHeld = true; c.Run(0.5f); c.d.hero.guard = 90.f; c.d.hero.guardDelay = 9.f; c.Strikes(id, SF_None, 0.3f, 10.f, 30.f); c.Run(0.45f); return 90.f - c.d.hero.guard; };
		const auto r = Both<float>(Stat::MountedGuard, scene); SHRANK(r, Stat::MountedGuard, "guard spent in the saddle");
		// On foot it changes nothing.
		const auto n = Both<float>(Stat::MountedGuard, [](Case& c) { const int id = c.Put(Foe::Bulwark, 170.f); c.in.lock = id; c.in.guardHeld = true; c.Run(0.5f); c.d.hero.guard = 90.f; c.d.hero.guardDelay = 9.f; c.Strikes(id, SF_None, 0.3f, 10.f, 30.f); c.Run(0.45f); return 90.f - c.d.hero.guard; });
		CHECKM(n.first > 20.f && std::fabs(n.first - n.second) < 0.5f, "on foot %.1f and %.1f", static_cast<double>(n.first), static_cast<double>(n.second)); }
	{ // How far from the horse a cut still lands, to the centimetre.
		const auto r = Both<float>(Stat::MountedReach, [](Case& c) { float far_ = 0.f; for (float d = 300.f; d < 620.f; d += 2.f) { c.d.foes.clear(); c.log.clear(); c.seen.clear(); const int id = c.Put(Foe::Dummy, d); c.in.lock = id; c.in.mounted = true; c.in.light = true; for (int i = 0; i < 40; ++i) { c.in.move = {}; c.d.hero.pos = {}; c.Tick(); } if (c.seen[Ev::Hit]) { far_ = d - c.At(id).radius; } } return far_; });
		GREW(r, Stat::MountedReach, "reach from the saddle"); }
	{ // Ticks from a stand to a canter on open ground.
		const auto run = [](bool have) { Case c({}, have ? Stat::MountAccel : Stat::Count); Stride s; s.Bind(&c.book, &c.world); s.Reset({}, 0.f); s.Saddle({}, 0.f, 1080.f, 1950.f, 1.f, 730.f); StrideInput in; in.move = {1.f, 0.f, 0.f}; float t = 0.f; while (s.Pace() < 1000.f && t < 9.f) { s.Tick(1.f / 120.f, in); s.pos += s.vel * (1.f / 120.f); t += 1.f / 120.f; } return t; };
		const std::pair<float, float> r{run(false), run(true)}; SHRANK(r, Stat::MountAccel, "seconds to a canter"); }
}

static void Elements()
{
	{ const auto r = Both<float>(Stat::ElementImpact, [](Case& c) { const int id = c.Put(Foe::Bulwark, 500.f); const float hp = c.At(id).hp; c.in.lock = id; c.Cast(Element::Lightning, 0.05f); return hp - c.At(id).hp; }); GREW(r, Stat::ElementImpact, "damage of a bolt"); }
	{ // The guard it breaks and the burst that follows it grow as well.
		const auto r = Both<float>(Stat::ElementImpact, [](Case& c) { const int id = c.Put(Foe::Bulwark, 300.f); c.At(id).maxGuard = c.At(id).guard = 900.f; c.in.lock = id; c.Cast(Element::Frost, 0.02f); return 900.f - c.At(id).guard; }); GREW(r, Stat::ElementImpact, "guard a cone of cold takes");
		const auto b = Both<float>(Stat::ElementImpact, [](Case& c) { const int id = c.Put(Foe::Dummy, 160.f), by = c.Put(Foe::Bulwark, 410.f, 0.f); const float hp = c.At(by).hp; c.At(id).burn = 5.f; c.in.lock = id; c.in.heavy = true; c.Run(0.9f); return hp - c.At(by).hp; }); GREW(b, Stat::ElementImpact, "damage of the burst"); }
	{ const auto r = Both<float>(Stat::InfusionTime, [](Case& c) { c.Cast(Element::Fire, 0.f); return Lasts(c, [&c] { return c.d.hero.infuse > 0.f; }); }); GREW(r, Stat::InfusionTime, "seconds on the blade");
		Case c({}, Stat::InfusionTime); CHECK(std::fabs(c.d.InfuseTime() - kInfuseTime * c.book.Mul(Stat::InfusionTime)) < 0.001f); }
	{ const auto r = Both<float>(Stat::ElementRecovery, [](Case& c) { c.Cast(Element::Fire, 0.f); return Lasts(c, [&c] { return c.d.hero.elementCool[static_cast<int>(Element::Fire)] > 0.f; }); }); SHRANK(r, Stat::ElementRecovery, "seconds until the next cast"); }
}

static void Ranged()
{
	// The bow of this shore is one of the weapons that will ask. Its shots are measured in flight and in the target.
	const auto fire = [](Case& c) { c.d.hero.slots[0] = Weapon::HushBow; const int id = c.Put(Foe::Dummy, 1200.f); c.At(id).maxGuard = c.At(id).guard = 900.f; c.in.lock = id; c.in.light = true; for (int i = 0; i < 90 && c.d.shots.empty(); ++i) { c.Tick(1.f / 120.f); } return id; };
	{ const auto r = Both<float>(Stat::ShotSpeed, [&](Case& c) { fire(c); return c.d.shots.empty() ? 0.f : Len(c.d.shots[0].vel); }); GREW(r, Stat::ShotSpeed, "speed of an arrow");
		const auto l = Both<float>(Stat::ShotSpeed, [&](Case& c) { fire(c); return c.d.shots.empty() ? 0.f : Len(c.d.shots[0].vel) * c.d.shots[0].life; }); CHECKM(std::fabs(l.first - l.second) < l.first * 0.02f, "it should not fly further: %.0f and %.0f", static_cast<double>(l.first), static_cast<double>(l.second)); }
	{ const auto r = Both<float>(Stat::RangedPosture, [&](Case& c) { const int id = fire(c); c.Run(1.4f); return 900.f - c.At(id).guard; }); GREW(r, Stat::RangedPosture, "guard an arrow takes"); }
	{ Case off, on({}, Stat::AimSteady); const std::pair<float, float> r{off.d.AimSway(3.f), on.d.AimSway(3.f)}; CHECK(std::fabs(r.first - 3.f) < 1e-4f); SHRANK(r, Stat::AimSteady, "sway of the aim"); }
	{ Case off, on({}, Stat::RangedPosture); const std::pair<float, float> r{off.d.RangedGuard(20.f), on.d.RangedGuard(20.f)}; CHECK(std::fabs(r.first - 20.f) < 1e-4f); GREW(r, Stat::RangedPosture, "guard damage asked for by a weapon"); }
	{ // Blades and spirits do not borrow it.
		const auto n = Both<float>(Stat::RangedPosture, [](Case& c) { const int id = c.Put(Foe::Dummy, 170.f); c.At(id).maxGuard = c.At(id).guard = 900.f; c.in.lock = id; c.in.light = true; c.Run(0.5f); return 900.f - c.At(id).guard; }); CHECKM(n.first > 0.f && std::fabs(n.first - n.second) < 0.1f, "a sword takes %.1f and %.1f", static_cast<double>(n.first), static_cast<double>(n.second)); }
}

static void Standing()
{
	const auto stagger = [](Case& c, int flags, bool guard) { const int id = c.Put(Foe::Bulwark, 170.f); c.in.lock = id; c.in.guardHeld = guard; c.Run(0.5f); c.Strikes(id, flags, 0.2f, 5.f, guard ? 500.f : 5.f); const Act want = guard ? Act::GuardBroken : Act::Stagger; for (int i = 0; i < 120 && c.d.hero.act != want; ++i) { c.Tick(1.f / 120.f); } c.in.guardHeld = false; c.Run(0.10f, 1.f / 120.f); return 0.10f + Lasts(c, [&c, want] { return c.d.hero.act == want; }); };
	{ const auto r = Both<float>(Stat::PoiseRecovery, [&](Case& c) { return stagger(c, SF_Heavy, false); }); CHECKM(r.first > 0.45f && std::fabs(r.first / r.second - Mul(Stat::PoiseRecovery)) < 0.09f && r.second < r.first - 0.02f, "a heavy blow staggers for %.3f and %.3f s", static_cast<double>(r.first), static_cast<double>(r.second)); }
	{ const auto r = Both<float>(Stat::PoiseRecovery, [&](Case& c) { return stagger(c, SF_None, true); }); CHECKM(r.first > 0.60f && std::fabs(r.first / r.second - Mul(Stat::PoiseRecovery)) < 0.09f && r.second < r.first - 0.02f, "a broken guard holds her for %.3f and %.3f s", static_cast<double>(r.first), static_cast<double>(r.second)); }
	{ const auto r = Both<float>(Stat::AllyGuard, [](Case& c) { const int id = c.Put(Foe::Bulwark, 260.f); c.d.allies.push_back({1, {60.f, 90.f, 0.f}, 60.f}); c.d.hero.pos = {-300.f, 0.f, 0.f}; c.Strikes(id, SF_None, 0.3f, 25.f, 10.f); c.Run(0.6f); return 60.f - c.d.allies[0].hp; }); SHRANK(r, Stat::AllyGuard, "harm to someone in her care"); }
}

static void Outside()
{
	{ // Crouched, on a flat floor.
		const auto run = [](bool have) { Case c({}, have ? Stat::CrouchSpeed : Stat::Count); Stride s; s.Bind(&c.book, &c.world); s.Reset({}, 0.f); StrideInput in; in.drop = true; s.Tick(1.f / 60.f, in); in.drop = false; in.move = {1.f, 0.f, 0.f}; for (int i = 0; i < 90; ++i) { s.Tick(1.f / 60.f, in); s.pos += s.vel * (1.f / 60.f); } return s.crouched ? Len2D(s.vel) : 0.f; };
		const std::pair<float, float> r{run(false), run(true)}; GREW(r, Stat::CrouchSpeed, "crouched pace"); }
	{ // Prints: the furthest one shown while a bounty is open.
		const auto run = [](bool have)
		{
			Rig r; Begin(r); Give(r, Ability::Pursuit);
			if (have) { Give(r, Stat::TrailSight); }
			r.g.quests.Start("nine-bells");
			const Thing* from = r.world.FindThing("hunter");
			const Vec3 to = r.g.quests.Markers("nine-bells")[0];
			r.Teleport(OnLand(Mix(from->pos, to, 0.5f).x / kM, Mix(from->pos, to, 0.5f).y / kM)); r.Run(1.2f);
			float far_ = 0.f;
			for (const Vec3& p : r.g.prints) { far_ = std::max(far_, Dist2D(p, r.g.stride.pos)); }
			return far_;
		};
		const std::pair<float, float> r{run(false), run(true)};
		CHECKM(r.first > 4000.f && r.first <= 4500.f && r.second > 4500.f && r.second <= 4500.f * Mul(Stat::TrailSight) && r.second > 4500.f * Mul(Stat::TrailSight) - 400.f, "prints show to %.0f and %.0f", static_cast<double>(r.first), static_cast<double>(r.second)); }
	{ // A lookout draws a wider piece of the map.
		const auto run = [](bool have)
		{
			Rig r; Begin(r);
			if (have) { Give(r, Stat::SurveyRange); }
			const Thing* at = nullptr;
			for (const Thing& t : r.world.things) { if (t.kind == ThingKind::Lookout && (!at || Dist2D(t.pos, r.g.stride.pos) > Dist2D(at->pos, r.g.stride.pos))) { at = &t; } }
			r.g.prog.shrines.clear(); r.g.prog.lookouts.clear(); r.g.prog.lookouts.insert(at->id);
			float far_ = 0.f;
			const Vec3 out = Norm(Flat(at->pos - r.g.stride.pos));
			for (float d = 1000.f; d < 120000.f; d += 100.f) { if (r.g.MapSeen(at->pos + out * d)) { far_ = d; } }
			return far_;
		};
		const std::pair<float, float> r{run(false), run(true)}; GREW(r, Stat::SurveyRange, "radius a lookout draws"); }
	{ // A stone holds a guard's mind for longer. A shout of any other kind does not.
		const auto run = [](bool have, bool stone)
		{
			Case c({}, have ? Stat::ToolTime : Stat::Count);
			const int id = c.Put(Foe::Slinger, 900.f, 0.f, false);
			c.in.seen = 0.f;
			c.d.noises.push_back({{900.f, 700.f, 0.f}, 1250.f, stone});
			float t = 0.f, from = 0.f;
			for (int i = 0; i < 2400; ++i) { c.Tick(1.f / 60.f); t += 1.f / 60.f; if (c.At(id).mind == Mind::Curious && c.At(id).idle > 0.f && from <= 0.f) { from = t; } if (from > 0.f && c.At(id).mind == Mind::Calm) { return t - from; } }
			return 0.f;
		};
		const std::pair<float, float> r{run(false, true), run(true, true)}, n{run(false, false), run(true, false)};
		GREW(r, Stat::ToolTime, "seconds a stone holds him"); CHECK(n.first > 0.f && std::fabs(n.first - n.second) < 0.05f); }
	{ // Strongboxes and garrisons give more salvage, and the note says the true number.
		const auto run = [](bool have, int& freed)
		{
			Rig r; Begin(r);
			if (have) { Give(r, Stat::SalvageYield); }
			size_t big = 0;
			for (size_t i = 0; i < r.world.outposts.size(); ++i) { if (r.world.outposts[i].size > r.world.outposts[big].size) { big = i; } }
			const Outpost& o = r.world.outposts[big];
			r.g.prog.keys.insert(o.id);
			r.Teleport(o.chest + Vec3(100.f, 0.f, 0.f)); r.Tick();
			for (Fighter& f : r.g.duel.foes) { f.act = Act::Dormant; }
			const int before = r.g.prog.wardrobe.salvage;
			for (int i = 0; i < 60 && r.g.prompt.verb != Verb::Open; ++i) { r.Tick(); for (Fighter& f : r.g.duel.foes) { f.act = Act::Dormant; } }
			Pad p; p.interact = true; r.Tick(p);
			const int box = r.g.prog.wardrobe.salvage - before;
			CHECKM(r.Said(NoteKind::Reward, std::to_string(box) + " salvage") == 1, "the note should say %d", box);
			// Then nobody is left to hold the place.
			for (Fighter& f : r.g.duel.foes) { f.keep = true; f.act = Act::Dead; f.hp = 0.f; }
			r.Run(8.f);
			CHECK(r.g.prog.freed.count(o.id) == 1);
			freed = r.g.prog.wardrobe.salvage - before - box;
			return box;
		};
		int f0 = 0, f1 = 0;
		const int a = run(false, f0), b = run(true, f1);
		const float m = Mul(Stat::SalvageYield);
		CHECKM(a > 0 && b > a && std::fabs(static_cast<float>(b) - static_cast<float>(a) * m) <= 0.51f, "a strongbox holds %d and %d, promised x%.2f", a, b, static_cast<double>(m));
		CHECKM(f0 > 0 && f1 > f0 && std::fabs(static_cast<float>(f1) - static_cast<float>(f0) * m) <= 0.51f, "a freed place leaves %d and %d", f0, f1); }
	{ // Mending: one winch of the old bridge, through the same key as any other thing.
		const auto run = [](bool have)
		{
			Rig r; Begin(r);
			if (have) { Give(r, Stat::RepairYield); }
			const QuestDef* d = nullptr;
			for (const QuestDef& q : r.g.quests.defs) { for (const QuestStep& s : q.steps) { for (const std::string& id : s.targets) { if (id == "winch-1") { d = &q; } } } }
			CHECK(d != nullptr);
			if (!d) { return 0; }
			r.g.quests.Start(d->id);
			for (int i = 0; i < 6 && r.g.quests.Current(d->id) && r.g.quests.Current(d->id)->goal != Goal::Use; ++i) { ++r.g.quests.State(d->id)->step; }
			const int before = r.g.prog.wardrobe.silver;
			CHECK(r.Touch("winch-1", Verb::Use));
			return r.g.prog.wardrobe.silver - before;
		};
		const int a = run(false), b = run(true);
		CHECKM(a == 30 && std::fabs(static_cast<float>(b) - 30.f * Mul(Stat::RepairYield)) <= 0.51f && b > a, "mending gives %d and %d silver", a, b); }
	{ // The blind spirit, called from twenty metres away.
		const auto run = [](bool have)
		{
			Rig r; Begin(r);
			if (have) { Give(r, Stat::RescueSpeed); }
			r.g.quests.Start("blind-spirit");
			r.g.quests.spirit = r.world.FindThing("blind-spirit")->pos; r.g.quests.spiritOut = true;
			const Vec3 from = r.g.quests.spirit;
			const Vec3 to = r.world.FindThing("shrine-cedar")->pos;
			r.g.quests.Whistle(from + Norm(Flat(to - from)) * 2000.f);
			for (int i = 0; i < 90; ++i) { r.g.quests.Tick(1.f / 60.f, r.g.stride.pos, false, false); }
			return Dist2D(from, r.g.quests.spirit);
		};
		const std::pair<float, float> r{run(false), run(true)}; GREW(r, Stat::RescueSpeed, "way a lost spirit walks"); }
}

int main()
{
	for (int i = static_cast<int>(Stat::MountedGuard); i < kStatCount; ++i) { std::printf(" x%.2f", static_cast<double>(Mul(static_cast<Stat>(i)))); }
	std::printf("  is what every node of each stat adds up to\n");
	Riding(); Elements(); Ranged(); Standing(); Outside();
	return Done("traits");
}
