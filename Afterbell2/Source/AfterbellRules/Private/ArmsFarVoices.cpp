// What each ranged weapon sounds like, what it leaves in the air, what the hand does with it, and its trial. The first eight have only the former:
// their arts and trials are in RangedSigns.cpp.
#include "ArmsFar.h"

namespace ab
{
namespace
{
struct Voice
{
	Weapon weapon;
	Hue trail; float broad, linger; Shed shed;           // the line behind what flies
	SoundLayer impact[3], release, ready, off;           // where it strikes, over the string, and the two of its art
	Hue glow;
	ArmHabit habit;
};
struct Test { Weapon weapon; const char* text; int goal; const char* finisher; Modifier mods[2]; };

const Voice kVoices[] = {
	// ---- Shortbows: thin and quick ----
	{Weapon::StreetShortbow, {2.4f, 1.3f, 0.8f}, 0.34f, 0.13f, Shed::None, {{"hit_string", 0.85f, 1.10f}, {"hit_wood", 0.35f, 1.30f}, {"clatter", 0.12f, 1.50f}}, {"grip_low", 0.18f, 1.60f}, {"react", 0.35f, 1.30f}, {"kick", 0.35f, 1.35f}, {3.2f, 1.8f, 1.0f}, {7.f, 1.2f, {0.f, 0.f, 3.f}, {0.f, 0.f, 24.f}, 1}},
	{Weapon::RoofSparrow, {3.0f, 1.9f, 1.1f}, 0.30f, 0.10f, Shed::None, {{"hit_string", 0.80f, 1.38f}, {"hit_stone", 0.30f, 1.60f}, {}}, {"slide", 0.22f, 1.90f}, {"vault", 0.45f, 1.45f}, {"dash", 0.50f, 1.60f}, {4.2f, 2.6f, 1.3f}, {5.f, 0.8f, {0.f, 2.f, 4.f}, {8.f, 0.f, 0.f}, 2}},
	{Weapon::Wicklighter, {4.2f, 2.1f, 0.6f}, 0.42f, 0.20f, Shed::Embers, {{"hit_string", 0.80f, 0.98f}, {"hit_wax", 0.45f, 1.10f}, {"fire", 0.22f, 1.60f}}, {"fire", 0.25f, 1.90f}, {"fire", 0.35f, 1.35f}, {"fire", 0.70f, 1.05f}, {5.2f, 2.4f, 0.6f}, {8.f, 1.6f, {2.f, 0.f, 3.f}, {-10.f, 0.f, 0.f}, 1}},
	{Weapon::ChoirString, {2.2f, 2.4f, 3.4f}, 0.36f, 0.24f, Shed::None, {{"hit_string", 0.90f, 0.80f}, {"bell", 0.20f, 1.90f}, {"hit_ice", 0.22f, 1.50f}}, {"string_deep", 0.35f, 1.80f}, {"bell", 0.40f, 1.50f}, {"bell", 0.75f, 1.00f}, {3.0f, 3.2f, 5.0f}, {6.f, 1.8f, {0.f, 0.f, 0.f}, {0.f, 6.f, 0.f}, 3}},
	{Weapon::Kingfisher, {0.5f, 2.6f, 3.4f}, 0.32f, 0.14f, Shed::Drops, {{"hit_string", 0.75f, 1.22f}, {"hit_water", 0.45f, 1.40f}, {"hit_reed", 0.25f, 1.45f}}, {"splash", 0.16f, 2.10f}, {"splash", 0.35f, 1.80f}, {"splash", 0.75f, 1.30f}, {0.7f, 3.4f, 4.6f}, {9.f, 0.7f, {0.f, 0.f, 2.f}, {-22.f, 0.f, 0.f}, 1}},
	{Weapon::Ternwing, {2.6f, 2.9f, 3.4f}, 0.28f, 0.12f, Shed::None, {{"hit_string", 0.80f, 1.50f}, {"hit_wind", 0.40f, 1.55f}, {}}, {"gale", 0.14f, 2.20f}, {"whistle", 0.28f, 1.75f}, {"dash", 0.45f, 2.00f}, {3.6f, 4.6f, 5.6f}, {6.f, 1.5f, {0.f, 3.f, 5.f}, {0.f, 0.f, -20.f}, 2}},
	// ---- Longbows and greatbows ----
	{Weapon::YewLongbow, {1.4f, 2.4f, 1.1f}, 0.40f, 0.18f, Shed::Leaves, {{"hit_string", 0.90f, 0.72f}, {"hit_wood", 0.45f, 0.95f}, {"knock", 0.18f, 1.10f}}, {"stick", 0.20f, 1.50f}, {"react", 0.35f, 0.90f}, {"string_deep", 0.45f, 1.35f}, {1.8f, 3.2f, 1.4f}, {9.f, 1.8f, {0.f, 0.f, 0.f}, {5.f, 0.f, 10.f}, 1}},
	{Weapon::WidowPine, {0.7f, 1.6f, 1.0f}, 0.46f, 0.16f, Shed::Leaves, {{"hit_wood", 0.90f, 0.78f}, {"hit_sap", 0.35f, 0.90f}, {"stick", 0.40f, 0.80f}}, {"string_deep", 0.30f, 0.74f}, {"knock", 0.40f, 0.75f}, {"deepknock", 0.75f, 1.05f}, {1.0f, 3.0f, 1.6f}, {10.f, 2.2f, {0.f, 0.f, -2.f}, {0.f, 0.f, 16.f}, 1}},
	{Weapon::CinderKite, {4.0f, 1.4f, 0.4f}, 0.52f, 0.26f, Shed::Embers, {{"hit_string", 0.80f, 0.86f}, {"hit_wax", 0.45f, 0.75f}, {"crack", 0.25f, 1.60f}}, {"gale", 0.25f, 1.60f}, {"gather", 0.45f, 1.30f}, {"rockfall", 0.55f, 1.55f}, {5.0f, 1.7f, 0.4f}, {7.f, 2.0f, {0.f, 0.f, 6.f}, {14.f, 0.f, 0.f}, 1}},
	{Weapon::Updraft, {1.0f, 3.0f, 2.8f}, 0.44f, 0.24f, Shed::None, {{"hit_string", 0.85f, 0.92f}, {"hit_wind", 0.60f, 0.80f}, {"hit_porcelain", 0.22f, 1.30f}}, {"gale", 0.32f, 1.15f}, {"gale", 0.35f, 1.70f}, {"gale", 0.65f, 0.95f}, {1.4f, 4.0f, 3.8f}, {6.f, 2.4f, {0.f, 0.f, 8.f}, {0.f, 8.f, 0.f}, 1}},
	{Weapon::RooksNest, {1.2f, 0.9f, 1.4f}, 0.42f, 0.15f, Shed::Petals, {{"hit_wood", 0.80f, 1.06f}, {"clatter", 0.40f, 1.15f}, {"hit_sap", 0.25f, 1.25f}}, {"clatter", 0.20f, 1.85f}, {"clatter", 0.35f, 1.40f}, {"hit_reed", 0.95f, 0.62f}, {3.0f, 1.8f, 2.4f}, {5.f, 0.9f, {0.f, 0.f, 1.f}, {0.f, 12.f, 0.f}, 3}},
	{Weapon::FinalWitness, {2.8f, 2.6f, 4.0f}, 0.38f, 0.28f, Shed::Ink, {{"hit_string", 0.95f, 0.64f}, {"hit_paper", 0.45f, 0.75f}, {"deepknock", 0.25f, 1.30f}}, {"wake", 0.18f, 1.80f}, {"owed", 0.60f, 1.05f}, {"guard_break", 0.45f, 1.15f}, {4.2f, 3.8f, 6.0f}, {11.f, 2.6f, {0.f, 0.f, 0.f}, {-8.f, 0.f, 0.f}, 1}},
	{Weapon::ShadeSeeker, {3.8f, 3.0f, 1.2f}, 0.58f, 0.24f, Shed::Sparks, {{"hit_iron", 0.80f, 1.20f}, {"hit_coin", 0.40f, 0.70f}, {"string_deep", 0.25f, 1.25f}}, {"crack", 0.22f, 0.75f}, {"mark", 0.55f, 0.80f}, {"arc", 0.75f, 0.85f}, {6.0f, 5.0f, 2.2f}, {8.f, 2.2f, {0.f, 0.f, 3.f}, {0.f, 0.f, -18.f}, 1}},
	{Weapon::FarShore, {1.6f, 2.8f, 3.6f}, 0.62f, 0.34f, Shed::Drops, {{"hit_string", 1.00f, 0.55f}, {"hit_water", 0.45f, 0.70f}, {"bell", 0.18f, 0.80f}}, {"whistle", 0.35f, 0.55f}, {"whistle", 0.45f, 0.85f}, {"wave", 0.70f, 0.95f}, {2.0f, 3.6f, 5.0f}, {10.f, 2.8f, {0.f, 0.f, 4.f}, {10.f, 0.f, 0.f}, 1}},
	// ---- Crossbows: short and hard ----
	{Weapon::WatchCrossbow, {2.2f, 1.7f, 1.0f}, 0.38f, 0.09f, Shed::None, {{"hit_wood", 0.85f, 1.18f}, {"hit_iron", 0.35f, 1.40f}, {"clack", 0.18f, 1.20f}}, {"clack", 0.30f, 0.95f}, {"latch", 0.45f, 1.40f}, {"bolt_seat", 0.50f, 1.25f}, {3.0f, 2.2f, 1.2f}, {8.f, 1.0f, {0.f, 0.f, 2.f}, {-12.f, 0.f, 0.f}, 1}},
	{Weapon::HindsLeap, {3.2f, 1.2f, 1.4f}, 0.36f, 0.30f, Shed::Petals, {{"hit_wood", 0.80f, 1.36f}, {"hit_paper", 0.35f, 1.35f}, {"clack", 0.15f, 1.65f}}, {"swing_light", 0.25f, 1.70f}, {"vault", 0.40f, 1.75f}, {"swing_light", 0.60f, 1.35f}, {4.4f, 1.5f, 1.8f}, {6.f, 0.9f, {0.f, 0.f, 5.f}, {10.f, 0.f, 0.f}, 2}},
	{Weapon::Broadside, {1.6f, 1.6f, 2.0f}, 0.70f, 0.12f, Shed::Smoke, {{"hit_iron", 0.95f, 0.80f}, {"finish_wood", 0.45f, 0.75f}, {"deepknock", 0.30f, 0.80f}}, {"deepknock", 0.40f, 1.20f}, {"bolt_seat", 0.60f, 0.75f}, {"rockfall", 0.70f, 1.15f}, {2.4f, 2.4f, 3.2f}, {9.f, 1.6f, {-3.f, 0.f, -2.f}, {0.f, 0.f, 0.f}, 1}},
	{Weapon::Hoarfang, {1.4f, 2.6f, 4.0f}, 0.44f, 0.22f, Shed::Snow, {{"hit_ice", 0.90f, 0.90f}, {"hit_wood", 0.30f, 1.55f}, {"frost", 0.25f, 1.45f}}, {"hit_ice", 0.25f, 1.80f}, {"frost", 0.45f, 1.55f}, {"finish_ice", 0.80f, 0.80f}, {1.8f, 3.6f, 5.6f}, {7.f, 1.1f, {0.f, 0.f, 0.f}, {0.f, 0.f, 26.f}, 1}},
	{Weapon::Oasis, {1.2f, 2.6f, 2.2f}, 0.48f, 0.18f, Shed::Drops, {{"hit_water", 0.80f, 1.00f}, {"hit_coin", 0.30f, 1.20f}, {"hit_wood", 0.35f, 0.98f}}, {"splash", 0.25f, 1.20f}, {"splash", 0.40f, 0.95f}, {"wave", 0.80f, 1.15f}, {1.4f, 3.6f, 3.2f}, {8.f, 2.0f, {0.f, 0.f, 4.f}, {-16.f, 0.f, 0.f}, 1}},
	{Weapon::HighTension, {3.6f, 1.4f, 0.8f}, 0.32f, 0.36f, Shed::Sparks, {{"hit_iron", 0.75f, 1.36f}, {"hit_wire", 0.45f, 0.90f}, {"winding", 0.18f, 1.40f}}, {"hit_wire", 0.30f, 1.40f}, {"winding", 0.55f, 1.15f}, {"string_deep", 0.70f, 0.62f}, {5.0f, 1.8f, 0.8f}, {6.f, 1.4f, {0.f, 0.f, 0.f}, {0.f, 0.f, 0.f}, 3}},
	// ---- Slings and the dart tube ----
	{Weapon::ShepherdsSling, {1.9f, 1.7f, 1.3f}, 0.40f, 0.10f, Shed::None, {{"hit_stone", 0.85f, 1.12f}, {"knock", 0.30f, 0.90f}, {}}, {"whirl", 0.20f, 1.60f}, {"react", 0.35f, 1.05f}, {"knock", 0.50f, 1.20f}, {2.6f, 2.2f, 1.5f}, {6.f, 1.4f, {0.f, 4.f, 0.f}, {0.f, 20.f, 0.f}, 2}},
	{Weapon::NestThief, {1.6f, 2.4f, 0.8f}, 0.50f, 0.14f, Shed::Leaves, {{"hit_paper", 0.75f, 0.85f}, {"hit_reed", 0.45f, 0.95f}, {"clatter", 0.22f, 1.80f}}, {"hit_reed", 0.25f, 1.75f}, {"clatter", 0.30f, 1.65f}, {"whirl", 0.65f, 1.90f}, {2.0f, 3.4f, 1.0f}, {5.f, 1.0f, {2.f, 0.f, 6.f}, {0.f, 0.f, 0.f}, 3}},
	{Weapon::CoalFinch, {4.4f, 1.3f, 0.3f}, 0.46f, 0.20f, Shed::Embers, {{"hit_stone", 0.80f, 1.36f}, {"fire", 0.30f, 1.45f}, {"crack", 0.22f, 1.30f}}, {"fire", 0.22f, 1.45f}, {"gather", 0.40f, 1.60f}, {"fire", 0.65f, 1.25f}, {5.4f, 1.6f, 0.3f}, {5.f, 0.6f, {0.f, 0.f, 8.f}, {0.f, 0.f, 0.f}, 2}},
	{Weapon::SaltWind, {3.0f, 3.0f, 2.8f}, 0.76f, 0.22f, Shed::Sand, {{"hit_stone", 0.65f, 1.60f}, {"hit_wind", 0.50f, 1.10f}, {"hit_glass", 0.18f, 1.50f}}, {"dry", 0.30f, 1.40f}, {"dry", 0.45f, 1.70f}, {"gale", 0.60f, 1.35f}, {3.8f, 3.8f, 3.6f}, {7.f, 1.6f, {0.f, 6.f, 2.f}, {0.f, 0.f, 0.f}, 1}},
	{Weapon::SeedVault, {2.4f, 1.6f, 1.0f}, 0.44f, 0.12f, Shed::Petals, {{"hit_sap", 0.80f, 0.90f}, {"hit_wood", 0.45f, 1.42f}, {"knock", 0.18f, 1.45f}}, {"hit_sap", 0.22f, 1.55f}, {"grip_low", 0.45f, 0.80f}, {"grab", 0.70f, 0.85f}, {1.4f, 3.2f, 1.2f}, {9.f, 1.2f, {3.f, 0.f, 5.f}, {0.f, 0.f, 0.f}, 1}},
	{Weapon::GullsLuck, {2.0f, 2.6f, 3.0f}, 0.36f, 0.16f, Shed::Drops, {{"hit_stone", 0.80f, 0.90f}, {"splash", 0.30f, 1.70f}, {"hit_porcelain", 0.20f, 1.60f}}, {"whistle", 0.16f, 1.30f}, {"splash", 0.30f, 1.55f}, {"hit_stone", 0.85f, 0.70f}, {2.4f, 3.4f, 4.4f}, {6.f, 0.8f, {0.f, 0.f, 9.f}, {0.f, 0.f, 0.f}, 1}},
	{Weapon::Minnow, {1.2f, 2.6f, 2.4f}, 0.22f, 0.12f, Shed::None, {{"hit_reed", 0.70f, 1.30f}, {"hit_water", 0.25f, 1.80f}, {}}, {"hit_reed", 0.20f, 1.95f}, {"blow", 0.35f, 1.70f}, {"splash", 0.60f, 1.45f}, {1.6f, 3.6f, 3.2f}, {8.f, 1.5f, {6.f, 0.f, 10.f}, {20.f, 0.f, 0.f}, 1}},
	// ---- Throwing knives ----
	{Weapon::CourierKnives, {2.6f, 2.2f, 1.8f}, 0.36f, 0.09f, Shed::None, {{"hit_steel", 0.70f, 1.45f}, {"hit_string", 0.30f, 1.60f}, {}}, {"swing_light", 0.18f, 1.85f}, {"latch", 0.35f, 1.75f}, {"swap", 0.45f, 1.50f}, {3.4f, 2.8f, 2.2f}, {5.f, 0.7f, {0.f, 0.f, 4.f}, {0.f, 0.f, 360.f}, 1}},
	{Weapon::GutterStar, {2.8f, 2.4f, 3.6f}, 0.40f, 0.13f, Shed::Sparks, {{"hit_steel", 0.70f, 1.20f}, {"hit_stone", 0.35f, 1.90f}, {"bell", 0.14f, 2.20f}}, {"whirl", 0.22f, 2.10f}, {"bell", 0.25f, 1.85f}, {"bell", 0.60f, 1.60f}, {3.6f, 3.2f, 5.0f}, {6.f, 1.2f, {0.f, 0.f, 3.f}, {0.f, 360.f, 0.f}, 1}},
	{Weapon::Flotsam, {0.7f, 1.9f, 3.0f}, 0.44f, 0.18f, Shed::Drops, {{"hit_iron", 0.65f, 1.70f}, {"hit_water", 0.45f, 1.20f}, {"hit_wood", 0.25f, 1.70f}}, {"splash", 0.18f, 1.60f}, {"splash", 0.40f, 1.15f}, {"wave", 0.45f, 1.60f}, {0.8f, 2.6f, 4.2f}, {7.f, 1.8f, {0.f, 5.f, 0.f}, {0.f, 0.f, 40.f}, 2}},
	{Weapon::AirLoom, {2.0f, 3.0f, 2.4f}, 0.24f, 0.40f, Shed::None, {{"hit_wire", 0.70f, 1.10f}, {"hit_string", 0.40f, 1.75f}, {}}, {"string_loose", 0.25f, 2.00f}, {"string_pull", 0.50f, 1.65f}, {"string_loose", 0.70f, 0.55f}, {2.4f, 4.2f, 3.2f}, {5.f, 1.6f, {0.f, 6.f, 0.f}, {0.f, 30.f, 0.f}, 2}},
	{Weapon::BlackGlass, {1.0f, 0.7f, 1.6f}, 0.48f, 0.12f, Shed::Glints, {{"hit_glass", 0.75f, 0.80f}, {"crack", 0.35f, 1.05f}, {"hit_stone", 0.22f, 1.25f}}, {"hit_glass", 0.18f, 1.90f}, {"hit_glass", 0.35f, 1.55f}, {"finish_glass", 0.80f, 0.90f}, {3.8f, 1.4f, 4.4f}, {8.f, 1.0f, {0.f, 0.f, 2.f}, {0.f, 0.f, 180.f}, 1}},
	{Weapon::Mourner, {1.1f, 1.1f, 1.5f}, 0.34f, 0.24f, Shed::Ink, {{"hit_steel", 0.65f, 0.92f}, {"hit_paper", 0.35f, 0.95f}, {"cage", 0.14f, 1.60f}}, {"wake", 0.14f, 2.20f}, {"bell", 0.30f, 0.70f}, {"cage", 0.60f, 0.85f}, {2.2f, 2.2f, 3.2f}, {12.f, 2.4f, {4.f, -4.f, 6.f}, {-30.f, 0.f, 0.f}, 1}},
	{Weapon::PaperCrane, {3.6f, 3.4f, 3.2f}, 0.52f, 0.26f, Shed::Petals, {{"hit_paper", 0.85f, 1.30f}, {"hit_steel", 0.30f, 1.75f}, {}}, {"hit_paper", 0.25f, 1.80f}, {"hit_paper", 0.45f, 1.60f}, {"swing_heavy", 0.60f, 1.80f}, {4.4f, 4.0f, 3.6f}, {6.f, 1.4f, {0.f, 0.f, 9.f}, {16.f, 0.f, 0.f}, 3}},
	// ---- Discs ----
	{Weapon::PottersWheel, {2.6f, 1.6f, 1.0f}, 0.50f, 0.16f, Shed::None, {{"hit_porcelain", 0.70f, 0.78f}, {"hit_bronze", 0.40f, 1.40f}, {}}, {"whirl", 0.25f, 0.85f}, {"latch", 0.40f, 1.10f}, {"parry", 0.45f, 1.45f}, {3.6f, 2.2f, 1.3f}, {6.f, 1.6f, {0.f, 0.f, 3.f}, {0.f, 360.f, 0.f}, 2}},
	{Weapon::BlueVein, {0.9f, 1.9f, 4.2f}, 0.46f, 0.24f, Shed::Snow, {{"hit_ice", 0.75f, 1.22f}, {"hit_steel", 0.35f, 1.05f}, {}}, {"frost", 0.20f, 1.90f}, {"slide", 0.45f, 1.70f}, {"slide", 0.70f, 1.15f}, {1.0f, 2.6f, 6.0f}, {8.f, 1.4f, {0.f, 0.f, -6.f}, {0.f, 60.f, 0.f}, 1}},
	{Weapon::SunDisk, {4.6f, 3.4f, 1.0f}, 0.68f, 0.22f, Shed::Glints, {{"hit_bronze", 0.75f, 0.92f}, {"hit_coin", 0.45f, 1.45f}, {"bell", 0.16f, 1.25f}}, {"mark", 0.22f, 0.70f}, {"mark", 0.40f, 1.90f}, {"arc", 0.60f, 1.35f}, {6.0f, 4.6f, 1.4f}, {7.f, 2.0f, {0.f, 0.f, 12.f}, {40.f, 0.f, 0.f}, 1}},
	{Weapon::MoonPool, {2.6f, 3.0f, 4.4f}, 0.56f, 0.32f, Shed::Drops, {{"hit_glass", 0.60f, 1.20f}, {"hit_water", 0.45f, 1.05f}, {"hit_bronze", 0.25f, 1.65f}}, {"arc", 0.14f, 1.90f}, {"echo", 0.35f, 1.40f}, {"echo", 0.65f, 0.90f}, {3.2f, 3.8f, 6.0f}, {9.f, 2.6f, {0.f, 0.f, 5.f}, {0.f, 180.f, 0.f}, 1}},
	// ---- Guns ----
	{Weapon::RoadCarbine, {3.0f, 1.9f, 1.0f}, 0.34f, 0.08f, Shed::Smoke, {{"hit_iron", 0.80f, 1.52f}, {"crack", 0.35f, 1.20f}, {}}, {"dry", 0.20f, 1.90f}, {"latch", 0.45f, 0.90f}, {"kick", 0.45f, 1.00f}, {3.8f, 2.4f, 1.2f}, {6.f, 0.9f, {0.f, 0.f, 3.f}, {14.f, 0.f, 0.f}, 1}},
	{Weapon::GateMusket, {3.2f, 2.4f, 1.8f}, 0.44f, 0.10f, Shed::Smoke, {{"hit_iron", 0.95f, 0.68f}, {"hit_stone", 0.50f, 0.80f}, {"crack", 0.25f, 0.80f}}, {"gates", 0.20f, 1.70f}, {"bolt_seat", 0.55f, 0.95f}, {"deepknock", 0.65f, 0.90f}, {4.0f, 3.0f, 2.0f}, {10.f, 1.8f, {-2.f, 0.f, 0.f}, {0.f, 0.f, 8.f}, 1}},
	{Weapon::RainBell, {1.8f, 2.4f, 3.8f}, 0.50f, 0.30f, Shed::Drops, {{"hit_iron", 0.80f, 1.00f}, {"bell", 0.35f, 1.10f}, {"hit_water", 0.25f, 0.90f}}, {"bell", 0.25f, 0.95f}, {"bell", 0.45f, 1.25f}, {"bell", 0.80f, 0.75f}, {2.4f, 3.2f, 5.2f}, {8.f, 2.0f, {0.f, 0.f, 2.f}, {0.f, 0.f, -14.f}, 1}},
};

constexpr ModEffect kSign = ModEffect::Sign, kKeep = ModEffect::SignGuard, kGain = ModEffect::SignCharge, kForce = ModEffect::SignForce;
const Test kTrials[] = {
	{Weapon::RoofSparrow, "Hit four foes straight out of a roll in one fight without being hurt", 4, "Off the Gutter", {{"Light landing", "The steady moment after a roll is 50% longer", kSign, 1.5f}, {"Tiles underfoot", "Each shot out of a roll restores 8 guard", kKeep, 8.f}}},
	{Weapon::Wicklighter, "Light four foes with an arrow through a flame in one fight, unhurt", 4, "Harbour Lights", {{"Long wick", "What a lit arrow sets alight burns 50% longer", kSign, 1.5f}, {"Passed along", "Every third lit arrow gives an echo charge", kGain, 3.f}}},
	{Weapon::ChoirString, "Silence two chants with a third arrow in one fight without being hurt", 2, "Full Rest", {{"Fermata", "The silence lasts 40% longer", kSign, 1.4f}, {"In time", "Every second chord gives an echo charge", kGain, 2.f}}},
	{Weapon::Kingfisher, "Mark three foes through the water in one fight without being hurt", 3, "Still Surface", {{"Clear water", "Whom the water showed stays marked 50% longer", kSign, 1.5f}, {"Patient bird", "Each picture struck restores 10 guard", kKeep, 10.f}}},
	{Weapon::Ternwing, "Hit three foes from the top of a jump in one fight, unhurt", 3, "Into the Wind", {{"Hollow bones", "The still moment begins on the way up, 40% longer", kSign, 1.5f}, {"Turn of the tern", "Each shot from up there restores 8 guard", kKeep, 8.f}}},
	{Weapon::WidowPine, "Nail down three cloaks from cover in one fight without being hurt", 3, "Black Needles", {{"Long nails", "The cloak holds 40% longer", kSign, 1.4f}, {"Resin", "Each cloak nailed down restores 10 guard", kKeep, 10.f}}},
	{Weapon::CinderKite, "Let four foes walk into the embers in one fight without being hurt", 4, "Evening Fires", {{"Slow embers", "The patch burns 40% longer", kSign, 1.4f}, {"Heavy tail", "The embers land 30% harder", kForce, 1.3f}}},
	{Weapon::Updraft, "Strike three foes behind cover from above in one fight, unhurt", 3, "Roof of Air", {{"Cold air", "Whoever it comes down on is stunned 60% longer", kSign, 1.6f}, {"Thermal", "Each arrow over a wall restores 10 guard", kKeep, 10.f}}},
	{Weapon::RooksNest, "Turn six heads with the nest in one fight without being hurt", 6, "Rookery", {{"Loud chicks", "The nest calls 40% longer", kSign, 1.4f}, {"Brood", "Every second nest gives an echo charge", kGain, 2.f}}},
	{Weapon::FinalWitness, "Knock down two pursuers after a rescue in one fight, unhurt", 2, "Testimony", {{"On the record", "After a rescue it stays ready 50% longer", kSign, 1.5f}, {"Sworn in", "Each pursuer brought down restores 15 guard", kKeep, 15.f}}},
	{Weapon::ShadeSeeker, "Hit three foes behind a flare in one fight without being hurt", 3, "Noonfall", {{"Long noon", "What the flare shows stays in sight 50% longer", kSign, 1.5f}, {"White heat", "Each flare restores 10 guard", kKeep, 10.f}}},
	{Weapon::FarShore, "Have the ferry answer three times in one fight without being hurt", 3, "Last Crossing", {{"Full ferry", "Nine arrows answer instead of seven", kSign, 9.f}, {"Fare paid", "Every second answer gives an echo charge", kGain, 2.f}}},
	{Weapon::HindsLeap, "Tie three ribbons out of a jump in one fight without being hurt", 3, "White Tail", {{"Long ribbon", "The ribbon flies 50% longer", kSign, 1.5f}, {"Spring", "Each ribbon tied restores 10 guard", kKeep, 10.f}}},
	{Weapon::Broadside, "Punch three shields into the next guard in one fight, unhurt", 3, "Boarding Action", {{"Double shot", "The shield stays aside 40% longer", kSign, 1.4f}, {"Splinters", "The shield strikes the next guard 40% harder", kForce, 1.4f}}},
	{Weapon::Hoarfang, "Root three foes where they stand in one fight without being hurt", 3, "Deep Frost", {{"Hard winter", "The ice holds 40% longer", kSign, 1.4f}, {"Rime", "Each foe rooted restores 10 guard", kKeep, 10.f}}},
	{Weapon::Oasis, "Wash five foes out of their places in one fight without being hurt", 5, "First Rain", {{"Deep well", "The water reaches 30% further", kSign, 1.3f}, {"Cool drink", "Each burst that moves somebody restores 10 guard", kKeep, 10.f}}},
	{Weapon::HighTension, "Tie down three foes in one fight without being hurt", 3, "Dead Line", {{"Steel line", "The tether holds 40% longer", kSign, 1.4f}, {"Counterweight", "Every second tether gives an echo charge", kGain, 2.f}}},
	{Weapon::NestThief, "Keep six foes busy with the pods in one fight without being hurt", 6, "Empty Nest", {{"Ripe pods", "The pods last 40% longer", kSign, 1.4f}, {"Crumbs", "Every third time gives an echo charge", kGain, 3.f}}},
	{Weapon::CoalFinch, "Burn four foes with the hopping ember in one fight, unhurt", 4, "Small Fire", {{"Glowing coal", "What the ember lights burns 40% longer", kSign, 1.4f}, {"Hot feathers", "The ember itself hits 60% harder", kForce, 1.6f}}},
	{Weapon::SaltWind, "Show five spirits with the salt in one fight without being hurt", 5, "White Shapes", {{"Strong wind", "The salt carries 30% further", kSign, 1.3f}, {"Old remedy", "Each burst that shows somebody restores 12 guard", kKeep, 12.f}}},
	{Weapon::SeedVault, "Catch four foes in the vines in one fight without being hurt", 4, "Late Harvest", {{"Old stock", "The vines hold 40% longer", kSign, 1.4f}, {"Green fingers", "Each foe caught restores 8 guard", kKeep, 8.f}}},
	{Weapon::GullsLuck, "Strike three foes off the water in one fight without being hurt", 3, "Eight Skips", {{"Flat stone", "The second blow is 40% heavier", kSign, 1.4f}, {"Good omen", "Every third stone off the water gives an echo charge", kGain, 3.f}}},
	{Weapon::Minnow, "Send foes after three false scouts without being hurt", 3, "Silver Side", {{"Shoal", "The scout wades on 50% longer", kSign, 1.5f}, {"Slippery", "Each scout restores 8 guard", kKeep, 8.f}}},
	{Weapon::GutterStar, "Send three investigators after a miss without being hurt", 3, "Falling Star", {{"Clear ring", "The ring carries 40% further", kSign, 1.4f}, {"Loose change", "Every third investigator gives an echo charge", kGain, 3.f}}},
	{Weapon::Flotsam, "Let four foes wade into floating blades in one fight, unhurt", 4, "High Water Mark", {{"Foxfire", "The mark stays 50% longer", kSign, 1.5f}, {"Slack water", "Each foe who wades in restores 8 guard", kKeep, 8.f}}},
	{Weapon::AirLoom, "Trip four foes over the thread in one fight without being hurt", 4, "Warp and Weft", {{"Long thread", "The thread spans 30% more", kSign, 1.3f}, {"Tight weave", "Each thread strung restores 8 guard", kKeep, 8.f}}},
	{Weapon::BlackGlass, "Let five foes step into the glass in one fight without being hurt", 5, "Obsidian Rain", {{"Slow to settle", "The glass lies there 40% longer", kSign, 1.4f}, {"Sharp edges", "The glass cuts 60% deeper", kForce, 1.6f}}},
	{Weapon::Mourner, "Still three hands unseen or from behind in one fight, unhurt", 3, "No Bell Tonight", {{"Long silence", "Hands and ropes stay still 40% longer", kSign, 1.4f}, {"Black ribbon", "Every second silence gives an echo charge", kGain, 2.f}}},
	{Weapon::PaperCrane, "Bring the crane down on three foes in one fight without being hurt", 3, "Thousandth Fold", {{"Wide wings", "It finds somebody 40% further from the spot", kSign, 1.4f}, {"Sharp crease", "It comes down 20% harder", kForce, 1.2f}}},
	{Weapon::PottersWheel, "Catch the disc on time five times in one fight without being hurt", 5, "Centred Clay", {{"Steady hands", "The moment of the catch is 40% longer", kSign, 1.4f}, {"Wet clay", "Each catch on time restores 6 guard", kKeep, 6.f}}},
	{Weapon::BlueVein, "Cut four foes at the ankles in one fight without being hurt", 4, "Thin Ice", {{"Black ice", "Off the snow the disc slides half as far again", kSign, 1.5f}, {"Cold edge", "Each slide that strikes restores 8 guard", kKeep, 8.f}}},
	{Weapon::SunDisk, "Blind four archers in one fight without being hurt", 4, "High Noon", {{"Polished", "The glare lasts 40% longer", kSign, 1.4f}, {"Midday", "Every third glare gives an echo charge", kGain, 3.f}}},
	{Weapon::MoonPool, "Hit four foes with the reflection in one fight without being hurt", 4, "Second Moon", {{"Two moons", "The reflection splits once more", kSign, 2.f}, {"Full moon", "The reflection strikes 25% harder", kForce, 1.25f}}},
};
} // namespace

void Far::Voices(ArmBook& b)
{
	for (const Voice& v : kVoices)
	{
		Accent& a = b.Of(v.weapon).accent;
		a.own = true;
		a.trail = v.trail; a.broad = v.broad; a.linger = v.linger; a.shed = v.shed;
		for (int i = 0; i < 3; ++i) { a.impact[i] = v.impact[i]; }
		a.release = v.release; a.ready = v.ready; a.off = v.off; a.glow = v.glow; a.habit = v.habit;
	}
	for (const Test& t : kTrials)
	{
		OwnTrial& o = b.Of(t.weapon).trial;
		o.text = t.text; o.goal = t.goal; o.finisher = t.finisher;
		for (int i = 0; i < 2; ++i) { o.mods[i] = t.mods[i]; }
	}
}
} // namespace ab
