#include "ab/Game.h"
#include "ab/FarPlan.h"
#include "RangedWorld.h"
#include <cstdio>

namespace ab
{
namespace
{
constexpr float kLowTide = 100.f, kHighTide = 60.f;
constexpr int kTrialFoes = -10, kDummies = -3;
const char* kShrineIds[kRegions] = {"shrine-crownreach", "shrine-cedar", "shrine-harbor", "shrine-ash", "shrine-white", "shrine-court",
	"shrine-delta", "shrine-ochre", "shrine-basalt", "shrine-orchard", "shrine-mirror", "shrine-stillwater"};
Region RegionOfBell(const Thing& t) { return t.region; }
} // namespace

bool Game::Setup(World* w, const IWorldProbe* p, std::string_view skillJson, std::string& error)
{
	world = w; probe = p;
	if (!graph.Load(skillJson, error)) { return false; }
	book.Bind(&graph);
	quests.Bind(w, &prog, p);
	stride.anchors = w->anchors;
	duel.Bind(&book, p);
	duel.Reset(0xA57E2u);
	stride.Bind(&book, p);
	duel.gear = &prog.wardrobe; duel.quiver = &prog.quiver;
	hands.g = this; duel.things = &hands;
	live.assign(w->encounters.size(), {});
	posts.assign(w->outposts.size(), {});
	FindWays();
	lamps.clear(); reeds.clear(); masts.clear(); lampPost.clear();
	for (const Placement& i : w->items)
	{
		if (i.piece == Piece::Reeds) { reeds.push_back(i.pos); }
		if (i.piece == Piece::WindMast) { masts.push_back(i); masts.back().pos.z += 1452.f * i.scale.z; }
		else if (i.piece == Piece::LanternPost) { lamps.push_back(i.pos + YawDir(i.yaw) * 62.f + Vec3(0.f, 0.f, 262.f)); }
		else if (i.piece == Piece::Torch || i.piece == Piece::LampLit || i.piece == Piece::BrazierLit) { lamps.push_back(i.pos + Vec3(0.f, 0.f, 290.f)); }
		if (lampPost.size() < lamps.size()) { lampPost.push_back(i.piece == Piece::LanternPost); }
	}
	lampBase = lamps.size();
	roads.Plan(*w);
	PlanKeepers();
	folk.assign(w->things.size(), {});
	ArmsReady();
	MarksReset();
	return true;
}

void Game::Place(const Vec3& p, float yaw)
{
	SetDown(p, yaw);
	steed.Reset(); guest.Reset(); meet = Meeting(); footing.Fresh();
}

void Game::SetDown(const Vec3& p, float yaw)
{
	stride.Reset(p, yaw);
	wheel = 0;
	duel.hero.pos = p; duel.hero.yaw = yaw; duel.hero.vel = duel.hero.push = {}; duel.hero.warping = false;
	lens.Snap(p, yaw);
	lock.Release();
	placed = true;
}

void Game::ApplyWorld() { quests.Apply(*world); ++worldStamp; }

void Game::ApplyLoadout()
{
	Hero& h = duel.hero;
	h.slots[0] = prog.slots[0];
	h.slots[1] = prog.slots[1] == Weapon::Count ? prog.slots[0] : prog.slots[1];
	const Weapon carried = trial.loan != Weapon::Count ? trial.loan : prog.ranged;
	if (h.ranged != carried) { h.ranged = carried; h.drawn = false; h.aim = AimState(); if (Aiming()) { h.act = Act::Free; } }
	for (int i = 0; i < kWeapons; ++i)
	{
		const Mastery& m = prog.mastery[i];
		h.masteryDone[i] = m.Done(static_cast<Weapon>(i));
		h.altFinisher[i] = h.masteryDone[i] && m.alternate;
		h.modifier[i] = h.masteryDone[i] || (prog.master == static_cast<Weapon>(i) && book.Has(Ability::Masterwork)) ? m.modifier : 0;
		duel.memory[i].kept = m.kept;
	}
	for (int i = 0; i < 4; ++i)
	{
		int& a = prog.arts[i];
		if (a >= 0 && !book.Has(static_cast<Ability>(static_cast<int>(Ability::Lantern) + a))) { a = -1; }
		h.arts[i] = a;
	}
	h.element = prog.element;
	quests.guide = book.Mul(Stat::RescueSpeed);
	for (int i = 0; i < kElements; ++i) { h.elementDepth[i] = prog.used[i] >= kElementMastery ? 1 : 0; h.elementOther[i] = FormOpen(static_cast<Element>(i)); }
}

void Game::NewGame(uint32_t seed)
{
	prog = Progress();
	if (seed != 0) { prog.wardrobe.seed = 1u + seed % 0x3FFFFFFFu; }
	trail.clear(); trailT = trailStep = ridden = 0.f;
	book.Bind(&graph);
	quests.Drop();
	world->ReturnThings();
	quests.Bind(world, &prog, probe);
	quests.notes.clear(); quests.finished.clear(); quests.timed.clear(); quests.spiritOut = false;
	extras.clear(); asking = Doubt(); declined = false;
	duel.Reset(0xA57E2u);
	duel.hero = Hero();   // no fire, no awakening and no half finished step out of the game before
	live.assign(world->encounters.size(), {});
	taken.clear(); trial = Trial(); notes.clear(); scout = Scouting(); riders.clear(); homeT = swing = 0.f;
	for (Haunt& w : waits) { w = Haunt(); }
	tideHigh = false; tideLeft = kLowTide; rematch = lastBoss = -1; here = Region::Count; postBoss = false; choosing = false; atShrine.clear(); atTrader.clear(); atStall.clear(); travelling = false;
	ApplyLoadout();
	duel.Rest();
	duel.hero.act = Act::Free;
	prog.safe = world->start; prog.safeYaw = world->startYaw;
	MarksReset();
	Place(world->start, world->startYaw);
	sky = Sky();
	DealRoads(true);
	ApplyWorld();
	PlaceFolk(true);
	phase = Phase::Intro; phaseT = 0.f; spoke = 0;
}

void Game::SkipIntro()
{
	if (phase != Phase::Intro) { return; }
	phase = Phase::Play; phaseT = 0.f;
	prog.introSeen = true;
	quests.Start("last-ferry");
	Say(NoteKind::Title, "Crownreach", "Follow the ferry, or go anywhere.");
	wantSave = true;
}

bool Game::LoadGame(std::string_view main, std::string_view backup, std::string& error)
{
	Progress p;
	SkillBook b;
	b.Bind(&graph);
	int returned = 0;
	const int from = DecodeBest(main, backup, p, b, error, &returned);
	if (from < 0) { return false; }
	prog = std::move(p);
	book = b;
	trail.clear(); trailT = trailStep = ridden = 0.f;
	quests.Drop();
	world->ReturnThings();
	quests.Bind(world, &prog, probe);
	quests.notes.clear(); quests.finished.clear(); quests.timed.clear(); quests.course.clear(); quests.spiritOut = false;
	extras.clear(); asking = Doubt(); declined = false;
	duel.Reset(0xA57E2u);
	duel.hero = Hero();   // no fire, no awakening and no half finished step out of the game before
	live.assign(world->encounters.size(), {});
	for (size_t i = 0; i < live.size(); ++i) { live[i].beaten = prog.broken.count(world->encounters[i].id) > 0; }
	taken.clear(); trial = Trial(); notes.clear(); scout = Scouting(); riders.clear(); homeT = swing = 0.f;
	for (Haunt& w : waits) { w = Haunt(); }
	rematch = lastBoss = -1; here = Region::Count; postBoss = false; choosing = false; atShrine.clear(); atTrader.clear(); atStall.clear(); travelling = false;
	ApplyWorld();
	ApplyLoadout();
	duel.Rest();
	duel.StandDown();
	duel.hero.heals += MoreDoses();
	duel.hero.act = Act::Free;
	MarksReset();
	// Where nothing holds him up any more, or where a wall has come to stand since, he wakes at the shrine he rested at, and not at the far end of the world.
	Vec3 at = Roomy(prog.safe); float yaw = prog.safeYaw;
	if ((probe->Ground(at + Vec3(0.f, 0.f, 80.f), 400.f) < -1e8f || !probe->Free(at + Vec3(0.f, 0.f, 30.f), 14.f, 70.f)) && !AtRest(at, yaw)) { at = world->start; yaw = world->startYaw; }
	Place(at, yaw);
	sky = Sky();
	FetchRoads();
	PlaceFolk(true);
	phase = Phase::Play; phaseT = 0.f;
	if (!prog.introSeen) { phase = Phase::Intro; spoke = 0; }
	else if (!quests.State("last-ferry")) { quests.Start("last-ferry"); }
	Owed();
	if (from == 1) { Say(NoteKind::Toast, "Backup loaded", "The newest save could not be read, so the one before it was used."); }
	if (returned > 0) { Say(NoteKind::Toast, "Skill points returned", std::to_string(returned) + (returned == 1 ? " skill" : " skills") + " in this save could not be kept. The points are yours to spend again."); }
	return true;
}

std::string Game::SaveText()
{
	KeepRoads();
	// What a trial lent is not hers, and nobody comes back into the middle of one.
	const Quiver all = prog.quiver;
	TakeBack();
	if (duel.boss.Active()) { duel.Refund(prog.quiver); }
	const std::string s = EncodeSave(prog, book);
	prog.quiver = all;
	return s;
}

bool Game::SafeGround() const
{
	if (phase != Phase::Play || duel.InFight() || duel.boss.Active() || trial.On() || !stride.grounded || duel.hero.act == Act::Dead) { return false; }
	for (const Fighter& f : duel.foes) { if (f.Alive() && f.kind != Foe::Dummy && f.aware && Dist(f.pos, stride.pos) < 4000.f) { return false; } }
	return true;
}
bool Game::CanAct(const char* what)
{
	if (SafeGround()) { return true; }
	Say(NoteKind::Denied, what, "Find safe ground, away from any fight.");
	return false;
}

bool Game::BuySkill(int node)
{
	const int before = book.Count();
	if (!book.Buy(node, prog.BossCount(), Unspent())) { Say(NoteKind::Denied, "Cannot learn that yet", book.GateMet(node, prog.BossCount()) ? "It needs a point and a path from the center." : book.GateReason(node, prog.BossCount())); return false; }
	const SkillNode& n = graph.At(node);
	if (n.isAbility && n.school == School::Spirit) { for (int i = 0; i < 4; ++i) { if (prog.arts[i] < 0) { prog.arts[i] = ArtIndex(n.ability); break; } } }
	ApplyLoadout();
	wantSave = true;
	return book.Count() > before;
}
bool Game::BuyRoute(int target)
{
	const SkillRoute r = book.CheapestRoute(target, prog.BossCount());
	if (!r.legal) { Say(NoteKind::Denied, "No route yet", r.blockedBy); return false; }
	if (r.Cost() > Unspent()) { char b[64]; std::snprintf(b, sizeof(b), "It costs %d points and you have %d.", r.Cost(), Unspent()); Say(NoteKind::Denied, "Not enough points", b); return false; }
	for (const int i : r.order) { if (!BuySkill(i)) { return false; } }
	return true;
}
int Game::RefundSkill(int node)
{
	if (!CanAct("Refunds need calm")) { return 0; }
	const int n = book.Refund(node, prog.BossCount());
	ApplyLoadout();
	duel.hero.hp = std::min(duel.hero.hp, duel.hero.MaxHp(book));
	duel.hero.guard = std::min(duel.hero.guard, duel.hero.MaxGuard(book));
	wantSave = n > 0;
	return n;
}
int Game::RefundEverything()
{
	if (!CanAct("Refunds need calm")) { return 0; }
	const int n = book.Count();
	book.RefundAll();
	ApplyLoadout();
	duel.hero.hp = std::min(duel.hero.hp, duel.hero.MaxHp(book));
	duel.hero.guard = std::min(duel.hero.guard, duel.hero.MaxGuard(book));
	wantSave = n > 0;
	return n;
}
bool Game::AtRack() const
{
	if (!atShrine.empty()) { return true; }
	for (const Thing& t : world->things) { if (t.kind == ThingKind::Shrine && Dist(t.pos, stride.pos) < 900.f) { return true; } }
	return false;
}
bool Game::Equip(int slot, Weapon w)
{
	if (!AtRack()) { Say(NoteKind::Denied, "Weapons are changed at shrines"); return false; }
	if (!CanAct("Not in a fight") || !prog.Equip(slot, w)) { return false; }
	ApplyLoadout();
	wantSave = true;
	return true;
}
bool Game::EquipArt(int slot, int art)
{
	if (slot < 0 || slot > 3 || art >= 10 || !CanAct("Not in a fight")) { return false; }
	if (art >= 0 && !book.Has(static_cast<Ability>(static_cast<int>(Ability::Lantern) + art))) { return false; }
	for (int& a : prog.arts) { if (a == art && art >= 0) { a = prog.arts[slot]; } }
	prog.arts[slot] = art;
	ApplyLoadout();
	wantSave = true;
	return true;
}
bool Game::SetModifier(Weapon w, int m)
{
	Mastery& t = prog.mastery[static_cast<int>(w)];
	if (m < 0 || m > 2 || !t.Done(w)) { return false; }
	t.modifier = m;
	ApplyLoadout();
	wantSave = true;
	return true;
}
bool Game::SetAlternate(Weapon w, bool on)
{
	Mastery& t = prog.mastery[static_cast<int>(w)];
	if (!t.Done(w)) { return false; }
	t.alternate = on;
	ApplyLoadout();
	wantSave = true;
	return true;
}

std::vector<Stop> Game::Stops() const
{
	std::vector<Stop> out;
	for (const char* id : kShrineIds) { const Thing* t = world->FindThing(id); if (t && prog.shrines.count(id)) { out.push_back({t->id.c_str(), t->name.c_str(), t->pos + YawDir(t->yaw) * 260.f, t->yaw + 180.f}); } }
	for (const Stop& s : quests.stopDefs) { if (prog.stops.count(s.id)) { out.push_back(s); } }
	for (const Outpost& o : world->outposts) { if (prog.freed.count(o.id)) { out.push_back({o.id.c_str(), o.name.c_str(), o.stand + YawDir(o.standYaw) * 260.f, o.standYaw}); } }
	return out;
}
bool Game::Travel(const std::string& id)
{
	if (!CanAct("You cannot leave yet")) { return false; }
	for (const Stop& s : Stops())
	{
		if (id != s.id) { continue; }
		SetDown(true);   // what has to be carried is carried on foot
		travelTo = s.pos; travelYaw = s.yaw;
		travelling = true;
		atShrine.clear();
		return true;
	}
	return false;
}
void Game::Arrive()
{
	if (!travelling) { return; }
	travelling = false;
	Vec3 p = travelTo;
	const float z = probe->Ground(p + Vec3(0.f, 0.f, 200.f), 900.f);
	if (z > -1e8f) { p.z = z; }
	for (int i = 0; i < 16 && !probe->Free(p + Vec3(0.f, 0.f, 12.f), 32.f, 170.f); ++i)
	{
		const Vec3 q = travelTo + YawDir(45.f * static_cast<float>(i)) * (120.f + 60.f * static_cast<float>(i / 8));
		const float g = probe->Ground(q + Vec3(0.f, 0.f, 200.f), 900.f);
		if (g > -1e8f) { p = {q.x, q.y, g}; }
	}
	FoldRoads(true);
	duel.ClearFoes();
	scout = Scouting();
	for (Live& l : live) { l.out = false; }
	Place(p, travelYaw);
	prog.safe = p; prog.safeYaw = travelYaw;
	wantSave = true;
}

bool Game::BossReady(Boss b) const
{
	if (b != Boss::Count && (!GetBoss(b).built || !world->arenas[static_cast<int>(b)].Open())) { return false; }
	if (b == Boss::GateSculptor) { return prog.OuterBells() >= 5; }
	// He is out on the water until the ledger comes home. Whoever has met him before keeps him.
	if (b == Boss::LastFerryman) { return prog.OuterBells() >= 5 && prog.Has(Boss::GateSculptor) && (quests.Fact("ledger-home") || prog.Has(b) || prog.ending != Ending::None); }
	return b != Boss::Count;
}
bool Game::Rematch(Boss b)
{
	if (!prog.Has(b) || !CanAct("You cannot leave yet")) { return false; }
	SetDown(true);
	rematch = static_cast<int>(b);
	const Arena& a = world->arenas[static_cast<int>(b)];
	travelTo = a.gate; travelYaw = DirYaw(a.pos - a.gate);
	travelling = true;
	atShrine.clear();
	return true;
}

void Game::Choose(Ending e)
{
	if (!choosing) { return; }
	choosing = false;
	quests.Choose(e);
	ApplyWorld();
	wantSave = true;
}

void Game::GiveXp(int amount, const char* why)
{
	if (amount <= 0) { return; }
	const int up = prog.AddXp(amount);
	char b[80];
	std::snprintf(b, sizeof(b), "+%d experience", amount);
	if (why && *why) { Say(NoteKind::Reward, why, b); }
	if (up > 0) { std::snprintf(b, sizeof(b), "%d skill points to spend", Unspent()); Say(NoteKind::Reward, "Level " + std::to_string(prog.level + 1), b); }
}

/** Turns the frame's combat events into rewards. */
void Game::Drain()
{
	events.swap(duel.events);
	duel.events.clear();
	for (int i = 0; i < kWeapons; ++i) { prog.mastery[i].kept = duel.memory[i].kept; }
	for (size_t next = 0; next < events.size(); ++next)
	{
		const Event e = events[next];        // rewards add events of their own
		GearEvent(e);
		switch (e.type)
		{
		case Ev::Kill: GiveXp(static_cast<int>(e.v), ""); if (!trial.On()) { prog.wardrobe.silver += 4 + static_cast<int>(e.v) / 12; } break;
		case Ev::Slay: if (static_cast<Way>(e.b) >= Way::Above && prog.wardrobe.Four(ArmorSet::NightHeron)) { lures = std::min(lures + 1, LureRoom()); } Slain(e); break;
		case Ev::MasteryKill:
		case Ev::EliteCounter:
		case Ev::Trial:
		{
			const Weapon w = static_cast<Weapon>(e.a);
			if (!prog.Owns(w)) { break; }
			Mastery& m = prog.mastery[e.a];
			const bool was = m.Done(w);
			if (e.type == Ev::MasteryKill && m.foes < kMasteryFoes) { ++m.foes; }
			if (e.type == Ev::EliteCounter) { m.counter = true; }
			if (e.type == Ev::Trial) { m.best = std::max(m.best, std::min(e.b, 1000)); }
			if (!was && m.Done(w))
			{
				ApplyLoadout();
				Say(NoteKind::Title, std::string(GetWeapon(w).name) + " mastered", std::string(GetWeapon(w).altFinisher) + " unlocked. Choose a final modifier at a shrine.");
				GiveXp(400, "Weapon mastery");
				wantSave = true;
			}
			break;
		}
		case Ev::BossDown:
		{
			const Boss b = static_cast<Boss>(e.a);
			const bool first = prog.AwardBoss(b);
			lastBoss = -1; rematch = -1;
			lock.Release();
			if (first)
			{
				const WeaponDef& w = GetWeapon(TrophyOf(b));
				ApplyLoadout();
				Say(NoteKind::Title, std::string(w.name) + " is yours", std::string(w.awakening) + ". " + w.text);
				GiveXp(500, GetBoss(b).name);
				// A quiet place to try it at once: the arena, two practice posts and a full set of charges.
				postBoss = true; postPos = world->arenas[e.a].pos;
				if (b == kCrossingOpens) { Say(NoteKind::Hint, "The crossing is open", "North of the yard his gate has come unlocked. The old aqueduct leads over the strait to the second shore."); }
				duel.ClearFoes(kDummies);
				for (const float s : {-1.f, 1.f}) { Vec3 p = postPos + YawRight(world->arenas[e.a].yaw) * (s * 260.f); p.z = probe->Ground(p + Vec3(0.f, 0.f, 150.f), 500.f); if (p.z > -1e8f) { duel.AddFoe(Foe::Dummy, p, world->arenas[e.a].yaw, kDummies); } }
				duel.Rest();
				duel.hero.heals += MoreDoses();
				duel.hero.charges = Tune().maxCharges;
				// A bow without arrows could not be tried at all.
				if (const Ammo a = GetRanged(TrophyOf(b)).ammo; a != Ammo::None) { duel.Fill(a, 99, std::min(GetAmmo(a).training, duel.Room(a))); }
				if (prog.slots[1] == TrophyOf(b)) { Say(NoteKind::Hint, "Try it here", "X swaps to it. Q awakens it while you hold three charges. The posts do not hit back."); }
				else if (prog.ranged == TrophyOf(b)) { Say(NoteKind::Hint, "Try it here", "Z draws it. Q awakens it while you hold three charges. The posts do not hit back."); }
				else { Say(NoteKind::Hint, "Try it here", "Rest at a shrine to equip it, or press X if it is already in your hands."); }
			}
			Trophy(b, first);
			if (!first) { GiveXp(Progress::CostOf(prog.level) * 5 / 2, "Rematch won"); duel.Rest(); duel.hero.heals += MoreDoses(); }
			quests.Beaten(b);
			if (b == Boss::LastFerryman && prog.ending == Ending::None) { choosing = true; Say(NoteKind::Choice, "The Ferryman's offer", "The city's memories of you both, for your sister. He does not say it unkindly."); }
			ApplyWorld();
			wantSave = true;
			break;
		}
		case Ev::HeroDown:
			phase = Phase::Dead; phaseT = 0.f; ++prog.deaths;
			lock.Release();
			break;
		case Ev::Cast:
			if (e.b >= 0) { castMask |= 1u << e.a; }
			if (static_cast<Element>(e.a) == Element::Wind) { stride.Lift(760.f); }
			break;
		case Ev::FightEnd:
			castMask |= duel.credit; duel.credit = 0u;
			for (int i = 0; i < kElements; ++i)
			{
				if (!((castMask >> i) & 1u) || prog.used[i] >= kElementMastery) { continue; }
				if (++prog.used[i] == kElementMastery) { ApplyLoadout(); Say(NoteKind::Title, std::string(GetElement(static_cast<Element>(i)).name) + " deepens", std::string(GetElement(static_cast<Element>(i)).cast) + " returns sooner and reaches further." + (FormOpen(static_cast<Element>(i)) ? std::string(" ") + GetElement(static_cast<Element>(i)).other + " is Ren's as well: hold guard while casting, or LB and RT, then A." : std::string(" Its field trial teaches a second form."))); wantSave = true; }
			}
			castMask = 0u;
			break;
		case Ev::Report: if (e.b == 1) { lens.Shake(0.34f); } HearShot(e); break;
		case Ev::Loose: if (static_cast<Style>(e.b) == Style::Greatbow) { lens.Shake(0.08f); } break;
		case Ev::HeroHit: lens.Shake(Clamp(e.v / 60.f, 0.2f, 0.6f)); break;
		case Ev::Hit: lens.Shake(0.10f); break;
		case Ev::Parry: lens.Shake(0.22f); if (duel.OpenFoe()) { Opening(); } break;
		case Ev::Riposte: lens.Shake(0.34f); break;
		case Ev::PerfectDodge: lens.Shake(0.12f); break;
		case Ev::Answer: lens.Shake(0.26f); break;
		case Ev::Tumble: if (hush <= 0.f) { duel.noises.push_back({e.pos, 480.f * prog.wardrobe.Loudness() * (1.f - Perk(PerkKind::SoftLanding)) * Muffle()}); } break;
		case Ev::GuardBreak: lens.Shake(0.45f); break;
		case Ev::Eruption: lens.Shake(0.5f); break;
		case Ev::Art: if (e.a == ArtIndex(Ability::Lantern)) { lanternT = 12.f; } break;
		default: break;
		}
	}
}

/** Brings encounters in as the hero gets near, and lets them go again. */
void Game::Spawn(float dt)
{
	const Vec3 h = stride.pos;
	for (size_t i = 0; i < world->encounters.size(); ++i)
	{
		const Encounter& e = world->encounters[i];
		Live& l = live[i];
		const int id = static_cast<int>(i);
		if (l.beaten || prog.cleared.count(e.id) || prog.rescued.count(e.id)) { continue; }
		const float d = Dist2D(h, e.pos), dz = std::fabs(h.z - e.pos.z);
		if (!l.out)
		{
			if (d > 7500.f || dz > 4000.f || quests.Quiet(e.id) || quests.Held(e.id) || trial.On() || duel.boss.Active()) { continue; }
			// The bounty and the thieves wait for their quest.
			if ((e.id == "nine-bells" && !quests.Active("nine-bells")) || (e.id == "tool-thieves" && !quests.Active("stolen-tools")) || (!e.quest.empty() && !quests.Active(e.quest))) { continue; }
			// Fewer patrols dare to come out near an outpost that has changed hands.
			size_t many = e.foes.size();
			for (const Outpost& o : world->outposts) { if (many > 1 && !e.rescue && prog.freed.count(o.id) && o.region == e.region && Dist2D(o.pos, e.pos) < 30000.f) { many = (e.foes.size() + 1) / 2; } }
			for (size_t k = 0; k < many; ++k)
			{
				const float a = 360.f * static_cast<float>(k) / static_cast<float>(e.foes.size()) + 40.f;
				Vec3 p = e.pos;
				for (const float r : {330.f, 240.f, 150.f, 60.f, 0.f})
				{
					const Vec3 q = e.pos + YawDir(a) * r;
					const float z = probe->Ground(q + Vec3(0.f, 0.f, 90.f), 260.f);
					if (z > -1e8f && std::fabs(z - e.pos.z) < 140.f && probe->Free({q.x, q.y, z + 20.f}, 34.f, 150.f)) { p = {q.x, q.y, z}; break; }
				}
				duel.AddFoe(e.foes[k], p, a + 180.f, id, Scale());
			}
			if (e.rescue) { duel.allies.push_back({id, e.pos, 60.f}); }
			l.out = true; l.walk = 0.f; l.fled = false; l.many = static_cast<int>(many);
			Muster(e, id);
			continue;
		}
		// A quest that has moved on takes its ambushes with it, unless a fight is under way.
		if (quests.Held(e.id) && !duel.InFight()) { duel.ClearFoes(id); l.out = false; continue; }
		int alive = 0;
		bool awake = false;
		for (Fighter& f : duel.foes)
		{
			if (f.encounter != id || !f.Alive()) { continue; }
			++alive; awake = awake || f.aware;
		}
		if (alive == 0)
		{
			l.beaten = true; l.out = false;
			duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [id](const Ally& a) { return a.id == id; }), duel.allies.end());
			if (e.rescue)
			{
				prog.rescued.insert(e.id);
				GiveXp(150, "A lost spirit is free");
				duel.Thanks();
				if (book.Has(Ability::Kindling)) { ++duel.hero.heals; Say(NoteKind::Toast, "Kindling", "One healing charge returned."); }
				wantSave = true;
			}
			else
			{
				if (quests.Active("north-watch") || quests.Active("nine-bells") || quests.Active("stolen-tools"))
				{
					if (e.id == "north-lane" || e.id == "nine-bells" || e.id == "tool-thieves") { prog.cleared.insert(e.id); }
				}
				if (!e.quest.empty()) { prog.cleared.insert(e.id); }
				quests.Cleared(e.id);
				if (e.path.size() > 1) { prog.broken.insert(e.id); Scattered(l.many); }
			}
		}
		else if (d > 12000.f && !awake) { duel.ClearFoes(id); l.out = false; duel.allies.erase(std::remove_if(duel.allies.begin(), duel.allies.end(), [id](const Ally& a) { return a.id == id; }), duel.allies.end()); }
		else if (!awake && e.path.size() > 1)
		{
			// Patrols walk their street together.
			l.walk += dt * 110.f;
			const float len = std::max(Dist2D(e.path[0], e.path[1]), 1.f), along = std::fmod(l.walk, len * 2.f), t = along > len ? 2.f - along / len : along / len;
			const Vec3 at = Mix(e.path[0], e.path[1], t);
			for (Fighter& f : duel.foes) { if (f.encounter == id) { f.home = {at.x, at.y, f.pos.z}; } }
		}
	}
	// Practice targets stand near shrines.
	bool wanted = postBoss && Dist(h, postPos) < 6000.f;
	if (postBoss && !wanted) { postBoss = false; duel.ClearFoes(kDummies); }
	if (!postBoss)
	{
		const Thing* near_ = nullptr;
		for (const Thing& t : world->things) { if (t.kind == ThingKind::Relic && t.text == "dummy" && Dist(t.pos, h) < 3500.f) { near_ = &t; } }
		const bool has = std::any_of(duel.foes.begin(), duel.foes.end(), [](const Fighter& f) { return f.encounter == kDummies; });
		if (near_ && !has && !duel.boss.Active()) { duel.AddFoe(Foe::Dummy, near_->pos, near_->yaw + 180.f, kDummies); }
		if (!near_ && has) { duel.ClearFoes(kDummies); }
	}
}

/** Light on her, the takedown on offer, and stones to throw. */
void Game::Shade(float dt, const Pad& pad)
{
	const Hero& h = duel.hero;
	if ((litT -= dt) <= 0.f)
	{
		litT = 0.12f;
		const Vec3 chest = stride.pos + Vec3(0.f, 0.f, stride.crouched ? 70.f : 130.f);
		litWant = probe->Ray(chest, chest + Vec3(0.f, 0.f, 1400.f)).hit ? 0.62f : 0.85f;
		for (const Vec3& l : lamps)
		{
			const float d = Dist(l, chest);
			if (d < 620.f && !probe->Ray(l, chest).hit) { litWant = std::max(litWant, Lerp(1.15f, 0.85f, d / 620.f)); }
		}
		covered = stride.crouched && InReeds(stride.pos);
	}
	lit = Approach(lit, litWant, dt * 2.f);
	if (!stride.crouched) { covered = false; }
	if (lures < LureRoom() && (lureT += dt) > 22.f * (1.f - std::min(Perk(PerkKind::PickingHand), 0.7f))) { lureT = 0.f; ++lures; }
	if (pad.lure && lures > 0 && load < 0 && h.act == Act::Free && !stride.Busy() && phase == Phase::Play)
	{
		--lures;
		duel.Toss(stride.pos + Vec3(0.f, 0.f, stride.crouched ? 95.f : 155.f) + YawDir(lens.yaw) * 40.f, lens.Forward() * 1350.f + Vec3(0.f, 0.f, 260.f));
	}
	mark = SlayMark();
	if (phase == Phase::Play && load < 0 && !Riding() && (!stride.Busy() || stride.gait == Gait::Ledge)) { mark = duel.SlayTarget(stride.crouched, covered, stride.Airborne(), stride.gait == Gait::Ledge); }
}
bool Game::InReeds(const Vec3& p) const
{
	return std::any_of(reeds.begin(), reeds.end(), [&p](const Vec3& r) { return Dist2D(r, p) < 165.f && std::fabs(r.z - p.z) < 160.f; });
}
void Game::PutDown()
{
	Fighter* f = duel.Find(load);
	load = -1;
	if (!f) { return; }
	Vec3 p = stride.pos + YawDir(stride.yaw) * 55.f;
	const float z = probe->Ground(p + Vec3(0.f, 0.f, 90.f), 400.f);
	p = z > -1e8f && probe->Free({p.x, p.y, z + 20.f}, 24.f, 60.f) ? Vec3(p.x, p.y, z) : stride.pos;
	f->pos = p; f->carried = false; f->found = false; f->stowed = InReeds(p);
	steps.push_back({Step::Dismount, p});
}
/** The body on her shoulder goes where she goes. */
void Game::Bodies()
{
	if (load < 0) { return; }
	Fighter* f = duel.Find(load);
	if (!f || !f->carried) { load = -1; return; }
	f->pos = stride.pos; f->yaw = stride.yaw + 90.f;
}

/** Foes share one simple mover in every host, so fights play the same in tests and in the engine. */
void Game::MoveFoes(float dt)
{
	const float all = duel.MotionScale() * dt;
	Hero& h = duel.hero;
	brush = {};
	for (Fighter& f : duel.foes)
	{
		const float s = all * duel.Lag(f);
		f.warped = false;
		if (f.act == Act::Dead || f.kind == Foe::Dummy || f.kind == Foe::Singer) { continue; }
		const bool lifted = f.act == Act::Lifted || f.act == Act::Suspended;
		const bool comes = duel.ComesDown(f);
		const Vec3 step = (comes ? Norm(Flat(h.pos - f.pos)) * GetFoe(f.kind).speed + f.push : f.vel + f.push) * s;
		const float r = std::min(f.radius, 70.f) * 0.8f, tall = std::min(f.height, 260.f) - 60.f;
		Vec3 p = f.pos;
		const auto Try = [&](const Vec3& d) { const Vec3 q = p + d; if (Len2D(d) < 0.001f || probe->Free(q + Vec3(0.f, 0.f, 50.f), r, tall)) { p = q; return true; } return false; };
		if (!Try(Flat(step))) { if (!Try({step.x, 0.f, 0.f})) { Try({0.f, step.y, 0.f}); } }
		if (duel.boss.Active() && f.encounter == -2)
		{
			const Vec3 o = Flat(p - duel.boss.centre);
			if (Len(o) > duel.boss.radius * 0.96f) { const Vec3 in = duel.boss.centre + Norm(o) * (duel.boss.radius * 0.96f); p.x = in.x; p.y = in.y; }
		}
		const float g = probe->Ground(p + Vec3(0.f, 0.f, 75.f), 6000.f);
		if (g < -1e8f || (g < f.pos.z - 220.f && !lifted && Len(f.push) < 260.f && !(comes && g > h.pos.z - 250.f && g > WaterLevel(p)))) { p.x = f.pos.x; p.y = f.pos.y; }  // no walking off roofs
		const float floor = probe->Ground(p + Vec3(0.f, 0.f, 75.f), 6000.f);
		p.z += step.z;
		if (!lifted && floor > -1e8f) { p.z = p.z > floor + 4.f ? std::max(floor, p.z - 1100.f * s) : floor; }
		else if (floor > -1e8f) { p.z = std::max(p.z, floor); }
		f.pos = p;
		// Bodies do not overlap.
		const Vec3 o = Flat(f.pos - h.pos);
		const float gap = f.radius + h.radius - Len(o);
		if (f.wet < 5.5f && f.Alive() && World::Height(f.pos.x, f.pos.y) < WaterLevel(f.pos) && f.pos.z < WaterLevel(f.pos) - 6.f) { f.wet = 6.f; }
		if (gap > 0.f && !h.warping && !lifted && h.pos.z < f.pos.z + f.height * 0.8f && h.pos.z > f.pos.z - 120.f) { brush -= Norm(o) * std::min(gap * 12.f, 520.f); }
	}
}

void Game::Bosses()
{
	if (duel.boss.Active())
	{
		lastBoss = static_cast<int>(duel.boss.id);
		// The arena holds both fighters until one of them falls.
		const Vec3 o = Flat(stride.pos - duel.boss.centre);
		const float r = duel.boss.radius - 40.f;
		if (Len(o) > r && !duel.hero.warping)
		{
			const Vec3 n = Norm(o), p = duel.boss.centre + n * r;
			const float out = Dot(stride.vel, n);
			if (out > 0.f) { stride.vel -= n * out; }
			// She slides along the rim by herself. Whoever is put somewhere does not move in that step, and put back
			// onto the very line, a hair outside it by rounding, she would hang there for good.
			if (Len(o) > r + 12.f) { stride.pos.x = p.x; stride.pos.y = p.y; placed = true; }
		}
		return;
	}
	if (trial.On() || choosing || !stride.grounded || phase != Phase::Play) { return; }
	for (const Arena& a : world->arenas)
	{
		const int b = static_cast<int>(a.boss);
		const float dz = std::fabs(stride.pos.z - a.pos.z);
		if (Dist2D(stride.pos, a.pos) > a.radius * 0.78f || dz > 320.f) { continue; }
		const bool again = prog.Has(a.boss);
		if ((again && rematch != b) || !BossReady(a.boss)) { continue; }
		const bool rides = RidesInto(a.boss);
		if (steed.Out() && !rides) { Unseat(a.gate, DirYaw(a.pos - a.gate)); Say(NoteKind::Toast, std::string(GetMount(steed.who).name) + " waits at the gate", ""); if (duel.hero.warping || !stride.grounded) { return; } }
		// A guardian is fought alone. Whoever was near comes back later: sent away they are not beaten.
		FoldRoads(true);
		duel.ClearFoes(); duel.allies.clear(); postBoss = false;
		for (Live& l : live) { l.out = false; }
		const Vec3 to = Norm(Flat(stride.pos - a.pos), YawDir(a.yaw + 180.f));
		Vec3 p = a.pos - to * (a.radius * 0.30f);
		const float z = probe->Ground(p + Vec3(0.f, 0.f, 150.f), 500.f);
		p.z = z > -1e8f ? z : a.pos.z;
		const int id = duel.StartBoss(a.boss, p, DirYaw(to), a.pos, a.radius, again, 1.f + 0.03f * static_cast<float>(prog.BossCount()));
		if (!Riding()) { lock.id = id; lock.hidden = 0.f; }
		Say(NoteKind::Title, GetBoss(a.boss).name, GetBoss(a.boss).title);
		if (rides && !Riding()) { Say(NoteKind::Toast, std::string(GetMount(prog.mount).name) + " will come in here", "Nobody goes round a stampede on foot for long."); }
		return;
	}
}

std::string Game::Voice(const Thing& t) const
{
	if (!t.text.empty()) { return t.text; }
	if (FarShore(t.region) && t.look < 20)
	{
		static const char* far[kRegions - kShoreRegions][4] = {
			{"Eels up, prices down. Enjoy it while the gates hold.", "Step where the boards are dark. The pale ones are new, and nobody trusts them yet.", "My mother hung a lantern here. I hang two. It is not a contest.", "When the levee bell rings, leave the pots."},
			{"Shade is free until noon. After that we talk.", "Read the flags before you read the map.", "The salt counts everybody. It has not been wrong yet.", "Water first, then news. That is the order here."},
			{"If the rope hums, step off. If it stops humming, run.", "We have been selling this hole for a hundred years, and it is still ours.", "The rock pays in the morning and collects at night.", "They dug down to find the noise. It moved."},
			{"That tree was my neighbor. He blooms better than he spoke.", "Eat what falls. Never ask whose it was.", "Do not carve here. It grows back with your hand in it.", "A root came up in the kitchen. We set it a place."},
			{"Look at the pans, not into them.", "Low water is short. Count out loud.", "We whitewash every spring. The sea prefers the old color.", "You will see more of yourself here than you came for."},
			{"Fold it once more. It floats longer with a straight keel.", "There is no wind on the lake. Nobody remembers sending it away.", "Fares are due before boarding. Boarding is due eventually.", "Keep your voice down near the shelves. The names sleep lightly."}};
		return far[static_cast<int>(t.region) - kShoreRegions][static_cast<size_t>(&t - world->things.data()) % 4]; // neighbors say different things
	}
	static const char* lines[] = {"Three tolls tonight. It is usually one.", "Keep off the bridge until the watch has passed.", "I set out a second cup. Habit.", "They say the ferry only stops for people who are missed.",
		"Mind the wet tiles.", "The Bellkeeper used to nod to us.", "Paper boats on Canal Row, if you have a name to write."};
	if (t.look >= 20) { return "It looks at you, then at the river."; }
	return lines[static_cast<size_t>(Hash2(static_cast<int>(t.pos.x), static_cast<int>(t.pos.y)) * 6.99f)];
}

Vec3 Game::ThingWay(size_t i) const
{
	const Thing& t = world->things[i];
	if (t.id == "blind-spirit" && quests.spiritOut) { return quests.spirit; }
	if (i < folk.size() && folk[i].mood != Folk::Mood::Stroll) { return folk[i].pos; }
	if (t.path.size() < 2) { return t.pos; }
	const float len = std::max(Dist2D(t.path[0], t.path[1]), 1.f), walk = std::fmod(static_cast<float>(std::fmod(clock, 36000.0)) * 95.f + 777.f * static_cast<float>(i), len * 2.f);
	return Mix(t.path[0], t.path[1], walk > len ? 2.f - walk / len : walk / len);
}
Vec3 Game::ThingPos(size_t i) const
{
	Vec3 p = ThingWay(i);
	const Thing& t = world->things[i];
	if (t.path.size() < 2 || (t.id == "blind-spirit" && quests.spiritOut) || (i < folk.size() && folk[i].mood != Folk::Mood::Stroll)) { return p; }
	// The way runs straight from end to end, so a hump between them would swallow whoever crosses it.
	p.z = std::max(p.z, World::Height(p.x, p.y));
	const float z = Dist2D(p, stride.pos) < 6000.f ? probe->Ground(p + Vec3(0.f, 0.f, 160.f), 500.f) : -1e9f;
	if (z > -1e8f) { p.z = z; }
	return p;
}
bool Game::ThingShown(size_t i) const
{
	const Thing& t = world->things[i];
	if (t.camp >= 0 && !prog.freed.count(world->outposts[static_cast<size_t>(t.camp)].id)) { return false; }
	if (!quests.Present(t)) { return false; }
	switch (t.kind)
	{
	case ThingKind::Supply: return !taken.count(t.id);
	case ThingKind::HiddenShrine: return true;
	case ThingKind::Relic: return t.text != "dummy" && t.id != quests.hands && (quests.Wants(t) || quests.Offers(t.id));
	case ThingKind::Evacuee: case ThingKind::Chorister:
	{
		const QuestDef* d = quests.Def(t.kind == ThingKind::Evacuee ? "lower-streets" : "bell-choir");
		if (quests.Done(d->id)) { return false; }
		const QuestSave* s = quests.State(d->id);
		return !s || !s->got.count(t.id);
	}
	case ThingKind::LostSpirit: return !quests.Done("blind-spirit");
	default: return true;
	}
}

void Game::FindPrompt()
{
	prompt = Prompt();
	if (phase != Phase::Play || (stride.Busy() && stride.gait != Gait::Swim) || duel.hero.act == Act::Dead) { return; }
	float best = 1e9f;
	// In the water he can take hold of something, or let it go, and nothing else.
	if (stride.gait == Gait::Swim) { if (!choosing && !declined && !duel.InFight() && !trial.On()) { StoryPrompt(best); } return; }
	if (choosing || declined) { prompt = {Verb::Choose, -1, "Answer the Ferryman"}; return; }
	if (trial.On()) { CoursePrompt(); return; }
	if (WardPrompt() || duel.InFight() || duel.boss.Active()) { return; }
	if (load >= 0) { prompt = {Verb::Drop, -1, InReeds(stride.pos) ? "Hide the body" : "Set the body down"}; return; }
	// He is dealing with somebody on the road, and that ends before anything else begins.
	if (barter >= 0) { prompt = {Verb::Hail, barter, "Walk on"}; return; }
	// With both hands full there is what he carries, and the brake of a car that takes them both.
	if (StoryPrompt(best)) { if (prompt.verb == Verb::Drop) { CarPrompt(best); } return; }
	// Everything else has the word by how near it is, whoever offers it.
	CampPrompt(best); EastPrompt(best); CarPrompt(best); MeetPrompt(best); RoadPrompt(best); CraftPrompt(best); HavenPrompt(best);
	for (const Fighter& f : duel.foes)
	{
		const float d = Dist(f.pos, stride.pos);
		if (Riding() || f.Alive() || !f.keep || f.stowed || f.elite || f.t < 1.f || d > 165.f || d >= best) { continue; }
		best = d; prompt = {Verb::Carry, f.id, "Carry the body"};
	}
	// Between somebody and a thing he has set down beside them, the nearer one has the word. Otherwise a basket put down in front of a person keeps him from ever talking to them.
	Vec3 lies;
	const bool down = prompt.verb == Verb::Lift && quests.Lies(world->things[static_cast<size_t>(prompt.thing)].id, lies);
	for (size_t i = 0; i < world->things.size(); ++i)
	{
		const Thing& t = world->things[i];
		if (t.reach <= 0.f || !Near(t, stride.pos, 3200.f) || !ThingShown(i)) { continue; }
		const float d = Dist2D(ThingWay(i), stride.pos);
		if (d > t.reach || std::fabs(ThingPos(i).z - stride.pos.z) > 260.f) { continue; }
		Verb v = Verb::None;
		std::string say;
		switch (t.kind)
		{
		case ThingKind::Shrine: v = Verb::Rest; say = "Rest"; break;
		case ThingKind::HiddenShrine: if (!prog.hidden.count(t.id)) { v = Verb::Pray; say = "Pray"; } break;
		case ThingKind::Lookout: if (!prog.lookouts.count(t.id)) { v = Verb::Survey; say = "Survey the land"; } break;
		case ThingKind::RegionBell: if (!prog.Rung(RegionOfBell(t))) { const bool up = prog.RegionBeaten(RegionOfBell(t)); v = up ? Verb::Ring : Verb::Asleep; say = up ? "Ring the bell" : "The bell will not wake while its guardians stand"; } break;
		case ThingKind::Resident: v = Verb::Talk; say = quests.Talking(t.id) ? "Go on" : Sells(t) ? Greeting(StallOf(t)) : quests.Name(t); break;
		case ThingKind::Discovery: if (!prog.notes.count(t.id) || quests.Rewritten(t)) { v = Verb::Read; say = quests.Talking(t.id) ? "Go on" : t.name; } break;
		case ThingKind::Supply: v = Verb::Take; say = "Gather herbs"; break;
		case ThingKind::Source: for (int e = 0; e < kElements; ++e) { if (t.text == GetElement(static_cast<Element>(e)).id && !prog.Has(static_cast<Element>(e))) { v = Verb::Wake; say = t.name; } } break;
		case ThingKind::TrialStone: v = Verb::Trial; say = "Begin: " + t.name; break;
		case ThingKind::Berth: { const Thing* to = world->FindThing(t.text); v = Verb::Use; say = (to && to->kind == ThingKind::Berth ? "Go through: " : "Board: ") + t.name; break; }
		// What he has set down somewhere is offered to his hands above, and by nobody else.
		default: if (quests.Wants(t) && !quests.Lies(t.id, lies)) { v = Verb::Use; say = t.name; } break;
		}
		if (const FolkLock* shut = v == Verb::None || v == Verb::Talk ? nullptr : quests.Asleep(t)) { v = Verb::Asleep; say = shut->say; }
		const float score = d + (v == Verb::Asleep ? 400.f : 0.f) + (v == Verb::Talk && t.text.empty() ? 150.f : 0.f) - (v == Verb::Use || (v == Verb::Talk && down) ? 120.f : 0.f);
		if (v != Verb::None && score < best) { best = score; prompt = {v, static_cast<int>(i), say}; }
	}
	if (prompt.verb == Verb::None) { SitPrompt(); }
	if (prompt.verb == Verb::None && quests.Active("blind-spirit") && Dist2D(quests.spirit, stride.pos) < 6000.f) { prompt = {Verb::Whistle, -1, "Whistle"}; }
}

void Game::Rest(const Thing& t)
{
	if (prog.shrines.insert(t.id).second) { GiveXp(100, t.name.c_str()); }
	prog.rest = t.id;
	prog.safe = stride.pos; prog.safeYaw = stride.yaw;
	duel.Rest();
	duel.hero.heals += MoreDoses();
	taken.clear(); CraftRest();
	lures = LureRoom(); lureT = 0.f;
	Provision(t);
	for (size_t i = 0; i < live.size(); ++i) { if (!live[i].out || Dist2D(world->encounters[i].pos, stride.pos) > 4000.f) { duel.ClearFoes(static_cast<int>(i)); live[i] = Live(); prog.broken.erase(world->encounters[i].id); } }
	atShrine = t.id;
	if (quests.Active("boat-owes") && quests.Learn("hint-boat")) { Say(NoteKind::Hint, "What the Boat Still Owes", "Past the Hanging Court the aqueduct is open, and there is another shore. Somebody over there has kept the lists."); }
	PlaceFolk(false);
	// Whoever lies down in the dark gets up in the morning. Either way there is other company on the roads.
	if (prog.hour > 20.f || prog.hour < Sky::kDawn) { prog.hour = 6.5f; }
	NewNight();
	wantSave = true;
}

void Game::Interact()
{
	if (prompt.verb == Verb::Choose) { choosing = true; declined = false; return; }
	if (prompt.verb == Verb::Ward) { WardUse(); return; }
	if (prompt.verb == Verb::None || (prompt.verb != Verb::Drop && StoryUse())) { return; }
	if (prompt.verb == Verb::Whistle) { quests.Whistle(stride.pos); steps.push_back({Step::Count, stride.pos, 1.f}); return; }
	if (prompt.verb == Verb::Carry) { if (Fighter* f = duel.Find(prompt.thing)) { f->carried = true; load = f->id; steps.push_back({Step::Mount, stride.pos}); } return; }
	if (prompt.verb == Verb::Drop) { if (load >= 0) { PutDown(); } else { SetDown(true); wantSave = true; } return; }
	if (prompt.verb == Verb::Greet) { Grant(meet.who); return; }
	if (prompt.verb == Verb::Touch) { CourseTouch(prompt.thing); return; }
	if (prompt.verb == Verb::Cut || prompt.verb == Verb::Key || prompt.verb == Verb::Open || prompt.verb == Verb::Arm) { CampUse(); return; }
	if (prompt.verb == Verb::Coffer) { EastUse(); return; }
	if (CraftUse()) { return; }
	if (RoadUse()) { return; }
	if (prompt.verb == Verb::Asleep && prompt.thing < -1) { Say(NoteKind::Denied, prompt.text); return; }
	if (prompt.verb == Verb::Use && prompt.thing < -1) { Release(-2 - prompt.thing); return; }
	const Thing& t = world->things[static_cast<size_t>(prompt.thing)];
	// Talking, reading and gathering work from the saddle. Kneeling does not.
	if (Riding() && (prompt.verb == Verb::Rest || prompt.verb == Verb::Pray || prompt.verb == Verb::Trial || prompt.verb == Verb::Ring)) { StepDown(); if (Riding()) { return; } }
	switch (prompt.verb)
	{
	case Verb::Wake:
		for (int e = 0; e < kElements; ++e)
		{
			if (t.text != GetElement(static_cast<Element>(e)).id) { continue; }
			prog.elements |= 1u << e; prog.element = static_cast<Element>(e);
			ApplyLoadout(); ApplyWorld();
			events.push_back({Ev::Burst, t.pos + Vec3(0.f, 0.f, 120.f), {}, e, -1, 320.f});
			Say(NoteKind::Title, GetElement(static_cast<Element>(e)).name, std::string(GetElement(static_cast<Element>(e)).cast) + ". " + GetElement(static_cast<Element>(e)).text);
		}
		wantSave = true;
		break;
	case Verb::Rest: Rest(t); break;
	case Verb::Pray:
	{
		char b[64];
		prog.hidden.insert(t.id);
		std::snprintf(b, sizeof(b), "%d of %d hidden shrines. One skill point.", static_cast<int>(prog.hidden.size()), kHiddenShrines);
		Say(NoteKind::Reward, "Hidden shrine", b);
		GiveXp(40, "");
		wantSave = true;
		break;
	}
	case Verb::Survey: prog.lookouts.insert(t.id); GiveXp(100, t.name.c_str()); Say(NoteKind::Toast, "Map updated", "The land around this lookout is drawn."); wantSave = true; break;
	case Verb::Ring:
		prog.bells |= 1u << static_cast<int>(t.region);
		Say(NoteKind::Title, t.name, FarShore(t.region) ? (prog.FarBells() < kShoreRegions - 1 ? std::to_string(prog.FarBells()) + " of " + std::to_string(kShoreRegions - 1) + " bells answer on this shore." : "It can be heard across the strait.") : prog.OuterBells() < kShoreRegions - 1 ? std::to_string(prog.OuterBells()) + " of " + std::to_string(kShoreRegions - 1) + " bells answer." : "It can be heard across the river.");
		GiveXp(200, "Bell restored");
		quests.BellRung();
		ApplyWorld();
		wantSave = true;
		break;
	case Verb::Asleep: if (const FolkLock* shut = quests.Asleep(t)) { Say(NoteKind::Denied, t.name, shut->say); break; } Say(NoteKind::Denied, "The bell sleeps", "Defeat one of this region's guardians first."); break;
	case Verb::Talk:
	{
		std::string text = quests.ByGiver(t.id) || quests.Wants(t) || t.id == "path-keeper" ? quests.Talk(t) : quests.Speech(t);
		if (text.empty()) { text = Voice(t); }
		Say(NoteKind::Talk, quests.Name(t), text);
		if (quests.Talking(t.id)) { break; }
		// Whoever sells has the same page, and what is on it depends on who he is.
		if (Sells(t)) { const Stall s = StallOf(t); if (s.camp >= 0) { atTrader = s.id; } else { atStall = t.id; } }
		break;
	}
	case Verb::Use:
	{
		if (t.kind == ThingKind::Berth) { Board(t); break; }
		if (quests.Use(t, tideHigh) && (t.kind == ThingKind::Winch || t.kind == ThingKind::Vent))
		{
			const int silver = RepairYield(30);
			prog.wardrobe.silver += silver;
			Say(NoteKind::Toast, t.name + " works again", "Spare parts worth " + std::to_string(silver) + " silver.");
		}
		// A sign or a drawer that has something to tell tells it.
		if (const std::string tells = t.kind == ThingKind::Relic ? quests.Speech(t) : std::string(); !tells.empty()) { Say(NoteKind::Talk, t.name, tells); }
		quests.Tidy();
		if (!t.text.empty() && (t.kind == ThingKind::Evacuee || t.kind == ThingKind::Chorister)) { Say(NoteKind::Talk, t.name, t.text); }
		wantSave = true;
		break;
	}
	case Verb::Read:
	{
		bool last = true;
		Say(NoteKind::Talk, t.name, quests.Page(t, last));
		if (last && quests.Noted(t)) { GiveXp(NoteWorth(t.pos), "Discovery"); }
		wantSave = wantSave || last;
		break;
	}
	case Verb::Take:
	{
		const int cap = Doses();
		if (duel.hero.heals >= cap) { Say(NoteKind::Denied, "You are carrying enough"); break; }
		taken.insert(t.id); ++duel.hero.heals; Say(NoteKind::Toast, "Healing herbs", "One charge restored.");
		break;
	}
	case Verb::Trial: StartTrial(t); break;
	default: break;
	}
}

/** The ferry home. It leaves when both guardians of its shore have paid, and it only knows one way. */
void Game::Board(const Thing& t)
{
	const Thing* to = world->FindThing(t.text);
	// A berth that leads to another one is a way through a hill, and nobody asks for a fare there.
	if (to && to->kind == ThingKind::Berth)
	{
		if (steed.Out()) { StepDown(); if (Riding()) { return; } }
		travelTo = to->pos + YawDir(to->yaw) * 260.f; travelYaw = to->yaw; travelling = true;
		return;
	}
	int owed = 0; for (const Boss b : GetRegion(t.region).bosses) { owed += prog.Has(b) ? 0 : 1; }
	if (owed > 0 || !to) { Say(NoteKind::Denied, t.name, owed == 1 ? "It departs when full. One fare is still owed." : "It departs when full. Two fares are still owed."); return; }
	if (steed.Out()) { StepDown(); if (Riding()) { return; } }
	const bool ledger = t.id == "return-ferry" && prog.notes.count("note-manifest") > 0;
	travelTo = to->pos + YawDir(to->yaw) * 260.f; travelYaw = to->yaw + 180.f;
	travelling = true;
	Say(NoteKind::Title, t.name, ledger && !quests.Fact("ledger-home") ? "One fare, one ledger. Nobody rows. Nobody has to be told where to." : "Nobody rows. Nobody has to be told where to.");
	if (ledger) { quests.Learn("ledger-home"); }
}

void Game::StartTrial(const Thing& t)
{
	if (t.text.rfind("field-", 0) == 0) { StartField(t); return; }
	if (StartCourse(t)) { return; }
	const Weapon fires = prog.ranged != Weapon::Count ? prog.ranged : IsRanged(prog.slots[0]) ? prog.slots[0] : IsRanged(prog.slots[1]) ? prog.slots[1] : Weapon::Count;
	if (t.text == kPowderRule && fires == Weapon::Count) { Say(NoteKind::Denied, t.name, "Come back with something that fires or flies."); return; }
	trial = Trial();
	FoldRoads(true);
	trial.id = t.id;
	trial.race = t.text == "race"; trial.powder = t.text == kPowderRule;
	if (trial.powder) { const Ammo a = GetRanged(fires).ammo; trial.had = prog.quiver.Of(a); if (duel.Fill(a, 99, std::min(duel.Room(a), 10)) > 0) { trial.lent = a; } }
	trial.gap = 1.2f;
	if (trial.race)
	{
		if (t.id == "trial-crags") { trial.course = {OnLand(222.f, 960.f), OnLand(205.f, 1000.f), OnLand(196.f, 1050.f), OnLand(222.f, 1020.f), OnLand(250.f, 985.f), OnLand(237.f, 940.f)}; trial.limit = 60.f; }
		else if (const auto own = std::find_if(world->routes.begin(), world->routes.end(), [&t](const Route& r) { return r.id == t.id; }); own != world->routes.end())
		{
			// A way of its own: every mark of the route is a flag. Time to run it, to climb what rises, and to look about once, unless the route knows better.
			trial.course.assign(own->way.begin() + 1, own->way.end()); trial.limit = 30.f;
			for (size_t i = 0; i + 1 < own->way.size(); ++i) { trial.limit += Dist2D(own->way[i], own->way[i + 1]) / 320.f + std::max(0.f, own->way[i + 1].z - own->way[i].z) / 90.f; }
			if (own->limit > 0.f) { trial.limit = own->limit; }
		}
		else { const Route& r = world->routes[2]; trial.course = {r.way[2], r.way[3], r.way[4], r.way[5]}; trial.limit = 120.f; }
	}
	else { trial.limit = 240.f; }
	Say(NoteKind::Title, t.name, trial.race ? "Reach every flag before the time runs out." : trial.powder ? "Three waves of spirits. Only what flies can touch them." : "Three waves.");
}

void Game::Trials(float dt)
{
	duel.shotsOnly = trial.powder;
	duel.hung.clear();
	if (!trial.On()) { return; }
	trial.t += dt;
	const Thing* t = world->FindThing(trial.id);
	const auto End = [&](bool won, const char* why)
	{
		const std::string name = t ? t->name : trial.id;
		duel.ClearFoes(kTrialFoes);
		TakeBack();
		const std::string course = trial.source;
		const bool lent = trial.loan != Weapon::Count;
		if (won)
		{
			const bool first = prog.trials.insert(trial.id).second;
			// A field can be over in seconds, so doing it again is practice and not a living.
			if (!course.empty()) { if (!first) { GiveXp(40, name.c_str()); } }
			else GiveXp(trial.field > 0 && !first ? 40 : Progress::CostOf(prog.level) * 3 / 2 + (first ? 200 : 0), name.c_str());
			char b[64];
			std::snprintf(b, sizeof(b), "%.1f seconds", static_cast<double>(trial.t));
			Say(NoteKind::Title, name + " complete", b);
			if (trial.powder && first) { Hand(Weapon::RainBell, 10, "A gun that rings, from someone who is no longer there to fire it."); }
			wantSave = true;
			if (trial.field > 0) { FieldDone(static_cast<Element>(trial.field - 1)); }
			// Whoever wins before he has been asked has been asked by it.
			if (!course.empty()) { quests.Start(course); quests.Tidy(); }
		}
		else { Say(NoteKind::Denied, name, why); }
		trial = Trial();
		if (lent) { ApplyLoadout(); }
	};
	if (trial.t > trial.limit) { End(false, "Out of time."); return; }
	if (trial.field > 0)
	{
		const int how = FieldTick();
		if (how != 0) { End(how > 0, "The river had the better of it."); }
		else if (t && Dist2D(stride.pos, t->pos) > 9000.f) { End(false, "You left the field."); }
		return;
	}
	if (!trial.source.empty() && trial.waves.empty())
	{
		std::string why;
		const int how = CourseTick(dt, why);
		if (how != 0) { End(how > 0, why.c_str()); }
		return;
	}
	if (trial.race)
	{
		const Vec3& f = trial.course[trial.mark];
		if (Dist2D(stride.pos, f) < 500.f && std::fabs(stride.pos.z - f.z) < 350.f) { if (++trial.mark >= trial.course.size()) { End(true, ""); return; } Say(NoteKind::Toast, "Flag " + std::to_string(trial.mark), std::to_string(trial.course.size() - trial.mark) + " to go"); }
		return;
	}
	if (t && Dist2D(stride.pos, t->pos) > 5000.f) { End(false, "You left the ring."); return; }
	int alive = 0;
	for (const Fighter& f : duel.foes) { alive += f.encounter == kTrialFoes && f.Alive() ? 1 : 0; }
	if (alive > 0 || !t) { return; }
	if ((trial.gap -= dt) > 0.f) { return; }
	trial.gap = 1.6f;
	if (trial.wave >= 3) { End(true, ""); return; }
	static const Foe waves[kRegions][3][3] = {
		{{Foe::Watchman, Foe::Watchman, Foe::Count}, {Foe::Halberdier, Foe::Slinger, Foe::Watchman}, {Foe::Bulwark, Foe::Watchman, Foe::Count}},
		{{Foe::Hound, Foe::Hound, Foe::Count}, {Foe::Veiled, Foe::Slinger, Foe::Hound}, {Foe::Veiled, Foe::Veiled, Foe::Chanter}},
		{{Foe::Husk, Foe::Husk, Foe::Husk}, {Foe::Halberdier, Foe::Slinger, Foe::Husk}, {Foe::Bulwark, Foe::Husk, Foe::Husk}},
		{{Foe::Chanter, Foe::Husk, Foe::Count}, {Foe::Halberdier, Foe::Halberdier, Foe::Count}, {Foe::Bulwark, Foe::Chanter, Foe::Count}},
		{{Foe::Watchman, Foe::Chanter, Foe::Count}, {Foe::Veiled, Foe::Veiled, Foe::Count}, {Foe::Bulwark, Foe::Slinger, Foe::Veiled}},
		{{Foe::Veiled, Foe::Halberdier, Foe::Count}, {Foe::Bulwark, Foe::Chanter, Foe::Count}, {Foe::Bulwark, Foe::Bulwark, Foe::Count}},
		// The second shore: the same soldiers, one more of them each time.
		{{Foe::Watchman, Foe::Slinger, Foe::Watchman}, {Foe::Veiled, Foe::Slinger, Foe::Slinger}, {Foe::Bulwark, Foe::Veiled, Foe::Slinger}},
		{{Foe::Hound, Foe::Hound, Foe::Watchman}, {Foe::Halberdier, Foe::Slinger, Foe::Halberdier}, {Foe::Bulwark, Foe::Halberdier, Foe::Slinger}},
		{{Foe::Husk, Foe::Husk, Foe::Watchman}, {Foe::Bulwark, Foe::Husk, Foe::Slinger}, {Foe::Bulwark, Foe::Bulwark, Foe::Chanter}},
		{{Foe::Hound, Foe::Hound, Foe::Hound}, {Foe::Veiled, Foe::Chanter, Foe::Hound}, {Foe::Halberdier, Foe::Veiled, Foe::Chanter}},
		{{Foe::Slinger, Foe::Watchman, Foe::Slinger}, {Foe::Halberdier, Foe::Halberdier, Foe::Slinger}, {Foe::Bulwark, Foe::Halberdier, Foe::Slinger}},
		{{Foe::Watchman, Foe::Watchman, Foe::Chanter}, {Foe::Veiled, Foe::Veiled, Foe::Watchman}, {Foe::Bulwark, Foe::Veiled, Foe::Chanter}}};
	static const Foe powder[3][3] = {{Foe::Husk, Foe::Husk, Foe::Count}, {Foe::Watchman, Foe::Musketeer, Foe::Count}, {Foe::Musketeer, Foe::Bulwark, Foe::Husk}};
	int k = 0;
	const Foe* const own = trial.powder ? powder[trial.wave] : waves[static_cast<int>(t->region)][trial.wave];
	const std::vector<Foe> coming = trial.waves.empty() ? std::vector<Foe>(own, own + 3) : trial.waves[static_cast<size_t>(trial.wave)];
	const float apart = 360.f / static_cast<float>(std::max<size_t>(coming.size(), 1));
	for (const Foe kind : coming)
	{
		if (kind == Foe::Count) { continue; }
		Vec3 p = stride.pos;
		for (int n = 0; n < 18; ++n)
		{
			const Vec3 q = t->pos + YawDir(apart * static_cast<float>(k) + 40.f + 20.f * static_cast<float>(n)) * (620.f - 25.f * static_cast<float>(n));
			const float z = probe->Ground(q + Vec3(0.f, 0.f, 150.f), 420.f);
			if (z > -1e8f && probe->Free({q.x, q.y, z + 20.f}, 34.f, 150.f)) { p = {q.x, q.y, z}; break; }
		}
		const int id = duel.AddFoe(kind, p, DirYaw(stride.pos - p), kTrialFoes, Scale());
		duel.Find(id)->aware = true;
		++k;
	}
	++trial.wave;
	Say(NoteKind::Toast, "Wave " + std::to_string(trial.wave), "");
}

/** Pursuit, the Lantern and Scavenger all reveal things that are already in the world. */
void Game::Tracks(float dt)
{
	lanternT = std::max(0.f, lanternT - dt);
	if ((tracksT -= dt) > 0.f) { return; }
	tracksT = 0.5f;
	prints.clear(); revealed.clear();
	if (quests.Active("nine-bells") && (book.Has(Ability::Pursuit) || lanternT > 0.f))
	{
		const Thing* from = world->FindThing("hunter");
		Vec3 to = quests.Markers("nine-bells").empty() ? stride.pos : quests.Markers("nine-bells")[0];
		const float len = Dist2D(from->pos, to);
		for (float s = 0.f; s < len; s += 260.f)
		{
			const Vec3 dir = Norm(Flat(to - from->pos)), p = from->pos + dir * s + YawRight(DirYaw(dir)) * (900.f * std::sin(s * 0.0011f));
			if (Dist2D(p, stride.pos) > TrailSight()) { continue; }
			prints.push_back({p.x, p.y, World::Height(p.x, p.y)});
		}
	}
	// From one sign of a hunted thing towards the next. The first stretch anyone can read, and the whole way with the ability or the lantern.
	for (const QuestDef& d : quests.defs)
	{
		const QuestStep* s = quests.Now(d);
		if (!s || s->goal != Goal::Hunt) { continue; }
		const size_t read = quests.State(d.id)->got.size();
		const Thing* from = read > 0 && read <= s->targets.size() ? world->FindThing(s->targets[read - 1]) : nullptr;
		if (!from) { continue; }
		const Thing* next = read < s->targets.size() ? world->FindThing(s->targets[read]) : nullptr;
		const std::vector<Vec3> lair = quests.Markers(d.id);
		if (!next && lair.empty()) { continue; }
		const Vec3 to = next ? next->pos : lair[0], dir = Norm(Flat(to - from->pos));
		const float len = Dist2D(from->pos, to), seen = book.Has(Ability::Pursuit) || lanternT > 0.f ? len : std::min(len, 3000.f);
		for (float along = 240.f; along < seen; along += 240.f)
		{
			// It does not walk straight, and at both ends the line is where it has to be.
			const Vec3 p = from->pos + dir * along + YawRight(DirYaw(dir)) * (std::min(700.f, len * 0.12f) * std::sin(along / len * 2.f * kPi));
			const float z = World::Height(p.x, p.y);
			if (Dist2D(p, stride.pos) < 6000.f && z > World::WaterAt(p.x, p.y)) { prints.push_back({p.x, p.y, z}); }
		}
	}
	Waymarks();
	PatrolTracks();
	if (book.Has(Ability::Scavenger) && duel.hero.heals <= 1)
	{
		for (size_t i = 0; i < world->things.size(); ++i) { const Thing& t = world->things[i]; if (t.kind == ThingKind::Supply && !taken.count(t.id) && Dist(t.pos, stride.pos) < 6000.f) { revealed.push_back(static_cast<int>(i)); } }
	}
}

/** A held key opens a wheel and slows the world. Letting go chooses what the pointer rests on. */
void Game::Wheel(float dt, const Pad& pad)
{
	(void)dt;
	const bool can = phase == Phase::Play && duel.hero.act != Act::Dead && !choosing;
	if (pad.wheel != 0 && can)
	{
		if (wheel != pad.wheel) { wheel = pad.wheel; wheelX = wheelY = 0.f; wheelPick = -1; }
		wheelX += pad.pointX / 130.f; wheelY += pad.pointY / 130.f;
		const float l = std::sqrt(wheelX * wheelX + wheelY * wheelY);
		if (l > 1.f) { wheelX /= l; wheelY /= l; }
		if (l > 0.38f) { wheelPick = static_cast<int>(std::floor(std::atan2(wheelX, wheelY) / (2.f * kPi) * static_cast<float>(kSectors) + 0.5f + static_cast<float>(kSectors))) % kSectors; }
		return;
	}
	if (wheel == 0) { return; }
	const int was = wheel, pick = wheelPick;
	wheel = 0; wheelPick = -1;
	// The second form closes the wheel as well: that is a cast, and no choice.
	if (pick < 0 || !can || pad.cast) { return; }
	if (was == 1)
	{
		const Element e = static_cast<Element>(pick);
		if (!prog.Has(e)) { Say(NoteKind::Denied, std::string(GetElement(e).name) + " still sleeps", GetElement(e).where); return; }
		prog.element = e; ApplyLoadout();
		return;
	}
	if (pick == kDismiss) { if (Riding()) { StepDown(); } if (!Riding()) { steed.Leave(); } return; }
	if (pick >= kMounts) { return; }
	const Mount m = static_cast<Mount>(pick);
	if (!prog.Has(m)) { Say(NoteKind::Denied, std::string(GetMount(m).name) + " does not know you yet", GetMount(m).where); return; }
	if (Riding() && steed.who != m)
	{
		if (stride.Pace() > 700.f) { prog.mount = m; Say(NoteKind::Toast, std::string(GetMount(m).name) + " is next", "Slow down to change mounts."); return; }
		StepDown();
	}
	prog.mount = m;
	if (Riding()) { return; }
	Whistle();                       // which sends the other one off, once it is sure that this one can come
}

void Game::RideKey()
{
	const Hero& h = duel.hero;
	if (h.warping || phase != Phase::Play) { return; }
	if (Riding()) { StepDown(); return; }
	// In the moment after a running dismount she is still at hand, and the key is a whistle all the same.
	if (homeT > 3.f && SendHome()) { return; }
	if (steed.Near(stride.pos) && steed.state != Ride::Leaving)
	{
		if (trial.On()) { Say(NoteKind::Denied, std::string(GetMount(steed.who).name) + " waits here", "This trial is run on foot."); return; }
		// Beside her the key means one thing. A press in mid-step is kept for a moment.
		if (stride.grounded && !stride.Busy() && (h.act == Act::Free || h.act == Act::Guard || h.act == Act::Attack || Aiming())) { mountT = 0.f; MountUp(); }
		else if (mountT <= 0.f) { mountT = 0.5f; }
		return;
	}
	Whistle();
}

/** One whistle, one horse. When she cannot come, the reason is said out loud. */
void Game::Whistle()
{
	const MountDef& m = GetMount(prog.mount);
	const std::string name = m.name;
	const auto No = [&](const char* why) { Say(NoteKind::Denied, name + " cannot come", why); };
	if (duel.boss.Active() && !RidesInto(duel.boss.id)) { No("No animal crosses into a bell's arena. It waits outside."); return; }
	if (trial.On()) { No("This trial is run on foot."); return; }
	if (stride.gait == Gait::Swim) { No("Find dry ground first."); return; }
	// The one that was sent on ahead goes, unless it is another that is wanted now.
	if (steed.who == prog.mount && SendHome()) { return; }
	if (steed.state == Ride::Coming && steed.who == prog.mount && steed.t < 2.f) { return; }
	steps.push_back({Step::Call, stride.pos, 1.f});
	noise = std::max(noise, 2000.f);
	prog.post.clear();
	Vec3 spot;
	bool reach = false;
	const float water = World::Height(stride.pos.x, stride.pos.y) > WaterLevel(stride.pos) ? -1e9f : WaterLevel(stride.pos);
	if (!Steed::FindSpot(*world, *probe, stride.pos, lens.yaw, water, spot, reach, ShyOf(prog.mount) | ST_Ice)) { No("There is no open ground near enough."); return; }
	if (steed.Out() && steed.who != prog.mount) { SendOff(); }
	if (guest.who == prog.mount && guest.Out() && !meet.On()) { steed = guest; steed.Wait(guest.pos, guest.yaw); guest.Reset(); }   // called back on its way out
	steed.who = prog.mount;
	steed.haste = 1.f + Perk(PerkKind::CloseAtHeel);
	steed.Come(*world, *probe, spot, lens.yaw, water, !reach);
	if (!prog.called) { prog.called = true; wantSave = true; }
	if (!reach)
	{
		char b[80];
		std::snprintf(b, sizeof(b), "The nearest open ground is %d m away.", static_cast<int>(Dist2D(spot, stride.pos) / 100.f + 0.5f));
		Say(NoteKind::Toast, name + " waits in the street", b);
	}
}

void Game::MountUp()
{
	const Vec3 at = steed.pos;
	if (!probe->Free(at + Vec3(0.f, 0.f, 30.f), 34.f, 195.f)) { Say(NoteKind::Denied, "There is no room to mount here", ""); return; }
	const MountDef& m = GetMount(steed.who);
	Hero& h = duel.hero;
	if (h.act == Act::Guard || h.act == Act::Attack || Aiming()) { h.act = Act::Free; h.t = 0.f; h.mv = nullptr; }
	h.vel = h.push = {};
	h.warping = true; h.warpFrom = stride.pos; h.warpTo = at; h.warpT = 0.f; h.warpSpan = prog.wardrobe.Two(ArmorSet::Dunehide) ? 0.24f : 0.38f; h.warpArc = 0.f;
	const Vec3 rush = RunningStart();
	const float facing = steed.yaw;
	swing = 0.f; homeT = 0.f; prog.post.clear();
	if (Len(rush) > 1.f)
	{
		// She comes round while Ren swings up, and is already moving when the seat is found.
		swingTo = DirYaw(rush); swing = Wrap180(swingTo - facing); h.warpSpan = std::min(h.warpSpan, 0.22f + std::fabs(swing) * 0.0008f);
	}
	steed.state = Ride::Ridden; steed.t = 0.f; steed.marked = false; steed.vel = {};
	// The jump perk is about height, and height goes with the square of the speed.
	stride.Saddle(at, Wrap180(facing + swing), m.canter, m.gallop * (1.f + Perk(PerkKind::LongGallop)), m.turn * (1.f + Perk(PerkKind::LightRein)), m.jump * std::sqrt(1.f + Perk(PerkKind::HighGirth)), rush, steed.who);
	stride.pos = h.warpFrom;
	dry = at;
	lock.Release();
}

void Game::StepDown()
{
	Hero& h = duel.hero;
	if (!Riding() || h.warping || !stride.grounded) { return; }
	const Vec3 at = stride.pos, ahead = YawDir(stride.yaw), left = YawRight(stride.yaw) * -1.f;
	const float facing = stride.yaw, pace = stride.Pace();
	const auto Room = [&](Vec3& q)
	{
		const float z = probe->Ground(q + Vec3(0.f, 0.f, 80.f), 220.f);
		if (z < -1e8f || std::fabs(z - at.z) > 75.f || !probe->Free({q.x, q.y, z + 14.f}, 32.f, 164.f) || probe->Ray(at + Vec3(0.f, 0.f, 130.f), q + Vec3(0.f, 0.f, 130.f)).hit) { return false; }
		q.z = z;
		return true;
	};
	const bool rolling = pace > 480.f;
	Vec3 spot = at;
	bool ok = false;
	for (const Vec3& off : {left * 112.f, left * -112.f, ahead * -190.f, left * 160.f, left * -160.f})
	{
		Vec3 q = at + off + ahead * (rolling ? 60.f : 0.f);
		if (Room(q)) { spot = q; ok = true; break; }
	}
	h.warping = true; h.warpFrom = at + Vec3(0.f, 0.f, 60.f); h.warpTo = spot; h.warpT = 0.f; h.warpSpan = rolling ? 0.18f : 0.36f; h.warpArc = 26.f;
	stride.Unsaddle(at, facing, rolling ? ahead * 640.f : Vec3());
	if (rolling) { steed.Halt(at, facing, ahead * (pace * 0.85f)); } else { steed.Wait(at, facing); }
	if (!ok) { steed.Leave(); }
	homeT = rolling ? 5.f : 0.f;
}

/** Off the horse at once, wherever that is. She turns up at `horse`. */
void Game::Unseat(const Vec3& horse, float facing)
{
	const bool was = Riding();
	steed.Wait(horse, facing);
	if (was && stride.Riding()) { const Vec3 v = Flat(stride.vel); stride.Unsaddle(stride.pos, stride.yaw, Len2D(v) > 640.f ? Norm(v) * 640.f : v); }
}

bool Game::SaddleStrike()
{
	int id = -1;
	const bool flies = book.Has(Ability::FlyingExit);
	const auto Fits = [&](const Fighter& f) { return Dist(f.pos, stride.pos) < 1000.f || (flies && Dist(f.pos, stride.pos) < 1450.f && f.pos.z - probe->Ground(f.pos + Vec3(0.f, 0.f, 40.f), 200.f) < 60.f); };
	if (const Fighter* f = duel.Find(lock.id)) { if (f->Alive() && Fits(*f)) { id = f->id; } }
	float low = 1e9f;
	for (const Fighter& f : duel.foes)
	{
		if (id >= 0 || !f.Alive() || f.act == Act::Dormant || (f.hidden && f.reveal <= 0.f && !f.aware)) { continue; }
		const float d = Dist(f.pos, stride.pos), off = std::fabs(Wrap180(DirYaw(f.pos - stride.pos) - lens.yaw));
		if (off > (flies ? 60.f : 42.f) || (d > 900.f && !(flies && Fits(f)))) { continue; }
		if (d + off * 8.f < low) { low = d + off * 8.f; id = f.id; }
	}
	const Vec3 at = stride.pos;
	const float facing = stride.yaw, pace = stride.Pace();
	if (id < 0 || !duel.SaddleStrike(id, pace)) { duel.events.push_back({Ev::Deny, at, {}, 0, 0, 0.f, "no target"}); return false; }
	stride.Unsaddle(at, duel.hero.yaw, {});
	if (pace > 300.f) { steed.Halt(at, facing, YawDir(facing) * (pace * 0.8f)); } else { steed.Wait(at, facing); }
	return true;
}

void Game::Steeds(float dt)
{
	const Hero& h = duel.hero;
	homeT = std::max(0.f, homeT - dt);
	Posted();
	if (Riding())
	{
		if (!stride.Riding()) { const Vec3 p = dry; steed.Wait(p, steed.yaw); Say(NoteKind::Toast, std::string(GetMount(steed.who).name) + " will not swim", "Waiting where the ground is dry."); }
		else if (h.act == Act::Dead) { Unseat(stride.pos, stride.yaw); steed.Leave(); }
		else if (h.act == Act::GuardBroken || h.act == Act::Reel || h.act == Act::Lifted || h.act == Act::Suspended || h.act == Act::Exposed) { const Vec3 p = stride.pos; const float y = stride.yaw; Unseat(p, y); if (!duel.boss.Active() || !RidesInto(duel.boss.id)) { steed.Leave(); } }
		else
		{
			duel.hero.vel = duel.hero.push = {};
			if (!h.warping) { steed.pos = stride.pos; steed.yaw = stride.yaw; steed.vel = stride.vel; steed.turn = stride.Turning(); }
			steed.t += dt;
			const float w = WaterLevel(stride.pos);
			if (stride.grounded && (stride.pos.z > w - 20.f || World::Height(stride.pos.x, stride.pos.y) > w) && world->LooseUnder(stride.pos) < 0) { dry = stride.pos; }
			if ((crowdT -= dt) <= 0.f)
			{
				// People in the way, so she goes at their pace.
				crowdT = 0.25f;
				int n = 0;
				for (size_t i = 0; i < world->things.size(); ++i)
				{
					const Thing& t = world->things[i];
					if (t.kind == ThingKind::Resident && t.look < 20 && folk[i].mood != Folk::Mood::Part && Near(t, stride.pos, 900.f) && Dist(ThingPos(i), stride.pos) < 800.f) { ++n; }
				}
				crowd = n >= 3 ? 540.f : 1e9f;
			}
		}
	}
	else { crowd = 1e9f; }
	const Ride before = steed.state;
	steed.Tick(dt, *world, *probe, stride.pos);
	// One that waits to be met does not wander off because she is slow to come. Meetings says when it has been left behind.
	guest.Tick(dt, *world, *probe, meet.On() ? guest.pos : stride.pos);
	if (phase == Phase::Play) { Meetings(dt); }
	if (before == Ride::Coming && steed.state == Ride::Waiting) { steps.push_back({Step::Rear, steed.pos, static_cast<float>(steed.who)}); }
	// A standing horse is solid enough to walk round, whoever it belongs to.
	for (const Steed* s : {&steed, &guest})
	{
		if (s->state != Ride::Waiting || h.warping) { continue; }
		const Vec3 o = Flat(stride.pos - s->pos), a = YawDir(s->yaw), r = YawRight(s->yaw);
		const float x = Dot(o, a), y = Dot(o, r), dx = std::max(std::fabs(x) - 70.f, 0.f), d = std::sqrt(dx * dx + y * y);
		if (d < 78.f && std::fabs(stride.pos.z - s->pos.z) < 150.f) { const Vec3 out = Norm(r * y + a * (x > 0.f ? dx : -dx), r); brush += out * std::min((78.f - d) * 14.f, 560.f); }
	}
}

void Game::Weather(float dt)
{
	if (!tideHigh && tideLeft > 20.f && tideLeft - dt <= 20.f && here == Region::DrownedHarbor && (footing.on == Going::Shallow || footing.on == Going::Mud)) { Say(NoteKind::Hint, "The tide is turning", "The shallows drown in twenty seconds."); }
	tideLeft -= dt;
	// The Low-Water Ring keeps its name: for a duel in the cove the sea turns back, and stays back.
	const bool pans = here == Region::MirrorCoast && World::TideShare(stride.pos.x, stride.pos.y) > 0.5f;
	if (pans && duel.boss.Active()) { tideLeft = tideHigh ? 0.f : std::max(tideLeft, 20.f); }
	if (tideLeft <= 0.f)
	{
		tideHigh = !tideHigh;
		tideLeft = tideHigh ? kHighTide : kLowTide;
		if (tideHigh) { quests.TideRose(); }
		if (Dist2D(stride.pos, World::Centre(Region::DrownedHarbor)) < 40000.f) { Say(NoteKind::Toast, tideHigh ? "The tide is in" : "The tide is out", tideHigh ? "The docks are awash for a minute." : "The dock lamps can be lit."); }
		else if (pans) { Say(NoteKind::Toast, tideHigh ? "The tide is in" : "The tide is out", tideHigh ? "The pans are under water for a minute." : "The sand can be walked for a minute and a half."); }
		world->SetLayer(Layer::TideHigh, tideHigh);
	}
	// Gusts sweep the high places. Grounded or braced, Ren keeps their feet.
	gustT -= dt;
	const bool high = (here == Region::WhiteCrown || here == Region::HangingCourt) && stride.pos.z > 20000.f;
	const float a = static_cast<float>(static_cast<int>(clock / 11.0)) * 77.f;
	if (gustT < 0.f && high) { const float k = std::sin(Clamp01(-gustT / 2.2f) * 3.14159f); wind = YawDir(a) * (620.f * k); }
	else { wind = {}; }
	vane = a;
	if (here == Region::OchreExpanse)
	{
		// The desert wind keeps hours: five and a half seconds of calm, three and a half of storm, and it comes from three quarters in turn.
		const double turn = clock / 9.0;
		const float t = static_cast<float>(turn - std::floor(turn)) * 9.f;
		vane = kDesertWinds[static_cast<int>(std::floor(turn)) % 3];
		if (t >= 5.5f && t - dt < 5.5f) { duel.events.push_back({Ev::PropHit, stride.pos, {}, 0, 0, stride.pos.z > kDesertHigh ? 1.f : 0.35f, "gust"}); }
		if (t > 5.5f && stride.pos.z > kDesertHigh) { wind = YawDir(vane) * (kDesertGale * std::min(1.f, 2.4f * std::sin((t - 5.5f) / 3.5f * 3.14159f))); }
	}
	if (gustT < -2.2f) { gustT = 8.8f; }
	if (stride.braced) { wind = {}; }
}

float Game::WaterLevel(const Vec3& p) const
{
	const float base = World::WaterAt(p.x, p.y);
	return tideHigh && base < 1.f ? base + kTideRise * World::TideShare(p.x, p.y) : base;
}

bool Game::MapSeen(const Vec3& p) const
{
	for (const Vec3& e : MapEyes()) { if (Dist2D(e, p) < e.z) { return true; } }
	return false;
}
std::vector<Vec3> Game::MapEyes() const
{
	std::vector<Vec3> out{{stride.pos.x, stride.pos.y, 12000.f}};
	for (const std::string& id : prog.lookouts) { if (const Thing* t = world->FindThing(id)) { out.push_back({t->pos.x, t->pos.y, Survey(48000.f)}); } }
	for (const std::string& id : prog.shrines) { if (const Thing* t = world->FindThing(id)) { out.push_back({t->pos.x, t->pos.y, 20000.f}); } }
	for (size_t i = 0; i < world->crafts.size(); ++i) { const Craftwork& c = world->crafts[i]; if (c.kind == CraftKind::Beacon && CraftDone(i)) { out.push_back({c.pos.x, c.pos.y, Survey(30000.f)}); } }
	ToldOf(out);
	return out;
}

Vec3 Game::Ferry() const
{
	const float t = phase == Phase::Intro ? phaseT : 7.f + (phase == Phase::Title ? 0.f : static_cast<float>(std::min(clock, 1.0e6)));
	return Mix(world->ferryFrom, world->ferryTo, Smooth(0.f, 150.f, t));
}

bool Game::AtRest(Vec3& p, float& yaw) const
{
	const Thing* s = world->FindThing(prog.rest);
	if (!s) { return false; }
	p = s->pos + YawDir(s->yaw) * 260.f; yaw = s->yaw + 180.f;
	const float z = probe->Ground(p + Vec3(0.f, 0.f, 200.f), 900.f);
	if (z > -1e8f) { p.z = z; }
	return true;
}

void Game::Respawn()
{
	const int fell = lastBoss;
	duel.EndBoss();
	duel.StandDown();          // whoever felled her: her weapon is down, and her arrows are back with her
	FoldRoads(true); quiet = std::max(quiet, 60.f);
	duel.ClearFoes();
	duel.shots.clear(); duel.lodged.clear(); duel.later.clear(); duel.allies.clear();
	for (Live& l : live) { l = Live(); }
	TakeBack();
	taken.clear(); trial = Trial(); postBoss = false; quests.timed.clear(); quests.course.clear();
	ApplyLoadout();            // a bow that was only lent is gone
	// Whatever was under way begins again from its last good place.
	quests.runs.clear(); quests.hands.clear(); quests.handsFor.clear();
	duel.Rest();
	duel.hero.heals += MoreDoses();
	duel.hero.act = Act::Free; duel.hero.charges = 0;
	stride.landDamage = 0.f;
	Vec3 p = prog.safe;
	float yaw = prog.safeYaw;
	if (fell >= 0) { const Arena& a = world->arenas[fell]; p = a.gate; yaw = DirYaw(a.pos - a.gate); if (prog.Has(a.boss)) { rematch = fell; } }
	else { AtRest(p, yaw); }
	const float z = probe->Ground(p + Vec3(0.f, 0.f, 200.f), 900.f);
	if (z > -1e8f) { p.z = z; }
	lastBoss = -1;
	Place(Roomy(p), yaw);
	phase = Phase::Play; phaseT = 0.f;
	wantSave = true;
}

Vec3 Game::HeroVelocity() const { return stride.vel * (stride.grounded ? duel.MotionScale() : 1.f) + HeroExtra(); }

/** He has set foot on the second shore. Only the first time counts. */
void Game::Landed()
{
	if (!quests.Learn("crossed")) { return; }
	prog.Cross();   // two skill points, once
	wantSave = true;
}

void Game::Tick(float dt, const Pad& pad)
{
	steps.clear();
	placed = false;
	noise = 0.f;
	clock += static_cast<double>(dt);
	phaseT += dt;
	if (phase == Phase::Title) { return; }
	if (phase == Phase::Intro)
	{
		static const struct { float at; NoteKind kind; const char* a; const char* b; } beats[] = {
			{0.6f, NoteKind::Talk, "", "Seven years since the river took her."}, {2.6f, NoteKind::Talk, "Your sister", "Ren, why are you on that side?"}, {5.4f, NoteKind::Title, "", "A bronze bell tolls over Crownreach."}};
		while (spoke < 3 && phaseT >= beats[spoke].at) { Say(beats[spoke].kind, beats[spoke].a, beats[spoke].b); if (spoke == 2) { events.push_back({Ev::Telegraph, world->arenas[0].pos, {}, static_cast<int>(Cue::LowBell), 0, 0.f, "toll"}); } ++spoke; }
		const Vec3 to = Ferry() - stride.pos;
		lens.yaw = Wrap180(lens.yaw + Wrap180(DirYaw(to) - lens.yaw) * (1.f - std::exp(-2.f * dt)));
		LensInput li; li.feet = stride.pos;
		lens.Tick(dt, li, *probe, view);
		if (phaseT > 6.6f || pad.jump || pad.interact) { SkipIntro(); }
		return;
	}
	prog.seconds += static_cast<double>(dt);
	Weather(dt);
	Skies(dt);

	const bool dead = duel.hero.act == Act::Dead;
	if (phase == Phase::Dead && phaseT > 3.0f) { Respawn(); return; }

	// Movement first, so combat reads this frame's stance.
	const Hero& hero = duel.hero;
	Wheel(dt, pad);
	if (pad.mount && !dead) { mountT = 0.f; RideKey(); }
	else if (mountT > 0.f) { mountT -= dt; if (dead || Riding() || !steed.Near(stride.pos)) { mountT = 0.f; } else if (mountT > 0.f) { RideKey(); } }
	if (pad.takedown && !dead && Riding() && !hero.warping) { SaddleStrike(); }
	Shade(dt, pad);
	const bool riding = stride.Riding();
	const bool lockIn = lock.id >= 0;
	StrideInput si;
	si.move = dead ? Vec3() : pad.move; si.aimYaw = lens.yaw; si.aimPitch = lens.pitch;
	si.sprint = pad.sprint; si.jump = pad.jump; si.jumpHeld = pad.jumpHeld; si.drop = pad.slide; si.dropHeld = pad.slideHeld; si.guardHeld = pad.guard;
	const bool air = stride.Airborne();
	si.dash = (pad.dodge && (air || riding)) || (pad.roll && air);
	si.hook = pad.echo && air && !lockIn && book.Has(Ability::SkyHook);
	si.control = dead ? 0.f : riding ? 1.f : hero.control;
	si.crowd = crowd * (pad.sprint ? 1.75f : 1.f);
	if (riding) { Reining(si); }
	// A leap puts an end to loading, but nobody climbs with a drawn bow.
	si.canTraverse = !dead && (hero.act == Act::Free || hero.act == Act::Guard || (hero.act == Act::Reload && (pad.jump || pad.slide)));
	si.water = WaterLevel(stride.pos);
	if (World::Height(stride.pos.x, stride.pos.y) > si.water) { si.water = -1e9f; }
	si.wind = wind;
	// A gale carries nobody faster than it blows itself.
	if (Len(wind) > 700.f) { si.wind = wind * Clamp01((kDesertSpeed - Dot(stride.vel, Norm(wind))) / 200.f); }
	si.stand = hero.act != Act::Free && hero.act != Act::Guard && hero.act != Act::Slay && hero.act != Act::Heal && !Aiming();
	if (riding && Aiming()) { si.move = Rein(si.move); }
	if (load >= 0) { si.sprint = si.jump = si.drop = false; }
	if (!quests.hands.empty()) { si.sprint = si.drop = si.dash = si.hook = si.canTraverse = false; }
	si.runScale = load >= 0 ? 0.42f : !quests.hands.empty() ? 0.78f : duel.InFight() && lockIn ? 0.92f : 1.f;
	if (hero.chill > 0.f) { si.runScale *= 0.8f; }
	Lend(si);
	footing.Tick(dt, steed.who, riding, stride, si);
	const float puff = riding ? footing.Breathe(dt, stride.Pace(), GetMount(steed.who).gallop) : -1.f;
	if (hero.snare > 0.f) { si.runScale *= 0.6f; si.crowd = std::min(si.crowd, 560.f); }
	const Wardrobe& worn = prog.wardrobe;
	si.gripScale = (worn.Two(ArmorSet::Mossweave) ? 1.35f : 1.f) / (1.f - Perk(PerkKind::Grip));
	si.wade = worn.Two(ArmorSet::ReefGuard) ? 0.85f : 0.5f;
	si.sneak = worn.Two(ArmorSet::Sumikage) ? 1.3f : 1.f;
	si.landScale = (worn.Two(ArmorSet::HighSilk) ? 0.6f : 1.f) * (1.f - Perk(PerkKind::SureFall));
	hush = std::max(0.f, hush - dt);
	const float muffled = Muffle();
	duel.hero.wading = !stride.Riding() && si.water - stride.pos.z > 25.f;
	if (hero.warping)
	{
		const float k = Clamp01(hero.warpT / std::max(hero.warpSpan, 0.01f));
		stride.pos = Mix(hero.warpFrom, hero.warpTo, k) + Vec3(0.f, 0.f, hero.warpArc * 4.f * k * (1.f - k));
		if (riding && swing != 0.f) { stride.yaw = Wrap180(swingTo - swing * (1.f - Smooth(0.f, 1.f, k))); }
		if (stride.gait != Gait::Roll) { stride.vel = {}; }
		placed = true;
	}
	else { Haul(dt); if (swing != 0.f) { stride.yaw = swingTo; swing = 0.f; } stride.Tick(dt, si); }
	if (riding && stride.reins.pivot > 0.f && lock.id < 0 && std::fabs(pad.turn) < 0.01f) { lens.yaw = Wrap180(lens.yaw + Wrap180(stride.reins.way - lens.yaw) * (1.f - std::exp(-3.5f * dt))); }
	for (const StepEvent& e : stride.events)
	{
		steps.push_back(e);
		if (e.type == Step::PerfectRoll && book.Has(Ability::SecondWind)) { duel.RefreshDodge(); }
		if (e.type == Step::HardLand) { lens.Shake(0.35f); }
		if (e.type == Step::Balk) { Say(NoteKind::Denied, std::string(GetMount(steed.who).name) + " will not go on", Refusal(static_cast<uint32_t>(e.v) & ST_Scree ? Going::Scree : Going::Trail)); }
		if (e.type == Step::WallKick && worn.Four(ArmorSet::HighSilk)) { duel.hero.dive = 2.5f; }
		if (e.type == Step::Land && worn.Four(ArmorSet::Mossweave) && (stride.floorTags & ST_Beam)) { hush = 1.2f; }
		float loud = e.type == Step::HardLand ? 1000.f : e.type == Step::Roll || e.type == Step::Land ? 480.f : e.type == Step::Slide ? 420.f : 0.f;
		loud *= (riding ? HabitOf(steed.who).loud * 1.6f : worn.Loudness() * (worn.Two(ArmorSet::HighSilk) ? 0.6f : 1.f) * (1.f - Perk(PerkKind::SoftLanding))) * muffled;
		if ((e.type == Step::Land || e.type == Step::Roll) && e.v > 0.f && e.v <= 1100.f && book.Has(Ability::SilentFall) && SoftGround()) { loud = 0.f; }
		if (e.type == Step::HardLand && !riding && Perk(PerkKind::HardLanding) > 0.f) { duel.hero.pos = stride.pos; duel.Quake(stride.pos, Perk(PerkKind::HardLanding)); }
		// Throwing her weight and the horse's to one side shakes a cord loose.
		if (e.type == Step::Slide && riding && worn.Four(ArmorSet::Dunehide) && hero.snare > 0.f) { duel.hero.snare = 0.f; duel.events.push_back({Ev::Deflect, stride.pos + Vec3(0.f, 0.f, 60.f), YawRight(stride.yaw), 0, 0, 0.f, ""}); }
		if (loud > 0.f && hush <= 0.f) { duel.noises.push_back({stride.pos, loud}); }
	}
	stride.events.clear();
	if (puff >= 0.f && stride.Riding()) { steps.push_back({Step::Breath, stride.pos + YawDir(stride.yaw) * 125.f + Vec3(0.f, 0.f, GetMount(steed.who).seat + 14.f), static_cast<float>(steed.who) + puff}); }
	if (stride.Scripted()) { placed = true; }

	// Combat.
	HeroInput hi;
	hi.move = si.move; hi.aimYaw = lens.yaw; hi.aimPitch = lens.pitch;
	const RayHit aim = probe->Ray(lens.eye + lens.Forward() * (lens.distance + 40.f), lens.eye + lens.Forward() * 6000.f);
	hi.aimPoint = aim.hit ? aim.pos : stride.pos + YawDir(lens.yaw) * 900.f;
	const bool owned = stride.Busy();
	if (load >= 0 && (dead || riding || owned || pad.light || pad.heavy || pad.dodge || pad.roll || pad.guard || pad.cast || pad.echo)) { PutDown(); }
	if (!dead && !owned && !choosing)
	{
		hi.light = pad.light; hi.heavy = pad.heavy; hi.dodge = pad.dodge && !air && !riding; hi.roll = pad.roll && !air && !riding; hi.cast = pad.cast; hi.castOther = pad.castOther; hi.echo = pad.echo && !si.hook; hi.awaken = pad.awaken; hi.swap = pad.swap; hi.sheathe = pad.sheathe; hi.heal = pad.heal; hi.art = pad.art;
		hi.guard = pad.guard; hi.guardHeld = pad.guard; hi.lightHeld = pad.lightHeld; hi.heavyHeld = pad.heavyHeld; hi.echoHeld = pad.echoHeld;
	}
	hi.lock = lock.id;
	hi.airborne = !stride.grounded && !owned && !riding;
	hi.mounted = riding; hi.pace = riding ? stride.Pace() : 0.f;
	if (riding) { hi.saddle = stride.yaw; hi.beat = stride.OffBeat() < kOnBeat; }
	const float ripple = hero.wading && worn.Two(ArmorSet::Riverglass) ? 0.5f : 1.f;
	if (riding) { noise = std::max(noise, (stride.Pace() > 1300.f ? 1700.f : stride.Pace() > 500.f ? 1000.f : 0.f) * HabitOf(steed.who).loud); }
	else if (stride.grounded && !dead) { const float s = Len2D(stride.vel); noise = std::max(noise, s > 640.f ? 950.f : s > 300.f && !stride.crouched ? 460.f : s > 60.f ? (stride.crouched ? 70.f : 210.f) : 0.f) * (hush > 0.f ? 0.f : worn.Loudness() * (stride.crouched && worn.Two(ArmorSet::NightHeron) ? 0.55f : 1.f) * (stride.crouched && worn.Two(ArmorSet::Sumikage) ? 0.5f : 1.f) * ripple * (1.f - Perk(PerkKind::SoftSteps))); }
	noise *= muffled;
	// Deep water gives a wader away, thunder or not.
	if ((duel.hero.wading || (riding && si.water - stride.pos.z > 25.f)) && !dead && Len2D(stride.vel) > 90.f)
	{
		noise = std::max(noise, 620.f * (stride.crouched ? 0.6f : 1.f) * ripple);
		if ((wadeT -= dt * Len2D(stride.vel) / 260.f) <= 0.f) { wadeT = 0.7f; steps.push_back({Step::Splash, {stride.pos.x, stride.pos.y, si.water}, 0.f}); }
	}
	hi.crouched = stride.crouched; hi.covered = covered; hi.hanging = stride.gait == Gait::Ledge;
	// Someone who pushes through reeds shakes them, unless she has learned how not to.
	const bool rustle = covered && Len2D(stride.vel) > 60.f && !book.Has(Ability::ReedCover);
	hi.seen = covered ? (rustle ? lit * 0.42f : 0.1f) : lit * (stride.crouched ? 0.55f : 1.f) * (riding ? 1.3f : Len2D(stride.vel) > 640.f ? 1.15f : Len2D(stride.vel) < 40.f ? 0.85f : 1.f);
	if (!dead && !choosing && load < 0) { hi.slay = pad.takedown && !riding; hi.knock = pad.takedownHeld; }
	hi.noise = noise;
	if (barter >= 0) { hi.art = -1; }
	if (!dead && !owned && !choosing && load < 0) { Grip(pad, hi); }
	hi.sprinting = pad.sprint && Len2D(stride.vel) > 600.f && stride.gait == Gait::Ground;
	hi.traversing = owned || stride.gait == Gait::Slide || stride.gait == Gait::Roll;
	hi.fallSpeed = std::min(stride.vel.z, 0.f);
	duel.hero.pos = stride.pos;
	if (hero.act == Act::Free || owned) { duel.hero.yaw = stride.yaw; }
	if (stride.landDamage > 0.f && phase == Phase::Play)
	{
		duel.hero.hp -= stride.landDamage;
		if (duel.hero.hp <= 0.f) { duel.hero.hp = 0.f; duel.hero.act = Act::Dead; duel.hero.t = 0.f; duel.events.push_back({Ev::HeroDown, stride.pos, {}, 0, 0, 0.f, "fall"}); }
	}
	stride.landDamage = 0.f;
	duel.raining = here == Region::Crownreach || here == Region::DrownedHarbor || (sky.rain > 0.45f && !sky.snowy);
	duel.freezing = here == Region::WhiteCrown; duel.scorching = here == Region::AshSteps;
	duel.country = here;
	MarksReady(pad);
	ReachReady();
	duel.Step(dt, hi);
	world->MuteLoose(kWallKey, kWallKey + 9, false);
	if (stride.braced) { duel.hero.push = duel.hero.push * 0.2f; }
	if (hero.act != Act::Free && !owned && !stride.Riding()) { stride.yaw = hero.yaw; }
	Stand(dt);
	MoveFoes(dt);
	Tumble();
	Bodies();
	Steeds(dt);
	GearTick(dt);
	EastTick(dt);
	Drain();
	if (phase == Phase::Play) { Scout(dt); }

	if (phase == Phase::Play)
	{
		Spawn(dt);
		Garrison(dt);
		Wards(dt, pad);
		Travellers(dt, pad);
		People(dt);
		Keepers(dt);
		Bosses();
		ArmsWork(dt);
		MarksTick(dt);
		ReachTick(dt);
		Trials(dt);
		Twists();
		Story(dt);
		CraftTick(dt);
		Lesson();
		quests.Tick(dt, stride.pos, duel.InFight(), tideHigh);
		if (quests.changed) { quests.changed = false; ApplyWorld(); wantSave = true; }
		Pay();
		Tracks(dt);
		FindPrompt();
		if (pad.interact && !hi.reload) { Interact(); Pay(); }
		const Region now = World::RegionAt(stride.pos);
		if (now != here) { if (FarShore(now)) { Landed(); } if (here != Region::Count && !duel.InFight()) { Say(NoteKind::Title, GetRegion(now).name, GetRegion(now).tagline); } here = now; }
		if ((safeT -= dt) <= 0.f) { safeT = 2.f; if (SafeGround() && aboard < 0 && (stride.gait == Gait::Ground || (stride.Riding() && steed.state == Ride::Ridden)) && World::RegionAt(stride.pos) == here && world->LooseUnder(stride.pos) < 0) { prog.safe = stride.pos; prog.safeYaw = stride.yaw; } }
		if ((saveT += dt) > 90.f && SafeGround()) { saveT = 0.f; wantSave = true; }
	}
	for (Note& n : quests.notes) { notes.push_back(std::move(n)); }
	quests.notes.clear();

	// Camera last, so it frames where everyone ended up.
	if (pad.lock) { lock.Toggle(duel, lens, *probe); }
	if (pad.cycle != 0 && lock.id >= 0) { lock.Cycle(duel, lens, *probe, pad.cycle > 0 ? 1 : -1); }
	lock.Tick(dt, duel, lens, *probe, stride.pos);
	LensInput li;
	li.feet = stride.pos; li.vel = stride.vel; li.turn = pad.turn; li.look = pad.look; li.gait = stride.gait; li.sprinting = pad.sprint; li.grounded = stride.grounded;
	li.pace = stride.Riding() ? Clamp01(stride.Pace() / 1900.f) : 0.f;
	li.crouched = stride.crouched; li.still = std::max(duel.LagLeft(), hero.riposte >= 0 ? 0.25f : 0.f);
	li.hasHold = stride.hasHold; li.hold = stride.ledge; li.target = duel.Find(lock.id);
	Frame(pad, li);
	lens.Tick(dt, li, *probe, view);
	SeePast(dt);
}
} // namespace ab
