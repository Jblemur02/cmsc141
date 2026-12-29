// The small things on the ground: they sit in it, lie flat only where it is flat, and arenas are trodden down.
#include "check.h"
#include "ab/World.h"
using namespace ab;

int main()
{
	World w; w.Build();
	std::vector<Placement> d;
	const auto Lay = [&](const Vec3& c, float reach)
	{
		d.clear();
		const int mx = static_cast<int>(std::floor(c.x / kDress)), my = static_cast<int>(std::floor(c.y / kDress)), n = static_cast<int>(reach / kDress) + 1;
		for (int x = mx - n; x <= mx + n; ++x) { for (int y = my - n; y <= my + n; ++y) { w.Dress(x, y, d); } }
	};
	const auto Rise = [&](const Vec3& p) { return Norm({w.MeshHeight(p.x - 100.f, p.y) - w.MeshHeight(p.x + 100.f, p.y), w.MeshHeight(p.x, p.y - 100.f) - w.MeshHeight(p.x, p.y + 100.f), 200.f}).z; };
	// A steep hill above Crownreach.
	Lay(Vec3(420.f, 200.f, 0.f) * kM, 80.f * kM);
	int hill = 0, hanging = 0, floating = 0;
	for (const Placement& p : d)
	{
		const float n = Rise(p.pos), ground = w.MeshHeight(p.pos.x, p.pos.y);
		CHECK(p.pos.z <= ground + 0.5f && p.pos.z > ground - 19.f);
		if (n > 0.86f) { continue; }
		const bool tuft = p.piece == Piece::GrassTuft || p.piece == Piece::WeedTuft;
		++hill; hanging += !tuft; floating += p.pos.z > ground - 5.f;
	}
	CHECKM(hill > 100 && hanging == 0 && floating == 0, "%d on the slope, %d flat things, %d not bedded in", hill, hanging, floating);
	// Grass per square metre in the middle of an arena against the meadow round it.
	for (Boss b : {Boss::AntlerKing, Boss::MothOracle, Boss::PorcelainRegent})
	{
		const Arena& a = w.arenas[static_cast<size_t>(b)];
		Lay(a.pos, a.radius * 2.f);
		float in = 0.f, out = 0.f, tall = 0.f, wild = 0.f;
		for (const Placement& p : d)
		{
			if (p.piece != Piece::GrassTuft) { continue; }
			const float r = Dist2D(p.pos, a.pos) / a.radius;
			if (r < 0.7f) { in += 1.f / 0.49f; tall = std::max(tall, p.scale.z); }
			else if (r > 1.1f && r < 1.8f) { out += 1.f / (1.8f * 1.8f - 1.1f * 1.1f); wild = std::max(wild, p.scale.z); }
		}
		CHECKM(in < out * 0.35f && tall < wild * 0.6f, "%s: %.0f in the ring against %.0f outside, %.2f and %.2f high", GetBoss(b).name, in, out, tall, wild);
	}
	// The lava stream lies on the mountain all the way down and stays out of the crucible.
	int streams = 0;
	for (const Placement& p : w.items)
	{
		if (p.piece != Piece::LavaSheet) { continue; }
		++streams;
		float over = -1e9f, under = 1e9f, top = -1e9f, foot = 1e9f, close = 1e9f;
		for (const MeshPart& m : GetPiece(p.piece).parts)
		{
			for (const Vec3& v : m.pos)
			{
				const Vec3 q = p.pos + v; const float h = q.z - w.MeshHeight(q.x, q.y);
				over = std::max(over, h); under = std::min(under, h); top = std::max(top, q.z); foot = std::min(foot, q.z);
				close = std::min(close, Dist2D(q, w.arenas[static_cast<size_t>(Boss::KilnSaint)].pos));
			}
		}
		CHECKM(over < 60.f && under > -30.f, "%.0f to %.0f cm above the ground", under, over);
		CHECKM(top - foot > 150.f * kM && close > w.arenas[static_cast<size_t>(Boss::KilnSaint)].radius, "falls %.0f m, %.0f m from the arena's middle", (top - foot) / kM, close / kM);
	}
	CHECK(streams == 1);
	return Done("dress");
}
