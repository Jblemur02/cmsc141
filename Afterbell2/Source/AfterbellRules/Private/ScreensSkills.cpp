// The skill map: two charts that grow from the same free centre. It draws only what is in view.
#include "ab/Screens.h"
#include "ScreenInk.h"
#include <algorithm>
#include <cctype>

namespace ab
{
namespace
{
std::string Num(int n) { return std::to_string(n); }
std::string Lower(std::string s) { for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); } return s; }
/** Letters and digits typed this frame, from key names. */
void Type(const UiInput& in, std::string& text)
{
	static const char* digits[10] = {"Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine"};
	for (const std::string& k : in.pressed)
	{
		if (k == "BackSpace") { if (!text.empty()) { text.pop_back(); } continue; }
		if (text.size() >= 24) { continue; }
		if (k.size() == 1 && std::isalpha(static_cast<unsigned char>(k[0]))) { text += static_cast<char>(std::tolower(static_cast<unsigned char>(k[0]))); }
		else if (k == "SpaceBar" && !text.empty()) { text += ' '; }
		else { for (int i = 0; i < 10; ++i) { if (k == digits[i]) { text += static_cast<char>('0' + i); } } }
	}
}
std::string Points(int n) { return Num(n) + (n == 1 ? " point" : " points"); }
/** The words for a set of nodes: which abilities by name, and how many plain upgrades. */
std::string Sum(const SkillGraph& graph, const std::vector<int>& set, size_t most)
{
	std::string out;
	size_t names = 0, more = 0;
	int plain = 0;
	for (const int i : set)
	{
		const SkillNode& n = graph.At(i);
		if (!n.isAbility) { ++plain; continue; }
		if (names < most) { out += (names ? ", " : "") + n.name; ++names; } else { ++more; }
	}
	if (more) { out += " and " + Num(static_cast<int>(more)) + " more"; }
	if (plain) { out += (out.empty() ? "" : ", with ") + Num(plain) + (plain == 1 ? " upgrade" : " upgrades"); }
	return out;
}
const char* kStateNames[5] = {"Learned", "Can learn", "Needs points", "Has a condition", "Not connected"};
/** Each state has its own shape: full disc, ring with a plus, hollow ring, square, small dot. Abilities are diamonds. */
void Badge(Canvas& canvas, NodeState st, bool diamond, float x, float y, float r, const Ink& c, float dim)
{
	const int sides = diamond ? 4 : 0;
	if (st == NodeState::Owned) { canvas.Disc(x, y, r, c.Dim(dim), sides); if (diamond) { canvas.Disc(x, y, r * 0.45f, kPaper.Dim(dim), 4); } }
	else if (st == NodeState::Affordable) { canvas.Disc(x, y, r, kNight.Dim(dim), sides); const float t = r < 7.f ? 1.2f : 2.2f; canvas.Ring(x, y, r, t, kPaper.Dim(dim), 0.f, 360.f, sides); canvas.Line(x - r * 0.42f, y, x + r * 0.42f, y, t, kPaper.Dim(dim)); canvas.Line(x, y - r * 0.42f, x, y + r * 0.42f, t, kPaper.Dim(dim)); }
	else if (st == NodeState::NeedsPoints) { canvas.Disc(x, y, r, kNight.Dim(dim), sides); canvas.Ring(x, y, r, 1.8f, c.Dim(0.9f * dim), 0.f, 360.f, sides); }
	else if (st == NodeState::Gated) { canvas.Box(x - r * 0.72f, y - r * 0.72f, r * 1.44f, r * 1.44f, kNight.Dim(dim)); canvas.Frame(x - r * 0.72f, y - r * 0.72f, r * 1.44f, r * 1.44f, 2.f, kBronze.Dim(dim)); canvas.Box(x - 1.5f, y - r * 0.3f, 3.f, r * 0.6f, kBronze.Dim(dim)); }
	else if (diamond) { canvas.Disc(x, y, r * 0.8f, kNight.Dim(dim), 4); canvas.Ring(x, y, r * 0.8f, 1.6f, c.Dim(0.75f * dim), 0.f, 360.f, 4); }
	else { canvas.Disc(x, y, r * 0.55f, c.Dim(0.62f * dim)); }
}
struct Tag { float x, y, w, h; std::string name, cost, effect; int node, rank; bool apart; };
} // namespace

void Screens::SkillsPage(float dt, Game& g)
{
	const float panel = 470.f, side = 292.f, mw = w - panel, cx = side + (mw - side) * 0.5f, cy = 598.f, top = 92.f;
	const int bosses = g.prog.BossCount(), points = g.Unspent();
	const std::vector<SkillNode>& nodes = g.graph.Nodes();
	const std::string want = Lower(search);
	const auto At = [&nodes](int i) -> const SkillNode& { return nodes[static_cast<size_t>(i)]; };

	const auto Turn = [&](int to) { if (to == chart) { return; } chart = to; if (node >= 0 && g.graph.ChartOfNode(node) != to) { node = -1; } turnedFor = node; viewX = viewY = 0.f; viewZoom = kFitZoom; Sound("ui_move"); };
	if (node != turnedFor) { turnedFor = node; if (node >= 0) { chart = g.graph.ChartOfNode(node); } }
	if (!typing && (in->Has("Tab") || in->Has("Gamepad_LeftThumbstick"))) { Turn(1 - chart); }

	// View.
	float zoomBy = in->wheel * 0.16f + (in->gamepad ? in->zoom * dt * 1.8f : 0.f);
	const bool keyed = !typing && (in->Down("Equals") || in->Has("Equals") || in->Down("Add") || in->Down("Hyphen") || in->Has("Hyphen") || in->Down("Subtract"));
	if (keyed) { zoomBy += (in->Down("Equals") || in->Has("Equals") || in->Down("Add") ? 1.f : -1.f) * std::max(dt, 0.016f) * 2.2f; }
	const bool inMap = in->px >= side && in->px < mw && in->py > 170.f && in->py < 1016.f;
	if (zoomBy != 0.f && (inMap || in->gamepad || keyed))
	{
		const float old = viewZoom;
		viewZoom = Clamp(viewZoom * std::exp(zoomBy), 1.f, kMaxZoom);
		if (!in->gamepad && !keyed) { viewX += (in->px - cx) * (1.f / old - 1.f / viewZoom); viewY += (in->py - cy) * (1.f / old - 1.f / viewZoom); }
		// With keys the picked skill stays where it is looked for: in the middle.
		else if (node >= 0) { viewX = Damp(viewX, At(node).x, 10.f, dt); viewY = Damp(viewY, At(node).y, 10.f, dt); }
	}
	viewX += in->rx * dt * 700.f / viewZoom; viewY -= in->ry * dt * 700.f / viewZoom;
	if (click && inMap) { dragging = true; dragged = 0.f; dragX = in->px; dragY = in->py; }
	if (dragging)
	{
		dragged += std::fabs(in->px - dragX) + std::fabs(in->py - dragY);
		if (dragged > 6.f) { viewX -= (in->px - dragX) / viewZoom; viewY -= (in->py - dragY) / viewZoom; }
		dragX = in->px; dragY = in->py;
	}
	viewX = Clamp(viewX, -380.f, 380.f); viewY = Clamp(viewY, -380.f, 380.f);
	const auto sx = [&](float x) { return cx + (x - viewX) * viewZoom; };
	const auto sy = [&](float y) { return cy + (y - viewY) * viewZoom; };

	// Another save can hold as many skills and still not the same ones.
	const bool other = g.book.Set() != routeOwned || bosses != routeBosses;
	if (node != routeFor || other)
	{
		if (other) { costs = g.book.Costs(bosses); routeOwned = g.book.Set(); }
		routeFor = node; routeBosses = bosses; route = {}; refund.clear();
		if (node >= 0) { if (g.book.Owns(node)) { refund = g.book.RefundPreview(node, bosses); } else { route = g.book.CheapestRoute(node, bosses); } }
	}
	std::vector<uint8_t> mark(nodes.size(), 0), show(nodes.size(), 0);
	std::vector<NodeState> state(nodes.size(), NodeState::Far);
	for (const int i : route.order) { mark[static_cast<size_t>(i)] = 1; }
	for (const int i : refund) { mark[static_cast<size_t>(i)] = 2; }

	// What the filters and the search leave over, here and on the other chart.
	const int schoolBits = ((1 << kChartSchools) - 1) << (chart * kChartSchools);
	const bool narrowed = (schoolMask & schoolBits) != schoolBits || stateMask != 0 || onlyAbilities;
	int found[kCharts] = {}, had[kSchools] = {}, tally[5] = {}, abilitiesHere = 0;
	for (size_t i = 0; i < nodes.size(); ++i)
	{
		const SkillNode& n = nodes[i];
		const int c = ChartOf(n.school);
		if (g.book.Owns(static_cast<int>(i))) { ++had[static_cast<int>(n.school)]; }
		const bool match = want.empty() || Lower(n.name).find(want) != std::string::npos || Lower(n.effect).find(want) != std::string::npos;
		found[c] += match ? 1 : 0;
		if (c != chart) { continue; }
		state[i] = g.book.StateOf(static_cast<int>(i), bosses, points);
		++tally[static_cast<int>(state[i])]; abilitiesHere += n.isAbility ? 1 : 0;
		show[i] = match && ((schoolMask >> static_cast<int>(n.school)) & 1) && (stateMask == 0 || ((stateMask >> static_cast<int>(state[i])) & 1)) && (!onlyAbilities || n.isAbility) ? 1 : 0;
	}

	// Choose a node by pointer or by direction.
	int hover = -1;
	{
		float best = std::max(20.f, 5.5f * viewZoom);
		if (inMap && !in->gamepad && !ask.act) { for (size_t i = 0; i < nodes.size(); ++i) { if (ChartOf(nodes[i].school) != chart) { continue; } const float d = std::hypot(sx(nodes[i].x) - in->px, sy(nodes[i].y) - in->py); if (d < best) { best = d; hover = static_cast<int>(i); } } }
	}
	if (dragging && !held)
	{
		dragging = false;
		if (dragged <= 6.f && hover >= 0) { node = turnedFor = hover; focus = 1; Sound("ui_move"); }
	}
	const bool onMap = focus == 1;
	if (onMap && !typing && (navX || navY) && repeatNode <= 0.f)
	{
		const float fx = node >= 0 ? At(node).x : 0.f, fy = node >= 0 ? At(node).y : 0.f;
		float best = 1e9f; int to = -1;
		for (size_t i = 0; i < nodes.size(); ++i)
		{
			if (static_cast<int>(i) == node || !show[i]) { continue; }
			const float dx = nodes[i].x - fx, dy = nodes[i].y - fy, go = dx * static_cast<float>(navX) + dy * static_cast<float>(navY), l = std::hypot(dx, dy);
			if (go < l * 0.5f) { continue; }
			const float s = l * (2.2f - go / std::max(l, 0.01f));
			if (s < best) { best = s; to = static_cast<int>(i); }
		}
		if (to >= 0) { node = turnedFor = to; viewX = Damp(viewX, At(to).x, 30.f, 0.05f); viewY = Damp(viewY, At(to).y, 30.f, 0.05f); Sound("ui_move"); }
		else if (navX > 0 && node >= 0) { focus = g.book.Owns(node) ? 30 : 31; }
		else if (navX < 0) { focus = 10; }
		else if (navY < 0) { focus = 4 + chart; }
		repeatNode = 0.16f;
	}
	repeatNode = navX || navY ? repeatNode - dt : 0.f;
	if (node >= 0 && onMap && in->gamepad) { viewX = Damp(viewX, At(node).x, 6.f, dt); viewY = Damp(viewY, At(node).y, 6.f, dt); }
	if (!typing && (in->Has("F") || in->Has("Gamepad_RightThumbstick"))) { focus = focus == 1 ? 10 : 1; Sound("ui_move"); }

	Back0();
	const auto seen = [&](float x, float y, float pad) { return x > side - 40.f - pad && x < mw + pad && y > top - pad && y < 1080.f + pad; };
	for (int i = 1; i <= 10; ++i) { canvas.Ring(sx(0.f), sy(0.f), (50.f + 32.f * static_cast<float>(i - 1)) * viewZoom, 1.f, kFaint.Dim(i % 3 == 0 ? 0.24f : 0.10f)); }
	const auto Held = [&](int i) { return i == kOrigin || g.book.Owns(i); };
	const auto OnWay = [&](int i) { return Held(i) || mark[static_cast<size_t>(i)] == 1; };
	for (const std::pair<int, int>& e : g.graph.Edges())
	{
		if (g.graph.ChartOfNode(e.second) != chart) { continue; }
		const SkillNode& b = At(e.second);
		const float x0 = sx(e.first == kOrigin ? 0.f : At(e.first).x), y0 = sy(e.first == kOrigin ? 0.f : At(e.first).y), x1 = sx(b.x), y1 = sy(b.y);
		if (!seen((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, std::hypot(x1 - x0, y1 - y0))) { continue; }
		const float dim = show[static_cast<size_t>(e.second)] || (e.first != kOrigin && show[static_cast<size_t>(e.first)]) ? 0.55f : 0.22f;
		const bool own = Held(e.first) && Held(e.second), way = !own && route.legal && OnWay(e.first) && OnWay(e.second);
		canvas.Line(x0, y0, x1, y1, own ? 3.2f : way ? 3.4f : 1.4f, own ? kPaper.Dim(0.85f) : way ? kSky.Dim(0.9f) : Ink{kFaint.r * 0.6f + kSchool[static_cast<int>(b.school)].r * 0.4f, kFaint.g * 0.6f + kSchool[static_cast<int>(b.school)].g * 0.4f, kFaint.b * 0.6f + kSchool[static_cast<int>(b.school)].b * 0.4f, dim});
	}
	canvas.Disc(sx(0.f), sy(0.f), 7.f * std::sqrt(viewZoom) + 4.f, kPaper); canvas.Ring(sx(0.f), sy(0.f), 11.f * std::sqrt(viewZoom) + 4.f, 2.f, kPaper.Dim(0.7f), 20.f, 320.f);

	nodesDrawn = tagsDrawn = 0;
	const float unit = 2.6f * std::pow(viewZoom, 0.75f) + 1.2f, pad = 260.f;
	const bool named = viewZoom >= 1.9f, all = viewZoom >= 4.4f, full = viewZoom >= 8.f;
	std::vector<Tag> tags;
	std::vector<std::pair<int, float>> near_;   // drawn or almost in view, with their size. Names must keep off them.
	for (size_t i = 0; i < nodes.size(); ++i)
	{
		const SkillNode& n = nodes[i];
		if (ChartOf(n.school) != chart) { continue; }
		const float x = sx(n.x), y = sy(n.y), r = unit * (n.isAbility ? 1.9f : 1.f);
		const int k = static_cast<int>(i);
		if (!seen(x, y, pad)) { continue; }
		near_.push_back({k, r});
		if (show[i] && (k == node || k == hover || (named && n.isAbility) || (all && !n.isAbility) || (viewZoom >= 1.5f && mark[i] && n.isAbility)))
		{
			const int cost = costs[i];
			Tag t{x, y, 0.f, 0.f, n.isAbility || !full ? n.name : n.cluster, "", "", k, k == node ? 0 : k == hover ? 1 : mark[i] ? 2 : n.isAbility ? 3 : 4, false};
			if (all || t.rank < 2) { t.cost = state[i] == NodeState::Owned ? "Learned" : cost > 0 ? Points(cost) : !g.book.GateMet(k, bosses) ? "Has a condition" : "Behind a condition"; }
			if ((full || t.rank < 2) && !n.isAbility) { t.effect = n.effect; }
			tags.push_back(std::move(t));
		}
		if (!seen(x, y, 40.f)) { continue; }
		++nodesDrawn;
		Badge(canvas, state[i], n.isAbility, x, y, r, kSchool[static_cast<int>(n.school)], show[i] ? 1.f : 0.16f);
		if (show[i] && !want.empty()) { canvas.Ring(x, y, r + 3.f, 1.6f, kPaper.Dim(0.8f)); }
		if (mark[i] == 1) { canvas.Ring(x, y, r + 5.f, 2.2f, kSky); }
		if (mark[i] == 2) { canvas.Ring(x, y, r + 5.f, 2.2f, kRed); }
		if (k == hover && k != node) { canvas.Ring(x, y, r + 8.f, 2.f, kPaper.Dim(0.6f)); }
		if (k == node) { canvas.Ring(x, y, r + 10.f, 3.f, kPaper, clock * 60.f, 280.f); }
	}

	// Names. Each looks for a free side of its node and is left out where there is none, so words never lie on words.
	std::stable_sort(tags.begin(), tags.end(), [](const Tag& a, const Tag& b) { return a.rank < b.rank; });
	std::vector<Tag> put;
	const float ts = canvas.textScale;
	// The strip with the charts above and the keys below, two lines of them where the window is narrow.
	const char* keys = in->gamepad ? "Left stick picks, right stick pans, triggers zoom, A learns, X refunds, right stick click: filters" : "Drag to pan, wheel or + and - to zoom, arrows pick, Enter learns or refunds, F filters";
	const float foot = 1066.f - 21.f * 1.32f * ts * static_cast<float>(canvas.Wrap(keys, mw - side - 48.f, 21.f).size());
	const auto Open_ = [&](const Tag& t) { return t.node >= 0 && t.x + t.w > side && t.x < mw && t.y + t.h > 164.f && t.y < foot - 10.f; };
	const auto Taken = [&put](float x0, float y0, float x1, float y1) { return std::any_of(put.begin(), put.end(), [&](const Tag& o) { return x0 < o.x + o.w + 4.f && x1 > o.x - 4.f && y0 < o.y + o.h && y1 > o.y; }); };
	// From afar the schools carry the names. One moves to the other side of its path, or along it, when the picked skill needs its place.
	const auto Schools = [&]
	{
		for (int i = 0; i < kChartSchools; ++i)
		{
			static constexpr float kAt[6][2] = {{196.f, 74.f}, {196.f, -74.f}, {262.f, 74.f}, {262.f, -74.f}, {130.f, 74.f}, {130.f, -74.f}};
			const int s = chart * kChartSchools + i;
			const std::string& name = g.graph.Info(static_cast<School>(s)).name;
			const float a = static_cast<float>(i) * 60.f * kDeg, tw = canvas.Measure(name, 30.f, Face::Title), th = 38.f * ts;
			for (const auto& at : kAt)
			{
				const float x = sx(std::sin(a) * at[0] + std::cos(a) * at[1]), y = sy(-std::cos(a) * at[0] + std::sin(a) * at[1]);
				if (Taken(x - tw * 0.5f - 10.f, y - th * 0.5f, x + tw * 0.5f + 10.f, y + th * 0.5f)) { continue; }
				canvas.Box(x - tw * 0.5f - 10.f, y - th * 0.5f, tw + 20.f, th, kNight.Dim(0.55f));
				canvas.Text(x, y - th * 0.5f, 30.f, name, kSchool[s].Dim((schoolMask >> s) & 1 ? 1.f : 0.35f), Align::Centre, Face::Title);
				put.push_back({x - tw * 0.5f, y - th * 0.5f, tw, th, "", "", "", -1, 9, false});
				break;
			}
		}
	};
	bool afar = viewZoom < 1.9f;
	for (Tag& t : tags)
	{
		if (afar && t.rank > 1) { Schools(); afar = false; }
		const float r = unit * (At(t.node).isAbility ? 1.9f : 1.f) + (t.rank < 3 ? 12.f : 4.f), s = At(t.node).isAbility ? 18.f : 16.f;
		t.w = canvas.Measure(t.name, s, Face::Bold); t.h = s * 1.22f * ts;
		if (!t.cost.empty()) { t.w = std::max(t.w, canvas.Measure(t.cost, 15.f)); t.h += 18.f * ts; }
		if (!t.effect.empty()) { t.w = std::max(t.w, canvas.Measure(t.effect, 15.f)); t.h += 18.f * ts; }
		const float x = t.x, y = t.y;
		// An ability also has the two places beyond its side routes, across from the way its path runs.
		const SkillNode& n = At(t.node);
		const float turn = static_cast<float>(static_cast<int>(n.school) % kChartSchools) * 60.f * kDeg, ax = std::cos(turn), ay = std::sin(turn);
		const float out = (19.f + 3.6f * static_cast<float>(n.tier)) * viewZoom + std::fabs(ax) * t.w * 0.5f + std::fabs(ay) * t.h * 0.5f + 8.f;
		const float at[6][2] = {{x - t.w * 0.5f, y + r}, {x + r, y - t.h * 0.5f}, {x - r - t.w, y - t.h * 0.5f}, {x - t.w * 0.5f, y - r - t.h}, {x + ax * out - t.w * 0.5f, y + ay * out - t.h * 0.5f}, {x - ax * out - t.w * 0.5f, y - ay * out - t.h * 0.5f}};
		const int places = n.isAbility && !all ? 6 : 4;
		for (int k = 0; k < places; ++k)
		{
			const float x0 = at[k][0] - 4.f, y0 = at[k][1] - 1.f, x1 = x0 + t.w + 8.f, y1 = y0 + t.h + 2.f;
			bool free = !Taken(x0, y0, x1, y1);
			if (free && t.rank != 1) { for (const auto& [i, nr] : near_) { const float nx = sx(At(i).x), ny = sy(At(i).y); if (i != t.node && nx > x0 - nr && nx < x1 + nr && ny > y0 - nr && ny < y1 + nr) { free = false; break; } } }
			if (!free && !(t.rank == 0 && k == places - 1)) { continue; }
			t.x = at[free ? k : 0][0]; t.y = at[free ? k : 0][1]; t.apart = free && k > 3;
			put.push_back(std::move(t));
			break;
		}
	}
	if (afar) { Schools(); }
	for (const Tag& t : put)
	{
		if (!Open_(t)) { continue; }
		// A name that stands apart is tied to its node by a thread.
		if (t.apart) { const float nx = sx(At(t.node).x), ny = sy(At(t.node).y); canvas.Line(nx, ny, Clamp(nx, t.x - 6.f, t.x + t.w + 6.f), Clamp(ny, t.y, t.y + t.h), 1.2f, kPaper.Dim(0.35f)); }
		canvas.Box(t.x - 5.f, t.y, t.w + 10.f, t.h, kNight.Dim(t.rank < 2 ? 0.94f : 0.72f));
	}
	for (const Tag& t : put)
	{
		if (!Open_(t)) { continue; }
		++tagsDrawn;
		const bool ability = At(t.node).isAbility;
		const float s = ability ? 18.f : 16.f, mid = t.x + t.w * 0.5f;
		float ty = t.y;
		canvas.Text(mid, ty, s, t.name, ability || t.rank < 2 ? kPaper : kPaper.Dim(0.82f), Align::Centre, Face::Bold); ty += s * 1.22f * ts;
		if (!t.effect.empty()) { canvas.Text(mid, ty, 15.f, t.effect, kPaper.Dim(0.82f), Align::Centre); ty += 18.f * ts; }
		if (!t.cost.empty()) { canvas.Text(mid, ty, 15.f, t.cost, state[static_cast<size_t>(t.node)] == NodeState::Owned ? kTeal : costs[static_cast<size_t>(t.node)] < 0 ? kBronze : costs[static_cast<size_t>(t.node)] <= points ? kSky : kDim, Align::Centre); }
	}

	if (Tabs()) { return; }

	bool lit = false;
	Item_(1, side + 10.f, 184.f, mw - side - 20.f, 810.f, lit);
	const auto Next = [&](int step)
	{
		// Matches of this chart first, then of the other.
		const int n = static_cast<int>(nodes.size());
		int at = node;
		for (int k = 0; k < n; ++k)
		{
			at = (at < 0 ? (step > 0 ? chart * n / kCharts : n - 1) : (at + step + n) % n);
			const SkillNode& m = At(at);
			if (Lower(m.name).find(want) == std::string::npos && Lower(m.effect).find(want) == std::string::npos) { continue; }
			node = turnedFor = at; chart = ChartOf(m.school); viewX = m.x; viewY = m.y; viewZoom = std::max(viewZoom, 4.6f); Sound("ui_move");
			return;
		}
	};

	// The two charts.
	canvas.Box(side, top, mw - side, 72.f, kNight.Dim(0.96f)); canvas.Fade(side, 164.f, mw - side, 24.f, kNight.Dim(0.96f), kNight.Dim(0.f));
	for (int c = 0; c < kCharts; ++c)
	{
		const float bw = std::min(260.f, (mw - side - 60.f) * 0.5f), x = cx + (c == 0 ? -bw - 6.f : 6.f);
		int own = 0;
		for (int i = 0; i < kChartSchools; ++i) { own += had[c * kChartSchools + i]; }
		if (Button(4 + c, x, 106.f, bw, 54.f, g.graph.ChartName(c), want.empty() ? Num(own) + " of " + Num(static_cast<int>(g.graph.Nodes().size()) / 2) : Num(found[c]) + " found", c == chart)) { Turn(c); }
		if (c == chart) { canvas.Box(x, 158.f, bw, 3.f, kPaper); }
	}
	canvas.Text(cx - std::min(260.f, (mw - side - 60.f) * 0.5f) - 34.f, 120.f, 21.f, in->gamepad ? "LS" : "Tab", kFaint, Align::Centre, Face::Bold);

	// Search and filters, left of the map.
	{
		const float x = 28.f, bw = side - 44.f;
		canvas.Box(0.f, top, side, 988.f, Ink{0.045f, 0.07f, 0.078f, 0.98f});
		const bool find = Item_(2, x, 108.f, bw, 50.f, lit);
		labels.push_back("Search");
		canvas.Box(x, 108.f, bw, 50.f, typing || lit ? Ink{0.15f, 0.30f, 0.31f, 0.95f} : kSlate);
		// A long search shows its end, where the next letter goes.
		std::string shown = typing || !search.empty() ? search : std::string(in->gamepad ? "Search (Y)" : "Search (/)");
		while (!shown.empty() && canvas.Measure(shown + "|", 24.f) > bw - 30.f) { shown.erase(0, 1); }
		canvas.Text(x + 16.f, 119.f, 24.f, shown + (typing && std::fmod(clock, 1.f) < 0.5f ? "|" : ""), search.empty() && !typing ? kDim : kPaper);
		if (typing)
		{
			Type(*in, search);
			const bool done = in->Has("Enter") || in->Has("Gamepad_FaceButton_Bottom");
			if (done || (click && !Hot(x, 108.f, bw, 50.f))) { typing = false; settle = 1; if (done && !want.empty() && found[0] + found[1] > 0 && (node < 0 || !show[static_cast<size_t>(node)])) { Next(1); focus = 1; } }
		}
		else if (find || in->Has("Slash") || in->Has("Gamepad_FaceButton_Top") || (!force.empty() && force == "Search")) { force.clear(); typing = true; search.clear(); }
		float y = 168.f;
		if (!want.empty())
		{
			const int hits = found[0] + found[1];
			if (Button(3, x, y, bw - 56.f, 42.f, hits == 0 ? "Nothing found" : "Next of " + Num(hits), "", false, hits == 0) || (!typing && in->Has("N") && hits > 0)) { Next(1); }
			if (Button(6, x + bw - 48.f, y, 48.f, 42.f, "x")) { search.clear(); }
		}
		y = 222.f;
		canvas.Text(x, y, 20.f, "Schools", kDim, Align::Left, Face::Bold); y += 30.f;
		for (int i = 0; i < kChartSchools; ++i, y += 46.f)
		{
			const int s = chart * kChartSchools + i;
			const bool on = (schoolMask >> s) & 1;
			if (Button(10 + i, x, y, bw, 42.f, g.graph.Info(static_cast<School>(s)).name, Num(had[s])))
			{
				// The first press leaves one school. More can join it, and the last one to go brings all back.
				const int bit = 1 << s;
				schoolMask = (schoolMask & schoolBits) == schoolBits ? (schoolMask & ~schoolBits) | bit : schoolMask ^ bit;
				if ((schoolMask & schoolBits) == 0) { schoolMask |= schoolBits; }
			}
			canvas.Box(x, y, 6.f, 42.f, kSchool[s].Dim(on ? 1.f : 0.25f));
			if (!on) { canvas.Box(x, y, bw, 42.f, kNight.Dim(0.5f)); }
		}
		y += 10.f;
		canvas.Text(x, y, 20.f, "Shapes. Press to filter", kDim, Align::Left, Face::Bold); y += 30.f;
		for (int i = 0; i < 6; ++i, y += 42.f)
		{
			const bool on = i < 5 ? (stateMask >> i) & 1 : onlyAbilities;
			if (Button(21 + i, x, y, bw, 38.f, std::string("      ") + (i < 5 ? kStateNames[i] : "Abilities"), Num(i < 5 ? tally[i] : abilitiesHere), on)) { if (i < 5) { stateMask ^= 1 << i; } else { onlyAbilities = !onlyAbilities; } }
			Badge(canvas, i < 5 ? static_cast<NodeState>(i) : NodeState::NeedsPoints, i == 5, x + 23.f, y + 19.f, i == 5 ? 10.f : 9.f, kTeal, 1.f);
		}
		y += 6.f;
		if (narrowed && Button(27, x, y, bw, 40.f, "Show everything")) { schoolMask |= schoolBits; stateMask = 0; onlyAbilities = false; }
	}

	// Details.
	const float px = mw, tx = px + 32.f, tw = panel - 64.f, floor_ = 934.f;
	canvas.Box(px, top, panel, 988.f, Ink{0.045f, 0.07f, 0.078f, 0.98f});
	canvas.Text(tx, 108.f, 54.f, Num(points), points > 0 ? kSky : kPaper, Align::Left, Face::Title);
	canvas.Text(tx + 24.f + canvas.Measure(Num(points), 54.f, Face::Title), 132.f, 24.f, points == 1 ? "point to spend" : "points to spend", kDim);
	canvas.Text(tx, 176.f, 23.f, Num(g.book.Count()) + " of " + Num(static_cast<int>(g.graph.Nodes().size())) + " learned", kDim);
	float y = 184.f + 36.f * ts;
	const bool safe = g.SafeGround();
	if (node >= 0)
	{
		const SkillNode& n = At(node);
		const Ink c = kSchool[static_cast<int>(n.school)];
		const auto tick = [&](bool on, const std::string& text) { canvas.Ring(tx + 8.f, y + 13.f, 6.f, 2.f, on ? kTeal : kFaint); if (on) { canvas.Disc(tx + 8.f, y + 13.f, 3.5f, kTeal); } y += canvas.Para(tx + 26.f, y, tw - 26.f, 21.f, text, on ? kPaper : kDim) + 2.f; };
		canvas.Box(tx, y - 8.f, tw, 2.f, c);
		canvas.Text(tx, y + 4.f, 22.f, g.graph.Info(n.school).name + ", tier " + Num(n.tier) + (n.isAbility ? ", ability" : ""), c, Align::Left, Face::Bold); y += 34.f * ts;
		y += canvas.Para(tx, y, tw, 34.f, n.isAbility ? n.name : n.cluster, kPaper, Face::Title) + 2.f;
		y += canvas.Para(tx, y, tw, 25.f, n.effect, kPaper) + 4.f;
		if (!n.isAbility)
		{
			const int now = static_cast<int>(g.book.Bonus(n.stat) * 100.f + 0.5f);
			y += canvas.Para(tx, y, tw, 21.f, "You have +" + Num(now) + "% of its base so far, of +30% on the whole path.", kDim) + 4.f;
		}
		else if (!Acts(n.ability)) { y += canvas.Para(tx, y, tw, 21.f, "Not in the game yet. Learning it does nothing so far.", kBronze) + 4.f; }
		y += 8.f;
		if (n.gate.Any())
		{
			canvas.Text(tx, y, 21.f, "Condition", kBronze, Align::Left, Face::Bold); y += 28.f * ts;
			if (n.gate.bosses > 0) { tick(bosses >= n.gate.bosses, Num(n.gate.bosses) + " different guardians defeated, " + Num(bosses) + " so far"); }
			for (const Ability a : n.gate.abilities) { tick(g.book.Has(a), At(g.graph.NodeOf(a)).name + " learned"); }
			y += 6.f;
		}
		if (g.book.Owns(node))
		{
			const int k = static_cast<int>(refund.size());
			canvas.Text(tx, y, 25.f, "Learned", kTeal, Align::Left, Face::Bold); y += 36.f * ts;
			std::vector<int> others;
			for (const int i : refund) { if (i != node) { others.push_back(i); } }
			y += canvas.Para(tx, y, tw, 22.f, others.empty() ? "A refund gives back 1 point and removes nothing else." : "A refund gives back " + Num(k) + " points. It also removes what hangs on this skill: " + Sum(g.graph, others, 8) + ".", kDim) + 10.f;
			if (Button(30, tx, y, tw, 56.f, k > 1 ? "Refund " + Num(k) + " skills" : "Refund", safe ? "Free" : "Find safe ground", false, !safe) || (safe && in->Has("Gamepad_FaceButton_Left")) || (onMap && ok && safe))
			{
				const int at = node;
				ask = {"Refund " + n.name + "?", k > 1 ? "These " + Num(k) + " skills are removed together and " + Num(k) + " points come back: " + Sum(g.graph, refund, 10) + ". They are ringed in red on the map." : "One point comes back.", "Refund", [&g, at] { g.RefundSkill(at); }};
				settle = 1; return;
			}
		}
		else if (route.legal)
		{
			const int cost = route.Cost();
			canvas.Text(tx, y, 25.f, cost == 1 ? "Costs 1 point" : "Cheapest route: " + Num(cost) + " points", cost <= points ? kSky : kBronze, Align::Left, Face::Bold); y += 34.f * ts;
			if (cost > 1) { std::vector<int> way(route.order.begin(), route.order.end()); way.erase(std::remove(way.begin(), way.end(), node), way.end()); y += canvas.Para(tx, y, tw, 22.f, "It leads through " + Sum(g.graph, way, 8) + ".", kDim) + 6.f; }
			if (cost > points) { y += canvas.Para(tx, y, tw, 22.f, "You need " + Num(cost - points) + " more. Guardians give 5, levels give 2 and hidden shrines give 1.", kDim) + 6.f; }
			y += 4.f;
			if (Button(31, tx, y, tw, 56.f, cost == 1 ? "Learn" : "Learn the whole route", Points(cost), false, cost > points) || (onMap && ok && cost <= points))
			{
				const int at = node;
				if (cost == 1) { if (g.BuySkill(at)) { Sound("skill"); } }
				else { ask = {"Learn " + Num(cost) + " skills?", "The route to " + n.name + " costs " + Num(cost) + " points and leaves you " + Num(points - cost) + ". It brings " + Sum(g.graph, route.order, 10) + ". Refunds are free on safe ground.", "Learn them", [this, &g, at] { if (g.BuyRoute(at)) { Sound("skill"); } }}; settle = 1; return; }
			}
		}
		else { canvas.Text(tx, y, 25.f, "No route yet", kBronze, Align::Left, Face::Bold); y += 34.f * ts; y += canvas.Para(tx, y, tw, 22.f, route.blockedBy + ".", kDim) + 6.f; }
		if (y < 200.f + 520.f) { y = std::max(y + 66.f, 200.f); }
		else { y += 66.f; }
		if (y + 30.f < floor_)
		{
			canvas.Text(tx, y, 21.f, g.book.Owns(node) ? "Connects to" : "Needs one of these beside it", kDim, Align::Left, Face::Bold); y += 28.f * ts;
			for (const int l : n.links) { if (y + 26.f * ts > floor_) { break; } tick(Held(l), l == kOrigin ? "The free center" : At(l).name); }
		}
	}
	else
	{
		y += canvas.Para(tx, y, tw, 25.f, "Twelve paths on two charts share one free center and one purse of points.", kDim) + 14.f;
		canvas.Para(tx, y, tw, 25.f, "Pick a skill to see exactly what it does, what it needs and the cheapest way to reach it. Come closer to read names and costs.", kDim);
	}
	if (g.book.Count() > 0 && Button(32, tx, 950.f, tw, 50.f, "Refund everything", safe ? "Free" : "Find safe ground", false, !safe))
	{
		ask = {"Refund everything?", "All " + Num(g.book.Count()) + " points come back, from both charts. Weapons, elements, mounts and gear stay.", "Refund all", [&g] { g.RefundEverything(); }};
		settle = 1; return;
	}
	canvas.Fade(side, foot - 34.f, mw - side, 24.f, kNight.Dim(0.f), kNight.Dim(0.96f)); canvas.Box(side, foot - 10.f, mw - side, 1090.f - foot, kNight.Dim(0.96f));
	canvas.Para(side + 24.f, foot, mw - side - 48.f, 21.f, keys, kDim);
}
} // namespace ab
