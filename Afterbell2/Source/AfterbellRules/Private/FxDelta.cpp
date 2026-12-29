// Light on the ground and in the air that says what the far shore's six guardians will allow, and what their arms do awake.
#include "DuelDelta.h"
#include "ab/Fx.h"
#include <string_view>

namespace ab
{
namespace
{
constexpr Tint kDeltaRoot{5.6f, 4.0f, 1.2f, 1.f}, kDeltaNoon{8.f, 6.6f, 3.6f, 1.f}, kDeltaShade{0.7f, 1.8f, 4.2f, 1.f}, kDeltaFoam{1.5f, 1.9f, 2.0f, 0.7f};
constexpr Tint kDeltaThorn{1.7f, 3.4f, 0.9f, 1.f}, kDeltaInk{1.3f, 2.2f, 4.8f, 1.f}, kDeltaWax{6.2f, 1.7f, 0.9f, 1.f}, kDeltaCoral{4.6f, 2.0f, 1.9f, 1.f}, kDeltaGold{6.f, 4.2f, 1.2f, 1.f};
/** To cut, to press, to read. Each has a shape as well, for those who cannot tell the colours. */
constexpr Tint kDeltaClause[3] = {{2.2f, 4.4f, 5.4f, 1.f}, {6.2f, 2.6f, 0.9f, 1.f}, {3.6f, 2.0f, 6.2f, 1.f}};
Tint DeltaDim(const Tint& t, float a) { return {t.r, t.g, t.b, t.a * a}; }
bool DeltaMove(const Fighter& f, const char* id) { return f.act == Act::Attack && f.mv && std::string_view(f.mv->id) == id; }
} // namespace

/** True when the event is one of ours and needs nothing else. */
bool Effects::DeltaEvent(const Event& e)
{
	const std::string_view tag = e.tag;
	const Vec3 up(0.f, 0.f, 1.f);
	if (e.type == Ev::Eruption && (tag == "growth" || tag == "windfall"))
	{
		// Wood that comes out of the ground. No fire in it.
		Puff(e.pos + up * 20.f, 8, 50.f, {0.27f, 0.31f, 0.19f, 0.45f}, 280.f); Sparks(e.pos + up * 30.f, up, 34, kDeltaThorn, 900.f, 5.f);
		if (tag == "windfall") { Sparks(e.pos + up * 60.f, up, 14, kDeltaRoot, 520.f, 7.f); }
		return true;
	}
	if (e.type != Ev::Mark) { return false; }
	if (tag == "page") { Sparks(e.pos, up, 16, kDeltaInk, 380.f, 4.f); Hoop(e.pos, 20.f, 96.f, 0.35f, 5.f, kDeltaInk, up); return true; }
	if (tag == "stamp") { Hoop(e.pos + up * 200.f, 90.f, 30.f, 0.3f, 7.f, kDeltaWax, up); return true; }
	if (tag == "trace") { Sparks(e.pos + up * 110.f, up, 10, kDeltaInk, 260.f, 3.f); return true; }
	return false;
}

/** Twenty times a second. */
void Effects::DeltaTick(const Game& g, const Cast& cast)
{
	const Duel& d = g.duel;
	for (const Prop& p : d.props)
	{
		if (!p.alive || p.life <= 0.f) { continue; }
		if (p.kind == PropKind::Root && p.open) { Rise(p.pos + Vec3(0.f, 0.f, 90.f), 2, 26.f, kDeltaRoot); }
		if (p.kind == PropKind::Thorn && Rand() < 0.5f) { Rise(p.pos, 1, p.radius * 0.9f, kDeltaThorn); }
		if (p.kind == PropKind::Trace && p.order == 0 && Rand() < 0.6f) { Rise(p.pos + YawDir(p.yaw) * Rand(40.f, p.radius) + Vec3(0.f, 0.f, 70.f), 1, 10.f, kDeltaInk); }
	}
	const Fighter* f = d.boss.Active() ? d.Find(d.boss.fighter) : nullptr;
	if (!f || f->act == Act::Dead) { return; }
	if (f->boss == Boss::KeeperOfFares)
	{
		if (const Body* b = cast.Find(Cast::kFoeKey + f->id)) { fist[0] = b->anim.World(Joint::HandL).pos; fist[1] = b->anim.World(Joint::HandR).pos; }
		if (d.delta.mode == 1) { for (const Model& m : cast.models) { if (!m.gear && m.mesh == static_cast<int>(Piece::FareCoin)) { Sparks(m.pos, {0.f, 0.f, -1.f}, 1, kDeltaGold, 90.f, 4.f); } } }
	}
	if (f->boss == Boss::Lensmaker && DeltaMove(*f, "lens_noon") && d.delta.glare > 0.f && !d.Shaded(d.hero.pos)) { Rise(d.hero.pos + Vec3(0.f, 0.f, 60.f), 4, 40.f, kDeltaNoon); }
	if (f->boss == Boss::ReefKnight && (d.delta.mode == 1 || d.delta.mode == 3)) { const Vec3 at = d.boss.centre + YawDir(Rand(0.f, 360.f)) * (d.boss.radius * (0.35f + 0.65f * d.delta.tide) * 0.96f); Puff(at, 2, 30.f, {0.62f, 0.70f, 0.72f, 0.4f}, 130.f); }
}

void Effects::Delta(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g)
{
	const Duel& d = g.duel;
	const Hero& h = d.hero;
	const Vec3 lift(0.f, 0.f, 7.f), flat(0.f, 0.f, 1.f);
	const Fighter* f = d.boss.Active() ? d.Find(d.boss.fighter) : nullptr;
	if (f && f->act == Act::Dead) { f = nullptr; }
	const auto Mark = [&](const Vec3& at, int clause, float size, float k)
	{
		const Tint t = DeltaDim(kDeltaClause[clause], k);
		const Vec3 a = right * size, b = up * size;
		if (clause == 0) { Line(at - a - b, at + a + b, size * 0.20f, t, eye); Line(at - a * 0.72f - b * 0.1f, at - a * 0.1f - b * 0.72f, size * 0.14f, t, eye); }
		else if (clause == 1) { Line(at - a - b, at + a - b, size * 0.16f, t, eye); Line(at + a - b, at + a + b, size * 0.16f, t, eye); Line(at + a + b, at - a + b, size * 0.16f, t, eye); Line(at - a + b, at - a - b, size * 0.16f, t, eye); Dot3(Sheet::Glow, at, size * 0.5f, t, right, up); }
		else { for (int i = 0; i < 3; ++i) { const Vec3 y = b * (0.8f - 0.8f * static_cast<float>(i)); Line(at - a + y, at + a * (i == 2 ? 0.3f : 1.f) + y, size * 0.16f, t, eye); } }
	};
	const Prop *lamp = nullptr, *dish = nullptr;
	for (const Prop& p : d.props)
	{
		if (!p.alive || p.life <= 0.f) { continue; }
		const float in = Clamp01(p.life * 2.f);
		switch (p.kind)
		{
		case PropKind::Root:
			if (!p.open || !f) { break; }
			Circle(p.pos + lift, flat, p.radius + 30.f, 7.f, kDeltaRoot, eye, 70.f, clock * 60.f);
			Dot3(Sheet::Glow, p.pos + Vec3(0.f, 0.f, 138.f), 70.f + 12.f * std::sin(clock * 6.f), DeltaDim(kDeltaRoot, 0.7f), right, up);
			// The light on its way along the root. When the bright end arrives she mends.
			for (int i = 0; i < 12; ++i)
			{
				const float a = static_cast<float>(i) / 12.f, b = static_cast<float>(i + 1) / 12.f;
				const auto On = [&](float t) { return Mix(p.pos, f->pos, t) + YawRight(DirYaw(f->pos - p.pos)) * (34.f * std::sin(t * 11.f) * (1.f - t)) + Vec3(0.f, 0.f, 9.f); };
				Line(On(a), On(b), b <= p.t ? 11.f : 4.f, DeltaDim(kDeltaRoot, b <= p.t ? 0.9f : 0.22f), eye);
			}
			Dot3(Sheet::Glow, Mix(p.pos, f->pos, p.t) + Vec3(0.f, 0.f, 24.f), 46.f, kDeltaRoot, right, up);
			break;
		case PropKind::SealStand:
			if (!p.open) { break; }
			Mark(p.pos + Vec3(0.f, 0.f, p.height + 52.f), std::clamp(p.order, 0, 2), 24.f, in);
			Circle(p.pos + lift, flat, p.radius + 26.f, 5.f, DeltaDim(kDeltaClause[std::clamp(p.order, 0, 2)], 0.6f * in), eye);
			break;
		case PropKind::SunLamp: lamp = &p; break;
		case PropKind::Reflector: dish = &p; break;
		case PropKind::AnchorFoot:
			if (p.open) { Circle(p.pos + lift, flat, p.radius * 1.2f, 7.f, kDeltaGold, eye, 60.f, clock * 90.f); Circle(p.pos + Vec3(0.f, 0.f, 50.f), Norm(eye - p.pos), p.radius, 5.f, kDeltaGold, eye, 60.f, clock * -90.f); }
			break;
		case PropKind::Page:
		{
			const Vec3 down(p.pos.x, p.pos.y, p.home.z);
			Circle(down + lift, flat, 115.f, 6.f, kDeltaInk, eye);
			Circle(down + lift, flat, 115.f * Clamp01(p.t / 1.5f), 4.f, DeltaDim(kDeltaInk, 0.6f), eye);
			Dot3(Sheet::Glow, p.pos + Vec3(0.f, 0.f, 14.f), 58.f, DeltaDim(kDeltaInk, 0.45f), right, up);
			if (p.t > 0.05f) { Line(p.pos, down + lift, 2.5f, DeltaDim(kDeltaInk, 0.35f), eye); }
			break;
		}
		case PropKind::Briar:
			if (p.t > 0.f)
			{
				const float k = Clamp01(1.f - p.t / 1.15f);
				const Vec3 fruit = p.pos + Vec3(0.f, 0.f, 20.f + 880.f * (1.f - k * k));
				Circle(p.pos + lift, flat, p.radius, 7.f, kDeltaThorn, eye);
				Circle(p.pos + lift, flat, p.radius * k, 4.f, DeltaDim(kDeltaThorn, 0.6f), eye);
				Dot3(Sheet::Glow, fruit, 34.f, kDeltaRoot, right, up); Line(fruit, fruit + Vec3(0.f, 0.f, 150.f), 8.f, DeltaDim(kDeltaRoot, 0.5f), eye);
			}
			else { Circle(p.pos + lift, flat, p.radius, 4.f, DeltaDim(kDeltaThorn, 0.55f * in), eye); }
			break;
		case PropKind::Thorn: Circle(p.pos + lift, flat, p.radius, 8.f, DeltaDim(kDeltaThorn, in), eye); Circle(p.pos + lift, flat, p.radius * 0.8f, 3.f, DeltaDim(kDeltaThorn, 0.5f * in), eye, 50.f, clock * 50.f); break;
		case PropKind::Trace:
		{
			const Vec3 mid = p.pos + Vec3(0.f, 0.f, p.order == 0 ? 112.f : 0.f);
			if (p.order == 1)
			{
				const float k = Clamp01(p.life / 0.38f);
				Line(p.pos, p.home, 44.f * k, DeltaDim(kDeltaNoon, 0.35f * k), eye); Line(p.pos, p.home, 13.f * k, {11.f, 10.f, 8.f, k}, eye);
				for (int i = 1; i < 6; ++i) { Circle(Mix(p.pos, p.home, static_cast<float>(i) / 6.f), Norm(p.home - p.pos), 26.f + 60.f * (1.f - k), 4.f, DeltaDim(kDeltaNoon, 0.6f * k), eye); }
				break;
			}
			// A line of ink across the air. It thickens as it ages, until it is drawn again.
			const auto Stroke = [&](float yaw, float from, float to, float k, float wide) { for (int i = 0; i < 7; ++i) { const float a = static_cast<float>(i) / 7.f, b = static_cast<float>(i + 1) / 7.f; const auto At = [&](float t) { return YawDir(yaw) * Lerp(from, to, t) + Vec3(0.f, 0.f, 13.f * std::sin(t * 5.f)); }; Line(mid + At(a), mid + At(b), wide * std::sin((a + b) * 0.5f * kPi) + 2.f, DeltaDim(kDeltaInk, k), eye); } };
			if (p.order == 0) { Stroke(p.yaw, 40.f, p.radius, (0.75f + 0.25f * std::sin(clock * 7.f)) * in, 9.f); Circle(p.pos + lift, flat, 34.f, 4.f, DeltaDim(kDeltaInk, 0.6f * in), eye); break; }
			const float k = Clamp01(p.life / 0.42f), done = Clamp01((1.f - k) * 2.2f);
			for (int i = 0; i < 9; ++i) { const float a = done * static_cast<float>(i) / 8.f; Stroke(p.yaw + p.t * a, 60.f, p.radius, k * (0.25f + 0.75f * a), 11.f); }
			for (int i = 0; i < 12; ++i) { const float a = p.yaw + p.t * done * static_cast<float>(i) / 12.f, b = p.yaw + p.t * done * static_cast<float>(i + 1) / 12.f; Line(mid + YawDir(a) * p.radius, mid + YawDir(b) * p.radius, 16.f, DeltaDim(kDeltaInk, k), eye); }
			break;
		}
		default: break;
		}
	}

	if (h.awake > 0.f && h.act != Act::Dead)
	{
		const Vec3 chest = h.pos + Vec3(0.f, 0.f, 120.f);
		if (h.awakeWeapon == Weapon::SealBlade && d.arms.stamp > 0.f) { const float k = 26.f + 0.16f * d.arms.stamp; const Vec3 at = chest + Vec3(0.f, 0.f, 84.f); Circle(at, Norm(eye - at), k, 6.f, kDeltaWax, eye); Dot3(Sheet::Glow, at, k * 0.8f, kDeltaWax, right, up); }
		if (h.awakeWeapon == Weapon::CoralBuckler) { for (int i = 0; i < d.arms.shards; ++i) { const float a = clock * 140.f + 36.f * static_cast<float>(i); const Vec3 at = chest + YawDir(a) * 74.f + Vec3(0.f, 0.f, 16.f * std::sin(clock * 4.f + static_cast<float>(i))); const Vec3 tip = at + YawDir(a + 90.f) * 22.f + Vec3(0.f, 0.f, 7.f); Line(at - (tip - at) * 0.5f, tip, 2.6f, kDeltaCoral, eye); Line(at - (tip - at) * 0.2f, at + (tip - at) * 0.4f, 5.f, DeltaDim(kDeltaCoral, 0.7f), eye); Dot3(Sheet::Glow, at, 9.f, DeltaDim(kDeltaCoral, 0.45f), right, up); } }
	}
	if (!f) { return; }

	const DeltaFight& z = d.delta;
	const Vec3 mid = d.boss.centre;
	switch (f->boss)
	{
	case Boss::WaxNotary:
		if (f->Open()) { break; }
		Mark(f->pos + Vec3(0.f, 0.f, f->height + 66.f), std::clamp(z.mode, 0, 2), 30.f, z.t < 1.f ? 0.5f + 0.5f * std::fabs(std::sin(z.t * 12.f)) : 1.f);
		Circle(f->pos + lift, flat, f->radius + 46.f, 6.f, DeltaDim(kDeltaClause[std::clamp(z.mode, 0, 2)], 0.7f), eye);
		break;
	case Boss::Lensmaker:
	{
		if (!lamp || !dish) { break; }
		const Vec3 eyeOf = lamp->pos + Vec3(0.f, 0.f, 560.f), out = Norm(Flat(dish->pos - lamp->pos)), side(-out.y, out.x, 0.f);
		const bool noon = DeltaMove(*f, "lens_noon"), burns = noon && z.glare > 0.f;
		const float near_ = Dist2D(dish->pos, lamp->pos), warn = noon ? Clamp01(f->t / 2.6f) : 0.f, w0 = dish->radius + 10.f, far_ = near_ + 760.f, w1 = dish->radius * far_ / std::max(near_, 1.f) + 10.f;
		// The edge of the shadow is drawn all the time, so that she can learn where it goes before she needs it.
		const Vec3 a = lamp->pos + out * near_ + lift, b = lamp->pos + out * far_ + lift;
		const Tint shade = DeltaDim(kDeltaShade, noon ? 0.6f + 0.4f * std::fabs(std::sin(clock * 6.f)) : 0.25f);
		const float wide = noon ? 9.f : 4.f;
		Line(a - side * w0, b - side * w1, wide, shade, eye); Line(a + side * w0, b + side * w1, wide, shade, eye); Line(b - side * w1, b + side * w1, wide, DeltaDim(shade, 0.7f), eye);
		if (noon) { for (int i = 1; i < 5; ++i) { const float t = static_cast<float>(i) / 5.f; Line(Mix(a, b, t) - side * Lerp(w0, w1, t), Mix(a, b, t) + side * Lerp(w0, w1, t), 3.f, DeltaDim(kDeltaShade, 0.4f), eye); } }
		Dot3(Sheet::Glow, eyeOf, (noon ? 70.f + 150.f * warn : 60.f) * (softFlash ? 0.7f : 1.f), DeltaDim(kDeltaNoon, noon ? 0.4f + 0.6f * warn : 0.35f), right, up);
		if (!noon) { break; }
		Circle(mid + lift, flat, d.boss.radius * (burns ? 1.f : warn), burns ? 16.f : 7.f, DeltaDim(kDeltaNoon, 0.8f), eye);
		const int rays = 28;
		for (int i = 0; i < rays; ++i)
		{
			const Vec3 dir = YawDir(360.f / static_cast<float>(rays) * static_cast<float>(i) + clock * 9.f), foot = mid + dir * d.boss.radius * (burns ? 1.f : warn);
			const bool hidden = std::fabs(Wrap180(DirYaw(dir) - DirYaw(out))) < 14.f;
			Line(eyeOf, hidden ? dish->pos + Vec3(0.f, 0.f, 200.f) : foot + lift, burns ? 12.f : 5.f, DeltaDim(kDeltaNoon, (burns ? 0.20f : 0.10f * warn) * (softFlash ? 0.6f : 1.f)), eye);
		}
		break;
	}
	case Boss::ReefKnight:
	{
		const float r = d.boss.radius * (0.35f + 0.65f * z.tide);
		if (z.tide > 0.02f) { Circle(mid + lift, flat, r, 12.f, kDeltaFoam, eye); Circle(mid + lift, flat, r * 0.94f, 5.f, DeltaDim(kDeltaFoam, 0.5f), eye); }
		else if (z.mode == 2) { for (int i = 1; i < 4; ++i) { const Vec3 p = f->pos + YawDir(f->yaw - 160.f) * (f->radius * 0.5f) + lift; Circle(p, flat, 40.f * static_cast<float>(i) + 20.f, 3.f, DeltaDim(kDeltaFoam, 0.25f), eye); } }
		break;
	}
	case Boss::KeeperOfFares:
		if (z.mode == 1) { const Vec3 at = FarB::Coin(d, fist[0], fist[1]); Dot3(Sheet::Glow, at, 64.f, DeltaDim(kDeltaGold, 0.55f), right, up); Circle(at, Norm(eye - at), 44.f, 4.f, kDeltaGold, eye); }
		if (z.mode != 2) { break; }
		for (int i = 0; i < 2; ++i) { Circle(fist[i], Norm(eye - fist[i]), 46.f + 5.f * std::sin(clock * 5.f), 6.f, kDeltaGold, eye, 50.f, (i ? -80.f : 80.f) * clock); const Vec3 to = f->pos + YawRight(f->yaw) * (i ? 1.f : -1.f) * 190.f + YawDir(f->yaw) * 60.f + lift; Circle(to, flat, 72.f, 5.f, DeltaDim(kDeltaGold, 0.6f), eye); }
		break;
	default: break;
	}
	for (const Later& l : d.later)
	{
		if (std::string_view(l.tag) != "wax") { continue; }
		const float k = Clamp01(1.f - l.t / 0.85f);
		Circle(l.pos + lift, flat, l.strike.reach, 8.f, kDeltaWax, eye); Circle(l.pos + lift, flat, l.strike.reach * k, 4.f, DeltaDim(kDeltaWax, 0.6f), eye);
	}
}
} // namespace ab
