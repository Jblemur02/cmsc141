// Lantern Quay played on the real map: left alone, robbed unseen, and taken by force.
#include "rig.h"
#include <cstring>
using namespace ab;

namespace
{
bool talk = false;
const char* only = "";                // one garrison, by its id
struct Raid : Rig
{
	const Outpost& o;
	int id = 0;
	bool seen = false;               // anybody ever knew
	std::map<Ev, int> count;

	explicit Raid(size_t which = 0) : o(world.outposts[which])
	{
		g.NewGame(); g.SkipIntro(); Run(0.2f);
		for (size_t i = 0; i < world.outposts.size(); ++i) { if (&world.outposts[i] == &o) { id = kCamps + static_cast<int>(i); } }
	}
	void Warp(const Vec3& to, float yaw)
	{
		Vec3 p = to; p.z = world.Ground(to + Vec3(0.f, 0.f, 200.f), 900.f);
		g.stride.Reset(p, yaw); walk.s = g.stride; g.lens.Snap(p, yaw); d.hero.pos = p;
	}
	void Step(Pad p = {}) { Tick(p); for (const Event& e : g.events) { ++count[e.type]; } g.events.clear(); for (const Fighter& f : d.foes) { seen = seen || (f.encounter == id && f.aware); } }
	void Wait(float s) { for (float t = 0.f; t < s; t += 1.f / 60.f) { Step(); } }
	Fighter* Of(Role r, int nth = 0) { for (Fighter& f : d.foes) { if (f.encounter == id && f.role == r && f.Alive() && nth-- == 0) { return &f; } } return nullptr; }
	int Alive() { int n = 0; for (const Fighter& f : d.foes) { n += f.encounter == id && f.Alive() ? 1 : 0; } return n; }
	float Worst() { float w = 0.f; for (const Fighter& f : d.foes) { if (f.encounter == id && f.Alive()) { w = std::max(w, f.aware ? 2.f : f.doubt); } } return w; }
	/** Steps round whatever she is pushing against. */
	Vec3 Steer(const Vec3& dir)
	{
		if (Dist2D(g.stride.pos, last) > 14.f) { last = g.stride.pos; still = 0.f; }
		else if ((still += 1.f / 60.f) > 0.4f) { still = 0.f; aside = 0.45f; hand = -hand; }
		if (aside <= 0.f) { return dir; }
		aside -= 1.f / 60.f;
		return YawDir(DirYaw(dir) + 80.f * hand);
	}
	Vec3 last; float still = 0.f, aside = 0.f, hand = 1.f;
	/** Walks a found path, crouched or not. Stops when somebody begins to wonder. */
	bool Go(Vec3 to, float reach, float most, bool low, bool careful = true)
	{
		to.z = world.Ground(to + Vec3(0.f, 0.f, 200.f), 900.f);
		std::vector<Vec3> way;
		Nav nav{world};
		nav.cell = 60.f;
		if (!nav.Path(g.stride.pos, to, way, std::max(reach, 90.f))) { std::printf("  no way from %.0f %.0f to %.0f %.0f, best %.0f %.0f\n", g.stride.pos.x, g.stride.pos.y, to.x, to.y, nav.best.x, nav.best.y); return false; }
		size_t n = 0;
		for (float t = 0.f; t < most; t += 1.f / 60.f)
		{
			while (n < way.size() && Dist2D(way[n], g.stride.pos) < 36.f) { ++n; }
			if (n >= way.size() || Dist2D(to, g.stride.pos) < reach) { return true; }
			Pad p;
			p.slide = low != g.stride.crouched && g.stride.gait == Gait::Ground && Len2D(g.stride.vel) < 400.f;
			if (!(careful && Worst() > 0.30f && Worst() < 1.f)) { p.move = Steer(Norm(Flat(way[n] - g.stride.pos))); }
			Step(p);
		}
		return false;
	}
	/** Follows somebody until a takedown is on offer, and takes it. */
	bool Stalk(int who, float most, bool spare)
	{
		std::vector<Vec3> way;
		float plan = 0.f;
		size_t n = 0;
		for (float t = 0.f; t < most; t += 1.f / 60.f)
		{
			Fighter* f = d.Find(who);
			if (!f || !f->Alive()) { for (float k = 0.f; k < 0.6f; k += 1.f / 60.f) { Step(); } return true; }
			Pad p;
			p.slide = !g.stride.crouched && g.stride.gait == Gait::Ground && Len2D(g.stride.vel) < 400.f;
			p.takedown = g.mark.id == who && d.hero.act == Act::Free;
			p.takedownHeld = spare && (p.takedown || d.hero.act == Act::Slay);
			if ((plan -= 1.f / 60.f) <= 0.f) { plan = 0.8f; Nav nav{world}; nav.cell = 60.f; const Vec3 behind = f->pos - YawDir(f->yaw) * 105.f; way.clear(); n = 0; if (!nav.Path(g.stride.pos, behind, way, 70.f, 60000)) { way = {behind}; } }
			while (n < way.size() && Dist2D(way[n], g.stride.pos) < 34.f) { ++n; }
			const float worst = Worst();
			// The last steps go straight to his back. In front of him she waits until he turns.
			const Vec3 back = f->pos - YawDir(f->yaw) * 95.f, next = n < way.size() ? way[n] : back;
			const bool front = Dist2D(f->pos, g.stride.pos) < 420.f && std::fabs(Wrap180(DirYaw(g.stride.pos - f->pos) - f->yaw)) < 85.f;
			if (!front && Dist2D(next, g.stride.pos) > 12.f && !(worst > 0.30f && worst < 1.f)) { p.move = Steer(Norm(Flat(next - g.stride.pos))); }
			Step(p);
		}
		return false;
	}
	bool Press(Verb v) { for (int i = 0; i < 40; ++i) { Pad p; p.interact = g.prompt.verb == v; const bool did = p.interact; Step(p); if (did) { return true; } } return false; }
	void Tell(const char* what)
	{
		if (!talk) { return; }
		std::printf("%-26s t %.0f  ren %.1f %.1f %.1f  hp %.0f alive %d worst %.2f", what, time, g.stride.pos.x / 100.f, g.stride.pos.y / 100.f, g.stride.pos.z / 100.f, d.hero.hp, Alive(), Worst());
		for (const Fighter& f : d.foes) { if (f.encounter == id && f.Alive()) { std::printf(" [%d %.0f,%.0f y%.0f %.2f%s]", static_cast<int>(f.role), f.pos.x / 100.f, f.pos.y / 100.f, f.yaw, f.doubt, f.aware ? "!" : ""); } }
		std::puts("");
	}
};

void Layout()
{
	Raid r;
	for (const Outpost& o : r.world.outposts)
	{
		if (*only && o.id != only) { continue; }
		const char* n = o.name.c_str();
		const size_t want[4] = {8, 12, 16, 22};
		CHECKM(o.guards.size() == want[static_cast<int>(o.size)], "%s has %zu guards", n, o.guards.size());
		int captains = 0;
		for (const Guard& g : o.guards)
		{
			captains += g.role == Role::Captain ? 1 : 0;
			const float z = r.world.Ground(g.post + Vec3(0.f, 0.f, 160.f), 900.f);
			CHECKM(z > -1e8f && r.world.Free({g.post.x, g.post.y, z + 24.f}, 34.f, 140.f), "%s: a guard of role %d cannot stand at %.0f %.0f", n, static_cast<int>(g.role), g.post.x, g.post.y);
			// Whoever stands on a tower stays up there, with a bow or with a musket.
			if (g.role == Role::Archer || (g.role == Role::Musket && g.post.z > OnLand(g.post.x / kM, g.post.y / kM).z + 300.f)) { continue; }
			for (const Vec3& b : g.beat.empty() ? std::vector<Vec3>{g.post} : g.beat) { std::vector<Vec3> way; Nav nav{r.world}; CHECKM(nav.Path(o.road[0], b, way, 130.f), "%s: nobody can walk to %.0f %.0f", n, b.x, b.y); }
		}
		CHECKM(captains == 1, "%s has %d captains", n, captains);
		for (const Thing& t : r.world.things) { if (t.camp == static_cast<int>(&o - r.world.outposts.data())) { std::vector<Vec3> way; Nav nav{r.world}; CHECKM(nav.Path(o.road[0], t.pos, way, 200.f), "%s: nobody can visit %s, stopped at %.0f %.0f", n, t.name.c_str(), nav.best.x, nav.best.y); } }
		for (const Vec3& v : {o.rope, o.chest, o.stand}) { std::vector<Vec3> way; Nav nav{r.world}; CHECKM(nav.Path(o.road[0], v, way, 175.f), "%s: %.0f %.0f is out of reach, best %.0f %.0f", n, v.x, v.y, nav.best.x, nav.best.y); }
	}
}
void Alone()
{
	Raid r;
	r.Warp({-52.f * kM, 146.f * kM, 400.f}, 180.f);
	r.g.stride.pos = r.g.stride.pos; r.Wait(0.5f);
	CHECKM(r.Alive() == 8, "%d guards", r.Alive());
	// A view from far away. They walk their rounds and never leave them.
	r.Warp({-150.f * kM, 60.f * kM, 900.f}, 90.f);
	std::map<int, Vec3> from; std::map<int, float> far;
	for (const Fighter& f : r.d.foes) { if (f.encounter == r.id) { from[f.id] = f.pos; } }
	for (float t = 0.f; t < 100.f; t += 1.f / 60.f) { r.Step(); for (const Fighter& f : r.d.foes) { if (f.encounter == r.id) { far[f.id] = std::max(far[f.id], Dist2D(f.pos, from[f.id])); } } }
	for (const Fighter& f : r.d.foes) { if (f.encounter == r.id && f.beat.size() > 1) { CHECKM(far[f.id] > 900.f && f.leg >= 2, "role %d walked %.0f cm and %zu legs", static_cast<int>(f.role), far[f.id], f.leg); } }
	CHECKM(!r.seen && r.Alive() == 8, "nobody was disturbed");
}
void Unseen()
{
	Raid r;
	r.Warp({-222.f * kM, 141.f * kM, 600.f}, 0.f);
	r.Wait(1.f);
	r.Tell("arrives");
	r.Warp({r.o.chest.x + 160.f, r.o.chest.y, r.o.chest.z}, 180.f); r.Wait(0.05f);
	CHECKM(r.g.prompt.verb == Verb::Asleep, "without a key it is locked: %s", r.g.prompt.text.c_str());
	// The spare key first, out of the reeds, while the pair on the pier looks at the lane.
	r.Warp({-118.f * kM, 181.f * kM, 400.f}, 0.f);
	r.Wait(0.3f);
	{ Pad p; p.slide = !r.g.stride.crouched; r.Step(p); r.Wait(0.3f); }
	CHECKM(r.g.covered, "%s", "the reeds hide her");
	bool got = false;
	for (float t = 0.f; t < 120.f && !got; t += 1.f / 60.f)
	{
		Fighter* p0 = r.Of(Role::Watch, 0);
		Pad p;
		const bool away = p0 && p0->pos.y > 172.f * kM && p0->pos.y < 178.f * kM && std::fabs(Wrap180(p0->yaw + 90.f)) < 60.f;   // walking back towards the lane
		if (away || r.g.stride.pos.x > -115.f * kM) { p.move = Norm(Flat(r.o.spare - r.g.stride.pos)); }
		p.interact = r.g.prompt.verb == Verb::Key;
		r.Step(p);
		got = r.g.prog.keys.count(r.o.id) > 0;
	}
	CHECKM(got, "%s", "she has the spare key"); r.Tell("spare key");
	r.Go({-118.f * kM, 181.f * kM, 300.f}, 100.f, 20.f, true); r.Tell("back in the reeds");
	r.Warp({-222.f * kM, 141.f * kM, 600.f}, 0.f); r.Wait(0.5f);
	// Round the back of the armory. One guard sleeps, the other does not wake again.
	Fighter* a = r.Of(Role::Watch, 2);
	Fighter* b = r.Of(Role::Shield);
	CHECKM(a && b, "%s", "the armory is guarded");
	if (!a || !b) { return; }
	const int first = a->id, second = b->id;
	CHECKM(r.Stalk(first, 90.f, true), "%s", "the first armory guard is taken"); r.Tell("first guard");
	CHECKM(r.d.Find(first) && r.d.Find(first)->asleep, "%s", "and only sleeps");
	CHECKM(r.Stalk(second, 90.f, false), "%s", "the second is taken"); r.Tell("second guard");
	CHECKM(r.Go(r.o.chest, 150.f, 60.f, true), "%s", "she reaches the strongbox"); r.Wait(0.2f);
	r.g.quests.folk.Say(r.o.id, "", {"Somebody has written a different ending on the lid."});   // a chapter may have its own word on the story of a camp
	CHECKM(r.Press(Verb::Open), "it opens: %s", r.g.prompt.text.c_str());
	CHECKM(r.Said(NoteKind::Talk, "a different ending") == 1, "%s", "the camp tells its old story");
	const Wardrobe& w = r.g.prog.wardrobe;
	CHECKM(w.Owns(ArmorSet::NightHeron, GearSlot::Head) && w.worn[0] == 0 && w.silver > 0, "%s", "the hood is hers, and on her head");
	CHECKM(r.Go({-206.f * kM, 146.f * kM, 600.f}, 200.f, 60.f, true), "%s", "she leaves");
	r.Tell("leaves");
	CHECKM(!r.seen, "%s", "nobody ever knew");
	// The captain may well find the sleeper on his round and shake him awake, but never the other one.
	CHECKM(!r.g.prog.freed.count(r.o.id) && r.Alive() >= 6 && r.Alive() <= 7, "the quay is still theirs, with %d on their feet", r.Alive());

	// Another day. The save remembers the theft and the garrison is whole again.
	Raid s;
	std::string err;
	CHECKM(s.g.LoadGame(r.g.SaveText(), "", err), "%s", err.c_str());
	s.Warp({-222.f * kM, 141.f * kM, 600.f}, 0.f);
	s.Wait(1.f);
	CHECKM(s.Alive() == 8 && s.g.prog.looted.count(s.o.id), "%d are back at their posts", s.Alive());
	size_t folk = 0, shown = 0;
	const auto Folk = [&] { folk = shown = 0; for (size_t i = 0; i < s.world.things.size(); ++i) { if (s.world.things[i].camp == 0) { ++folk; shown += s.g.ThingShown(i) ? 1u : 0u; } } };
	Folk(); CHECKM(folk == 3 && shown == 0, "%zu of %zu traders dare to be there", shown, folk);
	// The bell first, then the captain. With the strongbox gone nothing is left to hold.
	s.Warp({-62.f * kM, 140.f * kM, 400.f}, 180.f); s.Wait(0.5f);
	Fighter* runner = s.Of(Role::Runner);
	CHECKM(runner && s.Stalk(runner->id, 120.f, true), "%s", "the runner sleeps"); s.Tell("runner");
	CHECKM(s.Go(s.o.rope, 150.f, 60.f, true) && s.Press(Verb::Cut), "the bell is cut: %s", s.g.prompt.text.c_str()); s.Tell("bell");
	Fighter* c = s.Of(Role::Captain);
	CHECKM(c != nullptr, "%s", "the captain still walks");
	if (c) { c->hp = c->maxHp * 0.5f; CHECKM(s.Stalk(c->id, 150.f, true), "%s", "a worn captain can be put to sleep"); }
	s.Tell("captain");
	s.Wait(6.f);
	CHECKM(s.g.prog.freed.count(s.o.id) == 1, "%s", "Lantern Quay is free");
	Folk(); CHECKM(shown == 3, "%zu traders arrive", shown);
	bool stop = false;
	for (const Stop& t : s.g.Stops()) { stop = stop || s.o.id == t.id; }
	CHECKM(stop, "%s", "and it can be travelled to");
}
void Force()
{
	Raid r;
	r.d.hero.heals = 8;
	r.Warp({-60.f * kM, 147.f * kM, 600.f}, 180.f);
	r.Wait(1.f);
	r.Go({-108.f * kM, 152.f * kM, 300.f}, 200.f, 20.f, false, false);
	r.Tell("walks in");
	float t = 0.f;
	for (; t < 420.f && !r.g.prog.freed.count(r.o.id) && r.d.hero.act != Act::Dead; t += 1.f / 60.f)
	{
		// Nobody left who knows of her: walk up to the next one.
		const Fighter* next = nullptr;
		for (const Fighter& f : r.d.foes) { if (f.encounter == r.id && f.Alive() && f.role != Role::Archer && (!next || Dist(f.pos, r.g.stride.pos) < Dist(next->pos, r.g.stride.pos))) { next = &f; } }
		if (!r.Foes() && next) { r.Go(next->pos, 300.f, 1.5f, false, false); t += 1.5f; }
		r.Fight();
		for (const Event& e : r.g.events) { ++r.count[e.type]; }
		r.g.events.clear();
		// The archer never comes down. She goes up to him, which the climbing tests cover, so here she is put there.
		Fighter* up = r.Of(Role::Archer);
		if (up && r.Alive() == 1 && Dist2D(up->pos, r.g.stride.pos) > 500.f && r.g.stride.grounded) { r.Warp(up->pos + YawDir(180.f) * 130.f, 0.f); }
	}
	r.Tell("after the fight");
	CHECKM(r.g.prog.freed.count(r.o.id) == 1, "taken by force in %.0f s, %d left, hero %.0f", t, r.Alive(), r.d.hero.hp);
}
void Bell(bool cut)
{
	// She stands in the open and lets them come. One bell, one party of three, and no bell at all once the rope is cut.
	Raid r;
	r.d.invincible = true;
	r.Warp(r.o.rope, 180.f); r.Wait(0.3f);
	if (cut) { CHECKM(r.Press(Verb::Cut), "cut: %s", r.g.prompt.text.c_str()); }
	r.Warp({-128.f * kM, 148.f * kM, 400.f}, 90.f);
	float rang = -1.f; int most = 0;
	for (float t = 0.f; t < 110.f; t += 1.f / 60.f) { r.Step(); const Post* p = r.g.PostOf(r.o); if (p && p->rang && rang < 0.f) { rang = t; } most = std::max(most, r.Alive()); }
	CHECKM(r.seen, "%s", "they see her");
	if (cut) { CHECKM(rang < 0.f && most == 8, "a cut bell stays silent: %.0f s, %d", rang, most); }
	else { CHECKM(rang > 3.f && rang < 60.f && most == 11, "it rings after %.0f s and %d stand there", rang, most); }
}
void Fall()
{
	// She dies among them. They are all there again when she comes back, and the rope is whole.
	Raid r;
	r.Warp({-222.f * kM, 141.f * kM, 600.f}, 0.f); r.Wait(0.5f);
	const Post* p = r.g.PostOf(r.o);
	r.d.hero.hp = 0.f; r.d.hero.act = Act::Dead; r.g.Respawn();
	r.Wait(1.f);
	r.Warp({-222.f * kM, 141.f * kM, 600.f}, 0.f); r.Wait(1.f);
	CHECKM(r.Alive() == 8 && p && p->out && !p->cut && !p->rang, "%d stand there again", r.Alive());
}
void Every(int shard, int shards)
{
	// The same life for every garrison: rounds, alarm, help from the road, victory, and what lies in the strongbox.
	const size_t all = Raid().world.outposts.size();
	CHECKM(all == 4u * kRegions, "%zu garrisons", all);
	std::map<Region, int> sizes;
	for (size_t i = 0; i < all; ++i)
	{
		if (static_cast<int>(i) % shards != shard) { continue; }
		Raid r(i);
		if (*only && r.o.id != only) { continue; }
		const Outpost& o = r.o;
		const char* n = o.name.c_str();
		r.d.invincible = true;
		// Out of sight, a hundred metres up, she only keeps the place awake.
		const auto Float = [&](float s) { for (float t = 0.f; t < s; t += 1.f / 60.f) { r.g.stride.pos = o.pos + Vec3(0.f, 0.f, 4600.f); r.g.stride.vel = {}; r.walk.s = r.g.stride; r.Step(); } };
		Float(0.3f);
		CHECKM(r.Alive() == static_cast<int>(o.guards.size()), "%s: %d of %zu are there", n, r.Alive(), o.guards.size());
		std::map<int, Vec3> from; std::map<int, float> far;
		for (const Fighter& f : r.d.foes) { if (f.encounter == r.id) { from[f.id] = f.pos; } }
		for (int k = 0; k < 40; ++k) { Float(0.5f); for (const Fighter& f : r.d.foes) { if (f.encounter == r.id) { far[f.id] = std::max(far[f.id], Dist2D(f.pos, from[f.id])); CHECKM(std::fabs(f.pos.z - from[f.id].z) < 140.f, "%s: somebody of role %d fell from %.0f to %.0f", n, static_cast<int>(f.role), from[f.id].z, f.pos.z); } } }
		CHECKM(!r.seen, "%s: they saw her in the clouds", n);
		for (const Fighter& f : r.d.foes) { if (f.encounter == r.id) { if (f.beat.size() > 1) { CHECKM(far[f.id] > 500.f, "%s: a round of only %.0f cm", n, far[f.id]); } else { CHECKM(far[f.id] < 60.f, "%s: a post left by %.0f cm", n, far[f.id]); } } }

		// In at the front, and standing there until the bell has rung and help has come.
		r.Warp(OnLand(o.stand.x / kM, o.stand.y / kM), o.standYaw + 180.f);
		float rang = -1.f, came = -1.f; int most = 0, close = 0;
		for (float t = 0.f; t < 120.f; t += 1.f / 60.f)
		{
			r.Step();
			const Post* p = r.g.PostOf(o);
			if (p && p->rang && rang < 0.f) { rang = t; }
			most = std::max(most, r.Alive());
			close = 0; for (const Fighter& f : r.d.foes) { close += f.encounter == r.id && Dist2D(f.pos, r.g.stride.pos) < 1900.f ? 1 : 0; }
			if (most > static_cast<int>(o.guards.size()) && came < 0.f) { came = t; }
			if (came > 0.f && t > came + 40.f) { break; }
		}
		const int party = 3 + static_cast<int>(o.size), men = static_cast<int>(o.guards.size());
		CHECKM(rang > 3.f && rang < 80.f, "%s: the bell rings after %.0f s", n, rang);
		CHECKM(most == men + party, "%s: %d stand there with the relief, not %d", n, most, men + party);
		int archers = 0; for (const Guard& g : o.guards) { archers += g.role == Role::Archer ? 1 : 0; }
		CHECKM(close >= (men + party - archers) * 3 / 4, "%s: only %d of %d have reached her", n, close, men + party);

		int help = 0; for (const Fighter& f : r.d.foes) { help += f.encounter == r.id && f.role == Role::None && Dist2D(f.pos, r.g.stride.pos) < 2600.f ? 1 : 0; }
		CHECKM(help >= party - 1, "%s: only %d of %d came up the road to her", n, help, party);
		if (talk) { for (const Fighter& f : r.d.foes) { if (f.encounter == r.id && f.role != Role::Archer && Dist2D(f.pos, r.g.stride.pos) >= 1900.f) { const Vec3 v = f.pos - o.pos; const float a = -o.standYaw * kDeg; std::printf("  %s: foe %d role %d at front %.1f right %.1f act %d aware %d errand %d\n", n, static_cast<int>(f.kind), static_cast<int>(f.role), (v.x * std::cos(a) - v.y * std::sin(a)) / kM, (v.x * std::sin(a) + v.y * std::cos(a)) / kM, static_cast<int>(f.act), f.aware, f.errand); } } const Vec3 me = r.g.stride.pos; std::printf("  she is at %.0f %.0f %.0f\n", me.x, me.y, me.z); }
		// All of them down.
		for (Fighter& f : r.d.foes) { if (f.encounter == r.id) { f.hp = 0.f; f.act = Act::Dead; f.t = 0.f; } }
		r.Wait(9.f);
		CHECKM(r.g.prog.freed.count(o.id) == 1, "%s is not free", n);
		r.Warp(o.chest, o.chestYaw + 180.f); r.Wait(0.4f);
		r.Press(Verb::Key); r.Wait(0.2f);
		CHECKM(r.Press(Verb::Open), "%s: strongbox: %s", n, r.g.prompt.text.c_str());
		r.Wait(0.2f);
		CHECKM(r.g.prog.wardrobe.rank[static_cast<size_t>(o.region)][static_cast<size_t>(o.size)] >= 0, "%s: no armor in the strongbox", n);
		bool stop = false; for (const auto& s : r.g.Stops()) { stop = stop || s.id == o.id; }
		CHECKM(stop, "%s: no travel post", n);
		++sizes[o.region];
	}
}
} // namespace

int main(int argc, char** argv)
{
	talk = argc > 2;
	only = argc > 3 ? argv[3] : "";
	const char* part = argc > 1 ? argv[1] : "";
	const auto On = [part](const char* n) { return !*part || !std::strcmp(part, n); };
	if (On("layout")) { Layout(); }
	if (On("alone")) { Alone(); }
	if (On("unseen")) { Unseen(); }
	if (On("force")) { Force(); }
	if (On("fall")) { Fall(); }
	if (On("bell")) { Bell(false); Bell(true); }
	if (!std::strncmp(part, "every", 5)) { Every(part[5] ? part[5] - '0' : 0, part[5] ? 4 : 1); }
	return Done("camp");
}
