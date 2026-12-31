// The skinned bodies on disk: whole files, the skeleton the rules expect, and skin that holds together in the poses of a fight.
// Then what only guardians do: arms that break off, a furnace that opens, a jaw, a tail, things that swing, an anchor chain. And hands on reins.
// Whoever adds a sculpted guardian changes nothing here: every check runs over all bodies there are.
#include "ab/Cast.h"
#include "rig.h"
#include <algorithm>
#include <cstring>
using namespace ab;

struct Sheet { std::string mat; std::vector<Vec3> pos; std::vector<uint8_t> which, much; std::vector<uint32_t> idx; };
struct Skin
{
	std::vector<Frame3> bind;
	std::vector<std::vector<Sheet>> lods;
	size_t bytes = 0;
	bool good = false;
};
/** Reads a body with the same rules as the editor's reader. */
static Skin Read(const std::string& id)
{
	Skin s; const std::string d = ReadAll(std::string(AB_ROOT) + "/Content/Afterbell/Import/People/" + id + ".abm");
	size_t at = 4; bool ok = d.size() > 12 && d.compare(0, 4, "ABM1") == 0; s.bytes = d.size();
	const auto Take = [&](void* to, size_t n) { if (!ok || at + n > d.size()) { ok = false; return; } if (n) { std::memcpy(to, d.data() + at, n); } at += n; };
	const auto One = [&] { uint32_t v = 0; Take(&v, 4); return v; };
	const uint32_t bones = One(), lods = One();
	if (!ok || bones > 64 || lods > 6) { return s; }
	for (uint32_t i = 0; i < bones; ++i) { float f[12] = {}; Take(f, sizeof f); s.bind.push_back({{{f[3], f[4], f[5]}, {f[6], f[7], f[8]}, {f[9], f[10], f[11]}}, {f[0], f[1], f[2]}}); }
	for (uint32_t l = 0; l < lods && ok; ++l)
	{
		s.lods.emplace_back();
		const uint32_t n = One();
		for (uint32_t k = 0; k < n && ok; ++k)
		{
			Sheet q; const uint32_t letters = One(); if (letters > 64) { ok = false; break; }
			q.mat.resize(letters); Take(q.mat.data(), letters);
			const uint32_t points = One(), corners = One(); if (points > 1000000 || corners > 6000000) { ok = false; break; }
			q.pos.resize(points); Take(q.pos.data(), points * 12); at += points * (12 + 8 + 1);
			q.which.resize(points * 4); Take(q.which.data(), points * 4); q.much.resize(points * 4); Take(q.much.data(), points * 4);
			q.idx.resize(corners); Take(q.idx.data(), corners * 4);
			s.lods.back().push_back(std::move(q));
		}
	}
	s.good = ok && at == d.size() && !s.lods.empty();
	return s;
}
static size_t Triangles(const std::vector<Sheet>& l) { size_t n = 0; for (const Sheet& q : l) { n += q.idx.size() / 3; } return n; }
using Pose = std::array<Frame3, kGiantBones>;
static Pose Bind(const Skin& s) { Pose p; p.fill(s.bind[static_cast<size_t>(Joint::Chest)]); for (size_t i = 0; i < s.bind.size(); ++i) { p[static_cast<size_t>(GiantBone(static_cast<int>(i)))] = s.bind[i]; } HalfBones(p); return p; }
/** Everyone with a guardian's skeleton and a body on disk. */
static std::vector<Look> Guardians() { std::vector<Look> all; for (int l = 0; l < kLooks; ++l) { const FigureDef& d = GetFigure(static_cast<Look>(l)); if (d.giant && d.modelled) { all.push_back(static_cast<Look>(l)); } } return all; }
/** Where the skin lies, the way the engine works it out. In the size of the file. */
static std::vector<Vec3> Wear(const Sheet& q, const Pose& bind, const Pose& now)
{
	std::vector<Vec3> out(q.pos.size());
	for (size_t i = 0; i < q.pos.size(); ++i) { for (size_t k = 0; k < 4; ++k) { const uint8_t w = q.much[i * 4 + k]; if (w) { const size_t b = q.which[i * 4 + k]; out[i] += now[b].Apply(bind[b].Inv(q.pos[i])) * (static_cast<float>(w) / 255.f); } } }
	return out;
}
static void Settle(Animator& a, PoseInput in, float seconds) { const float t = in.t; for (float s = 0.f; s < seconds; s += 1.f / 60.f) { in.t = std::max(0.f, t - seconds + s); a.Tick(1.f / 60.f, in); } in.t = t; a.Tick(1.f / 60.f, in); }
static Vec3 In(const Frame3& f, const Vec3& p) { return f.Inv(p); }

static void Files()
{
	const std::string room = std::string(AB_ROOT) + "/Content/Afterbell/Import/People/", shared = ReadAll(room + "people.json");
	for (int l = 0; l < kLooks; ++l)
	{
		const FigureDef& d = GetFigure(static_cast<Look>(l));
		if (!d.modelled) { continue; }
		const Skin s = Read(d.id);
		CHECKM(s.good, "%s can be read to its last byte", d.id);
		if (!s.good) { continue; }
		// A guardian on whom nothing swings may leave out the bones for it. One of the far shore brings the surfaces that only he wears.
		const bool swings = d.giant && d.hang[0].on != Joint::Count; const std::string cloth = shared + (FarGuardian(static_cast<Look>(l)) ? ReadAll(room + "rows/" + d.id + ".json") : "");
		const int main = d.mount ? kHorseBones : !d.giant ? kMainBones : swings || s.bind.size() > static_cast<size_t>(kGiantFew) ? kGiantMain : kGiantFew, all = d.mount ? kHorseBones : d.giant ? kGiantBones : kBones;
		CHECKM(static_cast<int>(s.bind.size()) == main, "%s has %zu bones, not %d", d.id, s.bind.size(), main);
		bool sums = true, bones = true, corners = true, known = true, thinner = true; size_t before = 1u << 30;
		for (const std::vector<Sheet>& lod : s.lods)
		{
			for (const Sheet& q : lod)
			{
				const bool own = q.mat == std::string("Skin_") + d.id || q.mat == std::string("Eye_") + d.id;
				known &= own ? !ReadAll(room + "T_" + q.mat + "_C.jpg").empty() : cloth.find("\"" + q.mat + "\"") != std::string::npos;
				for (size_t i = 0; i < q.pos.size(); ++i) { int sum = 0; for (size_t k = 0; k < 4; ++k) { sum += q.much[i * 4 + k]; bones &= q.which[i * 4 + k] < all; } sums &= sum == 255; }
				for (const uint32_t i : q.idx) { corners &= i < q.pos.size(); }
			}
			thinner &= Triangles(lod) < before; before = Triangles(lod);
		}
		CHECKM(sums && bones && corners, "%s: every point hangs from its bones with all its weight", d.id);
		CHECKM(known, "%s wears only surfaces that people.json or a row of its own describes", d.id); CHECKM(thinner, "%s gets lighter with distance", d.id);
		if (!d.giant) { continue; }
		CHECKM(s.lods.size() >= 3 && Triangles(s.lods[0]) > 80000 && Triangles(s.lods[2]) < 50000 && s.bytes < 9500000, "%s: %zu levels, %zu to %zu triangles, %zu bytes", d.id, s.lods.size(), Triangles(s.lods[0]), Triangles(s.lods.back()), s.bytes);
	}
}

/** The file and the rules must agree on every hinge, or a jaw would open beside the face. */
static void Hinges()
{
	const std::vector<Look> all = Guardians();
	for (const Look l : {Look::AntlerKing, Look::PorcelainRegent, Look::KeelEater, Look::KilnSaint, Look::GateSculptor}) { CHECKM(std::find(all.begin(), all.end(), l) != all.end(), "%s is a modelled guardian", GetFigure(l).id); }
	std::string rigid; for (int l = static_cast<int>(Look::LockWarden); l <= static_cast<int>(Look::KeeperOfFares); ++l) { if (!GetFigure(static_cast<Look>(l)).modelled) { rigid += std::string(rigid.empty() ? "" : ", ") + GetFigure(static_cast<Look>(l)).id; } }
	std::printf("  %zu sculpted guardians. Still built from rigid parts: %s\n", all.size(), rigid.empty() ? "nobody" : rigid.c_str());
	for (const Look l : all)
	{
		const FigureDef& d = GetFigure(l); const Skin s = Read(d.id);
		if (!s.good) { continue; }
		const Pose b = Bind(s);
		const auto At = [&](Joint j) -> const Frame3& { for (int i = 0; i < kGiantBones; ++i) { if (BoneJoint(i) == j) { return b[static_cast<size_t>(i)]; } } return b[0]; };
		float off = 0.f;
		const auto Far = [&off](float a, float c) { off = std::max(off, std::fabs(a - c)); };
		Far(Dist(At(Joint::ArmR).pos, At(Joint::ForeR).pos), d.p.upper); Far(Dist(At(Joint::ForeR).pos, At(Joint::HandR).pos), d.p.fore); Far(Dist(At(Joint::LegL).pos, At(Joint::ShinL).pos), d.p.thigh); Far(Dist(At(Joint::ShinL).pos, At(Joint::FootL).pos), d.p.shin);
		CHECKM(off < 1.f, "%s: limbs are as long as the rules think (%.2f cm off)", d.id, static_cast<double>(off));
		off = 0.f;
		if (Dot(d.jaw, d.jaw) > 0.f) { off = std::max(off, Dist(In(At(Joint::Head), At(Joint::Jaw).pos), d.jaw)); }
		// Back and Tail are no bones of a body: they are places on the chest and the pelvis.
		const auto On = [&](Joint j) -> Frame3 { return j == Joint::Back ? Frame3{At(Joint::Chest).m, At(Joint::Chest).Apply(kBackAt)} : j == Joint::Tail ? At(Joint::Pelvis) : At(j); };
		if (Dot(d.lid, d.lid) > 0.f) { off = std::max({off, Dist(In(On(d.lidOn[1]), At(Joint::LidR).pos), d.lid), Dist(In(On(d.lidOn[0]), At(Joint::LidL).pos), {d.lid.x, -d.lid.y, d.lid.z})}); }
		if (d.links[0] > 0.f) { off = std::max({off, Dist(In(At(Joint::Pelvis), At(Joint::Tail1).pos), d.tail), std::fabs(Dist(At(Joint::Tail1).pos, At(Joint::Tail2).pos) - d.links[0]), std::fabs(Dist(At(Joint::Tail2).pos, At(Joint::Tail3).pos) - d.links[1])}); }
		if (d.arms > 2) { for (int k = 0; k < 2; ++k) { off = std::max(off, Dist(In(At(Joint::Chest), At(k ? Joint::ArmR3 : Joint::ArmR2).pos), {d.more[k].x, d.p.shoulderW + d.more[k].y, d.p.shoulderZ + d.more[k].z})); } }
		CHECKM(off < 1.5f, "%s: hinges sit where the rules turn them (%.2f cm off)", d.id, static_cast<double>(off));
		off = 0.f; float lean = 0.f;
		for (int i = 0; i < kHangs && d.hang[static_cast<size_t>(i)].on != Joint::Count; ++i)
		{
			const Hanging& h = d.hang[static_cast<size_t>(i)]; const Frame3& f = At(HangJoint(i));
			off = std::max(off, Dist(f.pos, h.after < 0 ? On(h.on).Apply(h.at) : At(HangJoint(h.after)).Apply({0.f, 0.f, -d.hang[static_cast<size_t>(h.after)].length})));
			lean = std::max(lean, 1.f - f.m.z.z);
		}
		CHECKM(off < 1.5f && lean < 0.002f, "%s: what swings hangs straight down from its hooks (%.2f cm off, %.4f aslant)", d.id, static_cast<double>(off), static_cast<double>(lean));
		// What hangs from a bone that only some have is moved by the rules, and the rules move nothing that is not there.
		bool used[kGiantBones] = {}; for (const Sheet& q : s.lods[0]) { for (size_t i = 0; i < q.which.size(); ++i) { if (q.much[i] > 0 && q.which[i] < kGiantBones) { used[q.which[i]] = true; } } }
		std::string idle, lost; int extra = 0;
		for (int i = 0; i < kGiantBones; ++i)
		{
			const Joint j = BoneJoint(i); const int swings = i - (kGiantBones - kHangs); bool moved = false;
			if (swings >= 0) { moved = d.hang[static_cast<size_t>(swings)].on != Joint::Count; }
			else if (j == Joint::Jaw) { moved = Dot(d.jaw, d.jaw) > 0.f; }
			else if (j == Joint::LidL || j == Joint::LidR) { moved = Dot(d.lid, d.lid) > 0.f; }
			else if (j == Joint::Tail1 || j == Joint::Tail2 || j == Joint::Tail3) { moved = d.links[0] > 0.f; }
			else { continue; }
			extra += used[i]; if (used[i] && !moved) { idle += std::string(" ") + BoneName(i); } if (!used[i] && moved) { lost += std::string(" ") + BoneName(i); }
		}
		CHECKM(idle.empty() && lost.empty(), "%s: %d bones of his own. The rules do not move:%s. Nothing hangs from:%s", d.id, extra, idle.c_str(), lost.c_str());
		// Its size on screen fits the size it is fought at.
		float top = 0.f, low = 0.f, wide = 0.f, crown = At(Joint::Head).pos.z * d.scale;
		for (const Sheet& q : s.lods[0]) { for (const Vec3& p : q.pos) { top = std::max(top, p.z * d.scale); low = std::min(low, p.z * d.scale); wide = std::max(wide, std::fabs(p.y) * d.scale); } }
		float height = 0.f, radius = 0.f; for (int k = 0; k < kBosses; ++k) { if (LookOf(static_cast<Boss>(k)) == l) { height = GetBoss(static_cast<Boss>(k)).height; radius = GetBoss(static_cast<Boss>(k)).radius; } }
		CHECKM(top > height * 0.8f && crown < height * 1.02f && low > -8.f && wide > radius * 0.65f, "%s stands %.0f cm tall with the head at %.0f, for a body of %.0f in the rules (lowest %.1f, half width %.0f)", d.id, static_cast<double>(top), static_cast<double>(crown), static_cast<double>(height), static_cast<double>(low), static_cast<double>(wide));
	}
}

/** One guardian in a fight that is not simulated: the same way from the rules to the pose as in the game. */
struct Part
{
	Fighter f; BossFight fight; Vec3 pos;
	Part(Look l) { for (int b = 0; b < kBosses; ++b) { if (LookOf(static_cast<Boss>(b)) == l) { f.boss = fight.id = static_cast<Boss>(b); } } f.kind = Foe::Boss; f.act = Act::Free; }
	void Do(Act a, float t, float hold = 0.f, const Move* m = nullptr) { f.act = a; f.t = t; f.hold = hold; f.mv = m; }
	const std::vector<BossMove>& Moves() const { return GetBoss(f.boss).moves; }
	PoseInput In() const { PoseInput p = PoseOf(f, &fight); p.pos = pos; return p; }
};
/** Every pose worth a look: the warning and the blow of each move, the stances only he takes, and all doors open. */
static std::vector<std::pair<std::string, PoseInput>> Poses(Look l, const FigureDef& d)
{
	std::vector<std::pair<std::string, PoseInput>> out; Part p(l);
	const auto Arms = [&](const PoseInput& in) { Animator a; a.Reset(l, &d); Settle(a, in, 1.2f); std::vector<Vec3> v; for (const Joint j : {Joint::HandL, Joint::HandR, Joint::Grip, Joint::FootL, Joint::FootR}) { v.push_back(a.World(j).pos); v.push_back(a.World(j).m.x * 40.f); } return v; };
	out.push_back({"idle", p.In()}); const std::vector<Vec3> plain = Arms(p.In());
	for (p.fight.pose = 1; p.fight.pose < 8; ++p.fight.pose) { const std::vector<Vec3> now = Arms(p.In()); float most = 0.f; for (size_t i = 0; i < now.size(); ++i) { most = std::max(most, Dist(now[i], plain[i])); } if (most > 4.f) { out.push_back({"stance " + std::to_string(p.fight.pose), p.In()}); } }
	p.fight.pose = 0; if (Dot(d.lid, d.lid) > 0.f) { p.fight.vent = p.fight.floor = 1.f; out.push_back({"open", p.In()}); p.fight.vent = p.fight.floor = 0.f; }
	p.f.vel = {190.f * d.scale, 0.f, 0.f}; out.push_back({"walk", p.In()}); p.f.vel = {};
	for (const BossMove& m : p.Moves()) { p.Do(Act::Attack, m.move.FirstHit() * 0.7f, 0.f, &m.move); out.push_back({std::string(m.move.id) + " warning", p.In()}); p.f.t = m.move.FirstHit() + 0.05f; out.push_back({std::string(m.move.id) + " blow", p.In()}); }
	p.fight.vent = 1.f; p.Do(Act::Exposed, 1.f, 3.f); out.push_back({"exposed", p.In()});
	return out;
}

/** The share of edges that grow far beyond their length at rest, in percent. */
static float Torn(const std::vector<Sheet>& sheets, const Pose& bind, const Pose& now, float& low)
{
	size_t torn = 0, edges = 0;
	for (const Sheet& q : sheets)
	{
		const std::vector<Vec3> v = Wear(q, bind, now);
		for (const Vec3& x : v) { low = std::min(low, x.z); }
		for (size_t i = 0; i + 2 < q.idx.size(); i += 3) { for (size_t k = 0; k < 3; ++k) { const uint32_t x = q.idx[i + k], y = q.idx[i + (k + 1) % 3]; ++edges; torn += Dist(v[x], v[y]) > Dist(q.pos[x], q.pos[y]) * 1.7f + 2.5f; } }
	}
	return 100.f * static_cast<float>(torn) / static_cast<float>(edges);
}
/** Skin that tears or folds shows as edges that grow far beyond their length at rest. */
static void Stretch()
{
	for (const Look l : Guardians())
	{
		const FigureDef& d = GetFigure(l); const Skin s = Read(d.id);
		if (!s.good) { continue; }
		const Pose bind = Bind(s);
		const std::vector<std::pair<std::string, PoseInput>> poses = Poses(l, d);
		float worst = 0.f, low = 0.f, thin = 0.f; std::string where, deep, afar;
		for (const auto& p : poses)
		{
			Animator a; a.Reset(l); Settle(a, p.second, 1.2f);
			Pose now; a.Bones(now); for (Frame3& f : now) { f.pos = f.pos * (1.f / d.scale); }
			float deepest = 0.f; const float share = Torn(s.lods[0], bind, now, deepest); if (deepest < low) { low = deepest; deep = p.first; }
			if (share > worst) { worst = share; where = p.first; }
			for (size_t k = 1; k < s.lods.size(); ++k) { float dummy = 0.f; const float more = Torn(s.lods[k], bind, now, dummy); if (more > thin) { thin = more; afar = p.first + " at level " + std::to_string(k); } }
		}
		// The measure must be able to fail: with the bones in the wrong order it has to cry out.
		{ Animator a; a.Reset(l); Settle(a, poses[0].second, 0.5f); Pose now; a.Bones(now); for (Frame3& f : now) { f.pos = f.pos * (1.f / d.scale); } std::reverse(now.begin(), now.begin() + kGiantFew); float dummy = 0.f; const float bad = Torn(s.lods[0], bind, now, dummy); CHECKM(bad > 0.32f, "%s: a wrong skeleton shows (%.2f%%)", d.id, static_cast<double>(bad)); }
		CHECKM(worst < 0.22f, "%s: skin holds together in %zu poses (%.2f%% of the edges tear in %s)", d.id, poses.size(), static_cast<double>(worst), where.c_str());
		CHECKM(thin < 0.7f, "%s: and so do the levels for a distance (%.2f%% in %s)", d.id, static_cast<double>(thin), afar.c_str());
		CHECKM(low > -8.f, "%s stays above the floor (%.1f in %s)", d.id, static_cast<double>(low), deep.c_str());
		std::printf("  %s: at worst %.2f%% of the edges stretch (%s), lowest point %.1f (%s)\n", d.id, static_cast<double>(worst), where.c_str(), static_cast<double>(low), deep.c_str());
	}
}

static float Turned(const Mat3& a, const Mat3& b) { return std::acos(Clamp((Dot(a.x, b.x) + Dot(a.y, b.y) + Dot(a.z, b.z) - 1.f) * 0.5f, -1.f, 1.f)) / kDeg; }
static void Parts()
{
	// The Regent's arms break one pair at a time, fall, lie there and fly home.
	{
		const FigureDef& d = GetFigure(Look::PorcelainRegent); Animator a; a.Reset(Look::PorcelainRegent); PoseInput in; in.main = d.main; in.off = d.off; in.hands = d.hands; in.pos = {300.f, 100.f, 50.f}; in.yaw = 70.f;
		Settle(a, in, 0.5f); CHECK(!a.Shed(0) && !a.Shed(1) && !a.Shed(2));
		const Joint hands[3] = {Joint::HandR, Joint::HandR2, Joint::HandR3}, elbows[3][2] = {{Joint::ArmR, Joint::ForeR}, {Joint::ArmR2, Joint::ForeR2}, {Joint::ArmR3, Joint::ForeR3}};
		for (const int pair : {2, 1, 0})
		{
			in.arms[pair] = 0.f; Settle(a, in, 2.5f);
			for (int k = 0; k < 3; ++k)
			{
				CHECKM(a.Shed(k) == (k >= pair), "pair %d is %s while pair %d is broken", k, a.Shed(k) ? "off" : "on", pair);
				const float z = a.World(hands[k]).pos.z - in.pos.z, gap = std::fabs(Dist(a.World(elbows[k][0]).pos, a.World(elbows[k][1]).pos) - d.p.upper * d.scale);
				if (k >= pair) { CHECKM(z > -5.f && z < 60.f, "a broken forearm lies on the floor (%.0f)", static_cast<double>(z)); } else { CHECKM(gap < 1.f, "a whole arm keeps its elbow (%.1f)", static_cast<double>(gap)); }
			}
		}
		for (float& v : in.arms) { v = 1.f; }
		Settle(a, in, 1.6f); float gap = 0.f; for (int k = 0; k < 3; ++k) { CHECK(!a.Shed(k)); gap = std::max(gap, std::fabs(Dist(a.World(elbows[k][0]).pos, a.World(elbows[k][1]).pos) - d.p.upper * d.scale)); }
		CHECKM(gap < 1.f, "the arms are whole again (%.1f)", static_cast<double>(gap));
	}
	// The Saint's furnace: shut when cool, ajar as he heats up, wide open when he can be hurt.
	{
		Duel duel; Fighter f; f.boss = Boss::KilnSaint; f.kind = Foe::Boss; f.act = Act::Free; BossFight fight; fight.id = Boss::KilnSaint;
		const auto Open = [&] { PoseInput in = PoseOf(f, &fight); Animator a; a.Reset(Look::KilnSaint); Settle(a, in, 1.5f); return Turned(a.World(Joint::Chest).m, a.World(Joint::LidR).m); };
		const float cool = Open(); fight.heat = 90.f; const float hot = Open(); f.act = Act::Exposed; f.t = 1.f; f.hold = 3.f; const float bare = Open();
		CHECKM(cool < 1.f && hot > 30.f && hot < 75.f && bare > 105.f, "the doors stand at %.0f, %.0f and %.0f degrees", static_cast<double>(cool), static_cast<double>(hot), static_cast<double>(bare));
	}
	// The Keel Eater gapes before he bites, and his tail swings when he does.
	{
		const FigureDef& d = GetFigure(Look::KeelEater); PoseInput in; in.main = d.main; in.hands = d.hands; Animator a; a.Reset(Look::KeelEater); Settle(a, in, 1.f);
		const float rest = Turned(a.World(Joint::Head).m, a.World(Joint::Jaw).m); const Move* bite = nullptr; const Move* lash = nullptr;
		for (const BossMove& m : GetBoss(Boss::KeelEater).moves) { if (!std::strcmp(m.move.id, "keel_bite")) { bite = &m.move; } if (!std::strcmp(m.move.id, "keel_tail")) { lash = &m.move; } }
		CHECK(bite && lash); if (!bite || !lash) { return; }
		in.act = Act::Attack; in.move = bite; float wide = 0.f, shut = 90.f;
		for (float t = 0.f; t < bite->total; t += 1.f / 60.f) { in.t = t; a.Tick(1.f / 60.f, in); const float g = Turned(a.World(Joint::Head).m, a.World(Joint::Jaw).m); if (t < bite->FirstHit()) { wide = std::max(wide, g); } else if (t > bite->LastHit()) { shut = std::min(shut, g); } }
		CHECKM(rest < 9.f && wide > 26.f && shut < 12.f, "his jaw stands at %.0f, opens to %.0f and closes to %.0f degrees", static_cast<double>(rest), static_cast<double>(wide), static_cast<double>(shut));
		in.move = lash; float lo = 1e9f, hi = -1e9f, sunk = 1e9f, one = 180.f, other = -180.f; for (float t = 0.f; t < lash->total; t += 1.f / 60.f) { in.t = t; a.Tick(1.f / 60.f, in); const Frame3 tip = a.World(Joint::Tail3); const Vec3 end = tip.Apply({0.f, 0.f, -d.links[2] * d.scale}); lo = std::min(lo, end.y); hi = std::max(hi, end.y); sunk = std::min(sunk, end.z); const Frame3 hips = a.World(Joint::Pelvis); const Vec3 from = hips.m.Inv(end - a.World(Joint::Tail1).pos); const float bend = std::atan2(from.y, -from.x) / kDeg; one = std::min(one, bend); other = std::max(other, bend); }
		CHECKM(hi - lo > 200.f && sunk > 0.f, "his tail sweeps %.0f cm and stays off the floor (%.0f)", static_cast<double>(hi - lo), static_cast<double>(sunk));
		CHECKM(other - one > 70.f, "it lashes by itself, from %.0f to %.0f degrees against his hips", static_cast<double>(one), static_cast<double>(other));
	}
	// The Sculptor drives his chisel with the left hand and his hammer with the right.
	{
		Fighter f; f.boss = Boss::GateSculptor; f.kind = Foe::Boss; f.act = Act::Attack; BossFight fight; fight.id = Boss::GateSculptor; int seen = 0;
		for (const BossMove& m : GetBoss(Boss::GateSculptor).moves)
		{
			const bool chisel = !std::strcmp(m.move.id, "sculptor_chisel"), hammer = !std::strcmp(m.move.id, "sculptor_hammer"); if (!chisel && !hammer) { continue; }
			++seen; f.mv = &m.move; f.t = 0.f; PoseInput in = PoseOf(f, &fight); Animator a; a.Reset(Look::GateSculptor); float l = -1e9f, r = -1e9f;
			for (; f.t < m.move.LastHit() + 0.1f; f.t += 1.f / 60.f) { in = PoseOf(f, &fight); a.Tick(1.f / 60.f, in); if (f.t > m.move.FirstHit()) { l = std::max(l, a.World(Joint::HandL).pos.x); r = std::max(r, a.World(Joint::HandR).pos.x); } }
			CHECKM(chisel ? l > r + 70.f && l > 130.f : r > 60.f, "%s: left hand reaches %.0f, right hand %.0f", m.move.id, static_cast<double>(l), static_cast<double>(r));
			CHECK(in.main == Gear::MasonHammer && in.off == Gear::MasonChisel);
		}
		CHECK(seen == 2);
	}
}

/** Fists on the reins: thumbs up, wrists in line with the forearm, the rein under the little finger, and room between them. */
static void ReinHands()
{
	for (int who = 0; who < kMounts; ++who) for (const float pace : {0.f, 170.f, 1300.f})
	{
		HorseRig h; h.Reset(static_cast<Mount>(who)); HorseInput hi; hi.pace = pace; hi.ridden = true; Animator a; a.Reset(Look::Ren); PoseInput in; in.gait = Gait::Ride; in.main = Gear::None; in.armed = false; in.horse = &h;
		float thumb = 1.f, wrist = 1.f, apart = 0.f, room = 1e9f;
		for (int i = 0; i < 360; ++i)
		{
			hi.pos.x += pace / 120.f; h.Tick(1.f / 120.f, hi); in.pos = hi.pos; in.vel = {pace, 0.f, 0.f}; in.gaitT += 1.f / 120.f; a.Tick(1.f / 120.f, in);
			if (i < 120) { continue; }
			for (const bool left : {true, false}) { const Frame3 hand = a.World(left ? Joint::HandL : Joint::HandR), fore = a.World(left ? Joint::ForeL : Joint::ForeR); thumb = std::min(thumb, hand.m.y.z * (left ? 1.f : -1.f)); wrist = std::min(wrist, Dot(hand.m.z, fore.m.z)); apart = std::max(apart, Dist(a.Rein(left), hand.pos)); }
			room = std::min(room, Dist(a.World(Joint::HandL).Apply({-4.f, 0.f, -8.f}), a.World(Joint::HandR).Apply({-4.f, 0.f, -8.f})));
		}
		CHECKM(thumb > 0.75f && wrist > 0.55f && apart < 14.f && room > 9.f, "on %s at %.0f his thumbs point up (%.2f), his wrists are straight (%.2f), the rein is in the fist (%.0f cm) and the fists do not touch (%.0f cm)", GetMount(static_cast<Mount>(who)).name, static_cast<double>(pace), static_cast<double>(thumb), static_cast<double>(wrist), static_cast<double>(apart), static_cast<double>(room));
	}
}
/** A bow or a musket needs both hands: while it is aimed or loaded in the saddle neither fist may be pulled to the reins. */
static void Loose()
{
	for (const Weapon w : {Weapon::HushBow, Weapon::GateMusket})
	{
		const auto Hands = [w](bool rides, Act act) {
			HorseRig h; h.Reset(Mount::Sable); HorseInput hi; hi.ridden = true; Animator a; a.Reset(Look::Ren); std::vector<Vec3> at;
			PoseInput in; in.main = static_cast<Gear>(w); in.hands = GetWeapon(w).hands; in.act = act; in.aim.style = GetRanged(w).style; in.aim.up = 1.f; in.aim.pull = 1.f; in.aim.load = 0.5f; in.aim.stage = 1;
			if (rides) { in.gait = Gait::Ride; in.horse = &h; }
			for (int i = 0; i < 180; ++i) { h.Tick(1.f / 60.f, hi); in.gaitT += 1.f / 60.f; in.t += 1.f / 60.f; a.Tick(1.f / 60.f, in); }
			const Frame3 chest = a.World(Joint::Chest); for (const Joint j : {Joint::HandL, Joint::HandR}) { at.push_back(chest.Inv(a.World(j).pos)); } return at; };
		for (const Act act : {Act::Aim, Act::Reload})
		{
			const std::vector<Vec3> foot = Hands(false, act), up = Hands(true, act), reins = Hands(true, Act::Free);
			const float off = std::max(Dist(foot[0], up[0]), Dist(foot[1], up[1])), away = std::max(Dist(reins[0], up[0]), Dist(reins[1], up[1]));
			// A gun is loaded a little differently up there, the butt on the saddle.
			CHECKM(off < (act == Act::Aim ? 6.f : 26.f) && away > 15.f, "%s in the saddle, act %d: his hands are %.1f cm from where they are on foot and %.0f from the reins", GetWeapon(w).name, static_cast<int>(act), static_cast<double>(off), static_cast<double>(away));
		}
	}
}
/** One idea of a left hand that leads: with two blades it swings its own, with one the weapon is in it. Whoever loads a gun does the same. */
static void Lefty()
{
	const Move &cut = GetWeapon(Weapon::Refrain).light[0], *stab = nullptr;
	for (const BossMove& m : GetBoss(Boss::GateSculptor).moves) { if (m.move.clip == Clip::Thrust) { stab = &m.move; } }
	CHECK(stab); if (!stab) { return; }
	for (const Move* m : {&cut, stab})
	{
		for (const int hands : {1, 3})
		{
			for (const bool left : {false, true})
			{
				Animator a; a.Reset(Look::Ren); PoseInput in; in.main = Gear::Refrain; in.off = hands == 3 ? Gear::Refrain : Gear::None; in.hands = hands; in.act = Act::Attack; in.move = m; in.lefty = left;
				for (; in.t < m->LastHit() + 0.05f; in.t += 1.f / 60.f) { a.Tick(1.f / 60.f, in); }
				const Vec3 l = a.World(Joint::HandL).pos, r = a.World(Joint::HandR).pos, main = a.World(Joint::Grip).pos; const float ahead = left ? l.x - r.x : r.x - l.x, held = Dist(main, left && hands == 1 ? l : r);
				CHECKM(ahead > 15.f && held < 12.f, "%s with %d hands, %s: that hand is %.0f cm ahead, the weapon %.1f from the hand that should hold it", m->id, hands, left ? "left" : "right", static_cast<double>(ahead), static_cast<double>(held));
			}
		}
	}
}
/** Ren has no finger bones, so the hands are modelled around a handle: no thumb may stick out and no finger may lie open. */
static void Fists()
{
	const Skin s = Read(GetFigure(Look::Ren).id);
	CHECK(s.good); if (!s.good) { return; }
	for (const bool left : {true, false})
	{
		const int bone = static_cast<int>(left ? Joint::HandL : Joint::HandR); const Frame3& f = s.bind[static_cast<size_t>(bone)];
		float thumb = 0.f, finger = 0.f; int n = 0;
		for (const Sheet& q : s.lods[0])
		{
			if (q.mat != "Skin_Ren") { continue; }
			for (size_t i = 0; i < q.pos.size(); ++i)
			{
				if (q.which[i * 4] != bone || q.much[i * 4] < 242) { continue; }
				const Vec3 p = q.pos[i] - f.pos; ++n; thumb = std::max(thumb, Dot(p, f.m.y) * (left ? 1.f : -1.f)); finger = std::max(finger, -Dot(p, f.m.z));
			}
		}
		CHECKM(n > 300 && thumb < 9.f && finger < 14.5f, "Ren's %s hand is closed: the thumb reaches %.1f cm to the side, the fingers %.1f cm down (%d points)", left ? "left" : "right", static_cast<double>(thumb), static_cast<double>(finger), n);
	}
}

static Vec3 End(const Model& m) { const float p = m.rot.pitch * kDeg, y = m.rot.yaw * kDeg; return m.pos + Vec3(std::cos(p) * std::cos(y), std::cos(p) * std::sin(y), std::sin(p)) * (m.scale.x * Cast::kChainRun); }
static void Chains()
{
	CHECK(GetGear(Gear::AnchorChain).Triangles() > 200 && GetGear(Gear::AnchorChain).hi.x > Cast::kChainRun * 0.95f);
	for (const float span : {200.f, 700.f, 1500.f})
	{
		std::vector<Model> m; const Vec3 a(0.f, 0.f, 120.f), b(span, 40.f, 230.f); Cast::Chain(a, b, std::max(1000.f, span * 1.04f), 0.f, 5, m);
		float gap = m.empty() ? 99.f : Dist(m.front().pos, a), low = 1e9f, length = 0.f; for (size_t i = 0; i < m.size(); ++i) { if (i) { gap = std::max(gap, Dist(End(m[i - 1]), m[i].pos)); } low = std::min(low, End(m[i]).z); length += m[i].scale.x * Cast::kChainRun; }
		if (!m.empty()) { gap = std::max(gap, Dist(End(m.back()), b)); }
		CHECKM(gap < 14.f && low > 0.f && length > span && m.size() < 41, "over %.0f cm: %zu pieces, %.0f cm long, gaps of %.1f, lowest %.0f", static_cast<double>(span), m.size(), static_cast<double>(length), static_cast<double>(gap), static_cast<double>(low));
	}
	// In the fight: one from every post to the iron round his chest, until the chain breaks.
	Rig r; r.g.NewGame(); r.Run(0.5f); Cast cast;
	const Vec3 at = r.g.stride.pos + Vec3(700.f, 0.f, 0.f);
	r.d.StartBoss(Boss::KeelEater, at, 180.f, at, 1500.f, false);
	const auto Count = [&cast] { int n = 0; for (const Model& m : cast.models) { n += m.gear && m.mesh == static_cast<int>(Gear::AnchorChain); } return n; };
	for (int i = 0; i < 20; ++i) { cast.Tick(1.f / 60.f, r.g); }
	const Body* body = nullptr; for (const Fighter& f : r.d.foes) { if (f.IsBoss()) { body = cast.Find(Cast::kFoeKey + f.id); } }
	CHECK(body && r.d.boss.chained); if (!body) { return; }
	int posts = 0; float loose = 0.f;
	for (const Prop& p : r.d.props)
	{
		if (p.kind != PropKind::ChainLink) { continue; }
		++posts; float near = 1e9f, held = 1e9f; for (const Model& m : cast.models) { if (m.gear && m.mesh == static_cast<int>(Gear::AnchorChain)) { near = std::min(near, Dist2D(m.pos, p.pos)); held = std::min(held, Dist(End(m), body->anim.World(Joint::Chest).pos)); } }
		loose = std::max({loose, near, held - 60.f});
	}
	CHECKM(posts == 3 && Count() > 8 && loose < 60.f, "%d posts, %d pieces of chain, %.0f cm loose", posts, Count(), static_cast<double>(loose));
	// A post that breaks lets its chain fall. It lies there for a while, on the ground from end to end, and the other two still hold.
	const auto Highest = [&cast](const Vec3& post) { float z = -1e9f; for (const Model& m : cast.models) { if (m.gear && m.mesh == static_cast<int>(Gear::AnchorChain) && Dist2D(m.pos, post) < 90.f) { z = std::max(z, m.pos.z - post.z); } } return z; };
	Prop* first = nullptr; for (Prop& p : r.d.props) { if (p.kind == PropKind::ChainLink && !first) { first = &p; } }
	const int whole = Count(); const float hung = Highest(first->pos); first->alive = false; cast.Tick(1.f / 60.f, r.g);
	CHECKM(Count() > whole * 3 / 4 && Highest(first->pos) > hung - 30.f, "%d pieces of %d right after a post broke, the end at %.0f of %.0f", Count(), whole, static_cast<double>(Highest(first->pos)), static_cast<double>(hung));
	for (int i = 0; i < 90; ++i) { cast.Tick(1.f / 60.f, r.g); }
	CHECKM(Highest(first->pos) < 25.f && Highest(first->pos) > 0.f, "its end lies %.0f cm above the ground", static_cast<double>(Highest(first->pos)));
	r.d.boss.chained = false; for (float t = 0.f; t < Cast::kChainLies + 0.1f; t += 1.f / 60.f) { cast.Tick(1.f / 60.f, r.g); }
	CHECKM(Count() == 0, "%d pieces of chain after it broke", Count());
}

/** The Glass Dancer is all but invisible by the rules of her fight, not by a fault in her body: she is solid again whenever she shows herself. */
static void Glass()
{
	Rig r; r.g.NewGame(); r.Run(0.5f); Cast cast; const Vec3 at = r.g.stride.pos + Vec3(900.f, 0.f, 0.f);
	r.d.StartBoss(Boss::GlassDancer, at, 180.f, at, 1500.f, false);
	Fighter* f = nullptr; for (Fighter& x : r.d.foes) { if (x.IsBoss()) { f = &x; } }
	CHECK(f); if (!f) { return; }
	f->hidden = true; f->reveal = 0.f; for (int i = 0; i < 120; ++i) { cast.Tick(1.f / 60.f, r.g); }
	const Body* b = cast.Find(Cast::kFoeKey + f->id); CHECK(b); if (!b) { return; }
	const float faint = b->fade; f->reveal = 9.f; for (int i = 0; i < 120; ++i) { cast.Tick(1.f / 60.f, r.g); }
	CHECKM(faint < 0.12f && faint > 0.05f && b->fade > 0.98f, "she shows at %.2f while hidden and %.2f when found", static_cast<double>(faint), static_cast<double>(b->fade));
}

/** How far a frame is from three square axes of length one. Skin on a bone that is not would shear. */
static float Askew(const Mat3& m) { return std::max({std::fabs(Len(m.x) - 1.f), std::fabs(Len(m.y) - 1.f), std::fabs(Len(m.z) - 1.f), std::fabs(Dot(m.x, m.y)), std::fabs(Dot(m.y, m.z)), std::fabs(Dot(m.z, m.x))}); }
/** Plays all a guardian can do, move after move, each also cut short, then what is done to him, then his death. `each` sees every frame. */
template <class F> void Through(Look l, const FigureDef& d, Animator& a, const Vec3& pos, F&& each)
{
	Part p(l); p.pos = pos; a.Reset(l, &d);
	const auto Play = [&](float seconds, const std::string& name) { for (float t = 0.f; t < seconds; t += 1.f / 60.f) { p.f.t += 1.f / 60.f; a.Tick(1.f / 60.f, p.In()); each(name, p.f.act); } };
	Play(1.f, "idle");
	for (p.fight.pose = 1; p.fight.pose < 8; ++p.fight.pose) { Play(0.5f, "stance " + std::to_string(p.fight.pose)); }
	p.fight.pose = 0; p.fight.vent = 1.f; Play(1.f, "opened"); p.fight.vent = 0.f; Play(1.f, "shut again");
	for (const float pace : {190.f, 420.f}) { p.f.vel = {pace * d.scale, 0.f, 0.f}; for (float t = 0.f; t < 1.5f; t += 1.f / 60.f) { p.pos.x += p.f.vel.x / 60.f; Play(1.f / 120.f, "walk"); } p.f.vel = {}; Play(0.6f, "standing still again"); }
	for (const BossMove& m : p.Moves())
	{
		p.Do(Act::Attack, 0.f, 0.f, &m.move); Play(m.move.total, m.move.id); p.Do(Act::Free, 0.f); Play(0.6f, std::string("after ") + m.move.id);
		p.Do(Act::Attack, 0.f, 0.f, &m.move); Play((m.move.FirstHit() + m.move.LastHit()) * 0.5f + 0.03f, m.move.id);
		if (d.arms > 2) { p.fight.arm[1] = 0.f; }
		p.Do(Act::Exposed, 0.f, 2.f); Play(1.f, std::string(m.move.id) + " cut short"); p.Do(Act::Free, 0.f); for (float& v : p.fight.arm) { v = 1.f; } Play(1.f, "getting up");
	}
	for (const Act x : {Act::Stagger, Act::GuardBroken, Act::Reel, Act::Lifted}) { for (float hold = 0.6f; hold < 4.f; hold += 0.37f) { p.Do(x, 0.f, hold); Play(hold, "act " + std::to_string(static_cast<int>(x))); p.Do(Act::Free, 0.f); Play(0.3f, "after it"); } }
	p.Do(Act::Dead, 0.f); Play(8.f, "death");
}
/** Every bone, used or not, stays a real frame close to its body, through all moves, cut short or not, and long after death. */
static void Sound()
{
	for (const Look l : Guardians())
	{
		const FigureDef& d = GetFigure(l); Animator a;
		float bent = 0.f, away = 0.f, step = 0.f, flip = 0.f; std::string crooked, jumpy, flipped; bool real = true, have = false; Pose last;
		Through(l, d, a, {2000.f, -900.f, 300.f}, [&](const std::string& act, Act)
		{
			Pose now; a.Bones(now); const Vec3 at = a.World(Joint::Pelvis).pos;
			for (int i = 0; i < kGiantBones; ++i)
			{
				const Frame3& f = now[static_cast<size_t>(i)]; const float far = Dist(f.pos, at); real &= std::isfinite(far) && std::isfinite(Askew(f.m)); away = std::max(away, far);
				if (Askew(f.m) > bent) { bent = Askew(f.m); crooked = std::string(BoneName(i)) + " in " + act; }
			}
			for (int k = 0; k < (d.arms > 2 ? 6 : 2) && have; ++k)
			{
				// A blow may be quick, but an elbow has no business going farther than the shoulder and the hand it hangs between.
				const Joint upper = k < 2 ? (k ? Joint::ArmR : Joint::ArmL) : static_cast<Joint>(static_cast<int>(Joint::ArmL2) + 3 * (k - 2)); int first = 0; while (BoneJoint(first) != upper) { ++first; }
				const auto Went = [&](int i) { return Dist(now[static_cast<size_t>(first + i)].pos, last[static_cast<size_t>(first + i)].pos); };
				if (Went(2) > step) { step = Went(2); jumpy = std::string(BoneName(first + 2)) + " in " + act; }
				const float more = a.Shed(k / 2) ? 0.f : Went(1) - std::max(Went(0), Went(2)); if (more > flip) { flip = more; flipped = std::string(BoneName(first + 1)) + " in " + act; }
			}
			last = now; have = true;
		});
		CHECKM(real && away < 900.f, "%s: no bone is lost, the farthest is %.3g cm away", d.id, static_cast<double>(away));
		CHECKM(bent < 0.01f, "%s: all bones have square axes (%.3f off: %s)", d.id, static_cast<double>(bent), crooked.c_str());
		CHECKM(step < 105.f, "%s: no hand jumps, the longest step in one frame is %.0f cm (%s)", d.id, static_cast<double>(step), jumpy.c_str());
		CHECKM(flip < 50.f, "%s: no elbow changes sides, at most it outruns its arm by %.0f cm (%s)", d.id, static_cast<double>(flip), flipped.c_str());
		std::printf("  %s: farthest bone %.0f, axes %.4f off (%s), longest step of a hand %.0f (%s), of an elbow beyond it %.0f (%s)\n", d.id, static_cast<double>(away), static_cast<double>(bent), crooked.c_str(), static_cast<double>(step), jumpy.c_str(), static_cast<double>(flip), flipped.c_str());
	}
}
/** What swings on the twelve of the far shore, sculpted or not yet: it hangs plumb, moves when he does, comes to rest, and stays out of him and of the floor. */
static void Swings()
{
	for (int n = static_cast<int>(Look::LockWarden); n <= static_cast<int>(Look::KeeperOfFares); ++n)
	{
		const Look l = static_cast<Look>(n); const FigureDef& d = SculptedFigure(l);
		CHECKM(d.giant && d.modelled && FarGuardian(l), "%s can have a sculpted body", d.id);
		int many = 0; bool sane = true; while (many < kHangs && d.hang[static_cast<size_t>(many)].on != Joint::Count) { const Hanging& h = d.hang[static_cast<size_t>(many)]; const float out = Len(h.out); sane &= h.after < many && h.length > 5.f && h.air > 0.f && h.most > 5.f && h.most < 89.f && (out < 0.001f || std::fabs(out - 1.f) < 0.001f); ++many; }
		for (int i = many; i < kHangs; ++i) { sane &= d.hang[static_cast<size_t>(i)].on == Joint::Count; }
		CHECKM(sane, "%s: %d things swing, each with a hook, a length and air", d.id, many);
		if (!many) { continue; }
		const auto Way = [&](const Animator& a, int i) { return a.World(HangJoint(i)).m.z * -1.f; };
		const auto Off = [](const Vec3& x, const Vec3& y) { return std::acos(Clamp(Dot(x, y), -1.f, 1.f)) / kDeg; };
		// Standing: straight down, unless a belly or a knee is in the way.
		Animator a; a.Reset(l, &d); Part p(l); PoseInput in = p.In(); Settle(a, in, 2.f);
		std::vector<Vec3> rest; std::vector<bool> lying; float slant = 0.f;
		for (int i = 0; i < many; ++i) { rest.push_back(Way(a, i)); lying.push_back(a.World(HangJoint(i)).Apply({0.f, 0.f, -d.hang[static_cast<size_t>(i)].length * d.scale}).z < 8.f * d.scale); if (!lying.back()) { slant = std::max(slant, Off(rest.back(), {0.f, 0.f, -1.f})); } }
		float tremble = 0.f; for (int i = 0; i < 60; ++i) { a.Tick(1.f / 60.f, in); for (int k = 0; k < many; ++k) { const Vec3 now = Way(a, k); tremble = std::max(tremble, Off(now, rest[static_cast<size_t>(k)])); rest[static_cast<size_t>(k)] = now; } }
		// Off at a run, and a dead stop.
		std::vector<float> most(static_cast<size_t>(many), 0.f); in.vel = {420.f * d.scale, 0.f, 0.f};
		for (int i = 0; i < 90; ++i) { if (i == 60) { in.vel = {}; } in.pos += in.vel * (1.f / 60.f); a.Tick(1.f / 60.f, in); for (int k = 0; k < many; ++k) { most[static_cast<size_t>(k)] = std::max(most[static_cast<size_t>(k)], Off(Way(a, k), rest[static_cast<size_t>(k)])); } }
		Settle(a, in, 12.f); float still = 0.f; for (int k = 0; k < many; ++k) { if (!lying[static_cast<size_t>(k)]) { still = std::max(still, Off(Way(a, k), rest[static_cast<size_t>(k)])); } }
		const float least = *std::min_element(most.begin(), most.end());
		CHECKM(slant < 24.f && tremble < 0.8f && least > 2.f && most[0] + most[static_cast<size_t>(many) - 1] > 20.f && still < 9.f, "%s: at rest %.0f degrees aslant and trembling by %.2f, swinging at least %.0f, and back within %.1f", d.id, static_cast<double>(slant), static_cast<double>(tremble), static_cast<double>(least), static_cast<double>(still));
		// All he can do.
		float deep = 1e9f, into = 0.f, bent = 0.f, loose = 0.f, wide = 0.f; std::string sunk, inside, broad;
		static constexpr Joint legs[2][3] = {{Joint::LegL, Joint::ShinL, Joint::FootL}, {Joint::LegR, Joint::ShinR, Joint::FootR}}; int near_ = 0, through = 0;
		const Vec3 floor{-700.f, 400.f, 120.f};
		Through(l, d, a, floor, [&](const std::string& act, Act)
		{
			for (int i = 0; i < many; ++i)
			{
				const Hanging& h = d.hang[static_cast<size_t>(i)]; const Frame3 f = a.World(HangJoint(i)), on = h.after < 0 ? a.World(h.on) : a.World(HangJoint(h.after)); const Vec3 end = f.Apply({0.f, 0.f, -h.length * d.scale});
				const Vec3 hook = h.after < 0 ? on.Apply(h.at * d.scale) : on.Apply({0.f, 0.f, -d.hang[static_cast<size_t>(h.after)].length * d.scale});
				bent = std::max(bent, Askew(f.m)); loose = std::max(loose, Dist(f.pos, hook));
				if (end.z - floor.z < deep) { deep = end.z - floor.z; sunk = std::string(JointName(HangJoint(i))) + " in " + act; }
				const float side = -Dot(Way(a, i), on.m.Apply(h.out)); const bool lies = end.z < floor.z + 6.f * d.scale; if (side > into && !lies) { into = side; inside = std::string(JointName(HangJoint(i))) + " in " + act; }
				// Cloth lies on a lifted knee. How deep its end is in the leg, as a share of the way it should keep. At the end of its hook, or on the floor, it cannot get out of the way.
				if (h.clear > 0.f && !lies)
				{
					for (const Joint (&leg)[3] : legs) { for (int k = 0; k < 2; ++k) { const Vec3 p = a.World(leg[k]).pos, bone = a.World(leg[k + 1]).pos - p, off = end - (p + bone * Clamp01(Dot(end - p, bone) / Dot(bone, bone))); if (++near_ && Len(off) < 0.6f * h.clear * d.scale) { ++through; } } }
				}
				const float turn = Off(Way(a, i), on.m.z * -1.f); if (turn > wide + h.most - 75.f && !lies) { wide = turn; broad = std::string(JointName(HangJoint(i))) + " in " + act; }
			}
		});
		CHECKM(deep > 0.f, "%s: nothing that swings goes through the floor (%.1f: %s)", d.id, static_cast<double>(deep), sunk.c_str());
		if (near_) { CHECKM(through * 200 < near_, "%s: cloth keeps out of his legs (inside in %d of %d)", d.id, through, near_); }
		CHECKM(into < 0.02f, "%s: nothing swings into his body (%.2f: %s)", d.id, static_cast<double>(into), inside.c_str());
		CHECKM(bent < 0.01f && loose < 0.1f && wide < 76.f, "%s: it stays on its hooks (%.2f cm, axes %.4f off) and turns no further than %.0f (%s)", d.id, static_cast<double>(loose), static_cast<double>(bent), static_cast<double>(wide), broad.c_str());
		std::printf("  %s: %d swing, %.0f degrees aslant at rest, %.0f to %.0f at a run, up to %.0f in a fight (%s)\n", d.id, many, static_cast<double>(slant), static_cast<double>(least), static_cast<double>(*std::max_element(most.begin(), most.end())), static_cast<double>(wide), broad.c_str());
	}
	// The same swing at any frame rate, and a bell keeps going where paper is long still.
	const auto Fly = [](float rate, float air) { Hanging h; h.air = air; Pendulum p; const Pendulum::Around none; p.Rest(h, {}, 40.f, {0.f, 0.f, -1.f}, {}, none); std::vector<float> way; const int n = static_cast<int>(rate * 2.f); for (int i = 1; i <= n; ++i) { const float t = std::min(static_cast<float>(i) / rate, 0.5f); p.Tick(1.f / rate, h, {300.f * t, 0.f, 0.f}, 40.f, {0.f, 0.f, -1.f}, {}, none, {}); if (i % static_cast<int>(rate / 10.f) == 0) { way.push_back(std::asin(p.dir.x) / kDeg); } } return way; };
	const std::vector<float> slow = Fly(30.f, 0.8f), fast = Fly(120.f, 0.8f), paper = Fly(120.f, 6.f); float apart = 0.f, late = 0.f, calm = 0.f;
	for (size_t i = 0; i < fast.size(); ++i) { apart = std::max(apart, std::fabs(slow[i] - fast[i])); if (i >= 12) { late = std::max(late, std::fabs(fast[i])); calm = std::max(calm, std::fabs(paper[i])); } }
	CHECKM(apart < 6.f && late > 8.f && calm < 3.f, "30 and 120 pictures a second differ by %.1f degrees, the bell still swings by %.0f, the paper by %.1f", static_cast<double>(apart), static_cast<double>(late), static_cast<double>(calm));
}
/** What opens on them tells what the fight is doing. */
static void Signs()
{
	const auto Turn = [](const Animator& a, Joint lid, Joint on) { return Turned(a.World(on).m, a.World(lid).m); };
	{
		// The gate on the Lock Warden's back closes with the one in the arena.
		Rig r; r.g.NewGame(); r.Run(0.5f); r.d.invincible = true; const Vec3 at = r.g.stride.pos + Vec3(900.f, 0.f, 0.f); r.d.StartBoss(Boss::LockWarden, at, 180.f, at, 1500.f, false); r.d.reed.wait = 0.f;
		const FigureDef& d = SculptedFigure(Look::LockWarden); Animator a; a.Reset(Look::LockWarden, &d); float before = 0.f, early = 0.f, late = 180.f; int stage = 0;
		for (int i = 0; i < 60 * 30 && stage < 3; ++i)
		{
			r.Tick(); const Fighter* f = r.d.Find(r.d.boss.fighter); if (!f) { break; }
			a.Tick(1.f / 60.f, PoseOf(*f, &r.d.boss)); const float now = Turn(a, Joint::LidR, Joint::Back); stage = r.d.reed.stage;
			if (stage == 1) { before = std::max(before, now); }
			if (stage == 2 && !r.d.reed.locks.empty()) { const float left = r.d.reed.locks.back().left / r.d.reed.locks.back().full; if (left > 0.7f) { early = std::max(early, now); } if (left < 0.06f) { late = std::min(late, now); } }
		}
		CHECKM(before < 3.f && early > 55.f && late < 25.f, "the leaves on his back stand at %.0f degrees, %.0f when the lock begins to close and %.0f when it shuts", static_cast<double>(before), static_cast<double>(early), static_cast<double>(late));
	}
	{
		// The Keeper of Fares: open palms while the coin travels, then two fists. Both hands do the same.
		Rig r; r.g.NewGame(); r.Run(0.5f); r.d.invincible = true; const Vec3 at = r.g.stride.pos + Vec3(900.f, 0.f, 0.f); r.d.StartBoss(Boss::KeeperOfFares, at, 180.f, at, 1500.f, false); r.d.delta.wait = 0.f;
		const FigureDef& d = SculptedFigure(Look::KeeperOfFares); Animator a; a.Reset(Look::KeeperOfFares, &d); float open = 180.f, shut = 0.f, odd = 0.f; int mode = 0; float since = 0.f;
		// How far the fingers point into the palm, which looks along the hand's -X. Stretched out they go on along the arm, or bend back a little.
		const auto Into = [&a](Joint lid, Joint hand) { const Vec3 v = a.World(hand).m.Inv(a.World(lid).m.z * -1.f); return std::atan2(-v.x, -v.z) / kDeg; };
		for (int i = 0; i < 60 * 40 && shut < 1.f; ++i)
		{
			r.Tick(); const Fighter* f = r.d.Find(r.d.boss.fighter); if (!f) { break; }
			if (r.d.delta.mode != mode) { mode = r.d.delta.mode; since = 0.f; } since += 1.f / 60.f;
			a.Tick(1.f / 60.f, PoseOf(*f, &r.d.boss)); const float now = Into(Joint::LidR, Joint::HandR); odd = std::max(odd, std::fabs(now - Into(Joint::LidL, Joint::HandL)));
			if (mode == 1 && since > 1.f) { open = open > 179.f ? now : std::max(open, now); } if (mode == 2 && since > 1.f && f->act == Act::Free) { shut = now; }
		}
		CHECKM(open < -5.f && open > -40.f && shut > 45.f && shut < 90.f && odd < 0.1f, "his fingers bend into the palm by %.0f degrees while the coin travels and at %.0f when he asks", static_cast<double>(open), static_cast<double>(shut));
	}
	// What opens goes away from the body behind it: the leaves of the gate to the back, shutters and doors to the front.
	for (const Look l : {Look::LockWarden, Look::Lensmaker, Look::KilnSaint})
	{
		const FigureDef& d = FarGuardian(l) ? SculptedFigure(l) : GetFigure(l); Part p(l); Animator a; a.Reset(l, &d); p.fight.vent = 0.f; Settle(a, p.In(), 1.5f); float way[2] = {0.f, 0.f}, apart[2] = {0.f, 0.f};
		const auto Edge = [&](int i) { const Frame3 on = a.World(d.lidOn[i]); return on.m.Inv(a.World(i ? Joint::LidR : Joint::LidL).Apply({0.f, (i ? -20.f : 20.f) * d.scale, 0.f}) - on.pos) * (1.f / d.scale); };
		const Vec3 shut[2] = {Edge(0), Edge(1)}; p.fight.vent = p.fight.floor = 1.f; Settle(a, p.In(), 1.5f); for (int i = 0; i < 2; ++i) { const Vec3 v = Edge(i) - shut[i]; way[i] = l == Look::LockWarden ? -v.x : v.x; apart[i] = i ? v.y : -v.y; }
		CHECKM(way[0] > 15.f && way[1] > 15.f && apart[0] > 15.f && apart[1] > 15.f, "%s: the edges open by %.0f and %.0f cm away from him and by %.0f and %.0f to the sides", d.id, static_cast<double>(way[0]), static_cast<double>(way[1]), static_cast<double>(apart[0]), static_cast<double>(apart[1]));
	}
	// Ears fold back over the skull, on both sides alike.
	{
		const FigureDef& d = SculptedFigure(Look::CaveListener); Part p(Look::CaveListener); Animator a; a.Reset(Look::CaveListener, &d); Settle(a, p.In(), 1.f); const Vec3 out{0.f, 30.f * d.scale, 0.f};
		const auto Tip = [&](bool left) { const Frame3 h = a.World(Joint::Head); return h.m.Inv(a.World(left ? Joint::LidL : Joint::LidR).Apply(left ? out * -1.f : out) - h.pos); };
		const Vec3 up = Tip(false); p.fight.vent = 1.f; Settle(a, p.In(), 1.5f); const Vec3 r = Tip(false), m = Tip(true);
		CHECKM(up.x - r.x > 25.f * d.scale && Dist(r, {m.x, -m.y, m.z}) < 1.f, "its ears go back by %.0f cm, the left within %.1f of the right", static_cast<double>(up.x - r.x), static_cast<double>(Dist(r, {m.x, -m.y, m.z})));
	}
}
/** A flat floor with one thick wall on it. */
struct Yard : IWorldProbe
{
	float wall = 1e9f, top = 0.f;
	RayHit Ray(const Vec3& a, const Vec3& b) const override
	{
		RayHit h; const float z = a.y > wall && a.z >= top ? top : 0.f;
		if (a.z >= z && b.z < z) { h.hit = true; h.pos = {a.x, a.y, z}; h.dist = a.z - z; }
		return h;
	}
	bool Free(const Vec3&, float, float) const override { return true; }
	float Ground(const Vec3&, float) const override { return 0.f; }
};
/** The end of a guardian: he falls in sight, stays broken, and nothing of him hangs in the air. */
static void Endings()
{
	// The fight forgets its arms when he dies. What lies on the floor must not fly back to a dead man.
	{
		Rig r; r.g.NewGame(); r.Run(0.5f); r.d.invincible = true; Cast cast; const Vec3 at = r.g.stride.pos + Vec3(500.f, 0.f, 0.f);
		r.d.StartBoss(Boss::PorcelainRegent, at, 180.f, at, 1500.f, false); const int id = r.d.boss.fighter;
		for (int i = 0; i < 60; ++i) { r.Tick(); cast.Tick(1.f / 60.f, r.g); }
		for (float& v : r.d.boss.arm) { v = 0.f; }
		r.d.boss.timer = 0.f; for (int i = 0; i < 90; ++i) { r.Tick(); cast.Tick(1.f / 60.f, r.g); }
		if (Fighter* f = r.d.Find(id)) { f->hp = 1.f; }
		float seen = 0.f, moved = 0.f, faint = 1.f; Vec3 lay[2]; bool dead = false, whole = false;
		for (int i = 0; i < 60 * 40 && seen < 1.4f; ++i)
		{
			r.d.boss.timer = std::min(r.d.boss.timer, 5.f); r.Fight(); cast.Tick(1.f / 60.f, r.g);
			const Fighter* f = r.d.Find(id); const Body* b = cast.Find(Cast::kFoeKey + id);
			if (dead && !f) { break; }
			if (!f || !b || f->act != Act::Dead) { continue; }
			const Vec3 hands[2] = {b->anim.World(Joint::HandR).pos, b->anim.World(Joint::HandL3).pos};
			if (!dead) { lay[0] = hands[0]; lay[1] = hands[1]; dead = true; }
			seen += 1.f / 60.f; whole |= !b->anim.Shed(0) || !b->anim.Shed(1) || !b->anim.Shed(2); if (seen < 0.6f) { faint = std::min(faint, b->fade); }
			moved = std::max({moved, Dist(hands[0], lay[0]), Dist(hands[1], lay[1])});
		}
		CHECKM(dead && seen >= 1.4f && faint > 0.95f, "after the first victory over him he is seen falling for %.2f seconds (at %.2f)", static_cast<double>(seen), static_cast<double>(faint));
		CHECKM(!whole && moved < 25.f, "the broken arms stay where they lie (moved %.0f cm)", static_cast<double>(moved));
	}
	// Beside a wall a broken arm drops to its foot. It does not leap onto the top.
	{
		const FigureDef& d = GetFigure(Look::PorcelainRegent); Animator a; a.Reset(Look::PorcelainRegent); PoseInput in; in.main = d.main; in.off = d.off; in.hands = d.hands; Yard yard;
		for (int i = 0; i < 60; ++i) { a.Tick(1.f / 60.f, in, &yard); }
		const float from = a.World(Joint::ForeR).pos.z; yard.wall = 20.f; yard.top = from + 60.f; in.arms[0] = 0.f; float top = 0.f;
		for (int i = 0; i < 120; ++i) { a.Tick(1.f / 60.f, in, &yard); top = std::max(top, a.World(Joint::ForeR).pos.z); }
		CHECKM(top < from + 45.f && a.World(Joint::ForeR).pos.z < 80.f, "from %.0f the arm rose to %.0f beside a wall of %.0f and lies at %.0f", static_cast<double>(from), static_cast<double>(top), static_cast<double>(yard.top), static_cast<double>(a.World(Joint::ForeR).pos.z));
	}
	// The Keel Eater's tail lies down with him, and trails behind when he whirls round instead of turning like a pole.
	{
		const FigureDef& d = GetFigure(Look::KeelEater); PoseInput in; in.main = d.main; in.hands = d.hands; Animator a; a.Reset(Look::KeelEater); Settle(a, in, 1.f);
		const auto Tip = [&] { return a.World(Joint::Tail3).Apply({0.f, 0.f, -d.links[2] * d.scale}); };
		const auto Way = [](const Vec3& v) { return std::atan2(v.y, v.x) / kDeg; };
		const float stood = Way(Tip() - a.World(Joint::Tail1).pos); in.yaw = 90.f; a.Tick(1.f / 60.f, in); const float held = std::fabs(Wrap180(Way(Tip() - a.World(Joint::Tail1).pos) - stood));
		Settle(a, in, 1.5f); const float came = Wrap180(Way(Tip() - a.World(Joint::Tail1).pos) - stood);
		CHECKM(held < 45.f && came > 70.f && came < 110.f, "his tail follows a quarter turn by %.0f degrees at once and %.0f in the end", static_cast<double>(held), static_cast<double>(came));
		in.act = Act::Dead; in.t = 0.f; for (int i = 0; i < 150; ++i) { in.t += 1.f / 60.f; a.Tick(1.f / 60.f, in); }
		const float high = std::max({a.World(Joint::Tail2).pos.z, a.World(Joint::Tail3).pos.z, Tip().z}), low = std::min({a.World(Joint::Tail1).pos.z, a.World(Joint::Tail2).pos.z, a.World(Joint::Tail3).pos.z, Tip().z});
		CHECKM(high < 60.f && low > 5.f, "when he is dead his tail lies between %.0f and %.0f cm", static_cast<double>(low), static_cast<double>(high));
	}
}

int main()
{
	Files(); Hinges(); Stretch(); Parts(); Sound(); Swings(); Signs(); Endings(); ReinHands(); Loose(); Lefty(); Fists(); Chains(); Glass();
	return Done("bodies");
}
