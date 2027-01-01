#pragma once
#include "ab/Cast.h"

namespace ab
{
struct Tint { float r = 1.f, g = 1.f, b = 1.f, a = 1.f; };
/** Glow is round and additive, Streak fades across its width and is additive, Smoke is round and translucent. */
enum class Sheet : uint8_t { Glow, Streak, Smoke, Count };
/** The colour an element has in the air. */
AFTERBELLRULES_API Tint ElementTint(Element e);
struct FxVertex { Vec3 p; Vec2 uv; Tint c; };

/**
 * Sparks, blade trails, warning rings, spirit light and weather. Everything is a list of quads, four corners each,
 * so any renderer can draw it and low settings never lose a combat cue.
 */
class AFTERBELLRULES_API Effects
{
public:
	static constexpr size_t kQuads[3] = {1400, 1100, 500};   // most that Build will write per sheet
	std::vector<FxVertex> quads[3];
	float density = 1.f;             // weather and dust only, from the effects setting
	bool softFlash = false;          // accessibility: no full bright flashes
	Vec3 glint;                      // where a weapon has flashed last

	/** Brightest bolt or shot on screen, 0 to 1, and where it struck. The host lights the street with it. `powder` tells a shot from a bolt. */
	float Flash(Vec3& at, bool* powder = nullptr) const;
	/** How bright far lightning makes the whole sky, 0 to 1. */
	float Lightning() const { return sheet * (softFlash ? 0.2f : 1.f); }

	void Clear();
	void Tick(float dt, const Game& g, const Cast& cast);
	void Build(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g);

private:
	struct Mote { Vec3 p, v; float age = 0.f, life = 1.f, size = 4.f, grow = 0.f, drag = 0.f, fall = 0.f, stretch = 0.f, flap = 0.f, drift = 0.f; Tint c; Sheet sheet = Sheet::Glow; };
	struct Loop { Vec3 c, n{0.f, 0.f, 1.f}; float r0 = 0.f, r1 = 100.f, age = 0.f, life = 0.4f, width = 12.f, gap = 0.f, turn = 0.f; Tint tint; };
	struct Bolt { Vec3 a, b; float age = 0.f, life = 0.16f, wide = 5.f, rough = 46.f; uint32_t dice = 0u; };
	struct Thread { Vec3 a, b; float age = 0.f, life = 0.4f; };
	struct Trail { int key = 0; float idle = 0.f, linger = 0.16f; bool live = false; Tint tint; std::vector<Vec3> a, b; std::vector<float> age; };
	void Sparks(const Vec3& at, const Vec3& dir, int n, const Tint& c, float speed, float size);
	void Fan(const Vec3& at, float yaw, float half, float reach, Element e);
	void Forked(const Bolt& l, const Vec3& eye);
	// FxPowers.cpp
	void Spill(const Vec3& at, float yaw, float half, float reach, int n);
	void Flames(const Vec3& at, int n, float radius, float tall);
	void PowerEvent(const Event& e, const Game& g);
	void PowerDrip(const Game& g);
	void PowerBuild(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g);
	/** The light of the mirrors, and a glint on whatever wants his hands. */
	void CraftBuild(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g);
	void Puff(const Vec3& at, int n, float size, const Tint& c, float speed);
	void Smoke(const Vec3& at, const Vec3& dir, int n, float size);
	void Rise(const Vec3& at, int n, float radius, const Tint& c);
	void Hoop(const Vec3& at, float r0, float r1, float life, float width, const Tint& c, const Vec3& n = {0.f, 0.f, 1.f}, float gap = 0.f, float turn = 0.f);
	void Line(const Vec3& a, const Vec3& b, float width, const Tint& c, const Vec3& eye);
	void Circle(const Vec3& c, const Vec3& n, float r, float width, const Tint& t, const Vec3& eye, float gap = 0.f, float turn = 0.f);
	void Marks(const Vec3& eye, const Game& g);
	void Dot3(Sheet s, const Vec3& p, float size, const Tint& c, const Vec3& right, const Vec3& up);
	void Strip(const Vec3& a, const Vec3& b, float w0, float w1, const Tint& c);
	bool ReedEvent(const Event& e, const Game& g);
	void ReedDraw(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g);
	bool DeltaEvent(const Event& e);
	void DeltaTick(const Game& g, const Cast& cast);
	void Delta(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g);
	void ArmEvent(const Event& e, const Game& g);
	void ArmTick(const Game& g);
	void ArmDraw(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g);
	void Falling(const Vec3& a, const Vec3& b, int n, int kind, float force);
	Vec3 edge[2];                    // of the blade in his hand
	float hot = 0.f;                 // how brightly it waits for its signature
	Vec3 fist[2];                    // of the Keeper of Fares, for the light on them
	float Rand() { seed = seed * 1664525u + 1013904223u; return static_cast<float>(seed >> 8) / 16777216.f; }
	float Rand(float a, float b) { return a + (b - a) * Rand(); }
	Vec3 Ball() { return Norm(Vec3(Rand(-1.f, 1.f), Rand(-1.f, 1.f), Rand(-1.f, 1.f)), {0.f, 0.f, 1.f}); }

	std::vector<Mote> motes;
	std::vector<Loop> loops;
	std::vector<Bolt> bolts;
	std::vector<Thread> threads;
	std::vector<Trail> trails;
	uint32_t seed = 77u;
	Vec3 glareAt;                    // the last shot, for the light it throws
	float clock = 0.f, drip = 0.f, sheet = 0.f, glare = 0.f;
};
} // namespace ab
