#include "QuestKit.h"
#include "ab/FarPlan.h"

// The Last Ferry, from the first toll to the last question, and what is left of it for those who answered before there was a second shore.
namespace ab
{
int OldStep(const QuestDef& d, int step)
{
	const int last = static_cast<int>(d.steps.size()) - 1;
	if (d.id != "last-ferry") { return std::clamp(step, 0, last); }
	// Before steps had names there were seven of them: docks, guardian, bells, court, Sculptor, Ferryman, answer. The first five are where they were.
	// Whoever stood before the Ferryman has the list by his gate to read now, and then the aqueduct to cross. Whoever had beaten him still owes him an answer.
	return step <= 4 ? std::max(step, 0) : step == 5 ? 5 : last;
}

void MainLine(QuestLog& q, const World& w)
{
	using namespace kit;
	const auto Chapter = [](const char* name, QuestStep s) { s.chapter = name; return s; };
	const auto Fact = [](const char* fact, QuestStep s) { s.fact = fact; return s; };
	const auto Met = [](bool (*met)(const Progress&), QuestStep s) { s.met = met; return s; };
	const auto Enter = [](Region r, QuestStep s) { s.enter = r; return s; };
	const Vec3 landing = Crossing(kCrossing - 1).pos;
	const auto Gates = [](QuestStep s) { s.targets = {"gate-clerk-basalt", "gate-clerk-mirror"}; return s; };
	const Thing* berth = w.FindThing("return-ferry");
	const Vec3 home = berth ? berth->pos : Vec3();

	// What both quests ask on the second shore. A fact or a trophy is as good as having been there on an errand, so nothing has to be done twice.
	const auto cross = [&] { return Fact("crossed", Met([](const Progress& p) { return p.FarBells() > 0 || p.Rung(Region::StillwaterReach) || (p.bosses >> kShoreBosses) != 0u; }, Go("cross", "Cross the aqueduct to the second shore", landing, 3000.f))); };
	const auto five = [] { return Bells("far-bells", "Ring the five bells of the second shore. One guardian of each region is enough to wake its bell", {"bell-delta", "bell-ochre", "bell-basalt", "bell-orchard", "bell-mirror"}); };
	const auto lake = [&] { return Gates(Enter(Region::StillwaterReach, Met([](const Progress& p) { return p.Has(Boss::Archivist) || p.Has(Boss::KeeperOfFares); }, Go("stillwater", "Take the road to the lake. One gate has opened in the Basalt March and one on the Mirror Coast", {}, 0.f)))); };
	const auto clerks = [] { return Slay("clerks", "Defeat the Archivist and the Keeper of Fares", Boss::Archivist, Boss::KeeperOfFares); };
	const auto archive = [] { return Parts("archive", "Search the archive in three places", {"list-index", "list-roof", "list-boat"}); };
	const auto manifest = [] { return Read("manifest", "Read the first manifest at the press on the Reading Terrace", {"note-manifest"}); };
	const auto ferry = [&] { return Fact("ledger-home", Go("ferry-home", "Take the ledger home on the return ferry", home, 0.f)); };

	{
		QuestDef d; d.id = "last-ferry"; d.name = "The Last Ferry"; d.kind = QuestKind::Main; d.xp = 900;
		d.steps = {
			Chapter("The Near Shore", Met([](const Progress& p) { return p.BossCount() > 0; }, Go("docks", "Follow the ferry to the docks, or go wherever you like", w.arenas[0].pos, 4500.f))),
			Make("guardian", Goal::SlayAny, "Defeat a guardian and take its weapon"),
			Bells("bells", "Ring five regional bells. A bell wakes once a guardian of its region has fallen", {"bell-crownreach", "bell-cedar", "bell-harbor", "bell-ash", "bell-white"}),
			Met([](const Progress& p) { return p.Has(Boss::GateSculptor); }, Go("court", "Cross to the Hanging Court", w.arenas[static_cast<int>(Boss::GateSculptor)].gate, 1600.f)),
			Slay("sculptor", "Defeat the Gate Sculptor", Boss::GateSculptor),
			Read("torn-list", "The Ferryman is not here. Read the passenger list that hangs by his gate", {"note-torn-list"}),
			Chapter("The Aqueduct", cross()), Chapter("Five Far Bells", five()), Chapter("Stillwater", lake()), clerks(), archive(), manifest(),
			Chapter("The Ledger", ferry()),
			Slay("ferryman", "Face the Last Ferryman in the Hanging Court", Boss::LastFerryman),
			Chapter("The Offer", Make("answer", Goal::Choose, "Answer the Ferryman"))};
		d.steps[1].need = 1;
		d.change = "The ferry has gone.";
		q.defs.push_back(d);
	}
	{
		QuestDef d; d.id = "boat-owes"; d.name = "What the Boat Still Owes"; d.kind = QuestKind::Main; d.region = Region::StillwaterReach; d.xp = 900;
		d.steps = {Chapter("The Aqueduct", cross()), Chapter("Five Far Bells", five()), Chapter("Stillwater", lake()), clerks(), archive(), manifest(), Chapter("The Ledger", ferry())};
		d.change = "The ledger lies in the Hanging Court, open at your page. Somebody has ruled a line under it.";
		q.defs.push_back(d);
	}

	// The three places of the archive. They begin together, and each wants something else of him.
	const auto Search = [&](const char* id, const char* name, std::vector<QuestStep> steps, const char* change)
	{
		QuestDef d; d.id = id; d.name = name; d.kind = QuestKind::Side; d.region = Region::StillwaterReach; d.part = "last-ferry"; d.xp = 150; d.steps = std::move(steps); d.change = change;
		q.defs.push_back(d);
	};
	Search("list-index", "The Index", {Order("drawers", "Pull the three index drawers in the street of lists in the clerks' order: year, shore, hour", {"index-year", "index-shore", "index-hour"}, "The drawers slide shut together. Year, then shore, then hour.")},
		"The index gives a shelf and a page. The shelf is empty. The page was signed out by the Archivist himself.");
	Search("list-roof", "The Drying Loft", {Use("loft", "Climb the archive roofs and take down the page that hangs in the far counting room", {"loft-page"})},
		"The page is a copy. The clerk left one line out and wrote beside it: not mine to know.");
	Search("list-boat", "The Box in the Paper Barge", {Carry("box", "Swim out to the paper barge below the terrace and bring its box to the copyist's table", {"barge-box"}, "copy-table", false, "")},
		"Receipts, seven years of them, all for one fare. Somebody has gone on paying for the same crossing.");

	// What he reads. Three short lines, and the second is the only place where the river ever wrote it down.
	q.folk.Ask("note-manifest", {"One boat, seven years ago. Two people were taken out of the river. One name is written down, and it is yours.", "Fare received, from the second passenger. She had one thing with her, and she paid with it. Where it was, the paper is blank.", "Second passenger: no name. A passenger without a name cannot be landed. Carried on. Carried on. It fills the page."}, "ending:take");
	q.folk.Ask("note-manifest", {"One boat, seven years ago. Two people were taken out of the river. One name is written down, and it is yours.", "Fare received, from the second passenger. She had one thing with her, and she paid with it: Rika.", "Second passenger: no name. A passenger without a name cannot be landed. Carried on. Carried on. It fills the page."});
	q.folk.Only("note-manifest", "past:last-ferry=archive");
	q.folk.Only("note-manifest", "past:boat-owes=archive");
	q.folk.Only("note-ledger", "fact:ledger-home");
	q.folk.Say("note-ledger", "ending:take", {"The ledger, open at your page. Where the second fare was written there is clean paper. You know what stood there. Nobody else does."});
	q.folk.Say("note-ledger", "ending:keep", {"The ledger, open at your page. Under Rika, in a clerk's small hand: paid twice, thank you."});
	q.folk.Say("note-ledger", "", {"The ledger, open at your page. There is room for one more line."});
	q.folk.Say("copyist", "ending:any fact:ledger-home", {"I read one, in the end. Just one. I had to sit down.", "Nineteen years of lists. I dream in columns."});
	q.folk.Say("copyist", "note:note-manifest", {"So that was in it. I copied that page four times and never looked.", "The boat at berth four takes people one way. It has been waiting for a full load."});
	q.folk.Say("copyist", "at:last-ferry=archive", {"Year, then shore, then hour. Pull them in any other order and they lock.", "One page went up to the loft to dry and never came down.", "There is a box in the barge below the terrace. It is still dry, and nobody has asked how."});
	q.folk.Say("copyist", "at:boat-owes=archive", {"Year, then shore, then hour. Pull them in any other order and they lock.", "One page went up to the loft to dry and never came down.", "There is a box in the barge below the terrace. It is still dry, and nobody has asked how."});
	q.folk.Say("copyist", "beaten:archivist beaten:keeper_of_fares", {"It is quiet without them. Nobody has asked me for a copy all day."});
	q.folk.Say("copyist", "", {"I copy the lists. I have never read one. It is easier than you think.", "Nineteen years. The ink is the only thing here that changes."});
	for (const char* gate : {"gate-clerk-basalt", "gate-clerk-mirror"})
	{
		q.folk.Say(gate, "fact:ledger-home", {"Nobody has shut it since. I still sweep. It gives the leaves something to do."});
		q.folk.Say(gate, "fact:far-gates", {"Five bells. It opened by itself. I only stepped aside.", "Straight on to the lake. Keep your voice down near the shelves."});
		q.folk.Say(gate, "!fact:far-gates", {"Closed for counting. It opens when five bells of this shore agree on the number.", "I do not have a key. There is no keyhole. I sweep.", "People walk round it. The gate does not mind. I do."});
	}
}
} // namespace ab
