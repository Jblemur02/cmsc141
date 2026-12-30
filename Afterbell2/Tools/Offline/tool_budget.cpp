// What the map costs. For every square of 256 m: how many pieces stand there, how many kinds, their triangles as they are drawn near
// (every detail modelled, what the bake hands to Nanite) and far (the plain shapes of the rules), solids to collide with, and lights.
// Then the heaviest pieces and squares, and the pieces that are heavy for their size. Usage: tool_budget [squares|pieces|short]
#include "ab/World.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <set>
#include <vector>
using namespace ab;

struct Burden { size_t fine = 0, plain = 0, corners = 0, solids = 0, lights = 0; float size = 0.f, skin = 0.f; int used = 0; };
struct Square { int row = 0, col = 0, items = 0, dress = 0, lights = 0; std::set<int> kinds; size_t fine = 0, plain = 0, solids = 0, grass = 0; };

static double K(size_t n) { return static_cast<double>(n) / 1000.0; }
static double M(size_t n) { return static_cast<double>(n) / 1e6; }

int main(int argc, char** argv)
{
	const char* what = argc > 1 ? argv[1] : "all";
	const bool all = std::strcmp(what, "all") == 0;
	World w;
	w.Build();
	constexpr float side = 256.f * kM;
	constexpr int rows = static_cast<int>((kMapNorth - kMapSouth) / side), cols = static_cast<int>((kMapEast - kMapWest) / side), step = static_cast<int>(side / kDress);

	std::vector<Burden> weight(static_cast<size_t>(kPieces));
	for (int i = 0; i < kPieces; ++i)
	{
		Burden& t = weight[static_cast<size_t>(i)];
		const KitMesh& plain = GetPiece(static_cast<Piece>(i));
		const KitMesh fine = MakeFine(static_cast<Piece>(i));
		t.fine = fine.Triangles(); t.plain = plain.Triangles(); t.solids = plain.solids.size(); t.lights = plain.glows.size(); t.size = Len(plain.hi - plain.lo);
		for (const MeshPart& p : fine.parts)
		{
			t.corners += p.pos.size();
			for (size_t k = 0; k + 2 < p.idx.size(); k += 3) { t.skin += 0.5f * Len(Cross(p.pos[p.idx[k + 1]] - p.pos[p.idx[k]], p.pos[p.idx[k + 2]] - p.pos[p.idx[k]])) / (kM * kM); }
		}
	}

	std::vector<Square> squares(static_cast<size_t>(rows * cols));
	const auto Add = [&](const Placement& p, bool dressing)
	{
		const int r = std::clamp(static_cast<int>((p.pos.x - kMapSouth) / side), 0, rows - 1), c = std::clamp(static_cast<int>((p.pos.y - kMapWest) / side), 0, cols - 1), k = static_cast<int>(p.piece);
		Square& s = squares[static_cast<size_t>(r * cols + c)];
		Burden& t = weight[static_cast<size_t>(k)];
		s.row = r; s.col = c; s.kinds.insert(k); ++t.used;
		if (dressing) { ++s.dress; s.grass += t.fine; return; }
		++s.items; s.fine += t.fine; s.plain += t.plain; s.solids += t.solids; s.lights += static_cast<int>(t.lights);
	};
	for (const Placement& p : w.items) { Add(p, false); }
	for (const Placement& p : w.giants) { Add(p, false); }
	const int x0 = static_cast<int>(kMapSouth / kDress), y0 = static_cast<int>(kMapWest / kDress);
	std::vector<Placement> some;
	for (int x = 0; x < rows * step; ++x) { for (int y = 0; y < cols * step; ++y) { some.clear(); w.Dress(x0 + x, y0 + y, some); for (const Placement& p : some) { Add(p, true); } } }

	const auto Row = [&](const Square& s)
	{
		std::printf("%6.0f %6.0f %7d %6zu %9.2f %9.1f %8zu %7d %8d %9.2f\n", static_cast<double>((kMapSouth + (static_cast<float>(s.row) + 0.5f) * side) / kM), static_cast<double>((kMapWest + (static_cast<float>(s.col) + 0.5f) * side) / kM),
			s.items, s.kinds.size(), M(s.fine), K(s.plain), s.solids, s.lights, s.dress, M(s.grass));
	};
	const char* head = " north   east  placed  kinds  near(M)   far(K)   solids  lights    small  small(M)";
	if (all || std::strcmp(what, "squares") == 0)
	{
		std::printf("Squares of 256 m, by their middle\n%s\n", head);
		for (const Square& s : squares) { if (s.items + s.dress > 0) { Row(s); } }
	}

	Square sum;
	size_t fine = 0, plain = 0, corners = 0;
	std::set<int> kinds;
	for (const Square& s : squares) { sum.items += s.items; sum.dress += s.dress; sum.fine += s.fine; sum.plain += s.plain; sum.solids += s.solids; sum.grass += s.grass; sum.lights += s.lights; kinds.insert(s.kinds.begin(), s.kinds.end()); }
	for (const Burden& t : weight) { fine += t.fine; plain += t.plain; corners += t.corners; }
	std::printf("\nWhole map: %d placed, %zu kinds of %d, near %.1f M triangles, far %.2f M, %zu solids, %d lights; %d small things with %.1f M\n", sum.items, kinds.size(), kPieces, M(sum.fine), M(sum.plain), sum.solids, sum.lights, sum.dress, M(sum.grass));
	// A vertex of a mesh asset holds a place, a packed frame and a texture coordinate: 28 bytes. An index takes 4.
	std::printf("The kit: %.2f M triangles near (%.0f MB raw), %.3f M far\n", M(fine), static_cast<double>(corners * 28 + fine * 12) / 1048576.0, M(plain));

	std::printf("\nThe ten heaviest squares\n%s\n", head);
	std::vector<Square> order = squares;
	std::sort(order.begin(), order.end(), [](const Square& a, const Square& b) { return a.fine + a.grass > b.fine + b.grass; });
	for (size_t i = 0; i < 10; ++i) { Row(order[i]); }

	const auto List = [&](const char* title, size_t count, auto&& heavy)
	{
		std::vector<int> pick;
		for (int i = 0; i < kPieces; ++i) { pick.push_back(i); }
		std::sort(pick.begin(), pick.end(), [&](int a, int b) { return heavy(weight[static_cast<size_t>(a)]) > heavy(weight[static_cast<size_t>(b)]); });
		std::printf("\n%s\n%-20s %8s %7s %7s %6s %7s %9s %9s\n", title, "piece", "near", "far", "solids", "used", "size m", "skin m2", "per m2");
		for (size_t i = 0; i < count; ++i)
		{
			const Burden& t = weight[static_cast<size_t>(pick[i])];
			std::printf("%-20s %8zu %7zu %7zu %6d %7.1f %9.0f %9.0f\n", GetPiece(static_cast<Piece>(pick[i])).id, t.fine, t.plain, t.solids, t.used, static_cast<double>(t.size / kM), static_cast<double>(t.skin), static_cast<double>(static_cast<float>(t.fine) / std::max(t.skin, 0.01f)));
		}
	};
	const size_t most = std::strcmp(what, "pieces") == 0 ? static_cast<size_t>(kPieces) : 20;
	List("The heaviest pieces, drawn near", most, [](const Burden& t) { return static_cast<double>(t.fine); });
	List("The heaviest pieces, drawn far", 20, [](const Burden& t) { return static_cast<double>(t.plain); });
	List("The pieces that weigh most on the whole map, near", 20, [](const Burden& t) { return static_cast<double>(t.fine) * t.used; });
	List("Heavy for their size: triangles for every metre across", 20, [](const Burden& t) { return static_cast<double>(static_cast<float>(t.fine) / std::max(t.size / kM, 0.2f)); });
	return 0;
}
