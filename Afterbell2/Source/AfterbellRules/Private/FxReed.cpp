// Reed Delta, Ochre Expanse and Basalt March in light and dust: every shape that hurts, and every shape that is safe, drawn on the ground.
#include "ab/Fx.h"
#include "Reed.h"
#include <cstring>

namespace ab
{
namespace
{
constexpr Tint kWater{0.8f, 2.6f, 3.4f, 1.f}, kDoor{5.6f, 3.8f, 1.1f, 1.f}, kRed{9.f, 0.9f, 0.35f, 1.f}, kStraw{3.4f, 2.7f, 1.2f, 1.f}, kStone{3.0f, 2.2f, 1.5f, 1.f}, kDeaf{1.0f, 1.9f, 1.7f, 1.f};
constexpr Tint kFoam{0.62f, 0.70f, 0.72f, 0.42f}, kGrit{0.34f, 0.31f, 0.29f, 0.45f}, kSandy{0.62f, 0.48f, 0.32f, 0.42f}, kChaff{0.62f, 0.54f, 0.30f, 0.45f};
Tint Thin(const Tint& t, float a) { return {t.r, t.g, t.b, t.a * a}; }
bool Tagged(const Event& e, const char* tag) { return std::strcmp(e.tag, tag) == 0; }
} // namespace

/** A band that lies on the ground, wherever the eye is. */
void Effects::Strip(const Vec3& a, const Vec3& b, float w0, float w1, const Tint& c)
{
	std::vector<FxVertex>& q = quads[1];
	if (q.size() >= kQuads[1] * 4) { return; }
	const Vec3 side = YawRight(DirYaw(b - a));
	q.push_back({a - side * w0, {0.f, 0.f}, c}); q.push_back({a + side * w0, {0.f, 1.f}, c}); q.push_back({b + side * w1, {1.f, 1.f}, c}); q.push_back({b - side * w1, {1.f, 0.f}, c});
}

/** True when the event is one of ours and needs nothing else. */
bool Effects::ReedEvent(const Event& e, const Game& g)
{
	const Vec3 up(0.f, 0.f, 1.f);
	const ReedFight& d = g.duel.reed;
	switch (e.type)
	{
	case Ev::Floor:
		if (Tagged(e, "The gates are closing"))
		{
			for (const ReedFight::Lock& k : d.locks) { for (int i = -5; i <= 5; ++i) { Puff(k.mid + YawRight(k.yaw) * (240.f * static_cast<float>(i)) + up * 20.f, 2, 46.f, kFoam, 240.f); } }
			return true;
		}
		if (Tagged(e, "The herd is out")) { Puff(e.pos, 24, 90.f, kSandy, 420.f); return true; }
		return false;
	case Ev::Telegraph:
		if (Tagged(e, "surge")) { for (int i = -4; i <= 4; ++i) { Puff(e.pos + YawRight(DirYaw(e.dir)) * (260.f * static_cast<float>(i)), 2, 60.f, kFoam, 320.f); } return true; }
		return Tagged(e, "cracks");
	case Ev::Eruption:
		if (Tagged(e, "cracks"))
		{
			// The stone leaves the cracks and nothing else.
			for (const Prop& p : g.duel.props)
			{
				if (p.kind != PropKind::Crack || p.open) { continue; }
				for (int i = 1; i < 8; ++i) { const Vec3 at = p.pos + YawDir(p.yaw) * (p.radius * static_cast<float>(i) / 7.5f); Puff(at + up * 20.f, 2, 58.f, kGrit, 330.f); Rise(at, 3, 50.f, {7.f, 2.2f, 0.5f, 1.f}); }
			}
			return true;
		}
		if (Tagged(e, "stones") || Tagged(e, "earthline")) { Puff(e.pos + up * 20.f, 9, 64.f, kGrit, 300.f); Sparks(e.pos + up * 30.f, up, 14, kStone, 700.f, 6.f); return true; }
		if (Tagged(e, "thorns")) { Puff(e.pos + up * 50.f, 8, 50.f, kChaff, 300.f); Sparks(e.pos + up * 60.f, up, 44, kStraw, 1000.f, 5.f); return true; }
		if (Tagged(e, "arrows")) { Puff(e.pos, 5, 26.f, kSandy, 160.f); Sparks(e.pos + up * 30.f, up, 10, kStraw, 420.f, 4.f); return true; }
		if (Tagged(e, "eknock")) { Hoop(e.pos + up * 6.f, 30.f, std::max(e.v, 120.f), 0.42f, 20.f, kStone); Hoop(e.pos + up * 6.f, 10.f, std::max(e.v, 120.f) * 0.7f, 0.5f, 12.f, kStraw); Puff(e.pos, 10, 60.f, kGrit, 340.f); return true; }
		return false;
	case Ev::Footstep:
		if (!Tagged(e, "wake")) { return false; }
		// Two bent lines that open behind her, the way water shows where something has been.
		Hoop(e.pos + up * 5.f - e.dir * 40.f, 24.f, 150.f, 1.15f, 7.f, {1.3f, 2.9f, 3.6f, 0.9f}, up, 180.f, 0.f);
		Puff(e.pos + up * 6.f - e.dir * 50.f, 1, 20.f, kFoam, 60.f);
		return true;
	case Ev::Mark:
		if (Tagged(e, "entry")) { for (int i = 0; i < e.b; ++i) { Hoop(e.pos + up * (20.f + 22.f * static_cast<float>(i)), 60.f, 26.f, 0.6f, 4.f, kDoor, up); } return true; }
		if (Tagged(e, "knock")) { Hoop(e.pos, 20.f, 60.f + 10.f * static_cast<float>(e.b), 0.35f, 5.f, kStone, up); return true; }
		if (Tagged(e, "debt")) { Hoop(e.pos, 34.f, 8.f, 0.3f, 3.f, kStraw, up); return true; }
		return false;
	case Ev::Chain:
		if (Tagged(e, "cage")) { Puff(e.dir + up * 90.f, 6, 40.f, kChaff, 180.f); return true; }
		if (Tagged(e, "crook")) { Sparks(e.dir + up * 110.f, e.pos - e.dir, 18, {5.f, 2.6f, 1.2f, 1.f}, 700.f, 5.f); return true; }
		return false;
	case Ev::PropBroken:
		if (!Tagged(e, "basket")) { return false; }
		Puff(e.pos + up * 90.f, 14, 60.f, kChaff, 320.f); Sparks(e.pos + up * 100.f, up, 24, kStraw, 800.f, 6.f);
		return true;
	default: return false;
	}
}

void Effects::ReedDraw(const Vec3& eye, const Vec3& right, const Vec3& up, const Game& g)
{
	const Vec3 lift(0.f, 0.f, 7.f), flat(0.f, 0.f, 1.f);
	const Duel& u = g.duel;
	const ReedFight& d = u.reed;
	const bool on = u.boss.Active();

	if (on && u.boss.id == Boss::LockWarden && d.stage == 2)
	{
		// Each gate is a line of water with a door of light in it. The door is where the line is not.
		for (const ReedFight::Lock& k : d.locks)
		{
			const Vec3 r = YawRight(k.yaw), door = k.mid + r * k.side;
			for (const float s : {-1.f, 1.f})
			{
				const Vec3 post = door + r * (s * k.gap), far_ = k.mid + r * (s * std::max(u.boss.radius, std::fabs(k.side) + 400.f));
				for (int i = 0; i < 3; ++i) { Line(post + flat * (12.f + 100.f * static_cast<float>(i)), far_ + flat * (12.f + 100.f * static_cast<float>(i)), 12.f - 3.f * static_cast<float>(i), Thin(kWater, 0.8f - 0.2f * static_cast<float>(i)), eye); }
				Line(post, post + flat * 300.f, 9.f, kDoor, eye);
			}
			Strip(door - r * k.gap + lift, door + r * k.gap + lift, 20.f, 20.f, Thin(kDoor, 0.55f));
		}
	}
	if (on && u.boss.id == Boss::LockWarden && d.stage == 3 && !d.locks.empty())
	{
		const ReedFight::Lock& k = d.locks[0];
		const Vec3 n = YawDir(k.yaw), r = YawRight(k.yaw), at = k.mid + n * d.surge;
		const float half = u.boss.radius;
		for (int i = 0; i < 4; ++i) { const float z = 14.f + 20.f * static_cast<float>(i); Line(at - r * half - n * (16.f * static_cast<float>(i)) + flat * z, at + r * half - n * (16.f * static_cast<float>(i)) + flat * z, 17.f, Thin(kWater, i == 3 ? 1.f : 0.6f), eye); }
		for (int i = -6; i <= 6; ++i) { Dot3(Sheet::Smoke, at + r * (half * static_cast<float>(i) / 6.5f) - n * 40.f + flat * (46.f + 12.f * std::sin(clock * 9.f + static_cast<float>(i) * 1.9f)), 58.f, kFoam, right, up); }
	}
	if (on && u.boss.id == Boss::CopperHerdsman)
	{
		// Where the leaders are looking. Whoever is off that line is out of their way.
		for (const ReedFight::Column& c : d.columns)
		{
			const float reach = 300.f + c.pace * 0.45f;
			Strip(c.pos + YawDir(c.yaw) * 130.f + lift, c.pos + YawDir(c.yaw) * reach + lift, 150.f, 30.f, Thin(kRed, 0.42f));
			for (const float s : {-1.f, 1.f}) { Strip(c.pos + YawDir(c.yaw) * 130.f + YawRight(c.yaw) * (s * 150.f) + lift, c.pos + YawDir(c.yaw) * reach + lift, 6.f, 6.f, kRed); }
		}
		if (const Fighter* f = u.Find(u.boss.fighter)) { if (d.stage == 2 && !f->Open()) { Circle(f->pos + lift, flat, 150.f + 10.f * std::sin(clock * 5.f), 6.f, kDoor, eye); } }
	}
	if (on && u.boss.id == Boss::CaveListener)
	{
		// The place it is listening to: hers, when the ring is on her.
		Circle(d.ear + lift, flat, 74.f + 8.f * std::sin(clock * 6.f), 5.f, {3.4f, 1.6f, 6.2f, 0.8f}, eye, 80.f, clock * 70.f);
	}

	for (const Prop& p : u.props)
	{
		if (!p.alive || p.life <= 0.f || !ReedProps(p.kind)) { continue; }
		switch (p.kind)
		{
		case PropKind::Omen:
		{
			const Tint t = p.order == 2 ? kRed : kDoor;
			Circle(p.pos + lift, flat, p.radius, 8.f, t, eye);
			Circle(p.pos + lift, flat, p.radius * Clamp01(1.f - p.t / std::max(p.hp, 0.1f)), 5.f, Thin(t, 0.6f), eye);
			if (p.order == 1 && p.t < 0.28f) { for (int i = 0; i < 7; ++i) { const Vec3 at = p.pos + YawDir(51.f * static_cast<float>(i) + 20.f) * (p.radius * (0.35f + 0.09f * static_cast<float>(i))) + flat * (p.t * 3400.f); Line(at + flat * 130.f, at, 4.f, Thin(kStraw, 0.8f), eye); } }
			break;
		}
		case PropKind::Crack:
		{
			// Two edges that move apart and the glow between them. Dark ground is safe ground.
			const Vec3 a = p.pos + lift;
			const float w = p.radius * std::tan(p.height * kDeg);
			Strip(a + YawDir(p.yaw) * 60.f, a + YawDir(p.yaw) * p.radius, 60.f * std::tan(p.height * kDeg), w, Thin(kRed, p.open ? 0.40f : 0.9f));
			for (const float s : {-1.f, 1.f}) { Strip(a + YawDir(p.yaw + s * p.height) * 60.f, a + YawDir(p.yaw + s * p.height) * p.radius, 5.f, 8.f, p.open ? kRed : kStone); }
			break;
		}
		case PropKind::Rubble:
			// As far as the grinding covers a footstep.
			if (p.open && p.life > 0.3f) { const float beat = std::fmod(clock * 0.7f + 0.37f * static_cast<float>(p.order), 1.f); Circle(p.pos + lift, flat, kRubbleNoise, 7.f, Thin(kDeaf, 0.9f), eye); Circle(p.pos + lift, flat, kRubbleNoise * beat, 4.f, Thin(kDeaf, 0.6f * (1.f - beat)), eye); }
			break;
		case PropKind::Cage:
		{
			const float k = Clamp01(p.life * 4.f);
			for (int i = 0; i < 3; ++i) { Circle(p.pos + flat * (p.height * (0.12f + 0.38f * static_cast<float>(i))), flat, p.radius * (i == 2 ? 0.72f : 1.f), 5.f, Thin(kStraw, 0.8f * k), eye); }
			for (int i = 0; i < 9; ++i) { const Vec3 o = YawDir(40.f * static_cast<float>(i) + clock * 12.f) * p.radius; Line(p.pos + o, p.pos + o + flat * (p.height * 0.5f), 4.f, Thin(kStraw, 0.8f * k), eye); Line(p.pos + o + flat * (p.height * 0.5f), p.pos + o * 0.72f + flat * (p.height * 0.88f), 4.f, Thin(kStraw, 0.8f * k), eye); }
			break;
		}
		default: break;
		}
	}

	const ReedArms& r = u.reedArms;
	if (const Fighter* f = u.Find(r.driven.id))
	{
		const Vec3 mid = f->pos + flat * (f->height * 0.55f);
		if (r.driven.t > 0.75f) { Line(u.hero.pos + flat * 120.f, mid, 7.f, {5.f, 2.6f, 1.2f, 1.f}, eye); }
		Strip(f->pos + lift, f->pos + r.driven.dir * 260.f + lift, 34.f, 6.f, {5.f, 2.6f, 1.2f, 0.7f});
	}
	if (const Fighter* f = u.Find(r.knockFoe))
	{
		// One light for every knock that is still in there.
		for (int i = 0; i < r.knocks; ++i) { const float a = 180.f / 8.f * (static_cast<float>(i) - 0.5f * static_cast<float>(r.knocks - 1)); Dot3(Sheet::Glow, f->pos + flat * (f->height + 46.f) + right * (std::sin(a * kDeg) * 70.f) + up * (std::cos(a * kDeg) * 26.f), 13.f, kStone, right, up); }
	}
	for (const ReedArms::Debt& b : r.debts)
	{
		if (b.loose && b.t > 0.f) { Line(b.was, b.pos, 6.f, kStraw, eye); } else { Dot3(Sheet::Glow, b.pos, 12.f, Thin(kStraw, 0.8f), right, up); }
	}
	for (const Fighter& f : u.foes) { if (f.afloat > 0.f) { for (int i = 0; i < 2; ++i) { Circle({f.pos.x, f.pos.y, f.keel + 10.f + 60.f * static_cast<float>(i)}, flat, f.radius + 40.f - 14.f * static_cast<float>(i) + 6.f * std::sin(clock * 6.f + static_cast<float>(i)), 7.f, Thin(kWater, 0.8f), eye, 50.f, clock * (i ? -160.f : 160.f)); } } }
}
} // namespace ab
