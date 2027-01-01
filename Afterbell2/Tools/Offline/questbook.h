#pragma once
// Every quest, choice and weapon source as the game itself knows them, for the tool that writes Docs/Quests.md and for the test that looks after the book as a whole.
#include "ab/Game.h"
#include <map>
#include <set>
#include <string>
#include <vector>

namespace book
{
enum class Kind { Main, Deed, Story, Hunt, Commission, Cache, Marks, Trial, Rack, Count };
constexpr int kKinds = static_cast<int>(Kind::Count);
inline const char* Name(Kind k) { static const char* const n[] = {"Main", "Deed", "Side quest", "Bounty", "Commission", "Cache", "Marks", "Trial", "Rack"}; return n[static_cast<int>(k)]; }
inline Kind Of(const ab::QuestLog& q, const ab::QuestDef& d)
{
	if (d.kind == ab::QuestKind::Main) { return Kind::Main; }
	if (d.kind == ab::QuestKind::Deed) { return Kind::Deed; }
	const ab::SourceDef* s = q.SourceOf(d.id);
	if (!s) { return Kind::Story; }
	switch (s->kind) { case ab::Found::Commission: return Kind::Commission; case ab::Found::Cache: return Kind::Cache; case ab::Found::Marksman: return Kind::Marks; case ab::Found::Trial: return Kind::Trial; default: return Kind::Hunt; }
}
/** Whoever or whatever it begins with. */
inline std::string Giver(const ab::World& w, const ab::QuestDef& d)
{
	if (const ab::Thing* t = d.giver.empty() ? nullptr : w.FindThing(d.giver)) { return t->name; }
	if (!d.part.empty()) { return "part of " + d.part; }
	if (!d.begins.empty()) { return "begins by itself: `" + d.begins + "`"; }
	if (!d.steps.empty() && d.steps[0].goal == ab::Goal::Trail) { return "whoever finds a sign"; }
	return "the story";
}
inline std::string Reward(const ab::QuestDef& d)
{
	std::string s = std::to_string(d.xp) + " experience";
	if (d.silver > 0) { s += ", " + std::to_string(d.silver) + " silver"; }
	if (d.salvage > 0) { s += ", " + std::to_string(d.salvage) + " salvage"; }
	if (d.gift != ab::Weapon::Count) { s += std::string(", ") + ab::GetWeapon(d.gift).name; }
	if (d.heals > 0) { s += ", one more healing charge"; }
	if (d.mount >= 0) { s += std::string(", ") + ab::GetMount(static_cast<ab::Mount>(d.mount)).name; }
	if (!d.stop.empty()) { s += ", a place to travel to"; }
	return s;
}
/** What everything there is pays once, by region and by where it comes from. */
struct Pay { int n = 0, xp = 0, silver = 0, salvage = 0, ingots = 0, points = 0, weapons = 0; void operator+=(const Pay& o) { n += o.n; xp += o.xp; silver += o.silver; salvage += o.salvage; ingots += o.ingots; points += o.points; weapons += o.weapons; } };
enum class From { Main, Deed, Story, Sources, Guardians, Places, Notes, Streets, Garrisons, Hunter, Count };
constexpr int kFroms = static_cast<int>(From::Count);
inline const char* Name(From f) { static const char* const n[] = {"Main line", "Deeds", "Side quests", "Weapon sources", "Guardians and bells", "Shrines and lookouts", "Discoveries and spirits", "Fights by the road", "Outposts", "Named hunters"}; return n[static_cast<int>(f)]; }
using Purse = std::map<ab::Region, Pay[kFroms]>;
inline Pay Kill(ab::Foe f) { Pay p; p.xp = ab::GetFoe(f).xp; p.silver = 4 + p.xp / 12; return p; }
inline Purse Count(const ab::World& w, const ab::QuestLog& q)
{
	using namespace ab;
	Purse all;
	const auto At = [&all](Region r, From f) -> Pay& { return all[r][static_cast<int>(f)]; };
	for (const QuestDef& d : q.defs)
	{
		const Kind k = Of(q, d);
		Pay p; p.n = 1; p.xp = d.xp; p.silver = d.silver; p.salvage = d.salvage; p.weapons = d.gift != Weapon::Count ? 1 : 0;
		At(d.region, k == Kind::Main ? From::Main : k == Kind::Deed ? From::Deed : k == Kind::Story ? From::Story : From::Sources) += p;
	}
	for (int i = 0; i < kAllBosses; ++i) { Pay p; p.n = 1; p.xp = 500; p.points = 5; p.weapons = 1; At(GetBoss(static_cast<Boss>(i)).region, From::Guardians) += p; }
	for (const Thing& t : w.things)
	{
		Pay p; p.n = 1;
		switch (t.kind)
		{
		case ThingKind::RegionBell: p.xp = 200; At(t.region, From::Guardians) += p; break;
		case ThingKind::Shrine: case ThingKind::Lookout: p.xp = 100; At(t.region, From::Places) += p; break;
		case ThingKind::HiddenShrine: p.xp = 40; p.points = 1; At(t.region, From::Places) += p; break;
		case ThingKind::Discovery: p.xp = 60; At(t.region, From::Notes) += p; break;
		case ThingKind::Winch: case ThingKind::Vent: p.silver = 30; At(t.region, From::Notes) += p; break;
		default: break;
		}
	}
	for (const Encounter& e : w.encounters) { Pay p; p.n = 1; p.xp = e.rescue ? 150 : 0; for (const Foe f : e.foes) { p += Kill(f); } At(e.region, e.rescue ? From::Notes : From::Streets) += p; }
	for (const Outpost& o : w.outposts)
	{
		const int tier = static_cast<int>(o.size);
		Pay p; p.n = 1; p.xp = 380 + 200 * tier; p.silver = 200 + 120 * tier; p.salvage = 9 + 5 * tier; p.ingots = 1 + tier / 2; p.weapons = o.arm != Weapon::Count ? 1 : 0;
		for (const Guard& g : o.guards) { p += Kill(g.foe); }
		At(o.region, From::Garrisons) += p;
	}
	for (int r = 0; r < kRegions; ++r) { Pay p; p.n = 1; p.xp = 400; p.silver = 320; p.salvage = 12; p.ingots = 2; At(static_cast<Region>(r), From::Hunter) += p; }
	return all;
}
/** The whole of Docs/Quests.md. */
inline std::string Page(const ab::World& w, const ab::QuestLog& q)
{
	using namespace ab;
	const auto Cell = [](std::string s) { for (size_t i = 0; (i = s.find('|', i)) != std::string::npos; i += 2) { s.replace(i, 1, "\\|"); } for (char& c : s) { if (c == '\n') { c = ' '; } } return s; };
	int count[kRegions][kKinds] = {}, sum[kKinds] = {};
	for (const QuestDef& d : q.defs) { ++count[static_cast<int>(d.region)][static_cast<int>(Of(q, d))]; }
	for (const Outpost& o : w.outposts) { ++count[static_cast<int>(o.region)][static_cast<int>(Kind::Rack)]; }
	std::string out = "# Quests, choices and where the weapons come from\n\nWritten by `tool_quests` from the tables of the game. Do not edit it by hand: change `Source/AfterbellRules/Private/Quests*.cpp` and run the tool again.\n\n";
	out += "| Region |"; for (int k = 0; k < kKinds; ++k) { out += std::string(" ") + Name(static_cast<Kind>(k)) + " |"; } out += "\n|---|"; for (int k = 0; k < kKinds; ++k) { out += "---:|"; } out += "\n";
	for (int r = 0; r < kRegions; ++r) { out += std::string("| ") + GetRegion(static_cast<Region>(r)).name + " |"; for (int k = 0; k < kKinds; ++k) { out += " " + std::to_string(count[r][k]) + " |"; sum[k] += count[r][k]; } out += "\n"; }
	out += "| **All** |"; for (int k = 0; k < kKinds; ++k) { out += " **" + std::to_string(sum[k]) + "** |"; } out += "\n";
	for (int r = 0; r < kRegions; ++r)
	{
		const Region here = static_cast<Region>(r);
		out += std::string("\n## ") + GetRegion(here).name + "\n\n| Kind | Id | Name | Begins with | What one does | Reward | What stays |\n|---|---|---|---|---|---|---|\n";
		for (int k = 0; k < kKinds; ++k)
		{
			for (const QuestDef& d : q.defs)
			{
				if (d.region != here || static_cast<int>(Of(q, d)) != k) { continue; }
				std::string does; for (const QuestStep& s : d.steps) { does += (does.empty() ? "" : "<br>") + (d.steps.size() > 1 ? std::to_string(&s - &d.steps[0] + 1) + ". " : std::string()) + s.text; }
				std::string stays = d.change;
				if (!d.quiet.empty()) { stays += std::string(stays.empty() ? "" : " ") + "Those who were in the way there do not come back."; }
				out += std::string("| ") + Name(static_cast<Kind>(k)) + " | `" + d.id + "` | " + Cell(d.name) + " | " + Cell(Giver(w, d)) + " | " + Cell(does) + " | " + Cell(Reward(d)) + " | " + Cell(stays) + " |\n";
			}
		}
		for (const Outpost& o : w.outposts) { if (o.region == here && o.arm != Weapon::Count) { out += std::string("| Rack | `") + o.id + "` | " + Cell(o.name) + " | " + std::to_string(o.guards.size()) + " guards | Take it from its rack beside the strongbox, unseen or when the place is free | " + GetWeapon(o.arm).name + " | The rack is empty. A free place can be traveled to and has people in it |\n"; } }
		for (const ChoiceDef& c : q.choices)
		{
			const QuestDef* d = q.Def(c.quest);
			if (!d || d->region != here) { continue; }
			out += "\n**Choice `" + c.id + "`, in `" + c.quest + "`: " + c.title + "** " + c.question + "\n\n";
			for (const ChoiceSide& s : c.side) { out += "- `" + s.id + "`: " + s.act + ". " + s.text + (s.stop.empty() ? "" : " One can travel there from now on.") + "\n"; }
		}
	}
	// Everything small that comes and goes: a stall, a door, a sound, somebody's place. Who takes one of them away sees it here.
	const auto Name = [&w](const std::string& id) { const Thing* t = w.FindThing(id); return t ? t->name + " (`" + id + "`)" : "`" + id + "`"; };
	const auto At = [](const Vec3& v) { char b[48]; std::snprintf(b, sizeof(b), "%.0f, %.0f m", static_cast<double>(v.x / 100.f), static_cast<double>(v.y / 100.f)); return std::string(b); };
	const auto When = [](const std::string& c) { return c.empty() ? std::string("always") : "`" + c + "`"; };
	const auto Row = [&](const char* kind, const std::string& who, const std::string& when, const std::string& what) { out += std::string("| ") + kind + " | " + Cell(who) + " | " + Cell(when) + " | " + Cell(what) + " |\n"; };
	const auto Layers = [](const std::vector<Layer>& v) { std::string t; for (const Layer l : v) { t += (t.empty() ? "" : ", ") + std::to_string(static_cast<int>(l)); } return t; };
	const auto Names = [](const std::vector<std::string>& v) { std::string t; for (const std::string& i : v) { t += (t.empty() ? "`" : ", `") + i + "`"; } return t; };
	out += "\n## What else comes and goes\n\n| What | Who or where | While | |\n|---|---|---|---|\n";
	for (const QuestDef& d : q.defs)
	{
		if (d.gift != Weapon::Count && d.rounds > 0) { Row("Rounds", "`" + d.id + "`", "once", std::to_string(d.rounds) + " for " + GetWeapon(d.gift).name); }
		if (!d.when.empty()) { Row("Kept back", "`" + d.id + "`", When(d.when), "its giver speaks of it"); }
		if (!d.quiet.empty()) { Row("Gone", Names(d.quiet), "`done:" + d.id + "`", ""); }
		if (!d.on.empty() || !d.off.empty()) { Row("Layers", Layers(d.on), "`done:" + d.id + "`", d.off.empty() ? "" : "instead of " + Layers(d.off)); }
		if (!d.stop.empty()) { Row("Travel", Name(d.stop), "`done:" + d.id + "`", ""); }
	}
	for (const ChoiceDef& c : q.choices)
	{
		for (const ChoiceSide& s : c.side)
		{
			const std::string when = "`chose:" + c.id + "=" + s.id + "`";
			if (!s.quiet.empty()) { Row("Gone", Names(s.quiet), when, ""); } if (!s.wake.empty()) { Row("Comes", Names(s.wake), when, ""); }
			if (!s.on.empty() || !s.off.empty()) { Row("Layers", Layers(s.on), when, s.off.empty() ? "" : "instead of " + Layers(s.off)); }
			if (!s.stop.empty()) { Row("Travel", Name(s.stop), when, ""); }
		}
	}
	for (const StallGood& g : q.goods) { Row("Sold", Name(g.stall), When(g.when), g.name + (g.price > 0 ? ", " + std::to_string(g.price) + " silver" : ", no longer")); }
	for (const FolkLock& l : q.folk.locks) { Row("Opens", Name(l.who), When(l.when), l.say); }
	for (const FolkGuest& g : q.folk.guests) { Row("Is there", Name(g.who), When(g.when), ""); }
	for (const FolkPlace& k : q.folk.places) { Row("Stands", Name(k.who), When(k.when), At(k.pos) + (Len2D(k.to) > 0.f ? " to " + At(k.to) : std::string())); }
	for (const FolkName& n : q.folk.names) { Row("Is called", Name(n.who), When(n.when), n.name); }
	for (const FolkSound& f : q.folk.sounds) { Row("Sounds", At(f.at), When(f.when), "`" + f.sound + "`"); }
	for (const FolkWheel& k : q.folk.wheels) { Row("Turns", At(k.at), When(k.when), k.only.empty() ? "" : "there while `" + k.only + "`"); }
	for (const FolkSight& l : q.folk.sights) { Row("Layer", std::to_string(static_cast<int>(l.layer)), When(l.when), ""); }
	return out;
}
} // namespace book
