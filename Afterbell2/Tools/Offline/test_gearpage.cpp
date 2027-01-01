// The gear page, the stash and the trader's cloth, driven by keys, by mouse and by label.
#include "ab/Cast.h"
#include "ab/Screens.h"
#include "ab/Sound.h"
#include "rig.h"
#include "type.h"
#include <set>
using namespace ab;

namespace
{
struct Table : Rig
{
	TypeRuler ruler{AB_ROOT};
	Prefs prefs;
	Screens s;
	float aspect = 16.f / 9.f;
	bool pad = false;
	std::set<std::string> sounds;
	Table() { g.NewGame(); g.SkipIntro(); Run(0.2f); d.ClearFoes(); }
	Wardrobe& W() { return g.prog.wardrobe; }
	void Frame(std::vector<std::string> pressed = {}, UiInput u = {})
	{
		u.pressed = std::move(pressed); u.gamepad = pad;
		s.Frame(0.0166f, g, prefs, u, aspect, &ruler);
		for (const char* c : s.sounds) { sounds.insert(c); }
		s.sounds.clear(); s.wants.clear();
		for (Note& n : g.notes) { said.push_back(std::move(n)); }
		g.notes.clear();
	}
	void Idle(int n = 4) { for (int i = 0; i < n; ++i) { Frame(); } }
	void Key(const char* k, int n = 1) { for (int i = 0; i < n; ++i) { Frame({k}); Idle(3); } }
	void Press(const std::string& label) { s.Press(label); Idle(3); }
	bool Has(const std::string& label) const { for (const std::string& l : s.Labels()) { if (l == label) { return true; } } return false; }
	bool Shows(const std::string& t) const { for (const Canvas::Cmd& c : s.canvas.cmds) { if (c.kind == Canvas::Kind::Text && c.text.find(t) != std::string::npos) { return true; } } return false; }
	/** Clicks the middle of the first text that reads `t`. */
	bool Click(const std::string& t)
	{
		for (const Canvas::Cmd& c : s.canvas.cmds)
		{
			if (c.kind != Canvas::Kind::Text || c.text != t) { continue; }
			UiInput u; u.px = c.x + 4.f; u.py = c.y + c.size * 0.5f;
			Frame({}, u); Frame({"LeftMouseButton"}, u); Frame({}, u); Frame({}, u);
			return true;
		}
		return false;
	}
	void Gear() { s.Home(Page::None); s.Open(Page::Gear); Idle(); }
	struct Box { float x0, x1, y0, y1; const std::string* t; };
	/** Text that leaves the page, and text that lies on other text. */
	int Faults(const char* what) const
	{
		std::vector<Box> all;
		int n = 0;
		for (const Canvas::Cmd& c : s.canvas.cmds)
		{
			if (c.kind != Canvas::Kind::Text || c.ink.a < 0.02f) { continue; }
			const float tw = ruler.Width(c.text, c.size, c.face), x0 = c.align == Align::Left ? c.x : c.align == Align::Right ? c.x - tw : c.x - tw * 0.5f;
			const Box b{x0, x0 + tw, c.y + c.size * 0.25f, c.y + c.size * 0.85f, &c.text};
			if (b.x0 < -2.f || b.x1 > 1080.f * aspect + 2.f || c.y < -2.f || c.y + c.size > 1082.f) { ++n; std::printf("  %s: '%s' leaves the page\n", what, c.text.c_str()); }
			for (const Box& o : all) { if (std::min(b.x1, o.x1) - std::max(b.x0, o.x0) > 2.f && std::min(b.y1, o.y1) - std::max(b.y0, o.y0) > 2.f) { ++n; std::printf("  %s: '%s' lies on '%s'\n", what, c.text.c_str(), o.t->c_str()); } }
			all.push_back(b);
		}
		return n;
	}
	uint32_t Give(const char* id, Rarity r) { uint32_t n = 0; for (int i = 0; i < FindCount(); ++i) { if (std::string(GetFind(i).id) == id) { W().Gain(i, r, &n); } } return n; }
};

/** Arrows and Enter alone: choose a place, choose a piece, wear it, go to the smith, raise it, take a seal's choice. */
void Keys()
{
	for (int pad = 0; pad < 2; ++pad)
	{
		Table t; Wardrobe& k = t.W();
		t.pad = pad == 1;
		const char* const up = t.pad ? "Gamepad_DPad_Up" : "Up"; const char* const down = t.pad ? "Gamepad_DPad_Down" : "Down"; const char* const left = t.pad ? "Gamepad_DPad_Left" : "Left"; const char* const right = t.pad ? "Gamepad_DPad_Right" : "Right"; const char* const enter = t.pad ? "Gamepad_FaceButton_Bottom" : "Enter";
		k.Grant(ArmorSet::NightHeron, GearSlot::Boots); k.Grant(ArmorSet::Kilnplate, GearSlot::Boots); k.worn[static_cast<int>(GearSlot::Boots)] = -1;
		k.silver = 5000; k.salvage = 200; k.ingots = 20; k.seals = 2;
		t.g.atShrine = "shrine-crownreach";
		t.s.Open(Page::Gear); t.Idle();
		CHECKM(t.s.Focus() == 100, "focus starts on %d", t.s.Focus());
		t.Key(down, 2); CHECKM(t.s.Focus() == 102, "two down is %d", t.s.Focus());
		t.Key(right); CHECKM(t.s.Focus() == 1000, "right is %d", t.s.Focus());
		t.Key(down); CHECKM(t.s.Focus() == 1001 && t.Shows("If you put it on"), "the second pair is %d", t.s.Focus());
		t.Key(enter); CHECKM(k.worn[2] == static_cast<int>(ArmorSet::Kilnplate), "worn %d", k.worn[2]);
		t.Key(up); t.Key(enter); CHECKM(k.worn[2] == static_cast<int>(ArmorSet::NightHeron), "worn %d", k.worn[2]);
		// Over to the smith. The way back leads to the piece that was chosen.
		t.Key(right); CHECKM(t.s.Focus() >= 300 && t.s.Focus() < 1000, "right of the list is %d", t.s.Focus());
		t.Key(left); CHECKM(t.s.Focus() == 1000, "back in the list on %d", t.s.Focus());
		t.Key(left); CHECKM(t.s.Focus() == 102, "back at the boots on %d", t.s.Focus());
		t.Key(right, 2);
		for (int i = 0; i < 6 && t.s.Focus() != 300; ++i) { t.Key(up); }
		CHECKM(t.s.Focus() == 300, "on %d", t.s.Focus());
		t.Key(right); t.Key(enter); CHECKM(t.Shows("Improve to +1"), "the smith's side is open");
		t.Key(down); CHECKM(t.s.Focus() == 320, "on %d", t.s.Focus());
		const int silver = k.silver; t.Key(enter); CHECKM(k.rank[0][2] == 1 && k.silver < silver, "rank %d", k.rank[0][2]);
		k.armor[0][2] = k.Of(ArmorSet::NightHeron, GearSlot::Boots); k.armor[0][2].deed = 30000; t.Idle();
		const Rarity was = k.Of(ArmorSet::NightHeron, GearSlot::Boots).rarity;
		PerkKind o[2]; CHECK(k.Offers(ArmorSet::NightHeron, GearSlot::Boots, o) == 2);
		t.Key(down, 2); CHECKM(t.s.Focus() == 331, "the second choice is %d", t.s.Focus());
		t.Key(enter);
		const Traits now = k.Of(ArmorSet::NightHeron, GearSlot::Boots);
		CHECKM(static_cast<int>(now.rarity) == static_cast<int>(was) + 1 && now.Has(o[1]) && !now.Has(o[0]) && k.seals == 1 && k.rank[0][2] == 1, "tier %d, %d seals", static_cast<int>(now.rarity), k.seals);
		CHECKM(!t.said.empty() && t.said.back().a.find("Night Heron boots") != std::string::npos, "says '%s'", t.said.empty() ? "" : t.said.back().a.c_str());
		t.Key(t.pad ? "Gamepad_FaceButton_Right" : "Escape"); CHECK(t.s.Now() != Page::Gear);
	}
}

/** The same things with the mouse, on finds: wear, lock, break up. */
void Mouse()
{
	Table t; Wardrobe& k = t.W();
	const uint32_t knot = t.Give("frost-knot", Rarity::Rare), coil = t.Give("storm-coil", Rarity::Common), saddle = t.Give("pack-saddle", Rarity::Common);
	k.salvage = 10; k.silver = 500;
	t.g.atShrine = "shrine-crownreach"; t.Gear();
	CHECK(t.Click("Left charm")); CHECKM(t.Shows("Frost knot") && t.Shows("Storm coil") && !t.Shows("Pack saddle"), "charms only");
	CHECK(t.Click("Storm coil")); CHECK(k.hung[0] == 0);
	CHECK(t.Click("Storm coil") && k.hung[0] == coil);
	CHECK(t.Click("Right charm")); CHECK(t.Click("Wear it") && k.hung[1] == knot);
	CHECK(t.Click("Take it off") && k.hung[1] == 0);
	// A locked find keeps its button dead.
	CHECK(t.Click("Lock it") && k.FindById(knot)->locked); t.Click("Break it up"); CHECK(!t.Shows("Break it up?") && k.FindById(knot));
	CHECK(t.Click("Unlock it") && !k.FindById(knot)->locked);
	CHECK(t.Click("Break it up")); t.Idle(); CHECKM(t.Shows("Break it up?") && k.FindById(knot), "it asks first");
	t.Key("Escape"); CHECK(k.FindById(knot));
	t.Press("Break it up"); CHECK(t.Shows("Break it up?")); t.Press("Break it up"); CHECKM(!k.FindById(knot) && k.salvage == 10 + GetRarity(Rarity::Rare).salvage, "%d salvage", k.salvage);
	// Bags grow by whole places.
	t.Click("Saddle"); t.Click("Pack saddle"); t.Click("Pack saddle"); CHECKM(k.hung[2] == saddle && k.BagRoom() == kBag + 4, "%d places", k.BagRoom());
	t.Click("Smith"); CHECKM(t.Shows("Places in the bag") && t.Shows("28 to 29"), "the smith shows what a rank brings"); t.Click("Improve to +1"); CHECKM(k.BagRoom() == kBag + 5, "%d places", k.BagRoom());
	// The wheel scrolls a long list, and a row further down can be chosen.
	for (int i = 0; i < kWeapons; ++i) { if (i > 0 && i <= kBosses) { t.g.prog.AwardBoss(static_cast<Boss>(i - 1)); } }
	k.silver = 9000; int owned = 0; for (int i = 0; i < kWeapons; ++i) { owned += t.g.prog.Owns(static_cast<Weapon>(i)) ? 1 : 0; }
	CHECKM(owned >= 13, "%d weapons", owned);
	t.Click("First weapon"); const std::string other = GetWeapon(Weapon::SpindleKnives).name;
	CHECK(t.Click(other)); CHECKM(t.Shows("In place of what you hold") && t.Shows("First light attack"), "weapons are compared by their blows");
	CHECK(t.Click("Take it as your first weapon")); CHECKM(t.g.prog.slots[0] == Weapon::SpindleKnives, "holds %d", static_cast<int>(t.g.prog.slots[0]));
}

/** What a page may not do: wear or change arms in a fight, forge without a smith, change arms away from a shrine. */
void Refused()
{
	Table t; Wardrobe& k = t.W();
	t.g.prog.AwardBoss(Boss::Bellkeeper); t.g.prog.AwardBoss(Boss::SilkWidow); k.Grant(ArmorSet::NightHeron, GearSlot::Head); k.Grant(ArmorSet::Mossweave, GearSlot::Head); k.Wear(ArmorSet::NightHeron, GearSlot::Head); k.silver = 5000; k.salvage = 100; k.ingots = 9; k.seals = 5;
	t.Teleport(OnLand(300.f, 100.f), 90.f); t.Run(0.3f); t.d.ClearFoes();
	t.Gear(); CHECK(!t.g.AtSmith() && !t.g.AtRack());
	t.Press("Smith"); CHECK(t.Shows("Find a smith")); t.Press("Improve to +1"); CHECK(k.rank[0][0] == 0);
	k.armor[0][0] = k.Of(ArmorSet::NightHeron, GearSlot::Head); k.armor[0][0].deed = 30000; t.Idle();
	PerkKind o[2]; k.Offers(ArmorSet::NightHeron, GearSlot::Head, o); t.Press(std::string("Rare: ") + GetPerk(o[0]).name); CHECK(k.seals == 5 && k.Of(ArmorSet::NightHeron, GearSlot::Head).rarity == Rarity::Uncommon);
	t.Press("Refrain"); t.Press("About"); t.Press("Spindle Knives"); CHECK(t.Shows("At a shrine")); t.Press("Take it as your first weapon"); CHECK(t.g.prog.slots[0] == Weapon::Refrain);
	t.d.AddFoe(Foe::Watchman, t.d.hero.pos + Vec3(300.f, 0.f, 0.f), 180.f, -1); t.Run(1.f); CHECK(t.d.InFight());
	t.Gear(); t.Press("Night Heron hood"); t.Press("Mossweave hood"); CHECK(t.Shows("Not in a fight")); t.Press("Wear it"); t.Press("Mossweave hood"); CHECKM(k.worn[0] == static_cast<int>(ArmorSet::NightHeron), "worn %d", k.worn[0]);
}

/** Looks reach the body that is drawn, without a change to what is worn. */
void Looks()
{
	Table t; Wardrobe& k = t.W();
	k.Grant(ArmorSet::NightHeron, GearSlot::Chest); k.Grant(ArmorSet::Kilnplate, GearSlot::Chest); k.Wear(ArmorSet::NightHeron, GearSlot::Chest); k.rank[0][3] = 6;
	Cast cast; cast.Tick(0.016f, t.g);
	const auto seen = [&] { cast.Tick(0.016f, t.g); return cast.Find(Cast::kHeroKey); };
	CHECK(seen()->dress[3] == static_cast<int>(ArmorSet::NightHeron) && seen()->fitting[3] == 2 && seen()->dress[0] == -1);
	t.Gear(); t.Press("Night Heron coat +6"); t.Press("Look"); const Tally was = k.Sum(Weapon::Refrain);
	t.Press("Like Kilnplate cuirass"); CHECKM(seen()->dress[3] == static_cast<int>(ArmorSet::Kilnplate) && k.worn[3] == static_cast<int>(ArmorSet::NightHeron), "shows %d", seen()->dress[3]);
	const Tally now = k.Sum(Weapon::Refrain); CHECK(std::fabs(now.protection - was.protection) < 1e-6f && std::fabs(now.push - was.push) < 1e-6f && std::fabs(now.noise - was.noise) < 1e-6f);
	t.Press("His own clothes"); CHECKM(seen()->dress[3] == -1 && k.look[3] == Wardrobe::kOwnClothes && k.worn[3] == static_cast<int>(ArmorSet::NightHeron), "shows %d", seen()->dress[3]);
	const Tally bare = k.Sum(Weapon::Refrain); CHECK(std::fabs(bare.protection - was.protection) < 1e-6f);
	t.Press("Its own look"); CHECK(seen()->dress[3] == static_cast<int>(ArmorSet::NightHeron));
	// The camera comes to the window, and he stands in it. At the town gate nothing is in its way.
	Vec3 eye; float yaw = 0.f, pitch = 0.f, fov = 0.f;
	CHECK(t.s.Mirror(t.g, eye, yaw, pitch, fov));
	Lens had = t.g.lens; t.g.lens.eye = eye; t.g.lens.yaw = yaw; t.g.lens.pitch = pitch; t.g.lens.fov = fov;
	float headX = 0.f, headY = 0.f, footX = 0.f, footY = 0.f;
	CHECK(t.s.Project(t.g, t.g.stride.pos + Vec3(0.f, 0.f, 184.f), headX, headY) && t.s.Project(t.g, t.g.stride.pos, footX, footY));
	CHECKM(std::fabs(headX - footX) < 30.f && headX > 950.f && headX < 1210.f && headY > 160.f && headY < 330.f && footY > 850.f && footY < 995.f, "head at %.0f %.0f, feet at %.0f %.0f", static_cast<double>(headX), static_cast<double>(headY), static_cast<double>(footX), static_cast<double>(footY));
	t.g.lens = had;
	t.s.Home(Page::System); t.Idle(); CHECK(!t.s.Mirror(t.g, eye, yaw, pitch, fov));
	t.s.Home(Page::None); t.Idle(); CHECK(!t.s.Mirror(t.g, eye, yaw, pitch, fov));
}

/** The numbers a comparison promises are the numbers afterwards. */
void Promised()
{
	Table t; Wardrobe& k = t.W();
	for (int s = 0; s < kRegions; ++s) { for (int i = 0; i < kGearSlots; ++i) { k.Grant(static_cast<ArmorSet>(s), static_cast<GearSlot>(i)); k.worn[i] = 0; } }
	const auto share = [](float v) { char b[24]; std::snprintf(b, sizeof(b), "%.1f%%", static_cast<double>(v * 100.f)); return std::string(b); };
	int seen = 0;
	for (int s = 1; s < kRegions; ++s)
	{
		const char* const name = GetSet(static_cast<ArmorSet>(s)).piece[3];
		k.worn[3] = 0; t.Gear(); t.Press(GetSet(ArmorSet::NightHeron).piece[3]); t.Press(name);
		const Tally was = k.Sum(t.d.hero.Current());
		std::string promise; for (const Canvas::Cmd& c : t.s.canvas.cmds) { if (c.kind == Canvas::Kind::Text && c.text.find(share(was.protection) + " to ") == 0) { promise = c.text; } }
		t.Press("Wear it"); CHECKM(k.worn[3] == s, "%s is worn", name);
		const Tally now = k.Sum(t.d.hero.Current());
		if (share(now.protection) == share(was.protection)) { continue; }
		++seen; CHECKM(promise == share(was.protection) + " to " + share(now.protection), "%s promised '%s', brought %s", name, promise.c_str(), share(now.protection).c_str());
	}
	CHECKM(seen >= 2, "%d comparisons", seen);
}

void StashAndStall()
{
	Table t; Wardrobe& k = t.W();
	const uint32_t bead = t.Give("ash-bead", Rarity::Rare), bag = t.Give("stone-bag", Rarity::Common); k.HangUp(bag, Peg::Pouch);
	t.g.atShrine = "shrine-crownreach"; t.Idle(); CHECK(t.s.Now() == Page::Shrine);
	t.Press("Stash"); CHECKM(t.s.Now() == Page::Stash, "page %d", static_cast<int>(t.s.Now()));
	t.Key("Enter"); CHECKM(k.FindById(bead)->stashed, "Enter leaves the first find here");
	t.Press("Stone bag"); CHECKM(!k.FindById(bag)->stashed, "what is worn stays worn");
	CHECK(t.Click("Ash bead")); CHECK(!k.FindById(bead)->stashed);
	// Long lists scroll with keys: every one of forty finds can be reached.
	for (int i = 0; i < 40; ++i) { t.Give(i % 2 ? "wind-reed" : "field-kit", static_cast<Rarity>(i % 4)); }
	CHECK(k.Stashed() > 13); t.Idle(); t.s.Back(); t.Press("Stash");
	t.Key("Right"); std::set<int> rows; for (int i = 0; i < 40; ++i) { rows.insert(t.s.Focus()); t.Key("Down"); }
	int in = 0; for (const int r : rows) { in += r >= 2000 ? 1 : 0; }
	CHECKM(in == k.Stashed() && t.s.Focus() == 1, "%d of %d rows reached, then %d", in, k.Stashed(), t.s.Focus());
	// So does the wheel, over the list the pointer is on.
	t.s.Back(); t.Press("Stash");
	const auto kits = [&t] { int n = 0; for (const Canvas::Cmd& c : t.s.canvas.cmds) { n += c.kind == Canvas::Kind::Text && c.text == "Field kit" && c.x > 600.f && c.x < 1100.f ? 1 : 0; } return n; };
	const int before = kits(); { UiInput u; u.px = 800.f; u.py = 500.f; u.wheel = -1.f; for (int i = 0; i < 20; ++i) { t.Frame({}, u); } }
	CHECKM(kits() > before, "%d kits in the window, then %d", before, kits());
	t.Key("Escape"); CHECK(t.s.Now() == Page::Shrine); t.s.Home(Page::None); t.g.atShrine.clear();

	// Talk to a freed trader and the cloth opens by itself.
	const Outpost& o = t.world.outposts[0];
	t.g.prog.freed.insert(o.id); k.finds.clear(); k.hung[3] = 0; k.silver = 1000; k.salvage = 0; k.ingots = 0;
	const Thing* stall = nullptr; for (const Thing& q : t.world.things) { if (q.id == "freed-" + o.id + "-trader") { stall = &q; } }
	CHECK(stall != nullptr); if (!stall) { return; }
	t.Teleport(stall->pos + Vec3(120.f, 0.f, 0.f), 180.f); t.Run(0.5f); t.d.ClearFoes();
	{ Pad p; p.interact = true; t.Tick(p); } t.Run(0.2f); t.Idle(4);
	CHECKM(t.s.Now() == Page::Trade && t.Shows(o.name), "page %d", static_cast<int>(t.s.Now()));
	const std::vector<Ware> v = t.g.Wares(o);
	t.Press("Buy for " + std::to_string(v[0].price) + " silver");
	CHECKM(k.finds.size() == 1 && k.silver == 1000 - v[0].price && k.finds[0].def == v[0].def && k.finds[0].traits.perk[0] == v[0].traits.perk[0] && k.finds[0].from == "stall-" + o.id, "bought from '%s'", k.finds.empty() ? "" : k.finds[0].from.c_str());
	CHECK(t.g.Whence(k.finds[0]) == "Bought at " + o.name && t.Has("Sold"));
	t.Press("Sold"); CHECK(k.finds.size() == 1);
	k.silver = 0; t.Idle(); CHECK(t.Shows("Not enough silver")); t.Press("Buy for " + std::to_string(v[1].price) + " silver"); CHECK(k.finds.size() == 1 && k.silver == 0);
	t.Press("Take this work"); CHECK(k.contract.On()); t.Press("Get paid"); CHECK(k.silver == 0);
	t.Press("Give it up"); CHECK(!k.contract.On()); t.Press("Take this work"); k.contract.have = k.contract.need; t.Idle(); const Cost pay = Game::Pay(k.contract);
	t.Press("Get paid"); CHECKM(!k.contract.On() && k.silver == pay.silver && k.salvage == pay.salvage && k.ingots == pay.ingots, "paid %d", k.silver);
	t.Key("Escape"); CHECK(t.s.Now() == Page::None && t.g.atTrader.empty()); t.Idle(6); CHECKM(t.s.Now() == Page::None, "the stall stays closed");
	// Where it came from survives a save, and a strange name does not.
	std::string err; CHECK(t.g.LoadGame(t.g.SaveText(), "", err) && t.W().finds[0].from == "stall-" + o.id);
}

/** Every place and every side of the page, at every common shape and with large text: nothing off the page and nothing on top of something else. */
void Fits()
{
	Table t; Wardrobe& k = t.W();
	for (int i = 0; i < kBosses; ++i) { t.g.prog.AwardBoss(static_cast<Boss>(i)); }
	for (int s = 0; s < kRegions; ++s) { for (int i = 0; i < kGearSlots; ++i) { k.Grant(static_cast<ArmorSet>(s), static_cast<GearSlot>(i)); k.rank[s][i] = static_cast<int8_t>((s * 3 + i) % 11); } }
	for (int i = 0; i < 45; ++i) { k.Gain(i % FindCount(), static_cast<Rarity>(i % kRarities)); k.finds.back().rank = static_cast<int8_t>(i % 11); k.finds.back().from = i % 2 ? "leader" : "chest-" + t.world.outposts[static_cast<size_t>(i) % t.world.outposts.size()].id; }
	for (int p = 0; p < kPegs; ++p) { for (const Find& f : k.finds) { if (!f.stashed && f.Def().kind == KindOf(static_cast<Peg>(p)) && k.HangUp(f.id, static_cast<Peg>(p))) { break; } } }
	k.silver = 88888; k.salvage = 8888; k.ingots = 888; k.seals = 88; k.contract = {Job::Takedowns, 8, 3, t.world.outposts[1].id};
	t.g.prog.freed.insert(t.world.outposts[1].id);
	const Vec3 here = t.g.stride.pos;
	Vec3 stall; for (const Thing& q : t.world.things) { if (q.id == "freed-" + t.world.outposts[1].id + "-trader") { stall = q.pos; } }
	int faults = 0, views = 0;
	for (const float a : {16.f / 9.f, 16.f / 10.f, 21.f / 9.f, 4.f / 3.f})
	{
		for (const float size : {0.9f, 1.f, 1.15f, 1.3f})
		{
			t.aspect = a; t.prefs.Set(Opt::TextScale, size);
			char what[64];
			for (const bool smith : {true, false})
			{
				t.g.atShrine = smith ? "shrine-crownreach" : ""; t.g.stride.pos = here;
				t.Gear();
				for (int place = 0; place < 10; ++place)
				{
					if (place) { t.Key("Down"); }
					CHECK(t.s.Focus() == 100 + place);
					for (const char* mode : {"About", "Smith", "Look"})
					{
						if (!t.Has(mode)) { continue; }
						t.Press(mode); std::snprintf(what, sizeof(what), "place %d, %s, aspect %.2f, text %.1f", place, mode, static_cast<double>(a), static_cast<double>(size));
						faults += t.Faults(what); ++views;
						if (mode[0] == 'S' && t.Shows("Choose the perk")) { int n = 0; for (const std::string& l : t.s.Labels()) { n += l.find("Rare: ") == 0 || l.find("Epic: ") == 0 || l.find("Uncommon: ") == 0 ? 1 : 0; } CHECKM(n == 2, "%s: %d choices", what, n); }
					}
					t.Press("About"); t.s.Press(""); t.Key("Left", 2); for (int i = 0; i < 12 && t.s.Focus() >= 300; ++i) { t.Key("Left"); }
				}
			}
			t.g.atShrine = "shrine-crownreach"; t.s.Home(Page::Stash); t.Idle(); std::snprintf(what, sizeof(what), "stash, aspect %.2f, text %.1f", static_cast<double>(a), static_cast<double>(size)); faults += t.Faults(what); ++views;
			t.g.atShrine.clear(); t.g.stride.pos = stall; t.g.atTrader = t.world.outposts[1].id; t.s.Home(Page::Trade); t.Idle(); CHECK(t.s.Now() == Page::Trade); std::snprintf(what, sizeof(what), "stall, aspect %.2f, text %.1f", static_cast<double>(a), static_cast<double>(size)); faults += t.Faults(what); ++views;
			k.contract.have = 8; t.Idle(); faults += t.Faults(what); k.contract = {}; t.Idle(); faults += t.Faults(what); k.contract = {Job::Takedowns, 8, 3, t.world.outposts[1].id};
			t.g.atTrader.clear();
		}
	}
	CHECKM(faults == 0 && views > 200, "%d faults in %d views", faults, views);
	std::printf("  %d views without text off the page or on other text\n", views);
}

/** What has hold of her stands in words beside the bars, only while it lasts. */
void Words()
{
	Table t; t.s.Home(Page::None); t.Idle();
	CHECK(!t.Shows("Tethered") && !t.Shows("Shielded") && !t.Shows("Burning") && !t.Shows("Chilled"));
	t.d.hero.snare = 1.f; t.d.hero.shield = 1.f; t.Idle(); CHECK(t.Shows("Tethered") && t.Shows("Shielded") && !t.Shows("Burning"));
	t.d.hero.snare = t.d.hero.shield = 0.f; t.d.hero.burn = 1.f; t.d.hero.chill = 1.f; t.Idle(); CHECK(!t.Shows("Tethered") && t.Shows("Burning") && t.Shows("Chilled"));
}
} // namespace

int main()
{
	Keys(); Mouse(); Refused(); Looks(); Promised(); StashAndStall(); Fits(); Words();
	return Done("gearpage");
}
