#include "ab/Duel.h"

// Torrent: ten skills that make one element answer another, or answer a parry. The casts themselves are in DuelElement.cpp.
namespace ab
{
namespace
{
constexpr float kPrimed = 8.f, kSheet = 5.f, kBothFor = 2.f;
constexpr float kEmberFor = 4.f, kEmberWide = 170.f, kSteamFor = 3.5f, kSteamWide = 330.f;
bool Lesser(const Fighter& f) { return f.Alive() && !f.IsBoss() && !f.elite && !f.giant && f.act != Act::Dormant && f.kind != Foe::Singer && f.kind != Foe::Copy; }
bool Armored(const Fighter& f) { return f.kind == Foe::Bulwark || f.role == Role::Shield || f.elite || f.giant || f.IsBoss(); }
} // namespace

/** A parry with a cast still on the blade. True when the shot has been sent somewhere new. */
bool Duel::Charged(Shot* shot)
{
	if (hero.infuse <= 0.f) { return false; }
	if (hero.infused == Element::Lightning && Has(Ability::Conductor))
	{
		knack.primed = kPrimed;
		Emit(Ev::Art, hero.pos, {}, -1, 0, 110.f, "Conductor");
	}
	if (!shot || shot->spirit || hero.infused != Element::Wind || !Has(Ability::Crossdraft)) { return false; }
	const Fighter* to = Find(lockId);
	if (!to || !to->Alive()) { to = Find(PickTarget(hero.pos, hero.yaw, 2600.f)); }
	if (!to) { return false; }
	const float speed = std::max(Len(shot->vel), 900.f) * 1.25f;
	shot->vel = Norm(to->pos + Vec3(0.f, 0.f, to->height * 0.6f) - shot->pos, YawDir(hero.yaw)) * speed;
	shot->hero = true; shot->life = 3.f; shot->serial = nextSerial++; shot->damage *= Has(Ability::Interception) ? 2.2f : 1.6f;
	Emit(Ev::Deflect, shot->pos, Norm(shot->vel), to->id, 0, 0.f, "Crossdraft");
	return true;
}

/** Called while the last cast is still the one on the blade. */
void Duel::BeforeCast(Element next)
{
	if (hero.infuse <= 0.f || hero.infused == next) { return; }
	if (hero.sinceParry < kBothFor && Has(Ability::DoubleCurrent))
	{
		knack.second = hero.infused;
		Emit(Ev::Art, hero.pos, {}, -1, 0, 130.f, "Double Current");
	}
	if (next == Element::Frost && hero.infused == Element::Fire && Has(Ability::Tempering))
	{
		AddProp(PropKind::Steam, hero.pos, kSteamWide, 300.f, 1.f, kSteamFor);
		Emit(Ev::Art, hero.pos, {}, -1, 0, kSteamWide, "Tempering");
	}
}

void Duel::AfterCast(Element e, const HeroInput& in)
{
	if (e == Element::Water && Has(Ability::Breakwater))
	{
		knack.sheet = kSheet;
		Emit(Ev::Art, hero.pos, {}, -1, 0, 140.f, "Breakwater");
	}
	if (e == Element::Wood && Has(Ability::BriarKnot))
	{
		const Vec3 chest = hero.pos + Vec3(0.f, 0.f, in.mounted ? 210.f : 125.f);
		std::vector<std::pair<float, int>> near_;
		for (const Fighter& f : foes)
		{
			const float d = Dist(f.pos, hero.pos);
			if (d < 900.f && Lesser(f) && (!f.hidden || f.reveal > 0.f) && Clear(chest, f.pos + Vec3(0.f, 0.f, 90.f))) { near_.push_back({d, f.id}); }
		}
		std::sort(near_.begin(), near_.end());
		for (size_t i = 0; i < near_.size() && i < 2; ++i)
		{
			Fighter& f = *Find(near_[i].second);
			f.tied = 2.6f;
			Emit(Ev::Art, f.pos, {}, -1, f.id, 80.f, "Briar Knot");
		}
	}
}

/** What a cut does besides its damage. Runs after the reactions and before the guard is judged. */
void Duel::BladeSkills(Fighter& f, bool heavy)
{
	if (hero.infuse > 0.f)
	{
		const auto On = [this](Element e) { return hero.infused == e || knack.second == e; };
		if (On(Element::Frost) && Has(Ability::Rime)) { knack.rime = 4.f; knack.rimed = f.id; }
		if (heavy && On(Element::Stone) && Armored(f) && Has(Ability::FaultLine))
		{
			f.guard -= f.maxGuard * (f.IsBoss() ? 0.10f : 0.35f);
			Emit(Ev::Art, f.pos, {}, -1, f.id, 120.f, "Fault Line");
		}
	}
	knack.second = Element::Count;
}

/** Heat Sink: a guard that breaks on a burning blade leaves an ember where it stood. */
void Duel::Broke(const Fighter& f)
{
	if (hero.infuse <= 0.f || hero.infused != Element::Fire || !Has(Ability::HeatSink)) { return; }
	AddProp(PropKind::Ember, f.pos, kEmberWide, 60.f, 1.f, kEmberFor);
	Emit(Ev::Burn, f.pos + Vec3(0.f, 0.f, 40.f), {}, f.id, 0, 0.f, "Heat Sink");
}

/** Breakwater turns one thrown weapon. Spirits, waves and chains go through water. */
bool Duel::Sheet(Shot& s)
{
	if (knack.sheet <= 0.f || s.spirit || s.wave || s.chain) { return false; }
	knack.sheet = 0.f;
	s.life = 0.f;
	Emit(Ev::Deflect, s.pos, {0.f, 0.f, 1.f}, s.from, 0, 0.f, "Breakwater");
	return true;
}

bool Duel::Fogged(const Vec3& a, const Vec3& b) const
{
	for (const Prop& p : props)
	{
		if (p.kind != PropKind::Steam || !p.alive || p.life <= 0.f) { continue; }
		Vec3 c1, c2;
		if (SegSeg(a, b, p.pos, p.pos + Vec3(0.f, 0.f, p.height), c1, c2) < p.radius) { return true; }
	}
	return false;
}

/** Ice and vines hold the feet, never the arms. */
void Duel::Feet(Fighter& f, float dt)
{
	if (knack.rime > 0.f && f.id != knack.rimed && f.Alive() && f.aware && !f.IsBoss() && Len2D(f.vel) > 60.f && Dist(f.pos, hero.pos) < 1100.f && Dot(Flat(f.vel), Flat(hero.pos - f.pos)) > 0.f)
	{
		knack.rime = 0.f;
		f.slow = 1.4f;
		Emit(Ev::Art, f.pos, {}, -1, f.id, 70.f, "Rime");
	}
	if (f.slow > 0.f) { f.slow -= dt; f.vel = f.vel * 0.3f; }
	if (f.tied > 0.f) { f.tied -= dt; f.vel = {}; }
}

void Duel::TorrentTick(float dt)
{
	knack.primed = std::max(0.f, knack.primed - dt); knack.rime = std::max(0.f, knack.rime - dt); knack.sheet = std::max(0.f, knack.sheet - dt); knack.flank = std::max(0.f, knack.flank - dt);
	if (hero.act != Act::Slay || hero.prey < 0) { knack.twin = std::max(0.f, knack.twin - dt); }
	if (hero.infuse <= 0.f) { knack.second = Element::Count; }
	for (const Prop& p : props)
	{
		if (p.kind != PropKind::Ember || !p.alive) { continue; }
		// It catches again as soon as a body has nearly burnt out, for as long as it stands there.
		for (Fighter& f : foes) { if (f.Alive() && f.act != Act::Dormant && f.burn < 0.3f && f.wet <= 0.f && Dist2D(f.pos, p.pos) < p.radius + f.radius && std::fabs(f.pos.z - p.pos.z) < 160.f) { f.burn = 1.2f; } }
	}
	if (hero.infuse > 0.f && hero.infused == Element::Light && Has(Ability::GlassEye))
	{
		for (Fighter& f : foes)
		{
			if (!f.hidden || f.IsBoss() || !f.Alive() || Dist(f.pos, hero.pos) > 520.f || !Clear(hero.pos + Vec3(0.f, 0.f, 120.f), f.pos + Vec3(0.f, 0.f, 120.f))) { continue; }
			if (f.reveal <= 0.f) { Emit(Ev::Reveal, f.pos, {}, f.id, 0, 0.f, "Glass Eye"); }
			f.reveal = std::max(f.reveal, 1.2f);
		}
	}
}
} // namespace ab
