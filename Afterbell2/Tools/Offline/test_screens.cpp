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
	Menus(d); SkillMap(d); WorldMap(d); Settings(d); Hands_(d); Show(d); Powers(d);
	for (const std::string& id : d.sounds) { bool found = false; for (const SoundDef& s : Sounds()) { found = found || id == s.id; } CHECKM(found, "no sound called %s", id.c_str()); }
	return Done("screens");
}
