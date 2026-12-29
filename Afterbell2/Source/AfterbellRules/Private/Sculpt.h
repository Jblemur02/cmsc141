#pragma once
// Shapes given by a distance: below zero is inside. They melt into each other, and Builder::Blob turns the result into a mesh.
#include "ab/Kit.h"
#include <algorithm>
#include <cmath>

namespace ab
{
namespace sdf
{
inline float Melt(float a, float b, float k) { const float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - h * h * k * 0.25f; }
inline float Cut(float a, float b, float k) { return -Melt(-a, b, k); }
/** Not an exact distance, but close enough near the skin. */
inline float Egg(const Vec3& p, const Vec3& c, const Vec3& r)
{
	const Vec3 q = p - c, a(q.x / r.x, q.y / r.y, q.z / r.z), g(a.x / r.x, a.y / r.y, a.z / r.z);
	const float k = Len(a), n = Len(g);
	return n > 1e-6f ? k * (k - 1.f) / n : -std::min(r.x, std::min(r.y, r.z));
}
inline float Rod(const Vec3& p, const Vec3& a, const Vec3& b, float r0, float r1)
{
	const Vec3 d = b - a;
	const float t = Clamp01(Dot(p - a, d) / std::max(Dot(d, d), 1e-4f));
	return Len(p - a - d * t) - Lerp(r0, r1, t);
}
inline float Block(const Vec3& p, const Vec3& c, const Vec3& h, float round)
{
	const Vec3 q(std::fabs(p.x - c.x) - h.x + round, std::fabs(p.y - c.y) - h.y + round, std::fabs(p.z - c.z) - h.z + round);
	return Len({std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f)}) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) - round;
}
/** A shell of the given thickness round a shape's skin. */
inline float Shell(float d, float thick) { return std::fabs(d) - thick; }
inline Vec3 Mirror(const Vec3& p) { return {p.x, std::fabs(p.y), p.z}; }
} // namespace sdf

// Helpers of the building kit that more than one file uses.
void Card(Builder& b, Mat m, const Vec3& c, const Vec3& u, const Vec3& v, const Vec3& n);
void Tuft(Builder& b, Rng& r, const Vec3& at, float wide, float tall, int cards);

// Outworks.cpp
void RuinedArch(Builder& b);
void RuinedTower(Builder& b);
void LionPiece(Builder& b);
void SerpentBannerPiece(Builder& b);
void BellFramePiece(Builder& b);
void WatchTowerPiece(Builder& b);
void CrateStackPiece(Builder& b);
void CoveredCartPiece(Builder& b);
void ArmoryPiece(Builder& b);
void ScaffoldPiece(Builder& b);
void ChestPiece(Builder& b, bool open);
void SkiffPiece(Builder& b);

/** Parts of houses and trees from Pieces.cpp, for pieces that live in other files. */
namespace kit
{
void Plinth(Builder& b, float hx, float hy, float top, Mat m = Mat::Stone);
void Storey(Builder& b, float hx, float hy, float z0, float h, bool door, bool shopfront = false);
void Skirt(Builder& b, float hx, float hy, float z, float out, float drop);
void Posts(Builder& b, float hx, float hy, float z0, float z1, int nx, int ny, float r = 11.f);
void Window(Builder& b, const Vec3& c, const Vec3& out, float w, float h, bool lit = true);
void Rail(Builder& b, const Vec3& a, const Vec3& c, bool solid = true);
void Grow(Builder& b, Rng& r, const Vec3& from, const Vec3& dir, float len, float rad, int depth, Mat bark, Mat leaf, const Vec3& heart);
void Roots(Builder& b, Rng& r, Mat bark, float rad, float z = 0.f);
void Fire(Builder& b, Mat m, const Vec3& at, float wide, float tall);
} // namespace kit

// FarOrchardKit.cpp
void NameTreePiece(Builder& b);
void FruitTreePiece(Builder& b);
void GreatTreePiece(Builder& b);
void RootBridgePiece(Builder& b);
void RootRampPiece(Builder& b);
void RootColumnPiece(Builder& b);
void TreeHousePiece(Builder& b);
void NameWallPiece(Builder& b);
void SapPressPiece(Builder& b);
// FarMirrorKit.cpp
void LighthousePiece(Builder& b);
void LighthouseRuinPiece(Builder& b);
void SaltMirrorPiece(Builder& b);
void TideHallPiece(Builder& b);
void TideArcadePiece(Builder& b);
void CliffWalkPiece(Builder& b);
void SaltConesPiece(Builder& b);
void LimeHousePiece(Builder& b);
// FarStillwaterKit.cpp
void TerminalPiece(Builder& b);
void PaperBoatsPiece(Builder& b);
void PaperBargePiece(Builder& b);
void ArchivePiece(Builder& b);
void ArchiveTowerPiece(Builder& b);
void FareGatePiece(Builder& b);
void PageLinesPiece(Builder& b);
void LakeLampPiece(Builder& b);
void CausewayPiece(Builder& b);
void StiltHousePiece(Builder& b);
} // namespace ab
