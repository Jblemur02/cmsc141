#pragma once
// The main line as a player goes through it, for every test that needs to be somewhere in it. The duels are decided at a touch: test_story and test_far fight them.
#include "rig.h"
#include "saves.h"

namespace mainline
{
inline const char* const kName = "Rika";
inline const char* const kMain = "last-ferry";

inline void Begin(Rig& r) { r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; r.d.invincible = true; }
inline bool Reload(Rig& r) { const bool ok = SavesBack(r.g); r.Run(0.3f); return ok; }
inline bool At(Rig& r, const char* step, const char* quest = kMain) { const ab::QuestStep* s = r.g.quests.Current(quest); const bool ok = s && s->id == step; if (!ok) { std::printf("  %s is at %s, not at %s\n", quest, s ? s->id.c_str() : r.g.quests.Done(quest) ? "its end" : "nothing", step); } return ok; }
/** The duel itself is what test_story and test_far are for. Here he walks up to a guardian, sees him come out, and has him at one blow. */
inline void Win(Rig& r, ab::Boss b)
{
	using namespace ab;
	Game& g = r.g;
	const Arena& a = r.world.arenas[static_cast<int>(b)];
	r.Teleport(a.gate);
	if (!GetBoss(b).built)
	{
		// Nobody has built this guardian yet, so nobody comes out. The day is won the way a duel ends it.
		CHECK(!g.BossReady(b)); r.Run(0.5f);
		r.d.events.push_back({Ev::BossDown, g.stride.pos, {}, static_cast<int>(b), 0, 0.f, ""}); r.Run(1.f);
		CHECKM(g.prog.Has(b), "%s stands", GetBoss(b).id);
		return;
	}
	CHECKM(g.BossReady(b), "%s does not wait for him", GetBoss(b).id);
	// Some gates are a long walk from the ring, and slower through water.
	for (int i = 0; i < 60 * 90 && !g.duel.boss.Active(); ++i) { Pad p; p.move = Norm(Flat(a.pos - g.stride.pos)); r.Tick(p); }
	CHECKM(g.duel.boss.Active() && g.duel.boss.id == b, "%s does not come out", GetBoss(b).id);
	for (int i = 0; i < 60 * 200 && g.duel.boss.Active(); ++i) { if (Fighter* f = r.d.Find(g.duel.boss.fighter)) { f->hp = std::min(f->hp, 1.f); } r.Fight(); }
	CHECKM(g.prog.Has(b) && !g.duel.boss.Active(), "%s stands", GetBoss(b).id);
	r.Run(1.f);
}
inline bool Tells(const Rig& r, const std::string& what) { for (const ab::Note& n : r.said) { if (n.a.find(what) != std::string::npos || n.b.find(what) != std::string::npos) { return true; } } return false; }

/** One guardian of each region and its bell. */
inline void Ring(Rig& r, ab::Boss b, const char* bell)
{
	Win(r, b);
	CHECKM(r.Touch(bell, ab::Verb::Ring), "cannot ring %s", bell);
	r.Run(0.5f);
}

/** Three places in any order, each with something to do and something to get wrong. */
inline void Archive(Rig& r, const char* quest = kMain)
{
	using namespace ab;
	Game& g = r.g;
	CHECK(g.quests.Active("list-index") && g.quests.Active("list-roof") && g.quests.Active("list-boat"));
	CHECK(r.Touch("copyist", Verb::Talk) && Tells(r, "Year, then shore, then hour"));
	CHECK(r.Touch("index-shore", Verb::Use) && g.prog.quests["list-index"].got.empty());
	CHECK(r.Touch("index-year", Verb::Use) && r.Touch("index-hour", Verb::Use) && g.prog.quests["list-index"].got.empty());
	CHECK(r.Touch("index-year", Verb::Use) && r.Touch("index-shore", Verb::Use) && Reload(r) && g.prog.quests["list-index"].got.size() == 2);
	CHECK(r.Touch("index-hour", Verb::Use) && g.quests.Done("list-index") && At(r, "archive", quest) && Reload(r));
	CHECK(r.Touch("loft-page", Verb::Use) && g.quests.Done("list-roof"));
	// Out to the barge, back through the water with the box, and one rest on the bank.
	CHECK(r.Touch("barge-box", Verb::Lift) && g.quests.hands == "barge-box");
	r.Teleport(OnLand(-28.f, 5148.f)); r.Run(0.5f);
	CHECK(r.Press(Verb::Drop) && g.quests.hands.empty());
	const Vec3 lies = r.world.FindThing("barge-box")->pos;
	CHECKM(Dist2D(lies, g.stride.pos) < 150.f, "the box lies %.0f m away", Dist2D(lies, g.stride.pos) / 100);
	CHECK(Reload(r) && Dist2D(r.world.FindThing("barge-box")->pos, lies) < 20.f);
	CHECK(r.Press(Verb::Lift) && g.quests.hands == "barge-box");
	CHECKM(r.Walk(r.world.FindThing("copy-table")->pos, 60.f, 160.f), "%s", "the way from the bank to the table");
	CHECK(r.Press(Verb::Place) && g.quests.Done("list-boat"));
}

/** Over the aqueduct and round the lake, from the torn list to the ledger in the Court. Every step is reloaded in the middle. */
inline void FarHalf(Rig& r)
{
	using namespace ab;
	Game& g = r.g;
	const bool knew = g.prog.notes.count("note-torn-list") > 0;       // whoever reads everything has read it already, and it counts
	CHECK(At(r, knew ? "cross" : "torn-list") && Reload(r));
	// The Ferryman is away. His floor is empty, and by it hangs the list.
	CHECK(!g.BossReady(Boss::LastFerryman));
	r.Teleport(r.world.arenas[static_cast<int>(Boss::LastFerryman)].pos + Vec3(300.f, 0.f, 20.f)); r.Run(3.f);
	CHECK(!g.duel.boss.Active());
	CHECK((knew || r.Touch("note-torn-list", Verb::Read)) && Tells(r, "struck out"));
	CHECK(At(r, "cross") && Reload(r));
	r.Teleport(r.world.arenas[12].gate); r.Run(1.f);
	CHECK(At(r, "far-bells") && g.quests.Fact("crossed"));
	// Five bells, one guardian each, and two of them in the middle of a reload. The gates to the lake stay shut until the last.
	const auto Shut = [&r] { return r.world.layers.test(static_cast<size_t>(Layer::StillwaterShut)) && !r.world.layers.test(static_cast<size_t>(Layer::StillwaterOpen)); };
	Ring(r, Boss::LockWarden, "bell-delta"); Ring(r, Boss::CopperHerdsman, "bell-ochre"); Ring(r, Boss::PillarBearer, "bell-basalt");
	CHECK(At(r, "far-bells") && Reload(r) && g.quests.Line(kMain).find("(3/5)") != std::string::npos && Shut());
	Ring(r, Boss::WaxNotary, "bell-orchard");
	CHECK(Shut() && !Tells(r, "The gates to the lake are opening"));
	Ring(r, Boss::ReefKnight, "bell-mirror");
	CHECK(!Shut() && r.world.layers.test(static_cast<size_t>(Layer::StillwaterOpen)) && Tells(r, "The gates to the lake are opening"));
	CHECK(At(r, "stillwater") && Reload(r) && !Shut());
	r.Teleport(r.world.FindThing("shrine-stillwater")->pos + Vec3(300.f, 0.f, 0.f)); r.Run(0.5f);
	CHECK(At(r, "clerks"));
	Win(r, Boss::KeeperOfFares);
	CHECK(At(r, "clerks") && Reload(r));
	// The manifest is not there to be read before he has found out where to look.
	Win(r, Boss::Archivist);
	CHECK(At(r, "archive") && !g.ThingShown(static_cast<size_t>(r.world.ThingIndex("note-manifest"))));
	// The ferry would take him home now, but with nothing to show it settles nothing.
	CHECK(r.Touch("return-ferry", Verb::Use)); r.Run(0.5f); CHECK(World::RegionAt(g.stride.pos) == Region::HangingCourt && !g.quests.Fact("ledger-home") && At(r, "archive") && !g.BossReady(Boss::LastFerryman));
	Archive(r);
	CHECK(At(r, "manifest") && Reload(r));
	CHECKM(!Tells(r, kName), "%s", "her name is said before the manifest is read");
	CHECK(r.Touch("note-manifest", Verb::Read));
	CHECK(!Tells(r, kName) && At(r, "manifest"));
	CHECK(r.Press(Verb::Read) && Tells(r, kName) && At(r, "manifest"));
	CHECK(r.Press(Verb::Read) && At(r, "ferry-home") && Reload(r));
	CHECK(!g.BossReady(Boss::LastFerryman));
	CHECK(r.Touch("return-ferry", Verb::Use)); r.Run(1.f);
	CHECK(World::RegionAt(g.stride.pos) == Region::HangingCourt && At(r, "ferryman") && Reload(r));
	CHECK(r.Touch("note-ledger", Verb::Read));
}
/** Does whatever a main quest asks for next, wherever a save has left him in it. False when there is nothing to do or it cannot be done. */
inline bool Next(Rig& r, const char* quest)
{
	using namespace ab;
	Game& g = r.g;
	const QuestStep* s = g.quests.Current(quest);
	if (!s) { return false; }
	const std::string id = s->id, was = id + g.quests.Line(quest);
	const auto Of = [&](const std::vector<std::pair<Boss, const char*>>& all) { for (const auto& [b, bell] : all) { if (!g.prog.Rung(GetBoss(b).region)) { if (!g.prog.RegionBeaten(GetBoss(b).region)) { Win(r, b); } r.Touch(bell, Verb::Ring); r.Run(0.5f); return; } } };
	if (id == "docks") { r.Teleport(OnLand(2.f, 140.f)); r.Run(0.5f); }
	else if (id == "guardian") { Win(r, Boss::Bellkeeper); }
	else if (id == "bells") { Of({{Boss::Bellkeeper, "bell-crownreach"}, {Boss::AntlerKing, "bell-cedar"}, {Boss::PorcelainRegent, "bell-harbor"}, {Boss::KilnSaint, "bell-ash"}, {Boss::SnowMarshal, "bell-white"}}); }
	else if (id == "court") { r.Teleport(r.world.arenas[static_cast<int>(Boss::GateSculptor)].gate); r.Run(0.5f); }
	else if (id == "sculptor") { Win(r, Boss::GateSculptor); }
	else if (id == "torn-list") { r.Touch("note-torn-list", Verb::Read); }
	else if (id == "cross") { r.Teleport(r.world.arenas[12].gate); r.Run(1.f); }
	else if (id == "far-bells") { Of({{Boss::LockWarden, "bell-delta"}, {Boss::CopperHerdsman, "bell-ochre"}, {Boss::PillarBearer, "bell-basalt"}, {Boss::WaxNotary, "bell-orchard"}, {Boss::ReefKnight, "bell-mirror"}}); }
	else if (id == "stillwater") { r.Teleport(r.world.FindThing("shrine-stillwater")->pos + Vec3(300.f, 0.f, 0.f)); r.Run(0.5f); }
	else if (id == "clerks") { Win(r, g.prog.Has(Boss::Archivist) ? Boss::KeeperOfFares : Boss::Archivist); }
	else if (id == "archive") { Archive(r, quest); }
	else if (id == "manifest") { r.Touch("note-manifest", Verb::Read); r.Press(Verb::Read); r.Press(Verb::Read); }
	else if (id == "ferry-home") { r.Touch("return-ferry", Verb::Use); r.Run(1.f); }
	else if (id == "ferryman") { Win(r, Boss::LastFerryman); }
	else { return false; }
	r.Run(0.2f);
	const QuestStep* now = g.quests.Current(quest);
	return !now || now->id + g.quests.Line(quest) != was;
}
} // namespace mainline
