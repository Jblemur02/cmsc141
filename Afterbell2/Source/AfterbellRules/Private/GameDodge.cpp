#include "ab/Game.h"

// What the host does for the dodge and the roll.
namespace ab
{
/** Said once in a life: when somebody comes for him for the first time. The interface puts the player's own key into it. */
void Game::Lesson()
{
	if (!duel.InFight() || trial.On() || duel.hero.act == Act::Dead) { return; }
	bool comes = duel.boss.Active();
	for (const Fighter& f : duel.foes) { comes = comes || (f.Alive() && f.aware && f.kind != Foe::Dummy); }
	if (comes && quests.Learn("hint-dodge")) { Say(NoteKind::Hint, "Out of the way", "{dodge} just before the blow lands: perfect dodge. {dodge} twice: roll."); }
}

/** Said once as well, when he has turned a blow for the first time. */
void Game::Opening() { if (quests.Learn("hint-riposte")) { Say(NoteKind::Hint, "Strike now: riposte", "Whoever you parry stands open for a moment. {light} or {heavy} goes straight to him."); } }

/** He goes the way the roll takes him. What was left of a sprint does not come on top of it. */
void Game::Tumble()
{
	const Hero& h = duel.hero;
	if (h.act != Act::Roll || stride.Riding()) { return; }
	stride.vel.x = stride.vel.y = 0.f;
	// Bodies turn him aside, and do not hold him: past a leg, not through the middle of a wall of men.
	const float against = Dot(brush, h.tumble);
	if (against < 0.f) { brush -= h.tumble * against; }
}
} // namespace ab
