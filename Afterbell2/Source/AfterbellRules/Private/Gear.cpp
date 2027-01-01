#include "ab/Gear.h"

namespace ab
{
const SetDef& GetSet(ArmorSet s)
{
	static const SetDef t[kSets] = {
		{"night-heron", "Night Heron", Weight::Light, "Quieter crouch", "A roof takedown refreshes one lure", {"Night Heron hood", "Night Heron bracers", "Night Heron boots", "Night Heron coat"}},
		{"mossweave", "Mossweave", Weight::Light, "Less grip drain", "A branch landing absorbs the next footfall", {"Mossweave hood", "Mossweave wraps", "Mossweave boots", "Mossweave coat"}},
		{"reef-guard", "Reef Guard", Weight::Medium, "Faster wading", "A wet parry chills the attacker", {"Reef Guard helm", "Reef Guard bracers", "Reef Guard greaves", "Reef Guard cuirass"}},
		{"kilnplate", "Kilnplate", Weight::Heavy, "Reduced burn", "A perfect heavy block ignites the next swing", {"Kilnplate mask", "Kilnplate gauntlets", "Kilnplate greaves", "Kilnplate cuirass"}},
		{"snowmantle", "Snowmantle", Weight::Medium, "Resist chill", "An ice shatter restores guard", {"Snowmantle hood", "Snowmantle mitts", "Snowmantle boots", "Snowmantle coat"}},
		{"high-silk", "High Silk", Weight::Light, "Softer landings", "A wall kick primes a diving cut", {"High Silk veil", "High Silk sleeves", "High Silk slippers", "High Silk robe"}},
		{"riverglass", "Riverglass", Weight::Medium, "Quieter wading", "Leaving water clears one burn stack", {"Riverglass helm", "Riverglass bracers", "Riverglass boots", "Riverglass mail"}},
		{"dunehide", "Dunehide", Weight::Light, "Faster mounting", "A mounted dodge sheds a thrown tether", {"Dunehide wrap", "Dunehide bracers", "Dunehide boots", "Dunehide vest"}},
		{"fault-iron", "Fault Iron", Weight::Heavy, "Less knockback", "A timed brace returns a ground wave", {"Fault Iron helm", "Fault Iron gauntlets", "Fault Iron greaves", "Fault Iron plate"}},
		{"thorncoat", "Thorncoat", Weight::Medium, "Resist snares", "A riposte binds a second nearby foe", {"Thorncoat crown", "Thorncoat bracers", "Thorncoat boots", "Thorncoat"}},
		{"prism-mail", "Prism Mail", Weight::Heavy, "Projectile guard", "A parried dart reveals nearby hidden enemies", {"Prism Mail helm", "Prism Mail gauntlets", "Prism Mail greaves", "Prism Mail hauberk"}},
		{"crossing-robes", "Crossing Robes", Weight::Light, "Faster revives", "A rescued ally grants a brief guard shield", {"Crossing hood", "Crossing sleeves", "Crossing sandals", "Crossing robe"}},
		{"benikura", "Benikura", Weight::Heavy, "Plain blows do not stagger him", "Blows at a broken guard bite deeper", {"Benikura kabuto", "Benikura sleeves", "Benikura greaves", "Benikura great armor"}},
		{"tsukihara", "Tsukihara", Weight::Heavy, "A felled foe restores guard", "A perfect block rallies his blade", {"Tsukihara kabuto", "Tsukihara sleeves", "Tsukihara greaves", "Tsukihara war coat"}},
		{"nagare", "Nagare", Weight::Light, "First cut of a fight bites deeper", "Ripostes hit harder", {"Nagare straw hat", "Nagare bandages", "Nagare sandals", "Nagare haori"}},
		{"sumikage", "Sumikage", Weight::Light, "Quieter, faster crouch", "Smoke hides him when first spotted", {"Sumikage hood", "Sumikage arm guards", "Sumikage tabi", "Sumikage night dress"}},
		{"zakuro", "Zakuro", Weight::Light, "One takedown leads to the next", "Cuts from behind draw blood", {"Zakuro half mask", "Zakuro claws", "Zakuro tabi", "Zakuro shadow coat"}},
		{"onigara", "Onigara", Weight::Heavy, "Stronger the worse he is hurt", "Felling a foe closes wounds", {"Onigara mask", "Onigara fists", "Onigara greaves", "Onigara war plate"}},
		{"shirabi", "Shirabi", Weight::Light, "Faster elements", "A perfect dodge leaves fox fire", {"Shirabi fox mask", "Shirabi sleeves", "Shirabi sandals", "Shirabi shrine robe"}},
		{"hachisu", "Hachisu", Weight::Medium, "Better healing", "A perfect block mends him", {"Hachisu cowl", "Hachisu wraps", "Hachisu high sandals", "Hachisu prayer armor"}}};
	return t[static_cast<int>(s)];
}
const char* SlotName(GearSlot s) { static const char* t[kGearSlots] = {"Head", "Bracers", "Boots", "Chest"}; return t[static_cast<int>(s)]; }
const char* WeightName(Weight w) { static const char* t[3] = {"Light", "Medium", "Heavy"}; return t[static_cast<int>(w)]; }

Cost RankCost(int rank)
{
	if (rank < 1 || rank > kTopRank) { return {}; }
	return {30 + 25 * rank, 1 + rank, rank == 3 ? 1 : rank == 6 ? 2 : rank == 10 ? 4 : 0};
}

Wardrobe::Wardrobe()
{
	for (auto& r : rank) { for (int8_t& v : r) { v = -1; } }
	for (int8_t& v : worn) { v = -1; }
	for (int8_t& v : edge) { v = 0; }
	for (int8_t& v : look) { v = -1; }
}
bool Wardrobe::Grant(ArmorSet s, GearSlot g)
{
	if (Owns(s, g)) { return false; }
	rank[static_cast<int>(s)][static_cast<int>(g)] = 0;
	armor[static_cast<int>(s)][static_cast<int>(g)] = Of(s, g);
	if (worn[static_cast<int>(g)] < 0) { Wear(s, g); }
	return true;
}
bool Wardrobe::Wear(ArmorSet s, GearSlot g)
{
	if (!Owns(s, g)) { return false; }
	worn[static_cast<int>(g)] = static_cast<int8_t>(s);
	return true;
}
int Wardrobe::Count(ArmorSet s) const { int n = 0; for (const int8_t v : worn) { n += v == static_cast<int8_t>(s) ? 1 : 0; } return n; }
bool Wardrobe::CanRaise(ArmorSet s, GearSlot g) const
{
	const int r = rank[static_cast<int>(s)][static_cast<int>(g)];
	if (r < 0 || r >= kTopRank) { return false; }
	const Cost c = RankCost(r + 1);
	return silver >= c.silver && salvage >= c.salvage && ingots >= c.ingots;
}
bool Wardrobe::Raise(ArmorSet s, GearSlot g)
{
	if (!CanRaise(s, g)) { return false; }
	const Cost c = RankCost(++rank[static_cast<int>(s)][static_cast<int>(g)]);
	silver -= c.silver; salvage -= c.salvage; ingots -= c.ingots;
	return true;
}
bool Wardrobe::CanHone(Weapon w) const
{
	const int r = edge[static_cast<int>(w)];
	if (r >= kTopRank) { return false; }
	const Cost c = RankCost(r + 1);
	return silver >= c.silver && salvage >= c.salvage && ingots >= c.ingots;
}
bool Wardrobe::Hone(Weapon w)
{
	if (!CanHone(w)) { return false; }
	const Cost c = RankCost(++edge[static_cast<int>(w)]);
	silver -= c.silver; salvage -= c.salvage; ingots -= c.ingots;
	return true;
}
float Wardrobe::Poise() const
{
	float k = 1.f;
	for (const int8_t v : worn) { if (v >= 0) { const Weight w = GetSet(static_cast<ArmorSet>(v)).weight; k -= w == Weight::Heavy ? 0.12f : w == Weight::Medium ? 0.05f : 0.f; } }
	return k;
}
float Wardrobe::Guard(ArmorSet s, GearSlot g, int r)
{
	static const float base[3] = {0.020f, 0.032f, 0.046f};
	return base[static_cast<int>(GetSet(s).weight)] * (g == GearSlot::Chest ? 1.8f : 1.f) * (1.f + 0.03f * static_cast<float>(std::max(r, 0)));
}
float Wardrobe::Protection() const
{
	float p = 0.f;
	for (int g = 0; g < kGearSlots; ++g) { if (worn[g] >= 0) { p += Guard(static_cast<ArmorSet>(worn[g]), static_cast<GearSlot>(g), rank[worn[g]][g]); } }
	return std::min(p, 0.45f);
}
float Wardrobe::Loudness() const
{
	float k = 1.f;
	for (const int8_t v : worn) { if (v >= 0) { const Weight w = GetSet(static_cast<ArmorSet>(v)).weight; k += w == Weight::Heavy ? 0.09f : w == Weight::Medium ? 0.03f : 0.f; } }
	return k;
}
} // namespace ab
