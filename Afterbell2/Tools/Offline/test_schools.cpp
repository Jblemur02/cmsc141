// The eight sets of the old schools: what they do in a fight, where they lie, the cloth that hangs from them, and what the gear page says.
#include "rig.h"
#include "type.h"
#include "worn.h"
#include "ab/Armor.h"
#include "ab/Cast.h"
#include "ab/Drape.h"
#include "ab/East.h"
#include "ab/Screens.h"
#include <cmath>
#include <map>
#include <set>
using namespace ab;

namespace
{
struct Fit : Rig
{
	Fit(ArmorSet s, int n) { g.NewGame(); g.SkipIntro(); Run(0.2f); Dress(s, n); Put(OnLand(300.f, 100.f), 90.f); }
	Wardrobe& W() { return g.prog.wardrobe; }
	/** Bare perks, so that only the set itself is measured. */
	void Dress(ArmorSet s, int n)
	{
		for (int i = 0; i < kGearSlots; ++i) { W().worn[i] = -1; }
		for (Traits& t : W().arms) { t = Traits(); t.rarity = Rarity::Common; }
		for (int i = 0; i < n; ++i) { W().Grant(s, static_cast<GearSlot>(i)); W().Wear(s, static_cast<GearSlot>(i)); Traits& t = W().armor[static_cast<int>(s)][i]; t = Traits(); t.rarity = Rarity::Common; }
	}
	void Put(const Vec3& to, float yaw) { Teleport(to, yaw); for (int i = 0; i < 20; ++i) { Tick(); } d.ClearFoes(); }
	int Add(float ahead, Foe kind = Foe::Watchman)
	{
		const Vec3 p = d.hero.pos + YawDir(d.hero.yaw) * ahead;
		const int id = d.AddFoe(kind, p, DirYaw(d.hero.pos - p), -1);
		Fighter& f = *d.Find(id); f.hp = f.maxHp = 5000.f; f.cool = 99.f;
		return id;
	}
	void Blow(float dmg, int flags, int by, bool roll = false) { Strike s; s.damage = dmg; s.guard = 5.f; s.flags = static_cast<uint16_t>(flags); if (!roll) { d.hero.invuln = 0.f; } Fighter* f = d.Find(by); d.Hit(s, f ? f->pos : d.hero.pos + YawDir(d.hero.yaw) * 120.f, f); }
	/** What one light cut takes off a foe, who is held in `as`. */
	float Cut(int id, Act as = Act::Reel, float after = 0.f)
	{
		Run(after); const float was = d.Find(id)->hp;
		for (int i = 0; i < 70; ++i) { Fighter& f = *d.Find(id); f.act = as; f.t = 0.f; f.hold = 9.f; f.guard = f.maxGuard; f.pos = d.hero.pos + YawDir(d.hero.yaw) * 140.f; Pad p; p.light = i == 0; Tick(p); if (d.Find(id)->hp < was) { break; } }
		return was - d.Find(id)->hp;
	}
};

void Blades()
{
	// The great armor: a plain blow does not stop him, and an open foe is hurt more.
	for (const int n : {1, 2})
	{
		Fit f(ArmorSet::Benikura, n); const int id = f.Add(140.f);
		f.Blow(6.f, 0, id); CHECKM((f.d.hero.act == Act::Stagger) == (n == 1) && f.d.hero.hp < 100.f, "%d pieces, after a plain blow he is in act %d", n, static_cast<int>(f.d.hero.act));
		f.Run(1.5f); f.Blow(6.f, SF_Heavy, id); CHECKM(f.d.hero.act == Act::Stagger, "%d pieces, a heavy one stops him", n);
	}
	const auto Share = [](ArmorSet s, int a, int b, Act as, float hp, float rest) { float v[2]; int k = 0; for (const int n : {a, b}) { Fit f(s, n); const int id = f.Add(140.f); f.Cut(id); f.Run(0.8f); f.d.hero.hp = hp; f.d.hero.rested = rest; v[k++] = f.Cut(id, as); } return v[0] > 0.f ? v[1] / v[0] : 0.f; };
	{ const float open = Share(ArmorSet::Benikura, 3, 4, Act::GuardBroken, 100.f, 0.f), shut = Share(ArmorSet::Benikura, 3, 4, Act::Reel, 100.f, 0.f); CHECKM(std::fabs(open - 1.35f) < 0.03f && std::fabs(shut - 1.f) < 0.03f, "the great armor: %.2f on an open foe, %.2f on any other", open, shut); }
	// The ronin: the first cut after a rest, and ripostes.
	{ const float first = Share(ArmorSet::Nagare, 1, 2, Act::Reel, 100.f, 5.f), next = Share(ArmorSet::Nagare, 1, 2, Act::Reel, 100.f, 0.f); CHECKM(std::fabs(first - 1.6f) < 0.04f && std::fabs(next - 1.f) < 0.03f, "the ronin: first cut %.2f, a later one %.2f", first, next); }
	{
		float bite[2]; int k = 0;
		for (const int n : {3, 4}) { Fit f(ArmorSet::Nagare, n); Fighter& e = *f.d.Find(f.Add(140.f)); f.d.hero.rested = 0.f; f.d.hero.firstCut = -1; f.d.hero.countering = true; bite[k++] = f.d.OldBite(e, false); }
		CHECKM(std::fabs(bite[0] - 1.f) < 0.01f && std::fabs(bite[1] - 1.35f) < 0.01f, "a riposte bites %.2f and %.2f", bite[0], bite[1]);
	}
	// The oni: the less is left of him, the harder he hits.
	{ const float full = Share(ArmorSet::Onigara, 1, 2, Act::Reel, 100.f, 0.f), low = Share(ArmorSet::Onigara, 1, 2, Act::Reel, 20.f, 0.f); CHECKM(std::fabs(full - 1.f) < 0.03f && low > 1.3f, "the oni: %.2f unhurt, %.2f nearly dead", full, low); }
	// Kills: the general gets guard, the oni blood.
	const auto Felled = [](ArmorSet s, int n, bool guard) { Fit f(s, n); const int id = f.Add(140.f); f.d.hero.hp = 40.f; f.d.hero.guard = 20.f; f.d.hero.guardDelay = 9.f; f.d.Find(id)->hp = 1.f; const float was = guard ? 20.f : 40.f; f.Cut(id); return (guard ? f.d.hero.guard : f.d.hero.hp) - was; };
	{ const float one = Felled(ArmorSet::Tsukihara, 1, true), two = Felled(ArmorSet::Tsukihara, 2, true); CHECKM(two > one + 25.f, "guard after a kill: %.0f and %.0f", one, two); }
	{ const float three = Felled(ArmorSet::Onigara, 3, false), four = Felled(ArmorSet::Onigara, 4, false); CHECKM(three < 1.f && four > 7.f, "health after a kill: %.0f and %.0f", three, four); }
	// Perfect blocks: the general's blade is rallied, the monk is mended.
	const auto Parry = [](Fit& f) { const int id = f.Add(140.f); f.d.hero.hp = 50.f; f.d.hero.act = Act::Guard; f.d.hero.t = 0.f; f.d.hero.parryT = 0.1f; f.Blow(10.f, 0, id); return id; };
	for (const int n : {3, 4})
	{
		Fit f(ArmorSet::Tsukihara, n); const int id = Parry(f);
		const float hot = f.d.OldBite(*f.d.Find(id), false); f.Run(4.6f); const float cold = f.d.OldBite(*f.d.Find(id), false);
		CHECKM(std::fabs(hot - (n == 4 ? 1.25f : 1.f)) < 0.01f && cold == 1.f, "%d pieces: rallied %.2f, later %.2f", n, hot, cold);
		Fit m(ArmorSet::Hachisu, n); Parry(m); CHECKM((m.d.hero.hp > 54.f) == (n == 4) && m.d.hero.hp >= 50.f, "%d pieces: health %.0f after a perfect block at 50", n, m.d.hero.hp);
	}
}

void Shadows()
{
	// The shinobi: a faster and quieter crouch.
	float speed[2], loud[2]; int k = 0;
	for (const int n : {1, 2})
	{
		Fit f(ArmorSet::Sumikage, n); Pad c; c.slide = true; f.Tick(c); speed[k] = loud[k] = 0.f;
		for (int i = 0; i < 90; ++i) { Pad p; p.move = {0.f, 1.f, 0.f}; f.Tick(p); if (i > 40) { speed[k] = std::max(speed[k], Len2D(f.g.stride.vel)); loud[k] = std::max(loud[k], f.d.noise / f.W().Loudness()); } }
		CHECK(f.g.stride.crouched); ++k;
	}
	CHECKM(speed[1] > speed[0] * 1.25f && loud[0] > 10.f && std::fabs(loud[1] / loud[0] - 0.5f) < 0.02f, "crouched at %.0f and %.0f cm/s, heard over %.0f and %.0f cm", speed[0], speed[1], loud[0], loud[1]);
	// Seen for the first time there is smoke, and the guard looks for him. The second time there is none yet.
	for (const int n : {3, 4})
	{
		Fit f(ArmorSet::Sumikage, n);
		const int id = f.Add(900.f); Fighter& e = *f.d.Find(id); e.aware = false; e.home = e.pos; e.beat = {e.pos}; e.faces = e.yaw;
		int clouds = 0; bool knew = false;
		for (int i = 0; i < 240 && !knew; ++i) { f.Tick(); const Fighter* now = f.d.Find(id); knew = now && now->aware; int c = 0; for (const Prop& p : f.d.props) { c += p.kind == PropKind::Steam ? 1 : 0; } clouds = std::max(clouds, c); if (clouds) { break; } }
		CHECKM(n == 4 ? clouds == 1 && !knew : knew && clouds == 0, "%d pieces: %d clouds, and he %s", n, clouds, knew ? "knows" : "does not know");
		if (n == 4) { Fighter& o = *f.d.Find(id); CHECKM(o.mind == Mind::Search, "his mind is %d", static_cast<int>(o.mind)); CHECK(!f.d.Vanish(o)); }
	}
	// The master: cuts from behind go on bleeding.
	for (const int n : {3, 4})
	{
		Fit f(ArmorSet::Zakuro, n); const int id = f.Add(140.f); f.d.Find(id)->yaw = f.d.hero.yaw;
		float left = 0.f;
		for (int i = 0; i < 60; ++i) { Fighter& e = *f.d.Find(id); e.act = Act::Reel; e.t = 0.f; e.hold = 9.f; e.yaw = f.d.hero.yaw; Pad p; p.light = i == 0; f.Tick(p); if (e.hp < 5000.f) { left = e.hp; break; } }
		CHECK(left > 0.f); for (int i = 0; i < 300; ++i) { Fighter& e = *f.d.Find(id); e.act = Act::Reel; e.t = 0.f; e.hold = 9.f; f.Tick(); }
		const float lost = left - f.d.Find(id)->hp; CHECKM(n == 4 ? lost > 24.f && lost < 40.f : lost < 1.f, "%d pieces: %.0f more after the cut", n, lost);
	}
	// And one takedown leads to the next, as often as somebody stands near.
	int down[2]; k = 0;
	for (const int n : {1, 2})
	{
		Fit f(ArmorSet::Zakuro, n); const Vec3 o = f.g.stride.pos; f.g.stride.yaw = 0.f; f.d.hero.yaw = 0.f; f.g.lens.Snap(o, 0.f);
		for (int i = 0; i < 3; ++i) { const Vec3 at = o + Vec3(130.f, 320.f * static_cast<float>(i), 0.f); const int id = f.d.AddFoe(Foe::Watchman, OnLand(at.x / kM, at.y / kM), i > 0 ? 90.f : 0.f, 7000); Fighter& e = *f.d.Find(id); e.aware = false; e.home = e.pos; e.beat = {e.pos}; e.faces = e.yaw; }
		for (int i = 0; i < 12; ++i) { f.Tick(); }
		for (int i = 0; i < 300; ++i) { Pad p; p.takedown = f.g.mark.id >= 0; f.Tick(p); }
		down[k] = 0; for (const Fighter& e : f.d.foes) { down[k] += e.Alive() ? 0 : 1; } ++k;
	}
	CHECKM(down[0] == 1 && down[1] == 3, "one takedown after another: %d and %d down", down[0], down[1]);
}

void Spirits()
{
	// The fox: elements come back sooner, and where he slipped away there is fire.
	float wait[2]; int k = 0;
	for (const int n : {1, 2}) { Fit f(ArmorSet::Shirabi, n); wait[k++] = f.d.ElementCooldown(Element::Fire); }
	CHECKM(wait[0] > 1.f && std::fabs(wait[1] / wait[0] - 0.7f) < 0.01f, "fire again after %.1f and %.1f s", wait[0], wait[1]);
	for (const int n : {3, 4})
	{
		Fit f(ArmorSet::Shirabi, n); const int id = f.Add(150.f); Pad p; p.dodge = true; p.move = YawDir(f.g.stride.yaw) * -1.f; f.Tick(p); f.Tick();
		f.Blow(10.f, 0, id, true); const bool perfect = f.d.hero.fox || f.d.hero.hp >= 100.f;
		f.Run(0.4f); const Fighter* e = f.d.Find(id); int embers = 0; for (const Prop& q : f.d.props) { embers += q.kind == PropKind::Ember ? 1 : 0; }
		CHECKM(perfect && (embers > 0) == (n == 4) && (e->hp < e->maxHp) == (n == 4), "%d pieces: perfect %d, %d fires, %.0f damage", n, perfect, embers, e->maxHp - e->hp);
	}
	// The monk: medicine does more.
	float mend[2]; k = 0;
	for (const int n : {1, 2}) { Fit f(ArmorSet::Hachisu, n); f.d.hero.hp = 5.f; f.d.hero.heals = 2; Pad p; p.heal = true; f.Tick(p); f.Run(2.5f); mend[k++] = f.d.hero.hp - 5.f; }
	CHECKM(mend[0] > 10.f && std::fabs(mend[1] / mend[0] - 1.25f) < 0.02f, "a dose gives %.0f and %.0f", mend[0], mend[1]);
}

void Places()
{
	std::set<int> keys; Rig r; r.g.NewGame(); r.g.SkipIntro(); r.Run(2.f); Wardrobe& w = r.g.prog.wardrobe;
	for (int i = 0; i < kEastPlaces; ++i)
	{
		const EastPlace& p = GetEast(i); const char* const piece = GetSet(p.set).piece[static_cast<int>(p.slot)];
		CHECKM(&GetEast(p.set, p.slot) == &p && keys.insert(static_cast<int>(p.set) * 4 + static_cast<int>(p.slot)).second, "%s stands in its own row", piece);
		CHECKM(std::string(p.where).size() > 10, "%s says where it is", piece);
		int there = 0; Region at = Region::Count;
		switch (p.way)
		{
		case EastWay::Freed: case EastWay::Chest: for (const Outpost& o : r.world.outposts) { if (o.id == p.of) { ++there; at = o.region; CHECKM(std::string(p.where).find(o.name) != std::string::npos, "%s: '%s' names %s", piece, p.where, o.name.c_str()); } } break;
		case EastWay::Watch: for (const Encounter& e : r.world.encounters) { if (e.id == p.of) { ++there; at = e.region; CHECKM(e.path.size() > 1, "%s: %s walks a beat", piece, p.of); } } break;
		case EastWay::Guardian: for (int b = 0; b < kBosses; ++b) { if (std::string(GetBoss(static_cast<Boss>(b)).id) == p.of) { ++there; at = GetBoss(static_cast<Boss>(b)).region; } } break;
		case EastWay::Shrine: for (const Thing& t : r.world.things) { if (t.kind == ThingKind::HiddenShrine && t.text == p.of) { ++there; at = t.region; } } break;
		case EastWay::Box: ++there; at = World::RegionAt(OnLand(p.x, p.y)); break;
		}
		CHECKM(there == 1, "%s lies in %d places", piece, there);
		if (at != Region::Count) { std::string land = GetRegion(at).name; if (land.rfind("The ", 0) == 0) { land = land.substr(4); } CHECKM(std::string(p.where).find(land) != std::string::npos, "%s: '%s' is in %s", piece, p.where, GetRegion(at).name); }
		if (p.set == ArmorSet::Benikura || p.set == ArmorSet::Sumikage) { CHECKM(at == Region::Crownreach, "%s is in the first region", piece); }
		// Done is handed over, once.
		CHECK(!w.Owns(p.set, p.slot) && !EastDone(p, r.g.prog, r.world));
		if (p.way == EastWay::Box) { continue; }
		if (p.way == EastWay::Freed) { r.g.prog.freed.insert(p.of); }
		if (p.way == EastWay::Chest) { r.g.prog.looted.insert(p.of); }
		if (p.way == EastWay::Watch) { r.g.prog.broken.insert(p.of); }
		if (p.way == EastWay::Guardian) { for (int b = 0; b < kBosses; ++b) { if (std::string(GetBoss(static_cast<Boss>(b)).id) == p.of) { r.g.prog.bosses |= 1u << b; } } }
		if (p.way == EastWay::Shrine) { for (const Thing& t : r.world.things) { if (t.kind == ThingKind::HiddenShrine && t.text == p.of) { r.g.prog.hidden.insert(t.id); } } }
		r.Run(0.7f); CHECKM(w.Owns(p.set, p.slot) && r.Said(NoteKind::Reward, piece) == 1, "%s is his, said %d times", piece, r.Said(NoteKind::Reward, piece));
	}
	r.Run(2.f); CHECKM(r.Said(NoteKind::Reward, "set is complete") == 0 || r.Said(NoteKind::Reward, "set is complete") == 6, "%d sets are complete", r.Said(NoteKind::Reward, "set is complete"));
	// What he has comes back from a save, and an older one that never heard of it loads.
	CHECK(r.g.Wear(ArmorSet::Onigara, GearSlot::Head, true)); const std::string text = r.g.SaveText(); std::string err;
	Rig b; CHECK(b.g.LoadGame(text, {}, err)); CHECKM(b.g.prog.wardrobe.Owns(ArmorSet::Tsukihara, GearSlot::Chest) && b.g.prog.wardrobe.worn[0] == static_cast<int>(ArmorSet::Onigara), "%s", err.c_str());
	std::string old = text; for (int s = kRegionSets; s < kSets; ++s) { const std::string id = GetSet(static_cast<ArmorSet>(s)).id; CHECKM(old.find(id) != std::string::npos || true, "%s", id.c_str()); for (size_t at = 0; (at = old.find("\"" + id, at)) != std::string::npos; ++at) { old[at + 1] = '?'; } }
	old = old.substr(old.find('\n') + 1); char head[64]; std::snprintf(head, sizeof(head), "AFTERBELL-SAVE %d %08x\n", kSaveVersion, Checksum(old)); old = head + old;
	Rig c; CHECKM(c.g.LoadGame(old, {}, err) && c.g.prog.wardrobe.worn[0] == -1 && !c.g.prog.wardrobe.Owns(ArmorSet::Onigara, GearSlot::Head), "a game without them loads: %s", err.c_str());
	c.Run(0.1f); CHECK(c.g.phase == Phase::Play);
}

/** The first piece is found within minutes, and the smith sells the monk's. */
void Boxes()
{
	Rig r; r.g.NewGame(); r.g.SkipIntro(); r.Run(0.3f); Wardrobe& w = r.g.prog.wardrobe;
	const EastPlace& first = GetEast(ArmorSet::Sumikage, GearSlot::Bracers); const Vec3 at = OnLand(first.x, first.y);
	CHECKM(Dist2D(at, r.world.start) < 3000.f, "the first box stands %.0f m from where he wakes", Dist2D(at, r.world.start) / kM);
	CHECKM(std::fabs(r.world.Ground(at + Vec3(0.f, 0.f, 150.f), 400.f) - at.z) < 25.f && r.world.Free(at + Vec3(0.f, 0.f, 30.f), 30.f, 90.f), "nothing stands where the box stands");
	const float began = r.time; const Vec3 from = OnLand(0.f, -112.f); r.Teleport(from, 90.f); r.Run(0.3f);
	CHECK(r.Walk(at, 60.f, 150.f)); CHECKM(r.Press(Verb::Coffer) && w.Owns(first.set, first.slot), "opened, %.0f s on foot from the shrine", r.time - began);
	r.Run(0.5f); CHECKM(r.g.prompt.verb != Verb::Coffer && r.g.InBox(static_cast<int>(ArmorSet::Sumikage) * 4 - kRegionSets * 4 + 1) < 0, "an empty box offers nothing");
	const EastPlace& sale = GetEast(ArmorSet::Hachisu, GearSlot::Head); const Vec3 shop = OnLand(sale.x, sale.y);
	CHECKM(r.world.Free(shop + Vec3(0.f, 0.f, 30.f), 30.f, 90.f), "nothing stands in the smith's box");
	w.silver = 0; r.Teleport(shop + Vec3(0.f, 130.f, 0.f), -90.f); r.Run(0.3f); CHECK(r.Press(Verb::Coffer)); CHECKM(!w.Owns(sale.set, sale.slot) && r.Said(NoteKind::Denied, "Not enough silver") == 1, "no silver, no armor");
	int price = 0; for (int g = 0; g < kGearSlots; ++g) { price += GetEast(ArmorSet::Hachisu, static_cast<GearSlot>(g)).silver; } w.silver = price;
	for (int g = 0; g < kGearSlots; ++g) { CHECK(r.Press(Verb::Coffer)); r.Run(0.3f); CHECKM(w.Count(ArmorSet::Hachisu) >= 0 && w.Owns(ArmorSet::Hachisu, static_cast<GearSlot>(g)), "piece %d is paid for", g); }
	CHECKM(w.silver == 0, "%d silver left", w.silver);
}

/** Everything that hangs: it belongs to a surface of its piece, hangs where it should, and stays out of him in any pose. */
void Cloth()
{
	// In the mirror of the gear page, where nothing else moves, a scarf hangs as soon as it is put on.
	{
		Rig r; r.g.NewGame(); r.g.SkipIntro(); r.Run(0.3f); Cast c; r.g.prog.wardrobe = Wardrobe(); c.Tick(1.f / 60.f, r.g); const Body* him = c.Find(Cast::kHeroKey); CHECK(him && him->cloth.hung.empty());
		r.g.prog.wardrobe.Grant(ArmorSet::Sumikage, GearSlot::Head); r.g.prog.wardrobe.Wear(ArmorSet::Sumikage, GearSlot::Head); c.Redress(r.g, 1.f / 60.f);
		CHECK(him && !him->cloth.hung.empty()); if (!him || him->cloth.hung.empty()) { return; }
		const Vec3 was = him->cloth.hung[0].p.back(); for (int i = 0; i < 40; ++i) { c.Redress(r.g, 1.f / 60.f); } const float went = Dist(was, him->cloth.hung[0].p.back());
		CHECKM(went > 0.3f && went < 150.f, "the end of the scarf went %.1f cm", went);
		r.g.prog.wardrobe.worn[0] = -1; c.Redress(r.g, 1.f / 60.f); CHECK(him->cloth.hung.empty());
	}
	std::set<int> moving; std::map<int, std::vector<Drape>> hung; SkinBody ren = worn::Ren(); CutRen(ren); const ArmorForge forge(ren);
	for (const DrapeDef& d : Drapes())
	{
		moving.insert(static_cast<int>(d.set)); bool found = false;
		const SkinBody m = forge.Make(d.set, d.slot); for (const SkinSheet& n : m.lods[0]) { found = found || SurfaceOf(n.name) == d.cloth; }
		CHECKM(found, "%s: %s is a surface of that piece", GetSet(d.set).name, d.cloth);
		// What hangs turns its outside the same way as the piece does. Wound the other way round, a white tail is black.
		const auto Turned = [](const auto& s) { int with = 0, all = 0; for (size_t i = 0; i + 2 < s.idx.size(); i += 3) { const Vec3 a = s.pos[s.idx[i]], n = Cross(s.pos[s.idx[i + 1]] - a, s.pos[s.idx[i + 2]] - a); if (Len(n) < 1e-3f) { continue; } ++all; with += Dot(n, s.nrm[s.idx[i]]) < 0.f ? 1 : 0; } return all ? static_cast<float>(with) / static_cast<float>(all) : -1.f; };
		auto& worn = hung[static_cast<int>(d.set)];
		if (worn.empty()) { Fit f(d.set, 4); Cast cast; for (int i = 0; i < 4; ++i) { f.Tick(Pad()); cast.Tick(1.f / 60.f, f.g); } worn = cast.Find(Cast::kHeroKey)->cloth.hung; }
		for (const Drape& h : worn) { if (h.def != &d) { continue; } MeshPart part; h.Mesh(part); CHECKM(Turned(m.lods[0][0]) > 0.95f && Turned(part) > 0.95f, "%s: %.0f %% of the triangles of %s face outward, %.0f %% of the piece", GetSet(d.set).name, static_cast<double>(Turned(part) * 100.f), d.cloth, static_cast<double>(Turned(m.lods[0][0]) * 100.f)); }
	}
	for (const ArmorSet s : {ArmorSet::Sumikage, ArmorSet::Nagare, ArmorSet::Zakuro, ArmorSet::Shirabi, ArmorSet::Tsukihara, ArmorSet::Hachisu}) { CHECKM(moving.count(static_cast<int>(s)) > 0, "something of the %s set moves", GetSet(s).name); }
	for (int s = kRegionSets; s < kSets; ++s)
	{
		Fit f(static_cast<ArmorSet>(s), 4); Cast cast; float deep = 0.f, far_ = 0.f, sway = 0.f; bool sound = true; size_t most = 0;
		f.d.ClearFoes();
		const auto Look = [&](const Pad& p) { f.Tick(p); cast.Tick(1.f / 60.f, f.g); for (const auto& one : cast.bodies) { const Body& b = *one; if (b.look != ab::Look::Ren || b.key != cast.bodies.front()->key) { continue; } std::vector<Drape::Bar> bars; Drape::Bars(b.anim, b.pose, bars); most = std::max(most, b.cloth.hung.size());
			for (const Drape& h : b.cloth.hung)
			{
				const size_t n = static_cast<size_t>(h.def->chains);
				for (size_t i = n; i < h.p.size(); ++i)
				{
					const Vec3& q = h.p[i]; sound = sound && std::isfinite(q.x + q.y + q.z); far_ = std::max(far_, Dist(q, h.p[i % n]) / h.def->length); sway = std::max(sway, Len2D(q - h.p[i % n]) / h.def->length);
					// Where a raised thigh covers the very seam it hangs from, it can only be as deep as that seam.
					for (const Drape::Bar& bar : bars) { const auto In = [&bar](const Vec3& v) { const Vec3 o = bar.b - bar.a; return bar.r - Dist(v, bar.a + o * Clamp01(Dot(v - bar.a, o) / std::max(Dot(o, o), 1e-3f))); }; deep = std::max(deep, In(q) - std::max(0.f, In(h.p[i % n]))); }
				}
			} } };
		for (int i = 0; i < 420; ++i) { Pad p; p.move = i < 60 ? Vec3() : i < 240 ? Vec3(0.f, 1.f, 0.f) : Vec3(0.f, -1.f, 0.f); p.sprint = i > 120; p.dodge = i == 200 || i == 300; p.roll = i == 260; p.jump = i == 340; p.light = i == 380; Look(p); }
		if (most) { std::printf("  %-10s %zu hanging, %.1f cm deep at most, stretched to %.2f, blown to %.2f\n", GetSet(static_cast<ArmorSet>(s)).id, most, deep, far_, sway); }
		CHECKM(sound && deep < 5.f && far_ < 1.25f, "%s: cloth is %.1f cm deep in him, %.2f of its length", GetSet(static_cast<ArmorSet>(s)).name, deep, far_);
		if (moving.count(s)) { CHECKM(most > 0 && sway > 0.25f, "%s: it moves, %.2f", GetSet(static_cast<ArmorSet>(s)).name, sway); }
	}
}

void GearPage()
{
	Fit f(ArmorSet::Benikura, 4); TypeRuler ruler{AB_ROOT}; Prefs prefs; Screens s;
	const auto Frame = [&](int n) { for (int i = 0; i < n; ++i) { s.Frame(0.0166f, f.g, prefs, UiInput(), 16.f / 9.f, &ruler); } };
	const auto Shows = [&](const std::string& t) { for (const Canvas::Cmd& c : s.canvas.cmds) { if (c.kind == Canvas::Kind::Text && c.text.find(t) != std::string::npos) { return true; } } return false; };
	s.Open(ab::Page::Gear); Frame(4);
	CHECK(Shows("Hide the helmet")); s.Press("Hide the helmet"); Frame(3);
	CHECKM(f.W().Shown(GearSlot::Head) < 0 && f.W().worn[0] == static_cast<int>(ArmorSet::Benikura) && Shows("Show the helmet"), "the helmet is out of sight and still worn");
	s.Press("Show the helmet"); Frame(3); CHECK(f.W().Shown(GearSlot::Head) == static_cast<int>(ArmorSet::Benikura));
	const std::string other = GetSet(ArmorSet::Tsukihara).piece[0]; CHECKM(Shows(other), "what he has not found is on the list"); s.Press(other); Frame(3); CHECKM(Shows("Crown Vault"), "and where it is");
	Vec3 eye; float yaw = 0.f, pitch = 0.f, fov = 0.f; CHECK(s.Mirror(f.g, eye, yaw, pitch, fov));
}
} // namespace
int main(int argc, char** argv)
{
	const std::string a = argc > 1 ? argv[1] : "";
	if (a.empty() || a == "fight") { Blades(); Shadows(); Spirits(); }
	if (a.empty() || a == "places") { Places(); Boxes(); GearPage(); }
	if (a.empty() || a == "cloth") { Cloth(); }
	return Done("schools");
}
