#pragma once
#include "ab/Duel.h"

namespace ab
{
/**
 * Six guardians of the second shore and the six arms they leave: the Graftmother, the Wax Notary, the Lensmaker, the Reef
 * Knight, the Archivist and the Keeper of Fares. The shared switch statements of a fight call these, one line each.
 */
struct FarB
{
	static bool Mine(Boss b) { return b >= Boss::Graftmother && b <= Boss::KeeperOfFares; }
	static bool Mine(Weapon w) { return w >= Weapon::PruningHook && w <= Weapon::BalanceScales; }
	static bool Mine(PropKind k) { return k >= PropKind::Root && k <= PropKind::Briar; }

	// The guardians.
	static void Start(Duel& d, float arena);
	static void Leave(Duel& d, float seconds);
	static void Rules(Duel& d, Fighter& f, float dt);
	/** How far what opens on the body of any of the twelve stands open: 0 as modelled, 1 as far as it goes. Nothing in the fight depends on it. */
	static float Vent(const Duel& d, const Fighter& f);
	static bool Allows(const Duel& d, const Fighter& f, const BossMove& m);
	/** True when the strike is spent: its effect is not a blow, or it is one of the timed ones. */
	static bool Strikes(Duel& d, Fighter& f, const Strike& s, float t0, float t1);
	/** An attack has run its course. True when the rule decides what comes next. */
	static bool Finish(Duel& d, Fighter& f, const Move& m);
	static float Turn(const Duel& d, const Fighter& f);
	static float Pace(const Duel& d, const Fighter& f);
	/** Share of the damage that a closed guard lets through. May open him. */
	static float Ward(Duel& d, Fighter& f, const Vec3& from, float& guard, bool& deflect, const char*& why);
	/** Something of mine that a blow from here can break. */
	static bool Target(const Duel& d, const Prop& p, const Vec3& from);
	static bool Broken(Duel& d, Prop& p, Fighter& f);
	/** Where the coin of a shuffle is, given his two palms. */
	static Vec3 Coin(const Duel& d, const Vec3& left, const Vec3& right);
	/** A swing beside a root or a seal is meant for it. */
	static void Aim(Duel& d, const Vec3& move);

	// The arms.
	static bool Finisher(Weapon w, Move& m);
	static void Wake(Duel& d);
	static void Sleep(Duel& d);
	static void Awake(Duel& d, float dt, const HeroInput& in);
	static void Again(Duel& d);
	static void Pierce(Duel& d, Fighter& f, const Strike& s, float dealt);
	static void Cut(Duel& d, const HeroInput& in);
	static void Parry(Duel& d, Fighter* by, const Vec3& from, Shot* shot);
	static bool Block(Duel& d, const Strike& s, Shot* shot);

private:
	static void Graft(Duel& d, Fighter& f, float dt);
	static void Notary(Duel& d, Fighter& f, float dt);
	static void Lens(Duel& d, Fighter& f, float dt);
	static void Reef(Duel& d, Fighter& f, float dt);
	static void Archive(Duel& d, Fighter& f, float dt);
	static void Fares(Duel& d, Fighter& f);
	static void Release(Duel& d, const HeroInput& in);
	static void Redraw(Duel& d);
};
/** Replace the borrowed rows of the tables. */
void AddDeltaBosses(std::vector<BossDef>& b);
void AddDeltaArms(std::vector<WeaponDef>& w);
} // namespace ab
