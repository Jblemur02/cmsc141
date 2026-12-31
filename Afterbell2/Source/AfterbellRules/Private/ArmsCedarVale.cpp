// Cedar Vale: a hatchet that knocks twice, a staff to vault with, daggers for a fork in the path, a flute, tines, an axe that does
// not stop, and a sickle on a chain.
#include "ArmsFirst.h"

namespace ab
{
namespace
{
// ---- Woodpecker: a second strike on the same shield forces its rim aside ----

/** The first knock finds the place, the second goes in there. A shield remembers it for as long as two breaths. */
void PeckHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (c.killed || !SignCall::Shielded(*c.foe) || c.foe->bare > 0.1f || c.foe->Open()) { return; }
	if (m.clock[0] <= 0.f || m.foe != c.foe->id) { m.foe = c.foe->id; m.clock[0] = 2.2f; c.Arm(2.2f); c.Play("knock", c.at, 1.25f); return; }
	m.clock[0] = 0.f; m.foe = -1;
	c.Bare(*c.foe, Pick(c, 1, 1.2f));
	// Behind a light shield the arm goes with it.
	if (SignCall::Movable(*c.foe)) { c.Disarm(*c.foe, 0.8f); }
	c.GoOff(c.at, c.foe); TrialRow(c, c.foe);
}
void PeckLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-12.f, 10.f, 1.6f);
	f.Pole(10.f, r - 6.f, 1.9f, 1);
	// Two bills, one over the other, and a crest of red feathers behind them.
	f.metal = Mat::Steel;
	f.Head(HeadKind::Pick, r - 9.f, 25.f);
	f.Head(HeadKind::Pick, r - 21.f, 17.f);
	f.Knob(f.trim, {r - 9.f, 0.f, 0.f}, 4.4f);
	for (int i = 0; i < 4; ++i) { const float x = r - 4.f - 5.f * static_cast<float>(i); f.Flat(Mat::ClothRed, {{x, -2.f}, {x - 4.f, -2.f}, {x - 13.f, -15.f + 2.f * static_cast<float>(i)}, {x - 6.f, -13.f + 2.f * static_cast<float>(i)}}, 0.4f); }
}

// ---- Saprunner: vault over a low sweep and land behind the attacker ----

/** A cut that goes all the way across can be jumped. A thrust and a hammer cannot. */
bool Sweeps(const Fighter& f)
{
	if (f.act != Act::Attack || !f.mv || f.t > f.mv->LastHit()) { return false; }
	for (const Strike& s : f.mv->strikes) { if ((s.flags & SF_Low) || s.shape == Shape::Ring || (s.shape == Shape::Arc && std::fabs(s.a1 - s.a0) >= 130.f)) { return true; } }
	return false;
}
Fighter* Sweeper(const MeleeCall& c)
{
	Fighter* f = c.Nearest(c.Ren().pos, 330.f, [](const Fighter& g) { return Sweeps(g) && g.t > g.mv->FirstHit() - 0.50f; });
	return f && OffFace(c, *f) < 80.f ? f : nullptr;
}
void SapTick(MeleeCall& c) { Gleam(c, !c.in.airborne && !c.in.mounted && (c.Ren().act == Act::Free || c.Ren().act == Act::Guard || c.Ren().act == Act::Attack) && Sweeper(c)); }
/** Towards him instead of away. The staff goes into the ground and he goes over it. */
bool SapDodge(MeleeCall& c)
{
	Fighter* f = Sweeper(c);
	if (!f || c.in.mounted || Dot(c.dir, Norm(Flat(f->pos - c.Ren().pos))) < 0.5f || !c.Round(*f, 180.f, 0.40f, 150.f)) { return false; }
	c.Grace(0.46f);
	c.Mem().foe = f->id; c.Mem().clock[0] = Pick(c, 1, 1.f);
	c.GoOff(c.Ren().pos, f); TrialRow(c, f);
	return true;
}
/** What he does first from behind there goes into the back of the knees. */
void SapHit(MeleeCall& c)
{
	if (c.killed || c.Mem().clock[0] <= 0.f || c.foe->id != c.Mem().foe || OffFace(c, *c.foe) < 80.f) { return; }
	c.Mem().clock[0] = 0.f;
	c.Trip(*c.foe, 0.9f);
}
void SapLook(Forge& f)
{
	const float r = f.Reach();
	// A young tree, never quite straight. It is still green at one end.
	Vec3 last{-r * 0.92f, 3.f, 0.f};
	for (int i = 1; i <= 14; ++i)
	{
		const float u = static_cast<float>(i) / 14.f;
		const Vec3 p{Lerp(-r * 0.92f, r * 0.90f, u), 3.f - 5.f * std::sin(u * 5.2f) + 4.f * u, 0.f};
		f.b.Tube(f.wood, last, p, 2.5f - 0.7f * u, 2.45f - 0.7f * u, 9, false, i == 14);
		last = p;
	}
	f.Bands(-14.f, 14.f, 3, 3.f, f.wrap);
	for (int i = 0; i < 5; ++i)
	{
		const float x = r * 0.46f + 10.f * static_cast<float>(i), d = i % 2 ? -1.f : 1.f;
		const float u = (x / r + 0.92f) / 1.82f, y = 3.f - 5.f * std::sin(u * 5.2f) + 4.f * u;       // on the bark, not beside it
		f.Place([](Forge& p) { p.b.Tube(p.wood, {0.f, 0.f, 0.f}, {8.f, 0.f, 0.f}, 0.9f, 0.6f, 6, false, false); p.Flat(Mat::StoneMoss, {{6.f, 0.f}, {11.f, 3.4f}, {18.f, 3.f}, {25.f, 0.f}, {18.f, -3.f}, {11.f, -3.4f}}, 0.4f); }, x, y, d * 48.f);
	}
	f.Spike(f.wood, {r * 0.20f, 1.f, 0.f}, {r * 0.34f, -13.f, 0.f}, 1.4f);
	f.Knob(Mat::Gold, {r * 0.20f, 3.f, 0.f}, 2.2f);
}

// ---- Forked Path: a left dodge primes a low cut, a right dodge a rising cut ----

bool ForkDodge(MeleeCall& c)
{
	if (c.side != 0) { c.Mem().step = c.side < 0 ? 1 : 2; c.Fade(); c.Arm(Pick(c, 1, 1.1f)); }
	return false;
}
void ForkSwing(MeleeCall& c)
{
	if (!c.Armed() || c.heavy || c.plunge || c.mounted) { return; }
	const bool low = c.Mem().step == 1;
	Spend(c);
	Move& m = *c.move;
	const float reach = c.def.light[0].strikes[0].reach * 1.18f, bite = c.def.light[2].strikes[0].damage * 1.35f;
	m.id = low ? "forked_low" : "forked_rise"; m.clip = low ? Clip::SlashDown : Clip::SlashUp; m.total = 0.56f; m.chainAt = 0.34f; m.cancelAt = 0.30f; m.lunge = 150.f;
	m.strikes = {low ? ArcOf(0.11f, 0.22f, -85.f, 60.f, reach, bite, 12.f, SF_Low, 20.f) : ArcOf(0.11f, 0.22f, 40.f, -40.f, reach, bite, 18.f, SF_Launch, 30.f)};
}
/** The left way holds his feet, the right way takes them off the ground. */
void ForkHit(MeleeCall& c)
{
	const bool low = In(c, "forked_low");
	if (!low && !In(c, "forked_rise")) { return; }
	if (!c.killed)
	{
		if (low) { c.Pin(*c.foe, 1.6f); c.Slow(*c.foe, 3.f); }
		else if (!SignCall::Movable(*c.foe) || !c.foe->light) { c.Stagger(*c.foe, 0.6f, 10.f); }
	}
	if (c.hits != 1) { return; }
	c.GoOff(c.at, c.foe);
	// The trial asks for both ways in turn.
	SignMemory& m = c.Mem();
	if (m.count != (low ? 1 : 2)) { m.count = low ? 1 : 2; TrialRow(c, c.foe); }
}
void ForkLook(Forge& f)
{
	const float r = f.Reach();
	f.Grip(-9.f, 5.f, 1.3f);
	f.Guard(GuardKind::Knot, 5.f, 3.4f);
	// One tang, two blades: the longer bends to the edge, the shorter away from it.
	Edge a; a.from = 6.f; a.length = r - 4.f; a.bend = -8.f; a.wide = 1.8f; a.end = 1.5f;
	Edge b; b.from = 6.f; b.length = r - 14.f; b.bend = 13.f; b.wide = 1.6f; b.end = 1.3f; b.side = -1.f;
	f.Blade(a); f.Blade(b);
	f.Knob(f.trim, {-10.f, 0.f, 0.f}, 2.2f);
	f.Tassel(-10.f, 11.f, Mat::StoneMoss);
}

// ---- Pilgrim's Reed: a held guard emits a note that reveals approaching spirits ----

bool Unseen(const Fighter& f) { return SignCall::Ghostly(f) && f.reveal <= 0.5f; }
bool Sings(const Fighter& f) { return f.kind == Foe::Chanter; }
/** The breath goes along the blade while he stands behind it. */
void ReedTick(MeleeCall& c)
{
	Hero& h = c.Ren();
	SignMemory& m = c.Mem();
	if (h.act != Act::Guard) { m.value = 0.f; return; }
	Fighter* ghost = c.Nearest(h.pos, 2200.f, Unseen);
	const bool some = ghost || c.Nearest(h.pos, 1600.f, Sings);
	m.value += c.dt;
	if (m.value < 0.65f) { Gleam(c, some); return; }
	m.value = -1.6f;                         // while he holds it, it comes again
	m.clock[0] = 1.8f;
	c.Play("whistle", h.pos + Vec3(0.f, 0.f, 130.f), 0.8f);
	int found = 0;
	for (Fighter& f : c.duel.foes)
	{
		if (!f.Alive() || !SignCall::Ghostly(f) || Dist(f.pos, h.pos) > 2200.f) { continue; }
		found += Unseen(f) ? 1 : 0;
		c.Reveal(f, Pick(c, 1, 8.f));
		// Known by name it does not come on so fast.
		if (Dist(f.pos, h.pos) < 1000.f) { c.Slow(f, 2.5f); }
	}
	if (found > 0) { c.GoOff(h.pos + YawDir(h.yaw) * 60.f + Vec3(0.f, 0.f, 130.f), ghost); TrialEver(c, ghost, found); }
}
/** For as long as the note hangs in the air, a chant that comes near is only noise. */
bool ReedIncoming(MeleeCall& c)
{
	if (!c.shot->spirit || c.Mem().clock[0] <= 0.f || c.Ren().act != Act::Guard) { return false; }
	c.GoOff(c.at, c.foe);
	return true;
}
void ReedLook(Forge& f)
{
	const float r = f.Reach();
	// Five reeds side by side, each a little shorter, and one of them has an edge.
	f.Grip(-10.f, 5.f, 1.7f);
	for (int i = 0; i < 4; ++i)
	{
		const float y = -3.2f - 3.7f * static_cast<float>(i), end = r - 30.f - 11.f * static_cast<float>(i);
		f.b.Tube(f.wood, {7.f + 2.f * static_cast<float>(i), y, 0.f}, {end, y, 0.f}, 1.95f, 1.95f, 10, false, true);
		f.Knob(Mat::Ink, {end, y, 0.f}, 1.2f);
	}
	for (const float x : {12.f, 30.f}) { f.Flat(f.wrap, {{x, 1.f}, {x + 4.f, 1.f}, {x + 4.f, -17.f}, {x, -17.f}}, 2.3f); }
	Edge e; e.from = 4.f; e.length = r - 4.f; e.wide = 1.8f; e.end = 1.6f; e.side = 1.f; e.tip = Tip::Clip;
	f.metal = Mat::Steel; f.Blade(e);
	f.Tassel(-9.f, 14.f, Mat::ClothCream);
}

// ---- Velvet Antler: catch a light weapon between the tines and redirect its owner ----

bool LightBlow(const Fighter& f)
{
	if (f.act != Act::Attack || !f.mv || !SignCall::Movable(f)) { return false; }
	for (const Strike& s : f.mv->strikes) { if ((s.flags & (SF_Heavy | SF_Unblockable)) || s.shape == Shape::Shot) { return false; } }
	return true;
}
void AntlerTick(MeleeCall& c)
{
	const Fighter* f = c.Nearest(c.Ren().pos, 300.f, [](const Fighter& g) { return LightBlow(g) && SignCall::Winding(g) && g.t > g.mv->FirstHit() - 0.35f; });
	Gleam(c, f && OffAim(c, f->pos) < 70.f && c.Ren().act != Act::Dodge && c.Ren().act != Act::Roll);
}
/** A turn of the wrists, and he runs on where Ren points: with the stick, or past his right shoulder. */
void Redirect(MeleeCall& c, Fighter& f)
{
	const Vec3 way = Len2D(c.in.move) > 0.4f ? Norm(Flat(c.in.move)) : YawRight(c.Ren().yaw);
	const bool goes = c.Push(f, way, 1700.f);
	if (!Took(f, goes)) { return; }
	if (goes) { f.yaw = DirYaw(way); c.Trip(f, 1.2f); }
	c.GoOff(f.pos + Vec3(0.f, 0.f, 120.f), &f); TrialRow(c, &f);
	// Whoever stands there goes down with him.
	if (goes) { c.Ring(f.pos + way * 230.f, nullptr, 0.26f, 125.f, Pick(c, 1, 12.f), 20.f, "antler"); }
}
void AntlerParry(MeleeCall& c) { if (c.foe && !c.shot && !(c.blow->flags & (SF_Heavy | SF_Unblockable))) { Redirect(c, *c.foe); } }
/** A heavy thrust into his cut catches it as well. */
void AntlerClash(MeleeCall& c) { if (c.heavy && !c.plunge && LightBlow(*c.foe)) { Redirect(c, *c.foe); } }
void AntlerLook(Forge& f)
{
	const float r = f.Reach(), x = r - 44.f;
	f.Pole(-88.f, x, 2.1f, 2);
	f.metal = f.back;
	// A stag's crown, not a fisherman's fork: the beams spread and carry their tines forward.
	for (const float d : {-1.f, 1.f})
	{
		Vec3 last{x - 4.f, 0.f, 0.f};
		for (int i = 1; i <= 9; ++i)
		{
			const float u = static_cast<float>(i) / 9.f;
			const Vec3 p{x - 4.f + 44.f * u, d * (24.f * std::sin(u * 1.9f)), 0.f};
			f.b.Tube(f.back, last, p, 2.3f - 1.2f * u, 2.25f - 1.25f * u, 8, false, i == 9);
			if (i == 3 || i == 6) { f.Spike(f.back, p, p + Vec3(15.f, -d * 7.f, 0.f), 1.4f); }
			if (i == 5) { f.Spike(f.back, p, p + Vec3(4.f, d * 13.f, 0.f), 1.3f); }
			last = p;
		}
	}
	f.Spike(f.back, {x, 0.f, 0.f}, {r, 0.f, 0.f}, 2.f);
	f.Knob(Mat::Leather, {x - 4.f, 0.f, 0.f}, 4.6f);
	f.Streamer(x - 12.f, -2.f, 20.f, 3.f, Mat::Leather);
}

// ---- Timber Debt: an overhead chop through a wooden barrier retains its momentum ----

bool Downward(const Move& m) { return m.clip == Clip::HeavyDown || m.clip == Clip::Overhead || m.clip == Clip::SlashDown; }
void DebtHit(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.heavy || c.plunge || !c.Ren().mv) { return; }
	const bool carried = In(c, "timber_carry");
	if (!carried && !Downward(*c.Ren().mv)) { return; }
	// 1 is a man, 2 a man with a shield, 3 one who is no longer in the way.
	const int now = c.killed || c.broke ? 3 : SignCall::Shielded(*c.foe) ? 2 : 1;
	if (carried && now != 3) { return; }
	m.step = std::max(m.step, now); m.foe = c.foe->id; m.value = c.blow->damage * c.power;
}
/** Behind a shield, a barrier or a first man there is somebody else, and the axe has not noticed the difference. */
void DebtCut(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.heavy || c.plunge) { return; }
	const Vec3 ahead = c.Ren().pos + c.dir * 170.f;
	WorldThing t;
	if (Downward(*c.Ren().mv) && c.Ask("barrier", ahead, 170.f, t) && c.Use(t, c.dir)) { m.step = 3; m.foe = -1; m.value = c.Ren().mv->strikes.back().damage * c.power; }
	if (m.step == 0) { return; }
	const Fighter* next = nullptr;
	for (const Fighter& f : c.duel.foes) { if (f.Alive() && f.act != Act::Dormant && f.id != m.foe && Gap(c, f) < 420.f && OffAim(c, f.pos) < 70.f) { next = &f; } }
	if (m.step == 1 && !next) { m.step = 0; return; }
	c.Arm(1.1f);
	m.count = m.step; m.step = 0;
}
bool DebtPress(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.Armed() || (c.button != Button::Light && c.button != Button::Heavy) || c.in.airborne || c.in.mounted) { return false; }
	Move on = c.def.heavy;
	on.id = "timber_carry"; on.clip = Clip::Overhead; on.total = 0.86f; on.chainAt = 0.62f; on.cancelAt = 0.60f; on.lunge = 330.f;
	on.strikes = {DiscOf(0.20f, 0.31f, 150.f, 190.f, m.value * Pick(c, 1, 0.45f), 20.f, SF_Heavy, 200.f)};
	// He turns to the next one before he swings, unless there is only the shield.
	const int keep = m.foe;
	const Fighter* next = c.Nearest(c.Ren().pos, 580.f, nullptr, keep);
	if (next && OffAim(c, next->pos) < 80.f) { c.Ren().yaw = DirYaw(next->pos - c.Ren().pos); }
	if (!c.Swing(on, true)) { return false; }
	c.GoOff(c.Ren().pos + YawDir(c.Ren().yaw) * 130.f + Vec3(0.f, 0.f, 90.f), next);
	if (next) { TrialRow(c, next); }
	return true;
}
/** It goes on. Whoever it has just been through is not struck twice. */
void DebtStrike(MeleeCall& c) { if (In(c, "timber_carry") && c.foe->id == c.Mem().foe && c.Mem().count == 1) { c.spare = true; } }
void DebtLook(Forge& f)
{
	const float r = f.Reach();
	f.Pole(-54.f, r - 2.f, 2.3f, 2);
	// A felling axe: one long narrow bit, and a wedge driven in from above.
	f.metal = Mat::Steel;
	f.Flat(f.metal, {{r - 19.f, -7.f}, {r - 5.f, -7.f}, {r - 6.f, 6.f}, {r + 1.f, 25.f}, {r - 11.f, 28.f}, {r - 25.f, 25.f}, {r - 19.f, 6.f}}, 2.0f);
	f.Flat(f.wood, {{r - 2.f, -3.f}, {r + 6.f, -4.f}, {r + 6.f, 4.f}, {r - 2.f, 3.f}}, 1.8f);
	// The tally of what is owed, cut into the shaft.
	for (int i = 0; i < 7; ++i) { const float x = -8.f + 5.f * static_cast<float>(i); f.Flat(Mat::Ivory, {{x, -3.4f}, {x + 1.6f, -3.4f}, {x + 1.6f, 3.4f}, {x, 3.4f}}, 1.f); }
	f.Hoop(f.metal, -58.f, 0.f, 4.5f, 1.f);
}

// ---- Root and Branch: wrap a post to swing around a target and strike its flank ----

/** The heavy stroke, and the last of three, leave the chain wound round him. He is the post when there is no other. */
void BranchHit(MeleeCall& c)
{
	if (c.killed || c.hits != 1 || c.plunge || c.mounted || In(c, "branch_flank") || !(c.heavy || c.finisher)) { return; }
	c.Mem().foe = c.foe->id;
	c.Arm(1.3f);
}
bool BranchPress(MeleeCall& c)
{
	Hero& h = c.Ren();
	SignMemory& m = c.Mem();
	if (c.button != Button::Dodge || !c.Armed() || c.in.airborne || c.in.mounted) { return false; }
	Fighter* f = c.duel.Find(m.foe);
	const float right = Dot(Norm(Flat(c.in.move)), YawRight(h.yaw));
	if (!f || !f->Alive() || Len2D(c.in.move) < 0.3f || std::fabs(right) < 0.45f || Gap(c, *f) > 460.f) { return false; }
	WorldThing post;
	const bool wood = c.Ask("post", f->pos, 420.f, post) && c.Use(post, Norm(Flat(c.in.move)));
	const float far_ = wood ? 165.f : Pick(c, 1, 115.f);
	if (!c.Round(*f, right > 0.f ? far_ : -far_, 0.30f, 26.f)) { return false; }
	Move flank = c.def.light[2];
	flank.id = "branch_flank"; flank.clip = right > 0.f ? Clip::SlashL : Clip::SlashR; flank.total = 0.72f; flank.chainAt = 0.54f; flank.cancelAt = 0.50f; flank.lunge = 0.f;
	flank.strikes = {ArcOf(0.31f, 0.43f, right > 0.f ? -90.f : 90.f, right > 0.f ? 90.f : -90.f, 300.f, c.def.light[2].strikes[0].damage * 0.65f, 10.f, SF_None, 80.f)};
	h.yaw = DirYaw(f->pos - h.pos);
	if (!c.Swing(flank, false)) { return true; }
	c.Grace(0.32f);
	c.GoOff(f->pos + Vec3(0.f, 0.f, 100.f), f); TrialRow(c, f);
	return true;
}
void BranchStrike(MeleeCall& c) { if (In(c, "branch_flank")) { c.bare = true; } }
void BranchLook(Forge& f)
{
	const float r = f.Reach(), x = 34.f;
	f.Grip(-10.f, 10.f, 1.6f);
	f.Pole(10.f, x, 1.8f, 1);
	// The branch: a short sickle at his hand. The root: a knot of wood on the chain.
	f.metal = Mat::Steel;
	Edge e; e.from = x - 2.f; e.length = 30.f; e.bend = -34.f; e.wide = 3.2f; e.end = 1.4f; e.belly = 1.4f;
	f.Blade(e);
	f.Spike(f.wood, {x - 4.f, 0.f, 0.f}, {x + 8.f, -13.f, 0.f}, 1.6f);
	f.Chain({-11.f, 0.f, 0.f}, {r - 14.f, -30.f, 0.f}, 12.f, 4.6f);
	f.Knob(f.wood, {r - 8.f, -31.f, 0.f}, 7.f);
	for (int i = 0; i < 5; ++i) { const float a = (-80.f + 50.f * static_cast<float>(i)) * kDeg; f.Spike(f.wood, {r - 8.f, -31.f, 0.f}, {r - 8.f + std::cos(a) * 15.f, -31.f + std::sin(a) * 13.f, 0.f}, 2.f); }
}
} // namespace

void ArmsCedarVale(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::Woodpecker);
		s.sign.hit = PeckHit;
		s.look = PeckLook;
		Light(s, {3.4f, 1.3f, 0.8f}, 0.30f, 0.09f, Shed::Leaves, {4.6f, 1.6f, 0.7f});
		Sounds(s, {"hit_wood", 0.90f, 1.30f}, {"stick", 0.60f, 1.40f}, {}, {"knock", 0.55f, 1.30f}, {"guard_break", 0.55f, 1.55f});
		Manner(s, {6.f, 0.8f, {0.f, 0.f, 3.f}, {24.f, 0.f, 0.f}, 4}, {-3.f, -18.f, 6.f});       // knock, knock
		Trials(s, "Force the rim aside four times in one fight without being hurt", 4, "Hollow Tree", {"Same hole", "The rim stays aside for two seconds", ModEffect::Sign, 2.f}, {"Red crest", "Every third opened shield gives an echo charge", ModEffect::SignCharge, 3.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::Saprunner);
		s.sign.tick = SapTick; s.sign.dodge = SapDodge; s.sign.hit = SapHit;
		s.look = SapLook;
		Light(s, {1.6f, 3.2f, 1.0f}, 0.34f, 0.18f, Shed::Leaves, {1.8f, 4.0f, 0.9f});
		Sounds(s, {"hit_sap", 0.85f, 1.05f}, {"hit_reed", 0.45f, 0.90f}, {}, {"vault", 0.40f, 1.45f}, {"vault", 0.95f, 0.95f});
		Manner(s, {7.f, 1.6f, {0.f, 0.f, 9.f}, {8.f, 0.f, 0.f}, 2}, {0.f, -9.f, -7.f});          // bounces it on the ground
		Trials(s, "Vault over four sweeps in one fight without being hurt", 4, "Windfall", {"Long shadow", "He has two seconds behind them for the knees", ModEffect::Sign, 2.f}, {"Sap rises", "The vault gives back 16 guard", ModEffect::SignGuard, 16.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::ForkedPath);
		s.sign.dodge = ForkDodge; s.sign.swing = ForkSwing; s.sign.hit = ForkHit;
		s.look = ForkLook;
		Light(s, {2.0f, 2.9f, 1.5f}, 0.75f, 0.11f, Shed::Leaves, {2.6f, 3.8f, 1.2f});
		Sounds(s, {"hit_steel", 0.70f, 1.40f}, {"hit_reed", 0.35f, 1.35f}, {}, {"dash", 0.35f, 1.50f}, {"swing_light", 0.80f, 0.75f});
		Manner(s, {6.f, 1.3f, {0.f, 8.f, 4.f}, {0.f, 40.f, 0.f}, 2}, {0.f, -20.f, 9.f});          // looks one way, then the other
		Trials(s, "Take both ways in turn six times in one fight without being hurt", 6, "No Way Back", {"Longer road", "The primed cut waits for two seconds", ModEffect::Sign, 2.f}, {"Quick feet", "The cut after a primed cut is 25% faster", ModEffect::SignHaste, 1.25f});
	}
	{
		ArmSheet& s = b.Of(Weapon::PilgrimsReed);
		s.sign.tick = ReedTick; s.sign.incoming = ReedIncoming;
		s.look = ReedLook;
		Light(s, {2.2f, 3.0f, 2.6f}, 0.52f, 0.22f, Shed::Petals, {1.6f, 3.4f, 3.0f});
		Sounds(s, {"hit_reed", 0.90f, 1.10f}, {"hit_wind", 0.40f, 1.30f}, {}, {"hit_reed", 0.40f, 1.55f}, {"bell", 0.45f, 1.40f});
		Manner(s, {9.f, 2.2f, {8.f, -10.f, 16.f}, {40.f, -60.f, 0.f}, 1}, {-5.f, -8.f, -4.f});    // lifts it to his mouth
		Trials(s, "Show twelve spirits with the note", 12, "Last Verse Home", {"Long breath", "Spirits stay in sight for 20 seconds", ModEffect::Sign, 20.f}, {"Rest stop", "The note gives back 18 guard when it finds one", ModEffect::SignGuard, 18.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::VelvetAntler);
		s.sign.tick = AntlerTick; s.sign.parry = AntlerParry; s.sign.clash = AntlerClash;
		s.look = AntlerLook;
		Light(s, {2.9f, 2.2f, 1.6f}, 0.28f, 0.16f, Shed::None, {4.0f, 2.5f, 1.4f});
		Sounds(s, {"hit_wood", 0.75f, 0.74f}, {"hit_paper", 0.45f, 0.70f}, {}, {"clatter", 0.35f, 1.30f}, {"clatter", 0.80f, 0.80f});
		Manner(s, {8.f, 1.5f, {-3.f, 0.f, 4.f}, {0.f, 0.f, 55.f}, 2}, {7.f, 7.f, 0.f});           // shakes it like a stag
		Trials(s, "Redirect five attackers in one fight without being hurt", 5, "Rutting Season", {"Full crown", "Whoever they run into takes twice the harm", ModEffect::Sign, 24.f}, {"Shed velvet", "A caught weapon gives back 12 guard", ModEffect::SignGuard, 12.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::TimberDebt);
		s.sign.hit = DebtHit; s.sign.cut = DebtCut; s.sign.press = DebtPress; s.sign.strike = DebtStrike; s.sign.asks = "barrier";
		s.look = DebtLook;
		Light(s, {2.6f, 2.0f, 1.0f}, 0.42f, 0.19f, Shed::Leaves, {4.0f, 2.8f, 0.8f});
		Sounds(s, {"hit_wood", 1.f, 0.62f}, {"hit_iron", 0.55f, 0.95f}, {"clatter", 0.20f, 0.90f}, {"stick", 0.60f, 0.75f}, {"swing_huge", 0.90f, 1.20f});
		Manner(s, {7.5f, 1.5f, {-4.f, 0.f, 6.f}, {28.f, 0.f, 0.f}, 1}, {10.f, -6.f, 0.f});         // tries the weight
		Trials(s, "Carry the chop on to a second foe four times in one fight, unhurt", 4, "Paid in Full", {"Compound interest", "The carried chop keeps 60% of its force", ModEffect::Sign, 0.60f}, {"Resin", "Every third carried chop gives an echo charge", ModEffect::SignCharge, 3.f});
	}
	{
		ArmSheet& s = b.Of(Weapon::RootAndBranch);
		s.sign.hit = BranchHit; s.sign.press = BranchPress; s.sign.strike = BranchStrike; s.sign.asks = "post";
		s.look = BranchLook;
		Light(s, {1.5f, 2.4f, 1.1f}, 0.26f, 0.21f, Shed::Petals, {2.4f, 4.0f, 1.0f});
		Sounds(s, {"hit_wire", 0.70f, 0.70f}, {"hit_wood", 0.50f, 1.05f}, {"clatter", 0.20f, 1.50f}, {"winding", 0.55f, 1.30f}, {"whirl", 0.85f, 1.05f});
		Manner(s, {5.f, 1.9f, {2.f, 4.f, 2.f}, {0.f, 28.f, 0.f}, 3}, {0.f, -22.f, 0.f});          // lets the root swing
		Trials(s, "Swing round to a flank five times in one fight without being hurt", 5, "Undergrowth", {"Long limb", "The swing goes on until he is behind them", ModEffect::Sign, 170.f}, {"Momentum", "The cut after the flank is 25% faster", ModEffect::SignHaste, 1.25f});
	}
}
} // namespace ab
