// Writes posed characters in the preview format: one line-up of everyone, one sheet of Ren's poses.
#include "ab/Figure.h"
#include "ab/World.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace ab;
static void U(FILE* f, uint32_t v) { std::fwrite(&v, 4, 1, f); }
static void F(FILE* f, float v) { std::fwrite(&v, 4, 1, f); }
struct Baked { std::vector<MeshPart> parts; };
static void Put(Baked& o, const KitMesh& k, const Frame3& f, float s)
{
	for (const MeshPart& p : k.parts)
	{
		MeshPart* into = nullptr;
		for (MeshPart& q : o.parts) { if (q.mat == p.mat) { into = &q; } }
		if (!into) { o.parts.emplace_back(); into = &o.parts.back(); into->mat = p.mat; }
		const uint32_t at = static_cast<uint32_t>(into->pos.size());
		for (const Vec3& v : p.pos) { into->pos.push_back(f.Apply(v * s)); }
		for (const Vec3& v : p.nrm) { into->nrm.push_back(f.m.Apply(v)); }
		into->uv.insert(into->uv.end(), p.uv.begin(), p.uv.end());
		for (const uint32_t i : p.idx) { into->idx.push_back(i + at); }
	}
}
static Baked Bake(const Animator& a, const PoseInput& in)
{
	Baked o;
	const FigureDef& d = GetFigure(a.Who());
	for (int j = 0; j < kJoints; ++j) { Put(o, d.parts[static_cast<size_t>(j)], a.joints[static_cast<size_t>(j)], d.scale); }
	if (in.main != Gear::None) { Put(o, GetGear(in.main), a.joints[static_cast<size_t>(Joint::Grip)], d.scale); }
	if (in.off != Gear::None) { Put(o, GetGear(in.off), a.joints[static_cast<size_t>(Joint::GripL)], d.scale); }
	if (d.halo || (a.Who() == Look::Ren && in.awake > 0.f && in.main == Gear::TollGlaive)) { Put(o, GetGear(Gear::Halo), a.joints[static_cast<size_t>(Joint::Back)], d.scale); }
	if (d.scarf) { Builder b; const Mat3 back = Mat3::From({0.f, -in.yaw, 0.f}); for (const Ribbon& r : a.scarf) { std::vector<Vec3> l; for (const Vec3& v : r.p) { l.push_back(back.Apply(v - in.pos)); } b.Cloth(Mat::ClothTeal, l, Norm(Vec3(0.2f, 0.5f, 0.8f)), r.width); } KitMesh k; k.parts = b.parts; Put(o, k, {}, 1.f); }
	return o;
}
int main(int argc, char** argv)
{
	const std::string mode = argc > 2 ? argv[2] : "all";
	if (mode == "bones" || mode == "roll" || mode == "riposte")
	{
		// Bone frames of one look in many poses, for Tools/Art/people/pose.py. A guardian of the far shore stands here as if he had his sculpted body already.
		const std::string who = argc > 3 ? argv[3] : "Ren"; int look = 0;
		for (int i = 0; i < kLooks; ++i) { if (who == GetFigure(static_cast<Look>(i)).id) { look = i; } }
		FigureDef d = FarGuardian(static_cast<Look>(look)) ? SculptedFigure(static_cast<Look>(look)) : GetFigure(static_cast<Look>(look));
		if (argc > 4)
		{
			// A trial body that is not in the game yet brings the measurements that make.py wrote beside it.
			std::FILE* m = std::fopen(argv[4], "r"); if (!m) { std::printf("no measurements in %s\n", argv[4]); return 1; }
			std::string text; for (int c = std::fgetc(m); c != EOF; c = std::fgetc(m)) { text += static_cast<char>(c); }
			std::fclose(m); Proportions& p = d.p; float* const to[12] = {&p.hip, &p.hipW, &p.waist, &p.shoulderZ, &p.shoulderW, &p.neck, &p.upper, &p.fore, &p.thigh, &p.shin, &p.ankle, &p.lean};
			size_t at = text.find("{Look::" + who + ", {"); if (at == std::string::npos) { std::printf("%s is not measured there\n", who.c_str()); return 1; }
			at = text.find('{', at + 1); for (float* v : to) { *v = std::strtof(text.c_str() + at + 1, nullptr); at = text.find(',', at + 1); if (at == std::string::npos) { at = text.size() - 1; } }
		}
		std::FILE* f = std::fopen(argv[1], "w"); if (!f) { return 1; }
		const WeaponDef& w = GetWeapon(Weapon::Refrain);
		const auto Put = [f, &d](const Frame3& x) { const Vec3 p = x.pos * (1.f / d.scale); for (const Vec3& v : {p, x.m.x, x.m.y, x.m.z}) { std::fprintf(f, " %.4f %.4f %.4f", static_cast<double>(v.x), static_cast<double>(v.y), static_cast<double>(v.z)); } };
		static constexpr Joint places[4] = {Joint::Grip, Joint::GripL, Joint::Back, Joint::Tail};
		const auto Line = [&](const char* name, PoseInput in)
		{
			Animator a; a.Reset(static_cast<Look>(look), &d); in.off = d.off; in.hands = d.hands; const float t = in.t, g = in.gaitT;
			const float want[3] = {in.arms[0], in.arms[1], in.arms[2]};
			for (float s = 0.f; s < 1.f; s += 1.f / 60.f) { in.t = std::max(0.f, t - 1.f + s); in.gaitT = std::max(0.f, g - 1.f + s); for (int k = 0; k < 3; ++k) { in.arms[k] = s < 0.1f ? 1.f : want[k]; } a.Tick(1.f / 60.f, in); }
			std::fprintf(f, "%s", name);
			if (d.giant) { std::array<Frame3, kGiantBones> b; a.Bones(b); for (const Frame3& x : b) { Put(x); } }
			else { std::array<Frame3, kBones> b; for (int j = 0; j < kMainBones; ++j) { b[static_cast<size_t>(j)] = a.joints[static_cast<size_t>(j)]; } HalfBones(b); for (const Frame3& x : b) { Put(x); } }
			// Behind the bones: the places where weapons and loose parts may sit that are no bones themselves.
			Put(a.joints[static_cast<size_t>(Joint::Grip)]); if (d.giant) { for (const Joint j : places) { if (j != Joint::Grip) { Put(a.joints[static_cast<size_t>(j)]); } } }
			std::fprintf(f, "\n");
		};
		if (d.giant)
		{
			// The guardian's own moves: the warning and the blow of each, then hurt, open, armless and dead.
			std::FILE* g = std::fopen((std::string(argv[1]) + ".gear").c_str(), "w"); if (!g) { return 1; }
			const auto Model = [g](int at, const KitMesh& k) { for (const MeshPart& p : k.parts) { const PaintDef& c = GetPaint(p.mat); const std::string set = c.set; const float k = set == "Bronze" ? 0.36f : set == "Rock" || set == "Blocks" ? 0.34f : set == "Timber" || set == "Bark" ? 0.2f : 0.7f; std::fprintf(g, "%d %.3f %.3f %.3f %zu %zu", at, static_cast<double>(c.r * k), static_cast<double>(c.g * k), static_cast<double>(c.b * k), p.pos.size(), p.idx.size() / 3); for (const Vec3& v : p.pos) { std::fprintf(g, " %.2f %.2f %.2f", static_cast<double>(v.x), static_cast<double>(v.y), static_cast<double>(v.z)); } for (const uint32_t i : p.idx) { std::fprintf(g, " %u", i); } std::fprintf(g, "\n"); } };
			if (d.main != Gear::None) { Model(kGiantBones, GetGear(d.main)); } if (d.off != Gear::None) { Model(kGiantBones + 1, GetGear(d.off)); }
			for (int i = 0; i < kGiantBones; ++i) { if (BoneJoint(i) != Joint::Count) { Model(i, d.parts[static_cast<size_t>(BoneJoint(i))]); } }
			for (int i = 0; i < 4; ++i) { Model(kGiantBones + i, d.parts[static_cast<size_t>(places[i])]); }
			std::fclose(g);
			// From the state of a fight to the pose, the same way as in the game.
			Fighter him; him.kind = Foe::Boss; BossFight fight; for (int b = 0; b < kBosses; ++b) { if (LookOf(static_cast<Boss>(b)) == static_cast<Look>(look)) { him.boss = fight.id = static_cast<Boss>(b); } }
			const auto Say = [&](const std::string& name) { Line(name.c_str(), PoseOf(him, &fight)); };
			const auto Do = [&](Act a, float t, float hold, const Move* m) { him.act = a; him.t = t; him.hold = hold; him.mv = m; };
			Say("idle");
			const auto Hands = [&] { Animator a; a.Reset(static_cast<Look>(look), &d); a.Tick(1.f / 60.f, PoseOf(him, &fight)); std::array<Vec3, 6> v; int n = 0; for (const Joint j : {Joint::HandL, Joint::HandR, Joint::Grip, Joint::FootL, Joint::FootR, Joint::Head}) { v[static_cast<size_t>(n++)] = a.World(j).Apply({20.f, 0.f, 0.f}); } return v; };
			const std::array<Vec3, 6> plain = Hands();
			for (int k = 1; k < 8; ++k) { fight.pose = k; const std::array<Vec3, 6> now = Hands(); float most = 0.f; for (size_t i = 0; i < now.size(); ++i) { most = std::max(most, Dist(now[i], plain[i])); } if (most > 3.f) { Say("stance_" + std::to_string(k)); } }
			fight.pose = 0; if (Dot(d.lid, d.lid) > 0.f) { fight.vent = fight.floor = 1.f; Say("vent"); fight.vent = fight.floor = 0.f; }
			him.vel = {190.f * d.scale, 0.f, 0.f}; Say("walk"); him.vel = {};
			for (const BossMove& m : GetBoss(him.boss).moves) { Do(Act::Attack, m.move.FirstHit() * 0.68f, 0.f, &m.move); Say(std::string(m.move.id) + "_1"); him.t = m.move.FirstHit() + 0.05f; Say(std::string(m.move.id) + "_2"); }
			fight.vent = 1.f; Do(Act::Exposed, 1.f, 3.f, nullptr); Say("exposed");
			if (d.arms > 2) { fight.arm[2] = 0.f; Say("broken_1"); Do(Act::Free, 0.f, 0.f, nullptr); fight.arm[1] = 0.f; Say("broken_2"); fight.arm[0] = 0.f; Say("broken_3"); for (float& v : fight.arm) { v = 1.f; } }
			Do(Act::Dead, 1.2f, 0.f, nullptr); Say("dead");
			std::fclose(f); return 0;
		}
		PoseInput in; in.main = d.main; in.off = d.off; in.hands = d.hands; in.armed = true; Line("idle", in);
		if (mode == "roll")
		{
			// A roll in twelve moments, 70 ms apart, for a strip.
			in.act = Act::Roll; in.hold = Tune().rollTime + Tune().rollRest;
			for (int i = 0; i < 12; ++i) { in.t = 0.07f * static_cast<float>(i); Line(("r" + std::to_string(i)).c_str(), in); }
			std::fclose(f); return 0;
		}
		if (mode == "riposte")
		{
			// The three ways a riposte is struck, each in four moments: on the way, drawn back, landing, and after it.
			const Clip ways[3] = {Clip::Thrust, Clip::HeavyDown, Clip::SlashR};
			for (int i = 0; i < 12; ++i)
			{
				Move m = w.light[0]; m.clip = ways[i / 4]; m.strikes = {m.strikes[0]}; Strike& cut = m.strikes[0]; cut.t0 = 0.15f; cut.t1 = 0.22f; cut.shape = i < 4 ? Shape::Thrust : Shape::Arc; cut.a0 = i < 8 ? 35.f : 100.f; cut.a1 = i < 8 ? -35.f : -85.f; m.chainAt = m.cancelAt = 0.40f; m.total = 0.58f;
				const float at[4] = {0.06f, 0.13f, 0.20f, 0.34f}; in.act = Act::Attack; in.move = &m; in.hold = m.total; in.t = at[i % 4]; Line(("r" + std::to_string(i)).c_str(), in);
			}
			std::fclose(f); return 0;
		}
		in.main = Gear::None; Line("empty", in); in.main = d.main;
		in.vel = {170.f, 0.f, 0.f}; Line("walk", in); in.vel = {620.f, 0.f, 0.f}; Line("run", in); in.vel = {};
		in.act = Act::Guard; in.t = 0.6f; Line("guard", in);
		in.act = Act::Attack; in.move = &w.light[0]; in.t = w.light[0].FirstHit() * 0.7f; Line("raise", in); in.t = w.light[0].FirstHit() + 0.03f; Line("cut", in); in.act = Act::Free; in.move = nullptr;
		in.gait = Gait::Climb; in.gaitT = 0.4f; in.grounded = false; in.wall = {-1.f, 0.f, 0.f}; Line("climb", in); in.gait = Gait::Slide; in.vel = {600.f, 0.f, 0.f}; in.grounded = true; Line("slide", in);
		std::fclose(f); return 0;
	}
	std::vector<Baked> sheet;
	std::vector<Vec3> spot;
	std::vector<float> yaws;
	const auto Pose = [&](Look l, PoseInput in, float settle, float x, float y)
	{
		Animator a; a.Reset(l);
		in.pos = {x, y, 0.f};
		const float turn = in.yaw;
		const float t = in.t, g = in.gaitT;
		for (float s = 0.f; s < settle; s += 1.f / 60.f) { in.t = std::max(0.f, t - settle + s); in.gaitT = std::max(0.f, g - settle + s); a.Tick(1.f / 60.f, in); }
		in.t = t; in.gaitT = g; a.Tick(1.f / 60.f, in);
		sheet.push_back(Bake(a, in)); spot.push_back({x, y, 0.f}); yaws.push_back(turn);
	};
	if (mode == "all") { for (int i = 0; i < kLooks; ++i) { const FigureDef& d = GetFigure(static_cast<Look>(i)); PoseInput in; in.yaw = 0.f; in.main = d.main; in.off = d.off; in.hands = d.hands; const bool boss = i >= static_cast<int>(Look::Bellkeeper); const int n = boss ? i - static_cast<int>(Look::Bellkeeper) : i; Pose(static_cast<Look>(i), in, 0.8f, boss ? -900.f - 520.f * static_cast<float>(n / 6) : -260.f * static_cast<float>(n / 8), boss ? static_cast<float>(n % 6) * 420.f : static_cast<float>(n % 8) * 170.f); std::printf("%-16s %zu tris\n", d.id, d.Triangles()); } }
	else if (mode == "pair") { for (int i = 0; i < 4; ++i) { const Look l = i < 2 ? Look::Ren : Look::Bellkeeper; const FigureDef& d = GetFigure(l); PoseInput in; in.yaw = i % 2 ? 180.f : 0.f; in.main = d.main; in.hands = d.hands; Pose(l, in, 1.2f, 0.f, 150.f * static_cast<float>(i) + (i > 1 ? 80.f : 0.f)); } }
	else if (mode == "gait")
	{
		const Gait gs[] = {Gait::Ground, Gait::Ground, Gait::Ground, Gait::Air, Gait::Slide, Gait::Roll, Gait::Vault, Gait::Climb, Gait::Ledge, Gait::Mantle, Gait::WallRun, Gait::Swing, Gait::Dash, Gait::Cloud, Gait::Hook, Gait::Swim};
		for (int i = 0; i < 16; ++i) { PoseInput in; in.main = Gear::Refrain; in.gait = gs[i]; in.gaitT = 0.3f; in.gaitHold = 0.7f; in.grounded = i < 3 || i == 4 || i == 5; in.vel = i == 0 ? Vec3(170.f, 0.f, 0.f) : i == 1 ? Vec3(560.f, 0.f, 0.f) : i == 2 ? Vec3(900.f, 0.f, 0.f) : i == 3 ? Vec3(500.f, 0.f, 300.f) : Vec3(700.f, 0.f, 0.f); in.wall = {0.f, 1.f, 0.f}; in.ledge = {0.f, 0.f, 188.f}; Pose(Look::Ren, in, 0.62f, -260.f * static_cast<float>(i / 8), static_cast<float>(i % 8) * 190.f); if (gs[i] == Gait::Ledge) { } }
	}
	else
	{
		// Each weapon: idle, guard, wind-up, mid cut, finisher.
		for (int w = 0; w < kWeapons; ++w)
		{
			const WeaponDef& d = GetWeapon(static_cast<Weapon>(w));
			for (int k = 0; k < 6; ++k)
			{
				PoseInput in; in.main = static_cast<Gear>(w); in.off = OffHandOf(static_cast<Weapon>(w)); in.hands = d.hands; in.awake = k == 5 ? 1.f : 0.f;
				if (k == 1) { in.act = Act::Guard; in.t = 0.5f; }
				if (k >= 2) { in.act = Act::Attack; in.move = k < 4 ? &d.light[0] : (k == 4 ? &d.heavy : &d.finisher); const Strike& s = in.move->strikes[0]; in.t = k == 2 ? s.t0 : (s.t0 + s.t1) * 0.5f; }
				Pose(Look::Ren, in, 0.6f, -300.f * static_cast<float>(w), static_cast<float>(k) * 300.f);
			}
		}
	}
	FILE* f = std::fopen(argc > 1 ? argv[1] : "figures.bin", "wb");
	if (!f) { return 1; }
	U(f, kMats);
	for (int i = 0; i < kMats; ++i) { const MatDef& m = GetMat(static_cast<Mat>(i)); for (const float v : {m.r, m.g, m.b, m.rough, m.metal, m.glow, m.tile, static_cast<float>(m.pattern)}) { F(f, v); } }
	U(f, static_cast<uint32_t>(sheet.size()));
	for (const Baked& b : sheet)
	{
		U(f, static_cast<uint32_t>(b.parts.size()));
		for (const MeshPart& p : b.parts) { U(f, static_cast<uint32_t>(p.mat)); U(f, static_cast<uint32_t>(p.pos.size())); U(f, static_cast<uint32_t>(p.idx.size())); for (const Vec3& v : p.pos) { F(f, v.x); F(f, v.y); F(f, v.z); } for (const Vec3& v : p.nrm) { F(f, v.x); F(f, v.y); F(f, v.z); } for (const Vec2& v : p.uv) { F(f, v.x); F(f, v.y); } for (const uint32_t v : p.idx) { U(f, v); } }
	}
	U(f, static_cast<uint32_t>(sheet.size()));
	for (size_t i = 0; i < sheet.size(); ++i) { U(f, static_cast<uint32_t>(i)); U(f, 0); for (const float v : {spot[i].x, spot[i].y, 0.f, yaws[i], 1.f, 1.f, 1.f}) { F(f, v); } }
	U(f, 2); for (int i = 0; i < 4; ++i) { F(f, 0.f); } for (int i = 0; i < 4; ++i) { U(f, static_cast<uint32_t>(Mat::Sand)); }
	std::fclose(f);
	return 0;
}
