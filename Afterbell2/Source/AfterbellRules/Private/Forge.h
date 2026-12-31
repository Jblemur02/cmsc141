#pragma once
#include "ab/ArmSheet.h"
#include "ab/Figure.h"

namespace ab
{
/** What a region makes its weapons of. */
struct Metalwork { Mat wood, back, metal, wrap, trim; };
Metalwork MetalworkOf(Weapon w);

/** What sits at the end of a handle or a pole. */
enum class HeadKind : uint8_t { Hammer, Block, Spike, Axe, Beard, Pick, Mace, Flanged, Bell, Lantern, Lens, Crescent, Fork, Trident, Hook, Anchor, Ring, Count };
/** What keeps his hand off the blade. */
enum class GuardKind : uint8_t { Disc, Cross, Cup, Swept, Wings, Bow, Square, Ring, Knot, Count };
/** The outline of a blade seen from the side. */
enum class Tip : uint8_t { Point, Clip, Square, Round, Fork, Notch };
struct Edge
{
	float from = 9.f, length = 80.f; // along the weapon, from the hand
	float bend = 0.f;                // cm that the tip hangs back. Negative turns it towards the edge, as in a sickle
	float wide = 2.f, end = 1.5f;    // half its width at the hand and before the tip
	float belly = 0.f;               // half width added in the middle, or taken away
	float thick = 0.45f;
	Tip tip = Tip::Point;
	bool both = false;               // sharp on both sides
	int teeth = 0;                   // along the edge
	float wave = 0.f;                // of a flamed blade, in cm
	float side = 0.f;                // cm beside the middle, for a second blade
};

/**
 * What a weapon is hammered from. The weapon lies along +X with his hand at 0, its edge towards +Y, and is seen from the side
 * along Z. Every tool draws at once. It starts from nothing: `Family()` lays the model of the family down first, which is where
 * bows and guns begin, because their strings and hammers are moved by the pose.
 *
 *	void SickleLook(Forge& f)
 *	{
 *		f.Grip(-9.f, 7.f);
 *		f.Pommel(-10.f, 2.6f);
 *		f.Blade({8.f, 46.f, -34.f, 2.4f, 1.2f, 1.6f});
 *		f.Guard(GuardKind::Ring, 7.f, 3.f);
 *		f.Tassel(-10.f, 16.f);
 *	}
 *
 * Forge::Reach() says where the tip belongs. Shields lie in the plane as well, with their middle on his arm at 0; pairs are
 * drawn once and held twice. Two weapons of one family have to differ from the side: test_signs says by how much.
 */
struct Forge
{
	Builder& b;
	Weapon weapon;
	Mat wood, back, metal, wrap, trim;   // of its region. Change them before drawing

	Forge(Builder& to, Weapon w);
	/** Where the tip has to lie for the cut on the screen to be the cut that lands. A few cm more or less do not show. */
	float Reach() const;

	/** A wound handle. */
	void Grip(float x0, float x1, float radius = 1.5f);
	void Pommel(float x, float size, HeadKind like = HeadKind::Count);
	/** A shaft with bands of metal. */
	void Pole(float x0, float x1, float radius = 2.f, int bands = 3);
	void Blade(const Edge& e) { Blade(e, metal); }
	void Blade(const Edge& e, Mat m);
	void Guard(GuardKind k, float x, float size);
	/** `turn` 1 looks to the edge, -1 to the back. */
	void Head(HeadKind k, float x, float size, float turn = 1.f);
	/** Any flat shape: its outline in cm, along and across, in either direction round. */
	void Flat(Mat m, const std::vector<Vec2>& outline, float thick, float z = 0.f);
	/** A ring in the plane of the blade, or across the handle. */
	void Hoop(Mat m, float x, float y, float radius, float thick, bool across = false);
	/** A round thing in the plane, thicker in the middle: a disc shield, a wheel, a mirror. */
	void Dish(Mat m, float x, float y, float radius, float deep, float hole = 0.f);
	void Teeth(Mat m, float x, float y, float radius, int n, float length, float lean = 0.f);
	void Spike(Mat m, const Vec3& from, const Vec3& to, float radius);
	void Knob(Mat m, const Vec3& at, float radius);
	/** Links hanging from one point to another, `sag` cm deep in the plane. */
	void Chain(const Vec3& from, const Vec3& to, float sag, float link = 3.f);
	void Rope(const Vec3& from, const Vec3& to, float sag, float radius = 0.7f) { Rope(from, to, sag, radius, Mat::Rope); }
	void Rope(const Vec3& from, const Vec3& to, float sag, float radius, Mat m);
	void Bands(float x0, float x1, int n, float radius, Mat m);
	/** Cloth that hangs in the plane from the back of the weapon. */
	void Streamer(float x, float y, float length, float width, Mat m);
	void Tassel(float x, float length) { Tassel(x, length, wrap); }
	void Tassel(float x, float length, Mat m);
	/** Draws a part somewhere else: mirrored across the handle first, then turned, then moved. For spokes, second heads and pairs. */
	void Place(const std::function<void(Forge&)>& part, float x, float y, float degrees, bool mirrored = false);
	/** The family's own model, to add to. */
	void Family();
};

/** What a weapon looks like without a look of its own: the model of its family, or a bow or a gun built from its table. In FigureParts.cpp. */
void FamilyGear(Gear g, Builder& b);
/** The model of a weapon with a look of its own. False when it has none. */
bool ForgeGear(Gear g, Builder& b);
} // namespace ab
