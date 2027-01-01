#pragma once
#include "ab/Gear.h"
#include "ab/Ranged.h"
#include "ab/Reach.h"
#include "ab/Arsenal.h"
#include "ab/DuelReed.h"
#include "ab/SignState.h"
#include "ab/Tables.h"
#include <string_view>
#include <vector>

namespace ab
{
struct RayHit
{
	bool hit = false;
	Vec3 pos, normal{0.f, 0.f, 1.f};
	float dist = 0.f;
	uint32_t tags = 0;
};
enum SurfaceTag : uint32_t { ST_Rough = 1, ST_NoClimb = 2, ST_Beam = 4, ST_Wire = 8, ST_Mirror = 16, ST_Water = 32, ST_Hot = 64,
	ST_Mud = 128, ST_Sand = 256, ST_Scree = 512, ST_Shallow = 1024, ST_Trail = 2048,   // footing that not every mount takes
	ST_Ice = 4096 };                                                                     // firm, but not for long

/** Everything the rules need to know about solid geometry. Unreal and the offline tests each supply one. */
struct IWorldProbe
{
	virtual ~IWorldProbe() = default;
	virtual RayHit Ray(const Vec3& a, const Vec3& b) const = 0;
	/** True if a standing capsule with its feet here touches nothing. */
	virtual bool Free(const Vec3& feet, float radius, float height) const = 0;
	/** Height of solid ground below, or -1e9 when there is none within the drop. */
	virtual float Ground(const Vec3& from, float drop) const = 0;
	/** Share of the way a sphere can travel from a to b. Used by the camera. */
	virtual float Reach(const Vec3& a, const Vec3& b, float radius) const { (void)radius; const RayHit h = Ray(a, b); return h.hit ? h.dist / std::max(Dist(a, b), 1.f) : 1.f; }
};

enum class Act : uint8_t
{
	Free, Attack, Charge, Guard, Dodge, Stagger, GuardBroken, Heal, Cast, Pincer, Awaken, Sheathe, Rush, Reel,
	Lifted, Suspended, Exposed, Dead, Dormant,
	Slay, Held,                      // a hero's takedown, and the foe in her hands
	Aim, Reload,                     // a ranged weapon at the shoulder, and one being loaded
	Roll                             // over the shoulder and out of the way
};

/** What an unaware foe is thinking. Once `aware` is set it hunts, and this rests at Calm. */
enum class Mind : uint8_t { Calm, Curious, Search };
/** A guard's duty at an outpost. */
enum class Role : uint8_t { None, Watch, Archer, Runner, Captain, Shield, Musket };
/** How a takedown is made. */
enum class Way : uint8_t { None, Behind, Hidden, Above, Ledge };

enum class Ev : uint8_t
{
	Swing, Hit, HeroHit, Block, Parry, GuardBreak, Dodged, Kill, BossDown, BossPhase, Telegraph, Unblockable,
	EchoSpawn, EchoHit, PincerStart, PincerBlocked, AwakenStart, AwakenEnd, Swap, HealStart, HealDone, Art, Mark, Reveal,
	PropHit, PropBroken, Expose, Floor, Footstep, CopyBurst, HymnBreak, HymnFail, Wave, Eruption, Volley, Chain, DecoySwap,
	Rewind, Deflect, LastCrossing, HeroDown, FightStart, FightEnd, MasteryKill, EliteCounter, Trial, Fear, Deny,
	Cast, Bolt, Burst, Burn,
	Doubt, Spotted, Lost, Found, Slay, Toss, Clack, Alarm,
	Omen, Thunder, Bang,             // a sign of who is coming, the sky, and a gun
	Nock, Loose, Report, Stick, Load, Dry, Pick, Infuse,
	Raise, Bound, Snap, Worked, Thaw, // a wall comes up, a thread ties and lets go, a mark answers, ice cracks (b 0) and melts (b 1)
	Sign,                            // a weapon's own art: a is the weapon, b a Beat, see SignState.h
	PerfectDodge, Tumble, Answer,    // slipped at the last moment (at the place he left), a roll (b: how many before it), and the hit that pays it back
	Riposte,                         // the answer to a parry has landed: a is the foe, b 1 when it died of it, v what it took
	Glint,                           // a weapon flashes shortly before its blow. b 1: this one cannot be turned. v: seconds until it lands
	Reach                            // an ability of that path has done something: a is a ReachCue, b whom or what it met
};
struct Event
{
	Ev type;
	Vec3 pos, dir;
	int a = 0, b = 0;
	float v = 0.f;
	const char* tag = "";
};

enum class PropKind : uint8_t
{
	WebAnchor, DeadTree, ChainLink, Vent, Slab, Pillar, WireAnchor, Decoy, SaltWard, Barrier, RainMark, TideMark,
	Ember, Steam,
	Basket, Omen, Beast, Crack, Rubble, Cage, Ridge,
	Root, SealStand, SunLamp, Reflector, AnchorFoot, Page, Briar, Thorn, Trace,
	Rampart, Hedge, Whirl, Surge, Fissure, Embers, Mirage, OilJar, Count
};
struct Prop
{
	int id = 0;
	PropKind kind = PropKind::Slab;
	Vec3 pos, home;
	float yaw = 0.f, radius = 60.f, height = 200.f, hp = 1.f, t = 0.f, life = 0.f;
	int order = 0;
	bool alive = true, open = true;
	uint32_t lastHit = 0;
};

struct Fighter
{
	int id = 0, encounter = -1;
	Foe kind = Foe::Husk;
	Boss boss = Boss::Count;
	Vec3 pos, home, vel, push;
	float yaw = 0.f, radius = 38.f, height = 180.f;
	float hp = 1.f, maxHp = 1.f, guard = 0.f, maxGuard = 0.f;
	float hitScale = 1.f;
	Act act = Act::Free;
	float t = 0.f, hold = 0.f;     // time in state, and how long the state lasts
	const Move* mv = nullptr;
	int mvIndex = -1;
	uint32_t serial = 0;
	bool airborne = false, light = false, elite = false, giant = false, hidden = false, aware = false, shadow = true;
	float mark = 0.f, split = 0.f, reveal = 0.f, slow = 0.f, cool = 0.f, strafe = 1.f, sinceParried = 9.f, chargeYaw = 0.f;
	float wet = 0.f, burn = 0.f, chill = 0.f, react = 0.f; // what the elements have done to it, in seconds left
	float bind = 0.f, knot = 0.f, oil = 0.f;               // feet tied, no thread holds again yet, lamp oil on it
	bool fanned = false;             // wind has carried this fire on once already
	bool struckTree = false, missedCharge = false, evaded = false;
	float bleed = 0.f;               // seconds he goes on losing blood from a cut in the back
	float iced = 0.f;                // Rime holds his feet. What a weapon does to them is `slow`
	float tied = 0.f, tagged = 0.f, search = 17.f; // feet in a snare, followed by the overlay, and how long he looks before he gives up
	// Stealth. `doubt` fills to 1, and then it knows.
	Mind mind = Mind::Calm;
	Role role = Role::None;
	float doubt = 0.f, mindT = 0.f, lost = 0.f, idle = 0.f;
	Vec3 lead;                       // where it last saw or heard something
	std::vector<Vec3> beat;          // the round it walks
	size_t leg = 0;
	float faces = 0.f;               // where it looks from its post
	bool errand = false;             // running to `goal`, whatever happens round it
	bool march = false;                   // called by the bell: straight down his beat at a run, then the search begins
	Vec3 goal, was;
	float stuck = 0.f, detour = 0.f, snag = 0.f;   // snag grows each time the way round something was no way round
	bool baited = false;             // it was her stone that he heard
	bool asleep = false, keep = false, found = false, carried = false, stowed = false; // a body: knocked out, stays, seen by a friend, on her shoulder, out of sight
	bool warped = false;             // the rules moved this fighter, so the host must follow
	float pace = 0.f;                // on the road: walks to `goal` at this speed while nothing is wrong
	bool mounted = false;            // rides, until somebody unhorses him
	bool spent = false;              // a musketeer who has fired and not loaded again
	float lift = 0.f;                // degrees above level that he aims
	float bare = 0.f, caged = 0.f, afloat = 0.f, keel = 0.f; // seconds with its shield thrown up, in a cage and on the water, and the height it was lifted from
	Vec3 drift;                      // where the water carries it
	float pinned = 0.f, dazed = 0.f, unarmed = 0.f; // seconds held in place, without sight of Ren, and without a weapon to use
	float opened = 0.f;              // seconds it still stands open to a riposte
	std::vector<uint64_t> hitBy;
	bool Alive() const { return act != Act::Dead; }
	bool IsBoss() const { return boss != Boss::Count; }
	bool Open() const { return act == Act::Exposed || act == Act::GuardBroken; }
	const char* title = nullptr;     // a rank that replaces the plain name
	bool spared = false;             // has looked away once already
	float away = 0.f;                // seconds it still looks elsewhere
	float trod = 0.f;                // seconds until a horse can knock it down again
	float strap = 0.f;               // seconds until the buckle of its shield can be shot loose again
	uint32_t glintOf = 0, glints = 0; // the attack whose blows have flashed, and which of them
	const char* Name() const { return title ? title : IsBoss() ? GetBoss(boss).name : GetFoe(kind).name; }
};

struct Shot
{
	int id = 0;
	bool hero = false, spirit = false, wave = false, chain = false, heavy = false, finisher = false, echo = false;
	Vec3 pos, vel;
	float radius = 18.f, damage = 0.f, guard = 0.f, life = 3.f, push = 80.f;
	int from = 0, pierce = 0;
	uint32_t serial = 0;
	uint16_t flags = 0;
	bool lure = false;               // a stone thrown to be heard
	bool tether = false;             // a cord that snares whoever it hits
	int skips = 0;                   // times it has already flown on to another foe
	bool landed = false;             // it has struck somebody
	// Loosed by hand: everything below is only read when `arm` names a weapon.
	Weapon arm = Weapon::Count;
	Ammo ammo = Ammo::None;
	float fall = 0.f, pull = 1.f, flown = 0.f, wait = 0.f;
	bool prime = false;              // a full pull, held still
	bool planted = false;            // with both feet on the ground and no step taken
	bool infused = false, home = false, ring = false;   // carries an element, flies back, rings twice
	Element element = Element::Lightning;
	int through = 0;                 // thin things it can pass
	int last = -1;                   // the body it left
	float mend = 0.f;                // guard given back by a prime hit
	int gain = 0;                    // charges given by a prime kill
	uint32_t mark = 0;               // free for the signature
	bool charged = false;            // a full pull, or a steady aim with what has no string
	bool arched = false, banked = false, lane = false;   // thrown over cover, turned by a plate, already passed somebody who stood open
	bool back = false, along = false;   // called back, and still on the way it came
	Vec3 origin, touch;              // where it was loosed, and where its line met the last body
};
/** An arrow in a wall or a body, waiting to be pulled out. */
struct Stuck
{
	int id = 0;
	Ammo ammo = Ammo::Arrow;
	Weapon arm = Weapon::Count;
	Vec3 pos, dir{1.f, 0.f, 0.f};
	int foe = -1;                    // the body it is in, or -1
	Vec3 off;                        // from its feet, while it faces north
	float yaw = 0.f;                 // its bearing, against the body's
	float reach = 130.f, t = 0.f;
	bool quiet = false;              // from a hit that nobody heard
	bool missed = false;             // it hit no one, and flew from `origin`
	Vec3 origin;
};
/** Something that can be heard for one moment. */
struct Noise { Vec3 pos; float reach = 900.f; bool lure = false, shot = false; };
struct SlayMark { int id = -1; Way way = Way::None; bool fatal = true, twin = false; };

/** A cut that lands later: echoes, repeated bells, falling volleys and eruptions. */
struct Later
{
	float t = 0.f;
	bool hero = false, echo = false, clean = false;
	int from = 0, target = -1;
	Vec3 pos;
	float yaw = 0.f;
	Strike strike;
	Clip clip = Clip::Idle;
	uint32_t serial = 0;
	int window = 0;
	const char* tag = "";
	Weapon arm = Weapon::Count;      // the ranged weapon it came from
	bool infused = false;
	Element element = Element::Lightning;
	Weapon sign = Weapon::Count;     // the melee weapon whose signature it is
};

struct HeroInput
{
	Vec3 move;                       // world direction, length 0..1
	float aimYaw = 0.f, aimPitch = 0.f;
	Vec3 aimPoint;                   // surface under the reticle
	bool light = false, lightHeld = false, heavy = false, heavyHeld = false;
	bool guard = false, guardHeld = false, dodge = false, roll = false, echo = false, echoHeld = false;
	bool awaken = false, swap = false, sheathe = false, heal = false, cast = false;
	bool castOther = false;          // with `cast`: the second form of the element
	int art = -1;                    // equipped slot 0..3
	int lock = -1;                   // foe id
	bool airborne = false, sprinting = false, traversing = false, landing = false, mounted = false;
	float fallSpeed = 0.f;
	float pace = 0.f;                // the speed of the horse under a mounted cut
	float noise = 0.f;               // how far this moment can be heard
	float seen = 1.f;                // how far she can be seen, against standing in plain light
	bool crouched = false, covered = false, hanging = false; // low, behind reeds or a screen, and from a ledge
	bool slay = false, knock = false; // a takedown, and the button still held, which only puts to sleep
	bool beat = false;               // the press fell on a hoof beat
	float saddle = 0.f;              // where the horse under her faces
	bool ranged = false, reload = false, shoulder = false;  // draw or lower the ranged weapon, load it, look over the other shoulder
	bool aim = false, loose = false; // both held: look along it, and pull or press the trigger
	Vec3 eye;                        // where the look begins. Zero looks from her own shoulder
	bool braking = false;            // the horse is being reined in
};

/** Somebody who stands in the way of blows. Foes go for one who is `hunted` when he is nearer than Ren. `raise` fills while Ren kneels by a fallen one. */
struct Ally { int id = 0; Vec3 pos; float hp = 60.f; bool hunted = false; float raise = 0.f; uint64_t hitBy = 0; float scent = 1500.f; // scent: from how far they come for him
	float soft = 1.f, full = 0.f; bool limps = false; };          // the share of a blow that reaches him, his health when he is well, and whether he came wounded

struct Hero
{
	Vec3 pos, vel, push;
	float yaw = 0.f, radius = 34.f, height = 180.f;
	float hp = 100.f, guard = 100.f;
	int charges = 0, heals = 4, fear = 0;
	Weapon slots[2] = {Weapon::Refrain, Weapon::Refrain};
	int active = 0;
	bool masteryDone[kWeapons] = {};
	bool altFinisher[kWeapons] = {};
	int modifier[kWeapons] = {};     // 0 none, 1 or 2
	int arts[4] = {-1, -1, -1, -1};
	float artCool[10] = {};
	Element element = Element::Lightning, infused = Element::Lightning;
	float elementCool[kElements] = {};
	int elementDepth[kElements] = {}; // 1 once mastered
	bool elementOther[kElements] = {}; // its second form is open
	float glow = 0.f;                // seconds in which her own light gives her away
	float burn = 0.f, chill = 0.f;   // seconds left of each
	float dive = 0.f;                // a wall kick has primed the next plunge
	bool wading = false;
	float infuse = 0.f;              // seconds the last cast stays on the blade
	float snare = 0.f;               // seconds a net, root or cord still holds her
	float shield = 0.f;              // seconds in which blocking costs nothing
	float damp = 0.f;                // seconds in which wet armor will put out one burn
	float rested = 9.f, rally = 0.f, smoke = 0.f;   // since his last hit, left of a rallied blade, and until smoke can hide him again. DuelEast.cpp
	uint32_t firstCut = 0;           // the swing that came after such a rest
	bool fox = false;                // a perfect dodge has just left fire at `left`
	float flow = 0.f;                // seconds in which the next heavy is a finisher
	float twice = 0.f;               // seconds in which the next light lands twice
	bool furrow = false;             // the heavy under way will send a wave along the ground
	uint32_t weighed = 0;            // the last swing that gave guard back

	Act act = Act::Free;
	float t = 0.f, hold = 0.f;
	const Move* mv = nullptr;
	Move custom;                     // storage for altered moves
	int combo = 0;
	bool heavyMove = false, finisherMove = false, countering = false;
	float rate = 1.f, power = 1.f;
	uint32_t serial = 0;
	float comboT = 9.f, invuln = 0.f, parryT = -1.f, parrySpan = 0.f, sinceGuard = 9.f, sinceParry = 9.f, sinceDodge = 9.f, guardDelay = 0.f;
	float awake = 0.f, awakeMax = 0.f;
	Weapon awakeWeapon = Weapon::Count;
	float stored = 0.f;              // Heartfire
	bool warping = false;
	Vec3 warpFrom, warpTo;
	float warpT = 0.f, warpSpan = 0.f, warpArc = 0.f;
	float control = 1.f;             // share of locomotion input the host should allow
	bool lastCrossingUsed = false;
	// The dodges he pressed himself, in DuelDodge.cpp.
	float clean = 0.f;               // seconds left in which a blow that would have landed makes this one perfect
	Vec3 left, tumble{1.f, 0.f, 0.f}; // where he stood when it began, and the way he rolls
	uint64_t slipped = 0;            // the blow or volley of the last perfect one, which counts once
	bool loose = false;              // and after that one anything may follow at once
	float answer = 0.f;              // seconds in which his next hit pays it back
	uint64_t answered = 0;           // the strike that did
	float sinceStep = 9.f, sinceRoll = 9.f; // since a quick step began, and since a roll was over
	int rolls = 0;                   // rolls just before this one, up to 2
	int riposte = -1;                // the foe his riposte goes to, until the blow is over
	bool paid = false;               // and whether it has landed
	/** So far through a dodge that something else may begin. */
	bool Past(float after) const { return (act == Act::Dodge && (t > after || loose)) || (act == Act::Roll && loose); }
	Weapon ranged = Weapon::Count;   // the third slot
	bool drawn = false;              // and whether it is in her hands
	AimState aim;
	RangedMods mods;                 // gear and skills write these
	Weapon Current() const { return drawn && ranged != Weapon::Count ? ranged : slots[active]; }
	/** Every weapon that is neither Refrain nor a trophy shares the stance that echoes light finishers. */
	bool Awake(Weapon w) const { return awake > 0.f && (awakeWeapon == w || (w == Weapon::Refrain && awakeWeapon != Weapon::Count && static_cast<int>(awakeWeapon) > kBosses)); }
	float MaxHp(const SkillBook& b) const { return Tune().heroHealth * b.Mul(Stat::MaxHealth); }
	float MaxGuard(const SkillBook& b) const { return Tune().heroGuard * b.Mul(Stat::MaxGuard); }
	int prey = -1;                   // the foe in a takedown
	Way way = Way::None;
	bool gentle = false;
	bool Busy() const { return act != Act::Free && act != Act::Guard; }
};

/** What the skills of the second chart remember between blows. Times are seconds left. */
struct Knack
{
	float primed = 0.f;              // Conductor: the next lightning leaps without rain
	float rime = 0.f;                // Rime: ice waits for the next foe that steps forward
	int rimed = -1;                  // the foe that was cut, who is not the next one
	float sheet = 0.f;               // Breakwater: one thrown weapon will be turned
	Element second = Element::Count; // Double Current: on the blade beside the last cast, for one hit
	float flank = 0.f;               // Saddle Guard: until another glancing blow can be caught
	float twin = 0.f;                // Twin Shadow: to reach the second foe
	bool twinned = false;            // this takedown is already the second
};

/** The live state of one boss fight. */
struct BossFight
{
	int fighter = -1;
	Boss id = Boss::Count;
	int phase = 0;
	Vec3 centre;
	float radius = 1400.f;
	float timer = 0.f, heat = 0.f, floor = 0.f;
	float arm[3] = {1.f, 1.f, 1.f};
	int since = 0, breath = 0, struck = 0, cycles = 0;
	int order[4] = {0, 1, 2, 3};
	bool hanging = false, chained = false, rematch = false;
	const char* line = "";           // why a guardian stands open, or why a blow did nothing
	float lineT = 0.f;               // seconds left to read it
	float hunt = 0.f;                // seconds he comes on at a run, after a shot from farther than his arm
	Vec3 stood, pace;                // where she was a step ago, and how fast she has been walking since
	int pose = 0;                    // a stance that says what he will allow, see DeltaStance
	float vent = 0.f;                // how far what opens on his body stands open, for the eye alone: a gate, ears, shutters, fingers. See FarB::Vent
	bool Active() const { return fighter >= 0; }
};

/**
 * What the guardians of the Orchard, the Mirror Coast and Stillwater keep between two blows. One of them fights at a time,
 * so they share it. `mode` is the Notary's clause, the Knight's tide or what the Keeper's hands are doing.
 */
struct DeltaFight
{
	int mode = 0;
	float t = 0.f, wait = 9.f;       // time in this mode, and until the next round
	float tide = 1.f;                // 1 high water, 0 the sand is bare
	float turn = 1.f;                // which way the reflector travels, slowing to 0 before it turns back
	float shade = 0.f, glare = 0.f;  // seconds of this noon she stood in the shadow, and how long it has burned
	int hand = 0;                    // which hand holds the coin: 0 left, 1 right
	int pass = 0, passes = 0;        // of this shuffle
	bool hop = false;                // the coin of this pass comes back to the hand it left
	int pages = 0, caught = 0, copies = 0;
	int lit = 0, cut = 0;            // roots of this round
	Move last[2], copy;              // her last two different cuts, and his way of writing one down
	float sinceSeal = 9.f;
	int aim = -1;                    // the prop her swing is meant for
};
/** What the trophies of those six keep while they are awake. */
struct DeltaArms
{
	float stamp = 0.f;               // Signet: the blow that waits for a parry
	int shards = 0;                  // Breakwater
	float shardForce = 0.f, held = 0.f;
	int pierced = -1;                // Noon: the last foe on the point
	int trace = -1;                  // Marginalia: the line in the air
	int count = 0;                   // towards the mastery trial
	std::vector<int> thorned;        // New Growth: who has been caught
	bool dragged = false;
};
/** One line under a guardian's bar: what his own rule is doing right now. */
struct BossSign { const char* text = ""; float part = 0.f; int pips = 0, lit = 0; };

class AFTERBELLRULES_API Duel
{
public:
	Hero hero;
	std::vector<Fighter> foes;
	std::vector<Shot> shots;
	std::vector<Later> later;
	std::vector<Prop> props;
	std::vector<Ally> allies;
	int cleanEnds = 0;               // finishers that ended an unbroken chain, counted for Rally
	float steadfast = 0.f, steadRest = 0.f;   // seconds in which a block beside somebody hurt costs half, and until it may again
	std::vector<Event> events;
	std::vector<Stuck> lodged;       // arrows, bolts and blades that can be pulled out again
	BossFight boss;
	Knack knack;
	ReedFight reed;                // the six guardians and weapons of DuelReed.cpp
	ReedArms reedArms;
	DeltaFight delta;
	DeltaArms arms;
	bool invincible = false;         // practice and debug only
	bool raining = false;            // open ground is wet
	int blocks = 0;                  // blows taken on the guard so far
	int castHits = 0;                // casts that have reached a foe so far
	bool freezing = false, scorching = false;   // blows struck in the snow chill, spells in the ash burn
	const Wardrobe* gear = nullptr;  // what she wears
	bool Two(ArmorSet s) const { return gear && gear->Two(s); }
	bool Four(ArmorSet s) const { return gear && gear->Four(s); }
	// What the sets of the old schools do, DuelEast.cpp
	float OldBite(const Fighter& f, bool echo) const;
	bool Unmoved(const Strike& s) const;
	void OldTick(float dt);
	void OldCut(Fighter& f);
	void OldKill(const Fighter& f);
	void OldParry();
	bool Vanish(Fighter& f);
	/** What her gear adds with the weapon in hand. 0 without it. */
	float Perk(PerkKind k) const { return gear ? gear->Perk(k, hero.Current()) : 0.f; }
	bool Can(PerkKind k) const { return Perk(k) > 0.f; }
	/** A crossbow or musket has just been made ready, on the beat or off it. */
	void Reloaded(Weapon w, bool timed) { if (gear) { GuardUp(gear->ReloadGuard(w, timed)); } }
	/** A long drop ends here, and the ground passes it on. */
	void Quake(const Vec3& at, float radius);
	/** A spirit has been raised or set free. */
	void Thanks();
	float noise = 0.f;
	std::vector<Noise> noises;       // heard once, then forgotten
	Quiver bag;                      // used until the host points `quiver` at the one that is saved
	Quiver* quiver = &bag;
	Foresight foresight;                // what a shot would do now, while she aims
	float assist = 0.f;              // 0..1, from the options
	bool shotsOnly = false;          // a trial in which blades pass through
	std::vector<Vec3> hung;          // what a course has hung up to be shot at. They only tell the eye how far away it looks
	std::vector<ReachSpot> spots;    // bells, ties, plates and latches near him. The host fills it, see Reach.h
	std::vector<ReachHit> spotHits;  // the ones he has hit. The host takes them out
	SignMemory memory[kWeapons];     // what each signature remembers, see SignCall.h
	std::vector<GroundMark> marks;   // and what they have left on the ground
	IWorldThings* things = nullptr;  // answers for cranks, skiffs and flames. Nobody has to
	Region country = Region::Count;     // where he stands
	std::vector<Vec3> bystanders;    // bodies that are not in the fight, so nothing is raised inside them
	std::vector<Vec3> lodes;         // bronze that draws a bolt when no foe is in sight
	float waterline = -1e9f;         // walls stand on ground above this
	bool brisk = false;              // a field trial shortens every cooldown
	uint32_t credit = 0u;            // elements that did something to a foe in this fight

	Duel() = default;
	Duel(const Duel&) = delete;      // moves in progress point into the object
	Duel& operator=(const Duel&) = delete;
	void Reset(uint32_t seed);
	void Bind(const SkillBook* b, const IWorldProbe* p) { book = b; probe = p; }
	/** Foes scale gently with the number of trophies held, so early regions stay useful. */
	int AddFoe(Foe kind, const Vec3& pos, float yaw, int encounter, float scale = 1.f);
	int StartBoss(Boss b, const Vec3& pos, float yaw, const Vec3& centre, float arena, bool rematch, float scale = 1.f);
	void EndBoss();
	static constexpr int kEveryone = -1;
	/** Removes one group, or everyone. Bosses, practice posts and trials have numbers below zero of their own, and a guardian who has just fallen must stay to be seen when only the practice posts are cleared. */
	void ClearFoes(int encounter = kEveryone);
	void Remove(int id);
	void Rest();                     // refills at a shrine
	/** After a defeat or a fight that was broken off: nothing aimed, nothing half loaded, and her arrows gathered up. */
	void StandDown();
	/** Gives back what the fight with a guardian has used up so far. */
	void Refund(Quiver& q) const;
	Fighter* Find(int id);
	const Fighter* Find(int id) const { return const_cast<Duel*>(this)->Find(id); }
	bool InFight() const { return fightT > 0.f; }
	/** A blow from anywhere, guarded and parried like any other. */
	void Hit(const Strike& s, const Vec3& from, Fighter* by) { HurtHero(s, from, by, nullptr); }
	/** Advances the whole fight. Positions are owned by the host and must be written before the call. */
	void Step(float dt, const HeroInput& in);
	/** Multiplier for host motion during hit stop. */
	float MotionScale() const { return hitStop > 0.f ? 0.06f : 1.f; }
	/** How fast time goes for this foe and all that belongs to him. Below 1 after a perfect dodge. Ren is never slowed. */
	/** The time in his move at which one of his blows gets to Ren, if both stay as they are. */
	float BlowAt(const Fighter& f, const Strike& s) const;
	/** Seconds until his next blow that a blade could meet, or 9 when none is on its way. `red` says that it cannot be parried. DuelCrowd.cpp */
	float Coming(const Fighter& f, bool* red = nullptr) const;
	/** Whether this move would leave time to answer every blow of his and of everybody else who is striking already. */
	bool Room(const Fighter& f, const Move& m) const;
	/** Whether he has waited long enough on a roof or a wall above Ren and lets himself down. */
	bool ComesDown(const Fighter& f) const;
	float Lag(const Fighter& f) const { return f.id == hero.riposte && !hero.paid ? 0.05f : LagOf(f.IsBoss()); }     // whoever a riposte is on its way to waits for it
	float LagOf(bool guardian) const { return Lerp(1.f, Tune().lagPace, Smooth(0.f, 0.08f, guardian ? lagBoss : lag)); }
	/** 1 just after a perfect dodge, 0 once everybody moves as usual. */
	/** The foe that stands open to him, and for how long one like it does. */
	const Fighter* OpenFoe() const;
	float OpenSpan(const Fighter& f) const;
	static void Worth(const WeaponDef& w, float& damage, float& guard);
	float LagLeft() const { return Clamp01(lag / std::max(Tune().lagTime, 0.01f)); }
	float Now() const { return clock; }
	int PickTarget(const Vec3& from, float yaw, float range, int skip = -1) const;
	float HeroMoveReach() const;
	float ParryLeft() const { return hero.parryT; }
	/** Rain, a puddle or a wave has soaked it, so lightning jumps from it. */
	bool Soaked(const Fighter& f) const;
	/** A leap from the saddle that ends in a heavy cut. False when the foe cannot be reached. */
	bool SaddleStrike(int id, float pace = 0.f);
	float ElementCooldown(Element e) const { return brisk ? 1.4f : (GetElement(e).cooldown - (hero.elementDepth[static_cast<int>(e)] > 0 ? 1.f : 0.f)) * (1.f - Perk(PerkKind::QuickBreath)) * (Two(ArmorSet::Shirabi) ? 0.7f : 1.f); }
	/** Lamp oil over everyone near: fire takes hold of it at once. */
	void Oil(const Vec3& at, float reach);
	/** A jar of it that breaks when struck. */
	int AddJar(const Vec3& at) { return AddProp(PropKind::OilJar, at, 34.f, 90.f, 1.f, 1e9f); }
	/** A cast was asked for and waits for the blow under way to end. */
	bool Calling() const { return want == Want::Element; }
	/** The raised wall between two points, or -1, and where the line meets it. */
	int WallBetween(const Vec3& a, const Vec3& b, Vec3* at = nullptr) const;
	static Move AltFinisher(Weapon w);
	/** Seconds a cast stays on her blade. */
	float InfuseTime() const { return kInfuseTime * Mul(Stat::InfusionTime) + Perk(PerkKind::LongCharge); }
	/** What Reach does for any weapon that shoots: its guard damage, the speed of its shots and how far its aim wanders. */
	float RangedGuard(float guard) const { return guard * Mul(Stat::RangedPosture); }
	float ShotSpeed(float speed) const { return speed * Mul(Stat::ShotSpeed); }
	float AimSway(float degrees) const { return degrees / Mul(Stat::AimSteady); }
	/** Steam stands somewhere between these points, so neither can see the other. */
	bool Fogged(const Vec3& a, const Vec3& b) const;
	/** The next search of this encounter ends after so many seconds. The one after it is as long as ever. */
	void CutShort(int encounter, float seconds);
	/** The unaware foe a takedown would take now, if any. */
	SlayMark SlayTarget(bool crouched, bool covered, bool airborne, bool hanging) const;
	SlayMark TwinTarget() const;
	/** A stone that falls where it is thrown and is heard there. */
	void Toss(const Vec3& from, const Vec3& vel);
	/** It knows. Friends within earshot learn it too. */
	void Rouse(Fighter& f);
	/** How quickly this foe notices her now, in doubt per second. 0 when it cannot see her. */
	float Sees(const Fighter& f) const;
	/** Someone was seen or heard at `at`: everyone in the encounter goes to look. */
	void Warn(int encounter, const Vec3& at, float doubt);
	/** He has run into a trip line: an ordinary foe goes down, an elite loses posture. False for whoever does not fall over such things. */
	bool Trip(Fighter& f);
	/** How many of a kind her pouches hold. */
	int Room(Ammo a) const { return static_cast<int>(std::lround(static_cast<float>(GetAmmo(a).capacity) * hero.mods.capacity)); }
	/** Fills the pouch up to `upTo`. Returns how many went in. */
	int Fill(Ammo a, int n, int upTo = 9999);
	/** Ready to fire, with something to fire. */
	bool Loaded(Weapon w) const { return quiver->undone[static_cast<int>(w)] == 0 && (GetRanged(w).ammo == Ammo::None || quiver->Of(GetRanged(w).ammo) > 0); }
	/** The weapon in her hands could be loaded now. */
	bool WantsLoading() const { const Weapon w = hero.Current(); return IsRanged(w) && (GetRanged(w).style == Style::Sling || quiver->undone[static_cast<int>(w)] > 0); }
	/** What this shot does to this foe if it lands now. The reticle and the hit both ask here. */
	struct Verdict { Fate fate = Fate::Hit; float damage = 0.f, share = 0.f, scale = 1.f; const char* why = ""; };
	Verdict Judge(const Shot& s, const Fighter& f) const;
	/** An unaware guard, as a quiet hit or a takedown needs him. */
	bool Unaware(const Fighter& f) const;
	/** What the HUD says under the bar. Empty for the first shore, whose rules show on the body alone. */
	BossSign BossSays() const;
	/** The Lensmaker's noon does not reach here. */
	bool Shaded(const Vec3& p) const;

private:
	friend struct FarB;              // DuelDelta.h: six guardians of the second shore and their arms
	friend struct SignCall;          // SignCall.h: what a signature can do
	friend struct MeleeCall;
	friend struct SignRun;           // SignRun.h: when it is asked
	friend struct FarShot;           // RangedBoss.h: what flies, against all of them
	friend struct ReachRun;          // ReachRun.h: the path of Reach
	struct Contact { int foe = -1; bool wall = false, passed = false, banked = false; Vec3 pos, normal{0.f, 0.f, 1.f}; };
	void RangedPress(float dt, HeroInput& in);
	void AimTick(float dt, const HeroInput& in);
	void DrawRanged(bool on);
	void StartReload(const HeroInput& in);
	void RangedDodge(const HeroInput& in, bool side, bool aiming);
	Vec3 Muzzle(const HeroInput& in) const;
	Vec3 SightPoint(const HeroInput& in, const Vec3& muzzle, bool assisted, int* found) const;
	Shot Make(const HeroInput& in, float pull, bool real);
	void Loose(const HeroInput& in, float pull);
	void Foresee(const HeroInput& in);
	bool Advance(Shot& s, float dt, Contact& c, bool seenOnly) const;
	void FlyShot(Shot& s, float dt);
	void ShotLands(Shot& s, Fighter& f, const Contact& c);
	void Kindle(const Shot& s, Fighter* f, const Vec3& at);
	void Besides(const Shot& s, const Fighter& f, bool plate, float& damage, float& guard) const;
	void Leave(const Shot& s, const Vec3& at, const Vec3& dir, Fighter* f, bool quiet, float reach);
	void StuckTick(float dt);
	void RangedRest();
	bool Marksman(Fighter& f, float dt, float dist);
	void SilentRain(const Vec3& at, const Shot* from = nullptr);
	void Sub(float dt, const HeroInput& in);
	void HeroTick(float dt, const HeroInput& in);
	void HeroStart(const HeroInput& in);
	bool HeroBegin(const Move& m, const HeroInput& in, bool heavy, bool finisher, float power = 1.f, float rate = 1.f);
	void HeroStrikes(float t0, float t1);
	void HeroDodge(const HeroInput& in);
	// DuelDodge.cpp: the roll, and dodging at the last moment.
	// DuelRiposte.cpp
	void StandOpen(Fighter& f);
	bool Lunge(const Fighter& f, Vec3& stand) const;
	bool RiposteStart(const HeroInput& in);
	float RiposteBite(const Fighter& f) const;
	void Riposted(Fighter& f, float before);
	void HeroRoll(const HeroInput& in, bool second);
	void RollTick(float dt);
	void LeaveShape();
	bool Ghosting() const { return hero.clean > 0.f && hero.invuln > 0.f && hero.act != Act::Dead && !invincible; }
	void Slipped(const Strike& s, const Vec3& dir, Fighter* by, Shot* shot);
	float ShotLag(const Shot& s) const;
	float AnswerBite(uint64_t blow) const { return hero.answer > 0.f || (blow != 0 && hero.answered == blow) ? Tune().answerBite : 1.f; }
	void Answered(uint64_t blow, const Vec3& at, const Vec3& dir, int foe);
	bool Struck(uint64_t blow) const { return std::find(heroHitBy, heroHitBy + 6, blow) != heroHitBy + 6; }
	void Mark(uint64_t blow) { if (!Struck(blow)) { heroHitBy[heroHitNext] = blow; heroHitNext = (heroHitNext + 1) % 6; } }
	float lag = 0.f, lagBoss = 0.f;  // seconds left of it, for ordinary foes and for a guardian
	int tumble = 0;                  // the dodge that waits is a roll: 1 a second press or a sprint, 2 the key of its own
	int passed = -1;                 // the shot that went through the place he had left
	bool Pincer(const HeroInput& in);
	void StartAwaken();
	void EndAwaken(bool chorus);
	void AwakenTick(float dt, const HeroInput& in);
	void CastArt(int art, const HeroInput& in);
	void CastElement(const HeroInput& in);
	void Arc(const Fighter& from, int count, float damage, float guard);
	void React(Fighter& f, bool heavy);
	void Shock(Fighter& f, float seconds, float bossGuard);
	// DuelPowers.cpp: the far shore's elements, every second form, and what elements do to each other.
	static void Span(Element e, bool other, float& wide, float& range);
	bool CastPower(Element e, bool other, bool deep, int aimId, const Vec3& hand, float yaw, const HeroInput& in);
	/** False, with the reason said, when the cast could not do its work here. Nothing is spent then. */
	bool CastFits(Element e, bool other, const HeroInput& in);
	Vec3 Lode(const Vec3& hand, const HeroInput& in) const;
	bool PlanWall(float yaw, bool airborne, Prop& out) const;
	void Batter(size_t wall, float damage, bool shatter);
	bool Shielded(Shot& s, const Vec3& a, const Vec3& b);
	bool WallTakes(Fighter& f, const Strike& s, float t0, float t1);
	bool Ram(Fighter& f, float dt);
	void PowerTick(float dt);
	void Kindle(Fighter& f, float seconds);
	void Cool(Fighter& f, float seconds);
	void Fan(Fighter& f, const Vec3& dir);
	void EdgeFar(Element e, Fighter& f, float& dmg, float& guard);
	void ReactFar(Fighter& f);
	bool Fooled(Fighter& f, Vec3& to, float& dist);
	void Credit(Element e) { credit |= 1u << static_cast<int>(e); }
	bool wantOther = false;
	Prop plan;                       // the wall the cast under way will raise
	void HeroEnter(Act a, float hold);
	// Torrent, in SkillsTorrent.cpp.
	bool Charged(Shot* shot);
	void BeforeCast(Element next);
	void AfterCast(Element e, const HeroInput& in);
	void Edge(Element e, Fighter& f, float& dmg, float& guard);
	void BladeSkills(Fighter& f, bool heavy);
	void Broke(const Fighter& f);
	bool Sheet(Shot& s);
	void Feet(Fighter& f, float dt);
	void TorrentTick(float dt);
	/** Twin Shadow: the first foe has just fallen and the hand may go on to the next. */
	bool Chained() const { return knack.twin > 0.f && hero.act == Act::Slay && hero.prey < 0; }
	// Rider, in SkillsRider.cpp.
	bool CatchFlank(const Strike& s, const Vec3& from, const Fighter* by, Shot* shot);
	/** What a blow on the guard costs her, after her armor, her weapon and the saddle. */
	float BesideHurt();              // Steadfast: the share of the guard that a block costs here
	float GuardCost(float guard, bool shot) const { return hero.shield > 0.f ? 0.f : guard * (1.f - Perk(PerkKind::FirmGuard)) * (shot && Two(ArmorSet::PrismMail) ? 0.4f : 1.f) / (saddled ? Mul(Stat::MountedGuard) : 1.f); }
	bool PastShield() const { return hero.act == Act::Attack && hero.mv && std::string_view(hero.mv->id) == "stirrup_cut"; }
	void HurtHero(const Strike& s, const Vec3& from, Fighter* by, Shot* shot);
	bool MayTurn() const;
	float Shock(const Fighter& f) const;
	void GuardPressed();
	void Land(const Strike& s, const Vec3& from, Fighter* by, Shot* shot);
	void OwedTick(float dt);
	void Glints(Fighter& f);
	bool HurtFoe(Fighter& f, const Strike& s, const Vec3& from, uint32_t serial, int window, bool echo, float dmgMul, float guardMul, bool clean = false);
	void FoeTick(Fighter& f, float dt);
	void Watch(Fighter& f, float dt);
	void SlayStart(const HeroInput& in);
	void SlayTick(float dt, const HeroInput& in);
	void Stroll(Fighter& f, const Vec3& to, float speed, float dt);
	void BossTick(Fighter& f, float dt);
	void BossChoose(Fighter& f, float dist);
	void FoeBegin(Fighter& f, const Move& m, int index);
	void FoeStrikes(Fighter& f, float t0, float t1);
	void FoeEnter(Fighter& f, Act a, float hold);
	void Kill(Fighter& f, bool finisher);
	void ShotTick(float dt);
	void LaterTick(float dt);
	void PropTick(float dt);
	void Fire(const Strike& s, const Vec3& from, float yaw, float pitch, bool hero, int id, uint32_t serial, bool echo = false, float mul = 1.f);
	bool StrikeProp(Prop& p, const Strike& s, const Vec3& from, float yaw, uint32_t serial, float prog0, float prog1, float reachMul);
	bool Touch(const Strike& s, const Vec3& from, float yaw, float p0, float p1, float reachMul, const Vec3& pos, float radius, float height) const;
	bool Clear(const Vec3& a, const Vec3& b) const;
	void Emit(Ev e, const Vec3& pos, const Vec3& dir = {}, int a = 0, int b = 0, float v = 0.f, const char* tag = "") { events.push_back({e, pos, dir, a, b, v, tag}); }
	int AddProp(PropKind k, const Vec3& pos, float radius, float height, float hp, float life, int order = 0);
	bool Has(Ability a) const { return book && book->Has(a); }
	float Mul(Stat s) const { return book ? book->Mul(s) : 1.f; }
	float ModValue(ModEffect e, float none) const;
	void GainCharge(int n);
	void GuardUp(float v) { hero.guard = std::min(hero.guard + v, book ? hero.MaxGuard(*book) : 100.f); }
	void HealUp(float v) { if (hero.act == Act::Dead) { return; } hero.hp = std::min(hero.hp + v, book ? hero.MaxHp(*book) : 100.f); }
	void TrialMark(Weapon w, int value);
	// What perks and sets do beyond changing a number. DuelGear.cpp.
	void GearTick(float dt, const HeroInput& in);
	void GearCut(Fighter& f, const Strike& s, bool open);
	void GearParry(const Strike& s, Fighter* by, const Shot* shot);
	bool FliesOn(Shot& s, Fighter& f, bool hit);
	void Wave(const Vec3& at, const Vec3& dir, float damage, float guard, float radius, bool now);
	void Snare(float seconds);
	void Root(Fighter& f, float seconds, float bossGuard);
	Vec3 HeroTarget() const;

	const SkillBook* book = nullptr;
	const IWorldProbe* probe = nullptr;
	Rng rng{7u};
	float clock = 0.f, hitStop = 0.f, fightT = 0.f, carry = 0.f;
	int nextId = 1;
	uint32_t nextSerial = 1;

	enum class Want : uint8_t { None, Light, Heavy, Dodge, Echo, Awaken, Swap, Heal, Art, Sheathe, Element };
	Want want = Want::None;
	float wantT = 0.f;
	int wantArt = -1, lockId = -1;
	bool wasGuard = false, risingUsed = false, finisherLanded = false, plunging = false, plungePillar = false;
	float chargeT = 0.f, lightHold = 0.f, holdHeavyT = 0.f;

	// Skill bookkeeping. One flag set per fight, cleared when the fight ends.
	bool secondBreath = false, lastThread = false;
	int parryRow = 0, parryCount = 0, lastParried = -1, prevParried = -1, lastHitFoe = -1;
	float borrowed = 0.f, prevParryT = 9.f, lastPincer = 9.f, sinceHeavyHit = 9.f, sinceEchoHit = 9.f, slipT = 0.f, brokeT = 9.f;
	int echoHitFoe = -1, heavyHitFoe = -1;
	Vec3 echoHome;
	bool echoHomeSafe = false, longRest = false, resonant = false, cleanChain = true;
	int chainHits = 0, pincerHeld = 0;
	float pincerLate = 0.f;
	float counterAt = -1.f;              // when heavy was first pressed during an echo, by the clock of the hero's act
	int pincerTarget = -1;
	struct Cut { Weapon w; int kind; };
	std::vector<Cut> cuts;
	int trialCount = 0, pincerRun = 0;
	uint32_t sweepSerial = 0;
	Vec3 tide;
	bool tideSet = false, tideUsed = false;
	int wireLast = -1, prismDecoy = -1;
	float prismSwap = 9.f, staffPillarT = 9.f, rewindT = 9.f;
	uint32_t volleySerial = 0;
	std::vector<int> volleyFoes, sweepFoes;
	std::vector<Shot> newShots;         // projectiles made while the list is being walked
	int tokens = 0;
	float seen = 1.f;                   // from the last input
	bool ducked = false, covered = false, saddled = false, onBeat = false;
	float saddleYaw = 0.f;
	std::vector<Noise> heard;           // this slice's noises
	float in_pitch = 0.f, guardWant = 0.f, dodgeCool = 0.f, fearT = 7.f;
	Vec3 aim_point, input_move;
	bool pincerFirst = false;
	int parryArm = 0;
	uint64_t heroHitBy[6] = {};         // the last blows that reached him. Several foes can strike at once, and slowly
	int heroHitNext = 0;
	/** A blow that has got to him and that he can still answer. */
	struct Owed { Strike s; Vec3 from; int by = -1; bool shot = false; Shot bolt; uint64_t blow = 0; float left = 0.f; };
	std::vector<Owed> owed;
	float guardSpan = 0.f, in_yaw = 0.f;
	float late = 0.f;                   // how long ago the blow that hurts him now has come
	uint64_t blowNow = 0;               // the one that is reaching him at this moment
	bool hidingHero = false;
	Weapon striking = Weapon::Count;    // the weapon of the shot that is landing
	float rangedWant = 0.f, reloadWant = 0.f;
	Quiver packed;                      // the pouch at the start of this fight with a guardian
	int landing = -1;                   // the shot that is striking somebody at this moment
	bool wasLoose = false;              // the trigger, one frame ago
	int primes = 0;                     // steady hits, for what every third one brings
	int fullRow = 0;                    // full shots landed since she was last hurt
	float stepT = 0.f;
	// The signature in his hands.
	HeroInput given;                    // the input of this slice, for a hook that runs far from it
	Weapon signHand = Weapon::Count;    // the weapon that was told it is drawn
	float signHeld[2] = {}, signGuard = 0.f, signHaste = 0.f;   // light and heavy held, a guard without hands, and seconds in which the next swing is quicker
	int signHits = 0;                                    // foes and things this swing has struck
	bool signWall = false, signAgain = false, signWait = false, signFlash = false, signKill = false, signNoGuard = false;
	std::vector<int> signClash;
	void BossRules(float dt);
	void RegentArm(int arm, float amount, Fighter& f);
	void ExposeBoss(Fighter& f, float seconds, const char* why);

	// The first half of the far shore, in DuelReed.cpp. Each is one line at the place that calls it.
	void ReedStart();
	void ReedInput(float dt, const HeroInput& in);
	void ReedCrowd();
	void ReedRules(Fighter& f, float dt);
	bool ReedWalk(Fighter& f, float dt);
	void ReedAim(const Fighter& f, Vec3& to, float& dist) const;
	bool ReedShoot(Fighter& f, const Strike& s);
	void ReedAfter(Fighter& f, const Move& m);
	bool ReedBare(Fighter& f, const Strike& s);
	void ReedBite(Fighter& f, const Strike& s, bool echo, float& dmg, float& g, bool& deflect, const char*& why);
	void ReedLanded(Fighter& f, const Strike& s, const Vec3& dir, uint32_t serial, bool echo);
	bool ReedProp(Prop& p, const Strike& s, const Vec3& from, float yaw, uint32_t serial, float p0, float p1, float reachMul);
	void ReedMove(Move& m, bool heavy) const;
	void ReedCut(const Vec3& fwd);
	void ReedMiss(const Shot& s);
	void ReedRest(bool call);
	void ReedTick(float dt);
	bool ReedBegin(Fighter& f, const char* id);
	void ReedOmen(const Vec3& at, float radius, float delay, float damage, float guard, int flags, int from, const char* tag);
	void ReedKnock();
	void ReedCall();
	void ReedDrop(const ReedArms::Debt& b);
	void ReedLocks(Fighter& f, float dt);
	void ReedBaskets(Fighter& f, float dt);
	void ReedVolleys(Fighter& f);
	void ReedHerd(Fighter& f, float dt);
	void ReedCracks(Fighter& f, float dt);
	void ReedStones(Fighter& f, float dt);

public:
	/** Second Wind: a timed landing roll makes the ground dodge ready again. */
	void RefreshDodge() { dodgeCool = 0.f; }
	bool DodgeReady() const { return dodgeCool <= 0.f; }
};
} // namespace ab
