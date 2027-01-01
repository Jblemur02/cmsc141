#include "ab/Quests.h"

// What is true, what people make of it, and the decisions that they remember.
namespace ab
{
const char* RegionWord(Region r)
{
	static const char* words[kRegions] = {"crownreach", "cedar", "harbor", "ash", "white", "court", "delta", "ochre", "basalt", "orchard", "mirror", "stillwater"};
	return r < Region::Count ? words[static_cast<int>(r)] : "";
}

bool QuestLog::Holds(const std::string& when) const
{
	for (size_t i = 0; i < when.size();)
	{
		size_t end = when.find(' ', i);
		if (end == std::string::npos) { end = when.size(); }
		std::string word = when.substr(i, end - i);
		i = end + 1;
		if (word.empty()) { continue; }
		const bool turned = word[0] == '!';
		if (turned) { word.erase(0, 1); }
		const size_t colon = word.find(':'), equals = word.find('=');
		const std::string kind = word.substr(0, colon), of = colon == std::string::npos ? std::string() : word.substr(colon + 1, equals == std::string::npos ? std::string::npos : equals - colon - 1), is = equals == std::string::npos ? std::string() : word.substr(equals + 1);
		bool so = false;
		if (kind == "done") { so = Done(of); }
		else if (kind == "active") { so = Active(of); }
		else if (kind == "past") { so = Past(of, is); }
		else if (kind == "at") { const QuestStep* s = Current(of); so = s && s->id == is; }
		else if (kind == "chose") { so = Chosen(of) == is && !is.empty(); }
		else if (kind == "open") { so = Chosen(of).empty(); }
		else if (kind == "freed") { so = prog->freed.count(of) > 0; }
		else if (kind == "beaten") { for (int b = 0; b < kBosses; ++b) { so = so || (of == GetBoss(static_cast<Boss>(b)).id && prog->Has(static_cast<Boss>(b))); } }
		else if (kind == "rung") { for (int r = 0; r < kRegions; ++r) { so = so || (of == RegionWord(static_cast<Region>(r)) && prog->Rung(static_cast<Region>(r))); } }
		else if (kind == "note") { so = prog->notes.count(of) > 0; }
		else if (kind == "fact") { so = Fact(of); }
		else if (kind == "ending") { so = of == "none" ? prog->ending == Ending::None : of == "any" ? prog->ending != Ending::None : of == "take" ? prog->ending == Ending::TakeSister : of == "keep" && prog->ending == Ending::KeepMemories; }
		else { so = Until(word); }
		if (so == turned) { return false; }
	}
	return true;
}
bool QuestLog::Until(const std::string& what) const
{
	if (what == "low-tide") { return !tide; }
	if (what == "high-tide" || what == "tide") { return tide; }
	if (what == "night") { return hour >= 20.f || hour < 5.f; }
	if (what == "dusk") { return hour >= 18.f && hour < 21.f; }
	if (what == "dawn") { return hour >= 5.f && hour < 8.f; }
	if (what == "rain") { return rain > 0.45f; }
	if (what == "calm") { return gust < 0.05f; }
	if (what == "wind") { return gust > 0.4f; }
	return false;
}

const FolkRule* QuestLog::Rule(const Thing& t) const
{
	const std::string all = std::string("@") + RegionWord(t.region);
	for (const FolkRule& r : folk.rules) { if (r.who == t.id && Holds(r.when)) { return &r; } }
	if (t.kind != ThingKind::Resident || t.look >= 20) { return nullptr; }
	for (const FolkRule& r : folk.rules) { if (r.who == all && Holds(r.when)) { return &r; } }
	return nullptr;
}
std::string QuestLog::Speech(const Thing& t)
{
	const FolkRule* first = Rule(t);
	if (!first) { return {}; }
	// The hour and the weather are only half of what there is to say.
	// After the ferry the same goes for what he decided before it: people talk about that, and about the other thing as well.
	// A whole town never has one sentence only: "rain !done:two-crews" passes there just as "rain" does.
	const bool town = first->who[0] == '@';
	const auto Passing = [town](const std::string& when)
	{
		if (town) { for (const char* word : {"night", "dusk", "rain"}) { if ((" " + when + " ").find(std::string(" ") + word + " ") != std::string::npos) { return true; } } }
		return when == "night" || when == "dusk" || when == "rain" || when == "tide" || when == "!tide" ||
			(when.find("chose:") != std::string::npos && (when.find("ending:keep") != std::string::npos || when.find("ending:take") != std::string::npos));
	};
	std::vector<const std::string*> lines;
	std::string key = t.id;
	for (const FolkRule* r = first; r != folk.rules.data() + folk.rules.size(); ++r)
	{
		if (r->who != first->who || !Holds(r->when)) { continue; }
		for (const std::string& l : r->lines) { lines.push_back(&l); }
		key += r->when;
		if (!Passing(r->when)) { break; }
	}
	if (lines.empty()) { return {}; }
	// Neighbors begin at different lines, and each goes on from there, so nothing is heard twice in a row.
	size_t from = 0;
	if (first->who != t.id) { for (const char c : t.id) { from = from * 31 + static_cast<unsigned char>(c); } }
	if (!first->once.empty()) { prog->facts.insert(first->once); return first->lines[0]; }
	return *lines[(from + turns[key]++) % lines.size()];
}
std::string QuestLog::Aside(const Thing& t, const std::string& quest, const std::string& text)
{
	const FolkRule* own = Rule(t);
	if (!own || own->who != t.id) { return text; }
	const size_t at = own->when.find(":" + quest), end = at == std::string::npos ? at : at + 1 + quest.size();
	return at != std::string::npos && (end == own->when.size() || own->when[end] == '=' || own->when[end] == ' ') ? Speech(t) : text;
}
const FolkTalk* QuestLog::TalkOf(const std::string& about) const { for (const FolkTalk& t : folk.talks) { if (t.about == about && !t.lines.empty() && Holds(t.when)) { return &t; } } return nullptr; }
/** The next line of an exchange. Whoever walks away begins again. */
std::string QuestLog::Turn(const std::string& who, const FolkTalk& say, bool& last)
{
	if (exchange != who) { exchange = who; sentence = 0; }
	const std::string now = say.lines[std::min(sentence, say.lines.size() - 1)];
	last = ++sentence >= say.lines.size();
	if (last) { exchange.clear(); sentence = 0; }
	return now;
}
std::string QuestLog::Page(const Thing& t, bool& last)
{
	last = true;
	if (const FolkTalk* say = TalkOf(t.id)) { return Turn(t.id, *say, last); }
	const std::string now = Speech(t);
	return now.empty() ? t.text : now;
}
/** Which wording of a note there is to read now. The fact by this name is known once it has been read. */
std::string QuestLog::Edition(const Thing& t) const
{
	int n = 0;
	for (const FolkTalk& k : folk.talks) { if (k.about != t.id) { continue; } ++n; if (Holds(k.when)) { return "read-" + t.id + "-" + std::to_string(n); } }
	for (const FolkRule& r : folk.rules) { if (r.who != t.id) { continue; } ++n; if (Holds(r.when)) { return "read-" + t.id + "-" + std::to_string(n); } }
	return {};
}
bool QuestLog::Rewritten(const Thing& t) const { const std::string now = Edition(t); return !now.empty() && !Fact(now); }
bool QuestLog::Noted(const Thing& t)
{
	const std::string now = Edition(t);
	if (!now.empty()) { prog->facts.insert(now); }
	const bool first = prog->notes.insert(t.id).second;
	Settle();
	return first;
}
bool QuestLog::Lies(const std::string& thing, Vec3& at) const { for (const auto& r : runs) { const auto it = r.second.lies.find(thing); if (it != r.second.lies.end()) { at = it->second; return true; } } return false; }
std::string QuestLog::Name(const Thing& t) const { for (const FolkName& n : folk.names) { if (n.who == t.id && Holds(n.when)) { return n.name; } } return t.name; }
bool QuestLog::Present(const Thing& t) const
{
	bool any = false;
	for (const FolkGuest& g : folk.guests) { if (g.who != t.id) { continue; } if (Holds(g.when)) { return true; } any = true; }
	return !any;
}
/** A gust is over in a moment. What it has opened stays open long enough to walk up to it. */
const FolkLock* QuestLog::Asleep(const Thing& t) const { for (const FolkLock& l : folk.locks) { if (l.who == t.id && !Holds(l.when) && !(blown > 0.f && l.when == "wind")) { return &l; } } return nullptr; }
const FolkPlace* QuestLog::PlaceOf(const Thing& t) const { for (const FolkPlace& p : folk.places) { if (p.who == t.id && Holds(p.when)) { return &p; } } return nullptr; }

// --- Decisions ------------------------------------------------------------------------------------------------------

const ChoiceDef* QuestLog::Choice(const std::string& id) const { for (const ChoiceDef& c : choices) { if (c.id == id) { return &c; } } return nullptr; }
const ChoiceDef* QuestLog::Offers(const std::string& thing, int* side) const
{
	for (const QuestDef& d : defs)
	{
		const QuestStep* s = Now(d);
		if (!s || s->goal != Goal::Decide || !Chosen(s->choice).empty() || (!s->targets.empty() && hands != s->targets[0])) { continue; }
		const ChoiceDef* c = Choice(s->choice);
		for (int i = 0; c && i < 2; ++i) { if (c->side[i].target == thing) { if (side) { *side = i; } return c; } }
	}
	return nullptr;
}
void QuestLog::Decide(const std::string& choice, int side)
{
	const ChoiceDef* c = Choice(choice);
	if (!c || side < 0 || side > 1 || !Chosen(choice).empty()) { return; }
	const ChoiceSide& s = c->side[side];
	prog->chosen[choice] = s.id;
	changed = true;
	if (!s.stop.empty()) { prog->stops.insert(s.stop); }
	const Thing* t = world->FindThing(s.target);
	if (!s.said.empty()) { notes.push_back({NoteKind::Talk, t && t->kind == ThingKind::Resident ? Name(*t) : std::string(), s.said}); }
	const QuestStep* now = Current(c->quest);
	if (now && now->goal == Goal::Decide && now->choice == choice) { Advance(*Def(c->quest)); }
	Settle();
}
bool QuestLog::Held(const std::string& encounter) const
{
	bool named = false;
	for (const QuestDef& d : defs)
	{
		for (const QuestStep& s : d.steps)
		{
			if (std::find(s.foes.begin(), s.foes.end(), encounter) == s.foes.end()) { continue; }
			// Several steps may name the same ones, and any of them brings them out. A quarry is somewhere else until its last sign is read.
			if (Now(d) == &s && !(s.goal == Goal::Hunt && State(d.id)->got.size() < s.targets.size())) { return false; }
			named = true;
		}
	}
	if (named) { return true; }
	for (const SourceDef& s : sources) { if (s.kind == Found::Trial && s.encounter == encounter) { return true; } }
	for (const ChoiceDef& c : choices) { for (const ChoiceSide& s : c.side) { if (std::find(s.wake.begin(), s.wake.end(), encounter) != s.wake.end()) { return Chosen(c.id) != s.id; } } }
	return false;
}

// --- Stalls ---------------------------------------------------------------------------------------------------------

std::vector<StallGood> QuestLog::Stock(const std::string& stall) const
{
	std::vector<StallGood> out;
	std::set<std::string> seen;
	for (const StallGood& g : goods) { if (g.stall == stall && !seen.count(g.ware) && Holds(g.when)) { seen.insert(g.ware); if (g.price > 0) { out.push_back(g); } } }
	return out;
}
int QuestLog::Stocks(const std::string& stall, const std::string& ware) const
{
	for (const StallGood& g : goods) { if (g.stall == stall && g.ware == ware && Holds(g.when)) { return g.price > 0 ? 1 : -1; } }
	return 0;
}

// --- The longer steps -----------------------------------------------------------------------------------------------

QuestRun& QuestLog::Run(const QuestDef& d)
{
	QuestRun& r = runs[d.id];
	const int step = prog->quests[d.id].step;
	if (r.step != step) { r = QuestRun(); r.step = step; }
	return r;
}
void QuestLog::Fail(const QuestDef& d, const std::string& why)
{
	const QuestStep* s = Now(d);
	notes.push_back({NoteKind::Denied, d.name, s && !s->trouble.empty() ? s->trouble : why});
	if (handsFor == d.id) { hands.clear(); handsFor.clear(); }
	runs.erase(d.id);
}
void QuestLog::Drop()
{
	notes.clear(); timed.clear(); course.clear(); spiritOut = false;
	runs.clear(); hands.clear(); handsFor.clear(); exchange.clear(); sentence = 0; turns.clear();
}
const char* QuestLog::Chapter(const std::string& id, int& now, int& of) const
{
	const QuestDef* d = Def(id);
	const QuestSave* s = State(id);
	const char* name = nullptr;
	now = of = 0;
	if (!d || !s) { return nullptr; }
	for (size_t i = 0; i < d->steps.size(); ++i) { if (*d->steps[i].chapter) { ++of; if (s->done || static_cast<int>(i) <= s->step) { ++now; name = d->steps[i].chapter; } } }
	return name;
}
} // namespace ab
