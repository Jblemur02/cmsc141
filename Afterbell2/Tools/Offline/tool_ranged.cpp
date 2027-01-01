// Ren with every kind of bow and gun, posed by the running game: carried, drawn, aimed, loosed and loaded. And a soldier who fires back.
//   tool_ranged OUT.bin [weapon id ...]
// One record per pose: name, look, 29 bones and the loose models round the body, all measured from the feet with the figure facing north.
#include "rig.h"
#include "ab/Cast.h"
#include <cstring>
using namespace ab;

static void U(FILE* f, uint32_t v) { std::fwrite(&v, 4, 1, f); }
static void F(FILE* f, float v) { std::fwrite(&v, 4, 1, f); }
static void V(FILE* f, const Vec3& v) { F(f, v.x); F(f, v.y); F(f, v.z); }
static void S(FILE* f, const std::string& s) { U(f, static_cast<uint32_t>(s.size())); std::fwrite(s.data(), 1, s.size(), f); }

int main(int argc, char** argv)
{
	FILE* f = std::fopen(argc > 1 ? argv[1] : "ranged.bin", "wb");
	if (!f) { return 1; }
	std::vector<Weapon> want;
	for (int i = 2; i < argc; ++i) { const Weapon w = FindArm(argv[i]); if (w != Weapon::Count) { want.push_back(w); } }
	const bool all = want.empty();
	if (all) { for (const Weapon w : {Weapon::StreetShortbow, Weapon::HushBow, Weapon::YewLongbow, Weapon::WatchCrossbow, Weapon::RoadCarbine, Weapon::GateMusket, Weapon::RainBell, Weapon::ShepherdsSling, Weapon::CourierKnives, Weapon::PottersWheel, Weapon::Minnow}) { want.push_back(w); } for (int i = 0; i < kWeapons; ++i) { if (GetRanged(static_cast<Weapon>(i)).style == Style::Greatbow) { want.push_back(static_cast<Weapon>(i)); break; } } }
	U(f, kMats);
	for (int i = 0; i < kMats; ++i) { const MatDef& m = GetMat(static_cast<Mat>(i)); const PaintDef& p = GetPaint(static_cast<Mat>(i)); S(f, m.id); S(f, p.set); for (const float v : {p.r, p.g, p.b, m.rough, m.metal, m.glow}) { F(f, v); } }
	Rig r;
	Cast cast;
	Game& g = r.g;
	g.NewGame(); g.SkipIntro(); g.view = {}; r.Run(0.3f);
	g.prog.AwardBoss(Boss::MuteChoir);
	const auto Step = [&](const Pad& p) { r.Tick(p); g.duel.hero.hp = 100.f; cast.Tick(1.f / 60.f, g); g.events.clear(); };
	const auto Shot = [&](const std::string& name, int key)
	{
		const Body* b = cast.Find(key);
		if (!b) { std::printf("%s: nobody there\n", name.c_str()); return; }
		const Mat3 back = Mat3::From({0.f, -b->pose.yaw, 0.f});
		const Vec3 feet = b->pose.pos;
		S(f, name); S(f, GetFigure(b->look).id);
		std::array<Frame3, kBones> bones; for (int j = 0; j < kMainBones; ++j) { bones[static_cast<size_t>(j)] = b->anim.World(static_cast<Joint>(j)); } HalfBones(bones);
		for (const Frame3& q : bones) { V(f, back.Apply(q.pos - feet)); V(f, back.Apply(q.m.x)); V(f, back.Apply(q.m.y)); V(f, back.Apply(q.m.z)); }
		F(f, GetFigure(b->look).scale);
		std::vector<MeshPart> parts;
		const auto Put = [&](const KitMesh& k, const Frame3& at, float s) { for (const MeshPart& p : k.parts) { MeshPart q = p; for (Vec3& v : q.pos) { v = back.Apply(at.Apply(v * s) - feet); } for (Vec3& v : q.nrm) { v = back.Apply(at.m.Apply(v)); } parts.push_back(std::move(q)); } };
		if (b->bent) { KitMesh k; k.parts = cast.stave.parts; Put(k, cast.stave.at, cast.stave.scale); }
		else if (b->main != Gear::None) { Put(GetGear(b->main), b->anim.World(Joint::Grip), b->anim.scale); }
		if (b->off != Gear::None) { Put(GetGear(b->off), b->anim.World(Joint::GripL), b->anim.scale); }
		for (const Model& m : cast.models) { if (m.gear && Dist(m.pos, feet) < 420.f) { Put(GetGear(static_cast<Gear>(m.mesh)), {Mat3::From(m.rot), m.pos}, m.scale.x); } }
		if (!b->steed) { for (const Ribbon& s : b->rein) { for (size_t i = 0; i + 1 < s.p.size(); ++i) { Builder t; t.Tube(Mat::Ivory, s.p[i], s.p[i + 1], 0.28f, 0.28f, 5, false, false); KitMesh k; k.parts = t.parts; Put(k, {}, 1.f); } } }
		U(f, static_cast<uint32_t>(parts.size()));
		for (const MeshPart& p : parts) { U(f, static_cast<uint32_t>(p.mat)); U(f, static_cast<uint32_t>(p.pos.size())); U(f, static_cast<uint32_t>(p.idx.size())); for (const Vec3& v : p.pos) { V(f, v); } for (const Vec3& v : p.nrm) { V(f, v); } for (const Vec2& v : p.uv) { F(f, v.x); F(f, v.y); } for (const uint32_t i : p.idx) { U(f, i); } }
	};
	const auto For = [&](const Pad& p, float s) { for (float t = 0.f; t < s; t += 1.f / 60.f) { Step(p); } };
	const Vec3 spot = OnLand(300.f, 100.f);
	for (const Weapon w : want)
	{
		const RangedDef& d = GetRanged(w);
		const std::string id = GetWeapon(w).id;
		r.Teleport(spot, 0.f); g.duel.foes.clear(); g.prog.Grant(w); g.atShrine = "here"; g.prog.ranged = Weapon::Count; g.Equip(2, w); g.atShrine.clear();
		for (int& n : g.prog.quiver.count) { n = 6; }
		g.prog.quiver.undone[static_cast<int>(w)] = 0; g.prog.quiver.lure = false; cast.Clear();
		Pad p; For(p, 0.8f); Shot(id + "-back", Cast::kHeroKey);
		p.ranged = true; Step(p); p.ranged = false; For(p, 0.8f); Shot(id + "-hand", Cast::kHeroKey);
		p.guard = true; For(p, 0.9f); if (Pulls(d.style)) { p.lightHeld = p.light = true; Step(p); p.light = false; For(p, d.draw + 0.5f); } Shot(id + "-aim", Cast::kHeroKey);
		if (Pulls(d.style)) { p.lightHeld = false; } else { p.light = true; } Step(p); p.light = false; for (int n = 0; n < 90 && g.duel.hero.aim.sinceShot > 0.5f; ++n) { Step(p); } For(p, 0.06f); Shot(id + "-loose", Cast::kHeroKey);
		For(p, 1.2f); p.guard = false;
		for (int i = 0; i < d.stages; ++i)
		{
			// Half way through each stage.
			if (i == 0) { p.reload = true; Step(p); p.reload = false; }
			for (int n = 0; n < 400 && !(g.duel.hero.act == Act::Reload && g.duel.hero.aim.part == i && g.duel.hero.aim.load > g.duel.hero.aim.span * 0.55f); ++n) { Step(p); }
			Shot(id + "-load" + std::to_string(i + 1), Cast::kHeroKey);
		}
	}
	if (all)
	{
		// In the saddle, looking ahead and to the side. The horse is not drawn.
		r.Teleport(spot, 90.f); g.duel.foes.clear(); For({}, 0.3f);
		{ Pad p; p.mount = true; Step(p); p.mount = false; For(p, 4.f); for (int i = 0; i < 300 && !g.steed.Near(g.stride.pos); ++i) { p.move = Norm(Flat(g.steed.pos - g.stride.pos)); Step(p); } p.move = {}; p.mount = true; Step(p); p.mount = false; For(p, 1.2f); }
		for (const Weapon w : {Weapon::StreetShortbow, Weapon::RoadCarbine})
		{
			g.prog.Grant(w); g.atShrine = "here"; g.Equip(2, w); g.atShrine.clear(); g.prog.quiver.Of(GetRanged(w).ammo) = 6; g.prog.quiver.undone[static_cast<int>(w)] = 0;
			Pad p; p.ranged = !g.duel.hero.drawn; Step(p); p.ranged = false; For(p, 0.8f); p.guard = true; p.light = p.lightHeld = Pulls(GetRanged(w).style); Step(p); p.light = false;
			for (const float side : {0.f, -80.f}) { for (int i = 0; i < 90; ++i) { g.lens.yaw = g.stride.yaw + side; Step(p); } Shot(std::string("saddle-") + GetWeapon(w).id + (side < 0.f ? "-side" : "-ahead"), Cast::kHeroKey); }
			p.lightHeld = false; if (!Pulls(GetRanged(w).style)) { p.light = true; } Step(p); p.light = false; p.guard = false; For(p, 1.f);
			if (GetRanged(w).stages > 0) { p.reload = true; Step(p); p.reload = false; for (int n = 0; n < 400 && !(g.duel.hero.act == Act::Reload && g.duel.hero.aim.part == 2 && g.duel.hero.aim.load > 0.3f); ++n) { Step(p); } Shot("saddle-load", Cast::kHeroKey); }
		}
		{ Pad p; p.mount = true; Step(p); p.mount = false; For(p, 1.5f); }
		r.Teleport(spot, 0.f); g.duel.foes.clear(); For({}, 0.3f);
		const int id = g.duel.AddFoe(Foe::Musketeer, spot + Vec3(1500.f, 0.f, 0.f), 180.f, -1);
		For({}, 0.5f); Shot("soldier-post", Cast::kFoeKey + id);
		g.duel.Find(id)->aware = true;
		const auto Until = [&](auto&& when) { for (int n = 0; n < 1200; ++n) { const Fighter* m = g.duel.Find(id); if (m && when(*m)) { return; } Step({}); } std::puts("he never did"); };
		Until([](const Fighter& m) { return m.act == Act::Attack && m.t > 1.1f; }); Shot("soldier-aim", Cast::kFoeKey + id);
		Until([](const Fighter& m) { return m.act == Act::Attack && m.t > 1.42f; }); Shot("soldier-fire", Cast::kFoeKey + id);
		for (int i = 0; i < 4; ++i) { Until([i](const Fighter& m) { return m.act == Act::Reload && m.t > (0.55f + static_cast<float>(i)) * m.hold * 0.25f; }); Shot("soldier-load" + std::to_string(i + 1), Cast::kFoeKey + id); }
	}
	std::fclose(f);
	return 0;
}
