// Melee weapons of the second shore: Reed Delta, Ochre Expanse and Basalt March. Every scene is played with and without what the weapon does.
// The other three regions and the coin sling are in test_arms_second2.cpp, and how strong they all are in test_arms_weight.cpp.
#include "second.h"
using namespace ab;

namespace
{
// ---- Reed Delta ----

void BlueSpindle()
{
	const std::function<float(Yard&)> dye = [](Yard& y) { const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.Parry(id); y.Light(1, 0.3f); return y.Of(id).reveal; };
	const Three r = Thrice(Weapon::BlueSpindle, dye); CHECKM(r.off < 0.1f && r.on > 25.f && r.more > 80.f, "dye for %.0f, %.0f and %.0f s", Dbl(r.off), Dbl(r.on), Dbl(r.more));
	// The dyed man is reached from further off than anybody else.
	const std::function<float(Yard&)> far_ = [](Yard& y) { const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.Parry(id); y.Light(1, 0.6f); const float was = y.Lost(id); y.Of(id).pos = y.d.hero.pos + Vec3(600.f, 0.f, 0.f); y.Of(id).pinned = 2.f; y.Light(1, 0.5f); return y.Lost(id) - was; };
	const auto f = Twice<float>(Weapon::BlueSpindle, far_); CHECKM(f.off <= 0.f && f.on > 8.f, "at six metres %.0f and %.0f", Dbl(f.off), Dbl(f.on));
	{ Yard y(Weapon::BlueSpindle); dye(y); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("spindle_riposte") == 1 && y.Best() == 1); }
	// Without a parry it is a rapier.
	{ Yard y(Weapon::BlueSpindle); const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.in.lock = id; y.Light(3, 0.2f); y.Block(id); y.Light(1, 0.3f); CHECK(y.Offs() == 0 && y.Of(id).reveal <= 0.f); }
	// The thrust that dyes a guardian does nothing else to him.
	{ Yard y(Weapon::BlueSpindle); const int id = Guardian(y, 230.f); const int phase = y.d.boss.phase; y.Parry(id); y.Light(1, 0.3f); CHECK(y.Of(id).reveal > 25.f && y.d.boss.phase == phase); }
}

void Millrace()
{
	// Whether it goes off is settled in test_signs. Here: what turns climbs over a shield, and the first bite of a wheel that stands still does not.
	const std::function<float(Yard&)> shield = [](Yard& y) { y.d.hero.wading = true; y.in.move = {0.f, 1.f, 0.f}; y.Run(1.8f); y.in.move = {}; y.d.hero.wading = false; const int id = y.d.AddFoe(Foe::Bulwark, y.d.hero.pos + Vec3(170.f, 0.f, 0.f), 180.f, 7); y.whole[id] = y.Of(id).hp = y.Of(id).maxHp = 2000.f; y.Of(id).elite = y.Of(id).aware = true; y.Of(id).cool = 999.f; y.in.lock = id; y.d.hero.yaw = 0.f; y.Light(1, 0.6f); return y.Lost(id); };
	const auto r = Twice<float>(Weapon::Millrace, shield); CHECKM(r.off < 15.f && r.on > r.off * 4.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
}
void Lockjaw()
{
	// He backs away, faster than he walks.
	const auto Scene = [](Yard& y, float away) { const int id = y.Put(Foe::Watchman, 210.f, 0.f, true, false, 900.f); y.in.lock = id; y.Of(id).push = {away, 0.f, 0.f}; y.Tick(); y.in.light = true; for (int i = 0; i < 10; ++i) { if (y.Lost(id) <= 0.f) { y.Of(id).push = {away, 0.f, 0.f}; } y.Tick(); } y.Run(0.25f); return id; };
	const std::function<float(Yard&)> back = [&](Yard& y) { const int id = Scene(y, 160.f); return std::fabs(Wrap180(y.Of(id).yaw - DirYaw(y.d.hero.pos - y.Of(id).pos))); };
	const auto r = Twice<float>(Weapon::Lockjaw, back); CHECKM(r.off < 40.f && r.on > 140.f, "turned by %.0f and %.0f degrees", Dbl(r.off), Dbl(r.on));
	const std::function<float(Yard&)> near_ = [&](Yard& y) { return y.Far(Scene(y, 160.f)); };
	const auto n = Twice<float>(Weapon::Lockjaw, near_); CHECKM(n.on < n.off - 40.f, "%.0f and %.0f cm away", Dbl(n.off), Dbl(n.on));
	{ Yard y(Weapon::Lockjaw); Scene(y, 160.f); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1); }
	const std::function<float(Yard&)> strong = [](Yard& y) { const int id = Elite(y, 210.f, Foe::Bulwark); y.in.lock = id; y.in.light = true; for (int i = 0; i < 12; ++i) { if (y.Offs() == 0) { y.Of(id).push = {160.f, 0.f, 0.f}; } y.Tick(); } return y.Of(id).bare; };
	const auto e = Twice<float>(Weapon::Lockjaw, strong); CHECKM(e.off <= 0.f && e.on > 0.5f, "%.1f and %.1f s", Dbl(e.off), Dbl(e.on));
	{ Yard y(Weapon::Lockjaw); const int id = y.Put(Foe::Watchman, 210.f, 0.f, true, false, 900.f); y.in.lock = id; y.Of(id).pinned = 9.f; y.Light(1, 0.05f); CHECK(y.Offs() == 0 && y.Of(id).act != Act::Reel); }
	// Further off with the long bar.
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::Lockjaw, m, [](Yard& y) { const int id = y.Put(Foe::Watchman, 330.f, 0.f, true, false, 900.f); y.in.lock = -1; for (int i = 0; i < 4; ++i) { y.Of(id).push = {120.f, 0.f, 0.f}; y.Tick(); } return static_cast<float>(y.Beats(Beat::Ready)); }); } CHECK(got[0] == 0.f && got[1] == 1.f);
	// With a gate in reach he goes there.
	{ Yard y(Weapon::Lockjaw); StandIn w; w.Add("gate", {330.f, 420.f, 0.f}); y.d.things = &w; const int id = Scene(y, 160.f); y.Run(0.4f); CHECKM(Used(w, "gate") == 1 && y.Of(id).pos.y > 90.f && y.Offs() == 1, "%d, %.0f", Used(w, "gate"), Dbl(y.Of(id).pos.y)); }
	{ Yard y(Weapon::Lockjaw); const int id = Elite(y, 210.f); y.in.lock = id; y.Of(id).push = {160.f, 0.f, 0.f}; y.Tick(); y.Of(id).push = {160.f, 0.f, 0.f}; const float g = y.Of(id).guard; y.Light(1, 0.05f); CHECK(y.Of(id).act != Act::Reel && y.Of(id).guard < g); }
}

void Egret()
{
	const auto Scene = [](Yard& y, float still) { y.d.hero.wading = true; const int id = y.Put(Foe::Watchman, 520.f, 0.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.in.lock = id; y.Run(still); y.Light(1, 0.9f); return id; };
	const std::function<float(Yard&)> stood = [&](Yard& y) { return y.Lost(Scene(y, 1.f)); };
	const Three r = Thrice(Weapon::Egret, stood); CHECKM(r.off <= 0.f && r.on > 25.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	// Long legs: the second step carries him further.
	const std::function<float(Yard&)> far_ = [](Yard& y) { y.d.hero.wading = true; y.Put(Foe::Watchman, 1500.f, 0.f, true, false, 900.f); y.Run(1.f); y.Light(1, 0.9f); return y.d.hero.pos.x; };
	const Three f = Thrice(Weapon::Egret, far_); CHECKM(f.on > f.off + 100.f && f.more > f.on + 60.f, "%.0f, %.0f and %.0f cm", Dbl(f.off), Dbl(f.on), Dbl(f.more));
	{ Yard y(Weapon::Egret); Scene(y, 1.f); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Swung("egret_step") == 1 && y.Best() == 1); }
	{ Yard y(Weapon::Egret); Scene(y, 0.2f); CHECK(y.Offs() == 0); }                                                                                    // too soon
	{ Yard y(Weapon::Egret); y.Run(3.f); CHECK(y.Beats(Beat::Ready) == 0); }                                                                           // dry
	{ Yard y(Weapon::Egret); y.d.hero.wading = true; y.in.move = {0.f, 0.3f, 0.f}; y.Run(3.f); CHECK(y.Beats(Beat::Ready) == 0); }                      // restless
	{ Yard y(Weapon::Egret); y.d.raining = true; y.Run(2.f); CHECK(y.Beats(Beat::Ready) == 0); Stand(y, 2.f); CHECK(y.Beats(Beat::Ready) == 1); }          // a wet street: with his feet set
	{ Yard y(Weapon::Egret); y.d.hero.wading = true; const int id = Guardian(y, 520.f); y.in.lock = id; y.Run(1.f); y.Light(1, 0.9f); CHECK(y.Offs() == 1 && y.Of(id).hp < y.Of(id).maxHp); }
}

void TeethOfTheWeir()
{
	const auto Scene = [](Yard& y, Foe k = Foe::Watchman) { const int id = y.Put(k, 200.f, 0.f, true, false, 900.f); y.d.hero.yaw = 0.f; y.in.lock = id; y.Run(0.2f); y.Strikes(id, 0.7f); Stand(y, 1.2f); return id; };
	const std::function<float(Yard&)> aside = [&](Yard& y) { y.d.hero.wading = true; const int id = Scene(y); return std::fabs(y.Of(id).pos.y); };
	const Three r = Thrice(Weapon::TeethOfTheWeir, aside); CHECKM(r.off < 60.f && r.on > r.off + 70.f && r.more > r.on + 30.f, "%.0f, %.0f and %.0f cm to the side", Dbl(r.off), Dbl(r.on), Dbl(r.more));
	{ Yard y(Weapon::TeethOfTheWeir); y.d.hero.wading = true; Scene(y); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1 && y.d.hero.guard > 85.f); }
	{ Yard y(Weapon::TeethOfTheWeir); Scene(y); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0); }      // dry
	// A wave breaks on him and goes on to either side.
	const std::function<float(Yard&)> wave = [](Yard& y)
	{
		y.d.hero.wading = true; const int l = y.Put(Foe::Watchman, 120.f, -300.f, true, false, 900.f), t = y.Put(Foe::Watchman, 120.f, 300.f, true, false, 900.f); y.Of(l).pinned = y.Of(t).pinned = 9.f; y.d.hero.yaw = 0.f;
		Stand(y, 0.6f); y.d.hero.yaw = 0.f; y.Shoots({1200.f, 0.f, 0.f}, -1, SF_Wave, 1100.f, 25.f); y.d.shots.back().wave = true; y.d.shots.back().pos.z = 0.f; y.d.shots.back().vel = {-1100.f, 0.f, 0.f}; y.d.shots.back().radius = 90.f; y.Run(1.8f); return std::min(y.Lost(l), y.Lost(t)) + (y.seen[Ev::HeroHit] ? -100.f : 0.f);
	};
	const auto w = Twice<float>(Weapon::TeethOfTheWeir, wave); CHECKM(w.off <= 0.f && w.on > 5.f, "%.0f and %.0f", Dbl(w.off), Dbl(w.on));
	{ Yard y(Weapon::TeethOfTheWeir); StandIn s; s.Add("surge", {200.f, 0.f, 0.f}); y.d.things = &s; y.d.hero.wading = true; Stand(y, 0.8f); CHECKM(Used(s, "surge") == 1 && y.Offs() == 1, "%d", Used(s, "surge")); }
	{ Yard y(Weapon::TeethOfTheWeir); y.d.hero.wading = true; const int id = Elite(y, 200.f); y.in.lock = id; y.Run(0.2f); y.Strikes(id, 0.7f); const float g = y.Of(id).guard; Stand(y, 0.9f); CHECK(y.Of(id).guard < g - 5.f && y.Of(id).act != Act::Reel); }
}

void Rainsong()
{
	const auto Scene = [](Yard& y, int cuts) { const int a = y.Put(Foe::Watchman, 180.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, 330.f, 90.f, true, false, 900.f), c = y.Put(Foe::Watchman, 330.f, -90.f, true, false, 900.f); y.in.lock = a; y.Light(cuts); y.Run(0.45f); int n = 0; for (const int id : {a, b, c}) { n += y.Of(id).wet > 5.f && y.Of(id).dazed > 0.f ? 1 : 0; } return static_cast<float>(n); };
	const std::function<float(Yard&)> wet = [&](Yard& y) { y.d.hero.wading = true; return Scene(y, 3); };
	const auto r = Twice<float>(Weapon::Rainsong, wet); CHECKM(r.off == 0.f && r.on == 3.f, "%.0f and %.0f wet", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::Rainsong); y.d.raining = true; CHECK(Scene(y, 3) == 3.f && y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("rainsong_spray") >= 1 && y.Best() == 3); }
	{ Yard y(Weapon::Rainsong); CHECK(Scene(y, 3) == 0.f && y.Beats(Beat::Ready) == 0); }                 // no puddle
	{ Yard y(Weapon::Rainsong); y.d.hero.wading = true; CHECK(Scene(y, 2) == 0.f && y.Offs() == 0); }      // the first two only carry the fans round
	{ Yard y(Weapon::Rainsong); y.d.hero.wading = true; Scene(y, 3); y.Heavy(0.3f, 0.4f); CHECK(y.Offs() == 1); y.Run(3.f); y.Heavy(0.3f, 0.4f); CHECK(y.Offs() == 2); }
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::Rainsong, m, [](Yard& y) { y.d.hero.wading = true; const int id = y.Put(Foe::Watchman, 590.f, 0.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.Of(id).pos.x = 590.f; y.Heavy(0.3f, 0.3f); return y.Of(id).wet; }); } CHECKM(got[0] <= 0.f && got[1] > 5.f, "%.0f %.0f", Dbl(got[0]), Dbl(got[1]));
	{ Yard y(Weapon::Rainsong); y.d.hero.wading = true; const int id = Guardian(y, 230.f); y.in.lock = id; y.Heavy(0.3f, 0.4f); CHECK(y.Offs() == 1 && y.Of(id).dazed <= 0.f); }
}

void RiceKnife()
{
	// He crouches where he has just cut, and the guard who comes along the wall does not find him.
	const std::function<float(Yard&)> seen = [](Yard& y) { y.Heavy(0.3f, 0.5f); const int id = y.Put(Foe::Watchman, 620.f, 0.f, false); y.in.crouched = true; y.in.seen = 0.6f; y.Run(1.5f); return y.Of(id).aware ? 1.f : y.Of(id).doubt; };
	const auto r = Twice<float>(Weapon::RiceKnife, seen); CHECKM(r.off > 0.3f && r.on < 0.05f, "doubt %.2f and %.2f", Dbl(r.off), Dbl(r.on));
	// A friend who comes along behind him keeps what he has.
	const std::function<float(Yard&)> friend_ = [](Yard& y) { y.d.allies.push_back({5, {150.f, 0.f, 0.f}, 60.f}); y.Heavy(0.3f, 0.5f); y.Run(0.2f); for (int i = 0; i < 5; ++i) { y.d.allies[0].hp -= 9.f; y.Tick(); } return y.d.allies[0].hp; };
	const auto a = Twice<float>(Weapon::RiceKnife, friend_); CHECKM(a.off < 20.f && a.on > 59.f, "%.0f and %.0f", Dbl(a.off), Dbl(a.on));
	const std::function<float(Yard&)> lasts = [](Yard& y) { y.Heavy(0.3f, 0.5f); float t = 0.f; while (!y.d.marks.empty() && t < 40.f) { y.Tick(); t += 1.f / 60.f; } return t; };
	const Three t = Thrice(Weapon::RiceKnife, lasts); CHECKM(t.off <= 0.f && t.on > 10.f && t.more > 23.f, "%.0f, %.0f and %.0f s", Dbl(t.off), Dbl(t.on), Dbl(t.more));
	{ Yard y(Weapon::RiceKnife); y.Light(3, 0.2f); CHECK(y.Beats(Beat::Ready) == 0 && y.d.marks.empty()); }
	{ Yard y(Weapon::RiceKnife); y.in.crouched = true; y.Run(0.1f); y.Light(1, 0.4f); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.d.marks.size() == 1); const int id = y.Put(Foe::Watchman, 220.f, 0.f, false); y.Of(id).yaw = 0.f; y.d.hero.pos = {120.f, 0.f, 0.f}; y.Takedown(id); CHECKM(y.Best() == 1 && y.Mem().kept == 1, "%d", y.Best()); }
	{ Yard y(Weapon::RiceKnife); StandIn w; w.Add("grass", {200.f, 0.f, 0.f}); y.d.things = &w; y.Heavy(0.3f, 0.5f); CHECK(Used(w, "grass") == 1 && y.d.marks.size() == 1 && y.d.marks[0].span > 20.f); }
	// Whoever wades in after him goes slowly, a guardian does not.
	{ Yard y(Weapon::RiceKnife); y.Heavy(0.3f, 0.4f); const int id = y.Put(Foe::Watchman, 200.f, 0.f, true, false, 900.f); y.Run(0.2f); CHECK(y.Of(id).slow > 0.f); }
}

void TwinBanks()
{
	const auto Scene = [](Yard& y, bool strikes) { const int a = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, -110.f, 200.f, true, false, 900.f); y.in.lock = a; y.d.hero.yaw = 0.f; y.Run(0.1f); if (strikes) { y.Strikes(b, 0.40f); } y.Run(0.08f); y.Light(1, 0.5f); return b; };
	const std::function<float(Yard&)> hurt = [&](Yard& y) { Scene(y, true); return static_cast<float>(y.seen[Ev::HeroHit]); };
	const auto r = Twice<float>(Weapon::TwinBanks, hurt); CHECKM(r.off == 1.f && r.on == 0.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	const std::function<float(Yard&)> idle = [&](Yard& y) { return y.Of(Scene(y, true)).unarmed; };
	const Three u = Thrice(Weapon::TwinBanks, idle); CHECKM(u.off <= 0.f && u.on > 0.5f && u.more > u.on + 1.f, "%.1f, %.1f and %.1f s", Dbl(u.off), Dbl(u.on), Dbl(u.more));
	{ Yard y(Weapon::TwinBanks); Scene(y, true); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("banks_apart") >= 1 && y.Best() == 1); }
	{ Yard y(Weapon::TwinBanks); Scene(y, false); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0); }
	{ Yard y(Weapon::TwinBanks); const int a = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.in.lock = a; y.Strikes(a, 0.4f); y.Run(0.1f); y.Light(1, 0.4f); CHECK(y.Beats(Beat::Ready) == 0); }      // nobody but the one he is fighting
	{ Yard y(Weapon::TwinBanks); const int a = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f), b = Elite(y, 60.f); y.Of(b).pos = {60.f, 200.f, 0.f}; y.in.lock = a; const float g = y.Of(b).guard; y.Strikes(b, 0.4f); y.Run(0.08f); y.Light(1, 0.3f); CHECK(y.Offs() == 1 && y.Of(b).unarmed <= 0.f && y.Of(b).guard < g - 20.f); }
}

// ---- Ochre Expanse ----

void WellDiver()
{
	const auto Scene = [](Yard& y, Foe k, float at) { const int id = y.Put(k, at, 0.f, true, false, 900.f); y.in.lock = id; y.Heavy(0.3f, 0.25f); return id; };
	const std::function<float(Yard&)> near_ = [&](Yard& y) { return y.Far(Scene(y, Foe::Watchman, 400.f)); };
	const auto r = Twice<float>(Weapon::WellDiver, near_); CHECKM(r.on < r.off - 120.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	// What hangs on the chain takes the shots, from wherever they come.
	const std::function<float(Yard&)> shots = [&](Yard& y) { Scene(y, Foe::Watchman, 380.f); for (const Vec3 from : {Vec3(1200.f, 0.f, 0.f), Vec3(0.f, 1200.f, 0.f), Vec3(-1200.f, 0.f, 0.f)}) { y.Shoots(y.d.hero.pos + from); y.Run(0.95f); } return static_cast<float>(y.seen[Ev::HeroHit]); };
	const auto s = Twice<float>(Weapon::WellDiver, shots); CHECKM(s.off == 3.f && s.on == 0.f, "%.0f and %.0f", Dbl(s.off), Dbl(s.on));
	const std::function<float(Yard&)> lasts = [&](Yard& y) { Scene(y, Foe::Watchman, 380.f); float t = 0.f; while (!y.d.marks.empty() && t < 20.f) { y.Tick(); t += 1.f / 60.f; } return t; };
	const Three t = Thrice(Weapon::WellDiver, lasts); CHECKM(t.off <= 0.f && t.on > 4.f && t.on < 5.5f && t.more > 7.f, "%.1f, %.1f and %.1f s", Dbl(t.off), Dbl(t.on), Dbl(t.more));
	{ Yard y(Weapon::WellDiver); Scene(y, Foe::Watchman, 380.f); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1); y.in.move = {0.f, 1.f, 0.f}; y.Run(1.f); CHECK(y.d.marks.size() == 1 && Dist2D(y.d.marks[0].a, y.d.hero.pos) < 180.f); }
	{ Yard y(Weapon::WellDiver); const int id = Elite(y, 380.f); y.in.lock = id; y.Heavy(0.3f, 0.3f); CHECK(y.Offs() == 0 && y.Of(id).act != Act::Reel); }
	{ Yard y(Weapon::WellDiver); y.in.lock = y.Put(Foe::Watchman, 380.f, 0.f, true, false, 900.f); y.Light(2, 0.3f); CHECK(y.Offs() == 0); }
	{ Yard y(Weapon::WellDiver); StandIn w; w.Add("bucket", {260.f, 0.f, 200.f}); y.d.things = &w; y.Heavy(0.3f, 0.4f); CHECK(Used(w, "bucket") == 1 && y.Offs() == 1 && y.d.marks.size() == 1); }
}

void CaravanGuard()
{
	const auto Scene = [](Yard& y, bool rides, bool blocks, float behind = 200.f)
	{
		if (rides) { y.reins = false; y.in.mounted = true; y.in.pace = 900.f; }
		const int a = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, -behind, -40.f, true, false, 900.f); y.Of(b).pinned = 9.f; y.in.lock = a;
		if (blocks) { y.Block(a, SF_None, 0.2f); } y.d.hero.yaw = 0.f; y.Of(b).pos = y.d.hero.pos + Vec3(-behind, -40.f, 0.f); y.Light(1, 0.5f); return b;
	};
	for (const bool rides : {false, true})
	{
		const std::function<float(Yard&)> back = [&](Yard& y) { return y.Lost(Scene(y, rides, true, rides ? 270.f : 200.f)); };
		const auto r = Twice<float>(Weapon::CaravanGuard, back); CHECKM(r.off <= 0.f && r.on > 15.f, "%s: %.0f and %.0f behind him", rides ? "riding" : "on foot", Dbl(r.off), Dbl(r.on));
		{ Yard y(Weapon::CaravanGuard); Scene(y, rides, true, rides ? 270.f : 200.f); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("caravan_return") >= 1 && y.Best() == 1, "%d %d", y.Beats(Beat::Ready), y.Offs()); }
		{ Yard y(Weapon::CaravanGuard); const int b = Scene(y, rides, false, rides ? 270.f : 200.f); CHECK(y.Offs() == 0 && y.Lost(b) <= 0.f); }
	}
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::CaravanGuard, m, [&](Yard& y) { return y.Lost(Scene(y, false, true, 300.f)); }); } CHECKM(got[0] <= 0.f && got[1] > 15.f, "%.0f %.0f", Dbl(got[0]), Dbl(got[1]));
}

void LongRoad()
{
	const auto Ride = [](Yard& y, float seconds) { y.reins = false; y.in.mounted = true; y.in.pace = 1500.f; y.Run(seconds); };
	const auto Pass = [&](Yard& y, float seconds) { Ride(y, seconds); const Vec3 at = y.d.hero.pos; const int a = y.Put(Foe::Watchman, at.x + 230.f, at.y, true, false, 900.f), b = y.Put(Foe::Watchman, at.x + 380.f, at.y + 40.f, true, false, 900.f); y.d.hero.yaw = 0.f; y.in.lock = a; y.Light(1, 0.1f); return std::make_pair(a, b); };
	const std::function<float(Yard&)> harm = [&](Yard& y) { const auto p = Pass(y, 2.2f); return y.Lost(p.first) + y.Lost(p.second); };
	const auto r = Twice<float>(Weapon::LongRoad, harm); CHECKM(r.on > r.off * 1.6f, "%.0f and %.0f in a pass", Dbl(r.off), Dbl(r.on));
	const std::function<float(Yard&)> down = [&](Yard& y) { const auto p = Pass(y, 2.2f); return (y.Of(p.first).act == Act::Reel ? 1.f : 0.f) + (y.Of(p.second).act == Act::Reel ? 1.f : 0.f); };
	CHECK(Twice<float>(Weapon::LongRoad, down).on == 2.f);
	{ Yard y(Weapon::LongRoad); Pass(y, 2.2f); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("long_road_pass") >= 1 && y.Best() == 2); const float hp = y.Lost(1); y.Light(1, 0.5f); CHECK(y.Offs() == 1 && y.Lost(1) - hp < 60.f); }      // spent: the next one is only a cut
	{ Yard y(Weapon::LongRoad); Pass(y, 0.5f); CHECK(y.Offs() == 0); }
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::LongRoad, m, [&](Yard& y) { float t = 0.f; while (y.Beats(Beat::Ready) == 0 && t < 5.f) { Ride(y, 0.001f); t += 1.f / 60.f; } return t; }); } CHECKM(got[1] < got[0] * 0.8f && got[0] > 1.f && got[0] < 2.6f, "%.1f and %.1f s", Dbl(got[0]), Dbl(got[1]));
	// On foot a long run does half of it.
	{ Yard y(Weapon::LongRoad); y.in.move = {1.f, 0.f, 0.f}; y.in.sprinting = true; y.Run(1.6f); y.in.move = {}; y.in.sprinting = false; const int id = y.Put(Foe::Watchman, y.d.hero.pos.x + 420.f, 0.f, true, false, 900.f); y.in.lock = id; y.Light(1, 0.7f); CHECKM(y.Offs() == 1 && y.Lost(id) > 25.f, "%d %.0f", y.Offs(), Dbl(y.Lost(id))); }
	{ Yard y(Weapon::LongRoad); Ride(y, 2.2f); const int id = Guardian(y, 300.f); y.Of(id).pos = y.d.hero.pos + Vec3(300.f, 0.f, 0.f); y.in.lock = id; y.Light(1, 0.5f); CHECK(y.Offs() == 1 && y.Of(id).act != Act::Reel && y.Of(id).hp < y.Of(id).maxHp); }
}

void DuneWolf()
{
	const auto Scene = [](Yard& y, float lean) { y.d.country = Region::OchreExpanse; const int id = y.Put(Foe::Watchman, 330.f, 0.f, true, false, 900.f); y.in.lock = id; y.Of(id).pinned = 5.f; y.Dodge({0.f, 1.f, 0.f}, 0.45f); y.in.move = {0.f, lean, 0.f}; y.in.light = true; y.Tick(); y.in.move = {}; y.Run(0.55f); return id; };
	const auto Around = [](Yard& y, int id) { return Wrap180(DirYaw(y.d.hero.pos - y.Of(id).pos) - 180.f); };
	const std::function<float(Yard&)> side = [&](Yard& y) { return std::fabs(Around(y, Scene(y, 0.f))); };
	const auto r = Twice<float>(Weapon::DuneWolf, side); CHECKM(r.off < 60.f && r.on > 85.f, "%.0f and %.0f degrees round him", Dbl(r.off), Dbl(r.on));
	// He chooses the side, and nobody sees which until he is there.
	{ Yard y(Weapon::DuneWolf); const float a = Around(y, Scene(y, 1.f)); Yard z(Weapon::DuneWolf); const float b = Around(z, Scene(z, -1.f)); CHECKM(a * b < 0.f, "%.0f and %.0f", Dbl(a), Dbl(b)); }
	{ Yard y(Weapon::DuneWolf); const int id = Scene(y, 0.f); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("dune_wolf_leap") >= 1 && y.Best() == 1 && y.Lost(id) > 20.f && !y.d.marks.empty()); }
	{ Yard y(Weapon::DuneWolf); y.d.raining = true; const int id = y.Put(Foe::Watchman, 330.f); y.in.lock = id; y.Dodge({0.f, 1.f, 0.f}, 0.45f); y.Light(1, 0.4f); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0); }
	{ Yard y(Weapon::DuneWolf); const int id = y.Put(Foe::Watchman, 330.f); y.in.lock = id; y.Light(1, 0.4f); CHECK(y.Offs() == 0); }
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::DuneWolf, m, [](Yard& y) { y.Dodge({0.f, 1.f, 0.f}, 0.f); return y.Mem().armedFor; }); } CHECKM(got[1] > got[0] * 1.8f, "%.1f %.1f", Dbl(got[0]), Dbl(got[1]));
	{ Yard y(Weapon::DuneWolf); y.d.country = Region::OchreExpanse; const int id = Guardian(y, 420.f); y.in.lock = id; y.Dodge({0.f, 1.f, 0.f}, 0.45f); y.Light(1, 0.5f); CHECK(y.Offs() == 1 && y.Of(id).dazed <= 0.f); }
}

void BrassMirage()
{
	const auto Scene = [](Yard& y, float after) { const int a = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, 90.f, 330.f, true, false, 900.f), c = y.Put(Foe::Watchman, 90.f, -330.f, true, false, 900.f); y.Parry(a, SF_None, after); int n = 0; for (const int id : {a, b, c}) { n += y.Of(id).dazed > 0.f ? 1 : 0; } return static_cast<float>(n); };
	const std::function<float(Yard&)> fooled = [&](Yard& y) { return Scene(y, 0.2f); };
	const auto r = Twice<float>(Weapon::BrassMirage, fooled); CHECKM(r.off == 0.f && r.on == 3.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::BrassMirage); Scene(y, 0.2f); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 3 && y.d.marks.size() == 1 && y.d.marks[0].shines); }
	{ Yard y(Weapon::BrassMirage); y.d.raining = true; CHECK(Scene(y, 0.2f) == 0.f && y.Offs() == 0 && y.Beats(Beat::Ready) == 0); }
	{ Yard y(Weapon::BrassMirage); y.world.boxes.push_back({{-900.f, -900.f, 400.f}, {900.f, 900.f, 420.f}}); CHECK(Scene(y, 0.2f) == 0.f); }      // under a roof
	{ Yard y(Weapon::BrassMirage); const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.Block(id); CHECK(y.Offs() == 0); }
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::BrassMirage, m, [&](Yard& y) { return Scene(y, 1.8f); }); } CHECKM(got[0] == 0.f && got[1] == 3.f, "%.0f %.0f", Dbl(got[0]), Dbl(got[1]));
	{ Yard y(Weapon::BrassMirage); const int id = Elite(y, 170.f); const float g = y.Of(id).guard; y.Parry(id); CHECK(y.Of(id).dazed <= 0.f && y.Of(id).guard < g - 8.f); }
}

void Sandglass()
{
	const auto Scene = [](Yard& y, const Vec3& way, bool struck) { const int id = y.Put(Foe::Watchman, 200.f, 0.f, true, false, 900.f); y.in.lock = id; if (struck) { y.Strikes(id, 0.40f); } y.Run(0.32f); y.Dodge({0.f, 1.f, 0.f}, 0.65f); const Vec3 there = y.d.hero.pos; y.Dodge(way, 0.5f); return std::make_pair(Len2D(y.d.hero.pos), Dist2D(y.d.hero.pos, there)); };
	const std::function<float(Yard&)> home = [&](Yard& y) { return Scene(y, {}, true).first; };
	const auto r = Twice<float>(Weapon::Sandglass, home); CHECKM(r.off > 250.f && r.on < 70.f, "%.0f and %.0f cm from where he stood", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::Sandglass); Scene(y, {}, true); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && y.seen[Ev::HeroHit] == 0); }
	{ Yard y(Weapon::Sandglass); Scene(y, {}, false); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0); }                   // nothing struck at him: no clean dodge
	{ Yard y(Weapon::Sandglass); const auto p = Scene(y, {-1.f, 0.f, 0.f}, true); CHECK(y.Offs() == 0 && p.second > 200.f); }     // with a direction it is a dodge like any other
	const std::function<float(Yard&)> lasts = [](Yard& y) { const int id = y.Put(Foe::Watchman, 200.f, 0.f, true, false, 900.f); y.in.lock = id; y.Strikes(id, 0.40f); y.Run(0.32f); y.Dodge({0.f, 1.f, 0.f}, 0.f); float t = 0.f; while ((y.Mem().armed > 0.f || t < 0.3f) && t < 9.f) { y.Tick(); t += 1.f / 60.f; } return t; };
	const Three t = Thrice(Weapon::Sandglass, lasts); CHECKM(t.off < 0.4f && t.on > 2.5f && t.more > 4.5f, "%.1f, %.1f and %.1f s", Dbl(t.off), Dbl(t.on), Dbl(t.more));
	// A strong man keeps his eyes on him, but he has struck where nobody was, and his shield went with the blow.
	const std::function<float(Yard&)> strong = [](Yard& y) { const int id = Elite(y, 200.f, Foe::Bulwark); y.in.lock = id; y.Strikes(id, 0.40f); y.Run(0.32f); y.Dodge({0.f, 1.f, 0.f}, 0.4f); y.Dodge({}, 0.1f); return y.Of(id).bare > 0.f ? y.Of(id).maxGuard - y.Of(id).guard : 0.f; };
	const auto e = Twice<float>(Weapon::Sandglass, strong); CHECKM(e.off <= 0.f && e.on > 20.f, "%.0f and %.0f", Dbl(e.off), Dbl(e.on));
}

// ---- Basalt March ----

void QuarryTooth()
{
	const auto Scene = [](Yard& y, bool moves, float later) { const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.in.lock = id; y.Heavy(0.1f, 0.35f); if (moves) { y.d.hero.pos.x -= 200.f; y.Of(id).pos.x -= 200.f; } y.Run(later); y.Of(id).act = Act::Free; y.Of(id).pos = y.d.hero.pos + Vec3(170.f, 0.f, 0.f); y.d.hero.yaw = 0.f; const Vec3 at = y.d.hero.pos; y.Strikes(id, 0.4f); y.Run(0.8f); return Dist2D(at, y.d.hero.pos) + (y.seen[Ev::HeroHit] ? 1000.f : 0.f); };
	const std::function<float(Yard&)> thrown = [&](Yard& y) { return Scene(y, false, 0.f); };
	const auto r = Twice<float>(Weapon::QuarryTooth, thrown); CHECKM(r.off > 1010.f && r.on < 8.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::QuarryTooth); Scene(y, false, 0.f); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1, "%d %d", y.Beats(Beat::Ready), y.Offs()); }
	{ Yard y(Weapon::QuarryTooth); CHECK(Scene(y, true, 0.f) > 1000.f && y.Offs() == 0); }        // he has walked away from it
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::QuarryTooth, m, [&](Yard& y) { return Scene(y, false, 2.2f); }); } CHECKM(got[0] > 1000.f && got[1] < 8.f, "%.0f %.0f", Dbl(got[0]), Dbl(got[1]));
	{ Yard y(Weapon::QuarryTooth); const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.in.lock = id; y.Light(2, 0.2f); CHECK(y.Beats(Beat::Ready) == 0); }
	{ Yard y(Weapon::QuarryTooth); StandIn w; w.Add("scree", {0.f, 0.f, 0.f}); y.d.things = &w; y.world.boxes.push_back({{160.f, -200.f, 0.f}, {200.f, 200.f, 400.f}}); y.Heavy(0.1f, 0.4f); CHECK(Used(w, "scree") == 1 && y.Offs() == 1 && y.Mem().armed > 1.f); }
}

void TripHammer()
{
	// One heavy strike, and then a tap for each rebound: `late` seconds after it could be tapped.
	const auto Scene = [](Yard& y, int taps, float late = 0.05f, float step = 0.f)
	{
		const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 2000.f); y.Of(id).pinned = 9.f; y.in.lock = id;
		y.in.heavy = y.in.heavyHeld = true; y.Run(0.1f); y.in.heavyHeld = false; y.Run(0.84f);
		if (step > 0.f) { y.Of(id).pos = y.d.hero.pos + Vec3(step, 0.f, 0.f); }
		const float first = y.Lost(id);
		for (int i = 0; i < taps; ++i) { for (int k = 0; k < 40 && i > 0 && y.Mem().armed <= 0.f; ++k) { y.Tick(); } y.Run(late); y.in.heavy = true; y.Tick(); y.Run(0.30f); }
		y.Run(0.3f);
		return std::make_pair(first, y.Lost(id));
	};
	const std::function<float(Yard&)> again = [&](Yard& y) { const auto p = Scene(y, 1); return p.second / std::max(p.first, 1.f); };
	const auto r = Twice<float>(Weapon::TripHammer, again); CHECKM(r.off < 1.01f && r.on > 1.35f && r.on < 1.8f, "%.2f and %.2f times the first strike", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::TripHammer); Scene(y, 1); CHECKM(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Swung("trip_again") == 1 && y.Best() == 1, "%d %d %d", y.Beats(Beat::Ready), y.Offs(), y.Swung("trip_again")); }
	{ Yard y(Weapon::TripHammer); Scene(y, 1, 0.45f); CHECKM(y.Swung("trip_again") == 0, "%d", y.Offs()); }                  // the head is up again
	{ Yard y(Weapon::TripHammer); y.Heavy(0.1f, 0.2f); y.in.heavy = true; y.Tick(); y.Run(0.4f); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0); }      // nothing struck, nothing rebounds
	{ Yard y(Weapon::TripHammer); const auto p = Scene(y, 1, 0.05f, 330.f); CHECK(y.Swung("trip_again") == 1 && p.second <= p.first); }                  // half the reach
	{ Yard y(Weapon::TripHammer); y.world.boxes.push_back({{150.f, -200.f, 0.f}, {200.f, 200.f, 400.f}}); y.in.heavy = y.in.heavyHeld = true; y.Run(0.1f); y.in.heavyHeld = false; y.Run(0.8f); CHECK(y.Beats(Beat::Ready) == 1); }      // stone will do
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::TripHammer, m, [&](Yard& y) { Scene(y, 3); return static_cast<float>(y.Swung("trip_again")); }); } CHECKM(got[0] == 2.f && got[1] == 3.f, "%.0f %.0f", Dbl(got[0]), Dbl(got[1]));
}

void RiftLine()
{
	const auto Scene = [](Yard& y, Foe k = Foe::Watchman) { const int a = y.Put(k, 330.f, -330.f, true, false, 900.f), b = y.Put(Foe::Watchman, 330.f, 330.f, true, false, 900.f); y.in.lock = a; y.Heavy(0.1f, 0.3f); y.in.lock = b; y.Heavy(0.1f, 0.4f); return std::make_pair(a, b); };
	const std::function<float(Yard&)> gap = [&](Yard& y) { const auto p = Scene(y); return Dist2D(y.Of(p.first).pos, y.Of(p.second).pos); };
	const auto r = Twice<float>(Weapon::RiftLine, gap); CHECKM(r.off > 240.f && r.on < 150.f, "%.0f and %.0f cm apart", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::RiftLine); Scene(y); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1, "%d %d", y.Beats(Beat::Ready), y.Offs()); }
	{ Yard y(Weapon::RiftLine); const int a = y.Put(Foe::Watchman, 330.f, -260.f, true, false, 900.f); y.in.lock = a; y.Heavy(0.1f, 0.3f); CHECK(y.d.marks.size() == 1 && y.Offs() == 0); y.Of(a).hp = 0.f; y.Of(a).act = Act::Dead; y.Run(0.1f); CHECK(y.d.marks.empty() && y.Mem().armed <= 0.f); }      // the line falls with him
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::RiftLine, m, [](Yard& y) { const int a = y.Put(Foe::Watchman, 330.f, 0.f, true, false, 900.f); y.in.lock = a; y.Heavy(0.1f, 0.3f); return y.Mem().armedFor; }); } CHECK(got[0] > 5.f && got[1] > got[0] * 1.8f);
	// Alone in front of a wall it takes him there.
	const std::function<float(Yard&)> over = [](Yard& y) { y.world.boxes.push_back({{430.f, -300.f, 0.f}, {470.f, 300.f, 400.f}}); y.d.hero.yaw = 0.f; y.in.aimYaw = 0.f; y.Heavy(0.1f, 0.8f); return y.d.hero.pos.x; };
	const auto o = Twice<float>(Weapon::RiftLine, over); CHECKM(o.on > o.off + 150.f && o.on < 420.f, "%.0f and %.0f", Dbl(o.off), Dbl(o.on));
	{ Yard y(Weapon::RiftLine); StandIn w; w.Add("latch", {520.f, 0.f, 0.f}); y.d.things = &w; y.Heavy(0.1f, 0.5f); CHECK(Used(w, "latch") == 1 && y.Offs() == 1); }
	// The strong one stays, and the other comes to him.
	{ Yard y(Weapon::RiftLine); const auto p = Scene(y, Foe::Bulwark); CHECKM(y.Offs() == 1 && y.Of(p.first).act != Act::Reel && Dist2D(y.Of(p.first).pos, y.Of(p.second).pos) < 330.f, "%.0f", Dbl(Dist2D(y.Of(p.first).pos, y.Of(p.second).pos))); }
}

void AnvilSong()
{
	const auto Scene = [](Yard& y, Foe k, bool strikes) { const int id = y.Put(k, 210.f, 0.f, true, false, 900.f); y.in.lock = id; if (strikes) { y.Strikes(id, 0.42f); } y.Run(0.14f); y.Light(1, 0.5f); return id; };
	const std::function<float(Yard&)> hurt = [&](Yard& y) { Scene(y, Foe::Watchman, true); return static_cast<float>(y.seen[Ev::HeroHit]); };
	const auto r = Twice<float>(Weapon::AnvilSong, hurt); CHECKM(r.on == 0.f && r.off == 1.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	const std::function<float(Yard&)> shaken = [&](Yard& y) { const int id = Scene(y, Foe::Halberdier, true); return y.Of(id).maxGuard - y.Of(id).guard; };
	const Three g = Thrice(Weapon::AnvilSong, shaken); CHECKM(g.on > g.off + 15.f && g.more > g.on + 10.f, "%.0f, %.0f and %.0f of his guard", Dbl(g.off), Dbl(g.on), Dbl(g.more));
	{ Yard y(Weapon::AnvilSong); Scene(y, Foe::Watchman, true); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1); }
	{ Yard y(Weapon::AnvilSong); Scene(y, Foe::Watchman, false); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0); }
	// A guardian's blow is taken on the flat of the sword. He goes on.
	const std::function<float(Yard&)> boss = [](Yard& y) { const int id = Guardian(y, 230.f); y.in.lock = id; y.Strikes(id, 0.42f); y.Run(0.14f); y.Light(1, 0.5f); return static_cast<float>(y.seen[Ev::HeroHit]); };
	const auto b = Twice<float>(Weapon::AnvilSong, boss); CHECKM(b.on == 0.f && b.off == 1.f, "guardian: %.0f and %.0f", Dbl(b.off), Dbl(b.on));
}

void Liftmaster()
{
	const auto Rail = [](Yard& y, bool rail, float at) { if (rail) { y.world.boxes.push_back({{150.f, 60.f, 0.f}, {165.f, 400.f, 70.f}}); y.world.boxes.push_back({{150.f, -400.f, 0.f}, {165.f, 0.f, 70.f}}); } y.d.hero.pos = {0.f, -40.f, 0.f}; y.d.hero.yaw = 0.f; y.Light(1); y.Run(0.12f); const int id = y.Put(Foe::Watchman, at, -40.f, true, false, 900.f); y.in.lock = id; y.in.light = true; y.Tick(); y.Run(0.45f); return id; };
	const std::function<float(Yard&)> up = [&](Yard& y) { const int id = Rail(y, true, 420.f); return y.Of(id).act == Act::Lifted ? y.Lost(id) : 0.f; };
	const auto r = Twice<float>(Weapon::Liftmaster, up); CHECKM(r.off <= 0.f && r.on > 20.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::Liftmaster); const int id = Rail(y, true, 420.f); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("lift_kick") == 1 && y.Of(id).act == Act::Lifted && y.Best() == 1, "%d %d %d", y.Beats(Beat::Ready), y.Offs(), y.Swung("lift_kick")); }
	{ Yard y(Weapon::Liftmaster); Rail(y, false, 420.f); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0); }
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::Liftmaster, m, [&](Yard& y) { return y.Lost(Rail(y, true, 600.f)); }); } CHECKM(got[0] <= 0.f && got[1] > 20.f, "%.0f %.0f", Dbl(got[0]), Dbl(got[1]));
	// A guard that hangs low is as good as a rail.
	{ Yard y(Weapon::Liftmaster); const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.in.lock = id; y.Light(1, 0.2f); CHECK(y.Beats(Beat::Ready) == 0); y.Of(id).guard = y.Of(id).maxGuard * 0.4f; y.Light(1, 0.1f); CHECK(y.Beats(Beat::Ready) == 1); }
	{ Yard y(Weapon::Liftmaster); StandIn w; w.Add("post", {150.f, 0.f, 0.f}); y.d.things = &w; y.Light(1, 0.3f); CHECK(Used(w, "post") == 1 && y.Beats(Beat::Ready) == 1); }
	{ Yard y(Weapon::Liftmaster); const int id = Guardian(y, 230.f); y.in.lock = id; y.Of(id).guard = y.Of(id).maxGuard * 0.3f; y.Light(2, 0.5f); CHECK(y.Offs() == 1 && y.Of(id).act != Act::Lifted); }
}

void StoneHeart()
{
	// One stands in front of him, and the blow comes from behind.
	const std::function<float(Yard&)> behind = [](Yard& y) { y.d.hero.yaw = 0.f; y.in.lock = y.Put(Foe::Watchman, 240.f, 0.f, true, false, 900.f); Stand(y, 0.7f); const int id = y.Put(Foe::Watchman, -190.f, 60.f, true, false, 900.f); y.Strikes(id, 0.6f); y.Run(1.f); return static_cast<float>(y.seen[Ev::HeroHit]); };
	const auto r = Twice<float>(Weapon::StoneHeart, behind); CHECKM(r.off == 1.f && r.on == 0.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	const std::function<float(Yard&)> friend_ = [](Yard& y) { y.d.allies.push_back({5, {-120.f, 60.f, 0.f}, 60.f}); Stand(y, 0.8f); for (int i = 0; i < 5; ++i) { y.d.allies[0].hp -= 9.f; y.Run(0.05f); } return y.d.allies[0].hp; };
	const auto a = Twice<float>(Weapon::StoneHeart, friend_); CHECKM(a.off < 20.f && a.on > 59.f, "%.0f and %.0f", Dbl(a.off), Dbl(a.on));
	{ Yard y(Weapon::StoneHeart); friend_(y); CHECK(y.d.hero.guard < 95.f && y.Offs() == 5); }                     // somebody pays for it
	// He gives up his feet.
	const std::function<float(Yard&)> walked = [](Yard& y) { Stand(y, 0.8f); y.in.move = {1.f, 0.f, 0.f}; y.Run(1.f); return y.d.hero.pos.x; };
	const auto w = Twice<float>(Weapon::StoneHeart, walked); CHECKM(w.off > 40.f && w.on < 3.f, "%.0f and %.0f", Dbl(w.off), Dbl(w.on));
	{ Yard y(Weapon::StoneHeart); y.in.move = {1.f, 0.f, 0.f}; Stand(y, 1.f); CHECK(y.Beats(Beat::Ready) == 0 && y.d.hero.pos.x > 40.f); y.in.guardHeld = false; y.in.move = {}; y.Run(0.3f); Stand(y, 1.f); CHECK(y.Beats(Beat::Ready) == 1); y.in.guardHeld = false; y.in.move = {1.f, 0.f, 0.f}; const float x = y.d.hero.pos.x; y.Run(0.5f); CHECK(y.d.hero.pos.x > x + 100.f); }
	{ Yard y(Weapon::StoneHeart); const int id = y.Put(Foe::Watchman, 200.f, 0.f, true, false, 900.f); y.Block(id); CHECKM(y.Offs() == 1 && y.Best() == 1 && y.Mem().foe == -1, "%d", y.Offs()); }
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::StoneHeart, m, [](Yard& y) { y.d.allies.push_back({5, {-450.f, 0.f, 0.f}, 60.f}); Stand(y, 0.8f); y.d.allies[0].hp = 40.f; y.Run(0.1f); return y.d.allies[0].hp; }); } CHECK(got[0] < 41.f && got[1] > 59.f);
	{ Yard y(Weapon::StoneHeart); StandIn s; s.Add("rubble", {0.f, 0.f, 300.f}); y.d.things = &s; Stand(y, 0.9f); CHECK(Used(s, "rubble") == 1 && y.Offs() == 1); }
}

void FaultReader()
{
	const auto Scene = [](Yard& y, float held) { y.world.boxes.push_back({{380.f, -900.f, 0.f}, {400.f, 900.f, 400.f}}); std::vector<int> v; for (const float e : {-400.f, 0.f, 400.f}) { v.push_back(y.Put(Foe::Veiled, 700.f, e, false)); } v.push_back(y.Put(Foe::Watchman, 900.f, 100.f, false)); y.Heavy(held, 0.4f); int n = 0; for (const int id : v) { n += y.Of(id).reveal > 5.f ? 1 : 0; } return static_cast<float>(n); };
	const std::function<float(Yard&)> found = [&](Yard& y) { return Scene(y, 0.5f); };
	const auto r = Twice<float>(Weapon::FaultReader, found); CHECKM(r.off == 0.f && r.on == 4.f, "%.0f and %.0f through the wall", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::FaultReader); Scene(y, 0.5f); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 4); }
	{ Yard y(Weapon::FaultReader); CHECK(Scene(y, 0.1f) == 0.f && y.Offs() == 0); }        // it has to hum first
	// The note comes up under the nearest one who fights.
	const std::function<float(Yard&)> note = [](Yard& y) { const int id = y.Put(Foe::Watchman, 620.f, 0.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.Heavy(0.5f, 1.2f); return y.Lost(id); };
	const auto n = Twice<float>(Weapon::FaultReader, note); CHECKM(n.off <= 0.f && n.on > 12.f, "%.0f and %.0f", Dbl(n.off), Dbl(n.on));
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::FaultReader, m, [](Yard& y) { const int id = y.Put(Foe::Watchman, 2600.f, 0.f, false); y.Heavy(0.5f, 0.3f); return y.Of(id).reveal; }); } CHECK(got[0] <= 0.f && got[1] > 5.f);
	{ Yard y(Weapon::FaultReader); StandIn w; w.Add("hollow", {900.f, 300.f, 0.f}); y.d.things = &w; y.Heavy(0.5f, 0.4f); CHECK(Used(w, "hollow") == 1); }
}

void ColumnBreak()
{
	const auto Scene = [](Yard& y, bool pillar) { if (pillar) { y.world.boxes.push_back({{-40.f, 170.f, 0.f}, {40.f, 230.f, 400.f}}); } const int a = y.Put(Foe::Watchman, 620.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, 500.f, -260.f, true, false, 900.f); y.Of(a).pinned = y.Of(b).pinned = 9.f; y.d.hero.yaw = 0.f; y.in.lock = -1; y.Run(0.1f); y.Heavy(0.2f, 0.7f); return y.Lost(a) + y.Lost(b); };
	const std::function<float(Yard&)> with = [&](Yard& y) { return Scene(y, true); };
	const auto r = Twice<float>(Weapon::ColumnBreak, with); CHECKM(r.off <= 0.f && r.on > 18.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::ColumnBreak); Scene(y, true); CHECKM(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1, "%d %d", y.Beats(Beat::Ready), y.Offs()); }
	{ Yard y(Weapon::ColumnBreak); CHECK(Scene(y, false) <= 0.f && y.Beats(Beat::Ready) == 0); }
	// Plate chips as well, and hurts the next man.
	{ Yard y(Weapon::ColumnBreak); const int a = y.Put(Foe::Bulwark, 210.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, 640.f, 40.f, true, false, 900.f); y.Of(b).pinned = 9.f; y.in.lock = a; y.Run(0.1f); y.Heavy(0.1f, 0.6f); CHECKM(y.Offs() == 1 && y.Lost(b) > 5.f, "%d %.0f", y.Offs(), Dbl(y.Lost(b))); }
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::ColumnBreak, m, [&](Yard& y) { y.world.boxes.push_back({{-40.f, 170.f, 0.f}, {40.f, 230.f, 400.f}}); y.Run(0.1f); size_t most = 0; y.in.heavy = y.in.heavyHeld = true; y.Run(0.1f); y.in.heavyHeld = false; for (int i = 0; i < 90; ++i) { y.Tick(); most = std::max(most, y.d.shots.size()); } return static_cast<float>(most); }); } CHECKM(got[0] == 4.f && got[1] == 7.f, "%.0f %.0f", Dbl(got[0]), Dbl(got[1]));
	{ Yard y(Weapon::ColumnBreak); StandIn w; w.Add("cover", {0.f, 200.f, 100.f}); y.d.things = &w; Scene(y, true); CHECK(Used(w, "cover") == 1); }
}
} // namespace

int main()
{
	BlueSpindle(); Millrace(); Lockjaw(); Egret(); TeethOfTheWeir(); Rainsong(); RiceKnife(); TwinBanks();
	WellDiver(); CaravanGuard(); LongRoad(); DuneWolf(); BrassMirage(); Sandglass();
	QuarryTooth(); TripHammer(); RiftLine(); AnvilSong(); Liftmaster(); StoneHeart(); FaultReader(); ColumnBreak();
	return Done("arms_second");
}
