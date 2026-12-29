#include "ab/Skills.h"
#include <algorithm>
#include <array>
#include <climits>
#include <queue>

namespace ab
{
namespace
{
const char* kAbilityNames[kAbilityCount] = {
	"Draw Cut", "Rising Edge", "Crosswind", "Last Word", "Rainfall", "Half Draw", "Turnstile", "Long Measure", "Riven Steel", "Quiet End",
	"Return Stroke", "Iron Root", "Interception", "Slip Guard", "Borrowed Force", "Bell Metal", "Last Thread", "Shelter", "Redirection", "Still Water",
	"Spring Heel", "Sidewinder", "Beam Swing", "Thread Step", "Backdraft", "Wire Dance", "Corner Turn", "Second Wind", "Sky Hook", "Cloud Walk",
	"Aftertone", "Blue Shift", "Split Beat", "Reprise", "Mute Step", "Resonant Guard", "High Note", "Long Rest", "Counterpoint", "Full Chorus",
	"Lantern", "Tether", "Dusk Fan", "Hollow Shell", "Salt Circle", "Hush", "Grave Light", "Falling Star", "Chime", "Black Sun",
	"Second Breath", "Steady Hand", "Low Profile", "Safe Descent", "Clear Mind", "Pursuit", "Scavenger", "Anchor", "Kindling", "Last Crossing"};
const char* kSchoolNames[6] = {"Blade", "Ward", "Stride", "Echo", "Spirit", "Vigor"};

Ability FindAbility(const std::string& name)
{
	for (int i = 0; i < kAbilityCount; ++i) { if (name == kAbilityNames[i]) { return static_cast<Ability>(i); } }
	return Ability::Count;
}

/** Reads "Thread Step owned and 6 different bosses defeated". Unknown wording is an error, never ignored. */
bool ParseGate(const std::string& text, SkillGate& gate)
{
	size_t at = 0;
	while (at < text.size())
	{
		size_t stop = text.find(" and ", at);
		const std::string part = text.substr(at, stop == std::string::npos ? std::string::npos : stop - at);
		const std::string bossTail = " different bosses defeated", ownTail = " owned";
		const auto ends = [&part](const std::string& t) { return part.size() > t.size() && part.compare(part.size() - t.size(), t.size(), t) == 0; };
		if (ends(bossTail))
		{
			int n = 0;
			for (const char c : part.substr(0, part.size() - bossTail.size()))
			{
				if (c < '0' || c > '9') { return false; }
				n = n * 10 + (c - '0');
			}
			if (n <= 0 || n > 12) { return false; }
			gate.bosses = n;
		}
		else if (ends(ownTail))
		{
			const Ability a = FindAbility(part.substr(0, part.size() - ownTail.size()));
			if (a == Ability::Count) { return false; }
			gate.abilities.push_back(a);
		}
		else { return false; }
		if (stop == std::string::npos) { break; }
		at = stop + 5;
	}
	return gate.Any();
}
} // namespace

int SkillGraph::Find(const std::string& id) const
{
	const auto it = byId.find(id);
	return it == byId.end() ? -2 : it->second;
}

bool SkillGraph::Load(std::string_view jsonText, std::string& error)
{
	*this = SkillGraph();
	const Json root = Json::Parse(jsonText, error);
	if (!error.empty()) { return false; }
	const auto fail = [&](const std::string& why) { error = why; *this = SkillGraph(); return false; };
	if (root["version"].I() != 1) { return fail("unsupported skill file version"); }
	const std::string origin = root["root"].S();
	if (origin != "origin") { return fail("the free center must be called origin"); }

	const auto& js = root["schools"].Items();
	if (js.size() != 6) { return fail("expected 6 schools"); }
	for (size_t s = 0; s < 6; ++s)
	{
		schools[s].name = js[s]["name"].S();
		schools[s].color = js[s]["color"].S();
		if (schools[s].name != kSchoolNames[s]) { return fail("unexpected school " + schools[s].name); }
		const auto& st = js[s]["stats"].Items();
		if (st.size() != 3) { return fail(schools[s].name + " must list 3 stats"); }
		for (size_t k = 0; k < 3; ++k) { schools[s].stats[k] = st[k].S(); }
	}

	std::fill(std::begin(abilityNode), std::end(abilityNode), -2);
	for (const Json& j : root["nodes"].Items())
	{
		SkillNode n;
		n.id = j["id"].S(); n.cluster = j["cluster"].S(); n.name = j["name"].S(); n.effect = j["effect"].S();
		n.tier = j["tier"].I(); n.x = j["x"].F(); n.y = j["y"].F();
		if (n.id.empty() || n.id == origin || byId.count(n.id)) { return fail("missing or repeated node id " + n.id); }
		if (j["cost"].I() != 1) { return fail(n.id + " must cost 1 point"); }
		int s = -1;
		for (int k = 0; k < 6; ++k) { if (j["school"].S() == kSchoolNames[k]) { s = k; } }
		if (s < 0) { return fail(n.id + " has an unknown school"); }
		n.school = static_cast<School>(s);
		if (j["kind"].S() == "ability")
		{
			n.isAbility = true;
			n.ability = FindAbility(n.name);
			if (n.ability == Ability::Count) { return fail("unknown ability " + n.name); }
			if (static_cast<int>(n.ability) != s * 10 + n.tier - 1) { return fail(n.name + " is in an unexpected place"); }
			if (abilityNode[static_cast<int>(n.ability)] != -2) { return fail("repeated ability " + n.name); }
			abilityNode[static_cast<int>(n.ability)] = static_cast<int>(nodes.size());
			if (j["gate"].IsString())
			{
				n.gateText = j["gate"].S();
				if (!ParseGate(n.gateText, n.gate)) { return fail("cannot read the gate on " + n.name + ": " + n.gateText); }
				if (root["gates"][n.name.c_str()].S() != n.gateText) { return fail("gate list disagrees with node " + n.name); }
			}
		}
		else if (j["kind"].S() == "stat")
		{
			for (int k = 0; k < 3; ++k) { if (j["stat"].S() == schools[s].stats[k]) { n.stat = static_cast<Stat>(s * 3 + k); } }
			n.percent = j["percentOfBase"].I();
			if (n.stat == Stat::Count || n.percent <= 0) { return fail("bad stat on " + n.id); }
		}
		else { return fail("unknown node kind on " + n.id); }
		byId[n.id] = static_cast<int>(nodes.size());
		nodes.push_back(std::move(n));
	}
	if (nodes.size() != 600) { return fail("expected 600 nodes, found " + std::to_string(nodes.size())); }
	for (int i = 0; i < kAbilityCount; ++i) { if (abilityNode[i] < 0) { return fail(std::string("missing ability ") + kAbilityNames[i]); } }

	size_t gateCount = 0;
	for (const SkillNode& n : nodes) { gateCount += n.gate.Any() ? 1u : 0u; }
	if (gateCount != root["gates"].Fields().size() || gateCount != 7) { return fail("expected 7 named gates"); }

	std::set<std::pair<int, int>> seen;
	for (const Json& e : root["edges"].Items())
	{
		if (e.Items().size() != 2) { return fail("bad link"); }
		int ends[2];
		for (size_t k = 0; k < 2; ++k)
		{
			const std::string& id = e.Items()[k].S();
			ends[k] = id == origin ? kOrigin : Find(id);
			if (ends[k] == -2) { return fail("link to unknown node " + id); }
		}
		const std::pair<int, int> key = std::minmax(ends[0], ends[1]);
		if (key.first == key.second || !seen.insert(key).second) { return fail("repeated or looping link"); }
		edges.push_back(key);
		if (key.first == kOrigin) { originLinks.push_back(key.second); }
		else { nodes[static_cast<size_t>(key.first)].links.push_back(key.second); }
		nodes[static_cast<size_t>(key.second)].links.push_back(key.first);
	}
	if (edges.size() != 738) { return fail("expected 738 links, found " + std::to_string(edges.size())); }

	std::vector<uint8_t> hit(nodes.size(), 0);
	std::vector<int> stack = originLinks;
	size_t reached = 0;
	while (!stack.empty())
	{
		const int i = stack.back();
		stack.pop_back();
		if (i < 0 || hit[static_cast<size_t>(i)]) { continue; }
		hit[static_cast<size_t>(i)] = 1;
		++reached;
		for (const int l : At(i).links) { stack.push_back(l); }
	}
	if (reached != nodes.size()) { return fail("some nodes cannot be reached from the center"); }
	return true;
}

bool SkillBook::GateMetFor(const SkillGraph& g, const std::vector<uint8_t>& set, int i, int bosses)
{
	const SkillNode& n = g.At(i);
	if (bosses < n.gate.bosses) { return false; }
	for (const Ability a : n.gate.abilities) { if (!set[static_cast<size_t>(g.NodeOf(a))]) { return false; } }
	return true;
}

bool SkillBook::GateMet(int i, int bosses) const { return i == kOrigin || GateMetFor(*graph, owned, i, bosses); }

std::string SkillBook::GateReason(int i, int bosses) const
{
	std::string out;
	if (i < 0) { return out; }
	const SkillNode& n = graph->At(i);
	if (bosses < n.gate.bosses)
	{
		out = "Defeat " + std::to_string(n.gate.bosses) + " different bosses (" + std::to_string(bosses) + " so far)";
	}
	for (const Ability a : n.gate.abilities)
	{
		if (!Has(a)) { out += (out.empty() ? "" : ". ") + std::string("Needs ") + graph->At(graph->NodeOf(a)).name; }
	}
	return out;
}

bool SkillBook::CanBuy(int i, int bosses, int points) const
{
	if (!graph || i < 0 || static_cast<size_t>(i) >= owned.size() || Owns(i) || points < 1 || !GateMet(i, bosses)) { return false; }
	for (const int l : graph->At(i).links) { if (Owns(l)) { return true; } }
	return false;
}

NodeState SkillBook::StateOf(int i, int bosses, int points) const
{
	if (Owns(i)) { return NodeState::Owned; }
	if (!GateMet(i, bosses)) { return NodeState::Gated; }
	for (const int l : graph->At(i).links) { if (Owns(l)) { return points > 0 ? NodeState::Affordable : NodeState::NeedsPoints; } }
	return NodeState::Far;
}

bool SkillBook::Buy(int i, int bosses, int points)
{
	if (!CanBuy(i, bosses, points)) { return false; }
	owned[static_cast<size_t>(i)] = 1;
	Recompute();
	return true;
}

void SkillBook::Recompute()
{
	std::fill(std::begin(percent), std::end(percent), 0);
	std::fill(std::begin(abilities), std::end(abilities), false);
	ownedCount = 0;
	for (size_t i = 0; i < owned.size(); ++i)
	{
		if (!owned[i]) { continue; }
		++ownedCount;
		const SkillNode& n = graph->Nodes()[i];
		if (n.isAbility) { abilities[static_cast<int>(n.ability)] = true; }
		else { percent[static_cast<int>(n.stat)] += n.percent; }
	}
}

void SkillBook::Stabilise(std::vector<uint8_t>& set, int bosses) const
{
	for (bool changed = true; changed;)
	{
		changed = false;
		for (size_t i = 0; i < set.size(); ++i)
		{
			if (set[i] && !GateMetFor(*graph, set, static_cast<int>(i), bosses)) { set[i] = 0; changed = true; }
		}
		std::vector<uint8_t> hit(set.size(), 0);
		std::vector<int> stack = graph->FreeEntries();
		while (!stack.empty())
		{
			const int i = stack.back();
			stack.pop_back();
			if (i < 0 || !set[static_cast<size_t>(i)] || hit[static_cast<size_t>(i)]) { continue; }
			hit[static_cast<size_t>(i)] = 1;
			for (const int l : graph->At(i).links) { stack.push_back(l); }
		}
		for (size_t i = 0; i < set.size(); ++i) { if (set[i] && !hit[i]) { set[i] = 0; changed = true; } }
	}
}

std::vector<int> SkillBook::RefundPreview(int i, int bosses) const
{
	std::vector<int> out;
	if (i < 0 || !Owns(i)) { return out; }
	std::vector<uint8_t> set = owned;
	set[static_cast<size_t>(i)] = 0;
	Stabilise(set, bosses);
	for (size_t k = 0; k < set.size(); ++k) { if (owned[k] && !set[k]) { out.push_back(static_cast<int>(k)); } }
	return out;
}

int SkillBook::Refund(int i, int bosses)
{
	const std::vector<int> gone = RefundPreview(i, bosses);
	for (const int k : gone) { owned[static_cast<size_t>(k)] = 0; }
	Recompute();
	return static_cast<int>(gone.size());
}

std::vector<std::string> SkillBook::SaveIds() const
{
	std::vector<std::string> out;
	for (size_t i = 0; i < owned.size(); ++i) { if (owned[i]) { out.push_back(graph->Nodes()[i].id); } }
	return out;
}

int SkillBook::LoadIds(const std::vector<std::string>& ids, int bosses)
{
	std::vector<uint8_t> set(graph->Nodes().size(), 0);
	int asked = 0, kept = 0;
	for (const std::string& id : ids)
	{
		++asked;
		const int i = graph->Find(id);
		if (i >= 0) { set[static_cast<size_t>(i)] = 1; }
	}
	Stabilise(set, bosses);
	for (const uint8_t v : set) { kept += v; }
	owned = std::move(set);
	Recompute();
	return asked - kept;
}

SkillRoute SkillBook::CheapestRoute(int target, int bosses) const
{
	SkillRoute best;
	if (!graph || target < 0 || static_cast<size_t>(target) >= owned.size()) { best.blockedBy = "Unknown node"; return best; }
	if (Owns(target)) { best.legal = true; return best; }
	if (graph->At(target).gate.bosses > bosses) { best.blockedBy = GateReason(target, bosses); return best; }

	// Abilities that gate other nodes and are not owned yet. Each subset is tried as a set of forced stops.
	std::vector<int> keys;
	for (const SkillNode& n : graph->Nodes())
	{
		for (const Ability a : n.gate.abilities)
		{
			const int k = graph->NodeOf(a);
			if (!Owns(k) && std::find(keys.begin(), keys.end(), k) == keys.end()) { keys.push_back(k); }
		}
	}
	const int n = static_cast<int>(owned.size()) + 1; // index 0 is the centre
	const auto links = [&](int v) -> const std::vector<int>& { return v == 0 ? graph->FreeEntries() : graph->At(v - 1).links; };
	const auto weight = [&](int v) { return (v == 0 || owned[static_cast<size_t>(v - 1)]) ? 0 : 1; };
	int bestCost = INT_MAX;

	for (unsigned pick = 0; pick < (1u << keys.size()); ++pick)
	{
		std::vector<uint8_t> will = owned;
		std::vector<int> terms = {0, target + 1};
		for (size_t k = 0; k < keys.size(); ++k)
		{
			if ((pick >> k) & 1u)
			{
				will[static_cast<size_t>(keys[k])] = 1;
				if (keys[k] != target) { terms.push_back(keys[k] + 1); }
			}
		}
		std::vector<uint8_t> open(static_cast<size_t>(n), 1);
		for (int v = 1; v < n; ++v) { open[static_cast<size_t>(v)] = owned[static_cast<size_t>(v - 1)] || GateMetFor(*graph, will, v - 1, bosses); }
		bool possible = true;
		for (const int t : terms) { possible = possible && open[static_cast<size_t>(t)]; }
		if (!possible) { continue; }

		// Smallest connected set that joins every stop (Dreyfus-Wagner with node costs of 0 or 1).
		const unsigned full = (1u << terms.size()) - 1u;
		const int kInf = 1 << 20;
		std::vector<std::vector<int>> dp(full + 1, std::vector<int>(static_cast<size_t>(n), kInf));
		std::vector<std::vector<std::pair<int, int>>> from(full + 1, std::vector<std::pair<int, int>>(static_cast<size_t>(n), {-1, 0}));
		for (size_t t = 0; t < terms.size(); ++t) { dp[size_t{1} << t][static_cast<size_t>(terms[t])] = weight(terms[t]); }
		for (unsigned m = 1; m <= full; ++m)
		{
			for (int v = 0; v < n; ++v)
			{
				for (unsigned a = (m - 1) & m; a > (m ^ a); a = (a - 1) & m)
				{
					const int c = dp[a][static_cast<size_t>(v)] + dp[m ^ a][static_cast<size_t>(v)] - weight(v);
					if (c < dp[m][static_cast<size_t>(v)]) { dp[m][static_cast<size_t>(v)] = c; from[m][static_cast<size_t>(v)] = {-2, static_cast<int>(a)}; }
				}
			}
			using Item = std::pair<int, int>;
			std::priority_queue<Item, std::vector<Item>, std::greater<Item>> q;
			for (int v = 0; v < n; ++v) { if (dp[m][static_cast<size_t>(v)] < kInf) { q.push({dp[m][static_cast<size_t>(v)], v}); } }
			while (!q.empty())
			{
				const auto [c, v] = q.top();
				q.pop();
				if (c > dp[m][static_cast<size_t>(v)]) { continue; }
				for (const int l : links(v))
				{
					const int u = l + 1;
					if (!open[static_cast<size_t>(u)]) { continue; }
					const int nc = c + weight(u);
					if (nc < dp[m][static_cast<size_t>(u)])
					{
						dp[m][static_cast<size_t>(u)] = nc;
						from[m][static_cast<size_t>(u)] = {v, 0};
						q.push({nc, u});
					}
				}
			}
		}
		if (dp[full][0] >= bestCost) { continue; }

		std::vector<uint8_t> need(static_cast<size_t>(n), 0);
		std::vector<std::pair<unsigned, int>> walk = {{full, 0}};
		while (!walk.empty())
		{
			const auto [m, v] = walk.back();
			walk.pop_back();
			need[static_cast<size_t>(v)] = 1;
			const auto [f, a] = from[m][static_cast<size_t>(v)];
			if (f == -2) { walk.push_back({static_cast<unsigned>(a), v}); walk.push_back({m ^ static_cast<unsigned>(a), v}); }
			else if (f >= 0) { walk.push_back({m, f}); }
		}

		// Walk the set in a legal purchase order. A set that cannot be bought in any order is rejected.
		SkillBook trial = *this;
		std::vector<int> order;
		for (bool grew = true; grew;)
		{
			grew = false;
			for (int v = 1; v < n; ++v)
			{
				if (need[static_cast<size_t>(v)] && trial.CanBuy(v - 1, bosses, 1))
				{
					trial.owned[static_cast<size_t>(v - 1)] = 1;
					order.push_back(v - 1);
					grew = true;
				}
			}
		}
		if (!trial.Owns(target) || static_cast<int>(order.size()) >= bestCost) { continue; }
		bestCost = static_cast<int>(order.size());
		best.legal = true;
		best.order = std::move(order);
	}
	if (!best.legal) { best.blockedBy = GateReason(target, bosses).empty() ? "A gate on the way is still closed" : GateReason(target, bosses); }
	return best;
}
} // namespace ab
