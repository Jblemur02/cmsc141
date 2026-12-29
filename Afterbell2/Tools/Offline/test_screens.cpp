// Every page by keyboard, gamepad and mouse, the settings, the control map, and what the effects draw.
#include "ab/Fx.h"
#include "ab/Screens.h"
#include "ab/Sound.h"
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
};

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
			for (const Page p : {Page::Keys, Page::Supply}) { g.atStall = p == Page::Supply ? "gunsmith" : ""; s.Home(p); d.Idle(3); CHECKM(d.Crossed("page") == 0, "page %d, text %.1f, %s", static_cast<int>(p), static_cast<double>(size), pad ? "gamepad" : "keyboard"); g.atStall.clear(); s.Home(Page::None); }
		}
	}
	d.prefs.Reset(); d.pad = false; d.wants.clear();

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

int main()
{
	Desk d;
	Menus(d); SkillMap(d); WorldMap(d); Settings(d); Hands_(d); Guardian(d); Show(d); Shooting(d);
	for (const std::string& id : d.sounds) { bool found = false; for (const SoundDef& s : Sounds()) { found = found || id == s.id; } CHECKM(found, "no sound called %s", id.c_str()); }
	return Done("screens");
}
