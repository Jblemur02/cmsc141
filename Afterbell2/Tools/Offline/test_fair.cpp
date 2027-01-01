// Every weapon that is won at a stone can be won by whoever comes along: with nothing to shoot with, and with one weapon of every style on his belt, however slow, loud or short it is. And every mark is where an
// arrow can get to it. The mark on the stone is what he sees; a slow arrow goes up on its way there, and a lintel that is no trouble to the eye catches it.
// parts: arcs purse spoils bare bows1 bows2 bows3
#include "whole.h"
#include <set>
using namespace ab;

namespace
{
/** How a full pull leaves the string so that it comes down on the mark: the lower of the two angles, as in the game. */
Vec3 Pulled(const Vec3& from, const Vec3& to, float speed, float fall)
{
	const Vec3 way = to - from;
	const float x = std::max(Len2D(way), 1.f), v2 = speed * speed, root = std::max(0.f, v2 * v2 - fall * (fall * x * x + 2.f * way.z * v2)), rise = std::atan((v2 - std::sqrt(root)) / (fall * x));
	return (Norm(Flat(way)) * std::cos(rise) + Vec3(0.f, 0.f, std::sin(rise))) * speed;
}
/** How much of the way to each mark is free, from where he stands and a little to both sides of it. First in the world of a new game, and then with everything that a quest or a decision can put up close by, one after the other. */
void Arcs(Chapter& r)
{
	r.g.NewGame();
	const auto before = r.world.layers;
	const std::vector<SourceDef> all = r.g.quests.sources;
	int courses = 0, states = 0;
	for (const SourceDef& s : all)
	{
		if (s.kind != Found::Marksman) { continue; }
		++courses;
		std::set<int> with = {-1}; for (const Placement& p : r.world.items) { if (!before.test(static_cast<size_t>(p.layer)) && Dist2D(p.pos, s.mark) < 7000.f) { with.insert(static_cast<int>(p.layer)); } }
		for (const int l : with) for (const Weapon w : {Weapon::StreetShortbow, Weapon::HushBow, Weapon::YewLongbow})
		{
			if (l >= 0) { r.world.SetLayer(static_cast<Layer>(l), true); ++states; }
			const RangedDef& d = GetRanged(w);
			for (size_t i = 0; i < s.targets.size(); ++i)
			{
				int free = 0, tried = 0;
				for (float t = 0.f; t < (Len(s.targets[i].swing) > 0.f ? 12.f : 0.1f); t += 0.5f)
				{
					for (const float side : {-40.f, 0.f, 40.f})
					{
						const Vec3 to = TargetAt(s.targets[i], t), from = s.mark + Vec3(0.f, 0.f, 150.f) + YawRight(DirYaw(to - s.mark)) * side;
						Vec3 at = from, v = Pulled(from, to, d.speed, d.fall);
						bool clear = true;
						for (float k = 0.f; clear && k < 3.f; k += 1.f / 60.f)
						{
							const Vec3 next = at + v * (1.f / 60.f) - Vec3(0.f, 0.f, 0.5f * d.fall / 3600.f);
							v.z -= d.fall / 60.f;
							const float left = Dist(at, to);
							if (left < Dist(at, next) + 45.f) { break; }
							const RayHit h = r.world.Ray(at, next); clear = !h.hit; at = next;
						}
						++tried; free += clear ? 1 : 0;
					}
				}
				CHECKM(free * 10 >= tried * 8, "%s, %s: %d of %d arrows from the %s get to mark %zu", s.id.c_str(), l < 0 ? "a new game" : LayerName(static_cast<Layer>(l)), free, tried, GetWeapon(w).name, i);
			}
			if (l >= 0) { r.world.SetLayer(static_cast<Layer>(l), false); }
		}
	}
	CHECKM(courses >= 12 && states > 40, "%d courses, %d changed places", courses, states);
}
/** The course itself, with one weapon of every style, and with none. */
void Bows(Chapter& r, int part)
{
	r.g.NewGame();
	const std::vector<SourceDef> all = r.g.quests.sources;
	int at = 0;
	for (const SourceDef& s : all)
	{
		if (s.kind != Found::Marksman || at++ % 3 != part) { continue; }
		std::set<Style> had; int won = 0, tried = 0;
		for (int w = -1; w < kWeapons; ++w)
		{
			if (w >= 0 && (!IsRanged(static_cast<Weapon>(w)) || static_cast<Weapon>(w) == s.prize || !had.insert(GetRanged(static_cast<Weapon>(w)).style).second)) { continue; }
			r.Fresh(r.world.FindThing(s.stone)->pos);
			r.g.prog.bosses = (1u << kBosses) - 1u; r.g.prog.bells = (1u << kRegions) - 1u; r.g.prog.facts.insert("crossed");
			if (w >= 0) { r.g.prog.Grant(static_cast<Weapon>(w)); r.g.prog.ranged = static_cast<Weapon>(w); }
			std::string why; const bool ok = r.g.LoadGame(r.g.SaveText(), "", why); CHECKM(ok, "%s", why.c_str());
			r.d.invincible = true; r.Run(0.3f);
			bool good = false;
			for (int k = 0; k < 4 && !good; ++k) { r.g.quests.Start(s.id); good = r.Course(s.id); if (r.d.hero.drawn) { Pad p; p.ranged = true; r.Tick(p); } r.Run(0.5f); }
			const char* name = w < 0 ? "nothing" : GetWeapon(static_cast<Weapon>(w)).name;
			++tried; won += good ? 1 : 0;
			CHECKM(good, "%s cannot be won with %s on his belt", s.id.c_str(), name);
			CHECKM(r.g.trial.loan == Weapon::Count && (w >= 0 || r.g.prog.ranged == Weapon::Count || r.g.prog.ranged == s.prize), "%s: a lent bow stays with him", s.id.c_str());
		}
		std::printf("  %-14s won with %d of %d\n", s.id.c_str(), won, tried);
	}
}
/** A box, a word and a decision each end a quest at the very end of a frame. The save that is written then has to hold what was paid for it. */
void Purse(Chapter& r)
{
	Game& g = r.g;
	const auto Of = [&](const std::string& id) { const Thing* t = r.world.FindThing(id); CHECKM(t != nullptr, "there is no %s", id.c_str()); return t ? t->pos : Vec3(); };
	const auto At = [&](const char* quest, const Vec3& pos)
	{
		r.Fresh(pos); g.quests.Start(quest);
		const QuestDef& d = *g.quests.Def(quest); QuestSave& s = g.prog.quests[quest]; s.step = static_cast<int>(d.steps.size()) - 1; s.at = d.steps.back().id;
		std::string why; const bool ok = g.LoadGame(g.SaveText(), "", why); CHECKM(ok, "%s", why.c_str()); r.d.invincible = true; r.Run(0.3f);
	};
	const auto Paid = [&](const char* quest, int before)
	{
		const QuestDef& d = *g.quests.Def(quest);
		CHECKM(g.quests.Done(quest) && (d.gift == Weapon::Count || g.prog.Owns(d.gift)) && g.prog.xp + 100000 * g.prog.level > before, "%s is over, and nothing is paid in that frame", quest);
		const std::string t = g.SaveText(); std::string why; const bool ok = g.LoadGame(t, "", why); r.d.invincible = true;
		CHECKM(ok && g.prog.Owns(d.gift == Weapon::Count ? Weapon::Refrain : d.gift) && g.prog.xp + 100000 * g.prog.level > before, "%s: the save of that frame has lost it", quest);
	};
	const auto Worth = [&] { return g.prog.xp + 100000 * g.prog.level; };
	const auto End = [&](const char* quest, const std::string& thing, Verb v)
	{
		r.Near(Of(thing), 130.f); r.Run(0.3f);
		CHECKM(g.prompt.verb == v, "%s: he is offered '%s'", quest, g.prompt.text.c_str());
		const int before = Worth();
		for (int k = 0; k < 20 && !g.quests.Done(quest); ++k) { Pad p; p.interact = k % 4 == 0; r.Tick(p); }
		Paid(quest, before);
	};
	At("eelgrass", Of("eelgrass-sign-1"));
	for (const std::string& sign : g.quests.Current("eelgrass")->targets) { CHECK(r.Touch(sign, Verb::Use)); r.Run(0.2f); }
	for (int k = 0; k < 2 && g.tideHigh; ++k) { g.tideLeft = 0.f; r.Run(0.2f); }
	End("eelgrass", "eelgrass-cache", Verb::Use);
	At("number-212", Of("queue-213")); End("number-212", "queue-213", Verb::Talk);
	At("spirit-road", Of("cord-bell")); const int before = Worth();
	g.asking.choice = "vale-spirit"; g.asking.side = 0; g.Answer(true); Paid("spirit-road", before);
}
/** He sets down what he carries in front of somebody else. They can still be spoken to, and it can still be taken up again. */
void Beside(Chapter& r)
{
	Game& g = r.g;
	for (const auto& [who, away] : {std::pair<const char*, float>{"strand-mender", 90.f}, {"ulla", 90.f}, {"mara", 60.f}})
	{
		const Thing* him = r.world.FindThing(who), *bucket = r.world.FindThing("water-bucket"); CHECKM(him && bucket, "%s", who); if (!him || !bucket) { continue; }
		r.Fresh(bucket->pos); g.quests.Start("a-bucket-full"); r.Run(0.3f); const QuestDef& d = *g.quests.Def("a-bucket-full");
		for (size_t k = 0; k < d.steps.size(); ++k) { if (d.steps[k].goal == Goal::Carry && d.steps[k].targets[0] == "water-bucket") { QuestSave& s = g.prog.quests["a-bucket-full"]; s.step = static_cast<int>(k); s.at = d.steps[k].id; break; } }
		CHECK(r.Reload() && r.Touch("water-bucket", Verb::Lift));
		const Vec3 at = him->pos; r.Teleport(at + Vec3(away, 0.f, 0.f)); r.Run(0.5f); CHECKM(r.Press(Verb::Drop) && g.quests.hands.empty(), "%s: it cannot be set down", who); r.Run(0.3f);
		for (int k = 0; k < 2; ++k)
		{
			// All the way round both of them: most of it belongs to the person, and the bucket has its own side.
			int talk = 0, lift = 0; Vec3 lies; CHECK(g.quests.Lies("water-bucket", lies));
			for (int n = 0; n < 24; ++n)
			{
				const Vec3 to = at + YawDir(15.f * static_cast<float>(n)) * 130.f; r.Teleport(to); r.Run(0.1f);
				talk += g.prompt.verb == Verb::Talk && g.prompt.thing == r.world.ThingIndex(who) ? 1 : 0;
				r.Teleport(lies + YawDir(15.f * static_cast<float>(n)) * 60.f); r.Run(0.1f); lift += g.prompt.verb == Verb::Lift ? 1 : 0;
			}
			CHECKM(talk >= 14 && lift >= 12, "beside %s he is offered a word from %d sides of 24, and the bucket from %d", who, talk, lift);
			CHECK(r.Reload());
		}
		r.Teleport(at + Vec3(away + 60.f, 0.f, 0.f)); r.Run(0.3f);
		CHECKM(r.Press(Verb::Lift) && g.quests.hands == "water-bucket", "%s: it cannot be taken up again", who);
	}
}
/** What only opens in the wind stays open long enough for somebody who sees it open and then walks up to it. */
void Gusts(Chapter& r)
{
	Game& g = r.g; int seen = 0; r.Fresh(r.world.FindThing("shrine-crownreach")->pos);
	const std::vector<FolkLock> locks = g.quests.folk.locks;
	for (const FolkLock& l : locks)
	{
		const Thing* box = r.world.FindThing(l.who); if (l.when != "wind" || !box) { continue; }
		++seen; r.Near(box->pos, 200.f); r.d.invincible = true; r.Run(1.f); int opened = 0, calm = 0;
		while (!g.quests.Asleep(*box) && opened < 60 * 60) { r.Tick(); ++opened; }
		while (g.quests.Asleep(*box) && calm < 60 * 60) { r.Tick(); ++calm; }
		opened = 0; while (!g.quests.Asleep(*box) && opened < 60 * 60) { r.Tick(); ++opened; }
		CHECKM(calm > 60 && calm < 60 * 15 && opened > 60 * 4 && opened < 60 * 9, "%s: shut for %d and open for %d ticks", l.who.c_str(), calm, opened);
	}
	CHECKM(seen >= 3, "%d boxes wait for the wind", seen);
}
/** A patrol that is beaten before somebody asks for it stays away until he rests. Nobody may be sent to look for it. */
void Before(Chapter& r)
{
	Game& g = r.g; r.Fresh(r.world.FindThing("shrine-crownreach")->pos); r.d.invincible = true;
	r.Near(OnLand(130.f, 66.f), 1400.f); r.Run(0.5f);
	CHECK(whole::Fell(r, "north-lane", [&] { return g.prog.broken.count("north-lane") > 0; }));
	CHECK(r.Reload() && !g.quests.State("north-watch")); r.d.invincible = true;
	CHECK(r.Touch("captain", Verb::Talk)); r.Run(0.3f); CHECKM(g.quests.Done("north-watch"), "he is sent to an empty lane: '%s'", g.quests.Line("north-watch").c_str());
	CHECK(r.Reload() && g.quests.Done("north-watch") && g.quests.Quiet("north-lane"));
}
/** Every quest there is, brought to its end in one step: what its table promises is what he has afterwards, to the last arrow, and it is not given again. */
void Spoils(Chapter& r)
{
	Game& g = r.g; int n = 0, cleared = 0, shy = 0;
	for (size_t i = 0; i < g.quests.defs.size(); ++i)
	{
		r.Fresh(r.world.FindThing("shrine-crownreach")->pos + Vec3(300.f, 0.f, 0.f));
		const QuestDef d = g.quests.defs[i]; const char* const id = d.id.c_str();
		if (d.steps.empty()) { continue; }
		const auto Out = [&](const std::string& e)
		{
			const Encounter* there = nullptr; for (const Encounter& k : r.world.encounters) { if (k.id == e) { there = &k; } }
			CHECKM(there != nullptr, "%s: nobody is called %s", id, e.c_str()); if (!there) { return 0; }
			r.d.ClearFoes(-1); r.Teleport(there->pos + Vec3(0.f, 3000.f, 0.f)); r.Run(0.5f); const int out = r.Out(e); r.d.ClearFoes(-1); return out;
		};
		// Whoever still keeps it to himself does not give it, however often he is asked.
		const int giver = d.when.empty() || g.quests.Holds(d.when) ? -1 : r.world.ThingIndex(d.giver);
		if (giver >= 0 && g.ThingShown(static_cast<size_t>(giver))) { ++shy; for (int k = 0; k < 8; ++k) { r.Touch(d.giver, Verb::Talk); r.Run(0.1f); } CHECKM(!g.quests.State(d.id), "%s is given before '%s'", id, d.when.c_str()); }
		std::vector<std::string> before; for (const std::string& e : d.quiet) { if (Out(e) > 0) { before.push_back(e); } }
		g.quests.Start(d.id); QuestSave& s = g.prog.quests[d.id]; s.step = static_cast<int>(d.steps.size()) - 1; s.at = d.steps.back().id; r.Tick();
		const Wardrobe was = g.prog.wardrobe; const int heals = g.quests.ExtraHeals(); const Ammo ammo = d.gift == Weapon::Count ? Ammo::None : GetRanged(d.gift).ammo;
		int rounds = 0; if (ammo != Ammo::None) { r.d.quiver->Of(ammo) = 0; }
		CHECKM(!g.quests.Done(d.id) && (d.gift == Weapon::Count || !g.prog.Owns(d.gift)), "%s has paid before its end", id);
		r.said.clear();
		g.quests.defs[i].steps.back().met = +[](const Progress&) { return true; };
		g.quests.Learn("spoils"); r.Tick();
		g.quests.defs[i].steps.back().met = d.steps.back().met;
		const auto Xp = [&] { int sum = 0; for (const auto& k : r.said) { if (k.kind == NoteKind::Reward && k.a == "Quest complete") { sum += std::atoi(k.b.c_str() + 1); } } return sum; };
		if (ammo != Ammo::None) { rounds = r.d.quiver->Of(ammo); }
		CHECKM(g.quests.Done(d.id), "%s does not end", id);
		CHECKM(Xp() == d.xp, "%s pays %d experience, and not %d", id, Xp(), d.xp);
		CHECKM(g.prog.wardrobe.silver == was.silver + d.silver && g.prog.wardrobe.salvage == was.salvage + d.salvage, "%s pays %d silver and %d salvage", id, g.prog.wardrobe.silver - was.silver, g.prog.wardrobe.salvage - was.salvage);
		CHECKM(d.gift == Weapon::Count || g.prog.Owns(d.gift), "%s: the weapon is not his", id);
		if (ammo != Ammo::None) { CHECKM(rounds >= std::min(d.rounds, r.d.Room(ammo)) && rounds > 0, "%s: %d rounds, and not %d", id, rounds, d.rounds); }
		CHECKM(g.quests.ExtraHeals() == heals + d.heals, "%s: %d healing charges more", id, g.quests.ExtraHeals() - heals);
		CHECKM(d.stop.empty() || g.prog.stops.count(d.stop) == 1, "%s: one cannot travel to %s", id, d.stop.c_str());
		const auto Watched = [&](Layer l) { for (const FolkSight& k : g.quests.folk.sights) { if (k.layer == l) { return true; } } return false; };
		const auto Seen = [&](const char* when)
		{
			for (const Layer l : d.on) { CHECKM(r.On(l) || Watched(l), "%s, %s: what it brings is not there", when, id); }
			for (const Layer l : d.off) { CHECKM(!r.On(l) || Watched(l), "%s, %s: what it takes away is still there", when, id); }
		};
		Seen("at once"); const int xp = Xp(), silver = g.prog.wardrobe.silver;
		CHECK(r.Reload()); r.Run(1.f); Seen("after loading");
		CHECKM(Xp() == xp && g.prog.wardrobe.silver == silver, "%s pays twice", id);
		for (const std::string& e : before) { ++cleared; CHECKM(Out(e) == 0, "%s: %s are still there", id, e.c_str()); }
		++n;
	}
	std::printf("  %d quests, %d groups gone, %d not given yet\n", n, cleared, shy); CHECK(n >= 110 && cleared >= 10 && shy >= 3);
}
/** Every other source of a weapon, won by somebody who has the blade he came with, no horse, no second element and not one skill. */
void Bare(Chapter& r)
{
	Game& g = r.g; g.NewGame();
	const std::vector<SourceDef> all = g.quests.sources; int won = 0;
	for (const SourceDef& s : all)
	{
		// The hunter of the roads is fought in test_sources, and two smiths only come to a place that is free.
		if (s.kind == Found::Marksman || !s.hunter.empty()) { continue; }
		r.Fresh(r.world.FindThing("shrine-crownreach")->pos); g.prog.bells = (1u << kRegions) - 1u; g.prog.facts.insert("crossed"); g.prog.mounts = 0u;
		const QuestDef d = *g.quests.Def(s.id);
		for (const Outpost& o : r.world.outposts) { if (d.giver.rfind("freed-" + o.id + "-", 0) == 0) { g.prog.freed.insert(o.id); } }
		std::string why; const bool loads = g.LoadGame(g.SaveText(), "", why); CHECKM(loads, "%s", why.c_str()); r.d.invincible = true; r.Run(0.3f);
		CHECKM(!g.prog.Owns(s.prize) && g.prog.level == 0, "%s: he has it already", s.id.c_str());
		if (d.giver.empty() || d.steps[0].goal == Goal::Trail) { g.quests.Start(s.id); }
		for (int k = 0; k < 6 && !g.quests.State(s.id); ++k) { r.Touch(d.giver, Verb::Talk); r.Run(0.2f); }
		// Whoever guards something may see him late, so he tries again.
		for (int k = 0; k < 30 && g.quests.Active(s.id); ++k) { if (!whole::Next(r, s.id)) { r.Clear(60.f); } }
		const bool ok = g.quests.Done(s.id);
		CHECKM(ok && g.prog.Owns(s.prize), "%s cannot be won with bare hands", s.id.c_str()); won += ok ? 1 : 0;
	}
	std::printf("  %d sources won\n", won); CHECK(won >= 44);
}
} // namespace

int main(int argc, char** argv)
{
	const std::string what = argc > 1 ? argv[1] : "all";
	static Chapter r;
	if (what == "all" || what == "arcs") { Arcs(r); }
	if (what == "all" || what == "purse") { Purse(r); Beside(r); Before(r); Gusts(r); }
	if (what == "all" || what == "spoils") { Spoils(r); }
	if (what == "all" || what == "bare") { Bare(r); }
	for (int k = 0; k < 3; ++k) { if (what == "all" || what == "bows" + std::to_string(k + 1)) { Bows(r, k); } }
	return Done("fair");
}
