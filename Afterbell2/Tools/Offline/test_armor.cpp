// What he wears: every piece goes with his body in every pose, no two sets have the same outline, and nothing of it costs too much.
#include "worn.h"
#include "ab/Cast.h"
#include "ab/Json.h"
#include "rig.h"
#include <cstdlib>
#include <map>
#include <set>
#include <unordered_map>
using namespace ab;

namespace
{
constexpr float kPitch = 1.f;                      // cm to a dot of an outline
constexpr int kWide = 320, kHigh = 320;

/** A whole set, or his own clothes, as sheets that are on show. */
struct Outfit { std::vector<const SkinSheet*> own, hidden, piece; std::array<SkinBody, 4> made; size_t Count() const { size_t n = 0; for (const SkinSheet* s : own) { n += s->idx.size() / 3; } for (const SkinSheet* s : piece) { n += s->idx.size() / 3; } return n; } };
void Dress(Outfit& o, const SkinBody& ren, int set, int fitting, size_t lod)
{
	const int8_t d = static_cast<int8_t>(set); const int8_t dress[4] = {d, d, d, d};
	o.own.clear(); o.hidden.clear(); o.piece.clear();
	for (const SkinSheet& s : ren.lods[lod]) { (RenShows(s.name, dress) ? o.own : o.hidden).push_back(&s); }
	if (set >= 0) { for (const SkinBody& b : o.made) { for (const SkinSheet& s : b.lods[lod]) { if (ArmorShows(s.name, fitting)) { o.piece.push_back(&s); } } } }
}

/** Triangles sorted into cells, to find what lies over a point. */
struct Hull
{
	struct Tri { Vec3 a, b, c; const SkinSheet* s; uint32_t i; };
	std::vector<Tri> tris; std::unordered_map<int64_t, std::vector<uint32_t>> cells;
	static constexpr float kCell = 3.f;
	static int64_t Key(int x, int y, int z) { return (static_cast<int64_t>(x + 500) * 1000 + y + 500) * 1000 + z + 500; }
	static int Cell(float v) { return static_cast<int>(std::floor(v / kCell)); }
	void Add(const SkinSheet& s)
	{
		for (uint32_t i = 0; i + 2 < s.idx.size(); i += 3)
		{
			const Tri t{s.pos[s.idx[i]], s.pos[s.idx[i + 1]], s.pos[s.idx[i + 2]], &s, i}; const uint32_t at = static_cast<uint32_t>(tris.size()); tris.push_back(t);
			const auto lo = [&](float Vec3::*m) { return Cell(std::min({t.a.*m, t.b.*m, t.c.*m})); }; const auto hi = [&](float Vec3::*m) { return Cell(std::max({t.a.*m, t.b.*m, t.c.*m})); };
			for (int x = lo(&Vec3::x); x <= hi(&Vec3::x); ++x) { for (int y = lo(&Vec3::y); y <= hi(&Vec3::y); ++y) { for (int z = lo(&Vec3::z); z <= hi(&Vec3::z); ++z) { cells[Key(x, y, z)].push_back(at); } } }
		}
	}
	struct Hit { const SkinSheet* s = nullptr; uint32_t i = 0; float u = 0.f, v = 0.f, d = -1.f; };
	/** The last surface that faces outward, as far as `far` along `way`. */
	Hit Over(const Vec3& from, const Vec3& way, float far) const
	{
		Hit best; std::set<uint32_t> seen;
		for (float d = 0.f; d <= far + 0.1f; d += kCell * 0.45f)
		{
			const Vec3 p = from + way * d; const auto c = cells.find(Key(Cell(p.x), Cell(p.y), Cell(p.z))); if (c == cells.end()) { continue; }
			for (const uint32_t n : c->second)
			{
				if (!seen.insert(n).second) { continue; }
				const Tri& t = tris[n]; const Vec3 e = t.b - t.a, f = t.c - t.a, h = Cross(way, f); const float det = Dot(e, h); if (std::fabs(det) < 1e-7f) { continue; }
				const Vec3 s = from - t.a; const float u = Dot(s, h) / det; if (u < 0.f || u > 1.f) { continue; } const Vec3 q = Cross(s, e); const float v = Dot(way, q) / det; if (v < 0.f || u + v > 1.f) { continue; }
				const float at = Dot(f, q) / det; if (at < 0.02f || at > far || at < best.d) { continue; }
				if (Dot(Norm(t.s->nrm[t.s->idx[t.i]]), way) < 0.35f) { continue; }
				best = {t.s, t.i, u, v, at};
			}
		}
		return best;
	}
};

Vec3 Bent(const Vec3& p, const Pull& w, const worn::Bones& bind, const worn::Bones& now) { Vec3 o; for (size_t k = 0; k < 4; ++k) { if (const uint8_t m = w.much[k]) { const size_t b = w.which[k]; o += now[b].Apply(bind[b].Inv(p)) * (static_cast<float>(m) / 255.f); } } return o; }

/** A place on his body with the place of the armor that lies over it. */
struct Pair { Vec3 body; Pull pull; std::array<Vec3, 3> tri; std::array<Pull, 3> hang; Vec3 nrm; float u, v, d; bool seen, mixed; int8_t slot; std::string name; };

struct Shadow { std::vector<uint8_t> dots = std::vector<uint8_t>(static_cast<size_t>(kWide * kHigh)); };
void Fill(Shadow& o, const SkinSheet& s, const std::vector<Vec3>& pos, float yaw, const Vec3& mid)
{
	const Vec3 see = YawDir(yaw), right{-see.y, see.x, 0.f}; std::vector<Vec2> v(pos.size());
	for (size_t i = 0; i < pos.size(); ++i) { const Vec3 d = pos[i] - mid; v[i] = {static_cast<float>(kWide) * 0.5f + Dot(d, right) / kPitch, static_cast<float>(kHigh) * 0.5f - d.z / kPitch}; }
	for (size_t i = 0; i + 2 < s.idx.size(); i += 3)
	{
		const Vec2 A = v[s.idx[i]], B = v[s.idx[i + 1]], C = v[s.idx[i + 2]]; const float area = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x); if (std::fabs(area) < 1e-6f) { continue; }
		const int lx = std::max(0, static_cast<int>(std::min({A.x, B.x, C.x}))), hx = std::min(kWide - 1, static_cast<int>(std::max({A.x, B.x, C.x})) + 1), ly = std::max(0, static_cast<int>(std::min({A.y, B.y, C.y}))), hy = std::min(kHigh - 1, static_cast<int>(std::max({A.y, B.y, C.y})) + 1);
		for (int y = ly; y <= hy; ++y) { for (int x = lx; x <= hx; ++x)
		{
			const float px = static_cast<float>(x) + 0.5f, py = static_cast<float>(y) + 0.5f, e = ((B.x - px) * (C.y - py) - (B.y - py) * (C.x - px)) / area, f = ((C.x - px) * (A.y - py) - (C.y - py) * (A.x - px)) / area;
			if (e >= 0.f && f >= 0.f && e + f <= 1.f) { o.dots[static_cast<size_t>(y * kWide + x)] = 1; }
		} }
	}
}
bool Filled(const Shadow& o, const Vec3& p, float yaw, const Vec3& mid)
{
	const Vec3 see = YawDir(yaw), right{-see.y, see.x, 0.f}, d = p - mid; const int x = static_cast<int>(static_cast<float>(kWide) * 0.5f + Dot(d, right) / kPitch), y = static_cast<int>(static_cast<float>(kHigh) * 0.5f - d.z / kPitch);
	for (int j = -1; j <= 1; ++j) { for (int i = -1; i <= 1; ++i) { const int a = x + i, b = y + j; if (a < 0 || b < 0 || a >= kWide || b >= kHigh || o.dots[static_cast<size_t>(b * kWide + a)]) { return true; } } }
	return false;
}

const SkinBody& Ren() { static const SkinBody r = [] { SkinBody b = worn::Ren(); CutRen(b); return b; }(); return r; }
const ArmorForge& Forge() { static const ArmorForge f(Ren()); return f; }
std::string SetName(int s) { return s < 0 ? "his own clothes" : GetSet(static_cast<ArmorSet>(s)).name; }

/** What the files hold: surfaces that exist, points that hang from real bones, and no more than the picture can bear. */
void Files(const std::array<Outfit, kSets>& sets)
{
	std::set<std::string> known{"Skin_Ren", "Eye_Ren"}; std::string err;
	for (const char* file : {"people.json", "rows/Armor.json"}) { const Json j = Json::Parse(ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Import/People/" + file), err); for (const auto& [name, row] : j["fabric"].Fields()) { known.insert(name); } }
	const SkinBody& ren = Ren(); size_t own = 0; const bool talk = std::getenv("TALK") != nullptr;
	for (const SkinSheet& s : ren.lods[0]) { own += s.idx.size() / 3; CHECKM(known.count(SurfaceOf(s.name)) == 1 && s.name.find('@') != std::string::npos, "%s", s.name.c_str()); }
	CHECKM(own == worn::Ren().Triangles(0), "cutting him loses nothing: %zu of %zu", own, worn::Ren().Triangles(0));
	{ SkinBody twice = ren; CutRen(twice); CHECK(twice.lods[0].size() == ren.lods[0].size()); SkinBody back; const std::vector<uint8_t> d = WriteBody(ren); CHECK(ReadBody(d.data(), d.size(), back) && back.Triangles(1) == ren.Triangles(1) && back.lods[2].size() == ren.lods[2].size()); CHECK(!ReadBody(d.data(), d.size() / 2, back)); }
	size_t most[3] = {};
	for (int s = 0; s < kSets; ++s)
	{
		const Outfit& o = sets[static_cast<size_t>(s)];
		for (int g = 0; g < kGearSlots; ++g)
		{
			const SkinBody& b = o.made[static_cast<size_t>(g)]; const std::string id = ArmorName(static_cast<ArmorSet>(s), static_cast<GearSlot>(g)); int bad = 0; bool stage[4] = {};
			CHECKM(b.lods.size() == ren.lods.size() && b.bind.size() == ren.bind.size() && b.Triangles(0) > b.Triangles(1) && b.Triangles(1) > b.Triangles(2) && b.Triangles(2) > 100, "%s: %zu, %zu, %zu triangles", id.c_str(), b.Triangles(0), b.Triangles(1), b.Triangles(2));
			for (size_t l = 0; l < b.lods.size(); ++l)
			{
				CHECKM(b.lods[l].size() <= 14 && b.lods[l].size() == b.lods[0].size(), "%s: %zu sheets at level %zu", id.c_str(), b.lods[l].size(), l);
				for (const SkinSheet& q : b.lods[l])
				{
					CHECKM(known.count(SurfaceOf(q.name)) == 1, "%s: no surface %s", id.c_str(), q.name.c_str());
					for (int i = 0; i < 4; ++i) { stage[i] = stage[i] || (ArmorShows(q.name, i) && (i == 0 || !ArmorShows(q.name, i - 1))); }
					const std::string& was = b.lods[0][static_cast<size_t>(&q - b.lods[l].data())].name; CHECKM(q.name == was, "%s: %s stands where %s does", id.c_str(), q.name.c_str(), was.c_str());
					bool ok = q.pos.size() == q.nrm.size() && q.pos.size() == q.uv.size() && q.pos.size() == q.pull.size() && q.pos.size() == q.shade.size() && q.idx.size() % 3 == 0;
					for (const uint32_t i : q.idx) { ok = ok && i < q.pos.size(); }
					for (size_t i = 0; ok && i < q.pos.size(); ++i) { int sum = 0; for (size_t k = 0; k < 4; ++k) { sum += q.pull[i].much[k]; ok = ok && q.pull[i].which[k] < kBones; } ok = ok && sum == 255 && std::fabs(Len(q.nrm[i]) - 1.f) < 0.02f && Len(q.pos[i] - Vec3(0.f, 0.f, 95.f)) < 130.f; }
					bad += ok ? 0 : 1; if (!ok && talk) { float far = 0.f, turn = 0.f; int low = 255; size_t at = 0; for (size_t i = 0; i < q.pos.size(); ++i) { int sum = 0; for (size_t k = 0; k < 4; ++k) { sum += q.pull[i].much[k]; } if (sum < low) { low = sum; at = i; } if (!(Len(q.pos[i]) < 999.f) || !(Len(q.nrm[i]) < 2.f)) { std::printf("    %s point %zu of %zu: %.1f %.1f %.1f, normal %.1f\n", q.name.c_str(), i, q.pos.size(), static_cast<double>(q.pos[i].x), static_cast<double>(q.pos[i].y), static_cast<double>(q.pos[i].z), static_cast<double>(q.nrm[i].x)); } far = std::max(far, Len(q.pos[i] - Vec3(0.f, 0.f, 95.f))); turn = std::max(turn, std::fabs(Len(q.nrm[i]) - 1.f)); } std::printf("    %s %s: %.0f cm away, normals off by %.3f, weight %d at %.0f %.0f %.0f\n", id.c_str(), q.name.c_str(), static_cast<double>(far), static_cast<double>(turn), low, static_cast<double>(q.pos[at].x), static_cast<double>(q.pos[at].y), static_cast<double>(q.pos[at].z)); }
				}
			}
			CHECKM(bad == 0, "%s: %d sheets are broken", id.c_str(), bad);
			CHECKM(stage[0] && stage[1] && stage[2] && stage[3], "%s has fittings at +3 %d, +6 %d, +10 %d", id.c_str(), stage[1], stage[2], stage[3]);
		}
		Outfit whole; whole.made = o.made;
		for (size_t l = 0; l < 3; ++l) { Dress(whole, ren, s, 3, l); most[l] = std::max(most[l], whole.Count()); }
		CHECK(!SkinBody(Forge().Make(static_cast<ArmorSet>(s), GearSlot::Head)).lods.empty());
	}
	std::printf("  Ren with all fittings: at most %zu, %zu, %zu triangles, his own clothes %zu\n", most[0], most[1], most[2], own);
	CHECKM(most[0] < 190000 && most[1] < 80000 && most[2] < 50000, "%zu, %zu, %zu triangles", most[0], most[1], most[2]);
}

/** Nothing of him comes through what lies over it. */
void Covered(const std::array<Outfit, kSets>& sets, const std::vector<worn::Pose>& poses, const worn::Bones& bind)
{
	const SkinBody& ren = Ren(); const bool talk = std::getenv("TALK") != nullptr;
	// What is seen may come through by less than the thickness of a seam. His own clothes below are not drawn. They only tell whether a piece goes along with him, and a short cape may open over a raised arm.
	constexpr float kSeen = 2.5f, kUnder = 3.f, kSlip = 0.003f, kMixed = 0.008f;
	float worst = 0.f, under = 0.f, slip = 0.f, mix = 0.f;
	Hull scarf; for (const SkinSheet& q : ren.lods[1]) { if (q.name.find("@scarf") != std::string::npos) { scarf.Add(q); } }
	for (int s = 0; s < kSets; ++s)
	{
		std::vector<Pair> pairs; int8_t slot = 0;
		for (const SkinBody& b : sets[static_cast<size_t>(s)].made)
		{
			Hull hull; for (const SkinSheet& q : b.lods[1]) { if (q.name.find('@') == std::string::npos) { hull.Add(q); } }
			const int8_t d = static_cast<int8_t>(s); const int8_t all[4] = {d, d, d, d};
			for (const SkinSheet& q : ren.lods[1])
			{
				if (q.name.find("@scarf") != std::string::npos || q.name.find("Eye_") == 0) { continue; }     // it is cloth of its own, and it lies over the armor
				int8_t only[4] = {-1, -1, -1, -1}; only[slot] = d;
				// With the whole set on, or with this piece alone over the rest of his own clothes.
				const bool seen = RenShows(q.name, only), whole = RenShows(q.name, all);
				for (size_t i = 0; i < q.pos.size(); i += whole ? 1 : 3)
				{
					// Under the scarf nobody sees his neck, and the loose ends of the belt go away with it.
					if (seen && scarf.Over(q.pos[i], q.nrm[i], 9.f).s) { continue; }
					if (!seen && q.name == "brown@sash" && q.pos[i].x > 13.f && q.pos[i].z < 100.f) { continue; }
					const Hull::Hit h = hull.Over(q.pos[i], q.nrm[i], seen ? 4.f : 5.f); if (!h.s) { continue; }
					Pair p{q.pos[i], q.pull[i], {}, {}, {}, h.u, h.v, h.d, whole, seen && !whole, slot, q.name}; Vec3 n;
					for (size_t k = 0; k < 3; ++k) { const uint32_t at = h.s->idx[h.i + k]; p.tri[k] = h.s->pos[at]; p.hang[k] = h.s->pull[at]; n += h.s->nrm[at]; }
					p.nrm = Norm(n); if (Dot(Norm(Cross(p.tri[1] - p.tri[0], p.tri[2] - p.tri[0])), p.nrm) < 0.f) { std::swap(p.tri[1], p.tri[2]); std::swap(p.hang[1], p.hang[2]); std::swap(p.u, p.v); }
					pairs.push_back(std::move(p));
				}
			}
			++slot;
		}
		int out = 0, slipped = 0, seen = 0, mixed = 0, crossed = 0; std::array<int, 4> of{}; float far = 0.f, deep = 0.f; std::string where, at; std::map<std::string, std::pair<int, float>> by;
		for (const Pair& p : pairs) { ++of[static_cast<size_t>(p.slot)]; seen += p.seen ? 1 : 0; mixed += p.mixed ? 1 : 0; }
		for (const worn::Pose& q : poses)
		{
			for (const Pair& p : pairs)
			{
				const Vec3 v = Bent(p.body, p.pull, bind, q.at), a = Bent(p.tri[0], p.hang[0], bind, q.at), b = Bent(p.tri[1], p.hang[1], bind, q.at), c = Bent(p.tri[2], p.hang[2], bind, q.at);
				const Vec3 n = Norm(Cross(b - a, c - a)), on = a * (1.f - p.u - p.v) + b * p.u + c * p.v; const float through = Dot(v - on, n);
				const float most = p.seen ? kSeen : kUnder;
				if (!p.mixed && through > (p.seen ? far : deep)) { if (p.seen) { far = through; where = q.name + " " + p.name; } else { deep = through; at = q.name + " " + p.name; } }
				if (through > most) { ++(p.seen ? out : p.mixed ? crossed : slipped); if (talk) { std::pair<int, float>& e = by[q.name + " " + SlotName(static_cast<GearSlot>(p.slot)) + " " + p.name]; ++e.first; e.second = std::max(e.second, through); } }
			}
		}
		for (const auto& [name, e] : by) { std::printf("    %s %s: %d, %.1f cm\n", SetName(s).c_str(), name.c_str(), e.first, static_cast<double>(e.second)); }
		if (talk) { std::printf("  %s: %zu places, %d of them seen, worst %.2f cm (%s), under it %.2f cm (%s)\n", SetName(s).c_str(), pairs.size(), seen, static_cast<double>(far), where.c_str(), static_cast<double>(deep), at.c_str()); }
		CHECKM(of[0] > 60 && of[1] > 150 && of[2] > 400 && of[3] > 400, "%s covers %d, %d, %d, %d places", SetName(s).c_str(), of[0], of[1], of[2], of[3]);
		const float loose = static_cast<float>(slipped) / static_cast<float>((pairs.size() - static_cast<size_t>(seen + mixed)) * poses.size()), part = static_cast<float>(crossed) / static_cast<float>(static_cast<size_t>(std::max(mixed, 1)) * poses.size());
		slip = std::max(slip, loose); mix = std::max(mix, part);
		if (talk) { std::printf("    %.2f%% of what is below slips, %.2f%% where a piece meets his own clothes\n", static_cast<double>(loose * 100.f), static_cast<double>(part * 100.f)); }
		CHECKM(out == 0, "%s: %d places come through, %.1f cm at %s", SetName(s).c_str(), out, static_cast<double>(far), where.c_str());
		CHECKM(loose < kSlip, "%s: %.2f%% of what lies below slips out, %.1f cm at %s", SetName(s).c_str(), static_cast<double>(loose * 100.f), static_cast<double>(deep), at.c_str());
		CHECKM(part < kMixed, "%s, one piece over his own clothes: %.2f%% come through", SetName(s).c_str(), static_cast<double>(part * 100.f));
		worst = std::max(worst, far); under = std::max(under, deep);
	}
	std::printf("  %zu poses: what is seen comes through by %.2f cm at most. Of his own clothes below, which are not drawn, at most %.2f%% slip by more than %.0f cm, the worst by %.1f. One piece alone over them: %.2f%%\n", poses.size(), static_cast<double>(worst), static_cast<double>(slip * 100.f), static_cast<double>(kUnder), static_cast<double>(under), static_cast<double>(mix * 100.f));
}

/** Outlines: each set its own, no gap in any limb. */
void Outlines(const std::array<Outfit, kSets>& sets, const std::vector<worn::Pose>& poses, const worn::Bones& bind)
{
	const SkinBody& ren = Ren(); const float views[2] = {0.f, 90.f};
	std::array<std::array<Shadow, 2>, kSets + 1> shape; int holes = 0; std::string first;
	for (int s = -1; s < kSets; ++s)
	{
		Outfit o; if (s >= 0) { o.made = sets[static_cast<size_t>(s)].made; } Dress(o, ren, s, 0, 2);
		std::vector<const SkinSheet*> all = o.own; all.insert(all.end(), o.piece.begin(), o.piece.end());
		for (const worn::Pose& q : poses)
		{
			const bool idle = q.name == "idle"; const Vec3 mid = q.at[0].pos; std::array<Shadow, 2> now;
			for (const SkinSheet* p : all) { const std::vector<Vec3> pos = worn::Bend(p->pos, p->pull, bind, q.at); for (size_t v = 0; v < 2; ++v) { Fill(now[v], *p, pos, views[v], mid); } }
			// Along the middle of every limb there must be something, from both sides.
			static constexpr int limb[][2] = {{0, 1}, {1, 2}, {3, 4}, {4, 5}, {6, 7}, {7, 8}, {9, 10}, {10, 11}, {12, 13}, {13, 14}};
			for (const int (&l)[2] : limb) { for (int i = 0; i <= 12; ++i) { const Vec3 p = Mix(q.at[static_cast<size_t>(l[0])].pos, q.at[static_cast<size_t>(l[1])].pos, static_cast<float>(i) / 12.f); for (size_t v = 0; v < 2; ++v) { if (!Filled(now[v], p, views[v], mid)) { if (!holes++) { first = SetName(s) + " " + q.name + " bone " + std::to_string(l[0]); } } } } }
			if (idle) { shape[static_cast<size_t>(s + 1)] = now; }
		}
	}
	CHECKM(holes == 0, "%d gaps in his limbs, the first: %s", holes, first.c_str());
	float least = 1e9f; std::string pair;
	for (size_t a = 0; a < shape.size(); ++a)
	{
		for (size_t b = a + 1; b < shape.size(); ++b)
		{
			int apart = 0, any = 0;
			for (size_t v = 0; v < 2; ++v) { for (size_t i = 0; i < shape[a][v].dots.size(); ++i) { const bool p = shape[a][v].dots[i], q = shape[b][v].dots[i]; apart += p != q; any += p || q; } }
			const float share = static_cast<float>(apart) / static_cast<float>(std::max(any, 1)); if (share < least) { least = share; pair = SetName(static_cast<int>(a) - 1) + " and " + SetName(static_cast<int>(b) - 1); }
			CHECKM(share > 0.07f, "%s and %s differ in %.1f%% of their outline", SetName(static_cast<int>(a) - 1).c_str(), SetName(static_cast<int>(b) - 1).c_str(), static_cast<double>(share * 100.f));
		}
	}
	std::printf("  the two outlines most alike: %s, %.1f%% apart\n", pair.c_str(), static_cast<double>(least * 100.f));
}

/** Pieces of different sets together: no gap where two of them meet, and no knee cap comes through somebody else's coat. */
void Mixed(const std::array<Outfit, kSets>& sets, const std::vector<worn::Pose>& poses, const worn::Bones& bind)
{
	const SkinBody& ren = Ren(); const float views[2] = {0.f, 90.f}; const bool talk = std::getenv("TALK") != nullptr;
	std::vector<const worn::Pose*> some; for (const worn::Pose& q : poses) { for (const char* n : {"idle", "run1", "crouch", "roll3", "roll7", "ride", "arm3b"}) { if (q.name == n) { some.push_back(&q); } } }
	CHECK(some.size() == 7);
	// Every coat with every other head, pair of bracers and pair of boots.
	int holes = 0; std::string first;
	for (const worn::Pose* q : some)
	{
		const Vec3 mid = q->at[0].pos;
		const auto shade = [&](Shadow (&o)[2], const SkinSheet& s) { const std::vector<Vec3> pos = worn::Bend(s.pos, s.pull, bind, q->at); for (size_t v = 0; v < 2; ++v) { Fill(o[v], s, pos, views[v], mid); } };
		static std::array<std::array<std::array<Shadow, 2>, 4>, kSets> piece;
		for (size_t s = 0; s < kSets; ++s) { for (size_t g = 0; g < 4; ++g) { Shadow o[2]; for (const SkinSheet& k : sets[s].made[g].lods[2]) { if (ArmorShows(k.name, 0)) { shade(o, k); } } piece[s][g] = {o[0], o[1]}; } }
		const int8_t all[4] = {0, 1, 2, 3}; Shadow own[2]; for (const SkinSheet& s : ren.lods[2]) { if (RenShows(s.name, all)) { shade(own, s); } }
		for (size_t c = 0; c < kSets; ++c)
		{
			for (size_t k = 1; k < kSets; ++k)
			{
				const size_t other = (c + k) % kSets, boots = (c + 5 * k) % kSets, arms = (c + 7 * k) % kSets;
				Shadow now[2] = {own[0], own[1]};
				for (const auto& [s, g] : {std::pair<size_t, size_t>{other, 0u}, {arms, 1u}, {boots, 2u}, {c, 3u}}) { for (size_t v = 0; v < 2; ++v) { for (size_t i = 0; i < now[v].dots.size(); ++i) { now[v].dots[i] |= piece[s][g][v].dots[i]; } } }
				static constexpr int limb[][2] = {{0, 1}, {1, 2}, {3, 4}, {4, 5}, {6, 7}, {7, 8}, {9, 10}, {10, 11}, {12, 13}, {13, 14}};
				for (const int (&l)[2] : limb) { for (int i = 0; i <= 12; ++i) { const Vec3 p = Mix(q->at[static_cast<size_t>(l[0])].pos, q->at[static_cast<size_t>(l[1])].pos, static_cast<float>(i) / 12.f); for (size_t v = 0; v < 2; ++v) { if (!Filled(now[v], p, views[v], mid) && !holes++) { first = SetName(static_cast<int>(c)) + " coat, " + SetName(static_cast<int>(boots)) + " boots, " + q->name; } } } }
			}
		}
	}
	CHECKM(holes == 0, "%d gaps in mixed sets, the first: %s", holes, first.c_str());
	// The coats that fall over the knee, over all the boots there are.
	int most = 0; std::string where;
	for (const ArmorSet coat : {ArmorSet::HighSilk, ArmorSet::CrossingRobes, ArmorSet::PrismMail, ArmorSet::Thorncoat, ArmorSet::Snowmantle, ArmorSet::Benikura, ArmorSet::Tsukihara, ArmorSet::Nagare, ArmorSet::Onigara, ArmorSet::Hachisu})
	{
		std::array<int, kSets> out{}; std::array<int, kSets> of{};
		for (const worn::Pose* q : some)
		{
			if (q->name != "idle" && q->name != "run1") { continue; }
			const auto bent = [&](const SkinSheet& s) { SkinSheet o = s; o.pos = worn::Bend(s.pos, s.pull, bind, q->at); o.nrm = worn::Turn(s.nrm, s.pull, bind, q->at); return o; };
			std::vector<SkinSheet> cloth; for (const SkinSheet& s : sets[static_cast<size_t>(coat)].made[3].lods[1]) { if (ArmorShows(s.name, 0)) { cloth.push_back(bent(s)); } }
			Hull hull; for (const SkinSheet& s : cloth) { hull.Add(s); }
			for (size_t b = 0; b < kSets; ++b)
			{
				for (const SkinSheet& s : sets[b].made[2].lods[1])
				{
					if (!ArmorShows(s.name, 0)) { continue; }
					const SkinSheet now = bent(s);
					for (size_t i = 0; i < s.pos.size(); ++i)
					{
						if (s.pos[i].z < 42.f || s.pos[i].z > 66.f || s.pos[i].x < 2.f) { continue; }
						++of[b]; const Hull::Hit h = hull.Over(now.pos[i] - now.nrm[i] * 9.f, now.nrm[i], 9.f); out[b] += h.s && 9.f - h.d > 0.4f ? 1 : 0;
					}
				}
			}
		}
		for (size_t b = 0; b < kSets; ++b)
		{
			const int part = of[b] ? out[b] * 1000 / of[b] : 0; if (part > most) { most = part; where = SetName(static_cast<int>(coat)) + " over " + SetName(static_cast<int>(b)); }
			if (talk) { std::printf("    %s over the boots of %s: %d of %d come through\n", SetName(static_cast<int>(coat)).c_str(), SetName(static_cast<int>(b)).c_str(), out[b], of[b]); }
		}
	}
	std::printf("  mixed sets: no gaps in %zu poses of %d, at most %.1f%% of a knee comes through a coat (%s)\n", some.size(), kSets * (kSets - 1), static_cast<double>(most) / 10.0, where.c_str());
	CHECKM(most <= 15, "%.1f%% of a knee comes through: %s", static_cast<double>(most) / 10.0, where.c_str());
	// The silk veil hangs down his back, which is what a player looks at all day: neither his scarf nor what any coat carries there comes through it.
	most = 0; where.clear();
	for (size_t c = 0; c <= kSets; ++c)
	{
		int out = 0, of = 0;
		for (const worn::Pose* q : some)
		{
			if (q->name != "idle" && q->name != "run1" && q->name != "crouch" && q->name != "ride") { continue; }
			const auto bent = [&](const SkinSheet& s) { SkinSheet o = s; o.pos = worn::Bend(s.pos, s.pull, bind, q->at); o.nrm = worn::Turn(s.nrm, s.pull, bind, q->at); return o; };
			std::vector<SkinSheet> veil; for (const SkinSheet& s : sets[static_cast<size_t>(ArmorSet::HighSilk)].made[0].lods[1]) { if (s.name == "silk_cream") { veil.push_back(bent(s)); } }
			CHECK(!veil.empty()); Hull hull; for (const SkinSheet& s : veil) { hull.Add(s); }
			const int8_t all[4] = {0, 1, 2, 3};
			for (const SkinSheet& s : c < kSets ? sets[c].made[3].lods[1] : ren.lods[1])
			{
				if (c < kSets ? !ArmorShows(s.name, 0) : !RenShows(s.name, all) || s.name.find("scarf") == std::string::npos) { continue; }
				const SkinSheet now = bent(s);
				for (size_t i = 0; i < s.pos.size(); ++i)
				{
					if (s.pos[i].z < 130.f || s.pos[i].z > 166.f || s.pos[i].x > -4.f || std::fabs(s.pos[i].y) > 11.f) { continue; }
					++of; const Hull::Hit h = hull.Over(now.pos[i] - now.nrm[i] * 9.f, now.nrm[i], 9.f); out += h.s && 9.f - h.d > 0.4f ? 1 : 0;
				}
			}
		}
		const std::string what = c < kSets ? SetName(static_cast<int>(c)) : std::string("his scarf"); const int part = of ? out * 1000 / of : 0; if (part >= most) { most = part; where = what; }
		if (talk) { std::printf("    the veil over %s: %d of %d come through\n", what.c_str(), out, of); }
		CHECKM(c < kSets || of > 100, "only %d corners of his scarf are behind him", of);
	}
	std::printf("  the silk veil: at most %.1f%% of what lies below comes through (%s)\n", static_cast<double>(most) / 10.0, where.c_str());
	CHECKM(most <= 10, "%.1f%% comes through the veil: %s", static_cast<double>(most) / 10.0, where.c_str());
}

/** The loose ends of his belt stay in front of the leg they hang on. */
void Belt(const std::vector<worn::Pose>& poses, const worn::Bones& bind)
{
	const SkinBody old = worn::Ren();
	const auto through = [&](const SkinBody& b, bool cut)
	{
		float worst = 0.f; double sum = 0.0; int n = 0;
		Hull hull; for (const SkinSheet& s : b.lods[1]) { if (SurfaceOf(s.name) == "hakama") { hull.Add(s); } }
		for (const SkinSheet& s : b.lods[1])
		{
			if (s.name != (cut ? "brown@sash" : "brown")) { continue; }
			for (size_t i = 0; i < s.pos.size(); i += 2)
			{
				const Vec3& p = s.pos[i]; if (p.x < 14.f || p.z > 92.f || p.z < 62.f || std::fabs(p.y) > 20.f) { continue; }
				// The cloth behind this point, looked for from behind it.
				const Hull::Hit h = hull.Over(p - Vec3(9.f, 0.f, 0.f), {1.f, 0.f, 0.f}, 9.5f); if (!h.s) { continue; }
				std::array<size_t, 3> k{h.s->idx[h.i], h.s->idx[h.i + 1], h.s->idx[h.i + 2]}; if (Cross(h.s->pos[k[1]] - h.s->pos[k[0]], h.s->pos[k[2]] - h.s->pos[k[0]]).x < 0.f) { std::swap(k[1], k[2]); }
				const float before = Dot(p - h.s->pos[k[0]], Norm(Cross(h.s->pos[k[1]] - h.s->pos[k[0]], h.s->pos[k[2]] - h.s->pos[k[0]])));
				for (const worn::Pose& q : poses)
				{
					const Vec3 v = Bent(p, s.pull[i], bind, q.at), a = Bent(h.s->pos[k[0]], h.s->pull[k[0]], bind, q.at), e = Bent(h.s->pos[k[1]], h.s->pull[k[1]], bind, q.at), c = Bent(h.s->pos[k[2]], h.s->pull[k[2]], bind, q.at);
					const float deep = std::min(before, 0.f) - Dot(v - a, Norm(Cross(e - a, c - a))); worst = std::max(worst, deep); sum += deep > 1.5f ? 1.0 : 0.0; ++n;
				}
			}
		}
		return std::pair<float, float>{worst, n ? static_cast<float>(sum / n) : 1.f};
	};
	const auto was = through(old, false), now = through(Ren(), true);
	std::printf("  belt ends in the cloth of the leg: %.1f cm at worst and %.1f%% of all places before, %.1f cm and %.1f%% now\n", static_cast<double>(was.first), static_cast<double>(was.second * 100.f), static_cast<double>(now.first), static_cast<double>(now.second * 100.f));
	CHECKM(was.first > 5.f && now.first < 2.5f && now.second < 0.01f, "%.1f cm", static_cast<double>(now.first));
}

/** What shows is his to choose, and the save keeps it. Everybody who looks like him wears the same. */
void Chosen()
{
	Rig r; Game& g = r.g; g.NewGame();
	Wardrobe& k = g.prog.wardrobe;
	for (int i = 0; i < kGearSlots; ++i) { const GearSlot p = static_cast<GearSlot>(i); k.Grant(ArmorSet::Kilnplate, p); k.Grant(ArmorSet::Mossweave, p); k.Wear(ArmorSet::Kilnplate, p); CHECK(k.Shown(p) == static_cast<int>(ArmorSet::Kilnplate)); }
	CHECK(g.Pretend(GearSlot::Head, Wardrobe::kOwnClothes) && g.Pretend(GearSlot::Chest, static_cast<int>(ArmorSet::Mossweave)) && g.Pretend(GearSlot::Boots, -7));
	CHECK(k.Shown(GearSlot::Head) == -1 && k.Shown(GearSlot::Chest) == static_cast<int>(ArmorSet::Mossweave) && k.look[2] == -1 && k.worn[0] == static_cast<int>(ArmorSet::Kilnplate));
	CHECK(!g.Pretend(GearSlot::Head, static_cast<int>(ArmorSet::HighSilk)) && k.look[0] == Wardrobe::kOwnClothes);
	Body b; k.rank[static_cast<int>(ArmorSet::Kilnplate)][3] = 6; b.Clothe(k); CHECK(b.dress[0] == -1 && b.dress[3] == static_cast<int>(ArmorSet::Mossweave) && b.fitting[3] == 2 && b.fitting[0] == 0);
	CHECK(RenShows("hair@hair", b.dress) && !RenShows("ivory@top", b.dress) && RenShows("Skin_Ren@hand", b.dress) && RenShows("teal@scarf", b.dress));
	const std::string text = g.SaveText(); std::string err;
	g.NewGame(); CHECKM(g.LoadGame(text, "", err), "%s", err.c_str()); const Wardrobe& q = g.prog.wardrobe;
	CHECK(q.look[0] == Wardrobe::kOwnClothes && q.look[1] == -1 && q.look[3] == static_cast<int>(ArmorSet::Mossweave) && q.Shown(GearSlot::Head) == -1);
	// Nonsense in its place shows what is worn.
	Wardrobe odd = k; bool mine[kWeapons] = {}; odd.look[0] = -9; odd.Settle(mine); CHECK(odd.look[0] == -1 && odd.Shown(GearSlot::Head) == static_cast<int>(ArmorSet::Kilnplate));
	// Put on while a page is open, when nothing ticks, it shows on him all the same.
	{
		Cast c; g.prog.wardrobe = Wardrobe(); c.Tick(1.f / 60.f, g); const Body* him = c.Find(Cast::kHeroKey); CHECK(him && him->dress[3] == -1);
		g.prog.wardrobe.Grant(ArmorSet::Snowmantle, GearSlot::Chest); g.prog.wardrobe.Wear(ArmorSet::Snowmantle, GearSlot::Chest); c.Redress(g);
		him = c.Find(Cast::kHeroKey); CHECK(him && him->dress[3] == static_cast<int>(ArmorSet::Snowmantle));
	}
}
} // namespace

int main(int argc, char** argv)
{
	const std::string only = argc > 1 ? argv[1] : "";
	const std::vector<worn::Pose> poses = worn::Poses(); const worn::Bones bind = worn::Bind(Ren());
	static std::array<Outfit, kSets> sets;
	for (int s = 0; s < kSets; ++s) { for (int g = 0; g < kGearSlots; ++g) { sets[static_cast<size_t>(s)].made[static_cast<size_t>(g)] = Forge().Make(static_cast<ArmorSet>(s), static_cast<GearSlot>(g)); } }
	if (only == "mixed") { Mixed(sets, poses, bind); return Done("armor"); }
	Files(sets); Covered(sets, poses, bind); Outlines(sets, poses, bind); Mixed(sets, poses, bind); Belt(poses, bind); Chosen();
	return Done("armor");
}
