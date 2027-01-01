#include "ab/Ranged.h"
#include <iterator>

namespace ab
{
namespace
{
const AmmoDef kAmmo[] = {
	{"none", "", "", 0, 0, 0, 0, false},
	{"arrow", "Arrow", "Arrows", 24, 12, 6, 4, true}, {"bolt", "Bolt", "Bolts", 12, 6, 4, 5, true}, {"knife", "Knife", "Knives", 6, 4, 2, 6, true},
	{"stone", "Stone", "Stones", 20, 20, 10, 1, false}, {"shot", "Shot", "Shot", 10, 0, 4, 12, false}, {"dart", "Dart", "Darts", 12, 6, 4, 4, true}};
static_assert(std::size(kAmmo) == static_cast<size_t>(kAmmos));

const char* const kStyleNames[] = {"", "Shortbow", "Bow", "Longbow", "Greatbow", "Crossbow", "Musket", "Sling", "Throwing blades", "Chakram", "Dart tube"};
const char* const kStyleTexts[] = {"",
	"Quick to draw, on foot and in the saddle.",
	"Hold for a full draw. A short pull falls short.",
	"Slow. A full draw held still hits hardest and flies furthest.",
	"Slowest of all. A full draw goes through the first body.",
	"Hold the aim while walking. Wind it before every bolt.",
	"One shot, then four steps to load it. Everyone nearby hears it.",
	"Whirl and let go. A stone for the guard, or a noise beside him.",
	"Quick at close range. A second blade follows faster than the first.",
	"Flies out, cuts on both ways and comes back to the hand.",
	"Hardly hurts and hardly makes a sound. An unaware guard falls asleep."};
static_assert(std::size(kStyleNames) == static_cast<size_t>(kStyles) && std::size(kStyleTexts) == static_cast<size_t>(kStyles));

RangedDef Family(const std::string& f)
{
	RangedDef d;
	if (f == "Shortbow")
	{
		d.style = Style::Shortbow; d.ammo = Ammo::Arrow; d.raise = 0.14f; d.draw = 0.42f; d.recover = 0.22f; d.control = 0.72f; d.speed = 4300.f; d.fall = 900.f; d.reach = 3400.f;
		d.damage = 24.f; d.guard = 10.f; d.sway = 1.5f; d.settle = 0.55f; d.quiet = 2200.f; d.report = 240.f; d.steady = 0.10f; d.mounted = true;
	}
	else if (f == "Bow")
	{
		d.style = Style::Bow; d.ammo = Ammo::Arrow; d.raise = 0.18f; d.draw = 0.62f; d.recover = 0.30f; d.control = 0.55f; d.speed = 5000.f; d.fall = 800.f; d.reach = 4600.f;
		d.damage = 32.f; d.guard = 14.f; d.sway = 1.4f; d.settle = 0.75f; d.quiet = 3200.f; d.report = 260.f; d.steady = 0.15f;
	}
	else if (f == "Longbow")
	{
		d.style = Style::Longbow; d.ammo = Ammo::Arrow; d.raise = 0.26f; d.draw = 1.05f; d.recover = 0.42f; d.control = 0.30f; d.speed = 6200.f; d.fall = 700.f; d.reach = 7600.f;
		d.damage = 50.f; d.guard = 22.f; d.push = 130.f; d.sway = 1.8f; d.settle = 0.90f; d.quiet = 5500.f; d.report = 320.f; d.steady = 0.30f; d.armour = 0.45f;
	}
	else if (f == "Greatbow")
	{
		d.style = Style::Greatbow; d.ammo = Ammo::Arrow; d.raise = 0.34f; d.draw = 1.35f; d.recover = 0.55f; d.control = 0.18f; d.speed = 6800.f; d.fall = 620.f; d.reach = 9000.f;
		d.damage = 70.f; d.guard = 38.f; d.push = 240.f; d.sway = 2.2f; d.settle = 1.10f; d.quiet = 4500.f; d.report = 520.f; d.steady = 0.30f; d.armour = 0.70f; d.pierce = 1;
	}
	else if (f == "Crossbow")
	{
		d.style = Style::Crossbow; d.ammo = Ammo::Bolt; d.raise = 0.22f; d.recover = 0.35f; d.control = 0.78f; d.speed = 6800.f; d.fall = 480.f; d.reach = 5200.f;
		d.damage = 46.f; d.guard = 24.f; d.push = 140.f; d.sway = 0.9f; d.settle = 0.50f; d.quiet = 3000.f; d.report = 420.f; d.steady = 0.10f; d.armour = 0.65f;
		d.stages = 2; d.stage[0] = 0.75f; d.stage[1] = 0.35f; d.part[0] = "Span"; d.part[1] = "Seat the bolt";
	}
	else if (f == "Musket")
	{
		d.style = Style::Musket; d.ammo = Ammo::Shot; d.raise = 0.30f; d.recover = 0.50f; d.control = 0.35f; d.speed = 14000.f; d.fall = 160.f; d.reach = 7000.f;
		d.damage = 95.f; d.guard = 55.f; d.push = 320.f; d.sway = 1.7f; d.settle = 0.80f; d.quiet = 0.f; d.report = 5200.f; d.steady = 0.10f; d.armour = 1.f;
		d.stages = 4; d.stage[0] = 0.70f; d.stage[1] = 0.55f; d.stage[2] = 0.80f; d.stage[3] = 0.50f; d.part[0] = "Powder"; d.part[1] = "Ball"; d.part[2] = "Ram"; d.part[3] = "Prime";
	}
	else if (f == "Sling" || f == "Coin sling")
	{
		d.style = Style::Sling; d.ammo = Ammo::Stone; d.raise = 0.12f; d.draw = 0.55f; d.recover = 0.25f; d.control = 0.62f; d.speed = 3000.f; d.fall = 1100.f; d.reach = 2600.f;
		d.damage = 14.f; d.guard = 24.f; d.push = 160.f; d.sway = 1.9f; d.settle = 0.60f; d.quiet = 900.f; d.report = 200.f; d.armour = 0.30f; d.blunt = true;
	}
	else if (f == "Throwing knives")
	{
		d.style = Style::Thrown; d.ammo = Ammo::Knife; d.raise = 0.10f; d.draw = 0.16f; d.recover = 0.26f; d.control = 0.88f; d.speed = 2900.f; d.fall = 850.f; d.reach = 1700.f;
		d.damage = 17.f; d.guard = 6.f; d.push = 50.f; d.sway = 0.8f; d.settle = 0.35f; d.quiet = 1300.f; d.report = 160.f; d.steady = 0.10f; d.armour = 0.20f; d.mounted = true;
	}
	else if (f == "Chakram")
	{
		d.style = Style::Chakram; d.raise = 0.14f; d.draw = 0.24f; d.recover = 0.30f; d.control = 0.76f; d.speed = 2300.f; d.fall = 0.f; d.reach = 1500.f;
		d.damage = 22.f; d.guard = 12.f; d.push = 70.f; d.sway = 1.0f; d.settle = 0.40f; d.quiet = 1200.f; d.report = 260.f; d.steady = 0.10f; d.armour = 0.30f; d.pierce = 2;
	}
	else if (f == "Dart tube")
	{
		// Quiet and light, but in an open fight no more of a toy than a sling.
		d.style = Style::Tube; d.ammo = Ammo::Dart; d.raise = 0.18f; d.draw = 0.14f; d.recover = 0.50f; d.control = 0.80f; d.speed = 3200.f; d.fall = 520.f; d.reach = 1900.f;
		d.damage = 11.5f; d.guard = 9.f; d.push = 40.f; d.sway = 0.9f; d.settle = 0.45f; d.quiet = 1600.f; d.report = 90.f; d.armour = 0.30f; d.blunt = true;
	}
	return d;
}

std::vector<RangedDef> Make()
{
	std::vector<RangedDef> all;
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		const ArmEntry& a = GetArm(w);
		RangedDef d = Family(a.family);
		// Rarer work is a little stronger. The first eight are tuned by hand.
		if (CoreIndex(w) < 0) { d.damage *= 1.f + 0.05f * static_cast<float>(a.rarity); d.guard *= 1.f + 0.05f * static_cast<float>(a.rarity); }
		switch (w)
		{
		case Weapon::RoadCarbine:
			// Short, light and wild. The only one that can be used and loaded in the saddle.
			d.raise = 0.20f; d.control = 0.58f; d.damage = 74.f; d.guard = 38.f; d.sway = 2.3f; d.settle = 0.55f; d.reach = 5200.f; d.report = 4600.f; d.mounted = true;
			d.stage[0] = 0.55f; d.stage[1] = 0.45f; d.stage[2] = 0.60f; d.stage[3] = 0.45f;
			break;
		case Weapon::GateMusket:
			d.raise = 0.42f; d.control = 0.22f; d.damage = 108.f; d.guard = 70.f; d.sway = 1.2f; d.settle = 0.95f; d.reach = 8200.f; d.report = 5600.f;
			d.stage[0] = 0.80f; d.stage[1] = 0.65f; d.stage[2] = 0.95f; d.stage[3] = 0.55f;
			break;
		// Whoever throws more often throws lighter, and a disc that only dazzles is ground sharper for it.
		case Weapon::PottersWheel: d.damage *= 0.95f; break;
		case Weapon::SunDisk: d.damage *= 1.14f; d.armour = 0.48f; break;
		case Weapon::RainBell: d.damage = 88.f; d.guard = 52.f; d.sway = 1.5f; d.report = 5000.f; break;
		default: break;
		}
		all.push_back(d);
	}
	return all;
}
} // namespace

const AmmoDef& GetAmmo(Ammo a) { return kAmmo[a < Ammo::Count ? static_cast<int>(a) : 0]; }
const RangedDef& GetRanged(Weapon w)
{
	static const std::vector<RangedDef> all = Make();
	static const RangedDef none;
	return w < Weapon::Count ? all[static_cast<size_t>(w)] : none;
}
const char* StyleName(Style s) { return kStyleNames[s < Style::Count ? static_cast<int>(s) : 0]; }
const char* StyleText(Style s) { return kStyleTexts[s < Style::Count ? static_cast<int>(s) : 0]; }
int CoreIndex(Weapon w)
{
	static const Weapon core[kCoreRanged] = {Weapon::StreetShortbow, Weapon::YewLongbow, Weapon::WatchCrossbow, Weapon::CourierKnives, Weapon::ShepherdsSling, Weapon::RoadCarbine, Weapon::GateMusket, Weapon::RainBell};
	for (int i = 0; i < kCoreRanged; ++i) { if (core[i] == w) { return i; } }
	return -1;
}

const char* AlsoFrom(Weapon w)
{
	switch (w)
	{
	case Weapon::RoadCarbine: return "Or the armory of the Black Crucible, Ash Steps";
	case Weapon::GateMusket: return "Or the gunsmith, Ash Steps, for silver";
	default: return "";
	}
}
const char* FateText(Fate f)
{
	switch (f)
	{
	case Fate::Empty: return "None left";
	case Fate::Unloaded: return "Not loaded";
	case Fate::Far: return "Too far";
	case Fate::Cover: return "Blocked";
	case Fate::Turned: return "Armor turns it";
	case Fate::Hit: return "Hit";
	case Fate::Break: return "Breaks the guard";
	case Fate::Kill: return "Defeats";
	case Fate::Quiet: return "Quiet";
	case Fate::Lure: return "Will be heard";
	default: return "";
	}
}

void RangedTrial(Weapon w, WeaponDef& d)
{
	if (!IsRanged(w) || w == Weapon::HushBow) { return; }
	d.trial = "Land three full shots in one fight without being hit"; d.trialGoal = 3;
	d.mods[0] = {"Keen", "Full, steady shots deal 12% more", ModEffect::FinisherDamage, 1.12f};
	d.mods[1] = {"Even breath", "A full, steady hit restores 10 guard", ModEffect::GuardOnFinisher, 10.f};
	switch (w)
	{
	case Weapon::StreetShortbow: d.trial = "Strike four foes in one ride at a gallop"; d.trialGoal = 4; break;
	case Weapon::YewLongbow: d.trial = "Defeat a foe forty meters away with planted feet"; d.trialGoal = 40; break;
	case Weapon::WatchCrossbow: d.trial = "Roll aside and strike with the bolt you kept, three times in a row"; d.trialGoal = 3; break;
	case Weapon::CourierKnives: d.trial = "Take back three knives from quiet hits without being seen"; d.trialGoal = 3; break;
	case Weapon::ShepherdsSling: d.trial = "Lure a guard with one stone and stagger him with the next, twice"; d.trialGoal = 2; break;
	case Weapon::RoadCarbine: d.trial = "Brake and strike from the saddle, three times in a row"; d.trialGoal = 3; break;
	case Weapon::GateMusket: d.trial = "Break two guards in one fight, one shot each"; d.trialGoal = 2; break;
	case Weapon::RainBell: d.trial = "Defeat two foes in one fight with the second ring"; d.trialGoal = 2; break;
	default: break;
	}
}
} // namespace ab
