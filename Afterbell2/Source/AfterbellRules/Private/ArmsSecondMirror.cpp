// The Mirror Coast: six weapons for wet slate, lenses and still water that shows two of everything.
#include "ArmsSecond.h"

namespace ab
{
using namespace second;
namespace
{
// ---- Quicksilver: a timed feint swaps the direction of the next slash ----

/** Guard while the cut is still on its way back: it never comes. The next one does, from the other side. */
bool SilverPress(MeleeCall& c)
{
	const Hero& h = c.Ren();
	if (c.button != Button::Guard || h.act != Act::Attack || !h.mv || h.heavyMove || h.t >= h.mv->FirstHit() || In(c, "quicksilver_turn") || c.in.mounted) { return false; }
	const Fighter* f = c.Nearest(h.pos, 420.f);
	if (!f || !f->aware) { return false; }
	c.Mem().step = std::max(0, h.combo - 1); c.Mem().foe = f->id;
	c.Stop();
	c.GuardFor(0.25f);
	c.Arm(1.0f);
	return false;
}
void SilverSwing(MeleeCall& c)
{
	if (!c.Armed() || c.plunge) { return; }
	Move& m = *c.move;
	m.id = "quicksilver_turn";
	const float more = c.Mod(1.9f);
	for (Strike& s : m.strikes) { std::swap(s.a0, s.a1); s.guard = s.guard * more + 6.f; s.damage *= 1.25f; if (s.shape == Shape::Thrust) { s.width *= 1.3f; } }
	m.clip = m.clip == Clip::SlashR ? Clip::SlashL : m.clip == Clip::SlashL ? Clip::SlashR : m.clip == Clip::HeavyDown ? Clip::SlashUp : Clip::SlashR;
	c.rate *= 1.15f;
}
/** He has his guard where the first cut would have been. */
void SilverStrike(MeleeCall& c) { if (In(c, "quicksilver_turn")) { c.bare = true; } }
void SilverHit(MeleeCall& c) { if (In(c, "quicksilver_turn") && c.hits == 1) { Done(c, c.at, c.foe); } }
void QuickLook(Forge& f)
{
	// The blade does not quite hold its shape. Beads of it hang from the edge and will not fall.
	const float r = f.Reach();
	f.Grip(-8.f, 5.f, 1.5f);
	f.Guard(GuardKind::Cup, 6.f, 7.f);
	f.Blade({5.f, r - 11.f, 13.f, 3.f, 3.6f, 1.4f, 0.6f, Tip::Round, false, 0, 0.f, 5.f}, Mat::Mirror);
	for (const Vec3& at : {Vec3(r - 8.f, -2.f, 0.f), Vec3(r - 22.f, 3.5f, 0.f), Vec3(r - 38.f, 6.f, 0.f)}) { f.Spike(Mat::Mirror, at, at + Vec3(1.f, 5.f, 0.f), 3.2f); f.Knob(Mat::Mirror, at + Vec3(0.6f, 2.6f, 0.f), 2.8f); }
	f.Knob(Mat::Mirror, {-11.f, 0.f, 0.f}, 3.f);
}

// ---- Beacon Glass: bank a beam from a puzzle mirror to dispel a false wall ----

void GlassHold(MeleeCall& c) { if (c.heavy && c.held > 0.35f && c.Ren().act == Act::Charge && !c.in.airborne) { c.Arm(0.30f); } }
void GlassSwing(MeleeCall& c) { c.Mem().step = c.Armed() && c.heavy && !c.plunge ? 1 : 0; }
/** Everybody the light goes through between two points. What is not real does not outlast it. */
int GlassLeg(MeleeCall& c, const Vec3& a, const Vec3& b, bool banked, std::vector<int>& lit)
{
	const Vec3 way = Norm(Flat(b - a));
	const float far = Dist2D(a, b);
	int n = 0;
	for (Fighter& f : c.duel.foes)
	{
		const Vec3 to = Flat(f.pos - a);
		const float along = Dot(to, way);
		if (!f.Alive() || f.act == Act::Dormant || along < 0.f || along > far + f.radius || Len(to - way * along) > f.radius + 28.f || std::fabs(a.z - 110.f - f.pos.z) > 260.f) { continue; }
		const bool again = std::find(lit.begin(), lit.end(), f.id) != lit.end();
		lit.push_back(f.id);
		c.Reveal(f, 10.f);
		if (f.kind == Foe::Copy) { c.Grace(0.03f); c.Hurt(f, 1.f, 0.f, false); continue; }     // it bursts out there, where it frightens nobody
		c.Hurt(f, again ? 3.f : banked ? 17.f : 6.f, again ? 2.f : banked ? 15.f : 5.f, false);
		n += f.kind == Foe::Dummy || !banked ? 0 : 1;
	}
	return n;
}
/** Off every wall it meets, and off a mirror wherever one stands, for as long as it has light in it. */
void GlassBeam(MeleeCall& c, Vec3 at, Vec3 way, int turns)
{
	float left = 1000.f + 800.f * static_cast<float>(turns);
	std::vector<int> lit;
	int hit = 0;
	WorldThing glass;
	const bool mirror = c.Ask("mirror", at + way * 600.f, 1000.f, glass) && !c.Trace(at, glass.pos).hit;
	for (int i = 0; i <= turns && left > 40.f; ++i)
	{
		const bool banked = i > 0;
		const RayHit wall = c.Trace(at, at + way * left);
		Vec3 to = wall.hit ? wall.pos + wall.normal * 6.f : at + way * left;
		const bool turned = mirror && i == 0;
		if (turned) { to = glass.pos; }
		hit += GlassLeg(c, at, to, banked, lit);
		GroundMark& g = c.Line(at - Vec3(0.f, 0.f, 110.f), to - Vec3(0.f, 0.f, 110.f), 14.f, 0.35f);
		g.shines = true;
		left -= Dist2D(at, to);
		if (turned) { c.Use(glass, way); way = Len(glass.dir) > 0.1f ? Norm(glass.dir) : YawDir(DirYaw(way) + 90.f); }
		else if (wall.hit && std::fabs(wall.normal.z) < 0.6f) { way = Norm(Flat(way - wall.normal * (2.f * Dot(way, wall.normal)))); }
		else { break; }
		at = to;
		// A little of it bends to somebody it has not met yet, or else to somebody it has. Otherwise nobody would ever play billiards with it.
		const Fighter* f = nullptr;
		float best = 1e9f;
		for (const Fighter& o : c.duel.foes)
		{
			const Vec3 there = Flat(o.pos - at);
			if (!o.Alive() || !o.aware || o.act == Act::Dormant || o.kind == Foe::Dummy || Len(there) > left || Dot(Norm(there), way) < 0.70f) { continue; }
			const float s = Len(there) + (std::find(lit.begin(), lit.end(), o.id) != lit.end() ? 1e5f : 0.f);
			if (s < best) { best = s; f = &o; }
		}
		if (f) { way = Norm(Flat(f->pos - at)); }
	}
	c.GoOff(Ahead(c, 120.f, 110.f), c.Nearest(c.Ren().pos, 900.f));
	if (hit > 0) { c.Mem().kept += hit; c.Trial(c.Mem().kept); }
}
void GlassCut(MeleeCall& c)
{
	if (c.Mem().step != 1) { return; }
	c.Mem().step = 0;
	const Fighter* f = c.duel.Find(c.in.lock);
	const Vec3 way = f && f->Alive() ? Norm(Flat(f->pos - c.Ren().pos)) : YawDir(c.Ren().yaw);
	GlassBeam(c, Ahead(c, 40.f, 110.f), way, static_cast<int>(c.Mod(2.f)));
}
void GlassStaffLook(Forge& f)
{
	// A burning glass in a hoop, a small mirror on an arm that turns, and a long foot.
	const float r = f.Reach();
	f.Pole(-78.f, r - 34.f, 2.f, 3);
	f.Hoop(f.metal, r - 18.f, 0.f, 16.f, 2.f);
	f.Dish(Mat::Ice, r - 18.f, 0.f, 14.f, 3.f);
	f.Flat(f.metal, {{r - 46.f, 2.f}, {r - 42.f, 2.f}, {r - 32.f, -20.f}, {r - 36.f, -22.f}}, 1.4f);
	f.Flat(Mat::Mirror, {{r - 40.f, -16.f}, {r - 22.f, -22.f}, {r - 26.f, -33.f}, {r - 44.f, -27.f}}, 1.6f);
	f.Head(HeadKind::Ring, -80.f, 6.f, -1.f);
}

// ---- Mirror Guard: a reflected spell briefly copies its element onto the shield ----

bool Spell(const Shot& s) { return (s.flags & (SF_Spirit | SF_Fire | SF_Frost | SF_Wave | SF_Chant)) != 0 || s.wave; }
void KiteTick(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	const Hero& h = c.Ren();
	for (const Shot& s : c.duel.shots)
	{
		const Vec3 to = Flat(h.pos - s.pos);
		if (!s.hero && s.life > 0.f && Spell(s) && Len2D(to) < 700.f && Dot(to, s.vel) > 0.f) { c.Arm(0.12f); }
	}
	// What the shield took on wears off, and the cue with it.
	if (m.clock[0] > 0.f) { c.Arm(0.12f); }
}
Element Copied(const SignCall& c, const Shot& s)
{
	if (s.flags & SF_Fire) { return Element::Fire; }
	if ((s.flags & SF_Frost) || c.Snow()) { return Element::Frost; }
	if ((s.flags & SF_Wave) || s.wave) { return Element::Water; }
	return Element::Light;
}
/** It goes back the way it came. What it was made of stays on the face of the shield, and on every blow with it. */
void KiteParry(MeleeCall& c)
{
	if (!c.shot || !Spell(*c.shot)) { return; }
	Hero& h = c.Ren();
	const float lasts = c.Mod(7.f);
	const Element e = Copied(c, *c.shot);
	h.infused = e; h.infuse = std::max(h.infuse, lasts);
	c.Mem().clock[0] = lasts;
	Shot s;
	s.pos = Ahead(c, 60.f, 110.f);
	const Vec3 goal = c.foe && c.foe->Alive() ? c.foe->pos + Vec3(0.f, 0.f, c.foe->height * 0.6f) : s.pos - c.shot->vel;
	s.vel = Norm(goal - s.pos) * std::max(900.f, Len(c.shot->vel) * 1.3f);
	s.damage = std::max(16.f, c.shot->damage); s.guard = 18.f; s.radius = 20.f; s.life = 2.f; s.push = 160.f; s.flags = SF_Spirit;
	c.Send(s);
	Done(c, c.at, c.foe);
}
void KiteLook(Forge& f)
{
	// Tall and pointed, polished like a window, in a frame of blue tile.
	const float r = f.Reach();
	f.Flat(Mat::PorcelainBlue, {{r * 1.05f, 5.f}, {r * 0.95f, 14.f}, {r * 0.5f, 19.f}, {-r * 0.4f, 13.f}, {-r * 1.55f, 0.f}, {-r * 0.4f, -13.f}, {r * 0.5f, -19.f}, {r * 0.95f, -14.f}, {r * 1.05f, -5.f}}, 2.6f);
	f.Flat(Mat::Mirror, {{r * 0.85f, 4.f}, {r * 0.75f, 10.f}, {r * 0.4f, 14.f}, {-r * 0.4f, 9.f}, {-r * 1.2f, 0.f}, {-r * 0.4f, -9.f}, {r * 0.4f, -14.f}, {r * 0.75f, -10.f}, {r * 0.85f, -4.f}}, 3.8f);
	f.Flat(f.metal, {{r * 0.9f, 1.2f}, {-r * 1.3f, 1.2f}, {-r * 1.3f, -1.2f}, {r * 0.9f, -1.2f}}, 5.f);
	f.Knob(Mat::Porcelain, {r * 0.35f, 0.f, 3.f}, 4.f);
}

// ---- Lighthouse Key: spin the blade to focus a beacon on a distant receiver ----

void KeyHold(MeleeCall& c)
{
	if (!c.heavy || c.held < 0.40f || c.Ren().act != Act::Charge || c.in.airborne) { return; }
	c.Arm(0.30f);
}
void KeySwing(MeleeCall& c) { c.Mem().step = c.Armed() && c.heavy && !c.plunge ? 1 : 0; }
/** The light goes to one far point. Whoever stands there sees nothing else for a while, and everybody else sees him. */
void KeyCut(MeleeCall& c)
{
	if (c.Mem().step != 1) { return; }
	c.Mem().step = 0;
	const Hero& h = c.Ren();
	WorldThing lamp;
	if (c.Ask("beacon", h.pos + YawDir(h.yaw) * 1600.f, 1900.f, lamp) && std::fabs(Side(c, lamp.pos)) < 30.f && c.Use(lamp, YawDir(h.yaw)))
	{
		c.Line(h.pos, lamp.pos, 16.f, 1.2f).shines = true;
		c.GoOff(lamp.pos);
		return;
	}
	Fighter* best = nullptr;
	float score = 1e9f;
	for (Fighter& f : c.duel.foes)
	{
		const float d = Dist2D(f.pos, h.pos), a = std::fabs(Side(c, f.pos));
		if (!f.Alive() || f.act == Act::Dormant || f.kind == Foe::Dummy || f.kind == Foe::Copy || d < 250.f || d > 3600.f || a > 32.f || !c.Seen(f)) { continue; }
		const float s = a * 40.f - d * 0.2f;
		if (s < score) { score = s; best = &f; }
	}
	if (!best) { c.Fade(); return; }
	c.Reveal(*best, 12.f);
	if (!SignCall::Movable(*best)) { c.Stagger(*best, 0.f, 12.f); } else { c.Daze(*best, c.Mod(2.5f)); }
	c.Line(h.pos, best->pos, 16.f, 0.7f).shines = true;
	Done(c, best->pos + Vec3(0.f, 0.f, 150.f), best);
}
void KeyLook(Forge& f)
{
	// A key as long as a man: the bit is the blade, the bow is a lamp with its shutters.
	const float r = f.Reach();
	f.Pole(-62.f, r - 46.f, 2.2f, 2);
	f.Blade({r - 46.f, 46.f, 6.f, 4.2f, 2.f, 1.f, 1.f, Tip::Clip});
	f.Flat(f.metal, {{r - 40.f, 4.f}, {r - 32.f, 4.f}, {r - 32.f, 21.f}, {r - 40.f, 21.f}}, 1.8f);
	f.Flat(f.metal, {{r - 26.f, 0.f}, {r - 19.f, 0.f}, {r - 19.f, 17.f}, {r - 26.f, 17.f}}, 1.8f);
	f.Hoop(f.metal, -74.f, 0.f, 12.f, 2.2f);
	f.Knob(Mat::LanternGlow, {-74.f, 0.f, 0.f}, 6.f);
	f.Teeth(f.metal, -74.f, 0.f, 13.f, 8, 5.f);
}

// ---- Foam Runner: a wave-backed dash carries both blades through a low stance ----

/** On wet slate the sea is always just behind him. */
bool FoamDodge(MeleeCall& c)
{
	const float wet = c.On(Region::MirrorCoast) ? 1.f : Wet(c);
	if (wet <= 0.f || c.back || c.in.mounted) { return false; }
	c.dash *= 1.30f;
	c.Arm(0.50f + 0.25f * wet);
	return false;
}
bool FoamPress(MeleeCall& c)
{
	if (c.button != Button::Light || !c.Armed() || c.in.mounted || c.in.airborne) { return false; }
	Fighter* f = c.duel.Find(c.in.lock);
	if (!f || !f->Alive() || Dist2D(f->pos, c.Ren().pos) > 760.f) { f = c.Nearest(c.Ren().pos, 720.f); }
	if (!f || !c.Seen(*f)) { return false; }
	Hero& h = c.Ren();
	const Vec3 from = h.pos, way = Norm(Flat(f->pos - from));
	const float wide = c.Mod(1.f), force = c.def.light[0].strikes[0].damage;
	// Low, past his knees, and the wave goes the same way.
	Move m = c.def.light[1];
	Recast(m, "foam_low", Clip::Spin, 0.58f, 0.40f, 0.f);
	m.strikes = {ArcOf(0.07f, 0.15f, 100.f, -100.f, 240.f * wide, force * 2.2f, 24.f, SF_Low, 40.f), ArcOf(0.19f, 0.28f, 110.f, 250.f, 260.f * wide, force * 2.2f, 28.f, SF_Low, 40.f)};
	if (!c.Swing(m, false)) { return false; }
	h.yaw = DirYaw(way);
	if (!c.Round(*f, 180.f, 0.24f, 0.f)) { c.Step(f->pos - way * (f->radius + h.radius + 20.f), 0.16f, 0.f); }
	h.yaw = DirYaw(way);
	c.Line(from, f->pos + way * 160.f, 70.f, 0.8f).high = 60.f;
	c.Mem().foe = f->id;
	Done(c, f->pos + Vec3(0.f, 0.f, 50.f), f);
	return true;
}
void FoamHit(MeleeCall& c) { if (In(c, "foam_low") && c.foe->id == c.Mem().foe && !c.killed) { c.Mem().foe = -1; if (SignCall::Movable(*c.foe)) { c.Trip(*c.foe, 0.8f); } } }
void FoamLook(Forge& f)
{
	// The back of the blade breaks like a wave, three crests one behind the other.
	const float r = f.Reach();
	f.Grip(-8.f, 5.f, 1.4f);
	f.Guard(GuardKind::Swept, 6.f, 6.f);
	f.Blade({4.f, r - 4.f, 15.f, 2.6f, 1.4f, 0.8f});
	for (int i = 0; i < 3; ++i)
	{
		const float x = 26.f + 18.f * static_cast<float>(i), y = 2.f + 3.2f * static_cast<float>(i);
		f.Flat(Mat::Porcelain, {{x - 9.f, y - 1.f}, {x + 8.f, y + 1.f}, {x + 3.f, y - 6.f}, {x - 5.f, y - 11.f}, {x - 13.f, y - 9.f}, {x - 6.f, y - 7.f}}, 1.6f);
	}
	f.Tassel(-7.f, 11.f, Mat::ClothBlue);
}

// ---- Silver Thread: trace a thin mark that redirects the next echo to that point ----

/** A heavy thrust leaves a line of silver, and at its end a point. */
void ThreadCut(MeleeCall& c)
{
	SignMemory& m = c.Mem();
	if (!c.heavy || c.plunge) { return; }
	c.Lift();
	Vec3 to = c.hits > 0 && c.foe ? c.foe->pos : Ahead(c, 420.f);
	const Vec3 up{0.f, 0.f, 90.f};
	const RayHit wall = c.Trace(c.Ren().pos + up, to + up);
	if (wall.hit) { to = wall.pos + wall.normal * 30.f - up; }
	m.at = to; m.step = 1;
	c.Line(c.Ren().pos, to, 4.f, 10.f).shines = true;
	c.Patch(to, 60.f, 10.f).shines = true;
	c.Arm(10.f);
}
/** The echo does not follow the hand this time. It comes down where the thread ends, on everybody who stands there. */
void ThreadPincer(MeleeCall& c, int part)
{
	SignMemory& m = c.Mem();
	if (part != 2 || !c.Armed() || m.step != 1) { return; }
	const float wide = 230.f * c.Mod(1.f);
	Fighter* f = c.Nearest(m.at, wide);
	if (!f) { return; }
	m.step = 0;
	c.Lift();
	c.foe = f;
	c.blow->guard += 14.f; c.blow->damage *= 1.25f;
	c.Blast(m.at, wide, 22.f, 20.f, 120.f, f->id);
	Done(c, m.at + Vec3(0.f, 0.f, 100.f), f);
}
void ThreadLook(Forge& f)
{
	// A needle with an eye, and the thread is through it.
	const float r = f.Reach();
	f.Grip(-9.f, 5.f, 1.2f);
	f.Guard(GuardKind::Knot, 6.f, 4.5f);
	f.Blade({8.f, r - 8.f, 0.f, 1.2f, 0.4f, 0.f, 0.6f, Tip::Point, true});
	f.Hoop(Mat::Mirror, r - 22.f, 0.f, 4.6f, 1.f);
	f.Rope({r - 22.f, -4.f, 0.f}, {22.f, -3.f, 0.f}, 15.f, 0.5f, Mat::Mirror);
	f.Rope({22.f, -3.f, 0.f}, {-9.f, -2.f, 0.f}, 9.f, 0.5f, Mat::Mirror);
	f.Head(HeadKind::Ring, -13.f, 3.f, -1.f);
}
} // namespace

void ArmsMirror(ArmBook& b)
{
	{
		ArmSheet& s = b.Of(Weapon::Quicksilver);
		s.sign.press = SilverPress; s.sign.swing = SilverSwing; s.sign.strike = SilverStrike; s.sign.hit = SilverHit;
		s.look = QuickLook;
		s.accent.own = true;
		s.accent.trail = {3.0f, 3.2f, 3.8f}; s.accent.broad = 0.66f; s.accent.linger = 0.08f; s.accent.shed = Shed::Glints;
		s.accent.impact[0] = {"hit_steel", 0.80f, 1.24f}; s.accent.impact[1] = {"hit_water", 0.40f, 1.62f};
		s.accent.ready = {"slip", 0.60f, 1.50f}; s.accent.off = {"arc", 0.45f, 1.55f};
		s.accent.glow = {4.6f, 5.0f, 6.0f};
		s.accent.habit = {4.5f, 1.0f, {0.f, 5.f, 0.f}, {0.f, 0.f, 180.f}, 2};
		s.accent.windup = {4.f, 26.f, 4.f};
		s.trial.text = "Land five slashes after a feint in one fight without being hurt"; s.trial.goal = 5; s.trial.finisher = "Never Set";
		s.trial.mods[0] = {"Heavy Metal", "The turned slash shakes guard three times over", ModEffect::Sign, 3.f};
		s.trial.mods[1] = {"Running Bead", "The cut after a turned slash is 30% quicker", ModEffect::SignHaste, 1.30f};
	}
	{
		ArmSheet& s = b.Of(Weapon::BeaconGlass);
		s.sign.hold = GlassHold; s.sign.swing = GlassSwing; s.sign.cut = GlassCut; s.sign.asks = "mirror";
		s.look = GlassStaffLook;
		s.accent.own = true;
		s.accent.trail = {4.4f, 4.0f, 2.6f}; s.accent.broad = 0.40f; s.accent.linger = 0.20f; s.accent.shed = Shed::Glints;
		s.accent.impact[0] = {"hit_glass", 0.70f, 0.92f}; s.accent.impact[1] = {"hit_wood", 0.45f, 0.80f};
		s.accent.ready = {"gather", 0.55f, 1.20f}; s.accent.off = {"thunder", 0.35f, 2.20f};
		s.accent.glow = {6.4f, 5.8f, 3.6f};
		s.accent.habit = {7.f, 1.8f, {0.f, 0.f, 4.f}, {0.f, 0.f, 120.f}, 1};
		s.accent.windup = {-5.f, 12.f, 0.f};
		s.trial.text = "Hit eight foes with the banked beam"; s.trial.goal = 8; s.trial.finisher = "Keeper's Hours";
		s.trial.mods[0] = {"Third Pane", "The beam banks off one more wall", ModEffect::Sign, 3.f};
		s.trial.mods[1] = {"Fresh Lamp", "The beam burns 30% hotter", ModEffect::SignForce, 1.30f};
	}
	{
		ArmSheet& s = b.Of(Weapon::MirrorGuard);
		s.sign.tick = KiteTick; s.sign.parry = KiteParry;
		s.look = KiteLook;
		s.accent.own = true;
		s.accent.trail = {2.4f, 2.8f, 3.6f}; s.accent.broad = 0.64f; s.accent.linger = 0.18f; s.accent.shed = Shed::Glints;
		s.accent.impact[0] = {"hit_porcelain", 0.80f, 0.90f}; s.accent.impact[1] = {"hit_glass", 0.45f, 1.55f};
		s.accent.ready = {"arc", 0.40f, 1.80f}; s.accent.off = {"reveal", 0.70f, 0.90f};
		s.accent.glow = {3.6f, 4.4f, 6.0f};
		s.accent.habit = {8.f, 1.6f, {4.f, 0.f, 3.f}, {-10.f, 12.f, 0.f}, 1};
		s.accent.windup = {-7.f, -10.f, 0.f};
		s.trial.text = "Throw back four spells in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "Other Side of the Glass";
		s.trial.mods[0] = {"Deep Silvering", "The copied element stays for 14 seconds", ModEffect::Sign, 14.f};
		s.trial.mods[1] = {"Bevelled Edge", "Every spell thrown back restores 14 guard", ModEffect::SignGuard, 14.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::LighthouseKey);
		s.sign.hold = KeyHold; s.sign.swing = KeySwing; s.sign.cut = KeyCut; s.sign.asks = "beacon";
		s.look = KeyLook;
		s.accent.own = true;
		s.accent.trail = {4.8f, 3.4f, 1.4f}; s.accent.broad = 0.34f; s.accent.linger = 0.48f; s.accent.shed = Shed::Embers;
		s.accent.impact[0] = {"hit_steel", 0.85f, 0.88f}; s.accent.impact[1] = {"latch", 0.45f, 1.30f};
		s.accent.ready = {"whirl", 0.50f, 1.25f}; s.accent.off = {"latch", 0.90f, 0.70f};
		s.accent.glow = {7.0f, 5.0f, 2.0f};
		s.accent.habit = {6.f, 1.6f, {0.f, 0.f, 3.f}, {0.f, 0.f, 360.f}, 1};
		s.accent.windup = {-3.f, 30.f, 0.f};
		s.trial.text = "Blind four distant foes in one fight without being hurt"; s.trial.goal = 4; s.trial.finisher = "All Ships";
		s.trial.mods[0] = {"Long Wick", "The light blinds for 5 seconds", ModEffect::Sign, 5.f};
		s.trial.mods[1] = {"Night Signal", "Every third beam gives an echo charge", ModEffect::SignCharge, 3.f};
	}
	{
		ArmSheet& s = b.Of(Weapon::FoamRunner);
		s.sign.dodge = FoamDodge; s.sign.press = FoamPress; s.sign.hit = FoamHit;
		s.look = FoamLook;
		s.accent.own = true;
		s.accent.trail = {2.4f, 3.4f, 3.8f}; s.accent.broad = 0.74f; s.accent.linger = 0.20f; s.accent.shed = Shed::Drops;
		s.accent.impact[0] = {"hit_steel", 0.70f, 1.12f}; s.accent.impact[1] = {"hit_water", 0.50f, 0.95f};
		s.accent.ready = {"wave", 0.40f, 1.60f}; s.accent.off = {"splash", 0.80f, 0.80f};
		s.accent.habit = {6.5f, 1.2f, {0.f, 0.f, -8.f}, {-12.f, 16.f, 0.f}, 1};
		s.accent.windup = {14.f, 0.f, 10.f};
		s.trial.text = "Run five foes through with the wave in one fight, unhurt"; s.trial.goal = 5; s.trial.finisher = "Ebb and Edge";
		s.trial.mods[0] = {"Spring Tide", "The low blades reach 30% wider", ModEffect::Sign, 1.30f};
		s.trial.mods[1] = {"Undertow", "The cut after the wave is 30% quicker", ModEffect::SignHaste, 1.30f};
	}
	{
		ArmSheet& s = b.Of(Weapon::SilverThread);
		s.sign.cut = ThreadCut; s.sign.pincer = ThreadPincer;
		s.look = ThreadLook;
		s.accent.own = true;
		s.accent.trail = {3.6f, 3.8f, 4.4f}; s.accent.broad = 0.11f; s.accent.linger = 0.58f; s.accent.shed = Shed::None;
		s.accent.impact[0] = {"hit_string", 0.70f, 1.62f}; s.accent.impact[1] = {"hit_steel", 0.50f, 1.60f};
		s.accent.ready = {"string_loose", 0.50f, 1.80f}; s.accent.off = {"echo_hit", 0.60f, 1.25f};
		s.accent.glow = {5.4f, 5.8f, 6.8f};
		s.accent.habit = {9.f, 2.0f, {5.f, 0.f, 7.f}, {-18.f, 0.f, 0.f}, 1};
		s.accent.windup = {-9.f, 4.f, 0.f};
		s.trial.text = "Bring down four echoes at the end of the thread in one fight"; s.trial.goal = 4; s.trial.finisher = "Last Stitch";
		s.trial.mods[0] = {"Wide Hem", "The echo at the point reaches half as far again", ModEffect::Sign, 1.50f};
		s.trial.mods[1] = {"Double Thread", "Every second echo at the point gives back a charge", ModEffect::SignCharge, 2.f};
	}
}
} // namespace ab
