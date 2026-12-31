// The first playable stage end to end: intro, shrine, a skill, the Bellkeeper, his glaive, save, reload, death.
#include "rig.h"
using namespace ab;

/** Those who are sent away were not beaten: a patrol counts and a spirit is free only after a fight. */
static void SentAway()
{
	int posts = 0, lost = 0;
	Rig r; r.d.invincible = true;
	const auto Stand = [&r](const Vec3& p) { r.g.stride.pos = {p.x, p.y, r.world.Ground(p + Vec3(0.f, 0.f, 400.f), 3000.f) + 5.f}; r.Run(0.3f); };
	const auto Here = [&r](size_t i) { int n = 0; for (const Fighter& f : r.d.foes) { n += f.encounter == static_cast<int>(i) && f.Alive() ? 1 : 0; } return n; };
	for (size_t i = 0; i < r.world.encounters.size(); ++i)
	{
		const Encounter& e = r.world.encounters[i];
		for (const Thing& t : r.world.things)
		{
			if (t.kind != ThingKind::Relic || t.text != "dummy" || Dist2D(t.pos, e.pos) > 8800.f) { continue; }
			r.g.NewGame(); r.g.SkipIntro(); r.Teleport(t.pos + Vec3(0.f, 0.f, 20.f));
			const Vec3 to = Norm(Flat(e.pos - t.pos)); Stand(t.pos + to * 1500.f);
			const int out = Here(i); if (out == 0) { continue; }
			// Now away from the practice post, which is put away, and only the post.
			++posts; Stand(t.pos + Vec3(-to.y, to.x, 0.f) * 3700.f); lost += Here(i) == out && r.g.prog.rescued.empty() ? 0 : 1;
		}
	}
	CHECKM(posts >= 8 && lost == 0, "%d of %d patrols went away with a practice post", lost, posts);
	// The same at the door of a guardian: whoever was out near the arena comes back after the fight.
	const Arena& a = r.world.arenas[static_cast<size_t>(Boss::PorcelainRegent)]; size_t near = 0; float least = 1e9f;
	for (size_t i = 0; i < r.world.encounters.size(); ++i) { const float d = Dist2D(r.world.encounters[i].pos, a.pos); if (d < least) { least = d; near = i; } }
	r.g.NewGame(); r.g.SkipIntro(); const Vec3 from = Norm(Flat(r.world.encounters[near].pos - a.pos)); r.Teleport(a.gate); Stand(a.pos + from * (a.radius * 0.85f));
	const int before = Here(near); Stand(a.pos + from * (a.radius * 0.7f)); const bool fight = r.d.boss.Active(); const int during = Here(near);
	r.Run(0.5f); r.d.EndBoss(); Stand(a.pos + from * (a.radius * 0.85f));
	CHECKM(before > 0 && fight && during == 0 && Here(near) == before, "%d on patrol %.0f cm from the arena, %d in the fight, %d after it", before, static_cast<double>(least), during, Here(near));
}

/** One group at a time, or everyone: the end of a trial takes only its own fighters along, and the end of a guardian leaves nobody behind. */
static void WhoGoes()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.Run(0.3f); r.d.invincible = true; r.d.ClearFoes();
	const Vec3 at = r.g.stride.pos; constexpr int kSomeone = 900, kTrial = -10, kPosts = -3;
	const auto Count = [&r](int who) { int n = 0; for (const Fighter& f : r.d.foes) { n += f.encounter == who ? 1 : 0; } return n; };
	const auto Put = [&](int who) { r.d.AddFoe(Foe::Watchman, at + Vec3(2500.f, static_cast<float>(who) * 90.f, 0.f), 0.f, who); };
	for (const int who : {kSomeone, kSomeone, kTrial, kTrial, kPosts}) { Put(who); }
	r.d.ClearFoes(kSomeone); CHECKM(Count(kSomeone) == 0 && r.d.foes.size() == 3, "%zu are left after two of five went", r.d.foes.size());
	Put(kSomeone);
	r.g.trial.id = "of-the-test";
	CHECK(r.g.trial.On()); r.g.trial.t = 2.f; r.g.trial.limit = 1.f; r.Tick();
	CHECKM(!r.g.trial.On() && Count(kTrial) == 0 && Count(kSomeone) == 1, "when the trial is over %d of its fighters stand there, and %d of the others", Count(kTrial), Count(kSomeone));
	r.d.StartBoss(Boss::MuteChoir, at + Vec3(800.f, 0.f, 0.f), 180.f, at, 1500.f, false); Put(kPosts); Put(7); const size_t all = r.d.foes.size();
	r.d.EndBoss(); CHECKM(all > 3 && r.d.foes.empty() && !r.d.boss.Active(), "%zu of %zu stay behind when the fight is broken off", r.d.foes.size(), all);
}

int main()
{
	SentAway(); WhoGoes();
	Rig r;
	Game& g = r.g;
	g.NewGame();
	CHECK(g.phase == Phase::Intro);
	r.Run(7.f);
	CHECKM(g.phase == Phase::Play, "control starts after %.1f s", static_cast<double>(r.time));
	CHECK(r.Said(NoteKind::Talk, "why are you on that side?") == 1);
	CHECK(r.Said(NoteKind::Title, "bell tolls") == 1);
	CHECK(g.quests.Active("last-ferry") && g.prog.tracked == "last-ferry");
	CHECK(g.stride.grounded && Dist(g.stride.pos, r.world.start) < 150.f);
	CHECK(g.Unspent() == 2);

	// Rest, and learn something with the two starting points.
	CHECK(r.Touch("shrine-crownreach", Verb::Rest));
	CHECK(g.atShrine == "shrine-crownreach" && g.prog.shrines.count("shrine-crownreach") == 1);
	const int draw = g.graph.FreeEntries()[0];
	CHECK(g.BuySkill(draw) && g.Unspent() == 1);
	CHECK(g.BuySkill(g.graph.NodeOf(Ability::DrawCut)) && g.book.Has(Ability::DrawCut) && g.Unspent() == 0);
	CHECK(!g.BuySkill(g.graph.NodeOf(Ability::RisingEdge)));
	CHECK(g.RefundSkill(draw) == 2 && g.Unspent() == 2);
	CHECK(g.BuyRoute(g.graph.NodeOf(Ability::DrawCut)) && g.Unspent() == 0);
	CHECK(!g.Equip(1, Weapon::TollGlaive));
	g.atShrine.clear();

	// Down the market on foot, through the watch, to the ferry gate.
	const bool there = r.Walk(OnLand(0.f, 134.f), 240.f);
	CHECKM(there, "stopped at %.0f, %.0f with %.0f health", g.stride.pos.x / 100, g.stride.pos.y / 100, g.duel.hero.hp);
	CHECK(g.prog.quests["last-ferry"].step == 1);

	// Die once on purpose. Progress must survive.
	const int xp = g.prog.level * 100000 + g.prog.xp;
	r.Beat(Boss::Bellkeeper, 0);
	r.Teleport(r.world.arenas[0].gate);
	for (int i = 0; i < 2400 && g.phase != Phase::Dead; ++i) { Pad p; p.move = Norm(Flat(r.world.arenas[0].pos - g.stride.pos)); if (g.duel.boss.Active()) { p.move = {}; } r.Tick(p); }
	CHECK(g.phase == Phase::Dead && g.prog.deaths == 1);
	r.Run(4.f);
	CHECKM(g.phase == Phase::Play && Dist(g.stride.pos, r.world.arenas[0].gate) < 600.f, "respawn %.0f cm from the gate", Dist(g.stride.pos, r.world.arenas[0].gate));
	CHECK(g.duel.hero.hp > 99.f && !g.duel.boss.Active());
	CHECK(g.prog.level * 100000 + g.prog.xp >= xp && g.book.Has(Ability::DrawCut));

	// Win. The glaive, the place to try it, and nothing twice.
	const int before = g.prog.Points();
	CHECKM(r.Beat(Boss::Bellkeeper, 6), "the bot could not beat the Bellkeeper, deaths %d", g.prog.deaths);
	CHECK(g.prog.Owns(Weapon::TollGlaive) && g.duel.hero.slots[1] == Weapon::TollGlaive);
	CHECK(g.prog.Points() >= before + 5 && r.Said(NoteKind::Title, "Toll Glaive is yours") == 1);
	CHECK(g.duel.hero.charges == 3);
	int posts = 0;
	for (const Fighter& f : g.duel.foes) { posts += f.kind == Foe::Dummy ? 1 : 0; }
	CHECKM(posts == 2, "%d practice posts", posts);
	CHECK(g.prog.quests["last-ferry"].step == 2);
	r.Run(5.f);
	CHECK(!g.duel.boss.Active());
	{ Pad p; p.swap = true; r.Tick(p); r.Run(0.6f); CHECK(g.duel.hero.Current() == Weapon::TollGlaive); p = Pad(); p.awaken = true; r.Tick(p); r.Run(1.2f); CHECKM(g.duel.hero.Awake(Weapon::TollGlaive), "act %d charges %d", static_cast<int>(g.duel.hero.act), g.duel.hero.charges); }
	r.Run(9.f);
	CHECK(r.Touch("bell-crownreach", Verb::Ring) && g.prog.OuterBells() == 1);

	// Save, reload into a fresh game, and compare.
	r.Run(5.f);
	const std::string text = g.SaveText();
	const int points = g.prog.Points(), owned = g.book.Count();
	std::string err;
	CHECK(g.LoadGame(text, "", err));
	CHECK(g.prog.Points() == points && g.book.Count() == owned && g.prog.Rung(Region::Crownreach));
	CHECK(g.duel.hero.slots[1] == Weapon::TollGlaive && g.prog.quests["last-ferry"].step == 2);
	CHECK(g.SaveText() == text);
	// A save from before a block or a wall came to stand where he waited. He wakes at his shrine and can walk away from it, not inside the stone.
	{
		int walls = 0;
		for (const Placement& p : r.world.items)
		{
			if (p.piece != Piece::Terrace || p.pos.y > kFarShore || walls == 3) { continue; }
			const Vec3 in = p.pos - Vec3(0.f, 0.f, 200.f);
			if (r.world.Free(in, 14.f, 70.f) || r.world.MeshHeight(in.x, in.y) > in.z - 40.f) { continue; }
			Rig old; ++walls;
			CHECK(old.g.LoadGame(text, "", err));
			old.g.prog.safe = in;
			const std::string stale = old.g.SaveText();
			CHECK(old.g.LoadGame(stale, "", err)); old.Run(0.5f);
			const Vec3 woke = old.g.stride.pos;
			CHECKM(r.world.Free(woke + Vec3(0.f, 0.f, 14.f), 30.f, 160.f) && old.g.stride.grounded && Dist2D(woke, r.world.FindThing(old.g.prog.rest)->pos) < 600.f, "he wakes in the wall at %.0f %.0f %.0f", woke.x / 100, woke.y / 100, woke.z / 100);
		}
		CHECKM(walls == 3, "%d walls tried", walls);
	}
	r.Run(2.f);
	CHECK(!g.duel.boss.Active());
	// A rematch pays experience only.
	const int p0 = g.prog.BossCount();
	CHECKM(r.Beat(Boss::Bellkeeper, 6, true), "rematch lost");
	CHECK(g.prog.BossCount() == p0 && r.Said(NoteKind::Title, "Toll Glaive is yours") == 1 && r.Said(NoteKind::Reward, "Rematch won") == 1);
	return Done("game");
}
