// Melee weapons of the Orchard of Names, the Mirror Coast and the Stillwater, and the coin sling. The other half is in test_arms_second.cpp.
#include "second.h"
using namespace ab;

namespace
{
// ---- The Orchard of Names ----

void PlumRain()
{
	const auto Scene = [](Yard& y, bool cuts) { const int id = y.Put(Foe::Watchman, 240.f, 0.f, true, false, 900.f); y.in.lock = id; y.Of(id).pinned = 9.f; y.Jump(); y.Run(0.15f); if (cuts) { y.in.light = true; y.Tick(); } for (int i = 0; i < 200 && y.in.airborne; ++i) { y.Tick(); } y.Run(0.15f); return id; };
	const std::function<float(Yard&)> lost = [&](Yard& y) { return y.Of(Scene(y, true)).dazed; };
	const auto r = Twice<float>(Weapon::PlumRain, lost); CHECKM(r.off <= 0.f && r.on > 0.4f, "%.1f and %.1f", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::PlumRain); Scene(y, true); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && y.d.marks.size() == 1 && y.d.marks[0].hides, "%d %d", y.Beats(Beat::Ready), y.Offs()); }
	{ Yard y(Weapon::PlumRain); Scene(y, false); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0 && y.d.marks.empty()); }      // a jump is no cut
	{ Yard y(Weapon::PlumRain); y.in.lock = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.Light(3, 0.2f); CHECK(y.Offs() == 0); }
	{ Yard y(Weapon::PlumRain); const int id = Elite(y, 240.f, Foe::Bulwark); y.in.lock = id; y.Jump(); y.Run(0.15f); y.in.light = true; y.Tick(); for (int i = 0; i < 200 && y.in.airborne; ++i) { y.Tick(); } y.Run(0.1f); CHECK(y.Offs() == 1 && y.Of(id).dazed <= 0.f && y.Of(id).bare > 0.f); }      // a strong man only holds his shield the wrong way
	// Somebody who has not noticed him does not notice him now.
	const std::function<float(Yard&)> doubt = [](Yard& y) { y.Jump(); y.Run(0.15f); y.in.light = true; y.Tick(); for (int i = 0; i < 200 && y.in.airborne; ++i) { y.Tick(); } y.in.crouched = true; y.in.seen = 0.6f; const int id = y.Put(Foe::Watchman, 600.f, 0.f, false); y.Run(1.5f); return y.Of(id).aware ? 1.f : y.Of(id).doubt; };
	const auto d = Twice<float>(Weapon::PlumRain, doubt); CHECKM(d.off > 0.3f && d.on < 0.05f, "doubt %.2f and %.2f", Dbl(d.off), Dbl(d.on));
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::PlumRain, m, [&](Yard& y) { Scene(y, true); return y.d.marks.empty() ? 0.f : y.d.marks[0].span; }); } CHECK(got[0] > 2.5f && got[1] > got[0] * 1.8f);
}

void SapTap()
{
	const auto Scene = [](Yard& y, bool deep, float wait = 0.f) { const int a = y.Put(Foe::Watchman, 190.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, 60.f, 260.f, true, false, 900.f); y.in.lock = a; if (deep) { y.Heavy(0.1f, 0.2f); } y.Run(wait); y.Of(b).pos = y.d.hero.pos + Vec3(60.f, 260.f, 0.f); y.Strikes(b, 0.8f); float t = 0.f; while (y.seen[Ev::HeroHit] == 0 && t < 4.f) { y.Tick(); t += 1.f / 60.f; } return t; };
	const std::function<float(Yard&)> late = [&](Yard& y) { return Scene(y, true); };
	const auto r = Twice<float>(Weapon::SapTap, late); CHECKM(r.on > r.off * 1.25f && r.on < 3.f, "%.2f and %.2f s", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::SapTap); Scene(y, true); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1); }
	{ Yard y(Weapon::SapTap); CHECK(std::fabs(Scene(y, false) - r.off) < 0.05f && y.Offs() == 0); }
	{ Yard y(Weapon::SapTap); const int id = y.Put(Foe::Watchman, 190.f, 0.f, true, false, 900.f); y.in.lock = id; y.Light(2, 0.1f); CHECK(y.Beats(Beat::Ready) == 0); y.Light(1, 0.1f); CHECK(y.Beats(Beat::Ready) == 1); }      // three light points, or one deep one
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::SapTap, m, [&](Yard& y) { const int id = y.Put(Foe::Watchman, 190.f, 0.f, true, false, 900.f); y.in.lock = id; y.Heavy(0.1f, 0.2f); y.Strikes(id, 0.8f); y.Run(0.05f); return y.Of(id).slow; }); } CHECKM(got[0] > 1.5f && got[1] > got[0] * 1.8f, "%.1f %.1f", Dbl(got[0]), Dbl(got[1]));
	{ Yard y(Weapon::SapTap); StandIn w; w.Add("vine", {190.f, 0.f, 100.f}); y.d.things = &w; y.Light(1, 0.4f); CHECK(Used(w, "vine") == 1 && y.Beats(Beat::Ready) == 1); }
	{ Yard y(Weapon::SapTap); const int id = Guardian(y, 230.f); y.in.lock = id; y.Heavy(0.1f, 0.3f); const float g = y.Of(id).guard; y.Strikes(id, 0.8f); y.Run(0.05f); CHECK(y.Offs() == 1 && y.Of(id).slow <= 0.f && y.Of(id).guard < g - 5.f); }
}

void BriarRose()
{
	const auto Scene = [](Yard& y, float held, const Vec3& walk = {}) { const int id = y.Put(Foe::Watchman, 320.f, 0.f, true, true, 900.f); y.Of(id).cool = 0.8f; y.in.lock = id; y.in.light = y.in.lightHeld = true; y.Tick(); y.Run(0.5f); y.in.move = walk; y.Run(held); y.in.move = {}; y.in.lightHeld = false; return id; };
	const std::function<float(Yard&)> bites = [&](Yard& y) { return y.Lost(Scene(y, 1.8f)); };
	const auto r = Twice<float>(Weapon::BriarRose, bites); CHECKM(r.on > r.off + 14.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	// He does not come nearer, and Ren does not go anywhere either.
	const std::function<float(Yard&)> closer = [&](Yard& y) { const int id = Scene(y, 1.8f); return y.Far(id); };
	const auto f = Twice<float>(Weapon::BriarRose, closer); CHECKM(f.on > f.off + 35.f, "%.0f and %.0f", Dbl(f.off), Dbl(f.on));
	const std::function<float(Yard&)> walked = [&](Yard& y) { Scene(y, 1.5f, {0.f, -1.f, 0.f}); return std::fabs(y.d.hero.pos.y); };
	const auto w = Twice<float>(Weapon::BriarRose, walked); CHECKM(w.off > 200.f && w.on < 30.f, "%.0f and %.0f", Dbl(w.off), Dbl(w.on));
	{ Yard y(Weapon::BriarRose); const int id = Scene(y, 1.f); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1 && y.d.marks.size() <= 1); y.Run(0.3f); CHECK(y.Of(id).pinned <= 0.f && y.d.marks.empty()); }      // he lets go, and so do the thorns
	{ Yard y(Weapon::BriarRose); const int id = y.Put(Foe::Watchman, 320.f, 0.f, true, false, 900.f); y.in.lock = id; y.Light(2, 0.4f); CHECK(y.Offs() == 0 && y.Of(id).pinned <= 0.f); }
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::BriarRose, m, [&](Yard& y) { const int id = y.Put(Foe::Watchman, 320.f, 0.f, true, false, 900.f); y.in.lock = id; y.in.light = y.in.lightHeld = true; float t = 0.f; for (int i = 0; i < 600; ++i) { y.Tick(); t += y.Of(id).pinned > 0.f ? 1.f / 60.f : 0.f; if (t > 0.1f && y.Of(id).pinned <= 0.f) { break; } } return t; }); } CHECKM(got[0] > 3.5f && got[0] < 4.5f && got[1] > 5.5f, "%.1f %.1f", Dbl(got[0]), Dbl(got[1]));
	{ Yard y(Weapon::BriarRose); const int id = Elite(y, 300.f); y.in.lock = id; const float g = y.Of(id).guard; y.in.light = y.in.lightHeld = true; y.Run(1.2f); CHECK(y.Offs() == 1 && y.Of(id).pinned <= 0.f && y.Of(id).guard < g - 20.f && y.Of(id).guard > g - 60.f); }
}

void MemoryLeaf()
{
	const auto Scene = [](Yard& y, bool parries) { const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); for (const float e : {-150.f, 150.f}) { const int c = y.Put(Foe::Copy, 260.f, e, true); y.Of(c).cool = 99.f; } if (parries) { y.Parry(id); } y.Of(id).pos = y.d.hero.pos + Vec3(750.f, 200.f, 0.f); y.Of(id).pinned = 2.f; y.in.lock = -1; y.Light(1, 0.5f); return id; };
	const std::function<float(Yard&)> cut = [&](Yard& y) { return y.Lost(Scene(y, true)); };
	const auto r = Twice<float>(Weapon::MemoryLeaf, cut); CHECKM(r.off <= 0.f && r.on > 10.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::MemoryLeaf); const int id = Scene(y, true); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && y.Of(id).reveal > 5.f); }
	{ Yard y(Weapon::MemoryLeaf); const int id = Scene(y, false); CHECK(y.Offs() == 0 && y.Of(id).reveal <= 0.f && y.Lost(id) <= 0.f); }
	const std::function<float(Yard&)> known = [](Yard& y) { const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.Parry(id); return y.Of(id).reveal; };
	const Three t = Thrice(Weapon::MemoryLeaf, known); CHECKM(t.off <= 0.f && t.on > 7.f && t.more > 18.f, "%.0f, %.0f and %.0f s", Dbl(t.off), Dbl(t.on), Dbl(t.more));
	{ Yard y(Weapon::MemoryLeaf); const int id = Guardian(y, 230.f); const int phase = y.d.boss.phase; y.Parry(id); y.Light(1, 0.5f); CHECK(y.Offs() == 1 && y.Of(id).reveal > 5.f && y.d.boss.phase == phase); }
}

void PrunersMoon()
{
	const auto Scene = [](Yard& y, bool threads) { y.d.hero.hp = 50.f; const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.in.lock = id; if (threads) { y.Heavy(0.1f, 0.1f); } y.Light(1, 0.3f); return y.d.hero.hp - 50.f; };
	const std::function<float(Yard&)> heals = [&](Yard& y) { return Scene(y, true); };
	const Three r = Thrice(Weapon::PrunersMoon, heals); CHECKM(r.off < 0.5f && r.on > 6.f && r.on < 9.f && r.more > r.on + 2.f, "%.1f, %.1f and %.1f", Dbl(r.off), Dbl(r.on), Dbl(r.more));
	{ Yard y(Weapon::PrunersMoon); Scene(y, true); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1); }
	{ Yard y(Weapon::PrunersMoon); CHECK(Scene(y, false) < 0.5f && y.Offs() == 0); }
	// A friend has the first claim to it.
	{ Yard y(Weapon::PrunersMoon); y.d.allies.push_back({5, {-300.f, 0.f, 0.f}, 30.f}); CHECK(Scene(y, true) < 0.5f && y.d.allies[0].hp > 42.f); }
	// The chanter's thread hangs open while he prays.
	const std::function<float(Yard&)> chant = [](Yard& y) { const int id = y.Put(Foe::Chanter, 170.f, 0.f, true, false, 900.f); y.in.lock = id; y.Run(0.1f); Begins(y, id); y.Run(0.3f); y.Light(1, 0.1f); y.Run(2.2f); return static_cast<float>(y.seen[Ev::HeroHit] + y.seen[Ev::Volley]) + (y.Offs() ? 0.f : 1.f); };
	const auto c = Twice<float>(Weapon::PrunersMoon, chant); CHECKM(c.on == 0.f && c.off >= 1.f, "%.0f and %.0f", Dbl(c.off), Dbl(c.on));
	{ Yard y(Weapon::PrunersMoon); const int id = Guardian(y, 230.f); y.in.lock = id; y.d.hero.hp = 50.f; y.Heavy(0.1f, 0.1f); y.Light(1, 0.3f); CHECK(y.Offs() == 1 && y.Of(id).unarmed <= 0.f && y.d.hero.hp > 56.f); }
}

void Honeycomb()
{
	const auto Scene = [](Yard& y, Foe k, float held) { const int id = y.Put(k, 190.f, 0.f, true, false, 900.f); y.in.lock = id; y.Heavy(held, 0.2f); return id; };
	const std::function<float(Yard&)> through = [&](Yard& y) { const int id = Scene(y, Foe::Bulwark, 0.6f); y.Of(id).pos = y.d.hero.pos + Vec3(150.f, 0.f, 0.f); y.d.hero.yaw = 0.f; const float was = y.Lost(id); y.Light(2, 0.2f); return y.Lost(id) - was; };
	const auto r = Twice<float>(Weapon::Honeycomb, through); CHECKM(r.on > r.off * 1.6f, "%.0f and %.0f past the shield", Dbl(r.off), Dbl(r.on));
	const std::function<float(Yard&)> sticks = [&](Yard& y) { return y.Of(Scene(y, Foe::Watchman, 0.6f)).slow; };
	const Three t = Thrice(Weapon::Honeycomb, sticks); CHECKM(t.off <= 0.f && t.on > 3.f && t.more > 6.5f, "%.1f, %.1f and %.1f s", Dbl(t.off), Dbl(t.on), Dbl(t.more));
	{ Yard y(Weapon::Honeycomb); Scene(y, Foe::Bulwark, 0.6f); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1); }
	{ Yard y(Weapon::Honeycomb); const int id = Scene(y, Foe::Bulwark, 0.1f); CHECK(y.Offs() == 0 && y.Of(id).bare <= 0.f); }      // it has to be drawn back
	{ Yard y(Weapon::Honeycomb); const int id = Guardian(y, 230.f); y.in.lock = id; y.Heavy(0.6f, 0.2f); CHECK(y.Offs() == 1 && y.Of(id).slow <= 0.f && y.Of(id).bare <= 0.f); }
}

void BloodPlum()
{
	const auto Scene = [](Yard& y, bool struck, float more = 0.f) { const int id = y.Put(Foe::Watchman, 200.f, 0.f, true, false, 900.f); y.in.lock = id; if (struck) { y.Strikes(id, 0.40f); } y.Run(0.32f); y.Dodge({0.f, 1.f, 0.f}, 0.4f); y.Of(id).pos = y.d.hero.pos + Vec3(230.f + more, 0.f, 0.f); y.Of(id).pinned = 2.f; const float was = y.Lost(id); y.in.sheathe = true; y.Tick(); y.Run(0.4f); return y.Lost(id) - was; };
	const std::function<float(Yard&)> behind = [&](Yard& y) { return Scene(y, true); };
	const auto r = Twice<float>(Weapon::BloodPlum, behind); CHECKM(r.off <= 0.f && r.on > 25.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::BloodPlum); Scene(y, true); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("plum_sheathe") == 1 && y.Best() == 1 && std::fabs(Wrap180(y.d.hero.yaw)) > 120.f); }
	{ Yard y(Weapon::BloodPlum); CHECK(Scene(y, false) <= 0.f && y.Offs() == 0); }
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::BloodPlum, m, [&](Yard& y) { return Scene(y, true, 180.f); }); } CHECKM(got[0] <= 0.f && got[1] > 25.f, "%.0f %.0f", Dbl(got[0]), Dbl(got[1]));
}

// ---- The Mirror Coast ----

void Quicksilver()
{
	const auto Scene = [](Yard& y, bool feints, Foe k = Foe::Halberdier) { const int id = y.Put(k, 180.f, 0.f, true, false, 900.f); y.in.lock = id; y.in.light = true; y.Tick(); if (feints) { y.Run(0.03f); y.in.guard = y.in.guardHeld = true; y.Tick(); y.Tick(); y.in.guardHeld = false; y.Tick(); } else { y.Run(0.4f); } const float was = y.Of(id).guard; y.Run(0.1f); y.in.light = true; y.Tick(); y.Run(0.45f); return was - y.Of(id).guard; };
	const std::function<float(Yard&)> shaken = [&](Yard& y) { return Scene(y, true); };
	const Three r = Thrice(Weapon::Quicksilver, shaken); CHECKM(r.on > r.off * 1.2f && r.more > r.on + 5.f, "%.0f, %.0f and %.0f of his guard", Dbl(r.off), Dbl(r.on), Dbl(r.more));
	{ Yard y(Weapon::Quicksilver); Scene(y, true); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("quicksilver_turn") == 1 && y.Best() == 1); }
	{ Yard y(Weapon::Quicksilver); Scene(y, false); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0); }
	// The other way round, and past the shield.
	const std::function<float(Yard&)> shield = [&](Yard& y) { Scene(y, true, Foe::Bulwark); return y.Lost(1); };
	const auto s = Twice<float>(Weapon::Quicksilver, shield); CHECKM(s.on > s.off * 1.8f, "%.0f and %.0f", Dbl(s.off), Dbl(s.on));
	{ Yard y(Weapon::Quicksilver); y.in.light = true; y.Tick(); y.in.guard = y.in.guardHeld = true; y.Run(0.1f); CHECK(y.Beats(Beat::Ready) == 0); }      // nobody there to be fooled
}

void BeaconGlass()
{
	// The first man stands in the way, the wall is behind him, and the second one stands beside Ren.
	const auto Scene = [](Yard& y, float held, bool wall) { if (wall) { y.world.boxes.push_back({{620.f, -900.f, 0.f}, {660.f, 900.f, 400.f}}); } const int a = y.Put(Foe::Watchman, 420.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, -100.f, 420.f, true, false, 900.f); y.Of(a).pinned = y.Of(b).pinned = 9.f; y.in.lock = a; y.Heavy(held, 0.2f); return y.Lost(b); };
	const std::function<float(Yard&)> banked = [&](Yard& y) { return Scene(y, 0.6f, true); };
	const auto r = Twice<float>(Weapon::BeaconGlass, banked); CHECKM(r.off <= 0.f && r.on > 12.f, "%.0f and %.0f round the corner", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::BeaconGlass); Scene(y, 0.6f, true); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() >= 1, "%d %d", y.Beats(Beat::Ready), y.Offs()); }
	{ Yard y(Weapon::BeaconGlass); CHECK(Scene(y, 0.6f, false) <= 0.f && y.Best() == 0); }
	{ Yard y(Weapon::BeaconGlass); CHECK(Scene(y, 0.1f, true) <= 0.f && y.Offs() == 0); }
	// What is not real does not outlast it, and frightens nobody.
	{ Yard y(Weapon::BeaconGlass); const int a = y.Put(Foe::Dummy, 900.f), c = y.Put(Foe::Copy, 500.f, 0.f, true); y.in.lock = a; y.Heavy(0.6f, 0.2f); CHECK(y.Down(c) && y.d.hero.fear == 0); }
	{ Yard y(Weapon::BeaconGlass); StandIn w; w.Add("mirror", {600.f, 0.f, 110.f}, {0.f, 1.f, 0.f}); y.d.things = &w; const int id = y.Put(Foe::Watchman, 600.f, 700.f, true, false, 900.f), a = y.Put(Foe::Dummy, 250.f); y.Of(id).pinned = 9.f; y.in.lock = a; y.Heavy(0.6f, 0.2f); CHECKM(Used(w, "mirror") == 1 && y.Lost(id) > 12.f, "%d %.0f", Used(w, "mirror"), Dbl(y.Lost(id))); }
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::BeaconGlass, m, [&](Yard& y) { y.world.boxes.push_back({{420.f, -900.f, 0.f}, {460.f, 900.f, 400.f}}); y.world.boxes.push_back({{-460.f, -900.f, 0.f}, {-420.f, 900.f, 400.f}}); y.in.lock = y.Put(Foe::Dummy, 300.f); y.Heavy(0.6f, 0.f); size_t most = 0; for (int i = 0; i < 20; ++i) { most = std::max(most, y.d.marks.size()); y.Tick(); } return static_cast<float>(most); }); } CHECKM(got[0] == 3.f && got[1] == 4.f, "%.0f %.0f", Dbl(got[0]), Dbl(got[1]));
}

void MirrorGuard()
{
	const auto Scene = [](Yard& y, int flags) { const int id = y.Put(Foe::Chanter, 800.f, 0.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.in.lock = id; y.d.hero.yaw = 0.f; y.Run(0.1f); y.Shoots({780.f, 0.f, 0.f}, id, flags, 1100.f, 14.f); ParryShot(y); const float left = y.d.hero.infuse; y.Run(1.2f); return std::make_pair(y.Lost(id), left); };
	const std::function<float(Yard&)> thrown = [&](Yard& y) { return Scene(y, SF_Spirit).first; };
	const auto r = Twice<float>(Weapon::MirrorGuard, thrown); CHECKM(r.on > r.off + 12.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	const std::function<float(Yard&)> holds = [&](Yard& y) { return Scene(y, SF_Fire).second; };
	const Three t = Thrice(Weapon::MirrorGuard, holds); CHECKM(t.off <= 0.f && t.on > 6.f && t.more > 12.f, "%.1f, %.1f and %.1f s", Dbl(t.off), Dbl(t.on), Dbl(t.more));
	const std::pair<int, Element> kinds[] = {{SF_Fire, Element::Fire}, {SF_Frost, Element::Frost}, {SF_Spirit, Element::Light}};
	for (const auto& k : kinds) { Yard y(Weapon::MirrorGuard); Scene(y, k.first); CHECKM(y.d.hero.infused == k.second && y.Offs() == 1 && y.Beats(Beat::Ready) >= 1 && y.Best() == 1, "flag %d", k.first); }
	{ Yard y(Weapon::MirrorGuard); Scene(y, SF_None); CHECK(y.Offs() == 0 && y.d.hero.infuse <= 0.f); }                    // a stone is no spell
	{ Yard y(Weapon::MirrorGuard); const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.Parry(id); CHECK(y.Offs() == 0); }
	// The next blow carries it.
	{ Yard y(Weapon::MirrorGuard); Scene(y, SF_Fire); const int id = y.Put(Foe::Watchman, y.d.hero.pos.x + 160.f, y.d.hero.pos.y, true, false, 900.f); y.in.lock = id; y.Light(1, 0.3f); CHECK(y.Of(id).burn > 0.f); }
}

void LighthouseKey()
{
	const auto Scene = [](Yard& y, float held, bool wall) { if (wall) { y.world.boxes.push_back({{700.f, -900.f, 0.f}, {740.f, 900.f, 500.f}}); } y.d.hero.yaw = 0.f; const int id = y.Put(Foe::Slinger, 1800.f, 60.f, true, false, 900.f); y.Heavy(held, 0.1f); return id; };
	const std::function<float(Yard&)> blind = [&](Yard& y) { return y.Of(Scene(y, 0.6f, false)).dazed; };
	const Three r = Thrice(Weapon::LighthouseKey, blind); CHECKM(r.off <= 0.f && r.on > 1.8f && r.more > 4.f, "%.1f, %.1f and %.1f s", Dbl(r.off), Dbl(r.on), Dbl(r.more));
	// He does not shoot meanwhile.
	const std::function<float(Yard&)> shots = [&](Yard& y) { const int id = Scene(y, 0.6f, false); y.Of(id).pos = {900.f, 0.f, 0.f}; y.Of(id).cool = 0.1f; y.Run(1.5f); return static_cast<float>(y.seen[Ev::HeroHit] + y.seen[Ev::Telegraph]); };
	const auto s = Twice<float>(Weapon::LighthouseKey, shots); CHECKM(s.off > 0.f && s.on == 0.f, "%.0f and %.0f", Dbl(s.off), Dbl(s.on));
	{ Yard y(Weapon::LighthouseKey); const int id = Scene(y, 0.6f, false); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && y.Of(id).reveal > 8.f && y.d.marks.size() == 1); }
	{ Yard y(Weapon::LighthouseKey); CHECK(y.Of(Scene(y, 0.1f, false)).dazed <= 0.f && y.Offs() == 0); }
	{ Yard y(Weapon::LighthouseKey); CHECK(y.Of(Scene(y, 0.6f, true)).dazed <= 0.f && y.Offs() == 0); }      // light does not go through a wall
	{ Yard y(Weapon::LighthouseKey); StandIn w; w.Add("beacon", {2400.f, 100.f, 300.f}); y.d.things = &w; const int id = Scene(y, 0.6f, false); CHECK(Used(w, "beacon") == 1 && y.Offs() == 1 && y.Of(id).dazed <= 0.f); }
	{ Yard y(Weapon::LighthouseKey); const int id = Guardian(y, 700.f); y.in.lock = id; const float g = y.Of(id).guard; y.Heavy(0.6f, 0.1f); CHECK(y.Offs() == 1 && y.Of(id).dazed <= 0.f && y.Of(id).guard < g - 5.f); }
}

void FoamRunner()
{
	const auto Scene = [](Yard& y, const Vec3& way) { const int id = y.Put(Foe::Watchman, 380.f, 0.f, true, false, 900.f); y.Of(id).pinned = 3.f; y.in.lock = id; y.Dodge(way, 0.35f); y.Light(1, 0.4f); return id; };
	const std::function<float(Yard&)> past = [&](Yard& y) { y.d.hero.wading = true; const int id = Scene(y, {0.f, 1.f, 0.f}); return y.d.hero.pos.x - y.Of(id).pos.x; };
	const auto r = Twice<float>(Weapon::FoamRunner, past); CHECKM(r.off < 0.f && r.on > 40.f, "%.0f and %.0f cm behind him", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::FoamRunner); y.d.country = Region::MirrorCoast; const int id = Scene(y, {0.f, 1.f, 0.f}); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("foam_low") >= 1 && y.Best() == 1 && y.Lost(id) > 20.f, "%d %d %.0f", y.Beats(Beat::Ready), y.Offs(), Dbl(y.Lost(id))); }
	{ Yard y(Weapon::FoamRunner); Scene(y, {0.f, 1.f, 0.f}); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0); }                               // dry
	{ Yard y(Weapon::FoamRunner); y.d.hero.wading = true; Scene(y, {-1.f, 0.f, 0.f}); CHECK(y.Beats(Beat::Ready) == 0); }                       // the wave does not run backwards
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::FoamRunner, m, [&](Yard& y) { y.d.hero.wading = true; Scene(y, {0.f, 1.f, 0.f}); return y.d.hero.mv && std::string(y.d.hero.mv->id) == "foam_low" ? y.d.hero.mv->strikes[0].reach : 0.f; }); (void)got[m]; }
	float wide[2] = {}; for (const int m : {0, 1}) { wide[m] = Chosen<float>(Weapon::FoamRunner, m, [](Yard& y) { y.d.hero.wading = true; const int id = y.Put(Foe::Watchman, 380.f, 0.f, true, false, 900.f); y.in.lock = id; y.Dodge({0.f, 1.f, 0.f}, 0.35f); y.in.light = true; y.Tick(); return y.d.hero.mv ? y.d.hero.mv->strikes[0].reach : 0.f; }); } CHECKM(wide[0] > 200.f && wide[1] > wide[0] * 1.2f, "%.0f %.0f", Dbl(wide[0]), Dbl(wide[1]));
	{ Yard y(Weapon::FoamRunner); y.d.hero.wading = true; const int id = Elite(y, 380.f); y.in.lock = id; y.Dodge({0.f, 1.f, 0.f}, 0.35f); y.Light(1, 0.4f); CHECK(y.Offs() == 1 && y.Of(id).act != Act::Reel); }
}

void SilverThread()
{
	// He threads the first man, and then closes the pincer on the second, somewhere else.
	const auto Scene = [](Yard& y, bool threads, float off = 0.f) { const int a = y.Put(Foe::Watchman, 220.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, 200.f, -600.f, true, false, 900.f); y.Of(b).pinned = 9.f; y.in.lock = a; if (threads) { y.Heavy(0.1f, 0.2f); } y.Of(a).pos = y.Mem().at + Vec3(off, 0.f, 0.f); if (!threads) { y.Of(a).pos = {400.f, 0.f, 0.f}; } y.Of(a).pinned = 5.f; const float was = y.Lost(a); y.Pincer(b); return y.Lost(a) - was; };
	const std::function<float(Yard&)> there = [&](Yard& y) { return Scene(y, true); };
	const auto r = Twice<float>(Weapon::SilverThread, there); CHECKM(r.off <= 0.f && r.on > 25.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::SilverThread); Scene(y, true); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && y.d.marks.empty() && y.Lost(2) > 15.f); }
	{ Yard y(Weapon::SilverThread); CHECK(Scene(y, false) <= 0.f && y.Offs() == 0 && y.Lost(2) > 40.f); }        // without a thread both cuts are his
	{ Yard y(Weapon::SilverThread); CHECK(Scene(y, true, 900.f) <= 0.f && y.Offs() == 0 && y.Mem().armed > 0.f && y.Lost(2) > 40.f); }      // nobody at the end of it: the echo stays with its man
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::SilverThread, m, [&](Yard& y) { return Scene(y, true, 330.f); }); } CHECKM(got[0] <= 0.f && got[1] > 25.f, "%.0f %.0f", Dbl(got[0]), Dbl(got[1]));
}

// ---- The Stillwater ----

void NightWatch()
{
	const auto Scene = [](Yard& y, Foe k, float at, bool plants) { if (plants) { y.Heavy(0.1f, 0.3f); } const int id = y.Put(k, -at, 0.f, true, false, 900.f); y.d.hero.yaw = 0.f; y.Run(0.15f); return id; };
	const std::function<float(Yard&)> named = [&](Yard& y) { return y.Of(Scene(y, Foe::Veiled, 250.f, true)).reveal; };
	const auto r = Twice<float>(Weapon::NightWatch, named); CHECKM(r.off <= 0.f && r.on > 8.f, "%.0f and %.0f s", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::NightWatch); const int a = Scene(y, Foe::Husk, 250.f, true); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && y.Of(a).slow > 0.f && y.Mem().armed > 10.f, "%d %d", y.Beats(Beat::Ready), y.Offs()); const int b = y.Put(Foe::Husk, 0.f, 240.f, true); y.Run(0.2f); CHECK(y.Offs() == 2 && y.Of(b).mark > 0.f && y.d.marks.size() == 1); }      // it goes on watching
	{ Yard y(Weapon::NightWatch); Scene(y, Foe::Husk, 250.f, false); CHECK(y.Offs() == 0); }
	{ Yard y(Weapon::NightWatch); const int id = Scene(y, Foe::Watchman, 250.f, true); CHECK(y.Offs() == 0 && y.Of(id).mark > 0.f && y.Of(id).slow <= 0.f); }      // a man of flesh is only named
	{ Yard y(Weapon::NightWatch); y.Heavy(0.1f, 0.3f); y.in.move = {0.f, 1.f, 0.f}; y.Run(2.f); y.in.move = {}; y.Heavy(0.1f, 0.3f); CHECK(y.d.marks.size() == 1); }      // there is one light
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::NightWatch, m, [&](Yard& y) { return y.Of(Scene(y, Foe::Veiled, 480.f, true)).reveal; }); } CHECK(got[0] <= 0.f && got[1] > 8.f);
}

void BrokenYoke()
{
	const auto Scene = [](Yard& y, Foe k, float hp = 900.f) { const int id = y.Put(k, 180.f, 0.f, true, false, hp); y.in.lock = id; y.Heavy(0.2f, 0.1f); return id; };
	const std::function<float(Yard&)> loose = [&](Yard& y) { return y.Of(Scene(y, Foe::Watchman)).unarmed; };
	const Three r = Thrice(Weapon::BrokenYoke, loose); CHECKM(r.off <= 0.f && r.on > 1.f && r.more > r.on + 0.8f, "%.1f, %.1f and %.1f s", Dbl(r.off), Dbl(r.on), Dbl(r.more));
	const std::function<float(Yard&)> shield = [&](Yard& y) { return y.Of(Scene(y, Foe::Bulwark)).bare; };
	const auto s = Twice<float>(Weapon::BrokenYoke, shield); CHECKM(s.off <= 0.f && s.on > 0.8f, "%.1f and %.1f s", Dbl(s.off), Dbl(s.on));
	const std::function<float(Yard&)> spared = [&](Yard& y) { const int id = Scene(y, Foe::Watchman, 20.f); return y.Down(id) && y.Of(id).asleep ? 1.f : 0.f; };
	const auto a = Twice<float>(Weapon::BrokenYoke, spared); CHECKM(a.off == 0.f && a.on == 1.f, "%.0f and %.0f", Dbl(a.off), Dbl(a.on));
	{ Yard y(Weapon::BrokenYoke); Scene(y, Foe::Watchman); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1); }
	{ Yard y(Weapon::BrokenYoke); const int id = y.Put(Foe::Watchman, 180.f, 0.f, true, false, 20.f); y.in.lock = id; y.Light(1, 0.3f); CHECK(y.Offs() == 0 && y.Down(id) && !y.Of(id).asleep); }
	// The chain of a prisoner falls, and the prisoner keeps all he has.
	{ Yard y(Weapon::BrokenYoke); StandIn w; w.Add("chains", {150.f, 0.f, 80.f}); y.d.things = &w; y.d.allies.push_back({5, {160.f, 20.f, 0.f}, 60.f}); y.Heavy(0.2f, 0.4f); CHECK(Used(w, "chains") == 1 && y.Offs() == 1 && y.Beats(Beat::Ready) == 1 && y.d.allies[0].hp == 60.f); }
	{ Yard y(Weapon::BrokenYoke); const int id = Guardian(y, 230.f); y.in.lock = id; const float g = y.Of(id).guard; y.Heavy(0.2f, 0.1f); CHECK(y.Of(id).unarmed <= 0.f && y.Of(id).guard < g); }
}

void Bookbinder()
{
	const std::function<float(Yard&)> spells = [](Yard& y) { const int id = y.Put(Foe::Chanter, 520.f, 0.f, true, false, 900.f); y.in.lock = id; y.Of(id).pinned = 9.f; y.Run(0.1f); Begins(y, id); y.Run(0.3f); y.Light(1, 0.1f); y.Run(3.f); return static_cast<float>(y.seen[Ev::HeroHit]); };
	const auto r = Twice<float>(Weapon::Bookbinder, spells); CHECKM(r.off > 0.f && r.on == 0.f, "%.0f and %.0f", Dbl(r.off), Dbl(r.on));
	const std::function<float(Yard&)> shut = [](Yard& y) { const int id = y.Put(Foe::Chanter, 520.f, 0.f, true, false, 900.f); y.in.lock = id; y.Of(id).pinned = 9.f; Begins(y, id); y.Run(0.2f); y.Light(1, 0.1f); return y.Of(id).unarmed; };
	const Three t = Thrice(Weapon::Bookbinder, shut); CHECKM(t.off <= 0.f && t.on > 3.5f && t.more > 7.f, "%.1f, %.1f and %.1f s", Dbl(t.off), Dbl(t.on), Dbl(t.more));
	{ Yard y(Weapon::Bookbinder); shut(y); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("binder_loop") >= 1 && y.Best() == 1); }
	{ Yard y(Weapon::Bookbinder); const int id = y.Put(Foe::Chanter, 200.f, 0.f, true, false, 900.f); y.in.lock = id; y.Light(2, 0.2f); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0); }      // the book was shut anyway
	{ Yard y(Weapon::Bookbinder); const int id = y.Put(Foe::Musketeer, 480.f, 0.f, true, false, 900.f); y.in.lock = id; Begins(y, id); y.Run(0.2f); y.Light(1, 0.1f); CHECK(y.Offs() == 1 && y.Of(id).unarmed > 3.f); }      // a gun lock is a book with one page
	{ Yard y(Weapon::Bookbinder); y.world.boxes.push_back({{250.f, -500.f, 0.f}, {280.f, 500.f, 400.f}}); const int id = y.Put(Foe::Chanter, 520.f, 0.f, true, false, 900.f); y.in.lock = id; Begins(y, id); y.Run(0.2f); y.Light(1, 0.2f); CHECK(y.Offs() == 0 && y.Lost(id) <= 0.f); }
}

void PaleMargin()
{
	const auto Scene = [](Yard& y, const Vec3& way, bool again = true) { const int id = y.Put(Foe::Halberdier, 210.f, 0.f, true, false, 900.f); y.in.lock = id; y.Strikes(id, 0.40f); y.Run(0.32f); y.Dodge(way, 0.75f); y.Of(id).pos = y.d.hero.pos + Vec3(200.f, 0.f, 0.f); y.Of(id).act = Act::Free; if (again) { y.Strikes(id, 0.75f); } y.Run(0.12f); const float was = y.Of(id).guard; y.Light(1, 0.3f); return was - y.Of(id).guard; };
	const std::function<float(Yard&)> read = [&](Yard& y) { return Scene(y, {0.f, 1.f, 0.f}); };
	const auto r = Twice<float>(Weapon::PaleMargin, read); CHECKM(r.on > r.off + 15.f, "%.0f and %.0f of his guard", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::PaleMargin); Scene(y, {0.f, 1.f, 0.f}); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && y.seen[Ev::HeroHit] == 0, "%d %d %d", y.Beats(Beat::Ready), y.Offs(), y.seen[Ev::HeroHit]); }
	{ Yard y(Weapon::PaleMargin); Scene(y, {-1.f, 0.f, 0.f}); CHECK(y.Beats(Beat::Ready) == 0 && y.Offs() == 0); }            // to the side, not away
	{ Yard y(Weapon::PaleMargin); Scene(y, {0.f, 1.f, 0.f}, false); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 0); }      // he has not begun to write
	const std::function<float(Yard&)> late = [](Yard& y) { const int id = y.Put(Foe::Halberdier, 210.f, 0.f, true, false, 900.f); y.in.lock = id; y.Strikes(id, 0.40f); y.Run(0.32f); y.Dodge({0.f, 1.f, 0.f}, 0.75f); y.Of(id).act = Act::Free; y.Of(id).pos = y.d.hero.pos + Vec3(200.f, 0.f, 0.f); y.Strikes(id, 0.75f); float t = 0.f; while (y.seen[Ev::HeroHit] == 0 && t < 3.f) { y.Tick(); t += 1.f / 60.f; } return t; };
	const auto l = Twice<float>(Weapon::PaleMargin, late); CHECKM(l.on > l.off * 1.2f, "%.2f and %.2f s", Dbl(l.off), Dbl(l.on));
	float got[2] = {}; for (const int m : {0, 1}) { got[m] = Chosen<float>(Weapon::PaleMargin, m, [](Yard& y) { const int id = y.Put(Foe::Halberdier, 210.f, 0.f, true, false, 900.f); y.Strikes(id, 0.40f); y.Run(0.32f); y.Dodge({0.f, 1.f, 0.f}, 0.2f); return y.Mem().armedFor; }); } CHECKM(got[0] > 7.f && got[1] > 15.f, "%.0f %.0f", Dbl(got[0]), Dbl(got[1]));
}

void DebtCollector()
{
	const auto Scene = [](Yard& y, int blocks, bool other = false) { const int id = y.Put(Foe::Bulwark, 190.f, 0.f, true, false, 900.f); y.in.lock = id; for (int i = 0; i < blocks; ++i) { y.Block(id); y.Run(0.2f); } int at = id; if (other) { at = y.Put(Foe::Bulwark, y.d.hero.pos.x, y.d.hero.pos.y + 190.f, true, false, 900.f); y.in.lock = at; y.d.hero.yaw = 90.f; y.Of(id).pos.x += 500.f; } else { y.Of(id).pos = y.d.hero.pos + Vec3(190.f, 0.f, 0.f); } const float was = y.Of(at).guard; y.Heavy(0.1f, 0.05f); return was - y.Of(at).guard; };
	const std::function<float(Yard&)> paid = [&](Yard& y) { return Scene(y, 2); };
	const Three r = Thrice(Weapon::DebtCollector, paid); CHECKM(r.on > r.off + 25.f && r.more > r.on + 8.f, "%.0f, %.0f and %.0f of his guard", Dbl(r.off), Dbl(r.on), Dbl(r.more));
	{ Yard y(Weapon::DebtCollector); Scene(y, 2); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1); }
	{ Yard y(Weapon::DebtCollector); const float one = Scene(y, 1); CHECKM(one > r.off + 12.f && one < r.on - 8.f, "%.0f", Dbl(one)); }      // the more he has taken, the more he gives back
	{ Yard y(Weapon::DebtCollector); CHECK(std::fabs(Scene(y, 0) - r.off) < 3.f && y.Offs() == 0); }
	{ Yard y(Weapon::DebtCollector); CHECK(std::fabs(Scene(y, 2, true) - r.off) < 6.f && y.Offs() == 0); }                               // nobody pays for somebody else
}

void Boatwright()
{
	const auto Scene = [](Yard& y, float lean, bool second = false) { const int id = y.Put(Foe::Watchman, 200.f, 0.f, true, false, 900.f); if (second) { const int o = y.Put(Foe::Watchman, 180.f, 430.f, true, false, 900.f); y.Of(o).pinned = 2.f; } y.in.lock = id; y.in.heavy = y.in.heavyHeld = true; y.Run(0.15f); y.in.heavyHeld = false; y.in.move = {0.f, lean, 0.f}; y.Run(1.2f); y.in.move = {}; return id; };
	const std::function<float(Yard&)> aside = [&](Yard& y) { return std::fabs(y.Of(Scene(y, 0.f)).pos.y); };
	const Three r = Thrice(Weapon::Boatwright, aside); CHECKM(r.on > r.off + 100.f && r.more > r.on + 60.f, "%.0f, %.0f and %.0f cm to the side", Dbl(r.off), Dbl(r.on), Dbl(r.more));
	{ Yard y(Weapon::Boatwright); const float a = y.Of(Scene(y, 0.4f)).pos.y; Yard z(Weapon::Boatwright); const float b = z.Of(Scene(z, -0.4f)).pos.y; CHECKM(a > 100.f && b < -100.f, "%.0f and %.0f", Dbl(a), Dbl(b)); }
	{ Yard y(Weapon::Boatwright); Scene(y, 0.f); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && std::fabs(Wrap180(y.d.hero.yaw)) < 75.f); }
	const std::function<float(Yard&)> both = [&](Yard& y) { Scene(y, 0.4f, true); return y.Of(2).act == Act::Reel || y.Lost(2) > 5.f ? 1.f : 0.f; };
	const auto b = Twice<float>(Weapon::Boatwright, both); CHECKM(b.off == 0.f && b.on == 1.f, "%.0f and %.0f", Dbl(b.off), Dbl(b.on));
	{ Yard y(Weapon::Boatwright); const int id = y.Put(Foe::Watchman, 200.f, 0.f, true, false, 900.f); y.in.lock = id; y.Light(2, 0.2f); CHECK(y.Offs() == 0); }
	{ Yard y(Weapon::Boatwright); StandIn w; w.Add("skiff", {220.f, 100.f, 0.f}); y.d.things = &w; y.Heavy(0.2f, 0.4f); CHECK(Used(w, "skiff") == 1 && y.Offs() == 1 && std::fabs(w.used[0].dir.y) > 0.9f); }
	const std::function<float(Yard&)> stays = [](Yard& y) { const int id = Guardian(y, 230.f); y.in.lock = id; y.Heavy(0.2f, 0.1f); CHECK(y.Of(id).act != Act::Reel); return y.Of(id).pos.y; };
	const auto g = Twice<float>(Weapon::Boatwright, stays); CHECKM(std::fabs(g.on - g.off) < 5.f, "%.0f and %.0f", Dbl(g.off), Dbl(g.on));      // nobody sweeps a guardian anywhere
}

void LostFare()
{
	// A coin thrown to be heard, at a place on the ground.
	const auto Throw = [](Yard& y, const Vec3& at, bool chimes = true)
	{
		y.d.quiver->lure = chimes; y.in.aim = true;
		for (int i = 0; i < 4; ++i) { const Vec3 eye = y.d.hero.pos + Vec3(0.f, 0.f, 140.f) + YawRight(y.in.aimYaw) * 14.f + YawDir(y.in.aimYaw) * 52.f, to = at - eye; y.in.aimYaw = DirYaw(to); y.in.aimPitch = std::atan2(to.z, Len2D(to)) / kDeg; }
		const RangedDef& r = GetRanged(Weapon::LostFare); y.in.loose = true; y.Run(r.raise + r.draw + 0.1f); y.in.loose = false; y.Run(0.8f); y.in.aim = false; y.Run(0.3f);
	};
	const auto Patrol = [](Yard& y) { y.in.seen = 0.f; const int a = y.Put(Foe::Watchman, 1500.f, -500.f, false), b = y.Put(Foe::Halberdier, 1600.f, -350.f, false); y.Of(a).beat = {y.Of(a).pos}; y.Of(b).beat = {y.Of(b).pos}; return std::make_pair(a, b); };
	const std::function<float(Yard&)> led = [&](Yard& y) { const auto p = Patrol(y); Throw(y, {1100.f, -400.f, 0.f}); y.Run(0.5f); Throw(y, {1000.f, 1500.f, 0.f}); y.Run(9.f); return (y.Of(p.first).pos.y > 1000.f ? 1.f : 0.f) + (y.Of(p.second).pos.y > 1000.f ? 1.f : 0.f); };
	const auto r = Twice<float>(Weapon::LostFare, led); CHECKM(r.off == 0.f && r.on == 2.f, "%.0f and %.0f led across", Dbl(r.off), Dbl(r.on));
	{ Yard y(Weapon::LostFare); led(y); CHECKM(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 2 && y.Mem().kept == 2, "%d %d %d", y.Beats(Beat::Ready), y.Offs(), y.Best()); }
	// One sound alone is only a sound, and whoever is not looking for anything is not led anywhere.
	{ Yard y(Weapon::LostFare); Patrol(y); Throw(y, {1100.f, -400.f, 0.f}); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 0); }
	{ Yard y(Weapon::LostFare); y.in.seen = 0.f; const int far_ = y.Put(Foe::Watchman, 4200.f, -3000.f, false); Throw(y, {900.f, -400.f, 0.f}); Throw(y, {900.f, 700.f, 0.f}); CHECK(y.Offs() == 0 && y.Of(far_).mind == Mind::Calm); }
	// In a fight it rings behind them, and they do look round.
	const std::function<float(Yard&)> ring = [&](Yard& y) { const int id = y.Put(Foe::Watchman, 900.f, 0.f, true, false, 900.f); y.Of(id).pinned = 9.f; float most = 0.f; y.d.quiver->lure = true; Throw(y, {900.f, 250.f, 0.f}); for (const Event& e : y.log) { most += e.type == Ev::Sign && e.b == static_cast<int>(Beat::Off) ? 1.f : 0.f; } return most; };
	const auto f = Twice<float>(Weapon::LostFare, ring); CHECK(f.off == 0.f && f.on == 1.f);
}
} // namespace

int main()
{
	PlumRain(); SapTap(); BriarRose(); MemoryLeaf(); PrunersMoon(); Honeycomb(); BloodPlum();
	Quicksilver(); BeaconGlass(); MirrorGuard(); LighthouseKey(); FoamRunner(); SilverThread();
	NightWatch(); BrokenYoke(); Bookbinder(); PaleMargin(); DebtCollector(); Boatwright(); LostFare();
	return Done("arms_second2");
}
