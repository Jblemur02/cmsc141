// The Stillwater: six blades, clubs and lights for grey canals, and a sling that throws the ferryman's money.
#include "ArmsSecond.h"

namespace ab
{
using namespace second;
namespace
{
// ---- Night Watch: plant a light that warns of approaching spirits while Ren fights ----

/** A heavy blow leaves the light where it came down. There is one, and it stands for twenty seconds. */
void WatchCut(MeleeCall& c)
{
	if (!c.heavy || c.plunge) { return; }
	c.Lift();
	GroundMark& g = c.Patch(Ahead(c, 60.f), 430.f * c.Mod(1.f), 20.f);
	g.shines = true; g.high = 260.f;
	c.Mem().at = g.a; c.Mem().step = 1;
	c.Arm(20.f);
}
/** Whatever has no body is seen and held in it for a moment. Anybody else who comes from behind is only named. */
void WatchCross(MeleeCall& c)
{
	Fighter& f = *c.foe;
	if (f.kind == Foe::Dummy || !c.Armed()) { return; }
	if (SignCall::Ghostly(f))
	{
		c.Reveal(f, 10.f); c.Mark(f, 6.f);
		c.Stagger(f, 1.2f, 0.f); c.Slow(f, 3.f);
		Holds(c, f.pos + Vec3(0.f, 0.f, 130.f), &f);
		return;
	}
	if (f.aware && std::fabs(Side(c, f.pos)) > 85.f) { c.Mark(f, 4.f); c.Play("bell", f.pos + Vec3(0.f, 0.f, 120.f), 1.9f); }
}
void WatchLook(Forge& f)
{
	// A watchman's staff: a square lamp under a little roof, and an iron foot to stand it up with.
	const float r = f.Reach();
	f.Pole(-70.f, r - 30.f, 2.1f, 3);
	f.Flat(f.wood, {{r - 31.f, 13.f}, {r - 27.f, 13.f}, {r - 27.f, -13.f}, {r - 31.f, -13.f}}, 9.f);
	f.Flat(Mat::PaperLit, {{r - 27.f, 9.f}, {r - 9.f, 9.f}, {r - 9.f, -9.f}, {r - 27.f, -9.f}}, 7.f);
	for (const float y : {-10.f, 0.f, 10.f}) { f.Flat(f.wood, {{r - 27.f, y + 1.f}, {r - 9.f, y + 1.f}, {r - 9.f, y - 1.f}, {r - 27.f, y - 1.f}}, 8.4f); }
	f.Flat(f.wood, {{r - 9.f, 18.f}, {r - 5.f, 15.f}, {r + 5.f, 0.f}, {r - 5.f, -15.f}, {r - 9.f, -18.f}}, 10.f);
	f.Head(HeadKind::Fork, -72.f, 9.f, -1.f);
	f.Streamer(r - 32.f, -10.f, 16.f, 5.f, f.trim);
}

// ---- Broken Yoke: a heavy attack breaks marked prisoner chains without harming captives ----

void YokeHold(MeleeCall& c)
{
	if (!c.heavy || c.Ren().act != Act::Charge) { return; }
	WorldThing chain;
	const Fighter* f = c.Nearest(c.Ren().pos, 330.f);
	if ((f && f->aware) || c.Ask("chains", Ahead(c, 140.f), 260.f, chain)) { c.Arm(0.25f); }
}
/** The strap, the belt, the sling of the shield: whatever ties a man to his weapon is cut first. */
void YokeHit(MeleeCall& c)
{
	Fighter& f = *c.foe;
	if (!c.heavy || c.plunge || c.killed || f.kind == Foe::Dummy) { return; }
	const float loose = 2.2f * c.Mod(1.f);
	if (SignCall::Shielded(f)) { c.Bare(f, loose); }
	if (SignCall::Movable(f)) { c.Disarm(f, loose); }
	else { c.Stagger(f, 0.f, 10.f); }
	Done(c, c.at, &f);
}
/** A captive is never hurt, and whoever this axe takes down in earnest is only set down. */
void YokeKill(MeleeCall& c)
{
	Fighter& f = *c.foe;
	if (!c.heavy || c.way != Way::None || f.IsBoss() || f.kind == Foe::Dummy || f.kind == Foe::Copy || SignCall::Ghostly(f)) { return; }
	f.asleep = f.keep = true;
	Done(c, c.at, &f);
}
void YokeCut(MeleeCall& c)
{
	WorldThing chain;
	if (!c.heavy || !c.Ask("chains", Ahead(c, 140.f), 260.f, chain) || !c.Use(chain, YawDir(c.Ren().yaw))) { return; }
	Done(c, chain.pos);
}
void YokeLook(Forge& f)
{
	// Half a yoke with a hole for the neck, an edge where the other half was, and a link nobody took off.
	const float r = f.Reach();
	f.Pole(-26.f, r - 10.f, 2.4f, 2);
	f.Flat(f.wood, {{r - 6.f, -4.f}, {r - 4.f, 8.f}, {r - 8.f, 14.f}, {r - 16.f, 12.f}, {r - 21.f, 16.f}, {r - 24.f, 14.f}, {r - 34.f, 10.f}, {r - 38.f, -4.f}}, 5.f);
	f.Flat(f.metal, {{r - 2.f, 3.f}, {r + 3.f, 13.f}, {r - 1.f, 25.f}, {r - 14.f, 31.f}, {r - 30.f, 27.f}, {r - 40.f, 14.f}, {r - 36.f, 4.f}, {r - 28.f, 10.f}, {r - 18.f, 14.f}, {r - 9.f, 10.f}}, 1.6f);
	f.Chain({r - 36.f, -5.f, 0.f}, {r - 56.f, -20.f, 0.f}, 5.f, 4.f);
	f.Hoop(f.metal, r - 2.f, -8.f, 5.f, 1.6f);
	f.Bands(-24.f, -8.f, 3, 2.9f, f.metal);
}

// ---- Bookbinder: a looping slash closes an enemy's open spellbook ----

/** Reading, chanting, or with an eye along a barrel: he is looking at something else than Ren. */
bool Reading(const Fighter& f) { return f.kind != Foe::Dummy && (Casting(f) || (SignCall::Shoots(f) && (SignCall::Winding(f) || f.act == Act::Reload))); }
void BinderTick(MeleeCall& c) { if (c.Nearest(c.Ren().pos, 640.f, Reading)) { c.Arm(0.15f); } }
void BinderSwing(MeleeCall& c)
{
	if (!c.Armed() || c.plunge || c.heavy) { return; }
	const Fighter* f = c.Nearest(c.Ren().pos, 640.f, Reading);
	if (!f || !c.Seen(*f)) { return; }
	const float force = c.def.light[1].strikes[0].damage, out = Dist2D(f->pos, c.Ren().pos) > 330.f ? 640.f : 380.f;
	Recast(*c.move, "binder_loop", Clip::SlashL, 0.62f, 0.46f, 60.f);
	c.move->strikes = {ArcOf(0.16f, 0.30f, 34.f, -34.f, out, force * 1.1f, 20.f, SF_None, 60.f)};
	c.Mem().foe = f->id;
	c.Ren().yaw = DirYaw(f->pos - c.Ren().pos);
}
/** The chain goes round it once and pulls tight. It takes him a while to find the page again. */
void BinderHit(MeleeCall& c)
{
	Fighter& f = *c.foe;
	if (!In(c, "binder_loop") || f.id != c.Mem().foe) { return; }
	c.Mem().foe = -1;
	if (!c.killed && !c.Disarm(f, c.Mod(5.f))) { c.Stagger(f, 0.f, 14.f); }
	Done(c, c.at, &f);
}
void BinderLook(Forge& f)
{
	// The blade is a book: two covers, the pages between them, a clasp, and the chain it was kept on.
	const float r = f.Reach();
	f.Grip(-10.f, 6.f, 1.6f);
	f.Chain({7.f, 0.f, 0.f}, {40.f, 0.f, 0.f}, 8.f, 4.f);
	f.Flat(Mat::PaperDim, {{42.f, 11.f}, {66.f, 13.f}, {66.f, -8.f}, {42.f, -9.f}}, 4.4f);
	for (const float s : {-1.f, 1.f}) { f.Flat(Mat::Leather, {{40.f, 13.f}, {69.f, 15.f}, {69.f, -10.f}, {40.f, -11.f}}, 1.2f, 3.4f * s); }
	f.Blade({68.f, r - 68.f, 9.f, 4.4f, 1.f, 1.f, 0.7f});
	f.Flat(f.metal, {{50.f, 17.f}, {56.f, 17.f}, {56.f, -13.f}, {50.f, -13.f}}, 5.f);
	f.Knob(f.trim, {53.f, 18.f, 0.f}, 2.4f);
}

// ---- Pale Margin: a last-moment sidestep records the attacker's next windup in ink ----

bool MarginDodge(MeleeCall& c) { c.Mem().step = c.side; return false; }
void MarginEvade(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.step == 0 || !c.foe || !c.foe->Alive() || c.foe->kind == Foe::Dummy) { return; }
	m.foe = c.foe->id; m.count = 0;
	c.Arm(c.Mod(8.f));
}
/** He begins to write the same line again. Ren has read it already, so to him it goes slowly. */
void MarginTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.Armed() || m.foe < 0) { return; }
	Fighter* f = c.duel.Find(m.foe);
	if (!f || !f->Alive()) { c.Fade(); return; }
	if (!SignCall::Winding(*f)) { if (m.count == 1) { m.count = 0; } return; }
	if (m.count == 1) { return; }
	m.count = 1;
	c.Mark(*f, f->mv->FirstHit() + 0.3f);
	c.Slow(*f, 1.2f);
	c.Play("mark", f->pos + Vec3(0.f, 0.f, 150.f), 0.8f);
	c.Line(f->pos, f->pos + YawDir(f->yaw) * 180.f, 26.f, f->mv->FirstHit()).high = 30.f;
}
void MarginStrike(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	m.value = 0.f;
	if (!c.Armed() || c.foe->id != m.foe || !SignCall::Winding(*c.foe)) { return; }
	m.value = 1.f;
	c.bare = true;                       // he knows where the shield is not
	c.blow->guard += Strong(*c.foe) ? 26.f : 22.f;
}
void MarginHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.value < 1.f || c.foe->id != m.foe) { return; }
	m.value = 0.f; m.foe = -1; m.count = 0;
	if (!c.killed && SignCall::Movable(*c.foe)) { c.Trip(*c.foe, 0.9f); }      // as good as a parry: he had answered before the question
	if (!c.killed) { c.foe->opened = c.duel.OpenSpan(*c.foe); }                // and so he stands open like one who was parried
	c.Lift();
	Done(c, c.at, c.foe);
}
void MarginLook(Forge& f)
{
	// White on the edge side, black on the back, and the line between them not quite straight.
	const float r = f.Reach();
	f.Grip(-22.f, 6.f, 1.7f);
	f.Guard(GuardKind::Cross, 8.f, 13.f);
	f.Blade({9.f, r - 9.f, 3.f, 3.4f, 1.6f, 0.f, 0.5f, Tip::Clip, false, 0, 0.f, 2.2f}, Mat::Porcelain);
	f.Blade({9.f, r - 20.f, 1.f, 2.4f, 0.6f, 1.2f, 0.7f, Tip::Point, false, 0, 0.f, -2.4f}, Mat::Ink);
	f.Streamer(9.f, -8.f, 18.f, 5.f, Mat::PaperDim);
	f.Knob(Mat::Ink, {-24.f, 0.f, 0.f}, 3.2f);
}

// ---- Debt Collector: bank a guarded hit, then cash it in against the attacker's posture ----

constexpr float kMostOwed = 90.f;
bool DebtBlock(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.foe) { return false; }
	if (!c.Armed() || m.foe != c.foe->id) { m.value = 0.f; }
	m.foe = c.foe->id;
	m.value = std::min(kMostOwed, m.value + std::max(12.f, c.blow->guard));
	c.Arm(8.f);
	return false;
}
/** One heavy blow, and he has all of it back at once. Whoever struck him is the one who pays. */
void DebtStrike(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	m.step = 0;
	if (!c.heavy || c.plunge || !c.Armed() || c.foe->id != m.foe) { return; }
	const float share = c.foe->IsBoss() ? 0.65f : c.foe->elite ? 0.8f : 1.1f;
	c.blow->guard += m.value * share * c.Mod(1.f);
	m.step = 1; m.value = 0.f; m.foe = -1;
}
void DebtHit(MeleeCall& c)
{
	if (c.Mem().step != 1) { return; }
	c.Mem().step = 0;
	c.Play("hit_coin", c.at, 0.8f);
	Done(c, c.at, c.foe);
}
void DebtLook(Forge& f)
{
	// A strongbox on a stick. The coins on the string are the ones already paid.
	const float r = f.Reach();
	f.Pole(-14.f, r - 26.f, 2.5f, 2);
	f.Grip(-14.f, 6.f, 2.6f);
	f.Flat(f.wood, {{r - 27.f, 15.f}, {r - 1.f, 15.f}, {r - 1.f, -12.f}, {r - 27.f, -12.f}}, 11.f);
	for (const float x : {r - 24.f, r - 6.f}) { f.Flat(f.metal, {{x, 16.f}, {x + 3.f, 16.f}, {x + 3.f, -13.f}, {x, -13.f}}, 12.f); }
	f.Dish(Mat::Gold, r - 14.f, 15.f, 5.f, 3.f, 2.f);
	f.Rope({r - 27.f, -8.f, 0.f}, {4.f, -4.f, 0.f}, 9.f, 0.7f);
	for (int i = 0; i < 4; ++i) { const float x = 12.f + 8.f * static_cast<float>(i); f.Hoop(Mat::Gold, x, -11.f - 1.5f * static_cast<float>(i & 1), 3.6f, 1.2f); }
}

// ---- Boatwright: sweep a small boat sideways while keeping the enemy in view ----

void WrightHold(MeleeCall& c)
{
	if (!c.heavy || c.Ren().act != Act::Charge) { return; }
	WorldThing boat;
	const Fighter* f = c.Nearest(c.Ren().pos, 340.f);
	if ((f && f->aware && SignCall::Movable(*f)) || c.Ask("raft", Ahead(c, 200.f), 420.f, boat)) { c.Arm(0.25f); }
}
/** To the side he leans to. Without a lean it goes where the oar goes. */
Vec3 WrightSide(const MeleeCall& c) { const Vec3 right = YawRight(c.Ren().yaw); return right * (Dot(c.in.move, right) > 0.15f ? 1.f : -1.f); }
void WrightHit(MeleeCall& c)
{
	Fighter& f = *c.foe;
	if (!c.heavy || c.plunge || c.killed || !In(c, c.def.heavy.id)) { return; }
	SignMemory& m = c.Mem();
	if (!SignCall::Movable(f)) { if (c.hits == 1) { c.Stagger(f, 0.f, 10.f); c.GuardFor(0.3f); Done(c, c.at, &f); } return; }
	f.push = {};
	m.dir = WrightSide(c);
	c.Push(f, m.dir * 0.96f + c.dir * 0.12f, 2300.f * c.Mod(1.f));
	c.Trip(f, 0.7f);
	m.foe = f.id; m.clock[0] = 0.45f;
	if (c.hits == 1) { Done(c, c.at, &f); }
}
/** A boat has a keel. Whoever stands where he is swept to goes down with him. */
void WrightTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (m.clock[0] <= 0.f || m.foe < 0) { m.foe = -1; return; }
	Fighter* f = c.duel.Find(m.foe);
	if (!f || !f->Alive()) { m.foe = -1; return; }
	Fighter* g = c.Nearest(f->pos, 60.f + f->radius, [](const Fighter& o) { return o.kind != Foe::Dummy; }, f->id);
	if (!g || Dot(g->pos - f->pos, m.dir) < 0.f) { return; }
	m.foe = -1;
	c.Hurt(*g, 12.f, 16.f, false); c.Hurt(*f, 12.f, 16.f, false);      // and that is where both of them stop
	if (g->Alive() && SignCall::Movable(*g)) { c.Trip(*g, 0.8f); }
	c.Play("react", Mix(f->pos, g->pos, 0.5f) + Vec3(0.f, 0.f, 90.f));
}
void WrightCut(MeleeCall& c)
{
	WorldThing boat;
	if (c.heavy && c.Ask("raft", Ahead(c, 200.f), 420.f, boat) && c.Use(boat, WrightSide(c))) { Done(c, boat.pos + Vec3(0.f, 0.f, 40.f)); }
}
void WrightLook(Forge& f)
{
	// Half oar, half boat hook, mended with copper, with a caulking iron through the loom.
	const float r = f.Reach();
	f.Pole(-66.f, r - 52.f, 2.6f, 1);
	f.Flat(f.wood, {{r - 56.f, 3.f}, {r - 44.f, 13.f}, {r - 6.f, 15.f}, {r, 11.f}, {r - 3.f, 2.f}, {r - 2.f, -4.f}, {r - 12.f, -5.f}, {r - 14.f, -10.f}, {r - 42.f, -7.f}, {r - 56.f, -3.f}}, 2.f);
	f.Flat(Mat::Bronze, {{r - 30.f, 14.6f}, {r - 23.f, 15.f}, {r - 23.f, -9.4f}, {r - 30.f, -9.f}}, 2.8f);
	f.Head(HeadKind::Hook, r - 56.f, 16.f);
	f.Spike(f.metal, {-40.f, -12.f, 0.f}, {-40.f, 12.f, 0.f}, 1.8f);
	f.Rope({r - 60.f, 0.f, 0.f}, {-38.f, 0.f, 0.f}, 14.f, 1.f);
	f.Pommel(-68.f, 4.f, HeadKind::Block);
}

// ---- Lost Fare: a chiming coin pulls an investigating patrol toward a second sound ----

/** The first coin makes them look. The second one, somewhere else, takes along everybody who is looking. */
void FareImpact(RangedCall& c)
{
	if (c.foe && !c.shot->lure) { return; }
	SignMemory& m = c.Mem();
	const Vec3 at = c.at + c.normal * 14.f;
	const float carry = c.Mod(1.f);
	int led = 0;
	if (c.Armed() && Dist2D(at, m.at) > 250.f)
	{
		for (Fighter& f : c.duel.foes)
		{
			const bool looks = f.mind == Mind::Curious || f.mind == Mind::Search;
			if (!f.Alive() || f.aware || !looks || f.act == Act::Dormant || f.kind == Foe::Dummy || Dist2D(f.pos, at) > 2600.f * carry || std::fabs(f.pos.z - at.z) > 900.f) { continue; }
			f.lead = f.goal = at; f.mind = Mind::Curious; f.mindT = 0.4f; f.idle = f.detour = f.stuck = 0.f;
			f.march = false;
			f.doubt = Clamp(f.doubt, 0.5f, 0.75f);
			++led;
		}
		if (led > 0) { c.GoOff(at); m.kept += led; c.Trial(m.kept); }
	}
	// In a fight it is only a coin that rings behind them. They do look round, once in a while.
	if (led == 0 && m.clock[0] <= 0.f)
	{
		bool fooled = false;
		for (Fighter& f : c.duel.foes) { if (f.Alive() && f.aware && !Strong(f) && f.kind != Foe::Dummy && f.act != Act::Dormant && Dist2D(f.pos, at) < 420.f * carry) { fooled = c.Daze(f, 0.9f) || fooled; } }
		if (fooled) { m.clock[0] = 5.f; c.GoOff(at); }
	}
	m.at = at;
	c.Arm(14.f);
}
void FareLook(Forge& f)
{
	// The family's sling, with a coin in the pouch and three more on the cord, each with a hole for the ferryman.
	f.Family();
	f.Hoop(Mat::Gold, 2.f, 0.f, 8.f, 3.f);
	for (int i = 0; i < 3; ++i) { f.Hoop(Mat::Gold, -13.f - 8.f * static_cast<float>(i), -8.f - 4.f * static_cast<float>(i), 4.6f, 1.6f); }
	f.Streamer(-14.f, 6.f, 22.f, 4.f, f.trim);
}
} // namespace

void ArmsStill(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::NightWatch);
		s.sign.cut = WatchCut; s.sign.cross = WatchCross;
		s.look = WatchLook;
		s.accent.own = true;
		s.accent.trail = {3.8f, 3.0f, 1.8f}; s.accent.broad = 0.58f; s.accent.linger = 0.36f; s.accent.shed = Shed::Embers;
		s.accent.impact[0] = {"hit_wood", 0.80f, 0.70f}; s.accent.impact[1] = {"hit_glass", 0.40f, 1.10f};
		s.accent.ready = {"clack", 0.45f, 0.75f}; s.accent.off = {"bell", 0.80f, 1.50f};
		s.accent.glow = {5.4f, 4.4f, 2.6f};
		s.accent.habit = {9.f, 2.2f, {0.f, 0.f, 10.f}, {10.f, -16.f, 0.f}, 1};
		s.accent.windup = {-4.f, -10.f, -6.f};
		s.trial.text = "Let the light name three spirits in one fight without being hurt"; s.trial.goal = 3; s.trial.finisher = "All Is Well";
		s.trial.mods[0] = {"Tall Flame", "The light reaches half as far again", ModEffect::Sign, 1.50f};
		s.trial.mods[1] = {"Second Bell", "Every spirit it names gives back 12 guard", ModEffect::SignGuard, 12.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::BrokenYoke);
		s.sign.hold = YokeHold; s.sign.hit = YokeHit; s.sign.kill = YokeKill; s.sign.cut = YokeCut; s.sign.asks = "chains";
		s.look = YokeLook;
		s.accent.own = true;
		s.accent.trail = {2.0f, 2.2f, 2.4f}; s.accent.broad = 0.60f; s.accent.linger = 0.14f; s.accent.shed = Shed::None;
		s.accent.impact[0] = {"hit_iron", 0.90f, 0.88f}; s.accent.impact[1] = {"clatter", 0.45f, 1.10f};
		s.accent.ready = {"cage", 0.40f, 0.85f}; s.accent.off = {"break", 0.65f, 1.35f};
		s.accent.habit = {8.f, 1.5f, {2.f, 0.f, -7.f}, {-16.f, 0.f, 12.f}, 2};
		s.accent.windup = {-12.f, -18.f, 4.f};
		s.trial.text = "Cut five foes loose from their weapons in one fight, unhurt"; s.trial.goal = 5; s.trial.finisher = "Off the Neck";
		s.trial.mods[0] = {"Clean Links", "What is cut loose stays loose half as long again", ModEffect::Sign, 1.50f};
		s.trial.mods[1] = {"Open Gate", "Every strap cut gives back 12 guard", ModEffect::SignGuard, 12.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::Bookbinder);
		s.sign.tick = BinderTick; s.sign.swing = BinderSwing; s.sign.hit = BinderHit;
		s.look = BinderLook;
		s.accent.own = true;
		s.accent.trail = {2.8f, 2.2f, 1.7f}; s.accent.broad = 0.32f; s.accent.linger = 0.26f; s.accent.shed = Shed::Ink;
		s.accent.impact[0] = {"hit_paper", 0.85f, 0.72f}; s.accent.impact[1] = {"hit_wire", 0.40f, 1.20f};
		s.accent.ready = {"slip", 0.45f, 0.85f}; s.accent.off = {"latch", 0.85f, 0.95f};
		s.accent.glow = {4.4f, 3.4f, 2.0f};
		s.accent.habit = {6.f, 1.4f, {4.f, 0.f, 5.f}, {20.f, 0.f, -45.f}, 1};
		s.accent.windup = {4.f, -24.f, -3.f};
		s.trial.text = "Close four spellbooks or gun locks in one fight, unhurt"; s.trial.goal = 4; s.trial.finisher = "Back Cover";
		s.trial.mods[0] = {"Double Stitch", "A closed book stays shut for 9 seconds", ModEffect::Sign, 9.f};
		s.trial.mods[1] = {"Marbled Page", "Every second closed book gives an echo charge", ModEffect::SignCharge, 2.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::PaleMargin);
		s.sign.dodge = MarginDodge; s.sign.evade = MarginEvade; s.sign.tick = MarginTick; s.sign.strike = MarginStrike; s.sign.hit = MarginHit;
		s.look = MarginLook;
		s.accent.own = true;
		s.accent.trail = {1.2f, 1.2f, 1.6f}; s.accent.broad = 0.28f; s.accent.linger = 0.52f; s.accent.shed = Shed::Ink;
		s.accent.impact[0] = {"hit_steel", 0.90f, 0.84f}; s.accent.impact[1] = {"hit_paper", 0.40f, 1.62f};
		s.accent.ready = {"slip", 0.50f, 1.10f}; s.accent.off = {"mark", 0.75f, 0.60f};
		s.accent.glow = {3.0f, 3.0f, 4.2f};
		s.accent.habit = {10.f, 2.0f, {2.f, 0.f, 8.f}, {35.f, 0.f, 0.f}, 1};
		s.accent.windup = {-4.f, 20.f, 0.f};
		s.trial.text = "Strike four foes in a windup he has written down, unhurt"; s.trial.goal = 4; s.trial.finisher = "Last Entry";
		s.trial.mods[0] = {"Iron Gall", "The entry stays readable for 16 seconds", ModEffect::Sign, 16.f};
		s.trial.mods[1] = {"Footnote", "Every second entry used gives an echo charge", ModEffect::SignCharge, 2.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::DebtCollector);
		s.sign.block = DebtBlock; s.sign.strike = DebtStrike; s.sign.hit = DebtHit;
		s.look = DebtLook;
		s.accent.own = true;
		s.accent.trail = {3.6f, 2.8f, 1.1f}; s.accent.broad = 0.46f; s.accent.linger = 0.12f; s.accent.shed = Shed::Glints;
		s.accent.impact[0] = {"hit_coin", 0.80f, 0.70f}; s.accent.impact[1] = {"hit_iron", 0.60f, 0.95f};
		s.accent.ready = {"hit_coin", 0.45f, 1.45f}; s.accent.off = {"owed", 0.85f, 0.90f};
		s.accent.glow = {5.4f, 4.0f, 1.2f};
		s.accent.habit = {5.f, 1.3f, {0.f, 0.f, 4.f}, {0.f, 0.f, 50.f}, 3};
		s.accent.windup = {-8.f, -12.f, 6.f};
		s.trial.text = "Hand four banked blows back in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "Paid in Full";
		s.trial.mods[0] = {"Late Fee", "Banked blows come back 40% heavier", ModEffect::Sign, 1.40f};
		s.trial.mods[1] = {"Small Change", "Every debt paid gives back 14 guard", ModEffect::SignGuard, 14.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::Boatwright);
		s.sign.hold = WrightHold; s.sign.hit = WrightHit; s.sign.tick = WrightTick; s.sign.cut = WrightCut; s.sign.asks = "raft";
		s.look = WrightLook;
		s.accent.own = true;
		s.accent.trail = {1.6f, 2.0f, 2.2f}; s.accent.broad = 0.82f; s.accent.linger = 0.24f; s.accent.shed = Shed::Drops;
		s.accent.impact[0] = {"hit_wood", 0.95f, 0.78f}; s.accent.impact[1] = {"hit_water", 0.45f, 0.80f};
		s.accent.ready = {"grip_low", 0.50f, 1.05f}; s.accent.off = {"slide", 0.75f, 0.85f};
		s.accent.glow = {2.4f, 3.2f, 3.6f};
		s.accent.habit = {7.f, 1.6f, {0.f, 5.f, 0.f}, {-20.f, 0.f, 0.f}, 2};
		s.accent.windup = {2.f, -32.f, 0.f};
		s.trial.text = "Sweep five foes aside in one fight without being hurt"; s.trial.goal = 5; s.trial.finisher = "Haul Out";
		s.trial.mods[0] = {"Long Loom", "The sweep carries half as far again", ModEffect::Sign, 1.50f};
		s.trial.mods[1] = {"Fresh Caulking", "Every sweep that moves somebody gives back 12 guard", ModEffect::SignGuard, 12.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::LostFare);
		s.shot.impact = FareImpact;
		s.look = FareLook;
		s.accent.own = true;
		s.accent.trail = {4.0f, 3.2f, 1.4f}; s.accent.broad = 0.11f; s.accent.linger = 0.30f; s.accent.shed = Shed::Glints;
		s.accent.impact[0] = {"hit_coin", 0.90f, 1.20f}; s.accent.impact[1] = {"hit_flint", 0.35f, 1.60f};
		s.accent.ready = {"hit_coin", 0.40f, 1.90f}; s.accent.off = {"whistle", 0.35f, 0.70f};
		s.accent.glow = {5.0f, 4.2f, 1.8f};
		s.accent.habit = {5.f, 1.2f, {0.f, 0.f, 6.f}, {0.f, 0.f, 360.f}, 1};
		s.accent.windup = {0.f, 6.f, 0.f};
		s.trial.text = "Lead five searching guards from one sound to another"; s.trial.goal = 5; s.trial.finisher = "Two for the Ferry";
		s.trial.mods[0] = {"Heavy Coin", "A chime carries half as far again", ModEffect::Sign, 1.50f};
		s.trial.mods[1] = {"Return Fare", "Every third guard's walk gives an echo charge", ModEffect::SignCharge, 3.f};
	}
}
} // namespace ab
