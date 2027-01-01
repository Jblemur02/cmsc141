#include "ab/Gear.h"

// Perks, promotion, and the charms, saddles and pouches that are found on the road.
namespace ab
{
const char* PegName(Peg h) { static const char* t[kPegs] = {"Left charm", "Right charm", "Saddle", "Pouch"}; return t[static_cast<int>(h)]; }

uint32_t Wardrobe::KeyOf(ArmorSet s, GearSlot g) const { return ItemKey(GetSet(s).piece[static_cast<int>(g)], seed); }
uint32_t Wardrobe::KeyOf(Weapon w) const { return ItemKey(GetArm(w).number, seed); }
uint32_t Wardrobe::KeyOf(const Find& f) const { return ItemKey(f.Def().id, seed ^ (f.id * 40503u)); }

Traits Wardrobe::Of(ArmorSet s, GearSlot g) const
{
	const Traits& t = armor[static_cast<int>(s)][static_cast<int>(g)];
	return t.Set() ? t : Roll(static_cast<Home>(g), KeyOf(s, g), Base(g), Named(s, g));
}
Traits Wardrobe::Of(Weapon w) const
{
	const Traits& t = arms[static_cast<int>(w)];
	return t.Set() ? t : Roll(HomeOf(w), KeyOf(w), Base(w));
}

float Wardrobe::Perk(PerkKind k, Weapon hand) const
{
	const float each = GetPerk(k).value;
	float v = 0.f;
	for (int g = 0; g < kGearSlots; ++g) { if (worn[g] >= 0 && Of(static_cast<ArmorSet>(worn[g]), static_cast<GearSlot>(g)).Has(k)) { v += each; } }
	for (const uint32_t id : hung)
	{
		const Find* f = id ? FindById(id) : nullptr;
		if (!f) { continue; }
		if (f->traits.Has(k)) { v += each; }
		if (f->Def().base == k) { v += f->Value(); }
	}
	if (hand < Weapon::Count && Of(hand).Has(k)) { v += each; }
	return v;
}

// --- Promotion -------------------------------------------------------------------------------------------------------
bool Wardrobe::Take(Traits& t, Home h, uint32_t key, PerkKind pick, PerkKind named)
{
	if (!CanPromote(t, h)) { return false; }
	PerkKind out[2];
	const int n = Offer(h, key, t, out, named);
	if (n == 0 || (pick != out[0] && (n < 2 || pick != out[1]))) { return false; }
	--seals;
	t.rarity = static_cast<Rarity>(static_cast<int>(t.rarity) + 1);
	if (t.rarity == Rarity::Legendary) { t.legend = pick; }
	else { t.perk[static_cast<int>(t.rarity) - 1] = pick; }
	t.deed = 0;
	return true;
}
bool Wardrobe::Promote(ArmorSet s, GearSlot g, PerkKind pick)
{
	if (!Owns(s, g)) { return false; }
	Traits t = Of(s, g);
	if (!Take(t, static_cast<Home>(g), KeyOf(s, g), pick, Named(s, g))) { return false; }
	armor[static_cast<int>(s)][static_cast<int>(g)] = t;
	return true;
}
bool Wardrobe::Promote(Weapon w, PerkKind pick)
{
	Traits t = Of(w);
	if (!Take(t, HomeOf(w), KeyOf(w), pick, PerkKind::None)) { return false; }
	arms[static_cast<int>(w)] = t;
	return true;
}
bool Wardrobe::Promote(uint32_t id, PerkKind pick)
{
	Find* f = FindById(id);
	if (!f || !Take(f->traits, HomeOf(f->Def().kind), KeyOf(*f), pick, PerkKind::None)) { return false; }
	Overflow();
	return true;
}

// --- Finds -----------------------------------------------------------------------------------------------------------
const Find* Wardrobe::FindById(uint32_t id) const { for (const Find& f : finds) { if (f.id == id && id != 0) { return &f; } } return nullptr; }
int Wardrobe::Carried() const { int n = 0; for (const Find& f : finds) { n += f.stashed ? 0 : 1; } return n; }

int Wardrobe::Worth(const Find& f)
{
	int spent = 0;
	for (int r = 1; r <= f.rank; ++r) { spent += RankCost(r).salvage; }
	return GetRarity(f.traits.rarity).salvage + spent / 2;
}
int Wardrobe::Gain(int def, Rarity r, uint32_t* id, const Traits* as)
{
	Find f;
	f.id = nextFind++;
	f.def = static_cast<uint8_t>(std::clamp(def, 0, FindCount() - 1));
	f.traits = as ? *as : Roll(HomeOf(f.Def().kind), KeyOf(f), r);
	if (id) { *id = f.id; }
	const bool full = Carried() >= BagRoom();
	if (full && Stashed() >= kStash) { salvage = std::min(salvage + Worth(f), 99999); return 0; }
	f.stashed = full;
	finds.push_back(f);
	return full ? 2 : 1;
}
bool Wardrobe::HangUp(uint32_t id, Peg where)
{
	Find* f = FindById(id);
	if (!f || f->stashed || f->Def().kind != KindOf(where)) { return false; }
	uint32_t was[kPegs];
	std::copy(hung, hung + kPegs, was);
	// Two of the same charm do not add up. One find cannot hang in two places either.
	for (int h = 0; h < kPegs; ++h) { if (hung[h] == id) { hung[h] = 0; } }
	if (f->Def().kind == FindKind::Charm)
	{
		const int other = where == Peg::CharmLeft ? static_cast<int>(Peg::CharmRight) : static_cast<int>(Peg::CharmLeft);
		const Find* o = FindById(hung[other]);
		if (o && o->def == f->def) { hung[other] = 0; }
	}
	hung[static_cast<int>(where)] = id;
	if (!Fits()) { std::copy(was, was + kPegs, hung); return false; }
	Overflow();
	return true;
}
bool Wardrobe::TakeDown(Peg h)
{
	const uint32_t was = hung[static_cast<int>(h)];
	hung[static_cast<int>(h)] = 0;
	if (!Fits()) { hung[static_cast<int>(h)] = was; return false; }
	Overflow();
	return true;
}
bool Wardrobe::Lock(uint32_t id, bool on) { Find* f = FindById(id); if (!f) { return false; } f->locked = on; return true; }
bool Wardrobe::Salvage(uint32_t id)
{
	const Find* f = FindById(id);
	if (!f || f->locked || Hanging(id)) { return false; }
	salvage = std::min(salvage + Worth(*f), 99999);
	finds.erase(finds.begin() + (f - finds.data()));
	return true;
}
bool Wardrobe::Stash(uint32_t id, bool away)
{
	Find* f = FindById(id);
	if (!f || f->stashed == away || (away && (Hanging(id) || Stashed() >= kStash)) || (!away && Carried() >= BagRoom())) { return false; }
	f->stashed = away;
	return true;
}
bool Wardrobe::Pay(const Cost& c)
{
	if (silver < c.silver || salvage < c.salvage || ingots < c.ingots) { return false; }
	silver -= c.silver; salvage -= c.salvage; ingots -= c.ingots;
	return true;
}
bool Wardrobe::CanRaise(const Find& f) const { if (f.rank >= kTopRank) { return false; } const Cost c = RankCost(f.rank + 1); return silver >= c.silver && salvage >= c.salvage && ingots >= c.ingots; }
bool Wardrobe::Raise(uint32_t id)
{
	Find* f = FindById(id);
	if (!f || f->rank >= kTopRank || !Pay(RankCost(f->rank + 1))) { return false; }
	++f->rank;
	return true;
}
void Wardrobe::Overflow()
{
	// The newest leave first. What is worn stays.
	for (size_t i = finds.size(); i-- > 0 && Carried() > BagRoom();) { if (!finds[i].stashed && !Hanging(finds[i].id)) { finds[i].stashed = true; } }
}

// --- Looks and sums --------------------------------------------------------------------------------------------------
int Wardrobe::Shown(GearSlot g) const
{
	const int i = static_cast<int>(g);
	if (worn[i] < 0 || look[i] == kOwnClothes) { return -1; }
	return look[i] >= 0 && Owns(static_cast<ArmorSet>(look[i]), g) ? look[i] : worn[i];
}
bool Wardrobe::Pretend(GearSlot g, int set)
{
	if (set >= kSets || (set >= 0 && !Owns(static_cast<ArmorSet>(set), g))) { return false; }
	look[static_cast<int>(g)] = static_cast<int8_t>(set < 0 && set != kOwnClothes ? -1 : set);
	return true;
}
Tally Wardrobe::Sum(Weapon hand) const
{
	Tally t;
	t.protection = Protection();
	t.push = Poise() * (1.f - Perk(PerkKind::Footing)) * (Two(ArmorSet::FaultIron) ? 0.55f : 1.f);
	t.noise = Loudness() * (1.f - Perk(PerkKind::SoftSteps));
	const float bite = hand < Weapon::Count ? Bite(hand) : 1.f;
	t.damage = bite * (1.f + Perk(PerkKind::KeenLight, hand));
	t.heavy = bite * (1.f + Perk(PerkKind::HeavyHand, hand));
	t.healing = (1.f + Perk(PerkKind::StrongHerb)) * (Two(ArmorSet::Hachisu) ? 1.25f : 1.f);
	t.bag = BagRoom();
	return t;
}

void Wardrobe::Settle(const bool mine[kWeapons])
{
	for (int s = 0; s < kSets; ++s)
	{
		for (int g = 0; g < kGearSlots; ++g)
		{
			const ArmorSet set = static_cast<ArmorSet>(s);
			const GearSlot slot = static_cast<GearSlot>(g);
			if (!Owns(set, slot)) { armor[s][g] = Traits(); continue; }
			if (!armor[s][g].Set()) { armor[s][g] = Of(set, slot); }
			Mend(armor[s][g], static_cast<Home>(g), KeyOf(set, slot), Base(slot), Named(set, slot));
		}
	}
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		if (!mine[i]) { arms[i] = Traits(); continue; }
		if (!arms[i].Set()) { arms[i] = Of(w); }
		Mend(arms[i], HomeOf(w), KeyOf(w), Base(w));
	}
	std::set<uint32_t> known;
	std::vector<Find> kept;
	for (Find& f : finds)
	{
		if (f.id == 0 || f.def >= FindCount() || !known.insert(f.id).second) { continue; }
		f.rank = static_cast<int8_t>(std::clamp<int>(f.rank, 0, kTopRank));
		Mend(f.traits, HomeOf(f.Def().kind), KeyOf(f), Rarity::Common);
		nextFind = std::max(nextFind, f.id + 1u);
		kept.push_back(f);
	}
	finds = std::move(kept);
	for (int h = 0; h < kPegs; ++h)
	{
		const Find* f = FindById(hung[h]);
		bool ok = f && !f->stashed && f->Def().kind == KindOf(static_cast<Peg>(h));
		for (int k = 0; k < h; ++k) { ok = ok && hung[k] != hung[h]; }
		if (!ok) { hung[h] = 0; }
	}
	// How much there is room for depends on the saddle, so this waits until it hangs. Only a damaged file has more.
	for (size_t i = finds.size(); i-- > 0 && !Fits();) { if (!Hanging(finds[i].id)) { finds.erase(finds.begin() + static_cast<std::ptrdiff_t>(i)); } }
	for (size_t i = 0; i < finds.size() && Stashed() > kStash; ++i) { finds[i].stashed = false; }
	for (int g = 0; g < kGearSlots; ++g) { if (look[g] >= kSets || look[g] < kOwnClothes || (look[g] >= 0 && !Owns(static_cast<ArmorSet>(look[g]), static_cast<GearSlot>(g)))) { look[g] = -1; } }
	Overflow();
}
} // namespace ab
