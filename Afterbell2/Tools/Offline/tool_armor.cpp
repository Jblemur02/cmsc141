// Draws Ren in his armor with a small painter of its own, fast enough to look at every set in every pose.
//   tool_armor look OUT.ppm TEXTURES SET,SET.. POSE,POSE.. [ANGLE,ANGLE..] [FITTING] [WIDTH] [near]   sets by number or "all" or "own", or one for each slot as 3+0+7+-1; TEXTURES holds small .ppm pictures of the surfaces
//   tool_armor bodies FOLDER                                                     writes every piece as a body file, for Tools/Art/people/pose.py
//   tool_armor list                                                              triangles of every piece, and the names of the poses
#include "worn.h"
#include "ab/Cast.h"
#include "ab/Drape.h"
#include "ab/Json.h"
#include <array>
#include <cstdlib>
#include <map>
#include <sstream>
using namespace ab;

struct Paint { std::vector<float> rgb; int w = 0, h = 0; float tint[3] = {1, 1, 1}, rough = 1.f, metal = 0.f, glow = 0.f; };
struct Painter
{
	std::string folder; std::map<std::string, Paint> book;
	Painter(const std::string& f) : folder(f)
	{
		const std::string room = std::string(AB_ROOT) + "/Content/Afterbell/Import/People/"; std::string err;
		for (const std::string& file : {room + "people.json", room + "rows/Armor.json"})
		{
			const Json j = Json::Parse(ReadAll(file), err);
			for (const auto& [name, row] : j["fabric"].Fields())
			{
				Paint p; const std::vector<Json>& r = row.Items(); for (size_t i = 0; i < 3; ++i) { p.tint[i] = r[1].Items()[i].F(); }
				p.rough = r[2].F(); p.metal = r[3].F(); if (r[0].S() == "Glow") { p.glow = r[2].F(); } else { Load(p, r[0].S()); } book[name] = p;
			}
		}
		for (const char* n : {"Skin_Ren", "Eye_Ren"}) { Paint p; Load(p, n); book[n] = p; }
	}
	void Load(Paint& p, const std::string& set)
	{
		const std::string d = ReadAll(folder + "/" + set + ".ppm"); int at = 2, v[3] = {}; if (d.size() < 16) { return; }
		for (int& x : v) { while (d[static_cast<size_t>(at)] <= ' ') { ++at; } x = std::atoi(d.c_str() + at); while (d[static_cast<size_t>(at)] > ' ') { ++at; } } ++at;
		p.w = v[0]; p.h = v[1]; p.rgb.resize(static_cast<size_t>(p.w * p.h * 3)); for (size_t i = 0; i < p.rgb.size(); ++i) { p.rgb[i] = std::pow(static_cast<float>(static_cast<uint8_t>(d[static_cast<size_t>(at) + i])) / 255.f, 2.2f); }
	}
	void At(const Paint& p, Vec2 uv, float out[3]) const
	{
		for (int i = 0; i < 3; ++i) { out[i] = p.tint[i]; } if (!p.w) { return; }
		const int x = static_cast<int>((uv.x - std::floor(uv.x)) * static_cast<float>(p.w)) % p.w, y = static_cast<int>((uv.y - std::floor(uv.y)) * static_cast<float>(p.h)) % p.h;
		for (int i = 0; i < 3; ++i) { out[i] *= p.rgb[static_cast<size_t>((y * p.w + x) * 3 + i)]; }
	}
};
struct Picture { int w, h; std::vector<float> rgb, z; Picture(int a, int b) : w(a), h(b), rgb(static_cast<size_t>(a * b * 3), 0.f), z(static_cast<size_t>(a * b), -1e9f) { for (size_t i = 0; i < rgb.size(); i += 3) { rgb[i] = 0.34f; rgb[i + 1] = 0.37f; rgb[i + 2] = 0.40f; } } };

static void Draw(Picture& o, const Painter& paint, const Paint& p, const SkinSheet& s, const std::vector<Vec3>& pos, const std::vector<Vec3>& nrm, float yaw, int x0, int y0, int w, int h, const Vec3& eye, float tall, bool mark)
{
	const Vec3 see = YawDir(yaw), right{-see.y, see.x, 0.f}; const float k = static_cast<float>(h) / tall; // `see` points from him to the camera
	const Vec3 key = Norm(see * 0.55f + right * -0.65f + Vec3(0.f, 0.f, 0.75f)), rim = Norm(see * -0.8f + right * 0.5f + Vec3(0.f, 0.f, 0.5f));
	std::vector<Vec3> v(pos.size()); for (size_t i = 0; i < pos.size(); ++i) { const Vec3 d = pos[i] - eye; v[i] = {static_cast<float>(w) * 0.5f + Dot(d, right) * k, static_cast<float>(h) * 0.5f - d.z * k, Dot(d, see)}; }
	for (size_t i = 0; i + 2 < s.idx.size(); i += 3)
	{
		const uint32_t a = s.idx[i], b = s.idx[i + 1], c = s.idx[i + 2]; const Vec3 &A = v[a], &B = v[b], &C = v[c]; const float area = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x); if (std::fabs(area) < 1e-6f) { continue; }
		const int lx = std::max(0, static_cast<int>(std::min({A.x, B.x, C.x}))), hx = std::min(w - 1, static_cast<int>(std::max({A.x, B.x, C.x})) + 1), ly = std::max(0, static_cast<int>(std::min({A.y, B.y, C.y}))), hy = std::min(h - 1, static_cast<int>(std::max({A.y, B.y, C.y})) + 1);
		for (int y = ly; y <= hy; ++y) for (int x = lx; x <= hx; ++x)
		{
			const float px = static_cast<float>(x) + 0.5f, py = static_cast<float>(y) + 0.5f, u = ((B.x - px) * (C.y - py) - (B.y - py) * (C.x - px)) / area, t = ((C.x - px) * (A.y - py) - (C.y - py) * (A.x - px)) / area, q = 1.f - u - t; if (u < 0.f || t < 0.f || q < 0.f) { continue; }
			const size_t at = static_cast<size_t>((y0 + y) * o.w + x0 + x); const float z = A.z * u + B.z * t + C.z * q; if (z <= o.z[at]) { continue; } o.z[at] = z;
			Vec3 n = Norm(nrm[a] * u + nrm[b] * t + nrm[c] * q); const float face = Dot(n, see); if (face < 0.f) { n = -n; }
			float base[3]; paint.At(p, {s.uv[a].x * u + s.uv[b].x * t + s.uv[c].x * q, s.uv[a].y * u + s.uv[b].y * t + s.uv[c].y * q}, base); if (mark) { base[0] = 1.f; base[1] = 0.f; base[2] = 0.9f; }
			const float ao = 0.35f + 0.65f * (static_cast<float>(s.shade[a]) * u + static_cast<float>(s.shade[b]) * t + static_cast<float>(s.shade[c]) * q) / 255.f, kd = std::max(0.f, Dot(n, key)), sky = 0.5f + 0.5f * n.z, back = std::max(0.f, Dot(n, rim));
			const Vec3 half = Norm(key + see); const float gloss = Clamp01(1.25f - p.rough), spec = std::pow(std::max(0.f, Dot(n, half)), 6.f + 50.f * gloss) * (0.06f + 0.7f * gloss) + back * back * 0.10f;
			const float warm[3] = {1.9f, 1.75f, 1.5f}, cold[3] = {0.52f, 0.60f, 0.70f}; const float env = 0.35f + 0.65f * std::pow(Clamp01(0.5f + 0.5f * (2.f * Dot(n, see) * n.z - see.z)), 2.f);
			for (size_t j = 0; j < 3; ++j) { const float lit = base[j] * (1.f - 0.55f * p.metal) * (kd * warm[j] + cold[j] * sky * ao + back * 0.35f) + (p.metal > 0.f ? base[j] : 0.25f) * spec * warm[j] * (1.f + 2.f * p.metal) + p.metal * base[j] * env * 0.9f * ao; o.rgb[at * 3 + j] = p.glow > 0.f ? p.tint[j] * (0.7f + 0.2f * p.glow) : lit; }
		}
	}
}
static std::vector<std::string> Words(const std::string& s) { std::vector<std::string> out; std::stringstream in(s); std::string w; while (std::getline(in, w, ',')) { out.push_back(w); } return out; }

int main(int argc, char** argv)
{
	const std::string mode = argc > 1 ? argv[1] : "list"; SkinBody ren = worn::Ren(); CutRen(ren); const ArmorForge forge(ren);
	if (mode == "list")
	{
		for (int s = 0; s < kSets; ++s) { size_t sum[3] = {}; std::printf("%-16s", GetSet(static_cast<ArmorSet>(s)).name); for (int g = 0; g < kGearSlots; ++g) { const SkinBody b = forge.Make(static_cast<ArmorSet>(s), static_cast<GearSlot>(g)); std::printf("  %s %zu/%zu/%zu (%zu)", SlotName(static_cast<GearSlot>(g)), b.Triangles(0), b.Triangles(1), b.Triangles(2), b.lods[0].size()); for (int l = 0; l < 3; ++l) { sum[l] += b.Triangles(l); } } std::printf("  = %zu/%zu/%zu\n", sum[0], sum[1], sum[2]); }
		for (const worn::Pose& p : worn::Poses()) { std::printf("%s ", p.name.c_str()); } std::printf("\n"); return 0;
	}
	if (mode == "bodies" && argc > 2)
	{
		const auto put = [&](const std::string& name, const SkinBody& b) { const std::vector<uint8_t> d = WriteBody(b); if (std::FILE* f = std::fopen((std::string(argv[2]) + "/" + name + ".abm").c_str(), "wb")) { std::fwrite(d.data(), 1, d.size(), f); std::fclose(f); } };
		for (int s = 0; s < kSets; ++s)
		{
			// Ren in a whole set as one body, and the set at its last rank.
			const int8_t all[4] = {static_cast<int8_t>(s), static_cast<int8_t>(s), static_cast<int8_t>(s), static_cast<int8_t>(s)}; SkinBody whole; whole.bind = ren.bind;
			for (size_t l = 0; l < ren.lods.size(); ++l) { whole.lods.emplace_back(); for (const SkinSheet& q : ren.lods[l]) { if (RenShows(q.name, all)) { whole.lods.back().push_back(q); whole.lods.back().back().name = SurfaceOf(q.name); } } }
			for (int g = 0; g < kGearSlots; ++g) { const SkinBody b = forge.Make(static_cast<ArmorSet>(s), static_cast<GearSlot>(g)); for (size_t l = 0; l < b.lods.size(); ++l) { for (const SkinSheet& q : b.lods[l]) { if (ArmorShows(q.name, argc > 3 ? std::atoi(argv[3]) : 0)) { whole.lods[l].push_back(q); whole.lods[l].back().name = SurfaceOf(q.name); } } } }
			put(std::string("Worn_") + GetSet(static_cast<ArmorSet>(s)).id, whole);
		}
		return 0;
	}
	if (mode != "look" || argc < 6) { std::printf("see the head of tool_armor.cpp\n"); return 1; }
	const Painter paint(argv[3]); std::vector<std::array<int, 4>> sets;
	for (const std::string& w : Words(argv[4]))
	{
		if (w == "all") { for (int i = 0; i < kSets; ++i) { sets.push_back({i, i, i, i}); } continue; }
		std::array<int, 4> one{-1, -1, -1, -1};
		if (w != "own") { size_t at = 0; for (size_t g = 0; g < 4; ++g) { one[g] = std::atoi(w.c_str() + at); const size_t next = w.find('+', at); if (next != std::string::npos) { at = next + 1; } } }
		sets.push_back(one);
	}
	std::vector<const worn::Pose*> poses; const std::vector<worn::Pose> every = worn::Poses(); for (const std::string& w : Words(argv[5])) { for (const worn::Pose& p : every) { if (p.name == w) { poses.push_back(&p); } } }
	std::vector<float> angles; for (const std::string& w : Words(argc > 6 ? argv[6] : "25,90,205")) { angles.push_back(static_cast<float>(std::atof(w.c_str()))); }
	const int fit = argc > 7 ? std::atoi(argv[7]) : 0, wide = (argc > 8 ? std::atoi(argv[8]) : 220) * 2, high = wide * 5 / 4; const std::string near = argc > 9 ? argv[9] : ""; const bool mark = std::getenv("MARK") != nullptr; const int level = std::getenv("LEVEL") ? std::atoi(std::getenv("LEVEL")) : 0;
	const int cols = static_cast<int>(poses.size() * angles.size()); Picture o(wide * cols, high * static_cast<int>(sets.size())); const worn::Bones bind = worn::Bind(ren);
	for (size_t r = 0; r < sets.size(); ++r)
	{
		std::vector<SkinSheet> wear; int8_t dress[4]; for (int g = 0; g < kGearSlots; ++g) { const char* only = std::getenv("SLOT"); dress[g] = static_cast<int8_t>(only && std::string(only) != SlotName(static_cast<GearSlot>(g)) ? -1 : sets[r][static_cast<size_t>(g)]); }
		for (const SkinSheet& s : ren.lods[static_cast<size_t>(level)]) { if (RenShows(s.name, dress)) { wear.push_back(s); } } const size_t own = wear.size();
		for (int g = 0; g < kGearSlots; ++g) { if (dress[g] >= 0) { const SkinBody piece = forge.Make(static_cast<ArmorSet>(dress[g]), static_cast<GearSlot>(g)); for (const SkinSheet& s : piece.lods[static_cast<size_t>(level)]) { if (ArmorShows(s.name, fit)) { wear.push_back(s); } } } }
		for (size_t q = 0; q < poses.size(); ++q)
		{
			const worn::Pose& p = *poses[q]; Vec3 mid = (p.at[0].pos + p.at[1].pos) * 0.5f; mid.z += 4.f; float tall = 205.f;
			if (near == "head") { mid = p.at[2].Apply({2.f, 0.f, 2.f}); tall = 62.f; } else if (near == "chest") { mid = p.at[1].Apply({0.f, 0.f, 16.f}); tall = 100.f; } else if (near == "legs") { mid = p.at[0].Apply({0.f, 0.f, -58.f}); tall = 118.f; } else if (near == "hand") { mid = p.at[8].pos; tall = 60.f; }
			for (size_t i = 0; i < wear.size(); ++i)
			{
				const SkinSheet& s = wear[i]; const auto f = paint.book.find(SurfaceOf(s.name)); if (f == paint.book.end()) { std::printf("no surface %s\n", s.name.c_str()); continue; }
				const std::vector<Vec3> pos = worn::Bend(s.pos, s.pull, bind, p.at), nrm = worn::Turn(s.nrm, s.pull, bind, p.at); const bool cloth = mark && i < own && s.name.find("@face") == std::string::npos && s.name.find("@hand") == std::string::npos;
				for (size_t v = 0; v < angles.size(); ++v) { Draw(o, paint, f->second, s, pos, nrm, angles[v], static_cast<int>(q * angles.size() + v) * wide, static_cast<int>(r) * high, wide, high, mid, tall, cloth); }
			}
			// What hangs from it, after it has come to rest in this pose.
			Wardcloth cloth; const int8_t fits[4] = {static_cast<int8_t>(fit), static_cast<int8_t>(fit), static_cast<int8_t>(fit), static_cast<int8_t>(fit)}; for (int i = 0; i < 150; ++i) { cloth.Tick(1.f / 60.f, dress, fits, p.a, p.in); }
			for (const Drape& d : cloth.hung)
			{
				MeshPart m; d.Mesh(m); SkinSheet s; s.pos = m.pos; s.nrm = m.nrm; s.uv = m.uv; s.idx = m.idx; s.shade.assign(m.pos.size(), 215); const auto f = paint.book.find(d.def->cloth); if (f == paint.book.end()) { std::printf("no surface %s\n", d.def->cloth); continue; }
				for (size_t v = 0; v < angles.size(); ++v) { Draw(o, paint, f->second, s, s.pos, s.nrm, angles[v], static_cast<int>(q * angles.size() + v) * wide, static_cast<int>(r) * high, wide, high, mid, tall, false); }
			}
			if (dress[3] < 0 || ScarfShows(dress))
			{
				const auto f = paint.book.find("teal"); MeshPart m; Animator a = p.a; for (int i = 0; i < 90; ++i) { a.Tick(1.f / 60.f, p.in); } for (const Ribbon& b : a.scarf) { Cast::Cloth(b, m); } SkinSheet s; s.pos = m.pos; s.nrm = m.nrm; s.uv = m.uv; s.idx = m.idx; s.shade.assign(m.pos.size(), 215);
				if (f != paint.book.end()) { for (size_t v = 0; v < angles.size(); ++v) { Draw(o, paint, f->second, s, s.pos, s.nrm, angles[v], static_cast<int>(q * angles.size() + v) * wide, static_cast<int>(r) * high, wide, high, mid, tall, false); } }
			}
			if (p.main != Gear::None)
			{
				for (const auto& [gear, joint] : {std::pair{p.main, Joint::Grip}, std::pair{p.off, Joint::GripL}})
				{
					if (gear == Gear::None) { continue; } const Frame3& f = p.a.joints[static_cast<size_t>(joint)];
					for (const MeshPart& m : GetGear(gear).parts) { SkinSheet s; s.pos = m.pos; s.nrm = m.nrm; s.uv = m.uv; s.idx = m.idx; s.shade.assign(m.pos.size(), 255); for (Vec3& x : s.pos) { x = f.Apply(x); } for (Vec3& x : s.nrm) { x = f.m.Apply(x); } Paint c; const MatDef& d = GetMat(m.mat); c.tint[0] = d.r; c.tint[1] = d.g; c.tint[2] = d.b; c.rough = d.rough; c.metal = d.metal; for (size_t v = 0; v < angles.size(); ++v) { Draw(o, paint, c, s, s.pos, s.nrm, angles[v], static_cast<int>(q * angles.size() + v) * wide, static_cast<int>(r) * high, wide, high, mid, tall, false); } }
				}
			}
		}
	}
	std::FILE* f = std::fopen(argv[2], "wb"); if (!f) { return 1; }
	std::fprintf(f, "P6\n%d %d\n255\n", o.w / 2, o.h / 2); std::vector<uint8_t> line(static_cast<size_t>(o.w / 2 * 3));
	for (int y = 0; y + 1 < o.h; y += 2) { for (int x = 0; x + 1 < o.w; x += 2) { for (int c = 0; c < 3; ++c) { float sum = 0.f; for (int k = 0; k < 4; ++k) { sum += std::min(1.f, o.rgb[static_cast<size_t>(((y + k / 2) * o.w + x + k % 2) * 3 + c)]); } line[static_cast<size_t>(x / 2 * 3 + c)] = static_cast<uint8_t>(std::pow(sum * 0.25f, 1.f / 2.2f) * 255.f); } } std::fwrite(line.data(), 1, line.size(), f); }
	std::fclose(f); return 0;
}
