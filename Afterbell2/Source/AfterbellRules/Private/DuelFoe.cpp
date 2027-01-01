// The other half of a fight: hit resolution, foes, the twelve bosses and their mechanics, projectiles and props.
#include "DuelDelta.h"
#include "RangedBoss.h"
#include "Reed.h"
#include "SignRun.h"

namespace ab
{
namespace
{
constexpr float kStep = 1.f / 120.f;

/** Which pair of the Regent's arms delivers each cut: upper, middle, lower. */
int ArmFor(const Move& m, int strike) { return m.strikes.size() >= 3 ? strike % 3 : 2; }
} // namespace

void Duel::Reset(uint32_t seed)
{
	foes.clear(); shots.clear(); later.clear(); props.clear(); allies.clear(); events.clear(); lodged.clear();
	foresight = Foresight(); fullRow = 0;
	boss = BossFight(); delta = DeltaFight(); arms = DeltaArms();
	reed = ReedFight(); reedArms = ReedArms();
	knack = Knack();
	hero = Hero(); cuts.clear(); resonant = tideSet = false; // an awakening does not outlive the game it began in
	rng = Rng(seed);
	clock = hitStop = fightT = carry = lag = lagBoss = 0.f;
	lockId = -1;
	want = Want::None;
	newShots.clear(); noises.clear(); heard.clear(); owed.clear();
	rangedWant = reloadWant = 0.f; striking = Weapon::Count; landing = -1; wasLoose = false; primes = 0; packed = Quiver();   // nor does a key that was pressed in it
	SignRun::Forget(*this, true);
	credit = 0u; brisk = false; wantOther = false;
}

Fighter* Duel::Find(int id)
{
	if (id <= 0) { return nullptr; }
	for (Fighter& f : foes) { if (f.id == id) { return &f; } }
	return nullptr;
}

int Duel::AddProp(PropKind k, const Vec3& pos, float radius, float height, float hp, float life, int order)
{
	Prop p;
	p.id = nextId++; p.kind = k; p.pos = pos; p.home = pos; p.radius = radius; p.height = height; p.hp = hp; p.life = life; p.order = order;
	props.push_back(p);
	return p.id;
}

int Duel::AddFoe(Foe kind, const Vec3& pos, float yaw, int encounter, float scale)
{
	const FoeDef& d = GetFoe(kind);
	Fighter f;
	f.id = nextId++; f.encounter = encounter; f.kind = kind; f.pos = f.home = pos; f.yaw = yaw;
	f.radius = d.radius; f.height = d.height; f.maxHp = f.hp = d.health * scale; f.maxGuard = f.guard = d.guard * scale;
	f.hitScale = 1.f + (scale - 1.f) * 0.5f; f.light = d.light; f.elite = d.elite; f.hidden = d.hidden;
	f.cool = rng.R(0.6f, 1.6f); f.strafe = rng.P(0.5f) ? 1.f : -1.f;
	foes.push_back(f);
	return f.id;
}

void Duel::ClearFoes(int encounter)
{
	for (size_t i = foes.size(); i-- > 0;)
	{
		if (encounter == kEveryone || foes[i].encounter == encounter) { foes.erase(foes.begin() + static_cast<std::ptrdiff_t>(i)); }
	}
}

void Duel::Remove(int id) { foes.erase(std::remove_if(foes.begin(), foes.end(), [id](const Fighter& f) { return f.id == id; }), foes.end()); }

void Duel::Rest()
{
	if (!book) { return; }
	hero.hp = hero.MaxHp(*book);
	hero.guard = hero.MaxGuard(*book);
	hero.heals = Tune().healCharges;
	hero.fear = 0;
	hero.lastCrossingUsed = false;
	hero.stored = 0.f;
	knack = Knack();
	for (float& c : hero.artCool) { c = 0.f; }
	SignRun::Forget(*this, false);
	if (hero.act == Act::Dead) { HeroEnter(Act::Free, 0.f); }
}

int Duel::StartBoss(Boss b, const Vec3& pos, float yaw, const Vec3& centre, float arena, bool rematch, float scale)
{
	EndBoss();
	FarShot::Clear(*this);      // nothing loosed before it counts in it
	packed = *quiver;
	const BossDef& d = GetBoss(b);
	Fighter f;
	f.id = nextId++; f.encounter = -2; f.kind = Foe::Boss; f.boss = b; f.pos = f.home = pos; f.yaw = yaw;
	f.radius = d.radius; f.height = d.height; f.maxHp = f.hp = d.health * scale * Tune().bossHealth; f.maxGuard = f.guard = d.guard * scale * Tune().bossPosture;
	f.hitScale = 1.f + (scale - 1.f) * 0.4f; f.giant = d.giant; f.elite = true; f.aware = true; f.cool = 1.6f;
	boss = BossFight();
	boss.id = b; boss.fighter = f.id; boss.centre = centre; boss.radius = arena; boss.rematch = rematch;
	const int id = f.id;
	foes.push_back(f);

	const auto ring = [&](PropKind k, int n, float r, float radius, float height, float hp, float offset)
	{
		for (int i = 0; i < n; ++i)
		{
			const float a = offset + 360.f * static_cast<float>(i) / static_cast<float>(n);
			Vec3 p = centre + YawDir(a) * r;
			AddProp(k, p, radius, height, hp, 1e9f, i);
			props.back().yaw = a;
		}
	};
	switch (b)
	{
	case Boss::SilkWidow: ring(PropKind::WebAnchor, 4, arena * 0.62f, 55.f, 220.f, 40.f, 45.f); boss.hanging = true; break;
	case Boss::AntlerKing: ring(PropKind::DeadTree, 5, arena * 0.66f, 85.f, 700.f, 1.f, 20.f); break;
	case Boss::KeelEater: ring(PropKind::ChainLink, 3, arena * 0.42f, 70.f, 200.f, 70.f, 60.f); boss.chained = true; break;
	case Boss::KilnSaint: ring(PropKind::Vent, 3, arena * 0.60f, 80.f, 180.f, 40.f, 90.f); break;
	case Boss::GateSculptor: ring(PropKind::Slab, 4, arena * 0.50f, 190.f, 60.f, 1.f, 0.f); break;
	case Boss::MuteChoir:
		for (int i = 0; i < 4; ++i)
		{
			const int sid = AddFoe(Foe::Singer, centre + YawDir(45.f + 90.f * static_cast<float>(i)) * (arena * 0.36f), 225.f + 90.f * static_cast<float>(i), -2, scale);
			Find(sid)->mvIndex = i;
		}
		break;
	default: FarB::Start(*this, arena); break;
	}
	for (int i = 3; i > 0; --i) { std::swap(boss.order[i], boss.order[rng.I(i + 1)]); }
	ReedStart();
	Emit(Ev::FightStart, pos, {}, static_cast<int>(b), rematch ? 1 : 0, 0.f, d.name);
	return id;
}

void Duel::EndBoss()
{
	if (!boss.Active()) { return; }
	ClearFoes();
	for (Prop& p : props) { if (p.kind <= PropKind::Slab || ReedProps(p.kind)) { p.life = 0.f; } }
	FarB::Leave(*this, 0.f);
	boss = BossFight(); reed = ReedFight();
	StandDown();
	Refund(*quiver);
}

void Duel::FoeEnter(Fighter& f, Act a, float hold)
{
	if (f.act == Act::Dead) { return; }
	f.act = a; f.t = 0.f; f.hold = hold; f.mv = nullptr;
	if (a == Act::Attack) { f.opened = 0.f; }
}

void Duel::ExposeBoss(Fighter& f, float seconds, const char* why)
{
	FoeEnter(f, Act::Exposed, seconds);
	boss.line = why; boss.lineT = 2.6f;
	Emit(Ev::Expose, f.pos, {}, f.id, 0, seconds, why);
}

void Duel::RegentArm(int arm, float amount, Fighter& f)
{
	if (arm < 0 || arm > 2 || boss.arm[arm] <= 0.f) { return; }
	boss.arm[arm] -= amount;
	Emit(Ev::PropHit, f.pos + Vec3(0.f, 0.f, 160.f + 110.f * static_cast<float>(2 - arm)), {}, arm, 0, boss.arm[arm], "arm");
	if (boss.arm[arm] > 0.f) { return; }
	boss.arm[arm] = 0.f;
	Emit(Ev::PropBroken, f.pos, {}, arm, 0, 0.f, "arm");
	const bool all = boss.arm[0] <= 0.f && boss.arm[1] <= 0.f && boss.arm[2] <= 0.f;
	ExposeBoss(f, all ? 5.0f : 2.0f, all ? "All six arms are down" : "A pair of arms breaks");
}

bool Duel::Clear(const Vec3& a, const Vec3& b) const { return WallBetween(a, b) < 0 && (!probe || !probe->Ray(a, b).hit); }

bool Duel::Touch(const Strike& s, const Vec3& from, float yaw, float p0, float p1, float reachMul, const Vec3& pos, float radius, float height) const
{
	if (pos.z > from.z + s.z1 || pos.z + height < from.z + s.z0) { return false; }
	const Vec3 to = Flat(pos - from);
	const float d = Len2D(to);
	const float reach = s.reach * reachMul;
	switch (s.shape)
	{
	case Shape::Arc:
	{
		if (d - radius > reach || d + radius < s.inner) { return false; }
		const float ext = d > radius ? std::asin(Clamp01(radius / d)) / kDeg : 180.f;
		const float a = Lerp(s.a0, s.a1, p0), b = Lerp(s.a0, s.a1, p1);
		const float lo = std::min(a, b) - ext, hi = std::max(a, b) + ext;
		const float rel = Wrap180(DirYaw(to) - yaw);
		return (rel >= lo && rel <= hi) || (rel + 360.f >= lo && rel + 360.f <= hi) || (rel - 360.f >= lo && rel - 360.f <= hi);
	}
	case Shape::Thrust:
	{
		const float ahead = Dot(to, YawDir(yaw)), side = std::fabs(Dot(to, YawRight(yaw)));
		return ahead > -radius && ahead - radius < reach * Lerp(0.55f, 1.f, p1) && side < s.width + radius;
	}
	case Shape::Ring:
	{
		const float r = Lerp(s.inner, reach, p1), r0 = Lerp(s.inner, reach, p0);
		return d + radius > r0 - s.width && d - radius < r;
	}
	case Shape::Disc: return Dist2D(pos, from + YawDir(yaw) * s.a0) < reach + radius;
	default: return false;
	}
}

bool Duel::StrikeProp(Prop& p, const Strike& s, const Vec3& from, float yaw, uint32_t serial, float p0, float p1, float reachMul)
{
	if (p.kind == PropKind::Basket) { return ReedProp(p, s, from, yaw, serial, p0, p1, reachMul); }
	const bool target = p.kind == PropKind::WebAnchor || p.kind == PropKind::OilJar || ((p.kind == PropKind::ChainLink || p.kind == PropKind::Vent) && p.open) || FarB::Target(*this, p, from);
	if (!target || p.lastHit == serial || !Touch(s, from, yaw, p0, p1, reachMul, p.pos, p.radius, p.height)) { return false; }
	p.lastHit = serial;
	p.hp -= s.damage;
	Emit(Ev::PropHit, p.pos + Vec3(0.f, 0.f, 100.f), {}, p.id, static_cast<int>(p.kind), p.hp);
	hitStop = std::max(hitStop, 0.03f);
	if (p.kind == PropKind::OilJar) { p.alive = false; p.life = 0.f; Emit(Ev::PropBroken, p.pos, {}, p.id, static_cast<int>(p.kind)); Oil(p.pos, 320.f); return true; }
	Fighter* f = Find(boss.fighter);
	if (p.hp > 0.f || !f) { return true; }
	Emit(Ev::PropBroken, p.pos, {}, p.id, static_cast<int>(p.kind));
	if (FarB::Broken(*this, p, *f)) { return true; }
	if (p.kind == PropKind::Vent)
	{
		p.open = false; p.t = 13.f; p.hp = 40.f;
		boss.heat = std::max(0.f, boss.heat - 32.f);
		bool any = false;
		for (const Prop& q : props) { any = any || (q.kind == PropKind::Vent && q.open); }
		if (!any) { boss.heat = 0.f; ExposeBoss(*f, 4.2f, "The forge goes cold"); }
		return true;
	}
	p.alive = false;
	int left = 0;
	for (const Prop& q : props) { left += q.kind == p.kind && q.alive ? 1 : 0; }
	if (left == 0)
	{
		if (p.kind == PropKind::WebAnchor) { boss.hanging = false; boss.timer = 0.f; ExposeBoss(*f, 4.5f, "Her web gives way"); }
		if (p.kind == PropKind::ChainLink) { boss.chained = false; boss.timer = 0.f; ExposeBoss(*f, 6.0f, "The chain breaks and it beaches"); }
	}
	return true;
}

bool Duel::HurtFoe(Fighter& f, const Strike& s, const Vec3& from, uint32_t serial, int window, bool echo, float dmgMul, float guardMul, bool clean)
{
	const uint64_t key = (static_cast<uint64_t>(serial) << 6) | static_cast<uint64_t>(window & 63);
	if (!f.Alive() || std::find(f.hitBy.begin(), f.hitBy.end(), key) != f.hitBy.end()) { return false; }
	f.hitBy.push_back(key);
	if (f.hitBy.size() > 48) { f.hitBy.erase(f.hitBy.begin(), f.hitBy.begin() + 16); }
	const bool cold = !f.aware && !f.IsBoss() && f.kind != Foe::Dummy;
	Rouse(f);
	f.lost = 0.f; f.lead = hero.pos; f.errand = false;
	noises.push_back({f.pos, 1000.f});
	fightT = 5.f;

	const bool heavy = (s.flags & SF_Heavy) != 0, art = (s.flags & SF_Spirit) != 0;
	float dmg = s.damage * dmgMul;
	if (echo) { dmg *= Mul(Stat::EchoDamage); }
	else if (!art) { dmg *= heavy ? Mul(Stat::HeavyDamage) : Mul(Stat::LightDamage); }
	float g = s.guard * guardMul * (echo ? Mul(Stat::EchoGuardDamage) : Mul(Stat::GuardDamage));
	dmg *= 1.f - 0.04f * static_cast<float>(hero.fear);
	if (f.split > 0.f) { dmg *= 1.2f; }
	if (f.Open()) { dmg *= 1.4f; }
	if (f.act == Act::Reload) { dmg *= kReloadHurt; }
	if (shotsOnly && striking == Weapon::Count) { dmg *= 0.05f; g *= 0.05f; }
	const Vec3 dir = Norm(Flat(f.pos - from));
	const float side = std::fabs(Wrap180(DirYaw(from - f.pos) - f.yaw));
	const bool front = !ReedBare(f, s) && side < 70.f && f.id != hero.riposte;     // a parry has thrown his shield aside
	bool deflect = false;
	const char* why = "";

	if (f.kind == Foe::Copy)
	{
		f.hp = 0.f;
		Emit(Ev::CopyBurst, f.pos, dir, f.id);
		if (Dist(hero.pos, f.pos) < 420.f && hero.invuln <= 0.f) { hero.fear = std::min(hero.fear + 1, 5); hero.hp = std::max(1.f, hero.hp - 5.f); Emit(Ev::Fear, hero.pos, {}, hero.fear); }
		Kill(f, false);
		return true;
	}
	if (f.kind == Foe::Singer)
	{
		// The hymn breaks when all four are struck while breathing in, in the order they breathe.
		const bool right = boss.Active() && boss.order[boss.breath % 4] == f.mvIndex && f.act == Act::Charge;
		if (right && f.hold > 0.f)
		{
			f.hold = 0.f;
			++boss.struck;
			Emit(Ev::PropBroken, f.pos, {}, f.id, 0, static_cast<float>(boss.struck), "singer");
			if (boss.struck >= 4)
			{
				boss.struck = 0;
				boss.timer = -9.5f;
				for (int i = 3; i > 0; --i) { std::swap(boss.order[i], boss.order[rng.I(i + 1)]); }
				if (Fighter* b = Find(boss.fighter)) { ExposeBoss(*b, 8.5f, "The hymn breaks"); }
				Emit(Ev::HymnBreak, f.pos);
			}
		}
		else { Emit(Ev::Block, f.pos + Vec3(0.f, 0.f, 130.f), dir, f.id, 1); }
		return right;
	}
	if (f.kind == Foe::Dummy) { f.hp = f.maxHp; f.guard = f.maxGuard; }
	if (f.kind == Foe::Bulwark && front && !heavy && !f.Open() && !echo && !PastShield()) { dmg *= 0.35f; deflect = true; }
	if (f.IsBoss() && !f.Open())
	{
		switch (f.boss)
		{
		case Boss::SilkWidow: if (boss.hanging) { dmg *= 0.35f; g *= 0.5f; why = "She hangs from her web"; } break;
		case Boss::KeelEater: if (boss.chained) { dmg *= 0.45f; why = "The chain holds it"; } break;
		case Boss::SnowMarshal: if (front) { dmg *= 0.10f; g *= 0.6f; deflect = true; why = "The shield turns it"; } else { dmg *= 1.25f; } break;
		case Boss::MuteChoir: dmg *= 0.12f; g *= 0.3f; why = "The hymn protects him"; break;
		case Boss::GateSculptor: dmg *= f.act == Act::Reel ? 1.3f : 0.30f; if (f.act != Act::Reel) { why = "Wait for the hammer to stick"; } break;
		case Boss::MothOracle:
		{
			int copies = 0;
			for (Fighter& c : foes) { if (c.kind == Foe::Copy && c.Alive()) { ++copies; } }
			if (copies > 0)
			{
				for (Fighter& c : foes) { if (c.kind == Foe::Copy && c.Alive()) { Emit(Ev::CopyBurst, c.pos, {}, c.id, 1); c.act = Act::Dead; c.t = 0.f; } }
				ExposeBoss(f, 3.4f, "The true shadow is found");
			}
			break;
		}
		case Boss::GlassDancer:
			if (f.reveal <= 0.f) { f.reveal = 4.5f; dmg *= 1.5f; ExposeBoss(f, 1.5f, "Her steps are found"); }
			break;
		case Boss::PorcelainRegent:
		{
			int pair = 2;
			while (pair > 0 && boss.arm[pair] <= 0.f) { --pair; }
			const bool sweep = heavy && s.shape == Shape::Arc;
			RegentArm(pair, sweep ? 0.50f : (heavy ? 0.20f : 0.04f), f);
			break;
		}
		default: dmg *= FarB::Ward(*this, f, from, g, deflect, why); break;
		}
	}
	ReedBite(f, s, echo, dmg, g, deflect, why);
	FarShot::Turned(*this, f, dmg, g, deflect, why);
	if (!echo && !art && hero.infuse > 0.f && striking == Weapon::Count)
	{
		// The last cast stays on the blade for a few seconds. After Double Current so does the one before it, for one hit.
		Edge(hero.infused, f, dmg, g);
		Edge(knack.second, f, dmg, g);
	}
	if (gear && !art)
	{
		dmg *= gear->Bite(striking == Weapon::Count ? hero.Current() : striking) * (1.f + Perk(heavy ? PerkKind::HeavyHand : PerkKind::KeenLight));
		if (f.Open()) { dmg *= 1.f + Perk(PerkKind::Openings); }
		if (side > 110.f) { dmg *= 1.f + Perk(PerkKind::Unseen); }
		if (cold) { dmg *= 1.f + Perk(PerkKind::Opener); }
		if (!echo) { g *= 1.f + Perk(PerkKind::Sunder); }
		dmg *= OldBite(f, echo);
	}
	if (hero.dive > 0.f && plunging) { dmg *= 1.5f; }
	const float before = f.hp;
	f.hp -= dmg;
	f.guard = f.Open() ? f.guard : f.guard - g;
	if (hero.custom.id[0] == 'l' && hero.custom.id[1] == 'a' && hero.act == Act::Attack && !echo && heavy && f.split <= 0.f) { f.split = 6.f; f.guard -= g; }
	if (f.hidden && f.boss != Boss::GlassDancer) { f.reveal = std::max(f.reveal, 5.f); }
	if (f.act == Act::Dormant) { FoeEnter(f, Act::Free, 0.f); }

	// Counterpoint: a heavy and an echo landing together shake the target harder.
	if (echo) { echoHitFoe = f.id; sinceEchoHit = 0.f; }
	if (Has(Ability::Counterpoint) && ((echo && heavyHitFoe == f.id && sinceHeavyHit < 0.18f) || (heavy && !echo && echoHitFoe == f.id && sinceEchoHit < 0.18f))) { f.guard -= 30.f; Emit(Ev::GuardBreak, f.pos, dir, f.id, 1); }

	if (!echo && !art) { React(f, heavy); if (striking == Weapon::Count) { BladeSkills(f, heavy); } }
	hitStop = std::max(hitStop, echo ? 0.02f : (heavy ? Tune().hitStopHeavy : Tune().hitStopLight));
	Emit(deflect ? Ev::Block : Ev::Hit, Mix(from, f.pos, 0.75f) + Vec3(0.f, 0.f, std::min(120.f, f.height * 0.5f)), dir, f.id, (heavy ? 1 : 0) | (echo ? 2 : 0) | (clean ? 4 : 0), before - f.hp, why);
	if (*why && !f.Open() && boss.lineT <= 0.f) { boss.line = why; boss.lineT = 1.2f; }
	ReedLanded(f, s, dir, serial, echo);
	if (!f.giant && !f.IsBoss()) { f.push = dir * s.push * (f.light ? 2.4f : 1.0f) * (art ? 1.f : 1.f + Perk(PerkKind::Shove)); }

	if (f.hp <= 0.f) { Kill(f, (s.flags & SF_Finisher) != 0 && heavy); return true; }
	if (f.guard <= 0.f && !f.Open())
	{
		f.guard = 0.f;
		if (f.IsBoss()) { ExposeBoss(f, 2.8f, "Posture broken"); }
		else { FoeEnter(f, Act::GuardBroken, 1.5f); }
		Emit(Ev::GuardBreak, f.pos, dir, f.id);
		Broke(f);
		return !deflect;
	}
	if (!f.IsBoss() && !f.elite && f.act != Act::Reel && f.act != Act::GuardBroken && f.act != Act::Suspended)
	{
		if ((s.flags & SF_Launch) && f.light) { FoeEnter(f, Act::Lifted, 1.0f); f.push = dir * 60.f + Vec3(0.f, 0.f, 760.f); }
		else if (f.act == Act::Lifted) { f.t = std::min(f.t, 0.45f); f.push = dir * 40.f + Vec3(0.f, 0.f, 260.f); }
		else if (f.act != Act::Attack || heavy || (f.mv && f.mv->cue == Cue::Chant) || f.t < f.mv->FirstHit() * 0.6f) { FoeEnter(f, Act::Stagger, heavy ? 0.55f : 0.30f); }
	}
	return !deflect;
}

void Duel::Kill(Fighter& f, bool finisher)
{
	const bool marked = f.mark > 0.f;
	f.hp = 0.f;
	f.act = Act::Dead;
	f.t = 0.f;
	f.mv = nullptr;
	f.vel = {};
	f.errand = false;
	f.keep = f.keep || f.role != Role::None;
	if (f.kind == Foe::Copy) { return; }
	HealUp(Perk(PerkKind::KillHeal));
	OldKill(f);
	if (finisher && Can(PerkKind::Flow)) { hero.flow = Perk(PerkKind::Flow); }
	if (marked && hero.Awake(Weapon::Refrain) && Has(Ability::LongRest) && !longRest) { longRest = true; hero.awake += 2.f; }
	if (finisher)
	{
		Emit(Ev::MasteryKill, f.pos, {}, static_cast<int>(hero.Current()));
		if (ModValue(ModEffect::ChargeOnKill, 0.f) > 0.f) { GainCharge(1); }
		HealUp(ModValue(ModEffect::HealOnKill, 0.f));
	}
	if (hero.act != Act::Slay) { SignRun::Kill(*this, f, finisher, Way::None, false); }
	if (f.IsBoss())
	{
		const int b = static_cast<int>(f.boss);
		const bool again = boss.rematch;
		for (Fighter& c : foes) { if (c.kind == Foe::Copy || c.kind == Foe::Singer) { c.act = Act::Dead; c.t = 0.f; } }
		for (Prop& p : props) { if (p.kind <= PropKind::Slab || ReedProps(p.kind)) { p.life = std::min(p.life, 1.5f); } }
		FarB::Leave(*this, 1.5f);
		FarShot::Clear(*this);
		EndAwaken(false);
		boss = BossFight(); reed = ReedFight();
		SignRun::Forget(*this, false);
		hitStop = 0.35f;
		Emit(Ev::BossDown, f.pos, {}, b, again ? 1 : 0, 0.f, GetBoss(f.boss).name);
		return;
	}
	Emit(Ev::Kill, f.pos, {}, f.id, static_cast<int>(f.kind), static_cast<float>(GetFoe(f.kind).xp));
}

void Duel::FoeBegin(Fighter& f, const Move& m, int index)
{
	FoeEnter(f, Act::Attack, m.total);
	f.mv = &m;
	f.mvIndex = index;
	f.serial = nextSerial++;
	f.evaded = f.struckTree = f.missedCharge = false;
	if (f.hidden && f.boss != Boss::GlassDancer) { f.reveal = std::max(f.reveal, 4.f); }
	Emit(m.Unblockable() ? Ev::Unblockable : Ev::Telegraph, f.pos + Vec3(0.f, 0.f, f.height * 0.8f), YawDir(f.yaw), f.id, static_cast<int>(m.cue), m.FirstHit(), m.id);
}

void Duel::Fire(const Strike& s, const Vec3& from, float yaw, float pitch, bool heroSide, int id, uint32_t serial, bool echo, float mul)
{
	for (int i = 0; i < s.shots; ++i)
	{
		const float off = s.shots > 1 ? (static_cast<float>(i) - static_cast<float>(s.shots - 1) * 0.5f) * s.spread : 0.f;
		Shot p;
		p.id = nextId++; p.hero = heroSide; p.spirit = (s.flags & SF_Spirit) != 0; p.heavy = (s.flags & SF_Heavy) != 0; p.finisher = (s.flags & SF_Finisher) != 0; p.echo = echo;
		p.pos = from;
		const Vec3 d = YawDir(yaw + off);
		p.vel = (d * std::cos(pitch * kDeg) + Vec3(0.f, 0.f, std::sin(pitch * kDeg))) * s.speed;
		p.life = std::min(s.reach > 1.f ? s.reach / std::max(s.speed, 1.f) : 2.5f, 3.f);
		p.damage = s.damage * mul; p.guard = s.guard; p.push = s.push; p.from = id; p.serial = heroSide ? nextSerial++ : serial; p.flags = s.flags;
		p.radius = p.spirit ? 26.f : 16.f;
		if (heroSide && !p.spirit)
		{
			// What she has learned gets a shot there sooner and no further. What her weapon does makes it fly on.
			p.vel = p.vel * (Mul(Stat::ShotSpeed) * (1.f + Perk(PerkKind::FastShot))); p.life /= Mul(Stat::ShotSpeed);
			p.damage *= 1.f + Perk(PerkKind::KeenShot); p.guard = RangedGuard(p.guard) * (1.f + Perk(PerkKind::ShotGuard));
			p.pierce += static_cast<int>(Perk(PerkKind::Pierce));
		}
		// A cord with a stone at each end, for the legs of a horse.
		if (!heroSide && saddled && !p.spirit && Find(id) && Find(id)->kind == Foe::Slinger) { p.tether = true; p.damage *= 0.6f; }
		shots.push_back(p);
	}
}

void Duel::FoeStrikes(Fighter& f, float t0, float t1)
{
	const Move& m = *f.mv;
	for (size_t i = 0; i < m.strikes.size(); ++i)
	{
		const Strike& base = m.strikes[i];
		if (t1 < base.t0 || t0 > base.t1) { continue; }
		const int arm = ArmFor(m, static_cast<int>(i));
		if (f.boss == Boss::PorcelainRegent && base.shape == Shape::Arc && boss.arm[arm] <= 0.f) { continue; } // broken arms cannot cut
		if (FarB::Strikes(*this, f, base, t0, t1)) { continue; }
		Strike s = base;
		s.damage *= f.hitScale;
		if (WallTakes(f, s, t0, t1)) { Mark((static_cast<uint64_t>(f.serial) << 6) | static_cast<uint64_t>(i)); }
		if (s.shape == Shape::Shot)
		{
			if (t0 > s.t0 || t1 <= s.t0 || ReedShoot(f, s)) { continue; }   // once, also when a step ends exactly on it
			// A musket is fired from the shoulder and ends well in front of him.
			const bool gun = f.kind == Foe::Musketeer;
			const Vec3 muzzle = f.pos + Vec3(0.f, 0.f, f.height * (gun ? 0.80f : 0.62f)) + YawDir(f.yaw) * (f.radius + (gun ? 58.f : 20.f));
			const Vec3 aim = hero.pos + Vec3(0.f, 0.f, 95.f) + hero.vel * (Dist(hero.pos, f.pos) / std::max(s.speed, 1.f) * 0.35f) + FarShot::Lead(*this, f, s.speed) - muzzle;
			Fire(s, muzzle, DirYaw(aim), std::atan2(aim.z, Len2D(aim)) / kDeg, false, f.id, f.serial);
			if (gun)
			{
				f.spent = true;
				noises.push_back({f.pos, 4200.f, false, true});
				Emit(Ev::Report, muzzle, Norm(aim), -1, 0, 4200.f);
			}
			continue;
		}
		const float span = std::max(s.t1 - s.t0, 0.001f);
		const float p0 = Clamp01((t0 - s.t0) / span), p1 = Clamp01((t1 - s.t0) / span);
		const uint64_t key = (static_cast<uint64_t>(f.serial) << 6) | static_cast<uint64_t>(i);
		if (Struck(key)) { continue; }
		// One that only cuts the place he has just left would have landed too.
		const bool here = Touch(s, f.pos, f.yaw, p0, p1, 1.f, hero.pos, hero.radius, hero.height);
		if (!here && !(Ghosting() && Touch(s, f.pos, f.yaw, p0, p1, 1.f, hero.left, hero.radius, hero.height))) { continue; }
		const Vec3 at = here ? hero.pos : hero.left;
		if ((s.flags & SF_Low) && s.shape == Shape::Ring && Dist2D(at, f.pos) > Lerp(s.inner, s.reach, p1) + hero.radius) { continue; }
		if (s.shape == Shape::Ring && WallBetween(f.pos + Vec3(0.f, 0.f, 40.f), at + Vec3(0.f, 0.f, 40.f)) >= 0) { continue; }
		if (s.shape != Shape::Ring && !Clear(f.pos + Vec3(0.f, 0.f, std::min(130.f, f.height * 0.5f)), at + Vec3(0.f, 0.f, 110.f))) { continue; }
		Mark(key);
		parryArm = arm;
		blowNow = key;
		Land(s, f.pos, &f, nullptr);
		blowNow = 0;
		if (f.act != Act::Attack || !f.mv) { return; }
	}
	for (Ally& a : allies)
	{
		for (const Strike& s : m.strikes)
		{
			const uint64_t key = (static_cast<uint64_t>(f.serial) << 6) | static_cast<uint64_t>(&s - m.strikes.data());
			if (a.hitBy == key || s.shape == Shape::Shot || t1 < s.t0 || t0 > s.t0 || a.hp <= 0.f || !Touch(s, f.pos, f.yaw, 0.f, 1.f, 1.f, a.pos, 35.f, 170.f)) { continue; }
			if (Has(Ability::Shelter) && hero.act == Act::Guard && Dist(a.pos, hero.pos) < 260.f && !(s.flags & SF_Unblockable))
			{
				hero.guard = std::max(1.f, hero.guard - s.guard * 0.6f / Mul(Stat::AllyGuard));
				Emit(Ev::Block, a.pos, {}, f.id, 2);
			}
			else { a.hitBy = key; a.hp -= a.soft * s.damage / Mul(Stat::AllyGuard); if (a.hunted) { Emit(Ev::PropHit, a.pos + Vec3(0.f, 0.f, 110.f), {}, f.id, 0, s.damage, "ally"); } }
		}
	}
}

void Duel::FoeTick(Fighter& f, float dt)
{
	f.mark = std::max(0.f, f.mark - dt); f.split = std::max(0.f, f.split - dt); f.reveal = std::max(0.f, f.reveal - dt);
	f.sinceParried += dt; f.opened = std::max(0.f, f.opened - dt); f.cool -= dt;
	const float t0 = f.t;
	f.t += dt;
	f.push = f.push * std::exp(-6.f * dt);
	if (f.act == Act::Lifted) { f.push.z -= 1500.f * dt; }
	f.vel = {};
	if (f.act == Act::Dead || f.act == Act::Dormant || f.act == Act::Held) { if (f.act == Act::Held && f.t > f.hold) { FoeEnter(f, Act::Free, 0.f); } return; }
	f.wet = std::max(0.f, f.wet - dt); f.chill = std::max(0.f, f.chill - dt); f.react = std::max(0.f, f.react - dt);
	if (f.burn > 0.f)
	{
		const float b = f.burn;
		f.burn = f.wet > 0.f && f.wet < 5.5f ? f.burn - dt : f.burn - dt * (f.wet > 0.f ? 3.f : 1.f);
		if (std::floor(b * 2.f) != std::floor(f.burn * 2.f))
		{
			f.hp -= f.IsBoss() ? 1.6f : 2.4f;
			Emit(Ev::Burn, f.pos + Vec3(0.f, 0.f, f.height * 0.5f), {}, f.id);
			if (f.kind == Foe::Dummy) { f.hp = f.maxHp; }
			if (f.hp <= 0.f) { Kill(f, false); return; }
		}
	}

	const FoeDef* d = f.IsBoss() ? nullptr : &GetFoe(f.kind);
	const Vec3 to = Flat(hero.pos - f.pos);
	const float dist = Len2D(to);
	if (f.kind == Foe::Singer || f.kind == Foe::Dummy) { if (f.act != Act::Charge) { f.act = Act::Free; } return; }

	// Decoys pull lesser foes away until one of them strikes it.
	Vec3 want3 = to;
	float wantDist = dist;
	for (Prop& p : props)
	{
		if (p.kind == PropKind::Decoy && p.alive && f.light && (p.order == 0 || p.order == 1) && Dist(p.pos, f.pos) < 900.f) { want3 = Flat(p.pos - f.pos); wantDist = Len2D(want3); }
	}
	const bool fooled = Fooled(f, want3, wantDist);

	ReedAim(f, want3, wantDist);

	// Somebody who is led along a road is easier prey than Ren, if he is nearer.
	bool prey = false;
	for (const Ally& a : allies) { if (a.hunted && a.hp > 0.f && !f.IsBoss() && Dist(a.pos, f.pos) < std::min(wantDist, a.scent)) { want3 = Flat(a.pos - f.pos); wantDist = Len2D(want3); prey = true; } }

	switch (f.act)
	{
	case Act::Attack:
	{
		const Move& m = *f.mv;
		const bool charge = m.clip == Clip::Charge && m.total > 2.f;
		const float first = m.FirstHit();
		if (f.t < first - 0.10f) { f.yaw += Clamp(Wrap180(DirYaw(want3) - f.yaw), -m.turn * dt, m.turn * dt); f.chargeYaw = f.yaw; }
		if (f.t < first && f.kind == Foe::Musketeer) { const Vec3 up = hero.pos - f.pos; f.lift = std::atan2(up.z - 40.f, std::max(Len2D(up), 60.f)) / kDeg; }
		if (charge && f.t >= first && f.t <= m.strikes[0].t1)
		{
			f.vel = YawDir(f.chargeYaw) * (f.IsBoss() ? 1250.f : 800.f);
			for (Prop& p : props)
			{
				if (p.kind != PropKind::DeadTree || !p.alive || Dist2D(p.pos, f.pos) > p.radius + f.radius + 20.f) { continue; }
				p.alive = false; p.life = 4.f;
				Emit(Ev::PropBroken, p.pos, {}, p.id, static_cast<int>(p.kind));
				f.hp -= f.maxHp * 0.07f;
				Emit(Ev::Hit, f.pos, {}, f.id, 1, f.maxHp * 0.07f, "tree");
				if (f.hp <= 0.f) { Kill(f, false); return; }
				ExposeBoss(f, 5.0f, "The dead tree holds his crown");
				return;
			}
			if (Dist2D(f.pos, boss.centre) > boss.radius * 0.97f && Dot(f.pos - boss.centre, f.vel) > 0.f && f.IsBoss()) { f.vel = {}; f.t = std::max(f.t, m.strikes[0].t1); }
		}
		else if (m.lunge != 0.f && f.t < m.LastHit() && f.t > first * 0.45f)
		{
			float speed = m.lunge / std::max(m.LastHit() - first * 0.45f, 0.1f);
			if (speed > 0.f && dist < f.radius + hero.radius + 60.f) { speed = 0.f; }
			f.vel = YawDir(f.yaw) * speed;
		}
		if (!charge && f.t < m.LastHit()) { f.vel += FarShot::Follow(*this, f); }
		if (m.clip == Clip::Charge && Ram(f, dt)) { return; }
		if (wantDist < dist - 1.f && t0 < first && f.t >= first)
		{
			for (Prop& p : props) { if (p.kind == PropKind::Decoy && p.alive && p.order < 2 && Dist(p.pos, f.pos) < 320.f) { p.life = 0.f; Emit(Ev::PropBroken, p.pos, {}, p.id, static_cast<int>(p.kind)); } }
		}
		Glints(f);
		FoeStrikes(f, t0, f.t);
		if (f.act != Act::Attack) { return; }
		// Past half health the Bellkeeper's halo cracks and his last cut rings twice. The Ferryman borrows it.
		if (f.IsBoss() && t0 < m.LastHit() && f.t >= m.LastHit() && ((f.boss == Boss::Bellkeeper && boss.phase >= 1) || (f.boss == Boss::LastFerryman && boss.phase >= 2)))
		{
			const Strike& s = m.strikes.back();
			if (s.shape == Shape::Arc || s.shape == Shape::Thrust)
			{
				Later l;
				l.t = 0.6f; l.from = f.id; l.pos = f.pos; l.yaw = f.yaw; l.strike = s; l.strike.damage *= f.hitScale; l.clip = m.clip; l.serial = nextSerial++; l.tag = "bell_echo";
				later.push_back(l);
				Emit(Ev::EchoSpawn, f.pos, YawDir(f.yaw), f.id, 1, 0.6f);
			}
		}
		if (f.t >= m.total)
		{
			const bool wasCharge = charge, missed = f.evaded || dist > 260.f;
			const int stuck = f.boss == Boss::GateSculptor && (m.clip == Clip::HeavyDown) ? 1 : 0;
			f.cool = (f.IsBoss() ? GetBoss(f.boss).pause * Tune().bossPause * (boss.phase > 0 ? 0.78f : 1.f) : d->pause) * rng.R(0.75f, 1.25f);
			FoeEnter(f, Act::Free, 0.f);
			++boss.since;
			if (f.boss == Boss::SnowMarshal && wasCharge && missed) { ExposeBoss(f, 3.0f, "His flank is open"); }
			else if (stuck) { FoeEnter(f, Act::Reel, 3.0f); boss.line = "The hammer sticks"; boss.lineT = 2.6f; Emit(Ev::Expose, f.pos, {}, f.id, 0, 3.0f, boss.line); }
			else if (FarB::Finish(*this, f, m)) {}
			else if (f.boss == Boss::KeelEater && boss.since % 3 == 0) { FoeEnter(f, Act::Reel, 3.6f); boss.line = "It rests on the chain"; boss.lineT = 2.6f; Emit(Ev::Expose, f.pos, {}, f.id, 0, 3.6f, boss.line); }
			else { ReedAfter(f, m); }
			if (!f.IsBoss()) { tokens = std::max(0, tokens - 1); }
		}
		return;
	}
	case Act::Free: break;
	case Act::Suspended: if (f.t >= f.hold) { FoeEnter(f, Act::Stagger, 0.5f); } return;
	case Act::Reload:
		for (const float at : {1.1f, 2.1f, 2.9f}) { if (t0 < at && f.t >= at) { Emit(Ev::Load, f.pos + Vec3(0.f, 0.f, 120.f), YawDir(f.yaw), -1, at < 2.f ? 1 : at < 2.5f ? 2 : 3, 0.f, "soldier"); } }
		if (f.aware && dist < 230.f && f.t > 0.45f) { FoeEnter(f, Act::Free, 0.f); f.cool = 0.f; }     // no time for that
		else if (f.t >= f.hold) { f.spent = false; FoeEnter(f, Act::Free, 0.f); f.cool = rng.R(0.2f, 0.6f); }
		return;
	default:
		if (f.t >= f.hold)
		{
			const bool wasOpen = f.act == Act::Exposed || f.act == Act::GuardBroken;
			FoeEnter(f, Act::Free, 0.f);
			if (wasOpen) { f.guard = f.maxGuard; }
			f.cool = std::max(f.cool, 0.4f);
		}
		return;
	}

	f.guard = std::min(f.maxGuard, f.guard + f.maxGuard * 0.035f * dt);
	if (f.IsBoss()) { BossTick(f, dt); return; }

	if (f.errand)
	{
		// Straight to the bell, whatever is behind him.
		if (Dist2D(f.goal, f.pos) > 130.f) { Stroll(f, f.goal, f.pace > 0.f ? f.pace : d->speed * 1.35f, dt); } else { f.yaw += Clamp(Wrap180(f.faces - f.yaw), -360.f * dt, 360.f * dt); }
		return;
	}
	if (!f.aware && !(f.kind == Foe::Musketeer && f.spent)) { Watch(f, dt); return; }
	if (!f.aware) { Marksman(f, dt, dist); return; }
	if (f.encounter >= 0 && !prey)
	{
		// Hunters go to where they last saw her. When she is not there they search, and then they give up.
		const Vec3 eye = f.pos + Vec3(0.f, 0.f, f.height * 0.86f);
		const bool sees = f.dazed <= 0.f && (seen > 0.2f || dist < 240.f) && !Fogged(eye, hero.pos + Vec3(0.f, 0.f, 110.f)) && (Clear(eye, hero.pos + Vec3(0.f, 0.f, ducked ? 55.f : 120.f)) || Clear(eye, hero.pos + Vec3(0.f, 0.f, ducked ? 80.f : 168.f)));
		if (fooled) { f.lost = 0.f; }
		else if (sees || dist < 160.f) { f.lost = 0.f; f.lead = hero.pos; }
		else { f.lost += dt; }
		if (f.lost > 7.f)
		{
			f.aware = false; f.doubt = 0.62f; f.mind = Mind::Search; f.mindT = 0.f; f.idle = 0.f; f.goal = f.lead;
			Emit(Ev::Lost, f.pos + Vec3(0.f, 0.f, f.height), {}, f.id);
			return;
		}
		if (f.lost > 0.8f) { want3 = Flat(f.lead - f.pos); wantDist = Len2D(want3); if (wantDist > 130.f) { Stroll(f, f.lead, d->speed * 0.9f, dt); } else { f.yaw += std::sin(clock * 2.6f) * 130.f * dt; } if (f.lost < 3.f) { fightT = std::max(fightT, 1.5f); } return; }
	}
	if (Dist(f.pos, f.home) > 4200.f && dist > 1600.f) { f.aware = false; f.hp = f.maxHp; f.pos = f.home; return; }
	fightT = std::max(fightT, 4.f);
	f.yaw += Clamp(Wrap180(DirYaw(want3) - f.yaw), -320.f * dt, 320.f * dt);
	const float gap = wantDist - f.radius - hero.radius;
	const float ideal = d->preferred;
	const Vec3 dir = Norm(want3);
	if (gap > ideal + 40.f) { f.vel = dir * d->speed; }
	else if (gap < ideal - 60.f && ideal > 500.f) { f.vel = dir * (-d->speed * 0.7f); }
	else { f.vel = Vec3(-dir.y, dir.x, 0.f) * (d->speed * 0.30f * f.strafe); if (rng.P(dt * 0.4f)) { f.strafe = -f.strafe; } }
	for (const Fighter& g : foes)
	{
		if (g.id == f.id || !g.Alive()) { continue; }
		const Vec3 away = Flat(f.pos - g.pos);
		const float r = Len2D(away);
		if (r < 150.f && r > 1.f) { f.vel += away * (220.f / r); }
	}
	if (f.kind == Foe::Musketeer) { Marksman(f, dt, wantDist); return; }
	const bool ranged = ideal > 500.f;
	if (f.cool <= 0.f && !d->moves.empty() && (ranged ? wantDist < 2400.f : gap < ideal + 110.f) && (prey || std::fabs(hero.pos.z - f.pos.z) < (ranged ? 1500.f : 180.f)) && (tokens < 2 || ranged) && (prey || (!hidingHero && !(ranged && Fogged(f.pos + Vec3(0.f, 0.f, f.height * 0.86f), hero.pos + Vec3(0.f, 0.f, 110.f))))))
	{
		const int all = static_cast<int>(d->moves.size());
		int i = rng.I(all), tried = 0;
		// Two blows at the same moment cannot both be met. He takes another move, or waits until there is room.
		while (!prey && tried < all && !Room(f, d->moves[static_cast<size_t>(i)])) { i = (i + 1) % all; ++tried; }
		if (tried == all) { return; }
		if (!ranged) { ++tokens; }
		FoeBegin(f, d->moves[static_cast<size_t>(i)], i);
	}
}

void Duel::BossChoose(Fighter& f, float dist)
{
	const BossDef& d = GetBoss(f.boss);
	const float gap = std::max(0.f, dist - f.radius);
	float total = 0.f;
	std::vector<float> w(d.moves.size(), 0.f);
	for (size_t i = 0; i < d.moves.size(); ++i)
	{
		const BossMove& m = d.moves[i];
		if (m.phase > boss.phase || gap < m.minRange || gap > m.maxRange || !FarB::Allows(*this, f, m)) { continue; }
		w[i] = m.weight * (f.mvIndex == static_cast<int>(i) ? 0.35f : 1.f);
		total += w[i];
	}
	if (total <= 0.f) { return; }
	float pick = rng.F() * total;
	for (size_t i = 0; i < w.size(); ++i)
	{
		if (w[i] <= 0.f) { continue; }
		pick -= w[i];
		if (pick <= 0.f) { FoeBegin(f, d.moves[i].move, static_cast<int>(i)); return; }
	}
}

void Duel::BossTick(Fighter& f, float dt)
{
	const BossDef& d = GetBoss(f.boss);
	const Vec3 to = Flat(hero.pos - f.pos);
	const float dist = Len2D(to), gap = dist - f.radius;
	fightT = 5.f;
	if (ReedWalk(f, dt)) { return; }
	// The Marshal turns slowly behind his shield. That is the way round him.
	const float turn = (f.boss == Boss::SnowMarshal ? 80.f : (f.giant ? 150.f : 260.f)) * FarB::Turn(*this, f) * dt;
	f.yaw += Clamp(Wrap180(DirYaw(to) - f.yaw), -turn, turn);
	const Vec3 dir = Norm(to);
	if (gap > d.preferred + 60.f) { f.vel = dir * (boss.hunt > 0.f ? std::max(d.speed * 1.5f, 640.f * Clamp(boss.radius / 1500.f, 1.f, 1.75f)) : d.speed); }   // the wider the ground, the longer his stride after an archer
	else if (gap < d.preferred * 0.45f && d.preferred > 600.f) { f.vel = dir * -d.speed; }
	else { f.vel = Vec3(-dir.y, dir.x, 0.f) * (d.speed * 0.35f * f.strafe); if (rng.P(dt * 0.5f)) { f.strafe = -f.strafe; } }
	const Vec3 out = Flat(f.pos - boss.centre);
	if (Len2D(out) > boss.radius * 0.85f) { f.vel += Norm(out) * -d.speed; }
	f.vel = f.vel * FarB::Pace(*this, f);
	if (f.cool <= 0.f) { BossChoose(f, dist); }
}

/** Timers and arena rules that keep running whatever the boss itself is doing. */
void Duel::BossRules(float dt)
{
	Fighter* f = Find(boss.fighter);
	if (!f || !f->Alive()) { return; }
	FarShot::Watch(*this, dt);     // how fast Ren walks, so by his own clock
	dt *= Lag(*f);
	const float part = f->hp / f->maxHp;
	const int phase = boss.id == Boss::LastFerryman ? (part < 0.34f ? 2 : (part < 0.67f ? 1 : 0)) : (part < 0.5f ? 1 : 0);
	if (phase > boss.phase) { boss.phase = phase; Emit(Ev::BossPhase, f->pos, {}, static_cast<int>(boss.id), phase); }
	boss.timer += dt;
	boss.lineT = std::max(0.f, boss.lineT - dt);

	switch (boss.id)
	{
	case Boss::SilkWidow:
		if (boss.hanging) { f->hp = std::min(f->maxHp, f->hp + 3.5f * dt); }
		else if (boss.timer > 26.f && f->act == Act::Free)
		{
			int n = 0;
			for (Prop& p : props) { if (p.kind == PropKind::WebAnchor && n < 2 + boss.phase) { p.alive = true; p.hp = 40.f; ++n; } }
			boss.hanging = true;
			Emit(Ev::Reveal, f->pos, {}, f->id, 0, 0.f, "She spins new anchors");
		}
		break;
	case Boss::AntlerKing:
	{
		int left = 0;
		for (const Prop& p : props) { left += p.kind == PropKind::DeadTree && p.alive ? 1 : 0; }
		if (left == 0 && boss.timer > 6.f)
		{
			for (int i = 0; i < 4; ++i) { AddProp(PropKind::DeadTree, boss.centre + YawDir(35.f + 90.f * static_cast<float>(i) + boss.timer) * (boss.radius * 0.6f), 85.f, 700.f, 1.f, 1e9f, i); }
			boss.timer = 0.f;
		}
		else if (left > 0) { boss.timer = 0.f; }
		break;
	}
	case Boss::MothOracle:
		if (boss.timer > (boss.cycles == 0 ? 5.f : 17.f) && f->act == Act::Free)
		{
			boss.timer = 0.f;
			++boss.cycles;
			// Everyone changes places, then all four look the same but for the shadow.
			const float turn = rng.R(0.f, 360.f);
			const int real = rng.I(4);
			const Vec3 mid = hero.pos;
			for (int i = 0; i < 4; ++i)
			{
				Vec3 at = mid + YawDir(turn + 90.f * static_cast<float>(i)) * 620.f;
				const Vec3 off = Flat(at - boss.centre);
				if (Len2D(off) > boss.radius * 0.85f) { at = boss.centre + Norm(off) * (boss.radius * 0.85f); }
				at.z = boss.centre.z;
				if (i == real)
				{
					Fighter* self = Find(boss.fighter); // adding copies can move the list
					self->pos = at; self->yaw = DirYaw(hero.pos - at); self->warped = true;
				}
				else
				{
					const int c = AddFoe(Foe::Copy, at, DirYaw(hero.pos - at), -2);
					Fighter* g = Find(c);
					g->shadow = false; g->aware = true;
				}
			}
			f = Find(boss.fighter);
			f->cool = 2.2f;
			Emit(Ev::Reveal, f->pos, {}, -1, 0, 0.f, "Find the shadow");
		}
		break;
	case Boss::PorcelainRegent:
		if (boss.arm[0] <= 0.f && boss.arm[1] <= 0.f && boss.arm[2] <= 0.f)
		{
			if (boss.timer > 14.f) { for (float& a : boss.arm) { a = 0.7f; } Emit(Ev::BossPhase, f->pos, {}, static_cast<int>(boss.id), boss.phase, 0.f, "The kiln marks glow and the arms return"); }
		}
		else { boss.timer = 0.f; }
		break;
	case Boss::KeelEater:
	{
		const bool resting = f->act == Act::Reel || f->act == Act::Exposed;
		for (Prop& p : props) { if (p.kind == PropKind::ChainLink) { p.open = resting; } }
		if (!boss.chained && boss.timer > 24.f && boss.phase > 0 && boss.cycles == 0 && f->act == Act::Free)
		{
			++boss.cycles;
			boss.chained = true;
			int n = 0;
			for (Prop& p : props) { if (p.kind == PropKind::ChainLink && n < 2) { p.alive = true; p.hp = 60.f; ++n; } }
		}
		break;
	}
	case Boss::KilnSaint:
	{
		if (f->act != Act::Exposed) { boss.heat += (2.3f + 0.7f * static_cast<float>(boss.phase)) * dt; }
		for (Prop& p : props) { if (p.kind == PropKind::Vent && !p.open && (p.t -= dt) <= 0.f) { p.open = true; } }
		if (boss.heat >= 100.f && boss.floor <= 0.f) { boss.floor = 5.0f; boss.heat = 0.f; boss.since = 0; Emit(Ev::Floor, boss.centre, {}, 0, 0, 5.f, "The floor ignites"); }
		if (boss.floor > 0.f)
		{
			boss.floor -= dt;
			// One second of warning, then the floor burns anyone standing on it.
			if (boss.floor < 4.f && hero.pos.z < boss.centre.z + 60.f && Dist2D(hero.pos, boss.centre) < boss.radius && !invincible)
			{
				const float before = hero.hp;
				hero.hp -= (Two(ArmorSet::Kilnplate) ? 3.9f : 6.5f) * dt;
				if (static_cast<int>(before / 5.f) != static_cast<int>(hero.hp / 5.f)) { Emit(Ev::HeroHit, hero.pos, {}, -1, 1, 5.f, "burn"); }
				if (hero.hp <= 0.f)
				{
					Strike burn;
					burn.damage = 1.f; burn.flags = SF_Unblockable;
					hero.invuln = 0.f;
					HurtHero(burn, boss.centre, nullptr, nullptr);
				}
			}
		}
		break;
	}
	case Boss::GlassDancer:
		f->hidden = true;
		if (f->act == Act::Attack && f->mv && f->t > f->mv->FirstHit() * 0.45f) { f->reveal = std::max(f->reveal, 0.35f); }
		stepT += dt;
		if (f->reveal <= 0.f && Len2D(f->vel) > 40.f && stepT > 0.24f) { stepT = 0.f; Emit(Ev::Footstep, f->pos, YawDir(f->yaw), f->id, 0, 0.f, "mirror"); }
		break;
	case Boss::MuteChoir:
	{
		if (boss.timer < 0.f) { break; }
		const float inhale = boss.phase > 0 ? 2.5f : 3.0f, gap = 1.1f;
		const float cyc = inhale + gap;
		Fighter* s = nullptr;
		for (Fighter& c : foes) { if (c.kind == Foe::Singer && c.mvIndex == boss.order[boss.breath % 4]) { s = &c; } }
		if (!s) { break; }
		if (boss.timer < gap) { break; }
		if (s->act != Act::Charge)
		{
			s->act = Act::Charge; s->t = 0.f; s->hold = 1.f;
			Emit(Ev::Telegraph, s->pos + Vec3(0.f, 0.f, 200.f), {}, s->id, static_cast<int>(Cue::Inhale), inhale, "breath");
		}
		if (s->hold <= 0.f || boss.timer >= cyc)
		{
			const bool ok = s->hold <= 0.f;
			s->act = Act::Free;
			boss.timer = 0.f;
			boss.breath = ok ? (boss.breath + 1) % 4 : 0;
			if (!ok)
			{
				boss.struck = 0;
				boss.breath = 0;
				Emit(Ev::HymnFail, s->pos);
				Later l;
				l.t = 0.7f; l.from = f->id; l.pos = s->pos; l.serial = nextSerial++; l.tag = "hymn";
				l.strike.shape = Shape::Disc; l.strike.reach = 420.f; l.strike.damage = 13.f; l.strike.guard = 24.f; l.strike.flags = SF_Spirit;
				later.push_back(l);
			}
		}
		break;
	}
	case Boss::GateSculptor:
		for (Prop& p : props)
		{
			if (p.kind != PropKind::Slab) { continue; }
			// Slabs slide in and out across the gap, one quarter turn apart.
			const float r = boss.radius * (0.50f + 0.12f * std::sin((boss.timer * 40.f + 90.f * static_cast<float>(p.order)) * kDeg));
			p.pos = boss.centre + YawDir(p.yaw) * r;
		}
		break;
	default: ReedRules(*f, dt); FarB::Rules(*this, *f, dt); boss.vent = FarB::Vent(*this, *f); break;
	}
}

void Duel::ShotTick(float dt)
{
	for (Shot& s : shots)
	{
		if (s.life <= 0.f) { continue; }
		const float own = dt * ShotLag(s);
		s.life -= own;
		if (s.arm != Weapon::Count && s.hero) { FlyShot(s, dt); continue; }
		if (!s.hero && SignRun::Incoming(*this, s)) { s.life = 0.f; continue; }
		float slow = 1.f;
		if (!s.hero && !s.spirit)
		{
			for (const Prop& p : props) { if (p.kind == PropKind::SaltWard && p.alive && Dist(p.pos, s.pos) < p.radius) { slow = 0.22f; } }
		}
		if (s.lure) { s.vel.z -= 980.f * own; }
		const Vec3 a = s.pos, b = s.pos + s.vel * (own * slow);
		if (s.lure)
		{
			const RayHit h = probe ? probe->Ray(a, b) : RayHit();
			s.pos = h.hit ? h.pos : b;
			if (h.hit || s.life <= 0.f) { s.life = 0.f; noises.push_back({s.pos, 1250.f, true}); Emit(Ev::Clack, s.pos, h.normal); }
			continue;
		}
		if (Shielded(s, a, b)) { continue; }
		if (!s.wave && probe)
		{
			const RayHit h = probe->Ray(a, b);
			if (h.hit) { s.pos = h.pos; s.life = 0.f; Emit(Ev::Block, h.pos, h.normal, -1, 3); continue; }
		}
		s.pos = b;
		if (s.wave && probe)
		{
			const float g = probe->Ground(s.pos + Vec3(0.f, 0.f, 80.f), 300.f);
			if (g > -1e8f) { s.pos.z = g; }
		}
		Vec3 c1, c2;
		if (s.hero)
		{
			for (Fighter& f : foes)
			{
				if (!f.Alive() || f.act == Act::Dormant || s.life <= 0.f) { continue; }
				const float d = SegSeg(a, b, f.pos + Vec3(0.f, 0.f, f.radius * 0.5f), f.pos + Vec3(0.f, 0.f, f.height), c1, c2);
				if (d > s.radius + f.radius) { continue; }
				// One that has gone through somebody is still inside him for a step or two.
				if (std::find(f.hitBy.begin(), f.hitBy.end(), static_cast<uint64_t>(s.serial) << 6) != f.hitBy.end()) { continue; }
				Strike k;
				k.damage = s.damage; k.guard = s.guard; k.push = s.push;
				k.flags = static_cast<uint16_t>(s.flags | (s.heavy ? SF_Heavy : 0) | (s.finisher ? SF_Finisher : 0));
				s.landed = true;
				const uint64_t mine = (static_cast<uint64_t>(s.serial) << 6) | 63u;
				const float bite = s.echo ? 1.f : AnswerBite(mine);
				const bool hit = HurtFoe(f, k, a, s.serial, 0, s.echo, bite, bite);
				if (hit && !s.echo) { Answered(mine, s.pos, Norm(s.vel), f.id); }
				if (!s.wave && !s.spirit && FliesOn(s, f, hit)) { break; }
				if (s.pierce-- <= 0 && (hit || !s.wave)) { s.life = 0.f; }
			}
			for (Prop& p : props)
			{
				if (!p.alive || s.life <= 0.f || Dist2D(p.pos, s.pos) > p.radius + s.radius + 10.f || s.pos.z > p.pos.z + p.height || s.pos.z < p.pos.z - 20.f) { continue; }
				Strike k;
				k.shape = Shape::Disc; k.reach = 60.f; k.damage = s.damage; k.z0 = -300.f; k.z1 = 300.f;
				if (!StrikeProp(p, k, s.pos, 0.f, s.serial, 0.f, 1.f, 1.f)) { continue; }
				s.landed = true;      // a root is as good as a foe: this arrow is not owed
				if (!s.wave) { s.life = 0.f; }
			}
		}
		else if (s.id != passed)
		{
			const auto Meets = [&](const Vec3& feet) { return SegSeg(a, b, feet + Vec3(0.f, 0.f, hero.radius), feet + Vec3(0.f, 0.f, hero.height - hero.radius), c1, c2) < s.radius + hero.radius; };
			const bool here = Meets(hero.pos);
			if (!here && !(Ghosting() && Meets(hero.left))) { continue; }
			Strike k;
			k.damage = s.damage; k.guard = s.guard; k.push = s.push; k.flags = s.flags;
			if (hero.invuln > 0.f)
			{
				// Through the place he has left it flies on, and does not find him a second time.
				if (here) { s.life = 0.f; } else { passed = s.id; }
				Slipped(k, Norm(Flat(s.vel)), Find(s.from), &s);
				continue;
			}
			if (Sheet(s)) { continue; }
			Land(k, a, Find(s.from), &s);
		}
	}
	shots.insert(shots.end(), newShots.begin(), newShots.end());
	newShots.clear();
	for (const Shot& s : shots) { if (s.hero && s.life <= 0.f && !s.landed) { ReedMiss(s); } }
	shots.erase(std::remove_if(shots.begin(), shots.end(), [](const Shot& s) { return s.life <= 0.f; }), shots.end());
}

void Duel::LaterTick(float dt)
{
	for (size_t i = 0; i < later.size(); ++i)
	{
		if (later[i].hero) { later[i].t -= dt; }
		else { const Fighter* f = Find(later[i].from); later[i].t -= dt * (f ? Lag(*f) : LagOf(false)); }
		if (later[i].t > 0.f) { continue; }
		const Later l = later[i];
		later.erase(later.begin() + static_cast<std::ptrdiff_t>(i));
		--i;
		if (!l.hero)
		{
			Emit(Ev::Swing, l.pos, YawDir(l.yaw), static_cast<int>(l.clip), 1, 0.f, l.tag);
			const bool here = Touch(l.strike, l.pos, l.yaw, 0.f, 1.f, 1.f, hero.pos, hero.radius, hero.height);
			if (!here && !(Ghosting() && Touch(l.strike, l.pos, l.yaw, 0.f, 1.f, 1.f, hero.left, hero.radius, hero.height))) { continue; }
			if (WallBetween(l.pos + Vec3(0.f, 0.f, 110.f), (here ? hero.pos : hero.left) + Vec3(0.f, 0.f, 110.f)) < 0) { Land(l.strike, l.pos, Find(l.from), nullptr); }
			continue;
		}
		Vec3 at = l.pos;
		float yaw = l.yaw;
		if (Fighter* f = Find(l.target))
		{
			if (f->Alive() && Dist(f->pos, l.pos) < 1300.f)
			{
				yaw = DirYaw(f->pos - l.pos);
				if (l.echo || l.clean || l.strike.shape == Shape::Disc) { at = f->pos - YawDir(yaw) * std::min(Dist2D(f->pos, l.pos), f->radius + 60.f); at.z = f->pos.z; }
			}
		}
		if (l.strike.shape == Shape::Shot) { Fire(l.strike, at + Vec3(0.f, 0.f, 110.f), yaw, 0.f, true, 0, l.serial, true); continue; }
		Emit(l.echo ? Ev::EchoHit : (l.tag[0] == 'e' ? Ev::Eruption : Ev::Swing), at, YawDir(yaw), static_cast<int>(l.clip), 1, l.strike.reach, l.tag);
		striking = l.arm;
		int lit = -1;
		float near_ = 1e9f;
		for (Fighter& f : foes)
		{
			if (!f.Alive() || f.act == Act::Dormant || !Touch(l.strike, at, yaw, 0.f, 1.f, 1.f, f.pos, f.radius, f.height)) { continue; }
			if (l.infused && Dist2D(f.pos, at) < near_) { near_ = Dist2D(f.pos, at); lit = f.id; }
			if (!HurtFoe(f, l.strike, l.pos, l.serial, l.window, l.echo, 1.f, 1.f, l.clean)) { continue; }
			if (l.sign != Weapon::Count) { continue; }       // its tag is its own
			if (l.tag[0] == 's' && l.tag[1] == 'i') { TrialMark(Weapon::RegentSwords, ++trialCount); }
			if (l.tag[0] == 't' && l.tag[1] == 'o' && !f.Alive()) { TrialMark(Weapon::RainBell, ++hero.aim.tally); }
			if (l.tag[0] == 'r')
			{
				if (std::find(volleyFoes.begin(), volleyFoes.end(), f.id) == volleyFoes.end()) { volleyFoes.push_back(f.id); }
				TrialMark(Weapon::HushBow, static_cast<int>(volleyFoes.size()));
			}
		}
		if (l.infused)
		{
			// One impact, one effect: on whoever stands nearest to the mark, or on the ground there.
			Shot s; s.hero = true; s.arm = l.arm; s.element = l.element; s.vel = Norm(Flat(at - hero.pos)) * 0.4f - Vec3(0.f, 0.f, 1.f);
			Kindle(s, Find(lit), at + Vec3(0.f, 0.f, 20.f));
		}
		striking = Weapon::Count;
		for (Prop& p : props) { if (p.alive) { StrikeProp(p, l.strike, at, yaw, l.serial, 0.f, 1.f, 1.f); } }
	}
}

void Duel::PropTick(float dt)
{
	// What a guardian has set up goes by his clock.
	const float theirs = dt * (boss.Active() ? LagOf(true) : 1.f);
	for (Prop& p : props) { p.life -= ReedProps(p.kind) || p.kind == PropKind::Briar ? theirs : dt; }
	props.erase(std::remove_if(props.begin(), props.end(), [](const Prop& p) { return p.life <= 0.f; }), props.end());
}

void Duel::Sub(float dt, const HeroInput& in)
{
	clock += dt;
	if (hitStop > 0.f)
	{
		hitStop -= dt;
		dt *= 0.06f; // the world holds its breath, but the input buffer keeps the press
	}
	lag = std::max(0.f, lag - dt); lagBoss = std::max(0.f, lagBoss - dt);
	lockId = in.lock;
	noise = in.noise; seen = in.seen; ducked = in.crouched; covered = in.covered; saddled = in.mounted; saddleYaw = in.saddle;
	if (hero.glow > 0.f) { seen = std::max(seen, 1.35f); covered = false; } // First Dawn shines on him too
	heard.swap(noises); noises.clear();
	input_move = in.move;
	ReedInput(dt, in);
	hidingHero = hero.act == Act::Dead;
	HeroInput mine = in;
	SignRun::Before(*this, mine);
	RangedPress(dt, mine);
	HeroTick(dt, mine);
	OwedTick(dt);
	SignRun::After(*this, dt, in);
	tokens = 0;
	for (const Fighter& f : foes) { tokens += f.act == Act::Attack && !f.IsBoss() && f.kind != Foe::Slinger && f.kind != Foe::Chanter && f.kind != Foe::Musketeer ? 1 : 0; }
	for (size_t i = 0; i < foes.size(); ++i)
	{
		const float own = dt * Lag(foes[i]);
		FoeTick(foes[i], own);
		// Cold slows the feet of ordinary foes, never the warning they give.
		if (i < foes.size() && foes[i].chill > 0.f && !foes[i].IsBoss()) { foes[i].vel = foes[i].vel * 0.55f; }
		if (i < foes.size()) { Feet(foes[i], own); }
		if (i < foes.size()) { SignRun::Foe(*this, foes[i], own); }
	}
	PowerTick(dt);
	if (boss.Active()) { BossRules(dt); }
	ReedTick(dt);
	ShotTick(dt);
	LaterTick(dt);
	PropTick(dt);
	TorrentTick(dt);
	StuckTick(dt);

	const bool was = fightT > 0.f;
	fightT -= dt;
	if (was && fightT <= 0.f)
	{
		fightT = 0.f;
		secondBreath = lastThread = false;
		parryRow = 0; pincerRun = 0; lastParried = -1; fullRow = 0; hero.aim.tally = 0;
		SignRun::Broken(*this);
		Emit(Ev::FightEnd, hero.pos);
	}
	foes.erase(std::remove_if(foes.begin(), foes.end(), [](const Fighter& f) { return f.act == Act::Dead && f.t > 6.f && !f.keep; }), foes.end());
}

void Duel::Step(float dt, const HeroInput& in)
{
	HeroInput now = in;
	carry = std::min(carry + dt, 0.10f);
	bool first = true;
	while (carry >= kStep)
	{
		carry -= kStep;
		if (!first)
		{
			// Presses belong to the first slice only. Held buttons stay held.
			now.slay = now.light = now.heavy = now.guard = now.dodge = now.roll = now.echo = now.awaken = now.swap = now.sheathe = now.heal = now.cast = now.castOther = now.ranged = now.reload = now.shoulder = false;
			now.art = -1;
		}
		first = false;
		Sub(kStep, now);
	}
	if (first && (in.loose != wasLoose || in.slay || in.light || in.heavy || in.dodge || in.roll || in.echo || in.awaken || in.swap || in.sheathe || in.heal || in.cast || in.ranged || in.reload || in.shoulder || in.art >= 0))
	{
		// A very fast frame that did not reach a full slice must still not swallow a press.
		Sub(kStep, now);
		carry -= kStep;
	}
	wasLoose = in.loose;
	Foresee(in);
}
} // namespace ab
