#include "ab/East.h"
#include "ab/Cast.h"
#include "ab/Game.h"

// Where the armor of the old schools comes from. Nothing else has to know: twice a second this looks at what has been done, and hands over what lay there.
// So whoever comes back with an older game gets what he has already earned.
namespace ab
{
namespace
{
constexpr float kReach = 200.f;
constexpr int kBoxKey = -760000;
} // namespace

const EastPlace& GetEast(int i)
{
	using S = ArmorSet; using G = GearSlot; using W = EastWay;
	static const EastPlace t[kEastPlaces] = {
		// The great armor, in and round the first city.
		{S::Benikura, G::Head, W::Freed, "potters-yard", "Worn by the captain of Potters' Yard, Crownreach", 0.f, 0.f, 0.f, 0},
		{S::Benikura, G::Bracers, W::Watch, "market-watch", "Carried by the market watch, up the first street in Crownreach", 0.f, 0.f, 0.f, 0},
		{S::Benikura, G::Boots, W::Chest, "east-tollhouse", "Strongbox of East Tollhouse, Crownreach", 0.f, 0.f, 0.f, 0},
		{S::Benikura, G::Chest, W::Guardian, "bellkeeper", "Kept by the Bellkeeper, Crownreach", 0.f, 0.f, 0.f, 0},
		// The general, behind the strongest walls of the near shore.
		{S::Tsukihara, G::Head, W::Chest, "crown-vault", "Strongbox of Crown Vault, Hanging Court", 0.f, 0.f, 0.f, 0},
		{S::Tsukihara, G::Bracers, W::Chest, "hollow-cedar", "Strongbox of Hollow Cedar, Cedar Vale", 0.f, 0.f, 0.f, 0},
		{S::Tsukihara, G::Boots, W::Chest, "north-arsenal", "Strongbox of North Arsenal, Drowned Harbor", 0.f, 0.f, 0.f, 0},
		{S::Tsukihara, G::Chest, W::Chest, "avalanche-wall", "Strongbox of Avalanche Wall, White Crown", 0.f, 0.f, 0.f, 0},
		// The ronin: four captains have won it from him, piece by piece.
		{S::Nagare, G::Head, W::Freed, "beech-blind", "Won at dice by the captain of Beech Blind, Cedar Vale", 0.f, 0.f, 0.f, 0},
		{S::Nagare, G::Bracers, W::Freed, "rope-mill", "Won at dice by the captain of Rope Mill, Cedar Vale", 0.f, 0.f, 0.f, 0},
		{S::Nagare, G::Boots, W::Freed, "salt-pier", "Won at dice by the captain of Salt Pier, Drowned Harbor", 0.f, 0.f, 0.f, 0},
		{S::Nagare, G::Chest, W::Freed, "stag-crossing", "Won at dice by the captain of Stag Crossing, Cedar Vale", 0.f, 0.f, 0.f, 0},
		// The shinobi, where only a climber or a thief gets to. The first piece stands by the first street.
		{S::Sumikage, G::Head, W::Shrine, "Among crates on the flat-roofed hall", "At the hidden shrine on the flat-roofed hall, Crownreach. The Veiled watch it", 0.f, 0.f, 0.f, 0},
		{S::Sumikage, G::Bracers, W::Box, "", "In an old armor box by the Upper Market Shrine, Crownreach", 10.5f, -103.f, 200.f, 0},
		{S::Sumikage, G::Boots, W::Shrine, "At the very top of the bell tower", "At the hidden shrine on top of the bell tower, Crownreach", 0.f, 0.f, 0.f, 0},
		{S::Sumikage, G::Chest, W::Chest, "lantern-quay", "Strongbox of Lantern Quay, Crownreach", 0.f, 0.f, 0.f, 0},
		// The master: hidden places along the harbor.
		{S::Zakuro, G::Head, W::Shrine, "Under the arch behind the Regent's court", "At the hidden shrine behind the Regent's court, Drowned Harbor", 0.f, 0.f, 0.f, 0},
		{S::Zakuro, G::Bracers, W::Shrine, "On the crooked jetty among the wrecks", "At the hidden shrine among the wrecks, Drowned Harbor", 0.f, 0.f, 0.f, 0},
		{S::Zakuro, G::Boots, W::Shrine, "Behind the fishers' houses", "At the hidden shrine behind the fishers' houses, Drowned Harbor", 0.f, 0.f, 0.f, 0},
		{S::Zakuro, G::Chest, W::Shrine, "In the middle of the drowned plaza", "At the hidden shrine in the drowned plaza, Drowned Harbor", 0.f, 0.f, 0.f, 0},
		// The demon, in the camps of the burning steps.
		{S::Onigara, G::Head, W::Guardian, "kiln_saint", "Kept by the Kiln Saint, Ash Steps", 0.f, 0.f, 0.f, 0},
		{S::Onigara, G::Bracers, W::Freed, "coal-ramp", "Worn by the captain of Coal Ramp, Ash Steps", 0.f, 0.f, 0.f, 0},
		{S::Onigara, G::Boots, W::Freed, "chain-furnace", "Worn by the captain of Chain Furnace, Ash Steps", 0.f, 0.f, 0.f, 0},
		{S::Onigara, G::Chest, W::Freed, "black-crucible", "Worn by the captain of Black Crucible, Ash Steps", 0.f, 0.f, 0.f, 0},
		// The white fox, at shrines in the snow.
		{S::Shirabi, G::Head, W::Shrine, "Under the drift beside the monastery", "At the hidden shrine beside the monastery, White Crown", 0.f, 0.f, 0.f, 0},
		{S::Shirabi, G::Bracers, W::Shrine, "By a cairn on the pass road", "At the hidden shrine by the cairn on the pass road, White Crown", 0.f, 0.f, 0.f, 0},
		{S::Shirabi, G::Boots, W::Shrine, "Behind the pilgrims' rest", "At the hidden shrine behind the pilgrims' rest, White Crown", 0.f, 0.f, 0.f, 0},
		{S::Shirabi, G::Chest, W::Shrine, "Between the snowed-in houses", "At the hidden shrine between the snowed-in houses, White Crown", 0.f, 0.f, 0.f, 0},
		// The monk: ordered by a monastery that never paid, and the smith would like his money.
		{S::Hachisu, G::Head, W::Box, "", "Smith Ketil sells it on the Ash Steps", 362.6f, -1111.6f, 90.f, 260},
		{S::Hachisu, G::Bracers, W::Box, "", "Smith Ketil sells it on the Ash Steps", 362.6f, -1111.6f, 90.f, 220},
		{S::Hachisu, G::Boots, W::Box, "", "Smith Ketil sells it on the Ash Steps", 362.6f, -1111.6f, 90.f, 220},
		{S::Hachisu, G::Chest, W::Box, "", "Smith Ketil sells it on the Ash Steps", 362.6f, -1111.6f, 90.f, 380}};
	return t[i];
}
const EastPlace& GetEast(ArmorSet s, GearSlot g) { return GetEast((static_cast<int>(s) - kRegionSets) * kGearSlots + static_cast<int>(g)); }

bool EastDone(const EastPlace& p, const Progress& prog, const World& world)
{
	switch (p.way)
	{
	case EastWay::Freed: return prog.freed.count(p.of) > 0;
	case EastWay::Chest: return prog.looted.count(p.of) > 0;
	case EastWay::Watch: return prog.broken.count(p.of) > 0;
	case EastWay::Guardian: for (int b = 0; b < kBosses; ++b) { if (std::string(GetBoss(static_cast<Boss>(b)).id) == p.of) { return prog.Has(static_cast<Boss>(b)); } } return false;
	case EastWay::Shrine: for (const Thing& t : world.things) { if (t.kind == ThingKind::HiddenShrine && t.text == p.of) { return prog.hidden.count(t.id) > 0; } } return false;
	case EastWay::Box: break;
	}
	return false;
}

ArmorSet WornBy(const Game& g, const Fighter& f)
{
	if (f.IsBoss() || f.encounter < 0 || (f.kind != Foe::Watchman && f.kind != Foe::Halberdier && f.kind != Foe::Bulwark && f.kind != Foe::Veiled)) { return ArmorSet::Count; }
	// Only sets that hide the face, because under it he has the build of Ren.
	if (f.encounter >= kCamps)
	{
		const size_t camp = static_cast<size_t>(f.encounter - kCamps);
		if (camp >= g.world->outposts.size() || !(f.elite || f.title)) { return ArmorSet::Count; }
		for (const ArmorSet s : {ArmorSet::Benikura, ArmorSet::Onigara}) { for (int i = 0; i < kGearSlots; ++i) { const EastPlace& p = GetEast(s, static_cast<GearSlot>(i)); if (p.way == EastWay::Freed && g.world->outposts[camp].id == p.of) { return s; } } }
		return ArmorSet::Count;
	}
	if (static_cast<size_t>(f.encounter) >= g.world->encounters.size()) { return ArmorSet::Count; }
	const std::string& id = g.world->encounters[static_cast<size_t>(f.encounter)].id;
	return id == "market-watch" && f.kind == Foe::Halberdier ? ArmorSet::Benikura : id == "roof-veiled" && f.kind == Foe::Veiled ? ArmorSet::Sumikage : ArmorSet::Count;
}

/** One piece of an old school, from wherever it lay. False when he has it already. Castles and camps may call this too. */
bool Game::GiveOld(ArmorSet s, GearSlot g, const std::string& line)
{
	if (!prog.wardrobe.Grant(s, g)) { return false; }
	Say(NoteKind::Reward, GetSet(s).piece[static_cast<int>(g)], line);
	events.push_back({Ev::Reveal, stride.pos + Vec3(0.f, 0.f, 110.f), {}, 0, 0, 0.f, ""});
	wantSave = true;
	return true;
}

void Game::EastTick(float dt)
{
	if (phase != Phase::Play || (eastT -= dt) > 0.f) { return; }
	eastT = 0.5f;
	for (int i = 0; i < kEastPlaces; ++i)
	{
		const EastPlace& p = GetEast(i);
		if (p.way == EastWay::Box || prog.wardrobe.Owns(p.set, p.slot) || !EastDone(p, prog, *world)) { continue; }
		int have = 1; for (int g = 0; g < kGearSlots; ++g) { have += prog.wardrobe.Owns(p.set, static_cast<GearSlot>(g)) ? 1 : 0; }
		GiveOld(p.set, p.slot, have == kGearSlots ? std::string("The ") + GetSet(p.set).name + " set is complete." : "Part " + std::to_string(have) + " of 4 of the " + GetSet(p.set).name + " set. Wear it on the gear page.");
		return;     // one at a time, so that each is read
	}
}

/** What stands in the box at a place now: the first piece from there that he does not have. */
int Game::InBox(int i) const
{
	const EastPlace& p = GetEast(i);
	if (p.way != EastWay::Box || (i > 0 && GetEast(i - 1).way == EastWay::Box && GetEast(i - 1).x == p.x && GetEast(i - 1).y == p.y)) { return -1; }
	for (int k = i; k < kEastPlaces && GetEast(k).way == EastWay::Box && GetEast(k).x == p.x && GetEast(k).y == p.y; ++k) { if (!prog.wardrobe.Owns(GetEast(k).set, GetEast(k).slot)) { return k; } }
	return -1;
}

void Game::EastPrompt(float& best)
{
	if (Riding()) { return; }
	for (int i = 0; i < kEastPlaces; ++i)
	{
		const int k = InBox(i);
		if (k < 0) { continue; }
		const EastPlace& p = GetEast(k);
		const Vec3 at = OnLand(p.x, p.y);
		const float d = Dist2D(at, stride.pos);
		if (d > kReach || d >= best || std::fabs(at.z - stride.pos.z) > 220.f) { continue; }
		best = d;
		prompt = {Verb::Coffer, k, p.silver > 0 ? std::string("Buy the ") + GetSet(p.set).piece[static_cast<int>(p.slot)] + ", " + std::to_string(p.silver) + " silver" : "Open the old armor box"};
	}
}

void Game::EastUse()
{
	const EastPlace& p = GetEast(prompt.thing);
	Wardrobe& w = prog.wardrobe;
	if (w.silver < p.silver) { Say(NoteKind::Denied, "Not enough silver", "The smith looks at your purse and then at you."); return; }
	w.silver -= p.silver;
	GiveOld(p.set, p.slot, p.silver > 0 ? "Paid for, which is more than the monastery did. Wear it on the gear page." : "Somebody left in a hurry, and without his arms. Wear it on the gear page.");
}

/** The boxes themselves. They stay, open and empty. */
void EastModels(const Game& g, std::vector<Model>& out)
{
	for (int i = 0; i < kEastPlaces; ++i)
	{
		const EastPlace& p = GetEast(i);
		if (p.way != EastWay::Box || (i > 0 && GetEast(i - 1).way == EastWay::Box && GetEast(i - 1).x == p.x && GetEast(i - 1).y == p.y)) { continue; }
		const Vec3 at = OnLand(p.x, p.y);
		if (Dist2D(at, g.stride.pos) > 9000.f) { continue; }
		const bool left = g.InBox(i) >= 0;
		out.push_back({kBoxKey + i * 2 + (left ? 1 : 0), false, static_cast<int>(left ? Piece::Chest : Piece::ChestOpen), at, {0.f, p.yaw, 0.f}, {0.72f, 0.72f, 0.86f}, Veil::None});
	}
}
} // namespace ab
