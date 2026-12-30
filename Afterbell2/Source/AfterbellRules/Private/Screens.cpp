#include "ab/Screens.h"
#include "ab/ArmSheet.h"
#include "ab/Side.h"
#include "ScreenInk.h"
#include <cstdio>

namespace ab
{
namespace
{
constexpr float kTop = 150.f;
std::string Num(int n) { return std::to_string(n); }
} // namespace

// --- Plumbing -------------------------------------------------------------------------------------------------------

void Screens::Open(Page p)
{
	if (Now() == p) { return; }
	const auto Tab = [](Page q) { return q == Page::Skills || q == Page::Map || q == Page::Gear || q == Page::Trophies || q == Page::Arts || q == Page::Journal || q == Page::System; };
	const Page n = Now();
	if (Tab(p) && Tab(n)) { stack.back() = p; }
	else { stack.push_back(p); }
	Fresh();
	pick = 0; fade = 0.f;
	sheet = 0;
	if (p == Page::Map) { mapZoom = 0.f; mapPick.clear(); }
}
void Screens::Back()
{
	if (ask.act) { ask = {}; Fresh(); return; }
	if (typing) { typing = false; return; }
	if (stack.size() == 1 && Now() == Page::Title) { return; }
	if (Now() == Page::Choice) { return; }
	if (!stack.empty()) { stack.pop_back(); }
	Fresh();
	Sound("ui_back");
	if (stack.empty()) { wants.push_back({Want::Unpause, 0}); }
}
std::string Screens::KeyOf(Bind b) const
{
	const std::string& k = in->gamepad ? prefs->pad[static_cast<int>(b)] : prefs->key[static_cast<int>(b)];
	return KeyLabel(k);
}

void Screens::Navigate(float dt)
{
	int nx = 0, ny = 0;
	const auto any = [&](std::initializer_list<const char*> k) { for (const char* s : k) { if (in->Down(s) || in->Has(s)) { return true; } } return false; };
	const bool letters = !typing;
	if (any({"Left", "Gamepad_DPad_Left"}) || (letters && any({"A"})) || in->lx < -0.55f) { nx = -1; }
	if (any({"Right", "Gamepad_DPad_Right"}) || (letters && any({"D"})) || in->lx > 0.55f) { nx = 1; }
	if (any({"Up", "Gamepad_DPad_Up"}) || (letters && any({"W"})) || in->ly > 0.55f) { ny = -1; }
	if (any({"Down", "Gamepad_DPad_Down"}) || (letters && any({"S"})) || in->ly < -0.55f) { ny = 1; }
	const bool same = nx == navX && ny == navY;
	navX = nx; navY = ny;
	stepX = 0;
	if (nx == 0 && ny == 0) { repeat = 0.f; }
	else
	{
		repeat -= dt;
		if (!same) { repeat = 0.36f; }
		else if (repeat > 0.f) { nx = ny = 0; }
		else { repeat = 0.085f; }
	}
	const Item* at = nullptr;
	for (const Item& i : prev) { if (i.id == focus) { at = &i; } }
	if (at && at->grabX && nx) { stepX = nx; nx = 0; }
	// On the two maps directions belong to the map. The skill map hands focus on at its edge, the world map on the D-pad.
	if (at && focus == 1 && (Now() == Page::Skills || (Now() == Page::Map && !any({"Left", "Right", "Up", "Down", "Gamepad_DPad_Left", "Gamepad_DPad_Right", "Gamepad_DPad_Up", "Gamepad_DPad_Down"})))) { nx = ny = 0; }
	if ((nx || ny) && !prev.empty())
	{
		if (!at) { focus = prev.front().id; Sound("ui_move"); return; }
		const float cx = at->x + at->w * 0.5f, cy = at->y + at->h * 0.5f;
		float best = 1e9f;
		int to = focus;
		for (const Item& i : prev)
		{
			if (i.id == focus) { continue; }
			const float dx = i.x + i.w * 0.5f - cx, dy = i.y + i.h * 0.5f - cy;
			const float go = nx ? dx * static_cast<float>(nx) : dy * static_cast<float>(ny);
			if (go < 4.f) { continue; }
			// Rows that overlap count as aligned, so wide and narrow buttons connect naturally.
			const float gap = nx ? std::max(0.f, std::fabs(dy) - (i.h + at->h) * 0.5f) : std::max(0.f, std::fabs(dx) - (i.w + at->w) * 0.5f);
			const float score = go + gap * 4.f;
			if (score < best) { best = score; to = i.id; }
		}
		if (to != focus) { focus = to; Sound("ui_move"); }
	}
	else if (in->px != lastX || in->py != lastY) { for (const Item& i : prev) { if (Hot(i.x, i.y, i.w, i.h)) { focus = i.id; } } }
}

bool Screens::Item_(int id, float x, float y, float iw, float h, bool& lit, bool grabX)
{
	items.push_back({id, x, y, iw, h, grabX});
	if (focus < 0) { focus = id; }
	lit = focus == id && !ask.act;
	if (settle > 0) { return false; }
	return lit && (ok || (click && Hot(x, y, iw, h)));
}
bool Screens::Button(int id, float x, float y, float bw, float h, std::string_view label, std::string_view side, bool on, bool dead)
{
	bool lit = false;
	bool go = Item_(id, x, y, bw, h, lit);
	labels.push_back(std::string(label));
	if (!force.empty() && force == label) { force.clear(); go = true; focus = id; }
	canvas.Box(x, y, bw, h, lit ? Ink{0.20f, 0.42f, 0.42f, 0.95f} : (on ? Ink{0.16f, 0.24f, 0.25f, 0.95f} : kSlate.Dim(0.78f)));
	if (lit) { canvas.Box(x, y, 5.f, h, kTeal); }
	else if (on) { canvas.Box(x, y, 5.f, h, kBronze); }
	float s = std::min(25.f, h * 0.52f);
	// Two long texts on one line become smaller before they run into each other.
	if (!side.empty()) { const float both = canvas.Measure(label, s, Face::Bold) + canvas.Measure(side, s * 0.86f); s *= Clamp((bw - 54.f) / std::max(both, 1.f), 0.6f, 1.f); }
	const float ty = y + (h - s * canvas.textScale * 1.2f) * 0.5f;
	canvas.Text(x + 22.f, ty, s, label, dead ? kFaint : kPaper, Align::Left, on || lit ? Face::Bold : Face::Body);
	if (!side.empty()) { canvas.Text(x + bw - 18.f, ty + s * 0.08f, s * 0.86f, side, dead ? kFaint : kDim, Align::Right); }
	if (go) { Sound(dead ? "ui_back" : "ui_ok"); }
	return go && !dead;
}
void Screens::Panel(float x, float y, float pw, float h, float a) { canvas.Box(x, y, pw, h, kNight.Dim(a)); canvas.Box(x, y, pw, 2.f, kBronze.Dim(0.5f)); }
void Screens::Head(std::string_view title, std::string_view hint)
{
	canvas.Box(0.f, 0.f, w, 1080.f, kNight.Dim(0.90f));
	canvas.Text(90.f, 64.f, 54.f, title, kPaper, Align::Left, Face::Title);
	if (!hint.empty()) { canvas.Text(w - 90.f, 88.f, 24.f, hint, kDim, Align::Right); }
	canvas.Box(90.f, 134.f, w - 180.f, 2.f, kBronze.Dim(0.45f));
}
void Screens::Hint(std::string_view text) { canvas.Text(90.f, 1030.f, 22.f, text, kDim); }
bool Screens::Tabs()
{
	constexpr int kTabs = 7;
	static const struct { Page p; const char* name; } t[kTabs] = {{Page::Map, "Map"}, {Page::Skills, "Skills"}, {Page::Gear, "Gear"}, {Page::Trophies, "Trophies"}, {Page::Arts, "Arts"}, {Page::Journal, "Journal"}, {Page::System, "System"}};
	canvas.Box(0.f, 0.f, w, 92.f, Ink{0.02f, 0.035f, 0.04f, 1.f});
	int at = 0;
	for (int i = 0; i < kTabs; ++i) { if (t[i].p == Now()) { at = i; } }
	const float step = std::min(178.f, (w - 260.f) / static_cast<float>(kTabs)), x0 = w * 0.5f - step * 0.5f * static_cast<float>(kTabs);
	int go = -1;
	for (int i = 0; i < kTabs; ++i)
	{
		const float x = x0 + step * static_cast<float>(i);
		const bool hot = Hot(x, 12.f, step, 72.f);
		canvas.Text(x + step * 0.5f, 28.f, 30.f, t[i].name, i == at ? kPaper : (hot ? kTeal : kDim), Align::Centre, i == at ? Face::Bold : Face::Body);
		if (i == at) { canvas.Box(x + 30.f, 78.f, step - 60.f, 4.f, kBronze); }
		labels.push_back(t[i].name);
		if ((hot && click && !ask.act) || (!force.empty() && force == t[i].name)) { force.clear(); go = i; }
	}
	if (!typing && !ask.act)
	{
		if (in->Has("Q") || in->Has("Gamepad_LeftShoulder")) { go = (at + kTabs - 1) % kTabs; }
		if (in->Has("E") || in->Has("Gamepad_RightShoulder")) { go = (at + 1) % kTabs; }
	}
	canvas.Text(x0 - 40.f, 30.f, 24.f, in->gamepad ? "LB" : "Q", kFaint, Align::Centre, Face::Bold);
	canvas.Text(x0 + step * static_cast<float>(kTabs) + 40.f, 30.f, 24.f, in->gamepad ? "RB" : "E", kFaint, Align::Centre, Face::Bold);
	if (go >= 0 && go != at) { Sound("ui_move"); Open(t[go].p); return true; }
	return false;
}

bool Screens::Project(const Game& g, const Vec3& p, float& x, float& y) const
{
	const Mat3 m = Mat3::From({g.lens.pitch, g.lens.yaw, 0.f});
	const Vec3 v = m.Inv(p - g.lens.eye);
	if (v.x < 10.f) { return false; }
	const float k = 540.f / std::tan(g.lens.fov * 0.5f * kDeg);
	x = w * 0.5f + v.y / v.x * k; y = 540.f - v.z / v.x * k;
	return true;
}
void Screens::TitleView(double seconds, const World& world, Vec3& eye, float& yaw, float& pitch)
{
	const float t = static_cast<float>(std::fmod(seconds, 3600.0));
	const Vec3 s = world.start;
	const float a = std::sin(t * 0.035f);
	eye = s + Vec3(-1500.f - 500.f * a, -900.f + 700.f * a, 1050.f + 120.f * std::sin(t * 0.05f));
	yaw = DirYaw(Vec3(-3000.f, 7000.f, 0.f) - eye) + 5.f * a;
	pitch = -6.f;
}

void Screens::Frame(float dt, Game& g, Prefs& p, const UiInput& input, float aspect, const Canvas::Ruler* ruler)
{
	in = &input; prefs = &p;
	w = 1080.f * Clamp(aspect, 1.0f, 3.6f);
	clock += dt; fade = std::min(1.f, fade + dt * 5.f);
	canvas.Begin(w, ruler, p.Get(Opt::TextScale));
	prev.swap(items); items.clear(); labels.clear();
	ok = !typing && (input.Has("Enter") || input.Has("SpaceBar") || input.Has("Gamepad_FaceButton_Bottom"));
	click = input.Has("LeftMouseButton");
	held = input.Down("LeftMouseButton");
	back = input.Has("Escape") || input.Has("Gamepad_FaceButton_Right") || (!typing && input.Has("BackSpace"));
	if (settle > 0) { --settle; ok = click = back = false; }
	Take(g);

	const Page now = Now();
	if (now == Page::None)
	{
		Hud(dt, g);
		if (g.phase == Phase::Play && !g.travelling)
		{
			const auto key = [&](Bind b) { return input.Has(p.key[static_cast<int>(b)]) || (!p.pad[static_cast<int>(b)].empty() && input.Has(p.pad[static_cast<int>(b)])); };
			if (g.choosing && (key(Bind::Interact) || g.prompt.verb == Verb::Choose) && !g.duel.InFight()) { Open(Page::Choice); }
			else if (!g.atShrine.empty()) { Open(Page::Shrine); }
			else if (!g.atStall.empty()) { Open(Page::Supply); }
			// Browsers keep Escape for themselves while they hold the mouse, so a streamed game also pauses with P unless P does something else.
			else if (key(Bind::Pause) || (streamed && input.Has("P") && std::find(std::begin(p.key), std::end(p.key), "P") == std::end(p.key))) { Open(Page::System); Sound("ui_ok"); }
			else if (key(Bind::Skills)) { Open(Page::Skills); Sound("ui_ok"); }
			else if (key(Bind::Map)) { Open(Page::Map); Sound("ui_ok"); }
			else if (key(Bind::Gear)) { Open(Page::Gear); Sound("ui_ok"); }
		}
	}
	else
	{
		if (capture < 0) { if (!ask.act) { Navigate(dt); } }
		if (ask.act) { AskPage(); if (back) { Back(); } }
		else
		{
			switch (now)
			{
			case Page::Title: TitlePage(g); break;
			case Page::Slots: SlotsPage(g); break;
			case Page::System: SystemPage(g); break;
			case Page::Skills: SkillsPage(dt, g); break;
			case Page::Map: MapPage(dt, g); break;
			case Page::Trophies: TrophyPage(g); break;
			case Page::Gear: GearPage(g); break;
			case Page::Arts: ArtsPage(g); break;
			case Page::Journal: JournalPage(g); break;
			case Page::Options: OptionsPage(); break;
			case Page::Keys: KeysPage(); break;
			case Page::Shrine: ShrinePage(g); break;
			case Page::Travel: TravelPage(g); break;
			case Page::Rematch: RematchPage(g); break;
			case Page::Choice: ChoicePage(g); break;
			case Page::Credits: CreditsPage(); break;
			case Page::Supply: SupplyPage(g); break;
			default: break;
			}
			if (back && Now() == now && capture < 0) { Back(); }
			else if (Now() == now && !typing && capture < 0 && now != Page::Title && now != Page::Choice && now != Page::Slots && g.phase != Phase::Title)
			{
				if (input.Has(p.key[static_cast<int>(Bind::Skills)]) && now == Page::Skills) { Back(); }
				else if (input.Has(p.key[static_cast<int>(Bind::Gear)]) && now == Page::Gear) { Back(); }
				else if ((input.Has(p.key[static_cast<int>(Bind::Map)]) || input.Has("Gamepad_Special_Left")) && now == Page::Map) { Back(); }
				else if (input.Has("Gamepad_Special_Right")) { Home(Page::None); wants.push_back({Want::Unpause, 0}); }
			}
		}
		Feed(dt, g);
	}
	bool there = false;
	for (const Item& i : items) { there = there || i.id == focus; }
	if (!there) { focus = items.empty() ? -1 : items.front().id; }
	lastX = input.px; lastY = input.py;
	force.clear();
}

void Screens::AskPage()
{
	canvas.Box(0.f, 0.f, w, 1080.f, kNight.Dim(0.90f));
	const float pw = 860.f, x = w * 0.5f - pw * 0.5f;
	const float th = canvas.textScale * 24.f * 1.32f * static_cast<float>(canvas.Wrap(ask.text, pw - 100.f, 24.f).size());
	const float h = 300.f + th, y = 540.f - h * 0.5f;
	Panel(x, y, pw, h, 1.f);
	canvas.Text(x + 50.f, y + 40.f, 40.f, ask.title, kPaper, Align::Left, Face::Title);
	canvas.Para(x + 50.f, y + 104.f, pw - 100.f, 24.f, ask.text, kDim);
	// Drawn while the dialog holds focus, so the buttons are handled here rather than by the page underneath.
	const std::string yes = ask.yes;
	const float by = y + h - 120.f;
	int& side = askSide;
	if (settle > 0) { side = 1; }
	if (in->Has("Left") || in->Has("A") || in->Has("Gamepad_DPad_Left")) { side = 0; }
	if (in->Has("Right") || in->Has("D") || in->Has("Gamepad_DPad_Right")) { side = 1; }
	const auto cell = [&](int i, float bx, std::string_view label)
	{
		const bool hot = Hot(bx, by, 360.f, 64.f);
		if (hot && (in->px != lastX || in->py != lastY)) { side = i; }
		const bool lit = side == i;
		canvas.Box(bx, by, 360.f, 64.f, lit ? Ink{0.20f, 0.42f, 0.42f, 1.f} : kSlate);
		canvas.Text(bx + 180.f, by + 17.f, 25.f, label, kPaper, Align::Centre, lit ? Face::Bold : Face::Body);
		labels.push_back(std::string(label));
		return (lit && ok) || (hot && click) || (!force.empty() && force == label);
	};
	const bool a = cell(0, x + 50.f, yes), b = cell(1, x + pw - 410.f, "Cancel");
	if (a) { force.clear(); const std::function<void()> act = ask.act; ask = {}; Fresh(); Sound("ui_ok"); act(); }
	else if (b) { force.clear(); Back(); Sound("ui_back"); }
}

// --- Title and saves ------------------------------------------------------------------------------------------------

void Screens::TitlePage(Game&)
{
	canvas.Fade(0.f, 0.f, w * 0.62f, 1080.f, kNight.Dim(0.88f), kNight.Dim(0.f), true);
	canvas.Text(120.f, 190.f, 128.f, "AFTERBELL", kPaper, Align::Left, Face::Title, true);
	canvas.Text(126.f, 342.f, 30.f, "Ren, why are you on that side?", kDim, Align::Left, Face::Body, true);
	// The open ink ring from Ren's back.
	canvas.Ring(w - 250.f, 250.f, 120.f, 16.f, kPaper.Dim(0.22f), 24.f, 312.f);
	bool any = false;
	int last = 0;
	for (int i = 0; i < kSlots; ++i) { if (slots[i].used) { any = true; last = i; } }
	if (slot >= 0 && slot < kSlots && slots[slot].used) { last = slot; }
	float y = 470.f;
	const auto row = [&](int id, const char* label, std::string_view side = {}) { const bool r = Button(id, 120.f, y, 520.f, 62.f, label, side); y += 74.f; return r; };
	if (any && row(1, "Continue", slots[last].title)) { slot = last; wants.push_back({Want::Load, last}); }
	if (row(2, "New Game")) { slotMode = 0; Open(Page::Slots); return; }
	if (any && row(3, "Load Game")) { slotMode = 1; Open(Page::Slots); return; }
	if (row(4, "Options")) { Open(Page::Options); return; }
	if (row(5, "Credits")) { Open(Page::Credits); return; }
	if (!streamed && row(6, "Quit")) { wants.push_back({Want::Quit, 0}); }
	canvas.Text(w - 40.f, 1036.f, 20.f, version, kFaint, Align::Right);
}
void Screens::SlotsPage(Game&)
{
	Head(slotMode == 0 ? "New Game" : "Load Game", "Each slot keeps its own backup");
	for (int i = 0; i < kSlots; ++i)
	{
		const float y = 200.f + 210.f * static_cast<float>(i), pw = std::min(1180.f, w - 180.f);
		const SlotInfo& s = slots[i];
		Panel(90.f, y, pw, 186.f, 0.8f);
		canvas.Text(120.f, y + 22.f, 34.f, s.used ? s.title : "Empty slot " + Num(i + 1), s.used ? kPaper : kFaint, Align::Left, Face::Title);
		canvas.Text(120.f, y + 70.f, 22.f, s.damaged ? "The newest save is damaged. The backup will be used." : s.detail, s.damaged ? kRed : kDim);
		const std::string n = " " + Num(i + 1);
		if (slotMode == 0)
		{
			if (Button(10 + i, 120.f, y + 114.f, 300.f, 52.f, (s.used ? "Start over in slot" : "Start in slot") + n))
			{
				if (s.used) { ask = {"Replace this game?", s.title + ". " + s.detail + " This cannot be undone.", "Replace it", [this, i] { slot = i; wants.push_back({Want::New, i}); }}; Fresh(); return; }
				slot = i; wants.push_back({Want::New, i});
			}
		}
		else if (s.used)
		{
			if (Button(10 + i, 120.f, y + 114.f, 220.f, 52.f, "Load slot" + n)) { slot = i; wants.push_back({Want::Load, i}); }
			if (Button(20 + i, 356.f, y + 114.f, 220.f, 52.f, "Export slot" + n)) { wants.push_back({Want::Export, i}); }
			if (Button(30 + i, 592.f, y + 114.f, 220.f, 52.f, "Erase slot" + n)) { ask = {"Erase this game?", s.title + ". " + s.detail + " This cannot be undone.", "Erase it", [this, i] { wants.push_back({Want::Erase, i}); }}; Fresh(); return; }
		}
		else if (Button(40 + i, 120.f, y + 114.f, 300.f, 52.f, "Import into slot" + n)) { wants.push_back({Want::Import, i}); }
	}
	Hint(slotMode ? "Import reads a save copied to the clipboard, or the newest file in Saved/Afterbell/Export." : "Pick a slot. The game saves by itself at shrines and after every important moment.");
}
void Screens::SystemPage(Game& g)
{
	Back0();
	if (Tabs()) { return; }
	float y = kTop + 30.f;
	const auto row = [&](int id, const char* label, std::string_view side = {}, bool dead = false) { const bool r = Button(id, 90.f, y, 560.f, 60.f, label, side, false, dead); y += 70.f; return r; };
	if (row(1, "Resume")) { Home(Page::None); wants.push_back({Want::Unpause, 0}); return; }
	const bool safe = g.SafeGround();
	if (row(2, "Save now", safe ? "Slot " + Num(slot + 1) : "Not in danger", !safe)) { wants.push_back({Want::Save, slot}); }
	if (row(3, "Options")) { Open(Page::Options); return; }
	if (row(4, "Controls")) { Open(Page::Keys); return; }
	if (row(5, "Export save")) { wants.push_back({Want::Export, slot}); }
	if (row(6, "Credits")) { Open(Page::Credits); return; }
	if (row(7, "Return to title")) { ask = {"Return to the title?", safe ? "The game saves first." : "You are not on safe ground. You will continue from the last save.", "Leave", [this] { wants.push_back({Want::ToTitle, slot}); }}; Fresh(); return; }
	if (!streamed && row(8, "Quit to desktop")) { ask = {"Quit Afterbell?", safe ? "The game saves first." : "You are not on safe ground. You will continue from the last save.", "Quit", [this] { wants.push_back({Want::Quit, slot}); }}; Fresh(); return; }

	const float x = 740.f, pw = w - x - 90.f;
	Panel(x, kTop + 30.f, pw, 720.f, 0.7f);
	float ty = kTop + 58.f;
	canvas.Text(x + 36.f, ty, 38.f, GetRegion(World::RegionAt(g.stride.pos)).name, kPaper, Align::Left, Face::Title); ty += 60.f;
	const auto line = [&](const char* a, const std::string& b) { canvas.Text(x + 36.f, ty, 25.f, a, kDim); canvas.Text(x + pw - 36.f, ty, 25.f, b, kPaper, Align::Right, Face::Bold); ty += 44.f; };
	line("Time played", Num(static_cast<int>(g.prog.seconds / 3600.0)) + " h " + Num(static_cast<int>(g.prog.seconds / 60.0) % 60) + " min");
	line("Level", Num(g.prog.level) + (g.prog.level < kMaxLevel ? "   (" + Num(g.prog.xp) + " of " + Num(g.XpNext()) + " to the next)" : ""));
	line("Skills learned", Num(g.book.Count()) + " of 600   (" + Num(g.Unspent()) + " to spend)");
	line("Trophies", Num(g.prog.BossCount()) + " of 12");
	line("Bells rung", Num(g.prog.OuterBells() + (g.prog.Rung(Region::HangingCourt) ? 1 : 0)) + " of 6");
	line("Hidden shrines", Num(static_cast<int>(g.prog.hidden.size())) + " of " + Num(kHiddenShrines));
	int done = 0; for (const QuestDef& d : g.quests.defs) { done += g.quests.Done(d.id) ? 1 : 0; }
	line("Quests finished", Num(done) + " of " + Num(static_cast<int>(g.quests.defs.size())));
	int mastered = 0; for (int i = 0; i < kWeapons; ++i) { mastered += g.prog.mastery[i].Done(static_cast<Weapon>(i)) ? 1 : 0; }
	line("Weapons mastered", Num(mastered) + " of " + Num(kWeapons));
	line("Deaths", Num(g.prog.deaths));
	Hint(in->gamepad ? "B resumes" : "Esc resumes");
}
void Screens::CreditsPage()
{
	Head("Credits");
	const char* t[] = {
		"Afterbell is an original game. Its world, cast, moves, models, animation, textures, sound effects and music are generated by the code in this project. No outside art or audio is used.",
		"Typefaces. Marcellus by Astigmatic and Alegreya Sans by Juan Pablo del Peral, Huerta Tipografica. Both under the SIL Open Font License 1.1. The license texts are in Content/Afterbell/Fonts.",
		"Afterbell uses Unreal Engine. Unreal is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal Engine, Copyright 1998 to 2026, Epic Games, Inc. All rights reserved.",
		"Browser play uses the Pixel Streaming 2 plugin and Epic's Pixel Streaming Infrastructure."};
	float y = 200.f;
	for (const char* s : t) { y += canvas.Para(90.f, y, std::min(1300.f, w - 180.f), 27.f, s, kPaper) + 34.f; }
	if (Button(1, 90.f, 930.f, 260.f, 58.f, "Back")) { Back(); }
}

// --- Options --------------------------------------------------------------------------------------------------------

void Screens::OptionsPage()
{
	Head("Options", "Changes apply at once");
	static const char* names[] = {"Camera", "Comfort", "Sound", "Graphics"};
	for (int i = 0; i < 4; ++i) { if (Button(1 + i, 90.f, 180.f + 70.f * static_cast<float>(i), 300.f, 60.f, names[i], {}, group == i)) { group = i; } if (focus == 1 + i) { group = i; } }
	if (Button(8, 90.f, 520.f, 300.f, 60.f, "Controls")) { Open(Page::Keys); return; }
	if (Button(9, 90.f, 590.f, 300.f, 60.f, "Reset options")) { prefs->Reset(); wants.push_back({Want::ApplyPrefs, 0}); }
	if (Button(10, 90.f, 930.f, 300.f, 58.f, "Back")) { Back(); return; }
	const float x = 450.f, pw = std::min(1240.f, w - x - 90.f);
	float y = 180.f;
	const char* help = "";
	for (int i = 0; i < kOpts; ++i)
	{
		const Opt o = static_cast<Opt>(i);
		const OptDef& d = GetOpt(o);
		if (static_cast<int>(d.group) != group || (streamed && (o == Opt::WindowMode || o == Opt::VSync))) { continue; }
		bool lit = false;
		const bool go = Item_(100 + i, x, y, pw, 62.f, lit, true);
		labels.push_back(d.label);
		canvas.Box(x, y, pw, 62.f, lit ? Ink{0.15f, 0.30f, 0.31f, 0.95f} : kSlate.Dim(0.7f));
		if (lit) { canvas.Box(x, y, 5.f, 62.f, kTeal); help = d.help; }
		canvas.Text(x + 22.f, y + 16.f, 25.f, d.label, kPaper);
		const float v = prefs->Get(o), sx = x + pw - 520.f, sw = 360.f;
		float to = v;
		if (lit && stepX) { to = v + d.step * static_cast<float>(stepX); }
		if (d.names[0])
		{
			const int n = static_cast<int>((d.hi - d.lo) / d.step) + 1, at = static_cast<int>(std::round(v - d.lo));
			canvas.Text(sx + sw * 0.5f, y + 16.f, 25.f, d.names[at], kPaper, Align::Centre, Face::Bold);
			canvas.Text(sx + 4.f, y + 16.f, 25.f, "<", at > 0 ? kTeal : kFaint, Align::Centre, Face::Bold); canvas.Text(sx + sw - 4.f, y + 16.f, 25.f, ">", at + 1 < n ? kTeal : kFaint, Align::Centre, Face::Bold);
			if (go) { const bool left = click && in->px < sx + sw * 0.4f && in->px > sx - 40.f; to = left ? v - 1.f : (at + 1 < n ? v + 1.f : d.lo); }
		}
		else
		{
			const float k = (v - d.lo) / (d.hi - d.lo);
			canvas.Box(sx, y + 29.f, sw, 5.f, kFaint.Dim(0.6f)); canvas.Box(sx, y + 29.f, sw * k, 5.f, kTeal); canvas.Disc(sx + sw * k, y + 31.f, 11.f, lit ? kPaper : kDim);
			char b[24];
			if (d.hi <= 3.f) { std::snprintf(b, sizeof(b), "%d%%", static_cast<int>(std::round(v * 100.f))); } else { std::snprintf(b, sizeof(b), "%d", static_cast<int>(std::round(v))); }
			canvas.Text(x + pw - 24.f, y + 16.f, 25.f, b, kPaper, Align::Right, Face::Bold);
			if (held && Hot(sx - 14.f, y, sw + 28.f, 62.f)) { to = d.lo + (d.hi - d.lo) * Clamp01((in->px - sx) / sw); }
		}
		if (to != v) { prefs->Set(o, to); if (prefs->Get(o) != v) { wants.push_back({Want::ApplyPrefs, 0}); if (!held || d.names[0]) { Sound("ui_move"); } } }
		y += 70.f;
	}
	canvas.Para(x, 930.f, pw, 24.f, help, kDim);
}
void Screens::KeysPage()
{
	Head("Controls", in->gamepad ? "Gamepad" : "Keyboard and mouse");
	const bool pad = in->gamepad;
	if (capture >= 0)
	{
		const Bind b = static_cast<Bind>(capture);
		canvas.Text(w * 0.5f, 440.f, 44.f, std::string("Press a new key for ") + GetBind(b).label, kPaper, Align::Centre, Face::Title);
		canvas.Text(w * 0.5f, 520.f, 26.f, "The action that used it takes the old key. Press Escape or Menu to keep things as they are.", kDim, Align::Centre);
		if (settle == 0)
		{
			for (const std::string& k : in->pressed)
			{
				if (k == "Escape" || k == "Gamepad_Special_Right") { capture = -1; settle = 2; break; }
				if ((k.rfind("Gamepad_", 0) == 0) != pad) { continue; }
				prefs->Rebind(b, k, pad); wants.push_back({Want::ApplyPrefs, 0}); Sound("ui_ok"); capture = -1; settle = 2; break;
			}
		}
		return;
	}
	// Three columns once there are more actions than two can hold.
	const int cols = (kBinds + 13) / 14;
	const float gap = cols > 2 ? 26.f : 40.f, cw = (w - 180.f - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
	for (int i = 0; i < kBinds; ++i)
	{
		const BindDef& d = GetBind(static_cast<Bind>(i));
		const int col = i / 14;
		const float x = 90.f + (cw + gap) * static_cast<float>(col), y = 162.f + 54.f * static_cast<float>(i % 14);
		const std::string& k = pad ? prefs->pad[i] : prefs->key[i];
		const bool fixed = pad && k.empty();
		if (Button(10 + i, x, y, cw, 48.f, d.label, fixed ? std::string(d.padHint) : KeyLabel(k), false, fixed) ) { capture = i; settle = 2; return; }
	}
	if (Button(1, 90.f, 940.f, 260.f, 56.f, "Back")) { Back(); return; }
	if (Button(2, 370.f, 940.f, 320.f, 56.f, "Reset controls")) { prefs->ResetKeys(); wants.push_back({Want::ApplyPrefs, 0}); }
	Hint("Mouse moves the camera. Awaken needs three charges. Hold jump to climb, or to fly after a dash once Cloud Walk is learned.");
}

// --- Shrine ---------------------------------------------------------------------------------------------------------

void Screens::ShrinePage(Game& g)
{
	const Thing* t = g.world->FindThing(g.atShrine.empty() ? g.prog.rest : g.atShrine);
	canvas.Fade(0.f, 0.f, w * 0.6f, 1080.f, kNight.Dim(0.92f), kNight.Dim(0.f), true);
	canvas.Text(120.f, 120.f, 58.f, t ? t->name : "Shrine", kPaper, Align::Left, Face::Title);
	canvas.Text(122.f, 200.f, 26.f, "Health, guard and healing are restored. " + Num(g.Unspent()) + " skill points to spend.", kDim);
	float y = 270.f;
	const auto row = [&](int id, const char* label, std::string_view side = {}, bool dead = false) { const bool r = Button(id, 120.f, y, 560.f, 62.f, label, side, false, dead); y += 74.f; return r; };
	if (row(1, "Learn skills", Num(g.Unspent()) + " points")) { Open(Page::Skills); return; }
	if (row(2, "Trophies and loadout", std::string(GetWeapon(g.duel.hero.slots[0]).name))) { Open(Page::Trophies); return; }
	if (row(3, "Spirit arts")) { Open(Page::Arts); return; }
	if (row(4, "Travel", Num(static_cast<int>(g.Stops().size())) + " places")) { Open(Page::Travel); return; }
	if (row(5, "Face a boss again", Num(g.prog.BossCount()) + " of 12", g.prog.BossCount() == 0)) { Open(Page::Rematch); return; }
	if (row(6, "Save now", "Slot " + Num(slot + 1))) { wants.push_back({Want::Save, slot}); }
	if (row(7, "Leave the shrine") || back) { back = false; g.atShrine.clear(); Home(Page::None); wants.push_back({Want::Unpause, 0}); }
}
void Screens::TravelPage(Game& g)
{
	Head("Travel", "Shrines and places residents opened for you");
	const std::vector<Stop> s = g.Stops();
	const float cw = std::min(760.f, (w - 220.f) / 2.f);
	for (size_t i = 0; i < s.size() && i < 24; ++i)
	{
		const float x = 90.f + (cw + 40.f) * static_cast<float>(i / 12), y = 180.f + 62.f * static_cast<float>(i % 12);
		if (Button(10 + static_cast<int>(i), x, y, cw, 54.f, s[i].name, GetRegion(World::RegionAt(s[i].pos)).name)) { if (g.Travel(s[i].id)) { Home(Page::None); wants.push_back({Want::Unpause, 0}); } return; }
	}
	if (s.empty()) { canvas.Text(90.f, 200.f, 27.f, "Rest at a shrine to be able to return to it.", kDim); }
	if (Button(1, 90.f, 940.f, 260.f, 56.f, "Back")) { Back(); }
}
void Screens::RematchPage(Game& g)
{
	Head("Face a boss again", "No second trophy, but every lesson still counts");
	if (g.prog.bosses >> kShoreBosses) { if (Button(2, 370.f, 940.f, 320.f, 56.f, sheet ? "The near shore" : "The far shore")) { sheet = 1 - sheet; return; } }
	else { sheet = 0; }
	for (int i = 0; i < kShoreBosses; ++i)
	{
		const Boss b = static_cast<Boss>(i + sheet * kShoreBosses);
		const float cw = std::min(760.f, (w - 220.f) / 2.f), x = 90.f + (cw + 40.f) * static_cast<float>(i / 6), y = 180.f + 120.f * static_cast<float>(i % 6);
		const bool has = g.prog.Has(b);
		if (Button(10 + i, x, y, cw, 70.f, has ? GetBoss(b).name : "Not yet met", has ? GetRegion(GetBoss(b).region).name : "", false, !has)) { if (g.Rematch(b)) { Home(Page::None); wants.push_back({Want::Unpause, 0}); } return; }
		if (has) { canvas.Para(x + 22.f, y + 74.f, cw - 30.f, 19.f, GetBoss(b).lesson, kDim); }
	}
	if (Button(1, 90.f, 940.f, 260.f, 56.f, "Back")) { Back(); }
}
void Screens::ChoicePage(Game& g)
{
	canvas.Box(0.f, 0.f, w, 1080.f, kNight.Dim(0.86f));
	canvas.Text(w * 0.5f, 130.f, 58.f, "The Ferryman's offer", kPaper, Align::Centre, Face::Title);
	canvas.Para(w * 0.5f - 560.f, 220.f, 1120.f, 28.f, "He will trade the city's memories for your sister. The world stays open whichever you choose. What you change in Crownreach stays changed.", kDim, Face::Body, Align::Centre);
	const float cw = 620.f, x0 = w * 0.5f - cw - 30.f, x1 = w * 0.5f + 30.f;
	const auto card = [&](int id, float x, const char* title, const char* text, const char* label)
	{
		Panel(x, 380.f, cw, 420.f, 0.95f);
		canvas.Text(x + 40.f, 416.f, 40.f, title, kPaper, Align::Left, Face::Title);
		canvas.Para(x + 40.f, 484.f, cw - 80.f, 26.f, text, kDim);
		return Button(id, x + 40.f, 706.f, cw - 80.f, 66.f, label);
	};
	if (card(1, x0, "Let the ferry go", "She stays aboard. Crownreach keeps every name, face and story it holds of the two of you.", "Keep the memories"))
	{ ask = {"Let her go?", "The ferry leaves without you. This cannot be taken back.", "Let her go", [this, &g] { g.Choose(Ending::KeepMemories); Home(Page::None); wants.push_back({Want::Unpause, 0}); }}; Fresh(); return; }
	if (card(2, x1, "Take her hand", "She steps ashore. No one in the city will know her, or you. Shops, doors and greetings will show it.", "Bring her back"))
	{ ask = {"Bring her back?", "The city forgets you both. This cannot be taken back.", "Bring her back", [this, &g] { g.Choose(Ending::TakeSister); Home(Page::None); wants.push_back({Want::Unpause, 0}); }}; Fresh(); return; }
	if (Button(3, w * 0.5f - 200.f, 860.f, 400.f, 58.f, "Not yet")) { Home(Page::None); wants.push_back({Want::Unpause, 0}); }
}

// --- Trophies, arts and journal -------------------------------------------------------------------------------------

void Screens::TrophyPage(Game& g)
{
	Back0();
	if (Tabs()) { return; }
	// Refrain and the guardians of the near shore, then whatever else is in hand, thirteen to a sheet.
	std::vector<int> list;
	// The other list holds what is fired and thrown: the eight that everybody can find, and whatever else turned up.
	if (onlyRanged)
	{
		for (int i = 0; i < kWeapons; ++i) { const Weapon r = static_cast<Weapon>(i); if (IsRanged(r) && (CoreIndex(r) >= 0 || g.prog.Owns(r))) { list.push_back(i); } }
		std::stable_sort(list.begin(), list.end(), [&g](int a, int b) { return g.prog.Owns(static_cast<Weapon>(a)) && !g.prog.Owns(static_cast<Weapon>(b)); });
	}
	else
	{
		for (int i = 0; i <= kShoreBosses; ++i) { list.push_back(i); }
		for (int i = kShoreBosses + 1; i < kWeapons; ++i) { if (g.prog.Owns(static_cast<Weapon>(i))) { list.push_back(i); } }
	}
	constexpr int rows = 13;
	const int sheets = (static_cast<int>(list.size()) + rows - 1) / rows;
	sheet = std::clamp(sheet, 0, sheets - 1);
	if (std::find(list.begin(), list.end(), pick) == list.end()) { pick = list.front(); }
	for (int n = 0; n < rows && n + sheet * rows < static_cast<int>(list.size()); ++n)
	{
		const int i = list[static_cast<size_t>(n + sheet * rows)];
		const Weapon wp = static_cast<Weapon>(i);
		const bool own = g.prog.Owns(wp);
		const char* worn = g.prog.slots[0] == wp ? "Slot 1" : (g.prog.slots[1] == wp ? "Slot 2" : (g.prog.ranged == wp ? "Ranged" : ""));
		if (Button(300 + i, 90.f, 130.f + 60.f * static_cast<float>(n), 520.f, 53.f, own || onlyRanged ? GetWeapon(wp).name : GetBoss(static_cast<Boss>(i - 1)).name, own ? worn : onlyRanged ? "Not found" : "Undefeated", pick == i, !own)) { pick = i; }
		if (own) { DrawArm(canvas, wp, 372.f, 140.f + 60.f * static_cast<float>(n), 118.f, 33.f, pick == i ? kPaper : kBronze.Dim(0.85f)); }
		if (focus == 300 + i) { pick = i; }
	}
	if (sheets > 1)
	{
		if (Button(290, 90.f, 914.f, 250.f, 48.f, "Previous", "", false, sheet == 0) && sheet > 0) { --sheet; pick = list[static_cast<size_t>(sheet * rows)]; return; }
		if (Button(291, 360.f, 914.f, 250.f, 48.f, "Next", Num(sheet + 1) + " of " + Num(sheets), false, sheet == sheets - 1) && sheet < sheets - 1) { ++sheet; pick = list[static_cast<size_t>(sheet * rows)]; return; }
	}
	if (Button(292, 90.f, 968.f, 520.f, 48.f, onlyRanged ? "All weapons" : "Ranged weapons", {}, onlyRanged)) { onlyRanged = !onlyRanged; sheet = 0; pick = onlyRanged && g.prog.ranged != Weapon::Count ? static_cast<int>(g.prog.ranged) : 0; return; }
	const float x = 670.f, pw = w - x - 90.f;
	Panel(x, 130.f, pw, 886.f, 0.75f);
	const Weapon wp = static_cast<Weapon>(pick);
	const float tx = x + 40.f, tw = pw - 80.f;
	float y = 156.f;
	if (!g.prog.Owns(wp) && IsRanged(wp) && !IsTrophy(wp))
	{
		DrawArm(canvas, wp, tx + tw - 330.f, y - 8.f, 330.f, 66.f, kBronze);
		canvas.Text(tx, y, 44.f, GetWeapon(wp).name, kPaper, Align::Left, Face::Title); y += 62.f;
		y += RangedLines(g, wp, tx, y, tw);
		y += canvas.Para(tx, y, tw, 25.f, GetWeapon(wp).text, kPaper) + 18.f;
		if (const char* note = SignNote(wp); *note) { y += canvas.Para(tx, y - 12.f, tw, 23.f, note, kRed); }
		canvas.Text(tx, y, 25.f, "Where", kBronze, Align::Left, Face::Bold); y += 36.f;
		y += canvas.Para(tx, y, tw, 25.f, std::string(GetArm(wp).source) + ", " + GetRegion(GetArm(wp).region).name, kDim);
		if (*AlsoFrom(wp)) { canvas.Para(tx, y + 6.f, tw, 25.f, AlsoFrom(wp), kDim); }
		return;
	}
	if (!g.prog.Owns(wp))
	{
		const BossDef& b = GetBoss(static_cast<Boss>(pick - 1));
		canvas.Text(tx, y, 44.f, b.name, kPaper, Align::Left, Face::Title);
		canvas.Text(tx, y + 58.f, 25.f, std::string(b.title) + ", " + GetRegion(b.region).name, kBronze);
		canvas.Para(tx, y + 104.f, tw, 25.f, b.lesson, kDim);
		canvas.Para(tx, y + 200.f, tw, 25.f, "Defeat this guardian once to keep their weapon and their transformation for good.", kDim);
		return;
	}
	const WeaponDef& d = GetWeapon(wp);
	Mastery& m = g.prog.mastery[pick];
	DrawArm(canvas, wp, tx + tw - 330.f, y - 8.f, 330.f, 66.f, kBronze);
	canvas.Text(tx, y, 44.f, d.name, kPaper, Align::Left, Face::Title); y += 60.f;
	const bool fires = IsRanged(wp);
	if (fires) { y += RangedLines(g, wp, tx, y, tw); }
	y += canvas.Para(tx, y, tw, 25.f, d.text, fires ? kPaper : kDim) + 12.f;
	if (const char* note = SignNote(wp); *note) { y += canvas.Para(tx, y - 6.f, tw, 23.f, note, kRed) + 6.f; }
	canvas.Text(tx, y, 25.f, std::string("Awakening: ") + d.awakening, kSky, Align::Left, Face::Bold); y += 46.f;
	float bx = tx;
	for (int s = 0; s < 3; ++s)
	{
		if (!FitsSlot(s, wp)) { continue; }
		const bool here = g.prog.Slot(s) == wp;
		static const char* into[3] = {"Equip in slot 1", "Equip in slot 2", "Ranged slot"};
		if (Button(200 + s, bx, y, 300.f, 54.f, into[s], here ? "Worn" : "", here)) { if (!here) { g.Equip(s, wp); } }
		bx += 320.f;
	}
	y += 84.f;
	canvas.Text(tx, y, 30.f, "Mastery", kPaper, Align::Left, Face::Title); y += 46.f;
	const auto goal = [&](bool done, const std::string& text, const std::string& side)
	{
		canvas.Ring(tx + 13.f, y + 15.f, 10.f, 2.5f, done ? kTeal : kFaint);
		if (done) { canvas.Disc(tx + 13.f, y + 15.f, 6.f, kTeal); }
		canvas.Text(tx + 40.f, y, 25.f, text, done ? kPaper : kDim); canvas.Text(tx + tw, y, 25.f, side, done ? kTeal : kDim, Align::Right, Face::Bold); y += 42.f;
	};
	goal(m.foes >= kMasteryFoes, fires ? "Defeat five foes with full, steady shots or unheard" : "Finish five foes with its heavy attack", Num(std::min(m.foes, kMasteryFoes)) + " of 5");
	goal(m.counter, fires ? "Hit an elite while they wind up a blow" : "Counter an elite with it", m.counter ? "Done" : "");
	goal(m.TrialDone(wp), d.trial, m.TrialDone(wp) ? "Done" : "Best " + Num(m.best) + " of " + Num(d.trialGoal));
	y += 14.f;
	const bool done = m.Done(wp);
	canvas.Text(tx, y, 30.f, "Final modifier", done ? kPaper : kFaint, Align::Left, Face::Title);
	canvas.Text(tx + tw, y + 6.f, 22.f, done ? "Pick one" : "Unlocked by mastery", kDim, Align::Right); y += 46.f;
	for (int k = 0; k < 2; ++k) { if (Button(210 + k, tx, y, tw, 54.f, d.mods[k].name, d.mods[k].text, done && m.modifier == k + 1, !done)) { g.SetModifier(wp, m.modifier == k + 1 ? 0 : k + 1); } y += 62.f; }
	if (Button(220, tx, y, tw, 54.f, std::string(fires ? "Alternate shot: " : "Alternate finisher: ") + d.altFinisher, done ? (m.alternate ? "On" : "Off") : "", done && m.alternate, !done)) { g.SetAlternate(wp, !m.alternate); }
	Hint("Loadouts change at shrines, or where you have just won a trophy.");
}
void Screens::GearPage(Game& g)
{
	Back0();
	if (Tabs()) { return; }
	Wardrobe& k = g.prog.wardrobe;
	const auto Rank = [](int r) { return r > 0 ? " +" + Num(r) : std::string(); };
	const auto Whole = [](float v) { return Num(static_cast<int>(std::lround(v * 100.f))) + "%"; };
	canvas.Text(90.f, 116.f, 24.f, Num(k.silver) + " silver     " + Num(k.salvage) + " salvage     " + Num(k.ingots) + " ingots", kBronze, Align::Left, Face::Bold);
	canvas.Text(w - 90.f, 116.f, 24.f, "Worn protection " + Whole(k.Protection()), kDim, Align::Right);

	// What is worn, slot by slot, and the two weapons in hand.
	for (int i = 0; i < kGearSlots; ++i)
	{
		const int s = k.worn[i];
		if (Button(100 + i, 90.f, 170.f + 74.f * static_cast<float>(i), 480.f, 64.f, SlotName(static_cast<GearSlot>(i)), s < 0 ? "Bare" : GetSet(static_cast<ArmorSet>(s)).piece[i] + Rank(k.rank[s][i]), pick == i)) { pick = i; }
		if (focus == 100 + i && pick != i) { pick = i; if (s >= 0) { gearSet = s; } }
	}
	canvas.Text(90.f, 486.f, 26.f, "Weapons", kPaper, Align::Left, Face::Title);
	for (int i = 0; i < 3; ++i)
	{
		const Weapon wp = g.prog.Slot(i);
		const bool any = wp != Weapon::Count;
		if (Button(110 + i, 90.f, 526.f + 74.f * static_cast<float>(i), 480.f, 64.f, any ? GetWeapon(wp).name + Rank(k.edge[static_cast<int>(wp)]) : "Empty", i == 2 ? "Ranged" : i ? "Slot 2" : "Slot 1", pick == 4 + i, !any)) { pick = 4 + i; }
		if (focus == 110 + i && any) { pick = 4 + i; }
	}
	const float x = 1010.f, pw = w - x - 90.f, tx = x + 36.f, tw = pw - 72.f;
	Panel(x, 170.f, pw, 800.f, 0.75f);
	float y = 196.f;
	const bool smith = g.AtSmith();
	const auto Improve = [&](int rank, const std::string& now, const std::string& then, bool can) -> bool
	{
		for (int i = 0; i < kTopRank; ++i) { canvas.Box(tx + static_cast<float>(i) * (tw / 10.f), y, tw / 10.f - 6.f, i == 2 || i == 5 || i == 9 ? 14.f : 8.f, i < rank ? kBronze : kSlate); }
		y += 34.f;
		if (rank >= kTopRank) { canvas.Text(tx, y, 25.f, "It cannot be made better.", kDim); y += 50.f; return false; }
		const Cost c = RankCost(rank + 1);
		canvas.Text(tx, y, 25.f, now + "  to  " + then, kSky, Align::Left, Face::Bold); y += 38.f;
		canvas.Text(tx, y, 24.f, Num(c.silver) + " silver", k.silver >= c.silver ? kPaper : kRed); canvas.Text(tx + 190.f, y, 24.f, Num(c.salvage) + " salvage", k.salvage >= c.salvage ? kPaper : kRed);
		if (c.ingots) { canvas.Text(tx + 380.f, y, 24.f, Num(c.ingots) + (c.ingots > 1 ? " ingots" : " ingot"), k.ingots >= c.ingots ? kPaper : kRed); }
		y += 44.f;
		const bool go = Button(300, tx, y, tw, 56.f, "Improve to +" + Num(rank + 1), smith ? "" : "Find a smith", false, !smith || !can);
		y += 76.f;
		return go;
	};
	if (pick >= 4)
	{
		const Weapon wp = g.prog.Slot(std::clamp(pick - 4, 0, 2));
		if (wp == Weapon::Count) { canvas.Para(tx, y, tw, 25.f, "Each guardian leaves a weapon behind.", kDim); return; }
		const int rank = k.edge[static_cast<int>(wp)];
		canvas.Text(tx, y, 42.f, GetWeapon(wp).name + Rank(rank), kPaper, Align::Left, Face::Title); y += 62.f;
		DrawArm(canvas, wp, tx, y - 6.f, tw, 78.f, kBronze); y += 88.f;
		y += canvas.Para(tx, y, tw, 25.f, GetWeapon(wp).text, kDim) + 20.f;
		if (const char* note = SignNote(wp); *note) { y += canvas.Para(tx, y - 12.f, tw, 23.f, note, kRed); }
		if (Improve(rank, Whole(k.Bite(wp)) + " damage", Whole(k.Bite(wp) + 0.03f), k.CanHone(wp))) { g.Hone(wp); }
		Hint("Smiths and shrines improve what you carry. Garrison strongboxes hold silver, salvage and ingots.");
		return;
	}
	const GearSlot part = static_cast<GearSlot>(std::clamp(pick, 0, kGearSlots - 1));
	const int si = static_cast<int>(part);
	int row = 0;
	bool found = false;
	for (int s = 0; s < kSets; ++s)
	{
		if (!k.Owns(static_cast<ArmorSet>(s), part)) { continue; }
		found = found || s == gearSet;
		if (Button(200 + s, 600.f, 170.f + 66.f * static_cast<float>(row), 380.f, 58.f, GetSet(static_cast<ArmorSet>(s)).piece[si] + Rank(k.rank[s][si]), k.worn[si] == s ? "Worn" : "", gearSet == s)) { gearSet = s; }
		if (focus == 200 + s) { gearSet = s; found = true; }
		++row;
	}
	if (!row)
	{
		canvas.Text(tx, y, 42.f, SlotName(part), kPaper, Align::Left, Face::Title); y += 62.f;
		static const char* where[kGearSlots] = {"Lookouts keep headgear", "Supply camps keep bracers", "Checkpoints keep boots", "Fortresses keep chest armor"};
		canvas.Para(tx, y, tw, 25.f, std::string(where[si]) + " in their strongboxes. The captain carries the key, and there is always a second one.", kDim);
		return;
	}
	if (!found) { for (int s = 0; s < kSets; ++s) { if (k.Owns(static_cast<ArmorSet>(s), part)) { gearSet = s; break; } } }
	const ArmorSet set = static_cast<ArmorSet>(gearSet);
	const SetDef& d = GetSet(set);
	const int rank = k.rank[gearSet][si];
	const bool on = k.worn[si] == gearSet;
	canvas.Text(tx, y, 42.f, d.piece[si] + Rank(rank), kPaper, Align::Left, Face::Title); y += 58.f;
	canvas.Text(tx, y, 25.f, std::string(WeightName(d.weight)) + (d.weight == Weight::Light ? ". Quiet" : d.weight == Weight::Medium ? ". Balanced" : ". Steady, and loud"), kBronze); y += 38.f;
	const float mine = Wardrobe::Guard(set, part, rank);
	std::string side = "Takes " + Num(static_cast<int>(std::lround(mine * 1000.f)) / 10) + "." + Num(static_cast<int>(std::lround(mine * 1000.f)) % 10) + "% off every blow";
	canvas.Text(tx, y, 25.f, side, kPaper); y += 36.f;
	if (!on)
	{
		const int other = k.worn[si];
		const float theirs = other >= 0 ? Wardrobe::Guard(static_cast<ArmorSet>(other), part, k.rank[other][si]) : 0.f, gap = (mine - theirs) * 100.f;
		char b[64];
		std::snprintf(b, sizeof(b), "%+.1f%% against what you wear", static_cast<double>(gap));
		canvas.Text(tx, y, 25.f, b, gap >= 0.f ? kGreen : kRed); y += 36.f;
	}
	y += 14.f;
	if (Button(301, tx, y, tw, 56.f, on ? "Take it off" : "Wear it")) { g.Wear(set, part, !on); }
	y += 82.f;
	char now[32], then[32];
	std::snprintf(now, sizeof(now), "%.1f%%", static_cast<double>(mine * 100.f)); std::snprintf(then, sizeof(then), "%.1f%%", static_cast<double>(Wardrobe::Guard(set, part, rank + 1) * 100.f));
	if (Improve(rank, now, then, k.CanRaise(set, part))) { g.Raise(set, part); }
	const int n = k.Count(set);
	canvas.Text(tx, y, 30.f, d.name, kPaper, Align::Left, Face::Title); canvas.Text(tx + tw, y + 4.f, 24.f, Num(n) + " of 4 worn", kDim, Align::Right); y += 46.f;
	canvas.Text(tx, y, 25.f, "2", n >= 2 ? kTeal : kFaint, Align::Left, Face::Bold); y += canvas.Para(tx + 36.f, y, tw - 36.f, 25.f, d.two, n >= 2 ? kPaper : kDim) + 10.f;
	canvas.Text(tx, y, 25.f, "4", n >= 4 ? kTeal : kFaint, Align::Left, Face::Bold); canvas.Para(tx + 36.f, y, tw - 36.f, 25.f, d.four, n >= 4 ? kPaper : kDim);
	Hint("Smiths and shrines improve what you carry. Garrison strongboxes hold silver, salvage and ingots.");
}
void Screens::ArtsPage(Game& g)
{
	Back0();
	if (Tabs()) { return; }
	const auto known = [&](int i) { return g.book.Has(GetArt(i).ability); };
	for (int i = 0; i < 10; ++i)
	{
		const SkillNode& n = g.graph.At(g.graph.NodeOf(GetArt(i).ability));
		int at = -1; for (int k = 0; k < 4; ++k) { if (g.prog.arts[k] == i) { at = k; } }
		if (Button(100 + i, 90.f, 140.f + 70.f * static_cast<float>(i), 620.f, 62.f, n.name, known(i) ? (at >= 0 ? "Slot " + Num(at + 1) : "") : "Spirit tier " + Num(n.tier), pick == i, !known(i))) { pick = i; }
		if (focus == 100 + i) { pick = i; }
	}
	pick = std::clamp(pick, 0, 9);
	const float x = 780.f, pw = w - x - 90.f;
	Panel(x, 140.f, pw, 560.f, 0.75f);
	const ArtDef& d = GetArt(pick);
	canvas.Text(x + 40.f, 170.f, 44.f, g.graph.At(g.graph.NodeOf(d.ability)).name, kPaper, Align::Left, Face::Title);
	float y = 236.f;
	y += canvas.Para(x + 40.f, y, pw - 80.f, 26.f, d.text, kDim) + 18.f;
	char b[96];
	std::snprintf(b, sizeof(b), "Ready again after %.1f seconds", static_cast<double>(d.cooldown / g.book.Mul(Stat::ArtCooldown)));
	canvas.Text(x + 40.f, y, 25.f, b, kSky); y += 60.f;
	if (known(pick)) { for (int k = 0; k < 4; ++k) { const bool here = g.prog.arts[k] == pick; if (Button(200 + k, x + 40.f + 220.f * static_cast<float>(k % 2), y + 66.f * static_cast<float>(k / 2), 205.f, 56.f, "Slot " + Num(k + 1), here ? "Set" : "", here)) { g.EquipArt(k, here ? -1 : pick); } } }
	else { canvas.Para(x + 40.f, y, pw - 80.f, 26.f, "Learn it on the Spirit path of the skill map.", kDim); if (Button(210, x + 40.f, y + 60.f, 360.f, 56.f, "Show it on the skill map")) { const int at = g.graph.NodeOf(d.ability); Open(Page::Skills); node = at; viewX = g.graph.At(at).x; viewY = g.graph.At(at).y; viewZoom = 3.f; return; } }
	Hint("Arts are cast with 1 to 4, or the directional pad.");
}
void Screens::JournalPage(Game& g)
{
	Back0();
	if (Tabs()) { return; }
	std::vector<const QuestDef*> list;
	for (int pass = 0; pass < 2; ++pass) { for (const QuestDef& d : g.quests.defs) { if (pass ? g.quests.Done(d.id) : g.quests.Active(d.id)) { list.push_back(&d); } } }
	const int rows = 12;
	pick = std::clamp(pick, 0, std::max(0, static_cast<int>(list.size()) - 1));
	scroll = std::clamp(scroll, std::max(0, pick - rows + 1), std::max(0, std::min(pick, static_cast<int>(list.size()) - rows)));
	if (in->wheel != 0.f && list.size() > static_cast<size_t>(rows)) { pick = std::clamp(pick - (in->wheel > 0.f ? 1 : -1), 0, static_cast<int>(list.size()) - 1); focus = 100 + pick; }
	for (int i = scroll; i < static_cast<int>(list.size()) && i < scroll + rows; ++i)
	{
		const QuestDef& d = *list[static_cast<size_t>(i)];
		if (Button(100 + i, 90.f, 140.f + 66.f * static_cast<float>(i - scroll), 620.f, 58.f, d.name, g.quests.Done(d.id) ? "Done" : (g.prog.tracked == d.id ? "Tracked" : ""), pick == i)) { pick = i; }
		if (focus == 100 + i) { pick = i; }
	}
	if (list.empty()) { canvas.Text(90.f, 150.f, 27.f, "No quests yet.", kDim); return; }
	const QuestDef& d = *list[static_cast<size_t>(pick)];
	const float x = 780.f, pw = w - x - 90.f;
	Panel(x, 140.f, pw, 800.f, 0.75f);
	canvas.Text(x + 40.f, 166.f, 42.f, d.name, kPaper, Align::Left, Face::Title);
	const char* kinds[] = {"Main story", "Story of the region", "Side story"};
	canvas.Text(x + 40.f, 222.f, 24.f, std::string(kinds[static_cast<int>(d.kind)]) + ", " + GetRegion(d.region).name, kBronze);
	const QuestSave* s = g.quests.State(d.id);
	float y = 272.f;
	const bool done = g.quests.Done(d.id);
	for (size_t i = 0; i < d.steps.size() && (done || static_cast<int>(i) <= s->step); ++i)
	{
		const bool past = done || static_cast<int>(i) < s->step;
		canvas.Ring(x + 54.f, y + 15.f, 9.f, 2.5f, past ? kTeal : kBronze); if (past) { canvas.Disc(x + 54.f, y + 15.f, 5.f, kTeal); }
		y += canvas.Para(x + 80.f, y, pw - 130.f, 25.f, past ? std::string(d.steps[i].text) : g.quests.Line(d.id), past ? kFaint : kPaper) + 8.f;
	}
	if (done && !d.change.empty()) { y += 16.f; canvas.Text(x + 40.f, y, 24.f, "What changed", kBronze, Align::Left, Face::Bold); canvas.Para(x + 40.f, y + 36.f, pw - 80.f, 25.f, d.change, kDim); }
	if (!done)
	{
		const bool on = g.prog.tracked == d.id;
		if (Button(200, x + 40.f, 860.f, 260.f, 56.f, on ? "Stop tracking" : "Track", {}, on)) { g.prog.tracked = on ? std::string() : d.id; g.wantSave = true; }
		const std::vector<Vec3> at = g.quests.Markers(d.id);
		if (!at.empty() && Button(201, x + 320.f, 860.f, 260.f, 56.f, "Show on map")) { const Vec3 p = at[0]; Open(Page::Map); mapX = p.x / kM; mapY = p.y / kM; mapZoom = 0.8f; return; }
	}
}
} // namespace ab
