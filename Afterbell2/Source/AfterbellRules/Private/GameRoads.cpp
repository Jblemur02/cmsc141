#include "ab/Game.h"
#include <cctype>
#include <cstdio>

// The living roads round Ren: who steps out of the numbers and into the world, what he does there, and what is
// left of him when she has gone. Traffic keeps everybody else.
namespace ab
{
namespace
{
constexpr float kOut = 125.f * kM;       // bodies are drawn up to 126 m, so they come into being where nobody can see it
constexpr float kNear = 60.f * kM;       // never nearer than this
constexpr float kPlain = 108.f * kM;     // nearer than this only behind something
constexpr float kBack = 90.f * kM;       // and behind her only from here on
constexpr float kFold = 150.f * kM;      // back into numbers
constexpr float kWindow = 130.f;         // one of three such stretches of time is calm
constexpr float kAlert = 240.f;          // seconds a warned camp stands to arms
constexpr float kAnswer = 700.f * kM;    // a camp sends men this far
constexpr double kKeeps = 300.0;         // seconds a print lasts in dry mud
constexpr float kLeash = 110.f * kM;
constexpr uint32_t kThanks = 1u << 20;   // they owe her something
constexpr float kLag = 540.f, kLed = 215.f; // a cart rolls this far behind the first man, because its horse walks between them. A pack animal needs less

struct Named { const char* name; const char* note; const char* marks; const char* tracks; };
/** One for each region, in the order of the regions. */
const Named kNamed[] = {
	{"Halmar the Toll-Taker", "He counts travelers. If you hear a coin fall on the stones, walk the other way. The last three did not.", "A tally cut into the bark. Forty-one strokes, the newest still wet.", "Three men, one of them heavy. They walk the same round again and again."},
	{"Greyjaw", "Greyjaw took two dogs and a mule this week. It goes round its hill at dusk, always the same way.", "Claw marks, higher than a man can reach.", "One print as wide as two hands, and smaller ones beside it."},
	{"Old Barnacle", "Do not buy from the big man with the shield. He keeps what he finds in the pockets.", "Shells pressed into the mud in a ring. Somebody's idea of a border.", "Deep heels. He carries iron and does not hurry."},
	{"Soot Anselm", "Anselm was a stoker. He still looks for warm things.", "Black hands on the stone, a row of them, leading away from the road.", "Ash in every footprint."},
	{"Whitefinger", "She never misses to the left. Keep to her right and keep moving.", "A stone the size of an egg, driven into the wood.", "Light steps. They stop often, and turn, and look back at the road."},
	{"The Borrowed Face", "If somebody you know waves at you up there, do not wave back.", "A mask hangs here. The inside is still warm.", "Footprints that start in the middle of the path."},
	{"Salt Margit", "Margit marks what is hers with salt. Do not step over the line.", "A white line across the ground, drawn today.", "Bare feet, and something dragged beside them."},
	{"The Dune Clerk", "He asks your name and writes it down. Give him another one.", "A list of names, scratched into a slab. Most are crossed out.", "Very even steps. He counts them."},
	{"Rustbeard", "Rustbeard takes the iron off the dead first and off the living after.", "Nails, bent and laid in a row.", "Iron soles. Three men, close together."},
	{"Bramble Nan", "Nan's thorns grow where she sleeps. You will know the place.", "A wreath of thorns on a stake. It was not there yesterday.", "Something with a limp went through here, and two that follow it."},
	{"The Glass Usher", "It will show you to your seat. Do not sit down.", "Slivers of glass in a circle, all pointing inward.", "Prints that shine a little."},
	{"The Ferrier's Hound", "It waited for its master for nine years. Now it waits for anyone.", "A collar, chewed through.", "Paws, going round and round the same place."}};
constexpr size_t kNames = sizeof(kNamed) / sizeof(kNamed[0]);

bool Wheeled(const Party& p) { return p.band == Band::Escort || p.band == Band::Caravan || p.band == Band::Merchant; }
/** How far to the side people walk. Beside a cart, and not between its shafts. */
float Berth(const Party& p) { return Wheeled(p) ? 170.f : 70.f; }

const char* kSellers[] = {"Salt carter", "Rope seller", "Tea carrier", "Lamp-oil seller", "Herb woman", "Tinker"};
const char* kOmens[] = {"Hoofbeats", "Birds lift off", "A hand bell", "Fresh tracks", "A light", "Howling", "Low singing", "A horn", "Thunder", "A gunshot"};
static_assert(sizeof(kOmens) / sizeof(kOmens[0]) == static_cast<size_t>(Omen::Count));

std::string TravellerId(Region r, int k) { return "road-" + std::string(GetRegion(r).id) + "-" + std::to_string(k); }
const char* Heading(const Vec3& d)
{
	static const char* names[] = {"north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"};
	return names[(static_cast<int>(std::floor((Wrap180(DirYaw(d)) + 360.f + 22.5f) / 45.f))) % 8];
}
} // namespace

const char* OmenText(Omen o) { return o < Omen::Count ? kOmens[static_cast<int>(o)] : ""; }

const char* HunterOf(Region r) { return kNamed[static_cast<size_t>(r) % kNames].name; }
const char* Game::HunterName(Region r) const { return HunterOf(r); }
bool Game::HunterAlive(Region r) const { return !prog.hunted.count(std::string(GetRegion(r).id) + "-hunter"); }
bool Game::ClueShown(const Traffic::Clue& c) const { return HunterAlive(c.region) && !prog.hunted.count(c.id); }
bool Game::Owes(int party) const { return (roads.parties[static_cast<size_t>(party)].told & kThanks) != 0u; }
void Game::Befriend(int party) { roads.parties[static_cast<size_t>(party)].told |= kThanks; }
bool Game::CalmRide() const { return (static_cast<int>(prog.seconds / static_cast<double>(kWindow)) + prog.night) % 3 == 2; }

void Game::Tell(Omen what, const Vec3& at)
{
	const Vec3 to = at - stride.pos;
	const float far = Len2D(to);
	// The sound itself is placed near her on the right side, because the real source is out of earshot for any host.
	const Vec3 dir = Norm(Flat(to), YawDir(lens.yaw)), near = stride.pos + dir * std::min(far, 3200.f) + Vec3(0.f, 0.f, 160.f);
	// Behind a wall or a hill it is softer.
	const bool wall = probe->Ray(stride.pos + Vec3(0.f, 0.f, 160.f), near).hit;
	events.push_back({Ev::Omen, what == Omen::Birds && far < 14000.f ? at : near, dir, static_cast<int>(what), wall ? 1 : 0, far / kM, kOmens[static_cast<int>(what)]});
	for (Herald& s : signs) { if (s.what == what && s.t < 4.f) { s.at = at; s.metres = far / kM; return; } }
	signs.push_back({what, at, far / kM, 0.f});
	if (signs.size() > 5) { signs.erase(signs.begin()); }
}

void Game::Loud(const Vec3& at, float reach)
{
	duel.noises.push_back({at, reach});
	for (size_t i = 0; i < world->things.size(); ++i)
	{
		const Thing& t = world->things[i];
		if (t.kind != ThingKind::Resident || std::fabs(t.pos.x - at.x) > reach + 3000.f || std::fabs(t.pos.y - at.y) > reach + 3000.f) { continue; }
		const Vec3 p = ThingPos(i);
		if (Dist2D(p, at) > reach || folk[i].mood == Folk::Mood::Flee) { continue; }
		Folk& f = folk[i];
		const Vec3 away = Norm(Flat(p - at), YawDir(t.yaw));
		f.pos = p; f.goal = p + away * (t.look >= 20 ? 3000.f : 1400.f); f.mood = Folk::Mood::Flee; f.t = 0.f;
	}
	for (Passer& p : passers) { if (Dist2D(p.pos, at) < reach) { p.mood = Passer::Mood::Cower; p.t = 0.f; } }
	// Four-legged hunters are bold with people and not with thunder that somebody carries.
	if (reach < 2600.f) { return; }
	for (size_t i = 0; i < roads.parties.size(); ++i)
	{
		Party& p = roads.parties[i];
		if (p.band != Band::Pack || !p.out) { continue; }
		for (size_t k = 0; k < p.men.size(); ++k)
		{
			const Fighter* f = duel.Find(p.men[k].fighter);
			if (f && f->Alive() && !p.men[k].away && Dist2D(f->pos, at) < reach) { Send(i, static_cast<int>(k), false); }
		}
	}
}

// ---- Tonight, and what a save keeps ----

void Game::DealRoads(bool fresh)
{
	if (fresh)
	{
		passers.clear(); carts.clear(); keepers.clear(); signs.clear(); tracks.clear(); glims.clear(); hearsay.clear(); trace.clear(); washed.clear(); cleared.clear();
		quiet = 0.f; barter = haggled = -1; lastShot = felled = 0;
		folk.assign(world->things.size(), {});
		wards.clear(); treks.clear(); onArm = helping = -1;
	}
	if (fresh) { roads.errands.clear(); std::fill(roads.alert.begin(), roads.alert.end(), 0.f); for (Party& p : roads.parties) { p.turn = -1; p.on = p.out = p.shy = false; p.duty = Duty::Gone; } }
	roads.Deal(prog.night, prog.freed, prog.hunted, prog.rescued);
}

void Game::NewNight()
{
	++prog.night;
	DealRoads(false);
	haggled = -1;
}

/** Everyone goes back into the numbers. `bodies`: the fighters are still in the duel and have to leave it. */
void Game::FoldRoads(bool bodies)
{
	for (size_t i = 0; i < roads.parties.size(); ++i)
	{
		Party& p = roads.parties[i];
		if (p.out) { Fold(i); }
		p.shy = Dist2D(p.pos, stride.pos) < kBack;
		p.gap = 1e9f; p.told &= kThanks;
	}
	for (Errand& e : roads.errands) { e.fighter = -1; }
	if (bodies) { duel.foes.erase(std::remove_if(duel.foes.begin(), duel.foes.end(), [](const Fighter& f) { return f.encounter >= kParties; }), duel.foes.end()); }
	passers.clear(); carts.clear(); signs.clear(); glims.clear();
	barter = -1;
}

void Game::KeepRoads()
{
	prog.parties.clear(); prog.errands.clear(); prog.alerts.clear(); prog.quiet = quiet;
	for (const Party& p : roads.parties)
	{
		if (!p.on || p.turn < 0 || prog.hunted.count(p.id)) { continue; }
		PartySave s;
		s.band = GetBand(p.band).id; s.lane = p.lane < 0 || p.band == Band::Relief ? "" : roads.lanes[static_cast<size_t>(p.lane)].id;
		s.turn = p.turn; s.way = p.way; s.duty = static_cast<int>(p.duty); s.at = p.at; s.wait = std::max(p.wait, 0.f); s.seen = p.seen; s.thanks = (p.told & kThanks) != 0u;
		for (size_t k = 0; k < p.men.size() && k < 8; ++k) { s.alive |= p.men[k].alive ? 1u << k : 0u; s.away |= (p.men[k].away ? 1u << k : 0u); }
		prog.parties[p.id] = s;
	}
	for (const Errand& e : roads.errands) { const Fighter* f = duel.Find(e.fighter); prog.errands.push_back({roads.parties[static_cast<size_t>(e.party)].id, e.camp < 0 ? "" : world->outposts[static_cast<size_t>(e.camp)].id, e.man, f ? f->pos : e.pos, e.seen, e.help}); }
	for (size_t i = 0; i < roads.alert.size(); ++i) { if (roads.alert[i] > 0.f) { prog.alerts[world->outposts[i].id] = roads.alert[i]; } }
}

void Game::FetchRoads()
{
	DealRoads(true);
	quiet = prog.quiet;
	for (size_t i = 0; i < world->outposts.size(); ++i) { const auto a = prog.alerts.find(world->outposts[i].id); if (a != prog.alerts.end()) { roads.alert[i] = a->second; } }
	for (size_t i = 0; i < roads.parties.size(); ++i)
	{
		Party& p = roads.parties[i];
		const auto it = prog.parties.find(p.id);
		if (it == prog.parties.end()) { continue; }
		const PartySave& s = it->second;
		Duty duty = static_cast<Duty>(s.duty);
		if (p.band == Band::Relief)
		{
			p.on = false;
			if (duty == Duty::Gone || !roads.Relieve(p.camp, s.seen, s.turn)) { roads.Recall(i, s.band, "", s.turn); duty = Duty::Gone; }
			p.turn = s.turn;
		}
		else { roads.Recall(i, s.band, s.lane, s.turn); }
		for (size_t k = 0; k < p.men.size(); ++k) { p.men[k].alive = ((s.alive >> k) & 1u) != 0u; p.men[k].away = ((s.away >> k) & 1u) != 0u; }
		p.duty = duty; p.way = s.way; p.wait = s.wait; p.at = Clamp(s.at, 0.f, roads.Length(p)); p.sent = s.away != 0u; p.seen = s.seen; p.told = s.thanks ? kThanks : 0u;
		p.pos = roads.Spot(p, p.at);
	}
	for (const ErrandSave& s : prog.errands)
	{
		const int i = roads.Find(s.party);
		int camp = -1;
		for (size_t k = 0; k < world->outposts.size(); ++k) { if (world->outposts[k].id == s.camp) { camp = static_cast<int>(k); } }
		if (i < 0) { continue; }
		Party& p = roads.parties[static_cast<size_t>(i)];
		if (!p.on || s.man >= static_cast<int>(p.men.size()) || !p.men[static_cast<size_t>(s.man)].alive) { continue; }
		Errand e;
		e.party = i; e.man = s.man; e.camp = camp; e.pos = s.pos; e.seen = s.seen; e.help = s.help; e.pace = p.men[static_cast<size_t>(s.man)].rider ? 1150.f : s.help ? 520.f : 430.f;
		if (e.camp >= 0 && !roads.Homeward(p, s.pos, e.camp, e.way)) { continue; }
		if (e.camp < 0) { e.way = {s.pos, p.pos}; }
		Traffic::Measure(e.way, e.at);
		p.men[static_cast<size_t>(s.man)].away = true;
		roads.errands.push_back(e);
	}
	for (Party& p : roads.parties) { p.shy = Dist2D(p.pos, stride.pos) < kBack; }
	prog.parties.clear(); prog.errands.clear(); prog.alerts.clear();
}

// ---- Into the world and out of it ----

bool Game::InSight(const Vec3& p) const
{
	if (std::fabs(Wrap180(DirYaw(p - lens.eye) - lens.yaw)) > 62.f) { return false; }
	return !probe->Ray(lens.eye, p + Vec3(0.f, 0.f, 170.f)).hit || !probe->Ray(lens.eye, p + Vec3(0.f, 0.f, 60.f)).hit;
}

bool Game::MayShow(const Party& p, const Vec3& at, bool foes) const
{
	const float d = Dist2D(at, stride.pos);
	if (p.shy || d > kOut || d < kNear || trial.On() || duel.boss.Active() || travelling) { return false; }
	if (d < kBack && std::fabs(Wrap180(DirYaw(at - stride.pos) - lens.yaw)) > 90.f) { return false; }
	int with = 0;
	for (const Party& q : roads.parties) { with += &q != &p && q.out && (q.Alive(true) > 0) == foes ? 1 : 0; }
	if (foes)
	{
		// One quarrel at a time, a pause after it, and stretches of road where nothing happens at all.
		if (with > 0 || quiet > 0.f || duel.InFight() || (CalmRide() && p.band != Band::Relief) || roads.InRest(at)) { return false; }
		for (const std::pair<Vec3, float>& c : cleared) { if (Dist2D(c.first, at) < 90.f * kM) { return false; } }
		for (size_t i = 0; i < world->outposts.size(); ++i)
		{
			const Outpost& o = world->outposts[i];
			const float gap = Dist2D(o.pos, at);
			if (prog.freed.count(o.id) ? gap < o.radius + 30.f * kM : posts[i].out && gap < o.radius + 20.f * kM) { return false; }
		}
		for (size_t i = 0; i < live.size(); ++i) { if (live[i].out && !live[i].beaten && Dist2D(world->encounters[i].pos, at) < 70.f * kM) { return false; } }
	}
	else if (with >= 3) { return false; }
	// It is not enough that the middle of the group is out of sight. Robbers lie well to the side of it, and a cart rolls behind.
	Vec3 dir, mid = at;
	roads.Spot(p, p.at, &dir);
	if (!Firm(mid, 34.f)) { mid = at; }
	int k = 0;
	for (const Member& m : p.men)
	{
		if (!m.alive || m.away) { continue; }
		// Where he will really stand: a step to the side of a rock can bring him into view.
		Vec3 q = Station(p, m, k++, mid, dir * static_cast<float>(p.way));
		if (!Firm(q, 32.f)) { q = mid; }
		const float far = Dist2D(q, stride.pos);
		if (far < kNear || (far < kPlain && InSight(q)) || (far < kBack && std::fabs(Wrap180(DirYaw(q - stride.pos) - lens.yaw)) > 90.f)) { return false; }
	}
	if (Wheeled(p) && d < kPlain && InSight(roads.Spot(p, p.at - static_cast<float>(p.way) * (kLag + 160.f)))) { return false; }
	return d > kPlain || !InSight(at);
}

/** Where the k-th of them stands when they come into the world. `dir`: the way they are going. */
Vec3 Game::Station(const Party& p, const Member& m, int k, const Vec3& mid, const Vec3& dir) const
{
	const Vec3 side(-dir.y, dir.x, 0.f);
	const float s = static_cast<float>(k), hand = k % 2 ? 1.f : -1.f;
	if (p.duty != Duty::Halt) { return (k > 0 ? roads.Spot(p, p.at - static_cast<float>(p.way) * s * 190.f) : mid) + side * (k > 0 ? hand * Berth(p) : 0.f); }
	if (m.foe == Foe::Count) { return mid + side * (130.f + 60.f * s) - dir * (90.f * s); }
	if (p.band == Band::Ambush) { return mid + side * (hand * (620.f + 80.f * s)) + dir * (130.f * s - 220.f); }
	return mid + YawDir(120.f * s + 30.f) * 380.f;
}

bool Game::Firm(Vec3& p, float width) const
{
	for (const float side : {0.f, 90.f, -90.f, 180.f, -180.f})
	{
		Vec3 q = p + YawDir(side) * std::fabs(side);
		// Beside a road the bank can be higher than a man.
		const float land = world->MeshHeight(q.x, q.y), z = probe->Ground({q.x, q.y, (std::fabs(land - p.z) < 500.f ? std::max(land, p.z) : p.z) + 130.f}, 600.f);
		if (z < -1e8f || !probe->Free({q.x, q.y, z + 45.f}, width, 120.f)) { continue; }
		p = {q.x, q.y, z};
		return true;
	}
	return false;
}

void Game::Show(size_t i)
{
	Party& p = roads.parties[i];
	const BandDef& d = GetBand(p.band);
	const int id = kParties + static_cast<int>(i);
	Vec3 dir;
	Vec3 mid = roads.Spot(p, p.at, &dir);
	if (!Firm(mid, 34.f)) { p.held = 2.f; return; }
	dir = dir * static_cast<float>(p.way);
	const bool still = p.duty == Duty::Halt;
	// The first who does not run errands leads. Once he has fallen, nobody takes his place.
	int first = -1, foes = 0;
	for (size_t n = 0; n < p.men.size(); ++n) { if (p.men[n].foe != Foe::Count) { ++foes; if (first < 0 && p.men[n].role != Role::Runner) { first = static_cast<int>(n); } } }
	if (foes < 2 || d.beasts || p.band == Band::Hunter || p.band == Band::Traveller || p.band == Band::Wounded) { first = -1; }
	int k = 0;
	for (size_t n = 0; n < p.men.size(); ++n)
	{
		Member& m = p.men[n];
		m.fighter = -1;
		if (!m.alive || m.away) { continue; }
		Vec3 at = Station(p, m, k++, mid, dir);
		const float yaw = still && m.foe != Foe::Count ? DirYaw(mid - at) : DirYaw(dir);
		if (!Firm(at, 32.f)) { at = mid; }
		if (m.foe == Foe::Count)
		{
			Passer q;
			q.party = static_cast<int>(i); q.man = static_cast<int>(n); q.look = m.look; q.pos = q.goal = at; q.yaw = yaw; q.light = d.light && k == 1;
			q.mood = still ? Passer::Mood::Cower : Passer::Mood::Go;
			passers.push_back(q);
			if (still) { duel.allies.push_back({id, at, p.band == Band::Wounded ? kHurtLife : 60.f}); }
			continue;
		}
		Fighter& f = *duel.Find(duel.AddFoe(m.foe, at, yaw, id, Scale()));
		m.fighter = f.id;
		f.role = m.role; f.pace = d.pace; f.goal = at; f.faces = yaw;
		if (m.rider) { f.mounted = true; f.height = 265.f; f.radius = 60.f; }
		if (p.band == Band::Hunter && n == 0) { f.elite = true; f.light = false; f.keep = true; f.maxHp *= 2.3f; f.hp = f.maxHp; f.maxGuard *= 1.6f; f.guard = f.maxGuard; f.title = HunterName(p.region); }
		if (first == static_cast<int>(n)) { Lead(f, p.band == Band::Ambush || p.band == Band::Caravan ? "Robber chief" : "Patrol leader"); }
	}
	const auto Set = [&](Cart::Kind kind, const Vec3& at) { Cart c; c.kind = kind; c.id = cartId++; c.party = static_cast<int>(i); c.pos = at; c.yaw = DirYaw(dir) + (kind == Cart::Kind::Broken ? 34.f : 0.f); const float z = probe->Ground(at + Vec3(0.f, 0.f, 130.f), 500.f); if (z > -1e8f) { c.pos.z = z; } carts.push_back(c); };
	if (p.band == Band::Escort || p.band == Band::Caravan) { Set(Cart::Kind::Cart, still ? mid : roads.Spot(p, p.at - static_cast<float>(p.way) * kLag)); }
	if (p.band == Band::Ambush) { Set(Cart::Kind::Broken, mid); }
	if (p.band == Band::Merchant) { const bool pack = Hash2(static_cast<int>(i), p.turn, 5u) < 0.5f; Set(pack ? Cart::Kind::Pack : Cart::Kind::Cart, roads.Spot(p, p.at - static_cast<float>(p.way) * (pack ? kLed : kLag))); }
	p.out = true; p.led = false; p.alarm = 0.f; p.spent = 0.f;
}

void Game::Fold(size_t i)
{
	Party& p = roads.parties[i];
	const int id = kParties + static_cast<int>(i);
	const Fighter* lead = nullptr;
	for (Member& m : p.men)
	{
		if (m.away || m.fighter < 0) { continue; }
		const Fighter* f = duel.Find(m.fighter);
		if (f) { m.alive = f->Alive(); if (m.alive && !lead) { lead = f; } }
	}
	if (lead && p.duty != Duty::Halt) { p.at = roads.Nearest(p, lead->pos); }
	for (Member& m : p.men) { if (!m.away) { m.fighter = -1; } }
	p.hint = 0; p.pos = roads.Spot(p, p.at);
	p.out = p.led = false; p.alarm = 0.f; p.shy = false;
	if (p.extra && p.camp >= 0 && prog.freed.count(world->outposts[static_cast<size_t>(p.camp)].id)) { p.on = false; p.duty = Duty::Gone; }
	if (p.Alive(false) == 0) { p.duty = Duty::Gone; }
	const auto Runs = [this](int fighter) { return std::any_of(roads.errands.begin(), roads.errands.end(), [fighter](const Errand& e) { return e.fighter == fighter; }); };
	duel.foes.erase(std::remove_if(duel.foes.begin(), duel.foes.end(), [&](const Fighter& f) { return f.encounter == id && !Runs(f.id); }), duel.foes.end());
	duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [id](const Ally& a) { return a.id == id; }), duel.allies.end());
	passers.erase(std::remove_if(passers.begin(), passers.end(), [i](const Passer& q) { return q.party == static_cast<int>(i); }), passers.end());
	carts.erase(std::remove_if(carts.begin(), carts.end(), [i](const Cart& c) { return c.party == static_cast<int>(i) && c.kind != Cart::Kind::Loose; }), carts.end());
	if (barter == static_cast<int>(i)) { LeaveStall(); }
}

void Game::Unhorse(Fighter& f, bool thrown)
{
	if (!f.mounted) { return; }
	const FoeDef& d = GetFoe(f.kind);
	f.mounted = false; f.height = d.height; f.radius = d.radius;
	Cart c;
	c.kind = Cart::Kind::Loose; c.id = cartId++; c.pos = f.pos; c.yaw = f.yaw; c.vel = YawDir(f.yaw) * 700.f;
	carts.push_back(c);
	for (Party& p : roads.parties) { for (Member& m : p.men) { if (m.fighter == f.id) { m.rider = false; } } }
	for (Errand& e : roads.errands) { if (e.fighter == f.id) { roads.parties[static_cast<size_t>(e.party)].men[static_cast<size_t>(e.man)].rider = false; e.pace = 480.f; f.pace = e.pace; } }
	if (!thrown || !f.Alive()) { return; }
	f.act = Act::Stagger; f.t = 0.f; f.hold = 1.2f; f.mv = nullptr;
	f.push = YawRight(f.yaw) * (f.strafe * 420.f);
}

// ---- A group on its way ----

void Game::March(size_t i, float dt)
{
	Party& p = roads.parties[i];
	const BandDef& d = GetBand(p.band);
	const int id = kParties + static_cast<int>(i);
	p.spent += dt;
	int foes = 0, up = 0, aware = 0, stirred = 0, there = 0, gone = 0, last = -1, runner = -1;
	float far = 1e9f;
	Fighter* lead = nullptr;
	for (size_t k = 0; k < p.men.size(); ++k)
	{
		Member& m = p.men[k];
		if (m.foe == Foe::Count) { continue; }
		++foes;
		if (m.away) { continue; }
		Fighter* f = duel.Find(m.fighter);
		if (!f) { m.fighter = -1; gone += m.alive ? 1 : 0; continue; }
		++there;
		far = std::min(far, Dist2D(f->pos, stride.pos));
		m.alive = f->Alive();
		if (!m.alive) { Unhorse(*f, false); continue; }     // a knife or a fire unseats a man as well as a blow
		++up; last = static_cast<int>(k);
		aware += f->aware ? 1 : 0; stirred += f->mind != Mind::Calm ? 1 : 0;
		if (m.role == Role::Runner) { runner = static_cast<int>(k); }
		if (!lead) { lead = f; }
		f->home = f->pos;
		if (f->mounted && f->aware && m.role != Role::Runner && f->act == Act::Free) { Unhorse(*f, false); }
		if (f->aware && Dist2D(f->pos, p.pos) > kLeash && Dist2D(f->pos, stride.pos) > 1400.f) { f->aware = false; f->doubt = 0.3f; f->mind = Mind::Calm; f->lost = 0.f; }
	}
	for (const Passer& q : passers) { if (q.party == static_cast<int>(i)) { ++there; far = std::min(far, Dist2D(q.pos, stride.pos)); } }
	for (const Cart& c : carts) { if (c.party == static_cast<int>(i)) { ++there; far = std::min(far, Dist2D(c.pos, stride.pos)); } }
	const auto Home = [&] { Fold(i); if (p.turn != prog.night) { DealRoads(false); } };
	// Nothing of them is left in the world, or somebody cleared the field under them. That is no victory.
	if (there == 0 || (gone > 0 && up == 0)) { Home(); return; }

	p.alarm = aware > 0 ? p.alarm + dt : 0.f;
	if (p.band == Band::Hunter && !p.men[0].alive && !prog.hunted.count(p.id))
	{
		// Paid out once in a lifetime, whatever else happens to the rest of them.
		prog.hunted.insert(p.id);
		Wardrobe& w = prog.wardrobe;
		const int scrap = SalvageYield(12);
		w.silver += 320; w.salvage += scrap; w.ingots += 2;
		std::string piece;
		const int set = static_cast<int>(p.region);
		for (int g = 0; g < kGearSlots && set < kSets && piece.empty(); ++g) { if (w.Grant(static_cast<ArmorSet>(set), static_cast<GearSlot>(g))) { piece = std::string(GetSet(static_cast<ArmorSet>(set)).piece[g]) + ", "; } }
		if (piece.empty()) { w.ingots += 2; }
		Say(NoteKind::Title, HunterName(p.region), "Dead. The land is a little wider now.");
		Say(NoteKind::Reward, "A hunter's hoard", piece + "320 silver, " + std::to_string(scrap) + " salvage, " + (piece.empty() ? "4" : "2") + " ingots.");
		GiveXp(400, "");
		quests.Tidy();
		wantSave = true;
	}
	if (foes > 0 && up == 0 && p.duty != Duty::Gone && p.alarm <= 0.f)
	{
		const bool before = (p.told & kThanks) != 0u;
		if (!before) { Settle(i); }
	}
	if (aware > 0 && !p.sent && p.duty != Duty::Gone)
	{
		// One runs for help at once if that is his work. The last man standing only runs.
		if (runner >= 0 && p.alarm > 0.7f && !d.beasts) { Send(i, runner, true); }
		else if (up == 1 && last >= 0 && p.alarm > 1.2f && p.band != Band::Hunter && Breaks(*lead, foes)) { Send(i, last, false); }
	}
	if (far > (p.band == Band::Wounded ? 1.5f : 1.f) * kFold && aware == 0) { Home(); return; }

	if (p.band == Band::Caravan && p.duty == Duty::Halt && up > 0 && aware == 0 && stirred == 0 && p.spent > 90.f)
	{
		p.duty = Duty::Walk;
		for (Cart& c : carts) { if (c.party == static_cast<int>(i)) { c.empty = true; } }
		for (Member& m : p.men) { if (m.foe == Foe::Count) { m.away = true; } }
		for (Passer& q : passers) { if (q.party == static_cast<int>(i)) { q.mood = Passer::Mood::Flee; q.t = 0.f; } }
		duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [id](const Ally& a) { return a.id == id; }), duel.allies.end());
		if (far < 9000.f) { Say(NoteKind::Toast, "The caravan was robbed", "They take what they can carry."); }
	}
	if (!lead) { if (p.duty == Duty::Walk) { roads.Step(p, dt); } return; }

	const bool calm = aware == 0 && stirred == 0;
	if (!calm) { p.led = true; }
	else if (p.led) { p.led = false; if (p.duty != Duty::Halt) { p.at = roads.Nearest(p, lead->pos); p.hint = 0; } }
	const Vec3 spot = roads.Spot(p, p.at);
	const float gap = Dist2D(lead->pos, spot), walk = lead->mounted ? 430.f : 260.f;
	if (calm && gap < walk) { const Duty was = p.duty; roads.Step(p, dt); if (was == Duty::Seek && p.duty == Duty::Search) { duel.Warn(id, p.seen, 0.62f); } }
	else if (calm && gap > 1500.f && p.duty != Duty::Halt) { p.at = roads.Nearest(p, lead->pos); }
	const bool resting = p.wait > 0.f || p.duty == Duty::Halt || p.duty == Duty::Gone;
	int n = 0;
	const bool track = (static_cast<int>(clock * 3.0) != static_cast<int>((clock - static_cast<double>(dt)) * 3.0));
	for (Member& m : p.men)
	{
		if (m.foe == Foe::Count || m.away || !m.alive) { continue; }
		Fighter* f = duel.Find(m.fighter);
		if (!f) { continue; }
		const float s = static_cast<float>(n++);
		if (f->mind == Mind::Search && track)
		{
			// Somebody who looks for her reads the mud.
			for (size_t t = trace.size(); t-- > 0;)
			{
				if (sky.wash - trace[t].wash > 80.0) { break; }
				if (Dist2D(trace[t].pos, f->pos) > 340.f) { continue; }
				f->goal = f->lead = trace[std::min(t + 3, trace.size() - 1)].pos; f->idle = 0.f; f->mindT = std::min(f->mindT, 10.f);
				break;
			}
		}
		if (f->aware || f->mind != Mind::Calm) { continue; }
		// Whoever lies in wait goes back to the bait when he has lost her.
		if (p.duty == Duty::Halt && Dist2D(f->pos, spot) > 1200.f && Dist2D(f->goal, spot) > 1200.f) { f->goal = spot + YawDir(120.f * s + 30.f) * 420.f; f->faces = DirYaw(spot - f->goal); f->pace = d.pace; }
		if (resting) { if (p.duty != Duty::Halt && s > 0.f && Dist2D(f->goal, f->pos) > 600.f) { f->goal = spot + YawDir(90.f * s) * 160.f; } continue; }
		Vec3 dir;
		const Vec3 at = roads.Spot(p, p.at - static_cast<float>(p.way) * s * (m.rider ? 330.f : 190.f), &dir);
		f->goal = at + Vec3(-dir.y, dir.x, 0.f) * (s > 0.f ? (n % 2 ? Berth(p) : -Berth(p)) : 0.f);
		f->faces = DirYaw(dir * static_cast<float>(p.way));
		f->pace = d.pace * Clamp(Dist2D(f->goal, f->pos) / 190.f, 0.45f, 1.7f);
	}
}

/** Nobody of them is left to fight. */
void Game::Settle(size_t i)
{
	Party& p = roads.parties[i];
	if (p.band == Band::Wounded) { Freed(i); return; }
	const int id = kParties + static_cast<int>(i);
	Vec3 at = p.pos;
	for (const Member& m : p.men) { if (const Fighter* f = duel.Find(m.fighter)) { at = f->pos; } }
	quiet = std::max(quiet, 140.f + 40.f * Hash2(static_cast<int>(i), static_cast<int>(prog.seconds), 3u));
	cleared.push_back({at, static_cast<float>(prog.seconds)});
	duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [id](const Ally& a) { return a.id == id; }), duel.allies.end());
	const bool people = std::any_of(p.men.begin(), p.men.end(), [](const Member& m) { return m.foe == Foe::Count && !m.away; });
	if (!people)
	{
		p.duty = Duty::Gone;
		// A hunter has his own price, and what goes on four feet or none carries nothing.
		if (!GetBand(p.band).beasts && p.band != Band::Hunter) { Scattered(static_cast<int>(std::count_if(p.men.begin(), p.men.end(), [](const Member& m) { return m.foe != Foe::Count; }))); }
		return;
	}
	p.duty = Duty::Walk; p.told |= kThanks;
	for (Passer& q : passers) { if (q.party == static_cast<int>(i)) { q.mood = Passer::Mood::Stand; q.t = 0.f; } }
	if (p.band == Band::Traveller)
	{
		for (int k = 1; k <= 3; ++k)
		{
			if (!prog.rescued.insert(TravellerId(p.region, k)).second) { continue; }
			GiveXp(150, "A traveler is safe");
			duel.Thanks(); Gathered(p.region);
			if (book.Has(Ability::Kindling)) { ++duel.hero.heals; Say(NoteKind::Toast, "Kindling", "One healing charge returned."); }
			break;
		}
		static const char* thanks[] = {"I heard them behind me since the bridge. Thank you.", "You are limping less than I am. Go on, I can walk.", "I had nothing left to throw at them."};
		Say(NoteKind::Talk, PasserName(static_cast<int>(i)), thanks[static_cast<size_t>(p.turn) % 3u]);
	}
	else
	{
		prog.wardrobe.silver += 60;
		GiveXp(120, "The caravan is safe");
		Say(NoteKind::Talk, PasserName(static_cast<int>(i)), "Sixty silver, and my prices are low today. For you, at least.");
	}
	wantSave = true;
}

// ---- News travels ----

void Game::Send(size_t i, int man, bool help)
{
	Party& p = roads.parties[i];
	Member& m = p.men[static_cast<size_t>(man)];
	Fighter* f = duel.Find(m.fighter);
	if (!f || !f->Alive() || m.away) { return; }
	const bool beast = GetBand(p.band).beasts || p.band == Band::Traveller || p.band == Band::Wounded;
	Errand e;
	e.party = static_cast<int>(i); e.man = man; e.help = help && !beast; e.pos = f->pos; e.seen = stride.pos; e.fighter = f->id;
	e.pace = beast ? 640.f : m.rider ? 1150.f : help ? 520.f : 430.f;
	e.camp = beast ? -1 : roads.NearestCamp(f->pos, prog.freed);
	if (e.camp >= 0 && !roads.Homeward(p, f->pos, e.camp, e.way)) { e.camp = -1; }
	if (e.camp < 0)
	{
		// Nobody to tell. Along his own way, whichever end is further from her, and out of the story.
		e.way = {f->pos};
		const float s = roads.Nearest(p, f->pos), len = roads.Length(p);
		const float go = Dist2D(roads.Spot(p, s + 2500.f), stride.pos) > Dist2D(roads.Spot(p, s - 2500.f), stride.pos) ? 1.f : -1.f;
		for (float k = 500.f; k < 17000.f; k += 500.f) { const float at = s + go * k; const bool loop = p.trail.empty() && p.lane >= 0 && roads.lanes[static_cast<size_t>(p.lane)].loop; if (!loop && (at < 0.f || at > len)) { break; } e.way.push_back(roads.Spot(p, at)); }
		if (e.way.size() < 2) { e.way.push_back(f->pos + Norm(Flat(f->pos - stride.pos), YawDir(f->yaw)) * 6000.f); }
	}
	// Not straight through her.
	const Vec3 side = YawRight(DirYaw(e.way[1] - e.way[0]));
	for (size_t k = 1; k < e.way.size() && Dist2D(e.way[k], f->pos) < 6000.f; ++k)
	{
		const Vec3 off = Flat(e.way[k] - stride.pos);
		if (Len2D(off) < 900.f) { const Vec3 q = stride.pos + (Len2D(off) > 60.f ? Norm(off) : side) * 900.f; e.way[k] = {q.x, q.y, e.way[k].z}; }
	}
	Traffic::Measure(e.way, e.at);
	m.away = true; p.sent = p.sent || help || beast;
	f->errand = true; f->pace = e.pace; f->goal = e.way[1];
	roads.errands.push_back(e);
	if (e.help) { Say(NoteKind::Toast, m.rider ? "A rider goes for help" : "One of them runs for help", e.camp >= 0 ? "Towards " + world->outposts[static_cast<size_t>(e.camp)].name + "." : ""); Tell(m.rider ? Omen::Hooves : Omen::Voices, f->pos); }
}

void Game::Carry(size_t n, float dt)
{
	Errand& e = roads.errands[n];
	Party& p = roads.parties[static_cast<size_t>(e.party)];
	Member& m = p.men[static_cast<size_t>(e.man)];
	const float d = Dist2D(e.pos, stride.pos);
	if (e.fighter < 0)
	{
		if (d > kFold) { e.shy = false; }
		if (d < kNear) { e.shy = true; }
		if (e.shy || d > kOut - 500.f || e.Left() < 500.f || trial.On() || duel.boss.Active() || (d < kPlain && InSight(e.pos))) { return; }
		Vec3 at = e.pos;
		if (!Firm(at, 32.f)) { return; }
		Fighter& f = *duel.Find(duel.AddFoe(m.foe, at, DirYaw(Traffic::Along(e.way, e.at, e.s + 400.f, e.hint) - at), kParties + e.party, Scale()));
		f.role = m.role; f.pace = e.pace; f.errand = true; f.goal = at; f.aware = true; f.lead = stride.pos;
		if (m.rider) { f.mounted = true; f.height = 265.f; f.radius = 60.f; }
		e.fighter = m.fighter = f.id;
		return;
	}
	Fighter* f = duel.Find(e.fighter);
	if (!f) { e.fighter = -1; m.fighter = -1; e.shy = d < kNear; return; }
	if (!f->Alive())
	{
		m.alive = false; m.away = false;
		Unhorse(*f, false);
		if (e.help) { Say(NoteKind::Toast, "The message is stopped", "Nobody will hear of this."); GiveXp(25, ""); }
		quiet = std::max(quiet, 120.f);
		cleared.push_back({f->pos, static_cast<float>(prog.seconds)});
		e.camp = -2;                         // marks it as finished
		return;
	}
	e.pos = f->pos; f->home = f->pos;
	const float gap = Dist2D(f->pos, Traffic::Along(e.way, e.at, e.s, e.hint));
	if (gap < (f->mounted ? 700.f : 420.f)) { e.s = std::min(e.s + e.pace * 1.4f * dt, e.at.back()); }
	else if (gap > 2500.f)
	{
		size_t best = 0;
		for (size_t k = 1; k < e.way.size(); ++k) { if (Dist2D(e.way[k], f->pos) < Dist2D(e.way[best], f->pos)) { best = k; } }
		e.s = e.at[best];
	}
	f->goal = Traffic::Along(e.way, e.at, e.s, e.hint);
	// A blow stops him. As soon as she gives him room he runs again.
	if (!f->errand && f->act == Act::Free && d > 520.f) { f->errand = true; f->pace = e.pace; }
	if (e.Left() < 250.f && Dist2D(f->pos, e.way.back()) < 400.f)
	{
		const size_t c = static_cast<size_t>(std::max(e.camp, 0));
		if (e.camp >= 0 && posts[c].out && !prog.freed.count(world->outposts[c].id))
		{
			f->encounter = kCamps + e.camp; f->errand = false; f->pace = 0.f; f->keep = true; f->beat = {f->pos}; f->faces = f->yaw; f->aware = false; f->doubt = 0.6f; f->mind = Mind::Search; f->mindT = 0.f; f->goal = f->pos;
			Unhorse(*f, false);
		}
		else { duel.Remove(f->id); }
		e.fighter = m.fighter = -1; e.s = e.at.back();
		return;
	}
	if (d > kOut + 1300.f) { duel.Remove(f->id); e.fighter = m.fighter = -1; }
}

/** The news has arrived. */
void Game::Warned(const Errand& e)
{
	if (e.camp < 0) { return; }
	const size_t c = static_cast<size_t>(e.camp);
	const Outpost& o = world->outposts[c];
	if (prog.freed.count(o.id)) { return; }
	roads.alert[c] = kAlert;
	Tell(Omen::Horn, o.pos);
	if (posts[c].out) { duel.Warn(kCamps + e.camp, e.seen, 0.62f); }
	const bool sent = e.help && Dist2D(o.pos, e.seen) < kAnswer && roads.Relieve(e.camp, e.seen);
	Say(NoteKind::Toast, o.name + (sent ? " sends men" : " stands to arms"), sent ? "They look for you where you were seen." : "They were told about you.");
}

// ---- People who mean no harm ----

bool Game::Tread(Vec3& pos, float& yaw, Vec3& vel, const Vec3& goal, float speed, float turn, float width, float dt) const
{
	const Vec3 to = Flat(goal - pos);
	const float d = Len2D(to);
	vel = {};
	if (d < 12.f || dt <= 0.f) { return true; }
	const float want = DirYaw(to);
	yaw = Wrap180(yaw + Clamp(Wrap180(want - yaw), -turn * dt, turn * dt));
	if (std::fabs(Wrap180(want - yaw)) > 80.f) { return true; }
	const bool close = Dist2D(pos, stride.pos) < 7000.f;
	for (const float side : {0.f, 38.f, -38.f, 78.f, -78.f})
	{
		Vec3 q = pos + YawDir(yaw + side) * std::min(speed * dt, d);
		const float z = probe->Ground(q + Vec3(0.f, 0.f, 80.f), 320.f);
		if (z < -1e8f || std::fabs(z - pos.z) > 60.f || (close && !probe->Free({q.x, q.y, z + 48.f}, width, 110.f))) { continue; }
		q.z = z; vel = (q - pos) * (1.f / dt); pos = q;
		return true;
	}
	return false;
}

std::string Game::PasserName(int party) const
{
	const Party& p = roads.parties[static_cast<size_t>(party)];
	if (p.band == Band::Merchant || p.band == Band::Caravan) { return kSellers[static_cast<size_t>(Hash2(party, p.turn, 21u) * 5.99f)]; }
	if (p.band == Band::Wounded) { return Scouts(p) ? "Wounded scout" : "Wounded traveler"; }
	return p.band == Band::Traveller ? "Traveller" : "Farmer";
}

void Game::Passing(size_t i, float dt)
{
	Party& p = roads.parties[i];
	if (p.band == Band::Wounded) { Limp(i, dt); return; }
	const BandDef& d = GetBand(p.band);
	int foes = 0, n = 0;
	for (const Member& m : p.men) { foes += m.foe != Foe::Count && m.alive && !m.away ? 1 : 0; }
	const bool talks = barter == static_cast<int>(i), pour = sky.Heavy() && p.band == Band::Walkers;
	const Vec3 me = stride.pos;
	Vec3 front, roof;
	bool led = false, under = false;
	for (Passer& q : passers)
	{
		if (q.party != static_cast<int>(i)) { continue; }
		q.t += dt;
		const float near = Dist2D(q.pos, me);
		// A fight in front of them stops everybody, and then they wait until it has been quiet for a while.
		if (duel.InFight() && near < 2600.f && q.mood != Passer::Mood::Flee && !Steady(kParties + q.party)) { q.mood = Passer::Mood::Cower; q.t = 0.f; }
		if (q.mood == Passer::Mood::Cower && q.t > 5.f && foes == 0) { q.mood = Passer::Mood::Go; }
		if (q.mood == Passer::Mood::Stand && !talks && q.t > 6.f) { q.mood = Passer::Mood::Go; }
		if (talks && q.mood == Passer::Mood::Go) { q.mood = Passer::Mood::Stand; }
		if (talks) { q.t = 0.f; }
		const float s = static_cast<float>(n++);
		q.vel = {};
		switch (q.mood)
		{
		case Passer::Mood::Go:
		{
			Vec3 dir;
			Vec3 goal = roads.Spot(p, p.at - static_cast<float>(p.way) * s * 170.f, &dir) + Vec3(-dir.y, dir.x, 0.f) * (s > 0.f ? (n % 2 ? Berth(p) : -Berth(p)) : 0.f);
			// Out of the way of a horse, but not off the road for a walker.
			const Vec3 off = Flat(q.pos - me);
			if (Riding() && near < 900.f && Dot(off, Flat(stride.vel)) > 0.f && Len2D(stride.vel) > 150.f) { const Vec3 r = YawRight(DirYaw(stride.vel)); goal = q.pos + r * (Dot(off, r) >= 0.f ? 220.f : -220.f); }
			else if (near < 150.f) { goal = q.pos; }
			// Farmers wait out a downpour if there is a dry place beside the road, and hurry on if there is none.
			if (!pour && sky.rain < Sky::kHeavy - 0.15f) { q.sought = q.dry = false; }
			if (pour && !q.dry && !under && (!q.sought || Dist2D(q.pos, q.roof) > 900.f)) { q.sought = true; q.dry = DryPlace(q.pos, q.roof); if (!q.dry) { q.roof = q.pos; } }
			if (q.dry) { goal = q.roof; if (!under) { under = true; roof = q.roof; } }
			else if (under) { goal = roof + YawDir(90.f * s) * 75.f; }
			Tread(q.pos, q.yaw, q.vel, goal, d.pace * (pour ? 1.45f : 1.f) * Clamp(Dist2D(goal, q.pos) / 170.f, 0.f, 1.6f), 220.f, 30.f, dt);
			if (s == 0.f) { front = q.pos; led = !under; }
			break;
		}
		case Passer::Mood::Stand: q.yaw = Wrap180(q.yaw + Clamp(Wrap180(DirYaw(me - q.pos) - q.yaw), -200.f * dt, 200.f * dt)); break;
		case Passer::Mood::Flee: Tread(q.pos, q.yaw, q.vel, q.pos + Norm(Flat(q.pos - me), YawDir(q.yaw)) * 800.f, 430.f, 300.f, 30.f, dt); break;
		default: break;
		}
	}
	if (led && foes == 0 && p.duty == Duty::Walk && Dist2D(front, roads.Spot(p, p.at)) < 260.f) { roads.Step(p, dt); }
}

void Game::Wheels(float dt)
{
	for (size_t k = 0; k < carts.size();)
	{
		Cart& c = carts[k];
		c.t += dt;
		const float d = Dist2D(c.pos, stride.pos);
		if (c.kind == Cart::Kind::Loose)
		{
			const Vec3 away = c.pos + Norm(Flat(c.pos - stride.pos), YawDir(c.yaw)) * 1500.f;
			Tread(c.pos, c.yaw, c.vel, away, c.t < 9.f ? 950.f : 260.f, 160.f, 55.f, dt);
			if (d > 11000.f || (c.t > 12.f && d > 3500.f && !InSight(c.pos)) || c.t > 60.f) { carts.erase(carts.begin() + static_cast<std::ptrdiff_t>(k)); continue; }
			++k;
			continue;
		}
		const Party& p = roads.parties[static_cast<size_t>(c.party)];
		bool calm = p.duty == Duty::Walk && p.wait <= 0.f && !c.empty && barter != c.party && p.Alive(false) > 0;
		for (const Member& m : p.men) { if (const Fighter* f = duel.Find(m.fighter)) { calm = calm && (!f->Alive() || (!f->aware && f->mind == Mind::Calm)); } }
		c.vel = {};
		if (calm && c.kind != Cart::Kind::Broken)
		{
			Vec3 dir;
			// The first man is a little behind the point that leads him, now more and now less.
			Vec3 first = roads.Spot(p, p.at);
			const Vec3 point = first;
			bool found = false;
			for (const Member& m : p.men) { const Fighter* f = m.away ? nullptr : duel.Find(m.fighter); if (f && f->Alive() && !found) { found = true; first = f->pos; } }
			for (const Passer& w : passers) { if (w.party == c.party && !found) { found = true; first = w.pos; } }
			Vec3 to = roads.Spot(p, p.at - static_cast<float>(p.way) * ((c.kind == Cart::Kind::Pack ? kLed : kLag) + std::min(Dist2D(first, point), 500.f)), &dir);
			const Vec3 step = Flat(to - c.pos);
			const float go = std::min(Len2D(step), 210.f * dt);
			Vec3 q = c.pos + Norm(step) * go;
			const float z = probe->Ground(q + Vec3(0.f, 0.f, 90.f), 400.f);
			if (z > -1e8f && go > 0.01f) { q.z = Damp(c.pos.z, z, 9.f, dt); c.vel = (q - c.pos) * (1.f / std::max(dt, 0.001f)); c.pos = q; c.yaw = Wrap180(c.yaw + Clamp(Wrap180(DirYaw(dir * static_cast<float>(p.way)) - c.yaw), -70.f * dt, 70.f * dt)); }
		}
		// Solid enough to walk round.
		const Vec3 o = Flat(stride.pos - c.pos), a = YawDir(c.yaw), r = YawRight(c.yaw);
		const float x = Dot(o, a), y = Dot(o, r), nose = c.kind == Cart::Kind::Broken ? 130.f : c.kind == Cart::Kind::Pack ? 90.f : 360.f, tail = c.kind == Cart::Kind::Pack ? 60.f : 130.f;
		const float dx = std::max({x - nose, -tail - x, 0.f}), gap = std::sqrt(dx * dx + y * y);
		if (gap < 95.f && std::fabs(stride.pos.z - c.pos.z) < 170.f && !duel.hero.warping) { brush += Norm(r * y + a * (x > 0.f ? dx : -dx), r) * std::min((95.f - gap) * 14.f, 560.f); }
		++k;
	}
}

// ---- Signs of what is coming ----

void Game::Omens(float dt)
{
	for (Herald& s : signs) { s.t += dt; }
	signs.erase(std::remove_if(signs.begin(), signs.end(), [](const Herald& s) { return s.t > 6.f; }), signs.end());
	for (Hearsay& h : hearsay) { h.left -= dt; }
	hearsay.erase(std::remove_if(hearsay.begin(), hearsay.end(), [](const Hearsay& h) { return h.left <= 0.f; }), hearsay.end());
	glims.clear(); HavenGlow();
	const bool dark = sky.Dark(), look = (omenT -= dt) <= 0.f;
	if (look) { omenT = 0.25f; }
	const auto Once = [](Party& p, int bit) { const uint32_t b = 1u << bit; if (p.told & b) { return false; } p.told |= b; return true; };
	for (size_t i = 0; i < roads.parties.size(); ++i)
	{
		Party& p = roads.parties[i];
		if (!p.on || p.duty == Duty::Gone || p.Alive(false) == 0) { continue; }
		const BandDef& b = GetBand(p.band);
		Vec3 at = p.pos;
		if (p.out) { for (const Member& m : p.men) { if (const Fighter* f = duel.Find(m.fighter)) { if (f->Alive()) { at = f->pos; break; } } } }
		const float d = Dist2D(at, stride.pos);
		if (dark && b.light && d < 30000.f && !p.shy) { glims.push_back(at + Vec3(0.f, 0.f, 120.f)); }
		if (!look) { continue; }
		const bool closing = d < p.gap - 4.f;
		p.gap = d;
		if (d > 30000.f) { p.told &= kThanks; continue; }
		// Nothing is announced that is not going to come.
		if (!p.out && (p.shy || (b.foes && (quiet > 0.f || (CalmRide() && p.band != Band::Relief) || roads.InRest(at))))) { continue; }
		if (p.alarm > 0.f || !closing || d < 4500.f) { continue; }
		switch (p.band)
		{
		case Band::Courier: if (d < 25000.f && p.wait <= 0.f) { if (Once(p, 0)) { Tell(Omen::Hooves, at); } else if (static_cast<int>(clock * 0.55) != static_cast<int>((clock - 0.25) * 0.55)) { Tell(Omen::Hooves, at); } } break;
		case Band::Patrol: case Band::Escort: case Band::Guns: case Band::Relief: case Band::Merchant: if ((d < 19000.f && Once(p, 0)) || (d < 9000.f && Once(p, 1))) { Tell(Omen::Bell, at); } break;
		case Band::Scouts: case Band::Archers: case Band::Ambush: case Band::Hunter: if (d < 13500.f && Once(p, 0)) { Tell(Omen::Birds, at); } break;
		case Band::Pack: if (d < 20000.f && Once(p, 0)) { Tell(Omen::Howl, at); } break;
		case Band::Wisps: if (d < 13000.f && Once(p, 0)) { Tell(Omen::Voices, at); } break;
		default: break;
		}
		if (dark && b.light && d < 22000.f && !(p.told & 4u) && InSight(at)) { p.told |= 4u; Tell(Omen::Lantern, at); }
	}
}

/** Whoever passes a crossing on a horse, or walks one before a cart, leaves prints there that Hoofprint can read. */
void Game::Riders()
{
	const auto Pass = [this](const Vec3& at, const Vec3& dir) { for (const Crossroad& c : crossings) { if (Dist2D(c.pos, at) < 900.f) { Rode(c.pos + dir * 300.f, dir); } } };
	Vec3 dir;
	for (const Party& p : roads.parties)
	{
		if (!p.on || p.led || p.duty == Duty::Gone || p.duty == Duty::Halt || p.wait > 0.f || p.Alive(false) == 0) { continue; }
		if (!Wheeled(p) && std::none_of(p.men.begin(), p.men.end(), [](const Member& m) { return m.rider && m.alive && !m.away; })) { continue; }
		const Vec3 at = roads.Spot(p, p.at, &dir);
		Pass(at, dir * static_cast<float>(p.way));
	}
	for (const Errand& e : roads.errands)
	{
		const Party& p = roads.parties[static_cast<size_t>(e.party)];
		if (static_cast<size_t>(e.man) >= p.men.size() || !p.men[static_cast<size_t>(e.man)].rider) { continue; }
		size_t hint = e.hint;
		Traffic::Along(e.way, e.at, e.s, hint, &dir);
		Pass(e.pos, dir);
	}
}

void Game::Prints(float dt)
{
	washT -= dt;
	if (washT <= 0.f) { washT = 5.f; washed.push_back(sky.wash); if (washed.size() > 62) { washed.erase(washed.begin()); } }
	// Her own, where the ground is soft.
	const bool hoof = Riding();
	if (stride.grounded && (trace.empty() || Dist2D(trace.back().pos, stride.pos) > (hoof ? 230.f : 120.f)) && Soft(stride.pos)) { trace.push_back({stride.pos, stride.yaw, sky.wash, hoof}); if (trace.size() > 170) { trace.erase(trace.begin()); } }
	while (!trace.empty() && sky.wash - trace.front().wash > kKeeps) { trace.erase(trace.begin()); }
	if ((printT -= dt) > 0.f) { return; }
	printT = 0.8f;
	tracks.clear();
	Riders();
	const float eye = 3500.f * book.Mul(Stat::TrailSight);
	const auto Put = [this, eye](const Vec3& at, float yaw, float wear, int kind) { if (tracks.size() < 150 && wear < 1.f && Dist2D(at, stride.pos) < eye) { tracks.push_back({at, yaw, wear, kind}); } };
	int step = 0;
	for (const Trace& t : trace) { const float s = ++step % 2 ? 13.f : -13.f; Put(t.pos + YawRight(t.yaw) * s, t.yaw, static_cast<float>((sky.wash - t.wash) / kKeeps), t.hoof ? 1 : 0); }
	for (Party& p : roads.parties)
	{
		if (!p.on || p.duty == Duty::Gone || p.duty == Duty::Halt || p.Alive(false) == 0) { continue; }
		const float pace = GetBand(p.band).pace, reach = std::min(pace * 200.f, 26000.f);
		if (Dist2D(p.pos, stride.pos) > reach + eye) { continue; }
		const bool loop = p.trail.empty() && p.lane >= 0 && roads.lanes[static_cast<size_t>(p.lane)].loop;
		const int kind = p.band == Band::Courier ? 1 : p.band == Band::Pack || (p.band == Band::Hunter && p.men[0].foe == Foe::Hound) ? 2 : 0;
		if (p.band == Band::Wisps) { continue; }     // they weigh nothing
		float fresh = 1.f;
		for (float s = 300.f; s < reach; s += kind == 1 ? 260.f : 175.f)
		{
			const float at = p.at - static_cast<float>(p.way) * s;
			if (!loop && (at < 0.f || at > roads.Length(p))) { break; }
			Vec3 dir;
			Vec3 q = roads.Spot(p, at, &dir);
			if (Dist2D(q, stride.pos) > eye - 100.f || !Soft(q)) { continue; }
			const size_t back = static_cast<size_t>(s / pace / 5.f);
			const double then = back < washed.size() ? washed[washed.size() - 1 - back] : sky.wash - static_cast<double>(s / pace);
			const float wear = static_cast<float>((sky.wash - then) / kKeeps);
			const float yaw = DirYaw(dir * static_cast<float>(p.way)), off = 55.f * std::sin(s * 0.7f);
			q += YawRight(yaw) * off;
			Put(q, yaw, wear, kind);
			if (p.band == Band::Escort || p.band == Band::Caravan) { Put(q + YawRight(yaw) * (72.f - off), yaw, wear, 3); Put(q - YawRight(yaw) * (72.f + off), yaw, wear, 3); }
			if (Dist2D(q, stride.pos) < 1100.f) { fresh = std::min(fresh, wear); }
		}
		if (fresh < 0.5f && GetBand(p.band).foes && !(p.told & 8u) && Dist2D(p.pos, stride.pos) > 4500.f && !duel.InFight()) { p.told |= 8u; Tell(Omen::Tracks, p.pos); }
	}
}

// ---- Words ----

/** One mark for each thing she was told about. The newest word on it counts. */
void Game::Mark(const Vec3& at, float seconds, const std::string& what, int party)
{
	hearsay.erase(std::remove_if(hearsay.begin(), hearsay.end(), [&](const Hearsay& h) { return h.party == party && h.what == what; }), hearsay.end());
	hearsay.push_back({at, seconds, what, party});
}

/** One true thing about the road, and a mark on the map. */
void Game::News(const Stall& s)
{
	const int turn = s.party >= 0 ? roads.parties[static_cast<size_t>(s.party)].turn : prog.night;
	const Party* best = nullptr;
	float low = 90000.f;
	for (const Party& p : roads.parties)
	{
		const float d = Dist2D(p.pos, stride.pos);
		if (!p.on || p.duty == Duty::Gone || p.out || !GetBand(p.band).foes || p.band == Band::Hunter || p.band == Band::Wisps || d > low || p.Alive(true) == 0) { continue; }
		low = d; best = &p;
	}
	const Traffic::Clue* clue = nullptr;
	for (const Traffic::Clue& c : roads.clues) { if (c.region == s.region && c.kind == 0 && ClueShown(c)) { clue = &c; } }
	if (clue && Hash2(s.Key(), turn, 9u) < 0.45f)
	{
		Mark(clue->pos, 300.f, std::string("Sign of ") + HunterName(s.region));
		Say(NoteKind::Talk, s.who, std::string("Somebody nailed up a warning about ") + HunterName(s.region) + ". Off to the " + Heading(clue->pos - stride.pos) + ". I marked it for you.");
		return;
	}
	if (best)
	{
		Mark(best->pos, 180.f, GetBand(best->band).name, static_cast<int>(best - roads.parties.data()));
		char b[160];
		std::snprintf(b, sizeof(b), "I saw %s to the %s, %d of them, not long ago.", GetBand(best->band).name, Heading(best->pos - stride.pos), best->Alive(true));
		Say(NoteKind::Talk, s.who, b);
		return;
	}
	Say(NoteKind::Talk, s.who, "Nothing on the road but mud. I will take that.");
}

/** The same words for whoever sells, wherever he stands. */
std::string Game::Greeting(const Stall& s) const
{
	std::string who = s.who;
	const size_t gap = who.rfind(' ');
	// "Potter Hana" is a name. "Rope seller" is a trade.
	const bool named = gap != std::string::npos && gap + 1 < who.size() && std::isupper(static_cast<unsigned char>(who[gap + 1]));
	if (!named && !who.empty()) { who = "the " + who; who[4] = static_cast<char>(std::tolower(static_cast<unsigned char>(who[4]))); }
	return (Sells(s) ? "Trade with " : "Speak with ") + who;
}

/** How near the thing is that the road offers. Below zero: nothing else counts now. */
void Game::RoadPrompt(float& best)
{
	for (const Passer& q : passers)
	{
		const float d = Dist2D(q.pos, stride.pos);
		if (d > 260.f || d >= best || std::fabs(q.pos.z - stride.pos.z) > 200.f || q.mood == Passer::Mood::Flee || q.mood == Passer::Mood::Cower || roads.parties[static_cast<size_t>(q.party)].band == Band::Wounded) { continue; }
		best = d; prompt = {Verb::Hail, q.party, Greeting(StallOf(q.party))};
	}
	for (size_t i = 0; i < carts.size(); ++i)
	{
		const Cart& c = carts[i];
		const float d = Dist2D(c.pos, stride.pos);
		if (Riding() || c.empty || c.kind == Cart::Kind::Loose || c.kind == Cart::Kind::Pack || d > 300.f || d >= best || std::fabs(c.pos.z - stride.pos.z) > 200.f) { continue; }
		const Party& p = roads.parties[static_cast<size_t>(c.party)];
		if (!GetBand(p.band).foes || p.Alive(true) > 0) { continue; }
		best = d; prompt = {Verb::Loot, c.id, "Search the cart"};
	}
	for (size_t i = 0; i < roads.clues.size(); ++i)
	{
		const Traffic::Clue& c = roads.clues[i];
		const float d = Dist2D(c.pos, stride.pos);
		if (d > 230.f || d >= best || !ClueShown(c)) { continue; }
		best = d; prompt = {Verb::Study, static_cast<int>(i), c.kind == 0 ? "Read the warning" : c.kind == 1 ? "Look at the marks" : "Look at the tracks"};
	}
}

bool Game::RoadUse()
{
	if (prompt.verb == Verb::Hail)
	{
		if (barter >= 0) { LeaveStall(); return true; }
		barter = prompt.thing;
		if (const Stall s = StallHere(); s.Open()) { atTrader = s.id; }
		const Party& p = roads.parties[static_cast<size_t>(barter)];
		static const char* sell[] = {"Everything on it is mine. Most of it was always mine.", "Look with your eyes. Then with your purse.", "You walk where I would not ride. What do you need?"};
		static const char* walk[] = {"We walk before the rain does.", "If you came by the road, tell us about it. If not, so much the better.", "The field does not care who holds the bridge."};
		const size_t n = static_cast<size_t>(Hash2(barter, p.turn, 14u) * 2.99f);
		Say(NoteKind::Talk, PasserName(barter), p.band == Band::Merchant || p.band == Band::Caravan ? sell[n] : p.band == Band::Traveller ? "Home is over there. I keep looking back." : walk[n]);
		return true;
	}
	if (prompt.verb == Verb::Loot)
	{
		for (Cart& c : carts)
		{
			if (c.id != prompt.thing || c.empty) { continue; }
			c.empty = true;
			const Party& p = roads.parties[static_cast<size_t>(c.party)];
			const int silver = 50 + static_cast<int>(60.f * Hash2(c.party, p.turn, 51u)), scrap = SalvageYield(3 + static_cast<int>(3.f * Hash2(c.party, p.turn, 52u)));
			const bool bar = Hash2(c.party, p.turn, 53u) < 0.3f;
			prog.wardrobe.silver += silver; prog.wardrobe.salvage += scrap; prog.wardrobe.ingots += bar ? 1 : 0;
			char b[96];
			std::snprintf(b, sizeof(b), "%d silver, %d salvage%s.", silver, scrap, bar ? ", an ingot" : "");
			Say(NoteKind::Reward, "The cart", b);
			events.push_back({Ev::Reveal, c.pos + Vec3(0.f, 0.f, 90.f), {}, 0, 0, 0.f, ""});
			wantSave = true;
		}
		return true;
	}
	if (prompt.verb == Verb::Study)
	{
		const Traffic::Clue& c = roads.clues[static_cast<size_t>(prompt.thing)];
		const Named& n = kNamed[static_cast<size_t>(c.region) % kNames];
		prog.hunted.insert(c.id);
		Say(NoteKind::Talk, c.kind == 0 ? "A warning" : n.name, c.kind == 0 ? n.note : c.kind == 1 ? n.marks : n.tracks);
		GiveXp(30, "");
		// Each sign points at the next one, and the last one at the hunter.
		Vec3 next;
		for (const Party& p : roads.parties) { if (p.band == Band::Hunter && p.region == c.region) { next = p.pos; } }
		for (const Traffic::Clue& o : roads.clues) { if (o.region == c.region && o.kind == c.kind + 1) { next = o.pos; } }
		Mark(next, 900.f, n.name, -2 - prompt.thing);
		wantSave = true;
		return true;
	}
	return false;
}

// ---- Every frame ----

void Game::Travellers(float dt, const Pad& pad)
{
	if (!roaming) { if (!passers.empty() || !carts.empty() || std::any_of(roads.parties.begin(), roads.parties.end(), [](const Party& p) { return p.out; })) { FoldRoads(true); } tracks.clear(); glims.clear(); return; }
	quiet = std::max(0.f, quiet - dt);
	cleared.erase(std::remove_if(cleared.begin(), cleared.end(), [this](const std::pair<Vec3, float>& c) { return static_cast<float>(prog.seconds) - c.second > 600.f; }), cleared.end());
	for (const Event& e : events)
	{
		if (e.type == Ev::Hit) { if (Fighter* f = duel.Find(e.a)) { if (f->mounted) { Unhorse(*f, true); } } }
		felled += e.type == Ev::Kill ? 1 : 0;
		// A fight that was fought earns a rest. One that she only rode past earns a short one.
		if (e.type == Ev::FightEnd) { quiet = std::max(quiet, felled > 0 ? 120.f : 40.f); felled = 0; }
	}
	// A gun is heard whoever fires it.
	for (size_t i = 0; i < duel.shots.size(); ++i)
	{
		const Shot& s = duel.shots[i];
		if (s.id <= lastShot || s.lure || s.hero) { continue; }
		const Fighter* f = duel.Find(s.from);
		if (!f || f->role != Role::Musket) { continue; }
		events.push_back({Ev::Bang, s.pos, Norm(s.vel), s.from, 0, 1.f, ""});
		Loud(s.pos, 5200.f);
	}
	for (const Shot& s : duel.shots) { lastShot = std::max(lastShot, s.id); }

	if (barter >= 0)
	{
		const Party& p = roads.parties[static_cast<size_t>(barter)];
		float near = 1e9f;
		for (const Passer& q : passers) { if (q.party == barter) { near = std::min(near, Dist2D(q.pos, stride.pos)); } }
		if (!p.out || near > 480.f || duel.InFight()) { LeaveStall(); }
		else if (pad.art >= 0) { Deal(pad.art); }
	}

	roads.Tick(dt);
	const std::vector<Errand> here_ = roads.arrived;
	for (const Errand& e : here_) { Warned(e); }
	const bool look = (showT -= dt) <= 0.f;
	if (look) { showT = 0.1f; }
	for (size_t i = 0; i < roads.parties.size(); ++i)
	{
		Party& p = roads.parties[i];
		if (p.out) { March(i, dt); if (p.out && std::any_of(p.men.begin(), p.men.end(), [](const Member& m) { return m.foe == Foe::Count; })) { Passing(i, dt); } continue; }
		if (!p.on || p.duty == Duty::Gone) { continue; }
		const float d = Dist2D(p.pos, stride.pos);
		if (d > kFold) { p.shy = false; continue; }
		if (d < kNear) { p.shy = true; }
	}
	bool done = !here_.empty();
	for (size_t i = 0; i < roads.errands.size();) { Carry(i, dt); if (roads.errands[i].camp == -2) { roads.errands.erase(roads.errands.begin() + static_cast<std::ptrdiff_t>(i)); done = true; } else { ++i; } }
	// A night may have begun while he was on his way.
	if (done) { DealRoads(false); }
	// Newcomers last: a group that was beaten or a messenger who was stopped a moment ago has earned its rest by now.
	for (size_t i = 0; look && i < roads.parties.size(); ++i)
	{
		Party& p = roads.parties[i];
		const float d = Dist2D(p.pos, stride.pos);
		if (p.out || !p.on || p.duty == Duty::Gone || p.shy || d > kOut || p.Alive(false) == 0) { continue; }
		const bool foes = GetBand(p.band).foes || (p.duty == Duty::Halt && p.Alive(true) > 0);
		if (MayShow(p, p.pos, foes)) { Show(i); }
		else if (foes) { p.held = 0.3f; }
	}
	Wheels(dt);
	Omens(dt);
	Prints(dt);
	// A warned garrison never quite settles.
	for (size_t i = 0; i < roads.alert.size(); ++i)
	{
		if (roads.alert[i] <= 0.f || !posts[i].out) { continue; }
		for (Fighter& f : duel.foes) { if (f.encounter == kCamps + static_cast<int>(i) && f.Alive() && !f.aware) { f.doubt = std::max(f.doubt, 0.3f); } }
	}
}
} // namespace ab
