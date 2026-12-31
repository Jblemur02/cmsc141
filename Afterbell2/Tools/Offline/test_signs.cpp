// The framework for what each weapon does that no other does: when it is asked, what it can do, when it forgets, how it looks and
// sounds, what every weapon has to keep to, and the three examples. One part each, so that they run side by side.
#include "arms.h"
#include "ab/Game.h"
#include <cmath>
#include <set>
using namespace ab;

namespace
{
constexpr Weapon kProbe = Weapon::DockhandsFriend;
/** What the hooks wrote down. */
struct Seen { std::map<std::string, int> n; std::string order; Vec3 at; float value = 0.f; int foe = -1; } gSeen;
void Saw(const char* what) { ++gSeen.n[what]; gSeen.order += what; gSeen.order += ' '; }

void Asked()
{
	// A light cut: before it, on the blade, counted, over. And what each may change.
	{
		Borrow b(kProbe); gSeen = {};
		b.sheet.sign.swing = [](MeleeCall& c) { Saw("swing"); CHECK(c.combo == 1 && !c.heavy && !c.finisher && c.move && c.power == 1.f); };
		b.sheet.sign.strike = [](MeleeCall& c) { Saw("strike"); CHECK(c.foe && c.blow && c.foe->Alive()); };
		b.sheet.sign.hit = [](MeleeCall& c) { Saw("hit"); CHECK(c.foe && c.dealt > 0.f && c.hits == 1 && !c.killed); };
		b.sheet.sign.cut = [](MeleeCall& c) { Saw("cut"); CHECK(c.hits == 1); };
		b.sheet.sign.miss = [](MeleeCall&) { Saw("miss"); };
		Yard y(kProbe); y.in.lock = y.Put(Foe::Watchman, 150.f); y.Light(1, 0.5f);
		CHECKM(gSeen.order == "swing strike hit cut ", "%s", gSeen.order.c_str());
		gSeen = {}; y.Of(y.in.lock).pos.x = 2000.f; y.in.lock = -1;
		b.sheet.sign.swing = nullptr; b.sheet.sign.cut = [](MeleeCall& c) { Saw("cut"); CHECK(c.hits == 0); };
		y.Run(1.f); y.Light(1, 0.5f);
		CHECKM(gSeen.order == "miss cut ", "%s", gSeen.order.c_str());
	}
	const auto Dealt = [](void (*swing)(MeleeCall&), void (*strike)(MeleeCall&), float far_, Foe who = Foe::Watchman) { Borrow b(kProbe); b.sheet.sign.swing = swing; b.sheet.sign.strike = strike; Yard y(kProbe); const int id = y.Put(who, far_); y.in.lock = id; y.Light(1, 0.4f); return y.Lost(id); };
	const float plain = Dealt(nullptr, nullptr, 150.f);
	CHECK(plain > 0.f);
	CHECKM(std::fabs(Dealt([](MeleeCall& c) { c.power = 2.f; }, nullptr, 150.f) - 2.f * plain) < 0.1f, "power in swing");
	CHECKM(std::fabs(Dealt(nullptr, [](MeleeCall& c) { c.power *= 3.f; }, 150.f) - 3.f * plain) < 0.1f, "power in strike");
	CHECKM(Dealt(nullptr, [](MeleeCall& c) { c.spare = true; }, 150.f) == 0.f, "spare");
	CHECKM(Dealt(nullptr, nullptr, 420.f) == 0.f && Dealt([](MeleeCall& c) { c.move->strikes[0].reach = 500.f; }, nullptr, 420.f) > 0.f, "reach");
	{ const float shield = Dealt(nullptr, nullptr, 150.f, Foe::Bulwark), past = Dealt(nullptr, [](MeleeCall& c) { c.bare = true; }, 150.f, Foe::Bulwark); CHECKM(past > shield * 1.5f, "bare %.1f against %.1f", static_cast<double>(past), static_cast<double>(shield)); }
	{
		// Two in the arc are two strikes, but nobody is asked about twice.
		Borrow b(kProbe); gSeen = {}; b.sheet.sign.strike = [](MeleeCall&) { Saw("strike"); };
		Yard y(kProbe); y.Put(Foe::Watchman, 130.f, -45.f); y.Put(Foe::Watchman, 130.f, 45.f); y.Light(1, 0.4f);
		CHECKM(gSeen.n["strike"] == 2, "%d", gSeen.n["strike"]);
	}
	{
		// The wall, once.
		Borrow b(kProbe); gSeen = {}; b.sheet.sign.wall = [](MeleeCall& c) { Saw("wall"); gSeen.at = c.at; CHECK(Len(c.normal) > 0.9f); }; b.sheet.sign.miss = [](MeleeCall&) { Saw("miss"); };
		Yard y(kProbe); y.world.boxes.push_back({{120.f, -400.f, 0.f}, {160.f, 400.f, 400.f}}); y.Light(1, 0.4f);
		CHECKM(gSeen.order == "wall " && std::fabs(gSeen.at.x - 120.f) < 1.f, "%s at %.0f", gSeen.order.c_str(), static_cast<double>(gSeen.at.x));
	}
	{
		// Into a blow that is on its way.
		Borrow b(kProbe); gSeen = {}; b.sheet.sign.clash = [](MeleeCall& c) { Saw("clash"); CHECK(c.foe != nullptr); }; b.sheet.sign.strike = [](MeleeCall&) { Saw("strike"); };
		Yard y(kProbe); const int id = y.Put(Foe::Watchman, 150.f); y.in.lock = id; y.Strikes(id, 0.30f); y.Light(1, 0.4f);
		CHECKM(gSeen.order.rfind("clash strike", 0) == 0, "%s", gSeen.order.c_str());
		gSeen = {}; y.Run(2.f); y.Light(1, 0.4f); CHECKM(gSeen.n["clash"] == 0, "he was not striking");
	}
	{
		// The buttons, held and let go.
		Borrow b(kProbe); gSeen = {};
		b.sheet.sign.hold = [](MeleeCall& c) { Saw(c.heavy ? "holdh" : "holdl"); gSeen.value = c.held; };
		b.sheet.sign.release = [](MeleeCall& c) { Saw(c.heavy ? "offh" : "offl"); CHECK(c.held > 0.2f); };
		Yard y(kProbe); y.in.light = y.in.lightHeld = true; y.Run(0.3f); y.in.lightHeld = false; y.Tick();
		CHECKM(gSeen.n["holdl"] >= 17 && gSeen.n["offl"] == 1 && gSeen.n["holdh"] == 0 && gSeen.value > 0.25f && gSeen.value < 0.35f, "held %.2f", static_cast<double>(gSeen.value));
		y.Run(1.f); y.Heavy(0.4f, 0.3f); CHECK(gSeen.n["holdh"] >= 23 && gSeen.n["offh"] == 1);
	}
	{
		// A button that is used up does nothing else.
		Borrow b(kProbe); gSeen = {};
		b.sheet.sign.press = [](MeleeCall& c) { static const char* names[] = {"light", "heavy", "guard", "dodge", "sheathe"}; Saw(names[static_cast<int>(c.button)]); return true; };
		Yard y(kProbe); y.Light(); y.Heavy(); y.Dodge({0.f, 1.f, 0.f}); y.in.guard = y.in.guardHeld = true; y.Run(0.2f); const Act a = y.d.hero.act; y.in.guardHeld = false; y.Tick();
		CHECKM(gSeen.order == "light heavy dodge guard " && y.seen[Ev::Swing] == 0 && Len(y.d.hero.pos) < 20.f && a == Act::Free, "%s, %d swings, %.0f cm, %d", gSeen.order.c_str(), y.seen[Ev::Swing], static_cast<double>(Len(y.d.hero.pos)), static_cast<int>(a));
	}
	{
		// A held swing waits, and a guard can keep all of his walk.
		Borrow b(kProbe); b.sheet.sign.hold = [](MeleeCall& c) { if (c.heavy && c.held < 1.4f && c.Ren().act == Act::Attack) { c.Wait(); } };
		Yard y(kProbe); y.Light(2); y.in.heavy = y.in.heavyHeld = true; y.Run(1.f); const bool still = y.seen[Ev::Swing] == 3 && y.d.hero.act == Act::Attack && y.d.hero.t < 0.1f; y.in.heavyHeld = false; y.Run(1.3f);
		CHECKM(still && y.d.hero.act != Act::Attack, "%.2f", static_cast<double>(y.d.hero.t));
	}
	{
		// What kind of swing it is.
		const auto Kind = [](const std::function<void(Yard&)>& play) { Borrow b(kProbe); gSeen = {}; b.sheet.sign.swing = [](MeleeCall& c) { Saw(c.plunge ? "plunge" : c.mounted ? "mounted" : c.finisher && c.heavy ? "finisher" : c.heavy ? "heavy" : c.sprint ? "sprint" : c.counter ? "counter" : c.combo == 1 ? "one" : c.combo == 2 ? "two" : c.combo == 3 && c.finisher ? "three" : "none"); }; Yard y(kProbe); y.in.lock = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 9000.f); play(y); return gSeen.order; };
		const auto Is = [&](const char* what, const std::function<void(Yard&)>& play) { const std::string got = Kind(play); CHECKM(got == what, "'%s' and not '%s'", got.c_str(), what); };
		Is("one two three ", [](Yard& y) { y.Light(3); }); Is("one two finisher ", [](Yard& y) { y.Light(2); y.Heavy(0.05f); }); Is("heavy ", [](Yard& y) { y.Heavy(0.3f); });
		Is("mounted ", [](Yard& y) { y.in.mounted = true; y.reins = false; y.in.pace = 900.f; y.Light(1, 0.3f); });
		Is("sprint ", [](Yard& y) { y.Learn(Ability::DrawCut); y.in.sprinting = true; y.Light(1, 0.3f); });
		Is("counter ", [](Yard& y) { y.Learn(Ability::ReturnStroke); y.Parry(y.in.lock, SF_None, 0.05f); y.in.guardHeld = false; y.Light(1, 0.3f); });
	}
	{
		// Ranged rows: every slice in his hands, somebody in what it left behind, and nothing at all while it is muted.
		const Weapon bow = Weapon::StreetShortbow; Borrow b(bow); gSeen = {}; b.sheet.shot.tick = [](RangedCall& c) { ++gSeen.n["tick"]; if (c.duel.marks.empty() && c.Mem().step++ == 0) { c.Patch({400.f, 0.f, 0.f}, 90.f, 9.f); c.Arm(); } }; b.sheet.shot.cross = [](RangedCall& c) { Saw("cross"); c.GoOff(c.foe->pos, c.foe); };
		{ const Mute quiet(bow); Yard y(bow); y.Run(0.3f); CHECK(gSeen.n["tick"] == 0 && y.d.marks.empty()); }
		Yard y(bow); y.Run(0.2f); const int id = y.Put(Foe::Watchman, 900.f); y.Run(0.1f); CHECK(gSeen.n["tick"] > 10 && y.Mem().armed > 0.f && gSeen.n["cross"] == 0); y.Of(id).pos.x = 400.f; y.Run(0.2f); CHECK(gSeen.n["cross"] == 1 && y.Offs() == 1 && y.Mem().armed <= 0.f); y.d.Rest(); CHECK(y.d.marks.empty() && y.Mem().step == 0);
	}
	// Off the guard, off the blade, out of the way.
	const auto Kept = [](bool (*block)(MeleeCall&)) { Borrow b(kProbe); b.sheet.sign.block = block; Yard y(kProbe); const int id = y.Put(Foe::Watchman, 170.f); y.Block(id); return std::pair<float, int>(y.d.hero.guard, y.seen[Ev::Block]); };
	{ const auto all = Kept([](MeleeCall& c) { CHECK(c.foe && c.blow && !c.shot && Len(c.dir) > 0.9f); return true; }), some = Kept([](MeleeCall& c) { c.blow->guard *= 0.5f; return false; }), none = Kept(nullptr); CHECKM(all.first > some.first && some.first > none.first && all.second == 1 && none.second == 1, "%.1f %.1f %.1f", static_cast<double>(all.first), static_cast<double>(some.first), static_cast<double>(none.first)); }
	{ Borrow b(kProbe); gSeen = {}; b.sheet.sign.parry = [](MeleeCall& c) { Saw(c.perfect ? "perfect" : "parry"); CHECK(c.foe != nullptr); }; b.sheet.sign.block = [](MeleeCall&) { Saw("block"); return false; }; Yard y(kProbe); const int id = y.Put(Foe::Watchman, 170.f); y.Parry(id); CHECKM(gSeen.order == "perfect " || gSeen.order == "parry ", "%s", gSeen.order.c_str()); }
	{
		Borrow b(kProbe); gSeen = {}; b.sheet.sign.dodge = [](MeleeCall& c) { Saw(c.back ? "back" : c.side > 0 ? "right" : c.side < 0 ? "left" : "on"); c.dash = 1.5f; return false; };
		Yard y(kProbe); y.Dodge({0.f, 1.f, 0.f}, 0.8f); const float far_ = y.d.hero.pos.y; for (const Vec3& v : {Vec3(0.f, -1.f, 0.f), Vec3(-1.f, 0.f, 0.f), Vec3(1.f, 0.f, 0.f)}) { y.d.hero.yaw = 0.f; y.Dodge(v, 0.8f); }
		Yard z(Weapon::Refrain); z.Dodge({0.f, 1.f, 0.f}, 0.8f);
		CHECKM(gSeen.order == "right left back on " && far_ > z.d.hero.pos.y * 1.25f, "%s%.0f against %.0f", gSeen.order.c_str(), static_cast<double>(far_), static_cast<double>(z.d.hero.pos.y));
	}
	{ Borrow b(kProbe); gSeen = {}; b.sheet.sign.evade = [](MeleeCall& c) { Saw("evade"); CHECK(c.foe && c.blow); }; Yard y(kProbe); const int id = y.Put(Foe::Watchman, 170.f); y.Strikes(id, 0.4f); y.Run(0.34f); y.Dodge({0.f, 0.3f, 0.f}); CHECKM(gSeen.n["evade"] == 1 && y.d.hero.hp > 99.f, "%d", gSeen.n["evade"]); }
	{
		Borrow b(kProbe); gSeen = {}; b.sheet.sign.incoming = [](MeleeCall& c) { Saw("near"); CHECK(c.shot && Dist(c.shot->pos, c.Ren().pos) < 340.f); return Dist(c.shot->pos, c.Ren().pos) < 220.f; };
		Yard y(kProbe); y.Shoots({900.f, 0.f, 0.f}); y.Run(1.f); CHECKM(gSeen.n["near"] > 1 && y.d.hero.hp > 99.f, "%d", gSeen.n["near"]);
		b.sheet.sign.incoming = [](MeleeCall& c) { if (!c.shot->hero) { c.shot->vel = c.shot->vel * -1.f; c.shot->hero = true; } return false; };
		const int id = y.Put(Foe::Slinger, 900.f); y.Shoots({900.f, 0.f, 0.f}, id); y.Run(1.4f); CHECKM(y.Lost(id) > 0.f && y.d.hero.hp > 99.f, "sent back");
	}
	// Echo, pincer and stance.
	{ Borrow b(kProbe); gSeen = {}; b.sheet.sign.pincer = [](MeleeCall& c, int part) { Saw(part == 0 ? "begins" : part == 1 ? "lands" : "echo"); if (part == 2) { CHECK(c.blow != nullptr); c.blow->damage *= 3.f; } }; Yard y(kProbe); const int id = y.Put(Foe::Watchman, 250.f, 0.f, true, false, 900.f); y.Pincer(id); const float loud = y.Lost(id); b.sheet.sign = {}; Yard z(kProbe); const int j = z.Put(Foe::Watchman, 250.f, 0.f, true, false, 900.f); z.Pincer(j); CHECKM(gSeen.order == "begins lands echo " && loud > z.Lost(j) * 1.3f && z.Lost(j) > 0.f, "%s%.0f against %.0f", gSeen.order.c_str(), static_cast<double>(loud), static_cast<double>(z.Lost(j))); }
	{ Borrow b(kProbe); gSeen = {}; b.sheet.sign.echo = [](MeleeCall&) { Saw("echo"); return true; }; Yard y(kProbe); y.Pincer(y.Put(Foe::Watchman, 250.f)); CHECK(gSeen.n["echo"] == 1 && y.seen[Ev::PincerStart] == 0); }
	{ Borrow b(kProbe); gSeen = {}; b.sheet.sign.stance = [](MeleeCall& c) { Saw(c.on ? "on" : "off"); }; Yard y(kProbe); y.Put(Foe::Watchman, 600.f); y.d.hero.charges = Tune().maxCharges; y.in.awaken = true; y.Run(12.f); CHECKM(gSeen.order == "on off ", "%s", gSeen.order.c_str()); }
	// Somebody falls: in the open, and unheard.
	{ Borrow b(kProbe); gSeen = {}; b.sheet.sign.kill = [](MeleeCall& c) { Saw(c.way != Way::None ? (c.gentle ? "sleep" : "slain") : "beaten"); Saw(c.heard ? "heard" : "quiet"); }; Yard y(kProbe); y.in.lock = y.Put(Foe::Watchman, 150.f, 0.f, true, false, 5.f); y.Light(1, 0.5f); CHECKM(gSeen.order == "beaten quiet ", "%s", gSeen.order.c_str());
		for (const bool gentle : {false, true}) { gSeen = {}; Yard z(kProbe); const int id = z.Put(Foe::Watchman, 600.f, 0.f, false); z.Of(id).yaw = 0.f; z.Takedown(id, gentle); CHECKM(gSeen.order == (gentle ? "sleep quiet " : "slain quiet "), "%s", gSeen.order.c_str()); } }
	// Drawn and put away; every slice; and something left on the ground.
	{
		Borrow b(kProbe); gSeen = {}; b.sheet.sign.swap = [](MeleeCall& c) { Saw(c.on ? "drawn" : "away"); }; b.sheet.sign.tick = [](MeleeCall&) { ++gSeen.n["tick"]; };
		Yard y(kProbe); y.d.hero.slots[1] = Weapon::TollGlaive; y.Run(0.5f); const int before = gSeen.n["tick"]; y.in.swap = true; y.Tick(); y.Run(0.5f); const int after = gSeen.n["tick"]; y.in.swap = true; y.Tick(); y.Run(0.5f);
		CHECKM(gSeen.order == "drawn away drawn " && before >= 30 && after - before < 3 && gSeen.n["tick"] > after + 25, "%s", gSeen.order.c_str());
	}
	{
		Borrow b(kProbe); gSeen = {}; b.sheet.sign.cross = [](MeleeCall& c) { Saw("cross"); gSeen.foe = c.foe->id; CHECK(c.mark && c.mark->kind == 5); }; b.sheet.sign.cut = [](MeleeCall& c) { c.Line({300.f, -200.f, 0.f}, {300.f, 200.f, 0.f}, 40.f, 3.f).kind = 5; };
		Yard y(kProbe); y.Light(1, 0.4f); const int id = y.Put(Foe::Watchman, 700.f); y.Run(0.5f); CHECK(gSeen.n["cross"] == 0); y.Of(id).pos.x = 300.f; y.Run(0.5f); CHECKM(gSeen.n["cross"] == 1 && gSeen.foe == id && y.d.marks.size() == 1, "%d", gSeen.n["cross"]); y.Run(3.f); CHECK(y.d.marks.empty());
	}
	{
		// A cut that falls from above, and turns on the way.
		Borrow b(kProbe); gSeen = {}; b.sheet.sign.fall = [](MeleeCall& c) { ++gSeen.n["fall"]; c.Steer({0.f, 1.f, 0.f}, 900.f); }; b.sheet.sign.swing = [](MeleeCall& c) { if (c.plunge) { Saw("lands"); } };
		Yard y(kProbe); y.Learn(Ability::Rainfall); y.Jump(); y.Run(0.25f); y.in.heavy = true; y.Tick(); y.Run(0.9f);
		CHECKM(gSeen.n["fall"] > 3 && gSeen.n["lands"] == 1 && y.d.hero.pos.y > 40.f, "%d slices, %.0f cm aside", gSeen.n["fall"], static_cast<double>(y.d.hero.pos.y));
	}
	{
		// Another swing out of a miss: it is not asked about again, and it strikes.
		Borrow b(kProbe); gSeen = {}; b.sheet.sign.swing = [](MeleeCall&) { Saw("swing"); };
		b.sheet.sign.miss = [](MeleeCall& c) { Saw("miss"); if (c.Mem().step++ == 0) { Move m = c.def.light[1]; m.id = "again"; m.strikes = {ArcOf(0.1f, 0.2f, 60.f, -60.f, 500.f, 33.f, 10.f)}; CHECK(c.Swing(m, false)); } };
		Yard y(kProbe); const int id = y.Put(Foe::Watchman, 430.f); y.in.lock = id; y.Light(1, 0.9f);
		CHECKM(y.Swung("again") == 1 && gSeen.n["swing"] == 1 && y.Lost(id) > 20.f, "%.0f", static_cast<double>(y.Lost(id)));
	}
	// Muted it is not asked at all.
	{ Borrow b(kProbe); gSeen = {}; b.sheet.sign.tick = [](MeleeCall&) { Saw("tick"); }; const Mute quiet(kProbe); Yard y(kProbe); y.Light(2, 0.3f); CHECK(gSeen.order.empty() && !MeleeOf(kProbe).Any() && SheetOf(kProbe).sign.Any()); }
	CHECK(MeleeOf(Weapon::LostFare).Any() == false && &Sign(kProbe) != &SheetOf(kProbe).shot);
}

void Forgets()
{
	Borrow b(kProbe);
	b.sheet.sign.cut = [](MeleeCall& c) { SignMemory& m = c.Mem(); c.Arm(60.f); m.count = 4; m.value = 2.f; m.foe = 3; m.kept = 9; c.Patch({400.f, 0.f, 0.f}, 100.f, 60.f); c.GuardFor(0.01f); };
	const auto Fresh = [](Yard& y) { const SignMemory& m = y.Mem(); return m.armed <= 0.f && m.count == 0 && m.value == 0.f && m.foe == -1 && y.d.marks.empty(); };
	{ Yard y(kProbe); y.Light(1, 0.4f); CHECK(!Fresh(y) && y.Mem().armed > 50.f); y.d.Rest(); CHECK(Fresh(y) && y.Mem().kept == 9); }
	{ Yard y(kProbe); y.Light(1, 0.4f); y.d.Reset(4); CHECK(Fresh(y) && y.Mem().kept == 0); }
	{ Yard y(kProbe); y.Light(1, 0.4f); y.d.hero.hp = 1.f; const int id = y.Put(Foe::Watchman, 170.f); y.Strikes(id, 0.2f, SF_None, 90.f); y.Run(0.6f); CHECK(y.d.hero.act == Act::Dead && Fresh(y) && y.Mem().kept == 9); }
	{ Yard y(kProbe); y.d.hero.slots[1] = Weapon::TollGlaive; y.Light(1, 0.4f); y.in.swap = true; y.Tick(); y.Run(0.4f); CHECK(y.Mem().armed <= 0.f && y.Mem().count == 0 && y.d.marks.size() == 1); }
	{ b.sheet.sign.keep = true; Yard y(kProbe); y.d.hero.slots[1] = Weapon::TollGlaive; y.Light(1, 0.4f); y.in.swap = true; y.Tick(); y.Run(0.4f); CHECK(y.Mem().armed > 50.f && y.Mem().count == 4); b.sheet.sign.keep = false; }
	for (const bool won : {true, false})
	{
		Yard y(kProbe); y.d.StartBoss(Boss::Bellkeeper, {700.f, 0.f, 0.f}, 180.f, {}, 1500.f, false); y.Light(1, 0.4f); CHECK(!Fresh(y));
		if (won) { Fighter* f = y.d.Find(y.d.boss.fighter); y.in.lock = f->id; for (int i = 0; i < 4000 && y.d.boss.Active(); ++i) { f = y.d.Find(y.d.boss.fighter); f->hp = std::min(f->hp, 3.f); y.d.hero.hp = 100.f; y.d.hero.pos = f->pos - Vec3(150.f, 0.f, 0.f); y.in.light = i % 20 == 0; y.Tick(); if (!y.d.boss.Active()) { break; } } CHECK(!y.d.boss.Active()); }
		else { y.d.StandDown(); }
		CHECKM(Fresh(y), "%s", won ? "won" : "given up");
	}
	{
		// The one number that lasts goes into the save and comes back.
		Progress p; SkillBook k; SkillGraph g; k.Bind(&g); p.Grant(kProbe); p.mastery[static_cast<int>(kProbe)].kept = 7;
		const std::string s = EncodeSave(p, k); Progress q; std::string err; CHECK(DecodeBest(s, "", q, k, err) >= 0 && q.mastery[static_cast<int>(kProbe)].kept == 7 && q.mastery[static_cast<int>(Weapon::CustomsBlade)].kept == 0);
	}
	// It runs down by itself, says so, and the clocks with it.
	{ b.sheet.sign = {}; b.sheet.sign.cut = [](MeleeCall& c) { c.Arm(0.5f); c.Mem().clock[1] = 0.3f; }; Yard y(kProbe); y.Light(1, 0.3f); CHECK(y.Beats(Beat::Ready) == 1); y.Run(0.7f); CHECK(y.Mem().armed <= 0.f && y.Mem().clock[1] <= 0.f && y.Beats(Beat::Faded) == 1); }
}

/** One call in the middle of nothing. */
struct Hand : Yard { Hand() : Yard(kProbe) {} MeleeCall Call() { return MeleeCall(d, in, kProbe); } };
void Verbs()
{
	// To an ordinary soldier.
	{ Hand y; const int id = y.Put(Foe::Watchman, 300.f); MeleeCall c = y.Call(); CHECK(c.Movable(y.Of(id)) && c.Push(y.Of(id), {0.f, 1.f, 0.f}, 900.f)); y.Run(0.6f); CHECKM(y.Of(id).pos.y > 80.f && y.Of(id).pos.y < 260.f, "%.0f", static_cast<double>(y.Of(id).pos.y)); }
	for (const float cm : {120.f, 900.f})
	{
		// He may take a few steps of his own as well: what counts is how much nearer the pull brings him, and that it never brings him too near.
		float at[2] = {};
		for (const bool pull : {false, true}) { Hand y; const int id = y.Put(Foe::Watchman, 600.f, 0.f, false); if (pull) { CHECK(y.Call().Pull(y.Of(id), cm)); } y.Run(0.5f); at[pull] = y.Far(id); }
		CHECKM(cm > 500.f ? at[1] < 180.f && at[1] > 100.f : std::fabs(at[0] - at[1] - cm) < 30.f, "%.0f pulls him from %.0f to %.0f", static_cast<double>(cm), static_cast<double>(at[0]), static_cast<double>(at[1]));
	}
	{ Hand y; const int id = y.Put(Foe::Watchman, 200.f, 0.f, false); CHECK(y.Call().Trip(y.Of(id), 1.2f)); y.Tick(); CHECK(y.Of(id).act == Act::Reel && !y.Of(id).aware); y.Run(1.6f); CHECK(y.Of(id).act != Act::Reel); }
	const auto Struck = [](const std::function<void(MeleeCall&, Fighter&)>& what) { Hand y; const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, true); y.d.hero.hp = 100.f; y.Run(0.2f); if (what) { MeleeCall c = y.Call(); what(c, y.Of(id)); } int cuts = 0; for (int i = 0; i < 180; ++i) { y.Tick(); y.d.hero.hp = 100.f; } cuts = y.seen[Ev::HeroHit] + y.seen[Ev::Telegraph]; return cuts; };
	{ const int plain = Struck(nullptr), disarmed = Struck([](MeleeCall& c, Fighter& f) { CHECK(c.Disarm(f, 6.f)); }), dazed = Struck([](MeleeCall& c, Fighter& f) { CHECK(c.Daze(f, 6.f)); }); CHECKM(plain > 0 && disarmed == 0 && dazed == 0, "%d %d %d", plain, disarmed, dazed); }
	{ Hand y; const int id = y.Put(Foe::Watchman, 900.f, 0.f, true, true), other = y.Put(Foe::Watchman, 900.f, 300.f, true, true); y.Call().Pin(y.Of(id), 2.f); const Vec3 a = y.Of(id).pos, o = y.Of(other).pos; y.Run(1.8f); CHECKM(Dist(a, y.Of(id).pos) < 12.f && Dist(o, y.Of(other).pos) > 100.f, "%.0f and %.0f", static_cast<double>(Dist(a, y.Of(id).pos)), static_cast<double>(Dist(o, y.Of(other).pos))); }
	{ float t[2] = {}; for (const bool slow : {false, true}) { Hand y; const int id = y.Put(Foe::Watchman, 170.f); y.Strikes(id, 0.6f); if (slow) { y.Call().Slow(y.Of(id), 4.f); } while (y.seen[Ev::HeroHit] == 0 && t[slow] < 3.f) { y.Tick(); t[slow] += 1.f / 60.f; } } CHECKM(t[1] > t[0] * 1.2f && t[1] < 2.f, "%.2f and %.2f", static_cast<double>(t[0]), static_cast<double>(t[1])); }
	{ float d[2] = {}; for (const bool daze : {false, true}) { Hand y; const int id = y.Put(Foe::Watchman, 500.f, 0.f, false); if (daze) { y.Call().Daze(y.Of(id), 5.f); } y.Run(0.6f); d[daze] = y.Of(id).aware ? 1.f : y.Of(id).doubt; } CHECKM(d[0] > 0.1f && d[1] < 0.02f, "%.2f and %.2f", static_cast<double>(d[0]), static_cast<double>(d[1])); }
	{ Hand y; const int id = y.Put(Foe::Bulwark, 150.f), man = y.Put(Foe::Watchman, 900.f); CHECK(y.Call().Bare(y.Of(id), 2.f) && !y.Call().Bare(y.Of(man), 2.f)); y.in.lock = id; y.Light(1, 0.4f); const float open = y.Lost(id); Hand z; const int j = z.Put(Foe::Bulwark, 150.f); z.in.lock = j; z.Light(1, 0.4f); CHECKM(open > z.Lost(j) * 1.4f, "%.1f %.1f", static_cast<double>(open), static_cast<double>(z.Lost(j))); }
	// Harm: near and far, behind a wall, now and later, and thrown.
	{ Hand y; const int a = y.Put(Foe::Watchman, 200.f), b = y.Put(Foe::Watchman, 200.f, 500.f), w = y.Put(Foe::Watchman, -200.f); y.world.boxes.push_back({{-120.f, -300.f, 0.f}, {-90.f, 300.f, 400.f}}); const int n = y.Call().Blast({0.f, 0.f, 0.f}, 300.f, 20.f, 10.f); y.Run(0.3f); CHECKM(n == 1 && y.Lost(a) > 10.f && y.Lost(b) == 0.f && y.Lost(w) == 0.f, "%d", n); }
	{ Hand y; const int a = y.Put(Foe::Watchman, 500.f); y.Call().Ring({}, &y.Of(a), 0.5f, 120.f, 25.f, 10.f, "test_ring"); y.Run(0.4f); CHECK(y.Lost(a) == 0.f); y.Run(0.3f); CHECK(y.Lost(a) > 15.f); }
	{ Hand y; const int a = y.Put(Foe::Watchman, 700.f); Shot s; s.pos = {60.f, 0.f, 110.f}; s.vel = {1800.f, 0.f, 0.f}; s.damage = 18.f; s.guard = 8.f; s.life = 1.f; y.Call().Send(s); y.Run(0.8f); CHECK(y.Lost(a) > 10.f && y.d.lodged.empty()); }
	// To an elite, a guardian, a ghost and a sleeper.
	for (const bool boss : {false, true})
	{
		Hand y; int id = 0;
		if (boss) { y.d.StartBoss(Boss::Bellkeeper, {260.f, 0.f, 0.f}, 180.f, {}, 1500.f, false); id = y.d.boss.fighter; } else { id = y.Put(Foe::Halberdier, 260.f); y.Of(id).elite = true; }
		y.Run(0.1f); MeleeCall c = y.Call();
		for (int k = 0; k < 6; ++k)
		{
			Fighter& f = y.Of(id); const Act act = f.act; const Vec3 at = f.pos; const float g0 = f.guard; const int phase = y.d.boss.phase;
			const bool took = k == 0 ? c.Push(f, {0.f, 1.f, 0.f}, 1200.f) : k == 1 ? c.Pull(f, 200.f) : k == 2 ? c.Trip(f, 2.f) : k == 3 ? c.Disarm(f, 2.f) : k == 4 ? c.Pin(f, 2.f) : c.Daze(f, 2.f);
			CHECKM(took == (!boss && k < 2) && f.act == act && Dist(f.pos, at) < 0.1f && f.pinned <= 0.f && f.dazed <= 0.f && f.unarmed <= 0.f && y.d.boss.phase == phase, "verb %d on %s", k, boss ? "a guardian" : "an elite");
			CHECKM(took || g0 - f.guard > 1.f, "verb %d costs %s no posture", k, boss ? "a guardian" : "an elite");
			if (boss) { CHECKM(Len(f.push) < 0.1f, "verb %d pushes a guardian", k); }
		}
		if (boss) { CHECK(!c.Slow(y.Of(id), 3.f)); c.Burn(y.Of(id), 20.f); CHECK(y.Of(id).burn <= 3.f); }
	}
	{ Hand y; const int id = y.Put(Foe::Copy, 200.f); CHECK(!y.Call().Trip(y.Of(id), 1.f) && !y.Call().Pin(y.Of(id), 1.f)); }
	// Where he can be put: before a wall, before an edge, behind somebody, and never into him.
	{ Hand y; y.world.boxes.push_back({{300.f, -400.f, 0.f}, {340.f, 400.f, 400.f}}); CHECK(y.Call().Step({600.f, 0.f, 0.f}, 0.2f)); y.Run(0.3f); CHECKM(y.d.hero.pos.x < 290.f && y.d.hero.pos.x > 180.f, "%.0f", static_cast<double>(y.d.hero.pos.x)); }
	{ struct Beam : FlatWorld { RayHit Ray(const Vec3& a, const Vec3& b) const override { RayHit h = FlatWorld::Ray(a, b); if (h.hit && std::fabs(h.pos.y) < 30.f) { h.tags |= ST_Beam; } return h; } } beam; Hand y; y.d.Bind(&y.book, &beam); CHECK((y.Call().Under() & ST_Beam) != 0); y.d.hero.pos.y = 90.f; CHECK((y.Call().Under() & ST_Beam) == 0); }
	{ Hand y; y.world.boxes.push_back({{300.f, -400.f, 0.f}, {340.f, 400.f, 400.f}}); const RayHit h = y.Call().Trace({0.f, 0.f, 100.f}, {900.f, 0.f, 100.f}); CHECK(h.hit && std::fabs(h.pos.x - 300.f) < 1.f && h.normal.x < -0.9f && !y.Call().Trace({0.f, 0.f, 100.f}, {200.f, 0.f, 100.f}).hit && y.Call().Floor({0.f, 0.f, 100.f}) == 0.f && y.Call().Floor({0.f, 0.f, 900.f}, 300.f) < -1e8f); }
	{ struct Cliff : FlatWorld { float Ground(const Vec3& p, float drop) const override { return p.x > 250.f ? -1e9f : FlatWorld::Ground(p, drop); } } cliff; Hand y; y.d.Bind(&y.book, &cliff); CHECK(y.Call().Step({600.f, 0.f, 0.f}, 0.2f)); y.Run(0.3f); CHECKM(y.d.hero.pos.x <= 250.f && y.d.hero.pos.x > 150.f, "%.0f", static_cast<double>(y.d.hero.pos.x)); }
	{ Hand y; const int id = y.Put(Foe::Watchman, 250.f); CHECK(y.Call().Round(y.Of(id), 180.f, 0.25f, 40.f)); y.Run(0.4f); CHECKM(y.d.hero.pos.x > y.Of(id).pos.x + 60.f && std::fabs(y.d.hero.pos.y) < 60.f && y.Far(id) > y.Of(id).radius + y.d.hero.radius - 1.f, "%.0f %.0f", static_cast<double>(y.d.hero.pos.x), static_cast<double>(y.d.hero.pos.y)); }
	{ Hand y; const int id = y.Put(Foe::Watchman, 250.f); y.world.boxes.push_back({{330.f, -400.f, 0.f}, {360.f, 400.f, 400.f}}); y.Call().Round(y.Of(id), 180.f, 0.25f, 40.f); y.Run(0.4f); CHECKM(y.d.hero.pos.x < 330.f, "through the wall to %.0f", static_cast<double>(y.d.hero.pos.x)); }
	{ Hand y; y.d.StartBoss(Boss::Bellkeeper, {300.f, 0.f, 0.f}, 180.f, {}, 900.f, false); y.Call().Step({-3000.f, 0.f, 0.f}, 0.1f); y.Run(0.2f); CHECK(Dist2D(y.d.hero.pos, y.d.boss.centre) <= 901.f); }
	// On guard, untouchable, giving and taking.
	{ float hp[3] = {}; for (int k = 0; k < 3; ++k) { Hand y; const int id = y.Put(Foe::Watchman, 170.f); y.d.hero.yaw = 0.f; y.Strikes(id, 0.3f); if (k == 1) { y.Call().GuardFor(0.6f); } if (k == 2) { y.Call().Grace(0.6f); } y.Run(0.5f); hp[k] = y.d.hero.hp; } CHECKM(hp[0] < 95.f && hp[1] > 99.f && hp[2] > 99.f, "%.0f %.0f %.0f", static_cast<double>(hp[0]), static_cast<double>(hp[1]), static_cast<double>(hp[2])); }
	{ Hand y; MeleeCall c = y.Call(); y.d.hero.charges = 1; CHECK(!c.Pay(2) && y.d.hero.charges == 1 && c.Pay(1) && y.d.hero.charges == 0); c.Gain(1); CHECK(y.d.hero.charges == 1); y.d.hero.hp = 50.f; c.Heal(10.f); y.d.hero.guard = 10.f; c.Guard(15.f); CHECK(y.d.hero.hp > 55.f && y.d.hero.guard > 20.f); }
	// `real` false is a question: nothing happens.
	{ Hand y; const int id = y.Put(Foe::Watchman, 200.f); MeleeCall c = y.Call(); c.real = false; y.d.hero.charges = 1; c.Hurt(y.Of(id), 50.f, 50.f, false); c.Blast({}, 900.f, 50.f, 50.f); c.Push(y.Of(id), {1.f, 0.f, 0.f}, 900.f); c.Trip(y.Of(id), 1.f); c.Arm(); c.GoOff({}); CHECK(c.Pay(1)); y.Run(0.5f); CHECK(y.Lost(id) == 0.f && y.Of(id).act != Act::Reel && y.d.hero.charges == 1 && !c.Armed() && y.Offs() == 0); }
	// The ground: it slows, it hides, it stops what flies, and there is never too much of it.
	{ Hand y; const int id = y.Put(Foe::Watchman, 900.f, 0.f, true, true), other = y.Put(Foe::Watchman, 900.f, 800.f, true, true); y.Call().Patch({700.f, 0.f, 0.f}, 260.f, 9.f).slows = true; y.Run(1.2f); CHECKM(y.Of(id).pos.x > y.Of(other).pos.x + 40.f, "%.0f against %.0f", static_cast<double>(y.Of(id).pos.x), static_cast<double>(y.Of(other).pos.x)); }
	{ float d[2] = {}; for (const bool hide : {false, true}) { Hand y; const int id = y.Put(Foe::Watchman, 700.f, 0.f, false); y.in.crouched = true; if (hide) { y.Call().Patch({}, 200.f, 9.f).hides = true; } y.Run(0.8f); d[hide] = y.Of(id).aware ? 1.f : y.Of(id).doubt; } CHECKM(d[0] > d[1] + 0.1f, "%.2f and %.2f", static_cast<double>(d[0]), static_cast<double>(d[1])); }
	{ Hand y; y.Call().Line({300.f, -200.f, 0.f}, {300.f, 200.f, 0.f}, 40.f, 9.f).stops = true; y.Shoots({900.f, 0.f, 0.f}); y.Run(1.f); CHECK(y.d.hero.hp > 99.f); }
	{ Hand y; MeleeCall c = y.Call(); for (int i = 0; i < 40; ++i) { c.Patch({100.f * static_cast<float>(i), 0.f, 0.f}, 50.f, 5.f); } CHECKM(y.d.marks.size() == 12 && y.d.marks.back().a.x > 3800.f, "%zu", y.d.marks.size()); c.Lift(); CHECK(y.d.marks.empty()); }
	{ Borrow b(kProbe); gSeen = {}; b.sheet.sign.cross = [](MeleeCall& c) { Saw("cross"); c.Lift(); c.Patch({9000.f, 0.f, 0.f}, 50.f, 5.f); }; Hand y; y.Put(Foe::Watchman, 300.f); y.Put(Foe::Watchman, 300.f, 60.f); y.Call().Patch({300.f, 0.f, 0.f}, 200.f, 9.f); y.Run(0.3f); CHECKM(gSeen.n["cross"] == 1 && y.d.marks.size() == 1, "%d", gSeen.n["cross"]); }
	// The world: nobody answers, somebody does, and somebody will not.
	{
		Hand y; WorldThing t; MeleeCall c = y.Call(); CHECK(!c.Ask("crank", {}, 300.f, t) && !c.Use(t));
		StandIn w; w.Add("crank", {250.f, 0.f, 0.f}); w.Add("skiff", {100.f, 0.f, 0.f}); y.d.things = &w;
		CHECK(c.Ask("crank", {}, 300.f, t) && t.id == 0 && !c.Ask("crank", {}, 100.f, t) && !c.Ask("mirror", {}, 3000.f, t));
		CHECK(c.Ask("skiff", {}, 300.f, t) && c.Use(t, {0.f, 1.f, 0.f}) && w.used.size() == 1 && w.used[0].by == kProbe && w.used[0].id == 1 && w.used[0].dir.y == 1.f);
		w.willing = false; CHECK(!c.Use(t));
	}
}

/** Every weapon of the catalogue keeps to these, however it is filled in. */
void Rules()
{
	int looks = 0, hooks = 0;
	float least = 1.f; std::string which;
	std::map<std::string, std::string> recipes;
	std::set<std::string> known; for (const SoundDef& s : Sounds()) { known.insert(s.id); }
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		const ArmSheet& s = SheetOf(w); const ArmEntry& a = GetArm(w); const Cover c = CoverOf(w); const WeaponDef& d = GetWeapon(w);
		hooks += c.Works() ? 1 : 0; looks += s.look ? 1 : 0;
		CHECKM(i > kBosses || c.state == Cover::State::Transforms, "%s", a.name);
		CHECKM((c.state == Cover::State::Missing || c.state == Cover::State::Waits || !c.known) == (*SignNote(w) != 0), "%s says the wrong thing about itself", a.name);
		CHECKM(!IsRanged(w) || !s.sign.Any(), "%s is a ranged weapon with melee hooks", a.name); CHECKM(IsRanged(w) || !s.shot.Any(), "%s is a melee weapon with ranged hooks", a.name);
		CHECKM(!(IsRanged(w) ? s.shot.waits : s.sign.waits) || *c.asks, "%s waits for the world and does not say for what", a.name);
		CHECKM(d.trial && *d.trial && d.trialGoal > 0 && d.mods[0].name && d.mods[1].name && std::string(d.mods[0].name) != d.mods[1].name && *d.altFinisher, "%s has no trial or no modifiers", a.name);
		for (const char* t : {d.trial, d.altFinisher, d.mods[0].text, d.mods[1].text, d.mods[0].name, d.mods[1].name}) { for (const char* k = t; *k; ++k) { CHECKM(*k > 0 && *k < 127, "%s: %s", a.name, t); } CHECKM(std::string(t).size() < 78, "%s: too long for the page: %s", a.name, t); }
		if (s.trial.text) { CHECKM(s.trial.goal > 0 && c.state != Cover::State::Missing, "%s has a trial that nothing counts", a.name); }
		// Sounds exist, and nobody sounds like anybody else.
		std::string recipe;
		for (const SoundLayer* l : {&s.accent.impact[0], &s.accent.impact[1], &s.accent.impact[2], &s.accent.ready, &s.accent.off}) { CHECKM(!*l->sound || known.count(l->sound), "%s asks for a sound called %s", a.name, l->sound); CHECKM(l->volume >= 0.f && l->volume <= 1.f && l->pitch > 0.4f && l->pitch < 2.5f, "%s: %s at %.2f and %.2f", a.name, l->sound, static_cast<double>(l->volume), static_cast<double>(l->pitch)); }
		for (const SoundLayer& l : s.accent.impact) { if (*l.sound) { char t[64]; std::snprintf(t, sizeof(t), "%s@%d ", l.sound, static_cast<int>(std::lround(l.pitch * 40.f))); recipe += t; } }
		CHECKM(*s.accent.impact[0].sound && *s.accent.ready.sound && *s.accent.off.sound, "%s is silent", a.name);
		if (i > kBosses) { CHECKM(s.accent.broad > 0.1f && s.accent.broad <= 1.f && s.accent.linger > 0.04f && s.accent.linger < 0.6f, "%s has no trail", a.name); if (s.accent.own) { CHECKM(recipes.emplace(recipe, a.name).second, "%s sounds like %s: %s", a.name, recipes[recipe].c_str(), recipe.c_str()); } }
		// A shape of its own is a sound model, and can be told from every other of the family.
		if (!s.look) { continue; }
		const KitMesh& m = GetGear(static_cast<Gear>(i));
		CHECKM(m.Triangles() > 100 && m.Triangles() < 12000, "%s has %zu triangles", a.name, m.Triangles());
		for (const MeshPart& p : m.parts) { bool good = p.pos.size() == p.nrm.size() && p.pos.size() == p.uv.size(); for (const uint32_t k : p.idx) { good = good && k < p.pos.size(); } for (const Vec3& v : p.nrm) { good = good && std::fabs(Len(v) - 1.f) < 0.02f; } for (const Vec3& v : p.pos) { good = good && std::isfinite(v.x + v.y + v.z); } CHECKM(good, "%s: broken part of %s", a.name, GetMat(p.mat).id); }
		if (!IsRanged(w)) { const float r = GetGear(static_cast<Gear>(KinOf(w))).hi.x * GetFamily(w).reach; CHECKM(m.hi.x < r * 1.35f + 15.f && m.hi.x > r * 0.42f, "%s reaches %.0f, its blows %.0f", a.name, static_cast<double>(m.hi.x), static_cast<double>(r)); }
		for (int k = 0; k < kWeapons; ++k)
		{
			const Weapon o = static_cast<Weapon>(k);
			if (o == w || std::string(GetArm(o).family) != a.family || (SheetOf(o).look && k > i)) { continue; }
			const float un = Unlike(SideOf(w), SideOf(o));
			if (un < least) { least = un; which = std::string(a.name) + " and " + GetArm(o).name; }
			CHECKM(un >= 0.30f, "%s looks like %s from the side (%.2f)", a.name, GetArm(o).name, static_cast<double>(un));
		}
	}
	std::printf("  %d of %d weapons work, %d have a shape of their own; the two most alike: %s, %.2f\n", hooks, kWeapons, looks, which.c_str(), static_cast<double>(least));
	// The three lists hold everybody exactly once, and the page in Docs does not claim more than there is.
	std::set<int> all; size_t n = 0; for (int s = 0; s < static_cast<int>(Shelf::Count); ++s) { for (const Weapon w : OnShelf(static_cast<Shelf>(s))) { all.insert(static_cast<int>(w)); ++n; } }
	CHECKM(n == 117 && all.size() == 117 && OnShelf(Shelf::First).size() == 42 && OnShelf(Shelf::Second).size() == 42 && OnShelf(Shelf::Ranged).size() == 33, "%zu of %zu", all.size(), n);
	const std::string page = ReadAll(AB_ROOT "/Docs/Weapons.md");
	for (int i = 0; i < kWeapons; ++i) { const ArmEntry& a = GetArm(static_cast<Weapon>(i)); const size_t at = page.find(std::string("| ") + a.name + " | " + a.family + " |"); CHECKM(at != std::string::npos, "%s is not in Docs/Weapons.md: run tool_weapons", a.name); if (at != std::string::npos) { const std::string row = page.substr(at, page.find('\n', at) - at); CHECKM(row.find(a.signature) != std::string::npos && (row.find("| Works |") == std::string::npos || CoverOf(static_cast<Weapon>(i)).Works()), "Docs/Weapons.md claims too much for %s: run tool_weapons", a.name); } }
	// The heavy blow of a layered recipe is fuller, and all three layers sound.
	Yard y(Weapon::Pendulum); Heard h[3]; CHECK(Layers(Event{Ev::Hit, {}, {}, 1, 0, 1.f, ""}, y.d, h) == 3 && h[0].sound == FindSound("hit_iron") && Layers(Event{Ev::Hit, {}, {}, 1, 1, 1.f, ""}, y.d, h) == 3 && h[0].sound == FindSound("finish_iron") && Layers(Event{Ev::Parry, {}, {}, 1, 0, 1.f, ""}, y.d, h) == 1);
}

bool gCalm = false;       // the wild weapon below holds still while everything comes to rest
/** Half a minute of everything at once. Nothing breaks, nobody is stuck, a guardian stays a guardian, and the same buttons give the same fight. */
void Riot(Weapon w, const char* name)
{
	Vec3 last[2]; float left[2] = {};
	for (int again = 0; again < 2; ++again)
	{
		Yard y(w, 5u); StandIn world; world.any = true; y.d.things = &world; y.d.hero.slots[1] = w == Weapon::TollGlaive ? Weapon::Refrain : Weapon::TollGlaive; y.Learn(Ability::Rainfall);
		y.world.boxes.push_back({{900.f, -900.f, 0.f}, {940.f, 900.f, 400.f}});
		Rng r(77);
		for (int round = 0; round < 3; ++round)
		{
			y.d.ClearFoes(7); y.d.hero.pos = {};
			if (round == 2) { y.d.StartBoss(Boss::Bellkeeper, {500.f, 0.f, 0.f}, 180.f, {}, 1200.f, false); }
			else { for (const Foe k : {Foe::Watchman, Foe::Bulwark, Foe::Slinger, Foe::Halberdier}) { y.Put(k, r.R(250.f, 800.f), r.R(-500.f, 500.f), round == 0, true); } }
			int phase = y.d.boss.phase;
			for (int t = 0; t < 600; ++t)
			{
				const float u = r.R(0.f, 1.f);
				y.in.light = u < 0.10f; y.in.lightHeld = r.R(0.f, 1.f) < 0.5f; if (u > 0.10f && u < 0.14f) { y.in.heavy = y.in.heavyHeld = true; } else if (u > 0.95f) { y.in.heavyHeld = false; }
				if (u > 0.20f && u < 0.22f) { y.in.guard = y.in.guardHeld = true; } else if (u > 0.30f && u < 0.35f) { y.in.guardHeld = false; }
				y.in.dodge = u > 0.40f && u < 0.42f; y.in.echo = u > 0.50f && u < 0.51f; y.in.swap = u > 0.60f && u < 0.603f; y.in.sheathe = u > 0.70f && u < 0.705f; y.in.awaken = u > 0.80f && u < 0.803f;
				if (t % 20 == 0) { y.in.move = r.R(0.f, 1.f) < 0.3f ? Vec3() : YawDir(r.R(0.f, 360.f)); y.in.crouched = r.R(0.f, 1.f) < 0.2f; y.in.sprinting = r.R(0.f, 1.f) < 0.2f; y.d.hero.wading = r.R(0.f, 1.f) < 0.5f; y.d.raining = t % 40 == 0; y.d.freezing = t % 60 == 0; }
				if (r.R(0.f, 1.f) < 0.01f) { y.Jump(); }
				if (r.R(0.f, 1.f) < 0.02f) { y.Shoots(y.d.hero.pos + YawDir(r.R(0.f, 360.f)) * 800.f, -1, r.R(0.f, 1.f) < 0.5f ? SF_Fire : SF_Frost); }
				y.d.hero.hp = std::max(y.d.hero.hp, 60.f);
				const Fighter* b = y.d.Find(y.d.boss.fighter); const float was = b ? b->hp : 0.f;
				y.Tick();
				const Hero& h = y.d.hero;
				if (!std::isfinite(h.pos.x + h.pos.y + h.pos.z + h.hp + h.guard + h.yaw + h.vel.x + h.push.x) || h.pos.z < -1.f || h.pos.z > 1500.f) { CHECKM(false, "%s loses him at %d", name, t); break; }
				if (h.warping && h.warpTo.x > 902.f && h.warpTo.x < 938.f && std::fabs(h.warpTo.y) < 880.f) { CHECKM(false, "%s puts him into the wall", name); break; }
				if (y.d.marks.size() > 24) { CHECKM(false, "%s litters", name); break; }
				b = y.d.Find(y.d.boss.fighter);
				if (round == 2 && b)
				{
					if (y.d.boss.phase > phase + 1 || b->pinned > 0.f || b->dazed > 0.f || b->unarmed > 0.f || b->act == Act::Lifted || was - b->hp > b->maxHp * 0.34f) { CHECKM(false, "%s takes liberties with a guardian", name); break; }
					phase = y.d.boss.phase;
				}
			}
			if (round == 2) { y.d.StandDown(); }
			y.d.ClearFoes(-1); y.in = HeroInput(); y.in.lock = -1; gCalm = true; y.Run(3.f); gCalm = false;
			CHECKM(y.d.hero.act == Act::Free, "%s leaves him in the middle of something (%d)", name, static_cast<int>(y.d.hero.act));
		}
		last[again] = y.d.hero.pos; left[again] = y.d.hero.guard;
	}
	CHECKM(Dist(last[0], last[1]) < 0.001f && std::fabs(left[0] - left[1]) < 0.001f, "%s does not do the same thing twice", name);
}
/** It can end a fight with the pincer like any other. */
void Closes(Weapon w, const char* name, uint32_t seed = 1u)
{
	Yard y(w, seed); const int id = y.Put(Foe::Watchman, 300.f, 0.f, true, false, 20.f); y.Pincer(id); CHECKM(y.Down(id), "%s cannot end a fight with the pincer", name);
}
void Storm(int part, int parts)
{
	int run = 0;
	for (int i = kBosses + 1; i < kWeapons; ++i) { const Weapon w = static_cast<Weapon>(i); if (!IsRanged(w) && SheetOf(w).sign.Any() && run++ % parts == part) { Riot(w, GetArm(w).name); Closes(w, GetArm(w).name); } }
	std::printf("  %d weapons with an art of their own\n", run);
}

/** A weapon whose every hook does something wild with whatever is near: no verb may break the game, whoever calls it and when. */
int gWild = 0;
void Wild(MeleeCall& c)
{
	if (gCalm) { return; }
	Fighter* f = c.foe ? c.foe : c.Nearest(c.Ren().pos, 900.f);
	const Vec3 at = c.Ren().pos + YawDir(c.Random(0.f, 360.f)) * c.Random(0.f, 1500.f);
	WorldThing t;
	++gWild;
	switch (static_cast<int>(c.Random(0.f, 30.99f)))
	{
	case 0: c.Arm(c.Random(0.1f, 3.f)); break;
	case 1: c.GoOff(at, f); break;
	case 2: c.Fade(); break;
	case 3: if (f) { c.Hurt(*f, 6.f, 6.f, false); } break;
	case 4: c.Blast(at, 300.f, 6.f, 4.f); break;
	case 5: c.Ring(at, f, 0.3f, 200.f, 6.f, 4.f, "wild"); break;
	case 6: { Shot s; s.pos = c.Ren().pos + Vec3(0.f, 0.f, 120.f); s.vel = YawDir(c.Random(0.f, 360.f)) * 1500.f; s.damage = 5.f; s.guard = 2.f; s.life = 1.f; c.Send(s); } break;
	case 7: if (f) { c.Stagger(*f, 0.4f, 4.f); } break;
	case 8: if (f) { c.Push(*f, at - f->pos, 1400.f); } break;
	case 9: if (f) { c.Pull(*f, 900.f); } break;
	case 10: if (f) { c.Trip(*f, 1.f); } break;
	case 11: if (f) { c.Disarm(*f, 1.f); } break;
	case 12: if (f) { c.Pin(*f, 1.f); } break;
	case 13: if (f) { c.Slow(*f, 1.f); c.Daze(*f, 1.f); } break;
	case 14: if (f) { c.Bare(*f, 1.f); c.Mark(*f, 2.f); c.Reveal(*f, 2.f); } break;
	case 15: if (f) { c.Burn(*f, 2.f); c.Chill(*f, 2.f); c.Wet(*f, 2.f); } break;
	case 16: c.Step(at, 0.2f, 60.f); break;
	case 17: if (f) { c.Round(*f, c.Random(0.f, 360.f), 0.2f); } break;
	case 18: c.GuardFor(0.4f); c.Grace(0.1f); break;
	case 19: c.Guard(4.f); c.Heal(2.f); break;
	case 20: if (c.Pay(1)) { c.Gain(1); } break;
	case 21: c.Line(c.Ren().pos, at, 40.f, 2.f).slows = true; break;
	case 22: { GroundMark& m = c.Patch(at, 200.f, 2.f); m.hides = m.stops = true; m.most = 1; } break;
	case 23: c.Lift(); break;
	case 24: if (c.Ask("crank", at, 300.f, t)) { c.Use(t, at); } break;
	case 25: c.Swing(c.def.light[1], false); break;
	case 26: c.Swing(c.def.finisher, true, true); break;
	case 27: c.Stop(); break;
	case 28: c.Wait(); break;
	case 29: c.Steer(at, 800.f); c.Walk(0.5f); break;
	default: c.Sound(at, 900.f); c.Play("clack", at); c.Trial(c.Mem().count++); break;
	}
}
bool WildBool(MeleeCall& c) { Wild(c); return c.Random(0.f, 1.f) < 0.3f; }
void Chaos()
{
	// One of each way to hold a weapon.
	for (const Weapon w : {Weapon::DockhandsFriend, Weapon::WatchmansRest, Weapon::ForkedPath, Weapon::Eelgrass, Weapon::SeaWall, Weapon::Clinker, Weapon::QuietSummit, Weapon::Rainsong})
	{
		Borrow b(w); MeleeSign& s = b.sheet.sign; const int before = gWild;
		s.swing = s.strike = s.hit = s.cut = s.miss = s.wall = s.clash = s.fall = s.parry = s.evade = s.stance = s.kill = s.swap = s.cross = Wild;
		s.hold = s.release = s.tick = [](MeleeCall& c) { if (c.Random(0.f, 1.f) < 0.04f) { Wild(c); } };
		s.press = s.block = s.dodge = s.incoming = s.echo = WildBool; s.pincer = [](MeleeCall& c, int) { Wild(c); };
		Riot(w, GetArm(w).name); CHECKM(gWild - before > 300, "%d", gWild - before);
		// Whatever it does while the pincer runs, the pincer runs. Only `echo` may take the button away, and does it knowingly.
		b.sheet.sign = MeleeSign(); s.strike = s.hit = s.kill = Wild; s.incoming = WildBool; s.pincer = [](MeleeCall& c, int) { Wild(c); };
		for (uint32_t seed = 1; seed <= 40; ++seed) { Closes(w, GetArm(w).name, seed); }
	}
}

void Trials()
{
	// The family's trial counts how often it goes off, among people who strike back, and starts over with every wound.
	{
		Borrow b(Weapon::Millrace); b.sheet.sign.cut = [](MeleeCall& c) { c.GoOff(c.at, c.hits > 0 ? c.foe : nullptr); };
		Yard y(Weapon::Millrace); const int id = y.Put(Foe::Watchman, 150.f, 0.f, true, false, 5000.f); y.in.lock = id; y.Light(4, 0.4f); CHECKM(y.Best() == 4, "%d", y.Best());
		y.Strikes(id, 0.1f); y.Run(0.8f); y.log.clear(); y.Light(2, 0.4f); CHECKM(y.Best() == 2, "after a wound %d", y.Best());
		Yard z(Weapon::Millrace); z.in.lock = z.Put(Foe::Dummy, 150.f); z.Light(3, 0.4f); CHECK(z.Best() == 0 && z.Offs() == 3);
	}
	// What the family's modifiers do when it goes off.
	const auto With = [](ModEffect e, float v, const std::function<float(Yard&)>& read)
	{
		Borrow b(Weapon::Millrace); b.sheet.sign.cut = [](MeleeCall& c) { if (c.Mem().step++ < 3) { c.GoOff(c.at); c.Hurt(*c.foe, 40.f, 0.f, false); } };
		WeaponDef& d = const_cast<WeaponDef&>(GetWeapon(Weapon::Millrace)); const Modifier was = d.mods[0]; d.mods[0] = {"Test", "Test", e, v};
		float out[2] = {};
		for (const bool on : {false, true}) { Yard y(Weapon::Millrace); y.d.hero.masteryDone[static_cast<int>(Weapon::Millrace)] = true; y.d.hero.modifier[static_cast<int>(Weapon::Millrace)] = on ? 1 : 0; y.d.hero.guard = 20.f; y.d.hero.charges = 0; y.in.lock = y.Put(Foe::Watchman, 150.f, 0.f, true, false, 9000.f); out[on] = read(y); }
		d.mods[0] = was;
		return Pair<float>{out[0], out[1]};
	};
	{ const auto r = With(ModEffect::SignGuard, 10.f, [](Yard& y) { y.Light(1, 0.1f); return y.d.hero.guard; }); CHECKM(r.on > r.off + 5.f, "%.1f %.1f", static_cast<double>(r.off), static_cast<double>(r.on)); }
	{ const auto r = With(ModEffect::SignCharge, 3.f, [](Yard& y) { y.Light(3, 0.1f); return static_cast<float>(y.d.hero.charges); }); CHECKM(r.on > r.off, "%.0f %.0f", static_cast<double>(r.off), static_cast<double>(r.on)); }
	{ const auto r = With(ModEffect::SignForce, 1.2f, [](Yard& y) { y.Light(1, 0.1f); return y.Lost(y.in.lock); }); CHECKM(r.on > r.off + 5.f && r.on < r.off + 12.f, "%.1f %.1f", static_cast<double>(r.off), static_cast<double>(r.on)); }
	{ const auto r = With(ModEffect::SignHaste, 1.25f, [](Yard& y) { y.Light(2, 0.f); return y.d.hero.rate; }); CHECKM(std::fabs(r.on / r.off - 1.25f) < 0.01f, "%.2f %.2f", static_cast<double>(r.off), static_cast<double>(r.on)); }
	// Without an art of its own a weapon counts finishers, really.
	{ Borrow b(kProbe); Yard y(kProbe); y.in.lock = y.Put(Foe::Watchman, 150.f, 0.f, true, false, 9000.f); for (int i = 0; i < 2; ++i) { y.Light(2); y.Heavy(0.05f, 0.7f); } CHECKM(PlainTrial(kProbe) && y.Best() == 2, "%d", y.Best()); }
}

void World3()
{
	// A tag that the world begins to answer changes what the weapon says of itself.
	const std::vector<std::string> all = WorldTags();
	CHECK(CoverOf(Weapon::Millrace).known && !*SignNote(Weapon::Millrace));
	WorldTags().clear();
	CHECK(!CoverOf(Weapon::Millrace).known && CoverOf(Weapon::Millrace).Works() && *SignNote(Weapon::Millrace));
	WorldTags().push_back("current"); CHECK(CoverOf(Weapon::Millrace).known && !*SignNote(Weapon::Millrace)); WorldTags().clear();
	Borrow b(kProbe); b.sheet.sign.tick = [](MeleeCall&) {}; b.sheet.sign.asks = "crank"; b.sheet.sign.waits = true; CHECK(!CoverOf(kProbe).Works() && *SignNote(kProbe));
	WorldTags().push_back("crank"); CHECK(CoverOf(kProbe).Works()); WorldTags() = all;
}

// ---- The three examples ----

void Swinging()
{
	// Pendulum. Past him, and back up: he leaves the ground.
	const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Watchman, 1200.f, 0.f, true, false, 400.f); y.in.lock = id; y.Heavy(0.05f); for (int i = 0; i < 120 && y.d.hero.act == Act::Attack && y.d.hero.t < y.d.hero.mv->LastHit() + 0.02f; ++i) { y.Tick(); } y.Of(id).pos = y.d.hero.pos + Vec3(260.f, 0.f, 0.f); y.in.light = true; bool up = false; for (int i = 0; i < 45; ++i) { y.Tick(); up = up || y.Of(id).act == Act::Lifted; } return up ? y.Lost(id) : 0.f; };
	const auto r = Twice<float>(Weapon::Pendulum, Scene);
	CHECKM(r.off == 0.f && r.on > 30.f, "%.0f against %.0f", static_cast<double>(r.on), static_cast<double>(r.off));
	{ Yard y(Weapon::Pendulum); Scene(y); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("pendulum_up") == 1 && y.Best() == 1); }
	// A blow that lands, a flat cut that misses, and a hand that waits too long: nothing.
	{ Yard y(Weapon::Pendulum); y.in.lock = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.Heavy(0.05f, 0.05f); CHECK(y.Beats(Beat::Ready) == 0); }
	{ Yard y(Weapon::Pendulum); y.Light(1, 0.5f); CHECK(y.Beats(Beat::Ready) == 0); }
	{ Yard y(Weapon::Pendulum); y.Heavy(0.05f, 1.5f); y.Light(1, 0.4f); CHECK(y.Beats(Beat::Ready) == 1 && y.Beats(Beat::Faded) == 1 && y.Offs() == 0); }
	// The longer chain, once it is mastered.
	float far_[2] = {}; for (const int m : {0, 1}) { for (float at = 300.f; at < 560.f; at += 10.f) { Yard y(Weapon::Pendulum); const int i = static_cast<int>(Weapon::Pendulum); y.d.hero.masteryDone[i] = true; y.d.hero.modifier[i] = m; const int id = y.Put(Foe::Dummy, 3000.f); y.Heavy(0.05f); for (int k = 0; k < 120 && !y.Mem().armed; ++k) { y.Tick(); } y.d.hero.pos = {}; y.Of(id).pos = {at, 0.f, 0.f}; y.in.lock = id; y.in.light = true; y.Run(0.5f); if (y.Lost(id) > 0.f) { far_[m] = at; } } }
	CHECKM(far_[1] > far_[0] + 40.f, "%.0f and %.0f", static_cast<double>(far_[0]), static_cast<double>(far_[1]));
}
void Sealed()
{
	// Seal Cutter. A quiet end tells who has the key; a loud one, or a sleeper's neighbour who heard, does not.
	const auto Post = [](Yard& y, bool alarm) { const int guard = y.Put(Foe::Watchman, 600.f, 0.f, false), chief = y.Put(Foe::Halberdier, 2600.f, 900.f, false), other = y.Put(Foe::Watchman, 2500.f, -900.f, false); y.Of(chief).role = Role::Captain; y.Of(guard).yaw = y.Of(chief).yaw = y.Of(other).yaw = 0.f; if (alarm) { y.Of(other).aware = true; y.Of(other).pos = {1500.f, -500.f, 0.f}; y.Of(other).cool = 999.f; } y.Takedown(guard); CHECK(y.Down(guard) && y.Of(other).reveal <= 0.f); return y.Of(chief).reveal; };
	const auto r = Twice<float>(Weapon::SealCutter, [&](Yard& y) { return Post(y, false); });
	CHECKM(r.off <= 0.f && r.on > 20.f, "%.0f against %.0f", static_cast<double>(r.on), static_cast<double>(r.off));
	{ Yard y(Weapon::SealCutter); CHECK(Post(y, true) <= 0.f && y.Offs() == 0); }
	{ Yard y(Weapon::SealCutter); Post(y, false); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Mem().kept == 1 && y.Best() == 1 && y.d.marks.size() == 1); const GroundMark& m = y.d.marks[0]; CHECK(Dot(Norm(m.b - m.a), Norm(Vec3(2000.f, 900.f, 0.f))) > 0.95f); }
	{ Yard y(Weapon::SealCutter); const int guard = y.Put(Foe::Watchman, 600.f, 0.f, false); y.Of(guard).yaw = 0.f; y.Takedown(guard); CHECK(y.Offs() == 0); }
}
void Milling()
{
	// Millrace. Eight paces through water and the first cut bites three times. The same steps on dry stone are only steps.
	const auto Run = [](Yard& y, bool wet, float north) { y.d.hero.wading = wet; y.in.move = {0.f, north, 0.f}; y.Run(1.6f); y.in.move = {}; y.d.hero.wading = false; const int id = y.d.AddFoe(Foe::Watchman, y.d.hero.pos + Vec3(150.f, 0.f, 0.f), 180.f, 7); y.whole[id] = y.Of(id).hp = y.Of(id).maxHp = 900.f; y.Of(id).aware = true; y.Of(id).cool = 999.f; y.in.lock = id; y.d.hero.yaw = 0.f; y.Light(1, 0.6f); const float first = y.Lost(id); y.Light(1, 0.6f); return first / std::max(y.Lost(id) - first, 1.f); };
	const auto r = Twice<float>(Weapon::Millrace, [&](Yard& y) { return Run(y, true, 1.f); });
	CHECKM(r.off < 1.3f && r.on > 1.9f, "%.2f against %.2f", static_cast<double>(r.on), static_cast<double>(r.off));
	{ Yard y(Weapon::Millrace); CHECK(Run(y, false, 1.f) < 1.3f && y.Offs() == 0); }
	{ Yard y(Weapon::Millrace); Run(y, true, 1.f); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("millrace_roll") == 1, "%d %d", y.Beats(Beat::Ready), y.Offs()); }
	// A river that says where it flows helps whoever goes with it, and nobody else.
	for (const float way : {1.f, -1.f}) { Yard y(Weapon::Millrace); struct River : StandIn { bool Answer(const ThingAsk& q, WorldThing& out) override { out = {"current", 0, q.at, {0.f, 1.f, 0.f}, 60.f}; return std::string(q.tag) == "current"; } } river; y.d.things = &river; Run(y, false, way); CHECKM(y.Offs() == (way > 0.f ? 1 : 0), "%.0f", static_cast<double>(way)); }
}
} // namespace

int main(int argc, char** argv)
{
	const int part = argc > 1 ? std::atoi(argv[1]) : -1;
	if (part < 0 || part == 0) { Asked(); Forgets(); Verbs(); Trials(); World3(); }
	if (part < 0 || part == 1) { Rules(); Swinging(); Sealed(); Milling(); }
	for (int k = 0; k < 2; ++k) { if (part < 0 || part == 2 + k) { Storm(k, 2); } }
	if (part < 0 || part == 2) { Chaos(); }
	return Done("signs");
}
