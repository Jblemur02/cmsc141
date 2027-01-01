// A bow gives way to its string. The model in the book is the bow at rest. From it this file makes the same bow with the string drawn back to any point.
#include "ab/Figure.h"

namespace ab
{
namespace
{
/** One limb as a line from the grip to its end, and the same line after it has bent. */
struct Arc
{
	static constexpr int kSteps = 24;
	float hold = 8.f, half = 60.f, drop = 0.f, most = 0.f;   // where it begins to give, where it ends, how far back its end sits, and how far the end turns (radians)
	Vec3 at[kSteps + 1];

	/** The curve at rest. Only what lies near it matters, so a line through the grip and the end will do for every bow. */
	Vec3 Rest(float s) const { return {drop * std::pow(s, 1.7f), hold + (half - hold) * s, 0.f}; }
	/** How much of the whole turn has been made there. Most of it is done near the grip, and the ends stay straight. */
	static float Share(float s) { return s * (1.5f - 0.5f * s); }
	void Turn(float whole)
	{
		most = whole;
		at[0] = Rest(0.f);
		for (int i = 0; i < kSteps; ++i)
		{
			const float s = static_cast<float>(i) / static_cast<float>(kSteps), e = static_cast<float>(i + 1) / static_cast<float>(kSteps);
			at[i + 1] = at[i] + Round(Rest(e) - Rest(s), most * Share((s + e) * 0.5f));
		}
	}
	/** Towards the archer: from across the bow to behind it. */
	static Vec3 Round(const Vec3& v, float a) { const float c = std::cos(a), k = std::sin(a); return {v.x * c - v.y * k, v.x * k + v.y * c, v.z}; }
	/** Carries a point of the model and the way it faces along. `y` has the sign of the upper limb. */
	void Move(Vec3& p, Vec3& n) const
	{
		if (p.y <= hold) { return; }
		const float s = std::min((p.y - hold) / (half - hold), 1.f), f = s * static_cast<float>(kSteps), a = most * Share(s);
		const int i = std::min(static_cast<int>(f), kSteps - 1);
		const Vec3 c = Mix(at[i], at[i + 1], f - static_cast<float>(i));
		p = c + Round(p - Rest(s), a); n = Round(n, a);
	}
	/** Bends until a string of its own length reaches from the end to `nock`. */
	void Meet(const Vec3& nock, float string)
	{
		float lo = 0.f, hi = 1.9f;
		Turn(0.f);
		if (Dist(at[kSteps], nock) <= string) { return; }
		for (int i = 0; i < 18; ++i) { const float mid = (lo + hi) * 0.5f; Turn(mid); (Dist(at[kSteps], nock) > string ? lo : hi) = mid; }
		Turn(hi);
	}
};
} // namespace

bool BendBow(Gear g, const Vec3& nock, std::vector<MeshPart>& out, Vec3& top, Vec3& low)
{
	Vec3 rest;
	if (!BowTips(g, top, low, rest)) { out.clear(); return false; }
	// A crossbow bends from the stock on, and its bow sits at the far end of it.
	const bool stock = StyleOf(g) == Style::Crossbow;
	const float string = Dist(top, rest), root = stock ? top.x + 7.4f : 0.f, rise = top.z;
	Arc up;
	up.hold = stock ? 6.5f : 8.f; up.half = top.y; up.drop = top.x - root;
	Arc down = up;
	const Vec3 base{root, 0.f, rise}, n = nock - base;
	up.Meet(n, string); down.Meet({n.x, -n.y, n.z}, string);
	const auto Move = [&](Vec3& p, Vec3& face)
	{
		const bool under = p.y < 0.f;
		if (std::fabs(p.y) <= up.hold) { return; }
		p = p - base;
		if (under) { p.y = -p.y; face.y = -face.y; }
		(under ? down : up).Move(p, face);
		if (under) { p.y = -p.y; face.y = -face.y; }
		p = p + base;
	};
	const KitMesh& kit = GetGear(g);
	if (out.size() != kit.parts.size()) { out = kit.parts; }
	for (size_t i = 0; i < out.size(); ++i)
	{
		const MeshPart& from = kit.parts[i];
		MeshPart& to = out[i];
		if (to.pos.size() != from.pos.size() || to.idx.size() != from.idx.size() || to.mat != from.mat) { to = from; }
		to.pos = from.pos; to.nrm = from.nrm;
		for (size_t k = 0; k < to.pos.size(); ++k) { Move(to.pos[k], to.nrm[k]); }
	}
	Vec3 none{1.f, 0.f, 0.f};
	Move(top, none); Move(low, none);
	return true;
}
} // namespace ab
