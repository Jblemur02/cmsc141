#pragma once
#include "ab/Duel.h"
#include "ab/Figure.h"
#include "ab/Going.h"
#include "ab/Lens.h"
#include "ab/Progress.h"
#include "ab/Quests.h"
#include "ab/Roads.h"
#include "ab/Sky.h"
#include "ab/Stride.h"
#include "ab/Wards.h"
#include "ab/World.h"
#include <map>
#include <set>

namespace ab
{
/** One frame of player intent, already mapped from keyboard, mouse or gamepad. Fields without "Held" are presses. */
struct Pad
{
	Vec3 move;                       // world direction, 0..1
	float turn = 0.f, look = 0.f;    // camera, in degrees
	bool sprint = false, jump = false, jumpHeld = false, slide = false, slideHeld = false, dodge = false, roll = false;
	bool light = false, lightHeld = false, heavy = false, heavyHeld = false, guard = false, lock = false;
	bool echo = false, echoHeld = false, awaken = false, swap = false, sheathe = false, heal = false, interact = false;
	int art = -1, cycle = 0;
	bool mount = false, cast = false, takedown = false, lure = false;   // taps
	bool castOther = false;          // the cast is meant in its second form
	bool takedownHeld = false;
	bool ranged = false, reload = false, shoulder = false;              // draw or lower the ranged weapon, load it, change sides
	int wheel = 0;                   // 1 while the element key is held, 2 for the mount key
	float pointX = 0.f, pointY = 0.f; // pointer movement inside a wheel, right and up
};

enum class Verb : uint8_t { None, Rest, Pray, Survey, Ring, Asleep, Talk, Use, Read, Take, Trial, Whistle, Choose, Wake, Carry, Drop, Cut, Key, Open, Hail, Loot, Study, Greet,
	Lift, Place, Decide, Sit,                // a thing for both hands, where it belongs, one side of a choice, and waiting
	Touch,                                   // a lamp of a trial
	Arm,                                     // the weapon of an outpost, out of its rack
	Craft,                                   // something for his hands, see Craft.h
	Ward,                                    // something for somebody he looks after. `thing` is the Ability it takes
	Coffer };                                // an old armor box, see East.h
struct Prompt { Verb verb = Verb::None; int thing = -1; std::string text; };

enum class Phase : uint8_t { Title, Intro, Play, Dead };

constexpr int kCamps = 1000;             // encounter ids of outposts start here
/** One garrison while Ren is near it. */
struct Post
{
	bool out = false, rang = false, cut = false, helped = false, captain = true;
	float toll = 0.f, relief = 0.f, wait = 0.f;
	float scare = 0.f;                   // seconds in which a shot nearby is reason enough to ring
	float still = 0.f;                   // and in which the rope is held fast
	int runner = -1, alive = 0, aware = 0;
	std::vector<Vec3> way;               // his way to the rope, round tents, racks and walls. The last step comes first.
};

/** What the skills of Scout know at the moment, for the overlay. */
struct Scouting
{
	struct Ear { int id; Vec3 pos; bool armor; float t; };
	std::vector<Ear> ears;                          // Listening Post: who moves behind the walls, and what he wears
	float still = 0.f;                              // how long she has not moved
	Vec3 base, top; float exitT = 0.f;              // Roofline: foot and edge of the nearest climb, while it is shown
	int crossing = -1;                              // Hoofprint: the crossing she reads
	std::string rode;                               // and where the last rider went
	Vec3 slip; float slipT = 0.f;                   // Veiled Cut: the reeds to step back into
	int left = -1; float leftT = 0.f, leftZ = 0.f;  // Vanishing Act: whose friends will look, how long that counts and the height of the ledge
	int gaze = -1; float gazeT = 0.f;               // Lookout: the leader in the middle of the view
	bool hid = false;
	float stepT = 0.f, lookT = 0.f;
};
/** A place where three ways or more meet. */
struct Crossroad { Vec3 pos; std::vector<Vec3> arms; };
/** A way that no map shows any more. It ends at a shrine that is hard to find. */
struct Buried { std::string id; Region region = Region::Crownreach; std::vector<Vec3> way; int thing = -1; };
/** Somebody who sells: the trader of a freed outpost, or a merchant or a caravan on the road. All of them trade alike. */
struct Stall
{
	std::string id, who, place;          // place: the outpost, or nothing on the road
	Region region = Region::Crownreach;
	int camp = -1, party = -1, town = -1; // an outpost, a group on the road, or somebody of the towns by the number of the thing
	std::string thing;                   // the resident behind it. The goods of the story go by this name
	bool Open() const { return !id.empty(); }
	/** Three finds and a piece of work lie on a cloth. People of the towns sell what they have by the piece. */
	bool Cloth() const { return camp >= 0 || party >= 0; }
	int Key() const { return camp >= 0 ? -2 - camp : town >= 0 ? -1000 - town : party; }
};
/** A price after what makes this trader cheaper or dearer. */
inline int Asked(int full, float rate) { return std::max(1, static_cast<int>(static_cast<float>(full) * rate + 0.5f)); }
/** One thing on a trader's cloth. */
struct Ware { int def = 0; Rarity rarity = Rarity::Common; int price = 0; bool sold = false; std::string id; Traits traits; };
constexpr int kParties = 2000;           // encounter ids of groups on the roads start here
/** Somebody peaceful who travels, while Ren is near. */
struct Passer
{
	enum class Mood : uint8_t { Go, Stand, Cower, Flee };
	int party = -1, man = 0, look = 0;
	Vec3 pos, vel, goal;
	float yaw = 0.f, t = 0.f;
	Mood mood = Mood::Go;
	bool light = false;                  // carries a lantern
	bool sought = false, dry = false;    // has looked for a roof in the rain, and found one
	Vec3 roof;
};
/** A cart with its horse, a pack animal, a horse that lost its rider, or a cart that will never move again. */
struct Cart
{
	enum class Kind : uint8_t { Cart, Pack, Loose, Broken };
	Kind kind = Kind::Cart;
	int id = 0, party = -1;
	Vec3 pos, vel;
	float yaw = 0.f, t = 0.f;
	bool empty = false;
};
/** What tells of somebody before he is seen. */
enum class Omen : uint8_t { Hooves, Birds, Bell, Tracks, Lantern, Howl, Voices, Horn, Thunder, Gun, Count };
AFTERBELLRULES_API const char* OmenText(Omen o);
struct Herald { Omen what = Omen::Bell; Vec3 at; float metres = 0.f, t = 0.f; };
struct Print { Vec3 pos; float yaw = 0.f, wear = 0.f; int kind = 0; };   // kind 0 foot, 1 hoof, 2 paw, 3 wheel. wear 0 fresh, 1 gone
struct Hearsay { Vec3 pos; float left = 0.f; std::string what; int party = -1; };
struct Bargain { std::string text; int price = 0; bool can = true; std::string ware; };
/** The matchlock that hangs in the armory of two fortresses, or nothing. */
AFTERBELLRULES_API Weapon HungAt(const std::string& post);
/** What is known of the way to a weapon: nobody has put it anywhere yet, a rumour, the exact place, it is earned and waits, or it is his. */
enum class Sighting : uint8_t { Open, Rumour, Known, Waits, Held };
struct Origin { Sighting trace = Sighting::Open; std::string text; bool placed = false; Vec3 at; };
/** Where a resident is while he is not on his usual walk. */
struct Folk
{
	enum class Mood : uint8_t { Stroll, Shelter, Flee, Part, Back };
	Mood mood = Mood::Stroll;
	Vec3 pos, goal, roof;
	float yaw = 0.f, t = 0.f;
	bool looked = false, roofed = false; // a dry place was looked for, and found
};

/** The first time with an animal that belongs to nobody yet. Game::guest is its body. */
struct Meeting
{
	Mount who = Mount::Count;
	std::string quest;                   // the quest that it waits for, if any
	Vec3 at;                             // where it was found
	float faces = 0.f;
	float trust = 0.f;                   // 0 to 1, grows while she is still
	float wait = 0.f, look = 0.f;
	bool free = false;                   // it can come closer: nothing holds it any more
	bool told = false;
	bool jolt = false;                   // it has shied at the cast that is going on
	bool On() const { return who != Mount::Count; }
};
/** Where Introduce put an animal. It stays there through journeys, rests and deaths until it is won. */
struct Haunt
{
	bool on = false;
	Vec3 at;
	float faces = 0.f;
};

/** A running trial or practice bout. */
struct Trial
{
	std::string id;
	bool race = false, powder = false;   // powder: only shots count
	int wave = 0;
	float t = 0.f, limit = 0.f, gap = 0.f;
	size_t mark = 0;
	std::vector<Vec3> course;
	Ammo lent = Ammo::None;              // rounds for whoever came without, and how many she had
	int had = 0;
	int field = 0;                   // one more than the element of a field trial
	// The courses of the weapons that are found by a trial. GameSources.cpp.
	std::string source;                  // the quest it belongs to
	Weapon loan = Weapon::Count;         // lent for the course, and never his
	std::vector<char> down;              // marks that are hit
	struct Flight { int id = 0; Vec3 pos, vel; bool told = false; };
	std::vector<Flight> flights;         // his shots, as they were a frame ago
	int misses = 0;
	std::vector<std::vector<Foe>> waves; // instead of those of the region
	std::vector<int> tune;               // lamps, in the order they lit up
	size_t shown = 0, played = 0;        // how many of them he has seen, and how many he has lit himself
	float beat = 0.f;                    // seconds left of the one that is lit, and of the dark after it
	int glow = -1;                       // the lamp that is lit now
	Rng roll;
	bool On() const { return !id.empty(); }
};

/**
 * The whole game apart from presentation. Each frame the host writes the hero's position, velocity and floor into
 * `stride`, calls Tick, then moves the hero by HeroVelocity() or to `stride.pos` when `placed` is set.
 */
class AFTERBELLRULES_API Game
{
public:
	World* world = nullptr;
	const IWorldProbe* probe = nullptr;
	SkillGraph graph;
	SkillBook book;
	Progress prog;
	QuestLog quests;
	Duel duel;
	Stride stride;
	Lens lens;
	/** Posts and signs that stand between the camera and Ren: their numbers in World::items, and how much of each is still shown. */
	struct Veiled { int item; float show; };
	std::vector<Veiled> thinned;
	void SeePast(float dt);              // in GameView.cpp
	LockOn lock;
	ViewOptions view;
	Trial trial;
	Phase phase = Phase::Title;
	float phaseT = 0.f;

	Steed steed;
	Steed guest;                         // the one that leaves when another is called, or that waits to be met
	Meeting meet;
	Haunt waits[kMounts];
	Footing footing;                     // what the ground is to whoever walks on it, and the mount's wind
	int wheel = 0;                       // 0 closed, 1 elements, 2 mounts
	float wheelX = 0.f, wheelY = 0.f;    // pointer inside the wheel, -1 to 1
	int wheelPick = -1;                  // sector under the pointer, clockwise from the top
	static constexpr int kSectors = 8;
	static constexpr int kDismiss = 7;
	/** The host runs the whole world at this speed. */
	float TimeScale() const { return wheel != 0 ? 0.18f : 1.f; }

	std::vector<Note> notes;             // drained by the interface
	std::vector<Event> events;           // combat events of this frame, for sound and effects
	std::vector<StepEvent> steps;        // traversal events of this frame
	Prompt prompt;
	std::string atShrine;                // set when a rest opens the shrine menu, cleared by the interface
	std::string atStall;                 // the same for somebody of the towns who sells something
	bool choosing = false;               // the Ferryman's question is open
	/** "Not yet." He asks again when Ren turns to him, or comes back. */
	void Later() { choosing = false; declined = true; }
	/** A decision that waits to be confirmed: the choice, and the side he is about to take. */
	struct Doubt { std::string choice; int side = 0; };
	Doubt asking;
	/** What he says to that. No leaves everything as it is. */
	void Answer(bool yes);
	/** Where a weapon comes from: a rumour first, the place once he has met it, and whether it waits for him. */
	Origin OriginOf(Weapon w) const;
	/** Everything that is earned and not in his hands. A shrine has all of it. What still stands in the rack of a free outpost is only sent for when he asks. */
	std::vector<Weapon> Owing() const;
	bool Claim(Weapon w);
	bool placed = false;                 // the rules moved the hero, so the host must follow stride.pos
	bool wantSave = false;
	uint32_t worldStamp = 1;             // grows whenever world layers change
	bool travelling = false;             // waiting for the host to stream the destination
	Vec3 travelTo;
	float travelYaw = 0.f;
	Vec3 wind;                           // current gust
	/** Where the next gust in this region will blow, or the one that is blowing. Flags show it. */
	float WindYaw() const { return vane; }
	/** How hard it blows, 0..1. */
	float WindForce() const { return Clamp01(Len(wind) / 900.f); }
	/** A car of World::carriers: where its deck is and how fast it goes. */
	struct Car { int carrier = 0; Vec3 pos, vel; float yaw = 0.f; };
	std::vector<Car> cars;
	std::vector<Placement> masts;        // where a flag flies, and how big it is
	/** The car she stands on, or -1. While it is set, the rules own her position. */
	int Aboard() const { return aboard; }
	/** Lets off the brake of a waiting carrier. False while it is on its way. */
	bool Release(int carrier);
	bool tideHigh = false;
	float tideLeft = 100.f;
	/** The weapon source whose course is being run. */
	const SourceDef* Course() const { for (const SourceDef& s : quests.sources) { if (!trial.source.empty() && s.id == trial.source) { return &s; } } return nullptr; }
	/** What the clock of a trial says under it. */
	std::string TrialLine() const;
	/** Which way the wind of a course blows now: 1 to the right as seen from the mark, -1 to the left. */
	float CourseWay() const;
	std::vector<Vec3> prints;            // visible tracks to a bounty
	std::vector<int> revealed;           // healing supplies shown by Scavenger
	bool hinting = true;

	// Stealth, for the overlay and the poses.
	SlayMark mark;                       // the takedown on offer
	int load = -1;                       // the body on her shoulder
	int lures = kLures;
	float lureT = 0.f;                   // time towards the next stone
	float lit = 0.85f;                   // light on her, 0.55 in deep shade to 1.15 beside a lamp
	bool covered = false;                // low, among reeds
	static constexpr int kLures = 3;
	static constexpr float kOnBeat = 0.07f;   // seconds either side of the lead hoof in which a cut counts as timed
	bool InReeds(const Vec3& p) const;
	std::vector<Post> posts;             // one per outpost
	Scouting scout;
	std::vector<Crossroad> crossings;
	std::vector<Buried> buried;          // at most one per region
	/** Anything that rides past calls this now and then, so that its prints can be read. */
	void Rode(const Vec3& at, const Vec3& dir);
	/** The recovered map that shows this road: a note found in the same region. */
	bool Mapped(const Buried& b) const;
	/** Earth, grass, sand or snow under her. */
	bool SoftGround() const;
	/** The occupied outpost she is in, if any. */
	const Outpost* CampHere() const;
	const Post* PostOf(const Outpost& o) const;
	/** A smith within reach, or a shrine she rests at. Ranks can only be raised there. */
	bool AtSmith() const;
	bool Raise(ArmorSet s, GearSlot g);
	bool Hone(Weapon w);
	bool Wear(ArmorSet s, GearSlot g, bool on);

	// Rarity, finds and trade. GameGear.cpp.
	float Perk(PerkKind k) const { return prog.wardrobe.Perk(k, duel.hero.Current()); }
	int Doses() const { return Tune().healCharges + MoreDoses(); }
	int LureRoom() const { return kLures + static_cast<int>(Perk(PerkKind::StoneLoop)); }
	/** One tier up, with the perk chosen. Needs a smith, a seal and the item's own trial. */
	bool Promote(ArmorSet s, GearSlot g, PerkKind pick);
	bool Promote(Weapon w, PerkKind pick);
	bool Promote(uint32_t find, PerkKind pick);
	bool Raise(uint32_t find);
	bool Salvage(uint32_t find);
	bool HangUp(uint32_t find, Peg where, bool on);
	bool Lock(uint32_t find, bool on);
	bool Pretend(GearSlot g, int set);
	/** One piece of an old school, from wherever it lay. False when he has it already. GameEast.cpp */
	bool GiveOld(ArmorSet s, GearSlot g, const std::string& line);
	int InBox(int place) const;
	/** The stash is one place with many doors: every shrine where she can rest. */
	bool AtStash() const { return !atShrine.empty(); }
	/** Weapons are changed beside a shrine. */
	bool AtRack() const;
	bool Stash(uint32_t find, bool away);
	/** The freed outpost whose trader stands within reach, or null. */
	const Outpost* TraderHere() const;
	Stall StallOf(const Outpost& o) const;
	Stall StallOf(int party) const;
	/** Of whoever this is: the trader of a free outpost, or somebody of the towns. */
	Stall StallOf(const Thing& t) const;
	/** Whoever she trades with: the merchant she stopped on the road, or else the trader beside her. Closed when there is nobody. */
	Stall StallHere() const;
	std::string atTrader;                // the stall that a talk has opened. The interface shows it, LeaveStall closes it
	void LeaveStall();
	/** What a silver costs here: less for every free outpost of the region, for a rescue, and after a good word. */
	float Rate(const Stall& s) const;
	/** What a stall can have besides finds: herbs, salvage, ingot, stones, or a weapon by its id. */
	static bool Known(const std::string& ware);
	/** Finds on the cloth, goods beside it, and one piece of work. The same three at every trader and every merchant. */
	std::vector<Ware> Wares(const Stall& s) const;
	std::vector<Ware> Wares(const Outpost& o) const { return Wares(StallOf(o)); }
	bool Buy(const Stall& s, int ware);
	bool Buy(const Outpost& o, int ware) { return Buy(StallOf(o), ware); }
	std::vector<Bargain> Offers(const Stall& s) const;
	bool Deal(const Stall& s, int offer);
	/** What this trader would ask for next. */
	Contract Work(const Stall& s) const;
	Contract Work(const Outpost& o) const { return Work(StallOf(o)); }
	bool TakeWork(const Stall& s);
	bool TakeWork(const Outpost& o) { return TakeWork(StallOf(o)); }
	bool DropWork();
	bool PayWork();
	static Cost Pay(const Contract& c);
	static std::string Describe(const Contract& c);
	/** Gives a find and says so. */
	void Found(int def, Rarity r, const std::string& where, const Traits* as = nullptr);
	/** Where a find came from, in words. */
	std::string Whence(const Find& f) const;

	/** Somebody who sells anything at all. There is one page for all of them. */
	bool Sells(const Thing& t) const;
	/** Somebody who sells what flies: smiths, the four stalls of the errands, and every trader and merchant beside his cloth. */
	bool Supplies(const Stall& s) const;
	/** One bundle, or as much of it as still fits. The price shrinks with it. */
	int Bundle(Ammo a) const { return std::min(GetAmmo(a).lot, duel.Room(a) - prog.quiver.Of(a)); }
	/** With a trader or a merchant, whatever makes his other goods cheaper or dearer counts here as well. */
	int Price(Ammo a) const;
	bool Buy(Ammo a);
	static constexpr int kMusketPrice = 260;
	/** The gunsmith has one more Gate Musket on the wall. */
	bool MusketForSale() const { return atStall == "gunsmith" && !prog.Owns(Weapon::GateMusket); }
	bool BuyMusket();
	int MusketPrice() const { return Asked(kMusketPrice, Rate(StallHere())); }
	/** She owns something that uses it. */
	bool Uses(Ammo a) const;

	/** A ranged weapon is up, or she is loading one. */
	bool Aiming() const { return (duel.hero.act == Act::Aim || duel.hero.act == Act::Reload) && IsRanged(duel.hero.Current()); }

	// The elements out in the world: GameMarks.cpp.
	MarkRun marks;
	CraftRun craft;
	/** Where the leaf of a craft gate stands now, and how it is turned. */
	Vec3 LeafPos(size_t i, float& yaw) const;
	bool CraftDone(size_t i) const;
	/** What the prompt says in front of one of them. Verb::None when there is nothing left to do. */
	Prompt CraftSays(size_t i) const;
	int markNear = -1;                   // the nearest mark that still waits
	static constexpr int kMarkKey = 100000;
	static constexpr int kWorksKey = 200000;
	static constexpr int kIceKey = 300000;
	static constexpr int kWallKey = 900000;
	/** Ten encounters and a field trial earn the second form of an element. */
	bool FormOpen(Element e) const;
	void TakeElement(Element e) { if (prog.Has(e)) { prog.element = e; ApplyLoadout(); } }
	Vec3 WorksPos(size_t i) const;
	Vec3 RaftPos(size_t i) const;
	int MarksLeft(const std::string& worksId, int& left) const;
	/** Experience for reading the discovery at this place. */
	int NoteWorth(const Vec3& at) const;
	int FieldCount(int& awake) const;

	// What the arts of the weapons find in the world: GameArms.cpp.
	struct Hands final : IWorldThings
	{
		Game* g = nullptr;
		bool Answer(const ThingAsk& ask, WorldThing& out) override;
	};
	Hands hands;
	/** A step of ice that somebody has struck into a wall, for a few seconds. */
	struct Foothold { Vec3 pos; float yaw = 0.f, left = 0.f; };
	std::vector<Foothold> footholds;
	static constexpr int kStepKey = 950000;
	static constexpr int kReachKey = 970000;
	ReachState reachState;

	Game() = default;
	Game(const Game&) = delete;
	Game& operator=(const Game&) = delete;
	bool Setup(World* w, const IWorldProbe* p, std::string_view skillJson, std::string& error);
	/** The seed decides which perks, finds and goods this game rolls. 0 is the same one every time, for tests and pictures. */
	void NewGame(uint32_t seed = 0);
	bool LoadGame(std::string_view main, std::string_view backup, std::string& error);
	std::string SaveText();
	void Tick(float dt, const Pad& pad);
	void SkipIntro();

	/** Movement for the host to apply this frame, before collision. */
	Vec3 HeroVelocity() const;
	Vec3 HeroExtra() const { return stride.Riding() ? Vec3() : (duel.hero.vel + duel.hero.push) * duel.MotionScale() + brush; }
	bool Riding() const { return steed.state == Ride::Ridden; }
	/**
	 * Puts an animal in the world for its first meeting: it stands there, comes closer when Ren keeps still, and is hers
	 * once she holds out a hand. Saves do not hold it. A quest whose last step is Goal::Befriend needs no call, and its animal
	 * is there again after loading.
	 */
	void Introduce(Mount m, const Vec3& at, float facing);
	/** The reward itself: the mount answers from now on, its quest is finished and the game is saved. */
	void Grant(Mount m);
	/** No threats, both feet down. Refunds, travel and loadouts ask for this. */
	bool SafeGround() const;

	// Shrine and menu actions. Each returns false, with a note, when it is not allowed right now.
	bool BuySkill(int node);
	bool BuyRoute(int target);
	int RefundSkill(int node);
	int RefundEverything();
	bool Equip(int slot, Weapon w);
	bool EquipArt(int slot, int art);
	bool SetModifier(Weapon w, int modifier);
	bool SetAlternate(Weapon w, bool on);
	bool Travel(const std::string& id);
	void Arrive();                       // host calls this once the destination has streamed in
	bool Rematch(Boss b);
	void Choose(Ending e);
	void Respawn();

	std::vector<Stop> Stops() const;
	bool MapSeen(const Vec3& p) const;
	/** What the map shows: circles in x and y, with their radius in z. */
	std::vector<Vec3> MapEyes() const;
	Vec3 ThingPos(size_t i) const;       // residents walk
	Vec3 ThingWay(size_t i) const;       // the same without asking for the ground under them
	bool ThingShown(size_t i) const;
	Vec3 Ferry() const;
	float WaterLevel(const Vec3& p) const;
	float Scale() const { return 1.f + 0.05f * static_cast<float>(prog.BossCount()); }
	int XpNext() const { return Progress::CostOf(std::min(prog.level, kMaxLevel - 1)); }
	int Unspent() const { return prog.Points() - book.Count(); }
	bool BossReady(Boss b) const;
	double Clock() const { return clock; }
	/** The hour of the day, 0 to 24, and how to let time pass at once. */
	float Hour() const { return prog.hour; }
	void SetHour(float h) { prog.hour = std::fmod(h + 24.f, 24.f); }
	/** What the running step does with one of its people or animals, for the figures. */
	struct Extra { int key = 0; Look look = Look::Town0; Vec3 pos, vel; float yaw = 0.f; bool low = false; int mule = -1; Piece cart = Piece::Count; Vec3 cartPos; float cartYaw = 0.f; };
	std::vector<Extra> extras;
	/** The safe post a horse was sent ahead to, while she is out of sight. */
	bool PostAt(Vec3& at) const;

	// What the newer stats do outside a fight. Stations, tools and sights of later parts ask here as well.
	float TrailSight() const { return 4500.f * book.Mul(Stat::TrailSight); }
	float Survey(float range) const { return range * book.Mul(Stat::SurveyRange); }
	int RepairYield(int base) const { return static_cast<int>(static_cast<float>(base) * book.Mul(Stat::RepairYield) + 0.5f); }
	int SalvageYield(int base) const { return static_cast<int>(static_cast<float>(base) * book.Mul(Stat::SalvageYield) + 0.5f); }
	float ToolTime(float seconds) const { return seconds * book.Mul(Stat::ToolTime); }

	// The living roads, in GameRoads.cpp.
	Traffic roads;
	bool roaming = true;                 // practice and tests can empty the roads
	std::vector<Passer> passers;
	std::vector<Cart> carts;
	std::vector<Herald> signs;           // heard or seen lately, newest last
	std::vector<Print> tracks;           // tracks in soft ground near her
	std::vector<Vec3> glims;             // lanterns carried in the dark
	std::vector<Hearsay> hearsay;        // what people said, for the map
	float quiet = 0.f;                   // seconds before anybody hostile may turn up again

	// Whoever Ren answers for. GameWards.cpp and GameRescue.cpp.
	std::vector<Ward> wards;
	std::vector<Trek> treks;             // those on their way to a safe place
	int onArm = -1, helping = -1;        // the group of the one on his arm, and the id of the one he helps up
	float blastIn = 99.f, heldT = 0.f;   // seconds until the wind strikes, and after a brace that held
	const Ward* WardOf(int id) const;
	const Ally* AllyOf(int id) const;
	std::string WardName(int id) const;
	/** The word over his head, and whether it is good news. */
	std::string WardSign(const Ward& w, WardTone& tone) const;
	/** Seconds since he fell, or less than nothing while he stands. By the id of an Ally, and by the person of a quest. */
	float Lies(int id) const;
	float LiesThing(int thing) const;
	bool Limps(int party) const;
	bool Scouts(const Party& p) const;
	bool Hung(const Traffic::Haven& h) const;
	/** How many have found their way to a light, up to three. */
	int Guests(const Traffic::Haven& h) const;
	std::vector<Refuge> Refuges() const;
	int barter = -1;                     // the group she is dealing with
	std::vector<Bargain> Offers() const { return barter < 0 ? std::vector<Bargain>() : Offers(StallOf(barter)); }
	bool Deal(int offer) { return barter >= 0 && Deal(StallOf(barter), offer); }
	/** True for whoever has a cloth to lay out. Farmers and travellers only talk. */
	bool Sells(const Stall& s) const;
	/** Two in every six minutes and a half, the road stays empty of enemies whatever happens. */
	bool CalmRide() const;
	/** A gun, or anything as loud. Animals bolt, people run, and everyone hostile in reach turns his head. */
	void Loud(const Vec3& at, float reach);
	const char* HunterName(Region r) const;
	bool HunterAlive(Region r) const;
	/** The three signs of a hunter that are still to be read in the world. */
	bool ClueShown(const Traffic::Clue& c) const;
	std::string PasserName(int party) const;

	// The sky and the people under it, in GamePeople.cpp.
	Sky sky;
	std::vector<Folk> folk;              // one for each thing in the world
	std::vector<Passer> keepers;         // lantern keepers at dusk
	/** How brightly a street lantern burns: 1 once it was lit, a dull glow by day. */
	float LampGlow(size_t lamp) const;
	const std::vector<Vec3>& Lamps() const { return lamps; }
	/** Share of her noise that is left under thunder, in snow and in heavy rain. */
	float Muffle() const;
	bool Soft(const Vec3& p) const;      // ground that keeps a footprint
	void NewNight();
	void NewWatch();

private:
	/** Somewhere else altogether: no animal comes along, and every one of them has rested. */
	void Place(const Vec3& p, float yaw);
	/** In front of the shrine she rested at last. False when there is none. */
	bool AtRest(Vec3& p, float& yaw) const;
	/** Only Ren, a few steps away. What stands about her stays. */
	void SetDown(const Vec3& p, float yaw);
	void ApplyLoadout();
	void ApplyWorld();
	void Say(NoteKind k, std::string a, std::string b = {}) { notes.push_back({k, std::move(a), std::move(b)}); }
	void GiveXp(int amount, const char* why);
	void Drain();
	void Spawn(float dt);
	void MoveFoes(float dt);
	void Bosses();
	void FindPrompt();
	void Interact();
	void Rest(const Thing& t);
	void Trials(float dt);
	void StartTrial(const Thing& t);
	bool StartCourse(const Thing& t);
	/** 1 won, -1 lost, 0 still on. `why` says what went wrong. */
	int CourseTick(float dt, std::string& why);
	void CoursePrompt();
	void CourseTouch(int lamp);
	void CourseWind(float dt);
	/** Says what a bounty has up his sleeve when the fight begins. */
	void Twists();
	std::set<std::string> twisted;
	void Board(const Thing& t);
	void Tracks(float dt);
	void Weather(float dt);
	void Wheel(float dt, const Pad& pad);
	void RideKey();
	void Whistle();
	void MountUp();
	void StepDown();
	void Unseat(const Vec3& horse, float facing);
	bool SaddleStrike();
	void Steeds(float dt);
	// Rider, in SkillsRider.cpp.
	void Reining(StrideInput& si) const;
	/** The speed she keeps when she mounts out of a run, or nothing. */
	Vec3 RunningStart() const;
	/** Homeward: a whistle right after a running dismount sends the horse ahead instead of calling her. */
	bool SendHome();
	/** Brings the horse out at the post she was sent to once Ren is near. */
	void Posted();
	float homeT = 0.f, swing = 0.f, swingTo = 0.f;
	void SendOff();
	void Meetings(float dt);
	/** Gives the nearest animal that waits to be met a body. There is only one at a time. */
	void Appear();
	void MeetPrompt(float& best);
	bool Clear(const Vec3& a, const Vec3& b) const;
	void Shade(float dt, const Pad& pad);
	void Lesson();                   // GameDodge.cpp
	void Opening();
	void Tumble();
	// Scout, in SkillsScout.cpp.
	void FindWays();
	void Scout(float dt);
	void Slain(const Event& e);
	void Listen(float dt);
	void Spy(float dt);
	void Exits();
	void Waymarks();
	struct Rider { Vec3 at, dir; double when; };
	std::vector<Rider> riders;
	void Bodies();
	void PutDown();
	void Garrison(float dt);
	void Haul(float dt);
	void Stand(float dt);
	void CarPrompt(float& best);
	void Grip(const Pad& pad, HeroInput& hi);
	void Provision(const Thing& shrine);
	void Hand(Weapon w, int rounds, const char* from);
	void Pay();
	void Gifts();
	void Claims();
	void TakeBack();
	void Armory(const Outpost& o);
	void Rounds(int lots);
	void HearShot(const Event& e);
	void Frame(const Pad& pad, LensInput& li);
	Vec3 Rein(const Vec3& move) const;
	float hush = 0.f;                    // seconds in which her steps make no sound
	void Man(size_t i);
	void Liberate(size_t i);
	void CampPrompt(float& best);
	void CampUse();
	// GameEast.cpp: the armor of the old schools
	void EastTick(float dt);
	void EastPrompt(float& best);
	void EastUse();
	float eastT = 1.f;
	bool CanAct(const char* what);
	void MarksReset();
	void ArmsReady();
	void ArmsReset();
	bool ArmsFind(const ThingAsk& q, WorldThing& out) const;
	bool ArmsUse(const ThingAsk& q, WorldThing& out);
	static bool ArmsFit(int tag, const WorkMark& m, bool done);
	/** What was done in the step of the fight reaches the world after it. */
	void ArmsWork(float dt);
	/** One piece of the scenery that a weapon knows how to use. `up` and `down`: how far it reaches above and below `pos`. */
	struct Fixture { Vec3 pos, dir; float radius = 60.f, up = 0.f, down = 0.f; int id = 0; Layer layer = Layer::Always; };
	std::vector<std::vector<Fixture>> fixtures;   // beside the tags
	struct Deed { int id = 0; Vec3 at, dir; Weapon by = Weapon::Count; };
	std::vector<Deed> deeds;
	std::map<int, double> spent;         // what has burst, and until when
	std::set<int> loosed;                // encounters whose captive is out of his chains
	std::vector<float> braked;           // seconds a tether holds each carrier
	float rescueT = 0.f, patrolT = 0.f;  // seconds in which a rescue still counts, and in which the tracks of a patrol are called up
	size_t rescues = 0;
	void MarksReady(const Pad& pad);
	// GameReach.cpp: bells, hanging loads and plates.
	void ReachReset();
	void ReachReady();
	void ReachTick(float dt);
	void ReachSolids();
	/** `p`, or the nearest standing room on top of or beside whatever has risen there since. */
	Vec3 Roomy(const Vec3& p) const;
	void MarksTick(float dt);
	// GameCraft.cpp
	void CraftReset();
	void CraftRest();
	void CraftSolid(size_t i);
	void CraftPrompt(float& best);
	bool CraftUse();
	void CraftTick(float dt);
	void CraftLine(size_t i, float dt);
	void CraftBeam(float dt);
	void CraftWalk(float dt);
	void CraftSound(const char* id, const Vec3& at, float volume);
	void MarkDone(size_t i);
	bool Answers(size_t i, float dt);
	void Freeze(size_t i);
	void Ice(float dt);
	/** Puts an animal on the bank at `p`, beside whoever stands there already. */
	void Ashore(Steed& s, const Vec3& p, float yaw);
	void Herd(float dt);
	void Solids();
	void Bowls();
	void StartField(const Thing& t);
	int FieldTick();
	void FieldDone(Element e);
	size_t lampBase = 0;
	uint32_t markTold = 0u;
	std::string Voice(const Thing& t) const;
	// GameStory.cpp: what the longer steps, decisions, stalls and changed places need.
	void Story(float dt);
	/** True when both hands are full and nothing else can be done. `best` is how near the thing is that he could take up or decide on. */
	bool StoryPrompt(float& best);
	void SitPrompt();
	bool StoryUse();
	void PlaceFolk(bool now);
	void Hails();
	void SetDown(bool gently);
	void CityNoise(float dt);
	void Landed();
	Vec3 Tread(const Vec3& from, const Vec3& dir, float far, float wide = 26.f) const;
	bool WorkCarry(const QuestDef& d, const QuestStep& s, float dt);
	bool WorkEscort(const QuestDef& d, const QuestStep& s, float dt);
	bool WorkDefend(const QuestDef& d, const QuestStep& s, float dt);
	bool WorkHerd(const QuestDef& d, const QuestStep& s, float dt);
	bool declined = false;
	float noiseT = 9.f, placeT = 0.f;
	bool Raised(const char* name, Rarity r, PerkKind pick);
	int MoreDoses() const { return quests.ExtraHeals() + static_cast<int>(Perk(PerkKind::FifthDose)); }
	void GearEvent(const Event& e);
	void GearTick(float dt);
	void Credit(Home h, int n);
	void Work(Job j, int n);
	void Hunted();
	void Trophy(Boss b, bool first);
	void Owed();
	bool Reward(const std::string& source, int seals, Rarity least);
	void Muster(const Encounter& e, int id);
	static void Lead(Fighter& f, const char* title);
	void Scattered(int n);
	/** The last ordinary man of three or more does not stay to find out. */
	static bool Breaks(const Fighter& f, int many) { return many >= 3 && f.aware && !f.elite && !f.title && f.act == Act::Free; }
	/** They were saved, or paid, by her. Both survive a save. */
	bool Owes(int party) const;
	void Befriend(int party);
	/** He runs for his own skin, and not to fetch somebody. */
	bool Flees(const Fighter& f) const;
	void PatrolTracks();
	std::vector<Vec3> trail;             // where a fleeing foe has run
	float trailT = 0.f, trailStep = 0.f, ridden = 0.f;
	int blocks = 0, castHits = 0;        // what has been counted of Duel's own

	void Wards(float dt, const Pad& pad);
	void Squalls(float dt, const Pad& pad);
	void Hide(Ward& w, Ally& a, float dt);
	void Dodge(Ward& w, Ally& a, float dt);
	void Nudge(const Ward& w, Ally& a, const Vec3& dir, float far);
	bool FindCover(const Vec3& from, std::vector<Vec3>& way) const;
	bool InView(const Vec3& p) const;
	bool InLane(const Fighter& f, const Ally& a) const;
	bool Fallen(int id, float dt);
	bool Steady(int id) const;
	bool Kept(int id) const;
	bool WardPrompt();
	void WardUse();
	Trek& SetOut(int party, const Vec3& from);
	void Limp(size_t i, float dt);
	void Freed(size_t i);
	void Reached(size_t i, const Refuge& r);
	void Forsake(size_t i, const char* what, const char* why);
	void Again(Trek& t, const Passer& him);
	void Strays();
	void Lend(StrideInput& si) const;
	bool Crowded(const Vec3& p) const;
	std::string Directions();
	void ToldOf(std::vector<Vec3>& eyes) const;
	void HavenPrompt(float& best);
	void HavenUse(int i);
	void Gathered(Region r);
	void HavenGlow();
	int offered = -1, cleanSeen = 0;     // whom the prompt is about, and the clean finishers that were counted
	float shoutT = 0.f, letGo = 0.f, squallT = 5.f, braceT = 9.f, buffet = 0.f;
	bool guards = false;

	void Travellers(float dt, const Pad& pad);
	void DealRoads(bool fresh);
	void FoldRoads(bool bodies);
	void KeepRoads();
	void FetchRoads();
	bool InSight(const Vec3& p) const;
	bool MayShow(const Party& p, const Vec3& at, bool foes) const;
	Vec3 Station(const Party& p, const Member& m, int k, const Vec3& mid, const Vec3& dir) const;
	bool Firm(Vec3& p, float width) const;
	void Show(size_t i);
	void Fold(size_t i);
	void March(size_t i, float dt);
	void Settle(size_t i);
	void Send(size_t i, int man, bool help);
	void Carry(size_t e, float dt);
	void Warned(const Errand& e);
	void Unhorse(Fighter& f, bool thrown);
	void Passing(size_t i, float dt);
	void Wheels(float dt);
	void Omens(float dt);
	void Tell(Omen what, const Vec3& at);
	void Prints(float dt);
	void RoadPrompt(float& best);
	bool RoadUse();
	/** The nearest place with a roof over it that somebody can walk straight to. */
	bool DryPlace(const Vec3& from, Vec3& out) const;
	bool Tread(Vec3& pos, float& yaw, Vec3& vel, const Vec3& goal, float speed, float turn, float width, float dt) const;
	void News(const Stall& s);
	std::string Greeting(const Stall& s) const;
	void Riders();
	void Mark(const Vec3& at, float seconds, const std::string& what, int party = -1);
	void Skies(float dt);
	void People(float dt);
	void PlanKeepers();
	void Keepers(float dt);
	struct Trace { Vec3 pos; float yaw = 0.f; double wash = 0.0; bool hoof = false; };
	std::vector<Trace> trace;            // where she walked on soft ground
	std::vector<double> washed;          // the ground's age every few seconds, newest last
	std::vector<std::pair<Vec3, float>> cleared;   // places where she won a fight, and when
	float washT = 0.f, omenT = 0.f, printT = 0.f, folkT = 0.f, wadeT = 0.f, showT = 0.f;
	int lastShot = 0, haggled = -1, haggle = 0;
	int cartId = 1, felled = 0;          // felled: how many fell in this fight
	std::vector<std::vector<Vec3>> circuits;   // the ways of the lantern keepers
	std::vector<std::vector<float>> roundAt;
	std::vector<std::pair<int, float>> lampOn;   // for each lamp its keeper, or -1, and how far along his way it hangs
	std::vector<bool> lampPost;          // hangs from a street post, so somebody lights it

	struct Live { bool out = false, beaten = false; float walk = 0.f; int many = 0; bool fled = false; };
	std::vector<Live> live;
	std::set<std::string> taken;         // supplies used since the last rest
	double clock = 0.0;
	float safeT = 0.f, saveT = 0.f, tracksT = 0.f, lanternT = 0.f, gustT = 6.f;
	int rematch = -1, lastBoss = -1, spoke = 0;
	Region here = Region::Count;
	Vec3 brush;                          // gentle push away from bodies
	std::vector<float> run;              // how far along its line each carrier is
	std::vector<int> bound;              // which way it goes: 1, -1, or 0 while it waits
	int aboard = -1;
	Vec3 foot;                           // where she stands on it, in its own axes
	float vane = 0.f;
	bool postBoss = false;
	Vec3 postPos;
	Vec3 dry;                            // the last place a ridden horse stood with dry feet
	float crowdT = 0.f, crowd = 1e9f, noise = 0.f;
	float herdT = 0.f;                   // until an animal in a bad place looks for a better one again
	float mountT = 0.f;                  // a mount key pressed a little early
	std::vector<Vec3> lamps, reeds;      // from the placed pieces
	float litT = 0.f, litWant = 0.85f;
	bool wasDrawn = false;
	uint32_t castMask = 0u;              // powers that touched someone in this fight
};
/** What a waiting mark tells someone who owns its element. */
AFTERBELLRULES_API const char* MarkHint(const WorkMark& m);
/** The deck of a spliced crossing: in how many pieces it hangs, and where it is at k from 0 to 1. */
AFTERBELLRULES_API int SpanPieces(const Craftwork& c);
AFTERBELLRULES_API Vec3 SpanAt(const Craftwork& c, float k);
} // namespace ab
