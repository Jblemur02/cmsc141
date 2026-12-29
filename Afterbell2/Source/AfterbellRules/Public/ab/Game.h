#pragma once
#include "ab/Duel.h"
#include "ab/Lens.h"
#include "ab/Progress.h"
#include "ab/Quests.h"
#include "ab/Roads.h"
#include "ab/Sky.h"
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

enum class Verb : uint8_t { None, Rest, Pray, Survey, Ring, Asleep, Talk, Use, Read, Take, Trial, Whistle, Choose, Wake, Carry, Drop, Cut, Key, Open, Hail, Loot, Study };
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
struct Sign { Omen what = Omen::Bell; Vec3 at; float metres = 0.f, t = 0.f; };
struct Print { Vec3 pos; float yaw = 0.f, wear = 0.f; int kind = 0; };   // kind 0 foot, 1 hoof, 2 paw, 3 wheel. wear 0 fresh, 1 gone
struct Hearsay { Vec3 pos; float left = 0.f; std::string what; int party = -1; };
struct Offer { std::string text; int price = 0; bool can = true; };
/** Where a resident is while he is not on his usual walk. */
struct Folk
{
	enum class Mood : uint8_t { Stroll, Shelter, Flee, Part, Back };
	Mood mood = Mood::Stroll;
	Vec3 pos, goal, roof;
	float yaw = 0.f, t = 0.f;
	bool looked = false, roofed = false; // a dry place was looked for, and found
};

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
	bool InReeds(const Vec3& p) const;
	std::vector<Post> posts;             // one per outpost
	/** The occupied outpost she is in, if any. */
	const Outpost* CampHere() const;
	const Post* PostOf(const Outpost& o) const;
	/** A smith within reach, or a shrine she rests at. Ranks can only be raised there. */
	bool AtSmith() const;
	bool Raise(ArmorSet s, GearSlot g);
	bool Hone(Weapon w);
	bool Wear(ArmorSet s, GearSlot g, bool on);

	Game() = default;
	Game(const Game&) = delete;
	Game& operator=(const Game&) = delete;
	bool Setup(World* w, const IWorldProbe* p, std::string_view skillJson, std::string& error);
	void NewGame();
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
	Vec3 ThingPos(size_t i) const;       // residents walk
	bool ThingShown(size_t i) const;
	Vec3 Ferry() const;
	float WaterLevel(const Vec3& p) const;
	float Scale() const { return 1.f + 0.05f * static_cast<float>(prog.BossCount()); }
	int XpNext() const { return Progress::CostOf(std::min(prog.level, kMaxLevel - 1)); }
	int Unspent() const { return prog.Points() - book.Count(); }
	bool BossReady(Boss b) const;
	double Clock() const { return clock; }

	// The living roads, in GameRoads.cpp.
	Traffic roads;
	bool roaming = true;                 // practice and tests can empty the roads
	std::vector<Passer> passers;
	std::vector<Cart> carts;
	std::vector<Sign> signs;             // heard or seen lately, newest last
	std::vector<Print> marks;            // tracks in soft ground near her
	std::vector<Vec3> glims;             // lanterns carried in the dark
	std::vector<Hearsay> hearsay;        // what people said, for the map
	float quiet = 0.f;                   // seconds before anybody hostile may turn up again
	int barter = -1;                     // the group she is dealing with
	std::vector<Offer> Offers() const;
	bool Deal(int offer);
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
	void Shade(float dt, const Pad& pad);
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

	void Travellers(float dt, const Pad& pad);
	void DealRoads(bool fresh);
	void FoldRoads(bool bodies);
	void KeepRoads();
	void FetchRoads();
	bool InSight(const Vec3& p) const;
	bool MayShow(const Party& p, const Vec3& at, bool foes) const;
	Vec3 Station(const Party& p, const Member& m, int k, const Vec3& mid, const Vec3& dir) const;
	bool Footing(Vec3& p, float width) const;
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
	float RoadPrompt();
	bool RoadUse();
	/** The nearest place with a roof over it that somebody can walk straight to. */
	bool DryPlace(const Vec3& from, Vec3& out) const;
	bool Tread(Vec3& pos, float& yaw, Vec3& vel, const Vec3& goal, float speed, float turn, float width, float dt) const;
	void News(int party);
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
	std::vector<std::vector<Vec3>> rounds;   // the ways of the lantern keepers
	std::vector<std::vector<float>> roundAt;
	std::vector<std::pair<int, float>> lampOn;   // for each lamp its keeper, or -1, and how far along his way it hangs
	std::vector<bool> lampPost;          // hangs from a street post, so somebody lights it

	struct Live { bool out = false, beaten = false; float walk = 0.f; };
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
