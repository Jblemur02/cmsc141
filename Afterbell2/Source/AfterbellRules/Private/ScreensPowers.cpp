// The elements on screen: the second forms in the wheel, what stands near that would answer, and the pages about each.
#include "ab/Screens.h"
#include "ScreenInk.h"
#include <cstdio>

namespace ab
{
namespace
{
std::string Num(int n) { return std::to_string(n); }
struct Lore { const char *blade, *cut, *deep, *world; };
/** In the order of Element. */
const Lore kLore[kElements] = {
	{"Six seconds of cuts that bite deeper.", "On a wet foe the current leaps once more.", "One more foe in every leap.", "Bronze heads drink it: gates, lifts and hoists hang on them."},
	{"Six seconds of cuts that burn.", "A burning foe bursts and throws the others back.", "A wider crescent and a longer burn.", "Lights a cold bowl. Clears creepers tied in red."},
	{"Six seconds of cuts that slow.", "A chilled guard shatters.", "A longer cone and a longer chill.", "Freezes the water between two wave stones for eight seconds. It cracks before it goes."},
	{"Six seconds of cuts that push harder.", "No answer of its own.", "Reaches further, for foes and arrows alike.", "Turns old mill sails, and what is chained to them."},
	{"Six seconds of cuts that soak.", "A splash soaks and shoves whoever stands close.", "A wider, longer wave.", "Floats a stranded raft. Puts out a burning bowl."},
	{"Six seconds of cuts that wear down a guard.", "The ground jumps under everyone close.", "The wall holds nearly twice as much, and longer.", "Holds down a mason's plate. Breaks a cracked slab."},
	{"Six seconds of cuts that give a little health back.", "The binding tears, and takes guard with it.", "The thread holds half as long again.", "Brings a high root down to where hands can reach."},
	{"Six seconds of cuts that hurt spirits most, and keep hidden foes in sight.", "A flash that stops the foes around it.", "Shows them for ten seconds instead of six, from further away.", "Wakes a bronze lens."}};
} // namespace

/** What still stands between Ren and a second form, or how it is cast. */
std::string Screens::FormLine(const Game& g, int e) const
{
	const Element el = static_cast<Element>(e);
	const ElementDef& d = GetElement(el);
	if (g.FormOpen(el)) { return std::string(d.other) + ": hold guard while casting" + (in->gamepad ? " (LB and RT, then A)" : " (" + KeyOf(Bind::Guard) + " and " + KeyOf(Bind::Element) + ")"); }
	const int used = std::min(g.prog.used[e], kElementMastery);
	const bool field = g.prog.trials.count(FieldId(el)) != 0 || !g.world->FindThing(FieldId(el));
	std::string left = used < kElementMastery ? Num(used) + " of " + Num(kElementMastery) + " fights" : "";
	if (!field) { left += left.empty() ? "its field trial" : " and its field trial"; }
	return std::string(d.other) + " sleeps: " + left;
}

/** The second form, under the line about the first. */
void Screens::DialForm(const Game& g, int e)
{
	const bool open = g.FormOpen(static_cast<Element>(e));
	const std::string line = FormLine(g, e);
	// The first line's box is 52 high at normal text and starts at 858.
	const float half = canvas.Measure(line, 22.f, Face::Bold) * 0.5f + 26.f, y = 858.f + 56.f * canvas.textScale;
	canvas.Box(w * 0.5f - half, y, half * 2.f, 44.f * canvas.textScale, kNight.Dim(0.72f));
	canvas.Text(w * 0.5f, y + 8.f, 22.f, line, open ? Tone(e) : kDim, Align::Centre, Face::Bold);
}

/** Something close by that an element would work on, and how a field trial is going. */
void Screens::Powers(const Game& g, float& ty)
{
	if (g.trial.On() && g.trial.field)
	{
		int awake = 0;
		const int all = g.FieldCount(awake), e = g.trial.field - 1;
		const Thing* t = g.world->FindThing(g.trial.id);
		const float left = g.trial.limit - g.trial.t;
		char c[16];
		std::snprintf(c, sizeof(c), "%d:%02d", static_cast<int>(left) / 60, static_cast<int>(left) % 60);
		canvas.Text(w * 0.5f, ty, 40.f, c, left < 10.f ? kRed : kPaper, Align::Centre, Face::Title, true);
		canvas.Text(w * 0.5f, ty + 48.f, 22.f, t ? t->name : "Field trial", kDim, Align::Centre, Face::Body, true);
		if (all > 0) { for (int i = 0; i < all; ++i) { const float x = w * 0.5f + 58.f * (static_cast<float>(i) - static_cast<float>(all - 1) * 0.5f); Emblem(e, x, ty + 104.f, 17.f, i < awake ? Tone(e) : kFaint.Dim(0.6f)); if (i < awake) { canvas.Ring(x, ty + 104.f, 25.f, 2.5f, Tone(e)); } } }
		else { canvas.Text(w * 0.5f, ty + 84.f, 22.f, g.marks.leg == 1 ? "Back again" : "Over and back", Tone(e), Align::Centre, Face::Bold, true); }
		ty += 148.f;
	}
	if (g.markNear < 0 || g.duel.InFight() || !talk.b.empty() || g.wheel != 0 || g.phase != Phase::Play) { return; }
	const WorkMark& m = g.world->marks[static_cast<size_t>(g.markNear)];
	const int e = static_cast<int>(m.element);
	const bool has = g.prog.Has(m.element), set = g.prog.element == m.element;
	const std::string line = m.name + ": " + GetElement(m.element).name + (!has ? ", still asleep" : set ? "" : in->gamepad ? ". Hold LB and RT to choose it" : ". Hold " + KeyOf(Bind::Element) + " to choose it");
	const float tw = canvas.Measure(line, 23.f, Face::Bold), x = w * 0.5f - (tw + 46.f) * 0.5f, y = 838.f;
	canvas.Box(x - 14.f, y - 8.f, tw + 74.f, 42.f * canvas.textScale, kNight.Dim(0.66f));
	Emblem(e, x + 14.f, y + 13.f, 14.f, has ? Tone(e) : kFaint);
	canvas.Text(x + 44.f, y, 23.f, line, has ? kPaper : kDim, Align::Left, Face::Bold);
}

float Screens::ElementDrop(const Game& g) const
{
	const float pw = w - 780.f - 90.f, up = std::max(1.f, canvas.textScale);
	const auto Tall = [&](const std::string& s, float wide, float size, Face f) { return static_cast<float>(canvas.Wrap(s, wide, size, f).size()) * size * canvas.textScale * 1.32f; };
	float low = 0.f;
	for (int e = 0; e < kElements; ++e)
	{
		const ElementDef& d = GetElement(static_cast<Element>(e));
		const Lore& l = kLore[e];
		float y = 166.f + 94.f * up + Tall(d.text, pw - 80.f, 25.f, Face::Body) + 12.f;
		for (const std::string& s : {std::string(l.blade), std::string(l.cut), std::string(l.world), std::string(l.deep), std::string(d.other) + ". " + d.otherText}) { y += std::max(Tall(s, pw - 270.f, 23.f, Face::Body), 30.f) + 6.f; }
		low = std::max(low, y - 4.f + Tall(FormLine(g, e), pw - 270.f, 21.f, Face::Bold));
	}
	return std::max(0.f, low + 10.f - 632.f);
}

/** Eight small doors under the arts. The chosen one fills the panel above: ids 300 to 307, picks 10 to 17. */
void Screens::ElementStrip(Game& g, float drop)
{
	const float x = 780.f, pw = w - x - 90.f, step = pw / static_cast<float>(kElements);
	canvas.Text(x, 722.f + drop, 24.f, "Elements", kBronze, Align::Left, Face::Bold);
	for (int i = 0; i < kElements; ++i)
	{
		const float bx = x + step * static_cast<float>(i);
		const bool has = g.prog.Has(static_cast<Element>(i));
		if (Button(300 + i, bx, 760.f + drop, step - 12.f, 108.f, "", {}, pick == 10 + i, !has)) { pick = 10 + i; }
		if (focus == 300 + i) { pick = 10 + i; }
		const float mx = bx + (step - 12.f) * 0.5f;
		Emblem(i, mx, 800.f + drop, 23.f, has ? Tone(i) : kFaint.Dim(0.6f));
		canvas.Text(mx, 834.f + drop, 20.f, GetElement(static_cast<Element>(i)).name, has ? kPaper : kFaint, Align::Centre, Face::Bold);
	}
}

void Screens::ElementEntry(Game& g, int e, float drop)
{
	const float x = 780.f, pw = w - x - 90.f, up = std::max(1.f, canvas.textScale);
	const Element el = static_cast<Element>(e);
	const ElementDef& d = GetElement(el);
	const Lore& l = kLore[e];
	const bool has = g.prog.Has(el), deep = g.prog.used[e] >= kElementMastery;
	Emblem(e, x + 74.f, 198.f, 32.f, has ? Tone(e) : kFaint);
	canvas.Text(x + 126.f, 166.f, 42.f, d.cast, kPaper, Align::Left, Face::Title);
	canvas.Text(x + 126.f, 166.f + 52.f * up, 22.f, has ? std::string(d.name) + (g.prog.element == el ? ", in hand" : "") : std::string(d.name) + " still sleeps. " + d.where, has ? kDim : kBronze, Align::Left, Face::Bold);
	float y = 166.f + 94.f * up;
	y += canvas.Para(x + 40.f, y, pw - 80.f, 25.f, d.text, kPaper) + 12.f;
	const auto Row = [&](const char* head, const std::string& text, const Ink& c) { canvas.Text(x + 40.f, y, 22.f, head, kBronze, Align::Left, Face::Bold); y += std::max(canvas.Para(x + 230.f, y, pw - 270.f, 23.f, text, c), 30.f) + 6.f; };
	Row("On the blade", l.blade, kDim);
	Row("Heavy cut", l.cut, kDim);
	Row("In the world", l.world, kDim);
	Row(deep ? "Deepened" : Num(std::min(g.prog.used[e], kElementMastery)).append(" of 10 fights").c_str(), l.deep, deep ? kTeal : kFaint);
	Row("Second form", std::string(d.other) + ". " + d.otherText, g.FormOpen(el) ? kTeal : kFaint);
	canvas.Para(x + 230.f, y - 4.f, pw - 270.f, 21.f, FormLine(g, e), g.FormOpen(el) ? Tone(e) : kDim, Face::Bold);
	if (has && Button(320, x + 40.f, 632.f + drop, 230.f, 52.f, g.prog.element == el ? "In hand" : "Take in hand", {}, g.prog.element == el)) { g.TakeElement(el); }
	const Thing* t = g.world->FindThing(FieldId(el));
	if (t && Button(321, x + 290.f, 632.f + drop, 330.f, 52.f, g.prog.trials.count(t->id) ? "Field trial, done" : "Show the field stone")) { const Vec3 p = t->pos; Open(Page::Map); mapPick = t->id; mapX = p.x / kM; mapY = p.y / kM; mapZoom = 0.8f; }
}
} // namespace ab
