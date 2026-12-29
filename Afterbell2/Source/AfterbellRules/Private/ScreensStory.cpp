#include "ab/Screens.h"
#include "ScreenInk.h"
#include <cstdio>

// Pages about the story: the Ferryman's offer, a decision that cannot be taken back, a stall, and the journal.
namespace ab
{
void Screens::ChoicePage(Game& g)
{
	canvas.Box(0.f, 0.f, w, 1080.f, kNight.Dim(0.86f));
	if (!g.asking.choice.empty()) { DoubtPage(g); }
	else if (!g.stall.empty()) { StallPage(g); }
	else if (g.choosing) { OfferPage(g); }
	else { Home(Page::None); wants.push_back({Want::Unpause, 0}); }
}

void Screens::OfferPage(Game& g)
{
	// He may only say her name to somebody who has read it.
	const bool known = g.prog.notes.count("note-manifest") > 0;
	const std::string her = known ? "Rika" : "Your sister";
	canvas.Text(w * 0.5f, 110.f, 58.f, "The Ferryman's offer", kPaper, Align::Centre, Face::Title);
	canvas.Para(w * 0.5f - 620.f, 200.f, 1240.f, 28.f, her + " steps ashore, and the city pays with everything it remembers of the two of you. The world stays open whichever you choose. What you change in Crownreach stays changed.", kDim, Face::Body, Align::Centre);
	const float cw = std::min(620.f, w * 0.5f - 60.f), x0 = w * 0.5f - cw - 30.f, x1 = w * 0.5f + 30.f;
	const auto card = [&](int id, float x, const char* title, const std::string& text, const char* label)
	{
		Panel(x, 380.f, cw, 420.f, 0.95f);
		canvas.Text(x + 40.f, 416.f, 40.f, title, kPaper, Align::Left, Face::Title);
		canvas.Para(x + 40.f, 484.f, cw - 80.f, 26.f, text, kDim);
		return Button(id, x + 40.f, 706.f, cw - 80.f, 66.f, label);
	};
	if (card(1, x0, "Let the ferry go", her + (known ? " stays aboard. Crownreach keeps her name, and every face and story it holds of the two of you." : " stays aboard. Crownreach keeps every name, face and story it holds of the two of you."), "Keep the memories"))
	{ ask = {"Let her go?", "The ferry leaves without you. This cannot be taken back.", "Let her go", [this, &g] { g.Choose(Ending::KeepMemories); Home(Page::None); wants.push_back({Want::Unpause, 0}); }}; Fresh(); return; }
	if (card(2, x1, "Take her hand", her + " steps ashore. No one in the city will know her, or you. Shops, doors and greetings will show it.", "Bring her back"))
	{ ask = {"Bring her back?", "The city forgets you both. This cannot be taken back.", "Bring her back", [this, &g] { g.Choose(Ending::TakeSister); Home(Page::None); wants.push_back({Want::Unpause, 0}); }}; Fresh(); return; }
	if (Button(3, w * 0.5f - 200.f, 860.f, 400.f, 58.f, "Not yet") || back) { g.Later(); Home(Page::None); wants.push_back({Want::Unpause, 0}); }
}

/** Both sides of a decision, and one last question about the side he is standing on. */
void Screens::DoubtPage(Game& g)
{
	const ChoiceDef* c = g.quests.Choice(g.asking.choice);
	const auto Leave = [&](bool yes) { g.Answer(yes); Home(Page::None); wants.push_back({Want::Unpause, 0}); };
	if (!c) { Leave(false); return; }
	const int side = g.asking.side;
	canvas.Text(w * 0.5f, 96.f, 54.f, c->title, kPaper, Align::Centre, Face::Title);
	const float qw = std::min(1240.f, w - 160.f);
	canvas.Para(w * 0.5f - qw * 0.5f, 180.f, qw, 27.f, c->question, kDim, Face::Body, Align::Centre);
	const float cw = std::min(640.f, w * 0.5f - 60.f);
	for (int i = 0; i < 2; ++i)
	{
		// The one he is about to do is on the left where he reads first, and the other stays in sight.
		const ChoiceSide& s = c->side[i ? 1 - side : side];
		const float x = i ? w * 0.5f + 25.f : w * 0.5f - cw - 25.f;
		Panel(x, 380.f, cw, 330.f, i ? 0.6f : 0.95f);
		if (!i) { canvas.Box(x, 380.f, 5.f, 330.f, kTeal); }
		canvas.Text(x + 36.f, 398.f, 22.f, i ? "The other way" : "You are about to", i ? kFaint : kBronze);
		const float y = 432.f + canvas.Para(x + 36.f, 432.f, cw - 72.f, 31.f, s.act, i ? kDim : kPaper, Face::Bold) + 12.f;
		canvas.Para(x + 36.f, y, cw - 72.f, 25.f, s.text, i ? kFaint : kDim);
	}
	canvas.Text(w * 0.5f, 738.f, 26.f, "This cannot be taken back.", kBronze, Align::Centre);
	if (Button(2, w * 0.5f - 200.f, 884.f, 400.f, 58.f, "Not yet") || back) { Leave(false); return; }
	const float bw = std::min(900.f, w - 160.f);
	if (Button(1, w * 0.5f - bw * 0.5f, 800.f, bw, 66.f, c->side[side].act)) { Leave(true); }
}

/** What a stall has on its cloth. Gear has a page of its own at the smiths. */
void Screens::StallPage(Game& g)
{
	const Thing* t = g.world->FindThing(g.stall);
	const std::vector<StallGood> goods = g.Goods();
	const auto Leave = [&] { g.stall.clear(); Home(Page::None); wants.push_back({Want::Unpause, 0}); };
	if (!t || goods.empty()) { Leave(); return; }
	const float pw = std::min(1000.f, w - 160.f), x = w * 0.5f - pw * 0.5f;
	canvas.Text(w * 0.5f, 110.f, 54.f, g.quests.Name(*t), kPaper, Align::Centre, Face::Title);
	canvas.Text(w * 0.5f, 190.f, 28.f, std::to_string(g.prog.wardrobe.silver) + " silver", kBronze, Align::Centre);
	for (size_t i = 0; i < goods.size() && i < 8; ++i)
	{
		const bool dear = g.prog.wardrobe.silver < goods[i].price;
		if (Button(10 + static_cast<int>(i), x, 270.f + 72.f * static_cast<float>(i), pw, 62.f, goods[i].name, std::to_string(goods[i].price) + " silver", false, dear)) { g.BuyGood(i); }
	}
	if (Button(1, w * 0.5f - 200.f, 884.f, 400.f, 58.f, "Leave") || back) { Leave(); }
}

// --- Journal --------------------------------------------------------------------------------------------------------

/** What there is to say about a quest, from its first chapter to what changed, without the first `skip` things that are behind him. Returns the height, and only draws when asked to. */
float Screens::QuestText(const Game& g, const QuestDef& d, float x, float y0, float pw, int skip, bool draw)
{
	float y = y0;
	const float size = 25.f, line = size * canvas.textScale * 1.32f;
	const auto Say = [&](const std::string& text, const Ink& c, float in_, Face f = Face::Body) { const float h = static_cast<float>(canvas.Wrap(text, pw - in_, size, f).size()) * line; if (draw) { canvas.Para(x + in_, y, pw - in_, size, text, c, f); } y += h; };
	const auto Mark = [&](bool past) { if (draw) { canvas.Ring(x + 14.f, y + line * 0.45f, 9.f, 2.5f, past ? kTeal : kBronze); if (past) { canvas.Disc(x + 14.f, y + line * 0.45f, 5.f, kTeal); } } };
	const QuestSave* s = g.quests.State(d.id);
	const bool done = g.quests.Done(d.id);
	const int at = !s ? -1 : done ? static_cast<int>(d.steps.size()) : s->step, last = std::min(at, static_cast<int>(d.steps.size()) - 1);
	int chapters = 0, reached = 0, past = 0;
	const auto Left = [&] { return past++ < skip; };
	const char* name = g.quests.Chapter(d.id, reached, chapters);
	if (chapters > 1 && name)
	{
		// A long story shows its chapters. Those behind him take one line each, and only the present one shows its steps.
		int n = 0;
		for (int i = 0; i <= last; ++i)
		{
			if (*d.steps[static_cast<size_t>(i)].chapter) { ++n; if ((n < reached || done) && !Left()) { Mark(true); Say(d.steps[static_cast<size_t>(i)].chapter, kFaint, 40.f); y += 6.f; } }
			if (n < reached || done) { continue; }
			if (*d.steps[static_cast<size_t>(i)].chapter) { char head[96]; std::snprintf(head, sizeof(head), "Chapter %d of %d: %s", reached, chapters, d.steps[static_cast<size_t>(i)].chapter); y += 6.f; Say(head, kBronze, 0.f, Face::Bold); y += 6.f; }
			if (i < at && Left()) { continue; }
			Mark(i < at); Say(i < at ? std::string(d.steps[static_cast<size_t>(i)].text) : g.quests.Line(d.id), i < at ? kFaint : kPaper, 40.f); y += 8.f;
		}
	}
	else
	{
		for (int i = 0; i <= last; ++i) { if (i < at && Left()) { continue; } Mark(i < at); Say(i < at ? std::string(d.steps[static_cast<size_t>(i)].text) : g.quests.Line(d.id), i < at ? kFaint : kPaper, 40.f); y += 8.f; }
	}
	// Small quests that belong to the present step.
	if (const QuestStep* now = g.quests.Current(d.id); now && now->goal == Goal::Parts)
	{
		for (const std::string& id : now->targets) { const QuestDef* part = g.quests.Def(id); if (!part) { continue; } if (draw) { canvas.Box(x + 46.f, y + line * 0.4f, 8.f, 8.f, g.quests.Done(id) ? kTeal : kBronze); } Say(g.quests.Done(id) ? part->name + ": done" : g.quests.Line(id), g.quests.Done(id) ? kFaint : kDim, 70.f); y += 4.f; }
	}
	for (const ChoiceDef& c : g.quests.choices)
	{
		const ChoiceSide* side = c.quest == d.id ? c.Side(g.quests.Chosen(c.id)) : nullptr;
		if (side) { y += 10.f; Say("What you chose", kBronze, 0.f, Face::Bold); y += 2.f; Say(side->act + ". " + side->text, kDim, 0.f); }
	}
	if (done && !d.change.empty()) { y += 10.f; Say("What changed", kBronze, 0.f, Face::Bold); y += 2.f; Say(d.change, kDim, 0.f); }
	return y - y0;
}

void Screens::JournalPage(Game& g)
{
	Back0();
	if (Tabs()) { return; }

	// The main story first, then the land he is in, then the others in their order. What is open stands above, what is done is folded away.
	enum class Kind { Head, Quest, Part, Fold };
	struct Row { Kind kind; const QuestDef* quest; int region; int count; };
	std::vector<Row> rows;
	const auto Known = [&](const QuestDef& d) { return g.quests.State(d.id) != nullptr; };
	const auto Put = [&](const QuestDef& d)
	{
		rows.push_back({Kind::Quest, &d, 0, 0});
		for (const QuestDef& p : g.quests.defs) { if (p.part == d.id && g.quests.Active(p.id)) { rows.push_back({Kind::Part, &p, 0, 0}); } }
	};
	const auto Group = [&](int region, bool main)
	{
		std::vector<const QuestDef*> open, done;
		for (const QuestDef& d : g.quests.defs)
		{
			if ((d.kind == QuestKind::Main) != main || (!main && static_cast<int>(d.region) != region) || !Known(d)) { continue; }
			if (!d.part.empty() && !g.quests.Done(d.id)) { continue; }
			(g.quests.Done(d.id) ? done : open).push_back(&d);
		}
		if (open.empty() && done.empty()) { return; }
		rows.push_back({Kind::Head, nullptr, main ? -1 : region, static_cast<int>(open.size())});
		for (const QuestDef* d : open) { Put(*d); }
		if (done.empty()) { return; }
		const int bit = main ? kRegions : region;
		rows.push_back({Kind::Fold, nullptr, bit, static_cast<int>(done.size())});
		if ((unfolded >> bit) & 1u) { for (const QuestDef* d : done) { rows.push_back({Kind::Quest, d, 0, 0}); } }
	};
	const int here = static_cast<int>(World::RegionAt(g.stride.pos));
	Group(0, true);
	Group(here, false);
	for (int r = 0; r < kRegions; ++r) { if (r != here) { Group(r, false); } }
	if (rows.empty()) { canvas.Text(90.f, 150.f, 27.f, "No quests yet.", kDim); return; }

	const int n = static_cast<int>(rows.size());
	const auto Tall = [&](int i) { return rows[static_cast<size_t>(i)].kind == Kind::Head ? 50.f : rows[static_cast<size_t>(i)].kind == Kind::Fold ? 50.f : 58.f; };
	const auto Next = [&](int from, int step) { int i = from + step; while (i >= 0 && i < n && rows[static_cast<size_t>(i)].kind == Kind::Head) { i += step; } return i >= 0 && i < n ? i : from; };
	pick = std::clamp(pick, 0, n - 1);
	if (rows[static_cast<size_t>(pick)].kind == Kind::Head) { pick = Next(pick, 1); }
	if (in->wheel != 0.f) { pick = Next(pick, in->wheel > 0.f ? -1 : 1); focus = 100 + pick; }
	// The rows above and below the one in hand are always in sight, so that the keys can get there.
	const float top = 130.f, foot = 990.f;
	const auto Reaches = [&](int from, int to) { float y = top; for (int i = from; i <= to; ++i) { y += Tall(i); } return y <= foot; };
	const int above = std::max(0, Next(pick, -1) - 1), below = Next(pick, 1);
	scroll = std::clamp(scroll, 0, std::min(above, n - 1));
	while (scroll < above && !Reaches(scroll, below)) { ++scroll; }
	while (scroll > 0 && Reaches(scroll - 1, n - 1)) { --scroll; }
	const float lw = std::min(640.f, w * 0.38f);
	float y = top;
	for (int i = scroll; i < n && y + Tall(i) <= foot; ++i)
	{
		const Row& r = rows[static_cast<size_t>(i)];
		const float h = Tall(i);
		if (r.kind == Kind::Head)
		{
			canvas.Text(90.f, y + 12.f, 23.f, r.region < 0 ? "The Last Ferry" : GetRegion(static_cast<Region>(r.region)).name, kBronze, Align::Left, Face::Bold);
			if (r.count) { canvas.Text(90.f + lw, y + 12.f, 22.f, std::to_string(r.count) + " open", kFaint, Align::Right); }
		}
		else if (r.kind == Kind::Fold)
		{
			const bool open = ((unfolded >> r.region) & 1u) != 0u;
			char label[48]; std::snprintf(label, sizeof(label), open ? "Hide what is done" : "%d done", r.count);
			if (Button(100 + i, 114.f, y, lw - 24.f, h - 8.f, label, open ? "" : "Show", pick == i)) { unfolded ^= 1u << r.region; pick = i; return; }
			if (focus == 100 + i) { pick = i; }
		}
		else
		{
			const QuestDef& d = *r.quest;
			const float in_ = r.kind == Kind::Part ? 34.f : 0.f;
			int now = 0, of = 0;
			g.quests.Chapter(d.id, now, of);
			const std::string side = g.quests.Done(d.id) ? "Done" : g.prog.tracked == d.id ? "Tracked" : of > 1 ? std::to_string(now) + " of " + std::to_string(of) : std::string();
			if (Button(100 + i, 90.f + in_, y, lw - in_, h - 6.f, d.name, side, pick == i)) { pick = i; }
			if (focus == 100 + i) { pick = i; }
		}
		y += h;
	}
	const Row& at = rows[static_cast<size_t>(pick)];
	const float x = 90.f + lw + 40.f, pw = w - x - 90.f;
	Panel(x, 130.f, pw, 860.f, 0.75f);
	if (at.kind != Kind::Quest && at.kind != Kind::Part) { canvas.Para(x + 40.f, 166.f, pw - 80.f, 26.f, "What you have done here, and what came of it.", kDim); return; }
	const QuestDef& d = *at.quest;
	const Thing* giver = d.giver.empty() ? nullptr : g.world->FindThing(d.giver);
	float ty = 156.f;
	ty += canvas.Para(x + 40.f, ty, pw - 80.f, 40.f, d.name, kPaper, Face::Title) + 4.f;
	const char* const kinds[] = {"Main story", "Story of the region", "Side story"};
	ty += canvas.Para(x + 40.f, ty, pw - 80.f, 23.f, std::string(kinds[static_cast<int>(d.kind)]) + ", " + GetRegion(d.region).name + (giver ? ". From " + g.quests.Name(*giver) : std::string()), kBronze) + 14.f;
	// When it is too long for the page, what is furthest behind goes first.
	const float room = (g.quests.Done(d.id) ? 975.f : 895.f) - ty;
	int skip = 0; while (skip < 24 && QuestText(g, d, x + 40.f, ty, pw - 80.f, skip, false) > room) { ++skip; }
	QuestText(g, d, x + 40.f, ty, pw - 80.f, skip, true);
	if (g.quests.Done(d.id)) { return; }
	const bool on = g.prog.tracked == d.id;
	const float bw = std::min(260.f, (pw - 100.f) * 0.5f);
	if (Button(20, x + 40.f, 910.f, bw, 56.f, on ? "Stop tracking" : "Track", {}, on)) { g.prog.tracked = on ? std::string() : d.id; g.wantSave = true; }
	const std::vector<Vec3> marks = g.quests.Markers(d.id);
	if (!marks.empty() && Button(21, x + 60.f + bw, 910.f, bw, 56.f, "Show on map")) { const Vec3 p = marks[0]; Open(Page::Map); mapX = p.x / kM; mapY = p.y / kM; mapZoom = 0.8f; return; }
}
} // namespace ab
