// Levels, points, saves and what happens to damaged ones.
#include "ab/Progress.h"
#include "check.h"
using namespace ab;

int main()
{
	SkillGraph graph;
	std::string err;
	CHECK(graph.Load(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills.json"), err));
	Progress p;
	CHECK(p.Points() == 2);
	int total = 0, ups = 0;
	for (int i = 0; i < kMaxLevel; ++i) { total += Progress::CostOf(i); }
	for (int left = total; left > 0; left -= 997) { ups += p.AddXp(std::min(left, 997)); }
	CHECK(ups == 240 && p.level == 240 && p.xp == 0);
	p.AddXp(1000000);
	CHECK(p.level == 240);
	for (int b = 0; b < kShoreBosses; ++b) { CHECK(p.AwardBoss(static_cast<Boss>(b))); CHECK(!p.AwardBoss(static_cast<Boss>(b))); }
	for (int i = 0; i < kHiddenShrines; ++i) { p.hidden.insert("hidden-" + std::to_string(i)); }
	const int most = p.Points();
	CHECKM(most == 542 + kHiddenShrines, "%d points", most);   // the first shore alone, and the shrines of both

	// A finished save with every node comes back intact.
	SkillBook book;
	book.Bind(&graph);
	for (int pass = 0; pass < 600 && book.Count() < 600; ++pass) { for (int i = 0; i < 600; ++i) { book.Buy(i, 12, p.Points() - book.Count()); } }
	CHECK(book.Count() == 600);
	CHECK(p.Equip(0, Weapon::HushBow) && p.Equip(1, Weapon::OarOfNight) && p.Equip(1, Weapon::HushBow));
	CHECK(p.slots[0] == Weapon::OarOfNight && p.slots[1] == Weapon::HushBow);
	Mastery& m = p.mastery[static_cast<int>(Weapon::TollGlaive)];
	m.foes = 5; m.counter = true; m.best = GetWeapon(Weapon::TollGlaive).trialGoal; m.modifier = 2;
	p.arts[2] = 7; p.quests["last-ferry"].step = 3; p.quests["three-cats"].got = {"cat-1"}; p.pins.push_back({{100.f, -250.f, 3.f}, 1}); p.safe = {12.f, 34.f, 56.f}; p.ending = Ending::KeepMemories; p.seconds = 1234.5;
	const std::string text = EncodeSave(p, book);
	Progress q;
	SkillBook b2;
	b2.Bind(&graph);
	int dropped = -1;
	CHECKM(DecodeSave(text, q, b2, err, &dropped), "%s", err.c_str());
	CHECK(dropped == 0 && b2.Count() == 600 && q.Points() == most && EncodeSave(q, b2) == text);
	CHECK(q.mastery[1].Done(Weapon::TollGlaive) && q.mastery[1].modifier == 2 && q.arts[2] == 7 && q.quests["three-cats"].got.count("cat-1") == 1);

	// Damage, truncation, foreign text and newer versions are refused, and nothing already loaded changes.
	const auto Refuse = [&](const std::string& bad, const char* what) { Progress keep = q; SkillBook kb = b2; std::string why; const bool ok = DecodeSave(bad, keep, kb, why); CHECKM(!ok && !why.empty() && keep.Points() == q.Points() && kb.Count() == 600, "%s", what); };
	std::string flip = text; flip[text.size() / 2] = static_cast<char>(flip[text.size() / 2] ^ 1);
	Refuse(flip, "one flipped bit"); Refuse(text.substr(0, text.size() / 2), "cut short"); Refuse("", "empty"); Refuse("hello\nworld", "foreign"); Refuse("AFTERBELL-SAVE 99 00000000\n{}", "newer version");
	{ const std::string body = "[[[["; char h[64]; std::snprintf(h, sizeof(h), "AFTERBELL-SAVE 1 %08x\n", Checksum(body)); Refuse(h + body, "valid sum, broken payload"); }
	Progress r1; SkillBook b3; b3.Bind(&graph);
	CHECK(DecodeBest(flip, text, r1, b3, err) == 1 && r1.Points() == most);
	CHECK(DecodeBest(text, flip, r1, b3, err) == 0);
	CHECK(DecodeBest(flip, "", r1, b3, err) == -1);

	// An edited file cannot grant what the rules would not: too many skills, unowned weapons, unearned modifiers, impossible bells.
	{
		const std::string body = R"({"level":3,"bosses":1,"bells":31,"slots":["oar_of_night","refrain"],"skills":["blade-01-entry"],"mastery":{"toll_glaive":{"modifier":2,"foes":900}},"hidden":["../../x","ok-1"],"arts":[3,99,-7]})";
		char h[64];
		std::snprintf(h, sizeof(h), "AFTERBELL-SAVE 1 %08x\n", Checksum(body));
		Progress e; SkillBook eb; eb.Bind(&graph);
		CHECKM(DecodeSave(h + body, e, eb, err), "%s", err.c_str());
		CHECK(e.slots[0] == Weapon::Refrain && e.OuterBells() == 1 && e.mastery[1].modifier == 0 && e.mastery[1].foes == 5 && e.hidden.size() == 1 && e.arts[0] == -1 && e.arts[1] == -1);
	}
	return Done("progress");
}
