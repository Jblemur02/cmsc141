// What hangs from her belt and back, the string under her fingers, and everything that flies or sticks.
#include "ab/Cast.h"
#include "PoseRanged.h"

namespace ab
{
namespace
{
Rot Turned(const Mat3& m)
{
	if (std::fabs(m.x.z) > 0.9999f) { return {m.x.z > 0.f ? 90.f : -90.f, std::atan2(-m.y.x, m.y.y) / kDeg, 0.f}; }
	return {std::asin(m.x.z) / kDeg, std::atan2(m.x.y, m.x.x) / kDeg, std::atan2(-m.y.z, m.z.z) / kDeg};
}
Mat3 Toward(const Vec3& dir, const Vec3& edge) { Mat3 m; m.x = Norm(dir, {1.f, 0.f, 0.f}); m.z = Norm(Cross(m.x, edge), Norm(Cross(m.x, Vec3(0.2f, 0.9f, 0.3f)))); m.y = Cross(m.z, m.x); return m; }
constexpr int kBelt = Cast::kGhostKey - 400000, kLodged = Cast::kGhostKey - 500000, kFlight = Cast::kGhostKey - 200000;
} // namespace

void Cast::Strung(Body& b)
{
	Vec3 top, low, rest;
	for (Ribbon& r : b.rein) { if (!b.steed) { r.p.clear(); } }
	if (b.steed || b.main == Gear::None || !BowTips(b.main, top, low, rest)) { return; }
	const Frame3 grip = b.anim.World(Joint::Grip);
	const float k = b.anim.scale;
	for (int i = 0; i < 2; ++i) { Ribbon& r = b.rein[i]; r.width = 0.75f; r.fold = 0.f; r.p = {grip.Apply((i ? low : top) * k), grip.Apply(rest * k)}; }
}

Vec3 Cast::Draw(float dt, Body& b, const Vec3* fingers, bool holds, float sinceShot)
{
	Vec3 top, low, rest;
	Strung(b);
	if (!BowTips(b.main, top, low, rest)) { strung = Gear::None; return {}; }
	const Frame3 grip = b.anim.World(Joint::Grip);
	const float k = b.anim.scale;
	if (strung != b.main) { strung = b.main; string = {}; }
	Vec3 want;
	if (fingers)
	{
		// A string is only ever pulled. It comes to the hand as soon as the hand is behind it.
		const Vec3 f = grip.Inv(*fingers) * (1.f / k) - rest;
		want = f * Smooth(0.f, 4.f, -f.x);
	}
	// Back in a moment, past its rest and to it again. A string that is not let go but let down takes longer.
	const float last = std::max(sinceShot, 0.f);
	if (fingers) { string = holds ? Mix(string, want, 1.f - std::exp(-dt * 14.f)) : want; }
	else if (sinceShot < 0.30f) { if (last <= dt) { loosed = string; } string = loosed * (std::exp(-(last + dt) * 26.f) * std::cos((last + dt) * 95.f)); }
	else { string = string * std::exp(-dt * 20.f); }
	if (Len(string) < 0.25f) { return rest * k; }
	const Vec3 nock = rest + string;
	if (stave.made != b.main || Dist(stave.nock, nock) > 0.02f) { BendBow(b.main, nock, stave.parts, stave.top, stave.low); stave.made = b.main; stave.nock = nock; ++stave.turn; }
	stave.gear = b.main; stave.at = grip; stave.scale = k; b.bent = true;
	for (int i = 0; i < 2; ++i) { b.rein[i].p = {grip.Apply((i ? stave.low : stave.top) * k), grip.Apply(nock * k)}; }
	return nock * k;
}

void Cast::Ranged(float dt, const Game& g)
{
	stave.gear = Gear::None;
	const Hero& h = g.duel.hero;
	const auto Show = [&](int key, Gear gear, const Vec3& at, const Mat3& m, float scale, Veil veil = Veil::None) { if (gear != Gear::None) { models.push_back({key, true, static_cast<int>(gear), at, Turned(m), {scale, scale, scale}, veil}); } };
	for (const std::unique_ptr<Body>& p : bodies)
	{
		Body& b = *p;
		b.bent = false; b.asleep = !b.pose.armed && b.awake <= 0.f;
		if (b.key != kHeroKey) { Strung(b); continue; }
		const Weapon now = h.Current(), kept = h.drawn ? Weapon::Count : h.ranged;
		const Frame3 grip = b.anim.World(Joint::Grip), chest = b.anim.World(Joint::Chest), pelvis = b.anim.World(Joint::Pelvis);
		const float k = b.anim.scale;
		const auto Put = [&](int key, Gear gear, const Frame3& on, const Frame3& f, float s = 1.f) { Show(key, gear, on.Apply(f.pos * k), on.m * f.m, k * s); };
		if (IsRanged(now))
		{
			const RangedDef& d = GetRanged(now);
			const int left = g.prog.quiver.undone[static_cast<int>(now)], have = g.prog.quiver.Of(d.ammo);
			const bool aims = h.act == Act::Aim, held = b.pose.armed;
			const Vec3 fingers = b.anim.World(Joint::HandR).Apply(Vec3(-3.f, 0.f, -9.f) * k);
			// An empty hand after the throw, until the next one is found.
			if ((d.style == Style::Chakram && h.aim.away > 0.f) || (d.style == Style::Thrown && (have == 0 || h.aim.sinceShot < 0.12f))) { b.main = Gear::None; }
			if (HeldLikeBow(d.style))
			{
				const bool pulled = held && aims && h.aim.pull > 0.02f;
				const Vec3 on = Draw(dt, b, pulled ? &fingers : nullptr, false, h.aim.sinceShot);
				// On the string while it is drawn, and in the fingers on its way there.
				if (held && aims && have > 0 && h.aim.sinceShot > 0.16f && h.aim.raise > 0.4f) { const Vec3 tail = b.bent && pulled ? grip.Apply(on) : fingers, way = grip.Apply(Vec3(3.f, 0.f, 1.8f) * k) - tail; const float longer = d.style == Style::Greatbow ? 1.2f : 1.f; Show(kBelt + 5, Gear::Arrow, tail + Norm(way) * (5.f * k * longer), Toward(way, grip.m.y), k * longer); }
			}
			else if (d.style == Style::Crossbow)
			{
				// Down on the nut, or on its way there.
				Vec3 top, low, rest; BowTips(b.main, top, low, rest);
				const bool spans = h.act == Act::Reload && h.aim.part == 0;
				const float back = left <= 1 ? 1.f : spans ? Smooth(0.28f, 0.82f, h.aim.load / std::max(h.aim.span, 0.05f)) : 0.f;
				const Vec3 at = grip.Apply(Mix(rest, NutOf(), back) * k);
				Draw(dt, b, back > 0.f ? &at : nullptr, h.act != Act::Reload, h.aim.sinceShot);
				if (left == 0 && have > 0) { Show(kBelt + 5, Gear::Bolt, grip.Apply((NutOf() + Vec3(0.6f, 0.f, 0.2f)) * k), grip.m, k); }
				else if (held && h.act == Act::Reload && h.aim.part == 1 && have > 0) { const Frame3 hand = b.anim.World(Joint::HandL); Show(kBelt + 5, Gear::Bolt, hand.Apply(Vec3(-4.f, 0.f, -9.f) * k) - grip.m.x * (16.f * k), grip.m, k); }
			}
			else if (d.style == Style::Musket && h.act == Act::Reload && h.aim.part == 2)
			{
				// Along the bore, as far up as her hand is.
				const Vec3 mouth = grip.Apply(BoreOf(b.main) * k);
				Show(kBelt + 5, Gear::Ramrod, mouth + grip.m.x * Dot(fingers - mouth, grip.m.x), Toward(grip.m.x * -1.f, grip.m.y), k);
			}
			else if (now == Weapon::ShepherdsSling)
			{
				// A stone in the cradle, until it is on its way and the next one is found.
				Strung(b);
				if (have > 0 && h.aim.sinceShot > 0.4f) { Show(kBelt + 5, Gear::Pebble, grip.Apply(CradleOf(b.main) * k), grip.m, k); }
			}
			else { Strung(b); }
			const Gear pouch = PouchOf(d.ammo);
			if (pouch != Gear::None) { bool hip = false; const Frame3 f = StowPouch(pouch, hip); Put(kBelt + 1, pouch, hip ? pelvis : chest, f); }
			continue;
		}
		Strung(b);
		if (kept == Weapon::Count) { continue; }
		strung = Gear::None;
		// Carried where everybody can see what she brought.
		const RangedDef& d = GetRanged(kept);
		bool hip = false;
		const Frame3 f = StowRanged(d.style, hip);
		if (!(d.style == Style::Chakram && h.aim.away > 0.f) && !(d.style == Style::Thrown && g.prog.quiver.Of(d.ammo) == 0))
		{
			const Frame3& on = hip ? pelvis : chest;
			Put(kBelt, static_cast<Gear>(kept), on, f); models.back().asleep = true;
			Vec3 top, low, rest;
			if (BowTips(static_cast<Gear>(kept), top, low, rest))
			{
				// The string rests when the bow does. Nobody walks about with a crossbow bent on his back.
				for (int i = 0; i < 2; ++i) { Ribbon& r = b.rein[i]; r.width = 0.75f; r.fold = 0.f; r.p = {on.Apply(f.Apply(i ? low : top) * k), on.Apply(f.Apply(rest) * k)}; }
			}
		}
		const Gear pouch = PouchOf(d.ammo);
		if (pouch != Gear::None) { bool at = false; const Frame3 q = StowPouch(pouch, at); Put(kBelt + 1, pouch, at ? pelvis : chest, q); }
	}

	for (const Shot& s : g.duel.shots)
	{
		if (!s.hero || s.wave || s.arm == Weapon::Count || s.wait > 0.f) { continue; }
		const Gear gear = FlightOf(s.ammo == Ammo::None && GetRanged(s.arm).style != Style::Chakram ? GetRanged(s.arm).ammo : s.ammo, s.arm);
		if (gear == Gear::None) { continue; }
		const Veil veil = s.echo ? Veil::Echo : Veil::None;
		const Vec3 way = Norm(s.vel, {1.f, 0.f, 0.f});
		Mat3 m = Toward(way, {0.f, 0.f, 1.f});
		if (GetRanged(s.arm).style == Style::Chakram) { m = Mat3::From({4.f, s.flown * 0.9f, 7.f}); Show(kFlight + s.id, gear, s.pos - m.Apply(DiscCentre()), m, 1.f, veil); continue; }
		// A knife goes end over end, a stone just turns.
		if (GetRanged(s.arm).style == Style::Thrown) { const float a = s.flown * 0.55f * kDeg; const Vec3 up = m.y; const Vec3 x = m.x * std::cos(a) + up * std::sin(a); m = Toward(x, up * std::cos(a) - m.x * std::sin(a)); Show(kFlight + s.id, gear, s.pos - m.x * 4.f, m, 1.f, veil); continue; }
		if (gear == Gear::Pebble) { m = m * Mat3::From({s.flown * 0.7f, s.flown * 0.4f, 0.f}); }
		Show(kFlight + s.id, gear, s.pos - way * LengthOf(gear), m, s.ammo == Ammo::Shot ? 0.36f : 1.f, veil);
	}
	for (const Stuck& s : g.duel.lodged)
	{
		const Gear gear = FlightOf(s.ammo, s.arm);
		if (gear == Gear::None || Dist2D(s.pos, g.stride.pos) > kFar) { continue; }
		const bool flat = gear == Gear::Pebble;
		Show(kLodged + s.id, gear, s.pos - Norm(s.dir) * (flat ? 0.f : LengthOf(gear) - 7.f), Toward(s.dir, {0.f, 0.f, 1.f}), 1.f);
	}
}
} // namespace ab
