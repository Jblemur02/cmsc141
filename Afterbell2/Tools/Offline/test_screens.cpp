// Every page by keyboard, gamepad and mouse, the settings, the control map, and what the effects draw.
#include "ab/Fx.h"
#include "ab/Screens.h"
#include "ab/Sound.h"
#include "manyquests.h"
#include "rig.h"
#include "type.h"
#include <chrono>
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
	/** Pieces of text that lie over the button with this label. -1 when there is no such button. */
	int Over(const char* label) const
	{
		const std::vector<Canvas::Cmd>& all = s.canvas.cmds;
		for (size_t k = 1; k < all.size(); ++k)
		{
			if (all[k].kind != Canvas::Kind::Text || all[k].text != label) { continue; }
			// Its plate is the last large shape drawn before it.
			size_t m = k;
			float x0 = 0.f, x1 = 0.f, y0 = 0.f, y1 = 0.f;
			while (m-- > 0) { if (all[m].kind != Canvas::Kind::Mesh || all[m].v.empty()) { continue; } x0 = y0 = 1e9f; x1 = y1 = -1e9f; for (const UiVertex& v : all[m].v) { x0 = std::min(x0, v.x); x1 = std::max(x1, v.x); y0 = std::min(y0, v.y); y1 = std::max(y1, v.y); } if (x1 - x0 > 60.f) { break; } }
			int n = 0;
			for (size_t j = 0; j < all.size(); ++j)
			{
				const Canvas::Cmd& c = all[j];
				if (j == k || c.kind != Canvas::Kind::Text) { continue; }
				const float tw = ruler.Width(c.text, c.size, c.face), a = c.align == Align::Left ? c.x : (c.align == Align::Right ? c.x - tw : c.x - tw * 0.5f);
				n += a < x1 && a + tw > x0 && c.y < y1 && c.y + c.size > y0 ? 1 : 0;
			}
			return n;
		}
		return -1;
	}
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
	/** Two texts in the middle of the screen must not lie on each other. */
	int Crossed(float from, float to) const
	{
		struct Line { float x0, x1, y0, y1; const std::string* text; };
		std::vector<Line> all;
		int n = 0;
		for (const Canvas::Cmd& c : s.canvas.cmds)
		{
			if (c.kind != Canvas::Kind::Text || c.ink.a < 0.3f || c.y < from || c.y > to || c.text.empty()) { continue; }
			const float tw = ruler.Width(c.text, c.size, c.face), x0 = c.align == Align::Left ? c.x : (c.align == Align::Right ? c.x - tw : c.x - tw * 0.5f);
			const Line l{x0, x0 + tw, c.y + c.size * 0.15f, c.y + c.size * 1.05f, &c.text};
			for (const Line& o : all) { if (*o.text != c.text && l.x0 < o.x1 && o.x0 < l.x1 && l.y0 < o.y1 && o.y0 < l.y1) { if (n++ < 3) { std::printf("  '%s' lies on '%s'\n", c.text.c_str(), o.text->c_str()); } } }
			all.push_back(l);
		}
		return n;
	}
	/** Two different texts must not lie on top of each other. */
	int Crossed(const char* where) const
	{
		struct Span { float x0, x1, y0, y1; const std::string* text; };
		std::vector<Span> all;
		for (const Canvas::Cmd& c : s.canvas.cmds)
		{
			if (c.kind != Canvas::Kind::Text || c.ink.a < 0.15f || c.text.empty()) { continue; }
			const float tw = ruler.Width(c.text, c.size, c.face), x0 = c.align == Align::Left ? c.x : (c.align == Align::Right ? c.x - tw : c.x - tw * 0.5f);
			all.push_back({x0, x0 + tw, c.y + c.size * 0.18f, c.y + c.size * 0.95f, &c.text});
		}
		int n = 0;
		for (size_t i = 0; i < all.size(); ++i)
		{
			for (size_t j = i + 1; j < all.size(); ++j)
			{
				const Span &a = all[i], &b = all[j];
				if (*a.text == *b.text || std::min(a.x1, b.x1) - std::max(a.x0, b.x0) < 3.f || std::min(a.y1, b.y1) - std::max(a.y0, b.y0) < 4.f) { continue; }
				if (n++ < 2) { std::printf("  %s: '%s' over '%s'\n", where, a.text->c_str(), b.text->c_str()); }
			}
		}
		return n;
	}
	/** Pairs of lines that are written over each other. */
	int Crossed() const
	{
		struct Line_ { float x0, x1, y0, y1; const std::string* t; };
		std::vector<Line_> all;
		for (const Canvas::Cmd& c : s.canvas.cmds)
		{
			if (c.kind != Canvas::Kind::Text || c.ink.a < 0.25f || c.text.empty()) { continue; }
			const float tw = ruler.Width(c.text, c.size, c.face), x0 = c.align == Align::Left ? c.x : (c.align == Align::Right ? c.x - tw : c.x - tw * 0.5f);
			all.push_back({x0, x0 + tw, c.y + c.size * 0.22f, c.y + c.size * 0.98f, &c.text});
		}
		int n = 0;
		for (size_t i = 0; i < all.size(); ++i)
		{
			for (size_t j = i + 1; j < all.size(); ++j)
			{
				if (*all[i].t == *all[j].t || all[i].x1 < all[j].x0 + 2.f || all[j].x1 < all[i].x0 + 2.f || all[i].y1 < all[j].y0 + 2.f || all[j].y1 < all[i].y0 + 2.f) { continue; }      // the same words twice are a shadow
				if (n++ < 3) { std::printf("  '%s' over '%s'\n", all[i].t->c_str(), all[j].t->c_str()); }
			}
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
			// Down through all of it with the keys. Every quest that is open comes by, and so does the fold of every land with something done. From fold to fold no word changes, and there may be one for each land.
			std::set<std::string> seen; std::string last; int still = 0;
			for (int i = 0; i < 180 && still < 14; ++i)
			{
				for (const std::string& l : s.Labels()) { seen.insert(l); }
				if (i % 9 == 4) { Look("journal on the way down"); }
				if (d.Shows("Choose it to see what is in it.")) { d.Key("Enter"); }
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
			g.atStall = "asha"; s.Home(Page::Trade); d.Idle(); Look("stall"); CHECK(d.Shows("30 silver") && d.Shows("Haggle") && !d.Shows("Take this work")); g.LeaveStall();
			g.choosing = true; for (const bool read : {false, true}) { if (read) { g.prog.notes.insert("note-manifest"); } s.Home(Page::Choice); d.Idle(); Look("the offer"); CHECK(d.Shows("Rika") == read); } g.prog.notes.erase("note-manifest"); g.choosing = false;
		}
	}
	// What is sold out is still readable where the cursor stands on it.
	{
		static Desk shop; Game& o = shop.r.g; o.NewGame(); o.SkipIntro(); shop.s.Home(Page::Trophies); shop.Idle(); int lit = 0;
		for (int i = 0; i < 40; ++i)
		{
			shop.Key("Down"); const std::vector<Canvas::Cmd>& all = shop.s.canvas.cmds;
			for (size_t k = 1; k < all.size(); ++k) { if (all[k].kind != Canvas::Kind::Text || all[k - 1].kind != Canvas::Kind::Mesh || all[k - 1].v.empty() || all[k].face != Face::Bold) { continue; } const Ink strip = all[k - 1].v.back().c; if (strip.g < 0.6f || strip.r > 0.4f) { continue; } const float light = all[k].ink.r * 0.3f + all[k].ink.g * 0.6f + all[k].ink.b * 0.1f; ++lit; CHECKM(light > 0.55f, "'%s' is too dark to read on a bright row (%.2f)", all[k].text.c_str(), static_cast<double>(light)); }
		}
		CHECKM(lit >= 12, "%d rows were looked at", lit);
	}
	// The real ones: what every decision of the game asks, and every quest at every step of it in the journal.
	int asked = 0, steps = 0;
	for (const float a : {16.f / 9.f, 4.f / 3.f})
	{
		for (const float size : {0.8f, 1.f, 1.3f})
		{
			static Desk real; Game& o = real.r.g; Screens& p = real.s; o.NewGame(); o.SkipIntro(); o.notes.clear(); real.aspect = a; real.prefs.Set(Opt::TextScale, size);
			const auto Look = [&](const std::string& what) { const int out = real.Outside(true), on = Clash(real, true); CHECKM(out == 0 && on == 0, "%s at aspect %.2f, text %.1f: %d outside, %d on each other", what.c_str(), static_cast<double>(a), static_cast<double>(size), out, on); };
			for (const ChoiceDef& c : o.quests.choices) { for (int side = 0; side < 2; ++side) { o.asking = {c.id, side}; p.Home(Page::Choice); real.Idle(); Look(c.id + "=" + c.side[side].id); CHECKM(real.Shows("This cannot be taken back.") && real.Shows("Not yet"), "%s has no way back", c.id.c_str()); ++asked; } }
			o.asking = {};
			for (const QuestDef& q : o.quests.defs)
			{
				if (q.kind == QuestKind::Main || !q.part.empty()) { continue; }
				o.prog.quests.clear(); o.prog.quests[q.id] = {}; o.prog.tracked = q.id;
				for (size_t k = 0; k <= q.steps.size(); ++k)
				{
					QuestSave& at = o.prog.quests[q.id]; at.step = static_cast<int>(k); at.done = k == q.steps.size(); at.at = at.done ? std::string() : q.steps[k].id;
					p.Home(Page::None); p.Open(Page::Journal); real.Idle(2); Look(q.id + " in the journal, step " + std::to_string(k)); ++steps;
				}
			}
		}
	}
	CHECKM(asked >= 144 && steps > 1500, "%d decisions, %d pages of the journal", asked, steps);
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
	g.prog.wardrobe.silver = 6; g.lures = 0; g.atStall = "asha"; d.Idle(); CHECK(s.Now() == Page::Trade);
	s.Press("River stones, sorted by how well they fly"); d.Idle(); CHECKM(g.prog.wardrobe.silver == 1 && g.lures > 0, "%d silver, %d stones", g.prog.wardrobe.silver, g.lures);
	s.Press("Old iron"); d.Idle(); CHECK(g.prog.wardrobe.silver == 1);
	g.prog.wardrobe.silver = 100; g.duel.hero.heals = 0; const int iron = g.prog.wardrobe.salvage; s.Press("Old iron"); d.Idle(); s.Press("A bundle of herbs, tied with somebody's shoelace"); d.Idle();
	CHECKM(g.prog.wardrobe.silver == 58 && g.duel.hero.heals == 1 && g.prog.wardrobe.salvage == iron + 1, "%d silver, %d herbs, %d iron", g.prog.wardrobe.silver, g.duel.hero.heals, g.prog.wardrobe.salvage - iron);
	d.Key("Escape"); CHECK(!s.Menu() && g.atStall.empty());
	// "Not yet" to the Ferryman lets go of him.
	g.prog.AwardBoss(Boss::LastFerryman); g.choosing = true; s.Open(Page::Choice); d.Idle(); d.Key("Escape"); CHECK(!s.Menu() && !g.choosing && g.prog.ending == Ending::None);
	d.wants.clear(); g.notes.clear();
}

/** Everything at once: every quest of the game, and as many more as the regions will bring. Both orders, every size and every shape. */
static void FullJournal(Desk& d)
{
	Screens& s = d.s; Game& g = d.r.g;
	g.NewGame(); d.r.Run(7.f); g.SkipIntro(); g.notes.clear();
	ManyQuests(g);
	static const Found ways[] = {Found::Hunt, Found::Commission, Found::Cache, Found::Marksman, Found::Trial};
	static const char* const words[] = {"The Man Who Counts the Lanterns", "Three Things for a Long Handle", "What the Gutter Remembers", "Six of Tin over the High Street", "Root and Branch, and Everything Between"};
	for (int r = 0; r < kRegions; ++r)
	{
		for (int k = 0; k < 6; ++k)
		{
			QuestDef q; q.id = "full-" + std::to_string(r) + "-" + std::to_string(k); q.name = std::string(words[k % 5]).substr(0, 33) + " " + std::to_string(r + 1) + (k == 5 ? "b" : ""); q.kind = QuestKind::Side; q.region = static_cast<Region>(r); q.gift = Weapon::TenNails;
			QuestStep step; step.id = "only"; step.goal = Goal::Wait; step.text = "Follow the trail as far as it goes, and then a little further than anybody has gone for a good reason"; q.steps = {step};
			SourceDef from; from.id = q.id; from.kind = ways[k % 5]; from.region = q.region; from.prize = q.gift;
			g.quests.defs.push_back(q); g.quests.sources.push_back(from);
			g.prog.quests[q.id].done = k == 4;
		}
	}
	for (const QuestDef& q : g.quests.defs) { if (!g.quests.State(q.id)) { g.prog.quests[q.id].done = true; } }
	int known = 0, open = 0; for (const QuestDef& q : g.quests.defs) { known += g.quests.State(q.id) ? 1 : 0; open += g.quests.State(q.id) && !g.quests.Done(q.id) && q.part.empty() ? 1 : 0; }
	CHECKM(known >= 110, "%d quests in the journal", known);
	g.prog.tracked = "full-6-1";
	for (const float a : {16.f / 9.f, 21.f / 9.f, 4.f / 3.f})
	{
		for (const float size : {0.8f, 1.f, 1.15f, 1.3f})
		{
			d.aspect = a; d.prefs.Set(Opt::TextScale, size);
			const auto Look = [&](const char* what) { const int out = d.Outside(true), on = Clash(d, true); CHECKM(out == 0 && on == 0, "%s at aspect %.2f, text %.2f: %d outside, %d on each other", what, static_cast<double>(a), static_cast<double>(size), out, on); };
			for (const char* order : {"region", "kind"})
			{
				s.folds = 0u; s.Home(Page::None); s.Open(Page::Journal); d.Idle();
				if (d.Shows("Sort by region") == (order[0] == 'r')) { s.Press(order[0] == 'r' ? "Sort by region" : "Sort by kind"); d.Idle(); }
				Look(order);
				// It opens at what he follows, and says so. Nothing that is done lies about, and the whole of it is a page or two.
				CHECKM(d.Shows("Tracked") && !d.Shows("Hide what is done"), "by %s it does not open at what he follows", order);
				std::set<std::string> seen; std::string last; int still = 0, rows = 0;
				for (int i = 0; i < 60; ++i) { d.Key("Up"); }
				for (int i = 0; i < 90 && still < 3; ++i)
				{
					for (const std::string& l : s.Labels()) { seen.insert(l); }
					if (i % 7 == 3) { Look("the full journal"); }
					d.Key("Down");
					std::string now; for (const Canvas::Cmd& t : s.canvas.cmds) { if (t.kind == Canvas::Kind::Text) { now += t.text; } }
					still = now == last ? still + 1 : 0; last = now; rows += still ? 0 : 1;
				}
				CHECKM(rows <= 45, "by %s there are %d rows before anything is unfolded", order, rows);
				if (order[0] == 'r') { for (int r = 0; r < kRegions; ++r) { CHECKM(seen.count(GetRegion(static_cast<Region>(r)).name) > 0, "%s is not in it", GetRegion(static_cast<Region>(r)).name); } }
				else { for (const char* k : {"Notices", "Commissions", "Hidden things", "Marksmen", "Trials"}) { CHECKM(seen.count(k) > 0, "%s are not in it", k); } }
			}
		}
	}
	d.aspect = 16.f / 9.f; d.prefs.Reset(); s.folds = 0u; s.byKind = false; s.Home(Page::None); d.Idle();
}

/** The whole catalogue: what waits, what he knows, what is only a rumour. At a shrine he can send for what waits, once, and on the road he cannot. */
static void Collection(Desk& d)
{
	Screens& s = d.s; Game& g = d.r.g;
	g.NewGame(); d.r.Run(7.f); g.SkipIntro(); g.notes.clear();
	const Outpost* free = nullptr; const Outpost* seen = nullptr; const Outpost* never = nullptr;
	for (const Outpost& o : d.r.world.outposts) { if (o.region != Region::Crownreach) { continue; } if (!free) { free = &o; } else if (!seen) { seen = &o; } else if (!never) { never = &o; } }
	CHECK(free && seen && never); if (!never) { return; }
	g.prog.freed.insert(free->id); g.prog.met.insert(seen->id);
	const std::string name = GetWeapon(free->arm).name;
	const auto Into = [&] { s.Home(Page::None); s.Open(Page::Trophies); d.Idle(); if (d.Shows("What you own")) { s.Press("What you own"); d.Idle(); } s.Press("Collection"); d.Idle(); };
	for (const float size : {0.8f, 1.f, 1.3f})
	{
		for (const float a : {16.f / 9.f, 21.f / 9.f, 4.f / 3.f})
		{
			d.aspect = a; d.prefs.Set(Opt::TextScale, size); Into();
			// It opens at what waits for him.
			CHECKM(d.Shows("It waits for you") && d.Shows(name.c_str()) && d.Shows("Send for it") && d.Shows("Show on map"), "aspect %.2f, text %.1f", static_cast<double>(a), static_cast<double>(size));
			for (const Weapon w : {free->arm, seen->arm, never->arm})
			{
				s.Press(GetWeapon(w).name); d.Idle(); const int out = d.Outside(true), on = Clash(d, true);
				CHECKM(out == 0 && on == 0, "%s at aspect %.2f, text %.1f: %d outside, %d on each other", GetWeapon(w).name, static_cast<double>(a), static_cast<double>(size), out, on);
				CHECKM(d.Shows(w == free->arm ? "It waits for you" : w == seen->arm ? "You know where" : "Only a rumour") && d.Shows("Show on map") == (w != never->arm), "%s says too much or too little", GetWeapon(w).name);
			}
		}
	}
	d.aspect = 16.f / 9.f; d.prefs.Reset();
	s.Press(name.c_str()); d.Idle(); s.Press("Send for it"); d.Idle(); CHECK(!g.prog.Owns(free->arm));
	g.atShrine = "shrine-crownreach"; s.Home(Page::Shrine); d.Idle(); CHECK(d.Shows("1 weapon waits"));
	s.Press("Trophies and loadout"); d.Idle(); s.Press(name.c_str()); d.Idle(); s.Press("Send for it"); d.Idle();
	CHECK(g.prog.Owns(free->arm) && g.prog.racks.count(free->id) && !d.Shows("Send for it") && !d.Shows("It waits for you") && g.Owing().empty());
	// All twelve sheets of it: every weapon once.
	std::set<std::string> all; Into();
	for (int i = 0; i < 14; ++i) { for (const std::string& l : s.Labels()) { all.insert(l); } s.Press("Next"); d.Idle(); }
	int there = 0; for (int i = 0; i < kWeapons; ++i) { there += all.count(GetWeapon(static_cast<Weapon>(i)).name) ? 1 : 0; }
	CHECKM(there == kWeapons, "%d of %d weapons in the collection", there, kWeapons);
	s.Press("What you own"); d.Idle(); g.atShrine.clear(); s.Home(Page::None); d.Idle(); d.wants.clear();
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
	// The four page keys: each opens its page, turns to it from another one, and closes it.
	{
		const std::pair<Bind, Page> keys[] = {{Bind::Skills, Page::Skills}, {Bind::Map, Page::Map}, {Bind::Gear, Page::Gear}, {Bind::Journal, Page::Journal}};
		const Phase was = g.phase; g.phase = Phase::Play;
		for (const auto& a : keys)
		{
			const char* k = d.prefs.key[static_cast<int>(a.first)].c_str();
			s.Home(Page::None); d.Idle(); d.Key(k); CHECKM(s.Now() == a.second, "%s opens nothing", k); d.Key(k); CHECKM(s.Now() == Page::None, "%s does not close its page", k);
			for (const auto& b : keys) { if (b.second != a.second) { s.Home(Page::None); s.Open(b.second); d.Idle(); d.Key(k); CHECKM(s.Now() == a.second, "%s does not turn to its page from another", k); } }
		}
		s.Home(Page::None); d.Idle(); g.phase = was;
	}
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
	g.choosing = false; g.atShrine.clear();
	// The wheel of mounts over the street, at every size of text and with a title waiting. Every sector says what it is for and how it is earned.
	s.Home(Page::None);
	const uint32_t had = g.prog.mounts;
	for (const float a : {16.f / 9.f, 21.f / 9.f, 4.f / 3.f})
	{
		for (const float size : {0.9f, 1.f, 1.3f})
		{
			d.aspect = a; d.prefs.Set(Opt::TextScale, size); g.wheel = 0; d.Idle(400);
			g.notes.push_back({NoteKind::Title, "Crownreach", "Follow the ferry, or go anywhere."});
			g.wheel = 2;
			for (int i = 0; i < kMounts; ++i)
			{
				g.prog.mounts = 1u | (i % 2 ? 1u << i : 0u); g.wheelPick = i; d.Idle(30);
				const MountDef& m = GetMount(static_cast<Mount>(i));
				CHECKM(d.Shows(m.name) && d.Shows(m.text) && d.Shows(m.where), "%s, %s: the wheel does not say enough", m.name, i % 2 ? "won" : "not won");
				CHECKM(!d.Shows("go anywhere"), "a title lies over the wheel");
				const int out = d.Outside(true), over = d.Crossed();
				CHECKM(out == 0 && over == 0, "%s, aspect %.2f, text %.1f: %d outside, %d over another", m.name, static_cast<double>(a), static_cast<double>(size), out, over);
			}
			g.wheel = 0; g.wheelPick = -1; d.Idle(30); CHECKM(d.Shows("go anywhere"), "the title is lost");
		}
	}
	g.prog.mounts = had; d.aspect = 16.f / 9.f; d.prefs.Reset(); d.Idle(400);
}

/** The middle of the map part of the skill page, where the view looks at. */
static constexpr float kMidX = 871.f, kMidY = 598.f;
static int Overlaps(const Desk& d)
{
	// Words on the map must not lie on other words. The page draws its panels after the map, so only the free middle is looked at.
	struct Box { float x0, y0, x1, y1; std::string t; };
	std::vector<Box> b;
	for (const Canvas::Cmd& c : d.s.canvas.cmds) { if (c.kind != Canvas::Kind::Text || c.align != Align::Centre || c.y < 190.f || c.y > 980.f) { continue; } const float tw = d.ruler.Width(c.text, c.size, c.face); if (c.x - tw * 0.5f < 300.f || c.x + tw * 0.5f > 1440.f) { continue; } b.push_back({c.x - tw * 0.5f, c.y + 2.f, c.x + tw * 0.5f, c.y + c.size * 0.95f, c.text}); }
	int n = 0;
	for (size_t i = 0; i < b.size(); ++i) { for (size_t k = i + 1; k < b.size(); ++k) { if (b[i].x0 < b[k].x1 && b[i].x1 > b[k].x0 && b[i].y0 < b[k].y1 && b[i].y1 > b[k].y0) { if (n++ < 3) { std::printf("  '%s' lies on '%s'\n", b[i].t.c_str(), b[k].t.c_str()); } } } }
	return n;
}

/** The whole skill page: words on words, and words that leave their column. The map is drawn first, then the tabs and the panels. */
static int Crowded(const Desk& d)
{
	struct Box { float x0, y0, x1, y1; std::string t; bool map; };
	std::vector<Box> b;
	const float w = 1080.f * d.aspect, mw = w - 470.f, side = 292.f;
	bool map_ = true;
	int n = 0;
	const auto Tell = [&](const char* what, const Box& x, const std::string& more) { if (n++ < 3) { std::printf("  %s: '%s' %s at %.0f..%.0f, %.0f\n", what, x.t.c_str(), more.c_str(), static_cast<double>(x.x0), static_cast<double>(x.x1), static_cast<double>(x.y0)); } };
	for (const Canvas::Cmd& c : d.s.canvas.cmds)
	{
		if (c.kind != Canvas::Kind::Text || c.ink.a < 0.02f) { continue; }
		map_ = map_ && c.text != "Q" && c.text != "LB";
		const float tw = d.ruler.Width(c.text, c.size, c.face), x0 = c.align == Align::Left ? c.x : (c.align == Align::Right ? c.x - tw : c.x - tw * 0.5f);
		const Box x{x0, c.y + 0.12f * c.size, x0 + tw, c.y + c.size * 0.98f, c.text, map_};
		// Of the map only what the strips and the panels leave open.
		if (map_) { if (x.y0 > 190.f && x.y1 < 980.f && x.x1 > side && x.x0 < mw) { b.push_back(x); } continue; }
		b.push_back(x);
		const bool tab = x.y0 < 92.f, panel = !tab && x.x0 >= mw, filter = !tab && x.x0 < side;
		if (x.x1 > (panel || tab ? w - 2.f : filter ? side - 14.f : mw - 2.f) || x.y1 > 1080.f || x.x0 < 0.f) { Tell("out of its column", x, ""); }
	}
	for (size_t i = 0; i < b.size(); ++i) { for (size_t k = i + 1; k < b.size(); ++k) { if (b[i].map == b[k].map && b[i].x0 < b[k].x1 - 1.f && b[i].x1 > b[k].x0 + 1.f && b[i].y0 < b[k].y1 - 1.f && b[i].y1 > b[k].y0 + 1.f) { Tell("words on words", b[i], "and '" + b[k].t + "'"); } } }
	return n;
}

static void SkillMap(Desk& d)
{
	Screens& s = d.s; Game& g = d.r.g;
	d.wants.clear();
	const int had = g.Unspent();
	const auto Look = [&](int i, float zoom) { s.viewX = g.graph.At(i).x; s.viewY = g.graph.At(i).y; s.viewZoom = zoom; };
	const auto Whole = [&] { s.node = -1; s.viewX = s.viewY = 0.f; s.viewZoom = Screens::kFitZoom; d.Idle(); };
	s.Open(Page::Skills); Whole();
	CHECKM(s.nodesDrawn == 600 && s.chart == 0, "%d nodes at full view", s.nodesDrawn);
	const auto Named = [&](const char* t) { for (const Canvas::Cmd& c : s.canvas.cmds) { if (c.kind == Canvas::Kind::Text && c.align == Align::Centre && c.y > 100.f && c.text.find(t) != std::string::npos) { return true; } } return false; };
	CHECK(d.Shows("Blade") && d.Shows("Vigor") && !d.Shows("Torrent"));
	// The other chart: with the pointer, with Tab and with a stick press. The centre and the points are shared.
	d.Click(kMidX + 120.f, 130.f); CHECKM(s.chart == 1 && s.nodesDrawn == 600, "chart %d, %d nodes", s.chart, s.nodesDrawn);
	CHECK(d.Shows("Torrent") && d.Shows("Resolve") && !d.Shows("Vigor"));
	d.Key("Tab"); CHECK(s.chart == 0); d.Key("Tab"); CHECK(s.chart == 1);
	d.pad = true; d.Key("Gamepad_LeftThumbstick"); CHECK(s.chart == 0); d.pad = false;
	s.Press("Frontier"); d.Idle(); CHECK(s.chart == 1); s.Press("Origins"); d.Idle(); CHECK(s.chart == 0);
	// Coming closer shows fewer nodes and more of each: first the names of abilities, then every name with its cost, then what it does.
	Look(g.graph.NodeOf(Ability::Lantern), 1.2f); d.Idle(); CHECK(!Named("Dusk Fan") && s.tagsDrawn == 0);
	Look(g.graph.NodeOf(Ability::Lantern), 2.6f); d.Idle(); CHECK(Named("Dusk Fan") && !Named("Tether · 2") && !Named(" point"));
	Look(g.graph.NodeOf(Ability::Lantern), 5.2f); d.Idle(); CHECK(Named("Tether · 4") && Named("4 points")); CHECKM(s.nodesDrawn > 0 && s.nodesDrawn < 160, "%d nodes close up", s.nodesDrawn);
	Look(g.graph.NodeOf(Ability::Lantern), 9.f); d.Idle(); CHECK(Named("+1% spirit art damage"));
	// Names never cover one another, at any distance, on either chart.
	for (const Ability a : {Ability::Lantern, Ability::CloudWalk, Ability::SaltCircle, Ability::Spur, Ability::Crossdraft, Ability::OldMaps, Ability::ClearLane, Ability::Rally}) { for (const float z : {1.12f, 1.9f, 2.4f, 3.3f, 4.4f, 5.f, 7.f, 9.f, 14.f}) { s.node = g.graph.NodeOf(a); Look(s.node, z); d.Idle(3); const int n = Overlaps(d); CHECKM(n == 0, "%d names overlap at zoom %.1f by %s", n, static_cast<double>(z), g.graph.At(s.node).name.c_str()); } }
	// Neither do they at the largest text, in a narrow window, with a gamepad, in a fight, or with a long search. From afar the picked skill's own name comes first.
	{
		const int level = g.prog.level; g.prog.level = 400;
		CHECK(g.BuyRoute(g.graph.NodeOf(Ability::Lantern)) && g.BuyRoute(g.graph.NodeOf(Ability::Rime)) && g.BuyRoute(g.graph.NodeOf(Ability::CornerTurn)));
		for (int i = 0; i < 400; ++i) { d.Frame(); }
		for (const float a : {16.f / 9.f, 4.f / 3.f}) { for (const float size : {0.9f, 1.f, 1.3f}) { for (int i = 0; i < kAbilityCount; ++i)
		{
			d.aspect = a; d.prefs.Set(Opt::TextScale, size); d.pad = i % 2 == 1; g.stride.grounded = i % 4 < 2; s.search = i % 9 == 8 ? "mounted archery damage w" : "";
			s.node = g.graph.NodeOf(static_cast<Ability>(i));
			for (const float z : {1.12f, 5.f}) { Look(s.node, z); if (z < 2.f && i % 3 == 0) { s.viewX = s.viewY = 0.f; } d.Idle(2); const int n = Crowded(d); CHECKM(n == 0, "%d words out of place at %.2f, text %.1f, zoom %.1f by %s", n, static_cast<double>(a), static_cast<double>(size), static_cast<double>(z), g.graph.At(s.node).name.c_str()); }
		} } }
		d.aspect = 16.f / 9.f; d.prefs.Reset(); d.pad = false; g.stride.grounded = true; s.search.clear(); g.book.RefundAll(); g.prog.level = level;
	}
	Whole(); s.Press("Origins"); d.Idle();
	// Wheel, keys, drag, and a click on a node.
	UiInput in; in.px = 700.f; in.py = 580.f; in.wheel = 1.f; const float z = s.viewZoom; d.Frame({}, in); CHECK(s.viewZoom > z);
	const float zk = s.viewZoom; { UiInput k; k.down = {"Equals"}; for (int i = 0; i < 20; ++i) { d.Frame({}, k); } CHECK(s.viewZoom > zk * 1.4f); k.down = {"Hyphen"}; for (int i = 0; i < 60; ++i) { d.Frame({}, k); } CHECKM(s.viewZoom < zk, "%.2f", static_cast<double>(s.viewZoom)); }
	s.viewZoom = 4.f; s.viewX = s.viewY = 0.f; d.Idle();
	{ UiInput m; m.px = 600.f; m.py = 720.f; m.down = {"LeftMouseButton"}; d.Frame({"LeftMouseButton"}, m); for (int i = 0; i < 8; ++i) { m.px += 20.f; d.Frame({}, m); } m.down.clear(); d.Frame({}, m); }
	CHECKM(s.viewX < -30.f && s.node < 0, "dragged to %.0f, node %d", static_cast<double>(s.viewX), s.node);
	const int first = g.graph.FreeEntries()[0];
	Look(first, 4.f); d.Idle(); d.Click(kMidX, kMidY);
	CHECKM(s.node == first, "clicked %d, wanted %d", s.node, first);
	CHECK(d.Shows("Costs 1 point"));
	s.Press("Learn"); d.Idle(); CHECK(g.book.Owns(first) && g.Unspent() == had - 1);
	// The cheapest route is previewed and confirmed before it is bought.
	const int far = g.graph.NodeOf(Ability::RisingEdge);
	s.node = far; d.Idle(); CHECK(d.Shows("Cheapest route: 3 points") && d.Shows("Draw Cut, with 1 upgrade"));
	const int before = g.book.Count(); s.Press("Learn the whole route"); d.Idle(); CHECKM(g.book.Count() == before && d.Shows("Learn them") && d.Shows("costs 3 points"), "no confirmation");
	s.Press("Learn them"); d.Idle(); CHECK(g.book.Owns(far));
	// Refunds show the whole consequence first.
	s.node = first; d.Idle(); CHECK(d.Shows("A refund gives back 4 points") && d.Shows("Draw Cut, Rising Edge"));
	const int own = g.book.Count(); s.Press("Refund " + std::to_string(own) + " skills"); d.Idle(); CHECK(g.book.Count() == own); s.Press("Refund"); d.Idle(); CHECKM(g.book.Count() == 0 && g.Unspent() == had, "%d left", g.book.Count());
	// Conditions are listed one by one, met or not.
	s.node = g.graph.NodeOf(Ability::CloudWalk); d.Idle(); CHECK(d.Shows("6 different guardians defeated, 9 so far") && d.Shows("Thread Step learned"));
	// Every one of them does something, and no page says otherwise.
	for (int i = 0; i < kAbilityCount; ++i) { const Ability a = static_cast<Ability>(i); s.node = g.graph.NodeOf(a); d.Idle(); CHECKM(Acts(a) && d.Shows(g.graph.At(s.node).name.c_str()) && !d.Shows("Not in the game yet"), "the page calls %s empty", g.graph.At(s.node).name.c_str()); }
	s.node = g.graph.NodeOf(Ability::Masterwork); d.Idle(); CHECK(s.chart == 1);
	s.node = g.graph.NodeOf(Ability::Homeward); d.Idle(); CHECK(!d.Shows("Not in the game yet"));
	// Search looks at both charts and walks from match to match.
	Whole(); s.Press("Origins"); d.Idle(); s.Press("Search"); d.Idle(); CHECK(s.Typing());
	for (const char* k : {"M", "O", "U", "N", "T", "E", "D"}) { d.Frame({k}); }
	CHECK(s.search == "mounted"); d.Key("Enter"); CHECK(!s.Typing() && s.Now() == Page::Skills);
	CHECKM(s.chart == 1 && s.node >= 0 && g.graph.At(s.node).school == School::Rider, "the match is on the other chart, node %d", s.node);
	{ std::set<int> met; for (int i = 0; i < 5; ++i) { met.insert(s.node); d.Key("N"); } CHECKM(met.size() == 5, "%d matches", static_cast<int>(met.size())); }
	s.Press("x"); d.Idle(); CHECK(s.search.empty());
	// Filters by school and by state, and one press to end them.
	{
		const auto Bright = [&] { int n = 0; for (int i = 0; i < 1200; ++i) { if (g.graph.ChartOfNode(i) == s.chart && ((s.schoolMask >> static_cast<int>(g.graph.At(i).school)) & 1) && (!s.stateMask || ((s.stateMask >> static_cast<int>(g.book.StateOf(i, g.prog.BossCount(), g.Unspent()))) & 1)) && (!s.onlyAbilities || g.graph.At(i).isAbility)) { ++n; } } return n; };
		Whole(); CHECK(Bright() == 600);
		s.Press("Scout"); d.Idle(); CHECK(Bright() == 100); s.Press("Torrent"); d.Idle(); CHECK(Bright() == 200);
		s.Press("      Abilities"); d.Idle(); CHECK(Bright() == 20);
		s.Press("Show everything"); d.Idle(); CHECK(Bright() == 600 && !s.onlyAbilities);
		s.Press("      Can learn"); d.Idle(); CHECKM(Bright() == 6, "%d can be learned", Bright());
		// The arrows only stop at what is shown.
		s.node = -1; d.Click(kMidX, 700.f); s.node = g.graph.Find("rider-01-0"); d.Idle(); d.Key("Down"); CHECKM(s.node >= 0 && g.book.CanBuy(s.node, g.prog.BossCount(), g.Unspent()), "stopped at node %d", s.node);
		s.Press("Show everything"); d.Idle(); CHECK(s.stateMask == 0);
	}
	// From nothing to a learned skill and back, on both charts, without a mouse.
	for (int c = 0; c < 2; ++c)
	{
		s.Home(Page::None); s.Open(Page::Skills); s.node = -1; s.chart = c; d.Idle();
		d.Key("Up"); const int top = s.node; CHECKM(top >= 0 && g.graph.At(top).id == (c ? "rider-01-0" : "blade-01-0"), "arrow reached node %d", top);
		d.Key("Enter"); CHECKM(g.book.Owns(top) && g.book.Count() == 1, "Enter did not learn on chart %d", c);
		d.Key("F"); d.Key("Down"); d.Key("Enter"); CHECKM((s.schoolMask >> (c * 6)) % 64 != 63, "the filters are out of reach of the keys"); s.Press("Show everything"); d.Idle();   // its button goes, and the map has the keys again
		d.Key("Enter"); CHECK(g.book.Count() == 1); d.Key("Left"); d.Key("Enter"); CHECKM(g.book.Count() == 0, "the keys did not refund, %d left", g.book.Count());
	}
	// Refund everything takes both charts back at once.
	g.BuyRoute(g.graph.NodeOf(Ability::RisingEdge)); g.BuyRoute(g.graph.NodeOf(Ability::Rime)); CHECK(g.book.Count() == 10);
	s.Press("Refund everything"); d.Idle(); CHECK(g.book.Count() == 10 && d.Shows("from both charts")); s.Press("Refund all"); d.Idle(); CHECK(g.book.Count() == 0 && g.Unspent() == had);
	d.pad = true; s.node = first; s.schoolMask = (1 << kSchools) - 1;
	d.Idle(); int moved = 0; for (const char* k : {"Gamepad_DPad_Up", "Gamepad_DPad_Up", "Gamepad_DPad_Right", "Gamepad_DPad_Down"}) { const int was = s.node; d.Key(k); moved += s.node != was ? 1 : 0; }
	CHECKM(moved >= 3, "gamepad moved between nodes %d times", moved); d.pad = false;
	// Not in a fight and not in the air.
	g.stride.grounded = false; s.node = first; d.Idle(); s.Press("Learn"); d.Idle(); g.stride.grounded = true;
	g.book.RefundAll();

	// Half a chart learned, a long route shown: how much is drawn, and how long one frame takes to build.
	const int level = g.prog.level; g.prog.level = 400;
	for (int i = 0; i < 1200 && g.book.Count() < 500; ++i) { for (int k = 0; k < 1200 && g.book.Count() < 500; k += 1) { g.book.Buy(k, 24, 1); } }
	for (int c = 0; c < 2; ++c)
	{
		for (const float zoom : {1.f, 1.12f, 2.f, 3.f, 4.4f, 6.f, 9.f, 14.f})
		{
			s.node = g.graph.NodeOf(c ? Ability::ClearLane : Ability::SaltCircle); Look(s.node, zoom); if (zoom < 1.5f) { s.viewX = s.viewY = 0.f; }
			d.Idle(3);
			const auto t0 = std::chrono::steady_clock::now();
			for (int i = 0; i < 60; ++i) { d.Frame(); }
			const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 60.0;
			size_t corners = 0; for (const Canvas::Cmd& cmd : s.canvas.cmds) { corners += cmd.v.size(); }
			std::printf("  %s at zoom %.2f: %d nodes, %d names, %d commands, %d corners, %.2f ms\n", g.graph.ChartName(c).c_str(), static_cast<double>(zoom), s.nodesDrawn, s.tagsDrawn, static_cast<int>(s.canvas.cmds.size()), static_cast<int>(corners), ms);
			CHECKM(s.canvas.cmds.size() < 600 && corners < 80000, "%d commands, %d corners", static_cast<int>(s.canvas.cmds.size()), static_cast<int>(corners));
			// Generous, because the test machine is shared. It stands near 1 ms alone.
			CHECKM(ms < 12.0, "%.1f ms to build a frame", ms);
		}
	}
	// The one slow thing, a route past every gate, is worked out once for each choice.
	{
		SkillBook none; none.Bind(&g.graph);
		const auto t0 = std::chrono::steady_clock::now();
		for (const Ability a : {Ability::HighNote, Ability::Chime, Ability::CloudWalk, Ability::LastEscort}) { CHECK(none.CheapestRoute(g.graph.NodeOf(a), 24).legal); }
		std::printf("  a route takes %.1f ms to find\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 4.0);
	}
	g.book.RefundAll(); g.prog.level = level; s.node = -1; s.viewX = s.viewY = 0.f; s.viewZoom = Screens::kFitZoom;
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

/** Another save can hold as many skills and still not the same ones. The page must not go on with what it knew. */
static void OtherSave(Desk& d)
{
	Screens& s = d.s; Game& g = d.r.g;
	std::string err;
	g.NewGame(); g.SkipIntro(); d.r.Run(1.f); g.prog.level = 20;
	const int cut = g.graph.NodeOf(Ability::DrawCut);
	CHECK(g.BuyRoute(cut)); const std::string one = g.SaveText(); const int many = g.book.Count();
	g.book.RefundAll(); CHECK(g.BuyRoute(g.graph.NodeOf(Ability::ReturnStroke)) && g.book.Count() == many); const std::string two = g.SaveText();
	CHECK(g.LoadGame(one, "", err)); s.Home(Page::None); s.Open(Page::Skills); s.node = cut; d.Idle(); CHECK(d.Shows("A refund gives back 1 point"));
	CHECK(g.LoadGame(two, "", err)); s.Home(Page::None); s.Open(Page::Skills); s.node = cut; d.Idle(); CHECKM(d.Shows("Cheapest route: 2 points") && !d.Shows("No route yet"), "the page still shows the other save");
	s.Home(Page::None);
}

/** What the road adds: words and bearings for sounds when they are asked for, a merchant's card, and what people told her. */
static void Road(Desk& d)
{
	Screens& s = d.s; Game& g = d.r.g;
	g.NewGame(); g.SkipIntro(); g.notes.clear(); s.Home(Page::None); d.Idle();
	const Vec3 me = g.stride.pos;
	const auto Hear_ = [&] { g.signs.clear(); g.signs.push_back({Omen::Hooves, me + YawDir(g.lens.yaw + 90.f) * 16000.f, 160.f, 1.f}); };
	Hear_(); d.Frame(); const size_t plain = s.canvas.cmds.size();
	CHECK(!d.Shows("Hoofbeats"));
	d.prefs.Set(Opt::Captions, 1.f); d.Frame(); CHECK(d.Shows("Hoofbeats, far off"));
	g.signs[0].metres = 30.f; d.Frame(); CHECK(d.Shows("Hoofbeats, close by"));
	g.signs[0].t = 5.5f; d.Frame(); CHECK(!d.Shows("Hoofbeats"));
	d.prefs.Set(Opt::Captions, 0.f); d.prefs.Set(Opt::Bearings, 1.f); Hear_(); d.Frame();
	CHECK(!d.Shows("Hoofbeats") && s.canvas.cmds.size() >= plain);
	// Something to her right is marked on the right.
	float right = 0.f;
	for (const Canvas::Cmd& c : s.canvas.cmds) { for (const UiVertex& v : c.v) { const float dx = v.x - s.canvas.width * 0.5f, dy = v.y - 540.f; if (std::hypot(dx, dy) > 236.f && std::hypot(dx, dy) < 252.f && std::fabs(dy) < 60.f) { right += dx; } } }
	CHECKM(right > 200.f, "%.0f", static_cast<double>(right));
	d.prefs.Set(Opt::Bearings, 0.f); g.signs.clear();
	// A card for farmers: who they are, her silver, three things to do, and only what she can pay for is lit.
	for (const Outpost& o : d.r.world.outposts) { g.prog.freed.insert(o.id); }
	g.roads.Deal(3, g.prog.freed, {}, {});
	const auto Someone = [&g](Band b) { for (size_t i = 0; i < g.roads.parties.size(); ++i) { if (g.roads.parties[i].on && g.roads.parties[i].band == b) { return static_cast<int>(i); } } return -1; };
	const int farmer = Someone(Band::Walkers), merchant = Someone(Band::Merchant);
	CHECK(farmer >= 0 && merchant >= 0);
	g.barter = farmer;
	g.prog.wardrobe.silver = 77;
	d.Frame(); CHECK(g.Offers().size() == 3 && d.Shows("Farmer"));
	for (const float scale : {1.f, 1.3f})
	{
		for (const float shape : {16.f / 9.f, 4.f / 3.f})
		{
			d.prefs.Set(Opt::TextScale, scale); d.aspect = shape; d.Frame();
			CHECK(d.Shows(g.PasserName(g.barter).c_str()) && d.Shows("77 silver"));
			for (const Bargain& o : g.Offers()) { CHECKM(d.Shows(o.text.c_str()), "%s", o.text.c_str()); }
			CHECK(d.Outside(true) == 0);
		}
	}
	// A merchant has no card. He lays his cloth out on the page of the traders, and everything on it can be read.
	g.barter = merchant; d.Frame(); CHECK(!d.Shows("Three pieces of salvage") && s.Now() == Page::None);
	g.atTrader = g.StallHere().id; d.Idle(3); CHECK(s.Now() == Page::Trade);
	for (const float scale : {0.9f, 1.f, 1.15f, 1.3f})
	{
		for (const float shape : {21.f / 9.f, 16.f / 9.f, 4.f / 3.f})
		{
			d.prefs.Set(Opt::TextScale, scale); d.aspect = shape; d.Idle(2);
			CHECK(d.Shows(g.PasserName(merchant).c_str()) && d.Shows("77 silver") && d.Shows("On the road, ") && d.Shows("Take this work"));
			CHECK(g.Offers().size() == 4); for (const Bargain& o : g.Offers()) { CHECKM(d.Shows(o.text.c_str()), "%s", o.text.c_str()); }
			CHECKM(d.Outside(true) == 0 && d.Crossed(100.f, 1060.f) == 0, "scale %.2f, shape %.2f: %d outside, %d crossed", static_cast<double>(scale), static_cast<double>(shape), d.Outside(true), d.Crossed(100.f, 1060.f));
		}
	}
	// His arrows are one door further, and the way back leads to the cloth.
	for (const float scale : {0.9f, 1.f, 1.3f})
	{
		for (const float shape : {21.f / 9.f, 16.f / 9.f, 4.f / 3.f})
		{
			d.prefs.Set(Opt::TextScale, scale); d.aspect = shape; s.Press("Arrows, bolts and shot"); d.Idle(6);
			CHECK(s.Now() == Page::Trade && !d.Shows("Take this work") && d.Shows(g.PasserName(merchant).c_str()) && d.Shows("77 silver") && d.Shows("Back to the cloth"));
			CHECKM(d.Outside(true) == 0 && d.Crossed("supply") == 0, "supplies, scale %.2f, shape %.2f", static_cast<double>(scale), static_cast<double>(shape));
			d.Key("Escape"); CHECK(s.Now() == Page::Trade && g.barter == merchant && d.Shows("Take this work"));
		}
	}
	d.prefs.Set(Opt::TextScale, 1.f); d.aspect = 16.f / 9.f; d.Idle(2);
	d.Key("Escape"); CHECK(s.Now() == Page::None && g.barter < 0 && g.atTrader.empty());
	g.barter = farmer;
	// They talk while she looks at the bread, and there are three sounds in the hills. Everything can still be read.
	d.prefs.Set(Opt::Captions, 1.f);
	for (const float scale : {0.9f, 1.f, 1.15f, 1.3f})
	{
		for (const float shape : {21.f / 9.f, 16.f / 9.f, 4.f / 3.f})
		{
			d.prefs.Set(Opt::TextScale, scale); d.aspect = shape;
			for (const bool deals : {true, false})
			{
				g.barter = deals ? farmer : -1; g.prompt = {Verb::Hail, farmer, "Speak with the farmer"};
				g.signs.clear(); for (const Omen o : {Omen::Lantern, Omen::Gun, Omen::Birds}) { g.signs.push_back({o, me + YawDir(120.f * static_cast<float>(o)) * 9000.f, 90.f, 1.f}); }
				d.Frame(); CHECKM(d.Crossed(250.f, 1000.f) == 0, "scale %.2f, shape %.2f, deals %d", static_cast<double>(scale), static_cast<double>(shape), deals);
				CHECK(d.Shows("Birds lift off") && d.Outside(true) == 0);
				g.notes.push_back({NoteKind::Talk, "Farmer", "Somebody nailed up a warning about Halmar the Toll-Taker. Off to the north-west. I marked it for you."});
				d.Idle(20); CHECKM(d.Shows("Somebody nailed") && d.Crossed(250.f, 1000.f) == 0, "scale %.2f, shape %.2f, deals %d, and he talks", static_cast<double>(scale), static_cast<double>(shape), deals);
				CHECK(d.Outside(true) == 0);
				g.signs.clear(); d.Idle(700);
			}
		}
	}
	g.barter = farmer; g.prompt = {}; d.prefs.Set(Opt::Captions, 0.f);
	// Every option can be read in the largest letters on the narrowest screen.
	for (const float shape : {16.f / 9.f, 4.f / 3.f})
	{
		d.prefs.Set(Opt::TextScale, 1.3f); d.aspect = shape;
		s.Open(Page::Options); d.Idle(20);
		for (int k = 0; k < 4; ++k)
		{
			d.Click(200.f, 200.f + 70.f * static_cast<float>(k)); d.Idle(4);
			CHECK(d.Shows("Captions for sounds") == (k == 1)); CHECKM(d.Crossed(150.f, 1000.f) == 0, "options %d, shape %.2f", k, static_cast<double>(shape));
		}
		s.Home(Page::None); d.Idle();
	}
	d.prefs.Set(Opt::TextScale, 1.f); d.aspect = 16.f / 9.f;
	g.barter = -1; d.Frame(); CHECK(!d.Shows("77 silver"));
	// What she was told is on the map, and a click says so.
	g.hearsay.push_back({me + Vec3(20000.f, 0.f, 0.f), 300.f, "a patrol"});
	s.Open(Page::Map); d.Idle(); CHECK(d.Shows("?"));
	g.hearsay.clear(); d.Idle(); CHECK(!d.Shows("?"));
	s.Home(Page::None); d.wants.clear();
}

/** What stands round the middle of the screen, as a set of small cells. */
static std::set<int> Mark(const Desk& d)
{
	std::set<int> o;
	const float cx = 540.f * d.aspect;
	for (const Canvas::Cmd& c : d.s.canvas.cmds) { if (c.kind == Canvas::Kind::Mesh) { for (const auto& v : c.v) { const float x = v.x - cx, y = v.y - 540.f; if (std::fabs(x) < 110.f && std::fabs(y) < 95.f) { o.insert(static_cast<int>(std::floor(x / 5.f)) * 1000 + static_cast<int>(std::floor(y / 5.f))); } } } }
	return o;
}
/** The reticle, the pouch, the stall and the ranged slot. */
static void Shooting(Desk& d)
{
	Rig& r = d.r; Game& g = r.g; Screens& s = d.s;
	g.NewGame(); g.SkipIntro(); g.view = {}; r.Run(0.3f);
	g.prog.called = true;
	const auto Own = [&](Weapon w) { g.prog.Grant(w); g.atShrine = "here"; CHECK(g.Equip(2, w)); g.atShrine.clear(); for (int& n : g.prog.quiver.count) { n = 5; } g.prog.quiver.undone[static_cast<int>(w)] = 0; };
	const auto Aim = [&](Weapon w, float settle)
	{
		r.Teleport(OnLand(300.f, 100.f), 0.f); g.duel.foes.clear(); Own(w);
		Pad p; p.ranged = true; r.Tick(p); p.ranged = false; r.Run(0.3f);
		p.guard = true; for (float t = 0.f; t < 1.f; t += 1.f / 60.f) { g.lens.pitch = 14.f; r.Tick(p); }
		p.light = p.lightHeld = Pulls(GetRanged(w).style); r.Tick(p); p.light = false; for (float t = 0.f; t < settle; t += 1.f / 60.f) { g.lens.pitch = 14.f; r.Tick(p); }
		s.Home(Page::None); d.Idle(4);
		return p;
	};
	// One reticle for each family.
	std::vector<std::pair<Style, std::set<int>>> marks;
	for (int k = 1; k < kStyles; ++k)
	{
		Weapon w = Weapon::Count;
		for (int i = 0; i < kWeapons && w == Weapon::Count; ++i) { if (GetRanged(static_cast<Weapon>(i)).style == static_cast<Style>(k) && !IsTrophy(static_cast<Weapon>(i))) { w = static_cast<Weapon>(i); } }
		if (w == Weapon::Count) { g.prog.AwardBoss(Boss::MuteChoir); w = Weapon::HushBow; }
		Aim(w, 2.4f);
		CHECKM(g.Aiming() && d.Outside(true) == 0, "%s", GetWeapon(w).name);
		marks.push_back({static_cast<Style>(k), Mark(d)});
		const Ammo a = GetRanged(w).ammo;
		CHECKM(d.Shows(GetWeapon(w).name) && (a == Ammo::None ? d.Shows("In hand") : d.Shows("5") && d.Shows(("of " + std::to_string(g.duel.Room(a))).c_str())), "%s: ammunition is not shown", GetWeapon(w).name);
	}
	for (size_t i = 0; i < marks.size(); ++i)
	{
		CHECKM(marks[i].second.size() > 6, "%s has no reticle", StyleName(marks[i].first));
		for (size_t j = i + 1; j < marks.size(); ++j)
		{
			size_t same = 0; for (const int c : marks[i].second) { same += marks[j].second.count(c); }
			const size_t all = marks[i].second.size() + marks[j].second.size() - same;
			CHECKM(same * 10 < all * 7, "%s and %s share a reticle (%zu of %zu cells)", StyleName(marks[i].first), StyleName(marks[j].first), same, all);
		}
	}
	// It says what will happen, and it opens up when she moves.
	Pad p = Aim(Weapon::WatchCrossbow, 1.4f);
	const int id = g.duel.AddFoe(Foe::Watchman, g.stride.pos + YawDir(g.lens.yaw) * 1200.f, 0.f, -1);
	for (int i = 0; i < 40; ++i) { const Fighter* f = g.duel.Find(id); const Vec3 to = f->pos + Vec3(0.f, 0.f, 105.f) - g.lens.eye; g.lens.yaw = DirYaw(to); g.lens.pitch = std::atan2(to.z, Len2D(to)) / kDeg; r.Tick(p); }
	d.Idle(4);
	CHECKM(g.duel.foresight.foe == id && d.Shows(FateText(g.duel.foresight.fate)) && *FateText(g.duel.foresight.fate), "fate %d", static_cast<int>(g.duel.foresight.fate));
	const auto Wide = [&] { float far_ = 0.f; for (const int c : Mark(d)) { const int x = static_cast<int>(std::floor(static_cast<float>(c) / 1000.f + 0.5f)); far_ = std::max(far_, std::fabs(static_cast<float>(x) * 5.f)); } return far_; };
	g.duel.ClearFoes(); for (int i = 0; i < 90; ++i) { r.Tick(p); }
	d.Idle(4); const float still = Wide();
	p.move = YawRight(g.lens.yaw); for (int i = 0; i < 40; ++i) { r.Tick(p); }
	d.Idle(4); const float walks = Wide(); p.move = {};
	CHECKM(walks > still + 4.f, "reticle %.0f px standing, %.0f walking", static_cast<double>(still), static_cast<double>(walks));
	// Empty and unloaded are said in words, and the stages of the reload have names.
	p.light = true; r.Tick(p); p.light = false; for (int i = 0; i < 40; ++i) { r.Tick(p); }
	d.Idle(4); CHECK(d.Shows("4") && d.Shows("to load"));
	p.reload = true; r.Tick(p); p.reload = false; for (int i = 0; i < 10; ++i) { r.Tick(p); }
	d.Idle(4); CHECKM(d.Shows(GetRanged(Weapon::WatchCrossbow).part[0]), "%s", GetRanged(Weapon::WatchCrossbow).part[0]);
	r.Run(3.f);

	// Names, numbers and keys stay apart at every text size, with either set of hints.
	for (const float size : {0.9f, 1.f, 1.3f})
	{
		for (int pad = 0; pad < 2; ++pad)
		{
			d.prefs.Set(Opt::TextScale, size); d.pad = pad == 1;
			for (const Weapon w : {Weapon::StreetShortbow, Weapon::HushBow, Weapon::WatchCrossbow, Weapon::RainBell, Weapon::ShepherdsSling, Weapon::CourierKnives})
			{
				if (w == Weapon::HushBow) { g.prog.AwardBoss(Boss::MuteChoir); }
				Aim(w, 0.5f); g.notes.clear(); d.Idle(3);
				CHECKM(d.Crossed(GetWeapon(w).name) == 0 && d.Outside(true) == 0, "%s, text %.1f, %s", GetWeapon(w).name, static_cast<double>(size), pad ? "gamepad" : "keyboard");
			}
			for (const QuestDef& q : g.quests.defs) { if (q.giver == "gunsmith") { g.prog.quests[q.id].done = true; } }
			for (const Page p : {Page::Keys, Page::Supply}) { g.atStall = p == Page::Supply ? "gunsmith" : ""; s.Home(p); d.Idle(3); CHECKM(d.Crossed("page") == 0, "page %d, text %.1f, %s", static_cast<int>(p), static_cast<double>(size), pad ? "gamepad" : "keyboard"); g.atStall.clear(); s.Home(Page::None); }
		}
	}
	d.prefs.Reset(); d.pad = false; d.wants.clear();

	for (const QuestDef& q : g.quests.defs) { if (q.giver == "gunsmith") { g.prog.quests[q.id].done = true; } }
	// The stall: a bundle costs what it says, and a full pouch or an empty purse buys nothing.
	g.duel.ClearFoes(); Own(Weapon::GateMusket); g.prog.quiver.Of(Ammo::Shot) = 0; g.prog.wardrobe.silver = 40;
	g.atStall = "gunsmith"; s.Home(Page::Supply); d.Idle(4);
	const int n = g.Bundle(Ammo::Shot), price = g.Price(Ammo::Shot);
	CHECK(d.Shows("40 silver") && d.Outside(true) == 0 && n > 0 && price > 0);
	s.Press((std::to_string(n) + " " + GetAmmo(Ammo::Shot).plural).c_str()); d.Idle(3);
	CHECKM(g.prog.quiver.Of(Ammo::Shot) == n && g.prog.wardrobe.silver == 40 - price, "%d shot, %d silver", g.prog.quiver.Of(Ammo::Shot), g.prog.wardrobe.silver);
	g.prog.wardrobe.silver = 0; d.Idle(2);
	s.Press((std::to_string(g.Bundle(Ammo::Shot)) + " " + GetAmmo(Ammo::Shot).plural).c_str()); d.Idle(3);
	CHECK(g.prog.quiver.Of(Ammo::Shot) == n);
	s.Press("Leave"); d.Idle(3);
	CHECK(s.Now() == Page::None && g.atStall.empty() && d.Wanted(Want::Unpause));

	// The weapon page: a list of its own, family, rounds, what it does, where the missing ones are, and the third slot.
	g.NewGame(); g.SkipIntro(); g.view = {}; r.Run(0.3f);
	Own(Weapon::YewLongbow); g.prog.Grant(Weapon::StreetShortbow); g.atShrine = "here";
	s.Open(Page::System); d.Idle(3); s.Open(Page::Trophies); d.Idle(3); s.Press("Ranged weapons"); d.Idle(3);
	CHECK(d.Shows("Yew Longbow") && d.Shows("Street Shortbow") && !d.Shows("Toll Glaive") && d.Shows("All weapons"));
	s.Press("Street Shortbow"); d.Idle(3);
	CHECK(d.Shows("Shortbow") && d.Shows("Arrows, 5 of") && d.Shows(GetWeapon(Weapon::StreetShortbow).text) && d.Shows("Mastery"));
	s.Press("Ranged slot"); d.Idle(3);
	CHECKM(g.prog.ranged == Weapon::StreetShortbow && g.duel.hero.ranged == Weapon::StreetShortbow, "%s", "the button does not fill the third slot");
	s.Press("Road Carbine"); d.Idle(3);
	CHECK(d.Shows("Where") && d.Shows("Caravan escort") && d.Shows("Black Crucible") && !d.Shows("Mastery") && d.Outside(true) == 0);
	s.Press("All weapons"); d.Idle(3); CHECK(d.Shows("Toll Glaive") || d.Shows("The Bellkeeper"));
	g.atShrine.clear(); s.Home(Page::None);
}

/** Under and over a guardian's bar: his name, what has just been said, and the word for what his own rule is doing. None of it lies on a bar. */
static void Guardian(Desk& d)
{
	Game& g = d.r.g;
	g.NewGame(); g.SkipIntro(); g.choosing = false; d.s.Home(Page::None);
	for (const float size : {1.f, 1.3f})
	{
		d.prefs.Set(Opt::TextScale, size);
		for (int b = 0; b < kBosses; ++b)
		{
			g.duel.StartBoss(static_cast<Boss>(b), g.stride.pos + Vec3(900.f, 0.f, 0.f), 180.f, {}, 2400.f, false);
			g.duel.boss.line = "Strike the foot he stands on";
			for (int mode = 0; mode < 4; ++mode)
			{
				g.duel.boss.lineT = 3.f; g.duel.delta.mode = mode; g.duel.delta.lit = 1; g.duel.delta.passes = 3; g.duel.delta.cut = 1; g.duel.delta.tide = 0.6f;
				d.Idle(2);
				int on = 0, words = 0;
				for (const Canvas::Cmd& t : d.s.canvas.cmds)
				{
					const float tw = d.ruler.Width(t.text, t.size, t.face), x0 = t.align == Align::Left ? t.x : (t.align == Align::Right ? t.x - tw : t.x - tw * 0.5f);
					if (t.kind != Canvas::Kind::Text || t.y < 740.f || t.y > 960.f || x0 < 440.f || x0 + tw > 1480.f) { continue; }
					++words;
					// Letters hang a fifth of their size below the line, and what is lower than a tray is a bar.
					for (const Canvas::Cmd& m : d.s.canvas.cmds)
					{
						for (size_t k = 0; k + 5 < m.i.size(); k += 3)
						{
							// Boxes only: two triangles over four corners in a row.
							const uint32_t q = m.i[k];
							if (m.i[k + 1] != q + 1 || m.i[k + 2] != q + 2 || m.i[k + 3] != q || m.i[k + 4] != q + 2 || m.i[k + 5] != q + 3) { continue; }
							const UiVertex &a = m.v[q], &z = m.v[q + 2];
							on += z.x - a.x > 60.f && z.y > a.y && z.y - a.y < 30.f && a.x < x0 + tw && z.x > x0 && a.y < t.y + t.size * 1.16f && z.y > t.y + t.size * 0.2f;
						}
					}
				}
				CHECKM(words >= 3 && on == 0, "%s, text %.1f, state %d: %d of %d pieces of text lie on a bar", GetBoss(static_cast<Boss>(b)).name, static_cast<double>(size), mode, on, words);
			}
			g.duel.EndBoss(); g.duel.ClearFoes(-1);
		}
	}
	d.prefs.Reset();
}

/** The elements on screen: the page about each, the line under the wheel, a mark close by, and a field trial. */
static void Powers(Desk& d)
{
	Screens& s = d.s; Rig& r = d.r; Game& g = r.g;
	g.NewGame(); r.Run(7.f); g.notes.clear();
	g.prog.elements = 1u; g.TakeElement(Element::Lightning);
	s.Open(Page::Arts); d.Idle();
	for (int e = 0; e < kElements; ++e)
	{
		const ElementDef& k = GetElement(static_cast<Element>(e));
		d.Click(780.f + 131.25f * (static_cast<float>(e) + 0.45f), 814.f); d.Idle();
		CHECKM(d.Shows(k.cast) && d.Shows(k.other) && d.Shows("0 of 10 fights") && d.Shows("On the blade") && d.Shows("In the world"), "page about %s", k.name);
		CHECKM(d.Shows("still sleeps") == (e != 0), "%s", k.name);
	}
	// Large text and other shapes keep the panel on the page, whatever stands in it.
	g.prog.elements = 0xffu;
	for (const float a : {16.f / 9.f, 16.f / 10.f, 21.f / 9.f}) { for (const float size : {1.f, 1.3f}) { d.aspect = a; d.prefs.Set(Opt::TextScale, size); for (int e = 0; e < kElements; ++e) { s.ShowElement(static_cast<Element>(e)); d.Idle(); CHECK(d.Outside(true) == 0); } } }
	// Nor may the last lines run under the buttons, or the doors move when another one is chosen.
	for (const float a : {16.f / 9.f, 16.f / 10.f, 21.f / 9.f})
	{
		for (const float size : {0.9f, 1.f, 1.15f, 1.3f})
		{
			d.aspect = a; d.prefs.Set(Opt::TextScale, size);
			float door = -1.f;
			for (int e = 0; e < kElements; ++e)
			{
				s.ShowElement(static_cast<Element>(e)); d.Idle();
				const int over = d.Over(g.prog.element == static_cast<Element>(e) ? "In hand" : "Take in hand"), far_ = d.Over("Show the field stone");
				CHECKM(over == 0 && far_ <= 0, "%s, aspect %.2f, text %.2f: %d and %d lines on the buttons", GetElement(static_cast<Element>(e)).name, static_cast<double>(a), static_cast<double>(size), over, far_);
				for (const Canvas::Cmd& c : s.canvas.cmds) { if (c.kind == Canvas::Kind::Text && c.text == "Elements") { CHECK((door < 0.f || std::fabs(door - c.y) < 0.5f) && c.y < 885.f); door = c.y; } }
			}
			CHECK(size > 1.f || std::fabs(door - 722.f) < 1.f || a < 1.7f);
		}
	}
	d.aspect = 16.f / 9.f; d.prefs.Reset();
	s.ShowElement(Element::Fire); d.Idle(); s.Press("Take in hand"); d.Idle(); CHECK(g.prog.element == Element::Fire && d.Shows("in hand"));
	s.Press("Show the field stone"); d.Idle(); CHECK(s.Now() == Page::Map && d.Shows("Trial of the three bowls"));
	s.Home(Page::None); d.Idle();
	// Under the wheel: what the second form still wants, and then how it is cast.
	Pad hold; hold.wheel = 1;
	const auto Dial = [&] { for (int i = 0; i < 20; ++i) { r.Tick(hold); d.Frame(); } };
	Dial(); CHECK(d.Shows("Ember Road sleeps: 0 of 10 fights and its field trial"));
	g.prog.used[1] = 10; Dial(); CHECK(d.Shows("Ember Road sleeps: its field trial"));
	g.prog.trials.insert("field-fire"); Dial(); CHECK(d.Shows("Ember Road: hold guard while casting (") && !d.Shows("LB and RT"));
	d.pad = true; Dial(); CHECK(d.Shows("(LB and RT, then A)")); d.pad = false;
	r.Run(0.3f); d.Idle(); CHECK(!d.Shows("Ember Road:"));
	// Near a bronze head: its name, the element, and how to choose it. Nothing of it once it has turned.
	const auto Near = [&](const char* id) { for (const WorkMark& m : r.world.marks) { if (m.id == id) { const Vec3 at = m.pos + YawDir(m.yaw) * 420.f; r.Teleport({at.x, at.y, World::Height(at.x, at.y)}, m.yaw + 180.f); g.duel.ClearFoes(-1); g.notes.clear(); r.Run(0.5f); d.Idle(); return m.name; } } return std::string("?"); };
	const std::string head = Near("switch-toll");
	CHECK(d.Shows((head + ": Lightning. Hold ").c_str())); g.TakeElement(Element::Lightning); d.Idle(); CHECK(d.Shows((head + ": Lightning").c_str()) && !d.Shows("to choose it"));
	g.prog.elements = 2u; d.Idle(); CHECK(d.Shows("still asleep")); g.prog.elements = 0xffu;
	g.prog.marks.insert("switch-toll"); { std::string err; CHECK(g.LoadGame(g.SaveText(), "", err)); } r.Run(0.3f); d.Idle(); CHECK(!d.Shows((head + ":").c_str()));
	// A field trial shows its clock and how many are awake.
	CHECK(r.Touch("field-lightning", Verb::Trial)); r.Run(0.5f); d.Idle(); CHECKM(d.Shows("0:59") && d.Shows("Trial of the bronze heads"), "no clock");
	CHECK(d.Outside(true) == 0);
	r.Run(61.f); d.Idle(); CHECK(!g.trial.On() && !d.Shows("0:")); // only the stone's own prompt is left
}

int main()
{
	Desk d;
	Menus(d); StoryPages(d); FullJournal(d); Collection(d); d.r.g.NewGame(); d.r.g.SkipIntro(); for (int i = 0; i < 9; ++i) { d.r.g.prog.AwardBoss(static_cast<Boss>(i)); } SkillMap(d); Counts(d); WorldMap(d); Settings(d); Hands_(d); Guardian(d); Show(d); Shooting(d); OtherSave(d); Road(d); Powers(d);
	for (const std::string& id : d.sounds) { bool found = false; for (const SoundDef& s : Sounds()) { found = found || id == s.id; } CHECKM(found, "no sound called %s", id.c_str()); }
	return Done("screens");
}
