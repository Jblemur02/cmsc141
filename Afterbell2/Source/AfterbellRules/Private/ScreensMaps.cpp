// The world map. It draws only what is in view.
#include "ab/Screens.h"
#include "ScreenInk.h"
#include "Sites.h"

namespace ab
{
namespace
{
std::string Num(int n) { return std::to_string(n); }
} // namespace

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

	// Roads that were brought back with an old map, in dashes.
	for (const Buried& b : g.buried)
	{
		if (!g.prog.buried.count(b.id)) { continue; }
		for (size_t i = 1; i < b.way.size(); i += 2)
		{
			const float x0 = sx(b.way[i - 1]), y0 = sy(b.way[i - 1]), x1 = sx(b.way[i]), y1 = sy(b.way[i]);
			if (inside((x0 + x1) * 0.5f, (y0 + y1) * 0.5f, 60.f)) { canvas.Line(x0, y0, x1, y1, std::max(1.6f, 3.f * mapZoom), kTeal.Dim(0.85f)); }
		}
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
		else if (t.kind == ThingKind::Berth && t.id != "return-ferry") { if (!g.quests.Asleep(t)) { put({t.id, t.name, "A way through the hill, propped and lit.", t.pos, false}, [&](float x, float y) { canvas.Disc(x, y, 9.f, kNight.Dim(0.85f)); canvas.Ring(x, y - 2.f, 6.f, 2.5f, kBronze, 180.f, 180.f); }); } }
		else if (t.kind == ThingKind::Berth) { put({t.id, t.name, "A boat to the Hanging Court. It departs when both guardians of this shore have paid.", t.pos, false}, [&](float x, float y) { canvas.Disc(x, y, 10.f, kNight.Dim(0.85f)); canvas.Ring(x, y - 3.f, 8.f, 2.5f, kBronze, 90.f, 180.f); canvas.Box(x - 1.f, y - 9.f, 2.f, 8.f, kBronze); }); }
		else if (t.kind == ThingKind::TrialStone) { const char* field = FieldNote(t.text); put({t.id, t.name, field ? std::string("Field trial. ") + field : t.text, t.pos, false}, [&](float x, float y) { canvas.Disc(x, y, 8.f, kNight.Dim(0.9f), 6); canvas.Ring(x, y, 8.f, 2.f, g.prog.trials.count(t.id) ? kTeal : kDim, 0.f, 360.f, 6); }); }
	}
	for (const Buried& b : g.buried) { if (!g.prog.buried.count(b.id) && g.book.Has(Ability::OldMaps) && g.Mapped(b)) { put({b.id, "A road that is not there", "Your old map shows a way from here. Stand on the spot and compare.", b.way[0], false}, [&](float x, float y) { canvas.Ring(x, y, 9.f, 2.5f, kTeal, clock * 40.f, 230.f); }); } }
	for (const Traffic::Haven& h : g.roads.havens) { const bool on = g.Hung(h); if (on || g.MapSeen(h.pos)) { put({h.id, on ? "A hanging light" : "A bare hook", on ? std::to_string(g.Guests(h)) + " of 3 people have found their way here." : "A light could hang here for those you help on the road.", h.pos, false}, [&](float x, float y) { canvas.Disc(x, y, 8.f, kNight.Dim(0.85f)); canvas.Ring(x, y, 7.f, 2.f, on ? kBronze : kDim); if (on) { canvas.Disc(x, y, 3.5f, kBronze); } }); } }
	for (const Stop& s : g.quests.stopDefs) { if (g.prog.stops.count(s.id)) { put({s.id, s.name, "A resident opened this stop.", s.pos, true}, [&](float x, float y) { canvas.Disc(x, y, 9.f, kTeal, 4); }); } }
	for (int i = 0; i < kBosses; ++i) { const Arena& a = g.world->arenas[i]; if (g.MapSeen(a.pos)) { const bool won = g.prog.Has(a.boss); put({GetBoss(a.boss).id, GetBoss(a.boss).name, won ? "Defeated. Rematches start at a shrine." : GetBoss(a.boss).title, a.pos, false}, [&](float x, float y) { canvas.Disc(x, y, 12.f, kNight.Dim(0.9f), 4); canvas.Ring(x, y, 12.f, 2.5f, won ? kDim : kRed, 0.f, 360.f, 4); if (!won) { canvas.Disc(x, y, 4.f, kRed, 4); } }); } }
	for (const QuestDef& d : g.quests.defs)
	{
		if (!g.quests.Active(d.id)) { continue; }
		const bool on = g.prog.tracked == d.id;
		for (const Vec3& p : g.quests.Markers(d.id)) { put({"quest:" + d.id, d.name, g.quests.Line(d.id), p, false}, [&](float x, float y) { canvas.Disc(x, y - 10.f, on ? 11.f : 8.f, on ? kBronze : kBronze.Dim(0.65f)); canvas.Line(x, y - 4.f, x, y + 5.f, 3.f, kBronze); }); }
	}
	for (size_t i = 0; i < g.hearsay.size(); ++i)
	{
		std::string name = g.hearsay[i].what;
		if (!name.empty() && name[0] >= 'a' && name[0] <= 'z') { name[0] = static_cast<char>(name[0] - 32); }
		put({"word:" + Num(static_cast<int>(i)), name, "Somebody on the road told you. They may have moved on.", g.hearsay[i].pos, false}, [&](float x, float y) { canvas.Disc(x, y, 10.f, kNight.Dim(0.85f)); canvas.Ring(x, y, 10.f, 2.f, kPaper); canvas.Text(x, y - 11.f, 19.f, "?", kPaper, Align::Centre, Face::Bold); });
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
