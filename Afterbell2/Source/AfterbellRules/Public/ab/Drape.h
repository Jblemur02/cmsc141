#pragma once
#include "ab/Figure.h"
#include "ab/Gear.h"
#include <vector>

namespace ab
{
/** Cloth that hangs from a piece of armor and moves by itself: the ends of a sash, a scarf, the tail of a coat, a fox's tail. Everything is measured from the joint that holds it. */
struct DrapeDef
{
	ArmorSet set = ArmorSet::Count;
	GearSlot slot = GearSlot::Head;
	int fitting = 0;               // from which stage of the fittings on it is there
	const char* cloth = "";        // one of the surfaces of that piece
	Joint on = Joint::Pelvis;
	Vec3 a, b;                     // the two ends of its upper edge
	Vec3 bow;                      // how far the middle of that edge stands off the line between them
	Vec3 way{0.f, 0.f, -1.f};      // where it hangs while he stands still
	int chains = 2, links = 8;
	float length = 50.f;
	float wide = 1.f;              // width of its lower end against the upper one
	float air = 1.f;               // how much the wind can do with it: 0.3 for a tassel, 1 for cloth, 2 for silk
	float off = 1.5f;              // room it keeps to the body under it
	float fold = 1.2f;             // depth of its creases
	int folds = 2;
	float point = 0.f;             // share of the length that the corners are shorter than the middle. Below 0 the middle is shorter
	float round = 0.f;             // thickness of a cord or a tail of fur. 0 for cloth
	float torn = 0.f;              // cm
};
AFTERBELLRULES_API const std::vector<DrapeDef>& Drapes();
/** Whether a set brings its own collar, so that Ren's scarf is tucked in while its chest piece shows. */
AFTERBELLRULES_API bool TucksScarf(ArmorSet s);

/** One DrapeDef in motion. World space. */
class AFTERBELLRULES_API Drape
{
public:
	const DrapeDef* def = nullptr;
	std::vector<Vec3> p, old;      // (links + 1) rows of `chains` points, from the edge down
	float clock = 0.f;
	/** What it lies on: round bars with a radius. */
	struct Bar { Vec3 a, b; float r; };
	/** The body in a pose, as bars. */
	static void Bars(const Animator& a, const PoseInput& in, std::vector<Bar>& out);
	void Tick(float dt, const DrapeDef& d, const Animator& a, const PoseInput& in, const std::vector<Bar>& bars);
	/** Two-sided triangles in world space. */
	void Mesh(MeshPart& out) const;

private:
	void Start(const DrapeDef& d, const Vec3* edge, const Vec3& way);
	void Step(float dt, const Vec3* edge, const Vec3& wind, const Vec3& out, float floor, const std::vector<Bar>& bars);
	void Keep(Vec3& q, const std::vector<Bar>& bars, const Vec3& out, float floor) const;
};
/** Everything that hangs from what somebody wears. */
struct AFTERBELLRULES_API Wardcloth
{
	std::vector<Drape> hung;
	/** `dress` and `fitting` as in Body. */
	void Tick(float dt, const int8_t dress[kGearSlots], const int8_t fitting[kGearSlots], const Animator& a, const PoseInput& in);
};
} // namespace ab
