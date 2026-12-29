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
	bool ranged = false, reload = false, shoulder = false;              // draw or lower the ranged weapon, load it, change sides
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
	float scare = 0.f;                   // seconds in which a shot nearby is reason enough to ring
	int runner = -1, alive = 0, aware = 0;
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
	std::string atStall;                 // the same for somebody who sells arrows and shot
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

	/** Somebody who sells what flies. */
	bool Sells(const Thing& t) const;
	/** One bundle, or as much of it as still fits. The price shrinks with it. */
	int Bundle(Ammo a) const { return std::min(GetAmmo(a).lot, duel.Room(a) - prog.quiver.Of(a)); }
	int Price(Ammo a) const { const AmmoDef& d = GetAmmo(a); return (d.price * std::max(Bundle(a), 0) + d.lot - 1) / d.lot; }
	bool Buy(Ammo a);
	static constexpr int kMusketPrice = 260;
	/** The gunsmith has one more Gate Musket on the wall. */
	bool MusketForSale() const { return atStall == "gunsmith" && !prog.Owns(Weapon::GateMusket); }
	bool BuyMusket();
	/** She owns something that uses it. */
	bool Uses(Ammo a) const;

	/** A ranged weapon is up, or she is loading one. */
	bool Aiming() const { return (duel.hero.act == Act::Aim || duel.hero.act == Act::Reload) && IsRanged(duel.hero.Current()); }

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
	bool ThingShown(size_t i) const;
	Vec3 Ferry() const;
	float WaterLevel(const Vec3& p) const;
	float Scale() const { return 1.f + 0.05f * static_cast<float>(prog.BossCount()); }
	int XpNext() const { return Progress::CostOf(std::min(prog.level, kMaxLevel - 1)); }
	int Unspent() const { return prog.Points() - book.Count(); }
	bool BossReady(Boss b) const;
	double Clock() const { return clock; }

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
	void Grip(const Pad& pad, HeroInput& hi);
	void Provision(const Thing& shrine);
	void Hand(Weapon w, int rounds, const char* from);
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
	bool CampPrompt();
	void CampUse();
	bool CanAct(const char* what);
	std::string Voice(const Thing& t) const;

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
	bool wasDrawn = false;
	uint32_t castMask = 0u;              // powers that touched someone in this fight
};
} // namespace ab
