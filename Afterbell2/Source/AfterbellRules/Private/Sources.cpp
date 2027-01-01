#include "SourceKit.h"
#include "ab/Roads.h"
#include <algorithm>
#include <mutex>
#include <set>

namespace ab
{
namespace
{
/** Steps keep plain texts, so what is put together here has to live as long as the game. */
const char* Keep(const std::string& s)
{
	static std::set<std::string> all;
	static std::mutex door;
	const std::lock_guard<std::mutex> in(door);
	return all.insert(s).first->c_str();
}
Thing Put(const std::string& id, const std::string& name, Region r, const Vec3& at, const char* look, float reach = 220.f)
{
	Thing t;
	t.id = id; t.name = name; t.text = look; t.kind = ThingKind::Relic; t.region = r; t.pos = at; t.reach = reach;
	return t;
}
SourceDef Begin(const char* id, Region r, Weapon prize, Found kind, const char* title) { SourceDef s; s.id = id; s.region = r; s.prize = prize; s.kind = kind; s.title = title; return s; }
QuestDef Assign(const SourceDef& s, const std::string& giver)
{
	QuestDef d; d.xp = 100;    // the weapon is the pay. There are 57 of these, and at 300 each he would be seven levels ahead of the story
	d.id = s.id; d.name = s.title; d.giver = giver; d.kind = QuestKind::Side; d.region = s.region; d.gift = s.prize; d.rounds = IsRanged(s.prize) ? 12 : 0;
	return d;
}
/** Four ways to say it, one land after the other, so that nobody hears the same sentence twice in a day's ride. */
const char* Turn(Region r, const char* a, const char* b, const char* c, const char* e) { const char* const way[] = {a, b, c, e}; return way[static_cast<size_t>(r) % 4]; }
/** For the middle of a sentence. Only an article loses its capital: "the Third Bell", but Halmar. */
std::string Low(std::string s) { for (const char* a : {"The ", "A ", "An "}) { if (s.rfind(a, 0) == 0) { s[0] = static_cast<char>(s[0] - 'A' + 'a'); } } return s; }
std::string High(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') { s[0] = static_cast<char>(s[0] - 'a' + 'A'); } return s; }
std::string NameOf(const World& w, const std::string& thing) { const Thing* t = w.FindThing(thing); if (!t) { return "the keeper"; } return t->name.substr(0, t->name.find(',')); }
Thing Stone(const SourceDef& s, const Vec3& at, const std::string& text) { Thing t = Put(s.id + "-stone", s.title, s.region, at, text.c_str(), 240.f); t.kind = ThingKind::TrialStone; return t; }
} // namespace

namespace kit
{
void Bounty(QuestLog& q, const World& w, const char* id, Region r, Weapon prize, const char* title, const char* paper, Vec3 board, std::vector<Clue> clues, const char* encounter, const char* twist)
{
	SourceDef s = Begin(id, r, prize, Found::Hunt, title);
	const std::string is = id, foe = encounter;
	std::string name;
	for (const Encounter& e : w.encounters) { if (e.id == foe) { s.encounter = foe; name = e.name; } }
	if (s.encounter.empty() && foe == std::string(GetRegion(r).id) + "-hunter") { s.hunter = foe; name = HunterOf(r); }
	if (name.empty()) { s.faults.push_back("there is no encounter '" + foe + "'"); name = "the quarry"; }
	name = name.substr(0, name.find(','));    // "Marten, poacher" is what stands over his head. In a sentence he is Marten
	s.twist = twist;
	s.things.push_back(Put(is + "-board", "Take the notice", r, board, "notice"));
	QuestStep hunt = Make("trail", Goal::Trail, Keep("Follow the trail and end " + Low(name)));
	for (size_t i = 0; i < clues.size(); ++i)
	{
		const std::string sign = is + "-sign-" + std::to_string(i + 1);
		s.things.push_back(Put(sign, "Look at this", r, clues[i].at, "sign"));
		hunt.targets.push_back(sign);
		q.folk.Say(sign, "", {clues[i].text});
	}
	if (!s.encounter.empty()) { hunt.foes = {s.encounter}; }
	hunt.hunted = s.hunter;
	q.folk.Say(is + "-board", "", {paper});
	QuestDef d = Assign(s, is + "-board");
	d.steps = {hunt};
	d.thanks = Turn(r, "It stands beside the board with the paper pinned to it. The watch pays what it promises.", "Somebody has struck the notice through and left the prize under it.", "No clerk, no speech. The prize leans on the board with your notice round it.", "The board pays in kind. It is wrapped, and it is heavier than it looks.");
	d.change = Keep(High(name) + " is dead, and the notice is down.");
	q.defs.push_back(d); q.sources.push_back(s);
}

void Commission(QuestLog& q, const World& w, const char* id, Region r, Weapon prize, const char* title, const char* smith, std::vector<Want3> wants, const char* done)
{
	SourceDef s = Begin(id, r, prize, Found::Commission, title);
	const std::string is = id;
	if (wants.size() != 3) { s.faults.push_back("asks for " + std::to_string(wants.size()) + " things, and it takes three"); }
	std::string list;
	QuestStep find = Make("find", Goal::Use, "");
	for (size_t i = 0; i < wants.size(); ++i)
	{
		const std::string how = wants[i].how, thing = is + "-want-" + std::to_string(i + 1), what = wants[i].what;
		const bool dig = how == "dig", cut = how == "cut", guarded = how.rfind("guarded:", 0) == 0;
		if (!dig && !cut && !guarded && how != "lies" && how != "climb") { s.faults.push_back("nothing is come by with '" + how + "'"); }
		if (guarded) { s.guards = how.substr(8); if (std::none_of(w.encounters.begin(), w.encounters.end(), [&s](const Encounter& e) { return e.id == s.guards; })) { s.faults.push_back("there is no encounter '" + s.guards + "'"); } }
		s.things.push_back(Put(thing, (dig ? "Dig for " : cut ? "Cut " : "Take ") + what, r, wants[i].at, dig ? "mound" : cut ? "stalks" : "bundle"));
		find.targets.push_back(thing);
		list += (i == 0 ? "" : i + 1 == wants.size() ? " and " : ", ") + what;
	}
	find.text = Keep("Find " + list);
	const std::string who = NameOf(w, smith);
	QuestDef d = Assign(s, smith);
	d.steps = {find, Talk("forge", Keep("Bring it all to " + who), smith)};
	d.thanks = done;
	d.change = Keep(std::string(GetWeapon(prize).name) + ", made to measure by " + who + ".");
	q.folk.Say(smith, "at:" + is + "=forge", {done});
	q.folk.Ask(is, {"I could make you something. Bring me " + list + ".", Turn(r, "The iron is mine, and so is the work. Those three are yours to find.", "I have the fire and the hours. I do not have the legs.", "No silver. Silver does not harden.", "Bring them in any order. I only need them in one.")});
	q.defs.push_back(d); q.sources.push_back(s);
}

void Cache(QuestLog& q, const World&, const char* id, Region r, Weapon prize, const char* title, std::vector<Clue> signs, Vec3 at, const char* key)
{
	SourceDef s = Begin(id, r, prize, Found::Cache, title);
	const std::string is = id, when = key;
	QuestStep hunt = Make("trail", Goal::Trail, "Find what the signs lead to");
	for (size_t i = 0; i < signs.size(); ++i)
	{
		const std::string sign = is + "-sign-" + std::to_string(i + 1);
		s.things.push_back(Put(sign, "Look at this", r, signs[i].at, "scratch"));
		hunt.targets.push_back(sign);
		q.folk.Say(sign, "", {signs[i].text});
	}
	s.box = hunt.to = is + "-cache";
	s.things.push_back(Put(s.box, "Open the hidden box", r, at, "case"));
	const char* const locks[][3] = {
		{"low-tide", "low-tide", "Water stands over it. Come back at low tide."}, {"night", "night", Turn(r, "There is something here, but not by daylight. Come back at night.", "By day it is a wall like any other. Come back at night.", "The light is wrong. Whoever hid it did it at night.", "Nothing to see before dark.")},
		{"wind", "wind", Turn(r, "It will not give while the air is still. Wait for a gust.", "Something has to push from the other side. Wait for the wind.", "It hangs too heavy in still air. Wait for a gust.", "It moves with the wind or not at all.")}, {"still", "calm", Turn(r, "It will not hold still in this wind. Wait until the air is calm.", "The wind takes it out of your fingers. Wait until it drops.", "Not while it blows. Wait for calm air.", "It swings too hard to catch. Wait until the air is calm.")}};
	bool known = when.empty();
	for (const auto& l : locks) { if (when == l[0]) { q.folk.Lock(s.box, l[1], l[2]); known = true; } }
	if (!known) { s.faults.push_back("no box opens with '" + when + "'"); }
	s.rule = when;
	QuestDef d = Assign(s, "");
	d.steps = {hunt};
	d.thanks = Turn(r, "Whoever hid it here never came back for it.", "It is wrapped in oilcloth. Somebody meant to come back.", "No name on it and no note. You look for both.", "It has waited long enough.");
	d.change = Turn(r, "The box is empty now, and the signs lead nowhere.", "The signs still point, and there is nothing at the end of them.", "Somebody will follow the same signs one day and find an open box.", "The box is open. A mouse has looked into it.");
	q.defs.push_back(d); q.sources.push_back(s);
}

void Marksman(QuestLog& q, const World& w, const char* id, Region r, Weapon prize, const char* title, const char* keeper, Vec3 mark, std::vector<Target> targets, float seconds, const char* rule)
{
	SourceDef s = Begin(id, r, prize, Found::Marksman, title);
	const std::string law = rule, n = std::to_string(targets.size()), time = std::to_string(static_cast<int>(seconds));
	const char* const more = law == "order" ? " They have an order." : law == "silent" ? " No gun, and two misses are allowed." : law == "wind" ? " Mind the wind." : "";
	if (!law.empty() && !*more) { s.faults.push_back("there is no rule '" + law + "'"); }
	s.rule = law; s.targets = std::move(targets); s.mark = mark; s.seconds = seconds; s.stone = std::string(id) + "-stone";
	s.things.push_back(Stone(s, mark, "Hit " + n + " marks in " + time + " seconds, from here." + more));
	QuestDef d = Assign(s, keeper);
	QuestStep hit = Make("hit", Goal::Trial, Keep("Hit all " + n + " marks in " + time + " seconds from the stone." + more));
	hit.targets = {s.stone};
	d.steps = {hit};
	d.thanks = Turn(r, "All of them. Take it, before I start asking how.", "I counted twice. So did you, I think.", "I have hung those up for years, and nobody ever made me take all of them down.", "Good. Now I need new marks, and you need a better excuse.");
	d.change = Keep("The marks still hang there for " + NameOf(w, keeper) + "'s next guest.");
	q.defs.push_back(d); q.sources.push_back(s);
}

void RegionTrial(QuestLog& q, const World& w, const char* id, Region r, Weapon prize, const char* title, const char* keeper, TrialKind kind, std::vector<Vec3> course, const char* encounter, float seconds)
{
	SourceDef s = Begin(id, r, prize, Found::Trial, title);
	const std::string time = std::to_string(static_cast<int>(seconds)), foes = encounter ? encounter : "";
	s.how = kind; s.seconds = seconds; s.stone = std::string(id) + "-stone"; s.course = std::move(course);
	if (s.course.empty()) { s.faults.push_back("has no course"); s.course.push_back({}); }
	s.mark = s.course.front();
	if (kind == TrialKind::Fight) { s.encounter = foes; if (std::none_of(w.encounters.begin(), w.encounters.end(), [&foes](const Encounter& e) { return e.id == foes; })) { s.faults.push_back("there is no encounter '" + foes + "'"); } }
	const std::string n = std::to_string(s.course.size() - 1);
	const std::string what = kind == TrialKind::Fight ? "Beat three waves in " + time + " seconds" : kind == TrialKind::Race ? "Reach all " + n + " flags in " + time + " seconds" : kind == TrialKind::Climb ? "Climb past all " + n + " flags in " + time + " seconds" : "Light the lamps in the order you are shown, within " + time + " seconds";
	s.things.push_back(Stone(s, s.mark, what + "."));
	QuestDef d = Assign(s, keeper);
	QuestStep win = Make("win", Goal::Trial, Keep(what));
	win.targets = {s.stone};
	d.steps = {win};
	d.thanks = Turn(r, "Nobody has done that in my time. It is yours.", "I had it wrapped to be buried with me. Go on, take it.", "The sand was not through. I looked at it three times.", "So it can be done. That is almost a pity.");
	d.change = Turn(r, "The stone still stands, for whoever thinks he is faster.", "Your time is scratched into the stone. Somebody will try to beat it.", "Children play at being you round the stone.", "The stone still asks everybody who passes.");
	q.defs.push_back(d); q.sources.push_back(s);
}
} // namespace kit

void Racks(World& w)
{
	for (Outpost& o : w.outposts)
	{
		for (int i = 0; i < kWeapons; ++i) { const ArmEntry& e = GetArm(static_cast<Weapon>(i)); if (e.found == Found::Outpost && o.name == e.source) { o.arm = static_cast<Weapon>(i); } }
		// Inside the store, against the back wall, two steps to the right of the chest.
		o.rackYaw = o.chestYaw;
		o.rack = o.chest + YawRight(o.chestYaw) * 150.f - YawDir(o.chestYaw) * 80.f;
	}
}

void Furnish(World& w, const std::vector<SourceDef>& sources)
{
	for (const SourceDef& s : sources)
	{
		for (const Thing& t : s.things) { w.AddThing(t.kind, t.id, t.name, t.region, t.pos, t.yaw, t.text).reach = t.reach; }
		// Whoever guards something a smith wants is there for as long as he wants it.
		for (Encounter& e : w.encounters) { if (e.id == s.guards && e.quest.empty()) { e.quest = s.id; } }
	}
}
void Furnish(World& w)
{
	QuestLog q;
	QuestsCrownreach(q, w); QuestsCedar(q, w); QuestsHarbor(q, w); QuestsAsh(q, w); QuestsWhite(q, w); QuestsCourt(q, w);
	QuestsDelta(q, w); QuestsOchre(q, w); QuestsBasalt(q, w); QuestsOrchard(q, w); QuestsMirror(q, w); QuestsStillwater(q, w);
	Furnish(w, q.sources);
}

std::vector<std::string> SourceFaults(const QuestLog& q, const World& w)
{
	std::vector<std::string> out;
	std::set<int> prizes;
	std::set<std::string> ids;
	const auto Bad = [&out](const SourceDef& s, const std::string& what) { out.push_back(s.id + ": " + what); };
	const auto Room = [&w](const Vec3& at, float reach)
	{
		for (int n = 0; n < 33; ++n)
		{
			const Vec3 p = at + (n == 0 ? Vec3() : YawDir(22.5f * static_cast<float>(n % 16)) * (n <= 16 ? reach * 0.45f : reach * 0.85f));
			const float z = w.Ground(p + Vec3(0.f, 0.f, 120.f), 330.f);
			if (z > -1e8f && std::fabs(z - at.z) < 230.f && w.Free({p.x, p.y, z + 14.f}, 30.f, 160.f)) { return true; }
		}
		return false;
	};
	for (const SourceDef& s : q.sources)
	{
		const QuestDef* d = q.Def(s.id);
		for (const std::string& f : s.faults) { Bad(s, f); }
		if (!d) { Bad(s, "has no quest"); continue; }
		if (!ids.insert(s.id).second) { Bad(s, "is there twice"); }
		if (s.id.size() > 38) { Bad(s, "has an id that is too long"); }
		if (s.prize == Weapon::Count) { Bad(s, "pays nothing"); continue; }
		const ArmEntry& a = GetArm(s.prize);
		if (a.found != s.kind || a.region != s.region) { Bad(s, std::string(a.name) + " is not found that way, or not there: " + GetRegion(a.region).name + ", " + a.source); }
		if (!prizes.insert(static_cast<int>(s.prize)).second) { Bad(s, std::string(a.name) + " is given twice"); }
		if (d->giver.empty() == (s.kind != Found::Cache)) { Bad(s, "has nobody who gives it"); }
		if (!d->giver.empty() && !w.FindThing(d->giver)) { Bad(s, "there is nobody called '" + d->giver + "'"); }
		for (const Thing& t : s.things)
		{
			const Thing* real = w.FindThing(t.id);
			if (!real || Dist(real->pos, t.pos) > 1.f) { Bad(s, t.id + " does not stand in the world, or somewhere else"); continue; }
			const float z = w.Ground(t.pos + Vec3(0.f, 0.f, 120.f), 400.f);
			if (z < -1e8f || std::fabs(z - t.pos.z) > 60.f) { Bad(s, t.id + " stands on no ground"); }
			if (!Room(t.pos, t.reach)) { Bad(s, t.id + " cannot be reached: there is nowhere to stand"); }
			if (t.kind == ThingKind::Relic && t.name.size() > 34) { Bad(s, "the name is too long: " + t.name); }
			for (const Thing& o : w.things) { if (&o != real && o.reach > 0.f && o.kind != ThingKind::Supply && o.path.empty() && Dist(o.pos, t.pos) < 90.f) { Bad(s, t.id + " stands on top of " + o.id); } }
			if (World::RegionAt(t.pos) != s.region) { Bad(s, t.id + " is not in " + GetRegion(s.region).name); }
		}
		const Encounter* foes = nullptr;
		for (const Encounter& e : w.encounters) { if (!s.encounter.empty() && e.id == s.encounter) { foes = &e; } }
		if (foes && foes->foes.empty()) { Bad(s, "nobody is in " + s.encounter); }
		const size_t signs = d->steps[0].targets.size();
		switch (s.kind)
		{
		case Found::Hunt:
			if (s.hunter.empty() && (signs < 2 || signs > 3)) { Bad(s, "has " + std::to_string(signs) + " signs, and it takes two or three"); }
			if (s.twist.empty() || s.twist.size() > 170) { Bad(s, "has no twist, or a very long one"); }
			break;
		case Found::Cache: if (signs < 1) { Bad(s, "has no sign, and nobody would ever know of it"); } break;
		case Found::Commission: if (!s.guards.empty()) { for (const Encounter& e : w.encounters) { if (e.id == s.guards && std::none_of(s.things.begin(), s.things.end(), [&e](const Thing& t) { return Dist(t.pos, e.pos) < e.radius + 1500.f; })) { Bad(s, s.guards + " guards nothing"); } } } break;
		case Found::Marksman:
		{
			if (s.targets.size() < 3 || s.targets.size() > 12) { Bad(s, "has " + std::to_string(s.targets.size()) + " marks"); }
			if (s.seconds < 4.f * static_cast<float>(s.targets.size())) { Bad(s, "leaves less than four seconds for each mark, and a crossbow needs that"); }
			std::set<int> order;
			const Vec3 eye = s.mark + Vec3(0.f, 0.f, 150.f);
			for (size_t i = 0; i < s.targets.size(); ++i)
			{
				const Target& t = s.targets[i];
				order.insert(t.order);
				if (t.period > 0.f && t.period < 2.f) { Bad(s, "mark " + std::to_string(i + 1) + " swings too fast"); }
				for (const float side : {0.f, 1.f, -1.f})
				{
					const Vec3 p = t.at + t.swing * (t.period > 0.f ? side : 0.f), back = Norm(eye - p);
					const float far_ = Dist(p, eye);
					if (far_ < 400.f || far_ > 4200.f) { Bad(s, "mark " + std::to_string(i + 1) + " hangs " + std::to_string(static_cast<int>(far_ / kM)) + " m away, and it takes 4 to 42"); break; }
					if (w.Ray(eye, p + back * 30.f).hit) { Bad(s, "mark " + std::to_string(i + 1) + " cannot be seen from the stone"); break; }
					if (std::fabs(Norm(p - eye).z) > 0.8f) { Bad(s, "mark " + std::to_string(i + 1) + " hangs too steeply over the stone"); break; }
				}
			}
			if (s.rule == "order" && (order.size() != s.targets.size() || *order.begin() != 1 || *order.rbegin() != static_cast<int>(s.targets.size()))) { Bad(s, "the marks are not numbered from 1"); }
			break;
		}
		case Found::Trial:
			if (s.seconds < 20.f) { Bad(s, "is over too soon"); }
			if (s.how == TrialKind::Fight && foes && foes->foes.size() < 3) { Bad(s, "has fewer than three foes for three waves"); }
			if ((s.how == TrialKind::Race || s.how == TrialKind::Climb) && s.course.size() < 4) { Bad(s, "has fewer than three flags"); }
			if (s.how == TrialKind::Puzzle && (s.course.size() < 5 || s.course.size() > 9)) { Bad(s, "takes four to eight lamps"); }
			for (const Vec3& p : s.course) { if (!Room(p, 220.f)) { Bad(s, "goes where nobody can stand"); } }
			break;
		default: break;
		}
	}
	// A quest that hands over a weapon of the catalogue is its source, however it was written.
	std::set<int> gifts;
	for (const QuestDef& d : q.defs) { if (d.gift != Weapon::Count && !gifts.insert(static_cast<int>(d.gift)).second) { out.push_back("quest " + d.id + ": " + GetWeapon(d.gift).name + " is given twice"); } }
	return out;
}
} // namespace ab
