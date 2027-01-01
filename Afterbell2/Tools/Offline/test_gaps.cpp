// The three paths of the hands, the shot and the people he looks after, together in one world: what is laid out for them keeps out of each other's way and out of the way of the quests, one key does for all of them, old saves still load, and five moves do what they say.
// parts: places keys page moves saves
#include "ab/Prefs.h"
#include "craftrig.h"
#include "runner.h"
#include "saves.h"
#include "type.h"
#include "ab/Screens.h"
#include <map>

namespace
{
struct Point { std::string id; Vec3 at; int path = 0; float room = 0.f; };
/** Everything the three paths have put into the world. 0: hands, 1: shots, 2: people. */
std::vector<Point> Laid(const ::Hands& r)
{
	std::vector<Point> out;
	for (const Craftwork& c : r.world.crafts)
	{
		out.push_back({c.id, c.pos, 0, c.reach});
		if (c.kind == CraftKind::Crossing || c.kind == CraftKind::Wounded || c.kind == CraftKind::Mirror) { out.push_back({c.id + ", far end", c.goal, 0, c.kind == CraftKind::Crossing ? c.reach : 0.f}); }
		if (c.leaf != Piece::Count) { out.push_back({c.id + ", gate", c.shut, 0, 0.f}); }
	}
	for (const ReachMark& m : r.world.reachMarks) { out.push_back({m.id, m.pos, 1, 0.f}); if (m.kind != SpotKind::Bell) { out.push_back({m.id + ", box", m.box, 1, 0.f}); } }
	for (const Traffic::Haven& h : r.g.roads.havens) { out.push_back({h.id, h.pos, 2, 0.f}); out.push_back({h.id + ", box", h.box, 2, 0.f}); }
	return out;
}
float Aside(const Vec3& p, const Vec3& a, const Vec3& b) { Vec3 u, v; return SegSeg(Flat(p), Flat(p), Flat(a), Flat(b), u, v); }

void Places()
{
	::Hands r; r.Fresh();
	const std::vector<Point> all = Laid(r);
	std::set<std::string> own; for (const Craftwork& c : r.world.crafts) { if (!c.mark.empty()) { own.insert(c.mark); } }
	float near_[6] = {1e9f, 1e9f, 1e9f, 1e9f, 1e9f, 1e9f};
	const auto Apart = [&](int kind, const Point& p, const std::string& what, float d, float least) { near_[kind] = std::min(near_[kind], d); CHECKM(d > least, "%s is %.1f m from %s", p.id.c_str(), D(d / kM), what.c_str()); };
	for (const Point& p : all)
	{
		for (const Point& o : all) { if (&p < &o && p.path != o.path) { Apart(0, p, o.id, Dist2D(p.at, o.at), 5.f * kM); } }
		// What anybody talks to, reads, carries or opens.
		for (const Thing& t : r.world.things) { if (t.id.rfind("healer-", 0) != 0) { Apart(1, p, t.id, Dist2D(p.at, t.pos), 3.2f * kM); } }
		for (const WorkMark& m : r.world.marks) { if (!own.count(m.id)) { Apart(2, p, m.id, Dist2D(p.at, m.pos), 5.f * kM); } }
		// Where quests send him, and the ways that are walked in them.
		for (const QuestDef& q : r.g.quests.defs)
		{
			for (const QuestStep& s : q.steps)
			{
				if (s.at.x != 0.f || s.at.y != 0.f) { Apart(3, p, q.id + " " + s.id, Dist2D(p.at, s.at), 3.2f * kM); }
				for (size_t i = 0; i + 1 < s.way.size(); ++i) { Apart(3, p, q.id + " " + s.id + " on the way", Aside(p.at, s.way[i], s.way[i + 1]), 2.6f * kM); }
			}
		}
		// A shooting course needs the line from the mark to the target, and a race needs its whole length.
		for (const SourceDef& s : r.g.quests.sources)
		{
			for (const Target& t : s.targets) { Apart(4, p, s.id + " target", std::min(Aside(p.at, s.mark, t.at), std::min(Aside(p.at, s.mark, t.at - t.swing), Aside(p.at, s.mark, t.at + t.swing))), 2.6f * kM); }
			for (size_t i = 0; i + 1 < s.course.size(); ++i) { Apart(4, p, s.id + " course", Aside(p.at, s.course[i], s.course[i + 1]), 2.6f * kM); }
		}
		for (const Arena& a : r.world.arenas) { Apart(5, p, std::string("the ring of ") + GetBoss(a.boss).name, Dist2D(p.at, a.pos) - a.radius, 5.f * kM); }
	}
	std::printf("  %zu points. Nearest: %.1f m to another path, %.1f m to a thing, %.1f m to a mark of the elements, %.1f m to a quest, %.1f m to a course, %.1f m to a ring\n", all.size(), D(near_[0] / kM), D(near_[1] / kM), D(near_[2] / kM), D(near_[3] / kM), D(near_[4] / kM), D(near_[5] / kM));
	CHECK(all.size() > 130);
}

/** The five moves that had no test of their own, each on a small rig of the same solids, with the skill and without it. */
void Moves()
{
	std::string error;
	CHECKM(graph.Load(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Skills-v2.json"), error), "%s", error.c_str());
	World rig;
	const float deck = 200000.f, floor = deck + 2.f;
	rig.PutAt(Piece::GateWall, {0.f, 0.f, deck});
	rig.PutAt(Piece::ArenaDeck, {0.f, 0.f, deck}, 0.f, {4.f, 4.f, 1.f});
	rig.PutAt(Piece::Rope, {-3000.f, 2500.f, deck + 400.f});
	rig.BuildSolids();
	W = &rig;
	for (const float hz : {30.f, 60.f, 144.f})
	{
		const float dt = 1.f / hz;
		const auto For = [dt](Runner& r, float s) { for (float t = 0.f; t < s; t += dt) { r.Tick(dt); } };
		const auto Try = [&](Vec3 at, float yaw, std::initializer_list<Ability> skills, const std::function<void(Runner&)>& run) { Runner r({at.x, at.y, floor + at.z}, yaw); for (const Ability a : skills) { r.Give(a); CHECK(r.book.Has(a)); } run(r); return r; };
		// Backdraft: with the stick away from the wall, a jump carries him out backwards, and much farther.
		float out[2] = {};
		const auto Away = [&](float& far_) { return [&](Runner& r) { r.in.move = {1.f, 0.f, 0.f}; r.in.jump = r.in.jumpHeld = true; For(r, 1.1f); CHECK(r.walk.s.gait == Gait::Climb); const float from = r.walk.s.pos.x; r.in.move = {-1.f, 0.f, 0.f}; r.in.jump = true; r.in.jumpHeld = false; for (float t = 0.f; t < 3.f && !(r.walk.s.grounded && t > 0.2f); t += dt) { r.in.move = {}; if (t < dt) { r.in.move = {-1.f, 0.f, 0.f}; } r.Tick(dt); } far_ = from - r.walk.s.pos.x; }; };
		Try({-345.f, 0.f, 0.f}, 0.f, {}, Away(out[0])); Try({-345.f, 0.f, 0.f}, 0.f, {Ability::Backdraft}, Away(out[1]));
		CHECKM(out[1] > out[0] * 1.4f && out[1] > 500.f, "a jump off a wall goes %.0f cm, with Backdraft %.0f", D(out[0]), D(out[1]));
		// Wire Dance: a rope is a road. Without it he creeps, and it throws him off in the end.
		float over[2] = {}, left[2] = {};
		const auto Rope = [&](int i) { return [&, i](Runner& r) { r.in.move = {1.f, 0.f, 0.f}; r.in.sprint = true; const float from = r.walk.s.pos.x; For(r, 1.5f); CHECKM((r.walk.s.floorTags & ST_Wire) != 0, "he is not on the rope"); over[i] = r.walk.s.pos.x - from; left[i] = r.walk.s.grip; }; };
		Try({-3800.f, 2500.f, 420.f}, 0.f, {}, Rope(0)); Try({-3800.f, 2500.f, 420.f}, 0.f, {Ability::WireDance}, Rope(1));
		CHECKM(over[1] > over[0] * 2.f && left[1] > 0.99f && left[0] < 0.97f, "on a rope %.0f cm and grip %.2f, with Wire Dance %.0f and %.2f", D(over[0]), D(left[0]), D(over[1]), D(left[1]));
		// Corner Turn: a run along a wall goes on round its end.
		float round[2] = {};
		const auto Corner = [&](int i) { return [&, i](Runner& r) { r.in.move = {0.f, 1.f, 0.f}; r.in.sprint = true; For(r, 0.7f); r.in.jump = r.in.jumpHeld = true; r.in.move = Norm({0.25f, 1.f, 0.f}); for (float t = 0.f; t < 2.f; t += dt) { r.Tick(dt); if (r.walk.s.gait == Gait::WallRun && r.walk.s.wall.y > 0.9f) { round[i] += dt; } } }; };
		Try({-352.f, 300.f, 0.f}, 90.f, {Ability::Sidewinder}, Corner(0)); Try({-352.f, 300.f, 0.f}, 90.f, {Ability::Sidewinder, Ability::CornerTurn}, Corner(1));
		CHECKM(round[0] <= 0.f && round[1] > 0.2f, "%.2f s on the far side of the corner, with Corner Turn %.2f", D(round[0]), D(round[1]));
		// Sky Hook: to a lit anchor he looks at, over nothing.
		float up[2] = {};
		const auto Hook = [&](int i) { return [&, i](Runner& r) { const Vec3 tip = r.walk.s.pos + Vec3(900.f, 0.f, 900.f); r.walk.s.anchors = {tip}; r.in.jump = r.in.jumpHeld = true; For(r, 0.25f); r.in.hook = true; r.in.aimYaw = 0.f; r.in.aimPitch = 42.f; r.top = -1e9f; For(r, 1.2f); up[i] = r.top - floor; CHECK((r.steps[static_cast<int>(Step::Hook)] == 1) == (i == 1)); }; };
		Try({-5000.f, -3000.f, 0.f}, 0.f, {}, Hook(0)); Try({-5000.f, -3000.f, 0.f}, 0.f, {Ability::SkyHook}, Hook(1));
		CHECKM(up[0] < 160.f && up[1] > 700.f, "the anchor takes him to %.0f cm, with Sky Hook %.0f", D(up[0]), D(up[1]));
		// Low Profile: a longer slide, and he comes out of it at a run.
		float slid[2] = {}, pace[2] = {};
		const auto Slide = [&](int i) { return [&, i](Runner& r) { r.in.move = {1.f, 0.f, 0.f}; r.in.sprint = true; For(r, 0.9f); r.in.drop = true; r.Tick(dt); CHECK(r.walk.s.gait == Gait::Slide); while (r.walk.s.gait == Gait::Slide && slid[i] < 5.f) { slid[i] += dt; r.Tick(dt); } pace[i] = Len2D(r.walk.s.vel); }; };
		Try({-5200.f, 3000.f, 0.f}, 0.f, {}, Slide(0)); Try({-5200.f, 3000.f, 0.f}, 0.f, {Ability::LowProfile}, Slide(1));
		CHECKM(slid[1] > slid[0] * 1.15f && pace[1] > pace[0] + 40.f, "a slide takes %.2f s and ends at %.0f, with Low Profile %.2f and %.0f", D(slid[0]), D(pace[0]), D(slid[1]), D(pace[1]));
		if (hz < 61.f && hz > 59.f) { std::printf("  off a wall %.0f/%.0f cm, rope %.0f/%.0f cm, corner %.2f/%.2f s, hook %.0f/%.0f cm, slide %.2f/%.2f s and out at %.0f/%.0f\n", D(out[0]), D(out[1]), D(over[0]), D(over[1]), D(round[0]), D(round[1]), D(up[0]), D(up[1]), D(slid[0]), D(slid[1]), D(pace[0]), D(pace[1])); }
	}
	W = nullptr;
}

/** One key for everything: what it does in front of something is never what it does for the hand that holds a bow, and the nearer one is meant. */
void Keys()
{
	::Hands r; r.Fresh();
	// A knife in a post, and a winch that wants mending. In front of the winch the key mends. Away from it the knife comes back.
	r.Learn(Ability::FieldKit); r.Learn(Ability::ReturnFlight);
	const size_t w = r.Of(CraftKind::Winch);
	r.g.prog.Grant(Weapon::CourierKnives); r.g.prog.ranged = Weapon::CourierKnives; r.d.hero.ranged = Weapon::CourierKnives; r.g.prog.quiver.Of(Ammo::Knife) = 5;
	CHECK(r.Front(w));
	const Vec3 at = r.g.stride.pos; const float yaw = DirYaw(at - r.C(w).pos);
	const auto Throw = [&]
	{
		for (int i = 0; i < 90 && !r.d.hero.drawn; ++i) { Pad p; p.ranged = i == 0 || i == 45; r.Step(p); }
		CHECK(r.d.hero.drawn);
		const auto Aim = [&](Pad p) { p.guard = true; r.Look(at + YawDir(yaw) * 900.f); r.Step(p); };
		for (int i = 0; i < 40; ++i) { Aim({}); }
		Pad p; p.light = p.lightHeld = true; Aim(p);
		for (int i = 0; i < 40; ++i) { Aim({}); }
		r.For(1.f);
	};
	Throw();
	CHECKM(r.d.lodged.size() == 1 && r.g.prog.quiver.Of(Ammo::Knife) == 4, "%zu knives out", r.d.lodged.size());
	r.d.ClearFoes(); CHECK(r.Ready(w)); r.E(); r.For(1.2f);
	CHECKM(r.S(w).done && r.d.lodged.size() == 1 && r.g.prog.quiver.Of(Ammo::Knife) == 4, "the key in front of the winch: mended %d, %zu knives out", r.S(w).done ? 1 : 0, r.d.lodged.size());
	r.For(0.3f); CHECKM(r.g.prompt.verb == Verb::None, "'%s'", r.g.prompt.text.c_str());
	r.E(); r.For(1.5f);
	CHECKM(r.d.lodged.empty() && r.g.prog.quiver.Of(Ammo::Knife) == 5, "the key away from it: %zu knives out", r.d.lodged.size());
	// On a gamepad the same button also heals. A wound comes first, then the knife.
	Throw();
	CHECK(r.d.lodged.size() == 1);
	Prefs prefs; Controls pad;
	const auto Button = [&] { ab::Hands h; h.gamepad = true; (void)pad.Read(r.step, h, r.g, prefs); h.down[static_cast<int>(Bind::Interact)] = true; const Pad p = pad.Read(r.step, h, r.g, prefs); r.Step(p); h.down[static_cast<int>(Bind::Interact)] = false; (void)pad.Read(r.step, h, r.g, prefs); r.For(2.f); };
	r.d.hero.hp = 30.f; const int had = r.d.hero.heals; Button();
	CHECKM(r.d.hero.heals == had - 1 && r.d.hero.hp > 31.f && r.d.lodged.size() == 1, "the button for a wounded man: %d charges of %d, %zu knives out", r.d.hero.heals, had, r.d.lodged.size());
	r.d.hero.hp = r.d.hero.MaxHp(r.g.book); Button();
	CHECKM(r.d.hero.heals == had - 1 && r.d.lodged.empty(), "the button for a healthy man: %d charges, %zu knives out", r.d.hero.heals, r.d.lodged.size());

	// Somebody on his arm in front of a bare hook: with the skill he hangs the light and does not let go of him. Without it there is only letting go.
	const Traffic::Haven hook = r.g.roads.havens[0];
	for (const bool has : {false, true})
	{
		r.Fresh(); if (has) { r.Learn(Ability::LanternLine); }
		CHECK(r.Beside(hook.pos, hook.yaw)); r.g.onArm = 0; r.Step();
		CHECKM(r.g.prompt.verb == Verb::Ward && (r.g.prompt.text == "Let go") == !has, "%s the skill: '%s'", has ? "with" : "without", r.g.prompt.text.c_str());
		r.g.onArm = 0; r.E(); CHECKM(r.g.prog.facts.count(hook.id) == (has ? 1u : 0u), "the light is %s", has ? "still dark" : "lit");
		r.g.onArm = -1;
	}
}

/** What the three paths and the wardrobe keep, saved and loaded, and saves from before all of it in each of the four versions. */
void Saves()
{
	::Hands r; r.Fresh(); std::string e;
	const Weapon prize = static_cast<Weapon>(1);      // the trophy of the first guardian
	r.Learn(Ability::Masterwork); r.Hold(prize);
	r.g.prog.crafted = {r.C(r.Of(CraftKind::Winch)).id, "want-" + r.C(r.Of(CraftKind::Winch, 1)).id}; r.g.prog.master = prize; r.g.prog.mastery[static_cast<int>(prize)].modifier = 2;
	r.g.prog.marks.insert(r.world.reachMarks.back().id); r.g.prog.facts.insert(r.g.roads.havens[0].id); r.g.prog.facts.insert(r.g.roads.havens[0].id + "-1");
	r.g.prog.wardrobe.look[0] = Wardrobe::kOwnClothes; r.g.prog.wardrobe.silver = 321;
	const std::string text = r.g.SaveText();
	CHECKM(r.g.LoadGame(text, "", e), "%s", e.c_str());
	CHECK(SavesBack(r.g));
	CHECK(r.g.prog.crafted.size() == 2 && r.g.prog.master == prize && r.g.prog.mastery[static_cast<int>(prize)].modifier == 2 && r.g.prog.wardrobe.look[0] == Wardrobe::kOwnClothes);
	CHECK(r.S(r.Of(CraftKind::Winch)).done && r.g.reachState.marks.back().on && r.g.prog.facts.count(r.g.roads.havens[0].id) == 1);
	// What each version did not know yet.
	static const std::set<std::string> fourth = {"crafted", "master", "look", "finds", "hung", "nextFind", "armorTraits", "weaponTraits", "parties", "errands", "alerts", "hunted", "broken", "arms", "crossed"}, third = {"freed", "trials", "quiver", "ranged", "racks"}, second = {"elements", "element", "mounts", "mount", "called", "marks"};
	const Json all = Json::Parse(text.substr(text.find('\n') + 1), e);
	for (int version = 1; version <= 4; ++version)
	{
		Json j = Json::Object();
		for (const auto& [name, v] : all.Fields()) { if (!fourth.count(name) && (version > 2 || !third.count(name)) && (version > 1 || !second.count(name))) { j.Set(name, v); } }
		const std::string body = j.Dump(); char head[64]; std::snprintf(head, sizeof head, "AFTERBELL-SAVE %d %08x\n", version, Checksum(body));
		CHECKM(r.g.LoadGame(head + body, "", e), "version %d: %s", version, e.c_str());
		CHECKM(r.g.prog.wardrobe.silver == 321 && r.g.prog.Owns(prize), "version %d has lost what it knew", version);
		CHECKM(r.g.prog.crafted.empty() && r.g.prog.master == Weapon::Count && r.g.prog.wardrobe.look[0] == -1 && !r.S(r.Of(CraftKind::Winch)).done, "version %d knows what had not been built", version);
		// It is a whole game: it runs, the new things are there and work, and it saves in the version of today.
		r.d.invincible = true; r.For(0.5f); CHECK(r.g.craft.works.size() == r.world.crafts.size() && r.g.reachState.marks.size() == r.world.reachMarks.size());
		if (!r.g.book.Has(Ability::FieldKit)) { r.Learn(Ability::FieldKit); }
		const size_t w = r.Of(CraftKind::Winch); for (const Outpost& o : r.world.outposts) { r.g.prog.freed.insert(o.id); } r.Load();
		CHECK(r.Front(w) && r.Ready(w)); r.E(); r.For(0.2f); CHECKM(r.S(w).done, "version %d: the winch does not turn", version);
		const std::string next = r.g.SaveText(); CHECKM(next.rfind("AFTERBELL-SAVE 4 ", 0) == 0 && r.g.LoadGame(next, "", e) && r.g.SaveText() == next, "version %d changes when it is loaded again", version);
	}
}

// Words that are drawn twice, for their shadow, are the same words.
/** Every prompt of the hands, with the skill and without it, a word over somebody's head and the line under the reticle, at every shape of the screen and every size of the letters: nothing leaves the page or lies on something else. */
void Page_()
{
	::Hands r; r.Fresh(); TypeRuler ruler{AB_ROOT}; Prefs prefs; Screens s; UiInput none;
	struct Box { float x0, x1, y0, y1; std::string t; };
	int views = 0, faults = 0; std::set<std::string> read;
	const auto Look = [&](const std::string& about)
	{
		for (const float a : {16.f / 9.f, 16.f / 10.f, 21.f / 9.f, 4.f / 3.f})
		{
			for (const float size : {0.9f, 1.f, 1.15f, 1.3f})
			{
				prefs.Set(Opt::TextScale, size); s.Home(Page::None);
				for (int i = 0; i < 3; ++i) { s.Frame(0.0166f, r.g, prefs, none, a, &ruler); }
				++views;
				std::vector<Box> all; bool there = false;
				for (const Canvas::Cmd& c : s.canvas.cmds)
				{
					if (c.kind != Canvas::Kind::Text || c.ink.a < 0.02f) { continue; }
					there = there || about.find(c.text) != std::string::npos;
					const float tw = ruler.Width(c.text, c.size, c.face), x0 = c.align == Align::Left ? c.x : c.align == Align::Right ? c.x - tw : c.x - tw * 0.5f;
					const Box b{x0, x0 + tw, c.y + c.size * 0.25f, c.y + c.size * 0.85f, c.text};
					if (b.x0 < -2.f || b.x1 > 1080.f * a + 2.f || c.y < -2.f || c.y + c.size > 1082.f) { ++faults; std::printf("  shape %.2f, letters %.2f: '%s' leaves the page\n", D(a), D(size), c.text.c_str()); }
					for (const Box& o : all) { if (o.t != b.t && std::min(b.x1, o.x1) - std::max(b.x0, o.x0) > 2.f && std::min(b.y1, o.y1) - std::max(b.y0, o.y0) > 2.f) { ++faults; std::printf("  shape %.2f, letters %.2f: '%s' lies on '%s'\n", D(a), D(size), c.text.c_str(), o.t.c_str()); } }
					all.push_back(b);
				}
				CHECKM(there, "'%s' is not on the page", about.c_str());
			}
		}
	};
	// With a quest in the corner, as in a real game.
	r.g.quests.Start(r.g.quests.defs[3].id); r.g.prog.tracked = r.g.quests.defs[3].id;
	for (const bool has : {false, true})
	{
		for (int k = 0; k < kCraftKinds; ++k)
		{
			const CraftKind kind = static_cast<CraftKind>(k);
			if (has && SkillOf(kind) != Ability::Count) { r.Learn(SkillOf(kind)); }
			const size_t i = r.Of(kind);
			if (kind == CraftKind::Box || !r.Front(i)) { continue; }
			const int turns = kind == CraftKind::Winch && !has ? 2 : kind == CraftKind::Mirror && has ? 2 : kind == CraftKind::Stakes && has ? 2 : 1;
			for (int n = 0; n < turns; ++n)
			{
				if (n) { r.E(); r.For(kind == CraftKind::Mirror ? 16.f : 0.5f); r.Front(i); }
				r.d.ClearFoes(); r.Step(); r.said.clear();
				if (r.g.prompt.verb == Verb::None) { continue; }
				read.insert(r.g.prompt.text); Look(r.g.prompt.text);
			}
		}
	}
	r.g.prompt = {Verb::Ward, static_cast<int>(Ability::LastEscort), "Draw them all away from the wounded scout"}; Look(r.g.prompt.text);
	CHECKM(faults == 0, "%d faults in %d views", faults, views); CHECKM(read.size() >= 16, "only %zu prompts", read.size());
	std::printf("  %zu prompts, %d views\n", read.size(), views);
}
} // namespace

int main(int argc, char** argv)
{
	const std::string part = argc > 1 ? argv[1] : "places";
	if (part == "places") { Places(); }
	if (part == "keys") { Keys(); }
	if (part == "page") { Page_(); }
	if (part == "moves") { Moves(); }
	if (part == "saves") { Saves(); }
	return Done(("gaps " + part).c_str());
}
