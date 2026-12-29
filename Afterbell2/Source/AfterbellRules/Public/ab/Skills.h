#pragma once
#include "ab/Json.h"
#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace ab
{
enum class School : uint8_t { Blade, Ward, Stride, Echo, Spirit, Vigor, Count };

/** The eighteen stats that skill nodes raise. Order follows the supplied file. */
enum class Stat : uint8_t
{
	LightDamage, HeavyDamage, GuardDamage,
	MaxGuard, GuardRegen, CounterDamage,
	Grip, SprintAccel, RollRecovery,
	EchoDamage, EchoGuardDamage, EchoReach,
	ArtDamage, ArtRadius, ArtCooldown,
	MaxHealth, Healing, StatusRecovery,
	Count
};

/** Named abilities in school and tier order: index = school * 10 + tier - 1. */
enum class Ability : uint8_t
{
	DrawCut, RisingEdge, Crosswind, LastWord, Rainfall, HalfDraw, Turnstile, LongMeasure, RivenSteel, QuietEnd,
	ReturnStroke, IronRoot, Interception, SlipGuard, BorrowedForce, BellMetal, LastThread, Shelter, Redirection, StillWater,
	SpringHeel, Sidewinder, BeamSwing, ThreadStep, Backdraft, WireDance, CornerTurn, SecondWind, SkyHook, CloudWalk,
	Aftertone, BlueShift, SplitBeat, Reprise, MuteStep, ResonantGuard, HighNote, LongRest, Counterpoint, FullChorus,
	Lantern, Tether, DuskFan, HollowShell, SaltCircle, Hush, GraveLight, FallingStar, Chime, BlackSun,
	SecondBreath, SteadyHand, LowProfile, SafeDescent, ClearMind, Pursuit, Scavenger, Anchor, Kindling, LastCrossing,
	Count
};
constexpr int kAbilityCount = static_cast<int>(Ability::Count);
constexpr int kStatCount = static_cast<int>(Stat::Count);
constexpr int kOrigin = -1;

struct SkillGate
{
	int bosses = 0;
	std::vector<Ability> abilities;
	bool Any() const { return bosses > 0 || !abilities.empty(); }
};

struct SkillNode
{
	std::string id, cluster, name, effect;
	School school = School::Blade;
	int tier = 1;
	float x = 0.f, y = 0.f;
	bool isAbility = false;
	Ability ability = Ability::Count;
	Stat stat = Stat::Count;
	int percent = 0;
	SkillGate gate;
	std::string gateText;
	std::vector<int> links; // node indices, or kOrigin
};

struct SchoolInfo
{
	std::string name, color;
	std::string stats[3];
};

class AFTERBELLRULES_API SkillGraph
{
public:
	/** Loads and validates the supplied file. Returns false with a reason if anything is off. */
	bool Load(std::string_view jsonText, std::string& error);
	const std::vector<SkillNode>& Nodes() const { return nodes; }
	const std::vector<std::pair<int, int>>& Edges() const { return edges; }
	const SchoolInfo& Info(School s) const { return schools[static_cast<int>(s)]; }
	int Find(const std::string& id) const;
	int NodeOf(Ability a) const { return abilityNode[static_cast<int>(a)]; }
	const SkillNode& At(int i) const { return nodes[static_cast<size_t>(i)]; }
	const std::vector<int>& FreeEntries() const { return originLinks; }

private:
	std::vector<SkillNode> nodes;
	std::vector<std::pair<int, int>> edges;
	std::vector<int> originLinks;
	SchoolInfo schools[6];
	std::map<std::string, int> byId;
	int abilityNode[kAbilityCount] = {};
};

enum class NodeState : uint8_t { Owned, Affordable, NeedsPoints, Gated, Far };

struct SkillRoute
{
	bool legal = false;
	std::vector<int> order; // purchase order
	std::string blockedBy;  // reason when not legal
	int Cost() const { return static_cast<int>(order.size()); }
};

/** The player's owned nodes. Every rule from the specification lives here. */
class AFTERBELLRULES_API SkillBook
{
public:
	void Bind(const SkillGraph* g) { graph = g; owned.assign(g ? g->Nodes().size() : 0, 0); Recompute(); }
	const SkillGraph* Graph() const { return graph; }
	bool Owns(int i) const { return i == kOrigin || (i >= 0 && static_cast<size_t>(i) < owned.size() && owned[static_cast<size_t>(i)]); }
	bool Has(Ability a) const { return abilities[static_cast<int>(a)]; }
	int Count() const { return ownedCount; }
	/** Bonus fraction against the base value: 0.09 means +9%. */
	float Bonus(Stat s) const { return static_cast<float>(percent[static_cast<int>(s)]) * 0.01f; }
	float Mul(Stat s) const { return 1.f + Bonus(s); }

	bool GateMet(int i, int bosses) const;
	std::string GateReason(int i, int bosses) const;
	bool CanBuy(int i, int bosses, int points) const;
	NodeState StateOf(int i, int bosses, int points) const;
	bool Buy(int i, int bosses, int points);
	SkillRoute CheapestRoute(int target, int bosses) const;

	/** Every node that a refund of this one would also remove, itself included. */
	std::vector<int> RefundPreview(int i, int bosses) const;
	int Refund(int i, int bosses);
	void RefundAll() { std::fill(owned.begin(), owned.end(), static_cast<uint8_t>(0)); Recompute(); }

	std::vector<std::string> SaveIds() const;
	/** Restores ids, drops unknown or illegal ones, and returns how many were dropped. */
	int LoadIds(const std::vector<std::string>& ids, int bosses);

private:
	static bool GateMetFor(const SkillGraph& g, const std::vector<uint8_t>& set, int i, int bosses);
	void Stabilise(std::vector<uint8_t>& set, int bosses) const;
	void Recompute();
	const SkillGraph* graph = nullptr;
	std::vector<uint8_t> owned;
	int ownedCount = 0;
	int percent[kStatCount] = {};
	bool abilities[kAbilityCount] = {};
};
} // namespace ab
