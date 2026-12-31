// What the skills, the gear and the living roads do for each other, and that nothing is paid twice.
#include "road.h"
#include "ab/Json.h"
#include <cstring>
#include <functional>

/** Everything on the way to a node. */
static void Learn(Rig& r, int node) { for (const int i : r.g.book.CheapestRoute(node, kAllBosses).order) { r.g.book.Buy(i, kAllBosses, 1); } }
static void Give(Rig& r, Ability a) { Learn(r, r.g.graph.NodeOf(a)); CHECK(r.g.book.Has(a)); }
static void Give(Rig& r, Stat s) { for (size_t i = 0; i < r.g.graph.Nodes().size(); ++i) { if (r.g.graph.At(static_cast<int>(i)).stat == s && !r.g.graph.At(static_cast<int>(i)).isAbility) { Learn(r, static_cast<int>(i)); } } CHECK(r.g.book.Mul(s) > 1.05f); }
/** An upgraded thing on the body that does one thing and no more. */
static void Wear(Rig& r, GearSlot g, PerkKind k) { Wardrobe& w = r.g.prog.wardrobe; w.Grant(ArmorSet::NightHeron, g); w.Wear(ArmorSet::NightHeron, g); Traits t; t.rarity = Rarity::Legendary; t.legend = k; w.armor[static_cast<int>(ArmorSet::NightHeron)][static_cast<int>(g)] = t; }
static Wardrobe& W(Rig& r) { return r.g.prog.wardrobe; }
static std::vector<int> Theirs(const Rig& r, int encounter) { std::vector<int> v; for (const Fighter& f : r.g.duel.foes) { if (f.encounter == encounter && f.Alive()) { v.push_back(f.id); } } return v; }
/** An outpost changes hands, as after a fight for it. */
static void Free(Rig& r, int camp) { r.g.prog.freed.insert(r.world.outposts[static_cast<size_t>(camp)].id); r.g.roads.Free(camp, r.g.prog.freed, r.g.prog.hunted, r.g.prog.rescued); Reload(r); r.d.invincible = true; }
/** Somewhere else at once, while everybody stays where he is. */
static void Shift(Rig& r, const Vec3& at, float yaw) { r.g.stride.Reset(at, yaw); r.walk.s = r.g.stride; r.g.lens.Snap(at, yaw); r.d.hero.pos = at; r.d.hero.yaw = yaw; }
/** One of them goes down by a cut in the back. */
static bool Cut(Rig& r, int id)
{
	Fighter* f = r.d.Find(id);
	f->hp = 1.f; f->act = Act::Free; f->mv = nullptr; f->cool = 99.f; f->vel = {};
	Shift(r, f->pos - YawDir(f->yaw) * 130.f, f->yaw);
	r.d.hero.act = Act::Free; r.d.hero.combo = 0;
	Pad p; p.light = true; r.Tick(p);
	for (int k = 0; k < 40; ++k) { f = r.d.Find(id); if (!f || !f->Alive()) { return true; } f->vel = {}; r.Tick(); }
	return false;
}
/** All of them but the last go down, and he knows it. */
static int LastOf(Rig& r, int encounter)
{
	int last = -1;
	for (const int id : Theirs(r, encounter)) { if (!r.d.Find(id)->title) { last = id; } }
	for (const int id : Theirs(r, encounter)) { if (id != last) { Fell(*r.d.Find(id)); } }
	if (Fighter* f = r.d.Find(last)) { f->aware = true; f->cool = 99.f; f->lead = r.g.stride.pos; }
	return last;
}

// ---- Skills on the road ----

/** Whoever rides over a crossing is read there by Hoofprint, and nobody else is. */
static void Hoofprints()
{
	Rig r;
	// Prints on a crossing, and which way they lead.
	const auto Read = [&r](const Vec3& at) { Alone(r, -1); r.Teleport(at + Vec3(60.f, 0.f, 0.f)); r.said.clear(); r.Run(1.2f); Vec3 way; for (const Vec3& p : r.g.prints) { way += Norm(Flat(p - at)); } return Norm(Flat(way)); };
	int rode = 0, walked = 0;
	for (int night = 1; night < 8 && (rode < 4 || walked < 2); ++night)
	{
		r.g.prog.night = night; r.g.roads.Deal(night, {}, {}, {});
		for (size_t i = 0; i < r.g.roads.parties.size(); ++i)
		{
			const Party& q = r.g.roads.parties[i];
			if (!q.on || q.lane < 0 || q.duty != Duty::Walk || r.g.roads.lanes[static_cast<size_t>(q.lane)].loop) { continue; }
			const bool horse = q.band == Band::Escort || std::any_of(q.men.begin(), q.men.end(), [](const Member& m) { return m.rider; });
			if ((horse ? rode : walked) >= (horse ? 4 : 2)) { continue; }
			for (const Crossroad& c : r.g.crossings)
			{
				float s = 0.f, best = 1e9f;
				const float len = r.g.roads.Length(q);
				for (float k = 0.f; k < len; k += 200.f) { if (const float d = Dist2D(r.g.roads.Spot(q, k), c.pos); d < best) { best = d; s = k; } }
				if (best > 250.f || s < 6000.f || s > len - 6000.f) { continue; }
				Vec3 dir;
				for (const int way : {1, -1})
				{
					Begin(r); Give(r, Ability::Hoofprint); r.g.prog.night = night; r.g.roads.Deal(night, {}, {}, {}); Alone(r, static_cast<int>(i));
					Party& p = P(r, static_cast<int>(i));
					p.duty = Duty::Walk; p.at = s - static_cast<float>(way) * 2500.f; p.way = way; p.wait = 0.f; p.hint = 0; p.pos = r.g.roads.Spot(p, p.at);
					// She is far off. The road goes on without her.
					r.Teleport(OnLand(0.f, 58.f));
					for (int k = 0; k < 60 * 60 && (p.at - s) * static_cast<float>(way) < 1500.f; ++k) { r.Tick(); }
					CHECKM((p.at - s) * static_cast<float>(way) >= 1500.f, "%s never got past the crossing", p.id.c_str());
					const Vec3 on = r.g.roads.Spot(p, s + static_cast<float>(way) * 700.f), out = Read(c.pos);
					const Note* said = nullptr; for (const Note& n : r.said) { if (n.a == "Hoofprints") { said = &n; } }
					CHECK(said != nullptr); if (!said) { continue; }
					// Without a rider the prints are those of the garrison's own courier, and the note says where he lives.
					CHECKM((said->b.find("toward") == std::string::npos) == horse, "%s: %s", GetBand(p.band).id, said->b.c_str());
					if (horse) { CHECKM(Dot(out, Norm(Flat(on - c.pos))) > 0.6f, "%s went %.0f, the prints lead %.0f", GetBand(p.band).id, D(DirYaw(on - c.pos)), D(DirYaw(out))); }
				}
				++(horse ? rode : walked);
				break;
			}
		}
	}
	CHECKM(rode == 4 && walked == 2, "%d riders and %d walkers crossed", rode, walked);
}

/** How much more of a road the trained see, on every track that the gear and the roads leave. */
static void Yields()
{
	// Prints of a patrol for the hood that reads them, and ruts of a cart for anybody.
	const auto Far = [](bool have, bool hood)
	{
		Rig r; Begin(r); if (have) { Give(r, Stat::TrailSight); }
		if (hood) { Wear(r, GearSlot::Head, PerkKind::Tracks); }
		const Band b = hood ? Band::Patrol : Band::Escort;
		const int i = Bring(r, b, 9000.f, true, 0, true);
		CHECK(i >= 0); if (i < 0) { return 0.f; }
		// They have passed her long ago.
		Party& p = P(r, i);
		p.at += static_cast<float>(p.way) * 14000.f; p.pos = r.g.roads.Spot(p, p.at); p.shy = true;
		r.Run(1.5f);
		float far = 0.f;
		if (hood) { for (const Vec3& q : r.g.prints) { far = std::max(far, Dist2D(q, r.g.stride.pos)); } }
		else { for (const Print& m : r.g.tracks) { far = std::max(far, Dist2D(m.pos, r.g.stride.pos)); } }
		return far;
	};
	{ const float a = Far(false, true), b = Far(true, true); CHECKM(a > 1500.f && b > a * 1.1f, "a patrol is read at %.0f cm and at %.0f cm", D(a), D(b)); }
	{ const float a = Far(false, false), b = Far(true, false); CHECKM(a > 2500.f && a <= 3500.f && b > 3500.f && b <= 3500.f * 1.301f, "ruts show to %.0f cm and to %.0f cm", D(a), D(b)); }

	// A leader on the road is made out from farther away.
	const auto Seen = [](bool have, float gap)
	{
		Rig r; Begin(r); Give(r, Ability::Lookout); if (have) { Give(r, Stat::SurveyRange); }
		const int i = Bring(r, Band::Patrol, 11500.f, true, 0, true);
		CHECK(i >= 0 && Wait(r, i, 60.f)); if (i < 0) { return false; }
		int chief = -1; for (const int id : Theirs(r, kParties + i)) { if (r.d.Find(id)->title) { chief = id; } }
		CHECK(chief >= 0); if (chief < 0) { return false; }
		// From a tower that somebody put up for this. Everybody stands still.
		const Vec3 at = r.d.Find(chief)->pos;
		for (int k = 0; k < 90; ++k)
		{
			for (Fighter& f : r.d.foes) { f.vel = {}; f.aware = false; f.doubt = 0.f; if (f.id == chief) { f.pos = at; } }
			const Vec3 eye = at + Vec3(-gap, 0.f, 4000.f);
			Shift(r, eye, 0.f); r.g.lens.pitch = -std::atan2(4000.f, gap) / kDeg;
			r.Tick();
		}
		return r.d.Find(chief) && r.d.Find(chief)->tagged > 0.f;
	};
	CHECK(Seen(false, 4000.f)); CHECKM(!Seen(false, 7000.f) && Seen(true, 7000.f), "%s", "a leader at 81 m is for trained eyes");

	// A stone keeps a man of the road looking for longer.
	const auto Held = [](bool have)
	{
		Rig r; Begin(r); if (have) { Give(r, Stat::ToolTime); }
		const int i = Bring(r, Band::Patrol, 11500.f, true, 0, true);
		CHECK(i >= 0 && Wait(r, i, 60.f)); if (i < 0) { return 0.f; }
		const Vec3 at = Lead(r, i);
		r.d.noises.push_back({at + YawDir(P(r, i).yaw + 90.f) * 600.f, 1250.f, true});
		float t = 0.f; int held = 0;
		for (int k = 0; k < 60 * 40; ++k) { r.Tick(); t += 1.f / 60.f; const std::vector<int> men = Theirs(r, kParties + i); bool any = false; for (const int id : men) { const Fighter& f = *r.d.Find(id); any = any || (f.mind == Mind::Curious && f.idle > 0.f); } held += any ? 1 : 0; if (held > 0 && !any) { break; } }
		return static_cast<float>(held) / 60.f;
	};
	{ const float a = Held(false), b = Held(true); CHECKM(a > 1.f && b > a * 1.15f, "a stone holds them for %.1f s and for %.1f s", D(a), D(b)); }

	// Whoever takes things apart well gets more out of everything: a find, a leader, a patrol, a hoard.
	struct Take { int find = 0, chief = 0, road = 0, hoard = 0; };
	const auto Took = [](bool have)
	{
		Take t;
		Rig r; Begin(r); if (have) { Give(r, Stat::SalvageYield); }
		uint32_t id = 0; W(r).Gain(0, Rarity::Epic, &id); r.g.atShrine = "test";
		int was = W(r).salvage; CHECK(r.g.Salvage(id)); t.find = W(r).salvage - was; r.g.atShrine.clear();
		int i = Bring(r, Band::Patrol, 11500.f, true, 0, true);
		CHECK(i >= 0 && Wait(r, i, 60.f)); if (i < 0) { return t; }
		const std::vector<int> men = Theirs(r, kParties + i);
		for (const int m : men) { r.d.Find(m)->cool = 99.f; }
		was = W(r).salvage; CHECK(Cut(r, men[0])); t.chief = W(r).salvage - was;
		was = W(r).salvage; for (const int m : men) { if (Fighter* f = r.d.Find(m)) { Fell(*f); } } r.said.clear(); r.Run(2.f); t.road = W(r).salvage - was;
		// The note says the true number.
		bool told = false; for (const Note& n : r.said) { told = told || (n.a == "The road is clear" && n.b.find(" " + std::to_string(t.road) + " salvage") != std::string::npos); } CHECK(told);
		Begin(r); if (have) { Give(r, Stat::SalvageYield); }
		i = Bring(r, Band::Hunter, 11500.f);
		CHECK(i >= 0 && Wait(r, i, 90.f)); if (i < 0) { return t; }
		was = W(r).salvage; for (Fighter& f : r.d.foes) { if (f.encounter == kParties + i) { Fell(f); } } r.said.clear(); r.Run(1.f); t.hoard = W(r).salvage - was;
		told = false; for (const Note& n : r.said) { told = told || (n.a == "A hunter's hoard" && n.b.find(" " + std::to_string(t.hoard) + " salvage") != std::string::npos); } CHECK(told);
		return t;
	};
	const Take a = Took(false), b = Took(true);
	const auto More = [](int x) { return static_cast<int>(static_cast<float>(x) * 1.3f + 0.5f); };
	CHECKM(a.find == GetRarity(Rarity::Epic).salvage && b.find == More(a.find), "a find breaks into %d and %d", a.find, b.find);
	CHECKM(a.chief == 2 && b.chief == 3, "a leader leaves %d and %d", a.chief, b.chief);
	CHECKM(a.road >= 1 && b.road == More(a.road), "a patrol leaves %d and %d", a.road, b.road);
	CHECKM(a.hoard == 12 && b.hoard == 16, "a hoard holds %d and %d", a.hoard, b.hoard);
}

// ---- One kind of patrol ----

static void Leaders()
{
	for (const Band b : {Band::Patrol, Band::Archers, Band::Ambush, Band::Pack, Band::Hunter})
	{
		Rig r; Begin(r); r.g.roads.Deal(1, {}, {}, {});
		if (b == Band::Ambush) { for (int n = 1; n < 9; ++n) { r.g.prog.night = n; r.g.roads.Deal(n, {}, {}, {}); if (std::any_of(r.g.roads.parties.begin(), r.g.roads.parties.end(), [](const Party& p) { return p.on && p.band == Band::Ambush; })) { break; } } }
		const int i = Bring(r, b, 12000.f);
		CHECKM(i >= 0 && Wait(r, i, 90.f), "no %s", GetBand(b).id); if (i < 0) { continue; }
		int chiefs = 0, chief = -1;
		for (const int id : Theirs(r, kParties + i)) { const Fighter& f = *r.d.Find(id); if (f.title && !f.elite) { ++chiefs; chief = id; CHECK(f.role != Role::Runner && std::strcmp(f.title, b == Band::Ambush ? "Robber chief" : "Patrol leader") == 0); } }
		CHECKM(chiefs == (b == Band::Pack || b == Band::Hunter ? 0 : 1), "%s: %d leaders", GetBand(b).id, chiefs);
		if (chief < 0) { continue; }
		// He is a quarter tougher than another of his kind.
		const Fighter& f = *r.d.Find(chief);
		const float hp = r.d.Find(r.d.AddFoe(f.kind, f.pos + Vec3(90000.f, 0.f, 0.f), 0.f, 5000, r.g.Scale()))->maxHp;
		CHECKM(std::fabs(r.d.Find(chief)->maxHp / hp - 1.25f) < 0.01f, "%.0f against %.0f", D(r.d.Find(chief)->maxHp), D(hp));
		// Once he has fallen nobody takes his place, also not when they leave the world and come back.
		Fell(*r.d.Find(chief)); r.Run(0.3f);
		r.Teleport(r.world.FindThing("shrine-white")->pos + Vec3(300.f, 0.f, 0.f)); r.Run(1.f); CHECK(!P(r, i).out);
		CHECK(Meet(r, i)); for (const int id : Theirs(r, kParties + i)) { CHECK(!r.d.Find(id)->title); }
	}

	// A patrol on the road against the watch of a street: the same leader, flight, prints, pay and count for work.
	const auto Beat = [](bool road, int* men)
	{
		Rig r; if (road) { Begin(r); } else { r.g.NewGame(); r.g.SkipIntro(); r.d.invincible = true; r.g.roaming = false; }
		int id = -1;
		if (road) { const int i = Bring(r, Band::Patrol, 11500.f, true, 0, true); CHECK(i >= 0 && Wait(r, i, 60.f)); id = kParties + i; }
		else { r.Teleport(OnLand(0.f, 58.f), 0.f); r.Run(0.3f); for (size_t e = 0; e < r.world.encounters.size(); ++e) { if (r.world.encounters[e].id == "market-watch") { id = static_cast<int>(e); } } }
		Wear(r, GearSlot::Head, PerkKind::LastTrail);
		Wardrobe& w = W(r);
		w.contract = Contract(); w.contract.job = Job::Patrols; w.contract.need = 4; w.contract.from = r.world.outposts[0].id;
		const std::vector<int> all = Theirs(r, id);
		*men = static_cast<int>(all.size()); CHECKM(all.size() >= 3, "%zu of them", all.size());
		const int silver = w.silver, scrap = w.salvage;
		const int last = LastOf(r, id);
		bool ran = false; size_t prints = 0;
		for (int k = 0; k < 60 * 7; ++k) { r.Tick(); if (const Fighter* f = r.d.Find(last)) { ran = ran || f->errand; prints = std::max(prints, r.g.prints.size()); } }
		CHECKM(ran && prints > 0, "%s: the last man %s and leaves %zu prints", road ? "road" : "street", ran ? "runs" : "stays", prints);
		if (Fighter* f = r.d.Find(last)) { if (f->Alive()) { Fell(*f); } }
		r.Run(2.f);
		CHECKM(w.silver - silver == 10 + 5 * *men && w.salvage - scrap == 1 + *men / 3, "%s: %d silver and %d salvage for %d", road ? "road" : "street", w.silver - silver, w.salvage - scrap, *men);
		CHECK(w.contract.have == 1 && r.Said(NoteKind::Toast, "The road is clear") == 1);
		// Not once more, however long she waits.
		const int now = w.silver; r.Run(20.f); CHECK(w.silver == now && w.contract.have == 1);
	};
	int a = 0, b = 0;
	Beat(true, &a); Beat(false, &b);
	std::printf("  %d on the road, %d in the street\n", a, b);

	// The street of a watch is theirs. No way of the traffic leads through it, and nobody hostile appears there.
	Rig r; r.g.NewGame();
	int streets = 0;
	for (const Encounter& e : r.world.encounters)
	{
		if (e.path.size() < 2) { continue; }
		++streets;
		for (const Traffic::Lane& l : r.g.roads.lanes)
		{
			float gap = 1e9f;
			for (size_t k = 0; k + 1 < l.way.size(); ++k) { for (float t = 0.f; t < 1.f; t += 0.25f) { for (const Vec3& p : e.path) { gap = std::min(gap, Dist2D(Mix(l.way[k], l.way[k + 1], t), p)); } } }
			CHECKM(gap > 4500.f, "%s passes %s at %.0f m", l.id.c_str(), e.id.c_str(), D(gap / kM));
		}
	}
	CHECKM(streets == 3, "%d watched streets", streets);
}

// ---- One way to trade ----

static void Stalls()
{
	Rig r; Begin(r);
	Wardrobe& w = W(r);
	const Outpost& o = r.world.outposts[0];
	Free(r, 0);
	// At an outpost.
	const Thing& man = *r.world.FindThing("freed-" + o.id + "-trader");
	CHECK(r.Touch(man.id, Verb::Talk)); CHECK(r.g.atTrader == o.id && r.g.barter < 0);
	Stall s = r.g.StallHere(); CHECK(s.Open() && s.who == man.name && s.place == o.name);
	CHECKM(r.g.Wares(s).size() == 3 && r.g.Offers(s).size() == 4 && r.g.Work(s).job != Job::Count, "%s", "goods, finds and work at an outpost");
	w.silver = 9000; r.d.hero.heals = 0;
	const int full = GetRarity(r.g.Wares(s)[0].rarity).price;
	CHECK(r.g.Wares(s)[0].price == static_cast<int>(static_cast<float>(full) * 0.95f + 0.5f) && r.g.Offers(s)[0].price == 29);
	int left = w.silver - r.g.Wares(s)[0].price; const size_t had = w.finds.size();
	CHECK(r.g.Buy(s, 0) && !r.g.Buy(s, 0) && w.silver == left && w.finds.size() == had + 1);
	left -= r.g.Offers(s)[0].price; CHECK(r.g.Deal(s, 0) && r.d.hero.heals == 1 && w.silver == left);
	// Haggling moves the finds and the goods alike.
	const float before = r.g.Rate(s); const int ware = r.g.Wares(s)[1].price, scrap = r.g.Offers(s)[1].price;
	CHECK(r.g.Deal(s, 3)); const float after = r.g.Rate(s); const int sign = after < before ? -1 : 1;
	CHECKM((r.g.Wares(s)[1].price - ware) * sign > 0 && (r.g.Offers(s)[1].price - scrap) * sign > 0, "%.2f and then %.2f", D(before), D(after));
	CHECK(r.g.Offers(s)[3].text == "Ask for news"); CHECK(r.g.Deal(s, 3) && r.g.Rate(s) == after);
	CHECK(r.g.TakeWork(s) && w.contract.On() && w.contract.from == o.id && !r.g.TakeWork(s));
	// Arrows lie beside the cloth and follow the same rate. One talk opens one page, not two.
	const auto Arrows = [&](const Stall& at)
	{
		const AmmoDef& d = GetAmmo(Ammo::Arrow);
		r.g.prog.quiver.Of(Ammo::Arrow) = 0; const int silver = w.silver, price = r.g.Price(Ammo::Arrow);
		CHECKM(price == std::max(1, static_cast<int>(static_cast<float>(d.price) * r.g.Rate(at) + 0.5f)), "%d silver for %d arrows at %.2f", price, d.lot, D(r.g.Rate(at)));
		CHECK(r.g.atStall.empty() && r.g.Buy(Ammo::Arrow) && r.g.prog.quiver.Of(Ammo::Arrow) == d.lot && w.silver == silver - price);
	};
	Arrows(s);
	r.g.LeaveStall(); CHECK(r.g.atTrader.empty());

	// On the road: one prompt for one person, the same page, and the work is paid for here as well.
	const int i = Bring(r, Band::Merchant, 11500.f);
	CHECK(i >= 0 && Wait(r, i, 60.f)); if (i < 0) { return; }
	CHECK(Greet(r, i)); CHECK(r.g.atTrader == P(r, i).id);
	CHECKM(r.Said(NoteKind::Talk, r.g.PasserName(i)) == 1, "%d greetings", r.Said(NoteKind::Talk, r.g.PasserName(i)));
	s = r.g.StallHere(); CHECK(s.Open() && s.party == i && s.who == r.g.PasserName(i) && s.place.empty());
	CHECK(r.g.Wares(s).size() == 3 && r.g.Offers(s).size() == 4);
	CHECK(!r.g.TakeWork(s)); CHECK(r.g.PayWork() == false);
	w.contract.have = w.contract.need;
	const Contract job = w.contract; const int silver = w.silver, contracts = w.contracts;
	CHECK(r.g.PayWork()); CHECKM(w.silver - silver >= 100 && !w.contract.On() && w.contracts == contracts + 1, "%d silver for %d", w.silver - silver, static_cast<int>(job.job));
	CHECK(!r.g.PayWork()); const int paid = w.silver;
	CHECK(r.g.TakeWork(s) && w.contract.from == P(r, i).id);
	const std::vector<Ware> v = r.g.Wares(s); w.silver = 9000;
	CHECK(r.g.Buy(s, 2) && r.g.Wares(s)[2].sold && w.silver == 9000 - v[2].price); Arrows(s); w.silver = paid;
	r.g.LeaveStall(); CHECK(r.g.barter < 0);

	// The keys: he stands in front of her, and there is exactly one thing to press for him.
	r.Run(0.5f); std::set<std::string> asked;
	for (int k = 0; k < 60 * 4; ++k) { Pad p; p.move = Norm(Flat(Lead(r, i) - r.g.stride.pos)) * (Dist2D(Lead(r, i), r.g.stride.pos) > 170.f ? 1.f : 0.f); r.Tick(p); if (r.g.prompt.verb != Verb::None) { asked.insert(r.g.prompt.text); } }
	std::string who = r.g.PasserName(i); who[0] = static_cast<char>(who[0] | 0x20);
	CHECKM(asked.size() == 1 && *asked.begin() == "Trade with the " + who, "%zu prompts: %s", asked.size(), asked.empty() ? "" : asked.begin()->c_str());
	// He walks on, and the cloth is rolled up. So it is when a fight begins.
	CHECK(Greet(r, i)); const int foe = r.d.AddFoe(Foe::Watchman, r.g.stride.pos + Vec3(500.f, 0.f, 0.f), 180.f, 5000);
	r.d.Find(foe)->aware = true; r.Run(0.5f); CHECK(r.g.barter < 0 && r.g.atTrader.empty() && !r.g.StallHere().Open());
	r.d.Remove(foe);
	// Farmers sell bread and no more.
	Begin(r); r.g.roads.Deal(0, {}, {}, {});
	const int f = Bring(r, Band::Walkers, 11500.f);
	CHECK(f >= 0 && Wait(r, f, 60.f) && Greet(r, f)); CHECK(r.g.atTrader.empty() && !r.g.StallHere().Open() && r.g.Offers().size() == 3);
	w.silver = 500; r.g.prog.quiver.Of(Ammo::Arrow) = 0; CHECK(!r.g.Buy(Ammo::Arrow) && w.silver == 500);
	// Between the trader of an outpost and a merchant beside him the nearer one is meant, and one only.
	Begin(r); Free(r, 0); Alone(r, -1);
	int m = -1; for (size_t k = 0; k < r.g.roads.parties.size(); ++k) { if (r.g.roads.parties[k].band == Band::Merchant) { m = static_cast<int>(k); } }
	CHECK(m >= 0); if (m < 0) { return; }
	r.Teleport(man.pos + Vec3(120.f, 0.f, 0.f)); r.Run(0.3f);
	for (const float gap : {240.f, 50.f})
	{
		Passer q; q.party = m; q.mood = Passer::Mood::Stand; q.pos = r.g.stride.pos + Vec3(0.f, gap, 0.f);
		r.g.passers.assign(1, q); r.Tick();
		CHECKM(r.g.prompt.verb == (gap > 200.f ? Verb::Talk : Verb::Hail) && r.g.prompt.text.find("Trade with ") == 0, "a merchant at %.0f cm: '%s'", D(gap), r.g.prompt.text.c_str());
	}
}

// ---- Once ----

/** Loads three times, waits each time, and comes back to the place. Nothing may be paid again. */
static void Same(Rig& r, const char* what, const std::function<void()>& back)
{
	const int xp = Xp(r); const Wardrobe w = W(r); const size_t rescued = r.g.prog.rescued.size(), hunted = r.g.prog.hunted.size();
	for (int k = 0; k < 3; ++k)
	{
		Reload(r); r.d.invincible = true; back(); r.Run(3.f);
		CHECKM(Xp(r) == xp && W(r).silver == w.silver && W(r).salvage == w.salvage && W(r).ingots == w.ingots && W(r).contract.have == w.contract.have && W(r).contracts == w.contracts && r.g.prog.rescued.size() == rescued && r.g.prog.hunted.size() == hunted,
			"%s, load %d: %d XP, %d silver, %d salvage, %d work more", what, k + 1, Xp(r) - xp, W(r).silver - w.silver, W(r).salvage - w.salvage, W(r).contract.have - w.contract.have);
	}
}
static void Once()
{
	const auto Job_ = [](Rig& r) { Contract c; c.job = Job::Patrols; c.need = 9; c.from = r.world.outposts[0].id; W(r).contract = c; };
	{ // A patrol on the road.
		Rig r; Begin(r); Job_(r);
		const int i = Bring(r, Band::Patrol, 11500.f, true, 0, true); CHECK(i >= 0 && Wait(r, i, 60.f));
		const int silver = W(r).silver;
		for (const int id : Theirs(r, kParties + i)) { Fell(*r.d.Find(id)); } r.Run(2.f);
		CHECK(W(r).silver > silver && W(r).contract.have == 1);
		Same(r, "a patrol", [&] { Busy(r); CHECK(P(r, i).duty == Duty::Gone && !P(r, i).out); });
	}
	{ // The watch of a street. It is back after a rest, as she knows it, and only then worth something again.
		Rig r; r.g.NewGame(); r.g.SkipIntro(); r.d.invincible = true; r.g.roaming = false; Job_(r);
		int id = -1; for (size_t e = 0; e < r.world.encounters.size(); ++e) { if (r.world.encounters[e].id == "market-watch") { id = static_cast<int>(e); } }
		const auto There = [&] { r.Teleport(OnLand(0.f, 58.f), 0.f); r.Run(0.3f); };
		There(); CHECK(Theirs(r, id).size() == 3);
		for (const int k : Theirs(r, id)) { Fell(*r.d.Find(k)); } r.Run(1.f);
		CHECK(W(r).contract.have == 1 && r.g.prog.broken.count("market-watch") == 1);
		Same(r, "a street watch", [&] { There(); CHECKM(Theirs(r, id).empty(), "%s", "the watch is back after a load"); });
		CHECK(r.Touch("shrine-crownreach", Verb::Rest)); r.g.atShrine.clear(); r.Tick(); CHECK(r.g.prog.broken.empty());
		There(); CHECKM(Theirs(r, id).size() == 3, "%zu in the market after a night", Theirs(r, id).size());
	}
	for (const Band b : {Band::Traveller, Band::Caravan})
	{
		Rig r; Begin(r); Job_(r);
		for (int n = 1; n < 9; ++n) { r.g.prog.night = n; r.g.roads.Deal(n, {}, {}, {}); if (std::any_of(r.g.roads.parties.begin(), r.g.roads.parties.end(), [b](const Party& p) { return p.on && p.band == b; })) { break; } }
		const int i = Bring(r, b, 12200.f); CHECK(i >= 0 && Wait(r, i, 20.f));
		const int silver = W(r).silver;
		for (const int id : Theirs(r, kParties + i)) { Fell(*r.d.Find(id)); } r.Run(1.f);
		CHECK(r.g.prog.rescued.size() == (b == Band::Traveller ? 1u : 0u) && W(r).silver - silver == (b == Band::Caravan ? 60 : 0));
		// People who were saved are not a patrol that was beaten.
		CHECK(W(r).contract.have == 0 && r.Said(NoteKind::Toast, "The road is clear") == 0);
		Same(r, GetBand(b).id, [&] { CHECK(Meet(r, i)); r.g.quiet = 100.f; });
	}
	{ // A named hunter, and a contract that is paid.
		Rig r; Begin(r);
		const int i = Bring(r, Band::Hunter, 11500.f); CHECK(i >= 0 && Wait(r, i, 90.f));
		const int silver = W(r).silver;
		for (const int id : Theirs(r, kParties + i)) { Fell(*r.d.Find(id)); } r.Run(1.f);
		CHECKM(W(r).silver - silver == 320, "%d silver", W(r).silver - silver);
		Same(r, "a hunter", [&] { Busy(r); CHECK(!P(r, i).on || P(r, i).duty == Duty::Gone); });
		r.g.NewNight(); CHECK(!P(r, i).on);
		const Outpost& o = r.world.outposts[0]; Free(r, 0);
		const Vec3 stall = r.world.FindThing("freed-" + o.id + "-trader")->pos + Vec3(120.f, 0.f, 0.f);
		r.Teleport(stall); r.Run(0.3f);
		CHECK(r.g.TakeWork(o)); W(r).contract.have = W(r).contract.need; const int poor = W(r).silver;
		Reload(r); r.Teleport(stall); r.Run(0.3f); CHECK(W(r).contract.Done() && r.g.PayWork() && W(r).silver > poor);
		Same(r, "a contract", [&] { r.Teleport(stall); r.Run(0.3f); CHECK(!r.g.PayWork()); });
	}
}

// ---- Saves ----

static std::string Wrap(const Json& j, int version) { const std::string b = j.Dump(); char h[64]; std::snprintf(h, sizeof(h), "AFTERBELL-SAVE %d %08x\n", version, Checksum(b)); return h + b; }
static void Saves()
{
	// A game in which everything new has been used once.
	Rig r; Begin(r);
	Wardrobe& w = W(r);
	for (int k = 0; k < 6; ++k) { r.g.prog.freed.insert(r.world.outposts[static_cast<size_t>(k)].id); }
	r.g.prog.crossed = true; r.g.prog.bosses = 7; r.g.prog.level = kMaxLevel;
	for (int k = 0; k < 5; ++k) { uint32_t id = 0; w.Gain(k * 3, Rarity::Rare, &id); for (int h = 0; h < kPegs; ++h) { if (w.hung[h] == 0 && w.HangUp(id, static_cast<Peg>(h))) { break; } } }
	Wear(r, GearSlot::Head, PerkKind::Tracks); w.silver = 1234; w.salvage = 56; w.ingots = 7; w.seals = 2; w.hunts = 5; w.turns = 3; w.contracts = 2; w.claims.insert("boss-x"); w.bought.insert("x-1");
	w.contract.job = Job::Elites; w.contract.need = 6; w.contract.have = 2; w.contract.from = r.world.outposts[1].id;
	r.g.prog.broken = {"market-watch", "west-lane"}; r.g.prog.hunted.insert("crownreach-hunter"); r.g.prog.night = 4;
	for (const Buried& b : r.g.buried) { r.g.prog.buried.insert(b.id); }
	Give(r, Ability::Hoofprint); Give(r, Stat::TrailSight);
	r.g.roads.Deal(4, r.g.prog.freed, r.g.prog.hunted, {});
	const int i = Bring(r, Band::Courier, 15000.f, true, 0, true); CHECK(i >= 0 && Wait(r, i, 60.f));
	for (Fighter& f : r.d.foes) { if (f.encounter == kParties + i) { f.aware = true; } } r.Run(4.f);
	r.g.prog.safe = OnLand(0.f, 58.f);
	const std::string text = r.g.SaveText();
	std::string e; const Json all = Json::Parse(text.substr(text.find('\n') + 1), e);
	static const char* optional[] = {"crossed", "post", "buried", "armorTraits", "weaponTraits", "look", "finds", "hung", "nextFind", "seals", "gearSeed", "claims", "bought", "hunts", "rematches", "contracts", "turns", "contract",
		"hour", "night", "parties", "errands", "alerts", "quiet", "hunted", "broken", "arms"};
	for (const char* k : optional) { CHECKM(!all[k].IsNull(), "no key %s in the save", k); }

	Rng dice(77);
	const int shrines = static_cast<int>(r.g.prog.shrines.size());
	for (int k = 0; k < 60; ++k)
	{
		// The first is a save from before all three. Then one key at a time is missing, and then any of them.
		Json j = Json::Object(); std::string lost;
		for (const auto& [name, v] : all.Fields())
		{
			int at = -1; for (int n = 0; n < static_cast<int>(std::size(optional)); ++n) { if (name == optional[n]) { at = n; } }
			const bool drop = at >= 0 && (k == 0 || (k <= static_cast<int>(std::size(optional)) ? at == k - 1 : dice.P(0.5f)));
			if (drop) { lost += name + " "; } else { j.Set(name, v); }
		}
		const int version = k == 0 || k % 3 == 1 ? 3 : 4;
		CHECKM(r.g.LoadGame(Wrap(j, version), "", e), "version %d without %s: %s", version, lost.c_str(), e.c_str());
		CHECKM(r.g.prog.freed.size() == 6 && r.g.prog.bosses == 7 && W(r).silver == 1234 && W(r).ingots >= 7 && static_cast<int>(r.g.prog.shrines.size()) == shrines && r.g.book.Has(Ability::Hoofprint) && W(r).Owns(ArmorSet::NightHeron, GearSlot::Head), "version %d without %s", version, lost.c_str());
		CHECK((r.g.prog.broken.size() == 2) == !j["broken"].IsNull() && (r.g.prog.hunted.size() == 1) == !j["hunted"].IsNull() && (W(r).contract.job == Job::Elites) == !j["contract"].IsNull());
		// It is a whole game: it runs, it saves, and that save is the same after a load.
		r.d.invincible = true; r.Run(1.f);
		const std::string next = r.g.SaveText(); CHECKM(r.g.LoadGame(next, "", e) && r.g.SaveText() == next, "version %d without %s changes when it is loaded again", version, lost.c_str());
	}
	// She may rest on the far shore: y beyond four kilometres.
	r.g.prog.safe = Vec3(1200.f, 540000.f, 300.f); r.g.prog.safeYaw = 12.f;
	Progress p; SkillBook book; book.Bind(&r.g.graph); CHECK(DecodeSave(EncodeSave(r.g.prog, r.g.book), p, book, e)); CHECKM(Dist(p.safe, r.g.prog.safe) < 1.f, "%.0f of 540000", D(p.safe.y));
}

int main(int argc, char** argv)
{
	std::setvbuf(stdout, nullptr, _IOLBF, 4096);
	const char* what = argc > 1 ? argv[1] : "all";
	const struct { const char* name; void (*go)(); } all[] = {{"hoofprints", Hoofprints}, {"yields", Yields}, {"leaders", Leaders}, {"stalls", Stalls}, {"once", Once}, {"saves", Saves}};
	for (const auto& [name, go] : all) { if (!std::strcmp(what, "all") || !std::strcmp(what, name)) { std::printf("%s\n", name); go(); } }
	return Done("join");
}
