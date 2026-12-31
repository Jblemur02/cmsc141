// Melee weapons of the first shore: what several of them share. The weapons themselves are in one file for each region.
#include "ArmsFirst.h"

namespace ab
{
bool CanBegin(const SignCall& c)
{
	const Hero& h = c.duel.hero;
	if (c.in.traversing) { return false; }
	if (h.act == Act::Free || h.act == Act::Guard || (h.act == Act::Dodge && h.t > 0.24f)) { return true; }
	return h.act == Act::Attack && h.mv && h.t >= (h.heavyMove ? h.mv->LastHit() + 0.06f : h.mv->chainAt);
}
bool Rushing(const SignCall& c, const Fighter& f)
{
	if (!f.Alive() || f.act == Act::Held || f.act == Act::Dormant) { return false; }
	if (SignCall::Charging(f)) { return true; }
	return f.act == Act::Free && Dot(f.vel, Norm(Flat(c.duel.hero.pos - f.pos))) > (f.IsBoss() ? 330.f : 230.f);
}
float Pick(const SignCall& c, int which, float none)
{
	const Hero& h = c.duel.hero;
	const int w = static_cast<int>(c.weapon);
	return h.Current() == c.weapon && h.masteryDone[w] && h.modifier[w] == which ? GetWeapon(c.weapon).mods[which - 1].value : none;
}
void TrialRow(MeleeCall& c, const Fighter* f) { if (!f || f->kind != Foe::Dummy) { c.Trial(++c.Mem().row); } }
void TrialEver(MeleeCall& c, const Fighter* f, int n) { if (!f || f->kind != Foe::Dummy) { c.Trial(c.Mem().kept += n); } }
void Splinters(SignCall& c, const Vec3& at, const Vec3& dir, int n, float spread, float damage, float reach, int flags)
{
	const float yaw = DirYaw(Flat(dir));
	for (int i = 0; i < n; ++i)
	{
		Shot s;
		s.pos = at; s.vel = YawDir(yaw + spread * (n > 1 ? static_cast<float>(i) / static_cast<float>(n - 1) - 0.5f : 0.f)) * 1500.f;
		s.damage = damage; s.guard = damage; s.radius = 14.f; s.life = reach / 1500.f; s.push = 40.f; s.flags = static_cast<uint16_t>(flags);
		c.Send(s);
	}
}

void Trials(ArmSheet& s, const char* text, int goal, const char* finisher, const Modifier& a, const Modifier& b)
{
	s.trial.text = text; s.trial.goal = goal; s.trial.finisher = finisher;
	s.trial.mods[0] = a; s.trial.mods[1] = b;
}
void Light(ArmSheet& s, const Hue& trail, float broad, float linger, Shed shed, const Hue& glow)
{
	s.accent.own = true;
	s.accent.trail = trail; s.accent.broad = broad; s.accent.linger = linger; s.accent.shed = shed; s.accent.glow = glow;
}
void Sounds(ArmSheet& s, const SoundLayer& first, const SoundLayer& second, const SoundLayer& third, const SoundLayer& ready, const SoundLayer& off)
{
	s.accent.impact[0] = first; s.accent.impact[1] = second; s.accent.impact[2] = third;
	s.accent.ready = ready; s.accent.off = off;
}
void Manner(ArmSheet& s, const ArmHabit& habit, const Vec3& windup) { s.accent.habit = habit; s.accent.windup = windup; }

void ArmsFirst(ArmBook& b)
{
	ArmsCrownreach(b);
	ArmsCedarVale(b);
	ArmsHarbor(b);
	ArmsAsh(b);
	ArmsSnow(b);
	ArmsCourt(b);
}
} // namespace ab
