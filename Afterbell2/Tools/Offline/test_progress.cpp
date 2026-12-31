// Levels, points, saves and what happens to damaged ones.
#include "ab/Progress.h"
#include "ab/Quests.h"
#include "ab/World.h"
#include "check.h"
using namespace ab;

int main()
{
	SkillGraph graph;
	std::string err;
	CHECK(graph.Load(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), err));
	Progress p;
	CHECK(p.Points() == 2);
	int total = 0, ups = 0;
	for (int i = 0; i < kMaxLevel; ++i) { total += Progress::CostOf(i); }
	for (int left = total; left > 0; left -= 997) { ups += p.AddXp(std::min(left, 997)); }
	CHECK(ups == 480 && p.level == 480 && p.xp == 0);
	p.AddXp(1000000);
	CHECK(p.level == 480);
	for (int b = 0; b < kBosses; ++b) { CHECK(p.AwardBoss(static_cast<Boss>(b))); CHECK(!p.AwardBoss(static_cast<Boss>(b))); }
	// The bits of guardians this build does not hold yet still count, so the sum is the finished one.
	p.bosses = (1u << kAllBosses) - 1u;
	for (int i = 0; i < kHiddenShrines; ++i) { p.hidden.insert("hidden-" + std::to_string(i)); }
	CHECKM(p.Points() == 1198, "%d points", p.Points());
	CHECK(p.Cross() && !p.Cross());
	CHECKM(p.Points() == 1200, "%d points", p.Points());
	// The rules and the file agree on where each point comes from.
	const SkillBudget& all = graph.Budget();
	{ Progress n; CHECK(all.starting == n.Points()); n.crossed = true; CHECK(all.firstCrossing == n.Points() - all.starting); n.level = 1; CHECK(all.perLevel == n.Points() - all.starting - all.firstCrossing); n.level = 0; n.bosses = 1; CHECK(all.perBoss == n.Points() - all.starting - all.firstCrossing); }
	CHECK(all.levelUps == kMaxLevel && all.shrines == kHiddenShrines && all.All() == 1200);

	// A finished save with every node comes back intact.
	SkillBook book;
	book.Bind(&graph);
	for (int pass = 0; pass < 600 && book.Count() < 1200; ++pass) { for (int i = 0; i < 1200; ++i) { book.Buy(i, p.BossCount(), p.Points() - book.Count()); } }
	CHECK(book.Count() == 1200 && p.Points() - book.Count() == 0);
	if (kBosses < kAllBosses) { p.bosses = (1u << kBosses) - 1u; }
	const int most = p.Points();
	if (most < book.Count()) { book.RefundAll(); for (int pass = 0; pass < 600 && book.Count() < most; ++pass) { for (int i = 0; i < 1200; ++i) { book.Buy(i, p.BossCount(), most - book.Count()); } } }
	CHECK(book.Count() == most);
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
	CHECK(dropped == 0 && b2.Count() == most && q.Points() == most && q.crossed && EncodeSave(q, b2) == text);
	CHECK(q.mastery[1].Done(Weapon::TollGlaive) && q.mastery[1].modifier == 2 && q.arts[2] == 7 && q.quests["three-cats"].got.count("cat-1") == 1);

	// Damage, truncation, foreign text and newer versions are refused, and nothing already loaded changes.
	const auto Refuse = [&](const std::string& bad, const char* what) { Progress keep = q; SkillBook kb = b2; std::string why; const bool ok = DecodeSave(bad, keep, kb, why); CHECKM(!ok && !why.empty() && keep.Points() == q.Points() && kb.Count() == most, "%s", what); };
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

	// A finished save of the one-chart game: every old id is kept, an id the list no longer knows gives its point back, and nothing is crossed yet.
	{
		static const char* names[6] = {"blade", "ward", "stride", "echo", "spirit", "vigor"};
		std::string ids, bells;
		for (const char* s : names) { for (int t = 1; t <= 10; ++t) { for (int i = 0; i < 10; ++i) { char id[32]; std::snprintf(id, sizeof(id), "%s\"%s-%02d-%d\"", ids.empty() ? "" : ",", s, t, i); ids += id; } } }
		for (int i = 0; i < 58; ++i) { bells += (i ? ",\"hidden-" : "\"hidden-") + std::to_string(i) + "\""; }
		const auto Old = [&](const std::string& skills, int level, int version) { const std::string body = "{\"level\":" + std::to_string(level) + ",\"xp\":1000,\"bosses\":4095,\"hidden\":[" + bells + "],\"skills\":[" + skills + "]}"; char h[64]; std::snprintf(h, sizeof(h), "AFTERBELL-SAVE %d %08x\n", version, Checksum(body)); return h + body; };
		for (int version = 1; version <= 3; ++version)
		{
			Progress o; SkillBook ob; ob.Bind(&graph); int lost = -1;
			CHECKM(DecodeSave(Old(ids, 240, version), o, ob, err, &lost), "%s", err.c_str());
			CHECKM(lost == 0 && ob.Count() == 600 && o.Points() == 600 && !o.crossed && o.level == 240, "version %d: %d lost, %d kept, %d points", version, lost, ob.Count(), o.Points());
			const Progress was = o; o.AddXp(1); CHECK(o.level == was.level);
			CHECK(o.Cross() && o.Points() - ob.Count() == 2 && ob.Buy(graph.Find("rider-01-0"), o.BossCount(), 2) && ob.Buy(graph.Find("rider-01-1"), o.BossCount(), 1) && ob.Has(Ability::SoftHand));
		}
		Progress o; SkillBook ob; ob.Bind(&graph); int lost = -1;
		CHECK(DecodeSave(Old("\"blade-01-0\",\"blade-01-1\",\"blade-11-0\",\"sorcery-01-0\"", 30, 3), o, ob, err, &lost));
		CHECKM(lost == 2 && ob.Count() == 2 && ob.Has(Ability::DrawCut) && o.Points() - ob.Count() == 2 + 60 + 60 + 58 - 2, "%d lost, %d kept", lost, ob.Count());
	}

	// The calculation that Progress::CostOf rests on, taken from the world as it is built. A second shore pays about as much as the first.
	{
		World w; w.Build();
		Progress qp; QuestLog quests; quests.Bind(&w, &qp, nullptr);
		int bells = 0;
		for (const Thing& t : w.things) { bells += t.kind == ThingKind::RegionBell ? 1 : 0; }
		const int shores = kRegions / bells;
		int streets = 0, garrisons = 0, quest = 0, spirits = 0, count[static_cast<int>(ThingKind::Count)] = {};
		for (const Encounter& e : w.encounters) { spirits += e.rescue ? 1 : 0; for (const Foe f : e.foes) { streets += GetFoe(f).xp; } }
		for (const Outpost& o : w.outposts) { const int tier = static_cast<int>(o.size); garrisons += 260 + 140 * tier + 120 + 60 * tier; for (const Guard& g : o.guards) { garrisons += GetFoe(g.foe).xp; } }
		for (const Thing& t : w.things) { ++count[static_cast<int>(t.kind)]; }
		// Four or five quests in every land are only there for a weapon. Nobody needs them all, so half of those belong to a good share.
		int errands = 0; for (const QuestDef& d : quests.defs) { quest += d.xp; errands += quests.SourceOf(d.id) ? d.xp : 0; }
		const auto Of = [&](ThingKind k) { return count[static_cast<int>(k)] * shores; };
		streets *= shores; garrisons *= shores; quest *= shores; errands *= shores; spirits *= shores;
		const auto Level = [](int xp, int trials) { Progress n; n.AddXp(xp); for (int i = 0; i < trials; ++i) { n.AddXp(Progress::CostOf(n.level) * 3 / 2 + 200); } return n.level; };
		const int marks = 100 * Of(ThingKind::Shrine) + 100 * Of(ThingKind::Lookout) + 200 * Of(ThingKind::RegionBell);
		// The story and a good share of the rest.
		const int guardians = kAllBosses * 5 / 6, shrines = Of(ThingKind::HiddenShrine) / 2;
		const int good = quest - errands / 2 + guardians * 500 + 12 * 400 + marks + shrines * 40 + 30 * Of(ThingKind::Discovery) + 75 * spirits + 2 * streets + garrisons * 6 / 10;
		const int levels = Level(good, 8), held = 4 + 2 * levels + 5 * guardians + shrines;
		CHECKM(held >= 300 && held <= 400, "%d purchases at the ending (%d experience, level %d)", held, good, levels);
		// Hardly more than the story: 18 guardians, half the quests, a fifth of the hidden shrines, each patrol once.
		const int bare = quest / 2 + 18 * 500 + marks + Of(ThingKind::HiddenShrine) / 5 * 40 + streets, least = 4 + 2 * Level(bare, 0) + 90 + Of(ThingKind::HiddenShrine) / 5;
		CHECKM(least >= 180 && least < held, "%d purchases after the story alone", least);
		// Everything there is, once. The rest comes from rematches and trials, which must be a finite amount of play.
		const int once = quest + kAllBosses * 500 + kAllBosses * 400 + marks + Of(ThingKind::HiddenShrine) * 40 + 60 * Of(ThingKind::Discovery) + 150 * spirits + 2 * streets + garrisons;
		const int full = Level(once, Of(ThingKind::TrialStone)), rounds = (kMaxLevel - full) * 2 / 5 / kAllBosses;
		CHECKM(full < kMaxLevel && rounds <= 6, "level %d with everything done once, then %d rounds of all guardians", full, rounds);
		std::printf("  one shore pays: quests %d, marks %d, patrols %d, garrisons %d\n", quest / shores, marks / shores, streets / shores, garrisons / shores);
		std::printf("  story alone %d purchases, story and a good share %d (level %d, %d experience), everything once %d, then %d rounds of rematches to 1200\n", least, held, levels, good, 4 + 2 * full + 120 + kHiddenShrines, rounds);
	}
	return Done("progress");
}
