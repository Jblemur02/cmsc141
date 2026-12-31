#include "ab/Perks.h"
#include "ab/Json.h"
#include <cstdio>
#include <vector>

// Rarities, perks and where each may live. Every number a player can read about a perk comes from this file.
namespace ab
{
const RarityDef& GetRarity(Rarity r)
{
	static const RarityDef t[kRarities] = {
		{"common", "Common", 0, 2, 90}, {"uncommon", "Uncommon", 1, 3, 180}, {"rare", "Rare", 2, 5, 360}, {"epic", "Epic", 3, 9, 800}, {"legendary", "Legendary", 4, 14, 0}};
	return t[static_cast<int>(r < Rarity::Count ? r : Rarity::Common)];
}

const PerkDef& GetPerk(PerkKind k)
{
	constexpr PerkTier B = PerkTier::Base, S = PerkTier::Minor, M = PerkTier::Major, L = PerkTier::Legend;
	static const PerkDef t[kPerks] = {
		{"none", "Nothing", "", B, 0.f, 1.f},
		{"tracks", "Road eye", "The tracks of patrols show within # m", S, 6000.f, 0.01f},
		{"overlooked", "Overlooked", "Foes take #% longer to notice you", S, 0.12f, 100.f},
		{"nerve", "Steady nerve", "Fear passes #% sooner", S, 0.40f, 100.f},
		{"unmask", "Clear sight", "Hidden foes show within # m", M, 1000.f, 0.01f},
		{"opener", "First word", "The first blow on a foe who has not seen you deals #% more", M, 0.40f, 100.f},
		{"last_trail", "Last trail", "When a patrol breaks and runs, its trail shows for # seconds", L, 9.f, 1.f},
		{"second_look", "Second look", "A foe about to notice you looks away once and starts again", L, 1.f, 1.f},
		{"steady_draw", "Steady draw", "A drawn weapon sways #% less", S, 0.25f, 100.f},
		{"quick_hands", "Quick hands", "The parry is ready again #% sooner", S, 0.35f, 100.f},
		{"steady_heart", "Full circle", "A parry restores # more guard", S, 12.f, 1.f},
		{"back_on_guard", "Back on guard", "Guard starts to return #% sooner after a block", S, 0.30f, 100.f},
		{"riposte", "Riposte", "Counters deal #% more", M, 0.20f, 100.f},
		{"wide_parry", "Wide parry", "The moment to parry lasts # thousandths of a second longer", M, 0.03f, 1000.f},
		{"returned", "Returned blow", "A parry sends the blow back a moment later", L, 1.f, 1.f},
		{"soft_landing", "Soft landing", "Landings carry #% less far", S, 0.35f, 100.f},
		{"grip", "Grip", "Climbing takes #% less grip", S, 0.20f, 100.f},
		{"sure_fall", "Sure fall", "Falls hurt #% less", S, 0.25f, 100.f},
		{"quick_step", "Quick step", "The dodge is ready #% sooner", M, 0.15f, 100.f},
		{"soft_steps", "Soft steps", "Steps carry #% less far", M, 0.25f, 100.f},
		{"hard_landing", "Hard landing", "A long drop staggers every foe within # m of where you land", L, 400.f, 0.01f},
		{"footing", "Footing", "Blows push you #% less", S, 0.15f, 100.f},
		{"temper", "Tempered", "Burns and chills pass #% sooner", S, 0.30f, 100.f},
		{"warded", "Warded", "Fire, spirit and shock deal #% less", S, 0.12f, 100.f},
		{"unshaken", "Unshaken", "Staggers are #% shorter", M, 0.25f, 100.f},
		{"thick_hide", "Thick hide", "Heavy blows deal #% less", M, 0.10f, 100.f},
		{"last_plate", "Last plate", "When your guard breaks, everyone within # m is thrown back", L, 320.f, 0.01f},
		{"wide_fire", "Wide fire", "Fire bursts reach #% farther", S, 0.20f, 100.f},
		{"deep_frost", "Deep frost", "Shattered ice breaks #% more guard", S, 0.25f, 100.f},
		{"long_charge", "Long charge", "An element stays on the blade # seconds longer", S, 1.5f, 1.f},
		{"far_leap", "Far leap", "Lightning leaps #% farther", S, 0.25f, 100.f},
		{"more_leaps", "Third leap", "Lightning finds # more foe", M, 1.f, 1.f},
		{"quick_breath", "Quick breath", "Elements return #% sooner", M, 0.12f, 100.f},
		{"rain_in_hand", "Rain in the hand", "Fire and ice that burst leave everyone they touch soaked", L, 1.f, 1.f},
		{"fire_heat", "Ember", "Fire hits #% harder", B, 0.10f, 100.f},
		{"frost_hold", "Rime", "Chills on foes last #% longer", B, 0.15f, 100.f},
		{"storm_heat", "Coil", "Lightning hits #% harder", B, 0.10f, 100.f},
		{"wind_push", "Gust", "Wind throws #% farther", B, 0.12f, 100.f},
		{"light_rein", "Light rein", "The horse turns #% faster", S, 0.12f, 100.f},
		{"long_gallop", "Long gallop", "The horse gallops #% faster", S, 0.05f, 100.f},
		{"saddle_edge", "Saddle edge", "Cuts from the saddle deal #% more", S, 0.15f, 100.f},
		{"deep_bags", "Deep bags", "The bag holds # more finds", S, 4.f, 1.f},
		{"high_girth", "High girth", "The horse jumps #% higher", M, 0.12f, 100.f},
		{"close_at_heel", "Close at heel", "The horse answers a whistle #% faster", M, 0.40f, 100.f},
		{"trample", "Trample", "A galloping horse knocks down ordinary foes in its way", L, 1.f, 1.f},
		{"stone_loop", "Stone loop", "Room for # more stone", S, 1.f, 1.f},
		{"quick_stopper", "Quick stopper", "Healing takes #% less time", S, 0.20f, 100.f},
		{"picking_hand", "Picking hand", "Stones are found again #% sooner", S, 0.30f, 100.f},
		{"strong_herb", "Strong herb", "Healing gives #% more", S, 0.10f, 100.f},
		{"fifth_dose", "Fifth dose", "Room for # more healing dose", M, 1.f, 1.f},
		{"walking_dose", "Walking dose", "You can walk while healing", M, 0.55f, 1.f},
		{"clean_water", "Clean water", "Healing also ends burns, chills, fear and snares, and fills your guard", L, 1.f, 1.f},
		{"keen_light", "Keen edge", "Light attacks deal #% more", S, 0.06f, 100.f},
		{"heavy_hand", "Heavy hand", "Heavy attacks deal #% more", S, 0.08f, 100.f},
		{"sunder", "Sunder", "Blows break #% more guard", S, 0.12f, 100.f},
		{"long_reach", "Long reach", "Attacks reach #% farther", S, 0.06f, 100.f},
		{"quick_wind", "Quick wind-up", "Heavy attacks land #% sooner", S, 0.08f, 100.f},
		{"unseen", "Behind the back", "Blows from behind deal #% more", S, 0.10f, 100.f},
		{"firm_guard", "Firm guard", "Blocking costs #% less guard", S, 0.12f, 100.f},
		{"shove", "Shove", "Blows push foes #% farther", S, 0.25f, 100.f},
		{"keen_shot", "Keen point", "Shots deal #% more", S, 0.06f, 100.f},
		{"shot_guard", "Splitting point", "Shots break #% more guard", S, 0.15f, 100.f},
		{"fast_shot", "Fast flight", "Shots fly #% faster", S, 0.12f, 100.f},
		{"quick_reload", "Quick reload", "Reloading takes #% less time", S, 0.12f, 100.f},
		{"kill_heal", "Taken breath", "Beating a foe restores # health", M, 4.f, 1.f},
		{"finishers", "Last note", "Finishers deal #% more", M, 0.15f, 100.f},
		{"openings", "Press the opening", "Blows on a foe with a broken guard deal #% more", M, 0.12f, 100.f},
		{"heavy_guard", "Weight behind it", "A heavy attack that lands restores # guard", M, 5.f, 1.f},
		{"pierce", "Through and on", "Shots pass through # more foe", M, 1.f, 1.f},
		{"reload_guard", "Behind the pavise", "Finishing a reload restores # guard", M, 10.f, 1.f},
		{"flow", "Unbroken line", "A finisher that kills readies the next one for # seconds", L, 3.f, 1.f},
		{"double_cut", "Two for one", "After you slip a blow, your next light attack lands twice", L, 1.f, 1.f},
		{"ground_wave", "Long furrow", "A fully charged heavy attack sends a wave along the ground", L, 1.f, 1.f},
		{"shockwave", "Aftershock", "A heavy blow on a foe with a broken guard staggers everyone within # m", L, 320.f, 0.01f},
		{"drag", "Hooked", "A heavy blow drags an ordinary foe to your feet", L, 1.f, 1.f},
		{"turtle", "All round", "Your guard covers your back as well", L, 1.f, 1.f},
		{"next_mark", "Next in line", "A shot that kills flies on to the next foe", L, 1.f, 1.f},
		{"pin", "Nailed down", "A bolt pins an ordinary foe where it stands for # seconds", L, 1.4f, 1.f},
		{"timed_reload", "Struck match", "A reload finished on the beat restores # guard", L, 35.f, 1.f},
		{"skip", "Skipping stone", "A throw that lands skips to a second foe", L, 1.f, 1.f}};
	return t[static_cast<int>(k < PerkKind::Count ? k : PerkKind::None)];
}

std::string PerkLine(PerkKind k, float value)
{
	const PerkDef& d = GetPerk(k);
	std::string s;
	for (const char* c = d.text; *c; ++c)
	{
		if (*c != '#') { s += *c; continue; }
		char b[24];
		const float v = (value < 0.f ? d.value : value) * d.show, whole = std::round(v);
		if (std::fabs(v - whole) < 0.05f) { std::snprintf(b, sizeof(b), "%.0f", static_cast<double>(whole)); }
		else { std::snprintf(b, sizeof(b), "%.1f", static_cast<double>(v)); }
		s += b;
	}
	return s;
}

const PerkPool& GetPool(Home h)
{
	using P = PerkKind;
	constexpr P N = P::None;
	static const PerkPool t[kHomes] = {
		{"Headgear", "Beat captains, leaders and other elites with it worn", {0, 2, 4, 7, 12}, {P::Tracks, P::Overlooked, P::Nerve, N}, {P::Unmask, P::Opener, N}, P::SecondLook},
		{"Bracers", "Parry blows with them worn", {0, 8, 15, 25, 40}, {P::SteadyDraw, P::QuickHands, P::SteadyHeart, P::BackOnGuard, N}, {P::Riposte, P::WideParry, N}, P::Returned},
		{"Boots", "Slip blows with them worn", {0, 8, 15, 25, 40}, {P::SoftLanding, P::Grip, P::SureFall, N}, {P::QuickStep, P::SoftSteps, N}, P::HardLanding},
		{"Chest armor", "Block blows with it worn", {0, 10, 20, 35, 50}, {P::Footing, P::Temper, P::Warded, N}, {P::Unshaken, P::ThickHide, N}, P::LastPlate},
		{"Charms", "Touch foes with an element while it is worn", {0, 10, 20, 35, 50}, {P::WideFire, P::DeepFrost, P::LongCharge, P::FarLeap, N}, {P::MoreLeaps, P::QuickBreath, N}, P::RainInHand},
		{"Saddles", "Ride with it, in meters", {0, 400, 900, 1600, 2500}, {P::LightRein, P::LongGallop, P::SaddleEdge, P::DeepBags, N}, {P::HighGirth, P::CloseAtHeel, N}, P::Trample},
		{"Pouches", "Heal or draw a foe off with a stone while it is worn", {0, 5, 10, 18, 30}, {P::StoneLoop, P::QuickStopper, P::PickingHand, P::StrongHerb, N}, {P::FifthDose, P::WalkingDose, N}, P::CleanWater},
		{"Blades", "Beat foes with a blade in hand", {0, 10, 20, 35, 50}, {P::KeenLight, P::LongReach, P::QuickWind, P::FirmGuard, N}, {P::Finishers, P::Openings, P::KillHeal, N}, P::Flow},
		{"Knives and claws", "Beat foes with knives, fans or claws in hand", {0, 10, 20, 35, 50}, {P::KeenLight, P::Unseen, P::LongReach, N}, {P::Openings, P::KillHeal, N}, P::DoubleCut},
		{"Polearms", "Beat foes with a spear, staff or oar in hand", {0, 10, 20, 35, 50}, {P::LongReach, P::KeenLight, P::Sunder, P::Shove, N}, {P::Finishers, P::HeavyGuard, N}, P::GroundWave},
		{"Heavy weapons", "Beat foes with an axe, hammer or club in hand", {0, 10, 20, 35, 50}, {P::HeavyHand, P::Sunder, P::QuickWind, P::Shove, N}, {P::HeavyGuard, P::Openings, N}, P::Shockwave},
		{"Chains and whips", "Beat foes with a chain or whip in hand", {0, 10, 20, 35, 50}, {P::LongReach, P::HeavyHand, P::Shove, N}, {P::KillHeal, P::Finishers, N}, P::Drag},
		{"Shields", "Beat foes with a shield in hand", {0, 10, 20, 35, 50}, {P::FirmGuard, P::Sunder, P::HeavyHand, P::Shove, N}, {P::HeavyGuard, P::KillHeal, N}, P::Turtle},
		{"Bows", "Beat foes with a bow in hand", {0, 10, 20, 35, 50}, {P::SteadyDraw, P::FastShot, P::KeenShot, P::ShotGuard, N}, {P::Pierce, P::KillHeal, N}, P::NextMark},
		{"Crossbows", "Beat foes with a crossbow in hand", {0, 10, 20, 35, 50}, {P::QuickReload, P::FastShot, P::KeenShot, P::ShotGuard, N}, {P::Pierce, P::ReloadGuard, N}, P::Pin},
		{"Muskets", "Beat foes with a musket in hand", {0, 10, 20, 35, 50}, {P::QuickReload, P::KeenShot, P::ShotGuard, N}, {P::Pierce, P::ReloadGuard, N}, P::TimedReload},
		{"Thrown weapons", "Beat foes with a thrown weapon in hand", {0, 10, 20, 35, 50}, {P::SteadyDraw, P::FastShot, P::KeenShot, P::ShotGuard, N}, {P::Pierce, P::KillHeal, N}, P::Skip}};
	return t[static_cast<int>(h < Home::Count ? h : Home::Blades)];
}
bool Allowed(Home h, PerkKind k)
{
	const PerkPool& p = GetPool(h);
	if (k == PerkKind::None) { return false; }
	for (const PerkKind m : p.minor) { if (m == k) { return true; } }
	for (const PerkKind m : p.major) { if (m == k) { return true; } }
	return p.legend == k || (h == Home::Head && k == PerkKind::LastTrail);
}

uint32_t ItemKey(std::string_view id, uint32_t seed)
{
	uint32_t h = Checksum(id) ^ (seed * 2654435761u);
	h = (h ^ (h >> 15)) * 2246822519u;
	return h ^ (h >> 13);
}

namespace
{
template <size_t N> int Length(const PerkKind (&list)[N]) { int n = 0; while (n < static_cast<int>(N) && list[n] != PerkKind::None) { ++n; } return n; }
template <size_t N> bool In(const PerkKind (&list)[N], PerkKind k) { for (const PerkKind m : list) { if (m == k && k != PerkKind::None) { return true; } } return false; }
/** One perk of a list that the item does not have. `step` names the occasion, so each is its own throw of the dice. */
template <size_t N> PerkKind Draw(const PerkKind (&list)[N], const Traits& t, uint32_t key, uint32_t step, PerkKind not_ = PerkKind::None)
{
	PerkKind open[N];
	int n = 0;
	for (int i = 0; i < Length(list); ++i) { if (!t.Has(list[i]) && list[i] != not_) { open[n++] = list[i]; } }
	if (n == 0) { return PerkKind::None; }
	Rng dice(key + step * 7919u);
	dice.Next();
	return open[dice.I(n)];
}
}

Traits Roll(Home h, uint32_t key, Rarity r, PerkKind named)
{
	const PerkPool& p = GetPool(h);
	Traits t;
	t.rarity = r < Rarity::Count ? r : Rarity::Common;
	if (t.rarity >= Rarity::Uncommon) { t.perk[0] = Draw(p.minor, t, key, 1u); }
	if (t.rarity >= Rarity::Rare) { t.perk[1] = Draw(p.minor, t, key, 2u); }
	if (t.rarity >= Rarity::Epic) { t.perk[2] = Draw(p.major, t, key, 3u); }
	if (t.rarity == Rarity::Legendary) { t.legend = named != PerkKind::None ? named : p.legend; }
	return t;
}

int Offer(Home h, uint32_t key, const Traits& t, PerkKind out[2], PerkKind named)
{
	const PerkPool& p = GetPool(h);
	out[0] = out[1] = PerkKind::None;
	if (!t.Set() || t.rarity >= Rarity::Legendary) { return 0; }
	if (t.rarity == Rarity::Epic) { out[0] = named != PerkKind::None ? named : p.legend; return 1; }
	const uint32_t step = 10u + 2u * static_cast<uint32_t>(t.rarity);
	if (t.rarity == Rarity::Rare) { out[0] = Draw(p.major, t, key, step); out[1] = Draw(p.major, t, key, step + 1u, out[0]); }
	else { out[0] = Draw(p.minor, t, key, step); out[1] = Draw(p.minor, t, key, step + 1u, out[0]); }
	return out[1] != PerkKind::None ? 2 : out[0] != PerkKind::None ? 1 : 0;
}

void Mend(Traits& t, Home h, uint32_t key, Rarity base, PerkKind named)
{
	const PerkPool& p = GetPool(h);
	if (t.rarity >= Rarity::Count || t.rarity < base) { t = Roll(h, key, base, named); return; }
	// What a tier must carry it gets back from the dice, and what it may not carry is taken away.
	const auto Bad = [&](int i) { return i < 2 ? !In(p.minor, t.perk[i]) : !In(p.major, t.perk[i]); };
	if (t.perk[1] == t.perk[0]) { t.perk[1] = PerkKind::None; }
	for (int i = 0; i < 3; ++i)
	{
		const bool wants = static_cast<int>(t.rarity) >= i + 1;
		if (!wants || Bad(i)) { t.perk[i] = PerkKind::None; }
	}
	for (int i = 0; i < 3; ++i)
	{
		if (static_cast<int>(t.rarity) < i + 1 || t.perk[i] != PerkKind::None) { continue; }
		t.perk[i] = i < 2 ? Draw(p.minor, t, key, static_cast<uint32_t>(i) + 1u) : Draw(p.major, t, key, 3u);
	}
	t.legend = t.rarity == Rarity::Legendary ? (named != PerkKind::None ? named : p.legend) : PerkKind::None;
	t.deed = static_cast<uint16_t>(std::min<int>(t.deed, DeedGoal(h, t)));
}
int DeedGoal(Home h, const Traits& t) { return t.Set() && t.rarity < Rarity::Legendary ? GetPool(h).goal[static_cast<int>(t.rarity) + 1] : 0; }

Home HomeOf(std::string_view family)
{
	// The families of the catalog, each in one pool.
	static const struct { Home home; std::string_view all; } kGroups[] = {
		{Home::Blades, ", Sword, Saber, Cutlass, Greatsword, Longsword, Rapier, Twin swords, Twin sabers, Hook sword, Curved sword, Needle sword, Flute blade, Ribbon blade, Wheel blade, Hook blade, Cleaver, "},
		{Home::Knives, ", Twin knives, Dagger, Twin daggers, Claw blades, Gauntlets, Sickle, War fan, "},
		{Home::Polearms, ", Glaive, Spear, Trident, Halberd, Poleaxe, Pike, Lance, Staff, Chime staff, Hook staff, Lens staff, Lantern staff, Oar blade, "},
		{Home::Heavy, ", Polehammer, Tuning fork, Axe, Hatchet, Twin axes, Maul, Hammer, War hammer, Mace, Cudgel, Paired clubs, War pick, Ice axe, Twin picks, Ram, Scales, "},
		{Home::Chains, ", Flail, Whip, Thorn whip, Rope dart, Chain sickle, Chain hammer, Chain staff, Chain blade, "},
		{Home::Shields, ", Shield, Tower shield, Buckler, Kite shield, "},
		{Home::Bows, ", Shortbow, Longbow, Bow, Greatbow, "},
		{Home::Crossbows, ", Crossbow, "},
		{Home::Muskets, ", Musket, "},
		{Home::Thrown, ", Throwing knives, Sling, Coin sling, Chakram, Dart tube, "}};
	const std::string want = ", " + std::string(family) + ", ";
	for (const auto& g : kGroups) { if (g.all.find(want) != std::string_view::npos) { return g.home; } }
	return Home::Count;
}
Home HomeOf(Weapon w)
{
	static const std::vector<Home> of = [] { std::vector<Home> v; for (int i = 0; i < kWeapons; ++i) { const Home h = HomeOf(GetArm(static_cast<Weapon>(i)).family); v.push_back(h < Home::Count ? h : Home::Blades); } return v; }();
	return of[w < Weapon::Count ? static_cast<size_t>(w) : 0u];
}

namespace
{
const FindDef kFinds[] = {
	{"ash-bead", "Ash bead", FindKind::Charm, PerkKind::FireHeat, 0.10f},
	{"frost-knot", "Frost knot", FindKind::Charm, PerkKind::FrostHold, 0.15f},
	{"storm-coil", "Storm coil", FindKind::Charm, PerkKind::StormHeat, 0.10f},
	{"wind-reed", "Wind reed", FindKind::Charm, PerkKind::WindPush, 0.12f},
	{"courier-saddle", "Courier's saddle", FindKind::Saddle, PerkKind::LongGallop, 0.03f},
	{"herder-saddle", "Herder's saddle", FindKind::Saddle, PerkKind::LightRein, 0.06f},
	{"pack-saddle", "Pack saddle", FindKind::Saddle, PerkKind::DeepBags, 4.f},
	{"herb-pouch", "Herb pouch", FindKind::Pouch, PerkKind::StrongHerb, 0.06f},
	{"stone-bag", "Stone bag", FindKind::Pouch, PerkKind::PickingHand, 0.15f},
	{"field-kit", "Field kit", FindKind::Pouch, PerkKind::QuickStopper, 0.10f}};
}
int FindCount() { return static_cast<int>(sizeof(kFinds) / sizeof(kFinds[0])); }
const FindDef& GetFind(int i) { return kFinds[std::clamp(i, 0, FindCount() - 1)]; }
} // namespace ab
