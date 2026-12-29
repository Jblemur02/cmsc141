// Renders the interface to a list of drawing commands for a preview page.  tool_screens <out.json> [aspect] [gamepad]
#include "ab/Screens.h"
#include "rig.h"
#include "type.h"
using namespace ab;

static void Put(FILE* f, const std::string& s) { std::fputc('"', f); for (const char c : s) { if (c == '"' || c == '\\') { std::fputc('\\', f); } std::fputc(c == '\n' ? ' ' : c, f); } std::fputc('"', f); }
int main(int argc, char** argv)
{
	const float aspect = argc > 2 ? std::strtof(argv[2], nullptr) : 16.f / 9.f;
	const bool pad = argc > 3;
	Rig r;
	Game& g = r.g;
	TypeRuler ruler(AB_ROOT);
	if (!ruler.ok) { std::puts("fonts missing"); return 1; }
	Prefs prefs;
	Screens s;
	s.version = "Development build";
	s.slots[0] = {true, false, "Crownreach, level 23", "Bellkeeper and 3 more trophies. 6 h 12 min."};
	s.slots[1] = {true, true, "Cedar Vale, level 9", "1 trophy. 2 h 03 min."};
	FILE* f = std::fopen(argc > 1 ? argv[1] : "screens.json", "wb");
	if (!f) { return 1; }
	std::fprintf(f, "{\"width\":%.1f,\"pages\":{", static_cast<double>(1080.f * aspect));
	bool first = true;
	const auto shot = [&](const char* name)
	{
		UiInput in; in.gamepad = pad;
		for (int i = 0; i < 40; ++i) { s.Frame(0.033f, g, prefs, in, aspect, &ruler); s.wants.clear(); s.sounds.clear(); }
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
	g.notes.push_back({NoteKind::Reward, "Hidden shrine", "One skill point. 1 of 58."}); g.notes.push_back({NoteKind::Quest, "The Last Ferry", "Follow the ferry to the gate."}); g.notes.push_back({NoteKind::Title, "Crownreach", "Follow the ferry, or go anywhere."});
	shot("hud");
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
	s.viewZoom = 4.2f; s.viewX = g.graph.At(s.node).x; s.viewY = g.graph.At(s.node).y; shot("skills-near");
	s.node = g.graph.NodeOf(Ability::DrawCut); s.viewX = g.graph.At(s.node).x; s.viewY = g.graph.At(s.node).y; shot("skills-refund");
	s.Open(Page::Map); shot("map");
	s.Press("Show everything"); shot("map-all");
	s.Open(Page::Trophies); s.Press("Toll Glaive"); shot("trophies");
	{
		Wardrobe& k = g.prog.wardrobe;
		s.Open(Page::Gear); shot("gear-bare");
		k.Grant(ArmorSet::NightHeron, GearSlot::Head); k.Grant(ArmorSet::NightHeron, GearSlot::Bracers); k.Grant(ArmorSet::Kilnplate, GearSlot::Chest); k.Grant(ArmorSet::Mossweave, GearSlot::Head); k.Grant(ArmorSet::ReefGuard, GearSlot::Head);
		k.silver = 640; k.salvage = 31; k.ingots = 2; k.rank[0][0] = 2; k.edge[0] = 4;
		s.Back(); s.Home(Page::None); g.atShrine = "shrine-crownreach"; s.Open(Page::System); s.Open(Page::Gear); shot("gear"); s.Press("Refrain +4"); shot("gear-weapon"); g.atShrine.clear();
	}
	s.Open(Page::Arts); shot("arts");
	s.Open(Page::Journal); shot("journal");
	s.Open(Page::System); s.Open(Page::Options); shot("options"); s.Press("Graphics"); shot("graphics");
	s.Open(Page::Keys); shot("keys");
	s.Home(Page::None); g.atShrine = "shrine-crownreach"; shot("shrine");
	s.Open(Page::Travel); shot("travel"); s.Back(); s.Open(Page::Rematch); shot("rematch"); s.Home(Page::None); g.atShrine.clear();
	g.choosing = true; s.Open(Page::Choice); shot("choice"); g.choosing = false;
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
	std::fprintf(f, "}}\n");
	std::fclose(f);
	const std::vector<uint8_t> px = Screens::MapPicture(1024);
	if (FILE* m = std::fopen((std::string(argc > 1 ? argv[1] : "screens.json") + ".map").c_str(), "wb")) { std::fwrite(px.data(), 1, px.size(), m); std::fclose(m); }
	for (const auto& e : ruler.missing) { std::printf("missing glyph U+%04X x%d\n", e.first, e.second); }
	return 0;
}
