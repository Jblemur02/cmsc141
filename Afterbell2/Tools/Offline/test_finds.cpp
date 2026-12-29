// Rarity, promotion, the bag and the stash, traders and their work, patrol spoils, saves, and whether anything can be had for nothing.
#include "rig.h"
#include "ab/Json.h"
#include <cmath>
#include <cstring>
#include <map>
using namespace ab;

namespace
{
/** The letters of a name, whichever apostrophe it is written with. */
std::string Letters(const std::string& s) { std::string o; for (const char c : s) { if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) { o += c; } } return o; }
int Minor(const Traits& t) { return (t.perk[0] != PerkKind::None ? 1 : 0) + (t.perk[1] != PerkKind::None ? 1 : 0); }
bool Sound(const Traits& t, Home h)
{
	const int r = static_cast<int>(t.rarity);
	bool ok = t.Set() && Minor(t) == std::min(r, 2) && (t.perk[2] != PerkKind::None) == (r >= 3) && (t.legend != PerkKind::None) == (r >= 4);
	ok = ok && (t.perk[0] == PerkKind::None || t.perk[0] != t.perk[1]);
	for (int i = 0; i < 3; ++i) { ok = ok && (t.perk[i] == PerkKind::None || (Allowed(h, t.perk[i]) && GetPerk(t.perk[i]).tier == (i < 2 ? PerkTier::Minor : PerkTier::Major))); }
	return ok && (t.legend == PerkKind::None || GetPerk(t.legend).tier == PerkTier::Legend);
}
bool Same(const Traits& a, const Traits& b) { return a.rarity == b.rarity && a.perk[0] == b.perk[0] && a.perk[1] == b.perk[1] && a.perk[2] == b.perk[2] && a.legend == b.legend && a.deed == b.deed; }
bool Same(const Wardrobe& a, const Wardrobe& b)
{
	bool ok = a.silver == b.silver && a.salvage == b.salvage && a.ingots == b.ingots && a.seals == b.seals && a.seed == b.seed && a.nextFind == b.nextFind && a.claims == b.claims && a.bought == b.bought;
	ok = ok && a.hunts == b.hunts && a.rematches == b.rematches && a.contracts == b.contracts && a.turns == b.turns && a.finds.size() == b.finds.size();
	ok = ok && a.contract.job == b.contract.job && a.contract.need == b.contract.need && a.contract.have == b.contract.have && a.contract.from == b.contract.from;
	for (int s = 0; s < kSets; ++s) { for (int g = 0; g < kGearSlots; ++g) { ok = ok && a.rank[s][g] == b.rank[s][g] && Same(a.Of(static_cast<ArmorSet>(s), static_cast<GearSlot>(g)), b.Of(static_cast<ArmorSet>(s), static_cast<GearSlot>(g))); } }
	for (int g = 0; g < kGearSlots; ++g) { ok = ok && a.worn[g] == b.worn[g] && a.look[g] == b.look[g]; }
	for (int i = 0; i < kWeapons; ++i) { ok = ok && a.edge[i] == b.edge[i] && Same(a.Of(static_cast<Weapon>(i)), b.Of(static_cast<Weapon>(i))); }
	for (int h = 0; h < kPegs; ++h) { ok = ok && a.hung[h] == b.hung[h]; }
	for (size_t i = 0; ok && i < a.finds.size(); ++i) { const Find &x = a.finds[i], &y = b.finds[i]; ok = x.id == y.id && x.def == y.def && x.rank == y.rank && x.locked == y.locked && x.stashed == y.stashed && Same(x.traits, y.traits); }
	return ok;
}
struct Play : Rig
{
	Play() { g.NewGame(); g.SkipIntro(); Run(0.2f); d.ClearFoes(); }
	Wardrobe& W() { return g.prog.wardrobe; }
	void Put(const Vec3& to, float yaw = 0.f) { Teleport(to, yaw); for (int i = 0; i < 20; ++i) { Tick(); } }
	void Smith() { const Thing* s = world.FindThing("smith-oru"); Put(s->pos + Vec3(150.f, 0.f, 0.f)); d.ClearFoes(); }
	void Shrine() { g.atShrine = "test"; }
	int Weak(Foe kind = Foe::Watchman, float ahead = 150.f, int encounter = -1) { const int n = d.AddFoe(kind, d.hero.pos + YawDir(d.hero.yaw) * ahead, DirYaw(YawDir(d.hero.yaw) * -1.f), encounter); Fighter& f = *d.Find(n); f.cool = 99.f; f.aware = true; return n; }
	/** One cut that kills whoever stands in front. */
	void Fell(Foe kind = Foe::Watchman, bool chief = false, int encounter = -1)
	{
		d.hero.act = Act::Free; d.hero.combo = 0;
		const int n = Weak(kind, 150.f, encounter); Fighter& f = *d.Find(n); f.hp = 1.f; if (chief) { f.elite = true; }
		Pad p; p.light = true; Tick(p); Run(0.6f); d.ClearFoes(encounter);
	}
	bool Reload() { std::string err; return g.LoadGame(g.SaveText(), "", err); }
};

/** The catalog, the rolls and the offers. */
void Rarities()
{
	std::string err;
	const Json j = Json::Parse(ReadAll(AB_ROOT "/Content/Afterbell/Data/Afterbell-Weapons.json"), err);
	const std::vector<Json>& rows = j["weapons"].Items();
	CHECKM(rows.size() == 150 && kWeapons == 150, "%zu weapons in the catalog and %d in the table", rows.size(), kWeapons);
	int wrong = 0, tiers[kRarities] = {}, homes[kHomes] = {};
	std::map<std::string, Weapon> number;
	for (int i = 0; i < kWeapons; ++i) { number[GetArm(static_cast<Weapon>(i)).number] = static_cast<Weapon>(i); }
	for (const Json& w : rows)
	{
		const auto it = number.find(w["id"].S());
		const Weapon a = it == number.end() ? Weapon::Count : it->second;
		if (a == Weapon::Count || w["baseRarity"].S() != GetRarity(Wardrobe::Base(a)).name || Letters(w["name"].S()) != Letters(GetWeapon(a).name) || w["family"].S() != GetArm(a).family || HomeOf(w["family"].S()) != HomeOf(a)) { ++wrong; continue; }
		++tiers[static_cast<int>(Wardrobe::Base(a))]; ++homes[static_cast<int>(HomeOf(a))];
	}
	CHECKM(wrong == 0, "%d weapons differ from the catalog. Run Tools/Data/arms.py", wrong);
	for (int h = static_cast<int>(Home::Blades); h < kHomes; ++h) { CHECKM(homes[h] > 0, "no weapon belongs to %s", GetPool(static_cast<Home>(h)).name); }
	CHECK(tiers[0] > 0 && tiers[3] > 0);
	CHECKM(number.size() == static_cast<size_t>(kWeapons), "%zu catalog numbers", number.size());
	CHECK(HomeOf("") == Home::Count && HomeOf("no such thing") == Home::Count && HomeOf("sword") == Home::Count);
	// Marks and names tell the tiers apart without any color.
	for (int a = 0; a < kRarities; ++a) { for (int b = 0; b < a; ++b) { const RarityDef &x = GetRarity(static_cast<Rarity>(a)), &y = GetRarity(static_cast<Rarity>(b)); CHECK(x.pips > y.pips && std::strcmp(x.name, y.name) != 0 && std::strcmp(x.id, y.id) != 0); } }
	for (int h = 0; h < kHomes; ++h)
	{
		const Home home = static_cast<Home>(h);
		std::set<int> kinds;
		for (uint32_t seed = 1; seed <= 60; ++seed)
		{
			const uint32_t key = ItemKey("thing", seed * 77u);
			for (int r = 0; r < kRarities; ++r) { const Traits t = Roll(home, key, static_cast<Rarity>(r)); CHECKM(Sound(t, home) && Same(t, Roll(home, key, static_cast<Rarity>(r))), "%s, %s, seed %u", GetPool(home).name, GetRarity(static_cast<Rarity>(r)).name, seed); kinds.insert(static_cast<int>(t.perk[0])); }
			// From nothing to the top, always with two different things to choose from, none of them there already.
			Traits t = Roll(home, key, Rarity::Common);
			while (t.rarity < Rarity::Legendary)
			{
				PerkKind o[2] = {}, again[2] = {};
				const int n = Offer(home, key, t, o), m = Offer(home, key, t, again);
				const bool last = t.rarity == Rarity::Epic;
				CHECKM(n == (last ? 1 : 2) && m == n && o[0] == again[0] && (last || (o[0] != o[1] && o[1] == again[1])) && !t.Has(o[0]) && (last || !t.Has(o[1])) && Allowed(home, o[0]), "%s offers %d", GetPool(home).name, n);
				if (n == 0) { break; }
				const int next = static_cast<int>(t.rarity) + 1;
				t.rarity = static_cast<Rarity>(next);
				if (last) { t.legend = o[0]; } else { t.perk[next - 1] = o[seed % 2]; }
				CHECK(Sound(t, home));
			}
		}
		CHECKM(kinds.size() >= 3, "%s rolls only %zu perks", GetPool(home).name, kinds.size());
	}
	// Every named piece has a tier and a place it comes from, and another game rolls other perks.
	Wardrobe a, b; b.seed = 4242u;
	int other = 0;
	for (int s = 0; s < kSets; ++s) { for (int g = 0; g < kGearSlots; ++g) { const ArmorSet x = static_cast<ArmorSet>(s); const GearSlot y = static_cast<GearSlot>(g); CHECK(Sound(a.Of(x, y), static_cast<Home>(g)) && a.Of(x, y).rarity == Wardrobe::Base(y)); other += Same(a.Of(x, y), b.Of(x, y)) ? 0 : 1; } }
	CHECKM(other > 10, "only %d of 48 pieces differ in another game", other);
}

void Bags()
{
	Wardrobe w;
	uint32_t first = 0;
	CHECK(w.Gain(0, Rarity::Rare, &first) == 1 && first == 1);
	for (int i = 1; i < kBag; ++i) { CHECK(w.Gain(i % FindCount(), Rarity::Common) == 1); }
	uint32_t late = 0;
	CHECKM(w.Carried() == kBag && w.Gain(2, Rarity::Epic, &late) == 2 && w.FindById(late)->stashed && w.Stashed() == 1, "%d carried, %d at the shrines", w.Carried(), w.Stashed());
	CHECK(!w.Stash(late, false));                         // no room for it
	CHECK(!w.HangUp(late, Peg::CharmLeft));               // out of reach
	CHECK(w.Stash(first, true) && w.Stash(late, false) && w.Carried() == kBag);
	// Locks, worn things, and what a broken one leaves.
	CHECK(w.Lock(late, true) && !w.Salvage(late) && w.salvage == 0);
	const int worth = Wardrobe::Worth(*w.FindById(late));
	CHECK(w.Lock(late, false) && w.HangUp(late, Peg::CharmLeft) && !w.Salvage(late) && !w.Stash(late, true));
	w.TakeDown(Peg::CharmLeft);
	CHECK(w.Salvage(late) && w.salvage == worth && !w.FindById(late) && !w.Salvage(late) && w.salvage == worth);
	// Both ends full: it is broken up, never lost.
	while (w.Stashed() < kStash || w.Carried() < w.BagRoom()) { CHECK(w.Gain(1, Rarity::Common) > 0); }
	const int was = w.salvage;
	CHECKM(w.Gain(3, Rarity::Rare) == 0 && w.salvage == was + GetRarity(Rarity::Rare).salvage && static_cast<int>(w.finds.size()) == kBag + kStash, "%d salvage, %zu kept", w.salvage - was, w.finds.size());
	// No number is ever used twice, even after things are gone.
	std::set<uint32_t> ids; for (const Find& f : w.finds) { ids.insert(f.id); } CHECK(ids.size() == w.finds.size() && !ids.count(late));
	// A pack saddle makes room. Without it the newest go to the shrines, but not what is worn.
	Wardrobe p; uint32_t pack = 0; for (int i = 0; i < FindCount(); ++i) { if (GetFind(i).base == PerkKind::DeepBags) { p.Gain(i, Rarity::Common, &pack); } }
	CHECK(pack != 0 && p.HangUp(pack, Peg::Saddle) && p.BagRoom() == kBag + 4);
	while (p.Carried() < p.BagRoom()) { p.Gain(0, Rarity::Common); }
	const uint32_t newest = p.finds.back().id; CHECK(p.HangUp(newest, Peg::CharmRight));
	p.TakeDown(Peg::Saddle);
	CHECKM(p.Carried() == kBag && p.Stashed() == 4 && !p.FindById(newest)->stashed && !p.FindById(pack)->stashed, "%d carried and %d sent away", p.Carried(), p.Stashed());
	// Kinds go where they belong, and two of the same charm do not add up.
	Wardrobe c; uint32_t x = 0, y = 0, z = 0; c.Gain(0, Rarity::Common, &x); c.Gain(0, Rarity::Common, &y); c.Gain(1, Rarity::Common, &z);
	CHECK(!c.HangUp(x, Peg::Saddle) && !c.HangUp(x, Peg::Pouch) && c.HangUp(x, Peg::CharmLeft) && c.HangUp(y, Peg::CharmRight) && c.hung[0] == 0 && c.hung[1] == y);
	CHECK(c.HangUp(z, Peg::CharmLeft) && c.HangUp(z, Peg::CharmRight) && c.hung[0] == 0 && c.hung[1] == z);
	// The doors: stash only at a shrine, breaking and raising only at a smith.
	Play g; uint32_t n = 0; g.W().Gain(0, Rarity::Common, &n);
	g.W().silver = 999; g.W().salvage = 99; g.W().ingots = 9;
	CHECK(!g.g.Stash(n, true) && !g.g.Salvage(n) && !g.g.Raise(n));
	g.Shrine();
	CHECK(g.g.Stash(n, true) && g.W().FindById(n)->stashed && g.g.Stash(n, false) && g.g.Raise(n) && g.W().FindById(n)->rank == 1);
	const float one = GetFind(0).value; CHECK(g.g.HangUp(n, Peg::CharmLeft, true)); CHECKM(std::fabs(g.g.Perk(GetFind(0).base) - one * 1.03f) < 0.0001f, "rank 1 gives %.4f", g.g.Perk(GetFind(0).base));
}

/** A plain charm, a hood and a blade, each taken as far as it goes, with the trial done in play. */
void Climbing()
{
	// No rank of any find is paid for and brings nothing.
	for (int i = 0; i < FindCount(); ++i)
	{
		Wardrobe w; uint32_t id = 0; w.Gain(i, Rarity::Common, &id);
		w.HangUp(id, GetFind(i).kind == FindKind::Saddle ? Peg::Saddle : GetFind(i).kind == FindKind::Pouch ? Peg::Pouch : Peg::CharmLeft);
		for (int q = 0; q < kTopRank; ++q)
		{
			const float was = w.Perk(GetFind(i).base); const int room = w.BagRoom();
			w.silver = 9999; w.salvage = 999; w.ingots = 99; CHECK(w.Raise(id));
			CHECKM(w.Perk(GetFind(i).base) > was + GetFind(i).value * 0.029f && (GetFind(i).base != PerkKind::DeepBags || w.BagRoom() == room + 1), "%s +%d", GetFind(i).id, q + 1);
		}
	}
	Play r;
	r.Smith();
	CHECK(r.g.AtSmith());
	Wardrobe& w = r.W();
	uint32_t id = 0;
	w.Gain(0, Rarity::Common, &id);
	w.Gain(0, Rarity::Common);
	w.Lock(id, true);
	w.silver = 9999; w.salvage = 999; w.ingots = 99;
	CHECK(r.g.Raise(id) && r.g.Raise(id) && r.g.HangUp(id, Peg::CharmLeft, true));
	PerkKind o[2];
	CHECK(w.Offers(*w.FindById(id), o) == 2 && !r.g.Promote(id, o[0]));                  // no seal, no trial
	w.seals = 1; CHECK(!r.g.Promote(id, o[0]));                                         // no trial
	int asked[kRarities] = {};
	while (w.FindById(id)->traits.rarity < Rarity::Legendary)
	{
		const int tier = static_cast<int>(w.FindById(id)->traits.rarity), goal = DeedGoal(Home::Charm, w.FindById(id)->traits);
		w.seals = 0;
		int casts = 0;
		while (w.FindById(id)->traits.deed < goal && casts < 200)
		{
			r.d.ClearFoes(); r.Weak(Foe::Watchman, 300.f); r.d.foes.back().hp = 5000.f;
			for (float& c : r.d.hero.elementCool) { c = 0.f; }
			r.d.hero.act = Act::Free;
			Pad p; p.cast = true; r.Tick(p); r.Run(0.3f); ++casts;
		}
		asked[tier] = casts;
		Find before = *w.FindById(id);
		const int n = w.Offers(before, o);
		CHECK(n >= 1 && !r.g.Promote(id, o[0]));                                         // the trial alone is not enough
		w.seals = 2;
		CHECK(!r.g.Promote(id, before.traits.perk[0] == PerkKind::None ? PerkKind::Flow : before.traits.perk[0]) && w.seals == 2);  // only what is offered
		CHECK(r.g.Promote(id, o[n - 1]));
		const Find& f = *w.FindById(id);
		CHECKM(w.seals == 1 && static_cast<int>(f.traits.rarity) == tier + 1 && f.rank == 2 && f.locked && w.Hanging(id) && f.traits.deed == 0 && f.traits.Has(o[n - 1]) && Sound(f.traits, Home::Charm), "to %s", GetRarity(f.traits.rarity).name);
		for (int k = 0; k < 3; ++k) { CHECK(before.traits.perk[k] == PerkKind::None || f.traits.perk[k] == before.traits.perk[k]); }
		CHECK(r.g.Perk(o[n - 1]) > 0.f);
		const Traits now = f.traits;
		CHECK(r.Reload() && Same(w.FindById(id)->traits, now)); r.Smith();
	}
	CHECKM(asked[0] < asked[1] && asked[1] < asked[2] && asked[2] < asked[3], "casts asked: %d %d %d %d", asked[0], asked[1], asked[2], asked[3]);
	w.seals = 5; w.FindById(id)->traits.deed = 9999; CHECK(!r.g.Promote(id, PerkKind::RainInHand) && w.seals == 5);
	CHECK(!w.CanPromote(w.FindById(id)->traits, Home::Charm));

	// The hood counts leaders, and its last step is its own.
	w.Grant(ArmorSet::NightHeron, GearSlot::Head); w.Wear(ArmorSet::NightHeron, GearSlot::Head);
	w.rank[0][0] = 4; w.look[0] = -1;
	int fights = 0;
	while (w.Of(ArmorSet::NightHeron, GearSlot::Head).rarity < Rarity::Legendary && fights < 80)
	{
		const Traits t = w.Of(ArmorSet::NightHeron, GearSlot::Head);
		if (t.deed < DeedGoal(Home::Head, t)) { r.Fell(Foe::Watchman, true); ++fights; continue; }
		w.Offers(ArmorSet::NightHeron, GearSlot::Head, o);
		r.Smith();                                                                      // the fights have carried her away
		w.seals = 1; const bool did = r.g.Promote(ArmorSet::NightHeron, GearSlot::Head, o[0]);
		CHECKM(did, "at tier %d, smith %d", static_cast<int>(t.rarity), r.g.AtSmith()); if (!did) { break; }
	}
	CHECKM(w.Of(ArmorSet::NightHeron, GearSlot::Head).legend == PerkKind::LastTrail && w.rank[0][0] == 4 && fights > 15, "after %d leaders: %s", fights, GetPerk(w.Of(ArmorSet::NightHeron, GearSlot::Head).legend).name);
	// Leaders fall to the blade too, so the blade has come along. Ordinary foes count for it, not for the hood.
	const int deed = w.Of(Weapon::Refrain).deed;
	CHECKM(deed == DeedGoal(HomeOf(Weapon::Refrain), w.Of(Weapon::Refrain)), "the blade has counted %d", deed);
	const int edge = w.edge[0];
	CHECK(w.Offers(Weapon::Refrain, o) >= 1); w.seals = 1; CHECK(r.g.Promote(Weapon::Refrain, o[0]) && w.edge[0] == edge && w.Of(Weapon::Refrain).deed == 0);
	r.Fell(); CHECK(w.Of(Weapon::Refrain).deed == 1);
	CHECK(!r.g.Promote(Weapon::TollGlaive, PerkKind::LongReach));                       // not hers

	// The other trials, each by doing it.
	for (int g = 1; g < kGearSlots; ++g) { w.Grant(ArmorSet::Kilnplate, static_cast<GearSlot>(g)); w.Wear(ArmorSet::Kilnplate, static_cast<GearSlot>(g)); }
	const auto Deed = [&w](GearSlot g) { return static_cast<int>(w.Of(ArmorSet::Kilnplate, g).deed); };
	const int n = r.Weak(); r.d.Find(n)->hp = 5000.f;
	const auto Blow = [&r, n](float parry, float slip, bool guard) { Strike s; s.damage = 1.f; s.guard = 1.f; r.d.hero.act = guard ? Act::Guard : Act::Free; r.d.hero.parryT = parry; r.d.hero.invuln = slip; r.d.Hit(s, r.d.Find(n)->pos, r.d.Find(n)); r.Tick(); };
	Blow(0.1f, 0.f, true); CHECKM(Deed(GearSlot::Bracers) == 1 && Deed(GearSlot::Boots) == 0 && Deed(GearSlot::Chest) == 0, "a parry: %d %d %d", Deed(GearSlot::Bracers), Deed(GearSlot::Boots), Deed(GearSlot::Chest));
	Blow(0.f, 0.f, true); CHECKM(Deed(GearSlot::Bracers) == 1 && Deed(GearSlot::Chest) == 1, "a block: %d %d", Deed(GearSlot::Bracers), Deed(GearSlot::Chest));
	Blow(0.f, 0.2f, false); CHECKM(Deed(GearSlot::Boots) == 1 && Deed(GearSlot::Chest) == 1, "a slip: %d %d", Deed(GearSlot::Boots), Deed(GearSlot::Chest));
	r.d.ClearFoes();
	uint32_t saddle = 0, pouch = 0;
	for (int i = 0; i < FindCount(); ++i) { if (!saddle && GetFind(i).kind == FindKind::Saddle) { w.Gain(i, Rarity::Common, &saddle); } if (!pouch && GetFind(i).kind == FindKind::Pouch) { w.Gain(i, Rarity::Common, &pouch); } }
	CHECK(!r.g.HangUp(saddle, Peg::Saddle, true)); for (int i = 0; i < 900 && r.d.InFight(); ++i) { r.Tick(); }   // not in the middle of a fight
	CHECK(r.g.HangUp(saddle, Peg::Saddle, true) && r.g.HangUp(pouch, Peg::Pouch, true));
	r.d.hero.hp = 30.f; r.d.hero.heals = 2; r.d.hero.act = Act::Free; { Pad p; p.heal = true; r.Tick(p); } r.Run(1.f);
	CHECKM(w.FindById(pouch)->traits.deed == 1, "a dose counts %d", w.FindById(pouch)->traits.deed);
	r.Put(OnLand(300.f, 100.f), 90.f); r.d.ClearFoes();
	Pad m; m.mount = true; r.Tick(m); for (int i = 0; i < 260 && r.g.steed.state != Ride::Waiting; ++i) { r.Tick(); }
	for (int i = 0; i < 400 && !r.g.steed.Near(r.g.stride.pos); ++i) { Pad q; q.move = Norm(Flat(r.g.steed.pos - r.g.stride.pos)); r.Tick(q); }
	r.Tick(m); r.Run(0.8f); CHECK(r.g.Riding());
	const Vec3 from = r.g.stride.pos; float way = 0.f; Vec3 last = from;
	for (int i = 0; i < 300; ++i) { Pad p; p.sprint = true; p.move = YawDir(r.g.stride.yaw); r.Tick(p); way += Dist2D(last, r.g.stride.pos); last = r.g.stride.pos; }
	CHECKM(std::fabs(static_cast<float>(w.FindById(saddle)->traits.deed) - way / 100.f) < 14.f && way > 3000.f, "%.0f m ridden, %d counted", way / 100.f, w.FindById(saddle)->traits.deed);
}

void Saving()
{
	Play r;
	Wardrobe& w = r.W();
	r.g.prog.AwardBoss(static_cast<Boss>(0));
	w.seed = 777u; w.silver = 321; w.salvage = 45; w.ingots = 6; w.seals = 3;
	for (int i = 0; i < 31; ++i) { w.Gain(i % FindCount(), static_cast<Rarity>(i % kRarities)); }
	w.Lock(w.finds[2].id, true); w.finds[3].rank = 7; w.finds[5].traits.deed = 4;
	uint32_t charm = 0; for (const Find& f : w.finds) { if (f.Def().kind == FindKind::Charm && !charm) { charm = f.id; } } w.HangUp(charm, Peg::CharmRight);
	w.Grant(ArmorSet::FaultIron, GearSlot::Chest); w.Grant(ArmorSet::HighSilk, GearSlot::Chest); w.Pretend(GearSlot::Chest, static_cast<int>(ArmorSet::HighSilk));
	w.claims = {"boss-x", "chest-y"}; w.bought = {"market-1"}; w.hunts = 11; w.rematches = 3; w.contracts = 5; w.turns = 8;
	w.contract.job = Job::Parries; w.contract.need = 12; w.contract.have = 7; w.contract.from = "lantern-quay";
	std::string err;
	const std::string text = r.g.SaveText();
	Play q;
	Progress p; SkillBook book; book.Bind(&q.g.graph);
	CHECKM(DecodeSave(text, p, book, err), "%s", err.c_str());
	w.arms[0] = w.Of(Weapon::Refrain);
	CHECK(Same(w, p.wardrobe));
	CHECK(EncodeSave(p, book) == text);

	const auto Wrap = [](const std::string& body, int version) { char h[64]; std::snprintf(h, sizeof(h), "AFTERBELL-SAVE %d %08x\n", version, Checksum(body)); return h + body; };
	// A save from before rarity: same pieces, base tiers, and what was already earned is paid out once.
	{
		const std::string body = R"({"level":9,"bosses":7,"introSeen":true,"slots":["refrain","toll_glaive"],"gear":{"night-heron":[3,-1,-1,-1]},"worn":["night-heron","","",""],"edges":{"refrain":2},"silver":50,"salvage":6,"ingots":1,"looted":[")" + r.world.outposts[0].id + R"("]})";
		Play o; CHECKM(o.g.LoadGame(Wrap(body, 3), "", err), "%s", err.c_str());
		const Wardrobe& v = o.W();
		CHECKM(v.Owns(ArmorSet::NightHeron, GearSlot::Head) && v.Of(ArmorSet::NightHeron, GearSlot::Head).rarity == Rarity::Uncommon && v.Of(Weapon::Refrain).rarity == Wardrobe::Base(Weapon::Refrain) && v.silver == 50, "%s", "an older save keeps what it had");
		CHECKM(v.seals == 3 && v.finds.size() == 4 && v.claims.size() == 4, "%d seals, %zu finds, %zu claims for three guardians and a strongbox", v.seals, v.finds.size(), v.claims.size());
		CHECK(o.Said(NoteKind::Toast, "Kept for you") == 0); o.Tick(); CHECK(o.Said(NoteKind::Toast, "Kept for you") == 1);
		const std::string again = o.g.SaveText();
		CHECK(o.g.LoadGame(again, "", err) && o.W().seals == 3 && o.W().finds.size() == 4 && o.g.SaveText() == again);
	}
	{ Play o; CHECK(o.g.LoadGame(Wrap(R"({"level":1})", 1), "", err) && o.W().finds.empty() && o.W().seals == 0 && o.W().Of(Weapon::Refrain).Set()); }
	// Damage: sums that do not match are refused, and a readable file full of nonsense is put right.
	std::string flip = text; flip[text.size() / 2] = static_cast<char>(flip[text.size() / 2] ^ 1);
	CHECK(DecodeBest(flip, text, p, book, err) == 1 && Same(w, p.wardrobe));
	{
		const std::string body = R"({"level":1,"seals":-5,"gearSeed":"x","hunts":-9,"silver":-1,"nextFind":2,"look":["kilnplate",7,"night-heron","?"],"hung":[5,5,3,99],"claims":["../x",3,"boss-ok"],"contract":{"job":"murder","need":1,"have":1,"from":"x"},
			"armorTraits":{"night-heron":[{"rarity":"legendary"}]},"weaponTraits":{"refrain":{"rarity":"epic","perks":["pierce","nonsense","keen-light"]},"toll_glaive":{"rarity":"legendary"}},
			"finds":[{"id":5,"kind":"ash-bead","rank":99,"rarity":"rare","perks":["pierce","pierce"]},{"id":5,"kind":"ash-bead"},{"id":3,"kind":"herb-pouch","rarity":"divine","deed":-4},{"id":0,"kind":"ash-bead"},{"id":-7,"kind":"ash-bead"},{"id":8,"kind":"moon"},{"id":9,"kind":"ash-bead","stashed":true,"rarity":"legendary"},17,"x"]})";
		CHECKM(DecodeSave(Wrap(body, 4), p, book, err), "%s", err.c_str());
		const Wardrobe& v = p.wardrobe;
		CHECKM(v.finds.size() == 3 && v.nextFind == 10 && v.seals == 0 && v.hunts == 0 && v.silver >= 0 && !v.contract.On() && v.claims.size() == 1, "%zu finds, next %u, %d seals, %d hunts, %d silver, contract %d, %zu claims", v.finds.size(), v.nextFind, v.seals, v.hunts, v.silver, v.contract.On(), v.claims.size());
		for (const Find& f : v.finds) { CHECKM(Sound(f.traits, HomeOf(f.Def().kind)) && f.rank >= 0 && f.rank <= kTopRank, "find %u is %s", f.id, f.traits.Set() ? GetRarity(f.traits.rarity).name : "nothing"); }
		CHECKM(v.hung[0] == 5 && v.hung[1] == 0 && v.hung[2] == 0 && v.hung[3] == 0, "worn: %u %u %u %u", v.hung[0], v.hung[1], v.hung[2], v.hung[3]);
		CHECK(v.look[0] == -1 && v.look[2] == -1 && !v.Owns(ArmorSet::NightHeron, GearSlot::Head) && !v.armor[0][0].Set());
		CHECK(Sound(v.Of(Weapon::Refrain), HomeOf(Weapon::Refrain)) && !v.arms[1].Set());
	}
	// Thousands of finds in a file do not become thousands in the bag.
	{ std::string many = R"({"level":1,"finds":[)"; for (int i = 1; i < 3000; ++i) { many += (i > 1 ? "," : "") + std::string(R"({"id":)") + std::to_string(i) + R"(,"kind":"ash-bead"})"; } many += "]}"; CHECK(DecodeSave(Wrap(many, 4), p, book, err)); CHECKM(p.wardrobe.Carried() <= kBag && p.wardrobe.Stashed() <= kStash && p.wardrobe.finds.size() > 100, "%d carried, %d away", p.wardrobe.Carried(), p.wardrobe.Stashed()); }
	// Any single byte of the gear part changed, with the sum made good again, must neither crash nor grant a broken item.
	Rng dice(9);
	const std::string body = text.substr(text.find('\n') + 1);
	int read = 0;
	for (int k = 0; k < 400; ++k)
	{
		std::string b = body; b[static_cast<size_t>(dice.I(static_cast<int>(b.size())))] = static_cast<char>(32 + dice.I(95));
		if (!DecodeSave(Wrap(b, 4), p, book, err)) { continue; }
		++read;
		bool ok = p.wardrobe.Carried() <= p.wardrobe.BagRoom() && p.wardrobe.Stashed() <= kStash;
		for (const Find& f : p.wardrobe.finds) { ok = ok && Sound(f.traits, HomeOf(f.Def().kind)); }
		for (int s = 0; s < kSets; ++s) { for (int g = 0; g < kGearSlots; ++g) { ok = ok && Sound(p.wardrobe.Of(static_cast<ArmorSet>(s), static_cast<GearSlot>(g)), static_cast<Home>(g)); } }
		if (!ok) { CHECKM(ok, "broken after change %d", k); }
	}
	CHECKM(read > 100, "%d of 400 changed files could still be read", read);
}

/** Strongboxes, guardians and leaders give what they give once, whatever is reloaded. */
void Sources()
{
	Play r;
	const Outpost* fort = nullptr; for (const Outpost& o : r.world.outposts) { if (o.size == Camp::Fortress && !fort) { fort = &o; } }
	CHECK(fort != nullptr); if (!fort) { return; }
	r.d.invincible = true;
	r.g.prog.freed.insert(fort->id);
	const std::string before = r.g.SaveText();
	std::string err;
	CHECK(r.g.LoadGame(before, "", err));
	const auto Open = [&r, fort] { r.Put(fort->chest, fort->chestYaw + 180.f); r.d.ClearFoes(); return r.Press(Verb::Open); };
	CHECK(Open());
	CHECKM(r.W().seals == 1 && r.W().finds.size() == 1 && r.W().finds[0].traits.rarity >= Rarity::Uncommon, "%d seals and %zu finds from a fortress", r.W().seals, r.W().finds.size());
	const Find got = r.W().finds[0];
	CHECK(!Open());
	CHECK(r.Reload() && r.W().seals == 1 && r.W().finds.size() == 1 && !Open() && r.W().finds.size() == 1);
	CHECKM(r.g.Whence(r.W().finds[0]) == "Strongbox of " + fort->name, "from '%s'", r.g.Whence(r.W().finds[0]).c_str());
	// Going back to before it was opened gives the very same thing, not another roll.
	CHECK(r.g.LoadGame(before, "", err) && r.W().finds.empty() && Open() && r.W().finds.size() == 1 && r.W().finds[0].def == got.def && Same(r.W().finds[0].traits, got.traits));

	// A guardian: once in full, then a seal for every second rematch.
	Play b;
	const auto Win = [&b](int which, bool again) { b.d.events.push_back({Ev::BossDown, b.g.stride.pos, {}, which, again ? 1 : 0, 0.f, ""}); b.Tick(); };
	Win(0, false);
	CHECKM(b.W().seals == 1 && b.W().finds.size() == 1 && b.W().finds[0].traits.rarity >= Rarity::Rare, "%d seals, %zu finds", b.W().seals, b.W().finds.size());
	CHECKM(b.g.Whence(b.W().finds[0]) == std::string("Left behind by ") + GetBoss(static_cast<Boss>(0)).name, "from '%s'", b.g.Whence(b.W().finds[0]).c_str());
	const int silver = b.W().silver, salvage = b.W().salvage, ingots = b.W().ingots;
	Win(0, true); CHECKM(b.W().seals == 1 && b.W().silver == silver + 150 && b.W().salvage > salvage && b.W().ingots == ingots + 1, "a rematch: %d seals, %d silver", b.W().seals, b.W().silver - silver);
	CHECK(b.Reload()); Win(0, true); CHECKM(b.W().seals == 2, "%d seals after two rematches", b.W().seals);
	for (int i = 0; i < 8; ++i) { Win(0, true); }
	CHECKM(b.W().seals == 6 && b.W().finds.size() < 6, "%d seals and %zu finds after ten rematches", b.W().seals, b.W().finds.size());
	CHECK(b.W().claims.size() == 1);

	// Leaders: every fourth has something, and the count is not lost or doubled by a save.
	Play c; c.Put(OnLand(300.f, 100.f), 90.f); c.d.ClearFoes();
	std::vector<Find> first;
	for (int k = 0; k < 2; ++k)
	{
		Play x; x.Put(OnLand(300.f, 100.f), 90.f); x.d.ClearFoes();
		for (int i = 1; i <= 12; ++i) { x.Fell(Foe::Watchman, true, kCamps + 900); CHECKM(static_cast<int>(x.W().finds.size()) == i / 4, "%zu finds after %d leaders", x.W().finds.size(), i); if (k == 1) { CHECK(x.Reload()); x.Put(OnLand(300.f, 100.f), 90.f); x.d.ClearFoes(); } }
		for (int i = 0; i < 6; ++i) { x.Fell(); } CHECK(x.W().finds.size() == 3 && x.W().hunts == 12);
		if (k == 0) { first = x.W().finds; } else { for (size_t i = 0; i < first.size(); ++i) { CHECK(first[i].def == x.W().finds[i].def && Same(first[i].traits, x.W().finds[i].traits)); } }
	}
	// And a full bag sends the fifth of them to the shrines, with a word about it.
	Play f; f.Put(OnLand(300.f, 100.f), 90.f); f.d.ClearFoes(); while (f.W().Carried() < kBag) { f.W().Gain(0, Rarity::Common); }
	for (int i = 0; i < 4; ++i) { f.Fell(Foe::Watchman, true, kCamps + 900); }
	CHECK(f.g.Whence(f.W().finds.back()) == "Taken from a captain or a patrol leader" && f.g.Whence(f.W().finds.front()).empty());
	CHECKM(f.W().Stashed() == 1 && f.Said(NoteKind::Reward, "waits at the shrines") == 1, "%d at the shrines", f.W().Stashed());
}

void Traders()
{
	Play r;
	const Outpost& o = r.world.outposts[0];
	r.d.invincible = true;
	const std::string who = "freed-" + o.id + "-trader";
	r.g.prog.freed.insert(o.id);
	CHECK(r.Reload());
	CHECKM(r.Touch(who, Verb::Talk), "nobody to talk to: %s", r.g.prompt.text.c_str());
	CHECKM(r.g.atTrader == o.id && r.g.TraderHere() == &o, "the stall of %s is open", r.g.atTrader.c_str());
	Wardrobe& w = r.W();
	const std::vector<Ware> v = r.g.Wares(o), again = r.g.Wares(o);
	CHECK(v.size() == 3 && again.size() == 3);
	// One free outpost in the region takes a twentieth off, here as on the road.
	for (size_t i = 0; i < v.size(); ++i) { CHECK(v[i].def == again[i].def && v[i].rarity == again[i].rarity && v[i].price == static_cast<int>(static_cast<float>(GetRarity(v[i].rarity).price) * 0.95f + 0.5f) && v[i].price > 0 && v[i].rarity < Rarity::Legendary && !v[i].sold); }
	w.silver = v[0].price - 1;
	CHECK(!r.g.Buy(o, 0) && w.finds.empty() && w.silver == v[0].price - 1);
	w.silver = v[0].price + 5;
	CHECK(r.g.Buy(o, 0) && w.silver == 5 && w.finds.size() == 1 && w.finds[0].def == v[0].def && w.finds[0].traits.rarity == v[0].rarity);
	w.silver = 9999; CHECK(!r.g.Buy(o, 0) && !r.g.Buy(o, 3) && !r.g.Buy(o, -1) && w.silver == 9999);
	CHECK(r.Reload() && r.g.Wares(o)[0].sold && !r.g.Wares(o)[1].sold);
	CHECK(r.Touch(who, Verb::Talk));
	const std::string stock = r.g.Wares(o)[0].id + std::to_string(r.g.Wares(o)[0].def) + std::to_string(r.g.Wares(o)[1].def) + std::to_string(r.g.Wares(o)[2].def);
	// Work: one piece at a time, counted in play, paid once, by hand, and then the stock is new.
	const Contract c = r.g.Work(o);
	CHECK(c.On() && !c.Done() && r.g.TakeWork(o) && !r.g.TakeWork(o) && !r.g.PayWork());
	CHECK(r.g.DropWork() && !w.contract.On() && w.silver == 9999 && !r.g.DropWork());
	int kinds = 0; std::set<int> seen;
	for (int i = 0; i < 40; ++i) { w.contracts = i; const Contract k = r.g.Work(o); seen.insert(static_cast<int>(k.job)); const Cost pay = Game::Pay(k); CHECK(pay.silver >= 150 && pay.silver <= 300 && pay.ingots == 1 && !Game::Describe(k).empty()); }
	kinds = static_cast<int>(seen.size()); CHECKM(kinds == static_cast<int>(Job::Count), "%d kinds of work", kinds);
	w.contract = {Job::Parries, 3, 0, o.id};
	const int silver = w.silver, turns = w.turns;
	const Vec3 stall = r.g.stride.pos;
	r.d.invincible = false;
	for (int i = 0; i < 4; ++i) { r.d.hero.act = Act::Guard; r.d.hero.parryT = 0.1f; r.d.hero.invuln = 0.f; Strike s; s.damage = 1.f; const int n = r.Weak(); r.d.Hit(s, r.d.Find(n)->pos, r.d.Find(n)); r.Tick(); r.d.ClearFoes(); }
	r.d.invincible = true;
	CHECKM(w.contract.Done() && w.contract.have == 3, "%d of %d parries", w.contract.have, w.contract.need);
	CHECK(r.Reload() && r.W().contract.Done());
	r.Put(OnLand(300.f, 100.f)); CHECK(!r.g.PayWork());                    // nobody there to pay
	r.Put(stall); r.Touch(who, Verb::Talk);
	CHECKM(r.g.PayWork() && w.silver == silver + Game::Pay({Job::Parries, 3, 3, o.id}).silver && !r.g.PayWork() && w.turns == turns + 1 && w.bought.empty(), "%d silver paid", w.silver - silver);
	const std::vector<Ware> fresh = r.g.Wares(o);
	CHECKM(!fresh[0].sold && fresh[0].id + std::to_string(fresh[0].def) + std::to_string(fresh[1].def) + std::to_string(fresh[2].def) != stock, "%s", "the cloth has been laid out anew");
	// No room anywhere: nothing is sold.
	while (w.Stashed() < kStash || w.Carried() < w.BagRoom()) { w.Gain(1, Rarity::Common); }
	w.silver = 999; CHECK(!r.g.Buy(o, 0) && w.silver == 999);
	r.g.prog.freed.clear(); r.Tick(); CHECK(!r.g.TraderHere() && r.g.Wares(o).size() == 3 && !r.g.Buy(o, 0));
}

void Patrols()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro();
	Wardrobe& w = r.g.prog.wardrobe;
	r.d.invincible = true;
	r.Teleport(OnLand(0.f, 58.f), 0.f); r.Run(0.3f);
	const auto Theirs = [&r] { std::vector<int> v; for (const Fighter& f : r.d.foes) { if (f.encounter >= 0 && f.encounter < kCamps && f.Alive() && r.world.encounters[static_cast<size_t>(f.encounter)].id == "market-watch") { v.push_back(f.id); } } return v; };
	std::vector<int> men = Theirs();
	CHECKM(men.size() == 3, "%zu in the market", men.size()); if (men.size() < 3) { return; }
	int chiefs = 0, last = -1;
	for (const int id : men) { const Fighter* f = r.d.Find(id); if (f->title) { ++chiefs; CHECK(std::strcmp(f->title, "Patrol leader") == 0); } else { last = id; } }
	CHECKM(chiefs == 1, "%d leaders", chiefs);
	const int silver = w.silver, salvage = w.salvage;
	for (const int id : men) { Fighter* f = r.d.Find(id); f->aware = true; f->cool = 99.f; if (id != last) { f->hp = 0.f; f->act = Act::Dead; f->t = 0.f; } }
	const Vec3 from = r.d.Find(last)->pos;
	float far = 0.f; bool ran = false;
	for (int i = 0; i < 900 && r.d.Find(last) && r.d.Find(last)->Alive(); ++i) { r.Tick(); if (const Fighter* f = r.d.Find(last)) { ran = ran || f->errand; far = std::max(far, Dist2D(f->pos, from)); } }
	CHECKM(ran && far > 1200.f, "the last man runs %.0f cm", far);
	// Struck on the way, he turns round. Down he goes, and the road pays.
	Fighter* f = r.d.Find(last);
	if (f && f->Alive()) { Strike s; f->hp = 0.f; f->act = Act::Dead; f->t = 0.f; }
	r.Run(0.3f);
	CHECKM(w.silver > silver + 20 && w.salvage > salvage && r.Said(NoteKind::Toast, "The road is clear") == 1, "%d silver, %d salvage", w.silver - silver, w.salvage - salvage);
	const int paid = w.silver; r.Run(3.f); CHECK(w.silver == paid);
	// A foe who is hit while running fights again.
	Rig k; k.g.NewGame(); k.g.SkipIntro(); k.d.invincible = true; k.Teleport(OnLand(0.f, 58.f), 0.f); k.Run(0.3f);
	int runner = -1; for (const Fighter& x : k.d.foes) { if (x.encounter >= 0 && x.encounter < kCamps && k.world.encounters[static_cast<size_t>(x.encounter)].id == "market-watch" && !x.title && !x.elite) { runner = x.id; } }
	for (Fighter& x : k.d.foes) { x.aware = true; x.cool = 99.f; if (x.id != runner && x.encounter == k.d.Find(runner)->encounter) { x.hp = 0.f; x.act = Act::Dead; x.t = 0.f; } }
	for (int i = 0; i < 120 && !k.d.Find(runner)->errand; ++i) { k.Tick(); }
	CHECK(k.d.Find(runner)->errand);
	const Fighter* q = k.d.Find(runner); k.g.stride.pos = q->pos + YawDir(q->yaw) * 120.f; k.walk.s = k.g.stride; k.d.hero.pos = k.g.stride.pos; k.d.Find(runner)->hp = k.d.Find(runner)->maxHp = 500.f; k.g.stride.yaw = q->yaw + 180.f; k.d.hero.yaw = q->yaw + 180.f;
	Pad p; p.light = true; k.Tick(p); k.Run(0.5f);
	CHECKM(!k.d.Find(runner)->errand && k.d.Find(runner)->hp < 500.f, "%s", "struck from the front he stays");
}

/** Nothing for nothing. */
void Loops()
{
	// Bought and broken up again, any tier loses, and nothing at all buys silver.
	for (int r = 0; r < kRarities; ++r) { const RarityDef& d = GetRarity(static_cast<Rarity>(r)); CHECKM(d.price == 0 || d.price > d.salvage * 20, "%s costs %d and breaks into %d", d.name, d.price, d.salvage); }
	CHECK(GetRarity(Rarity::Legendary).price == 0);
	// Raised and broken up: less comes back than went in.
	{ Wardrobe w; uint32_t id = 0; w.Gain(0, Rarity::Common, &id); w.silver = 99999; w.salvage = 9999; w.ingots = 999; const int was = w.salvage + 0; while (w.Raise(id)) {} const int spent = was - w.salvage; const int back = Wardrobe::Worth(*w.FindById(id)); CHECKM(back < spent && w.FindById(id)->rank == kTopRank, "%d spent, %d back", spent, back); w.Salvage(id); CHECK(w.salvage < was); }
	// Every action there is, a few thousand times in any order, without a single fight: silver and seals only go down, and salvage only comes out of things.
	Play r;
	const Outpost& o = r.world.outposts[0];
	r.g.prog.freed.insert(o.id); CHECK(r.Reload()); r.d.invincible = true;
	CHECK(r.Touch("freed-" + o.id + "-trader", Verb::Talk));
	r.d.ClearFoes(); r.Shrine();
	Wardrobe& w = r.W();
	w.silver = 3000; w.salvage = 60; w.ingots = 8; w.seals = 4;
	for (int i = 0; i < 6; ++i) { w.Gain(i, Rarity::Common); }
	Rng dice(77);
	int silver = w.silver, seals = w.seals, ingots = w.ingots, rises = 0, moves = 0;
	for (int i = 0; i < 6000; ++i)
	{
		const uint32_t id = w.finds.empty() ? 0u : w.finds[static_cast<size_t>(dice.I(static_cast<int>(w.finds.size())))].id;
		PerkKind offer[2] = {PerkKind::None, PerkKind::None}; if (id) { w.Offers(*w.FindById(id), offer); }
		bool did = false;
		const int deed = dice.I(14), had = w.salvage, worth = id ? Wardrobe::Worth(*w.FindById(id)) : 0;
		switch (deed)
		{
		case 0: did = r.g.Buy(o, dice.I(4)); break;
		case 1: did = r.g.Salvage(id); break;
		case 2: did = r.g.Raise(id); break;
		case 3: did = r.g.Promote(id, offer[dice.I(2)]); break;
		case 4: did = r.g.HangUp(id, static_cast<Peg>(dice.I(kPegs)), dice.P(0.7f)); break;
		case 5: did = r.g.Stash(id, dice.P(0.5f)); break;
		case 6: did = r.g.Lock(id, dice.P(0.3f)); break;
		case 7: did = r.g.TakeWork(o); break;
		case 8: did = r.g.DropWork(); break;
		case 9: did = r.g.PayWork(); break;
		case 10: did = r.g.Hone(Weapon::Refrain); break;
		case 11: if (dice.P(0.03f)) { CHECK(r.Reload()); CHECK(r.Touch("freed-" + o.id + "-trader", Verb::Talk)); r.d.ClearFoes(); r.Shrine(); did = true; } break;
		case 12: r.g.Wear(ArmorSet::NightHeron, GearSlot::Head, dice.P(0.5f)); break;
		default: PerkKind arm[2]; w.Offers(Weapon::Refrain, arm); did = r.g.Promote(Weapon::Refrain, arm[0]); break;
		}
		moves += did ? 1 : 0;
		rises += w.silver > silver || w.seals > seals || w.ingots > ingots ? 1 : 0;
		rises += w.salvage > had && !(deed == 1 && did && w.salvage == had + worth) ? 1 : 0; // only a thing broken up leaves salvage
		silver = w.silver; seals = w.seals; ingots = w.ingots;
	}
	CHECKM(rises == 0 && moves > 300 && w.seals == 4, "%d gains out of nothing in %d deeds", rises, moves);
	// The ring of flags teaches and pays nothing, and a practice post is no foe.
	Play t; t.Put(OnLand(300.f, 100.f), 90.f); t.d.ClearFoes();
	t.g.trial.id = "ring"; const int had = t.W().silver;
	t.d.events.push_back({Ev::Kill, t.g.stride.pos, {}, t.Weak(), 0, 40.f, ""}); t.d.foes.back().elite = true; t.g.prog.wardrobe.contract = {Job::Elites, 3, 0, "x"};
	t.d.events.push_back({Ev::Parry, t.g.stride.pos, {}, 1, 0, 0.f, ""});
	const int deed = t.W().Of(Weapon::Refrain).deed;
	t.g.trial.limit = 99.f; t.Tick();
	CHECKM(t.W().silver == had && t.W().contract.have == 0 && t.W().Of(Weapon::Refrain).deed == deed && t.W().hunts == 0, "%d silver, %d counted", t.W().silver - had, t.W().contract.have);
	Play u; u.Put(OnLand(300.f, 100.f), 90.f); u.d.ClearFoes(); uint32_t charm = 0; u.W().Gain(0, Rarity::Common, &charm); u.W().HangUp(charm, Peg::CharmLeft);
	const int post = u.Weak(Foe::Dummy, 300.f); (void)post; for (int i = 0; i < 3; ++i) { u.d.hero.elementCool[0] = 0.f; Pad p; p.cast = true; u.Tick(p); u.Run(0.3f); }
	CHECKM(u.W().FindById(charm)->traits.deed == 0, "a post counted %d times", u.W().FindById(charm)->traits.deed);
}
/** What only goes wrong at an edge: two new games, everything full, a blow after death, and trials nobody passed. */
void Edges()
{
	// Every new game rolls for itself, the same seed always rolls the same, and no seed is bent by a save.
	{
		Rig a, b; a.g.NewGame(11u); b.g.NewGame(12u);
		int other = 0;
		for (int s = 0; s < kSets; ++s) { for (int g = 0; g < kGearSlots; ++g) { other += Same(a.g.prog.wardrobe.Of(static_cast<ArmorSet>(s), static_cast<GearSlot>(g)), b.g.prog.wardrobe.Of(static_cast<ArmorSet>(s), static_cast<GearSlot>(g))) ? 0 : 1; } }
		CHECKM(other > 10, "only %d of 48 pieces differ between two new games", other);
		b.g.NewGame(11u); CHECK(Same(a.g.prog.wardrobe, b.g.prog.wardrobe));
		b.g.NewGame(); CHECK(b.g.prog.wardrobe.seed == Wardrobe().seed);
		std::string err;
		for (const uint32_t seed : {1u, 0x3FFFFFFEu, 0x3FFFFFFFu, 0x40000000u, 0x7FFFFFFFu, 0x80000001u, 0xFFFFFFFFu}) { a.g.NewGame(seed); const uint32_t was = a.g.prog.wardrobe.seed; CHECKM(was != 0 && a.g.LoadGame(a.g.SaveText(), "", err) && a.g.prog.wardrobe.seed == was, "%u became %u", was, a.g.prog.wardrobe.seed); }
	}
	// A pack saddle, and not one place left anywhere. A save keeps all of it, and the saddle stays until there is room.
	{
		Play r; Wardrobe& w = r.W();
		uint32_t pack = 0, plain = 0;
		for (int i = 0; i < FindCount(); ++i) { if (GetFind(i).base == PerkKind::DeepBags) { w.Gain(i, Rarity::Common, &pack); } else if (GetFind(i).kind == FindKind::Saddle && !plain) { w.Gain(i, Rarity::Common, &plain); } }
		w.FindById(pack)->rank = kTopRank; CHECK(w.HangUp(pack, Peg::Saddle));
		while (w.Carried() < w.BagRoom() || w.Stashed() < kStash) { w.Gain(1, Rarity::Common); }
		const size_t all = w.finds.size();
		CHECK(all == static_cast<size_t>(w.BagRoom() + kStash) && w.BagRoom() > kBag + kTopRank);
		CHECKM(r.Reload() && w.finds.size() == all && w.Hanging(pack), "%zu of %zu are left after a load", w.finds.size(), all);
		CHECK(!r.g.HangUp(pack, Peg::Saddle, false) && !r.g.HangUp(plain, Peg::Saddle, true) && w.hung[2] == pack && w.finds.size() == all && w.Stashed() == kStash);
		r.Tick(); CHECKM(r.Said(NoteKind::Denied, "No room") == 2, "she is told %d times", r.Said(NoteKind::Denied, "No room"));
		while (w.finds.size() > static_cast<size_t>(kBag + kStash)) { size_t i = 0; while (w.finds[i].id == pack || w.finds[i].id == plain) { ++i; } CHECK(w.Salvage(w.finds[i].id)); }
		CHECK(r.g.HangUp(plain, Peg::Saddle, true) && w.hung[2] == plain && w.Carried() == kBag && w.Stashed() == kStash && r.Reload() && w.finds.size() == static_cast<size_t>(kBag + kStash));
	}
	// She falls, and then something she set going kills. That gives back nothing.
	{
		Play r; r.Put(OnLand(300.f, 100.f), 90.f); r.d.ClearFoes();
		Traits t; t.rarity = Rarity::Epic; t.perk[2] = PerkKind::KillHeal; r.W().arms[0] = t;
		const int n = r.Weak(); r.d.Find(n)->hp = 1.f;
		r.d.hero.hp = 0.f; r.d.hero.act = Act::Dead;
		Later l; l.t = 0.05f; l.hero = true; l.target = n; l.pos = r.d.hero.pos; l.serial = 99999; l.strike.shape = Shape::Disc; l.strike.reach = 400.f; l.strike.damage = 50.f;
		r.d.later.push_back(l); r.Run(0.3f);
		CHECKM(!(r.d.Find(n) && r.d.Find(n)->Alive()) && r.d.hero.hp <= 0.f, "dead with %.0f health", r.d.hero.hp);
	}
	// A burst of fire that falls short has touched nobody.
	{
		uint32_t bead = 0;
		Play r; r.Put(OnLand(300.f, 100.f), 0.f); r.d.ClearFoes(); r.W().Gain(0, Rarity::Common, &bead); r.W().HangUp(bead, Peg::CharmLeft);
		r.W().contract = {Job::Elements, 12, 0, "x"}; r.g.prog.element = r.d.hero.element = Element::Fire;
		for (const float ahead : {560.f, 250.f})
		{
			r.d.ClearFoes(); r.Run(0.5f); r.d.hero.elementCool[static_cast<int>(Element::Fire)] = 0.f;
			const int n = r.d.AddFoe(Foe::Watchman, r.d.hero.pos + YawDir(r.g.lens.yaw) * ahead, r.g.lens.yaw + 180.f, -1); Fighter& f = *r.d.Find(n); f.cool = 99.f; f.hp = f.maxHp = 5000.f;
			Pad p; p.cast = true; r.Tick(p); r.Run(0.1f);
			const bool hurt = r.d.Find(n)->hp < 5000.f; const int want = hurt ? 1 : 0;
			CHECKM(hurt == (ahead < 400.f) && r.W().FindById(bead)->traits.deed == want && r.W().contract.have == want, "at %.0f cm: hurt %d, the charm counts %d, the work %d", ahead, hurt, r.W().FindById(bead)->traits.deed, r.W().contract.have);
		}
	}
	// A dose that heals nothing is only a sip. A pouch on the shelf gives no dose when a smith improves it, and one that is worn gives one.
	{
		Play r; Wardrobe& w = r.W(); uint32_t pouch = 0;
		for (int i = 0; i < FindCount() && !pouch; ++i) { if (GetFind(i).kind == FindKind::Pouch) { w.Gain(i, Rarity::Rare, &pouch); } }
		CHECK(r.g.HangUp(pouch, Peg::Pouch, true));
		const auto Sip = [&r](float hp) { r.d.hero.act = Act::Free; r.d.hero.heals = 2; r.d.hero.hp = hp; Pad p; p.heal = true; r.Tick(p); r.Run(1.4f); };
		Sip(r.d.hero.MaxHp(r.g.book)); CHECKM(w.FindById(pouch)->traits.deed == 0 && r.d.hero.heals == 1, "a sip at full health counts %d", w.FindById(pouch)->traits.deed);
		Sip(40.f); CHECK(w.FindById(pouch)->traits.deed == 1);
		r.Shrine();
		for (const bool worn : {false, true})
		{
			// The offer depends on the pouch, so a new one until a fifth dose is on the table.
			uint32_t id = 0; PerkKind o[2] = {};
			for (int k = 0; k < 60; ++k) { if (id) { w.Salvage(id); } w.Gain(w.FindById(pouch)->def, Rarity::Rare, &id); w.Offers(*w.FindById(id), o); if (o[0] == PerkKind::FifthDose || o[1] == PerkKind::FifthDose) { break; } }
			w.seals = 1; w.FindById(id)->traits.deed = static_cast<uint16_t>(DeedGoal(Home::Pouch, w.FindById(id)->traits));
			if (worn) { CHECK(r.g.HangUp(id, Peg::Pouch, true)); }
			r.d.hero.heals = 1; r.g.atShrine = "test"; CHECK(r.g.Promote(id, PerkKind::FifthDose));
			CHECKM(r.d.hero.heals == (worn ? 2 : 1), "%s: %d doses", worn ? "worn" : "in the bag", r.d.hero.heals);
		}
	}
	// All weapons of a kind are proven by one blow. One note says so.
	{
		Play r; for (int b = 0; b < kBosses; ++b) { r.g.prog.AwardBoss(static_cast<Boss>(b)); }
		r.g.prog.arms.set();                       // every weapon of the arsenal, and one kind of them is proven
		r.Put(OnLand(300.f, 100.f), 90.f); r.d.ClearFoes();
		const Home h = HomeOf(Weapon::TollGlaive); int many = 0;
		for (int i = 0; i < kWeapons; ++i) { const Weapon a = static_cast<Weapon>(i); if (HomeOf(a) != h) { continue; } ++many; r.W().arms[i] = r.W().Of(a); r.W().arms[i].deed = static_cast<uint16_t>(DeedGoal(h, r.W().arms[i]) - 1); }
		const int n = r.Weak(); r.d.hero.slots[0] = Weapon::TollGlaive; r.d.hero.active = 0; r.said.clear();
		r.d.events.push_back({Ev::Kill, r.g.stride.pos, {}, n, 0, 40.f, ""}); r.Tick();
		int said = 0; for (const Note& q : r.said) { said += q.b.find("smith") != std::string::npos ? 1 : 0; }
		bool done = true; for (int i = 0; i < kWeapons; ++i) { const Weapon a = static_cast<Weapon>(i); if (HomeOf(a) == h) { done = done && r.W().Of(a).deed == DeedGoal(h, r.W().Of(a)); } }
		CHECKM(many > 2 && done && said == 1, "%d weapons, %d notes", many, said);
	}
	// The hood reads the flight of a patrol, not the way of a sentry to his bell, and nothing of it outlives a load.
	{
		Play r; r.d.invincible = true; r.Put(OnLand(300.f, 100.f), 90.f); r.d.ClearFoes();
		Wardrobe& w = r.W(); w.Grant(ArmorSet::NightHeron, GearSlot::Head); w.Wear(ArmorSet::NightHeron, GearSlot::Head);
		Traits t; t.rarity = Rarity::Legendary; t.legend = PerkKind::LastTrail; w.armor[0][0] = t;
		const auto Marks = [&r](int encounter, Role role) { r.d.ClearFoes(); Fighter& f = *r.d.Find(r.Weak(Foe::Watchman, 600.f, encounter)); f.errand = true; f.role = role; f.goal = f.pos + Vec3(3000.f, 0.f, 0.f); r.Run(1.5f); return r.g.prints.size(); };
		const size_t sentry = Marks(kCamps + 900, Role::Watch), man = Marks(0, Role::None);
		CHECKM(sentry == 0 && man > 0, "%zu marks behind a sentry, %zu behind a runaway", sentry, man);
		r.g.roaming = false;     // the hood also shows the tracks of the groups that walk by
		CHECK(r.Reload()); r.Run(0.6f); CHECKM(r.g.prints.empty(), "%zu marks from before the load", r.g.prints.size());
	}
	// Blows taken in a ring of flags prove no coat.
	{
		Play r; Wardrobe& w = r.W(); w.Grant(ArmorSet::Kilnplate, GearSlot::Chest); w.Wear(ArmorSet::Kilnplate, GearSlot::Chest);
		for (const bool ring : {true, false}) { r.g.trial = Trial(); if (ring) { r.g.trial.id = "ring"; r.g.trial.limit = 99.f; } ++r.d.blocks; ++r.d.castHits; r.Tick(); CHECKM(w.Of(ArmorSet::Kilnplate, GearSlot::Chest).deed == (ring ? 0 : 1), "%s: %d", ring ? "in the ring" : "outside", w.Of(ArmorSet::Kilnplate, GearSlot::Chest).deed); }
	}
}
} // namespace

int main(int argc, char** argv)
{
	const auto On = [&](const char* n) { return argc < 2 || !std::strcmp(argv[1], n); };
	if (On("rarities")) { Rarities(); }
	if (On("bags")) { Bags(); }
	if (On("climbing")) { Climbing(); }
	if (On("saving")) { Saving(); }
	if (On("sources")) { Sources(); }
	if (On("traders")) { Traders(); }
	if (On("patrols")) { Patrols(); }
	if (On("loops")) { Loops(); }
	if (On("edges")) { Edges(); }
	return Done("finds");
}
