// tool_weapons                       writes Docs/Weapons.md: every weapon and how far it is
// tool_weapons sheet FILE.svg [WHO]  the outlines side by side, with how much each differs from the nearest of its family
// tool_weapons models FILE.bin [WHO] the models standing in a row, in the preview format of tool_scene
// WHO is first, second, ranged, own (every weapon with a look of its own), a family ("War fan") or a weapon's id. Without it: own.
#include "ab/ArmSheet.h"
#include "ab/Side.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace ab;

static std::vector<Weapon> Pick(const std::string& who)
{
	if (who == "first") { return OnShelf(Shelf::First); }
	if (who == "second") { return OnShelf(Shelf::Second); }
	if (who == "ranged") { return OnShelf(Shelf::Ranged); }
	std::vector<Weapon> v;
	for (int i = 0; i < kWeapons; ++i) { const Weapon w = static_cast<Weapon>(i); const ArmEntry& a = GetArm(w); if (who == a.family || who == a.id || (who == "own" && SheetOf(w).look)) { v.push_back(w); } }
	return v;
}

static int Sheet(const char* path, const std::vector<Weapon>& list)
{
	std::FILE* f = std::fopen(path, "wb");
	if (!f) { return 1; }
	const int across = 4, wide = 430, high = 190, rows = (static_cast<int>(list.size()) + across - 1) / across;
	std::fprintf(f, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" font-family=\"sans-serif\"><rect width=\"100%%\" height=\"100%%\" fill=\"#14171b\"/>\n", across * wide, rows * high);
	for (size_t n = 0; n < list.size(); ++n)
	{
		const Weapon w = list[n];
		const float x = static_cast<float>(static_cast<int>(n) % across * wide), y = static_cast<float>(static_cast<int>(n) / across * high);
		Canvas c;
		DrawArm(c, w, x + 15.f, y + 34.f, static_cast<float>(wide - 30), 118.f, {0.88f, 0.76f, 0.55f, 1.f});
		for (const Canvas::Cmd& m : c.cmds)
		{
			for (size_t i = 0; i + 2 < m.i.size(); i += 3)
			{
				const UiVertex &a = m.v[m.i[i]], &b = m.v[m.i[i + 1]], &d = m.v[m.i[i + 2]];
				if (a.c.a < 0.1f || b.c.a < 0.1f || d.c.a < 0.1f) { continue; }
				std::fprintf(f, "<path d=\"M%.1f %.1fL%.1f %.1fL%.1f %.1fz\" fill=\"%s\"/>", static_cast<double>(a.x), static_cast<double>(a.y), static_cast<double>(b.x), static_cast<double>(b.y), static_cast<double>(d.x), static_cast<double>(d.y), a.c.a < 0.9f ? "#7a6a4d" : "#e0c28c");
			}
		}
		float least = 1.f; Weapon next = Weapon::Count;
		for (int i = 0; i < kWeapons; ++i) { const Weapon o = static_cast<Weapon>(i); if (o != w && !std::strcmp(GetArm(o).family, GetArm(w).family)) { const float k = Unlike(SideOf(w), SideOf(o)); if (k < least) { least = k; next = o; } } }
		std::fprintf(f, "\n<text x=\"%.0f\" y=\"%.0f\" fill=\"#ddd\" font-size=\"17\">%s</text><text x=\"%.0f\" y=\"%.0f\" fill=\"#888\" font-size=\"13\">%s%s%s %.2f</text>\n", static_cast<double>(x + 15.f), static_cast<double>(y + 24.f), GetArm(w).name, static_cast<double>(x + 15.f), static_cast<double>(y + 172.f), GetArm(w).family, next == Weapon::Count ? "" : ", nearest ", next == Weapon::Count ? "" : GetArm(next).name, static_cast<double>(least));
	}
	std::fputs("</svg>\n", f);
	std::fclose(f);
	return 0;
}

static void U(std::FILE* f, uint32_t v) { std::fwrite(&v, 4, 1, f); }
static void F(std::FILE* f, float v) { std::fwrite(&v, 4, 1, f); }
static void S(std::FILE* f, const char* s) { const uint32_t n = static_cast<uint32_t>(std::strlen(s)); U(f, n); std::fwrite(s, 1, n, f); }
static int Models(const char* path, const std::vector<Weapon>& list)
{
	std::FILE* f = std::fopen(path, "wb");
	if (!f) { return 1; }
	U(f, static_cast<uint32_t>(kMats));
	for (int i = 0; i < kMats; ++i) { const MatDef& m = GetMat(static_cast<Mat>(i)); const PaintDef& p = GetPaint(static_cast<Mat>(i)); S(f, m.id); S(f, p.set); for (const float v : {p.r, p.g, p.b, m.rough, m.metal, m.glow}) { F(f, v); } }
	U(f, static_cast<uint32_t>(list.size()));
	for (const Weapon w : list)
	{
		// They stand on their pommels, flat side to the south.
		const KitMesh& k = GetGear(static_cast<Gear>(w));
		std::printf("%-22s %6zu triangles, from %.0f %.0f %.0f to %.0f %.0f %.0f\n", GetArm(w).id, k.Triangles(), static_cast<double>(k.lo.x), static_cast<double>(k.lo.y), static_cast<double>(k.lo.z), static_cast<double>(k.hi.x), static_cast<double>(k.hi.y), static_cast<double>(k.hi.z));
		const auto Up = [](const Vec3& v) { return Vec3(v.z, v.y, v.x); };
		S(f, GetArm(w).id); U(f, static_cast<uint32_t>(k.parts.size()));
		for (const MeshPart& p : k.parts)
		{
			U(f, static_cast<uint32_t>(p.mat)); U(f, static_cast<uint32_t>(p.pos.size())); U(f, static_cast<uint32_t>(p.idx.size()));
			for (const Vec3& v : p.pos) { const Vec3 q = Up(v); F(f, q.x); F(f, q.y); F(f, q.z - k.lo.x + 4.f); }
			for (const Vec3& v : p.nrm) { const Vec3 q = Up(v); F(f, q.x); F(f, q.y); F(f, q.z); }
			for (const Vec2& v : p.uv) { F(f, v.x); F(f, v.y); }
			for (size_t i = 0; i + 2 < p.idx.size(); i += 3) { U(f, p.idx[i]); U(f, p.idx[i + 2]); U(f, p.idx[i + 1]); }
		}
	}
	U(f, static_cast<uint32_t>(list.size()));
	float y = 0.f;
	for (size_t i = 0; i < list.size(); ++i) { const KitMesh& k = GetGear(static_cast<Gear>(list[i])); y += 14.f - k.lo.y; U(f, static_cast<uint32_t>(i)); for (const float v : {0.f, y, 0.f, 0.f, 1.f, 1.f, 1.f}) { F(f, v); } y += k.hi.y + 14.f; }
	std::printf("the row is %.0f cm long\n", static_cast<double>(y));
	const int n = 101;
	U(f, static_cast<uint32_t>(n));
	for (int j = 0; j < n; ++j) { for (int i = 0; i < n; ++i) { F(f, -5000.f + 100.f * static_cast<float>(i)); F(f, -5000.f + 100.f * static_cast<float>(j)); F(f, 0.f); U(f, static_cast<uint32_t>(Mat::Sand)); } }
	std::fclose(f);
	return 0;
}

int main(int argc, char** argv)
{
	const std::string mode = argc > 1 ? argv[1] : "", who = argc > 3 ? argv[3] : "own";
	if (mode == "sheet" && argc > 2) { return Sheet(argv[2], Pick(who)); }
	if (mode == "models" && argc > 2) { return Models(argv[2], Pick(who)); }
	const std::string path = argc > 1 ? argv[1] : std::string(AB_ROOT) + "/Docs/Weapons.md", text = WeaponList();
	std::FILE* f = std::fopen(path.c_str(), "wb");
	if (!f) { std::printf("cannot write %s\n", path.c_str()); return 1; }
	std::fwrite(text.data(), 1, text.size(), f);
	std::fclose(f);
	std::printf("%s\n", path.c_str());
	return 0;
}
