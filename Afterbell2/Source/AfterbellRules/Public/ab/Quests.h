#pragma once
#include "ab/Progress.h"
#include "ab/World.h"

namespace ab
{
enum class Goal : uint8_t { Reach, Talk, Use, Clear, Slay, SlayAny, Bells, Race, Guide, Deliver, Choose, Befriend };   // Befriend: the target is a mount's id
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
	std::string thanks;                  // what the giver says afterwards
	std::string change;                  // what is different in the world
	std::vector<Layer> on, off;
	std::vector<std::string> quiet;      // encounters that no longer appear
	std::string stop;                    // unlocked travel stop
	int heals = 0;                       // extra healing charges
	Weapon gift = Weapon::Count;         // handed over at the end, with what it needs
	int rounds = 0;
	int mount = -1;                      // the Mount this quest is about. End such a quest with a Befriend step
	Vec3 stands;                         // where that animal waits to be met, and which way it looks
	float faces = 0.f;
	bool early = false;                  // it can be seen there before the quest has come that far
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

	void Bind(const World* w, Progress* p, const IWorldProbe* pr);
	const QuestDef* Def(const std::string& id) const;
	const QuestDef* ByGiver(const std::string& thing) const;
	QuestSave* State(const std::string& id) { const auto it = prog->quests.find(id); return it == prog->quests.end() ? nullptr : &it->second; }
	const QuestSave* State(const std::string& id) const { return const_cast<QuestLog*>(this)->State(id); }
	bool Active(const std::string& id) const { const QuestSave* s = State(id); return s && !s->done; }
	bool Done(const std::string& id) const { const QuestSave* s = State(id); return s && s->done; }
	const QuestStep* Current(const std::string& id) const;
	void Start(const std::string& id);
	/** True when a thing should show an interaction prompt because of a quest. */
	bool Wants(const Thing& t) const;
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

private:
	void Advance(const QuestDef& d);
	void Collect(const QuestDef& d, const std::string& what);
	void Settle();
	Vec3 At(const std::string& thing) const;
	const World* world = nullptr;
	const IWorldProbe* probe = nullptr;
	Progress* prog = nullptr;
};
} // namespace ab
