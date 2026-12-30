// The kit itself: every piece, figure and tool is made of whole triangles, and none costs more than it is worth.
#include "check.h"
#include "ab/Figure.h"
#include "ab/World.h"
using namespace ab;

/** A single wrong power or root leaves holes that nobody sees in a table: the boats went without their sides like this. */
static void Whole(const KitMesh& k, const char* what)
{
	size_t bad = 0, dull = 0, loose = 0;
	for (const MeshPart& p : k.parts)
	{
		loose += p.nrm.size() != p.pos.size() || p.uv.size() != p.pos.size() || p.idx.size() % 3 != 0 ? 1u : 0u;
		for (const uint32_t i : p.idx) { loose += i >= p.pos.size() ? 1u : 0u; }
		for (const Vec3& a : p.pos) { bad += std::isfinite(a.x + a.y + a.z) && Len(a) < 60000.f ? 0u : 1u; }
		for (const Vec2& a : p.uv) { bad += std::isfinite(a.x + a.y) ? 0u : 1u; }
		for (const Vec3& a : p.nrm) { dull += std::isfinite(a.x + a.y + a.z) && std::fabs(Len(a) - 1.f) < 0.05f ? 0u : 1u; }
	}
	for (const Hull& h : k.solids) { for (const Vec3& a : h.pts) { bad += std::isfinite(a.x + a.y + a.z) ? 0u : 1u; } }
	CHECKM(bad == 0 && dull == 0 && loose == 0, "%s, %s: %zu points without a place, %zu without a direction, %zu loose ends", k.id, what, bad, dull, loose);
}

int main()
{
	for (int i = 0; i < kPieces; ++i)
	{
		const Piece piece = static_cast<Piece>(i);
		const KitMesh fine = MakeFine(piece);
		const KitMesh& plain = GetPiece(piece);
		Whole(plain, "plain"); Whole(fine, "fine");
		CHECKM(fine.Triangles() <= 1200000 && plain.Triangles() <= 25000, "%s has %zu triangles near and %zu far", plain.id, fine.Triangles(), plain.Triangles());
		// These lie about by the hundred thousand.
		if (piece == Piece::GrassTuft || piece == Piece::WeedTuft || piece == Piece::Gravel || piece == Piece::Litter || piece == Piece::LooseSlab) { CHECKM(fine.Triangles() <= 1500, "%s has %zu triangles, and there are thousands of it", fine.id, fine.Triangles()); }
	}
	for (int i = 0; i < kLooks; ++i) { for (const KitMesh& k : GetFigure(static_cast<Look>(i)).parts) { Whole(k, "figure"); } }
	for (int i = 0; i < kGears; ++i) { Whole(GetGear(static_cast<Gear>(i)), "tool"); }
	return Done("kit");
}
