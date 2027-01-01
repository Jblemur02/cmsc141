// What stands between the camera and Ren without being in the way, and from how far each piece is still worth drawing.
#include "ab/World.h"
#include <array>

namespace ab
{
namespace
{
constexpr float kSquare = 800.f;
int64_t SquareOf(float x, float y) { return (static_cast<int64_t>(std::floor(x / kSquare)) << 32) ^ (static_cast<int64_t>(std::floor(y / kSquare)) & 0xffffffffll); }
struct Girth { bool slim = false; float round = 0.f; };
/** A post, a sign, a lantern stand or a pole. Every solid part of it is narrow both ways or a board, and there is not much hanging from it. */
Girth GirthOf(Piece p)
{
	const KitMesh& k = GetPiece(p);
	const float x = k.hi.x - k.lo.x, y = k.hi.y - k.lo.y, z = k.hi.z - k.lo.z;
	// Nothing below the height of his belt ever hides him, and the camera goes over it.
	if (k.parts.empty() || z < 90.f || z > 1200.f || std::max(x, y) > 330.f) { return {}; }
	bool slim = !k.solids.empty() || std::min(x, y) < 60.f || std::max(x, y) < 120.f;
	for (const Hull& h : k.solids)
	{
		const float a = h.hi.x - h.lo.x, b = h.hi.y - h.lo.y, tall = h.hi.z - h.lo.z;
		const bool post = a <= 72.f && b <= 72.f, board = std::min(a, b) <= 46.f && std::max(a, b) <= (std::min(a, b) <= 26.f ? 210.f : 130.f), foot = h.hi.z < 95.f && std::max(a, b) <= 170.f, arm = tall <= 34.f && std::min(a, b) <= 34.f, head = h.lo.z > 190.f && std::max(a, b) <= 110.f;
		slim = slim && (post || board || foot || arm || head);
	}
	return {slim, slim ? std::max({std::fabs(k.lo.x), std::fabs(k.hi.x), std::fabs(k.lo.y), std::fabs(k.hi.y)}) : 0.f};
}
const std::array<Girth, kPieces>& Girths()
{
	static const std::array<Girth, kPieces> all = [] { std::array<Girth, kPieces> g; for (int i = 0; i < kPieces; ++i) { g[static_cast<size_t>(i)] = GirthOf(static_cast<Piece>(i)); } return g; }();
	return all;
}
} // namespace

bool Slim(Piece p) { return Girths()[static_cast<size_t>(p)].slim; }

void World::FindSlim()
{
	slim.clear();
	for (size_t i = 0; i < items.size(); ++i) { if (Slim(items[i].piece)) { slim[SquareOf(items[i].pos.x, items[i].pos.y)].push_back(static_cast<int>(i)); } }
}

void World::Between(const Vec3& eye, const Vec3& feet, std::vector<int>& out, float tall) const
{
	out.clear();
	const Vec3 lo{std::min(eye.x, feet.x) - 350.f, std::min(eye.y, feet.y) - 350.f, 0.f}, hi{std::max(eye.x, feet.x) + 350.f, std::max(eye.y, feet.y) + 350.f, 0.f};
	const Vec3 to = Flat(feet - eye);
	const float len = std::max(Len(to), 1.f);
	for (float x = lo.x; x < hi.x + kSquare; x += kSquare)
	{
		for (float y = lo.y; y < hi.y + kSquare; y += kSquare)
		{
			const auto it = slim.find(SquareOf(std::min(x, hi.x), std::min(y, hi.y)));
			if (it == slim.end()) { continue; }
			for (const int i : it->second)
			{
				const Placement& p = items[static_cast<size_t>(i)];
				if (!layers.test(static_cast<size_t>(p.layer)) || std::find(out.begin(), out.end(), i) != out.end()) { continue; }
				const KitMesh& k = GetPiece(p.piece);
				const float round = Girths()[static_cast<size_t>(p.piece)].round * std::max(p.scale.x, p.scale.y);
				const Vec3 at = Flat(p.pos - eye);
				// It counts from a little behind the lens to a little before him. What he leans on himself stays as it is.
				const float along = Dot(at, to) / len, across = std::fabs(at.x * to.y - at.y * to.x) / len;
				if (along < -20.f - round || along > len - 45.f) { continue; }
				// Between his shoulders as they look from there, and between his feet and his hair.
				const float share = Clamp01(along / len), low = Lerp(eye.z, feet.z + 10.f, share), high = Lerp(eye.z, feet.z + tall, share);
				if (across > round + 34.f * share + 8.f || p.pos.z + k.hi.z * p.scale.z < std::min(low, high) - 10.f || p.pos.z + k.lo.z * p.scale.z > std::max(low, high) + 10.f) { continue; }
				out.push_back(i);
			}
		}
	}
	std::sort(out.begin(), out.end());
}

void DrawReach(Piece p, float& fades, float& gone)
{
	const KitMesh& k = GetPiece(p);
	const float size = Len(k.hi - k.lo), light = k.glows.empty() ? 1.f : 2.f;
	fades = gone = 0.f;
	if (p == Piece::Karst || k.parts.empty()) { return; }                 // they are the horizon
	// Small things go when they are about seven pixels high, large ones when they are four: a roof still makes a line against the sky. Whatever glows is seen much farther than its size.
	gone = (size < 500.f ? std::max(size * 150.f, 9000.f) : size * Lerp(150.f, 230.f, Clamp01((size - 500.f) / 500.f))) * light;
	// Blades and stalks fill a fraction of their box, and there are thousands of them.
	bool stalks = k.solids.empty() && light == 1.f;
	for (const MeshPart& m : k.parts) { stalks = stalks && GetMat(m.mat).pattern == Pattern::Foliage; }
	if (stalks) { gone = std::max(gone * 0.4f, 9000.f); }
	fades = gone * 0.8f;
}
} // namespace ab
