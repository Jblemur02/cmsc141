// What each melee weapon of the first shore does that no other does: the same scene with its art and without it, one where it must not
// happen, what it does to those who are too big for it, and the world it asks. One part for each two regions.
#include "arms.h"
#include <algorithm>
using namespace ab;

namespace
{
/** The modifier of a weapon he has mastered: 1 or 2. */
void Mastered(Yard& y, int which) { const int i = static_cast<int>(y.arm); y.d.hero.masteryDone[i] = true; y.d.hero.modifier[i] = which; }
bool Down(const Fighter& f) { return f.act == Act::Reel; }
bool Unarmed(const Fighter& f) { return f.unarmed > 0.f; }
/** The nearest place he comes to rest, seen from where he began: how far round somebody he has gone, in degrees. */
float Round(const Vec3& post, const Vec3& from, const Vec3& to) { return std::fabs(Wrap180(DirYaw(to - post) - DirYaw(from - post))); }
/** A charge at him: he comes running with his weapon in front, and strikes after `t0`. */
void Charges(Yard& y, int id, float t0 = 0.9f, float lunge = 900.f) { y.Strikes(id, t0, SF_Heavy, 24.f, 24.f, lunge); y.moves.back()->clip = Clip::Charge; Fighter& f = y.Of(id); f.vel = Norm(Flat(y.d.hero.pos - f.pos)) * lunge; }
/** The guardian of the Bell Court, alone and never attacking by himself. */
int Guardian(Yard& y, float north) { const int id = y.d.StartBoss(Boss::Bellkeeper, {north, 0.f, 0.f}, 180.f, {0.f, 0.f, 0.f}, 4000.f, false); y.whole[id] = y.Of(id).hp; y.Of(id).cool = 999.f; return id; }
void Say(const char* name, const char* what, float off, float on) { std::printf("  %-20s %-52s %8.1f  %8.1f\n", name, what, static_cast<double>(off), static_cast<double>(on)); }

/** Everything that his first modifier could change, in one number: who is where and in which state, what lies on the ground, what the weapon remembers. */
double Trace(const Yard& y)
{
	double s = 0.0, k = 1.0;
	const auto Add = [&](float v) { s += k * static_cast<double>(v); k = k * 1.37 > 50.0 ? 1.0 : k * 1.37; };
	const auto At = [&](const Vec3& v) { Add(v.x); Add(v.y); Add(v.z); };
	const Hero& h = y.d.hero;
	At(h.pos); Add(h.hp); Add(h.guard);
	for (const Fighter& f : y.d.foes) { At(f.pos); for (const float v : {f.hp, f.guard, f.reveal, f.unarmed, f.dazed, f.pinned, f.bare, f.slow, f.chill, f.burn, f.act == Act::Reel ? f.hold : 0.f}) { Add(v); } }
	for (const GroundMark& m : y.d.marks) { At(m.a); At(m.b); Add(m.wide); Add(m.life); Add(m.span); }
	const SignMemory& m = y.d.memory[static_cast<int>(y.arm)];
	for (const float v : {m.armed, m.value, m.clock[0], m.clock[1], m.clock[2]}) { Add(v); }
	for (const Event& e : y.log) { Add(e.v); }
	return s;
}
/** For each weapon: his first modifier has made a difference in one of the scenes. */
bool gTold[kWeapons] = {};
void Tell(Weapon w, const std::function<void(Yard&)>& scene)
{
	double s[2] = {};
	for (const int m : {0, 1}) { Yard y(w); if (m) { Mastered(y, 1); } scene(y); s[m] = Trace(y); }
	gTold[static_cast<int>(w)] = gTold[static_cast<int>(w)] || std::fabs(s[0] - s[1]) > 0.05;
}
/** The same scene without the art and with it, and then once more with the first modifier. */
template <class R> Pair<R> Both(Weapon w, const std::function<R(Yard&)>& scene)
{
	const Pair<R> r = Twice<R>(w, scene);
	Tell(w, [&](Yard& y) { scene(y); });
	return r;
}
/** His modifiers do what they say. The second ones are all of the kinds that belong to every weapon, and test_signs measures those. */
void Modifiers(Weapon from, Weapon to)
{
	for (const Weapon w : OnShelf(Shelf::First))
	{
		if (w < from || w > to || w == Weapon::Pendulum || w == Weapon::SealCutter) { continue; }
		CHECKM(gTold[static_cast<int>(w)], "%s fights the same with its first modifier", GetArm(w).name);
		const Modifier& b = GetWeapon(w).mods[1];
		CHECKM(b.effect == ModEffect::SignGuard || b.effect == ModEffect::SignCharge || b.effect == ModEffect::SignHaste || b.effect == ModEffect::SignForce, "%s: %s", GetArm(w).name, b.text);
	}
}

// ---- Crownreach
void Crownreach()
{
	{
		// A runner on his way to the bell. The low swing lays him down; the same swing without it only hurts.
		const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Watchman, 150.f, 0.f, true, false, 400.f); y.Of(id).errand = true; y.in.crouched = true; y.Run(0.1f); y.Light(1, 0.3f); y.in.crouched = false; return Down(y.Of(id)) ? 1.f + y.Of(id).hold : 0.f; };
		const auto r = Both<float>(Weapon::DockhandsFriend, Scene);
		CHECKM(r.on > 0.f && r.off <= 0.f, "%.2f against %.2f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Dockhand's Friend", "a runner is down, and for how long", r.off, r.on);
		{ Yard y(Weapon::DockhandsFriend); Scene(y); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Swung("dockhand_low") == 1 && y.Best() == 1); }
		{ Yard y(Weapon::DockhandsFriend); const int id = y.Put(Foe::Watchman, 150.f, 0.f, true, false, 400.f); y.Of(id).errand = true; y.Light(1, 0.3f); CHECK(y.Offs() == 0 && !Down(y.Of(id))); }        // standing it is a cudgel
		{ Yard y(Weapon::DockhandsFriend); const int id = y.Put(Foe::Watchman, 150.f, 0.f, true, false, 400.f); y.in.crouched = true; y.Light(1, 0.3f); CHECK(y.Offs() == 1 && y.Best() == 0); }                // no runner: down, but it does not count
		{ Yard y(Weapon::DockhandsFriend); const int id = Guardian(y, 220.f); y.in.crouched = true; const float p = y.Of(id).guard; y.Light(1, 0.3f); CHECK(!Down(y.Of(id)) && y.Of(id).guard < p); }
	}
	{
		// A man behind a tower shield. After a block the thrust goes past it, before that the point meets wood.
		const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Bulwark, 210.f); y.Block(id, SF_None, 0.02f); y.in.lock = id; y.whole[id] = y.Of(id).hp; y.Light(1, 0.f); return y.Lost(id); };
		const auto r = Both<float>(Weapon::CustomsBlade, Scene);
		CHECKM(r.on > r.off * 2.f && r.on > 15.f, "%.1f against %.1f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Customs Blade", "the cut after a block, on a tower shield", r.off, r.on);
		{ Yard y(Weapon::CustomsBlade); Scene(y); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("customs_thrust") == 1 && y.Best() == 1); }
		{ Yard y(Weapon::CustomsBlade); const int id = y.Put(Foe::Bulwark, 210.f); y.in.lock = id; y.Light(1, 0.3f); CHECK(y.Offs() == 0 && y.Swung("customs_thrust") == 0); }
		{ Yard y(Weapon::CustomsBlade); const int id = y.Put(Foe::Bulwark, 210.f); y.Block(id, SF_None, 1.9f); y.Light(1, 0.2f); CHECK(y.Offs() == 0 && y.Beats(Beat::Faded) == 1); Yard z(Weapon::CustomsBlade); Mastered(z, 1); const int k = z.Put(Foe::Bulwark, 210.f); z.Block(k, SF_None, 1.9f); z.Light(1, 0.2f); CHECK(z.Offs() == 1); }
	}
	{
		// A charge that would ride him down ends at the planted blade.
		const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Halberdier, 900.f, 0.f, true, false, 500.f); y.in.lock = id; y.Heavy(0.05f); y.Run(0.1f); y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.2f); Charges(y, id); y.Run(0.8f); const float left = y.d.hero.hp; y.Run(0.5f); y.in.guardHeld = false; y.Run(0.2f); return y.Lost(id) + 0.f * left; };
		const auto r = Both<float>(Weapon::LionsAnswer, Scene);
		CHECKM(r.on > 20.f && r.off <= 0.f, "%.1f against %.1f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Lion's Answer", "what a charge into the planted blade costs", r.off, r.on);
		{ Yard y(Weapon::LionsAnswer); Scene(y); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Swung("lion_plant") == 1 && y.Best() == 1); }
		{ Yard y(Weapon::LionsAnswer); const int id = y.Put(Foe::Halberdier, 900.f, 0.f, true, false, 500.f); y.in.lock = id; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.2f); Charges(y, id); y.Run(1.2f); y.in.guardHeld = false; CHECK(y.Offs() == 0 && y.Swung("lion_plant") == 0); }       // without the heavy it is a guard
		{ Yard y(Weapon::LionsAnswer); y.Heavy(0.05f); y.Run(0.1f); y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(3.f); y.in.guardHeld = false; y.Run(0.4f); CHECKM(y.d.hero.act == Act::Free, "still planted: %d", static_cast<int>(y.d.hero.act)); }
	}
	{
		// Braced and still, the first who comes runs onto the point. One who walks up does not.
		const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Hound, 900.f, 0.f, true, false, 300.f); y.in.lock = id; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.6f); Charges(y, id); y.Run(1.0f); y.in.guardHeld = false; y.Tick(); return Down(y.Of(id)) ? y.Lost(id) : 0.f; };
		const auto r = Both<float>(Weapon::WatchmansRest, Scene);
		CHECKM(r.on > 15.f && r.off <= 0.f, "%.1f against %.1f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Watchman's Rest", "a leap that ends on the braced point", r.off, r.on);
		{ Yard y(Weapon::WatchmansRest); Scene(y); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1); }
		{ Yard y(Weapon::WatchmansRest); const int a = y.Put(Foe::Hound, 900.f, 0.f, true, false, 300.f), b = y.Put(Foe::Hound, 1100.f, 60.f, true, false, 300.f); y.in.lock = a; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.6f); Charges(y, a); Charges(y, b); y.Run(1.2f); y.in.guardHeld = false; CHECK(y.Offs() == 1 && y.Lost(a) > 0.f && y.Lost(b) <= 0.f); }        // the first, and only the first
		{ Yard y(Weapon::WatchmansRest); const int id = y.Put(Foe::Hound, 900.f, 0.f, true, false, 300.f); y.in.lock = id; y.in.guard = y.in.guardHeld = true; y.in.move = {-0.6f, 0.f, 0.f}; y.Tick(); y.Run(0.6f); Charges(y, id); y.Run(1.f); y.in.guardHeld = false; y.in.move = {}; CHECK(y.Offs() == 0); }       // nobody braces while he walks
		{ Yard y(Weapon::WatchmansRest); const int id = Guardian(y, 900.f); y.in.lock = id; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.6f); Charges(y, id); y.Run(1.f); y.in.guardHeld = false; CHECK(y.Offs() == 1 && !Down(y.Of(id)) && y.Of(id).pinned <= 0.f); }
	}
	{
		// Left, right, left, right, and the fifth has ten nails in it.
		const auto Blows = [](Yard& y, bool turns) { const int id = y.Put(Foe::Halberdier, 130.f, 0.f, true, false, 900.f); y.in.lock = id; float most = 0.f; for (int i = 0; i < 5; ++i) { const float had = y.Of(id).hp; if (turns && i % 2) { y.Heavy(0.f, 0.f); } else { y.Light(1); } y.Run(0.1f); most = std::max(most, had - y.Of(id).hp); } return Vec2{most, y.Of(id).act == Act::Stagger || Down(y.Of(id)) ? y.Of(id).hold : 0.f}; };
		const auto r = Both<float>(Weapon::TenNails, [&](Yard& y) -> float { return Blows(y, true).y; });
		CHECKM(r.on > 1.f && r.off < 0.7f, "%.2f s against %.2f s", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Ten Nails", "seconds he staggers after five alternate blows", r.off, r.on);
		{ Yard y(Weapon::TenNails); Blows(y, true); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("nail_right") == 2 && y.Swung("nail_fifth") == 1 && y.Best() == 1, "%d %d %d %d", y.Beats(Beat::Ready), y.Offs(), y.Swung("nail_right"), y.Swung("nail_fifth")); }
		{ Yard y(Weapon::TenNails); Blows(y, false); CHECK(y.Offs() == 0 && y.Swung("nail_fifth") == 0); }              // one hand only
		{ Yard y(Weapon::TenNails); y.Heavy(0.5f, 0.3f); CHECK(y.Swung("nail_right") == 0); }                             // the charged heavy is still there
	}
}

// ---- Cedar Vale
void CedarVale()
{
	{
		// Two knocks on the same shield, and it stands open.
		const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Bulwark, 150.f); y.in.lock = id; y.Light(2, 0.f); y.Run(0.15f); const float open = y.Of(id).bare; y.whole[id] = y.Of(id).hp; y.Light(1, 0.1f); return Vec2{open, y.Lost(id)}; };
		const auto r = Both<Vec2>(Weapon::Woodpecker, Scene);
		CHECKM(r.on.x > 0.8f && r.off.x <= 0.f && r.on.y > r.off.y * 1.8f, "%.1f s and %.1f against %.1f", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.y)); Say("Woodpecker", "the third cut on a shield", r.off.y, r.on.y);
		{ Yard y(Weapon::Woodpecker); Scene(y); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1); }
		{ Yard y(Weapon::Woodpecker); const int a = y.Put(Foe::Bulwark, 150.f); y.in.lock = a; y.Light(1, 2.6f); y.Light(1, 0.2f); CHECK(y.Offs() == 0); }                 // too late: the place is forgotten
		{ Yard y(Weapon::Woodpecker); const int a = y.Put(Foe::Watchman, 150.f, 0.f, true, false, 900.f); y.in.lock = a; y.Light(3, 0.f); y.Run(0.3f); CHECK(y.Offs() == 0 && y.Beats(Beat::Ready) == 0); }      // he has no shield
	}
	{
		// The sweep goes under him, and he comes down behind the one who made it.
		const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Halberdier, 230.f, 0.f, true, false, 900.f); y.in.lock = id; const Vec3 post = y.Of(id).pos; y.Strikes(id, 0.5f, SF_Low, 30.f, 60.f); y.Run(0.25f); y.Dodge({1.f, 0.f, 0.f}, 0.55f); const float behind = Round(post, {}, y.d.hero.pos); CHECK(y.d.hero.hp >= 100.f || y.Offs() == 0); return behind; };
		const auto r = Both<float>(Weapon::Saprunner, Scene);
		CHECKM(r.on > 150.f && r.off < 60.f, "%.0f degrees against %.0f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Saprunner", "degrees round the man who sweeps", r.off, r.on);
		{ Yard y(Weapon::Saprunner); Scene(y); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1); const int id = y.d.foes[0].id; y.in.lock = id; y.Light(1, 0.05f); CHECK(Down(y.Of(id))); }
		{ Yard y(Weapon::Saprunner); const int id = y.Put(Foe::Halberdier, 230.f, 0.f, true, false, 900.f); y.in.lock = id; y.Strikes(id, 0.5f); y.moves.back()->strikes[0] = ThrustOf(0.5f, 0.6f, 330.f, 30.f, 20.f, 20.f, SF_None, 0.f); y.Run(0.25f); y.Dodge({1.f, 0.f, 0.f}); CHECK(y.Offs() == 0); }       // nobody vaults over a thrust
		{ Yard y(Weapon::Saprunner); const int id = y.Put(Foe::Halberdier, 230.f, 0.f, true, false, 900.f); y.in.lock = id; y.Strikes(id, 0.5f, SF_Low); y.Run(0.25f); y.Dodge({-1.f, 0.f, 0.f}); CHECK(y.Offs() == 0 && y.d.hero.pos.x < -200.f); }          // away from him it is a dodge
	}
	{
		// Left: he stays where he stands. Right: he leaves the ground.
		const auto Scene = [](Yard& y, float side, int which) { const int id = y.Put(Foe::Watchman, 260.f, 0.f, true, false, 900.f); y.in.lock = id; y.Dodge({0.f, side, 0.f}, 0.4f); y.Of(id).pos = y.d.hero.pos + Norm(Flat(y.Of(id).pos - y.d.hero.pos)) * 140.f; y.Light(1, 0.f); y.Run(0.12f); const Fighter& f = y.Of(id); return which == 0 ? f.pinned : f.act == Act::Lifted ? 1.f : 0.f; };
		const auto low = Both<float>(Weapon::ForkedPath, [&](Yard& y) { return Scene(y, -1.f, 0); }), high = Both<float>(Weapon::ForkedPath, [&](Yard& y) { return Scene(y, 1.f, 1); });
		CHECKM(low.on > 0.8f && low.off <= 0.f, "%.2f against %.2f", static_cast<double>(low.on), static_cast<double>(low.off)); CHECKM(high.on > 0.f && high.off <= 0.f, "%.0f against %.0f", static_cast<double>(high.on), static_cast<double>(high.off));
		Say("Forked Path", "left: seconds he is held where he stands", low.off, low.on); Say("Forked Path", "right: he leaves the ground", high.off, high.on);
		{ Yard y(Weapon::ForkedPath); Scene(y, -1.f, 0); CHECK(y.Swung("forked_low") == 1 && y.Swung("forked_rise") == 0 && y.Beats(Beat::Ready) == 1 && y.Offs() == 1); }
		{ Yard y(Weapon::ForkedPath); Scene(y, 1.f, 0); CHECK(y.Swung("forked_rise") == 1 && y.Swung("forked_low") == 0 && y.Of(y.d.foes[0].id).pinned <= 0.f); }
		{ Yard y(Weapon::ForkedPath); y.in.lock = y.Put(Foe::Watchman, 260.f, 0.f, true, false, 900.f); y.Dodge({-1.f, 0.f, 0.f}, 0.4f); y.Light(1, 0.2f); CHECK(y.Offs() == 0 && y.Beats(Beat::Ready) == 0); }       // straight back primes nothing
	}
	{
		// Two hidden ones come closer. The note finds them.
		const auto Scene = [](Yard& y) { const int a = y.Put(Foe::Veiled, 1200.f, 300.f), b = y.Put(Foe::Veiled, -900.f, -200.f); y.Of(a).hidden = y.Of(b).hidden = true; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.9f); y.in.guardHeld = false; y.Tick(); return std::min(y.Of(a).reveal, y.Of(b).reveal); };
		const auto r = Both<float>(Weapon::PilgrimsReed, Scene);
		CHECKM(r.on > 6.f && r.off <= 0.f, "%.1f s against %.1f s", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Pilgrim's Reed", "seconds two hidden ones stay in sight", r.off, r.on);
		{ Yard y(Weapon::PilgrimsReed); Scene(y); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 2); }
		{ Yard y(Weapon::PilgrimsReed); const int a = y.Put(Foe::Veiled, 1200.f, 300.f); y.Of(a).hidden = true; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.3f); y.in.guardHeld = false; y.Run(1.f); CHECK(y.Of(a).reveal <= 0.f && y.Offs() == 0); }       // it needs breath
		const auto Chant = [](Yard& y) { y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.7f); y.Shoots({900.f, 0.f, 0.f}, -1, SF_Chant | SF_Unblockable); y.d.shots.back().spirit = true; y.Run(1.f); y.in.guardHeld = false; return 100.f - y.d.hero.hp; };
		const auto k = Both<float>(Weapon::PilgrimsReed, Chant); CHECKM(k.on <= 0.f && k.off > 5.f, "%.1f against %.1f", static_cast<double>(k.on), static_cast<double>(k.off)); Say("Pilgrim's Reed", "health a chant costs while the note sounds", k.off, k.on);
	}
	{
		// The blade is caught between the tines, and its owner runs on to the right.
		const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Watchman, 200.f, 0.f, true, false, 900.f); y.Parry(id, SF_None, 0.4f); return y.Of(id).pos.y; };
		const auto r = Both<float>(Weapon::VelvetAntler, Scene);
		CHECKM(r.on > 150.f && std::fabs(r.off) < 60.f, "%.0f cm against %.0f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Velvet Antler", "how far to the right a parried man runs, cm", r.off, r.on);
		{ Yard y(Weapon::VelvetAntler); Scene(y); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1); }
		{ Yard y(Weapon::VelvetAntler); const int id = y.Put(Foe::Watchman, 200.f, 0.f, true, false, 900.f), other = y.Put(Foe::Watchman, 200.f, -330.f, true, false, 900.f); y.in.move = {}; y.d.hero.yaw = 0.f; y.in.lock = id; y.Strikes(id, 0.4f); y.Run(0.3f); y.in.guard = y.in.guardHeld = true; y.in.move = {0.f, -1.f, 0.f}; y.Tick(); y.Run(0.8f); y.in.guardHeld = false; y.in.move = {}; CHECKM(y.Of(id).pos.y < -100.f && y.Lost(other) > 5.f, "%.0f, and the other one lost %.0f", static_cast<double>(y.Of(id).pos.y), static_cast<double>(y.Lost(other))); }       // the stick says where, and who stands there goes down too
		{ Yard y(Weapon::VelvetAntler); const int id = y.Put(Foe::Halberdier, 200.f, 0.f, true, false, 900.f); y.Parry(id, SF_Heavy, 0.4f); CHECK(y.Offs() == 0 && std::fabs(y.Of(id).pos.y) < 60.f); }       // a halberd does not fit in between
	}
	{
		// Through the first one, and into the second with what is left.
		const auto Scene = [](Yard& y) { const int a = y.Put(Foe::Watchman, 190.f, 0.f, true, false, 40.f), b = y.Put(Foe::Watchman, 640.f, 0.f, true, false, 900.f); y.Of(b).pinned = 9.f; y.in.lock = a; y.Heavy(0.4f, 0.f); y.Run(0.05f); y.Light(1, 0.2f); return y.Lost(b) + (y.Down(a) ? 0.f : 1000.f); };
		const auto r = Both<float>(Weapon::TimberDebt, Scene);
		CHECKM(r.on > r.off + 15.f && r.on < 900.f, "%.1f against %.1f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Timber Debt", "what the second man loses to the same chop", r.off, r.on);
		{ Yard y(Weapon::TimberDebt); Scene(y); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("timber_carry") == 1 && y.Best() == 1); }
		{ Yard y(Weapon::TimberDebt); const int a = y.Put(Foe::Watchman, 190.f, 0.f, true, false, 900.f); y.Of(a).guard = y.Of(a).maxGuard = 900.f; y.in.lock = a; y.Heavy(0.4f, 0.f); y.Run(0.05f); y.Light(1, 0.2f); CHECK(y.Offs() == 0 && y.Swung("timber_carry") == 0); }     // one man alone stops it
		StandIn w; w.Add("barrier", {200.f, 0.f, 60.f}); { Yard y(Weapon::TimberDebt); y.d.things = &w; const int b = y.Put(Foe::Watchman, 640.f, 0.f, true, false, 900.f); y.Of(b).pinned = 9.f; y.Heavy(0.4f, 0.f); y.Run(0.05f); y.Light(1, 0.2f); CHECKM(w.used.size() == 1 && std::string(w.used[0].tag) == "barrier" && y.Lost(b) > 15.f, "%zu, %.1f", w.used.size(), static_cast<double>(y.Lost(b))); }
		{ Yard y(Weapon::TimberDebt); const int b = y.Put(Foe::Watchman, 640.f, 0.f, true, false, 900.f); y.Of(b).pinned = 9.f; y.Heavy(0.4f, 0.f); y.Run(0.05f); y.Light(1, 0.2f); CHECK(y.Offs() == 0 && y.Lost(b) <= 0.f); }
	}
	{
		// The chain is round him. A step to the side, and Ren hangs on it and comes round.
		const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Halberdier, 260.f, 0.f, true, false, 900.f); const Vec3 post = y.Of(id).pos; y.in.lock = id; y.Heavy(0.4f, 0.f); y.Run(0.1f); y.whole[id] = y.Of(id).hp; y.Dodge({0.f, 1.f, 0.f}, 0.7f); return Vec2{Round(post, {}, y.d.hero.pos), y.Lost(id)}; };
		const auto r = Both<Vec2>(Weapon::RootAndBranch, Scene);
		CHECKM(r.on.x > 85.f && r.off.x < 75.f && r.on.y > 15.f && r.off.y <= 0.f, "%.0f degrees and %.0f against %.0f and %.0f", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Root and Branch", "degrees round the man on the chain", r.off.x, r.on.x);
		{ Yard y(Weapon::RootAndBranch); Scene(y); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("branch_flank") == 1 && y.Best() == 1); }
		{ Yard y(Weapon::RootAndBranch); const int id = y.Put(Foe::Halberdier, 260.f, 0.f, true, false, 900.f); y.in.lock = id; y.Heavy(0.4f, 0.f); y.Run(0.1f); y.Dodge({-1.f, 0.f, 0.f}, 0.6f); CHECK(y.Offs() == 0); }          // back is a dodge
		StandIn w; w.Add("post", {260.f, 120.f, 0.f}); { Yard y(Weapon::RootAndBranch); y.d.things = &w; const Vec2 far_ = Scene(y); CHECKM(w.used.size() == 1 && far_.x > r.on.x + 20.f, "%zu, %.0f degrees", w.used.size(), static_cast<double>(far_.x)); }
	}
}
// ---- Drowned Harbor
void Harbor()
{
	{
		// Rain on the stones, an archer on the other side of the yard, and a cut that is meant for him.
		const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Slinger, 1500.f, 200.f); y.d.raining = true; y.in.lock = id; y.Heavy(0.3f, 0.1f); return y.Of(id).unarmed; };
		const auto r = Both<float>(Weapon::RustTide, Scene);
		CHECKM(r.on > 2.f && r.off <= 0.f, "%.1f s against %.1f s", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Rust Tide", "seconds an archer cannot shoot", r.off, r.on);
		{ Yard y(Weapon::RustTide); Scene(y); const Fighter& f = y.d.foes[0]; CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1 && y.d.Soaked(f) && f.dazed > 0.f); }
		{ Yard y(Weapon::RustTide); const int id = y.Put(Foe::Slinger, 1500.f, 200.f); y.d.raining = false; y.in.lock = id; y.Heavy(0.3f, 0.1f); CHECK(y.Of(id).unarmed <= 0.f && y.Offs() == 0 && y.Beats(Beat::Ready) == 0); }        // on dry stones it is a cutlass
		{ Yard y(Weapon::RustTide); const int id = y.Put(Foe::Slinger, 1500.f, 200.f); y.d.raining = true; y.world.boxes.push_back({{700.f, -400.f, 0.f}, {740.f, 600.f, 400.f}}); y.in.lock = id; y.Heavy(0.3f, 0.1f); CHECK(y.Of(id).unarmed <= 0.f); }       // water does not go through a wall
		{ Yard y(Weapon::RustTide); const int id = y.Put(Foe::Watchman, 900.f); y.d.raining = true; y.in.lock = id; y.Heavy(0.3f, 0.1f); CHECK(y.Offs() == 0); }
	}
	{
		// The point goes over the rim and into the deck.
		const auto Scene = [](Yard& y, bool wet) { const int id = y.Put(Foe::Bulwark, 190.f); y.d.raining = wet; y.in.lock = id; y.Heavy(0.3f, 0.f); return y.Of(id).bare; };
		const auto r = Both<float>(Weapon::TarHeel, [&](Yard& y) { return Scene(y, true); });
		CHECKM(r.on > 1.f && r.off <= 0.f, "%.1f s against %.1f s", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Tar Heel", "seconds a shield stays pinned to the wet deck", r.off, r.on);
		{ Yard y(Weapon::TarHeel); const float dry = Scene(y, false); CHECKM(dry < r.on - 0.8f && y.Offs() == 1, "%.1f s on dry stones", static_cast<double>(dry)); }
		{ Yard y(Weapon::TarHeel); Scene(y, true); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1); }
		{ Yard y(Weapon::TarHeel); y.d.raining = true; const int id = y.Put(Foe::Watchman, 190.f, 0.f, true, false, 900.f); y.in.lock = id; y.Heavy(0.3f, 0.2f); CHECK(y.Offs() == 0 && y.Of(id).pinned <= 0.f); }
	}
	{
		// Wound up and thrown. A light one comes to him, to a heavy one he goes himself, and the skiff takes him along.
		const auto Scene = [](Yard& y, Foe k, float held) { const int id = y.Put(k, 800.f, 0.f, true, false, 900.f); y.Of(id).pinned = 2.f; y.in.lock = id; y.Heavy(held, 0.f); y.Run(0.3f); return Vec2{y.Far(id), y.d.hero.pos.x}; };
		const auto r = Both<Vec2>(Weapon::HarborRope, [&](Yard& y) { return Scene(y, Foe::Watchman, 0.4f); }), g = Both<Vec2>(Weapon::HarborRope, [&](Yard& y) { return Scene(y, Foe::Bulwark, 0.4f); });
		CHECKM(r.on.x < 300.f && r.off.x > 420.f && r.on.y < 200.f, "%.0f cm against %.0f, and he moved %.0f", static_cast<double>(r.on.x), static_cast<double>(r.off.x), static_cast<double>(r.on.y)); Say("Harbor Rope", "cm to a light man eight metres off", r.off.x, r.on.x);
		CHECKM(g.on.y > 400.f && g.off.y < 250.f, "he went %.0f cm, %.0f without", static_cast<double>(g.on.y), static_cast<double>(g.off.y)); Say("Harbor Rope", "cm he is drawn to a big one", g.off.y, g.on.y);
		{ Yard y(Weapon::HarborRope); Scene(y, Foe::Watchman, 0.4f); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Swung("harbor_cast") == 1 && y.Best() == 1); }
		{ Yard y(Weapon::HarborRope); Scene(y, Foe::Watchman, 0.05f); CHECK(y.Offs() == 0 && y.Swung("harbor_cast") == 0); }                    // a quick heavy is only swung
		StandIn w; w.Add("skiff", {760.f, 60.f, 20.f}); { Yard y(Weapon::HarborRope); y.d.things = &w; y.Heavy(0.4f, 0.f); y.Run(0.8f); CHECKM(w.used.size() == 1 && y.Offs() == 1 && y.d.hero.pos.x > 600.f, "%zu, %.0f", w.used.size(), static_cast<double>(y.d.hero.pos.x)); }
		{ Yard y(Weapon::HarborRope); y.Heavy(0.4f, 0.f); y.Run(0.8f); CHECK(y.Offs() == 0 && y.d.hero.pos.x < 200.f); }
	}
	{
		// Both axes on the same guard.
		const auto Scene = [](Yard& y, Foe k) { const int id = y.Put(k, 160.f, 0.f, true, false, 900.f); y.in.lock = id; y.Heavy(0.3f, 0.f); return y.Of(id).bare; };
		const auto r = Both<float>(Weapon::CrabClaws, [&](Yard& y) { return Scene(y, Foe::Bulwark); });
		CHECKM(r.on > 0.8f && r.off <= 0.f, "%.1f s against %.1f s", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Crab Claws", "seconds an elite's guard hangs open", r.off, r.on);
		{ Yard y(Weapon::CrabClaws); Scene(y, Foe::Bulwark); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1); }
		{ Yard y(Weapon::CrabClaws); Scene(y, Foe::Watchman); CHECK(y.Offs() == 0 && Unarmed(y.d.foes[0])); }                             // a plain man only loses his grip for a moment
		{ Yard y(Weapon::CrabClaws); const int id = y.Put(Foe::Bulwark, 160.f); y.in.lock = id; y.Light(2, 0.1f); CHECK(y.Offs() == 0); }
		{ Yard y(Weapon::CrabClaws); const int id = Guardian(y, 260.f); y.in.lock = id; const float p = y.Of(id).guard; y.Heavy(0.3f, 0.f); const Mute quiet(Weapon::CrabClaws); Yard z(Weapon::CrabClaws); const int k = Guardian(z, 260.f); z.in.lock = k; z.Heavy(0.3f, 0.f); CHECKM(p - y.Of(id).guard > z.Of(k).maxGuard - z.Of(k).guard + 5.f, "%.0f and %.0f", static_cast<double>(p - y.Of(id).guard), static_cast<double>(z.Of(k).maxGuard - z.Of(k).guard)); }
	}
	{
		// Out, wait, and back. The man who strikes into the gap has his arms up when it comes.
		const auto Scene = [](Yard& y, float held) { const int id = y.Put(Foe::Halberdier, 190.f, 0.f, true, false, 900.f); y.in.lock = id; y.in.heavy = y.in.heavyHeld = true; y.Run(0.2f); y.in.heavyHeld = false; y.Tick(); while (y.d.hero.act == Act::Attack && y.d.hero.t < y.d.hero.mv->strikes[0].t0 + 0.02f) { y.Tick(); } y.Run(0.05f); y.Strikes(id, 1.2f); const float had = y.Of(id).hp; if (held > 0.f) { y.in.heavy = y.in.heavyHeld = true; y.Run(held); y.in.heavyHeld = false; } y.Run(0.8f - held + (held > 0.f ? held : 0.f)); return Vec2{had - y.Of(id).hp, Down(y.Of(id)) ? 1.f : 0.f}; };
		const auto r = Both<Vec2>(Weapon::SoundingLead, [&](Yard& y) { return Scene(y, 0.6f); });
		CHECKM(r.on.y > 0.f && r.off.y <= 0.f && r.on.x > 20.f, "%.0f and down %.0f against %.0f and %.0f", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Sounding Lead", "what the return does to a man in his blow", r.off.x, r.on.x);
		Yard y(Weapon::SoundingLead), z(Weapon::SoundingLead); const Vec2 late = Scene(y, 0.6f), soon = Scene(z, 0.f);
		CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && y.Swung("lead_two") == 1, "%d %d %d", y.Beats(Beat::Ready), y.Offs(), y.Best()); CHECKM(z.Offs() == 0 && late.x > soon.x * 1.15f && soon.y <= 0.f, "%.0f held, %.0f not", static_cast<double>(late.x), static_cast<double>(soon.x));
		{ Yard q(Weapon::SoundingLead); q.in.heavy = q.in.heavyHeld = true; q.Run(0.1f); q.in.heavyHeld = false; q.Tick(); q.Run(0.45f); q.in.heavy = q.in.heavyHeld = true; float held = 0.f; for (int i = 0; i < 400 && q.d.hero.act == Act::Attack; ++i) { q.Tick(); held += 1.f / 60.f; } CHECKM(held < 2.5f, "%.2f s", static_cast<double>(held)); }        // not for ever
	}
	{
		// One of them is wet. The lash runs on through the water to the next.
		const auto Scene = [](Yard& y, bool wet) { const int a = y.Put(Foe::Husk, 260.f, 0.f, true, false, 400.f), b = y.Put(Foe::Husk, 420.f, 520.f, true, false, 400.f); y.Of(a).pinned = y.Of(b).pinned = 9.f; if (wet) { y.Of(a).wet = 6.f; } y.in.lock = a; y.Light(1, 0.1f); return y.Far(b); };
		const auto r = Both<float>(Weapon::Eelgrass, [&](Yard& y) { return Scene(y, true); });
		CHECKM(r.on < r.off - 200.f, "%.0f cm against %.0f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Eelgrass", "cm to the second one, drawn along the water", r.off, r.on);
		{ Yard y(Weapon::Eelgrass); Scene(y, true); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1 && Down(y.d.foes[1])); }
		{ Yard y(Weapon::Eelgrass); Scene(y, false); CHECK(y.Offs() == 0 && y.Beats(Beat::Ready) == 0); }                                 // nobody is wet
		{ Yard y(Weapon::Eelgrass); const int a = y.Put(Foe::Husk, 260.f, 0.f, true, false, 400.f); y.in.lock = a; y.Heavy(0.2f, 0.1f); CHECK(y.d.Soaked(y.Of(a))); }    // the heavy stroke brings its own water
		{ Yard y(Weapon::Eelgrass); const int a = y.Put(Foe::Husk, 260.f, 0.f, true, false, 400.f), b = y.Put(Foe::Husk, 420.f, 520.f); y.Of(a).wet = 6.f; y.Of(b).hidden = true; y.in.lock = a; y.Light(1, 0.1f); CHECK(y.Of(b).reveal > 3.f); }
	}
	{
		// Forward, behind the shield. Somebody stands in the way, and then a wave.
		const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Watchman, 420.f, 0.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.in.guard = y.in.guardHeld = true; y.in.move = {1.f, 0.f, 0.f}; y.Tick(); for (int i = 0; i < 240 && y.Offs() == 0; ++i) { y.Tick(); } y.Run(0.4f); y.in.move = {}; y.in.guardHeld = false; return Vec2{y.Of(id).pos.x, Down(y.Of(id)) ? 1.f : 0.f}; };
		const auto r = Both<Vec2>(Weapon::SeaWall, Scene);
		CHECKM(r.on.y > 0.f && r.on.x > r.off.x + 60.f && r.off.y <= 0.f, "%.0f and %.0f", static_cast<double>(r.on.x), static_cast<double>(r.off.x)); Say("Sea Wall", "where the man in the way ends, cm", r.off.x, r.on.x);
		const auto Surf = [](Yard& y) { y.in.guard = y.in.guardHeld = true; y.in.move = {1.f, 0.f, 0.f}; y.Tick(); y.Run(0.3f); y.Shoots({900.f, 0.f, 0.f}, -1, SF_Wave | SF_Unblockable, 900.f, 25.f); Shot& s = y.d.shots.back(); s.wave = true; s.radius = 60.f; s.pos.z = 40.f; s.vel = {-900.f, 0.f, 0.f}; y.Run(1.2f); const float x = y.d.hero.pos.x; y.in.move = {}; y.in.guardHeld = false; return Vec2{100.f - y.d.hero.hp, x}; };
		const auto k = Both<Vec2>(Weapon::SeaWall, Surf); CHECKM(k.on.x <= 0.f && k.off.x > 10.f && k.on.y > k.off.y + 150.f, "%.0f lost at %.0f, %.0f lost at %.0f", static_cast<double>(k.on.x), static_cast<double>(k.on.y), static_cast<double>(k.off.x), static_cast<double>(k.off.y)); Say("Sea Wall", "health a wave costs him behind it", k.off.x, k.on.x);
		{ Yard y(Weapon::SeaWall); Surf(y); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1); }
		{ Yard y(Weapon::SeaWall); const int id = y.Put(Foe::Watchman, 110.f, 0.f, true, false, 900.f); y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(1.f); y.in.guardHeld = false; CHECK(y.Offs() == 0 && !Down(y.Of(id))); }       // standing it is a shield
		StandIn w; w.Add("surge", {200.f, 0.f, 0.f}); { Yard y(Weapon::SeaWall); y.d.things = &w; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.3f); y.in.guardHeld = false; CHECK(w.used.size() == 1 && y.Offs() == 1); }
	}
}

// ---- The Ash Steps
void Ash()
{
	{
		// Six blows on armour, and the seventh lets the heat out. It reaches the man beside him.
		const auto Scene = [](Yard& y, Foe k, int lights) { const int a = y.Put(k, 170.f, 0.f, true, false, 2000.f), b = y.Put(Foe::Watchman, 200.f, 260.f, true, false, 900.f); y.Of(b).pinned = 99.f; y.in.lock = a; for (int i = 0; i < lights; ++i) { y.Light(1, i % 3 == 2 ? 0.7f : 0.f); } y.Run(0.8f); y.whole[b] = y.Of(b).hp; y.Heavy(0.2f, 0.15f); return y.Lost(b); };
		const auto r = Both<float>(Weapon::Clinker, [&](Yard& y) { return Scene(y, Foe::Bulwark, 6); });
		CHECKM(r.on > r.off + 12.f, "%.0f against %.0f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Clinker", "what the blast does to the man beside him", r.off, r.on);
		{ Yard y(Weapon::Clinker); Scene(y, Foe::Bulwark, 6); CHECKM(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && y.d.foes[0].burn > 0.f, "%d %d %d", y.Beats(Beat::Ready), y.Offs(), y.Best()); }
		{ Yard y(Weapon::Clinker); Scene(y, Foe::Bulwark, 3); CHECK(y.Offs() == 0); }                 // not hot enough
		{ Yard y(Weapon::Clinker); Scene(y, Foe::Watchman, 6); CHECK(y.Offs() == 0 && y.Mem().count == 0); }      // cloth does not hold it
	}
	{
		// He burns already. The next sweep reaches somebody nobody else's whip would.
		const auto Scene = [](Yard& y, bool fire) { const int a = y.Put(Foe::Watchman, 260.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, 480.f, 320.f, true, false, 900.f); y.Of(a).pinned = y.Of(b).pinned = 9.f; if (fire) { y.Of(a).burn = 5.f; } y.in.lock = a; y.Light(2, 0.f); y.Run(0.1f); return y.Lost(b); };
		const auto r = Both<float>(Weapon::FurnaceTongue, [&](Yard& y) { return Scene(y, true); });
		CHECKM(r.on > 8.f && r.off <= 0.f, "%.0f against %.0f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Furnace Tongue", "what somebody six metres off loses", r.off, r.on);
		{ Yard y(Weapon::FurnaceTongue); Scene(y, true); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Swung("furnace_long") == 1 && y.Best() == 1); }
		{ Yard y(Weapon::FurnaceTongue); Scene(y, false); CHECK(y.Offs() == 0 && y.Beats(Beat::Ready) == 0); }
		{ Yard y(Weapon::FurnaceTongue); const int a = y.Put(Foe::Watchman, 260.f, 0.f, true, false, 900.f); y.in.lock = a; y.Heavy(0.2f, 0.f); CHECK(y.Of(a).burn > 1.f && y.Offs() == 0); }       // the heavy crack makes its own fire
		StandIn w; w.Add("flame", {300.f, 40.f, 60.f}); { Yard y(Weapon::FurnaceTongue); y.d.things = &w; y.Light(2, 0.f); CHECK(!w.used.empty() && y.Swung("furnace_long") == 1); }
	}
	{
		// On the flash, through the shield. The man behind it gets the pieces.
		const auto Scene = [](Yard& y, float held) { const int a = y.Put(Foe::Bulwark, 170.f, 0.f, true, false, 2000.f), b = y.Put(Foe::Watchman, 420.f, 0.f, true, false, 900.f); y.Of(a).pinned = y.Of(b).pinned = 9.f; y.in.lock = a; y.Heavy(held, 0.f); y.Run(0.1f); y.whole[a] = y.Of(a).hp; y.Light(1, 0.2f); return Vec2{y.Lost(a), y.Lost(b)}; };
		const auto r = Both<Vec2>(Weapon::SlagSplitter, [&](Yard& y) { return Scene(y, 0.80f); });
		CHECKM(r.on.x > r.off.x * 1.6f && r.on.y > r.off.y + 5.f, "%.0f and %.0f against %.0f and %.0f", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Slag Splitter", "the cut after a perfect heavy, on a tower shield", r.off.x, r.on.x);
		{ Yard y(Weapon::SlagSplitter); Scene(y, 0.80f); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1); }
		{ Yard y(Weapon::SlagSplitter); Scene(y, 0.50f); CHECK(y.Offs() == 0 && y.d.foes[0].bare <= 0.f); }                 // too early is only heavy
		const auto Screen = [](Yard& y) { const int b = y.Put(Foe::Watchman, 40.f, 330.f, true, false, 900.f); y.Of(b).pinned = 9.f; y.world.boxes.push_back({{150.f, -300.f, 0.f}, {190.f, 300.f, 300.f}}); y.d.hero.yaw = 0.f; y.Heavy(0.80f, 0.5f); return static_cast<float>(y.Offs()); };
		const auto k = Both<float>(Weapon::SlagSplitter, Screen); CHECKM(k.on >= 1.f && k.off <= 0.f, "%.0f", static_cast<double>(k.on));
		StandIn w; w.Add("cover", {180.f, 0.f, 60.f}); { Yard y(Weapon::SlagSplitter); y.d.things = &w; y.Heavy(0.80f, 0.3f); CHECK(w.used.size() == 1 && y.Offs() == 1); Yard z(Weapon::SlagSplitter); z.d.things = &w; z.Heavy(0.45f, 0.3f); CHECK(w.used.size() == 1 && z.Offs() == 0); }
	}
	{
		// A burning thing comes flying, and he burns already.
		const auto Scene = [](Yard& y) { y.d.hero.burn = 4.f; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Shoots({900.f, 0.f, 0.f}, -1, SF_Fire | SF_Unblockable, 1500.f, 14.f); y.Run(1.f); y.in.guardHeld = false; return Vec2{100.f - y.d.hero.hp, y.d.hero.burn}; };
		const auto r = Both<Vec2>(Weapon::TongsOfMercy, Scene);
		CHECKM(r.on.x < r.off.x - 12.f && r.on.y <= 0.f && r.off.y > 1.f, "%.0f lost, burns %.1f, against %.0f and %.1f", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Tongs of Mercy", "health a fire shot costs him while he burns", r.off.x, r.on.x);
		{ Yard y(Weapon::TongsOfMercy); Scene(y); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1); }
		{ Yard y(Weapon::TongsOfMercy); y.in.guard = y.in.guardHeld = true; y.Tick(); y.Shoots({900.f, 0.f, 0.f}, -1, SF_Unblockable); y.Run(1.f); y.in.guardHeld = false; CHECK(y.Offs() == 0 && y.d.hero.hp < 100.f); }       // an arrow does not burn
		{ Yard y(Weapon::TongsOfMercy); y.in.guard = y.in.guardHeld = true; y.Tick(); y.Shoots({-900.f, 0.f, 0.f}, -1, SF_Fire | SF_Unblockable); y.Run(1.f); y.in.guardHeld = false; CHECK(y.Offs() == 0); }                    // nor from behind
		const auto Pinch = [](Yard& y) { const int a = y.Put(Foe::Bulwark, 130.f, 0.f, true, false, 900.f); y.Of(a).burn = 5.f; y.d.hero.burn = 3.f; y.in.lock = a; y.Heavy(0.2f, 0.f); return Vec2{y.Of(a).burn, y.d.hero.burn}; };
		const auto k = Both<Vec2>(Weapon::TongsOfMercy, Pinch); CHECKM(k.on.x <= 0.f && k.on.y <= 0.f && k.off.y > 1.f, "%.1f %.1f against %.1f %.1f", static_cast<double>(k.on.x), static_cast<double>(k.on.y), static_cast<double>(k.off.x), static_cast<double>(k.off.y));
	}
	{
		// Two likenesses and somebody unseen, and a shower of sparks.
		const auto Scene = [](Yard& y, bool heavy) { const int a = y.Put(Foe::Copy, 420.f, 380.f), b = y.Put(Foe::Copy, 300.f, -430.f), k = y.Put(Foe::Veiled, -500.f, 0.f); y.Of(k).hidden = true; if (heavy) { y.Heavy(0.2f, 0.2f); } else { y.Light(1, 0.3f); } return Vec2{(y.Down(a) ? 1.f : 0.f) + (y.Down(b) ? 1.f : 0.f), y.Of(k).reveal}; };
		const auto r = Both<Vec2>(Weapon::FlintChorus, [&](Yard& y) { return Scene(y, true); });
		CHECKM(r.on.x > 1.5f && r.off.x <= 0.f && r.on.y > 4.f && r.off.y <= 0.f, "%.0f and %.1f s against %.0f and %.1f s", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Flint Chorus", "likenesses burnt away by one crossing", r.off.x, r.on.x);
		{ Yard y(Weapon::FlintChorus); Scene(y, true); CHECKM(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 3, "%d %d %d", y.Beats(Beat::Ready), y.Offs(), y.Best()); }
		{ Yard y(Weapon::FlintChorus); CHECK(Scene(y, false).x <= 0.f && y.Offs() == 0); }
		{ Yard y(Weapon::FlintChorus); const int id = y.Put(Foe::Watchman, 400.f, 300.f); y.Of(id).pinned = 9.f; y.Heavy(0.2f, 0.2f); CHECK(y.Offs() == 0 && y.Lost(id) < 8.f); }        // whoever is real only blinks
	}
	{
		// Metal on metal. Somebody behind a wall is heard, and the one next to him holds his ears.
		const auto Scene = [](Yard& y, Foe k) { const int a = y.Put(k, 170.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, 400.f, 380.f), h = y.Put(Foe::Veiled, 2000.f, 500.f); y.Of(h).hidden = true; y.in.lock = a; y.Heavy(0.3f, 0.f); return Vec2{y.Of(h).reveal, y.Of(b).dazed}; };
		const auto r = Both<Vec2>(Weapon::FoundryBell, [&](Yard& y) { return Scene(y, Foe::Bulwark); });
		CHECKM(r.on.x > 5.f && r.off.x <= 0.f && r.on.y > 0.5f && r.off.y <= 0.f, "%.1f s and %.1f s against %.1f s and %.1f s", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Foundry Bell", "seconds somebody 20 m off stays in sight", r.off.x, r.on.x);
		{ Yard y(Weapon::FoundryBell); Scene(y, Foe::Bulwark); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1); }
		{ Yard y(Weapon::FoundryBell); CHECK(Scene(y, Foe::Hound).x <= 0.f && y.Offs() == 0); }                 // fur does not ring
	}
	{
		// Out of the smoke he goes one way, and they look at the place where he was.
		const auto Scene = [](Yard& y, bool back) { const int a = y.Put(Foe::Watchman, 420.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, 380.f, 420.f, true, false, 900.f); y.Of(a).pinned = y.Of(b).pinned = 9.f; y.in.lock = a; y.Dodge({back ? -1.f : 0.f, back ? 0.f : 1.f, 0.f}, 0.42f); const float x = y.d.hero.pos.x; y.Heavy(0.12f, 0.f); return Vec2{y.Of(b).dazed, y.d.hero.pos.x - x}; };
		const auto r = Both<Vec2>(Weapon::SmokeNeedle, [&](Yard& y) { return Scene(y, true); });
		CHECKM(r.on.x > 1.f && r.off.x <= 0.f && r.on.y > r.off.y + 60.f, "%.1f s and %.0f cm against %.1f s and %.0f cm", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Smoke Needle", "seconds the others strike at the wrong man", r.off.x, r.on.x);
		{ Yard y(Weapon::SmokeNeedle); Scene(y, true); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1 && y.seen[Ev::EchoSpawn] == 1); }
		{ Yard y(Weapon::SmokeNeedle); Scene(y, false); CHECK(y.Offs() == 0 && y.d.marks.empty()); }              // to the side there is no smoke
		{ Yard y(Weapon::SmokeNeedle); const int a = y.Put(Foe::Watchman, 420.f); y.in.lock = a; y.in.covered = true; y.Heavy(0.12f, 0.f); CHECK(y.Offs() == 1); }       // somebody else's will do
	}
	{
		// A line on the ground. One comes running, another one walks.
		const auto Scene = [](Yard& y, bool runs) { y.d.hero.yaw = 0.f; y.Heavy(0.2f, 0.3f); y.d.hero.pos = {}; const int id = y.Put(Foe::Halberdier, 700.f, 0.f, true, false, 900.f); if (runs) { Charges(y, id, 1.0f, 900.f); } else { y.Strikes(id, 2.6f, SF_None, 10.f, 10.f, 200.f); } y.d.hero.pos = {-500.f, 0.f, 0.f}; y.Run(runs ? 1.1f : 2.6f); return y.Lost(id); };
		const auto r = Both<float>(Weapon::Redline, [&](Yard& y) { return Scene(y, true); });
		CHECKM(r.on > 20.f && r.off <= 0.f, "%.0f against %.0f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Redline", "what a charge across the line costs", r.off, r.on);
		{ Yard y(Weapon::Redline); Scene(y, true); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && y.d.marks.empty()); }
		{ Yard y(Weapon::Redline); CHECK(Scene(y, false) <= 0.f && y.Offs() == 0 && y.d.marks.size() == 1); }
		{ Yard y(Weapon::Redline); y.Heavy(0.2f, 0.3f); y.Heavy(0.2f, 0.3f); y.Heavy(0.2f, 0.3f); int n = 0; for (const GroundMark& m : y.d.marks) { n += m.life > 0.f ? 1 : 0; } CHECKM(n == 2, "%d lines", n); }
	}
}

/** Ground that is not flat: a height for every place, and a second floor in the air if wanted. */
struct Land : FlatWorld
{
	std::function<float(const Vec3&)> height = [](const Vec3&) { return 0.f; };
	bool floor = false;                            // a wooden floor at 400, from -300 to 300
	float Ground(const Vec3& p, float drop) const override
	{
		if (floor && std::fabs(p.x) < 300.f && std::fabs(p.y) < 300.f && p.z >= 400.f && p.z - drop <= 400.f) { return 400.f; }
		const float g = height(p); return p.z >= g - 1.f && p.z - drop <= g ? g : -1e9f;
	}
	RayHit Ray(const Vec3& a, const Vec3& b) const override
	{
		RayHit h; const float far_ = Dist(a, b); const int n = std::max(1, static_cast<int>(far_ / 8.f));
		for (int i = 1; i <= n; ++i) { const Vec3 q = Mix(a, b, static_cast<float>(i) / static_cast<float>(n)); if (q.z < height(q)) { h.hit = true; h.pos = q; h.normal = {0.f, 0.f, 1.f}; h.dist = Dist(a, q); return h; } }
		return h;
	}
};

// ---- White Crown
void Snow()
{
	{
		// The pick is in his armour. Up and away from the blow, and down again.
		const auto Scene = [](Yard& y, Foe k) { const int id = y.Put(k, 170.f, 0.f, true, false, 2000.f); y.in.lock = id; y.Heavy(0.2f, 0.f); y.Strikes(id, 0.35f, SF_Unblockable, 40.f); y.in.move = {1.f, 0.f, 0.f}; y.in.dodge = true; y.Tick(); y.in.move = {}; y.Run(0.6f); return Vec2{100.f - y.d.hero.hp, y.d.hero.pos.x}; };
		const auto r = Both<Vec2>(Weapon::Crustbreaker, [&](Yard& y) { return Scene(y, Foe::Bulwark); });
		CHECKM(r.on.x <= 0.f && r.off.x > 20.f && r.on.y < r.off.y - 50.f, "%.0f lost at %.0f against %.0f at %.0f", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Crustbreaker", "health the next blow costs him on the haft", r.off.x, r.on.x);
		{ Yard y(Weapon::Crustbreaker); Scene(y, Foe::Bulwark); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1 && y.d.hero.hp >= 100.f); const int id = y.d.foes[0].id; y.whole[id] = y.Of(id).hp; y.Light(1, 0.1f); CHECK(y.Swung("crust_fall") == 1 && y.Lost(id) > 20.f); }
		{ Yard y(Weapon::Crustbreaker); CHECK(Scene(y, Foe::Watchman).x > 20.f && y.Offs() == 0); }               // nobody can climb a small man
		StandIn w; w.Add("ice", {150.f, 0.f, 120.f}); { Yard y(Weapon::Crustbreaker); y.d.things = &w; y.world.boxes.push_back({{150.f, -300.f, 0.f}, {250.f, 300.f, 500.f}}); y.d.hero.yaw = 0.f; y.Heavy(0.2f, 0.f); CHECKM(w.used.size() == 1 && y.Offs() == 1 && y.Mem().armed > 0.f, "%zu %d", w.used.size(), y.Offs()); const float x = y.d.hero.pos.x; y.in.dodge = true; y.Tick(); CHECK(y.d.hero.warping && y.d.hero.warpArc > 100.f); y.Run(0.6f); CHECKM(y.d.hero.pos.x < x - 100.f, "%.0f", static_cast<double>(y.d.hero.pos.x)); }
	}
	{
		// Cold steel on the shield, cold in his bones, and somebody who came along.
		const auto Scene = [](Yard& y, int flags) { const int id = y.Put(Foe::Watchman, 220.f, 0.f, true, false, 900.f); y.d.allies.push_back({1, {-200.f, 100.f, 0.f}, 30.f}); y.d.hero.chill = 6.f; if (!flags) { y.d.hero.chill = 0.f; } y.Block(id, flags, 0.4f); y.d.hero.pos = {-200.f, 60.f, 0.f}; y.Run(1.f); return Vec2{y.d.allies[0].hp, y.d.hero.chill}; };
		const auto r = Both<Vec2>(Weapon::Hearthguard, [&](Yard& y) { return Scene(y, SF_Frost); });
		CHECKM(r.on.x > r.off.x + 3.f && r.on.y <= 0.f && r.off.y > 0.5f, "%.1f and %.1f against %.1f and %.1f", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Hearthguard", "health of the traveler beside him", r.off.x, r.on.x);
		{ Yard y(Weapon::Hearthguard); Scene(y, SF_Frost); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1 && y.d.marks.size() == 1 && Dist2D(y.d.marks[0].a, {-200.f, 100.f, 0.f}) < 5.f); }
		{ Yard y(Weapon::Hearthguard); Scene(y, SF_None); CHECK(y.Offs() == 0); }                              // one ordinary blow is not enough
		{ Yard y(Weapon::Hearthguard); const int id = y.Put(Foe::Watchman, 220.f, 0.f, true, false, 900.f); for (int i = 0; i < 3; ++i) { y.d.hero.guard = 100.f; y.Block(id, SF_None, 0.5f); } CHECKM(y.Offs() == 1, "%d", y.Offs()); }       // three are
	}
	{
		// They come running, and the ground comes to meet them.
		const auto Scene = [](Yard& y, bool runs, bool snow) { const int id = y.Put(Foe::Halberdier, 700.f, 0.f, true, false, 900.f); y.d.freezing = snow; y.d.hero.yaw = 0.f; y.in.lock = id; if (runs) { Charges(y, id, 1.6f, 380.f); } else { y.Of(id).pinned = 9.f; } y.Heavy(0.05f, 0.f); y.Run(0.05f); return Down(y.Of(id)) ? 1.f + y.Of(id).pos.x : 0.f; };
		const auto r = Both<float>(Weapon::DriftGate, [&](Yard& y) { return Scene(y, true, true); });
		CHECKM(r.on > 0.f && r.off <= 0.f, "%.0f against %.0f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Drift Gate", "a charging man is down (1 + where, cm)", r.off, r.on);
		{ Yard y(Weapon::DriftGate); Scene(y, true, true); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1 && y.d.marks.size() == 1 && y.d.marks[0].life > 6.f); }
		{ Yard y(Weapon::DriftGate); Scene(y, false, true); CHECK(y.Offs() == 0 && !Down(y.d.foes[0])); }        // whoever stands is only covered in snow
		{ Yard y(Weapon::DriftGate); Scene(y, true, false); CHECKM(y.Offs() == 1 && y.d.marks.size() == 1 && y.d.marks[0].life < 3.5f, "%d %zu", y.Offs(), y.d.marks.size()); }       // off the snow the bank is small
		// The next one runs into what is left of it.
		{ Yard y(Weapon::DriftGate); y.d.freezing = true; y.d.hero.yaw = 0.f; y.Heavy(0.05f, 0.4f); const int id = y.Put(Foe::Halberdier, 900.f, 0.f, true, false, 900.f); y.d.hero.pos = {-400.f, 0.f, 0.f}; Charges(y, id, 1.0f, 900.f); y.Run(1.1f); CHECKM(y.Offs() == 1 && y.Best() == 1, "%d", y.Offs()); }
	}
	{
		// The first note after a rest. They come out from under him, and he sees where they were going.
		const auto Scene = [](Yard& y) { const int a = y.Put(Foe::Watchman, 480.f, 0.f, true, false, 900.f), far_ = y.Put(Foe::Watchman, 5200.f, 900.f, false); y.Of(a).pinned = 9.f; y.d.hero.yaw = 0.f; y.Heavy(0.1f, 0.f); y.Run(0.7f); return Vec2{y.Lost(a), y.Of(far_).reveal}; };
		const auto r = Both<Vec2>(Weapon::LostVerse, Scene);
		CHECKM(r.on.x > r.off.x + 8.f && r.on.y > 8.f && r.off.y <= 0.f, "%.0f and %.0f s against %.0f and %.0f s", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Lost Verse", "seconds a patrol 50 m off can be followed", r.off.y, r.on.y);
		{ Yard y(Weapon::LostVerse); Scene(y); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1); y.Heavy(0.1f, 0.5f); CHECK(y.Offs() == 1); y.Run(12.f); y.Heavy(0.1f, 0.5f); CHECK(y.Offs() == 2); }       // it needs a while to remember the next line
		StandIn w; w.Add("shrine_bell", {300.f, 300.f, 0.f}); { Yard y(Weapon::LostVerse); y.d.things = &w; y.Heavy(0.1f, 1.5f); y.Run(2.f); y.Heavy(0.1f, 0.5f); CHECKM(w.used.size() == 2 && y.Offs() == 2, "%zu %d", w.used.size(), y.Offs()); }       // beside the bell it does not
	}
	{
		// Back over the snow, and out of the same slide forward again.
		const auto Scene = [](Yard& y, bool snow, float way) { const int id = y.Put(Foe::Watchman, 260.f, 0.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.d.freezing = snow; y.in.lock = id; y.Dodge({way, 0.f, 0.f}, 0.30f); y.in.light = true; y.Tick(); y.Run(0.6f); return y.Lost(id); };
		const auto r = Both<float>(Weapon::WhiteHare, [&](Yard& y) { return Scene(y, true, -1.f); });
		CHECKM(r.on > 15.f && r.off <= 0.f, "%.0f against %.0f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("White Hare", "a cut pressed at the end of a step back", r.off, r.on);
		{ Yard y(Weapon::WhiteHare); Scene(y, true, -1.f); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("hare_return") == 1 && y.Best() == 1); }
		{ Yard y(Weapon::WhiteHare), z(Weapon::WhiteHare); const float snow = Scene(y, true, -1.f), dry = Scene(z, false, -1.f); CHECKM(snow > dry + 3.f && z.Offs() == 1, "%.0f on snow, %.0f off it", static_cast<double>(snow), static_cast<double>(dry)); }
		{ Yard y(Weapon::WhiteHare); const int id = y.Put(Foe::Watchman, 260.f, 0.f, true, false, 900.f); y.in.lock = id; y.Dodge({0.f, 1.f, 0.f}, 0.3f); y.Light(1, 0.2f); CHECK(y.Offs() == 0 && y.Swung("hare_return") == 0); }
	}
	{
		// The guard stands in the falling snow, and the blade grows a skin of ice.
		const auto Scene = [](Yard& y, bool snow) { const int a = y.Put(Foe::Watchman, 200.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, 240.f, 260.f, true, false, 900.f); y.Of(a).pinned = y.Of(b).pinned = 99.f; y.d.freezing = snow; y.in.lock = a; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(1.3f); y.in.guardHeld = false; y.Tick(); y.Light(1, 0.4f); return Vec2{y.Lost(a) + y.Lost(b), std::max(y.Of(a).chill, y.Of(b).chill)}; };
		const auto r = Both<Vec2>(Weapon::ColdForged, [&](Yard& y) { return Scene(y, true); });
		CHECKM(r.on.x > r.off.x + 15.f && r.on.y > 2.f && r.off.y <= 0.f, "%.0f and %.1f s against %.0f and %.1f s", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Cold Forged", "what the first cut out of the ice does to two", r.off.x, r.on.x);
		{ Yard y(Weapon::ColdForged); Scene(y, true); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Best() == 1); y.Light(1, 0.3f); CHECK(y.Offs() == 1); }        // it breaks once
		{ Yard y(Weapon::ColdForged); Scene(y, false); CHECK(y.Offs() == 0 && y.Beats(Beat::Ready) == 0); }
	}
	{
		// The wrist is caught. Over the shoulder he goes, and down the slope if there is one.
		Land slope; slope.height = [](const Vec3& p) { return -0.35f * p.y; };
		const auto Scene = [&](Yard& y, Foe k, bool steep, int flags) { const int id = y.Put(k, 170.f, 0.f, true, false, 900.f); if (steep) { y.d.Bind(&y.book, &slope); } y.Parry(id, flags, 0.05f); const Vec3 was = y.Of(id).pos; y.Light(1, 0.f); y.Run(0.5f); return Vec2{Dist2D(y.Of(id).pos, was), Down(y.Of(id)) ? 1.f : 0.f}; };
		const auto r = Both<Vec2>(Weapon::QuietSummit, [&](Yard& y) { return Scene(y, Foe::Watchman, false, SF_None); });
		CHECKM(r.on.x > r.off.x + 120.f && r.on.y > 0.f && r.off.y <= 0.f, "%.0f cm against %.0f", static_cast<double>(r.on.x), static_cast<double>(r.off.x)); Say("Quiet Summit", "cm a caught man flies", r.off.x, r.on.x);
		{ Yard y(Weapon::QuietSummit); Scene(y, Foe::Watchman, false, SF_None); CHECK(y.Beats(Beat::Ready) == 1 && y.Offs() == 1 && y.Swung("summit_throw") == 1 && y.Best() == 1); }
		{ Yard y(Weapon::QuietSummit); const Vec2 s = Scene(y, Foe::Watchman, true, SF_None); CHECKM(s.x > r.on.x + 100.f, "%.0f cm on a slope", static_cast<double>(s.x)); Say("Quiet Summit", "and on a slope", r.off.x, s.x); }
		{ Yard y(Weapon::QuietSummit); Scene(y, Foe::Watchman, false, SF_Heavy); CHECK(y.Offs() == 0); }           // a two-handed blow cannot be caught like that
		{ Yard y(Weapon::QuietSummit); Scene(y, Foe::Bulwark, false, SF_None); CHECK(y.Swung("summit_palm") == 1 && y.Swung("summit_throw") == 0 && !Down(y.d.foes[0])); }
	}
}

// ---- The Hanging Court
void Court()
{
	{
		// He falls, and the wind takes the ribbon: to a ledge, or to somebody.
		Land ledge; ledge.height = [](const Vec3& p) { return p.y > 380.f ? 180.f : 0.f; };
		const auto Scene = [&](Yard& y) { const int id = y.Put(Foe::Watchman, 620.f, 0.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.in.lock = id; y.d.hero.pos.z = 420.f; y.vz = 0.f; y.Run(0.05f); y.in.heavy = true; y.Tick(); y.Run(1.0f); return y.Lost(id); };
		const auto r = Both<float>(Weapon::KiteTail, Scene);
		CHECKM(r.on > 15.f && r.off <= 0.f, "%.0f against %.0f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Kite Tail", "a falling cut on a man six metres away", r.off, r.on);
		{ Yard y(Weapon::KiteTail); Scene(y); CHECKM(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1, "%d %d %d", y.Beats(Beat::Ready), y.Offs(), y.Best()); }
		const auto Up = [&](Yard& y) { y.d.Bind(&y.book, &ledge); y.Learn(Ability::Rainfall); y.d.hero.pos.z = 420.f; y.Tick(); y.in.move = {0.f, 1.f, 0.f}; y.in.heavy = true; y.Tick(); for (int i = 0; i < 60 && y.d.hero.pos.z > 182.f; ++i) { y.Tick(); } y.in.move = {}; return y.d.hero.pos.y; };
		const auto k = Both<float>(Weapon::KiteTail, Up); CHECKM(k.on > 380.f && k.off < 330.f, "%.0f cm against %.0f", static_cast<double>(k.on), static_cast<double>(k.off)); Say("Kite Tail", "cm to the side: the ledge begins at 380", k.off, k.on);
		{ Yard y(Weapon::KiteTail); y.d.hero.pos.z = 420.f; y.Tick(); y.in.heavy = true; y.Tick(); y.Run(1.f); CHECK(y.Offs() == 0); }          // nowhere to go
	}
	{
		// All the way round with the hook out. Whoever is about to strike has nothing left to do it with.
		const auto Scene = [](Yard& y, bool strikes) { const int id = y.Put(Foe::Halberdier, -220.f, 60.f, true, false, 900.f); if (strikes) { y.Strikes(id, 1.4f); } y.Heavy(0.05f, 0.f); return y.Of(id).unarmed; };
		const auto r = Both<float>(Weapon::WinchKey, [&](Yard& y) { return Scene(y, true); });
		CHECKM(r.on > 1.5f && r.off <= 0.f, "%.1f s against %.1f s", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Winch Key", "seconds a man behind him is without a weapon", r.off, r.on);
		{ Yard y(Weapon::WinchKey); Scene(y, true); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Swung("winch_turn") == 1 && y.Best() == 1); }
		{ Yard y(Weapon::WinchKey); Scene(y, false); CHECK(y.Offs() == 0 && y.Lost(y.d.foes[0].id) > 0.f); }
		StandIn w; w.Add("crank", {1100.f, 150.f, 100.f}); { Yard y(Weapon::WinchKey); y.d.things = &w; y.d.hero.yaw = 0.f; y.Heavy(0.3f, 0.f); y.Run(0.2f); CHECK(w.used.size() == 1 && y.Offs() == 1 && y.Beats(Beat::Ready) == 1); }
	}
	{
		// A low gust. Whoever stands in it rubs his eyes.
		const auto Scene = [](Yard& y, float held) { const int a = y.Put(Foe::Watchman, 480.f, 60.f), b = y.Put(Foe::Veiled, 380.f, -120.f), k = y.Put(Foe::Watchman, -300.f, 0.f); y.Of(b).hidden = true; y.d.hero.yaw = 0.f; y.Heavy(held, 0.1f); CHECK(y.Of(k).dazed <= 0.f); return Vec2{y.Of(a).dazed, y.Of(b).reveal}; };
		const auto r = Both<Vec2>(Weapon::CrownOfDust, [&](Yard& y) { return Scene(y, 0.45f); });
		CHECKM(r.on.x > 1.f && r.off.x <= 0.f && r.on.y > 3.f && r.off.y <= 0.f, "%.1f s and %.1f s against %.1f s and %.1f s", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Crown of Dust", "seconds somebody has dust in his eyes", r.off.x, r.on.x);
		{ Yard y(Weapon::CrownOfDust); Scene(y, 0.45f); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 2); }
		{ Yard y(Weapon::CrownOfDust); Scene(y, 0.05f); CHECK(y.Offs() == 0); }                    // quickly thrown it is three fans
		StandIn w; w.Add("plate", {420.f, 0.f, 0.f}); { Yard y(Weapon::CrownOfDust); y.d.things = &w; y.d.hero.yaw = 0.f; y.Heavy(0.45f, 0.2f); CHECK(w.used.size() == 1 && y.Offs() == 1); }
	}
	{
		// One of them comes from behind. He has turned round before the blow falls, and the staff goes on turning.
		const auto Scene = [](Yard& y, float still) { const int a = y.Put(Foe::Halberdier, -240.f, 0.f, true, false, 900.f), b = y.Put(Foe::Halberdier, 260.f, 0.f, true, false, 900.f); y.Of(a).pinned = y.Of(b).pinned = 9.f; y.d.hero.yaw = 0.f; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(still); y.Strikes(a, 0.4f, SF_None, 30.f, 20.f); y.Run(0.6f); const float hurt = 100.f - y.d.hero.hp; y.in.guardHeld = false; y.Tick(); y.Light(1, 0.3f); return Vec2{hurt, std::min(y.Lost(a), y.Lost(b))}; };
		const auto r = Both<Vec2>(Weapon::Archwalker, [&](Yard& y) { return Scene(y, 0.5f); });
		CHECKM(r.on.x <= 0.f && r.off.x > 10.f && r.on.y > 15.f && r.off.y <= 0.f, "%.0f lost and %.0f dealt against %.0f and %.0f", static_cast<double>(r.on.x), static_cast<double>(r.on.y), static_cast<double>(r.off.x), static_cast<double>(r.off.y)); Say("Archwalker", "health a blow from behind costs on his guard", r.off.x, r.on.x);
		{ Yard y(Weapon::Archwalker); Scene(y, 0.5f); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Swung("arch_turn") == 1 && y.Best() == 1); }
		{ Yard y(Weapon::Archwalker); const int id = y.Put(Foe::Halberdier, 260.f, 0.f, true, false, 900.f); y.in.lock = id; y.Light(1, 0.3f); CHECK(y.Swung("arch_turn") == 0); }
		// On a beam it takes no time, and nothing pushes him off.
		struct Beam : FlatWorld { RayHit Ray(const Vec3& a, const Vec3& b) const override { RayHit h = FlatWorld::Ray(a, b); if (h.hit) { h.tags |= ST_Beam; } return h; } } beam;
		const auto Walk = [&](Yard& y) { y.d.Bind(&y.book, &beam); const int id = y.Put(Foe::Halberdier, 260.f, 0.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.d.hero.yaw = 0.f; y.Strikes(id, 0.4f, SF_None, 20.f, 20.f); y.Run(0.2f); y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.5f); y.in.guardHeld = false; return Dist2D(y.d.hero.pos, {}); };
		const auto k = Both<float>(Weapon::Archwalker, Walk); CHECKM(k.on < 1.f && k.off > 5.f, "%.0f cm against %.0f", static_cast<double>(k.on), static_cast<double>(k.off)); Say("Archwalker", "cm a blow moves him on a beam", k.off, k.on);
	}
	{
		// Down on the point, and away again.
		const auto Scene = [](Yard& y) { const int id = y.Put(Foe::Bulwark, 120.f, 0.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.in.lock = id; y.Learn(Ability::Rainfall); y.d.hero.pos.z = 420.f; y.Tick(); y.in.heavy = true; y.Tick(); y.Run(1.1f); return y.Far(id); };
		const auto r = Both<float>(Weapon::SkyMeasure, Scene);
		CHECKM(r.on > r.off + 250.f, "%.0f cm against %.0f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Sky Measure", "cm from the foe after the fall", r.off, r.on);
		{ Yard y(Weapon::SkyMeasure); Scene(y); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1); y.Light(1, 0.1f); CHECK(y.Swung("sky_return") == 1); }
		{ Yard y(Weapon::SkyMeasure); y.Jump(); y.Run(0.15f); y.in.heavy = true; y.Tick(); y.Run(1.f); CHECK(y.Offs() == 1 && y.d.hero.pos.x < -200.f); }       // from a jump, without having learnt anything
		{ Yard y(Weapon::SkyMeasure); y.Heavy(0.2f, 0.5f); CHECK(y.Offs() == 0); }
	}
	{
		// Through the floor.
		Land house; house.floor = true;
		const auto Scene = [&](Yard& y, bool storey) { const int id = y.Put(Foe::Watchman, 150.f, 60.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.Learn(Ability::Rainfall); if (storey) { y.d.Bind(&y.book, &house); } y.d.hero.pos = {0.f, 0.f, storey ? 401.f : 1.f}; y.vz = Tune().jumpSpeed; y.in.airborne = true; y.Tick(); y.in.heavy = true; y.Tick();
			for (int i = 0; i < 70; ++i) { y.Tick(); if (storey && y.d.hero.pos.z < 400.f) { y.d.hero.pos.z = 400.f; y.vz = 0.f; y.in.airborne = false; } } return y.Lost(id); };
		const auto r = Both<float>(Weapon::FallingSeal, [&](Yard& y) { return Scene(y, true); }), g = Both<float>(Weapon::FallingSeal, [&](Yard& y) { return Scene(y, false); });
		CHECKM(r.on > 15.f && r.off <= 0.f, "%.0f against %.0f", static_cast<double>(r.on), static_cast<double>(r.off)); Say("Falling Seal", "what a man one floor down loses", r.off, r.on);
		CHECKM(g.on > g.off + 8.f, "%.0f against %.0f", static_cast<double>(g.on), static_cast<double>(g.off)); Say("Falling Seal", "and one on the same floor", g.off, g.on);
		{ Yard y(Weapon::FallingSeal); Scene(y, true); CHECK(y.Beats(Beat::Ready) >= 1 && y.Offs() == 1 && y.Best() == 1); }
		{ Yard y(Weapon::FallingSeal); y.Heavy(0.2f, 0.5f); CHECK(y.Offs() == 0); }
	}
}
// ---- First modifiers that none of the scenes above can tell from none.
void Told(Weapon w, const char* what, float least, const std::function<float(Yard&)>& scene)
{
	float v[2] = {};
	for (const int m : {0, 1}) { Yard y(w); if (m) { Mastered(y, 1); } v[m] = scene(y); }
	CHECKM(v[1] > v[0] + least, "%s: %.2f with it, %.2f without", GetWeapon(w).mods[0].name, static_cast<double>(v[1]), static_cast<double>(v[0]));
	std::printf("  %-20s %-52s %8.1f  %8.1f\n", GetWeapon(w).mods[0].name, what, static_cast<double>(v[0]), static_cast<double>(v[1]));
	gTold[static_cast<int>(w)] = gTold[static_cast<int>(w)] || v[1] > v[0] + least;
}
void ToldOne()
{
	Told(Weapon::TenNails, "s he still staggers, one second after the fifth", 0.3f, [](Yard& y) { const int id = y.Put(Foe::Halberdier, 130.f, 0.f, true, false, 900.f); y.in.lock = id; for (int i = 0; i < 5; ++i) { if (i % 2) { y.Heavy(0.f, 0.f); } else { y.Light(1); } y.Run(0.1f); } y.Run(1.f); const Fighter& f = y.Of(id); return f.act == Act::Stagger || Down(f) ? f.hold - f.t : 0.f; });
}
void ToldTwo()
{
	Told(Weapon::SoundingLead, "s the return can be held", 0.6f, [](Yard& y) { float held = 0.f; y.in.heavy = y.in.heavyHeld = true; y.Run(0.1f); y.in.heavyHeld = false; y.Tick(); y.Run(0.45f); y.in.heavy = y.in.heavyHeld = true; for (int i = 0; i < 400 && y.d.hero.act == Act::Attack; ++i) { y.Tick(); held += 1.f / 60.f; } return held; });
	Told(Weapon::Clinker, "what the blast costs a man further off", 10.f, [](Yard& y) { const int a = y.Put(Foe::Bulwark, 170.f, 0.f, true, false, 2000.f), b = y.Put(Foe::Watchman, 200.f, 350.f, true, false, 900.f); y.Of(b).pinned = 99.f; y.in.lock = a; for (int i = 0; i < 6; ++i) { y.Light(1, i % 3 == 2 ? 0.7f : 0.f); } y.Run(0.8f); y.whole[b] = y.Of(b).hp; y.Heavy(0.2f, 0.15f); return y.Lost(b); });
	const float lash = GetWeapon(Weapon::FurnaceTongue).light[1].strikes[0].reach;
	Told(Weapon::FurnaceTongue, "what the long sweep costs a man further off", 5.f, [lash](Yard& y) { const int a = y.Put(Foe::Watchman, 260.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, lash * 1.95f * 0.83f, lash * 1.95f * 0.56f, true, false, 900.f); y.Of(a).pinned = y.Of(b).pinned = 9.f; y.Of(a).burn = 5.f; y.in.lock = a; y.Light(2, 0.f); y.Run(0.1f); return y.Lost(b); });
	Told(Weapon::TongsOfMercy, "his health after a snuffed bolt", 5.f, [](Yard& y) { y.d.hero.hp = 50.f; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Shoots({900.f, 0.f, 0.f}, -1, SF_Fire | SF_Unblockable, 1500.f, 14.f); y.Run(1.f); y.in.guardHeld = false; return y.d.hero.hp; });
	Told(Weapon::FlintChorus, "likenesses 9 m away that go out", 0.5f, [](Yard& y) { const int a = y.Put(Foe::Copy, 640.f, 640.f); y.Of(a).pinned = 9.f; y.Heavy(0.2f, 0.2f); return y.Down(a) ? 1.f : 0.f; });
}
void ToldThree()
{
	Told(Weapon::ColdForged, "what 0.8 s of guard in the snow is worth", 10.f, [](Yard& y) { const int a = y.Put(Foe::Watchman, 200.f, 0.f, true, false, 900.f), b = y.Put(Foe::Watchman, 240.f, 260.f, true, false, 900.f); y.Of(a).pinned = y.Of(b).pinned = 99.f; y.d.freezing = true; y.in.lock = a; y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.8f); y.in.guardHeld = false; y.Tick(); y.Light(1, 0.4f); return y.Lost(a) + y.Lost(b); });
	Land slope; slope.height = [](const Vec3& p) { return -0.35f * p.y; };
	Told(Weapon::QuietSummit, "cm a man flies down the slope", 100.f, [&slope](Yard& y) { const int id = y.Put(Foe::Watchman, 170.f, 0.f, true, false, 900.f); y.d.Bind(&y.book, &slope); y.Parry(id, SF_None, 0.05f); const Vec3 was = y.Of(id).pos; y.Light(1, 0.f); y.Run(0.6f); return Dist2D(y.Of(id).pos, was); });
	Told(Weapon::KiteTail, "a falling cut on a man nine metres away", 15.f, [](Yard& y) { const int id = y.Put(Foe::Watchman, 900.f, 0.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.in.lock = id; y.d.hero.pos.z = 520.f; y.vz = 0.f; y.Run(0.05f); y.in.heavy = true; y.Tick(); y.Run(1.2f); return y.Lost(id); });
	Told(Weapon::WinchKey, "s without a weapon, at the end of the longer key", 1.f, [](Yard& y) { const int id = y.Put(Foe::Halberdier, -465.f, 60.f, true, false, 900.f); y.Of(id).pinned = 9.f; y.Strikes(id, 1.4f); y.Heavy(0.05f, 0.f); return y.Of(id).unarmed; });
}

// ---- What it comes to in a minute.
/**
 * Sixty seconds with one foe who never dies. Every four seconds he strikes, in turn with a wide cut and with a charge, and gives notice
 * of it. The plain way to fight him is light, light, heavy, and a parry when he comes. Every weapon has its own way besides.
 */
struct Minute : Yard
{
	int foe = -1, blows = 0;
	float t = 0.f, wait = 2.f;
	bool lean = false, learned = false;
	Minute(Weapon w, int who, bool falls) : Yard(w)
	{
		learned = falls; if (falls) { Learn(Ability::Rainfall); }
		foe = who == 0 ? Put(Foe::Watchman, 170.f) : who == 1 ? Put(Foe::Bulwark, 190.f) : Guardian(*this, 260.f);
		Of(foe).hp = Of(foe).maxHp = 1.0e6f; whole[foe] = 1.0e6f; in.lock = foe;
	}
	Fighter& F() { return Of(foe); }
	bool Over() const { return t >= 60.f; }
	void Step()
	{
		if (Over()) { in.light = in.heavy = in.guard = in.dodge = false; return; }
		Fighter& f = F();
		wait -= 1.f / 60.f; t += 1.f / 60.f;
		if (wait <= 0.f && f.act == Act::Free) { wait = 4.f; const bool runs = ++blows % 2 == 0; Strikes(foe, 0.95f, runs ? SF_Heavy : SF_None, 20.f, 20.f, runs ? 300.f : 60.f); if (runs) { moves.back()->clip = Clip::Charge; } else { moves.back()->strikes[0] = ArcOf(0.95f, 1.03f, 70.f, -70.f, 300.f, 20.f, 20.f, SF_None, 120.f); } if (moves.size() > 4) { moves.erase(moves.begin()); } }
		d.hero.hp = 100.f; d.hero.guard = std::max(d.hero.guard, 40.f);
		if (log.size() > 4000) { log.clear(); }
		in.lock = foe; Tick();
	}
	void For(float s) { for (float k = 0.f; k < s && !Over(); k += 1.f / 60.f) { Step(); } }
	/** Seconds until his blow falls, or 9. */
	float Coming() { const Fighter& f = F(); return f.act == Act::Attack && f.mv && std::string(f.mv->id) == "test" && f.t < f.mv->FirstHit() ? f.mv->FirstHit() - f.t : 9.f; }
	bool Runs() { return Coming() < 9.f && F().mv->clip == Clip::Charge; }
	bool Can() const { const Hero& h = d.hero; return h.act == Act::Free || h.act == Act::Guard || (h.act == Act::Attack && h.mv && h.t >= h.mv->chainAt); }
	void Until() { for (int i = 0; i < 200 && !Can() && !Over(); ++i) { Step(); } }
	/** Closer, when he has been pushed away. */
	void Near() { for (int i = 0; i < 90 && !Over() && d.hero.act == Act::Free && Far(foe) > F().radius + d.hero.radius + 90.f; ++i) { in.move = Norm(Flat(F().pos - d.hero.pos)); Step(); } in.move = {}; }
	void L() { if (Coming() < 0.45f) { Answer(); } Until(); Near(); in.light = true; Step(); Until(); }
	void H(float held = 0.f) { if (Coming() < 0.55f + held) { Answer(); } Until(); Near(); in.heavy = in.heavyHeld = true; Step(); for (float k = 0.f; k < held && !Over(); k += 1.f / 60.f) { Step(); } in.heavyHeld = false; Step(); Until(); }
	void Side(const Vec3& way, float after) { Until(); in.move = way; in.dodge = true; Step(); in.move = {}; For(after); }
	/** Out of the way of the blow at the last moment. */
	void Aside(const Vec3& way) { while (Coming() < 9.f && Coming() > 0.12f && !Over()) { Step(); } Side(way, 0.24f); }
	Vec3 To() { return Norm(Flat(F().pos - d.hero.pos)); }
	/** A parry when it falls, or `early` seconds of guard before it. */
	void Up(float early) { while (Coming() < 9.f && Coming() > early && !Over()) { Step(); } in.guard = in.guardHeld = true; Step(); while (Coming() < 9.f && !Over()) { Step(); } For(0.06f); in.guardHeld = false; Step(); Until(); }
	std::function<void()> answer;
	bool busy = false;
	void Answer() { if (busy) { return; } busy = true; if (answer) { answer(); } else { Up(0.08f); } busy = false; }
	void Plain() { L(); L(); H(); }
	/** Up, and down with everything. */
	void Fall() { if (Coming() < 1.2f) { Answer(); } Until(); Near(); if (d.hero.act == Act::Attack) { while (d.hero.act == Act::Attack && !Over()) { Step(); } } Jump(); Step(); For(0.14f); in.heavy = true; Step(); for (int i = 0; i < 90 && !Over() && (in.airborne || d.hero.act == Act::Charge); ++i) { Step(); } if (lean) { in.move = To(); } Until(); in.move = {}; }
};
using Way = void (*)(Minute&);
/** How somebody fights who knows what the weapon does. */
Way WellUsed(Weapon w)
{
	switch (w)
	{
	case Weapon::DockhandsFriend: return [](Minute& m) { m.in.crouched = true; m.Plain(); };
	case Weapon::CustomsBlade: case Weapon::Hearthguard: return [](Minute& m) { m.answer = [&m] { m.Up(0.35f); m.L(); }; m.Plain(); };
	case Weapon::LionsAnswer: return [](Minute& m) { m.answer = [&m] { if (!m.Runs()) { m.Up(0.08f); return; } m.Until(); m.in.heavy = m.in.heavyHeld = true; m.Step(); m.in.heavyHeld = false; m.Step(); m.Until(); m.in.guard = m.in.guardHeld = true; m.Step(); m.For(0.9f); m.in.guardHeld = false; m.Step(); m.Until(); }; m.Plain(); };
	case Weapon::WatchmansRest: return [](Minute& m) { m.answer = [&m] { m.Up(0.95f); }; m.Plain(); };
	case Weapon::TenNails: return [](Minute& m) { m.L(); m.H(); m.L(); m.H(); m.L(); };
	case Weapon::Saprunner: return [](Minute& m) { m.answer = [&m] { if (m.Runs()) { m.Up(0.08f); return; } while (m.Coming() > 0.25f && m.Coming() < 9.f && !m.Over()) { m.Step(); } m.Side(m.To(), 0.42f); }; m.Plain(); };
	case Weapon::ForkedPath: return [](Minute& m) { m.answer = [&m] { m.Aside(YawRight(m.d.hero.yaw) * (m.blows % 2 ? 1.f : -1.f)); m.L(); }; m.Plain(); };
	case Weapon::TimberDebt: return [](Minute& m) { m.H(0.1f); if (m.Mem().armed > 0.f) { m.L(); } };
	case Weapon::RootAndBranch: return [](Minute& m) { m.Plain(); if (m.Mem().armed > 0.f) { m.in.move = YawRight(m.d.hero.yaw); m.in.dodge = true; m.Step(); m.in.move = {}; m.Until(); } };
	case Weapon::TarHeel: case Weapon::CrabClaws: case Weapon::FoundryBell: return [](Minute& m) { if (m.Mem().clock[0] <= 0.f) { m.For(0.2f); m.H(0.05f); } m.Plain(); };
	case Weapon::SoundingLead: return [](Minute& m) { m.L(); m.L(); if (m.Coming() < 1.2f) { m.Answer(); } m.Until(); m.in.heavy = true; m.Step(); while (m.d.hero.act == Act::Attack && m.d.hero.t < m.d.hero.mv->strikes[0].t1 && !m.Over()) { m.Step(); } m.in.heavy = m.in.heavyHeld = true; m.For(0.5f); m.in.heavyHeld = false; m.Step(); m.Until(); };
	case Weapon::SeaWall: return [](Minute& m) { if (m.Mem().clock[0] <= 0.f && m.Coming() > 2.f) { m.Until(); m.in.guard = m.in.guardHeld = true; for (int i = 0; i < 40 && m.Mem().clock[0] <= 0.f && !m.Over(); ++i) { m.in.move = m.To(); m.Step(); } m.in.guardHeld = false; m.in.move = {}; m.Step(); } m.Plain(); };
	case Weapon::SlagSplitter: return [](Minute& m) { m.H(0.78f); m.L(); m.L(); };
	case Weapon::SmokeNeedle: return [](Minute& m) { m.answer = [&m] { m.Aside(m.To() * -1.f); m.H(0.f); }; m.Plain(); };
	case Weapon::Crustbreaker: return [](Minute& m) { m.Plain(); if (m.Mem().armed > 0.f) { m.in.dodge = true; m.Step(); m.For(0.35f); m.L(); } };
	case Weapon::WhiteHare: return [](Minute& m) { m.d.freezing = true; m.answer = [&m] { m.Aside(m.To() * -1.f); m.in.light = true; m.Step(); m.For(0.1f); m.Until(); }; m.Plain(); };
	case Weapon::ColdForged: return [](Minute& m) { m.d.freezing = true; if (m.Mem().step != 1) { m.Until(); m.in.guard = m.in.guardHeld = true; for (int i = 0; i < 90 && m.Mem().step != 1 && !m.Over(); ++i) { m.Step(); } m.in.guardHeld = false; m.Step(); } m.Plain(); };
	case Weapon::QuietSummit: return [](Minute& m) { m.answer = [&m] { m.Up(0.08f); m.L(); }; m.Plain(); };
	case Weapon::KiteTail: case Weapon::FallingSeal: return [](Minute& m) { m.Fall(); m.L(); m.L(); };
	// Every second time he leans against the spring and stays, and always when he can fall with all his weight.
	case Weapon::SkyMeasure: return [](Minute& m) { m.lean = m.learned || !m.lean; m.Fall(); m.L(); m.L(); };
	case Weapon::WinchKey: return [](Minute& m) { m.answer = [&m] { m.For(0.1f); m.busy = false; const float left = m.Coming(); m.busy = true; if (left > 0.5f) { m.H(0.f); } else { m.Up(0.08f); } }; m.Plain(); };
	case Weapon::DriftGate: return [](Minute& m) { m.d.freezing = true; m.answer = [&m] { if (m.Runs() && m.Coming() > 0.5f) { m.H(0.f); } else { m.Up(0.08f); } }; m.Plain(); };
	case Weapon::CrownOfDust: return [](Minute& m) { if (m.Mem().clock[0] <= 0.f) { m.H(0.32f); } m.Plain(); };
	case Weapon::LostVerse: case Weapon::FlintChorus: return [](Minute& m) { if (m.Mem().clock[0] <= 0.f) { m.For(0.1f); m.H(0.05f); } m.Plain(); };
	case Weapon::Archwalker: return [](Minute& m) { m.answer = [&m] { m.Up(0.45f); m.L(); }; m.Plain(); };
	default: return [](Minute& m) { m.Plain(); };
	}
}
float InAMinute(Weapon w, int who, Way way, bool falls = false) { Minute m(w, who, falls); while (!m.Over()) { way(m); } return m.Lost(m.foe); }
void Balance()
{
	Tune().riposteReach = 0.f;     // every weapon has the same riposte. Here it is only about what each does for itself.
	const Way plain = [](Minute& m) { m.Plain(); };
	std::printf("\n  %-18s %-13s   %-24s   %-24s   %-24s\n  %-18s %-13s", "Damage in a minute", "family", "a guard", "an elite", "a guardian", "", "");
	for (int k = 0; k < 3; ++k) { std::printf("   %5s %5s %5s %5s ", "base", "art", "best", "share"); }
	std::printf("\n");
	const auto Row = [&](Weapon w, bool falls)
	{
		int members = 0;
		for (int i = 0; i < kWeapons; ++i) { members += std::string(GetArm(static_cast<Weapon>(i)).family) == GetArm(w).family ? 1 : 0; }
		std::string line, bad;
		for (int who = 0; who < 3; ++who)
		{
			// Without the art he fights as well as the moves allow, also in the way that somebody with the art has found out. That is what the
			// others of the family do in a minute as long as they have none.
			const auto Best = [&](float& own) { own = InAMinute(w, who, WellUsed(w), falls); return std::max(own, InAMinute(w, who, plain, falls)); };
			float base = 0.f, own = 0.f;
			{ const Mute quiet(w); base = Best(own); }
			const float best = Best(own), family = (base * static_cast<float>(members - 1) + best) / static_cast<float>(members), share = best / std::max(1.f, family), alone = best / std::max(1.f, base);
			char s[64]; std::snprintf(s, sizeof(s), "   %5.0f %5.0f %5.0f %5.2f%s", static_cast<double>(base), static_cast<double>(own), static_cast<double>(best), static_cast<double>(alone), alone < 0.8f || alone > 1.25f ? "!" : " "); line += s;
			CHECKM(share > 0.8f && share < 1.25f && alone > 0.8f && alone < 1.25f, "%s does %.2f of its family against %s", GetArm(w).name, static_cast<double>(alone), who == 0 ? "a guard" : who == 1 ? "an elite" : "a guardian");
		}
		std::printf("  %-18s %-13s%s%s\n", GetArm(w).name, GetArm(w).family, line.c_str(), falls ? "  with Rainfall" : "");
	};
	for (const Weapon w : OnShelf(Shelf::First)) { Row(w, false); }
	// Three of them live from the falling cut. Whoever has learned Rainfall falls harder, with any weapon.
	for (const Weapon w : {Weapon::KiteTail, Weapon::SkyMeasure, Weapon::FallingSeal}) { Row(w, true); }
}
} // namespace

int main(int argc, char** argv)
{
	const int part = argc > 1 ? std::atoi(argv[1]) : 0;
	std::printf("  %-20s %-52s %8s  %8s\n", "", "", "muted", "with it");
	if (part == 0 || part == 1) { Crownreach(); CedarVale(); ToldOne(); Modifiers(Weapon::DockhandsFriend, Weapon::RootAndBranch); }
	if (part == 0 || part == 2) { Harbor(); Ash(); ToldTwo(); Modifiers(Weapon::RustTide, Weapon::Redline); }
	if (part == 0 || part == 3) { Snow(); Court(); ToldThree(); Modifiers(Weapon::Crustbreaker, Weapon::FallingSeal); }
	if (part == 0 || part == 4) { Balance(); }
	return Done("arms_first");
}
