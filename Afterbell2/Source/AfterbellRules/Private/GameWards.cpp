#include "ab/Game.h"

// Whoever Ren answers for: those who walk with him or hold a place with him in a quest, and those he finds in trouble on
// the road. What he can do for them in a fight, and what the wind does to both. GameRescue.cpp has the way home.
namespace ab
{
namespace
{
constexpr float kFear = 1600.f;              // nearer than this, somebody who means harm frightens him
constexpr float kCall = 1800.f;              // as far as a voice or a hand signal carries in a fight
constexpr float kReachOut = 240.f;           // and as far as a hand
constexpr float kSteady = 8.f, kLies = 12.f, kLift = 1.6f, kDraw = 10.f, kWatch = 3.5f, kBreath = 6.f;
constexpr float kEarly = 0.75f, kLate = 0.22f;   // a brace holds when it came this long before the blast, or this long after
constexpr float kHopAhead = 0.16f;

/** The leap of a hound, or whatever else comes running in a straight line. */
const ab::Move* Leap(const Fighter& f)
{
	if (f.IsBoss() || f.kind == Foe::Dummy || f.kind == Foe::Singer) { return nullptr; }
	for (const ab::Move& m : GetFoe(f.kind).moves) { if (m.clip == Clip::Charge) { return &m; } }
	return nullptr;
}
bool Means(const Fighter& f) { return f.Alive() && f.aware && !f.IsBoss() && f.kind != Foe::Dummy && f.kind != Foe::Singer && f.act != Act::Dormant; }
} // namespace

const Ward* Game::WardOf(int id) const
{
	for (const Ward& w : wards) { if (w.id == id) { return &w; } }
	return nullptr;
}
const Ally* Game::AllyOf(int id) const
{
	for (const Ally& a : duel.allies) { if (a.id == id) { return &a; } }
	return nullptr;
}

/** What he is called when Ren speaks of him, and not to him. */
std::string Game::WardName(int id) const
{
	if (id >= kEscort)
	{
		const size_t n = static_cast<size_t>(id - kEscort);
		const QuestStep* s = n < quests.defs.size() ? quests.Now(quests.defs[n]) : nullptr;
		const Thing* t = s ? world->FindThing(s->who) : nullptr;
		return t ? quests.Name(*t) : std::string("your companion");
	}
	if (id < kParties) { return "the spirit"; }
	const Party& p = roads.parties[static_cast<size_t>(id - kParties)];
	return p.band == Band::Caravan ? "the merchant" : p.band == Band::Wounded && Scouts(p) ? "the scout" : "the traveler";
}

float Game::Lies(int id) const
{
	const Ward* w = WardOf(id);
	return w && w->down > 0.f ? kLies - w->down + 0.9f : -1.f;
}
float Game::LiesThing(int thing) const
{
	for (const Ward& w : wards) { if (w.thing == thing && w.down > 0.f) { return kLies - w.down + 0.9f; } }
	return -1.f;
}

/** Moves him a step, whatever he is: somebody who walks in a quest, somebody who stands there, or a stranger. */
void Game::Nudge(const Ward& w, Ally& a, const Vec3& dir, float far)
{
	const Vec3 to = Tread(a.pos, dir, far);
	if (w.id >= kEscort && !w.stands)
	{
		const auto it = quests.runs.find(quests.defs[static_cast<size_t>(w.id - kEscort)].id);
		if (it != quests.runs.end() && !it->second.pos.empty()) { it->second.pos[0] = to; }
	}
	if (w.thing >= 0 && Dist2D(to, a.pos) > 0.f) { world->MoveThing(w.thing, to, DirYaw(to - a.pos)); }
	Passer* him = nullptr;
	for (Passer& q : passers) { if (kParties + q.party == w.id && (!him || Dist2D(q.pos, a.pos) < Dist2D(him->pos, a.pos))) { him = &q; } }
	if (him) { him->vel = (to - him->pos) * 8.f; if (Dist2D(to, him->pos) > 0.5f) { him->yaw = DirYaw(to - him->pos); } him->pos = to; }
	a.pos = to;
}

/** Whether one of them could see somebody who stands there. */
bool Game::InView(const Vec3& p) const
{
	for (const Fighter& f : duel.foes) { if (Means(f) && Dist(f.pos, p) < 3200.f && !probe->Ray(p + Vec3(0.f, 0.f, 95.f), f.pos + Vec3(0.f, 0.f, std::min(f.height, 150.f))).hit) { return true; } }
	return false;
}

/** The nearest place behind something solid that hides him from all of them, and the way there. */
bool Game::FindCover(const Vec3& from, std::vector<Vec3>& way) const
{
	std::vector<const Fighter*> after;
	for (const Fighter& f : duel.foes) { if (Means(f) && Dist(f.pos, from) < 3200.f) { after.push_back(&f); } }
	if (after.empty()) { return false; }
	int tries = 0;
	for (float r = 200.f; r <= 1750.f; r += 220.f)
	{
		for (int k = 0; k < 16; ++k)
		{
			Vec3 q = from + YawDir(22.5f * static_cast<float>(k) + r * 0.05f) * r;
			q.z = probe->Ground(q + Vec3(0.f, 0.f, 110.f), 330.f);
			if (q.z < -1e8f || std::fabs(q.z - from.z) > 170.f || q.z < WaterLevel(q) - 20.f || !probe->Free(q + Vec3(0.f, 0.f, 48.f), 34.f, 115.f)) { continue; }
			bool hid = true, close = false;
			for (const Fighter* f : after)
			{
				const Vec3 chest = q + Vec3(0.f, 0.f, 95.f);
				const RayHit h = probe->Ray(chest, f->pos + Vec3(0.f, 0.f, std::min(f->height, 150.f)));
				if (!h.hit) { hid = false; break; }
				close = close || h.dist < 280.f;
			}
			if (!hid || !close) { continue; }
			if (Traffic::Walkable(*world, from, q)) { way = {q}; return true; }
			// Round the corner of it. That search costs something, so only the first few are tried.
			if (++tries > 3) { return false; }
			if (Traffic::Thread(*world, from, q, 90.f, way) && way.size() > 1) { way.erase(way.begin()); return true; }
			way.clear();
		}
	}
	return false;
}

/** Behind his stone, on the way to it, or back from it. */
void Game::Hide(Ward& w, Ally& a, float dt)
{
	if (a.hp <= 0.f) { w.covered = false; w.way.clear(); return; }
	if (w.covered)
	{
		if (w.calm > 2.5f) { w.covered = w.seen = false; w.way.clear(); return; }
		if (!w.way.empty())
		{
			const Vec3 off = Flat(w.way.front() - a.pos);
			if (Len2D(off) < 40.f || (w.bare += dt) > 2.5f) { w.way.erase(w.way.begin()); w.bare = 0.f; }
			else { Nudge(w, a, off, std::min((a.limps ? 340.f : 430.f) * dt, Len2D(off))); }
			return;
		}
		if ((w.look -= dt) > 0.f) { return; }
		w.look = 0.25f; w.seen = InView(a.pos); w.bare = w.seen ? w.bare + 0.25f : 0.f;
		// They have come round it, and he needs another one.
		if (w.bare > 1.f) { w.covered = w.seen = false; w.bare = w.look = 0.f; }
		return;
	}
	if (w.stands && w.calm > 2.5f && Dist2D(a.pos, w.home) > 40.f)
	{
		Nudge(w, a, Flat(w.home - a.pos), std::min(260.f * dt, Dist2D(a.pos, w.home)));
		if (Dist2D(a.pos, w.home) <= 40.f || w.calm > 20.f) { a.pos = w.home; world->MoveThing(w.thing, w.home, w.face); }
	}
	if (!book.Has(Ability::SharedCover) || !w.threat || w.draw > 0.f || Dist(a.pos, stride.pos) > kCall) { w.way.clear(); return; }
	if ((w.look -= dt) > 0.f) { return; }
	w.look = 0.6f;
	if (!FindCover(a.pos, w.way)) { w.way.clear(); }
}

/** Out of the way of a leap, if somebody has told him to look out. */
void Game::Dodge(Ward& w, Ally& a, float dt)
{
	w.warned = std::max(0.f, w.warned - dt);
	if (w.hop > 0.f) { w.hop -= dt; Nudge(w, a, w.aside, 850.f * dt); return; }
	if (w.warned <= 0.f || a.hp <= 0.f) { return; }
	for (const Fighter& f : duel.foes)
	{
		if (!f.Alive() || f.act != Act::Attack || !f.mv || f.mv->clip != Clip::Charge || f.t < f.mv->FirstHit() - kHopAhead || f.t > f.mv->LastHit()) { continue; }
		const Vec3 off = Flat(a.pos - f.pos), ahead = YawDir(f.yaw), right = YawRight(f.yaw);
		const float side = Dot(off, right), on = Dot(off, ahead);
		if (on < -60.f || on > 700.f || std::fabs(side) > 140.f) { continue; }
		w.aside = right * (side >= 0.f ? 1.f : -1.f);
		if (Dist2D(Tread(a.pos, w.aside, 90.f), a.pos + w.aside * 90.f) > 60.f) { w.aside = w.aside * -1.f; }
		w.hop = 0.24f;
		// He is gone by the time it lands, however few pictures a second there are.
		a.hitBy = static_cast<uint64_t>(f.serial) << 6;
		break;
	}
}

/** Whether a leap of this one would go through him. */
bool Game::InLane(const Fighter& f, const Ally& a) const
{
	if (!Means(f) || !Leap(f) || a.hp <= 0.f || Dist(f.pos, a.pos) > 1100.f) { return false; }
	if (a.hunted && Dist(f.pos, a.pos) < std::min(Dist(f.pos, stride.pos), a.scent)) { return true; }
	const Vec3 to = Flat(stride.pos - f.pos), off = Flat(a.pos - f.pos), dir = Norm(to);
	const float on = Dot(off, dir);
	return on > 0.f && on < std::min(Len2D(to) + 250.f, 700.f) && std::fabs(Dot(off, YawRight(DirYaw(dir)))) < 140.f;
}

/** Somebody hunted has no health left. True for as long as there is still something to be done about it. */
bool Game::Fallen(int id, float dt)
{
	Ward* w = const_cast<Ward*>(WardOf(id));
	if (!w) { return false; }
	if (w->down <= 0.f)
	{
		if (!book.Has(Ability::SecondChance) || w->raised || duel.hero.heals <= 0) { return false; }
		w->down = kLies; w->raise = 0.f; w->steady = 0.f;
		std::string who = WardName(id); who[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(who[0])));
		Say(NoteKind::Toast, who + " is down", "One healing charge brings them back, if it comes soon.");
		if (const Ally* a = AllyOf(id)) { events.push_back({Ev::Fear, a->pos, {}, 0, 0, 0.f, ""}); }
		return true;
	}
	if (helping != id) { w->down -= dt; }
	if (w->down > 0.f) { return true; }
	w->down = 0.f; w->raised = true;
	return false;
}

/** Every frame, before the roads and the quests have their say. */
void Game::Wards(float dt, const Pad& pad)
{
	shoutT = std::max(0.f, shoutT - dt); heldT = std::max(0.f, heldT - dt); letGo = std::max(0.f, letGo - dt);
	for (size_t i = 0; i < wards.size();)
	{
		const Ward& w = wards[i];
		if (AllyOf(w.id)) { ++i; continue; }
		if (w.stands && w.thing >= 0 && Dist2D(world->things[static_cast<size_t>(w.thing)].pos, w.home) > 1.f) { world->MoveThing(w.thing, w.home, w.face); }
		if (helping == w.id) { helping = -1; }
		wards.erase(wards.begin() + static_cast<std::ptrdiff_t>(i));
	}
	const bool clean = duel.cleanEnds > cleanSeen && book.Has(Ability::Rally);
	cleanSeen = duel.cleanEnds;
	std::set<int> done;
	for (Ally& a : duel.allies)
	{
		Ward* w = const_cast<Ward*>(WardOf(a.id));
		if (!w)
		{
			wards.emplace_back(); w = &wards.back(); w->id = a.id; w->scent = a.scent;
			const size_t n = static_cast<size_t>(a.id - kEscort);
			if (const QuestStep* s = a.id >= kEscort && n < quests.defs.size() ? quests.Now(quests.defs[n]) : nullptr)
			{
				w->thing = world->ThingIndex(s->who); w->stands = s->goal == Goal::Defend && w->thing >= 0;
				if (w->thing >= 0) { w->home = world->things[static_cast<size_t>(w->thing)].pos; w->face = world->things[static_cast<size_t>(w->thing)].yaw; }
			}
		}
		a.full = std::max({a.full, a.hp, 60.f});
		const float scent = w->draw > 0.f ? 0.f : w->covered && !w->seen ? std::min(w->scent, 250.f) : w->scent;
		// Two people beside one cart share what is done for them, and the first of them has the clocks.
		if (!done.insert(a.id).second) { a.soft = w->steady > 0.f ? 0.5f : 1.f; a.scent = scent; continue; }
		w->threat = std::any_of(duel.foes.begin(), duel.foes.end(), [&a](const Fighter& f) { return Means(f) && Dist(f.pos, a.pos) < kFear; });
		w->calm = w->threat ? 0.f : w->calm + dt;
		if (w->calm > 12.f) { w->raised = false; }
		w->steady = std::max(0.f, w->steady - dt); w->draw = std::max(0.f, w->draw - dt);
		if (clean && a.hp > 0.f && w->calm < 4.f && Dist(a.pos, stride.pos) < kCall)
		{
			w->steady = kSteady;
			events.push_back({Ev::Wave, a.pos, {}, 0, 2, 0.f, ""});
			for (Passer& q : passers) { if (kParties + q.party == a.id && q.mood == Passer::Mood::Cower) { q.mood = Passer::Mood::Stand; q.t = 0.f; } }
		}
		a.soft = w->steady > 0.f ? 0.5f : 1.f; a.scent = scent;
		Dodge(*w, a, dt);
		Hide(*w, a, dt);
		if (helping != w->id) { w->raise = 0.f; continue; }
		// On one knee beside him. A blow given or taken ends it, and nothing is spent before he is up.
		const Hero& h = duel.hero;
		if (a.hp > 0.f || w->down <= 0.f || h.heals <= 0 || Dist(a.pos, stride.pos) > kReachOut + 30.f || (h.act != Act::Free && h.act != Act::Guard) || stride.Busy()) { helping = -1; w->raise = 0.f; continue; }
		if ((w->raise += dt * book.Mul(Stat::RescueSpeed) / kLift) < 1.f) { continue; }
		helping = -1; w->raise = w->down = 0.f; w->raised = true;
		--duel.hero.heals; a.hp = a.full * 0.6f;
		events.push_back({Ev::HealDone, a.pos, {}, duel.hero.heals, 2, 0.f, ""});
		duel.Thanks();
	}
	Squalls(dt, pad);
	Strays();
}

/** Blasts of wind come over the high places and the desert, and out of a storm everywhere else. Whoever holds on to somebody feels them most. */
void Game::Squalls(float dt, const Pad& pad)
{
	braceT += dt;
	if (pad.guard && !guards) { braceT = 0.f; }
	guards = pad.guard;
	float in = 99.f;
	const bool high = (here == Region::WhiteCrown || here == Region::HangingCourt) && stride.pos.z > 20000.f, sand = here == Region::OchreExpanse;
	if (high) { in = gustT; }
	else if (sand) { const double turn = clock / 9.0; in = 5.5f - static_cast<float>(turn - std::floor(turn)) * 9.f; }
	else if (sky.Heavy()) { if ((squallT -= dt) < -1.2f) { squallT = 8.5f; } in = squallT; }
	else { squallT = 5.f; }
	const bool strikes = blastIn > 0.f && in <= 0.f && blastIn - in < 0.6f;
	blastIn = in;
	// The desert has its own voice. Elsewhere it is heard only when somebody is there whom it could hurt.
	if (strikes) { buffet = kLate; if (!sand && !wards.empty()) { events.push_back({Ev::PropHit, stride.pos, {}, 0, 0, 0.7f, "gust"}); } }
	if (buffet <= 0.f || (buffet -= dt) > 0.f) { return; }
	const bool lifts = std::any_of(duel.allies.begin(), duel.allies.end(), [](const Ally& a) { return a.raise > 0.f; });
	if (helping < 0 && onArm < 0 && !lifts)
	{
		for (Trek& t : treks) { t.rest = std::max(t.rest, 1.5f); }     // alone he stops and turns his back to it
		return;
	}
	if (book.Has(Ability::HoldFast) && braceT < kEarly + kLate) { heldT = 1.4f; events.push_back({Ev::Deflect, stride.pos + Vec3(0.f, 0.f, 120.f), YawDir(stride.yaw), 0, 0, 0.f, ""}); return; }
	for (Ally& a : duel.allies) { a.raise = 0.f; }
	if (onArm >= 0) { for (Trek& t : treks) { if (t.party == onArm) { t.rest = 2.f; } } }
	helping = onArm = -1; letGo = 1.2f;
	Say(NoteKind::Toast, "The wind breaks your hold", book.Has(Ability::HoldFast) ? "Raise your guard just before it strikes." : "");
}

/** What he can do for somebody right now. In a fight nobody else has the word. True when that is all there is to offer. */
bool Game::WardPrompt()
{
	if (Riding() || load >= 0 || !quests.hands.empty() || barter >= 0 || duel.boss.Active()) { return false; }
	const auto Offer = [this](Ability a, int id, const std::string& say) { offered = id; prompt = {Verb::Ward, static_cast<int>(a), say}; return true; };
	if (helping >= 0) { return true; }
	for (const Ward& w : wards)
	{
		const Ally* a = AllyOf(w.id);
		if (a && w.down > 0.f && letGo <= 0.f && duel.hero.heals > 0 && Dist(a->pos, stride.pos) < kReachOut) { return Offer(Ability::SecondChance, w.id, "Help " + WardName(w.id) + " up. One healing charge"); }
	}
	if (duel.InFight())
	{
		for (const Ward& w : wards)
		{
			const Ally* a = AllyOf(w.id);
			if (a && book.Has(Ability::LastEscort) && !w.drawn && w.threat && a->hp > 0.f && a->hp <= a->full * 0.5f && Dist(a->pos, stride.pos) < kCall) { return Offer(Ability::LastEscort, w.id, "Draw them all away from " + WardName(w.id)); }
		}
		if (book.Has(Ability::DangerCall) && shoutT <= 0.f)
		{
			for (const Ally& a : duel.allies) { if (Dist(a.pos, stride.pos) < 2600.f && std::any_of(duel.foes.begin(), duel.foes.end(), [&](const Fighter& f) { return InLane(f, a); })) { return Offer(Ability::DangerCall, a.id, "Shout a warning"); } }
		}
		for (const Ward& w : wards) { if (!w.covered && !w.way.empty() && w.down <= 0.f) { return Offer(Ability::SharedCover, w.id, "Send " + WardName(w.id) + " behind cover"); } }
		return false;
	}
	if (onArm >= 0)
	{
		// He can hang a light for whoever leans on him without letting go first.
		float near_ = 1e9f;
		HavenPrompt(near_);
		return prompt.verb == Verb::Ward || Offer(Ability::StayClose, onArm, "Let go");
	}
	if (!book.Has(Ability::StayClose) || letGo > 0.f) { return false; }
	for (const Passer& q : passers)
	{
		const Ward* w = WardOf(kParties + q.party);
		if (Limps(q.party) && Dist(q.pos, stride.pos) < 260.f && w && !w->threat) { return Offer(Ability::StayClose, q.party, "Give " + WardName(w->id) + " your arm"); }
	}
	return false;
}

void Game::WardUse()
{
	const Ability a = static_cast<Ability>(prompt.thing);
	Ward* w = const_cast<Ward*>(WardOf(offered));
	switch (a)
	{
	case Ability::SecondChance: if (w) { helping = w->id; w->raise = 0.f; steps.push_back({Step::Dismount, stride.pos}); } break;
	case Ability::DangerCall:
		// Everybody in earshot, and not only the one it was meant for.
		shoutT = kBreath;
		for (Ward& o : wards) { const Ally* at = AllyOf(o.id); if (at && Dist(at->pos, stride.pos) < 2600.f) { o.warned = kWatch; } }
		steps.push_back({Step::Call, stride.pos, 1.f});
		break;
	case Ability::SharedCover: if (w) { w->covered = true; w->seen = false; w->look = w->bare = 0.f; steps.push_back({Step::Call, stride.pos, 1.f}); } break;
	case Ability::LastEscort:
	{
		const Ally* at = AllyOf(offered);
		if (!w || !at) { break; }
		w->draw = kDraw; w->drawn = true;
		for (Fighter& f : duel.foes) { if (f.Alive() && !f.IsBoss() && f.kind != Foe::Dummy && f.kind != Foe::Singer && Dist(f.pos, at->pos) < 2500.f && !f.aware) { duel.Rouse(f); } }
		events.push_back({Ev::Wave, stride.pos, {}, 0, 2, 0.f, ""});
		events.push_back({Ev::FightStart, stride.pos, {}, 0, 0, 0.f, ""});
		lens.Shake(0.2f);
		break;
	}
	case Ability::StayClose: if (onArm >= 0) { onArm = -1; letGo = 0.5f; } else { onArm = offered; steps.push_back({Step::Mount, stride.pos}); } break;
	case Ability::LanternLine: HavenUse(offered); break;
	default: break;
	}
}

std::string Game::WardSign(const Ward& w, WardTone& tone) const
{
	const auto Left = [](float t) { return " " + std::to_string(static_cast<int>(std::ceil(t))); };
	tone = WardTone::Plain;
	if (helping == w.id) { tone = WardTone::Good; return "Getting up"; }
	if (w.down > 0.f) { tone = WardTone::Bad; return "Down" + Left(w.down); }
	if (w.draw > 0.f) { tone = WardTone::Good; return "They want you" + Left(w.draw); }
	if (w.warned > 0.f) { tone = WardTone::Good; return "Looking out"; }
	if (w.covered) { tone = w.seen ? WardTone::Bad : WardTone::Good; return w.seen ? "Seen" : w.way.empty() ? "In cover" : "Running for cover"; }
	if (w.steady > 0.f) { tone = WardTone::Good; return "Steady" + Left(w.steady); }
	if (w.threat) { return "Afraid"; }
	for (const Trek& t : treks) { if (kParties + t.party == w.id) { return onArm == t.party ? "On your arm" : t.rest > 0.f ? "Catching breath" : t.alone > 0.5f ? "Waiting for you" : ""; } }
	return "";
}
} // namespace ab
