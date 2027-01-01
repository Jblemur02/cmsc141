#include "ab/Game.h"
#include <cstdio>

// Garrisons: who stands where, who runs for the bell, who comes when it rings, and what is left when they are gone.
namespace ab
{
namespace
{
constexpr float kRingFor = 3.2f;      // seconds at the rope before the bell carries
constexpr float kReliefIn = 20.f;     // seconds until help arrives by road
constexpr float kYield = 0.25f;       // share of the garrison that gives up once everything else is lost
}

const Outpost* Game::CampHere() const
{
	for (const Outpost& o : world->outposts) { if (!prog.freed.count(o.id) && Dist2D(o.pos, stride.pos) < o.radius * 1.15f && std::fabs(o.pos.z - stride.pos.z) < 5000.f) { return &o; } }
	return nullptr;
}
const Post* Game::PostOf(const Outpost& o) const
{
	const size_t i = static_cast<size_t>(&o - world->outposts.data());
	return i < posts.size() ? &posts[i] : nullptr;
}

void Game::Man(size_t i)
{
	const Outpost& o = world->outposts[i];
	Post& p = posts[i];
	const int id = kCamps + static_cast<int>(i);
	duel.ClearFoes(id);
	p = Post();
	p.out = true;
	for (const Guard& g : o.guards)
	{
		Vec3 at = g.post;
		const float z = probe->Ground(at + Vec3(0.f, 0.f, 160.f), 900.f);
		if (z > -1e8f) { at.z = z; }
		Fighter& f = *duel.Find(duel.AddFoe(g.foe, at, g.faces, id, Scale()));
		f.role = g.role; f.faces = g.faces; f.keep = true;
		f.beat = g.beat.empty() ? std::vector<Vec3>{at} : g.beat;
		if (g.role == Role::Captain) { f.elite = true; f.light = false; f.maxHp *= 1.9f; f.hp = f.maxHp; f.maxGuard *= 1.5f; f.guard = f.maxGuard; f.title = "Captain"; }
	}
}

void Game::Garrison(float dt)
{
	for (size_t i = 0; i < world->outposts.size(); ++i)
	{
		const Outpost& o = world->outposts[i];
		Post& p = posts[i];
		const int id = kCamps + static_cast<int>(i);
		const float d = Dist2D(o.pos, stride.pos);
		if (d < o.radius * 1.1f && std::fabs(o.pos.z - stride.pos.z) < 5000.f) { prog.met.insert(o.id); }
		if (prog.freed.count(o.id)) { if (p.out && d > o.radius + 6000.f) { duel.ClearFoes(id); p = Post(); } continue; }
		if (!p.out) { if (d < o.radius + 4500.f && !trial.On() && !duel.boss.Active()) { Man(i); } continue; }

		int alive = 0, aware = 0, all = 0;
		Fighter* captain = nullptr;
		Fighter* runner = duel.Find(p.runner);
		if (runner && !runner->Alive()) { runner = nullptr; p.runner = -1; }
		for (Fighter& f : duel.foes)
		{
			if (f.encounter != id) { continue; }
			++all;
			if (!f.Alive()) { continue; }
			++alive; aware += f.aware ? 1 : 0;
			if (f.role == Role::Captain) { captain = &f; }
		}
		// She fell, or travelled away. Whoever is left goes back to his post, and the rope is mended.
		if (all == 0) { p = Post(); continue; }
		p.alive = alive; p.aware = aware; p.captain = captain != nullptr;
		if (d > o.radius + 9000.f && aware == 0) { duel.ClearFoes(id); p = Post(); continue; }

		// The alarm. Somebody has to reach the rope, and has to stay there. A shot in the hills is reason enough.
		p.scare = std::max(0.f, p.scare - dt); p.still = std::max(0.f, p.still - dt);
		const bool scared = p.scare > 0.f || (runner && runner->errand);
		if ((aware > 0 || scared) && !p.rang && !p.cut && p.still <= 0.f)
		{
			if (!runner)
			{
				p.wait += dt;
				float best = 1e9f;
				for (Fighter& f : duel.foes)
				{
					if (f.encounter != id || !f.Alive() || (!f.aware && !scared) || f.role == Role::Archer || f.role == Role::Musket || f.role == Role::Captain || f.role == Role::None) { continue; }
					const float s = Dist2D(f.pos, o.rope) - (f.role == Role::Runner ? 1e6f : 0.f);
					if ((f.role == Role::Runner || p.wait > 7.f) && s < best) { best = s; runner = &f; }
				}
				if (runner) { p.runner = runner->id; p.wait = 0.f; }
			}
			if (runner && !runner->errand && (p.wait += dt) > 0.8f && runner->act == Act::Free)
			{
				runner->errand = true; runner->faces = DirYaw(o.bell - o.rope); p.wait = 0.f;
				// He has lived here for years and does not have to feel his way.
				p.way.clear();
				if (!Traffic::Thread(*world, runner->pos, o.rope, 100.f, p.way)) { p.way = {o.rope}; }
				else { std::reverse(p.way.begin(), p.way.end()); p.way.front() = o.rope; }
			}
			if (runner && runner->errand)
			{
				// A corner is cut only where nothing stands in it.
				const auto Past = [&] { const float to = Dist2D(runner->pos, p.way.back()); return to < 60.f || (to < 260.f && Traffic::Walkable(*world, runner->pos, p.way[p.way.size() - 2])); };
				while (p.way.size() > 1 && Past()) { p.way.pop_back(); }
				// He runs at the next step and does not stop on it.
				runner->goal = p.way.size() > 1 ? p.way.back() + Norm(Flat(p.way.back() - runner->pos)) * 150.f : o.rope;
			}
			if (runner && runner->errand && runner->act == Act::Free && Dist2D(runner->pos, o.rope) < 150.f)
			{
				const float was = p.toll;
				p.toll += dt;
				if (static_cast<int>(was / 0.9f) != static_cast<int>(p.toll / 0.9f) || was == 0.f) { events.push_back({Ev::Alarm, o.bell + Vec3(0.f, 0.f, 420.f), {}, static_cast<int>(i), 0, p.toll / kRingFor}); }
				if (p.toll >= kRingFor)
				{
					p.rang = true; p.toll = 0.f; p.relief = kReliefIn;
					runner->errand = false;
					duel.Warn(id, stride.pos, 0.95f);
					Say(NoteKind::Toast, o.name, "The bell is ringing. Help is coming by road.");
				}
			}
		}
		else if (runner) { runner->errand = false; p.runner = -1; }
		if ((aware == 0 && !scared) || p.cut || p.still > 0.f) { p.toll = std::max(0.f, p.toll - dt); }

		// One party answers, once.
		if (p.relief > 0.f && (p.relief -= dt) <= 0.f && !o.road.empty())
		{
			p.helped = true;
			const int n = 3 + static_cast<int>(o.size);
			for (int k = 0; k < n; ++k)
			{
				Vec3 at = o.road[0] + YawDir(90.f * static_cast<float>(k)) * (130.f + 120.f * static_cast<float>(k / 4));
				const float z = probe->Ground(at + Vec3(0.f, 0.f, 200.f), 900.f);
				if (z > -1e8f) { at.z = z; }
				Fighter& f = *duel.Find(duel.AddFoe(k == 0 ? Foe::Halberdier : Foe::Watchman, at, DirYaw(o.pos - at), id, Scale()));
				f.keep = f.march = true; f.beat = o.road; f.doubt = 0.2f; f.mind = Mind::Search; f.lead = f.goal = stride.pos;
			}
			Say(NoteKind::Toast, o.name, "Relief is coming up the road.");
		}

		// The quay is won when the captain is down, the bell is silent and there is nothing left worth holding.
		const bool broken = alive == 0 || (p.cut && prog.looted.count(o.id)) || (p.cut && static_cast<float>(alive) <= kYield * static_cast<float>(o.guards.size()));
		if (!captain && broken && !duel.InFight() && p.relief <= 0.f) { Liberate(i); }
	}
}

void Game::Liberate(size_t i)
{
	const Outpost& o = world->outposts[i];
	const int id = kCamps + static_cast<int>(i), tier = static_cast<int>(o.size);
	int spared = 0;
	for (Fighter& f : duel.foes)
	{
		if (f.encounter != id) { continue; }
		if (f.Alive()) { ++spared; f.aware = f.errand = false; f.doubt = 0.f; f.mind = Mind::Calm; f.act = Act::Dormant; f.t = 0.f; f.mv = nullptr; f.vel = {}; }
		else if (f.asleep) { ++spared; }
	}
	prog.freed.insert(o.id);
	roads.Free(static_cast<int>(i), prog.freed, prog.hunted, prog.rescued);
	Armory(o);
	prog.wardrobe.silver += 80 + 50 * tier; prog.wardrobe.salvage += SalvageYield(3 + 2 * tier);
	GiveXp(260 + 140 * tier, "");
	Say(NoteKind::Title, o.name, spared > 0 ? "The garrison lays down its arms." : "The garrison is gone.");
	Say(NoteKind::Reward, "A safe road", "You can travel here, and there are people on it again.");
	ApplyWorld();
	wantSave = true;
}

bool Game::AtSmith() const
{
	if (!atShrine.empty()) { return true; }
	for (size_t i = 0; i < world->things.size(); ++i)
	{
		const Thing& t = world->things[i];
		if (t.kind == ThingKind::Resident && t.id.find("smith") != std::string::npos && Dist(t.pos, stride.pos) < 700.f && ThingShown(i)) { return true; }
	}
	return false;
}
bool Game::Raise(ArmorSet s, GearSlot g) { if (!AtSmith() || !prog.wardrobe.Raise(s, g)) { return false; } wantSave = true; return true; }
bool Game::Hone(Weapon w) { if (!AtSmith() || !prog.Owns(w) || !prog.wardrobe.Hone(w)) { return false; } wantSave = true; return true; }
bool Game::Wear(ArmorSet s, GearSlot g, bool on)
{
	if (duel.InFight()) { Say(NoteKind::Denied, "Not in a fight"); return false; }
	if (on) { if (!prog.wardrobe.Wear(s, g)) { return false; } }
	else { prog.wardrobe.Doff(g); }
	wantSave = true;
	return true;
}

/** What a hand can do in a guarded place. */
void Game::CampPrompt(float& best)
{
	// Hands for ropes, locks and keys count like the lamps and wheels of a quest: a little before a person at the same distance.
	const auto Offer = [&](const Vec3& v, float reach, const Prompt& p)
	{
		// The rack stands close beside the strongbox. Whoever stands before the rack means the rack.
		const float d = Dist2D(v, stride.pos), score = d + (p.verb == Verb::Asleep ? 400.f : p.verb == Verb::Arm ? -160.f : -120.f);
		if (d < reach && std::fabs(v.z - stride.pos.z) < 190.f && score < best) { best = score; prompt = p; }
	};
	for (size_t i = 0; i < world->outposts.size(); ++i)
	{
		const Outpost& o = world->outposts[i];
		if (Riding() || Dist2D(o.pos, stride.pos) > o.radius + 3000.f) { continue; }
		const Post& p = posts[i];
		const int at = static_cast<int>(i);
		const bool free = prog.freed.count(o.id) > 0, key = prog.keys.count(o.id) > 0 || free;
		// A locked box has no index to use: below -1 it is told apart from a bell that sleeps.
		if (!prog.looted.count(o.id)) { Offer(o.chest, 190.f, key ? Prompt{Verb::Open, at, "Open the strongbox"} : Prompt{Verb::Asleep, -2 - at, "Locked. The captain keeps the key"}); }
		if (o.arm != Weapon::Count && !prog.racks.count(o.id)) { Offer(o.rack, 190.f, {Verb::Arm, at, std::string("Take ") + GetWeapon(o.arm).name}); }
		if (!free && p.out && !p.cut) { Offer(o.rope, 200.f, {Verb::Cut, at, "Cut the bell rope"}); }
		if (key) { continue; }
		Offer(o.spare, 250.f, {Verb::Key, at, "Take the spare key"});
		for (const Fighter& f : duel.foes) { if (f.encounter == kCamps + at && f.role == Role::Captain && !f.Alive() && !f.carried && f.t > 0.8f && Dist(f.pos, stride.pos) < 190.f) { Offer(f.pos, 190.f, {Verb::Key, at, "Take the captain's key"}); } }
	}
}

void Game::CampUse()
{
	const size_t i = static_cast<size_t>(prompt.thing);
	const Outpost& o = world->outposts[i];
	Post& p = posts[i];
	const int tier = static_cast<int>(o.size);
	switch (prompt.verb)
	{
	case Verb::Cut:
		p.cut = true; p.toll = 0.f;
		events.push_back({Ev::PropBroken, o.rope + Vec3(0.f, 0.f, 150.f), {}, 0, 0, 0.f, ""});
		duel.noises.push_back({o.rope, 330.f});
		Say(NoteKind::Toast, "The bell is dumb", "Nobody can call for help with it now.");
		break;
	case Verb::Key:
		prog.keys.insert(o.id);
		events.push_back({Ev::Mark, stride.pos + Vec3(0.f, 0.f, 90.f), {}, 0, 0, 0.f, ""});
		Say(NoteKind::Toast, "Strongbox key", o.name);
		wantSave = true;
		break;
	case Verb::Arm:
		// Stolen under their noses or taken when they are gone. Either way it is gone from the rack for good.
		if (!prog.racks.insert(o.id).second) { break; }
		events.push_back({Ev::Reveal, o.rack + Vec3(0.f, 0.f, 90.f), {}, 0, 0, 0.f, ""});
		Hand(o.arm, 10, prog.freed.count(o.id) ? "It stood in its rack as if somebody were still coming back for it." : "It has a rack of its own, and now the rack is empty. Somebody will notice.");
		wantSave = true;
		break;
	case Verb::Open:
	{
		if (!prog.looted.insert(o.id).second) { break; }
		prog.keys.erase(o.id);
		Wardrobe& w = prog.wardrobe;
		const ArmorSet set = static_cast<ArmorSet>(static_cast<int>(o.region));
		const GearSlot slot = static_cast<GearSlot>(tier);
		const bool fresh = w.Grant(set, slot);
		const int silver = 120 + 70 * tier, scrap = SalvageYield(6 + 3 * tier);
		w.silver += silver; w.salvage += scrap; w.ingots += 1 + tier / 2;
		char b[96];
		std::snprintf(b, sizeof(b), "%d silver, %d salvage.", silver, scrap);
		Say(NoteKind::Reward, fresh ? GetSet(set).piece[tier] : "Strongbox", b);
		if (!o.story.empty()) { Say(NoteKind::Talk, "", quests.Wording(o.id, o.story)); }
		events.push_back({Ev::Reveal, o.chest + Vec3(0.f, 0.f, 60.f), {}, 0, 0, 0.f, ""});
		GiveXp(120 + 60 * tier, "");
		Reward("chest-" + o.id, o.size == Camp::Fortress ? 1 : 0, Rarity::Uncommon);
		Rounds(1 + tier / 2);
		Armory(o);
		wantSave = true;
		break;
	}
	default: break;
	}
}
} // namespace ab
