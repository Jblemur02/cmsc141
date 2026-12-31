// Prints a readable log of one bot fight:  tool_trace <boss 0-11> <skill> <seed>
#include "check.h"
#include "sim.h"
#include <cstdlib>
using namespace ab;
int main(int argc, char** argv)
{
	static const char* names[] = {"Swing", "Hit", "HeroHit", "Block", "Parry", "GuardBreak", "Dodged", "Kill", "BossDown", "BossPhase", "Telegraph", "Unblockable", "EchoSpawn", "EchoHit", "PincerStart", "PincerBlocked", "AwakenStart", "AwakenEnd", "Swap", "HealStart", "HealDone", "Art", "Mark", "Reveal", "PropHit", "PropBroken", "Expose", "Floor", "Footstep", "CopyBurst", "HymnBreak", "HymnFail", "Wave", "Eruption", "Volley", "Chain", "DecoySwap", "Rewind", "Deflect", "LastCrossing", "HeroDown", "FightStart", "FightEnd", "MasteryKill", "EliteCounter", "Trial", "Fear", "Deny"};
	static Bench b;
	std::string err;
	b.graph.Load(ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), err);
	b.book.Bind(&b.graph);
	const uint32_t seed = argc > 3 ? static_cast<uint32_t>(std::atoi(argv[3])) : 1u;
	b.d.Reset(seed); b.d.Bind(&b.book, &b.world); b.d.Rest();
	b.d.StartBoss(static_cast<Boss>(argc > 1 ? std::atoi(argv[1]) : 0), {700, 0, 0}, 180, {}, 1500, false);
	b.d.hero.pos = {-300, 0, 0};
	Bot bot; bot.skill = argc > 2 ? static_cast<float>(std::atof(argv[2])) : 1.f; bot.rng = Rng(seed * 31u);
	size_t at = 0;
	for (float t = 0; t < 420 && !b.seen[Ev::BossDown] && !b.seen[Ev::HeroDown]; t += 1.f / 60.f)
	{
		bot.Think(b, 1.f / 60.f); b.Tick();
		for (; at < b.log.size(); ++at)
		{
			const Event& e = b.log[at];
			if (e.type == Ev::Footstep || (e.type == Ev::Swing && argc <= 4)) { continue; }
			const Fighter* f = b.d.Find(b.d.boss.fighter);
			std::printf("%6.2f %-12s a=%d b=%d v=%.1f %-24s  hp %.0f guard %.0f ch %d | boss %.0f g %.0f gap %.0f\n", static_cast<double>(t), static_cast<size_t>(e.type) < std::size(names) ? names[static_cast<size_t>(e.type)] : "later", e.a, e.b, static_cast<double>(e.v), e.tag, static_cast<double>(b.d.hero.hp), static_cast<double>(b.d.hero.guard), b.d.hero.charges, static_cast<double>(f ? f->hp : 0), static_cast<double>(f ? f->guard : 0), static_cast<double>(f ? Dist2D(f->pos, b.d.hero.pos) - f->radius : 0));
		}
	}
}
