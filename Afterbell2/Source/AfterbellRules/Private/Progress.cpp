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
void ReadNames(const Json& a, std::set<std::string>& out)
{
	for (const Json& v : a.Items())
	{
		const std::string& s = v.S();
		if (s.empty() || s.size() > 48 || out.size() >= 512) { continue; }
		bool ok = true;
		for (const char c : s) { ok = ok && ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_'); }
		if (ok) { out.insert(s); }
	}
}
Vec3 ReadPoint(const Json& a)
{
	if (a.Items().size() != 3) { return {}; }
	const auto f = [&a](size_t i) { const float v = a.Items()[i].F(); return v > -4e5f && v < 4e5f ? v : 0.f; };
	return {f(0), f(1), f(2)};
}
const char* kHeader = "AFTERBELL-SAVE";
} // namespace

std::string EncodeSave(const Progress& p, const SkillBook& book)
{
	Json j = Json::Object();
	j.Set("level", p.level).Set("xp", p.xp).Set("bosses", static_cast<int>(p.bosses)).Set("bells", static_cast<int>(p.bells));
	j.Set("shrines", Names(p.shrines)).Set("hidden", Names(p.hidden)).Set("lookouts", Names(p.lookouts)).Set("notes", Names(p.notes));
	j.Set("rescued", Names(p.rescued)).Set("trials", Names(p.trials)).Set("stops", Names(p.stops)).Set("cleared", Names(p.cleared));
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
	for (const auto& [id, q] : p.quests) { Json o = Json::Object(); o.Set("step", q.step).Set("done", q.done).Set("got", Names(q.got)); quests.Set(id, o); }
	for (const Pin& pin : p.pins) { Json o = Json::Object(); o.Set("pos", Point(pin.pos)).Set("kind", pin.kind); pins.Push(o); }
	for (const std::string& id : book.SaveIds()) { skills.Push(id); }
	j.Set("slots", weapons).Set("arts", arts).Set("mastery", mastery).Set("quests", quests).Set("tracked", p.tracked).Set("pins", pins).Set("skills", skills);
	j.Set("safe", Point(p.safe)).Set("safeYaw", p.safeYaw).Set("rest", p.rest).Set("ending", static_cast<int>(p.ending)).Set("seconds", p.seconds).Set("deaths", p.deaths).Set("introSeen", p.introSeen);
	Json used = Json::Array();
	for (const int n : p.used) { used.Push(n); }
	j.Set("elements", static_cast<int>(p.elements)).Set("element", GetElement(p.element).id).Set("used", used).Set("mounts", static_cast<int>(p.mounts)).Set("mount", GetMount(p.mount).id).Set("called", p.called);
	Json gear = Json::Object(), worn = Json::Array();
	for (int s = 0; s < kSets; ++s) { Json r = Json::Array(); bool any = false; for (int g = 0; g < kGearSlots; ++g) { r.Push(static_cast<int>(p.wardrobe.rank[s][g])); any = any || p.wardrobe.rank[s][g] >= 0; } if (any) { gear.Set(GetSet(static_cast<ArmorSet>(s)).id, r); } }
	for (const int8_t v : p.wardrobe.worn) { worn.Push(v < 0 ? "" : GetSet(static_cast<ArmorSet>(v)).id); }
	j.Set("looted", Names(p.looted)).Set("freed", Names(p.freed)).Set("keys", Names(p.keys)).Set("gear", gear).Set("worn", worn);
	Json edges = Json::Object();
	for (int i = 0; i < kWeapons; ++i) { if (p.wardrobe.edge[i] > 0) { edges.Set(GetWeapon(static_cast<Weapon>(i)).id, static_cast<int>(p.wardrobe.edge[i])); } }
	j.Set("edges", edges);
	Json pouch = Json::Object(), undone = Json::Object();
	for (int i = 1; i < kAmmos; ++i) { if (p.quiver.count[i] > 0) { pouch.Set(GetAmmo(static_cast<Ammo>(i)).id, p.quiver.count[i]); } }
	for (int i = 0; i < kWeapons; ++i) { if (p.quiver.undone[i] > 0) { undone.Set(GetWeapon(static_cast<Weapon>(i)).id, static_cast<int>(p.quiver.undone[i])); } }
	j.Set("ranged", p.ranged == Weapon::Count ? "" : GetWeapon(p.ranged).id).Set("pouch", pouch).Set("undone", undone).Set("lure", p.quiver.lure).Set("left", p.quiver.left);
	j.Set("silver", p.wardrobe.silver).Set("salvage", p.wardrobe.salvage).Set("ingots", p.wardrobe.ingots);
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

	Progress p;
	p.level = std::clamp(j["level"].I(), 0, kMaxLevel);
	p.xp = std::clamp(j["xp"].I(), 0, 10000);
	p.bosses = static_cast<uint32_t>(j["bosses"].I()) & ((1u << kBosses) - 1u);
	p.bells = static_cast<uint32_t>(j["bells"].I()) & ((1u << kRegions) - 1u);
	for (int r = 0; r < kRegions; ++r) { if (p.Rung(static_cast<Region>(r)) && !p.RegionBeaten(static_cast<Region>(r))) { p.bells &= ~(1u << r); } }
	ReadNames(j["shrines"], p.shrines); ReadNames(j["hidden"], p.hidden); ReadNames(j["lookouts"], p.lookouts); ReadNames(j["notes"], p.notes);
	ReadNames(j["rescued"], p.rescued); ReadNames(j["trials"], p.trials); ReadNames(j["stops"], p.stops); ReadNames(j["cleared"], p.cleared);
	// 3 to 4: the far shore and its weapons. Nothing of it is in an older save.
	for (const Json& a : j["arms"].Items()) { for (int i = kBosses + 1; i < kWeapons; ++i) { if (a.S() == GetWeapon(static_cast<Weapon>(i)).id) { p.arms.set(static_cast<size_t>(i)); } } }
	while (p.hidden.size() > static_cast<size_t>(kHiddenShrines)) { p.hidden.erase(std::prev(p.hidden.end())); }
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		const Json& m = j["mastery"][GetWeapon(w).id];
		if (!m.IsObject() || !p.Owns(w)) { continue; }
		Mastery& t = p.mastery[i];
		t.foes = std::clamp(m["foes"].I(), 0, kMasteryFoes); t.counter = m["counter"].B(); t.best = std::clamp(m["best"].I(), 0, 1000); t.alternate = m["alternate"].B(true);
		t.kept = std::clamp(m["kept"].I(), 0, 1000000);
		t.modifier = t.Done(w) ? std::clamp(m["modifier"].I(), 0, 2) : 0;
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
		if (id.size() > 48 || p.quests.size() >= 64) { continue; }
		QuestSave s;
		s.step = std::clamp(q["step"].I(), 0, 31); s.done = q["done"].B(); ReadNames(q["got"], s.got);
		p.quests[id] = s;
	}
	p.tracked = j["tracked"].S().substr(0, 48);
	for (const Json& pin : j["pins"].Items()) { if (p.pins.size() < 64) { p.pins.push_back({ReadPoint(pin["pos"]), std::clamp(pin["kind"].I(), 0, 3)}); } }
	p.safe = ReadPoint(j["safe"]); p.safeYaw = j["safeYaw"].F(); p.rest = j["rest"].S().substr(0, 48);
	p.ending = static_cast<Ending>(std::clamp(j["ending"].I(), 0, 2));
	p.seconds = std::max(0.0, j["seconds"].N()); p.deaths = std::max(0, j["deaths"].I()); p.introSeen = j["introSeen"].B();

	p.elements = (static_cast<uint32_t>(j["elements"].I()) & ((1u << kElements) - 1u)) | 1u;
	p.mounts = (static_cast<uint32_t>(j["mounts"].I()) & ((1u << kMounts) - 1u)) | 1u;
	for (int i = 0; i < kElements; ++i) { if (j["element"].S() == GetElement(static_cast<Element>(i)).id && p.Has(static_cast<Element>(i))) { p.element = static_cast<Element>(i); } }
	for (int i = 0; i < kMounts; ++i) { if (j["mount"].S() == GetMount(static_cast<Mount>(i)).id && p.Has(static_cast<Mount>(i))) { p.mount = static_cast<Mount>(i); } }
	for (size_t i = 0; i < static_cast<size_t>(kElements) && i < j["used"].Items().size(); ++i) { p.used[i] = std::clamp(j["used"].Items()[i].I(), 0, 1000); }
	p.called = j["called"].B();

	// 2 to 3: outposts and armor. A save without them has every garrison in place and nothing worn.
	ReadNames(j["looted"], p.looted); ReadNames(j["freed"], p.freed); ReadNames(j["keys"], p.keys);
	for (int s = 0; s < kSets; ++s)
	{
		const std::vector<Json>& r = j["gear"][GetSet(static_cast<ArmorSet>(s)).id].Items();
		for (size_t g = 0; g < static_cast<size_t>(kGearSlots) && g < r.size(); ++g) { p.wardrobe.rank[s][g] = static_cast<int8_t>(std::clamp(r[g].I(-1), -1, kTopRank)); }
	}
	for (size_t g = 0; g < static_cast<size_t>(kGearSlots) && g < j["worn"].Items().size(); ++g) { for (int s = 0; s < kSets; ++s) { if (j["worn"].Items()[g].S() == GetSet(static_cast<ArmorSet>(s)).id) { p.wardrobe.Wear(static_cast<ArmorSet>(s), static_cast<GearSlot>(g)); } } }
	for (int i = 0; i < kWeapons; ++i) { p.wardrobe.edge[i] = static_cast<int8_t>(std::clamp(j["edges"][GetWeapon(static_cast<Weapon>(i)).id].I(), 0, kTopRank)); }
	p.wardrobe.silver = std::clamp(j["silver"].I(), 0, 9999999); p.wardrobe.salvage = std::clamp(j["salvage"].I(), 0, 99999); p.wardrobe.ingots = std::clamp(j["ingots"].I(), 0, 9999);

	std::vector<std::string> ids;
	for (const Json& s : j["skills"].Items()) { ids.push_back(s.S()); }
	if (static_cast<int>(ids.size()) > p.Points()) { ids.resize(static_cast<size_t>(p.Points())); }
	const int dropped = book.LoadIds(ids, p.BossCount());
	if (droppedSkills) { *droppedSkills = dropped; }
	for (int& a : p.arts) { if (a >= 0 && !book.Has(static_cast<Ability>(static_cast<int>(Ability::Lantern) + a))) { a = -1; } }
	out = std::move(p);
	return true;
}

int DecodeBest(std::string_view main, std::string_view backup, Progress& p, SkillBook& book, std::string& error)
{
	if (DecodeSave(main, p, book, error)) { return 0; }
	std::string second;
	if (DecodeSave(backup, p, book, second)) { return 1; }
	return -1;
}
} // namespace ab
