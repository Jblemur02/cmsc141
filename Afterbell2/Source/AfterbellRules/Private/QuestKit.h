#pragma once
#include "ab/Quests.h"

/**
 * How to write a quest. Every region has a file of its own for its chapter (QuestsDelta.cpp, say), and one for what the chapter needs in the world (PlacesDelta.cpp). Both are
 * called already. The first adds to q.defs, q.choices, q.folk and q.goods. Give every step an id: a save remembers it, so steps can be added later without harm to anybody.
 * Things a step names have to stand in the world, as Relic when they are only there while they are wanted. test_deeds checks every id, condition and line.
 */
namespace ab
{
// Chapters, in the order in which they are bound.
void MainLine(QuestLog& q, const World& w);
/** One for each region, before FolkLines: what a chapter lets people say comes before what they say anyway. */
void QuestsCrownreach(QuestLog& q, const World& w); void QuestsCedar(QuestLog& q, const World& w); void QuestsHarbor(QuestLog& q, const World& w);
void QuestsAsh(QuestLog& q, const World& w); void QuestsWhite(QuestLog& q, const World& w); void QuestsCourt(QuestLog& q, const World& w);
void QuestsDelta(QuestLog& q, const World& w); void QuestsOchre(QuestLog& q, const World& w); void QuestsBasalt(QuestLog& q, const World& w);
void QuestsOrchard(QuestLog& q, const World& w); void QuestsMirror(QuestLog& q, const World& w); void QuestsStillwater(QuestLog& q, const World& w);
void FolkLines(QuestLog& q, const World& w);
/** Where a step of an old save, which has no name, is now. */
int OldStep(const QuestDef& d, int step);

namespace kit
{
inline QuestStep Make(const char* id, Goal g, const char* text) { QuestStep s; s.id = id; s.goal = g; s.text = text; return s; }
/** Go somewhere. */
inline QuestStep Go(const char* id, const char* text, const Vec3& at, float reach) { QuestStep s = Make(id, Goal::Reach, text); s.at = at; s.reach = reach; return s; }
/** Use, light, turn or find all of these. */
inline QuestStep Use(const char* id, const char* text, std::vector<std::string> things, int need = 0) { QuestStep s = Make(id, Goal::Use, text); s.targets = std::move(things); s.need = need; return s; }
inline QuestStep Talk(const char* id, const char* text, const char* who) { QuestStep s = Make(id, Goal::Talk, text); s.targets = {who}; return s; }
inline QuestStep Clear(const char* id, const char* text, const char* fight) { QuestStep s = Make(id, Goal::Clear, text); s.targets = {fight}; s.foes = {fight}; return s; }
inline QuestStep Slay(const char* id, const char* text, Boss b, Boss also = Boss::Count) { QuestStep s = Make(id, Goal::Slay, text); s.boss = b; s.also = also; return s; }
inline QuestStep Bells(const char* id, const char* text, std::vector<std::string> bells) { QuestStep s = Make(id, Goal::Bells, text); s.need = static_cast<int>(bells.size()); s.targets = std::move(bells); return s; }
/** Discoveries to read. Whoever has read them before is through at once. */
inline QuestStep Read(const char* id, const char* text, std::vector<std::string> notes) { QuestStep s = Make(id, Goal::Read, text); s.targets = std::move(notes); return s; }
/** Several small quests at once, in any order. Each of them names this quest as its `part`. */
inline QuestStep Parts(const char* id, const char* text, std::vector<std::string> quests) { QuestStep s = Make(id, Goal::Parts, text); s.targets = std::move(quests); return s; }
/** In this order. A wrong one starts it again, and `trouble` says so. */
inline QuestStep Order(const char* id, const char* text, std::vector<std::string> things, const char* trouble) { QuestStep s = Make(id, Goal::Order, text); s.targets = std::move(things); s.trouble = trouble; return s; }
/** The two sides of a ChoiceDef. With `item` it has to be in his hands first: one thing, and two who could have it. */
inline QuestStep Decide(const char* id, const char* text, const char* choice, const char* item = "") { QuestStep s = Make(id, Goal::Decide, text); s.choice = choice; if (*item) { s.targets = {item}; } return s; }
/** One thing or several, one at a time, to the thing `to`. They are Relics, and their text says what they look like: see ItemOf. */
inline QuestStep Carry(const char* id, const char* text, std::vector<std::string> things, const char* to, bool fragile = false, const char* trouble = "") { QuestStep s = Make(id, Goal::Carry, text); s.targets = std::move(things); s.to = to; s.fragile = fragile; s.trouble = trouble; return s; }
/** To somebody before the clock runs out. It starts when `from` is spoken to, and again after every time it was too late. */
inline QuestStep Deliver(const char* id, const char* text, const char* from, const char* to, float seconds, const char* trouble) { QuestStep s = Make(id, Goal::Deliver, text); s.who = from; s.targets = {to}; s.seconds = seconds; s.trouble = trouble; return s; }
/** `who` walks `way`. The encounters in `foes` wait along it and nowhere else in the story. */
inline QuestStep Escort(const char* id, const char* text, const char* who, std::vector<Vec3> way, std::vector<std::string> foes, const char* trouble) { QuestStep s = Make(id, Goal::Escort, text); s.who = who; s.way = std::move(way); s.foes = std::move(foes); s.trouble = trouble; return s; }
/** Signs, which are Relics with the text "sign", in their order, and then the encounter they lead to. What a sign tells goes into q.folk under its id. */
inline QuestStep Hunt(const char* id, const char* text, std::vector<std::string> signs, const char* quarry, const char* trouble) { QuestStep s = Make(id, Goal::Hunt, text); s.targets = std::move(signs); s.foes = {quarry}; s.trouble = trouble; return s; }
/** Holds a place against waves. `who`, if named, stands there and must live. */
inline QuestStep Defend(const char* id, const char* text, const Vec3& at, float reach, std::vector<std::vector<Foe>> waves, const char* who, const char* trouble) { QuestStep s = Make(id, Goal::Defend, text); s.at = at; s.reach = reach; s.need = static_cast<int>(waves.size()); s.waves = std::move(waves); s.who = who; s.trouble = trouble; return s; }
/** Drives `need` animals from the first point of `way` to the last. The points between are only for looking at. */
inline QuestStep Herd(const char* id, const char* text, int need, std::vector<Vec3> way, float pen, int beast, const char* trouble) { QuestStep s = Make(id, Goal::Herd, text); s.need = need; s.way = std::move(way); s.reach = pen; s.beast = beast; s.trouble = trouble; return s; }
/** Until low-tide, high-tide, dusk, night, dawn, calm or wind. He can sit down there and let the time pass. */
inline QuestStep Wait(const char* id, const char* text, const char* until, const Vec3& at, float reach) { QuestStep s = Make(id, Goal::Wait, text); s.until = until; s.at = at; s.reach = reach; return s; }
} // namespace kit
} // namespace ab
