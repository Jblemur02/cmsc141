#pragma once
#include "ab/Duel.h"

namespace ab
{
// The blows a signature is built from. Times are seconds in the move, angles degrees from where he looks, reach cm.
AFTERBELLRULES_API Strike ArcOf(float t0, float t1, float a0, float a1, float reach, float damage, float guard, int flags = SF_None, float push = 220.f);
AFTERBELLRULES_API Strike ThrustOf(float t0, float t1, float reach, float half, float damage, float guard, int flags = SF_Thrust, float push = 260.f);
AFTERBELLRULES_API Strike DiscOf(float t0, float t1, float ahead, float radius, float damage, float guard, int flags = SF_Heavy, float push = 260.f);

/**
 * What every signature can do, whether the weapon cuts or shoots. MeleeCall and RangedCall add what they are told.
 *
 * Every verb keeps four promises, so that a signature does not have to think of them:
 *  - a guardian is never moved, bound, disarmed or knocked out of a phase. Where it says so he loses some posture instead;
 *  - only foes are touched. Friends, townspeople and wild animals are not in this list at all;
 *  - nothing here wakes anybody except Hurt, Blast, Ring, Send, Burn and Sound: whoever is tripped, bound or revealed unaware stays so;
 *  - pictures and sounds go through the weapon's own row in ab/ArmSheet.h, which knows the option for reduced flashes.
 */
struct AFTERBELLRULES_API SignCall
{
	Duel& duel;
	const HeroInput& in;
	Weapon weapon;
	bool real = true;                // false while a reticle only asks what would happen: spend nothing, tell nobody
	SignCall(Duel& d, const HeroInput& i, Weapon w) : duel(d), in(i), weapon(w) {}

	Hero& Ren() const { return duel.hero; }
	/** What this weapon remembers. See SignMemory for when it is cleared. */
	SignMemory& Mem() const { return duel.memory[weapon < Weapon::Count ? static_cast<int>(weapon) : 0]; }

	// ---- Ready, and gone off. Every signature uses these two: they are its cue, its glow and its default trial.
	/** The signature waits for its moment. The blade glows and a sound tells it. Calling it again only renews the time. */
	void Arm(float seconds = 1e6f);
	bool Armed() const { return Mem().armed > 0.f; }
	/** It happens now, at this place. Give the foe it happened to, so that a practice post does not count for the trial. */
	void GoOff(const Vec3& at, const Fighter* f = nullptr);
	/** It is not ready any more, and nothing came of it. */
	void Fade();

	// ---- Telling.
	void Tell(Ev e, const Vec3& pos, const Vec3& dir = {}, int a = 0, int b = 0, float v = 0.f, const char* tag = "");
	/** Any sound by its name in Sounds(): "splash", "latch", "hit_ice". */
	void Play(const char* sound, const Vec3& pos, float pitch = 1.f);
	/** Heard once by every foe this near. */
	void Sound(const Vec3& pos, float carries);

	// ---- Harm.
	/** Extra harm to one foe. Echo harm never sets off anything else. */
	void Hurt(Fighter& f, float damage, float guard, bool echo);
	/** Everyone within `radius`, at once. They are thrown outward by `push`. Returns how many. */
	int Blast(const Vec3& pos, float radius, float damage, float guard, float push = 200.f, int skip = -1);
	/** A strike that lands `after` seconds from now. It follows the foe, or stays at `pos` when there is none. */
	void Ring(const Vec3& pos, const Fighter* f, float after, float radius, float damage, float guard, const char* tag);
	/** A projectile. It takes no ammunition and leaves none behind. Set pos, vel, damage, guard and life. */
	void Send(Shot s);
	void Stagger(Fighter& f, float seconds, float bossGuard);

	// ---- What can be done to a foe. False when this one cannot have it done to him; a guardian then loses `kBossToll` posture.
	/** An ordinary foe who can be moved about: no guardian, no elite, no spirit without a body, and nobody already held. */
	static bool Movable(const Fighter& f);
	/** He slides about a sixth of `speed`. Elites go half as far. */
	bool Push(Fighter& f, const Vec3& dir, float speed);
	/** So many centimetres towards Ren, and never past him. */
	bool Pull(Fighter& f, float cm);
	/** Off his feet for `seconds`. */
	bool Trip(Fighter& f, float seconds);
	/** Breaks off what he was about to do. He cannot strike or shoot for `seconds`. */
	bool Disarm(Fighter& f, float seconds);
	/** Holds his feet where they are. He can still strike whoever comes near. */
	bool Pin(Fighter& f, float seconds);
	/** Slower steps and slower wind-ups. */
	bool Slow(Fighter& f, float seconds);
	/** He has lost sight of Ren: nothing from a distance, and no new attack, for `seconds`. */
	bool Daze(Fighter& f, float seconds);
	/** The shield is forced aside, so blows from the front count in full. The Marshal has it back within the second. */
	bool Bare(Fighter& f, float seconds);
	void Mark(Fighter& f, float seconds);
	void Reveal(Fighter& f, float seconds);
	void Burn(Fighter& f, float seconds);
	void Chill(Fighter& f, float seconds);
	void Wet(Fighter& f, float seconds);

	// ---- What can be asked about one.
	static bool Shielded(const Fighter& f) { return f.kind == Foe::Bulwark || f.role == Role::Shield || f.boss == Boss::SnowMarshal; }
	static bool Armoured(const Fighter& f) { return Shielded(f) || f.elite || f.kind == Foe::Halberdier; }
	static bool Shoots(const Fighter& f) { return f.kind == Foe::Slinger || f.kind == Foe::Musketeer || f.role == Role::Archer || f.role == Role::Musket; }
	static bool Double(const Fighter& f) { return f.kind == Foe::Copy; }
	static bool Ghostly(const Fighter& f) { return f.kind == Foe::Husk || f.kind == Foe::Veiled || f.hidden; }
	/** Running at Ren behind the point of his weapon. */
	static bool Charging(const Fighter& f);
	/** Before his blow, and during it. */
	static bool Winding(const Fighter& f) { return f.act == Act::Attack && f.mv && f.t < f.mv->FirstHit(); }
	static bool Swinging(const Fighter& f) { return f.act == Act::Attack && f.mv && f.t > f.mv->FirstHit() - 0.20f && f.t < f.mv->LastHit(); }
	/** The nearest living foe to a place. `wanted` may be null. */
	Fighter* Nearest(const Vec3& at, float reach, bool (*wanted)(const Fighter&) = nullptr, int skip = -1) const;
	/** Whether he can be seen from here, and is not behind a wall. */
	bool Seen(const Fighter& f) const;

	// ---- Ren.
	/** The nearest safe place on the way to `to`: never through a wall, over an edge, out of the arena or into somebody. False when he would not get anywhere. */
	bool Step(const Vec3& to, float seconds, float arc = 0.f);
	/** To a place beside a foe. 0 is where Ren stands now, 180 behind him, 90 to his left hand. */
	bool Round(const Fighter& f, float degrees, float seconds, float arc = 0.f);
	/** Blows from the front are taken on the guard for a moment, whatever his hands are doing. */
	void GuardFor(float seconds);
	/** Nothing touches him for a moment. */
	void Grace(float seconds);
	void Guard(float amount);
	void Heal(float amount);
	/** Takes echo charges. False, and nothing taken, when there are not enough. */
	bool Pay(int charges);
	void Gain(int charges);
	/** Best result so far towards a trial of the weapon's own (OwnTrial). */
	void Trial(int value);
	/** The number of the chosen modifier, when it is one that this signature reads itself (ModEffect::Sign), or `none`. */
	float Mod(float none, ModEffect e = ModEffect::Sign) const;
	float Random(float a, float b);

	// ---- The ground.
	/** Both return the mark so that `slows`, `hides`, `stops`, `most` and `kind` can be set on it at once. */
	GroundMark& Line(const Vec3& a, const Vec3& b, float half, float seconds);
	GroundMark& Patch(const Vec3& at, float radius, float seconds);
	/** Takes up everything this weapon has left behind. */
	void Lift();
	bool Rain() const { return duel.raining; }
	bool Water() const { return duel.hero.wading; }
	bool Snow() const { return duel.freezing; }
	bool On(Region r) const { return duel.country == r; }
	/** Open sky above him, and no rain or snow in it. */
	bool Sun() const;
	/** The SurfaceTag bits under his feet: ST_Beam, ST_Wire. */
	uint32_t Under() const;
	/** What solid thing lies between two points: `pos`, `normal`, `dist` and `tags`. No `hit` when there is none. */
	RayHit Trace(const Vec3& from, const Vec3& to) const;
	/** How high the ground lies below a place, or -1e9 when there is none within `drop`. Two of these tell a slope or a ledge. */
	float Floor(const Vec3& from, float drop = 400.f) const;

	// ---- The world. Nothing may depend on an answer: without one the weapon simply fights.
	/** Is there a thing with this tag near this place, and may the weapon use it now? */
	bool Ask(const char* tag, const Vec3& at, float reach, WorldThing& out) const;
	/** Uses it. False when the world will not have it after all. */
	bool Use(const WorldThing& t, const Vec3& dir = {});
	/** Begins a falling cut for somebody who has not learned Rainfall, because some weapons live from it. False on the ground, in the middle of something, and for whoever can do it himself. */
	bool Fall();

private:
	bool Allows(Fighter& f);
};
/** Posture that a guardian loses where an ordinary foe would have been thrown about. */
constexpr float kBossToll = 10.f;
} // namespace ab
