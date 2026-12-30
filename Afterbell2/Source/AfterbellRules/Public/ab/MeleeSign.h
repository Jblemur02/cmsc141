#pragma once
#include "ab/SignCall.h"

namespace ab
{
enum class Button : uint8_t { Light, Heavy, Guard, Dodge, Sheathe };

/**
 * What the signature of a melee weapon is told, and what it may change. One of these is made for every call and thrown away
 * after it. What has to be remembered goes into `Mem()`. Only the fields named beside a hook in MeleeSign are filled in for it.
 * All the verbs are in ab/SignCall.h.
 */
struct AFTERBELLRULES_API MeleeCall : SignCall
{
	const WeaponDef& def;
	float dt = 0.f;
	// The swing he is in. In `swing` all of these may be changed, `move` too: it is a copy.
	Move* move = nullptr;
	float power = 1.f, rate = 1.f;   // times the damage, and how fast it runs
	int combo = 0;                   // which light of the row, 1 to 3. 0 for everything else
	bool heavy = false, finisher = false, plunge = false, sprint = false, mounted = false;   // the third light of a row is a finisher too
	bool counter = false;            // within the moment after a parry
	float held = 0.f;                // seconds the button was held before it
	bool perfect = false;            // a heavy let go on the flash, or a parry in the first half of its window
	int hits = 0;                    // foes this swing has struck so far
	// The blow, his or theirs.
	Fighter* foe = nullptr;          // null when nobody stands behind it, as with a trap or a stray shot
	Strike* blow = nullptr;          // a copy that may be changed: damage, guard, push, flags
	bool bare = false;               // strike: set it, and this blow goes past his shield
	bool spare = false;              // strike: set it, and this blow does not land at all
	float dealt = 0.f;
	bool killed = false, broke = false, turned = false;   // defeated, guard broken, the blow slid off a shield
	bool wasAware = true;
	Shot* shot = nullptr;
	Vec3 at, normal, dir;
	uint32_t surface = 0;            // SurfaceTag bits of the wall
	// The dodge.
	int side = 0;                    // -1 to his left, 1 to his right, 0 forward or back
	bool back = false;
	float dash = 1.f;                // times the distance
	float grace = 0.f;               // seconds longer that nothing touches him
	// The rest.
	Way way = Way::None;
	bool gentle = false, heard = false;
	bool on = false;
	Button button = Button::Light;
	GroundMark* mark = nullptr;

	MeleeCall(Duel& d, const HeroInput& i, Weapon w) : SignCall(d, i, w), def(GetWeapon(w)) {}
	/** Another swing at once, out of whatever he is doing. It does not ask `swing` again. False while he is staggered, down or busy with something that is not a fight. */
	bool Swing(const Move& m, bool isHeavy, bool isFinisher = false, float times = 1.f, float speed = 1.f);
	/** Breaks the swing off before it lands. */
	void Stop();
	/** Holds the swing where it is, and his feet with it, for the next slice. Call it from `hold` or `tick`. */
	void Wait();
	/** How much of his walk he keeps in this slice, 0 to 1, in a guard, a charge or a swing. Call it from `tick`. */
	void Walk(float share);
	/** Turns a falling cut in the air. Call it from `fall`. */
	void Steer(const Vec3& way, float speed);
};

/**
 * The hooks for weapon-specific signatures: one row of functions per weapon, all optional, filled in an ArmBook (ab/ArmSheet.h).
 * The comment says when a hook runs and what it finds in the call. A hook that returns a bool says true when the thing is spent:
 * then the ordinary rule for it does not run.
 *
 *	void PendulumMiss(MeleeCall& c)                      // a downward swing that hit nobody goes on into an upward one
 *	{
 *		if (!c.heavy || c.plunge) { return; }
 *		Move up = c.def.light[1];
 *		up.id = "pendulum_up"; up.clip = Clip::SlashUp; up.strikes = {ArcOf(0.16f, 0.30f, 40.f, -40.f, 330.f, 40.f, 30.f, SF_Heavy | SF_Launch, 60.f)};
 *		c.GoOff(c.Ren().pos);
 *		c.Swing(up, true);
 *	}
 */
struct MeleeSign
{
	// ---- Cutting.
	/** A swing is about to begin, after its button. Everything under "the swing" may be changed.
	 *  c.move->strikes[0].reach *= 1.4f; */
	void (*swing)(MeleeCall&) = nullptr;
	/** The blade is on a foe and the blow is not counted yet: `foe`, `blow`, `bare`, `spare`, `power`, `hits`. Once for each foe and strike.
	 *  if (c.Shielded(*c.foe) && c.Armed()) { c.bare = true; } */
	void (*strike)(MeleeCall&) = nullptr;
	/** It was counted: `foe`, `blow`, `at`, `dealt`, `killed`, `broke`, `turned`, `wasAware`. He may be dead already.
	 *  if (!c.killed && c.heavy) { c.Trip(*c.foe, 1.2f); } */
	void (*hit)(MeleeCall&) = nullptr;
	/** The whole swing is over, `hits` says how it went.
	 *  if (c.heavy && c.Water()) { c.Patch(c.Ren().pos + YawDir(c.Ren().yaw) * 200.f, 150.f, 4.f).slows = true; } */
	void (*cut)(MeleeCall&) = nullptr;
	/** The same moment, when it struck nobody and nothing. Before `cut`. */
	void (*miss)(MeleeCall&) = nullptr;
	/** The edge met a wall: `at`, `normal`, `surface`. Once a swing.
	 *  c.Blast(c.at, 160.f, 12.f, 10.f); */
	void (*wall)(MeleeCall&) = nullptr;
	/** The edge met a foe whose own weapon is coming down: `foe`. Before `strike`.
	 *  c.Disarm(*c.foe, 1.5f); */
	void (*clash)(MeleeCall&) = nullptr;
	/** Every slice of a falling cut before it lands. The landing itself is a swing with `plunge`.
	 *  if (Len2D(c.in.move) > 0.5f) { c.Steer(c.in.move, 900.f); } */
	void (*fall)(MeleeCall&) = nullptr;
	/** Every slice while the light or the heavy button is down, for as long as it is: `heavy`, `held`.
	 *  if (c.heavy && c.Ren().act == Act::Attack) { c.Wait(); } */
	void (*hold)(MeleeCall&) = nullptr;
	/** It was let go: `heavy`, `held`. The swing that comes out of a held heavy has begun by then. */
	void (*release)(MeleeCall&) = nullptr;
	/** A button went down, before the ordinary rules have looked at it: `button`. True uses it up.
	 *  if (c.button == Button::Heavy && c.Mem().clock[0] > 0.f) { c.Swing(half, true); return true; } return false; */
	bool (*press)(MeleeCall&) = nullptr;

	// ---- Keeping them off.
	/** A blow lands on the guard: `foe`, `blow` (his guard loses blow->guard), `dir` (the way it pushes him), and `shot` when it came through the air. True takes all of it.
	 *  c.Mem().value += c.blow->guard; return false; */
	bool (*block)(MeleeCall&) = nullptr;
	/** A parry: `foe`, `blow`, `shot`, `perfect`. After everything a parry always does.
	 *  if (c.foe) { c.Push(*c.foe, YawRight(c.Ren().yaw), 900.f); } */
	void (*parry)(MeleeCall&) = nullptr;
	/** A dodge begins: `dir`, `side`, `back`, `dash`, `grace`. True when the weapon has moved him itself.
	 *  if (c.side < 0) { c.Mem().step = 1; c.Arm(1.2f); } return false; */
	bool (*dodge)(MeleeCall&) = nullptr;
	/** A blow or a shot went through the dodge: `foe`, `shot`, `blow`.
	 *  c.Mem().at = c.Ren().pos; c.Arm(2.f); */
	void (*evade)(MeleeCall&) = nullptr;
	/** Every slice while something a foe has shot is coming at him, from three metres on: `shot`, `at`, and `foe` who sent it. True takes it out of the air.
	 *  To send it back, turn shot->vel, set shot->hero, and return false.
	 *  if ((c.shot->flags & SF_Fire) && c.Ren().act == Act::Guard) { c.Ren().burn = 0.f; return true; } return false; */
	bool (*incoming)(MeleeCall&) = nullptr;

	// ---- Echo and end.
	/** E, before the pincer. True uses the press up. Only for a moment of its own that can be seen: the pincer belongs to every weapon. */
	bool (*echo)(MeleeCall&) = nullptr;
	/** The pincer: `part` 0 it begins, 1 his own cut has landed, 2 the echo is about to strike. In 2 `foe` may be put to somebody else and `blow` changed. */
	void (*pincer)(MeleeCall&, int part) = nullptr;
	/** The shared echo stance on Q begins or ends: `on`. */
	void (*stance)(MeleeCall&) = nullptr;
	/** A foe fell to this weapon: `foe`, `finisher`, `heard` (somebody is awake to it). With `way` set it was a takedown, `gentle` when he only sleeps. */
	void (*kill)(MeleeCall&) = nullptr;

	// ---- The rest of the time.
	/** Drawn or put away: `on`. What it remembered is still there when it is put away. */
	void (*swap)(MeleeCall&) = nullptr;
	/** Every slice while it is in his hands, after he has moved. */
	void (*tick)(MeleeCall&) = nullptr;
	/** A foe has stepped into something this weapon left on the ground: `foe`, `mark`. Once for each foe. Also while it is put away.
	 *  c.Burn(*c.foe, 3.f); c.GoOff(c.foe->pos, c.foe); */
	void (*cross)(MeleeCall&) = nullptr;

	// ---- What the framework has to know.
	const char* asks = "";           // the tag of the thing in the world it can use, or nothing
	bool waits = false;              // nothing at all happens until the world has such a thing. The menu and the list say so
	bool keep = false;               // it remembers while it is put away. Otherwise a swap clears it

	bool Any() const { return swing || strike || hit || cut || miss || wall || clash || fall || hold || release || press || block || parry || dodge || evade || incoming || echo || pincer || stance || kill || swap || tick || cross; }
};
/** The row of a weapon. Empty for ranged weapons, for the ones with a transformation of their own, and for a muted one. */
AFTERBELLRULES_API const MeleeSign& MeleeOf(Weapon w);

/** For tests: the signature of this one weapon does nothing, everywhere, until it is set back to Weapon::Count. Ranged rows obey it too. */
AFTERBELLRULES_API Weapon& Muted();
struct Mute
{
	Weapon was;
	explicit Mute(Weapon w) : was(Muted()) { Muted() = w; }
	~Mute() { Muted() = was; }
	Mute(const Mute&) = delete;
	Mute& operator=(const Mute&) = delete;
};
} // namespace ab
