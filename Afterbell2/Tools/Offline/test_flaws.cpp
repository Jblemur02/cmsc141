// The known flaws, one by one: each check fails again when its repair is taken out.
#include "rig.h"
#include "type.h"
#include "ab/Cast.h"
#include "ab/Fx.h"
#include "ab/Screens.h"
#include "ab/Spar.h"
#include <cstring>
#include <set>
using namespace ab;

namespace
{
constexpr float kStep = 1.f / 60.f;
/** The running game with its figures. */
struct Stage : Rig
{
	Cast cast;
	Pad p;
	Stage() { g.NewGame(); g.SkipIntro(); g.view = {}; Run(0.3f); }
	void Step() { Tick(p); d.hero.hp = 100.f; cast.Tick(kStep, g); g.events.clear(); }
	void For(float s) { for (float t = 0.f; t < s; t += kStep) { Step(); } }
	void Place(float yaw = 0.f) { p = {}; Teleport(OnLand(300.f, 100.f), yaw); d.foes.clear(); g.lens.pitch = 0.f; }
	void Own(Weapon w)
	{
		for (int b = 0; b < kBosses; ++b) { if (TrophyOf(static_cast<Boss>(b)) == w) { g.prog.AwardBoss(static_cast<Boss>(b)); } }
		g.prog.Grant(w); g.atShrine = "here"; g.prog.ranged = Weapon::Count; CHECKM(g.Equip(2, w), "cannot equip %s", GetWeapon(w).name); g.atShrine.clear();
		for (int& n : g.prog.quiver.count) { n = 12; }
		g.prog.quiver.undone[static_cast<int>(w)] = 0; g.prog.quiver.lure = false;
	}
	void Ride()
	{
		p = {}; p.mount = true; Step(); p.mount = false; For(4.f);
		for (int i = 0; i < 400 && !g.steed.Near(g.stride.pos); ++i) { p.move = Norm(Flat(g.steed.pos - g.stride.pos)); Step(); }
		p.move = {}; p.mount = true; Step(); p.mount = false; For(1.2f);
	}
	const Body& Ren() const { return *cast.Find(Cast::kHeroKey); }
};

/** What can be seen of a bow in one frame, in the frame of the hand that holds it. */
struct Seen { bool bent = false; Vec3 top, low, nock; float string = 0.f; const Model* arrow = nullptr; };
Seen Look1(const Stage& s, Gear shaft)
{
	Seen o; const Body& b = s.Ren(); const Frame3 grip = b.anim.World(Joint::Grip);
	o.bent = b.bent;
	if (b.rein[0].p.size() == 2 && b.rein[1].p.size() == 2) { o.top = grip.Inv(b.rein[0].p[0]); o.low = grip.Inv(b.rein[1].p[0]); o.nock = grip.Inv(b.rein[0].p[1]); o.string = Dist(o.top, o.nock) + Dist(o.low, o.nock); }
	for (const Model& m : s.cast.models) { if (m.gear && m.mesh == static_cast<int>(shaft) && Dist(m.pos, b.pose.pos) < 320.f) { o.arrow = &m; } }
	return o;
}

/** 1. Every bow bends with its string and springs back. */
void Bows(bool saddle)
{
	int bows = 0; float least = 1e9f, offHand = 0.f, offShelf = 0.f, slack = 0.f, edge = 0.f, short_ = 1e9f; std::string stiff;
	Stage s; s.Place(saddle ? 90.f : 0.f);
	if (saddle) { s.Ride(); CHECK(s.g.stride.Riding()); }
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i); const Style st = GetRanged(w).style;
		const bool cross = st == Style::Crossbow;
		if (!cross && st != Style::Shortbow && st != Style::Bow && st != Style::Longbow && st != Style::Greatbow) { continue; }
		if (saddle && !GetRanged(w).mounted) { continue; }
		s.Own(w); s.p.ranged = !s.d.hero.drawn; s.Step(); s.p.ranged = false; s.For(0.7f);
		Vec3 top, low, rest; CHECK(BowTips(static_cast<Gear>(w), top, low, rest));
		s.p.guard = true; s.For(0.8f);
		if (!cross) { s.p.light = s.p.lightHeld = true; s.Step(); s.p.light = false; s.For(GetRanged(w).draw + 0.6f); }
		const Seen full = Look1(s, cross ? Gear::Bolt : Gear::Arrow);
		if (s.d.hero.act != Act::Aim) { s.p = {}; s.For(0.5f); continue; }
		++bows;
		if (std::getenv("AB_SAY")) { std::printf("    %-18s top %.1f %.1f -> %.1f %.1f, rest %.1f nock %.1f %.1f %.1f, string %.1f of %.1f\n", GetWeapon(w).name, top.x, top.y, full.top.x, full.top.y, rest.x, full.nock.x, full.nock.y, full.nock.z, full.string, 2.f * Dist(top, rest)); }
		// The ends of both limbs come back, and a string does not stretch.
		const float came = std::min(top.x - full.top.x, top.x - full.low.x), was = 2.f * Dist(top, rest);
		if (came < least) { least = came; stiff = GetWeapon(w).name; }
		CHECKM(full.bent && came > (cross ? 2.5f : 5.f), "%s: its ends move %.1f cm", GetWeapon(w).name, came);
		slack = std::max(slack, std::fabs(full.string / was - 1.f));
		if (!cross)
		{
			const Frame3 grip = s.Ren().anim.World(Joint::Grip), hand = s.Ren().anim.World(Joint::HandR);
			const Vec3 fingers = hand.Apply({-3.f, 0.f, -9.f}), nock = grip.Apply(full.nock);
			offHand = std::max(offHand, Dist(fingers, nock));
			CHECKM(full.arrow != nullptr, "%s: no arrow", GetWeapon(w).name);
			if (full.arrow)
			{
				// On the string behind, on the grip in front, and its head beyond the bow.
				const Vec3 way = Mat3::From(full.arrow->rot).x, tail = full.arrow->pos - way * 5.f, shelf = grip.Apply({3.f, 0.f, 1.8f}), off = shelf - tail;
				offShelf = std::max({offShelf, Dist(tail, nock), Len(off - way * Dot(off, way))});
				short_ = std::min(short_, 73.f - Dot(off, way) + 5.f);
			}
		}
		// The model in the hand follows: its farthest corners are where the string is tied.
		float gap = 1e9f; for (const MeshPart& m : s.cast.stave.parts) { for (const Vec3& v : m.pos) { gap = std::min(gap, Dist(v, full.top)); } }
		edge = std::max(edge, gap);
		if (cross) { s.p.light = true; s.Step(); s.p.light = false; } else { s.p.lightHeld = false; s.Step(); }
		for (int n = 0; n < 60 && s.d.hero.aim.sinceShot > 0.3f; ++n) { s.Step(); }
		float past = 0.f; int still = 0;
		for (int n = 0; n < 40; ++n) { s.Step(); const Seen o = Look1(s, Gear::Arrow); past = std::max(past, o.nock.x - rest.x); still = Dist(o.nock, rest) < 1.f && std::fabs(o.top.x - top.x) < 1.f ? still + 1 : 0; if (n == 2) { CHECKM(o.nock.x > full.nock.x + 8.f, "%s: the string is slow", GetWeapon(w).name); } }
		{ CHECKM(still > 8 || cross, "%s: it does not come to rest", GetWeapon(w).name); CHECKM(past > 0.5f || cross, "%s: it does not swing past its rest", GetWeapon(w).name); }
		s.p = {}; s.For(0.4f);
	}
	std::printf("  %s%d bows: the stiffest (%s) gives %.1f cm, strings keep their length to %.1f%%, %.1f cm from the fingers, arrows %.1f cm off string or grip and %.1f cm beyond it at least, limbs end %.1f cm from the string\n", saddle ? "in the saddle, " : "", bows, stiff.c_str(), least, slack * 100.f, offHand, offShelf, short_, edge);
	CHECK(bows >= (saddle ? 5 : 20) && slack < 0.03f && offHand < 2.f && offShelf < 1.5f && short_ > 0.f && edge < 3.5f);
}

/** 3. The name of a guardian never lies on him, and it can be read. */
void Names()
{
	TypeRuler ruler{AB_ROOT};
	int shown = 0, frames = 0, fights = 0; float least = 1e9f; std::string who;
	for (int b = 0; b < kBosses; ++b)
	{
		if (!GetBoss(static_cast<Boss>(b)).built) { continue; }
		Rig r; r.Lend(static_cast<Boss>(b)); Screens s; Prefs prefs; UiInput none; prefs.value[static_cast<int>(Opt::TextScale)] = b % 3 == 2 ? 1.4f : 1.f;
		const Arena a = r.world.arenas[b];
		r.Teleport(a.gate, DirYaw(a.pos - a.gate));
		r.g.prog.bells = (1u << kRegions) - 1u; if (static_cast<Boss>(b) == Boss::LastFerryman) { r.g.prog.bosses |= 1u << static_cast<int>(Boss::GateSculptor); r.g.prog.facts.insert("ledger-home"); }
		const auto Look = [&] { for (Note& n : r.said) { r.g.notes.push_back(std::move(n)); } r.said.clear(); s.Frame(kStep, r.g, prefs, none, b % 2 ? 16.f / 9.f : 21.f / 9.f, &ruler); };
		for (int i = 0; i < 900 && !r.g.duel.boss.Active(); ++i) { Pad p; p.move = Norm(Flat(a.pos - r.g.stride.pos)); r.Tick(p); Look(); }
		CHECKM(r.g.duel.boss.Active(), "%s does not wake", GetBoss(static_cast<Boss>(b)).name);
		if (!r.g.duel.boss.Active()) { continue; }
		++fights; int read = 0; float over = 0.f;
		for (int i = 0; i < 300; ++i)
		{
			r.g.duel.hero.hp = 100.f; r.Tick(); Look(); bool there = false;
			// The words themselves, wherever they were drawn, against the whole of him.
			for (const Canvas::Cmd& c : s.canvas.cmds)
			{
				if (c.kind != Canvas::Kind::Text || c.text != GetBoss(static_cast<Boss>(b)).name || c.size < 32.f * s.canvas.textScale || c.y > 800.f) { continue; }
				const float tw = ruler.Width(c.text, c.size, c.face), x0 = c.align == Align::Left ? c.x : (c.align == Align::Right ? c.x - tw : c.x - tw * 0.5f);
				const Fighter* f = r.g.duel.Find(r.g.duel.boss.fighter); float x = 0.f, y = 0.f, x1 = 0.f, y1 = 0.f;
				if (!f || !s.Project(r.g, f->pos, x, y) || !s.Project(r.g, f->pos + Vec3(0.f, 0.f, f->height), x1, y1)) { continue; }
				const float wide = (y - y1) * f->radius / f->height;
				over = std::max(over, std::min(std::min(x0 + tw, x + wide) - std::max(x0, x - wide), std::min(c.y + c.size, y) - std::max(c.y, y1)));
				there = there || c.ink.a > 0.5f; ++frames;
			}
			read += there;
		}
		shown += read > 60; if (static_cast<float>(read) < least) { least = static_cast<float>(read); who = GetBoss(static_cast<Boss>(b)).name; }
		CHECKM(over <= 0.f, "%s: his name lies %.0f units on him", GetBoss(static_cast<Boss>(b)).name, over);
	}
	std::printf("  %d fights begin, %d names stay a second or longer, the shortest (%s) %.1f s, never on the guardian\n", fights, shown, who.c_str(), least / 60.f);
	CHECK(fights >= 20 && shown == fights);
}

/** 4. Posts, signs and lantern stands between the camera and Ren. */
void Thin()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.Run(0.2f); r.g.view = {};
	int kinds = 0; std::string names;
	for (int i = 0; i < kPieces; ++i) { if (Slim(static_cast<Piece>(i))) { ++kinds; names += std::string(names.empty() ? "" : ", ") + GetPiece(static_cast<Piece>(i)).id; } }
	std::printf("  %d thin pieces: %s\n", kinds, names.c_str());
	CHECK(Slim(Piece::LanternPost) && Slim(Piece::Lamp) && !Slim(Piece::Wall) && !Slim(Piece::HouseLow) && !Slim(Piece::Statue));
	int placed = 0, tried = 0, pushed = 0, hid = 0, used = 0, back = 0; bool had[kPieces] = {};
	for (size_t i = 0; i < r.world.items.size(); ++i)
	{
		const Placement p = r.world.items[i];
		if (!Slim(p.piece) || p.layer != Layer::Always) { continue; }
		++placed;
		// Two of every kind, and then a few more.
		if (had[static_cast<int>(p.piece)] && placed % 90) { continue; }
		for (int k = 0; k < 8; ++k)
		{
			const float yaw = 45.f * static_cast<float>(k); Vec3 at = p.pos + YawDir(yaw) * 170.f;
			at.z = r.world.Ground(at + Vec3(0.f, 0.f, 80.f), 160.f);
			if (at.z < -1e8f || std::fabs(at.z - p.pos.z) > 60.f || !r.world.Free(at + Vec3(0.f, 0.f, 20.f), 40.f, 150.f)) { continue; }
			const Vec3 chest = at + Vec3(0.f, 0.f, 150.f), behind = chest - YawDir(yaw) * 440.f + Vec3(0.f, 0.f, 50.f);
			if (r.world.Reach(chest, behind, 24.f) < 1.f) { continue; }              // something else stands there as well
			r.Teleport(at, yaw); r.d.foes.clear();
			for (int n = 0; n < 50; ++n) { r.g.lens.yaw = yaw; r.g.lens.pitch = -6.f; r.d.foes.clear(); r.Tick(); }
			if (Dist2D(r.g.stride.pos, at) > 60.f) { continue; }
			had[static_cast<int>(p.piece)] = true; ++tried;
			pushed += r.g.lens.distance < 395.f;
			used += r.world.Sweep(chest - Vec3(0.f, 0.f, 15.f), behind - Vec3(0.f, 0.f, 15.f), 15.f, 30.f).hit;
			float show = 1.f; for (const Game::Veiled& v : r.g.thinned) { if (v.item == static_cast<int>(i)) { show = v.show; } }
			// Whatever is as high as his chest has to go. What ends below it hides nothing of him.
			if (GetPiece(p.piece).hi.z * p.scale.z > 200.f && GetPiece(p.piece).lo.z * p.scale.z < 100.f && show > 0.2f) { ++hid; std::printf("    %s %d from %.0f: %.2f shown\n", GetPiece(p.piece).id, static_cast<int>(i), yaw, show); }
			// Out of its way again, it comes back.
			for (int n = 0; n < 60; ++n) { r.g.lens.yaw = yaw + 90.f; r.d.foes.clear(); r.Tick(); }
			for (const Game::Veiled& v : r.g.thinned) { back += v.item == static_cast<int>(i); }
			break;
		}
	}
	std::printf("  %d thin things stand in the world. %d tried from behind: %d would have pushed the camera in, %d do, %d still hide him, %d do not come back\n", placed, tried, used, pushed, hid, back);
	CHECK(tried > 12 && used > 6 && pushed == 0 && hid == 0 && back <= tried / 4);
	{ // A wall still holds it.
		int walls = 0, held = 0;
		for (const Placement& p : r.world.items)
		{
			if (p.piece != Piece::Wall || p.layer != Layer::Always) { continue; }
			const KitMesh& k = GetPiece(p.piece); const Vec3 mid = p.pos + Mat3::From({0.f, p.yaw, 0.f}).Apply((k.lo + k.hi) * 0.5f), out = YawDir(p.yaw + (k.hi.x - k.lo.x > k.hi.y - k.lo.y ? 90.f : 0.f));
			++walls; held += r.world.Reach(mid + out * 120.f, mid - out * 200.f, 18.f) < 1.f; if (walls > 40) { break; }
		}
		CHECKM(walls > 5 && held == walls, "%d of %d walls hold the camera", held, walls);
	}
}

/** 5. Nothing that is put away glows. */
void Sleep()
{
	for (int i = 0; i < kMats; ++i) { const Mat m = static_cast<Mat>(i); CHECKM(GetMat(Asleep(m)).glow < 1.f && (GetMat(m).glow >= 1.f || Asleep(m) == m), "%s", GetMat(m).id); }
	Stage s; s.Place(90.f); s.Ride(); CHECK(s.g.stride.Riding());
	s.p.sprint = true; s.p.move = YawDir(90.f); s.For(2.f);
	int bright = 0, lit = 0; float most = 0.f;
	for (int i = 0; i < kWeapons; ++i)
	{
		const Weapon w = static_cast<Weapon>(i);
		float glow = 0.f; for (const MeshPart& m : GetGear(static_cast<Gear>(w)).parts) { glow = std::max(glow, GetMat(m.mat).glow); }
		lit += glow >= 1.f; most = std::max(most, glow);
	}
	const Body& b = s.Ren();
	CHECKM(b.asleep && !b.pose.armed, "asleep %d", b.asleep);
	// The stretch that lay over her croup, measured from the saddle.
	Vec3 from, to; b.anim.Blade(from, to);
	const Body* horse = s.cast.Find(Cast::kSteedKey);
	if (horse) { const Vec3 d = to - horse->pose.pos; std::printf("  the sword ends %.0f cm behind and %.0f cm above her hooves while she gallops\n", -Dot(d, YawDir(horse->pose.yaw)), d.z); }
	for (const Model& m : s.cast.models) { bright += m.gear && m.asleep == false && Dist(m.pos, b.pose.pos) < 250.f; }
	std::printf("  %d weapons glow, the brightest %.0f. On horseback %d of them still do\n", lit, most, bright);
	s.p = {}; s.p.light = true; s.Step(); s.p.light = false; s.For(0.1f);
	CHECKM(!s.Ren().asleep, "it wakes when he draws it in the saddle");
	CHECK(bright == 0);
}

/** 7. From how far each piece is drawn. */
void Far()
{
	World w; w.Build();
	int without = 0, never = 0; std::vector<std::pair<float, float>> was(kPieces), is(kPieces); long tris[kPieces] = {};
	for (int i = 0; i < kPieces; ++i)
	{
		const Piece p = static_cast<Piece>(i); const KitMesh& k = GetPiece(p); const float size = Len(k.hi - k.lo);
		float a = 0.f, b = 0.f; DrawReach(p, a, b); is[static_cast<size_t>(i)] = {a, b};
		const float glows = k.glows.empty() ? 1.f : 2.f;
		was[static_cast<size_t>(i)] = size < 500.f && p < Piece::WeedTuft ? std::pair<float, float>(size * 120.f * glows, std::max(size * 150.f, 9000.f) * glows) : std::pair<float, float>(0.f, 0.f);
		for (const MeshPart& m : k.parts) { tris[i] += static_cast<long>(m.idx.size() / 3); }
		if (k.parts.empty()) { continue; }
		if (b <= 0.f) { ++without; never += p != Piece::Karst; continue; }
		// So few lines of 1080 high where it goes that nobody sees it go, and nothing with a body goes nearer than it used to.
		const float px = (k.hi.z - k.lo.z) / b * 898.f;
		CHECKM(a > 0.f && a < b && b >= 9000.f * 0.99f && px < 10.f && (was[static_cast<size_t>(i)].second <= 0.f || k.solids.empty() || b >= was[static_cast<size_t>(i)].second * 0.99f), "%s: %.0f cm large, gone at %.0f m, %.1f pixels", k.id, size, b / kM, px);
	}
	CHECKM(without <= 1 && never == 0, "%d pieces have no distance", without);
	int spots = 0; double before = 0., after = 0., triB = 0., triA = 0., small = 0.;
	std::set<std::pair<int, int>> tiles; for (const Placement& p : w.items) { tiles.insert({static_cast<int>(std::floor(p.pos.x / kTile)), static_cast<int>(std::floor(p.pos.y / kTile))}); }
	for (const std::vector<Vec3>& line : w.roads)
	{
		for (size_t i = 0; i < line.size(); i += 12)
		{
			const Vec3 eye = OnLand(line[i].x / kM, line[i].y / kM, 2.f); ++spots;
			for (const Placement& p : w.items)
			{
				const size_t n = static_cast<size_t>(p.piece); const float d = Dist(eye, p.pos); if (d > 2.f * kTile) { continue; }
				const bool b = was[n].second <= 0.f || d < was[n].second, a = is[n].second <= 0.f || d < is[n].second * std::max(1.f, std::max(p.scale.x, p.scale.z));
				before += b; after += a; triB += b ? static_cast<double>(tris[n]) : 0.; triA += a ? static_cast<double>(tris[n]) : 0.; small += b && !a;
			}
		}
	}
	const double k = 1. / std::max(1, spots);
	std::printf("  %zu instances on %zu tiles of %.0f m, %.0f a tile. Within two tiles of %d places on the roads: %.0f instances and %.2f million triangles before, %.0f and %.2f after\n", w.items.size(), tiles.size(), kTile / kM, static_cast<double>(w.items.size()) / static_cast<double>(tiles.size()), spots, before * k, triB * k * 1e-6, after * k, triA * k * 1e-6);
	CHECK(after < before);
}

/** A watchman on the roof above Ren sees him. He waits a little, and then he comes down instead of pacing up there until one of them goes away. */
void Roof()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; r.Run(0.2f);
	r.Teleport(OnLand(-20.8f, 91.9f), 180.f); r.Run(0.3f); r.d.ClearFoes();
	const Vec3 up{-2050.f, 9080.f, r.world.Ground({-2050.f, 9080.f, 1100.f}, 400.f)};
	const int id = r.d.AddFoe(Foe::Watchman, up, 90.f, 1); r.d.Find(id)->aware = true;
	float down = -1.f, most = 0.f; Vec3 last = up;
	for (float t = 0.f; t < 8.f; t += kStep)
	{
		Pad p; r.g.duel.hero.hp = 100.f; r.Tick(p); const Fighter* f = r.d.Find(id); if (!f) { break; }
		most = std::max(most, Dist(f->pos, last)); last = f->pos;
		if (down < 0.f && std::fabs(f->pos.z - r.g.stride.pos.z) < 120.f) { down = t; }
	}
	std::printf("  a watchman %.1f m above him is down after %.1f s, by %.0f cm a frame at most\n", (up.z - r.g.stride.pos.z) / kM, down, most);
	CHECK(up.z > r.g.stride.pos.z + 300.f && down > 2.f && down < 6.f && most < 40.f);
}
/** Neither the rain nor the night leaves a whole town on the far shore with one sentence between them. */
void Towns()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.g.view = {}; r.Run(0.2f);
	QuestLog& q = r.g.quests;
	for (int k = kShoreRegions; k < kRegions; ++k)
	{
		struct Air { const char* name; float hour, rain; };
		for (const Air& a : {Air{"a dry noon", 12.f, 0.f}, Air{"rain at noon", 12.f, 1.f}, Air{"a dry dusk", 19.f, 0.f}, Air{"a dry night", 23.f, 0.f}, Air{"rain at night", 23.f, 1.f}})
		{
			int folk = 0; std::set<std::string> lines;
			for (const Thing& t : r.world.things)
			{
				if (t.kind != ThingKind::Resident || t.region != static_cast<Region>(k) || t.camp >= 0 || t.look >= 20 || t.id.find("-folk-") == std::string::npos || folk >= 8) { continue; }
				++folk; q.hour = a.hour; q.rain = a.rain;
				lines.insert(q.Speech(t));
			}
			if (std::getenv("AB_SAY")) { std::printf("  %s, %s: %d people, %zu sentences\n", GetRegion(static_cast<Region>(k)).name, a.name, folk, lines.size()); }
			CHECKM(folk >= 6 && lines.size() >= 3, "%s, %s: %d people, %zu sentences", GetRegion(static_cast<Region>(k)).name, a.name, folk, lines.size());
		}
	}
}
/** 9. The sparring goes on when a foe falls off the roof. */
void Partner()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.Run(0.3f);
	Spar s; s.foes = {Foe::Watchman, Foe::Halberdier};
	const Vec3 roof = r.g.stride.pos; int fell = 0; float since = 0.f, longest = 0.f; int asked = 0;
	for (float t = 0.f; t < 150.f; t += kStep)
	{
		Pad p; s.Before(r.g, p, kStep); r.g.events.clear(); r.Tick(p); s.After(r.g);
		if (r.g.TimeScale() <= 0.f) { continue; }
		since = s.Asked() != asked ? 0.f : since + kStep; asked = s.Asked(); longest = std::max(longest, since);
		// Every half minute somebody is thrown over an edge that is not there.
		if (static_cast<int>(t / 30.f) > fell) { for (Fighter& f : r.d.foes) { if (f.Alive() && f.encounter == -30) { ++fell; if (fell % 2) { f.pos.z -= 900.f; } else { f.pos += Vec3(3000.f, 0.f, 0.f); } break; } } }
	}
	std::printf("  %s\n  the sparring began %.0f m from the first roof. %d foes fell or strayed, %d were fetched, the longest pause took %.1f s\n", s.Report().c_str(), Dist(roof, r.g.stride.pos) / kM, fell, s.fetched, longest);
	CHECK(fell >= 3 && s.fetched >= fell && longest < 14.f && s.Asked() > 20 && Dist(roof, r.g.stride.pos) > 500.f);
}
} // namespace

// parts: bows saddle names thin sleep far partner roof towns
int main(int n, char** v)
{
	const std::string part = n > 1 ? v[1] : "";
	const auto On = [&](const char* name) { if (part.empty() || part == name) { std::printf("%s\n", name); return true; } return false; };
	if (On("bows")) { Bows(false); }
	if (On("saddle")) { Bows(true); }
	if (On("names")) { Names(); }
	if (On("thin")) { Thin(); }
	if (On("sleep")) { Sleep(); }
	if (On("far")) { Far(); }
	if (On("partner")) { Partner(); }
	if (On("roof")) { Roof(); }
	if (On("towns")) { Towns(); }
	return Done("flaws");
}
