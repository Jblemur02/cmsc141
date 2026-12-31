// Who teaches, sells and carries what is fired. Everything here stands on ground that the regions have already levelled.
#include "RangedWorld.h"

namespace ab
{
namespace
{
/** Turns some of a garrison into musketeers: guards who stand still first, and then a tower. The number of guards stays what it was. */
void Arm(Outpost& o, int posts, int towers)
{
	int skip = 0;
	for (Guard& g : o.guards)
	{
		if (posts > 0 && g.role == Role::Watch && g.beat.size() < 2 && g.foe != Foe::Bulwark && skip++ % 2 == 1) { g.foe = Foe::Musketeer; g.role = Role::Musket; --posts; }
		if (towers > 0 && g.role == Role::Archer) { g.foe = Foe::Musketeer; g.role = Role::Musket; --towers; }
	}
}
} // namespace

void World::BuildRanged()
{
	const auto Person = [this](const char* id, const char* name, Region r, float x, float y, float yaw, int look, const char* text) { AddThing(ThingKind::Resident, id, name, r, OnLand(x, y), yaw, text).look = look; };
	const auto Fight = [this](const char* id, const char* name, Region r, float x, float y, std::vector<Foe> foes, const char* quest)
	{
		Encounter e;
		e.id = id; e.name = name; e.region = r; e.pos = OnLand(x, y); e.radius = 1400.f; e.foes = std::move(foes); e.quest = quest;
		encounters.push_back(std::move(e));
	};
	Person("quartermaster", "Quartermaster Sol", Region::Crownreach, -14.f, 128.f, 90.f, 4, "The gate stores are three cases short and the patrols are three cases heavy. Bring them back and I sign a crossbow out to you. In ink.");
	Person("shepherd", "Market shepherd", Region::Crownreach, 30.f, -98.f, 200.f, 3, "Two hounds have been at my goats, down past the east lane. I can sling a stone at one of them. The other one is the problem.");
	Person("bowyer", "Vale bowyer", Region::CedarVale, 263.f, 884.f, 250.f, 2, "There is a split yew up on the crags, straight as a plumb line. I am too old for the climb and too proud to use cedar.");
	Person("lion-traveler", "Traveler from the Steps", Region::Crownreach, -43.f, -210.f, 0.f, 1, "They let me out through the Lion Gate, not in. If you are going south, ask for the gunsmith on the Ash Steps. Say the kettle still leaks.");
	Person("gunsmith", "Gunsmith Hanae", Region::AshSteps, 344.f, -1104.f, 120.f, 5, "So the kettle still leaks. Good. My powder went up the west road on the backs of three soldiers. Bring it home and you shall have something to put it in.");
	for (const Vec2& p : {Vec2{59.f, 78.f}, Vec2{130.f, 81.f}, Vec2{-120.f, 48.f}})
	{
		int n = 1;
		for (const Thing& t : things) { n += t.text == "case" ? 1 : 0; }
		AddThing(ThingKind::Relic, "bolt-case-" + std::to_string(n), "Case of bolts", Region::Crownreach, OnLand(p.x, p.y), 30.f * static_cast<float>(n), "case");
	}
	AddThing(ThingKind::Relic, "yew-stave", "Split yew", Region::CedarVale, OnLand(200.f, 1044.f), 60.f, "stave");
	Fight("fold-hounds", "Goat thieves", Region::Crownreach, 132.f, -140.f, {Foe::Hound, Foe::Hound}, "fold-hounds");
	Fight("powder-thieves", "Powder carriers", Region::AshSteps, 250.f, -1130.f, {Foe::Musketeer, Foe::Halberdier, Foe::Musketeer}, "dry-powder");
	Put(Piece::Column, 400.8f, -1100.f, 0.f, 0.f, {0.4f, 0.4f, 0.25f});
	AddThing(ThingKind::TrialStone, "trial-powder", "The Gunsmith's Three Shots", Region::AshSteps, OnLand(402.f, -1100.f), 0.f, kPowderRule);

	// Matchlocks are rare. The forts that make or store them have most, a few checkpoints one, and three patrols on the roads carry one each.
	for (Outpost& o : outposts)
	{
		if (o.id == "north-arsenal" || o.id == "black-crucible") { Arm(o, 2, 1); }
		else if (o.id == "lion-gate" || o.id == "crown-vault") { Arm(o, 1, 1); }
		else if (o.id == "east-tollhouse" || o.id == "chain-furnace" || o.id == "choir-post") { Arm(o, 1, 0); }
	}
	for (Encounter& e : encounters)
	{
		const Foe out = e.id == "ash-road" || e.id == "pass-ambush" ? Foe::Slinger : e.id == "court-road" ? Foe::Halberdier : Foe::Count;
		for (Foe& f : e.foes) { if (f == out && out != Foe::Count) { f = Foe::Musketeer; break; } }
	}
}

void RangedQuests(std::vector<QuestDef>& defs)
{
	const auto Side = [&defs](const char* id, const char* name, const char* giver, Region r, Goal goal, const char* text, std::vector<std::string> targets, const char* thanks, const char* change, Weapon gift, int rounds)
	{
		QuestDef q;
		q.id = id; q.name = name; q.giver = giver; q.region = r; q.thanks = thanks; q.change = change; q.gift = gift; q.rounds = rounds;
		QuestStep s;
		s.goal = goal; s.text = text; s.targets = std::move(targets);
		q.steps = {std::move(s)};
		if (goal == Goal::Clear) { q.quiet = {q.steps[0].targets[0]}; }
		defs.push_back(std::move(q));
	};
	Side("short-by-three", "Short by Three", "quartermaster", Region::Crownreach, Goal::Use, "Take back three cases of bolts from the lane patrols", {"bolt-case-1", "bolt-case-2", "bolt-case-3"}, "Three out, three in. I like a ledger that ends. Bolts are cheap, if you need more.", "A Watch Crossbow is signed out in your name. The quartermaster sells bolts and shot.", Weapon::WatchCrossbow, 6);
	Side("fold-hounds", "The Other One", "shepherd", Region::Crownreach, Goal::Clear, "End the two hounds past the east lane", {"fold-hounds"}, "Both! Keep the sling. A goat will teach you the rest.", "The shepherd's sling is yours. Stones lie everywhere.", Weapon::ShepherdsSling, 20);
	Side("yew-stave", "A Straight Piece of Yew", "bowyer", Region::CedarVale, Goal::Use, "Bring the split yew down from the crags", {"yew-stave"}, "Do not thank me, thank the tree. Then practise until you can hold it.", "The Yew Longbow is strung for you. The bowyer sells arrows.", Weapon::YewLongbow, 12);
	Side("leaking-kettle", "The Kettle Still Leaks", "lion-traveler", Region::Crownreach, Goal::Talk, "Find the gunsmith on the Ash Steps, near the shrine", {"gunsmith"}, "You found her? Did she laugh? She used to laugh at that.", "The gunsmith of the Ash Steps will talk to you.", Weapon::Count, 0);
	defs.back().xp = 150;
	Side("dry-powder", "Dry Powder", "gunsmith", Region::AshSteps, Goal::Clear, "Take the powder back on the west road. Two of them carry muskets", {"powder-thieves"}, "Ten shot, on the house. Loud, slow and it kicks, you will like it. The gun costs silver. The Black Crucible has one for nothing, if you ask loudly.", "The gunsmith sells shot, and a Gate Musket to whoever can pay for one.", Weapon::Count, 10);
	// Pell keeps his word, and pays the wager in steel.
	for (QuestDef& q : defs) { if (q.id == "roof-key") { q.gift = Weapon::CourierKnives; q.rounds = 4; } }
}
} // namespace ab
