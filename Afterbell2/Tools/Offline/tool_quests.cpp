// tool_quests          writes Docs/Quests.md: every quest, choice and weapon source by region, from the tables of the game
// tool_quests purse    prints what the whole game pays once, by region and by kind
// tool_quests tricks   prints which kinds of steps every story quest of a region is made of
#include "questbook.h"
#include <cstdio>
#include <cstring>
using namespace ab;

static void Purse(const World& w, const QuestLog& q)
{
	const book::Purse all = book::Count(w, q);
	const auto Row = [](const char* a, const char* b, const book::Pay& p) { std::printf("%-20s %-24s %4d %7d %7d %7d %6d %6d %7d\n", a, b, p.n, p.xp, p.silver, p.salvage, p.ingots, p.points, p.weapons); };
	const auto Head = [] { std::printf("%-20s %-24s %4s %7s %7s %7s %6s %6s %7s\n", "region", "from", "n", "xp", "silver", "salvage", "ingots", "points", "weapons"); };
	book::Pay kinds[book::kFroms], sum;
	Head();
	for (const auto& [r, row] : all) { book::Pay land; for (int k = 0; k < book::kFroms; ++k) { if (row[k].n > 0) { Row(GetRegion(r).name, book::Name(static_cast<book::From>(k)), row[k]); } land += row[k]; kinds[k] += row[k]; } Row(GetRegion(r).name, "together", land); sum += land; }
	std::printf("\n"); Head();
	for (int k = 0; k < book::kFroms; ++k) { Row("all regions", book::Name(static_cast<book::From>(k)), kinds[k]); }
	Row("all regions", "everything once", sum);
	Cost top; for (int r = 1; r <= kTopRank; ++r) { const Cost c = RankCost(r); top.silver += c.silver; top.salvage += c.salvage; top.ingots += c.ingots; }
	std::printf("\nOne thing from +0 to +%d costs %d silver, %d salvage and %d ingots. All of it raises %d by silver, %d by salvage, %d by ingots.\n", kTopRank, top.silver, top.salvage, top.ingots, sum.silver / top.silver, sum.salvage / top.salvage, sum.ingots / top.ingots);
	Progress p; p.AddXp(sum.xp); std::printf("All of it once is level %d: %d skill points from levels, %d from guardians and hidden shrines.\n", p.level + 1, 2 * p.level, sum.points);
}
static void Tricks(const QuestLog& q)
{
	static const char* const goals[] = {"reach", "talk", "use", "clear", "slay", "slay", "bells", "RACE", "GUIDE", "DELIVER", "ending", "choose", "read", "parts", "carry", "ESCORT", "HUNT", "DEFEND", "HERD", "ORDER", "WAIT", "befriend", "trail", "trial"};
	for (int r = 0; r < kRegions; ++r)
	{
		std::printf("%s\n", GetRegion(static_cast<Region>(r)).name);
		for (const QuestDef& d : q.defs)
		{
			const book::Kind k = book::Of(q, d);
			if (static_cast<int>(d.region) != r || (k != book::Kind::Main && k != book::Kind::Deed && k != book::Kind::Story)) { continue; }
			std::printf("  %-10s %-22s", book::Name(k), d.id.c_str());
			for (const QuestStep& s : d.steps) { std::printf(" %s%s", goals[static_cast<int>(s.goal)], s.goal == Goal::Wait ? ("(" + s.until + ")").c_str() : s.fragile ? "(fragile)" : ""); }
			std::printf("%s\n", d.gift != Weapon::Count ? (std::string("  -> ") + GetWeapon(d.gift).name).c_str() : "");
		}
	}
}
int main(int argc, char** argv)
{
	static World w; w.Build();
	static Progress p; static QuestLog q; q.Bind(&w, &p, nullptr);
	if (argc > 1 && !std::strcmp(argv[1], "purse")) { Purse(w, q); return 0; }
	if (argc > 1 && !std::strcmp(argv[1], "tricks")) { Tricks(q); return 0; }
	const std::string path = argc > 1 ? argv[1] : std::string(AB_ROOT) + "/Docs/Quests.md", text = book::Page(w, q);
	std::FILE* f = std::fopen(path.c_str(), "wb");
	if (!f) { return 1; }
	std::fwrite(text.data(), 1, text.size(), f); std::fclose(f);
	std::printf("%s: %zu quests, %zu choices\n", path.c_str(), q.defs.size(), q.choices.size());
	return 0;
}
