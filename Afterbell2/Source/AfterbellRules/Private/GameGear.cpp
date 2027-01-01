#include "ab/Game.h"
#include <cstdio>

// Where gear comes from and where it goes: finds, seals, trials of the smith, traders, their work, and patrols that break.
namespace ab
{
namespace
{
constexpr int kHuntFor = 4;                    // captains and leaders between two finds
constexpr int kSealEvery = 2;                  // rematches between two seals
constexpr float kPrint = 260.f;                // a stride of tracks
constexpr float kStretch = 26000.f;            // so far behind a group its tracks can be told from others
constexpr int kSpread[4] = {45, 33, 17, 5};    // out of a hundred: common to epic

Rarity Tier(Rng& dice, Rarity least)
{
	int k = dice.I(100), r = 0;
	while (r < 3 && k >= kSpread[r]) { k -= kSpread[r]; ++r; }
	return static_cast<Rarity>(std::max(r, static_cast<int>(least)));
}
/** A price in whole silver, and never for nothing. */
const char* KindName(FindKind k) { return k == FindKind::Charm ? "charm" : k == FindKind::Saddle ? "saddle" : "pouch"; }
} // namespace

// --- Finds -----------------------------------------------------------------------------------------------------------
void Game::Found(int def, Rarity r, const std::string& where, const Traits* as)
{
	Wardrobe& w = prog.wardrobe;
	const FindDef& d = GetFind(def);
	uint32_t id = 0;
	const int went = w.Gain(def, r, &id, as);
	if (Find* f = w.FindById(id)) { f->from = where; }
	else if (went == 0) { const int worth = GetRarity(r).salvage; w.salvage += SalvageYield(worth) - worth; }
	std::string text = std::string(GetRarity(r).name) + " " + KindName(d.kind) + ". ";
	text += went == 1 ? "It is in your bag." : went == 2 ? "Your bag is full, so it waits at the shrines." : "There is no room anywhere, so it was broken up for salvage.";
	if (where == "leader") { text = "Taken from a leader. " + text; }
	Say(NoteKind::Reward, d.name, text);
	wantSave = true;
}

std::string Game::Whence(const Find& f) const
{
	const auto after = [&f](const char* head) { const std::string h(head); return f.from.compare(0, h.size(), h) == 0 ? f.from.substr(h.size()) : std::string(); };
	if (f.from == "leader") { return "Taken from a captain or a patrol leader"; }
	for (int b = 0; b < kBosses; ++b) { if (after("boss-") == GetBoss(static_cast<Boss>(b)).id) { return std::string("Left behind by ") + GetBoss(static_cast<Boss>(b)).name; } }
	for (const Outpost& o : world->outposts)
	{
		if (after("chest-") == o.id) { return "Strongbox of " + o.name; }
		if (after("stall-") == o.id) { return "Bought at " + o.name; }
	}
	if (const int i = roads.Find(after("stall-")); i >= 0) { return std::string("Bought on the road in ") + GetRegion(roads.parties[static_cast<size_t>(i)].region).name; }
	return {};
}

/** Seals and a find from a place or a guardian, once for each name. */
bool Game::Reward(const std::string& source, int seals, Rarity least)
{
	Wardrobe& w = prog.wardrobe;
	if (!w.claims.insert(source).second) { return false; }
	if (seals > 0) { w.seals += seals; Say(NoteKind::Reward, seals == 1 ? "A seal" : std::to_string(seals) + " seals", "A smith can raise one item by a tier with it."); }
	Rng dice(ItemKey(source, w.seed));
	Found(dice.I(FindCount()), Tier(dice, least), source);
	return true;
}

/** Seals and finds that an older save has earned but never received. */
void Game::Owed()
{
	const size_t said = notes.size();
	int n = 0;
	for (int b = 0; b < kBosses; ++b) { if (prog.Has(static_cast<Boss>(b))) { n += Reward(std::string("boss-") + GetBoss(static_cast<Boss>(b)).id, 1, Rarity::Rare) ? 1 : 0; } }
	for (const Outpost& o : world->outposts) { if (prog.looted.count(o.id)) { n += Reward("chest-" + o.id, o.size == Camp::Fortress ? 1 : 0, Rarity::Uncommon) ? 1 : 0; } }
	if (n == 0) { return; }
	notes.resize(said);
	Say(NoteKind::Toast, "Kept for you", std::to_string(n) + " finds and " + std::to_string(prog.wardrobe.seals) + " seals from what you had already won. Look under Gear.");
}

void Game::Hunted()
{
	Wardrobe& w = prog.wardrobe;
	if (++w.hunts % kHuntFor != 0) { return; }
	Rng dice(ItemKey("hunt", w.seed ^ (static_cast<uint32_t>(w.hunts) * 40503u)));
	Found(dice.I(FindCount()), Tier(dice, Rarity::Common), "leader");
}

void Game::Trophy(Boss b, bool first)
{
	Wardrobe& w = prog.wardrobe;
	++w.turns; w.bought.clear();
	if (first) { Reward(std::string("boss-") + GetBoss(b).id, 1, Rarity::Rare); return; }
	const int scrap = SalvageYield(8);
	w.silver += 150; w.salvage += scrap; w.ingots += 1;
	Say(NoteKind::Reward, "Spoils", "150 silver, " + std::to_string(scrap) + " salvage, 1 ingot.");
	if (++w.rematches % kSealEvery == 0) { ++w.seals; Say(NoteKind::Reward, "A seal", "A smith can raise one item by a tier with it."); }
	Hunted();
}

// --- The smith -------------------------------------------------------------------------------------------------------
bool Game::Raised(const char* name, Rarity r, PerkKind pick)
{
	Say(NoteKind::Reward, std::string(name) + " is " + GetRarity(r).name, std::string(GetPerk(pick).name) + ". " + PerkLine(pick) + ".");
	events.push_back({Ev::Reveal, stride.pos + Vec3(0.f, 0.f, 110.f), {}, 0, 0, 0.f, ""});
	wantSave = true;
	return true;
}
bool Game::Promote(ArmorSet s, GearSlot g, PerkKind pick) { return AtSmith() && prog.wardrobe.Promote(s, g, pick) && Raised(GetSet(s).piece[static_cast<int>(g)], prog.wardrobe.Of(s, g).rarity, pick); }
bool Game::Promote(Weapon w, PerkKind pick) { return AtSmith() && prog.Owns(w) && prog.wardrobe.Promote(w, pick) && Raised(GetWeapon(w).name, prog.wardrobe.Of(w).rarity, pick); }
bool Game::Promote(uint32_t id, PerkKind pick)
{
	const int had = Doses();
	if (!AtSmith() || !prog.wardrobe.Promote(id, pick)) { return false; }
	// One more dose comes full, if the pouch it is for is worn.
	duel.hero.heals += std::max(0, Doses() - had);
	return Raised(prog.wardrobe.FindById(id)->Def().name, prog.wardrobe.FindById(id)->traits.rarity, pick);
}
bool Game::Raise(uint32_t id) { if (!AtSmith() || !prog.wardrobe.Raise(id)) { return false; } wantSave = true; return true; }
bool Game::Salvage(uint32_t id)
{
	const Find* f = prog.wardrobe.FindById(id);
	const int worth = f ? Wardrobe::Worth(*f) : 0;
	if (!AtSmith() || !prog.wardrobe.Salvage(id)) { return false; }
	// Whoever knows how to take a thing apart gets more out of it.
	prog.wardrobe.salvage = std::min(prog.wardrobe.salvage + SalvageYield(worth) - worth, 99999);
	wantSave = true;
	return true;
}
bool Game::Lock(uint32_t id, bool on) { if (!prog.wardrobe.Lock(id, on)) { return false; } wantSave = true; return true; }
bool Game::Pretend(GearSlot g, int set) { if (!prog.wardrobe.Pretend(g, set)) { return false; } wantSave = true; return true; }
bool Game::Stash(uint32_t id, bool away) { if (!AtStash() || !prog.wardrobe.Stash(id, away)) { return false; } wantSave = true; return true; }
bool Game::HangUp(uint32_t id, Peg where, bool on)
{
	if (duel.InFight()) { Say(NoteKind::Denied, "Not in a fight"); return false; }
	if (!(on ? prog.wardrobe.HangUp(id, where) : prog.wardrobe.TakeDown(where)))
	{
		if (where == Peg::Saddle) { Say(NoteKind::Denied, "No room", "The bag would hold less, and the shrines are full. Break something up at a smith first."); }
		return false;
	}
	// A saddle on a ridden horse counts from the next time she mounts, and a smaller pouch holds less.
	duel.hero.heals = std::min(duel.hero.heals, std::max(Doses(), Tune().healCharges));
	lures = std::min(lures, LureRoom());
	wantSave = true;
	return true;
}

// --- Trials of the smith, counted in play ---------------------------------------------------------------------------
void Game::Credit(Home h, int n)
{
	Wardrobe& w = prog.wardrobe;
	int proven = 0;
	std::string first;
	const auto Add = [&](Traits& t, Home at, const char* name)
	{
		const int goal = DeedGoal(at, t), was = t.deed;
		if (goal <= 0 || was >= goal) { return; }
		t.deed = static_cast<uint16_t>(std::min(was + n, goal));
		if (t.deed < goal) { return; }
		wantSave = true;
		// Weapons of a kind are proven together, often on the same blow. One word is enough for all of them.
		if (++proven == 1) { first = name; Say(NoteKind::Toast, name, std::string("Its trial is done. A smith with a seal can make it ") + GetRarity(static_cast<Rarity>(static_cast<int>(t.rarity) + 1)).name + "."); }
		else { notes.back() = {NoteKind::Toast, std::to_string(proven) + " trials done", first + (proven == 2 ? " and another like it" : " and others like it") + " are ready. A smith raises each by a tier, for a seal."}; }
	};
	if (h <= Home::Chest)
	{
		const int g = static_cast<int>(h), s = w.worn[g];
		if (s < 0) { return; }
		Traits& t = w.armor[s][g];
		if (!t.Set()) { t = w.Of(static_cast<ArmorSet>(s), static_cast<GearSlot>(g)); }
		Add(t, h, GetSet(static_cast<ArmorSet>(s)).piece[g]);
		return;
	}
	if (h <= Home::Pouch) { for (const uint32_t id : w.hung) { if (Find* f = w.FindById(id)) { if (HomeOf(f->Def().kind) == h) { Add(f->traits, h, f->Def().name); } } } return; }
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon a = static_cast<Weapon>(i);
		if (!prog.Owns(a) || HomeOf(a) != h) { continue; }
		if (!w.arms[i].Set()) { w.arms[i] = w.Of(a); }
		Add(w.arms[i], h, GetWeapon(a).name);
	}
}

void Game::GearEvent(const Event& e)
{
	// A ring of flags is practice. It can be entered again at once, so it neither pays nor proves anything.
	if (trial.On()) { return; }
	switch (e.type)
	{
	case Ev::Kill:
	{
		const Fighter* f = duel.Find(e.a);
		const bool chief = f && (f->elite || f->title);
		Credit(HomeOf(duel.hero.Current()), 1);
		if (chief)
		{
			Credit(Home::Head, 1); Work(Job::Elites, 1);
			// Those a guardian calls to its side carry nothing.
			if (f->encounter >= 0) { prog.wardrobe.salvage += SalvageYield(2); Hunted(); }
		}
		break;
	}
	case Ev::BossDown: Credit(HomeOf(duel.hero.Current()), 3); Credit(Home::Head, 2); Work(Job::Elites, 1); break;
	case Ev::Slay: Work(Job::Takedowns, 1); break;
	case Ev::Parry: Credit(Home::Bracers, 1); Work(Job::Parries, 1); break;
	case Ev::Dodged: Credit(Home::Boots, 1); break;
	case Ev::Burst:
		// Practice posts feel nothing. A cast counts where it lands, in GearTick.
		if (const Fighter* f = duel.Find(e.b); f && f->kind != Foe::Dummy) { Credit(Home::Charm, 1); Work(Job::Elements, 1); }
		break;
	case Ev::HealDone: if (e.b == 0 && e.v > 0.f) { Credit(Home::Pouch, 1); } break;
	case Ev::Clack: for (const Fighter& f : duel.foes) { if (f.Alive() && !f.aware && !f.IsBoss() && f.kind != Foe::Dummy && f.act != Act::Dormant && Dist(f.pos, e.pos) < 1250.f) { Credit(Home::Pouch, 1); break; } } break;
	default: break;
	}
}

void Game::GearTick(float dt)
{
	if (duel.blocks != blocks) { if (duel.blocks > blocks && !trial.On()) { Credit(Home::Chest, duel.blocks - blocks); } blocks = duel.blocks; }
	if (duel.castHits != castHits) { if (duel.castHits > castHits && !trial.On()) { Credit(Home::Charm, duel.castHits - castHits); Work(Job::Elements, duel.castHits - castHits); } castHits = duel.castHits; }
	if (Riding() && stride.Riding())
	{
		ridden += stride.Pace() * dt / 100.f;
		if (ridden >= 10.f) { const int m = static_cast<int>(ridden); ridden -= static_cast<float>(m); Credit(Home::Saddle, m); }
	}
	// Where the last of a broken patrol runs, and how long that can be read.
	trailT = std::max(0.f, trailT - dt);
	if (trailT <= 0.f) { trail.clear(); }
	if ((trailStep -= dt) <= 0.f)
	{
		trailStep = 0.3f;
		for (const Fighter& f : duel.foes)
		{
			if (!Flees(f)) { continue; }
			if (trail.empty()) { trailT = Perk(PerkKind::LastTrail) + 0.5f; }
			if (trail.size() < 120) { trail.push_back({f.pos.x, f.pos.y, f.pos.z + 2.f}); }
		}
	}
	// Whoever reached the end of the road is gone.
	for (Fighter& f : duel.foes)
	{
		if (f.encounter >= kCamps || !Flees(f) || Dist2D(f.pos, f.goal) > 200.f) { continue; }
		f.errand = false;
		if (Dist(f.pos, stride.pos) > 2200.f) { f.act = Act::Dead; f.t = 9.f; f.keep = false; Say(NoteKind::Toast, "One got away", "He took nothing but his boots."); }
	}
}

// --- Patrols ---------------------------------------------------------------------------------------------------------
// Whoever moves over the land belongs to the traffic in GameRoads.cpp. The watches of a few streets in the city stand
// where a quest needs them. Leaders, flight, spoils and tracks are the same for both.

/** A patrol has somebody in front, who carries what is worth carrying. */
void Game::Lead(Fighter& f, const char* title)
{
	if (f.title) { return; }
	f.title = title; f.maxHp *= 1.25f; f.hp = f.maxHp;
}

bool Game::Flees(const Fighter& f) const
{
	if (!f.errand || !f.Alive() || f.encounter < 0) { return false; }
	if (f.encounter < kCamps) { return f.role == Role::None; }
	// Somebody of a camp who runs for the bell is not running away, and neither is a messenger.
	return std::any_of(roads.errands.begin(), roads.errands.end(), [&](const Errand& e) { const Band b = roads.parties[static_cast<size_t>(e.party)].band; return e.fighter == f.id && !e.help && !GetBand(b).beasts && b != Band::Traveller && b != Band::Wounded; });
}

void Game::Muster(const Encounter& e, int id)
{
	if (e.path.size() < 2 || e.rescue) { return; }
	Fighter* first = nullptr;
	int n = 0;
	for (Fighter& f : duel.foes) { if (f.encounter == id && f.Alive()) { ++n; if (!first) { first = &f; } } }
	if (n >= 2) { Lead(*first, "Patrol leader"); }
}

/** Nobody of a patrol of n is left. The road is worth something for a while. */
void Game::Scattered(int n)
{
	Wardrobe& w = prog.wardrobe;
	const int scrap = SalvageYield(1 + n / 3);
	w.silver += 10 + 5 * n; w.salvage += scrap;
	char b[64];
	std::snprintf(b, sizeof(b), "%d silver, %d salvage.", 10 + 5 * n, scrap);
	Say(NoteKind::Toast, "The road is clear", b);
	Work(Job::Patrols, 1);
	wantSave = true;
}

/** Twice a second: who breaks and runs, and what the eye of a hunter can read on the ground. */
void Game::PatrolTracks()
{
	const float far = std::max(Perk(PerkKind::Tracks) * book.Mul(Stat::TrailSight), patrolT > 0.f ? 12000.f : 0.f);
	for (size_t i = 0; i < world->encounters.size(); ++i)
	{
		const Encounter& e = world->encounters[i];
		Live& l = live[i];
		if (e.path.size() < 2 || e.rescue || l.beaten || prog.cleared.count(e.id)) { continue; }
		if (l.out && !l.fled)
		{
			Fighter* last = nullptr;
			int n = 0;
			for (Fighter& f : duel.foes) { if (f.encounter == static_cast<int>(i) && f.Alive()) { ++n; last = &f; } }
			// He runs once.
			const bool wanted = quests.Active("north-watch") && e.id == "north-lane";
			if (n == 1 && !wanted && Breaks(*last, l.many))
			{
				l.fled = true;
				last->errand = true;
				last->goal = e.path[0];
				for (const Vec3& p : e.path) { if (Dist2D(p, stride.pos) > Dist2D(last->goal, stride.pos)) { last->goal = p; } }
				last->faces = DirYaw(last->goal - last->pos);
			}
		}
		if (far <= 0.f || Dist2D(e.pos, stride.pos) > 30000.f || quests.Quiet(e.id)) { continue; }
		for (size_t k = 0; k + 1 < e.path.size() && prints.size() < 160; ++k)
		{
			const Vec3 a = e.path[k], b = e.path[k + 1], d = Flat(b - a);
			const float len = Len(d), at = Dot(stride.pos - a, Norm(d));
			for (float s = std::max(0.f, std::floor((at - far) / kPrint) * kPrint); s < std::min(len, at + far) && prints.size() < 160; s += kPrint)
			{
				Vec3 p = a + Norm(d) * s;
				if (Dist2D(p, stride.pos) > far) { continue; }
				p.z = Lerp(a.z, b.z, s / std::max(len, 1.f));
				prints.push_back(p);
			}
		}
	}
	// A group of the roads leaves its tracks on the stretch it has behind it.
	for (const Party& p : roads.parties)
	{
		const BandDef& d = GetBand(p.band);
		if (far <= 0.f || !roaming || !p.on || !d.foes || d.beasts || p.band == Band::Hunter || p.duty == Duty::Gone || p.duty == Duty::Halt || p.Alive(true) == 0 || Dist2D(p.pos, stride.pos) > far + kStretch) { continue; }
		const bool loop = p.trail.empty() && p.lane >= 0 && roads.lanes[static_cast<size_t>(p.lane)].loop;
		for (float s = kPrint; s < kStretch && prints.size() < 160; s += kPrint)
		{
			const float at = p.at - static_cast<float>(p.way) * s;
			if (!loop && (at < 0.f || at > roads.Length(p))) { break; }
			const Vec3 q = roads.Spot(p, at);
			if (Dist2D(q, stride.pos) <= far) { prints.push_back(q); }
		}
	}
	if (trailT > 0.f && Perk(PerkKind::LastTrail) > 0.f) { prints.insert(prints.end(), trail.begin(), trail.end()); }
}

// --- Traders ---------------------------------------------------------------------------------------------------------
const Outpost* Game::TraderHere() const
{
	for (size_t i = 0; i < world->things.size(); ++i)
	{
		const Thing& t = world->things[i];
		if (t.camp < 0 || t.kind != ThingKind::Resident || Dist(t.pos, stride.pos) > 700.f || !ThingShown(i)) { continue; }
		const Outpost& o = world->outposts[static_cast<size_t>(t.camp)];
		if (t.id == "freed-" + o.id + "-trader") { return &o; }
	}
	return nullptr;
}

Stall Game::StallOf(const Outpost& o) const
{
	Stall s;
	s.id = o.id; s.place = o.name; s.region = o.region; s.camp = static_cast<int>(&o - world->outposts.data()); s.thing = "freed-" + o.id + "-trader";
	const Thing* t = world->FindThing(s.thing);
	s.who = t ? t->name : "Trader";
	return s;
}
Stall Game::StallOf(int party) const
{
	const Party& p = roads.parties[static_cast<size_t>(party)];
	Stall s;
	s.id = p.id; s.who = PasserName(party); s.region = p.region; s.party = party;
	return s;
}
Stall Game::StallOf(const Thing& t) const
{
	if (t.camp >= 0) { const Outpost& o = world->outposts[static_cast<size_t>(t.camp)]; if (t.id == "freed-" + o.id + "-trader") { return StallOf(o); } }
	Stall s;
	s.id = s.thing = t.id; s.who = quests.Name(t); s.region = t.region; s.town = world->ThingIndex(t.id);
	s.place = t.camp >= 0 ? world->outposts[static_cast<size_t>(t.camp)].name : GetRegion(t.region).name;
	return s;
}
bool Game::Sells(const Stall& s) const
{
	if (s.party < 0) { return s.camp >= 0 || (s.town >= 0 && Sells(world->things[static_cast<size_t>(s.town)])); }
	const Band b = roads.parties[static_cast<size_t>(s.party)].band;
	return b == Band::Merchant || b == Band::Caravan;
}
Stall Game::StallHere() const
{
	if (barter >= 0) { const Stall s = StallOf(barter); return Sells(s) ? s : Stall(); }
	if (!atStall.empty()) { const Thing* t = world->FindThing(atStall); return t ? StallOf(*t) : Stall(); }
	const Outpost* o = TraderHere();
	return o ? StallOf(*o) : Stall();
}
void Game::LeaveStall() { atTrader.clear(); atStall.clear(); barter = -1; }

float Game::Rate(const Stall& s) const
{
	int free = 0;
	for (const Outpost& o : world->outposts) { free += o.region == s.region && prog.freed.count(o.id) ? 1 : 0; }
	float rate = 1.f - 0.05f * static_cast<float>(std::min(free, 4));
	if (s.party >= 0 && Owes(s.party)) { rate -= 0.25f; }
	if (haggled == s.Key()) { rate += haggle > 0 ? -0.15f : 0.10f; }
	return rate;
}

/** Three things on the cloth. They change when a guardian falls or a piece of work is paid. */
std::vector<Ware> Game::Wares(const Stall& s) const
{
	const Wardrobe& w = prog.wardrobe;
	const float rate = Rate(s);
	Rng dice(ItemKey(s.id, w.seed ^ (static_cast<uint32_t>(w.turns) * 9973u)));
	std::vector<Ware> out;
	for (int i = 0; i < 3; ++i)
	{
		Ware v;
		do { v.def = dice.I(FindCount()); } while (std::any_of(out.begin(), out.end(), [&v](const Ware& u) { return u.def == v.def; }));
		v.rarity = static_cast<Rarity>(i + (dice.P(0.35f) ? 1 : 0));
		v.price = Asked(GetRarity(v.rarity).price, rate);
		v.id = s.id + "-" + std::to_string(i);
		v.sold = w.bought.count(v.id) > 0;
		v.traits = Roll(HomeOf(GetFind(v.def).kind), ItemKey(v.id, w.seed ^ (static_cast<uint32_t>(w.turns) * 6151u)), v.rarity);
		out.push_back(v);
	}
	return out;
}
bool Game::Buy(const Stall& s, int i)
{
	Wardrobe& w = prog.wardrobe;
	const std::vector<Ware> v = Wares(s);
	if (!s.Cloth() || !s.Open() || StallHere().id != s.id || i < 0 || i >= static_cast<int>(v.size()) || v[static_cast<size_t>(i)].sold) { return false; }
	const Ware& x = v[static_cast<size_t>(i)];
	if (w.silver < x.price) { Say(NoteKind::Denied, "Not enough silver"); return false; }
	if (w.Carried() >= w.BagRoom() && w.Stashed() >= kStash) { Say(NoteKind::Denied, "No room", "Break something up at a smith first."); return false; }
	w.silver -= x.price;
	w.bought.insert(x.id);
	Found(x.def, x.rarity, "stall-" + s.id, &x.traits);
	return true;
}

/** What lies beside the cloth, and what else can be asked. With people who sell nothing it is bread and talk. */
std::vector<Bargain> Game::Offers(const Stall& s) const
{
	std::vector<Bargain> out;
	const int silver = prog.wardrobe.silver;
	if (Sells(s))
	{
		// What the story says about this stall comes first: another price, another name, or nothing at all.
		const float rate = Rate(s);
		const std::vector<StallGood> own = quests.Stock(s.thing);
		const auto Lay = [&](const char* ware, const char* name, int usual, bool room, const char* full)
		{
			const int told = quests.Stocks(s.thing, ware);
			if (told == 0 && !s.Cloth()) { return; }
			if (told < 0) { if (s.Cloth()) { out.push_back({std::string(name) + ": none to be had", 0, false, ware}); } return; }
			std::string text = name; int ask = usual;
			for (const StallGood& g : own) { if (g.ware == ware) { text = g.name; ask = g.price; } }
			ask = Asked(ask, rate);
			out.push_back({room ? text : std::string(full), ask, room && silver >= ask, ware});
		};
		Lay("herbs", "Healing herbs", 30, duel.hero.heals < Doses(), "Herbs: you carry enough");
		Lay("salvage", "Three pieces of salvage", 45, true, "");
		Lay("ingot", "An ingot", 150, true, "");
		if (s.Cloth() || !own.empty()) { out.push_back({haggled == s.Key() ? "Ask for news" : "Haggle", 0, true, "haggle"}); }
		// What only this one has.
		for (const StallGood& g : own)
		{
			const Weapon arm = FindArm(g.ware);
			const int ask = Asked(g.price, rate);
			if (g.ware == "stones") { const bool room = lures < LureRoom(); out.push_back({room ? g.name : std::string("Stones: your pockets are full"), ask, room && silver >= ask, g.ware}); }
			else if (arm != Weapon::Count && !prog.Owns(arm)) { out.push_back({g.name, ask, silver >= ask, g.ware}); }
		}
		return out;
	}
	const bool well = duel.hero.hp >= duel.hero.MaxHp(book) - 1.f, paid = s.party >= 0 && Owes(s.party);
	out.push_back({"Ask about the road", 0, true, "road"});
	out.push_back({well ? "Bread: you are not hungry" : "Buy bread", 8, !well && silver >= 8, "bread"});
	out.push_back({paid ? "They want no silver" : "Give them ten silver", paid ? 0 : 10, !paid && silver >= 10, "gift"});
	return out;
}
bool Game::Deal(const Stall& s, int k)
{
	const std::vector<Bargain> all = Offers(s);
	if (k < 0 || k >= static_cast<int>(all.size())) { return false; }
	const Bargain& o = all[static_cast<size_t>(k)];
	Wardrobe& w = prog.wardrobe;
	if (!o.can) { Say(NoteKind::Denied, o.price > w.silver ? "You have " + std::to_string(w.silver) + " silver" : o.text); return false; }
	w.silver -= o.price;
	if (o.price > 0) { wantSave = true; }
	if (!Sells(s))
	{
		if (k == 0) { News(s); }
		else if (k == 1) { duel.hero.hp = std::min(duel.hero.MaxHp(book), duel.hero.hp + 45.f); Say(NoteKind::Toast, "Bread", "Still warm."); }
		else { Befriend(s.party); Say(NoteKind::Talk, s.who, "We will remember a face like yours. In a good way."); GiveXp(10, ""); }
		return true;
	}
	const Weapon arm = FindArm(o.ware);
	if (o.ware == "herbs") { ++duel.hero.heals; Say(NoteKind::Toast, "Healing herbs", "One charge."); }
	else if (o.ware == "salvage") { const bool piece = quests.Stocks(s.thing, o.ware) > 0; w.salvage += piece ? 1 : 3; Say(NoteKind::Toast, piece ? o.text : std::string("Three pieces of salvage")); }
	else if (o.ware == "ingot") { ++w.ingots; Say(NoteKind::Toast, "An ingot"); }
	else if (o.ware == "stones") { lures = LureRoom(); Say(NoteKind::Toast, o.text, "Bought."); }
	else if (arm != Weapon::Count) { Hand(arm, 10, "Bought and paid for."); }
	else
	{
		if (haggled == s.Key()) { News(s); return true; }
		// The people of a freed road give way more easily. One try, and the answer stands for the night.
		float chance = 0.4f + (s.party >= 0 && Owes(s.party) ? 0.6f : 0.f);
		for (const Outpost& c : world->outposts) { chance += c.region == s.region && prog.freed.count(c.id) ? 0.15f : 0.f; }
		haggled = s.Key(); haggle = Hash2(s.Key(), prog.night, 33u) < chance ? 1 : -1;
		Say(NoteKind::Talk, s.who, haggle > 0 ? "Fine. My mother would be ashamed of me." : "Now it costs more. Shall we go on?");
	}
	return true;
}
bool Game::Known(const std::string& ware) { return ware == "herbs" || ware == "salvage" || ware == "ingot" || ware == "stones" || FindArm(ware) != Weapon::Count; }

Contract Game::Work(const Stall& s) const
{
	static const int need[static_cast<int>(Job::Count)] = {2, 3, 12, 12, 4};
	const Wardrobe& w = prog.wardrobe;
	Rng dice(ItemKey(s.id, w.seed ^ (static_cast<uint32_t>(w.contracts) * 7919u) ^ 0xC0A7u));
	Contract c;
	const int k = dice.I(static_cast<int>(Job::Count));
	c.job = static_cast<Job>(k); c.need = need[k]; c.from = s.id;
	return c;
}
Cost Game::Pay(const Contract& c)
{
	static const Cost t[static_cast<int>(Job::Count)] = {{220, 6, 1}, {260, 8, 1}, {160, 5, 1}, {160, 5, 1}, {200, 6, 1}};
	return c.On() ? t[static_cast<int>(c.job)] : Cost();
}
std::string Game::Describe(const Contract& c)
{
	static const char* t[static_cast<int>(Job::Count)] = {"Break up patrols on the road", "Beat captains, leaders or guardians", "Parry blows", "Touch foes with an element", "Take foes who never saw you"};
	return c.On() ? t[static_cast<int>(c.job)] : "";
}
bool Game::TakeWork(const Stall& s)
{
	Wardrobe& w = prog.wardrobe;
	if (!s.Cloth() || !s.Open() || StallHere().id != s.id || w.contract.On()) { return false; }
	w.contract = Work(s);
	wantSave = true;
	return true;
}
bool Game::DropWork()
{
	if (!prog.wardrobe.contract.On()) { return false; }
	// Turned down, so the same trader thinks of something else next time.
	prog.wardrobe.contract = Contract(); ++prog.wardrobe.contracts;
	wantSave = true;
	return true;
}
bool Game::PayWork()
{
	Wardrobe& w = prog.wardrobe;
	if (!StallHere().Cloth() || !w.contract.Done()) { return false; }
	const Cost c = Pay(w.contract);
	w.silver += c.silver; w.salvage += c.salvage; w.ingots += c.ingots;
	w.contract = Contract(); ++w.contracts; ++w.turns; w.bought.clear();
	char b[80];
	std::snprintf(b, sizeof(b), "%d silver, %d salvage, %d ingot.", c.silver, c.salvage, c.ingots);
	Say(NoteKind::Reward, "Work paid", b);
	wantSave = true;
	return true;
}
void Game::Work(Job j, int n)
{
	Contract& c = prog.wardrobe.contract;
	if (c.job != j || c.Done()) { return; }
	c.have = std::min(c.have + n, c.need);
	if (c.Done()) { Say(NoteKind::Toast, "Work done", "Any trader will pay for it, at a free outpost or on the road."); wantSave = true; }
}
} // namespace ab
