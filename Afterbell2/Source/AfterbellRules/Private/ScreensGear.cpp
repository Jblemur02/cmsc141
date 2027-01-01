#include "ab/ArmSheet.h"
#include "ab/East.h"
#include "ab/Screens.h"
#include "ab/Side.h"
#include "ScreenInk.h"
#include <cstdio>
#include <cstring>

// The gear page, the stash at the shrines and the trader's cloth.
namespace ab
{
namespace
{
constexpr int kHands = 3;                            // two to fight with and one that shoots
constexpr int kPlaces = kGearSlots + kHands + kPegs; // four pieces, three weapons, two charms, a saddle, a pouch
constexpr float kListTop = 150.f, kRow = 60.f;
std::string Num(int n) { return std::to_string(n); }
std::string Rank(int r) { return r > 0 ? " +" + Num(r) : std::string(); }
std::string Share(float v) { char b[24]; std::snprintf(b, sizeof(b), "%.1f%%", static_cast<double>(v * 100.f)); return b; }
std::string Some(float v) { char b[24]; std::snprintf(b, sizeof(b), "%.1f", static_cast<double>(v)); return b; }
Ink Tint(Rarity r)
{
	static constexpr Ink t[kRarities] = {{0.68f, 0.68f, 0.64f, 1.f}, {0.45f, 0.72f, 0.42f, 1.f}, {0.45f, 0.76f, 0.95f, 1.f}, {0.76f, 0.58f, 0.95f, 1.f}, {0.98f, 0.74f, 0.32f, 1.f}};
	return t[static_cast<int>(r < Rarity::Count ? r : Rarity::Common)];
}
/** The number of a perk with its unit, or nothing for a perk that is simply there. */
std::string Amount(PerkKind k, float v)
{
	const char* at = std::strchr(GetPerk(k).text, '#');
	if (!at) { return {}; }
	const std::string whole = PerkLine(k, v);
	const size_t from = static_cast<size_t>(at - GetPerk(k).text);
	size_t to = from;
	while (to < whole.size() && ((whole[to] >= '0' && whole[to] <= '9') || whole[to] == '.' || whole[to] == '%')) { ++to; }
	return whole.substr(from, to - from);
}
float First(const Move& m) { float d = 0.f; for (const Strike& s : m.strikes) { d = std::max(d, s.damage * static_cast<float>(std::max(s.shots, 1))); } return d; }
const char* const kFrom[kGearSlots] = {"Lookout", "Supply camp", "Checkpoint", "Fortress"};
/** Where a piece lies: the garrison by name when the map has it. */
std::string Source(const Game& g, ArmorSet s, GearSlot part)
{
	if (OldSchool(s)) { return GetEast(s, part).where; }
	for (const Outpost& o : g.world->outposts) { if (static_cast<int>(o.region) == static_cast<int>(s) && static_cast<int>(o.size) == static_cast<int>(part)) { return "Strongbox of " + o.name + (static_cast<int>(s) < kRegions ? std::string(", ") + GetRegion(o.region).name : std::string()); } }
	return std::string(kFrom[static_cast<int>(part)]) + " on the far shore";
}
std::string Source(Weapon w) { return std::string(GetArm(w).source) + ", " + GetRegion(GetArm(w).region).name; }
/** The place of the page as a peg, or Count for armor and weapons. */
Peg PegAt(int place) { return place >= kGearSlots + kHands ? static_cast<Peg>(place - kGearSlots - kHands) : Peg::Count; }
} // namespace

// --- Pieces of these pages ------------------------------------------------------------------------------------------
std::string Screens::Fit(std::string_view s, float most, float size, Face f) const
{
	std::string t(s);
	if (canvas.Measure(t, size, f) <= most) { return t; }
	while (!t.empty() && canvas.Measure(t + "..", size, f) > most) { t.pop_back(); }
	while (!t.empty() && t.back() == ' ') { t.pop_back(); }
	return t + "..";
}
/** Four marks, as many of them filled as the tier has. A top item also carries a line through all of them. */
void Screens::Pips(float x, float y, float r, Rarity t)
{
	const Ink c = Tint(t);
	const int n = GetRarity(t).pips;
	if (t == Rarity::Legendary) { canvas.Box(x, y - 1.f, r * 2.3f * 3.f, 2.f, c); }
	for (int i = 0; i < 4; ++i)
	{
		const float cx = x + r * 2.3f * static_cast<float>(i);
		if (i < n) { canvas.Disc(cx, y, r, c, 4); } else { canvas.Ring(cx, y, r * 0.8f, 1.5f, kFaint, 0.f, 360.f, 4); }
	}
}
bool Screens::Slab(int id, float x, float y, float bw, float h, std::string_view over, std::string_view label, std::string_view side, Rarity t, bool on, bool dead)
{
	bool lit = false;
	bool go = Item_(id, x, y, bw, h, lit);
	labels.push_back(std::string(label));
	if (!force.empty() && force == label) { force.clear(); go = true; focus = id; }
	canvas.Box(x, y, bw, h, lit ? Ink{0.20f, 0.42f, 0.42f, 0.95f} : (on ? Ink{0.16f, 0.24f, 0.25f, 0.95f} : kSlate.Dim(0.78f)));
	if (lit) { canvas.Box(x, y, 5.f, h, kTeal); } else if (on) { canvas.Box(x, y, 5.f, h, kBronze); }
	const bool marked = t != Rarity::Count;
	const float s = 22.f * std::min(1.f, 1.15f / canvas.textScale), small = 16.f * std::min(1.f, 1.15f / canvas.textScale), line = s * canvas.textScale;
	const float sw = side.empty() ? 0.f : canvas.Measure(side, small + 2.f) + 14.f;
	const float ty = over.empty() ? y + (h - line * 1.2f) * 0.5f : y + h - line * 1.35f;
	const float lx = x + 20.f + (marked && over.empty() ? 52.f : 0.f);
	if (!over.empty()) { canvas.Text(x + 20.f, y + 5.f, small, over, kDim); }
	if (marked) { if (over.empty()) { Pips(x + 24.f, y + h * 0.5f, 5.f, t); } else { Pips(x + bw - 52.f, y + 14.f, 5.f, t); } }
	canvas.Text(lx, ty, s, Fit(label, x + bw - 14.f - sw - lx, s, on || lit ? Face::Bold : Face::Body), dead ? kFaint : kPaper, Align::Left, on || lit ? Face::Bold : Face::Body);
	if (!side.empty()) { canvas.Text(x + bw - 14.f, ty + 2.f, small + 2.f, side, dead ? kFaint : kDim, Align::Right); }
	if (go) { Sound(dead ? "ui_back" : "ui_ok"); }
	return go && !dead;
}
void Screens::Roll_(int which, int id, int n, int shown, float x, float y, float bw, float pitch)
{
	int& top = listTop[which];
	if (in->wheel != 0.f && Hot(x, y, bw, pitch * static_cast<float>(shown))) { top += in->wheel > 0.f ? -1 : 1; }
	if (Steered() && focus >= id && focus < id + n) { const int at = focus - id; top = std::clamp(top, at - shown + 1, at); }
	top = std::clamp(top, 0, std::max(0, n - shown));
	if (focus < 0 && n > 0) { focus = id + top; }
	// The next row on either side can be reached with keys although it is not drawn yet, but only from inside the list.
	bool lit = false;
	const bool inside = focus >= id && focus < id + n;
	if (inside && top > 0) { Item_(id + top - 1, x, y - 3.f, bw, 1.f, lit); }
	if (inside && top + shown < n) { Item_(id + top + shown, x, y + pitch * static_cast<float>(shown), bw, 1.f, lit); }
	if (n > shown)
	{
		const float all = pitch * static_cast<float>(shown) - 6.f, part = all * static_cast<float>(shown) / static_cast<float>(n);
		canvas.Box(x + bw + 6.f, y, 4.f, all, kSlate); canvas.Box(x + bw + 6.f, y + (all - part) * static_cast<float>(top) / static_cast<float>(n - shown), 4.f, part, kBronze);
	}
}
/** What would really be different, every cap and every other thing worn included. */
float Screens::Lines(float x, float y, float most, float end, const Wardrobe& before, const Wardrobe& after, Weapon was, Weapon now)
{
	const float step = 27.f * canvas.textScale;
	struct Row { std::string what, side; bool good; };
	std::vector<Row> rows;
	const auto row = [&rows](const std::string& what, const std::string& from, const std::string& to, bool good) { rows.push_back({what, from.empty() ? to : from + " to " + to, good}); };
	const Tally a = before.Sum(was), b = after.Sum(now);
	const auto differ = [](float p, float q) { return std::fabs(p - q) > 0.0005f; };
	if (was < Weapon::Count && now < Weapon::Count)
	{
		const float la = First(GetWeapon(was).light[0]) * a.damage, lb = First(GetWeapon(now).light[0]) * b.damage, ha = First(GetWeapon(was).heavy) * a.heavy, hb = First(GetWeapon(now).heavy) * b.heavy;
		if (std::fabs(la - lb) > 0.05f) { row("First light attack", Some(la), Some(lb), lb > la); }
		if (std::fabs(ha - hb) > 0.05f) { row("Heavy attack", Some(ha), Some(hb), hb > ha); }
	}
	if (differ(a.protection, b.protection)) { row("Taken off every blow", Share(a.protection), Share(b.protection), b.protection > a.protection); }
	if (differ(a.push, b.push)) { row("How far blows throw you", Share(a.push), Share(b.push), b.push < a.push); }
	if (differ(a.noise, b.noise)) { row("How far your steps carry", Share(a.noise), Share(b.noise), b.noise < a.noise); }
	if (a.bag != b.bag) { row("Places in the bag", Num(a.bag), Num(b.bag), b.bag > a.bag); }
	for (int s = 0; s < kSets; ++s)
	{
		const ArmorSet set = static_cast<ArmorSet>(s);
		if (before.Two(set) != after.Two(set)) { row(std::string(GetSet(set).name) + ": " + GetSet(set).two, "", after.Two(set) ? "gained" : "lost", after.Two(set)); }
		if (before.Four(set) != after.Four(set)) { row(std::string(GetSet(set).name) + ": " + GetSet(set).four, "", after.Four(set) ? "gained" : "lost", after.Four(set)); }
	}
	for (int k = 1; k < kPerks; ++k)
	{
		const PerkKind p = static_cast<PerkKind>(k);
		const float va = before.Perk(p, was), vb = after.Perk(p, now);
		if (!differ(va, vb) || p == PerkKind::DeepBags) { continue; }
		const std::string am = Amount(p, va), bm = Amount(p, vb);
		row(GetPerk(p).name, va > 0.f && vb > 0.f ? am : "", vb <= 0.f ? (am.empty() ? "lost" : "-" + am) : va <= 0.f ? (bm.empty() ? "gained" : "+" + bm) : bm, vb > va);
	}
	if (rows.empty()) { canvas.Text(x, y, 21.f, "Nothing would change.", kDim); return y + step; }
	const size_t room = static_cast<size_t>(std::max(1.f, (end - y) / step)), n = rows.size() <= room ? rows.size() : room - 1;
	for (size_t i = 0; i < n; ++i)
	{
		const Ink c = rows[i].good ? kGreen : kRed;
		canvas.Disc(x + 8.f, y + 12.f * canvas.textScale, 7.f, c, 3, rows[i].good ? 0.f : 180.f);
		const float sw = canvas.Measure(rows[i].side, 21.f, Face::Bold);
		canvas.Text(x + 26.f, y, 21.f, Fit(rows[i].what, most - 40.f - sw, 21.f), kPaper); canvas.Text(x + most, y, 21.f, rows[i].side, c, Align::Right, Face::Bold);
		y += step;
	}
	if (n < rows.size()) { canvas.Text(x + 26.f, y, 21.f, "and " + Num(static_cast<int>(rows.size() - n)) + " more", kDim); y += step; }
	return y;
}
float Screens::PerkRows(float x, float y, float most, float end, const Traits& t)
{
	const PerkKind all[4] = {t.perk[0], t.perk[1], t.perk[2], t.legend};
	static const char* const tier[4] = {"Minor", "Minor", "Major", "Named"};
	const float nw = std::min(most * 0.34f, 230.f * canvas.textScale);
	for (int i = 0; i < 4; ++i)
	{
		if (all[i] == PerkKind::None || y + 26.f * canvas.textScale > end) { continue; }
		canvas.Text(x, y, 21.f, Fit(GetPerk(all[i]).name, nw - 10.f, 21.f, Face::Bold), i == 3 ? Tint(Rarity::Legendary) : kSky, Align::Left, Face::Bold);
		canvas.Text(x, y + 24.f * canvas.textScale, 16.f, tier[i], kFaint);
		y += std::max(canvas.Para(x + nw, y, most - nw, 21.f, PerkLine(all[i]) + ".", kPaper), 44.f * canvas.textScale) + 6.f;
	}
	return y;
}

// --- Gear -----------------------------------------------------------------------------------------------------------
void Screens::GearPage(Game& g)
{
	// A wide page has room for him beside everything else. On a narrow one he takes the place of the list while his looks are chosen.
	const bool wide = w >= 1800.f, seen = wide || (gearMode == 2 && pick < kGearSlots);
	const float glass = wide ? 380.f : 0.f, all = w - 228.f - (wide ? glass + 24.f : 0.f), aw = std::min(424.f, all * (wide ? 0.28f : 0.25f)), bw = std::min(440.f, all * 0.27f);
	const float x1 = 90.f + aw + 24.f, x2 = x1 + bw + 24.f + (wide ? glass + 24.f : 0.f);
	Cover(wide ? x1 + bw + 24.f : x1, kListTop, !seen ? 0.f : wide ? glass : bw, 850.f);
	if (Tabs()) { return; }
	Wardrobe& k = g.prog.wardrobe;
	canvas.Text(90.f, 106.f, 23.f, Num(k.silver) + " silver     " + Num(k.salvage) + " salvage     " + Num(k.ingots) + (k.ingots == 1 ? " ingot     " : " ingots     ") + Num(k.seals) + (k.seals == 1 ? " seal" : " seals"), kBronze, Align::Left, Face::Bold);
	canvas.Text(w - 90.f, 106.f, 23.f, "Bag " + Num(k.Carried()) + " of " + Num(k.BagRoom()) + (g.AtSmith() ? "     Smith at hand" : ""), kDim, Align::Right);

	// Coming back into a column returns to what was chosen there, not to whatever lies level with the button that was left.
	const int side = GearSide();
	if (navX != 0 && side != gearSide && side == 0) { focus = 100 + pick; }
	const bool into = navX != 0 && side != gearSide && side == 1;
	// Eleven places on her and in her hands.
	for (int i = 0; i < kPlaces; ++i)
	{
		const float y = kListTop + kRow * static_cast<float>(i);
		std::string over, name;
		Rarity t = Rarity::Count;
		if (i < kGearSlots)
		{
			const int s = k.worn[i];
			over = SlotName(static_cast<GearSlot>(i));
			if (s >= 0) { name = GetSet(static_cast<ArmorSet>(s)).piece[i] + Rank(k.rank[s][i]); t = k.Of(static_cast<ArmorSet>(s), static_cast<GearSlot>(i)).rarity; }
		}
		else if (i < kGearSlots + kHands)
		{
			const Weapon a = g.prog.Slot(i - kGearSlots);
			over = i == kGearSlots ? "First weapon" : i == kGearSlots + 1 ? "Second weapon" : "Ranged weapon";
			if (a != Weapon::Count) { name = GetWeapon(a).name + Rank(k.edge[static_cast<int>(a)]); t = k.Of(a).rarity; }
		}
		else
		{
			const Peg p = PegAt(i);
			over = PegName(p);
			if (const Find* f = k.FindById(k.hung[static_cast<int>(p)])) { name = f->Def().name + Rank(f->rank); t = f->traits.rarity; }
		}
		const bool go = Slab(100 + i, 90.f, y, aw, kRow - 3.f, over, name.empty() ? std::string("Empty") : name, "", t, pick == i);
		if ((go || (focus == 100 + i && Steered())) && pick != i) { pick = i; gearItem = -1; gearMode = 0; listTop[0] = 0; }
	}
	pick = std::clamp(pick, 0, kPlaces - 1);
	// What all of it comes to.
	const Tally sum = k.Sum(g.duel.hero.Current());
	float ty = kListTop + kRow * static_cast<float>(kPlaces) + 8.f;
	const float line = 26.f * canvas.textScale;
	const auto total = [&](const char* what, const std::string& v) { if (ty + line > 1022.f) { return; } const float vw = canvas.Text(90.f + aw, ty, 20.f, v, kPaper, Align::Right, Face::Bold); canvas.Text(90.f, ty, 20.f, Fit(what, aw - vw - 12.f, 20.f), kDim); ty += line; };
	total("Taken off every blow", Share(sum.protection)); total("How far blows throw you", Share(sum.push)); total("How far your steps carry", Share(sum.noise));
	total("Light damage", Share(sum.damage)); total("Heavy damage", Share(sum.heavy));
	if (k.contract.On()) { total(Game::Describe(k.contract).c_str(), Num(k.contract.have) + " of " + Num(k.contract.need)); }

	// Everything she has for that place.
	struct Entry { int key; std::string name, side; Rarity t; bool own; };
	std::vector<Entry> list;
	int worn = -1;
	if (pick < kGearSlots)
	{
		worn = k.worn[pick];
		for (int pass = 0; pass < 2; ++pass)
		{
			for (int i = 0; i < kSets; ++i)
			{
				const int s = pass == 1 ? (i + kRegionSets) % kSets : i;     // the old schools first among what he still looks for
				const ArmorSet set = static_cast<ArmorSet>(s);
				const GearSlot part = static_cast<GearSlot>(pick);
				const bool own = k.Owns(set, part);
				if (own == (pass == 1)) { continue; }
				list.push_back({s, GetSet(set).piece[pick] + Rank(k.rank[s][pick]), !own ? "Not found" : worn == s ? "Worn" : "", own ? k.Of(set, part).rarity : Wardrobe::Base(part), own});
			}
		}
	}
	else if (pick < kGearSlots + kHands)
	{
		const int hand = pick - kGearSlots;
		const Weapon a = g.prog.Slot(hand);
		worn = a == Weapon::Count ? -1 : static_cast<int>(a);
		for (int i = 0; i < kWeapons; ++i)
		{
			const Weapon b = static_cast<Weapon>(i);
			if (g.prog.Owns(b) && FitsSlot(hand, b)) { list.push_back({i, GetWeapon(b).name + Rank(k.edge[i]), g.prog.slots[0] == b ? "First" : g.prog.slots[1] == b ? "Second" : g.prog.ranged == b ? "Ranged" : "", k.Of(b).rarity, true}); }
		}
	}
	else
	{
		const FindKind kind = KindOf(PegAt(pick));
		worn = static_cast<int>(k.hung[static_cast<int>(PegAt(pick))]);
		for (const Find& f : k.finds) { if (!f.stashed && f.Def().kind == kind) { list.push_back({static_cast<int>(f.id), f.Def().name + Rank(f.rank), k.Hanging(f.id) ? "Worn" : f.locked ? "Locked" : "", f.traits.rarity, true}); } }
		std::stable_sort(list.begin(), list.end(), [](const Entry& a, const Entry& b) { return a.t > b.t; });
	}
	const int n = static_cast<int>(list.size()), shown = 15;
	const float pitch = 57.f;
	bool there = false, act = false;
	for (const Entry& e : list) { there = there || e.key == gearItem; }
	if (!there) { gearItem = n ? list[0].key : -1; for (const Entry& e : list) { if (e.key == worn) { gearItem = worn; } } }
	if (into) { for (int i = 0; i < n; ++i) { if (list[static_cast<size_t>(i)].key == gearItem) { focus = 1000 + i; } } }
	gearSide = GearSide();
	const bool listed = wide || !seen;
	if (listed) { Roll_(0, 1000, n, shown, x1, kListTop, bw, pitch); }
	for (int i = listTop[0]; listed && i < n && i < listTop[0] + shown; ++i)
	{
		const Entry& e = list[static_cast<size_t>(i)];
		const bool go = Slab(1000 + i, x1, kListTop + pitch * static_cast<float>(i - listTop[0]), bw, 51.f, "", e.name, e.side, e.t, gearItem == e.key, false);
		if (go && gearItem == e.key) { act = gearMode == 0; gearMode = 0; }
		if ((go || (focus == 1000 + i && Steered())) && gearItem != e.key) { gearItem = e.key; }
	}
	if (n == 0)
	{
		static const char* const none[3] = {"No charms in the bag. Captains and patrol leaders carry them, and so do strongboxes, guardians and traders.", "No saddles in the bag. Captains and patrol leaders carry them, and so do strongboxes, guardians and traders.", "No pouches in the bag. Captains and patrol leaders carry them, and so do strongboxes, guardians and traders."};
		canvas.Para(x1, kListTop + 8.f, bw, 23.f, pick >= kGearSlots + kHands ? none[static_cast<int>(KindOf(PegAt(pick)))] : "Nothing yet.", kDim);
	}
	GearItem(g, x2, w - 90.f - x2, act);
	Hint(g.AtSmith() ? "Choose a thing again to put it on. A smith raises ranks for silver and salvage, and tiers for a seal and a trial." : "Choose a thing again to put it on. Ranks and tiers are raised at smiths and shrines.");
}

/** The right-hand side: one item, in up to three views. */
void Screens::GearItem(Game& g, float x, float pw, bool act)
{
	Wardrobe& k = g.prog.wardrobe;
	const float tx = x + 30.f, tw = pw - 60.f, bottom = 1000.f;
	Panel(x, kListTop, pw, bottom - kListTop, 0.75f);
	float y = kListTop + 18.f;
	const bool armor = pick < kGearSlots, weapon = !armor && pick < kGearSlots + kHands;
	const GearSlot part = static_cast<GearSlot>(std::clamp(pick, 0, kGearSlots - 1));
	const Peg peg = PegAt(pick);
	const Find* f = !armor && !weapon ? k.FindById(static_cast<uint32_t>(std::max(gearItem, 0))) : nullptr;
	if (gearItem < 0 || (!armor && !weapon && !f))
	{
		canvas.Para(tx, y, tw, 23.f, weapon ? "Each guardian leaves a weapon behind." : "Nothing chosen.", kDim);
		return;
	}
	const ArmorSet set = static_cast<ArmorSet>(armor ? gearItem : 0);
	const Weapon arm = static_cast<Weapon>(weapon ? gearItem : 0);
	const bool own = !armor || k.Owns(set, part);
	const Traits t = armor ? (own ? k.Of(set, part) : k.Fresh(set, part)) : weapon ? k.Of(arm) : f->traits;
	const int rank = armor ? std::max(0, static_cast<int>(k.rank[gearItem][pick])) : weapon ? k.edge[gearItem] : f->rank;
	const std::string name = (armor ? GetSet(set).piece[pick] : weapon ? GetWeapon(arm).name : f->Def().name) + Rank(rank);
	canvas.Text(tx, y, 38.f, Fit(name, tw, 38.f, Face::Title), kPaper, Align::Left, Face::Title); y += 52.f * canvas.textScale;
	Pips(tx + 7.f, y + 14.f * canvas.textScale, 7.f, t.rarity);
	const std::string sort = armor ? std::string(WeightName(GetSet(set).weight)) + (GetSet(set).weight == Weight::Light ? ", quiet" : GetSet(set).weight == Weight::Medium ? ", balanced" : ", steady and loud") : weapon ? GetArm(arm).family : f->Def().kind == FindKind::Charm ? "Charm" : f->Def().kind == FindKind::Saddle ? "Saddle" : "Pouch";
	const float rw = canvas.Text(tx + 70.f, y, 23.f, GetRarity(t.rarity).name, Tint(t.rarity), Align::Left, Face::Bold);
	if (weapon) { DrawArm(canvas, arm, tx + tw - 190.f, y - 8.f, 190.f, 44.f, kBronze); }
	canvas.Text(tx + 90.f + rw, y, 23.f, Fit(sort, tw - 90.f - rw - (weapon ? 200.f : 0.f), 23.f), kDim); y += 38.f * canvas.textScale;

	if (!own) { gearMode = 0; }
	const int modes = !own ? 0 : armor ? 3 : 2;
	static const char* const kMode[3] = {"About", "Smith", "Look"};
	const float mw = (tw - 24.f) / 3.f;
	for (int i = 0; i < modes; ++i) { if (Button(300 + i, tx + (mw + 12.f) * static_cast<float>(i), y, mw, 44.f, kMode[i], {}, gearMode == i)) { gearMode = i; } }
	if (modes) { y += 60.f; }
	if (gearMode >= std::max(modes, 1)) { gearMode = 0; }
	if (gearMode == 1) { GearSmith(g, tx, y, tw, bottom - 16.f); return; }
	if (gearMode == 2) { GearLook(g, tx, y, tw, bottom - 16.f); return; }

	const float foot = own ? bottom - 78.f : bottom - 16.f;
	if (armor) { canvas.Text(tx, y, 22.f, "Takes " + Share(Wardrobe::Guard(set, part, rank)) + " off every blow", kPaper); y += 34.f * canvas.textScale; }
	else if (weapon) { const Tally s = k.Sum(arm); canvas.Text(tx, y, 22.f, Fit("Light attack " + Some(First(GetWeapon(arm).light[0]) * s.damage) + ", heavy attack " + Some(First(GetWeapon(arm).heavy) * s.heavy), tw, 22.f), kPaper); y += 34.f * canvas.textScale; y += canvas.Para(tx, y, tw, 21.f, *SignNote(arm) ? SignNote(arm) : GetWeapon(arm).text, *SignNote(arm) ? kRed : kDim) + 6.f; }
	else { y += canvas.Para(tx, y, tw, 22.f, PerkLine(f->Def().base, f->Value()) + ".", kPaper) + 6.f; }
	y = PerkRows(tx, y + 4.f, tw, foot, t);
	if (t.rarity == Rarity::Common) { canvas.Text(tx, y, 21.f, "No perks yet. A smith can add the first.", kDim); y += 32.f * canvas.textScale; }
	if (armor && y + 100.f * canvas.textScale < foot)
	{
		const SetDef& d = GetSet(set);
		const int n = k.Count(set);
		y += 6.f;
		canvas.Text(tx, y, 25.f, d.name, kPaper, Align::Left, Face::Title); canvas.Text(tx + tw, y + 2.f, 20.f, Num(n) + " of " + Num(kGearSlots) + " worn", kDim, Align::Right);
		for (int i = 0; i < 4; ++i) { canvas.Box(tx + tw - 210.f * canvas.textScale + 20.f * static_cast<float>(i), y + 8.f, 14.f, 14.f, i < n ? kTeal : kSlate); }
		y += 34.f * canvas.textScale;
		canvas.Text(tx, y, 21.f, "2", n >= 2 ? kTeal : kFaint, Align::Left, Face::Bold); y += canvas.Para(tx + 30.f, y, tw - 30.f, 21.f, d.two, n >= 2 ? kPaper : kDim);
		canvas.Text(tx, y, 21.f, "4", n >= 4 ? kTeal : kFaint, Align::Left, Face::Bold); y += canvas.Para(tx + 30.f, y, tw - 30.f, 21.f, d.four, n >= 4 ? kPaper : kDim) + 6.f;
	}
	const std::string from = armor ? Source(g, set, part) : weapon ? Source(arm) : g.Whence(*f);
	if (!from.empty() && y + 28.f * canvas.textScale < foot) { canvas.Text(tx, y, 19.f, Fit(from, tw, 19.f), kFaint); y += 30.f * canvas.textScale; }
	if (!own && OldSchool(set)) { return; }
	if (!own) { y += canvas.Para(tx, y + 6.f, tw, 21.f, "The captain carries the key to the strongbox, and there is always a second one.", kDim); return; }

	// Try it on in a copy and count again.
	Wardrobe with = k;
	Weapon was = g.duel.hero.Current(), now = was;
	bool on = false;
	if (armor) { on = k.worn[pick] == gearItem; if (on) { with.Doff(part); } else { with.Wear(set, part); } }
	else if (weapon) { was = g.prog.Slot(pick - kGearSlots); on = was == arm; now = arm; }
	else { on = k.hung[static_cast<int>(peg)] == f->id; if (on) { with.hung[static_cast<int>(peg)] = 0; } else { with.HangUp(f->id, peg); } }
	if (!(weapon && on) && y + 60.f * canvas.textScale < foot)
	{
		y += 6.f;
		canvas.Text(tx, y, 21.f, weapon ? "In place of what you hold" : on ? "Without it" : "If you put it on", kBronze, Align::Left, Face::Bold); y += 30.f * canvas.textScale;
		Lines(tx, y, tw, foot - 4.f, k, with, was, now);
	}
	const float by = bottom - 66.f;
	const bool fight = g.duel.InFight(), rack = g.AtRack();
	const char* const why = fight ? "Not in a fight" : weapon && !rack ? "At a shrine" : "";
	const bool shut = fight || (weapon && !rack);
	if (weapon)
	{
		if (on) { Button(310, tx, by, tw, 50.f, "In your hands", {}, true); return; }
		if (Button(310, tx, by, tw, 50.f, pick == kGearSlots ? "Take it as your first weapon" : pick == kGearSlots + 1 ? "Take it as your second weapon" : "Take it as your ranged weapon", why, false, shut) || (act && !shut)) { g.Equip(pick - kGearSlots, arm); }
		return;
	}
	if (armor)
	{
		// What is worn can be out of sight: his face under a helmet, above all.
		const float half = (tw - 12.f) * 0.5f;
		const bool hid = k.look[pick] == Wardrobe::kOwnClothes;
		if (Button(310, tx, by, on ? half : tw, 50.f, on ? "Take it off" : "Wear it", why, false, shut) || (act && !shut)) { g.Wear(set, part, !on); return; }
		static const char* const kHide[kGearSlots][2] = {{"Hide the helmet", "Show the helmet"}, {"Hide them", "Show them"}, {"Hide them", "Show them"}, {"Hide it", "Show it"}};
		if (on && Button(311, tx + half + 12.f, by, half, 50.f, kHide[pick][hid ? 1 : 0], {}, hid)) { g.Pretend(part, hid ? -1 : Wardrobe::kOwnClothes); }
		return;
	}
	const uint32_t id = f->id;
	const bool locked = f->locked, busy = k.Hanging(id);
	const std::string worth = Num(g.SalvageYield(Wardrobe::Worth(*f))) + " salvage", price = g.AtSmith() ? worth : std::string("At a smith");
	if (Button(310, tx, by, mw, 50.f, on ? "Take it off" : "Wear it", {}, false, shut) || (act && !shut)) { g.HangUp(id, peg, !on); return; }
	if (Button(311, tx + mw + 12.f, by, mw, 50.f, locked ? "Unlock it" : "Lock it")) { g.Lock(id, !locked); return; }
	if (Button(312, tx + (mw + 12.f) * 2.f, by, mw, 50.f, "Break it up", canvas.Measure("Break it up", 25.f, Face::Bold) + canvas.Measure(price, 22.f) + 48.f < mw ? std::string_view(price) : std::string_view(), false, locked || busy || !g.AtSmith()))
	{
		ask = {"Break it up?", std::string(GetFind(f->def).name) + " is gone for good and leaves " + worth + ".", "Break it up", [&g, id] { g.Salvage(id); }};
		Fresh();
	}
}

void Screens::GearSmith(Game& g, float tx, float y, float tw, float end)
{
	Wardrobe& k = g.prog.wardrobe;
	const bool armor = pick < kGearSlots, weapon = !armor && pick < kGearSlots + kHands, smith = g.AtSmith();
	const GearSlot part = static_cast<GearSlot>(std::clamp(pick, 0, kGearSlots - 1));
	const ArmorSet set = static_cast<ArmorSet>(armor ? gearItem : 0);
	const Weapon arm = static_cast<Weapon>(weapon ? gearItem : 0);
	const uint32_t id = !armor && !weapon ? static_cast<uint32_t>(gearItem) : 0u;
	const Find* f = id ? k.FindById(id) : nullptr;
	const Weapon hand = weapon ? arm : g.duel.hero.Current();
	const int rank = armor ? k.rank[gearItem][pick] : weapon ? k.edge[gearItem] : f->rank;
	const ab::Home home = armor ? static_cast<ab::Home>(pick) : weapon ? HomeOf(arm) : HomeOf(f->Def().kind);
	const Traits t = armor ? k.Of(set, part) : weapon ? k.Of(arm) : f->traits;
	// Everything is compared as if it were worn, which is what a rank or a tier is bought for.
	Wardrobe base = k;
	if (armor) { base.Wear(set, part); } else if (f) { base.HangUp(id, PegAt(pick)); }

	canvas.Text(tx, y, 25.f, rank ? "Rank +" + Num(rank) : std::string("Rank"), kPaper, Align::Left, Face::Title);
	if (rank < kTopRank)
	{
		const Cost c = RankCost(rank + 1);
		float cx = tx + tw;
		const auto cost = [&](int need, int have, const char* what) { if (need) { cx -= canvas.Text(cx, y + 3.f, 21.f, Num(need) + what, have >= need ? kPaper : kRed, Align::Right, Face::Bold) + 22.f; } };
		cost(c.ingots, k.ingots, c.ingots > 1 ? " ingots" : " ingot"); cost(c.salvage, k.salvage, " salvage"); cost(c.silver, k.silver, " silver");
	}
	y += 36.f * canvas.textScale;
	for (int i = 0; i < kTopRank; ++i) { canvas.Box(tx + static_cast<float>(i) * (tw / 10.f), y, tw / 10.f - 6.f, i == 2 || i == 5 || i == 9 ? 14.f : 8.f, i < rank ? kBronze : kSlate); }
	y += 24.f;
	if (rank >= kTopRank) { canvas.Text(tx, y, 21.f, "It cannot be made better.", kDim); y += 40.f * canvas.textScale; }
	else
	{
		Wardrobe more = base;
		if (armor) { ++more.rank[gearItem][pick]; } else if (weapon) { ++more.edge[gearItem]; } else { ++more.FindById(id)->rank; }
		y = Lines(tx, y, tw, y + 84.f * canvas.textScale, base, more, hand, hand) + 6.f;
		const bool can = armor ? k.CanRaise(set, part) : weapon ? k.CanHone(arm) : k.CanRaise(*f);
		if (Button(320, tx, y, tw, 50.f, "Improve to +" + Num(rank + 1), smith ? (can ? "" : "Not enough") : "Find a smith", false, !smith || !can)) { if (armor) { g.Raise(set, part); } else if (weapon) { g.Hone(arm); } else { g.Raise(id); } return; }
		y += 62.f;
	}
	canvas.Box(tx, y + 4.f, tw, 1.5f, kBronze.Dim(0.4f)); y += 20.f;
	if (t.rarity >= Rarity::Legendary) { canvas.Text(tx, y, 22.f, "There is no tier above this one.", kDim); return; }
	const Rarity next = static_cast<Rarity>(static_cast<int>(t.rarity) + 1);
	canvas.Text(tx, y, 25.f, std::string("From ") + GetRarity(t.rarity).name + " to " + GetRarity(next).name, Tint(next), Align::Left, Face::Title); y += 38.f * canvas.textScale;
	const PerkPool& pool = GetPool(home);
	const int goal = DeedGoal(home, t);
	const bool proven = t.deed >= goal, sealed = k.seals > 0;
	const auto need = [&](bool done, const std::string& what, const std::string& side)
	{
		canvas.Ring(tx + 11.f, y + 13.f * canvas.textScale, 9.f, 2.5f, done ? kTeal : kFaint); if (done) { canvas.Disc(tx + 11.f, y + 13.f * canvas.textScale, 5.f, kTeal); }
		const float sw = canvas.Text(tx + tw, y, 21.f, side, done ? kTeal : kDim, Align::Right, Face::Bold);
		y += canvas.Para(tx + 32.f, y, tw - 50.f - sw, 21.f, what, done ? kPaper : kDim) + 4.f;
	};
	need(proven, pool.deed, Num(std::min<int>(t.deed, goal)) + " of " + Num(goal));
	canvas.Box(tx + 32.f, y, tw - 32.f, 6.f, kSlate); canvas.Box(tx + 32.f, y, (tw - 32.f) * Clamp01(static_cast<float>(t.deed) / static_cast<float>(std::max(goal, 1))), 6.f, proven ? kTeal : kBronze); y += 16.f;
	need(sealed, "A seal, from a fortress, a guardian or every second rematch", "You have " + Num(k.seals));
	y += 6.f;
	PerkKind o[2] = {PerkKind::None, PerkKind::None};
	const int n = armor ? k.Offers(set, part, o) : weapon ? k.Offers(arm, o) : k.Offers(*f, o);
	canvas.Text(tx, y, 21.f, n > 1 ? "Choose the perk it gains" : "It gains the effect it is known for", kBronze, Align::Left, Face::Bold); y += 32.f * canvas.textScale;
	for (int i = 0; i < n; ++i)
	{
		// Both choices are always there, even when large text leaves no room to describe them.
		y = std::min(y, end - 46.f - 52.f * static_cast<float>(n - 1 - i));
		const bool can = smith && sealed && proven;
		if (Button(330 + i, tx, y, tw, 46.f, std::string(GetRarity(next).name) + ": " + GetPerk(o[i]).name, can ? "" : !proven ? "Trial not done" : !sealed ? "No seal" : "Find a smith", false, !can)) { if (armor) { g.Promote(set, part, o[i]); } else if (weapon) { g.Promote(arm, o[i]); } else { g.Promote(id, o[i]); } return; }
		y += 50.f;
		const std::string line = PerkLine(o[i]) + ".";
		const float lh = 26.4f * canvas.textScale * static_cast<float>(canvas.Wrap(line, tw - 30.f, 20.f).size());
		if (y + lh + 52.f * static_cast<float>(n - 1 - i) <= end + 4.f) { y += canvas.Para(tx + 22.f, y, tw - 30.f, 20.f, line, kDim) + 8.f; }
	}
}

void Screens::GearLook(Game& g, float tx, float y, float tw, float end)
{
	Wardrobe& k = g.prog.wardrobe;
	const GearSlot part = static_cast<GearSlot>(std::clamp(pick, 0, kGearSlots - 1));
	y += canvas.Para(tx, y, tw, 21.f, "Whatever you wear here can look like any piece you own for the same place, or not show at all. Protection, perks and sets stay those of the piece you wear.", kDim) + 14.f;
	const float half = (tw - 14.f) * 0.5f;
	int n = 0;
	const auto cell = [&](int id, const std::string& name, bool on) { const float cx = tx + (half + 14.f) * static_cast<float>(n % 2), cy = y + 56.f * static_cast<float>(n / 2); ++n; return cy + 50.f <= end && Slab(id, cx, cy, half, 48.f, "", name, on ? "Shown" : "", Rarity::Count, on); };
	if (cell(340, "Its own look", k.look[pick] == -1)) { g.Pretend(part, -1); }
	if (cell(340 + kSets + 1, "His own clothes", k.look[pick] == Wardrobe::kOwnClothes)) { g.Pretend(part, Wardrobe::kOwnClothes); }
	for (int s = 0; s < kSets; ++s) { if (k.Owns(static_cast<ArmorSet>(s), part) && cell(341 + s, std::string("Like ") + GetSet(static_cast<ArmorSet>(s)).piece[pick], k.look[pick] == s)) { g.Pretend(part, s); } }
	y += 56.f * static_cast<float>((n + 1) / 2) + 10.f;
	if (k.worn[pick] < 0 && y + 30.f < end) { canvas.Text(tx, y, 21.f, "Nothing is worn here, so nothing shows.", kDim); }
}

// --- Stash ----------------------------------------------------------------------------------------------------------
void Screens::StashPage(Game& g)
{
	Wardrobe& k = g.prog.wardrobe;
	Head("Stash", "One stash, behind every shrine");
	const float all = w - 228.f, cw = std::min(470.f, all * 0.30f), x1 = 90.f + cw + 30.f, x2 = x1 + cw + 30.f;
	std::vector<const Find*> side[2];
	for (const Find& f : k.finds) { side[f.stashed ? 1 : 0].push_back(&f); }
	for (std::vector<const Find*>& s : side) { std::stable_sort(s.begin(), s.end(), [](const Find* a, const Find* b) { return a->Def().kind != b->Def().kind ? a->Def().kind < b->Def().kind : a->traits.rarity > b->traits.rarity; }); }
	const std::string title[2] = {"In the bag, " + Num(k.Carried()) + " of " + Num(k.BagRoom()), "At the shrines, " + Num(k.Stashed()) + " of " + Num(kStash)};
	const Find* look = nullptr;
	uint32_t move = 0;
	for (int s = 0; s < 2; ++s)
	{
		const float x = s ? x1 : 90.f, y = 196.f, pitch = 55.f;
		const int n = static_cast<int>(side[s].size()), shown = 13, id = s ? 2000 : 1000;
		canvas.Text(x, 152.f, 24.f, title[s], kBronze, Align::Left, Face::Bold);
		Roll_(s, id, n, shown, x, y, cw - 12.f, pitch);
		for (int i = listTop[s]; i < n && i < listTop[s] + shown; ++i)
		{
			const Find& f = *side[s][static_cast<size_t>(i)];
			const bool worn = k.Hanging(f.id);
			if (Slab(id + i, x, y + pitch * static_cast<float>(i - listTop[s]), cw - 12.f, 49.f, "", f.Def().name + Rank(f.rank), worn ? "Worn" : f.locked ? "Locked" : "", f.traits.rarity, false, worn)) { move = f.id; }
			if (focus == id + i) { look = &f; }
		}
		if (n == 0) { canvas.Para(x, y + 6.f, cw - 20.f, 22.f, s ? "Nothing is kept here yet. Whatever does not fit in the bag comes here by itself." : "The bag is empty.", kDim); }
	}
	const float pw = w - 90.f - x2;
	Panel(x2, 152.f, pw, 750.f, 0.75f);
	if (look)
	{
		float y = 172.f;
		const float tx = x2 + 24.f, tw = pw - 48.f;
		canvas.Text(tx, y, 34.f, Fit(look->Def().name + Rank(look->rank), tw, 34.f, Face::Title), kPaper, Align::Left, Face::Title); y += 48.f * canvas.textScale;
		Pips(tx + 7.f, y + 14.f * canvas.textScale, 7.f, look->traits.rarity); canvas.Text(tx + 70.f, y, 22.f, GetRarity(look->traits.rarity).name, Tint(look->traits.rarity), Align::Left, Face::Bold); y += 38.f * canvas.textScale;
		y += canvas.Para(tx, y, tw, 21.f, PerkLine(look->Def().base, look->Value()) + ".", kPaper) + 8.f;
		y = PerkRows(tx, y, tw, 800.f, look->traits) + 6.f;
		canvas.Para(tx, std::min(y, 830.f), tw, 20.f, k.Hanging(look->id) ? "Worn. Take it off on the gear page first." : look->stashed ? (k.Carried() < k.BagRoom() ? "Choose it to put it in the bag." : "The bag is full.") : "Choose it to leave it here.", kDim);
	}
	else { canvas.Para(x2 + 24.f, 176.f, pw - 48.f, 22.f, "Charms, saddles and pouches move between the bag and the shrines when you choose them.", kDim); }
	if (move) { const Find* f = k.FindById(move); if (!f || !g.Stash(move, !f->stashed)) { Sound("ui_back"); } }
	if (Button(1, 90.f, 940.f, 260.f, 56.f, "Back")) { Back(); return; }
	Hint("Up and down through a list, left and right between the two.");
}

// --- Trader ---------------------------------------------------------------------------------------------------------
void Screens::TradePage(Game& g)
{
	Wardrobe& k = g.prog.wardrobe;
	const Stall o = g.StallHere();
	const auto Leave = [&] { back = false; shots = false; g.LeaveStall(); talk = {}; Home(Page::None); wants.push_back({Want::Unpause, 0}); };
	if (!o.Open() || !g.Sells(o)) { Leave(); return; }
	Head(o.who, o.place.empty() ? std::string("On the road, ") + GetRegion(o.region).name : o.place);
	canvas.Text(90.f, 148.f, 23.f, Num(k.silver) + " silver     " + Num(k.salvage) + " salvage     " + Num(k.ingots) + (k.ingots == 1 ? " ingot" : " ingots"), kBronze, Align::Left, Face::Bold);
	canvas.Text(w - 90.f, 148.f, 23.f, "Bag " + Num(k.Carried()) + " of " + Num(k.BagRoom()), kDim, Align::Right);
	const float all = w - 180.f, left = all * 0.62f, right = all - left - 30.f;
	// What he has by the piece, and his ear. It lies above everything else, whoever he is.
	const std::vector<Bargain> goods = g.Offers(o);
	const bool cloth = o.Cloth(), shelf = g.Supplies(o) && (!cloth || shots);
	const int cols = cloth ? 4 : 2, lines = (static_cast<int>(goods.size()) + cols - 1) / cols;
	const float gw = (all - 12.f * static_cast<float>(cols - 1)) / static_cast<float>(cols), top = 198.f + 62.f * static_cast<float>(std::max(lines, 1));
	for (int i = 0; i < static_cast<int>(goods.size()); ++i)
	{
		const Bargain& b = goods[static_cast<size_t>(i)];
		// No price on what he has no room for: there it is not the silver that is missing.
		const std::string price = b.price > 0 && (b.can || k.silver < b.price) ? Num(b.price) + " silver" : std::string();
		const float room = gw - 60.f - canvas.Measure(price, 13.f);
		if (Button(30 + i, 90.f + (gw + 12.f) * static_cast<float>(i % cols), 192.f + 62.f * static_cast<float>(i / cols), gw, 54.f, canvas.Measure(b.text, 15.5f, Face::Bold) > room ? Fit(b.text, room, 15.5f, Face::Bold) : b.text, price, false, !b.can)) { g.Deal(o, i); return; }
	}
	const auto Foot = [&]
	{
		if (cloth && Button(2, 370.f, 946.f, 380.f, 56.f, shelf ? "Back to the cloth" : "Arrows, bolts and shot")) { shots = !shots; Fresh(); return; }
		if (!cloth && g.AtSmith() && Button(3, 370.f, 946.f, 380.f, 56.f, "Improve what you carry")) { Open(Page::Gear); return; }
		if (back && cloth && shelf) { back = false; shots = false; Fresh(); return; }
		if (Button(1, 90.f, 946.f, 260.f, 56.f, "Leave") || back) { Leave(); return; }
		// His last word stays on the page, so that an answer to haggling can be read.
		Hint(talk.b.empty() || talk.a != o.who ? std::string(shelf ? "Shrines give practice arrows, bolts, knives, stones and darts for nothing. Shot has to be bought or found." : cloth ? "Finds go to the bag, or to the shrines when the bag is full." : "Silver only.") : Fit(talk.a + ": " + talk.b, all, 22.f));
	};
	if (shelf) { Shelf(g, top + 8.f); }
	if (shelf || !cloth) { Foot(); return; }
	const std::vector<Ware> v = g.Wares(o);
	const float ch = (928.f - top - 20.f) / 3.f;
	for (int i = 0; i < static_cast<int>(v.size()); ++i)
	{
		const Ware& x = v[static_cast<size_t>(i)];
		const float y = top + (ch + 10.f) * static_cast<float>(i), tx = 90.f + 24.f, bw = std::min(330.f * canvas.textScale, left * 0.42f), tw = left - bw - 66.f;
		Panel(90.f, y, left, ch, 0.75f);
		canvas.Text(tx, y + 14.f, 28.f, Fit(GetFind(x.def).name, tw, 28.f, Face::Title), x.sold ? kFaint : kPaper, Align::Left, Face::Title);
		Pips(tx + 7.f, y + 14.f + 50.f * canvas.textScale, 6.f, x.rarity);
		const FindKind kind = GetFind(x.def).kind;
		canvas.Text(tx + 64.f, y + 14.f + 38.f * canvas.textScale, 20.f, std::string(GetRarity(x.rarity).name) + (kind == FindKind::Charm ? " charm" : kind == FindKind::Saddle ? " saddle" : " pouch"), Tint(x.rarity), Align::Left, Face::Bold);
		if (x.sold) { canvas.Text(tx, y + 14.f + 74.f * canvas.textScale, 20.f, "Sold", kFaint); }
		else
		{
			float ty = y + 14.f + 70.f * canvas.textScale;
			ty += canvas.Para(tx, ty, tw, 19.f, PerkLine(GetFind(x.def).base, GetFind(x.def).value) + ".", kPaper);
			for (const PerkKind p : x.traits.perk) { if (p != PerkKind::None && ty + 24.f * canvas.textScale < y + ch) { ty += canvas.Para(tx, ty, tw, 19.f, std::string(GetPerk(p).name) + ". " + PerkLine(p) + ".", kDim); } }
		}
		const bool dear = k.silver < x.price;
		if (Button(10 + i, 90.f + left - bw - 20.f, y + 20.f, bw, 56.f, x.sold ? "Sold" : "Buy for " + Num(x.price) + " silver", {}, false, x.sold || dear)) { g.Buy(o, i); return; }
		if (x.sold) { continue; }
		const float cx = 90.f + left - bw - 20.f;
		float cy = y + 82.f;
		if (dear) { canvas.Text(cx, cy, 19.f, "Not enough silver", kRed); cy += 25.f * canvas.textScale; }
		// Put on in a copy, in the free place if there is one.
		Wardrobe with = k;
		uint32_t id = 0;
		for (Find& q : with.finds) { if (!q.stashed && !with.Hanging(q.id)) { q.stashed = true; } }
		if (with.Gain(x.def, x.rarity, &id, &x.traits) != 1) { continue; }
		const Peg peg = kind == FindKind::Saddle ? Peg::Saddle : kind == FindKind::Pouch ? Peg::Pouch : k.hung[static_cast<int>(Peg::CharmLeft)] && !k.hung[static_cast<int>(Peg::CharmRight)] ? Peg::CharmRight : Peg::CharmLeft;
		const Find* now = k.FindById(k.hung[static_cast<int>(peg)]);
		if (!with.HangUp(id, peg)) { canvas.Text(cx, cy, 19.f, "No room to change it", kDim); continue; }
		canvas.Text(cx, cy, 19.f, Fit(now ? "Instead of " + (now->Def().name + Rank(now->rank)) : std::string("In an empty place"), bw, 19.f), kBronze, Align::Left, Face::Bold); cy += 25.f * canvas.textScale;
		Lines(cx, cy, bw, y + ch - 2.f, k, with, g.duel.hero.Current(), g.duel.hero.Current());
	}
	const float rx = 90.f + left + 30.f, tx = rx + 26.f, tw = right - 52.f;
	Panel(rx, top, right, ch * 3.f + 20.f, 0.75f);
	float y = top + 14.f;
	canvas.Text(tx, y, 32.f, "Work", kPaper, Align::Left, Face::Title); y += 50.f * canvas.textScale;
	const auto pay = [&](const Contract& c) { const Cost m = Game::Pay(c); y += canvas.Para(tx, y, tw, 22.f, "Pays " + Num(m.silver) + " silver, " + Num(m.salvage) + " salvage and " + Num(m.ingots) + (m.ingots == 1 ? " ingot." : " ingots."), kBronze) + 16.f; };
	if (k.contract.On())
	{
		const Contract& c = k.contract;
		std::string from = c.from.empty() ? "" : "From the road";
		for (const Outpost& q : g.world->outposts) { if (q.id == c.from) { from = "For " + q.name; } }
		y += canvas.Para(tx, y, tw, 24.f, Game::Describe(c) + ".", kPaper) + 8.f;
		canvas.Box(tx, y, tw, 8.f, kSlate); canvas.Box(tx, y, tw * Clamp01(static_cast<float>(c.have) / static_cast<float>(std::max(c.need, 1))), 8.f, c.Done() ? kTeal : kBronze); y += 18.f;
		canvas.Text(tx, y, 22.f, Num(c.have) + " of " + Num(c.need), c.Done() ? kTeal : kDim, Align::Left, Face::Bold); if (!from.empty()) { canvas.Text(tx + tw, y, 19.f, Fit(from, tw * 0.7f, 19.f), kFaint, Align::Right); } y += 36.f * canvas.textScale;
		pay(c);
		if (Button(20, tx, y, tw, 56.f, "Get paid", c.Done() ? "" : "Not done yet", false, !c.Done())) { g.PayWork(); return; }
		y += 66.f;
		if (!c.Done() && Button(21, tx, y, tw, 56.f, "Give it up")) { g.DropWork(); return; }
		y += 76.f;
		canvas.Para(tx, y, tw, 20.f, "Any trader pays for any trader's work. New goods come in when work is paid or a guardian falls.", kDim);
	}
	else
	{
		const Contract c = g.Work(o);
		y += canvas.Para(tx, y, tw, 24.f, Game::Describe(c) + ": " + Num(c.need) + ".", kPaper) + 8.f;
		pay(c);
		if (Button(20, tx, y, tw, 56.f, "Take this work")) { g.TakeWork(o); return; }
		y += 76.f;
		canvas.Para(tx, y, tw, 20.f, "One piece of work at a time. It counts wherever you do it, but not in a ring of flags.", kDim);
	}
	Foot();
}
} // namespace ab
