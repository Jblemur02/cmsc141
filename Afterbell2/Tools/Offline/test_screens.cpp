// Every page by keyboard, gamepad and mouse, the settings, the control map, and what the effects draw.
#include "ab/Fx.h"
#include "ab/Screens.h"
#include "ab/Sound.h"
#include "manyquests.h"
#include "rig.h"
#include "type.h"
#include <set>
using namespace ab;

struct Desk
{
	Rig r;
	TypeRuler ruler{AB_ROOT};
	Prefs prefs;
	Screens s;
	float aspect = 16.f / 9.f;
	bool pad = false;
	std::vector<Request> wants;
	std::set<std::string> sounds;
	void Frame(std::vector<std::string> pressed = {}, UiInput in = {})
	{
		in.pressed = std::move(pressed); in.gamepad = pad;
		s.Frame(0.0166f, r.g, prefs, in, aspect, &ruler);
		for (const Request& q : s.wants) { wants.push_back(q); }
		for (const char* c : s.sounds) { sounds.insert(c); }
		s.wants.clear(); s.sounds.clear();
	}
	void Idle(int n = 4) { for (int i = 0; i < n; ++i) { Frame(); } }
	void Key(const char* k) { Frame({k}); Idle(12); }
	void Click(float x, float y) { UiInput in; in.px = x; in.py = y; Frame({}, in); in.down = {"LeftMouseButton"}; Frame({"LeftMouseButton"}, in); in.down.clear(); Frame({}, in); Frame({}, in); }
	bool Wanted(Want w) { bool f = false; for (const Request& q : wants) { f = f || q.want == w; } wants.clear(); return f; }
	bool Shows(const char* t) const { for (const Canvas::Cmd& c : s.canvas.cmds) { if (c.kind == Canvas::Kind::Text && c.text.find(t) != std::string::npos) { return true; } } return false; }
	/** Text must stay on the page, whatever the shape of the window. */
	int Outside(bool top) const
	{
		int n = 0;
		for (const Canvas::Cmd& c : s.canvas.cmds)
		{
			if (c.kind != Canvas::Kind::Text || c.ink.a < 0.02f) { continue; }
			const float tw = ruler.Width(c.text, c.size, c.face), x0 = c.align == Align::Left ? c.x : (c.align == Align::Right ? c.x - tw : c.x - tw * 0.5f);
			if (x0 < -2.f || x0 + tw > 1080.f * aspect + 2.f || c.y < -2.f || c.y + c.size > 1082.f) { if (top && n < 3) { std::printf("  outside: '%s' at %.0f..%.0f, %.0f\n", c.text.c_str(), static_cast<double>(x0), static_cast<double>(x0 + tw), static_cast<double>(c.y)); } ++n; }
		}
		return n;
	}
};

/** Pieces of text that lie on each other. Two lines may touch, but a letter is not to stand in another. */
static int Clash(const Desk& d, bool tell)
{
	struct Box { float x0, x1, y0, y1; const std::string* t; };
	std::vector<Box> all;
	for (const Canvas::Cmd& c : d.s.canvas.cmds)
	{
		if (c.kind != Canvas::Kind::Text || c.ink.a < 0.02f || c.text.empty()) { continue; }
		const float tw = d.ruler.Width(c.text, c.size, c.face), x0 = c.align == Align::Left ? c.x : (c.align == Align::Right ? c.x - tw : c.x - tw * 0.5f);
		all.push_back({x0, x0 + tw, c.y + c.size * 0.2f, c.y + c.size, &c.text});
	}
	int n = 0;
	for (size_t i = 0; i < all.size(); ++i)
	{
		for (size_t k = i + 1; k < all.size(); ++k)
		{
			const float w = std::min(all[i].x1, all[k].x1) - std::max(all[i].x0, all[k].x0), h = std::min(all[i].y1, all[k].y1) - std::max(all[i].y0, all[k].y0);
			if (w > 3.f && h > 2.f) { if (tell && n < 3) { std::printf("  '%s' lies on '%s'\n", all[i].t->c_str(), all[k].t->c_str()); } ++n; }
		}
	}
	return n;
}

/** The journal with forty-five quests, a decision and a stall: readable at every size and shape, and usable with the keys, the pad and the mouse. */
static void StoryPages(Desk& d)
{
	Screens& s = d.s; Game& g = d.r.g;
	g.NewGame(); d.r.Run(7.f); g.SkipIntro(); g.notes.clear();
	const std::vector<const char*> names = ManyQuests(g);
	int known = 0; for (const QuestDef& q : g.quests.defs) { known += g.quests.State(q.id) ? 1 : 0; }
	CHECKM(known >= 45, "%d quests in the journal", known);
	for (const float a : {16.f / 9.f, 16.f / 10.f, 21.f / 9.f, 4.f / 3.f})
	{
		for (const float size : {0.8f, 1.f, 1.3f})
		{
			d.aspect = a; d.prefs.Set(Opt::TextScale, size);
			const auto Look = [&](const char* what) { const int out = d.Outside(true), on = Clash(d, true); CHECKM(out == 0 && on == 0, "%s at aspect %.2f, text %.1f: %d outside, %d on each other", what, static_cast<double>(a), static_cast<double>(size), out, on); };
			s.Home(Page::None); s.Open(Page::Journal); d.Idle(); Look("journal");
			CHECK(d.Shows("The Last Ferry") && d.Shows("Chapter 4 of 6"));
			// Down through all of it with the keys. Every quest that is open comes by, and so does the fold of every land with something done.
			std::set<std::string> seen; std::string last; int still = 0;
			for (int i = 0; i < 90 && still < 3; ++i)
			{
				for (const std::string& l : s.Labels()) { seen.insert(l); }
				if (i % 9 == 4) { Look("journal on the way down"); }
				d.Key("Down");
				std::string now; for (const Canvas::Cmd& t : s.canvas.cmds) { if (t.kind == Canvas::Kind::Text) { now += t.text; } }
				still = now == last ? still + 1 : 0; last = now;
			}
			for (const char* n : names) { CHECKM(seen.count(n) > 0, "'%s' is not to be found in the journal", n); }
			CHECK(seen.count("The Index") > 0 && seen.count("Something to Bury") > 0);
			// Back up to a fold, which opens and shuts again.
			for (int i = 0; i < 60 && !d.Shows("Hide what is done"); ++i) { d.Key("Enter"); if (!d.Shows("Hide what is done")) { d.Key("Up"); } }
			CHECKM(d.Shows("Hide what is done"), "%s", "no fold opens"); Look("journal unfolded"); d.Key("Enter"); CHECK(!d.Shows("Hide what is done"));
			// The decision and the stall.
			g.prog.chosen.erase("page-water");
			for (int side = 0; side < 2; ++side) { g.asking = {"page-water", side}; s.Home(Page::Choice); d.Idle(); Look("decision"); CHECK(d.Shows("This cannot be taken back.") && d.Shows("Not yet")); }
			g.asking = {}; g.prog.chosen["page-water"] = "market";
			g.quests.goods = {{"asha", "", "herbs", "A bundle of herbs, tied with somebody's shoelace", 30}, {"asha", "", "stones", "River stones, sorted by how well they fly", 5}, {"asha", "", "salvage", "Old iron", 12}};
			g.stall = "asha"; s.Home(Page::Choice); d.Idle(); Look("stall"); CHECK(d.Shows("30 silver")); g.stall.clear();
			g.choosing = true; for (const bool read : {false, true}) { if (read) { g.prog.notes.insert("note-manifest"); } s.Home(Page::Choice); d.Idle(); Look("the offer"); CHECK(d.Shows("Rika") == read); } g.prog.notes.erase("note-manifest"); g.choosing = false;
		}
	}
	d.aspect = 16.f / 9.f; d.prefs.Reset(); s.Home(Page::None); d.Idle();
	// The decision opens by itself when he takes hold of one side. Each way of pressing can say no first and yes afterwards.
	g.prog.quests["page-0"] = {}; g.prog.chosen.erase("page-water");
	QuestStep ask; ask.goal = Goal::Decide; ask.text = "Turn one of the two wheels"; ask.choice = "page-water";
	for (QuestDef& q : g.quests.defs) { if (q.id == "page-0") { q.steps = {ask}; } }
	for (int way = 0; way < 3; ++way)
	{
		d.pad = way == 1;
		const auto Yes = [&] { if (way == 0) { d.Key("Enter"); } else if (way == 1) { d.Key("Gamepad_FaceButton_Bottom"); } else { d.Click(960.f, 830.f); d.Idle(); } };
		const auto No = [&] { if (way == 0) { d.Key("Escape"); } else if (way == 1) { d.Key("Gamepad_FaceButton_Right"); } else { d.Click(960.f, 910.f); d.Idle(); } };
		g.prog.chosen.erase("page-water"); g.prog.quests["page-0"] = {}; d.wants.clear();
		g.asking = {"page-water", 1}; d.Idle(); CHECK(s.Now() == Page::Choice);
		No(); CHECKM(!s.Menu() && g.asking.choice.empty() && g.quests.Chosen("page-water").empty() && d.Wanted(Want::Unpause), "way %d: no", way);
		// Pressed without looking, the first button is the careful one.
		if (way < 2) { g.asking = {"page-water", 1}; d.Idle(); Yes(); CHECKM(g.quests.Chosen("page-water").empty() && !s.Menu(), "way %d: a blind press decides", way); }
		g.asking = {"page-water", 1}; d.Idle(8); if (way < 2) { d.Key(way ? "Gamepad_DPad_Up" : "Up"); } Yes();
		CHECKM(g.quests.Chosen("page-water") == "terraces" && !s.Menu() && g.quests.Done("page-0") && d.Wanted(Want::Unpause), "way %d: yes, but it is '%s'", way, g.quests.Chosen("page-water").c_str());
	}
	d.pad = false;
	// Afterwards the journal knows what he chose.
	g.prog.quests["page-0"] = {}; g.prog.chosen["page-water"] = "terraces"; s.Home(Page::None); s.Open(Page::Journal); d.Idle();
	for (int i = 0; i < 90 && !d.Shows("What you chose"); ++i) { d.Key("Down"); }
	CHECK(d.Shows("What you chose") && d.Shows("Turn the wheel of the upper terraces")); g.prog.quests["page-0"].done = true; s.Home(Page::None); d.Idle();
	// Buying: the silver goes, the stones come, and an empty purse buys nothing.
	g.prog.wardrobe.silver = 6; g.lures = 0; g.stall = "asha"; d.Idle(); CHECK(s.Now() == Page::Choice);
	s.Press("River stones, sorted by how well they fly"); d.Idle(); CHECKM(g.prog.wardrobe.silver == 1 && g.lures > 0, "%d silver, %d stones", g.prog.wardrobe.silver, g.lures);
	s.Press("Old iron"); d.Idle(); CHECK(g.prog.wardrobe.silver == 1);
	g.prog.wardrobe.silver = 100; g.duel.hero.heals = 0; const int iron = g.prog.wardrobe.salvage; s.Press("Old iron"); d.Idle(); s.Press("A bundle of herbs, tied with somebody's shoelace"); d.Idle();
	CHECKM(g.prog.wardrobe.silver == 58 && g.duel.hero.heals == 1 && g.prog.wardrobe.salvage == iron + 1, "%d silver, %d herbs, %d iron", g.prog.wardrobe.silver, g.duel.hero.heals, g.prog.wardrobe.salvage - iron);
	d.Key("Escape"); CHECK(!s.Menu() && g.stall.empty());
	// "Not yet" to the Ferryman lets go of him.
	g.prog.AwardBoss(Boss::LastFerryman); g.choosing = true; s.Open(Page::Choice); d.Idle(); d.Key("Escape"); CHECK(!s.Menu() && !g.choosing && g.prog.ending == Ending::None);
	d.wants.clear(); g.notes.clear();
}

static void Menus(Desk& d)
{
	Screens& s = d.s; Game& g = d.r.g;
	CHECK(d.ruler.ok);
	s.Home(Page::Title); d.Idle();
	CHECK(d.Shows("AFTERBELL") && d.Shows("New Game") && d.Shows("Quit"));
	s.streamed = true; d.Idle(); CHECK(!d.Shows("Quit")); s.streamed = false; d.Idle();
	// With nothing saved, New Game starts at once in slot one.
	s.Press("New Game"); d.Idle();
	if (s.Now() == Page::Slots) { s.Press("Start in slot 1"); d.Idle(); }
	CHECK(d.Wanted(Want::New));
	s.slots[0] = {true, false, "Crownreach, level 2", "No trophies yet"};
	s.Home(Page::Title); d.Idle(); s.Press("New Game"); d.Idle(); s.Press("Start over in slot 1"); d.Idle();
	CHECKM(d.wants.empty() && d.Shows("Replace it"), "a used slot must ask first");
	d.Key("Escape"); CHECK(d.wants.empty());
	s.Home(Page::Title); d.Idle(); s.Press("Continue"); d.Idle(); CHECK(d.Wanted(Want::Load));

	s.Home(Page::None); g.NewGame(); d.r.Run(7.f); g.notes.clear();
	// Every tab, forwards and back, with keys and then with a gamepad.
	for (int pad = 0; pad < 2; ++pad)
	{
		d.pad = pad == 1;
		s.Open(Page::System); d.Idle();
		std::set<int> seen;
		for (int i = 0; i < 7; ++i) { seen.insert(static_cast<int>(s.Now())); d.Key(d.pad ? "Gamepad_RightShoulder" : "E"); }
		CHECKM(seen.size() == 7 && s.Now() == Page::System, "%d tabs", static_cast<int>(seen.size()));
		d.Key(d.pad ? "Gamepad_LeftShoulder" : "Q"); CHECK(s.Now() != Page::System);
		d.Key(d.pad ? "Gamepad_FaceButton_Right" : "Escape"); CHECKM(!s.Menu(), "page %d still open", static_cast<int>(s.Now()));
		CHECK(d.Wanted(Want::Unpause));
	}
	d.pad = false;
	// Walk down the system page with arrows only, into the options and out again.
	s.Open(Page::System); d.Idle();
	for (int i = 0; i < 2; ++i) { d.Key("Down"); }
	d.Key("Enter"); CHECKM(s.Now() == Page::Options, "page %d", static_cast<int>(s.Now()));
	d.Key("Escape"); CHECK(s.Now() == Page::System);
	d.Key("Escape"); d.wants.clear();
	// The mouse reaches the same places.
	s.Open(Page::System); d.Idle(); d.Click(200.f, 350.f); CHECKM(s.Now() == Page::Options, "page %d", static_cast<int>(s.Now()));
	s.Home(Page::None);
	// Browser play has a button for pause.
	s.streamed = true; d.Idle(); d.Click(1920.f - 70.f, 50.f); CHECK(s.Now() == Page::System); s.streamed = false; s.Home(Page::None);
	// A browser keeps Escape, so P pauses there, but only there.
	d.Key("P"); CHECK(s.Now() == Page::None); s.streamed = true; d.Key("P"); CHECK(s.Now() == Page::System); s.streamed = false; s.Home(Page::None);
	// Leaving and quitting ask first.
	s.Open(Page::System); d.Idle(); s.Press("Quit to desktop"); d.Idle(); CHECK(!d.Wanted(Want::Quit)); d.Key("Escape");
	s.Home(Page::None);

	// All pages keep their text on the page at common shapes and with large text.
	g.atShrine = "shrine-crownreach"; g.choosing = false;
	for (int i = 0; i < 9; ++i) { g.prog.AwardBoss(static_cast<Boss>(i)); }
	for (const float a : {16.f / 9.f, 16.f / 10.f, 21.f / 9.f, 4.f / 3.f})
	{
		for (const float size : {1.f, 1.3f})
		{
			d.aspect = a; d.prefs.Set(Opt::TextScale, size);
			for (int p = 1; p < static_cast<int>(Page::Count); ++p)
			{
				if (a < 1.5f && p != static_cast<int>(Page::Title) && p != static_cast<int>(Page::System)) { continue; }
				g.choosing = p == static_cast<int>(Page::Choice);
				s.Home(static_cast<Page>(p)); d.Idle();
				if (p == static_cast<int>(Page::Map) || p == static_cast<int>(Page::Skills)) { CHECK(!s.canvas.cmds.empty()); continue; }
				const int out = d.Outside(true);
				CHECKM(s.canvas.cmds.size() > 1 && out == 0, "page %d, aspect %.2f, text %.1f: %d pieces of text outside", p, static_cast<double>(a), static_cast<double>(size), out);
			}
		}
	}
	g.choosing = false; g.atShrine.clear(); d.aspect = 16.f / 9.f; d.prefs.Reset(); s.Home(Page::None);
}

static void SkillMap(Desk& d)
{
	Screens& s = d.s; Game& g = d.r.g;
	d.wants.clear();
	const int had = g.Unspent();
	s.Open(Page::Skills); s.viewX = s.viewY = 0.f; s.viewZoom = 1.35f; d.Idle();
	CHECKM(s.nodesDrawn == 600, "%d nodes at full view", s.nodesDrawn);
	s.viewZoom = 6.f; s.viewX = 200.f; s.viewY = -120.f; d.Idle();
	CHECKM(s.nodesDrawn > 0 && s.nodesDrawn < 160, "%d nodes close up", s.nodesDrawn);
	// Wheel, drag, and a click on a node.
	UiInput in; in.px = 700.f; in.py = 580.f; in.wheel = -1.f; const float z = s.viewZoom; d.Frame({}, in); CHECK(s.viewZoom < z);
	s.viewZoom = 4.f; s.viewX = s.viewY = 0.f; d.Idle();
	{ UiInput m; m.px = 600.f; m.py = 620.f; m.down = {"LeftMouseButton"}; d.Frame({"LeftMouseButton"}, m); for (int i = 0; i < 8; ++i) { m.px += 20.f; d.Frame({}, m); } m.down.clear(); d.Frame({}, m); }
	CHECKM(s.viewX < -30.f && s.node < 0, "dragged to %.0f, node %d", static_cast<double>(s.viewX), s.node);
	const int first = g.graph.FreeEntries()[0];
	s.viewX = g.graph.At(first).x; s.viewY = g.graph.At(first).y; d.Idle(); d.Click((1920.f - 470.f) * 0.5f, 580.f);
	CHECKM(s.node == first, "clicked %d, wanted %d", s.node, first);
	CHECK(d.Shows("Costs 1 point"));
	s.Press("Learn"); d.Idle(); CHECK(g.book.Owns(first) && g.Unspent() == had - 1);
	// The cheapest route is previewed and confirmed before it is bought.
	const int far = g.graph.NodeOf(Ability::RisingEdge);
	s.node = far; d.Idle(); CHECK(d.Shows("Cheapest route"));
	const int before = g.book.Count(); s.Press("Learn the whole route"); d.Idle(); CHECKM(g.book.Count() == before && d.Shows("Learn them"), "no confirmation");
	s.Press("Learn them"); d.Idle(); CHECK(g.book.Owns(far));
	// Refunds show the whole consequence first.
	s.node = first; d.Idle(); CHECK(d.Shows("A refund returns"));
	const int own = g.book.Count(); s.Press("Refund " + std::to_string(own) + " skills"); d.Idle(); CHECK(g.book.Count() == own); s.Press("Refund"); d.Idle(); CHECKM(g.book.Count() == 0 && g.Unspent() == had, "%d left", g.book.Count());
	// Search and filters.
	s.search.clear(); s.Press("Search"); d.Idle(); CHECK(s.Typing());
	for (const char* k : {"L", "A", "N", "T", "E", "R", "N"}) { d.Frame({k}); }
	CHECK(s.search == "lantern"); d.Key("Enter"); CHECK(!s.Typing() && s.Now() == Page::Skills); s.search.clear();
	d.pad = true; s.node = first; s.schoolMask = 63;
	d.Idle(); int moved = 0; for (const char* k : {"Gamepad_DPad_Up", "Gamepad_DPad_Up", "Gamepad_DPad_Right", "Gamepad_DPad_Down"}) { const int was = s.node; d.Key(k); moved += s.node != was ? 1 : 0; }
	CHECKM(moved >= 3, "gamepad moved between nodes %d times", moved); d.pad = false;
	// Not in a fight and not in the air.
	g.stride.grounded = false; s.node = first; d.Idle(); s.Press("Learn"); d.Idle(); g.stride.grounded = true;
	s.Home(Page::None); d.Idle();
}

static void WorldMap(Desk& d)
{
	Screens& s = d.s; Game& g = d.r.g;
	s.Open(Page::Map); d.Idle();
	bool map = false; for (const Canvas::Cmd& c : s.canvas.cmds) { map = map || c.kind == Canvas::Kind::Map; }
	CHECK(map);
	const size_t pins = g.prog.pins.size(); d.Click(420.f, 800.f); CHECKM(g.prog.pins.size() == pins + 1, "%d pins", static_cast<int>(g.prog.pins.size()));
	d.Idle(); s.Press("Remove this pin"); d.Idle(); CHECK(g.prog.pins.size() == pins);
	// Everything is everything: the names of all twelve lands stand on the page, left of the panel.
	s.Press("Show everything"); d.Idle();
	for (int i = 0; i < kRegions; ++i)
	{
		bool on = false;
		for (const Canvas::Cmd& c : s.canvas.cmds) { on = on || (c.kind == Canvas::Kind::Text && c.text == GetRegion(static_cast<Region>(i)).name && c.x > 60.f && c.x < 1920.f - 430.f - 60.f && c.y > 92.f && c.y < 1040.f); }
		CHECKM(on, "%s is not on the whole map", GetRegion(static_cast<Region>(i)).name);
	}
	s.Home(Page::None);
	const std::vector<uint8_t> px = Screens::MapPicture(128); CHECK(px.size() == 128u * 256u * 4u);
	int blue = 0; for (size_t i = 0; i < px.size(); i += 4) { blue += px[i + 2] > px[i] + 10 ? 1 : 0; } CHECKM(blue > 400 && blue < 22000, "%d water cells", blue);
	// Travel from the shrine page.
	for (const Thing& t : d.r.world.things) { if (t.kind == ThingKind::Shrine) { g.prog.shrines.insert(t.id); } }
	g.atShrine = "shrine-crownreach"; s.Open(Page::Travel); d.Idle(); s.Press("Cedar Shrine"); d.Idle();
	CHECKM(g.travelling && Dist2D(g.travelTo, World::Centre(Region::CedarVale)) < 60000.f, "travelling %d", g.travelling ? 1 : 0);
	d.r.Run(0.5f); g.atShrine.clear(); g.notes.clear(); s.Home(Page::None); d.wants.clear();
}

static void Settings(Desk& d)
{
	Prefs p;
	for (int i = 0; i < kOpts; ++i) { const OptDef& o = GetOpt(static_cast<Opt>(i)); CHECKM(o.def >= o.lo && o.def <= o.hi && o.label[0], "%s", o.id); p.Set(static_cast<Opt>(i), 1e9f); CHECK(p.Get(static_cast<Opt>(i)) <= o.hi); p.Set(static_cast<Opt>(i), -1e9f); CHECK(p.Get(static_cast<Opt>(i)) >= o.lo); }
	p.Reset(); p.Set(Opt::Fov, 70.f); p.Set(Opt::SlowParry, 1.f);
	p.Rebind(Bind::Jump, "F", false);                       // F was the heavy attack
	CHECK(p.key[static_cast<int>(Bind::Jump)] == "F" && p.key[static_cast<int>(Bind::Heavy)] == "SpaceBar");
	Prefs q; q.Decode(p.Encode());
	for (int i = 0; i < kOpts; ++i) { CHECK(std::fabs(q.value[i] - p.value[i]) < 1e-3f); }
	for (int i = 0; i < kBinds; ++i) { CHECK(q.key[i] == p.key[i] && q.pad[i] == p.pad[i]); }
	Prefs z; z.Decode("nonsense;;fov=abc;=;jump="); CHECK(z.Get(Opt::Fov) == GetOpt(Opt::Fov).def && z.key[static_cast<int>(Bind::Jump)] == "SpaceBar");
	ViewOptions v; p.Apply(v); CHECK(std::fabs(v.fov - 70.f) < 0.01f && std::fabs(Tune().parryExtra - 0.1f) < 1e-4f); q.Reset(); q.Apply(v); CHECK(Tune().parryExtra == 0.f);
	// Options leave a designer's own value alone.
	const float window = Tune().parryWindow; Tune().parryWindow = 0.2f; q.Apply(v); CHECK(Tune().parryWindow == 0.2f); Tune().parryWindow = window;
	// Any sequence of rebinding leaves every action with its own key.
	uint32_t seed = 9; for (int n = 0; n < 400; ++n) { seed = seed * 1664525u + 1013904223u; p.Rebind(static_cast<Bind>((seed >> 8) % kBinds), GetBind(static_cast<Bind>((seed >> 18) % kBinds)).key, false); }
	std::set<std::string> keys; for (const std::string& k : p.key) { CHECK(!k.empty()); keys.insert(k); } CHECK(keys.size() == static_cast<size_t>(kBinds));
	// Rebinding from the page itself.
	Screens& s = d.s; d.prefs.ResetKeys(); s.Open(Page::Keys); d.Idle(); s.Press("Jump, climb, fly"); d.Idle(); CHECK(s.Capturing()); d.Frame({"G"}); d.Idle();
	CHECKM(d.prefs.key[static_cast<int>(Bind::Jump)] == "G" && !s.Capturing(), "jump is %s", d.prefs.key[static_cast<int>(Bind::Jump)].c_str()); CHECK(d.Wanted(Want::ApplyPrefs));
	s.Press("Reset controls"); d.Idle(); CHECK(d.prefs.key[static_cast<int>(Bind::Jump)] == "SpaceBar"); s.Home(Page::None); d.wants.clear();
}

static void Hands_(Desk& d)
{
	Game& g = d.r.g; Prefs p; Controls c;
	const auto one = [&](std::initializer_list<Bind> hit, bool pad, std::initializer_list<Bind> down = {}) { Hands h; h.gamepad = pad; for (const Bind b : hit) { h.hit[static_cast<int>(b)] = h.down[static_cast<int>(b)] = true; } for (const Bind b : down) { h.down[static_cast<int>(b)] = true; } const Pad r = c.Read(0.016f, h, g, p); Hands off; off.gamepad = pad; for (const Bind b : down) { off.down[static_cast<int>(b)] = true; } c.Read(0.016f, off, g, p); return r; };
	CHECK(one({Bind::Jump}, false).jump); CHECK(one({Bind::Dodge}, false).dodge); CHECK(one({Bind::Light}, false).light); CHECK(one({Bind::Heavy}, false).heavy); CHECK(one({Bind::Guard}, false).guard);
	CHECK(one({Bind::Lock}, false).lock); CHECK(one({Bind::Echo}, false).echo); CHECK(one({Bind::Awaken}, false).awaken); CHECK(one({Bind::Swap}, false).swap); CHECK(one({Bind::Interact}, false).interact); CHECK(one({Bind::Heal}, false).heal); CHECK(one({Bind::Sheathe}, false).sheathe);
	CHECK(one({Bind::CycleNext}, false).cycle > 0 && one({Bind::CyclePrev}, false).cycle < 0);
	for (int i = 0; i < 4; ++i) { CHECK(one({static_cast<Bind>(static_cast<int>(Bind::Art1) + i)}, false).art == i); }
	// A tap shorter than one frame still counts, and only once.
	{ Hands h; h.hit[static_cast<int>(Bind::Jump)] = true; CHECK(c.Read(0.016f, h, g, p).jump); Hands n; CHECK(!c.Read(0.016f, n, g, p).jump); }
	// Held keys do not fire after a menu.
	{ Hands h; h.down[static_cast<int>(Bind::Light)] = true; c.Release(); CHECK(!c.Read(0.016f, h, g, p).light); Hands n; c.Read(0.016f, n, g, p); }
	// Diagonal keys are not faster. Movement is relative to the camera.
	{ Hands h; h.down[static_cast<int>(Bind::Forward)] = h.down[static_cast<int>(Bind::Right)] = true; const Pad r = c.Read(0.016f, h, g, p); CHECKM(std::fabs(Len(r.move) - 1.f) < 0.01f, "length %.2f", static_cast<double>(Len(r.move))); }
}

/** What the pages promise must be what the world holds: whoever adds a land, a boss or a skill does not have to look for the numbers. */
static void Counts(Desk& d)
{
	Screens& s = d.s; Game& g = d.r.g;
	int bells = 0, shrines = 0;
	for (const Thing& t : d.r.world.things) { bells += t.kind == ThingKind::RegionBell ? 1 : 0; shrines += t.kind == ThingKind::HiddenShrine ? 1 : 0; }
	const auto Of = [&](const char* label, int have, int all)
	{
		const std::string want = std::to_string(have) + " of " + std::to_string(all);
		bool named = false, right = false;
		float row = -1.f;
		for (const Canvas::Cmd& c : s.canvas.cmds) { if (c.kind == Canvas::Kind::Text && c.text == label) { named = true; row = c.y; } }
		for (const Canvas::Cmd& c : s.canvas.cmds) { right = right || (c.kind == Canvas::Kind::Text && std::fabs(c.y - row) < 16.f && c.text.rfind(want, 0) == 0 && (c.text.size() == want.size() || c.text[want.size()] == ' ')); }
		CHECKM(named && right, "the row '%s' does not say '%s'", label, want.c_str());
	};
	int mastered = 0; for (int i = 0; i < kWeapons; ++i) { mastered += g.prog.mastery[i].Done(static_cast<Weapon>(i)) ? 1 : 0; }
	int rung = 0; for (int i = 0; i < kRegions; ++i) { rung += g.prog.Rung(static_cast<Region>(i)) ? 1 : 0; }
	int bosses = 0; for (const Arena& a : d.r.world.arenas) { bosses += a.radius > 0.f ? 1 : 0; }
	const int skills = static_cast<int>(g.graph.Nodes().size());
	s.Home(Page::System); d.Idle();
	Of("Skills learned", g.book.Count(), skills); Of("Trophies", g.prog.BossCount(), bosses); Of("Bells rung", rung, bells);
	Of("Hidden shrines", static_cast<int>(g.prog.hidden.size()), shrines); Of("Weapons mastered", mastered, kWeapons);
	g.atShrine = "shrine-crownreach"; s.Home(Page::Shrine); d.Idle();
	Of("Face a boss again", g.prog.BossCount(), bosses);
	g.atShrine.clear(); s.Home(Page::Trophies); d.Idle();
	Of("Finish foes with its heavy attack", std::min(g.prog.mastery[0].foes, kMasteryFoes), kMasteryFoes);
	const Wardrobe was = g.prog.wardrobe;
	g.prog.wardrobe.Grant(ArmorSet::NightHeron, GearSlot::Head);
	s.Home(Page::Gear); d.Idle(); d.Idle();
	Of(GetSet(ArmorSet::NightHeron).name, g.prog.wardrobe.Count(ArmorSet::NightHeron), static_cast<int>(GearSlot::Count));
	g.prog.wardrobe = was; s.Home(Page::Skills); d.Idle();
	CHECKM(d.Shows((std::to_string(g.book.Count()) + " of " + std::to_string(skills) + " learned").c_str()), "the skill page does not count %d skills", skills);
	s.Home(Page::None); d.Idle();
}

static void Show(Desk& d)
{
	// The bot fights through the first stage while the cast and effects are drawn from two sides.
	Rig& r = d.r; Game& g = r.g;
	g.NewGame(); r.Run(7.f);
	Cast cast; Effects fx;
	size_t most[3] = {}; size_t crowd = 0; int warned = 0, cued = 0; double hero = 0.0;
	r.Teleport(r.world.arenas[0].gate);
	for (int i = 0; i < 60 * 45; ++i)
	{
		if (g.duel.boss.Active()) { r.Fight(); } else { Pad p; p.move = Norm(Flat(r.world.arenas[0].pos - g.stride.pos)); r.Tick(p); }
		cast.Tick(1.f / 60.f, g); fx.Tick(1.f / 60.f, g, cast); fx.Build(g.lens.eye, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, g);
		bool bad = false;
		for (int k = 0; k < 3; ++k) { most[k] = std::max(most[k], fx.quads[k].size() / 4); for (const FxVertex& v : fx.quads[k]) { bad = bad || !(std::fabs(v.p.x) < 1e7f) || !(std::fabs(v.p.z) < 1e7f) || !(v.c.a >= 0.f); } }
		if (bad) { CHECKM(false, "bad effect vertex on frame %d", i); break; }
		crowd = std::max(crowd, cast.bodies.size());
		hero += cast.Find(Cast::kHeroKey) ? 1.0 : 0.0;
		for (const Fighter& f : g.duel.foes) { if (f.Alive() && f.act == Act::Attack && f.mv && f.mv->Unblockable() && f.t > 0.1f && f.t < f.mv->strikes[0].t0) { ++warned; size_t red = 0; for (int k = 0; k < 2; ++k) { for (const FxVertex& v : fx.quads[k]) { red += v.c.r > 0.75f && v.c.g < v.c.r * 0.3f && v.c.b < v.c.r * 0.3f && v.c.a > 0.05f && Dist(v.p, f.pos) < 420.f ? 1u : 0u; } } cued += red > 12 ? 1 : 0; } }
	}
	for (int k = 0; k < 3; ++k) { CHECKM(most[k] <= Effects::kQuads[k], "sheet %d used %d", k, static_cast<int>(most[k])); }
	CHECKM(hero > 2600.0, "hero shown in %.0f frames", hero); CHECKM(crowd < 120, "%d bodies", static_cast<int>(crowd));
	CHECKM(warned > 0 && cued >= warned * 9 / 10, "unblockable cue drawn in %d of %d frames", cued, warned);
	// Turning weather off never removes a combat cue.
	fx.density = 0.f; CHECK(most[0] + most[1] > 0);
	std::printf("  effects at most %d glow, %d streak, %d smoke. %d bodies. cue %d/%d\n", static_cast<int>(most[0]), static_cast<int>(most[1]), static_cast<int>(most[2]), static_cast<int>(crowd), cued, warned);
}

int main()
{
	Desk d;
	Menus(d); StoryPages(d); d.r.g.NewGame(); d.r.g.SkipIntro(); for (int i = 0; i < 9; ++i) { d.r.g.prog.AwardBoss(static_cast<Boss>(i)); } SkillMap(d); Counts(d); WorldMap(d); Settings(d); Hands_(d); Show(d);
	for (const std::string& id : d.sounds) { bool found = false; for (const SoundDef& s : Sounds()) { found = found || id == s.id; } CHECKM(found, "no sound called %s", id.c_str()); }
	return Done("screens");
}
