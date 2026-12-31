// The quests of twelve regions as one book: nobody has another's name, no two things answer to one id, no region tells the same trick twice, and every page is short, plain and in one spelling.
// parts: names tricks texts purse doc
#include "check.h"
#include "questbook.h"
#include <cstring>
using namespace ab;

namespace
{
struct Book { World w; Progress p; QuestLog q; Book() { w.Build(); q.Bind(&w, &p, nullptr); } };
Book& Here() { static Book b; return b; }

/** Everything a player can read or hear about a quest, with where it is from. Conditions come along for those that are only said later. */
struct Said { std::string where, text, when; };
std::vector<Said> All()
{
	const Book& b = Here(); std::vector<Said> v;
	for (const QuestDef& d : b.q.defs) { v.push_back({d.id, d.name, ""}); v.push_back({d.id, d.thanks, ""}); v.push_back({d.id, d.change, ""}); for (const QuestStep& s : d.steps) { v.push_back({d.id, s.text, ""}); v.push_back({d.id, s.trouble, ""}); } }
	for (const ChoiceDef& c : b.q.choices) { v.push_back({c.id, c.title, ""}); v.push_back({c.id, c.question, ""}); for (const ChoiceSide& s : c.side) { for (const std::string& t : {s.act, s.text, s.said}) { v.push_back({c.id, t, ""}); } } }
	for (const std::vector<FolkRule>* rules : {&b.q.folk.rules, &b.q.folk.hails}) { for (const FolkRule& f : *rules) { for (const std::string& t : f.lines) { v.push_back({f.who, t, f.when}); } } }
	for (const FolkTalk& t : b.q.folk.talks) { for (const std::string& l : t.lines) { v.push_back({t.about, l, t.when}); } }
	for (const FolkName& n : b.q.folk.names) { v.push_back({n.who, n.name, n.when}); }
	for (const FolkLock& l : b.q.folk.locks) { v.push_back({l.who, l.say, l.when}); }
	for (const StallGood& s : b.q.goods) { v.push_back({s.stall, s.name, s.when}); }
	for (const Thing& t : b.w.things) { v.push_back({t.id, t.name, ""}); if (t.kind != ThingKind::Berth && t.text.find(' ') != std::string::npos) { v.push_back({t.id, t.text, ""}); } }
	for (const Encounter& e : b.w.encounters) { v.push_back({e.id, e.name, ""}); }
	for (const Outpost& o : b.w.outposts) { v.push_back({o.id, o.name, ""}); v.push_back({o.id, o.story, ""}); }
	return v;
}

void Names()
{
	const Book& b = Here();
	// Rules, markers and saves go by the id alone.
	std::map<std::string, int> ids; for (const Thing& t : b.w.things) { ++ids[t.id]; } for (const Encounter& e : b.w.encounters) { ++ids[e.id]; }
	for (const auto& [id, n] : ids) { CHECKM(n == 1, "%d things answer to '%s'", n, id.c_str()); }
	std::set<std::string> quests; for (const QuestDef& d : b.q.defs) { CHECKM(quests.insert(d.id).second, "two quests are called '%s'", d.id.c_str()); }
	std::set<std::string> titles; for (const QuestDef& d : b.q.defs) { CHECKM(titles.insert(d.name).second, "two quests have the title '%s'", d.name.c_str()); }
	// Whoever is spoken to has a name of his own. What stands before it, or follows a comma, is what he does.
	static const std::set<std::string> trades = {"Old", "Little", "Master", "Smith", "Captain", "Abbess", "Foreman", "Grandfather", "Gunsmith", "Quartermaster", "Bowyer", "Guide", "Roper", "Potter", "Somebody", "Boy", "Caravan", "Forge", "Another", "Nobody", "The", "A", "An", "Two", "Three", "Four", "Five", "She", "He", "Those", "Your", "Farmer", "Trader", "Merchant", "Miner", "Watchman", "Dockhand", "Fisher", "Weaver", "Soot-marked", "Second", "Third", "First", "Boat", "Gate", "Cloth", "Salt", "Fare", "Lantern", "Lens", "Lift", "Lime", "Name", "Page", "Reed", "Sap", "Shell", "Market", "Pass", "Mountain", "Resident", "Traveler", "Pilgrim", "Trapped", "Quarryman", "Stonecutter", "Gardener", "Tinker", "Drover", "Clerk", "Vale", "Net", "Harbor", "Cedar", "Quay"};
	std::map<std::string, std::set<std::string>> people; int named = 0;
	for (const Thing& t : b.w.things)
	{
		if ((t.kind != ThingKind::Resident && t.kind != ThingKind::Evacuee) || t.look >= 20) { continue; }
		std::string head = t.name.substr(0, t.name.find(',')), first;
		for (size_t i = 0; i < head.size() && first.empty();) { const size_t e = std::min(head.find(' ', i), head.size()); const std::string word = head.substr(i, e - i); if (word[0] >= 'A' && word[0] <= 'Z' && !trades.count(word)) { first = word; } i = e + 1; }
		if (first.empty()) { continue; }
		++named; people[first].insert(t.id);
	}
	for (const auto& [name, who] : people) { std::string list; for (const std::string& id : who) { list += " " + id; } CHECKM(who.size() == 1, "%zu people are called %s:%s", who.size(), name.c_str(), list.c_str()); }
	std::printf("  %zu ids, %zu quests, %d people with names\n", ids.size(), quests.size(), named);
	for (const auto& [name, who] : people) { std::printf(" %s", name.c_str()); (void)who; } std::printf("\n");
}

void Tricks()
{
	const Book& b = Here(); int all = 0, stories = 0;
	for (int r = 0; r < kRegions; ++r)
	{
		std::map<std::string, std::vector<std::string>> how; int side = 0, story = 0, deeds = 0, chosen = 0;
		std::map<book::Kind, int> ways;
		for (const QuestDef& d : b.q.defs)
		{
			if (static_cast<int>(d.region) != r) { continue; }
			const book::Kind k = book::Of(b.q, d); ++ways[k];
			deeds += k == book::Kind::Deed ? 1 : 0;
			for (const ChoiceDef& c : b.q.choices) { chosen += c.quest == d.id ? 1 : 0; }
			if (k == book::Kind::Main) { continue; }
			side += d.kind == QuestKind::Side && d.part.empty() ? 1 : 0; story += k == book::Kind::Story && d.part.empty() ? 1 : 0;
			if (k != book::Kind::Deed && k != book::Kind::Story) { continue; }
			std::set<std::string> mine;
			for (const QuestStep& s : d.steps)
			{
				static const std::map<Goal, const char*> special = {{Goal::Race, "a race"}, {Goal::Guide, "a whistle"}, {Goal::Deliver, "something hot"}, {Goal::Escort, "an escort"}, {Goal::Hunt, "a hunt"}, {Goal::Defend, "a stand"}, {Goal::Herd, "a herd"}, {Goal::Order, "an order"}, {Goal::Befriend, "an animal"}, {Goal::Read, "reading"}};
				const auto it = special.find(s.goal);
				if (it != special.end()) { mine.insert(it->second); }
				if (s.goal == Goal::Wait) { mine.insert("waiting for " + s.until); }
				if (s.goal == Goal::Carry && s.fragile) { mine.insert("something that breaks"); }
			}
			for (const std::string& m : mine) { how[m].push_back(d.id); }
		}
		for (const auto& [what, who] : how) { CHECKM(who.size() == 1, "%s: %s twice, in %s and %s", GetRegion(static_cast<Region>(r)).name, what.c_str(), who[0].c_str(), who.size() > 1 ? who[1].c_str() : ""); }
		CHECKM(chosen == 1 && deeds >= 1 && story >= 2 && story + deeds >= 3 && side >= 3, "%s: %d deeds, %d decisions, %d side quests, %d of them stories", GetRegion(static_cast<Region>(r)).name, deeds, chosen, side, story);
		std::printf("  %-18s %d deeds, %d side quests: %d with a story, %d bounties, %d commissions, %d boxes, %d marks, %d trials\n", GetRegion(static_cast<Region>(r)).name, deeds, side, story, ways[book::Kind::Hunt], ways[book::Kind::Commission], ways[book::Kind::Cache], ways[book::Kind::Marks], ways[book::Kind::Trial]);
		all += side; stories += story + deeds;
	}
	CHECKM(all >= 36 && stories >= 36, "%d side quests, %d stories with the deeds", all, stories);
	std::printf("  %d side quests, %d stories with the deeds\n", all, stories);
}

void Pages()
{
	// One spelling. The left half of each pair is how somebody else would write it.
	static const char* const other[] = {"colour", "grey", "metre", "practise", "mould", "plough", "spelt ", "travelle", "centre", "towards", "neighbour", "harbour", "honour", "favour", "labour", "armour", "jewell", "cosy", "tyre", "kerb", "storey", "marvell", "rumour", "humour", "odour", "parlour", "saviour", "theatre", "defence", "licence", "grey", "ageing", "whilst", "amongst"};
	size_t n = 0, words = 0, longest = 0; std::map<std::string, std::set<std::string>> twice;
	for (const Said& s : All())
	{
		if (s.text.empty()) { continue; }
		++n; longest = std::max(longest, s.text.size()); for (const char c : s.text) { words += c == ' ' ? 1 : 0; }
		for (const char c : s.text) { if (static_cast<unsigned char>(c) > 126 || (c < 32 && c != '\n')) { CHECKM(false, "%s: a letter the screen does not have in '%s'", s.where.c_str(), s.text.c_str()); break; } }
		std::string low; for (const char c : s.text) { low += static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c); }
		for (const char* w : other) { CHECKM(low.find(w) == std::string::npos || low.find("parkour") != std::string::npos, "%s: '%s' in '%s'", s.where.c_str(), w, s.text.c_str()); }
		CHECKM(s.text.find("  ") == std::string::npos && s.text.find(" ,") == std::string::npos && (s.text.find(" .") == std::string::npos || s.text.find(" ...") != std::string::npos) && (s.text.find("..") == std::string::npos || s.text.find("...") != std::string::npos) && s.text.back() != ' ', "%s: a slip of the pen in '%s'", s.where.c_str(), s.text.c_str());
		CHECKM(s.text.size() <= 420, "%s: %zu letters in one breath: '%s'", s.where.c_str(), s.text.size(), s.text.c_str());
		// Her name is in the manifest, in the question and in the mouths of friends who remember.
		if (s.text.find("Rika") != std::string::npos) { CHECKM(s.where == "note-manifest" || s.when.find("ending:") != std::string::npos || s.when.find("note:note-manifest") != std::string::npos, "%s says her name too early: '%s' (%s)", s.where.c_str(), s.text.c_str(), s.when.c_str()); CHECKM(s.when.find("ending:take") == std::string::npos, "%s remembers her name after all: '%s'", s.where.c_str(), s.text.c_str()); }
		for (const char* w : {"Ren said she", "Ren, she", "she is Ren", "her, Ren"}) { CHECKM(s.text.find(w) == std::string::npos, "%s: Ren is a man: '%s'", s.where.c_str(), s.text.c_str()); }
		// Two people who say the very same sentence are one writer who was tired. The same person may repeat himself.
		// Camps, wax men and shades are many of one kind, and four phrasings go round the twelve lands for what the boards and boxes say.
		static const char* const kinds[] = {"freed-", "wax-", "shade-", "pen-deer-", "evacuee-"}; bool many = false; for (const char* k : kinds) { many = many || s.where.rfind(k, 0) == 0; }
		if (s.text.size() > 45 && !many) { twice[s.text].insert(s.where); }
	}
	for (const auto& [text, who] : twice) { std::string list; for (const std::string& id : who) { list += " " + id; } CHECKM(who.size() <= 3, "%zu of them say '%s':%s", who.size(), text.c_str(), list.c_str()); }
	std::printf("  %zu texts, about %zu words, the longest has %zu letters\n", n, words + n, longest);
}

/** What all of it pays once. No land is much richer or poorer than the others, and there is enough to raise a few things to the top but not everything. */
void Purse()
{
	const Book& b = Here(); const book::Purse all = book::Count(b.w, b.q);
	CHECK(all.size() == static_cast<size_t>(kRegions));
	book::Pay sum, quests; std::map<Region, book::Pay> land;
	for (const auto& [r, row] : all) { for (int k = 0; k < book::kFroms; ++k) { land[r] += row[k]; sum += row[k]; if (k <= static_cast<int>(book::From::Sources)) { quests += row[k]; } } }
	for (const auto& [r, p] : land)
	{
		std::printf("  %-18s %6d experience %6d silver %4d salvage %3d ingots %3d points %3d weapons\n", GetRegion(r).name, p.xp, p.silver, p.salvage, p.ingots, p.points, p.weapons);
		CHECKM(p.xp * kRegions > sum.xp * 6 / 10 && p.xp * kRegions < sum.xp * 15 / 10, "%s pays %d experience, and the others %d on average", GetRegion(r).name, p.xp, sum.xp / kRegions);
		CHECKM(p.silver * kRegions > sum.silver * 6 / 10 && p.silver * kRegions < sum.silver * 15 / 10, "%s pays %d silver, and the others %d on average", GetRegion(r).name, p.silver, sum.silver / kRegions);
	}
	Cost top; for (int r = 1; r <= kTopRank; ++r) { const Cost c = RankCost(r); top.silver += c.silver; top.salvage += c.salvage; top.ingots += c.ingots; }
	Progress p; p.AddXp(sum.xp);
	std::printf("  together %d experience (level %d), %d silver, %d salvage, %d ingots: %d things to the top by silver, %d by salvage, %d by ingots\n", sum.xp, p.level + 1, sum.silver, sum.salvage, sum.ingots, sum.silver / top.silver, sum.salvage / top.salvage, sum.ingots / top.ingots);
	CHECKM(quests.xp * 100 > sum.xp * 15 && quests.xp * 100 < sum.xp * 50, "quests pay %d of %d experience", quests.xp, sum.xp);
	CHECKM(sum.silver / top.silver >= 8 && sum.silver / top.silver <= 60, "silver for %d things", sum.silver / top.silver);
	CHECKM(p.level < kMaxLevel, "level %d without a single rematch", p.level);
	for (const QuestDef& d : b.q.defs) { CHECKM(d.xp >= 100 && d.xp <= 1500, "'%s' pays %d", d.id.c_str(), d.xp); }
}

void Doc()
{
	const Book& b = Here(); const std::string page = book::Page(b.w, b.q), file = ReadAll(AB_ROOT "/Docs/Quests.md");
	size_t k = 0; while (k < page.size() && k < file.size() && page[k] == file[k]) { ++k; }
	CHECKM(page == file, "Docs/Quests.md is not what the game says, from '%s' on: run tool_quests", page.substr(k > 40 ? k - 40 : 0, 120).c_str());
}
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const auto Want = [what](const char* n) { return !std::strcmp(what, "all") || !std::strcmp(what, n); };
	if (Want("names")) { Names(); }
	if (Want("tricks")) { Tricks(); }
	if (Want("texts")) { Pages(); }
	if (Want("purse")) { Purse(); }
	if (Want("doc")) { Doc(); }
	return Done("book");
}
