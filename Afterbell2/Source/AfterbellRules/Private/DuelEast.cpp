#include "ab/Duel.h"

// What the eight sets of the old schools do in a fight. Their looks are in ArmorYoroi.cpp and its neighbors, their places in GameEast.cpp.
namespace ab
{
namespace
{
constexpr float kRested = 4.f;      // seconds without a hit of his own, after which the next one counts as a first cut
constexpr float kRally = 4.f;       // seconds that a general's blade stays rallied
constexpr float kSmokeFor = 5.f, kSmokeWide = 300.f, kSmokeRest = 20.f;
constexpr float kBleed = 4.f;       // seconds
} // namespace

/** How much harder a blow from his own hand lands on this foe for what he wears. */
float Duel::OldBite(const Fighter& f, bool echo) const
{
	if (!gear || striking != Weapon::Count) { return 1.f; }
	float k = hero.rally > 0.f ? 1.25f : 1.f;
	if (f.Open() && Four(ArmorSet::Benikura)) { k *= 1.35f; }
	if (Two(ArmorSet::Onigara)) { k *= 1.f + 0.5f * (1.f - Clamp01(hero.hp / (book ? hero.MaxHp(*book) : 100.f))); }
	if (echo) { return k; }
	if (Two(ArmorSet::Nagare) && (hero.rested >= kRested || hero.firstCut == hero.serial)) { k *= 1.6f; }
	if (hero.countering && Four(ArmorSet::Nagare)) { k *= 1.35f; }
	return k;
}

/** An ordinary blow hurts him but does not stop his arm. */
bool Duel::Unmoved(const Strike& s) const { return Two(ArmorSet::Benikura) && !(s.flags & SF_Heavy); }

void Duel::OldTick(float dt)
{
	hero.rested += dt; hero.rally = std::max(0.f, hero.rally - dt); hero.smoke = std::max(0.f, hero.smoke - dt);
	if (hero.fox)
	{
		// Where he stood a moment ago there is fire now, and whoever struck at him stands in it.
		hero.fox = false;
		Later l;
		l.t = 0.03f; l.hero = true; l.pos = hero.left; l.yaw = hero.yaw; l.serial = nextSerial++; l.tag = "fox fire"; l.clip = Clip::SlashL;
		l.strike.shape = Shape::Disc; l.strike.reach = 280.f; l.strike.damage = 16.f; l.strike.guard = 16.f; l.strike.flags = static_cast<uint16_t>(SF_Fire | SF_Spirit); l.strike.push = 160.f; l.strike.z0 = -120.f; l.strike.z1 = 320.f;
		later.push_back(l);
		AddProp(PropKind::Ember, hero.left, 170.f, 60.f, 1.f, 2.5f);
		Emit(Ev::Burn, hero.left + Vec3(0.f, 0.f, 60.f), {}, -1, 0, 0.f, "fox fire");
	}
	for (Fighter& f : foes)
	{
		if (f.bleed <= 0.f || !f.Alive()) { continue; }
		const float b = f.bleed;
		f.bleed -= dt;
		if (std::floor(b * 2.f) == std::floor(f.bleed * 2.f)) { continue; }
		f.hp -= f.IsBoss() ? 3.f : 4.f;
		Emit(Ev::Hit, f.pos + Vec3(0.f, 0.f, std::min(120.f, f.height * 0.5f)), {}, f.id, 2, 4.f, "blood");
		if (f.hp <= 0.f) { Kill(f, false); }
	}
}

/** After a cut of his own has landed. */
void Duel::OldCut(Fighter& f)
{
	if (hero.rested >= kRested) { hero.firstCut = hero.serial; }
	hero.rested = 0.f;
	if (Four(ArmorSet::Zakuro) && f.Alive() && f.kind != Foe::Dummy && std::fabs(Wrap180(DirYaw(hero.pos - f.pos) - f.yaw)) > 110.f) { f.bleed = kBleed; }
}

void Duel::OldKill(const Fighter& f)
{
	if (f.kind == Foe::Dummy) { return; }
	if (Two(ArmorSet::Tsukihara)) { GuardUp((book ? hero.MaxGuard(*book) : 100.f) * 0.30f); }
	if (Four(ArmorSet::Onigara) && hero.hp < (book ? hero.MaxHp(*book) : 100.f)) { HealUp(8.f); Emit(Ev::HealDone, hero.pos, {}, hero.heals, 2); }
}

void Duel::OldParry()
{
	if (Four(ArmorSet::Tsukihara)) { if (hero.rally <= 0.f) { Emit(Ev::Mark, hero.pos + Vec3(0.f, 0.f, 110.f), {}, -1); } hero.rally = kRally; }
	if (Four(ArmorSet::Hachisu) && hero.hp < (book ? hero.MaxHp(*book) : 100.f)) { HealUp(6.f); Emit(Ev::HealDone, hero.pos, {}, hero.heals, 2); }
}

/** Somebody has just made up his mind that there is a man. There is a cloud, and nobody in it. */
bool Duel::Vanish(Fighter& f)
{
	if (!Four(ArmorSet::Sumikage) || hero.smoke > 0.f || fightT > 0.f) { return false; }
	hero.smoke = kSmokeRest;
	AddProp(PropKind::Steam, hero.pos, kSmokeWide, 300.f, 1.f, kSmokeFor);
	for (Fighter& g : foes) { if (g.Alive() && !g.aware && Dist(g.pos, hero.pos) < 3000.f) { g.away = std::max(g.away, 2.2f); g.doubt = std::min(g.doubt, 0.5f); } }
	f.mind = Mind::Search; f.mindT = f.idle = 0.f; f.lead = f.goal = hero.pos;
	Emit(Ev::Art, hero.pos, {}, -1, 0, kSmokeWide, "Smoke");
	return true;
}
} // namespace ab
