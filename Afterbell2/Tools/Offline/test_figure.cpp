// Bodies stay whole in every pose, blades follow the hit windows, warnings look different from one another.
#include "ab/Figure.h"
#include "check.h"
#include "skin.h"
#include <cmath>
using namespace ab;
static bool Sane(const Frame3& f)
{
	const auto Unit = [](const Vec3& v) { return std::fabs(Len(v) - 1.f) < 0.02f; };
	return std::isfinite(f.pos.x + f.pos.y + f.pos.z) && Unit(f.m.x) && Unit(f.m.y) && Unit(f.m.z) && std::fabs(Dot(f.m.x, f.m.y)) < 0.02f && std::fabs(Dot(f.m.x, f.m.z)) < 0.02f && Dot(Cross(f.m.x, f.m.y), f.m.z) > 0.9f;
}
static const Frame3& At(const Animator& a, Joint j) { return a.joints[static_cast<size_t>(j)]; }
/** Every limb is as long as its bones and every frame is a rotation. */
static const char* Whole(const Animator& a)
{
	const FigureDef& d = GetFigure(a.Who());
	if (d.still) { return nullptr; }
	const int last = d.arms > 2 ? kJoints : static_cast<int>(Joint::ArmL2);
	for (int i = 0; i < last; ++i) { if (!Sane(a.joints[static_cast<size_t>(i)])) { return JointName(static_cast<Joint>(i)); } }
	const Joint limbs[4][3] = {{Joint::ArmL, Joint::ForeL, Joint::HandL}, {Joint::ArmR, Joint::ForeR, Joint::HandR}, {Joint::LegL, Joint::ShinL, Joint::FootL}, {Joint::LegR, Joint::ShinR, Joint::FootR}};
	for (int i = 0; i < 4; ++i)
	{
		const float l0 = (i < 2 ? d.p.upper : d.p.thigh) * d.scale, l1 = (i < 2 ? d.p.fore : d.p.shin) * d.scale;
		if (std::fabs(Dist(At(a, limbs[i][0]).pos, At(a, limbs[i][1]).pos) - l0) > 1.f || std::fabs(Dist(At(a, limbs[i][1]).pos, At(a, limbs[i][2]).pos) - l1) > 1.f) { return JointName(limbs[i][1]); }
	}
	return nullptr;
}
static void Settle(Animator& a, PoseInput in, float seconds = 0.5f)
{
	const float t = in.t;
	for (float s = 0.f; s < seconds; s += 1.f / 60.f) { in.t = std::max(0.f, t - seconds + s); a.Tick(1.f / 60.f, in); }
	in.t = t; a.Tick(1.f / 60.f, in);
}
int main()
{

	for (int i = 0; i < kLooks; ++i)
	{
		const Look l = static_cast<Look>(i);
		const FigureDef& d = GetFigure(l);
		bool fine = d.modelled || (d.Triangles() > 200 && d.Triangles() < 20000);
		for (const KitMesh& k : d.parts) { for (const MeshPart& p : k.parts) { fine &= p.pos.size() == p.nrm.size() && p.pos.size() == p.uv.size() && p.idx.size() % 3 == 0; for (const Vec3& v : p.pos) { fine &= std::isfinite(v.x + v.y + v.z) && Len(v) < 260.f; } for (const uint32_t q : p.idx) { fine &= q < p.pos.size(); } } }
		CHECKM(fine, "%s mesh is sound", d.id);
		// Every act and gait for everyone.
		const char* broken = nullptr; float low = 0.f;
		PoseInput in; in.main = d.main; in.off = d.off; in.hands = d.hands; in.wall = {0.f, 1.f, 0.f}; in.ledge = {0.f, 0.f, 180.f};
		for (int act = 0; act <= static_cast<int>(Act::Dormant); ++act) { Animator a; a.Reset(l); in.act = static_cast<Act>(act); in.hold = 1.f; for (int f = 0; f < 80 && !broken; ++f) { in.t = static_cast<float>(f) / 60.f; in.vel = {f > 40 ? 300.f : 0.f, 0.f, 0.f}; a.Tick(1.f / 60.f, in); broken = Whole(a); if (!d.still && !d.beast) { low = std::min({low, At(a, Joint::FootL).pos.z, At(a, Joint::FootR).pos.z}); } } }
		in.act = Act::Free;
		for (int g = 0; g <= static_cast<int>(Gait::Swim); ++g) { Animator a; a.Reset(l); in.gait = static_cast<Gait>(g); in.gaitHold = 0.7f; in.vel = {600.f, 0.f, 0.f}; for (int f = 0; f < 60 && !broken; ++f) { in.pos.x += 10.f; in.gaitT = static_cast<float>(f) / 60.f; a.Tick(1.f / 60.f, in); broken = Whole(a); } }
		CHECKM(!broken, "%s holds together in every act and gait (%s)", d.id, broken ? broken : "");
		CHECKM(low > -9.f * d.scale, "%s keeps its feet out of the floor (%.1f)", d.id, static_cast<double>(low));
	}
	// The bones between the joints: whole, seated in their joints, and exactly half way round.
	{
		float worst = 0.f, bent = 0.f, seat = 0.f; Animator a; a.Reset(Look::Ren); PoseInput in; in.main = Gear::Refrain;
		for (int f = 0; f < 900; ++f)
		{
			const int act = f / 30 % (static_cast<int>(Act::Dormant) + 1); in.act = static_cast<Act>(act); in.t = static_cast<float>(f % 30) / 30.f; in.hold = 1.f; in.vel = {f % 200 > 100 ? 600.f : 0.f, 0.f, 0.f}; a.Tick(1.f / 60.f, in);
			std::array<Frame3, kBones> b; for (int j = 0; j < kMainBones; ++j) { b[static_cast<size_t>(j)] = a.joints[static_cast<size_t>(j)]; }
			HalfBones(b);
			for (int j = kMainBones; j < kBones; ++j) { const Mat3& m = b[static_cast<size_t>(j)].m; worst = std::max({worst, std::fabs(Len(m.x) - 1.f), std::fabs(Len(m.y) - 1.f), std::fabs(Dot(m.x, m.y)), Len(Cross(m.x, m.y) - m.z)}); }
			const Frame3 &arm = At(a, Joint::ArmR), &fore = At(a, Joint::ForeR), &elbow = b[20];
			bent = std::max(bent, std::fabs(Dot(elbow.m.z, arm.m.z) - Dot(elbow.m.z, fore.m.z))); seat = std::max(seat, Dist(elbow.pos, fore.pos));
		}
		CHECKM(worst < 0.002f && bent < 0.002f && seat < 0.001f, "half bones are sound (%.4f, %.4f, %.4f)", static_cast<double>(worst), static_cast<double>(bent), static_cast<double>(seat));
	}
	// Ren's weapons: every move of all thirteen.
	int aimed = 0, checked = 0;
	for (int w = 0; w < kWeapons; ++w)
	{
		const WeaponDef& d = GetWeapon(static_cast<Weapon>(w));
		PoseInput in; in.main = static_cast<Gear>(w); in.off = OffHandOf(static_cast<Weapon>(w)); in.hands = d.hands;
		CHECKM(GetGear(in.main).Triangles() > 100, "%s has a model", d.name);
		std::vector<const Move*> all; for (const Move& m : d.light) { all.push_back(&m); } all.push_back(&d.heavy); all.push_back(&d.finisher);
		const char* broken = nullptr;
		for (const Move* m : all)
		{
			Animator a; a.Reset(Look::Ren); in.act = Act::Free; in.move = nullptr; Settle(a, in, 0.3f);
			in.act = Act::Attack; in.move = m;
			for (float t = 0.f; t < m->total; t += 1.f / 60.f)
			{
				in.t = t; a.Tick(1.f / 60.f, in); if (!broken) { broken = Whole(a); }
				for (size_t k = 0; k < m->strikes.size(); ++k)
				{
					const Strike& s = m->strikes[k];
					const bool sweep = s.shape == Shape::Arc && (m->clip == Clip::SlashR || m->clip == Clip::SlashL || m->clip == Clip::HeavySweep) && (d.hands != 3 || k % 2 == 0) && KinOf(static_cast<Weapon>(w)) != Weapon::FrostShield && static_cast<Weapon>(w) != Weapon::HushBow;
					if (!sweep || t < s.t0 + 0.03f || t > s.t1) { continue; }
					const Vec3 b = At(a, Joint::Grip).m.x; const float seen = std::atan2(b.y, b.x) / kDeg, lo = std::min(s.a0, s.a1) - 34.f, hi = std::max(s.a0, s.a1) + 34.f;
					++checked; aimed += seen >= lo && seen <= hi;
				}
			}
		}
		CHECKM(!broken, "%s keeps Ren whole through every move (%s)", d.name, broken ? broken : "");
		if (d.hands == 2)
		{
			Animator a; a.Reset(Look::Ren); in.act = Act::Guard; in.move = nullptr; Settle(a, in);
			const Frame3& g = At(a, Joint::Grip); const Vec3 h = At(a, Joint::HandL).Apply({-4.f, 0.f, -8.f}) - g.pos; const float off = Len(h - g.m.x * Dot(h, g.m.x));
			CHECKM(off < 14.f, "%s is held in both hands on guard (%.1f cm off the shaft)", d.name, static_cast<double>(off));
		}
	}
	CHECKM(checked > 60 && aimed * 100 >= checked * 92, "blades point where the hit window is (%d of %d frames)", aimed, checked);
	// Stances differ from one weapon to the next.
	{
		constexpr int grips = static_cast<int>(Weapon::OarOfNight) + 1;
		std::vector<Animator> v(static_cast<size_t>(grips));
		for (int w = 0; w < grips; ++w) { PoseInput in; in.main = static_cast<Gear>(w); in.off = OffHandOf(static_cast<Weapon>(w)); in.hands = GetWeapon(static_cast<Weapon>(w)).hands; v[static_cast<size_t>(w)].Reset(Look::Ren); Settle(v[static_cast<size_t>(w)], in); }
		float least = 1e9f; for (size_t i = 0; i < v.size(); ++i) { for (size_t j = i + 1; j < v.size(); ++j) { least = std::min(least, Dist(At(v[i], Joint::HandR).pos, At(v[j], Joint::HandR).pos) + 30.f * Dist(At(v[i], Joint::Grip).m.x, At(v[j], Joint::Grip).m.x) + Dist(At(v[i], Joint::HandL).pos, At(v[j], Joint::HandL).pos)); } }
		CHECKM(least > 14.f, "no two grips share an idle stance (closest %.1f)", static_cast<double>(least));
	}
	// Warnings: hold each cue on the same body and compare outlines.
	{
		std::vector<Animator> v; const FigureDef& d = GetFigure(Look::Bellkeeper);
		std::vector<Move> moves; for (int q = 1; q <= static_cast<int>(Cue::Stomp); ++q) { Move m; m.clip = Clip::SlashR; m.cue = static_cast<Cue>(q); m.total = 1.6f; Strike s; s.shape = Shape::Arc; s.t0 = 1.f; s.t1 = 1.15f; s.a0 = 60.f; s.a1 = -60.f; m.strikes.push_back(s); moves.push_back(m); }
		for (const Move& m : moves) { PoseInput in; in.main = d.main; in.hands = d.hands; in.act = Act::Attack; in.move = &m; in.t = 0.6f; v.emplace_back(); v.back().Reset(Look::Bellkeeper); Settle(v.back(), in, 0.6f); }
		float least = 1e9f; size_t pi = 0, pj = 0;
		for (size_t i = 0; i < v.size(); ++i) { for (size_t j = i + 1; j < v.size(); ++j) { float sum = 0.f; for (const Joint k : {Joint::HandL, Joint::HandR, Joint::Head, Joint::FootR}) { sum += Dist(At(v[i], k).pos, At(v[j], k).pos); } sum += 50.f * Dist(At(v[i], Joint::Grip).m.x, At(v[j], Joint::Grip).m.x); if (sum < least) { least = sum; pi = i + 1; pj = j + 1; } } }
		CHECKM(least > 45.f, "every warning has its own outline (closest %zu and %zu: %.0f)", pi, pj, static_cast<double>(least));
	}
	// Feet: a planted foot stays put while the body passes over it.
	for (const float speed : {170.f, 420.f, 700.f})
	{
		Animator a; a.Reset(Look::Ren); PoseInput in; in.main = Gear::Refrain; in.vel = {speed, 0.f, 0.f};
		float slid = 0.f, went = 0.f; Vec3 last; bool down = false;
		for (int f = 0; f < 240; ++f) { in.pos.x += speed / 60.f; a.Tick(1.f / 60.f, in); const Vec3 foot = a.World(Joint::FootL).pos; const bool now = foot.z < (speed < 200.f ? 9.5f : 12.5f); if (f > 60) { if (now && down) { slid += Dist(foot, last); } went += speed / 60.f; } down = now; last = foot; }
		CHECKM(slid < went * 0.12f, "feet do not skate at %.0f (%.0f%%)", static_cast<double>(speed), static_cast<double>(100.f * slid / went));
	}
	// Scarf stays with him through a teleport and never enters the ground.
	{
		Animator a; a.Reset(Look::Ren); PoseInput in; float worst = 0.f, low = 0.f;
		for (int f = 0; f < 300; ++f) { if (f == 150) { in.pos = {50000.f, -20000.f, 900.f}; } in.vel = {600.f, 0.f, 0.f}; in.pos.x += 10.f; a.Tick(1.f / 60.f, in); for (const Ribbon& r : a.scarf) { for (const Vec3& p : r.p) { worst = std::max(worst, Dist(p, in.pos)); low = std::min(low, p.z - in.pos.z); } } }
		CHECKM(worst < 330.f && low > -1.f, "scarf stays attached (%.0f cm, %.1f)", static_cast<double>(worst), static_cast<double>(low));
	}
	// The six guardians of the Orchard, the Mirror Coast and Stillwater: as big as their rules say, told apart by outline, and their stances readable.
	{
		constexpr Boss mine[6] = {Boss::Graftmother, Boss::WaxNotary, Boss::Lensmaker, Boss::ReefKnight, Boss::Archivist, Boss::KeeperOfFares};
		std::vector<std::vector<float>> outline;
		for (const Boss b : mine)
		{
			const BossDef& def = GetBoss(b); const FigureDef& d = GetFigure(LookOf(b));
			Animator a; a.Reset(LookOf(b)); PoseInput in; in.main = d.main; in.off = d.off; in.hands = d.hands; Settle(a, in, 1.f);
			float top = 0.f, low = 0.f; std::vector<float> wide(36, 0.f), reach; // left, right and to the front and back, every 40 cm
			const auto Point = [&](const Vec3& w) { top = std::max(top, w.z); low = std::min(low, w.z); reach.push_back(Len2D(w)); const size_t row = static_cast<size_t>(Clamp(w.z / 40.f, 0.f, 11.f)); wide[row] = std::max(wide[row], w.y); wide[row + 12] = std::max(wide[row + 12], -w.y); wide[row + 24] = std::max(wide[row + 24], std::fabs(w.x)); };
			if (d.modelled) { for (const Vec3& w : skin::Points(a)) { Point(w); } }
			else { for (size_t k = 0; k < d.parts.size(); ++k) { for (const MeshPart& p : d.parts[k].parts) { for (const Vec3& v : p.pos) { Point(a.joints[k].Apply(v)); } } } }
			CHECKM(reach.size() > 200, "%s has a body (%zu points)", def.id, reach.size()); if (reach.empty()) { continue; }
			std::sort(reach.begin(), reach.end()); const float body = reach[reach.size() / 2];
			CHECKM(top > def.height * 0.82f && top < def.height * 1.45f && low > -14.f, "%s stands %.0f of %.0f cm, lowest %.0f", def.id, static_cast<double>(top), static_cast<double>(def.height), static_cast<double>(low));
			CHECKM(body > def.radius * 0.3f && body < def.radius * 1.35f, "%s is %.0f of %.0f cm about", def.id, static_cast<double>(body), static_cast<double>(def.radius));
			CHECKM(d.main != Gear::None || b == Boss::KeeperOfFares, "%s holds his own", def.id);
			outline.push_back(wide);
			// Each blow is announced with the body: before the warning is over the hands or the head are somewhere else.
			for (const BossMove& m : def.moves)
			{
				if (m.move.cue == Cue::None) { continue; }
				Animator w; w.Reset(LookOf(b)); in.act = Act::Free; in.move = nullptr; in.t = 0.f; Settle(w, in, 1.f);
				const Vec3 h0 = At(w, Joint::HandR).pos, l0 = At(w, Joint::HandL).pos, c0 = At(w, Joint::Head).pos;
				in.act = Act::Attack; in.move = &m.move; in.hold = m.move.total; in.t = 0.f;
				const float first = m.move.strikes.empty() ? m.move.total * 0.5f : m.move.FirstHit();
				while (in.t < first * 0.6f) { in.t += 1.f / 60.f; w.Tick(1.f / 60.f, in); }
				const float moved = Dist(h0, At(w, Joint::HandR).pos) + Dist(l0, At(w, Joint::HandL).pos) + Dist(c0, At(w, Joint::Head).pos);
				CHECKM(moved > 40.f, "%s gives %s away by %.0f cm", def.id, m.move.id, static_cast<double>(moved));
				in.act = Act::Free; in.move = nullptr; in.t = 0.f;
			}
		}
		float least = 1e9f; size_t pi = 0, pj = 0;
		for (size_t i = 0; i < outline.size(); ++i) { for (size_t j = i + 1; j < outline.size(); ++j) { float sum = 0.f; for (size_t k = 0; k < 36; ++k) { sum += std::fabs(outline[i][k] - outline[j][k]); } if (sum < least) { least = sum; pi = i; pj = j; } } }
		CHECKM(least > 140.f, "no two of the six share an outline (closest %zu and %zu: %.0f cm)", pi, pj, static_cast<double>(least));
		// What a stance says must be seen in the hands or in the feet.
		const auto Pose = [](Boss b, int stance) { Animator a; const FigureDef& d = GetFigure(LookOf(b)); a.Reset(LookOf(b)); PoseInput in; in.main = d.main; in.off = d.off; in.hands = d.hands; in.stance = stance; Settle(a, in, 1.f); return a; };
		const auto Apart = [](const Animator& a, const Animator& b) { float sum = 0.f; for (const Joint k : {Joint::HandL, Joint::HandR, Joint::FootL, Joint::FootR, Joint::Head}) { sum += Dist(At(a, k).pos, At(b, k).pos); } return sum; };
		const Animator cut = Pose(Boss::WaxNotary, 3), press = Pose(Boss::WaxNotary, 4), read = Pose(Boss::WaxNotary, 5);
		CHECKM(Apart(cut, press) > 60.f && Apart(press, read) > 60.f && Apart(cut, read) > 60.f, "three clauses, three stances (%.0f %.0f %.0f)", static_cast<double>(Apart(cut, press)), static_cast<double>(Apart(press, read)), static_cast<double>(Apart(cut, read)));
		CHECKM(Apart(Pose(Boss::KeeperOfFares, 0), Pose(Boss::KeeperOfFares, 1)) > 50.f && Apart(Pose(Boss::ReefKnight, 0), Pose(Boss::ReefKnight, 2)) > 40.f, "shut hands and a held foot are seen");
	}
	for (int f = 0; f <= static_cast<int>(Foe::Copy); ++f) { const FigureDef& d = GetFigure(LookOf(static_cast<Foe>(f))); CHECKM(d.modelled || d.Triangles() > 200, "foe %d has a figure", f); }
	CHECK(LookOf(Foe::Musketeer) == Look::Watchman);
	return Done("figure");
}
