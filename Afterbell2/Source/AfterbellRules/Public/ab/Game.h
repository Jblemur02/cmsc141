#pragma once
#include "ab/Duel.h"
#include "ab/Lens.h"
#include "ab/Progress.h"
#include "ab/Quests.h"
#include "ab/Stride.h"
#include "ab/World.h"

namespace ab
{
/** One frame of player intent, already mapped from keyboard, mouse or gamepad. Fields without "Held" are presses. */
struct Pad
{
	Vec3 move;                       // world direction, 0..1
	float turn = 0.f, look = 0.f;    // camera, in degrees
	bool sprint = false, jump = false, jumpHeld = false, slide = false, slideHeld = false, dodge = false;
	bool light = false, lightHeld = false, heavy = false, heavyHeld = false, guard = false, lock = false;
	bool echo = false, echoHeld = false, awaken = false, swap = false, sheathe = false, heal = false, interact = false;
	int art = -1, cycle = 0;
	bool mount = false, cast = false, takedown = false, lure = false;   // taps
	bool takedownHeld = false;
	int wheel = 0;                   // 1 while the element key is held, 2 for the mount key
	float pointX = 0.f, pointY = 0.f; // pointer movement inside a wheel, right and up
};

enum class Verb : uint8_t { None, Rest, Pray, Survey, Ring, Asleep, Talk, Use, Read, Take, Trial, Whistle, Choose, Wake, Carry, Drop, Cut, Key, Open };
struct Prompt { Verb verb = Verb::None; int thing = -1; std::string text; };

enum class Phase : uint8_t { Title, Intro, Play, Dead };

constexpr int kCamps = 1000;             // encounter ids of outposts start here
/** One garrison while Ren is near it. */
struct Post
{
	bool out = false, rang = false, cut = false, helped = false, captain = true;
	float toll = 0.f, relief = 0.f, wait = 0.f;
	int runner = -1, alive = 0, aware = 0;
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
struct Crossing { Vec3 pos; std::vector<Vec3> arms; };
/** A way that no map shows any more. It ends at a shrine that is hard to find. */
struct Buried { std::string id; Region region = Region::Crownreach; std::vector<Vec3> way; int thing = -1; };
/** One thing on a trader's cloth. */
struct Ware { int def = 0; Rarity rarity = Rarity::Common; int price = 0; bool sold = false; std::string id; Traits traits; };

/** A running trial or practice bout. */
struct Trial
{
	std::string id;
	bool race = false;
	int wave = 0;
	float t = 0.f, limit = 0.f, gap = 0.f;
	size_t mark = 0;
	std::vector<Vec3> course;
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
	LockOn lock;
	ViewOptions view;
	Trial trial;
	Phase phase = Phase::Title;
	float phaseT = 0.f;

	Steed steed;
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
	bool choosing = false;               // the Ferryman's question is open
	bool placed = false;                 // the rules moved the hero, so the host must follow stride.pos
	bool wantSave = false;
	uint32_t worldStamp = 1;             // grows whenever world layers change
	bool travelling = false;             // waiting for the host to stream the destination
	Vec3 travelTo;
	float travelYaw = 0.f;
	Vec3 wind;                           // current gust
	bool tideHigh = false;
	float tideLeft = 100.f;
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
	std::vector<Crossing> crossings;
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
	/** The stash is one place with many doors: every shrine where she can rest. */
	bool AtStash() const { return !atShrine.empty(); }
	/** Weapons are changed beside a shrine. */
	bool AtRack() const;
	bool Stash(uint32_t find, bool away);
	/** The freed outpost whose trader stands within reach, or null. */
	const Outpost* TraderHere() const;
	std::string atTrader;                // set when a talk opens the stall, cleared by the interface
	std::vector<Ware> Wares(const Outpost& o) const;
	bool Buy(const Outpost& o, int ware);
	/** What this trader would ask for next. */
	Contract Work(const Outpost& o) const;
	bool TakeWork(const Outpost& o);
	bool DropWork();
	bool PayWork();
	static Cost Pay(const Contract& c);
	static std::string Describe(const Contract& c);
	/** Gives a find and says so. */
	void Found(int def, Rarity r, const std::string& where, const Traits* as = nullptr);
	/** Where a find came from, in words. */
	std::string Whence(const Find& f) const;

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
	bool ThingShown(size_t i) const;
	Vec3 Ferry() const;
	float WaterLevel(const Vec3& p) const;
	float Scale() const { return 1.f + 0.05f * static_cast<float>(prog.BossCount()); }
	int XpNext() const { return Progress::CostOf(std::min(prog.level, kMaxLevel - 1)); }
	int Unspent() const { return prog.Points() - book.Count(); }
	bool BossReady(Boss b) const;
	double Clock() const { return clock; }
	/** The safe post a horse was sent ahead to, while she is out of sight. */
	bool PostAt(Vec3& at) const;

	// What the newer stats do outside a fight. Stations, tools and sights of later parts ask here as well.
	float TrailSight() const { return 4500.f * book.Mul(Stat::TrailSight); }
	float Survey(float range) const { return range * book.Mul(Stat::SurveyRange); }
	int RepairYield(int base) const { return static_cast<int>(static_cast<float>(base) * book.Mul(Stat::RepairYield) + 0.5f); }
	int SalvageYield(int base) const { return static_cast<int>(static_cast<float>(base) * book.Mul(Stat::SalvageYield) + 0.5f); }
	float ToolTime(float seconds) const { return seconds * book.Mul(Stat::ToolTime); }

private:
	void Place(const Vec3& p, float yaw);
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
	void Shade(float dt, const Pad& pad);
	// Scout, in SkillsScout.cpp.
	void FindWays();
	void Scout(float dt);
	void Slain(const Event& e);
	void Listen(float dt);
	void Spy(float dt);
	void Exits();
	void Prints();
	struct Rider { Vec3 at, dir; double when; };
	std::vector<Rider> riders;
	void Bodies();
	void PutDown();
	void Garrison(float dt);
	float hush = 0.f;                    // seconds in which her steps make no sound
	void Man(size_t i);
	void Liberate(size_t i);
	bool CampPrompt();
	void CampUse();
	bool CanAct(const char* what);
	std::string Voice(const Thing& t) const;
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
	void Scattered(const Encounter& e, int id);
	void PatrolTracks();
	std::vector<Vec3> trail;             // where a fleeing foe has run
	float trailT = 0.f, trailStep = 0.f, ridden = 0.f;
	int blocks = 0, castHits = 0;        // what has been counted of Duel's own

	struct Live { bool out = false, beaten = false; float walk = 0.f; int many = 0; bool fled = false; };
	std::vector<Live> live;
	std::set<std::string> taken;         // supplies used since the last rest
	double clock = 0.0;
	float safeT = 0.f, saveT = 0.f, tracksT = 0.f, lanternT = 0.f, gustT = 6.f;
	int rematch = -1, lastBoss = -1, spoke = 0;
	Region here = Region::Count;
	Vec3 brush;                          // gentle push away from bodies
	bool postBoss = false;
	Vec3 postPos;
	Vec3 dry;                            // the last place a ridden horse stood with dry feet
	float crowdT = 0.f, crowd = 1e9f, noise = 0.f;
	float mountT = 0.f;                  // a mount key pressed a little early
	std::vector<Vec3> lamps, reeds;      // from the placed pieces
	float litT = 0.f, litWant = 0.85f;
	uint32_t castMask = 0u;              // powers that touched someone in this fight
};
} // namespace ab
