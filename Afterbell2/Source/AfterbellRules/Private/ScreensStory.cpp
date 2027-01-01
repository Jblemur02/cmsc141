#include "ab/Screens.h"
#include "ScreenInk.h"
#include <cstdio>
#include <algorithm>

// Pages about the story: the Ferryman's offer, a decision that cannot be taken back, and the journal.
namespace ab
{
void Screens::ChoicePage(Game& g)
{
	canvas.Box(0.f, 0.f, w, 1080.f, kNight.Dim(0.86f));
	if (!g.asking.choice.empty()) { DoubtPage(g); }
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

	// The main story first, then the land he is in, then the others in their order. Or one kind after the other: stories, notices, commissions, boxes, marks, trials.
	// Every group folds, and inside it what is done has a fold of its own. With a full journal only what matters here and now stands open.
	enum class Kind { Head, Quest, Part, Fold };
	struct Row { Kind kind; const QuestDef* quest; int fold; int open, done; };
	constexpr int kStories = 16, kGroups = 23;
	static const char* const sorts[kGroups - kStories] = {"Stories of the regions", "Side stories", "Notices", "Commissions", "Hidden things", "Marksmen", "Trials"};
	static const char* const tags[kGroups - kStories] = {"Story", "", "Notice", "Commission", "Hidden", "Marksman", "Trial"};
	const auto Sort = [&](const QuestDef& d)
	{
		const SourceDef* from = g.quests.SourceOf(d.id);
		if (!from) { return kStories + (d.kind == QuestKind::Deed ? 0 : 1); }
		return kStories + (from->kind == Found::Hunt ? 2 : from->kind == Found::Commission ? 3 : from->kind == Found::Cache ? 4 : from->kind == Found::Marksman ? 5 : 6);
	};
	std::vector<std::vector<const QuestDef*>> open(kGroups), done(kGroups);
	int much = 0;
	int tracked = -1;
	for (const QuestDef& d : g.quests.defs)
	{
		if (!g.quests.State(d.id)) { continue; }
		const bool over = g.quests.Done(d.id);
		if (!d.part.empty() && !over) { continue; }
		const int fold = d.kind == QuestKind::Main ? 0 : byKind ? Sort(d) : 1 + static_cast<int>(d.region);
		(over ? done : open)[static_cast<size_t>(fold)].push_back(&d);
		much += over ? 0 : 1;
		if (d.id == g.prog.tracked) { tracked = fold; }
	}
	const int here = 1 + static_cast<int>(World::RegionAt(g.stride.pos));
	const int led = tracked > 0 ? tracked : here;    // with a full book only one land besides the main story: the one he follows something in, or else the one he is in
	const auto IsOpen = [&](int fold) { const bool first = much <= 24 || fold == 0 || fold == led; return first != (((folds >> fold) & 1u) != 0u); };
	std::vector<Row> rows;
	const auto Group = [&](int fold)
	{
		std::vector<const QuestDef*>& now = open[static_cast<size_t>(fold)];
		const std::vector<const QuestDef*>& over = done[static_cast<size_t>(fold)];
		if (now.empty() && over.empty()) { return; }
		std::stable_sort(now.begin(), now.end(), [&](const QuestDef* x, const QuestDef* y) { return byKind ? x->region < y->region : Sort(*x) < Sort(*y); });
		rows.push_back({Kind::Head, nullptr, fold, static_cast<int>(now.size()), static_cast<int>(over.size())});
		if (!IsOpen(fold)) { return; }
		for (const QuestDef* d : now)
		{
			rows.push_back({Kind::Quest, d, fold, 0, 0});
			for (const QuestDef& part : g.quests.defs) { if (part.part == d->id && g.quests.Active(part.id)) { rows.push_back({Kind::Part, &part, fold, 0, 0}); } }
		}
		if (over.empty()) { return; }
		rows.push_back({Kind::Fold, nullptr, fold, 0, static_cast<int>(over.size())});
		if ((folds >> (32 + fold)) & 1u) { for (const QuestDef* d : over) { rows.push_back({Kind::Quest, d, fold, 0, 0}); } }
	};
	Group(0);
	if (!byKind) { Group(here); }
	for (int i = 1; i < kGroups; ++i) { if (byKind || i != here) { Group(i); } }
	if (rows.empty()) { canvas.Text(90.f, 150.f, 27.f, "No quests yet.", kDim); return; }

	const int n = static_cast<int>(rows.size());
	const auto Tall = [&](int i) { return rows[static_cast<size_t>(i)].kind == Kind::Head || rows[static_cast<size_t>(i)].kind == Kind::Fold ? 50.f : 58.f; };
	if (focus < 0)
	{
		// The page opens at what he follows, or else at the first quest there is.
		pick = -1;
		for (int i = 0; i < n; ++i) { const Row& r = rows[static_cast<size_t>(i)]; if (r.quest && (r.quest->id == g.prog.tracked || pick < 0)) { pick = i; } }
		pick = std::max(pick, 0); focus = 100 + pick;
	}
	pick = std::clamp(pick, 0, n - 1);
	if (in->wheel != 0.f) { pick = std::clamp(pick + (in->wheel > 0.f ? -1 : 1), 0, n - 1); focus = 100 + pick; }
	// The rows above and below the one in hand are always in sight, so that the keys can get there.
	const float top = 164.f, foot = 990.f;
	const auto Reaches = [&](int from, int to) { float y = top; for (int i = from; i <= to; ++i) { y += Tall(i); } return y <= foot; };
	const int above = std::max(0, pick - 1), below = std::min(n - 1, pick + 1);
	scroll = std::clamp(scroll, 0, above);
	while (scroll < above && !Reaches(scroll, below)) { ++scroll; }
	while (scroll > 0 && Reaches(scroll - 1, n - 1)) { --scroll; }
	const float lw = std::min(640.f, w * 0.38f);
	const auto Named = [&](int fold) { return std::string(fold == 0 ? "The Last Ferry" : fold < kStories ? GetRegion(static_cast<Region>(fold - 1)).name : sorts[fold - kStories]); };
	float y = top;
	for (int i = scroll; i < n && y + Tall(i) <= foot; ++i)
	{
		const Row& r = rows[static_cast<size_t>(i)];
		const float h = Tall(i);
		if (r.kind == Kind::Head)
		{
			std::string count = r.open ? std::to_string(r.open) + " open" : std::string();
			if (r.done) { count += (count.empty() ? "" : ", ") + std::to_string(r.done) + " done"; }
			if (Button(100 + i, 90.f, y, lw, h - 8.f, Named(r.fold), count, IsOpen(r.fold))) { folds ^= 1ull << r.fold; pick = i; return; }
		}
		else if (r.kind == Kind::Fold)
		{
			const bool shown = ((folds >> (32 + r.fold)) & 1u) != 0u;
			if (Button(100 + i, 114.f, y, lw - 24.f, h - 8.f, shown ? "Hide what is done" : std::to_string(r.done) + " done", shown ? "" : "Show", pick == i)) { folds ^= 1ull << (32 + r.fold); pick = i; return; }
		}
		else
		{
			const QuestDef& d = *r.quest;
			const float in_ = r.kind == Kind::Part ? 58.f : 24.f;
			int now = 0, of = 0;
			g.quests.Chapter(d.id, now, of);
			const std::string side = g.quests.Done(d.id) ? "Done" : g.prog.tracked == d.id ? "Tracked" : of > 1 ? std::to_string(now) + " of " + std::to_string(of) : byKind && r.fold ? std::string(GetRegion(d.region).name) : r.fold ? std::string(tags[Sort(d) - kStories]) : std::string();
			if (Button(100 + i, 90.f + in_, y, lw - in_, h - 6.f, d.name, side, pick == i)) { pick = i; }
		}
		if (focus == 100 + i) { pick = i; }
		y += h;
	}
	if (Button(22, 90.f, 106.f, lw, 46.f, byKind ? "Sort by region" : "Sort by kind", std::to_string(much) + " open")) { byKind = !byKind; Fresh(); return; }
	const Row& at = rows[static_cast<size_t>(pick)];
	const float x = 90.f + lw + 40.f, pw = w - x - 90.f;
	Panel(x, 130.f, pw, 860.f, 0.75f);
	if (at.kind != Kind::Quest && at.kind != Kind::Part)
	{
		const float under = 166.f + canvas.Para(x + 40.f, 156.f, pw - 80.f, 40.f, Named(at.fold), kPaper, Face::Title);
		canvas.Para(x + 40.f, under, pw - 80.f, 26.f, at.kind == Kind::Head ? IsOpen(at.fold) ? "Choose it to fold it away." : "Choose it to see what is in it." : "What you have done here, and what came of it.", kDim);
		return;
	}
	const QuestDef& d = *at.quest;
	const Thing* giver = d.giver.empty() ? nullptr : g.world->FindThing(d.giver);
	if (giver && giver->kind != ThingKind::Resident) { giver = nullptr; }
	float ty = 156.f;
	ty += canvas.Para(x + 40.f, ty, pw - 80.f, 40.f, d.name, kPaper, Face::Title) + 4.f;
	static const char* const kinds[kGroups - kStories] = {"Story of the region", "Side story", "Notice", "Commission", "Something hidden", "Marksman's course", "Trial"};
	ty += canvas.Para(x + 40.f, ty, pw - 80.f, 23.f, std::string(d.kind == QuestKind::Main ? "Main story" : kinds[Sort(d) - kStories]) + ", " + GetRegion(d.region).name + (giver ? ". From " + g.quests.Name(*giver) : std::string()) + (d.gift != Weapon::Count ? std::string(". It pays with ") + GetWeapon(d.gift).name : std::string()), kBronze) + 14.f;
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
