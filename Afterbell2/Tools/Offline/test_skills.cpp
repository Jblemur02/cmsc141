#include "ab/Math.h"
#include "ab/Skills.h"
#include "check.h"
using namespace ab;

static std::string Replace(std::string s, const std::string& a, const std::string& b)
{
	const size_t p = s.find(a);
	if (p != std::string::npos) { s.replace(p, a.size(), b); }
	return s;
}

int main()
{
	const std::string text = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Data/Afterbell-Skills-v2.json");
	SkillGraph g;
	std::string err;
	CHECKM(g.Load(text, err), "%s", err.c_str());
	CHECK(g.Nodes().size() == 1200);
	CHECK(g.Edges().size() == 1476);
	CHECK(g.FreeEntries().size() == 12);
	CHECK(g.ChartName(0) == "Origins" && g.ChartName(1) == "Frontier");
	int perChart[kCharts] = {}, perSchool[kSchools] = {}, gated = 0;
	for (const SkillNode& n : g.Nodes()) { ++perChart[ChartOf(n.school)]; ++perSchool[static_cast<int>(n.school)]; gated += n.gate.Any() ? 1 : 0; }
	CHECK(perChart[0] == 600 && perChart[1] == 600 && gated == 7);
	for (const int n : perSchool) { CHECK(n == 100); }
	CHECK(g.Budget().All() == 1200 && g.Budget().bosses == 24);
	// The first sixty abilities and the first six hundred ids are where they were in the first list, so old saves and old code still mean the same.
	{
		static const char* names[6] = {"blade", "ward", "stride", "echo", "spirit", "vigor"};
		for (int s = 0; s < 6; ++s) { for (int t = 1; t <= 10; ++t) { for (int i = 0; i < 10; ++i) { char id[32]; std::snprintf(id, sizeof(id), "%s-%02d-%d", names[s], t, i); const int k = g.Find(id); CHECKM(k >= 0 && k < 600 && g.At(k).tier == t && static_cast<int>(g.At(k).school) == s && g.At(k).isAbility == (i == 1), "%s", id); if (i == 1 && k >= 0) { CHECK(static_cast<int>(g.At(k).ability) == s * 10 + t - 1); } } } }
		CHECK(g.At(g.NodeOf(Ability::LastCrossing)).name == "Last Crossing" && static_cast<int>(Ability::LastCrossing) == 59 && static_cast<int>(Ability::LastEscort) == 119 && static_cast<int>(Stat::StatusRecovery) == 17 && static_cast<int>(Stat::AllyGuard) == 35);
		CHECK(g.At(g.NodeOf(Ability::SoftHand)).id == "rider-01-1" && g.At(g.NodeOf(Ability::LastEscort)).id == "resolve-10-1" && g.At(g.NodeOf(Ability::VanishingAct)).name == "Vanishing Act");
	}

	// Damaged files are refused with a reason.
	SkillGraph bad;
	CHECK(!bad.Load("", err) && !err.empty());
	CHECK(!bad.Load(text.substr(0, 5000), err));
	CHECK(!bad.Load(Replace(text, "\"blade-01-3\"", "\"blade-01-2\""), err));
	CHECK(!bad.Load(Replace(text, "2 different bosses defeated", "a few bosses defeated"), err));
	CHECK(!bad.Load(Replace(text, "\"cost\": 1", "\"cost\": 2"), err));
	CHECK(!bad.Load(Replace(text, "\"version\": 2", "\"version\": 1"), err));
	CHECK(!bad.Load(Replace(text, "\"levelUps\": 480", "\"levelUps\": 479"), err));
	CHECK(!bad.Load(Replace(text, "2 different bosses defeated", "25 different bosses defeated"), err));
	{
		// A link moved to the other chart, and one that loses a crossing, are both noticed.
		const auto Moved = [&](const std::string& a, const std::string& b, const std::string& to) { const std::string gap = ",\n   ", was = "\"" + a + "\"" + gap + "\"" + b + "\""; return text.find(was) == std::string::npos ? std::string() : Replace(text, was, "\"" + a + "\"" + gap + "\"" + to + "\""); };
		const std::string over = Moved("blade-03-8", "ward-03-4", "rider-03-4"), skip = Moved("blade-03-8", "ward-03-4", "stride-03-4");
		CHECK(!over.empty() && !bad.Load(over, err)); CHECKM(err.find("two charts") != std::string::npos, "%s", err.c_str());
		CHECK(!skip.empty() && !bad.Load(skip, err)); CHECKM(err.find("skips") != std::string::npos, "%s", err.c_str());
	}

	const auto node = [&](Ability a) { return g.NodeOf(a); };
	SkillBook b;
	b.Bind(&g);
	CHECK(b.Count() == 0);
	CHECK(!b.CanBuy(node(Ability::DrawCut), 0, 5));                // not touching the centre yet
	CHECK(b.CanBuy(g.Find("blade-01-0"), 0, 1));
	CHECK(!b.CanBuy(g.Find("blade-01-0"), 0, 0));                  // no points
	CHECK(b.Buy(g.Find("blade-01-0"), 0, 1));
	CHECK(b.Buy(node(Ability::DrawCut), 0, 1));
	CHECK(b.Has(Ability::DrawCut));
	CHECK(b.Bonus(Stat::LightDamage) > 0.0099f && b.Bonus(Stat::LightDamage) < 0.0101f);
	CHECK(!b.Buy(node(Ability::DrawCut), 0, 1));                   // no double purchase

	// The opening two points can buy Sidewinder's road but not Sidewinder itself: wall running is an early investment.
	SkillBook c;
	c.Bind(&g);
	const SkillRoute side = c.CheapestRoute(node(Ability::Sidewinder), 0);
	CHECKM(side.legal && side.Cost() == 4, "%d", side.Cost());

	// Gates.
	CHECK(!c.CheapestRoute(node(Ability::ThreadStep), 1).legal);
	const SkillRoute thread = c.CheapestRoute(node(Ability::ThreadStep), 2);
	CHECKM(thread.legal && thread.Cost() == 8, "%d", thread.Cost());
	CHECK(!c.CheapestRoute(node(Ability::CloudWalk), 5).legal);
	const SkillRoute cloud = c.CheapestRoute(node(Ability::CloudWalk), 6);
	CHECKM(cloud.legal && cloud.Cost() == 20, "%d", cloud.Cost());
	const SkillRoute high = c.CheapestRoute(node(Ability::HighNote), 2);
	bool viaThread = false;
	for (const int i : high.order) { viaThread = viaThread || i == node(Ability::ThreadStep); }
	CHECK(high.legal && viaThread);
	const SkillRoute chime = c.CheapestRoute(node(Ability::Chime), 0);
	bool viaLantern = false;
	for (const int i : chime.order) { viaLantern = viaLantern || i == node(Ability::Lantern); }
	CHECK(chime.legal && viaLantern);

	// Every offered route can be bought in the order shown, for every node, from several half-built states.
	Rng rng(99);
	for (int trial = 0; trial < 6; ++trial)
	{
		SkillBook base;
		base.Bind(&g);
		const int bosses = trial * 2;
		for (int k = 0; k < trial * 90; ++k)
		{
			std::vector<int> open;
			for (int i = 0; i < 1200; ++i) { if (base.CanBuy(i, bosses, 1)) { open.push_back(i); } }
			base.Buy(open[static_cast<size_t>(rng.I(static_cast<int>(open.size())))], bosses, 1);
		}
		int illegal = 0;
		for (int i = 0; i < 1200; i += (trial == 0 ? 1 : 7))
		{
			const SkillRoute r = base.CheapestRoute(i, bosses);
			if (!r.legal) { ++illegal; CHECK(!r.blockedBy.empty()); continue; }
			SkillBook w;
			w.Bind(&g);
			w.LoadIds(base.SaveIds(), bosses);
			bool ok = true;
			for (const int n : r.order) { ok = ok && w.Buy(n, bosses, 1); }
			CHECKM(ok && w.Owns(i), "route to %s", g.At(i).id.c_str());
		}
		if (bosses >= 6) { CHECK(illegal == 0); }

		// Refund: nothing left behind may be cut off or missing its gate, and the preview tells the truth.
		if (base.Count() > 0)
		{
			for (int k = 0; k < 40; ++k)
			{
				const std::vector<std::string> ids = base.SaveIds();
				const int pick = g.Find(ids[static_cast<size_t>(rng.I(static_cast<int>(ids.size())))]);
				SkillBook w;
				w.Bind(&g);
				CHECK(w.LoadIds(ids, bosses) == 0);
				const size_t promised = w.RefundPreview(pick, bosses).size();
				const int removed = w.Refund(pick, bosses);
				CHECK(static_cast<size_t>(removed) == promised && removed >= 1);
				CHECK(w.Count() == base.Count() - removed);
				SkillBook again;
				again.Bind(&g);
				CHECK(again.LoadIds(w.SaveIds(), bosses) == 0);
			}
		}
	}

	// Losing Thread Step also removes what it gated, even across the map.
	SkillBook h;
	h.Bind(&g);
	for (const int i : c.CheapestRoute(node(Ability::HighNote), 6).order) { CHECK(h.Buy(i, 6, 1)); }
	CHECK(h.Has(Ability::HighNote));
	h.Refund(node(Ability::ThreadStep), 6);
	CHECK(!h.Has(Ability::HighNote) && !h.Has(Ability::ThreadStep));

	// Every gate holds on every way in: from its own path, from the side routes and from the neighbor school's crossing.
	for (int i = 0; i < 1200; ++i)
	{
		const SkillNode& n = g.At(i);
		if (!n.gate.Any()) { continue; }
		// Everything that can be had without this gate. It leaves at least three ways to try the door.
		SkillBook w;
		w.Bind(&g);
		const int few = std::max(n.gate.bosses - 1, 0);
		for (bool grew = true; grew;) { grew = false; for (int k = 0; k < 1200; ++k) { bool needed = false; for (const Ability a : n.gate.abilities) { needed = needed || k == g.NodeOf(a); } if (k != i && !needed && w.Buy(k, n.gate.abilities.empty() ? few : 24, 1)) { grew = true; } } }
		int touching = 0;
		for (const int l : n.links) { touching += w.Owns(l) ? 1 : 0; }
		CHECKM(touching >= 3, "%s is touched from %d of %d sides", n.name.c_str(), touching, static_cast<int>(n.links.size()));
		CHECKM(!w.CanBuy(i, n.gate.abilities.empty() ? few : 24, 99) && w.StateOf(i, few, 99) == NodeState::Gated && !w.GateReason(i, few).empty(), "%s opens early", n.name.c_str());
		// It opens the moment the gate is met, and closes again with it.
		for (const Ability a : n.gate.abilities) { const SkillRoute r = w.CheapestRoute(g.NodeOf(a), 24); for (const int k : r.order) { w.Buy(k, 24, 1); } }
		CHECKM(w.CanBuy(i, std::max(n.gate.bosses, 1), 1), "%s stays shut: %s", n.name.c_str(), w.GateReason(i, 24).c_str());
		if (!n.gate.abilities.empty()) { CHECK(w.Buy(i, 24, 1)); w.Refund(g.NodeOf(n.gate.abilities[0]), 24); CHECKM(!w.Owns(i), "%s outlives its gate", n.name.c_str()); }
	}

	// Crossing to the next school by its middle saves nothing it should not: the far side still needs the whole path.
	{
		SkillBook w;
		w.Bind(&g);
		const SkillRoute r = w.CheapestRoute(g.Find("torrent-03-4"), 0);
		CHECK(r.legal && r.Cost() == 8);
		for (const int k : w.CheapestRoute(g.Find("rider-03-8"), 0).order) { CHECK(w.Buy(k, 0, 1)); }
		CHECK(w.CheapestRoute(g.Find("torrent-03-4"), 0).Cost() == 1);
		CHECK(w.CheapestRoute(g.Find("ward-03-4"), 0).Cost() == c.CheapestRoute(g.Find("ward-03-4"), 0).Cost());
	}

	// Refunds follow both charts. Taking back the first step of a path takes everything that hung on it, on that chart alone.
	for (const char* pair : {"blade-01-0:rider-01-0", "rider-01-0:blade-01-0"})
	{
		const std::string a(pair), one = a.substr(0, a.find(':')), two = a.substr(a.find(':') + 1);
		SkillBook w;
		w.Bind(&g);
		for (const std::string& f : {one, two}) { const std::string deep = f.substr(0, f.size() - 4) + "06-1"; for (const int k : w.CheapestRoute(g.Find(deep), 24).order) { CHECK(w.Buy(k, 24, 1)); } }
		const int all_ = w.Count();
		const std::vector<int> gone = w.RefundPreview(g.Find(one), 24);
		CHECKM(static_cast<int>(gone.size()) == all_ / 2 && all_ == 24, "%d of %d", static_cast<int>(gone.size()), all_);
		w.Refund(g.Find(one), 24);
		for (const std::string& id : w.SaveIds()) { CHECK(g.At(g.Find(id)).school == g.At(g.Find(two)).school); }
	}
	// A node with a second way in stays when the first is taken back.
	{
		SkillBook w;
		w.Bind(&g);
		for (const char* id : {"rider-03-8", "torrent-03-4"}) { SkillBook own; own.Bind(&g); for (const int k : own.CheapestRoute(g.Find(id), 0).order) { CHECKM(w.Buy(k, 0, 1), "%s", id); } }
		CHECK(w.Count() == 16 && w.RefundPreview(g.Find("rider-01-0"), 0).size() == 1);
		CHECK(w.Refund(g.Find("rider-01-0"), 0) == 1 && w.Owns(g.Find("rider-01-1")) && w.Has(Ability::LowBranch));
		// Both ways round now hang on the other school's first step.
		CHECK(w.RefundPreview(g.Find("torrent-01-0"), 0).size() == 15);
	}

	// Full completion spends exactly 1200 and gives +30% to every stat.
	SkillBook all;
	all.Bind(&g);
	int spent = 0;
	for (bool grew = true; grew;)
	{
		grew = false;
		for (int i = 0; i < 1200; ++i) { if (all.Buy(i, 24, 1)) { ++spent; grew = true; } }
	}
	CHECK(spent == 1200);
	for (int s = 0; s < kStatCount; ++s) { CHECKM(std::fabs(all.Bonus(static_cast<Stat>(s)) - 0.30f) < 1e-4f, "stat %d %.3f", s, static_cast<double>(all.Bonus(static_cast<Stat>(s)))); }
	for (int a = 0; a < kAbilityCount; ++a) { CHECK(all.Has(static_cast<Ability>(a))); }

	// Unknown and disconnected ids in a save are dropped, not trusted.
	SkillBook s;
	s.Bind(&g);
	CHECK(s.LoadIds({"blade-01-0", "nonsense", "vigor-09-3"}, 0) == 2);
	CHECK(s.Count() == 1);
	return Done("skills");
}
