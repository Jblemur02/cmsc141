#pragma once
#include "ab/Canvas.h"
#include "ab/Prefs.h"
#include <functional>

namespace ab
{
enum class Page : uint8_t { None, Title, Slots, System, Skills, Map, Trophies, Arts, Journal, Options, Keys, Shrine, Travel, Rematch, Choice, Credits, Gear, Stash, Trade, Supply, Count };

/** What the host saw this frame. Keys use Unreal's FKey names. Positions are in page units, 1080 tall. */
struct UiInput
{
	std::vector<std::string> pressed, down;
	float px = -1.f, py = -1.f, wheel = 0.f;
	float lx = 0.f, ly = 0.f, rx = 0.f, ry = 0.f, zoom = 0.f;  // sticks (up positive) and triggers
	bool gamepad = false;
	bool Has(std::string_view k) const { for (const std::string& s : pressed) { if (s == k) { return true; } } return false; }
	bool Down(std::string_view k) const { for (const std::string& s : down) { if (s == k) { return true; } } return false; }
};
struct SlotInfo { bool used = false, damaged = false; std::string title, detail; };
enum class Want : uint8_t { New, Load, Save, Erase, Export, Import, ToTitle, Quit, ApplyPrefs, Unpause };
struct Request { Want want; int slot = 0; };

/**
 * Every screen and the whole head-up display. Runs in immediate mode: one call per frame reads input, talks to the game
 * and fills the canvas. Navigation works the same for mouse, keys and gamepad.
 */
class AFTERBELLRULES_API Screens
{
public:
	static constexpr int kSlots = 3;
	Canvas canvas;
	SlotInfo slots[kSlots];
	int slot = 0;
	bool streamed = false;           // shown in a browser: adds a pause button, hides quit and window options
	std::string version;
	std::vector<Request> wants;      // drained by the host
	std::vector<const char*> sounds; // drained by the host
	bool loading = false;            // a destination is streaming in

	void Open(Page p);
	void Back();
	void Home(Page p) { stack.clear(); if (p != Page::None) { stack.push_back(p); } Fresh(); }
	Page Now() const { return stack.empty() ? Page::None : stack.back(); }
	bool Menu() const { return !stack.empty(); }
	/** Play stands still while any menu is open. */
	bool Pauses() const { return Menu(); }
	bool Typing() const { return typing; }
	bool Capturing() const { return capture >= 0; }
	/** `aspect` is width over height of the picture. */
	void Frame(float dt, Game& g, Prefs& p, const UiInput& in, float aspect, const Canvas::Ruler* ruler);
	/** A slow look over the rooftops while the title is up. */
	static void TitleView(double seconds, const World& world, Vec3& eye, float& yaw, float& pitch);
	/** Where the camera stands while the gear page shows him in its window. False when it stays where it is. `fov` is vertical. */
	bool Mirror(const Game& g, Vec3& eye, float& yaw, float& pitch, float& fov) const;
	/** Where a world point lands on the page. False when it is behind the camera. */
	bool Project(const Game& g, const Vec3& p, float& x, float& y) const;
	/** Square map picture, north up, sRGB bytes with alpha. */
	static std::vector<uint8_t> MapPicture(int size);

	// Skill map view, public so tests can look at it.
	int node = -1, chart = 0;                      // picking a node of the other chart turns to it
	float viewX = 0.f, viewY = 0.f, viewZoom = kFitZoom;
	std::string search;
	int schoolMask = (1 << kSchools) - 1;          // one bit a school
	int stateMask = 0;                             // one bit for each NodeState. None set shows all of them
	bool onlyAbilities = false;
	int nodesDrawn = 0, tagsDrawn = 0;
	bool byKind = false;                           // the journal goes by the kind of a quest, and not by its region
	uint64_t folds = 0u;                           // groups of the journal that are not as they were at first: 32 bits for open or shut, 32 for what is done in them
	static constexpr float kFitZoom = 1.12f;       // a whole chart
	static constexpr float kMaxZoom = 14.f;
	/** The page about one element, on the Spirit tab. */
	void ShowElement(Element e) { Open(Page::Arts); pick = 10 + static_cast<int>(e); focus = 300 + static_cast<int>(e); }
	/** Where the name of a guardian stood in the last frame, and where he stood himself, for tests. Empty when there was none. */
	/** How strongly the blow of this foe was announced at the edge in the last frame, 0..1. */
	float Warned(int foe) const { for (const Comer& s : hints) { if (s.foe == foe) { return s.show; } } return 0.f; }
	struct Plate { float x0 = 0.f, y0 = 0.f, x1 = 0.f, y1 = 0.f; } plate, giant;
	/** Presses a focusable item by its label, for tests. */
	bool Press(std::string_view label) { force = std::string(label); return true; }
	const std::vector<std::string>& Labels() const { return labels; }
	int Focus() const { return focus; }

private:
	struct Comer { int foe; float show; bool red; };
	std::vector<Comer> hints;
	struct Item { int id; float x, y, w, h; bool grabX; };
	struct Toast { std::string a, b; float t = 0.f; Ink c; };
	struct Card { std::string a, b; float t = 0.f; bool big = false; int side = 0; float slip = 0.f; };
	struct Asked { std::string title, text, yes; std::function<void()> act; };

	void Fresh() { focus = -1; items.clear(); prev.clear(); scroll = 0; typing = false; capture = -1; settle = 2; }
	bool Item_(int id, float x, float y, float w, float h, bool& lit, bool grabX = false);
	bool Button(int id, float x, float y, float w, float h, std::string_view label, std::string_view side = {}, bool on = false, bool dead = false);
	bool Hot(float x, float y, float iw, float h) const { return in->px >= x && in->px < x + iw && in->py >= y && in->py < y + h; }
	void Navigate(float dt);
	void Sound(const char* s) { if (sounds.size() < 4) { sounds.push_back(s); } }
	void Panel(float x, float y, float w, float h, float a = 0.92f);
	void Head(std::string_view title, std::string_view hint = {});
	void Back0() { canvas.Box(0.f, 0.f, w, 1080.f, {0.035f, 0.055f, 0.062f, 0.93f}); }
	/** The same, but for a window in it. No width, no window. ScreensMirror.cpp */
	void Cover(float x, float y, float gw, float gh);
	bool Tabs();
	void Hint(std::string_view text);
	std::string KeyOf(Bind b) const;
	std::string Keyed(std::string s) const;
	void Still(const Game& g);
	void Take(Game& g);

	void Hud(float dt, Game& g);
	void Feed(float dt, Game& g);
	/** The name of a guardian when his fight begins: beside him and never on him. False when this card is about something else. ScreensTitle.cpp */
	bool Nameplate(const Game& g, Card& c, float a);
	void Compass(const Game& g);
	void Emblem(int element, float x, float y, float r, const Ink& c);
	void Horse(float x, float y, float r, const Ink& c);
	static const Ink& Tone(int element);
	// ScreensPowers.cpp
	std::string FormLine(const Game& g, int e) const;
	void DialForm(const Game& g, int e);
	void Powers(const Game& g, float& ty);
	/** How far the foot of the element pages moves down for large text. The same for all eight, so nothing jumps. */
	float ElementDrop(const Game& g) const;
	void ElementStrip(Game& g, float drop);
	void ElementEntry(Game& g, int e, float drop);
	/** The head of one of the six in profile, facing right. */
	void Beast(Mount m, float x, float y, float r, const Ink& c);
	void Wind(const Game& g, float dt);
	void Dial(const Game& g);
	void Stirrup(const Game& g);
	void Traces(const Game& g);
	void Sneak(const Game& g);
	void Wards(const Game& g);           // ScreensWards.cpp
	void Bars(const Game& g);
	/** Whoever is about to strike from outside the picture, as a mark on the side he is on. ScreensTitle.cpp */
	void Warn(const Game& g, float dt);
	void Captions(const Game& g);        // this and the next in ScreensRoad.cpp
	void Barter(const Game& g);
	/** Where the merchant's card begins, or the right edge. Words in the middle keep out of it. */
	float CardLeft(const Game& g) const { return g.barter >= 0 && !g.StallHere().Open() ? w - 700.f : w; }
	void AmmoMark(Ammo a, float x, float y, float r, const Ink& c);
	void Reticle(const Game& g);
	void ReachHints(const Game& g, float x, float y, float s, float& ty);   // ScreensReach.cpp
	void Pouch(const Game& g);
	float RangedLines(const Game& g, Weapon wp, float x, float y, float tw);
	float Shelf(Game& g, float y);
	void TitlePage(Game& g);
	void SlotsPage(Game& g);
	void SystemPage(Game& g);
	void SkillsPage(float dt, Game& g);
	void MapPage(float dt, Game& g);
	void TrophyPage(Game& g);
	// Gear, stash and trader. ScreensGear.cpp.
	void GearPage(Game& g);
	/** Which of the three columns has the focus. */
	int GearSide() const { return focus >= 1000 ? 1 : focus >= 300 ? 2 : 0; }
	void GearItem(Game& g, float x, float pw, bool act);
	void GearSmith(Game& g, float tx, float y, float tw, float end);
	void GearLook(Game& g, float tx, float y, float tw, float end);
	void StashPage(Game& g);
	void TradePage(Game& g);
	std::string Fit(std::string_view s, float most, float size, Face f = Face::Body) const;
	void Pips(float x, float y, float r, Rarity t);
	bool Slab(int id, float x, float y, float bw, float h, std::string_view over, std::string_view label, std::string_view side, Rarity t, bool on, bool dead = false);
	/** Registers `n` rows of which only some fit, and moves on when the chosen one leaves the window. */
	void Roll_(int which, int id, int n, int shown, float x, float y, float bw, float pitch);
	float Lines(float x, float y, float most, float end, const Wardrobe& before, const Wardrobe& after, Weapon was, Weapon now);
	float PerkRows(float x, float y, float most, float end, const Traits& t);
	bool Steered() const { return navX != 0 || navY != 0; }
	int gearItem = -1, gearMode = 0, gearSide = 0, listTop[2] = {0, 0};
	void ArtsPage(Game& g);
	void JournalPage(Game& g);
	float QuestText(const Game& g, const QuestDef& d, float x, float y, float pw, int skip, bool draw);
	void OptionsPage();
	void KeysPage();
	void ShrinePage(Game& g);
	void TravelPage(Game& g);
	void RematchPage(Game& g);
	// ScreensStory.cpp
	void ChoicePage(Game& g);
	void OfferPage(Game& g);
	void DoubtPage(Game& g);
	bool shots = false;                  // a trader shows his arrows, and not his cloth
	bool every = false;                  // the weapon page shows all 150
	void Whereabouts(Game& g, Weapon wp, float x, float y, float tw);
	void CreditsPage();
	void AskPage();

	std::vector<Page> stack;
	std::vector<Item> items, prev;
	std::vector<std::string> labels;
	std::string force;
	std::vector<Toast> toasts;
	std::vector<Card> cards;
	Card talk;
	float wordsTop = 1080.f;             // the captions reach up to here. What is said stands above them
	Asked ask;
	const UiInput* in = nullptr;
	Prefs* prefs = nullptr;
	float w = 1920.f, clock = 0.f, lastX = -1.f, lastY = -1.f, repeat = 0.f, repeatNode = 0.f, hurt = 0.f, hurtT = 0.f, lastHp = 1.f, gripT = 0.f, windT = 0.f, fade = 0.f;
	int focus = -1, navX = 0, navY = 0, stepX = 0, scroll = 0, capture = -1, pick = 0, group = 0, slotMode = 0, settle = 0, askSide = 1;
	int sheet = 0;                       // which page of a long list
	bool onlyRanged = false;             // the weapon page shows what is fired and thrown
	int shotsSeen = 0;                   // the keys are explained until she has loosed twice
	float lastShot = 0.f;
	bool ok = false, click = false, held = false, dragging = false, back = false, typing = false;
	float dragX = 0.f, dragY = 0.f, dragged = 0.f;
	float glassX = 0.f, glassY = 0.f, glassW = 0.f, glassH = 0.f;  // the window he is seen through
	float turned = 0.f, turnedAt = 0.f;  // how far he was turned in it, and when
	// Cached route for the selected node, and what every node costs from here.
	int routeFor = -2, routeBosses = -1, turnedFor = -1;
	std::vector<uint8_t> routeOwned;
	SkillRoute route;
	std::vector<int> refund, costs;
	// World map view, in metres.
	float mapX = 0.f, mapY = 0.f, mapZoom = 0.f;
	std::string mapPick;
	int menuTab = 0;
};
} // namespace ab
