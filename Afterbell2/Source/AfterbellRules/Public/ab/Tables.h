#pragma once
#include "ab/Math.h"
#include "ab/Skills.h"
#include <vector>

namespace ab
{
enum class Region : uint8_t
{
	Crownreach, CedarVale, DrownedHarbor, AshSteps, WhiteCrown, HangingCourt,
	ReedDelta, OchreExpanse, BasaltMarch, OrchardOfNames, MirrorCoast, StillwaterReach, Count
};
enum class Boss : uint8_t
{
	Bellkeeper, SilkWidow, AntlerKing, MothOracle, PorcelainRegent, KeelEater,
	KilnSaint, GlassDancer, SnowMarshal, MuteChoir, GateSculptor, LastFerryman,
	LockWarden, BasketMaker, SandAuditor, CopperHerdsman, PillarBearer, CaveListener,
	Graftmother, WaxNotary, Lensmaker, ReefKnight, Archivist, KeeperOfFares, Count
};
/** Refrain, the 24 trophies in boss order, then the rest of the catalogue. */
enum class Weapon : uint8_t
{
#define AB_ARM(Code, ...) Code,
#include "ab/Arms.inc"
#undef AB_ARM
	Count
};
constexpr int kRegions = static_cast<int>(Region::Count);
constexpr int kBosses = static_cast<int>(Boss::Count);
constexpr int kWeapons = static_cast<int>(Weapon::Count);
constexpr int kShoreRegions = 6, kShoreBosses = 12;   // on each shore
inline bool FarShore(Region r) { return static_cast<int>(r) >= kShoreRegions; }
inline Weapon TrophyOf(Boss b) { return static_cast<Weapon>(static_cast<int>(b) + 1); }
inline bool IsTrophy(Weapon w) { return w != Weapon::Refrain && static_cast<int>(w) <= kBosses; }

/** Powers that bells and shrines wake. Ren starts with the first. The last four live on the far shore. */
enum class Element : uint8_t { Lightning, Fire, Frost, Wind, Water, Stone, Wood, Light, Count };
constexpr int kElements = static_cast<int>(Element::Count);
struct ElementDef
{
	const char* id;
	const char* name;      // "Lightning"
	const char* cast;      // "Storm Needle"
	const char* text;      // what it does
	const char* where;     // how it is found
	float cooldown;
	const char* other;     // its second form
	const char* otherText;
};
AFTERBELLRULES_API const ElementDef& GetElement(Element e);
constexpr float kInfuseTime = 6.f;      // seconds a cast stays on the blade
constexpr int kElementMastery = 10;     // encounters won with it before it deepens

enum class Foe : uint8_t { Watchman, Halberdier, Slinger, Chanter, Hound, Bulwark, Veiled, Husk, Singer, Copy, Dummy, Boss, Musketeer, Count };

/** Timing and feel. The Unreal data asset overrides these at start-up. */
struct Tuning
{
	float inputBuffer = 0.120f;
	float parryWindow = 0.150f;
	float dodgeInvuln = 0.180f;
	float guardBreakStagger = 0.70f;
	int maxCharges = 3;
	float awakenTime = 8.0f;
	float pincerTime = 0.300f;
	float blueShiftMax = 1.0f;
	float hitStopLight = 0.045f, hitStopHeavy = 0.085f, hitStopParry = 0.075f;
	float heroHealth = 100.f, heroGuard = 100.f;
	float guardRegen = 22.f, guardRegenDelay = 0.9f;
	int healCharges = 4;
	float healAmount = 45.f;
	float halfDrawWindow = 0.090f;
	float dodgeDistance = 420.f;
	// How long after a blow got to him a press still turns it, and how long before it the weapon flashes.
	float parryGrace = 0.090f, glintLead = 0.30f;
	// The perfect dodge: how soon after the press the blow has to come, what the world does then, and what the answer is worth.
	float perfectDodge = 0.130f, perfectInvuln = 0.30f, perfectGuard = 0.20f;
	float lagTime = 0.80f, lagBossTime = 0.50f, lagPace = 0.25f;
	float answerTime = 1.5f, answerBite = 1.5f;
	// The roll. A second press this soon after a quick step makes one, and each further one within `rollBreath` is worse.
	// The riposte. Whoever has been parried stands open for openTime, guardians and captains shorter.
	float openTime = 0.90f, openBossTime = 0.60f;
	float riposteReach = 400.f;       // cm to the foe, however he stands
	float riposteBite = 2.6f, riposteBossBite = 1.8f; // times a light attack
	float riposteGuard = 3.0f;        // and what it does to a guard
	float riposteKill = 0.34f;        // a common foe with this share of its health left, or less, dies of it
	float hitStopRiposte = 0.110f;
	float rollDistance = 620.f, rollTime = 0.62f, rollInvuln = 0.42f, rollRest = 0.15f, rollPress = 0.35f, rollBreath = 1.0f;
	float bossHealth = 2.2f, bossPosture = 1.6f, bossPause = 0.85f;
	// Movement.
	float runSpeed = 560.f, sprintSpeed = 900.f, sprintAccel = 1500.f, jumpSpeed = 640.f, gravity = 1650.f;
	float jumpBuffer = 0.12f, edgeGrace = 0.12f;
	float gripSeconds = 12.f, wallRunSeconds = 2.0f, wallRunSpeed = 820.f;
	float airDashSpeed = 1900.f, airDashTime = 0.20f, cloudWalkTime = 3.0f, cloudWalkSpeed = 1000.f;
	float climbSpeed = 210.f, shimmySpeed = 190.f, slideTime = 0.75f, slideSpeed = 1050.f;
	// Camera.
	float camDistance = 420.f, camPivot = 150.f, camVerticalFov = 62.f, camSpeedFov = 6.f;
	// Set by the player's options, never by the data asset.
	float parryExtra = 0.f;
};

enum class Shape : uint8_t { Arc, Thrust, Ring, Disc, Shot };
enum StrikeFlag : uint16_t
{
	SF_None = 0, SF_Unblockable = 1, SF_Low = 2, SF_Heavy = 4, SF_Thrust = 8, SF_Launch = 16, SF_Finisher = 32,
	SF_Wave = 64, SF_Spirit = 128, SF_Chant = 256, SF_Wake = 512, SF_Chain = 1024, SF_Fear = 2048, SF_Wind = 4096,
	SF_Fire = 8192, SF_Frost = 16384, SF_Gale = 32768
};

/** One hit window. It can damage a given target once. Angles are relative to the attacker's facing, right positive. */
struct Strike
{
	float t0 = 0.f, t1 = 0.f;
	Shape shape = Shape::Arc;
	float a0 = 0.f, a1 = 0.f;       // Arc: blade start and end angle. Disc: a0 is forward offset in cm.
	float inner = 0.f, reach = 0.f; // Thrust: length. Ring: start and end radius.
	float width = 60.f;             // Thrust: half width. Ring: band.
	float z0 = 0.f, z1 = 220.f;     // Height band above the attacker's feet.
	float damage = 0.f, guard = 0.f, push = 0.f;
	uint16_t flags = SF_None;
	int shots = 0;                  // Shot: projectile count
	float spread = 0.f, speed = 0.f;
};

/** Body language that a player can learn to read. The Unreal side maps each to a pose and a sound. */
enum class Cue : uint8_t
{
	None, RaisedElbow, TwoTaps, LowBell, Crouch, Inhale, RaisedArms, DrawBack, Chant, Dive, Scrape, Flash, Fan, Stomp
};

/** Animation clips understood by the procedural rig. Authored montages can replace each one by name. */
enum class Clip : uint8_t
{
	Idle, SlashR, SlashL, SlashUp, SlashDown, Spin, Thrust, HeavyDown, HeavySweep, Overhead, Throw, Cast,
	Bow, Plunge, Punch, Raise, Ring, Charge, Musket, Count
};

struct Move
{
	const char* id = "";
	Clip clip = Clip::Idle;
	Cue cue = Cue::None;
	float total = 0.5f;
	float chainAt = 0.3f;    // earliest next attack
	float cancelAt = 0.3f;   // earliest cancel into guard or dodge, total means committed
	float lunge = 0.f;       // cm travelled forward before the last window closes
	float turn = 240.f;      // degrees per second before the first window opens
	std::vector<Strike> strikes;
	float FirstHit() const { return strikes.empty() ? total : strikes.front().t0; }
	float LastHit() const { return strikes.empty() ? 0.f : strikes.back().t1; }
	bool Unblockable() const
	{
		for (const Strike& s : strikes) { if (s.flags & SF_Unblockable) { return true; } }
		return false;
	}
};

enum class ModEffect : uint8_t
{
	WideWave, GuardOnCleanSweep, AwakenDamage, ChargeOnKill, Reach, FinisherDamage, GuardOnFinisher, FasterHeavy,
	HealOnKill, CounterDamage, ArtHaste, ParryCharge,
	// Of the signature: its own number, and what happens whenever it goes off.
	Sign, SignGuard, SignCharge, SignHaste, SignForce
};
struct Modifier { const char* name; const char* text; ModEffect effect; float value; };

struct WeaponDef
{
	const char* id;
	const char* name;
	const char* awakening;
	const char* text;
	const char* trial;     // weapon-specific mastery trial
	int trialGoal;
	const char* altFinisher;
	Move light[3];
	Move heavy;            // neutral heavy, can be charged
	Move finisher;         // heavy after two or more lights
	Move plunge;
	Modifier mods[2];
	const char* sound;     // impact family
	float stanceYaw;       // idle stance blading
	int hands;             // 1, 2 (two-handed) or 3 (paired)
};

struct BossMove
{
	Move move;
	float minRange = 0.f, maxRange = 600.f;
	float weight = 1.f;
	int phase = 0;         // first phase that may use it
};

struct BossDef
{
	const char* id;
	const char* name;
	const char* title;
	Region region;
	const char* lesson;    // the mechanic, as shown in the journal
	float health, guard, radius, height, speed;
	bool giant;
	float preferred;       // spacing it tries to keep
	float pause;           // rest between attacks
	std::vector<BossMove> moves;
	bool built = true;     // false while its own fight is still to be written and it borrows another's
};

struct FoeDef
{
	const char* id;
	const char* name;
	float health, guard, radius, height, speed;
	bool light, elite, hidden;
	float preferred, pause;
	int xp;
	std::vector<Move> moves;
};

struct RegionDef
{
	const char* id;
	const char* name;
	const char* tagline;
	const char* deed;      // regional story quest
	Boss bosses[2];
};

AFTERBELLRULES_API const WeaponDef& GetWeapon(Weapon w);
AFTERBELLRULES_API const BossDef& GetBoss(Boss b);
AFTERBELLRULES_API const FoeDef& GetFoe(Foe f);
AFTERBELLRULES_API const RegionDef& GetRegion(Region r);
AFTERBELLRULES_API Tuning& Tune();
/** Writable tables. The host applies designer data to them once, before a game is set up. */
AFTERBELLRULES_API WeaponDef& EditWeapon(Weapon w);
AFTERBELLRULES_API BossDef& EditBoss(Boss b);
AFTERBELLRULES_API FoeDef& EditFoe(Foe f);
/** Every move of every weapon, boss and foe. */
AFTERBELLRULES_API std::vector<Move*> AllMoves();

struct ArtDef { Ability ability; const char* text; float cooldown, range, radius, damage; };
/** The ten active spirit arts, in tree order. */
AFTERBELLRULES_API const ArtDef& GetArt(int index);
inline int ArtIndex(Ability a) { return static_cast<int>(a) - static_cast<int>(Ability::Lantern); }
} // namespace ab
