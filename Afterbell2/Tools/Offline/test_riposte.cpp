// The riposte: whoever has been parried stands open, and one blow answers it. On the bench, and then in the whole game with the player's keys.
#include "ab/Screens.h"
#include "ab/Sound.h"
#include "play.h"
#include "type.h"
using namespace ab;
using namespace bout;

static const Move kBlow = Blow({Round(0.4f)}, 1.2f);
/** What one light or one riposte takes from a foe that has plenty. */
struct Toll { float hp = 0.f, guard = 0.f; int ripostes = 0, hits = 0; };
static Toll Trade(Ring& b, int id, bool heavy, float wait = 0.05f, float after = 0.8f)
{
	const Fighter& f = *b.d.Find(id); const float hp = f.hp, guard = f.guard; const int had = b.N(Ev::Riposte), hits = b.N(Ev::Hit);
	b.Go(wait); if (heavy) { b.in.heavy = true; } else { b.in.light = true; } b.Go(after);
	return {hp - b.d.Find(id)->hp, guard - b.d.Find(id)->guard, b.N(Ev::Riposte) - had, b.N(Ev::Hit) - hits};
}
static void Fatten(Fighter& f) { f.hp = f.maxHp = 9000.f; f.guard = f.maxGuard = 9000.f; }

static void Happens()
{
	for (const float dt : {1.f / 60.f, 1.f / 120.f})
	{
		gStep = dt;
		for (const bool heavy : {false, true})
		{
			Ring b; const int id = b.Put(Foe::Watchman, 200.f); Fatten(*b.d.Find(id)); CHECK(b.Parry(id, kBlow)); const Toll t = Trade(b, id, heavy);
			CHECKM(t.ripostes == 1 && t.hits == 1 && b.Last(Ev::Riposte)->a == id, "%s: %d ripostes in %d hits", heavy ? "heavy" : "light", t.ripostes, t.hits);
			const Toll more = Trade(b, id, heavy, 0.f); CHECKM(more.ripostes == 0, "a second one without a parry");
		}
		{ // No parry, no riposte: not out of nothing, not after a block.
			Ring b; const int id = b.Put(Foe::Watchman, 150.f); Fatten(*b.d.Find(id)); b.in.lock = id; CHECK(Trade(b, id, false).ripostes == 0);
			Ring c; const int other = c.Put(Foe::Watchman, 150.f); Fatten(*c.d.Find(other)); c.in.lock = other; c.in.guardHeld = true; c.Go(0.4f); c.Swings(other, kBlow); c.Go(0.46f); c.in.guardHeld = false; CHECK(c.N(Ev::Block) == 1 && c.N(Ev::Parry) == 0 && Trade(c, other, false).ripostes == 0);
		}
	}
	gStep = 1.f / 120.f;
	{ // Asked for while the parry still rings. The press waits.
		Ring b; const int id = b.Put(Foe::Watchman, 200.f); Fatten(*b.d.Find(id)); b.Parry(id, kBlow); CHECK(b.d.MotionScale() < 1.f); CHECK(Trade(b, id, false, 0.f).ripostes == 1);
	}
	for (const float wait : {0.60f, 0.80f, 1.10f})
	{ // The time runs out. He stands there for all of it.
		Ring b; const int id = b.Put(Foe::Watchman, 200.f); Fatten(*b.d.Find(id)); b.Parry(id, kBlow); float left = 0.f; for (float t = 0.f; t < wait; t += gStep) { b.Tick(gStep); if (b.d.MotionScale() >= 1.f && b.d.OpenFoe()) { left += gStep; } if (b.d.OpenFoe()) { CHECK(b.d.Find(id)->act == Act::Reel); } }
		const Toll t = Trade(b, id, false, 0.f); CHECKM(t.ripostes == (wait < 1.f ? 1 : 0), "%.2f s after the parry: %d", D(wait), t.ripostes); if (wait > 1.f) { CHECKM(left > 0.82f && left < 0.95f, "open for %.2f s", D(left)); }
	}
	{ // With the wider parry of the settings there is more of it.
		Tune().parryExtra = 0.1f; Ring b; const int id = b.Put(Foe::Watchman, 200.f); Fatten(*b.d.Find(id)); b.Parry(id, kBlow); const bool open = Trade(b, id, false, 1.10f).ripostes == 1; Tune().parryExtra = 0.f; CHECK(open);
	}
	{ // What no guard can hold is still not parried, and a shot opens nobody.
		const Move wild = Blow({Round(0.4f, SF_Unblockable)}, 1.2f); Ring b; const int id = b.Put(Foe::Watchman, 200.f); CHECK(!b.Parry(id, wild) && b.d.hero.hp < 100.f && !b.d.OpenFoe());
		Move shot = Blow({Round(0.2f)}); shot.strikes[0].shape = Shape::Shot; shot.strikes[0].shots = 1; shot.strikes[0].speed = 1500.f; shot.strikes[0].t1 = 0.21f;
		Ring c; const int far_ = c.Put(Foe::Slinger, 380.f); c.in.lock = far_; c.Swings(far_, shot); while (c.d.shots.empty()) { c.Tick(gStep); } c.Go(0.08f); c.in.guardHeld = true; c.Go(0.2f); CHECKM(c.N(Ev::Parry) == 1 && !c.d.OpenFoe(), "%d parries", c.N(Ev::Parry));
	}
	{ // Struck in the meantime, he has lost it. So he has when the foe is dead.
		Ring b; const int id = b.Put(Foe::Watchman, 200.f), other = b.Put(Foe::Watchman, -200.f); Fatten(*b.d.Find(id)); b.Parry(id, kBlow); CHECK(b.d.OpenFoe()); const Move quick = Blow({Round(0.05f)}); b.Swings(other, quick); b.Go(0.15f); CHECK(b.N(Ev::HeroHit) == 1 && !b.d.OpenFoe());
		Ring c; const int one = c.Put(Foe::Watchman, 200.f); c.Parry(one, kBlow); c.d.Find(one)->act = Act::Dead; CHECK(!c.d.OpenFoe()); c.in.light = true; c.Go(0.5f); CHECK(c.N(Ev::Riposte) == 0);
	}
}

/** Up with the guard just before the blow of this foe that lands at `at`. Returns how long the foe still stood open then. */
static float Meet(Ring& b, int id, float at)
{
	while (b.d.Find(id)->t < at - 0.08f) { b.Tick(gStep); }
	const float left = b.d.Find(id)->opened; b.in.guardHeld = true; b.Go(0.14f); b.in.guardHeld = false;
	return left;
}

static void Aim()
{
	for (const int struck : {0, 1, 2})
	{ // Three of them, his eye on another one, looking away. It goes to the one he parried.
		Ring b; const int id[3] = {b.Put(Foe::Watchman, 220.f), b.Put(Foe::Watchman, -60.f, 260.f), b.Put(Foe::Watchman, -60.f, -260.f)}; for (const int k : id) { Fatten(*b.d.Find(k)); }
		CHECK(b.Parry(id[struck], kBlow)); b.in.lock = id[(struck + 1) % 3]; b.d.hero.yaw += 170.f; const float gap = Dist2D(b.d.Find(id[struck])->pos, b.d.hero.pos); (void)gap;
		b.in.light = true; b.Go(0.5f); int others = 0; for (const Event& e : b.log) { others += e.type == Ev::Hit && e.a != id[struck] ? 1 : 0; }
		CHECKM(b.N(Ev::Riposte) == 1 && b.Last(Ev::Riposte)->a == id[struck] && others == 0, "%d of three: %d ripostes, %d others hit", struck, b.N(Ev::Riposte), others);
	}
	{ // Two parried one after the other: the last one, and one blow for both parries.
		Ring b; const int first = b.Put(Foe::Watchman, 220.f), last = b.Put(Foe::Watchman, -220.f); Fatten(*b.d.Find(first)); Fatten(*b.d.Find(last));
		const Move later = Blow({Round(0.7f)}, 1.4f); b.Swings(last, later); b.Go(0.05f); b.Parry(first, kBlow); b.d.hero.yaw = 180.f; Meet(b, last, 0.7f);
		CHECKM(b.N(Ev::Parry) == 2, "%d parries", b.N(Ev::Parry)); b.in.light = true; b.Go(0.45f); CHECK(b.N(Ev::Riposte) == 1 && b.Last(Ev::Riposte)->a == last); b.in.light = true; b.Go(0.5f); CHECKM(b.N(Ev::Riposte) == 1, "%d", b.N(Ev::Riposte));
	}
	{ // A second blow turned inside the time begins it anew.
		const Move twice = Blow({Round(0.4f), Round(0.8f)}, 1.6f); Ring b; b.d.StartBoss(Boss::Bellkeeper, {250.f, 0.f, 0.f}, 180.f, {}, 1500.f, false); const int id = b.d.boss.fighter; b.d.Find(id)->aware = true;
		b.Parry(id, twice); const float before = Meet(b, id, 0.8f); CHECKM(b.N(Ev::Parry) == 2 && b.d.Find(id)->opened > before, "%d parries, %.2f then %.2f", b.N(Ev::Parry), D(before), D(b.d.Find(id)->opened));
	}
	{ // Nothing touches him before it has landed.
		Ring b; const int id = b.Put(Foe::Watchman, 380.f), other = b.Put(Foe::Watchman, 100.f, 200.f); Fatten(*b.d.Find(id)); const Move all = Blow({Round(0.02f, SF_Unblockable, 0.5f)}, 0.6f);
		b.Parry(id, kBlow); b.Go(0.05f); b.in.light = true; b.Tick(gStep); b.Tick(gStep); b.Swings(other, all); bool safe = true; float t = 0.f; while (b.N(Ev::Riposte) == 0 && t < 1.f) { safe = safe && b.d.hero.hp >= 100.f; b.Tick(gStep); t += gStep; }
		CHECKM(safe && b.N(Ev::Riposte) == 1 && t > 0.1f && t < 0.4f && b.N(Ev::PerfectDodge) == 0, "safe %d, landed after %.2f s", safe, D(t));
	}
	{ // Not through a wall, not across a gap, not onto a roof. He strikes as he always did.
		struct Gap : FlatWorld { float Ground(const Vec3& from, float drop) const override { return from.x > 150.f && from.x < 260.f ? -1e9f : FlatWorld::Ground(from, drop); } } gap;
		for (const int k : {0, 1, 2})
		{
			Ring b; const int id = b.Put(Foe::Watchman, 380.f); Fatten(*b.d.Find(id)); if (k == 1) { b.d.Bind(&b.book, &gap); }
			CHECK(b.Parry(id, kBlow)); if (k == 0) { b.world.boxes.push_back({{180.f, -300.f, 0.f}, {200.f, 300.f, 300.f}}); } if (k == 2) { b.d.Find(id)->pos.z = 260.f; }
			b.Go(0.05f); b.in.light = true; float most = 0.f; for (float t = 0.f; t < 0.4f; t += gStep) { b.Tick(gStep); if (k == 2) { b.d.Find(id)->pos.z = 260.f; } most = std::max(most, b.d.hero.pos.x); }
			CHECKM(b.N(Ev::Riposte) == 0 && b.N(Ev::Swing) >= 1 && most < 180.f, "case %d: %d ripostes, he came to %.0f", k, b.N(Ev::Riposte), D(most));
		}
	}
}

static void Numbers()
{
	const auto Plain = [](Ring& b, int id) { b.in.lock = id; b.d.hero.combo = 0; return Trade(b, id, false, 0.f, 0.5f); };
	const float light = GetWeapon(Weapon::Refrain).light[0].strikes[0].damage, press = GetWeapon(Weapon::Refrain).light[0].strikes[0].guard;
	float worth = 0.f, shove = 0.f; Duel::Worth(GetWeapon(Weapon::Refrain), worth, shove);
	{
		Ring a; const int x = a.Put(Foe::Watchman, 140.f); Fatten(*a.d.Find(x)); const Toll p = Plain(a, x);
		Ring b; const int y = b.Put(Foe::Watchman, 200.f); Fatten(*b.d.Find(y)); b.Parry(y, kBlow); const Toll r = Trade(b, y, false);
		CHECKM(std::fabs(p.hp - light) < 0.5f && std::fabs(r.hp / worth - 2.6f) < 0.1f && std::fabs(r.guard / shove - 3.f) < 0.15f, "a light takes %.1f and %.1f, the riposte %.1f and %.1f", D(p.hp), D(press), D(r.hp), D(r.guard));
	}
	{ // A captain, and a guardian.
		Ring b; const int y = b.Put(Foe::Watchman, 200.f); Fatten(*b.d.Find(y)); b.d.Find(y)->elite = true; b.Parry(y, kBlow); CHECKM(b.d.OpenFoe() && b.d.Find(y)->opened < 0.62f, "%.2f", D(b.d.Find(y)->opened)); const Toll r = Trade(b, y, false);
		CHECKM(r.ripostes == 1 && std::fabs(r.hp / worth - 1.8f) < 0.1f && b.N(Ev::EliteCounter) == 1, "a captain loses %.1f, %d marks", D(r.hp), b.N(Ev::EliteCounter));
		float took[2] = {0.f, 0.f};
		for (int k = 0; k < 2; ++k)
		{
			Ring c; c.d.StartBoss(Boss::Bellkeeper, {250.f, 0.f, 0.f}, 180.f, {}, 1500.f, false); const int id = c.d.boss.fighter; Fighter& f = *c.d.Find(id); f.aware = true; f.cool = 99.f; Fatten(f);
			if (k) { CHECK(c.Parry(id, kBlow)); const Toll t = Trade(c, id, false); CHECK(t.ripostes == 1); took[1] = t.hp; } else { took[0] = Plain(c, id).hp; }
		}
		CHECKM(took[0] > 1.f && std::fabs(took[1] / took[0] * light / worth - 1.8f) < 0.1f, "a guardian loses %.1f to a light, %.1f to a riposte", D(took[0]), D(took[1]));
	}
	for (const float share : {0.30f, 0.45f})
	{ // With little left in him a common foe dies of it, however weak the blade. A captain does not.
		for (const bool elite : {false, true})
		{
			Ring b; const int id = b.Put(Foe::Watchman, 200.f); Fighter& f = *b.d.Find(id); f.maxHp = 2000.f; f.hp = 2000.f * share; f.guard = f.maxGuard = 9000.f; f.elite = elite; b.Parry(id, kBlow); b.Go(0.05f); b.in.light = true; b.Go(0.5f);
			CHECKM(b.N(Ev::Riposte) == 1 && (b.N(Ev::Kill) == 1) == (share < 0.34f && !elite) && b.Last(Ev::Riposte)->b == b.N(Ev::Kill), "%.0f%% left, captain %d: %d dead", D(share * 100.f), elite, b.N(Ev::Kill));
		}
	}
	{ // The shield of a Bulwark has been thrown aside.
		Ring b; const int id = b.Put(Foe::Bulwark, 200.f); Fatten(*b.d.Find(id)); b.Parry(id, kBlow); const Toll r = Trade(b, id, false); CHECKM(r.ripostes == 1 && r.hp > light * 1.7f, "%.1f", D(r.hp));
	}
	{ // Out of three blows in a row: a captain is out of it after the first, a guardian goes on, and waits only while the blow is on its way to him.
		const Move row = Blow({Round(0.4f), Round(0.9f), Round(1.3f)}, 1.8f), warned = Blow({Round(0.4f), Round(0.9f, SF_Unblockable)}, 1.8f);
		Ring a; const int x = a.Put(Foe::Watchman, 200.f); a.d.Find(x)->elite = true; a.Parry(x, row); CHECK(a.d.Find(x)->act == Act::Reel);
		Ring b; const int y = b.Put(Foe::Watchman, 200.f); b.d.Find(y)->elite = true; b.Parry(y, warned); CHECK(b.d.Find(y)->act == Act::Attack && b.d.OpenFoe());
		Ring c; c.d.StartBoss(Boss::Bellkeeper, {250.f, 0.f, 0.f}, 180.f, {}, 1500.f, false); const int id = c.d.boss.fighter; Fatten(*c.d.Find(id)); c.d.Find(id)->aware = true; c.Parry(id, row); CHECK(c.d.Find(id)->act == Act::Attack && c.d.OpenFoe());
		c.Go(0.05f); c.in.light = true; c.Tick(gStep); const float t0 = c.d.Find(id)->t; while (c.N(Ev::Riposte) == 0 && c.d.hero.act == Act::Attack) { c.Tick(gStep); } CHECKM(c.N(Ev::Riposte) == 1 && c.d.Find(id)->t - t0 < 0.04f, "%.3f", D(c.d.Find(id)->t - t0)); c.Go(0.3f); CHECK(c.d.Find(id)->act == Act::Attack || c.d.Find(id)->act == Act::Free);
	}
	{ // Return Stroke makes it quicker to get out of.
		float took[2] = {0.f, 0.f};
		for (int k = 0; k < 2; ++k) { Ring b(k ? std::initializer_list<Ability>{Ability::ReturnStroke} : std::initializer_list<Ability>{}); const int id = b.Put(Foe::Watchman, 200.f); Fatten(*b.d.Find(id)); b.Parry(id, kBlow); b.Go(0.05f); b.in.light = true; b.Tick(gStep); b.Tick(gStep); while (b.d.hero.act == Act::Attack && took[k] < 2.f) { b.Tick(gStep); took[k] += gStep; } CHECK(b.N(Ev::Riposte) == 1); }
		CHECKM(took[1] < took[0] - 0.08f, "%.2f s, with Return Stroke %.2f", D(took[0]), D(took[1]));
	}
}

/** With everything that can be held in the hand for close blows. */
static void Weapons()
{
	int arms = 0, points = 0, falls = 0, sweeps = 0;
	for (int w = 0; w < kWeapons; ++w)
	{
		if (IsRanged(static_cast<Weapon>(w))) { continue; }
		++arms;
		for (const float gap : {100.f, 350.f})
		{
			for (const bool awake : {false, true})
			{
				Ring b; b.d.hero.slots[0] = static_cast<Weapon>(w); b.d.hero.active = 0; const int id = b.Put(Foe::Watchman, gap); Fatten(*b.d.Find(id));
				if (awake) { b.d.hero.awake = 6.f; b.d.hero.awakeMax = 8.f; b.d.hero.awakeWeapon = static_cast<Weapon>(w); }
				const bool parried = b.Parry(id, kBlow); if (!parried) { CHECKM(false, "%s cannot parry", GetWeapon(static_cast<Weapon>(w)).name); continue; }
				b.d.Find(id)->pos = b.d.hero.pos + Vec3(gap, 0.f, 0.f); const float hp = b.d.Find(id)->hp; b.Go(0.03f); b.in.light = true; b.Go(0.12f); const Clip c = b.d.hero.mv ? b.d.hero.mv->clip : Clip::Idle; if (gap < 200.f && !awake) { points += c == Clip::Thrust ? 1 : 0; falls += c == Clip::HeavyDown ? 1 : 0; sweeps += c == Clip::SlashR ? 1 : 0; }
				b.Go(0.35f);
				if (static_cast<Weapon>(w) == Weapon::QuietSummit && gap < 200.f) { CHECKM(b.N(Ev::Riposte) == 0 && b.d.Find(id)->act == Act::Reel && !b.d.OpenFoe(), "Quiet Summit does not throw him"); continue; }     // has an answer of its own to a parry, as long as he can be reached with the hands
				float light = 0.f, shove = 0.f; Duel::Worth(GetWeapon(static_cast<Weapon>(w)), light, shove);
				const float took = hp - b.d.Find(id)->hp;
				CHECKM(b.N(Ev::Riposte) == 1 && took > light * 2.2f, "%s at %.0f cm%s: %d, takes %.0f of %.0f", GetWeapon(static_cast<Weapon>(w)).name, D(gap), awake ? ", awake" : "", b.N(Ev::Riposte), D(took), D(light));
			}
		}
	}
	{ // What a signature puts on top counts once. The Long Road's pass out of a run is worth more than two of its cuts already.
		float took[2] = {0.f, 0.f}; std::string last;
		for (const int run : {0, 1})
		{
			Ring b; b.d.hero.slots[0] = Weapon::LongRoad; b.d.hero.active = 0; const int id = b.Put(Foe::Watchman, 230.f); Fatten(*b.d.Find(id)); CHECK(b.Parry(id, kBlow));
			b.in.sprinting = run > 0; while (run && b.d.Find(id)->opened > 0.05f) { const Vec3 in = Flat(b.d.Find(id)->pos - b.d.hero.pos); b.in.move = Norm(YawRight(DirYaw(in)) + Norm(in) * Clamp((Len2D(in) - 200.f) / 60.f, -0.8f, 0.8f)); b.Tick(gStep); } b.in.sprinting = false; b.in.move = {};
			const float hp = b.d.Find(id)->hp; b.in.light = true; b.Go(0.45f); took[run] = hp - b.d.Find(id)->hp; CHECK(b.N(Ev::Riposte) == 1); last = b.Last(Ev::Swing)->tag;
		}
		CHECKM(last == "long_road_pass" && took[1] > took[0] + 20.f && took[1] < took[0] + 95.f, "by %s: %.0f, and %.0f without the run", last.c_str(), D(took[1]), D(took[0]));
	}
	std::printf("%d weapons: %d go in with the point, %d come down, %d sweep\n", arms, points, falls, sweeps);
	CHECK(points > 0 && falls > 0 && sweeps > 0);
}

static void Whole()
{
	Play p; for (int i = 0; i < 30; ++i) { p.Keys({}, 0.f); }
	const auto Frame = [&](std::initializer_list<Bind> down) { p.Keys(down, 0.f); p.cast.Tick(1.f / 60.f, p.g); p.fx.Tick(1.f / 60.f, p.g, p.cast); };
	const int id = p.Foe1(230.f, 0.f); Fighter* f = p.d.Find(id); Fatten(*f); p.d.hero.yaw = p.g.stride.yaw = p.g.lens.yaw;
	f->act = Act::Attack; f->mv = &kBlow; f->t = 0.f; f->hold = kBlow.total; f->serial = 9001; const float fov = p.g.lens.fov;
	for (int i = 0; i < 19; ++i) { Frame({}); }
	for (int i = 0; i < 30 && !p.d.OpenFoe(); ++i) { Frame({Bind::Guard}); }
	CHECK(p.d.OpenFoe() && p.d.OpenFoe()->id == id); CHECKM(p.Said(NoteKind::Hint, "riposte") == 1, "said %d times", p.Said(NoteKind::Hint, "riposte"));
	TypeRuler ruler{AB_ROOT}; Screens s; UiInput none; const auto Shows = [&](const char* t) { s.Frame(1.f / 60.f, p.g, p.prefs, none, 16.f / 9.f, &ruler); for (const Canvas::Cmd& c : s.canvas.cmds) { if (c.kind == Canvas::Kind::Text && c.text == t) { return true; } } return false; };
	CHECK(Shows("Riposte"));
	{ const int with = p.Quads(); const float opened = p.d.Find(id)->opened; p.d.Find(id)->opened = 0.f; const int without = p.Quads(); CHECKM(with - without == 3, "%d more lights", with - without); CHECK(!Shows("Riposte")); p.d.Find(id)->opened = opened; }
	Frame({Bind::Light}); float narrow = fov; bool landed = false; int lights = 0;
	for (int i = 0; i < 40; ++i) { const int had = p.Quads(); Frame({}); narrow = std::min(narrow, p.g.lens.fov); for (const Event& e : p.g.events) { if (e.type == Ev::Riposte) { landed = true; lights = p.Quads() - had; } } }
	CHECKM(landed && lights > 60 && narrow < fov - 1.5f && narrow > fov - 8.f, "landed %d, %d more lights, sight from %.1f to %.1f", landed, lights, D(fov), D(narrow));
	const std::string kept = p.g.SaveText(); Play q; std::string err; CHECKM(q.g.LoadGame(kept, kept, err), "%s", err.c_str()); CHECK(!q.g.quests.Learn("hint-riposte"));
	Duel d; const Heard h = Hear(Event{Ev::Riposte, {}, {}, 1, 0, 50.f, ""}, d); CHECK(h.sound >= 0 && h.sound == FindSound("riposte"));
}

int main()
{
	gJson = ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	Happens(); Aim(); Numbers(); Weapons(); Whole();
	return Done("riposte");
}
