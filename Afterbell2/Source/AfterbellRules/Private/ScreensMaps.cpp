// The zoomable skill map and the world map. Both draw only what is in view.
#include "ab/Screens.h"
#include "ScreenInk.h"
#include "Sites.h"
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
} // namespace

void Screens::SkillsPage(float dt, Game& g)
{
	const float panel = 470.f, mw = w - panel, cx = mw * 0.5f, cy = 580.f;
	const int bosses = g.prog.BossCount(), points = g.Unspent();
	const std::vector<SkillNode>& nodes = g.graph.Nodes();
	const std::string want = Lower(search);

	// View.
	const float zoomBy = in->wheel * 0.16f + (in->gamepad ? in->zoom * dt * 1.8f : 0.f);
	if (zoomBy != 0.f && in->px < mw)
	{
		const float old = viewZoom;
		viewZoom = Clamp(viewZoom * std::exp(zoomBy), 1.1f, 9.f);
		if (!in->gamepad) { viewX += (in->px - cx) * (1.f / old - 1.f / viewZoom); viewY += (in->py - cy) * (1.f / old - 1.f / viewZoom); }
	}
	viewX += in->rx * dt * 700.f / viewZoom; viewY -= in->ry * dt * 700.f / viewZoom;
	const bool over = in->px >= 0.f && in->px < mw && in->py > 170.f && in->py < 1000.f;
	if (click && over) { dragging = true; dragged = 0.f; dragX = in->px; dragY = in->py; }
	if (dragging)
	{
		dragged += std::fabs(in->px - dragX) + std::fabs(in->py - dragY);
		if (dragged > 6.f) { viewX -= (in->px - dragX) / viewZoom; viewY -= (in->py - dragY) / viewZoom; }
		dragX = in->px; dragY = in->py;
	}
	viewX = Clamp(viewX, -380.f, 380.f); viewY = Clamp(viewY, -380.f, 380.f);
	const auto sx = [&](float x) { return cx + (x - viewX) * viewZoom; };
	const auto sy = [&](float y) { return cy + (y - viewY) * viewZoom; };
	const auto shown = [&](int i)
	{
		const SkillNode& n = nodes[static_cast<size_t>(i)];
		if (!((schoolMask >> static_cast<int>(n.school)) & 1)) { return false; }
		if (nodeFilter == 1 && !g.book.CanBuy(i, bosses, points)) { return false; }
		if (nodeFilter == 2 && !n.isAbility) { return false; }
		return want.empty() || Lower(n.name).find(want) != std::string::npos || Lower(n.effect).find(want) != std::string::npos;
	};

	// Choose a node by pointer or by direction.
	if (dragging && !held)
	{
		dragging = false;
		if (dragged <= 6.f)
		{
			float best = 22.f; int hit = -1;
			for (size_t i = 0; i < nodes.size(); ++i) { const float d = std::hypot(sx(nodes[i].x) - in->px, sy(nodes[i].y) - in->py); if (d < best) { best = d; hit = static_cast<int>(i); } }
			if (hit >= 0) { node = hit; Sound("ui_move"); }
		}
	}
	const bool onMap = focus == 1;
	if (onMap && !typing && (navX || navY) && repeatNode <= 0.f)
	{
		const float fx = node >= 0 ? nodes[static_cast<size_t>(node)].x : 0.f, fy = node >= 0 ? nodes[static_cast<size_t>(node)].y : 0.f;
		float best = 1e9f; int to = -1;
		for (size_t i = 0; i < nodes.size(); ++i)
		{
			if (static_cast<int>(i) == node || !shown(static_cast<int>(i))) { continue; }
			const float dx = nodes[i].x - fx, dy = nodes[i].y - fy, go = dx * static_cast<float>(navX) + dy * static_cast<float>(navY), l = std::hypot(dx, dy);
			if (go < l * 0.5f) { continue; }
			const float s = l * (2.2f - go / std::max(l, 0.01f));
			if (s < best) { best = s; to = static_cast<int>(i); }
		}
		if (to >= 0) { node = to; viewX = Damp(viewX, nodes[static_cast<size_t>(to)].x, 30.f, 0.05f); viewY = Damp(viewY, nodes[static_cast<size_t>(to)].y, 30.f, 0.05f); Sound("ui_move"); }
		else if (navY < 0) { focus = 2; }
		else if (navX > 0 && node >= 0) { focus = g.book.Owns(node) ? 30 : 31; }
		repeatNode = 0.16f;
	}
	repeatNode = navX || navY ? repeatNode - dt : 0.f;
	if (node >= 0 && onMap && in->gamepad) { viewX = Damp(viewX, nodes[static_cast<size_t>(node)].x, 6.f, dt); viewY = Damp(viewY, nodes[static_cast<size_t>(node)].y, 6.f, dt); }

	if (node != routeFor || g.book.Count() != routeOwned || bosses != routeBosses)
	{
		routeFor = node; routeOwned = g.book.Count(); routeBosses = bosses; route = {}; refund.clear();
		if (node >= 0) { if (g.book.Owns(node)) { refund = g.book.RefundPreview(node, bosses); } else { route = g.book.CheapestRoute(node, bosses); } }
	}
	std::vector<uint8_t> mark(nodes.size(), 0);
	for (const int i : route.order) { mark[static_cast<size_t>(i)] = 1; }
	for (const int i : refund) { mark[static_cast<size_t>(i)] = 2; }

	Back0();
	const auto seen = [&](float x, float y, float pad) { return x > -pad && x < mw + pad && y > 92.f - pad && y < 1080.f + pad; };
	for (int i = 1; i <= 10; ++i) { canvas.Ring(sx(0.f), sy(0.f), (50.f + 32.f * static_cast<float>(i - 1)) * viewZoom, 1.f, kFaint.Dim(i % 3 == 0 ? 0.28f : 0.12f)); }
	const auto edge = [&](float x0, float y0, float x1, float y1, int a, int b)
	{
		if (!seen((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, std::hypot(x1 - x0, y1 - y0))) { return; }
		const bool own = g.book.Owns(a) && g.book.Owns(b);
		const bool way = (a == kOrigin || g.book.Owns(a) || mark[static_cast<size_t>(a)] == 1) && (b == kOrigin || g.book.Owns(b) || mark[static_cast<size_t>(b)] == 1) && !own;
		canvas.Line(x0, y0, x1, y1, own ? 3.2f : (way ? 3.4f : 1.4f), own ? kPaper.Dim(0.85f) : (way ? kSky.Dim(0.9f) : kFaint.Dim(0.5f)));
	};
	for (const std::pair<int, int>& e : g.graph.Edges())
	{
		const float x0 = e.first == kOrigin ? 0.f : nodes[static_cast<size_t>(e.first)].x, y0 = e.first == kOrigin ? 0.f : nodes[static_cast<size_t>(e.first)].y;
		const float x1 = e.second == kOrigin ? 0.f : nodes[static_cast<size_t>(e.second)].x, y1 = e.second == kOrigin ? 0.f : nodes[static_cast<size_t>(e.second)].y;
		edge(sx(x0), sy(y0), sx(x1), sy(y1), e.first, e.second);
	}
	canvas.Disc(sx(0.f), sy(0.f), 7.f * std::sqrt(viewZoom) + 4.f, kPaper); canvas.Ring(sx(0.f), sy(0.f), 11.f * std::sqrt(viewZoom) + 4.f, 2.f, kPaper.Dim(0.7f), 20.f, 320.f);

	nodesDrawn = 0;
	const float unit = 2.6f * std::pow(viewZoom, 0.75f) + 1.2f;
	for (size_t i = 0; i < nodes.size(); ++i)
	{
		const SkillNode& n = nodes[i];
		const float x = sx(n.x), y = sy(n.y);
		if (!seen(x, y, 40.f)) { continue; }
		++nodesDrawn;
		const float dim = shown(static_cast<int>(i)) ? 1.f : 0.16f, r = unit * (n.isAbility ? 1.9f : 1.f);
		const Ink c = kSchool[static_cast<int>(n.school)];
		// Each state has its own shape: full disc, ring with a plus, hollow ring, square, small dot. Abilities are diamonds.
		const int sides = n.isAbility ? 4 : 0;
		const NodeState st = g.book.StateOf(static_cast<int>(i), bosses, points);
		if (st == NodeState::Owned) { canvas.Disc(x, y, r, c.Dim(dim), sides); if (n.isAbility) { canvas.Disc(x, y, r * 0.45f, kPaper.Dim(dim), 4); } }
		else if (st == NodeState::Affordable) { canvas.Disc(x, y, r, kNight.Dim(dim), sides); canvas.Ring(x, y, r, 2.2f, kPaper.Dim(dim), 0.f, 360.f, sides); canvas.Line(x - r * 0.42f, y, x + r * 0.42f, y, 2.f, kPaper.Dim(dim)); canvas.Line(x, y - r * 0.42f, x, y + r * 0.42f, 2.f, kPaper.Dim(dim)); }
		else if (st == NodeState::NeedsPoints) { canvas.Disc(x, y, r, kNight.Dim(dim), sides); canvas.Ring(x, y, r, 1.8f, c.Dim(0.9f * dim), 0.f, 360.f, sides); }
		else if (st == NodeState::Gated) { canvas.Box(x - r * 0.72f, y - r * 0.72f, r * 1.44f, r * 1.44f, kNight.Dim(dim)); canvas.Frame(x - r * 0.72f, y - r * 0.72f, r * 1.44f, r * 1.44f, 2.f, kBronze.Dim(dim)); canvas.Box(x - 1.5f, y - r * 0.3f, 3.f, r * 0.6f, kBronze.Dim(dim)); }
		else { if (n.isAbility) { canvas.Disc(x, y, r * 0.8f, kNight.Dim(dim), 4); canvas.Ring(x, y, r * 0.8f, 1.4f, c.Dim(0.5f * dim), 0.f, 360.f, 4); } else { canvas.Disc(x, y, r * 0.5f, c.Dim(0.5f * dim)); } }
		if (mark[i] == 1) { canvas.Ring(x, y, r + 5.f, 2.2f, kSky); }
		if (mark[i] == 2) { canvas.Ring(x, y, r + 5.f, 2.2f, kRed); }
		if (static_cast<int>(i) == node) { canvas.Ring(x, y, r + 10.f, 3.f, kPaper, clock * 60.f, 280.f); }
		if (n.isAbility && viewZoom > 2.3f && dim > 0.5f) { canvas.Text(x, y + r + 5.f, 18.f, n.name, kPaper.Dim(0.9f), Align::Centre, Face::Bold, true); }
	}

	if (Tabs()) { return; }

	// Filters, above the map.
	{
		bool lit = false;
		canvas.Fade(0.f, 92.f, mw, 84.f, kNight.Dim(0.95f), kNight.Dim(0.f));
		Item_(1, 20.f, 184.f, mw - 40.f, 810.f, lit);
		const bool find = Item_(2, 40.f, 108.f, 300.f, 50.f, lit);
		labels.push_back("Search");
		canvas.Box(40.f, 108.f, 300.f, 50.f, typing || lit ? Ink{0.15f, 0.30f, 0.31f, 0.95f} : kSlate);
		canvas.Text(58.f, 119.f, 24.f, typing || !search.empty() ? search + (typing && std::fmod(clock, 1.f) < 0.5f ? "|" : "") : std::string(in->gamepad ? "Search (Y)" : "Search (/)"), search.empty() && !typing ? kDim : kPaper);
		if (typing) { Type(*in, search); if (in->Has("Enter") || in->Has("Gamepad_FaceButton_Bottom") || (click && !Hot(40.f, 108.f, 300.f, 50.f))) { typing = false; settle = 1; } }
		else if (find || in->Has("Slash") || in->Has("Gamepad_FaceButton_Top") || (!force.empty() && force == "Search")) { force.clear(); typing = true; search.clear(); }
		float x = 356.f;
		for (int i = 0; i < 6; ++i)
		{
			const bool on = (schoolMask >> i) & 1;
			const std::string& name = g.graph.Info(static_cast<School>(i)).name;
			const float bw = 92.f;
			const bool go = Item_(10 + i, x, 108.f, bw, 50.f, lit);
			labels.push_back(name);
			canvas.Box(x, 108.f, bw, 50.f, lit ? Ink{0.20f, 0.42f, 0.42f, 1.f} : kSlate); canvas.Box(x, 154.f, bw, 4.f, kSchool[i].Dim(on ? 1.f : 0.2f));
			canvas.Text(x + bw * 0.5f, 120.f, 22.f, name, on ? kPaper : kFaint, Align::Centre, Face::Bold);
			if (go) { schoolMask = schoolMask == 63 ? 1 << i : (schoolMask ^ (1 << i)); if (schoolMask == 0) { schoolMask = 63; } Sound("ui_ok"); }
			x += bw + 6.f;
		}
		static const char* filters[3] = {"All", "Can learn", "Abilities"};
		if (Button(20, x + 8.f, 108.f, 160.f, 50.f, filters[nodeFilter])) { nodeFilter = (nodeFilter + 1) % 3; }
	}

	// Details.
	const float px = mw, tx = px + 32.f, tw = panel - 64.f;
	canvas.Box(px, 92.f, panel, 988.f, Ink{0.045f, 0.07f, 0.078f, 0.98f});
	canvas.Text(tx, 112.f, 54.f, Num(points), points > 0 ? kSky : kPaper, Align::Left, Face::Title);
	canvas.Text(tx + 24.f + canvas.Measure(Num(points), 54.f, Face::Title), 136.f, 24.f, points == 1 ? "point to spend" : "points to spend", kDim);
	canvas.Text(tx, 184.f, 23.f, Num(g.book.Count()) + " of 600 learned", kDim);
	float y = 236.f;
	if (node >= 0)
	{
		const SkillNode& n = g.graph.At(node);
		canvas.Box(tx, y - 8.f, tw, 2.f, kSchool[static_cast<int>(n.school)]);
		canvas.Text(tx, y + 6.f, 22.f, g.graph.Info(n.school).name + ", tier " + Num(n.tier) + (n.isAbility ? ", ability" : ""), kSchool[static_cast<int>(n.school)], Align::Left, Face::Bold); y += 40.f;
		y += canvas.Para(tx, y, tw, 34.f, n.isAbility ? n.name : n.cluster, kPaper, Face::Title) + 4.f;
		y += canvas.Para(tx, y, tw, 26.f, n.effect, kPaper) + 14.f;
		if (!n.gateText.empty()) { const bool met = g.book.GateMet(node, bosses); canvas.Text(tx, y, 23.f, met ? "Requirement met" : "Requires", met ? kTeal : kBronze, Align::Left, Face::Bold); y += 32.f; y += canvas.Para(tx, y, tw, 23.f, n.gateText, kDim) + 12.f; }
		canvas.Text(tx, y, 23.f, "Connects to", kDim, Align::Left, Face::Bold); y += 32.f;
		int listed = 0;
		for (const int l : n.links)
		{
			if (listed++ >= 5) { break; }
			const bool own = l == kOrigin || g.book.Owns(l);
			canvas.Ring(tx + 8.f, y + 13.f, 6.f, 2.f, own ? kTeal : kFaint); if (own) { canvas.Disc(tx + 8.f, y + 13.f, 3.5f, kTeal); }
			canvas.Text(tx + 26.f, y, 22.f, l == kOrigin ? "The free center" : g.graph.At(l).name, own ? kPaper : kDim); y += 30.f;
		}
		y += 16.f;
		const bool safe = g.SafeGround();
		if (g.book.Owns(node))
		{
			const int k = static_cast<int>(refund.size());
			canvas.Text(tx, y, 25.f, "Learned", kTeal, Align::Left, Face::Bold); y += 40.f;
			y += canvas.Para(tx, y, tw, 23.f, k > 1 ? "A refund returns " + Num(k) + " points, because " + Num(k - 1) + " other skills reach the center through it." : "A refund returns 1 point.", kDim) + 10.f;
			if (Button(30, tx, y, tw, 56.f, k > 1 ? "Refund " + Num(k) + " skills" : "Refund", safe ? "Free" : "Find safe ground", false, !safe) || (safe && in->Has("Gamepad_FaceButton_Left")))
			{
				const int at = node;
				ask = {"Refund " + n.name + "?", k > 1 ? "These " + Num(k) + " skills are removed together and " + Num(k) + " points come back. They are ringed in red on the map." : "One point comes back.", "Refund", [&g, at] { g.RefundSkill(at); }};
				settle = 1; return;
			}
		}
		else if (route.legal)
		{
			const int cost = route.Cost();
			canvas.Text(tx, y, 25.f, cost == 1 ? "Costs 1 point" : "Cheapest route: " + Num(cost) + " points", cost <= points ? kSky : kBronze, Align::Left, Face::Bold); y += 40.f;
			if (cost > points) { y += canvas.Para(tx, y, tw, 23.f, "You need " + Num(cost - points) + " more. Bosses give 5, levels give 2 and hidden shrines give 1.", kDim) + 10.f; }
			if (Button(31, tx, y, tw, 56.f, cost == 1 ? "Learn" : "Learn the whole route", Num(cost) + (cost == 1 ? " point" : " points"), false, cost > points) || (onMap && ok && cost <= points))
			{
				const int at = node;
				if (cost == 1) { if (g.BuySkill(at)) { Sound("skill"); } }
				else { ask = {"Learn " + Num(cost) + " skills?", "The route to " + n.name + " is ringed in blue on the map. Refunds are free on safe ground.", "Learn them", [this, &g, at] { if (g.BuyRoute(at)) { Sound("skill"); } }}; settle = 1; return; }
			}
		}
		else { canvas.Text(tx, y, 25.f, "No route yet", kBronze, Align::Left, Face::Bold); y += 36.f; canvas.Para(tx, y, tw, 23.f, route.blockedBy, kDim); }
	}
	else { canvas.Para(tx, y, tw, 25.f, "Six paths share one free center. Pick a skill to see what it does and the cheapest way to reach it.", kDim); }

	// Legend, always in view because shape carries meaning here.
	float ly = 846.f;
	canvas.Box(tx, ly - 14.f, tw, 1.f, kFaint.Dim(0.5f));
	const auto key = [&](int i, const char* t, const std::function<void(float, float)>& draw) { const float lx = tx + 14.f + (tw * 0.5f) * static_cast<float>(i % 2), yy = ly + 10.f + 32.f * static_cast<float>(i / 2); draw(lx, yy); canvas.Text(lx + 22.f, yy - 13.f, 20.f, t, kDim); };
	key(0, "Learned", [&](float a, float b) { canvas.Disc(a, b, 8.f, kTeal); });
	key(1, "Can learn", [&](float a, float b) { canvas.Ring(a, b, 8.f, 2.f, kPaper); canvas.Line(a - 4.f, b, a + 4.f, b, 2.f, kPaper); canvas.Line(a, b - 4.f, a, b + 4.f, 2.f, kPaper); });
	key(2, "Needs points", [&](float a, float b) { canvas.Ring(a, b, 8.f, 2.f, kTeal); });
	key(3, "Has a condition", [&](float a, float b) { canvas.Frame(a - 7.f, b - 7.f, 14.f, 14.f, 2.f, kBronze); canvas.Box(a - 1.f, b - 3.f, 2.f, 6.f, kBronze); });
	key(4, "Not connected", [&](float a, float b) { canvas.Disc(a, b, 4.f, kTeal.Dim(0.5f)); });
	key(5, "Ability", [&](float a, float b) { canvas.Ring(a, b, 9.f, 2.f, kTeal, 0.f, 360.f, 4); });
	if (g.book.Count() > 0 && Button(32, tx, 960.f, tw, 50.f, "Refund everything", g.SafeGround() ? "Free" : "Find safe ground", false, !g.SafeGround()))
	{
		ask = {"Refund everything?", "All " + Num(g.book.Count()) + " points come back.", "Refund all", [&g] { while (g.book.Count() > 0) { int at = -1; for (size_t i = 0; i < g.graph.Nodes().size() && at < 0; ++i) { if (g.book.Owns(static_cast<int>(i))) { at = static_cast<int>(i); } } if (g.RefundSkill(at) <= 0) { break; } } }};
		settle = 1; return;
	}
	canvas.Text(40.f, 1036.f, 21.f, in->gamepad ? "Left stick picks, right stick pans, triggers zoom, A learns, X refunds" : "Drag to pan, wheel to zoom, click a skill, / to search", kDim);
}

std::vector<uint8_t> Screens::MapPicture(int size)
{
	const int wide = size * kLandCols / kLandRows;
	std::vector<uint8_t> out(static_cast<size_t>(size * wide * 4), 255);
	const float step = (kMapNorth - kMapSouth) / static_cast<float>(size);
	std::vector<float> h(static_cast<size_t>((size + 1) * (wide + 1)));
	for (int r = 0; r <= size; ++r) { for (int c = 0; c <= wide; ++c) { h[static_cast<size_t>(r * (wide + 1) + c)] = World::Height(kMapNorth - static_cast<float>(r) * step, kMapWest + static_cast<float>(c) * step); } }
	for (int r = 0; r < size; ++r)
	{
		for (int c = 0; c < wide; ++c)
		{
			const float x = kMapNorth - (static_cast<float>(r) + 0.5f) * step, y = kMapWest + (static_cast<float>(c) + 0.5f) * step;
			const float a = h[static_cast<size_t>(r * (wide + 1) + c)], b = h[static_cast<size_t>(r * (wide + 1) + c + 1)], d = h[static_cast<size_t>((r + 1) * (wide + 1) + c)];
			const Vec3 n = Norm(Vec3((d - a) / step, (a - b) / step, 1.f));
			const float light = Clamp(0.62f + 0.55f * Dot(n, Norm(Vec3(0.55f, -0.55f, 0.62f))), 0.35f, 1.25f), wet = World::WaterAt(x, y);
			Vec3 k;
			if (wet > a) { k = Mix(Vec3(0.24f, 0.36f, 0.38f), Vec3(0.09f, 0.17f, 0.20f), Clamp01((wet - a) / 900.f)); }
			else
			{
				switch (World::GroundMat(x, y, a, n.z))
				{
				case Mat::Snow: case Mat::Ice: k = {0.80f, 0.82f, 0.84f}; break;
				case Mat::Basalt: k = {0.27f, 0.23f, 0.22f}; break;
				case Mat::Lava: k = {0.78f, 0.30f, 0.12f}; break;
				case Mat::Grass: k = {0.38f, 0.44f, 0.30f}; break;
				case Mat::Sand: k = {0.62f, 0.56f, 0.43f}; break;
				case Mat::Rock: case Mat::Stone: case Mat::StoneDark: k = {0.48f, 0.47f, 0.44f}; break;
				case Mat::Cobble: k = {0.58f, 0.53f, 0.45f}; break;
				case Mat::StoneMoss: k = {0.42f, 0.45f, 0.36f}; break;
				case Mat::Salt: k = {0.78f, 0.76f, 0.71f}; break;
				case Mat::RedEarth: k = {0.56f, 0.38f, 0.26f}; break;
				case Mat::RedRock: k = {0.52f, 0.32f, 0.22f}; break;
				case Mat::Mud: k = {0.34f, 0.32f, 0.25f}; break;
				default: k = {0.50f, 0.44f, 0.34f}; break;
				}
				k = k * light;
			}
			const size_t o = static_cast<size_t>((r * wide + c) * 4);
			out[o] = static_cast<uint8_t>(Clamp01(k.x) * 255.f); out[o + 1] = static_cast<uint8_t>(Clamp01(k.y) * 255.f); out[o + 2] = static_cast<uint8_t>(Clamp01(k.z) * 255.f);
		}
	}
	return out;
}

void Screens::MapPage(float dt, Game& g)
{
	const float panel = 430.f, mw = w - panel, cx = mw * 0.5f, cy = 586.f;
	constexpr float south = kMapSouth / kM, north = kMapNorth / kM, west = kMapWest / kM, east = kMapEast / kM;
	const float low = std::min(960.f / (north - south), mw / (east - west)); // both shores on one page
	if (mapZoom <= 0.f) { mapX = g.stride.pos.x / kM; mapY = g.stride.pos.y / kM; mapZoom = 0.62f; }
	const float zoomBy = in->wheel * 0.18f + (in->gamepad ? in->zoom * dt * 1.8f : 0.f);
	if (zoomBy != 0.f && (in->gamepad || in->px < mw))
	{
		const float old = mapZoom;
		mapZoom = Clamp(mapZoom * std::exp(zoomBy), low, 3.2f);
		if (!in->gamepad) { mapY += (in->px - cx) * (1.f / old - 1.f / mapZoom); mapX -= (in->py - cy) * (1.f / old - 1.f / mapZoom); }
	}
	const bool onMap = focus == 1 || focus < 0;
	const float ax = in->rx + (onMap && in->gamepad ? in->lx : 0.f), ay = in->ry + (onMap && in->gamepad ? in->ly : 0.f);
	mapY += ax * dt * 900.f / mapZoom; mapX += ay * dt * 900.f / mapZoom;
	const bool over = in->px >= 0.f && in->px < mw && in->py > 100.f;
	bool tap = false;
	if (click && over) { dragging = true; dragged = 0.f; dragX = in->px; dragY = in->py; }
	if (dragging)
	{
		dragged += std::fabs(in->px - dragX) + std::fabs(in->py - dragY);
		if (dragged > 6.f) { mapY -= (in->px - dragX) / mapZoom; mapX += (in->py - dragY) / mapZoom; }
		dragX = in->px; dragY = in->py;
		if (!held) { dragging = false; tap = dragged <= 6.f; }
	}
	mapX = Clamp(mapX, south, north); mapY = Clamp(mapY, west, east);
	const auto sx = [&](const Vec3& p) { return cx + (p.y / kM - mapY) * mapZoom; };
	const auto sy = [&](const Vec3& p) { return cy - (p.x / kM - mapX) * mapZoom; };
	Back0();

	// Picture, clipped to the page by adjusting its texture coordinates.
	{
		const float x0 = std::max(0.f, cx + (west - mapY) * mapZoom), x1 = std::min(mw, cx + (east - mapY) * mapZoom), y0 = std::max(92.f, cy - (north - mapX) * mapZoom), y1 = std::min(1080.f, cy - (south - mapX) * mapZoom);
		if (x1 > x0 && y1 > y0)
		{
			const auto u = [&](float x) { return ((x - cx) / mapZoom + mapY - west) / (east - west); };
			const auto v = [&](float y) { return (north - (mapX - (y - cy) / mapZoom)) / (north - south); };
			canvas.Map(x0, y0, x1 - x0, y1 - y0, u(x0), v(y0), u(x1), v(y1), {0.86f, 0.84f, 0.80f, 1.f});
		}
		// Land nobody has shown you yet stays under fog. Runs of cells merge into one quad.
		constexpr float cell = 64.f;
		constexpr int rows = kLandRows * 2, cols = kLandCols * 2;
		const std::vector<Vec3> eyes = g.MapEyes();
		const auto Seen = [&eyes](float x, float y) { for (const Vec3& e : eyes) { if ((e.x - x) * (e.x - x) + (e.y - y) * (e.y - y) < e.z * e.z) { return true; } } return false; };
		for (int r = 0; r < rows; ++r)
		{
			const float wx = north - cell * (static_cast<float>(r) + 0.5f), ty = cy - (wx + cell * 0.5f - mapX) * mapZoom, by = ty + cell * mapZoom;
			if (by < 92.f || ty > 1080.f) { continue; }
			int from = -1;
			for (int c = 0; c <= cols; ++c)
			{
				const bool fog = c < cols && !Seen(wx * kM, (west + cell * (static_cast<float>(c) + 0.5f)) * kM);
				if (fog && from < 0) { from = c; }
				if (!fog && from >= 0)
				{
					const float fx0 = std::max(0.f, cx + (west + cell * static_cast<float>(from) - mapY) * mapZoom), fx1 = std::min(mw, cx + (west + cell * static_cast<float>(c) - mapY) * mapZoom), fy = std::max(ty, 92.f);
					canvas.Box(fx0, fy, fx1 - fx0, by - fy, {0.07f, 0.10f, 0.11f, 0.90f});
					from = -1;
				}
			}
		}
	}
	const auto inside = [&](float x, float y, float pad) { return x > -pad && x < mw + pad && y > 92.f - pad && y < 1080.f + pad; };
	for (const std::vector<Vec3>& road : g.world->roads)
	{
		for (size_t i = 1; i < road.size(); ++i)
		{
			const float x0 = sx(road[i - 1]), y0 = sy(road[i - 1]), x1 = sx(road[i]), y1 = sy(road[i]);
			if (!inside((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, 60.f) || !g.MapSeen(road[i])) { continue; }
			canvas.Line(x0, y0, x1, y1, std::max(1.6f, 4.f * mapZoom), Ink{0.86f, 0.78f, 0.62f, 0.55f});
		}
	}
	// The side roads of the garrisons, thinner.
	for (int i = 0; i < kSpots; ++i)
	{
		const Lane l = SpotLane(i);
		if (!inside(sx(l.to), sy(l.to), 60.f) || !g.MapSeen(l.to)) { continue; }
		canvas.Line(sx(l.from), sy(l.from), sx(l.to), sy(l.to), std::max(1.2f, 2.6f * mapZoom), Ink{0.86f, 0.78f, 0.62f, 0.45f});
	}

	struct Mark { std::string id, name, what; Vec3 pos; bool stop = false; };
	const Vec3 cursor = in->gamepad ? Vec3(mapX * kM, mapY * kM, 0.f) : Vec3((mapX - (in->py - cy) / mapZoom) * kM, (mapY + (in->px - cx) / mapZoom) * kM, 0.f);
	Mark hover; float best = 24.f;
	const auto put = [&](const Mark& m, const std::function<void(float, float)>& draw)
	{
		const float x = sx(m.pos), y = sy(m.pos);
		if (!inside(x, y, 20.f)) { return; }
		draw(x, y);
		if (m.id == mapPick) { canvas.Ring(x, y, 19.f, 2.5f, kPaper, clock * 60.f, 280.f); }
		const float d = in->gamepad ? std::hypot(x - cx, y - cy) : std::hypot(x - in->px, y - in->py);
		if (d < best && (over || in->gamepad)) { best = d; hover = m; }
	};
	for (const Thing& t : g.world->things)
	{
		if (!g.MapSeen(t.pos)) { continue; }
		if (t.kind == ThingKind::Shrine) { const bool on = g.prog.shrines.count(t.id) > 0; put({t.id, t.name, on ? "Shrine. You can travel here." : "Shrine. Rest there to unlock travel.", t.pos, on}, [&](float x, float y) { canvas.Disc(x, y, 14.f, kNight.Dim(0.85f)); canvas.Box(x - 9.f, y - 7.f, 18.f, 3.f, on ? kTeal : kDim); canvas.Box(x - 7.f, y - 1.f, 14.f, 2.f, on ? kTeal : kDim); canvas.Box(x - 6.f, y - 7.f, 3.f, 15.f, on ? kTeal : kDim); canvas.Box(x + 3.f, y - 7.f, 3.f, 15.f, on ? kTeal : kDim); }); }
		else if (t.kind == ThingKind::Lookout) { const bool on = g.prog.lookouts.count(t.id) > 0; put({t.id, t.name, on ? "Lookout. Surveyed." : "Lookout. Climb it to reveal the land around it.", t.pos, false}, [&](float x, float y) { canvas.Disc(x, y, 9.f, kNight.Dim(0.85f), 3); canvas.Ring(x, y, 9.f, 2.f, on ? kPaper : kBronze, 0.f, 360.f, 3); }); }
		else if (t.kind == ThingKind::RegionBell) { const bool on = g.prog.Rung(t.region); put({t.id, t.name, on ? "Its bell answers." : "Defeat a guardian of this region, then ring it.", t.pos, false}, [&](float x, float y) { canvas.Disc(x, y, 11.f, on ? kBronze : kNight); canvas.Ring(x, y, 11.f, 2.f, kBronze); canvas.Box(x - 1.5f, y + 9.f, 3.f, 6.f, kBronze); }); }
		else if (t.kind == ThingKind::HiddenShrine && g.prog.hidden.count(t.id) && mapZoom > 0.5f) { put({t.id, t.name, "One skill point, already claimed.", t.pos, false}, [&](float x, float y) { canvas.Disc(x, y, 4.f, kSky); }); }
		else if (t.kind == ThingKind::Berth) { put({t.id, t.name, "A boat to the Hanging Court. It departs when both guardians of this shore have paid.", t.pos, false}, [&](float x, float y) { canvas.Disc(x, y, 10.f, kNight.Dim(0.85f)); canvas.Ring(x, y - 3.f, 8.f, 2.5f, kBronze, 90.f, 180.f); canvas.Box(x - 1.f, y - 9.f, 2.f, 8.f, kBronze); }); }
		else if (t.kind == ThingKind::TrialStone) { put({t.id, t.name, t.text, t.pos, false}, [&](float x, float y) { canvas.Disc(x, y, 8.f, kNight.Dim(0.9f), 6); canvas.Ring(x, y, 8.f, 2.f, g.prog.trials.count(t.id) ? kTeal : kDim, 0.f, 360.f, 6); }); }
	}
	for (const Stop& s : g.quests.stopDefs) { if (g.prog.stops.count(s.id)) { put({s.id, s.name, "A resident opened this stop.", s.pos, true}, [&](float x, float y) { canvas.Disc(x, y, 9.f, kTeal, 4); }); } }
	for (int i = 0; i < kBosses; ++i) { const Arena& a = g.world->arenas[i]; if (g.MapSeen(a.pos)) { const bool won = g.prog.Has(a.boss); put({GetBoss(a.boss).id, GetBoss(a.boss).name, won ? "Defeated. Rematches start at a shrine." : GetBoss(a.boss).title, a.pos, false}, [&](float x, float y) { canvas.Disc(x, y, 12.f, kNight.Dim(0.9f), 4); canvas.Ring(x, y, 12.f, 2.5f, won ? kDim : kRed, 0.f, 360.f, 4); if (!won) { canvas.Disc(x, y, 4.f, kRed, 4); } }); } }
	for (const QuestDef& d : g.quests.defs)
	{
		if (!g.quests.Active(d.id)) { continue; }
		const bool on = g.prog.tracked == d.id;
		for (const Vec3& p : g.quests.Markers(d.id)) { put({"quest:" + d.id, d.name, g.quests.Line(d.id), p, false}, [&](float x, float y) { canvas.Disc(x, y - 10.f, on ? 11.f : 8.f, on ? kBronze : kBronze.Dim(0.65f)); canvas.Line(x, y - 4.f, x, y + 5.f, 3.f, kBronze); }); }
	}
	for (size_t i = 0; i < g.prog.pins.size(); ++i) { put({"pin:" + Num(static_cast<int>(i)), "Pin " + Num(static_cast<int>(i) + 1), "Your mark.", g.prog.pins[i].pos, false}, [&](float x, float y) { canvas.Line(x, y - 14.f, x, y, 2.5f, kSky); canvas.Disc(x, y - 16.f, 7.f, kSky, 3); }); }
	{
		const float x = sx(g.stride.pos), y = sy(g.stride.pos), a = g.stride.yaw;
		const auto at = [&](float turn, float r) { return Vec2{x + std::sin((a + turn) * kDeg) * r, y - std::cos((a + turn) * kDeg) * r}; };
		canvas.Disc(x, y, 17.f, kNight.Dim(0.7f)); canvas.Poly({at(0.f, 16.f), at(140.f, 12.f), at(180.f, 5.f), at(220.f, 12.f)}, kPaper);
	}
	for (int i = 0; i < kRegions; ++i) { const Vec3 c = World::Centre(static_cast<Region>(i)); const float x = sx(c), y = sy(c); if (inside(x, y, 200.f)) { canvas.Text(x, y - 76.f * std::sqrt(mapZoom), 30.f, GetRegion(static_cast<Region>(i)).name, kPaper, Align::Centre, Face::Title, true); } }
	if (in->gamepad) { canvas.Line(cx - 14.f, cy, cx + 14.f, cy, 2.f, kPaper); canvas.Line(cx, cy - 14.f, cx, cy + 14.f, 2.f, kPaper); }

	if (Tabs()) { return; }

	// Choose or pin.
	bool lit = false;
	Item_(1, 20.f, 110.f, mw - 40.f, 900.f, lit);
	const bool act = tap || (in->gamepad && onMap && ok);
	if (act)
	{
		if (!hover.id.empty()) { mapPick = hover.id; Sound("ui_ok"); }
		else if (g.prog.pins.size() < 12) { g.prog.pins.push_back({cursor, 0}); mapPick = "pin:" + Num(static_cast<int>(g.prog.pins.size()) - 1); g.wantSave = true; Sound("ui_ok"); }
	}
	const float tx = mw + 30.f, tw = panel - 60.f;
	canvas.Box(mw, 92.f, panel, 988.f, Ink{0.045f, 0.07f, 0.078f, 0.98f});
	Mark show = hover;
	// The chosen mark keeps the panel unless another one is under the pointer.
	if (show.id.empty() && !mapPick.empty())
	{
		const Thing* t = g.world->FindThing(mapPick);
		if (t) { show = {t->id, t->name, "", t->pos, t->kind == ThingKind::Shrine && g.prog.shrines.count(t->id) > 0}; }
		for (const Stop& s : g.quests.stopDefs) { if (mapPick == s.id) { show = {s.id, s.name, "", s.pos, true}; } }
		for (size_t i = 0; i < g.prog.pins.size(); ++i) { if (mapPick == "pin:" + Num(static_cast<int>(i))) { show = {mapPick, "Pin " + Num(static_cast<int>(i) + 1), "Your mark.", g.prog.pins[i].pos, false}; } }
		if (mapPick.rfind("quest:", 0) == 0) { const std::string q = mapPick.substr(6); if (const QuestDef* d = g.quests.Def(q)) { show = {mapPick, d->name, g.quests.Line(q), g.stride.pos, false}; } }
	}
	float y = 130.f;
	if (show.id.empty()) { y += canvas.Para(tx, y, tw, 25.f, in->gamepad ? "Move with the left stick. A picks a mark or drops a pin." : "Click a mark for details. Click open land to drop a pin.", kDim) + 10.f; }
	else
	{
		y += canvas.Para(tx, y, tw, 34.f, show.name, kPaper, Face::Title) + 6.f;
		canvas.Text(tx, y, 23.f, Num(static_cast<int>(Dist2D(show.pos, g.stride.pos) / 100.f)) + " m away", kBronze, Align::Left, Face::Bold); y += 36.f;
		y += canvas.Para(tx, y, tw, 24.f, show.what, kDim) + 16.f;
		if (show.stop && show.id == mapPick) { const bool safe = g.SafeGround(); if (Button(10, tx, y, tw, 58.f, "Travel here", safe ? "" : "Find safe ground", false, !safe)) { if (g.Travel(show.id)) { Home(Page::None); wants.push_back({Want::Unpause, 0}); return; } } y += 70.f; }
		if (show.id == mapPick && show.id.rfind("quest:", 0) == 0) { const std::string q = show.id.substr(6); const bool on = g.prog.tracked == q; if (Button(11, tx, y, tw, 58.f, on ? "Stop tracking" : "Track", {}, on)) { g.prog.tracked = on ? std::string() : q; g.wantSave = true; } y += 70.f; }
		if (show.id == mapPick && show.id.rfind("pin:", 0) == 0) { if (Button(12, tx, y, tw, 58.f, "Remove this pin")) { const size_t i = static_cast<size_t>(std::atoi(show.id.c_str() + 4)); if (i < g.prog.pins.size()) { g.prog.pins.erase(g.prog.pins.begin() + static_cast<ptrdiff_t>(i)); g.wantSave = true; } mapPick.clear(); } }
	}
	if (Button(13, tx, 900.f, tw, 54.f, "Center on Ren")) { mapX = g.stride.pos.x / kM; mapY = g.stride.pos.y / kM; }
	if (Button(14, tx, 962.f, tw, 54.f, "Show everything")) { mapZoom = low; mapX = (south + north) * 0.5f; mapY = (west + east) * 0.5f; }
	canvas.Text(40.f, 1036.f, 21.f, in->gamepad ? "Left stick moves, triggers zoom, A picks" : "Drag to move, wheel to zoom", kPaper, Align::Left, Face::Body, true);
}
} // namespace ab
