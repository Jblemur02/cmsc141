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
	const std::string text = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Data/Afterbell-Skills.json");
	SkillGraph g;
	std::string err;
	CHECKM(g.Load(text, err), "%s", err.c_str());
	CHECK(g.Nodes().size() == 600);
	CHECK(g.Edges().size() == 738);
	CHECK(g.FreeEntries().size() == 6);

	// Damaged files are refused with a reason.
	SkillGraph bad;
	CHECK(!bad.Load("", err) && !err.empty());
	CHECK(!bad.Load(text.substr(0, 5000), err));
	CHECK(!bad.Load(Replace(text, "\"blade-01-3\"", "\"blade-01-2\""), err));
	CHECK(!bad.Load(Replace(text, "2 different bosses defeated", "a few bosses defeated"), err));
	CHECK(!bad.Load(Replace(text, "\"cost\": 1", "\"cost\": 2"), err));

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
		for (int k = 0; k < trial * 45; ++k)
		{
			std::vector<int> open;
			for (int i = 0; i < 600; ++i) { if (base.CanBuy(i, bosses, 1)) { open.push_back(i); } }
			base.Buy(open[static_cast<size_t>(rng.I(static_cast<int>(open.size())))], bosses, 1);
		}
		int illegal = 0;
		for (int i = 0; i < 600; i += (trial == 0 ? 1 : 7))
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

	// Full completion spends exactly 600 and gives +30% to every stat.
	SkillBook all;
	all.Bind(&g);
	int spent = 0;
	for (bool grew = true; grew;)
	{
		grew = false;
		for (int i = 0; i < 600; ++i) { if (all.Buy(i, 12, 1)) { ++spent; grew = true; } }
	}
	CHECK(spent == 600);
	for (int s = 0; s < kStatCount; ++s) { CHECKM(std::fabs(all.Bonus(static_cast<Stat>(s)) - 0.30f) < 1e-4f, "stat %d %.3f", s, static_cast<double>(all.Bonus(static_cast<Stat>(s)))); }
	for (int a = 0; a < kAbilityCount; ++a) { CHECK(all.Has(static_cast<Ability>(a))); }

	// Unknown and disconnected ids in a save are dropped, not trusted.
	SkillBook s;
	s.Bind(&g);
	CHECK(s.LoadIds({"blade-01-0", "nonsense", "vigor-09-3"}, 0) == 2);
	CHECK(s.Count() == 1);
	return Done("skills");
}
