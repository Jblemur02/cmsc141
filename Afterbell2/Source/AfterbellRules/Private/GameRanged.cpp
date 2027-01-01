// Ranged weapons outside the fight itself: what her buttons mean, where the camera stands, supplies and what is sold.
#include "ab/Game.h"
#include "RangedWorld.h"
#include "ReachRun.h"

namespace ab
{
namespace
{
/** Share of the field of view at the shoulder. A longbow is for far things. */
float Zoom(Style s)
{
	switch (s)
	{
	case Style::Longbow: return 0.66f;
	case Style::Greatbow: return 0.68f;
	case Style::Crossbow: return 0.74f;
	case Style::Musket: return 0.70f;
	case Style::Bow: return 0.78f;
	case Style::Shortbow: case Style::Tube: return 0.84f;
	default: return 0.88f;
	}
}
/** "12 arrows", for the middle of a sentence. */
std::string Counted(Ammo a, int n)
{
	std::string s = n == 1 ? GetAmmo(a).name : GetAmmo(a).plural;
	if (!s.empty() && s[0] >= 'A' && s[0] <= 'Z') { s[0] = static_cast<char>(s[0] - 'A' + 'a'); }
	return std::to_string(n) + " " + s;
}
} // namespace

Weapon HungAt(const std::string& post) { return post == "black-crucible" ? Weapon::RoadCarbine : post == "lion-gate" ? Weapon::GateMusket : Weapon::Count; }

/** With a ranged weapon in her hands, guard looks along it, light looses, heavy changes sides and interact loads. */
void Game::Grip(const Pad& pad, HeroInput& hi)
{
	const Hero& h = duel.hero;
	duel.assist = view.aimAssist;
	hi.ranged = pad.ranged;
	if (h.drawn && !wasDrawn) { duel.quiver->left = view.leftShoulder; }
	wasDrawn = h.drawn;
	if (!IsRanged(h.Current())) { return; }
	hi.aim = pad.guard; hi.loose = pad.lightHeld || pad.light;
	hi.shoulder = pad.shoulder || pad.heavy;
	hi.reload = pad.reload || (pad.interact && (Aiming() || (prompt.verb == Verb::None && (duel.WantsLoading() || ReachRun::Missed(duel)))));
	hi.light = hi.lightHeld = hi.heavy = hi.heavyHeld = hi.guard = hi.guardHeld = false;
	hi.braking = stride.Riding() && stride.Braking();
	// The look begins beside her, not behind her, so that nothing at her back is ever in the way.
	const Vec3 dir = lens.Forward();
	hi.eye = lens.eye + dir * std::max(0.f, Dot(stride.pos + Vec3(0.f, 0.f, stride.Riding() ? 230.f : 140.f) - lens.eye, dir));
}

/** In the saddle the view may look anywhere while the horse keeps its course. Left and right still turn it. */
Vec3 Game::Rein(const Vec3& move) const
{
	const float on = Dot(move, YawDir(lens.yaw)), side = Dot(move, YawRight(lens.yaw)), most = std::min(Len2D(move), 1.f);
	return on < -0.3f || most < 0.1f ? Vec3() : YawDir(stride.yaw + side * 60.f) * most;
}

bool Game::Uses(Ammo a) const
{
	for (int i = 0; i < kWeapons; ++i) { const Weapon w = static_cast<Weapon>(i); if (GetRanged(w).ammo == a && prog.Owns(w)) { return true; } }
	return false;
}

/** A shrine fills the pouches as far as practice needs it. Shot has to be bought. The first one on the street has a bow leaning against it. */
void Game::Provision(const Thing& shrine)
{
	if (shrine.id == "shrine-crownreach" && !prog.Owns(Weapon::StreetShortbow)) { Hand(Weapon::StreetShortbow, 0, "It leans beside the bell with a dozen practice arrows. Nobody has come back for it."); }
	Claims();
	std::string got;
	for (int i = 1; i < kAmmos; ++i)
	{
		const Ammo a = static_cast<Ammo>(i);
		const int n = Uses(a) ? duel.Fill(a, 99, std::min(GetAmmo(a).training, duel.Room(a))) : 0;
		if (n > 0) { got += (got.empty() ? "" : ", ") + Counted(a, n); }
	}
	if (!got.empty()) { Say(NoteKind::Toast, "Training supplies", got); }
}

/** What she earned and never got waits at a shrine: an errand that was over before it paid with a weapon, a strongbox emptied before a gun hung beside it. */
void Game::Claims()
{
	const auto Owed = [this](Weapon w, int rounds) { if (w != Weapon::Count && !prog.Owns(w)) { Hand(w, rounds, "Somebody left it at the shrine with your name on it."); } };
	// What nobody has taken out of its rack stays there until he asks for it.
	for (const Outpost& o : world->outposts) { if (prog.racks.count(o.id)) { Owed(o.arm, 10); } }
	for (const QuestDef& d : quests.defs) { if (quests.Done(d.id)) { Owed(d.gift, d.rounds); } }
	for (const Outpost& o : world->outposts) { if (prog.freed.count(o.id) || prog.looted.count(o.id)) { Owed(HungAt(o.id), 10); } }
	for (const Thing& t : world->things) { if (t.kind == ThingKind::TrialStone && t.text == kPowderRule && prog.trials.count(t.id)) { Owed(Weapon::RainBell, 10); } }
}

/** The ring lends rounds for its trial. What is left of them stays there. */
void Game::TakeBack()
{
	if (trial.lent == Ammo::None) { return; }
	int& n = prog.quiver.Of(trial.lent);
	n = std::min(n, trial.had);
}

/** What lies beside a strongbox: something for everything she can fire, shot included. Two lots in the larger places. */
void Game::Rounds(int lots)
{
	std::string got;
	for (int i = 1; i < kAmmos; ++i)
	{
		const Ammo a = static_cast<Ammo>(i);
		const int n = Uses(a) ? duel.Fill(a, GetAmmo(a).lot * lots) : 0;
		if (n > 0) { got += (got.empty() ? "" : ", ") + Counted(a, n); }
	}
	if (!got.empty()) { Say(NoteKind::Toast, "From the ammunition chest", got); }
}

/** Gives a ranged weapon and what it fires. Whoever has one already gets the rounds and silver for the rest. */
void Game::Hand(Weapon w, int rounds, const char* from)
{
	const Ammo a = GetRanged(w).ammo;
	const bool fresh = prog.Grant(w);
	if (a != Ammo::None) { duel.Fill(a, rounds); }
	if (fresh) { ApplyLoadout(); Say(NoteKind::Title, std::string(GetWeapon(w).name) + " is yours", from); }
	else { prog.wardrobe.silver += 60; Say(NoteKind::Reward, GetWeapon(w).name, "You have one. " + Counted(a, rounds) + " and 60 silver instead."); }
	wantSave = true;
}

/** What a quest pays is his in the same frame in which it ends. No save may hold the one without the other: a menu can be open in the next frame, and the game closed from there. */
void Game::Pay()
{
	if (!quests.finished.empty()) { Gifts(); }
	if (quests.xpEarned > 0) { const int x = quests.xpEarned; quests.xpEarned = 0; GiveXp(x, "Quest complete"); }
}

/** What people promised at the start of an errand. */
void Game::Gifts()
{
	const std::vector<std::string> done = std::move(quests.finished);
	quests.finished.clear();
	for (const std::string& id : done)
	{
		const QuestDef* d = quests.Def(id);
		if (d && d->gift != Weapon::Count) { Hand(d->gift, d->rounds, d->thanks.c_str()); }
		if (d && (d->silver > 0 || d->salvage > 0))
		{
			prog.wardrobe.silver += d->silver; prog.wardrobe.salvage += d->salvage;
			Say(NoteKind::Reward, d->name, (d->silver > 0 ? std::to_string(d->silver) + " silver" : std::string()) + (d->silver > 0 && d->salvage > 0 ? ", " : "") + (d->salvage > 0 ? std::to_string(d->salvage) + " salvage" : std::string()) + ".");
		}
		// The gunsmith does not make her ask twice.
		if (id == "leaking-kettle") { quests.Start("dry-powder"); }
		if (id == "dry-powder") { duel.Fill(Ammo::Shot, 10); }
	}
}

/** Two fortresses keep a matchlock that works. It is there for whoever opens the strongbox or takes the place, but only once. */
void Game::Armory(const Outpost& o)
{
	const Weapon w = HungAt(o.id);
	if (w == Weapon::Count || (prog.freed.count(o.id) && prog.looted.count(o.id))) { return; }
	Hand(w, 10, "It hung in the armory, oiled and never fired in anger. Ten rounds lay with it.");
}

bool Game::Supplies(const Stall& s) const
{
	if (s.Cloth()) { return true; }
	if (s.town < 0) { return false; }
	const Thing& t = world->things[static_cast<size_t>(s.town)];
	const auto Ends = [&t](const char* tail) { const std::string e(tail); return t.id.size() > e.size() && t.id.compare(t.id.size() - e.size(), e.size(), e) == 0; };
	if (t.camp >= 0) { return Ends("-smith"); }
	if (t.id == "smith-oru") { return true; }
	const bool ammo = t.id == "smith" || t.id == "quartermaster" || t.id == "bowyer" || t.id == "gunsmith";
	// Whoever still has an errand for him talks about that first. A weapon to be earned keeps nobody from his trade.
	return ammo && std::none_of(quests.defs.begin(), quests.defs.end(), [&](const QuestDef& d) { return d.giver == t.id && !quests.SourceOf(d.id) && !quests.Done(d.id) && (quests.State(d.id) || quests.Holds(d.when)); });
}
bool Game::Sells(const Thing& t) const
{
	if (t.kind != ThingKind::Resident) { return false; }
	return !quests.Stock(t.id).empty() || Supplies(StallOf(t));
}
int Game::Price(Ammo a) const
{
	const AmmoDef& d = GetAmmo(a);
	const int whole = (d.price * std::max(Bundle(a), 0) + d.lot - 1) / d.lot;
	const Stall s = StallHere();
	return s.Open() && whole > 0 ? Asked(whole, Rate(s)) : whole;
}
bool Game::Buy(Ammo a)
{
	const int n = Bundle(a), price = Price(a);
	if (!Supplies(StallHere()) || a == Ammo::None || a == Ammo::Count || n <= 0 || prog.wardrobe.silver < price) { return false; }
	prog.wardrobe.silver -= price;
	duel.Fill(a, n);
	wantSave = true;
	return true;
}
bool Game::BuyMusket()
{
	if (!MusketForSale() || prog.wardrobe.silver < MusketPrice()) { return false; }
	prog.wardrobe.silver -= MusketPrice();
	Hand(Weapon::GateMusket, 5, "The same model they carry at the Lion Gate, without the lion.");
	return true;
}

/** Powder is heard a long way off. In a garrison it sends the runner to his bell, whether or not anybody has seen him. */
void Game::HearShot(const Event& e)
{
	for (size_t i = 0; i < posts.size(); ++i) { if (posts[i].out && Dist2D(world->outposts[i].pos, e.pos) < world->outposts[i].radius * 0.5f + e.v) { posts[i].scare = 14.f; } }
}

void Game::Frame(const Pad& pad, LensInput& li)
{
	const Hero& h = duel.hero;
	li.left = duel.quiver->left;
	if (!Aiming()) { return; }
	const Style style = GetRanged(h.Current()).style;
	li.zoom = h.act == Act::Reload ? 1.f : Zoom(style) - 0.05f * h.aim.steady;
	li.aim = pad.guard ? (h.act == Act::Reload ? 0.8f : std::max(h.aim.raise, 0.35f)) : 0.f;
	if (!pad.guard) { return; }
	// A lock would hold the view on one man. As the weapon comes up it only turns there, and lets go once the view has settled.
	if (li.target && lens.aim < 0.97f && view.aimAssist > 0.f && h.act == Act::Aim)
	{
		const Vec3 to = li.target->pos + Vec3(0.f, 0.f, li.target->height * 0.62f) - lens.eye;
		lens.yaw = Wrap180(lens.yaw + Wrap180(DirYaw(to) - lens.yaw) * 0.30f);
		lens.pitch += (std::atan2(to.z, Len2D(to)) / kDeg - lens.pitch) * 0.30f;
	}
	li.target = nullptr;
}
} // namespace ab
