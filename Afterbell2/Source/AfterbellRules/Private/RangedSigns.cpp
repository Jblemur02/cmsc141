// What each of the first eight ranged weapons does that no other does. The others are in ArmsFar.cpp.
#include "Arms.h"
#include "RangedBoss.h"

namespace ab
{
namespace
{
constexpr float kGallopPace = 1300.f;

/** Draws at full riding speed, and the first arrow of a gallop flies as if from the ground. */
void ShortbowDraw(RangedCall& c)
{
	if (!c.in.mounted) { return; }
	c.rate = 1.f;
	if (c.Aim().fresh && c.Aim().sinceGallop < 2.5f) { c.sway = 0.35f; c.settle = 0.25f; c.firm = c.snap = true; }
}
void ShortbowLoose(RangedCall& c) { c.shot->mark = c.in.mounted && c.in.pace > kGallopPace ? 1u : 0u; }
void ShortbowImpact(RangedCall& c)
{
	AimState& a = c.Aim();
	if (c.shot->mark && c.foe && c.foe->kind != Foe::Dummy) { c.Trial(++a.clean); }
}

/** With both feet planted the arrow goes through one thing no thicker than a screen. */
void LongbowLoose(RangedCall& c) { c.shot->through = c.shot->planted ? 1 : 0; }
void LongbowImpact(RangedCall& c) { if (c.killed && c.shot->planted && !c.shot->echo) { c.Trial(static_cast<int>(c.shot->flown / 100.f)); } }

/** The thumb stays on the bolt through a roll to the side, and the aim comes back with her feet. */
bool CrossbowDodge(RangedCall& c) { return c.side; }
void CrossbowLoose(RangedCall& c) { c.shot->mark = c.Aim().rolled && c.Aim().sinceRoll < 2.5f ? 1u : 0u; }
void CrossbowImpact(RangedCall& c)
{
	if (!c.shot->mark || (c.foe && c.foe->kind == Foe::Dummy)) { return; }
	int& row = c.Aim().clean;
	if (c.foe) { c.Trial(++row); } else { row = 0; }
}

/** A knife from a quiet hit stands out of the cloak: passing him is enough to take it. */
void KnifeImpact(RangedCall& c) { if (c.quiet) { c.reach = 300.f; } }
void KnifePick(RangedCall& c)
{
	int& row = c.Aim().clean;
	if (c.duel.InFight()) { row = 0; }
	else if (c.quiet) { c.Trial(++row); }
}

/** R changes the stone in the cup, even while it is whirling. */
bool SlingReload(RangedCall& c) { c.Bag().lure = !c.Bag().lure; c.Tell(Ev::Load, c.duel.hero.pos + Vec3(0.f, 0.f, 120.f), {}, static_cast<int>(c.weapon), 9, 0.f, c.Bag().lure ? "Noise" : "Stone"); return true; }
void SlingImpact(RangedCall& c)
{
	AimState& a = c.Aim();
	if (c.shot->lure) { a.note = 1; a.noteT = 0.f; return; }
	if (!c.foe || c.foe->kind == Foe::Dummy) { return; }
	// He has to be the one who went to look: up from his post, and not yet aware of her.
	if (a.note == 1 && a.noteT < 25.f && !c.wasAware && !c.foe->elite) { a.note = 0; c.Trial(++a.clean); }
}

/** Reining in closes the reticle at once. The rest of the time it swings with the horse. */
void CarbineDraw(RangedCall& c)
{
	if (!c.in.mounted) { return; }
	if (c.Aim().sinceBrake < 1.2f) { c.sway = 0.45f; c.settle = 0.15f; c.snap = c.firm = true; }
}
void CarbineLoose(RangedCall& c) { c.shot->mark = c.in.mounted && c.Aim().sinceBrake < 1.4f ? 1u : 0u; }
void CarbineImpact(RangedCall& c)
{
	int& row = c.Aim().clean;
	if (c.foe && c.foe->kind == Foe::Dummy) { return; }
	if (c.foe && c.shot->mark) { c.Trial(++row); } else if (!c.foe) { row = 0; }
}

/** Held steady, the heavy ball is meant for the guard and not for the man. */
void GateLoose(RangedCall& c) { if (c.Aim().steady >= 0.8f && !c.Aim().hip) { c.shot->guard *= 2.2f; } }
void GateImpact(RangedCall& c) { if (c.broke && c.foe->kind != Foe::Dummy) { c.Trial(++c.Aim().tally); } }

/** One echo charge rings the same shot a second time, a little later. An echo has no echo. */
bool RainBellEcho(RangedCall& c)
{
	AimState& a = c.Aim();
	if (!a.ring && c.duel.hero.charges < 1) { c.Tell(Ev::Deny, c.duel.hero.pos, {}, 0, 0, 0.f, "no charge"); return true; }
	a.ring = !a.ring;
	c.Tell(Ev::Infuse, c.duel.hero.pos + Vec3(0.f, 0.f, 140.f), {}, -1, a.ring ? 1 : 0);
	return true;
}
void RainBellLoose(RangedCall& c) { if (c.Aim().ring && c.Pay(1)) { c.shot->ring = true; } }
void RainBellImpact(RangedCall& c)
{
	if (!c.shot->ring || c.shot->echo) { return; }
	c.shot->ring = false;
	c.Ring(c.at - Vec3(0.f, 0.f, 90.f), c.foe, 0.60f, 170.f, 48.f, 42.f, "toll_second");
	c.Tell(Ev::EchoSpawn, c.foe ? c.foe->pos : c.at, {}, c.foe ? c.foe->id : -1, 0, 0.60f);
}

} // namespace

void CoreRanged(ArmBook& b)
{
	{ RangedSign& r = b.Of(Weapon::StreetShortbow).shot; r.draw = ShortbowDraw; r.loose = ShortbowLoose; r.impact = ShortbowImpact; }
	{ RangedSign& r = b.Of(Weapon::YewLongbow).shot; r.loose = LongbowLoose; r.impact = LongbowImpact; }
	{ RangedSign& r = b.Of(Weapon::WatchCrossbow).shot; r.dodge = CrossbowDodge; r.loose = CrossbowLoose; r.impact = CrossbowImpact; }
	{ RangedSign& r = b.Of(Weapon::CourierKnives).shot; r.impact = KnifeImpact; r.pick = KnifePick; }
	{ RangedSign& r = b.Of(Weapon::ShepherdsSling).shot; r.reload = SlingReload; r.impact = SlingImpact; }
	{ RangedSign& r = b.Of(Weapon::RoadCarbine).shot; r.draw = CarbineDraw; r.loose = CarbineLoose; r.impact = CarbineImpact; }
	{ RangedSign& r = b.Of(Weapon::GateMusket).shot; r.loose = GateLoose; r.impact = GateImpact; }
	{ RangedSign& r = b.Of(Weapon::RainBell).shot; r.echo = RainBellEcho; r.loose = RainBellLoose; r.impact = RainBellImpact; }
	b.Of(Weapon::LedgerBow).shot.loose = FarShot::LedgerLoose;
}
} // namespace ab
