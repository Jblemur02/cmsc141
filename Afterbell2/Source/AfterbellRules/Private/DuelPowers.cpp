// The far shore's four elements, the second form of every element, and what elements do to each other.
#include "ab/Duel.h"

namespace ab
{
namespace
{
constexpr float kSlab = 110.f, kThick = 22.f, kWallTall = 210.f, kCell = 60.f, kGap = 1.5f;
constexpr float kSurge = 900.f, kRift = 1400.f, kStride = 330.f, kDraw = 1400.f;

Vec3 Middle(const Fighter& f) { return f.pos + Vec3(0.f, 0.f, std::min(f.height * 0.6f, 190.f)); }
/** Guardians and captains lose posture where others are held. */
bool Stout(const Fighter& f) { return f.IsBoss() || f.elite; }
bool Stands(const Fighter& f) { return f.Alive() && f.act != Act::Dormant && f.act != Act::Held && f.kind != Foe::Singer; }
/** Bodies that are more memory than flesh. Light goes through them. */
bool Ghostly(const Fighter& f)
{
	return f.kind == Foe::Husk || f.kind == Foe::Veiled || f.boss == Boss::MothOracle || f.boss == Boss::GlassDancer || f.boss == Boss::MuteChoir || f.boss == Boss::LastFerryman;
}
Strike Soft(float damage, float guard, int flags, float push)
{
	Strike s;
	s.shape = Shape::Disc; s.reach = 100.f; s.damage = damage; s.guard = guard; s.push = push; s.z0 = -160.f; s.z1 = 340.f;
	s.flags = static_cast<uint16_t>(flags | SF_Spirit);
	return s;
}
/** A point in the wall's own space: x through it, y along it. */
Vec3 Into(const Prop& p, const Vec3& v) { const Vec3 d = v - p.pos; return {Dot(d, YawDir(p.yaw)), Dot(d, YawRight(p.yaw)), d.z}; }

/** Share of the way from a to b at which it enters a box round the origin, or -1. */
float Enters(const Vec3& a, const Vec3& b, const Vec3& lo, const Vec3& hi)
{
	const float s[3] = {a.x, a.y, a.z}, e[3] = {b.x, b.y, b.z}, l[3] = {lo.x, lo.y, lo.z}, h[3] = {hi.x, hi.y, hi.z};
	float in = 0.f, out = 1.f;
	for (int i = 0; i < 3; ++i)
	{
		const float d = e[i] - s[i];
		if (std::fabs(d) < 1e-4f) { if (s[i] < l[i] || s[i] > h[i]) { return -1.f; } continue; }
		const float u = (l[i] - s[i]) / d, v = (h[i] - s[i]) / d;
		in = std::max(in, std::min(u, v)); out = std::min(out, std::max(u, v));
	}
	return in <= out ? in : -1.f;
}
/** Sends feet that press against something wide along it, towards the nearer end. */
bool Skirt(const Prop& p, Fighter& f, float gap)
{
	const Vec3 at = Into(p, f.pos), v = {Dot(f.vel, YawDir(p.yaw)), Dot(f.vel, YawRight(p.yaw)), 0.f};
	if (std::fabs(at.x) > gap + f.radius || std::fabs(at.y) > p.radius + f.radius || std::fabs(at.z) > 160.f || at.x * v.x >= 0.f) { return false; }
	const float speed = std::max(Len2D(v), 120.f), end = at.y >= 0.f ? 1.f : -1.f;
	f.vel = YawRight(p.yaw) * (end * speed) + YawDir(p.yaw) * (at.x >= 0.f ? 30.f : -30.f);
	return true;
}
} // namespace

void Duel::Span(Element e, bool other, float& wide, float& range)
{
	switch (e)
	{
	case Element::Lightning: if (other) { wide = 9.f; range = 1800.f; } break;
	case Element::Fire: if (other) { wide = 20.f; range = 1000.f; } break;
	case Element::Frost: if (other) { range = 0.f; } break;
	case Element::Wind: if (other) { wide = 30.f; range = 900.f; } break;
	case Element::Water: wide = other ? 30.f : 45.f; range = other ? 1000.f : 700.f; break;
	case Element::Stone: wide = 18.f; range = other ? 900.f : 0.f; break; // a wall stands where she looks, whoever is there
	case Element::Wood: wide = 22.f; range = other ? 0.f : 1100.f; break;
	case Element::Light: wide = 30.f; range = other ? 0.f : 1400.f; break;
	default: break;
	}
}

int Duel::WallBetween(const Vec3& a, const Vec3& b, Vec3* at) const
{
	int best = -1;
	float first = 2.f;
	for (size_t i = 0; i < props.size(); ++i)
	{
		const Prop& p = props[i];
		if (p.kind != PropKind::Rampart || !p.alive || p.life <= 0.f) { continue; }
		const float k = Enters(Into(p, a), Into(p, b), {-kThick, -p.radius, -30.f}, {kThick, p.radius, p.height});
		if (k >= 0.f && k < first) { first = k; best = static_cast<int>(i); }
	}
	if (best >= 0 && at) { *at = Mix(a, b, first); }
	return best;
}

/** Finds room for one, two or three slabs in front of her: on firm ground, inside nobody, and never across the only way out. */
bool Duel::PlanWall(float yaw, bool airborne, Prop& out) const
{
	if (airborne || !probe) { return false; }
	const Vec3 ahead = YawDir(yaw), side = YawRight(yaw);
	const auto Floor = [&](const Vec3& p, float z, float up, float down) { return probe->Ground({p.x, p.y, z + up}, up + down); };
	const auto Stand = [&](const Vec3& p)
	{
		for (const float off : {-kSlab * 0.5f, 0.f, kSlab * 0.5f})
		{
			const Vec3 q = p + side * off;
			const float g = Floor(q, hero.pos.z, 90.f, 90.f);
			if (g < -1e8f || std::fabs(g - hero.pos.z) > 45.f || g < waterline + 4.f || !probe->Free({q.x, q.y, g + 22.f}, 30.f, 170.f)) { return false; }
		}
		return true;
	};
	const auto Taken = [&](const Vec3& p)
	{
		const auto In = [&](const Vec3& who, float r) { const Vec3 d = who - p; return std::fabs(Dot(d, ahead)) < kThick + r + 8.f && std::fabs(Dot(d, side)) < kSlab * 0.5f + r + 8.f && std::fabs(d.z) < 260.f; };
		if (In(hero.pos, hero.radius)) { return true; }
		for (const Fighter& f : foes) { if (f.Alive() && In(f.pos, f.radius)) { return true; } }
		for (const Ally& a : allies) { if (In(a.pos, 36.f)) { return true; } }
		for (const Vec3& b : bystanders) { if (In(b, 40.f)) { return true; } }
		return false;
	};

	// The ground she could walk to from here without a wall, in steps of sixty centimetres.
	constexpr int kAcross = 15, kDeep = 15, kBehind = 4;
	float floor_[kAcross * kDeep];
	const auto Spot = [&](int c, int r) { return hero.pos + side * (static_cast<float>(c - kAcross / 2) * kCell) + ahead * (static_cast<float>(r - kBehind) * kCell); };
	for (int r = 0; r < kDeep; ++r)
	{
		for (int c = 0; c < kAcross; ++c)
		{
			const Vec3 p = Spot(c, r);
			const float g = Floor(p, hero.pos.z, 150.f, 260.f);
			floor_[r * kAcross + c] = g > -1e8f && probe->Free({p.x, p.y, g + 18.f}, hero.radius, 150.f) ? g : -1e9f;
		}
	}
	const int home = kBehind * kAcross + kAcross / 2;
	floor_[home] = hero.pos.z;
	const auto Walk = [&](float dist, float mid, float half, bool (&been)[kAcross * kDeep])
	{
		int queue[kAcross * kDeep], n = 0;
		for (bool& b : been) { b = false; }
		const auto Shut = [&](int i)
		{
			const float u = static_cast<float>(i % kAcross - kAcross / 2) * kCell, v = static_cast<float>(i / kAcross - kBehind) * kCell;
			return half > 0.f && std::fabs(u - mid) < half + hero.radius && std::fabs(v - dist) < kThick + hero.radius;
		};
		been[home] = true; queue[n++] = home;
		for (int q = 0; q < n; ++q)
		{
			const int i = queue[q], c = i % kAcross, r = i / kAcross;
			for (const int j : {c > 0 ? i - 1 : -1, c < kAcross - 1 ? i + 1 : -1, r > 0 ? i - kAcross : -1, r < kDeep - 1 ? i + kAcross : -1})
			{
				if (j < 0 || been[j] || floor_[j] < -1e8f || std::fabs(floor_[j] - floor_[i]) > 58.f || Shut(j)) { continue; }
				been[j] = true; queue[n++] = j;
			}
		}
		// What the wall itself covers is not lost ground.
		for (int i = 0; i < kAcross * kDeep; ++i) { been[i] = been[i] || Shut(i); }
	};
	bool open[kAcross * kDeep], with[kAcross * kDeep];
	Walk(0.f, 0.f, 0.f, open);

	const float dists[4] = {190.f, 240.f, 155.f, 300.f};
	bool good[4][3];
	for (int d = 0; d < 4; ++d) { for (int k = 0; k < 3; ++k) { const Vec3 p = hero.pos + ahead * dists[d] + side * (static_cast<float>(k - 1) * kSlab); good[d][k] = Stand(p) && !Taken(p); } }
	static const struct { int first, count; } shapes[6] = {{0, 3}, {0, 2}, {1, 2}, {1, 1}, {0, 1}, {2, 1}};
	for (const auto& s : shapes)
	{
		for (int d = 0; d < 4; ++d)
		{
			bool all = true;
			for (int k = 0; k < s.count; ++k) { all = all && good[d][s.first + k]; }
			if (!all) { continue; }
			const float mid = (static_cast<float>(s.first - 1) + static_cast<float>(s.count - 1) * 0.5f) * kSlab, half = kSlab * 0.5f * static_cast<float>(s.count);
			Walk(dists[d], mid, half, with);
			bool shut = false;
			for (int i = 0; i < kAcross * kDeep && !shut; ++i) { shut = open[i] && !with[i]; }
			if (shut) { continue; }
			out = Prop();
			out.kind = PropKind::Rampart; out.pos = hero.pos + ahead * dists[d] + side * mid; out.yaw = yaw; out.radius = half; out.height = kWallTall;
			out.pos.z = Floor(out.pos, hero.pos.z, 90.f, 90.f);
			return true;
		}
	}
	return false;
}

bool Duel::CastFits(Element e, bool other, const HeroInput& in)
{
	const Fighter* f = Find(lockId);
	const float yaw = f && f->Alive() ? DirYaw(f->pos - hero.pos) : in.aimYaw;
	if ((e == Element::Stone && !other) || (e == Element::Frost && other))
	{
		if (PlanWall(yaw, in.airborne || in.mounted, plan)) { return true; }
		Emit(Ev::Deny, hero.pos, {}, static_cast<int>(e), 1, 0.f, in.airborne || in.mounted ? "stone needs her feet on the ground" : "no room for a wall here");
		return false;
	}
	if ((e == Element::Wood && other) || (e == Element::Fire && other) || (e == Element::Stone && other))
	{
		plan = Prop();
		plan.yaw = yaw;
		for (const float d : {300.f, 210.f, 130.f})
		{
			plan.pos = hero.pos + YawDir(yaw) * d;
			plan.pos.z = probe ? probe->Ground(plan.pos + Vec3(0.f, 0.f, 120.f), 360.f) : hero.pos.z;
			if (plan.pos.z > -1e8f && Clear(hero.pos + Vec3(0.f, 0.f, 90.f), plan.pos + Vec3(0.f, 0.f, 60.f))) { return true; }
		}
		Emit(Ev::Deny, hero.pos, {}, static_cast<int>(e), 1, 0.f, "no ground ahead to hold it");
		return false;
	}
	return true;
}

/** With no foe in sight the needle bends to bronze that lies almost under the reticle. */
Vec3 Duel::Lode(const Vec3& hand, const HeroInput& in) const
{
	const Vec3 want_ = Norm(in.aimPoint - hand);
	Vec3 best = in.aimPoint;
	float low = 0.985f;
	for (const Vec3& l : lodes)
	{
		const float k = Dot(Norm(l - hand), want_);
		if (k > low && Dist(l, hand) < 2200.f) { low = k; best = l; }
	}
	return best;
}

/** Everything but the first form of the first four. True when the cast was dealt with here. */
bool Duel::CastPower(Element e, bool other, bool deep, int aimId, const Vec3& hand, float yaw, const HeroInput& in)
{
	const Vec3 chest = hand - YawDir(yaw) * 46.f, dir = YawDir(yaw);
	const auto Floor = [&](Vec3 p) { const float g = probe ? probe->Ground(p + Vec3(0.f, 0.f, 120.f), 700.f) : p.z; if (g > -1e8f) { p.z = g; } return p; };
	const auto Clearing = [&](PropKind k, int order) { for (Prop& p : props) { if (p.kind == k && p.order == order) { p.alive = false; p.life = 0.f; } } };
	const uint32_t serial = nextSerial++;

	if (e == Element::Fire && !other)
	{
		// The crescent also takes hold of thorns, oil and ice.
		for (Prop& p : props)
		{
			if (!p.alive || Dist2D(p.pos, hero.pos) > (deep ? 500.f : 420.f) + p.radius || std::fabs(Wrap180(DirYaw(p.pos - hero.pos) - yaw)) > 80.f) { continue; }
			if (p.kind == PropKind::Hedge && p.open) { p.open = false; p.life = std::min(p.life, 2.2f); Emit(Ev::Snap, p.pos, {}, -1, 1, 0.f, "fire"); }
			else if (p.kind == PropKind::Rampart && p.order == 1) { p.hp = 0.f; }
			else if (p.kind == PropKind::OilJar) { p.alive = false; p.life = 0.f; const Vec3 at = p.pos; Emit(Ev::PropBroken, at, {}, p.id, static_cast<int>(PropKind::OilJar)); Oil(at, 320.f); }
		}
		return false;
	}
	if (!other && e != Element::Water && e != Element::Stone && e != Element::Wood && e != Element::Light) { return false; }

	switch (e)
	{
	case Element::Lightning:
	{
		// A charged spear goes through everyone on its line.
		const Fighter* aim = Find(aimId);
		const Vec3 way = Norm((aim ? Middle(*aim) : Lode(hand, in)) - hand, dir);
		Vec3 end = hand + way * 1800.f;
		if (probe) { const RayHit h = probe->Ray(hand, end); if (h.hit) { end = h.pos; } }
		Vec3 at;
		if (WallBetween(hand, end, &at) >= 0) { end = at; }
		Emit(Ev::Bolt, hand, end - hand, 0, aimId, 1.f, "spear");
		std::vector<int> run;
		for (const Fighter& f : foes) { Vec3 c1, c2; if (Stands(f) && f.kind != Foe::Copy && SegSeg(hand, end, f.pos + Vec3(0.f, 0.f, 20.f), f.pos + Vec3(0.f, 0.f, f.height), c1, c2) < f.radius + 45.f) { run.push_back(f.id); } }
		for (size_t i = 0; i < run.size(); ++i)
		{
			Fighter* f = Find(run[i]);
			HurtFoe(*f, Soft(26.f, 24.f, SF_None, 130.f), hero.pos, serial, 0, false, 1.f, 1.f);
			Shock(*f, 0.6f, 16.f);
			if (i == 0 && Soaked(*f)) { Arc(*f, deep ? 3 : 2, 14.f, 10.f); }
		}
		return true;
	}
	case Element::Fire:
		// A trail that burns behind the crescent.
		for (int i = 0; i < 6; ++i)
		{
			const Vec3 p = hero.pos + dir * (150.f + 140.f * static_cast<float>(i));
			const Vec3 q = Floor(p);
			if (std::fabs(q.z - hero.pos.z) > 160.f || !Clear(chest, q + Vec3(0.f, 0.f, 70.f))) { break; }
			AddProp(PropKind::Embers, q, 100.f, 60.f, 1.f, 4.5f + 0.1f * static_cast<float>(i), i);
		}
		return true;
	case Element::Frost: case Element::Stone:
	{
		if (e == Element::Stone && other)
		{
			// A narrow crack runs along the ground away from her.
			AddProp(PropKind::Fissure, Floor(hero.pos + dir * 60.f), 35.f, 30.f, 1.f, 3.f, deep ? 1 : 0);
			props.back().yaw = yaw; props.back().lastHit = serial;
			return true;
		}
		const int ice = e == Element::Frost ? 1 : 0;
		Clearing(PropKind::Rampart, 0); Clearing(PropKind::Rampart, 1);
		const float hp = ice ? 60.f : deep ? 190.f : 100.f;
		const int id = AddProp(PropKind::Rampart, plan.pos, plan.radius, plan.height, hp, ice ? 7.f : deep ? 10.f : 8.f, ice);
		props.back().yaw = plan.yaw;
		if (!in.mounted) { hero.yaw = plan.yaw; }
		Emit(Ev::Raise, plan.pos, YawDir(plan.yaw), id, ice, plan.radius * 2.f, ice ? "ice" : "stone");
		return true;
	}
	case Element::Wind: case Element::Water:
	{
		if (e == Element::Water && !other)
		{
			// The surge runs low over the ground, so what is behind a wall stays dry.
			hero.burn = 0.f;
			if (boss.Active() && boss.id == Boss::KilnSaint) { boss.heat = std::max(0.f, boss.heat - 15.f); }
			AddProp(PropKind::Surge, Floor(hero.pos), deep ? 780.f : 620.f, 60.f, 1.f, 3.f, deep ? 1 : 0);
			props.back().yaw = yaw; props.back().lastHit = serial;
			return true;
		}
		const int gale = e == Element::Wind ? 1 : 0;
		const Fighter* aim = Find(aimId);
		Vec3 mid = aim ? aim->pos : Flat(in.aimPoint - hero.pos) * 1.f;
		if (!aim)
		{
			const float far_ = Clamp(Len2D(mid), 250.f, 800.f);
			mid = hero.pos + dir * far_;
			if (probe) { const RayHit h = probe->Ray(chest, mid + Vec3(0.f, 0.f, 90.f)); if (h.hit) { mid = hero.pos + dir * std::max(Dist2D(h.pos, hero.pos) - 60.f, 80.f); } }
		}
		Clearing(PropKind::Whirl, gale);
		AddProp(PropKind::Whirl, Floor(mid), gale ? 420.f : deep ? 420.f : 380.f, 60.f, 1.f, gale ? 3.f : 4.f, gale);
		return true;
	}
	case Element::Wood:
	{
		if (other)
		{
			Clearing(PropKind::Hedge, 0);
			AddProp(PropKind::Hedge, plan.pos, deep ? 230.f : 210.f, 80.f, 1.f, 9.f);
			props.back().yaw = plan.yaw;
			Emit(Ev::Raise, plan.pos, YawDir(plan.yaw), props.back().id, 2, 420.f, "hedge");
			return true;
		}
		Fighter* aim = Find(aimId);
		if (!aim)
		{
			// Nobody to hold: the thread goes where she looks, and an overhead root may be there.
			Vec3 end = hand + Norm(in.aimPoint - hand) * std::min(Dist(in.aimPoint, hand), 1100.f);
			if (probe) { const RayHit h = probe->Ray(hand, end); if (h.hit) { end = h.pos; } }
			Emit(Ev::Bound, hand, end - hand, -1);
			return true;
		}
		Credit(e);
		HurtFoe(*aim, Soft(9.f, 8.f, SF_None, 0.f), hero.pos, serial, 0, false, 1.f, 1.f);
		if (!aim->Alive() || aim->kind == Foe::Copy) { return true; }
		if (Stout(*aim)) { Emit(Ev::Bound, hand, Middle(*aim) - hand, aim->id, 1); Shock(*aim, 0.f, 22.f); return true; }
		if (aim->knot > 0.f || aim->bind > 0.f) { Emit(Ev::Snap, Middle(*aim), dir, aim->id, 0, 0.f, "slack"); return true; }
		aim->bind = deep ? 6.f : 4.f;
		Shock(*aim, 0.45f, 0.f);
		Emit(Ev::Bound, hand, Middle(*aim) - hand, aim->id, 0, aim->bind);
		return true;
	}
	case Element::Light:
	{
		if (other)
		{
			AddProp(PropKind::Mirage, hero.pos, 34.f, 180.f, 1.f, deep ? 7.f : 6.f);
			props.back().yaw = yaw;
			Emit(Ev::EchoSpawn, hero.pos, dir, -1);
			return true;
		}
		// Everyone the light can reach is shown, and so is she.
		const float reach = deep ? 1900.f : 1400.f, shown = deep ? 10.f : 6.f;
		hero.glow = 4.f;
		int found = 0;
		std::vector<int> near_;
		for (Fighter& f : foes)
		{
			if (!Stands(f) || Dist(f.pos, hero.pos) > reach) { continue; }
			if ((f.hidden || f.kind == Foe::Copy) && f.reveal < shown) { found += f.reveal <= 0.f ? 1 : 0; f.reveal = shown; Emit(Ev::Reveal, f.pos, {}, f.id, 1, shown, ""); }
			if (f.kind != Foe::Copy && Dist(f.pos, hero.pos) < 650.f + f.radius && Clear(chest, Middle(f))) { near_.push_back(f.id); }
		}
		for (const int id : near_)
		{
			Fighter* f = Find(id);
			if (!f || !f->Alive()) { continue; }
			const bool ghost = Ghostly(*f);
			HurtFoe(*f, Soft(ghost ? 24.f : 8.f, ghost ? 26.f : 12.f, SF_None, ghost ? 160.f : 40.f), hero.pos, serial, 0, false, 1.f, 1.f);
			if (ghost && f->Alive()) { Shock(*f, 0.6f, 10.f); Emit(Ev::Burst, Middle(*f), {}, static_cast<int>(Element::Light), id, 90.f, "spirit"); }
		}
		if (found > 0 || !near_.empty()) { Credit(e); }
		return true;
	}
	default: break;
	}
	return true;
}

/** Damage to a raised wall. It falls at the end of the slice, so the blow that breaks it is still stopped. */
void Duel::Batter(size_t wall, float damage, bool shatter)
{
	Prop& p = props[wall];
	p.hp = shatter ? 0.f : p.hp - damage;
	if (p.hp > 0.f) { Emit(Ev::PropHit, p.pos + Vec3(0.f, 0.f, 110.f), {}, p.id, static_cast<int>(p.kind), p.hp); }
}

bool Duel::Shielded(Shot& s, const Vec3& a, const Vec3& b)
{
	const Vec3 up(0.f, 0.f, s.wave ? 40.f : 0.f);
	Vec3 at;
	const int w = WallBetween(a + up, b + up, &at);
	if (w < 0) { return false; }
	s.pos = at; s.life = 0.f;
	Emit(Ev::Block, at, Norm(-s.vel), -1, 3);
	if (!s.hero) { Batter(static_cast<size_t>(w), s.damage * 1.2f, false); Credit(props[static_cast<size_t>(w)].order == 1 ? Element::Frost : Element::Stone); }
	return true;
}

/** A blow that meets the wall before it meets her is spent on the wall. */
bool Duel::WallTakes(Fighter& f, const Strike& s, float t0, float t1)
{
	if (s.shape == Shape::Shot || t0 > s.t0 || t1 < s.t0) { return false; }
	const Vec3 low(0.f, 0.f, 70.f);
	Vec3 at;
	const int w = WallBetween(f.pos + low, hero.pos + low, &at);
	if (w < 0) { return false; }
	at.z = f.pos.z;
	if (Touch(s, f.pos, f.yaw, 0.f, 1.f, 1.f, at, 30.f, 180.f))
	{
		const Prop& p = props[static_cast<size_t>(w)];
		const bool ice = p.order == 1;
		Emit(Ev::Block, at + Vec3(0.f, 0.f, 110.f), YawDir(f.yaw + 180.f), -1, 3);
		// One blow from a guardian is all that plain stone takes. It is back before the old one would fall by itself, so it must not be a place to live.
		Batter(static_cast<size_t>(w), f.IsBoss() ? 100.f : s.damage * ((s.flags & SF_Heavy) ? 1.6f : 1.f), (s.flags & SF_Unblockable) != 0);
		Credit(ice ? Element::Frost : Element::Stone);
		if (ice) { Cool(f, 3.f); }
	}
	return true;
}

/** A body thrown forward meets the wall. True when the attack ended there. */
bool Duel::Ram(Fighter& f, float dt)
{
	if (Len2D(f.vel) < 60.f) { return false; }
	const Vec3 dir = Norm(Flat(f.vel)), low(0.f, 0.f, 60.f);
	const int w = WallBetween(f.pos + low, f.pos + low + dir * (f.radius + Len2D(f.vel) * dt * 2.f + 14.f));
	if (w < 0) { return false; }
	Prop& p = props[static_cast<size_t>(w)];
	const bool ice = p.order == 1, fresh = p.open;
	const Vec3 at = f.pos + dir * f.radius + Vec3(0.f, 0.f, 90.f);
	const float stop = f.mv ? f.mv->LastHit() + 0.02f : 0.f;
	p.open = false;
	f.vel = {}; f.push = {};
	f.evaded = true;
	Emit(Ev::Block, at, -dir, -1, 3);
	Credit(ice ? Element::Frost : Element::Stone);
	if (ice) { Cool(f, 3.f); }
	if (f.IsBoss())
	{
		Batter(static_cast<size_t>(w), 0.f, true);
		Shock(f, 0.f, 26.f);
	}
	else
	{
		Batter(static_cast<size_t>(w), fresh ? 25.f : 45.f, false);
		if (fresh) { if (f.elite) { Shock(f, 0.f, 40.f); } else { FoeEnter(f, Act::Stagger, 1.2f); } Emit(Ev::Expose, f.pos, {}, f.id, 1, 1.2f, ""); }
	}
	if (f.act == Act::Attack) { f.t = std::max(f.t, stop); }
	return true;
}

/** Sets a foe alight. Oil feeds it, a green thread burns away, and what it held burns longer. */
void Duel::Kindle(Fighter& f, float seconds)
{
	if (!f.Alive() || f.kind == Foe::Copy || f.kind == Foe::Singer) { return; }
	if (f.burn <= 0.f) { f.fanned = false; }
	if (f.oil > 0.f)
	{
		f.oil = 0.f; f.wet = 0.f;
		seconds = 9.f;
		f.hp = std::max(1.f, f.hp - 12.f); f.guard -= 10.f;
		Emit(Ev::Burst, Middle(f), {}, static_cast<int>(Element::Fire), f.id, 150.f, "oil");
	}
	if (f.bind > 0.f)
	{
		f.bind = 0.f; f.knot = 6.f;
		seconds = std::max(seconds, 4.f) + 3.f;
		Emit(Ev::Snap, Middle(f), {}, f.id, 1, 0.f, "fire");
	}
	f.burn = std::max(f.burn, seconds);
}

/** Cold holds longer on wet skin. It takes the water with it, so it cannot be done twice. */
void Duel::Cool(Fighter& f, float seconds)
{
	if (!f.Alive() || f.kind == Foe::Singer) { return; }
	if (seconds > 2.f) { f.burn = 0.f; }
	if (f.wet > 0.f)
	{
		f.wet = 0.f; seconds *= 1.6f;
		Emit(Ev::Burst, Middle(f), {}, static_cast<int>(Element::Frost), f.id, 90.f, "wet");
	}
	f.chill = std::max(f.chill, seconds);
}

/** Wind carries a fire on to two more, once. A fire that came on the wind is not carried again. */
void Duel::Fan(Fighter& f, const Vec3& dir)
{
	if (!f.Alive() || f.burn <= 0.f || f.fanned) { return; }
	f.fanned = true;
	std::vector<std::pair<float, int>> near_;
	for (const Fighter& o : foes)
	{
		const Vec3 to = Flat(o.pos - f.pos);
		if (o.id == f.id || !Stands(o) || o.kind == Foe::Copy || o.burn > 0.f || Len2D(to) > 480.f || Dot(to, dir) < -60.f || !Clear(Middle(f), Middle(o))) { continue; }
		near_.push_back({Len2D(to), o.id});
	}
	std::sort(near_.begin(), near_.end());
	for (size_t i = 0; i < near_.size() && i < 2; ++i)
	{
		Fighter* o = Find(near_[i].second);
		Kindle(*o, 4.f);
		o->fanned = true;
		Emit(Ev::Burst, Middle(*o), Middle(*o) - Middle(f), static_cast<int>(Element::Fire), o->id, 110.f, "fanned");
	}
}

void Duel::Oil(const Vec3& at, float reach)
{
	for (Fighter& f : foes) { if (Stands(f) && Dist(f.pos, at) < reach + f.radius) { f.oil = 14.f; if (f.burn > 0.f) { Kindle(f, 9.f); } } }
}

/** What stays on the weapon after one of the far shore's four. */
void Duel::InfuseFar(Fighter& f, float& dmg, float& guard)
{
	switch (hero.infused)
	{
	case Element::Water: f.wet = std::max(f.wet, 5.4f); dmg *= 1.04f; break;
	case Element::Stone: guard *= 1.4f; break;
	case Element::Wood: HealUp(dmg * 0.07f); break;
	case Element::Light: if (f.hidden) { f.reveal = std::max(f.reveal, f.IsBoss() ? 5.f : 10.f); } dmg *= Ghostly(f) ? 1.35f : 1.06f; break;
	default: return;
	}
	Credit(hero.infused);
}

/** A heavy cut on a body that is bound, or with one of the far shore's four on the blade. */
void Duel::ReactFar(Fighter& f)
{
	const auto Round = [&](float reach, const Strike& s, float wet, float stop)
	{
		const int self = f.id;
		const Vec3 mid = Middle(f), base = f.pos;
		const uint32_t serial = nextSerial++;
		for (Fighter& o : foes)
		{
			if (o.id == self || !Stands(o) || o.kind == Foe::Copy || Dist(o.pos, base) > reach + o.radius || !Clear(mid, Middle(o))) { continue; }
			HurtFoe(o, s, base, serial, 0, false, 1.f, 1.f);
			if (!o.Alive()) { continue; }
			if (wet > 0.f) { o.wet = std::max(o.wet, wet); o.burn = 0.f; }
			if (stop > 0.f && !Stout(o)) { Shock(o, stop, 0.f); }
		}
	};
	if (f.bind > 0.f)
	{
		f.react = kGap; f.bind = 0.f; f.knot = 6.f;
		f.hp -= 18.f; f.guard -= 24.f;
		Credit(Element::Wood);
		Emit(Ev::Snap, Middle(f), {}, f.id, 2, 0.f, "torn");
		return;
	}
	if (hero.infuse <= 0.f) { return; }
	const Element e = hero.infused;
	switch (e)
	{
	case Element::Water: f.react = kGap; f.guard -= 12.f; Emit(Ev::Burst, Middle(f), {}, static_cast<int>(e), f.id, 280.f); Round(280.f, Soft(8.f, 10.f, SF_None, 380.f), 6.f, 0.f); break;
	case Element::Stone: f.react = kGap; f.guard -= f.IsBoss() ? 18.f : 26.f; Emit(Ev::Burst, f.pos + Vec3(0.f, 0.f, 20.f), {}, static_cast<int>(e), f.id, 260.f); Round(260.f, Soft(8.f, 22.f, SF_None, 120.f), 0.f, 0.f); break;
	case Element::Light: f.react = kGap; if (Ghostly(f)) { f.hp -= 14.f; } Emit(Ev::Burst, Middle(f), {}, static_cast<int>(e), f.id, 300.f); Round(300.f, Soft(6.f, 10.f, SF_None, 60.f), 0.f, 0.5f); break;
	default: break;
	}
}

/** Lesser foes, and even captains, go for a walking silhouette before they go for her. */
bool Duel::Fooled(Fighter& f, Vec3& to, float& dist)
{
	if (f.IsBoss()) { return false; }
	bool any = false;
	float low = kDraw;
	for (const Prop& p : props)
	{
		if (p.kind != PropKind::Mirage || !p.alive || p.life <= 0.f) { continue; }
		const float d = Dist(p.pos, f.pos);
		if (d > low) { continue; }
		low = d; any = true;
		to = Flat(p.pos - f.pos); dist = Len2D(to);
	}
	if (any) { Credit(Element::Light); }
	return any;
}

void Duel::PowerTick(float dt)
{
	const auto Broken = [&](Prop& p) { p.alive = false; p.life = 0.f; Emit(Ev::PropBroken, p.pos + Vec3(0.f, 0.f, p.height * 0.4f), {}, p.id, static_cast<int>(p.kind)); };
	for (Fighter& f : foes)
	{
		f.knot = std::max(0.f, f.knot - dt); f.oil = std::max(0.f, f.oil - dt);
		if (f.bind <= 0.f) { continue; }
		f.bind -= dt;
		if (!f.Alive()) { f.bind = 0.f; continue; }
		if (f.bind <= 0.f) { f.bind = 0.f; f.knot = 6.f; Emit(Ev::Snap, Middle(f), {}, f.id, 0, 0.f, "slack"); }
		else { f.vel = {}; f.push = {}; }
	}
	// Walls push nobody, but ordinary feet find the end of one.
	for (size_t i = 0; i < props.size(); ++i)
	{
		if (props[i].kind < PropKind::Rampart || !props[i].alive || props[i].life <= 0.f) { continue; }
		const float was = props[i].t;
		props[i].t += dt;
		switch (props[i].kind)
		{
		case PropKind::Rampart:
			if (props[i].hp <= 0.f) { Broken(props[i]); break; }
			for (Fighter& f : foes) { if (Stands(f) && f.act == Act::Free && !f.IsBoss()) { Skirt(props[i], f, kThick + 40.f); } }
			break;
		case PropKind::Hedge:
			for (Fighter& f : foes)
			{
				Prop& p = props[i];
				if (!p.alive || !Stands(f) || f.kind == Foe::Copy || Len2D(f.vel) < 10.f) { continue; }
				if (f.IsBoss())
				{
					const Vec3 at = Into(p, f.pos);
					if (std::fabs(at.x) < 50.f + f.radius && std::fabs(at.y) < p.radius + f.radius) { Broken(p); Shock(f, 0.f, 10.f); Credit(Element::Wood); }
					continue;
				}
				if (!Skirt(p, f, 58.f)) { continue; }
				Credit(Element::Wood);
				f.chargeYaw = DirYaw(f.vel);
				if (std::floor(was / 0.6f) != std::floor(p.t / 0.6f)) { f.hp = std::max(1.f, f.hp - 3.f); f.guard = std::max(1.f, f.guard - 3.f); Emit(Ev::PropHit, f.pos + Vec3(0.f, 0.f, 50.f), {}, p.id, static_cast<int>(p.kind), 1.f); if (!p.open) { Kindle(f, 3.f); } }
			}
			break;
		case PropKind::Surge:
		{
			const Prop p = props[i];
			const float r0 = kSurge * was, r1 = kSurge * (was + dt), half = p.order ? 80.f : 50.f;
			if (r0 > p.radius) { props[i].life = std::min(props[i].life, 0.4f); break; }
			for (Prop& o : props)
			{
				if (!o.alive || Dist2D(o.pos, p.pos) > r1 + o.radius * 0.5f || std::fabs(Wrap180(DirYaw(o.pos - p.pos) - p.yaw)) > half) { continue; }
				if (o.kind == PropKind::Embers) { o.alive = false; o.life = 0.f; }
				else if (o.kind == PropKind::Hedge) { o.open = true; }
			}
			for (Fighter& f : foes)
			{
				const Vec3 to = Flat(f.pos - p.pos);
				const float d = Len2D(to) - f.radius;
				if (!Stands(f) || f.kind == Foe::Copy || d > r1 || Len2D(to) + f.radius < r0 - 60.f || std::fabs(f.pos.z - p.pos.z) > 170.f || std::fabs(Wrap180(DirYaw(to) - p.yaw)) > half) { continue; }
				if (!Clear(p.pos + Vec3(0.f, 0.f, 60.f), f.pos + Vec3(0.f, 0.f, 60.f))) { continue; }
				if (!HurtFoe(f, Soft(7.f, 10.f, SF_None, f.light ? 300.f : 90.f), p.pos, p.lastHit, 0, false, 1.f, 1.f) && f.wet > 0.f) { continue; }
				if (!f.Alive()) { continue; }
				if (f.wet < 7.9f) { Credit(Element::Water); if (!f.IsBoss()) { f.burn = 0.f; } Shock(f, 0.4f, 10.f); }
				f.wet = 8.f; f.burn = 0.f;
			}
			break;
		}
		case PropKind::Whirl:
		{
			const Prop p = props[i];
			for (Fighter& f : foes)
			{
				const Vec3 to = Flat(p.pos - f.pos);
				const float d = Len2D(to);
				if (!Stands(f) || f.kind == Foe::Copy || d > p.radius + f.radius || std::fabs(f.pos.z - p.pos.z) > 200.f) { continue; }
				if (p.order == 0) { f.wet = std::max(f.wet, 5.4f); f.burn = std::max(0.f, f.burn - dt * 3.f); }
				Credit(p.order == 0 ? Element::Water : Element::Wind);
				if (f.IsBoss()) { if (props[i].open) { props[i].open = false; Shock(f, 0.f, 14.f); } continue; }
				if (f.bind > 0.f || (p.order == 1 && !f.light)) { continue; }
				// It drags a walking foe in and never holds one: an attack still comes out of it.
				const float pull = (f.light ? 330.f : 170.f) * Clamp01(d / 120.f);
				f.vel = f.vel * 0.45f + Norm(to) * pull + Norm(Vec3(-to.y, to.x, 0.f)) * (pull * 0.35f);
			}
			if (p.order == 1)
			{
				for (Shot& s : shots)
				{
					if (s.hero || s.wave || s.chain || s.spirit || s.life <= 0.f || Dist(s.pos, p.pos + Vec3(0.f, 0.f, 120.f)) > p.radius) { continue; }
					s.life = 0.f;
					Emit(Ev::Deflect, s.pos, Vec3(0.f, 0.f, 1.f));
				}
			}
			break;
		}
		case PropKind::Fissure:
		{
			if (!props[i].open) { break; }
			const Prop p = props[i];
			const float r0 = std::min(kRift * was, 900.f), r1 = std::min(kRift * (was + dt), 900.f);
			const Vec3 dir = YawDir(p.yaw), a = p.home, flat_ = p.pos + dir * r1;
			const float g = probe ? probe->Ground(Vec3(flat_.x, flat_.y, a.z + 70.f), 140.f) : p.pos.z;
			const Vec3 b = {flat_.x, flat_.y, g};
			if (g < -1e8f || r0 >= 900.f || !Clear(a + Vec3(0.f, 0.f, 45.f), b + Vec3(0.f, 0.f, 45.f))) { props[i].open = false; props[i].life = 1.4f; break; }
			props[i].home = b;
			for (Fighter& f : foes)
			{
				Vec3 c1, c2;
				const Vec3 feet = f.pos + Vec3(0.f, 0.f, 10.f);
				if (!Stands(f) || f.kind == Foe::Copy || SegSeg(a, b, feet, feet, c1, c2) > f.radius + p.radius) { continue; }
				if (HurtFoe(f, Soft(20.f, 30.f, SF_None, 80.f), p.pos, p.lastHit, 0, false, 1.f, 1.f) && f.Alive()) { Credit(Element::Stone); Shock(f, 0.6f, 10.f); Emit(Ev::Eruption, f.pos, dir, 0, 0, 90.f, "rift"); }
			}
			break;
		}
		case PropKind::Embers:
			for (Fighter& f : foes) { if (Stands(f) && f.burn < 1.f && f.wet <= 0.f && Dist2D(f.pos, props[i].pos) < props[i].radius + f.radius && std::fabs(f.pos.z - props[i].pos.z) < 120.f) { Kindle(f, 3.f); Credit(Element::Fire); } }
			break;
		case PropKind::Mirage:
		{
			Prop& p = props[i];
			const Vec3 to = p.pos + YawDir(p.yaw) * (kStride * dt);
			const float g = probe ? probe->Ground(to + Vec3(0.f, 0.f, 60.f), 170.f) : p.pos.z;
			if (p.open && g > -1e8f && (!probe || probe->Free({to.x, to.y, g + 12.f}, 30.f, 160.f))) { p.pos = {to.x, to.y, g}; }
			else { p.open = false; }
			// Those who have not noticed Ren hear its steps and go to look.
			if (std::floor(was / 0.7f) != std::floor(p.t / 0.7f)) { noises.push_back({p.pos, 900.f}); }
			for (const Fighter& f : foes)
			{
				if (f.act != Act::Attack || !f.mv || f.t < f.mv->FirstHit() || f.t - dt >= f.mv->FirstHit() || Dist(f.pos, p.pos) > std::min(f.mv->strikes[0].reach, 420.f) + f.radius + 60.f || std::fabs(Wrap180(DirYaw(p.pos - f.pos) - f.yaw)) > 60.f) { continue; }
				Broken(p);
				break;
			}
			break;
		}
		default: break;
		}
	}
}
} // namespace ab
