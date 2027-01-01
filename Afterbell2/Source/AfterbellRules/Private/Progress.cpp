#include "ab/Progress.h"
#include <cstdio>
#include <cstdlib>

namespace ab
{
int Progress::AddXp(int amount)
{
	int gained = 0;
	xp += std::max(0, amount);
	while (level < kMaxLevel && xp >= CostOf(level)) { xp -= CostOf(level); ++level; ++gained; }
	if (level >= kMaxLevel) { xp = 0; }
	return gained;
}

bool Progress::AwardBoss(Boss b)
{
	if (b == Boss::Count || Has(b)) { return false; }
	bosses |= 1u << static_cast<int>(b);
	if (IsRanged(TrophyOf(b)) && ranged == Weapon::Count) { ranged = TrophyOf(b); }
	else if (slots[1] == Weapon::Count) { slots[1] = TrophyOf(b); }
	return true;
}

bool Progress::Grant(Weapon w)
{
	if (w == Weapon::Count || w == Weapon::Refrain || IsTrophy(w) || Owns(w)) { return false; }
	arms.set(static_cast<size_t>(w));
	if (IsRanged(w) && ranged == Weapon::Count) { ranged = w; }
	return true;
}

bool Progress::Equip(int slot, Weapon w)
{
	if (slot < 0 || slot > 2 || !Owns(w) || !FitsSlot(slot, w)) { return false; }
	const Weapon was = Slot(slot);
	for (int s = 0; s < 3; ++s) { if (s != slot && Slot(s) == w) { Slot(s) = was != Weapon::Count && FitsSlot(s, was) ? was : Weapon::Count; } }
	Slot(slot) = w;
	if (slots[0] == Weapon::Count) { std::swap(slots[0], slots[1]); }
	if (slots[0] == Weapon::Count) { slots[0] = Weapon::Refrain; }
	return true;
}

namespace
{
Json Names(const std::set<std::string>& s) { Json a = Json::Array(); for (const std::string& v : s) { a.Push(v); } return a; }
Json Point(const Vec3& v) { Json a = Json::Array(); a.Push(v.x).Push(v.y).Push(v.z); return a; }
/** Only short plain ids are accepted, so an imported file cannot smuggle anything odd into the game. */
bool Plain(const std::string& s)
{
	bool ok = !s.empty() && s.size() <= 48;
	for (const char c : s) { ok = ok && ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_'); }
	return ok;
}
void ReadNames(const Json& a, std::set<std::string>& out)
{
	for (const Json& v : a.Items()) { if (out.size() < 512 && Plain(v.S())) { out.insert(v.S()); } }
}
/** A place in a save. The second shore reaches 6144 m east, so the limit is well beyond that. */
Vec3 ReadPoint(const Json& a)
{
	if (a.Items().size() != 3) { return {}; }
	const auto f = [&a](size_t i) { const float v = a.Items()[i].F(); return v > -8e5f && v < 8e5f ? v : 0.f; };
	return {f(0), f(1), f(2)};
}
Json TraitsOut(const Traits& t)
{
	Json o = Json::Object(), perks = Json::Array();
	for (const PerkKind k : t.perk) { if (k != PerkKind::None) { perks.Push(GetPerk(k).id); } }
	o.Set("rarity", GetRarity(t.rarity).id).Set("perks", perks);
	if (t.deed > 0) { o.Set("deed", static_cast<int>(t.deed)); }
	return o;
}
/** Anything unknown is left out here and made good by Wardrobe::Settle. */
Traits TraitsIn(const Json& o)
{
	Traits t;
	if (!o.IsObject()) { return t; }
	for (int r = 0; r < kRarities; ++r) { if (o["rarity"].S() == GetRarity(static_cast<Rarity>(r)).id) { t.rarity = static_cast<Rarity>(r); } }
	const std::vector<Json>& p = o["perks"].Items();
	for (size_t i = 0; i < 3 && i < p.size(); ++i) { for (int k = 1; k < kPerks; ++k) { if (p[i].S() == GetPerk(static_cast<PerkKind>(k)).id) { t.perk[i] = static_cast<PerkKind>(k); } } }
	t.deed = static_cast<uint16_t>(std::clamp(o["deed"].I(), 0, 60000));
	return t;
}
const char* const kJobs[static_cast<int>(Job::Count)] = {"patrols", "elites", "parries", "elements", "takedowns"};

void GearOut(Json& j, const Wardrobe& w, const Progress& p)
{
	Json armor = Json::Object(), arms = Json::Object(), look = Json::Array(), finds = Json::Array(), hung = Json::Array();
	for (int s = 0; s < kSets; ++s)
	{
		Json r = Json::Array();
		bool any = false;
		for (int g = 0; g < kGearSlots; ++g) { const bool own = w.rank[s][g] >= 0; r.Push(own ? TraitsOut(w.Of(static_cast<ArmorSet>(s), static_cast<GearSlot>(g))) : Json()); any = any || own; }
		if (any) { armor.Set(GetSet(static_cast<ArmorSet>(s)).id, r); }
	}
	for (int i = 0; i < kWeapons; ++i) { const Weapon a = static_cast<Weapon>(i); if (p.Owns(a)) { arms.Set(GetWeapon(a).id, TraitsOut(w.Of(a))); } }
	for (const int8_t v : w.look) { look.Push(v == Wardrobe::kOwnClothes ? "clothes" : v < 0 ? "" : GetSet(static_cast<ArmorSet>(v)).id); }
	for (const Find& f : w.finds)
	{
		Json o = TraitsOut(f.traits);
		o.Set("id", static_cast<int>(f.id)).Set("kind", f.Def().id).Set("rank", static_cast<int>(f.rank)).Set("locked", f.locked).Set("stashed", f.stashed);
		if (!f.from.empty()) { o.Set("from", f.from); }
		finds.Push(o);
	}
	for (const uint32_t id : w.hung) { hung.Push(static_cast<int>(id)); }
	j.Set("armorTraits", armor).Set("weaponTraits", arms).Set("look", look).Set("finds", finds).Set("hung", hung).Set("nextFind", static_cast<int>(w.nextFind));
	j.Set("seals", w.seals).Set("gearSeed", static_cast<int>(w.seed)).Set("claims", Names(w.claims)).Set("bought", Names(w.bought));
	j.Set("hunts", w.hunts).Set("rematches", w.rematches).Set("contracts", w.contracts).Set("turns", w.turns);
	if (w.contract.On()) { Json c = Json::Object(); c.Set("job", kJobs[static_cast<int>(w.contract.job)]).Set("need", w.contract.need).Set("have", w.contract.have).Set("from", w.contract.from); j.Set("contract", c); }
}
void GearIn(const Json& j, Progress& p)
{
	Wardrobe& w = p.wardrobe;
	if (j["gearSeed"].IsNumber()) { w.seed = static_cast<uint32_t>(j["gearSeed"].I()); }
	for (int s = 0; s < kSets; ++s)
	{
		const std::vector<Json>& r = j["armorTraits"][GetSet(static_cast<ArmorSet>(s)).id].Items();
		for (size_t g = 0; g < static_cast<size_t>(kGearSlots) && g < r.size(); ++g) { w.armor[s][g] = TraitsIn(r[g]); }
		for (size_t g = 0; g < static_cast<size_t>(kGearSlots) && g < j["look"].Items().size(); ++g) { if (j["look"].Items()[g].S() == GetSet(static_cast<ArmorSet>(s)).id) { w.look[g] = static_cast<int8_t>(s); } }
	}
	for (size_t g = 0; g < static_cast<size_t>(kGearSlots) && g < j["look"].Items().size(); ++g) { if (j["look"].Items()[g].S() == "clothes") { w.look[g] = Wardrobe::kOwnClothes; } }
	bool mine[kWeapons];
	for (int i = 0; i < kWeapons; ++i) { const Weapon a = static_cast<Weapon>(i); mine[i] = p.Owns(a); w.arms[i] = TraitsIn(j["weaponTraits"][GetWeapon(a).id]); }
	for (const Json& o : j["finds"].Items())
	{
		Find f;
		f.id = static_cast<uint32_t>(std::max(0, o["id"].I()));
		int def = -1;
		for (int d = 0; d < FindCount(); ++d) { if (o["kind"].S() == GetFind(d).id) { def = d; } }
		if (def < 0 || f.id == 0 || f.id > 0x3FFFFFFFu || w.finds.size() >= 512) { continue; }
		f.def = static_cast<uint8_t>(def);
		f.rank = static_cast<int8_t>(std::clamp(o["rank"].I(), 0, kTopRank));
		f.locked = o["locked"].B(); f.stashed = o["stashed"].B();
		f.traits = TraitsIn(o);
		if (Plain(o["from"].S())) { f.from = o["from"].S(); }
		w.finds.push_back(f);
	}
	for (size_t h = 0; h < static_cast<size_t>(kPegs) && h < j["hung"].Items().size(); ++h) { w.hung[h] = static_cast<uint32_t>(std::max(0, j["hung"].Items()[h].I())); }
	w.nextFind = static_cast<uint32_t>(std::clamp(j["nextFind"].I(1), 1, 0x3FFFFFFF));
	w.seals = std::clamp(j["seals"].I(), 0, 999);
	ReadNames(j["claims"], w.claims); ReadNames(j["bought"], w.bought);
	w.hunts = std::clamp(j["hunts"].I(), 0, 1000000); w.rematches = std::clamp(j["rematches"].I(), 0, 1000000);
	w.contracts = std::clamp(j["contracts"].I(), 0, 1000000); w.turns = std::clamp(j["turns"].I(), 0, 1000000);
	const Json& c = j["contract"];
	for (int k = 0; k < static_cast<int>(Job::Count); ++k)
	{
		if (c["job"].S() != kJobs[k] || !Plain(c["from"].S())) { continue; }
		w.contract.job = static_cast<Job>(k); w.contract.from = c["from"].S();
		w.contract.need = std::clamp(c["need"].I(), 1, 1000); w.contract.have = std::clamp(c["have"].I(), 0, w.contract.need);
	}
	w.Settle(mine);
}
const char* kHeader = "AFTERBELL-SAVE";
} // namespace

std::string EncodeSave(const Progress& p, const SkillBook& book)
{
	Json j = Json::Object();
	j.Set("level", p.level).Set("xp", p.xp).Set("bosses", static_cast<int>(p.bosses)).Set("bells", static_cast<int>(p.bells));
	j.Set("shrines", Names(p.shrines)).Set("hidden", Names(p.hidden)).Set("lookouts", Names(p.lookouts)).Set("notes", Names(p.notes)).Set("buried", Names(p.buried));
	j.Set("rescued", Names(p.rescued)).Set("trials", Names(p.trials)).Set("stops", Names(p.stops)).Set("cleared", Names(p.cleared));
	if (!p.marks.empty()) { j.Set("marks", Names(p.marks)); }
	if (!p.crafted.empty()) { j.Set("crafted", Names(p.crafted)); }
	if (p.master != Weapon::Count) { j.Set("master", GetWeapon(p.master).id); }
	Json arms = Json::Array();
	for (int i = 0; i < kWeapons; ++i) { if (p.arms.test(static_cast<size_t>(i))) { arms.Push(GetWeapon(static_cast<Weapon>(i)).id); } }
	j.Set("arms", arms);
	Json weapons = Json::Array(), arts = Json::Array(), mastery = Json::Object(), quests = Json::Object(), pins = Json::Array(), skills = Json::Array();
	for (const Weapon w : p.slots) { weapons.Push(w == Weapon::Count ? "" : GetWeapon(w).id); }
	for (const int a : p.arts) { arts.Push(a); }
	for (int i = 0; i < kWeapons; ++i)
	{
		const Mastery& m = p.mastery[i];
		if (!m.foes && !m.counter && !m.best && !m.modifier && m.alternate && !m.kept) { continue; }
		Json o = Json::Object();
		o.Set("foes", m.foes).Set("counter", m.counter).Set("best", m.best).Set("modifier", m.modifier).Set("alternate", m.alternate);
		if (m.kept) { o.Set("kept", m.kept); }
		mastery.Set(GetWeapon(static_cast<Weapon>(i)).id, o);
	}
	for (const auto& [id, q] : p.quests) { Json o = Json::Object(); o.Set("step", q.step).Set("done", q.done).Set("got", Names(q.got)); if (!q.at.empty()) { o.Set("at", q.at); } if (Len2D(q.spot) > 0.f) { o.Set("spot", Point(q.spot)); } if (q.along) { o.Set("along", q.along); } if (!q.lies.empty()) { Json lies = Json::Object(); for (const auto& [item, at] : q.lies) { lies.Set(item, Point(at)); } o.Set("lies", lies); } quests.Set(id, o); }
	for (const Pin& pin : p.pins) { Json o = Json::Object(); o.Set("pos", Point(pin.pos)).Set("kind", pin.kind); pins.Push(o); }
	for (const std::string& id : book.SaveIds()) { skills.Push(id); }
	j.Set("slots", weapons).Set("arts", arts).Set("mastery", mastery).Set("quests", quests).Set("tracked", p.tracked).Set("pins", pins).Set("skills", skills);
	j.Set("safe", Point(p.safe)).Set("safeYaw", p.safeYaw).Set("rest", p.rest).Set("ending", static_cast<int>(p.ending)).Set("seconds", p.seconds).Set("deaths", p.deaths).Set("introSeen", p.introSeen);
	Json used = Json::Array();
	for (const int n : p.used) { used.Push(n); }
	j.Set("elements", static_cast<int>(p.elements)).Set("element", GetElement(p.element).id).Set("used", used).Set("mounts", static_cast<int>(p.mounts)).Set("mount", GetMount(p.mount).id).Set("called", p.called).Set("crossed", p.crossed).Set("post", p.post);
	Json gear = Json::Object(), worn = Json::Array();
	for (int s = 0; s < kSets; ++s) { Json r = Json::Array(); bool any = false; for (int g = 0; g < kGearSlots; ++g) { r.Push(static_cast<int>(p.wardrobe.rank[s][g])); any = any || p.wardrobe.rank[s][g] >= 0; } if (any) { gear.Set(GetSet(static_cast<ArmorSet>(s)).id, r); } }
	for (const int8_t v : p.wardrobe.worn) { worn.Push(v < 0 ? "" : GetSet(static_cast<ArmorSet>(v)).id); }
	j.Set("looted", Names(p.looted)).Set("freed", Names(p.freed)).Set("keys", Names(p.keys)).Set("gear", gear).Set("worn", worn);
	Json edges = Json::Object();
	for (int i = 0; i < kWeapons; ++i) { if (p.wardrobe.edge[i] > 0) { edges.Set(GetWeapon(static_cast<Weapon>(i)).id, static_cast<int>(p.wardrobe.edge[i])); } }
	j.Set("edges", edges);
	Json chosen = Json::Object();
	for (const auto& [id, side] : p.chosen) { chosen.Set(id, side); }
	if (!p.racks.empty()) { j.Set("racks", Names(p.racks)); }
	if (!p.met.empty()) { j.Set("met", Names(p.met)); }
	j.Set("chosen", chosen).Set("facts", Names(p.facts));
	Json pouch = Json::Object(), undone = Json::Object();
	for (int i = 1; i < kAmmos; ++i) { if (p.quiver.count[i] > 0) { pouch.Set(GetAmmo(static_cast<Ammo>(i)).id, p.quiver.count[i]); } }
	for (int i = 0; i < kWeapons; ++i) { if (p.quiver.undone[i] > 0) { undone.Set(GetWeapon(static_cast<Weapon>(i)).id, static_cast<int>(p.quiver.undone[i])); } }
	j.Set("ranged", p.ranged == Weapon::Count ? "" : GetWeapon(p.ranged).id).Set("pouch", pouch).Set("undone", undone).Set("lure", p.quiver.lure).Set("left", p.quiver.left);
	j.Set("silver", p.wardrobe.silver).Set("salvage", p.wardrobe.salvage).Set("ingots", p.wardrobe.ingots);
	GearOut(j, p.wardrobe, p);
	Json parties = Json::Object(), errands = Json::Array(), alerts = Json::Object();
	for (const auto& [id, q] : p.parties) { Json a = Json::Array(); a.Push(q.band).Push(q.lane).Push(q.turn).Push(static_cast<int>(q.alive)).Push(static_cast<int>(q.away)).Push(static_cast<int>(q.at)).Push(q.way).Push(q.duty).Push(static_cast<int>(q.wait)).Push(q.thanks ? 1 : 0); if (q.seen.x != 0.f || q.seen.y != 0.f) { a.Push(q.seen.x).Push(q.seen.y).Push(q.seen.z); } parties.Set(id, a); }
	for (const ErrandSave& e : p.errands) { Json o = Json::Object(); o.Set("party", e.party).Set("man", e.man).Set("camp", e.camp).Set("pos", Point(e.pos)).Set("seen", Point(e.seen)).Set("help", e.help); errands.Push(o); }
	for (const auto& [id, t] : p.alerts) { alerts.Set(id, t); }
	j.Set("hour", p.hour).Set("night", p.night).Set("parties", parties).Set("errands", errands).Set("alerts", alerts).Set("hunted", Names(p.hunted)).Set("broken", Names(p.broken)).Set("quiet", static_cast<int>(p.quiet));
	const std::string body = j.Dump();
	char head[64];
	std::snprintf(head, sizeof(head), "%s %d %08x\n", kHeader, kSaveVersion, Checksum(body));
	return head + body;
}

bool DecodeSave(std::string_view text, Progress& out, SkillBook& book, std::string& error, int* droppedSkills)
{
	const size_t line = text.find('\n');
	if (line == std::string_view::npos || line > 60 || text.size() > 4u * 1024u * 1024u) { error = "This is not an Afterbell save."; return false; }
	const std::string head(text.substr(0, line));
	std::string_view body = text.substr(line + 1);
	while (!body.empty() && (body.back() == '\n' || body.back() == '\r' || body.back() == ' ')) { body.remove_suffix(1); }
	char name[24] = {};
	int version = 0;
	unsigned int sum = 0;
	if (std::sscanf(head.c_str(), "%23s %d %x", name, &version, &sum) != 3 || std::string(name) != kHeader) { error = "This is not an Afterbell save."; return false; }
	if (version > kSaveVersion) { error = "This save was made by a newer version of the game."; return false; }
	if (version < 1 || Checksum(body) != sum) { error = "This save is damaged."; return false; }
	std::string why;
	const Json j = Json::Parse(body, why);
	if (!j.IsObject()) { error = "This save is damaged."; return false; }
	// Older versions are upgraded here, one step at a time, before the fields are read.
	// 1 to 2: elements and mounts. A save without them simply keeps what every new game starts with.
	// 3 to 4: the second chart of skills. The first 600 ids did not change. Any id the file no longer knows is dropped below, which returns its point.

	Progress p;
	p.level = std::clamp(j["level"].I(), 0, kMaxLevel);
	p.xp = std::clamp(j["xp"].I(), 0, 10000);
	p.bosses = static_cast<uint32_t>(j["bosses"].I()) & ((1u << kBosses) - 1u);
	p.bells = static_cast<uint32_t>(j["bells"].I()) & ((1u << kRegions) - 1u);
	for (int r = 0; r < kRegions; ++r) { if (p.Rung(static_cast<Region>(r)) && !p.RegionBeaten(static_cast<Region>(r))) { p.bells &= ~(1u << r); } }
	ReadNames(j["shrines"], p.shrines); ReadNames(j["hidden"], p.hidden); ReadNames(j["lookouts"], p.lookouts); ReadNames(j["notes"], p.notes); ReadNames(j["buried"], p.buried);
	ReadNames(j["rescued"], p.rescued); ReadNames(j["trials"], p.trials); ReadNames(j["marks"], p.marks); ReadNames(j["crafted"], p.crafted); ReadNames(j["stops"], p.stops); ReadNames(j["cleared"], p.cleared);
	// 3 to 4: the far shore and its weapons. Nothing of it is in an older save.
	for (const Json& a : j["arms"].Items()) { for (int i = kBosses + 1; i < kWeapons; ++i) { if (a.S() == GetWeapon(static_cast<Weapon>(i)).id) { p.arms.set(static_cast<size_t>(i)); } } }
	for (int i = 1; i < kWeapons; ++i) { const Weapon w = static_cast<Weapon>(i); if (p.Owns(w) && j["master"].S() == GetWeapon(w).id) { p.master = w; } }
	while (p.hidden.size() > static_cast<size_t>(kHiddenShrines)) { p.hidden.erase(std::prev(p.hidden.end())); }
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		const Json& m = j["mastery"][GetWeapon(w).id];
		if (!m.IsObject() || !p.Owns(w)) { continue; }
		Mastery& t = p.mastery[i];
		t.foes = std::clamp(m["foes"].I(), 0, kMasteryFoes); t.counter = m["counter"].B(); t.best = std::clamp(m["best"].I(), 0, 1000); t.alternate = m["alternate"].B(true);
		t.kept = std::clamp(m["kept"].I(), 0, 1000000);
		t.modifier = t.Done(w) || p.master == w ? std::clamp(m["modifier"].I(), 0, 2) : 0;
	}
	Weapon want[2] = {Weapon::Refrain, Weapon::Count};
	for (size_t s = 0; s < 2 && s < j["slots"].Items().size(); ++s) { for (int i = 0; i < kWeapons; ++i) { if (j["slots"].Items()[s].S() == GetWeapon(static_cast<Weapon>(i)).id && p.Owns(static_cast<Weapon>(i))) { want[s] = static_cast<Weapon>(i); } } }
	// The ranged slot came later: a bow that an older save carries in one of the others moves over.
	for (int i = 0; i < kWeapons; ++i) { const Weapon w = static_cast<Weapon>(i); if (j["ranged"].S() == GetWeapon(w).id && p.Owns(w) && FitsSlot(2, w)) { p.ranged = w; } }
	for (Weapon& w : want) { if (w != Weapon::Count && !FitsSlot(0, w)) { if (p.ranged == Weapon::Count) { p.ranged = w; } w = Weapon::Count; } if (w == p.ranged) { w = Weapon::Count; } }
	if (want[0] == Weapon::Count) { std::swap(want[0], want[1]); }
	if (want[0] == Weapon::Count) { want[0] = Weapon::Refrain; }
	p.slots[0] = want[0];
	p.slots[1] = want[1] == want[0] ? Weapon::Count : want[1];
	for (int i = 1; i < kAmmos; ++i) { p.quiver.count[i] = std::clamp(j["pouch"][GetAmmo(static_cast<Ammo>(i)).id].I(), 0, 99); }
	// Her bow never counted its arrows before there were pouches, so it comes with a practice set.
	if (const Ammo a = GetRanged(p.ranged).ammo; !j["pouch"].IsObject() && a != Ammo::None) { p.quiver.Of(a) = GetAmmo(a).training; }
	for (int i = 0; i < kWeapons; ++i) { p.quiver.undone[i] = static_cast<uint8_t>(std::clamp(j["undone"][GetWeapon(static_cast<Weapon>(i)).id].I(), 0, GetRanged(static_cast<Weapon>(i)).stages)); }
	p.quiver.lure = j["lure"].B(); p.quiver.left = j["left"].B();
	for (size_t a = 0; a < 4 && a < j["arts"].Items().size(); ++a) { const int v = j["arts"].Items()[a].I(-1); p.arts[a] = v >= 0 && v < 10 ? v : -1; }
	for (const auto& [id, q] : j["quests"].Fields())
	{
		if (id.size() > 48 || p.quests.size() >= 512) { continue; }
		QuestSave s;
		s.step = std::clamp(q["step"].I(), 0, 31); s.done = q["done"].B(); ReadNames(q["got"], s.got);
		if (Plain(q["at"].S())) { s.at = q["at"].S(); }
		s.spot = ReadPoint(q["spot"]); s.along = std::clamp(q["along"].I(), 0, 999);
		for (const auto& [item, at] : q["lies"].Fields()) { if (Plain(item) && s.lies.size() < 16) { s.lies[item] = ReadPoint(at); } }
		p.quests[id] = s;
	}
	p.tracked = j["tracked"].S().substr(0, 48);
	for (const Json& pin : j["pins"].Items()) { if (p.pins.size() < 64) { p.pins.push_back({ReadPoint(pin["pos"]), std::clamp(pin["kind"].I(), 0, 3)}); } }
	p.safe = ReadPoint(j["safe"]); p.safeYaw = j["safeYaw"].F(); p.rest = j["rest"].S().substr(0, 48);
	p.ending = static_cast<Ending>(std::clamp(j["ending"].I(), 0, 2));
	p.seconds = std::clamp(j["seconds"].N(), 0.0, 1e9); p.deaths = std::max(0, j["deaths"].I()); p.introSeen = j["introSeen"].B();

	p.elements = (static_cast<uint32_t>(j["elements"].I()) & ((1u << kElements) - 1u)) | 1u;
	p.mounts = (static_cast<uint32_t>(j["mounts"].I()) & ((1u << kMounts) - 1u)) | 1u;
	for (int i = 0; i < kElements; ++i) { if (j["element"].S() == GetElement(static_cast<Element>(i)).id && p.Has(static_cast<Element>(i))) { p.element = static_cast<Element>(i); } }
	for (int i = 0; i < kMounts; ++i) { if (j["mount"].S() == GetMount(static_cast<Mount>(i)).id && p.Has(static_cast<Mount>(i))) { p.mount = static_cast<Mount>(i); } }
	for (size_t i = 0; i < static_cast<size_t>(kElements) && i < j["used"].Items().size(); ++i) { p.used[i] = std::clamp(j["used"].Items()[i].I(), 0, 1000); }
	p.called = j["called"].B(); p.crossed = j["crossed"].B(); p.post = j["post"].S();

	// 2 to 3: outposts and armor. A save without them has every garrison in place and nothing worn.
	ReadNames(j["looted"], p.looted); ReadNames(j["freed"], p.freed); ReadNames(j["keys"], p.keys); ReadNames(j["racks"], p.racks); ReadNames(j["met"], p.met);
	for (int s = 0; s < kSets; ++s)
	{
		const std::vector<Json>& r = j["gear"][GetSet(static_cast<ArmorSet>(s)).id].Items();
		for (size_t g = 0; g < static_cast<size_t>(kGearSlots) && g < r.size(); ++g) { p.wardrobe.rank[s][g] = static_cast<int8_t>(std::clamp(r[g].I(-1), -1, kTopRank)); }
	}
	for (size_t g = 0; g < static_cast<size_t>(kGearSlots) && g < j["worn"].Items().size(); ++g) { for (int s = 0; s < kSets; ++s) { if (j["worn"].Items()[g].S() == GetSet(static_cast<ArmorSet>(s)).id) { p.wardrobe.Wear(static_cast<ArmorSet>(s), static_cast<GearSlot>(g)); } } }
	for (int i = 0; i < kWeapons; ++i) { p.wardrobe.edge[i] = static_cast<int8_t>(std::clamp(j["edges"][GetWeapon(static_cast<Weapon>(i)).id].I(), 0, kTopRank)); }
	p.wardrobe.silver = std::clamp(j["silver"].I(), 0, 9999999); p.wardrobe.salvage = std::clamp(j["salvage"].I(), 0, 99999); p.wardrobe.ingots = std::clamp(j["ingots"].I(), 0, 9999);

	// Decisions and facts of the story. A save without them has decided nothing yet.
	for (const auto& [id, side] : j["chosen"].Fields()) { if (p.chosen.size() < 128 && Plain(id) && Plain(side.S())) { p.chosen[id] = side.S(); } }
	ReadNames(j["facts"], p.facts);
	// 3 to 4: rarity, perks, finds and contracts. Everything owned in an older save gets the perks its kind starts with,
	// and Game::LoadGame hands out the seals and finds that its bosses and strongboxes would have given.
	GearIn(j, p);
	// 3 to 4: the roads. A save without them starts in the afternoon of its first night, with everyone still out there.
	const float hour = j["hour"].IsNumber() ? j["hour"].F() : p.hour;
	p.hour = hour >= 0.f && hour < 24.f ? hour : p.hour; p.night = std::clamp(j["night"].I(), 0, 1000000);
	for (const auto& [id, q] : j["parties"].Fields())
	{
		const std::vector<Json>& a = q.Items();
		if (id.size() > 48 || p.parties.size() >= 1024 || a.size() < 9) { continue; }
		PartySave s;
		const float along = a[5].F(), rest = a[8].F();
		s.band = a[0].S().substr(0, 48); s.lane = a[1].S().substr(0, 48);
		s.turn = std::clamp(a[2].I(), 0, 1000000); s.alive = static_cast<uint32_t>(a[3].I()) & 0xffu; s.away = static_cast<uint32_t>(a[4].I()) & 0xffu;
		s.at = along >= 0.f && along < 1e7f ? along : 0.f; s.way = a[6].I() < 0 ? -1 : 1; s.duty = std::clamp(a[7].I(), 0, 4); s.wait = rest >= 0.f && rest < 600.f ? rest : 0.f;
		s.thanks = a.size() >= 10 && a[9].I() != 0;
		if (a.size() >= 13) { Json at = Json::Array(); at.Push(a[10]).Push(a[11]).Push(a[12]); s.seen = ReadPoint(at); }
		p.parties[id] = s;
	}
	for (const Json& e : j["errands"].Items()) { if (p.errands.size() < 64) { p.errands.push_back({e["party"].S().substr(0, 48), e["camp"].S().substr(0, 48), std::clamp(e["man"].I(), 0, 7), ReadPoint(e["pos"]), ReadPoint(e["seen"]), e["help"].B(true)}); } }
	for (const auto& [id, t] : j["alerts"].Fields()) { if (id.size() <= 48 && p.alerts.size() < 256 && t.F() > 0.f && t.F() < 1000.f) { p.alerts[id] = t.F(); } }
	ReadNames(j["hunted"], p.hunted); ReadNames(j["broken"], p.broken); p.quiet = static_cast<float>(std::clamp(j["quiet"].I(), 0, 600));

	std::vector<std::string> ids;
	for (const Json& s : j["skills"].Items()) { ids.push_back(s.S()); }
	if (static_cast<int>(ids.size()) > p.Points()) { ids.resize(static_cast<size_t>(p.Points())); }
	const int dropped = book.LoadIds(ids, p.BossCount());
	if (droppedSkills) { *droppedSkills = dropped; }
	for (int& a : p.arts) { if (a >= 0 && !book.Has(static_cast<Ability>(static_cast<int>(Ability::Lantern) + a))) { a = -1; } }
	out = std::move(p);
	return true;
}

int DecodeBest(std::string_view main, std::string_view backup, Progress& p, SkillBook& book, std::string& error, int* droppedSkills)
{
	if (DecodeSave(main, p, book, error, droppedSkills)) { return 0; }
	std::string second;
	if (DecodeSave(backup, p, book, second, droppedSkills)) { return 1; }
	return -1;
}
} // namespace ab
