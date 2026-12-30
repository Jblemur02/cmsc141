// What the tests of the second shore's weapons share on top of arms.h.
#pragma once
#include "arms.h"

inline double Dbl(float v) { return static_cast<double>(v); }
/** The same scene with one of the two modifiers of the weapon chosen: 0 none, 1 or 2. */
template <class R> R Chosen(ab::Weapon w, int mod, const std::function<R(Yard&)>& scene)
{
	Yard y(w);
	y.d.hero.masteryDone[static_cast<int>(w)] = true; y.d.hero.modifier[static_cast<int>(w)] = mod;
	return scene(y);
}
/** Muted, with the signature, and with it and the modifier that it reads itself. */
struct Three { float off, on, more; };
inline Three Thrice(ab::Weapon w, const std::function<float(Yard&)>& scene)
{
	const auto r = Twice<float>(w, scene);
	return {r.off, r.on, Chosen<float>(w, 1, scene)};
}
/** A strong man, or a guardian with simple manners. */
inline int Elite(Yard& y, float north, ab::Foe k = ab::Foe::Halberdier) { const int id = y.Put(k, north, 0.f, true, false, 2000.f); y.Of(id).elite = true; return id; }
inline int Guardian(Yard& y, float north) { y.d.StartBoss(ab::Boss::Bellkeeper, {north, 0.f, 0.f}, 180.f, {}, 1500.f, false); y.Run(0.05f); y.Of(y.d.boss.fighter).cool = 999.f; return y.d.boss.fighter; }
/** Everything the world did for him, by tag. */
inline int Used(const StandIn& w, const char* tag) { int n = 0; for (const ab::ThingAsk& q : w.used) { n += std::string(q.tag) == tag ? 1 : 0; } return n; }
/** Holds a guard while somebody strikes, and does not let go of it. */
inline void Stand(Yard& y, float seconds) { y.in.guard = true; y.in.guardHeld = true; y.Run(seconds); }
/** He begins the first thing he can do, whatever he would rather have done: a chant, a shot. */
inline void Begins(Yard& y, int id) { ab::Fighter& f = y.Of(id); f.mv = &ab::GetFoe(f.kind).moves[0]; f.mvIndex = 0; f.act = ab::Act::Attack; f.t = 0.f; f.hold = f.mv->total; f.serial = 95000u + static_cast<uint32_t>(id) + static_cast<uint32_t>(y.log.size()); }
/** The guard goes up when what flies at him is almost there. */
inline void ParryShot(Yard& y) { for (int i = 0; i < 200 && !y.d.shots.empty() && ab::Dist2D(y.d.shots[0].pos, y.d.hero.pos) > 150.f; ++i) { y.Tick(); } y.in.guard = y.in.guardHeld = true; y.Tick(); y.Run(0.14f); y.in.guardHeld = false; y.Run(0.1f); }
