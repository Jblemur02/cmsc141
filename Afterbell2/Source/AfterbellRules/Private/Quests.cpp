#include "QuestKit.h"
#include "RangedWorld.h"
#include "ab/FarPlan.h"
#include <cstdio>

namespace ab
{
Vec3 QuestLog::At(const std::string& thing) const
{
	const Thing* t = world->FindThing(thing);
	if (t) { return t->pos; }
	for (const Encounter& e : world->encounters) { if (e.id == thing) { return e.pos; } }
	return {};
}

void QuestLog::Bind(const World* w, Progress* p, const IWorldProbe* pr)
{
	world = w; prog = p; probe = pr;
	defs.clear(); runs.clear();
	const auto Step = [](Goal g, const char* text, std::vector<std::string> targets = {}, float seconds = 0.f, int need = 0) { QuestStep s; s.goal = g; s.text = text; s.targets = std::move(targets); s.seconds = seconds; s.need = need; return s; };
	const auto Go = [](const char* text, const Vec3& at, float reach) { QuestStep s; s.goal = Goal::Reach; s.text = text; s.at = at; s.reach = reach; return s; };
	choices.clear(); goods.clear(); sources.clear(); folk = FolkBook();
	MainLine(*this, *w);
	{
		QuestDef q; q.id = "roof-key"; q.name = "The Courier's Wager"; q.kind = QuestKind::Deed; q.giver = "pell"; q.region = Region::Crownreach; q.xp = 450;
		q.steps = {Step(Goal::Race, "Reach the ferry gate before Pell", {}, 48.f), Go("Use the key on the hall roof west of the tower", world->items.empty() ? Vec3() : OnLand(-170.f, -20.f, 4.5f), 700.f)};
		q.thanks = "Fair is fair. The key fits the skylight of the old hall."; q.change = "The courier's hall is open: a stair, a skylight and a rope onto the west roofs.";
		q.on = {Layer::RoofOpen}; q.off = {Layer::RoofShut};
		defs.push_back(q);
	}
	{
		QuestDef q; q.id = "blind-spirit"; q.name = "By Sound Alone"; q.kind = QuestKind::Deed; q.giver = "tam"; q.region = Region::CedarVale; q.xp = 450;
		q.steps = {Step(Goal::Guide, "Whistle to lead the blind spirit back to the shrine")};
		q.thanks = "It is home. Listen, the wood has gone quiet."; q.change = "The spirit keeps the shrine road. The Veiled no longer hunt in the Vale."; q.quiet = {"vale-veiled"};
		defs.push_back(q);
	}
	{
		QuestDef q; q.id = "tide-lamps"; q.name = "Five Lamps at Low Tide"; q.kind = QuestKind::Deed; q.giver = "mara"; q.region = Region::DrownedHarbor; q.xp = 450;
		q.steps = {Step(Goal::Use, "Light all five dock lamps before the tide returns", {"dock-lamp-1", "dock-lamp-2", "dock-lamp-3", "dock-lamp-4", "dock-lamp-5"})};
		q.thanks = "Look at that. Ships can find us again."; q.change = "The docks are lit and a new pier is open."; q.on = {Layer::DocksLit}; q.off = {Layer::DocksDark};
		defs.push_back(q);
	}
	{
		QuestDef q; q.id = "lower-streets"; q.name = "Clear the Lower Streets"; q.kind = QuestKind::Deed; q.giver = "foreman"; q.region = Region::AshSteps; q.xp = 450;
		q.steps = {Step(Goal::Use, "Climb the furnaces and open three vents", {"vent-1", "vent-2", "vent-3"}), Step(Goal::Use, "Send the trapped workers to the shrine", {"evacuee-1", "evacuee-2", "evacuee-3", "evacuee-4"})};
		q.thanks = "All four. I had written their names already."; q.change = "The lower road is clear and an ore rope runs above it."; q.on = {Layer::FurnaceClear}; q.off = {Layer::FurnaceBlocked};
		defs.push_back(q);
	}
	{
		QuestDef q; q.id = "bell-choir"; q.name = "The Missing Choir"; q.kind = QuestKind::Deed; q.giver = "abbess"; q.region = Region::WhiteCrown; q.xp = 450;
		q.steps = {Step(Goal::Use, "Follow the singing and find five choristers", {"chorister-1", "chorister-2", "chorister-3", "chorister-4", "chorister-5"})};
		q.thanks = "Five voices. I counted twice."; q.change = "The monastery lamp burns and a bell anchor hangs above the pass."; q.on = {Layer::ChoirFound}; q.off = {Layer::ChoirLost};
		defs.push_back(q);
	}
	{
		QuestDef q; q.id = "old-bridge"; q.name = "Raised from Below"; q.kind = QuestKind::Deed; q.giver = "mason"; q.region = Region::HangingCourt; q.xp = 450;
		q.steps = {Step(Goal::Use, "Turn the three winches under the aqueduct", {"winch-1", "winch-2", "winch-3"})};
		q.thanks = "She holds. Seven hundred years, and she holds."; q.change = "The old bridge reaches the Hanging Court."; q.on = {Layer::BridgeRaised}; q.off = {Layer::BridgeFallen};
		defs.push_back(q);
	}
	const auto Side = [&](const char* id, const char* name, const char* giver, Region r, QuestStep s, const char* thanks, const char* change) { QuestDef q; q.id = id; q.name = name; q.giver = giver; q.region = r; q.steps = {std::move(s)}; q.thanks = thanks; q.change = change; defs.push_back(q); return defs.size() - 1; };
	size_t i = Side("three-cats", "Three Cats", "asha", Region::Crownreach, Step(Goal::Use, "Find Asha's cats on the roofs", {"cat-1", "cat-2", "cat-3"}), "That is all of them. Take a lamp. It keeps the cold off.", "Asha's lamp travels with you: one more healing charge.");
	defs[i].heals = 1;
	i = Side("north-watch", "The Watch Has Turned", "captain", Region::Crownreach, Step(Goal::Clear, "Clear the north lane", {"north-lane"}), "The stores are open. Tell nobody it was a stranger.", "The lane patrols are gone from Crownreach.");
	defs[i].quiet = {"north-lane", "west-lane"};
	i = Side("mill-rope", "A Rope over the Gorge", "orla", Region::CedarVale, Step(Goal::Use, "Bring the iron hook from the crag", {"mill-hook"}), "There. Run it, ride it, I do not care. It holds.", "A rope and a footbridge cross the gorge by the mill.");
	defs[i].on = {Layer::MillFixed}; defs[i].off = {Layer::Mill};
	i = Side("nine-bells", "Nine Bells", "hunter", Region::CedarVale, Step(Goal::Clear, "Track and end the hound with nine bells", {"nine-bells"}), "Quiet. First quiet night in a month.", "The hounds have left the Vale road.");
	defs[i].quiet = {"nine-bells", "vale-hounds"};
	i = Side("name-boards", "Something to Bury", "net-mender", Region::DrownedHarbor, Step(Goal::Use, "Recover three name boards from the wrecks", {"board-1", "board-2", "board-3"}), "I will take you anywhere with a dock. No charge, ever.", "The net mender's boat runs between the Harbor and Crownreach.");
	defs[i].stop = "ferry-gate";
	i = Side("stolen-tools", "Three Husks, One Hammer", "smith", Region::AshSteps, Step(Goal::Clear, "Take back the tools by the ore tracks", {"tool-thieves"}), "Good steel. The lift runs again, by the way.", "The ore lift climbs to the Upper Step.");
	defs[i].stop = "upper-step"; defs[i].quiet = {"tool-thieves"};
	i = Side("warm-bread", "While It Is Warm", "porter", Region::WhiteCrown, Step(Goal::Deliver, "Carry the bread to the path-keeper while it is warm", {"path-keeper"}, 100.f), "He ate? Good. He says the cairn is yours to use.", "The path-keeper's cairn is a new resting place on the pass.");
	defs[i].stop = "pass-cairn";
	i = Side("three-names", "Names in the Stone", "scribe", Region::HangingCourt, Step(Goal::Use, "Find three carved names", {"name-1", "name-2", "name-3"}), "Read them aloud when you pass. That is all they want.", "The names are back in the wall. They will carry you to the bridge head.");
	defs[i].stop = "bridge-head";
	RangedQuests(defs);

	// Two animals of the first shore. Each can be found before anybody asks for help.
	{
		QuestDef q; q.id = "snare"; q.name = "The Snare"; q.giver = "woodward"; q.region = Region::CedarVale; q.xp = 450;
		q.steps = {Step(Goal::Clear, "Drive the poachers from the stag on the west rim", {"snare-poachers"}), Step(Goal::Use, "Cut the three ropes that hold him", {"snare-rope-1", "snare-rope-2", "snare-rope-3"}), Step(Goal::Befriend, "Stand still and let the stag come to you", {"bracken"})};
		q.thanks = "I heard him go over the long trunk this morning. Did you know they could do that with a rider?"; q.change = "Bracken runs free. He clears fallen trees and crosses the long trunks over both cuttings.";
		q.on = {Layer::SnareCut}; q.off = {Layer::SnareSet}; q.quiet = {"snare-poachers"};
		q.mount = static_cast<int>(Mount::Bracken); q.stands = At("snare-stag"); q.faces = 100.f; q.early = true;
		defs.push_back(q);
	}
	{
		QuestDef q; q.id = "beacon"; q.name = "The Keeper's Wolf"; q.giver = "beacon-keeper"; q.region = Region::DrownedHarbor; q.xp = 450;
		q.steps = {Step(Goal::Use, "Take the lamp oil from the wrecked skiff on the shore", {"beacon-oil"}), Step(Goal::Use, "Wade the drowned causeway at low tide and light the beacon", {"beacon-fire"}), Step(Goal::Befriend, "Stand still and let the wolf come to you", {"rill"})};
		q.thanks = "Four winters she sat out there. She was waiting for the light, not for him."; q.change = "The beacon burns and the outer pier is open. Rill crosses the shallows and the salt bars as if they were dry.";
		q.on = {Layer::BeaconLit}; q.off = {Layer::BeaconDark}; q.stop = "outer-pier";
		q.mount = static_cast<int>(Mount::Rill); q.stands = At("beacon-wolf"); q.faces = 250.f; q.early = true;
		defs.push_back(q);
	}

	stopDefs = {{"ferry-gate", "Ferry Gate", OnLand(0.f, 138.f, 0.1f), 90.f}, {"upper-step", "The Upper Step", Vec3(447.f, -1148.f, 136.1f) * kM, 180.f},
		{"pass-cairn", "Path-keeper's Cairn", OnLand(1124.f, -140.f, 0.1f), 0.f}, {"bridge-head", "The Bridge Head", OnLand(1070.f, 896.f, 0.1f), 180.f}, {"outer-pier", "The Outer Pier", OnLand(-1094.f, 570.f, 0.1f), 220.f}};
	// Chapters, their choices and what people say. Each region has a file of its own, and all of them come before what people say anyway.
	QuestsCrownreach(*this, *w); QuestsCedar(*this, *w); QuestsHarbor(*this, *w); QuestsAsh(*this, *w); QuestsWhite(*this, *w); QuestsCourt(*this, *w);
	QuestsDelta(*this, *w); QuestsOchre(*this, *w); QuestsBasalt(*this, *w); QuestsOrchard(*this, *w); QuestsMirror(*this, *w); QuestsStillwater(*this, *w);
	FolkLines(*this, *w);
	for (const auto chapter : more) { chapter(*this, *w); }
	Mend();
}

/** Finds the place of every running quest again. Quests have gained steps since the oldest saves, so the name of a step counts and its number does not. */
void QuestLog::Mend()
{
	for (const QuestDef& d : defs)
	{
		QuestSave* s = State(d.id);
		if (!s || s->done) { continue; }
		const int last = static_cast<int>(d.steps.size()) - 1;
		int at = s->at.empty() ? -1 : StepOf(d, s->at);
		if (at < 0) { at = s->at.empty() ? OldStep(d, s->step) : std::clamp(s->step, 0, last); }
		if (at != s->step && s->at.empty()) { s->got.clear(); }
		s->step = std::clamp(at, 0, last);
		s->at = d.steps[static_cast<size_t>(s->step)].id;
	}
	// The bells may have been rung before there was a gate to tell of it.
	if (prog->FarBells() >= 5) { prog->facts.insert("far-gates"); }
	if (!prog->tracked.empty() && !Active(prog->tracked)) { prog->tracked = Active("last-ferry") ? "last-ferry" : ""; }
	// Whoever has met the Ferryman before there was a far shore still has a boat to pay for.
	if (Def("boat-owes") && (prog->ending != Ending::None || prog->Has(Boss::LastFerryman)) && !Fact("ledger-home")) { Start("boat-owes"); }
	Settle();
}

const QuestDef* QuestLog::Def(const std::string& id) const { for (const QuestDef& d : defs) { if (d.id == id) { return &d; } } return nullptr; }
/** What this person asks for now: the first quest that is not done, or the last one that is. */
const QuestDef* QuestLog::ByGiver(const std::string& thing) const
{
	const QuestDef* last = nullptr;
	for (const QuestDef& d : defs)
	{
		if (d.giver.empty() || d.giver != thing || !(State(d.id) || Holds(d.when))) { continue; }
		// A weapon to be earned never waits for the end of an errand, and no errand for that of a weapon. Two errands of one person come one after the other.
		if (last && !Done(last->id)) { if (!State(d.id) && (SourceOf(d.id) || SourceOf(last->id))) { return &d; } continue; }
		last = &d;
		if (!State(d.id)) { break; }
	}
	return last;
}
const QuestStep* QuestLog::Current(const std::string& id) const
{
	const QuestDef* d = Def(id);
	const QuestSave* s = State(id);
	return d && s && !s->done && s->step < static_cast<int>(d->steps.size()) ? &d->steps[static_cast<size_t>(s->step)] : nullptr;
}

void QuestLog::Start(const std::string& id)
{
	const QuestDef* d = Def(id);
	if (!d || State(id)) { return; }
	prog->quests[id] = QuestSave();
	prog->quests[id].at = d->steps[0].id;
	if (prog->tracked.empty() || (d->kind != QuestKind::Main && d->part.empty())) { prog->tracked = id; }
	notes.push_back({NoteKind::Quest, d->name, d->steps[0].text});
	changed = true;                          // saved at once: nobody should have to hear a giver out twice
	Settle();
}
int QuestLog::StepOf(const QuestDef& d, const std::string& step) const { for (size_t i = 0; i < d.steps.size(); ++i) { if (!step.empty() && d.steps[i].id == step) { return static_cast<int>(i); } } return -1; }
bool QuestLog::Past(const std::string& quest, const std::string& step) const
{
	const QuestDef* d = Def(quest);
	const QuestSave* s = State(quest);
	const int at = d ? StepOf(*d, step) : -1;
	return s && at >= 0 && (s->done || s->step > at);
}

void QuestLog::Advance(const QuestDef& d)
{
	QuestSave& s = prog->quests[d.id];
	if (s.done) { return; }
	if (timed == d.id) { timed.clear(); course.clear(); }
	if (handsFor == d.id) { hands.clear(); handsFor.clear(); }
	runs.erase(d.id);
	++s.step;
	s.got.clear(); s.at.clear(); s.spot = {}; s.along = 0; s.lies.clear();
	changed = true;
	if (s.step < static_cast<int>(d.steps.size()))
	{
		const QuestStep& next = d.steps[static_cast<size_t>(s.step)];
		s.at = next.id;
		notes.push_back({NoteKind::Quest, d.name, next.text});
		return;
	}
	s.done = true;
	xpEarned += d.xp;
	finished.push_back(d.id);
	if (!d.stop.empty()) { prog->stops.insert(d.stop); }
	if (prog->tracked == d.id) { prog->tracked = !d.part.empty() && Active(d.part) ? d.part : Active("last-ferry") ? "last-ferry" : Active("boat-owes") ? "boat-owes" : ""; }
	notes.push_back({NoteKind::QuestDone, d.name, d.change});
}

void QuestLog::Collect(const QuestDef& d, const std::string& what)
{
	const QuestStep* step = Now(d);
	QuestSave& s = prog->quests[d.id];
	if (!step || !s.got.insert(what).second) { return; }
	const int need = step->need ? step->need : static_cast<int>(step->targets.size());
	if (static_cast<int>(s.got.size()) >= need) { Advance(d); return; }
	char line[96];
	std::snprintf(line, sizeof(line), "%d of %d", static_cast<int>(s.got.size()), need);
	notes.push_back({NoteKind::Toast, d.name, line});
}

int QuestLog::Rang(const QuestStep& s) const { int n = 0; for (const std::string& id : s.targets) { const Thing* t = world->FindThing(id); n += t && prog->Rung(t->region) ? 1 : 0; } return n; }
bool QuestLog::Met(const QuestDef& d, const QuestStep& s) const
{
	if ((!s.fact.empty() && Fact(s.fact)) || (s.met && s.met(*prog))) { return true; }
	const auto All = [&s](const std::set<std::string>& in) { return !s.targets.empty() && std::all_of(s.targets.begin(), s.targets.end(), [&in](const std::string& id) { return in.count(id) > 0; }); };
	switch (s.goal)
	{
	case Goal::SlayAny: return prog->BossCount() >= s.need;
	case Goal::Slay: return prog->Has(s.boss) && (s.also == Boss::Count || prog->Has(s.also));
	case Goal::Bells: return Rang(s) >= s.need;
	case Goal::Choose: return prog->ending != Ending::None;
	// A patrol he has beaten before anybody asked stays away until he rests. Nobody sends him to look for it.
	case Goal::Clear: return !s.targets.empty() && (prog->cleared.count(s.targets[0]) > 0 || prog->broken.count(s.targets[0]) > 0);
	case Goal::Decide: return !Chosen(s.choice).empty();
	case Goal::Befriend: return d.mount >= 0 && prog->Has(static_cast<Mount>(d.mount));
	case Goal::Read: return All(prog->notes);
	case Goal::Trail: return !s.hunted.empty() && prog->hunted.count(s.hunted) > 0;
	case Goal::Trial: return All(prog->trials);
	case Goal::Parts: return !s.targets.empty() && std::all_of(s.targets.begin(), s.targets.end(), [this](const std::string& id) { return Done(id); });
	default: return false;
	}
}
/** Steps that describe a state of the world finish at once when it is already true. */
void QuestLog::Settle()
{
	for (const QuestDef& d : defs)
	{
		if (!d.begins.empty() && !State(d.id) && Holds(d.begins)) { Start(d.id); }
		for (size_t guard = 0; guard <= d.steps.size(); ++guard)
		{
			const QuestStep* s = Now(d);
			if (!s) { break; }
			if (s->goal == Goal::Parts) { for (const std::string& part : s->targets) { if (!State(part)) { Start(part); } } s = Now(d); if (!s) { break; } }
			if (!Met(d, *s)) { break; }
			Advance(d);
		}
	}
}

const QuestDef* QuestLog::Papers(const Thing& t) const
{
	if (t.kind != ThingKind::Relic) { return nullptr; }
	for (const QuestDef& d : defs) { if (d.giver == t.id && !State(d.id) && Holds(d.when)) { return &d; } }
	return nullptr;
}
bool QuestLog::Wants(const Thing& t) const
{
	if (Papers(t)) { return true; }
	for (const QuestDef& d : defs)
	{
		const QuestStep* s = Now(d);
		if (t.kind == ThingKind::Relic && ((s && s->goal == Goal::Trail) || (!s && Loose(d))))
		{
			const QuestStep& trail = d.steps[static_cast<size_t>(s ? State(d.id)->step : 0)];
			if (trail.to == t.id || (std::find(trail.targets.begin(), trail.targets.end(), t.id) != trail.targets.end() && !(s && State(d.id)->got.count(t.id)))) { return true; }
			continue;
		}
		if (!s || (s->goal != Goal::Use && s->goal != Goal::Talk && s->goal != Goal::Deliver && s->goal != Goal::Order && s->goal != Goal::Hunt)) { continue; }
		if (s->goal == Goal::Deliver && timed != d.id) { if (!s->who.empty() && s->who == t.id) { return true; } continue; }
		// Signs show one after the other: nobody sees the third before the second has told him where to look.
		if (s->goal == Goal::Hunt) { const size_t next = State(d.id)->got.size(); if (next < s->targets.size() && s->targets[next] == t.id) { return true; } continue; }
		for (const std::string& id : s->targets) { if (id == t.id && State(d.id)->got.count(id) == 0) { return true; } }
	}
	return Lifts(t.id);
}
bool QuestLog::Lifts(const std::string& thing) const
{
	for (const QuestDef& d : defs)
	{
		const QuestStep* s = Now(d);
		if (s && (s->goal == Goal::Carry || s->goal == Goal::Decide) && !State(d.id)->got.count(thing) && std::find(s->targets.begin(), s->targets.end(), thing) != s->targets.end()) { return true; }
	}
	return false;
}

std::string QuestLog::Talk(const Thing& t)
{
	// What is said one single time comes before any errand, unless he is in the middle of one of their answers.
	if (exchange != t.id) { for (const FolkRule& r : folk.rules) { if (r.who == t.id && !r.once.empty() && Holds(r.when)) { prog->facts.insert(r.once); return r.lines[0]; } } }
	for (const QuestDef& d : defs)
	{
		const QuestStep* s = Now(d);
		if (!s || (s->goal != Goal::Talk && s->goal != Goal::Deliver)) { continue; }
		// The clock of a delivery can be in other hands than the giver's: whoever it is says go, as often as it takes.
		if (s->goal == Goal::Deliver && !s->who.empty() && s->who == t.id) { if (timed != d.id) { timed = d.id; clock = 0.f; limit = s->seconds; mark = 0; course.clear(); notes.push_back({NoteKind::Hint, "Go!", s->text}); } return Aside(t, d.id, t.text); }
		if (s->targets[0] == t.id && (s->goal != Goal::Deliver || timed == d.id)) { const std::string say = Aside(t, d.id, t.text); Advance(d); Settle(); return say; }
	}
	const QuestDef* d = ByGiver(t.id);
	if (!d) { return t.id == "path-keeper" && !Done("warm-bread") ? "Nothing comes up the pass any more. Not even bread." : t.text; }
	if (Done(d->id)) { const FolkRule* own = Rule(t); return own && own->who == t.id ? Speech(t) : d->thanks; }
	const bool fresh = !State(d->id);
	if (const FolkTalk* say = fresh ? TalkOf(d->id) : nullptr)
	{
		bool last = false;
		const std::string now = Turn(t.id, *say, last);
		if (last) { Start(d->id); }
		return now;
	}
	if (fresh) { Start(d->id); }
	const QuestStep* s = Current(d->id);
	if (s && (s->goal == Goal::Race || s->goal == Goal::Deliver) && timed != d->id)
	{
		timed = d->id; clock = 0.f; limit = s->seconds; mark = 0; course.clear();
		if (s->goal == Goal::Race) { course = {OnLand(0.f, -84.f), OnLand(0.f, -40.f), OnLand(0.f, 4.f), OnLand(0.f, 48.f), OnLand(0.f, 92.f), OnLand(0.f, 134.f)}; }
		notes.push_back({NoteKind::Hint, s->goal == Goal::Race ? "Go!" : "The bread is warm", s->text});
	}
	if (s && s->goal == Goal::Guide && !spiritOut) { spirit = At("blind-spirit"); spiritOut = true; notes.push_back({NoteKind::Hint, "Whistle", "Press interact away from people to whistle. The spirit walks toward what it hears within 25 m."}); }
	if (fresh || !s) { return t.text; }
	std::string task = s->text;
	if (task.empty() || task.back() != '.') { task += "."; }
	return Aside(t, d->id, task);
}

bool QuestLog::Use(const Thing& t, bool tideHigh)
{
	if (const QuestDef* d = Papers(t)) { Start(d->id); return true; }
	for (const QuestDef& d : defs)
	{
		const bool loose = Loose(d);
		const QuestStep* s = loose ? &d.steps[0] : Now(d);
		if (!s || s->goal != Goal::Trail) { continue; }
		const bool sign = std::find(s->targets.begin(), s->targets.end(), t.id) != s->targets.end();
		if (!sign && s->to != t.id) { continue; }
		if (loose) { Start(d.id); }
		if (!sign) { Advance(d); Settle(); return true; }
		if (!State(d.id)->got.insert(t.id).second) { continue; }
		changed = true;
		char say[48];
		std::snprintf(say, sizeof(say), "Sign %d of %d", static_cast<int>(State(d.id)->got.size()), static_cast<int>(s->targets.size()));
		notes.push_back({NoteKind::Toast, d.name, say});
		return true;
	}
	for (const QuestDef& d : defs)
	{
		const QuestStep* s = Now(d);
		if (!s || (s->goal != Goal::Use && s->goal != Goal::Order && s->goal != Goal::Hunt)) { continue; }
		for (const std::string& id : s->targets)
		{
			if (id != t.id || State(d.id)->got.count(id)) { continue; }
			// In the right order, or from the beginning. Whoever has not done anything yet has nothing to lose.
			if (s->goal == Goal::Order && s->targets[State(d.id)->got.size()] != id)
			{
				const bool some = !State(d.id)->got.empty();
				State(d.id)->got.clear();
				notes.push_back({NoteKind::Denied, d.name, !s->trouble.empty() ? s->trouble : some ? "That was not the next one. It all has to be done again." : "That is not the first one."});
				return true;
			}
			if (s->goal == Goal::Hunt) { State(d.id)->got.insert(id); changed = true; char say[48]; std::snprintf(say, sizeof(say), "Sign %d of %d", static_cast<int>(State(d.id)->got.size()), static_cast<int>(s->targets.size())); notes.push_back({NoteKind::Toast, d.name, State(d.id)->got.size() < s->targets.size() ? say : "It is close."}); return true; }
			if (t.kind == ThingKind::Lamp && tideHigh) { notes.push_back({NoteKind::Denied, "The sea is over the wick", "Wait for low tide."}); return true; }
			Collect(d, id);
			return true;
		}
	}
	return false;
}

void QuestLog::TideRose()
{
	QuestSave* s = State("tide-lamps");
	if (s && !s->done && !s->got.empty()) { s->got.clear(); notes.push_back({NoteKind::Toast, "Five Lamps at Low Tide", "The sea has taken the flames. Start again at low tide."}); }
}

void QuestLog::Cleared(const std::string& encounter)
{
	for (const QuestDef& d : defs)
	{
		const QuestStep* s = Now(d);
		if (s && s->goal == Goal::Hunt && !s->foes.empty() && s->foes[0] == encounter && State(d.id)->got.size() >= s->targets.size()) { Advance(d); continue; }
		if (s && s->goal == Goal::Trail && !s->foes.empty() && s->foes[0] == encounter) { Advance(d); continue; }
		if (!s || s->goal != Goal::Clear) { continue; }
		for (const std::string& id : s->targets) { if (id == encounter) { Collect(d, id); break; } }
	}
}
void QuestLog::Befriended(const std::string& mount)
{
	for (const QuestDef& d : defs)
	{
		const QuestStep* s = Now(d);
		if (s && s->goal == Goal::Befriend && !s->targets.empty() && s->targets[0] == mount) { Advance(d); }
	}
}
void QuestLog::Beaten(Boss) { Settle(); }
void QuestLog::BellRung()
{
	if (Active("last-ferry") && prog->OuterBells() == 5) { notes.push_back({NoteKind::Title, "Five bells answer", "The seal on the Hanging Court has broken."}); }
	if (prog->FarBells() == 5 && prog->facts.insert("far-gates").second) { notes.push_back({NoteKind::Title, "Five bells answer", "The gates to the lake are opening, in the Basalt March and on the Mirror Coast."}); }
	changed = true;
	Settle();
}
void QuestLog::Choose(Ending e)
{
	if (prog->ending != Ending::None || e == Ending::None || !prog->Has(Boss::LastFerryman)) { return; }
	prog->ending = e;
	changed = true;
	if (e == Ending::TakeSister) { notes.push_back({NoteKind::Ending, "She steps off the ferry", "Behind you the lamps go out one by one. Everyone in Crownreach wakes in a house they do not know."}); }
	else { notes.push_back({NoteKind::Ending, "The ferry leaves without you", "She waves until the fog takes her. In Crownreach they are still singing, and they know every word."}); }
	Settle();
}

void QuestLog::Whistle(const Vec3& at) { if (Active("blind-spirit") && spiritOut) { call = at; calling = 7.f; } }

void QuestLog::Tick(float dt, const Vec3& hero, bool fighting, bool tideHigh)
{
	(void)tideHigh;
	for (const QuestDef& d : defs)
	{
		const QuestStep* s = Now(d);
		if (s && s->goal == Goal::Reach && ((s->enter != Region::Count && World::RegionAt(hero) == s->enter) || (Dist2D(hero, s->at) < s->reach && std::fabs(hero.z - s->at.z) < 1800.f))) { Advance(d); Settle(); }
	}
	// Whoever walks off in the middle of a sentence hears it again from the start.
	if (!exchange.empty()) { const Thing* t = world->FindThing(exchange); if (!t || Dist2D(hero, t->pos) > 900.f + (t->path.size() > 1 ? Dist2D(t->path[0], t->path[1]) : 0.f)) { exchange.clear(); sentence = 0; } }
	if (!timed.empty())
	{
		const QuestDef* d = Def(timed);
		clock += dt;
		while (mark < course.size() && Dist2D(hero, course[mark]) < 700.f) { ++mark; }
		if (!course.empty() && mark >= course.size()) { Advance(*d); }
		else if (clock > limit)
		{
			const QuestStep* late = Current(timed);
			if (late && !late->trouble.empty()) { notes.push_back({NoteKind::Denied, d->name, late->trouble}); } else { notes.push_back({NoteKind::Denied, course.empty() ? "The bread has gone cold" : "Pell got there first", "Talk again to try once more."}); }
			timed.clear(); course.clear();
		}
	}
	if (Active("blind-spirit"))
	{
		const Vec3 home = At("shrine-cedar");
		if (!spiritOut) { spirit = At("blind-spirit"); spiritOut = true; }
		calling -= dt;
		const Vec3 to = Flat(call - spirit);
		if (calling > 0.f && !fighting && Len(to) < 2500.f && Len(to) > 160.f)
		{
			for (const float turn : {0.f, 35.f, -35.f, 75.f, -75.f, 110.f, -110.f})
			{
				const Vec3 q = spirit + YawDir(DirYaw(to) + turn) * (320.f * guide * dt), ahead = spirit + YawDir(DirYaw(to) + turn) * 45.f;
				const float z = probe->Ground(ahead + Vec3(0.f, 0.f, 80.f), 320.f);
				if (z < -1e8f || !probe->Free({ahead.x, ahead.y, z + 30.f}, 26.f, 130.f)) { continue; }
				const float here = probe->Ground(q + Vec3(0.f, 0.f, 80.f), 320.f);
				spirit = {q.x, q.y, here > -1e8f ? here : spirit.z};
				break;
			}
		}
		if (Dist2D(spirit, home) < 1300.f) { Advance(*Def("blind-spirit")); spiritOut = false; }
	}
}

void QuestLog::Apply(World& w) const
{
	const auto Both = [&w](Layer on, Layer off, bool v) { w.SetLayer(on, v); w.SetLayer(off, !v); };
	for (int r = 0; r < kRegions; ++r) { for (int k = 0; k < kOwn; ++k) { w.SetLayer(LayerOf(static_cast<Region>(r), k), k < kOwn / 2); } }
	// What a choice brings is not there until it is made. A quest may have a say in the same layer, and that comes after this, and the choice itself last of all.
	for (const ChoiceDef& c : choices) { for (const ChoiceSide& side : c.side) { for (const Layer l : side.on) { w.SetLayer(l, false); } for (const Layer l : side.off) { w.SetLayer(l, true); } } }
	for (const QuestDef& d : defs)
	{
		if (d.kind == QuestKind::Main) { continue; }
		const bool v = Done(d.id);
		for (const Layer l : d.on) { w.SetLayer(l, v); }
		for (const Layer l : d.off) { w.SetLayer(l, !v); }
	}
	// Ropes that are cut stay cut, and a fire that is lit burns, while the animal still makes up its mind.
	for (const char* id : {"snare", "beacon"})
	{
		const QuestDef* d = Def(id);
		const QuestSave* s = State(id);
		if (d && s && !s->done && s->step >= 2) { Both(d->on[0], d->off[0], true); }
	}
	// Pell's key opens the hall as soon as the race is won, so the roof itself can be reached for the second step.
	const QuestSave* key = State("roof-key");
	Both(Layer::RoofOpen, Layer::RoofShut, key && (key->done || key->step > 0));
	Both(Layer::CourtOpen, Layer::CourtSealed, prog->OuterBells() >= 5);
	Both(Layer::BrazierLit, Layer::BrazierCold, prog->Has(Element::Fire));
	Both(Layer::CrossingOpen, Layer::CrossingShut, prog->Has(kCrossingOpens));
	Both(Layer::StillwaterOpen, Layer::StillwaterShut, prog->FarBells() >= 5);
	Both(Layer::CityForgets, Layer::CityBefore, prog->ending == Ending::TakeSister);
	w.SetLayer(Layer::CityRemembers, prog->ending == Ending::KeepMemories);
	for (const ChoiceDef& c : choices) { if (const ChoiceSide* side = c.Side(Chosen(c.id))) { for (const Layer l : side->on) { w.SetLayer(l, true); } for (const Layer l : side->off) { w.SetLayer(l, false); } } }
	w.SetLayer(Layer::FerryGone, prog->ending != Ending::None);
	for (const FolkSight& l : folk.sights) { w.SetLayer(l.layer, false); }
	for (const FolkSight& l : folk.sights) { if (Holds(l.when)) { w.SetLayer(l.layer, true); } }
}

bool QuestLog::Quiet(const std::string& e) const
{
	for (const QuestDef& d : defs) { if (Done(d.id)) { for (const std::string& q : d.quiet) { if (q == e) { return true; } } } }
	for (const ChoiceDef& c : choices) { if (const ChoiceSide* side = c.Side(Chosen(c.id))) { for (const std::string& q : side->quiet) { if (q == e) { return true; } } } }
	return false;
}
int QuestLog::ExtraHeals() const { int n = 0; for (const QuestDef& d : defs) { if (Done(d.id)) { n += d.heals; } } return n; }

std::vector<Vec3> QuestLog::Markers(const std::string& id) const
{
	std::vector<Vec3> out;
	const QuestDef* d = Def(id);
	const QuestStep* s = Current(id);
	if (!d || !s) { return out; }
	const QuestSave& st = *State(id);
	const auto live = runs.find(id);
	const QuestRun* run = live == runs.end() ? nullptr : &live->second;
	switch (s->goal)
	{
	case Goal::Reach: out.push_back(s->at); if (Len2D(s->at) < 1.f) { out.clear(); } for (const std::string& t : s->targets) { out.push_back(At(t)); } break;
	case Goal::Race: out.push_back(timed == id && mark < course.size() ? course[mark] : At(d->giver)); break;
	case Goal::Deliver: out.push_back(timed == id ? At(s->targets[0]) : At(s->who.empty() ? d->giver : s->who)); break;
	case Goal::Guide: out.push_back(spirit); out.push_back(At("shrine-cedar")); break;
	case Goal::Slay: for (const Boss b : {s->boss, s->also}) { if (b != Boss::Count && !prog->Has(b)) { out.push_back(world->arenas[static_cast<int>(b)].pos); } } break;
	case Goal::SlayAny: out.push_back(world->arenas[0].pos); break;
	case Goal::Bells:
		for (const std::string& bell : s->targets)
		{
			const Thing* t = world->FindThing(bell);
			if (!t || prog->Rung(t->region)) { continue; }
			if (prog->RegionBeaten(t->region)) { out.push_back(t->pos); continue; }
			for (const Boss b : GetRegion(t->region).bosses) { out.push_back(world->arenas[static_cast<int>(b)].pos); }
		}
		break;
	case Goal::Choose: out.push_back(world->arenas[static_cast<int>(Boss::LastFerryman)].pos); break;
	case Goal::Decide:
		if (!s->targets.empty() && hands != s->targets[0]) { const auto lies = run ? run->lies.find(s->targets[0]) : std::map<std::string, Vec3>::const_iterator(); out.push_back(run && lies != run->lies.end() ? lies->second : At(s->targets[0])); break; }
		if (const ChoiceDef* c = Choice(s->choice)) { for (const ChoiceSide& side : c->side) { out.push_back(At(side.target)); } }
		break;
	case Goal::Parts: for (const std::string& part : s->targets) { for (const Vec3& p : Markers(part)) { out.push_back(p); } } break;
	case Goal::Carry:
		if (handsFor == id) { out.push_back(At(s->to)); break; }
		for (const std::string& t : s->targets) { if (st.got.count(t)) { continue; } const auto lies = run ? run->lies.find(t) : std::map<std::string, Vec3>::const_iterator(); out.push_back(run && lies != run->lies.end() ? lies->second : At(t)); }
		break;
	case Goal::Escort: out.push_back(run && !run->pos.empty() ? run->pos[0] : s->way[static_cast<size_t>(std::clamp(st.along, 0, static_cast<int>(s->way.size()) - 1))]); out.push_back(s->way.back()); break;
	case Goal::Herd:
	{
		Vec3 mid; int n = 0;
		if (run) { for (const Vec3& p : run->pos) { mid += p; ++n; } }
		out.push_back(n ? mid * (1.f / static_cast<float>(n)) : Len2D(st.spot) > 0.f ? st.spot : s->way.front()); out.push_back(s->way.back());
		break;
	}
	// The compass goes as far as the last sign. The tracks go on from there.
	case Goal::Hunt: out.push_back(st.got.empty() ? At(s->targets[0]) : st.got.size() >= s->targets.size() ? At(s->foes.empty() ? s->targets.back() : s->foes[0]) : At(s->targets[st.got.size() - 1])); break;
	case Goal::Defend: case Goal::Wait: out.push_back(s->at); break;
	// No arrow from one sign to the next. The marker stays where the trail was last seen, and once he has read all of it he knows the place.
	case Goal::Trail:
	{
		if (!s->targets.empty() && st.got.size() >= s->targets.size() && (!s->foes.empty() || !s->to.empty())) { out.push_back(At(s->foes.empty() ? s->to : s->foes[0])); break; }
		std::string seen = d->giver;
		for (const std::string& t : s->targets) { if (st.got.count(t)) { seen = t; } }
		if (!seen.empty()) { out.push_back(At(seen)); }
		break;
	}
	case Goal::Befriend: out.push_back(d->stands); break;
	default: for (const std::string& t : s->targets) { if (!st.got.count(t) && !(s->goal == Goal::Read && prog->notes.count(t))) { out.push_back(At(t)); } } break;
	}
	return out;
}

std::string QuestLog::Line(const std::string& id) const
{
	const QuestDef* d = Def(id);
	const QuestStep* s = Current(id);
	if (!d) { return {}; }
	if (!s) { return Done(id) ? d->change : std::string(); }
	std::string out = s->text;
	// The last sign he has read is what he has to go by.
	if (s->goal == Goal::Trail) { for (const std::string& sign : s->targets) { if (State(id)->got.count(sign)) { for (const FolkRule& r : folk.rules) { if (r.who == sign && !r.lines.empty()) { out = r.lines[0]; break; } } } } }
	const bool counts = s->goal == Goal::Bells || s->goal == Goal::Use || s->goal == Goal::Order || s->goal == Goal::Hunt || s->goal == Goal::Trail || s->goal == Goal::Carry || s->goal == Goal::Read || s->goal == Goal::Parts || s->goal == Goal::Herd;
	const int need = s->goal == Goal::Slay && s->also != Boss::Count ? 2 : s->goal == Goal::Defend ? static_cast<int>(s->waves.size()) : counts ? (s->need ? s->need : static_cast<int>(s->targets.size())) : 0;
	int have = s->goal == Goal::Bells ? Rang(*s) : static_cast<int>(State(id)->got.size());
	if (s->goal == Goal::Slay && need > 0) { have = (prog->Has(s->boss) ? 1 : 0) + (prog->Has(s->also) ? 1 : 0); }
	if (s->goal == Goal::Read) { have = 0; for (const std::string& t : s->targets) { have += prog->notes.count(t) ? 1 : 0; } }
	if (s->goal == Goal::Parts) { have = 0; for (const std::string& t : s->targets) { have += Done(t) ? 1 : 0; } }
	char tail[48];
	if (need > 1) { std::snprintf(tail, sizeof(tail), " (%d/%d)", have, need); out += tail; }
	if (timed == id) { std::snprintf(tail, sizeof(tail), "  %.0f s", static_cast<double>(std::max(0.f, limit - clock))); out += tail; }
	return out;
}
} // namespace ab
