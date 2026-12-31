// Every weapon that is won at a stone can be won by whoever comes along: with nothing to shoot with, and with one weapon of every style on his belt, however slow, loud or short it is. And every mark is where an
// arrow can get to it. The mark on the stone is what he sees; a slow arrow goes up on its way there, and a lintel that is no trouble to the eye catches it.
// parts: arcs purse bows1 bows2 bows3
#include "chapter.h"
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
/** How much of the way to each mark is free, from where he stands and a little to both sides of it. */
void Arcs(Chapter& r)
{
	r.g.NewGame();
	const std::vector<SourceDef> all = r.g.quests.sources;
	int courses = 0;
	for (const SourceDef& s : all)
	{
		if (s.kind != Found::Marksman) { continue; }
		++courses;
		for (const Weapon w : {Weapon::StreetShortbow, Weapon::HushBow, Weapon::YewLongbow})
		{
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
				CHECKM(free * 10 >= tried * 8, "%s: %d of %d arrows from the %s get to mark %zu", s.id.c_str(), free, tried, GetWeapon(w).name, i);
			}
		}
	}
	CHECKM(courses >= 12, "%d courses", courses);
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
} // namespace

int main(int argc, char** argv)
{
	const std::string what = argc > 1 ? argv[1] : "all";
	static Chapter r;
	if (what == "all" || what == "arcs") { Arcs(r); }
	if (what == "all" || what == "purse") { Purse(r); }
	for (int k = 0; k < 3; ++k) { if (what == "all" || what == "bows" + std::to_string(k + 1)) { Bows(r, k); } }
	return Done("fair");
}
