#include "ab/Game.h"
#include <cstdio>

// Somebody hurt on the road with dogs round him, and the way from there to a shrine, a free outpost or a light that Ren
// has hung. It happens in every region, every second night, and losing him costs nothing but the evening.
namespace ab
{
namespace
{
constexpr float kLimp = 185.f;               // alone. On somebody's arm he walks as fast as they do
constexpr float kCrowd = 0.45f;              // the share of it that is left between people who do not make room
constexpr float kBreak = 26.f, kSits = 5.f;  // seconds until he has to stand for a moment, and for how long
constexpr float kTooFar = 2600.f;            // he waits when Ren is further away than this
constexpr float kDoor = 380.f;
constexpr int kPurse = 40;
const char* kPoint[] = {"north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west"};
const char* Towards(const Vec3& d) { return kPoint[static_cast<int>(std::floor((Wrap180(DirYaw(d)) + 360.f + 22.5f) / 45.f)) % 8]; }
} // namespace

bool Game::Steady(int id) const { const Ward* w = WardOf(id); return w && w->steady > 0.f; }
/** Sent behind something, on the ground, or jumping out of the way: for now he does not go where he wanted to. */
bool Game::Kept(int id) const { const Ward* w = WardOf(id); return w && (w->covered || w->down > 0.f || w->hop > 0.f); }
/** Half of them were looking for somebody, and know the land. */
bool Game::Scouts(const Party& p) const { return p.band == Band::Wounded && Hash2(static_cast<int>(p.region) * 17 + 3, p.turn, 77u) < 0.5f; }
/** Somebody hurt whose hunters are gone, and who is on his way. */
bool Game::Limps(int party) const
{
	const Party& p = roads.parties[static_cast<size_t>(party)];
	return p.band == Band::Wounded && p.duty == Duty::Halt && p.out && Owes(party);
}

bool Game::Hung(const Traffic::Haven& h) const { return prog.facts.count(h.id) > 0; }
int Game::Guests(const Traffic::Haven& h) const { int n = 0; while (n < 3 && prog.facts.count(h.id + "-" + std::to_string(n + 1))) { ++n; } return n; }

std::vector<Refuge> Game::Refuges() const
{
	std::vector<Refuge> out;
	for (const Thing& t : world->things) { if (t.kind == ThingKind::Shrine) { out.push_back({t.name, t.pos + YawDir(t.yaw) * 260.f, -1}); } }
	for (const Outpost& o : world->outposts) { if (prog.freed.count(o.id)) { out.push_back({o.name, o.stand + YawDir(o.standYaw) * 260.f, -1}); } }
	for (size_t i = 0; i < roads.havens.size(); ++i) { const Traffic::Haven& h = roads.havens[i]; if (Hung(h)) { out.push_back({"the light in " + std::string(GetRegion(h.region).name), h.pos + YawDir(h.yaw) * 150.f, static_cast<int>(i)}); } }
	return out;
}

/** The shortest way to safety from where he is. */
Trek& Game::SetOut(int party, const Vec3& from)
{
	Trek* mine = nullptr;
	for (Trek& t : treks) { if (t.party == party) { mine = &t; } }
	if (!mine) { treks.emplace_back(); mine = &treks.back(); mine->party = party; }
	Trek& t = *mine;
	t.way.clear(); t.at.clear(); t.s = 0.f; t.hint = 0; t.stuck = 0.f;
	std::vector<Refuge> all = Refuges();
	std::sort(all.begin(), all.end(), [&from](const Refuge& a, const Refuge& b) { return Dist2D(a.pos, from) < Dist2D(b.pos, from); });
	float low = 1e9f;
	std::vector<Vec3> way;
	for (size_t i = 0; i < all.size() && i < 5; ++i)
	{
		if (Dist2D(all[i].pos, from) > low) { break; }
		const float l = roads.WayOver(from, all[i].pos, way);
		if (l > 0.f && l < low) { low = l; t.way = way; t.to = all[i].name; }
	}
	if (t.way.empty()) { t.way = {from, from + YawDir(0.f) * 1.f}; if (!all.empty()) { t.way.back() = all[0].pos; t.to = all[0].name; } }
	Traffic::Measure(t.way, t.at);
	return t;
}

/** The last of his hunters is gone. */
void Game::Freed(size_t i)
{
	Party& p = roads.parties[i];
	quiet = std::max(quiet, 150.f);
	cleared.push_back({p.pos, static_cast<float>(prog.seconds)});
	Befriend(static_cast<int>(i));
	Vec3 at = p.pos;
	for (const Passer& q : passers) { if (q.party == static_cast<int>(i)) { at = q.pos; } }
	const Trek& t = SetOut(static_cast<int>(i), at);
	static const char* words[] = {"They bit through the boot. I can walk, if nobody hurries me.", "You came. I had stopped calling.", "I hid my leg from them, and then they smelled it."};
	Say(NoteKind::Talk, PasserName(static_cast<int>(i)), std::string(words[static_cast<size_t>(p.turn) % 3u]) + " Is it far to " + t.to + "?");
	Say(NoteKind::Hint, "Stay with " + WardName(kParties + static_cast<int>(i)), t.to + " is " + std::to_string(static_cast<int>(t.at.back() / kM / 10.f + 0.5f) * 10) + " m from here. Any shrine, free outpost or hanging light will do.");
	Mark(t.way.back(), 600.f, t.to, static_cast<int>(i));
	wantSave = true;
}

/** He is where nobody will look for him. */
void Game::Reached(size_t i, const Refuge& r)
{
	Party& p = roads.parties[i];
	const int id = kParties + static_cast<int>(i);
	const std::string who = PasserName(static_cast<int>(i));
	p.duty = Duty::Gone;
	if (onArm == static_cast<int>(i)) { onArm = -1; }
	treks.erase(std::remove_if(treks.begin(), treks.end(), [i](const Trek& t) { return t.party == static_cast<int>(i); }), treks.end());
	hearsay.erase(std::remove_if(hearsay.begin(), hearsay.end(), [i](const Hearsay& h) { return h.party == static_cast<int>(i); }), hearsay.end());
	duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [id](const Ally& a) { return a.id == id; }), duel.allies.end());
	for (Passer& q : passers) { if (q.party == static_cast<int>(i)) { q.mood = Passer::Mood::Stand; q.t = 0.f; q.vel = {}; } }
	prog.wardrobe.silver += kPurse;
	GiveXp(100, ("Safe at " + r.name).c_str());
	Say(NoteKind::Toast, std::to_string(kPurse) + " silver", "It was all there was in that pocket.");
	events.push_back({Ev::HealDone, stride.pos, {}, duel.hero.heals, 2, 0.f, ""});
	duel.Thanks();
	if (book.Has(Ability::Kindling)) { ++duel.hero.heals; Say(NoteKind::Toast, "Kindling", "One healing charge returned."); }
	std::string word = "Here they will not come. Go on, I can sit by myself.";
	if (Scouts(p))
	{
		// Somebody who knows the land, and a question that only one who has learned it asks.
		word = "I walked this country for three years. Ask me about it some day.";
		if (book.Has(Ability::Relief)) { word = Directions(); }
	}
	Say(NoteKind::Talk, who, word);
	if (r.haven >= 0) { Gathered(roads.havens[static_cast<size_t>(r.haven)].region); }
	wantSave = true;
}

/** Relief: the nearest shrine where Ren has not rested yet, put on his map for good. */
std::string Game::Directions()
{
	const Thing* best = nullptr;
	for (const Thing& t : world->things)
	{
		if (t.kind != ThingKind::Shrine || prog.shrines.count(t.id) || prog.facts.count("told-" + t.id)) { continue; }
		if (!best || Dist2D(t.pos, stride.pos) < Dist2D(best->pos, stride.pos)) { best = &t; }
	}
	if (!best) { prog.wardrobe.silver += 20; return "There is no shrine left that I could show you. Take twenty more, then."; }
	quests.Learn("told-" + best->id);
	Mark(best->pos, 900.f, best->name, -1);
	return best->name + ", " + Towards(best->pos - stride.pos) + " of here. You can rest there. I have drawn it on your map.";
}
void Game::ToldOf(std::vector<Vec3>& eyes) const
{
	for (const std::string& f : prog.facts) { if (f.compare(0, 5, "told-") == 0) { if (const Thing* t = world->FindThing(f.substr(5))) { eyes.push_back({t->pos.x, t->pos.y, 9000.f}); } } }
}

/** He will not come. Nothing is lost by it that another night does not bring back. */
void Game::Forsake(size_t i, const char* what, const char* why)
{
	Party& p = roads.parties[i];
	const int id = kParties + static_cast<int>(i);
	p.duty = Duty::Gone;
	if (onArm == static_cast<int>(i)) { onArm = -1; }
	treks.erase(std::remove_if(treks.begin(), treks.end(), [i](const Trek& t) { return t.party == static_cast<int>(i); }), treks.end());
	hearsay.erase(std::remove_if(hearsay.begin(), hearsay.end(), [i](const Hearsay& h) { return h.party == static_cast<int>(i); }), hearsay.end());
	duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [id](const Ally& a) { return a.id == id; }), duel.allies.end());
	passers.erase(std::remove_if(passers.begin(), passers.end(), [i](const Passer& q) { return q.party == static_cast<int>(i); }), passers.end());
	Say(NoteKind::Denied, what, why);
	wantSave = true;
}

/** Somebody hurt: among his hunters, on his way, and on Ren's arm. */
void Game::Limp(size_t i, float dt)
{
	Party& p = roads.parties[i];
	const int id = kParties + static_cast<int>(i), me = static_cast<int>(i);
	Passer* him = nullptr;
	for (Passer& q : passers) { if (q.party == me) { him = &q; } }
	if (!him) { return; }
	him->t += dt; him->vel = {};
	if (p.duty == Duty::Gone) { return; }
	Ally* a = const_cast<Ally*>(AllyOf(id));
	if (!a) { duel.allies.push_back({id, him->pos, kHurtLife}); a = &duel.allies.back(); }
	a->hunted = a->limps = true;
	if (!(p.told & 2u))
	{
		p.told |= 2u;
		Say(NoteKind::Toast, "Somebody is calling for help", std::to_string(static_cast<int>(Dist2D(him->pos, stride.pos) / kM / 10.f + 0.5f) * 10) + " m to the " + Towards(him->pos - stride.pos) + ".");
		Mark(him->pos, 240.f, "Somebody hurt", me);
		Tell(Omen::Howl, him->pos);
	}
	p.seen = him->pos;
	if (a->hp <= 0.f)
	{
		him->mood = Passer::Mood::Cower;
		if (onArm == me) { onArm = -1; }
		if (!Fallen(id, dt)) { Forsake(i, "You came too late", "They do not get up again. There will be another voice on another night."); }
		return;
	}
	Ward* w = const_cast<Ward*>(WardOf(id));
	if (!w) { a->pos = him->pos; return; }
	w->scent = 900.f;
	if (Kept(id)) { him->mood = Passer::Mood::Cower; if (onArm == me) { onArm = -1; } return; }
	// They take their time with him as long as nobody comes near enough to spoil it.
	if (Dist2D(him->pos, stride.pos) > 1300.f) { a->soft *= 0.35f; }
	if (!Owes(me)) { him->mood = w->steady > 0.f ? Passer::Mood::Stand : Passer::Mood::Cower; a->pos = him->pos; return; }
	if (w->calm > 3.f) { a->hp = std::min(kHurtLife, a->hp + 3.f * dt); }
	Trek* t = nullptr;
	for (Trek& k : treks) { if (k.party == me) { t = &k; } }
	if (!t) { t = &SetOut(me, him->pos); }
	const float near = Dist2D(him->pos, stride.pos);
	if (w->threat && w->steady <= 0.f) { him->mood = Passer::Mood::Cower; if (onArm == me) { onArm = -1; letGo = 0.5f; } a->pos = him->pos; return; }
	if (t->lost > (near > 11000.f ? 15.f : 80.f)) { Forsake(i, "You left somebody behind", "They have crawled off the road. There will be another voice on another night."); return; }
	const Vec3 before = him->pos;
	if (onArm == me)
	{
		// A step beside him and a little behind, at the pace that Ren sets.
		const Act h = duel.hero.act;
		const Vec3 to = stride.pos + YawRight(stride.yaw) * 64.f - YawDir(stride.yaw) * 14.f;
		him->mood = Passer::Mood::Go; t->rest = t->alone = t->lost = 0.f;
		Tread(him->pos, him->yaw, him->vel, to, Clamp(Dist2D(to, him->pos) * 7.f, 60.f, 620.f), 900.f, 26.f, dt);
		if (near < 120.f) { him->yaw = stride.yaw; }
		t->stuck = near > 260.f ? t->stuck + dt : 0.f;
		if (t->stuck > 1.2f || Riding() || stride.Busy() || !stride.grounded || (h != Act::Free && h != Act::Guard)) { onArm = -1; letGo = 0.6f; SetOut(me, him->pos); }
	}
	else
	{
		him->mood = Passer::Mood::Go;
		if (near > kTooFar) { t->alone += dt; t->lost += dt; if (t->alone - dt <= 9.f && t->alone > 9.f) { Say(NoteKind::Toast, "Somebody is waiting for you", "They will not go on alone."); } }
		else { t->alone = 0.f; }
		t->rest = std::max(0.f, t->rest - dt);
		if (t->rest <= 0.f && near <= kTooFar)
		{
			if ((t->tired += dt) > kBreak) { t->tired = 0.f; t->rest = kSits; }
			if ((t->look -= dt) <= 0.f) { t->look = 0.3f; t->crowd = Crowded(him->pos); }
			const float pace = kLimp * book.Mul(Stat::RescueSpeed) * (t->crowd ? kCrowd : 1.f);
			const Vec3 next = Traffic::Along(t->way, t->at, t->s + 140.f, t->hint);
			if (t->stuck > 5.f)
			{
				// There is no way round that he can find, so for two metres he takes what is there.
				him->pos = Mix(him->pos, next, Clamp01(pace * dt / std::max(Dist2D(him->pos, next), 1.f)));
				const float z = probe->Ground(him->pos + Vec3(0.f, 0.f, 150.f), 900.f); if (z > -1e8f) { him->pos.z = z; }
				if ((t->stuck += dt) > 8.f) { t->stuck = 0.f; }
			}
			else { Tread(him->pos, him->yaw, him->vel, next, pace, 220.f, 30.f, dt); }
			const float was = t->s;
			if (Dist2D(him->pos, Traffic::Along(t->way, t->at, t->s, t->hint)) < 170.f) { t->s = std::min(t->s + pace * 1.3f * dt, t->at.back()); }
			if (t->stuck <= 5.f) { t->stuck = t->s > was && t->s < t->at.back() ? 0.f : t->stuck + dt; }
		}
	}
	t->gone += Dist2D(before, him->pos);
	a->pos = him->pos;
	p.seen = him->pos;
	for (const Refuge& r : Refuges()) { if (Dist2D(r.pos, him->pos) < kDoor && std::fabs(r.pos.z - him->pos.z) < 400.f && !w->threat) { Reached(i, r); return; } }
	if (t->again == 0 && t->gone > 4500.f) { Again(*t, *him); }
}

/** People in the way make no room for somebody who cannot push. On Ren's arm they step aside. */
bool Game::Crowded(const Vec3& p) const
{
	for (size_t i = 0; i < world->things.size(); ++i)
	{
		const Thing& t = world->things[i];
		if (t.kind == ThingKind::Resident && t.look < 20 && std::fabs(t.pos.x - p.x) < 4000.f && std::fabs(t.pos.y - p.y) < 4000.f && Dist2D(ThingWay(i), p) < 380.f) { return true; }
	}
	return std::count_if(passers.begin(), passers.end(), [&p](const Passer& q) { return Dist2D(q.pos, p) < 380.f; }) > 1;
}

/** Two more have picked up the trail. They come from where nobody sees them come from. */
void Game::Again(Trek& t, const Passer& him)
{
	const int id = kParties + t.party;
	Party& p = roads.parties[static_cast<size_t>(t.party)];
	t.again = 2;
	if (duel.InFight() || p.men.size() > 6) { return; }
	for (int k = 0; k < 24; ++k)
	{
		Vec3 at = him.pos + YawDir(lens.yaw + 180.f + 15.f * static_cast<float>(k % 2 ? (k + 1) / 2 : -k / 2)) * (5600.f + 400.f * static_cast<float>(k % 4));
		at.z = world->MeshHeight(at.x, at.y);
		if (!Firm(at, 34.f) || roads.InRest(at) || InSight(at) || !Traffic::Stand(*world, at)) { continue; }
		if (std::any_of(world->outposts.begin(), world->outposts.end(), [&at](const Outpost& o) { return Dist2D(o.pos, at) < o.radius + 2500.f; })) { continue; }
		for (int n = 0; n < 2; ++n)
		{
			Vec3 q = at + YawRight(DirYaw(him.pos - at)) * (n ? 170.f : 0.f);
			if (!Firm(q, 32.f)) { q = at; }
			Fighter& f = *duel.Find(duel.AddFoe(Foe::Hound, q, DirYaw(him.pos - q), id, Scale()));
			duel.Rouse(f); f.lead = him.pos;
			Member m; m.foe = Foe::Hound; m.fighter = f.id;
			p.men.push_back(m);
		}
		t.again = 1;
		Tell(Omen::Howl, at);
		Say(NoteKind::Toast, "More of them", "They have found the trail.");
		return;
	}
}

/** Those who were on their way when the world was folded up: after a load, a duel or a trial they stand where they were. */
void Game::Strays()
{
	if (trial.On() || duel.boss.Active() || travelling || phase != Phase::Play || !roaming) { return; }
	for (size_t i = 0; i < roads.parties.size(); ++i)
	{
		Party& p = roads.parties[i];
		if (p.band != Band::Wounded || !p.on || p.out || p.duty != Duty::Halt || !Owes(static_cast<int>(i))) { continue; }
		if (Dist2D(p.seen, stride.pos) > 9000.f) { p.duty = Duty::Gone; treks.erase(std::remove_if(treks.begin(), treks.end(), [i](const Trek& t) { return t.party == static_cast<int>(i); }), treks.end()); continue; }
		Passer q;
		q.party = static_cast<int>(i); q.man = 0; q.look = p.men.empty() ? 0 : p.men[0].look; q.pos = p.seen; q.mood = Passer::Mood::Stand;
		if (!Firm(q.pos, 30.f)) { q.pos = stride.pos; }
		q.goal = q.pos;
		for (Member& m : p.men) { if (m.foe != Foe::Count) { m.alive = false; m.fighter = -1; } }
		passers.push_back(q);
		duel.allies.push_back({kParties + static_cast<int>(i), q.pos, kHurtLife});
		p.out = true; p.told |= 2u; p.pos = q.pos;
		SetOut(static_cast<int>(i), q.pos);
	}
}

/** With somebody on his arm he walks, and does nothing else. */
void Game::Lend(StrideInput& si) const
{
	if (onArm < 0) { return; }
	si.sprint = si.jump = si.drop = si.dropHeld = si.dash = si.hook = si.canTraverse = false;
	si.runScale = std::min(si.runScale, std::min(0.42f * book.Mul(Stat::RescueSpeed), 0.6f));
}

// ---- The lights ----

void Game::HavenPrompt(float& best)
{
	for (size_t i = 0; i < roads.havens.size(); ++i)
	{
		const Traffic::Haven& h = roads.havens[i];
		const float d = Dist2D(h.pos, stride.pos);
		if (d > 300.f || std::fabs(h.pos.z - stride.pos.z) > 200.f || Riding()) { continue; }
		const bool hung = Hung(h), can = book.Has(Ability::LanternLine);
		if (hung && (Guests(h) < 3 || prog.facts.count(h.id + "-box"))) { continue; }
		const float score = d + (hung || can ? 0.f : 400.f);
		if (score >= best) { continue; }
		best = score; offered = static_cast<int>(i);
		if (!hung && !can) { prompt = {Verb::Asleep, -2, "A bare hook. Lantern Line teaches what it is for"}; continue; }
		prompt = {Verb::Ward, static_cast<int>(Ability::LanternLine), hung ? "Open the box under the light" : "Hang a light here"};
	}
}

void Game::HavenUse(int i)
{
	if (i < 0 || i >= static_cast<int>(roads.havens.size())) { return; }
	const Traffic::Haven& h = roads.havens[static_cast<size_t>(i)];
	if (!Hung(h))
	{
		if (!book.Has(Ability::LanternLine)) { return; }
		quests.Learn(h.id);
		events.push_back({Ev::Worked, h.pos + Vec3(0.f, 0.f, 210.f), YawDir(h.yaw), 0, 1, 1.f, ""});
		Say(NoteKind::Title, "A light in " + std::string(GetRegion(h.region).name), "Whoever you help on these roads will find it. Three of them will have the key to the box.");
		GiveXp(60, "");
		// Whoever is on his way already has heard of it.
		treks.clear();
	}
	else if (Guests(h) >= 3 && quests.Learn(h.id + "-box"))
	{
		const int scrap = SalvageYield(14);
		prog.wardrobe.silver += 180; prog.wardrobe.salvage += scrap; prog.wardrobe.ingots += 1;
		duel.hero.heals = std::max(duel.hero.heals, Doses());
		Say(NoteKind::Reward, "The box under the light", "180 silver, " + std::to_string(scrap) + " salvage, an ingot, and herbs for every pocket.");
		events.push_back({Ev::Reveal, h.box + Vec3(0.f, 0.f, 60.f), {}, 0, 0, 0.f, ""});
	}
	wantSave = true;
}

/** Somebody who was helped in this region sits down under its light, if there is one. */
void Game::Gathered(Region r)
{
	for (const Traffic::Haven& h : roads.havens)
	{
		const int n = Guests(h);
		if (h.region != r || !Hung(h) || n >= 3) { continue; }
		quests.Learn(h.id + "-" + std::to_string(n + 1));
		Say(NoteKind::Toast, std::to_string(n + 1) + " of 3 at the light", n == 2 ? "One of them has the key to the box." : "They wait for company.");
		wantSave = true;
	}
}
void Game::HavenGlow()
{
	if (!sky.Dark()) { return; }
	for (const Traffic::Haven& h : roads.havens) { if (Hung(h) && Dist2D(h.pos, stride.pos) < 40000.f) { glims.push_back(h.pos + Vec3(0.f, 0.f, 230.f)); } }
}
} // namespace ab
