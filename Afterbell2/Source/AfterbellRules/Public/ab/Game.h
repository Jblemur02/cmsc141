#pragma once
#include "ab/Duel.h"
#include "ab/Figure.h"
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

enum class Verb : uint8_t { None, Rest, Pray, Survey, Ring, Asleep, Talk, Use, Read, Take, Trial, Whistle, Choose, Wake, Carry, Drop, Cut, Key, Open,
	Lift, Place, Decide, Sit };               // a thing for both hands, where it belongs, one side of a choice, and waiting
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
	/** "Not yet." He asks again when Ren turns to him, or comes back. */
	void Later() { choosing = false; declined = true; }
	/** A decision that waits to be confirmed: the choice, and the side he is about to take. */
	struct Doubt { std::string choice; int side = 0; };
	Doubt asking;
	/** What he says to that. No leaves everything as it is. */
	void Answer(bool yes);
	std::string stall;                   // whose goods he is looking at
	std::vector<StallGood> Goods() const { return stall.empty() ? std::vector<StallGood>() : quests.Stock(stall); }
	bool BuyGood(size_t i);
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
	/** The hour of the day, 0 to 24, and how to let time pass. There is no night yet, so it stands still until somebody waits for another hour. */
	float Hour() const { return hour; }
	void SetHour(float h) { hour = std::fmod(h + 24.f, 24.f); }
	/** What the running step does with one of its people or animals, for the figures. */
	struct Extra { int key = 0; Look look = Look::Town0; Vec3 pos, vel; float yaw = 0.f; bool low = false; int mule = -1; Piece cart = Piece::Count; Vec3 cartPos; float cartYaw = 0.f; };
	std::vector<Extra> extras;

private:
	void Place(const Vec3& p, float yaw);
	/** In front of the shrine she rested at last. False when there is none. */
	bool AtRest(Vec3& p, float& yaw) const;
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
	void Shade(float dt, const Pad& pad);
	void Bodies();
	void PutDown();
	void Garrison(float dt);
	void Haul(float dt);
	void Stand(float dt);
	bool CarPrompt();
	float hush = 0.f;                    // seconds in which her steps make no sound
	void Man(size_t i);
	void Liberate(size_t i);
	bool CampPrompt();
	void CampUse();
	bool CanAct(const char* what);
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
	float hour = 15.f, noiseT = 9.f, folkT = 0.f;

	struct Live { bool out = false, beaten = false; float walk = 0.f; };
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
	float mountT = 0.f;                  // a mount key pressed a little early
	std::vector<Vec3> lamps, reeds;      // from the placed pieces
	float litT = 0.f, litWant = 0.85f;
	uint32_t castMask = 0u;              // powers that touched someone in this fight
};
} // namespace ab
