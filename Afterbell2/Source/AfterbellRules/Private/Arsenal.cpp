#include "ab/Arsenal.h"
#include "ab/ArmSheet.h"
#include "ab/Ranged.h"
#include "Reed.h"
#include <deque>
#include <iterator>
#include <unordered_map>

namespace ab
{
namespace
{
const ArmEntry kArms[] = {
#define AB_ARM(Code, Number, Id, Name, Family, Where, Source, How, Rarity, Ranged, Signature) {Number, Id, Name, Family, Region::Where, Source, Found::How, Rarity, Ranged, Signature},
#include "ab/Arms.inc"
#undef AB_ARM
};
static_assert(std::size(kArms) == static_cast<size_t>(kWeapons));

using W = Weapon;
const FamilyDef kFamilies[] = {
	// One hand, a blade.
	{"Sword", W::Refrain, 1.f, 1.f, 1.f, "steel", 1, 18.f}, {"Saber", W::Refrain, 1.04f, 1.06f, 0.96f, "steel", 1, 24.f}, {"Cutlass", W::Refrain, 0.94f, 1.04f, 1.06f, "steel", 1, 12.f},
	{"Curved sword", W::Refrain, 1.08f, 1.02f, 1.02f, "steel", 1, 30.f}, {"Longsword", W::Refrain, 1.16f, 0.94f, 1.12f, "steel", 1, 26.f}, {"Hook sword", W::Refrain, 1.06f, 0.98f, 1.02f, "steel", 1, 8.f},
	{"Flute blade", W::Refrain, 0.92f, 1.10f, 0.92f, "wood", 1, 4.f}, {"Ribbon blade", W::Refrain, 1.40f, 0.98f, 0.82f, "wind", 1, -8.f}, {"Chain blade", W::Refrain, 1.36f, 0.88f, 1.02f, "wire", 1, 14.f},
	{"Rapier", W::ShardRapier, 1.f, 1.f, 1.f, "glass", 1, 40.f}, {"Needle sword", W::ShardRapier, 1.05f, 1.08f, 0.90f, "glass", 1, 46.f},
	{"Dagger", W::Refrain, 0.72f, 1.36f, 0.74f, "steel", 1, 34.f}, {"Sickle", W::Refrain, 0.80f, 1.20f, 0.84f, "steel", 1, -4.f}, {"Hook blade", W::Refrain, 0.92f, 1.06f, 0.96f, "steel", 1, -12.f},
	{"Hatchet", W::Refrain, 0.82f, 1.02f, 1.14f, "wood", 1, 6.f}, {"Ice axe", W::Refrain, 0.86f, 0.98f, 1.16f, "ice", 1, 2.f}, {"Whip", W::Refrain, 2.00f, 0.82f, 0.86f, "wire", 1, -16.f},
	{"Thorn whip", W::Refrain, 1.90f, 0.80f, 0.94f, "wood", 1, -20.f}, {"Rope dart", W::Refrain, 2.10f, 0.84f, 0.88f, "wire", 1, 10.f}, {"Chain sickle", W::Refrain, 1.80f, 0.84f, 0.96f, "wire", 1, 22.f},
	{"Cudgel", W::Refrain, 0.86f, 0.96f, 1.16f, "wood", 1, 16.f}, {"Mace", W::Refrain, 0.90f, 0.86f, 1.32f, "bronze", 1, 20.f}, {"Flail", W::Refrain, 1.18f, 0.80f, 1.36f, "iron", 1, 28.f},
	{"Cleaver", W::Refrain, 0.96f, 0.82f, 1.40f, "iron", 1, 10.f}, {"Scales", W::Refrain, 1.20f, 0.86f, 1.18f, "bronze", 1, 0.f},
	// A blade in each hand.
	{"Twin knives", W::SpindleKnives, 1.f, 1.f, 1.f, "wire", 3, 0.f}, {"Twin daggers", W::SpindleKnives, 1.02f, 1.02f, 1.02f, "steel", 3, 8.f}, {"Claw blades", W::SpindleKnives, 0.94f, 1.08f, 0.98f, "steel", 3, -8.f},
	{"Gauntlets", W::SpindleKnives, 0.84f, 1.04f, 1.12f, "stone", 3, 14.f}, {"Twin picks", W::SpindleKnives, 1.08f, 0.88f, 1.24f, "stone", 3, -4.f},
	{"Twin swords", W::RegentSwords, 1.f, 1.f, 1.f, "porcelain", 3, 0.f}, {"Twin sabers", W::RegentSwords, 1.02f, 1.08f, 0.94f, "steel", 3, 10.f}, {"Twin axes", W::RegentSwords, 0.90f, 0.92f, 1.16f, "iron", 3, -6.f},
	{"Paired clubs", W::RegentSwords, 0.88f, 1.00f, 1.08f, "wood", 3, 16.f}, {"War fan", W::DustFans, 1.f, 1.f, 1.f, "wind", 3, -10.f}, {"Wheel blade", W::DustFans, 1.02f, 0.90f, 1.22f, "steel", 3, 6.f},
	// Two hands on a shaft.
	{"Glaive", W::TollGlaive, 1.f, 1.f, 1.f, "bronze", 2, 40.f}, {"Halberd", W::TollGlaive, 1.02f, 0.92f, 1.10f, "steel", 2, 44.f}, {"Poleaxe", W::TollGlaive, 0.94f, 0.92f, 1.14f, "iron", 2, 36.f},
	{"Polehammer", W::TollGlaive, 0.96f, 0.84f, 1.28f, "stone", 2, 32.f}, {"Oar blade", W::OarOfNight, 1.f, 1.f, 1.f, "wood", 2, 30.f}, {"Spear", W::BriarSpear, 1.f, 1.f, 1.f, "wood", 2, 55.f},
	{"Trident", W::BriarSpear, 0.94f, 0.95f, 1.08f, "steel", 2, 50.f}, {"Pike", W::BriarSpear, 1.18f, 0.88f, 1.08f, "steel", 2, 60.f}, {"Lance", W::BriarSpear, 1.14f, 0.82f, 1.22f, "steel", 2, 64.f},
	{"Staff", W::MasonStaff, 1.f, 1.f, 1.f, "stone", 2, 25.f}, {"Chime staff", W::MasonStaff, 0.98f, 1.04f, 0.94f, "bronze", 2, 20.f}, {"Hook staff", W::MasonStaff, 1.06f, 0.96f, 1.f, "wood", 2, 30.f},
	{"Chain staff", W::MasonStaff, 1.12f, 0.92f, 1.04f, "wire", 2, 16.f}, {"Lens staff", W::MasonStaff, 0.96f, 1.02f, 0.92f, "glass", 2, 34.f}, {"Lantern staff", W::MasonStaff, 0.98f, 1.f, 0.94f, "bronze", 2, 12.f},
	{"Tuning fork", W::MasonStaff, 0.94f, 0.94f, 1.08f, "bronze", 2, 38.f},
	// Two hands on something heavy.
	{"Axe", W::AnchorAxe, 1.f, 1.f, 1.f, "iron", 2, 30.f}, {"Greatsword", W::AnchorAxe, 1.12f, 0.98f, 1.02f, "steel", 2, 36.f}, {"War pick", W::AnchorAxe, 0.92f, 1.04f, 1.02f, "iron", 2, 24.f},
	{"Maul", W::CinderMaul, 1.f, 1.f, 1.f, "stone", 2, 25.f}, {"Hammer", W::CinderMaul, 0.92f, 1.14f, 0.88f, "iron", 2, 20.f}, {"War hammer", W::CinderMaul, 0.98f, 1.06f, 0.96f, "iron", 2, 30.f},
	{"Chain hammer", W::CinderMaul, 1.24f, 0.92f, 1.02f, "iron", 2, 14.f}, {"Ram", W::CinderMaul, 0.94f, 0.94f, 1.12f, "stone", 2, 8.f},
	// Behind a shield.
	{"Shield", W::FrostShield, 1.f, 1.f, 1.f, "ice", 1, 10.f}, {"Buckler", W::FrostShield, 0.90f, 1.20f, 0.84f, "bronze", 1, 18.f}, {"Kite shield", W::FrostShield, 1.02f, 0.98f, 1.04f, "steel", 1, 4.f},
	{"Tower shield", W::FrostShield, 1.04f, 0.86f, 1.18f, "iron", 1, -2.f},
	// From a distance.
	{"Bow", W::HushBow, 1.f, 1.f, 1.f, "wood", 2, 60.f}, {"Shortbow", W::HushBow, 1.f, 1.18f, 0.80f, "wood", 2, 50.f}, {"Longbow", W::HushBow, 1.f, 0.86f, 1.24f, "wood", 2, 66.f}, {"Greatbow", W::HushBow, 1.f, 0.74f, 1.48f, "wood", 2, 70.f},
	{"Crossbow", W::HushBow, 1.f, 0.80f, 1.30f, "wood", 2, 40.f}, {"Musket", W::HushBow, 1.f, 0.56f, 1.90f, "iron", 2, 36.f}, {"Sling", W::HushBow, 1.f, 1.08f, 0.74f, "stone", 1, 20.f}, {"Coin sling", W::HushBow, 1.f, 1.10f, 0.72f, "bronze", 1, 22.f},
	{"Throwing knives", W::HushBow, 1.f, 1.26f, 0.66f, "steel", 1, 28.f}, {"Chakram", W::HushBow, 1.f, 1.04f, 0.86f, "steel", 1, 32.f}, {"Dart tube", W::HushBow, 1.f, 1.12f, 0.60f, "wood", 1, 44.f}};

/** Moves are matched to data assets by id, so each weapon has names of its own that live as long as the game. */
const char* Keep(std::string s) { static std::deque<std::string> all; all.push_back(std::move(s)); return all.back().c_str(); }
Move Fit(const Move& from, const FamilyDef& f, const std::string& id)
{
	Move m = from;
	m.id = Keep(id);
	m.total /= f.pace; m.chainAt /= f.pace; m.cancelAt /= f.pace;
	for (Strike& s : m.strikes)
	{
		s.t0 /= f.pace; s.t1 /= f.pace; s.damage *= f.force; s.guard *= f.force;
		if (s.shape != Shape::Shot) { s.reach *= f.reach; }
	}
	return m;
}
} // namespace

const ArmEntry& GetArm(Weapon w) { return kArms[static_cast<int>(w) < kWeapons ? static_cast<int>(w) : 0]; }
const FamilyDef& GetFamily(Weapon w)
{
	static const std::vector<const FamilyDef*> of = [] {
		std::vector<const FamilyDef*> v;
		for (const ArmEntry& a : kArms) { v.push_back(&kFamilies[0]); for (const FamilyDef& f : kFamilies) { if (std::string(f.name) == a.family) { v.back() = &f; } } }
		return v;
	}();
	return *of[static_cast<int>(w) < kWeapons ? static_cast<size_t>(w) : 0u];
}
Weapon KinOf(Weapon w) { return w <= Weapon::OarOfNight ? w : GetFamily(w).kin; }
Weapon FindArm(const std::string& id)
{
	static const std::unordered_map<std::string, int> at = [] { std::unordered_map<std::string, int> m; for (int i = 0; i < kWeapons; ++i) { m[kArms[i].id] = i; } return m; }();
	const auto it = at.find(id);
	return it == at.end() ? Weapon::Count : static_cast<Weapon>(it->second);
}

void AddArms(std::vector<WeaponDef>& w)
{
	// The awakenings of the far shore, in boss order. Everything that is not a trophy shares the echo stance.
	static const char* names[kShoreBosses] = {"High Water", "Fish Trap", "Debt", "Roundup", "Faultline", "Deep Knock", "New Growth", "Signet", "Noon", "Breakwater", "Marginalia", "Equal Weight"};
	const size_t first = w.size();
	for (size_t i = first; i < static_cast<size_t>(kWeapons); ++i)
	{
		const ArmEntry& a = kArms[i];
		const FamilyDef& f = GetFamily(static_cast<Weapon>(i));
		const WeaponDef& k = w[static_cast<size_t>(f.kin)];
		const std::string id = a.id;
		WeaponDef d;
		d.id = a.id; d.name = a.name; d.text = a.signature;
		d.awakening = i <= static_cast<size_t>(kBosses) ? names[i - first] : "Echo Stance";
		d.trial = "Land three finishers in one fight without being hit"; d.trialGoal = 3; d.altFinisher = "Second Answer";
		for (int n = 0; n < 3; ++n) { d.light[n] = Fit(k.light[n], f, id + "_l" + static_cast<char>('1' + n)); }
		d.heavy = Fit(k.heavy, f, id + "_h"); d.finisher = Fit(k.finisher, f, id + "_f"); d.plunge = Fit(k.plunge, f, id + "_p");
		d.mods[0] = {"Keen", "Finishers deal 12% more", ModEffect::FinisherDamage, 1.12f};
		d.mods[1] = {"Steady", "Finishers restore 10 guard", ModEffect::GuardOnFinisher, 10.f};
		d.sound = f.sound; d.stanceYaw = f.stance; d.hands = f.hands;
		RangedTrial(static_cast<Weapon>(i), d);
		SignTrial(static_cast<Weapon>(i), d);
		ReedArm(static_cast<Weapon>(i), d);
		w.push_back(std::move(d));
	}
}
} // namespace ab
