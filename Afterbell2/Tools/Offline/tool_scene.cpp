// Writes the detailed kit and everything that stands near a point, for look checks in Blender.
//   tool_scene <file> <metres north> <metres east> <radius in metres> [+Layer or -Layer to switch from the state of a new game]
#include "ab/World.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace ab;
static void U(FILE* f, uint32_t v) { std::fwrite(&v, 4, 1, f); }
static void F(FILE* f, float v) { std::fwrite(&v, 4, 1, f); }
static void S(FILE* f, const char* s) { const uint32_t n = static_cast<uint32_t>(std::strlen(s)); U(f, n); std::fwrite(s, 1, n, f); }
int main(int argc, char** argv)
{
	if (argc < 5) { std::printf("tool_scene <file> <north> <east> <radius>\n"); return 1; }
	World w;
	w.Build();
	w.BuildSolids();
	const Vec3 at(std::strtof(argv[2], nullptr) * 100.f, std::strtof(argv[3], nullptr) * 100.f, 0.f);
	const float r = std::strtof(argv[4], nullptr) * 100.f;
	bool used[kPieces] = {}, whole = false;
	for (int i = 5; i < argc; ++i)
	{
		bool known = false;
		for (int l = 0; l < static_cast<int>(kLayers); ++l) { if ((argv[i][0] == '+' || argv[i][0] == '-') && !std::strcmp(argv[i] + 1, LayerName(static_cast<Layer>(l)))) { w.SetLayer(static_cast<Layer>(l), argv[i][0] == '+'); known = true; } }
		whole = whole || !known;
	}
	std::vector<const Placement*> near;
	std::vector<Placement> dress;
	const int reach = static_cast<int>(std::min(r, 6000.f) / kDress) + 1, mx = static_cast<int>(std::floor(at.x / kDress)), my = static_cast<int>(std::floor(at.y / kDress));
	for (int x = mx - reach; x <= mx + reach; ++x) { for (int y = my - reach; y <= my + reach; ++y) { w.Dress(x, y, dress); } }
	std::printf("%zu pieces of dressing, %zu giants\n", dress.size(), w.giants.size());
	for (const Placement& p : dress) { near.push_back(&p); used[static_cast<int>(p.piece)] = true; }
	for (const Placement& p : w.giants) { if (Dist2D(p.pos, at) < 160000.f) { near.push_back(&p); used[static_cast<int>(p.piece)] = true; } }
	for (const Placement& p : w.items)
	{
		if (!w.layers.test(static_cast<size_t>(p.layer))) { continue; }
		const KitMesh& k = GetPiece(p.piece);
		const float size = Len(k.hi - k.lo) * 0.5f * std::max(p.scale.x, p.scale.y);
		if (Dist2D(p.pos, at) > r + std::min(size, 9000.f)) { continue; }
		near.push_back(&p); used[static_cast<int>(p.piece)] = true;
	}
	FILE* f = std::fopen(argv[1], "wb");
	if (!f) { return 1; }
	U(f, kMats);
	for (int i = 0; i < kMats; ++i) { const MatDef& m = GetMat(static_cast<Mat>(i)); const PaintDef& p = GetPaint(static_cast<Mat>(i)); S(f, m.id); S(f, p.set); for (const float v : {p.r, p.g, p.b, m.rough, m.metal, m.glow}) { F(f, v); } }
	U(f, kPieces);
	size_t total = 0;
	for (int i = 0; i < kPieces; ++i)
	{
		if (!used[i] && !whole) { S(f, ""); U(f, 0); continue; }
		const auto t0 = std::chrono::steady_clock::now();
		const KitMesh k = MakeFine(static_cast<Piece>(i));
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
		total += k.Triangles();
		std::printf("%-14s %8zu tris %6.0f ms\n", k.id, k.Triangles(), ms);
		S(f, k.id); U(f, static_cast<uint32_t>(k.parts.size()));
		for (const MeshPart& p : k.parts)
		{
			U(f, static_cast<uint32_t>(p.mat)); U(f, static_cast<uint32_t>(p.pos.size())); U(f, static_cast<uint32_t>(p.idx.size()));
			std::fwrite(p.pos.data(), sizeof(Vec3), p.pos.size(), f); std::fwrite(p.nrm.data(), sizeof(Vec3), p.nrm.size(), f);
			std::fwrite(p.uv.data(), sizeof(Vec2), p.uv.size(), f); std::fwrite(p.idx.data(), 4, p.idx.size(), f);
		}
	}
	U(f, static_cast<uint32_t>(near.size()));
	for (const Placement* p : near) { U(f, static_cast<uint32_t>(p->piece)); for (const float v : {p->pos.x, p->pos.y, p->pos.z, p->yaw, p->scale.x, p->scale.y, p->scale.z}) { F(f, v); } }
	const int n = std::min(601, static_cast<int>(2.f * r / 100.f) + 1);
	U(f, static_cast<uint32_t>(n));
	for (int y = 0; y < n; ++y)
	{
		for (int x = 0; x < n; ++x)
		{
			const float cx = at.x - r + 2.f * r * static_cast<float>(x) / static_cast<float>(n - 1), cy = at.y - r + 2.f * r * static_cast<float>(y) / static_cast<float>(n - 1), z = World::Height(cx, cy);
			const Vec3 up = Norm({World::Height(cx - 100.f, cy) - World::Height(cx + 100.f, cy), World::Height(cx, cy - 100.f) - World::Height(cx, cy + 100.f), 200.f});
			F(f, cx); F(f, cy); F(f, z); U(f, static_cast<uint32_t>(World::GroundMat(cx, cy, z, up.z)));
		}
	}
	std::fclose(f);
	std::printf("%zu placements, %zu triangles in the kit\n", near.size(), total);
	return 0;
}
