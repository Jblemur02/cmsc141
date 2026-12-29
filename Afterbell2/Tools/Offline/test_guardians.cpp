// The twelve guardians of the far shore through the whole game, by the keys a player has: she leaves in the middle, comes back, wins,
// takes what he carried, wakes it, saves, loads and wins again.
#include "rig.h"
#include "ab/Cast.h"
#include "ab/Fx.h"
using namespace ab;

static double D(float v) { return static_cast<double>(v); }
/** What a guardian has put up, and what his arm leaves standing. */
static int Left(const Duel& d) { int n = 0; for (const Prop& p : d.props) { n += p.kind >= PropKind::Basket && p.kind <= PropKind::Trace && p.alive && p.life > 0.f; } return n; }
/** A bow goes into the slot of its own and is drawn with its own key. Everything else is the other weapon. */
static bool Holds(const Duel& d, Weapon arm) { return IsRanged(arm) ? d.hero.ranged == arm : d.hero.slots[1] == arm; }
static void Draw(Rig& r, Weapon arm) { Pad p; (IsRanged(arm) ? p.ranged : p.swap) = true; r.Tick(p); r.Run(0.6f); }
static bool Enter(Rig& r, Boss who)
{
	const Arena& a = r.world.arenas[static_cast<int>(who)];
	r.Teleport(a.gate, DirYaw(a.pos - a.gate));
	for (int i = 0; i < 900 && !r.g.duel.boss.Active(); ++i) { Pad p; p.move = Norm(Flat(a.pos - r.g.stride.pos)); r.Tick(p); }
	return r.g.duel.boss.Active() && r.g.duel.boss.id == who;
}

static void Through(Boss who)
{
	const char* name = GetBoss(who).name;
	const Weapon arm = TrophyOf(who);
	Rig r; r.Lend(who);
	Game& g = r.g;
	CHECKM(!g.prog.Owns(arm) && g.BossReady(who), "%s", name);

	// The game is closed and opened again in the middle of his rule at work. Nothing of him is left, and nothing hurts her.
	CHECKM(Enter(r, who), "%s wakes", name);
	const std::string before = g.SaveText();
	for (int i = 0; i < 60 * 25 && g.duel.boss.Active() && !(g.duel.reed.stage >= 2 || (g.duel.delta.mode > 0 && i > 60 * 9) || g.duel.delta.lit > 0); ++i) { g.duel.hero.hp = 100.f; r.Fight(); }
	int twice = 0;
	const auto Twice = [&] { const BossSign z = g.duel.BossSays(); twice += g.duel.boss.lineT > 0.f && z.text[0] && std::string(z.text) == g.duel.boss.line; };
	std::string err;
	CHECKM(g.duel.boss.Active() && g.LoadGame(before, "", err), "%s: %s", name, err.c_str());
	CHECKM(!g.duel.boss.Active() && Left(g.duel) == 0 && g.duel.later.empty() && g.duel.shots.empty() && g.duel.reed.stage == 0 && g.duel.delta.mode == 0 && !g.duel.BossSays().text[0] && !g.stride.Riding(), "%s: %d things came back with the save", name, Left(g.duel));
	r.Run(1.f);
	CHECKM(g.phase == Phase::Play && g.duel.hero.hp > 99.f, "%s: %.0f health after loading", name, D(g.duel.hero.hp));

	// Won by the keys. A person may fall once or twice on the way.
	const float from = r.time; const int fell = g.prog.deaths;
	bool won = false;
	for (int k = 0; k < 4 && !won; ++k)
	{
		Enter(r, who);
		for (const float end = r.time + 400.f; r.time < end && g.phase == Phase::Play && g.duel.boss.Active();) { r.Fight(); Twice(); }
		won = g.prog.Has(who);
		if (!won) { r.Run(4.f); }
	}
	const float took = r.time - from; const int falls = g.prog.deaths - fell;
	CHECKM(won && falls <= 2, "%s: fell %d times", name, falls);
	CHECKM(twice == 0, "%s: the same words stood over and under his bar in %d frames", name, twice);
	CHECKM(g.prog.Has(who) && g.prog.Owns(arm) && Holds(g.duel, arm), "%s leaves %s", name, GetWeapon(arm).name);
	r.Run(6.f);
	CHECKM(Left(g.duel) == 0 && g.phase == Phase::Play, "%s: %d things stand after him", name, Left(g.duel));

	// His arm, awake, on the posts he leaves behind.
	Draw(r, arm);
	g.duel.hero.charges = 3; { Pad p; p.awaken = true; r.Tick(p); r.Run(1.f); }
	CHECKM(g.duel.hero.Awake(arm), "%s wakes in her hand", GetWeapon(arm).name);
	const std::string kept = g.SaveText();
	g.NewGame(); g.SkipIntro(); r.Run(0.2f);
	CHECKM(g.duel.hero.awake <= 0.f && g.duel.hero.Current() == Weapon::Refrain, "%s: still awake in a new game", GetWeapon(arm).name);
	CHECKM(g.LoadGame(kept, "", err) && g.duel.hero.awake <= 0.f && g.duel.hero.charges == 0, "%s: still awake in a loaded game", GetWeapon(arm).name);
	r.Run(0.2f); Draw(r, arm);
	g.duel.hero.charges = 3; { Pad p; p.awaken = true; r.Tick(p); r.Run(1.f); }
	for (int i = 0; i < 60 * 8; ++i) { Pad p; p.heavy = i % 70 == 0; p.guard = i % 70 > 45; p.light = i % 70 == 40; r.Tick(p); }
	r.Run(20.f);
	CHECKM(g.duel.hero.awake <= 0.f && Left(g.duel) == 0, "%s sleeps again and leaves %d things", GetWeapon(arm).name, Left(g.duel));

	// Kept, and met once more with his own arm in the other hand.
	const std::string text = g.SaveText();
	CHECKM(g.LoadGame(text, "", err) && g.prog.Has(who) && Holds(g.duel, arm) && g.SaveText() == text, "%s: the save", name);
	r.Run(1.f);
	const int count = g.prog.BossCount(), down = g.prog.deaths;
	CHECKM(r.Beat(who, 4, true) && g.prog.BossCount() == count, "%s: the second time, after %d falls", name, g.prog.deaths - down);
	std::printf("%-16s won in %3.0f s after %d falls, again after %d\n", GetBoss(who).id, D(took), falls, g.prog.deaths - down);
}

/** The rim of the circle holds her in, and never holds her fast: from every side she runs into it, jumps at it, and walks off again. */
static void Rim(Boss who)
{
	Rig r; r.Lend(who);
	Game& g = r.g;
	CHECKM(Enter(r, who), "%s wakes", GetBoss(who).name);
	const Vec3 o = g.duel.boss.centre;
	const float edge = g.duel.boss.radius - 40.f;
	int stuck = 0, slow = 0;
	float out = 0.f;
	for (int k = 0; k < 72; ++k)
	{
		const Vec3 n = YawDir(static_cast<float>(k) * 5.f + 0.7f), side(-n.y, n.x, 0.f);
		if (Fighter* f = g.duel.Find(g.duel.boss.fighter)) { f->pos = o; f->vel = {}; f->cool = 9.f; f->act = Act::Free; f->mv = nullptr; }
		g.duel.shots.clear(); g.duel.later.clear(); g.duel.hero.hp = 100.f;
		g.stride.Reset(o + n * (edge - 120.f), DirYaw(n)); g.duel.hero.pos = g.stride.pos; g.duel.hero.act = Act::Free;
		const auto Push = [&](const Vec3& move, int frames, bool hop) { for (int i = 0; i < frames; ++i) { g.duel.hero.hp = 100.f; if (Fighter* f = g.duel.Find(g.duel.boss.fighter)) { f->cool = 9.f; } Pad p; p.move = move; p.jump = p.jumpHeld = hop && i == 12; r.Tick(p); out = std::max(out, Dist2D(g.stride.pos, o)); } };
		Push(n, 50, k % 2 == 0);
		// Along it, still leaning on it.
		const Vec3 was = g.stride.pos;
		Push(Norm(side + n), 40, false);
		slow += Dist2D(was, g.stride.pos) < 120.f;
		Push(n * -1.f, 40, false);
		stuck += Dist2D(g.stride.pos, o) > edge - 60.f;
	}
	CHECKM(stuck == 0 && slow == 0, "the rim holds her fast on %d sides of 72 and slows her on %d", stuck, slow);
	CHECKM(out < edge + 30.f, "she got %.0f cm over the rim", D(out - edge));
}

int main(int argc, char** argv)
{
	// In parts, so that ctest --parallel can share them out.
	const int part = argc > 2 ? std::atoi(argv[1]) : 0, parts = argc > 2 ? std::atoi(argv[2]) : 1;
	for (int b = static_cast<int>(Boss::LockWarden); b < kBosses; ++b)
	{
		CHECKM(GetBoss(static_cast<Boss>(b)).built, "%s is not built", GetBoss(static_cast<Boss>(b)).name);
		if (b % parts == part) { Through(static_cast<Boss>(b)); }
	}
	if (part == 0) { Rim(Boss::KeeperOfFares); }
	return Done("guardians");
}
