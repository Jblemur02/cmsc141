#pragma once
#include "ab/Json.h"
#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace ab
{
enum class School : uint8_t { Blade, Ward, Stride, Echo, Spirit, Vigor, Rider, Torrent, Scout, Craft, Reach, Resolve, Count };
constexpr int kSchools = static_cast<int>(School::Count);
/** Six schools to a chart. Both charts grow from the same free centre and share its points. */
constexpr int kCharts = 2;
constexpr int kChartSchools = kSchools / kCharts;
constexpr int ChartOf(School s) { return static_cast<int>(s) / kChartSchools; }
/** What the finished world holds. The file carries the same numbers, and loading compares them. */
constexpr int kAllBosses = 24;

/** The thirty-six stats that skill nodes raise, three to a school. Order follows the supplied file. */
enum class Stat : uint8_t
{
	LightDamage, HeavyDamage, GuardDamage,
	MaxGuard, GuardRegen, CounterDamage,
	Grip, SprintAccel, RollRecovery,
	EchoDamage, EchoGuardDamage, EchoReach,
	ArtDamage, ArtRadius, ArtCooldown,
	MaxHealth, Healing, StatusRecovery,
	MountedGuard, MountAccel, MountedReach,
	ElementImpact, InfusionTime, ElementRecovery,
	TrailSight, CrouchSpeed, SurveyRange,
	RepairYield, ToolTime, SalvageYield,
	RangedPosture, ShotSpeed, AimSteady,
	PoiseRecovery, RescueSpeed, AllyGuard,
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
	SoftHand, LowBranch, SaddleGuard, RunningStart, HeelTurn, StirrupCut, Spur, ReinCheck, FlyingExit, Homeward,
	Conductor, HeatSink, Rime, Crossdraft, Breakwater, FaultLine, BriarKnot, GlassEye, Tempering, DoubleCurrent,
	Hoofprint, ReedCover, ListeningPost, Lookout, VeiledCut, TwinShadow, Roofline, SilentFall, OldMaps, VanishingAct,
	FieldKit, OilFlask, QuickSplice, SpringWire, DryPowder, Splint, MirrorPolish, Counterweight, Recast, Masterwork,
	SightLine, Pinpoint, ShallowArc, ReturnFlight, BellRinger, CutCord, VolleyStep, Skyward, BankShot, ClearLane,
	Rally, SharedCover, StayClose, SecondChance, DangerCall, Steadfast, LanternLine, HoldFast, Relief, LastEscort,
	Count
};
constexpr int kAbilityCount = static_cast<int>(Ability::Count);
constexpr int kStatCount = static_cast<int>(Stat::Count);
constexpr int kOrigin = -1;

/** False while an ability has only its place, text and gate. The skill page says so. Whoever builds the behaviour changes the answer in Skills.cpp. */
AFTERBELLRULES_API bool Acts(Ability a);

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

/** Where every point comes from. All of it together buys every node exactly once. */
struct SkillBudget
{
	int starting = 0, firstCrossing = 0, levelUps = 0, perLevel = 0, bosses = 0, perBoss = 0, shrines = 0;
	int All() const { return starting + firstCrossing + levelUps * perLevel + bosses * perBoss + shrines; }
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
	const SkillBudget& Budget() const { return budget; }
	const std::string& ChartName(int chart) const { return charts[chart]; }
	int ChartOfNode(int i) const { return ChartOf(At(i).school); }

private:
	std::vector<SkillNode> nodes;
	std::vector<std::pair<int, int>> edges;
	std::vector<int> originLinks;
	SchoolInfo schools[kSchools];
	std::string charts[kCharts];
	SkillBudget budget;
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
	/** One flag for every node. Two books with as many skills can still differ here. */
	const std::vector<uint8_t>& Set() const { return owned; }
	/** Bonus fraction against the base value: 0.09 means +9%. */
	float Bonus(Stat s) const { return static_cast<float>(percent[static_cast<int>(s)]) * 0.01f; }
	float Mul(Stat s) const { return 1.f + Bonus(s); }

	bool GateMet(int i, int bosses) const;
	std::string GateReason(int i, int bosses) const;
	bool CanBuy(int i, int bosses, int points) const;
	NodeState StateOf(int i, int bosses, int points) const;
	bool Buy(int i, int bosses, int points);
	SkillRoute CheapestRoute(int target, int bosses) const;
	/** The cheapest total for every node at once: 0 for owned ones, -1 where a closed gate is on the way or on the node itself. */
	std::vector<int> Costs(int bosses) const;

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
	std::vector<int> Far(int bosses, bool open) const;
	void Recompute();
	const SkillGraph* graph = nullptr;
	std::vector<uint8_t> owned;
	int ownedCount = 0;
	int percent[kStatCount] = {};
	bool abilities[kAbilityCount] = {};
};
} // namespace ab
