// The first playable stage end to end: intro, shrine, a skill, the Bellkeeper, his glaive, save, reload, death.
#include "rig.h"
using namespace ab;

int main()
{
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
