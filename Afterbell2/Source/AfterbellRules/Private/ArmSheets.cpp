// The book of weapons: who fills it, what the rest of a row falls back to, and how far each of them is.
#include "Arms.h"
#include "ab/Arsenal.h"
#include "ab/Ranged.h"

namespace ab
{
namespace
{
/** A number of its own for every weapon, 0..1. */
float Own(Weapon w, uint32_t salt) { return static_cast<float>((static_cast<uint32_t>(w) * 2654435761u + salt * 40503u) >> 8 & 1023u) / 1023.f; }

struct Voice { Hue hue; const char* hit; Shed shed; };
/** What a region leaves in the air and in the ear. */
const Voice& VoiceOf(Region r)
{
	static const Voice all[] = {
		{{2.6f, 1.7f, 1.0f}, "hit_bronze", Shed::None}, {{1.1f, 2.4f, 1.2f}, "hit_wood", Shed::None}, {{0.8f, 1.9f, 3.0f}, "hit_water", Shed::None},
		{{3.6f, 1.3f, 0.5f}, "hit_wax", Shed::None}, {{1.7f, 2.4f, 3.2f}, "hit_ice", Shed::None}, {{1.4f, 2.8f, 2.7f}, "hit_string", Shed::None},
		{{1.5f, 2.6f, 1.6f}, "hit_reed", Shed::None}, {{3.1f, 2.1f, 0.9f}, "hit_coin", Shed::None}, {{2.7f, 1.0f, 0.9f}, "hit_stone", Shed::None},
		{{2.9f, 1.3f, 1.8f}, "hit_sap", Shed::None}, {{2.2f, 2.5f, 3.0f}, "hit_glass", Shed::None}, {{1.9f, 1.7f, 3.4f}, "hit_paper", Shed::None}};
	return all[static_cast<int>(r) < kRegions ? static_cast<size_t>(r) : 0u];
}

/** What a weapon has before anybody has worked on it: its family's voice at a pitch of its own, over a trace of the place it comes from. */
Accent Borrowed(Weapon w)
{
	const Voice& v = VoiceOf(GetArm(w).region);
	const char* sound = GetFamily(w).sound;
	Accent a;
	if (static_cast<int>(w) > kBosses)
	{
		const float k = 0.85f + 0.3f * Own(w, 3u);
		a.trail = {v.hue.r * k, v.hue.g * (1.85f - k), v.hue.b * (0.7f + 0.3f * k)};
	}
	a.glow = {a.trail.r * 1.25f, a.trail.g * 1.25f, a.trail.b * 1.25f};
	const int i = static_cast<int>(w);
	const float golden = 0.618034f * static_cast<float>(i);
	a.impact[0] = {nullptr, 0.9f, i <= kBosses ? 1.f : 0.90f + 0.20f * (golden - std::floor(golden))};
	static const std::vector<std::string> own = [] { std::vector<std::string> n; for (int k = 0; k < kWeapons; ++k) { n.push_back(std::string("hit_") + GetFamily(static_cast<Weapon>(k)).sound); } return n; }();
	a.impact[0].sound = own[static_cast<size_t>(i)].c_str();
	if (i > kBosses && own[static_cast<size_t>(i)] != v.hit) { a.impact[1] = {v.hit, 0.28f, 1.12f}; }
	a.ready = {"mark", 0.5f, 1.35f + 0.25f * Own(w, 5u)};
	a.off = {"react", 0.55f, 0.95f + 0.2f * Own(w, 7u)};
	(void)sound;
	return a;
}

/** Two ways in which a mastered signature can pay, chosen by what the family is short of. */
void FamilyMods(Weapon w, Modifier (&m)[2])
{
	static const Modifier guard = {"Settled", "Its art restores 10 guard", ModEffect::SignGuard, 10.f}, quick = {"Flowing", "The swing after its art is 25% quicker", ModEffect::SignHaste, 1.25f},
		charge = {"Resounding", "Every third time its art goes off it gives an echo charge", ModEffect::SignCharge, 3.f}, force = {"Heavy hand", "What its art strikes takes 20% more", ModEffect::SignForce, 1.20f};
	switch (KinOf(w))
	{
	case Weapon::TollGlaive: case Weapon::BriarSpear: case Weapon::OarOfNight: case Weapon::MasonStaff: m[0] = guard; m[1] = quick; break;
	case Weapon::AnchorAxe: case Weapon::CinderMaul: m[0] = force; m[1] = guard; break;
	case Weapon::SpindleKnives: case Weapon::RegentSwords: case Weapon::DustFans: m[0] = quick; m[1] = charge; break;
	case Weapon::FrostShield: m[0] = guard; m[1] = charge; break;
	case Weapon::HushBow: m[0] = charge; m[1] = guard; break;
	default: m[0] = quick; m[1] = guard; break;
	}
}

std::vector<ArmSheet> MakeBook()
{
	ArmBook b;
	CoreRanged(b);
	ArmsExamples(b);
	ArmsFirst(b);
	ArmsSecond(b);
	ArmsFar(b);
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		ArmSheet& s = b.Of(w);
		const Accent basic = Borrowed(w);
		if (!s.accent.own) { s.accent = basic; }
		else
		{
			// Whatever a filler leaves out is the region's and the family's.
			const Hue none;
			const auto Unset = [&none](const Hue& h) { return h.r == none.r && h.g == none.g && h.b == none.b; };
			if (Unset(s.accent.trail)) { s.accent.trail = basic.trail; }
			if (Unset(s.accent.glow)) { s.accent.glow = {s.accent.trail.r * 1.25f, s.accent.trail.g * 1.25f, s.accent.trail.b * 1.25f}; }
			if (!s.accent.impact[0].sound[0]) { for (int k = 0; k < 3; ++k) { s.accent.impact[k] = basic.impact[k]; } }
			if (!s.accent.ready.sound[0]) { s.accent.ready = basic.ready; }
			if (!s.accent.off.sound[0]) { s.accent.off = basic.off; }
		}
	}
	return b.all;
}
} // namespace

const ArmSheet& SheetOf(Weapon w)
{
	static const std::vector<ArmSheet> all = MakeBook();
	static const ArmSheet none;
	return w < Weapon::Count ? all[static_cast<size_t>(w)] : none;
}
Weapon& Muted() { static Weapon w = Weapon::Count; return w; }
const MeleeSign& MeleeOf(Weapon w)
{
	static const MeleeSign none;
	return w >= Weapon::Count || w == Muted() || IsRanged(w) ? none : SheetOf(w).sign;
}
const RangedSign& Sign(Weapon w)
{
	static const RangedSign none;
	return w >= Weapon::Count || w == Muted() || !IsRanged(w) ? none : SheetOf(w).shot;
}
std::vector<std::string>& WorldTags() { static std::vector<std::string> all = ThingsKnown(); return all; }

Cover CoverOf(Weapon w)
{
	Cover c;
	if (w >= Weapon::Count) { return c; }
	const ArmSheet& s = SheetOf(w);
	const bool ranged = IsRanged(w), real = ranged ? s.shot.Any() : s.sign.Any();
	c.asks = ranged ? s.shot.asks : s.sign.asks;
	const bool known = std::find(WorldTags().begin(), WorldTags().end(), c.asks) != WorldTags().end();
	c.known = !c.asks[0] || known;
	if (static_cast<int>(w) <= kBosses) { c.state = Cover::State::Transforms; c.look = c.accent = c.trial = true; return c; }
	const bool waits = ranged ? s.shot.waits : s.sign.waits;
	c.state = !real ? Cover::State::Missing : waits && !known ? Cover::State::Waits : Cover::State::Real;
	// The core of the ranged weapons was made by hand before there was a book.
	const bool core = ranged && CoreIndex(w) >= 0;
	c.look = core || s.look != nullptr; c.accent = core || s.accent.own; c.trial = core || s.trial.text != nullptr;
	return c;
}
const char* SignNote(Weapon w)
{
	const Cover c = CoverOf(w);
	switch (c.state)
	{
	case Cover::State::Missing: return "Not there yet: for now it fights like the rest of its family.";
	case Cover::State::Waits: return "Not there yet: the thing in the world that it works on is still to come.";
	case Cover::State::Real: return c.known ? "" : "Its use in a fight is there. The part that works on the world is still to come.";
	default: return "";
	}
}
std::vector<Weapon> OnShelf(Shelf s)
{
	std::vector<Weapon> v;
	for (int i = kBosses + 1; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		// The coin sling comes with the melee of the second shore, as in the catalogue.
		const bool far = GetArm(w).ranged;
		const Shelf at = far ? Shelf::Ranged : FarShore(GetArm(w).region) ? Shelf::Second : Shelf::First;
		if (at == s && !(far && CoreIndex(w) >= 0)) { v.push_back(w); }
	}
	return v;
}

std::string WeaponList()
{
	int real = 0, waits = 0, missing = 0, world = 0, look = 0, sound = 0;
	for (int i = 0; i < kWeapons; ++i)
	{
		const Cover c = CoverOf(static_cast<Weapon>(i));
		real += c.Works() ? 1 : 0; waits += c.state == Cover::State::Waits ? 1 : 0; missing += c.state == Cover::State::Missing ? 1 : 0;
		world += c.known ? 0 : 1; look += c.look ? 1 : 0; sound += c.accent ? 1 : 0;
	}
	const auto N = [](int n) { return std::to_string(n); };
	std::string s = "# Weapons\n\nWritten by `tool_weapons` from the tables and the code. Do not edit it by hand.\n\n";
	s += "Of " + N(kWeapons) + " weapons " + N(real) + " do what their line says, " + N(waits) + " wait for a thing in the world, and " + N(missing) + " still fight like the rest of their family. ";
	s += N(look) + " have a shape of their own and " + N(sound) + " a colour, a habit and a sound of their own. " + N(world) + " ask the world for something it does not have yet.\n";
	const auto Table = [&](const char* title, const std::vector<Weapon>& list)
	{
		s += std::string("\n## ") + title + "\n\n| Weapon | Family | Region | Source | What it does | State | Asks for | Shape | Accent | Trial |\n|---|---|---|---|---|---|---|---|---|---|\n";
		static const char* states[] = {"Transforms", "Works", "Waits for the world", "Missing"};
		for (const Weapon w : list)
		{
			const ArmEntry& a = GetArm(w);
			const Cover c = CoverOf(w);
			s += std::string("| ") + a.name + " | " + a.family + " | " + GetRegion(a.region).name + " | " + a.source + " | " + a.signature + " | " + states[static_cast<int>(c.state)];
			s += std::string(" | ") + c.asks + (c.known ? "" : " (not yet)") + " | " + (c.look ? "own" : "family") + " | " + (c.accent ? "own" : "region") + " | " + (c.trial ? "own" : "family") + " |\n";
		}
	};
	std::vector<Weapon> first, core;
	for (int i = 0; i < kWeapons; ++i) { const Weapon w = static_cast<Weapon>(i); if (i <= kBosses) { first.push_back(w); } else if (IsRanged(w) && CoreIndex(w) >= 0) { core.push_back(w); } }
	Table("Refrain and the trophies", first);
	Table("The first eight bows and guns", core);
	Table("Melee weapons of the first shore", OnShelf(Shelf::First));
	Table("Melee weapons of the second shore, and the coin sling", OnShelf(Shelf::Second));
	Table("Bows, guns and what is thrown", OnShelf(Shelf::Ranged));
	return s;
}

bool PlainTrial(Weapon w) { return static_cast<int>(w) > kBosses && !(IsRanged(w) && CoreIndex(w) >= 0) && !SheetOf(w).trial.text && !CoverOf(w).Works(); }
void SignTrial(Weapon w, WeaponDef& d)
{
	if (static_cast<int>(w) <= kBosses || (IsRanged(w) && CoreIndex(w) >= 0)) { return; }
	const ArmSheet& s = SheetOf(w);
	if (CoverOf(w).state == Cover::State::Real)
	{
		// The family's trial: as often as three times, or twice with something slow, in one fight and unhurt.
		const bool slow = d.hands == 2 || IsRanged(w);
		d.trial = slow ? "Let its art go off three times in one fight without being hurt" : "Let its art go off five times in one fight without being hurt";
		d.trialGoal = slow ? 3 : 5;
		FamilyMods(w, d.mods);
	}
	if (s.trial.text) { d.trial = s.trial.text; d.trialGoal = std::max(s.trial.goal, 1); }
	if (s.trial.finisher) { d.altFinisher = s.trial.finisher; }
	for (int i = 0; i < 2; ++i) { if (s.trial.mods[i].name) { d.mods[i] = s.trial.mods[i]; } }
}
} // namespace ab
