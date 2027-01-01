#pragma once
#include "ab/Choices.h"
#include "ab/Folk.h"
#include "ab/Progress.h"
#include "ab/Sources.h"
#include "ab/World.h"

namespace ab
{
enum class Goal : uint8_t
{
	Reach, Talk, Use, Clear, Slay, SlayAny, Bells, Race, Guide, Deliver, Choose,
	Decide,   // one of the two things a choice offers
	Read,     // discoveries, whenever they were read
	Parts,    // other quests, which begin with this step and may be done in any order
	Carry,    // things that take both hands, to one place
	Escort,   // somebody who walks a road
	Hunt,     // signs in their order, and what left them
	Defend,   // a place, through waves
	Herd,     // animals, from the saddle
	Order,    // things in the right order
	Wait,     // for the tide, the hour or the wind
	Befriend, // an animal, on foot. The target is a mount's id
	Trail,    // signs that lead somewhere, none of which has to be read. What counts is the encounter in `foes`, the named hunter in `hunted`, or the thing `to`
	Trial,    // a trial stone, whenever it was won
};
enum class QuestKind : uint8_t { Main, Deed, Side };

struct QuestStep
{
	Goal goal = Goal::Reach;
	const char* text = "";
	std::vector<std::string> targets;    // thing or encounter ids
	int need = 0;                        // 0 means every target
	float seconds = 0.f;                 // limit for races and deliveries
	Vec3 at;                             // marker, and the goal for Reach
	float reach = 0.f;
	Boss boss = Boss::Count;

	// What the longer kinds of step need. Private/QuestKit.h has a function for each that fills these in.
	std::string id;                      // saved. Every step of a long quest should have one
	const char* chapter = "";            // a new part of the story begins here, and this is what it is called
	std::string fact;                    // done as soon as this is known, whatever else the step asks
	bool (*met)(const Progress&) = nullptr; // the same for what the progress already shows
	Boss also = Boss::Count;             // Slay: and this one
	Region enter = Region::Count;        // Reach: anywhere in this region
	std::string choice;                  // Decide
	std::string to;                      // Carry: the thing it is brought to
	std::string who;                     // Escort: the one who walks. Defend: the one who has to live. Deliver: who starts the clock, if it is not the giver
	std::vector<Vec3> way;               // Escort and Herd: from where it starts to where it ends. Escort: every point is a place to try again from
	std::vector<std::string> foes;       // encounters that are only out during this step. Hunt: the first is the quarry
	std::vector<std::vector<Foe>> waves; // Defend
	std::string until;                   // Wait: low-tide, high-tide, dusk, night, dawn, calm, wind
	std::string trouble;                 // said when it goes wrong
	bool fragile = false;                // Carry: breaks in a fall or under a blow
	int beast = 0;                       // Herd: 0 mules, 1 deer
	Piece behind = Piece::Count;         // Escort: the cart that rolls behind
	std::string hunted;                  // Trail: a named hunter of the roads
};
/** A place the player can fast travel to besides the six shrines. */
struct Stop { const char* id; const char* name; Vec3 pos; float yaw; };

struct QuestDef
{
	std::string id, name, giver;
	QuestKind kind = QuestKind::Side;
	Region region = Region::Crownreach;
	std::vector<QuestStep> steps;
	int xp = 300;
	int silver = 0, salvage = 0;         // what they can spare. Whoever gives a weapon gives nothing besides
	std::string thanks;                  // what the giver says afterwards
	std::string change;                  // what is different in the world
	std::vector<Layer> on, off;
	std::vector<std::string> quiet;      // encounters that no longer appear
	std::string stop;                    // unlocked travel stop
	int heals = 0;                       // extra healing charges
	Weapon gift = Weapon::Count;         // handed over at the end, with what it needs
	int rounds = 0;
	int mount = -1;                      // the Mount this quest is about. With a Befriend step it is met in the middle of it, and without one it waits there once the quest is done
	Vec3 stands;                         // where that animal waits to be met, and which way it looks
	float faces = 0.f;
	bool early = false;                  // it can be seen there before the quest has come that far
	std::string part;                    // the quest this is a part of. It has no giver, and the journal shows it there
	std::string when;                    // its giver keeps it to himself until this holds
	std::string begins;                  // it begins on its own as soon as this holds, for quests that nobody gives: a warning read, a grave found
};
/** What a running step needs besides its save. A reload starts it again from there. */
struct QuestRun
{
	int step = -1;
	std::vector<Vec3> pos, vel;          // the one who walks, or the herd
	std::map<std::string, Vec3> lies;    // where a thing was set down
	float t = 0.f, away = 0.f, hp = 100.f;
	int wave = -1;
	bool on = false, hurt = false;
	float left = 1e9f, stuck = 0.f;      // the nearest he has been to his next milestone, and for how long he has come no nearer
};

enum class NoteKind : uint8_t { Toast, Title, Quest, QuestDone, Reward, Talk, Denied, Save, Hint, Choice, Ending };
struct Note { NoteKind kind; std::string a, b; };

/** All quest rules. State lives in Progress, so a reload resumes exactly where it was. */
class AFTERBELLRULES_API QuestLog
{
public:
	std::vector<QuestDef> defs;
	std::vector<Stop> stopDefs;
	std::vector<Note> notes;             // drained by the game
	int xpEarned = 0;                    // drained by the game
	bool changed = false;                // world layers need another look
	std::vector<std::string> finished;   // drained by the game, which hands over the gifts

	// Live, unsaved state of timed steps. A reload restarts them.
	std::string timed;                   // quest that owns the clock
	float clock = 0.f, limit = 0.f;
	size_t mark = 0;                     // next race flag
	std::vector<Vec3> course;
	Vec3 spirit, call;                   // the blind spirit and the last whistle it heard
	float calling = 0.f;
	bool spiritOut = false;
	float guide = 1.f;               // how much faster than its own pace a lost spirit follows

	std::vector<ChoiceDef> choices;
	std::vector<StallGood> goods;
	std::vector<SourceDef> sources;      // the weapons that are found by a bounty, a commission, a box or a trial. Private/SourceKit.h
	/** What a quest is, if it is one of the ways in which weapons are found. */
	const SourceDef* SourceOf(const std::string& quest) const { for (const SourceDef& s : sources) { if (s.id == quest) { return &s; } } return nullptr; }
	std::vector<void (*)(QuestLog&, const World&)> more; // chapters that somebody else brings, bound after the game's own. The tests try every kind of step that way
	FolkBook folk;
	std::map<std::string, QuestRun> runs;
	std::string hands, handsFor;         // the thing he carries, and its quest
	// Told by the game before every tick, for steps and for what people say.
	float hour = 15.f;                   // of the day, 0 to 24
	float rain = 0.f, gust = 0.f;        // 0 to 1
	bool tide = false;                   // it is high
	float blown = 0.f;                   // seconds for which what a gust has opened stays open

	void Bind(const World* w, Progress* p, const IWorldProbe* pr);
	/** Forgets what is not saved. After a load and before a new game. */
	void Drop();
	const QuestDef* Def(const std::string& id) const;
	const QuestDef* ByGiver(const std::string& thing) const;
	QuestSave* State(const std::string& id) { const auto it = prog->quests.find(id); return it == prog->quests.end() ? nullptr : &it->second; }
	const QuestSave* State(const std::string& id) const { return const_cast<QuestLog*>(this)->State(id); }
	bool Active(const std::string& id) const { const QuestSave* s = State(id); return s && !s->done; }
	bool Done(const std::string& id) const { const QuestSave* s = State(id); return s && s->done; }
	const QuestStep* Current(const std::string& id) const;
	/** The same without looking for the quest first. */
	const QuestStep* Now(const QuestDef& d) const { const QuestSave* s = State(d.id); return s && !s->done && s->step < static_cast<int>(d.steps.size()) ? &d.steps[static_cast<size_t>(s->step)] : nullptr; }
	/** A trail that begins with whichever of its signs he finds. */
	bool Loose(const QuestDef& d) const { return d.giver.empty() && d.begins.empty() && d.part.empty() && !d.steps.empty() && d.steps[0].goal == Goal::Trail && !State(d.id) && Holds(d.when); }
	/** The quest that a board or a letter would begin. */
	const QuestDef* Papers(const Thing& t) const;
	void Start(const std::string& id);
	/** True when a thing should show an interaction prompt because of a quest. */
	bool Wants(const Thing& t) const;
	/** A thing that a step asks him to take in both hands. */
	bool Lifts(const std::string& thing) const;
	/** Returns what the resident says, and moves the quest along. */
	std::string Talk(const Thing& t);
	/** Uses a lamp, winch, vent, relic or chorister. Returns false when nothing needed it. */
	bool Use(const Thing& t, bool tideHigh);
	void Cleared(const std::string& encounter);
	void Befriended(const std::string& mount);
	void Beaten(Boss b);
	void BellRung();
	void Choose(Ending e);
	void Whistle(const Vec3& at);
	void Tick(float dt, const Vec3& hero, bool fighting, bool tideHigh);
	void TideRose();
	/** Puts the world's layers in line with the progress. */
	void Apply(World& w) const;
	bool Quiet(const std::string& encounter) const;
	int ExtraHeals() const;
	/** Where the map and compass should point for a quest. Empty when there is nowhere in particular. */
	std::vector<Vec3> Markers(const std::string& id) const;
	std::string Line(const std::string& id) const;

	// Choices.
	const ChoiceDef* Choice(const std::string& id) const;
	/** The side he took, or nothing. */
	std::string Chosen(const std::string& choice) const { const auto it = prog->chosen.find(choice); return it == prog->chosen.end() ? std::string() : it->second; }
	bool Chosen(const std::string& choice, const std::string& side) const { return Chosen(choice) == side; }
	/** The choice a thing would settle now, and which side of it. Null when there is none. */
	const ChoiceDef* Offers(const std::string& thing, int* side = nullptr) const;
	void Decide(const std::string& choice, int side);
	/** An encounter that waits for its quest or for a decision. */
	bool Held(const std::string& encounter) const;

	// Facts, and what follows from them. See Folk.h for the words.
	bool Holds(const std::string& when) const;
	bool Fact(const std::string& f) const { return prog->facts.count(f) > 0; }
	/** True the first time. */
	bool Learn(const std::string& f) { if (!prog->facts.insert(f).second) { return false; } changed = true; Settle(); return true; }
	/** What somebody says now. Empty when no rule holds. Several lines take turns. */
	std::string Speech(const Thing& t);
	const FolkTalk* TalkOf(const std::string& about) const;
	/** The page that comes next of something to read. `last` says that he has read all of it. */
	std::string Page(const Thing& t, bool& last);
	/** Read already, but it says something else now. */
	bool Rewritten(const Thing& t) const;
	const FolkRule* Rule(const Thing& t) const;
	/** What somebody says in the middle of a quest: a rule of his own that names it, or `text`. */
	std::string Aside(const Thing& t, const std::string& quest, const std::string& text);
	/** A text that is not a thing's own: what a rule for this id says now, or `text`. */
	std::string Wording(const std::string& id, const std::string& text) const { for (const FolkRule& r : folk.rules) { if (r.who == id && !r.lines.empty() && Holds(r.when)) { return r.lines[0]; } } return text; }
	std::string Name(const Thing& t) const;
	bool Present(const Thing& t) const;
	/** Why nothing can be done with a thing yet. Null when it is awake. */
	const FolkLock* Asleep(const Thing& t) const;
	const FolkPlace* PlaceOf(const Thing& t) const;
	/** What a stall sells now. */
	std::vector<StallGood> Stock(const std::string& stall) const;
	/** For another list of goods: 1 the story sells it here now, -1 it says there is none, 0 it has no say in it now. */
	int Stocks(const std::string& stall, const std::string& ware) const;
	/** The next line of an exchange is still to come from this person. */
	bool Talking(const std::string& who) const { return !exchange.empty() && exchange == who; }

	// The longer steps. The game moves things and asks these.
	QuestRun& Run(const QuestDef& d);
	int StepOf(const QuestDef& d, const std::string& step) const;
	/** He has gone past this step, or finished the quest. */
	bool Past(const std::string& quest, const std::string& step) const;
	void Got(const QuestDef& d, const std::string& what) { Collect(d, what); }
	void Fail(const QuestDef& d, const std::string& why);
	/** The running step of this quest is done. */
	void Finish(const QuestDef& d) { Advance(d); Settle(); }
	/** Lets go on whatever is done already. */
	void Tidy() { Settle(); }
	bool Until(const std::string& what) const;
	/** He has read all of it. True the first time. A step may have waited for it. */
	bool Noted(const Thing& t);
	/** Where a thing lies that he has set down. False when it is where it always was. */
	bool Lies(const std::string& thing, Vec3& at) const;
	/** How a quest stands in the story: chapter 2 of 6. Null and zeros for a quest without chapters. */
	const char* Chapter(const std::string& id, int& now, int& of) const;

private:
	void Mend();
	std::string Edition(const Thing& t) const;
	std::string Turn(const std::string& who, const FolkTalk& say, bool& last);
	int Rang(const QuestStep& s) const;
	bool Met(const QuestDef& d, const QuestStep& s) const;
	std::string exchange;                // who is in the middle of saying something
	size_t sentence = 0;
	std::map<std::string, size_t> turns; // which of several lines comes next
	void Advance(const QuestDef& d);
	void Collect(const QuestDef& d, const std::string& what);
	void Settle();
	Vec3 At(const std::string& thing) const;
	const World* world = nullptr;
	const IWorldProbe* probe = nullptr;
	Progress* prog = nullptr;
};
} // namespace ab
