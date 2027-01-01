// The tools that armor is made with: surfaces wound around the body, domes over the head, leaves, horns and solid fittings.
#pragma once
#include "ab/Armor.h"
#include "ab/Kit.h"
#include <functional>

namespace ab
{
/** What a tool may measure against. One triangle of the body can belong to several. */
enum Over : uint32_t
{
	OverFace = 1u << 0, OverHair = 1u << 1, OverTorso = 1u << 2, OverSleeve = 1u << 3, OverSash = 1u << 4, OverFore = 1u << 5, OverWrist = 1u << 6,
	OverHand = 1u << 7, OverLegs = 1u << 8, OverBoot = 1u << 9, OverScarf = 1u << 10, OverSkull = 1u << 11
};
/** The body at its finest level, sorted for quick questions. */
struct Measures
{
	const SkinBody* ren = nullptr;
	struct Tri { uint32_t a, b, c, over; int8_t side; };
	std::vector<Vec3> pos;
	std::vector<Pull> pull;
	std::vector<uint32_t> over;                    // of each point
	std::vector<Tri> tris;
	// Points by cells of four centimetres.
	static constexpr float kCell = 4.f;
	Vec3 lo; int nx = 0, ny = 0, nz = 0;
	std::vector<std::vector<uint32_t>> cells;
	explicit Measures(const SkinBody& b);
	/** Weights of the body at a place: of its nearest points that belong to `mask`. */
	Pull Near(const Vec3& p, uint32_t mask, int side = 0) const;
	/** How far the body reaches from `at` in a direction, for a dome: the support of everything in `mask`. */
	float Reach(const Vec3& at, const Vec3& way, uint32_t mask) const;
};
/** Mixes two pulls. */
Pull Blend(const Pull& a, const Pull& b, float t);
inline Pull Bone(int i) { Pull p; p.which[0] = static_cast<uint8_t>(i); p.much[0] = 255; return p; }

/** One ring of a winding: its middle, the way it goes on, and the direction of angle 0 and of angle 90. */
struct Ring3 { Vec3 at, axis, front, side; };
/** A finished winding, kept so that fittings can sit on it. */
struct Shell
{
	int rows = 0, cols = 0;
	std::vector<Vec3> pos, nrm;
	std::vector<Pull> pull;
	/** v along the winding, h across it, both 0 to 1. */
	Vec3 At(float v, float h) const { return Read(pos, v, h); }
	Vec3 Out(float v, float h) const { return Norm(Read(nrm, v, h)); }
	Pull Hang(float v, float h) const { const int r = std::clamp(static_cast<int>(v * static_cast<float>(rows - 1) + 0.5f), 0, rows - 1), c = std::clamp(static_cast<int>(h * static_cast<float>(cols) + 0.5f), 0, cols); return pull[static_cast<size_t>(r * (cols + 1) + c)]; }
	Vec3 Read(const std::vector<Vec3>& from, float v, float h) const;
};
struct Winding
{
	std::vector<Ring3> path;
	uint32_t over = 0;                             // what it must go around
	int side = 0;                                  // -1 or 1: only his left or right
	float base = 0.f, lift = 0.6f;                 // smallest radius, and room between it and the body
	float a0 = -180.f, a1 = 180.f;                 // degrees from the front, positive toward `side` of the ring
	int cols = 48, rows = 14;
	float thick = 0.5f;                            // of its rim. 0 for none
	std::function<float(float u, float a, float r)> shape;   // the last word on a radius
	std::function<void(float u, float& a0, float& a1)> span; // or a range that changes along the way
	std::function<void(float a, float& u0, float& u1)> ends; // or ends that change around it
	std::function<Vec3(float u, float a, const Vec3& p)> move; // moves a finished point
	uint32_t follow = 0;                           // whose weights it takes, 0 for `over`
	int bone = -1;                                 // or the one bone it is fixed to
	std::function<Pull(const Vec3& p, const Pull& own)> hang; // or its own idea of it
	uint8_t shade = 205;
	float tile = 20.f;                             // cm of cloth in one picture
};
/** A long flat thing that grows from a place: a leaf, a feather, a scale, a strip of cloth. */
struct Frond
{
	Vec3 at, along, out;                           // where it starts, where it goes, and which way its face looks
	float length = 8.f, width = 3.f;
	float bend = 0.f;                              // degrees it turns toward -out by its tip
	float ridge = 0.25f;                           // how high its middle stands, as a share of its width
	float belly = 0.45f;                           // where it is widest
	float blunt = 0.f;                             // 0 a point, 1 as wide as its middle
	int rows = 7;
	Pull pull;
	uint8_t shade = 200;
};

class Tailor
{
public:
	Tailor(const Measures& m, int level) : on(m), lod(level) {}
	const Measures& on;
	const int lod;
	std::vector<SkinSheet> sheets;

	SkinSheet& Sheet(const std::string& name);
	/** A copy of part of his own clothes in another surface. `each` moves a point and says whether its triangles stay. */
	void Copy(Under what, const std::string& name, float grow, const std::function<bool(Vec3&, const Vec3&)>& each = nullptr, const char* only = nullptr);
	Shell Wind(const std::string& name, const Winding& w);
	/** Over the head: rows from latitude `l0` up to `l1`, degrees above the level of `at`. `span` gets the latitude. */
	struct Cap { Vec3 at{5.f, 0.f, 173.f}; uint32_t over = OverSkull; float l0 = -20.f, l1 = 90.f, lift = 1.f, thick = 0.5f; int cols = 48, rows = 16, bone = 2; std::function<float(float l, float a, float r)> shape; std::function<void(float l, float& a0, float& a1)> span; std::function<Vec3(float l, float a, const Vec3& p)> move; std::function<Pull(const Vec3& p, const Pull& own)> hang; uint8_t shade = 205; float tile = 20.f; };
	Shell Dome(const std::string& name, const Cap& c);
	void Grow(const std::string& name, const Frond& f);
	/** A piece laid on a shell: a board, a field of cords, a border, a patch of cloth. u runs down it and h across, both 0 to 1. */
	struct Patch
	{
		float v0 = 0.f, h0 = 0.f, v1 = 1.f, h1 = 1.f;  // the part of the shell under it
		int rows = 3, cols = 24;
		float thick = 0.5f;
		std::function<float(float u, float h)> off;     // how far it stands off the shell
		std::function<Vec2(float u, float h)> at;       // or another place on the shell than the straight one, as v and h
		std::function<float(float u, float h)> dark;    // 0 to 1, how much of the light gets there
		uint8_t shade = 205;
		float tile = 20.f;
		bool fine = false;                              // rows and cols are what they are at every level
	};
	Shell Lay(const std::string& name, const Shell& on, const Patch& p);
	/** A surface given by a formula, for what no body is under: a hat, a mask, a board. `out` is the way its outside looks. */
	struct Leaf
	{
		int rows = 8, cols = 24;
		std::function<Vec3(float u, float h)> at;
		std::function<Vec3(const Vec3& p)> out;
		std::function<Pull(float u, float h, const Vec3& p)> hang;
		float thick = 0.5f;
		std::function<float(float u, float h)> dark;
		uint8_t shade = 205;
		float tile = 20.f;
		bool closed = false, fine = false;
	};
	Shell Skin(const std::string& name, const Leaf& l);
	/** A flat thing with a ridge on both faces along a path: a horn of a crest, a blade, a ray. `wide` is its whole width at 0 to 1 of the way, and `face` the way it looks. */
	void Blade(const std::string& name, const std::vector<Vec3>& path, const std::function<float(float t)>& wide, const Vec3& face, float ridge, const Pull& p);
	/** A round horn, cord or twig along a path that starts at `r0` and ends at `r1`. */
	void Horn(const std::string& name, const std::vector<Vec3>& path, float r0, float r1, const Pull& p, int sides = 8, const std::function<Pull(float t)>& hang = nullptr);
	/** A cord along a line of a shell. `v` or `h` runs, the other stands still. */
	void Trim(const std::string& name, const Shell& s, float v0, float h0, float v1, float h1, float r, int steps = 48, float off = 0.f);
	void Studs(const std::string& name, const Shell& s, float v0, float h0, float v1, float h1, int count, float r);
	/** Solid things out of the building kit, in a frame of their own, all in one surface. */
	void Solid(const std::string& name, const Frame3& f, const Pull& p, const std::function<void(Builder&)>& make);
	void Plate(const std::string& name, const Shell& s, float v, float h, const Vec3& half, float off = 0.f, float turn = 0.f);
	/** A little lantern or charm on two links of cord, hanging from a place. */
	void Lamp(const std::string& frame, const std::string& light, const Vec3& at, float size, const Pull& p);
	int Detail(int n, int least = 4) const { const float k = lod == 0 ? 1.f : lod == 1 ? 0.6f : 0.34f; return std::max(least, static_cast<int>(static_cast<float>(n) * k + 0.5f)); }
	/** Trousers that are narrowed below the thigh, so that boots and greaves go over them. `cap` gives the widest radius around the leg at a height. */
	void Tuck(const std::string& name, const std::function<float(float z)>& cap);

private:
	Shell Close(const std::string& name, std::vector<Vec3> pos, std::vector<Pull> pull, int rows, int cols, bool closed, const Vec3* pole, float thick, uint8_t shade, float tile, const std::function<Vec3(const Vec3&)>& middle, const std::vector<Vec3>* facing = nullptr);
};

/** Rings along a straight line. `front` is made square to it. */
std::vector<Ring3> Line3(const Vec3& a, const Vec3& b, const Vec3& front, int n, bool mirror = false);
/** What is where on Ren as he was modelled. `s` is -1 for his left and 1 for his right. */
struct Limb3 { Vec3 shoulder, elbow, wrist, hip, knee, ankle; };
Limb3 LimbOf(const SkinBody& ren, int s);
/** Every set has its own hand. In ArmorLight.cpp, ArmorMedium.cpp and ArmorHeavy.cpp. */
void SewLight(Tailor& t, ArmorSet s, GearSlot g);
void SewMedium(Tailor& t, ArmorSet s, GearSlot g);
void SewHeavy(Tailor& t, ArmorSet s, GearSlot g);
/** The eight of the old schools, by set and not by weight. In ArmorYoroi.cpp, ArmorShinobi.cpp, ArmorRoad.cpp and ArmorMask.cpp. */
void SewYoroi(Tailor& t, ArmorSet s, GearSlot g);
void SewShinobi(Tailor& t, ArmorSet s, GearSlot g);
void SewRoad(Tailor& t, ArmorSet s, GearSlot g);
void SewMask(Tailor& t, ArmorSet s, GearSlot g);
} // namespace ab
