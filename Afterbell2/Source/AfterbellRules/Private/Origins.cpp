#include "ab/Game.h"
#include "RangedWorld.h"
#include <algorithm>

// Where every weapon comes from, as far as he knows it, and what he has earned and does not hold.
namespace ab
{
namespace
{
std::string Rumour(const ArmEntry& a)
{
	std::string land = GetRegion(a.region).name;
	if (land.rfind("The ", 0) == 0) { land[0] = 't'; }
	switch (a.found)
	{
	case Found::Trophy: return "A guardian of " + land + " carries it, and does not lend it.";
	case Found::Outpost: return "It is kept in a rack at a guarded place in " + land + ".";
	case Found::Quest: return "Somebody in " + land + " would part with it for a favor.";
	case Found::Hunt: return "There is a notice up in " + land + ", with a name on it and this as the pay.";
	case Found::Commission: return "A smith in " + land + " knows how to make it, and is short of three things.";
	case Found::Cache: return "Somebody hid it in " + land + " and scratched signs, so that he would find it again.";
	case Found::Marksman: return "Somebody in " + land + " has hung up marks, and gives it to whoever hits them all.";
	case Found::Trial: return "It is the prize of the trial of " + land + ".";
	default: return std::string(a.source) + ", " + land + ".";
	}
}
} // namespace

std::vector<Weapon> Game::Owing() const
{
	std::vector<Weapon> out;
	const auto Add = [&](Weapon w) { if (w != Weapon::Count && !prog.Owns(w) && std::find(out.begin(), out.end(), w) == out.end()) { out.push_back(w); } };
	for (const QuestDef& d : quests.defs) { if (d.gift != Weapon::Count && quests.Done(d.id)) { Add(d.gift); } }
	for (const Outpost& o : world->outposts)
	{
		if (prog.freed.count(o.id) || prog.looted.count(o.id)) { Add(HungAt(o.id)); }
		if (prog.freed.count(o.id) || prog.racks.count(o.id)) { Add(o.arm); }
	}
	for (const Thing& t : world->things) { if (t.kind == ThingKind::TrialStone && t.text == kPowderRule && prog.trials.count(t.id)) { Add(Weapon::RainBell); } }
	return out;
}

bool Game::Claim(Weapon w)
{
	const std::vector<Weapon> all = Owing();
	if (atShrine.empty() || std::find(all.begin(), all.end(), w) == all.end()) { return false; }
	// What was still in its rack is not there any more.
	for (const Outpost& o : world->outposts) { if (o.arm == w) { prog.racks.insert(o.id); } }
	int rounds = 10;
	for (const QuestDef& d : quests.defs) { if (d.gift == w) { rounds = d.rounds; } }
	Hand(w, rounds, "Somebody left it at the shrine with your name on it.");
	wantSave = true;
	return true;
}

Origin Game::OriginOf(Weapon w) const
{
	const ArmEntry& a = GetArm(w);
	const std::string from = std::string(a.source) + ", " + GetRegion(a.region).name;
	// Some of the old ones can be had in a second place, and that is no secret.
	const char* second = AlsoFrom(w);
	const std::string also = *second ? std::string(" ") + second + "." : std::string();
	Origin o;
	if (prog.Owns(w)) { o.trace = Sighting::Held; o.text = from; return o; }
	if (a.found == Found::Outpost)
	{
		for (const Outpost& p : world->outposts)
		{
			if (p.arm != w) { continue; }
			const bool free = prog.freed.count(p.id) > 0;
			o.placed = true; o.at = p.pos;
			if (prog.racks.count(p.id)) { o.trace = Sighting::Waits; o.text = "It is gone from its rack at " + p.name + ". Any shrine has it for you."; }
			else if (free) { o.trace = Sighting::Waits; o.at = p.rack; o.text = "It stands in its rack at " + p.name + ", beside the strongbox, and nobody guards it. A shrine can send for it."; }
			else if (prog.met.count(p.id) || prog.looted.count(p.id) || prog.keys.count(p.id)) { o.trace = Sighting::Known; o.text = "In a rack of its own beside the strongbox at " + from + ". It can be stolen, or taken when the place is free."; }
			else { o.trace = Sighting::Rumour; o.placed = false; o.text = Rumour(a); }
			return o;
		}
		o.text = Rumour(a);
		return o;
	}
	// An errand, a notice, a smith, a box, marks or a trial: whatever pays with it.
	for (const QuestDef& d : quests.defs)
	{
		if (d.gift != w) { continue; }
		if (quests.Done(d.id)) { o.trace = Sighting::Waits; o.text = "\"" + d.name + "\" is done, and it is yours. Any shrine has it for you."; return o; }
		if (!quests.State(d.id)) { o.trace = Sighting::Rumour; o.text = Rumour(a) + also; return o; }
		o.trace = Sighting::Known; o.text = "\"" + d.name + "\", " + GetRegion(d.region).name + ". " + quests.Line(d.id) + "." + also;
		const std::vector<Vec3> spots = quests.Markers(d.id);
		if (!spots.empty()) { o.placed = true; o.at = spots[0]; }
		return o;
	}
	if (a.found == Found::Trophy) { o.trace = Sighting::Rumour; o.text = Rumour(a); return o; }
	if (a.found == Found::Core || a.found == Found::Start)
	{
		o.trace = Sighting::Known; o.text = from + "." + also;
		const std::vector<Weapon> all = Owing();
		if (std::find(all.begin(), all.end(), w) != all.end()) { o.trace = Sighting::Waits; o.text += " Any shrine has it for you."; }
		return o;
	}
	// Nothing in the world pays with it yet. The tests name these.
	o.text = Rumour(a);
	return o;
}
} // namespace ab
