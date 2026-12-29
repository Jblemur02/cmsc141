// Writes the kit, terrain tiles and placements as one binary for the map preview and the picture checks.
#include "ab/World.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace ab;
static void U(FILE* f, uint32_t v) { std::fwrite(&v, 4, 1, f); }
static void F(FILE* f, float v) { std::fwrite(&v, 4, 1, f); }
int main(int argc, char** argv)
{
	World w;
	w.Build();
	FILE* f = std::fopen(argc > 1 ? argv[1] : "world.bin", "wb");
	if (!f) { return 1; }
	U(f, kMats);
	for (int i = 0; i < kMats; ++i) { const MatDef& m = GetMat(static_cast<Mat>(i)); for (const float v : {m.r, m.g, m.b, m.rough, m.metal, m.glow, m.tile, static_cast<float>(m.pattern)}) { F(f, v); } }
	U(f, kPieces);
	size_t tris = 0;
	for (int i = 0; i < kPieces; ++i)
	{
		const KitMesh& k = GetPiece(static_cast<Piece>(i));
		tris += k.Triangles();
		U(f, static_cast<uint32_t>(k.parts.size()));
		for (const MeshPart& p : k.parts)
		{
			U(f, static_cast<uint32_t>(p.mat)); U(f, static_cast<uint32_t>(p.pos.size())); U(f, static_cast<uint32_t>(p.idx.size()));
			for (const Vec3& v : p.pos) { F(f, v.x); F(f, v.y); F(f, v.z); }
			for (const Vec3& v : p.nrm) { F(f, v.x); F(f, v.y); F(f, v.z); }
			for (const Vec2& v : p.uv) { F(f, v.x); F(f, v.y); }
			for (const uint32_t v : p.idx) { U(f, v); }
		}
		if (argc > 2) { std::printf("%-14s %6zu tris %3zu solids  %5.1f x %5.1f x %5.1f m\n", k.id, k.Triangles(), k.solids.size(), (k.hi.x - k.lo.x) / 100.f, (k.hi.y - k.lo.y) / 100.f, (k.hi.z - k.lo.z) / 100.f); }
	}
	U(f, static_cast<uint32_t>(w.items.size()));
	for (const Placement& p : w.items) { U(f, static_cast<uint32_t>(p.piece)); U(f, static_cast<uint32_t>(p.layer)); for (const float v : {p.pos.x, p.pos.y, p.pos.z, p.yaw, p.scale.x, p.scale.y, p.scale.z}) { F(f, v); } }
	constexpr int n = 1025; // 4 m preview grid
	U(f, n);
	for (int y = 0; y < n; ++y) { for (int x = 0; x < n; ++x) { const float cx = -kHalfMap + static_cast<float>(x) * 400.f, cy = -kHalfMap + static_cast<float>(y) * 400.f; F(f, World::Height(cx, cy)); } }
	for (int y = 0; y < n; ++y) { for (int x = 0; x < n; ++x) { const float cx = -kHalfMap + static_cast<float>(x) * 400.f, cy = -kHalfMap + static_cast<float>(y) * 400.f; const Vec3 nn = Norm({World::Height(cx - 200.f, cy) - World::Height(cx + 200.f, cy), World::Height(cx, cy - 200.f) - World::Height(cx, cy + 200.f), 400.f}); U(f, static_cast<uint32_t>(World::GroundMat(cx, cy, World::Height(cx, cy), nn.z))); } }
	std::fclose(f);
	std::printf("%zu placements, %zu things, %zu encounters, %zu kit triangles\n", w.items.size(), w.things.size(), w.encounters.size(), tris);
	return 0;
}
