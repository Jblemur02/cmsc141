// Renders the interface to a list of drawing commands for a preview page.  tool_screens <out.json> [aspect] [gamepad 0 or 1] [text size]
#include "ab/Screens.h"
#include "manyquests.h"
#include "rig.h"
#include "type.h"
using namespace ab;

static void Put(FILE* f, const std::string& s) { std::fputc('"', f); for (const char c : s) { if (c == '"' || c == '\\') { std::fputc('\\', f); } std::fputc(c == '\n' ? ' ' : c, f); } std::fputc('"', f); }
int main(int argc, char** argv)
{
	const float aspect = argc > 2 ? std::strtof(argv[2], nullptr) : 16.f / 9.f;
	const bool pad = argc > 3 && argv[3][0] != '0';
	Rig r;
	Game& g = r.g;
	TypeRuler ruler(AB_ROOT);
	if (!ruler.ok) { std::puts("fonts missing"); return 1; }
	Prefs prefs;
	if (argc > 4) { prefs.Set(Opt::TextScale, std::strtof(argv[4], nullptr)); }
	Screens s;
	s.version = "Development build";
	s.slots[0] = {true, false, "Crownreach, level 23", "Bellkeeper and 3 more trophies. 6 h 12 min."};
	s.slots[1] = {true, true, "Cedar Vale, level 9", "1 trophy. 2 h 03 min."};
	FILE* f = std::fopen(argc > 1 ? argv[1] : "screens.json", "wb");
	if (!f) { return 1; }
	std::fprintf(f, "{\"width\":%.1f,\"pages\":{", static_cast<double>(1080.f * aspect));
	bool first = true;
	Game* shown = &g;
	const auto shot = [&](const char* name)
	{
		UiInput in; in.gamepad = pad;
		for (int i = 0; i < 40; ++i) { s.Frame(0.033f, *shown, prefs, in, aspect, &ruler); s.wants.clear(); s.sounds.clear(); }
		std::fprintf(f, "%s\"%s\":[", first ? "" : ",\n", name); first = false;
		bool c0 = true;
		for (const Canvas::Cmd& c : s.canvas.cmds)
		{
			std::fprintf(f, "%s", c0 ? "" : ","); c0 = false;
			if (c.kind == Canvas::Kind::Mesh)
			{
				std::fprintf(f, "{\"k\":0,\"v\":[");
				for (size_t i = 0; i < c.v.size(); ++i) { std::fprintf(f, "%s%.1f,%.1f,%.3f,%.3f,%.3f,%.3f", i ? "," : "", static_cast<double>(c.v[i].x), static_cast<double>(c.v[i].y), static_cast<double>(c.v[i].c.r), static_cast<double>(c.v[i].c.g), static_cast<double>(c.v[i].c.b), static_cast<double>(c.v[i].c.a)); }
				std::fprintf(f, "],\"i\":["); for (size_t i = 0; i < c.i.size(); ++i) { std::fprintf(f, "%s%u", i ? "," : "", c.i[i]); } std::fprintf(f, "]}");
			}
			else if (c.kind == Canvas::Kind::Text)
			{
				std::fprintf(f, "{\"k\":1,\"x\":%.1f,\"y\":%.1f,\"s\":%.2f,\"f\":%d,\"a\":%d,\"c\":[%.3f,%.3f,%.3f,%.3f],\"t\":", static_cast<double>(c.x), static_cast<double>(c.y), static_cast<double>(c.size), static_cast<int>(c.face), static_cast<int>(c.align), static_cast<double>(c.ink.r), static_cast<double>(c.ink.g), static_cast<double>(c.ink.b), static_cast<double>(c.ink.a));
				Put(f, c.text); std::fprintf(f, "}");
			}
			else { std::fprintf(f, "{\"k\":2,\"x\":%.1f,\"y\":%.1f,\"w\":%.1f,\"h\":%.1f,\"u\":[%.5f,%.5f,%.5f,%.5f]}", static_cast<double>(c.x), static_cast<double>(c.y), static_cast<double>(c.w), static_cast<double>(c.h), static_cast<double>(c.u0), static_cast<double>(c.v0), static_cast<double>(c.u1), static_cast<double>(c.v1)); }
		}
		std::fprintf(f, "]");
	};
	s.Home(Page::Title); shot("title");
	s.Open(Page::Slots); shot("slots");
	s.Home(Page::None);
	g.NewGame(); r.Run(7.f); r.said.clear();
	g.duel.hero.charges = 2; g.duel.hero.hp = 71.f; g.duel.hero.guard = 64.f;
	r.Teleport(OnLand(-1.f, -108.f, 0.1f), 180.f); r.Run(0.3f); g.duel.hero.hp = 71.f; g.duel.hero.guard = 64.f;
	g.notes.push_back({NoteKind::Reward, "Hidden shrine", "One skill point. 1 of 116."}); g.notes.push_back({NoteKind::Quest, "The Last Ferry", "Follow the ferry to the gate."}); g.notes.push_back({NoteKind::Title, "Crownreach", "Follow the ferry, or go anywhere."});
	shot("hud");
	g.duel.hero.burn = 2.1f; g.duel.hero.chill = 1.2f; g.duel.hero.snare = 1.8f; g.duel.hero.shield = 5.f; shot("hud-held"); g.duel.hero.burn = g.duel.hero.chill = g.duel.hero.snare = g.duel.hero.shield = 0.f;
	// On the road: what is heard, and dealing with a merchant.
	{
		Prefs quiet = prefs;
		prefs.Set(Opt::Captions, 1.f); prefs.Set(Opt::Bearings, 1.f);
		g.notes.clear();
		const Vec3 me = g.stride.pos;
		const auto Heard_ = [&](Omen o, float turn, float metres) { g.signs.push_back({o, me + YawDir(g.lens.yaw + turn) * (metres * kM), metres, 0.5f}); };
		g.signs.clear(); Heard_(Omen::Birds, 150.f, 92.f); Heard_(Omen::Bell, -64.f, 38.f); Heard_(Omen::Hooves, 38.f, 170.f);
		g.hearsay.push_back({me + YawDir(g.lens.yaw + 20.f) * 21000.f, 100.f, "a patrol"});
		shot("road-heard");
		g.signs.clear(); prefs = quiet;
		const auto stop = [&g](Band b) { for (size_t i = 0; i < g.roads.parties.size(); ++i) { if (g.roads.parties[i].band == b && g.roads.parties[i].on) { g.barter = static_cast<int>(i); break; } } };
		stop(Band::Walkers);
		g.prog.wardrobe.silver = 118; g.prompt = {Verb::Hail, g.barter, "Walk on"};
		shot("barter");
		stop(Band::Merchant); g.atTrader = g.StallHere().id; g.prog.wardrobe.silver = 460; shot("merchant");
		g.Deal(3); shot("merchant-haggled"); g.LeaveStall(); s.Home(Page::None);
		g.barter = -1; g.prompt = {};
	}
	// A stocked save for the menus.
	for (int i = 0; i < 7; ++i) { g.prog.AwardBoss(static_cast<Boss>(i)); }
	g.prog.level = 40; g.prog.xp = 90; g.prog.seconds = 40210.0; g.prog.deaths = 14;
	for (const Thing& t : r.world.things) { if (t.kind == ThingKind::Shrine) { g.prog.shrines.insert(t.id); } if (t.kind == ThingKind::Lookout && t.region != Region::WhiteCrown) { g.prog.lookouts.insert(t.id); } }
	for (const Ability a : {Ability::DrawCut, Ability::RisingEdge, Ability::Lantern, Ability::Tether, Ability::DuskFan, Ability::SpringHeel, Ability::Sidewinder, Ability::Aftertone}) { g.BuyRoute(g.graph.NodeOf(a)); }
	for (const QuestDef& d : g.quests.defs) { if (d.kind != QuestKind::Main) { g.quests.Start(d.id); } }
	g.prog.mastery[1].foes = 5; g.prog.mastery[1].counter = true; g.prog.mastery[1].best = GetWeapon(Weapon::TollGlaive).trialGoal; g.prog.mastery[1].modifier = 1;
	g.prog.slots[1] = Weapon::TollGlaive;
	g.notes.clear(); r.Run(0.2f); g.notes.clear();
	s.Open(Page::System); shot("system");
	s.Open(Page::Skills); shot("skills");
	s.node = g.graph.NodeOf(Ability::ThreadStep); shot("skills-route");
	const auto look = [&](Ability a, float zoom) { s.node = g.graph.NodeOf(a); s.viewZoom = zoom; s.viewX = g.graph.At(s.node).x; s.viewY = g.graph.At(s.node).y; };
	look(Ability::ThreadStep, 4.2f); shot("skills-near");
	look(Ability::DrawCut, 4.2f); shot("skills-refund");
	look(Ability::CloudWalk, 2.2f); shot("skills-mid");
	look(Ability::ReturnStroke, 9.f); shot("skills-close");
	for (const Ability a : {Ability::LowBranch, Ability::Rime, Ability::ReedCover}) { g.BuyRoute(g.graph.NodeOf(a)); }
	g.notes.clear(); s.node = -1; s.viewZoom = Screens::kFitZoom; s.viewX = s.viewY = 0.f; s.Press("Frontier"); shot("frontier");
	look(Ability::Homeward, 2.2f); shot("frontier-mid");
	look(Ability::TwinShadow, 4.6f); shot("frontier-near");
	look(Ability::Rime, 13.f); shot("frontier-close");
	look(Ability::Masterwork, 1.12f); shot("frontier-waiting");
	s.node = -1; s.viewZoom = Screens::kFitZoom; s.viewX = s.viewY = 0.f; s.search = "guard"; s.stateMask = 0; shot("frontier-search");
	s.search.clear(); s.stateMask = 2; shot("frontier-filter"); s.stateMask = 0;
	s.Open(Page::Map); shot("map");
	s.Press("Show everything"); shot("map-all");
	s.Open(Page::Trophies); s.Press("Toll Glaive"); shot("trophies");
	{
		Wardrobe& k = g.prog.wardrobe;
		s.Open(Page::Gear); shot("gear-bare");
		k.Grant(ArmorSet::NightHeron, GearSlot::Head); k.Grant(ArmorSet::NightHeron, GearSlot::Bracers); k.Grant(ArmorSet::Kilnplate, GearSlot::Chest); k.Grant(ArmorSet::Mossweave, GearSlot::Head); k.Grant(ArmorSet::ReefGuard, GearSlot::Head);
		k.silver = 640; k.salvage = 31; k.ingots = 2; k.rank[0][0] = 2; k.edge[0] = 4;
		s.Back(); s.Home(Page::None); g.atShrine = "shrine-crownreach"; s.Open(Page::System); s.Open(Page::Gear); shot("gear"); s.Press("Refrain +4"); shot("gear-weapon");
		// A bag from a long journey, a piece one step from its last tier, and a seal to spend.
		k.seals = 3; k.silver = 4200; k.salvage = 140; k.ingots = 9; k.seed = 77;
		for (int i = 0; i < 14; ++i) { k.Gain((i * 7) % FindCount(), static_cast<Rarity>(i % 5)); }
		const auto first = [&](FindKind kind, Rarity rare) { const Find* best = nullptr; for (const Find& q : k.finds) { if (q.Def().kind == kind && (!best || q.traits.rarity == rare)) { best = &q; } } return best ? best->id : 0u; };
		k.HangUp(first(FindKind::Charm, Rarity::Rare), Peg::CharmLeft); k.HangUp(first(FindKind::Saddle, Rarity::Epic), Peg::Saddle); k.HangUp(first(FindKind::Pouch, Rarity::Uncommon), Peg::Pouch);
		for (int i = 0; i < kGearSlots; ++i) { k.Grant(ArmorSet::NightHeron, static_cast<GearSlot>(i)); k.Wear(ArmorSet::NightHeron, static_cast<GearSlot>(i)); }
		k.Grant(ArmorSet::Kilnplate, GearSlot::Head); k.contract = {Job::Patrols, 4, 1, g.world->outposts[1].id};
		const auto press = [&](const std::string& label) { UiInput in; in.gamepad = pad; s.Press(label); for (int i = 0; i < 3; ++i) { s.Frame(0.033f, g, prefs, in, aspect, &ruler); } };
		s.Home(Page::None); s.Open(Page::System); s.Open(Page::Gear); press("Empty"); shot("gear-charm");
		press("Night Heron hood +2"); press("Kilnplate mask"); shot("gear-other"); press("Smith"); shot("gear-smith"); press("Look"); shot("gear-look");
		press("Toll Glaive"); press("Smith"); k.arms[static_cast<int>(Weapon::TollGlaive)] = k.Of(Weapon::TollGlaive); k.arms[static_cast<int>(Weapon::TollGlaive)].deed = 500; shot("gear-hone");
		if (const Find* q = k.FindById(k.hung[static_cast<int>(Peg::Saddle)])) { press(q->Def().name); shot("gear-saddle"); press("Smith"); shot("gear-saddle-smith"); }
		s.Home(Page::None); s.Open(Page::Shrine); for (size_t i = 0; i < k.finds.size(); i += 3) { g.Stash(k.finds[i].id, true); } press("Stash"); shot("stash");
		s.Home(Page::None); g.atShrine.clear();
		const Outpost& stall = g.world->outposts[1];
		const Vec3 back = g.stride.pos;
		g.prog.freed.insert(stall.id);
		for (const Thing& t : r.world.things) { if (t.id == "freed-" + stall.id + "-trader") { g.stride.pos = t.pos + Vec3(150.f, 0.f, 0.f); } }
		g.atTrader = stall.id; shot("trade"); k.contract.have = 4; shot("trade-done"); g.atTrader.clear(); s.Home(Page::None); g.prog.freed.erase(stall.id); g.stride.pos = back;
	}
	s.Open(Page::Arts); shot("arts");
	s.Open(Page::Journal); shot("journal");
	s.Open(Page::System); s.Open(Page::Options); shot("options"); s.Press("Graphics"); shot("graphics");
	s.Open(Page::Keys); shot("keys");
	s.Home(Page::None); g.atShrine = "shrine-crownreach"; shot("shrine");
	s.Open(Page::Travel); shot("travel"); s.Back(); s.Open(Page::Rematch); shot("rematch"); s.Home(Page::None); g.atShrine.clear();
	g.choosing = true; s.Open(Page::Choice); shot("choice"); g.choosing = false;
	{
		// The pages of the story, with everything in them that the journal will ever hold. In a game of its own.
		static Rig other;
		Game& o = other.g; shown = &o;
		o.NewGame(); other.Run(7.f); o.SkipIntro(); ManyQuests(o); o.prog.wardrobe.silver = 41;
		s.Home(Page::None); s.Open(Page::Journal); shot("journal-many"); s.Press("What a Whistle Is For"); shot("journal-far");
		s.Home(Page::None); o.prog.chosen.erase("page-water"); o.asking = {"page-water", 0}; shot("decision"); o.asking = {};
		o.quests.goods = {{"asha", "", "herbs", "A bundle of herbs", 30}, {"asha", "", "stones", "River stones, sorted by how well they fly", 5}, {"asha", "", "salvage", "Old iron", 12}};
		s.Home(Page::None); o.atStall = "asha"; shot("stall"); o.LeaveStall(); s.Home(Page::None);
		o.prog.notes.insert("note-manifest"); o.choosing = true; s.Open(Page::Choice); shot("offer"); o.choosing = false;
		s.Home(Page::None); shown = &g;
	}
	s.Home(Page::Title); s.Open(Page::Credits); shot("credits"); s.Home(Page::None);
	// The elements: the page about two of them, the wheel with a second form, a mark close by, and a field trial.
	{
		const uint32_t had = g.prog.elements; const Element was = g.prog.element;
		g.prog.elements = 0x1fu; g.prog.used[0] = 10; g.prog.trials.insert("field-lightning"); g.prog.used[4] = 6; g.TakeElement(Element::Lightning);
		s.ShowElement(Element::Lightning); shot("element"); s.ShowElement(Element::Water); shot("element-water"); s.ShowElement(Element::Light); shot("element-asleep"); s.Home(Page::None);
		for (int i = 0; i < 300; ++i) { UiInput in; s.Frame(0.033f, g, prefs, in, aspect, &ruler); g.notes.clear(); }
		Pad hold; hold.wheel = 1; for (int i = 0; i < 20; ++i) { r.Tick(hold); } g.notes.clear(); shot("dial-form");
		g.wheelPick = 4; shot("dial-asleep"); r.Run(0.3f);
		for (const WorkMark& m : r.world.marks) { if (m.id == "switch-toll") { const Vec3 at = m.pos + YawDir(m.yaw) * 420.f; r.Teleport({at.x, at.y, World::Height(at.x, at.y)}, m.yaw + 180.f); } }
		g.TakeElement(Element::Water); g.duel.ClearFoes(-1); r.Run(0.5f); g.notes.clear(); shot("mark");
		r.Touch("field-lightning", Verb::Trial); r.Run(4.f); for (size_t i = 0; i < r.world.marks.size(); ++i) { if (r.world.marks[i].field == "field-lightning") { g.marks.marks[i].on = true; break; } } g.notes.clear(); shot("field");
		r.Run(60.f); g.notes.clear();
		g.prog.elements = had; g.prog.element = was; g.prog.used[0] = g.prog.used[4] = 0; g.prog.trials.erase("field-lightning");
	}
	// A boss fight.
	g.prog.bosses = 0; g.prog.slots[1] = Weapon::Count;
	r.Teleport(r.world.arenas[0].gate); for (int i = 0; i < 900 && !g.duel.boss.Active(); ++i) { Pad p; p.move = Norm(Flat(r.world.arenas[0].pos - g.stride.pos)); r.Tick(p); }
	g.duel.hero.charges = 3; { Pad p; p.lock = true; r.Tick(p); } g.notes.clear(); if (Fighter* b = g.duel.Find(g.duel.boss.fighter)) { b->hp *= 0.62f; b->guard *= 0.4f; }
	shot("boss");
	// Every way to aim, at a guard twelve metres down the street, and the three menus that go with it.
	{
		g.duel.ClearFoes(); g.duel.boss = BossFight(); g.prog.called = true; g.prog.tracked.clear(); r.Teleport(OnLand(300.f, 100.f), 90.f); r.Run(10.f); g.notes.clear();
		const auto aim = [&](Weapon w, const char* name, float pull, float hold, Foe who, bool aware, float away)
		{
			r.Teleport(OnLand(300.f, 100.f), 90.f); r.Run(0.3f); g.duel.foes.clear(); g.notes.clear();
			g.prog.Grant(w); g.atShrine = "here"; g.prog.ranged = Weapon::Count; g.Equip(2, w); g.atShrine.clear();
			for (int& n : g.prog.quiver.count) { n = 5; }
			g.prog.quiver.undone[static_cast<int>(w)] = 0;
			const int id = g.duel.AddFoe(who, OnLand(300.f, 100.f + away), aware ? 270.f : 90.f, -1);
			Fighter& t = *g.duel.Find(id); t.aware = aware; t.act = aware ? Act::Reel : Act::Dormant; t.hold = 90.f;
			Pad p; p.ranged = true; r.Tick(p); p = Pad(); p.guard = true;
			for (float q = 0.f; q < hold; q += 1.f / 60.f)
			{
				Fighter& m = *g.duel.Find(id); if (!aware) { m.act = Act::Free; m.beat = {m.pos}; m.faces = m.yaw = 90.f; m.doubt = 0.f; }
				const Vec3 to = m.pos + Vec3(0.f, 0.f, 120.f) - g.lens.eye;
				p.turn = Wrap180(DirYaw(to) - g.lens.yaw); p.look = std::atan2(to.z, Len2D(to)) / kDeg - g.lens.pitch; p.lightHeld = pull > 0.f;
				if (p.lightHeld && g.duel.hero.aim.pull >= pull) { break; }
				r.Tick(p);
			}
			g.notes.clear(); s.Home(Page::None); shot(name);
		};
		aim(Weapon::StreetShortbow, "aim-shortbow", 0.6f, 2.f, Foe::Watchman, true, 12.f);
		g.prog.AwardBoss(Boss::MuteChoir); aim(Weapon::HushBow, "aim-bow", 1.f, 2.f, Foe::Halberdier, true, 18.f);
		aim(Weapon::YewLongbow, "aim-longbow", 2.f, 3.f, Foe::Watchman, false, 30.f);
		aim(Weapon::WatchCrossbow, "aim-crossbow", 0.f, 1.5f, Foe::Bulwark, true, 14.f);
		aim(Weapon::CourierKnives, "aim-knives", 0.f, 1.5f, Foe::Watchman, false, 8.f);
		g.prog.quiver.lure = true; aim(Weapon::ShepherdsSling, "aim-sling", 2.f, 2.f, Foe::Watchman, false, 16.f); g.prog.quiver.lure = false;
		g.duel.hero.charges = 1; aim(Weapon::RainBell, "aim-musket", 0.f, 1.6f, Foe::Bulwark, true, 20.f);
		aim(Weapon::GateMusket, "aim-reload", 0.f, 1.2f, Foe::Watchman, true, 20.f); { Pad p; p.guard = true; p.light = true; r.Tick(p); p.light = false; for (int i = 0; i < 60; ++i) { r.Tick(p); } p.reload = true; r.Tick(p); p.reload = false; for (int i = 0; i < 100; ++i) { r.Tick(p); } g.notes.clear(); shot("aim-reload-2"); }
		// A guardian over the sights: his bar, his rule and the reticle at once, near and from too far off.
		g.prog.AwardBoss(Boss::SandAuditor); g.prog.slots[1] = Weapon::Count;
		for (const bool far : {false, true})
		{
			g.duel.ClearFoes(); r.Teleport(OnLand(300.f, 100.f), 90.f); r.Run(0.3f);
			g.prog.ranged = g.duel.hero.ranged = Weapon::LedgerBow; g.duel.hero.drawn = true; g.prog.quiver.Of(Ammo::Arrow) = 5;
			g.duel.StartBoss(Boss::WaxNotary, OnLand(300.f, far ? 134.f : 109.f), 270.f, OnLand(300.f, 115.f), 6000.f, false);
			for (int i = 0; i < 100; ++i)
			{
				Fighter& m = *g.duel.Find(g.duel.boss.fighter); m.cool = 9.f; m.pos = OnLand(300.f, far ? 134.f : 109.f); g.duel.delta.mode = 1;
				const Vec3 to = m.pos + Vec3(0.f, 0.f, 150.f) - g.lens.eye;
				Pad p; p.guard = true; p.lightHeld = i > 10; p.turn = Wrap180(DirYaw(to) - g.lens.yaw); p.look = std::atan2(to.z, Len2D(to)) / kDeg - g.lens.pitch;
				r.Tick(p);
			}
			g.notes.clear(); s.Home(Page::None); shot(far ? "aim-boss-far" : "aim-boss");
			g.duel.EndBoss();
		}
		s.Open(Page::System); s.Open(Page::Trophies); s.Press("Next"); shot("trophies-2"); s.Press("Ledger Bow"); shot("trophy-ledger");
		s.Home(Page::None); s.Open(Page::System); s.Open(Page::Trophies); s.Press("Ranged weapons"); shot("ranged"); s.Press("Road Carbine"); shot("ranged-missing");
		// She trades with whoever has helped her. The whole catalogue at a shrine, with something that waits, a place he knows and one he has only heard of.
		for (const QuestDef& q : g.quests.defs) { if (q.giver == "gunsmith") { g.prog.quests[q.id].done = true; } }
		g.prog.freed.insert("potters-yard"); g.prog.met.insert("lion-gate"); g.atShrine = "shrine-crownreach"; s.Home(Page::None); s.Open(Page::Trophies); s.Press("Collection"); shot("collection");
		s.Press("Dockhand's Friend"); shot("collection-rumour"); s.Press("Lion's Answer"); shot("collection-known"); g.atShrine.clear();
		g.prog.wardrobe.silver = 24; g.atStall = "gunsmith"; s.Home(Page::None); shot("supply"); g.atStall.clear();
	}
	// Weapons of the catalogue: one whose art is ready, on the page with its picture, and one that has none yet and says so.
	{
		g.duel.ClearFoes(); g.duel.boss = BossFight(); g.prog.ranged = Weapon::Count; r.Teleport(OnLand(300.f, 100.f), 90.f); r.Run(10.f);
		for (const Weapon w : {Weapon::Pendulum, Weapon::Millrace, Weapon::SealCutter, Weapon::DockhandsFriend, Weapon::HarborRope, Weapon::MirrorGuard}) { g.prog.Grant(w); }
		g.atShrine = "here"; g.Equip(0, Weapon::Millrace); g.Equip(1, Weapon::Pendulum); r.Run(0.2f);
		g.duel.hero.charges = 3; g.duel.foes.clear(); { SignMemory& m = g.duel.memory[static_cast<int>(g.duel.hero.Current())]; m.armedFor = 6.f; m.armed = 4.2f; }
		const int seen = g.duel.AddFoe(Foe::Halberdier, OnLand(300.f, 118.f), 90.f, -1); g.duel.Find(seen)->reveal = 20.f; g.duel.Find(seen)->act = Act::Dormant;
		g.notes.clear(); s.Home(Page::None); g.atShrine.clear(); shot("arm-hud");
		const auto press = [&](const char* what) { s.Press(what); UiInput in; for (int i = 0; i < 3; ++i) { s.Frame(0.033f, g, prefs, in, aspect, &ruler); s.wants.clear(); s.sounds.clear(); } };
		s.Open(Page::System); s.Open(Page::Trophies); press("All weapons"); press("Next"); shot("arms"); s.Press("Pendulum"); shot("arm-pendulum"); s.Press("Dockhand's Friend"); shot("arm-none"); s.Press("Millrace"); shot("arm-millrace");
		g.atShrine = "here"; s.Home(Page::None); s.Open(Page::System); s.Open(Page::Gear); s.Press("Millrace"); shot("arm-gear"); g.atShrine.clear();
	}
	// The wheel of mounts, with three of them won, and the ring of breath beside a tired one.
	g.NewGame(); r.Run(7.f); r.said.clear(); g.duel.ClearFoes(); r.Teleport(OnLand(-1.f, -108.f, 0.1f), 180.f); r.Run(1.f); g.notes.clear();
	g.prog.mounts |= 1u << static_cast<int>(Mount::Bracken) | 1u << static_cast<int>(Mount::Rill); g.prog.mount = Mount::Bracken;
	for (int n = 0; n < 4 && !g.Riding(); ++n)
	{
		Pad p; p.mount = true; r.Tick(p);
		for (int i = 0; i < 260 && !g.Riding() && g.steed.state != Ride::Waiting; ++i) { r.Tick(); }
		for (int i = 0; i < 300 && !g.Riding() && !g.steed.Near(g.stride.pos); ++i) { Pad q; q.move = Norm(Flat(g.steed.pos - g.stride.pos)); r.Tick(q); }
	}
	if (!g.Riding()) { std::puts("nobody rides"); for (const auto& n : r.said) { std::printf("  %s\n", n.a.c_str()); } }
	r.Run(3.f); g.notes.clear();
	g.wheel = 2; g.wheelPick = static_cast<int>(Mount::Rill); shot("wheel-mounts"); g.wheelPick = static_cast<int>(Mount::Slate); shot("wheel-mounts-far"); g.wheel = 0; g.wheelPick = -1;
	g.footing.wind = 0.4f; shot("wind"); g.footing.wind = 0.f; g.footing.spent = true; shot("winded");
	// The path of Reach over the sights: a tie, a plate and the buckle of a shield.
	{
		for (int i = 0; i < kBosses; ++i) { g.prog.AwardBoss(static_cast<Boss>(i)); }
		g.prog.level = kMaxLevel; for (int k = static_cast<int>(Ability::SightLine); k <= static_cast<int>(Ability::ClearLane); ++k) { g.BuyRoute(g.graph.NodeOf(static_cast<Ability>(k))); }
		g.footing = Footing(); g.prog.Grant(Weapon::StreetShortbow); g.prog.ranged = g.duel.hero.ranged = Weapon::StreetShortbow;
		const auto at = [&](const std::string& id, const char* name)
		{
			for (const ReachMark& m : r.world.reachMarks)
			{
				if (m.id != id) { continue; }
				r.Teleport(m.stand, DirYaw(m.spot - m.stand)); g.duel.ClearFoes(Duel::kEveryone); r.Run(0.6f); g.duel.ClearFoes(Duel::kEveryone); g.prog.quiver.Of(Ammo::Arrow) = 9;
				for (int i = 0; i < 90 && !g.duel.hero.drawn; ++i) { Pad p; p.ranged = i % 45 == 0; r.Tick(p); }
				if (std::string(name) == "reach-buckle") { const int who = g.duel.AddFoe(Foe::Bulwark, m.stand + YawDir(m.yaw) * 200.f, 0.f, -1); Fighter& t = *g.duel.Find(who); t.aware = true; t.act = Act::Reel; t.hold = 90.f; t.pos = Mix(m.stand, m.pos, 0.7f); t.yaw = DirYaw(m.stand - t.pos); }
				for (int i = 0; i < 110; ++i) { Vec3 to = m.spot; for (const Fighter& t : g.duel.foes) { if (std::string(name) == "reach-buckle" && t.kind == Foe::Bulwark) { to = t.pos + YawDir(t.yaw) * 30.f + YawRight(t.yaw) * -12.f + Vec3(0.f, 0.f, t.height * 0.74f); } } to -= g.lens.eye; Pad p; p.guard = true; p.lightHeld = i > 20; p.turn = Wrap180(DirYaw(to) - g.lens.yaw); p.look = std::atan2(to.z, Len2D(to)) / kDeg - g.lens.pitch; r.Tick(p); }
			}
			g.notes.clear(); s.Home(Page::None); shot(name);
		};
		at("load-quay", "reach-tie"); at("plate-lion", "reach-plate"); at("watch-bell-potters", "reach-bell"); at("load-quay", "reach-buckle");
	}
	std::fprintf(f, "}}\n");
	std::fclose(f);
	const std::vector<uint8_t> px = Screens::MapPicture(1024);
	if (FILE* m = std::fopen((std::string(argc > 1 ? argv[1] : "screens.json") + ".map").c_str(), "wb")) { std::fwrite(px.data(), 1, px.size(), m); std::fclose(m); }
	for (const auto& e : ruler.missing) { std::printf("missing glyph U+%04X x%d\n", e.first, e.second); }
	return 0;
}
