// The 48 weapons of the outposts, each in a rack of its own, and where all 117 finds come from.
// parts: list stand walk0 walk1 walk2 walk3 keep shrine trade
#include "ab/Cast.h"
#include "chapter.h"
#include <cstring>

using namespace ab;

namespace
{
double D(float v) { return static_cast<double>(v); }
Weapon W(int i) { return static_cast<Weapon>(i); }
/** Neither the sword he starts with, nor the nine of the beginning, nor a trophy. */
bool IsFind(Weapon w) { const Found f = GetArm(w).found; return f != Found::Start && f != Found::Core && f != Found::Trophy; }

/**
 * Every one of the 117 with what gives it. A weapon that nothing gives yet is named as open, and that is a line in the report and no fault: the regions bring theirs one after the other.
 * What is a fault: two ways to the same weapon, a way in the wrong land, or one that is not in the catalogue as what it is.
 */
void List()
{
	static Chapter c; c.g.NewGame();
	int racks = 0, quests = 0, finds = 0; std::vector<std::string> open;
	static const char* const kinds[] = {"start", "core", "trophy", "rack", "quest", "bounty", "commission", "cache", "marksman", "trial"};
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = W(i); const ArmEntry& a = GetArm(w);
		if (!IsFind(w)) { continue; }
		++finds;
		std::vector<std::string> by;
		for (const Outpost& o : c.world.outposts) { if (o.arm == w) { by.push_back("rack at " + o.name); CHECKM(o.region == a.region && a.found == Found::Outpost, "%s stands in the wrong land", a.name); ++racks; } }
		for (const QuestDef& d : c.g.quests.defs)
		{
			if (d.gift != w) { continue; }
			by.push_back("'" + d.id + "'"); ++quests;
			CHECKM(d.region == a.region, "%s is given in %s", a.name, GetRegion(d.region).name);
			const SourceDef* s = c.g.quests.SourceOf(d.id);
			CHECKM(s ? s->kind == a.found : a.found == Found::Quest, "%s comes from '%s', which is not a %s", a.name, d.id.c_str(), kinds[static_cast<int>(a.found)]);
		}
		CHECKM(by.size() <= 1, "%s is given %zu times", a.name, by.size());
		const Origin o = c.g.OriginOf(w);
		CHECKM(!o.text.empty() && o.text.size() <= 220 && (o.trace == Sighting::Open) == by.empty() && o.trace <= Sighting::Rumour, "%s: at the start the page says '%s'", a.name, o.text.c_str());
		CHECKM(o.text.find(a.source) == std::string::npos || a.found != Found::Outpost, "%s: the rumour already says where: '%s'", a.name, o.text.c_str());
		std::printf("  %s %-24s %-17s %-11s %s\n", a.number, a.name, GetRegion(a.region).name, kinds[static_cast<int>(a.found)], by.empty() ? "OPEN" : by[0].c_str());
		if (by.empty()) { open.push_back(std::string(a.name) + " (" + GetRegion(a.region).name + ", " + kinds[static_cast<int>(a.found)] + ")"); }
	}
	CHECKM(finds == 117 && racks == 48, "%d finds, %d racks", finds, racks);
	std::printf("  117 finds: %d in racks, %d by quests, %zu open\n", racks, quests, open.size());
	for (const std::string& s : open) { std::printf("  open: %s\n", s.c_str()); }
}

/** Every rack stands on the floor of its store, clear of the chest and the walls, and what is in it is drawn as itself. */
void Stand()
{
	static Chapter c; c.Fresh(OnLand(0.f, -100.f));
	std::set<Weapon> seen;
	for (size_t i = 0; i < c.world.outposts.size(); ++i)
	{
		const Outpost& o = c.world.outposts[i];
		const char* n = o.id.c_str();
		CHECKM(o.arm != Weapon::Count && seen.insert(o.arm).second && std::string(GetArm(o.arm).source) == o.name, "%s has no weapon of its own", n);
		const float floor = c.world.Ground(o.rack + Vec3(0.f, 0.f, 60.f), 200.f);
		CHECKM(std::fabs(floor - o.rack.z) < 30.f, "%s: the rack stands %.0f cm above the floor", n, D(o.rack.z - floor));
		CHECKM(Dist2D(o.rack, o.chest) > 150.f && Dist2D(o.rack, o.spare) > 200.f, "%s: the rack stands in something", n);
		bool room = false; for (int k = 0; k < 16; ++k) { const Vec3 p = o.rack + YawDir(22.5f * static_cast<float>(k)) * 110.f; room = room || c.world.Free({p.x, p.y, floor + 14.f}, 32.f, 164.f); }
		CHECKM(room, "%s: nobody can stand in front of the rack", n);
		// Whoever stands before the strongbox gets the strongbox, and whoever stands before the rack gets the rack.
		c.g.prog.freed.insert(o.id); c.d.ClearFoes(-1);
		for (const bool box : {true, false})
		{
			const Vec3& to = box ? o.chest : o.rack; const float yaw = box ? o.chestYaw : o.rackYaw;
			c.Teleport(to + YawDir(yaw) * 115.f, yaw + 180.f); for (int k = 0; k < 40 && c.d.InFight(); ++k) { c.Run(0.25f); } c.Run(0.1f);
			CHECKM(c.g.prompt.verb == (box ? Verb::Open : Verb::Arm), "%s: before the %s it says '%s'", n, box ? "strongbox" : "rack", c.g.prompt.text.c_str());
		}
		// From end to end it hangs in free air, not in the wall and not in the crates beside it.
		{
			const KitMesh& arm = GetGear(static_cast<Gear>(o.arm)); const float half = (arm.hi.x - arm.lo.x) * 0.5f;
			const Vec3 mid = o.rack + Vec3(0.f, 0.f, 90.f) + YawDir(o.rackYaw) * 12.f;
			for (const float side : {-1.f, 1.f}) { const RayHit h = c.world.Ray(mid, mid + YawRight(o.rackYaw) * (side * half)); CHECKM(!h.hit, "%s: %s, %.0f cm long, sticks in something %.0f cm from its middle", n, GetWeapon(o.arm).name, D(half * 2.f), D(h.dist)); }
		}
		// As itself, and then not at all.
		for (const bool gone : {false, true})
		{
			if (gone) { c.g.prog.racks.insert(o.id); }
			c.Teleport(o.rack + YawDir(o.rackYaw) * 170.f, o.rackYaw + 180.f); c.Tick();
			static Cast cast; cast.Tick(1.f / 60.f, c.g);
			int shown = 0; for (const Model& m : cast.models) { shown += m.gear && m.mesh == static_cast<int>(o.arm) && Dist(m.pos, o.rack) < 260.f ? 1 : 0; }
			CHECKM(shown == (gone ? 0 : 1), "%s: %s is drawn %d times%s", n, GetWeapon(o.arm).name, shown, gone ? " after he took it" : "");
		}
		c.g.prog.met.clear(); c.g.prog.freed.erase(o.id); c.d.ClearFoes();
	}
	CHECK(seen.size() == 48);
}

/** Time goes by and nobody grows suspicious. How to keep out of sight is tried in other tests. Here the guards stand about, walk their rounds, and are in the way. */
void Quiet(Chapter& c, float seconds, const Pad& p = {}) { for (float t = 0.f; t < seconds; t += 1.f / 60.f) { c.Tick(p); for (Fighter& f : c.d.foes) { f.doubt = 0.f; f.aware = false; } } }
bool Sneak(Chapter& c, const Vec3& goal)
{
	float hand = 1.f;
	for (int k = 0; k < 24; ++k)
	{
		std::vector<Vec3> way; Nav nav{c.world};
		if (!nav.Path(c.g.stride.pos, goal, way, 105.f, 250000)) { return false; }
		size_t i = 0; Vec3 mark = c.g.stride.pos; float slow = 0.f;
		while (slow < 1.2f)
		{
			while (i < way.size() && Dist2D(way[i], c.g.stride.pos) < 45.f) { ++i; }
			if (i >= way.size() || Dist2D(goal, c.g.stride.pos) < 110.f) { return true; }
			Pad p; p.move = Norm(Flat(way[i] - c.g.stride.pos)); Quiet(c, 0.05f, p);
			if (Dist2D(c.g.stride.pos, mark) > 40.f) { mark = c.g.stride.pos; slow = 0.f; } else { slow += 0.05f; }
		}
		Pad aside; aside.move = YawRight(DirYaw(goal - c.g.stride.pos)) * hand; hand = -hand; Quiet(c, 0.6f, aside);
	}
	return false;
}

/** From the road into the store on his own feet, a quarter of them each. Every other one is stolen while the garrison is there, the rest is taken from a free place. */
void Walk(size_t quarter)
{
	static Chapter c;
	for (size_t i = quarter; i < c.world.outposts.size(); i += 4)
	{
		const Outpost& o = c.world.outposts[i];
		const char* n = o.id.c_str();
		c.Fresh(o.road.size() > 1 ? o.road[o.road.size() - 2] : o.stand);
		const bool stolen = (i / 4) % 2 == 0;
		if (!stolen) { c.g.prog.freed.insert(o.id); c.d.ClearFoes(); }
		Quiet(c, 0.5f);
		if (stolen) { CHECKM(c.d.foes.size() > 2, "%s is not guarded", n); }
		const float from = c.time;
		bool there = false;
		for (int k = 0; k < 3 && !there; ++k) { there = stolen ? Sneak(c, o.rack) : c.Walk(o.rack, 200.f, 105.f); }
		CHECKM(there, "%s: no way to the rack, he stands %.0f m away", n, D(Dist(c.g.stride.pos, o.rack) / 100.f));
		if (!there) { continue; }
		for (int k = 0; k < 20 && c.d.InFight(); ++k) { Quiet(c, 0.5f); }
		CHECKM(c.g.prog.freed.count(o.id) == (stolen ? 0u : 1u), "%s changed hands on the way", n);
		const Origin before = c.g.OriginOf(o.arm);
		CHECKM(before.trace == (stolen && !c.g.prog.freed.count(o.id) ? Sighting::Known : Sighting::Waits) && before.text.find(o.name) != std::string::npos, "%s: '%s'", n, before.text.c_str());
		CHECKM(c.Press(Verb::Arm), "%s: nothing to take, it says '%s'", n, c.g.prompt.text.c_str());
		c.Run(0.2f);
		CHECKM(c.g.prog.Owns(o.arm) && c.g.prog.racks.count(o.id) && c.Told(std::string(GetWeapon(o.arm).name) + " is yours"), "%s: %s is not his", n, GetWeapon(o.arm).name);
		CHECKM(c.g.prompt.verb != Verb::Arm, "%s: it can be taken again", n);
		std::printf("  %s: %s, %.0f s on foot%s\n", n, GetWeapon(o.arm).name, D(c.time - from), stolen ? ", stolen from under their noses" : "");
	}
}

/** Once, whatever is saved and loaded in between, and in whatever order the place is robbed and freed. */
void Keep()
{
	static Chapter c;
	const Outpost& o = c.world.outposts[5];
	// The bell-man and his friends are not what is tried here.
	const auto Reach = [&] { c.Teleport(o.rack + YawDir(o.rackYaw) * 130.f, o.rackYaw + 180.f); c.Tick(); c.d.ClearFoes(-1); for (int k = 0; k < 40 && c.d.InFight(); ++k) { c.Run(0.25f); } c.Run(0.1f); };
	// Free by the stroke of a pen: the roads around it hear of that when the game is loaded, and from then on a save must come back as it was.
	const auto Again = [&] { std::string wrong; const std::string text = c.g.SaveText(); CHECKM(c.g.LoadGame(text, "", wrong), "%s", wrong.c_str()); c.d.invincible = true; c.Run(0.3f); };
	const auto Silver = [&] { return c.g.prog.wardrobe.silver; };
	// Stolen, saved, freed, looted, saved, and back to the rack.
	c.Fresh(OnLand(0.f, -100.f)); Reach(); CHECK(c.Press(Verb::Arm)); c.Run(0.2f);
	CHECK(c.g.prog.Owns(o.arm) && c.Reload() && c.g.prog.Owns(o.arm) && c.g.prog.racks.count(o.id) == 1);
	c.d.ClearFoes(); c.g.prog.freed.insert(o.id); c.g.prog.keys.insert(o.id); Again();
	CHECK(c.Reload()); c.said.clear();
	Reach(); CHECK(c.g.prompt.verb != Verb::Arm);
	c.Touch("shrine-crownreach", Verb::Rest); c.Run(0.3f);
	CHECKM(!c.Told(GetWeapon(o.arm).name) && c.g.Owing().empty(), "a shrine has %s once more", GetWeapon(o.arm).name);
	// A crash right after he took it: the game itself asked for a save.
	c.Fresh(OnLand(0.f, -100.f)); c.g.prog.freed.insert(o.id); Reach(); const int silver = Silver(); CHECK(c.Press(Verb::Arm)); c.Run(0.1f);
	CHECK(c.Crash() && c.g.prog.Owns(o.arm)); Reach(); CHECK(c.g.prompt.verb != Verb::Arm && Silver() == silver);
	// Freed and never taken: it waits, in its rack and in the list, and no shrine gives it unasked.
	c.Fresh(OnLand(0.f, -100.f)); c.g.prog.freed.insert(o.id); c.Run(0.1f);
	CHECK(c.g.OriginOf(o.arm).trace == Sighting::Waits && c.g.Owing().size() == 1);
	CHECK(!c.g.Claim(o.arm));                                  // not from the road
	c.Touch("shrine-crownreach", Verb::Rest); c.Run(0.2f); CHECK(!c.g.prog.Owns(o.arm) && !c.g.atShrine.empty());
	const int purse = Silver();
	CHECK(c.g.Claim(o.arm) && c.g.prog.Owns(o.arm) && !c.g.Claim(o.arm) && c.g.Owing().empty() && Silver() == purse);
	c.g.atShrine.clear(); CHECK(c.Reload()); Reach(); CHECKM(c.g.prompt.verb != Verb::Arm, "%s", "sent for and still in the rack");
	// A save from before the racks: whoever robbed and freed the place finds the weapon in its rack.
	c.Fresh(OnLand(0.f, -100.f)); c.g.prog.freed.insert(o.id); c.g.prog.looted.insert(o.id); Again();
	Reach(); CHECK(c.Press(Verb::Arm)); c.Run(0.2f); CHECK(c.g.prog.Owns(o.arm));
	// Gone from the rack and gone from his hands: a damaged save. A shrine has it.
	c.g.prog.arms.reset(static_cast<size_t>(o.arm)); c.g.prog.slots[1] = c.g.prog.ranged = Weapon::Count; c.g.prog.slots[0] = Weapon::Refrain; c.d.hero.ranged = Weapon::Count;
	c.Touch("shrine-crownreach", Verb::Rest); c.Run(0.2f); CHECK(c.g.prog.Owns(o.arm));
}

/** Everything he has earned and does not hold, all of it at once, at a shrine. And nothing else. */
void Shrine()
{
	static Chapter c; c.Fresh(OnLand(0.f, -100.f));
	std::set<Weapon> due;
	for (const QuestDef& d : c.g.quests.defs) { if (d.gift != Weapon::Count) { c.g.prog.quests[d.id].done = true; due.insert(d.gift); } }
	for (const Outpost& o : c.world.outposts) { c.g.prog.freed.insert(o.id); due.insert(o.arm); if (const Weapon w = HungAt(o.id); w != Weapon::Count) { due.insert(w); } }
	const std::vector<Weapon> all = c.g.Owing();
	CHECKM(std::set<Weapon>(all.begin(), all.end()) == due && all.size() == due.size(), "%zu are owed, and it should be %zu", all.size(), due.size());
	for (const Weapon w : all) { CHECKM(c.g.OriginOf(w).trace == Sighting::Waits, "%s does not wait", GetWeapon(w).name); }
	c.Touch("shrine-crownreach", Verb::Rest); c.Run(0.2f);
	const std::vector<Weapon> left = c.g.Owing();
	for (const Weapon w : left) { CHECKM(GetArm(w).found == Found::Outpost, "%s was earned and is not handed over", GetWeapon(w).name); }
	CHECK(left.size() == 48);
	for (const Weapon w : left) { CHECK(c.g.Claim(w)); }
	CHECK(c.g.Owing().empty() && c.g.prog.racks.size() == 48);
	const int silver = c.g.prog.wardrobe.silver;
	c.g.atShrine.clear(); CHECK(c.Reload()); c.said.clear(); c.Touch("shrine-crownreach", Verb::Rest); c.Run(0.2f);
	CHECKM(c.g.prog.wardrobe.silver == silver && !c.Told("is yours") && !c.Told("You have one"), "%s", "something is given twice");
}

/** One way to trade: the same words at every stall, one rate, and what the story does to a stall is there to be seen. */
void Sold(QuestLog& q, const World&)
{
	for (const char* who : {"freed-lantern-quay-trader", "asha"})
	{
		q.goods.push_back({who, "note:gift-bad", "herbs", "Nothing", 0});
		q.goods.push_back({who, "note:gift-good", "herbs", "Herbs, for a friend", 10});
	}
	q.goods.push_back({"asha", "", "stones", "Pebbles from the well", 10});
	q.goods.push_back({"asha", "note:gift-good", GetWeapon(Weapon::TenNails).id, "The gloves of a man who left", 200});
}
void Trade()
{
	static Chapter c; c.g.quests.more = {Sold}; c.Fresh(OnLand(0.f, -100.f));
	Wardrobe& w = c.g.prog.wardrobe; w.silver = 1000; c.d.hero.heals = 0;
	const auto Has = [&](const char* ware) { const std::vector<Bargain> all = c.g.Offers(c.g.StallHere()); for (size_t i = 0; i < all.size(); ++i) { if (all[i].ware == ware) { return static_cast<int>(i); } } return -1; };
	const auto Open = [&](const char* who) { c.g.LeaveStall(); for (int k = 0; k < 9 && c.g.atTrader.empty() && c.g.atStall.empty(); ++k) { c.Touch(who, Verb::Talk); c.Run(0.1f); } return c.g.StallHere().Open(); };
	// Somebody of the town: only what the story gives her.
	CHECK(Open("asha") && c.g.atStall == "asha" && c.g.atTrader.empty());
	CHECK(Has("stones") >= 0 && Has("herbs") < 0 && Has("salvage") < 0 && Has("haggle") >= 0 && !c.g.StallHere().Cloth() && !c.g.Supplies(c.g.StallHere()));
	c.g.lures = 0; CHECK(c.g.Deal(c.g.StallHere(), Has("stones")) && c.g.lures == c.g.LureRoom() && w.silver == 990 && !c.g.Offers(c.g.StallHere())[static_cast<size_t>(Has("stones"))].can);
	// Her prices follow the same rate as everybody's.
	for (const Outpost& o : c.world.outposts) { if (o.region == Region::Crownreach) { c.g.prog.freed.insert(o.id); } }
	c.g.lures = 0; const Stall her = c.g.StallHere(); CHECKM(c.g.Offers(her)[static_cast<size_t>(Has("stones"))].price == 8 && std::fabs(c.g.Rate(her) - 0.8f) < 0.001f, "%d silver", c.g.Offers(her)[static_cast<size_t>(Has("stones"))].price);
	CHECK(c.g.Deal(her, Has("haggle"))); const float after = c.g.Rate(her); CHECK(after != 0.8f && c.g.Deal(her, Has("haggle")) && c.g.Rate(her) == after);
	c.g.prog.notes.insert("gift-good"); CHECK(Has("herbs") >= 0 && Has(GetWeapon(Weapon::TenNails).id) >= 0);
	CHECK(c.g.Deal(her, Has(GetWeapon(Weapon::TenNails).id)) && c.g.prog.Owns(Weapon::TenNails) && Has(GetWeapon(Weapon::TenNails).id) < 0);
	// The trader of a free outpost: his own things, and what the story changes in them.
	c.Run(0.2f); w.silver = 1000; c.g.prog.notes.erase("gift-good");
	CHECK(Open("freed-lantern-quay-trader") && c.g.atTrader == "lantern-quay" && c.g.atStall.empty() && c.g.StallHere().Cloth());
	const auto Herbs = [&] { return c.g.Offers(c.g.StallHere())[static_cast<size_t>(Has("herbs"))]; };
	CHECKM(Herbs().price == 24 && Has("salvage") == 1 && Has("ingot") == 2 && Has("haggle") == 3, "herbs for %d", Herbs().price);
	c.g.prog.notes.insert("gift-good"); CHECKM(Herbs().price == 8 && Herbs().text == "Herbs, for a friend", "herbs for %d", Herbs().price);
	c.g.prog.notes.insert("gift-bad"); CHECK(!Herbs().can && Herbs().text.find("none to be had") != std::string::npos && !c.g.Deal(c.g.StallHere(), Has("herbs")));
	// A smith: arrows and shot at the same rate, no finds and no work.
	CHECK(Open("smith-oru") && c.g.atStall == "smith-oru"); const Stall oru = c.g.StallHere();
	c.g.prog.Grant(Weapon::StreetShortbow); c.d.quiver->Of(Ammo::Arrow) = 0;
	const AmmoDef& a = GetAmmo(Ammo::Arrow); const int n = c.g.Bundle(Ammo::Arrow), full = (a.price * n + a.lot - 1) / a.lot;
	CHECKM(c.g.Supplies(oru) && c.g.Price(Ammo::Arrow) == Asked(full, 0.8f) && c.g.Buy(Ammo::Arrow), "%d silver for %d arrows", c.g.Price(Ammo::Arrow), n);
	CHECK(!c.g.TakeWork(oru) && !c.g.Buy(oru, 0));
	c.g.LeaveStall(); CHECK(!c.g.StallHere().Open() && !c.g.Buy(Ammo::Arrow));
	// One prompt for all of them.
	for (const char* who : {"asha", "smith-oru", "fruit-seller", "freed-lantern-quay-trader"})
	{
		const Thing* t = c.world.FindThing(who); CHECK(t && c.g.Sells(*t)); if (!t) { continue; }
		std::string said; for (int k = 0; k < 8 && said.empty(); ++k) { const Vec3 at = c.g.ThingPos(static_cast<size_t>(c.world.ThingIndex(who))); c.Teleport(at + YawDir(45.f * static_cast<float>(k)) * 130.f); c.Run(0.2f); if (c.g.prompt.verb == Verb::Talk) { said = c.g.prompt.text; } }
		CHECKM(said.rfind("Trade with ", 0) == 0, "%s: '%s'", who, said.c_str());
	}
	const Thing* pell = c.world.FindThing("pell"); CHECK(pell && !c.g.Sells(*pell));
}
} // namespace

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const std::string what = argc > 1 ? argv[1] : "all";
	const bool all = what == "all";
	if (all || what == "list") { List(); }
	if (all || what == "stand") { Stand(); }
	for (size_t k = 0; k < 4; ++k) { if (all || what == "walk" + std::to_string(k)) { Walk(k); } }
	if (all || what == "keep") { Keep(); }
	if (all || what == "shrine") { Shrine(); }
	if (all || what == "trade") { Trade(); }
	return Done("racks");
}
