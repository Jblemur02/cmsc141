#pragma once
#include "ab/Kit.h"
#include "ab/Horse.h"
#include "ab/Stride.h"
#include <array>

namespace ab
{
struct Thing;

/** Everyone who can be drawn. */
enum class Look : uint8_t
{
	Ren, Sister, Town0, Town1, Town2, Town3, Town4, Town5, Cat, Deer, Gull, Shade,
	Watchman, Halberdier, Slinger, Chanter, Hound, Bulwark, Veiled, Husk, Singer, Dummy,
	Bellkeeper, SilkWidow, AntlerKing, MothOracle, PorcelainRegent, KeelEater, KilnSaint, GlassDancer, SnowMarshal, MuteChoir, GateSculptor, LastFerryman,
	LockWarden, BasketMaker, SandAuditor, CopperHerdsman, PillarBearer, CaveListener, Graftmother, WaxNotary, Lensmaker, ReefKnight, Archivist, KeeperOfFares,
	Sable, Bracken, Rill, Flint, Slate, Veil,            // the mounts, in the order of Mount
	CopperBull, Count
};
constexpr int kLooks = static_cast<int>(Look::Count);

/** Rigid body parts. Limbs hang along -Z from their joint, X points forward. Animals use the arms as front legs. */
enum class Joint : uint8_t
{
	Pelvis, Chest, Head, ArmL, ForeL, HandL, ArmR, ForeR, HandR, LegL, ShinL, FootL, LegR, ShinR, FootR, Grip, GripL, Back, Tail,
	ArmL2, ForeL2, HandL2, ArmR2, ForeR2, HandR2, ArmL3, ForeL3, HandL3, ArmR3, ForeR3, HandR3,
	Jaw, LidL, LidR, Tail1, Tail2, Tail3, Hang1, Hang2, Hang3, Hang4, Hang5, Hang6, Hang7, Hang8, Count
};
constexpr int kJoints = static_cast<int>(Joint::Count);
AFTERBELLRULES_API const char* JointName(Joint j);

/** Things that can be held. The first 150 are the Weapon list. The blade runs along +X from the hand, its edge faces +Y. */
enum class Gear : uint8_t
{
#define AB_ARM(Code, ...) Code,
#include "ab/Arms.inc"
#undef AB_ARM
	WatchSword, Halberd, Sling, Censer, TowerShield, Hook, Halo, Arrow, Bolt, Dart, Pebble, Ramrod, Quiver, BoltCase, ShotPouch,
	ReefPike, Ledger, MasonHammer, MasonChisel, AnchorChain, Count, None = Count
};
constexpr int kGears = static_cast<int>(Gear::Count);

/** Where the joint Back sits on the chest: what is carried there hangs from it. A body on disk has no bone of its own for it. */
const Vec3 kBackAt{-26.f, 0.f, 46.f};

struct Proportions
{
	float hip = 96.f, hipW = 9.f, waist = 16.f, shoulderZ = 33.f, shoulderW = 18.f, neck = 43.f;
	float upper = 29.f, fore = 27.f, thigh = 45.f, shin = 43.f, ankle = 8.f;
	float lean = 0.f;              // how far the chest sits in front of the hips
};
/**
 * Something that swings from a modelled guardian by itself: a pan of scales, a bell, the end of a stole. Measured in the figure, before its scale.
 * The skin follows it over one of the joints Hang1 to Hang8, or a loose part is put on that joint.
 */
struct Hanging
{
	Joint on = Joint::Count;       // what holds it. Count: not in use
	int after = -1;                // the link of a chain above this one, by its number. It then hangs from the end of that link, and `on` and `at` say nothing
	Vec3 at;                       // the hook, measured from the joint
	float length = 0.f;            // from the hook to where the weight is, straight down while the figure is modelled
	float air = 1.f;               // how much the air holds it: about 0.8 for a bell, 4 for cloth, 6 for paper
	float most = 75.f;             // degrees it may turn away from the joint's own down, or from the link above
	Vec3 out;                      // away from the body it lies against, seen from the joint. It never swings into that. Zero when there is nothing behind it
	float clear = 0.f;             // how far its end keeps from the bones of the legs. 0 for what does not hang there
};
constexpr int kHangs = 8;
constexpr Joint HangJoint(int i) { return static_cast<Joint>(static_cast<int>(Joint::Hang1) + i); }
struct FigureDef
{
	const char* id = "";
	Proportions p;
	float scale = 1.f;
	bool beast = false;            // four legs
	bool still = false;            // no legs to animate: posts and singers
	int arms = 2;
	int hands = 1;                 // 1, 2 or 3 as in WeaponDef
	Gear main = Gear::None, off = Gear::None;
	bool scarf = false, halo = false;
	bool mount = false;            // moved by a HorseRig instead of an Animator
	bool modelled = false;         // drawn as one skinned body. `parts` then only holds what is added to it.
	bool giant = false;            // that body has the longer skeleton: more arms, a jaw, two lids, a tail and things that swing
	Vec3 more[2] = {{-6.f, -3.f, 5.f}, {-6.f, -7.f, -11.f}}; // where the upper and lower arm pairs start, from the shoulder. Y points outward
	Vec3 jaw, lid, tail;           // hinges: of the jaw on the head, of the right lid, and where a tail leaves the pelvis. The left lid is its mirror image
	Joint lidOn[2] = {Joint::Chest, Joint::Chest}; // what carries the left and the right lid: furnace doors the chest, ears the head, fingers the hands
	Vec3 lidAxis{0.f, 0.f, 1.f};   // what the right one turns about, seen from there
	float lidTurn = 118.f;         // degrees from the way it is modelled to open
	float lidShut = 0.f;           // and to shut. Doors are modelled shut. A hand is modelled half open, because its fingers do not bend by themselves
	float lidRattle = 2.5f;        // degrees it shakes while it stands open
	std::array<Hanging, kHangs> hang; // filled from the front
	float links[3] = {0.f, 0.f, 0.f}; // lengths of the tail
	std::array<KitMesh, kJoints> parts;
	size_t Triangles() const { size_t n = 0; for (const KitMesh& k : parts) { n += k.Triangles(); } return n; }
};
AFTERBELLRULES_API const FigureDef& GetFigure(Look l);
/** The same figure as it is once its body has been sculpted, with everything that opens, swings or comes loose on it. For one that has its body already there is no difference. */
AFTERBELLRULES_API const FigureDef& SculptedFigure(Look l);
/** One of the twelve of the far shore. Each keeps what belongs to its sculpted body in a file of its own, see Private/Guardians.inc. */
constexpr bool FarGuardian(Look l) { return l >= Look::LockWarden && l <= Look::KeeperOfFares; }
AFTERBELLRULES_API const KitMesh& GetGear(Gear g);
AFTERBELLRULES_API Look LookOf(Foe f);
AFTERBELLRULES_API Look LookOf(Boss b);
AFTERBELLRULES_API Look LookOf(const Thing& t);
AFTERBELLRULES_API Look LookOf(Mount m);
/** What a weapon puts in the left hand, if anything. */
AFTERBELLRULES_API Gear OffHandOf(Weapon w);
/** The one of the first thirteen, or of the soldiers' arms, that is held, swung and put away the same way. */
AFTERBELLRULES_API Gear GripOf(Gear g);
/** The family of a weapon that is fired or thrown. */
AFTERBELLRULES_API Style StyleOf(Gear g);
/** The ends of the limbs of a bow or crossbow, and the middle of its string at rest. False for everything else. */
AFTERBELLRULES_API bool BowTips(Gear g, Vec3& top, Vec3& low, Vec3& rest);
/** The model of that bow with the string drawn back to `nock`, measured from the hand like everything else. `top` and `low` say where the ends of its limbs went. False for everything that has no string. */
AFTERBELLRULES_API bool BendBow(Gear g, const Vec3& nock, std::vector<MeshPart>& out, Vec3& top, Vec3& low);
/** The model of a projectile in flight or in a wall. */
AFTERBELLRULES_API Gear FlightOf(Ammo a, Weapon w);

/** A ranged weapon in the hands, as far as it can be seen. */
struct Aiming
{
	Style style = Style::None;
	float up = 0.f, pull = 0.f, pitch = 0.f;   // 0..1 on its way to the shoulder, 0..1 of the string, degrees above level
	float since = 9.f;                         // seconds since the last shot
	int stage = 0;                             // of the reload
	float load = 0.f;                          // 0..1 through that stage
};
/** Everything the body needs to know about the frame. Built from the rules by the helpers below. */
struct PoseInput
{
	Vec3 pos, vel;
	float yaw = 0.f;
	Act act = Act::Free;
	float t = 0.f, hold = 0.f;     // time in the act, and its length
	const Move* move = nullptr;
	Gait gait = Gait::Ground;
	float gaitT = 0.f, gaitHold = 0.f;
	bool grounded = true, talking = false, armed = true;
	Vec3 wall, ledge;
	bool hasHold = false;
	float look = 0.f;              // extra head turn in degrees
	float arms[3] = {1.f, 1.f, 1.f}; // the Regent's arm pairs, 0 when broken
	float awake = 0.f;
	Gear main = Gear::None, off = Gear::None;
	int hands = 1;
	const HorseRig* horse = nullptr; // under the rider, already moved this frame
	float twist = 0.f;             // how far a rider turns to strike
	bool low = false, gentle = false, carried = false, loaded = false; // crouched, a knockout, across a shoulder, and the one who carries
	Way way = Way::None;           // of a takedown
	bool bears = false;            // something in both hands, held before the chest
	Aiming aim;
	int stance = 0;                // of a guardian who shows what he will allow
	float vent = 0.f;              // how far the lids stand open
	bool lefty = false;            // the left hand strikes: with its own blade when there are two, or else the weapon goes over to it
};
AFTERBELLRULES_API PoseInput PoseOf(const Hero& h, const Stride& s);
AFTERBELLRULES_API PoseInput PoseOf(const Fighter& f, const BossFight* boss = nullptr);

/** Bones of a modelled body: the first fifteen joints, then one between each pair of neighbours that takes half of the turn, so that elbows and shoulders keep their shape. */
constexpr int kMainBones = 15, kBones = 29;
AFTERBELLRULES_API const char* BoneName(int i);
/** Fills the bones after the first fifteen from the fifteen. Used for the pose a body was modelled in and for every pose after it. */
AFTERBELLRULES_API void HalfBones(std::array<Frame3, kBones>& bones);
/** A guardian's skeleton begins with the same 29 and goes on: twelve for two more pairs of arms, jaw, lids and tail, then the half bones of those arms, then eight that swing. A file holds those that are joints, and may leave out the last eight. */
constexpr int kGiantFew = 33, kGiantMain = kGiantFew + kHangs, kGiantBones = 59 + kHangs;
AFTERBELLRULES_API void HalfBones(std::array<Frame3, kGiantBones>& bones);
/** The joint that moves a bone, or Count for a half bone. */
AFTERBELLRULES_API Joint BoneJoint(int bone);
/** The bone that a joint in a file belongs to. */
constexpr int GiantBone(int inFile) { return inFile < kMainBones ? inFile : inFile < kGiantFew ? inFile + (kBones - kMainBones) : inFile - kGiantFew + (kGiantBones - kHangs); }

/** A strip of cloth that trails behind its anchor. World space. */
struct AFTERBELLRULES_API Ribbon
{
	std::vector<Vec3> p, old;
	float link = 12.f, width = 15.f;
	float fold = 0.f;                       // how deep it creases across its width. 0 is a flat strap
	float clock = 0.f;
	void Start(const Vec3& at, int links, float spacing, float w);
	void Tick(float dt, const Vec3& at, const Vec3& away, const Vec3& wind, float floor, const Vec3& body, float keep);
};

/** One Hanging in motion. World space. */
struct AFTERBELLRULES_API Pendulum
{
	/** What it may not touch: the ground, and two legs from hip over knee to ankle. */
	struct Around { float floor = -1e9f; float clear = 0.f; Vec3 leg[2][3]; };
	Vec3 hook, dir{0.f, 0.f, -1.f}, vel;    // where it hangs, which way its end is, and how fast that end moves
	/** Hangs still, as far as what is around it allows. `axis` is the way it may not leave by more than `most` degrees. `out` as in Hanging, but in the world, and so are the lengths. */
	void Rest(const Hanging& h, const Vec3& at, float length, const Vec3& axis, const Vec3& out, const Around& a);
	void Tick(float dt, const Hanging& h, const Vec3& at, float length, const Vec3& axis, const Vec3& out, const Around& a, const Vec3& wind);

private:
	Vec3 Keep(const Hanging& h, const Vec3& want, float length, const Vec3& axis, const Vec3& out, const Around& a) const;
};

/** All the numbers a pose is made of, so any two can be blended. Hands are measured from the chest joint, feet from the ground. */
struct Stance
{
	Vec3 hip, pelvis, chest, head;          // offset, then angles as pitch, yaw, roll
	Vec3 hand[2], foot[2];                  // left, right
	Vec3 blade, edge, blade2;
	Vec3 rein[2];                           // where the thumb of a hand that holds a rein points. As long as the hand is closed: 0 to 1
	Vec3 whole;                             // turns the entire figure about its middle
	float toe[2] = {0.f, 0.f};
	float elbow = 0.f, elbowL = 0.f;        // 0 hangs, 1 lifted
	float knees = 0.f;                      // 1 round the ribs of a horse
	float join = 0.f;                       // left hand sits on the shaft
	float pivot = 90.f, lift = 0.f;
	float lefty = 0.f, slide = 0.f;         // 1 when the left hand leads and has the weapon, held this far along it
	float nock = 0.f;                       // 1 while the string is drawn: the bow stands square to the hand that draws it
};

/** Turns rules state into joint frames. One per visible character. Frames are relative to the feet, X forward. */
class AFTERBELLRULES_API Animator
{
public:
	std::array<Frame3, kJoints> joints;
	Ribbon scarf[2];
	float scale = 1.f;
	int footfalls = 0;               // grows each time a foot lands

	/** `as` stands in for the figure in the book, for tools and tests. */
	void Reset(Look l, const FigureDef* as = nullptr) { look = l; made = as; fresh = true; phase = mouth = lids = 0.f; for (float& w : whip) { w = 0.f; } for (Broken& b : loose) { b = {}; } }
	void Tick(float dt, const PoseInput& in, const IWorldProbe* probe = nullptr);
	/** Frame of a joint in the world. */
	Frame3 World(Joint j) const;
	/** All bones of a modelled guardian in the world. */
	void Bones(std::array<Frame3, kGiantBones>& out) const;
	/** True while the lower halves of an arm pair lie on the ground or fly back. 0 is the main pair, 1 the upper and 2 the lower. */
	bool Shed(int pair) const { return pair >= 0 && pair < 3 && loose[static_cast<size_t>(pair * 2)].away; }
	/** Where a rein enters a fist: under the little finger. */
	Vec3 Rein(bool left) const;
	/** Ends of the main blade, for trails. */
	void Blade(Vec3& a, Vec3& b) const;
	Look Who() const { return look; }

private:
	void Solve(const Stance& s, const FigureDef& d);
	void Beast(const PoseInput& in, const FigureDef& d);
	void Sit(Stance& s, const PoseInput& in, const FigureDef& d, float w) const;
	Stance Want(const PoseInput& in, const FigureDef& d, float& rate);
	Stance Rest(const PoseInput& in, const FigureDef& d) const;
	void Strike(Stance& s, const PoseInput& in, const FigureDef& d) const;
	void More(float dt, const PoseInput& in, const FigureDef& d);
	void Bear(const FigureDef& d);
	void Fall(float dt, const PoseInput& in, const FigureDef& d, const IWorldProbe* probe);
	void Drag(float dt, const PoseInput& in, const FigureDef& d);
	void Swing(float dt, const PoseInput& in, const FigureDef& d);
	void Limb(const Vec3& a, const Vec3& target, float l0, float l1, const Vec3& pole, Joint upper, Joint lower, Joint end, const Vec3& fwd, bool leg);

	Look look = Look::Ren;
	const FigureDef* made = nullptr;
	bool fresh = true;
	float phase = 0.f, clock = 0.f, climb = 0.f, drop[2] = {0.f, 0.f}, run = 0.f;
	float crouch = 0.f, duck = 0.f;
	Stance now;
	Vec3 at, lastPos, swing;                // swing: from where she was to the saddle, or back, while it fades
	bool rode = false;
	float swingT = 9.f;
	float facing = 0.f;
	Gear held = Gear::None, stowed = Gear::None;
	/** A forearm that broke off, in the world. */
	struct Broken { bool away = false, down = false; float back = 0.f, t = 0.f; Vec3 pos, vel, spin; Mat3 m, hand; };
	std::array<Broken, 6> loose;
	float mouth = 0.f, lids = 0.f, whip[3] = {0.f, 0.f, 0.f}, drag[3] = {0.f, 0.f, 0.f}; // drag: where the links of a tail point, in the world
	std::array<Pendulum, kHangs> hung;
	Vec3 claw[4], point[4];                 // hands of the further arms and the blades in them, measured from the chest
	Vec3 elbow[6];                          // to which side each arm bends
	float elbowMost = 360.f;                // degrees an elbow may swing in this frame
	Mat3 wrists[2];                         // how the left and the right hand lay, seen from the chest
	float wristMost = 360.f;                // degrees a hand may turn in this frame
};
/** Length of a held thing from the hand to its tip. */
AFTERBELLRULES_API float GearReach(Gear g);
} // namespace ab
