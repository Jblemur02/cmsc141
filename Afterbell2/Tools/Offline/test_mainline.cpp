// The Last Ferry from a clean slot to both answers, and every older save that has to find its way into it.
//   test_mainline take | keep | city | gates | swim | saves | epilogue
#include "mainline.h"
#include "ab/Cast.h"
#include "ab/Json.h"
#include "ab/Sound.h"
#include <cstring>
#include <functional>
#include <map>
using namespace ab;
using namespace mainline;

namespace
{
/** From the first toll to the answer. Every step is reloaded in the middle. */
void Line(Rig& r, Ending answer)
{
	Game& g = r.g;
	Begin(r);
	CHECK(At(r, "docks") && Reload(r) && At(r, "docks"));
	r.Teleport(OnLand(2.f, 140.f)); r.Run(0.5f);
	CHECK(At(r, "guardian"));
	Win(r, Boss::Bellkeeper);
	CHECK(At(r, "bells") && Reload(r));
	CHECK(r.Touch("bell-crownreach", Verb::Ring));
	Ring(r, Boss::AntlerKing, "bell-cedar"); Ring(r, Boss::PorcelainRegent, "bell-harbor");
	CHECK(At(r, "bells") && Reload(r) && At(r, "bells") && g.quests.Line(kMain).find("(3/5)") != std::string::npos);
	Ring(r, Boss::KilnSaint, "bell-ash"); Ring(r, Boss::SnowMarshal, "bell-white");
	CHECK(At(r, "court"));
	CHECK(!g.BossReady(Boss::LastFerryman));
	r.Teleport(r.world.arenas[static_cast<int>(Boss::GateSculptor)].gate); r.Run(0.5f);
	CHECK(At(r, "sculptor"));
	Win(r, Boss::GateSculptor);
	FarHalf(r);
	Win(r, Boss::LastFerryman);
	CHECK(At(r, "answer") && g.choosing);
	// Not yet: the question waits for him, after a walk and after a reload.
	g.Later(); r.Run(0.5f);
	CHECK(!g.choosing && r.Press(Verb::Choose) && g.choosing);
	g.Later(); r.Teleport(r.world.arenas[static_cast<int>(Boss::GateSculptor)].gate); r.Run(1.f);
	CHECK(!g.choosing && Reload(r) && !g.choosing);
	r.Teleport(r.world.arenas[static_cast<int>(Boss::LastFerryman)].pos + Vec3(300.f, 0.f, 20.f)); r.Run(0.5f);
	CHECK(g.choosing);
	if (answer == Ending::None) { return; }
	g.Choose(answer); r.Run(1.f);
	CHECK(g.quests.Done(kMain) && g.prog.ending == answer);
}

// --- What the city makes of it ---------------------------------------------------------------------------------------

/** Crownreach seen and heard by somebody who walks through it: how he is spoken to, what plums cost, what stands there, and what comes from the next street. */
struct City
{
	std::map<std::string, std::string> name, line;
	std::map<std::string, int> price;
	std::map<std::string, int> noise;
	std::set<std::string> crowd;
	int shown = 0;                       // placements that are in the world
	int own = 0;                         // and those of them that are only there after this answer
	bool sister = false;
	int named = 0;                       // how often he hears her name
	int hails = 0;
};
const char* const kFriends[] = {"sen", "asha", "old-ferry-hand", "captain", "pell"};

City Look(Rig& r)
{
	Game& g = r.g;
	City c;
	const size_t from = r.said.size();
	for (const char* id : kFriends)
	{
		const Thing* t = r.world.FindThing(id);
		// He comes up the street and stops two steps away. Whoever has something to say says it now.
		const size_t before = r.said.size();
		r.Teleport(t->pos + YawDir(t->yaw) * 300.f); r.Run(1.6f);
		for (size_t i = before; i < r.said.size(); ++i) { c.hails += r.said[i].kind == NoteKind::Talk ? 1 : 0; }
		const size_t at = r.said.size();
		CHECKM(r.Touch(id, Verb::Talk), "%s does not talk", id);
		for (size_t i = at; i < r.said.size(); ++i) { if (r.said[i].kind == NoteKind::Talk && !c.line.count(id)) { c.name[id] = r.said[i].a; c.line[id] = r.said[i].b; } }
	}
	// The first word is about the tin sparrows on the roofs, and only after it does the stall open.
	CHECK(r.Touch("fruit-seller", Verb::Talk)); r.Tick();
	for (const Thing& t : r.world.things)
	{
		if (t.region != Region::Crownreach || t.kind != ThingKind::Resident || t.look >= 20 || t.id.rfind("crowd-", 0) != 0 || c.crowd.size() > 12) { continue; }
		for (int i = 0; i < 3; ++i) { c.crowd.insert(g.quests.Speech(t)); }
	}
	// The first word is about the sparrows on the roofs, and after that he sells.
	for (int k = 0; k < 3 && g.atStall.empty(); ++k) { CHECK(r.Touch("fruit-seller", Verb::Talk)); r.Tick(); }
	CHECK(g.atStall == "fruit-seller");
	for (const Bargain& i : g.Offers(g.StallHere())) { if (i.price > 0) { c.price[i.ware] = i.price; } }
	g.LeaveStall();
	for (const Placement& p : r.world.items) { c.shown += p.region == Region::Crownreach && r.world.layers.test(static_cast<size_t>(p.layer)) ? 1 : 0; }
	for (const Placement& p : r.world.items) { c.own += (p.layer == Layer::CityForgets || p.layer == Layer::CityRemembers) && r.world.layers.test(static_cast<size_t>(p.layer)) ? 1 : 0; }
	c.sister = g.ThingShown(static_cast<size_t>(r.world.ThingIndex("sister-ashore")));
	// Two minutes in the high street with open ears.
	r.Teleport(OnLand(0.f, -20.f));
	for (int i = 0; i < 60 * 120; ++i) { r.Tick(); for (const Event& e : g.events) { if (e.type == Ev::PropHit && *e.tag) { const Heard h = Hear(e, g.duel); CHECK(h.sound >= 0); ++c.noise[std::string(e.tag)]; } } }
	for (size_t i = from; i < r.said.size(); ++i) { c.named += (r.said[i].a + r.said[i].b).find(kName) != std::string::npos ? 1 : 0; }
	return c;
}

/** Every line anybody has and every page there is, by the game's own rules at this moment. */
int NamedAnywhere(Rig& r, bool tell)
{
	Game& g = r.g;
	int n = 0;
	const auto See = [&](const std::string& who, const std::string& text) { if (text.find(kName) == std::string::npos) { return; } ++n; if (tell) { std::printf("  %s: %s\n", who.c_str(), text.c_str()); } };
	for (const Thing& t : r.world.things)
	{
		if (!t.id.empty() && (t.kind == ThingKind::Discovery || t.kind == ThingKind::Relic || t.kind == ThingKind::Resident))
		{
			See(t.id, g.quests.Name(t));
			bool last = false; for (int i = 0; i < 8; ++i) { See(t.id, t.kind == ThingKind::Resident ? g.quests.Speech(t) : g.quests.Page(t, last)); }
		}
	}
	for (const QuestDef& d : g.quests.defs) { See(d.id, d.name + d.change + d.thanks); for (const QuestStep& s : d.steps) { See(d.id, s.text); } }
	return n;
}

void Answers()
{
	static Rig r;
	Game& g = r.g;
	// The same city three times: before the answer, after the one, and after the other.
	Line(r, Ending::None);
	const std::string before = g.SaveText();
	std::string error;
	const auto Back = [&] { CHECKM(g.LoadGame(before, "", error), "%s", error.c_str()); r.Run(0.5f); r.said.clear(); };
	Back(); g.Later();
	const City none = Look(r);
	const auto After = [&](Ending e)
	{
		Back(); r.Teleport(r.world.arenas[static_cast<int>(Boss::LastFerryman)].pos + Vec3(300.f, 0.f, 20.f)); r.Run(0.5f);
		CHECK(g.choosing); g.Choose(e); r.Run(1.f); r.said.clear();
		CHECK(Reload(r) && g.prog.ending == e);
	};
	After(Ending::KeepMemories);
	const City kept = Look(r);
	const int said = NamedAnywhere(r, false);
	// The story is told once. The next time he talks to them they have something else to say, and still know who he is.
	for (const char* id : kFriends) { const size_t at = r.said.size(); CHECK(r.Touch(id, Verb::Talk)); std::string again; for (size_t i = at; i < r.said.size(); ++i) { if (r.said[i].kind == NoteKind::Talk) { again = r.said[i].b; } } CHECKM(!again.empty() && again != kept.line.at(id), "%s tells it twice", id); }
	CHECK(Reload(r));
	After(Ending::TakeSister);
	const City took = Look(r);
	const int still = NamedAnywhere(r, true);

	std::set<std::string> stories;
	for (const char* id : kFriends)
	{
		CHECKM(kept.name.at(id) == none.name.at(id) && took.name.at(id) != none.name.at(id), "%s is '%s', then '%s', and '%s' to a stranger", id, none.name.at(id).c_str(), kept.name.at(id).c_str(), took.name.at(id).c_str());
		CHECKM(kept.line.at(id).find(kName) != std::string::npos && kept.line.at(id) != none.line.at(id) && took.line.at(id) != none.line.at(id) && took.line.at(id) != kept.line.at(id), "%s says the same: %s", id, took.line.at(id).c_str());
		stories.insert(kept.line.at(id));
	}
	CHECKM(stories.size() == 5 && kept.hails == 5 && took.hails == 0, "%zu stories, %d of five call him over, and %d strangers do", stories.size(), kept.hails, took.hails);
	CHECKM(none.named == 0 && kept.named >= 5 && took.named == 0 && said > 10 && still == 0, "her name: %d, %d and %d times on a walk, %d and %d anywhere", none.named, kept.named, took.named, said, still);
	for (const char* ware : {"herbs", "stones"}) { CHECKM(kept.price.at(ware) < none.price.at(ware) && none.price.at(ware) < took.price.at(ware), "%s: %d, %d and %d silver", ware, kept.price.at(ware), none.price.at(ware), took.price.at(ware)); }
	int same = 0; for (const std::string& l : took.crowd) { same += none.crowd.count(l) || kept.crowd.count(l) ? 1 : 0; }
	CHECKM(same == 0 && took.crowd.size() >= 5 && kept.crowd.size() >= 5, "%d lines of the crowd are the same", same);
	CHECKM(took.sister && !kept.sister && !none.sister, "%s", "one more person on the quay, in one of the three cities");
	CHECKM(none.own == 0 && kept.own >= 15 && took.own >= 6 && kept.shown > none.shown, "%d things belong to the city that remembers, %d to the one that does not", kept.own, took.own);
	// By ear: nobody sings and nothing is bolted before the answer.
	const auto N = [](const City& c, const char* t) { const auto i = c.noise.find(t); return i == c.noise.end() ? 0 : i->second; };
	CHECKM(N(none, "song") + N(none, "bolt") == 0 && N(kept, "song") >= 3 && N(kept, "bolt") == 0 && N(took, "bolt") >= 4 && N(took, "song") == 0, "song %d %d %d, bolt %d %d %d", N(none, "song"), N(kept, "song"), N(took, "song"), N(none, "bolt"), N(kept, "bolt"), N(took, "bolt"));
	std::printf("  plums %d/%d/%d silver, things only one city has %d/%d/%d, songs %d, bolts %d, her name %d times in reach and none after the other answer\n", kept.price.at("herbs"), none.price.at("herbs"), took.price.at("herbs"), kept.own, none.own, took.own, N(kept, "song"), N(took, "bolt"), said);

	// She is there to be talked to, drawn as herself, and never by name.
	CHECK(r.Touch("sister-ashore", Verb::Talk) && Tells(r, "Your sister") && !Tells(r, kName));
	Cast cast; cast.Tick(1.f / 60.f, g);
	const Body* her = cast.Find(Cast::kThingKey + r.world.ThingIndex("sister-ashore")); CHECK(her && her->look == Look::Sister);
	// What held her name is blank, and can be read again to see it.
	const size_t at = r.said.size();
	CHECK(r.Touch("note-manifest", Verb::Read) && r.Press(Verb::Read)); r.Tick();
	bool blank = false; for (size_t i = at; i < r.said.size(); ++i) { blank = blank || r.said[i].b.find("blank") != std::string::npos; }
	CHECKM(blank, "%s", "the manifest still has it");
	CHECK(r.Touch("note-ledger", Verb::Read) && Tells(r, "clean paper"));
	// Free roam: rematches, travel and the open gates.
	CHECK(r.world.layers.test(static_cast<size_t>(Layer::StillwaterOpen)) && r.Touch("shrine-stillwater", Verb::Rest)); g.atShrine.clear(); r.Run(0.3f);
	CHECK(r.Touch("shrine-crownreach", Verb::Rest) && g.Travel("shrine-stillwater")); g.atShrine.clear(); r.Tick(); r.Run(0.5f);
	for (int i = 0; i < 600 && !g.SafeGround(); ++i) { r.Tick(); }
	CHECK(g.Rematch(Boss::Bellkeeper));
}

// --- The gates to the lake -------------------------------------------------------------------------------------------

void Gates()
{
	static Rig r;
	Game& g = r.g;
	Begin(r);
	g.prog.quests[kMain].at = "far-bells"; g.prog.quests[kMain].step = g.quests.StepOf(*g.quests.Def(kMain), "far-bells"); g.quests.Learn("crossed");
	for (const Boss b : {Boss::Bellkeeper, Boss::GateSculptor, Boss::LockWarden, Boss::CopperHerdsman, Boss::PillarBearer, Boss::WaxNotary}) { g.prog.AwardBoss(b); }
	for (const char* bell : {"bell-delta", "bell-ochre", "bell-basalt", "bell-orchard"}) { CHECK(r.Touch(bell, Verb::Ring)); }
	{ std::string e; CHECK(g.LoadGame(g.SaveText(), "", e)); }     // what those victories earned is settled at the first load
	std::vector<Placement> gates;
	for (const Placement& p : r.world.items) { if (p.piece == Piece::CrossingGate && p.region == Region::StillwaterReach) { gates.push_back(p); } }
	CHECKM(gates.size() == 5, "%zu gates", gates.size());
	// Straight through the middle on foot, from either side. Says how far he got, along the road.
	const auto Push = [&](const Placement& p, float way)
	{
		const Vec3 dir = YawDir(p.yaw) * way;
		const Vec3 from = p.pos - dir * 900.f;
		r.Teleport(OnLand(from.x / kM, from.y / kM), DirYaw(dir)); r.Run(0.3f);
		for (int i = 0; i < 60 * 6; ++i) { Pad in; in.move = dir; in.sprint = true; r.Tick(in); r.d.ClearFoes(-1); if (Dot(g.stride.pos - p.pos, dir) > 900.f) { break; } }
		return Dot(g.stride.pos - p.pos, dir);
	};
	for (const Placement& p : gates) { for (const float way : {1.f, -1.f}) { const float got = Push(p, way); CHECKM(got < 0.f, "the gate at (%.0f, %.0f) lets him through shut, %.0f cm", p.pos.x / 100, p.pos.y / 100, got); } }
	CHECK(r.Touch("gate-clerk-basalt", Verb::Talk) && Tells(r, "five bells of this shore"));
	r.said.clear();
	Ring(r, Boss::ReefKnight, "bell-mirror");
	CHECK(At(r, "stillwater") && Tells(r, "The gates to the lake are opening"));
	CHECK(g.quests.Markers(kMain).size() == 2);
	for (int again = 0; again < 2; ++again)
	{
		for (const Placement& p : gates) { for (const float way : {1.f, -1.f}) { const float got = Push(p, way); CHECKM(got > 800.f, "the gate at (%.0f, %.0f) holds him open, %.0f cm%s", p.pos.x / 100, p.pos.y / 100, got, again ? " after loading" : ""); } }
		CHECK(Reload(r));
	}
	r.said.clear();
	CHECK(r.Touch("gate-clerk-mirror", Verb::Talk) && Tells(r, "Five bells"));
	// The same five bells, rung before there were gates to tell of them, and a step whose number is that of an older story.
	g.prog.facts.erase("far-gates"); g.prog.quests[kMain].step = 1; r.said.clear();
	std::string error; CHECK(g.prog.quests[kMain].at == "clerks" && g.LoadGame(g.SaveText(), "", error) && At(r, "clerks")); r.Run(0.3f);
	CHECK(r.Touch("gate-clerk-basalt", Verb::Talk) && g.quests.Fact("far-gates")); CHECKM(!Tells(r, "Closed for counting"), "%s", "the clerk stands beside an open gate and says that it is shut");
}

/** Out to the paper barge and home with the box, with nothing but the stick and one button. */
void Swim()
{
	static Rig r;
	Game& g = r.g;
	Begin(r);
	for (const Boss b : {Boss::Bellkeeper, Boss::GateSculptor, Boss::Archivist, Boss::KeeperOfFares}) { g.prog.AwardBoss(b); }
	g.quests.Learn("crossed");
	QuestSave& s = g.prog.quests[kMain]; s.at = "clerks"; s.step = g.quests.StepOf(*g.quests.Def(kMain), "clerks");
	std::string error; CHECK(g.LoadGame(g.SaveText(), "", error) && At(r, "archive"));
	const Vec3 bank = OnLand(-42.f, 5168.f);
	r.Teleport(bank); r.Run(0.5f);
	const auto Go = [&](const Vec3& to, float seconds, const std::function<bool()>& there)
	{
		float wet = 0.f;
		for (float t = 0.f; t < seconds && !there(); t += 1.f / 60.f) { Pad p; p.move = Norm(Flat(to - g.stride.pos)); r.Tick(p); wet += g.stride.gait == Gait::Swim ? 1.f / 60.f : 0.f; }
		return there() ? wet : -1.f;
	};
	const Thing* box = r.world.FindThing("barge-box");
	const float out = Go(box->pos, 60.f, [&] { return g.prompt.verb == Verb::Lift; });
	CHECKM(out > 3.f, "he does not swim to the barge: %.1f s in the water, at (%.1f, %.1f)", out, g.stride.pos.x / 100, g.stride.pos.y / 100);
	CHECK(r.Press(Verb::Lift) && g.quests.hands == "barge-box");
	// Whoever has climbed aboard gets off again with both hands full.
	const Vec3 swims = g.stride.pos;
	r.Teleport(box->pos + Vec3(0.f, 0.f, 30.f)); r.Run(0.5f);
	CHECKM(Go(bank, 12.f, [&] { return g.stride.gait == Gait::Swim; }) >= 0.f && g.quests.hands == "barge-box", "he is caught in the barge at (%.1f, %.1f)", g.stride.pos.x / 100, g.stride.pos.y / 100);
	r.Teleport(swims);
	// It is in his hands, ahead of him in the water, and he does not lose it by swimming.
	bool ahead = false;
	const float back = Go(bank, 90.f, [&] { if (g.stride.gait == Gait::Swim) { Cast c; c.Tick(1.f / 60.f, g); for (const Model& m : c.models) { ahead = ahead || (m.key <= Cast::kGhostKey - 479000 && m.key >= Cast::kGhostKey - 480000 && Dist2D(m.pos, g.stride.pos) > 50.f); } } return Dist2D(g.stride.pos, bank) < 200.f; });
	if (back < 0.f) { std::printf("  he is at (%.1f, %.1f, %.1f) %s, moving %.0f\n", g.stride.pos.x / 100, g.stride.pos.y / 100, g.stride.pos.z / 100, GaitName(g.stride.gait), Len(g.stride.vel)); }
	CHECKM(back > 3.f && g.quests.hands == "barge-box" && ahead, "he comes back without the box: %.1f s in the water, '%s' in his hands", back, g.quests.hands.c_str());
	CHECK(r.Walk(r.world.FindThing("copy-table")->pos, 60.f, 160.f) && r.Press(Verb::Place) && g.quests.Done("list-boat"));
	std::printf("  %.1f s of swimming out, %.1f s back with the box\n", out, back);
}

// --- Older saves -----------------------------------------------------------------------------------------------------

/** Everything that was in the old text is in the new one, and nothing is smaller. */
void Kept(const Json& was, const Json& now, const std::string& what, const std::string& where)
{
	if (was.IsObject()) { for (const auto& [k, v] : was.Fields()) { if (where == "quests/last-ferry" && k == "step") { continue; } Kept(v, now[k.c_str()], what, where.empty() ? k : where + "/" + k); } return; }
	if (was.IsArray())
	{
		const bool point = where == "safe" || where.find("pos") != std::string::npos, row = where == "arts" || where == "used" || where == "slots" || where == "worn" || where.rfind("gear", 0) == 0;
		if (point) { return; }
		// What he had earned before there were eight more sets is handed to him now, and he puts it on where he wore nothing.
		if (row) { for (size_t i = 0; i < was.Items().size(); ++i) { if (where == "worn" && was.Items()[i].S().empty()) { continue; } CHECKM(i < now.Items().size() && was.Items()[i].S() == now.Items()[i].S() && was.Items()[i].I() == now.Items()[i].I(), "%s: %s %zu", what.c_str(), where.c_str(), i); } return; }
		if (where == "pins") { CHECK(now.Items().size() == was.Items().size()); return; }
		std::multiset<std::string> have; for (const Json& i : now.Items()) { have.insert(i.S()); }
		for (const Json& i : was.Items()) { CHECKM(have.count(i.S()) > 0, "%s: %s has lost %s", what.c_str(), where.c_str(), i.S().c_str()); }
		return;
	}
	if (where == "tracked" || where == "seconds" || where == "safeYaw") { return; }
	CHECKM(was.S() == now.S() && (was.B() ? now.B() : true) && now.N() >= was.N(), "%s: %s was %g '%s' and is %g '%s'", what.c_str(), where.c_str(), was.N(), was.S().c_str(), now.N(), now.S().c_str());
}

void Saves()
{
	const std::string all = ReadAll(AB_ROOT "/Tools/Offline/oldsaves.txt");
	static Rig r;
	Game& g = r.g;
	int files = 0, finished = 0;
	const std::map<std::string, const char*> begins = {{"docks", "docks"}, {"guardian", "guardian"}, {"bells", "bells"}, {"court", "court"}, {"sculptor", "sculptor"}, {"ferryman", "torn-list"}, {"answer", "answer"}, {"keep", ""}, {"take", ""}};
	for (size_t at = all.find("\n## "); at != std::string::npos;)
	{
		const size_t head = at + 4, line = all.find('\n', head), next = all.find("\n## ", line);
		const std::string what = all.substr(head, line - head), text = all.substr(line + 1, (next == std::string::npos ? all.size() : next) - line - 1), step = what.substr(what.find(' ') + 1);
		at = next; ++files;
		std::string error, why;
		CHECKM(g.LoadGame(text, "", error), "%s: %s", what.c_str(), error.c_str());
		r.d.invincible = true; r.Run(0.5f);
		const std::string one = g.SaveText();
		CHECKM(Reload(r) && one.size() > text.size() / 2, "%s does not load twice", what.c_str());
		const size_t a = text.find('\n'), b = one.find('\n');
		const Json was = Json::Parse(std::string_view(text).substr(a + 1), why), now = Json::Parse(std::string_view(one).substr(b + 1), why);
		CHECK(was.IsObject() && now.IsObject());
		Kept(was, now, what, "");
		// Where it goes on.
		const bool ended = step == "keep" || step == "take", owes = ended || step == "answer";
		CHECKM(ended ? g.quests.Done(kMain) : At(r, begins.at(step)), "%s", what.c_str());
		CHECKM(g.quests.Active("boat-owes") == owes && !g.prog.tracked.empty(), "%s: the epilogue is %s", what.c_str(), owes ? "missing" : "there too early");
		CHECKM(!g.quests.Markers(ended ? "boat-owes" : kMain).empty(), "%s leads nowhere", what.c_str());
		if (owes) { r.said.clear(); CHECK(r.Touch("shrine-court", Verb::Rest)); g.atShrine.clear(); r.Run(0.3f); CHECKM(Tells(r, "there is another shore"), "%s: nothing is said at the shrine", what.c_str()); }
		// And to its end, with whatever else was going on.
		std::string stuck;
		for (const char* q : {kMain, "boat-owes"})
		{
			for (int i = 0; i < 40 && g.quests.Active(q); ++i)
			{
				const QuestStep* s = g.quests.Current(q);
				if (s && s->id == "answer")
				{
					r.Teleport(r.world.arenas[static_cast<int>(Boss::LastFerryman)].pos + Vec3(300.f, 0.f, 20.f)); r.Run(0.5f);
					CHECKM(g.choosing, "%s: the Ferryman does not ask again", what.c_str()); g.Choose(files % 2 ? Ending::KeepMemories : Ending::TakeSister); r.Run(0.5f); continue;
				}
				if (!Next(r, q)) { stuck = std::string(q) + " at " + (s ? s->id : "?"); break; }
			}
			CHECKM(stuck.empty() && !g.quests.Active(q), "%s sticks: %s", what.c_str(), stuck.c_str());
		}
		CHECKM(g.prog.ending != Ending::None && (!ended || static_cast<int>(g.prog.ending) == was["ending"].I()), "%s ends otherwise", what.c_str());
		CHECK(Reload(r)); ++finished;
		if (step == "take") { r.said.clear(); CHECK(NamedAnywhere(r, true) == 0); }
	}
	std::printf("  %d saves of four versions loaded, %d played to the end\n", files, finished);
	CHECK(files == 36 && finished == files);
}

/** For those who had their answer before there was another shore: the same road, its own words, and nothing taken back. */
void Epilogue()
{
	static Rig r;
	Game& g = r.g;
	for (const Ending e : {Ending::KeepMemories, Ending::TakeSister})
	{
		Begin(r);
		for (int i = 0; i < kShoreBosses; ++i) { g.prog.AwardBoss(static_cast<Boss>(i)); }
		g.prog.bells = 31u; g.prog.ending = e; g.prog.quests[kMain].done = true;
		std::string error;
		CHECK(!g.quests.Active("boat-owes") && g.LoadGame(g.SaveText(), "", error) && g.quests.Active("boat-owes") && g.prog.tracked == "boat-owes" && Reload(r));
		CHECK(r.world.layers.test(static_cast<size_t>(Layer::CrossingOpen)) && r.world.layers.test(static_cast<size_t>(Layer::FerryGone)));
		r.said.clear();
		const int xp = g.prog.level;
		for (int i = 0; i < 30 && g.quests.Active("boat-owes"); ++i) { const QuestStep* s = g.quests.Current("boat-owes"); const std::string id = s ? s->id : ""; CHECKM(Next(r, "boat-owes"), "the epilogue sticks at %s", id.c_str()); CHECK(Reload(r)); }
		CHECK(g.quests.Done("boat-owes") && g.prog.ending == e && g.prog.level > xp && g.BossReady(Boss::LastFerryman) == g.BossReady(Boss::Bellkeeper));
		CHECKM(Tells(r, kName) == (e == Ending::KeepMemories), "her name is%s heard", e == Ending::KeepMemories ? " not" : "");
		CHECK(r.Touch("note-ledger", Verb::Read) && Tells(r, e == Ending::KeepMemories ? "paid twice" : "clean paper"));
		CHECK(NamedAnywhere(r, e == Ending::TakeSister) > 0 == (e == Ending::KeepMemories));
	}
}
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const auto Want = [what](const char* n) { return !std::strcmp(what, "all") || !std::strcmp(what, n); };
	if (Want("take")) { static Rig r; Line(r, Ending::TakeSister); }
	if (Want("keep")) { static Rig r; Line(r, Ending::KeepMemories); }
	if (Want("city")) { Answers(); }
	if (Want("gates")) { Gates(); }
	if (Want("swim")) { Swim(); }
	if (Want("saves")) { Saves(); }
	if (Want("epilogue")) { Epilogue(); }
	return Done("mainline");
}
